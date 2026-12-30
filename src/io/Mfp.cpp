// =============================================================================
//  Mfp.cpp — Logique d'interruption du MC68901.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/Mfp.hpp"
#include "util/Env.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "core/Pacing.hpp"   // kCpuHzInt — UNE horloge CPU pour tout l'arbre
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

// NEOST_MFP_EXACT : broche IRQ MFP au cycle exact (port fidèle du couple
// MFP_TimerB_EventCount + MFP_ProcessIRQ de Hatari, [D] mfp.c:1297,899 @ f0736b24). bit0 = ANTI-DATATION du tic
// Timer B event-count (l'IRQ est datée à l'échéance TIMER_B servie — ≙
// Delayed_Cycles=PendingCycles — et non à la frontière de bloc, en retard de
// 0..24 cyc) ; bit1 = PRISE À LA FRONTIÈRE courante quand le délai de 4 cyc est
// déjà écoulé (l'événement MFP_IRQ est armé à l'horloge live → commit de l'IPL à
// cette frontière, ≙ MFP_ProcessIRQ « clock − IRQ_Time ≥ 4 → exception » ; l'ancien
// modèle n'armait RIEN dans ce cas → broche seule, reconnue UNE instruction plus
// tard). Défaut 3 (les deux) ; =0 restaure l'ancien comportement.
namespace { const int g_mfpExact = []{ const char* s = neost::env::get("NEOST_MFP_EXACT");
                                       return s ? std::atoi(s) : 3; }(); }

// NEOST_MFP_UPDTIMERS : dispatch des timers MFP échus AVANT tout accès registre du MFP
// — port de `MFP_UpdateTimers` ([D] mfp.c:681 @ f0736b24). Défaut ON ; =0 restaure le comportement
// « frontière de bloc » pour que l'A/B reste exécutable. Récit et cas Super Hang-On
// dans `Scheduler::runMfpTimersTo`.
namespace { const bool g_mfpUpdTimers = []{ const char* s = neost::env::get("NEOST_MFP_UPDTIMERS");
                                            return s ? std::atoi(s) != 0 : true; }(); }

// Instant d'un ÉVÉNEMENT DÉCLENCHÉ PAR UNE ÉCRITURE registre du MFP : le cycle où
// l'écriture est TERMINÉE, pas celui où elle commence.
//
// [B] MC68901 § 2.1.3.2 p. 2-2 : le registre verrouille la donnée sur le front montant de DS.
// Port de `Cycles_GetInternalCycleOnWriteAccess` ([D] cycles.c:167-181 @ f0736b24) : en mode cycle-exact
// Hatari date une écriture MMIO à `currcycle + 4` — « the number of cycles when the
// write will be completed », un accès mémoire du 68000 durant 4 cycles. Côté NeoST,
// `liveNow()` vaut déjà « cycles avant l'accès + 2 » (Moira a facturé le SYNC(2) de
// tête), donc la fin d'accès est à +2 — la convention est écrite dans
// `Cpu68k::cyclesIntoInstr`, et le Shifter l'applique déjà à ses écritures palette.
// Le MFP, lui, ne l'appliquait PAS : ses IRQ nées d'une écriture registre étaient
// antidatées de 2 cycles, et comme la visibilité CPU court depuis cet instant
// (irqTime_ + 4), l'exception partait 2 cycles trop tôt.
//
// Hatari nomme le titre que ça corrige ([D] mfp.c:113 @ f0736b24, entrée du 2013/03/14) : « When
// writing to the MFP's registers, take the write cycles into account when updating
// MFP_IRQ_Time (properly fix Super Hang On) ».
int64_t Mfp::mmioWriteEnd() {
    static const int64_t v = []{ const char* s = neost::env::get("NEOST_MFP_WRITE_END");
                                 return s ? int64_t(std::atoi(s)) : int64_t(2); }();
    return v;
}

int64_t Mfp::writeEventTime() const {
    return sched_ ? sched_->liveNow() + mmioWriteEnd() : 0;
}

// NEOST_MFP_BATCH : élection de l'IRQ GROUPÉE après toutes les entrées d'une même
// instruction (défaut ON, ≙ MFP_UpdateNeeded). =0 restaure l'élection immédiate à
// chaque entrée — l'ancien comportement, où la règle chronologique était inopérante.
namespace { const bool g_mfpBatch = []{ const char* s = neost::env::get("NEOST_MFP_BATCH");
                                        return s ? std::atoi(s) != 0 : true; }(); }

void Mfp::updateTimers() {
    if (!(g_mfpUpdTimers && sched_)) return;
    sched_->runMfpTimersTo(sched_->liveNow());
    // ≙ [D] mfp.c:689-690 @ f0736b24 : après avoir servi les timers, si des entrées ont eu lieu, on
    // élit MAINTENANT — et avec l'horloge courante comme date de front, comme Hatari
    // (`MFP_UpdateIRQ(pMFP, Clock)`) et non avec pendingTime_.
    if (irqUpdateNeeded_) { irqUpdateNeeded_ = false; updateIrq(sched_->liveNow()); }
}

// RESET matériel du MC68901 (port de MFP_Reset, [D] mfp.c:519-569 @ f0736b24). Le MFP a sa broche
// RESET, qui initialise registres, timers, GPIP et USART ([B] MC68901 § 2.1.3.7 p. 2-3, § 2.2.3 p. 2-8) ;
// sur le ST, /RESET du 68000 la pilote ([B] schéma 520ST, br. 21 ; ordre : [D] reset.c:77 @ f0736b24, AVANT
// M68000_Reset). NeoST l'omettait → des IRQ
// Timer A / GPIP7 pouvaient survivre à un reset à chaud (musique chip qui s'emballe ou
// notes parasites après Ctrl+reset). On remet ici tout l'état d'interruption et les
// timers à zéro. PRÉSERVÉ : colorMonitor_/hasDmaSound_/loopback_ (propriétés posées
// AVANT le reset) et les lignes d'ENTRÉE des autres puces (FDC/ACIA/RS232), reforcées
// à la lecture du GPIP et resynchronisées par leurs puces respectives.
void Mfp::resetChip() {
    // [B] MC68901 § 2.2.3 p. 2-8 : GPIP, AER, DDR, IER, IPR, ISR, IMR, TxCR effacés (Fig. 4-1(a) p. 4-2
    // ne cite pas le reset pour GPIP) ; canaux désactivés, lignes GPIP en entrée haute impédance.
    // GPIP au reset : **0x00, comme Hatari** ([D] mfp.c:523 @ f0736b24 `pMFP->GPIP = 0`) — les
    // lignes démarrent BASSES et ce sont les périphériques qui les assertent
    // (moniteur bit7, FDC bit5, ACIA bit4 : forcés en lecture par readGpip).
    // L'ancien 0xFF (« entrées non assertées = 1 ») rendait bits 6 (RI) et 3 à 1 :
    // l'inventaire matériel de CLOSURE (Sync) lit $FA01 dans sa table d'identité
    // ($2E22F) et la machine générée divergeait de l'oracle dès cet octet
    // (NeoST $F9 vs Hatari $B1, cf. docs/CLOSURE_CHANTIER.md).
    gpip = 0x00; aer = 0; ddr = 0;
    iera = ierb = 0;                      // enable
    ipra = iprb = 0;                      // pending
    imra = imrb = 0;                      // mask
    isra = isrb = 0;                      // in-service
    // [B] MC68901 Fig. 3-2 p. 3-2 et MC68HC901 § 3.3 p. 3-4 : VR à zéro. La même fiche écrit pourtant
    // « initialized to a $0F » (§ 2.2.3 p. 2-8), soit S=1 et software-EOI.
    // [B] Le concepteur tranche : Mostek MK68901 (déc. 1982, SHA-256 3598c321…), p. 2, broche RESET, « All internal
    // registers (except the timer, USART data registers, and transmit status register) will be cleared » ; même
    // phrase dans MK68901 (SGS-Thomson, déc. 1988, p. 2). VR n'est pas excepté. Le « 0Fh » ne se lit que dans
    // ce § 2.2.3 et dans TS68HC901 (SGS-Thomson, p. 8), et désigne le vecteur non initialisé du 68000.
    vr   = 0;                             // registre vecteur (mode auto, base 0)
    // [B] MC68901 § 2.2.3 p. 2-8, MK68901 p. 13 : tous les timers s'arrêtent, mais TADR..TDDR et les compteurs
    // restent. [D] mfp.c:538-546 @ f0736b24 et mfp_timer.v:112-113 @ a00deb5b les effacent : les trois documents
    // priment. Le reset MACHINE (mise sous tension) les remet à zéro, cf. reset().
    tbcr_ = 0;
    for (int64_t& t : timerDueSub_) t = 0;
    // TAI est une BROCHE d'entrée ([B] MC68901 § 5.1.3 p. 5-4), pas un registre : sur STE, la
    // ligne XSINT du son DMA, qui traverse le /RESET (Bus::peripheralReset, DmaSound joue
    // encore). La remettre à 0 ici perdait le front suivant d'un Timer A en comptage,
    // XSINT restant HAUT. Gardée comme xsint_ ; remise à 0 à la mise sous tension (reset()).
    // [D] Hatari MFP_Reset l'efface (mfp.c:565 @ 36a8acf0) : la fiche prime.
    tbi_ = tbiTracked_ = false;           // TBI = 0 (entrée pulse)
    timer_[0x19] = timer_[0x1B] = timer_[0x1D] = 0;                 // TACR / TBCR / TCDCR
    // [B] MC68901 § 2.2.3 p. 2-8, MC68HC901 § 3.3 p. 3-3 : SCR, UCR, RSR effacés, récepteur et émetteur arrêtés.
    // UDR et TSR restent, sauf TE (Fig. 6-4 p. 6-7). [D] Hatari MFP_Reset (mfp.c:528 @ 36a8acf0) ne touche pas à l'USART.
    timer_[0x27] = timer_[0x29] = timer_[0x2B] = 0;
    timer_[0x2D] &= uint8_t(~0x01);
    rxFull_ = rxOverrun_ = rxPendingOverrun_ = false;
    rxBreakLine_ = rxBreakAcked_ = rxBreakPending_ = false;
    if (sched_) sched_->cancel(txSource());
    serialTxBusy_ = false; serialTxKind_ = 0;
    updateSerialConfig();
    // Signal IRQ daté : tout retombe (Current_Interrupt/IRQ/IRQ_Time/Pending_Time).
    irq_ = false; irqTime_ = 0; currentInt_ = -1;
    for (int64_t& t : pendingTime_) t = kNever;
    pendingTimeMin_ = kNever;
    // ⚠ AUCUNE annulation d'échéance ici : customreset() n'appelle PAS CycInt_Reset
    // ([D] hatari-glue.c:54 @ f0736b24). Une échéance de timer déjà datée SURVIT au /RESET et se
    // périme d'elle-même quand elle arrive (onTimerExpire voit ctrl=0 → ni IRQ ni
    // replanification, ≙ MFP_InterruptHandler_TimerA + MFP_StartTimer_AB(ctrl=0)).
    // Les annuler décale l'étalon nocooper d'une trame entière (mesuré).
}

void Mfp::reset() {
    resetChip();                          // registres + timers (MFP_Reset strict)
    for (uint8_t& b : timer_) b = 0;      // + données des timers, UDR et TSR à la mise sous tension
    tbReload_ = tbCounter_ = taReload_ = taCounter_ = tcCounter_ = tdCounter_ = 0;
    xsint_ = false;                       // ligne XSINT son DMA (re-synchronisée ensuite par DmaSound::reset)
    tai_ = taiIsBusy_;                    // TAI, gardée par resetChip : XSINT sur STE, BUSY (rappel au +5 V) sur ST
    // CTS/DCD REVIENNENT à leur valeur de repos ACTIVE : ce sont des entrées, pas de
    // l'état machine. Chez Hatari elles sont recalculées à CHAQUE lecture GPIP
    // (RS232_Get_DCD_CTS, [D] mfp.c:1968 @ f0736b24) et ne peuvent donc pas rester coincées ; ici, sans cette
    // remise, une désassertion sous --loopback survivait à tous les resets.
    ctsLine_ = dcdLine_ = true;
    // Même logique pour Centronics BUSY (GPIP0) : entrée recalculée seulement quand
    // le sink PSG tire — psg.reset() (R15=0) ne le fait pas, un BUSY asserté par le
    // bouclage ou la capture imprimante restait donc coincé après reset.
    busyLine_ = false;
    // RI (GPIP6) : MÊME raison que CTS/DCD et BUSY ci-dessus — une entrée, jamais
    // recalculée à la lecture (repos HAUT, cf. gpipInput). Deux sources la tirent et
    // aucune ne la relâchait après un reset machine :
    //  · bouclage RS-232 (DTR→RI), comme la désassertion CTS/DCD décrite plus haut ;
    //  · bouton Ultimate Ripper, RELÂCHÉ à la VBL par PortDevices::onVbl — or
    //    Machine::reset appelle ports.reset(), qui remet pressed_ à faux : la VBL
    //    sortait aussitôt et la ligne restait assertée POUR TOUJOURS.
    riLine_ = false;             // repos DÉSASSERTÉ (bit6 = 1, MC1489 entrée ouverte)
    monButton_ = false;                   // bouton Multiface relâché (PortDevices::reset l'oublie aussi)
    rxByte_ = 0; rxFull_ = false; rxOverrun_ = rxPendingOverrun_ = false;   // USART : tampon vidé (pas de RXFULL fantôme)
    serialClockFactor_ = 128;
    serialBaud_ = 0; serialUcr_ = 0;      // suivi débit série remis (sinon serialBaud() rapporte l'avant-reset)
    if (sched_) {   // reset MACHINE : Hatari appelle CycInt_Reset() ([D] reset.c:76 @ f0736b24) avant MFP_Reset_All
        for (int timer = 0; timer < 4; ++timer) sched_->cancel(timerSource(timer));
        if (!secondTtMfp_) sched_->cancel(Scheduler::TIMER_B);
        sched_->cancel(irqSource());
        sched_->cancel(rxSource());
        sched_->cancel(txSource());
    }
    serialTxBusy_ = serialTxFull_ = serialTxUnderrun_ = serialTxEnd_ = false;
    serialTxByte_ = serialTxHolding_ = serialTxKind_ = 0;
    serialTxCycle_ = serialTxRemainder_ = 0; serialTxDivisor_ = 1;
    serialTxUnderrunClearCycle_ = serialTxFrameClearCycle_ = 0;
    hostRx_.clear();
    serialRxArmed_ = false; serialRxMask_ = 0xFF;
    serialRxCycle_ = 0; serialRxRemainder_ = 0; serialRxDivisor_ = 1;
}

// -----------------------------------------------------------------------------
//  Injection RX série côté hôte (modem Hayes). Les octets sont
//  mis en file puis livrés UN PAR UN au débit et au format série configurés,
//  avec IRQ RxFull à chaque livraison — un pilote d'époque qui compte sur le
//  rythme du fil (STiK/STinG en SLIP) ne perd ainsi aucun octet. La file est
//  bornée : l'appelant re-pompe quand hostRxPending() redescend.
// -----------------------------------------------------------------------------
void Mfp::receiveByte(uint8_t b) {
    if (hostRx_.size() >= kHostRxMax) return;    // pleine : l'octet attend côté hôte
    hostRx_.push_back(b);
    scheduleSerialRx();
}

// [B] Motorola MC68901, janv. 1984, Fig. 6-2 p. 6-3 (SHA-256 5441a092…).
// Les deux sens partagent le format UCR. ST=00 retire le start et les stops,
// indépendamment de CLK. La parité occupe une période, même en synchrone.
static int serialWordHalfBits(uint8_t ucr) {
    const int data = 8 - ((ucr >> 5) & 3);
    const int word = 2 * (data + ((ucr & 4) ? 1 : 0));
    const int stops = (ucr >> 3) & 3;
    if (!stops) return word;
    // 1,5 stop n'est défini qu'en /16. Conserver un stop en /1.
    const int stopHalfBits = stops == 3 ? 4 : (stops == 2 && (ucr & 0x80) ? 3 : 2);
    return 2 + word + stopHalfBits;
}

