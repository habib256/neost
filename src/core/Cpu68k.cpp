// =============================================================================
//  Cpu68k.cpp — Liaison Moira <-> Bus NeoST.
//
//  Moira (cœur 68000 cycle-exact, MIT) est vendorisé. Cette façade
//  route ses accès mémoire vers un Bus unique pointé par g_cur->bus et reproduit le
//  vectoring ST (MFP vectorisé niveau 6, VBL/HBL auto-vectorisés). C'est le seul
//  couplage « global » du projet (les callbacks CPU n'ont qu'un Bus actif).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include <algorithm>
#include <unordered_map>
#include <utility>
#include <vector>
#include "core/Cpu68k.hpp"
#include "core/Profiler.hpp"
#include "util/Env.hpp"
#include "core/Pacing.hpp"
#include "util/Unknowns.hpp"
#include "util/Log.hpp"
#include "core/Blitter.hpp"
#include "core/Bus.hpp"
#include "core/Scheduler.hpp"
#include "core/NatFeats.hpp"
#include "core/FalconRam.hpp"
#include "core/Overlap030.hpp"
#include "core/StateArchive.hpp"
#include "core/Tracer.hpp"
#include "io/FpuTiming.hpp"
#include "io/Mfp.hpp"
#include "io/GemdosHd.hpp"
#include "io/Scc.hpp"
#include "io/Dsp56001.hpp"

#include <cstdio>
#include <cstring>
#include <cstdlib>      // getenv/strtol (diags sous variable d'environnement)
#include <stdexcept>

#include "Moira.h"

// Attente d'un cycle bus qui finit en bus error, au-delà des 4 cycles d'un accès normal : le cycle dure 68 cycles.
// [B] Netlist 4081P11 : /BERR tombe au 64ᵉ front de 8 MHz après /AS, soit les 64 attentes qui séparent S4 de S5.
// [A] Mega ST4, exxos (extern/datasheets/exxos/Mega-ST4) : /AS bas 8,29 à 8,33 µs, soit 66,5 cycles ; un accès sans attente
//   le tient 2,5 cycles. Il reste 64. Machine en panne, mais la sortie du chien de garde y est nette.
// [A] Dio, STE réel, Atari-Forum p228066 à p228069 : une erreur de bus coûte 68 cycles de plus qu'une
//   erreur d'adresse, 64 après un prédécrément. tests/dio_ste_logic.cpp retrouve ces deux deltas avec 64, pas avec 60
//   (valeur gardée jusqu'au 2026-12-28).
static constexpr int kBerrTimeoutWait = 64;

class NeostMoira;   // défini plus bas (le cœur Moira dérivé, avec nos hooks)

// =============================================================================
//  A33 — ÉTAT PAR INSTANCE du CPU, regroupé (2026-08-28).
//
//  Ce fichier portait 48 globaux `g_*`. Les confondre était le vrai obstacle au
//  mono-instance : les uns sont de l'ÉTAT (une machine émulée en a un jeu), les
//  autres de la CONFIGURATION DE PROCESSUS lue une fois dans l'environnement (les
//  verrous d'IACK, d'E-Clock, d'IPL, de créneau RAM et toutes les traces — cf.
//  tools/env_locks.json) : celles-là DOIVENT rester globales, les rendre
//  par-instance serait faux.
//
//  Les 25 champs ci-dessous sont l'état. Ils vivent dans une structure pour que
//  « une deuxième machine » devienne un deuxième objet, et non 25 variables à
//  démêler. Étape suivante (cf. TODO A33) : cette structure devient membre de
//  Cpu68k et `g_st` un pointeur vers l'instance ACTIVE, posé à l'entrée de run()
//  — les callbacks Moira ne tournent que dedans.
// =============================================================================
// Carte de chaleur, côté CPU : l'instruction annoncée par willExecute attend sa
// retraite (l'annonce de la suivante) pour être marquée Exec. Sa longueur vient du
// désassembleur de Moira (lecture sans effet de bord), mémorisée dans un petit cache
// direct indexé par le PC et validé par l'opcode (et, sur 68020+, par l'empreinte
// des mots d'extension). Hors état, alloué à l'attache.
struct HeatExecState {
    static constexpr uint32_t kLenSlots = 4096;
    bool     pending = false;
    uint32_t pc = 0, len = 0;
    uint64_t epoch = 0;                 // HeatMap::epoch() à l'annonce
    uint32_t slotPc[kLenSlots] = {};
    uint16_t slotOp[kLenSlots] = {};
    uint8_t  slotLen[kLenSlots] = {};   // 0 = vide
    uint32_t slotExt[kLenSlots] = {};   // 68020+ : empreinte des mots d'extension
};

struct CpuState {
    NatFeats* nf = nullptr;
    Bus*        bus          = nullptr;   // bus actif vu par les callbacks CPU
    Scheduler*  sched        = nullptr;   // ordonnanceur piloté par sync() (cf. NeostMoira::sync)
    Cpu68k*     cpuSelf      = nullptr;   // instance courante (rebase de quantum depuis les hooks)
    NeostMoira* moira        = nullptr;   // cœur Moira actif
    Tracer*     tracer       = nullptr;   // traceur optionnel (nullptr = désactivé)
    // Vrai si le Tracer OU la carte de chaleur écoute les instructions : c'est le
    // SEUL test que willExecute paie à chaque instruction (cf. NeostMoira).
    bool        execHooks    = false;
    // L'instruction de cet execute() a déjà été annoncée (une seule fois par
    // execute, même si un gestionnaire en appelle un autre).
    bool        traceEmitted = false;
    HeatMap*    heat         = nullptr;   // carte de chaleur (nullptr = détachée)
    Profiler*   profiler     = nullptr;   // profileur du débogueur (nullptr = détaché)
    std::unique_ptr<HeatExecState> heatExec;
    bool        megaSteAccessHit = false; // valeur choisie avant le cycle et la DMA
    bool        fpu68881     = false;     // TT/Falcon : MC68881 au lieu du MC68882 (setFpu68881)
    FalconCpu   falconCpu    = FalconCpu::Mc68030;   // Falcon : processeur posé (setFalconCpu)
    int         falcon040Mul = 2;                    // 68040 générique : 2 = 16 MHz, 4 = 32 MHz
    // Vrai quand le modèle de Moira est un 68040 (LC compris) : la logique de la carte
    // générique découpe les accès vers la carte mère (NeostMoira::card040Cycle).
    bool        card040      = false;
    uint16_t    megaSteAccessValue = 0;
    bool        blitterRmw   = false;     // verrou transitoire TAS mémoire
    bool        blitterBusAccess = false;
    bool        blitterStartedInAccess = false;
    bool        blitterAccessCounted = false;     // l'accès en cours est entré dans la fenêtre de comptage
    moira::i64  blitterOverlap = 0;       // cycles CPU internes recouverts par le blit
    bool        vblPending   = false;     // VBL (niveau 4) en attente d'acquittement
    bool        hblPending   = false;     // HBL (niveau 2) en attente d'acquittement
    bool        vblPinFired  = false;     // la broche a déjà monté en cours d'instruction : le dispatch ne relève rien
    bool        hblPinFired  = false;
    bool        inBusError   = false;     // garde « double bus fault » (cf. son bandeau)
    // Vrai UNIQUEMENT pendant moira->execute() : seul ce cadre attrape moira::BusError.
    // Hors de lui (lecture d'observation, outil hôte, callback d'ordonnanceur), une
    // faute levée par un périphérique (triggerBusError) traverserait l'hôte → terminate.
    bool        inExecute    = false;
    int         grp0Vector   = 0;
    std::function<void(uint16_t)> trapObserver;   // cf. Cpu68k::setTrapObserver
    // ---- Dernière faute de GROUPE 0, pour NOMMER un halt (A42, 2026-08-30) -----
    // Équivalent des `last_*_for_exception_3` d'Hatari ([D] newcpu.c:86-88 @ f0736b24) : sans elles
    // un halt ne disait QUE son vecteur, et « la machine est gelée » sans dire OÙ
    // n'aide personne — c'est ce qui transformait un diagnostic d'une minute en
    // rapport « ça plante ».
    uint32_t    faultAddr    = 0;         // adresse fautive
    uint32_t    faultPc      = 0;         // PC de l'instruction fautive (getPC0)
    bool        faultWrite   = false;     // true = écriture, false = lecture
    bool        faultValid   = false;     // une faute a été enregistrée
    bool        inReset      = false;
    bool        endSlice     = false;
    bool        bpHit        = false;     // un breakpoint/watchpoint a stoppé le dernier run()
    uint32_t    bpAddr       = 0;         // adresse atteinte (PC du BP, ou adresse DONNÉE du WP)
    bool        bpWatch      = false;     // true = WATCHPOINT (accès mémoire), pas un breakpoint PC
    bool        bpRange      = false;     // watchpoint de PLAGE (bpRangeLo..Hi, bpRangeKind)
    uint32_t    bpRangeLo    = 0, bpRangeHi = 0;
    uint8_t     bpRangeKind  = 0;
    uint8_t     bpRangeAccess = 0;        // type de l'accès qui a déclenché (WatchRead/WatchWrite)
    uint32_t    bpSkipPc     = 0xFFFFFFFFu;  // adresse à ignorer UNE fois (reprise propre)
    enum class StepRun { None, Over, Out, RunTo };
    std::unordered_map<uint32_t, Cpu68k::BreakCondition> bpConditions;
    StepRun     stepRun = StepRun::None;
    bool        stepOutReturning = false;
    uint32_t    stepOutSp = 0;
    uint16_t    stepOutStackBank = 0;
    uint32_t    stepOutRet = 0;            // long lu en (A7) au départ : l'adresse de retour, d'ordinaire
    // Appels faits pendant le Step Out : emplacement de leur adresse de retour, pile (S, M).
    // Un RTS qui dépile l'un d'eux est un retour imbriqué, même si A7 remonte au-delà
    // du départ (le sous-programme avait dépilé sa propre adresse de retour).
    std::vector<std::pair<uint32_t, uint16_t>> stepOutCalls;
    uint32_t    stepOverPc = 0, stepOverSp = 0, stepOverCallPc = 0;
    bool        stepOverSupervisor = false;
    uint64_t    stepOverArmed = ~0ull;     // instrSeq où l'appel suivi allait s'exécuter
    int         cpuMul       = 1;         // 68000 8/16 MHz, 68030 32 MHz
    int64_t dfbSlowUntil = 0; // horloges équivalentes de 50 MHz, resetblock et clockholdoff
    int64_t     cpuBias      = 0;         // biais de conversion (0 tant qu'on reste à 8 MHz)
    int         desiredIpl   = 0;         // niveau IPL calculé (immédiat, broche « réelle »)
    int         appliedIpl   = 0;         // niveau dernier PROPAGÉ à la broche Moira (POLL_IPL)
    int64_t     iplChgClock  = -1000;     // horloge du dernier changement de desiredIpl
    int64_t     hblPinDue    = -1;        // cycle BUS de montée de la broche HBL (−1 = inactif)
    int64_t     vblPinDue    = -1;        // idem VBL
    int64_t     pinNextDue   = -1;        // min des deux (chemin chaud O(1) dans sync())
    bool        htArmed      = false;     // trace NEOST_HTRACE armée
    int64_t     htPrev       = 0;
    // Port hôte du DSP du Falcon (NeostMoira::dspHostCycles) : octet attendu si le cycle
    // suivant prolonge le même opérande, et horloge du cœur à la fin du dernier cycle.
    // Transitoire à l'intérieur d'une instruction, hors état (remis à zéro au chargement).
    uint32_t    dspNextAddr  = 0;
    uint32_t    dspOperand   = 0;         // numéro du transfert Moira, commun aux octets
    moira::i64  dspStamp     = -1;
    // Second mot de l'entrée du cache D remplie par le MOVE précédent.
    uint32_t    dspStreamWord = 0;
    uint64_t    dspStreamSeq = 0;
    bool        b030SecondRead = false;
    // Cycles de bus du 68030 (NeostMoira::bus030Cycle) : vrai sur TT et Falcon. Le reste
    // décrit le dernier cycle physique, pour reconnaître la suite d'un même opérande (second
    // mot d'un mot long sur port de 16 bits, battement de rafale). Transitoire à l'intérieur
    // d'une instruction, hors état comme dspStamp.
    bool        bus030       = false;
    uint64_t    instrSeq     = 0;         // incrémenté avant chaque execute()
    uint64_t    b030Seq      = 0;
    int         readWaits = 0, writeWaits = 0;   // attentes du dernier opérande lu, écrit dans l'instruction en cours
    // Queue d'écriture encore disponible pour l'instruction suivante, laissée par une instruction entièrement recouverte ;
    // négative : elle vient d'une copie de mémoire à mémoire (cf. overlap030::moveMemToMem).
    int         carriedTail  = 0;
    uint64_t    dspReadSeq   = ~uint64_t(0);      // instruction qui a lu le port du DSP en dernier ; ne sert que dans cette instruction
    bool        fetched      = false;     // lecture d'instructions sur le bus dans l'instruction en cours
    int         deferredClocks = 0;       // horloges des transferts déjà faits, comptées à la fin de l’instruction
    uint32_t    b030Next     = 0;         // adresse qui prolongerait le dernier cycle
    moira::i64  b030Stamp    = -1;        // horloge du cœur à la fin du dernier cycle
    uint8_t     b030Kind     = 0;         // 1 lecture, 2 écriture, 3 lecture du flux d'instructions
    uint32_t    b030Op       = 0;         // Moira::operandSeq du dernier cycle (même opérande)
    // TT : mot long que les verrous de 64 bits tiennent encore (cf. bus030Clocks) ; impair : aucun.
    uint32_t    ttLatched    = 1;
    // Coprocesseur (src/io/FpuTiming.hpp) : horloge du cœur à laquelle il finit, dernier FPn écrit (8 : aucun).
    fpu_timing::Timeline fpuTime;
    uint8_t     fpuLastDst   = 8;
};

namespace {
// Instance ACTIVE. Les callbacks de Moira et les fonctions libres de ce fichier
// n'ont pas de `this` : elles passent par ce pointeur, posé par le constructeur et
// re-posé à l'entrée de Cpu68k::run(). Deux CPU peuvent donc coexister et tourner
// À TOUR DE RÔLE (test unitaire d'une Machine, A/B en un processus, anneau MIDI à
// deux nœuds) ; deux CPU tournant SIMULTANÉMENT dans deux threads demanderaient
// davantage — ce n'est pas ce qu'A33 promettait.
CpuState* g_cur = nullptr;

    // Garde « double bus fault » : armée quand on déclenche une bus error, désarmée
    // au début de l'instruction SUIVANTE. Si une NOUVELLE bus error survient alors
    // qu'elle est armée, c'est qu'un accès a fauté PENDANT l'empilement de la trame
    // d'exception (SSP/PC corrompus, code parti en vrille) : sur un vrai 68000 cela
    // halte le CPU. On reproduit ce halt au lieu de récurser → l'hôte ne segfault
    // plus et le mode headless peut vider sa trace/série.
    // Vecteur de l'exception de GROUPE 0 en cours de prise (2 = bus error,
    // 3 = address error), 0 hors exception. Latché par willExecute(M68kException…)
    // et effacé par didExecute(M68kException…) : si l'exception se termine
    // normalement il retombe à 0 ; si elle lève DoubleFault (SSP impair, ou
    // nouvelle faute pendant l'empilement) il vaut ENCORE le vecteur fautif quand
    // didHaltCPU() est notifié — c'est ce qui permet de NOMMER la cause du halt.
    // Pendant cpu.reset() (lecture SSP/PC) le cœur consomme ~40 cyc via sync(). On NE
    // dispatche PAS l'ordonnanceur alors : sinon sched.now() serait traîné à 40 et la 1ʳᵉ
    // trame s'ancrerait là (frameStart_=40) au lieu de 0 → grille faisceau décalée de 40 cyc
    // → calibrations raster cassées (Enchanted Land noir). L'ancien modèle n'avançait
    // l'ordonnanceur qu'aux frontières de bloc, jamais pendant le reset.
    // Préemption du timeslice : posé par endTimeslice() (depuis un callback de
    // l'ordonnanceur, en plein milieu d'une instruction), testé après chaque
    // instruction dans la boucle run() pour rendre la main à l'horloge.
    // ---- Débogueur : breakpoints PC (cf. Cpu68k § Débogueur) --------------------
    // ---- Bascule 8/16 MHz du Mega STE ($FF8E21 bit1, cf. Cpu68k::setMegaSteSpeed) --
    // L'ordonnanceur et toutes les puces vivent en cycles BUS (8 MHz) ; le cœur
    // CPU, lui, compte ses propres cycles. À 16 MHz : 1 cycle bus = 2 cycles CPU.
    // La conversion est : bus = (clock + g_cur->cpuBias) / g_cur->cpuMul, le biais étant rebasé
    // à chaque bascule pour que l'horloge bus reste CONTINUE (port de l'esprit de
    // Hatari cpucycleunit = CYCLE_UNIT/2 dans clocks_timings.c/newcpu).
    // Synchro E-clock à l'entrée des IRQ auto-vectorisées (cf. NeostMoira::willInterrupt).
    // OPT-IN (`NEOST_ECLOCK_ON`) : mécanisme FIDÈLE (Moira, 68000 générique, n'a pas la
    // synchro E-clock Atari de l'IACK auto-vecteur), mais NON validable en jeu headless
    // (écrans cassés EL/LX/Cuddly/SHO inatteignables sans navigation ; overscan_lr rendu
    // à plat). Étalons pixel-exact INCHANGÉS dans les deux états. Risque résiduel de
    // double-comptage avec les hacks de datation vidéo empiriques (mêmes que chipWait8) →
    // resté gated tant que l'oracle in-game ne le tranche pas. À activer/calibrer lors de
    // la refonte coordonnée (retrait des hacks + ajout des mécanismes fidèles ensemble).
    bool    g_eclockOn    = []{ const char* s = neost::env::get("NEOST_ECLOCK_ON"); return s && std::atoi(s) != 0; }();
    int     g_eclockPhase = []{ const char* s = neost::env::get("NEOST_ECLOCK_PHASE"); return s ? std::atoi(s) : 0; }();
    // DEEP convergence WinUAE (opt-in NEOST_IACK) : timing d'IACK FIDÈLE. Hatari applique
    // l'attente E-clock + un bloc « occupé » au CYCLE D'IACK (iack_cycle, [D] newcpu.c:2958-3019 @ f0736b24),
    // PAS avant l'empilement de trame. Moira appelle readIrqVector EXACTEMENT à l'IACK
    // (MoiraExceptions_cpp.h:538, après SYNC(6)+write PClo+SYNC(4)) → on y déplace l'E-clock
    // (phase correcte, inclut la latence d'amorce) ET on ajoute le bloc occupé absent de Moira :
    // CPU_IACK_CYCLES_VIDEO_CE(10)+idle(4)=14 (auto-vecteur HBL/VBL), CPU_IACK_CYCLES_MFP_CE=12
    // (MFP niv6, sans E-clock). Magnitude calibrable à l'oracle (la comptabilité SYNC d'entrée
    // d'exception de Moira diffère un peu de WinUAE). Avec NEOST_IACK, willInterrupt ne fait plus
    // rien (E-clock relocalisé). Corrige le résidu de PHASE d'entrée d'IRQ (HBL period, poll-beat).
    // DÉFAUT ON (2026-06-17) : RAM_SLOT+IACK ENSEMBLE déclenchent l'overscan beam-sync (dérive
    // du faisceau +78/ligne = Hatari, cf. [[ramslot-iack-enable-overscan]]). NEOST_IACK=0 désactive.
    bool    g_iackOn      = []{ const char* s = neost::env::get("NEOST_IACK"); return s ? std::atoi(s) != 0 : true; }();
    int     g_iackVideo   = []{ const char* s = neost::env::get("NEOST_IACK_VIDEO"); return s ? std::atoi(s) : 14; }();
    // 12 = CPU_IACK_CYCLES_MFP_CE d'Hatari (« not measured »), bloc IACK complet (le
    // cœur d'Hatari ne fait pas de cycle bus d'IACK séparé) ; les 4 cycles internes
    // qui suivent sont ajoutés par iackSyncAfter. Du 2026-08-06 au 2026-10-22 la valeur
    // était 16 : calée sur la chaîne « Timer B → handler → stop → HBL » de Super Hang-On
    // (NeoST 140 contre Hatari 144), elle COMPENSAIT en réalité un défaut de Moira sur
    // le STOP (IRQ pendante prise à STOP+4 au lieu de STOP+8, cf. Moira::stopGraceUntil).
    // STOP corrigé, 12 reproduit Hatari sur chaque segment de la chaîne (sonde cartouche,
    // 3 997 chaînes : exception 60/60, stop→HBL {64,68,72}/{64,68,72}). La valeur
    // MATÉRIELLE (4 + attente DTACK du 68901) reste à mesurer (docs/MFP_IACK_MEASUREMENT.md).
    int     g_iackMfp     = []{ const char* s = neost::env::get("NEOST_IACK_MFP");   return s ? std::atoi(s) : 12; }();
    // NEOST_IACK_SYNC (défaut ON) : dispatch des événements échus AU point d'IACK,
    // port du « CycInt_Process() + MFP_UpdateIRQ_All juste avant la séquence d'IACK »
    // d'Hatari ([D] newcpu.c:2938-2946 @ f0736b24 MFP, :2998-3003 vidéo). Mesuré : un événement est
    // réellement échu à 5,7-7 % des IACK (banc SHO in-game). =0 restaure l'ancien
    // modèle (élection du vecteur sur les seuls IPR posés à la frontière).
    bool    g_iackSync    = []{ const char* s = neost::env::get("NEOST_IACK_SYNC"); return s ? std::atoi(s) != 0 : true; }();
    // Lead-in willInterrupt → IACK réel : SYNC(6)+write PClo(4)+SYNC(4)=14 cyc (MoiraExceptions
    // _cpp.h:533-537). On l'ajoute à la phase E-clock pour la calculer comme au cycle d'IACK,
    // bien que le setClock soit fait depuis willInterrupt (seul point fiable hors mid-accès).
    int     g_iackLead    = []{ const char* s = neost::env::get("NEOST_IACK_LEAD"); return s ? std::atoi(s) : 14; }();
    // NEOST_IACK_AT (défaut ON) : E-clock + bloc IACK appliqués AU point d'IACK réel
    // (hooks iackSyncBefore/After dans execInterrupt<C68000>), en REMPLACEMENT des
    // SYNC(4)+SYNC(4) stock — fidèle Hatari iack_cycle. =0 → ancien modèle willInterrupt
    // (lead constant, sur-compte +8, phase E-clock détruite par l'alignement du push).
    bool    g_iackAt      = []{ const char* s = neost::env::get("NEOST_IACK_AT"); return s ? std::atoi(s) != 0 : true; }();
    // Saut d'attente STOP (Cpu68k::run) : garder la phase du 68000. Le cœur vit sur une grille
    // de 2 cycles CLK qui ne bouge jamais :
    // [B] M68000UM Rev 8 (sha256 e41cbe7e) § 8 p. 8-1 sqq. : toutes les durées d'instruction et
    //     d'exception sont des nombres PAIRS de périodes CLK (cycle de bus = 4 périodes, même page).
    // [D] fx68k.sv:177-197 @ 0602ee46 : le séquenceur n'avance qu'aux sous-cycles T1-T4, soit un
    //     micro-cycle toutes les 2 horloges ; le STOP n'échantillonne l'IPL que sur ce pas.
    // [D] Hatari gencpu.c:7018 @ f0736b24 (do_cycles_stop(4)) : STOP rejoué tous les 4 cycles
    //     DEPUIS son entrée, les événements ne déplacent pas cette grille.
    // L'ancien saut posait l'horloge SUR l'échéance du prochain événement. Le Timer D tourne à
    // 26,08 cycles (données 2, prédiviseur /4 : horloge USART), ses échéances tombent souvent impaires :
    // après un tel saut, le pas de 2 du STOP de Moira courait sur la grille impaire, et la HBL
    // suivante réveillait le CPU un cycle trop tard → IACK alignée quatre cycles plus loin →
    // attente E-clock fausse. Closure (Sync) se cale par « stop #$2100 » ×2 puis compense la
    // gigue E-clock par une file de cinq instructions (une par phase : 160 256 ≡ 6 mod 10) ; une
    // IACK décalée rendait la file fausse et la trame sortait noire ou brouillée (86 trames
    // fautives sur 1 300-2 400 en TOS 1.02 UK, 0 après ; Hatari : 0). Mesure et recette :
    // docs/CLOSURE_CHANTIER.md § Cycle 7. NEOST_STOP_PHASE=0 restaure l'ancien saut (A/B).
    bool    g_stopPhase   = []{ const char* s = neost::env::get("NEOST_STOP_PHASE"); return s ? std::atoi(s) != 0 : true; }();
    // DEEP (opt-in NEOST_IPLDELAY) : règle cpuipldelay de WinUAE (ipl_fetch_next, [D] newcpu.c:4982 @ f0736b24).
    // Moira reconnaît l'IPL IMMÉDIATEMENT (POLL_IPL = reg.ipl = ipl) ; WinUAE DIFFÈRE la
    // reconnaissance d'une instruction si le pin IPL a changé < 4 cyc avant le point
    // d'échantillonnage de l'instruction. On le reproduit en RETARDANT la propagation du niveau
    // DÉSIRÉ vers la broche Moira de 4 cyc (via sync()) : le POLL_IPL voit l'ancien niveau jusqu'à
    // +4 cyc → reconnaissance reportée à la frontière suivante. Corrige le multiset du beat
    // (poll-oracle {2,4,6}→{0,2,4,6} = Hatari) et vise le deadlock EL ($EE = attente IRQ mal datée).
    bool    g_iplDelay    = []{ const char* s = neost::env::get("NEOST_IPLDELAY"); return s && std::atoi(s) != 0; }();
    int     g_iplDelayCyc = []{ const char* s = neost::env::get("NEOST_IPLDELAY_CYC"); return s ? std::atoi(s) : 4; }();
    // DEEP (opt-in NEOST_IPLFETCH) : port FIDÈLE de WinUAE ipl_fetch_next (≠ g_iplDelay crude
    // ci-dessus). La broche change immédiatement (setIPL = update_ipl) mais l'ÉCHANTILLON
    // (POLL_IPL = pollIpl) garde l'ANCIENNE valeur si la broche a changé < 4 cyc avant
    // (valeur précédente si 2-4 cyc, différée si <2). Implémenté DANS Moira (pollIpl) →
    // s'applique au point d'échantillon exact de chaque instruction, pas en retardant la
    // broche de l'extérieur. Magnitude (4/2) ajustable. Ne PAS combiner avec g_iplDelay.
    bool    g_iplFetch    = []{ const char* s = neost::env::get("NEOST_IPLFETCH"); return s && std::atoi(s) != 0; }();
    int     g_iplFetch4   = []{ const char* s = neost::env::get("NEOST_IPLFETCH4"); return s ? std::atoi(s) : 4; }();
    int     g_iplFetch2   = []{ const char* s = neost::env::get("NEOST_IPLFETCH2"); return s ? std::atoi(s) : 2; }();
    // DIAG handler-trace (cf. site d'appel Cpu68k::run) : dump cycle-exact d'une itération
    // du handler HBL d'EL en jeu, pour le diff Moira↔WinUAE.
    const char* const g_htMode = neost::env::get("NEOST_HTRACE");
    const bool g_htraceOn = g_htMode != nullptr;
    // NEOST_HTRACE=bus030 ajoute les cycles physiques aux instructions sélectionnées.
    const bool g_htBus030 = g_htMode && std::strcmp(g_htMode, "bus030") == 0;
    uint32_t g_htPc     = []{ const char* s = neost::env::get("NEOST_HTRACE_PC");   return s ? (uint32_t)std::strtoul(s, nullptr, 16) : 0x3862u; }();
    int      g_htSkip   = []{ const char* s = neost::env::get("NEOST_HTRACE_SKIP"); return s ? std::atoi(s) : 2000; }();
    int      g_htN      = []{ const char* s = neost::env::get("NEOST_HTRACE_N");    return s ? std::atoi(s) : 400; }();
    bool trace030Access() {
        return g_htBus030 && g_cur->htArmed && g_htN > 0 && g_cur->inExecute;
    }
    // DEEP convergence WinUAE (opt-in NEOST_RAM_SLOT) : alignement créneau bus 4 cyc à
    // 8 MHz pour la RAM ST (CHIP16 < $400000), port FIDÈLE de wait_cpu_cycle_read/write
    // ([D] custom.c:148-153 @ f0736b24). Avant un accès RAM, si l'horloge bus n'est pas sur la grille
    // de 4, attendre (4 - slot) cycles. ⚠ CONTRAIREMENT au chipWait16 (16 MHz), AUCUN +4
    // additionnel : à 8 MHz Moira facture DÉJÀ les 4 cyc de l'accès. L'ancienne tentative
    // « chipWait8 » (mémoire beamsync-busalign-falsified) ajoutait ce +4 parasite (miroir
    // erroné du 16 MHz) → sur-comptait (overscan_top 32→36). Align-only NE sur-compte pas
    // (boucle 4-phasée → +0 ; boucle non-phasée comme `bra.s self` → +2 = WinUAE). ROM/
    // cartouche/IO sont FAST (pas d'alignement, mesuré sur STF). NEOST_RAM_SLOT_PHASE
    // décale la phase de la grille (calibration oracle si offset constant Moira↔WinUAE).
    // DÉFAUT ON (2026-06-17) : convergence cycle d'instruction (créneau bus RAM) + base de la
    // dérive faisceau beam-sync (cf. [[ramslot-iack-enable-overscan]]). NEOST_RAM_SLOT=0 désactive.
    bool    g_ramSlot     = []{ const char* s = neost::env::get("NEOST_RAM_SLOT"); return s ? std::atoi(s) != 0 : true; }();
    int     g_ramSlotPhase= []{ const char* s = neost::env::get("NEOST_RAM_SLOT_PHASE"); return s ? std::atoi(s) : 0; }();
    // A34 (2026-08-28) — LE MODÈLE DE DISPATCH EST TRANCHÉ, il n'y en a plus qu'un.
    // Modèle BLOC : sync() n'avance QUE l'horloge ; le dispatch des événements se fait
    // par runTo à la frontière d'événement (cf. Machine::runFrame). PT=true (datation
    // sous-instruction) et RAM_SLOT sont CONSERVÉS — la convergence cycle d'instruction
    // est indépendante du modèle de dispatch.
    // Le concurrent (« sync-driven » : dispatch mid-instruction, modèle do_cycles de
    // WinUAE) vivait derrière NEOST_SYNC_DISPATCH. Il est SUPPRIMÉ : il deadlockait
    // Enchanted Land (boucle beam-sync jamais servie) sans corriger le jitter qu'il
    // promettait, et la mesure re-prise le 2026-08-28 sur l'arbre du jour le confirme —
    // palier `fast` ROUGE, blitter_timer à 245 px là où le modèle BLOC est à 0.
    // Pré-armement des broches IRQ vidéo (cf. Cpu68k::armHblPinAt/.hpp) : cycle BUS
    // auquel la broche doit monter, appliqué par sync() en cours d'instruction.
    // −1 = inactif. g_cur->pinNextDue = min des deux (chemin chaud O(1) dans sync()).
    // DIAG (NEOST_BUS_DIAG=<préfixe PC sur 8 bits, hexa>) — cf. busDiag. Drapeau
    // NAMESPACE et pas statique LOCAL : en statique local, chaque accès bus du CPU
    // franchissait la garde d'initialisation du singleton ET évaluait getClock() pour
    // l'argument, alors que le diagnostic est désactivé en exploitation. Ici, le test
    // se réduit à la lecture d'un global et les sites d'appel peuvent l'éviter en amont.
    long    g_busDiagPage = []{ const char* s = neost::env::get("NEOST_BUS_DIAG");
                                return s ? std::strtol(s, nullptr, 16) : -1L; }();
    inline void recomputePinNextDue(CpuState& s) {
        s.pinNextDue = s.hblPinDue;
        if (s.vblPinDue >= 0 && (s.pinNextDue < 0 || s.vblPinDue < s.pinNextDue))
            s.pinNextDue = s.vblPinDue;
    }
    // Valeur du profil dans l'état CPU. Son oscillateur est indépendant du
    // quartz choisi pour la carte mère, y compris en NTSC.
    static constexpr int kDfbClock = 50;
    static constexpr int64_t kDfbHz = 50000000;
    inline int64_t cpuTicks(int mul, int64_t bus) {
        if (mul != kDfbClock) return bus * mul;
        const int64_t hz = neost::pacing::cpuHzInt();
        const int64_t rem = bus % hz;
        return (bus / hz) * kDfbHz + (rem * kDfbHz + (rem > 0 ? hz - 1 : 0)) / hz;
    }
    inline int64_t busOfClock(const CpuState& s, int64_t c) {
        const int64_t biased = c + s.cpuBias;
        if (s.cpuMul == kDfbClock) {
            const int64_t hz = neost::pacing::cpuHzInt();
            const int64_t rem = biased % kDfbHz;
            return (biased / kDfbHz) * hz + (rem * hz - (rem < 0 ? kDfbHz - 1 : 0)) / kDfbHz;
        }
        return s.cpuMul == 1 ? biased : biased >> (s.cpuMul == 4 ? 2 : 1);
    }
    inline int64_t busOfClock(int64_t c) { return busOfClock(*g_cur, c); }
    inline int64_t cpuClockForBus(int64_t b) {
        return cpuTicks(g_cur->cpuMul, b) - g_cur->cpuBias;
    }
    void    neostUpdateIpl(bool commit = false);   // recalcule l'IPL présenté au cœur
    void    noteBlitterPreStart();

}

