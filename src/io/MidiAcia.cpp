// =============================================================================
//  MidiAcia.cpp — ACIA 6850 MIDI avec bouclage OUT→IN (cf. MidiAcia.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/MidiAcia.hpp"
#include "util/Env.hpp"
#include "util/Log.hpp"

#include <cstdio>
#include <cstdlib>
#include "io/Mfp.hpp"

// Bits du registre de statut ACIA 6850.
enum : uint8_t {
    ACIA_RDRF = 0x01,   // Receive Data Register Full
    ACIA_TDRE = 0x02,   // Transmit Data Register Empty
    ACIA_OVRN = 0x20,   // Receiver Overrun, visible après lecture de RDR
    ACIA_PE   = 0x40,   // Parity Error
    ACIA_IRQ  = 0x80,   // ligne d'interruption (vers GPIP4 du MFP)
};

// Temps série d'un octet MIDI (trame de 10 bits à 31250 bauds) en cycles 68000 à
// 8 MHz : 8 000 000 × 10 / 31250 = 2560 (horloge /16 du quartz 500 kHz).
static constexpr int64_t kMidiRxByteCycles = 2560;

// [B] MC6850 § Word Select Bits p. 8 : start + données + parité éventuelle + stop(s).
static constexpr uint8_t kTxFrameBits[8] = {11,11,10,10,11,10,11,11};

int64_t MidiAcia::txBitCycles() const {
    // Le master reset conserve une base sûre /1 ; il n'émet aucun octet engagé.
    static constexpr int64_t bits[4] = {16,256,1024,16};
    return bits[control_ & 3];
}

// Formats à 7 bits ([B] MC6850 § Word Select Bits p. 8 : CR4-2 = 000 et 010 paire, 001 et 011 impaire). Le câble MIDI
// et l'appareil de l'hôte sont en 8N1 : le huitième bit de la trame y est la parité. Vrai si elle est juste.
static bool sevenBits(uint8_t control) { return ((control >> 2) & 7) < 4; }
static bool parityRight(uint8_t control, uint8_t frame) {
    int ones = 0;
    for (int b = 0; b < 8; ++b) ones += frame >> b & 1;
    return (ones & 1) == (control >> 2 & 1);
}
// PE d'une trame 8N1 reçue dans le format choisi : parité en huitième bit (7 bits) ou en neuvième, sur le stop (8E1, 8O1).
static bool receivedParityWrong(uint8_t control, uint8_t frame) {
    if (sevenBits(control)) return !parityRight(control, frame);
    if (((control >> 2) & 7) < 6) return false;          // 8N2, 8N1
    return parityRight(control, frame);                  // un « 1 » de plus change la parité
}

void MidiAcia::restoreLegacyFormat() {
    // v110 et antérieurs : RDR contenait l’octet du câble, TSR l’octet
    // déjà formaté. D7 d’origine n’est plus disponible pour les formats courts.
    rxPe_ = rdrf_ && receivedParityWrong(control_, rdr_);
    if (rdrf_ && sevenBits(control_)) rdr_ &= 0x7f;
    txD7_ = tsrBusy_ && (tsr_ & 0x80);
}

uint8_t MidiAcia::txData(uint8_t data) const {
    if (!sevenBits(control_)) return data;
    data &= 0x7f;
    return parityRight(control_, data) ? data : uint8_t(data | 0x80);
}

int64_t MidiAcia::nextTxEdge(int64_t now) const {
    const int64_t bit = txBitCycles();
    const int64_t elapsed = (now % bit - txClockPhase_ + bit) % bit;
    return now + bit - elapsed;
}

uint8_t MidiAcia::read8(uint32_t addr) {
    advanceTx(sched_ ? sched_->liveNow() : 0);
    if ((addr & 2) == 0) {
        // $FFFC04 : statut. TDRE indique la case TDR, indépendamment de TIE ;
        // RX plein si le bouclage a livré un octet ; IRQ si une cause RX ou TX
        // est active (cf. acia.c ACIA_UpdateIRQ).
        // [B] MC6850 § Interrupt Request p. 6 et § Counter Divide Select Bits p. 8 : TDRE inhibé
        // sous master reset (CR0-1=11), relu à 1 à sa sortie. Divergence avec [D] Hatari acia.c:681 @ f0736b24.
        uint8_t s = (tdre_ && (control_ & 0x03) != 0x03) ? ACIA_TDRE : 0;
        if (rdrf_ || ovrn_) s |= ACIA_RDRF;
        if (ovrn_) s |= ACIA_OVRN;
        // [B] MC6850 § Parity Error p. 9 : PE reste lié au caractère dans RDR.
        if (rxPe_) s |= ACIA_PE;
        if ((control_ & 0x03) != 0x03 && (((rdrf_ || rxOverrun_ || ovrn_) && (control_ & 0x80)) || (txEnableInt_ && tdre_)))
            s |= ACIA_IRQ;
        return s;
    }
    // Acquitte l'ancien OVRN, puis publie la perte pendante : la lecture de RDR suffit ([B] HD6850, Hitachi Data
    // Book U70, 1985, fig. 14 et p. 514 ; cf. Ikbd::read8). Une lecture à vide conserve RDR et acquitte aussi.
    rdrf_ = false;
    rxPe_ = false; ovrn_ = false;
    if (rxOverrun_) { ovrn_ = true; rxOverrun_ = false; }
    raiseIfReady();
    // [B] MC6850 tableau 1 p. 7 : D7 vaut 0 en 7 bits plus parité.
    return sevenBits(control_) ? rdr_ & 0x7F : rdr_;
}