void Mfp::scheduleSerialRx(bool continuation) {
    if (!sched_ || serialRxArmed_ || hostRx_.empty()) return;
    const uint8_t ucr = timer_[0x29];
    // [B] MC68901 § 6.1.1 p. 6-1 : données courtes complétées par des zéros, puis bit de parité.
    // [D] MAME mc68901.cpp:1134, 1309-1320 @ ce391499d37d (rx_frame_start/rx_clock) : compteur de longueur au start, données
    // courtes alignées à droite et complétées par des zéros. Le transport par
    // octets fige le format au caractère ; pas de reconstruction des fronts.
    serialRxMask_ = uint8_t(0xFF >> ((ucr >> 5) & 3));
    const int halfBits = serialWordHalfBits(ucr);
    const int divisor = 2457600;
    if (!continuation) {
        serialRxCycle_ = sched_->liveNow();
        serialRxRemainder_ = 0;
    }
    // Une reconfiguration prend effet au caractère suivant, sans déplacer celui
    // déjà en vol. La base commune 2 457 600 conserve aussi la fraction lors
    // des changements de débit, sans timestamp Q32 borné.
    if (serialRxDivisor_ != divisor) serialRxRemainder_ = 0;
    serialRxDivisor_ = divisor;
    const int64_t numerator = clkCpuHz_ * halfBits * serialClockFactor_;
    const int64_t total = numerator + serialRxRemainder_;
    serialRxCycle_ += total / divisor;
    serialRxRemainder_ = total % divisor;
    sched_->schedule(rxSource(), serialRxCycle_ + (serialRxRemainder_ != 0));
    serialRxArmed_ = true;
}

void Mfp::onSerialRxEvent() {
    serialRxArmed_ = false;
    if (hostRx_.empty()) return;
    const uint8_t b = hostRx_.front() & serialRxMask_;
    hostRx_.pop_front();
    const int64_t due = sched_ ? sched_->firingDue() : -1;
    // [B] MC68901 § 2.1.7.1 p. 2-4, § 2.1.7.3 p. 2-5, Fig. 6-4 p. 6-7 ; MC68HC901 § 2.10.1/.3 ;
    // [D] MAME mc68901.cpp:1085-1094, 1100-1111 @ ce391499d37d (rc_w, tc_w) : SI/RC externes sont déconnectés
    // par H/L=11 ; les octets du fil hôte continuent à passer sans remplir RDR.
    if (!internalSerialLoopback())
        receiveSerialByte(b, due >= 0 ? due : (sched_ ? sched_->liveNow() : 0));
    scheduleSerialRx(true);
}

// [B] MC68901 Fig. 6-3 p. 6-4, MC68HC901 § 7.2.2 p. 7-5 (OE) ;
// [D] MAME mc68901.cpp:1157-1192, 522-528, 539-554 @ ce391499d37d (rx_async_frame_complete, REGISTER_RSR/UDR) :
// la perte reste invisible tant que RDR n'est pas lu. OE visible bloque ensuite
// l'assemblage jusqu'à la lecture RSR ; aucun framing physique n'est synthétisé.
void Mfp::receiveSerialByte(uint8_t byte, int64_t when) {
    if (!(timer_[0x2B] & 1) || rxOverrun_) return;
    // [B] MK68901 p. 15-16 (F/S, M, SS et Sync Found). Le transport livre
    // des mots alignés, sans bit de parité. Comparer les données seules.
    // Un mot différent garde l'alignement : Mostek MK68901 (déc. 1982) p. 12, seule l'écriture du bit (ou RE=0,
    // p. 13) remet en recherche, et M « will be reset each time the word transferred to the receive buffer
    // does not match the sync character », donc ces mots passent.
    const uint8_t ucr = timer_[0x29];
    const bool sync = !(ucr & 0x18);
    auto& rsr = timer_[0x2B];
    const bool match = sync && byte == (timer_[0x27] & (0xFF >> ((ucr >> 5) & 3)));
    if (sync && !(rsr & 8)) {
        if (match) {
            rsr |= 8;
            raiseAt((iera & 0x08) ? SRC_RXERR : SRC_RXFULL, when);
        }
        return; // le mot d'acquisition ne va jamais dans le tampon
    }
    // [B] SS actif haut : Mostek MK68901 (déc. 1982, SHA-256 3598c321…), p. 13, « If this bit is set to a one,
    // data words that match the sync character will not be loaded into the receive buffer, and no buffer full
    // signal will be generated » ; de même MK68901 et TS68HC901 (SGS-Thomson). Seule la fig. 6-3 de Motorola
    // (janv. 1984) dit l'inverse, contre le concepteur. Contrôle possible sur ST : MFPSYNC.PRG.
    if (match && (rsr & 2)) return;
    if (rxFull_) { rxPendingOverrun_ = true; return; }
    rsr = uint8_t((rsr & ~4) | (match ? 4 : 0));
    rxByte_ = byte;
    rxFull_ = true;
    raiseAt(SRC_RXFULL, when);
}

// [B] MC68901 Fig. 6-3 p. 6-5 : en asynchrone, « a break is detected when an all zero data word
// with no stop bit is received » ; le mot nul part au buffer avec B. § 6.2.1 p. 6-4 : une erreur
// passe par le canal d'erreur s'il est validé, sinon par celui de buffer plein.
// [F] Date de détection : fin du premier intervalle BREAK de l'émetteur (un caractère), pas
// l'échantillon du bit de stop attendu. Tranché par : SO et IRQ relevés ensemble sur un 68901.
void Mfp::receiveSerialBreak(int64_t when) {
    if (rxBreakLine_) return;                       // le BREAK continue : un seul mot
    NEOST_F("mfp.break_detect_date");
    rxBreakLine_ = true;
    rxBreakAcked_ = false;
    if (!(timer_[0x2B] & 1) || !(timer_[0x29] & 0x18)) return;   // RE=0, ou format synchrone
    if (rxFull_) { rxBreakPending_ = true; return; }   // § 6.2.3 cas 1 et 2 : B (et OE) à la lecture UDR
    // [B] MK68901 (SGS-Thomson, déc. 1988, SHA-256 8a032fa1…), p. 16 :
    // OE bloque l'assemblage jusqu'à lecture du RSR, mais pas la détection
    // du BREAK. B rejoint alors OE sans charger un autre mot dans l'UDR.
    if (!rxOverrun_) {
        rxByte_ = 0;
        rxFull_ = true;
    }
    timer_[0x2B] |= 0x08;
    raiseAt((iera & 0x08) ? SRC_RXERR : SRC_RXFULL, when);
}

// La ligne repasse au mark (stop de fin de BREAK, ou TE coupé : SO forcé haut en bouclage).
void Mfp::receiveSerialBreakEnd(int64_t when) {
    if (!rxBreakLine_) return;
    rxBreakLine_ = false;
    if (rxBreakAcked_) clearSerialBreak(when);
}

// [B] MC68901 Fig. 6-3 p. 6-5 : « An end of break interrupt will be generated when the bit is
// cleared ». [B] MK68901 (SGS-Thomson, déc. 1988), p. 16 : le BREAK interrompt à son début et à sa fin,
// par le canal d'erreur de réception.
void Mfp::clearSerialBreak(int64_t when) {
    if (!(timer_[0x2B] & 0x08) || !(timer_[0x29] & 0x18)) return;
    // [B] Même p. 16 : à défaut du canal d’erreur, le canal de tampon plein prend le relais.
    timer_[0x2B] &= uint8_t(~0x08);
    rxBreakAcked_ = false;
    raiseAt((iera & 0x08) ? SRC_RXERR : SRC_RXFULL, when);
}

// [B] MC68901 § 6.3 p. 6-6 : tampon et registre à décalage, END à chaque frontière pendant BREAK.
// Transport TX à deux registres : TDR écrasable, TSR en vol.
// Le chargement initial est immédiat (phase du front TC non modélisée), puis les
// fins de caractères gardent une phase rationnelle indépendante du dispatch CPU.
// En asynchrone, BREAK cadence TXERR et bloque
// le rechargement, sans produire de forme d'onde ni d'erreur RX synthétique.
void Mfp::startSerialTx(bool continuation) {
    if (!sched_ || serialTxBusy_ || !(timer_[0x2D] & 1)) return;
    const uint8_t ucr = timer_[0x29];
    const int stops = (ucr >> 3) & 3;
    const int bits = 8 - ((ucr >> 5) & 3);
    const int halfBits = serialWordHalfBits(ucr);
    if ((timer_[0x2D] & 8) && stops) {
        serialTxKind_ = 1; // intervalle BREAK, aucun transfert du TDR
        scheduleSerialTxHalfBits(halfBits, continuation);
        return;
    }
    if (!serialTxFull_) {
        // [B] MC68901 § 6.3 p. 6-6 et MK68901 p. 18. Après épuisement
        // du TDR, enchaîner des SCR sans simuler un chargement par le CPU.
        if (stops || !continuation) return;
        serialTxKind_ = 3;
        serialTxByte_ = uint8_t(timer_[0x27] & ((1u << bits) - 1));
        scheduleSerialTxHalfBits(halfBits, true);
        return;
    }
    serialTxKind_ = 0;
    serialTxByte_ = serialTxHolding_;
    serialTxByte_ &= uint8_t((1u << bits) - 1);
    const int64_t when = continuation ? serialTxCycle_ + (serialTxRemainder_ != 0) : writeEventTime();
    serialTxFull_ = false;
    scheduleSerialTxHalfBits(halfBits, continuation);
    raiseAt(SRC_TXEMPTY, when);
}

// Un cycle de TC en cycles CPU, arrondi au-dessus : TC = 2,4576 MHz / (2 × données × prédiviseur). serialClockFactor_
// inclut la division d’horloge, à retirer ici. [B] MC68901 Fig. 6-2, CLK.
int64_t Mfp::serialTcCycles() const {
    const uint8_t ucr = timer_[0x29];
    const int clockDivisor = (ucr & 0x80) ? 16 : 1;
    return (clkCpuHz_ * 2 * serialClockFactor_ / clockDivisor + 2457599) / 2457600;
}

void Mfp::scheduleSerialTxHalfBits(int halfBits, bool continuation) {
    const int divisor = 2457600;
    if (!continuation) { serialTxCycle_ = sched_->liveNow(); serialTxRemainder_ = 0; }
    if (serialTxDivisor_ != divisor) serialTxRemainder_ = 0;
    serialTxDivisor_ = divisor;
    const int64_t total = clkCpuHz_ * halfBits * serialClockFactor_ + serialTxRemainder_;
    serialTxCycle_ += total / divisor;
    serialTxRemainder_ = total % divisor;
    const int64_t bit = clkCpuHz_ * 2 * serialClockFactor_;
    serialTxFrameClearCycle_ = serialTxCycle_ + (serialTxRemainder_ + bit + divisor - 1) / divisor;
    serialTxBusy_ = true;
    sched_->schedule(txSource(), serialTxCycle_ + (serialTxRemainder_ != 0));
}

// [B] MC68901 Fig. 6-4 p. 6-7 ; MC68HC901 § 7.3.2 : END immédiat si aucun caractère ne reste en vol.
// [B] MC68901 § 6.3.1 p. 6-6, Fig. 6-3 p. 6-5, Fig. 6-4 p. 6-7 ; [D] MAME mc68901.cpp:1394-1407 @ ce391499d37d (tx_clock) :
// END déclenche TXERR, AT active RE puis se désarme.
void Mfp::finishSerialTx(int64_t when) {
    if (!serialTxEnd_) {
        serialTxEnd_ = true;
        raiseAt(SRC_TXERR, when);
    }
    if (timer_[0x2D] & 0x20) {
        timer_[0x2B] |= 1;
        timer_[0x2D] &= ~0x20;
    }
}

void Mfp::onSerialTxEvent() {
    if (!serialTxBusy_) return;
    advanceSerialTx(sched_->firingDue());
}

void Mfp::advanceSerialTx(int64_t when) {
    serialTxBusy_ = false;
    // [B] MK68901 p. 17 : un seul underrun entre deux écritures UDR,
    // même si le logiciel a déjà effacé UE en lisant le TSR.
    const bool filler = serialTxKind_ == 3;
    if (filler) serialTxKind_ = 0;
    if (serialTxKind_ != 0) {
        const uint8_t kind = serialTxKind_;
        serialTxKind_ = 0;
        if (!(timer_[0x2D] & 1)) {
            // [B] MC68901 Fig. 6-4 p. 6-7 : émetteur coupé en bouclage, SO forcé haut.
            if (loopback_ || internalSerialLoopback()) receiveSerialBreakEnd(when);
            finishSerialTx(when);
            return;
        }
        const bool sendBreak = (timer_[0x2D] & 8) && (timer_[0x29] & 0x18);
        if (kind == 1 && sendBreak && (loopback_ || internalSerialLoopback()))
            receiveSerialBreak(when);
        if (kind == 1 && sendBreak) {
            // [B] MK68901 p. 18 ; MC68HC901 § 7.3.2 p. 7-8 : TSR inchangé ;
            // UE et IPR doivent être libres
            // pour observer chaque frontière normale pendant le BREAK.
            // [D] MAME mc68901.cpp:1387, 1409, 1470-1474 @ ce391499d37d (tx_clock) laisse aussi le TSR inchangé
            // (pas d'UE sous BREAK), mais n'y lève AUCUNE interruption : l'IRQ à chaque
            // frontière ne repose que sur [B] (vérifié le 2026-11-10).
            if (!serialTxUnderrun_ && !(ipra & (1u << (SRC_TXERR & 7)))) raiseAt(SRC_TXERR, when);
            startSerialTx(true);
        } else if (serialTxFull_ || sendBreak) startSerialTx(true);
        else if (!serialTxUnderrun_) {
            serialTxUnderrunClearCycle_ = when + serialTcCycles();
            serialTxUnderrun_ = true; raiseAt(SRC_TXERR, when);
        }
        return;
    }
    if (serialSink_) serialSink_(serialTxByte_);
    // [D] MAME mc68901.cpp:1085-1094, 1100-1111 @ ce391499d37d (rc_w, tc_w) sélectionne le mode H/L courant à chaque front, sans latch au
    // départ. Ici il est évalué à la livraison de l'octet : une commutation au
    // milieu d'une trame ne reconstruit pas les bits partiels ni leurs erreurs.
    if (loopback_ || internalSerialLoopback()) receiveSerialByte(serialTxByte_, when);
    if (!(timer_[0x2D] & 1)) {
        finishSerialTx(when);
    } else if (!filler && !serialTxFull_ && !serialTxUnderrun_ && !((timer_[0x2D] & 8) && (timer_[0x29] & 0x18))) {
        // [B] MC68901 Fig. 6-4 p. 6-7 ; MK68901 p. 17 ; [D] MAME mc68901.cpp:1409-1417, 530-537, 961-967,
        // 1011-1015 @ ce391499d37d (tx_clock, REGISTER_TSR, REGISTER_UDR) :
        // UE est mémorisé jusqu'à lecture TSR ou TE=0.
        // Écrire/recharger TDR ne l'efface pas et ne crée pas un nouveau front.
        serialTxUnderrunClearCycle_ = when + serialTcCycles();
        serialTxUnderrun_ = true; raiseAt(SRC_TXERR, when);
    }
    startSerialTx(true);
}

