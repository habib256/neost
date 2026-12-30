// =============================================================================
//  Blitter.cpp — Implémentation du Blitter ST (port de Hatari, données + bus).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Blitter.hpp"
#include "util/Env.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include <algorithm>
#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/FalconRam.hpp"
#include "io/Mfp.hpp"

#include <cstdio>
#include <cstdlib>

namespace {
    // LOP : l'opérateur logique référence-t-il HOP (source/halftone) et/ou la
    // destination ? (cf. Hatari Blitter_LOP_Table). HOP n'est lu que pour ces LOP,
    // dst seulement pour celles-là.
    constexpr bool LOP_USES_HOP[16] = {0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0};   // sauf 0,5,A,F
    constexpr bool LOP_USES_DST[16] = {0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0};   // sauf 0,3,C,F

    // [B] Atari, manuel du BLiTTER, 17 juin 1987, § 4.6, p. PDF 16 (impr. 14) : HOG à 0,
    // « each will get 64 bus cycles while the other is halted ».
    // Partage de bus non-hog (blitter.c BLITTER_NONHOG_BUS_*) : 64 accès bus pour
    // le blitter (4 cycles chacun), puis 64 accès bus CPU RÉELS (comptés par les
    // callbacks mémoire de Moira — modèle CE d'Hatari, pas un forfait en cycles).
    constexpr int kNonHogBusBlitter = 64;
    constexpr int kNonHogBusCpu     = 64;
    // Latence avant la prise de bus (phase PRE_START, blitter.c « t+0..t+4 ») et
    // arbitration de restitution blitter → CPU (Blitter_BusArbitration [D] blitter.c:395 @ f0736b24).
    constexpr int kPreStartCycles   = 4;
    // Fenêtre où un accès CPU coûte un accès à la tranche qui reprend : 2 cycles après la fin
    // du 64ᵉ accès CPU, pas les 4 de la latence de reprise. Seul l'accès qui suit SANS cycle
    // interne compte.
    // [B] ST-4082 « BLT CELL », 15 sept. 1988, feuille 1 (4082.pdf, sha256 bfb30f91) : compteur
    // de 7 cellules (P1047 à P1017) cadencé par AS, remis à zéro par BUSY, TMOUT au dernier étage.
    // Tout front d'AS y compte, ceux du CPU comme ceux du blitter. [B] Même compteur
    // (P1017 à P1022 et P1030, XASI, BUSY), masqué par HOG, dans le TA-4021 rév. C du 1er oct. 1986, f. 1 (sha256 5e116a17…).
    // [D] stBlitter.sv:238-250 @ a00deb5b, avec fx68k @ 0602ee46 : un CPU à 2 cycles internes (EXG)
    // est arrêté avant de poser AS. tools/run_stblitter_bench.py, programmes gap* : 63 accès à
    // +0, 64 à +2, +4, +6, +8. [B] M68000UM Rev 8 § 5.2.2 p. 5-15 donne le mécanisme, sans chiffre.
    // [D] Hatari blitter.c:69-79 @ f0736b24 dit 4 cycles, et précise « my guess » : non retenu.
    // [A] rapporté : Cyprian, sur STE et Mega STE, 63 accès de données dans une tranche (Atari-Forum p402053) ; ijor, p402066 :
    // un accès du CPU y est compté, et seuls comptent les cycles internes de l'instruction, pas l'ordre de ses accès.
    // [F] La fenêtre de 2 cycles reste sans relevé. Tranché par : compter les accès après EXG, NOP et MULU sur un STE.
    constexpr int kResumeCountWindow = 2;
    constexpr int kArbOut           = 4;
    // Délai avant la prise de bus au DÉMARRAGE d'un blit — port de
    // `Blitter_CyclesBeforeStart = 4 + 4` (blitter.c, branche BLITTER_RUN_CE de
    // Blitter_Control_WriteByte [D] blitter.c:1393 @ f0736b24), dont le commentaire d'Hatari dit : « 4 cycles to
    // complete current bus write to ctrl reg + 4 cycles before blitter request the bus ».
    // ⚠ À 8 MHz, c'est 8 au DÉMARRAGE (début d'écriture de $FF8A3C), mais 4 à la REPRISE d'une
    // tranche non-hog (Blitter_HOG_CPU_mem_access_after [D] blitter.c:1603 @ f0736b24 pose 4). NeoST utilisait 4 dans
    // les DEUX cas : chaque blit démarrait donc 4 cycles trop tôt. Mesuré par l'étalon
    // `blitter_timer` (chantier BL5) : la dérive vs l'oracle est bien PAR BLIT et non par
    // tranche — doubler la taille du blit (4 → 8 tranches) ne la double pas.
    constexpr int kStartDelayCycles = 4 + 4;
    // [A] Prise du bus, délai de départ, restitution et coût d'un accès sur Mega STE : machine de DarkLord, BLITTIME d'Anima
    // (Atari-Forum p504508), blits HOG de 4 à 12 lignes lancés par mot, octet ou BSET. NeoST y tombe à 0,05 % près dans
    // les trois modes (tools/run_blittime.py). C'est leur somme qui est mesurée, pas chacun.
    // Coût d'UN accès bus du blitter, lecture comme écriture — port de
    // BLITTER_CYCLES_PER_BUS_READ [D] blitter.c:254 @ f0736b24 / _WRITE (blitter.c). Facturé accès par accès, cf.
    // Blitter::billCycles.
    constexpr int kCyclesPerBusAccess = 4;

    // [B] Atari, manuel du BLiTTER, 17 juin 1987, § 4.1, p. PDF 10 (impr. 8) : largeur de
    // chaque registre ci-dessous, et « all unused bits read back as zeros ».
    // Masques matériels appliqués À L'ÉCRITURE des registres (la relecture montre
    // la valeur masquée, comme Hatari) : HOP & 3 (Blitter_HalftoneOp_WriteByte [D] blitter.c:1373 @ f0736b24,
    // « h/ware reg masks out the top 6 bits »), LOP & 0xF (Blitter_LogOp_WriteByte [D] blitter.c:1383 @ f0736b24,
    // [D] blitter.c:1386 @ f0736b24), contrôle $FF8A3C & 0xEF (bit 4 non câblé,
    // Blitter_Control_WriteByte [D] blitter.c:1421 @ f0736b24). Skew ($FF8A3D) & 0xCF, bits 4-5
    // absents ; Hatari, lui, stocke l'octet entier (Blitter_Skew_WriteByte [D] blitter.c:1489 @ f0736b24).
    // Bit 0 des incréments non câblé (& 0xFFFE, Blitter_SourceXInc_WriteWord [D] blitter.c:1224 @ f0736b24
    // [D] blitter.c:1229 @ f0736b24) → octets faibles $FF8A21/23/2F/31 masqués 0xFE. Adresses
    // src/dst : 24 bits pairs (& 0x00FFFFFE, Blitter_SourceAddr_WriteLong [D] blitter.c:1248 @ f0736b24
    // [D] blitter.c:1254 @ f0736b24) → octet fort $FF8A24/32 masqué 0x00, faible $FF8A27/35 0xFE.
    constexpr uint8_t regWriteMask(uint32_t off) {
        return (off == 0x21 || off == 0x23 || off == 0x2F || off == 0x31
                || off == 0x27 || off == 0x35)          ? 0xFE
             : (off == 0x24 || off == 0x32)             ? 0x00
             : off == 0x3A ? 0x03 : off == 0x3B ? 0x0F : off == 0x3C ? 0xEF
             : off == 0x3D ? 0xCF : 0xFF;   // skew : bits 4-5 sans verrou ([B] Netlist ST-4082 f.10)
    }
}