// -----------------------------------------------------------------------------
//  Backend Moira (cœur 68000 cycle-exact, MIT) — sous-classe routant la mémoire
//  vers le Bus et reproduisant le vectoring ST (MFP vectorisé niveau 6,
//  VBL/HBL auto-vectorisés) via readIrqVector (USER, AUTO ou SPURIOUS).
// -----------------------------------------------------------------------------
// A33 : au scope GLOBAL (plus dans un namespace anonyme) — CpuState est déclaré
// dans Cpu68k.hpp et porte un NeostMoira*, donc les deux doivent désigner LE
// MÊME type ; un type à liaison interne n'aurait pas pu convenir.
class NeostMoira : public moira::Moira {
public:
    NeostMoira() {
        // Syntaxe Musashi : conserve le format de trace historique (comparaison MAME).
        auto style = getDasmStyle();
        style.syntax = moira::Syntax::MUSASHI;
        setDasmStyle(style);
        // Délai de reconnaissance IPL fidèle WinUAE (opt-in). Seuils en cycles CPU : le
        // 68000 échantillonne IPL sur SA propre horloge, pas sur celle du bus — même
        // valeur à 16 MHz.
        // [D] fx68k.sv:222-223 @ 0602ee46 — rIpl puis iIpl sur enPhi2, deux étages.
        // [B] M68000 User's Manual, Rev. 8 (1993), p. PDF 91 (5-38), fig. 5-37, synchroniseurs
        //     d'entrée de la famille : « The three latches require one cycle of CLK ». Le manuel
        //     ne date pas l'échantillon dans l'instruction : g_iplFetch* reste au grade ci-dessus.
        if (g_iplFetch) setIplDelay(g_iplFetch4, g_iplFetch2);
    }

    void selectMachineModel() {
        const bool tt = g_cur->bus->machine == MachineType::Tt;
        // [B] Atari TT030 Computer Field Service Manual C302483-001 rév. B,
        // §2.2.2 : coprocesseur MC68882 à 32 MHz, ID 1.
        // [B] Atari Falcon030 Service Guide C303062-001 § 1 : « Optional MC68881/MC68882
        // Coprocessor running at 16 MHz » ; peuplée sur demande (--fpu), MC68882 retenue.
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, § II.2 (p. 6 du PDF) : « The TT
        // includes a socketed Motorola MC68881 […] can be removed and replaced with the hardware
        // compatible MC68882 » ; le Field Service Manual (rév. B, plus tardif) décrit la 68882 de
        // série : défaut 68882, 68881 sur demande (setFpu68881). Moira les distingue par la
        // taille des cadres FSAVE (MC68881/MC68882 UM : 24/56 octets au repos).
        const bool falcon = g_cur->bus->machine == MachineType::Falcon;
        const bool falconFpu = falcon && g_cur->bus->fpu.present;
        const auto coprocessor = g_cur->fpu68881 ? moira::CPModel::M68881 : moira::CPModel::M68882;
        // Falcon à 68040 générique (FalconCpu, expérimental). [B] M68040UM/AD Rév. 1 (1993),
        // § 1 et annexe A : FPU intégrée au 68040, absente du 68LC040 ; pas d'interface
        // coprocesseur (le support de la 68882 de la carte mère est sans objet : interface
        // retirée avant le changement de modèle, ce qui laisse l'unité FP du LC040 à NONE).
        const bool cpu040 = falcon && falconCpuIs040(g_cur->falconCpu);
        setCPModel(cpu040 ? moira::CPModel::NONE
                          : tt || falconFpu ? coprocessor : moira::CPModel::NONE);
        setModel(cpu040 ? (g_cur->falconCpu == FalconCpu::Mc68LC040 ? moira::CPUModel::M68LC040
                                                                    : moira::CPUModel::M68040)
                        : machineHas68030(g_cur->bus->machine) ? moira::CPUModel::M68030
                                                               : moira::CPUModel::M68000);
        g_cur->bus030 = machineHas68030(g_cur->bus->machine);
        g_cur->card040 = cpu040;
        // Caches du 68040 : NON modélisés (Moira, Moira.cpp:120-122 : « The CPU behaves like
        // it had perfectly coherent caches »). CINV et CPUSH sont décodés et privilégiés, sans
        // effet ; le CACR ne garde que DE (bit 31) et IE (bit 15), seuls bits définis ([B]
        // M68040UM/AD Rév. 1 § 2.2.2.5 p. 2-8 et § 4.2, figure 4-4 p. 4-5). Ce qu'un logiciel observe est donc celui d'un
        // cache toujours cohérent : un oubli de CPUSH avant un DMA, du code modifié sans
        // CINV, une page copyback lue par le blitter marchent ici et pas sur le fer.
        // [F] limite assumée, pas un modèle ; tranché par : un cache 040 émulé (TODO § 10).
        // [B] Atari TT030 Computer Field Service Manual C302483-001 rév. B, §2.2.1.
        // Le 68030 de production tourne à 32 MHz. L'ordonnanceur garde
        // son unité ST de 8 MHz ; le rapport ne décrit pas les états d'attente.
        // [B] Atari Falcon030 Service Guide C303062-001, §1.1 : 68030 à
        // 16 MHz, FPU optionnelle. [D] Bit 0 du sélecteur 8/16 MHz :
        // Hatari src/ioMemTabFalcon.c:104-135 @ 36a8acf0.
        int mul = g_cur->cpuMul >= 4 ? 1 : g_cur->cpuMul;
        if (tt) mul = 4;
        if (g_cur->bus->machine == MachineType::Falcon)
            mul = (g_cur->bus->falconBusControl() & 1) ? 2 : 1;
        // 68040 générique : horloge propre à la carte, 16 MHz par défaut (32 sur demande),
        // insensible au bit 0 de $FF8007 (cf. setBusSpeed). [D] Hatari
        // src/ioMemTabFalcon.c:122-133 @ 36a8acf0 ne change la fréquence qu'en 68030.
        // Choix de NeoST : une carte « générique » n'a pas de fréquence réelle ; 16 MHz garde le rapport du
        // Falcon.
        if (g_cur->bus->falconDfb1()) mul = kDfbClock;
        if (cpu040) mul = g_cur->falcon040Mul;
        if (mul != g_cur->cpuMul) {
            const auto busClock = busOfClock(getClock());
            g_cur->cpuMul = mul;
            g_cur->cpuBias = cpuTicks(mul, busClock) - getClock();
        }
    }

    // Prédicats de MODÈLE (et non de machine) : le Falcon peut porter un 68040.
    // cpu32() : 68030 ou 68040 — bus d'adresses de 32 bits, SSW, trames de faute 68020+.
    // is040() : 68040 ou 68LC040 — trame d'access error $7, MMU 040, pas de bus dynamique.
    bool cpu32() const { return getModel() >= moira::CPUModel::M68030; }
    bool is040() const { return getModel() >= moira::CPUModel::M68EC040; }
    const char* modelName() const {
        switch (getModel()) {
            case moira::CPUModel::M68030:   return "68030";
            case moira::CPUModel::M68LC040: return "68LC040";
            case moira::CPUModel::M68040:   return "68040";
            default:                        return "68000";
        }
    }

    void resetMachineCpu() {
        reset();
        // Moira a besoin des registres pré-instruction pour redémarrer après BERR.
        // L'option globale est désactivée dans NeoST ; activer la capture pour le 68030
        // et le 68040 : [B] M68040UM/AD Rév. 1 § 8.4.6.7, une faute d'accès se reprend
        // par RTE, que Moira réalise en relançant l'instruction depuis cet instantané.
        if (cpu32()) flags |= moira::State::SAVE_REGS;
    }

    // Une adresse non décodée déclenche une bus error : on lève l'exception
    // moira::BusError (rattrapée par Moira::execute → execBusError) avec une trame
    // d'exception de groupe 0 identique à celle que construit Moira::makeFrame
    // (privée, donc reproduite ici). C'est ainsi qu'EmuTOS sonde le matériel
    // optionnel — sans ça, Moira lit l'adresse fantôme et la détection HW d'EmuTOS
    // part en vrille (bureau GEM sans menu ni curseur).
    // Instruction RESET ($4E70) : Moira ne fait qu'y brûler 132 cycles (execReset =
    // SYNC + prefetch). Le hook didExecute, activé par MOIRA_DID_EXECUTE dans
    // MoiraConfig.h, permet d'y brancher la broche /RESET des périphériques — ce que
    // fait customreset() chez Hatari (cpu/hatari-glue.c:54), appelé depuis cpureset().
    // On ne touche NI au CPU NI à l'ordonnanceur : seule la ligne /RESET est assertée.
    // Un SEUL test par instruction pour le Tracer et la carte de chaleur réunis
    // (CpuState::execHooks) ; tout le reste est hors ligne.
    moira::u16 executingOpcode_ = 0;
    void willExecute(const char*, moira::Instr instr, moira::Mode, moira::Size, moira::u16 opcode) override {
        executingOpcode_ = opcode;
        if (g_cur->stepRun == CpuState::StepRun::Out) noteStepOut(instr);
        if (g_cur->execHooks) announceInstruction(opcode);
    }
    // Step Out : un retour (RTS, RTD, RTR, RTE) compte s'il ne dépile pas l'adresse posée par
    // un appel fait depuis le départ. Les adresses dépilées sans RTS (« bsr » qui lit son PC)
    // sont oubliées au retour suivant.
    void noteStepOut(moira::Instr instr) {
        auto& calls = g_cur->stepOutCalls;
        const uint16_t bank = getSR() & 0x3000;
        const moira::u32 sp = getSP();
        g_cur->stepOutReturning = false;
        if (instr == moira::Instr::BSR || instr == moira::Instr::JSR) {
            if (calls.size() >= 4096) calls.erase(calls.begin());     // récursion sans fin : borne
            calls.emplace_back(sp - 4, bank);
            return;
        }
        if (instr != moira::Instr::RTS && instr != moira::Instr::RTD && instr != moira::Instr::RTR
            && instr != moira::Instr::RTE) return;
        const moira::u32 slot = (instr == moira::Instr::RTR || instr == moira::Instr::RTE) ? sp + 2 : sp;
        calls.erase(std::remove_if(calls.begin(), calls.end(),
                                   [&](const auto& c) { return c.second == bank && c.first < slot; }), calls.end());
        const auto inner = std::find(calls.begin(), calls.end(), std::make_pair(uint32_t(slot), bank));
        if (inner != calls.end()) calls.erase(inner);
        else g_cur->stepOutReturning = true;
    }
    // Step Out : une exception prise depuis le départ (TRAP, IRQ, faute…) est un appel. Son
    // RTE dépile la trame posée ici (SR en (A7), PC en 2(A7)) : un retour imbriqué, même si
    // le sous-programme avait dépilé sa propre adresse de retour et que A7 remonte au-delà
    // du départ (l'arrêt tombait alors dans le sous-programme, après le RTE).
    // Trame de groupe 0 du 68000 (erreur de bus, d'adresse) : 7 mots, SR en 8(A7), PC en
    // 10(A7) ; son gestionnaire retire les 8 octets de tête avant le RTE.
    // [B] MC68000 User's Manual (M68000UM/AD rév. 8) § 6.3.9.1, figure 6-7.
    // Les trames du 68030 ont toutes SR en (A7) et PC en 2(A7) ; la trame jetable (format 1)
    // d'une IRQ prise en mode maître est notée sur l'ISP, là où son RTE la dépile.
    void didJumpToVector(int nr, moira::u32) override {
        if (g_cur->stepRun != CpuState::StepRun::Out) return;
        auto& calls = g_cur->stepOutCalls;
        if (calls.size() >= 4096) calls.erase(calls.begin());
        const bool group0 = getModel() == moira::CPUModel::M68000 && (nr == 2 || nr == 3);
        calls.emplace_back(getSP() + (group0 ? 10 : 2), uint16_t(getSR() & 0x3000));
    }
    // A7 de la pile `bank` (bits S et M du SR), quel que soit le mode courant.
    moira::u32 stackOfBank(uint16_t bank) const {
        if (!(bank & 0x2000)) return getUSP();
        return (bank & 0x1000) ? getMSP() : getISP();
    }
    void announceInstruction(moira::u16 opcode) {
        if (g_cur->traceEmitted) return;
        g_cur->traceEmitted = true;
        if (g_cur->tracer) g_cur->tracer->onInstruction(getPC0());
        if (g_cur->heat) heatAnnounce(getPC0(), opcode);
        if (g_cur->profiler) g_cur->profiler->onInstruction(getPC0(), getClock());
    }
    // Retraite : l'annonce de N+1 valide N (sauf effacement de la carte entre les
    // deux). Une instruction arrêtée sur un point d'arrêt n'est pas annoncée (le
    // test précède execute(), cf. run) : reprise, elle ne l'est qu'une fois.
    void heatAnnounce(moira::u32 pc0, moira::u16 opcode) {
        HeatExecState& h = *g_cur->heatExec;
        HeatMap& map = *g_cur->heat;
        map.syncClock();                               // recul d'horloge → nouvelle époque
        if (h.pending && h.epoch == map.epoch()) g_cur->bus->heatNoteExec(h.pc, h.len);
        h.pending = true;
        h.pc = pc0;
        h.len = heatInstrLength(pc0, opcode);
        h.epoch = map.epoch();
    }
    // Longueur en octets de l'instruction à `pc` : désassembleur de Moira (lecture
    // sans effet de bord, peek16) appliqué à l'opcode EXÉCUTÉ, mémorisée par PC.
    // Code réécrit après sa prélecture (le mot en mémoire n'est plus l'opcode que le
    // CPU a chargé : protections, démos) : l'opcode exécuté remplace le mot lu le temps
    // de la mesure, les mots d'extension sont ceux de la mémoire — ceux que le 68000
    // lit pendant l'instruction —, et rien n'est mis en cache.
    // [B] Motorola, M68000 Family Programmer's Reference Manual (1992), § 2.1 et
    //     tableau 2-4 : sur 68000 seul le format bref d'extension existe, la longueur
    //     ne dépend que de l'opcode — la clé (pc, opcode) suffit. Sur 68020+ le format
    //     complet d'index place la taille des déplacements dans un mot d'extension : la
    //     clé y compare aussi l'empreinte des mots d'extension.
    // [F] 68030 : un mot d'extension réécrit alors qu'il est déjà dans le cache
    //     d'instructions est mesuré tel qu'en mémoire, pas tel qu'exécuté. Tranché par :
    //     la longueur rendue par le cœur lui-même à la fin de l'instruction.
    moira::u32 heatExtHash(moira::u32 pc, moira::u32 len) const {
        moira::u32 hsh = 2166136261u;
        for (moira::u32 o = 2; o < len; o += 2) hsh = (hsh ^ g_cur->bus->peek16(pc + o)) * 16777619u;
        return hsh;
    }
    moira::u32 heatInstrLength(moira::u32 pc, moira::u16 opcode) const {
        HeatExecState& h = *g_cur->heatExec;
        const uint32_t slot = (pc >> 1) & (HeatExecState::kLenSlots - 1);
        const bool rewritten = g_cur->bus->peek16(pc) != opcode;
        const bool extKeyed = getModel() != moira::CPUModel::M68000;
        if (!rewritten && h.slotLen[slot] && h.slotPc[slot] == pc && h.slotOp[slot] == opcode &&
            (!extKeyed || h.slotExt[slot] == heatExtHash(pc, h.slotLen[slot])))
            return h.slotLen[slot];
        int len = 0;
        dasmPatchAddr_ = pc; dasmPatchWord_ = opcode;
        (void)disassemble("", pc, &len);
        dasmPatchAddr_ = kNoDasmPatch;
        if (len < 2 || len > 22 || (len & 1)) len = 2;   // garde-fou : 2..22 octets, pair
        if (!rewritten) {
            h.slotPc[slot] = pc; h.slotOp[slot] = opcode; h.slotLen[slot] = uint8_t(len);
            h.slotExt[slot] = extKeyed ? heatExtHash(pc, moira::u32(len)) : 0;
        }
        return moira::u32(len);
    }
    // Nature de l'accès en cours (cf. Cpu68k::heatAccess). FC programme = flux
    // d'instructions, SAUF une donnée relative au PC (même FC, cf. pcRelData).
    // MOVES (SFC/DFC) et parcours PMMU exclus : cf. Moira::instrStreamRead.
    bool heatFetching() const { return instrStreamRead(); }
    void didExecute(const char* /*func*/, moira::Instr I, moira::Mode, moira::Size,
                    moira::u16) override {
        if (I != moira::Instr::RESET || !g_cur->bus) return;
        g_cur->vblPending = g_cur->hblPending = false;   // ≙ pendingInterrupts = 0
        g_cur->bus->peripheralReset();
        neostUpdateIpl();
    }

    // ---- Opcodes magiques GEMDOS HD (port de OpCode_GemDos/Pexec/SysInit) ----
    // La cartouche système ($FA0000) place des opcodes « illégaux » magiques
    // (8=GEMDOS, 9=PEXEC, 10=SYSINIT). Quand le HD GEMDOS est actif et que le PC est
    // DANS la cartouche, on traite l'appel en C (lit/écrit les registres + pose les
    // codes condition du SR) et Moira consomme l'opcode comme un NOP — exactement
    // comme CpuDoNOP chez Hatari. Hors cartouche, un vrai $0008 reste illégal.
    //
    // ⚠ Comme Hatari, le traitement vit DANS le gestionnaire de l'instruction
    // (execIllegal), pas avant execute() : il n'a lieu que si l'instruction s'exécute
    // vraiment. L'ancienne interception, faite avant execute(), servait l'appel sur
    // l'hôte PUIS laissait execute() prendre une interruption en attente : le PC
    // empilé désignait encore l'opcode magique, rejoué au rte → un Fread servi deux
    // fois, un bloc de fichier sauté en silence (TOSFC, Verify sur C:).
    bool illegalOpcodeHook(moira::u16 opcode) override {
        auto* nf = g_cur->nf;
        if ((opcode == 0x7300 || opcode == 0x7301) && nf && nf->enabled) {
            const auto cycles = g_cur->sched ? g_cur->sched->liveNow() : busOfClock(getClock());
            setD(0, uint32_t(nf->invoke(opcode == 0x7300, getSP(), superNow(), uint32_t(cycles))));
            if (nf->exiting || nf->reboot || nf->debugger) g_cur->endSlice = true;
            return true;
        }
        if (opcode < 0x0008 || opcode > 0x000A || !g_cur->bus || !g_cur->bus->gemdos)
            return false;
        const moira::u32 pc0 = g_cur->bus->normalizeAddress(getPC0());
        if (pc0 < 0xFA0000 || pc0 >= 0xFC0000) return false;
        // Les accès bus du pilote hôte sortent en Master/hôte dans la carte de chaleur.
        Bus::HeatHostScope hostActor(*g_cur->bus);
        // Filet : les primitives de GemdosHd sont non-fautives (checkArea) ; une
        // BusError qui s'échapperait (régression future) abandonne l'appel au lieu
        // de devenir une bus error invitée sur un opcode de cartouche.
        try { return g_cur->bus->gemdos->handleOpcode(opcode); }
        catch (const moira::BusError&) { return true; }
    }

    // ---- Traçage des exceptions de groupe 0 (bus error / address error) --------
    void willProcessFault(const moira::StackFrame& frame) override {
        g_cur->faultAddr = frame.addr;
        g_cur->faultPc = getPC0();
        g_cur->faultWrite = cpu32() ? frame.write : !(frame.code & 0x10);
        g_cur->faultValid = true;
    }
    // Moira encadre la construction de la trame de groupe 0 par ces deux
    // délégués. didHaltCPU peut ainsi nommer le vecteur dont la prise a échoué.
    void willExecute(moira::M68kException exc, moira::u16 vector) override {
        g_cur->fetched = true;             // pas de recouvrement (core/Overlap030.hpp) à travers une exception
        g_cur->stepOutReturning = false;
        // Observation de l'hôte (--console-log) : ses lectures de pile ne sont pas des
        // accès du CPU émulé, la carte de chaleur ne les voit pas.
        if (exc == moira::M68kException::TRAP && g_cur->trapObserver) {
            Bus::HeatPause pause(*g_cur->bus);
            g_cur->trapObserver(vector);
        }
        if (exc == moira::M68kException::BUS_ERROR ||
            exc == moira::M68kException::ADDRESS_ERROR) {
            g_cur->grp0Vector = int(vector);
            // Carte de chaleur : l'instruction fautive n'est pas marquée Exec.
            if (g_cur->heatExec) g_cur->heatExec->pending = false;
        }
    }
    void didExecute(moira::M68kException exc, moira::u16) override {
        if (exc == moira::M68kException::BUS_ERROR ||
            exc == moira::M68kException::ADDRESS_ERROR) g_cur->grp0Vector = 0;
    }

    // ---- Halt du 68000 -------------------------------------------------------
    // Moira notifie ce hook depuis halt() (Moira.cpp:511-518), appelé par les
    // catch DoubleFault/AddressError/BusError de processException (Moira.cpp:457-479)
    // et par le catch(...) de reset() (Moira.cpp:236-239). NeoST s'y arrêtait en
    // SILENCE : l'écran se fige définitivement et RIEN n'explique pourquoi. Hatari,
    // lui, l'annonce — gui-sdl/dlgHalt.c:66-71 journalise « Detected double
    // bus/address error => CPU halted! » (puis quitte sous --run-vbls, ou ouvre un
    // dialogue reset chaud/froid/débogueur/quitter). On porte l'INFORMATION, pas la
    // boîte de dialogue.
    //
    // Cas concret : Stardust (jeu STE) lancé sur ST lit $FFFF8900 (son DMA STE,
    // absent du ST) → bus error ; le handler du TOS recharge ensuite un A7 IMPAIR
    // depuis une pile utilisateur corrompue et le push suivant prend une erreur
    // d'adresse avec SSP impair = double faute ([B] M68000UM Rev 8 § 6.3.10, p. 6-19 : erreur
    // d'adresse pendant l'exception d'une bus error, « the processor is halted » ; porte Hatari
    // [D] newcpu.c:3087-3091 @ f0736b24, porte Moira MoiraExceptions_cpp.h:281-282). Le halt lui-même est FIDÈLE
    // (mesuré : même instruction que Hatari) — seule l'observabilité manquait.
    //
    // La dernière faute conserve le PC de l'instruction et l'adresse du
    // transfert. Sur les doubles fautes de Stardust, Pacemaker et Faster Atari,
    // Moira 6 garde en PC0 le MOVE.L qui écrit sur la pile.
    void didHaltCPU() override {
        const bool tt = cpu32();
        const char* model = modelName();
        if (g_cur->inReset) {
            neost::log::err(
                "[cpu] %s halted: reset vector fetch failed (SSP/PC unreadable).\n", model);
            return;
        }
        // A42 : on NOMME la faute quand on l'a. `faultAddr/faultPc` sont ceux du
        // DERNIER accès fauté — celui qui a provoqué la double faute. Hatari, lui,
        // journalise la PREMIÈRE (celle dont l'exception a pu être prise) et se tait
        // sur la seconde, puisque son `cpu_halt` sort avant le Log_Printf
        // ([D] newcpu.c:3097 @ f0736b24). Les deux adresses peuvent donc différer : pour voir
        // toute la chaîne, armer NEOST_FAULT_TRACE.
        if (g_cur->faultValid)
            neost::log::err(
                "[cpu] %s halted: double bus/address error while taking exception "
                "vector %d (SSP=$%08X).\n"
                "      Last fault: %s at address $%08X, PC=$%0*X.\n"
                "      The emulated machine is frozen until reset.\n",
                model, g_cur->grp0Vector, static_cast<unsigned>(getSP()),
                g_cur->faultWrite ? "writing" : "reading",
                static_cast<unsigned>(g_cur->faultAddr),
                tt ? 8 : 6, static_cast<unsigned>(g_cur->faultPc & g_cur->bus->addressMask()));
        else
            neost::log::err(
                "[cpu] %s halted: double bus/address error while taking exception "
                "vector %d (SSP=$%08X).\n"
                "      The emulated machine is frozen until reset.\n",
                model, g_cur->grp0Vector, static_cast<unsigned>(getSP()));
    }

    [[noreturn]] void raiseBusError(moira::u32 addr, bool write, bool external) const {
        // A42 : on RETIENT la faute (adresse, PC, sens) — c'est tout ce qui manquait
        // pour nommer un halt. Port de l'esprit d'Hatari, qui garde ses
        // `last_fault_for_exception_3` / `last_writeaccess_for_exception_3` et les
        // affiche à la prise de l'exception ([D] newcpu.c:3086 @ f0736b24).
        g_cur->faultAddr  = addr;
        g_cur->faultPc    = getPC0();
        g_cur->faultWrite = write;
        g_cur->faultValid = true;
        // ⚠ Journal OPT-IN (`NEOST_FAULT_TRACE`), pas par défaut. Hatari, lui, affiche
        // chaque bus error en WARN et doit filtrer les SONDAGES matériels du TOS par une
        // liste blanche d'adresses (M68000_IsVerboseBusError, [D] m68000.c:572-621 @ f0736b24) — la
        // détection de machine en produit des dizaines par boot. On choisit le silence
        // par défaut plutôt qu'une liste blanche à maintenir : la faute est de toute
        // façon nommée là où elle compte, dans le message de halt.
        static const bool trace = neost::env::get("NEOST_FAULT_TRACE") != nullptr;
        if (trace)
            neost::log::err("[cpu] bus error %s at address $%08X, PC=$%0*X\n",
                            write ? "writing" : "reading",
                            static_cast<unsigned>(addr),
                            cpu32() ? 8 : 6,
                            static_cast<unsigned>(getPC0() & g_cur->bus->addressMask()));
        // Le chemin mémoire de Moira complète la trame en fonction du mode
        // d'adressage et du mot fautif. Un appel extérieur (GEMDOS) saute ce chemin.
        if (!external || cpu32()) throw moira::BusError(addr);
        moira::StackFrame f{};
        const moira::u16 ird = getIRD();
        // code = IR(15..5) | function-code(2..0) | bit4 R/W (1 = lecture sur 68000).
        f.code = (ird & 0xFFE0) | getFC() | (write ? 0 : 0x10);
        f.addr = addr;
        f.ird  = ird;
        f.sr   = getSR();
        // [D] fx68k @ 0602ee46, double_fault_vec : pour MOVE.W absolu long,
        // le PC empilé désigne la suite du flux (IRC), ici $103C.
        // [B] M68000 User's Manual, Rev. 8 (1993), p. PDF 109 (6-16), § 6.3.9.1 : PC empilé
        //     « advanced 2–10 bytes beyond the address of the first word » ; il ne fixe pas la valeur.
        f.pc   = reg.pc;
        f.fc   = getFC();
        f.ssw  = f.fc;
        throw moira::BusError(f);
    }

    // Déclenche la bus error, SAUF si une faute est déjà en cours (double bus
    // fault pendant l'empilement de trame) → on halte le CPU comme le vrai 68000,
    // au lieu de relancer une exception (qui aborterait l'hôte). Renvoie true si
    // halté (l'appelant doit alors fournir une valeur neutre).
    //
    // ⚠ Il faut LEVER DoubleFault, pas seulement poser le drapeau HALTED : poser un
    // drapeau ne dérobine pas la séquence en cours. execBusError poursuivait ses 7
    // empilements (absorbés en silence), puis jumpToVector<C>(2) lisait RÉELLEMENT le
    // vecteur et préfetchait — soit 3 accès bus APRÈS la faute, là où le vrai 68000
    // assère /HALT au deuxième échec et ne fait plus un seul cycle. Le throw remonte
    // jusqu'au catch(DoubleFault) de Moira::processException, qui appelle le vrai
    // halt(), qui conserve PC0, remet le PC interne à PC0 + 2 et appelle didHaltCPU().
    // `size` (1/2/4) : largeur de l'accès CPU refusé par busFaultN ; 0 pour une faute
    // levée par un périphérique, déjà notée par le chemin lent du Bus.
    bool faultOrHalt(moira::u32 a, bool write, bool external = false, unsigned size = 0) const {
        if (write && !external && g_cur->bus->falconSilentWrite(a)) {
            const_cast<NeostMoira*>(this)->sync(4);   // le cycle est acquitté, rien n'est écrit
            return true;
        }
        // Carte de chaleur : l'accès qui faute (écriture en ROM, E/S absente,
        // protection superviseur) est enregistré à l'adresse visée. Chemin froid.
        if (size && g_cur->bus->heatSink()) g_cur->bus->heatNoteAccess(a, size, write, true);
        // [B] Atari TT030 Field Service Manual §2.2.5.3 et schéma
        // C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 : TTSCU, CLK16E,
        //     /BERR après 16 µs
        // sans terminaison. 256 cycles SCU = 128 cycles du bus d'émulation.
        // Un refus de protection ou une faute logicielle externe n'attend pas.
        // Falcon : [D] le COMBEL répond en 6 horloges aux adresses qu'il sait vides, et laisse passer 256 horloges
        //     (130 à 8 MHz) devant une adresse du SDMA sans réponse, ou partout en mode de bus STE (netlist,
        //     docs/COMBEL_NETLIST.md @ v0.1). [B] Atari, « Falcon030, Section Two », 18 septembre 1992 (techpubs,
        //     PGSTREAM/TEXT/F03021.TXT, sha256 ca58a28a…), § 2.1.5.3 : « not concluded within 16 micro seconds
        //     (programmable to 32usec) ». Le bit 7 de $FF8007 le double : [A] czietz, Atari-Forum p484249.
        // La PMMU lève ses propres exceptions avant l'appel du cycle physique.
        // [B] Mega STE : même SCU, sources plus bas. [F] Fautes de protection : /BERR du GSTMCU n'étant
        // pas relié, elles viendraient aussi du SCU et dureraient autant ; tranché par une écriture en
        // ROM chronométrée au Timer A sur un Mega STE.
        // Sur Mega STE, une faute levée par un registre (octet en $FF8604) est la même absence de /DTACK.
        const bool scuTimeout = g_cur->bus->machine == MachineType::MegaSte ||
                                (g_cur->bus->machine == MachineType::Tt && !external) ||
                                (g_cur->bus->machine == MachineType::Falcon && !external && g_cur->bus->falconSlowBerr(a));
        if (scuTimeout && !g_cur->bus->protectedBusCycle(a, write))
            const_cast<NeostMoira*>(this)->sync(cpuTicks(g_cur->cpuMul,
                g_cur->bus->machine == MachineType::Falcon ? g_cur->bus->falconBerrBusClocks() : 128));
        if (g_cur->inBusError) {
            g_cur->faultAddr = a;
            g_cur->faultPc = getPC0();
            g_cur->faultWrite = write;
            g_cur->faultValid = true;
            throw moira::DoubleFault();
        }
        g_cur->bus->megaSteCacheFlushIfEnabled();   // [B] PAL U2 : CTROUT = CTRIN * /CACHE_EN * BERR (RSTBS.DOC, sha256 88e66a59…, cf. Bus.cpp)
        g_cur->inBusError = true;
        // Chien de garde /BERR du GST MCU (netlist 4081P11) : compteur 7 bits à 8 MHz,
        // tenu à zéro tant que /AS est inactif ; /BERR tombe au 64ᵉ front après /AS.
        // Le cycle bus attend donc 64 cycles de plus qu'un accès normal de 4 (cf. kBerrTimeoutWait). STE : netlist. ST et Mega ST : [B] Atari, « Atari MegaST Bus »
        // (texte du 9 mai 1991, DOIT_ST § 3.11, mikrosk.github.io/doitarchive/doit_st/030b.htm,
        // relu le 2026-11-11) : « The ST will automatically generate this signal [BERR] if a
        // bus cycle does not complete within 64 clock cycles. »
        // Mega STE : [B] schéma rév. 2 (sha256 db281030…) f. 5 et 8 : /BERR du GSTMCU n'atteint pas
        // le 68000, le SCU U801 (CLK16) tient XBERR ; Atari, spécification du SCU (techpubs,
        // PGSTREAM/TEXT/SCU.TXT, sha256 0648ebfa…) : bas après 256 horloges d'/AS bas, soit
        // environ 128 cycles de bus, comptés plus haut avec le TT. [D] Hatari n'en compte aucune
        // (M68000_BusError, m68000.c:630 @ 36a8acf0).
        if (g_cur->bus->machine != MachineType::MegaSte && !machineHas68030(g_cur->bus->machine))
            const_cast<NeostMoira*>(this)->sync(kBerrTimeoutWait);
        raiseBusError(a, write, external);            // [[noreturn]] : lève moira::BusError
        return true;                        // inatteignable
    }

