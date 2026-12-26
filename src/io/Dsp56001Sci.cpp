// =============================================================================
//  Dsp56001Sci.cpp — SCI (Serial Communication Interface) du DSP56001.
//
//  Absent de Hatari (dsp_core.c @ a03cd7c3 ne connaît ni SCR, ni SSR, ni SCCR) : écrit
//  d'après le manuel, sans code repris.
//
//  Références, et leur grade :
//   [B] Motorola, DSP56000/DSP56001 Digital Signal Processor User's Manual, 1990
//       (extern/datasheets/DSP56000_DSP56001_UM_1990.pdf), « UM » : § 11.2 (SCI),
//       tableau 11-1 p. 11-27 (registres après les quatre resets), fig. 11-13 p. 11-22
//       (générateur de bauds), § 11.2.9 p. 11-61 (minuterie), § 11.2.5 p. 11-28
//       (exceptions).
//   [B] Atari Falcon030 Toolkit v1.1 (1993-02-01), Hardware.26 : « The 56001 three wire
//       SCI port is not implemented in the Atari Falcon030. DSP software must not rely on
//       the existence of any of the SCI registers, including the SCI timer, interrupts, or
//       control and status registers. Various versions of the Atari Falcon030 may or may
//       not even include the SCI circuitry! » Le brochage du connecteur DSP (même page) ne
//       porte que le SSI, les GPIO et l'horloge externe : RXD, TXD et SCLK ne sortent pas.
//
//  Modèle : le Falcon monté porte un vrai DSP56001 ([B] Service Guide C303062-001,
//  nomenclature), donc le SCI du silicium : registres, minuterie et interruptions
//  fonctionnent comme le manuel les décrit. Broches non reliées ([B] Service Guide
//  § 2.3.11.1, p. PDF 62 : RXD, TXD et SCLK « Not connected in the FALCON030 system ») :
//   - [F] RXD au repos (niveau haut, « mark ») : rien n'est reçu, IDLE monte une trame
//     après la mise en service du récepteur. Une entrée CMOS en l'air n'a pas de niveau
//     défini, et le schéma rév. A (feuille 13) ne dessine pas ces broches ; une lecture de
//     SSR sur un Falcon le trancherait ;
//   - [F] SCLK n'apporte aucune horloge : un émetteur ou un récepteur sur horloge
//     externe (TCM, RCM) ne progresse pas ;
//   - TXD n'est lu par personne ; un banc peut le reboucler sur RXD (Core::sciLoopback).
//
//  Dates : cycles de l'oscillateur (Tc, compteur S.cycles). L'horloge interne du SCI vaut
//  fosc / (2 · (CD+1) · (1 ou 8) · 2) (fig. 11-13 et § 11.2.2.3.1 « decremented at the
//  Icyc rate (crystal frequency divided by 2) », § 11.2.2.3.3 « further divided by 2 to
//  form the SCI clock ») : une période = 4·(CD+1)·(7·SCP+1) Tc. Asynchrone : un bit =
//  16 périodes (« 16 x internal clock ») ; synchrone : 2 (« 2 x internal clock ») ;
//  minuterie : 16 périodes (§ 11.2.2.1.12 « divided by 16 »), soit
//  fosc / (64 · (7·SCP+1) · (CD+1)) (fig. 11-13, « BPS »).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST, GPL v3.
// =============================================================================
#include "io/Dsp56001Core.hpp"

#include <algorithm>

using namespace dsp56k;

