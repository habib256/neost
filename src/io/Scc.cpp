// =============================================================================
//  Scc.cpp — SCC Z85C30 du Mega STE (port de Hatari scc.c).
//
//  Port fonctionnel du cœur registre/IRQ de scc.c (cf. Scc.hpp pour le périmètre,
//  les grades et les empreintes des références UM0109, PS0117, Hatari @ f0736b24).
//  Les commentaires renvoient aux fonctions SCC_* d'Hatari.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/Scc.hpp"
#include "util/Env.hpp"
#include "util/Log.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace {
constexpr int SCC_IRQ_ON = 0, SCC_IRQ_OFF = 1;

// [B] UM0109 WR0 p.140-142 : commandes WR0 (bits 3-5).
constexpr uint8_t WR0_CMD_RESET_EXT_STATUS = 0x02, WR0_CMD_RESET_TX_IP = 0x05,
    WR0_CMD_ERROR_RESET = 0x06, WR0_CMD_RESET_HIGHEST_IUS = 0x07;
// [B] UM0109 WR1 p.143.
constexpr uint8_t WR1_EXT_INT_ENABLE = 0x01, WR1_TX_INT_ENABLE = 0x02, WR1_PARITY_SPECIAL = 0x04;
constexpr uint8_t WR1_RX_MODE_FIRST_SPECIAL = 0x01, WR1_RX_MODE_ALL_SPECIAL = 0x02;
// [B] UM0109 WR3 p.148, WR5 p.152.
constexpr uint8_t WR3_RX_ENABLE = 0x01, WR3_SYNC_LOAD_INHIBIT = 0x02, WR3_ADDRESS_SEARCH = 0x04,
                  WR3_ENTER_HUNT = 0x10, WR3_AUTO_ENABLES = 0x20;
constexpr uint8_t WR3_RX_CRC = 0x08, WR5_CRC16 = 0x04;
constexpr uint8_t WR5_TX_CRC = 0x01, WR10_ABORT_UNDERRUN = 0x04, WR10_CRC_ONES = 0x80;
[[maybe_unused]] constexpr uint8_t WR5_RTS = 0x02, WR5_TX_ENABLE = 0x08, WR5_SEND_BREAK = 0x10, WR5_DTR = 0x80;
// [B] UM0109 WR4 p.150 : bits de stop.
constexpr uint8_t WR4_PARITY_ENABLE = 0x01, WR4_STOP_SYNC = 0x00;
// [B] UM0109 WR9 p.160.
constexpr uint8_t WR9_VIS = 0x01, WR9_NV = 0x02, WR9_MIE = 0x08, WR9_STATUS_HIGH_LOW = 0x10, WR9_SOFT_INTACK = 0x20;
constexpr uint8_t WR9_CMD_RESET_B = 0x01, WR9_CMD_RESET_A = 0x02, WR9_CMD_RESET_FORCE_HW = 0x03;
// [B] UM0109 WR15 p.173.
[[maybe_unused]] constexpr uint8_t WR15_WR7_PRIME = 0x01, WR15_ZERO_COUNT_IE = 0x02, WR15_STATUS_FIFO = 0x04,
    WR15_DCD_IE = 0x08, WR15_SYNC_HUNT_IE = 0x10, WR15_CTS_IE = 0x20,
    WR15_TX_UNDERRUN_IE = 0x40, WR15_BREAK_ABORT_IE = 0x80;
// [B] UM0109 RR0 p.175.
constexpr uint8_t RR0_RX_CHAR_AVAIL = 0x01, RR0_ZERO_COUNT = 0x02, RR0_TX_BUFFER_EMPTY = 0x04,
    RR0_DCD = 0x08, RR0_SYNC_HUNT = 0x10, RR0_CTS = 0x20, RR0_TX_UNDERRUN_EOM = 0x40, RR0_BREAK_ABORT = 0x80;
// [B] UM0109 RR1 p.178.
constexpr uint8_t RR1_ALL_SENT = 0x01, RR1_PARITY_ERROR = 0x10, RR1_RX_OVERRUN = 0x20,
    RR1_CRC_FRAMING = 0x40, RR1_EOF_SDLC = 0x80;
// [B] UM0109 RR3 p.181 : IP des deux canaux, lisibles sur le canal A seul.
constexpr uint8_t RR3_EXT_IP_B = 0x01, RR3_TX_IP_B = 0x02, RR3_RX_IP_B = 0x04,
    RR3_EXT_IP_A = 0x08, RR3_TX_IP_A = 0x10, RR3_RX_IP_A = 0x20;
// Sources d'interruption (bitmask interne)
constexpr uint32_t INT_RX_OVERRUN = 1u << 1, INT_RX_FRAMING = 1u << 2,
    INT_RX_PARITY = 1u << 4, INT_TX_BUFFER_EMPTY = 1u << 5;

// [B] UM0109 pp.114-117, 124 : bits SDLC LSB en premier, CRC-CCITT
// inversé sur le fil. Le reste $1D0F du manuel est réfléchi ici ($F0B8).
constexpr size_t kSdlcMaxBytes = 16383;
constexpr size_t kSdlcMaxBits = kSdlcMaxBytes * 10 + 32;
constexpr uint8_t kSdlcFlag = 0x7e;
// [B] Zilog UM010902-0609 pp.123,179-180 : RR1 D3-D1 selon le nombre de bits
// d'information après le dernier octet entier, réception à huit bits.
constexpr uint8_t kSdlcResidue[] = {3, 7, 0, 4, 2, 6, 1, 5};
// Les marqueurs de la file RX interne n'ont jamais EOF.
constexpr uint16_t kRxFlag = 0x100, kRxAbort = 0x200;
constexpr uint16_t kAbortCount = 1, kAbortEnds = 2, kAbortFollowedByFlag = 4;
uint16_t sdlcCrcBit(uint16_t crc, bool bit) {
    return uint16_t((crc >> 1) ^ ((bool(crc & 1) != bit) ? 0x8408 : 0));
}
// [B] UM0109 p.101-102, WR5 D2 : CRC-16 (x16+x15+x2+1) à 1, CRC-CCITT à 0, bit de poids faible en premier.
uint16_t charCrc(uint16_t crc, uint8_t data, int bits, bool crc16) {
    for (int i = 0; i < bits; ++i) {
        const bool carry = (crc ^ data >> i) & 1;
        crc = uint16_t(crc >> 1 ^ (carry ? (crc16 ? 0xa001 : 0x8408) : 0));
    }
    return crc;
}

void appendWireByte(std::vector<uint8_t>& bits, uint8_t byte) {
    for (unsigned i = 0; i < 8; ++i) bits.push_back((byte >> i) & 1);
}

bool hasFlag(const std::vector<uint8_t>& bits, size_t at) {
    for (unsigned i = 0; i < 8; ++i)
        if (bits[at + i] != ((kSdlcFlag >> i) & 1)) return false;
    return true;
}

Scheduler::Source brgSource(int channel) {
    return channel == 0 ? Scheduler::SCC_BRG_A : Scheduler::SCC_BRG_B;
}
Scheduler::Source serialSource(int c, bool tx) {
    return tx ? (c ? Scheduler::SCC_TX_B : Scheduler::SCC_TX_A)
              : (c ? Scheduler::SCC_RX_B : Scheduler::SCC_RX_A);
}
} // namespace

// -----------------------------------------------------------------------------
//  Reset
// -----------------------------------------------------------------------------
void Scc::resetChannel(int c, bool hw) {
    Chn& ch = chn_[c];
    if (c == 0) sdlc_ = {};
    // [B] UM0109 « Z85X30 Register Reset Value » p.35 : masques WR/RR de cette fonction
    // comparés bit à bit aux colonnes Hardware et Channel, sans écart.
    // [D] Hatari scc.c:590-634 @ f0736b24 — mêmes masques.
    ch.WR[0] = 0x00;
    activeReg_ = 0;
    ch.WR[1] &= 0x24; ch.WR[3] &= 0xfe; ch.WR[4] |= 0x04; ch.WR[5] &= 0x61;
    ch.WR[15] = 0xf8; ch.WR7p = 0x20;
    if (hw) {
        // [B] UM0109 WR14 D0 p.172 : le reset matériel coupe le BRG, donc son événement.
        // [D] Hatari scc.c:590-634 @ f0736b24 — ne retire pas le timer ici ;
        //     reset.c:76 @ f0736b24 — son reset machine réinitialise CycInt.
        ch.brgFraction = ch.brgSource = ch.brgSourceDiv = 0; ch.brgPulseStart = ch.brgPulseEnd = -1;
        brgPeriod_[c] = 0;
        if (sched_) sched_->cancel(brgSource(c));
        chn_[0].WR[9] &= 0x03; chn_[0].WR[9] |= 0xC0; ius_ = 0;
        ch.WR[10] = 0x00; ch.WR[11] = 0x08;
        // [B] WR14 D4 = 0 : Z8530 SCC Technical Manual (Zilog, 00-2057-03, sept. 1986), fig. 3-8, p. 3-9, et
        // Am8530H/Am85C30 SCC Technical Manual (AMD, 07513D, 1992), fig. 2-4, p. 2-13. UM0109 p.35 imprime
        // 1, contre son propre texte p.171 (« reset by a channel or hardware reset »).
        ch.WR[14] &= 0xC0; ch.WR[14] |= 0x20;
    } else {
        chn_[0].WR[9] &= 0xdf;
        ch.WR[10] &= 0x60; ch.WR[14] &= 0xC3; ch.WR[14] |= 0x20;
    }
    ch.RR[0] &= 0xb8; ch.RR[0] |= 0x44;
    ch.rr0NoLatch = ch.RR[0]; ch.rr0Latched = false;
    ch.breakRaw = (ch.rr0NoLatch & RR0_BREAK_ABORT) != 0; ch.breakPending = 0;
    ch.RR[1] &= 0x01; ch.RR[1] |= 0x06;
    ch.RR[10] &= 0x40;
    ch.serialFraction[0] = ch.serialFraction[1] = ch.serialDivisor[0] = ch.serialDivisor[1] = 0;
    ch.txRemaining = 0; ch.txInterrupted = false;
    ch.tsrBits = 8; ch.tsrParity = 2;
    ch.txIpLatched = false; ch.tsrFull = false; ch.txActive = false; ch.rtsAsserted = false;
    ch.rxEchoStarted = ch.rxEchoEligible = ch.rxReceiveEligible = false;
    ch.rxHead = ch.rxCount = 0;
    hunt_[c] = true;                             // [B] UM0109 WR3 D4 p.149
    sync_[c] = {};
    ch.rxFifoHead = ch.rxFifoCount = 0;
    std::memset(ch.rxErrors, 0, sizeof(ch.rxErrors));
    ch.rxFirstArmed = true; ch.rxFirstPending = ch.rxLocked = false;
    ch.intSources = 0;
    // [B] UM0109 WR9 p.160 : seuls les IP/IUS du canal réinitialisé sont effacés.
    // RR3A contient aussi les IP de B : ne pas remettre tout ce registre à zéro.
    // Le tableau p.35 note RR3=$00 en colonne Channel ; le texte p.160 est le plus précis.
    const uint8_t interruptMask = c ? (RR3_RX_IP_B | RR3_TX_IP_B | RR3_EXT_IP_B)
                                    : (RR3_RX_IP_A | RR3_TX_IP_A | RR3_EXT_IP_A);
    updateRR3Bit(false, interruptMask);
    ius_ &= ~interruptMask;
    static constexpr uint8_t dataBits[] = {5,7,6,8};
    ch.txBits = dataBits[(ch.WR[5] >> 5) & 3];
    ch.rxBits = dataBits[ch.WR[3] >> 6];
    ch.parityBits = ch.WR[4] & 1;
    if (sched_) { sched_->cancel(serialSource(c, true)); sched_->cancel(serialSource(c, false)); }
}

void Scc::resetFull(bool hw) {
    uint8_t wr9old = chn_[0].WR[9];
    resetChannel(0, true);
    resetChannel(1, true);
    // [B] UM0109 WR9 p.160 : Force Hardware Reset garde MIE, Status High/Low et DLC écrits
    // avec la commande.
    if (!hw) { chn_[0].WR[9] &= ~0x1c; chn_[0].WR[9] |= (wr9old & 0x1c); }
    chn_[0].intSources = 0; chn_[1].intSources = 0;
    setLineIRQ(SCC_IRQ_OFF);
}

void Scc::reset() {
    trace_ = neost::env::get("NEOST_SCC_TRACE") != nullptr;
    // Le canal est sauvé en bloc : effacer aussi son bourrage pour un état déterministe.
    std::memset(static_cast<void*>(chn_), 0, sizeof(chn_));   // octets bruts voulus (-Wclass-memaccess)
    resetFull(true);
}