void Blitter::reset(bool cold) {
    // Blitter_Reset (Hatari [D] blitter.c:271-307 @ f0736b24) ne touche ni la RAM halftone
    // ni le registre source à décalage. Le reset chaud annule le transfert,
    // sans perdre ces données ; une nouvelle session froide les initialise.
    // [B] Netlist 4051/ST-4082 : /RESET n'atteint que les verrous BUSY et HOG ; skew, HOP,
    // OP, ligne, smudge, NFSR/FXSR, compteurs et adresses n'ont pas de remise à zéro.
    // Le reset chaud n'efface donc que BUSY/HOG (le blit en cours est abandonné).
    if (cold) {
        std::fill(std::begin(reg_), std::end(reg_), 0);
        buffer_ = 0;
        yLatch_ = 0;
        xReset_ = 0;          // la recharge du X count suit le registre remis à zéro
    } else {
        reg_[0x3C] &= uint8_t(~0xC0);
    }
    busWord_ = 0;
    midBlit_ = false; haveFxsr_ = false; nfsrInt_ = false;
    haveSrc_ = false; haveDst_ = false; dstWord_ = 0;
    inSlice_ = false;
    busCountError_ = false;
    cpuBusCnt_ = 0; bus_.blitterCountCpu = false;
    clearPreStartWindow();
    if (sched_) sched_->cancel(Scheduler::BLITTER);
    // La sortie INT (GPU_DONE → GPIP3) recopie BUSY : le blit annulé la fait
    // retomber avec lui. Sans ça, un reset chaud en plein blit laissait GPIP3 à 1
    // (blit fantôme) jusqu'à la fin d'un blit ultérieur, dont le départ ne
    // produisait plus de front. Machine::reset remet le MFP AVANT le blitter :
    // IER est nul, ce front descendant ne laisse donc aucune requête pendante.
    if (bus_.mfp) bus_.mfp->setBlitterLine(true);
}

// Accès bus du blitter — port de STMemory_DMA_ReadWord/WriteWord ([D] stMemory.c:724 @ f0736b24) :
// même plan mémoire que le CPU, mais une zone fautive lit 0x0000 (DMA_READ_WORD_BUS_ERR)
// / absorbe l'écriture au lieu de déclencher une bus error (le blitter est un maître
// de bus, pas de cycle d'exception). Les vecteurs reset $0-$7 (miroir ROM) sont
// protégés en écriture aussi pour les maîtres non-CPU (Hatari SysMem_wput, memory.c).
//
// Faute d'un accès MOT : seulement si SES DEUX octets fautent, comme pour le CPU
// (whitelist, busFaultNSlow). Hatari juge l'octet pair seul (STMemory_CheckAddrBusError
// sur `addr`, [D] stMemory.c:729 @ f0736b24) : un mot vers le MFP ($FFFA00, octet pair
// non décodé) y lit $0000 et n'écrit rien. Or le 68901 répond à un cycle mot :
// [B] MC68901 (Motorola, janv. 1984) § 2.1.3.2 et 2.1.3.4, extern/datasheets/
//     MC68901_Jan84.pdf (sha256 5441a092…) — DS câblé sur LDS, registres sur octets
//     impairs, DTACK émis dès que CS est actif ;
// [B] ST-4081 feuille 3 (ST4081S.PDF, sha256 935c4dd9), porte P3008 — /MFPCS décodé sur A[15:6], sans UDS ni LDS.
// Hors espace IO, les deux octets d'un mot aligné tombent dans la même zone.
static bool blitWordFault(const Bus& bus, uint32_t addr) {
    return bus.busFault(addr) && bus.busFault(addr + 1);
}

// Coût d'un accès du blitter, en cycles du bus de 8 MHz (unité du Scheduler).
// Falcon030 : le blitter du COMBEL tourne à 16 MHz une fois le bit 2 de $FF8007 posé.
//  [B] Falcon030 Developer Documentation (DevDoc 1992-10-01 Hardware.3, Toolkit v1.1) et
//      Hardware Reference Guide (HWREF.DOC) : « BLiTTER: Graphics coprocessor running at
//      16MHz », « a 16MHz - 16 bit BLiTTER ».
//  [B] Atari, source des diagnostics Sparrow (techpubs WP/SPARROW/DIAGS/INIT.S, publiés par
//      M. Kropáček) : `or #5,d0 ; move.b d0,SPControl ; power up to 16Mhz CPU and Blitter
//      clocks` : bit 0 = horloge du CPU, bit 2 = horloge du blitter.
//  [C] TOS 4.02 et 4.04 $E0008E : `ori.b #$25,$FFFF8007.w` au démarrage (bits 0, 2 et 5).
//  [B] « Falcon030 Developer Hardware Release Notes », 29 avril 1992 (HARDNOTE.DOC) :
//      « Blitter, DMA and Sound DMA cycles all take five cycles on all machines » (cycles
//      de 16 MHz, ceux du CPU en prenant quatre) : 2,5 cycles de 8 MHz par accès, facturés
//      en demi-cycles reportés d'un accès à l'autre dans la tranche.
//  [A] Falcon030 de redpixel, Atari-Forum p484654, capture ID 15 : 5 horloges CPUCLK entre
//      deux AS↓ de la même concession, minimum et mode (875 277 intervalles sur 1 048 575).
//  Les accès en ST-RAM attendent la vidéo et le rafraîchissement comme ceux du CPU : loi [A]
//      de core/FalconRam.hpp, tirée de cette capture. [A rapporté] Anima, f030probe, RGB
//      640 × 400 × 16 (hatari 89b455f8) : 5,65 horloges par mot rempli, 11,25 copié, 16,90 en XOR.
//  [A rapporté] Bit 2 à 0 (blitter à 8 MHz, jamais laissé ainsi par TOS) : même sonde, 17,80
//      horloges par mot copié, soit deux accès de 4 cycles de 8 MHz et leurs attentes. [D] La netlist du COMBEL
//      donne ces 8 horloges (docs/COMBEL_NETLIST.md @ v0.1), sauf le PRE_START, non simulé. Bit 3 à 1 : le blitter ne
//      répond plus (Bus::buildIoFault).
int Blitter::accessCycles(uint32_t addr) {
    if (bus_.machine != MachineType::Falcon) return kCyclesPerBusAccess;
    int clocks = (bus_.falconBusControl() & 0x04) ? 5 : 2 * kCyclesPerBusAccess;   // horloges de 16 MHz
    if (sched_ && addr < bus_.ram.size()) {
        const int64_t clk = 2 * sched_->liveNow() + half16_;
        const Videl& videl = bus_.videl();
        clocks += falcon_ram::wait(clk, clocks, [&](int ahead) { return videl.ramOccupation(half16_, ahead, clocks); });
    }
    clocks += half16_;
    half16_ = clocks & 1;
    return clocks >> 1;
}

