// =============================================================================
//  Machine.cpp — Câblage des composants + boucle d'horloge d'une trame.
//
//  Depuis la Phase 1 de cycle-accuracy (cf. docs/CYCLE_ACCURACY.md), la trame est
//  pilotée par un ordonnanceur d'événements datés (`Scheduler`) au lieu d'une
//  boucle « 313 lignes × 512 cycles » avec des `if` en ligne. À ce stade le
//  timing produit reste STRICTEMENT IDENTIQUE (quantum CPU = la ligne) : c'est un
//  refactor de structure, validé par diff de trace. Les phases suivantes
//  resserreront le quantum et ajouteront des sources (Timers A/B/D, FDC, DMA…).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include <atomic>
#include <algorithm>
#include "core/Machine.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "util/Log.hpp"
#include "util/Png.hpp"
#include "util/Crc32.hpp"
#include "util/HostFile.hpp"
#include "core/StateArchive.hpp"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <array>
#include <functional>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <new>

// Modèle de dispatch BLOC = DÉFAUT (le sync-driven mid-instruction est RÉFUTÉ : il
// deadlockait Enchanted Land sans corriger le jitter). CPU borné à l'événement suivant
// + dispatch à la frontière via runTo, en GARDANT PT=true + RAM_SLOT (la convergence
// cycle d'instruction est indépendante du dispatch). VALIDÉ : EL remarche (jeu rendu),
// étalons 19/0, différentiel 14/14. Le sync-driven reste accessible en OPT-IN pour A/B.

// [C] En-tête TOS, mot os_conf à l'offset $1C : bit 0 = 1 en PAL, 0 en NTSC (relu sur les
//     ROM TOS 1.00-2.06 US, $0000, contre UK $0007 et FR $0005 ; EmuTOS us/fr idem). C'est
//     la fréquence que la ROM programme au boot (CLAUDE.md : « us → 60 Hz »).
// [A] HWTST (cf. core/Pacing.hpp) : Mega STE NTSC à 8,0540 MHz → quartz 32,215905 MHz.
// [B] Schémas Atari 520ST C070231 rév. M et 1040ST C070787 rév. C, feuille 3 : quartz Y2 de
//     32,0424 MHz en NTSC, 32,084988 MHz en PAL. Mega ST4 C100166 rév. 9, feuilles 3 et 4 :
//     un seul oscillateur OSC1, « 32.04245 MHz » (une vue porte « 32.04254 »), sans variante PAL.
// [B] STe Field Service Manual rév. A, p. 12 : 32,215905 MHz (NTSC), 32,084988 MHz (PAL).
//     « auto » donne donc 32,0424 MHz à tout Mega ST, Mega 2 compris : [B] Mega 2 / Mega 4 Field Service
//     Manual C399010-001 rév. A (janv. 1988, sha256 5be8f5f8…), p. 1.1 : « the only difference between the
//     Mega 2 and Mega 4 is the size of its RAM » ; liste de pièces, p. PDF 66 : OSC1, « CRYSTAL 32.0424 MHZ ».
// [A] HWTST : des Mega ST4 et STF tournent à 8,0097-8,0101 MHz — y compris des STF PAL, que
//     « auto » ne peut pas deviner : pour eux, choisir « 32042 » explicitement.
// [B] Atari, schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…),
//     feuille 2 : un seul oscillateur U203, « 32215905Hz », dont la sortie CLK32 entre dans
//     TTVIDEO (U204, br. 32). TTVIDEO sort CLK16 (br. 29), CLK4 (br. 30) et CLK2 (br. 31) ;
//     CLK8 sort du MCU U206 (br. 87) ; U210 (74AC244) recopie CLK16 en CLK16A-G et tamponne
//     CLK2. Le schéma n'a pas de variante régionale, et la liste
//     de pièces du *TT030 Computer Field Service Manual* C302483-001 rév. B nomme toutes les
//     cartes « ASSY PCB TT030 32MHZ », des États-Unis à l'Allemagne. Le TT ignore donc le bit
//     PAL du TOS et l'option de quartz, qui décrit une variante des ST.
//     Contrôle croisé [B] : 32 215 905 / 4 / 256 = 31,46 kHz, fréquence ligne de la fiche
//     Atari PTC1426 ; 32 215 905 / 4 / (112 × 1004) = 71,624 Hz, trame ECL du manuel
//     d'entretien du TTM195 § 3.
// [B] Atari Falcon030 Service Guide C303062-001, schéma C303007-001 rév. L, f. 2 (p. PDF 156),
//     lu sur l'image : oscillateur U65 « STUFFED IN NON-PAL SYSTEMS ONLY », « 32.084988MHZ
//     (VALUE=32.215905MHz) », « IN PARENTHESIS, VALUE FOR NTSC » ; en PAL, le quartz Y3 de
//     32,084988 MHz. Un Falcon NTSC prend donc le quartz du STE NTSC, pas celui du STF.
bool Machine::resolveQuartz(const std::string& spec, MachineType machine,
                            const std::string& romPath, neost::pacing::Quartz& out) {
    using neost::pacing::Quartz;
    if (machine == MachineType::Tt) {
        Quartz parsed;
        if (spec != "auto" && !neost::pacing::parseQuartz(spec.c_str(), parsed)) return false;
        out = Quartz::Q32216;
        return true;
    }
    if (spec != "auto") return neost::pacing::parseQuartz(spec.c_str(), out);
    bool ntsc = false;
    if (std::ifstream f{neost::u8::path(romPath), std::ios::binary}) {
        uint8_t b[2] = {0, 1};
        f.seekg(0x1C);
        f.read(reinterpret_cast<char*>(b), 2);
        ntsc = f.gcount() == 2 && (b[1] & 1) == 0;
    }
    out = quartzForRegion(machine, ntsc);
    return true;
}

neost::pacing::Quartz Machine::quartzForRegion(MachineType machine, bool ntsc) {
    using neost::pacing::Quartz;
    if (machine == MachineType::Tt) return Quartz::Q32216;
    if (machine == MachineType::MegaSt) return Quartz::Q32042;   // un seul oscillateur, sans variante PAL
    return !ntsc ? Quartz::Pal
        : (machineIsSte(machine) || machine == MachineType::Falcon) ? Quartz::Q32216
        : Quartz::Q32042;
}

MachineType Machine::adjustMachineForTosVersion(MachineType requested, uint16_t tosVer) {
    // Le profil 68030 est explicite. Le Bus vérifie la famille de ROM demandée.
    if (machineHas68030(requested)) return requested;
    // TOS <= 1.04 (TOS 1.0x ; EmuTOS 192 Ko se présente en « Atari ST » 1.4) ne gère ni
    // le STE ni le Mega STE → Hatari bascule en mode ST. machineIsSte() = STE || Mega STE
    // (le Mega ST tourne nativement sous TOS 1.0x, donc PAS de bascule).
    if (tosVer <= 0x0104 && machineIsSte(requested)) {
        neost::log::err(
            "[NeoST] TOS %X.%02X only runs in ST mode (68000) — switching %s -> ST.\n"
            "        For STE/Mega STE, use EmuTOS 256 KB (etos256*) or TOS 1.62/2.06.\n",
            tosVer >> 8, tosVer & 0xFF, machineName(requested));
        return MachineType::St;
    }
    // Symétrique (port de [D] tos.c:844-855 @ f0736b24) : TOS 1.06 et 1.62 sont des ROM **STE
    // exclusivement**. Sur un ST/Mega ST, la routine de nettoyage RAM du TOS
    // ($E001AA-$E001B2) monte jusqu'à $00400000, prend une bus error, double-faute et
    // HALTE le CPU : NeoST restait sur un écran uniforme, définitivement, SANS le
    // moindre message — un utilisateur qui choisit « ST » avec un TOS 1.62 n'avait
    // aucun moyen de comprendre. Hatari bascule en STE et boote ; on fait pareil.
    if ((tosVer == 0x0106 || tosVer == 0x0162) && requested != MachineType::Ste) {
        neost::log::err(
            "[NeoST] TOS %X.%02X is an STE-only ROM — switching %s -> STE.\n"
            "        (on ST its RAM clear overruns and halts the CPU: frozen screen)\n",
            tosVer >> 8, tosVer & 0xFF, machineName(requested));
        return MachineType::Ste;
    }
    // [C] TOS 2.05 FR, $E00096 : CLR.W $FFFF8900 avant l'installation des
    // vecteurs d'exception ; ce son DMA n'existe pas sur ST/Mega ST. Le boot
    // part en RAM vide après la faute. [D] Hatari tos.c:462-478 @ f0736b24
    // contourne cela par les patchs TP_ANTI_STE. Ici on conserve la ROM et
    // choisit le STE, sans changer les profils STE/Mega STE déjà compatibles.
    if (tosVer == 0x0205 && !machineIsSte(requested)) {
        neost::log::err(
            "[NeoST] Unmodified TOS 2.05 requires STE hardware — switching %s -> STE.\n",
            machineName(requested));
        return MachineType::Ste;
    }
    // Le Mega STE exige un TOS ≥ 2.0x : lui seul programme le cache 16 Ko, le SCU et
    // les 16 MHz. Un TOS 1.0x/1.6x (STE) ne connaît pas ce matériel et reste bloqué au
    // boot (combo inexistant sur vrai matériel — chaque machine a son ROM). On bascule
    // donc en STE, où ce TOS tourne normalement (cf. bug cube3d : Mega STE + TOS 1.62
    // = écran vide, alors que STE + 1.62 fonctionne).
    if (tosVer < 0x0200 && requested == MachineType::MegaSte) {
        neost::log::err(
            "[NeoST] TOS %X.%02X does not support the Mega STE (cache/SCU/16 MHz) — switching Mega STE -> STE.\n"
            "        For a real Mega STE, use TOS 2.06 (tos206*) or EmuTOS 256 KB (etos256*).\n",
            tosVer >> 8, tosVer & 0xFF);
        return MachineType::Ste;
    }
    return requested;
}

MachineType Machine::adjustMachineForTos(MachineType requested, const std::string& romPath) {
    std::ifstream f(neost::u8::path(romPath), std::ios::binary);
    if (!f) return requested;                 // introuvable → loadTos signalera l'erreur
    uint8_t b[2] = {0, 0};
    f.seekg(2);                               // version TOS : mot big-endian à l'offset 2
    f.read(reinterpret_cast<char*>(b), 2);
    if (f.gcount() != 2) return requested;    // fichier tronqué/illisible → loadTos signalera
    return adjustMachineForTosVersion(requested, uint16_t((b[0] << 8) | b[1]));
}

namespace { // Décalage de la position d'IRQ HBL dans la ligne, relatif à cpl.
// Hatari Hbl_Int_Pos = cpl−4 en WS1, cpl en WS2/3/4 ET sur STE ([D] video.c:977-979 @ f0736b24,
// 1055-1057) — tranché WS3 (2026-07-08, cf. glue:: dans Shifter.cpp) → défaut 0
// (HBL à 508/512 selon la fréquence, à la FRONTIÈRE de ligne comme l'oracle).
// Le STE n'a PAS de wakestate : toujours 0, même en A/B NEOST_WS=1.
// NEOST_HBL_OFF garde la main pour l'A/B (ex. −4 = ancien hybride WS1).
// Historique : l'ancien défaut −4 citait la table WS1 ; l'A/B à 0 avait été
// écarté à l'époque car il compensait une broche IPL levée en retard au dispatch
// de bloc — corrigé depuis par le pré-armement (Cpu68k::armHblPinAt).
int kHblOff(int ws) {
    static const bool envSet = neost::env::get("NEOST_HBL_OFF") != nullptr;
    static const int  envVal = envSet ? std::atoi(neost::env::get("NEOST_HBL_OFF")) : 0;
    if (envSet) return envVal;                             // A/B explicite : prime partout
    return ws == 1 ? -4 : 0;
} }

// Comparaison des deux cartes STE, sans changer le blitter des autres machines.
void Machine::configureBlitterPin(MachineType machine) {
    const char* integrated = neost::env::get("NEOST_C302183");
    mfp.setHasBlitter(machineHasBlitter(machine),
                      machineIsSte(machine) && integrated && std::atoi(integrated) == 1);
}

Machine::Machine(std::size_t ramBytes, CpuCore cpuCore, MachineType machine)
    : bus(ramBytes, machine), cpu(bus, cpuCore) {
    machineType_ = machine;
    bus.machine  = machine;         // profil matériel (gating MMIO / bus errors)
    configureBlitterPin(machine);
    mfp.setFalconWiring(machine == MachineType::Falcon);   // GPIP3/5/7 du Falcon (cf. Mfp.hpp)
    glue.memConfig_ = memConfigForBytes(bus.ram.size());   // $FF8001 cohérent (EmuTOS recalcule)
    // Branchement des puces sur le bus (le bus ne possède pas les composants).
    bus.shifter = &shifter;
    bus.psg     = &psg;
    bus.glue    = &glue;
    bus.mfp     = &mfp;
    bus.mfpTt   = machine == MachineType::Tt ? &mfpTt : nullptr;
    bus.ikbd    = &ikbd;
    bus.fdc     = &fdc;
    bus.dmasnd  = &dmasnd;
    bus.blitter = &blitter;
    bus.rtc     = &rtc;     // horloge RP5C15 (Mega ST / Mega STE)
    bus.midi    = &midi;    // ACIA MIDI ($FFFC04) — bouclage OUT→IN
    bus.cpu     = &cpu;     // pour rafraîchir l'IPL après chaque accès MMIO
    // [B] Falcon030 Service Guide C303062-001 § 2.3.4 : PCLK 8 MHz, RTxCA/B 3,672 MHz,
    // TRxCB 2,4576 MHz, TRxCA par le connecteur LAN — les horloges du Mega STE dans Scc,
    // sauf PCLK, 8,000 MHz exacts sur le Falcon (Scc::setPclkHz, posé plus bas).
    bus.scc     = machineHasScc(machine) ? &scc : nullptr;
    bus.dsp     = machineHasDsp(machine) ? &dsp : nullptr;
    bus.crossbar = machineHasCrossbar(machine) ? &xbar : nullptr;
    xbar.setTrace(&bus.falconTrace);
    if (const char* value = neost::env::get("NEOST_FALCON_TRACE")) {
        unsigned frames = 0, detail = 0;
        if (std::sscanf(value, "%u:%u", &frames, &detail) >= 1 && frames <= 100000)
            bus.falconTrace.configure(frames, detail);
    }
    bus.dspSync = [this] { syncDsp(); };
    bus.dspHostChanged = [this] { armDspSlice(); };
    dsp.setHreqListener(&Machine::onDspHreq, this);
    // A/B du saut des boucles d'attente du DSP (NEOST_DSP_SPIN_SKIP=0 : pas à pas).
    if (const char* e = neost::env::get("NEOST_DSP_SPIN_SKIP")) dsp.setSpinSkip(std::atoi(e) != 0);
    // Joypads STE ($FF9200/02) : seul le Mega STE expose les DIP switches motherboard
    // dans l'octet haut de $FF9200 (cf. StePads / IoMemTabMegaSTE_DIPSwitches_Read).
    bus.stePads.setMegaSte(machine == MachineType::MegaSte);
    // Horloge faisceau pour le compteur d'adresse vidéo $FF8205/07/09 : cycles
    // écoulés depuis le début de la trame courante (cf. Shifter::videoCounter).
    // Horloge LIVE (delta intra-quantum inclus) — INDISPENSABLE : `sched.now()` est
    // figé pendant un bloc CPU et ne bouge qu'aux frontières d'événement, donc un code
    // qui POLLE $FF8209 en boucle serrée (sync raster des démos spec512 : `tst.b (a5);
    // beq`) verrait un compteur GELÉ qui ne saute qu'aux events → la valeur lue ne
    // correspond pas au cycle réel et le stabilisateur (saut calculé dans un nop-slide)
    // se cale de travers → clignotement ±16 cyc. Avec liveNow le compteur suit le cycle
    // exact de l'accès (comme Hatari Video_GetCyclesSinceVbl_OnReadAccess).
    shifter.setBeamClock([this] { return sched.liveNow() - frameStart_; });
    // Horloge LIVE dans la trame (delta intra-quantum CPU inclus) : date au cycle
    // près chaque écriture palette pour le re-rendu spec512 (cf. Shifter::finishFrame).
    shifter.setLiveFrameClock([this] { return sched.liveNow() - frameStart_; });
    // VIDEL du Falcon : compteur vidéo, VFC et HHC suivent le même faisceau (lot A).
    bus.videl().setBeamClock([this] { return sched.liveNow() - frameStart_; });
    // DEBUG (NEOST_WATCH=hex) : trace datée [WATCH] des écritures RAM dans
    // [base, base+0x300) — pendant NeoST du tracking Hatari
    // « b ($addr).w ! ($addr).w :trace » (chantier Closure, remplisseur de listes).
    if (const char* w = neost::env::get("NEOST_WATCH")) {
        bus.watchBase_ = static_cast<uint32_t>(std::strtoul(w, nullptr, 16));
        bus.watchHook = [this](uint32_t addr, uint8_t v) {
            const int64_t fc = sched.liveNow() - frameStart_;
            neost::log::err("[WATCH] fc=%lld line=%lld cyc=%lld addr=%06x val=%02x pc=%06x\n",
                static_cast<long long>(fc), static_cast<long long>(fc / cpl_),
                static_cast<long long>(fc % cpl_), addr, v, cpu.pc());
        };
    }
    // Horloge RTC : cycle CPU ABSOLU exact, même au milieu d'une lecture MMIO.
    // L'horloge maîtresse est désormais le cœur (busClockNow), conduit par sync().
    rtc.setFalconCalendar(machine == MachineType::Falcon);
    rtc.setClock([this] {
        // Le TT reçoit les tics du MC146818A. Le calendrier partagé ne
        // rattrape les cycles lui-même que pour les autres profils.
        return machineType_ == MachineType::Tt ? int64_t{0} : sched.now() + cpu.cyclesRunInQuantum();
    });
    // L'horloge de l'UltraSatan (pile propre) suit la même horloge émulée.
    usatan.setClock([this] { return sched.now() + cpu.cyclesRunInQuantum(); });
    isp1160.setClock([this] { return sched.liveNow(); });
    // Horloge « live » de l'ordonnanceur = cycle bus absolu live du cœur. Les puces
    // qui datent un événement en plein milieu d'une instruction (MFP timers, compteur
    // vidéo…) s'en servent pour le caler sur l'instant RÉEL de l'accès. C'est l'horloge
    // que sync() avance et sur laquelle il dispatche (cf. NeostMoira::sync).
    sched.setLiveClock([this] { return sched.now() + cpu.cyclesRunInQuantum(); });
    // L'ordonnanceur est piloté DEPUIS le hook cycle du cœur (sync) : à chaque pas,
    // sync() avance l'horloge puis dispatche les échus → IPL posé au cycle exact.
    cpu.setScheduler(&sched);
    // Préemption du bloc CPU : runFrame/stepInstruction arment beginRun avant chaque
    // cpu.run — un événement planifié avant la cible coupe le bloc. Toujours active
    // depuis A34 (le second modèle d'exécution, où beginRun n'était jamais appelé, a
    // été supprimé).
    sched.setEndSlice([this] { cpu.endTimeslice(); });
    // V2 res-switch (opt-in NEOST_V2) : la Glue signale une impulsion hi-res PRÉCOCE
    // (cyc ≤ 56) sur la ligne courante → on raccourcit la ligne (HBL reprogrammé à la
    // position hi-res 220 au lieu de cpl-4) et on décale les lignes SUIVANTES de
    // (cpl-224) via lineCarry_. Port de Hatari HBL_Pos/nCyclesPerLine ([D] video.c:2249 @ f0736b24,
    // Video_AddInterruptHBL 2849) : laisse dériver la phase du gestionnaire fullscreen.
    v2_ = neost::env::get("NEOST_V2") != nullptr;
    // Longueurs de ligne PAR-LIGNE (port HBL_Pos/nCyclesPerLine de
    // Video_Update_Glue_State) — **ON par défaut depuis le tranchage WS3
    // (2026-07-08)** : validé étalons TOUS OK + Cuddly 190/250 vs oracle + A/B
    // interne EL/spec512 à 0 px (LX indisponible ici, à re-vérifier au premier
    // disque). NEOST_LINELEN=0 désactive (A/B). À chaque écriture freq/res dont
    // la branche « Freq_match » fixe la géométrie de la ligne HBL COURANTE :
    // l'IRQ HBL de la ligne est REPROGRAMMÉE à lineStart+hblPos (≙
    // Video_AddInterruptHBL) et la longueur (224/508/512) est retenue ; onHbl
    // cumulera le raccourcissement dans lineCarry_ (les événements des lignes
    // suivantes — HBL/Timer B/RENDER — suivent déjà −lineCarry_).
    // ⚠ A16 : lire le verrou par Shifter::lineLenEnv() et RIEN d'autre — cette
    // ligne lisait getenv elle-même, avec un défaut qui a divergé de celui des
    // sites Shifter pendant sept semaines (hybride non voulu, cf. Shifter.cpp).
    lineLenOn_ = Shifter::lineLenEnv();
    shifter.setLineGeom([this](int line, int hblPos, int cyclesLine) {
        if (!lineLenOn_ || line != hblLine_ || line >= lpf_) return;
        const int64_t lineStart = frameStart_ + static_cast<int64_t>(line) * cpl_ - lineCarry_;
        // Ne reprogramme que si l'IRQ HBL de la ligne n'a pas encore été servie
        // (l'événement est encore armé à une position ≥ maintenant).
        sched.schedule(Scheduler::HBL, lineStart + hblPos);
        cpu.armHblPinAt(lineStart + hblPos);
        curLineLen_ = cyclesLine;
        syncFrameEnd_();                      // la fin de trame suit la ligne en cours
        static const bool lineLenTrace = neost::env::get("NEOST_LINELEN_TRACE") != nullptr;
        if (lineLenTrace) neost::log::err(
            "[LLEN] line=%d hblPos=%d len=%d carry=%lld\n", line, hblPos, cyclesLine,
            (long long)lineCarry_);
    });
    shifter.setHblShorten([this] {
        if (!v2_ || hblLine_ == v2ShortLine_ || hblLine_ >= lpf_) return;   // déjà raccourcie / hors trame
        // Cycle DANS la ligne courante (grille décalée par lineCarry_). Seule une
        // impulsion hi-res PRÉCOCE (≤ HDE_On_Low_50=56) raccourcit la ligne — comme
        // les branches Hatari [D] video.c:2305 @ f0736b24 (pas la branche right-off tardive).
        const int64_t lineStart = static_cast<int64_t>(hblLine_) * cpl_ - lineCarry_;
        const int64_t lineCyc   = (sched.liveNow() - frameStart_) - lineStart;
        if (lineCyc < 0 || lineCyc > 56) return;
        v2ShortLine_ = hblLine_;
        const int kHblPosHi = 224 + kHblOff(shifter.wakestate());                    // Hbl_Int_Pos_Hi = cpl_71 + offset HBL (224 WS3, 220 WS1)
        constexpr int kLineLenHi = 224;                   // CYCLES_PER_LINE_71HZ
        sched.schedule(Scheduler::HBL, frameStart_ + lineStart + kHblPosHi);
        lineCarry_ += cpl_ - kLineLenHi;                  // lignes suivantes décalées plus tôt
        if (neost::env::get("NEOST_V2_TRACE")) { static long n=0; if (++n % 500 == 0)
            neost::log::err("[v2] shorten #%ld line=%d cyc=%lld carry=%lld\n",
                            n, hblLine_, (long long)lineCyc, (long long)lineCarry_); }
    });
    // Connecteur de bouclage RS232 : les sorties RTS (port A bit3) et DTR (bit4) du
    // PSG recopient les entrées de contrôle du MFP — RTS→CTS (GPIP2), DTR→DCD (GPIP1)
    // ET DTR→RI (GPIP6) — comme le câble de test du diagnostic « S RS232 ». Le port A
    // est actif BAS (bit=0 → ligne assertée). On rafraîchit l'IPL (un canal a pu lever).
    psg.setPortASink([this](uint8_t a) {
        // SÉLECTION LECTEUR/FACE — port de [D] psg.c:419-420 @ f0736b24, qui appelle FDC_SetDriveSide à
        // CHAQUE écriture du port A. C'est une POUSSÉE, et elle est indispensable : le FDC
        // de NeoST se contentait de RELIRE le PSG depuis ses propres accès registre
        // (Fdc::refreshDriveSide n'était appelé que par executeCommand et les accès MMIO),
        // si bien qu'un programme qui écrit sa commande FDC AVANT de sélectionner le lecteur
        // restait bloqué avec driveSel_ = -1 pour toujours : la commande partait sans
        // lecteur, indexTime_ restait à 0, et INTRQ/GPIP5 n'était jamais levé. Symptôme :
        // Stardust sur STE gelait en noir après son menu (le CPU tournait dans
        // « tst.b D5 / bne $261e » en attente d'une IRQ FDC qui ne venait plus), là où
        // Hatari atteint « INSERT DISK 2 IN ANY DRIVE ». Cf. TODO.md § 5 (Stardust STE).
        // refreshDriveSide() est idempotent (il ne ré-ancre l'index QUE si le lecteur change,
        // Fdc.cpp) — l'appeler à chaque écriture du port A est donc sûr, et c'est
        // exactement ce que fait Hatari.
        fdc.refreshDriveSide();
        // [B] Schéma Falcon030 rév. A feuille 2 : IOA7 → IDERST → inverseur U25 → RESET-
        // du connecteur IDE (feuille 4, broche 1). IOA7 = 1 tient les unités en reset.
        // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 3 (p. PDF 157) : IOA7 (br. 9) → IDERST ;
        //     f. 5 (p. 159) : IDERST → U25 (5 → 6) → RESET (br. 1) de P6. Idem.
        if (machineType_ == MachineType::Falcon) ide.setResetLine((psg.portALines() & 0x80) != 0);
        if (machineType_ == MachineType::Falcon) {
            applyDspReset();
            // [B] Schéma rév. A feuille 2 : IOA6 → XSPKON ; feuille 10 : XSPKON = 1 coupe le
            // haut-parleur interne (cf. Crossbar::setSpeakerGate).
            // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 3 (p. PDF 157) : IOA6 (br. 10) → XSPKON ;
            //     f. 11 (p. 165) : XSPKON → R89 4,7 k → base de Q6 (2N3904), dont le collecteur
            //     tire à la masse l'entrée du haut-parleur après R86. Idem.
            xbar.setSpeakerGate((a & 0x40) != 0);
        }
        if (ports.hasSerial()) { ports.onPortA(a, sched.now(), mfp); cpu.updateIpl(); }
        if (!mfp.loopback()) return;        // connecteur non branché → lignes inertes
        // ⚠ Le port A du PSG est ACTIF BAS : bit=0 → ligne ASSERTÉE. Convention établie
        // sur CE registre chez Hatari — [D] psg.c:223 @ f0736b24 le met à $FF au reset (« no drive
        // selected »), et la sélection lecteur s'y teste par « (PORTA & (1<<1)) == 0 »
        // ([D] psg.c:400 @ f0736b24). Le code testait « != 0 » : au repos ($FF) le bouclage assertait
        // donc CTS/DCD/RI, et toute bascule les faisait bouger À L'ENVERS. Les deux
        // cartouches Field Service (test S) concluaient « No loopback connector ».
        const bool rts = (a & 0x08) == 0;   // bit3 = 0 → RTS assertée
        const bool dtr = (a & 0x10) == 0;   // bit4 = 0 → DTR assertée
        mfp.setRs232Cts(rts);
        mfp.setRs232Dcd(dtr);
        mfp.setRs232Ri(dtr);
        cpu.updateIpl();
    });
    mfp.setScheduler(&sched);   // le MFP date lui-même ses timers (A/C/D, mode délai)
    mfp.setClock(neost::pacing::cpuHzInt(), 0);   // quartz en service, grille historique
    mfpTt.setScheduler(&sched, /*secondTtMfp=*/true);
    mfpTt.setClock(neost::pacing::cpuHzInt(), 0);
    bus.ttRtc().connect(rtc, sched, mfpTt);
    if (machine == MachineType::Tt) bus.ttRtc().powerOn();
    // Port IDE du Falcon : INTRQ → I5 du MFP (ET câblé avec le FDC), largeur de l'accès
    // CPU pour recomposer les cycles 16 bits, échéances sur Scheduler::IDE.
    ide.connect(&sched, [this](bool line) { mfp.setIdeLine(line); cpu.updateIpl(); },
                [this] { return bus.ioAccessWidth(); });
    bus.falconIde = machineHasFalconIde(machine) ? &ide : nullptr;
    // SCSI du Falcon : le 5380 (cœur de bus.ttScsi, sans son DMAC) derrière le DMA ST en mode
    // HDC ; IRQ → GPIP5 (Mfp::setScsiLine), fin de DMA sur Scheduler::SCSI_F (cf. Fdc.cpp).
    fdc.attachFalconScsi(machineHasDmaScsi(machine) ? &bus.ttScsi : nullptr);

    // A42 — L'ÉLECTION DE L'IRQ MFP EST SUSPENDUE PENDANT UN LOT DE DISPATCH, puis
    // tranchée UNE FOIS à la fin, avant que l'IPL ne soit relu. C'est l'ordre d'Hatari :
    // CycInt_Process sert tous les événements échus, PUIS la boucle CPU fait
    // `if (MFP_UpdateNeeded) MFP_UpdateIRQ_All(0)`, PUIS l'IPL est évalué
    // ([D] newcpu.c:3005 @ f0736b24, 5509). Sans ça, chaque callback élisait pour son compte — les 18
    // `cpu.updateIpl()` de ce fichier — et l'élection ne voyait jamais plus d'un
    // candidat : deux timers échus dans le MÊME lot étaient élus séparément, et le front
    // IRQ prenait la date du premier élu, pas de la plus ancienne requête. Verrou d'A/B :
    // NEOST_IPL_BATCH=0.
    // ⚠ Le CPU est ARRÊTÉ pendant le lot : les updateIpl() intermédiaires des callbacks
    // deviennent donc sans effet observable (Moira ne relit sa broche qu'à une frontière
    // d'instruction), et on les laisse en place — les retirer serait une seconde refonte.
    {
        static const bool iplBatch = []{ const char* e = neost::env::get("NEOST_IPL_BATCH");
                                         return e ? std::atoi(e) != 0 : true; }();
        if (iplBatch)
            sched.setDispatchHooks(
                [this] {
                    mfp.setInDispatch(true);
                    if (bus.mfpTt) mfpTt.setInDispatch(true);
                },
                [this] {
                    mfp.setInDispatch(false);
                    mfp.flushIrqUpdate();
                    if (bus.mfpTt) {
                        mfpTt.setInDispatch(false);
                        mfpTt.flushIrqUpdate();
                    }
                    cpu.updateIpl();
                });
    }
    ikbd.setScheduler(&sched);  // l'IKBD diffère sa réponse de reset ($F1)
    ikbd.startAutoSend();       // scrutation firmware, indépendante de la fréquence vidéo
    midi.setScheduler(&sched);  // l'ACIA MIDI date son TDRE sous TIE (cf. MIDI_TX)
    // Fixture de bouclage parallèle→joystick (test « Printer/Joystick », sous
    // --loopback) : le diagnostic écrit un motif sur le port parallèle (PSG port B,
    // R15) et attend de le relire sur les lignes joystick. Câblage (décodé du test) :
    //   • bits 0-2 de B → n : direction 1<<n (nibble bas → joy0, nibble haut → joy1)
    //   • bit7 de B → bouton (feu) joystick 0 ; bit6 de B → bouton joystick 1
    // Ligne BUSY Centronics (GPIP0) : sous fixture, le port parallèle (port B) bit7
    // pilote BUSY, inversé (bit7=1 → BUSY assertée → GPIP0=0). Le test « P1 Busy ».
    psg.setPortBSink([this](uint8_t b) {
        if (mfp.loopback()) { mfp.setBusyLine((b & 0x80) != 0); cpu.updateIpl(); }
    });
    psg.setPortReadHook([this](uint8_t reg, uint8_t& v) { parallelPortRead(reg, v); });
    // Imprimante Centronics : sur chaque FRONT de strobe (R14 bit5), l'octet du port B
    // est capturé dans le fichier imprimante (si activé via setPrinterFile) et la ligne
    // BUSY (GPIP0) est assertée bas — port fidèle de [D] psg.c:388-390 @ f0736b24 (Printer_TransferByteTo
    // + MFP_GPIP_Set_Line_Input LINE0 LOW). Sans fichier imprimante : no-op (le défaut, donc
    // comportement inchangé tant que l'imprimante n'est pas explicitement activée).
    psg.setPrinterSink([this](uint8_t b) {
        if (!printerFile_ && !pagePrinter_) return;
        if (printerFile_) {
            std::fputc(b, printerFile_);
            std::fflush(printerFile_);
        }
        if (pagePrinter_) pagePrinter_->put(b);
        mfp.setBusyLine(true);
        cpu.updateIpl();
    });
    ikbd.setJoystickProbe([this](uint8_t& joy0, uint8_t& joy1) {
        // Clé sur un port joystick (Leader Board, Cricket Captain…) : recouvre les
        // directions, par-dessus l'état hôte.
        ports.onJoystick(joy0, joy1);
        // Hors fixture de bouclage : conserver l'état hôte déjà amorcé par l'IKBD
        // (manette USB / émulation clavier posée par le frontend via setJoystick).
        if (!mfp.loopback()) return;
        const uint8_t b = psg.regs_[15];
        const uint8_t dir = uint8_t(1u << (b & 7));          // direction encodée sur 8 bits
        joy0 = uint8_t((dir & 0x0F) | ((b & 0x80) ? 0x80 : 0));   // nibble bas + feu (bit7)
        joy1 = uint8_t(((dir >> 4) & 0x0F) | ((b & 0x40) ? 0x80 : 0)); // nibble haut + feu (bit6)
    });
    fdc.setScheduler(&sched);   // le FDC diffère la fin de commande (BUSY → INTRQ)
    // [F] Angle du disque à la mise sous tension, arbitraire sur un vrai lecteur. Avec la graine
    // commune, le Timer C tombait dans les ~20 cycles où TOS 4.04 range A7 dans la basepage qui
    // lui sert de pile ([C] $E1C36A, écrasé par $E03C96) : double faute au démarrage, 4 Mio et
    // RGB, disquette et dossier GEMDOS. Six autres graines sur six démarrent ; la course existe
    // aussi sur la machine, une fois sur des milliers. La graine seule du Falcon change.
    if (machine == MachineType::Falcon) fdc.setIndexSeed(1234);
    // Le profil peut devenir Mega STE via reconfigure() sans recréer les puces.
    // Le bus expose le SCC seulement sur ce modèle ; reset() annule ses timers.
    scc.setScheduler(&sched);
    scc.setDmaRequestSink([this] { bus.runTtSccDma(); });
    if (machine == MachineType::Tt)
        scc.setTtClock([this] { return mfpTt.timerCOutputDivider(); });
    // [B] SG C303062-001 schéma rév. L f. 10, 7, 14 : PCLK du Falcon = CLK8 du SDMA (U37 / 4).
    scc.setPclkHz(machine == MachineType::Falcon ? 8000000 : 0);
    scc.setDcdBPullUp(machine != MachineType::Falcon);   // f. 10 : DCD B sans rappel (cf. Scc::getDCD)
    blitter.setScheduler(&sched);  // tranches non-hog du blitter (cf. Scheduler::BLITTER)
    dmasnd.setScheduler(&sched);   // le son DMA date sa consommation DAC (FIFO → Timer A)
    dmasnd.setMfp(&mfp);
    wireDmaFetchWindow();
    applyAudioPath();

    installSchedulerCallbacks();
    wireCrossbar();
    wireCdRoms();
    powerOnDsp();                  // Falcon : DSP sous tension, tenu en reset par le PSG
    // Coroutine de runFrame (cf. parkedInInstruction) : sa pile (16 Mio réservés, engagés
    // à l'usage) est prise ici. NEOST_NO_FIBER=1 rend le comportement d'un seul tenant.
    const char* noFiber = neost::env::get("NEOST_NO_FIBER");
    setFrameFiber(frameFiberDefault() && !(noFiber && *noFiber && *noFiber != '0'));
}

