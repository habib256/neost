// =============================================================================
//  Mfp.hpp — MC68901 (Multi-Function Peripheral) de l'Atari ST.
//
//  [B] MC68901 § 1 p. 1-2 : 4 timers, GPIP, USART. [B] IPL 6 sur ST : Spéc. ST 1986 § 10, PDF p. 33 (p. 31).
//  Le MFP est le contrôleur d'interruptions vectorisées du ST (4 timers, GPIP,
//  USART). Toutes les IRQ "intelligentes" passent par lui et ressortent en
//  IPL 6 vers le 68000. Le modèle est quasi 1:1 avec `mfp.c` d'Hatari :
//    - les QUATRE timers A-D, en mode délai (datés par le Scheduler) comme en
//      event-count (Timer A sur XSINT, Timer B sur le Display-Enable vidéo) ;
//    - le GPIP complet avec sa machine de fronts AER/DDR (gpipSetLine /
//      gpipUpdateInterrupt = port de MFP_GPIP_Set_Line_Input) ;
//    - l'USART (RS-232 : débit, RxFull/TxEmpty, injection hôte modem) ;
//    - la logique d'interruption complète : IER/IPR/IMR/ISR + registre vecteur
//      (VR), modes auto / "software end-of-interrupt", et le cycle IACK.
//
//  [B] MC68901 Table 3-1 p. 3-1, Fig. 3-1 p. 3-2, Fig. 3-4 p. 3-4 :
//  Numéro de canal = numéro de source MFP (0..15). Vecteur = (VR & 0xF0) | canal.
//  Registre A = sources 8..15 (bits 0..7), registre B = sources 0..7 (bits 0..7).
//
//  Références de grade B de ce fichier et de Mfp.cpp, en pages imprimées :
//    « MC68901 § x p. n-m » : MC68901 Advance Information (Motorola, janv. 1984),
//      extern/datasheets/MC68901_Jan84.pdf (sha256 5441a092).
//      Page du PDF : 1-1 = 8, 2-1 = 10, 3-1 = 18, 4-1 = 24, 5-1 = 26, 6-1 = 32, 7-1 = 40.
//    « MK68901 p. n » : MK68901 (SGS-Thomson), extern/datasheets/MK68901.pdf (sha256 8a032fa1).
//    « MC68HC901 § x » : MC68HC901 User's Manual (Motorola, version CMOS),
//      extern/mistery/doc/MC68901UM.pdf (sha256 b24db5d2).
//  Ces documents se contredisent sur trois points, signalés sur place : VR au reset,
//  canaux I3/I4 en event-count, premier délai après un changement de prescaler.
//
//  Câblage des cartes, lu sur image, dans extern/datasheets sauf mention (sha256 entre parenthèses) :
//    « Spéc. ST 1986 » : Atari, Engineering Hardware Specification, 7 janvier 1986 (93b1670a) ;
//    « schéma 520ST » : C070231 rév. M, f. 1 (cabf194b) ; « 1040ST » : C070787 rév. C, f. 1 (fbb75588) ;
//    « Mega ST » : C100166 rév. 9, f. 2, PDF p. 4 (40e9e827) ;
//    « STE » : C300780-001 rév. A, f. 2, extern/mistery/doc (408a1394) ;
//    « Mega STE » : rév. 2, 25 avril 1990, f. 3 (db281030) ;
//    « Addendum STE » : STE Developer Addendum, 25 mai 1989 (e7797ba8).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <deque>

#include "core/Pacing.hpp"
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"

class Mfp {
public:
    // [B] MC68901 Table 3-1 p. 3-1 : numéro et priorité de chaque canal.
    // [B] Câblage ST des lignes GPIP : Spéc. ST 1986 § 10, PDF p. 33 (p. 31), I0 à I7 ; mêmes entrées sur les
    // schémas 520ST, 1040ST, Mega ST et STE.
    static constexpr int SRC_DCD    = 1;   // RS232 DCD (GPIP1)
    static constexpr int SRC_CTS    = 2;   // RS232 CTS (GPIP2)
    static constexpr int SRC_GPU    = 3;   // Blitter GPU_DONE (GPIP3) — Mega ST/STE/Mega STE
    static constexpr int SRC_TIMERD = 4;   // Timer D (RS232 baud / délai)
    static constexpr int SRC_TIMERC = 5;   // tic système 200 Hz (délai)
    static constexpr int SRC_ACIA   = 6;   // clavier/MIDI (GPIP4)
    static constexpr int SRC_FDC    = 7;   // FDC/DMA disquette (GPIP5)
    static constexpr int SRC_TIMERB = 8;   // Timer B (synchro vidéo / event-count)
    static constexpr int SRC_TXERR  = 9;   // USART Transmit Error (underrun)
    static constexpr int SRC_TXEMPTY = 10; // USART Transmit Buffer Empty (RS232)
    static constexpr int SRC_RXERR  = 11;  // USART Receive Error (overrun, etc.)
    static constexpr int SRC_RXFULL = 12;  // USART Receive Buffer Full (RS232)
    static constexpr int SRC_TIMERA = 13;  // Timer A (souvent musique/délai)
    static constexpr int SRC_RI     = 14;  // RS232 Ring Indicator (GPIP6)
    static constexpr int SRC_GPIP7  = 15;  // GPIP7 : moniteur XOR XSINT son DMA (STE)

    // Branche l'ordonnanceur : le MFP y date lui-même ses timers en mode délai
    // (Timer A/C/D) à partir de leurs registres prescaler/données.
    int timerCOutputDivider() const;
    bool setTtGpipLine(unsigned bit, bool high);
    void setScheduler(Scheduler* s, bool secondTtMfp = false) { sched_ = s; secondTtMfp_ = secondTtMfp; }
    // Liaison vidéo non persistée : appelée avant changement AER3, pour servir
    // l'ancien front DE puis repositionner le prochain ([D] mfp.c:2742-2813 @ f0736b24).
    void setTimerBEdgeSink(std::function<void(bool)> sink) { timerBEdgeSink_ = std::move(sink); }
    // [B] MC68901 Fig. 5-3 p. 5-6 : mode pulse des timers A/B (TxCR 9-15).
    // [B] TBI = DE : schémas 520ST, 1040ST, Mega ST, STE. Machine pilote TBI tant que le sink est à vrai.
    void setTbiPulseSink(std::function<void(bool)> sink) { tbiPulseSink_ = std::move(sink); }
    bool timerPulseMode(int timer) const;
    bool tbiTracked() const { return tbiTracked_; }
    void setTbiLine(bool level, int64_t when);
    void setTbiLevelQuiet(bool level) { tbi_ = level; }   // niveau courant, sans front

    // RESET matériel du MFP (port de MFP_Reset, [D] mfp.c:519-569 @ f0736b24). Remet à zéro les
    // registres d'interruption (GPIP/AER/DDR, IER/IPR/IMR/ISR, VR), les timers (mode,
    // recharge, compteurs, backing store) et annule les échéances en attente → plus
    // d'IRQ Timer A / GPIP7 « fantôme » survivant à un reset à chaud. NE TOUCHE PAS aux
    // propriétés machine/fixture (moniteur, son DMA, bouclage) ni aux lignes d'ENTRÉE
    // pilotées par les autres puces (reforcées à la lecture, puces resynchronisées).
    // Mise sous tension : efface en plus TxDR, compteurs, UDR et TSR, que la broche
    // préserve ([B] MC68901 § 2.2.3 p. 2-8) — cf. Mfp::resetChip.
    void reset();

    // RESET par la broche du MFP, que /RESET du 68000 pilote (customreset → MFP_Reset_All,
    // [D] mfp.c:519-569 @ f0736b24). [B] MC68901 § 2.2.3 p. 2-8 : registres d'interruption,
    // contrôles des timers, SCR/UCR/RSR effacés, USART arrêté ; TxDR, compteurs, UDR et TSR
    // (hors TE) préservés. Divergence avec Hatari, qui efface TxDR et ne touche pas à
    // l'USART. XSINT et les lignes RS232 en entrée, pilotées par d'autres puces, restent.
    // reset() (reset MACHINE) l'appelle puis élargit.
    void resetChip();