uint16_t Blitter::readWord(uint32_t addr) {
    ++sliceBus_;
    addr &= 0xFFFFFE;
    bus_.blitterMasterAccess = true;
    const uint16_t v = blitWordFault(bus_, addr) ? 0x0000 : bus_.read16(addr);
    bus_.blitterMasterAccess = false;
    if (accessObserver) accessObserver(false, addr, v);
    // Port de Blitter_ReadWord ([D] blitter.c:428-441 @ f0736b24) : l'accès est effectué D'ABORD,
    // PUIS ses 4 cycles sont facturés ET dispatchés (Blitter_AddCycles [D] blitter.c:342 @ f0736b24 suivi de
    // Blitter_FlushCycles [D] blitter.c:356 @ f0736b24). La facturation est inconditionnelle — une zone fautive
    // coûte le même temps de bus qu'une lecture normale.
    billCycles(accessCycles(addr));
    return v;
}
void Blitter::writeWord(uint32_t addr, uint16_t v) {
    ++sliceBus_;
    addr &= 0xFFFFFE;
    if (accessObserver) accessObserver(true, addr, v);
    bus_.blitterMasterAccess = true;
    if (!blitWordFault(bus_, addr) && addr >= 0x8) bus_.write16(addr, v);
    bus_.blitterMasterAccess = false;
    billCycles(accessCycles(addr));   // cf. readWord (Blitter_WriteWord, [D] blitter.c:444-453 @ f0736b24)
}

// Facture le temps de bus volé par le blitter — port de Blitter_AddCycles [D] blitter.c:342 @ f0736b24 suivi de
// Blitter_FlushCycles ([D] blitter.c:342-375 @ f0736b24). Appelé pour CHAQUE accès bus (4 cycles) et
// pour chaque arbitration (prise 4/8, restitution 4), JAMAIS en lot : c'est la
// granularité d'Hatari, et c'est elle qui permet à une échéance tombant au milieu
// d'une tranche d'être servie à l'heure (chantier BL4). Moira avance son horloge — le
// CPU « attend » que le blitter rende le bus, cf. addBusWaitCycles.
void Blitter::billCycles(int n) {
    // UNE SEULE BASE DE TEMPS (port de Blitter_AddCycles, [D] blitter.c:351-352 @ f0736b24) : chez
    // Hatari les cycles du blitter incrémentent le MÊME compteur que ceux du CPU,
    // celui que CycInt lit pour ses échéances. Ici deux chemins de facturation
    // coexistent et il ne faut créditer l'ordonnanceur QUE sur l'un des deux :
    //  · DANS le quantum (HOG ou callback PRE_START pendant une instruction) :
    //    l'horloge Moira inclut l'attente ; rebaseQuantumAndSync reverse cette
    //    avance et retire ces cycles du quantum restant avant le retour à Machine.
    //  · HORS quantum (callback Scheduler entre deux cpu.run()) : avancer aussi
    //    l'ordonnanceur, car aucun retour de Cpu68k::run ne facturera ces cycles.
    // L'invariant complet (discriminant Cpu68k::inRun) vit dans Bus::stealBusCycles
    // (A23) — le FDC (billDmaCycles) partage la même primitive.
    bus_.stealBusCycles(sched_, n);
    // Une tranche peut maintenant tourner DANS le quantum CPU. Préserver le
    // dispatch par accès de BL4 : reverser le temps, rebaser le quantum puis
    // servir les échéances franchies, sans compter ces cycles deux fois.
    // `true` : une fin de trame franchie par ces cycles enchaîne la trame suivante à
    // son heure (Scheduler::syncToRollingFrames).
    if (sched_ && bus_.cpu && bus_.cpu->inRun()) bus_.cpu->rebaseQuantumAndSync(true);
}

uint8_t Blitter::read8(uint32_t addr) {
    const uint32_t off = addr & 0x3F;
    // $FF8A3E/$FF8A3F : zone void du blitter (Hatari [D] ioMemTabSTE.c:199 @ f0736b24 = IoMem_VoidRead,
    // « No bus error here ») → lit 0xFF, pas la case reg_ (qui valait 0x00).
    if (off >= 0x3E) return 0xFF;
    // [B] Netlist ST-4082 : la validation de lecture ne dépend pas de UDS/LDS — un accès
    // octet relit le registre vivant (Hatari rend son tampon IoMem brut).
    return reg_[off];
}

void Blitter::write8(uint32_t addr, uint8_t v) {
    const uint32_t off = addr & 0x3F;
    // IoMem_bput stocke l'octet AVANT Blitter_CheckAccess_Byte [D] blitter.c:972 @ f0736b24 : l'écriture
    // rejetée reste donc relisible sans modifier le registre matériel.
    if (off < 0x3A) return;                // registre mot : strobe WW absent ([B] Netlist ST-4082 f.13)
    // Accès OCTET valides UNIQUEMENT pour les registres 8 bits HOP/LOP/contrôle/
    // skew ($FF8A3A-$FF8A3D) ; un accès octet à un registre MOT (halftone RAM,
    // adresses, incréments, endmasks, compteurs : $FF8A00-$FF8A39) est IGNORÉ,
    // comme sur le vrai blitter (cf. Hatari Blitter_CheckAccess_Byte [D] blitter.c:972 @ f0736b24). Les
    // écritures mot/long, elles, passent par write16/write32 (Bus). $FF8A3E/3F = void
    // (IoMem_VoidWrite) → ignorées aussi.
    if (off < 0x3A || off >= 0x3E) return;
    const bool wasBusy = reg_[0x3C] & 0x80;
    reg_[off] = v & regWriteMask(off);   // bits non câblés masqués À L'ÉCRITURE (cf. regWriteMask)
    if (off == 0x3C && !inSlice_) {
        // Écriture du registre contrôle ($FF8A3C) : BUSY (bit7) à 1 → démarre ou
        // REPREND ; à 0 pendant un transfert → PAUSE (le CPU peut arrêter le
        // blitter en non-hog, cf. [D] blitter.c:88 @ f0736b24 — état conservé, reprise au
        // prochain BUSY=1).
        // !inSlice_ : une écriture VENANT DU BLITTER lui-même (blit dont la
        // destination est sa propre zone registre) pose les octets et rien de plus,
        // comme chez Hatari où le contrôle ne relance jamais le transfert en direct.
        controlWritten(wasBusy);
    }
}