// -----------------------------------------------------------------------------
// BRG : port de SCC_Compute_BaudRate et SCC_InterruptHandler_BRG (scc.c).
// [B] UM0109 WR11 p.166, WR14 D0 p.172 : WR11 ne fait que multiplexer les horloges,
// il n'empêche PAS le BRG de tourner. Seul le débit BRG
// est porté ici ; les transferts utilisent des événements caractère séparés.
// -----------------------------------------------------------------------------
int64_t Scc::nextBrgPeriod(int c, int startDelay) {
    auto& ch = chn_[c];
    // [B] UM0109 p.72-73, p.168 : le compteur repasse à zéro toutes les TC+2 horloges.
    const int tc = (int(ch.WR[13]) << 8) | ch.WR[12];
    const int64_t total = neost::pacing::cpuHzInt() * (tc + 2 + startDelay) * int64_t(ch.brgSourceDiv) + ch.brgFraction;
    const uint32_t fraction = uint32_t(total % ch.brgSource);
    const int64_t period = total / ch.brgSource + (fraction != 0) - (ch.brgFraction != 0);
    ch.brgFraction = fraction;
    return period;
}
void Scc::updateBrg(int c) {
    auto& ch = chn_[c];
    if (!(ch.WR[14] & 1)) {
        brgPeriod_[c] = 0; ch.brgFraction = ch.brgSource = ch.brgSourceDiv = 0;
        ch.brgPulseStart = ch.brgPulseEnd = -1;
        if (sched_) sched_->cancel(brgSource(c));
        return;
    }
    // [B] UM0109 WR14 D1 p.172 : source du BRG = PCLK si 1, sinon /RTxC.
    // [B] Schéma Mega STE rév. 2 (avril 1990, sha256 db281030…) f. 10 : PCLK (br. 23) = CLK8,
    //     /RTxCA et /RTxCB = PCLK4, oscillateur UA12 « 3.672MHZ ».
    // Falcon030 : PCLK = CLK8 du SDMA, 8,000 MHz (cf. Scc.hpp, setPclkHz). RTxC :
    // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 10 (p. PDF 164) : oscillateur U12
    //     « 3.672MHZ » → PCLK4 → R39 33 Ω → RTxCA (br. 13) et RTxCB (br. 32), réunies.
    // TT : /RTxCB = TCCLK, sortie du Timer C du MFP-TT (cf. Scc.hpp, rtxcClock) ; Timer C
    // arrêté → le BRG n'a plus d'horloge et ne compte pas.
    const PinClock clk = (ch.WR[14] & 2) ? PinClock{uint32_t(pclkHz()), 1} : rtxcClock(c);
    if (!clk.div) {
        brgPeriod_[c] = 0; ch.brgFraction = ch.brgSource = ch.brgSourceDiv = 0;
        ch.brgPulseStart = ch.brgPulseEnd = -1;
        if (sched_) sched_->cancel(brgSource(c));
        return;
    }
    const uint32_t source = clk.hz;
    // [B] UM0109 figure p.72 : ZC précède le diviseur /2 et le multiplicateur WR4.
    // [B] UM0109 p.72, WR12 p.167 : une nouvelle constante n'entre au compteur qu'au
    // prochain rechargement.
    // [B] UM0109 WR14 D0 p.172 : l'activation « is not reflected by the output of the BRG for
    // two counts of the counter ».
    // [B] UM0109 p.73 (p. PDF 80), texte et figure « Baud Rate Generator Start Up » : c'est le
    // compteur qui part en retard, WR14 D0 étant synchronisé sur l'horloge source ; premier
    // décompte au 2e front descendant après une coupure, au 3e après un reset matériel.
    // Premier ZC à TC+2, plus les deux coups de la p.172. Un changement d'horloge BRG en marche
    // n'est pas un départ. [F] La figure n'est pas cotée et donne un coup de plus après un reset
    // matériel, non compté ici ; un Timer C du TT rallumé est aussi traité en départ. Tranché
    // par : la date du premier ZC après WR14 D0 sur un vrai 85C30.
    if (ch.brgSource == source && ch.brgSourceDiv == uint32_t(clk.div) && brgPeriod_[c]) return;
    const int startDelay = ch.brgSource ? 0 : 2;
    ch.brgSource = source; ch.brgSourceDiv = uint32_t(clk.div); ch.brgFraction = 0;
    ch.brgPulseStart = ch.brgPulseEnd = -1;
    brgPeriod_[c] = nextBrgPeriod(c, startDelay);
    if (sched_) sched_->schedule(brgSource(c), sched_->liveNow() + brgPeriod_[c]);
}