namespace {
// SSR, [B] UM § 11.2.2.2.
constexpr uint32_t SSR_TRNE = 1u << 0, SSR_TDRE = 1u << 1, SSR_RDRF = 1u << 2, SSR_IDLE = 1u << 3,
                   SSR_OR = 1u << 4, SSR_PE = 1u << 5, SSR_FE = 1u << 6, SSR_R8 = 1u << 7;
// SCR, [B] UM § 11.2.2.1.
constexpr uint32_t SCR_WDS = 7u, SCR_SBK = 1u << 4, SCR_WAKE = 1u << 5, SCR_RWU = 1u << 6,
                   SCR_RE = 1u << 8, SCR_TE = 1u << 9, SCR_ILIE = 1u << 10, SCR_RIE = 1u << 11,
                   SCR_TIE = 1u << 12, SCR_TMIE = 1u << 13;
// SCCR, [B] UM § 11.2.2.3.
constexpr uint32_t SCCR_CD = 0xfffu, SCCR_SCP = 1u << 13, SCCR_RCM = 1u << 14, SCCR_TCM = 1u << 15;
// Adresses X:$FFF3 (STXA, écriture), X:$FFF4-$FFF6 (STX en écriture, SRX en lecture).
constexpr int SCI_STXA = 0x33, SCI_SRX_L = 0x34, SCI_SRX_H = 0x36;
// Trames émises.
constexpr uint8_t TX_NONE = 0, TX_DATA = 1, TX_PREAMBLE = 2, TX_BREAK = 3;
}  // namespace

bool Dsp56001::Core::sciActive() const {
    // [B] UM § 11.2.3 p. 11-25 : « The SCI will remain in the reset state while all SCI pins
    // are programmed as general-purpose I/O (CC2, CC1, and CC0 = 0) ».
    return (S.periph[DSP_SPACE_X][DSP_PCC] & 7) != 0;
}

uint64_t Dsp56001::Core::sciClock() const {
    const uint32_t sccr = S.periph[DSP_SPACE_X][DSP_SCI_SCCR];
    return 4ull * ((sccr & SCCR_CD) + 1) * ((sccr & SCCR_SCP) ? 8 : 1);
}

uint64_t Dsp56001::Core::sciBit() const {
    return ((S.periph[DSP_SPACE_X][DSP_SCI_SCR] & SCR_WDS) == 0 ? 2 : 16) * sciClock();
}

// [B] UM § 11.2.2.1.1, table des formats : 000 synchrone 8 bits, 010 asynchrone 10 bits,
// 100/101 asynchrone 11 bits avec parité, 110 multipoint 11 bits. [F] 001, 011 et 111 sont
// « Reserved » : traités comme 10 bits.
unsigned Dsp56001::Core::sciFrameBits() const {
    switch (S.periph[DSP_SPACE_X][DSP_SCI_SCR] & SCR_WDS) {
        case 0: return 8;
        case 4: case 5: case 6: return 11;
        default: return 10;
    }
}

// Premier front du générateur de bauds à `t` ou après. [F] Le générateur part de l'origine
// posée à l'écriture de SCCR ou au reset (S.sci.anchor) : le vrai décompteur ne recharge
// CD qu'à zéro, sa phase après une écriture n'est pas documentée.
uint64_t Dsp56001::Core::sciAlign(uint64_t t, uint64_t period) const {
    const uint64_t a = S.sci.anchor;
    if (t <= a) return a;
    return a + (t - a + period - 1) / period * period;
}

// Resets. [B] UM tableau 11-1 p. 11-27 : HW et SW effacent SCR et SCCR ; les quatre
// (HW, SW, individuel, STOP) remettent SSR à $03 (TDRE et TRNE). SRX, STX et les registres
// à décalage ne changent pas.
void Dsp56001::Core::sciReset(bool controlToo) {
    if (controlToo) {
        S.periph[DSP_SPACE_X][DSP_SCI_SCR] = 0;
        S.periph[DSP_SPACE_X][DSP_SCI_SCCR] = 0;
        S.sci.anchor = S.cycles;
        S.sci.timerNext = kSciNever;
        dsp_set_interrupt(DSP_INTER_SCI_TIMER, 0);
    }
    sciIndividualReset();
}

void Dsp56001::Core::sciIndividualReset() {
    S.periph[DSP_SPACE_X][DSP_SCI_SSR] = SSR_TRNE | SSR_TDRE;
    S.sci.txKind = TX_NONE;
    S.sci.preamble = 0;
    S.sci.txTdreAt = S.sci.txEndAt = S.sci.rxIdleAt = kSciNever;
    S.sci.rxQuietFrom = S.cycles;
    S.sci.ssrRead = 0;
    // [F] Après un reset, la première ligne au repos peut interrompre (le manuel ne dit rien
    // de l'état de SRIINT au reset).
    S.sci.idleArmed = 1;
    dsp_set_interrupt(DSP_INTER_SCI_IDLE_LINE, 0);
    sciIrq();
    sciSchedule();
}