// -----------------------------------------------------------------------------
//  Ordonnanceur : câblage des handlers et programmation d'une trame.
// -----------------------------------------------------------------------------
// ---------------------------------------------------------------------------
//  DSP56001 du Falcon : horloge, reset par le PSG, port hôte, HREQ (lot B2).
// ---------------------------------------------------------------------------
uint64_t Machine::dspCycleAt(int64_t t) const {
    // Unités du Scheduler (MCLK / 4, quartz de la région) → cycles de l'oscillateur
    // 32 MHz du DSP (kDspOscHz), sans débordement ni dérive : quotient et reste.
    const int64_t hz = neost::pacing::busHzExact();
    const int64_t u = t > dspEpoch_ ? t - dspEpoch_ : 0;
    // Même valeur que u / hz × kDspOscHz + (u % hz) × kDspOscHz / hz, sans division dans le
    // cas courant. Quotient et reste : par incrément depuis la date précédente, si elle
    // précède de moins d'une seconde. Dernier terme : x = r × kDspOscHz < 2^49, et
    // inv = ⌊2^64 / hz⌋ donne ⌊x × inv / 2^64⌋ ∈ {⌊x / hz⌋ − 1, ⌊x / hz⌋} ; une
    // correction suffit.
    if (hz != dspAtHz_) {
        dspAtHz_ = hz;
        dspAtInv_ = ~uint64_t(0) / uint64_t(hz);   // = ⌊2^64 / hz⌋, hz n'étant pas une puissance de 2
        dspAtU_ = 0; dspAtQ_ = 0; dspAtR_ = 0;
    }
    int64_t q, r;
    if (u >= dspAtU_ && u - dspAtU_ < hz) {
        q = dspAtQ_;
        r = dspAtR_ + (u - dspAtU_);
        if (r >= hz) { r -= hz; ++q; }
    } else {
        q = u / hz;
        r = u % hz;
    }
    dspAtU_ = u; dspAtQ_ = q; dspAtR_ = r;
    const uint64_t x = uint64_t(r) * uint64_t(kDspOscHz);
#if defined(__SIZEOF_INT128__)
    __extension__ typedef unsigned __int128 U128;   // extension GCC/Clang (-Wpedantic)
    uint64_t f = uint64_t((static_cast<U128>(x) * dspAtInv_) >> 64);
    if (x - f * uint64_t(hz) >= uint64_t(hz)) ++f;
#else
    const uint64_t f = x / uint64_t(hz);   // MSVC, cibles 32 bits : la division
#endif
    return uint64_t(q) * uint64_t(kDspOscHz) + f;
}

void Machine::syncDsp() {
    if (!bus.dsp) return;
    // Le Crossbar d'abord : ses créneaux échus avant `now` synchronisent le DSP à leur date
    // et lui livrent le SSI (TDE, TFS, RX) dans l'ordre du temps. Rattrapé directement à
    // `now` (accès hôte du 68030 en cours d'instruction, tranche, VBL), le DSP dépassait
    // un créneau encore en attente et le voyait arriver en retard : EPlay 1.69 perdait
    // alors un mot d'émission (voies inversées un paquet durant).
    const int64_t now = sched.liveNow();
    if (bus.crossbar) xbar.runTo(now);
    dsp.runUntil(dspCycleAt(now));
    if (dsp.breakHit() && cpu.inRun()) cpu.endTimeslice();   // point d'arrêt DSP (débogueur)
}

void Machine::powerOnDsp() {
    if (!bus.dsp) return;
    dsp.powerOn();
    dspEpoch_ = sched.liveNow();
    applyDspReset();
}

// [B] Schéma Falcon030 rév. A feuille 2 (lu sur image) : IOA4 du YM-3439 (U17) → inverseur
// U25 (74HCT04) → XDSPRESET → RESET (broche 75) du DSP56001 (feuille 13). IOA4 = 1 tient
// le DSP en reset ; le port A vaut $FF au reset du PSG, d'où un DSP arrêté jusqu'à ce que
// TOS abaisse IOA4. [B] Toolkit v1.1 (1993-02-01), schéma-bloc : « DSP Reset » sur le PSG.
// [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 3 (p. PDF 157) : IOA4 (br. 13) → U25 (9 → 8) →
//     XDSPRESET ; f. 14 (p. 168) : XDSPRESET → RESET (br. 75) du DSP56001 U38. Idem.
// [D] Hatari psg.c:439-447 @ a03cd7c3 : même bit, même sens (« DSP reset? »).
void Machine::applyDspReset() {
    if (!bus.dsp) return;
    syncDsp();
    dsp.setResetLine((psg.portALines() & 0x10) != 0);
    armDspSlice();
}

void Machine::armDspSlice() {
    if (!bus.dsp) return;
    // HREQ ne peut monter du fait du DSP que si l'hôte l'a autorisée (ICR bits 0-1,
    // [B] UM § 10.2.3.2 p. 10-18/10-19) et que le DSP exécute. Sinon : rattrapage à
    // l'accès suivant ou à la VBL.
    const Dsp56001::Run run = dsp.runState();
    const bool need = (dsp.hostPeek8(Dsp56001::ICR) & 0x03) &&
                      (run == Dsp56001::Run::Normal || run == Dsp56001::Run::Wait);
    if (!need) { sched.cancel(Scheduler::DSP); return; }
    if (sched.rawCyclesUntil(Scheduler::DSP) == INT64_MIN)
        sched.schedule(Scheduler::DSP, sched.liveNow() + kDspSliceUnits);
}

// [B] Schéma rév. A feuille 13 et SG C303062-001 schéma rév. L f. 14 (p. PDF 168) : HREQ
// (broche 65) sur le fil XMFPINT, OU câblé de l'IRQ niveau 6 du MFP (rév. L f. 3, MC68901
// U31). Le niveau 6 lit dsp.hreq() (Cpu68k). GPIP3 ne la voit pas : I3 = DSPINT du port
// DSP (rév. L f. 3 et f. 9, cf. Mfp.hpp setFalconWiring).
void Machine::onDspHreq(void* ctx, bool /*level*/) {
    auto* m = static_cast<Machine*>(ctx);
    m->cpu.updateIpl();
}

// ---------------------------------------------------------------------------
//  Crossbar du Falcon : horloge, mémoire, lignes du MFP, DSP (lot C câblé par le socle).
// ---------------------------------------------------------------------------
void Machine::armCrossbar(int64_t next) {
    if (!bus.crossbar || next == INT64_MAX) { sched.cancel(Scheduler::XBAR); return; }
    sched.schedule(Scheduler::XBAR, next);
}

void Machine::wireCrossbar() {
    // Unité de temps : celle du Scheduler (MCLK / 4 du quartz de la région), et non
    // 32 MHz / 4 : [B] schéma rév. A feuilles 1 et 3, cf. kDspOscHz.
    xbar.setUnitsPerSecond(neost::pacing::busHzExact());
    xbar.setClock([this] { return sched.liveNow(); });
    xbar.onNextEvent = [this](int64_t next) { armCrossbar(next); };
    xbar.readByte = [this](uint32_t a) { return bus.dmaRead8(a); };
    xbar.writeByte = [this](uint32_t a, uint8_t v) { bus.dmaWrite8(a, v); };
    // [B] Service Guide C303062-001 § 2.3.3.2 : I7 « Sound System », TAI « Sound
    // Interrupt » ; schéma rév. A feuille 2 : SNDINT → I7, SOUNDINT → TAI du MC68901.
    xbar.onSndint = [this](bool level, int64_t) { mfp.setSndintLevel(level); cpu.updateIpl(); };
    xbar.onSoundint = [this](bool level, int64_t) { mfp.timerA_setLineInput(level); cpu.updateIpl(); };
    xbar.attachDsp(&dsp, [this](int64_t date) {
        if (!bus.dsp) return;
        dsp.runUntil(dspCycleAt(date));
        if (dsp.breakHit() && cpu.inRun()) cpu.endTimeslice();   // point d'arrêt DSP (débogueur)
    });
    // Entrées de l'ADC du codec ([B] Toolkit Hardware.32 et Sound.3, cf. Crossbar::adcConvert) :
    // le PSG, daté par sa sonde ; le micro, silencieux sauf enregistrement injecté.
    xbar.psgLevel = [this](int64_t date) { return psgTap_.sample(date) + falconAudioIn(date); };
    xbar.micLevel = [this](int64_t date, float& l, float& r) {
        l = r = 0.0f;
        if (cdRoute_ == CdAudioRoute::Mic) {
            // Sortie ligne des lecteurs de CD à la prise micro (cf. CdAudioRoute::Mic).
            // [B] Toolkit Falcon030 v1.1 (2/1/93, sha256 312d19df…), Hardware.33, p. PDF 63 lue en
            // image : l'entrée fait 1,77 kΩ et sature à 0,1 V efficace au gain 0 (VMAX = 10^(-0,075 N) / 10) ;
            // un lecteur de CD sort 1 V efficace, à travers 200 kΩ. Soit 8,8 mV, 21 dB sous la pleine
            // échelle : le gain 14 du codec la rétablit.
            constexpr float kMicLine = 1.77f / (200.0f + 1.77f) / 0.1f;
            cdAnalogOut(date, l, r);
            l *= kMicLine;
            r *= kMicLine;
        }
        if (micLr_.empty() || micRate_ == 0 || date < 0) return;
        const int64_t ups = neost::pacing::busHzExact();
        const uint64_t i = uint64_t(date / ups) * micRate_ + uint64_t((date % ups) * micRate_ / ups);
        if (2 * i + 1 >= micLr_.size()) return;
        l += micLr_[2 * i] / 32768.0f;
        r += micLr_[2 * i + 1] / 32768.0f;
    };
    // Chaque écriture d'un registre sonore du PSG va aussi à la sonde, à sa date. Si l'ADC
    // numérise le PSG, le Crossbar est d'abord amené à cette date : ses conversions
    // antérieures voient l'ancien état.
    psg.setRegWriteHook([this](uint8_t reg, uint8_t v) {
        if (!bus.crossbar) return;
        const int64_t now = sched.liveNow();
        const bool live = xbar.adcSamplesPsg();
        if (live) xbar.runTo(now);
        psgTap_.write(now, reg, v, live);
    });
}

// Entrée « Audio In » du Falcon. [B] Falcon030 Service Guide C303062-001 (1er oct. 1992)
// § 2.2.2.1 : « The three sound channel outputs are mixed, along with Audio In, and sent to the
// CODEC IC » ; § 2.2.1.7 nomme « Audio In » la broche 9 de la prise vidéo à 19 broches. Le
// mélange se fait donc là où le PSG entre dans le codec : la voie PSG de l'ADC (Crossbar::
// adcConvert, par la sonde datée) et l'additionneur ADC → DAC au rendu (AudioMix,
// FalconAudio::audioIn), mono, à la même échelle que le PSG.
// ≠ [B] Schéma Falcon030 rév. A (non daté, archive.org Atari_Falcon030_Schematic_Rev_A_undated,
// SHA-256 4b376495…eb67) : f. 2, le net AUDIOS ne relie que les sorties ACA/ACB/ACC du YM-3439
// (U17), chargées par R144 (1 kΩ) ; f. 8, AUDIOS passe par R155 (5,1 kΩ), R156 (1 kΩ), R154
// (150 Ω) et C140, puis C133 et C139 vers LIN2 et RIN2 du codec U28 ; f. 3, la broche 9 de J5
// reçoit le net AUDIO, sortie de l'amplificateur U21 (somme de HLT et HRT, R109 1 kΩ, C54
// 47 µF) : un signal envoyé au moniteur, pas une entrée. Aucune broche ne mène à AUDIOS.
// [F] Entrée modélisée d'après le Service Guide, silencieuse par défaut ; échelle : pleine
// échelle injectée = trois voies du PSG à fond. Tranché par : le schéma d'une carte de série
// (rév. C ou D) ou un relevé sur un Falcon.
float Machine::falconAudioIn(int64_t date) {
    float v = 0.0f;
    if (cdRoute_ == CdAudioRoute::AudioIn) {
        float l = 0.0f, r = 0.0f;
        cdAnalogOut(date, l, r);
        v += 0.5f * (l + r);   // une seule broche : les deux voies du lecteur mêlées [F]
    }
    if (audioIn_.empty() || audioInRate_ == 0 || date < 0) return v;
    const int64_t ups = neost::pacing::busHzExact();
    const uint64_t i = uint64_t(date / ups) * audioInRate_ + uint64_t((date % ups) * audioInRate_ / ups);
    if (i < audioIn_.size()) v += audioIn_[i] / 32768.0f;
    return v;
}

void Machine::wireCdRoms() {
    // Les lecteurs de CD datent leur lecture audio en unités du Scheduler (cf. CdRom.hpp).
    const auto now = [this] { return sched.liveNow(); };
    const int64_t ups = neost::pacing::busHzExact();
    ide.cdRom(0).setClock(now, ups);
    ide.cdRom(1).setClock(now, ups);
    bus.ttScsi.cdRom().setClock(now, ups);
    // Sortie ligne mêlée côté hôte (neost::mixEmulatedFrame) : TT et Falcon.
    const auto line = [this](int64_t date, float& l, float& r) {
        l = r = 0.0f;
        if (cdRoute_ == CdAudioRoute::Line) cdAnalogOut(date, l, r);
    };
    // [B] Toolkit Falcon030 v1.1 : le casque sort 3 V crête à pleine échelle (Hardware.31, VOUT = 3 IN),
    // un lecteur de CD 1 V efficace (Hardware.33). Même amplificateur : rapport √2 / 3, soit -6,5 dB.
    falconAudio_.lineIn = [line](int64_t date, float& l, float& r) {
        line(date, l, r);
        l *= 0.4714f;
        r *= 0.4714f;
    };
    ttAudio_.lineIn = line;
    falconAudio_.audioIn = [this](int64_t date) { return falconAudioIn(date); };
}

bool Machine::cdAudioPlaying() const {
    return (ide.isCdRom(0) && ide.cdRom(0).audioActive()) || (ide.isCdRom(1) && ide.cdRom(1).audioActive())
           || (bus.ttScsi.cdRomId() >= 0 && bus.ttScsi.cdRom().audioActive());
}

void Machine::cdAnalogOut(int64_t date, float& left, float& right) {
    left = right = 0.0f;
    if (machineType_ != MachineType::Tt && machineType_ != MachineType::Falcon) return;
    auto add = [&](CdRom& cd) {
        if (!cd.audioActive()) return;
        float l, r;
        cd.audioFrame(date, l, r);
        left += l;
        right += r;
    };
    if (machineType_ == MachineType::Falcon) {
        if (ide.isCdRom(0)) add(ide.cdRom(0));
        if (ide.isCdRom(1)) add(ide.cdRom(1));
    }
    if (bus.ttScsi.cdRomId() >= 0) add(bus.ttScsi.cdRom());
}