void Blitter::writeRegisters(uint32_t off, uint32_t value, unsigned bytes) {
    // [B] Netlist Atari du blitter (ST-4082 f.13, `WW` = écriture & UDS & LDS) : un
    // registre MOT ($FF8A00-$FF8A39) ne se charge que sur une écriture mot complète,
    // chaque mot indépendamment (les adresses source/destination comptent deux mots).
    // Les registres octet ($FF8A3A-$FF8A3D) se chargent sur leur seul strobe. Le
    // tampon IoMem d'Hatari (octets rejetés réutilisés à l'écriture suivante) n'a pas
    // d'équivalent dans le circuit (champ ioRaw_ retiré du format en v53).
    const uint32_t end = off + bytes;
    for (uint32_t pos = off; pos < end && pos < 0x3E; ++pos) {
        const uint8_t v = uint8_t(value >> (8 * (end - 1 - pos)));
        if (pos >= 0x3A) {
            reg_[pos] = v & regWriteMask(pos);
        } else if ((pos & 1) == 0 && pos + 1 < end) {
            const uint8_t lo = uint8_t(value >> (8 * (end - 2 - pos)));
            reg_[pos]     = v  & regWriteMask(pos);
            reg_[pos + 1] = lo & regWriteMask(pos + 1);
            ++pos;
        }
    }
}

// Écritures mot/long ATOMIQUES : on pose TOUS les octets, PUIS on démarre si le
// registre contrôle ($FF8A3C, offset 0x3C) faisait partie de l'écriture et porte le
// bit BUSY. Garantit que le skew ($FF8A3D) est en place avant le départ (cf.
// Blitter.hpp). Sinon « move.w …,$FF8A3C » lancerait le blit avec l'ancien skew
// → plan 0 décalé par rapport aux plans 1-3 (franges de couleur).
void Blitter::write16(uint32_t addr, uint16_t v) {
    const uint32_t off = addr & 0x3F;
    const bool wasBusy = reg_[0x3C] & 0x80;
    writeRegisters(off, v, 2);
    // X count ($FF8A36) : recharge x_count_reset latchée À CHAQUE écriture du
    // registre (Hatari Blitter_WordsPerLine_WriteWord, [D] blitter.c:1338-1350 @ f0736b24) — pas
    // seulement au départ du blit. La règle 0→65536 est portée par la
    // représentation 16 bits (0 ≡ 65536 via le bouclage, cf. start()).
    if (off <= 0x36 && off + 1 >= 0x37)
        xReset_ = uint16_t((reg_[0x36] << 8) | reg_[0x37]);
    // Y count ($FF8A38) : conversion 0→65536 latchée À L'ÉCRITURE (Hatari
    // Blitter_LinesPerBitblock_WriteWord [D] blitter.c:1356 @ f0736b24) — cf. yLatch_ (Blitter.hpp).
    if (off <= 0x38 && off + 1 >= 0x39) {
        const uint16_t y = uint16_t((reg_[0x38] << 8) | reg_[0x39]);
        yLatch_ = y ? y : 65536u;
    }
    if (off <= 0x3C && off + 1 >= 0x3C && !inSlice_)     // cf. write8 : pas de relance ré-entrante
        controlWritten(wasBusy);
}

void Blitter::write32(uint32_t addr, uint32_t v) {
    const uint32_t off = addr & 0x3F;
    const bool wasBusy = reg_[0x3C] & 0x80;
    writeRegisters(off, v, 4);
    // X count ($FF8A36) couvert par l'écriture longue → latch de x_count_reset
    // (cf. write16 / Hatari Blitter_WordsPerLine_WriteWord [D] blitter.c:1338 @ f0736b24).
    if (off <= 0x36 && off + 3 >= 0x37)
        xReset_ = uint16_t((reg_[0x36] << 8) | reg_[0x37]);
    // Y count ($FF8A38) couvert par l'écriture longue → latch 0→65536 (cf. write16).
    if (off <= 0x38 && off + 3 >= 0x39) {
        const uint16_t y = uint16_t((reg_[0x38] << 8) | reg_[0x39]);
        yLatch_ = y ? y : 65536u;
    }
    if (off <= 0x3C && off + 3 >= 0x3C && !inSlice_)     // cf. write8 : pas de relance ré-entrante
        controlWritten(wasBusy);
}

// [B] Atari, manuel du BLiTTER, § 4.6, p. PDF 16 (impr. 14) : la ligne d'interruption est « a
// duplicate of this bit » (BUSY). Le détail pendant l'écriture n'y est pas.
// Écriture CPU de l'octet de contrôle ($FF8A3C). Ligne INT (GPIP3) d'après le RTL
// de J. Cwik ([D] MiSTery stBlitter.sv:185-190 @ a00deb5b, « INTn = rBusy & !ctrlWr ») : elle suit
// BUSY, et BUSY est vu à 0 PENDANT l'écriture — une écriture en plein blit (relance
// « bset #7 » du non-hog) fait donc 1→0→1 et peut lever le canal 3. Non mesuré.
void Blitter::controlWritten(bool wasBusy) {
    if (wasBusy && bus_.mfp) bus_.mfp->setBlitterLine(true);
    if (reg_[0x3C] & 0x80) start();
    else if (midBlit_) pauseTransfer();
}