    // Partie entière de la période en CYCLES CPU d'un timer (0..3 = A/B/C/D) en
    // mode délai, ou 0 s'il est arrêté/event-count. La planification conserve en
    // interne les 8 bits fractionnaires (comme CYCINT_SHIFT d'Hatari), donc les
    // rechargements successifs ne dérivent pas de cette valeur arrondie.
    // `fromCounter` : période calculée depuis le COMPTEUR courant
    // (démarrage/continuation) plutôt que depuis la valeur de RECHARGE.
    int64_t timerPeriodCycles(int timer, bool fromCounter) const;
    void    scheduleTimer(int timer);
    // Programme l'échéance d'un timer (mode délai) à `anchor + période`. `anchor` =
    // horloge live pour une programmation fraîche, ou l'échéance servie pour une
    // replanification périodique anti-dérive (cf. onTimerExpire / PendingCyclesOver).
    void    scheduleTimerAt(int timer, int64_t anchor, bool fromCounter);

    // Contrôle BRUT d'un timer (TACR/TBCR 0-15, moitiés de TCDCR 0-7).
    int     timerCtrl(int timer) const;
    // [B] MC68901 Fig. 5-3 p. 5-6 : l'arrêt garde le compteur et perd le reste du prescaler.
    // Écriture d'un registre de contrôle (port des MFP_TimerXCtrl_WriteByte,
    // [D] mfp.c:3176-3187 @ f0736b24) :
    // valeur inchangée → aucun effet (ne redate PAS un timer qui court) ; arrêt
    // d'un délai → fige le compteur courant (relisible, continuation possible) ;
    // démarrage → échéance calculée depuis le COMPTEUR (pas la recharge).
    void    writeTimerCtrl(int timer, uint8_t newCtrl);
    // [B] MC68901 Jan. 1984 Fig. 5-3 p. 5-6/5-7 : fige le compteur vivant,
    // y compris sa dernière valeur 1 (divergence Hatari documentée dans Mfp.cpp).
    // tickLatched (arrêt par TxCR = 0) : un décompte déjà engagé par le prescaler a lieu
    // quand même ([D] MiSTery mfp_timer.v:145-177 @ a00deb5, cf. Mfp.cpp).
    void    storeStoppedCounter(int timer, int64_t when, bool tickLatched = false);
    // Référence du compteur (backing store) d'un timer.
    uint8_t& timerCounterRef(int timer);

    // Valeur lue dans le registre de données d'un timer (0..3 = A/B/C/D). En mode
    // DÉLAI actif, renvoie le COMPTEUR VIVANT (décompté depuis l'écriture, calculé
    // d'après les cycles restants avant l'IRQ) et non la valeur de recharge — port
    // de MFP_ReadTimer_AB/CD (Hatari). En event-count (A/B) ou à l'arrêt, le
    // compteur suivi (taCounter_/tbCounter_) ou la recharge convient déjà.
    // [D] Hatari mfp.c:1552-1561 @ f0736b24.
    // ⚠ [B] MC68901 § 5.2.1 p. 5-5 et MK68901 p. 10 : la lecture rend le compteur capturé au dernier
    // front montant de DS, pas à l'accès en cours ; [D] mfp_timer.v:88-92 @ a00deb5b suit la fiche.
    // Ce code rend le compteur à l'accès en cours : écart non corrigé.
    uint8_t readTimerData(int timer) const;
    // Compteur vivant (1..256) d'un délai à `remSub` sous-cycles CPU (×256) de son
    // échéance, prescaler `div`, période partie de `start` (1..256). Cf. Mfp.cpp.
    int liveTimerCount(int64_t remSub, int div, int start) const;

    // Horloge des timers face au CPU (TODO « Phase de l'horloge du MFP au reset » et
    // « Horloges NTSC et quartz STF »). Le MFP a son propre quartz (2,4576 MHz) : le
    // rapport CPU/MFP vaut cpuHz/2 457 600, réduit (31 333/9 600 au défaut). `phase64`
    // (0..63) place le front 0 de cette horloge à phase64/64 de cycle MFP après le cycle
    // CPU 0 ; 0 = grille historique (front 0 au cycle 0). Configuration de session, hors
    // save-state : portée par l'en-tête des états (Machine::sessionConfig).
    static constexpr int kPhaseSteps = 64;
    void setClock(int64_t cpuHz, int phase64);
    int64_t clockNum() const { return clkNum_; }
    int64_t clockDen() const { return clkDen_; }
    int     clockPhase64() const { return clkPhase64_; }
    // Date CPU (×256, arrondie au-dessus) du premier front d'horloge MFP ≥ `anchor`.
    int64_t firstEdgeSubAtOrAfter(int64_t anchor) const;
    // Échéance atteinte : lève l'IRQ du timer et le replanifie (mode délai).
    void    onTimerExpire(int timer);

    // Événement HBLANK (une fois par ligne) : fait décompter Timer B en mode
    // event-count. TOS 1.x s'en sert pour se synchroniser à l'écran au boot.
    // [B] Le signal compté est DE (TBI) : Spéc. ST 1986 § 5.2, PDF p. 16 (p. 14).
    // [C] TOS 1.04 UK $FC0DC2-$FC0DFA : TBDR = $F0, TBCR = 8, attend le compte 1 puis 616 lectures égales ;
    // même séquence en TOS 1.00 UK $FC0CE4 et 1.62 UK $E00F5E.
    void hblank();
    void hblankAt(int64_t when);
    // Mode event-count du Timer B ($FFFA1B bits 0-3 = 8) : DE est alors compté.
    bool timerBEventCount() const { return (tbcr_ & 0x0F) == 0x08; }

    // [B] MC68901 § 5.1.3 p. 5-4 : le bit 3 d'AER choisit le front actif de TBI.
    // [D] Position DE+24 : Hatari mfp.c:2737-2740 @ f0736b24 et [D] video.c:3179-3188 @ f0736b24.
    // Front compté par Timer B en event-count (AER bit3 de $FFFA03) : 0 = FINS de
    // ligne (défaut, DE_end+24), 1 = DÉBUTS de ligne (DE_start+24) — cf. Hatari
    // Video_TimerB_GetPosFromDE (« Seven Gates of Jambala »). Le compte (1/ligne
    // visible) est inchangé ; seule la POSITION du tic dans la ligne change.
    bool timerBStartOfLine() const { return (aer & 0x08) != 0; }

    // [B] MC68901 § 5.1.3 p. 5-3 et p. 5-4 : front selon AER GPIP4, recharge au passage par 01 ;
    // § 5.1.1 p. 5-2 : 00 vaut 256. [B] TAI = « DMA sound active » sur STE, front partagé avec I4 : Addendum STE p. 24.
    // [D] Hatari mfp.c:1228-1262 @ f0736b24.
    // Ligne d'entrée TAI du Timer A (sur STE = ligne XSINT du son DMA, niveau HAUT
    // pendant une trame). Port de MFP_TimerA_Set_Line_Input : en event-count (TACR
    // bits0-3 == 0x08), on compte sur le FRONT sélectionné par l'AER GPIP4 (bit4) —
    // par défaut AER bit4=0 → on compte les transitions vers 0 (= fins de trame son
    // DMA). À 1, le compteur recharge (TADR) et lève l'IRQ Timer A (canal 13) ; sinon
    // il décrémente (data reg 0 = 256 via le wrap). Sert au double-buffering audio STE.
    void timerA_setLineInput(bool bit);

    uint8_t read8(uint32_t addr);
    void    write8(uint32_t addr, uint8_t v);

    // Sert les timers délai ÉCHUS avant l'accès registre en cours (≙ MFP_UpdateTimers,
    // [D] mfp.c:681 @ f0736b24). Sans lui, un acquittement d'ISR peut travailler sur un ISR périmé —
    // le cas « Super Hang On » nommé par Hatari, cf. Scheduler::runMfpTimersTo.
    void updateTimers();