void MidiAcia::write8(uint32_t addr, uint8_t v) {
    if ((addr & 2) == 0) {
        // $FFFC04 : contrôle. Bits 5-6 = contrôle émetteur (01 → TIE, cf. ACIA_Write_CR) ;
        // bits 0-1 = 11 → master reset.
        advanceTx(sched_ ? sched_->liveNow() : 0);
        const bool wasBreak = (control_ & 0x60) == 0x60;
        const uint8_t oldControl = control_;
        const int64_t oldBitCycles = txBitCycles();
        control_ = v;
        const bool dividerChanged = (oldControl ^ v) & 3;
        const int64_t now = sched_ ? sched_->liveNow() : 0;
        if ((v & 3) != 3 && dividerChanged)
            txClockPhase_ = now % txBitCycles();
        else txClockPhase_ %= txBitCycles();
        if (sched_ && tsrBusy_ && (v & 3) != 3 && ((oldControl ^ v) & 0x1f)) {
            // [B] MC6850 § Word Select Bits p. 8 : longueur, parité, stops
            // changent sans tampon. advanceTx a servi les fronts déjà échus.
            const int oldLength = kTxFrameBits[(oldControl >> 2) & 7];
            const int newLength = kTxFrameBits[(v >> 2) & 7];
            const int64_t remaining = 1 + (txCompleteDue_ - now - 1) / oldBitCycles;
            const int sent = remaining >= oldLength ? 1 : oldLength - int(remaining);
            // Start puis D0–D6. Seul le neuvième front peut encore changer
            // l'octet présenté au pont 8N1, entre D7 et parité des sept bits.
            if (sent < 9) tsr_ = txData(uint8_t((tsr_ & 0x7f) | (txD7_ << 7)));
            // [F] Si le seul stop désormais requis est déjà sorti, livrer
            // immédiatement. À vérifier sur ST en passant de 8N2 à 8N1 entre
            // les deux stops et en mesurant le départ suivant sur MIDI OUT.
            if (sent >= newLength) {
                txCompleteDue_ = now;
                advanceTx(now);
            } else {
                const int64_t next = dividerChanged ? now + txBitCycles()
                                                   : txCompleteDue_ - (remaining - 1) * oldBitCycles;
                txCompleteDue_ = next + (newLength - sent - 1) * txBitCycles();
            }
        }
        txEnableInt_ = ((v & 0x60) == 0x20);
        // ⚠ Changer les bits d'émission ne remet PAS l'émetteur au repos : seul le
        // master reset le fait. L'ancien « TIE coupé → tdre_ = true » rendait
        // l'émetteur instantanément prêt à chaque écriture du CR, ce qui annulait
        // le temps de transmission pour tout pilote retouchant le CR entre octets.
        // acia.c MasterReset : efface RDRF/OVRN et la perte pendante,
        // abandonne le registre à décalage, mais conserve RDR.
        if ((v & 0x03) == 0x03) {
            rdrf_ = rxPe_ = txD7_ = false;
            rxOverrun_ = ovrn_ = false;
            tdre_ = true;
            tsrBusy_ = false;
            txLoadDue_ = txCompleteDue_ = -1;
            if (sched_) sched_->cancel(Scheduler::MIDI_TX);
        }
        // acia.c Clock_TX : break ne bloque que les nouveaux départs ; le
        // TSR engagé finit au stop. Relâcher break reprend au front de bit suivant.
        if (!tsrBusy_) {
            if ((control_ & 0x60) == 0x60) txLoadDue_ = -1;
            else if (wasBreak && !tdre_) {
                if (sched_) {
                    txLoadDue_ = nextTxEdge(sched_->liveNow());
                }
                else { tdre_ = true; emitTx(txData(tdr_), 0); }
            }
        }
        if (sched_ && !tsrBusy_ && !tdre_ && !wasBreak
            && (control_ & 0x60) != 0x60 && oldBitCycles != txBitCycles())
            txLoadDue_ = nextTxEdge(sched_->liveNow());
        armTx();
        raiseIfReady();
        return;
    }
    // Master reset MAINTENU (CR1-0 = 11) : l'émetteur est tenu initialisé, l'octet
    // écrit dans TDR n'arme rien et n'est jamais émis — il est JETÉ, pas gardé.
    // [B] Motorola MC6850 § Counter Divide Select Bits p. 8 : le master reset
    //     « initializes both the receiver and transmitter » ; § Interrupt Request p. 6 :
    //     TDRE inhibé « being maintained in the Reset condition », et il se relit à 1
    //     (TDR vide, « new data may be entered », § Status Register p. 8) dès la sortie.
    //     Garder l'octet contredirait ce TDRE=1 : un caractère partirait d'un TDR déclaré vide.
    // [D] MiSTery gen_uart.v:299-318 @ a00deb5 traite le reset logiciel comme une impulsion
    //     (sreset retombe dès la désélection) : l'écriture suivante y serait émise. Grade
    //     inférieur à la fiche, non retenu. Hatari acia.c ne garde pas non plus l'émetteur en reset.
    if ((control_ & 0x03) == 0x03) return;
    // acia.c ACIA_Write_TDR : une seule case d'attente, écrasable même pleine.
    // Le temps MMIO est l'horloge CPU vive, pas la fin du dernier quantum.
    if (!sched_) {
        // Banc sans horloge : repli synchrone historique, sans état bloqué.
        if ((control_ & 0x60) == 0x60) { tdr_ = v; tdre_ = false; }
        else emitTx(txData(v), 0);
        raiseIfReady();
        return;
    }
    const int64_t now = sched_->liveNow();
    advanceTx(now);
    tdr_ = v;
    tdre_ = false;
    if (!tsrBusy_ && txLoadDue_ < 0 && (control_ & 0x60) != 0x60)
        // Clock_TX IDLE tourne même sans donnée : écrire TDR ne redémarre
        // pas le diviseur. Le transfert attend son prochain front déjà phasé.
        txLoadDue_ = nextTxEdge(now);
    armTx();
    raiseIfReady();
}