    // ---- Mega STE 16 MHz : accès mémoire cadencés bus + cache 16 Ko ------------
    // Port des mem_access_delay_*_megaste_16 de Hatari. Moira facture déjà 4 cycles
    // CPU par accès bus ; à 16 MHz un accès RAM ST réel en coûte 8 (le bus reste à
    // 8 MHz) APRÈS attente du créneau CPU/Shifter (le GSTMCU partage la RAM par
    // créneaux de 4 cycles bus = 8 cycles CPU 16 MHz). D'où : attente d'alignement
    // + 4 cycles additionnels, sauf hit du cache 16 Ko (RAM rapide dédiée, 4 cycles
    // = rien à ajouter).
    // ROM, cartouche et E/S : cycle de bus à 8 MHz aussi, soit huit cycles CPU, sans le créneau de la RAM.
    // [A] rapporté : exxos, GEMBench 6, jeux MSTEB16 et MSTEB16C (tools/run_gembench.py). La lecture de la ROM prend 74,58 s
    //     à 16 MHz sans cache et 74,59 s à 8 MHz ; les 26 temps des deux jeux tombent à 1,1 % près, dont 22 à 0,5 %, contre
    //     41 % d'écart au pire avec la ROM et les E/S à plein débit. Avec la ROM seule ralentie, les essais du VDI restent 1 à 2 %
    //     trop rapides.
    // [A] DarkLord, Mega STE, BLITTIME d'Anima (Atari-Forum p504508) : écritures en RAM et dans les registres du
    //     blitter, à 16 MHz avec et sans cache, 65 profils à 0,08 % près au pire (tools/run_blittime.py). La boucle à vide
    //     donne 5,007 µs en RAM et 4,383 en E/S avec le cache ; Hatari compte la seconde 23 % trop courte.
    // [B] Équations d'Atari : aucune PAL n'écourte ces cycles. U12 (CCTL.DOC) ne sert que le cache ; XDTACK vient du
    //     système à 8 MHz, ou de U407 (CLKCTL16.DOC) et UA03 (SCCCTL.DOC) pour leurs registres.
    // [D] Hatari @ f0736b24, m68000.c:1470, les compte à quatre cycles : écart voulu, docs/HATARI_DIVERGENCES.md.
    // [B] Schéma Mega STE rév. 2 (sha256 db281030…) f. 1 : données U004/U005 (deux 8 K × 8,
    //     adressées par A1-A13), étiquettes U008/U009 (A14-A23) : 8192 lignes d'un mot, à
    //     correspondance directe. Atari MegaSTe Service Manual § 2.2.5 (techpubs,
    //     PGSTREAM/MEGASTE/MEGASERV.TXT, sha256 255b1a59…) : un hit se fait « at zero wait
    //     states and without taking a cycle on the system bus » à 16 MHz.
    bool superNow() const { return (getSR() & 0x2000) != 0; }

    // Remplissage du cache par une lecture, RAM ou ROM. Le bus porte le MOT entier : la ligne reçoit le mot pair complet.
    // [B] Équations d'Atari de la PAL U12 (C301905-001, CCTL.DOC, archive.org atari-hq-archive-1, sha256 be03e46e…) : toute
    //     lecture, octet compris, écrit les deux octets et l'étiquette ; une écriture d'octet ne touche que le sien, et
    //     seulement sur MATCH. Hatari @ f0736b24 ne remplit pas sur un octet lu en ROM : écart voulu.
    void megaSteFill(moira::u32 a, int size, uint16_t v) const {
        const bool super = superNow();
        if (size == 2) { g_cur->bus->megaSteCacheUpdate(a, 2, v, false, super); return; }
        if (!g_cur->bus->megaSteCacheable(a & ~1u, 2, false, super)) return;
        // Relecture interne du mot, pas un second cycle bus : la carte de chaleur ne la compte pas.
        uint16_t line;
        { Bus::HeatPause pause(*g_cur->bus); line = g_cur->bus->read16(a & ~1u); }
        g_cur->bus->megaSteCacheUpdate(a & ~1u, 2, line, false, super);
    }

    moira::u16 readMste16Mhz(moira::u32 a, int size) const {
        a &= 0x00FFFFFF;
        if (g_busDiagPage >= 0) busDiag(g_cur->megaSteAccessHit ? 'h' : 'R', a, getClock());
        uint16_t v;
        if (g_cur->megaSteAccessHit) {
            // Carte de chaleur : un hit du cache ne touche pas le Bus, on note l'accès
            // ici. Ni le cache ni le timing ne changent.
            if (g_cur->bus->heatSink()) g_cur->bus->heatNoteAccess(a, unsigned(size), false, true);
            return g_cur->megaSteAccessValue;
        }
        if (a >= 0x400000) {                 // ROM, cartouche, E/S : bus à 8 MHz, sans créneau
            v = size == 2 ? g_cur->bus->read16(a) : g_cur->bus->read8(a);
            if (g_cur->bus->megaSteCacheEnabled()) megaSteFill(a, size, v);
            const_cast<NeostMoira*>(this)->sync(4);
            return v;
        }
        v = size == 2 ? g_cur->bus->read16(a) : g_cur->bus->read8(a);   // RAM ST, partagée avec le Shifter
        if (g_cur->bus->megaSteCacheEnabled()) megaSteFill(a, size, v);
        // Le cycle RAM dure huit cycles CPU, contre quatre pour un hit/FAST.
        // Le préalignement a déjà eu lieu avant SYNC(2) ; ces quatre cycles
        // supplémentaires passent par sync pour servir PRE_START à l'heure.
        const_cast<NeostMoira*>(this)->sync(4);
        return v;
    }

    void writeMste16Mhz(moira::u32 a, int size, moira::u16 v) const {
        a &= 0x00FFFFFF;
        if (g_busDiagPage >= 0) busDiag('W', a, getClock());
        if (size == 2) g_cur->bus->write16(a, v); else g_cur->bus->write8(a, moira::u8(v));
        if (g_cur->bus->megaSteCacheEnabled())    // write-through : maj du mot déjà caché
            g_cur->bus->megaSteCacheUpdate(a, size, v, true, superNow());
        const_cast<NeostMoira*>(this)->sync(4);
    }

    // Chaque accès CPU abouti latche le « dernier mot du bus de données » dans
    // Bus::cpuDb (≈ regs.db du cœur UAE : mot = valeur, octet = dupliqué sur les
    // deux voies — cf. cpu_prefetch.h). Les lectures en RAM « void » le relisent.
    void latchDb(moira::u16 v) const { g_cur->bus->latchCpuDb(v, busOfClock(getClock())); }
    void latchDb8(moira::u8 v) const { latchDb(moira::u16((moira::u16(v) << 8) | v)); }

    // Aligner le DÉBUT du cycle RAM, avant SYNC(2), comme wait_cpu_cycle_read
    // d'Hatari. Au milieu du cycle, une tranche blitter peut déjà avoir tourné :
    // réaligner alors le callback ajoute une attente parasite après la restitution.
    void alignRamBus(moira::u32 a) {
        if (g_cur->cpuMul != 1 || !g_ramSlot || g_cur->bus->machine == MachineType::Falcon) return;
        // Hors RAM, seuls $FF8920-$FF893F du STE passent par le même créneau (SMAPB). $FF8240-7F
        // aussi (VMAPB), mais Shifter::syncCpuBus l'aligne lui-même, à la date qu'il observe.
        // [B] ST-4081 feuilles 19 et 21 (ST4081S.PDF, sha256 935c4dd9) : CMAP cadencé par CYCSEL, comme RAMSEL.
        // Feuille 5, porte P5068 : SMAPB = FF8XXX, A11, A8 et A5 à 1, A10, A9, A7 et A6 à 0.
        // Latence relevée sur le RTL (gstmcu @ 4a6db7cc) par Vste_tb --dtack. [D] Hatari @ f0736b24 ne
        // l'aligne pas. [F] Mega STE sans netlist : suit le STE ([B] schéma rév. 2, sha256 db281030…,
        // f. 5 : il porte aussi un GSTMCU, U501 ; rien n'y dit si c'est la même révision).
        if (a >= 0x400000u && ((a & 0xFFFFE0u) != 0xFF8920u || !machineIsSte(g_cur->bus->machine))) return;
        const int slot = int((getClock() + g_cur->cpuBias + g_ramSlotPhase) & 3);
        if (slot) {
            if (g_cur->bus->blitterWinEnd >= 0) sync(4 - slot);
            else setClock(getClock() + (4 - slot));
        }
    }

    // DIAG (NEOST_BUS_DIAG=<pc-hex-préfixe-8bits>) : séquence bus (addr, horloge mod 4)
    // de chaque accès CPU quand PC0 est dans la page donnée — traque de phase créneau.
    void busDiag(char k, moira::u32 a, moira::i64 c) const {
        if (g_busDiagPage < 0) return;
        const moira::u32 pc = getPC0() & 0xFFFFFFu;
        if ((pc >> 8) != (moira::u32)g_busDiagPage) return;
        neost::log::err("[BUS] %c pc=%06x a=%06x c=%lld m4=%d\n",
                        k, pc, a & 0xFFFFFFu, (long long)c, (int)(c & 3));
    }
    // Fin de cycle bus : /UDS remonte pour tout accès mot, ou octet à adresse PAIRE.
    // C'est l'horloge de la clé Cubase 2 (PAL16R8), qui voit CHAQUE cycle du CPU —
    // fetchs compris. Un seul test de bool quand aucune clé noire n'est branchée.
    void udsDone(moira::u32 a, int size) const { if (g_cur->bus->udsObserved && (size == 2 || !(a & 1))) g_cur->bus->udsCycle(a); }

    // ---- Port hôte du DSP56001 du Falcon ($FFA200-$FFA207) : cycles d'un port 8 bits ----
    // Largeur. [B] Schéma Falcon030 rév. A (Atari Microsystems, 1992), lu sur image : feuille 11,
    //   D31-D16 du MC68LC030 (U7) sont DATA15-DATA0 ; feuille 13, HD0-HD7 du DSP56001 (U38)
    //   sont DATA8-DATA15, soit D24-D31, et HEN vient de XDSP_CS. [B] Service Guide C303062-001
    //   § 2.1.8.5 : la GAL U44 produit le Chip Select du DSP et DSACK0. [B] MC68030 UM, 3e éd.,
    //   § 7.2.1 et tableau 7-1 : DSACK0 seul = port de 8 bits, câblé sur D24-D31 ; un mot y
    //   demande deux cycles, un mot long quatre. D'où DSACK_8 dans dsack() : Moira découpe
    //   l'opérande et chaque octet arrive ici. [D] Hatari falcon/dsp.c:851-900 @ a03cd7c3
    //   (« accessed by the 68030 in Byte mode ») : idem.
    // Durée. [B] MC68030 UM § 7.2.8 : un cycle terminé par DSACKx dure au moins trois
    //   horloges ; le processeur ajoute des attentes, une horloge à la fois, tant que DSACKx
    //   n'est pas reconnu. Schéma rév. A feuille 11 (lu sur image) et [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…)
    //   f. 12 (p. PDF 166) : STERM (br. 131) est tirée au +5 V par R199 4,7 k sans autre
    //   liaison, aucun cycle synchrone de deux horloges n'existe sur le Falcon. [B] UM § 11.6 : les tables
    //   d'instructions supposent un cycle de deux horloges par opérande, et § 11.5 : les
    //   attentes s'ajoutent au temps de l'instruction. On ajoute la durée des cycles de lecture ou d’écriture,
    //   moins les deux horloges que la table compte déjà pour l'opérande.
    // Écriture à 16 MHz [A/F]. Nimbench donne 4/7/13 horloges par accès en rafale
    // de 8/16/32 bits. [A] DSACK0_stock.jpeg (David, DFB wiki, DSP) : sur un long,
    // les fronts descendants sont espacés d'environ 187 ns, soit trois horloges.
    // [F] Le partage entre occupation du bus et temps interne reste
    // estimé. Pour le MOVE.W mémoire → TXM/TXL, DSPBench contraint le flux depuis
    // la ST-RAM ; le cas 5 et Warum contraignent aussi les mots servis par le cache.
    // Les coûts ci-dessous sont effectifs, voir docs/PERFORMANCE.md.
    //   [D] Hatari falcon/dsp.c:871,897 @ a03cd7c3 ajoute M68000_WaitState(4) par octet après
    //   le premier ; son profileur y mesure 11,6 horloges par `move.w (a1)+,(a3)` en cache
    //   (Hmmm) et 21 par `move.l d0,$ffffa204.w` (Warum).
    // Date. Les attentes sont payées AVANT l'accès : le DSP (Bus::wrDsp, Machine::syncDsp)
    //   voit chaque octet à la fin de son propre cycle, TXL d'un `move.l` trois cycles après
    //   TXH. Le reste de l'instruction (calcul d'adresse, lecture de la source) est compté
    //   en bloc à la fin par Moira : la date garde ce retard-là ([F], au plus le temps de
    //   table de l'instruction ; Hatari, qui fait tourner son DSP après l'instruction, le
    //   garde entier).
    // Lecture sur le 030 de série : le minimum DSACK de trois horloges reproduit les
    // lectures brutes 16 et 24 bits de DSPBench (3,326 et 3,049 Mo/s sur le fer).
    // Cette validation porte sur le débit de la boucle, pas sur le front de DSACK.
    enum class DspAccess { Read, Write };
    static constexpr int kDspMinClocks = 3;
    static constexpr int kDspBaseClocks = 5;
    static constexpr int kDspWriteContinuationClocks = 4;
    static bool falconDspHost(moira::u32 a) {
        // Préfiltre sur l'adresse brute, avant normalizeAddress (appelé à chaque accès) :
        // la normalisation rend soit l'adresse entière, soit ses 24 bits bas (repli 24 bits,
        // image $FFxxxxxx, banques 0 et 15 du DFB1), soit une adresse >= $01000000 (RAM
        // rapide du DFB1 et ses miroirs, registre $F1DFB0 de la carte). Un résultat dans
        // $FFA200-$FFA207 exige donc ces mêmes 24 bits bas.
        if ((a & 0x00FFFFF8u) != 0x00FFA200u) return false;
        return (g_cur->bus->normalizeAddress(a) & ~7u) == 0xFFA200u && g_cur->bus->machine == MachineType::Falcon;
    }
    bool calibratedDspWrite(moira::u32 a) const {
        if (!(a & 4u)) return false; // registres de contrôle, hors des mesures
        const unsigned sizeCode = executingOpcode_ >> 12;
        if (sizeCode >= 1 && sizeCode <= 3 && (executingOpcode_ & 0x01F8) == 0x0080)
            return true; // MOVE.B/W/L Dn,(An)
        // MOVE.W (An) ou (An)+ vers (Am), aux deux octets TXM/TXL. La lecture
        // physique de ST-RAM a déjà payé ses cycles. Sur un hit du cache D, aucun
        // cycle de lecture du même opérande ne figure dans la trace du bus.
        const CpuState& s = *g_cur;
        return (a & 6u) == 6u && (executingOpcode_ & 0xF1F0) == 0x3090 &&
               s.b030Seq == s.instrSeq && s.b030Kind == 1 && s.b030Op + 1 == operandSeq &&
               bus030Region(s.b030Next - 1) == Bus030Region::StRam;
    }
    // Flux séquentiel : le bus lit deux mots pour remplir l'entrée du cache D.
    // [B] MC68030 UM § 11.1 et § 11.2.5.2 : la lecture en cache peut
    // recouvrir une écriture en attente. [F] Gain de 2 horloges par paire.
    // Borne haute : Warum et Autowaschen Verboten (Lazer, Falcon) émettent sans poignée de main vers une boucle DSP de
    // 26 Tc par mot (P:$25A8), plus ses interruptions. À 2,5, le flux de Warum tenait 25,8 Tc par mot avant la perte
    // d'un mot, et les deux démos se figeaient (29 au 30 décembre 2026). Reste DSPBench 3.0b, 2,8 % trop lent en TX à 2 : à chercher ailleurs.
    // Tranché par : CPUCLK, AS et DSPDS relevés sur Falcon pendant des MOVE.W consécutifs, cache D actif puis inactif.
    void dspStreamWriteComplete(moira::u32 a) {
        auto& s = *g_cur;
        if ((executingOpcode_ & 0xF1F8) != 0x3098 || !iCache.active || !dCache.active) return;
        const uint32_t after = getA(executingOpcode_ & 7); // (An)+ déjà incrémenté
        if (s.dspStreamWord && s.dspStreamSeq == s.instrSeq && dataCacheHit &&
            s.dspStreamWord == after - 2) {
            budget.penalty -= 2;
        }
        if (s.b030SecondRead && (after & 3) == 2 && calibratedDspWrite(a)) {
            s.dspStreamWord = after;
            s.dspStreamSeq = s.instrSeq + 1;
        }
    }
    void dspHostCycles(moira::u32 a, int bytes, DspAccess access) const {
        // Un octet prolonge l'opérande précédent s'il suit l'octet précédent sans que
        // l'horloge ait bougé : entre deux instructions, Moira compte toujours la table.
        const bool more = operandSeq == g_cur->dspOperand && a == g_cur->dspNextAddr
                       && getClock() == g_cur->dspStamp;
        auto* self = const_cast<NeostMoira*>(this);
        if (access == DspAccess::Read) g_cur->dspReadSeq = g_cur->instrSeq;
        self->blitterAccessBegin();          // cycle sur le bus, vu du blitter : cf. bus030Cycle
        int duration = kDspBaseClocks * bytes;
        if (!g_cur->card040 && g_cur->cpuMul == 2) {
            if (access == DspAccess::Read || calibratedDspWrite(a)) {
                duration = kDspMinClocks * bytes;
            } else {
                duration = kDspWriteContinuationClocks * bytes;
                if (!more) duration += kDspBaseClocks - kDspWriteContinuationClocks;
            }
        }
        if (g_cur->bus->falconDfb1()) {
            self->dfbBridgeWait(duration, more ? 0 : 2);
            self->blitterAccessEnd();
            return;
        }
        if (trace030Access()) {
            std::fprintf(stderr, "HT030 DSP clk=%lld addr=%08X %c bytes=%d duration=%d tableCredit=%d lastReadHit=%d carry=%d\n",
                         static_cast<long long>(getClock()), unsigned(a), access == DspAccess::Write ? 'W' : 'R',
                         bytes, duration, more ? 0 : 2, int(dataCacheHit), int(budget.accumulated));
        }
        if (more && access == DspAccess::Write && (a & 7) == 7 &&
            g_cur->cpuMul == 2 && !g_cur->card040)
            self->dspStreamWriteComplete(a);
        self->sync(duration - (more ? 0 : 2));
        self->blitterAccessEnd();
    }
    void dspHostDone(moira::u32 a, int bytes) const {
        g_cur->dspOperand = operandSeq;
        g_cur->dspNextAddr = a + moira::u32(bytes);
        g_cur->dspStamp = getClock();
    }
    // ---- Cycles de bus du 68030 (TT, Falcon) : durée de chaque cycle physique ----
    // Ce que Moira compte. [B] MC68030 User's Manual, 3e éd. (1990), § 11.3.1 et 11.3.3 : les
    //   tables d'instructions (§ 11.6) supposent que tout cycle de bus dure deux horloges, sur
    //   un port de 32 bits. Moira date l'instruction par cette table, en fin d'instruction
    //   (CYCLES_68020), plus une pénalité par mot long d'instructions lu hors du cache : 2
    //   horloges, et 4 de plus sur un port étroit, soit 3 par mot (MoiraDataflow_cpp.h,
    //   readInstr). Un opérande de données n'y coûte rien de plus que ses 2 horloges, quelle
    //   que soit sa largeur, et les rafales de remplissage ne coûtent rien.
    // Ce qu'il faut ajouter. [B] UM § 11.5 : les attentes d'un cycle de données s'ajoutent au
    //   temps de l'instruction, une par horloge. bus030Cycle compte donc, pour chaque cycle
    //   physique, sa durée réelle moins ce que la table en a déjà compté : 2 pour le premier
    //   cycle d'un opérande, 0 pour sa suite (second mot d'un mot long sur un port de 16 bits,
    //   octets d'un port de 8 bits), 3 pour un mot d'instructions sur port étroit, 2 pour un
    //   mot long d'instructions sur port de 32 bits, 0 pour un battement de rafale.
    // [F] Recouvrement. [B] UM § 11.2.5.2 et 11.5 règle 3a : une écriture passe par un tampon
    //   et ses attentes vont à la queue de l'instruction, que la suivante peut recouvrir.
    //   NeoST les compte en entier, comme Moira ne compte aucun recouvrement : majorant de la
    //   durée d'une écriture suivie de calcul interne. Tranché par : une boucle d'écritures
    //   suivies d'instructions internes chronométrée sur la machine.
    // Suite d'opérande. [B] UM § 11.6 : la table compte deux horloges par transfert
    //   d'opérande ; § 7.2.3 (tableau 7-6) : sur un port étroit, le reste d'un opérande se
    //   transfère par des cycles de plus, que la table ne compte pas. Le cœur numérote chaque
    //   transfert d'opérande (Moira::operandSeq, patch NeoST) : un cycle n'est la suite du
    //   précédent que s'il porte le même numéro, à l'adresse suivante, dans le même sens. Deux
    //   opérandes consécutifs en mémoire (CMPM (An)+,(An)+, MOVEM, piles de trames) coûtent
    //   chacun leurs deux horloges de table (avant le 2026-12-05 : 2 de trop par opérande
    //   après le premier).
    // [D] Hatari cpu/newcpu.c:9665-9900 @ a03cd7c3 (mem_access_delay_*_ce020, --cpu-exact) :
    //   ST-RAM (CE_MEMBANK_CHIP16, y compris sur TT, cpu/memory.c:1640) alignée sur 4 puis 3
    //   horloges par mot (cpu/custom.c:271-365) ; ROM, E/S et TT-RAM 3 horloges par cycle
    //   (CPU020_MEM_CYCLE, cpu/newcpu.h:137). Plus rapide que le Service Guide du Falcon, et
    //   la ST-RAM du TT y fait 16 bits contre 32 au manuel TT : non suivi.
    // Paiement AVANT l'accès, comme le port hôte du DSP : le périphérique voit l'accès à la
    //   fin de son cycle. Le reste de l'instruction reste compté en bloc à la fin.
    // Les attentes propres à une puce (MFP, PSG, ACIA, port hôte du DSP) s'ajoutent à part
    //   (addMfpWaitCycles…, dspHostCycles) ; la contention vidéo de la ST-RAM du Falcon est calculée
    //   par Videl::ramWait16 ([B] Service Guide § 2.1.8 : la vidéo insère des attentes en tenant
    //   DTACK ; leur nombre dépend du débit du VIDEL, [F]).
    // Qui termine le cycle d'une puce 68000 sur TT et Falcon (2026-12-05) :
    //   [B] Falcon030 Service Guide C303062-001 § 2.1.5.5 : le COMBO décode les sélections des
    //   6850, du MFP, du PSG ; § 2.1.8.1-2.1.8.5 : ces « 68000 type devices » sont sur un bus
    //   68000 (UDS, LDS et VMA par la PAL U62), BMODE par U68 (« typically require an extra
    //   clock cycle »), DTACK et DSACK1 par la PAL U63, DSACK0 par la GAL U44 ; tableau des
    //   broches du 68901 : DTACK est une sortie du MFP ; § 3 (dépannage du port série, p. 67) :
    //   « If DS and CS […] are active and DTACK is not being asserted, the MFP could be bad »
    //   (la PAL U63 relaie donc le DTACK du MFP). [B] TT030 Field Service Manual rév. B
    //   § 2.2.8.5 : le MCU sélectionne 6850, 68901 et PSG et « receives signals from the MFP,
    //   DMA, and Memory Controller to synchronize data transfers ». Le cycle d'E/S du 68030
    //   attend donc l'acquittement de la puce elle-même, comme sur le ST : l'attente propre
    //   s'AJOUTE au cycle de 4 horloges, elle ne le remplace pas.
    //   [B] MC68901 Data Sheet (jan. 1984) § 7.7, lignes 4, 5 et 21 : le DTACK du MFP suit le
    //   front descendant de son horloge (CS 50 ns avant, DTACK au plus 220 ns après), horloge
    //   de 250 ns au moins ; l'attente tient donc entre ~50 et ~520 ns selon la phase, en
    //   temps, quel que soit le processeur. [D] Hatari src/mfp.c:2149 @ a03cd7c3
    //   (M68000_WaitState(4), ST) : 500 ns, gardés tels quels (4 cycles de 8 MHz, ×cpuMul).
    //   [B] Schéma Falcon030 rév. A (Atari_Falcon030_Schematic_RevA.pdf, sha256 4b376495),
    //   f. 2 : MC68901 U31, CLK = CLK4, CS = XMFPCS, DS = XLDS, DTACK → EDTACK ; f. 3 : CLK4
    //   (broche 193) et MFPCS (197) sortent du COMBEL U56. Le Falcon attend donc le DTACK du
    //   MFP cadencé à 4 MHz (≤ 220 ns après le front descendant qui reconnaît CS, § 7.7).
    //   [B] Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992, sha256 05c2d222) § 2.1.5.4 :
    //   le COMBO tire du 32 MHz les horloges de 16, 8, 4 MHz et 500 kHz ; § 2.1.8.2 : la PAL
    //   U63 produit le DTACK vers le système et DSACK1 (pas d'équations dans le guide).
    //   [C] GAL du Falcon lues dans les puces par L. Amsdon (F030_GALs_Amsdon.zip, SHA-256 45f563b9), qui
    //   confirment les listings de R. Czuba (1997, F030_GALs_Czuba.zip, bead7487) : U68 DLYAS = AS retardé
    //   de deux fronts d'horloge (réserve : ce relevé-là est peut-être une copie) ; U63 DSACK1 = DTACK du
    //   COMBEL ou du MFP (EDTACK) · DLYAS, COMBINATOIRE ; U62 LDS/UDS combinatoires. D'où un
    //   cycle d'E/S de 4 horloges au moins ([B] MC68030 UM § 7.3, DSACK échantillonné aux
    //   fronts descendants), et pour le MFP max(4 horloges, DTACK) : l'attente ne S'AJOUTE
    //   PAS sur le Falcon, contrairement au modèle ci-dessous (4 horloges + 500 ns = 12
    //   horloges). Chiffré le 2026-12-05 (notes r7) : lecture ~5 à 11 horloges, écriture ~6 à
    //   12 (DS en S3), selon la phase de CLK4 et le délai DTACK réel (max 220 ns, typique
    //   inconnu). La fiche SGS-Thomson du MK68901 (p. 21, fig. 21-22) compte le DTACK depuis le
    //   front SUIVANT, soit 4 horloges de plus : les deux lectures encadrent les 12 gardées.
    //   Falcon : tranché le 2026-12-30 par la netlist du COMBEL (addMfpWaitCycles, bus030Clocks).
    //   [F] TT : 500 ns fixes pour le MFP au lieu de la phase de son horloge, et la valeur du PSG,
    //   que le MCU décode (équations absentes). Tranché par : ces équations, ou une boucle
    //   `move.b $fffffa01.w,d0` chronométrée sur un vrai TT.
    enum class Bus030Region : uint8_t { StRam, TtRam, Rom, Io };
    Bus030Region bus030Region(moira::u32 a) const {
        const auto& bus = *g_cur->bus;
        a = bus.normalizeAddress(a);
        if (a < bus.ram.size()) return Bus030Region::StRam;
        if (a - Bus::kTtRamBase < bus.ttRam.size()) return Bus030Region::TtRam;
        if (a - bus.romBase < bus.romWindowSize()) return Bus030Region::Rom;
        return Bus030Region::Io;
    }
    // Durée en horloges du 68030 d'un cycle physique, attente du créneau comprise.
    int bus030Clocks(moira::u32 a, Bus030Region r, bool burstBeat, bool next, bool write) const {
        if (g_cur->bus->machine == MachineType::Falcon) {
            // [B] Atari Falcon030 Service Guide C303062-001 (oct. 1992), § 2.1.4 : « On-board
            //   accesses to RAM are usually four clock cycles long » ; § 2.1.9 : l'interrupteur
            //   U56-1 choisit 0 ou 1 attente pour la DRAM. Quatre horloges = le cycle asynchrone
            //   de trois horloges ([B] MC68030 UM § 7.2.8) et une attente. Schéma rév. A
            //   feuille 11 et rév. L f. 12 (p. PDF 166) : STERM tirée au +5 V par R199,
            //   aucun cycle synchrone.
            // [A] Falcon030 de redpixel, Atari-Forum p484120, capture ID 7 relue le 2026-12-28 : 572 144 des 919 824
            //   cycles sans rafraîchissement ont leurs AS↓ à quatre CPUCLK du suivant, minimum observé, AS bas
            //   trois fronts. Avec l'attente de U56 (p484176, ID 10) : cinq et quatre.
            // ROM : 5 horloges, base de 4 et l'attente d'origine ; un mot long de données en prend 11. [B] Service Guide
            //   § 2.1.3 et 2.1.9 : ROM de 125 ns sur 16 bits, U56-3/4 choisissent 0, 1 ou 2 attentes. [A] rapporté : exxos,
            //   Falcon de série sous TOS 4.04. GEMBench 5 (2018, cf. Bus::rdFalconCfg), 8,235 s avec cette attente et
            //   6,935 s sans : elle vaut une horloge par mot. GEMBench 6, jeu FALCON30 (tools/run_gembench.py) :
            //   47,88 s pour 61 millions de mots longs lus par MOVEM.
            //   [A] Durée sur le bus : même Falcon, capture ID 7, cinq CPUCLK entre deux AS↓ hors ST-RAM (903 502
            //   intervalles sur 1 466 613), aucun plus court.
            // [F] Lecture d'instructions : 4, contre 5 sur le bus. La prélecture du 68030 travaille pendant l'exécution, que NeoST ne
            //   recouvre pas ; à 5, les essais de texte sortent 10 % trop lents, à 4 ils tombent à ±2 %. Tranché par :
            //   une suite de NOP en ROM, cache coupé, chronométrée sur un Falcon.
            // E/S (COMBEL, VIDEL, MFP, PSG, IDE, cartouche) : 4, comme la DRAM. [B] Toolkit Falcon030 v1.1
            //   (2/1/93), Hardware.10 : le cycle du bus dure 4 CPUCLK, DTACK venant avant S5 ; qui en demande
            //   plus doit tirer EXPAND avant la fin de S3. [C] U63, lue dans la puce
            //   (F030_GALs_Amsdon.zip), ne rend DSACK1 qu'après DLYAS, soit deux fronts après AS : 4 est
            //   le minimum. [A] VIDEL, redpixel p484031/484047, prises 4 à 6 : AS bas trois horloges,
            //   minimum de quatre entre AS↓ en lecture et en écriture (docs/BUS_FALCON_MESURES.md).
            //   [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) avec les GAL U62, U63, U67 et U68, 24 à 48 cycles
            //   simulés par puce : registres du COMBEL et du VIDEL, manettes, IDE, 4 horloges ; PSG, horloge temps réel
            //   et SCC, 10 à 16 MHz et 6 à 8 MHz, sans dépendre de la phase ; cartouche, 6 et 4. Le même montage
            //   redonne les durées [A] de la RAM et de la ROM. [F] Le délai propre à chaque porte n'y est pas.
            // [A] Processeur à 8 MHz ($FF8007 bit 0 à 0) : 4 horloges aussi, en ST-RAM comme en ROM. Falcon030 de
            //   redpixel, Atari-Forum p484120 et p484176, captures ID 8, 9 et 11 relues le 2026-12-28 : aucun des
            //   1,4 million d'intervalles entre AS↓ de chaque prise n'est plus court, en mode de bus STE ou non.
            //   [A rapporté] Anima, f030probe (hatari f5d5ba11) : 31/8 d'horloge ajustées à la même vitesse.
            if (r == Bus030Region::Io) {
                const bool slow = g_cur->cpuMul == 1;
                const uint32_t io = a & 0xFFFFFFu;
                if (io >= stmap::CART_BASE && io < stmap::CART_END) return slow ? 4 : 6;
                const uint32_t chip = io & 0xFFFF00u;
                if (chip == 0xFF8800u || chip == 0xFF8C00u || (io & 0xFFFFF0u) == 0xFF8960u) return slow ? 6 : 10;
            }
            if (g_cur->bus->falconDfb1()) {
                // [F] SDRAM : latence du premier STERM et intervalle entre
                // battements (sdram.v, CYCLE_ACCESS_RW/BW1/BW2).
                if (r == Bus030Region::TtRam) return (write || burstBeat) ? 4 : 5;
                return 4; // unités XCPUCLK
            }
            if (g_cur->cpuMul == 1) return 4;
            if (r == Bus030Region::Rom && !instrStreamRead()) return next ? 5 : 6;
            return 4;
        }
        // TT030, processeur à 32 MHz : une horloge = 31,25 ns.
        switch (r) {
        case Bus030Region::StRam: {
            // [B] Atari TT030 Field Service Manual rév. B, § 2.2.4, et TT030 Hardware Reference
            //   Manual (juin 1990), § II.4 : la ST-RAM est partagée entre le processeur et la
            //   vidéo par tranches de 250 ns ; pendant l'affichage le processeur attend la
            //   tranche suivante. 250 ns = 8 horloges.
            // [A] rapporté : lectures et écritures en suite coûtent 500 ns chacune (NemBench, 7,867 des deux côtés,
            //   tools/run_nembench.py ; GEMBench 6, jeux TT16MED et TTNOCACH d'exxos, tools/run_gembench.py). Un cycle
            //   déborde donc sa tranche et manque la suivante. [F] 10 horloges ; tout entre 9 et 14 donne ces débits.
            // [B] Atari, « TT MCU » (techpubs, PGSTREAM/TEXT/MCU.TXT et 4133.TXT) : la mémoire rend 64 bits, et une seconde
            //   lecture à l'adresse suivante sort des verrous. [A] Mêmes relevés : l'effet se voit caches coupés
            //   (14,73 s contre 17 sans verrous), pas cache actif. [F] La demande de rafale du cache en
            //   serait la cause ; 4 horloges depuis les verrous. Les transferts antérieurs de l'instruction incluent leur
            //   part de table, que Moira ne facture qu'en fin d'instruction. Tranché par : le chronogramme du MCU.
            const bool cached = getCACR() & (instrStreamRead() ? 0x001 : 0x100);
            if (!write && !cached && (a ^ 4) == g_cur->ttLatched) { g_cur->ttLatched = 1; return 4; }
            g_cur->ttLatched = write ? 1 : a & ~3u;
            const int phase = int((getClock() + g_cur->cpuBias + g_cur->deferredClocks) & 7);
            return ((8 - phase) & 7) + 10;
        }
        case Bus030Region::TtRam:
            // [B] Manuel TT § II.4 : DRAM de 100 ns en mode quartet, pour les rafales ; confirmé
            //   par la spécification du « TT Fast MCU » (techpubs, PGSTREAM/TEXT/FMCU.TXT, sha256 555ae6f1…).
            // [F] 2 horloges par battement de rafale. Mot long isolé : un cycle
            //   synchrone de 2 horloges ([B] UM § 7.3.4) ne laisse que 47 ns entre l'adresse
            //   et la prise de la donnée ; il faut des attentes devant une DRAM de 100 ns,
            //   qui ne figurent nulle part (XSTERM passe par les PAL U111/U112, feuille 1 du
            //   schéma C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), équations absentes).
            //   [B] Même schéma, f. 11 : la carte TT-RAM reçoit CLK16G (16,1 MHz), pas CLK32 ;
            //   f. 1 : son STERM est rééchantillonné par U111-U116 sur CLK32 tamponné. Déduction :
            //   une rafale ne bat pas plus vite qu'un mot long toutes les 2 horloges du 68030.
            //   Le FMCU compte à 16 MHz ([B] FMCU.TXT, « Refresh time constant »). Mot long isolé : 8 horloges, calées
            //   sur les siennes, [F] ajusté sur [A] rapporté, GEMBench 6 « ALT RAM », jeu TT16MED : 18,7 s, 16,1 ici, 11,4
            //   avec les 4 horloges d'avant. Tranché par : ces équations, ou une boucle chronométrée en TT-RAM.
            if (burstBeat) return 2;
            return 8 + int((getClock() + g_cur->cpuBias + g_cur->deferredClocks) & 1);
        case Bus030Region::Rom:
            // [B] Field Service Manual § 3 (test des ROM) : le MCU met une attente sur les
            //   lectures de ROM, qu'un bit peut ôter. Atari, « Design Specification for TT MCU »
            //   (techpubs, PGSTREAM/TEXT/MCU.TXT, sha256 40d321e2…) : ROM système sur 32 bits, de 200 ns ou mieux.
            //   [B] « TT MCU (rev B) Functional Description » (techpubs, CHIPDOCS/4133.DOC, sha256 6b9dce37…) : le bit 7 de
            //   $FF8001 raccourcit XROM1 et XROM2 ; [C] TOS 3.06 UK $E00114, « move.b #$A,$FFFF8001.w », le laisse à 0.
            //   MCU.TXT : ces cycles suivent « the ST timing », soit 500 ns par accès.
            // [F] 14 horloges, calées sur les 16 MHz du MCU : ajusté sur [A] rapporté, GEMBench 6 d'exxos, essai ROM (32,73 s
            //   caches actifs, 31,13 s coupés). Les treize autres essais, non ajustés, passent de -22…-39 % à ±5 % pour la
            //   plupart. Tranché par : une boucle de lectures en ROM chronométrée sur un TT, bit 7 à 0 puis à 1.
            return 14 + int((getClock() + g_cur->cpuBias + g_cur->deferredClocks) & 1);
        case Bus030Region::Io:
        default:
            // [F] E/S ST et TT, sur le bus de 16 bits à 16 MHz (CLK16E) : un cycle de
            //   125 ns, 4 horloges. Tranché par : une boucle d'accès chronométrée sur un TT.
            return 4;
        }
    }
    // Blitter du Falcon : chaque cycle physique du processeur est un accès au bus, vu par
    //   l'arbitrage comme ceux du 68000 (crochets willAccessBus/didAccessBus, que Moira
    //   n'émet que pour le 68000). Sans eux, sur le 68030, le crédit de recouvrement d'un
    //   blit (blitterOverlap, port de Blitter_Check_Simultaneous_CPU, [D] Hatari
    //   blitter.c:1711 @ 36a8acf0, « until we reach a bus access ») n'était jamais remis à
    //   zéro par un accès : après chaque blit HOG, l'horloge du 68030 restait figée pendant
    //   toute la durée du blit, accès d'E/S compris. Le blit suivant, daté à +6 cycles de
    //   cette horloge figée, ne partait qu'après que le CPU eut réécrit ses registres
    //   (source, destination, X, Y) pour les lignes suivantes : Beams (tSCc 2005), scène
    //   verte du tunnel, cf. docs/CASE_STUDIES.md.
    // [B] MC68030 UM, 3e éd. (1990), extern/datasheets/MC68030_UM_3ed_1990.pdf (sha256
    //   ec2a2e6c…), § 7.7 : le bus n'a qu'un maître à la fois, le processeur cède le bus
    //   à la fin de son cycle en cours ; § 7.5.3 : HALT ne touche que les cycles externes,
    //   un programme servi par le cache d'instructions, sans écriture ni lecture manquant
    //   le cache de données, continue de s'exécuter. Même manuel pour un bus partagé avec un
    //   autre maître : p. PDF 139 (6-1), les caches libèrent le bus « without degrading the
    //   performance of the MC68030 » ; p. PDF 468-469 (11-4, 11-5), § 11.2.5 : bus et
    //   microséquenceur travaillent de front, un cycle impossible aussitôt est mis en file.
    //   [F] Le tampon d'écriture (§ 11.2.5.2, une entrée) laisserait encore l'exécution
    //   continuer après une première écriture ; NeoST la fait attendre.
    //   D'où le modèle : le crédit couvre les instructions servies par les caches (aucun
    //   appel ici), il tombe au premier cycle physique, qui attend la fin du blit. Tranché
    //   par : une boucle en cache chronométrée pendant un blit HOG sur un Falcon.
    //   [D] Hatari @ 36a8acf0 réserve ce
    //   recouvrement au 68000 en mode exact (BLITTER_RUN_CE, blitter.c:261) ; pour le 68030
    //   il lance le blit à la fin de l'instruction et le CPU en paie toute la durée
    //   (blitter.c:1537). NeoST garde le recouvrement par les caches (ci-dessus). Dans les
    //   deux modèles, le premier accès au bus du CPU suit la fin du blit, ce qui suffit à
    //   Beams ; seule la part recouverte diffère, et elle reste [F].
    // [F] Le partage non-hog compte ces cycles comme ceux du 68000 (64 accès du CPU par
    //   tranche, noteCpuBusAccess) : [B] Atari, COMBEL SPEC REV A07 (19 déc. 1991,
    //   techpubs, PGSTREAM/TEXT/COMBO.A07, sha256 14fe4377…), § 2.1.1 et 2.2 : blitter « identical to the one in the STe
    //   COMBO », arbitrage compris (préliminaire) ; un cycle du 68030 y compte-t-il pour un ? Non dit. Avant, aucun cycle du 68030 n'était compté et une tranche non-hog ne reprenait
    //   qu'à une réécriture de BUSY. [D] Hatari blitter.c:1013 @ 36a8acf0, hors 68000 CE :
    //   reprise après 64 × 4 cycles. Tranché par : un blit non-hog chronométré sur un Falcon.
    void bus030Cycle(moira::u32 a, int bytes, bool write) const {
        if (g_cur->card040) { card040Cycle(a, bytes); return; }
        auto* self = const_cast<NeostMoira*>(this);
        // Région calculée une fois par cycle : bus030Wait la recevait de nouveau.
        const Bus030Region r = bus030Region(a);
        if (g_cur->bus->falconDfb1() && r == Bus030Region::TtRam) {
            bus030Wait(a, bytes, write, r);
            return;
        }
        self->blitterAccessBegin();
        bus030Wait(a, bytes, write, r);
        self->blitterAccessEnd();
    }
    // Durée des instructions du MC68881/68882 (TT, Falcon). Moira ne compte que leurs cycles de bus. Lecture de
    // l'instruction avant execute(), durée appliquée après : ses opérandes décident de la ligne des tables.
    struct FpuStep {
        bool valid = false, conflict = false, extended = true, null = false;
        fpu_timing::Kind src = fpu_timing::Kind::Normal, dst = fpu_timing::Kind::Normal;
        uint16_t op = 0, ext = 0;
        int registers = 1;
        moira::u32 pc = 0, sp = 0;
    };
    FpuStep fpuBefore() const {
        FpuStep f;
        f.op = getIRD();
        if ((f.op & 0xFE00) != 0xF200) return f;
        const auto model = getCPModel();
        if (model != moira::CPModel::M68881 && model != moira::CPModel::M68882) return f;
        f.valid = true;
        f.ext = getIRC();
        f.pc = getPC();
        f.sp = getSP();
        f.null = fpu.resetState;
        f.extended = fpu.env.precision() == moira::Precision::EXTENDED;
        const auto kind = [this](int n) { return fpu_timing::kindOf(fpu.fpr[n].signExp(), fpu.fpr[n].mantissa()); };
        const int from = (f.ext >> 10) & 7, to = (f.ext >> 7) & 7;
        const int cls = f.ext >> 13;
        if (f.op & 0x01C0) return f;
        if (cls >= 6) {
            const unsigned list = f.ext & 0x0800 ? getD((f.ext >> 4) & 7) & 0xFF : f.ext & 0xFF;
            f.registers = 0;
            for (unsigned l = list; l; l &= l - 1) ++f.registers;
        } else if (cls >= 4) {
            f.registers = std::max(1, ((f.ext >> 10) & 1) + ((f.ext >> 11) & 1) + ((f.ext >> 12) & 1));
        } else {
            f.dst = kind(to);
            if (cls == 0) f.src = kind(from);
            f.conflict = g_cur->fpuLastDst == (cls == 0 ? from : to);
        }
        return f;
    }
    void fpuAfter(const FpuStep& f) {
        // Hors de cette fenêtre : un FBcc ou un FDBcc pris, ou une exception, qui a empilé sa trame.
        const moira::u32 advance = getPC() - f.pc;
        const int type = (f.op >> 6) & 7;
        const bool straight = advance >= 2 && advance <= 24;
        if (!straight && (type < 1 || type > 3 || getSP() != f.sp)) return;
        const bool mc68882 = getCPModel() == moira::CPModel::M68882;
        const int mode = (f.op >> 3) & 7, reg = f.op & 7;
        fpu_timing::Cost c;
        uint8_t written = 8;
        if (type == 0) {
            const int cls = f.ext >> 13;
            if (cls == 0 || cls == 2) {
                c = fpu_timing::arithmetic(f.ext, mc68882, f.src, f.dst, f.conflict, f.extended);
                if ((f.ext & 0x7F) != 0x38 && (f.ext & 0x7F) != 0x3A) written = uint8_t((f.ext >> 7) & 7);
            } else if (cls == 3) {
                c = fpu_timing::store(f.ext, mc68882, f.conflict);
            } else if (cls >= 4) {
                c = fpu_timing::moveMultiple(f.ext, mc68882, f.registers);
            }
            if (cls >= 2 && c.total) {
                const int ea = fpu_timing::effectiveAddress(mode, reg);
                c.total += ea;
                if (c.head) c.head += ea;
            }
        } else if (type <= 3) {
            c = fpu_timing::conditional(type != 1 && !(type == 2 && advance == 2) && !(type == 3 && advance == 4));
        } else {
            c = fpu_timing::frame(type == 4, mc68882, type == 4 ? f.null : bool(fpu.resetState));
            c.total += fpu_timing::effectiveAddress(mode, reg);
        }
        if (!c.total) return;
        // [B] UM § 8.5.1 : ces tables supposent un MC68020 ; le MC68030 « always yields better values ». [F] 2 horloges,
        //   l'écart entre « Cache Case » et « Best Case » de la table 8-9 ; la boucle de GEMBench passe ainsi de 321 à
        //   305 horloges, la valeur du Falcon. Tranché par : une suite de FADD chronométrée en cache sur un Falcon.
        c.total -= 2;
        if (c.head > c.total) c.head = c.total;
        const moira::i64 now = getClock();
        const moira::i64 release = g_cur->fpuTime.issue(now, c);
        g_cur->fpuLastDst = written;
        if (release > now) sync(int(release - now));
    }