// STOP : [B] UM § 11.2.3 « Executing the STOP instruction halts operation of the SCI until
// the DSP is restarted, causing the SSR to be reset » ; l'oscillateur s'arrête, la minuterie
// aussi. Seul RESET relance le DSP du Falcon (cf. dsp_stop).
void Dsp56001::Core::sciStop() {
    sciIndividualReset();
    S.sci.timerNext = kSciNever;
    S.sci.rxIdleAt = kSciNever;
    S.sci.next = kSciNever;
}

// Lignes d'interruption et masques. [B] UM § 11.2.5 p. 11-28 et § 11.2.2.1.9-12 :
//  - émission (TIE) : TDRE posé, niveau, tant que TDRE reste à 1 (§ 11.2.9 : « Under
//    individual reset, TDRE will remain set, continuously generating interrupts ») ;
//  - réception (RIE) : RDRF sans erreur, ou RDRF avec PE, FE ou OR (exception) ;
//  - ligne au repos (ILIE) et minuterie (TMIE) : bascules effacées à l'acceptation
//    (« automatically reset when the interrupt is accepted »), cf. DSP_INTER_EDGE_MASK.
// Correction d'un défaut repris de Hatari : ses masques du SCI étaient lus dans PBC
// (X:$FFE0) au lieu de SCR ([D] dsp_cpu.c:1381-1388 @ a03cd7c3), cf. write_memory.
// Les lignes d'émission et de réception sont tenues à 0 tant que leur validation est
// coupée : sans SCI programmé, interrupt_status reste celui de Hatari (banc dsp_lockstep).
void Dsp56001::Core::sciIrq() {
    const uint32_t ssr = S.periph[DSP_SPACE_X][DSP_SCI_SSR];
    const uint32_t scr = S.periph[DSP_SPACE_X][DSP_SCI_SCR];
    const bool err = (ssr & (SSR_OR | SSR_PE | SSR_FE)) != 0;
    dsp_set_interrupt(DSP_INTER_SCI_TRX_DATA, (ssr & SSR_TDRE) && (scr & SCR_TIE));
    dsp_set_interrupt(DSP_INTER_SCI_RCV_DATA, (ssr & SSR_RDRF) && !err && (scr & SCR_RIE));
    dsp_set_interrupt(DSP_INTER_SCI_RCV_DATA_E, (ssr & SSR_RDRF) && err && (scr & SCR_RIE));
    dsp_set_interrupt_mask(DSP_INTER_SCI_RCV_DATA, scr & SCR_RIE);
    dsp_set_interrupt_mask(DSP_INTER_SCI_RCV_DATA_E, scr & SCR_RIE);
    dsp_set_interrupt_mask(DSP_INTER_SCI_TRX_DATA, scr & SCR_TIE);
    dsp_set_interrupt_mask(DSP_INTER_SCI_IDLE_LINE, scr & SCR_ILIE);
    dsp_set_interrupt_mask(DSP_INTER_SCI_TIMER, scr & SCR_TMIE);
}

void Dsp56001::Core::sciSchedule() {
    {
        // Détection de la ligne au repos : [B] UM § 11.2.2.2.4 « IDLE is set when 10 (or 11)
        // consecutive ones are received ». Modes asynchrones, récepteur en service sur
        // l'horloge interne. [F] Avec RE à 0, le récepteur est tenu pour aveugle.
        const uint32_t scr = S.periph[DSP_SPACE_X][DSP_SCI_SCR];
        const uint32_t sccr = S.periph[DSP_SPACE_X][DSP_SCI_SCCR];
        const bool lineWatched = S.run != uint8_t(Run::Stop) && sciActive() && (scr & SCR_WDS) != 0
                              && (scr & SCR_RE) && !(sccr & SCCR_RCM)
                              && !(S.periph[DSP_SPACE_X][DSP_SCI_SSR] & SSR_IDLE);
        // Ligne au repos depuis longtemps (RE posé tard) : IDLE monte tout de suite.
        S.sci.rxIdleAt = lineWatched ? std::max(S.sci.rxQuietFrom + sciFrameBits() * sciBit(), S.cycles)
                                     : kSciNever;
    }
    S.sci.next = std::min({S.sci.timerNext, S.sci.txTdreAt, S.sci.txEndAt, S.sci.rxIdleAt});
}