// [B] MC68901 § 2.1.3.2 p. 2-2, Table 1-1 p. 1-2 :
// Les registres MFP sont sur les adresses IMPAIRES à partir de $FFFA00.
// On indexe par l'offset bas (addr & 0x3F).
uint8_t Mfp::read8(uint32_t addr) {
    updateTimers();          // ≙ MFP_UpdateTimers en tête de MFP_*_ReadByte
    switch (addr & 0x3F) {
        case 0x01: {                // GPIP : lignes d'ENTRÉE matérielles (les écritures
                                    // CPU sur $FFFA01 ne doivent pas les écraser).
            // [B] MC68901 § 4.2.1 p. 4-1 :
            // Lignes en SORTIE (DDR=1) → on relit le verrou écrit par le CPU ; lignes
            // en ENTRÉE (DDR=0) → la valeur calculée par gpipInput() ([D] Hatari
            // MFP_GPIP_ReadByte_Main, mfp.c:2015-2016 @ f0736b24 : GPIP = (GPIP & DDR) | (entrées & ~DDR)).
            // ddr vaut 0 par défaut (tout en entrée) → le résultat reste exactement les entrées.
            const uint8_t v = gpipInput();
            uint8_t r = uint8_t((gpip & ddr) | (v & ~ddr));
            if (gpipHook_) gpipHook_(r);     // adaptateur sur le port série (PortDevices)
            return r;
        }
        case 0x03: return aer;
        case 0x05: return ddr;
        case 0x07: return iera;
        case 0x09: return ierb;
        case 0x0B: return ipra;
        case 0x0D: return iprb;
        case 0x0F: return isra;
        case 0x11: return isrb;
        case 0x13: return imra;
        case 0x15: return imrb;
        // (diag lectures TBDR : cf. case 0x21 ci-dessous)
        // [B] MC68901 Fig. 3-2 p. 3-2 ; MC68HC901 § 4.1.3 p. 4-3 ;
        // [D] MAME mc68901.cpp:641, 510 @ ce391499d37d (REGISTER_VR) : bits2..0 inutilisés,
        // toujours lus à zéro, y compris depuis un ancien état brut sauvegardé.
        case 0x17: return uint8_t(vr & 0xF8);
        case 0x1B: return tbcr_;     // Timer B control
        case 0x1F: {                          // TADR : compteur VIVANT de Timer A
            const uint8_t r = readTimerData(0);
            // DIAG (NEOST_MFPRD_DIAG=1) : lectures TADR/TBDR datées — à diff'er
            // contre Hatari --trace mfp_read (chantier Closure : la démo mesure
            // par les compteurs de timers, cf. docs/CLOSURE_CHANTIER.md).
            static const bool d = neost::env::get("NEOST_MFPRD_DIAG") != nullptr;
            if (d) neost::log::err("[MFPRD] TADR=%02X\n", r);
            return r;
        }
        case 0x21: {                          // TBDR : compteur VIVANT de Timer B
            const uint8_t r = readTimerData(1);
            static const bool d = neost::env::get("NEOST_MFPRD_DIAG") != nullptr;
            if (d) neost::log::err("[MFPRD] TBDR=%02X\n", r);
            return r;
        }
        case 0x23: return readTimerData(2);  // TCDR : compteur VIVANT de Timer C
        case 0x25: return readTimerData(3);  // TDDR : compteur VIVANT de Timer D
        // [B] MC68901 Fig. 6-3 p. 6-4 : OE s'efface à la lecture du RSR, BF à celle de l'UDR.
        case 0x2B: {                 // RSR : bit7 = Buffer Full ; bit6 = Overrun Error
            const uint8_t v = uint8_t((timer_[0x2B] & 0x3F) | (rxFull_ ? 0x80 : 0) | (rxOverrun_ ? 0x40 : 0));
            rxOverrun_ = false;      // les bits d'erreur du RSR se vident à la LECTURE (pas l'UDR)
            // B lu : le BREAK est acquitté ; si la ligne est déjà revenue au mark, B retombe.
            if ((v & 0x08) && (timer_[0x29] & 0x18)) {
                rxBreakAcked_ = true;
                if (!rxBreakLine_) clearSerialBreak(sched_ ? sched_->liveNow() : 0);
            }
            return v;
        }
        case 0x2D:
            // [B] MC68901 Fig. 6-4 p. 6-7 : BE, UE et END en lecture seule ; la lecture du TSR efface UE.
            // [B] MK68901 p. 17, MC68HC901 § 7.3.2 p. 7-8 : il faut un cycle complet de TC entre la pose de UE et son effacement.
            if (sched_) {
                const uint8_t status = uint8_t((timer_[0x2D] & 0x2F) |
                    (!serialTxFull_ ? 0x80 : 0) | (serialTxUnderrun_ ? 0x40 : 0) |
                    (serialTxEnd_ ? 0x10 : 0));
                if (sched_->liveNow() >= serialTxUnderrunClearCycle_)
                    serialTxUnderrun_ = false;
                return status;
            }
                                    // TSR : bit7 = Buffer Empty (TX instantané, [D] Hatari
                                     // RS232_TSR_ReadByte, rs232.c:662-666 @ f0736b24) ; bit6 = Underrun Error. Notre
                                     // transmetteur « instantané » tourne à vide dès qu'il est
                                     // inactif → underrun (le test série attend cette erreur).
            return uint8_t(timer_[0x2D] | 0x80 | (loopback_ ? 0x40 : 0));
        // [B] MC68901 Fig. 6-3 p. 6-4 ; MK68901 p. 15 : OE et son interruption attendent la lecture de l'UDR.
        case 0x2F:                   // UDR : lecture → consomme l'octet reçu (l'overrun, lui,
                                     // ne se vide qu'à la lecture du RSR → le handler RxErr le voit)
            // [D] MAME mc68901.cpp:539-554 @ ce391499d37d (REGISTER_UDR) retourne toujours le registre RX, même BF=0.
            // Une lecture vide ne révèle pas le registre TX distinct.
            rxFull_ = false;
            if (rxBreakPending_) {
                // [B] MC68901 § 6.2.3 p. 6-5 : B seul (cas 1), ou B et OE (cas 2), à la lecture de l'UDR.
                rxBreakPending_ = false;
                timer_[0x2B] |= 0x08;
                if (!rxPendingOverrun_)
                    raiseAt((iera & 0x08) ? SRC_RXERR : SRC_RXFULL, sched_ ? sched_->liveNow() : 0);
            }
            if (rxPendingOverrun_) {
                rxPendingOverrun_ = false;
                rxOverrun_ = true;
                // OE devient visible et RXERR naît à cette lecture, pas au
                // caractère perdu : elle ouvre le buffer encore occupé jusque-là.
                // [B] MC68901 § 6.2.1 p. 6-4, MK68901 p. 16 : canal d'erreur désactivé, elle part sur Buffer Full.
                raiseAt((iera & 0x08) ? SRC_RXERR : SRC_RXFULL, sched_ ? sched_->liveNow() : 0);
            }
            return rxByte_;
        default:   return timer_[addr & 0x3F];   // autres timers/USART : relisables
    }
}

void Mfp::write8(uint32_t addr, uint8_t v) {
    // Les fins TX/BREAK déjà échues précèdent la modification MMIO.
    bool caughtUpTx = false;
    if (sched_) while (serialTxBusy_) {
        const int64_t remaining = sched_->rawCyclesUntil(txSource());
        if (remaining == INT64_MIN || remaining > 0) break;
        const int64_t when = sched_->liveNow() + remaining;
        sched_->cancel(txSource()); advanceSerialTx(when);
        caughtUpTx = true;
    }
    // Élire ces fronts à leur échéance, avant que updateTimers ne traite la
    // frontière MMIO courante ; TXEMPTY reste daté même hors dispatch.
    if (caughtUpTx) flushIrqUpdate();
    updateTimers();          // ≙ MFP_UpdateTimers en tête de MFP_*_WriteByte
    switch (addr & 0x3F) {
        // [B] MC68901 § 4.2.1 p. 4-1 ; note du § 4.2.2 p. 4-2 pour l'écriture AER.
        case 0x01: gpip = v; break;   // latch des bits de SORTIE (les entrées sont calculées)
        // Écriture AER : un changement du front actif peut DÉCLENCHER une IRQ GPIP même
        // sans transition de la ligne d'entrée (cf. gpipUpdateInterrupt / démos « M »).
        // GPIP (0x01) et DDR (0x05) ne peuvent PAS lever de front ici : les bits d'entrée
        // sont calculés (gpipInput, inchangé par ces écritures) et les bits de sortie sont
        // exclus (DDR=1). On ne réévalue donc que sur AER. [D] Hatari mfp.c:2725-2730,2847-2848 @ f0736b24 :
        // ses appels sur GPIP et DDR ne basculent aucune entrée.
        // [B] Mostek MK68901 (déc. 1982) p. 4 : le détecteur est un XOR de l'AER et du TAMPON D'ENTRÉE.
        // [F] Broche repassée de sortie à entrée : aucune fiche ne dit si ce tampon suit la broche en sortie.
        // Tranché par une écriture DDR, ligne externe opposée au verrou, sur vrai MFP.
        case 0x03: { const uint8_t aerOld = aer;
                     if (((aerOld ^ v) & 8) && timerBEdgeSink_) timerBEdgeSink_((v & 8) != 0);
                     aer = v;
                     gpipUpdateInterrupt(gpipInput(), gpipInput(), aerOld, aer);
                     // [B] MC68901 janv. 1984 § 5.1.3 p. 5-4 : en event-count, changer le bit
                     // de front « may produce a count pulse » ; § 4.2.2, note p. 4-2 : le
                     // détecteur est un XOR du bit et de l'entrée. L'impulsion naît donc quand
                     // l'entrée vaut déjà le nouveau bit. Divergence avec [D] Hatari
                     // mfp.c:2742-2810 @ f0736b24, qui ne compte rien. Timer B : Machine::retargetTimerB.
                     if (((aerOld ^ v) & 0x10) && (timer_[0x19] & 0x0F) == 0x08
                         && tai_ == (((v >> 4) & 1) != 0))
                         countTimerAEvent();
                     // [B] MC68901 § 5.1.2 : l'AER définit aussi le niveau actif de TAI/TBI.
                     { const int64_t when = sched_ ? sched_->liveNow() : 0;
                       updatePulseGate(0, when); updatePulseGate(1, when); }
                     break; }
        case 0x05: if (ddr & ~v) NEOST_F("mfp.ddr_out_to_in");
                   ddr  = v; break;
        // [B] MC68901 § 2.1.4.1 p. 2-3, § 3.3.1 p. 3-3, § 3.3.2 et § 3.3.3 p. 3-5 :
        // Tout changement de IER/IPR/IMR/ISR/VR RÉ-ÉVALUE le signal IRQ (port Hatari :
        // MFP_UpdateIRQ_All après chaque écriture de ces registres) — daté du cycle
        // d'écriture : démasquer une requête déjà pendante fait monter IRQ MAINTENANT
        // (visible du CPU 4 cycles plus tard), pas à la date d'arrivée de la requête.
        // Désactiver un canal (IER=0) efface aussi son interruption pendante.
        case 0x07: iera = v; ipra &= iera; updateIrq(writeEventTime()); break;
        case 0x09: ierb = v; iprb &= ierb; updateTbiTracking(); updateIrq(writeEventTime()); break;
        // [B] MC68901 § 3.3.2 p. 3-5, § 3.4.3 p. 3-6 :
        // IPR/ISR : on n'EFFACE que les bits écrits à 0 (les 1 laissent inchangé).
        case 0x0B: ipra &= v; updateIrq(writeEventTime()); break;
        case 0x0D: iprb &= v; updateIrq(writeEventTime()); break;
        case 0x0F: isra &= v; updateIrq(writeEventTime()); break;
        case 0x11: isrb &= v; updateIrq(writeEventTime()); break;
        case 0x13: imra = v; updateIrq(writeEventTime()); break;
        case 0x15: imrb = v; updateIrq(writeEventTime()); break;
        case 0x17: {
            // [B] MC68901 Fig. 3-2 p. 3-2, § 3.4.1 et § 3.4.2 p. 3-6. La Fig. 3-4(c) p. 3-4 écrit le contraire
            // (ISR posé si S=0, effacé si S=1) : elle contredit ces trois passages et MK68901 p. 8.
            // VR : vecteur d'interruption + bit3 = mode EOI (1 = software, 0 =
            // automatique). Le passage software→automatique (1→0) VIDE les bits
            // in-service ISRA/ISRB ([D] Hatari MFP_VectorReg_WriteByte, mfp.c:3132-3142 @ f0736b24) — sinon un
            // in-service resté posé bloque les IRQ de priorité inférieure pour
            // toujours.
            const uint8_t oldVr = vr;
            vr = v & 0xF8;
            if ((oldVr & 0x08) && !(v & 0x08)) { isra = 0; isrb = 0; }
            updateIrq(writeEventTime());
            break;
        }
        // TxCR : changement de mode (port des MFP_TimerXCtrl_WriteByte, [D] mfp.c:3176-3187 @ f0736b24) — une valeur
        // INCHANGÉE ne redate pas le timer ; un arrêt fige le compteur courant ; un
        // démarrage part du compteur (continuation), pas de la recharge.
        case 0x19: writeTimerCtrl(0, uint8_t(v & 0x0F)); break;           // TACR (bit4 : reset de TAO, [B] MC68901 § 5.2.2 p. 5-5 ; ignoré, TAO non câblée, [B] schéma 520ST)
        case 0x1B: writeTimerCtrl(1, uint8_t(v & 0x0F)); break;           // TBCR (0x08 = event-count ; 1-7 = délai)
        case 0x1D: writeTimerCtrl(2, uint8_t((v >> 4) & 0x07));           // TCDCR : C bits 4-6, D bits 0-2
                   writeTimerCtrl(3, uint8_t(v & 0x07));
                   updateSerialConfig(); break;   // Timer D = horloge USART (cf. [D] mfp.c:3311 @ f0736b24)
        // [B] MC68901 § 5.2.1 p. 5-5, MK68901 p. 10 ; [D] mfp.c:3353-3358 @ f0736b24.
        // TxDR : SEULE la valeur de recharge change. Un timer en délai qui court n'est
        // NI rechargé NI redaté (cf. MFP_TimerAData_WriteByte : « if timer is running
        // do not set ») — Captain Blood réécrit TADR en boucle et compare au compteur
        // VIVANT qui continue de décompter ; un timer ARRÊTÉ (ctrl=0) charge aussi le
        // compteur. Le nouveau délai s'applique au prochain rechargement.
        case 0x1F: timer_[0x1F] = v; taReload_ = v;                       // TADR
                   // [B] MC68901 § 5.1.2 : mesurer des impulsions successives exige de réécrire le
                   // compteur entre deux ; une écriture pendant l'impulsion attend le rechargement.
                   if (timerCtrl(0) == 0 || (timerPulseMode(0) && !pulseGateActive(0))) taCounter_ = v;
                   break;
        case 0x21: tbReload_ = v;                                         // TBDR
                   if (timerCtrl(1) == 0 || (timerPulseMode(1) && !pulseGateActive(1))) tbCounter_ = v;
                   break;
        case 0x23: timer_[0x23] = v;                                      // TCDR
                   if (timerCtrl(2) == 0) tcCounter_ = v;
                   break;
        case 0x25: timer_[0x25] = v;                                      // TDDR
                   if (timerCtrl(3) == 0) tdCounter_ = v;
                   updateSerialConfig(); break;   // nouveau diviseur → bauds USART ([D] mfp.c:3474 @ f0736b24)
        case 0x27: {                                                      // SCR
                   // [B] MC68901 § 6.1.2 p. 6-2 : les bits inutilisés sont mis à zéro à l'écriture, selon la
                   // longueur de mot. Le bit de parité, s'il existe, reste à la charge du programme.
                   const int len = 8 - ((timer_[0x29] >> 5) & 3) + ((timer_[0x29] & 0x04) ? 1 : 0);
                   timer_[0x27] = len >= 8 ? v : uint8_t(v & ((1u << len) - 1));
                   break;
        }
        case 0x29: timer_[0x29] = v & 0xFE;                               // UCR, [B] Fig. 6-2 p. 6-3 : bit 0 lu à zéro
                   updateSerialConfig();
                   if (sched_ && serialTxKind_ == 1 && !(v & 0x18)) {
                       sched_->cancel(txSource());
                       serialTxBusy_ = false; serialTxKind_ = 0;
                   }
                   startSerialTx(false); break;   // UCR synchrone rend B inopérant ([B] MC68901 Fig. 6-4 p. 6-7 ; MC68HC901 § 7.3.2)
        case 0x2B:
                   if (!(v & 1)) {
                       // [B] MC68901 Fig. 6-3 p. 6-5, MK68901 p. 15 : RE=0 coupe aussitôt et efface tous les drapeaux.
                       // [D] MAME mc68901.cpp:920-926 @ ce391499d37d (REGISTER_RSR) : RE=0 remet le RSR entier à zéro,
                       // sans effacer les données RX ni les IRQ MFP déjà pendantes.
                       timer_[0x2B] = 0;
                       rxFull_ = rxOverrun_ = rxPendingOverrun_ = false;
                       rxBreakAcked_ = rxBreakPending_ = false;
                   } else {
                       // [B] MC68901 Fig. 6-3 p. 6-4 et p. 6-5 ; [D] MAME mc68901.cpp:927-955 @ ce391499d37d (REGISTER_RSR) :
                       // seuls RE/SS sont contrôlables ;
                       // F/S l'est aussi en synchrone. BF/OE/PE/FE/M/CIP et
                       // le bit Break asynchrone appartiennent au récepteur.
                       const uint8_t writable = (timer_[0x29] & 0x18) ? 0x03 : 0x0B;
                       timer_[0x2B] = uint8_t((timer_[0x2B] & ~writable) | (v & writable));
                   }
                   // Le transport hôte garde sa cadence du fil ; réacquisition
                   // après réactivation au milieu d'un caractère non modélisée.
                   break;
        case 0x2D:
                   timer_[0x2D] = v & 0x2F;
                   if (!(v & 1)) {
                       serialTxUnderrun_ = false;
                       if (sched_ && !serialTxBusy_) finishSerialTx(writeEventTime());
                   }
                   else {
                       serialTxEnd_ = false;
                       if (sched_ && serialTxKind_ == 1 && !((v & 8) && (timer_[0x29] & 0x18))) {
                           NEOST_F("mfp.end_of_break_stopbit");
                           sched_->cancel(txSource());
                           serialTxBusy_ = false; serialTxKind_ = 2;
                           if (loopback_ || internalSerialLoopback()) receiveSerialBreakEnd(writeEventTime());
                           // [F] Déduction du « end-of-break stop bit » ([B] MC68901 § 6.3 p. 6-6 le nomme,
                           // MC68HC901 p. 7-8) : un bit de mark avant TDR/UE. Tranché par une capture de SO. Ancrage MMIO,
                           // phase TC initiale non modélisée, pas de mesure matérielle.
                           scheduleSerialTxHalfBits(2, false);
                       } else startSerialTx(false);
                   }
                   break;
        case 0x2F:
                   if (sched_) {
                       if (serialTxFull_) NEOST_F("mfp.udr_overwrite_tdr");
                       serialTxHolding_ = v; serialTxFull_ = true;
                       startSerialTx(false);
                       break;
                   }
                   timer_[0x2F] = v;                  // UDR : octet émis sur le port série
                   if (serialSink_) serialSink_(v);   // (RS-232). On le transmet aussitôt
                   // TX : le buffer d'émission se vide dès l'octet parti (TX instantané) —
                   // canaux 10 (buffer vide) et 9 (underrun) si le TRANSMETTEUR est activé
                   // (TSR bit0 TE), branché ou non : Hatari lève TRN_BUF_EMPTY à CHAQUE
                   // émission ([D] rs232.c:569 @ f0736b24), sans condition de bouclage ni de récepteur.
                   // L'ancien gating « loopback ET RE » tuait la TX pilotée par IRQ : un
                   // terminal qui arme IERA bit2 et attend le canal 10 pour envoyer
                   // l'octet suivant (STiK, streaming modem) émettait UN octet puis
                   // attendait pour toujours. raise() ne pose l'IPR que si IER arme le
                   // canal → aucune IRQ parasite pour les impressions série normales.
                   if (timer_[0x2D] & 0x01) {          // TSR bit0 = Transmitter Enable
                       raise(SRC_TXERR);               // canal 9  : underrun (TX idle après envoi)
                       raise(SRC_TXEMPTY);             // canal 10 : buffer d'émission vidé
                   }
                   // Le repli instantané conserve les mêmes registres RX/OE.
                   if (loopback_ || internalSerialLoopback()) receiveSerialByte(v, writeEventTime());
                   break;
        default: timer_[addr & 0x3F] = v; break;      // autres timers/USART : mémorisés
    }
}