    // Retard d'un cycle en ST-RAM du Falcon par la vidéo et le rafraîchissement, en horloges de 16 MHz :
    //   loi et relevés [A] dans core/FalconRam.hpp. Le DFB1 passe par la même carte mère.
    int falconRamWait16() const {
        const CpuState& s = *g_cur;
        int64_t clk;                       // date en horloges de 16 MHz
        if (s.cpuMul == kDfbClock) clk = ((getClock() + s.deferredClocks) % kDfbHz) * (2 * neost::pacing::cpuHzInt()) / kDfbHz;
        else clk = (getClock() + s.cpuBias + s.deferredClocks) * (s.cpuMul == 2 ? 1 : 2);
        // Le faisceau est daté par l'horloge du cœur, sans les horloges encore dues.
        const int due = s.cpuMul == kDfbClock ? 0 : s.deferredClocks * (s.cpuMul == 2 ? 1 : 2);
        const int half = s.cpuMul == 1 ? 0 : int((clk - due) & 1);
        // À 8 MHz, le cycle de quatre horloges du processeur en dure huit à 16 MHz.
        const int cycle = s.cpuMul == 1 || (s.cpuMul == kDfbClock && !(s.bus->falconBusControl() & 1)) ? 8 : 4;
        const Videl& videl = s.bus->videl();
        return falcon_ram::wait(clk, cycle, [&](int ahead) { return videl.ramOccupation(half, ahead + due, cycle); });
    }
    // Après une instruction : horloges que la suivante gagne sur sa dernière écriture, et celles de son recouvrement
    // interne ([B] règles et tableaux dans core/Overlap030.hpp). Une lecture d'instructions sur le bus annule le gain :
    // les têtes et les queues ne valent que cache d'instructions servi.
    // [A rapporté] Jugé par GEMBench 6 (TT, Falcon) et CoreMark (docs/PERFORMANCE.md, « Recouvrement des instructions »).
    void overlap030(moira::u16 op) {
        CpuState& s = *g_cur;
        const int carried = s.carriedTail;
        s.carriedTail = 0;
        if (!iCache.active || s.fetched) return;
        int gain = 0;
        if (const int h = overlap030::innerHead(op); h > 0)
            gain += std::min(h, overlap030::feaTail(overlap030::src(op), dataCacheHit, s.readWaits));
        const moira::u16 next = getIRD();
        bool copy = overlap030::moveMemToMem(op);
        int left = overlap030::tail(op);                  // queue de cette instruction
        // [F] Copie depuis le port du DSP : aucun recouvrement. Contrainte [A] d'un logiciel qui tourne sur le fer : Sonolumineszenz
        // (Avena) lit ses pixels sans poignée de main par MOVE.W (A1),(A3)+ et DBRA, d'une boucle DSP de 32 Tc par mot
        // (P:$08A7-$08B0, soit 16 horloges du 68030). Recouverte, la lecture en prend 14 et la démo se fige. La même copie de RAM à RAM
        // doit rester recouverte, sinon Enraged manque le repère de sa musique. Cause à trouver ; tranché par CPUCLK, AS et DSPDS
        // relevés sur un Falcon pendant cette boucle.
        if (copy && s.dspReadSeq == s.instrSeq) left = 0;
        else if (left >= 0) left += s.writeWaits;
        else if (carried) { left = std::abs(carried); copy = carried < 0; }   // reste d'une écriture plus ancienne
        if (left > 0 && !(copy && overlap030::loads(next))) {
            gain += std::min(overlap030::head(next, getCCR()), left);
            // Recouverte en entier, la suivante laisse le reste à celle d'après.
            if (const int c = overlap030::covered(next, getCCR()); c > 0 && left > c) s.carriedTail = copy ? c - left : left - c;
        }
        budget.accumulated -= gain;
    }
    void bus030Wait(moira::u32 a, int bytes, bool write, Bus030Region r) const {
        CpuState& s = *g_cur;
        const bool fetch = !write && instrStreamRead();
        const uint8_t kind = write ? 2 : fetch ? 3 : 1;
        const bool cont = s.b030Seq == s.instrSeq && s.b030Kind == kind && getClock() == s.b030Stamp
                       && s.b030Op == operandSeq;
        // Suite d'un opérande ou d'un mot long d'instructions sur port étroit : adresse qui suit.
        const bool next = cont && a == s.b030Next;
        // Battement de rafale (TT-RAM seule, cf. cback) : même ligne de 16 octets, mot long.
        const bool beat = cont && bytes == 4 && r == Bus030Region::TtRam
                       && (a & ~15u) == ((s.b030Next - 4) & ~15u);
        if (!s.inExecute || s.b030Seq != s.instrSeq || getClock() != s.b030Stamp)
            s.deferredClocks = 0;
        int clocks = bus030Clocks(a, r, beat, next, write);
        if (r == Bus030Region::StRam && s.bus->machine == MachineType::Falcon) {
            const int wait = falconRamWait16();
            clocks += s.cpuMul == kDfbClock ? ((s.bus->falconBusControl() & 1) ? wait : (wait + 1) / 2) : (wait * s.cpuMul + 1) / 2;
        }
        int counted;                       // horloges déjà comptées par Moira pour ce cycle
        if (beat) counted = 0;
        else if (fetch) counted = bytes == 4 ? 2 : 3;
        else counted = next ? 0 : 2;
        // MOVEM, [B] MC68030 UM § 11.6.7, p. 11-39 : 8+4n en lecture, où deux attentes par registre se perdent dans le
        // calcul interne ; 4+2n plus les attentes en écriture, là où Moira compte 4+4n. Un registre a donc déjà payé 4
        // horloges. Le calcul d'adresse (ciea, § 11.6.4, p. 11-33) est dans la colonne de Moira (patch NeoST du
        // 2026-12-27), comme les 2 horloges que la formule d'écriture retire au-delà de deux attentes.
        const auto op = getIRD();
        if (!fetch && !next && s.inExecute && (op & 0xFB80) == 0x4880 && (op & 0x38) >= 0x10) counted = 4;
        if (trace030Access()) {
            std::fprintf(stderr, "HT030 BUS clk=%lld addr=%08X %c bytes=%d duration=%d tableCredit=%d\n",
                         static_cast<long long>(getClock()), unsigned(a), write ? 'W' : fetch ? 'I' : 'R',
                         bytes, clocks, counted);
        }
        // Le prochain accès doit voir la fin physique de celui-ci (tranches du TT, occupation de la
        // ST-RAM du Falcon par la vidéo et le rafraîchissement).
        // Exemple : pour 8 horloges dont 2 de table, sync avance de 6 mais le
        // prochain créneau se calcule 8 horloges après le départ.
        if (s.inExecute) s.deferredClocks += counted;
        const int extra = clocks - counted;
        if (s.cpuMul == kDfbClock && r != Bus030Region::TtRam)
            const_cast<NeostMoira*>(this)->dfbBridgeWait(clocks, counted);
        else if (extra > 0) const_cast<NeostMoira*>(this)->sync(extra);
        if (fetch) s.fetched = true;
        else {
            int& waits = write ? s.writeWaits : s.readWaits;
            waits = (next ? waits : 0) + std::max(0, extra);
        }
        s.b030SecondRead = next && bytes == 2 && kind == 1;
        s.dspStreamWord = 0; // accès physique intervenu, même une prélecture
        s.b030Seq = s.instrSeq; s.b030Kind = kind; s.b030Op = operandSeq;
        s.b030Next = a + moira::u32(bytes);
        s.b030Stamp = getClock();
    }

    // ---- 68040 générique du Falcon : logique de la carte (expérimental) ----
    // Le 68040 n'a pas de dimensionnement dynamique du bus ([B] M68040UM § 7.2 p. 7-3) :
    // une carte d'accélération place entre lui et le connecteur d'extension du Falcon
    // (bus de 16 bits, AS/UDS/LDS/DTACK, [B] SG C303062-001 rév. L f. 7, J16/J20) une
    // logique qui découpe chaque accès. Celle d'une carte réelle n'est pas publiée (CT60 :
    // CPLD sans sources ; AB040 : aucun document). Modèle GÉNÉRIQUE, sans prétention au
    // cycle :
    // [F] RAM rapide ($01000000+) : un cycle de 32 bits au temps de table de Moira, sans
    //     attente. [F] Carte mère : chaque cycle de 16 bits (ou d'un octet) dure ce que dure
    //     le même cycle au 68030 du Falcon (bus030Clocks, 4 horloges de 16 MHz), un mot long
    //     en prend deux ([B] CT60 Hardware Guide Rév. 5.2 et dessin ABE-F30access, R7b de
    //     ttf-notes/r9 : un long vers une zone de 16 bits = deux cycles AS) ; le 68040 à
    //     32 MHz attend le double d'horloges. Les deux horloges du transfert que la table
    //     de Moira compte déjà sont déduites. Tranché par : rien de public pour une carte
    //     générique ; pour une carte réelle, ses équations ou un chronogramme
    //     (Stram16.gif de la CT60, [A], non lu). Sonde : NEOST_F("cpu.card040.motherboard_cycle").
    // Le port hôte du DSP (8 bits) garde son coût propre (dspHostCycles) octet par octet.
    void card040Cycle(moira::u32 a, int bytes) const {
        if (bus030Region(a) == Bus030Region::TtRam) return;
        const int halves = bytes == 4 ? 2 : 1;
        const int perHalf = g_cur->falcon040Mul == 4 ? 8 : 4;
        const int extra = perHalf * halves - 2;
        NEOST_F("cpu.card040.motherboard_cycle");
        auto* self = const_cast<NeostMoira*>(this);
        self->blitterAccessBegin();          // cycle sur le bus du Falcon, cf. bus030Cycle
        if (extra > 0) self->sync(extra);
        self->blitterAccessEnd();
    }
    moira::u32 read32Card040(moira::u32 addr) const {
        if (g_cur->bus->busFaultN(addr, 4, false) && faultOrHalt(addr, false, false, 4)) return 0;
        if (falconDspHost(addr)) {
            moira::u32 v = 0;
            for (int i = 0; i < 4; ++i) v = (v << 8) | readDspHost8(addr + moira::u32(i));
            latchDb(moira::u16(v));
            return v;
        }
        card040Cycle(addr, 4);
        const auto value = g_cur->bus->read32(addr);
        latchDb(moira::u16(value));
        udsDone(addr, 2); udsDone(addr + 2, 2);
        return value;
    }
    void write32Card040(moira::u32 addr, moira::u32 value) const {
        if (g_cur->bus->busFaultN(addr, 4, true) && faultOrHalt(addr, true, false, 4)) return;
        latchDb(moira::u16(value));
        if (falconDspHost(addr)) {
            for (int i = 0; i < 4; ++i) {
                const moira::u32 a = addr + moira::u32(i);
                dspHostCycles(a, 1, DspAccess::Write); g_cur->bus->write8(a, moira::u8(value >> (24 - 8 * i))); dspHostDone(a, 1);
            }
            return;
        }
        card040Cycle(addr, 4);
        g_cur->bus->write32(addr, value);
        udsDone(addr, 2); udsDone(addr + 2, 2);
    }

    moira::u8 readDspHost8(moira::u32 a) const { dspHostCycles(a, 1, DspAccess::Read); const moira::u8 v = g_cur->bus->read8(a); dspHostDone(a, 1); return v; }
    moira::u16 readDspHost16(moira::u32 a) const { dspHostCycles(a, 2, DspAccess::Read); const moira::u16 v = g_cur->bus->read16(a); dspHostDone(a, 2); return v; }

    // ---- RAM rapide ($01000000+, TT et Falcon à 68040 ou DFB1) : chemin direct ----
    // Pour un accès dont tous les octets tombent dans la RAM rapide posée (Bus::fastRamSpan,
    // fermé carte de chaleur attachée), le chemin complet ci-dessous se réduit à :
    //  · busFaultN rend faux (sa sortie RAM rapide couvre cette plage, quel que soit le
    //    sens ou le mode) et faultOrHalt n'est pas appelé ;
    //  · ni Mega STE (wide32 = TT ou Falcon) ni port hôte du DSP (adresse normalisée
    //    >= $01000000, jamais $FFA200-$FFA207) ;
    //  · busDiag : le raccourci est fermé quand NEOST_BUS_DIAG est armé ;
    //  · cycle de bus : bus030Cycle sur le 68030, inchangé ; sur le 68040, card040Cycle
    //    sort aussitôt pour la région TtRam (aucune attente, aucun crochet du blitter) ;
    //  · Bus : lecture ou écriture directe du tableau (Bus::fastRamRead16…), ce que
    //    Bus::read16 et consorts font sur cette plage sans leurs tests préalables ;
    //    écriture par Bus::write* quand le crochet NEOST_WATCH est armé ;
    //  · latchDb, latchDb8 et udsDone dans le même ordre que leur chemin.
    // Les watchpoints sont testés par Moira avant ces fonctions : inchangés.
    // Adresse puis bus030 d'abord : une comparaison écarte la ST-RAM, la ROM et les E/S
    // basses, un booléen le ST, le STE et le Mega STE. Sans ces deux portes, le test de
    // wide32() à chaque accès coûtait +1,6 % d'instructions au ST nu et +0,7 % au Falcon.
#if defined(__GNUC__) || defined(__clang__)
#define ADAPTER_ALWAYS_INLINE __attribute__((always_inline))
#else
#define ADAPTER_ALWAYS_INLINE
#endif
    bool fastRamCpu(moira::u32 a, unsigned n) const {
        return a >= Bus::kTtRamBase && g_cur->bus030 && g_busDiagPage < 0 && g_cur->bus->fastRamSpan(a, n);
    }
    void fastRamCycle(moira::u32 a, int bytes, bool write) const {
        if (g_cur->bus030 && !g_cur->card040) bus030Cycle(a, bytes, write);
    }

    moira::u8  read8 (moira::u32 a) const override {
        if (fastRamCpu(a, 1)) {
            fastRamCycle(a, 1, false);
            const moira::u8 v = g_cur->bus->fastRamRead8(a);
            latchDb8(v); udsDone(a, 1);
            return v;
        }
        return read8Full(a);
    }
    ADAPTER_ALWAYS_INLINE moira::u8  read8Full(moira::u32 a) const { if (g_cur->bus->busFaultN(a, 1, false) && faultOrHalt(a, false, false, 1)) return 0; moira::u8 v; if (g_cur->cpuMul == 2 && g_cur->bus->machine == MachineType::MegaSte) v = moira::u8(readMste16Mhz(a, 1)); else if (falconDspHost(a)) v = readDspHost8(a); else { if (g_busDiagPage >= 0) busDiag('r', a, getClock()); if (g_cur->bus030) bus030Cycle(a, 1, false); v = g_cur->bus->read8(a); } latchDb8(v); udsDone(a, 1); return v; }
    moira::u16 read16(moira::u32 a) const override {
        Bus& bus = *g_cur->bus;
        moira::u16 value;
        // Dans la RAM ST ordinaire, busFaultN ne peut pas déclencher de faute.
        // Le chemin rapide du bus garde les contrôles MMU, la carte mémoire et
        // l'observation des accès. Le mot abouti suit la même fin de cycle /UDS.
        if (a >= stmap::VECTORS_END && a < 0x400000u && !g_cur->bus030
            && g_cur->cpuMul == 1 && g_busDiagPage < 0 && bus.read16FastRam(a, value)) {
            latchDb(value);
            udsDone(a, 2);
            return value;
        }
        if (fastRamCpu(a, 2)) {
            fastRamCycle(a, 2, false);
            value = bus.fastRamRead16(a);
            latchDb(value);
            udsDone(a, 2);
            return value;
        }
        if (bus.busFaultN(a, 2, false) && faultOrHalt(a, false, false, 2)) return 0;
        if (g_cur->cpuMul == 2 && bus.machine == MachineType::MegaSte) {
            value = readMste16Mhz(a, 2);
        } else if (falconDspHost(a)) {
            value = readDspHost16(a);
        } else {
            if (g_busDiagPage >= 0) busDiag('R', a, getClock());
            if (g_cur->bus030) bus030Cycle(a, 2, false);
            value = bus.read16(a);
        }
        latchDb(value);
        udsDone(a, 2);
        return value;
    }
    void write8 (moira::u32 a, moira::u8  v) const override {
        if (fastRamCpu(a, 1)) {
            latchDb8(v);
            fastRamCycle(a, 1, true);
            // NEOST_WATCH armé : Bus::write8 lui montre l'octet (même adresse, même valeur).
            if (g_cur->bus->fastRamWritable()) g_cur->bus->fastRamWrite8(a, v);
            else g_cur->bus->write8(a, v);
            udsDone(a, 1);
            return;
        }
        write8Full(a, v);
    }
    ADAPTER_ALWAYS_INLINE void write8Full(moira::u32 a, moira::u8 v) const { if (g_cur->bus->busFaultN(a, 1, true)) { if (faultOrHalt(a, true, false, 1)) return; } latchDb8(v); if (g_cur->cpuMul == 2 && g_cur->bus->machine == MachineType::MegaSte) { writeMste16Mhz(a, 1, v); udsDone(a, 1); return; } if (falconDspHost(a)) { dspHostCycles(a, 1, DspAccess::Write); g_cur->bus->write8(a, v); dspHostDone(a, 1); } else { if (g_cur->bus030) bus030Cycle(a, 1, true); g_cur->bus->write8(a, v); } udsDone(a, 1); }
    void write16(moira::u32 a, moira::u16 v) const override {
        if (fastRamCpu(a, 2)) {
            latchDb(v);
            fastRamCycle(a, 2, true);
            if (g_cur->bus->fastRamWritable()) g_cur->bus->fastRamWrite16(a, v);
            else g_cur->bus->write16(a, v);
            udsDone(a, 2);
            return;
        }
        write16Full(a, v);
    }
    ADAPTER_ALWAYS_INLINE void write16Full(moira::u32 a, moira::u16 v) const { if (g_cur->bus->busFaultN(a, 2, true)) { if (faultOrHalt(a, true, false, 2)) return; } latchDb(v); if (g_cur->cpuMul == 2 && g_cur->bus->machine == MachineType::MegaSte) { writeMste16Mhz(a, 2, v); udsDone(a, 2); return; } if (falconDspHost(a)) { dspHostCycles(a, 2, DspAccess::Write); g_cur->bus->write16(a, v); dspHostDone(a, 2); } else { if (g_cur->bus030) bus030Cycle(a, 2, true); g_cur->bus->write16(a, v); } udsDone(a, 2); }
    moira::u32 read32(moira::u32 addr) const override {
        if (fastRamCpu(addr, 4)) {
            if (g_cur->card040) {                // read32Card040 : card040Cycle vide en RAM rapide
                const moira::u32 value = g_cur->bus->fastRamRead32(addr);
                latchDb(moira::u16(value));
                udsDone(addr, 2); udsDone(addr + 2, 2);
                return value;
            }
            if (getModel() == moira::CPUModel::M68030) {
                bus030Cycle(addr, 4, false);
                const moira::u32 value = g_cur->bus->fastRamRead32(addr);
                latchDb(moira::u16(value));
                return value;
            }
        }
        if (g_cur->card040) return read32Card040(addr);
        if (getModel() == moira::CPUModel::M68030) {
            if (g_cur->bus->busFaultN(addr, 4, false) && faultOrHalt(addr, false, false, 4)) return 0;
            // dsack() rend un port de 8 bits pour le DSP : Moira n'y fait pas de cycle long.
            bus030Cycle(addr, 4, false);
            const auto value = g_cur->bus->read32(addr);
            latchDb(moira::u16(value));
            return value;
        }
        const moira::u32 hi = read16(addr);
        return (hi << 16) | read16(addr + 2);
    }
    void write32(moira::u32 addr, moira::u32 value) const override {
        if (fastRamCpu(addr, 4)) {
            if (g_cur->card040) {                // write32Card040 : card040Cycle vide en RAM rapide
                latchDb(moira::u16(value));
                if (g_cur->bus->fastRamWritable()) g_cur->bus->fastRamWrite32(addr, value);
                else g_cur->bus->write32(addr, value);
                udsDone(addr, 2); udsDone(addr + 2, 2);
                return;
            }
            if (getModel() == moira::CPUModel::M68030) {
                latchDb(moira::u16(value));
                bus030Cycle(addr, 4, true);
                if (g_cur->bus->fastRamWritable()) g_cur->bus->fastRamWrite32(addr, value);
                else g_cur->bus->write32(addr, value);
                return;
            }
        }
        if (g_cur->card040) { write32Card040(addr, value); return; }
        if (getModel() == moira::CPUModel::M68030) {
            if (g_cur->bus->busFaultN(addr, 4, true) && faultOrHalt(addr, true, false, 4)) return;
            latchDb(moira::u16(value));
            bus030Cycle(addr, 4, true);
            g_cur->bus->write32(addr, value);
            return;
        }
        write16(addr, moira::u16(value >> 16));
        write16(addr + 2, moira::u16(value));
    }

