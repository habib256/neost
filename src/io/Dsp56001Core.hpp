// =============================================================================
//  Dsp56001Core.hpp — état et membres internes du DSP56001 (privé à src/io/Dsp56001*).
//
//  Portage modifié de Hatari src/falcon/dsp_core.h et dsp_cpu.h @ a03cd7c3 :
//      DSP M56001 emulation — (C) 2003-2008 ARAnyM developer team
//      This program is free software; you can redistribute it and/or modify it
//      under the terms of the GNU General Public License as published by the Free
//      Software Foundation; either version 2 of the License, or (at your option)
//      any later version.
//      This program is distributed in the hope that it will be useful, but WITHOUT ANY
//      WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
//      PARTICULAR PURPOSE. See the GNU General Public License for more details.
//  Modifications NeoST (2026) : état global `dsp_core` remplacé par un objet par
//  instance (Dsp56001::Core), ROM de bootstrap exécutée, écarts au manuel corrigés
//  (voir Dsp56001.cpp). Les noms et numéros de registres de Hatari sont gardés pour
//  que le banc différentiel (tools/dsp_lockstep) compare champ à champ.
// =============================================================================
#pragma once
#include "io/Dsp56001.hpp"
#include <cstdint>

#define BITMASK(x)	((1<<(x))-1)