// Registre à décalage d'émission libre à `t` : prochaine trame. [B] UM § 11.2.2.5 :
// préambule, puis break, puis donnée. § 11.2.2.1.8 : TE à 0, l'émetteur finit la trame en
// cours puis la ligne reste au repos ; STX n'est plus transféré.
void Dsp56001::Core::sciTxNext(uint64_t t) {
    S.sci.txKind = TX_NONE;
    S.sci.txEndAt = S.sci.txTdreAt = kSciNever;
    uint32_t& ssr = S.periph[DSP_SPACE_X][DSP_SCI_SSR];
    const uint32_t scr = S.periph[DSP_SPACE_X][DSP_SCI_SCR];
    const bool idle = !sciActive() || !(scr & SCR_TE)
                   || (S.periph[DSP_SPACE_X][DSP_SCI_SCCR] & SCCR_TCM);   // [F] SCLK sans horloge
    uint8_t kind = TX_NONE;
    if (!idle) {
        if (S.sci.preamble) kind = TX_PREAMBLE;
        else if (scr & SCR_SBK) kind = TX_BREAK;
        else if (!(ssr & SSR_TDRE)) kind = TX_DATA;
    }
    if (kind == TX_NONE) {
        // [B] § 11.2.2.2.1 : TRNE « set when both the transmit shift register and data
        // register are empty ».
        if (ssr & SSR_TDRE) ssr |= SSR_TRNE;
        return;
    }
    const uint64_t bit = sciBit();
    const uint64_t start = sciAlign(t, bit);
    S.sci.txKind = kind;
    S.sci.txEndAt = start + sciFrameBits() * bit;
    // [B] § 11.2.2.2.1 : TRNE est effacé quand « an idle, preamble, or break is transmitted ».
    ssr &= ~SSR_TRNE;
    if (kind == TX_PREAMBLE) {
        S.sci.preamble = 0;
    } else if (kind == TX_DATA) {
        S.sci.txShift = S.sci.stx;
        S.sci.txShiftAddr = S.sci.stxAddr;
        // [B] § 11.2.2.2.2 : en asynchrone, TDRE monte « two 16 x clock cycles into the
        // transmission time of the first data bit » ; en synchrone, « in the middle of
        // transmitting the second bit ».
        const bool sync = (scr & SCR_WDS) == 0;
        S.sci.txTdreAt = sync ? start + 3 * sciClock() : start + bit + 2 * sciClock();
    }
    // Bouclage : un bit de départ occupe la ligne de réception dès `start` ; le préambule
    // est une suite de 1, la ligne reste au repos.
    if (sciLoopback && kind != TX_PREAMBLE) {
        S.periph[DSP_SPACE_X][DSP_SCI_SSR] &= ~SSR_IDLE;   // [B] § 11.2.2.2.4 : « cleared by a start-bit detection »
        S.sci.rxQuietFrom = S.sci.txEndAt;
    }
}