    moira::u8 dsack(moira::u32 addr) const override {
        // [B] M68040UM/AD Rév. 1 (1993), § 7.2 p. 7-3 : « Unlike the MC68020 and MC68030
        //     processors, the M68040 does not support dynamic bus sizing ». Le 68040 voit
        //     un port de 32 bits partout ; la logique de la carte générique découpe vers
        //     le bus de 16 bits de la carte mère (read32Card040, card040Cycle).
        if (g_cur->card040) return moira::DSACK_32;
        const auto& bus = *g_cur->bus;
        if (bus.falconDfb1() && bus.normalizeAddress(addr) - Bus::kTtRamBase < bus.ttRam.size()) return moira::DSACK_32;
        if (bus.machine == MachineType::Tt) {
            addr = bus.normalizeAddress(addr);
            // [B] Atari TT030 Field Service Manual, §2.2.3–2.2.4 :
            // ROM et RAM accessibles sur 32 bits depuis le MC68030.
            if (addr < bus.ram.size() || addr - Bus::kTtRamBase < bus.ttRam.size()
                || addr - bus.romBase < bus.romWindowSize()) return moira::DSACK_32;
            // [B] Atari TT030 Hardware Reference Manual, juin 1990, § V, p. 21-22 du PDF,
            //     colonne « size » : « DW » pour la RAM, la ROM et la TT-RAM, « W » pour les
            //     E/S ST et TT, la cartouche et le VME ; les ports « OB »/« EB » sont des
            //     octets sur un port mot. Le nombre d'états d'attente n'y figure pas.
        }
        // Falcon : le port hôte du DSP répond DSACK0 seul (cf. dspHostCycles).
        if (falconDspHost(addr)) return moira::DSACK_8;
        return moira::DSACK_16;
    }

    // Entrée CIIN du 68030 : le décodeur de la carte interdit le cache sur les E/S.
    // [B] Atari, *TT030 Hardware Reference Manual*, juin 1990, § V « Memory, I/O, &
    //     Interrupt Map », p. 21-22, colonne « cacheable » : oui pour la RAM ST, la ROM et
    //     la TT-RAM ; non pour $00F00000-$00FFFFFF (E/S TT réservées, E/S ST et TT, dont la
    //     cartouche en $FA0000-$FBFFFF), pour le VME en $FE000000-$FEFFFFFF et pour les mêmes
    //     zones de l'image ST en $FF000000. [B] Schéma TT030/32 C301762-001 (cartouche du 7 mai
    //     1990, SHA-256 e9c28f0e…), f. 2 : CIIN (br. 125) du MCU U206 → XCIIN « (1) (7) », vers CIIN du 68030 (f. 1) ;
    //     f. 7 : l'interface VME pilote aussi XCIIN, par U611A (74LS05, collecteur ouvert)
    //     depuis Q̄ (br. 8) de la bascule U701B (74LS74) — pas directement par un PAL. Les
    //     reprises « VME BUS FIX » (CA400961 rév. K, p. 1) retouchent U701, U702, U703 et U705 :
    //     le câblage exact sur une carte livrée reste à relire.
    // Falcon : aucun inhibit matériel. [B] Schéma Falcon030 rév. A (Atari Microsystems,
    // 1992), feuille 11, lue sur image : la broche 122 (CIIN) du MC68LC030 est tirée au VCC
    // par R200 (4,7 kΩ) ; rien ne la pilote. Seuls TT0/TT1 et la PMMU rendent une zone non
    // cachable. Sous TOS 4.04 dans Warum, TT1=$807E8507 : le masque $7E sur
    // A31..24 exclut $FF. La MMU traduit $FFFF8000 en $00FF8000 avec CI (ATC),
    // tandis que les mots de la rafale en $FF0B5FD0 peuvent rester en cache.
    bool ciin(moira::u32 addr) const override {
        if (g_cur->bus->machine != MachineType::Tt) return false;
        const moira::u32 top = addr >> 24;
        if (top == 0x00 || top == 0xFF) return (addr & 0xFFFFFFu) >= 0xF00000u;
        return top == 0xFE;
    }

    // Entrée CBACK du 68030 : seule la TT-RAM accepte une rafale de remplissage du cache.
    // [B] Schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuilles 1 et 11
    //     (lues sur image) : XCBRQ part du 68030 U100 vers le connecteur JB01B de la carte
    //     « TT FAST RAM », et XCBACK n'a pas d'autre source que ce connecteur. JB01B porte FC0-2,
    //     XAS, XDS, RXW, SZ0-1, XSTM (STERM), XPOR, XCBRQ, XCBACK et CLK16G (br. 41-52 et 54 ;
    //     51 XCBRQ, 52 XCBACK, 54 CLK16G, le numéro étant imprimé au-dessus de son trait ; le
    //     redessin p. 13 du jeu « 2 extra pages », SHA-256 a289b039…, dit de même), sans DSACK ni
    //     BERR : la carte ne termine que
    //     par STERM. [B] Atari, *TT030 Hardware Reference Manual*,
    //     juin 1990, § II.4 « RAM », p. 7 du PDF : la RAM simple (TT-RAM) est en mode
    //     quartet « pour faciliter le remplissage en rafale des caches du 68030 » ; rien de
    //     tel pour la RAM ST, partagée avec la vidéo, ni pour la ROM. [B] MC68030 User's
    //     Manual, 3e éd., § 6.1.3.1-6.1.3.2 : sans CBACK, un défaut charge une seule entrée.
    // [D] Hatari cpu/memory.c:1640,1762,1787 @ a03cd7c3 : ST-RAM et ROM sans rafale
    //     (CACHE_ENABLE_BOTH), TT-RAM avec (CACHE_ENABLE_ALL). D'accord.
    // Une rafale depuis la ST-RAM gardait en cache toute la ligne d'un tampon que le DMA
    // SCSI réécrit ensuite : MetaDOS lisait sur le CD un mot long périmé sous TOS 3.06.
    // Falcon : port de 16 bits (dsack), jamais de rafale ; le délégué n'y est pas consulté.
    bool cback(moira::u32 addr) const override {
        const auto& bus = *g_cur->bus;
        if (bus.falconDfb1()) return !(addr & 15u) && bus.normalizeAddress(addr) - Bus::kTtRamBase < bus.ttRam.size();
        if (bus.machine != MachineType::Tt) return true;
        return addr - Bus::kTtRamBase < bus.ttRam.size();
    }

    // Débogueur : watchpoint mémoire atteint (appelé par la couche dataflow de Moira
    // PENDANT l'accès, si CHECK_WP). Sémantique « break-after-access » : on note le hit
    // (adresse DONNÉE) et on préempte → le run() rend la main APRÈS l'instruction fautive.
    // Seuils IPL différés depuis la configuration de processus (NEOST_IPLFETCH*), en
    // cycles CPU quelle que soit la vitesse (cf. constructeur). Mode éteint : rien ne
    // peut rester en attente.
    void applyIplFetchConfig(int /*mul*/) {
        if (g_iplFetch) {
            setIplDelay(g_iplFetch4, g_iplFetch2);
        } else {
            setIplDelay(0, 0);
            iplDeferred = -1;
        }
    }

    // Les watchpoints comparent l'adresse que le Bus décode (Bus::normalizeAddress) :
    // $FFFF8240 et $00FF8240 sont le même registre sur TT et Falcon, l'image ST du TT
    // en $FF000000 est la mémoire de $000000. Appelé seulement si CHECK_WP est armé.
    moira::u32 watchAddress(moira::u32 addr) const override {
        return g_cur->bus->normalizeAddress(addr);
    }
    // `addr` est l'adresse que le CPU a émise (24 bits sur 68000, 32 sur 68030) : le
    // message d'arrêt montre l'accès réel, pas sa forme normalisée.
    void didReachWatchpoint(moira::u32 addr) override {
        g_cur->bpHit = true; g_cur->bpAddr = addr; g_cur->bpWatch = true; g_cur->endSlice = true;
        // Plage ou garde d'un octet : Debugger::watchpointMatches vide watchRanges.hit
        // avant chaque évaluation (note de vendorisation de Moira, plages typées).
        const auto& r = debugger.watchRanges.hit;
        g_cur->bpRange = r.has_value();
        if (r) {
            g_cur->bpRangeLo = r->lo; g_cur->bpRangeHi = r->hi; g_cur->bpRangeKind = r->access;
            g_cur->bpRangeAccess = debugger.watchRanges.hitAccess;
        }
    }

    // Format v69. Le PC interne désigne le mot IRC. EDB et NMI font partie de
    // l'état de reprise. Les champs sont transférés sans le padding des types amont.
    static void serializeRegisters(StateArchive& ar, moira::Registers& reg) {
        ar(reg.pc); ar(reg.pc0); ar(reg.prev_pc0);
        ar(reg.r); ar(reg.usp); ar(reg.isp); ar(reg.msp);
        ar(reg.sr.t1); ar(reg.sr.t0); ar(reg.sr.s); ar(reg.sr.m);
        ar(reg.sr.x); ar(reg.sr.n); ar(reg.sr.z); ar(reg.sr.v); ar(reg.sr.c);
        ar(reg.sr.ipl); ar(reg.ipl);
        ar(reg.vbr); ar(reg.sfc); ar(reg.dfc); ar(reg.cacr); ar(reg.caar);
    }

    void flush030Caches() { iCache.flush(); dCache.flush(); }

    // Registres et environnement de l'unité FP (68882 du 68030, FPU intégrée du 68040),
    // dans l'ordre du format v69-v84 du 68030.
    void serializeFpu(StateArchive& ar) {
        for (auto& fp : fpu.fpr) {
            auto exp = fp.signExp();
            auto mantissa = fp.mantissa();
            ar(exp); ar(mantissa);
            if (ar.loading()) fp = moira::MFloat80::fromBits(exp, mantissa);
        }
        ar(fpu.fpcr); ar(fpu.fpsr); ar(fpu.fpiar); ar(fpu.resetState); ar(fpu.pendingTrap);
        ar.check(fpu.pendingTrap == 0 || (fpu.pendingTrap >= 48 && fpu.pendingTrap <= 54),
                 "68882 exception vector");
        auto& env = fpu.env;
        auto prec = env.precision();
        auto mode = env.roundingMode();
        auto limits = env.limitsExponent();
        auto exceptions = env.flags();
        ar(prec); ar(mode); ar(limits); ar(exceptions);
        ar.check(prec == moira::Precision::SINGLE || prec == moira::Precision::DOUBLE ||
                 prec == moira::Precision::EXTENDED, "68882 precision");
        ar.check(unsigned(mode) <= 3 && !(exceptions & ~moira::FloatFlags::ALL), "68882 environment");
        if (ar.loading() && ar.ok()) {
            env.setPrecision(prec); env.setRoundingMode(mode); env.setLimitsExponent(limits);
            env.clearFlags(); env.raiseFlags(exceptions);
        }
    }

    // v88 : 68040 générique du Falcon. MMU du 68040 (registres et deux ATC de 64 entrées),
    // FPU intégrée et instruction laissée au FPSP (trame UNIMP de FSAVE). Pas de cache
    // (non émulés par Moira), pas de `restart` ni de `dataCycle` : Moira reprend une faute
    // du 68040 en restaurant les registres avant de bâtir la trame (processException).
    void serialize040(StateArchive& ar) {
        auto& m = mmu.mmu040;
        ar(m.urp); ar(m.srp); ar(m.tc); ar(m.itt0); ar(m.itt1); ar(m.dtt0); ar(m.dtt1); ar(m.mmusr);
        // v89 (Moira 6fe85982) : ATC à 16 ensembles de 4 voies, compteurs de remplacement de
        // 2 bits à la place du bit d'historique de chaque entrée ([B] MC68040UM § 3.3).
        ar(m.icounter); ar(m.dcounter);
        ar.check(m.icounter <= 3 && m.dcounter <= 3, "68040 ATC replacement counters");
        ar.check(m.isEnabled() == bool(flags & moira::State::MMU), "68040 MMU enable");
        for (auto* atc : { m.iatc, m.datc })
            for (int i = 0; i < moira::ATC040_ENTRIES; ++i) {
                auto& e = atc[i];
                ar(e.logical); ar(e.physical); ar(e.super); ar(e.valid); ar(e.status);
            }
        serializeFpu(ar);
        ar(fpu.unimp.valid);
        for (auto& w : fpu.unimp.frame) ar(w);
        // v90 (Moira 8668f3d8) : écritures fautives gardées (WriteBacks). Le 68040 termine
        // l'instruction dont une écriture a fauté ; le défaut n'est pris qu'à la frontière
        // suivante (checkForIrq), au début de l'itération d'execute() d'après : une
        // sauvegarde prise entre les deux le contient. [B] MC68040UM (1993) § 8.4.6.
        // Mêmes champs que Moira::serialize (adresse, SSW, donnée) ; le reste du
        // StackFrame est remis à zéro au chargement, pour un état identique à l'octet.
        ar(writeBacks.count);
        ar.check(writeBacks.count >= 0 && writeBacks.count <= 2, "68040 pending write-backs");
        for (auto& wb : writeBacks.wb) {
            if (ar.loading()) wb = {};
            ar(wb.addr); ar(wb.ssw); ar(wb.data);
        }
        ar.check(!writeBacks.count || (flags & moira::State::CHECK_IRQ), "68040 write-back not signalled");
    }

    void serialize030(StateArchive& ar, bool hasFcTags) {
        ar(budget.penalty); ar(budget.accumulated); ar(budget.stalled);
        ar.check(budget.stalled >= 0 && budget.stalled < 4 && budget.accumulated <= 1 &&
                 budget.accumulated >= -1024, "68030 cycle budget");
        iCache.serializeStorage(ar);
        dCache.serializeStorage(ar, hasFcTags);

        auto& m = mmu.mmu030;
        ar(m.crp); ar(m.srp); ar(m.tc); ar(m.tt0); ar(m.tt1); ar(m.mmusr);
        ar.check(m.isEnabled() == bool(flags & moira::State::MMU), "68030 MMU enable");
        for (auto& e : m.atc) {
            ar(e.logical); ar(e.physical); ar(e.fc); ar(e.valid); ar(e.busError);
            ar(e.wp); ar(e.modified); ar(e.ci); ar(e.history);
            ar.check(e.fc < 8, "68030 ATC function code");
        }

        serializeFpu(ar);

        // Une sauvegarde au milieu du gestionnaire BERR doit permettre le RTE.
        ar(restart.valid);
        serializeRegisters(ar, restart.pre);
        serializeRegisters(ar, restart.fault);
        ar(restart.preSr); ar(restart.pc); ar(restart.frameSp); ar(restart.frameSr);
        ar(restart.framePC); ar(restart.entrySsp); ar(restart.entryUsp);
        // v70 : cycle de donnée fautif que le gestionnaire peut compléter (DataCycle de
        // Moira, MC68030UM § 8.2.1). Sans lui, un état pris entre la faute et le RTE
        // rejouait le cycle au lieu de le compléter : une bus error de trop.
        // v71 : la trame est autoportante (le RTE y relit SSW, adresse de faute et DIB,
        // comme le processeur) : il ne reste que la complétion en attente pour
        // l'instruction redémarrée. `rmwCycle` (CAS/CAS2/TAS) est transitoire, faux
        // entre deux instructions (garde RAII, remis à faux au reset) : hors état.
        ar(dataCycle.completed);
        ar(dataCycle.pc); ar(dataCycle.addr); ar(dataCycle.ssw); ar(dataCycle.data);
    }

    void serializeState(StateArchive& ar, bool hasFcTags) {
        ar(clock);
        serializeRegisters(ar, reg);
        ar(queue.edb); ar(queue.irc); ar(queue.ird);
        ar(ipl); ar(iplPrev); ar(nmiTaken); ar(fcSource); ar(writeBuffer);
        ar.check(ipl <= 7 && iplPrev <= 7 && reg.ipl <= 7 && reg.sr.ipl <= 7,
                 "Moira::IPL hors [0,7]");
        ar.check(fcSource == 0, "Moira::fcSource incompatible avec le 68000");
        ar(iplChangeClock); ar(iplChangeClockPrev);
        // Seuils NEOST_IPLFETCH4/2 : CONFIGURATION DE PROCESSUS (variables d'env, cf.
        // tools/env_locks.json), pas état machine. Le format v50 les contient toujours
        // (écrits pour compatibilité) mais le load les JETTE : les restaurer allumait
        // ou éteignait en silence la reconnaissance IPL expérimentale selon le
        // processus qui avait sauvé (iplDelay4 != 0 est son seul interrupteur).
        // Cpu68k::serialize les ré-dérive de g_iplFetch une fois cpuMul restauré.
        { moira::i64 d4 = iplDelay4, d2 = iplDelay2; ar(d4); ar(d2); }
        // v50 (CPU3) : échantillon IPL DIFFÉRÉ du mode NEOST_IPLFETCH (≙ regs.ipl[1] de
        // WinUAE). pollIpl() l'arme pendant une instruction et execute() ne le consomme
        // qu'à la frontière SUIVANTE — il survit donc à la sortie de run() et peut être
        // pris par un save. Non sérialisé, l'IRQ était reconnue une frontière trop tard
        // après load (divergence avec l'exécution continue). −1 = rien en attente ;
        // sinon un niveau IPL 0..7 (forgé hors plage → reg.ipl invalide, refusé).
        ar(iplDeferred);
        ar.check(iplDeferred >= -1 && iplDeferred <= 7, "Moira::iplDeferred hors [-1,7]");
        // v55 : retenue d'IRQ après STOP (fenêtre de 4 cycles, cf. Moira.h).
        { moira::i64 g = stopGraceUntil; ar(g); stopGraceUntil = g; }
        ar.check(stopGraceUntil == -1 || (stopGraceUntil >= 0 && stopGraceUntil - 4 <= getClock()),
                 "Moira::stopGraceUntil hors domaine");
        ar(fcl); ar(readBuffer);
        ar.check(fcl <= 3, "Moira::fcl hors [0,3]");
        // v60 — les drapeaux de Moira mêlent l'état du 68000 (STOPPED, HALTED…) et celui
        // du DÉBOGUEUR HÔTE (CHECK_BP/WP/CP, LOGGING), qui n'appartient pas à la machine :
        //  · restaurés, ils désarmaient en silence les watchpoints de la session
        //    (CHECK_WP remis à 0 alors que le conteneur les porte toujours) ;
        //  · écrits, ils rendaient deux sauvegardes du MÊME état différentes à l'octet
        //    selon qu'un point d'arrêt était posé — empreinte cpu d'archHash faussée
        //    (docs/CPU_SWAP_GATE.md).
        // On écrit donc les bits hôte à 0, et au chargement la session garde les siens.
        constexpr int hostFlags = moira::State::CHECK_BP | moira::State::CHECK_WP
                                | moira::State::CHECK_CP | moira::State::LOGGING;
        const int host = flags & hostFlags;
        int saved = flags & ~hostFlags;
        ar(saved);
        flags = (saved & ~hostFlags) | host;
        constexpr int cpuFlags = moira::State::HALTED | moira::State::STOPPED | moira::State::TRACING
                               | moira::State::TRACE_EXC | moira::State::CHECK_IRQ;
        const int allowed = cpuFlags | hostFlags | (cpu32() ? moira::State::SAVE_REGS | moira::State::MMU : 0);
        ar.check(!(flags & ~allowed), "Moira flags outside CPU model");
        if (cpu32()) ar.check(flags & moira::State::SAVE_REGS, "68030/68040 instruction restart disabled");
        if (is040()) serialize040(ar);
        else if (cpu32()) serialize030(ar, hasFcTags);
        // Les sauvegardes se prennent entre instructions. Moira vérifie ces
        // trois relations avant le prochain dispatch (Moira::execute).
        ar.check(reg.pc == reg.pc0 + 2, "Moira::PC incohérent avec la prélecture");
        ar.check(bool(flags & moira::State::TRACING) == reg.sr.t1, "Moira::trace incohérente");
        ar.check(!irqDeliverable() || (flags & moira::State::CHECK_IRQ), "Moira::IRQ non signalée");
    }

    // Lecture du vecteur de reset (SSP/PC) via l'overlay ROM : jamais de bus error.
    moira::u16 read16OnReset(moira::u32 a) const override { const moira::u16 v = g_cur->bus->read16(a); latchDb(v); return v; }
    // Lecture pour le désassembleur : pas d'effet de bord MMIO ni de bus error
    // (équivaut aux anciens m68k_read_disassembler_* de Musashi). peek16 lit la
    // RAM/ROM sans dispatcher vers les puces ni avancer l'horloge (get_iword_debug).
    // Carte de chaleur : `dasmPatchAddr_` substitue l'opcode EXÉCUTÉ au mot en mémoire le
    // temps d'une mesure de longueur (heatInstrLength), quand le code a été réécrit
    // après sa prélecture. Hors de cette mesure, l'adresse vaut kNoDasmPatch.
    static constexpr moira::u32 kNoDasmPatch = 1u;   // impaire : jamais une adresse d'opcode
    mutable moira::u32 dasmPatchAddr_ = kNoDasmPatch;
    mutable moira::u16 dasmPatchWord_ = 0;
    // Désassembleur du débogueur et de --trace (Cpu68k::disassemble) : `dasmLogical_` fait lire
    // les mots d'instruction par leur adresse LOGIQUE. Sur 68030, la PMMU les traduit sans
    // effet de bord (MMU030::peek : ATC et descripteurs intacts, parcours relu par cette même
    // fonction, d'où le garde `dasmWalking_`), dans l'espace programme du mode courant (FC 6
    // ou 2) ; une page absente ou protégée se lit 0. Ailleurs (heatInstrLength, images des
    // étages dans une trame de faute), l'adresse reçue est déjà physique : pas de traduction.
    mutable bool dasmLogical_ = false;
    mutable bool dasmWalking_ = false;
    // Débogueur (Cpu68k::debugSetPc) : l'état qu'un jump() laisserait — PC sur le mot
    // d'extension, IRD et IRC remplis — sans cycle de bus ni horloge avancée.
    void debugRedirect(moira::u32 addr) {
        iCache.flushLatch();
        reg.pc0 = addr;
        reg.pc = addr + 2;
        queue.ird = read16Dasm(addr);
        queue.irc = read16Dasm(addr + 2);
    }
    moira::u16 read16Dasm(moira::u32 a) const override {
        if (dasmPatchAddr_ != kNoDasmPatch &&
            g_cur->bus->normalizeAddress(a) == g_cur->bus->normalizeAddress(dasmPatchAddr_))
            return dasmPatchWord_;
        if (dasmLogical_ && !dasmWalking_ && cpu32()) {
            dasmWalking_ = true;
            // MMU::peek choisit la PMMU du 68030 ou la MMU du 68040 (sans effet de bord).
            const auto p = mmu.peek(a, reg.sr.s ? moira::FC::SUPERVISOR_PROG : moira::FC::USER_PROG, false);
            dasmWalking_ = false;
            if (!p) return 0;
            a = *p;
        }
        return g_cur->bus->peek16(a);
    }

    // Le 68000 est-il en attente (instruction STOP) ? Permet à la boucle d'horloge
    // de SAUTER l'attente au lieu de la simuler cycle par cycle (cf. run()).
    bool isStopped() const { return (flags & moira::State::STOPPED) != 0; }
    // STOP qui dort vraiment : ni IRQ prenable, ni exception déjà due. Deux exceptions sortent du STOP sans
    // événement. La trace, si T = 1 au début du STOP : [B] M68000PM/AD rév. 1, STOP, p. 6-85. Et, sur 68000, la
    // violation de privilège quand l'opérande efface S : [D] Moira.cpp:317-333 @ 57a7035f, la fiche n'en dit rien.
    bool stopIdle() const {
        return isStopped() && !irqDeliverable() && !(flags & moira::State::TRACE_EXC)
            && (cpuModel != moira::CPUModel::M68000 || reg.sr.s);
    }

    // Arbitrage blitter sous-instruction, port des hooks before/after et
    // do_cycles d'Hatari. Les autres sources restent dispatchées par blocs.
    // Le verrou TAS mémoire couvre readOp→writeOp ; le préfetch est libre.
    // Moira n'appelle ces crochets que pour le 68000 (MoiraDataflow_cpp.h, `if constexpr
    // (C == Core::C68000)`). Sur le Falcon, bus030Cycle et dspHostCycles appellent les deux
    // moitiés communes ci-dessous pour chaque cycle physique du 68030 (cf. bus030Cycle).
    void blitterAccessBegin() {
        g_cur->blitterOverlap = 0;        // le prochain accès exige réellement le bus
        g_cur->blitterBusAccess = true;
        g_cur->blitterStartedInAccess = false;
        g_cur->blitterAccessCounted = false;
        if (g_cur->bus->blitterWinEnd >= 0) noteBlitterPreStart();
    }
    void blitterAccessEnd() {
        g_cur->blitterBusAccess = false;
        if (g_cur->bus->blitterCountCpu && !g_cur->blitterStartedInAccess)
            g_cur->bus->blitter->noteCpuBusAccess(g_cur->sched
                ? g_cur->sched->liveNow() : busOfClock(getClock()));
        g_cur->blitterStartedInAccess = false;
    }
    void willAccessBus(moira::u32 addr, bool write, unsigned size) override {
        blitterAccessBegin();
        g_cur->megaSteAccessHit = false;
        if (g_cur->cpuMul == 2 && g_cur->bus->machine == MachineType::MegaSte) {
            // Hatari choisit hit/miss AVANT les cycles de l'accès. Une prise de
            // bus blitter peut invalider le cache pendant ceux-ci : conserver la
            // valeur déjà lue sur un hit, sans reconsulter le cache après la DMA.
            if (!write && g_cur->bus->megaSteCacheEnabled())
                g_cur->megaSteAccessHit = g_cur->bus->megaSteCacheRead(
                    addr, int(size), g_cur->megaSteAccessValue, superNow());
            if (addr < 0x400000u && !g_cur->megaSteAccessHit) {
                const int slot = int((getClock() + g_cur->cpuBias) & 7);
                if (slot) sync(8 - slot);
            }
        } else if (g_cur->cpuMul == 2 && g_cur->bus->machine == MachineType::MegaSt) {
            // [F] Accélération générique du Mega ST : le 68000 double sa fréquence,
            // les accès à la carte mère gardent leur durée nominale de quatre cycles bus.
            // Aucun accélérateur réel n'est modélisé. Une mesure sur une carte donnée
            // serait nécessaire pour préciser les états d'attente et leur phase.
            const int slot = int((getClock() + g_cur->cpuBias + 2 * g_ramSlotPhase) & 7);
            if (g_ramSlot && addr < 0x400000u && slot) sync(8 - slot);
            sync(4);
        } else {
            alignRamBus(addr);
        }
    }
    void didAccessBus() override { blitterAccessEnd(); }
    void setBusLock(bool locked) override { g_cur->blitterRmw = locked; }
    void runBlitter() {
        const moira::i64 before = getClock();
        if (g_cur->sched->runBlitterTo(g_cur->sched->liveNow())) {
            // Un accès que la tranche a retenu avant AS se fera après elle : il compte parmi les
            // 64 du CPU. Seul celui entré dans la fenêtre de comptage est déjà au compte du blitter.
            // [D] stBlitter.sv:241-250 @ a00deb5b, tout front d'AS compte ; banc gap*.
            g_cur->blitterStartedInAccess = g_cur->blitterBusAccess && g_cur->blitterAccessCounted;
            // Le crédit couvre des cycles internes recouverts par la tranche, jamais l'accès retenu,
            // qui reste à faire en entier.
            g_cur->blitterOverlap = g_cur->blitterBusAccess && !g_cur->blitterAccessCounted
                                  ? 0 : getClock() - before;
        }
    }
    // Garder les registres de la boucle d'arbitrage hors du chemin courant de sync().
    [[gnu::noinline]] void syncWithBlitter(int n) {
        while (n > 0) {
            // Port de Blitter_Check_Simultaneous_CPU : consommer aussi le
            // crédit créé PENDANT ce SYNC (p.ex. les cycles internes MULU).
            const int overlap = int(std::min<moira::i64>(n, g_cur->blitterOverlap));
            g_cur->blitterOverlap -= overlap;
            n -= overlap;
            if (!n) break;
            const bool pending = !g_cur->inReset && !g_cur->blitterRmw
                              && g_cur->sched && g_cur->bus->blitterWinEnd >= 0;
            const int step = pending ? std::min(n, 2) : n;
            setClock(getClock() + step);
            n -= step;
            if (pending) runBlitter();
        }
    }

    // Durée jusqu'au n-ième front de XCPUCLK. Le calcul à partir de la phase
    // courante évite de payer 13 horloges à chaque cycle de 250 ns (12,5).
    int dfbMotherboardClocks(int edges) const {
        const int64_t mb = neost::pacing::cpuHzInt() * ((g_cur->bus->falconBusControl() & 1) ? 2 : 1);
        const int64_t phase = (getClock() % kDfbHz) * mb % kDfbHz;
        return int((edges * kDfbHz - phase + mb - 1) / mb);
    }
    void dfbBridgeWait(int motherboardEdges, int tableCredit) {
        // clockmux.v : le CPLD désactive CLKOSC sur son front descendant,
        // puis autorise XCPUCLK sur le front descendant de celui-ci. Une
        // adresse émise par le domaine rapide ne peut utiliser le front de
        // carte mère qui précède cette bascule. Entre deux cycles lents
        // consécutifs le multiplexeur est déjà sur XCPUCLK.
        const bool switching = getClock() >= g_cur->dfbSlowUntil;
        const int64_t mbHz = neost::pacing::cpuHzInt() * ((g_cur->bus->falconBusControl() & 1) ? 2 : 1);
        const int64_t phase = (getClock() % kDfbHz) * mbHz % kDfbHz;
        const int64_t remaining = switching
            ? ((kDfbHz + kDfbHz / 2 - phase) % kDfbHz) + kDfbHz / 2
            : 0;
        const int duration = int((remaining + motherboardEdges * kDfbHz + mbHz - 1) / mbHz);
        syncElapsed(std::max(0, duration - tableCredit));
        g_cur->dfbSlowUntil = std::max<int64_t>(g_cur->dfbSlowUntil,
                                              getClock() + dfbMotherboardClocks(2));
    }
    void sync(int n) override {
        if (g_cur->cpuMul == kDfbClock && getClock() < g_cur->dfbSlowUntil && n > 0) {
            const int64_t mb = neost::pacing::cpuHzInt() * ((g_cur->bus->falconBusControl() & 1) ? 2 : 1);
            const auto left = g_cur->dfbSlowUntil - getClock();
            const int slow = int(std::min<int64_t>(n, ((std::min<int64_t>(left, kDfbHz) * mb + kDfbHz - 1) / kDfbHz)));
            n += dfbMotherboardClocks(slow) - slow;
        }
        syncElapsed(n);
    }
    void syncElapsed(int n) {
        if (g_cur->bus->blitterWinEnd < 0 && g_cur->blitterOverlap == 0) {
            setClock(getClock() + n); // chemin chaud sans arbitrage blitter
        } else {
            syncWithBlitter(n);
        }
        // Broches IRQ vidéo PRÉ-ARMÉES (HBL/VBL) : montée au cycle bus EXACT, en
        // cours d'instruction — l'instruction qui ENJAMBE l'événement la voit à son
        // POLL_IPL, comme WinUAE (pin posée dans do_cycles). Cf. Cpu68k::armHblPinAt.
        if (g_cur->pinNextDue >= 0 && busOfClock(static_cast<int64_t>(getClock())) >= g_cur->pinNextDue) {
            const int64_t busNow = busOfClock(static_cast<int64_t>(getClock()));
            if (g_cur->hblPinDue >= 0 && busNow >= g_cur->hblPinDue) { g_cur->hblPinDue = -1; g_cur->hblPinFired = true; g_cur->hblPending = true; }
            if (g_cur->vblPinDue >= 0 && busNow >= g_cur->vblPinDue) {
                g_cur->vblPinDue = -1;
                if (stoppedState()) { g_cur->vblPinFired = true; g_cur->vblPending = true; }
            }
            recomputePinNextDue(*g_cur);
            neostUpdateIpl();
        }
        // DEEP cpuipldelay : propage le niveau IPL désiré vers la broche une fois le délai de
        // reconnaissance (4 cyc) écoulé depuis son changement → POLL_IPL le voit alors, comme
        // WinUAE ipl_fetch_next. Gated NEOST_IPLDELAY ; sinon setIPL est immédiat (cf. neostUpdateIpl).
        if (g_iplDelay && g_cur->desiredIpl != g_cur->appliedIpl
            && getClock() - g_cur->iplChgClock >= static_cast<int64_t>(g_iplDelayCyc)) {   // cycles CPU (fx68k)
            setIPL(static_cast<moira::u8>(g_cur->desiredIpl));
            g_cur->appliedIpl = g_cur->desiredIpl;
        }
    }