namespace dsp56k {

// RAM externe du Falcon : 32 K mots de 24 bits.
// [B] Atari, Falcon030 Developer Documentation v1.1 (1992), Hardware.25 « DSP Memory Map » :
//     32 K mots ; P d'un seul bloc de 32 K ; X et Y en blocs de 16 K vus à 0 et à 16 K ;
//     « X:0, X:16K and P:16K are the same physical RAM location », Y:0 = Y:16K = P:0
//     (cf. read_memory, write_memory). [B] Service Guide C303062-001 § 2.3.11 : « 32K of
//     24-bit, zero wait-state static RAM » ; nomenclature : « IC 32KX8 SCRAM 28P SOJ ».
// [B] Schéma rév. A feuille 13 (lu sur image) : U45, U48, U53 marquées MCM6264NJ (8 K × 8)
//     sur une empreinte 32 K (broche 26 « E2/A13 » ← DSP_A13, broche 1 « NC/A14 » ← porte
//     U39 de DSP_A14 et X/Y) : peuplement de prototype, la série et la doc disent 32 K.
//     DSP_A15 n'est pas câblée (DSP_A[14:0]) : P au-delà de $7FFF se replie.
constexpr int DSP_RAMSIZE = 32768;

// Port hôte, côté 68030 (index dans hostport[]).
constexpr int CPU_HOST_ICR = 0x00, CPU_HOST_CVR = 0x01, CPU_HOST_ISR = 0x02, CPU_HOST_IVR = 0x03,
              CPU_HOST_TRX0 = 0x04, CPU_HOST_TRXH = 0x05, CPU_HOST_TRXM = 0x06, CPU_HOST_TRXL = 0x07,
              CPU_HOST_RX0 = 0x04, CPU_HOST_RXH = 0x05, CPU_HOST_RXM = 0x06, CPU_HOST_RXL = 0x07,
              CPU_HOST_TXH = 0x09, CPU_HOST_TXM = 0x0a, CPU_HOST_TXL = 0x0b;
constexpr int CPU_HOST_ICR_RREQ = 0, CPU_HOST_ICR_TREQ = 1, CPU_HOST_ICR_HF0 = 3, CPU_HOST_ICR_HF1 = 4,
              CPU_HOST_ICR_HM0 = 5, CPU_HOST_ICR_HM1 = 6, CPU_HOST_ICR_INIT = 7;
constexpr int CPU_HOST_CVR_HC = 7;
constexpr int CPU_HOST_ISR_RXDF = 0, CPU_HOST_ISR_TXDE = 1, CPU_HOST_ISR_TRDY = 2, CPU_HOST_ISR_HF2 = 3,
              CPU_HOST_ISR_HF3 = 4, CPU_HOST_ISR_DMA = 6, CPU_HOST_ISR_HREQ = 7;

// Périphériques côté DSP : X:$FFC0 + index.
constexpr int DSP_PBC = 0x20, DSP_PCC = 0x21, DSP_PBDDR = 0x22, DSP_PCDDR = 0x23, DSP_PBD = 0x24,
              DSP_PCD = 0x25, DSP_HOST_HCR = 0x28, DSP_HOST_HSR = 0x29, DSP_HOST_HRX = 0x2b,
              DSP_HOST_HTX = 0x2b, DSP_SSI_CRA = 0x2c, DSP_SSI_CRB = 0x2d, DSP_SSI_SR = 0x2e,
              DSP_SSI_TSR = 0x2e, DSP_SSI_RX = 0x2f, DSP_SSI_TX = 0x2f, DSP_SCI_SCR = 0x30,
              DSP_SCI_SSR = 0x31, DSP_SCI_SCCR = 0x32, DSP_BCR = 0x3e, DSP_IPR = 0x3f;
constexpr int DSP_HOST_HCR_HRIE = 0, DSP_HOST_HCR_HTIE = 1, DSP_HOST_HCR_HCIE = 2,
              DSP_HOST_HCR_HF2 = 3, DSP_HOST_HCR_HF3 = 4;
constexpr int DSP_HOST_HSR_HRDF = 0, DSP_HOST_HSR_HTDE = 1, DSP_HOST_HSR_HCP = 2,
              DSP_HOST_HSR_HF0 = 3, DSP_HOST_HSR_HF1 = 4, DSP_HOST_HSR_DMA = 7;
constexpr int DSP_SSI_CRA_DC0 = 0x8, DSP_SSI_CRA_WL0 = 0xd;
constexpr int DSP_SSI_CRB_OF0 = 0x0, DSP_SSI_CRB_OF1 = 0x1, DSP_SSI_CRB_SCKD = 0x5,
              DSP_SSI_CRB_SHFD = 0x6, DSP_SSI_CRB_SYN = 0x9, DSP_SSI_CRB_GCK = 0xa,
              DSP_SSI_CRB_MOD = 0xb, DSP_SSI_CRB_TE = 0xc, DSP_SSI_CRB_RE = 0xd,
              DSP_SSI_CRB_TIE = 0xe, DSP_SSI_CRB_RIE = 0xf;
constexpr int DSP_SSI_SR_IF0 = 0, DSP_SSI_SR_IF1 = 1, DSP_SSI_SR_TFS = 2, DSP_SSI_SR_RFS = 3,
              DSP_SSI_SR_TUE = 4, DSP_SSI_SR_ROE = 5, DSP_SSI_SR_TDE = 6, DSP_SSI_SR_RDF = 7;

constexpr int DSP_INTERRUPT_NONE = 0, DSP_INTERRUPT_DISABLED = 1, DSP_INTERRUPT_LONG = 2;

// Sources d'interruption (bit dans interrupt_status) ; vecteur = 2 × numéro.
constexpr int DSP_INTER_RESET = 0, DSP_INTER_STACK_ERROR = 1, DSP_INTER_TRACE = 2, DSP_INTER_SWI = 3,
              DSP_INTER_IRQA = 4, DSP_INTER_IRQB = 5, DSP_INTER_SSI_RCV_DATA = 6,
              DSP_INTER_SSI_RCV_DATA_E = 7, DSP_INTER_SSI_TRX_DATA = 8, DSP_INTER_SSI_TRX_DATA_E = 9,
              DSP_INTER_SCI_RCV_DATA = 10, DSP_INTER_SCI_RCV_DATA_E = 11, DSP_INTER_SCI_TRX_DATA = 12,
              DSP_INTER_SCI_IDLE_LINE = 13, DSP_INTER_SCI_TIMER = 14, DSP_INTER_NMI = 15,
              DSP_INTER_HOST_RCV_DATA = 16, DSP_INTER_HOST_TRX_DATA = 17, DSP_INTER_HOST_COMMAND = 18,
              DSP_INTER_ILLEGAL = 31;
constexpr uint32_t DSP_INTER_NMI_MASK = 0x8000800F, DSP_INTER_IRQA_MASK = 0x00000010,
                   DSP_INTER_IRQB_MASK = 0x00000020, DSP_INTER_SSI_MASK = 0x000003C0,
                   DSP_INTER_SCI_MASK = 0x00007C00, DSP_INTER_HOST_MASK = 0x00070000,
                   DSP_INTER_EDGE_MASK = 0x8004E00E;   // NeoST : + IDLE du SCI (bit 13), « latched and then
                                                       // automatically reset when the interrupt is
                                                       // accepted » ([B] UM § 11.2.5 p. 11-28) ;
                                                       // Hatari : 0x8004C00E
constexpr int DSP_PRIORITY_LIST_EXIT = 32;

constexpr int DSP_OMR_MA = 0, DSP_OMR_MB = 1, DSP_OMR_DE = 2, DSP_OMR_SD = 6, DSP_OMR_EA = 7;
constexpr int DSP_SR_C = 0, DSP_SR_V = 1, DSP_SR_Z = 2, DSP_SR_N = 3, DSP_SR_U = 4, DSP_SR_E = 5,
              DSP_SR_L = 6, DSP_SR_I0 = 8, DSP_SR_I1 = 9, DSP_SR_S0 = 10, DSP_SR_S1 = 11,
              DSP_SR_T = 13, DSP_SR_LF = 15;
constexpr int DSP_SP_SE = 4, DSP_SP_UF = 5;

// Numéros de registres (dsp.registers[]) — ceux de Hatari dsp_cpu.h.
constexpr int DSP_REG_X0 = 0x04, DSP_REG_X1 = 0x05, DSP_REG_Y0 = 0x06, DSP_REG_Y1 = 0x07,
              DSP_REG_A0 = 0x08, DSP_REG_B0 = 0x09, DSP_REG_A2 = 0x0a, DSP_REG_B2 = 0x0b,
              DSP_REG_A1 = 0x0c, DSP_REG_B1 = 0x0d, DSP_REG_A = 0x0e, DSP_REG_B = 0x0f,
              DSP_REG_R0 = 0x10, DSP_REG_R1 = 0x11, DSP_REG_R2 = 0x12, DSP_REG_R3 = 0x13,
              DSP_REG_R4 = 0x14, DSP_REG_R5 = 0x15, DSP_REG_R6 = 0x16, DSP_REG_R7 = 0x17,
              DSP_REG_N0 = 0x18, DSP_REG_N1 = 0x19, DSP_REG_N2 = 0x1a, DSP_REG_N3 = 0x1b,
              DSP_REG_N4 = 0x1c, DSP_REG_N5 = 0x1d, DSP_REG_N6 = 0x1e, DSP_REG_N7 = 0x1f,
              DSP_REG_M0 = 0x20, DSP_REG_M1 = 0x21, DSP_REG_M2 = 0x22, DSP_REG_M3 = 0x23,
              DSP_REG_M4 = 0x24, DSP_REG_M5 = 0x25, DSP_REG_M6 = 0x26, DSP_REG_M7 = 0x27,
              DSP_REG_SR = 0x39, DSP_REG_OMR = 0x3a, DSP_REG_SP = 0x3b, DSP_REG_SSH = 0x3c,
              DSP_REG_SSL = 0x3d, DSP_REG_LA = 0x3e, DSP_REG_LC = 0x3f,
              DSP_REG_NULL = 0x00, DSP_REG_LCSAVE = 0x30;

constexpr int DSP_SPACE_X = 0x00, DSP_SPACE_Y = 0x01, DSP_SPACE_P = 0x02;
// NeoST : bit d'access_to_ext_memory pour les E/S externes (Y:$FFC0-$FFFF, wio du BCR).
constexpr uint16_t kExtIo = 1u << 3;

extern const uint32_t kXRom[256];       // X:$0100-$01FF : μ-law puis A-law
extern const uint32_t kYRom[256];       // Y:$0100-$01FF : sinus
extern const uint32_t kBootRom[32];     // P:$0000-$001F en mode 1

}  // namespace dsp56k