// -----------------------------------------------------------------------------
//  [B] MC68901 § 2.1.6.3 p. 2-4, Fig. 7-3 p. 7-3, Fig. 6-2 p. 6-3 ; MC68HC901 § 7.1.3.
//  [D] MAME mc68901.cpp:175, 233-258, 1248, 1455-1463 @ ce391499d37d (PRESCALER, timer_count,
//  /16 de rx_clock et tx_clock). [B] Horloge 2,4576 MHz, TDO relié à TC et RC : schémas 520ST, 1040ST, Mega ST,
//  STE (cf. Mfp.hpp) ; Spéc. ST 1986 § 5.4, PDF p. 18 (p. 16).
//  Timer D : 2,4576 MHz / prescaler / données ; sortie basculée à chaque
//  expiration (/2). UCR bit7 choisit
//  /16 ou /1 en synchrone comme en asynchrone (Fig. 6-2).
//  Aucun arrondi tty hôte : le débit effectif appartient au matériel émulé.
// -----------------------------------------------------------------------------
void Mfp::updateSerialConfig() {
    const int ctrl = timer_[0x1D] & 0x07;          // prescaler Timer D (mode délai)
    if (!ctrl) return;                             // Timer D arrêté → config inchangée
    static constexpr int kDiv[8] = {0, 4, 10, 16, 50, 64, 100, 200};
    const int data = timer_[0x25] ? timer_[0x25] : 256;   // données 0 = 256
    const uint8_t ucr = timer_[0x29];
    const int clockDivisor = (ucr & 0x80) ? 16 : 1;
    // Le facteur est figé même si Timer D est arrêté ensuite. La division /2
    // de sa sortie s'annule avec les demi-bits du format dans les durées RX/TX.
    serialClockFactor_ = data * clockDivisor * kDiv[ctrl];
    const int baud = 2457600 / (2 * serialClockFactor_);
    if (baud == serialBaud_ && ucr == serialUcr_) return;   // rien de neuf → silence
    serialBaud_ = baud;
    serialUcr_  = ucr;
    // ⚠ ZONE CHAUDE — trace PLAFONNÉE. Le Timer D cadence l'USART, mais les jeux le
    // reprogramment en permanence pour tout autre chose (interruptions musique/raster) :
    // chaque écriture recalculait un « nouveau débit » et écrivait sur stderr. New Zealand
    // Story inondait ainsi le terminal de « USART : 3 bauds » à la trame, et l'écriture
    // synchrone sur un terminal attaché coûtait des trames (underruns audio observés).
    // Hatari ne journalise cela qu'en LOG_TRACE (rs232.c). On garde les premières lignes —
    // celles du boot TOS sont informatives — puis on se tait. NEOST_MFP_TRACE=1 rétablit tout.
    static const int  kMaxLogs = 8;
    static int        nLogs    = 0;
    static const bool traceAll = neost::env::get("NEOST_MFP_TRACE") != nullptr;
    if (!traceAll && !neost::log::verbose()) return;   // terminal sobre du GUI (util/Log.hpp)
    if (!traceAll && nLogs > kMaxLogs) return;
    if (!traceAll && nLogs == kMaxLogs) {
        ++nLogs;
        neost::log::err("[mfp] USART: further reconfigurations are silent "
                                "(Timer D repurposed by the program; NEOST_MFP_TRACE=1 to see them all)\n");
        return;
    }
    ++nLogs;
    static const char* kStops[4] = {"sync", "1", "1.5", "2"};   // UCR bits 3-4
    neost::log::err("[mfp] USART: %d baud, %d%c%s (UCR=$%02X, TDDR=%d, prescaler /%d)\n",
                    baud, 8 - ((ucr >> 5) & 3),                    // taille du mot (bits 5-6)
                    (ucr & 4) ? ((ucr & 2) ? 'E' : 'O') : 'N',     // parité (bits 1-2)
                    kStops[(ucr >> 3) & 3], ucr, data, kDiv[ctrl]);
}

// -----------------------------------------------------------------------------
//  Timers en mode DÉLAI (A/C/D) datés sur l'ordonnanceur (cf. docs/CYCLE_ACCURACY).
//  [B] Quartz de 2,4576 MHz : schémas 520ST, 1040ST, Mega ST, STE, Mega STE. [D] CPU et ratio : Hatari cycInt.c:38-45 @ f0736b24.
//  Le MFP tourne à 2457600 Hz, le CPU à 8021248 Hz : ratio EXACT 31333/9600
//  (même conversion entière qu'Hatari cycInt.c, sans flottant). Ce rapport est celui du
//  quartz PAL par défaut ; un autre quartz CPU (setClock) donne cpuHz/2 457 600, réduit.
// -----------------------------------------------------------------------------
// [B] MC68901 Fig. 5-3 p. 5-6 : codes de contrôle et prescalers.
// Prescalers MFP et utilitaires communs aux timers. Ctrl 8 = event-count, géré par
// hblank()/TAI ; ctrl 9-15 = modes « pulse » des timers A/B (bit3 + bits 0-2 ≠ 0).
// [B] MC68901 Advance Information (Motorola, janv. 1984) § 5.1.2, PDF p. 27 : TAI/TBI
//     pilotent le comptage et les canaux d'IRQ de I4/I3 répondent à leurs transitions.
//     extern/datasheets/MC68901_Jan84.pdf (sha256 5441a092)
//     Le comptage suit l'entrée (actif = niveau égal au bit d'AER), et l'IRQ du canal I4/I3
//     part sur le front OPPOSÉ à celui que l'AER définit normalement.
// [D] Hatari mfp.c @ f0736b24, MFP_StartTimer_AB : « pulse width mode -> delay mode ». NeoST
//     s'en écarte volontairement : la fiche prime. Ne pas réaligner.
static constexpr int kMfpDiv[8] = {0, 4, 10, 16, 50, 64, 100, 200};
int Mfp::timerCOutputDivider() const {
    const int ctrl = timerCtrl(2);
    // [B] MC68901 § 5.1.1 : la sortie bascule à chaque passage à zéro.
    const int reload = timer_[0x23] ? timer_[0x23] : 256;
    return 2 * kMfpDiv[ctrl] * reload;
}
static inline int delayCtrl(int ctrl) { return (ctrl > 8) ? (ctrl & 0x07) : ctrl; }
static inline bool isPulseCtrl(int ctrl) { return ctrl > 8; }
static constexpr Scheduler::Source kTimerSrc[4] = {
    Scheduler::TIMER_A, Scheduler::TIMER_B_DELAY, Scheduler::TIMER_C, Scheduler::TIMER_D };

Scheduler::Source Mfp::timerSource(int timer) const {
    return secondTtMfp_ ? static_cast<Scheduler::Source>(Scheduler::TT_TIMER_A + timer) : kTimerSrc[timer];
}

bool Mfp::timerPulseMode(int timer) const {
    return timer < 2 && isPulseCtrl(timerCtrl(timer));
}

// [B] MC68901 § 5.1.2, p. 5-2 : l'entrée auxiliaire est active au niveau de son bit d'AER
// (GPIP4 pour TAI, GPIP3 pour TBI) ; le prescaler et le compteur ne tournent que pendant ce niveau.
bool Mfp::pulseGateActive(int timer) const {
    return timer == 0 ? tai_ == bool(aer & 0x10) : tbi_ == bool(aer & 0x08);
}

// [B] MC68HC901 § 2.9.1 p. 2-4 et MK68901 p. 12 : en mode pulse, les canaux de I4/I3 répondent à TAI/TBI,
// sur la transition opposée à celle que définit le bit d'AER, d'où l'entrée inversée. Les lectures du
// GPIP gardent les vraies lignes I3/I4.
// [B] MC68HC901 § 6.1.3 p. 6-3 et MK68901 p. 13 : en event-count, I3/I4 restent des entrées d'interruption.
// [D] mfp.v:387 @ a00deb5b et Hatari mfp.c @ f0736b24 aussi. MC68901 (Jan 1984) § 2.1.6.2 p. 2-4 et § 5.1.3
// p. 5-3 dit l'inverse, comme le TS68HC901 (SGS-Thomson, p. 6 et 19) : il couperait l'IRQ clavier de tout
// programme en Timer A event-count.
// [B] Tranché par le concepteur : Mostek, p. 10, « The interrupt channel associated with the input (I3 for TBI or
// I4 for TAI) is allowed to function normally », et sa fig. 15 ne commute l'entrée du canal que sur le mode pulse.
// Motorola se corrige elle-même dans le MC68HC901. L'addendum STE p. 24, qui propose Timer A en event-count,
// ne signale aucune gêne pour l'IRQ clavier.
uint8_t Mfp::gpipIrqView(uint8_t gpip) const {
    const int a = timerCtrl(0), b = timerCtrl(1);
    if (a > 8) gpip = uint8_t((gpip & ~0x10) | (!tai_ ? 0x10 : 0));
    if (b > 8) gpip = uint8_t((gpip & ~0x08) | (!tbi_ ? 0x08 : 0));
    return gpip;
}

// TBI n'a besoin d'être suivi qu'en mode pulse : les jeux à rasters ne paient pas deux événements par ligne.
void Mfp::updateTbiTracking() {
    const bool wanted = timerPulseMode(1) || (secondTtMfp_ && timerBEventCount());
    if (wanted != tbiTracked_) {
        tbiTracked_ = wanted;
        if (tbiPulseSink_) tbiPulseSink_(wanted);
    }
}

// Arrêt ou reprise d'un timer en mode pulse après un changement de l'entrée ou de l'AER.
// [B] MK68901 (SGS-Thomson) p. 9 : un timer arrêté garde son compteur, le reste du prescaler est perdu.
//
// Retombée de l'entrée dans la dernière horloge des timers avant un décompte : le décompte
// engagé est PERDU (storeStoppedCounter sans tickLatched), alors que l'arrêt par TxCR = 0 le
// garde. [B] MC68901 janv. 1984 § 5.1.2 p. 5-2 : l'entrée négative arrête « le prescaler et le
// compteur principal » — elle porte donc aussi sur l'étage qui décompte, ce que TxCR = 0 ne
// fait pas dans [D] MiSTery mfp_timer.v:170-172,202 @ a00deb5 (delay_mode = control[3] == 0
// reste vrai à l'arrêt). Lecture du texte, pas preuve : la Fig. 5-1 ne dessine que le canal
// d'interruption, et MiSTery ne modélise pas la porte (l. 145,175-176,201 : prescaler libre
// tant que control[2:0] ≠ 0, décompte exigeant un front synchronisé de T_I). [F] Tranché par : une retombée de TAI placée dans la dernière
// horloge avant un décompte sur un vrai 68901, compteur relu ensuite.
void Mfp::updatePulseGate(int timer, int64_t when) {
    if (!sched_ || !timerPulseMode(timer)) return;
    const bool armed = sched_->rawCyclesUntil(timerSource(timer)) != INT64_MIN;
    if (pulseGateActive(timer)) {
        if (!armed) scheduleTimerAt(timer, when, /*fromCounter=*/true);
    } else if (armed) {
        if (const int64_t remSub = timerDueSub_[timer] - when * 256; remSub > 0) {
            const int div = kMfpDiv[delayCtrl(timerCtrl(timer))];
            const int64_t clockSub = (int64_t(256) * clkNum_) / clkDen_;
            if (liveTimerCount(remSub, div, 256) != liveTimerCount(remSub - clockSub, div, 256))
                NEOST_F("mfp.pulse_gate_fall_drops_latched_count");
        }
        storeStoppedCounter(timer, when);
        timerDueSub_[timer] = 0;
        sched_->cancel(timerSource(timer));
    }
}

// [D] TBI = signal DE de la vidéo : Hatari mfp.c:207 @ f0736b24. Machine ne le pilote que pendant le mode pulse du Timer B.
void Mfp::setTbiLine(bool level, int64_t when) {
    if (tbi_ == level) return;
    const uint8_t before = gpipIrqView(gpipInput());
    tbi_ = level;
    updatePulseGate(1, when);
    gpipEdges(before, gpipIrqView(gpipInput()), aer, aer, when);
    if (secondTtMfp_ && level == timerBStartOfLine()) hblankAt(when);
}

int Mfp::timerCtrl(int timer) const {
    switch (timer) {
        case 0:  return timer_[0x19] & 0x0F;          // TACR
        case 1:  return tbcr_ & 0x0F;                 // TBCR
        case 2:  return (timer_[0x1D] >> 4) & 0x07;   // TCDCR moitié C
        default: return timer_[0x1D] & 0x07;          // TCDCR moitié D
    }
}

uint8_t& Mfp::timerCounterRef(int timer) {
    switch (timer) {
        case 0:  return taCounter_;
        case 1:  return tbCounter_;
        case 2:  return tcCounter_;
        default: return tdCounter_;
    }
}

int64_t Mfp::timerPeriodSubCycles(int timer, bool fromCounter) const {
    const int ctrl = delayCtrl(timerCtrl(timer));
    if (ctrl < 1 || ctrl > 7) return 0;       // 0 = arrêté ; 8 = event-count (pas délai)
    int data;
    switch (timer) {                          // recharge, ou compteur courant (continuation)
        case 0:  data = fromCounter ? taCounter_ : timer_[0x1F]; break;  // A
        case 1:  data = fromCounter ? tbCounter_ : tbReload_;    break;  // B
        case 2:  data = fromCounter ? tcCounter_ : timer_[0x23]; break;  // C
        default: data = fromCounter ? tdCounter_ : timer_[0x25]; break;  // D
    }
    const int count = data ? data : 256;      // [B] MC68901 § 5.1.1 p. 5-2 : données = 0 → 256
    const int64_t mfpCycles = static_cast<int64_t>(kMfpDiv[ctrl]) * count;
    // Même unité interne qu'Hatari (CYCINT_SHIFT=8) : la conversion est tronquée
    // UNE FOIS à 1/256 cycle, puis cette fraction est conservée entre les périodes.
    // L'ancien calcul tronquait à chaque recharge en cycles entiers (ex. Timer C
    // 200 Hz : 40106 au lieu de 40106,238), d'où une dérive monotone timer/faisceau.
    return ((mfpCycles << 8) * clkNum_) / clkDen_;
}

int64_t Mfp::timerPeriodCycles(int timer, bool fromCounter) const {
    return timerPeriodSubCycles(timer, fromCounter) >> 8;
}