// -----------------------------------------------------------------------------
//  Démarrage / reprise (BUSY écrit à 1). Mode HOG : tout le transfert d'un coup,
//  CPU arrêté pour la durée totale. Non-hog : PRE_START puis 1re tranche de
//  64 accès, suivie de fenêtres CPU/blitter alternées via l'ordonnanceur.
// -----------------------------------------------------------------------------
void Blitter::start() {
    // [B] Atari, manuel du BLiTTER, § 4.2, p. PDF 12 (impr. 10) : X COUNT et Y COUNT,
    // « the maximum is 65536 designated by zero ».
    // Compteur X écrit à 0 = 65536 (cf. Hatari Blitter_WordsPerLine_WriteWord [D] blitter.c:1338 @ f0736b24) via
    // le bouclage 16 bits (fin de ligne à xCount==1) quand xReset_=0 ; la recharge
    // xReset_ (x_count_reset) est latchée À L'ÉCRITURE du registre $FF8A36, PAS
    // ici (cf. write16/write32). Côté Y, le compteur vivant est yLatch_ (0→65536
    // converti À L'ÉCRITURE du registre).

    // Transfert DÉJÀ terminé (y_count résiduel 0) : poser BUSY ne relance RIEN —
    // BUSY et HOG sont effacés (port fidèle [D] blitter.c:1433-1437 @ f0736b24). C'est le
    // protocole restart du driver blitter du TOS (re-set BUSY après chaque blit) :
    // l'ancien code relisait 0→65536 et relançait un blit de 65536 lignes qui
    // labourait toute la RAM (bureau TOS 1.06 STE scramblé au moindre redraw).
    if (!midBlit_ && yLatch_ == 0) {
        reg_[0x3C] &= ~(0x80 | 0x40);
        return;
    }
    // Ligne INT = BUSY (RTL Cwik) : haute pour un départ COMME pour une reprise.
    if (bus_.mfp) bus_.mfp->setBlitterLine(false);

    // Un (re)démarrage supplante la fenêtre CPU en cours (Hatari : l'écriture du
    // contrôle repasse en PRE_START sans attendre les accès CPU restants).
    bus_.blitterCountCpu = false;

    if (!midBlit_) {                       // vrai départ (pas une reprise de pause)
        haveFxsr_ = false;
        nfsrInt_  = false;
        haveSrc_  = false;                 // Blitter_FlushWordState [D] blitter.c:760 @ f0736b24(true) — état de mot vierge
        haveDst_  = false;
        midBlit_  = true;
        // Diag : NEOST_BLIT_TRACE=1 → un état des lieux par blit sur stderr (pendant
        // du « --trace blitter » d'Hatari ; cf. NEOST_PAL_TRACE pour la palette).
        static const bool blitTrace = neost::env::get("NEOST_BLIT_TRACE") != nullptr;
        if (blitTrace) {
            auto r16 = [&](uint32_t o) { return unsigned((reg_[o] << 8) | reg_[o + 1]); };
            neost::log::err("[BLIT] src=%06X dst=%06X x=%u y=%u hop=%u lop=%u ctrl=%02X skew=%02X\n",
                            unsigned(((r16(0x24) << 16) | r16(0x26)) & 0xFFFFFF),
                            unsigned(((r16(0x32) << 16) | r16(0x34)) & 0xFFFFFF),
                            r16(0x36), unsigned(yLatch_), reg_[0x3A] & 3u, reg_[0x3B] & 0xFu,
                            reg_[0x3C], reg_[0x3D]);
        }
    }

    // En HOG comme en partagé, PRE_START laisse encore tourner le CPU avant
    // arbitration (Hatari Blitter_Control_WriteByte [D] blitter.c:1393 @ f0736b24). Le verrou TAS et le crédit
    // de recouvrement sont donc gérés par les mêmes hooks CPU dans les deux modes.
    // Sans Scheduler, le banc de puce nue exécute immédiatement la tranche.
    if (sched_) {
        // Entrée en phase PRE_START : le compteur d'erreur repart de zéro (Hatari
        // Blitter_HOG_CPU_BusCountError = 0, [D] blitter.c:1457 @ f0736b24) — un accès volé dans
        // une fenêtre PÉRIMÉE (avant un restart/reprise) ne compte pas.
        busCountError_ = false;
        // Le délai matériel de demande du bus vaut 4 cycles BUS après la fin
        // de l'écriture. Le callback Moira est au milieu : il reste 2 cycles
        // CPU, soit 2 cycles bus à 8 MHz ou 1 à 16 MHz. Ne pas laisser les
        // quatre cycles d'écriture du CPU 8 MHz figés dans le domaine bus.
        // [A] Falcon030 de redpixel, Atari-Forum p484654, capture ID 15 (une seule occurrence) : BR↓ 4 horloges de
        // 16 MHz et BGACK↓ 8 après l'AS↓ de l'écriture de BUSY, donc 4 horloges après son cycle.
        const bool falcon16 = bus_.machine == MachineType::Falcon && (bus_.falconBusControl() & 0x04);
        const int delay = falcon16 && bus_.cpu && bus_.cpu->inRun() ? 2
                        : bus_.cpu && bus_.cpu->inRun()
                        ? kPreStartCycles + (bus_.cpu->megaSte16Mhz() ? 1 : 2)
                        : kStartDelayCycles; // écriture directe du banc, sans cycle CPU
        // Fenêtre de comptage plus courte que la latence : kResumeCountWindow après la fin de
        // l'écriture, soit le reste du cycle d'écriture plus 2 cycles (cf. kResumeCountWindow).
        const int window = falcon16 ? delay
                         : bus_.cpu && bus_.cpu->inRun() && !bus_.cpu->megaSte16Mhz()
                         ? 2 + kResumeCountWindow : delay;
        armPreStartWindow(sched_->liveNow(), window);
        sched_->schedule(Scheduler::BLITTER, sched_->liveNow() + delay);
    } else {
        onSlice();
    }
}