    // Élection GROUPÉE de l'IRQ (≙ MFP_UpdateNeeded / MFP_UpdateIRQ, [D] mfp.c:1125 @ f0736b24 et
    // [D] newcpu.c:3005,5509 @ f0736b24…). Une ENTRÉE d'interruption ne déclenche PAS l'élection : elle
    // pose seulement son bit pending et sa date, puis marque l'élection « à faire ».
    // L'élection voit ainsi TOUTES les entrées d'une même instruction : le canal suit la
    // priorité fixe ([B] MC68901 § 3.1), le front IRQ la plus ancienne (earliestEligible).
    // Hatari : « we must call MFP_UpdateIRQ() only later […] when all inputs were
    // received, to choose the oldest input's event time ». Une ÉCRITURE registre, elle, élit
    // immédiatement avec le cycle d'écriture (cf. write8).
    // NON SÉRIALISÉ À DESSEIN : transitoire à l'intérieur d'une instruction, et toujours
    // consommé par le calcul d'IPL qui suit tout dispatch. La sérialiser imposerait un
    // bump du format de save-state pour un drapeau qui vaut faux à toute frontière.
    void flushIrqUpdate();
    // Pendant un LOT DE DISPATCH, l'élection est SUSPENDUE : les entrées s'accumulent et
    // `flushIrqUpdate()` ne tranche pas. Machine l'arme sur les bornes du Scheduler.
    // Hors lot, le flush reste immédiat au calcul d'IPL — un raise venu d'un chemin qui
    // ne passe pas par le dispatch (écriture bus d'une autre puce) ne peut donc pas
    // rester non élu.
    void setInDispatch(bool b) { inDispatch_ = b; }

    // Fin d'accès d'une ÉCRITURE registre MFP (cf. Mfp.cpp) : c'est cet instant qui
    // date une IRQ née de l'écriture, pas le début de l'accès.
    int64_t writeEventTime() const;
    bool    irqUpdateNeeded_ = false;   // cf. flushIrqUpdate (non sérialisé)
    bool    inDispatch_ = false;        // cf. setInDispatch (non sérialisé, transitoire)
    // Décalage « début → fin » d'un accès MMIO, en cycles bus (cf. Cpu68k::cyclesIntoInstr :
    // Moira a déjà facturé le SYNC(2) de tête, la fin d'accès est donc à +2).
    // [B] C'est la fin qui compte : Mostek MK68901 (déc. 1982, SHA-256 3598c321…), p. 16, « After the MK68901 asserts
    // DTACK, the CPU negates DS. At this time, the MFP latches the data bus and writes the contents into the
    // appropriate register ».
    // Verrou d'A/B : NEOST_MFP_WRITE_END (défaut 2 ; =0 restaure l'ancienne datation).
    static int64_t mmioWriteEnd();

    // Auto-test DÉTERMINISTE du MFP : (a) bits d'ENTRÉE GPIP forcés à la lecture
    // (moniteur bit7, FDC bit5, ACIA bit4 en wire-OR) ; (b) détection de FRONT
    // (gpipSetLine lève le canal seulement sur le front sélectionné par l'AER, ligne en
    // ENTRÉE) ; (c) Timer B event-count fin/début de ligne selon AER bit3. Sans boot ni
    // ordonnanceur temps réel. Renvoie true si OK ; détaille sur stderr. Appelé par
    // neost-headless --mfp-selftest.
    bool mfpSelfTest();

    // Sérialisation save-state SYMÉTRIQUE (save ET load). Défini INLINE pour l'accès
    // aux membres privés. Transfère TOUT l'état runtime : registres MMIO, état des
    // timers (compteurs vivants + recharges), USART/série, latches d'interruption
    // (IPR/ISR + chronologie pendingTime_), lignes d'ENTRÉE GPIP et champs dérivés
    // persistants. NE TOUCHE PAS aux liaisons moteur (sched_, serialSink_) ni aux
    // static/constexpr. Note : le MFP n'a PAS de FIFO série (deque) — buffer 1 octet
    // ([B] MC68901 § 6.2 p. 6-2).
    // Fin de caractère TX : sortie hôte et bouclage, puis transfert TDR→TSR.
    // Deux registres au plus, sans FIFO ([B] MC68901 § 6.3 p. 6-6) ; le TDR plein est écrasé par UDR.
    // [F] Écrasement : fiche muette, tranché par une écriture UDR à BE=0 sur vrai MFP.
    // Le transport sans Scheduler conserve le raccourci instantané des fixtures.
    void onSerialTxEvent();
    void serialize(StateArchive& ar, bool hasSyncFill = true) {
        // --- Registres d'interruption exposés au débogueur (publics) -----------------
        ar(gpip); ar(aer); ar(ddr);
        if (secondTtMfp_) ar(ttGpipInput_);
        ar(iera); ar(ierb);
        ar(ipra); ar(iprb);
        ar(imra); ar(imrb);
        ar(isra); ar(isrb);
        ar(vr);

        // --- Lignes d'ENTRÉE GPIP + fixtures machine (persistent inter-trame) ---------
        ar(aciaLineKbd_); ar(aciaLineMidi_);
        ar(fdcLine_);
        ar(gpuLine_);
        ar(colorMonitor_);
        ar(hasDmaSound_);
        ar(xsint_);
        ar(busyLine_);
        ar(ctsLine_);
        ar(dcdLine_);
        ar(riLine_);

        // --- USART / réception série (buffer 1 octet, pas de FIFO) --------------------
        ar(rxByte_);
        ar(rxFull_);
        ar(rxOverrun_);
        ar(rxPendingOverrun_);
        ar.check(!rxPendingOverrun_ || (rxFull_ && !rxOverrun_), "Mfp::pending RX overrun");
        ar(rxBreakLine_); ar(rxBreakAcked_); ar(rxBreakPending_);   // v66 : BREAK reçu en bouclage
        ar.check(!rxBreakPending_ || rxFull_, "Mfp::pending RX break");
        // loopback_ (bouchon RS-232) N'EST PLUS sérialisé depuis v51 : propriété de
        // banc posée par le frontal, comme les bouchons MIDI (MidiAcia) et SCC.

        // --- Timers B/C/D : mode, recharge et compteurs figés ------------------------
        ar(tbcr_); ar(tbReload_); ar(tbCounter_);
        ar(tcCounter_); ar(tdCounter_);

        // Échéances absolues en sous-cycles CPU (1/256) : la fraction MFP→CPU doit
        // survivre au save/load, sinon la grille du timer saute d'un cycle après la
        // reprise et peut déplacer une IRQ raster ou musicale.
        ar(timerDueSub_);
        for (int i = 0; i < 4; ++i)
            ar.check(timerDueSub_[i] >= 0 && timerDueSub_[i] <= INT64_MAX - 255,
                     "Mfp::timerDueSub_ hors bornes");

        // --- Timer A event-count (ligne TAI = XSINT son DMA STE) ---------------------
        ar(taReload_); ar(taCounter_);
        ar(tai_); ar(tbi_); ar(tbiTracked_);
        // Un état d'avant ce câblage porte TAI à 0 sur ST : la broche suit BUSY, relu plus haut.
        if (ar.loading() && taiIsBusy_) tai_ = !busyLine_;

        // --- Backing store des registres timer/USART ($FF..) -------------------------
        ar(timer_);   // C-array uint8_t[0x40]

        // --- Signal IRQ daté (chronologie + délai de propagation) --------------------
        ar(irq_);
        ar(irqTime_);
        ar(currentInt_);
        ar(pendingTime_);      // C-array int64_t[16]
        ar(pendingTimeMin_);
        // Dates forgées : updateIrq calcule irqTime_ + kIrqDelayToCpu, et irqTime_ vient
        // de earliestEligible() — kNever si un bit pendant n'a pas de date. raiseAt pose
        // toujours bit ET date : un pendant sans date finie n'existe que dans un fichier
        // forgé (débordement signé relevé par UBSan, fuzz du 2026-11-16). Bornes larges,
        // elles ne visent que l'absurde.
        ar.check(irqTime_ > -(1LL << 62) && irqTime_ < (1LL << 62), "Mfp::irqTime_ hors bornes");
        for (int s = 0; s < 16; ++s) {
            const uint8_t ipr = s >= 8 ? ipra : iprb;
            if (ipr & (1u << (s & 7)))
                ar.check(pendingTime_[s] > -(1LL << 62) && pendingTime_[s] < (1LL << 62),
                         "Mfp::pendingTime_ d'une source pendante hors bornes");
        }

        // --- Config USART effective (dérivée du Timer D / UCR) -----------------------
        ar(serialBaud_);
        ar(serialUcr_);
        ar(serialClockFactor_);
        ar(serialRxMask_);
        ar.check(serialRxMask_ == 0xFF || serialRxMask_ == 0x7F ||
                 serialRxMask_ == 0x3F || serialRxMask_ == 0x1F,
                 "Mfp::serialRxMask_");
        ar.check(serialClockFactor_ > 0 && serialClockFactor_ <= 819200,
                 "Mfp::serialClockFactor_");
        ar.check(serialBaud_ >= 0 && serialBaud_ <= 307200, "Mfp::serialBaud_");

        // --- File RX côté hôte (v10) : deque via vector, comme MidiAcia --------------
        {
            std::vector<uint8_t> q(hostRx_.begin(), hostRx_.end());
            ar.vec(q);
            if (ar.loading()) {
                ar.check(q.size() <= kHostRxMax, "Mfp::hostRx_ au-delà de kHostRxMax");
                hostRx_.assign(q.begin(), q.end());
            }
        }
        ar(serialTxBusy_); ar(serialTxFull_); ar(serialTxUnderrun_); ar(serialTxEnd_);
        ar(serialTxKind_);
        ar.check(serialTxKind_ <= (hasSyncFill ? 3 : 2), "Mfp::serialTxKind_");
        ar.check(serialTxKind_ == 0 || serialTxBusy_, "Mfp::serialTxKind_ sans échéance");
        ar(serialTxByte_); ar(serialTxHolding_);
        ar(serialTxCycle_); ar(serialTxRemainder_); ar(serialTxDivisor_);
        ar(serialTxFrameClearCycle_);
        ar.check(serialTxFrameClearCycle_ >= 0 &&
                 serialTxFrameClearCycle_ <= INT64_MAX - 1000000000,
                 "Mfp::serialTxFrameClearCycle_");
        ar(serialTxUnderrunClearCycle_);
        ar.check(serialTxUnderrunClearCycle_ >= 0 &&
                 serialTxUnderrunClearCycle_ <= INT64_MAX - 1000000000,
                 "Mfp::serialTxUnderrunClearCycle_");
        ar.check(serialTxCycle_ >= 0 && serialTxCycle_ <= INT64_MAX - 1000000000,
                 "Mfp::serialTxCycle_");
        ar.check(serialTxDivisor_ > 0 && serialTxDivisor_ <= 2457600,
                 "Mfp::serialTxDivisor_");
        ar.check(serialTxRemainder_ >= 0 && serialTxRemainder_ < serialTxDivisor_,
                 "Mfp::serialTxRemainder_");
        ar(serialRxArmed_);
        ar(serialRxCycle_);
        ar(serialRxRemainder_);
        ar(serialRxDivisor_);
        ar.check(serialRxCycle_ >= 0 && serialRxCycle_ <= INT64_MAX - 200000000,
                 "Mfp::serialRxCycle_");
        ar.check(serialRxDivisor_ > 0 && serialRxDivisor_ <= 2457600,
                 "Mfp::serialRxDivisor_");
        ar.check(serialRxRemainder_ >= 0 && serialRxRemainder_ < serialRxDivisor_,
                 "Mfp::serialRxRemainder_");
    }