    // Committe l'IPL : broche + registre échantillonné (reg.ipl). setIPL ne pose que
    // la broche, que Moira n'échantillonne qu'au point de poll de l'instruction
    // SUIVANTE (pipeline IPL fidèle au 68000) — correct pour un changement en plein
    // accès MMIO, mais à une frontière d'instruction (événement daté MFP_IRQ, délai
    // 4 cyc déjà écoulé) l'exception doit partir AVANT l'instruction suivante,
    // comme Hatari (MFP_ProcessIRQ au test de frontière). Cf. Cpu68k::updateIplNow.
    void commitIpl(moira::u8 lvl) {
        setIPL(lvl);                       // broche (+ CHECK_IRQ si changement)
        reg.ipl = lvl;                     // déjà échantillonné : visible immédiatement
        flags |= moira::State::CHECK_IRQ;  // force le re-test même si la broche n'a pas bougé
    }

    // Une IRQ est-elle DÉJÀ prenable (niveau échantillonné > masque SR) ? Sert au
    // saut d'attente STOP de Cpu68k::run : si oui, le prochain execute() sort du
    // STOP au cycle COURANT — il ne faut PAS téléporter l'horloge au prochain
    // événement (le vrai 68000, niveau-sensible, sert l'IRQ immédiatement ; cas
    // mesuré : « stop #$2100 » avec HBL pendante — raster Super Hang-On).
    bool irqDeliverable() const { return reg.ipl > reg.sr.ipl || (reg.ipl == 7 && !nmiTaken); }

    // CPU en attente STOP ? (fenêtre de commit HBL/VBL : le réveil STOP est
    // niveau-sensible et immédiat — la fenêtre d'échantillonnage ne s'y applique pas).
    bool stoppedState() const { return (flags & moira::State::STOPPED) != 0; }

    // Synchro E-clock à l'ENTRÉE d'exception (port de Hatari M68000_WaitEClock,
    // [D] m68000.c:810 @ f0736b24 + iack_cycle [D] newcpu.c:2971-2990 @ f0736b24) : les IRQ AUTO-VECTORISÉES HBL
    // (niv 2) et VBL (niv 4) attendent le prochain front de l'E-clock (bus/10 =
    // 0,8 MHz) avant de lire leur vecteur → 0..8 cyc selon la phase de l'horloge
    // BUS au moment de l'IACK (motif déterministe {0,8,6,4,2}). Les IRQ VECTORISÉES
    // MFP (niv 6) et SCC (niv 5) n'ont PAS d'attente E-clock (elles fournissent leur
    // vecteur). C'est CE jitter d'entrée qui manquait à NeoST et déphasait le CPU
    // vis-à-vis du faisceau trame à trame. willInterrupt est appelé AVANT
    // l'empilement de trame (MoiraExceptions_cpp.h:508) → latence d'entrée PURE,
    // le timing des instructions reste intact.
    // [B] M68000 User's Manual, Rev. 8 (1993) : p. PDF 43 (3-8), E vaut dix horloges du 68000 (six
    //     bas, quatre haut), sans phase garantie à la mise sous tension ; p. PDF 205 (B-4), § B.2 :
    //     l'IACK autovectorisé est un « normal M6800 read cycle », donc calé sur E, et l'attente est
    //     un nombre entier d'horloges.
    // [A] rapporté : ljbk, STF, 10 déc. 2006 (Atari-Forum p80624) : après STOP, le retard d'une HBL suit d'une trame
    //     à l'autre le cycle 8, 0, 4, 0, 4. C'est l'attente 8, 2, 6, 0, 4 du motif (160 256 ≡ 6 mod 10), ramenée au
    //     créneau de quatre cycles. La phase au démarrage garde le grade D donné ci-dessus.
    // [A] rapporté : Dio, analyseur logique (p212254, 2012) : l'entrée HBL du 68000 tombe au même cycle à chaque ligne ; seul le
    //     nombre d'attentes de l'IACK varie. ijor (p210636) : l'horloge E en est la cause, et le motif est prévisible.
    // ⚠ E suit l'horloge du 68000, pas celle du bus : [B] schéma Mega STE rév. 2 (sha256 db281030…)
    //     f. 1 et 3, la broche E du 68000 attaque les deux 6850, notées « MC68B50 (2MHZ) ». À 16 MHz,
    //     E vaut donc 1,6 MHz : iackSync* et l'ACIA y comptent en horloges du processeur (2026-12-27).
    //     Les deux modèles de diagnostic de cette fonction gardent bus/10.
    void willInterrupt(moira::u8 level) override {
        g_cur->fetched = true;             // l'exception a remplacé l'instruction : pas de recouvrement
        if (cpu32()) return;
        static const bool blitDiag = neost::env::get("NEOST_BLIT_START_DIAG") != nullptr;
        if (blitDiag)
            neost::log::err("[BLIRQ] entry level=%u clock=%lld\n", unsigned(level),
                            (long long)(g_cur->sched ? g_cur->sched->liveNow() : busOfClock(getClock())));
        if (g_iackOn) {                                          // IACK fidèle WinUAE (E-clock @ IACK + bloc occupé)
            if (g_iackAt) return;                                // ← nouveau modèle : tout se fait AU point d'IACK
                                                                 //   (iackSyncBefore/After), plus rien ici.
            // LEGACY (NEOST_IACK_AT=0) : E-clock + bloc appliqués AVANT l'entrée d'exception,
            // avec un lead-in constant. ⚠ Mesuré (2026-07-02) : SUR-COMPTE de +8 (les SYNC(4)+
            // SYNC(4) stock de Moira restent facturés en plus du bloc) et la phase E-clock est
            // fausse (l'alignement bus du push PClo re-quantifie l'horloge APRÈS ce calcul →
            // positions d'impulsion uniformes mod 4 au lieu du motif mod 20 de Hatari).
            if (level == 2 || level == 4) {                      // auto-vecteur HBL/VBL : E-clock + bloc vidéo
                const int64_t busClk = busOfClock(getClock() + g_iackLead) + g_eclockPhase;
                int wait = 10 - static_cast<int>(((busClk % 10) + 10) % 10);
                if (wait == 10) wait = 0;
                const int add = wait + g_iackVideo;
                if (add) setClock(getClock() + cpuTicks(g_cur->cpuMul, add));
            } else if (level == 6) {                             // MFP vectorisé : bloc MFP, pas d'E-clock
                if (g_iackMfp) setClock(getClock() + cpuTicks(g_cur->cpuMul, g_iackMfp));
            }
            return;
        }
        if (!g_eclockOn || (level != 2 && level != 4)) return;    // opt-in ; auto-vecteurs HBL/VBL seulement
        const int64_t busClk = busOfClock(static_cast<int64_t>(getClock())) + g_eclockPhase;
        int wait = 10 - static_cast<int>(busClk % 10);           // cycles BUS jusqu'au prochain front E
        if (wait == 10) wait = 0;                                // déjà aligné
        if (wait) setClock(getClock() + cpuTicks(g_cur->cpuMul, wait));
    }

    // Port FIDÈLE de Hatari `iack_cycle` ([D] newcpu.c:2958-3019 @ f0736b24) AU point d'IACK du 68000
    // (execInterrupt<C68000> : entre le push PClo et les pushes SR/PChi — cf. hooks
    // Moira.h). Remplace les SYNC(4)+SYNC(4) stock (total 8) par :
    //   HBL/VBL (niv 2/4) : E-clock wait (0..8 bus, motif [0 8 6 4 2], calculé ICI — la
    //     phase d'horloge est déjà quantifiée par l'alignement bus du push PClo,
    //     comme chez Hatari où M68000_WaitEClock lit l'horloge APRÈS ce push) puis
    //     bloc périphérique 10 bus + idle 4 CPU = g_iackVideo (14 à 8 MHz).
    //   MFP (niv 6) : vecteur lu immédiatement (comme MFP_ProcessIACK), puis
    //     bloc périphérique g_iackMfp bus (calibration 16) + idle 4 CPU.
    //   SCC du Mega STE (niv 5) : stock Moira 4/4, plus l'attente de la PAL UA03 (cf. addSccWaitCycles).
    //   Autres : stock Moira 4/4 (inchangé).
    // C'est CE placement qui fait émerger le motif mod-20 (E-clock mod-10 × créneau
    // bus mod-4) des positions d'entrée d'IRQ mesuré chez Hatari — l'ancien modèle
    // willInterrupt+lead le détruisait (positions uniformes mod 4). Cf.
    // docs/MOIRA_WINUAE_CONVERGENCE.md §8. NEOST_IACK_AT=0 restaure l'ancien modèle.
    int iackSyncBefore(moira::u8 level) override {
        if (!g_iackOn || !g_iackAt) return 4;                    // stock Moira
        if (level == 2 || level == 4) {                          // E-clock wait au cycle d'IACK
            // E = CLK/10 : cycles de bus à 8 MHz, horloges du processeur à 16 MHz (cf. willInterrupt).
            const int64_t clk = (g_cur->cpuMul == 2 ? getClock() + g_cur->cpuBias
                                                    : busOfClock(static_cast<int64_t>(getClock()))) + g_eclockPhase;
            int wait = 10 - static_cast<int>(((clk % 10) + 10) % 10);
            if (wait == 10) wait = 0;
            return g_cur->cpuMul == 2 ? wait : cpuTicks(g_cur->cpuMul, wait);
        }
        if (level == 6) return 0;                                // MFP : vecteur immédiat
        return 4;
    }
    int iackSyncAfter(moira::u8 level) override {
        if (!g_iackOn || !g_iackAt) return 4;                    // stock Moira
        // Le temps périphérique est exprimé en cycles bus 8 MHz ; les quatre
        // cycles internes suivants restent des périodes CLK du 68000. Les
        // multiplier aussi à 16 MHz ralentissait artificiellement le CPU.
        // g_iackVideo inclut historiquement ces quatre cycles à 8 MHz.
        if (level == 2 || level == 4) {
            if (g_cur->cpuMul == 2) return g_iackVideo; // cycle VPA : une période de E, dix horloges du processeur
            const int idle = std::min(g_iackVideo, 4); // permet aussi le diagnostic _VIDEO=0
            return cpuTicks(g_cur->cpuMul, g_iackVideo - idle) + idle;
        }
        if (level == 6) return cpuTicks(g_cur->cpuMul, g_iackMfp) + 4;
        if (level == 5 && g_cur->bus->machine == MachineType::MegaSte) return cpuTicks(g_cur->cpuMul, Cpu68k::kMegaSteSccWait) + 4;
        return 4;
    }

    moira::IrqMode readIrqVector(moira::u8 level, moira::u8* vector) const override {
        // Port de « CycInt_Process() + MFP_UpdateIRQ_All au point d'IACK » d'Hatari
        // ([D] newcpu.c:2938-2946 @ f0736b24 branche MFP, :2998-3003 branche vidéo — dans les DEUX
        // cas juste avant l'élection/l'acquittement). En mode bloc, les SYNC de
        // l'entrée d'exception ne dispatchent rien : un timer MFP dont l'échéance
        // tombe dans la fenêtre « frontière d'instruction → IACK » (~10-26 cyc)
        // n'avait pas posé son bit IPR quand Mfp::iack élisait le vecteur (l'élection
        // ne regarde que les IPR posés) → servi un cran trop tard. On dispatche les
        // événements échus AU cycle d'IACK réel. Sans danger pendant l'exception :
        // reg.sr.ipl est déjà monté au niveau servi (execInterrupt), un commit d'IPL
        // par un callback ne déclenche aucune prise parasite ; et le prochain
        // événement HBL/VBL est à une ligne entière (jamais dans la fenêtre).
        // ⚠ REBASE DU QUANTUM AVANT le dispatch, comme le saut STOP (cf. Cpu68k::run) :
        // sans lui, syncTo avance sched.now() jusqu'ici alors que `ran` (mesuré depuis
        // quantumStartBus_) sera ENCORE facturé par le runTo(now+ran) de Machine → le
        // temps écoulé compté DEUX FOIS, et les callbacks lisent liveNow() gonflé.
        // Mesuré sur le banc SHO : sans rebase, tout le raster glisse de ~16 cycles
        // (écritures palette {104..128} → {120..156}, réveil STOP {68,72,76} → {80..96}).
        if (g_iackSync && g_cur->sched && !g_cur->inReset && g_cur->cpuSelf) g_cur->cpuSelf->rebaseQuantumAndSync();
        static const bool blitDiag = neost::env::get("NEOST_BLIT_START_DIAG") != nullptr;
        if (blitDiag)
            neost::log::err("[BLIRQ] iack level=%u clock=%lld\n", unsigned(level),
                            (long long)(g_cur->sched ? g_cur->sched->liveNow() : busOfClock(getClock())));
        // Niveau 6 : MFP d'abord, puis (Falcon030) le DSP.
        // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 : IEO du
        //     MFP-2 commande IEI du
        //     MFP-ST ; le MFP-2 a priorité à l'IACK.
        // [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), schéma C303007-001
        //     rév. L du 8/06/93, SHA-256 05c2d222… — f. 3 (p. PDF 157) : IEI (br. 38) du
        //     MC68901 U31 = XIEI_MFP, tiré à la masse par R146 1 k (J20 br. 25 pour une
        //     carte d'extension, f. 7) ; IACK (br. 49) = XIACK ; IEO (br. 37) = XIEO_MFP →
        //     GAL U44 br. 17 (f. 13, p. 167), qui sort XHACK (br. 22) vers HACK (br. 68) du
        //     DSP56001 (f. 14, p. 168). La HREQ (br. 65) partage XMFPINT avec l'IRQ du MFP.
        // [B] MC68901 (Motorola, janv. 1984), SHA-256 5441a092… § 2.1.4.3 : le MFP dont IEI
        //     est bas passe son vecteur ; § 2.1.4.4 et fig. 7-6 : IEO ne descend que si
        //     aucune interruption acquittable n'est en attente.
        // Déduction : le MFP, en tête de chaîne, répond à tout IACK de niveau 6 où il a une
        //     interruption ; le DSP ne reçoit HACK que lorsque le MFP passe la main.
        // [B] DSP56000/DSP56001 UM (Motorola 1990), SHA-256 036102ba… § 10.2.3.5 p. 10-25
        //     et § 10.2.4.6 p. 10-27 : HACK avec HREQ assertée place IVR sur le bus.
        // [C] Relevé JEDEC de la puce U44 (GAL20V8 « gelesen durch Lyndon Amsdon »,
        //     F030_GALs_Czuba.zip/U44.JED, SHA-256 38d2de3b… ; archive bead7487…), décodé en
        //     mode complexe (SYN = AC0 = 1) avec la table des colonnes de [D] MAME
        //     src/tools/jedutil.cpp, pinfusecolumns_combinatorialcomplex @ ce391499d3 : le
        //     terme de la broche 22 (L0040) ne garde que les colonnes 19, 23 et 27, littéraux
        //     complémentés des broches 19 (MFPINT), 18 (IACK) et 17 (IEOMFP) ; XOR de la broche
        //     22 (L2560) = 0, sortie active basse. XHACK descend donc quand XMFPINT, XIACK et
        //     XIEO_MFP sont bas : le DSP n'est acquitté que si IEO du MFP descend, ce qui
        //     confirme l'ordre ci-dessus. Contrôle de la table : le terme d'AXDSP (L0360)
        //     décode $FFA200-$FFA23F, le port hôte du DSP ([B] Service Guide § 2.1.8.5).
        // [D] F030_GALs_Czuba.zip @ SHA256 bead7487ae15ca98, listing reconstruit
    //     par R. Czuba (1997), U44.LCR:15 : « !HACK = !MFPINT * !IACK *
        //     IEOMFP » ; le « ! » y manque sur IEOMFP et DSPDS, que le relevé donne actifs bas.
        // [D] Hatari newcpu.c:2926-2932 @ 36a8acf0 sert le DSP AVANT le MFP : écart voulu
        //     (docs/HATARI_DIVERGENCES.md).
        if (level == 6 && (g_cur->bus->mfp || g_cur->bus->mfpTt)) {
            int v = g_cur->bus->mfpTt ? g_cur->bus->mfpTt->iack() : -1;
            if (v < 0 && g_cur->bus->mfp) v = g_cur->bus->mfp->iack();
            if (v < 0 && g_cur->bus->dsp && g_cur->bus->dsp->hreq())
                v = g_cur->bus->dsp->interruptVector();
            if (g_cur->tracer) g_cur->tracer->onInterrupt(level, v);
            neostUpdateIpl();
            if (v < 0) return moira::IrqMode::SPURIOUS;
            *vector = moira::u8(v);
            return moira::IrqMode::USER;
        }
        // Le port natif partage le niveau 5, mais le SCC garde son vecteur propre.
        if (level == 5 && g_cur->bus->scc &&
            (!(g_cur->nf && g_cur->nf->irq()) || g_cur->bus->scc->irqActive())) {                 // SCC série : vecteur vectorisé (IACK)
            const int v = g_cur->bus->scc->processIack();
            if (g_cur->tracer) g_cur->tracer->onInterrupt(level, v);
            neostUpdateIpl();
            if (v < 0) return moira::IrqMode::SPURIOUS;
            *vector = moira::u8(v);
            return moira::IrqMode::USER;  // NV armé → vecteur spurious 24 ($60),
                                                               // comme le MFP et Hatari (iack_cycle : vector<0 → 24)
        }
        if (g_cur->tracer) g_cur->tracer->onInterrupt(level, 24 + level);   // VBL/HBL auto-vectorisés
        if (level == 4) g_cur->vblPending = false; else if (level == 2) g_cur->hblPending = false;
        neostUpdateIpl();
        return moira::IrqMode::AUTO;
    }
};

namespace {
// Accès bus CPU signalé au blitter non-hog (Moira seul). Deux rôles, port des
// hooks Blitter_HOG_CPU_mem_access_before/after d'Hatari :
//  - bug « 63 accès » (phase PRE_START) : si l'accès tombe dans la fenêtre de
//    4 cycles précédant la prise de bus, le blitter le compte à tort comme un de
//    SES accès (la tranche suivante n'en fera que 63) ;
// Le comptage APRÈS accès est séparé dans didAccessBus : le 64ᵉ cycle bus
// achevé arme PRE_START (+4), sauf si ce cycle a lui-même déclenché la tranche.
// Date de l'accès = horloge de l'ORDONNANCEUR (Scheduler::liveNow), et pas celle du
// cœur : la fenêtre PRE_START est armée et la tranche reprogrammée avec liveNow()
// (Blitter.cpp:233-234), or les deux horloges sont décalées d'environ 40 cycles — les
// ~40 cycles que Moira::reset() consomme avant que la 1ʳᵉ trame n'ancre frameStart_ sur
// sched.now(). Comparer un timestamp du cœur à une fenêtre du domaine ordonnanceur
// ratait donc la fenêtre, et réinjecter ce timestamp dans schedule() décalait la
// reprise du blitter. (L'écart se résorbait par accident au 1ᵉʳ saut STOP, qui
// resynchronise les deux horloges.) L'ancrage de la trame sur sched.now() est, lui,
// DÉLIBÉRÉ — cf. Machine.cpp : l'ancrer sur busClockNow décalerait la grille faisceau.
void noteBlitterPreStart() {
    if (!g_cur->moira || !g_cur->bus->blitter) return;
    const int64_t t = g_cur->sched ? g_cur->sched->liveNow()
                              : busOfClock(static_cast<int64_t>(g_cur->moira->getClock()));
    if (t >= g_cur->bus->blitterWinStart && t < g_cur->bus->blitterWinEnd) {
        g_cur->blitterAccessCounted = true;
        g_cur->bus->blitter->notePreStartCpuAccess();
    }
}

// Recalcule l'IPL présenté au CPU : MFP (6) > VBL (4) > HBL (2) ; DSP (6) et SCC (5)
// en plus sur Falcon, SCC (5) par le SCU sur Mega STE et TT.
// `commit` (frontière d'instruction UNIQUEMENT) : pose aussi reg.ipl (valeur déjà
// échantillonnée) pour que l'exception parte avant l'instruction suivante — cf.
// NeostMoira::commitIpl.
void neostUpdateIpl(bool commit) {
    // Élection GROUPÉE du MFP, juste avant de lire son signal : c'est l'équivalent NeoST
    // de la boucle CPU d'Hatari (« if (MFP_UpdateNeeded) MFP_UpdateIRQ_All(0) »,
    // [D] newcpu.c:3005 @ f0736b24 et 5509). Toutes les entrées d'interruption d'une même instruction
    // ont posé leur bit et leur date sans élire ; l'élection a donc ici la vue complète :
    // canal par priorité fixe, front IRQ daté de la plus ancienne requête éligible
    // (Mfp::earliestEligible). Ce site est le bon parce que TOUT callback
    // d'ordonnanceur susceptible de lever une IRQ MFP est suivi d'un updateIpl()
    // (cf. Machine.cpp) : aucune entrée ne peut donc rester non élue.
    if (g_cur->bus && g_cur->bus->mfp) g_cur->bus->mfp->flushIrqUpdate();
    bool mfp6 = g_cur->bus && g_cur->bus->mfp && g_cur->bus->mfp->irqPending();
    if (g_cur->bus && g_cur->bus->mfpTt) {
        g_cur->bus->mfpTt->flushIrqUpdate();
        mfp6 |= g_cur->bus->mfpTt->irqPending();
    }
    int lvl;
    // MegaSTE : TOUTES les IRQ sont GATÉES par le SCU (SysIntMask/VmeIntMask) avant
    // d'atteindre le CPU — toujours actif comme `SCU_IsEnabled()` d'Hatari (= MegaSTE/TT).
    // Tout OS MegaSTE programme le SCU tôt au boot (TOS 2.06, EmuTOS 256K, diagnostic).
    // [B] Atari TT030 Computer Field Service Manual C302483-001 rév. B,
    // §2.2.5.1 et §2.2.6.1 : les deux MFP passent par le masque de la SCU.
    if (g_cur->bus && (g_cur->bus->machine == MachineType::MegaSte ||
                       g_cur->bus->machine == MachineType::Tt)) {
        const bool scc5 = g_cur->bus->scc && g_cur->bus->scc->irqActive();  // SCC série niveau 5
        g_cur->bus->scu.syncState(mfp6, scc5, g_cur->vblPending, g_cur->hblPending);
        lvl = g_cur->bus->scu.gatedLevel();                              // plus haut niveau autorisé
    } else if (g_cur->bus && g_cur->bus->machine == MachineType::Falcon) {
        // [B] Atari Falcon030 Service Guide C303062-001 § 2.1.5.2 : 6 = MFP et DSP,
        //     5 = SCC 85C30, 4 = VSYNC, 2 = HSYNC ; 7, 3 et 1 sur le bus d'extension.
        //     Pas de SCU : le COMBO masque et code IPL0-2 lui-même.
        if (g_cur->bus->dsp && g_cur->bus->dsp->hreq()) mfp6 = true;
        const bool scc5 = g_cur->bus->scc && g_cur->bus->scc->irqActive();
        lvl = mfp6 ? 6 : scc5 ? 5 : g_cur->vblPending ? 4 : g_cur->hblPending ? 2 : 0;
    } else {
        lvl = mfp6 ? 6 : g_cur->vblPending ? 4 : g_cur->hblPending ? 2 : 0;
    }
    // [D] ARAnyM ethernet.cpp:553-565 @ 657080fe permet 3, 4 ou 5.
    // FreeMiNT masque le niveau 3 pendant l'attente de la réponse ARP.
    if (lvl < 5 && g_cur->nf && g_cur->nf->irq()) lvl = 5;
    if (g_cur->moira) {
        if (commit) { g_cur->moira->commitIpl(static_cast<moira::u8>(lvl)); g_cur->desiredIpl = g_cur->appliedIpl = lvl; }
        else if (g_iplDelay) {
            // cpuipldelay : enregistre le niveau désiré + l'horloge de changement ; ne propage à la
            // broche (POLL_IPL) que si le délai de 4 cyc est écoulé, sinon sync() le fera plus tard.
            if (lvl != g_cur->desiredIpl) { g_cur->desiredIpl = lvl; g_cur->iplChgClock = g_cur->moira->getClock(); }
            if (g_cur->moira->getClock() - g_cur->iplChgClock >= static_cast<int64_t>(g_iplDelayCyc)) {   // cycles CPU (fx68k)
                g_cur->moira->setIPL(static_cast<moira::u8>(lvl)); g_cur->appliedIpl = lvl;
            }
        }
        else { g_cur->moira->setIPL(static_cast<moira::u8>(lvl)); g_cur->appliedIpl = lvl; }
    }
}
}

CpuCore Cpu68k::parseCore(const std::string& s) {
    std::string l;
    for (char c : s) l += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    // L'ancien cœur Musashi a été retiré : on tolère la valeur historique pour ne pas
    // casser les vieux neost.cfg / scripts, mais on AVERTIT et on reste sur Moira.
    if (l == "musashi" || l == "uae")
        neost::log::err("[cpu] core \"%s\" removed — NeoST uses Moira (cycle-exact).\n", s.c_str());
    return CpuCore::Moira;
}

const char* Cpu68k::coreName(CpuCore) {
    return "moira";
}

// A33 : chaque Cpu68k possède SON état (state_) ; g_cur désigne celui qui tourne.
// Le `throw std::logic_error("Cpu68k supports only one live instance")` qui vivait
// ici a disparu — c'était le plafond qui interdisait le test unitaire d'une
// Machine, l'A/B en un processus et l'anneau MIDI à deux nœuds.
Cpu68k::Cpu68k(Bus& bus, CpuCore core) : core_(core), state_(new CpuState) {
    activate();                 // les callbacks Moira d'initCore visent CET état
    state_->bus = &bus;
    state_->cpuSelf = this;     // cf. rebaseQuantumAndSync (hook d'IACK)
    try {
        initCore();
    } catch (...) {
        state_->cpuSelf = nullptr;
        state_->bus = nullptr;
        throw;
    }
}

Cpu68k::~Cpu68k() {
    delete state_->moira;
    state_->moira = nullptr;
    // Ne pas laisser g_cur pendre sur un état détruit. S'il désignait une AUTRE
    // instance, on n'y touche pas : elle est toujours vivante.
    if (g_cur == state_.get()) g_cur = nullptr;
}

// Rend CETTE instance active : les callbacks Moira et les fonctions libres de ce
// fichier — qui n'ont pas de `this` — passent par g_cur. Appelée au constructeur, à
// l'entrée de run(), à la reprise d'une instruction garée et par les entrées qui
// relisent l'IPL hors de run() (débuts de trame, entrées de l'hôte), donc alterner deux
// CPU se fait sans cérémonie. Le reste de la façade lit *state_.
void Cpu68k::activate() const { g_cur = state_.get(); }

// Transfère à l'ordonnanceur le temps couru depuis le début du quantum, PUIS
// dispatche les événements échus — appelé au point d'IACK réel (≙ le
// « CycInt_Process() juste avant la séquence d'IACK » de Hatari, [D] newcpu.c:2938 @ f0736b24).
// Le rebase est indispensable et doit précéder le dispatch : sans lui, `ran` (le
// retour de run(), mesuré depuis quantumStartBus_) serait facturé une SECONDE fois
// par le runTo(now+ran) de Machine, et les callbacks liraient un liveNow() gonflé.
// Même raisonnement — et même ordre — que le saut d'attente STOP de run().
void Cpu68k::rebaseQuantumAndSync(bool rollFrames) {
    if (!state_->sched || !state_->moira) return;
    const int64_t busNow = busClockNow();
    quantumStartBus_   = busNow;
    quantumStartClock_ = static_cast<int64_t>(state_->moira->getClock());
    // DIAG (NEOST_IACK_DISP=1) : compte les IACK où un événement était RÉELLEMENT
    // échu dans la fenêtre frontière→IACK (le cas que ce dispatch corrige) —
    // sert à prouver que le chemin n'est pas mort et à mesurer sa fréquence.
    static const bool diag = neost::env::get("NEOST_IACK_DISP") != nullptr;
    if (diag) {
        static long total = 0, hits = 0;
        const int64_t nd = state_->sched->peekNextDue();
        ++total;
        if (nd >= 0 && nd <= busNow) ++hits;
        if (total % 100000 == 0)
            neost::log::err("[IACKDISP] %ld/%ld IACK with a due event (%.3f %%)\n",
                            hits, total, 100.0 * double(hits) / double(total));
    }
    if (rollFrames) state_->sched->syncToRollingFrames(busNow);   // vol du blitter (cf. Blitter::billCycles)
    else            state_->sched->syncTo(busNow);
}

// (Ré)initialise le cœur Moira. Appelé par le constructeur ET par setCore()
// (reconfigure à chaud). Suppose qu'un éventuel ancien cœur a déjà été libéré.
void Cpu68k::initCore() {
    activate();
    auto moira = std::make_unique<NeostMoira>();
    moira->selectMachineModel();
    state_->moira = moira.release();
}

// Conservé pour compat (reconfigure à chaud) : libère l'ancien cœur puis ré-init.
// Cœur INCHANGÉ (le cas de tous les reconfigure : Moira est le seul cœur) → no-op :
// recréer l'objet effacerait les breakpoints/watchpoints posés dans le débogueur
// (l'état CPU, lui, est réinitialisé par le reset() que l'appelant enchaîne).
void Cpu68k::setCore(CpuCore core) {
    if (state_->moira && core == core_) return;
    if (state_->moira) { delete state_->moira; state_->moira = nullptr; }
    core_ = core;
    initCore();
}

void Cpu68k::setTracer(Tracer* t) {
    state_->tracer = t;
    state_->execHooks = state_->tracer || state_->heat || state_->profiler;
    if (t) t->setCpu(this);    // le Tracer lit les registres via ce CPU
}

void Cpu68k::setHeatMap(HeatMap* h) {
    if (!h) heatFlush();
    state_->heat = h;
    if (h && !state_->heatExec) state_->heatExec = std::make_unique<HeatExecState>();
    if (!h) state_->heatExec.reset();
    else    state_->heatExec->pending = false;
    state_->execHooks = state_->tracer || state_->heat || state_->profiler;
}

void Cpu68k::setProfiler(Profiler* p) {
    if (state_->profiler == p) return;
    if (state_->profiler) state_->profiler->flush(state_->moira->getClock());
    state_->profiler = p;
    if (p) p->forgetPending();
    state_->execHooks = state_->tracer || state_->heat || state_->profiler;
}

int64_t Cpu68k::coreClock() const {
    return state_->moira->getClock();
}

void Cpu68k::heatNewEpoch() {
    if (state_->profiler) state_->profiler->forgetPending();   // nouvelle chronologie : horloge discontinue
    if (!state_->heat) return;
    if (state_->heatExec) state_->heatExec->pending = false;
    state_->heat->clear();
}

void Cpu68k::heatFlush() {
    HeatExecState* h = state_->heatExec.get();
    if (!h || !h->pending || !state_->heat) return;
    state_->heat->syncClock();
    if (h->epoch == state_->heat->epoch()) state_->bus->heatNoteExec(h->pc, h->len);
    h->pending = false;
}

bool Cpu68k::yieldToHost() {
    const bool was = state_->inExecute;
    state_->inExecute = false;
    return was;
}
void Cpu68k::resumeFromHost(bool inExecute) {
    activate();   // une autre machine a pu tourner pendant que celle-ci était garée
    state_->inExecute = inExecute;
}

// [F] Limites connues sur 68030 (TT, Falcon) : une lecture servie par le cache de
//     données du 68030 ne fait pas de cycle bus, elle n'est donc pas vue (seuls
//     les remplissages de ligne le sont) ; et l'Exec est daté à l'adresse
//     LOGIQUE du PC, juste tant que la PMMU traduit à l'identité. Tranché par :
//     un crochet sur les accès servis par Moira::DCache/ICache et la traduction du
//     PC par la PMMU.
Cpu68k::HeatAccess Cpu68k::heatAccess(uint32_t& pc) const {
    if (!state_->inExecute && !state_->inReset) return HeatAccess::Outside;
    pc = state_->moira->getPC0() & state_->bus->addressMask();
    return state_->moira->heatFetching() ? HeatAccess::Fetch : HeatAccess::Data;
}

void Cpu68k::setScheduler(Scheduler* s) {
    state_->sched = s;               // piloté depuis NeostMoira::sync (cf. en-tête hpp)
}

// Horloge BUS absolue live du cœur (cf. hpp). busOfClock intègre la bascule 8/16 MHz
// du Mega STE. Valide hors run comme en plein milieu d'une instruction.
// Sur l'état de CETTE instance, pas sur le global g_cur : appelable sur une machine
// qui n'est pas la machine active (save/load d'une seconde Machine).
int64_t Cpu68k::busClockNow() const {
    return busOfClock(*state_, static_cast<int64_t>(state_->moira->getClock()));
}
void Cpu68k::rebaseDfbClock(int64_t busDate) {
    if (state_->cpuMul == kDfbClock)
        state_->cpuBias = cpuTicks(kDfbClock, busDate) - state_->moira->getClock();
}
int64_t Cpu68k::busClockOfInstance() const { return busClockNow(); }

// Pas-à-pas : l'instruction COURANTE doit s'exécuter même si un point d'arrêt est posé
// dessus, qu'on y soit arrivé par un arrêt, par un pas précédent ou par une pause.
void Cpu68k::skipBreakpointOnce() {
    state_->bpSkipPc = state_->moira->getPC() & state_->bus->addressMask();
}

int64_t Cpu68k::traceClockNow() const {
    return state_->sched ? state_->sched->liveNow() : busClockNow();
}