// Échéance Scheduler::BLITTER : transfert entier HOG ou 64 accès partagés — 63 si
// un accès CPU est tombé dans la fenêtre PRE_START (le blitter le compte à tort
// comme sien, cf. [D] blitter.c:69-79 @ f0736b24) — avec suspension MID-WORD si le budget tombe
// entre deux accès d'un même mot. Ici on est à une frontière d'événement : avancer
// l'horloge CPU (billCycles) retarde d'autant le prochain bloc d'exécution — le CPU
// « perd » arbitration + part du blitter, puis garde le bus pour 64 accès bus CPU
// RÉELS (comptés par noteCpuBusAccess, qui datera la tranche suivante).
void Blitter::onSlice() {
    // Chantier BL4 : les accès bus dispatchent désormais l'ordonnanceur (billCycles →
    // addStolenCycles → syncTo), donc un callback peut tourner PENDANT la tranche. Rien
    // ne réarme Scheduler::BLITTER dans cette fenêtre (l'échéance a été consommée avant
    // l'appel, et noteCpuBusAccess suppose un accès bus CPU, impossible ici), mais on
    // ne s'en remet pas à ce raisonnement : garde explicite, comme write8/write16.
    if (inSlice_) return;
    if (!(reg_[0x3C] & 0x80)) { clearPreStartWindow(); return; }   // pause/reset
    const bool falcon   = bus_.machine == MachineType::Falcon;
    const bool falcon16 = falcon && (bus_.falconBusControl() & 0x04);
    const int arbIn  = (bus_.machine == MachineType::MegaSte) ? 8 : falcon16 ? 2 : falcon ? 5 : 4;
    const int budget = (reg_[0x3C] & 0x40) ? -1
                     : kNonHogBusBlitter - (busCountError_ ? 1 : 0);
    busCountError_ = false;
    clearPreStartWindow();
    // Diagnostic des prises de bus : comparer les intervalles entre tranches
    // à Hatari, indépendamment de l'origine absolue liée au boot du TOS.
    static const bool startDiag = neost::env::get("NEOST_BLIT_START_DIAG") != nullptr;
    if (startDiag && sched_)
        neost::log::err("[BLSTART] %lld\n", (long long)sched_->liveNow());
    // Hatari invalide le cache AVANT les cycles d'arbitrage, même si un
    // événement tombe pendant ceux-ci et observe le cache.
    bus_.megaSteCacheFlushIfEnabled();
    billCycles(arbIn);                     // prise du bus, AVANT les accès (cf. start)
    sliceBus_ = 0;
    // [A] Falcon030 de redpixel, Atari-Forum p484654, captures ID 16 et 17, 24 346 concessions relues le
    // 2026-12-28 : premier AS↓ du blitter 5 horloges de 16 MHz après BGACK↓ (2 cycles et demi), premier
    // AS↓ du CPU 2 horloges après BGACK↑. [D] À 8 MHz (bit 2 de $FF8007 à 0) : dix horloges de 16 MHz à la prise,
    // et BGACK↑ à la fin du dernier accès. Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1), qui redonne les cinq à 16 MHz.
    half16_ = falcon16 ? 1 : 0;
    inSlice_ = true;
    const bool done = runSlice(budget);
    inSlice_ = false;
    static const bool endDiag = neost::env::get("NEOST_BLIT_START_DIAG") != nullptr;
    if (endDiag && sched_)
        neost::log::err("[BLEND] %lld\n", (long long)sched_->liveNow());
    billCycles(falcon ? 1 : kArbOut);    // restitution au CPU
    if (done) finishTransfer();            // Blitter_Start [D] blitter.c:871 @ f0736b24 : IRQ après arbitration
    if (!done) {
        // Part CPU non-hog : armer le comptage des accès bus CPU (port
        // BLITTER_PHASE_COUNT_CPU_BUS + CountBusCpu = 0, [D] blitter.c:937 @ f0736b24). Le CPU ne
        // reprend qu'après le stall facturé ci-dessus ; son 64ᵉ accès déclenchera
        // PRE_START (+4 cycles) via noteCpuBusAccess. (Ancien modèle : forfait de
        // 256 cycles, non-CE — le CPU « payait » sa part même sans toucher le bus.)
        cpuBusCnt_ = 0;
        bus_.blitterCountCpu = true;
    }
}

// 64ᵉ accès bus CPU de la fenêtre non-hog (appelé par les callbacks mémoire de
// Moira, cf. Cpu68k.cpp) : le blitter redemande le bus — phase PRE_START de 4
// cycles (fenêtre « 63 accès » armée), tranche suivante datée à now+4 (port
// Blitter_HOG_CPU_mem_access_after, [D] blitter.c:1616-1621 @ f0736b24).
void Blitter::noteCpuBusAccess(int64_t now) {
    if (++cpuBusCnt_ < kNonHogBusCpu) return;
    bus_.blitterCountCpu = false;
    cpuBusCnt_ = 0;
    busCountError_ = false;
    // [D] Mega STE à 16 MHz en partagé : ni le RTL ni un relevé (BLITTIME est tout en HOG), Hatari reste le seul témoin
    // (blitter.c:1603-1621 @ f0736b24).
    armPreStartWindow(now, bus_.cpu && bus_.cpu->megaSte16Mhz() ? kPreStartCycles : kResumeCountWindow);
    // [A] Falcon (mêmes captures) : BR↓ 3 horloges et BGACK↓ 7 après le dernier AS↓ du CPU, dont le
    // cycle en dure 4 ; il reste donc 3 horloges, arrondies à 2 cycles.
    const bool falcon16 = bus_.machine == MachineType::Falcon && (bus_.falconBusControl() & 0x04);
    if (sched_) sched_->schedule(Scheduler::BLITTER, now + (falcon16 ? 2 : kPreStartCycles));
    else onSlice();
}

// Fenêtre PRE_START [t, t+4) : pendant ces 4 cycles le bit BUSY est posé mais le
// blitter n'a pas encore le bus — il compte pourtant déjà les accès. Un accès bus
// CPU dans la fenêtre (signalé par les accès mémoire de Moira via Bus) lui
// vole un accès : la tranche suivante n'en fera que 63.
void Blitter::armPreStartWindow(int64_t now, int cycles) {
    bus_.blitterWinStart = now;
    bus_.blitterWinEnd   = now + cycles;
}

void Blitter::clearPreStartWindow() {
    bus_.blitterWinStart = bus_.blitterWinEnd = -1;
}

void Blitter::notePreStartCpuAccess() {
    NEOST_F("blitter.resume_window");
    busCountError_ = true;                 // port Blitter_HOG_CPU_BusCountError = 1
}

// PAUSE du transfert (BUSY effacé par le CPU pendant un blit non-hog) : l'état
// reste en place (reprise au prochain BUSY=1), la tranche datée est annulée et
// la fenêtre de comptage CPU désarmée (Hatari : phase COUNT_CPU_BUS → PAUSE).
void Blitter::pauseTransfer() {
    // BUSY à 0 → ligne INT basse (RTL Cwik) ; la reprise la relève dans start().
    // Hatari la laisse haute pendant la pause.
    if (bus_.mfp) bus_.mfp->setBlitterLine(true);
    clearPreStartWindow();
    busCountError_ = false;
    bus_.blitterCountCpu = false;
    if (sched_) sched_->cancel(Scheduler::BLITTER);
}

// Fin de transfert (yCount==0) : le blitter abaisse la ligne GPU_DONE (GPIP3,
// active bas) — le canal 3 est levé par le détecteur de FRONT du setter (règle
// AER, IPR posé seulement si IERB arme le canal), cf. Hatari Blitter_Start [D] blitter.c:871 @ f0736b24
// ligne 916. N'est atteint que sur Mega ST/STE/Mega STE (le blitter n'est
// câblé au bus que sur ces modèles → auto-gaté).
void Blitter::finishTransfer() {
    midBlit_ = false;
    // BUSY et GPU_DONE décrivent le même état matériel (manuel Atari,
    // « Bus accesses / Busy »). Les publier ensemble après restitution du
    // bus : runSlice a terminé les données, pas encore l'arbitrage.
    reg_[0x3C] &= uint8_t(~0xC0);   // BUSY et HOG effacés
    static const bool diag = neost::env::get("NEOST_BLIT_START_DIAG") != nullptr;
    if (diag && sched_)
        neost::log::err("[BLDONE] %lld\n", (long long)sched_->liveNow());
    if (bus_.mfp) bus_.mfp->setBlitterLine(true);
}