struct Dsp56001::Core {
    using Op = void (Core::*)();

    struct Ssi {
        uint16_t cra_word_length;
        uint32_t cra_word_mask;
        uint16_t cra_frame_rate_divider;
        uint16_t crb_src_clock, crb_shifter, crb_synchro, crb_mode, crb_te, crb_re, crb_tie, crb_rie;
        uint32_t TX, RX;
        uint32_t transmit_value;        // DSP → SSI
        uint32_t received_value;        // SSI → DSP
        uint16_t waitFrameTX, waitFrameRX;
        uint32_t dspPlay_handshakeMode_frame;
        uint16_t tsrSlot;               // NeoST : TSR écrit, prochain créneau désactivé (v81)
        // NeoST (v85) : SSISR lu avec ROE (resp. TUE) posé, première moitié de la séquence
        // d'effacement.
        uint16_t roeArmed, tueArmed;
        // NeoST (v86) : récepteur au début du mot en cours : 0 = début inconnu (horloge gatée),
        // 1 = coupé, 2 = en service (RE échantillonné au début du mot, ssiRxWordStart).
        uint16_t rxLatch;
        // NeoST (v87) : horloge interne (SCKD = 1, broches non pilotées par la matrice) :
        // prochaine frontière de mot en cycles DSP (kSciNever = arrêtée), créneau du mot en
        // cours dans la trame, mot en cours (0/1) ; broches pilotées par la matrice.
        uint64_t intNext;
        uint16_t intSlot, intWord, matrixTx, matrixRx;
    };