    // Lignes d'interruption des DEUX ACIA (clavier ET MIDI), câblées en WIRE-OR
    // sur la MÊME entrée GPIP4 (active BAS). [B] Schémas 520ST, 1040ST, Mega ST, STE : IRQ des deux 6850 réunies
    // vers I4, rappel au +5 V.
    // TT : [B] schéma TT030/32 C301762-001 (7 mai 1990, SHA-256 e9c28f0e…), f. 3 : IRQ (br. 7)
    // de U300 (MIDI) et de U301 (clavier) réunies, R306 2,2 k au +5 V, vers IO4 (br. 29) du
    // MFP-ST, sans autre destination.
    // Chaque ACIA a sa propre ligne : GPIP4 reste asserté (bit4=0) tant que l'UNE
    // OU l'AUTRE a un octet en attente — sinon un MIDI inactif effaçait une IRQ
    // clavier pendante (clobber).
    // [C] TOS 1.04 UK $FC3AEC-$FC3B10 : le traitant sert les deux ACIA, recommence tant que GPIP bit 4 = 0, et
    // n'efface son bit in-service qu'ensuite.
    // [B] MC68901 § 2.1.5 p. 2-3, § 4.2.2 p. 4-1 ; MK68901 p. 18 : canaux déclenchés par front.
    // Chaque setter applique la règle de FRONT d'Hatari ([D] MFP_GPIP_Set_Line_Input, mfp.c:1180 @ f0736b24) :
    // le canal GPIP correspondant n'est levé QUE sur une transition du pin dont le
    // nouveau niveau égale le bit AER (DDR=entrée exigé) — les appelants ne doivent
    // PAS appeler raise() eux-mêmes (sinon IPR reposé sans front réel : une ligne
    // déjà basse — wire-OR ACIA, INTRQ maintenue — regénérerait des IRQ fantômes).
    void setAciaLineKbd (bool active) { gpipSetLine(aciaLineKbd_,  active); }
    void setAciaLineMidi(bool active) { gpipSetLine(aciaLineMidi_, active); }
    // Front série servi en retard : conserver son échéance sans court-circuiter
    // le détecteur AER/DDR ni le wire-OR des deux ACIA.
    void setAciaLineKbdAt(bool active, int64_t when) {
        if (aciaLineKbd_ == active) return;
        const uint8_t before = gpipInput();
        aciaLineKbd_ = active;
        gpipUpdateInterruptAt(before, gpipInput(), aer, aer, when);
    }
    void setAciaLineMidiAt(bool active, int64_t when) {
        if (aciaLineMidi_ == active) return;
        const uint8_t before = gpipInput();
        aciaLineMidi_ = active;
        gpipUpdateInterruptAt(before, gpipInput(), aer, aer, when);
    }
    // Alias de compatibilité (l'ancienne API ne pilotait qu'une seule ligne).
    void setAciaLine(bool active) { setAciaLineKbd(active); }

    // [B] Ligne d'interruption du FDC sur GPIP5 (active BAS), NON-OU de INTRQ et de l'IRQ du disque dur : schémas
    // 520ST, 1040ST, Mega ST.
    // [C] TOS 1.04 UK $FC156A : attend la fin d'une commande disque en pollant GPIP bit 5.
    void setFdcLine(bool active) { gpipSetLine(fdcLine_, active); }

    // [B] BLiTTER Manual (Atari, 17 juin 1987) § 4.6 p.14 : INT recopie BUSY.
    // Câblage I3 des schémas Mega ST, STE et Mega STE, option sur 1040ST rév. C (f.2, U66).
    // [A] Sur GSTMCU C302183-001, I3 est inversée (czietz p=506923, neanderthal
    // p=507017, docs/ATARI_FORUM_MESURES.md). Conserver BUSY dans l'état et
    // appliquer la polarité dans gpipInput, en amont du détecteur de front.
    void setBlitterLine(bool done) { gpipSetLine(gpuLine_, !done); }

    // [B] Détection mono active basse : Spéc. ST 1986 § 5.2, PDF p. 16-17 (p. 14-15).
    // Type de moniteur lu sur GPIP bit7 : couleur (basse rés) ou mono (haute rés).
    // À changer AVANT un reset pour que TOS détecte la bonne résolution au boot.
    void setColorMonitor(bool c) { colorMonitor_ = c; }