void Scc::onBrgEvent(int c) {
    if (c < 0 || c > 1 || !sched_ || !brgPeriod_[c] || !chn_[c].brgSource || !(chn_[c].WR[14] & 1)) return;
    auto& ch = chn_[c];
    const int64_t due = sched_->firingDue();
    const int64_t anchor = due >= 0 ? due : sched_->liveNow();
    // [B] UM0109 p.59/p.177, figure p.72 : RR0 ZC reste haut un cycle source, jusqu'au rechargement.
    const int64_t pulseTotal = neost::pacing::cpuHzInt() * int64_t(ch.brgSourceDiv) + ch.brgFraction;
    ch.brgPulseStart = anchor;
    ch.brgPulseEnd = anchor + pulseTotal / ch.brgSource
        + (pulseTotal % ch.brgSource != 0) - (ch.brgFraction != 0);
    brgPeriod_[c] = nextBrgPeriod(c);
    sched_->schedule(brgSource(c), anchor + brgPeriod_[c]);
    // [B] UM0109 RR0 D1 p.177 : ne pas retenir le front haut précédent, ce bit n'est pas latché.
    ch.RR[0] &= ~RR0_ZERO_COUNT;
    // [B] UM0109 RR0 D1 p.177 : le front montant de ZC ferme les latches ; un dispatch
    // CPU qui dépasse la pulse n'y change rien.
    if (!ch.rr0Latched && (ch.WR[15] & WR15_ZERO_COUNT_IE)) {
        ch.rr0Latched = true;
        if (ch.WR[1] & WR1_EXT_INT_ENABLE)
            updateRR3Bit(true, c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
    }
    updateRR0(c); updateIRQ();
}

// -----------------------------------------------------------------------------
//  RR0 / RR2 / RR3
// -----------------------------------------------------------------------------
// Lignes de modem en ENTRÉE. Un appareil branché tient CTS et pilote DCD (setDcdInput).
// Sans rien de branché, le repos de la carte :
// [B] Récepteurs 1489 : entrée ouverte = sortie haute (TI SN75189, SLLS095D, 1998, p. 4,
//     sha256 994cc9c3…). Schémas : Mega STE f. 10 et TT f. 9, DCD des deux voies tiré au +12 V
//     par 12 kΩ → /DCD bas, assertée ; CTS sans rappel → /CTS haut, NON assertée. Falcon rév. L
//     f. 10 (p. PDF 164) : voie B, ni DCD ni CTS n'ont de rappel → toutes deux au repos.
// [F] Falcon, voie A : CTS et DCD sortent du récepteur RS-422 U16 (même feuille), dont la sortie à
//     entrées ouvertes n'est pas donnée. CTS y est prise au repos, DCD présente comme avant.
//     Tranché par : RR0 de la voie A lu sur un Falcon sans câble LAN.
// [D] Hatari scc.c:811,837 @ f0736b24 — cts = dcd = 1 sans TTY : écart voulu.
// [B] Bouclage Falcon : le diagnostic Atari 1.21 (SCC.S, sccmc et sccmcl) vérifie
// DTR→DCD sur les deux canaux, RTS→CTS sur B. Limites de l'extrapolation dans Scc.hpp.
uint16_t Scc::getCTS(int c) const {
    return extLoopback_ ? (chn_[c].rtsAsserted ? 1 : 0) : (cablePlugged(c) ? 1 : 0);
}
uint16_t Scc::getDCD(int c) const {
    if (extLoopback_) return (chn_[c].WR[5] & 0x80) ? 1 : 0;
    return dcdIn_[c] && (cablePlugged(c) || dcdPullUp_[c]) ? 1 : 0;
}

void Scc::refreshModemInputs(int c) {
    if (extLoopback_) return;                    // la prise de bouclage tient les lignes
    updateRR0(c);
    updateSerial(c);
    updateIRQ();
}
// Sans cet alignement, le prochain recalcul verrait un front sur CTS et lèverait une fausse
// External/Status. Une image fermée par les latches (WR15) reste telle quelle.
void Scc::alignModemInputs() {
    for (int c = 0; c < 2; ++c) {
        auto& ch = chn_[c];
        if (!getCTS(c) && !(ch.rr0Latched && (ch.WR[15] & WR15_CTS_IE))) ch.RR[0] &= ~RR0_CTS;
        if (!getDCD(c) && !(ch.rr0Latched && (ch.WR[15] & WR15_DCD_IE))) ch.RR[0] &= ~RR0_DCD;
    }
}
void Scc::setSerialSink(std::function<void(int ch, uint8_t b)> fn, unsigned channels) {
    sink_ = std::move(fn);
    for (int c = 0; c < 2; ++c) {
        const bool plugged = sink_ && ((channels >> c) & 1);
        if (plugged_[c] == plugged) continue;
        plugged_[c] = plugged;
        refreshModemInputs(c);
    }
}
void Scc::setSdlcSink(std::function<void(const std::vector<uint8_t>&)> sink) {
    const bool changed = bool(sink) != bool(sdlcSink_);
    sdlcSink_ = std::move(sink);
    if (changed) refreshModemInputs(0);
}

// [B] UM0109 RR0 D3 p.176-177 : D3 suit /DCD, verrouillée si WR15 D3 en fait une source
// External/Status. Même recalcul que setLoopback, pour un seul canal.
void Scc::setDcdInput(int c, bool asserted) {
    if (c < 0 || c > 1 || dcdIn_[c] == asserted) return;
    dcdIn_[c] = asserted;
    refreshModemInputs(c);
}

// Débit du récepteur, pour l'affichage (« CONNECT 9600 » du modem) : même choix d'horloge
// que serialPeriod, sans DPLL ni mode synchrone.
// [B] UM0109 WR4 p.150-152 (multiplicateur), WR11 p.165-167, WR12/13 p.168 (BRG).
int Scc::asyncBaud(int c) const {
    if (c < 0 || c > 1) return 0;
    const auto& ch = chn_[c];
    if (!(ch.WR[4] & 0x0c)) return 0;            // synchrone : pas de débit asynchrone
    static constexpr int mults[] = {1, 16, 32, 64};
    const int mult = mults[ch.WR[4] >> 6];
    const int source = (ch.WR[11] >> 5) & 3;
    int64_t freq = 0, divider = 1;
    if (source == 0) { const PinClock k = rtxcClock(c); freq = k.hz; divider = k.div; }
    else if (source == 2 && (ch.WR[14] & 1)) {
        const PinClock k = (ch.WR[14] & 2) ? PinClock{uint32_t(pclkHz()), 1} : rtxcClock(c);
        freq = k.hz;
        divider = int64_t(k.div) * 2 * (((int(ch.WR[13]) << 8) | ch.WR[12]) + 2);
    } else return 0;
    if (!divider) return 0;
    return int(freq / (divider * mult));
}

void Scc::setSyncInput(int c, bool low) {
    if (c < 0 || c > 1 || syncIn_[c] == low) return;
    syncIn_[c] = low;
    if (extLoopback_) return;                    // la prise de bouclage tient la ligne
    if (low) syncPinFell(c);
    updateRR0(c); updateIRQ();
}

// [B] AMD Am85C30 (07513D, 1992) § 4.10.2.5, p. 4-41 : le front descendant de /SYNC sort le récepteur de la chasse,
// et la ligne peut rester basse ensuite. § 4.10.2.5.1 : en SDLC, il vaut un drapeau reçu.
// [B] UM0109 WR4 p.151 et RR0 D4 p.176 : avec l'oscillateur à quartz (WR11 D7), /SYNC est forcée à 0 dans la puce : aucun front.
void Scc::syncPinFell(int c) {
    if (!externalSync(c) || !receiveAllowed(c) || (chn_[c].WR[11] & 0x80)) return;
    if (sdlcMode(c)) {
        if (!hunt_[c]) { endSdlcFrameAtPin(); return; }
        hunt_[c] = false;
        updateRR0Clear(c, RR0_SYNC_HUNT);
    } else if (hunt_[c]) {
        const int sampled = bitsInProgress(c);
        if (sampled < 0) leaveHunt(c);           // ligne au repos : l'assemblage part du prochain bit
        else sync_[c].pinBits = uint8_t(sampled);
    }
}

// [B] UM0109 WR4 D7-D6 p.151 : en SDLC par /SYNC, la broche arrête aussi la trame, « as though a flag had been
// received ». Le caractère en cours devient le dernier. Son CRC est dit faux : la trame de l'hôte, elle, continuait.
// Écart : code de résidu et bits du caractère coupé non reconstruits, et la suite de cette trame est perdue.
void Scc::endSdlcFrameAtPin() {
    if (!sdlcRxPending()) return;
    const auto first = sdlc_.rxBytes.begin() + sdlc_.rxOffset;
    if (*first == kRxFlag || (*first & 0xff00) == kRxAbort || (*first >> 8 & RR1_EOF_SDLC)) return;
    *first |= uint16_t((RR1_EOF_SDLC | RR1_CRC_FRAMING) << 8);
    sdlc_.rxBytes.erase(first + 1, std::find(first + 1, sdlc_.rxBytes.end(), kRxFlag));
}

// ---- Modes synchrones à caractères --------------------------------------------------------------------------
// [B] UM0109 p.100-111 : tout ce bloc, sauf mention contraire.
void Scc::enterHunt(int c) {
    hunt_[c] = true;
    sync_[c].bits = 0; sync_[c].pinBits = 0xff;
}
// p.107 : la chasse présélectionne le contrôleur de CRC.
void Scc::leaveHunt(int c) {
    auto& s = sync_[c];
    hunt_[c] = false;
    s.bits = 0; s.pinBits = 0xff;
    s.rxCrc = (chn_[c].WR[10] & WR10_CRC_ONES) ? 0xffff : 0;
    s.crcChars = 0; s.crcOn = false;
    updateRR0(c); updateIRQ();
}

// p.103-105 : comparaison à chaque bit, sur 6, 8, 12 ou 16 bits, rangés dans WR6 et WR7 selon la figure p.105. En synchro
// externe, seule la variante WR4 D7-D6 = 10 compare, à WR7 (p.151). Déduit : la chasse exige un motif entier de bits
// neufs, sans reprendre ceux d'avant la commande.
bool Scc::syncMatch(int c) const {
    const auto& ch = chn_[c];
    const auto& s = sync_[c];
    const bool shortSync = ch.WR[10] & 1;
    if (externalSync(c) && (ch.WR[4] & 0xc0) != 0x80) return false;
    if (bisync(c)) {
        const unsigned pattern = unsigned(ch.WR[7]) << 8 | ch.WR[6];
        return shortSync ? s.bits >= 12 && s.shift >> 4 == pattern >> 4 : s.bits >= 16 && s.shift == pattern;
    }
    return shortSync ? s.bits >= 6 && s.shift >> 10 == ch.WR[7] >> 2 : s.bits >= 8 && s.shift >> 8 == ch.WR[7];
}

// Des bits arrivent sur RxD, le premier en D0 de `value`.
void Scc::receiveSyncBits(int c, unsigned value, int count) {
    if (!receiveAllowed(c)) return;
    const auto& ch = chn_[c];
    auto& s = sync_[c];
    for (int i = 0; i < count; ++i) {
        // Figure « /SYNC as an Input » p.105 : /SYNC tombe après l'échantillon de Data 1, et le caractère commence à
        // Data 0, soit deux bits plus tôt. Ces bits sont dans le registre à décalage.
        if (s.pinBits != 0xff && int(s.pinBits) - 2 <= i) {
            const int early = i - (int(s.pinBits) - 2);
            leaveHunt(c);
            s.bits = uint8_t(early);
        }
        s.shift = uint16_t(s.shift >> 1 | (value >> i & 1) << 15);
        if (s.bits < 16) ++s.bits;
        if (hunt_[c]) {
            if (syncMatch(c)) leaveHunt(c);      // le caractère de synchronisation n'entre pas dans la FIFO (p.108)
            continue;
        }
        // p.106-107 : le tampon est un instantané de huit bits ; au-dessus d'un caractère court, on y lit les bits
        // suivants du flux. Le bit de parité suit les données.
        const int size = ch.rxBits + ch.parityBits;
        if (s.bits < std::max(8, size)) continue;
        const unsigned window = s.shift >> (16 - s.bits);
        s.bits = uint8_t(s.bits - size);
        const uint8_t data = uint8_t(window);
        uint8_t errors = 0;
        if (ch.parityBits) {
            unsigned ones = (ch.WR[4] & 2) ? 0 : 1;
            for (int b = 0; b < size; ++b) ones ^= window >> b & 1;
            if (ones) errors |= RR1_PARITY_ERROR;
        }
        if (!syncInhibited(c, data)) {           // p.106 : un caractère retiré du flux échappe au CRC
            // p.108-110 et tableau « Enabling and Disabling CRC » : le contrôleur suit d'un caractère le registre à
            // décalage, WR3 D3 est pris au chargement de la FIFO, et le résultat jusqu'au caractère F accompagne H.
            // Déduit : seuls les bits de données y entrent.
            if (s.crcOn && s.crcChars == 2) s.rxCrc = charCrc(s.rxCrc, s.crcChar[0], ch.rxBits, ch.WR[5] & WR5_CRC16);
            if (s.rxCrc) errors |= RR1_CRC_FRAMING;
            s.crcOn = (ch.WR[3] & WR3_RX_CRC) != 0;
            s.crcChar[0] = s.crcChar[1]; s.crcChar[1] = data;
            if (s.crcChars < 2) ++s.crcChars;
            deliverByte(c, data, -1, errors);
        }
    }
}

// Un octet de l'hôte : un caractère en asynchrone, huit bits de la ligne en synchrone.
void Scc::receiveLine(int c, uint8_t b) {
    if (charSync(c)) receiveSyncBits(c, b, 8);
    else deliverByte(c, b);
}

// Bits de l'unité en cours de réception déjà échantillonnés, chacun en son milieu ; -1 si la ligne est au repos.
int Scc::bitsInProgress(int c) {
    if (!sched_) return -1;
    const bool tx = extLoopback_ || (chn_[c].WR[14] & 0x10);
    const int64_t remaining = sched_->cyclesUntil(serialSource(c, tx));
    const int64_t period = serialPeriod(c, tx);
    if (remaining < 0 || period <= 0) return -1;
    const int bits = lineBits(c, tx);
    return int(std::clamp<int64_t>((2 * (period - remaining) * bits + period) / (2 * period), 0, bits));
}

// Rien à émettre. p.102 : si Underrun/EOM a été remis à zéro et que WR5 D0 = 1, le CRC part, D6 de RR0 passe à 1 ; ensuite
// viennent les synchronisations, WR6 sur 6 ou 8 bits, ou WR6 puis WR7 en Bisync, « always 16 bits » (WR4 p.151).
// Déduit : EOM remis à zéro pendant le remplissage attend la fin du premier bloc de données.
void Scc::loadSyncFill(int c) {
    auto& ch = chn_[c];
    auto& s = sync_[c];
    ch.tsrBits = 8;
    if (s.tx == TX_CRC_LOW) {
        // AMD Am85C30 (07513D) § 4.10.2.4.1 p. 4-40 : émetteur coupé pendant le CRC, le reste vient de WR6 ou WR7.
        ch.tsr = transmitAllowed(c) ? uint8_t(s.txCrc >> 8) : ch.WR[bisync(c) ? 7 : 6];
        s.tx = TX_CRC_HIGH;
    } else {
        const bool underrun = s.tx == TX_DATA && !(ch.rr0NoLatch & RR0_TX_UNDERRUN_EOM);
        if (underrun) updateRR0Set(c, RR0_TX_UNDERRUN_EOM);
        if (underrun && (ch.WR[5] & WR5_TX_CRC)) {
            ch.tsr = uint8_t(s.txCrc);
            s.tx = TX_CRC_LOW;
        } else if (s.tx == TX_SYNC_LOW && bisync(c)) {
            ch.tsr = ch.WR[7];
            s.tx = TX_SYNC_HIGH;
        } else {
            if (!bisync(c) && (ch.WR[10] & 1)) ch.tsrBits = 6;
            ch.tsr = ch.WR[6] & uint8_t((1u << ch.tsrBits) - 1);
            s.tx = TX_SYNC_LOW;
            if (s.fills < 255) ++s.fills;
        }
    }
    ch.tsrFull = true; ch.tsrParity = 2;
    ch.txInterrupted = false; ch.txRemaining = 0;
    updateRR0(c); updateIRQ();
}

// [B] UM0109 WR1 p.146 : overrun, erreur de trame, fin de trame et, sur option, parité. Le résultat du CRC des modes à
// caractères partage le bit de l'erreur de trame (RR1 D6 p.178) sans être une condition spéciale.
uint8_t Scc::specialMask(int c) const {
    return uint8_t(RR1_RX_OVERRUN | RR1_EOF_SDLC | (charSync(c) ? 0 : RR1_CRC_FRAMING)
                   | ((chn_[c].WR[1] & WR1_PARITY_SPECIAL) ? RR1_PARITY_ERROR : 0));
}

void Scc::serializeSync(StateArchive& ar, bool present) {
    for (int c = 0; c < 2; ++c) {
        auto& s = sync_[c];
        if (present) {
            ar(hunt_[c]); ar(s.shift); ar(s.bits); ar(s.pinBits); ar(s.rxCrc); ar(s.txCrc); ar.arr(s.crcChar);
            ar(s.crcChars); ar(s.crcOn); ar(s.tx); ar(s.fills);
            if (ar.loading())
                ar.check(s.bits <= 16 && (s.pinBits <= 9 || s.pinBits == 0xff) && s.crcChars <= 2 && s.tx <= TX_SYNC_HIGH,
                         "SCC sync state");
            continue;
        }
        auto& ch = chn_[c];
        s = {};
        hunt_[c] = !(charSync(c) && (ch.WR[3] & WR3_RX_ENABLE));
        if (sdlcMode(c) || ch.rr0Latched) continue;
        ch.RR[0] = uint8_t((ch.RR[0] & ~RR0_SYNC_HUNT) | (syncHuntLevel(c) && !(ch.WR[11] & 0x80) ? RR0_SYNC_HUNT : 0));
    }
}

// Branche/débranche les prises de bouclage : synchronise /SYNC (DSR de la prise,
// suit DTR) puis recalcule RR0 des deux canaux (fronts CTS/DCD → ext-status IRQ
// si armés). [F] Prétendu équivalent à une vraie (dé)connexion, non mesuré ; cf. Scc.hpp.
void Scc::setLoopback(bool plugged) {
    bool low[2] = {syncPinLow(0), syncPinLow(1)};
    extLoopback_ = plugged;
    for (int c = 0; c < 2; ++c) {
        if (!low[c] && syncPinLow(c)) syncPinFell(c);
        updateRR0(c);
        updateSerial(c);
    }
    updateIRQ();
}

bool Scc::breakStatusAllowed(int c) const {
    const uint8_t mode = chn_[c].WR[4];
    return (mode & 0x0c) || (mode & 0x30) == 0x20 || (mode & 0xfc) == 0xf0;
}

void Scc::updateRR0LatchOff(int c) {
    auto& ch = chn_[c];
    if (ch.breakPending && breakStatusAllowed(c) && (ch.WR[15] & WR15_BREAK_ABORT_IE)) {
        // [B] UM0109 p.58 : les deux transitions de Break/Abort ferment les latches.
        // [B] AMD Am85C30 (07513D, 1992), § 3.8.2, p. 3-14 : le début est servi au premier Reset
        // Ext/Status, la fin au suivant ; deux IRQ au plus. Seconde source : UM0109 se tait sur l'ordre.
        const uint8_t edge = (ch.breakPending & 1) ? 1 : 2;
        ch.breakPending &= ~edge;
        if (edge == 1) ch.RR[0] |= RR0_BREAK_ABORT;
        else ch.RR[0] &= ~RR0_BREAK_ABORT;
        ch.rr0Latched = true;
        if (ch.WR[1] & WR1_EXT_INT_ENABLE)
            updateRR3Bit(true, c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
    } else ch.rr0Latched = false;
    updateRR0(c);
}

void Scc::updateRR0(int c) {
    Chn& ch = chn_[c];
    // [B] UM0109 p.58 : les deux fronts BREAK ferment les latches même si une
    // autre cause est déjà en service. Détecter les fronts bruts une seule fois,
    // pas à chaque lecture RR0.
    const bool breakAllowed = breakStatusAllowed(c);
    const bool pinMode = (ch.WR[4] & 0x0c) || externalSync(c);
    const bool syncSuppressed = pinMode && (ch.WR[11] & 0x80);
    // [B] UM0109 p.58–59, WR11 D7 p.166 : BREAK vaut zéro hors asynchrone/SDLC ; la broche
    // /SYNC est indisponible avec l'oscillateur cristal en async/external sync.
    // Garder les niveaux bruts : enlever l'option restitue la broche courante.
    if (!breakAllowed) ch.breakPending = 0;
    const bool rawBreak = breakAllowed && (ch.rr0NoLatch & RR0_BREAK_ABORT) != 0;
    if (breakAllowed && rawBreak != ch.breakRaw && ch.rr0Latched && (ch.WR[15] & WR15_BREAK_ABORT_IE)) {
        // [B] Même page : « A BREAK/ABORT occurrence will clear an End of BREAK/ABORT that is waiting ».
        if (rawBreak) ch.breakPending = 1;
        else ch.breakPending |= 2;
    }
    ch.breakRaw = rawBreak;
    if (!sdlcMode(c)) {
        if (syncHuntLevel(c)) updateRR0Set(c, RR0_SYNC_HUNT);
        else updateRR0Clear(c, RR0_SYNC_HUNT);
    }
    uint8_t rr0New;
    bool updCTS = false, updDCD = false;
    const int64_t now = sched_ ? sched_->liveNow() : -1;
    // [B] UM0109 p.59 : ZC reflète l'état courant, et vaut 0 tant que son IE WR15 est à 0.
    if ((ch.WR[15] & WR15_ZERO_COUNT_IE) && now >= ch.brgPulseStart && now < ch.brgPulseEnd)
        ch.rr0NoLatch |= RR0_ZERO_COUNT;
    else ch.rr0NoLatch &= ~RR0_ZERO_COUNT;
    // [B] UM0109 p.56 : RR0 rend l'état courant des bits sans IE, l'état latché des autres.
    // [B] UM0109 RR0 p.177 : D0 et D2 restent courants, latches fermés ou non.
    if (!ch.rr0Latched) {
        rr0New = ch.rr0NoLatch;
        updCTS = updDCD = true;
    } else {
        rr0New = ch.rr0NoLatch & (RR0_RX_CHAR_AVAIL | RR0_TX_BUFFER_EMPTY);
        rr0New |= ch.rr0NoLatch & RR0_ZERO_COUNT;
        if (ch.WR[15] & WR15_DCD_IE) rr0New |= ch.RR[0] & RR0_DCD; else updDCD = true;
        if (ch.WR[15] & WR15_SYNC_HUNT_IE) rr0New |= ch.RR[0] & RR0_SYNC_HUNT;
        else rr0New |= ch.rr0NoLatch & RR0_SYNC_HUNT;
        if (ch.WR[15] & WR15_CTS_IE) rr0New |= ch.RR[0] & RR0_CTS; else updCTS = true;
        if (ch.WR[15] & WR15_TX_UNDERRUN_IE) rr0New |= ch.RR[0] & RR0_TX_UNDERRUN_EOM;
        else rr0New |= ch.rr0NoLatch & RR0_TX_UNDERRUN_EOM;
        if (ch.WR[15] & WR15_BREAK_ABORT_IE) rr0New |= ch.RR[0] & RR0_BREAK_ABORT;
        else rr0New |= ch.rr0NoLatch & RR0_BREAK_ABORT;
    }
    if (updCTS) { rr0New &= ~RR0_CTS; if (getCTS(c)) rr0New |= RR0_CTS; }
    if (updDCD) { rr0New &= ~RR0_DCD; if (getDCD(c)) rr0New |= RR0_DCD; }

    if (syncSuppressed) rr0New &= ~RR0_SYNC_HUNT;
    if (!breakAllowed) rr0New &= ~RR0_BREAK_ABORT;
    uint8_t rr0Old = ch.RR[0];
    ch.RR[0] = rr0New;

    // [B] UM0109 p.56–57 : les latches WR15 fonctionnent même avec WR1 D0=0.
    // Ce dernier masque l'IP, pas la capture des conditions externes.
    {
        bool set = false;
        if (!ch.rr0Latched && ((rr0Old & RR0_ZERO_COUNT) == 0) && (rr0New & RR0_ZERO_COUNT) && (ch.WR[15] & WR15_ZERO_COUNT_IE)) set = true;
        else if (((rr0Old & RR0_DCD) != (rr0New & RR0_DCD)) && (ch.WR[15] & WR15_DCD_IE)) set = true;
        else if (!syncSuppressed && ((rr0Old & RR0_SYNC_HUNT) != (rr0New & RR0_SYNC_HUNT)) && (ch.WR[15] & WR15_SYNC_HUNT_IE)) set = true;
        else if (((rr0Old & RR0_CTS) != (rr0New & RR0_CTS)) && (ch.WR[15] & WR15_CTS_IE)) set = true;
        else if (((rr0Old & RR0_TX_UNDERRUN_EOM) == 0) && (rr0New & RR0_TX_UNDERRUN_EOM) && (ch.WR[15] & WR15_TX_UNDERRUN_IE)) set = true;
        else if (breakAllowed && ((rr0Old & RR0_BREAK_ABORT) != (rr0New & RR0_BREAK_ABORT)) && (ch.WR[15] & WR15_BREAK_ABORT_IE)) set = true;
        if (set) {
            ch.rr0Latched = true;
            if (ch.WR[1] & WR1_EXT_INT_ENABLE)
                updateRR3Bit(true, c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
        }
    }
}

uint8_t Scc::getVectorStatus() {
    // [B] UM0109 WR9 p.161 : codes de statut 0-7 ; p.41 : priorité A avant B, puis Rx, Tx, Ext.
    // [B] UM0109 p.44 : en mode No Vector, le vecteur ne change plus avant Reset IUS : le statut suit l'IUS.
    uint8_t status, mask;
    // ius_ a l'ordre des bits de RR3 (cf. Scc.hpp).
    uint8_t rr3 = ((chn_[0].WR[9] & WR9_NV) && ius_) ? ius_ : chn_[0].RR[3];
    // [B] UM0109 pp.46-47,145 et AMD Am85C30 § 3.6.1 : en scrutation (WR1 D4-D3
    // à zéro), RR2B signale le caractère en tête et sa condition spéciale sans
    // poser d'IP dans RR3. Une FIFO vide ne suffit pas, même si RR1 garde l'erreur.
    // [F] Priorité à une interruption réelle en cas de concurrence, à vérifier sur TT.
    if (!rr3) {
        for (int c = 0; c < 2; ++c)
            if (!(chn_[c].WR[1] & 0x18) && chn_[c].rxFifoCount)
                rr3 |= c ? RR3_RX_IP_B : RR3_RX_IP_A;
    }
    if (rr3 & RR3_RX_IP_A) {
        mask = specialMask(0);
        // [B] UM0109 RR1 p.178-179 : les bits d'erreur RX vivent dans RR1 (tester RR0 prenait
        // CTS/underrun pour des erreurs → chaque RX vectorisé partait en « special condition »).
        // [D] Hatari scc.c:1224 @ f0736b24 — lit RR0 ici : ne pas s'aligner, le manuel prime.
        status = (chn_[0].RR[1] & mask) ? 7 : 6;
    } else if (rr3 & RR3_TX_IP_A) status = 4;
    else if (rr3 & RR3_EXT_IP_A) status = 5;
    else if (rr3 & RR3_RX_IP_B) {
        mask = specialMask(1);
        status = (chn_[1].RR[1] & mask) ? 3 : 2;    // cf. canal A : erreurs RX = RR1
    } else if (rr3 & RR3_TX_IP_B) status = 0;
    else if (rr3 & RR3_EXT_IP_B) status = 1;
    else status = 3;    // [B] UM0109 RR2 p.180 : aucun IP → V3,V2,V1 = 011 (V6,V5,V4 = 110).
    return status;
}

void Scc::updateRR2() {
    uint8_t vector = chn_[0].WR[2];
    chn_[0].RR[2] = vector;                       // [B] UM0109 RR2 p.180 : RR2A = WR2
    uint8_t status = getVectorStatus();
    if (chn_[0].WR[9] & WR9_STATUS_HIGH_LOW) {
        status = ((status & 1) << 2) + (status & 2) + ((status & 4) >> 2);
        vector &= 0x8f; vector |= (status << 4);
    } else {
        vector &= 0xf1; vector |= (status << 1);
    }
    chn_[1].RR[2] = vector;                       // [B] UM0109 RR2 p.180, WR9 D4 p.161 : RR2B = WR2 + statut, sans égard à VIS
}

void Scc::updateRR3Bit(bool set, uint8_t bit) {
    if (set) chn_[0].RR[3] |= bit; else chn_[0].RR[3] &= ~bit;
}

void Scc::updateRR3(int c) {
    Chn& ch = chn_[c];
    updateRR0(c);
    uint8_t rxMode = (ch.WR[1] >> 3) & 3;
    bool intRx = rxMode == WR1_RX_MODE_ALL_SPECIAL ||
        (rxMode == WR1_RX_MODE_FIRST_SPECIAL && ch.rxFirstPending);
    // [B] UM0109 p.47–48, WR1 p.146 : en mode All, retirer le dernier caractère efface IP,
    // même si RR1 conserve l'overrun/parité pour les prochains vecteurs.
    // Les modes First/Special conservent leur IP tant que la FIFO est verrouillée.
    bool set = (intRx && ch.rxFifoCount) || (rxMode && ch.rxLocked);
    updateRR3Bit(set, c ? RR3_RX_IP_B : RR3_RX_IP_A);

    // [B] UM0109 p.49-50 (NMOS/CMOS) : « While transmit interrupts are enabled, the NMOS/CMOS version
    // sets the TxIP bit whenever the transmit buffer becomes empty » : un front, pris dans
    // copyTdrTsr ; écrire une donnée ou Reset Tx Int (p.50, p.142) l'efface.
    // p.40 : sans IE, l'IP n'est jamais posé.
    // [D] Hatari SCC_Update_RR3, scc.c:1491-1495 @ 36a8acf0 — un niveau (tampon vide, IE, donnée déjà
    //     écrite) : valider TxIE longtemps après une émission scrutée lève une IRQ. Le manuel prime.
    set = (ch.RR[0] & RR0_TX_BUFFER_EMPTY) && (ch.WR[1] & WR1_TX_INT_ENABLE) && ch.txIpLatched;
    updateRR3Bit(set, c ? RR3_TX_IP_B : RR3_TX_IP_A);
}

// -----------------------------------------------------------------------------
//  IRQ / IACK
// -----------------------------------------------------------------------------
void Scc::updateIRQ() {
    // [B] UM0109 p.40-42 : /INT exige MIE et un IP sans IUS de priorité supérieure ;
    // un IUS masque les sources inférieures, pas les supérieures.
    int irqNew = SCC_IRQ_OFF;
    if (chn_[0].WR[9] & WR9_MIE) {
        for (int i = 5; i >= 0; --i) {
            if (ius_ & (1 << i)) { irqNew = SCC_IRQ_OFF; break; }
            if (chn_[0].RR[3] & (1 << i)) { irqNew = SCC_IRQ_ON; break; }
        }
    }
    if (irqNew != irqLine_) setLineIRQ(irqNew);
}

void Scc::intSourcesChange(int c, uint32_t src, bool set) {
    if (set) { if ((chn_[c].intSources & src) == src) return; }
    else     { if ((chn_[c].intSources & src) == 0)   return; }
    updateRR3(c);
    if (set) chn_[c].intSources |= src; else chn_[c].intSources &= ~src;
    updateIRQ();
}

int Scc::doIACK(bool /*soft*/) {
    // [B] UM0109 p.44-45, WR9 D5 p.160 : l'acquittement, matériel ou logiciel, relève /INT.
    setLineIRQ(SCC_IRQ_OFF);
    // [B] UM0109 WR9 D3 p.161 : aucun nouvel IUS lorsque MIE est désarmé,
    // y compris lors d'un acquittement logiciel par lecture de RR2.
    // [D] Hatari scc.c:2405-2428 @ f0736b24 — ni test de MIE ni test des IUS : le manuel prime.
    if (chn_[0].WR[9] & WR9_MIE) {
        for (int i = 5; i >= 0; --i) {
            // [B] UM0109 p.41–42 : la chaîne des IUS masque aussi l'INTACK,
            // sans empêcher une source plus prioritaire de se faire acquitter.
            if (ius_ & (1 << i)) break;
            if (chn_[0].RR[3] & (1 << i)) { ius_ |= (1 << i); break; }
        }
    }
    updateRR2();
    // [B] UM0109 WR9 D0 p.161-162 : VIS choisit le vecteur modifié ou celui de WR2.
    return (chn_[0].WR[9] & WR9_VIS) ? chn_[1].RR[2] : chn_[0].RR[2];
}

int Scc::processIack() {
    // [B] AMD Am85C30 (07513D, 1992), WR9 D5, p. 6-19 : « the INTACK cycle is ignored by the SCC » ; ni vecteur, ni
    // IUS, que pose alors la lecture de RR2 (§ 3.5.5, p. 3-10). Seconde source : UM0109 se tait sur ce cas.
    // Déduit : personne n'acquitte le cycle, d'où -1 (interruption parasite).
    if (chn_[0].WR[9] & 0x20) return -1;
    int vector = doIACK(false);
    // [B] UM0109 WR9 D1 p.161 : No Vector laisse le bus flottant, -1 est la convention NeoST.
    // [B] UM0109 p.45 : VIS et NV sont ignorés quand WR9 D5=1, pour l'acquittement logiciel.
    if (chn_[0].WR[9] & WR9_NV) return -1;   // No Vector
    return vector;
}

// -----------------------------------------------------------------------------
//  TX / RX
// -----------------------------------------------------------------------------
void Scc::copyTdrTsr(int c, uint8_t tdr) {
    auto& ch = chn_[c];
    ch.txInterrupted = false; ch.txRemaining = 0;
    ch.tsrBits = ch.txBits;
    // [B] UM0109 p.94/p.153 : en mode « cinq ou moins », les bits hauts du
    // caractère encodent la longueur, puis seuls les bits bas sont émis.
    // [B] UM0109 p.115 (p. PDF 122) : la longueur « must be selected before the character is
    // loaded into the Transmit Shift register », donc prise ici. La phrase est dans la section
    // SDLC ; [B] AMD Am85C30 (07513D, 1992), § 4.5.1, p. 4-11, la donne pour l'émetteur en général.
    if (ch.txBits == 5) {
        if (!(tdr & 0x80)) ch.tsrBits = 5;
        else if (!(tdr & 0x40)) ch.tsrBits = 4;
        else if (!(tdr & 0x20)) ch.tsrBits = 3;
        else if (!(tdr & 0x10)) ch.tsrBits = 2;
        else ch.tsrBits = 1;
    }
    ch.tsr = tdr & uint8_t((1u << ch.tsrBits) - 1);
    ch.tsrParity = 2;
    if (ch.WR[4] & WR4_PARITY_ENABLE) {
        // [B] UM0109 WR4 D1 p.152 : 1 = parité paire, 0 = impaire.
        unsigned ones = 0;
        for (uint8_t b = ch.tsr; b; b >>= 1) ones ^= b & 1;
        ch.tsrParity = uint8_t(ones ^ ((ch.WR[4] & 2) ? 0 : 1));
    }
    // [D] Hatari scc.c:1660-1671 @ f0736b24 — le TDR passe au TSR presque aussitôt si le
    //     TSR est libre, et TBE remonte. Hatari l'attribue à la doc Zilog (« ~3 PCLKs ») :
    //     le manuel ne chiffre pas ce délai. [F] TBE avec TX coupé non plus : ce cas,
    //     lu sur un vrai 85C30, le tranche.
    if (charSync(c)) {
        // [B] UM0109 p.102 : WR5 D0 est pris au chargement du TSR ; les synchronisations n'entrent pas dans le CRC.
        // Déduit : le bit de parité non plus.
        auto& sync = sync_[c];
        if (ch.WR[5] & WR5_TX_CRC) sync.txCrc = charCrc(sync.txCrc, ch.tsr, ch.tsrBits, ch.WR[5] & WR5_CRC16);
        sync.tx = TX_DATA; sync.fills = 0;
    }
    chn_[c].tsrFull = true;
    chn_[c].RR[1] &= ~RR1_ALL_SENT;
    ch.txIpLatched = (ch.WR[1] & WR1_TX_INT_ENABLE) != 0;   // le tampon se vide (cf. updateRR3)
    updateRR0Set(c, RR0_TX_BUFFER_EMPTY);
    intSourcesSet(c, INT_TX_BUFFER_EMPTY);
}

void Scc::serialWriteByte(int c, uint8_t v) {
    // [B] UM0109 p.69/p.172 : Auto Echo prime sur Local Loopback et déconnecte
    // complètement la sortie du TSR. Le pont RxD→TxD utilise seulement les
    // octets hôtes async huit bits sans parité dans onSerialEvent, sans
    // reconstruire les bits ni les intervalles du fil source.
    if (chn_[c].WR[14] & 0x08) return;
    if (trace_ && !(charSync(c) && sync_[c].fills > 2)) neost::log::err("[scc] TX %c: $%02X\n", 'A' + c, v);
    // [B] UM0109 WR14 D4 p.171, p.69 : en bouclage local, TxD est
    // relié à RxD à l'intérieur de la puce ; TxD reste aussi connecté au
    // transmetteur. La prise externe occupe le sink hôte, comme
    // hors bouclage local, mais ne doit pas doubler la réception interne.
    // [D] Hatari scc.c:610-611,619-620 @ f0736b24 — WR14 D4 posé, jamais lu : pas de bouclage local.
    // Un reset matériel ouvre cette boucle (cf. resetChannel).
    // Parité connue seulement pour une boucle avec mêmes largeurs de données.
    // Les formats discordants nécessiteraient un véritable récepteur de bits.
    const auto& ch = chn_[c];
    const int parity = ch.tsrBits == ch.rxBits && ch.tsrParity < 2 ? ch.tsrParity : -1;
    if (charSync(c)) {
        if ((ch.WR[14] & 0x10) || extLoopback_)
            receiveSyncBits(c, v | (ch.tsrParity < 2 ? unsigned(ch.tsrParity) << ch.tsrBits : 0), lineBits(c, true));
        // Choix de NeoST : la liaison de l'hôte n'a pas d'horloge. Elle reçoit deux synchronisations, pas un
        // remplissage sans fin.
        if (sync_[c].tx >= TX_SYNC_LOW && sync_[c].fills > 2) return;
    } else if (ch.WR[14] & 0x10) deliverByte(c, v, parity);
    // [B] Atari Falcon 1.21, SCC.S, sccasn : retour sur le même canal des octets $00 à $FF.
    else if (extLoopback_) deliverByte(c, v, parity);
    if (sink_ && !extLoopback_) sink_(c, v);
}

// [B] Zilog SCC/ESCC UM010902-0609, pp.114-130. La frontière hôte
// fournit/reçoit une trame avec les drapeaux et le bourrage. [F] L'arrivée est
// cadencée par caractères, sans le détail des transitions de la paire LAN.
bool Scc::sdlcMode(int c) const {
    // [B] UM0109 WR4 D7-D6 p.151 : 11 en synchro externe place récepteur et transmetteur en SDLC.
    return c == 0 && ttClock_ && ((chn_[0].WR[4] & 0x3c) == 0x20 || (chn_[0].WR[4] & 0xfc) == 0xf0);
}

void Scc::sendSdlcByte() {
    const auto& ch = chn_[0];
    if (ch.WR[14] & 8) return; // Auto Echo déconnecte le TSR.
    if (sdlc_.txBits.size() + ch.tsrBits > (kSdlcMaxBytes - 2) * 8) {
        sdlc_.txOverrun = true;
        return;
    }
    if (sdlc_.txBits.empty() && (ch.WR7p & 2)) {
        updateRR0Clear(0, RR0_TX_UNDERRUN_EOM);
        sdlc_.txCrc = (ch.WR[10] & WR10_CRC_ONES) ? 0xffff : 0;
    }
    for (unsigned i = 0; i < ch.tsrBits; ++i) {
        const bool bit = (ch.tsr >> i) & 1;
        sdlc_.txBits.push_back(bit);
        if (ch.WR[5] & WR5_TX_CRC) sdlc_.txCrc = sdlcCrcBit(sdlc_.txCrc, bit);
    }
}

void Scc::finishSdlcFrame(bool explicitAbort) {
    if (sdlc_.txBits.empty() && !explicitAbort) return;
    auto& ch = chn_[0];
    const bool underrun = !(ch.rr0NoLatch & RR0_TX_UNDERRUN_EOM);
    const bool abort = explicitAbort || sdlc_.txOverrun ||
        (underrun && (ch.WR[10] & WR10_ABORT_UNDERRUN));
    if (!abort && underrun && (ch.WR[5] & WR5_TX_CRC)) {
        const uint16_t fcs = uint16_t(~sdlc_.txCrc);
        appendWireByte(sdlc_.txBits, uint8_t(fcs));
        appendWireByte(sdlc_.txBits, uint8_t(fcs >> 8));
    }
    std::vector<uint8_t> wire;
    appendWireByte(wire, ch.WR[7]);
    unsigned ones = 0;
    for (const uint8_t bit : sdlc_.txBits) {
        wire.push_back(bit);
        ones = bit ? ones + 1 : 0;
        if (ones == 5) {
            wire.push_back(0);
            ones = 0;
        }
    }
    if (abort) wire.insert(wire.end(), 8, 1);
    appendWireByte(wire, ch.WR[7]);
    sdlc_.txBits.clear();
    sdlc_.txOverrun = false;
    updateRR0Set(0, RR0_TX_UNDERRUN_EOM);
    updateRR0(0);
    if ((ch.WR[14] & 0x10) || extLoopback_) queueSdlcFrame(wire, true);
    if (sdlcSink_ && !extLoopback_) sdlcSink_(wire);
}

bool Scc::receiveSdlcFrame(const std::vector<uint8_t>& bits) {
    return queueSdlcFrame(bits, false);
}

bool Scc::queueSdlcFrame(const std::vector<uint8_t>& bits, bool local) {
    if (!sdlcMode(0) || !receiveAllowed(0) || (!local && localLoopbackOnly(0)) ||
        chn_[0].rxBits != 8 || (chn_[0].WR[4] & WR4_PARITY_ENABLE) || bits.size() < 15 || bits.size() > kSdlcMaxBits ||
        !hasFlag(bits, 0)) return false;
    // Même page : /SYNC commence la trame à la place du drapeau ; sa fin : cf. endSdlcFrameAtPin.
    if (externalSync(0) && hunt_[0]) return false;
    auto& ch = chn_[0];
    std::vector<uint16_t> bytes;
    uint16_t crc = (ch.WR[10] & WR10_CRC_ONES) ? 0xffff : 0;
    unsigned ones = 0, bitCount = 0;
    uint8_t byte = 0;
    const bool closingFlag = bits.size() >= 16 && hasFlag(bits, bits.size() - 8);
    const size_t last = closingFlag ? bits.size() - 8 : bits.size();
    uint16_t abort = 0;
    for (size_t i = 8; i < last; ++i) {
        const uint8_t bit = bits[i];
        if (bit > 1) return false;
        if (bit) {
            if (++ones == 7) {
                // [B] UM0109 pp.91,125 : le caractère en cours est perdu.
                // [F] Frontière estimée : retirer les six « 1 » déjà lus
                // et les trois bits du délai entre synchro et registre RX.
                const size_t decoded = bytes.size() * 8 + bitCount;
                bytes.resize(decoded > 9 ? (decoded - 9) / 8 : 0);
                abort = kRxAbort;
                for (++i; i < bits.size(); ++i) {
                    if (bits[i] > 1) return false;
                    if (!bits[i]) abort |= kAbortEnds;
                }
                if (closingFlag) abort |= kAbortFollowedByFlag;
                break;
            }
        } else {
            const bool stuffed = ones == 5;
            ones = 0;
            if (stuffed) continue;
        }
        crc = sdlcCrcBit(crc, bit != 0);
        byte |= uint8_t(bit << bitCount);
        if (++bitCount == 8) {
            bytes.push_back(byte);
            bitCount = byte = 0;
        }
    }
    if (bytes.size() > kSdlcMaxBytes ||
        (!abort && (!closingFlag || bytes.size() < 3))) return false;
    // [B] Zilog UM010902-0609 p.121 : WR3 D1 limite la comparaison de
    // l'adresse programmée au demi-octet fort. L'adresse globale est $FF.
    const uint8_t addressMask = (ch.WR[3] & WR3_SYNC_LOAD_INHIBIT) ? 0xf0 : 0xff;
    const bool addressed = !(ch.WR[3] & WR3_ADDRESS_SEARCH) ||
        (!bytes.empty() && (bytes.front() == 0xff || ((bytes.front() ^ ch.WR[6]) & addressMask) == 0));
    if (!addressed) bytes.clear();
    if (abort) {
        bytes.push_back(abort | (addressed ? kAbortCount : 0));
    } else if (addressed) {
        // [B] UM0109 pp.123-124 : les deux derniers bits du FCS participent au
        // contrôle mais ne passent pas en FIFO. Avec deux bits en attente le
        // dernier octet est donc déjà complet. Les positions inutiles restent à zéro.
        if (bitCount > 2) {
            if (bytes.size() == kSdlcMaxBytes) return false;
            bytes.push_back(byte & ((1u << (bitCount - 2)) - 1));
        } else {
            bytes.back() &= 0xffu >> (2 - bitCount);
        }
        // D3-D1 internes du symbole EOF : longueur brute modulo huit. Zéro
        // conserve le codage des trames entières déjà en file dans les sauvegardes.
        bytes.back() |= (RR1_EOF_SDLC | (bitCount << 1) | (crc == 0xf0b8 ? 0 : RR1_CRC_FRAMING)) << 8;
    }
    const size_t pending = sdlc_.rxBytes.size() - sdlc_.rxOffset;
    if (pending + (pending != 0) + bytes.size() > 2 * kSdlcMaxBytes) return false;
    sdlc_.rxBytes.erase(sdlc_.rxBytes.begin(), sdlc_.rxBytes.begin() + sdlc_.rxOffset);
    sdlc_.rxOffset = 0;
    if (pending) sdlc_.rxBytes.push_back(kRxFlag);
    else {
        updateRR0Clear(0, RR0_SYNC_HUNT | RR0_BREAK_ABORT);
        updateRR0(0);
        updateIRQ();
    }
    sdlc_.rxBytes.insert(sdlc_.rxBytes.end(), bytes.begin(), bytes.end());
    if (sched_) updateSerial(0);
    else {
        while (sdlcRxPending()) {
            advanceSdlcRx();
            if (dmaRequestSink_) dmaRequestSink_();
        }
    }
    return true;
}

void Scc::finishSdlcRxCount(uint8_t status) {
    if (chn_[0].WR[15] & WR15_STATUS_FIFO) {
        if (sdlc_.statusCount == 10) sdlc_.statusOverrun = true;
        else {
            if (sdlc_.rxOverrun) status |= RR1_RX_OVERRUN;
            const unsigned tail = (sdlc_.statusHead + sdlc_.statusCount) % 10;
            sdlc_.status[tail] = (uint32_t(status) << 16) | (sdlc_.rxCount & 0x3fff);
            ++sdlc_.statusCount;
        }
    }
    sdlc_.rxCount = 0;
    sdlc_.rxOverrun = false;
}

void Scc::advanceSdlcRx() {
    if (!sdlcRxPending() || !receiveAllowed(0)) return;
    auto& ch = chn_[0];
    const uint16_t symbol = sdlc_.rxBytes[sdlc_.rxOffset++];
    if (symbol == kRxFlag) {
        updateRR0Clear(0, RR0_SYNC_HUNT | RR0_BREAK_ABORT);
        updateRR0(0);
        updateIRQ();
    } else if ((symbol & 0xff00) == kRxAbort) {
        // [B] UM0109 pp.58,125,127 : sept « 1 » déclenchent Abort/Hunt,
        // le premier zéro termine Abort et seul un drapeau quitte Hunt.
        updateRR0Set(0, RR0_SYNC_HUNT | RR0_BREAK_ABORT);
        hunt_[0] = true;
        updateRR0(0);
        if (symbol & kAbortEnds) {
            updateRR0Clear(0, RR0_BREAK_ABORT);
            updateRR0(0);
        }
        if (externalSync(0)) {
            // [B] WR4 p.151 : seule la broche relance la réception. Les trames déjà en file
            // ont été présentées avant le prochain front, leurs drapeaux ne suffisent pas.
            sdlc_.rxBytes.resize(sdlc_.rxOffset);
        } else if (symbol & kAbortFollowedByFlag) {
            updateRR0Clear(0, RR0_SYNC_HUNT);
            updateRR0(0);
        }
        if (symbol & kAbortCount) finishSdlcRxCount(ch.RR[1] & (0x0e | RR1_CRC_FRAMING));
        updateIRQ();
    } else {
        const uint8_t status = uint8_t(symbol >> 8);
        ++sdlc_.rxCount;
        sdlc_.rxOverrun |= ch.rxFifoCount == 3;
        if (status & RR1_EOF_SDLC) {
            const uint8_t residue = kSdlcResidue[(status >> 1) & 7] << 1;
            ch.RR[1] = uint8_t((ch.RR[1] & ~0x0e) | residue);
            finishSdlcRxCount(residue | (status & RR1_CRC_FRAMING));
        }
        deliverByte(0, uint8_t(symbol), -1, status & ~0x0e);
    }
    if (!sdlcRxPending()) {
        sdlc_.rxOffset = 0;
        sdlc_.rxBytes.clear();
    }
}

void Scc::sdlcDpllCommand(uint8_t command) {
    // [B] UM0109 pp.170-171, WR14 D7-D5.
    switch (command) {
    case 1: sdlc_.dpllEnabled = true; break;
    case 2: case 3: sdlc_.dpllEnabled = false; break;
    case 4: sdlc_.dpllBrg = true; break;
    case 5: sdlc_.dpllBrg = false; break;
    case 6: sdlc_.dpllFm = true; break;
    case 7: sdlc_.dpllFm = false; break;
    default: break;
    }
}

void Scc::serializeSdlc(StateArchive& ar) {
    ar.vec(sdlc_.txBits); ar.podVec(sdlc_.rxBytes); ar(sdlc_.rxOffset);
    ar(sdlc_.txCrc); ar(sdlc_.rxCount); ar.arr(sdlc_.status);
    ar(sdlc_.statusHead); ar(sdlc_.statusCount); ar(sdlc_.statusRead);
    ar(sdlc_.statusOverrun); ar(sdlc_.rxOverrun); ar(sdlc_.txOverrun);
    ar(sdlc_.dpllEnabled); ar(sdlc_.dpllBrg); ar(sdlc_.dpllFm);
    if (ar.loading()) {
        ar.check(sdlc_.txBits.size() <= (kSdlcMaxBytes - 2) * 8 &&
                 std::all_of(sdlc_.txBits.begin(), sdlc_.txBits.end(), [](uint8_t bit) { return bit <= 1; }) &&
                 sdlc_.rxBytes.size() <= 2 * kSdlcMaxBytes && sdlc_.rxOffset <= sdlc_.rxBytes.size() &&
                 sdlc_.rxCount <= kSdlcMaxBytes && sdlc_.statusHead < 10 && sdlc_.statusCount <= 10,
                 "SCC SDLC state");
    }
}

void Scc::processTX(int c) {
    Chn& ch = chn_[c];
    if (ch.WR[5] & WR5_SEND_BREAK) return;
    if ((ch.RR[0] & RR0_TX_BUFFER_EMPTY) && !ch.tsrFull) return;   // underrun
    if (ch.tsrFull && (ch.txActive || transmitAllowed(c))) {
        if (!ch.txInterrupted) {
            if (sdlcMode(c)) sendSdlcByte();
            else serialWriteByte(c, ch.tsr);
        }
        ch.txInterrupted = false; ch.txRemaining = 0;
        ch.tsrFull = false; ch.txActive = false;
        // [B] UM0109 RR1 D0 p.180 : All Sent suit la fin de trame en asynchrone ; il se lit
        //    toujours à 1 en synchrone et SDLC (forcé à la lecture, cf. read8).
        ch.RR[1] |= RR1_ALL_SENT;
    }
    if (charSync(c) && !ch.tsrFull && fillUnfinished(c)) loadSyncFill(c);
    if ((ch.RR[0] & RR0_TX_BUFFER_EMPTY) == 0 && transmitAllowed(c) && !ch.tsrFull)
        copyTdrTsr(c, ch.WR[8]);
    if (charSync(c) && !ch.tsrFull) {
        if (sched_ && transmitAllowed(c)) loadSyncFill(c);
        else sync_[c].tx = TX_IDLE;
    }
    if (!(ch.RR[0] & RR0_TX_BUFFER_EMPTY)) ch.RR[1] &= ~RR1_ALL_SENT;
    if (sdlcMode(c) && !ch.tsrFull && (ch.rr0NoLatch & RR0_TX_BUFFER_EMPTY))
        finishSdlcFrame(false);
    updateRts(c);
    updateRR3(c); updateIRQ();
}

// [B] UM0109 p.45 : lire la donnée dépile données et erreurs ensemble ; RR1 D5 p.179 : seul
// le caractère écrasé porte l'overrun, latché à sa lecture.
// [D] L'overrun remplace le dernier emplacement, en conservant les deux plus anciens : le
// manuel ne nomme pas l'emplacement, et le registre à décalage en attente n'est pas modélisé.
// Vient de MAME z80scc.cpp:2674-2684 @ ce391499d37d (receive_data). Tranché par : un overrun provoqué sur un 85C30.
void Scc::refreshRx(int c) {
    auto& ch = chn_[c];
    // [B] UM0109 RR1 p.178-179 : framing/EOF suivent le caractère ; parité et overrun collent.
    ch.RR[1] &= ~(RR1_CRC_FRAMING | RR1_EOF_SDLC);
    if (ch.rxFifoCount) {
        ch.RR[8] = ch.rxFifo[ch.rxFifoHead];
        ch.RR[1] |= ch.rxErrors[ch.rxFifoHead];
        updateRR0Set(c, RR0_RX_CHAR_AVAIL);
    } else updateRR0Clear(c, RR0_RX_CHAR_AVAIL);
    updateRR3(c); updateIRQ();
}
void Scc::popRx(int c) {
    auto& ch = chn_[c];
    if (ch.rxFifoCount) {
        // [B] UM0109 p.47/p.142 : l'IP du premier caractère disparaît aussi
        // quand Error Reset retire ce caractère avant sa lecture.
        ch.rxFirstPending = false;
        ch.rxFifoHead = (ch.rxFifoHead + 1) % 3; --ch.rxFifoCount;
    }
}
// [B] UM0109 WR3 D1 p.149-150 : comparer WR6 à l'octet prêt pour la FIFO, même en asynchrone (avertissement explicite du
// manuel). SDLC réemploie ce bit pour l'adresse ; en Bisync 12 bits (WR10 D0 p.165), il est ignoré.
bool Scc::syncInhibited(int c, uint8_t b) const {
    const auto& ch = chn_[c];
    if (!(ch.WR[3] & WR3_SYNC_LOAD_INHIBIT) || b != ch.WR[6]) return false;
    return (ch.WR[4] & 0x0c) || (charSync(c) && !(bisync(c) && (ch.WR[10] & 1)));
}
void Scc::deliverByte(int c, uint8_t b, int parity, uint8_t errors) {
    auto& ch = chn_[c];
    if (!receiveAllowed(c)) return;
    // [B] UM0109 WR3 p.148 : en asynchrone, les bits RR8
    // inutilisés valent 1. Appliquer le format à l'entrée de la FIFO : une
    // reprogrammation ultérieure de WR3 ne modifie pas les octets déjà reçus.
    // En synchrone/SDLC, les huit bits de la tranche série sont conservés.
    if (ch.WR[4] & 0x0c) {
        unsigned used = ch.rxBits;
        // [B] UM0109 WR4 D0 p.152 : le bit de parité reçu est transmis au CPU
        // pour RX court. receiveByte ne fournit aucun bit physique : conserver
        // sa convention d'octet hôte, sans supposer une parité valide.
        if (used < 8 && (ch.WR[4] & WR4_PARITY_ENABLE) && parity >= 0) {
            b = uint8_t((b & ((1u << used)-1)) | (unsigned(parity) << used));
            ++used;
        }
        b |= uint8_t(0xffu << used);
    }
    if (syncInhibited(c, b)) return;
    if (ch.rxFifoCount == 3) {
        const int newest = (ch.rxFifoHead + 2) % 3;
        ch.rxFifo[newest] = b; ch.rxErrors[newest] = uint8_t((sdlcMode(c) ? 0 : ch.rxErrors[newest]) | errors | RR1_RX_OVERRUN);
    } else {
        const int tail = (ch.rxFifoHead + ch.rxFifoCount) % 3;
        ch.rxFifo[tail] = b; ch.rxErrors[tail] = errors; ++ch.rxFifoCount;
    }
    // [B] UM0109 p.47 : en mode First, le premier caractère reçu ou déjà stocké pose l'IP.
    if (ch.rxFirstArmed && ((ch.WR[1] >> 3) & 3) == 1) {
        ch.rxFirstPending = true; ch.rxFirstArmed = false;
    }
    refreshRx(c);
}

// [D] Hatari scc.c:2139-2173 @ f0736b24 — cadence caractère, SCC_Start_InterruptHandler_TX_RX.
// Les horloges TX et RX sont indépendantes ; DPLL reste hors périmètre.
int Scc::lineBits(int c, bool tx) const {
    const auto& ch = chn_[c];
    if (charSync(c)) {
        if (!tx) return 8;                       // un octet de l'hôte (cf. receiveLine)
        if (ch.tsrFull) return ch.tsrBits + (ch.tsrParity < 2);
    }
    return (tx ? (ch.tsrFull ? ch.tsrBits : ch.txBits) : ch.rxBits) + ch.parityBits;
}
int64_t Scc::serialPeriod(int c, bool tx, bool advance) {
    auto& ch = chn_[c];
    // [B] UM0109 WR4 p.150-152 : multiplicateurs d'horloge ; stops 1, 1½ et 2 (en demi-bits).
    static constexpr int mults[] = {1,16,32,64};
    static constexpr int stops2[] = {0,2,3,4};
    // [B] UM0109 WR4 D7-D6 p.150 : le mode 1X est forcé en synchrone.
    // [B] UM0109 WR4 p.150-151 : en External Sync, D7-D6 ne choisissent plus un multiplicateur
    //    mais une variante de synchronisation (/SYNC seul, /SYNC ou WR7, SDLC), et doivent valoir
    //    00 en mode caractère (p.84). [B] Am85C30 Technical Manual (07513D, 1992), WR4 bits 7-6 : 00 et 01,
    //    /SYNC seul ; 10, /SYNC ou WR7 ; 11, SDLC. Horloge gardée en 1X, le mode que les deux manuels donnent au
    //    synchrone. Variantes : cf. syncMatch et sdlcMode.
    const int mult = (ch.WR[4] & 12) ? mults[ch.WR[4] >> 6] : 1;
    const int selector = (ch.WR[11] >> (tx ? 3 : 5)) & 3;
    const bool dpll = selector == 3 && sdlcMode(c) && sdlc_.dpllEnabled;
    const int source = dpll ? (sdlc_.dpllBrg ? 2 : 0) : selector;
    const int selectedStops = (ch.WR[4] >> 2) & 3;
    // [B] UM0109 p.93/p.151 : WR4 ne sélectionne que les stops émis ;
    // le récepteur vérifie un seul stop, quel que soit ce sélecteur TX.
    // [B] UM0109 WR4 D3-D2 p.151-152 : start et stops n'existent qu'en asynchrone.
    const int halfBits = !selectedStops ? 2 * lineBits(c, tx)
        : 2 * (lineBits(c, tx) + 1) + ((!tx && selectedStops) ? 2 : stops2[selectedStops]);
    if (source == 3 || (source == 2 && !(ch.WR[14] & 1))) return 0;
    // [B] UM0109 WR11 p.165-167, WR14 D1 p.172 : sélecteurs d'horloge.
    // [B] Mega STE, schéma rév. 2 (sha256 db281030…) f. 10 et 3 : /RTxC = 3,672 MHz, /TRxCB =
    //     BCLK 2,4576 MHz ; f. 9 et 10 : /TRxCA = LCLK, horloge du LAN (cf. Scc.hpp, trxcClock).
    // Falcon030 : [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 10 (p. PDF 164) : TRxCB (br. 30)
    //     ← BCLKA inversé par U25 (br. 11 → 10) ; f. 3 (p. 157) : BCLKA = XTAL2 du MFP, quartz
    //     Y1 2,4576 MHz. TRxCA (br. 15) : rappel R40 4,7 k au +5 V, ligne vers le récepteur
    //     RS-422 U16 DS34F86 (br. 14 → 13), depuis la br. 2 « SYNC1 » du connecteur LAN J3
    //     « SCC CON. » : horloge externe du LAN, pas BCLK.
    // /TRxCA n'a donc pas d'horloge sans appareil LAN, sur aucune machine : rien ne part ni
    //     n'arrive sur la voie A cadencée par elle. Écart voulu avec [D] Hatari scc.c:42, 60 et
    //     1001-1006 @ f0736b24, qui la replie sur BCLK (« TODO : use SYNCA »).
    // TT : /RTxCB = TCCLK (Timer C du MFP-TT), /TRxCB = BCLK : cf.
    //     Scc.hpp, rtxcClock et trxcClock. [F] TCCLK est pris comme une horloge de fréquence
    //     moyenne, sans la phase des passages à zéro du Timer C ; tranché par : un caractère
    //     émis sur /RTxCB juste après une écriture de TCDR, sur un vrai TT.
    const PinClock clk = source == 2 ? ((ch.WR[14] & 2) ? PinClock{uint32_t(pclkHz()), 1} : rtxcClock(c))
                                     : (source == 0 ? rtxcClock(c) : trxcClock(c));
    if (!clk.div) return 0;
    const int64_t freq = clk.hz;
    // [B] UM0109 WR12/13 p.168 : BRG = source / [2*(TC+2)].
    int64_t divider = int64_t(clk.div) * (source == 2 ? 2 * (((int(ch.WR[13]) << 8) | ch.WR[12]) + 2) : 1);
    // [B] UM0109 pp.169–171 : cadence nominale de récupération FM/NRZI.
    // [F] Aucun asservissement à un front analogique à cette frontière de trame.
    if (dpll) divider *= sdlc_.dpllFm ? 16 : 32;
    {
        const uint32_t divisor = uint32_t(2 * freq);
        const uint32_t previous = ch.serialDivisor[tx] == divisor ? ch.serialFraction[tx] : 0;
        // Produit sur 128 bits : avec /RTxCB = TCCLK lent du TT (diviseur du Timer C jusqu'à
        // 102 400) il dépasse 2^63, et le débordement signé raccourcissait le caractère
        // (comportement indéfini). Le quotient, lui, tient en 64 bits : il est borné pour
        // rester une échéance acceptable.
        const __uint128_t total = __uint128_t(uint64_t(neost::pacing::cpuHzInt())) * uint64_t(mult)
                                  * uint64_t(halfBits) * uint64_t(divider) + previous;
        const uint32_t fraction = uint32_t(total % divisor);
        const __uint128_t quotient = total / divisor;
        constexpr int64_t kMaxPeriod = int64_t(1) << 46;      // cf. la borne de Scc::serialize
        // Échéances ceil(cumul) : ne jamais finir avant le dernier bit. La
        // différence des deux plafonds reste exacte lorsque le reste revient à 0.
        const int64_t delta = (quotient > __uint128_t(kMaxPeriod) ? kMaxPeriod : int64_t(quotient))
                              + (fraction != 0) - (previous != 0);
        if (advance) { ch.serialFraction[tx] = fraction; ch.serialDivisor[tx] = divisor; }
        return std::max<int64_t>(1, delta);
    }
}

// [B] UM0109 WR3 D5 p.149, WR14 D4-D3 p.171-172 : qualifier les enables logiciels avec les broches réelles,
// jamais avec RR0 qui peut être verrouillé par une interruption External/Status.
bool Scc::receiveAllowed(int c) const {
    const auto& ch = chn_[c];
    return (ch.WR[3] & WR3_RX_ENABLE) && (!(ch.WR[3] & WR3_AUTO_ENABLES)
        || getDCD(c) || (ch.WR[14] & 0x10));
}
// Transport borné de caractères hôtes connus : pas de parité ni de bits
// reconstruits. L'écho est daté au stop RX abstrait, jamais par l'horloge TX.
bool Scc::localLoopbackOnly(int c) const {
    return (chn_[c].WR[14] & 0x18) == 0x10;
}
bool Scc::echoByteAllowed(int c) const {
    const auto& ch = chn_[c];
    return (ch.WR[14] & 8) && ch.rxBits == 8 && !(ch.WR[4] & WR4_PARITY_ENABLE)
        && (ch.WR[4] & 0x0c);
}
void Scc::startRxFrame(int c) {
    auto& ch = chn_[c];
    ch.rxEchoStarted = (ch.WR[14] & 8) != 0;
    ch.rxEchoEligible = echoByteAllowed(c);
    ch.rxReceiveEligible = receiveAllowed(c);
}
bool Scc::transmitAllowed(int c) const {
    const auto& ch = chn_[c];
    return (ch.WR[5] & WR5_TX_ENABLE) && (!(ch.WR[3] & WR3_AUTO_ENABLES)
        || getCTS(c) || (ch.WR[14] & 0x18));
}
// [B] UM0109 p.95 / p.154 : en asynchrone Auto Enables, attendre le dernier
// stop, TDR compris. La prise CTS doit suivre cette sortie, jamais WR5 directement.
void Scc::updateRts(int c) {
    auto& ch = chn_[c];
    const bool delayed = (ch.WR[3] & WR3_AUTO_ENABLES) && (ch.WR[4] & 0x0c);
    const bool busy = ch.tsrFull || !(ch.rr0NoLatch & RR0_TX_BUFFER_EMPTY);
    const bool asserted = (ch.WR[5] & WR5_RTS) || (delayed && busy && ch.rtsAsserted);
    if (asserted == ch.rtsAsserted) return;
    ch.rtsAsserted = asserted;
    updateRR0(c); updateIRQ();
}
void Scc::updateSerial(int c) {
    auto& ch = chn_[c];
    // [B] UM0109 WR5 D4 p.153 : BREAK force TxD à 0 au prochain coup d'horloge ; à sa fin,
    // TxD reprend le contenu du TSR.
    // [D] Que le TSR soit suspendu sans consommer de donnée vient de MAME z80scc.cpp:1203-1208
    // @ ce391499d37d (tra_callback) ; le manuel ne le dit pas. Tranché par : un BREAK en cours de caractère sur un 85C30.
    // Notre tranche au caractère
    // conserve les cycles restants, sans phase sous-bit ni erreurs RX inventées.
    // Un caractère coupé ne peut pas être livré comme un octet intact.
    if ((ch.WR[5] & WR5_SEND_BREAK) && sched_ && ch.txActive) {
        const int64_t remaining = sched_->rawCyclesUntil(serialSource(c, true));
        if (remaining > 0) {
            ch.txRemaining = remaining; ch.txInterrupted = true;
            sched_->cancel(serialSource(c, true));
        }
    }
    // [B] UM0109 p.109 (mode caractères ; même phrase p.125 en SDLC) : /DCD inactif arrête le
    // récepteur et perd le caractère en cours, pas la FIFO. Le chapitre async p.97 dit
    // seulement que le récepteur est coupé : la perte en async est une extrapolation.
    if (!receiveAllowed(c) && sched_ && ch.rxCount &&
        sched_->cyclesUntil(serialSource(c, false)) >= 0) {
        if (ch.rxEchoStarted) ch.rxReceiveEligible = false;
        else { ch.rxHead = (ch.rxHead + 1) & 255; --ch.rxCount; }
    }
    if (!ch.tsrFull && !(ch.rr0NoLatch & RR0_TX_BUFFER_EMPTY) && transmitAllowed(c) && !(ch.WR[5] & WR5_SEND_BREAK))
        copyTdrTsr(c, ch.WR[8]);
    // [B] UM0109 p.102 : l'émetteur validé envoie les caractères de synchronisation.
    if (sched_ && charSync(c) && !ch.tsrFull && transmitAllowed(c) && !(ch.WR[5] & WR5_SEND_BREAK) && serialPeriod(c, true))
        loadSyncFill(c);
    if (!sched_) return;
    for (bool tx : {true, false}) {
        const auto source = serialSource(c, tx);
        // [B] UM0109 WR5 D3 p.153 : TX Enable bas termine la trame déjà partie.
        // [B] /CTS retiré en cours d'octet : « the SCC will still complete the byte transfer » (AMD
        // Am85C30, 07513D, 1992, WR3 D5, p. 6-10) ; il ne retient que le caractère suivant dans le TDR.
        const bool pending = tx ? ch.tsrFull && !(ch.WR[5] & WR5_SEND_BREAK) && (ch.txActive || transmitAllowed(c))
                                : (sdlcMode(c) ? sdlcRxPending() && receiveAllowed(c)
                                    : ch.rxCount && (receiveAllowed(c) || (ch.WR[14] & 8) || ch.rxEchoStarted));
        const int64_t period = serialPeriod(c, tx);
        if (!pending || !period) sched_->cancel(source);
        else if (sched_->cyclesUntil(source) < 0) {
            // Un nouveau flux repart du cycle LIVE ; une reprise BREAK garde
            // la fraction déjà consommée pour le caractère suspendu.
            if (!(tx && ch.txActive)) ch.serialFraction[tx] = ch.serialDivisor[tx] = 0;
            const int64_t nextPeriod = tx && ch.txRemaining ? ch.txRemaining : serialPeriod(c, tx, true);
            sched_->schedule(source, sched_->liveNow() + nextPeriod);
            if (tx) ch.txRemaining = 0;
            if (tx) ch.txActive = true;
            // Une reprise d'horloge n'est pas un nouveau caractère : conserver
            // l'invalidation d'un écho interrompu. Le prochain pop/start dans
            // onSerialEvent capturera une nouvelle éligibilité.
            else if (!sdlcMode(c) && !ch.rxEchoStarted) startRxFrame(c);
        }
    }
}

void Scc::onSerialEvent(int c, bool tx) {
    if (c < 0 || c > 1 || !sched_) return;
    if (tx) processTX(c);
    else if (sdlcMode(c)) advanceSdlcRx();
    else {
        auto& ch = chn_[c];
        if (ch.rxCount) {
            const uint8_t b = ch.rxQueue[ch.rxHead];
            ch.rxHead = (ch.rxHead + 1) & 255; --ch.rxCount;
            // [B] UM0109 p.69 : RxD→TxD est relié directement, sans enables ni TSR.
            // Une reconfiguration en cours de trame supprime cet octet écho :
            // le modèle n'invente pas un caractère intact à partir de fragments.
            if (ch.rxEchoStarted && ch.rxEchoEligible && sink_ && !extLoopback_) sink_(c, b);
            if (ch.rxReceiveEligible && !localLoopbackOnly(c)) receiveLine(c, b);
        }
        ch.rxEchoStarted = ch.rxEchoEligible = ch.rxReceiveEligible = false;
    }
    const int64_t period = serialPeriod(c, tx);
    auto& ch = chn_[c];
    const bool pending = tx ? ch.tsrFull && !(ch.WR[5] & WR5_SEND_BREAK)
                                && (transmitAllowed(c) || (charSync(c) && sync_[c].tx > TX_DATA))
                            : (sdlcMode(c) ? sdlcRxPending() && receiveAllowed(c)
                                : ch.rxCount && (receiveAllowed(c) || (ch.WR[14] & 8)));
    if (pending && period) {
        const auto due = sched_->firingDue();
        sched_->schedule(serialSource(c, tx), (due >= 0 ? due : sched_->liveNow()) + serialPeriod(c, tx, true));
        if (tx) ch.txActive = true;
        else if (!sdlcMode(c)) startRxFrame(c);
    }
    if (c == 0 && dmaRequestSink_) dmaRequestSink_();
}

void Scc::receiveByte(int c, uint8_t b) {
    if (c < 0 || c > 1 || sdlcMode(c) || localLoopbackOnly(c)
        || (!receiveAllowed(c) && !(chn_[c].WR[14] & 8))) return;
    if (!sched_) {
        if (echoByteAllowed(c) && sink_ && !extLoopback_) sink_(c, b);
        receiveLine(c, b);
        if (c == 0 && dmaRequestSink_) dmaRequestSink_();
        return;
    }
    auto& ch = chn_[c];
    if (ch.rxCount == 256) return;
    ch.rxQueue[(ch.rxHead + ch.rxCount) & 255] = b; ++ch.rxCount;
    updateSerial(c);
}

bool Scc::dmaRequestA(bool transmit) const {
    const auto& ch = chn_[0];
    // [B] Zilog UM010902-0609 p.63, 67–68 : /W//REQ, WR1 D7..D5 = 110 (TX)
    // ou 111 (RX). Un RX spécial verrouillé inhibe les requêtes.
    if ((ch.WR[1] & 0xE0) != (transmit ? 0xC0 : 0xE0)) return false;
    return transmit ? (ch.RR[0] & RR0_TX_BUFFER_EMPTY) != 0 && !sendingCrc(0)
                    : ch.rxFifoCount && !ch.rxLocked;
}

uint8_t Scc::readDataReg(int c) {
    auto& ch = chn_[c];
    const uint8_t value = ch.RR[8];
    if (!ch.rxFifoCount) return value;
    const int mode = (ch.WR[1] >> 3) & 3;
    const uint8_t mask = specialMask(c);
    ch.rxFirstPending = false;
    if ((mode == 1 || mode == 3) && (ch.rxErrors[ch.rxFifoHead] & mask)) ch.rxLocked = true;
    else popRx(c);
    refreshRx(c);
    return value;
}

void Scc::writeDataReg(int c, uint8_t v) {
    chn_[c].WR[8] = v;
    chn_[c].txIpLatched = false;   // [B] UM0109 p.50 : écrire la donnée efface TxIP
    if ((!((chn_[c].WR[3] & WR3_AUTO_ENABLES)) || transmitAllowed(c)) &&
        !chn_[c].tsrFull) copyTdrTsr(c, v);
    else {
        chn_[c].RR[1] &= ~RR1_ALL_SENT;
        updateRR0Clear(c, RR0_TX_BUFFER_EMPTY);
        intSourcesClear(c, INT_TX_BUFFER_EMPTY);
    }
    updateRR3(c); updateIRQ();
    if (sched_) updateSerial(c);
    else processTX(c); // Puce isolée sans ordonnanceur : compatibilité du banc.

}

// -----------------------------------------------------------------------------
//  Lecture / écriture d'un registre de contrôle
// -----------------------------------------------------------------------------
uint8_t Scc::readControl(int c) {
    uint8_t value = 0;
    uint8_t reg = activeReg_;
    // [B] UM0109 p.157–158 : WR7' D6 active cinq images de WR.
    // [B] UM0109 WR15 D0 p.174 : il ne sélectionne que la destination des écritures WR7 ; les
    // fonctions WR7' restent actives jusqu'à désactivation ou reset.
    if (chn_[c].WR7p & 0x40) {
        switch (reg) {
        case 4: return chn_[c].WR[4];
        case 5: return chn_[c].WR[5];
        case 9: return chn_[c].WR[3];
        case 11: return chn_[c].WR[10];
        case 14: return chn_[c].WR7p;
        default: break;
        }
    }
    // [B] UM0109 table Z85X30 p.144-145, RR6/RR7 p.182 : RR6B/RR7B sont les images RR2B/RR3B,
    // sélectionnées par WR15B (idem A).
    // [D] Hatari scc.c:1574,1581 @ f0736b24 — teste et lit ici A seul : le manuel prime.
    // [D] Le soft IACK (WR9 bit5) à la lecture de l'image RR6 : le manuel ne cite que RR2 (p.160).
    // Vient de MAME z80scc.cpp:1702-1706, 1527-1530 @ ce391499d37d (scc_register_read replie RR6 sur
    // do_sccreg_rr2 hors FIFO d'état). Tranché par : RR6 lu sur un 85C30, WR9 D5=1.
    if ((reg == 6 || reg == 7) && !(chn_[c].WR[15] & WR15_STATUS_FIFO)) reg -= 4;
    switch (reg) {
    // [B] UM0109 p.144-145, p.182-187 : RR4/5/9/11/14 sont les images de RR0/1/13/15/10.
    case 0: case 4:
        updateRR0(c); value = chn_[c].RR[0];
        if (sendingCrc(c)) value &= ~RR0_TX_BUFFER_EMPTY;
        break;
    case 1: case 5:
        // [B] UM0109 RR1 D0 p.180 : « This bit is always set in synchronous and SDLC modes » ;
        // WR4 D3-D2 = 00 sélectionne ces modes (p.150). Le suivi interne reste celui de l'asynchrone.
        value = chn_[c].RR[1] | ((chn_[c].WR[4] & 0x0C) == 0 ? RR1_ALL_SENT : 0);
        if (sdlcMode(c) && sdlc_.statusCount && (chn_[c].WR[15] & WR15_STATUS_FIFO)) {
            constexpr uint8_t stored = 0x0e | RR1_RX_OVERRUN | RR1_CRC_FRAMING;
            value = uint8_t((value & ~stored) | RR1_EOF_SDLC | (sdlc_.status[sdlc_.statusHead] >> 16));
            if (sdlc_.statusRead) {
                sdlc_.statusHead = (sdlc_.statusHead + 1) % 10;
                --sdlc_.statusCount;
                sdlc_.statusRead = false;
            }
        }
        break;
    case 2:
        updateRR2();
        if (chn_[0].WR[9] & WR9_SOFT_INTACK) doIACK(true);
        value = chn_[c].RR[2];
        break;
    case 3: value = c ? 0 : chn_[0].RR[3]; break;   // [B] UM0109 RR3 p.181 : tout à 0 sur B.
    case 6: case 7:
        value = chn_[c].RR[reg];
        if (sdlcMode(c) && (chn_[c].WR[15] & WR15_STATUS_FIFO)) {
            const uint32_t entry = sdlc_.statusCount ? sdlc_.status[sdlc_.statusHead] : 0;
            value = uint8_t(entry);
            if (reg == 7) {
                sdlc_.statusRead = sdlc_.statusCount != 0;
                value = uint8_t(((entry >> 8) & 0x3f) | (sdlc_.statusRead ? 0x40 : 0)
                                | (sdlc_.statusOverrun ? 0x80 : 0));
            }
        }
        break;
    case 8: value = readDataReg(c); break;
    case 10: case 14: value = chn_[c].RR[10]; break;
    case 12: value = chn_[c].WR[12]; break;
    case 13: case 9: value = chn_[c].WR[13]; break;
    // [B] UM0109 RR15 p.187 : D0 et D2 lus à 0, sans toucher WR15. En SDLC CMOS,
    // p.129 : D2 relit l’activation de la FIFO de statuts. Lecture SANS effet de bord :
    // « &= » effaçait pour de bon WR15 bit0 (accès WR7') et bit2 (FIFO de statut) à chaque lecture.
    case 15: case 11:
        value = chn_[c].WR[15] & (sdlcMode(c) ? 0xfe : 0xfa);
        break;
    default: value = 0; break;
    }
    return value;
}

void Scc::writeControl(int c, uint8_t value) {
    Chn& ch = chn_[c];
    if (activeReg_ == 0) {
        // [B] UM0109 WR0 p.139-142 : CRC reset, commande et sélection de registre
        // sont trois champs indépendants. RR0 D6 p.175 décrit explicitement le
        // reset EOM même en asynchrone (commande erronée mais effective).
        // [B] UM0109 WR0 p.141 : transmetteur coupé, cette commande ne remet pas le latch à zéro.
        if ((value & 0xc0) == 0xc0 && (chn_[c].WR[5] & WR5_TX_ENABLE)) {
            updateRR0Clear(c, RR0_TX_UNDERRUN_EOM);
            updateRR0(c); updateIRQ();
        }
        if (sdlcMode(c) && (value & 0xc0) == 0x80)
            sdlc_.txCrc = (ch.WR[10] & WR10_CRC_ONES) ? 0xffff : 0;
        const uint16_t preset = (ch.WR[10] & WR10_CRC_ONES) ? 0xffff : 0;
        if (charSync(c) && (value & 0xc0) == 0x40) sync_[c].rxCrc = preset;
        if (charSync(c) && (value & 0xc0) == 0x80) sync_[c].txCrc = preset;
        const uint8_t command = (value >> 3) & 7;
        // [B] UM0109 WR0 p.142, RR0 D6 p.175 : Send Abort (011) vide le tampon TX et remet Underrun/EOM à 1.
        if (command == 3) {
            if (sdlcMode(c)) {
                finishSdlcFrame(true);
                ch.tsrFull = ch.txActive = ch.txInterrupted = false;
                ch.txRemaining = 0;
                if (sched_) sched_->cancel(serialSource(c, true));
            }
            updateRR0Set(c, RR0_TX_BUFFER_EMPTY | RR0_TX_UNDERRUN_EOM);
            updateRR0(c); updateIRQ();
        }
        {

            // [B] UM0109 WR0 p.141-142 : Reset Ext/Status, Reset Tx IP, Next Rx, Error Reset,
            // Reset Highest IUS, dans l'ordre de cette chaîne.
            if (command == WR0_CMD_RESET_EXT_STATUS) {
                updateRR3Bit(false, c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
                updateRR0LatchOff(c);
                updateRR3(c);
                updateIRQ();
            } else if (command == WR0_CMD_RESET_TX_IP) {
                ch.txIpLatched = false;
                chn_[0].RR[3] &= ~(c ? RR3_TX_IP_B : RR3_TX_IP_A);
                updateIRQ();
            } else if (command == 4) { // Enable Rx Interrupt on Next Character
                ch.rxFirstArmed = !ch.rxFifoCount;
                ch.rxFirstPending = ch.rxFifoCount != 0;
                updateRR3(c); updateIRQ();
            } else if (command == WR0_CMD_ERROR_RESET) {
                const int mode = (ch.WR[1] >> 3) & 3;
                const uint8_t mask = specialMask(c);
                // [B] UM0109 WR0 p.142 : même avant lecture, l'erreur du caractère de
                // sortie entraîne sa perte. RR1 est collant : consulter le slot.
                const bool discard = ch.rxFifoCount && (mode == 1 || mode == 3) &&
                    (ch.rxErrors[ch.rxFifoHead] & mask);
                if (ch.rxFifoCount) ch.rxErrors[ch.rxFifoHead] = 0;
                if (discard) popRx(c);
                ch.rxLocked = false;
                ch.RR[1] &= ~(RR1_PARITY_ERROR | RR1_RX_OVERRUN | RR1_CRC_FRAMING);
                intSourcesClear(c, INT_RX_PARITY | INT_RX_OVERRUN | INT_RX_FRAMING);
                refreshRx(c);
            } else if (command == WR0_CMD_RESET_HIGHEST_IUS) {
                for (int i = 5; i >= 0; --i) if (ius_ & (1 << i)) { ius_ &= ~(1 << i); break; }
                updateIRQ();
            }
        }
        // [B] UM0109 WR0 p.141 : TX coupé, Reset EOM ne change pas le verrou interne.
        // L'image External/Status capture pourtant D6 à zéro, même si ce WR0 vient
        // de libérer l'image précédente par Reset External/Status.
        if ((value & 0xc0) == 0xc0 && !(ch.WR[5] & WR5_TX_ENABLE) &&
            (ch.WR[15] & WR15_TX_UNDERRUN_IE) && (!ch.rr0Latched || command == WR0_CMD_RESET_EXT_STATUS)) {
            ch.RR[0] &= ~RR0_TX_UNDERRUN_EOM;
            ch.rr0Latched = true;
            if (ch.WR[1] & WR1_EXT_INT_ENABLE)
                updateRR3Bit(true, c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
            updateIRQ();
        }
        // [B] UM0109 WR0 p.141, p.30 : Point High ajoute 8 ; un seul jeu de bits de pointeur.
        activeReg_ = (value & 7) | (command == 1 ? 8 : 0);
        return;
    }

    // Le MMIO peut arriver après l'échéance LIVE, avant son dispatch. Ce
    // caractère est déjà fini : le livrer avec l'ancien WR5 avant BREAK.
    if (activeReg_ == 5 && (value & WR5_SEND_BREAK) && !(ch.WR[5] & WR5_SEND_BREAK)
        && sched_ && ch.txActive) {
        const auto source = serialSource(c, true);
        for (;;) {
            const int64_t remaining = sched_->rawCyclesUntil(source);
            if (remaining == INT64_MIN || remaining > 0) break;
            const int64_t deadline = sched_->liveNow() + remaining;
            sched_->cancel(source); processTX(c);
            // Le TDR suivant a commencé à l'ancienne échéance, pas au MMIO.
            // Rattraper également sa fin si elle précède déjà le BREAK.
            const int64_t period = serialPeriod(c, true);
            if (!ch.tsrFull || !transmitAllowed(c) || !period) break;
            sched_->schedule(source, deadline + serialPeriod(c, true, true));
            ch.txActive = true;
        }
    }
    if (sched_ && sched_->cyclesUntil(serialSource(c, false)) >= 0
        && value != ch.WR[activeReg_]) {
        const bool rxFormat = activeReg_ == 3 && ((value ^ ch.WR[3]) & 0xc0);
        const bool txStopsOnly = activeReg_ == 4 && (value & 0x0c) && (ch.WR[4] & 0x0c)
            && !((value ^ ch.WR[4]) & ~0x0c);
        // [B] UM0109 p.166 : WR11 D4..3 agit sur le seul multiplexeur TX.
        // Aucun bit du chemin RX ne change : conserver l'écho déjà engagé.
        const bool txClockOnly = activeReg_ == 11 && !((value ^ ch.WR[11]) & ~0x18);
        // WR12/13 règlent le BRG, pas les entrées RTxC/TRxC directes
        // sélectionnées par le multiplexeur RX ([B] UM0109 p.166–168).
        const bool directRxClock = ((ch.WR[11] >> 5) & 3) < 2;
        const bool brgTimeConstant = activeReg_ == 12 || activeReg_ == 13;
        const bool brgControlOnly = activeReg_ == 14 && !((value ^ ch.WR[14]) & ~0x03);
        const bool rxClockOrMode = (activeReg_ == 4 && !txStopsOnly)
            || (activeReg_ == 11 && !txClockOnly)
            || (brgTimeConstant && !directRxClock)
            || (activeReg_ == 14 && !(brgControlOnly && directRxClock));
        if (rxFormat || rxClockOrMode) ch.rxEchoEligible = false;
        // [B] UM0109 p.69 : le multiplexeur Local Loopback coupe l'entrée RxD externe. Même si
        // l'on revient avant le stop, ce fragment n'est plus un octet intact.
        if (activeReg_ == 14 && (value & 0x18) == 0x10) ch.rxReceiveEligible = false;
    }
    const bool wasSdlc = sdlcMode(c);
    const uint8_t oldWr1 = ch.WR[1], oldWr3 = ch.WR[3], oldWr4 = ch.WR[4], oldWr5 = ch.WR[5], oldWr11 = ch.WR[11];
    // [B] UM0109 WR15 D0 p.174, p.157 : WR7' = Active_Reg==7 et WR15 bit0=1
    if (activeReg_ == 7 && (ch.WR[15] & 1)) ch.WR7p = value;
    else ch.WR[activeReg_] = value;

    switch (activeReg_) {
    case 1:
        // [B] UM0109 p.56-57 : masquer l'IP conserve les latches.
        // [D] Le réarmement rend visible la condition mémorisée, sans nouveau front : déduit du
        // manuel (IP = latches fermés) et de MAME z80scc.cpp:1964-1967 @ ce391499d37d (do_sccreg_wr1). Tranché par :
        // WR1 D0 remis à 1 sous latch fermé sur un 85C30, puis RR3 lu.
        updateRR3Bit((value & WR1_EXT_INT_ENABLE) && ch.rr0Latched,
                     c ? RR3_EXT_IP_B : RR3_EXT_IP_A);
        // [B] UM0109 p.50 : « when transmit interrupts are first enabled, the TxIP will not be set
        // until after the first character is written » — rien n'est retenu d'avant TxIE.
        if (!(oldWr1 & value & WR1_TX_INT_ENABLE)) ch.txIpLatched = false;
        if ((value & 0x18) != (oldWr1 & 0x18)) {
            const int oldMode = (oldWr1 >> 3) & 3, newMode = (value >> 3) & 3;
            // [B] UM0109 p.146 : changer entre First/Special et Special Only
            // n'est ni un Error Reset ni une désactivation des interruptions.
            // Conserver le verrou spécial déjà acquis dans ces deux modes.
            if (!((oldMode == 1 || oldMode == 3) && (newMode == 1 || newMode == 3)))
                ch.rxLocked = false;
            ch.rxFirstArmed = true; ch.rxFirstPending = false;
            if ((value & 0x18) == 8 && ch.rxFifoCount) {
                ch.rxFirstArmed = false; ch.rxFirstPending = true;
            }
        }
        updateRR3(c); updateIRQ(); break;
    case 2: chn_[0].WR[2] = value; break;                 // [B] UM0109 WR2 p.147 : WR2 commun
    case 3: {
        static constexpr uint8_t bits[] = {5,7,6,8};
        ch.rxBits = bits[value >> 6];
        // [B] UM0109 p.103 et WR3 D4 p.149 : le récepteur chasse dès sa validation et à chaque Enter Hunt.
        if ((value & WR3_ENTER_HUNT) || (value & ~oldWr3 & WR3_RX_ENABLE)) {
            enterHunt(c);
            if (charSync(c)) { updateRR0(c); updateIRQ(); }
        }
        if (sdlcMode(c) && ((value & WR3_ENTER_HUNT) || !(value & WR3_RX_ENABLE))) {
            updateRR0Set(c, RR0_SYNC_HUNT);
            sdlc_.rxBytes.clear();
            sdlc_.rxOffset = sdlc_.rxCount = 0;
            sdlc_.rxOverrun = false;
            updateRR0(c);
            updateIRQ();
        }
        updateRts(c); updateSerial(c); break;
    }
    case 4: {
        // [B] UM0109 p.179 : en asynchrone le résidu est forcé à 011.
        if (value & 0x0c) ch.RR[1] = uint8_t((ch.RR[1] & ~0x0e) | 0x06);
        const bool modeChanged = ((oldWr4 ^ value) & 0x3c) || wasSdlc != sdlcMode(c);
        if (modeChanged && (wasSdlc || sdlcMode(c))) {
            sdlc_.txBits.clear();
            sdlc_.txOverrun = false;
            sdlc_.rxBytes.clear();
            sdlc_.rxOffset = sdlc_.rxCount = 0;
            sdlc_.statusHead = sdlc_.statusCount = 0;
            sdlc_.statusRead = sdlc_.statusOverrun = sdlc_.rxOverrun = false;
            if (sched_) sched_->cancel(serialSource(c, false));
            if (sdlcMode(c)) updateRR0Set(c, RR0_SYNC_HUNT);
            else updateRR0Clear(c, RR0_SYNC_HUNT | RR0_BREAK_ABORT);
        }
        ch.parityBits = (value & WR4_PARITY_ENABLE) ? 1 : 0;
        if (modeChanged) {
            // Un autre mode : le récepteur chasse, et un remplissage en cours s'arrête.
            enterHunt(c);
            if (sync_[c].tx > TX_DATA) {
                ch.tsrFull = ch.txActive = ch.txInterrupted = false;
                ch.txRemaining = 0;
                if (sched_) sched_->cancel(serialSource(c, true));
            }
            sync_[c].tx = TX_IDLE; sync_[c].fills = 0;
        }
        // [B] UM0109 p.58, RR0 D6 p.175 : Underrun/EOM à 1 en asynchrone.
        // [D] Hatari scc.c:1816-1817 @ f0736b24 — le repose à l'écriture de WR4.
        if (((value >> 2) & 3) != WR4_STOP_SYNC) updateRR0Set(c, RR0_TX_UNDERRUN_EOM);
        updateBrg(c); updateRts(c); updateSerial(c);
        if (modeChanged) { updateRR0(c); updateIRQ(); }
        break;
    }
    case 5: {
        // [B] UM0109 RR0 D6 p.175 : désactiver le transmetteur réarme EOM.
        const bool disabled = (oldWr5 & WR5_TX_ENABLE) && !(value & WR5_TX_ENABLE);
        if (disabled) updateRR0Set(c, RR0_TX_UNDERRUN_EOM);
        { static constexpr uint8_t bits[] = {5,7,6,8}; ch.txBits = bits[(value >> 5) & 3]; }
        updateRts(c); updateSerial(c);
        // [B] Retour DTR→DCD et, sur B, RTS→CTS et DTR→/SYNC du banc Falcon
        // (Atari 1.21, SCC.S, lignes 358-412). Pour les autres prises, cf. Scc.hpp.
        // [B] UM0109 WR5 D4 p.153 : SEND BREAK (bit4) force TxD à 0. Bouclé (prise externe ou WR14
        // local), RxD le voit et RR0 bit7 (Break/Abort) suit. C'est LE mécanisme de
        // détection des prises du test « I SCC » du diagnostic MegaSTE (le break
        // émis doit revenir). [B] UM0109 p.58 : fin de break = second front ext-status.
        // ⚠ [B] UM0109 p.58, RR0 D7 p.175 : Break suppose un caractère nul avec erreur de framing,
        //    et sa fin laisse un caractère nul dans la FIFO. Ici RR0 D7 suit l'écriture de WR5, sans
        //    délai et sans WR3 Rx Enable (écart non corrigé : le test « I SCC » s'en sert).
        // [B] UM0109 p.58 (RR0 D7) et p.98 (Asynchronous Mode) : « A single null character is left in
        //    the Receive FIFO each time that the break condition is terminated », sans framing error.
        //    Livré ici à la fin du BREAK bouclé, en asynchrone et récepteur validé.
        //    Même p.98 : « if odd parity has been selected, the Parity Error bit is set ».
        // [B] UM0109 pp.58,153,175 : en SDLC NRZ, les zéros de SEND BREAK ne
        // constituent pas les sept « 1 » d'un abandon. Seul le flux reçu pilote
        // Abort. Le modèle par trames ne décode pas les niveaux NRZI ou FM.
        if ((ch.WR[4] & 0x0c) && (extLoopback_ || (ch.WR[14] & 0x10))) {
            if (value & WR5_SEND_BREAK) updateRR0Set(c, RR0_BREAK_ABORT);
            else {
                updateRR0Clear(c, RR0_BREAK_ABORT);
                if (oldWr5 & WR5_SEND_BREAK)
                    deliverByte(c, 0x00, -1, (ch.WR[4] & 0x03) == WR4_PARITY_ENABLE ? RR1_PARITY_ERROR : 0);
            }
        }
        if (extLoopback_ && (value & ~oldWr5 & 0x80)) syncPinFell(c);   // DTR revient sur /SYNC
        if (disabled || extLoopback_ || (ch.WR[14] & 0x10)) {
            updateRR0(c);
            updateIRQ();
        }
        break;
    }
    case 8: writeDataReg(c, value); break;
    case 11:
        updateBrg(c); updateSerial(c);
        if ((oldWr11 ^ value) & 0x80) { updateRR0(c); updateIRQ(); }
        break;
    case 12: case 13: case 14:
        if (activeReg_ == 14 && c == 0 && ttClock_) sdlcDpllCommand(value >> 5);
        updateBrg(c); updateSerial(c);
        break;
    case 9: {
        chn_[0].WR[9] = value;   // [B] UM0109 WR9 p.159 : un seul WR9, accessible des deux canaux.
        // [B] UM0109 p.44/p.161 : MIE masque la demande ; seuls les resets ou Reset Highest IUS
        // effacent les IUS déjà acquis.
        uint8_t command = (value >> 6) & 3;
        if (command == WR9_CMD_RESET_FORCE_HW) resetFull(false);
        else if (command == WR9_CMD_RESET_A) resetChannel(0, false);
        else if (command == WR9_CMD_RESET_B) resetChannel(1, false);
        updateIRQ();
        break;
    }
    case 15:
        if (sdlcMode(c) && !(value & WR15_STATUS_FIFO)) {
            sdlc_.statusHead = sdlc_.statusCount = 0;
            sdlc_.statusRead = sdlc_.statusOverrun = false;
        }
        if (!(value & WR15_BREAK_ABORT_IE)) ch.breakPending = 0;
        // [B] UM0109 p.59 : IE à 0, le bit ZC est forcé à 0.
        if ((value & WR15_ZERO_COUNT_IE) == 0) updateRR0Clear(c, RR0_ZERO_COUNT);
        updateRR3(c); updateIRQ();
        break;
    default: break;
    }
    // [B] UM0109 p.28, p.30 : le pointeur revient à 0 après l'accès au registre choisi.
    activeReg_ = 0;
}

// -----------------------------------------------------------------------------
//  Décodage MMIO $FF8C80-$FF8C87 (port de SCC_handleRead/Write + IoMem)
//  [B] Schéma Mega STE rév. 2 (sha256 db281030…) f. 10 : A/B = A2 inversée, D/C = A1, octets
//  impairs ; adresses du TT en tête de Scc.hpp. [D] Hatari scc.c:1630-1647,1939-1951,2458-2482
//  @ f0736b24, même décodage.
// -----------------------------------------------------------------------------
uint8_t Scc::handleRead(uint32_t addr) {
    int channel = (addr >> 2) & 1;               // bit2 : 0 = A, 1 = B
    int reg = activeReg_;
    uint8_t v = (addr & 2) ? readDataReg(channel) : readControl(channel);
    if (trace_) neost::log::err("[scc] rd %c %s%d=$%02X\n", 'A' + channel,
                                (addr & 2) ? "RRdata" : "RR", reg, v);
    // [B] UM0109 p.28, p.30 : une lecture D//C haut ne touche pas le pointeur, seule D//C bas le remet à 0.
    // [D] Hatari scc.c:1644 @ f0736b24 le remet à toute lecture ; le manuel prime.
    if (!(addr & 2)) activeReg_ = 0;
    return v;
}
void Scc::handleWrite(uint32_t addr, uint8_t v) {
    int channel = (addr >> 2) & 1;
    if (trace_) neost::log::err("[scc] wr %c %s%d=$%02X\n", 'A' + channel,
                                (addr & 2) ? "WRdata" : "WR", activeReg_, v);
    // [B] UM0109 p.28, p.30 : l'écriture D//C haut laisse le pointeur en l'état.
    if (addr & 2) writeDataReg(channel, v);
    else          writeControl(channel, v);
}

uint8_t Scc::read8(uint32_t addr) {
    return (addr & 1) ? handleRead(addr) : 0xFF;   // octet pair = $FF ([D] Hatari scc.c:2465-2468 @ f0736b24)
}
void Scc::write8(uint32_t addr, uint8_t v) {
    if (addr & 1) handleWrite(addr, v);            // octet pair ignoré
}