// Trame arrivée sur RXD (bouclage), finie à `end`. [B] UM § 11.2.2.2.3-8 et § 11.2.2.1.5.
void Dsp56001::Core::sciRxFrame(uint8_t kind, uint8_t data, uint8_t addr, uint64_t end) {
    S.sci.rxQuietFrom = end;
    uint32_t& scr = S.periph[DSP_SPACE_X][DSP_SCI_SCR];
    uint32_t& ssr = S.periph[DSP_SPACE_X][DSP_SCI_SSR];
    const unsigned wds = scr & SCR_WDS;
    // § 11.2.2.1.7 : RE à 0 interdit le transfert vers SRX.
    if (!(scr & SCR_RE) || (S.periph[DSP_SPACE_X][DSP_SCI_SCCR] & SCCR_RCM)) return;
    // Réveil (§ 11.2.2.1.5), modes asynchrones : endormi, le récepteur ignore les trames ;
    // WAKE = 1 le réveille sur une trame dont le 9ᵉ bit (adresse) vaut 1, reçue.
    if (wds != 0 && (scr & SCR_RWU)) {
        if ((scr & SCR_WAKE) && kind == TX_DATA && addr) scr &= ~SCR_RWU;
        else return;
    }
    S.sci.idleArmed = 1;   // § 11.2.2.1.9 : une IDLE ne réinterrompt qu'après un caractère
    // § 11.2.2.2.5 : SRX plein → OR, la donnée est perdue ; OR l'emporte sur FE et PE.
    if (ssr & SSR_RDRF) {
        ssr |= SSR_OR;
        ssr &= ~(SSR_FE | SSR_PE);
        return;
    }
    // § 11.2.2.2.7 : « the FE flag inhibits further transfer of data into the SRX until it
    // is cleared ».
    if (ssr & SSR_FE) return;
    const bool brk = kind == TX_BREAK;
    S.sci.srx = brk ? 0 : data;
    ssr |= SSR_RDRF;
    // Break : 10 ou 11 zéros, sans bit de stop (§ 11.2.2.1.3) → erreur de trame en asynchrone.
    if (brk && wds != 0) ssr |= SSR_FE;
    // Parité (§ 11.2.2.2.6) : l'émetteur de bouclage la calcule juste ; un break (tout à 0)
    // la viole en parité impaire.
    if (brk && wds == 5) ssr |= SSR_PE;
    // R8 (§ 11.2.2.2.8) : 9ᵉ bit en multipoint.
    if (wds == 6) { if (!brk && addr) ssr |= SSR_R8; else ssr &= ~SSR_R8; }
}

void Dsp56001::Core::sciRun() {
    for (;;) {
        const uint64_t now = S.cycles;
        const uint64_t t = std::min({S.sci.timerNext, S.sci.txTdreAt, S.sci.txEndAt, S.sci.rxIdleAt});
        if (t > now) break;
        ++effects;
        if (S.sci.timerNext == t) {
            // [B] § 11.2.9 : « If TMIE in the SCR is set (1) when the periodic timeout occurs,
            // the SCI timer interrupt is recognized and pending ». Plusieurs échéances
            // passées ne font qu'une demande (bascule).
            const uint64_t period = 16 * sciClock();
            dsp_set_interrupt(DSP_INTER_SCI_TIMER, 1);
            S.sci.timerNext += ((now - t) / period + 1) * period;
        } else if (S.sci.txTdreAt == t) {
            S.periph[DSP_SPACE_X][DSP_SCI_SSR] |= SSR_TDRE;
            S.sci.txTdreAt = kSciNever;
        } else if (S.sci.txEndAt == t) {
            const uint8_t kind = S.sci.txKind;
            if (sciLoopback && kind != TX_PREAMBLE) sciRxFrame(kind, S.sci.txShift, S.sci.txShiftAddr, t);
            sciTxNext(t);
        } else {
            // Ligne au repos : IDLE ([B] § 11.2.2.2.4), interruption une fois par repos si ILIE
            // (§ 11.2.2.1.9), réveil sur ligne au repos si WAKE = 0 (§ 11.2.2.1.5).
            uint32_t& scr = S.periph[DSP_SPACE_X][DSP_SCI_SCR];
            S.periph[DSP_SPACE_X][DSP_SCI_SSR] |= SSR_IDLE;
            S.sci.rxIdleAt = kSciNever;
            if ((scr & SCR_ILIE) && S.sci.idleArmed) {
                dsp_set_interrupt(DSP_INTER_SCI_IDLE_LINE, 1);
                S.sci.idleArmed = 0;
            }
            if ((scr & SCR_RWU) && !(scr & SCR_WAKE)) scr &= ~SCR_RWU;
        }
        sciIrq();
        sciSchedule();
    }
}

void Dsp56001::Core::sciPccChanged(uint32_t oldPcc) {
    const bool was = (oldPcc & 7) != 0, is = sciActive();
    if (was && !is) {
        // [B] § 11.2.3 : reset individuel, registres de contrôle intacts.
        sciIndividualReset();
        return;
    }
    if (!was && is) {
        S.sci.rxQuietFrom = S.cycles;
        // [F] TE déjà posé à la sortie du reset individuel : le préambule part (§ 11.2.2.1.8
        // le lie au passage de TE à 1, pas à la mise en service).
        S.sci.preamble = (S.periph[DSP_SPACE_X][DSP_SCI_SCR] & SCR_TE) ? 1 : 0;
        if (S.sci.txKind == TX_NONE) sciTxNext(S.cycles);
    }
    sciIrq();
    sciSchedule();
}