// [B] MC68901 Fig. 5-3 p. 5-6 pour l'arrêt. [D] Le reste : mfp.c:3176-3187,1413 @ f0736b24.
// [B] Prescaler changé timer en marche : premier Time Out « at an indeterminate time, (no less than one nor more
// than 200 timer clock cycles times the number in the time constant register) », Mostek MK68901 (déc. 1982,
// SHA-256 3598c321…), p. 9, repris par MK68901 (SGS-Thomson) p. 12. Motorola (MC68901 § 5.1.1 p. 5-1) omet
// « times the number ». Ce code relance une période entière depuis le dernier compteur
// mémorisé : dans la borne du concepteur.
// [F] La valeur exacte dans cette borne. Tranché par la mesure du premier délai après un tel changement sur vrai MFP.
// Port des MFP_TimerXCtrl_WriteByte (Hatari). Trois règles importantes :
//  - réécrire la MÊME valeur de contrôle ne touche à rien (pas de redatage) ;
//  - arrêter un délai en cours (1-7 → 0) fige le compteur courant, qui reste
//    relisible et sert de point de REPRISE si on redémarre sans réécrire TxDR ;
//  - démarrer programme l'échéance depuis le COMPTEUR (MFP_StartTimer_AB part
//    de TA_MAINCOUNTER), la recharge ne servant qu'aux rechargements suivants.
void Mfp::writeTimerCtrl(int timer, uint8_t newCtrl) {
    const int old = timerCtrl(timer);
    if (old == newCtrl) return;                       // valeur inchangée → aucun effet
    const int oldDelay = delayCtrl(old);
    if (oldDelay >= 1 && oldDelay <= 7 && delayCtrl(newCtrl) >= 1 && delayCtrl(newCtrl) <= 7)
        NEOST_F("mfp.prescaler_change_running");
    // [B] MC68901 § 5.1.2 : entrer dans le mode pulse ou en sortir peut lever une IRQ, parce
    // que l'entrée du canal change de source. Vue relevée AVANT le nouveau contrôle.
    const uint8_t viewBefore = gpipIrqView(gpipInput());
    // Niveau DE courant avant que la vue du canal change, pour les deux modes qui le lisent.
    if (timer == 1 && isPulseCtrl(newCtrl) && !tbiTracked_ && tbiPulseSink_) {
        tbiTracked_ = true;
        tbiPulseSink_(true);
    }
    // Un timer en mode pulse déjà arrêté par son entrée a son compteur à jour.
    const bool gatedOff = timer < 2 && isPulseCtrl(old) && !pulseGateActive(timer);
    const bool nowStopped = newCtrl == 0 || (timer < 2 && isPulseCtrl(newCtrl) && !pulseGateActive(timer));
    // [B] MC68901 § 5.1.1 p. 5-1, § 5.2.1 p. 5-5 : seules l'expiration et l'écriture de TxDR (timer
    // arrêté) rechargent le compteur principal. Quitter le délai pour le comptage d'événements, ou
    // passer entre délai et pulse actif, garde donc le compteur vivant. Divergence voulue avec
    // [D] Hatari mfp.c MFP_TimerACtrl_WriteByte @ 36a8acf0, qui ne le fige qu'à l'arrêt : il y revient
    // à sa valeur de départ. Délai → délai d'un autre prescaler : cf. l'en-tête, inchangé.
    const bool modeChanged = timer < 2 && (newCtrl == 8 || isPulseCtrl(old) != isPulseCtrl(newCtrl));
    if ((nowStopped || modeChanged) && !gatedOff && oldDelay >= 1 && oldDelay <= 7)
        storeStoppedCounter(timer, sched_ ? sched_->liveNow() : 0,    // fige le compteur vivant
                            /*tickLatched=*/newCtrl == 0);
    switch (timer) {                                  // mémorise le nouveau contrôle
        case 0: timer_[0x19] = newCtrl; break;
        case 1: tbcr_ = newCtrl; break;
        case 2: timer_[0x1D] = uint8_t((timer_[0x1D] & 0x0F) | (newCtrl << 4)); break;
        case 3: timer_[0x1D] = uint8_t((timer_[0x1D] & 0xF0) | newCtrl); break;
    }
    // Délai (1-7 ou pulse) → échéance fraîche depuis le compteur ; 0/8 → annule
    // l'échéance délai (scheduleTimerAt cancel via période nulle).
    scheduleTimer(timer);
    if (timer == 1) updateTbiTracking();
    if (timer < 2 && (old >= 8 || newCtrl >= 8))
        gpipEdges(viewBefore, gpipIrqView(gpipInput()), aer, aer, sched_ ? sched_->liveNow() : 0);
}

// [B] MC68901 Advance Information, janv. 1984, § 5.1.1 p. 5-1 et Fig. 5-3
// p. 5-6/5-7 (MC68901_Jan84.pdf, sha256 5441a092) : arrêter inhibe le comptage,
// sans changer le compteur ; seul le résidu du prescaler est perdu.
// Divergence volontaire avec [D] Hatari mfp.c:1645-1657 @ 36a8acf0 (MFP_ReadTimer_CD, même
// règle dans MFP_ReadTimer_AB) : sa recharge anticipée dans tout le dernier intervalle de
// prescaler contredit la fiche, et le titre qu'Hatari cite pour elle la contredit aussi.
// La routine de sauvegarde du MFP de ST Connexion (Punish Your Machine, écran F8 du menu
// HELP, $4F50 : TACR=1, TACR=0, relire TADR jusqu'à 01) se bloque avec cette règle dès
// qu'une impulsion marche→arrêt décompte : à 2→1 le compteur s'arrête à 01 dans son
// dernier intervalle, la règle le recharge et la boucle ne lit jamais 01. Chez Hatari
// l'impulsion dure exactement une période de prescaler et la règle ne joue qu'au dernier
// pas : elle imite le décompte qu'un vrai 68901 fait PENDANT une impulsion courte, que
// modélise `tickLatched` ci-dessous (docs/CASE_STUDIES.md, « Punish Your Machine »).
//
// tickLatched (arrêt par TxCR = 0) : [D] RTL MiSTery atarist/mfp_timer.v:119,145-177,202 @ a00deb5
// (tools/setup_silicon_refs.sh) — le prescaler bascule `timer_tick` au div-ième front de
// l'horloge des timers, et le décompte n'a lieu qu'au front SUIVANT (`timer_tick_r ^
// timer_tick`), en mode délai, ce que `delay_mode` (control[3] == 0) reste aussi à l'arrêt :
// un arrêt entre ces deux fronts n'empêche pas le décompte déjà engagé. Les dates des
// échéances d'un timer qui court ne changent pas (décompte au div+1-ième front dans les deux
// modèles). Ce n'est pas un bloc dérivé d'un schéma : grade D, mais le seul à dater ce
// front ; la fiche [B] ne le date pas. [C] Contrat : la boucle $4F50 de ST Connexion exige
// qu'une impulsion de 12 cycles CPU (3,68 horloges des timers, prescaler /4) décompte, au
// moins parfois ; c'est le cas quand le 4e front tombe dans l'impulsion (~68 % des phases).
// [F] Si le décompte engagé tombe à 01 : la fiche § 5.1.1 recharge depuis TxDR et produit
// la fin de comptage ; MiSTery (l. 122-124, « from Hatari ») ne recharge pas un timer arrêté
// à ce moment et laisse 00 (= 256). On suit la fiche ; tranché par : une mesure sur 68901.
void Mfp::storeStoppedCounter(int timer, int64_t when, bool tickLatched) {
    static constexpr int kTimerSrc[4] = {SRC_TIMERA, SRC_TIMERB, SRC_TIMERC, SRC_TIMERD};
    const int ctrl = delayCtrl(timerCtrl(timer));     // contrôle AVANT l'arrêt
    uint8_t reload;
    switch (timer) {
        case 0:  reload = timer_[0x1F]; break;
        case 1:  reload = tbReload_;    break;
        case 2:  reload = timer_[0x23]; break;
        default: reload = timer_[0x25]; break;
    }
    uint8_t count = reload;
    if (sched_ && ctrl >= 1 && ctrl <= 7) {
        // MÊME échéance sous-cyclique que readTimerData, et pour la MÊME raison (le
        // plafond entier du Scheduler surestime le reste de presque un cycle) : chez
        // Hatari les deux chemins passent par le SEUL MFP_ReadTimer_AB/CD, celui-ci
        // avec TimerIsStopping — il n'y a donc pas deux arrondis à faire diverger.
        const int64_t dueSub = timerDueSub_[timer];
        if (dueSub > 0 && sched_->rawCyclesUntil(timerSource(timer)) != INT64_MIN) {
            int64_t remSub = dueSub - when * 256;
            // Décompte engagé (cf. l'en-tête) : le front qui le déclenche précède d'une
            // horloge des timers celui où il a lieu, et l'échéance tombe sur ce dernier.
            if (tickLatched && remSub > 0) {
                const int64_t clockSub = (int64_t(256) * clkNum_) / clkDen_;
                remSub -= clockSub;
                if (remSub <= 0) {
                    // Le décompte engagé tombe à 01 : recharge (count = reload) et fin de
                    // comptage, choix [F] de l'en-tête.
                    NEOST_F("mfp.stop_latched_count_at_01");
                    // Datée du front où le décompte a lieu, l'échéance timerDueSub_, avec le
                    // même plafond que scheduleTimerAt et onTimerExpire : la même date que si le
                    // timer avait couru, et non celle de l'écriture qui l'arrête (≤ 3,3 cycles
                    // CPU plus tôt). Même modèle [D] MiSTery mfp_timer.v:145-177 @ a00deb5 ; raiseAt et updateIrq
                    // acceptent une date future (MFP_IRQ armé à irqTime_ + kIrqDelayToCpu).
                    raiseAt(kTimerSrc[timer], (dueSub + 255) >> 8);
                }
            }
            // Même compte que readTimerData (liveTimerCount). L'ancien plancher
            // `max(1, …)` ne faisait que masquer le $00 de l'arrondi par défaut ; le
            // compte exact est ≥ 1 dès que remSub > 0.
            if (remSub > 0) {
                const uint8_t start = timerCounterRef(timer);
                count = static_cast<uint8_t>(
                    liveTimerCount(remSub, kMfpDiv[ctrl], start ? start : 256) & 0xFF);
            }
        }
    }
    timerCounterRef(timer) = count;
}

// Compteur vivant d'un délai, `remSub` sous-cycles CPU (8 bits de fraction) avant
// l'échéance (> 0), prescaler `div`, période partie du compte `start` (1..256).
// [B] MC68901 janv. 1984 § 5.1.1 p. 5-1 : chaque impulsion de comptage (tous les `div`
//     cycles d'horloge des timers) décrémente ; à 01 la suivante RECHARGE. Le compteur vaut
//     donc k tant que le reste est dans ]div·(k−1), div·k] cycles MFP, et une donnée non
//     nulle ne se relit jamais $00 : count = ceil(reste / div), EXACT, sans tronquer d'abord
//     le reste en cycles MFP entiers. Tronquer (ce que faisait ce code, comme [D] Hatari
//     MFP_CYCLE_TO_REG mfp.c:393 @ f0736b24 sur un reste déjà entier) rend un cran trop bas
//     pendant la fraction de cycle MFP qui précède chaque décompte — et $00 juste avant
//     l'échéance. Grade inférieur, non suivi.
// Plafond `start` : après un départ frais, le prescaler n'attaque qu'au front d'horloge
//     suivant (scheduleTimerAt) ; pendant cette fraction de cycle MFP le reste dépasse
//     div·start, et le compteur vaut encore `start`, pas start+1.
int Mfp::liveTimerCount(int64_t remSub, int div, int start) const {
    if (remSub <= 0) return 0;
    const int64_t unit  = clkNum_ * 256 * div;      // un décompte, en sous-cycles CPU ×clkDen_
    const int64_t count = (remSub * clkDen_ + unit - 1) / unit;
    return static_cast<int>(std::min<int64_t>(count, start));
}

// [B] MC68901 § 5.1.1 p. 5-1, § 5.2.1 p. 5-5 ; écart sur la capture DS : cf. Mfp.hpp.
// Port de MFP_ReadTimer_AB/CD ([D] mfp.c:1552-1561 @ f0736b24) : en mode délai actif, le registre de
// données reflète le COMPTEUR qui décompte (data → 1 → recharge), pas la valeur
// de recharge figée. On le reconstruit depuis les cycles CPU restants avant
// l'IRQ programmée : count = ceil(cyclesMfpRestants / prescaler), avec la
// conversion CPU→MFP inverse de timerPeriodCycles (× 9600 / 31333 au quartz par défaut).
uint8_t Mfp::readTimerData(int timer) const {
    const int ctrl = delayCtrl(timerCtrl(timer));
    // Mode délai (ctrl 1-7) ET échéance armée → compteur vivant (MFP_CYCLE_TO_REG).
    if (sched_ && ctrl >= 1 && ctrl <= 7) {
        // ⚠ L'échéance de référence est la SOUS-CYCLIQUE (timerDueSub_, 8 bits de
        // fraction), PAS celle que voit le Scheduler — qui en est le PLAFOND entier
        // (`next = (nextSub + 255) >> 8`, cf. scheduleTimerAt) et surestime donc le
        // reste de presque un cycle CPU. Comme le compte est un ceil (MFP_CYCLE_TO_REG),
        // cette fraction perdue faisait lire UN CRAN DE TROP chaque fois que le reste
        // tombait pile sur un multiple du prescaler. Mesuré à l'oracle Hatari sur
        // l'étalon `mfp_poll` (2026-09-02) : 6 lignes sur 100, toutes NeoST = Hatari+1,
        // 80 px — closes par ce seul changement. Hatari ne peut pas avoir le défaut :
        // son `InterruptHandlers[].Cycles` EST la valeur fractionnaire (unités internes
        // CPU<<8, CYCINT_SHIFT), et `CycInt_FindCyclesRemaining` la soustrait telle
        // quelle de l'horloge live (cycInt.c) — c'est exactement ce qu'on fait ici.
        const int64_t dueSub = timerDueSub_[timer];
        if (dueSub > 0 && sched_->rawCyclesUntil(timerSource(timer)) != INT64_MIN) {
            int64_t remSub = dueSub - sched_->liveNow() * 256;
            // Échéance passée mais pas encore dispatchée (lecture sous-instruction
            // entre l'expiration et la fin du bloc CPU) : le matériel a DÉJÀ
            // rechargé ([B] MC68901 § 5.1.1 p. 5-1) → repli modulo la période de recharge. Hatari obtient le
            // même effet en avançant les timers (MFP_UpdateTimers) avant la lecture.
            // Sans ce repli, l'écrêtage à 0 rend la valeur de recharge ILLISIBLE
            // (Captain Blood compare TADR au compteur vivant et ne sort jamais).
            // Compte de départ de la période en cours : le compteur suivi (départ frais ou
            // dernière recharge) ; après repli, la recharge qui vient d'avoir lieu.
            int start;
            switch (timer) {
                case 0:  start = taCounter_; break;
                case 1:  start = tbCounter_; break;
                case 2:  start = tcCounter_; break;
                default: start = tdCounter_; break;
            }
            if (remSub <= 0) {
                const int64_t periodSub = timerPeriodSubCycles(timer, /*fromCounter=*/false);
                if (periodSub > 0) remSub = periodSub - ((-remSub) % periodSub);
                else               remSub = 0;
                switch (timer) {
                    case 0:  start = taReload_;    break;
                    case 1:  start = tbReload_;    break;
                    case 2:  start = timer_[0x23]; break;
                    default: start = timer_[0x25]; break;
                }
            }
            // Sous-cycles CPU → décomptes : inverse EXACTE de timerPeriodSubCycles, ceil
            // sans troncature intermédiaire en cycles MFP (cf. liveTimerCount, [B] § 5.1.1).
            const int count = liveTimerCount(remSub, kMfpDiv[ctrl], start ? start : 256);
            return static_cast<uint8_t>(count & 0xFF);             // 256 → 0
        }
    }
    // event-count (A/B, ctrl=8) → compteur suivi par hblank()/timerA_setLineInput() ;
    // timer à l'arrêt → compteur figé par storeStoppedCounter()/écriture TxDR.
    switch (timer) {
        case 0:  return taCounter_;
        case 1:  return tbCounter_;
        case 2:  return tcCounter_;
        default: return tdCounter_;
    }
}

// Rapport CPU/MFP et phase de la grille des fronts MFP (cf. Mfp.hpp). Le front k tombe
// au cycle CPU t_k = (k·num + φ)/den, avec num/den = cpuHz/2 457 600 réduit et
// φ = phase64·num/64 ∈ [0, num) : un décalage de phase64/64 de cycle MFP.
// [B] MC68901 janv. 1984 § 5.1.1 p. 5-1 et Fig. 7-3 p. 7-3 : l'horloge des timers est
//     un quartz externe de 2,4576 MHz, sans relation de phase avec l'horloge du CPU.
// [F] La phase à la mise sous tension n'a aucune source : elle n'est qu'une option tirée
//     par graine, pour explorer ce que le fer explore à chaque allumage.
void Mfp::setClock(int64_t cpuHz, int phase64) {
    if (cpuHz <= 0) cpuHz = neost::pacing::kCpuHzInt;
    phase64 = std::clamp(phase64, 0, kPhaseSteps - 1);
    int64_t a = cpuHz, b = 2457600;
    while (b) { const int64_t t = a % b; a = b; b = t; }       // pgcd
    clkCpuHz_   = cpuHz;
    clkNum_     = cpuHz / a;
    clkDen_     = 2457600 / a;
    clkPhase64_ = phase64;
    clkPhi_     = clkNum_ * phase64 / kPhaseSteps;
}

