// =============================================================================
//  snap.hpp — image comparable de l'état d'un DSP56001, commune au modèle de Hatari et
//  au cœur NeoST (tools/dsp_lockstep). Aucune macro : cet en-tête est inclus à la fois
//  à côté des en-têtes C de Hatari et à côté de Dsp56001Core.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
// =============================================================================
#pragma once
#include <cstdint>

class Dsp56001;

struct Snap {
    uint32_t registers[64];
    uint32_t pc;
    uint32_t stack[2][16];
    uint32_t periph[2][64];
    uint32_t htx, rtx;
    uint32_t hostport[12];
    // SSI, dans l'ordre de dsp_core_ssi_t
    uint32_t ssi_wl, ssi_mask, ssi_div, ssi_srcclk, ssi_shfd, ssi_syn, ssi_mode, ssi_te, ssi_re,
             ssi_tie, ssi_rie, ssi_tx, ssi_rx, ssi_tval, ssi_rval, ssi_wtx, ssi_wrx, ssi_hs;
    uint32_t loop_rep, pc_on_rep;
    uint32_t int_state, int_fetch, int_save_pc, int_ipl, int_count;
    uint32_t int_status, int_enable, int_mask, int_level[3], int_edge;
    uint32_t agu_reg[2], agu_val[2];
    uint32_t instr_cycle;
};

struct Mem {
    uint32_t ramext[32768];
    uint32_t ramint[3][512];
};

// Côté NeoST (dsp_lockstep_neost.cpp).
void neostRead(const Dsp56001& d, Snap& s);
void neostWrite(Dsp56001& d, const Snap& s);
void neostReadMem(const Dsp56001& d, Mem& m);
void neostWriteMem(Dsp56001& d, const Mem& m);
bool neostBootRomPending(const Dsp56001& d);   // mode 1 visible ou en cours de projection