    // Tout l'état sérialisé. Les champs gardent les noms de dsp_core_t (Hatari).
    struct State {
        uint16_t instr_cycle;
        uint16_t pc;
        uint32_t registers[64];
        uint16_t stack[2][16];              // stack[0] = SSH, stack[1] = SSL
        uint32_t ramext[dsp56k::DSP_RAMSIZE];
        uint32_t ramint[3][512];            // X:, Y:, P: internes
        uint32_t periph[2][64];             // X/Y:$FFC0-$FFFF
        uint32_t dsp_host_htx;
        uint32_t dsp_host_rtx;
        uint8_t hostport[12];
        Ssi ssi;
        uint32_t loop_rep;
        uint32_t pc_on_rep;
        uint16_t interrupt_state;
        uint16_t interrupt_instr_fetch;
        uint16_t interrupt_save_pc;
        uint16_t interrupt_IplToRaise;
        uint16_t interrupt_pipeline_count;
        uint32_t interrupt_status;
        uint32_t interrupt_enable;
        uint32_t interrupt_mask;
        uint32_t interrupt_mask_level[3];
        uint32_t interrupt_edgetriggered_mask;
        uint16_t agu_move_indirect_instr;
        uint16_t agu_pipeline_reg[2];
        uint16_t agu_pipeline_val[2];
        // Variables statiques de dsp_cpu.c, devenues membres.
        uint32_t cur_inst_len;
        uint32_t cur_inst;
        uint16_t access_to_ext_memory;
        // Ajouts NeoST.
        uint8_t run;                        // Dsp56001::Run
        uint8_t bootMapped;                 // ROM de bootstrap visible en P:$0000-$01FF
        uint8_t bootMapTarget;              // valeur après le délai de remappage
        uint8_t bootMapDelay;               // instructions restantes avant remappage
        uint8_t hreqLine;                   // dernier niveau signalé de HREQ
        uint8_t sramOff;                    // U40 : SRAM externes coupées depuis RESET (v101)
        uint64_t cycles;                    // cycles DSP écoulés
        // SCI (Dsp56001Sci.cpp). Dates en cycles DSP ; kSciNever = pas d'échéance.
        struct Sci {
            uint64_t anchor;                // origine du générateur de bauds
            uint64_t timerNext;             // prochaine échéance de la minuterie (TMIE)
            uint64_t txTdreAt;              // STX passé au registre à décalage : TDRE monte
            uint64_t txEndAt;               // fin de la trame en cours d'émission
            uint64_t rxIdleAt;              // ligne de réception au repos depuis une trame : IDLE
            uint64_t rxQuietFrom;           // dernière activité de la ligne de réception
            uint64_t next;                  // min des échéances ci-dessus
            uint8_t stx, stxAddr;           // registre d'émission, écrit par STXA
            uint8_t srx;                    // registre de réception
            uint8_t txKind;                 // 0 aucune, 1 donnée, 2 préambule, 3 break, 4 bit haut
            uint8_t txShift, txShiftAddr;   // octet en cours d'émission
            uint8_t preamble;               // préambule en attente (TE posé)
            uint8_t breakPending;           // impulsion SBK en attente derrière la trame courante
            uint8_t rxInFlight;             // récepteur actif au début de la trame
            uint64_t rxStartAt;             // front de départ à venir sur le bouclage de banc
            uint8_t ssrRead;                // SSR lu depuis la dernière lecture de SRX
            uint8_t idleArmed;              // un caractère reçu depuis la dernière IDLE signalée
        } sci;
    };

    State S{};
    void (*hreqFn)(void*, bool) = nullptr;
    void* hreqCtx = nullptr;
    DspSsiLink* ssiLink = nullptr;
    // Banc seulement : TXD du SCI relié à RXD (bouchon de bouclage). Sur le Falcon les
    // broches du SCI ne sortent nulle part (Dsp56001Sci.cpp) ; hors état.
    bool sciLoopback = false;
    // Sonde NEOST_F seulement (hors état, sans effet) : RE est tombé depuis le dernier mot
    // reçu par le SSI.
    bool reFellInWord = false;
    // Sonde NEOST_F seulement (hors état, sans effet) : un autre registre du SSI a été lu ou
    // écrit entre les deux moitiés de la séquence d'effacement de ROE (resp. TUE).
    bool roeOther = false, tueOther = false;
    // Trace de mise au point (NEOST_DSP_TRACE=début[:nombre], en cycles DSP) : une ligne par
    // instruction sur stderr. Hors état.
    uint64_t traceFrom = ~uint64_t(0), traceLeft = 0;
    // Trace bornée TX/HRX, déclenchée par le PC du DSP. Hors état invité.
    unsigned hostTracePc = 0;
    uint64_t hostTraceLeft = 0, hostSyncCycle = 0;
    bool hostTraceStarted = false;
    void traceHostWord(const char* event, uint32_t value, uint64_t cycle);
    unsigned warnings = 0;
    static constexpr bool isDsp_in_disasm_mode = false;

    // ---- Détection des boucles d'attente (Dsp56001::runUntil) ------------------
    // `effects` compte tout ce qui modifie l'état hors registres : écriture mémoire
    // (périphériques compris), empilement, lecture à effet de bord (HRX, RX du SSI).
    // Hors état sérialisé : il ne sert qu'à comparer deux instants d'un même appel.
    uint32_t effects = 0;
    bool spinSkip = true;
    uint64_t spinSkips = 0;
    // Points d'arrêt du débogueur sur P: (hors état) : un bit par adresse, testés avant
    // chaque instruction de runUntil tant que bpCount > 0. bpHit fige le DSP (runUntil
    // rend la main aussitôt) jusqu'à resumeFromBreak, qui laisse passer l'instruction
    // courante une fois (bpSkip).
    std::vector<uint64_t> bpMap;
    unsigned bpCount = 0;
    bool bpHit = false, bpSkip = false;
    uint16_t bpHitPc = 0;
    // Ce que l'interpréteur lit pour décider de la suite, hors mémoire (cf. effects).
    struct SpinKey {
        uint32_t registers[64];
        uint32_t periph[2][64];
        uint32_t loop_rep, pc_on_rep, interrupt_status, interrupt_enable, interrupt_mask;
        uint32_t interrupt_mask_level[3], interrupt_edgetriggered_mask;
        uint16_t pc, interrupt_state, interrupt_instr_fetch, interrupt_save_pc;
        uint16_t interrupt_IplToRaise, interrupt_pipeline_count, agu_move_indirect_instr;
        uint16_t agu_pipeline_reg[2], agu_pipeline_val[2];
        uint8_t hostport[12];
        uint8_t run, bootMapped, bootMapTarget, bootMapDelay, hreqLine;
    };
    void spinKey(SpinKey& k) const;
    // Instantanés de runUntil (hors état). Membres plutôt que variables locales : sur la
    // pile, leurs ~1,8 Ko coûtaient à chacun des appels, souvent de quelques instructions.
    SpinKey spinKeyRef{}, spinKeyNow{};