    // Présence du son DMA (STE / Mega STE) : seul ce drapeau autorise le XOR de la
    // ligne XSINT dans GPIP7 ([B] Addendum STE p. 25-26 ; schémas STE et Mega STE, 74LS86).
    // Posé par DmaSound::setMfp ; sur un ST sans son DMA il reste faux → GPIP7 ne
    // dépend QUE du moniteur, exactement comme avant.
    void setHasDmaSound(bool h) { hasDmaSound_ = h; }
    // Présence du blitter (dérivée du modèle, cf. machineHasBlitter) : sans blitter,
    // GPIP3 n'est tirée que par la résistance de rappel R4 → lue à 1 (cf. gpipInput).
    // [B] R4 = 4,7 k au +5 V, seule sur I3 : schéma 520ST.
    void setHasBlitter(bool present, bool integrated = false) {
        hasBlitter_ = present;
        invertedGpuPin_ = integrated;
    }
    // --- Entrées du MFP du Falcon030 ---------------------------------------------
    // [B] Atari Falcon030 Service Guide C303062-001 § 2.3.3.2 (brochage du 68901) :
    //     I3 « interrupt input for the DSP », I5 « for IDE/SCSI », I7 « for Sound
    //     System », TAI « tied to the Sound Interrupt » ; § 2.3.3.1 range aussi le
    //     FDC parmi les sources (« ACSI/FDD/IDE Interrupt »). Le blitter (dans le
    //     COMBO, § 2.1.5) n'y figure pas, ni le moniteur : la détection du moniteur
    //     passe par $FF8006 (M1:M0). [D] Hatari mfp.c:1918-1935 et 1995-2010 @ a03cd7c3 :
    //     GPIP7 = SNDINT seul, GPIP3 sans le blitter. [B] Schéma rév. A feuille 2 : IO7
    //     (broche 32) reçoit SNDINT, quel que soit le TOS. L'exception de Hatari pour TOS
    //     2.07 (moniteur sur GPIP7, « Sparrow ») décrit la carte prototype et non le
    //     Falcon030 : non reprise. I2 = IRQ de l'ACIA MIDI (cf. gpipInput).
    // Les lignes sont des niveaux de broche venus des autres puces : hors snapshot,
    // re-dérivées de leurs sources (lot K, états du Falcon).
    // I3 « for the DSP » désigne le PORT DSP, pas la demande hôte du DSP56001 :
    // [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), schéma C303007-001
    //     rév. L du 8/06/93, SHA-256 05c2d222… — f. 3 (p. PDF 157) : I3 (br. 28) du
    //     MC68901 U31 ← net DSPINT, rappelé au +5 V par R148 3,3 k ; f. 9 (p. 163) :
    //     DSPINT = broche 22 du connecteur DSP J9, sans autre source ; f. 14 (p. 168) :
    //     HREQ (br. 65) du DSP56001 U38 → XMFPINT seul (niveau 6, cf. Cpu68k).
    // [C] TOS 4.02 et 4.04 attendent la demande hôte par l'IACK vectorisé : le XBIOS DSP
    //     pose son traitant en $3FC et IVR = $FF ($FFA203) — TOS 4.04 $E052F6/$E052FE,
    //     TOS 4.02 $E0529C/$E052A4 — et n'arme pas le canal GPIP3 jusqu'au bureau
    //     (trace de TOS 4.04 : Jenabint pour les canaux 2, 5, 6, 9-12 seulement).
    // [D] Hatari mfp.c:2000-2013 @ 36a8acf0 : GPIP3 du Falcon constant à 1 (« TODO »).
    // Rien n'étant branché sur le port DSP dans NeoST, I3 reste au niveau du rappel : 1.
    void setFalconWiring(bool f) { falcon_ = f; }
    // SNDINT du Crossbar, NIVEAU de la broche (1 = repos).
    void setSndintLevel(bool level) { gpipSetLine(sndintLow_, !level); }
    // IRQ des contrôleurs IDE et SCSI : ET câblé avec le FDC sur I5 (true = assertée).
    void setIdeLine(bool active) { gpipSetLine(ideLine_, active); }
    void setScsiLine(bool active) { gpipSetLine(scsiLine_, active); }
    // Reprise d'un état du Falcon : les niveaux re-dérivés de leurs puces sont posés SANS
    // front. gpipSetLine compare au niveau de la session d'avant la reprise et lèverait un
    // canal GPIP que l'exécution continue n'a jamais vu (un front qui a eu lieu est déjà
    // dans l'IPR restauré).
    void restoreFalconLines(bool sndintLevel, bool ide, bool scsi) {
        sndintLow_ = !sndintLevel; ideLine_ = ide; scsiLine_ = scsi;
    }
    // [B] Ligne XSINT, « DMA sound active » de l'Addendum STE p. 24-26 : HAUT pendant
    // la lecture d'une trame, BAS sinon. Sur STE elle est XORée avec la détection
    // moniteur pour former GPIP7. Toute transition peut lever le canal GPIP7 (I7) si
    // armé (IERA bit7) et que le front correspond à l'AER — comme une entrée GPIP
    // ([B] MC68901 § 4.2.2 p. 4-1).
    void setXsintLine(bool a);

    // Récepteur du port série (RS-232) : chaque octet écrit dans l'UDR ($FFFA2F)
    // y est transmis. Les ROMs de diagnostic y impriment leur rapport quand la
    // vidéo n'est pas (encore) opérationnelle.
    void setSerialSink(std::function<void(uint8_t)> sink) { serialSink_ = std::move(sink); }
    // Injection RX série côté hôte (modem Hayes) : octets mis en
    // file et livrés au débit configuré via l'ordonnanceur (Scheduler::SERIAL_RX),
    // IRQ RxFull (canal 12) par octet. Cf. Mfp.cpp § Injection RX série.
    void receiveByte(uint8_t b);
    void onSerialRxEvent();                       // échéance SERIAL_RX (Machine)
    std::size_t hostRxPending() const { return hostRx_.size(); }
    bool colorMonitor() const { return colorMonitor_; }

    // Config EFFECTIVE de l'USART (port de rs232.c RS232_SetBaudRateFromTimerD +
    // RS232_HandleUCR, [D] rs232.c:345-353,468-490 @ f0736b24) : bauds dérivés du Timer D
    // ([B] TDO relié à TC et RC : schémas 520ST, 1040ST, Mega ST, STE ; prescaler /16 ou /1 de l'UCR :
    // [B] MC68901 Fig. 6-2 p. 6-3) et format du mot depuis l'UCR. Chez Hatari c'est de la
    // pure CONFIGURATION du tty hôte ; ici le facteur cadence aussi TX et RX sous
    // Scheduler, le TX instantané ne restant que sans lui. Recalculée
    // à chaque écriture UCR ($FFFA29), TDDR ($FFFA25) ou TCDCR ($FFFA1D).
    int     serialBaud() const { return serialBaud_; }   // 0 = jamais configurée
    uint8_t serialUcr()  const { return serialUcr_; }