// -----------------------------------------------------------------------------
//  Transfert par tranche — port de Hatari Blitter_Step [D] blitter.c:777 @ f0736b24/ProcessWord. L'état de
//  reprise vit dans les registres relisibles (adresses, X/Y count, ligne
//  halftone) + les membres haveFxsr_/nfsrInt_/buffer_/busWord_ : une tranche
//  reprend exactement où la précédente s'est arrêtée. `maxBusAccesses` < 0 =
//  transfert complet (HOG) ; la découpe se fait à la frontière de MOT.
// -----------------------------------------------------------------------------
bool Blitter::runSlice(int maxBusAccesses) {
    auto rd16 = [&](uint32_t o) -> uint16_t { return uint16_t((reg_[o] << 8) | reg_[o + 1]); };
    auto wr16 = [&](uint32_t o, uint16_t w) { reg_[o] = uint8_t(w >> 8); reg_[o + 1] = uint8_t(w); };
    auto rd32 = [&](uint32_t o) -> uint32_t { return (uint32_t(rd16(o)) << 16) | rd16(o + 2); };
    auto s16  = [&](uint32_t o) -> int32_t  { return int16_t(rd16(o)); };

    const int      hop     = reg_[0x3A] & 3;
    const int      lop     = reg_[0x3B] & 0xF;
    const uint8_t  ctrl    = reg_[0x3C];
    const bool     smudge  = (ctrl & 0x20) != 0;
    const uint8_t  skewReg = reg_[0x3D];
    const int      skew    = skewReg & 0x0F;
    const bool     nfsr    = (skewReg & 0x40) != 0;   // NFSR = bit6 ($40)
    const bool     fxsr    = (skewReg & 0x80) != 0;   // FXSR = bit7 ($80)

    const int32_t  srcXinc = s16(0x20), srcYinc = s16(0x22);
    uint32_t       srcAddr = rd32(0x24) & 0xFFFFFE;
    const uint16_t em1 = rd16(0x28), em2 = rd16(0x2A), em3 = rd16(0x2C);
    const int32_t  dstXinc = s16(0x2E), dstYinc = s16(0x30);
    uint32_t       dstAddr = rd32(0x32) & 0xFFFFFE;
    const uint16_t xReset  = xReset_;
    uint16_t       xCount  = rd16(0x36);              // compteur VIVANT (relisible)
    int            yCount  = int(yLatch_);            // compteur Y VIVANT (0→65536 latché
                                                      // à l'écriture, cf. Blitter.hpp)
    int            htLine  = ctrl & 0x0F;             // ligne halftone courante

    // Registre à décalage source (32 bits) + dernier mot ayant transité sur le BUS.
    // Hatari : BlitterState.bus_word est mis à jour à CHAQUE accès bus du blitter —
    // lecture source, lecture destination ET écriture destination (cf. blitter.c
    // Blitter_ReadWord [D] blitter.c:430 @ f0736b24 l.440 / Blitter_WriteWord l.446). Le cas particulier NFSR
    // (Blitter_SourceFetch [D] blitter.c:497 @ f0736b24(true)) réinjecte ce bus_word dans le registre à décalage.
    // Au dernier mot d'une ligne NFSR la lecture source normale est SAUTÉE, donc le
    // dernier accès bus est la lecture (ou l'écriture) de la destination : c'est bien
    // CE mot qui est réinjecté, pas la dernière source. (Bug corrigé : on suivait
    // « lastSrc » = dernière source, d'où des pixels parasites sur les icônes GEM.)
    uint32_t buffer  = buffer_;     // persistance Hatari (pas de remise à 0 par blit)
    uint16_t busWord = busWord_;
    bool     haveFxsr = haveFxsr_;
    bool     nfsrInt  = nfsrInt_;
    // État du mot en cours (BlitterState d'Hatari) : permet la suspension MID-WORD
    // — la tranche rend le bus exactement au 64ᵉ accès, même entre la lecture et
    // l'écriture d'un même mot (BLITTER_CONTINUE_LATER_IF_MAX_BUS_REACHED [D] blitter.c:476 @ f0736b24).
    bool     haveSrc  = haveSrc_;
    bool     haveDst  = haveDst_;
    uint16_t dstWord  = dstWord_;
    // Budget atteint ? (testé APRÈS chaque accès bus, comme Blitter_ContinueNonHog [D] blitter.c:463 @ f0736b24)
    auto budgetHit = [&]() { return maxBusAccesses >= 0 && sliceBus_ >= maxBusAccesses; };

    auto srcShift = [&]() { if (srcXinc < 0) buffer >>= 16; else buffer <<= 16; };
    auto srcFetch = [&](bool nfsrOn) {
        const uint32_t w = nfsrOn ? busWord : (busWord = readWord(srcAddr));
        if (srcXinc < 0) buffer |= w << 16; else buffer |= w;
    };
    auto srcRead = [&]() -> uint16_t { return uint16_t(buffer >> skew); };
    auto halftoneWord = [&]() -> uint16_t {
        return smudge ? rd16(0x00 + (srcRead() & 15) * 2) : rd16(0x00 + htLine * 2);
    };
    auto computeHOP = [&]() -> uint16_t {
        switch (hop) {
            case 0: return 0xFFFF;
            case 1: return halftoneWord();
            case 2: return srcRead();
            default: return uint16_t(srcRead() & halftoneWord());
        }
    };

    while (yCount > 0) {
        const bool firstWord = (xCount == xReset);
        const uint16_t endMask = (firstWord || xReset == 1) ? em1
                               : (xCount == 1)              ? em3 : em2;
        if (firstWord) nfsrInt = false;

        // En SMUDGE la source indexe le demi-ton : elle se lit quel que soit le HOP, même 0.
        // [B] ST-4082, feuille 1 (4082.pdf, sha256 bfb30f91) : portes P1012/P1008, HOP<1> OU SMUDGE,
        // avec OP pour autre entrée. [D] stBlitter.sv bltControl @ a00deb5b, noHopSrc : idem.
        // [D] Hatari blitter.c @ f0736b24 ne lit pas la source en HOP 0 : écart consigné.
        const bool needSrc = LOP_USES_HOP[lop] && ((hop & 2) || smudge);

        // NFSR n'entre pas dans cette condition. [B] ST-4082, feuille 4 : la demande /FDR (P4022) ne
        // vient que des verrous « masque différent de $FFFF » des trois ENDMASK (P4009, P4018, P4024) ;
        // feuille 1, elle rejoint les XOR d'OP (P1004), et NFSR n'y supprime que la lecture de la
        // source (P1060, P1008). [D] stBlitter.sv @ a00deb5b, haveRmDest : idem ; banc `nfsr` de
        // run_stblitter_bench.py. Le manuel du BLiTTER (17 juin 1987, § 3, p. PDF 9) annonce un
        // read-modify-write au dernier mot même sous un masque plein : le schéma, postérieur
        // (15 sept. 1988) et plus près du silicium, ne le montre pas.
        const bool needDst = LOP_USES_DST[lop] || (endMask != 0xFFFF);

        // --- ProcessWord --- (chaque accès bus est suivi du test de budget : la
        // tranche peut se suspendre ICI, au milieu du mot — les drapeaux have*
        // feront sauter les étapes déjà faites à la reprise, cf. Blitter_ProcessWord [D] blitter.c:682 @ f0736b24)
        if (firstWord && fxsr && needSrc && !haveFxsr) {       // FXSR : lecture source extra
            srcShift(); srcFetch(false); srcAddr += srcXinc; haveFxsr = true;
            if (budgetHit()) break;
        }
        if (needSrc && !haveSrc && !nfsrInt) {                  // lecture source normale
            // L'adresse avance avec la lecture, relisible même si la tranche coupe le mot ici.
            // [D] stBlitter.sv bltCounters @ a00deb5b : updSrc au cycle de lecture ; banc read_live.
            srcShift(); srcFetch(false); haveSrc = true;
            srcAddr += (xCount == 1 || (xCount == 2 && nfsr)) ? srcYinc : srcXinc;
            if (budgetHit()) break;
        }
        // Lecture destination : met aussi à jour busWord (Blitter_ReadWord [D] blitter.c:430 @ f0736b24). Quand
        // needDst est faux, dstWord (rance) n'est jamais consommé — ni par le LOP
        // (LOP_USES_DST faux) ni par le masque (endMask plein).
        if (needDst && !haveDst) {
            dstWord = busWord = readWord(dstAddr); haveDst = true;
            if (budgetHit()) break;
        }
        // Cas particulier NFSR (1/2) : AVANT le LOP. Réinjecte busWord (= la dst qu'on
        // vient de lire, la source normale ayant été sautée) dans le registre source.
        if (nfsr && xCount == 1) { srcShift(); srcFetch(true); }

        const uint16_t hopv = computeHOP();
        uint16_t lopv;
        switch (lop) {
            case 0x0: lopv = 0;                          break;
            case 0x1: lopv = uint16_t( hopv &  dstWord); break;
            case 0x2: lopv = uint16_t( hopv & ~dstWord); break;
            case 0x3: lopv = hopv;                       break;
            case 0x4: lopv = uint16_t(~hopv &  dstWord); break;
            case 0x5: lopv = dstWord;                    break;
            case 0x6: lopv = uint16_t( hopv ^  dstWord); break;
            case 0x7: lopv = uint16_t( hopv |  dstWord); break;
            case 0x8: lopv = uint16_t(~hopv & ~dstWord); break;
            case 0x9: lopv = uint16_t(~(hopv ^ dstWord));break;
            case 0xA: lopv = uint16_t(~dstWord);         break;
            case 0xB: lopv = uint16_t( hopv | ~dstWord); break;
            case 0xC: lopv = uint16_t(~hopv);            break;
            case 0xD: lopv = uint16_t(~hopv |  dstWord); break;
            case 0xE: lopv = uint16_t(~hopv | ~dstWord); break;
            default:  lopv = 0xFFFF;                     break;
        }
        const uint16_t out = (endMask != 0xFFFF)
            ? uint16_t((lopv & endMask) | (dstWord & ~endMask)) : lopv;
        writeWord(dstAddr, out);
        busWord = out;                         // l'écriture dst met aussi à jour bus_word

        // Cas particulier NFSR (2/2) : APRÈS l'écriture. Hatari répète le shift+fetch
        // (blitter.c l.738-743) ; réinjecte le mot qu'on vient d'écrire. Sans FXSR le
        // registre source est conservé d'une ligne à l'autre, donc cette 2ᵉ passe doit
        // être fidèlement reproduite pour l'alignement du registre à décalage.
        if (nfsr && xCount == 1) { srcShift(); srcFetch(true); }

        // --- mise à jour compteurs/adresses ---
        if (xCount == 2 && nfsr) nfsrInt = true;
        if (xCount == 1) {                                 // fin de ligne
            haveFxsr = false;
            --yCount;
            xCount = xReset;
            dstAddr += dstYinc;
            htLine = (dstYinc >= 0) ? (htLine + 1) & 15 : (htLine - 1) & 15;
        } else {
            --xCount;
            dstAddr += dstXinc;
        }
        haveSrc = haveDst = false;   // mot achevé (Blitter_FlushWordState [D] blitter.c:760 @ f0736b24)
        if (budgetHit()) break;                 // 64ᵉ accès = l'écriture : tranche pleine
    }

    // État de reprise : registres relisibles (progression visible du CPU) + membres.
    buffer_ = buffer; busWord_ = busWord;   // persistance Hatari du registre à décalage
    haveFxsr_ = haveFxsr; nfsrInt_ = nfsrInt;
    // État du mot en cours (suspension mid-word) : sans cette sauvegarde, la reprise
    // REFERAIT la lecture source (double srcShift → pipeline skew corrompu, mots
    // perdus au bord des icônes GEM — bug débusqué à la fenêtre [BW] du walk-mouse).
    haveSrc_ = haveSrc; haveDst_ = haveDst; dstWord_ = dstWord;
    // Les compteurs d'adresse n'ont que 23 bits (A23-A1) : un incrément qui passe sous 0
    // ou au-delà de $FFFFFE reboucle dans les 16 Mo, il ne déborde pas dans un octet
    // haut. [D] stBlitter.sv:115,132,616 @ a00deb5b : srcAddr/dstAddr en [23:1], relus
    // { 8'h0, addr[23:16] }. readWord/writeWord masquaient déjà l'accès ; sans masque
    // ici, $FF8A24/$FF8A32 relisaient $FF/$01 au lieu du rebouclage.
    srcAddr &= 0xFFFFFE; dstAddr &= 0xFFFFFE;
    wr16(0x24, uint16_t(srcAddr >> 16)); wr16(0x26, uint16_t(srcAddr));
    wr16(0x32, uint16_t(dstAddr >> 16)); wr16(0x34, uint16_t(dstAddr));
    wr16(0x36, xCount);
    wr16(0x38, uint16_t(yCount));          // 65536 → 0 (16 bits) : readback fidèle au matériel
    yLatch_ = uint32_t(yCount);            // compteur vivant (résiduel SANS re-conversion)

    // Mettre à jour la ligne halftone, en maintenant BUSY/HOG pendant la
    // restitution du bus. finishTransfer publiera la fin avec GPU_DONE.
    reg_[0x3C] = uint8_t(0x80 | (ctrl & 0x70) | (htLine & 0x0F));
    return yCount == 0;
}