    // ---- Dsp56001.cpp : reset, mémoire, pile, interruptions, port hôte, SSI ----
    void powerOnClear();
    void hardwareReset();
    void leaveReset();
    unsigned stepOne();
    void dsp56k_execute_instruction();
    void dsp_postexecute_update_pc();
    void dsp_postexecute_do_end();
    void dsp_postexecute_interrupts();
    bool interruptPending() const;
    void dsp_set_interrupt(uint32_t intr, uint32_t set);
    void dsp_set_interrupt_mask(uint32_t intr, uint32_t set);
    void dsp_setInterruptIPL(uint32_t value);
    uint32_t read_memory_p(uint16_t address);
    uint32_t read_memory(int space, uint16_t address);
    uint32_t peek_memory(int space, uint16_t address) const;
    uint32_t extRam(uint32_t address) const;
    void write_memory(int space, uint16_t address, uint32_t value);
    void dsp_write_reg(uint32_t numreg, uint32_t value);
    void omrChanged();
    void dsp_stack_push(uint32_t curpc, uint32_t cursr, uint16_t sshOnly);
    void dsp_stack_pop(uint32_t *newpc, uint32_t *newsr);
    void dsp_compute_ssh_ssl();
    void logWarn(const char* fmt, ...);

    void dsp_host_interrupt(int set);
    void hostIndividualReset();
    void dsp_core_hostport_update_trdy();
    void dsp_core_hostport_update_hreq();
    void dsp_core_dsp2host();
    void dsp_core_host2dsp();
    void dsp_core_hostport_dspread();
    void dsp_core_hostport_dspwrite();
    uint8_t dsp_core_read_host(int addr);
    void dsp_core_write_host(int addr, uint8_t value);

    void dsp_core_setPortCDataRegister(uint32_t value);
    void dsp_core_ssi_writeTX(uint32_t value);
    void dsp_core_ssi_writeTSR();
    uint32_t dsp_core_ssi_readRX();
    void dsp_core_ssi_Receive_SC0();
    void dsp_core_ssi_Receive_SC1(uint32_t value);
    void dsp_core_ssi_Receive_SC2(uint32_t value);
    void dsp_core_ssi_Receive_SCK();
    void dsp_core_ssi_configure(uint32_t address, uint32_t value);
    void ssiIrq();
    uint32_t ssiReadSr();
    void ssiResetFlags();
    void ssiRxWordStart(bool frame);
    bool ssiPinsActive() const { return (S.periph[dsp56k::DSP_SPACE_X][dsp56k::DSP_PCC] & 0x1f8) != 0; }
    void ssiIndividualReset();
    void ssiPccChanged(uint32_t oldPcc);
    uint64_t ssiBitCycles() const;
    void ssiIntSchedule();
    void ssiIntRun();
    uint64_t periphNext() const { return S.sci.next < S.ssi.intNext ? S.sci.next : S.ssi.intNext; }
    void periphRun() {
        if (S.cycles >= S.sci.next) sciRun();
        if (S.cycles >= S.ssi.intNext) ssiIntRun();
    }
    void ssiClearSeqAccess(uint32_t reg, bool write);

    // ---- Dsp56001Sci.cpp : SCI (UM § 11.2) ----
    static constexpr uint64_t kSciNever = ~uint64_t(0);
    void sciReset(bool controlToo);
    void sciIndividualReset();
    void sciWrite(int reg, uint32_t value);
    uint32_t sciRead(int reg);
    uint32_t sciPeek(int reg) const;
    void sciPccChanged(uint32_t oldPcc);
    void sciStop();
    void sciRun();
    void sciIrq();
    void sciSchedule();
    bool sciActive() const;
    uint64_t sciClock() const;
    uint64_t sciBit() const;
    unsigned sciFrameBits() const;
    uint64_t sciAlign(uint64_t t, uint64_t period) const;
    void sciTxNext(uint64_t t);
    void sciRxStart();
    void sciRxFrame(uint8_t kind, uint8_t data, uint8_t addr, uint64_t end);