    // Lignes de contrôle RS232 en ENTRÉE (vues sur le GPIP, actives BAS) :
    //   CTS = GPIP2, DCD = GPIP1, RI = GPIP6.
    // [B] Chacune passe par un récepteur 1489, inverseur : schémas 520ST, 1040ST, Mega ST, STE.
    // Sur l'ST elles sont pilotées par un périphérique externe ; avec un connecteur
    // de BOUCLAGE elles recopient les sorties RTS/DTR du PSG (cf. Machine). On lève
    // aussi le canal MFP correspondant si la ligne s'active (le test série peut
    // utiliser l'IRQ). true = ligne assertée (→ bit GPIP à 0).
    // Le test série « lignes de contrôle » ENABLE le canal GPIP (RI/DCD/CTS) puis
    // toggle la sortie (DTR/RTS) : l'EDGE sur l'entrée doit lever l'IRQ, sur le seul
    // front choisi par l'AER (cf. gpipSetLine plus bas). Ces setters ne sont appelés que
    // quand le connecteur est branché (cf. Machine, gardé par loopback()), donc jamais
    // au boot où cela parasiterait le canal ACIA du clavier.
    // Ligne BUSY Centronics (GPIP0). `true` = imprimante PRÊTE, broche BASSE. Sous fixture de bouclage, recopie
    // (inversée) le bit7 du port parallèle (cf. Machine, test « Printer/Joystick »).
    // [B] BUSY est active HAUTE, rappel de 1 k (Spéc. ST 1986 § 5.3, PDF p. 18, p. 16), reliée à I0 sans inverseur
    // (schéma 520ST) : 1 = occupé ou débranché. [C] TOS 1.04 UK $FC3392 : prêt si le bit 0 vaut 0.
    // [B] Sur 520ST, 1040ST et Mega ST, le même fil attaque aussi TAI, broche 19 (schémas C070231 rév. M f. 1 et
    // C100166 rév. 9, PDF p. 4) : le Timer A en event-count y compte les fronts de BUSY. Sur STE, TAI = XSINT.
    // [D] Hatari psg.c:390 @ f0736b24 : le strobe imprimante passe par le détecteur GPIP0,
    // avec qualification AER/DDR comme les autres broches
    // ([B] MC68901 § 2.1.5 p. 2-3, § 4.2.2 p. 4-1 ; MC68HC901 § 5.1.2 p. 5-1).
    void setBusyLine(bool a) {
        gpipSetLine(busyLine_, a);
        if (taiIsBusy_) timerA_setLineInput(!a);
    }
    // Câblage de la carte, posé par Machine : vrai sur ST et Mega ST. Pas un état : non sérialisé.
    void setTaiIsBusy(bool on) {
        if (taiIsBusy_ == on) return;
        taiIsBusy_ = on;
        tai_ = on && !busyLine_;
    }
    // [B] MC68901 § 2.1.5 p. 2-3, § 4.2.2 p. 4-1 :
    // gpipSetLine (et non raise() direct) : il n'y a de front actif QUE dans le sens
    // choisi par l'AER, et seulement si la ligne est en ENTRÉE. Lever le canal sur les
    // DEUX fronts, comme le faisait ce code, donnait une IRQ sur la mauvaise transition
    // à tout programme qui arme IERB bit1/2 puis bascule RTS/DTR sous --loopback.
    void setRs232Cts(bool a) { gpipSetLine(ctsLine_, a); }
    void setRs232Dcd(bool a) { gpipSetLine(dcdLine_, a); }
    void setRs232Ri (bool a) { gpipSetLine(riLine_, a); }   // cf. CTS/DCD : front selon l'AER
    // [F] Non revérifié ici, tranché par le câble Multiface réel :
    // Bouton « freeze » du Multiface ST : tire la ligne moniteur (GPIP7) à 0 le temps
    // de l'appui, QUEL que soit le moniteur — c'est le câble qui intercepte la prise
    // moniteur (cf. io/PortDevices.hpp). Front selon l'AER, comme toute entrée GPIP.
    void setMonitorButton(bool pressed) { gpipSetLine(monButton_, pressed); }
    // [F] Comportement des clés non revérifié ici, cf. PortDevices et docs/EXTENSIONS.md :
    // Recouvrement à la LECTURE de $FFFA01 (bits d'entrée, après DDR) par un
    // adaptateur (B.A.T. II force CTS, Music Master retarde DCD — cf. PortDevices).
    // Pas d'effet sur la détection de fronts : ces clés sont sondées, pas armées.
    void setGpipReadHook(std::function<void(uint8_t&)> h) { gpipHook_ = std::move(h); }

    // [B] MC68901 § 3.3.1 p. 3-3, Fig. 3-4(b) p. 3-4 : un canal désactivé ignore ses interruptions.
    // Déclenche une source : positionne le bit IPR si le canal est activé (IER), sinon
    // l'EFFACE (port MFP_InputOnChannel). Date l'événement à l'horloge live ; raiseAt
    // permet d'ANTIDATER (timer servi en retard → l'IRQ est datée de l'échéance réelle,
    // port Interrupt_Delayed_Cycles). Met à jour le signal IRQ interne (updateIrq).
    void raise(int source);
    void raiseAt(int source, int64_t when);

    // Une interruption MFP doit-elle être présentée au CPU (IPL 6) ? Tient compte du
    // DÉLAI DE PROPAGATION de 4 cycles du 68901 (port MFP_IRQ_DELAY_TO_CPU / MFP_GetIRQ_CPU,
    // [D] mfp.c:374,783 @ f0736b24) : le signal IRQ levé au cycle T n'est visible du CPU qu'à T+4.
    // Quand le délai court encore, updateIrq a armé Scheduler::MFP_IRQ à T+4 pour que
    // l'IPL soit recalculé pile à l'instant où l'IRQ devient visible.
    // ⚠ [B] MC68901 § 7.7 ligne 36 p. 7-4 : 380 ns au plus d'une entrée externe à IRQ, soit
    // 3,05 cycles CPU. Cette constante vaut 499 ns, pour toutes les sources. Elle n'a qu'Hatari pour source.
    // [F] Part due à la synchronisation d'IPL du 68000 inconnue : tranché par une capture IRQ/IPL.
    bool irqPending() const;

    // [B] MC68901 § 3.1 p. 3-1 : le vecteur est celui du canal pendant le plus prioritaire à l'IACK ;
    // MK68901 p. 9 : à l'IACK, les puces « freeze and prioritize interrupts ».
    // Acquittement (cycle IACK) : RÉ-ÉVALUE d'abord le signal IRQ (port MFP_ProcessIACK,
    // [D] mfp.c:812-854 @ f0736b24 — une IRQ plus prioritaire survenue entre le début de l'exception et
    // la lecture du vecteur PEUT remplacer le vecteur ; sous Moira, cycle-exact, l'appel
    // arrive bien ~12 cycles après le début de l'exception), puis renvoie le vecteur de
    // currentInt_, met à jour IPR/ISR. -1 si plus rien en attente (spurious).
    int iack();