void Dsp56001::Core::sciWrite(int reg, uint32_t value) {
    uint32_t* p = S.periph[DSP_SPACE_X];
    const uint64_t now = S.cycles;
    switch (reg) {
    case DSP_SCI_SCR: {
        const uint32_t old = p[DSP_SCI_SCR];
        // [B] § 11.2.2.1 : 16 bits ; § 11.2.2.1.13 : bit 14 « read as a zero ».
        p[DSP_SCI_SCR] = value & 0xbfff;
        const uint32_t rise = p[DSP_SCI_SCR] & ~old;
        if (rise & SCR_TE) S.sci.preamble = 1;   // § 11.2.2.1.8 : préambule de 10 ou 11 uns
        if ((rise & SCR_TMIE) && S.sci.timerNext == kSciNever)
            S.sci.timerNext = sciAlign(now + 1, 16 * sciClock());
        if (!(p[DSP_SCI_SCR] & SCR_TMIE)) S.sci.timerNext = kSciNever;
        if (S.sci.txKind == TX_NONE && sciActive()) sciTxNext(now);
        break;
    }
    case DSP_SCI_SSR:
        break;                                  // [B] § 11.2.2.2 : « read-only »
    case DSP_SCI_SCCR:
        p[DSP_SCI_SCCR] = value & 0xffff;
        S.sci.anchor = now;
        if (p[DSP_SCI_SCR] & SCR_TMIE) S.sci.timerNext = now + 16 * sciClock();
        break;
    default: {                                  // STXA, STX ($FFF3-$FFF6)
        // [B] § 11.2.2.4.2 : $FFF4, $FFF5, $FFF6 prennent l'octet bas, moyen ou haut du bus ;
        // $FFF3 (STXA) l'octet bas, avec le bit d'adresse du mode multipoint. « When either
        // STX or STXA is written, TDRE is cleared » ; TRNE avec lui (§ 11.2.2.2.1).
        const unsigned shift = reg == SCI_STXA ? 0 : 8u * unsigned(reg - SCI_SRX_L);
        S.sci.stx = uint8_t(value >> shift);
        S.sci.stxAddr = reg == SCI_STXA;
        p[DSP_SCI_SSR] &= ~(SSR_TDRE | SSR_TRNE);
        if (S.sci.txKind == TX_NONE && sciActive()) sciTxNext(now);
        break;
    }
    }
    sciIrq();
    sciSchedule();
}

uint32_t Dsp56001::Core::sciPeek(int reg) const {
    if (reg >= SCI_SRX_L && reg <= SCI_SRX_H) return uint32_t(S.sci.srx) << (8 * (reg - SCI_SRX_L));
    if (reg == DSP_SCI_SSR) return S.periph[DSP_SPACE_X][DSP_SCI_SSR] & 0xff;
    if (reg == SCI_STXA) return 0;              // [F] registre en écriture seule
    return S.periph[DSP_SPACE_X][reg] & BITMASK(24);
}

uint32_t Dsp56001::Core::sciRead(int reg) {
    const uint32_t v = sciPeek(reg);
    if (reg == DSP_SCI_SSR) {
        // [B] § 11.2.2.2.5-7 : OR, PE et FE s'effacent par une lecture de SSR suivie d'une
        // lecture de SRX.
        ++effects;
        S.sci.ssrRead = 1;
    } else if (reg >= SCI_SRX_L && reg <= SCI_SRX_H) {
        // [B] § 11.2.2.2.3 : « RDRF is cleared when the SCI receive data register is read ».
        ++effects;
        uint32_t& ssr = S.periph[DSP_SPACE_X][DSP_SCI_SSR];
        ssr &= ~SSR_RDRF;
        if (S.sci.ssrRead) ssr &= ~(SSR_OR | SSR_PE | SSR_FE);
        S.sci.ssrRead = 0;
        sciIrq();
        sciSchedule();
    }
    return v;
}