// Premier front ≥ anchor : k = ceil((anchor·den − φ)/num), puis ceil(t_k·256). Calcul par
// quotient et reste, sans former anchor·den ni k·num·256, qui déborderaient int64 passé
// ~1,15e12 fronts (≈ 130 h émulées). Avec φ = 0 et 31 333/9 600, c'est exactement le
// calcul d'avant l'option (mêmes entiers, mêmes arrondis).
int64_t Mfp::firstEdgeSubAtOrAfter(int64_t anchor) const {
    const int64_t num = clkNum_, den = clkDen_;
    const int64_t a = anchor / num, b = anchor % num;            // anchor = a·num + b
    const int64_t x = b * den - clkPhi_;                         // ∈ ]−num, num·den[
    const int64_t k = a * den + (x > 0 ? (x + num - 1) / num : 0);
    const int64_t q = k / den, r = k % den;                      // k = q·den + r
    return q * num * 256 + ((r * num + clkPhi_) * 256 + den - 1) / den;
}

void Mfp::scheduleTimer(int timer) {
    // Programmation FRAÎCHE (démarrage via TxCR) : ancrée sur l'horloge live, le
    // cycle absolu EXACT de l'écriture (et non le début du quantum) — un timer
    // programmé en plein bloc CPU démarre à l'instant réel, comme Hatari
    // (CycInt_AddRelativeInterrupt depuis l'horloge immédiate, [D] mfp.c:1413 @ f0736b24). La préemption du
    // Scheduler coupe alors le bloc pour servir l'IRQ à temps. La première
    // échéance part du COMPTEUR courant (continuation après un arrêt) ; les
    // suivantes (onTimerExpire) repartiront de la recharge.
    scheduleTimerAt(timer, sched_ ? sched_->liveNow() : 0, /*fromCounter=*/true);
}

void Mfp::scheduleTimerAt(int timer, int64_t anchor, bool fromCounter) {
    if (!sched_) return;
    // Timer B (timer==1) : seul le mode DÉLAI (TBCR 1-7) est daté ici ; en event-count
    // (TBCR=8) timerPeriodSubCycles renvoie 0 → on annule la source délai (le tic est
    // alors piloté par Machine via mfp.hblank()).
    const Scheduler::Source src = timerSource(timer);
    const int64_t periodSub = timerPeriodSubCycles(timer, fromCounter);
    if (periodSub <= 0 || (timerPulseMode(timer) && !pulseGateActive(timer))) {
        timerDueSub_[timer] = 0;
        sched_->cancel(src);
        return;
    }

    // Une programmation fraîche repart de l'horloge CPU entière de l'écriture.
    // Un rechargement repart de l'échéance FRACTIONNAIRE précédente et non de son
    // ceil entier exposé au Scheduler : c'est le reste accumulé de cycInt/Hatari.
    const bool reload = !fromCounter && timerDueSub_[timer] > 0;
    int64_t anchorSub = reload ? timerDueSub_[timer] : anchor * 256;
    // Départ frais : [B] MC68901 janv. 1984 § 5.1.1 p. 5-1 — le prescaler compte des cycles de
    // l'horloge des timers (XTAL, 2,4576 MHz), asynchrone du CPU. Le timer ne part donc qu'au
    // front suivant de cette horloge : le délai réel varie d'une fraction de cycle MFP selon
    // la phase de l'écriture. Lethal Xcess calibre sa bordure haute sur cette gigue ; [D] Hatari
    // mfp.c:1386-1392 @ f0736b24 l'imite par un aléa réservé à ce jeu (PC $14D72).
    // [F] Origine de la grille : par défaut front 0 au cycle CPU 0 ; la phase réelle à la
    // mise sous tension est inconnue (deux oscillateurs libres, celui du CPU et celui du MFP).
    // setClock la déplace en option, par pas de 1/64 de cycle MFP. Tranché par : rien
    // d'observable sans relevé des deux horloges.
    // TT : [B] schéma TT030/32 C301762-001 (7 mai 1990, SHA-256 e9c28f0e…), f. 6 : un seul
    //     quartz, Y600 2,4576 MHz, sur XTAL1/XTAL2 du MFP-TT ; le nœud XTAL1, tamponné par
    //     U606B (74HCT04), devient BCLK ; f. 3 : XTAL1 du MFP-ST = BCLK (XTAL2 libre). Les deux
    //     MFP du TT ont donc la même base de temps et la même phase : Machine::setClocks leur
    //     donne la même grille (même rapport, même phase64).
    if (!reload) anchorSub = firstEdgeSubAtOrAfter(anchor);
    int64_t nextSub = anchorSub + periodSub;
    const int64_t nowSub = sched_->liveNow() * 256;
    if (nextSub <= nowSub) {
        // Retard ≥ une période entière (cas rare : on a sauté des échéances) : on
        // réaligne sur la grille d'origine sans tirer une rafale d'IRQ en retard —
        // équivalent du modulo sur PendingCyclesOver d'Hatari (≤ une période).
        const int64_t skipped = (nowSub - nextSub) / periodSub + 1;
        nextSub += skipped * periodSub;
    }
    timerDueSub_[timer] = nextSub;
    // CycInt_Process déclenche quand deadline_sub <= clock_cpu<<8 : le premier
    // cycle CPU qui atteint l'échéance est donc son plafond, pas sa troncature.
    const int64_t next = (nextSub + 255) >> 8;
    sched_->schedule(src, next);
}

void Mfp::onTimerExpire(int timer) {
    static constexpr int kSrc[4] = {SRC_TIMERA, SRC_TIMERB, SRC_TIMERC, SRC_TIMERD};
    // Garde « timer arrêté » (Hatari MFP_InterruptHandler_TimerA [D] mfp.c:1741 @ f0736b24 :
    // « if ( ( pMFP->TACR & 0xf ) != 0 ) » avant MFP_InputOnChannel, puis
    // MFP_StartTimer_* avec ctrl=0 → TimerClockCycles=0 → pas de replanification).
    if ((timerCtrl(timer) & 0x0F) == 0) return;
    // L'IRQ est ANTIDATÉE de l'échéance réelle du timer (et non de l'horloge live,
    // en retard de la latence de dispatch) — port d'Interrupt_Delayed_Cycles
    // ([D] mfp.c:1741 @ f0736b24+) : le délai de visibilité de 4 cycles court depuis l'expiration
    // matérielle du timer, pas depuis le moment où l'émulateur a servi l'événement.
    const int64_t due = sched_ ? sched_->firingDue() : -1;
    const int64_t when = due >= 0 ? due : (sched_ ? sched_->liveNow() : 0);
    raiseAt(kSrc[timer], when);               // lève l'IRQ (si le canal est activé)
    // [B] MC68901 § 5.1.1 p. 5-1 : à l'expiration, le compteur RECHARGE depuis le data reg (data → 1 → reload).
    switch (timer) {
        case 0:  taCounter_ = taReload_;    break;
        case 1:  tbCounter_ = tbReload_;    break;
        case 2:  tcCounter_ = timer_[0x23]; break;
        default: tdCounter_ = timer_[0x25]; break;
    }
    // Relance la période ANCRÉE sur l'échéance qui vient d'expirer (port
    // PendingCyclesOver) : le prochain tic tombe à échéance+période, gommant la
    // latence d'IRQ. Repli sur l'horloge live si l'échéance n'est pas disponible.
    scheduleTimerAt(timer, when, /*fromCounter=*/false);
}

void Mfp::hblank() {
    const int64_t due = sched_ ? sched_->firingDue() : -1;
    hblankAt(due >= 0 ? due : (sched_ ? sched_->liveNow() : 0));
}

void Mfp::hblankAt(int64_t when) {
    // [B] MC68901 § 5.1.3 p. 5-3, § 5.1.1 p. 5-2 ; [D] mfp.c:1297-1322 @ f0736b24.
    // [B] MC68901 § 5.1.3 p. 5-4 : changer le bit d'AER en event-count compte une impulsion
    // quand DE vaut déjà le nouveau bit — Machine::retargetTimerB (Timer A : Mfp::write8 $03).
    // En mode event-count (TBCR bits 0-3 == 0x08), Timer B décompte d'une unité
    // par ligne ; à 0 il recharge et lève l'IRQ Timer B (canal 8) si armée.
    // Pas de garde sur compteur==0 : comme pour le Timer A, data reg 0 vaut 256
    // — le décrément 0→255 est le wrap voulu (MFP_TimerB_EventCount, mfp.c).
    if ((tbcr_ & 0x0F) != 0x08) return;
    if (--tbCounter_ == 0) {
        tbCounter_ = tbReload_;
        // [D] mfp.c:1310 @ f0736b24.
        // Anti-datation du tic (bit0 NEOST_MFP_EXACT, ≙ MFP_TimerB_EventCount qui
        // passe Delayed_Cycles=PendingCycles) : l'IRQ est datée à l'échéance
        // TIMER_B servie (firingDue), pas à la frontière de bloc — le délai de
        // 4 cyc vers le CPU court depuis l'événement DE réel, comme les timers
        // délai (cf. onTimerExpire).
        if (g_mfpExact & 1) raiseAt(SRC_TIMERB, when);
        else                raise(SRC_TIMERB);
    }
}

void Mfp::timerA_setLineInput(bool bit) {
    // [B] MC68901 § 5.1.3 p. 5-4 : front selon AER GPIP4.
    // [D] Port de MFP_TimerA_Set_Line_Input, mfp.c:1228-1262 @ f0736b24. [B] TAI et AER par défaut : Addendum STE p. 24.
    // La ligne TAI (XSINT du son DMA sur STE) est
    // associée à l'AER GPIP4. On ne compte que sur le FRONT actif : transition vers le
    // niveau égal au bit4 de l'AER (par défaut AER bit4=0, partagé avec l'ACIA active
    // bas → on compte les passages à 0 = fins de trame son DMA).
    if (tai_ == bit) return;                       // pas de transition
    const uint8_t viewBefore = gpipIrqView(gpipInput());
    tai_ = bit;
    if (timerPulseMode(0)) {
        const int64_t when = sched_ ? sched_->liveNow() : 0;
        updatePulseGate(0, when);
        gpipEdges(viewBefore, gpipIrqView(gpipInput()), aer, aer, when);
        return;
    }
    if ((timer_[0x19] & 0x0F) != 0x08) return;     // pas en event-count → rien
    // [B] MC68901 § 5.1.3, p. 5-4 : le front actif produit aussi l'IRQ du canal I4.
    gpipEdges(viewBefore, gpipIrqView(gpipInput()), aer, aer, sched_ ? sched_->liveNow() : 0);
    if (bit != ((aer >> 4) & 1)) return;           // front non sélectionné par l'AER GPIP4
    countTimerAEvent();
}

// [B] MC68901 § 5.1.3 p. 5-3 ; [D] mfp.c:1244-1261 @ f0736b24.
// À 1, le compteur expire : recharge depuis TADR puis IRQ. Sinon décrément ; comme
// taCounter_ est un uint8_t, 0 décrémente vers 255 → data reg 0 vaut bien 256.
void Mfp::countTimerAEvent() {
    if (taCounter_ == 1) {
        taCounter_ = taReload_;
        raise(SRC_TIMERA);
    } else {
        taCounter_ = uint8_t(taCounter_ - 1);
    }
}

// [B] MC68901 § 4.2.2 p. 4-1 et sa note p. 4-2. [B] XOR : Addendum STE p. 25-26 ; schémas STE et Mega STE.
// Ligne XSINT du son DMA STE → GPIP7. La valeur du pin GPIP7 est (moniteur XOR XSINT)
// ; on applique la règle de front d'Hatari ([D] MFP_GPIP_Update_Interrupt, mfp.c:1142-1170 @ f0736b24) : un canal GPIP
// se lève sur une transition de la ligne quand sa nouvelle valeur égale le bit AER
// correspondant (AER=0 → front 1→0 ; AER=1 → front 0→1). raise() ne posera l'IPR que
// si le canal 15 est activé (IERA bit7). Sur une machine sans son DMA, hasDmaSound_ est
// faux et ce setter n'est jamais appelé avec une ligne active.
void Mfp::setXsintLine(bool a) {
    // Recomposer la pin entière avant de détecter le front, comme
    // MFP_GPIP_Set_Line_Input (Hatari [D] mfp.c:1180-1219 @ f0736b24). Le bouton Multiface
    // peut maintenir GPIP7 bas malgré une transition du XOR moniteur/XSINT.
    gpipSetLine(xsint_, a);
}