void Cpu68k::reset() {
    cancelStepRun();
    activate();   // A33 : cf. run()
    state_->moira->selectMachineModel();
    state_->dspStreamWord = 0;
    state_->ttLatched = 1;
    state_->carriedTail = 0;
    state_->fpuTime = {};
    state_->fpuLastDst = 8;
    state_->faultValid = false;
    state_->grp0Vector = 0;
    state_->inBusError = false;
    // VBL et HBL retenues par le masque : /RESET les efface, comme l'instruction RESET
    // (didExecute). Gardées, une mise sous tension en prenait une dès le démasquage.
    state_->vblPending = state_->hblPending = false;
    state_->vblPinFired = state_->hblPinFired = false;
    state_->hblPinDue = state_->vblPinDue = state_->pinNextDue = -1;
    state_->bus->bootOverlay = true;
    state_->bus->gameCart = false;             // RESB/PORB (netlist 4081P10)
    state_->bus->stePads.resetSelect();        // JOYWE, cf. StePads.hpp
    state_->inReset = true;                    // sync() n'avance pas l'ordonnanceur pendant le reset
    state_->blitterOverlap = 0;
    state_->megaSteAccessHit = false;
    state_->blitterRmw = state_->blitterBusAccess = state_->blitterStartedInAccess
                       = state_->blitterAccessCounted = false;
    // dfb1r5.v : premier front descendant de resetcounter[20] à 500 kHz.
    state_->dfbSlowUntil = state_->bus->falconDfb1() ? state_->moira->getClock() + (1LL << 21) * 100 : 0;
    state_->moira->resetMachineCpu();          // lit SSP/PC via read16OnReset (overlay ROM)
    state_->inReset = false;
    state_->bus->bootOverlay = false;
}

// Une instruction, même si le recouvrement du 68030 la rend gratuite : run(1) en exécuterait alors deux.
int Cpu68k::runOne() {
    oneInstruction_ = true;
    struct Guard { bool& f; ~Guard() { f = false; } } guard{oneInstruction_};
    return run(1);
}

int Cpu68k::run(int cycles) {
    activate();   // A33 : les callbacks Moira qui vont suivre visent CET état
    inRun_ = true;
    struct RunGuard { bool& f; ~RunGuard() { f = false; } } guard{inRun_};   // hors run → delta intra-quantum = 0
    const moira::i64 c0 = state_->moira->getClock();
    quantumStartClock_ = static_cast<int64_t>(c0);   // pour cyclesRunInQuantum()
    // Cible et résultat en cycles BUS (8 MHz). Le point de départ est FIGÉ ici :
    // une écriture $FF8E21 en plein quantum rebase la conversion (state_->cpuBias),
    // mais celle-ci reste continue → les deltas restent exacts.
    quantumStartBus_ = busOfClock(c0);
    // DIAG (NEOST_QDELTA_DIAG=<seuil>, inerte si la variable n'est pas posée) — sonde
    // de non-régression du chantier BL3, dans l'esprit de NEOST_IACK_DISP ci-dessus.
    // Mesure, À L'ENTRÉE du quantum, l'écart entre les deux horloges :
    //     delta = busOfClock(horloge CPU) − sched.now()
    // Tout cycle facturé à l'horloge CPU hors quantum sans être crédité à
    // l'ordonnanceur creuse ce delta : il n'est ni dans `ran` (mesuré depuis
    // quantumStartBus_, réancré juste au-dessus) ni dans now_. C'était le cas des
    // tranches non-hog du blitter — escalier de 136 en 136 jusqu'à 1088 juste avant le
    // plantage de Lethal Xcess en megast ; depuis Blitter::billCycles →
    // Scheduler::addStolenCycles, il reste PLAT.
    // ⚠ delta n'est PAS nul au démarrage : il vaut 40 (Moira::reset lit SSP/PC avant que
    // l'ordonnanceur ne démarre). CONSTANT, absorbé au 1ᵉʳ rebase d'IACK, SANS RAPPORT
    // avec le blitter — ne pas chercher à le « corriger ».
    {
        static const long qdiag = []{ const char* s = neost::env::get("NEOST_QDELTA_DIAG");
                                      return s ? std::strtol(s, nullptr, 0) : -1; }();
        if (qdiag >= 0 && state_->sched) {
            const int64_t delta = quantumStartBus_ - state_->sched->now();
            static long    runs = 0, nonZero = 0;
            static int64_t maxDelta = 0, sumDelta = 0;
            ++runs;
            if (delta != 0) { ++nonZero; sumDelta += delta; if (delta > maxDelta) maxDelta = delta; }
            if (delta >= qdiag)
                neost::log::err("[QDELTA] run#%ld busNow=%lld schedNow=%lld delta=%lld\n",
                                runs, (long long)quantumStartBus_,
                                (long long)state_->sched->now(), (long long)delta);
            if (runs % 100000 == 0)
                neost::log::err("[QDELTA] recap runs=%ld nonzero=%ld (%.3f %%) max=%lld sum=%lld\n",
                                runs, nonZero, 100.0 * double(nonZero) / double(runs),
                                (long long)maxDelta, (long long)sumDelta);
        }
    }
    state_->endSlice = false;                              // un éventuel résidu de préemption ne doit pas couper le 1er pas
    const int64_t targetBus = quantumStartBus_ + cycles;
    while (busOfClock(state_->moira->getClock()) < targetBus) {
        state_->inBusError = false;                        // nouvelle instruction → faute précédente retombée
        if (state_->moira->isHalted()) { state_->moira->setClock(cpuClockForBus(targetBus)); break; }  // double bus fault → CPU arrêté
        instrStartClock_ = static_cast<int64_t>(state_->moira->getClock());   // repère « 1er accès » des wait states
        // DIAG (gated NEOST_HTRACE) — trace cycle-exact d'UNE itération du handler en jeu
        // pour le diff Moira↔WinUAE (traque du +20). Capture le PC + désasm AVANT execute
        // (sinon getPC0() renvoie l'instruction SUIVANTE → désalignement off-by-one), et le
        // coût en cycles APRÈS (delta d'horloge bus). S'arme au PC d'entrée (NEOST_HTRACE_PC)
        // après NEOST_HTRACE_SKIP passages, dump NEOST_HTRACE_N instr sur stderr.
        char htDis[200]; uint32_t htPc = 0; bool htEmit = false;
        if (g_htraceOn) {
            htPc = state_->moira->getPC0() & 0xFFFFFFu;
            if (!state_->htArmed && htPc == g_htPc) { if (g_htSkip > 0) --g_htSkip; else { state_->htArmed = true; state_->htPrev = busClockNow(); } }
            if (state_->htArmed && g_htN > 0) { disassemble(htDis, htPc, sizeof htDis); htEmit = true; }
        }
        // Débogueur : breakpoint « break-before » — stoppe AVANT d'exécuter l'instruction
        // ciblée (le run() rend la main, PC dessus). Le skip-once évite de re-déclencher à
        // la reprise (on est encore SUR le breakpoint). elements()==0 → coût nul.
        // Pas de test pendant un STOP : le PC désigne déjà l'instruction SUIVANTE, que
        // le 68000 n'exécute pas encore — execute() ne fait que dormir jusqu'au prochain
        // événement. Le skip-once y était consommé pour rien et le même point d'arrêt
        // retombait à chaque événement de l'ordonnanceur (1 745 arrêts en 2 trames). Le
        // point d'arrêt tombe au retour de l'exception qui réveille le CPU.
        if ((state_->stepRun != CpuState::StepRun::None || state_->moira->debugger.breakpoints.elements() != 0)
            && !state_->moira->isStopped()) {
            const uint32_t pc = state_->moira->getPC() & state_->bus->addressMask();
            // Step Over d'un appel qui atterrit sur sa propre adresse de retour (« bsr » vers
            // l'instruction suivante, qui dépile ensuite son PC) : arrêt dès l'arrivée, A7 plus
            // bas de 4. Sans cela, la pile ne revenait jamais à son niveau et le pas ne finissait pas.
            bool landed = false;
            if (state_->stepRun == CpuState::StepRun::Over) {
                const uint32_t sp = state_->moira->getSP();
                const bool super = state_->moira->superNow() == state_->stepOverSupervisor;
                landed = state_->stepOverArmed + 1 == state_->instrSeq && pc == state_->stepOverPc
                      && sp == state_->stepOverSp - 4 && super;
                if (pc == state_->stepOverCallPc && sp == state_->stepOverSp && super)
                    state_->stepOverArmed = state_->instrSeq;
            }
            if (landed) {
                cancelStepRun();
                state_->bpHit = true; state_->bpAddr = pc; state_->endSlice = true; break;
            }
            if (pc == state_->bpSkipPc) {
                state_->bpSkipPc = 0xFFFFFFFFu;                 // laissé passer une fois
            } else {
                // La récursion peut revenir à la même adresse avec une autre pile.
                const bool returned = state_->stepRun == CpuState::StepRun::Over && pc == state_->stepOverPc
                    && state_->moira->getSP() == state_->stepOverSp
                    && state_->moira->superNow() == state_->stepOverSupervisor;
                const bool arrived = state_->stepRun == CpuState::StepRun::RunTo && pc == state_->stepOverPc;
                bool userHit = state_->moira->debugger.breakpoints.isSetAt(pc);
                if (userHit && !state_->bpConditions.empty()) {
                    BreakCondition condition;
                    if (breakpointCondition(pc, condition)) {
                        const uint32_t value = reg(int(condition.reg));
                        switch (condition.op) {
                        case BreakCompare::Equal:        userHit = value == condition.value; break;
                        case BreakCompare::NotEqual:     userHit = value != condition.value; break;
                        case BreakCompare::Less:         userHit = value <  condition.value; break;
                        case BreakCompare::LessEqual:    userHit = value <= condition.value; break;
                        case BreakCompare::Greater:      userHit = value >  condition.value; break;
                        case BreakCompare::GreaterEqual: userHit = value >= condition.value; break;
                        }
                    }
                }
                if (returned || arrived || userHit) {
                    cancelStepRun();
                    state_->bpHit = true; state_->bpAddr = pc; state_->endSlice = true; break;
                }
            }
        }
        if (state_->execHooks) state_->traceEmitted = false;   // Tracer et carte de chaleur
        ++state_->instrSeq;                                // cycles de bus du 68030 (bus030Cycle)
        if (state_->stepRun == CpuState::StepRun::Out) state_->stepOutReturning = false;
        {
            state_->inExecute = true;
            struct ExecGuard { bool& f; ~ExecGuard() { f = false; } } execGuard{state_->inExecute};
            const auto fpuStep = state_->bus030 ? state_->moira->fpuBefore() : NeostMoira::FpuStep{};
            const moira::u16 op = state_->bus030 ? state_->moira->getIRD() : 0;
            state_->readWaits = state_->writeWaits = 0;
            state_->fetched = false;
            state_->moira->execute();                      // instruction, IRQ ou attente STOP
            if (state_->bus030) state_->moira->overlap030(op);
            if (fpuStep.valid) state_->moira->fpuAfter(fpuStep);
        }
        // Seul le retour de la sous-routine initiale (ou de l'exception, par RTE) dépile
        // au-delà de son A7, sur la pile du départ. Une arrivée à l'adresse de retour lue au
        // départ, pile au-dessus, compte aussi (retour par JMP après avoir dépilé son PC).
        // Un watchpoint déclenché par le retour garde la priorité.
        if (state_->stepRun == CpuState::StepRun::Out && !state_->moira->isHalted()
            && state_->moira->stackOfBank(state_->stepOutStackBank) > state_->stepOutSp
            && (state_->stepOutReturning
                || (state_->moira->getPC() & state_->bus->addressMask()) == state_->stepOutRet)) {
            cancelStepRun();
            if (!state_->bpHit) {
                state_->bpHit = true;
                state_->bpAddr = state_->moira->getPC() & state_->bus->addressMask();
                state_->endSlice = true;
            }
        }
        if (htEmit) {
            if (g_htBus030) {
                std::fprintf(stderr, "HT030 CPU pc=%08X begin=%lld end=%lld\n", unsigned(htPc),
                             static_cast<long long>(instrStartClock_), static_cast<long long>(state_->moira->getClock()));
            }
            const int64_t now = busClockNow();
            neost::log::err("HT %06X d=%-3lld %s\n", htPc, static_cast<long long>(now - state_->htPrev), htDis);
            state_->htPrev = now; --g_htN;
        }
        // Préemption du bloc CPU : runFrame arme beginRun à chaque bloc, donc elle est
        // toujours active (A34 : le second modèle d'exécution a été supprimé).
        if (state_->endSlice) { state_->endSlice = false; break; }
        // STOP : aucune instruction ne tournera tant qu'un événement ne change pas
        // l'IPL. Au lieu de simuler l'attente cycle par cycle (≈25× plus lent), on
        // saute au PROCHAIN événement armé (borné par la cible du bloc) et on le
        // DISPATCHE via syncTo : il peut lever l'IPL → l'execute() suivant sortira du
        // STOP au bon cycle. Sans événement avant la cible, on saute droit à la cible.
        // (≠ ancien modèle : on saute à l'EVENT, pas à la cible, sinon on zapperait
        // tous les events de la trame — la cible du bloc est maintenant la fin de trame.)
        if (state_->moira->stopIdle()) {
            const int64_t busNow = busOfClock(state_->moira->getClock());
            if (busNow >= targetBus) break;
            const int64_t nd = state_->sched ? state_->sched->peekNextDue() : -1;
            int64_t jumpTo = (nd > busNow && nd < targetBus) ? nd : targetBus;
            // PHASE DU 68000 GARDÉE PENDANT LE SAUT (2026-11-12, cf. g_stopPhase) : le saut
            // avance d'un nombre PAIR de cycles CPU ; une échéance impaire est servie au
            // cycle pair suivant, le premier où le 68000 peut voir l'IPL.
            moira::i64 jumpClk = cpuClockForBus(jumpTo);
            if (g_stopPhase && !machineHas68030(state_->bus->machine) && ((jumpClk - state_->moira->getClock()) & 1)) {
                ++jumpClk;
                jumpTo = busOfClock(jumpClk);
            }
            state_->moira->setClock(jumpClk);
            // REBASE **AVANT** le dispatch — l'ordre compte. syncTo() exécute les
            // callbacks, et ceux-ci lisent l'heure via Machine::liveNow() = sched.now() +
            // cpu.cyclesRunInQuantum(). Rebaser après laissait cyclesRunInQuantum() valoir
            // encore (jumpTo − quantumStart) pendant tout le dispatch : les callbacks
            // voyaient liveNow() = jumpTo + δ, le temps écoulé compté DEUX FOIS. Mesuré
            // sur un boot EmuTOS nu : 1208 dispatches HBL sur 15780 (7,7 %), δ jusqu'à
            // 112 cycles ; ramenés à 0 par ce rebase (repro : NEOST_HBL_DIAG=1, comparer
            // « sched= » et « live= » — ils doivent être ÉGAUX par construction, le CPU
            // étant garé en STOP au cycle dispatché). Ce que ça corrigeait concrètement :
            // Mfp::updateIrq comparait cet instant gonflé à irqTime_+4, ratait la fenêtre
            // et armait MFP_IRQ trop tard — un retard d'IRQ Timer B (rasters) qui
            // n'apparaissait QUE lorsque le CPU dormait en STOP, donc invisible des
            // étalons qui bouclent en polling.
            quantumStartBus_   = jumpTo;
            quantumStartClock_ = static_cast<int64_t>(state_->moira->getClock());
            if (state_->sched) state_->sched->syncTo(jumpTo);    // dispatche l'event au saut (peut lever l'IPL)
            // REBASE du quantum : syncTo vient d'avancer sched.now() jusqu'à jumpTo,
            // or `ran` (retour de run) et cyclesRunInQuantum() mesuraient encore depuis
            // l'ANCIEN début → le saut était compté DEUX fois (une par syncTo, une par
            // le runTo(now+ran) de Machine). Conséquence mesurée (EL in-game) :
            // sched.now()/liveNow prenait une avance δ = jumpTo − quantumStart (4..26 cyc)
            // sur l'horloge CPU pour tout le reste de la trame → TOUTE la datation vidéo
            // (beamClock, compteur $8209, écritures freq/res) décalée de δ vs les créneaux
            // bus — impossible sur le vrai matériel (même horloge) ; quand δ ≡ 2 (mod 4)
            // le calibrateur beam-sync d'Enchanted Land déverrouillait (lock 47 % vs 100 %
            // Hatari). Après rebase : liveNow == horloge CPU, ran n'inclut plus le saut.
            // (le rebase lui-même est fait AVANT le syncTo ci-dessus, cf. son commentaire)
        }
        if (oneInstruction_) break;
    }
    return static_cast<int>(busOfClock(state_->moira->getClock()) - quantumStartBus_);
}

// Wait states de bus (cf. en-tête / Hatari M68000_SyncCpuBus). Appelé par le Shifter
// PENDANT l'exécution d'une instruction (depuis read8/write8 d'un registre aligné 4
// cycles) : on avance l'horloge du cœur, ce qui rallonge l'instruction en cours et
// décale tous les accès suivants (la contention de bus du vrai matériel).
// ⚠ INVARIANT DE FACTURATION (chantier BL3) — cette primitive n'avance QUE l'horloge du
// cœur. Tant que l'appel a lieu DANS un run(), c'est suffisant : `ran` (retour de run,
// mesuré depuis quantumStartBus_) le capte et Machine::runFrame le reverse à
// sched.now(). Un appel HORS run(), lui, échapperait à l'ordonnanceur — c'était le bug
// BL3. Le SEUL facturateur hors quantum est Blitter::billCycles depuis Blitter::onSlice,
// et il crédite lui-même l'ordonnanceur (Scheduler::addStolenCycles) ; les cinq autres
// appelants (Shifter ×2, addPsgWaitCycles, addMfpWaitCycles, addAciaWaitCycles) sont
// tous sur un chemin d'accès mémoire, donc dans le quantum.
// On n'a délibérément PAS mis le crédit ici, ni d'assert « jamais hors run » : les
// helpers ci-dessous sont AUSSI atteignables par une lecture d'OBSERVATION hors machine
// — p.ex. serialLoopbackSelfTest (src/headless/main_headless.cpp) fait
// `machine.bus.read8(0xFFFA01)`, que Bus::read8 route vers addMfpWaitCycles(). Un hook
// générique ferait avancer l'horloge ÉMULÉE au gré d'une simple lecture de débogage.
void Cpu68k::addBusWaitCycles(int n) {
    if (n <= 0) return;
    // `n` est en cycles BUS (8 MHz) : à 16 MHz l'horloge du cœur compte des cycles
    // CPU, deux fois plus fins → ×state_->cpuMul.
    state_->moira->setClock(state_->moira->getClock() + cpuTicks(state_->cpuMul, n));
}

// Attentes du YM2149.
// 68000 (ST, Mega ST, STE, Mega STE) : UN cycle de 8 MHz par cycle de bus. Le réalignement du
// prochain accès RAM sur son créneau de quatre cycles fait le reste ; un code en ROM ne l'a pas
// ([A] rapporté : Hatari cpu/memory.c:1778 @ 36a8acf0, « tested on real STF, no bus wait from ROM »).
// [B] ST-4081 (ST4081S.PDF, sha256 935c4dd9), feuille 8 : /DTACK du YM passe par deux bascules à
//     8 MHz (P8015, P8016), donc un cycle trop tard pour S4 ; feuille 3, P3018 : la sélection ne
//     dépend que d'/AS et de A23-A8, en lecture comme en écriture. ST et Mega ST : pas de schéma du GLUE.
// [A] rapporté, sans machine nommée : Hatari psg.c:118-148 et :469 @ 36a8acf0 (« verified wait
//     states », « measured on real STF »). Un cycle par accès, réaligné, redonne les quinze durées
//     relevées, clr.b (12+8) et tas (16) compris (tests/ym_movem_wait_logic.cpp).
// Falcon : tout est dans bus030Clocks (10 horloges par cycle de bus).
// [F] TT : quatre cycles par instruction, héritage du ST ; à trancher par la mesure
//     d'une suite de move.b vers $FF8800 au Timer A.
void Cpu68k::addPsgWaitCycles(uint32_t addr) {
    if (state_->bus->machine == MachineType::Falcon) return;
    if (!machineHas68030(state_->bus->machine)) {
        if ((addr & 1) && state_->bus->ioAccessWidth() >= 2) return;   // second octet du même cycle
        addBusWaitCycles(1);
        return;
    }
    if (instrStartClock_ != psgPrevInstrClock_) {         // nouvelle instruction → 4 cyc
        psgPrevInstrClock_ = instrStartClock_;
        psgInstrWords_ = 1;
        addBusWaitCycles(4);
        return;
    }
    if (addr & 1) return;                                 // second octet du même mot
    const uint16_t op = state_->moira->getIRD();
    const bool movem = (op & 0xFB80) == 0x4880 && (op & 0x38) != 0;   // mode 0 : EXT
    if (movem && psgInstrWords_++ % 4 == 0) addBusWaitCycles(4);
}

// SCC du Mega STE : trois cycles de 8 MHz d'attente par accès, IACK de niveau 5 compris.
// [B] Équations d'Atari de la PAL UA03 (C301899-001, SCCCTL.DOC, archive.org atari-hq-archive-1, sha256 ca57650b…) :
//     un séquenceur de trois bascules sur CLK8 part de la sélection sous /AS et rend /DTACK au 4e front ; XIACK5 suit la
//     même séquence. Déduit : un cycle sans attente veut /DTACK dès le 1er front, d'où trois de plus.
// [F] À 16 MHz s'ajoute la phase de CLK8, non comptée. Tranché par une suite de move.b $FF8C81 chronométrée sur Mega STE.
void Cpu68k::addSccWaitCycles(uint32_t addr) {
    if (state_->bus->machine != MachineType::MegaSte) return;
    if (!(addr & 1) && state_->bus->ioAccessWidth() >= 2) return;      // l'octet impair du même cycle compte
    addBusWaitCycles(kMegaSteSccWait);
}

// Attente du MFP 68901, à chaque accès.
// 68000 (ST, Mega ST, STE, Mega STE) : TROIS cycles de 8 MHz pour un accès parti sur un front de CLK4, QUATRE s'il part un
// cycle à côté : le MFP rend /DTACK au rythme de son horloge à 4 MHz. Le réalignement du prochain accès RAM s'y ajoute.
// Depuis la RAM, tout accès part aligné et l'on retrouve les 4 cycles d'Hatari (mfp.c @ 36a8acf0).
// [A] Dio, STFM, analyseur logique, Atari-Forum p=255994 (30 juillet 2014), tracegen_write_1.png et tracegen_read_1.png :
//     7,0 horloges d'/AS à /AS pour l'accès au MFP (4,0 ailleurs) ; l'accès RAM suivant prend 5,0. Une écriture et une
//     lecture, toutes deux parties d'un cycle aligné. Relevé : docs/ATARI_FORUM_MESURES.md.
// [B] MK68901 (SGS-Thomson), p. 21 et fig. 21-22 p. 24 : /CS reconnu sur un front descendant de CLK (50 ns avant),
//     /DTACK au plus 220 ns après le front descendant suivant. Déduit : la trace donne /DTACK 437 ns après /AS. Parti
//     125 ns plus tard, l'accès n'atteint le même front que si la puce répond en 12 ns ou moins : il attend le suivant.
// [F] Le départ décalé, le STE et le Mega STE n'ont pas été relevés. Tranché par la même capture sur un accès depuis la ROM.
// Falcon : 10 à 13 horloges à 16 MHz, 6 ou 7 à 8 MHz (une de plus en écriture), selon la phase de CLK4.
// [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) pour CLK4, /MFPCS et le trajet de DSACK1, avec la réponse du MFP
//     déduite de la trace de Dio ci-dessus : front descendant qui reconnaît /CS, puis 250 + 125 ns.
//     [F] Phase de CLK4 face à l'horloge émulée ; une puce plus lente (220 ns) ajouterait deux horloges.
// TT : garde 4, cf. les attentes d'E/S du 68030 plus haut.
void Cpu68k::addMfpWaitCycles(bool write) {
    if (state_->bus->machine == MachineType::Falcon) {
        const int     mul = state_->cpuMul;
        const int64_t clk = state_->moira->getClock() + state_->cpuBias;
        if (mul == 1) {
            state_->moira->setClock(state_->moira->getClock() + 2 + int(clk & 1) + (write ? 1 : 0));
            return;
        }
        // En CPUCLK de la carte mère, comme addAciaWaitCycles ; bus030Clocks a payé quatre horloges.
        const int64_t e = mul == 2 ? clk : mul == 4 ? clk >> 1 : 2 * busClockNow();
        const int extra = 6 + int(-e & 3);
        state_->moira->setClock(state_->moira->getClock() + cpuTicks(mul, extra) / 2);
        return;
    }
    if (machineHas68030(state_->bus->machine)) { addBusWaitCycles(4); return; }
    const int mul = state_->cpuMul;
    // Départ de l'accès : ce rappel tombe deux horloges du cœur plus tard, après le SYNC(2) de Moira.
    const int64_t start = state_->moira->getClock() + state_->cpuBias - 2;
    const int toClk4 = int((2 * mul - (start & (2 * mul - 1))) & (2 * mul - 1));   // mul vaut 1 ou 2
    state_->moira->setClock(state_->moira->getClock() + 3 * mul + toClk4);
}

// Wait states ACIA 6850 (port Hatari acia.c:ACIA_AddWaitCycles).
// [A] rapporté : Hatari acia.c:128-142 @ 36a8acf0, sur un 520 STF : move.b, move.w, move.l, movep.w et movep.l
//     durent 8, 8, 12, 16 et 24 cycles, plus 6 par octet lu, plus l'attente de l'E-Clock. 6 cycles à chaque accès,
// plus la synchro sur l'E-Clock (0,8 MHz = CPU/10 à 8 MHz) : on patiente jusqu'au prochain multiple
// de 10 cycles (0..8 cyc, motif [0 8 6 4 2] ; port M68000_WaitEClock).
// [B] M68000UM Rev. 8 (sha256 e41cbe7e), annexe B, p. B-3 et B-4 (PDF 204-205) : CHAQUE cycle VPA attend que E
//     soit bas et finit sur son front descendant. Un accès enchaîné (movep, move.l) retombe donc sur la grille sans
//     attente, 10 cycles après le précédent : c'est le « plus 6 par octet » relevé. Un accès séparé par un autre
//     cycle de bus (clr.b, bset : lecture, préchargement, écriture) attend le front suivant.
// [B] Mega STE à 16 MHz : E suit le 68000 (1,6 MHz, schéma rév. 2 f. 1 et 3, « MC68B50 (2MHZ) »), donc mêmes comptes en
//     horloges du processeur, à chaque accès. [F] Phase de E après la bascule 8/16 MHz.
//
// Falcon : E n'est pas celle du 68000 mais CPUCLKB/8, soit 2 MHz à 16 MHz.
// [B] Service Guide C303062-001, schéma C303007-001 rév. L, f. 13 (p. PDF 167) : CPUCLKB cadence U62 et U63 et, inversée
//     par U67, le compteur QA-QC de U67 ; f. 3 (p. 157) : QC devient ECLK (R233), broche E des deux 6850 ; nomenclature :
//     « 68B50 », la version à 2 MHz.
// [C] Relevés des puces U62, U63 et U67 (« GAL 16V8, gelesen durch Lyndon Amsdon », gals.zip, hardware.atari.org, sha256
//     45f563b9…, décodés fusible par fusible) : QA, QB, QC suivent un code de Gray de huit états (E haut dans les quatre
//     derniers) ; sous /VPA, U62 arme P16 aux états 1 à 3 puis abaisse Z3A à l'état 6 ; U63 en fait aussitôt DSACK1.
//     Le 68030 l'échantillonne une horloge plus tard et prend la donnée à la suivante ([B] MC68030 UM § 7.3.1), donc sur le
//     front descendant de E, ce qui recoupe le calcul. Un cycle dure 6 à 13 horloges, chacun resynchronisé.
// [F] Phase du compteur face à l'horloge émulée et délai de /VPA dans le COMBEL (compté nul). Tranché par : XVPA et ECLK
//     relevés ensemble sur un Falcon.
//
// TT : E est une horloge libre de 1 MHz du MCU, et le cycle s'y synchronise au timing d'un 6800 à 1 MHz.
// [B] Atari, « TT MCU » (techpubs, PGSTREAM/TEXT/MCU.TXT, sha256 40d321e2…), « 6800 Periferals » et « CLOCKS ».
// [B] MC6850 (294a8b9f…), p. 4 : adresse établie 160 ns avant E, E haut 450 ns au moins.
// [F] Déduit : fin du cycle sur le front descendant de E, 22 horloges de 32 MHz (660 ns) au moins après son début ; phase
//     de E inconnue. Tranché par : une suite de move.b $FFFFFC00 chronométrée au Timer A sur un TT.
void Cpu68k::addAciaWaitCycles() {
    const MachineType machine = state_->bus->machine;
    if (machine == MachineType::Falcon) {
        const int     mul = state_->cpuMul;
        const int64_t clk = state_->moira->getClock() + state_->cpuBias;
        // Horloges CPUCLKB : celles du processeur d'origine, la moitié de celles d'un 68040 à 32 MHz.
        const int64_t e = mul <= 2 ? clk : mul == 4 ? clk >> 1 : 2 * busClockNow();
        const int extra = falconAciaClocks(int(e & 7)) - 4;   // bus030Clocks a payé le reste
        state_->moira->setClock(state_->moira->getClock() + (mul == 1 ? extra : cpuTicks(mul, extra) / 2));
        return;
    }
    if (machine == MachineType::Tt) {
        const int64_t clk = state_->moira->getClock() + state_->cpuBias + state_->deferredClocks;
        const int64_t e = clk * 4 / state_->cpuMul;                           // en horloges de 32 MHz
        state_->moira->setClock(state_->moira->getClock() + (ttAciaClocks(int(e & 31)) - 4) * state_->cpuMul / 4);
        return;
    }
    if (machine == MachineType::MegaSte && state_->cpuMul == 2) {
        const int64_t clk = state_->moira->getClock() + state_->cpuBias - 2;   // même retrait qu'à 8 MHz, ci-dessous
        const int toE = int((10 - ((clk % 10) + 10) % 10) % 10);
        state_->moira->setClock(state_->moira->getClock() + 6 + toE);
        return;
    }
    int cycles = 6;                                       // coût de base par accès
    const bool eachCycle = !machineHas68030(state_->bus->machine) && state_->cpuMul == 1;
    if (eachCycle || instrStartClock_ != aciaPrevInstrClock_) {
        aciaPrevInstrClock_ = instrStartClock_;
        // E-Clock modélisée à horloge BUS / 10 (0,8 MHz), même à 16 MHz sur Mega STE
        // (Hatari M68000_WaitEClock travaille sur CyclesGlobalClockCounter).
        // ⚠ [B] M68000 User's Manual, Rev. 8 (1993), p. PDF 43 (3-8) : dix horloges du 68000, donc
        //     1,6 MHz à 16 MHz ; cf. willInterrupt.
        // [D] Hatari m68000.c:810-822 @ f0736b24 lit l'horloge au début du cycle bus. Ici, ce rappel tombe 2 cycles
        // plus tard, après le SYNC(2) de Moira : sans ce retrait, l'attente sort décalée de 2 cycles face à celle de l'IACK,
        // et la VBL de l'intro de Vroom [cr Elite] entre trop tard sur STE, ce qui fige ce jeu.
        int toNextE = 10 - static_cast<int>((busClockNow() - 2 + 10) % 10);
        if (toNextE == 10) toNextE = 0;                   // déjà aligné sur l'E-Clock
        cycles += toNextE;
    }
    addBusWaitCycles(cycles);
}

// Cycles écoulés depuis le début du quantum run() courant (cf. en-tête).
int64_t Cpu68k::cyclesRunInQuantum() const {
    if (!inRun_) return 0;     // hors run : l'horloge sched.now() est déjà à jour
    // En cycles BUS (8 MHz), domaine de l'ordonnanceur — d'où la conversion 16 MHz.
    return busClockNow() - quantumStartBus_;
}

void Cpu68k::endTimeslice() {
    state_->endSlice = true;   // testé après l'instruction courante (cf. run)
}

// --- Débogueur : breakpoints PC (délègue au conteneur Guards de Moira) ------------
bool Cpu68k::beginStepOver() {
    auto& cpu = *state_->moira;
    if (cpu.isStopped() || cpu.isHalted()) return false;
    const auto op = cpu.getIRD();
    const auto instr = cpu.getInstrInfo(op).I;
    if (instr != moira::Instr::BSR && instr != moira::Instr::JSR) return false;

    const uint32_t pc = cpu.getPC();
    activate();
    // L'opcode déjà préchargé prime si le programme vient de réécrire ce mot.
    cpu.dasmPatchAddr_ = pc;
    cpu.dasmPatchWord_ = op;
    cpu.dasmLogical_ = true;
    const auto len = cpu.instrLength(pc);
    cpu.dasmLogical_ = false;
    cpu.dasmPatchAddr_ = NeostMoira::kNoDasmPatch;
    if (len < 2) return false;

    clearBreakpointHit();
    skipBreakpointOnce();
    state_->stepOverPc = (pc + uint32_t(len)) & state_->bus->addressMask();
    state_->stepOverSp = cpu.getSP();
    state_->stepOverSupervisor = cpu.superNow();
    state_->stepOverCallPc = pc & state_->bus->addressMask();
    state_->stepOverArmed = ~0ull;
    state_->stepRun = CpuState::StepRun::Over;
    return true;
}