    // ---- Dsp56001Ops.cpp : interpréteur (porté de dsp_cpu.c) ----
    void dsp_ccr_update_e_u_n_z(uint32_t reg0, uint32_t reg1, uint32_t reg2);
    void dsp_update_rn(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier, uint16_t reg_modulo);
    void dsp_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier);
    void dsp_update_rn_modulo(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier, uint16_t reg_modulo);
    int dsp_calc_ea(uint32_t ea_mode, uint32_t *dst_addr);
    int dsp_calc_cc(uint32_t cc_code);
    void opcode8h_0();
    void dsp_undefined();
    void dsp_andi();
    void dsp_bchg_aa();
    void dsp_bchg_ea();
    void dsp_bchg_pp();
    void dsp_bchg_reg();
    void dsp_bclr_aa();
    void dsp_bclr_ea();
    void dsp_bclr_pp();
    void dsp_bclr_reg();
    void dsp_bset_aa();
    void dsp_bset_ea();
    void dsp_bset_pp();
    void dsp_bset_reg();
    void dsp_btst_aa();
    void dsp_btst_ea();
    void dsp_btst_pp();
    void dsp_btst_reg();
    void dsp_div();
    void dsp_do_aa();
    void dsp_do_imm();
    void dsp_do_ea();
    void dsp_do_reg();
    void dsp_enddo();
    void dsp_illegal();
    void dsp_jcc_imm();
    void dsp_jcc_ea();
    void dsp_jclr_aa();
    void dsp_jclr_ea();
    void dsp_jclr_pp();
    void dsp_jclr_reg();
    void dsp_jmp_ea();
    void dsp_jmp_imm();
    void dsp_jscc_ea();
    void dsp_jscc_imm();
    void dsp_jsclr_aa();
    void dsp_jsclr_ea();
    void dsp_jsclr_pp();
    void dsp_jsclr_reg();
    void dsp_jset_aa();
    void dsp_jset_ea();
    void dsp_jset_pp();
    void dsp_jset_reg();
    void dsp_jsr_imm();
    void dsp_jsr_ea();
    void dsp_jsset_aa();
    void dsp_jsset_ea();
    void dsp_jsset_pp();
    void dsp_jsset_reg();
    void dsp_lua();
    void dsp_movec_reg();
    void dsp_movec_aa();
    void dsp_movec_imm();
    void dsp_movec_ea();
    void dsp_movem_aa();
    void dsp_movem_ea();
    void dsp_movep_0();
    void dsp_movep_1();
    void dsp_movep_23();
    void dsp_norm();
    void dsp_ori();
    void dsp_rep_aa();
    void dsp_rep_imm();
    void dsp_rep_ea();
    void dsp_rep_reg();
    void dsp_reset();
    void dsp_rti();
    void dsp_rts();
    void dsp_stop();
    void dsp_swi();
    void dsp_tcc();
    void dsp_wait();
    int dsp_pm_read_accu24(int numreg, uint32_t *dest);
    int dsp_pm_read_accu48(int numreg, uint32_t *hi, uint32_t *lo);
    void dsp_pm_0();
    void dsp_pm_1();
    void dsp_pm_2();
    void dsp_pm_2_2();
    void dsp_pm_3();
    void dsp_pm_4();
    void dsp_pm_4x();
    void dsp_pm_5();
    void dsp_pm_8();
    uint16_t dsp_abs56(uint32_t *dest);
    uint16_t dsp_asl56(uint32_t *dest);
    uint16_t dsp_asr56(uint32_t *dest);
    uint16_t dsp_add56(uint32_t *source, uint32_t *dest);
    uint16_t dsp_sub56(uint32_t *source, uint32_t *dest);
    void dsp_mul56(uint32_t source1, uint32_t source2, uint32_t *dest, uint8_t signe);
    void dsp_rnd56(uint32_t *dest);
    void dsp_abs_a();
    void dsp_abs_b();
    void dsp_adc_x_a();
    void dsp_adc_x_b();
    void dsp_adc_y_a();
    void dsp_adc_y_b();
    void dsp_add_b_a();
    void dsp_add_a_b();
    void dsp_add_x_a();
    void dsp_add_x_b();
    void dsp_add_y_a();
    void dsp_add_y_b();
    void dsp_add_x0_a();
    void dsp_add_x0_b();
    void dsp_add_y0_a();
    void dsp_add_y0_b();
    void dsp_add_x1_a();
    void dsp_add_x1_b();
    void dsp_add_y1_a();
    void dsp_add_y1_b();
    void dsp_addl_b_a();
    void dsp_addl_a_b();
    void dsp_addr_b_a();
    void dsp_addr_a_b();
    void dsp_and_x0_a();
    void dsp_and_x0_b();
    void dsp_and_y0_a();
    void dsp_and_y0_b();
    void dsp_and_x1_a();
    void dsp_and_x1_b();
    void dsp_and_y1_a();
    void dsp_and_y1_b();
    void dsp_asl_a();
    void dsp_asl_b();
    void dsp_asr_a();
    void dsp_asr_b();
    void dsp_clr_a();
    void dsp_clr_b();
    void dsp_cmp_b_a();
    void dsp_cmp_a_b();
    void dsp_cmp_x0_a();
    void dsp_cmp_x0_b();
    void dsp_cmp_y0_a();
    void dsp_cmp_y0_b();
    void dsp_cmp_x1_a();
    void dsp_cmp_x1_b();
    void dsp_cmp_y1_a();
    void dsp_cmp_y1_b();
    void dsp_cmpm_b_a();
    void dsp_cmpm_a_b();
    void dsp_cmpm_x0_a();
    void dsp_cmpm_x0_b();
    void dsp_cmpm_y0_a();
    void dsp_cmpm_y0_b();
    void dsp_cmpm_x1_a();
    void dsp_cmpm_x1_b();
    void dsp_cmpm_y1_a();
    void dsp_cmpm_y1_b();
    void dsp_eor_x0_a();
    void dsp_eor_x0_b();
    void dsp_eor_y0_a();
    void dsp_eor_y0_b();
    void dsp_eor_x1_a();
    void dsp_eor_x1_b();
    void dsp_eor_y1_a();
    void dsp_eor_y1_b();
    void dsp_lsl_a();
    void dsp_lsl_b();
    void dsp_lsr_a();
    void dsp_lsr_b();
    void dsp_mac_p_x0_x0_a();
    void dsp_mac_m_x0_x0_a();
    void dsp_mac_p_x0_x0_b();
    void dsp_mac_m_x0_x0_b();
    void dsp_mac_p_y0_y0_a();
    void dsp_mac_m_y0_y0_a();
    void dsp_mac_p_y0_y0_b();
    void dsp_mac_m_y0_y0_b();
    void dsp_mac_p_x1_x0_a();
    void dsp_mac_m_x1_x0_a();
    void dsp_mac_p_x1_x0_b();
    void dsp_mac_m_x1_x0_b();
    void dsp_mac_p_y1_y0_a();
    void dsp_mac_m_y1_y0_a();
    void dsp_mac_p_y1_y0_b();
    void dsp_mac_m_y1_y0_b();
    void dsp_mac_p_x0_y1_a();
    void dsp_mac_m_x0_y1_a();
    void dsp_mac_p_x0_y1_b();
    void dsp_mac_m_x0_y1_b();
    void dsp_mac_p_y0_x0_a();
    void dsp_mac_m_y0_x0_a();
    void dsp_mac_p_y0_x0_b();
    void dsp_mac_m_y0_x0_b();
    void dsp_mac_p_x1_y0_a();
    void dsp_mac_m_x1_y0_a();
    void dsp_mac_p_x1_y0_b();
    void dsp_mac_m_x1_y0_b();
    void dsp_mac_p_y1_x1_a();
    void dsp_mac_m_y1_x1_a();
    void dsp_mac_p_y1_x1_b();
    void dsp_mac_m_y1_x1_b();
    void dsp_macr_p_x0_x0_a();
    void dsp_macr_m_x0_x0_a();
    void dsp_macr_p_x0_x0_b();
    void dsp_macr_m_x0_x0_b();
    void dsp_macr_p_y0_y0_a();
    void dsp_macr_m_y0_y0_a();
    void dsp_macr_p_y0_y0_b();
    void dsp_macr_m_y0_y0_b();
    void dsp_macr_p_x1_x0_a();
    void dsp_macr_m_x1_x0_a();
    void dsp_macr_p_x1_x0_b();
    void dsp_macr_m_x1_x0_b();
    void dsp_macr_p_y1_y0_a();
    void dsp_macr_m_y1_y0_a();
    void dsp_macr_p_y1_y0_b();
    void dsp_macr_m_y1_y0_b();
    void dsp_macr_p_x0_y1_a();
    void dsp_macr_m_x0_y1_a();
    void dsp_macr_p_x0_y1_b();
    void dsp_macr_m_x0_y1_b();
    void dsp_macr_p_y0_x0_a();
    void dsp_macr_m_y0_x0_a();
    void dsp_macr_p_y0_x0_b();
    void dsp_macr_m_y0_x0_b();
    void dsp_macr_p_x1_y0_a();
    void dsp_macr_m_x1_y0_a();
    void dsp_macr_p_x1_y0_b();
    void dsp_macr_m_x1_y0_b();
    void dsp_macr_p_y1_x1_a();
    void dsp_macr_m_y1_x1_a();
    void dsp_macr_p_y1_x1_b();
    void dsp_macr_m_y1_x1_b();
    void dsp_move();
    void dsp_mpy_p_x0_x0_a();
    void dsp_mpy_m_x0_x0_a();
    void dsp_mpy_p_x0_x0_b();
    void dsp_mpy_m_x0_x0_b();
    void dsp_mpy_p_y0_y0_a();
    void dsp_mpy_m_y0_y0_a();
    void dsp_mpy_p_y0_y0_b();
    void dsp_mpy_m_y0_y0_b();
    void dsp_mpy_p_x1_x0_a();
    void dsp_mpy_m_x1_x0_a();
    void dsp_mpy_p_x1_x0_b();
    void dsp_mpy_m_x1_x0_b();
    void dsp_mpy_p_y1_y0_a();
    void dsp_mpy_m_y1_y0_a();
    void dsp_mpy_p_y1_y0_b();
    void dsp_mpy_m_y1_y0_b();
    void dsp_mpy_p_x0_y1_a();
    void dsp_mpy_m_x0_y1_a();
    void dsp_mpy_p_x0_y1_b();
    void dsp_mpy_m_x0_y1_b();
    void dsp_mpy_p_y0_x0_a();
    void dsp_mpy_m_y0_x0_a();
    void dsp_mpy_p_y0_x0_b();
    void dsp_mpy_m_y0_x0_b();
    void dsp_mpy_p_x1_y0_a();
    void dsp_mpy_m_x1_y0_a();
    void dsp_mpy_p_x1_y0_b();
    void dsp_mpy_m_x1_y0_b();
    void dsp_mpy_p_y1_x1_a();
    void dsp_mpy_m_y1_x1_a();
    void dsp_mpy_p_y1_x1_b();
    void dsp_mpy_m_y1_x1_b();
    void dsp_mpyr_p_x0_x0_a();
    void dsp_mpyr_m_x0_x0_a();
    void dsp_mpyr_p_x0_x0_b();
    void dsp_mpyr_m_x0_x0_b();
    void dsp_mpyr_p_y0_y0_a();
    void dsp_mpyr_m_y0_y0_a();
    void dsp_mpyr_p_y0_y0_b();
    void dsp_mpyr_m_y0_y0_b();
    void dsp_mpyr_p_x1_x0_a();
    void dsp_mpyr_m_x1_x0_a();
    void dsp_mpyr_p_x1_x0_b();
    void dsp_mpyr_m_x1_x0_b();
    void dsp_mpyr_p_y1_y0_a();
    void dsp_mpyr_m_y1_y0_a();
    void dsp_mpyr_p_y1_y0_b();
    void dsp_mpyr_m_y1_y0_b();
    void dsp_mpyr_p_x0_y1_a();
    void dsp_mpyr_m_x0_y1_a();
    void dsp_mpyr_p_x0_y1_b();
    void dsp_mpyr_m_x0_y1_b();
    void dsp_mpyr_p_y0_x0_a();
    void dsp_mpyr_m_y0_x0_a();
    void dsp_mpyr_p_y0_x0_b();
    void dsp_mpyr_m_y0_x0_b();
    void dsp_mpyr_p_x1_y0_a();
    void dsp_mpyr_m_x1_y0_a();
    void dsp_mpyr_p_x1_y0_b();
    void dsp_mpyr_m_x1_y0_b();
    void dsp_mpyr_p_y1_x1_a();
    void dsp_mpyr_m_y1_x1_a();
    void dsp_mpyr_p_y1_x1_b();
    void dsp_mpyr_m_y1_x1_b();
    void dsp_neg_a();
    void dsp_neg_b();
    void dsp_nop();
    void dsp_not_a();
    void dsp_not_b();
    void dsp_or_x0_a();
    void dsp_or_x0_b();
    void dsp_or_y0_a();
    void dsp_or_y0_b();
    void dsp_or_x1_a();
    void dsp_or_x1_b();
    void dsp_or_y1_a();
    void dsp_or_y1_b();
    void dsp_rnd_a();
    void dsp_rnd_b();
    void dsp_rol_a();
    void dsp_rol_b();
    void dsp_ror_a();
    void dsp_ror_b();
    void dsp_sbc_x_a();
    void dsp_sbc_x_b();
    void dsp_sbc_y_a();
    void dsp_sbc_y_b();
    void dsp_sub_b_a();
    void dsp_sub_a_b();
    void dsp_sub_x_a();
    void dsp_sub_x_b();
    void dsp_sub_y_a();
    void dsp_sub_y_b();
    void dsp_sub_x0_a();
    void dsp_sub_x0_b();
    void dsp_sub_y0_a();
    void dsp_sub_y0_b();
    void dsp_sub_x1_a();
    void dsp_sub_x1_b();
    void dsp_sub_y1_a();
    void dsp_sub_y1_b();
    void dsp_subl_a();
    void dsp_subl_b();
    void dsp_subr_a();
    void dsp_subr_b();
    void dsp_tfr_b_a();
    void dsp_tfr_a_b();
    void dsp_tfr_x0_a();
    void dsp_tfr_x0_b();
    void dsp_tfr_y0_a();
    void dsp_tfr_y0_b();
    void dsp_tfr_x1_a();
    void dsp_tfr_x1_b();
    void dsp_tfr_y1_a();
    void dsp_tfr_y1_b();
    void dsp_tst_a();
    void dsp_tst_b();

    static const Op opcodes8h[512];
    static const Op opcodes_parmove[16];
    static const Op opcodes_alu[256];
};