// Octet des 8 lignes d'ENTRÉE du GPIP (actives BAS), tel que le voit le détecteur de
// front. Identique au calcul de read8($FFFA01) avant application du DDR.
bool Mfp::mfpSelfTest() {
    int pass = 0, fail = 0;
    auto chk = [&](const char* n, long got, long want) {
        if (got == want) { ++pass; }
        else { ++fail; neost::log::err("  FAIL %-30s got=%ld want=%ld\n", n, got, want); }
    };

    // --- (a) Bits d'ENTRÉE GPIP forcés à la lecture (ddr=0 → read8 $01 = gpipInput) --
    hasDmaSound_ = false;                 // isole bit7 = colorMonitor_ (pas de XOR XSINT)
    ddr = 0;                              // toutes les lignes en ENTRÉE
    fdcLine_ = aciaLineKbd_ = aciaLineMidi_ = false;
    riLine_ = false;             // RI : repos DÉSASSERTÉ (MC1489 entrée ouverte)
    gpuLine_ = busyLine_ = false;        // désassertées
    hasBlitter_ = true;                  // bit3 piloté par le blitter (cf. (a') sans blitter)
    ctsLine_ = dcdLine_  = true;         // CTS/DCD actives au repos (cf. Mfp.hpp)
    colorMonitor_ = true;
    chk("bit7 couleur (gpipInput)", (gpipInput() & 0x80) ? 1 : 0, 1);
    chk("bit7 couleur (read8 $01)", (read8(0x01) & 0x80) ? 1 : 0, 1);
    colorMonitor_ = false;
    chk("bit7 mono", (gpipInput() & 0x80) ? 1 : 0, 0);
    colorMonitor_ = true;
    fdcLine_ = true;  chk("bit5 FDC asserté→0", (gpipInput() & 0x20) ? 1 : 0, 0);
    fdcLine_ = false; chk("bit5 FDC repos→1",   (gpipInput() & 0x20) ? 1 : 0, 1);
    aciaLineKbd_ = true;  chk("bit4 ACIA kbd→0", (gpipInput() & 0x10) ? 1 : 0, 0);
    aciaLineKbd_ = false; aciaLineMidi_ = true;
    chk("bit4 ACIA midi→0 (wire-OR)", (gpipInput() & 0x10) ? 1 : 0, 0);
    aciaLineMidi_ = false; chk("bit4 ACIA repos→1", (gpipInput() & 0x10) ? 1 : 0, 1);
    // Bits 6 (RI) et 3 (blitter) : SUIVENT leur ligne —
    // figés à 0 ils courts-circuiteraient le détecteur de front (bug 2026-08-13 :
    // IRQ fin de blit et RI mortes, gpipInput invariant sous ces lignes).
    gpuLine_ = true;  chk("bit3 blit en cours→1", (gpipInput() & 0x08) ? 1 : 0, 1);
    gpuLine_ = false; chk("bit3 repos→0",         (gpipInput() & 0x08) ? 1 : 0, 0);
    riLine_ = true;   chk("bit6 RI assertée→0",    (gpipInput() & 0x40) ? 1 : 0, 0);
    riLine_ = false;  chk("bit6 RI désassertée→1", (gpipInput() & 0x40) ? 1 : 0, 1);
    // (a') ST SANS blitter : GPIP3 tirée haut par R4, insensible à gpuLine_.
    hasBlitter_ = false;
    chk("bit3 sans blitter : pull-up→1", (gpipInput() & 0x08) ? 1 : 0, 1);
    hasBlitter_ = true;
    // Front de FIN DE BLIT (canal 3 = GPIP3, IERB bit3, AER=0 → front 1→0) : le
    // chemin complet setBlitterLine(start)→(done) doit lever IPRB bit3.
    ierb = 0xFF; aer = 0x00; iprb = 0; gpuLine_ = false;
    setBlitterLine(false);                // démarrage : ligne haute (blit en cours)
    chk("blit start : pas d'IRQ", (iprb & 0x08) ? 1 : 0, 0);
    setBlitterLine(true);                 // fin : front 1→0 → canal 3
    chk("blit done : IPRB bit3", (iprb & 0x08) ? 1 : 0, 1);
    iprb = 0;
    // Une ligne en SORTIE (ddr=1) renvoie le latch gpip, PAS l'entrée calculée.
    ddr = 0x20; gpip = 0x20; fdcLine_ = true;   // fdc asserté, mais bit5 en sortie=1
    chk("bit5 en sortie = latch", (read8(0x01) & 0x20) ? 1 : 0, 1);
    ddr = 0; fdcLine_ = false;

    // --- (b) Détection de FRONT GPIP (canal 7 = FDC, bit5 ; IERB l'active) -----------
    ierb = 0xFF;
    aer = 0x00;                           // AER bit5=0 → front ACTIF = 1→0
    iprb = 0; fdcLine_ = false;
    gpipSetLine(fdcLine_, true);          // 1→0 : actif → lève IPRB bit7
    chk("AER0 front 1→0 actif", (iprb & 0x80) ? 1 : 0, 1);
    iprb = 0; gpipSetLine(fdcLine_, false); // 0→1 : inactif
    chk("AER0 front 0→1 inactif", (iprb & 0x80) ? 1 : 0, 0);
    aer = 0x20;                           // AER bit5=1 → front ACTIF = 0→1
    iprb = 0; fdcLine_ = false;
    gpipSetLine(fdcLine_, true);          // 1→0 : inactif
    chk("AER1 front 1→0 inactif", (iprb & 0x80) ? 1 : 0, 0);
    iprb = 0; gpipSetLine(fdcLine_, false); // 0→1 : actif
    chk("AER1 front 0→1 actif", (iprb & 0x80) ? 1 : 0, 1);
    // Ligne en SORTIE (ddr bit5=1) : aucun front ne lève le canal.
    ddr = 0x20; aer = 0x00; iprb = 0; fdcLine_ = false;
    gpipSetLine(fdcLine_, true);
    chk("ligne en sortie : pas de front", (iprb & 0x80) ? 1 : 0, 0);
    ddr = 0;

    // --- (c) Timer B event-count : fin/début de ligne selon AER bit3 ----------------
    aer = 0x00; chk("TimerB fin de ligne (AER3=0)",   timerBStartOfLine() ? 1 : 0, 0);
    aer = 0x08; chk("TimerB début de ligne (AER3=1)", timerBStartOfLine() ? 1 : 0, 1);

    // --- (d) Conversion MFP→CPU fractionnaire : aucune dérive à chaque recharge ----
    // Timer C TCDR=192, prescaler /64 = 12288 cycles MFP = 40106,23828125 cycles
    // CPU. Avec l'ancien arrondi indépendant, 25 périodes finissaient à 1002650 ;
    // la grille Hatari ×256 finit à ceil(25*10267197/256) = 1002656.
    Scheduler timerSched;
    Mfp timerProbe;
    timerProbe.setScheduler(&timerSched);
    timerProbe.timer_[0x1D] = 0x50;       // Timer C /64
    timerProbe.timer_[0x23] = 192;
    timerProbe.tcCounter_ = 192;
    timerProbe.scheduleTimerAt(2, 0, /*fromCounter=*/true);
    chk("TimerC 1re échéance ceil", timerSched.rawCyclesUntil(Scheduler::TIMER_C), 40107);
    chk("TimerC période sub-cycle", timerProbe.timerDueSub_[2], 10267197);
    for (int i = 1; i < 25; ++i)
        timerProbe.scheduleTimerAt(2, 0, /*fromCounter=*/false);
    chk("TimerC reste accumulé x25", timerSched.rawCyclesUntil(Scheduler::TIMER_C), 1002656);

    // Les trois autres timers, chacun sur un prescaler distinct, et la donnée 0 qui
    // vaut 256. Attendus calculés hors du code : floor(p×d×256×31333/9600), puis
    // plafond à l'échéance (CycInt d'Hatari).
    struct DelayCase { const char* name; int timer; int ctrl; int data; int64_t sub, first, x25; };
    static constexpr DelayCase kDelay[] = {
        {"TimerA /4 d192",   0, 1, 192,  641699,  2507,  62666},
        {"TimerB /16 d83",   1, 3,  83, 1109605,  4335, 108360},
        {"TimerD /200 d17",  3, 7,  17, 2840858, 11098, 277428},
        {"TimerA /4 d0=256", 0, 1,   0,  855599,  3343,  83555},
    };
    for (const DelayCase& c : kDelay) {
        Scheduler s;
        Mfp m;
        m.setScheduler(&s);
        const uint8_t d = uint8_t(c.data);
        switch (c.timer) {
            case 0:  m.timer_[0x19] = uint8_t(c.ctrl); m.timer_[0x1F] = d; m.taCounter_ = d; break;
            case 1:  m.tbcr_ = uint8_t(c.ctrl); m.tbReload_ = d; m.tbCounter_ = d; break;
            default: m.timer_[0x1D] = uint8_t(c.ctrl); m.timer_[0x25] = d; m.tdCounter_ = d; break;
        }
        const Scheduler::Source src = kTimerSrc[c.timer];
        m.scheduleTimerAt(c.timer, 0, /*fromCounter=*/true);
        const std::string n = c.name;
        chk((n + " 1re échéance").c_str(), s.rawCyclesUntil(src), c.first);
        chk((n + " période sub-cycle").c_str(), m.timerDueSub_[c.timer], c.sub);
        for (int i = 1; i < 25; ++i) m.scheduleTimerAt(c.timer, 0, /*fromCounter=*/false);
        chk((n + " reste accumulé x25").c_str(), s.rawCyclesUntil(src), c.x25);
    }

    // --- (d bis) Horloge choisie : quartz CPU et phase de la grille MFP ---------------
    // Défaut explicite = grille d'avant l'option : setClock(8 021 248, 0) rend 31 333/9 600.
    // Attendus calculés hors du code (Python, fractions exactes).
    {
        Mfp m;
        m.setClock(8021248, 0);
        chk("horloge défaut num", long(m.clockNum()), 31333);
        chk("horloge défaut den", long(m.clockDen()), 9600);
        // Grille historique : premier front ≥ 1000 = ceil(1000·9600/31333) = 307 →
        // ceil(307·31333·256/9600) = 256513.
        chk("front ≥1000 phase 0", long(m.firstEdgeSubAtOrAfter(1000)), 256513);
        chk("front ≥0 phase 0", long(m.firstEdgeSubAtOrAfter(0)), 0);
        // Phase 32/64 : φ = 31333·32/64 = 15666 ; front 0 à 15666/9600 cycle CPU.
        m.setClock(8021248, 32);
        chk("front ≥0 phase 32", long(m.firstEdgeSubAtOrAfter(0)), 418);       // ceil(15666·256/9600)
        // ≥1000 : k = ceil((9 600 000 − 15666)/31333) = 306 → ceil((306·31333+15666)·256/9600).
        chk("front ≥1000 phase 32", long(m.firstEdgeSubAtOrAfter(1000)), 256096);
        // Monotonie et pas : deux fronts consécutifs sont à 31333·256/9600 ≈ 835,5 sous-cycles.
        const int64_t e0 = m.firstEdgeSubAtOrAfter(5000);
        const int64_t e1 = m.firstEdgeSubAtOrAfter((e0 >> 8) + 1);
        chk("pas de la grille phase 32", long((e1 - e0 >= 835 && e1 - e0 <= 836) ? 1 : 0), 1);
        chk("front ≥ ancre phase 32", long(e0 >= 5000 * 256 ? 1 : 0), 1);
        // Quartz 32,215905 MHz : 8 053 976 / 2 457 600 = 1 006 747 / 307 200.
        m.setClock(8053976, 0);
        chk("quartz 32216 num", long(m.clockNum()), 1006747);
        chk("quartz 32216 den", long(m.clockDen()), 307200);
        // Quartz 32,0424 MHz : 8 010 600 / 2 457 600 = 13 351 / 4 096.
        m.setClock(8010600, 0);
        chk("quartz 32042 num", long(m.clockNum()), 13351);
        chk("quartz 32042 den", long(m.clockDen()), 4096);
        // Timer C 200 Hz (12 288 cycles MFP) à 8 010 600 Hz : 12288·256·13351/4096 = 10253568
        // sous-cycles, soit 40 053 cycles pile.
        Scheduler s;
        m.setScheduler(&s);
        m.timer_[0x1D] = 0x50; m.timer_[0x23] = 192; m.tcCounter_ = 192;
        m.scheduleTimerAt(2, 0, /*fromCounter=*/true);
        chk("TimerC période quartz 32042", long(m.timerDueSub_[2]), 10253568);
    }

    // --- (e) reset() RELÂCHE toutes les lignes d'ENTRÉE ------------------------------
    // Ce sont des entrées, jamais recalculées à la lecture : celle qu'un reset oublie
    // reste coincée POUR TOUJOURS. RI l'était (bouclage DTR→RI, et bouton Ultimate
    // Ripper dont le relâchement à la VBL ne vient jamais — Machine::reset remet
    // PortDevices::pressed_ à faux avant). En DERNIER : reset() touche tout l'état.
    {
        Mfp probe;
        probe.ddr = 0; probe.hasDmaSound_ = false; probe.colorMonitor_ = true;
        probe.riLine_ = true; probe.busyLine_ = true; probe.monButton_ = true;  // RI hors repos (assertée)
        probe.hasBlitter_ = true;
        probe.ctsLine_ = probe.dcdLine_ = false;   // désassertées (repos = ACTIVES)
        probe.reset();
        chk("reset : RI (bit6) au repos",   (probe.gpipInput() & 0x40) ? 1 : 0, 1);
        chk("reset : BUSY (bit0) relâchée", (probe.gpipInput() & 0x01) ? 1 : 0, 1);
        chk("reset : CTS (bit2) au repos",  (probe.gpipInput() & 0x04) ? 1 : 0, 0);
        chk("reset : DCD (bit1) au repos",  (probe.gpipInput() & 0x02) ? 1 : 0, 0);
        chk("reset : bouton Multiface (bit7) relâché", (probe.gpipInput() & 0x80) ? 1 : 0, 1);
        chk("reset : GPIP pristine (blitter)", probe.gpipInput(), 0xF1);
        probe.hasBlitter_ = false;
        chk("reset : GPIP pristine (ST nu)", probe.gpipInput(), 0xF9);
    }

    // --- (f) ÉLECTION DE L'EXCEPTION : priorité fixe, front daté de la plus ancienne ---
    // [B] MC68901 janv. 1984 § 3.1 et § 3.1.1 p. 3-1 : seule la priorité fixe choisit le
    // canal. Jusqu'au 2026-11-10, NeoST suivait [D] Hatari mfp.c:998 @ f0736b24 (la plus
    // ANCIENNE d'une instruction l'emportait), règle posée pour les Fuzion CD Menus 77, 78,
    // 84 ; ces disques tournent sous la fiche (docs/CASE_STUDIES.md § Fuzion). La ligne IRQ
    // reste datée de la plus ancienne requête éligible : c'est elle qui l'a fait monter.
    // Les cas exigent l'élection groupée (flushIrqUpdate) : deux entrées, une seule élection.
    {
        struct Result { int src; int64_t time; };
        auto elect = [&](int firstSrc, int64_t firstT, int secondSrc, int64_t secondT) {
            Scheduler s;
            Mfp p;
            p.setScheduler(&s);
            p.iera = p.ierb = 0xFF;      // tous les canaux activés…
            p.imra = p.imrb = 0xFF;      // …et non masqués
            p.raiseAt(firstSrc, firstT);
            p.raiseAt(secondSrc, secondT);   // AUCUNE élection entre les deux
            p.flushIrqUpdate();
            return Result{p.currentInt_, p.irqTime_};
        };
        // Timer D (source 4, priorité BASSE) arrive AVANT Timer A (13, HAUTE) : A est servi,
        // mais la ligne IRQ est montée à l'arrivée de D.
        const Result da = elect(SRC_TIMERD, 100, SRC_TIMERA, 140);
        chk("élection : la plus PRIORITAIRE gagne (A malgré D plus ancien)", da.src, SRC_TIMERA);
        chk("élection : front IRQ daté de la plus ancienne (D)", da.time, 100);
        // L'ordre des raise ne change rien.
        const Result ad = elect(SRC_TIMERA, 140, SRC_TIMERD, 100);
        chk("élection : ordre des entrées indifférent", ad.src, SRC_TIMERA);
        chk("élection : ordre indifférent, front à 100", ad.time, 100);
        chk("élection : à date égale, la plus PRIORITAIRE",
            elect(SRC_TIMERD, 100, SRC_TIMERA, 100).src, SRC_TIMERA);
        chk("élection : plus ancienne ET prioritaire",
            elect(SRC_TIMERA, 100, SRC_TIMERD, 140).src, SRC_TIMERA);
    }

    neost::log::err("[mfp-selftest] %d OK, %d FAIL\n", pass, fail);
    return fail == 0;
}

bool Mfp::setTtGpipLine(unsigned bit, bool high) {
    if (!secondTtMfp_ || bit >= 8) return false;
    const uint8_t mask = uint8_t(1u << bit);
    const uint8_t before = ttGpipInput_;
    ttGpipInput_ = uint8_t((before & ~mask) | (high ? mask : 0));
    if (before == ttGpipInput_) return false;
    gpipUpdateInterrupt(before, ttGpipInput_, aer, aer);
    return true;
}