void MidiAcia::emitTx(uint8_t v, int64_t cycle) {
    static const bool traceOut = neost::env::get("NEOST_MIDI_TRACE") != nullptr;
    if (traceOut) neost::log::err("[midi] %lld %02X\n",
                                  static_cast<long long>(cycle), v);
    if (midiSinkTimed_) { midiSinkTimed_(v, cycle); return; }
    if (midiSink_) { midiSink_(v); return; }
    if (loopback_) pushRx(v, sched_ ? cycle : -1);
}

void MidiAcia::armTx() {
    if (!sched_) return;
    const int64_t due = tsrBusy_ ? txCompleteDue_ : txLoadDue_;
    if (due >= 0) sched_->schedule(Scheduler::MIDI_TX, due);
    else sched_->cancel(Scheduler::MIDI_TX);
}

void MidiAcia::advanceTx(int64_t cycle) {
    // write8 ajuste le format des fronts restants lors d'une écriture de CR.
    // Break inhibe les départs, sans ligne basse ni erreur de trame synthétique.
    for (;;) {
        if (tsrBusy_) {
            if (txCompleteDue_ > cycle) break;
            const int64_t done = txCompleteDue_;
            const uint8_t byte = tsr_;
            tsrBusy_ = txD7_ = false;
            txCompleteDue_ = -1;
            txLoadDue_ = (tdre_ || (control_ & 0x60) == 0x60) ? -1 : nextTxEdge(done);
            emitTx(byte, done);
        } else {
            if (txLoadDue_ < 0 || txLoadDue_ > cycle) break;
            const int64_t load = txLoadDue_;
            txD7_ = tdr_ & 0x80;
            tsr_ = txData(tdr_);
            tsrBusy_ = true;
            tdre_ = true;
            txCompleteDue_ = txLoadDue_ + (kTxFrameBits[(control_ >> 2) & 7] - 1) * txBitCycles();
            txLoadDue_ = -1;
            raiseIfReady(load);
        }
    }
    armTx();
}