    // Registres exposés au débogueur.
    // GPIP : bit7 = détection moniteur ([B] Spéc. ST 1986 PDF p. 16-17 ; Addendum STE p. 26) :
    // bit7=1 → moniteur COULEUR (basse résolution, bureau couleur), bit7=0 → mono.
    uint8_t gpip = 0xFF, aer = 0, ddr = 0;
    uint8_t iera = 0, ierb = 0;   // enable
    uint8_t ipra = 0, iprb = 0;   // pending
    uint8_t imra = 0, imrb = 0;   // mask
    uint8_t isra = 0, isrb = 0;   // in-service
    uint8_t vr   = 0;             // vector register (bit3 = software EOI, [B] MC68901 Fig. 3-2 p. 3-2)
    bool    aciaLineKbd_  = false; // ligne ACIA clavier (true = octet dispo → GPIP4 bas)
    bool    aciaLineMidi_ = false; // ligne ACIA MIDI    (true = octet dispo → GPIP4 bas)
    bool    fdcLine_  = false;    // ligne FDC  (true = commande finie → GPIP5 bas)
    bool    gpuLine_  = false;    // BUSY du blitter avant la polarité de carte
    bool    colorMonitor_ = true; // GPIP bit7 : true = couleur (basse rés)
    bool    hasDmaSound_  = false;// machine avec son DMA (STE/Mega STE) → XOR XSINT sur GPIP7
    bool    xsint_        = false;// ligne XSINT du son DMA STE (HAUT = trame en cours)
    bool    busyLine_ = false;    // Centronics BUSY (GPIP0) : true = prête, broche basse — bouclage port parallèle
    // CTS et DCD sont ASSERTÉES au repos, donc GPIP bits 2 et 1 lus à 0 (« signal
    // actif ») : c'est la valeur par défaut d'Hatari quand aucun vrai port série n'est
    // branché ([D] rs232.c:516-520 @ f0736b24 pose dcd = cts = 1, que [D] mfp.c:1984-1994 @ f0736b24 traduit en bits
    // EFFACÉS). Les laisser désassertées faisait lire $FFFA01 = FF au lieu de A1, et un
    // logiciel qui attend CTS avant d'émettre aurait bouclé indéfiniment.
    // [F] Le raisonnement MC1489 de gpipInput donnerait 1 sur CTS/DCD à entrée ouverte (câblage [B], schéma 520ST),
    // or le relevé $E9 qu'il cite les lit à 0. Tranché par une lecture de $FFFA01 sur ST sans câble.
    // [B] TT, DCD : R313 (12 kΩ) tire CDC au +12 V, donc assertée sans câble, comme ici (schéma TT030/32
    // C301762-001 f. 3). Aucun rappel sur CTS, ni sur les schémas 520ST C070231 et Mega ST C100166.
    bool    ctsLine_  = true;     // RS232 CTS (GPIP2, actif bas) — bouclage RTS
    bool    dcdLine_  = true;     // RS232 DCD (GPIP1, actif bas) — bouclage DTR
    // RI : ACTIVE BASSE comme CTS/DCD, mais repos DÉSASSERTÉ (bit6 = 1) — récepteur
    // MC1489 à entrée ouverte = sortie haute, cf. Mfp::gpipInput.
    bool    riLine_   = false;    // RS232 RI (GPIP6) : ACTIF BAS, repos DÉSASSERTÉ
    bool    invertedGpuPin_ = false;  // câblage de la carte, hors snapshot
    bool    hasBlitter_ = false;  // blitter câblé (Mega ST/STE/Mega STE) — sinon pull-up R4 sur GPIP3 (hors snapshot : dérivé du modèle)
    bool    monButton_ = false;   // Multiface : bouton freeze enfoncé → GPIP7 forcé à 0 (hors snapshot)
    // Falcon030 (cf. setFalconWiring) — propriété du modèle et niveaux de broches, hors snapshot.
    bool    falcon_ = false;
    bool    sndintLow_ = false;   // SNDINT bas (DMA son actif) → GPIP7 bas
    bool    ideLine_ = false;     // IRQ IDE → GPIP5 bas
    bool    scsiLine_ = false;    // IRQ NCR 5380 → GPIP5 bas
    std::function<void(uint8_t&)> gpipHook_;   // recouvrement lecture GPIP (PortDevices, hors snapshot)

    // [B] MC68901 § 6.2 p. 6-2, Fig. 6-3 p. 6-4 :
    // USART (RS232) : tampon de réception 1 OCTET (le 68901 n'a PAS de FIFO ; un
    // nouvel octet est perdu si le précédent attend encore = overrun). rxFull_ = RSR bit7 (Buffer Full).
    // loopback_ = connecteur de bouclage BRANCHÉ (cf. setLoopback). Par défaut NON
    // branché : sinon l'écho du rapport série du diagnostic (imprimé en console)
    // reviendrait en réception et serait lu comme entrée terminal → le test clavier
    // échoue. Le câble n'est « branché » que pour tester le port série.
    uint8_t rxByte_  = 0;
    bool    rxFull_   = false;
    bool    rxOverrun_ = false;   // [B] MC68901 Fig. 6-3 p. 6-4 : OE visible après lecture UDR, acquitté par RSR
    bool    rxPendingOverrun_ = false; // pertes retenues derrière un RDR encore plein
    // [B] MC68901 Fig. 6-3 p. 6-5 (F/S or B) et § 6.2.3 p. 6-5 : un mot tout à zéro sans stop
    // est une indication de BREAK (B, interruption) ; B retombe quand un bit non nul arrive ET
    // que le RSR a été lu depuis le début du BREAK, avec une interruption de fin de BREAK.
    // Buffer plein : pas d'overrun, seul B apparaît à la lecture de l'UDR. Source : la sortie
    // SO de l'émetteur en bouclage (H/L = 11 ou prise externe).
    bool    rxBreakLine_ = false;     // ligne RX tenue au BREAK (vue par le récepteur)
    bool    rxBreakAcked_ = false;    // RSR lu depuis le début du BREAK
    bool    rxBreakPending_ = false;  // B à publier à la lecture de l'UDR (buffer plein)
    void    receiveSerialBreak(int64_t when);
    void    receiveSerialBreakEnd(int64_t when);
    void    clearSerialBreak(int64_t when);
    // File RX côté hôte (cf. receiveByte) : bornée, livrée octet par octet au
    // débit série par l'événement SERIAL_RX. serialRxArmed_ = échéance en vol.
    static constexpr std::size_t kHostRxMax = 4096;
    std::deque<uint8_t> hostRx_;
    bool serialRxArmed_ = false;
    uint8_t serialRxMask_ = 0xFF; // largeur du caractère hôte déjà engagé
    int64_t serialRxCycle_ = 0;       // partie entière de la prochaine fin de caractère
    int64_t serialRxRemainder_ = 0;   // fraction exacte / serialRxDivisor_
    int serialRxDivisor_ = 1;
    bool internalSerialLoopback() const { return (timer_[0x2D] & 6) == 6; }
    void receiveSerialByte(uint8_t byte, int64_t when); // livraison commune hôte/bouclages
    void scheduleSerialRx(bool continuation = false);
    void startSerialTx(bool continuation);
    void scheduleSerialTxHalfBits(int halfBits, bool continuation);
    void advanceSerialTx(int64_t when);
    void finishSerialTx(int64_t when);
    bool serialTxBusy_ = false, serialTxFull_ = false;
    bool serialTxUnderrun_ = false, serialTxEnd_ = false;
    uint8_t serialTxByte_ = 0, serialTxHolding_ = 0;
    uint8_t serialTxKind_ = 0; // 0=donnée, 1=BREAK, 2=stop fin BREAK, 3=SCR synchrone
    int64_t serialTxCycle_ = 0, serialTxRemainder_ = 0;
    int serialTxDivisor_ = 1;
    int64_t serialTxFrameClearCycle_ = 0; // seuil potentiel de la trame TSR courante
    int64_t serialTcCycles() const;
    int64_t serialTxUnderrunClearCycle_ = 0; // premier cycle autorisant clear UE ([B] MK68901 p. 17, cf. read8 $2D)
public:
    void setLoopback(bool plugged) { loopback_ = plugged; }
    bool loopback() const { return loopback_; }
private:
    bool    loopback_ = false;

    // Timer B (event-count sur HBLANK). tbCounter_ = compteur courant (lu en
    // $FFFA21), tbReload_ = valeur rechargée à 0, tbcr_ = mode ($FFFA1B).
    uint8_t tbcr_ = 0, tbReload_ = 0, tbCounter_ = 0;
    // Compteurs C/D figés (timer arrêté en plein décompte → relisible, et le
    // délai REPREND de là au prochain démarrage). [B] MC68901 Fig. 5-3 p. 5-6 : compteur intact à l'arrêt.
    // [D] Reprise : commentaire de mfp.c:3178-3181 @ f0736b24, TC/TD_MAINCOUNTER.
    uint8_t tcCounter_ = 0, tdCounter_ = 0;

    // [B] TAI = XSINT sur STE : Addendum STE p. 24. Sur ST et Mega ST, TAI = BUSY (cf. setBusyLine).
    // Timer A en event-count (TAI = ligne XSINT son DMA sur STE). Compteur courant
    // + valeur de recharge, chargés à l'écriture de TADR ($FFFA1F). tai_ = dernier
    // niveau de la ligne TAI (pour détecter les fronts, cf. timerA_setLineInput).
    uint8_t taReload_ = 0, taCounter_ = 0;
    bool    tai_ = false;
    bool    taiIsBusy_ = false;    // ST et Mega ST : TAI = BUSY (cf. setTaiIsBusy)
    bool    tbi_ = false;   // TBI : DE de la vidéo, tenu à jour seulement quand il sert
    bool    tbiTracked_ = false;   // Machine suit les fronts de DE (cf. updateTbiTracking)
    void    updateTbiTracking();
    bool    pulseGateActive(int timer) const;
    uint8_t gpipIrqView(uint8_t gpip) const;
    void    updatePulseGate(int timer, int64_t when);
    void    gpipEdges(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew, int64_t when);