uint8_t Mfp::gpipInput() const {
    if (secondTtMfp_) return ttGpipInput_;
    // Repos des lignes, d'après le MATÉRIEL (et non plus d'après Hatari) :
    //
    //  · bit6 = RS-232 RI. [B] Schémas 520ST, 1040ST, Mega ST, STE (U207) :
    //    CTS, DCD et RI entrent au MFP via des récepteurs 1489. Le MC1489 INVERSE et,
    //    entrée ouverte, sort HAUT ([B] fiche TI, non rouverte en A43 :
    //    SLLS095, VOH « Input open » ≥ 2,6 V) ; un RI désasserté (−12 V, marque) sort
    //    haut aussi. Sans câble, ou avec tout câble dont RI ne sonne pas : bit6 = 1.
    //    Concordants : [D] MAME rs232.cpp:89, 99 et atarist.cpp:1383 @ ce391499d37d (rs232_port_device : RI = 1
    //    sans appareil, relié à i6 sans inversion) et [A] une lecture de tiers sur STFM réel, non rouverte en A43 (exxos, exxosforum t=3992
    //    p.49, 2022 : $FFFA01 = 233 = $E9, bits 6 et 3 à 1). Hatari rend 0 par pur
    //    artefact : MFP_Reset pose GPIP = 0 ([D] mfp.c:523 @ f0736b24) et rien ne pilote jamais le
    //    bit 6. RI reste ACTIVE BASSE (assertion → 0, front descendant sous AER=0) :
    //    la cartouche Field Service teste « S9 RI-DTR » comme « SA DCD-DTR ».
    //  · bit3 = GPU_DONE. SANS blitter : [B] seule la résistance de rappel tire la
    //    ligne (R4, 4,7 k, schéma 520ST) → 1, conforme à la lecture $E9 ci-dessus. AVEC blitter :
    //    [B] l'INT recopie BUSY (BLiTTER Manual § 4.6, cf. setBlitterLine) → 0 au
    //    repos, 1 pendant le blit. ⚠ [A] tiers : l'inverse sur un STE ou Mega STE à
    //    blitter intégré (NEOST_C302183=1, cf. setBlitterLine).
    //
    // Conséquence (moniteur couleur, CTS/DCD au repos actif à la Hatari) : $FFFA01
    // au repos vaut $F9 sur ST et $F1 sur Mega ST/STE/Mega STE, contre $B1 chez
    // Hatari — un diff de trace sur ce registre est ATTENDU, pas une régression.
    // L'inventaire de CLOSURE stocke cet octet (docs/CLOSURE_CHANTIER.md) mais la
    // convergence vers $B1 n'avait PAS corrigé sa mort : ce n'en était pas la cause.
    // ⚠ Les bits 6 et 3 SUIVENT leur ligne (riLine_/gpuLine_) : les figer court-
    // circuiterait le détecteur de front de gpipSetLine (IRQ fin de blit, canal 3, et
    // IRQ RI du bouclage, canal 14, mortes — bug du 2026-08-13).
    // TT (MFP-ST, sans blitter) : [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 »,
    //     7 mai 1990), SHA-256 e9c28f0e…, f. 3 : IO3 (br. 28) = net CLKDIR « (7) », rappel R310
    //     10 k au +5 V ; f. 7 : CLKDIR sort du PAL16L8 U702 de l'interface VME, qui reçoit aussi
    //     SYNCLKI (horloge synchrone externe des ports série, f. 9) et rend LCLK (TRxCA du SCC).
    //     [C] TOS 3.06 UK $E024D6 : DDR et AER du MFP-ST à 0 puis AER bit 2 seul ; IO3 reste
    //     une entrée sur front descendant, interruption coupée à l'initialisation.
    // [F] Bit 3 lu à 1 sur TT, comme si le PAL laissait CLKDIR haute : ses équations manquent.
    //     Tranché par : GPIP lu sur un vrai TT, avec et sans horloge sur SYNCLKI.
    uint8_t v = 0xFF;
    if (hasBlitter_ && gpuLine_ == invertedGpuPin_) v &= ~0x08;
    bool bit7 = colorMonitor_;                   // moniteur : couleur=1, mono=0
    if (hasDmaSound_) bit7 ^= xsint_;            // STE/Mega STE : XOR ligne XSINT son DMA
    if (!bit7)          v &= ~0x80;              // bit7 = moniteur^XSINT
    if (monButton_)     v &= ~0x80;              // bouton freeze Multiface (PortDevices)
    if (riLine_)        v &= uint8_t(~0x40);     // bit6 = RS232 RI assertée → 0
    if (fdcLine_)       v &= ~0x20;              // bit5 = FDC
    if (aciaLineKbd_ || aciaLineMidi_) v &= ~0x10;  // bit4 = ACIA clavier OU MIDI (wire-OR)
    if (ctsLine_)       v &= ~0x04;              // bit2 = RS232 CTS
    if (dcdLine_)       v &= ~0x02;              // bit1 = RS232 DCD
    if (busyLine_)      v &= ~0x01;              // bit0 = Centronics BUSY
    if (falcon_) {
        // Falcon030 (cf. Mfp.hpp, setFalconWiring) : I3 = DSPINT du port DSP (J9 br. 22,
        // rappel R148 ; rien de branché → 1), ni blitter ni HREQ ; I7 = SNDINT au lieu
        // du moniteur ; I5 = FDC, IDE ou SCSI.
        v |= 0x88;
        // I1 et I2 ne sont pas les DCD et CTS d'un port RS-232 : celui du Falcon est sur le
        // SCC. [B] SG C303062-001 § 2.3.3.2 : GPIP1 « Printer Acknowledge », GPIP2 « MIDI ».
        // [B] Schéma rév. A feuille 2 (lu sur image) : IO1 du MFP U31 → PRTACK, broche 10 du
        // port parallèle (ACK). [F] L'ACK de l'imprimante n'est pas modélisé : niveau de
        // repos haut, sans imprimante ; tranché par une lecture de GPIP avec une imprimante.
        // [B] Même feuille, relue à 400 dpi (2026-12-04) : IO2 (broche 27) remonte au-dessus
        // du MFP, longe la gauche de la feuille et rejoint la sortie IRQ (broche 7) du 6850
        // U24, celui du MIDI (opto-coupleur et prises MIDI), tirée au +5 V par R147
        // (4,7 kΩ) ; ce même IRQ entre aussi, avec celui du 6850 du clavier (U52), dans la
        // porte U28 vers IO4. GPIP2 suit donc l'IRQ de l'ACIA MIDI seule, active basse.
        v |= 0x06;
        if (aciaLineMidi_) v &= uint8_t(~0x04);
        if (sndintLow_ || monButton_) v &= uint8_t(~0x80);
        if (ideLine_ || scsiLine_) v &= uint8_t(~0x20);
    }
    return v;
}

// [B] MC68901 § 2.1.5 p. 2-3, § 4.2.2 p. 4-1. [D] Sens du front : mfp.c:1142-1170 @ f0736b24.
// Port de MFP_GPIP_Update_Interrupt : sur un changement de GPIP/AER/DDR, on lève les
// canaux GPIP dont le FRONT actif vient de se produire. État = GPIP ^ AER ; pour une
// ligne en ENTRÉE (DDR=0) dont l'état bascule, le front est actif quand AER == niveau
// GPIP (AER=0 → front 1→0, AER=1 → front 0→1). raise() ne pose l'IPR que si le canal
// est activé (IER), comme MFP_InputOnChannel.
void Mfp::gpipUpdateInterrupt(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew) {
    gpipUpdateInterruptAt(gpipOld, gpipNew, aerOld, aerNew, sched_ ? sched_->liveNow() : 0);
}

void Mfp::gpipUpdateInterruptAt(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew, int64_t when) {
    gpipEdges(gpipIrqView(gpipOld), gpipIrqView(gpipNew), aerOld, aerNew, when);
}

void Mfp::gpipEdges(uint8_t gpipOld, uint8_t gpipNew, uint8_t aerOld, uint8_t aerNew, int64_t when) {
    static constexpr int kChan[8] = {0, 1, 2, 3, 6, 7, 14, 15};   // bit GPIP → canal MFP
    // [B] MC68901 § 2.1.6.2 p. 2-4 : TAI et TBI sont des broches distinctes : le DDR de I4/I3 ne les concerne pas.
    const uint8_t inputs = uint8_t(~ddr | (timerCtrl(0) >= 8 ? 0x10 : 0) | (timerCtrl(1) >= 8 ? 0x08 : 0));
    const uint8_t stateOld = gpipOld ^ aerOld;
    const uint8_t stateNew = gpipNew ^ aerNew;
    for (int bit = 0; bit < 8; ++bit) {
        const uint8_t m = uint8_t(1u << bit);
        if ((inputs & m) != 0                       // ligne configurée en ENTRÉE
         && (stateOld & m) != (stateNew & m)        // l'état (GPIP^AER) a basculé
         && (gpipNew & m) == (aerNew & m))          // front ACTIF (AER == niveau GPIP)
            raiseAt(kChan[bit], when);
    }
}

// [B] MC68901 § 3.3.1 p. 3-3, § 3.3.2 p. 3-5, § 3.3.3 p. 3-5 pour le bit pendant ; la date vient de [D] Hatari mfp.c:1088-1131 @ f0736b24.
// Port de MFP_InputOnChannel ([D] mfp.c:1088-1131 @ f0736b24) : une requête sur un canal ACTIVÉ
// (IER=1) pose le bit pendant et DATE son arrivée (pendingTime_) ; sur un canal
// désactivé elle l'EFFACE. pendingTimeMin_ (plus ancienne requête non masquée de la
// fenêtre) reste tenu et sérialisé, mais ne départage plus l'élection depuis le
// 2026-11-10. `when` peut être ANTÉRIEUR à l'horloge (timer servi en retard).
void Mfp::raise(int source) {
    raiseAt(source, sched_ ? sched_->liveNow() : 0);
}

// Observations du canal Timer A du MFP pour le banc son DMA.
static bool traceDmaTimerA() {
    static const bool enabled = neost::env::get("NEOST_DMASND_EVENTS") != nullptr;
    return enabled;
}

void Mfp::raiseAt(int source, int64_t when) {
    const uint8_t bit = uint8_t(1u << (source & 7));
    uint8_t& ier = source >= 8 ? iera : ierb;
    uint8_t& ipr = source >= 8 ? ipra : iprb;
    const uint8_t imr = source >= 8 ? imra : imrb;
    if (ier & bit) {
        if (source == SRC_TIMERA && traceDmaTimerA())
            neost::log::err("[dma-audio] timer-a cycle=%lld edge=%u ctrl=%u\n",
                           (long long)when, unsigned(tai_), unsigned(timerCtrl(0)));
        ipr |= bit;
        pendingTime_[source] = when;
        if ((imr & bit) && when < pendingTimeMin_) pendingTimeMin_ = when;
    } else {
        ipr &= ~bit;                      // [B] MC68901 § 3.3.1 p. 3-3 : canal désactivé : la requête est perdue
    }
    // ⚠ PAS D'ÉLECTION ICI (port de MFP_InputOnChannel, [D] mfp.c:1125 @ f0736b24 : « MFP_UpdateNeeded
    // = true ; Tell main CPU loop to call MFP_UpdateIRQ() »). Élire tout de suite
    // se ferait avant l'arrivée des autres entrées de la MÊME instruction : le front IRQ
    // prendrait la date de la première entrée élue au lieu de la plus ancienne éligible,
    // cf. checkPendingInterrupts et earliestEligible.
    // Deux entrées consécutives existent dans ce fichier même
    // (TXERR→TXEMPTY, RXERR→RXFULL). L'élection est faite par flushIrqUpdate(), appelé
    // au calcul d'IPL — l'équivalent NeoST de la boucle CPU d'Hatari.
    if (g_mfpBatch) irqUpdateNeeded_ = true;
    else            updateIrq(0);         // A/B : ancien comportement, élection immédiate
}

// Élection différée (cf. Mfp.hpp). Event_Time = 0 → le front est daté de
// `pendingTime_[canal élu]`, comme MFP_UpdateIRQ appelé depuis la boucle CPU.
void Mfp::flushIrqUpdate() {
    if (inDispatch_ || !irqUpdateNeeded_) return;   // lot en cours : on accumule encore
    irqUpdateNeeded_ = false;
    updateIrq(0);
}

// Port de MFP_UpdateIRQ ([D] mfp.c:946-985 @ f0736b24) : recalcule le signal IRQ du 68901. Sur un
// front MONTANT, l'instant du front (irqTime_) = eventTime (écriture registre/IACK)
// ou, à 0, la date d'arrivée de la requête élue — c'est ce qui antidate correctement
// un timer servi avec quelques cycles de latence. La visibilité CPU est différée de
// kIrqDelayToCpu : on arme Scheduler::MFP_IRQ pour recalculer l'IPL pile à temps
// (le callback Machine appelle cpu.updateIpl()). La retombée est immédiate
// ([D] mfp.c:789-793 @ f0736b24 ; [F] durée réelle absente des quatre fiches, Mostek 1982 p. 17-18 comprise :
// le tableau ne donne que la descente, ligne 36. Tranché par une capture de IRQ).
void Mfp::updateIrq(int64_t eventTime) {
    int newInt = -1;
    if ((ipra & imra) | (iprb & imrb)) newInt = checkPendingInterrupts();
    if (newInt >= 0) {
        if (!irq_) irqTime_ = eventTime != 0 ? eventTime : earliestEligible();
        irq_ = true;
        currentInt_ = newInt;
    } else {
        irq_ = false;                     // [B] MC68901 § 3.4.3 p. 3-6 : pendantes bloquées par une in-service, ou rien
    }
    pendingTimeMin_ = kNever;             // la fenêtre chronologique est consommée
    if (!sched_) return;
    if (irq_) {
        const int64_t visibleAt = irqTime_ + kIrqDelayToCpu;
        const int64_t now = sched_->liveNow();
        if (now < visibleAt) sched_->schedule(irqSource(), visibleAt);
        // Délai déjà écoulé (IRQ anti-datée servie en retard) : la prise doit se
        // faire À CETTE frontière d'instruction, pas une instruction plus tard
        // (bit1 NEOST_MFP_EXACT, ≙ MFP_ProcessIRQ : « clock − IRQ_Time ≥ 4 →
        // exception » testé à chaque frontière). On arme MFP_IRQ à l'horloge
        // live : depuis un callback du dispatch (TIMER_B < MFP_IRQ dans l'énum),
        // il part dans le MÊME runTo ; depuis un accès MMIO mid-instruction, la
        // préemption coupe le bloc et il part à la frontière suivante — dans les
        // deux cas le commit de l'IPL a lieu à la première frontière éligible.
        else if (g_mfpExact & 2) sched_->schedule(irqSource(), now);
    } else {
        sched_->cancel(irqSource());
    }
}

// Élection du canal : [B] MC68901 janv. 1984 § 3.1 et § 3.1.1 p. 3-1, MK68901 p. 9 — priorité
// fixe seule, sources 15..8 puis 7..0 ; un canal n'est éligible que (1) pendant et non masqué,
// (2) sans canal de priorité ≥ en service (l'ISR n'est non nul qu'en software-EOI : [B] § 3.4.2
// et § 3.4.3 p. 3-6, MK68901 p. 8). Aucun document primaire ne date les requêtes, et
// [D] mfp.v:244 @ a00deb5b non plus.
// Divergence volontaire avec [D] Hatari mfp.c:998 @ f0736b24, qui n'élit que la requête la plus
// ancienne d'une même instruction (posé pour Fuzion CD Menus 77, 78, 84). Ces trois disques
// tournent sous NeoST avec la priorité fixe, sans plantage : docs/CASE_STUDIES.md § Fuzion.
// La date de la ligne IRQ, elle, suit la plus ancienne requête éligible : cf. earliestEligible.
int Mfp::checkPendingInterrupts() const {
    const uint8_t pa = ipra & imra;
    const uint8_t pb = iprb & imrb;
    const int hi = highestInService();
    for (int b = 7; b >= 0; --b) {
        const int s = 8 + b;
        if ((pa & (1u << b)) && hi < s) return s;
    }
    for (int b = 7; b >= 0; --b) {
        const int s = b;
        if ((pb & (1u << b)) && hi < s) return s;
    }
    return -1;
}

// Date de la plus ancienne requête éligible (mêmes conditions que l'élection). C'est elle
// qui a fait monter IRQ : une requête plus prioritaire arrivée ensuite dans la même
// instruction change le vecteur servi à l'IACK, pas l'instant du front.
int64_t Mfp::earliestEligible() const {
    const uint8_t pa = ipra & imra;
    const uint8_t pb = iprb & imrb;
    const int hi = highestInService();
    int64_t t = kNever;
    for (int s = 0; s < 16; ++s) {
        const uint8_t bits = s >= 8 ? pa : pb;
        if ((bits & (1u << (s & 7))) && hi < s && pendingTime_[s] < t) t = pendingTime_[s];
    }
    return t;
}

int Mfp::highestPending() const {
    const uint8_t pa = ipra & imra;      // pendant ET non masqué
    const uint8_t pb = iprb & imrb;
    for (int b = 7; b >= 0; --b) if (pa & (1u << b)) return 8 + b;   // sources 15..8
    for (int b = 7; b >= 0; --b) if (pb & (1u << b)) return b;       // sources 7..0
    return -1;
}

int Mfp::highestInService() const {
    for (int b = 7; b >= 0; --b) if (isra & (1u << b)) return 8 + b;
    for (int b = 7; b >= 0; --b) if (isrb & (1u << b)) return b;
    return -1;
}

// Signal IRQ tel que VU DU CPU (port MFP_GetIRQ_CPU + MFP_ProcessIRQ, [D] mfp.c:736 et 899 @ f0736b24) :
// le front montant n'est visible qu'après kIrqDelayToCpu cycles. Pendant la fenêtre,
// Scheduler::MFP_IRQ garantit qu'un updateIpl() sera rejoué à irqTime_+4.
bool Mfp::irqPending() const {
    if (!irq_) return false;
    if (!sched_) return true;             // pas d'ordonnanceur (tests unitaires) → immédiat
    return sched_->liveNow() - irqTime_ >= kIrqDelayToCpu;
}

// [B] MC68901 § 3.1 p. 3-1, § 2.2.2 p. 2-7 : vecteur du canal le plus prioritaire, IRQ retombe sauf
// autre requête ; § 3.3.2 p. 3-5, § 3.4.3 p. 3-6 pour IPR et ISR.
// Port de MFP_ProcessIACK ([D] mfp.c:812-854 @ f0736b24). Appelé par le cœur CPU au cycle de lecture
// du vecteur (sous Moira, cycle-exact, ~12 cycles après le début de l'exception) : on
// RÉ-ÉVALUE d'abord le signal (une IRQ plus prioritaire — ou un pending reposé —
// survenu entre-temps peut changer le vecteur), puis on sert currentInt_.
int Mfp::iack() {
    const int64_t now = sched_ ? sched_->liveNow() : 0;
    updateIrq(now != 0 ? now : 0);
    // [B] MC68901 § 2.2.2 p. 2-8 : sans requête, ni donnée ni DTACK. [D] Hatari mfp.c:822 @ f0736b24 ne fait que l'envisager.
    if (!irq_ || currentInt_ < 0) return -1;          // plus rien → spurious interrupt
    const int s = currentInt_;
    if (s == SRC_TIMERA && traceDmaTimerA())
        neost::log::err("[dma-audio] iack cycle=%lld request=%lld\n",
                       (long long)now, (long long)pendingTime_[s]);
    const uint8_t bit = uint8_t(1u << (s & 7));
    if (s >= 8) { ipra &= ~bit; if (vr & 0x08) isra |= bit; else isra &= ~bit; }
    else        { iprb &= ~bit; if (vr & 0x08) isrb |= bit; else isrb &= ~bit; }
    updateIrq(now != 0 ? now : 0);                    // le signal retombe (ou re-monte)
    return (vr & 0xF0) | s;               // vecteur MFP
}