bool Cpu68k::beginStepOut() {
    auto& cpu = *state_->moira;
    if (cpu.isStopped() || cpu.isHalted()) return false;
    clearBreakpointHit();
    skipBreakpointOnce();
    state_->stepOutSp = cpu.getSP();
    state_->stepOutStackBank = cpu.getSR() & 0x3000;   // S et M : USP, SSP/ISP ou MSP
    state_->stepOutCalls.clear();
    cpu.dasmLogical_ = true;                            // lecture sans effet de bord (adresse logique)
    state_->stepOutRet = ((uint32_t(cpu.read16Dasm(state_->stepOutSp)) << 16)
                          | cpu.read16Dasm(state_->stepOutSp + 2)) & state_->bus->addressMask();
    cpu.dasmLogical_ = false;
    state_->stepRun = CpuState::StepRun::Out;
    return true;
}

void Cpu68k::runToAddress(uint32_t addr) {
    clearBreakpointHit();
    skipBreakpointOnce();
    state_->stepOverPc = addr & state_->bus->addressMask();
    state_->stepRun = CpuState::StepRun::RunTo;
}

void Cpu68k::cancelStepRun() { state_->stepRun = CpuState::StepRun::None; }

void Cpu68k::setBreakpoint(uint32_t addr) {
    state_->moira->debugger.breakpoints.setAt(addr & state_->bus->addressMask());
}
bool Cpu68k::setBreakpointCondition(uint32_t addr, BreakCondition condition) {
    if (condition.reg >= 16 || condition.op < BreakCompare::Equal || condition.op > BreakCompare::GreaterEqual)
        return false;
    const uint32_t pc = addr & state_->bus->addressMask();
    setBreakpoint(pc);
    state_->bpConditions.insert_or_assign(pc, condition);
    return true;
}
bool Cpu68k::breakpointCondition(uint32_t addr, BreakCondition& out) const {
    const auto it = state_->bpConditions.find(addr & state_->bus->addressMask());
    if (it == state_->bpConditions.end()) return false;
    out = it->second;
    return true;
}
void Cpu68k::clearBreakpointCondition(uint32_t addr) {
    state_->bpConditions.erase(addr & state_->bus->addressMask());
}
void Cpu68k::clearBreakpoint(uint32_t addr) {
    clearBreakpointCondition(addr);
    state_->moira->debugger.breakpoints.removeAt(addr & state_->bus->addressMask());
}
void Cpu68k::clearAllBreakpoints() {
    state_->bpConditions.clear();
    state_->moira->debugger.breakpoints.removeAll();
}
bool Cpu68k::hasBreakpoint(uint32_t addr) const {
    return state_->moira->debugger.breakpoints.isSetAt(addr & state_->bus->addressMask());
}
int Cpu68k::breakpointCount() const {
    return static_cast<int>(state_->moira->debugger.breakpoints.elements());
}
bool Cpu68k::breakpointByIndex(int nr, uint32_t& outAddr) const {
    const auto a = state_->moira->debugger.breakpoints.guardAddr(nr);
    if (!a) return false;
    outAddr = *a & state_->bus->addressMask();
    return true;
}
bool     Cpu68k::breakpointHit() const       { return state_->bpHit; }
uint32_t Cpu68k::breakpointHitAddr() const   { return state_->bpAddr; }
bool     Cpu68k::breakpointHitIsWatch() const{ return state_->bpWatch; }
void Cpu68k::clearBreakpointHit() {
    cancelStepRun();
    // Skip-once UNIQUEMENT pour un breakpoint PC (le watchpoint est « break-after »,
    // le PC a déjà avancé au-delà de l'instruction fautive → rien à ignorer).
    // Et seulement si l'on est ENCORE arrêté dessus : bpAddr n'est jamais remis à zéro,
    // et le pas-à-pas comme « Continue » passent ici — armer sur une adresse périmée
    // faisait sauter en silence le passage suivant par ce point d'arrêt.
    if (state_->bpHit && !state_->bpWatch
        && (state_->moira->getPC() & state_->bus->addressMask()) == state_->bpAddr)
        state_->bpSkipPc = state_->bpAddr;
    state_->bpHit = false; state_->bpWatch = false; state_->bpRange = false;
}

// --- Débogueur : watchpoints mémoire (accès lecture/écriture d'une adresse) ------
// Délègue au conteneur Guards de Moira (debugger.watchpoints) ; la couche dataflow de
// Moira teste l'accès et appelle NeostMoira::didReachWatchpoint. setAt arme CHECK_WP.
// Adresses normalisées comme le Bus les décode (cf. NeostMoira::watchAddress).
void Cpu68k::setWatchpoint(uint32_t addr) {
    state_->moira->debugger.watchpoints.setAt(state_->bus->normalizeAddress(addr));
}
void Cpu68k::clearWatchpoint(uint32_t addr) {
    state_->moira->debugger.watchpoints.removeAt(state_->bus->normalizeAddress(addr));
}
void Cpu68k::clearAllWatchpoints() {
    state_->moira->debugger.watchpoints.removeAll();
    state_->moira->debugger.watchRanges.removeAll();
}
bool Cpu68k::hasWatchpoint(uint32_t addr) const {
    return state_->moira->debugger.watchpoints.isSetAt(state_->bus->normalizeAddress(addr));
}
int Cpu68k::watchpointCount() const {
    return static_cast<int>(state_->moira->debugger.watchpoints.elements());
}
bool Cpu68k::watchpointByIndex(int nr, uint32_t& outAddr) const {
    const auto a = state_->moira->debugger.watchpoints.guardAddr(nr);
    if (!a) return false;
    outAddr = *a & state_->bus->addressMask();
    return true;
}

// --- Débogueur : watchpoints de plage (liste WatchRanges du patch Moira) ----------
// La liste partage CHECK_WP avec les gardes : sans plage ni garde, la couche dataflow
// ne teste rien. Le test d'une plage est une comparaison d'intervalles, quelle que soit
// sa taille. Les bits WatchRead/WatchWrite valent WatchAccess::READ/WRITE.
static_assert(Cpu68k::WatchRead == moira::WatchAccess::READ && Cpu68k::WatchWrite == moira::WatchAccess::WRITE,
              "WatchKind = bits WatchAccess");
// Une plage se pose en adresses normalisées (cf. NeostMoira::watchAddress). Elle doit
// rester d'un seul tenant une fois normalisée : sinon (au-delà de $FFFFFF sur un bus de
// 24 bits, à cheval sur l'image ST du TT en $FF000000) ses deux bornes normalisées
// couvriraient autre chose que la saisie — elle est refusée.
bool Cpu68k::normalizeWatchRange(uint32_t& lo, uint32_t& hi) const {
    if (lo > hi) std::swap(lo, hi);
    const uint32_t nlo = state_->bus->normalizeAddress(lo), nhi = state_->bus->normalizeAddress(hi);
    if (nhi < nlo || nhi - nlo != hi - lo) return false;
    lo = nlo; hi = nhi;
    return true;
}
bool Cpu68k::setWatchRange(uint32_t lo, uint32_t hi, uint8_t kind) {
    if (!normalizeWatchRange(lo, hi)) return false;
    state_->moira->debugger.watchRanges.set(lo, hi, kind & WatchReadWrite);
    return true;
}
void Cpu68k::clearWatchRange(uint32_t lo, uint32_t hi) {
    if (normalizeWatchRange(lo, hi)) state_->moira->debugger.watchRanges.removeAt(lo, hi);
}
uint8_t Cpu68k::watchRangeKind(uint32_t lo, uint32_t hi) const {
    if (!normalizeWatchRange(lo, hi)) return 0;
    return state_->moira->debugger.watchRanges.accessAt(lo, hi);
}
int Cpu68k::watchRangeCount() const {
    return static_cast<int>(state_->moira->debugger.watchRanges.elements());
}
bool Cpu68k::watchRangeByIndex(int nr, uint32_t& lo, uint32_t& hi, uint8_t& kind) const {
    const moira::WatchRange* r = state_->moira->debugger.watchRanges.rangeNr(nr);
    if (!r) return false;
    lo = r->lo; hi = r->hi; kind = r->access;
    return true;
}
bool Cpu68k::watchRangeHit(uint32_t& lo, uint32_t& hi, uint8_t& kind, uint8_t* access) const {
    if (!state_->bpHit || !state_->bpWatch || !state_->bpRange) return false;
    lo = state_->bpRangeLo; hi = state_->bpRangeHi; kind = state_->bpRangeKind;
    if (access) *access = state_->bpRangeAccess;
    return true;
}

// Save-state : état du cœur Moira + timing du wrapper + vitesse Mega STE (g_cur->cpuMul).
void Cpu68k::serialize(StateArchive& ar, bool hasDspStreamWord, bool hasV102Cpu, bool hasDspHalfClock,
                       bool hasCarriedTail, bool hasFcTags) {
    state_->moira->serializeState(ar, hasFcTags);
    ar(state_->cpuMul);
    // state_->cpuMul convertit entre les horloges bus et CPU (busOfClock/cpuClockForBus)
    // et multiplie les wait-states
    // (addBusWaitCycles : n * state_->cpuMul, Cpu68k.cpp:736). Forgé énorme → débordement /
    // bond d'horloge Moira. On rejette toute autre valeur (rejoue le backup), comme
    // cpl_/lpf_/now_.
    const bool tt = state_->bus->machine == MachineType::Tt;
    const bool mulOk = state_->bus->falconDfb1() ? state_->cpuMul == kDfbClock
                   : state_->card040 ? state_->cpuMul == state_->falcon040Mul
                   : tt              ? state_->cpuMul == 4
                                     : state_->cpuMul == 1 || state_->cpuMul == 2;
    ar.check(mulOk, "CPU multiplier disagrees with machine");
    // Seuils NEOST_IPLFETCH : ré-dérivés de la configuration du processus courant (le
    // fichier n'a pas autorité, cf. serializeState).
    if (ar.loading() && ar.ok()) {
        cancelStepRun();
        state_->moira->applyIplFetchConfig(state_->cpuMul);
    }
    // state_->cpuBias accompagne state_->cpuMul : rebasé à CHAQUE bascule 8/16 MHz et non nul
    // même après retour à 8 MHz — sans lui, busOfClock() rendrait des valeurs d'un
    // autre domaine que sched.now_ après load (fenêtres blitter, dispatch faux).
    ar(state_->cpuBias);
    if (state_->bus->falconDfb1()) {
        ar(state_->dfbSlowUntil);
        ar.check(state_->dfbSlowUntil >= 0 && state_->dfbSlowUntil < (1LL << 56),
                 "DFB1 clock hold outside range");
    }
    if (state_->bus030 && hasCarriedTail) {                                            // v114
        ar(state_->carriedTail);
        ar.check(std::abs(state_->carriedTail) < 4096, "68030 carried tail");
    } else if (ar.loading()) state_->carriedTail = 0;
    if (state_->bus->machine == MachineType::Falcon && state_->falconCpu == FalconCpu::Mc68030) {
        uint32_t next = state_->dspStreamSeq == state_->instrSeq + 1 ? state_->dspStreamWord : 0;
        if (hasDspStreamWord) {
            ar(next);
            ar.check(!next || (next & 3) == 2, "unaligned DSP stream word");
        } else {
            next = 0;
        }
        if (hasDspStreamWord && hasDspHalfClock) { bool unused = false; ar(unused); }   // v112 : demi-horloge abandonnée, octet gardé
        if (ar.loading()) {
            state_->dspStreamWord = next;
            state_->dspStreamSeq = state_->instrSeq + 1;
        }
    }
    if (state_->bus030) {   // v102 : temps qui reste au coprocesseur et dernier registre FP écrit
        int64_t left = std::max<int64_t>(0, state_->fpuTime.busyUntil - state_->moira->getClock());
        uint8_t last = state_->fpuLastDst;
        if (hasV102Cpu) {
            ar(left); ar(last);
            ar.check(left >= 0 && left < 8192 && last <= 8, "FPU time left outside range");
        } else {
            left = 0; last = 8;
        }
        if (ar.loading()) { state_->fpuTime.busyUntil = state_->moira->getClock() + left; state_->fpuLastDst = last; }
    }
    if (tt) {   // v102 : verrous de lecture de la ST-RAM ; un état antérieur repart sans mot tenu.
        uint32_t latched = state_->ttLatched;
        if (hasV102Cpu) {
            ar(latched);
            ar.check(latched == 1 || !(latched & 3), "unaligned TT read latch");
        } else {
            latched = 1;
        }
        if (ar.loading()) state_->ttLatched = latched;
    }
    ar(state_->blitterOverlap);
    ar.check(state_->blitterOverlap >= 0 && state_->blitterOverlap <= (1LL << 40),
             "Cpu68k::blitterOverlap hors plage");
    // Broches IRQ vidéo pendantes (niveau-sensibles jusqu'à IACK) : un HBL tombé au
    // dernier runTo avant la frontière de save avec SR masqué serait perdu au load.
    ar(state_->vblPending); ar(state_->hblPending);
    // Modes opt-in NEOST_IPLDELAY / NEOST_PIN_ARM : latence IPL et broches armées.
    ar(state_->desiredIpl); ar(state_->appliedIpl); ar(state_->iplChgClock);
    ar(state_->hblPinDue); ar(state_->vblPinDue); ar(state_->pinNextDue);
    ar(state_->hblPinFired); ar(state_->vblPinFired);
    ar(quantumStartClock_); ar(quantumStartBus_);
    ar(instrStartClock_); ar(psgPrevInstrClock_); ar(aciaPrevInstrClock_);
    if (ar.loading()) state_->dspStamp = -1;   // aucun opérande du port hôte en cours
}

// Cycles BUS écoulés depuis le début de l'instruction courante (cf. en-tête).
int64_t Cpu68k::cyclesIntoInstr() const {
    if (instrStartClock_ < 0) return 0;
    return busClockNow() - busOfClock(*state_, instrStartClock_);
}

// Bascule 8/16 MHz du Mega STE — cf. Cpu68k.hpp. Le rebasage de g_cur->cpuBias garde
// l'horloge bus CONTINUE au cycle courant (la bascule arrive en plein quantum,
// pendant l'écriture $FF8E21) : busOfClock(c) garde la même valeur avant/après.
void Cpu68k::flush030Caches() { state_->moira->flush030Caches(); }

void Cpu68k::setFpu68881(bool mc68881) { state_->fpu68881 = mc68881; }
void Cpu68k::setFalconCpu(FalconCpu c, int mhz) {
    state_->falconCpu = c;
    state_->falcon040Mul = mhz == 32 ? 4 : 2;
}
FalconCpu Cpu68k::falconCpu() const { return state_->falconCpu; }
int Cpu68k::falconCpuMhz() const {
    if (state_->falconCpu == FalconCpu::Dfb1) return 50;
    return state_->falcon040Mul == 4 ? 32 : 16;
}
bool Cpu68k::is040() const { return state_->moira->is040(); }
const char* Cpu68k::modelName() const { return state_->moira->modelName(); }
bool Cpu68k::fpu68881() const { return state_->fpu68881; }

void Cpu68k::setMegaSteSpeed(bool sixteenMhz) {
    if (machineHas68030(state_->bus->machine)) return;
    setBusSpeed(sixteenMhz);
}

void Cpu68k::setBusSpeed(bool sixteenMhz) {
    // Le 68040 générique a son horloge propre : $FF8007 bit 0 ne le touche pas (cf.
    // selectMachineModel). Le registre reste lu et écrit comme sur le Falcon.
    if (state_->card040 || state_->bus->falconDfb1()) return;
    const int mul = sixteenMhz ? 2 : 1;
    if (mul == state_->cpuMul) return;
    const int64_t c = static_cast<int64_t>(state_->moira->getClock());
    const int64_t b = busClockOfInstance();
    state_->cpuMul  = mul;
    state_->cpuBias = (mul == 2) ? (2 * b - c) : (b - c);
    // Seuils du délai IPL : en cycles CPU, inchangés par la vitesse (cf. constructeur) —
    // même chemin qu'au chargement d'un save-state.
    state_->moira->applyIplFetchConfig(mul);
    neost::log::err("[cpu] %s at %d MHz\n", machineName(state_->bus->machine), sixteenMhz ? 16 : 8);
}

bool Cpu68k::megaSte16Mhz() const { return state_->cpuMul == 2 && state_->bus->machine == MachineType::MegaSte; }

bool Cpu68k::supervisor() const {
    return (state_->moira->getSR() & 0x2000) != 0;
}

bool Cpu68k::supervisorBusCycle() const {
    return (state_->moira->getFC() & 4) != 0;
}

bool Cpu68k::halted() const { return state_->moira->isHalted(); }
bool Cpu68k::sleeping() const {
    return state_->moira->stopIdle();
}

// A42 — la dernière faute de groupe 0 (cf. Cpu68k.hpp § Fault). Le vecteur vient de
// `grp0Vector`, latché par willExecute et ENCORE posé quand la faute a doublé.
Cpu68k::Fault Cpu68k::lastFault() const {
    Fault f;
    f.valid  = state_->faultValid;
    f.addr   = state_->faultAddr;
    f.pc     = state_->faultPc & state_->bus->addressMask();
    f.write  = state_->faultWrite;
    f.vector = state_->grp0Vector;
    return f;
}

void Cpu68k::updateIpl() {
    activate();
    neostUpdateIpl();
}

int Cpu68k::iplPin() const { return state_->moira ? state_->moira->getIPL() : 0; }

namespace { bool raiseWindowDefers(); }   // définie plus bas (fenêtre d'échantillonnage IPL)
namespace {
// Broches vidéo au cycle exact, échantillonnées par POLL_IPL : STE à 8 MHz seulement.
// [D] fx68k @ 0602ee46 + gstmcu @ 4a6db7cc, tools/run_stcpu_bench.py : le compteur lu en HBL et en VBL
// concorde sur quatre boucles, MULU et STOP compris, où le commit au dispatch d'Hatari s'écarte
// (une instruction d'écart une ligne sur cinq). La HBL réveille STOP à son dispatch ; la VBL non.
// [F] ST et Mega STE : aucun modèle, ils gardent le commit au dispatch, à 0 px d'Hatari. Tranché
// par : un GLUE modélisé, ou une capture IPL/AS sur un ST.
// [D] Hors STOP, la VBL du STE se prend au dispatch, contre fx68k @ 0602ee46 + GSTMCU @ 4a6db7cc.
// Témoin : l'intro de Vroom [cr Elite] se fige avec la
// broche au cycle, elle passe sous Hatari. Le logiciel réel l'emporte sur le modèle tant qu'aucun relevé ne dit le contraire.
int g_pinArmMask = []{ const char* s = neost::env::get("NEOST_PIN_ARM");
                       return s ? std::atoi(s) : 3; }();
bool pinsAtCycle(const CpuState& s) { return s.cpuMul == 1 && s.bus && s.bus->machine == MachineType::Ste; }
}

void Cpu68k::updateIplNow() {
    activate();
    // Même fenêtre d'échantillonnage que raiseHbl/raiseVbl : un événement MFP dû
    // MOINS de K cycles avant la frontière n'a pas été vu par l'instruction en cours
    // (WinUAE ipl_fetch) → broche pollée, exception après l'instruction SUIVANTE.
    // Mesuré sur Super Hang-On in-game : l'exception Timer B (code varié interrompu)
    // partait ~4 cyc trop tôt en moyenne, décalant toute la chaîne « handler → stop →
    // HBL pendante » du raster (écritures palette à cyc 100 vs plancher oracle 104).
    neostUpdateIpl(/*commit=*/!raiseWindowDefers());
}

// NEOST_RAISE_COMMIT : bit0 = HBL, bit1 = VBL — commit IMMÉDIAT de l'IPL au
// dispatch de l'événement (≙ Hatari CE : CycInt traité à la frontière d'instruction
// + intlev_load/ipl_fetch_now sans délai → exc−broche = 0, mesuré à l'oracle
// instrumenté). DÉFAUT 3 = HBL + VBL (modèle fidèle complet, 2026-07-02) :
// l'ancien blocage « le commit VBL casse le loader d'Enchanted Land » était en
// réalité le DOUBLE COMPTAGE du saut STOP dans la comptabilité de quantum
// (cf. Cpu68k::run, rebase de quantumStartBus_) — corrigé, le commit VBL passe
// (loader OK, lock moteur 100 %, étalons TOUS OK). Sans commit (bit à 0) :
// broche pollée → reconnaissance UNE instruction plus tard (l'ancien modèle).
namespace { int g_raiseCommit = []{ const char* s = neost::env::get("NEOST_RAISE_COMMIT");
                                    return s ? std::atoi(s) : 3; }();
// NEOST_RAISE_WINDOW (opt-in expérimental, défaut 0 = commit inconditionnel) :
// fenêtre d'échantillonnage IPL à la frontière (cyc bus). Modèle « WinUAE ipl_fetch » :
// un événement dû MOINS de K cycles avant la frontière serait différé d'une instruction.
// MESURÉ (2026-08-06, banc SHO in-game + oracle instrumenté) : les frontières de prise
// d'IRQ de Hatari CE correspondent au commit SANS différé (positions d'exception Timer B
// 404/408/412/416 quasi identiques des deux côtés) — l'écart résiduel était l'IACK MFP
// (cf. g_iackMfp = 16), PAS un différé. K>0 SUR-diffère (queue tardive excédentaire).
// Gardé en A/B pour de futures divergences de frontière.
int g_raiseWindow = []{ const char* s = neost::env::get("NEOST_RAISE_WINDOW");
                        return s ? std::atoi(s) : 0; }();
// La fenêtre s'applique-t-elle à ce dispatch ? (hors STOP : réveil niveau-sensible
// immédiat, validé exact à l'oracle — cf. stoppedState).
bool raiseWindowDefers() {
    if (!g_cur->sched || !g_cur->moira) return false;
    const int64_t due  = g_cur->sched->firingDue();
    const bool stopped = g_cur->moira->stoppedState();
    const bool defer   = !stopped && g_raiseWindow > 0 && due >= 0
                      && g_cur->sched->now() - due < g_raiseWindow;
    // DIAG (NEOST_RAISE_DIAG=1) : marge frontière−échéance, état STOP et décision.
    static const bool diag = neost::env::get("NEOST_RAISE_DIAG") != nullptr;
    if (diag) neost::log::err("[RWD] due=%lld now=%lld stop=%d defer=%d\n",
                              (long long)due, (long long)(g_cur->sched->now()),
                              stopped ? 1 : 0, defer ? 1 : 0);
    return defer;
} }
void Cpu68k::raiseVbl() {
    activate();
    // Broche déjà montée au cycle exact : l'IACK a pu l'acquitter avant ce dispatch, ne pas relever.
    if (state_->vblPinFired) { state_->vblPinFired = false; neostUpdateIpl(false); return; }
    // Saut de STOP : la broche n'a pas monté, ce dispatch la remplace.
    if (state_->vblPinDue >= 0) { state_->vblPinDue = -1; recomputePinNextDue(*state_); }
    state_->vblPending = true;
    // COMMIT IMMÉDIAT (2026-07-02, mesuré à l'oracle instrumenté [HPIN]/[HEXC] :
    // chez Hatari CE, les événements vidéo sont traités À LA FRONTIÈRE d'instruction
    // (CycInt_Process) et `intlev_load → ipl_fetch_now` pose regs.ipl[0] SANS délai →
    // l'exception démarre AU MÊME CYCLE que le changement de broche, exc−pin = 0 sur
    // 12709/12711 échantillons du banc poll-entry). L'ancien chemin broche-POLLée
    // (neostUpdateIpl sans commit) faisait reconnaître UNE instruction plus tard.
    // Le callback d'événement EST une frontière d'instruction (modèle bloc) → commit sûr.
    neostUpdateIpl(/*commit=*/(g_raiseCommit & 2) != 0 && !raiseWindowDefers()
                              && (!(g_pinArmMask & 2) || !pinsAtCycle(*state_) || !state_->moira->stoppedState()));
}

void Cpu68k::raiseHbl() {
    activate();
    if (state_->hblPinFired) {
        state_->hblPinFired = false;
        // La broche peut monter dans le dernier SYNC(2) d'un STOP, avant son
        // dispatch. Comme dans le chemin non préarmé ci-dessous, le CPU arrêté
        // doit voir le niveau dès ce dispatch. Sans commit, un événement tiers
        // juste avant HBL ajoutait une itération de STOP, puis parfois 10 cycles
        // d'E-clock : shforstv ratait son retrait gauche en STE (+12 cycles).
        // Ne pas réarmer hblPending : l'IACK a pu déjà acquitter la broche.
        // Test interne : 512 lectures identiques avec/sans événement sans effet
        // aux huit phases précédant HBL ; deux phases échouaient avant.
        neostUpdateIpl((g_raiseCommit & 1) != 0 && state_->moira->stoppedState());
        return;
    }
    if (state_->hblPinDue >= 0) { state_->hblPinDue = -1; recomputePinNextDue(*state_); }
    state_->hblPending = true;
    // même modèle que raiseVbl + fenêtre d'échantillonnage (cf. g_raiseWindow)
    neostUpdateIpl(/*commit=*/(g_raiseCommit & 1) != 0 && !raiseWindowDefers()
                              && (!(g_pinArmMask & 1) || !pinsAtCycle(*state_) || state_->moira->stoppedState()));
}

// Pré-armement des broches IRQ vidéo — cf. .hpp. Appelées par Machine au moment
// où l'événement est PLANIFIÉ (l'instant exact est connu d'avance) ; sync() les
// applique au cycle bus près, en cours d'instruction (modèle bloc conservé).
// NEOST_PIN_ARM : masque A/B — bit0 = HBL, bit1 = VBL. DÉFAUT 0 = DÉSACTIVÉ
// (2026-07-02, 2ᵉ mesure à l'oracle instrumenté) : Hatari CE ne lève PAS la
// broche mi-instruction pour les INT vidéo — CycInt est traité À LA FRONTIÈRE
// d'instruction et `ipl_fetch_now` commit sans délai → exc−broche = 0. Le
// modèle fidèle est donc « raise+COMMIT au dispatch » (cf. raiseHbl/raiseVbl),
// PAS le pré-armement mi-instruction. Pire : pré-armement + callback = DOUBLE
// prise (l'exception part dans le bloc, l'IACK efface le pending, puis le
// callback du dispatch re-lève → 2ᵉ HBL, période libre ~427 cyc mesurée au banc
// poll-entry). Gardé en opt-in pour expériences uniquement.
void Cpu68k::armHblPinAt(int64_t busCycle) { if ((g_pinArmMask & 1) && pinsAtCycle(*state_)) { state_->hblPinDue = busCycle; recomputePinNextDue(*state_); } }
void Cpu68k::armVblPinAt(int64_t busCycle) { if ((g_pinArmMask & 2) && pinsAtCycle(*state_)) { state_->vblPinDue = busCycle; recomputePinNextDue(*state_); } }

uint32_t Cpu68k::pc() const {
    return state_->moira->getPC0();
}

uint32_t Cpu68k::reg(int idx) const {
    return idx < 8 ? state_->moira->getD(idx) : state_->moira->getA(idx - 8);
}

uint16_t Cpu68k::sr() const {
    return state_->moira->getSR();
}

Cpu68k::ArchState Cpu68k::archState() const {
    ArchState s;
    const auto& m = *state_->moira;
    for (int i = 0; i < 8; ++i) { s.d[i] = m.getD(i); s.a[i] = m.getA(i); }
    s.usp = m.getUSP();
    s.ssp = m.getISP();             // 68000 : pas de bit M, ISP = SSP
    s.pc0 = m.getPC0();
    s.sr  = m.getSR();
    s.irc = m.getIRC();
    s.ird = m.getIRD();
    s.busClock = busClockNow();
    s.halted  = m.isHalted() ? 1 : 0;
    s.stopped = m.isStopped() ? 1 : 0;
    return s;
}

// Témoin de couverture : Moira::checksum (amont b4ef10cb, MoiraSerialize_cpp.h) hache
// tout ce que le sérialiseur AMONT transfère. NeoST garde son propre format
// (serializeState/serialize030) ; deux machines dont la seconde a rechargé l'état de la
// première doivent rendre le même checksum, sinon un champ du cœur manque au format.
uint64_t Cpu68k::coreChecksum() const {
    return state_->moira->checksum();
}

void Cpu68k::setReg(int idx, uint32_t v) {
    if (idx < 8) state_->moira->setD(idx, v); else state_->moira->setA(idx - 8, v);
}

void Cpu68k::setSr(uint16_t v) {
    state_->moira->setSR(v);
}

uint32_t Cpu68k::usp() const {
    return state_->moira->getUSP();
}

void Cpu68k::debugSetPc(uint32_t addr) {
    activate();   // read16Dasm passe par g_cur
    state_->moira->debugRedirect(addr & state_->bus->addressMask() & ~1u);
}

uint32_t Cpu68k::ssp() const {
    return state_->moira->getISP();
}

void Cpu68k::setUsp(uint32_t v) {
    state_->moira->setUSP(v);
}

void Cpu68k::setSsp(uint32_t v) {
    state_->moira->setISP(v);
}

void Cpu68k::setNatFeats(NatFeats* nf) { state_->nf = nf; }

void Cpu68k::setTrapObserver(std::function<void(uint16_t vector)> observer) {
    state_->trapObserver = std::move(observer);
}

bool Cpu68k::triggerBusError(uint32_t addr, bool write) {
    // Hors exécution d'une instruction Moira, aucun 68000 n'est sur le bus : l'accès
    // vient de l'hôte (débogueur, --dump-at, sonde). Ni throw (rien ne l'attraperait),
    // ni inBusError/faultValid (le CPU émulé n'a pris aucune faute). On rend true :
    // l'appelant abandonne l'accès avec une valeur neutre, comme le registre qui ne
    // répond pas à un accès octet sur le vrai bus.
    if (!state_->inExecute) return true;
    return state_->moira->faultOrHalt(addr, write, true);
}

int Cpu68k::disassemble(char* str, uint32_t addr, size_t capacity) const {
    activate();   // read16Dasm passe par g_cur
    int length;
    // `addr` est logique (PC, adresse du débogueur) : read16Dasm la traduit (68030 sous PMMU).
    state_->moira->dasmLogical_ = true;
    const auto text = state_->moira->disassemble("%i", addr, &length);
    state_->moira->dasmLogical_ = false;
    std::snprintf(str, capacity, "%s", text.c_str());
    return length;
}

// --- Débogueur : état du 68030 (lecture seule, cf. Cpu68k.hpp) ---------------------
// Accesseurs sans effet de bord : ils lisent les membres publics de Moira (reg, mmu.mmu030,
// fpu) et ne passent ni par le bus ni par l'horloge. Ajoutés pour les vues du débogueur
// (GUI, --inspect-at du headless) ; aucun n'entre dans l'état ni dans une empreinte.
Cpu68k::Regs030 Cpu68k::regs030() const {
    Regs030 r;
    const auto& m = *state_->moira;
    r.cpu030 = m.getModel() == moira::CPUModel::M68030;
    if (!r.cpu030) return r;
    r.usp = m.getUSP(); r.isp = m.getISP(); r.msp = m.getMSP();
    r.vbr = m.getVBR(); r.cacr = m.getCACR(); r.caar = m.getCAAR();
    r.sfc = m.getSFC(); r.dfc = m.getDFC(); r.fc = m.getFC();
    const auto& mmu = m.mmu.mmu030;
    r.crp = mmu.crp; r.srp = mmu.srp; r.tc = mmu.tc; r.tt0 = mmu.tt0; r.tt1 = mmu.tt1;
    r.mmusr = mmu.mmusr; r.mmuEnabled = mmu.isEnabled();
    r.fpu = m.getCPModel() != moira::CPModel::NONE;
    r.fpu68881 = m.getCPModel() == moira::CPModel::M68881;
    if (r.fpu) {
        r.fpcr = m.fpu.getFPCR(); r.fpsr = m.fpu.getFPSR(); r.fpiar = m.fpu.getFPIAR();
        for (int i = 0; i < 8; ++i) {
            r.fpSignExp[i] = m.fpu.fpr[i].signExp();
            r.fpMantissa[i] = m.fpu.fpr[i].mantissa();
            r.fpValue[i] = m.fpu.fpr[i].toLongDouble();
        }
    }
    return r;
}

int Cpu68k::atcLines(AtcLine* out, int max) const {
    const auto& m = *state_->moira;
    if (m.getModel() != moira::CPUModel::M68030) return 0;
    int n = 0;
    for (const auto& e : m.mmu.mmu030.atc) {
        if (!e.valid) continue;
        if (n < max && out) out[n] = AtcLine{e.logical, e.physical, e.fc, e.busError, e.wp, e.modified, e.ci};
        ++n;
    }
    return n;
}

bool Cpu68k::translate(uint32_t logical, uint8_t fc, bool write, uint32_t& physical) const {
    const auto& m = *state_->moira;
    if (m.getModel() < moira::CPUModel::M68030) { physical = logical; return true; }
    activate();   // le parcours des tables lit les descripteurs par read16Dasm (g_cur)
    const auto p = m.mmu.peek(logical, fc, write);   // PMMU 030 ou MMU 040
    if (!p) return false;
    physical = *p;
    return true;
}