    // Grille absolue des timers délai A/B/C/D en unités de 1/256 cycle CPU.
    // 0 = pas de délai actif. Le Scheduler ne voit que ceil(timerDueSub_/256),
    // mais cette valeur exacte sert d'ancre au rechargement suivant : aucune
    // fraction MFP→CPU n'est perdue d'une période à l'autre.
    int64_t timerDueSub_[4] = {};

    // Backing store des autres registres timer/USART : TOS relit ce qu'il écrit dans les données des timers.
    // [C] TOS 1.04 UK $FC370A-$FC3712 : écriture répétée tant que la relecture diffère.
    uint8_t timer_[0x40] = {};

private:
    void countTimerAEvent();        // impulsion de comptage du Timer A en event-count
    int highestPending() const;     // n° de source prête la plus prioritaire, -1 sinon
    int64_t earliestEligible() const; // date de la plus ancienne requête éligible (front IRQ)
    int highestInService() const;   // n° de source en cours de service, -1 sinon

    // --- Signal IRQ daté (port mfp.c : MFP_UpdateIRQ / MFP_InputOnChannel) ---------
    // [D] Modèle d'Hatari (mfp.c:965 @ 36a8acf0) ; la fiche ne décrit que la broche IRQ (MC68901 § 2.1.4.1 p. 2-3).
    // Le 68901 ne présente pas « IPR & IMR » directement au CPU : il a un signal IRQ
    // interne, recalculé sur chaque changement de registre/entrée, avec :
    //   • CHRONOLOGIE : à priorités égales devant le câblage, les requêtes pendantes
    //     arrivées dans la même fenêtre sont servies dans l'ordre d'ARRIVÉE
    //     (pendingTime_/pendingTimeMin_, port Pending_Time[] [D] mfp.c:963-1120 @ f0736b24) ;
    //     ⚠ [B] MC68901 § 3.1 p. 3-1 ne connaît que la priorité fixe : cf. checkPendingInterrupts ;
    //   • DÉLAI : un front montant d'IRQ n'est visible du CPU que 4 cycles plus tard
    //     (irqTime_ + kIrqDelayToCpu ; la retombée, elle, est immédiate, comme Hatari).
    static constexpr int64_t kIrqDelayToCpu = 4;     // MFP_IRQ_DELAY_TO_CPU ([D] mfp.c:374 @ f0736b24)
    static constexpr int64_t kNever = INT64_MAX;
    // Recalcule le signal IRQ (port MFP_UpdateIRQ). `eventTime` = cycle de l'événement
    // déclencheur (écriture registre, IACK) ; 0 = « venant d'un timer/entrée » → on
    // date le front montant de pendingTime_[canal élu] (antidatage des timers servis
    // en retard). Arme/annule Scheduler::MFP_IRQ pour la visibilité différée.
    void updateIrq(int64_t eventTime);
    // Source pendante éligible la plus prioritaire (port MFP_CheckPendingInterrupts) :
    // pendante ET non masquée ET la plus ANCIENNE de la fenêtre courante ET aucune
    // source de priorité ≥ en service. -1 si aucune.
    int  checkPendingInterrupts() const;

    bool    irq_        = false;     // signal IRQ interne du 68901
    int64_t irqTime_    = 0;         // cycle du dernier front montant d'IRQ
    int     currentInt_ = -1;        // canal élu (vecteur présenté à l'IACK)
    int64_t pendingTime_[16] = {};   // cycle d'arrivée de chaque requête (kNever au repos)
    int64_t pendingTimeMin_ = kNever;// plus ancienne requête non masquée de la fenêtre

    // Octet des 8 lignes d'ENTRÉE du GPIP (bit7 moniteur^XSINT … bit0 BUSY), tel que
    // le voit le détecteur de front — c'est la valeur calculée dans read8($FFFA01)
    // AVANT application du DDR. Centralisé ici pour servir aussi gpipUpdateInterrupt.
    uint8_t gpipInput() const;

    // [B] MC68901 § 4.2.2 p. 4-1 et sa note p. 4-2 : XOR du bit de front et du tampon d'entrée ;
    // [D] Hatari mfp.c:1137-1170 @ f0736b24, dont le sens du front et le cas des démos.
    // Réévalue les IRQ GPIP front-déclenchées après un changement de GPIP/AER/DDR
    // (port MFP_GPIP_Update_Interrupt). État = GPIP ^ AER : sur une ligne en ENTRÉE
    // dont l'état bascule, on lève le canal si le front est ACTIF (AER == niveau GPIP).
    // Cas réel : une écriture AER (ex. bset/bclr #0,$FFFA03 des démos « M »/« Realtime »)
    // peut lever une IRQ alors même que la ligne d'entrée n'a pas bougé.
    void gpipUpdateInterrupt(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew);
    void gpipUpdateInterruptAt(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew, int64_t when);

    // Pose une ligne d'entrée GPIP avec détection de front (port MFP_GPIP_Set_Line_Input,
    // [D] mfp.c:1180 @ f0736b24) : capture du GPIP avant/après le changement, puis gpipUpdateInterrupt
    // lève le canal seulement si la ligne est en ENTRÉE (DDR), a réellement basculé au
    // niveau du pin (le wire-OR ACIA absorbe une 2ᵉ ligne qui tombe) et que le front
    // correspond à l'AER. Sans transition : aucun effet.
    void gpipSetLine(bool& line, bool active) {
        if (line == active) return;
        const uint8_t before = gpipInput();
        line = active;
        gpipUpdateInterrupt(before, gpipInput(), aer, aer);
    }

    // Recalcule la config USART effective (cf. serialBaud) et la journalise au
    // premier réglage / à chaque CHANGEMENT (boîte à hack : on VOIT la négociation).
    void updateSerialConfig();

    // Période MFP convertie en unités internes de 1/256 cycle CPU, sans flottant.
    int64_t timerPeriodSubCycles(int timer, bool fromCounter) const;

    // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 : rappel haut RP600
    // sur les broches GPIP. SCSIRQ est active haut, DCH inversée.
    uint8_t ttGpipInput_ = 0x6F;
    bool secondTtMfp_ = false;
    Scheduler::Source timerSource(int timer) const;
    Scheduler::Source irqSource() const { return secondTtMfp_ ? Scheduler::TT_MFP_IRQ : Scheduler::MFP_IRQ; }
    Scheduler::Source rxSource() const { return secondTtMfp_ ? Scheduler::TT_SERIAL_RX : Scheduler::SERIAL_RX; }
    Scheduler::Source txSource() const { return secondTtMfp_ ? Scheduler::TT_SERIAL_TX : Scheduler::SERIAL_TX; }
    Scheduler* sched_ = nullptr;    // pour dater les timers (mode délai)
    // Rapport CPU/MFP réduit et phase de la grille (cf. setClock). Défaut : 8 021 248 /
    // 2 457 600 = 31 333/9 600, front 0 au cycle CPU 0 — valeurs d'avant l'option.
    int64_t clkCpuHz_   = neost::pacing::kCpuHzInt;
    int64_t clkNum_     = 31333;
    int64_t clkDen_     = 9600;
    int64_t clkPhi_     = 0;        // phase en unités de 1/clkDen_ cycle CPU, < clkNum_
    int     clkPhase64_ = 0;
    std::function<void(uint8_t)> serialSink_;   // port série RS-232 (UDR $FFFA2F)
    int     serialClockFactor_ = 128; // prescaler × données × division UCR, défaut 9600
    int     serialBaud_ = 0;        // bauds informatifs tronqués (0 = USART jamais configurée)
    uint8_t serialUcr_  = 0;        // UCR au moment du dernier calcul (format du mot)
    std::function<void(bool)> timerBEdgeSink_; // lien moteur, non sérialisé
    std::function<void(bool)> tbiPulseSink_;   // lien moteur, non sérialisé
};