void Machine::installSchedulerCallbacks() {
    // Passage de trame pendant un blit HOG parti dans le quantum CPU (cf.
    // Scheduler::addStolenCycles et rollFrameInInstruction_).
    sched.setFrameRollover(&frameEnd_, [this] { rollFrameInInstruction_(); });
    sched.setCallback(Scheduler::RENDER,  [this] { onRender(); });
    sched.setCallback(Scheduler::TIMER_B, [this] { onTimerB(); });
    gemdos.setPartitionCountProvider([this] {
        const bool hasScsi = machineType_ == MachineType::Tt || machineHasDmaScsi(machineType_);
        const int scsi = hasScsi ? bus.ttScsi.partitionCount() : 0;
        // [D] Hatari gemdos.c:758 @ a03cd7c3 : les partitions IDE comptent aussi.
        const int ideParts = machineType_ == MachineType::Falcon ? ide.partitionCount() : 0;
        return fdc.acsiPartitionCount() + scsi + ideParts;
    });
    gemdos.setFloppyProvider([this] { return fdc.inserted(0); });
    // Heure GEMDOS d'un fichier créé sur le lecteur hôte, quand les variables du GEMDOS de
    // la ROM restent introuvables (GemdosHd::romGemdosClock) : la puce d'horloge — la RTC
    // d'un Mega, l'IKBD ailleurs. Format DOS (heure, date depuis 1980). Cf. emulatedNow.
    gemdos.setClockProvider([this](uint16_t& tw, uint16_t& dw) {
        int y, mo, d, h, mi, s;
        if (machineIsMega(bus.machine) || bus.machine == MachineType::Tt) {
            const Rtc::DateTime t = rtc.getDateTime();
            y = t.year; mo = t.month; d = t.day; h = t.hour; mi = t.min; s = t.sec;   // année depuis 1980
        } else {
            uint8_t c[6];
            ikbd.clockBcd(c);
            auto dec = [](uint8_t v) { return (v >> 4) * 10 + (v & 15); };
            const int yy = dec(c[0]);                     // 2 chiffres : 80..99 → 19xx
            y = (yy >= 80 ? 1900 + yy : 2000 + yy) - 1980;
            mo = dec(c[1]); d = dec(c[2]); h = dec(c[3]); mi = dec(c[4]); s = dec(c[5]);
        }
        if (y < 0 || y > 127 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59)
            return false;
        tw = uint16_t((s >> 1) | (mi << 5) | (h << 11));
        dw = uint16_t(d | (mo << 5) | (y << 9));
        return true;
    });
    mfp.setTimerBEdgeSink([this](bool start) { retargetTimerB(start); });
    mfp.setTbiPulseSink([this](bool on) { onTbiPulseMode(on); });
    // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 : TBI (br. 23)
    // du MFP-2 = ODE, br. 37 de TTVIDEO (f. 2), distincte de DE (br. 7) ; f. 3 : TBI du
    // MFP-ST = le même ODE. [D] Hatari video.c:3680–3682 @ 36a8acf0.
    // [F] NeoST y met son signal d'affichage (DE) : l'écart de phase entre ODE et DE n'est
    //     pas écrit sur le schéma. Tranché par : TBI et DE relevés ensemble sur un vrai TT.
    // [B] Même feuille : TAI (broche 22) rejoint la masse des condensateurs C809-C811 ;
    // la ligne TAI du MFP-2 reste donc à 0 (Mfp::tai_, jamais pilotée sur ce MFP).
    mfpTt.setTbiPulseSink([this](bool on) { onTbiPulseMode(on); });
    mfpTt.setTimerBEdgeSink([this](bool high) {
        const int64_t now = sched.liveNow();
        if (mfpTt.timerBEventCount() && tbiLevelAt(now) == high) mfpTt.hblankAt(now);
    });
    sched.setCallback(Scheduler::TT_RTC, [this] { bus.ttRtc().onEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::IDE,    [this] { ide.onEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCSI_F, [this] { fdc.onFalconScsiEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::TBI_EDGE, [this] { onTbiEdge(); });
    sched.setCallback(Scheduler::HBL,     [this] { onHbl(); });
    sched.setCallback(Scheduler::VBL,     [this] { onVbl(); });
    // Timers MFP en mode délai : datés par le MFP, déclenchés ici (IRQ + IPL).
    sched.setCallback(Scheduler::TIMER_A, [this] { mfp.onTimerExpire(0); cpu.updateIpl(); });
    sched.setCallback(Scheduler::TIMER_C, [this] { mfp.onTimerExpire(2); cpu.updateIpl(); });
    sched.setCallback(Scheduler::TIMER_D, [this] { mfp.onTimerExpire(3); cpu.updateIpl(); });
    // Timer B en mode DÉLAI (≠ event-count) : daté par le MFP, déclenché ici.
    sched.setCallback(Scheduler::TIMER_B_DELAY, [this] { mfp.onTimerExpire(1); cpu.updateIpl(); });
    // Visibilité différée du signal IRQ MFP : le 68901 met 4 cycles à propager IRQ
    // vers le CPU (port MFP_IRQ_DELAY_TO_CPU). Le MFP arme cet événement à
    // irqTime+4 ; on recalcule alors l'IPL en mode COMMIT (frontière d'instruction,
    // délai écoulé → l'exception doit partir avant l'instruction suivante, comme
    // Hatari MFP_ProcessIRQ — sinon le délai s'additionnerait au pipeline IPL de
    // Moira et le test « T4 Video Counter » des diagnostics échoue).
    sched.setCallback(Scheduler::MFP_IRQ, [this] { cpu.updateIplNow(); });
    // [B] Atari TT030 Hardware Reference Manual §II.5, §V : second MC68901.
    // Chaque échéance est indépendante de celle du MFP ST, sur le même quartz.
    for (int timer = 0; timer < 4; ++timer) {
        sched.setCallback(static_cast<Scheduler::Source>(Scheduler::TT_TIMER_A + timer),
                          [this, timer] { mfpTt.onTimerExpire(timer); cpu.updateIpl(); });
    }
    sched.setCallback(Scheduler::TT_MFP_IRQ, [this] { cpu.updateIplNow(); });
    sched.setCallback(Scheduler::TT_SERIAL_RX, [this] { mfpTt.onSerialRxEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::TT_SERIAL_TX, [this] { mfpTt.onSerialTxEvent(); cpu.updateIpl(); });
    // Machine à états du FDC (port Hatari) : chaque phase (spin-up, head-load,
    // latence rotationnelle, transfert DMA octet par octet, INTRQ, arrêt moteur)
    // est datée et avancée ici. L'INTRQ (GPIP5 + canal 7) peut être levée/effacée.
    sched.setCallback(Scheduler::FDC,     [this] { fdc.onFdcEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::ACSI_IRQ, [this] { fdc.onAcsiIrq(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_BRG_A, [this] { scc.onBrgEvent(0); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_BRG_B, [this] { scc.onBrgEvent(1); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_TX_A, [this] { scc.onSerialEvent(0, true); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_TX_B, [this] { scc.onSerialEvent(1, true); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_RX_A, [this] { scc.onSerialEvent(0, false); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SCC_RX_B, [this] { scc.onSerialEvent(1, false); cpu.updateIpl(); });
    // (Scheduler::FDC_INDEX n'est plus utilisé : l'index est géré dans la machine
    // à états du FDC — comptage de tours pour spin-up / arrêt moteur, bit INDEX.)
    // Son DMA STE : fetch du dernier mot de la trame, daté hors DE (DmaSound::armFrameEnd).
    // Fin de trame → XSINT → Timer A / GPIP7. Mega STE : jamais armé, fin au HBL.
    sched.setCallback(Scheduler::DMASND, [this] { dmasnd.onFetchEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::DMA_TAI, [this] { dmasnd.onTaiRise(); cpu.updateIpl(); });
    // Réponse de reset du clavier ($F1) : l'IKBD l'a datée → on l'émet + IRQ ACIA.
    sched.setCallback(Scheduler::IKBD,   [this] { ikbd.onResetResponse(); cpu.updateIpl(); });
    // Livraison cadencée IKBD → ACIA (un octet série = 10267 cycles) : l'octet en
    // tête de file devient visible (RDRF) et lève l'IRQ ACIA (cf. onRxDeliver).
    sched.setCallback(Scheduler::IKBD_RX, [this] { ikbd.onRxDeliver(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::IKBD_MONITOR, [this] { ikbd.onJoystickMonitor(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::IKBD_AUTOSEND, [this] { ikbd.onAutoSend(); cpu.updateIpl(); });
    // Transit CPU→IKBD : TDR→TSR (TDRE/IRQ), puis réception de l'octet au stop.
    sched.setCallback(Scheduler::IKBD_TX, [this] { ikbd.onTxEmpty(); cpu.updateIpl(); });
    // MIDI : chargement TDR→TSR (TDRE), puis émission après les bits du caractère.
    sched.setCallback(Scheduler::MIDI_TX, [this] { midi.onTxEmpty(); cpu.updateIpl(); });
    // MIDI_RX : horloge de réception d'un appareil hôte branché (cf. MidiAcia::
    // setRxSource). updateIpl car un octet entrant lève le canal 6 du MFP sous RIE.
    sched.setCallback(Scheduler::MIDI_RX, [this] { midi.onRxPace(); cpu.updateIpl(); });
    // Livraison cadencée d'un octet RX à l'USART MFP (injection hôte : modem
    // Hayes) : RxFull (canal 12) par octet, au débit configuré.
    sched.setCallback(Scheduler::SERIAL_RX, [this] { mfp.onSerialRxEvent(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::SERIAL_TX, [this] { mfp.onSerialTxEvent(); cpu.updateIpl(); });
    // Étape de shift série Microwire ($FF8922 → 0) du son STE.
    sched.setCallback(Scheduler::MICROWIRE, [this] { dmasnd.onMicrowireShift(); });
    // Tranche non-hog du blitter (64 accès bus / 64 accès CPU) : la fin de blit
    // peut lever l'IRQ GPIP3 (canal 3 MFP) → IPL recalculé.
    sched.setCallback(Scheduler::BLITTER, [this] { blitter.onSlice(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::DSP, [this] { syncDsp(); armDspSlice(); cpu.updateIpl(); });
    sched.setCallback(Scheduler::XBAR, [this] {
        if (!bus.crossbar) return;
        xbar.runTo(sched.liveNow());
        armCrossbar(xbar.nextEvent());
        cpu.updateIpl();
    });
    // RESTART compteur vidéo fin de trame (Video_RestartVideoCounter) : la fréquence
    // du registre sync est relue À CET INSTANT (live, comme Hatari relit $FF820A) —
    // le restart n'a lieu que si elle correspond à la ligne (50 Hz↔310, 60 Hz↔260).
    sched.setCallback(Scheduler::VC_RESTART, [this] {
        const bool is50 = (shifter.sync & 0x02) != 0;
        if ((is50 && lpf_ == 313) || (!is50 && lpf_ == 263))
            shifter.restartVideoCounter(lpf_ - 3);
    });
}

// Arme les événements VIDÉO de la trame courante, à des cycles ABSOLUS (horloge
// continue) = frameStart_ + position dans la trame. Les Timers A/C/D persistent
// d'une trame à l'autre (datés par le MFP) et ne sont PAS réarmés ici.

void Machine::scheduleFrameEvents(bool scheduleVbl) {
    renderLine_ = 0;
    tbLine_     = 0;
    hblLine_    = 0;
    lineCarry_   = 0;     // V2/LINELEN : aucune ligne raccourcie au début de trame
    v2ShortLine_ = -1;
    shifter.beginFrame();                          // verrouille résolution + fréquence
    // Géométrie de la trame (50/60/71 Hz) figée pour toute la trame, lue ici.
    const Shifter::Geometry g = shifter.geometry();
    cpl_       = g.cyclesPerLine;
    curLineLen_ = cpl_;   // LINELEN : longueur nominale tant qu'aucun match freq
    lpf_       = g.linesPerFrame;
    disp_      = g.displayLines;
    deEnd_     = g.lineEndCycle;
    dispStart_ = g.dispStartLine;   // VDE_On : l'affichage actif commence à cette scanline

    // Premiers événements, à leur CYCLE EXACT dans la trame. Le RENDER et le Timer B
    // (event-count sur Display-Enable) ne se déclenchent QUE sur les lignes affichées,
    // donc d'abord à la scanline VDE_On (63 en 50 Hz) — l'affichage actif est centré
    // dans la trame, encadré des bordures haut/bas (port Hatari nStartHBL). Le HBL
    // niveau 2, lui, est émis à CHAQUE scanline (0..lpf-1) comme sur le vrai matériel
    // (Video_InterruptHandler_HBL) — il restera l'ancre de Video_EndHBL (bordures H/B).
    sched.schedule(Scheduler::RENDER,  frameStart_ + static_cast<int64_t>(dispStart_) * cpl_ + deEnd_);
    // Timer B : événement à CHAQUE scanline (comme le HBL) ; le tic n'est compté que
    // si la ligne est réellement AFFICHÉE d'après la machine Glue LIVE (cf. onTimerB) —
    // un retrait de bordure haut/bas en cours de trame déplace les tics, comme Hatari.
    tbScheduledAt_ = frameStart_ + timerBPos();
    sched.schedule(Scheduler::TIMER_B, tbScheduledAt_);
    if (mfp.tbiTracked() || (bus.mfpTt && mfpTt.tbiTracked())) armTbiEdge(frameStart_ - 1);
    // Position de l'IRQ HBL dans la ligne : Hatari HBL_VIDEO_CYCLE_OFFSET = 0 →
    // l'interruption tombe à la FRONTIÈRE de ligne (cycle 512 = 0 de la suivante).
    // L'ancien −4 était une calibration d'avant la refonte IACK (2026-07-02) ;
    // NEOST_HBL_OFF le rétablit pour A/B (valeur = décalage vs cpl, ex. -4).
    sched.schedule(Scheduler::HBL,     frameStart_ + (cpl_ + kHblOff(shifter.wakestate())));   // HBL niveau 2 (frontière ligne 0)
    // Broche IPL pré-armée au cycle EXACT (montée mid-instruction via sync(), cf.
    // Cpu68k::armHblPinAt) — le dispatch de l'événement (frontière de bloc) arrive
    // 0..24 cyc plus tard et ne fait que re-poser la broche (idempotent).
    cpu.armHblPinAt(frameStart_ + (cpl_ + kHblOff(shifter.wakestate())));
    // VBL niveau 4 — port fidèle de Hatari (Video_InterruptHandler_VBL) : l'IRQ VBL
    // est générée VBL_VIDEO_CYCLE_OFFSET cycles APRÈS la fin de la DERNIÈRE ligne de
    // la trame (313×512 + 64 en 50 Hz STF), donc au tout début du vblank = ~SOMMET de
    // la trame courante (la trame précédente vient de finir). On la cale à
    // frameStart_ + offset, et NON plus à la ligne 201 (~112 lignes / 57000 cyc trop
    // tôt) : le handler VBL du jeu (base écran, palette, sprites…) s'applique alors à
    // la trame qui VA s'afficher, comme sur le vrai matériel. Offset STF=64, STE=68.
    // VBL_VIDEO_CYCLE_OFFSET : STE = 68 ; STF = 64 en WS2/3/4 (tranché WS3), 60 en WS1.
    const int vblOffset = machineIsSte(machineType_) ? 68
                        : (shifter.wakestate() == 1 ? 60 : 64);
    // Falcon, trame du VIDEL : la VBL tombe à VSS, en général dans la trame précédente
    // (onHbl, cf. Videl::vblAtLine) ; au repli du compteur vertical, seulement si le champ
    // précédent ne l'a pas donnée (VSS > VFT, trame de repli, mise sous tension) ou si VSS
    // vaut 0.
    if (scheduleVbl) {
        const bool atVss = shifter.videlGrid() && shifter.videlVblAt(0);
        if (!vblDone_ || atVss) {
            sched.schedule(Scheduler::VBL, frameStart_ + vblOffset);
            cpu.armVblPinAt(frameStart_ + vblOffset);
        }
        vblDone_ = atVss;
    }
    // RESTART du compteur vidéo en FIN de trame (port Video_RestartVideoCounter,
    // ULM DSOTS) : ligne 310 (50 Hz, 313 lignes) / 260 (60 Hz, 263), cycle 56
    // (STF) / 60 (STE). La base $FF8201/03 est relue À CET INSTANT — après le
    // handler VBL du jeu — ce qui alimente correctement les moteurs double-buffer
    // beam-syncés (Enchanted Land en jeu). Le check de fréquence (registre sync
    // LIVE, comme Hatari qui relit $FF820A) se fait dans le callback. Pas de
    // restart en 71 Hz (Hatari : lignes définies pour 50/60 Hz seulement).
    sched.cancel(Scheduler::VC_RESTART);
    if (lpf_ == 313 || lpf_ == 263) {
        const int restartLine = lpf_ - 3;
        const int restartPos  = machineIsSte(machineType_) ? 60 : 56;
        sched.schedule(Scheduler::VC_RESTART,
                       frameStart_ + static_cast<int64_t>(restartLine) * cpl_ + restartPos);
    }
}

void Machine::onRender() {
    // Décode la scanline à la fin de son Display-Enable (cycle 376), avec l'état
    // COURANT des registres (palette/base) — AVANT le tic Timer B (400) et le HBL
    // (508) de la même ligne, dont les handlers changeront les registres pour la
    // ligne SUIVANTE (rasters). Rendu purement « sortie » : n'altère ni CPU ni IRQ.
    const int h = shifter.rasterLines();          // lignes ACTIVES (≠ buffer overscan)
    if (renderLine_ < h) shifter.renderLine(renderLine_);
    ++renderLine_;
    // L'index actif renderLine_ correspond à la scanline (dispStart_ + renderLine_).
    if (renderLine_ < h && dispStart_ + renderLine_ < lpf_) {
        const int line = dispStart_ + renderLine_;
        // Falcon : fin du DE de la ligne extrapolée, replanifiée à son début (retimeVidelLine_).
        sched.schedule(Scheduler::RENDER, shifter.videlGrid()
                           ? lineStartAt_(line) + shifter.videlLine(line).deEnd
                           : frameStart_ + static_cast<int64_t>(line) * cpl_ + deEnd_ - lineCarry_);
    }
}

int64_t Machine::lineStartAt_(int line) {
    if (shifter.videlGrid()) return frameStart_ + shifter.videlLine(line).start;
    return frameStart_ + static_cast<int64_t>(line) * cpl_ - lineCarry_;
}

// Falcon : la ligne `hblLine_` vient d'être latchée (Videl::startLine). Son DE peut différer
// de l'extrapolation qui a daté ses événements depuis la ligne précédente : RENDER, Timer B
// et front de TBI de la ligne sont replanifiés sur la ligne latchée.
void Machine::retimeVidelLine_() {
    const int line = hblLine_;
    const int64_t start = lineStartAt_(line);
    if (dispStart_ + renderLine_ == line && renderLine_ < shifter.rasterLines())
        sched.schedule(Scheduler::RENDER, start + shifter.videlLine(line).deEnd);
    if (tbLine_ == line) {
        tbScheduledAt_ = start + timerBPosLine(line);
        sched.schedule(Scheduler::TIMER_B, tbScheduledAt_);
    }
    if (mfp.tbiTracked()) armTbiEdge(sched.liveNow());
}

int64_t Machine::timerBEdgeCycle(int line, bool startOfLine) {
    const int64_t real = shifter.timerBFrameCycleForLine(line, startOfLine);
    return real >= 0 ? frameStart_ + real
        : lineStartAt_(line) + shifter.timerBPosForLine(line, startOfLine);
}

// [B] MC68901 § 5.1.2 : en mode pulse, TBI autorise le comptage du Timer B. Sur ST, TBI est
// le DE de la vidéo. [D] Hatari mfp.c:207 @ f0736b24 pour ce câblage. Les fronts reprennent
// la datation du mode event-count (timerBEdgeCycle). Sur ST, le décalage de 24 cycles
// vient de [D] Hatari video.c:316,3187-3189 @ 36a8acf0.
void Machine::armTbiEdge(int64_t after) {
    for (int line = 0; line < lpf_; ++line) {
        const int64_t start = timerBEdgeCycle(line, true);
        const int64_t end   = timerBEdgeCycle(line, false);
        if (end <= after) continue;
        tbiLine_ = line;
        tbiNextHigh_ = start > after;
        sched.schedule(Scheduler::TBI_EDGE, tbiNextHigh_ ? start : end);
        return;
    }
    sched.cancel(Scheduler::TBI_EDGE);
}

void Machine::onTbiEdge() {
    if (!mfp.tbiTracked() && !(bus.mfpTt && mfpTt.tbiTracked())) return;
    const int64_t due = sched.firingDue();
    const int64_t when = due >= 0 ? due : sched.liveNow();
    // Pas de DE sur une ligne que la Glue n'affiche pas : TBI reste au repos.
    if (!tbiNextHigh_ || shifter.liveLineDisplayed(tbiLine_)) {
        if (mfp.tbiTracked()) mfp.setTbiLine(tbiNextHigh_, when);
        if (bus.mfpTt && mfpTt.tbiTracked()) mfpTt.setTbiLine(tbiNextHigh_, when);
        cpu.updateIpl();
    }
    armTbiEdge(when);
}

// Niveau de DE (entrée TBI du MFP) à la date `now` : haut entre les fronts de début et
// de fin d'une ligne que la Glue affiche, bas ailleurs et hors trame.
bool Machine::tbiLevelAt(int64_t now) {
    if (!frameInProgress_) return false;
    for (int line = 0; line < lpf_; ++line)
        if (timerBEdgeCycle(line, true) <= now && now < timerBEdgeCycle(line, false))
            return shifter.liveLineDisplayed(line);
    return false;
}

void Machine::onTbiPulseMode(bool on) {
    if (!on) {
        if (!mfp.tbiTracked() && !(bus.mfpTt && mfpTt.tbiTracked())) sched.cancel(Scheduler::TBI_EDGE);
        return;
    }
    const int64_t now = sched.liveNow();
    const bool high = tbiLevelAt(now);
    if (mfp.tbiTracked()) mfp.setTbiLevelQuiet(high);
    if (bus.mfpTt && mfpTt.tbiTracked()) mfpTt.setTbiLevelQuiet(high);
    if (frameInProgress_) armTbiEdge(now);
}

void Machine::retargetTimerB(bool startOfLine) {
    if (!frameInProgress_) return;
    const int64_t now = sched.liveNow();
    // Callback avant mutation de l'AER : les fronts déjà passés appartiennent
    // encore à l'ancien choix, même si le CPU n'a pas dispatché TIMER_B.
    for (;;) {
        const int64_t remaining = sched.rawCyclesUntil(Scheduler::TIMER_B);
        if (remaining == INT64_MIN || remaining > 0) break;
        sched.cancel(Scheduler::TIMER_B);
        onTimerB();
    }
    // [B] MC68901 janv. 1984 § 5.1.3 p. 5-4 et § 4.2.2, note p. 4-2 : changer le bit de
    // front en event-count compte une impulsion si DE vaut déjà le nouveau bit (détecteur
    // XOR). Divergence avec [D] Hatari mfp.c:2772-2810 @ f0736b24, qui ne fait que
    // déplacer le front. Datée à l'écriture, après les fronts déjà échus.
    if (mfp.timerBEventCount() && tbiLevelAt(now) == startOfLine) {
        mfp.hblankAt(now);
        cpu.updateIpl();
    }
    auto edgeAt = [&](int line, bool start) { return timerBEdgeCycle(line, start); };
    auto lineStart = [&](int line) {
        return edgeAt(line, true) - shifter.timerBPosForLine(line, true);
    };
    // tbLine_ désigne le prochain ancien front, parfois déjà la ligne suivante
    // après un début DE compté. Retrouver la ligne physique sur la grille Glue.
    int line = std::clamp(tbLine_, 0, lpf_-1);
    while (line > 0 && lineStart(line) > now) --line;
    while (line+1 < lpf_ && lineStart(line+1) <= now) ++line;
    int64_t target = edgeAt(line, startOfLine);
    // Hatari Video_AddInterruptTimerB : égalité = front passé, pas de tic
    // rétroactif. Début puis fin de la même ligne restent deux fronts légitimes.
    if (target <= now) { ++line; if (line < lpf_) target = edgeAt(line, startOfLine); }
    tbLine_ = line;
    if (line < lpf_) { tbScheduledAt_ = target; sched.schedule(Scheduler::TIMER_B, target); }
    else sched.cancel(Scheduler::TIMER_B);
}

void Machine::onTimerB() {
    // DIAG (NEOST_TB_TRACE=1) : chaque tic Timer B avec sa ligne, sa position DANS
    // la ligne et s'il a réellement pulsé (ligne affichée) — à diff'er contre les
    // « EndLine TB » de Hatari --trace video_hbl (chantier Closure : la démo
    // chronomètre les événements TB, cf. docs/CLOSURE_CHANTIER.md).
    // Timer B en event-count : décompte une fois par ligne AFFICHÉE (sur DE). La
    // fenêtre verticale est LIVE (machine Glue) : un retrait de bordure haut (60 Hz
    // vers la ligne 33 → VDE_On 34) ou bas en COURS de trame ajoute ses tics, comme
    // Hatari (Video_AddInterruptTimerB par ligne) — Enchanted Land VÉRIFIE l'effet
    // de ses impulsions en comptant les événements DE. tbLine_ = scanline ABSOLUE.
    // Position CIBLE au moment du callback : le DE de la ligne a pu être élargi par
    // une écriture POSTÉRIEURE à la planification (retrait de bordure droite : 60 Hz
    // à ~cyc 374 → DE_end 462 → tic à ~488). Hatari REPROGRAMME l'IRQ TB à chaque
    // écriture qui change le DE (Video_AddInterruptTimerB, [D] video.c:2906 @ f0736b24) ; ici
    // on re-vérifie à l'arrivée : cible plus loin → on se replanifie SANS tirer.
    // (Un DE raccourci après coup laisse le tic à l'ancienne position — même
    // approximation que la reprogrammation tardive d'Hatari quand le tic est passé.)
    {
        const int64_t real = shifter.timerBFrameCycleForLine(tbLine_, mfp.timerBStartOfLine());
        const int64_t target = (real >= 0)
            ? frameStart_ + real
            : lineStartAt_(tbLine_) + timerBPosLine(tbLine_);
        // Comparer à l'ÉCHÉANCE PLANIFIÉE, pas à l'heure de service : pendant un
        // STOP (la mesure de Closure vit sous stop #$2100), le réveil est
        // quantifié et le callback peut être servi des dizaines de cycles APRÈS
        // son échéance — « now ≥ target » concluait alors à tort que la cible
        // était passée, et le tic partait à la position par défaut (400) alors
        // que la Glue affichait 487 (mesuré : 310 tics sur 1344 chez Closure).
        if (tbScheduledAt_ < target) {
            tbScheduledAt_ = target;
            sched.schedule(Scheduler::TIMER_B, target);
            return;
        }
    }
    static const bool tbTrace = neost::env::get("NEOST_TB_TRACE") != nullptr;
    if (tbTrace) {
        const int64_t pos = sched.now() - frameStart_
                          - static_cast<int64_t>(tbLine_) * cpl_ + lineCarry_;
        // posLine = ce que voit la Glue MAINTENANT (déclenche le catch-up) ; le
        // delta pos↔posLine au tir révèle les tics partis avant leur re-cible.
        const int pl = timerBPosLine(tbLine_);
        neost::log::err("[TB] line=%d pos=%lld posLine=%d fired=%d\n",
                        tbLine_, (long long)pos, pl, shifter.liveLineDisplayed(tbLine_) ? 1 : 0);
    }
    if (shifter.liveLineDisplayed(tbLine_)) {
        mfp.hblankAt(tbScheduledAt_);
        cpu.updateIpl();                           // un underflow Timer B → IPL 6
    }
    ++tbLine_;
    if (tbLine_ < lpf_) {
        // Grille RÉELLE si disponible (cf. timerBFrameCycleForLine) ; sinon nominale.
        // La position sera de toute façon RE-VÉRIFIÉE au callback (bloc ci-dessus).
        const int64_t real = shifter.timerBFrameCycleForLine(tbLine_, mfp.timerBStartOfLine());
        tbScheduledAt_ = (real >= 0)
            ? frameStart_ + real
            : lineStartAt_(tbLine_) + timerBPosLine(tbLine_);
        sched.schedule(Scheduler::TIMER_B, tbScheduledAt_);
    }
}

void Machine::onHbl() {
    if (isp1160.enabled()) isp1160.sync();
    // DIAG (NEOST_HBL_DIAG=1) : timestamp ABSOLU de l'événement HBL (= la frontière
    // de ligne où la broche IRQ monte) — ancre le repère ligne dans les traces cyc=.
    static const long hblDiagN = []{ const char* s = neost::env::get("NEOST_HBL_DIAG");
                                     return s ? std::atol(s) : 0L; }();
    if (hblDiagN) { static long n=0; if (++n % hblDiagN == 0)
        neost::log::err("[HBLD] line=%d sched=%lld live=%lld\n",
                        hblLine_, (long long)sched.now(), (long long)sched.liveNow()); }
    cpu.raiseHbl();                                // HBL niveau 2 (gaté par le SR)
    // Son DMA STE : la FIFO 8 octets est entretenue à CHAQUE HBL (fetch au faisceau
    // + consommation DAC datée) — port de l'appel DmaSnd_STE_HBL_Update du handler
    // HBL d'Hatari ([D] video.c:3340 @ f0736b24). Peut pulser Timer A (fin de trame) → IPL.
    if (machineHasDmaSound(machineType_)) { dmasnd.onHbl(); cpu.updateIpl(); }
    // Commit (compteur vidéo + capture lineSnap_) de la scanline qui SE TERMINE —
    // même ancre que le Video_EndHBL du handler HBL d'Hatari ([D] video.c:3337 @ f0736b24).
    shifter.commitScanline(hblLine_);
    // Longueur RÉELLE de la ligne qui se termine (NEOST_LINELEN) : le cumul
    // lineCarry_ décale toutes les planifications des lignes suivantes (−carry),
    // comme la chaîne StartCycle+nCyclesPerLine de Hatari.
    const bool videlGrid = shifter.videlGrid();   // Falcon : grille ligne à ligne du VIDEL
    if ((lineLenOn_ || videlGrid) && curLineLen_ != cpl_) {
        lineCarry_ += cpl_ - curLineLen_;
        // frameEnd_ a DÉJÀ intégré cet écart (syncFrameEnd_ au moment où la longueur
        // de la ligne a été connue) : sans cela, frameEnd_ (figé par beginFrame_)
        // laissait la trame durer la longueur nominale, puis le beginFrame_ suivant
        // posait frameStart_ (−carry) et sa VBL DANS LE PASSÉ — gestionnaire VBL servi
        // avec un retard égal au raccourcissement (224 cycles sur une ligne « no DE »
        // hi-res tardive, étalon blankline_node_late_st : écriture $8260 alternant 44
        // et 268). Et l'intégrer seulement ICI (fin de ligne) perdait l'écart de la
        // DERNIÈRE ligne, dont le HBL tombe à la frontière : trame de reset verrouillée
        // 60 Hz (263 lignes) passée à 50 Hz par le programme → 262 lignes à 512 mais
        // frameEnd_ 4 cycles trop tôt, HBL de la ligne 262 perdu, et toute la suite
        // décalée de −4 vs Hatari (sonde timer_b_event). Hatari pose la VBL depuis le
        // dernier HBL réel ([D] video.c:3370 @ f0736b24).
        curLineLen_ = cpl_;
    }
    ++hblLine_;
    // HBL émis à CHAQUE scanline (hblLine_ = numéro de ligne absolu 0..lpf-1), comme
    // sur le vrai matériel — y compris dans les bordures haut/bas (ancre Video_EndHBL).
    // V2 : −lineCarry_ décale la ligne suivante du cumul des raccourcissements (=0 hors V2).
    if (hblLine_ < lpf_) {
        // Longueur de la ligne qui COMMENCE = état LIVE de $FF8260/$FF820A (port de
        // Video_StartHBL + Video_HBL_GetDefaultPos, [D] video.c:3541/3134 @ f0736b24), et non la
        // géométrie verrouillée à beginFrame. Matériel : le compteur hsc du GST MCU se
        // recharge à (ntsc ? 1 : 0) par un mux combinatoire sur le registre pal
        // ([B] ST-4081 feuille 26, sha256 935c4dd9) → 508/512 dès la ligne suivante. Sans cela, une trame
        // verrouillée 60 Hz dont le programme passe en 50 Hz (1ʳᵉ trame après reset :
        // $FF820A = 0 au reset) gardait ses HBL à 508 cyc pendant que le Timer B suivait
        // la grille Glue réelle à 512 : dérive −4 cyc/ligne, HBL non pendante au `stop`
        // de la chaîne Super Hang-On (sonde cartouche : 53 chaînes, stop→HBL 76..180).
        // Un « Freq_match » de la ligne (setLineGeom) reste prioritaire et re-pose les deux.
        // Falcon : le VIDEL latche la ligne qui commence (registres horizontaux, horloge,
        // largeur de pixel : Videl::startLine) et en donne la longueur.
        if (videlGrid) {
            curLineLen_ = shifter.videlStartLine(hblLine_);
            // VFT comparé en direct au compteur vertical (Videl, « Registres verticaux ») :
            // la trame s'allonge ou finit avec la ligne en cours.
            lpf_ = shifter.videlLiveLines(hblLine_);
            syncFrameEnd_();
        }
        else if (lineLenOn_) { curLineLen_ = shifter.liveLineLength(); syncFrameEnd_(); }
        const int64_t next = frameStart_ + static_cast<int64_t>(hblLine_) * cpl_
                           + (curLineLen_ + kHblOff(shifter.wakestate())) - lineCarry_;
        sched.schedule(Scheduler::HBL, next);
        cpu.armHblPinAt(next);                 // broche au cycle exact (cf. armHblPinAt)
        if (videlGrid) retimeVidelLine_();
        // Falcon : VBL au début de la première ligne du champ où le compteur vertical atteint
        // VSS, avant la première rafale où le compteur vidéo prend la base. Les
        // écritures du gestionnaire (base, LOF, défilement fin) valent ensemble pour l'image
        // suivante (Videl::vblAtLine pour les sources ; Sonolumineszenz, Electric Night).
        if (videlGrid && !vblDone_ && shifter.videlVblAt(hblLine_)) {
            const int64_t at = lineStartAt_(hblLine_);
            sched.schedule(Scheduler::VBL, at);
            cpu.armVblPinAt(at);
            vblDone_ = true;
        }
        // Restart du compteur vidéo (ligne 310/260, cycle 56/60) : Hatari le fait depuis
        // le HBL réel de cette ligne (Video_InterruptHandler_HBL, RestartVideoCounter) ;
        // ici il était figé par scheduleFrameEvents sur la grille NOMINALE. Dès que des
        // lignes ont été raccourcies (lineCarry_ ≠ 0), on le re-pose sur la grille réelle
        // — sinon un programme calé sur $FF8207 (overscan_top) voit le compteur repartir
        // jusqu'à 148 cyc trop tard et toutes ses écritures glissent d'autant.
        if (lineCarry_ != 0 && hblLine_ == lpf_ - 3 && (lpf_ == 313 || lpf_ == 263)) {
            const int restartPos = machineIsSte(machineType_) ? 60 : 56;
            sched.schedule(Scheduler::VC_RESTART,
                           frameStart_ + static_cast<int64_t>(hblLine_) * cpl_ - lineCarry_ + restartPos);
        }
    }
}

void Machine::onVbl() {
    // Les registres sont échantillonnés au signal VBL (X=64/68), pas à X=0.
    // Une impulsion hi-res pour les bordures peut chevaucher X=0 puis finir
    // avant VBL : la prendre pour une trame mono avançait l'IRQ suivante de
    // 48032 cycles et détruisait les tables du fullscreen de Cuddly.
    // Video_InterruptHandler_VBL → Video_ClearOnVBL → ResetShifterTimings.
    if (shifter.frameTimingChanged()) {
        scheduleFrameEvents(false); // l'événement VBL courant est déjà consommé
        frameEnd_ = frameStart_ + static_cast<int64_t>(lpf_) * cpl_;
        rtc.setSecondCycles(rtcSecondCycles_());
    }
    fdc.onVbl();    // Mediach : compter les VBL réels, même si la fréquence change
    if (bus.dsp) syncDsp();   // DSP sans observateur : rattrapé une fois par trame
    // DIAG beam-sync : dépassement (carry) du service VBL vs cycle théorique 64/68
    // = équivalent du pending_cyc d'Hatari (video_vbl). Compare la phase CPU↔faisceau.
    static const bool vblTrace = neost::env::get("NEOST_VBL_TRACE") != nullptr;
    if (vblTrace) {
        const int64_t evt = frameStart_ + (machineIsSte(machineType_) ? 68 : 64);
        neost::log::err("[vbl] over=%lld now=%lld\n",
                        static_cast<long long>(sched.now() - evt), static_cast<long long>(sched.now()));
    }
    cpu.raiseVbl();   // interruption trame (niveau 4) — une fois par trame
    // Tic VBL de l'IKBD (horloge interne $1B/$1C et garde initiale). La durée d'une trame en µs
    // se déduit de la géométrie COURANTE (lignes × cycles/ligne) et du quartz en service : l'IKBD a
    // le sien, sa seconde est une seconde réelle, comme ses autres délais (Ikbd.cpp). Diviser par
    // 8 MHz la raccourcissait de 0,27 % au quartz PAL (l'horloge avançait de 3 min 50 s par jour).
    // 19979 µs (50 Hz) / 16656 µs (60 Hz) / 13991 µs (71 Hz mono) à 8 021 248 Hz, au plus proche.
    const int64_t hz = neost::pacing::cpuHzInt();
    ikbd.onVbl((static_cast<int64_t>(lpf_) * cpl_ * 1000000 + hz / 2) / hz);
    ports.onVbl(mfp);   // relâche le bouton Multiface/URC enfoncé pendant la trame
}

// -----------------------------------------------------------------------------
//  Une trame : horloge CONTINUE (les timers MFP la traversent). On exécute le CPU
//  d'événement en événement (carry du dépassement), puis on finit le décodage.
// -----------------------------------------------------------------------------
void Machine::runFrame() {
    if (nf.enabled) {
        if (nf.exiting) return;
        if (nf.reboot == 1) reset();
        else if (nf.reboot == 2) hardReset();
        nf.poll();
    }
    // Sur la coroutine : une instruction garée (blit HOG à cheval sur la fin de
    // trame) y reste vivante entre deux appels ; reprise si c'est le cas.
    if (fiber_) {
        const std::function<void()> body = [this] { runFrameBody_(); };
        fiber_->resume(body);
        // Web (JSPI) : l'instruction garée a été déroulée à sa reprise, après
        // requestParkedAbort — on remet ici ce qu'abortParked_ remet après un abandon
        // synchrone. L'appelant va remplacer l'état (reset, reconfiguration).
        if (fiber_->takeAborted()) {
            blitter.abandonSlice();
            sched.endRun();
            frameInProgress_ = false;
        }
        return;
    }
    runFrameBody_();
}

namespace {
std::atomic<bool>& frameFiberDefaultFlag() {
    static std::atomic<bool> on{true};
    return on;
}
}  // namespace

bool Machine::frameFiberDefault() { return frameFiberDefaultFlag().load(std::memory_order_relaxed); }
void Machine::setFrameFiberDefault(bool on) { frameFiberDefaultFlag().store(on, std::memory_order_relaxed); }

void Machine::setFrameFiber(bool on) {
    if (parkedInInstruction()) return;
    if (on && EmuFiber::supported()) { if (!fiber_) fiber_ = std::make_unique<EmuFiber>(); }
    else fiber_.reset();
}

bool Machine::requestParkedAbort() {
    if (!parkedInInstruction()) return false;
    if (EmuFiber::synchronous()) { abortParked_(); return false; }
    neost::log::err("[fiber] parked instruction abandoned (blitter transfer cut)\n");
    fiber_->requestAbort();
    return true;
}

void Machine::abortParked_() {
    if (!parkedInInstruction()) return;
    neost::log::err("[fiber] parked instruction abandoned (blitter transfer cut)\n");
    fiber_->abort();
    // L'instruction coupée laisse le cœur au milieu d'un cycle : l'appelant (reset,
    // reconfiguration, destruction) remplace cet état. Les gardes RAII du chemin (cœur,
    // ordonnanceur) se sont restaurées au déroulement ; le reste est remis ici — le
    // bloc CPU que runFrame n'a pas clos (endRun), la garde de tranche du blitter.
    // La trame en cours est rouverte par le prochain runFrame.
    blitter.abandonSlice();
    sched.endRun();
    frameInProgress_ = false;
}

void Machine::runFrameBody_() {
    // FIX1 (beam-sync) — ANCRE DE TRAME FIXE = VBL THÉORIQUE. Port de Hatari
    // VBL_ClockCounter = CyclesGlobalClockCounter − PendingCyclesOver ([D] video.c:4964 @ f0736b24) qui
    // RETRANCHE le carry δ du dépassement de la dernière instruction enjambant frameEnd.
    // Au lieu de frameStart_ = sched.now() (qui CAPTE δ et le fait varier trame à trame),
    // on AVANCE frameStart_ de la longueur THÉORIQUE de la trame qui se termine (lpf_*cpl_
    // encore posés par le beginFrame précédent). δ ne vit plus que dans l'horloge CPU
    // (sched.now()) ; la grille d'events (scheduleFrameEvents) ET la datation
    // beamClock_/liveFrameClock_ dérivent toutes de frameStart_ → co-ancrées au théorique,
    // comme Hatari. Supprime le jitter de phase qui faisait sauter l'image (cf. workflow).
    // 1ʳᵉ trame : ancre sur sched.now() (= 0 après reset), comme l'ancien modèle, et NON
    // sur busClockNow() — le cœur a déjà avancé de ~40 cyc (lecture SSP/PC du reset) quand
    // la 1ʳᵉ trame démarre. Ancrer sur busClockNow décalerait la grille faisceau de ces 40
    // cyc → déphasage CPU↔faisceau qui casse les calibrations raster (Enchanted Land noir).
    // L'offset reset est ainsi absorbé dans la 1ʳᵉ trame, comme avant.
    // NEOST_LINELEN : la trame qui se termine était RACCOURCIE du cumul lineCarry_
    // (lignes 224/508) — l'ancre de la trame suivante avance de sa longueur RÉELLE
    // (≙ Hatari : la VBL est posée depuis le dernier HBL, la somme des longueurs
    // de lignes réelles fait la trame). Hors LINELEN, lineCarry_ vaut 0 ici (V2
    // seul le touche, opt-in) → comportement inchangé.
    // Trame RÉSUMABLE (débogueur) : l'ancre + la programmation des événements (le FIX1
    // ci-dessus) sont faites par beginFrame_(), UNIQUEMENT au début d'une trame. Après un
    // breakpoint (frameInProgress_ resté vrai) on SAUTE l'amorce et on REPREND la même
    // trame — pas de ré-ancrage → aucune dérive d'horloge CPU↔vidéo.
    if (!frameInProgress_) beginFrame_();
    // MODÈLE D'EXÉCUTION : BLOC. Le bloc CPU est borné au prochain événement,
    // dispatché à la frontière via runTo, avec préemption si un événement plus proche
    // est planifié en cours de bloc. sync() n'y avance QUE l'horloge.
    //
    // A34 (2026-08-28) : il y en avait DEUX. Le concurrent — « piloté par l'horloge »,
    // modèle `do_cycles` de WinUAE, où sync() dispatchait les événements au fil de
    // l'instruction — vivait derrière NEOST_SYNC_DISPATCH et n'a JAMAIS été validé par
    // les étalons. Supprimé : il deadlockait Enchanted Land (boucle beam-sync jamais
    // servie) sans corriger le jitter qu'il promettait, et la mesure re-prise sur
    // l'arbre du jour le confirme (palier `fast` rouge, blitter_timer 245 px contre 0).
    // Une branche morte-vivante dans la boucle d'exécution coûte plus qu'elle ne garde :
    // elle double le raisonnement de chaque lecteur et n'est exercée par rien.
    //
    // cpu.run() termine son instruction et peut dépasser frameEnd de quelques cycles
    // (carry, comme Hatari) ; la boucle reboucle si nécessaire.
    rolledFrames_ = 0;
    while (sched.now() < frameEnd_ && rolledFrames_ == 0) {
        int64_t next = sched.nextDue();
        // Événement DÉJÀ échu à cette frontière : le servir AVANT l'instruction suivante,
        // comme la boucle CPU d'Hatari (MFP_UpdateIRQ_All + test d'IRQ à la même
        // frontière). Cas concret : l'élection MFP est différée à la fin du lot de
        // dispatch (Mfp::flushIrqUpdate gardé par inDispatch_, hook dispatchEnd) — le
        // MFP_IRQ qu'elle pose « à now » sort APRÈS la boucle de runTo ; ici want valait 0
        // et cpu.run(1) exécutait une instruction de plus avant de le servir. Mesuré sur la
        // chaîne Timer B de Super Hang-On : tic dans un bra.s → exception 4 cyc plus tard
        // qu'Hatari (périodes 508/508 toutes les ~35 lignes). Une seule passe : si un
        // callback reposait un événement à now, on retombe sur une instruction (anti-livelock).
        if (next >= 0 && next <= sched.now()) {
            sched.runTo(sched.now());
            next = sched.nextDue();
            if (next < 0 || next > sched.now()) continue;
        }
        if (next < 0 || next > frameEnd_) next = frameEnd_;
        const int64_t want = next - sched.now();
        sched.beginRun(next);
        const int ran = cpu.run(static_cast<int>(want > 0 ? want : 1));
        sched.endRun();
        sched.runTo(sched.now() + ran);
        if (nf.exiting || nf.reboot || nf.debugger) { lastRunFrames_ = rolledFrames_; return; }
        if (debugBreakHit()) { lastRunFrames_ = rolledFrames_; return; }  // débogueur : rend la main SANS finaliser (résumable)
    }
    // Trame(s) close(s) en cours d'instruction (blit HOG) : la suivante est déjà amorcée
    // et entamée — on rend la main sans la finaliser, le prochain appel la reprend (même
    // mécanique que la reprise après un point d'arrêt).
    if (rolledFrames_ != 0) { lastRunFrames_ = rolledFrames_; return; }
    // Fin de trame atteinte (pas de breakpoint) → on finalise et on rouvre une trame neuve.
    finalizeFrame_();
    frameInProgress_ = false;
    lastRunFrames_ = 1;
}

// Fin de trame atteinte PENDANT une instruction (vol de cycles d'un blit HOG, cf.
// Scheduler::addStolenCycles) : l'horloge est exactement à frameEnd_, ses échéances
// servies. On finalise la trame et on amorce la suivante sur place, comme le feraient
// la fin de runFrame puis le début du suivant — même ancre théorique (beginFrame_),
// même grille d'événements — mais à l'heure, sans attendre la fin de l'instruction.
void Machine::rollFrameInInstruction_() {
    if (!frameInProgress_) return;
    finalizeFrame_();
    if (fiber_ && fiber_->onFiber()) {
        // Coroutine : la trame close est livrée à l'hôte MAINTENANT, l'instruction
        // garée. runFrame rend la main ; l'appel suivant reprend ici, amorce la trame
        // suivante et continue le blit. Une trame par appel, image exacte (aucune ligne
        // de la trame suivante n'est encore rendue). Un abandon (reset, destruction)
        // lève EmuFiber::Abort depuis yield.
        frameInProgress_ = false;
        lastRunFrames_ = 1;
        // Pendant que l'instruction est garée, c'est l'hôte qui tourne : un accès de sa
        // part (débogueur, sonde, transfert) n'est pas un accès du CPU (carte de
        // chaleur, bus error hors instruction). Un abandon (Abort) laisse le garde
        // d'exécution de Cpu68k::run remettre le drapeau.
        const bool cpuTurn = cpu.yieldToHost();
        // Abandonnée, l'instruction se déroule elle aussi sur l'état de SA machine : une
        // autre a pu tourner, ou être détruite, pendant qu'elle était garée.
        try { fiber_->yield(); } catch (...) { cpu.resumeFromHost(cpuTurn); throw; }
        cpu.resumeFromHost(cpuTurn);
        beginFrame_();
        return;
    }
    ++rolledFrames_;
    beginFrame_();
}

// Amorce d'une trame (FIX1 beam-sync, cf. commentaire de runFrame) : ancre frameStart_
// au VBL THÉORIQUE, programme la grille d'événements (qui remet renderLine_=0), fixe
// frameEnd_. Appelée UNE fois par trame (runFrame et stepInstruction, guardés par
// frameInProgress_).
// Longueur d'une seconde du calendrier, en unités du Scheduler. ST, STE, Mega STE, TT :
// trame verrouillée × fréquence (cf. beginFrame_). Falcon : le DS1287 compte sur son propre
// quartz de 32 768 Hz (mc146818::kCrystalHz) et ne voit pas la trame du VIDEL, dont la cadence est arrondie
// au cycle (VGA : 255 au lieu de 254,89) et la fréquence à l'entier : la seconde y valait
// 8 032 500 unités au lieu de 8 021 247, 0,14 % trop lente (relecture du 2026-12-04).
int64_t Machine::rtcSecondCycles_() const {
    if (machineType_ == MachineType::Falcon) return neost::pacing::busHzExact();
    return static_cast<int64_t>(lpf_) * cpl_ * shifter.refreshHz();
}

void Machine::beginFrame_() {
    // Lignes de longueur variable (LINELEN, ou grille du VIDEL de la trame qui finit).
    if (frameStartInit_)
        frameStart_ += static_cast<int64_t>(lpf_) * cpl_ - (lineLenOn_ || shifter.videlGrid() ? lineCarry_ : 0);
    else {
        // Ré-ancrage après un reset : sur la GRILLE de 4 cycles du bus RAM, pas sur
        // l'heure brute. Le CPU s'aligne sur cette grille absolue (Cpu68k::alignRamBus,
        // (horloge + cpuBias) & 3) et la vidéo se date depuis frameStart_ : le modèle
        // suppose donc frameStart_ ≡ 0 (mod 4), ce que garantit le démarrage à froid
        // (horloge à 0). Un reset à chaud — Apply d'une config dans le GUI — arrive en
        // fin de trame, quand l'horloge a dépassé frameEnd_ de la durée d'une instruction :
        // un nombre pair quelconque. À 2 (mod 4), toute la vidéo glissait de 2 cycles
        // contre les accès du CPU. Mesuré le 2026-11-13 : diaporama Spectrum 512, bascule
        // ST → STE (TOS 1.02 FR → 1.62 UK) par reconfigure() + reset() à la trame 500 ou
        // 1000 (horloge ≡ 2 mod 4) → image brouillée ; à 999 ou 1001 (≡ 0) → intacte, comme
        // un démarrage direct en STE et comme Hatari. On arrondit à la grille SUIVANTE :
        // la trame commence au plus 3 cycles plus tard, jamais dans le passé.
        // [D] Hatari src/m68000.c:1422-1429 @ 36a8acf0 décrit le partage CPU/vidéo
        // par groupes de quatre cycles du GSTMCU à 8 MHz.
        // [F] Même grille après chaque reset du ST. À mesurer sur STF en
        // relevant la phase de /AS et de LOAD par rapport au reset.
        const int64_t now = sched.now();
        frameStart_ = now + ((4 - (now & 3)) & 3);
        frameStartInit_ = true;
    }
    static const bool frameDiag = neost::env::get("NEOST_FRAME_DIAG") != nullptr;
    if (frameDiag)
        neost::log::err("[FRM] start=%lld mod4=%d lpf=%d cpl=%d\n",
                        (long long)frameStart_, (int)(frameStart_ & 3), lpf_, cpl_);
    if (bus.crossbar) bus.falconTrace.begin(frameStart_);
    scheduleFrameEvents();
    frameEnd_ = frameStart_ + static_cast<int64_t>(lpf_) * cpl_;
    // L'horloge temps réel compte les secondes en CYCLES : on lui donne la longueur
    // d'une seconde telle que la MACHINE la vit (trame verrouillée × Hz), et non une
    // constante. Sinon le RTC dérive contre la base de temps de tout le reste — et un
    // logiciel qui attend « une seconde » en comptant ses trames (la cartouche Atari
    // Field Service, test L) retombe systématiquement juste AVANT le tic.
    rtc.setSecondCycles(rtcSecondCycles_());
    frameInProgress_ = true;
}

// Finalisation d'une trame : rattrape les événements restants (CPU halté), décode les
// lignes non encore rendues, puis re-rend spec512 si détecté. Idempotence : appelée une
// fois quand frameEnd_ est atteint (ou à la fin d'un pas qui franchit la frontière).
neost::BeamPosition Machine::beamPosition() const {
    neost::BeamPosition b;
    b.frames = framesDone_;
    b.cyclesPerLine = cpl_;
    b.linesPerFrame = lpf_;
    b.firstDisplayLine = dispStart_;
    b.displayLines = disp_;
    b.valid = frameStartInit_ || frameInProgress_ || framesDone_ > 0;
    if (!b.valid || cpl_ <= 0) return b;
    if (machineType_ == MachineType::Tt || machineType_ == MachineType::Falcon) {
        // Ligne commencée de la grille HBL (Falcon : longueurs du VIDEL). Entre deux trames,
        // la suivante n'est pas encore amorcée : le faisceau est à sa ligne 0.
        b.line = frameInProgress_ ? std::min(hblLine_, std::max(0, lpf_ - 1)) : 0;
        return b;
    }
    // Même grille que Shifter::beamPos (horloge vive − début de trame). Hors trame
    // (pause entre deux trames), l'horloge est au début de la suivante.
    int64_t fc = sched.liveNow() - frameStart_;
    if (!frameInProgress_ && fc >= frameCycles()) fc -= frameCycles();
    if (fc < 0) fc = 0;
    const Shifter::Geometry g = shifter.geometry();
    b.hasCycle = true;
    b.line = int(std::min<int64_t>(fc / cpl_, std::max(0, lpf_ - 1)));
    b.cycle = int(fc % cpl_);
    b.deStart = g.lineStartCycle;
    b.deEnd = g.lineEndCycle;
    // Lignes actives décodées (RENDER, fin de Display-Enable) sous la bordure haute.
    if (frameInProgress_ && !shifter.hasNativeFrame())
        b.drawnRows = std::max(0, shifter.activeTop() + renderLine_);
    return b;
}

void Machine::finalizeFrame_() {
    ++framesDone_;   // compteur du débogueur, hors état et hors timing
    if (sched.now() < frameEnd_) sched.syncTo(frameEnd_);
    if (bus.crossbar) {
        // Trame audio du Falcon : contiguë à la précédente, jusqu'à la fin de celle-ci.
        xbar.runTo(sched.now());
        falconAudio_.crossbar = &xbar;
        falconAudio_.t0 = falconAudio_.t1 && falconAudio_.t1 < sched.now() ? falconAudio_.t1
                                                                             : sched.now() - static_cast<int64_t>(lpf_) * cpl_;
        falconAudio_.t1 = sched.now();
    } else if (machineType_ == MachineType::Tt) {
        // Fenêtre audio du TT : sert à la sortie ligne des lecteurs de CD (lineIn).
        ttAudio_.t0 = ttAudio_.t1 && ttAudio_.t1 < sched.now() ? ttAudio_.t1
                                                               : sched.now() - static_cast<int64_t>(lpf_) * cpl_;
        ttAudio_.t1 = sched.now();
    }
    const int h = shifter.rasterLines();          // lignes ACTIVES (≠ buffer overscan)
    while (renderLine_ < h) shifter.renderLine(renderLine_++);
    shifter.finishFrame();
    if (bus.falconTrace.active()) {
        // Pixels produits par l'invité, avant l'autozoom ou la présentation hôte.
        const auto* pixels = shifter.pixels();
        const unsigned width = shifter.width(), height = shifter.height();
        uint32_t hash = 2166136261u;
        for (unsigned i = 0; i < width * height; ++i) hash = (hash ^ pixels[i]) * 16777619u;
        bus.falconTrace.event(neost::FalconTrace::Pixels, neost::FalconTrace::Framebuffer,
                              frameEnd_, (width << 16) | height, hash);
        bus.falconTrace.finish(frameEnd_);
    }
}

// Débogueur : pas-à-pas INSTRUCTION. Avance d'exactement UNE instruction 68000 en gardant
// l'ordonnanceur EN LOCKSTEP (sync() dispatche les événements au cycle pendant cpu.run) —
// pas de finalisation prématurée ni de dérive d'horloge. Si le pas franchit frameEnd_, la
// trame est finalisée ; la prochaine amorcera une trame neuve.
void Machine::stepInstruction(bool honourBreakpoints) {
    // Instruction garée : le pas-à-pas commencerait une AUTRE instruction au milieu de
    // celle-ci. Refusé ; runFrame la termine.
    if (parkedInInstruction()) return;
    if (!frameInProgress_) beginFrame_();
    if (!honourBreakpoints) {
        cpu.clearBreakpointHit();
        cpu.skipBreakpointOnce();   // un pas exécute TOUJOURS l'instruction courante, BP ou non
    }
    // sync() n'avance QUE l'horloge — il faut dispatcher les événements échus ici,
    // comme la boucle de runFrame, sinon le pas-à-pas ne sert JAMAIS HBL/VBL/timers
    // (aucune IRQ) et tout se déverse d'un coup à la finalisation de trame —
    // comportement divergent de l'exécution continue.
    int64_t next = sched.nextDue();
    if (next >= 0 && next <= sched.now()) { sched.runTo(sched.now()); next = sched.nextDue(); }   // échu à la frontière (cf. runFrame)
    if (next < 0 || next > frameEnd_) next = frameEnd_;
    sched.beginRun(next);
    // En STOP sans IRQ livrable, un pas d'un cycle ne faisait qu'un tour d'attente de
    // Moira (2 horloges) : 20 millions de pas couvraient ~200 trames d'EmuTOS au repos
    // (2026-12-04, `--state-test-when` sur Falcon). Le pas va alors jusqu'au prochain
    // événement, par le même saut que runFrame (Cpu68k::run) : même réveil, même date.
    const int64_t want = cpu.sleeping() ? next - sched.now() : 1;
    const int ran = cpu.sleeping() ? cpu.run(static_cast<int>(want > 0 ? want : 1)) : cpu.runOne();
    sched.endRun();
    sched.runTo(sched.now() + ran);
    if (cpu.busClockNow() >= frameEnd_) { finalizeFrame_(); frameInProgress_ = false; }
}

static uint32_t stateCrc32(const uint8_t* p, std::size_t n);   // défini plus bas

// Empreinte de la cartouche montée, pour l'en-tête de save-state. Les 4 octets de
// CART_OLDGEMDOS ($FA0024) sont EXCLUS : GemdosHd::sysInit y écrit l'ancien vecteur GEMDOS
// au boot, si bien qu'un CRC brut comparait le contenu MUTÉ de la sauvegarde à la cartouche
// encore VIERGE de la session qui recharge — tout état pris avec --gemdos devenait
// définitivement irrechargeable, alors même que la v7 sérialise bus.cart pour le corriger.
static uint32_t cartFingerprint(const std::vector<uint8_t>& cart) {
    if (cart.empty()) return 0u;
    std::vector<uint8_t> tmp(cart);
    constexpr std::size_t kOldGemdosOff = GemdosHd::CART_OLDGEMDOS - 0xFA0000u;
    for (std::size_t i = 0; i < 4 && kOldGemdosOff + i < tmp.size(); ++i)
        tmp[kOldGemdosOff + i] = 0;
    return stateCrc32(tmp.data(), tmp.size());
}

// --- Save-states (increment 1) : CPU + RAM + ordonnanceur + état de trame ----------
// Méthode SYMÉTRIQUE (StateArchive gère save ET load) → l'ordre ne peut pas diverger.
// A17 (2026-08-27) : le numéro de version vivait EN DUR à deux endroits (écriture ici,
// contrôle dans loadStateFile) — et ils s'étaient déjà désynchronisés : le message de
// rejet annonçait « writes v16 » alors que le build écrivait v17. Constante unique.
static constexpr uint16_t kStateVersion = 116; // v116 : filtre du casque du Falcon, grande image du VIDEL hors état ; v115 : code de fonction dans l'étiquette du cache de données du 68030 ; v114 : queue d'écriture reportée du 68030, mots lus par le DE du VIDEL ; v113 : veille du disque IDE ; v112 : reste du recouvrement DSP ; v111 : parité reçue et D7 MIDI ; v110 : trame SCI et BREAK en attente ; v109 : FIFO de diagnostic RTL8019AS ; v108 : transfert RTC TT annulé par SET ; v107 : RAM et compteur du HD6301 ; v106 : SCR en vol du MFP ; v105 : préchargement du DMA du STE ; v104 : SCC synchrone bit à bit ; v103 : anti-rebond des manettes en $14 ; v102 : délai de CLI du 6301 ; v101 : SRAM du DSP coupées après RESET ; v100 : verrous VGA de Nova, v99 : écrans fVDI et Nova
// v98 : échéance du front de TAI sur STE et Mega STE
static bool supportedStateVersion(uint16_t version) {
    return version >= 91 && version <= kStateVersion;
}
// Deux bits libres dans les flags de configuration. L'ancien état par défaut
// (WS3 = 0) garde le même format et la même empreinte.
constexpr uint8_t kWakeStateMask = 0xC0;
static uint8_t wakeStateFlags(int ws) { return uint8_t((ws == 3 ? 0 : ws == 4 ? 3 : ws) << 6); }
static int wakeStateFromFlags(uint8_t flags) {
    constexpr int states[] = {3, 1, 2, 4};
    return states[flags >> 6];
}
// v91 : VBL du Falcon au VBB (Machine::vblDone_, VBL du champ déjà donnée).
// v90 : écritures fautives gardées du 68040 (Moira 8668f3d8, WriteBacks) dans la section CPU.
// v89 : ATC du 68040 à ensembles (Moira 6fe85982) : compteurs de remplacement, plus de bit
// d'historique par entrée.
// v88 : Falcon à 68040 générique : processeur et fréquence dans l'octet de configuration,
// taille et contenu de la RAM rapide, MMU et FPU du 68040 dans la section CPU.
// v87 : horloge interne du SSI du DSP56001 (SCKD, prochaine frontière de mot, créneau, broches pilotées par la matrice) ; reset individuel par PCC ; v86 : réception du SSI du DSP56001 échantillonnée au début du mot (RE, Dsp56001::Core::Ssi::rxLatch) ; v85 : drapeaux d'erreur du SSI du DSP56001 (séquences d'effacement de ROE et TUE, créneau en cours désactivé par TSR) ; v84 : diviseur de la source du BRG du SCC (Scc::Chn::brgSourceDiv : /RTxCB du TT = TCCLK, sortie du Timer C du MFP-TT) ; v83 : reste de la conversion FCCLK → bus porté entre événements du FDC du Falcon (Fdc), pas de la sonde du PSG du Falcon sur la grille de CLK2, 250 000 Hz (PsgAdcTap) ; v82 : PCLK du SCC du Falcon à 8 000 000 Hz (source du BRG et diviseurs série sauvés : un état v81 du Falcon au BRG sur PCLK serait refusé) ; v81 : premier mot de la liaison DMA → DSP en handshake à 32 MHz (Crossbar), créneau du SSI désactivé par TSR (Dsp56001), lignes du VIDEL à fenêtre visible, LWD et drapeaux verticaux, registres verticaux de la trame (Videl) ; v80 : grille ligne à ligne du VIDEL (lignes latchées et référence de la trame) ; v79 : lecture audio des lecteurs de CD (statut, position datée, page 0Eh) et tranche de READ CD (CdRom) ; v78 : sonde du PSG pour l'ADC du codec du Falcon (PsgAdcTap), SCI du DSP56001 ; v77 : émission du SSI chargée au début du créneau (Crossbar : frontières de mots, mot émis en attente) ; v76 : lecteurs de CD-ROM (ATAPI de l'IDE du Falcon, cible SCSI du 5380 du TT et du Falcon : identité et état), réglages gardés par SET FEATURES 66h (IDE) ; v75 : DS1287 du Falcon, copie interne arrêtée et heure écrite sous SET (FalconNvram) ; bordures datées du VIDEL et horloge externe, image affichée en pleine trame, tampon ST du Shifter hors de l'état du Falcon ; v74 : balayage du VIDEL en cours de trame (lignes rendues, mode latché, palette datée du DE) ; v73 : champ ID d'une piste .st réécrite (Fdc), disques durs à calque : le calque et sa base dans l'état autonome v4, ceux du TT compris (Acsi::DiskBase) ; v72 : INF virtuel du démarrage automatique (GemdosHd) ; v71 : trame de bus error autoportante du 68030 (complétion seule, fautes imbriquées, RM) ; v70 : cycle de donnée fautif du 68030 (DataCycle) ; v69 : Moira 6, prélecture EDB et registres CPU par champ.
// v68 : historique des mots CPU pour le busdisplay vidéo ; v67 : anti-rebond IKBD $19, liaison ACIA→SCI (trame, BREAK), BREAK reçu par le MFP ; v66 : Shifter::scrollWrites_ ($FF8264/65 en plein DE) ; v65 : RTL8019AS : CLDA, 9346CR, BPAGE, CONFIG0-3 (v64 : empreintes ACSI, NE2000 TSR/RSR/CNTR, GEMDOS ProcPaths::ran, Shifter noscroll ; v63 : 40 handles hôte en 88..127 ; v62 : Fforce par processus, handle détruit ; v61 : processus, attributs, alias 8.3)
static uint32_t stateCrc32(const uint8_t* p, std::size_t n);   // défini plus bas
bool Machine::setTtRamSize(std::size_t bytes) {
    // [B] Atari TT030 Field Service Manual, §2.2.4 : cartes d'Atari de 4 ou 16 Mio.
    // Au-delà : cartes tierces, la TT-RAM continuant à partir de $01000000 dans l'espace de
    // 32 bits ; [D] Hatari src/options.c:1945-1948 @ a03cd7c3 accepte 0 à 1 024 Mio par pas
    // de 4 Mio (--ttram). [F] Taille et pas des cartes tierces réelles non relevés ; aucune
    // ne dépasse ici 1 024 Mio, sous la zone en erreur de bus mesurée à $80000000 (cf. Bus).
    // [B, notice du fabricant] « Storm & Thunder info » (Team Thunderstorm, 2018,
    // archive.org/download/tos306uk/storm%26thunder-info.pdf, sha256 b952ad35…) : deux
    // barrettes EDO de 128 Mio sur la carte Storm, soit 256 Mio de TT-RAM. Elegant Machinery
    // (Evolution, 2019) charge une piste de 24,5 Mio et ne tourne qu'au-delà de 16 Mio
    // (docs/CASE_STUDIES.md § Démos Falcon et TT).
    // Falcon à 68040 générique : même RAM rapide en $01000000 (cf. Bus::wide32). Choix de NeoST pour la taille
    // d'une carte « générique » : la grammaire du TT (pas de 4 Mio, ≤ 1 024 Mio) ; [B] CT60
    // Hardware Guide Rév. 5.2 : 64 à 512 Mio de SDRAM sur une CT60 réelle.
    constexpr std::size_t kMiB = 1024u * 1024u;
    const bool fastRamOk = machineType_ == MachineType::Tt || bus.falconFastRam();
    if (bus.falconDfb1() && bytes != 64 * kMiB && bytes != 128 * kMiB) return false;
    if (!fastRamOk || bytes % (4 * kMiB) != 0 || bytes > 1024 * kMiB)
        return false;
    abortParked_();
    bus.ttRam.assign(bytes, 0);
    return true;
}

bool Machine::setFalconCpu(FalconCpu c, int mhz) {
    if (c != FalconCpu::Mc68030 && machineType_ != MachineType::Falcon) return false;
    const bool supportedClock = c == FalconCpu::Dfb1 ? mhz == 50 : (mhz == 16 || mhz == 32);
    if (!supportedClock) return false;
    abortParked_();
    cpu.setFalconCpu(c, mhz);
    bus.setFalconCpu(c);
    if (bus.falconDfb1() && bus.ttRam.size() != (128u << 20) && bus.ttRam.size() != (64u << 20))
        bus.ttRam.assign(64u << 20, 0);
    if (c == FalconCpu::Mc68030 && machineType_ != MachineType::Tt) bus.ttRam.clear();
    return true;
}

void Machine::serializeState(StateArchive& ar, bool hostFiles) {
    uint32_t magic   = 0x4E535453u;   // 'NSTS'
    uint16_t version = kStateVersion; // v58 : broches vidéo déjà montées ; v57 : Blitter sans fetchSrc_ ; v56 : TBI du mode pulse ; v55 : Moira::stopGraceUntil
                                      // v54 : Ikbd::hostKeys_, StePads::oe_
                                      // v53 : IKBD calé sur la ROM 6301 ($C9/$CA, fenêtre de reset,
                                      //       $18/$19, pause) + Bus::gameCart ($FF9000)
                                      // v52 : Ikbd::mouseOn_ (bit 7 de $C9, rapport $92)
                                      // v51 : ligne du dernier changement de rés. Shifter
                                      //       + intervalles « Shifter arrêté » (rendu noir)
                                      //       + IKBD lastMouseMode_/joysticksEnabled_ ;
                                      //       Mfp::loopback_ retiré (propriété de banc)
                                      //       + DmaEvent.capW (repère du flux son DMA)
                                      // v50 : résolution côté Shifter ($FF8261, res 3)
                                      //       + échantillon IPL différé Moira (CPU3)
                                      // v49 : recouvrement CPU/blitter
                                      // v46 : initialisation du diviseur de l’ACIA clavier
                                      // v45 : cible et position d’une écriture ACSI différée
                                      // v44 : overrun USART MFP en attente de lecture UDR
                                      // v43 : compteur et échéances VBL du Mediach FDC
                                      // v42 : octet MMIO FF8920 du son DMA
                                      // v41 : phases de changement média FDC
                                      // v27 : RDR MIDI et réception USART MFP
                                      // v26 : pipeline émission MIDI TDR/TSR
                                      // v25 : transit CPU→IKBD et FIFO RX SCC
                                      // v24 : cadence série SCC et autosend IKBD
                                      // v23 : monitoring joystick IKBD
                                      // v22 : réponse IKBD et lectures octet blitter ;
                                      // v21 : échéances ACSI/SCC et périodes BRG ;
                                      // v20 : latch STE 336 px, valeur différée et date
                                      // de la dernière écriture $8265 dans Shifter ;
                                      // v19 : + EMPREINTE CRC32 DE LA ROM dans l'en-tête.
                                      // Les 2 octets de version TOS ne distinguaient pas
                                      // deux ROM localisées différentes (tos104us/uk/fr/de/es
                                      // portent toutes $0104, etos192us et etos192fr aussi) :
                                      // un état repris sous une AUTRE ROM de même version
                                      // était accepté, et la RAM restaurée — vecteurs
                                      // d'exception, piles, adresses de retour — pointait
                                      // dans une image différente. La ROM est hors-snapshot
                                      // par construction, donc seule une empreinte peut
                                      // garder l'appariement ;
                                      // v18 : + Scheduler::MIDI_RX (horloge de réception
                                      // de l'ACIA MIDI) — SRC_COUNT passe de 20 à 21,
                                      // donc le tableau due_ sérialisé change de taille ;
                                      // v17 : Rtc::mode_ bit3 = TIMER EN désormais HONORÉ
                                      // (un état v16 pouvait porter mode_=0, qui fige
                                      // maintenant le compteur) ;
                                      // v16 : + PortDevices (clés joystick/série, DAC, bouton) ;
                                      // v15 : + clé Notator dans CartridgeKey ;
                                      // v14 : + CartridgeKey (clé Steinberg /ROM3) ;
                                      // v13 : FujiNet RETIRÉ (matériel inexistant sur ST) —
                                      // FujiDevice, Acsi::fujiPending_ et le bit de drapeau
                                      // disparaissent, les bits suivants se décalent ;
                                      // v12 : + UltraSatan + Isp1160 (NetUSBee) + Acsi::
                                      // usatanPending_ ;
                                      // v11 : + Mfp::timerDueSub_ (phase MFP ×256) ;
                                      // v9 : + lineScrollSnap_ (scroll fin STE par
                                      // ligne, renderGlueFrame per-line) ; v8 : empreinte
                                      // cartouche INSENSIBLE aux octets mutés par le HD GEMDOS
                                      // + CTS/DCD actives au repos ; v7 : + empreinte GEMDOS/
                                      // cartouche et cart sérialisée ; v6 : + commitAnchor_
    ar(magic); ar(version);
    // Empreinte de configuration : un état n'est rechargeable QUE dans la même
    // config (loadState la vérifie AVANT de restaurer — sinon machine hybride :
    // bus.machine restauré mais machineType_/ROM de la session → timings/MMIO
    // incohérents). Sérialisée aussi ici pour rester dans le flux symétrique.
    uint8_t  mt    = static_cast<uint8_t>(machineType_);
    uint32_t ramSz = static_cast<uint32_t>(bus.ram.size());
    uint16_t tosV  = bus.tosVersion;
    ar(mt); ar(ramSz); ar(tosV);
    // Deux composantes d'empreinte ajoutées en v7, toutes deux nées d'un état ACCEPTÉ
    // à tort qui produisait une machine incohérente :
    //  · bit0 = HD GEMDOS actif. L'état invité est sérialisé depuis v48, mais
    //    le montage et la cartouche doivent toujours correspondre à la session.
    //  · empreinte de la cartouche : le port $FA0000 n'est peuplé que si une cartouche
    //    est montée, et la RAM restaurée peut y pointer.
    //  · bit1 = EtherNEC attaché (v13, ex-bit2). Le pointeur bus.ne2000 est réétabli
    //    par enableEtherNec avant un load, pas par la sérialisation.
    //  · bit2 = UltraSatan attaché, bit3 = NetUSBee (ISP1160) attaché (v13, ex-bit3/4) :
    //    mêmes raisons — pointeurs bus/ACSI réétablis par enable*, pas par la
    //    sérialisation.
    uint8_t flags = uint8_t((gemdos.active() ? 1u : 0u)
                            | (ne2000.enabled() ? 2u : 0u) | (usatanOn_ ? 4u : 0u)
                            | (isp1160.enabled() ? 8u : 0u)
                            | (dongle.attached() ? 16u : 0u)     // clé Cubase (v14)
                            | (fdc.acsiAnyImage() ? 32u : 0u)    // image(s) ACSI (v64)
                            | wakeStateFlags(shifter.wakestate()));
    // Au chargement, ar() écrase les deux empreintes par celles du fichier (déjà
    // confrontées par stateHeaderOk) : les calculer ne servait à rien.
    uint32_t cartFp = ar.loading() ? 0u : cartFingerprint(bus.cart);
    // Empreinte de l'IMAGE ROM elle-même. `tosV` ci-dessus ne porte que les 2 octets de
    // version lus à l'offset 2 : il ne sépare pas deux ROM de même version, alors que la
    // ROM est précisément le composant que le state NE contient PAS.
    uint32_t romFp = ar.loading() || bus.rom.empty() ? 0u : stateCrc32(bus.rom.data(), bus.rom.size());
    ar(flags); ar(cartFp); ar(romFp);
    // v60 — configuration de SESSION que l'état écrasait en silence : modèle de clé
    // (le bit 16 de `flags` ne disait que « branchée »), périphérique de chaque port,
    // option FDC rapide. Charger un état Cubase 2 + ProSound dans une session Notator
    // était accepté et changeait la clé, le port imprimante et le DAC du YM. Comme pour
    // les autres composantes, l'écart est REFUSÉ par stateHeaderOk.
    uint8_t sessionCfg[kSessionCfgSize];
    sessionConfig(sessionCfg);
    for (uint8_t& b : sessionCfg) ar(b);
    // v64 — empreinte de l'image ACSI de chaque cible (chemin + taille, 0 = vide). La
    // config des cibles n'est pas dans le flux (Acsi::serialize : « même config
    // requise »), mais rien ne la VÉRIFIAIT : un état pris avec --acsi img se rechargeait
    // sans disque dur, ou sur une autre image, et le TOS restauré lisait des
    // partitions, une FAT en cache et des secteurs qui n'étaient plus les siens.
    // Refusé par stateHeaderOk, comme l'USB refuse un autre média (UsbDevice::serialize).
    uint32_t acsiFp[kAcsiTargets];
    acsiFingerprints(acsiFp);
    for (uint32_t& v : acsiFp) ar(v);
    // CRC32 du payload (tout ce qui suit ce champ) : écrit par saveState (patch à
    // l'offset fixe 13), vérifié par loadState AVANT toute restauration. Dans le
    // flux symétrique il vaut 0 — seul le patch post-sérialisation le remplit.
    uint32_t crcField = 0;
    ar(crcField);
    // Le format TT ajoute sa configuration après l’en-tête commun (couvert par CRC).
    if (machineType_ == MachineType::Tt) {
        uint32_t fastRam = static_cast<uint32_t>(bus.ttRam.size());
        ar(fastRam);
        ar.check(fastRam == bus.ttRam.size(), "TT-RAM size mismatch");
        uint8_t hdFloppy = bus.ttHdFloppy();
        ar(hdFloppy);
        ar.check(hdFloppy == bus.ttHdFloppy(), "TT floppy drive density mismatch");
        if (!ar.blank()) bus.ttScsi.serializeIdentity(ar);
    }
    // Le format Falcon fait de même (lot K) : moniteur branché (straps M1:M0 de $FF8006,
    // relus par TOS), coprocesseur, puis l'identité des disques IDE et SCSI. Un écart est
    // refusé par stateHeaderOk avant toute restauration ; la machine vierge d'une session
    // perdue (blankSaver) n'a pas de média, d'où le saut de l'identité.
    if (machineType_ == MachineType::Falcon) {
        const uint8_t monitorNow = uint8_t(bus.falconMonitorType());
        uint8_t monitor = monitorNow;
        ar(monitor);
        ar.check(monitor == monitorNow, "Falcon monitor mismatch");
        const uint8_t cpuNow = falconCpuConfig_();
        uint8_t cpuConfig = cpuNow;
        ar(cpuConfig);
        ar.check(cpuConfig == cpuNow, "Falcon processor configuration mismatch");
        // Falcon à 68040 générique : taille de la RAM rapide (absente du format du 68030).
        if (bus.falconFastRam()) {
            uint32_t fastRam = static_cast<uint32_t>(bus.ttRam.size());
            ar(fastRam);
            ar.check(fastRam == bus.ttRam.size(), "Falcon fast RAM size mismatch");
        }
        if (!ar.blank()) {
            ide.serializeIdentity(ar);
            bus.ttScsi.serializeIdentity(ar, Ncr5380::kFalconLabels);
        }
    }
    if (ar.loading()) machineType_ = static_cast<MachineType>(mt);
    // Config banques RAM du GLUE ($FF8001) : lue en LIVE par mmuTranslate à chaque
    // accès RAM — sans elle, l'aliasing MMU d'une session différente relirait la
    // RAM restaurée de travers.
    ar(glue.memConfig_);
    // État de trame / géométrie (recalculable depuis les puces, mais on le fige pour un
    // save/load à une frontière de trame — les puces suivront à l'increment 2).
    ar(frameStart_); ar(frameStartInit_); ar(frameEnd_); ar(frameInProgress_);
    ar(renderLine_); ar(tbLine_); ar(hblLine_);
    // v2_ et lineLenOn_ sont de la configuration du PROCESSUS (NEOST_V2, NEOST_LINELEN,
    // tools/env_locks.json) : le fichier n'a pas autorité, comme pour iplDelay4/2. Les
    // restaurer faisait qu'un A/B parti d'un état comparait la même chose des deux côtés.
    // Les octets restent dans le format ; au chargement on les jette.
    ar(lineCarry_); ar(v2ShortLine_);
    ar(vblDone_);   // v91 : VBL du Falcon donnée au VBB (cf. scheduleFrameEvents)
    { bool fileV2 = v2_; ar(fileV2); }
    { bool fileLineLen = lineLenOn_; ar(fileLineLen); }
    ar(curLineLen_);
    ar(cpl_); ar(lpf_); ar(disp_); ar(deEnd_); ar(dispStart_);
    ar(tbiLine_); ar(tbiNextHigh_);
    // ⚠ INVARIANTS DE GÉOMÉTRIE ET D'HORLOGE. runFrame boucle sur
    // `while (cpu.busClockNow() < frameEnd)` et finalizeFrame_ fait `sched.syncTo(frameEnd_)` :
    // une horloge maître incohérente rend ces boucles NON BORNÉES — gel définitif à 100 %
    // de CPU, terminable au seul SIGKILL (reproduit avec frameStart_, lineCarry_ ou
    // Scheduler::now_ forgés). Aucun `ar.check` ne couvrait cette section.
    // Bornes larges à dessein : elles ne visent que l'absurde, pas la validation fine.
    ar.check(cpl_ > 0 && cpl_ <= 4096 && lpf_ > 0 && lpf_ <= 4096);
    // ar.check n'interrompt pas l'évaluation : un champ forgé, déjà rejeté, faisait
    // ensuite déborder les bornes calculées à partir de lui (`2 * lpf_`,
    // `8 * lpf_ * cpl_`, `frameEnd_ - now` — débordements signés relevés par UBSan,
    // fuzz du 2026-11-16). Les bornes se calculent donc sur des copies ramenées dans
    // leur domaine valide ; chaque champ garde son propre contrôle, si bien qu'une
    // copie bornée ne fait jamais passer une valeur hors domaine.
    constexpr int64_t kClockMax = int64_t(1) << 61;
    const int64_t lpfB = std::clamp<int64_t>(lpf_, 1, 4096);
    const int64_t cplB = std::clamp<int64_t>(cpl_, 1, 4096);
    ar.check(frameStart_ <= kClockMax && frameEnd_ <= kClockMax,
             "Machine::frameStart_/frameEnd_ hors bornes");
    const int64_t frameStartB = std::clamp<int64_t>(frameStart_, 0, kClockMax);
    const int64_t frameEndB   = std::clamp<int64_t>(frameEnd_,   0, kClockMax);
    // Bornées EN HAUT aussi : ces trois compteurs de ligne servent de cible aux
    // boucles de rattrapage du Shifter (« while (vc_.lineY < y) endVideoLine(); »
    // dans commitScanline/videoCounter). Un hblLine_ forgé à ~2³¹ les rend
    // interminables — gel à 100 % de CPU, comme frameStart_/lineCarry_ ci-dessus.
    // Falcon : un changement de mode peut finir la trame en cours (lpf_, suivi en direct) avant la
    // dernière ligne de l'image ; finalizeFrame_ rend alors toutes ses lignes, et renderLine_ vaut
    // disp_. Refusé à tort, cet état manquait au retour arrière (Yepyha, Lost Blubb, Plasma).
    const int64_t shownB = machineType_ == MachineType::Falcon ? 4096 : 2 * lpfB;
    ar.check(renderLine_ >= 0 && tbLine_ >= 0 && hblLine_ >= 0
             && renderLine_ <= (machineType_ == MachineType::Falcon ? std::max(lpf_, disp_) : lpf_)
             && tbLine_ <= lpf_ && hblLine_ <= lpf_,
             "Machine::renderLine_/tbLine_/hblLine_ hors [0,lpf_]");
    // deEnd_ suit cpl_ (≤ 4096) : une ligne du VIDEL valide (Videl::timing) finit son DE
    // jusqu'à cpl − 1 ; l'ancienne borne de 1 024 refusait de sauver ces modes.
    // Bornes HAUTES aussi : un dispStart_ forgé à ~2³¹ fait déborder
    // « dispStart_ + renderLine_ » (signé, indéfini) et planifie RENDER dans le passé.
    ar.check(disp_ >= 0 && deEnd_ >= 0 && dispStart_ >= 0
             && disp_ <= shownB && dispStart_ <= shownB && deEnd_ <= 4096,
             "Machine::disp_/dispStart_/deEnd_ hors bornes");
    // Falcon : une ligne de la grille du VIDEL (Videl::startLine) peut durer jusqu'à 4 096
    // cycles quelle que soit la ligne de la trame.
    const int64_t lineB = machineType_ == MachineType::Falcon ? std::max<int64_t>(cplB, 4096) : cplB;
    ar.check(frameStart_ >= 0 && frameEnd_ >= frameStart_
             && frameEndB - frameStartB <= 8 * lpfB * lineB);
    ar.check(lineCarry_ >= -lpfB * lineB && lineCarry_ <= lpfB * lineB);
    // curLineLen_ = longueur réelle en CYCLES de la ligne HBL courante (224..512 ;
    // peut dépasser cpl_ en overscan → lineCarry_ négatif). Consommé une fois par
    // advanceLine (lineCarry_ += cpl_ - curLineLen_, Machine.cpp:422) : forgé absurde
    // (~±2³¹), il désancre lineCarry_ APRÈS le check ci-dessus → planification HBL
    // aberrante. Borné comme cpl_/lpf_ (jamais atteint par une valeur réelle).
    ar.check(curLineLen_ > 0 && curLineLen_ <= 4096, "Machine::curLineLen_ hors ]0,4096]");
    // Composants. Ordre quelconque mais IDENTIQUE save/load (même méthode). Le SCC
    // (Mega STE) et l'état de commande ACSI (dans `fdc`) sont sérialisés ; seul le
    // CONTENU des images disque/disque dur reste hors-snapshot (il vit dans les
    // fichiers hôtes, `writeBack` les persiste au fil de l'eau).
    // NEOST_STATE_MAP=1 : trace l'offset de début de chaque composant (diagnostic
    // des divergences du test de déterminisme — l'offset fautif → la puce fautive).
    static const bool stateMap = neost::env::get("NEOST_STATE_MAP") != nullptr;
    const bool mapDbg = !ar.loading() && stateMap;
    auto mapAt = [&](const char* who, size_t off) {
        if (stateProbe) stateProbe(ar, who);
        if (mapDbg) neost::log::err("[state-map] %-8s @ %zu\n", who, off);
    };
    bus.serialize(ar);      mapAt("cpu",     ar.saveSize());
    if (!ar.loading()) cpuSectionBegin_ = ar.saveSize();
    cpu.serialize(ar, version >= 92, version >= 102, version >= 112, version >= 114, version >= 115); mapAt("sched",   ar.saveSize());
    if (!ar.loading()) cpuSectionEnd_ = ar.saveSize();
    sched.serialize(ar, machineType_ == MachineType::Falcon ? Scheduler::StateSources::Falcon
                        : machineType_ == MachineType::Tt ? Scheduler::StateSources::Tt
                                                          : Scheduler::StateSources::St);
    mapAt("shifter", ar.saveSize());
    // ⚠ ANCRAGE ABSOLU de la fenêtre de trame sur l'horloge maître — impossible plus
    // haut, `sched` n'étant restauré qu'ICI. Les gardes ci-dessus ne contraignent que
    // l'ÉCART entre frameStart_ et frameEnd_ : un couple décalé DE FAÇON COHÉRENTE
    // (les deux à 2^58, écart intact) les passait toutes, et `runFrame` bouclait
    // ensuite sur `while (busClockNow() < frameEnd)` pendant 2^58 cycles — le gel à
    // 100 % de CPU que le commentaire d'en haut annonce fermer, et qu'il ne fermait
    // que pour un champ bougé SEUL. `frameStart_ >= 0` n'avait aucune borne HAUTE.
    // Slack LARGE (64 trames, ~10 M cycles) : on ne vise que l'absurde. À 8 trames, un
    // blit en mode hog de ~4 M cycles (2 Mo remplis sur STE) laissait sched.now() en
    // avance sur la fenêtre de trame et tout état pris alors était refusé à tort.
    {
        const int64_t slack = 64 * lpfB * lineB;
        // sched.now() et l'horloge CPU ont leurs propres contrôles ; bornées ici pour
        // que les différences ci-dessous ne débordent pas (cf. lpfB plus haut).
        const int64_t now = std::clamp<int64_t>(sched.now(), -kClockMax, kClockMax);
        ar.check(frameEndB - now <= slack && now - frameStartB <= slack,
                 "Machine::frameStart_/frameEnd_ désancrés de l'horloge maître");
        // Même ancrage pour l'horloge du 68000 (Moira::clock + cpuBias), que rien ne
        // liait à l'ordonnanceur : décalée de 2^40 dans un état forgé, le premier IACK
        // y faisait sauter sched.now() et la machine restait gelée sans erreur.
        const int64_t cpuNowRaw = cpu.busClockOfInstance();   // pas g_cur : autre Machine active possible
        ar.check(cpuNowRaw >= -kClockMax && cpuNowRaw <= kClockMax,
                 "Cpu68k : horloge du CPU hors bornes");
        const int64_t cpuNow = std::clamp<int64_t>(cpuNowRaw, -kClockMax, kClockMax);
        ar.check(cpuNow - now <= slack && now - cpuNow <= slack,
                 "Cpu68k : horloge du CPU désancrée de l'horloge maître");
    }
    shifter.serialize(ar);
    if (version >= 94) shifter.serializeCounterWrites(ar);
    if (version >= 95) shifter.serializePixelModel(ar);
    mapAt("mfp",     ar.saveSize());
    mfp.serialize(ar, version >= 106);
    if (machineType_ == MachineType::Tt) {
        mfpTt.serialize(ar, version >= 106);
        bus.ttRtc().serialize(ar, version >= 108);
    }
    mapAt("psg", ar.saveSize());
    psg.serialize(ar);
    psg.serializePortBDac(ar, version >= 97);
    mapAt("dmasnd", ar.saveSize());
    dmasnd.serialize(ar, version >= 98 || machineType_ == MachineType::Tt);
    mapAt("blitter", ar.saveSize());
    blitter.serialize(ar);  mapAt("ikbd",    ar.saveSize());
    ikbd.serialize(ar, version >= 96, version >= 102, version >= 103, version >= 107); mapAt("midi",    ar.saveSize());
    midi.serialize(ar, version >= 111);     mapAt("rtc",     ar.saveSize());
    rtc.serialize(ar);      mapAt("fdc",     ar.saveSize());
    fdc.serialize(ar, machineType_ == MachineType::Tt, version >= 105);
    mapAt("scc", ar.saveSize());   // inclut l'ACSI
    scc.serialize(ar, version >= 104);                          // SCC Z85C30
    if (ar.loading() && version < 101) scc.alignModemInputs();  // CTS sans appareil (cf. Scc::getCTS)
    if (machineType_ == MachineType::Tt) bus.ttScsi.serialize(ar);
    if (machineType_ == MachineType::Falcon) {
        // Sections du Falcon, dans cet ordre (lot K) : « falcon-dsp », « falcon-bus »
        // ($FF8007, DS1287, VIDEL et la trame du VIDEL côté Shifter), « crossbar »,
        // « falcon-ide », « falcon-scsi ». Les échéances DSP, XBAR, IDE et SCSI_F sont dans
        // « sched ». L'adresse et le compteur du DMA du SCSI sont dans « fdc ».
        mapAt("falcon-dsp", ar.saveSize());
        ar(dspEpoch_);
        dsp.serialize(ar, version >= 101, version >= 110);
        // Horloge du DSP : un repère forgé loin dans le passé ferait exécuter des milliards
        // d'instructions au premier rattrapage. Le retard légitime tient en une trame
        // (rattrapage à la VBL) ; deux secondes de DSP bornent l'absurde seulement.
        if (ar.loading()) {
            const int64_t now = std::clamp<int64_t>(sched.now(), 0, kClockMax);
            ar.check(dspEpoch_ >= 0 && dspEpoch_ <= now, "DSP clock origin out of range");
            const uint64_t due = dspCycleAt(now), ran = dsp.cycles();
            ar.check(due <= ran || due - ran <= (uint64_t(1) << 26), "DSP clock lags too far behind");
            // En avance : le DSP ne dépasse sa date que d'une instruction ou d'une tranche ;
            // un compteur forgé très en avance le figerait jusqu'à ce que le temps le rejoigne.
            ar.check(ran <= due || ran - due <= (uint64_t(1) << 20), "DSP clock runs too far ahead");
        }
        mapAt("falcon-bus", ar.saveSize());
        bus.serializeFalcon(ar, version >= 114);
        shifter.serializeVidelFrame(ar, version >= 93);
        mapAt("crossbar", ar.saveSize());
        xbar.serialize(ar, version >= 116);
        // Horloge du Crossbar : comme celle du DSP, un now_ forgé loin derrière (avec ses
        // repères, que Crossbar::serialize ne borne que par rapport à lui) faisait servir
        // des millions de créneaux au premier accès. Contrôlé seulement quand un domaine
        // tourne : au repos, now_ ne sert à rien et peut dater.
        if (ar.loading() && xbar.clocking()) {
            const int64_t now = std::clamp<int64_t>(sched.now(), 0, kClockMax);
            ar.check(xbar.now() <= now + 65536 && now - xbar.now() <= (int64_t(1) << 27),
                     "Crossbar clock lags too far behind");
        }
        psgTap_.serialize(ar);            // v78 : PSG daté de l'ADC du codec
        mapAt("falcon-ide", ar.saveSize());
        ide.serialize(ar, version >= 113);
        // Le 5380 et le protocole ; l'identité des disques est dans l'en-tête.
        mapAt("falcon-scsi", ar.saveSize());
        bus.ttScsi.serializeFalcon(ar);
        if (ar.loading()) {
            // Niveaux des broches GPIP7 (SNDINT) et GPIP5 (IDE, SCSI ; le FDC
            // est dans l'état du MFP) re-dérivés des puces, au DERNIER niveau qu'elles ont
            // signalé, et posés sans front (cf. Mfp::restoreFalconLines). TAI suit SOUNDINT
            // dans l'état du MFP. L'IPL est dans l'état du CPU : les broches valant ce
            // qu'elles valaient à la sauvegarde, il n'y a rien à recalculer.
            mfp.restoreFalconLines(xbar.sndint(), ide.intrqSignalled(), bus.ttScsi.irq());
            // Fenêtre audio (hors état) : la trame suivante part de l'instant repris.
            falconAudio_.t1 = sched.now();
        }
    }
    if (ar.loading()) ttAudio_.t1 = sched.now();      // fenêtre audio du TT (hors état)
    mapAt("ne2000", ar.saveSize());
    ne2000.serialize(ar, version >= 109);   mapAt("usatan",  ar.saveSize());   // NE2000/EtherNEC (v10)
    usatan.serialize(ar);   mapAt("isp1160", ar.saveSize());   // UltraSatan (v12)
    isp1160.serialize(ar);
    ar.arr(keyRoute_);                       // v59 : les BREAK suivent leur MAKE après hotplug
    if (ar.loading()) for (uint8_t route : keyRoute_) ar.check(route <= 2, "USB keyboard routing");
    mapAt("dongle", ar.saveSize());
    dongle.serialize(ar);   mapAt("ports",   ar.saveSize());   // clé cartouche (v14/v15)
    if (machineType_ == MachineType::Tt || machineType_ == MachineType::MegaSte) {
        if (version >= 99) bus.serializeNova(ar, version >= 100);
        else if (ar.loading()) bus.resetNova();
    }
    if (version >= 99) nf.serializeDisplay(ar);
    else if (ar.loading()) ar.check(!nf.hasVdi(), "Legacy state without virtual display");
    ports.serialize(ar);    mapAt("gemdos",  ar.saveSize());   // périphériques des ports (v16)
    if (ar.loading()) {
        // tbScheduledAt_ n'est pas dans le flux : chaque schedule(TIMER_B) lui est
        // apparié, donc il se re-dérive de l'échéance restaurée. Le laisser à la
        // valeur de la SESSION COURANTE faussait le test « tbScheduledAt_ < target »
        // d'onTimerB après chargement d'un état pris en cours de trame (tic Timer B
        // parti à la mauvaise position → une ligne raster décalée).
        const int64_t rem = sched.rawCyclesUntil(Scheduler::TIMER_B);
        tbScheduledAt_ = (rem == INT64_MIN) ? 0 : sched.liveNow() + rem;
        bus.refreshUds();   // la clé noire a pu (dé)verrouiller son choix
        applyAudioPath();   // propriété du modèle : un état TT d'avant le 2026-12-03 portait celle du ST
        portsApply(/*fromLoad=*/true);   // re-câble hooks/DAC SANS toucher aux lignes GPIP restaurées
    }
    // Toujours EN DERNIER : réouvertures préparées sans toucher aux handles
    // courants, puis commit uniquement si tout le flux précédent est valide.
    // Le rollback machine garde les handles vivants (aucun commit en échec).
    if (hostFiles) gemdos.serialize(ar);
    mapAt("fin", ar.saveSize());
}

// En-tête d'un .state v64 : magic(4) version(2) machine(1) ram(4) tos(2) flags(1)
// cartFp(4) romFp(4) sessionCfg(8) acsiFp(8×4) crc32(4) — le CRC du payload reste le
// DERNIER champ de l'en-tête. (v60 à v63 : sans acsiFp ; v19 à v59 : sans sessionCfg.)
static constexpr std::size_t kStateCfgOffset   = 22;
static constexpr std::size_t kStateAcsiOffset  = kStateCfgOffset + Machine::kSessionCfgSize;
static constexpr std::size_t kStateCrcOffset   = kStateAcsiOffset + 4 * Machine::kAcsiTargets;
static_assert(Machine::kStateHeaderSize == kStateCrcOffset + 4);

// CRC32 (IEEE, réflexe) du payload : détecte un fichier corrompu de la bonne longueur
// AVANT de muter la machine — la seule troncature était couverte. Historique du coût :
// bit à bit d'origine (21,6 ms par restauration d'un état de 1,4 Mo), puis table octet
// par octet (~80 % d'un save comme d'un load en 2026-11 : 6,3 et 7,6 ms pour 1,87 Mo),
// puis util/Crc32 (instruction CRC32 d'ARMv8, sinon découpage par 8 octets). Valeurs
// produites IDENTIQUES à chaque étape — même polynôme, même initialisation, même
// inversion finale : le format de fichier ne bouge pas et les états déjà écrits restent
// lisibles (gardé par neost-selftest, qui confronte les trois chemins).
static uint32_t stateCrc32(const uint8_t* p, std::size_t n) {
    return neost::crc32(p, n);
}

// Le tableau Line-A du bureau : la base unique de la RAM qui le porte, 0 sinon. Une
// fonction de la RAM seule, relue à chaque appel. Un cache de la base trouvée (avant le
// 2026-12-03) faisait dépendre la réponse de l'histoire de la session : base en cache
// encore valide, un second tableau apparu ailleurs ne rendait pas la réponse ambiguë,
// alors qu'une recherche fraîche (après une reprise d'état, qui vidait le cache) la
// refusait. Deux reprises du même état divergeaient (pointeur tactile du cœur libretro,
// repli de TOS). Recherche rapide : les deux premiers mots (maxima X/Y) se cherchent en
// octets bruts là où le MMU traduit à l'identité, puis `valid` décide de chaque candidat.
uint32_t Machine::desktopLineABase_(int width, int height) const {
    auto valid = [&](uint32_t base) {
        if (base < 692 || base > bus.ram.size() - 4 || (base & 1)
            || bus.peek16(base - 692) != width - 1 || bus.peek16(base - 690) != height - 1)
            return false;
        // Le VIDEL peut afficher plusieurs profondeurs pour une même résolution.
        // Lire VPLANES et vérifier les deux copies du nombre d’octets par ligne.
        const unsigned planes = bus.peek16(base);
        const unsigned stPlanes = width == 320 ? 4u : height == 400 ? 1u : 2u;
        const bool validPlanes = machineHas68030(machineType_)
            ? (planes == 1 || planes == 2 || planes == 4 || planes == 8 || planes == 16)
            : planes == stPlanes;
        return validPlanes
            && bus.peek16(base - 12) == width && bus.peek16(base - 4) == height
            && bus.peek16(base + 2) == width * planes / 8
            && bus.peek16(base - 2) == width * planes / 8;
    };
    const std::size_t ramSize = bus.ram.size();
    if (ramSize < 696 || width < 1 || height < 1) return 0;
    uint32_t found = 0;
    bool ambiguous = false;
    auto consider = [&](uint32_t base) {
        if (!valid(base)) return;
        if (found) ambiguous = true;
        found = base;
    };
    // L = base - 692, l'adresse des maxima ; bases paires de 692 à ramSize - 4.
    const uint32_t lastL = uint32_t(ramSize - 696) & ~1u;
    // Bande lue en octets bruts : peek8 y rend ram[L] (MMU à l'identité, hors des huit
    // octets des vecteurs reset que peek8 lit dans la ROM).
    const uint32_t limit = uint32_t(std::min<std::size_t>(bus.mmuFastLimitNow(), ramSize));
    const uint32_t rawBegin = 8, rawEnd = limit >= 4 ? std::min(limit - 4, lastL) & ~1u : 0;   // L inclus
    for (uint32_t L = 0; L <= lastL && !ambiguous; L += 2) {
        if (L >= rawBegin && L <= rawEnd) {
            const uint8_t pat[4] = {uint8_t((width - 1) >> 8), uint8_t(width - 1),
                                    uint8_t((height - 1) >> 8), uint8_t(height - 1)};
            const uint8_t* ram = bus.ram.data();
            const uint8_t* end = ram + rawEnd + 4;
            const std::boyer_moore_horspool_searcher searcher(pat, pat + 4);
            for (const uint8_t* p = ram + L; !ambiguous;) {
                p = std::search(p, end, searcher);
                if (p == end) break;
                if (((p - ram) & 1) == 0) consider(uint32_t(p - ram) + 692);
                ++p;
            }
            L = rawEnd;   // le pas suivant reprend après la bande
            continue;
        }
        consider(L + 692);
    }
    return ambiguous ? 0 : found;
}

// Line-A ABI : DEV_TAB=-692, GCURX/Y=-602/-600, MOUSE_BT=-596.
// Primaire : EmuTOS bios/lineavars.S et vdi/vdi_asm.S. Lecture seule : les
// mouvements passent toujours par l'IKBD et le pilote souris du TOS.
bool Machine::desktopMouse_(uint32_t& base, int& x, int& y, int& width, int& height) const {
    // Le bureau intégré peut ne jamais exécuter A000. Repérer le tableau ABI
    // complet, sans adresse propre à un TOS ni injection d'instructions.
    // Aucun résultat ambigu n'est accepté.
    width = shifter.activeWidth(); height = shifter.activeHeight();
    base = desktopLineABase_(width, height);
    if (!base) return false;
    x = bus.peek16(base - 602); y = bus.peek16(base - 600);
    width = int(bus.peek16(base - 692)) + 1;
    height = int(bus.peek16(base - 690)) + 1;
    return width == shifter.activeWidth() && height == shifter.activeHeight()
        && x < width && y < height;
}

bool Machine::desktopMousePosition(int& x, int& y, int& width, int& height) const {
    uint32_t base;
    return desktopMouse_(base, x, y, width, height);
}

bool Machine::desktopMouseMove(int x, int y, bool left, bool right) {
    int currentX, currentY, width, height;
    uint32_t base;
    if (!desktopMouse_(base, currentX, currentY, width, height) || !ikbd.desktopMouseReady()) return false;
    x = std::clamp(x, 0, width - 1); y = std::clamp(y, 0, height - 1);
    const int buttons = bus.peek16(base - 596) & 3;
    if (x != currentX || y != currentY) {
        // Un seul paquet à la fois, puis retour du pilote avant la correction
        // suivante : ni dérive à la réentrée ni accumulation pendant une pause.
        mouseEvent(std::clamp(x - currentX, -127, 127),
                        std::clamp(y - currentY, -127, 127), buttons & 1, buttons & 2);
        return false; // les clics attendent que le curseur ait atteint leur position
    }
    if (buttons != ((left ? 1 : 0) | (right ? 2 : 0))) mouseEvent(0, 0, left, right);
    return true;
}

// Adaptateur joystick du port parallèle (cf. Machine::setParallelJoysticks).
// [D] Hatari src/psg.c PSG_Get_DataRegister @ 36a8acf0 : directions actives basses,
//     joueur 3 sur le quartet haut du port B, joueur 4 sur le quartet bas, feu du
//     joueur 4 sur le bit 5 (STROBE) du port A.
// Écart voulu avec Hatari : il réécrit PSGRegisters[] puis rend le verrou de lecture
// pris à la SÉLECTION du registre, si bien que la lecture voit l'état de la lecture
// précédente. Ici la lecture rend les lignes du moment.
// [B] YM2149 (Yamaha, 1992, extern/datasheets/YM2149_199209.pdf) § (3) p. 6 : le bit 7
//     de R7 à 0 met le port B en entrée ; seules ses lignes sont alors celles des joysticks.
// [F] Le port A reste en sortie sur le ST : que relit le YM d'une sortie tirée à 0 de
//     l'extérieur ? Hatari rend la ligne. Tranché par : une lecture de R14 sur un vrai
//     ST, STROBE à 1 et la ligne tirée à la masse.
void Machine::parallelPortRead(uint8_t reg, uint8_t& v) const {
    if (!parJoyAttached_) return;
    if (reg == 15 && !(psg.regs_[7] & 0x80))
        v = uint8_t(((~parJoy_[0] & 0x0F) << 4) | (~parJoy_[1] & 0x0F));
    else if (reg == 14 && (parJoy_[1] & 0x80))
        v &= uint8_t(~0x20);
}

void Machine::keyEvent_(uint8_t scancode, bool down) {
    const unsigned scan = scancode & 127;
    bool usb = isp1160.enabled() && (isp1160.device(0).kind() == UsbDevice::Kind::Keyboard ||
                                    isp1160.device(1).kind() == UsbDevice::Kind::Keyboard);
    if (down) keyRoute_[scan] = usb ? 2 : 1;
    else { if (keyRoute_[scan]) usb = keyRoute_[scan] == 2; keyRoute_[scan] = 0; }
    if (usb) {
        // [B] HID Usage Tables 1.12 §10, usages clavier ; positions Atari
        // identiques aux tables de StKeys. Les touches sans usage restent ignorées.
        static constexpr uint8_t usage[128] = {
            0,0x29,0x1E,0x1F,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2D,0x2E,0x2A,0x2B,
            0x14,0x1A,0x08,0x15,0x17,0x1C,0x18,0x0C,0x12,0x13,0x2F,0x30,0x28,0xE0,0x04,0x16,
            0x07,0x09,0x0A,0x0B,0x0D,0x0E,0x0F,0x33,0x34,0x35,0xE1,0x31,0x1D,0x1B,0x06,0x19,
            0x05,0x11,0x10,0x36,0x37,0x38,0xE5,0,0xE2,0x2C,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,
            0x3F,0x40,0x41,0x42,0x43,0,0,0x4A,0x52,0,0x56,0x50,0,0x4F,0x57,0,
            0x51,0,0x49,0x4C,0,0,0,0,0,0,0,0,0,0,0,0,
            0x7A,0x75,0,0x54,0x55,0,0,0x5F,0x60,0x61,0x5C,0x5D,0x5E,0x59,0x5A,0x5B,
            0x62,0x63,0x58,0,0,0,0,0,0,0,0,0,0,0,0,0
        };
        isp1160.keyEvent(usage[scancode & 127], down);
    } else ikbd.keyEvent(scancode, down);
}

void Machine::mouseEvent_(int dx, int dy, bool left, bool right) {
    if (isp1160.enabled() && (isp1160.device(0).kind() == UsbDevice::Kind::Mouse ||
                             isp1160.device(1).kind() == UsbDevice::Kind::Mouse))
        isp1160.mouseEvent(dx, dy, left, right);
    else ikbd.mouseEvent(dx, dy, left, right);
}

void Machine::applyHostInput(const HostInput& in) {
    switch (in.kind) {
        case HostInput::Kind::Key: keyEvent_(in.a, in.on); break;
        case HostInput::Kind::Mouse: mouseEvent_(in.dx, in.dy, in.left, in.right); break;
        case HostInput::Kind::Joysticks:
            ikbd.setJoystick(in.a, in.b);
            bus.setStePadInput(in.a, in.b);
            break;
        case HostInput::Kind::StePads:
            bus.stePadsWired = in.on;
            bus.setStePadInput(in.b, in.a);
            bus.setStePadButtons(in.btnA, in.btnB);
            break;
        case HostInput::Kind::ParallelJoysticks:
            parJoy_[0] = in.a;
            parJoy_[1] = in.b;
            if (in.on != parJoyAttached_) { parJoyAttached_ = in.on; installGpipHook(); }
            break;
        case HostInput::Kind::StePadAnalog: bus.setStePadAnalog(in.dx, in.x, in.y); break;
    }
}

// Journal d'annulation des disques durs (cf. Machine.hpp, setDiskUndo).
void Machine::setDiskUndo(bool on) {
    if (on == diskUndo_) return;
    diskUndo_ = on;
    fdc.acsi().setUndo(on);
    bus.ttScsi.disks().setUndo(on);
    ide.disks().setUndo(on);
    for (unsigned port = 0; port < 2; ++port) isp1160.device(port).setUndo(on);
    gemdos.setHostJournal(on);
}

Machine::DiskMark Machine::diskUndoMark() {
    DiskMark mark;
    if (!diskUndo_) return mark;
    mark.images = ++diskMarks_;
    fdc.acsi().undoMark(mark.images);
    bus.ttScsi.disks().undoMark(mark.images);
    ide.disks().undoMark(mark.images);
    for (unsigned port = 0; port < 2; ++port) isp1160.device(port).undoMark(mark.images);
    mark.gemdos = gemdos.hostJournalMark();
    return mark;
}

bool Machine::diskRollback(const DiskMark& mark, DiskKeep* keep, std::string* why) {
    auto fail = [&](const char* reason) {
        if (why) *why = reason;
        return false;
    };
    const bool gemdosWrites = gemdos.active() && !gemdos.writeProtected();
    bool usbStorage = false;
    for (unsigned port = 0; port < 2; ++port)
        usbStorage = usbStorage || (isp1160.enabled() && isp1160.device(port).kind() == UsbDevice::Kind::Storage);
    if (!mark.images && (gemdosWrites || fdc.acsiActive() || bus.ttScsi.disks().anyEnabled()
                         || ide.disks().anyEnabled() || usbStorage))
        return fail("the hard disk was not followed at the last pause");
    if (mark.images) {
        bool images = fdc.acsi().undoCan(mark.images) && bus.ttScsi.disks().undoCan(mark.images)
                      && ide.disks().undoCan(mark.images);
        for (unsigned port = 0; port < 2; ++port) images = images && isp1160.device(port).undoCan(mark.images);
        if (!images)
            return fail("a hard disk image was changed, or too much was written to it, since the last pause");
    }
    // GEMDOS d'abord : sa reprise peut échouer en route, et se défait alors seule.
    if (gemdosWrites) {
        if (!mark.gemdos || !gemdos.hostJournalRollback(mark.gemdos))
            return fail("files of the GEMDOS drive cannot be taken back to the last pause "
                        "(too large, a link, or too much written since)");
        if (keep) keep->gemdos = true;
    }
    if (mark.images) {
        bool ok = fdc.acsi().undoRollback(mark.images, keep ? &keep->acsi : nullptr);
        ok = bus.ttScsi.disks().undoRollback(mark.images, keep ? &keep->scsi : nullptr) && ok;
        ok = ide.disks().undoRollback(mark.images, keep ? &keep->ide : nullptr) && ok;
        for (unsigned port = 0; port < 2; ++port)
            ok = isp1160.device(port).undoRollback(mark.images, keep ? &keep->usb[port] : nullptr) && ok;
        if (!ok && keep) {
            diskRestore(*keep);
            return fail("a hard disk image could not be read back");
        }
    }
    return true;
}

void Machine::diskRestore(DiskKeep& keep) {
    fdc.acsi().undoRestore(keep.acsi);
    bus.ttScsi.disks().undoRestore(keep.scsi);
    ide.disks().undoRestore(keep.ide);
    for (unsigned port = 0; port < 2; ++port) isp1160.device(port).undoRestore(keep.usb[port]);
    if (keep.gemdos) gemdos.hostJournalSettle(false);
    keep = DiskKeep{};
}

void Machine::diskSettle() { gemdos.hostJournalSettle(true); }

bool Machine::saveState(std::vector<uint8_t>& out) {
    out.clear();
    // Taille du dernier état : une allocation pour un vecteur neuf.
    out.reserve(lastStateBytes_);
    StateArchive ar = StateArchive::saver(out);
    if (appendState_(ar)) return true;
    out.clear();
    return false;
}

bool Machine::appendState_(StateArchive& ar) {
    const std::size_t base = ar.saveSize();
    if (parkedInInstruction()) { lastStateError_ = kParkedReason; return false; }
    serializeState(ar);
    if (!ar.ok()) {
        if (const char* what = ar.rejected()) {
            // Un état que le chargement refuserait n'est pas écrit. Le journal une fois
            // par cause : l'anticipation et le retour arrière sauvent en continu.
            lastStateError_ = std::string("This machine state cannot be saved (") + what + ")";
            if (lastSaveReject_ != what) neost::log::err("[state] not saved: invariant %s\n", what);
            lastSaveReject_ = what;
        }
        return false;
    }
    lastSaveReject_ = nullptr;
    cpuSectionBegin_ -= base;   // relevés par serializeState sur la taille totale de `out`
    cpuSectionEnd_ -= base;
    // Patch du CRC32 du payload à son offset fixe (le flux symétrique a écrit 0).
    const std::size_t n = ar.saveSize() - base;
    if (!ar.sizing() && n >= kStateHeaderSize) {
        uint8_t* st = ar.saveData() + base;
        const uint32_t crc = stateCrc32(st + kStateHeaderSize, n - kStateHeaderSize);
        std::memcpy(st + kStateCrcOffset, &crc, 4);
    }
    lastStateBytes_ = n;
    return true;
}

void Machine::sessionConfig(uint8_t out[kSessionCfgSize]) const {
    static_assert(std::size_t(PortDevices::Port::Count) == 5, "sessionCfg : 5 ports attendus");
    static_assert(neost::pacing::kQuartzCount <= 4 && Mfp::kPhaseSteps == 64,
                  "sessionCfg[7] : 2 bits de quartz + 6 bits de phase MFP");
    out[0] = uint8_t(dongle.model());
    for (std::size_t p = 0; p < 5; ++p) out[1 + p] = uint8_t(ports.at(PortDevices::Port(p)));
    out[6] = fdc.fastFdc() ? 1 : 0;
    // Octet libre jusqu'à v65 (toujours 0) : horloges de session. Les défauts valent 0, si
    // bien que les états déjà écrits restent lisibles — pas de nouvelle version de format.
    out[7] = uint8_t(uint8_t(neost::pacing::quartz()) | (mfp.clockPhase64() << 2));
}

void Machine::setClocks(neost::pacing::Quartz quartz, int mfpPhase64) {
    const int64_t busDate = cpu.busClockNow();
    const bool changed = quartz != neost::pacing::quartz();
    neost::pacing::setQuartzGlobal(quartz);
    if (changed) cpu.rebaseDfbClock(busDate);
    // [B] Schéma TT C301762-001 f. 6 et f. 3 : BCLK (quartz Y600 du MFP-TT) cadence aussi
    // XTAL1 du MFP-ST ; une seule grille, une seule phase pour les deux MFP (cf. Mfp.cpp).
    mfp.setClock(neost::pacing::cpuHzInt(), mfpPhase64);
    mfpTt.setClock(neost::pacing::cpuHzInt(), mfpPhase64);
    // Le Crossbar date ses créneaux en unités du Scheduler : il suit le quartz, comme à la
    // construction (wireCrossbar). Sans cela, un changement de quartz dans le GUI ou le
    // headless laissait ses cadences fausses de 0,4 % (PAL contre NTSC).
    xbar.setUnitsPerSecond(neost::pacing::busHzExact());
    wireCdRoms();
}

// Graine → phase 0..63. Graine 0 = grille historique (phase 0) ; sinon un mélange
// splitmix32, pour que des graines voisines tirent des phases sans rapport.
int Machine::mfpPhaseForSeed(uint32_t seed) {
    if (seed == 0) return 0;
    uint32_t z = seed + 0x9E3779B9u;
    z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
    z = (z ^ (z >> 13)) * 0xC2B2AE35u;
    z ^= z >> 16;
    return int(z & uint32_t(Mfp::kPhaseSteps - 1));
}

void Machine::acsiFingerprints(uint32_t out[kAcsiTargets]) const {
    for (std::size_t t = 0; t < kAcsiTargets; ++t) out[t] = fdc.acsiImageFingerprint(int(t));
}

// Contrôle d'en-tête SEUL, sans rien restaurer : le retour arrière l'appelle avant de
// remonter la disquette de l'instantané — restoreMedia réécrit l'image et son fichier
// hôte, ce qui ne se défait pas si l'état est ensuite refusé (périphérique branché ou
// cartouche changée depuis la capture).
bool Machine::stateHeaderOk(const uint8_t* data, std::size_t n) {
    return stateFormatOk_(data, n) && stateMatchesSession_(data, n);
}

bool Machine::stateFormatOk_(const uint8_t* data, std::size_t n) {
    lastStateError_.clear();
    if (n <= kStateHeaderSize) { lastStateError_ = "Not a NeoST state file"; return false; }
    uint32_t magic;   std::memcpy(&magic, data, 4);
    uint16_t version; std::memcpy(&version, data + 4, 2);
    if (magic != 0x4E535453u) { lastStateError_ = "Not a NeoST state file"; return false; }
    if (!supportedStateVersion(version)) {
        neost::log::err("[state] rejected: unsupported format v%u (this build of "
                        "NeoST writes v%u) — supported versions: 91 to %u\n",
                        version, static_cast<unsigned>(kStateVersion), static_cast<unsigned>(kStateVersion));
        lastStateError_ = "State from another NeoST version";
        return false;
    }
    uint32_t crc; std::memcpy(&crc, data + kStateCrcOffset, 4);
    if (crc != stateCrc32(data + kStateHeaderSize, n - kStateHeaderSize)) {
        neost::log::err("[state] rejected: invalid payload CRC (corrupt file)\n");
        lastStateError_ = "State file is corrupt";
        return false;
    }
    return true;
}

bool Machine::stateMatchesSession_(const uint8_t* data, std::size_t n) {
    uint8_t  mt    = data[6];
    uint32_t ramSz; std::memcpy(&ramSz, data + 7, 4);
    uint16_t tosV;  std::memcpy(&tosV, data + 11, 2);
    if (mt != static_cast<uint8_t>(machineType_) || ramSz != bus.ram.size()
        || tosV != bus.tosVersion) {
        neost::log::err("[state] rejected: the state was saved on a different config "
                        "(machine %u/RAM %u KB/TOS %03x vs session %u/%zu KB/%03x)\n",
                        mt, ramSz / 1024u, tosV, unsigned(machineType_),
                        bus.ram.size() / 1024u, bus.tosVersion);
        lastStateError_ = "State from another machine, RAM size or TOS";
        return false;
    }
    if (machineType_ == MachineType::Tt) {
        uint32_t fastRam;
        const std::size_t floppyOff = kStateHeaderSize + sizeof(fastRam);
        if (n <= floppyOff) { lastStateError_ = "Truncated TT state"; return false; }
        std::memcpy(&fastRam, data + kStateHeaderSize, sizeof(fastRam));
        if (fastRam != bus.ttRam.size()) { lastStateError_ = "TT-RAM size mismatch"; return false; }
        if (data[floppyOff] != bus.ttHdFloppy()) { lastStateError_ = "TT floppy drive density mismatch"; return false; }
        const std::size_t scsiOff = floppyOff + 1;
        StateArchive scsi = StateArchive::loader(data + scsiOff, n - scsiOff);
        bus.ttScsi.serializeIdentity(scsi);
        if (!scsi.ok()) { lastStateError_ = "TT SCSI media mismatch or changed since save"; return false; }
    }
    if (machineType_ == MachineType::Falcon) {
        // Bloc de configuration du Falcon (cf. serializeState) : moniteur, coprocesseur,
        // identité des disques IDE puis SCSI.
        const std::size_t cfgOff = kStateHeaderSize;
        if (n < cfgOff + 2) { lastStateError_ = "Truncated Falcon state"; return false; }
        if (data[cfgOff] != uint8_t(bus.falconMonitorType())) {
            neost::log::err("[state] rejected: Falcon monitor %u in the state, %u in the session\n",
                            data[cfgOff], unsigned(bus.falconMonitorType()));
            lastStateError_ = "State needs the same Falcon monitor";
            return false;
        }
        if (data[cfgOff + 1] != falconCpuConfig_()) {
            neost::log::err("[state] rejected: Falcon processor configuration $%02X in the state, "
                            "$%02X in the session\n", unsigned(data[cfgOff + 1]),
                            unsigned(falconCpuConfig_()));
            lastStateError_ = "State needs the same Falcon processor, coprocessor and clock";
            return false;
        }
        std::size_t mediaOff = cfgOff + 2;
        if (bus.falconFastRam()) {
            uint32_t fastRam;
            if (n < mediaOff + sizeof(fastRam)) { lastStateError_ = "Truncated Falcon state"; return false; }
            std::memcpy(&fastRam, data + mediaOff, sizeof(fastRam));
            if (fastRam != bus.ttRam.size()) { lastStateError_ = "Falcon fast RAM size mismatch"; return false; }
            mediaOff += sizeof(fastRam);
        }
        StateArchive media = StateArchive::loader(data + mediaOff, n - mediaOff);
        ide.serializeIdentity(media);
        if (!media.ok()) { lastStateError_ = "Falcon IDE media mismatch or changed since save"; return false; }
        bus.ttScsi.serializeIdentity(media, Ncr5380::kFalconLabels);
        if (!media.ok()) { lastStateError_ = "Falcon SCSI media mismatch or changed since save"; return false; }
    }
    if ((data[13] & kWakeStateMask) != wakeStateFlags(shifter.wakestate())) {
        lastStateError_ = "State needs the same ST video wake state";
        return false;
    }
    const uint8_t flags = uint8_t(data[13] & ~kWakeStateMask);
    uint32_t cartFp; std::memcpy(&cartFp, data + 14, 4);
    uint32_t romFp;  std::memcpy(&romFp,  data + 18, 4);
    const uint32_t curRomFp = romFingerprint();
    if (romFp != curRomFp) {
        // La version TOS contrôlée plus haut ne suffit PAS : tos104us/uk/fr/de/es portent
        // toutes $0104, tos106* toutes $0106, etos192us et etos192fr aussi $0104. Un état
        // repris sous une ROM DIFFÉRENTE de même version passait donc, et la RAM restaurée
        // — vecteurs d'exception, piles, adresses de retour, pointeurs système — désignait
        // des adresses d'une AUTRE image : CPU figé, sans un mot d'explication.
        neost::log::err("[state] rejected: the state was saved with a DIFFERENT ROM "
                        "image (same TOS version %03x, but the bytes differ) — reload the "
                        "exact ROM used for the save\n", bus.tosVersion);
        lastStateError_ = "State saved with a different ROM image";
        return false;
    }
    const uint8_t  curFlags  = uint8_t((gemdos.active() ? 1u : 0u)
                                       | (ne2000.enabled() ? 2u : 0u) | (usatanOn_ ? 4u : 0u)
                                       | (isp1160.enabled() ? 8u : 0u)
                                       | (dongle.attached() ? 16u : 0u)
                                       | (fdc.acsiAnyImage() ? 32u : 0u));
    const uint32_t curCartFp = cartFingerprint(bus.cart);
    if (flags != curFlags) {
        neost::log::err("[state] rejected: peripheral config mismatch — GEMDOS HD "
                        "%s->%s, EtherNEC %s->%s, UltraSatan %s->%s, "
                        "NetUSBee %s->%s, Cubase dongle %s->%s, ACSI image %s->%s "
                        "(these must match the save)\n",
                        (flags & 1) ? "active" : "inactive", (curFlags & 1) ? "active" : "inactive",
                        (flags & 2) ? "active" : "inactive", (curFlags & 2) ? "active" : "inactive",
                        (flags & 4) ? "active" : "inactive", (curFlags & 4) ? "active" : "inactive",
                        (flags & 8) ? "active" : "inactive", (curFlags & 8) ? "active" : "inactive",
                        (flags & 16) ? "active" : "inactive", (curFlags & 16) ? "active" : "inactive",
                        (flags & 32) ? "mounted" : "none", (curFlags & 32) ? "mounted" : "none");
        lastStateError_ = ((flags ^ curFlags) == 32u)
            ? ((flags & 32) ? "State needs the ACSI hard disk image it was saved with"
                            : "State was saved without an ACSI hard disk image")
            : "State needs the same hard disk / network / dongle setup";
        return false;
    }
    // Même présence, mais la bonne image sur la bonne cible ? Chemin ET taille : une
    // image redimensionnée a une autre géométrie que celle que le TOS a mise en cache.
    {
        uint32_t curAcsi[kAcsiTargets];
        acsiFingerprints(curAcsi);
        for (std::size_t t = 0; t < kAcsiTargets; ++t) {
            uint32_t fileFp;
            std::memcpy(&fileFp, data + kStateAcsiOffset + 4 * t, 4);
            if (fileFp == curAcsi[t]) continue;
            neost::log::err("[state] rejected: ACSI target %zu: %s (fingerprint "
                            "%08x vs %08x) — mount the same image path and size\n", t,
                            !fileFp ? "the save had no image there"
                                    : !curAcsi[t] ? "the save's image is not mounted"
                                                  : "a different image than at save",
                            fileFp, curAcsi[t]);
            lastStateError_ = "State needs the same ACSI hard disk image on target "
                            + std::to_string(t);
            return false;
        }
    }
    if (cartFp != curCartFp) {
        neost::log::err("[state] rejected: the mounted cartridge is not the one from "
                        "the save (fingerprint %08x vs %08x)\n", cartFp, curCartFp);
        lastStateError_ = "State needs the cartridge it was saved with";
        return false;
    }
    uint8_t curCfg[kSessionCfgSize];
    sessionConfig(curCfg);
    if (std::memcmp(curCfg, data + kStateCfgOffset, kSessionCfgSize) != 0) {
        const uint8_t* f = data + kStateCfgOffset;
        neost::log::err("[state] rejected: session config mismatch — dongle model "
                        "%u->%u, ports (joy0/joy1/RS-232/printer/cart button) "
                        "%u,%u,%u,%u,%u->%u,%u,%u,%u,%u, fast FDC %u->%u, "
                        "quartz %u->%u, MFP phase %u->%u (these must match the save)\n",
                        f[0], curCfg[0], f[1], f[2], f[3], f[4], f[5],
                        curCfg[1], curCfg[2], curCfg[3], curCfg[4], curCfg[5], f[6], curCfg[6],
                        f[7] & 3, curCfg[7] & 3, f[7] >> 2, curCfg[7] >> 2);
        lastStateError_ = "State needs the same dongle, port devices, fast-FDC and clock settings";
        return false;
    }
    return true;
}

bool Machine::loadState(const uint8_t* data, std::size_t n) {
    if (!stateHeaderOk(data, n)) return false;
    if (!canLoadNow_()) return false;
    return loadStateBody_(data, n);
}

// Un état ACCEPTÉ remplace la machine entière : une instruction garée (blit HOG à cheval
// sur la fin de trame) est abandonnée comme au reset, au lieu de refuser la reprise.
// Refusée, la reprise arrêtait l'anticipation de RetroArch et désynchronisait le netplay
// dès qu'une trame anticipée finissait garée (EmuTOS 256 Ko sur STE efface l'écran au
// blitter ; campagne libretro du 2026-12-03). L'abandon n'a lieu qu'une fois le corps
// accepté (loadStateBody_) : une reprise refusée laisse l'instruction garée, intacte.
// Sur le web (JSPI), l'abandon attend la boucle de la page : la reprise reste refusée.
bool Machine::canLoadNow_() {
    if (!parkedInInstruction() || EmuFiber::synchronous()) return true;
    lastStateError_ = kParkedReason;
    return false;
}

// Restauration d'un état dont l'en-tête vient d'être validé (stateHeaderOk) : partagée
// par loadState et loadStateWithMedia, qui la valide AVANT de remonter les disquettes
// — la refaire doublait le CRC de l'état à chaque reprise.
bool Machine::loadStateBody_(const uint8_t* data, std::size_t n) {
    ++timeline_;   // même refusé, l'état a pu toucher la mémoire avant le rejeu de secours
    // Filet de sécurité : un load qui échoue à MI-restauration (ok_=false — champ
    // hors bornes détecté par un ar.check(), taille incohérente — ou exception
    // d'allocation) laisserait la machine à moitié mutée. On fige l'état courant
    // et on le rejoue (le backup vient d'être produit par ce même code → valide).
    // Ce tampon ne quitte JAMAIS la mémoire et son rejeu passe par StateArchive sans
    // repasser par l'en-tête : lui calculer un CRC ne protégeait rien et doublait
    // presque le coût d'une reprise d'état. On sérialise donc à nu, et SANS contrôle
    // (StateArchive::backupSaver) : la session se rend telle qu'elle était, y compris au
    // milieu d'une instruction garée, dont la pile attend toujours.
    // Tampon MEMBRE, réutilisé : sa capacité survit d'un chargement à l'autre, si bien
    // qu'une reprise par trame (retour arrière, exécution anticipée de libretro) ne
    // réalloue plus ~1,9 Mo à chaque appel.
    std::vector<uint8_t>& backup = loadBackup_;
    lastLoadReset_ = false;
    SessionConfig keep;
    try {
        keep = {bus.cart, bus.fpu.present, mfp.colorMonitor(),
                machineType_ == MachineType::Tt ? bus.ttRtc().batteryImage() : std::string(),
                machineType_ == MachineType::Falcon ? bus.falconNvram().batteryImage() : std::string(),
                bus.falconMonitor, cpu.fpu68881()};
        backup.clear();
        StateArchive bar = StateArchive::backupSaver(backup);
        serializeState(bar, false);
        if (!bar.ok()) { lastStateError_ = "The session cannot be set aside for the load"; return false; }
    } catch (...) {   // mémoire épuisée : rien n'a été touché
        lastStateError_ = "The session cannot be set aside for the load";
        return false;
    }
    // Relit l'en-tête (déjà validé) puis restaure le reste.
    // Garde qui a refusé l'état (StateArchive::check) : dite dans lastStateError, pour qu'un
    // frontend distingue un état d'un autre réglage (« keyboard processor: same ROM setting
    // required ») d'un fichier abîmé.
    std::string rejected;
    auto read = [&](StateArchive ar) {
        try {
            serializeState(ar, true);
            if (!ar.ok() && ar.rejected()) rejected = ar.rejected();
            return ar.ok();
        } catch (...) { return false; }
    };
    // Échec sans retour (copie de secours illisible, mémoire épuisée) : jamais une machine
    // à moitié restaurée, mais une machine remise sous tension, et dite telle.
    auto lost = [&] {
        restartLostSession_(keep);
        neost::log::err("[state] the state was refused and the session could not be restored — machine reset\n");
        lastStateError_ = "The session could not be restored and the machine was reset";
        lastLoadReset_ = true;
        return false;
    };
    auto refuse = [&] {
        bool back = false;
        try {
            StateArchive rb = StateArchive::backupLoader(backup.data(), backup.size());
            serializeState(rb, false);
            back = rb.ok() && rb.consumed();
        } catch (...) { back = false; }
        if (!back) return lost();
        neost::log::err("[state] truncated/inconsistent file — session state restored\n");
        lastStateError_ = rejected.empty() ? std::string("State file is inconsistent")
                                           : "State file is inconsistent (" + rejected + ")";
        return false;
    };
    if (parkedInInstruction()) {
        // Le corps se valide d'abord À BLANC, l'instruction toujours garée : refusé, la
        // session (pile garée comprise) reprend où elle était. Accepté, l'instruction est
        // abandonnée — son déroulement touche l'état — puis l'état chargé pour de bon.
        // Hors de cpu.run pour les lecteurs de l'horloge vivante, comme un chargement ordinaire.
        const bool run = cpu.suspendRun();
        const bool accepted = read(StateArchive::trialLoader(data, n));
        if (!accepted) refuse();
        if (parkedInInstruction()) cpu.resumeRun(run);   // refuse() a pu remettre à zéro
        if (!accepted) return false;
        abortParked_();
        if (!read(StateArchive::loader(data, n))) return lost();
    } else if (!read(StateArchive::loader(data, n))) {
        return refuse();
    }
    if (nf.enabled) nf.afterLoad();
    // Carte de chaleur : tout chargement (plus tôt OU plus tard, retour arrière compris)
    // quitte la chronologie dont la carte gardait les accès.
    cpu.heatNewEpoch();
    return true;
}

// Session perdue (chargement refusé ET copie de secours inapplicable). hardReset ne suffit
// pas : il garde ce qu'une mise sous tension ordinaire garde (horloge maître, échéances,
// géométrie de la trame, horloge du 68000), et ces champs sont ici ceux d'un état à
// moitié lu — une horloge à 2^61 gelait la machine remise à zéro. On verse l'état d'une
// machine NEUVE de même configuration, après son hardReset ; médias, disques durs et
// périphériques hôtes restent branchés.
void Machine::restartLostSession_(const SessionConfig& keep) {
    auto fill = [&](const std::vector<uint8_t>& image) {
        StateArchive ar = StateArchive::blankLoader(image.data(), image.size());
        serializeState(ar, false);
        return ar.ok() && ar.consumed();
    };
    try {
        std::vector<uint8_t> image;
        {
            Machine blank(bus.ram.size(), cpu.core(), machineType_);
            blank.bus.rom = bus.rom;
            blank.bus.romBase = bus.romBase;
            blank.bus.tosVersion = bus.tosVersion;
            blank.bus.cart = keep.cart;
            if (nf.hasVdi()) blank.nf.enableVdi();
            blank.bus.setNovaEnabled(bus.novaEnabled());
            blank.bus.setFpuPresent(keep.fpu);
            blank.bus.setTtHdFloppy(bus.ttHdFloppy());
            if (machineType_ == MachineType::Falcon)
                blank.setFalconCpu(cpu.falconCpu(), cpu.falconCpuMhz());
            blank.bus.ttRam.assign(bus.ttRam.size(), 0);
            blank.mfp.setColorMonitor(keep.colorMonitor);
            blank.mfp.setClock(neost::pacing::cpuHzInt(), mfp.clockPhase64());
            blank.mfpTt.setClock(neost::pacing::cpuHzInt(), mfpTt.clockPhase64());
            blank.fdc.setFastFdc(fdc.fastFdc());
            blank.setDongle(dongle.model());         // branchée : le reset du CPU la fait évoluer
            if (isp1160.enabled())     blank.enableNetUsbee();
            else if (ne2000.enabled()) blank.enableEtherNec();
            for (std::size_t p = 0; p < std::size_t(PortDevices::Port::Count); ++p)
                blank.plugPort(PortDevices::Port(p), ports.at(PortDevices::Port(p)));
            if (!keep.ttBattery.empty()) blank.bus.ttRtc().loadBatteryImage(keep.ttBattery);
            blank.bus.falconMonitor = keep.falconMonitor;
            blank.cpu.setFpu68881(keep.fpu68881);
            if (!keep.falconBattery.empty()) blank.bus.falconNvram().loadBatteryImage(keep.falconBattery);
            if (hostClocksFrozen_) blank.freezeHostClocks();
            blank.hardReset();
            StateArchive ar = StateArchive::blankSaver(image);
            blank.serializeState(ar, false);
            if (!ar.ok()) image.clear();
        }
        // L'instruction garée se déroule sur un état sain, puis l'état est versé à nouveau :
        // le déroulement touche l'ordonnanceur et le MFP.
        bool ok = !image.empty() && fill(image);
        if (ok && parkedInInstruction()) { abortParked_(); ok = fill(image); }
        if (ok) { bus.setFpuPresent(keep.fpu); gemdos.reset(); cpu.heatNewEpoch(); return; }
    } catch (...) {}
    hardReset();   // dernier recours : mémoire épuisée pour de bon
}

bool Machine::closePrinterFile() {
    if (!printerFile_) return true;
    // Un fflush après un strobe a pu échouer même si la fermeture réussit.
    const bool written = std::ferror(printerFile_) == 0;
    const bool closed = std::fclose(printerFile_) == 0;
    printerFile_ = nullptr;
    syncPrinterLine_();
    cpu.updateIpl();
    return written && closed;
}

void Machine::setModem2RingIndicator(bool ringing) {
    if (bus.machine == MachineType::Falcon) { mfp.setRs232Ri(ringing); return; }
    if (bus.machine != MachineType::Tt) return;
    if (mfpTt.setTtGpipLine(3, !ringing)) cpu.updateIpl();
}

bool Machine::setPrinterModel(const std::string& key) {
    if (!EscpPrinter::findModel(key.c_str())) return false;
    printerModel_ = key;
    if (pagePrinter_) pagePrinter_->setModel(key.c_str());
    return true;
}

bool Machine::setPrinterPages(const std::string& dir) {
    bool ok = true;
    if (pagePrinter_) {
        pagePrinter_->eject();                    // la feuille en cours part avec l'imprimante
        ok = !printerPageFailed_;
        pagePrinter_.reset();
    }
    printerPagesDir_.clear();
    printerPageFailed_ = false;
    syncPrinterLine_();
    cpu.updateIpl();
    if (dir.empty()) return ok;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec || !std::filesystem::is_directory(dir, ec)) return false;
    // La numérotation reprend après les feuilles déjà présentes : rien n'est écrasé.
    unsigned first = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        const std::string name = entry.path().filename().string();
        unsigned n = 0;
        if (std::sscanf(name.c_str(), "page-%4u.png", &n) == 1 && name.size() == 13) first = std::max(first, n);
    }
    printerPagesDir_ = dir;
    pagePrinter_ = std::make_unique<EscpPrinter>();
    pagePrinter_->setModel(printerModel_.c_str());
    pagePrinter_->setPageSink([this, first](const EscpPrinter::Page& page, unsigned number) {
        char name[32];
        std::snprintf(name, sizeof name, "page-%04u.png", (first + number) % 10000);
        const std::string path = (std::filesystem::path(printerPagesDir_) / name).string();
        // Papier blanc ; encre noire, ou couleur du ruban (JX-80, EX-800).
        std::vector<uint32_t> argb(page.ink.size());
        for (std::size_t i = 0; i < argb.size(); ++i) argb[i] = page.argb(i);
        if (!neost::png::write(path.c_str(), argb.data(), page.width, page.height)) {
            printerPageFailed_ = true;
            neost::log::err("[printer] cannot write %s\n", path.c_str());
        } else {
            neost::log::err("[printer] page %u -> %s\n", number, path.c_str());
        }
    });
    syncPrinterLine_();
    cpu.updateIpl();
    return ok;
}

bool Machine::setPrinterFile(const std::string& path) {
    if (path.empty()) return closePrinterFile();
    std::FILE* next = neost::u8::fopen(path.c_str(), "ab");
    if (!next) return false;
    if (!closePrinterFile()) {
        std::fclose(next);
        return false;
    }
    printerFile_ = next;
    syncPrinterLine_();
    cpu.updateIpl();
    return true;
}

bool Machine::switchTos(const std::string& path, MachineType requested) {
    // Vérifier contre la destination avant d'effacer la RAM ou de remplacer le profil.
    if (!bus.loadTos(path, requested)) return false;
    finishTosSwitch_(requested);
    return true;
}

bool Machine::switchTosImage(std::vector<uint8_t> image, MachineType requested, const std::string& label) {
    if (!bus.loadTosImage(std::move(image), requested, label)) return false;
    finishTosSwitch_(requested);
    return true;
}

void Machine::finishTosSwitch_(MachineType requested) {
    const MachineType adj = bus.rom.size() >= 4 ? adjustMachineForTosVersion(requested, bus.tosVersion) : requested;
    if (adj != machineType_) reconfigure(bus.ram.size(), cpu.core(), adj);
}

void Machine::freezeHostClocks() {
    // Année du RP5C15 comptée depuis 1980, comme le GEMDOS (cf. Rtc::initFromHostTime) :
    // 46 = 2026. La valeur 26 posait le 1er janvier 2006 depuis l'origine. Jour de la
    // semaine : jeudi (4, convention tm_wday).
    rtc.setDateTime(Rtc::DateTime{0, 0, 12, 4, 1, 1, 46});   // 1er jan 2026, 12:00:00
    // Même chose pour l'horloge IKBD (commande $1C) : EmuTOS STE/ST affiche la
    // date/heure du bureau depuis l'IKBD, pas la RTC — figée pour le déterminisme.
    ikbd.setClock(26, 1, 1, 12, 0, 0);
    // L'horloge de l'UltraSatan aussi : éteinte, elle reste sérialisée, et
    // --state-hash-every la verrait.
    usatan.setDateTime(UltraSatan::DateTime{2026, 1, 1, 12, 0, 0});
    hostClocksFrozen_ = true;
}

// --- États autonomes (cf. Machine.hpp) --------------------------------------------------
static constexpr uint32_t kMediaStateMagic   = 0x4D54534Eu;   // "NSTM" en petit-boutiste
// v2 (2026-11-25) : une STX/IPF porte son overlay d'écriture. v1 se relit (overlay inconnu).
// v3 (2026-11-26) : les calques d'écriture ACSI suivent les lecteurs (Acsi::writeOverlays,
// vides hors calque). v1 et v2 se relisent, calques laissés tels quels.
static constexpr uint16_t kMediaStateVersion = 4;
// v4 (2026-12-03) : calques ACSI et SCSI du TT, chacun avec la base qu'il suppose (Acsi.hpp,
// « BASE »), et les bases à la fin. Les calques v3 étaient relatifs au fichier du jour : leurs
// états (format ≤ v72) sont refusés par l'en-tête.
// magic(4) version(2) longueur de l'état(4) longueur totale(4) | état | lecteurs A et B |
// calques (v4) | CRC-32 des lecteurs et calques(4) | bases (v4), gardées par leur empreinte,
// non par le CRC : une reprise sur la même base ne les lit pas | longueur des bases(4, v4).
// La longueur totale permet un remplissage final, ignoré à la
// reprise : libretro veut une taille d'état FIXE sur la session (retro_serialize_size),
// alors que l'état GEMDOS grandit au boot (processus, handles) — l'adaptateur annonce
// une borne et complète par des zéros.
static constexpr std::size_t kMediaStateHead = 14;

bool Machine::saveStateWithMedia(std::vector<uint8_t>& out, StateBases bases) {
    out.clear();
    // L'état intérieur s'écrit directement à sa place, derrière l'en-tête : le recopier
    // depuis un tampon à part coûtait ~7 % d'un retro_serialize (1,9 Mo, 2026-12-02).
    out.reserve(kMediaStateHead + lastStateBytes_ + 2 * 1024 * 1024);
    StateArchive ar = StateArchive::saver(out);
    if (appendMediaState_(ar, bases)) return true;
    out.clear();
    return false;
}

std::size_t Machine::saveStateWithMedia(uint8_t* out, std::size_t capacity, StateBases bases) {
    if (!out) return 0;
    StateArchive ar = StateArchive::saver(out, capacity);
    return appendMediaState_(ar, bases) ? ar.saveSize() : 0;
}

std::size_t Machine::measureStateWithMedia() {
    StateArchive ar = StateArchive::sizer();
    return appendMediaState_(ar, StateBases::Deferred) ? ar.saveSize() + stateBasesBytes() : 0;
}

bool Machine::appendMediaState_(StateArchive& ar, StateBases bases) {
    if (ar.sizing()) ar.raw(nullptr, kMediaStateHead);
    else if (!ar.appendBytes(kMediaStateHead)) return false;
    if (!appendState_(ar)) return false;
    const std::size_t mediaAt = ar.saveSize();
    const uint32_t len = uint32_t(mediaAt - kMediaStateHead);
    fdc.writeMedia(ar, 0);
    fdc.writeMedia(ar, 1);
    fdc.acsi().writeOverlays(ar);
    bus.ttScsi.disks().writeOverlays(ar);
    // Falcon : les calques des unités IDE suivent ceux du SCSI (le conteneur des autres
    // profils n'en a pas : son format ne bouge pas ; la machine est confrontée par
    // l'en-tête de l'état intérieur avant toute lecture des calques).
    if (machineType_ == MachineType::Falcon) ide.disks().writeOverlays(ar);
    if (!ar.ok()) return false;
    uint32_t crc = ar.sizing() ? 0 : stateCrc32(ar.saveData() + mediaAt, ar.saveSize() - mediaAt);
    ar(crc);
    if (!ar.ok()) return false;
    const std::size_t tail = bases == StateBases::Reference ? 4 : stateBasesBytes();
    if (tail > (1u << 30)) { lastStateError_ = "Too much hard disk data for a save state"; return false; }
    if (ar.sizing()) return true;
    const uint32_t total = uint32_t(ar.saveSize() + tail);
    if (bases != StateBases::Deferred) {
        uint8_t* tailData = ar.appendBytes(tail);
        if (!tailData) return false;
        if (bases == StateBases::Inline) writeStateBases(tailData);
        else std::memset(tailData, 0, tail);
    }
    uint8_t* header = ar.saveData();
    std::memcpy(header, &kMediaStateMagic, 4);
    std::memcpy(header + 4, &kMediaStateVersion, 2);
    std::memcpy(header + 6, &len, 4);
    std::memcpy(header + 10, &total, 4);
    return true;
}

std::size_t Machine::stateBasesBytes() const {
    const std::size_t ideBases = machineType_ == MachineType::Falcon ? ide.disks().baseBytes() : 0;
    return fdc.acsi().baseBytes() + bus.ttScsi.disks().baseBytes() + ideBases + 4;
}

void Machine::writeStateBases(uint8_t* out) const {
    uint8_t* end = bus.ttScsi.disks().writeBases(fdc.acsi().writeBases(out));
    if (machineType_ == MachineType::Falcon) end = ide.disks().writeBases(end);
    const uint32_t len = uint32_t(end - out);
    std::memcpy(end, &len, 4);
}

// Découpe un état autonome : état intérieur [st, st+len) et lecteurs [media, media+mediaLen)
// suivis de leur CRC. Faux (et motif) si le conteneur est invalide. Ne touche à rien.
static bool splitMediaState(const uint8_t* data, std::size_t n, const uint8_t*& st,
                            uint32_t& len, const uint8_t*& media, std::size_t& mediaLen,
                            std::string& why, uint16_t* versionOut = nullptr,
                            const uint8_t** bases = nullptr, std::size_t* basesLen = nullptr) {
    uint32_t magic = 0, total = 0; uint16_t version = 0;
    len = 0;
    if (n >= kMediaStateHead) {
        std::memcpy(&magic, data, 4);
        std::memcpy(&version, data + 4, 2);
        std::memcpy(&len, data + 6, 4);
        std::memcpy(&total, data + 10, 4);
    }
    if (magic == kMediaStateMagic && total <= n) n = total;   // remplissage final ignoré
    if (magic != kMediaStateMagic || total > n || n < kMediaStateHead + 4
        || len > n - kMediaStateHead - 4) {
        why = "Not a NeoST state with floppy media";
        return false;
    }
    if (version < 1 || version > kMediaStateVersion) { why = "Unsupported NeoST media state version"; return false; }
    if (versionOut) *versionOut = version;
    st = data + kMediaStateHead;
    media = st + len;
    mediaLen = n - kMediaStateHead - len - 4;
    if (version < 4) return true;
    uint32_t tail = 0;
    if (mediaLen < 4) { why = "Not a NeoST state with floppy media"; return false; }
    std::memcpy(&tail, data + n - 4, 4);
    if (tail > mediaLen - 4) { why = "Not a NeoST state with floppy media"; return false; }
    mediaLen -= tail + 4;
    if (bases) { *bases = media + mediaLen + 4; *basesLen = tail; }
    return true;
}

bool Machine::isStateWithMedia(const uint8_t* data, std::size_t n) {
    uint32_t magic = 0;
    if (n >= 4) std::memcpy(&magic, data, 4);
    return magic == kMediaStateMagic;
}

bool Machine::stateWithMediaConfig(const uint8_t* data, std::size_t n, uint8_t& machine,
                                   uint32_t& ram, uint16_t& tos, uint32_t& rom, int* wakeState) {
    const uint8_t* st; const uint8_t* media; uint32_t len; std::size_t mediaLen;
    std::string why;
    if (!splitMediaState(data, n, st, len, media, mediaLen, why) || len < kStateHeaderSize) return false;
    uint32_t magic; std::memcpy(&magic, st, 4);
    uint16_t version; std::memcpy(&version, st + 4, 2);
    if (magic != 0x4E535453u || !supportedStateVersion(version)) return false;
    // L'appelant reconstruit une machine sur ces champs : pas pour un état abîmé.
    uint32_t stCrc, mediaCrc;
    std::memcpy(&stCrc, st + kStateCrcOffset, 4);
    std::memcpy(&mediaCrc, media + mediaLen, 4);
    if (stCrc != stateCrc32(st + kStateHeaderSize, len - kStateHeaderSize)
        || mediaCrc != stateCrc32(media, mediaLen)) return false;
    machine = st[6];
    std::memcpy(&ram, st + 7, 4);
    std::memcpy(&tos, st + 11, 2);
    std::memcpy(&rom, st + 18, 4);
    if (wakeState) *wakeState = wakeStateFromFlags(st[13]);
    return true;
}

bool Machine::stateWithMediaIdentity(const uint8_t* data, std::size_t n, uint64_t& id) {
    const uint8_t* st; const uint8_t* media; uint32_t len; std::size_t mediaLen;
    std::string why;
    if (!splitMediaState(data, n, st, len, media, mediaLen, why) || len < kStateHeaderSize) return false;
    uint32_t stCrc, mediaCrc;
    std::memcpy(&stCrc, st + kStateCrcOffset, 4);
    std::memcpy(&mediaCrc, media + mediaLen, 4);
    id = (uint64_t(stCrc) << 32 | mediaCrc) ^ (uint64_t(len) * 0x9E3779B97F4A7C15ULL);
    return true;
}

bool Machine::stateWakeState(const uint8_t* data, std::size_t n, int& ws) {
    if (isStateWithMedia(data, n)) {
        uint8_t machine; uint32_t ram, rom; uint16_t tos;
        return stateWithMediaConfig(data, n, machine, ram, tos, rom, &ws);
    }
    uint32_t magic = 0;
    if (n <= kStateHeaderSize) return false;
    std::memcpy(&magic, data, 4);
    if (magic != 0x4E535453u) return false;
    ws = wakeStateFromFlags(data[13]);
    return true;
}

uint32_t Machine::romFingerprint() const {
    return bus.rom.empty() ? 0u : stateCrc32(bus.rom.data(), bus.rom.size());
}

bool Machine::stateWithMediaHeaderOk(const uint8_t* data, std::size_t n) {
    lastStateError_.clear();
    const uint8_t* st; const uint8_t* media; uint32_t len; std::size_t mediaLen;
    if (!splitMediaState(data, n, st, len, media, mediaLen, lastStateError_)) return false;
    if (!stateHeaderOk(st, len)) return false;
    uint32_t crc; std::memcpy(&crc, media + mediaLen, 4);
    if (crc != stateCrc32(media, mediaLen)) { lastStateError_ = "State file is corrupt"; return false; }
    return true;
}

bool Machine::loadStateWithMedia(const uint8_t* data, std::size_t n, bool recreateMissing) {
    lastStateError_.clear();
    const uint8_t* st; const uint8_t* media; uint32_t len; std::size_t mediaLen;
    uint16_t version = 0;
    const uint8_t* bases = nullptr; std::size_t basesLen = 0;
    if (!splitMediaState(data, n, st, len, media, mediaLen, lastStateError_, &version, &bases, &basesLen)) return false;
    // L'en-tête AVANT les lecteurs : remonter une disquette réécrit son fichier hôte,
    // ce qu'un état refusé ensuite ne déferait pas (même ordre que Rewind::stepBack).
    if (!stateHeaderOk(st, len)) return false;
    uint32_t crc; std::memcpy(&crc, media + mediaLen, 4);
    if (crc != stateCrc32(media, mediaLen)) {
        lastStateError_ = "State file is corrupt";
        return false;
    }
    StateArchive ar = StateArchive::loader(media, mediaLen);
    const auto a = Fdc::readMediaCopy(ar, version >= 2);
    const auto b = a ? Fdc::readMediaCopy(ar, version >= 2) : nullptr;
    std::vector<Acsi::OverlayState> acsi, scsi, ideDisks;
    const bool falcon = machineType_ == MachineType::Falcon;   // confronté par stateHeaderOk
    if (!a || !b || !ar.ok() || (version >= 4 && (!fdc.acsi().readOverlays(ar, acsi)
                                                  || !bus.ttScsi.disks().readOverlays(ar, scsi)
                                                  || (falcon && !ide.disks().readOverlays(ar, ideDisks))))) {
        lastStateError_ = "State file is inconsistent";
        return false;
    }
    if (version >= 4) {
        if (basesLen && basesLen != Acsi::baseBytes(acsi) + Acsi::baseBytes(scsi) + Acsi::baseBytes(ideDisks)) {
            lastStateError_ = "State file is inconsistent";
            return false;
        }
        const uint8_t* tail = basesLen ? bases : nullptr;
        if (!fdc.acsi().resolveBases(acsi, tail) || !bus.ttScsi.disks().resolveBases(scsi, tail)
            || (falcon && !ide.disks().resolveBases(ideDisks, tail))) {
            lastStateError_ = "State needs the hard disk contents it was saved with";
            return false;
        }
    }
    if (!canLoadNow_()) return false;
    // Hors des dossiers que le frontend admet (setMediaRecreateFilter), rien n'est recréé :
    // le résolveur de restoreMedia cherche alors la disquette du même nom, ou refuse.
    std::string created[2];
    bool ok = true;
    if (recreateMissing && (!fdc.recreateMediaIfAllowed(*a, &created[0])
                            || !fdc.recreateMediaIfAllowed(*b, &created[1]))) {
        lastStateError_ = "Floppy image is gone and cannot be recreated";
        ok = false;
    }
    if (ok) {
        ok = fdc.restoreMediaPair(a.get(), b.get(), [&] { return loadStateBody_(st, len); });
        if (!ok && lastStateError_.empty()) lastStateError_ = "Floppy image is unavailable or incompatible";
    }
    if (!ok) {
        std::error_code ec;
        for (const auto& path : created)
            if (!path.empty()) std::filesystem::remove(path, ec);
        return false;
    }
    if (version >= 4) {
        fdc.acsi().setOverlays(std::move(acsi));
        bus.ttScsi.disks().setOverlays(std::move(scsi));
        if (falcon) ide.disks().setOverlays(std::move(ideDisks));
    }
    return true;
}

bool Machine::archHash(uint64_t& machine, uint64_t& cpuHash) {
    std::vector<uint8_t> st;
    if (!saveState(st)) return false;
    if (cpuSectionBegin_ < kStateHeaderSize || cpuSectionEnd_ < cpuSectionBegin_
        || cpuSectionEnd_ > st.size()) return false;
    auto fnv = [](uint64_t h, const uint8_t* p, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
        return h;
    };
    constexpr uint64_t kBasis = 14695981039346656037ull;
    machine = fnv(kBasis, st.data() + kStateHeaderSize, cpuSectionBegin_ - kStateHeaderSize);
    machine = fnv(machine, st.data() + cpuSectionEnd_, st.size() - cpuSectionEnd_);
    // Champ par champ, en petit-boutiste explicite : l'empreinte ne dépend ni du
    // bourrage de la structure ni de l'hôte.
    const Cpu68k::ArchState a = cpu.archState();
    std::vector<uint8_t> rec;
    auto put = [&](uint64_t v, int bytes) { for (int i = 0; i < bytes; ++i) rec.push_back(uint8_t(v >> (8 * i))); };
    for (uint32_t v : a.d) put(v, 4);
    for (uint32_t v : a.a) put(v, 4);
    put(a.usp, 4); put(a.ssp, 4); put(a.pc0, 4);
    put(a.sr, 2); put(a.irc, 2); put(a.ird, 2);
    put(uint64_t(a.busClock), 8); put(a.halted, 1); put(a.stopped, 1);
    cpuHash = fnv(kBasis, rec.data(), rec.size());
    return true;
}

bool Machine::saveStateFile(const std::string& path) {
    lastStateError_.clear();
    std::vector<uint8_t> buf;
    if (!saveState(buf)) return false;
    return neost::hostfile::replaceContents(path, buf.data(), buf.size(), lastStateError_);
}

bool Machine::readStateFile(const std::string& path, std::vector<uint8_t>& out) {
    lastStateError_.clear();
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) { lastStateError_ = "Cannot open state file"; return false; }
    const std::streamoff n = f.tellg();
    // La marge historique couvre la ST-RAM et les puces. La RAM rapide du TT
    // et du Falcon 040 est sérialisée en plus, jusqu'à la capacité configurée.
    const auto limit = std::streamoff(64 * 1024 * 1024 + bus.ttRam.size());
    if (n <= 0 || n > limit) {
        lastStateError_ = "State file is empty or too large for this machine";
        return false;
    }
    f.seekg(0);
    std::vector<uint8_t> buf;
    try {
        buf.resize(static_cast<std::size_t>(n));
    } catch (const std::bad_alloc&) {
        lastStateError_ = "Not enough memory to read state file";
        return false;
    }
    if (!f.read(reinterpret_cast<char*>(buf.data()), n)) {
        lastStateError_ = "Cannot read complete state file";
        return false;
    }
    if (!stateFormatOk_(buf.data(), buf.size())) return false;
    out = std::move(buf);
    return true;
}

bool Machine::loadStateFile(const std::string& path) {
    std::vector<uint8_t> buf;
    if (!readStateFile(path, buf) || !stateMatchesSession_(buf.data(), buf.size())
        || !canLoadNow_()) return false;
    return loadStateBody_(buf.data(), buf.size());
}