void MidiAcia::pushRx(uint8_t v, int64_t when) {
    // acia.c RX STOP_BIT : si RDR est encore plein, le nouvel octet est
    // perdu. Le registre à décalage ne stocke pas une seconde trame achevée.
    // Master reset MAINTENU (CR1-0 = 11) : récepteur tenu en reset, l'octet est perdu.
    // [B] Motorola MC6850 § Counter Divide Select Bits p. 8, § Interrupt Request p. 6.
    // [D] Hatari acia.c:1038 @ f0736b24 le reçoit quand même : défaut non porté
    //     (cf. Ikbd::onRxDeliver).
    if ((control_ & 0x03) == 0x03) return;
    if (rdrf_) rxOverrun_ = true;
    else {
        // [B] MC6850 tableau 1 p. 7 et § Parity Error p. 9. Sur une entrée
        // 8N1, le stop sert de parité aux formats 8E1 et 8O1.
        // [F] Le pont par octet ne voit pas le stop suivant. À vérifier sur
        // ST en envoyant deux mots 8N1 contigus et en relevant FE en 8E1.
        rxPe_ = receivedParityWrong(control_, v);
        rdr_ = sevenBits(control_) ? v & 0x7f : v;
        rdrf_ = true;
    }
    raiseIfReady(when);
}

void MidiAcia::receiveExternal(uint8_t b) {
    pushRx(b);                       // octet de l'anneau MIDI → MIDI IN
}

// -----------------------------------------------------------------------------
//  Source hôte cadencée sur l'horloge série (appareil MIDI branché sur la machine)
// -----------------------------------------------------------------------------
void MidiAcia::setRxSource(std::function<bool(uint8_t&)> fn) {
    rxSource_ = std::move(fn);
    if (rxSource_) armRxPace();
    else if (sched_) sched_->cancel(Scheduler::MIDI_RX);
}

void MidiAcia::armRxPace() {
    // L'horloge tourne en PERMANENCE tant qu'un appareil est branché, même sans
    // octet à faire entrer : c'est ce que fait un vrai récepteur série, et ça évite
    // d'avoir à réveiller l'ordonnanceur depuis le thread de l'hôte. Reset et
    // remplacement de source préservent une trame déjà en vol ; seule une
    // connexion sans échéance démarre une période depuis le temps CPU vivant.
    if (rxSource_ && sched_ && sched_->cyclesUntil(Scheduler::MIDI_RX) < 0)
        sched_->schedule(Scheduler::MIDI_RX, sched_->liveNow() + kMidiRxByteCycles);
}

void MidiAcia::onRxPace() {
    if (!rxSource_) return;          // débranché entre l'armement et l'échéance
    uint8_t b = 0;
    // pushRx applique la règle du 6850 : récepteur plein → c'est le NOUVEL octet qui
    // tombe. C'est l'overrun du MATÉRIEL, et il est désormais au bon endroit — l'hôte
    // ne retient plus rien pour l'éviter, il livre au débit du câble.
    const int64_t due = sched_ ? sched_->firingDue() : -1;
    if (rxSource_(b)) pushRx(b, due >= 0 ? due : (sched_ ? sched_->liveNow() : 0));
    // CycInt_AddRelativeInterrupt conserve PendingCyclesOver : le retard du
    // dispatch ne décale pas le débit du câble. Le Scheduler porte déjà la phase.
    if (rxSource_ && sched_) {
        const int64_t due = sched_->firingDue();
        sched_->schedule(Scheduler::MIDI_RX,
                         (due >= 0 ? due : sched_->liveNow()) + kMidiRxByteCycles);
    }
}

void MidiAcia::onTxEmpty() {
    advanceTx(sched_ ? sched_->now() : 0);
}

void MidiAcia::raiseIfReady(int64_t when) {
    // L'ACIA active sa ligne d'IRQ dès qu'une cause RX (octet dispo + RIE) ou TX
    // (TDRE + TIE) est active → canal 6 du MFP via GPIP4 (cf. ACIA_UpdateIRQ).
    // [B] MC6850 § Master Reset p. 5 : IRQ tenue haute en master reset ; [D] gen_uart.v:347-348 @ a00deb5b aussi.
    const bool active = (control_ & 0x03) != 0x03
                     && (((rdrf_ || rxOverrun_ || ovrn_) && (control_ & 0x80)) || (txEnableInt_ && tdre_));
    // Le canal 6 est levé par le détecteur de FRONT du setter (wire-OR avec le
    // clavier : si GPIP4 est déjà bas, pas de nouveau front → pas d'IRQ, comme
    // sur le vrai MFP). Pas de raise() manuel.
    if (when >= 0) mfp_.setAciaLineMidiAt(active, when);
    else mfp_.setAciaLineMidi(active);
}
