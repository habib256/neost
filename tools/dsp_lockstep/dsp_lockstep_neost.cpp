// =============================================================================
//  dsp_lockstep_neost.cpp — accès à l'état interne du cœur NeoST pour le banc
//  différentiel (ne pas inclure ici les en-têtes de Hatari : macros homonymes).
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
// =============================================================================
#include "io/Dsp56001Core.hpp"
#include "snap.hpp"
#include <cstring>

void neostRead(const Dsp56001& d, Snap& s) {
    const Dsp56001::Core::State& c = d.core().S;
    std::memset(&s, 0, sizeof s);
    for (int i = 0; i < 64; ++i) s.registers[i] = c.registers[i];
    s.pc = c.pc;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 16; ++i) s.stack[j][i] = c.stack[j][i];
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 64; ++i) s.periph[j][i] = c.periph[j][i];
    s.htx = c.dsp_host_htx; s.rtx = c.dsp_host_rtx;
    for (int i = 0; i < 12; ++i) s.hostport[i] = c.hostport[i];
    const auto& q = c.ssi;
    s.ssi_wl = q.cra_word_length; s.ssi_mask = q.cra_word_mask; s.ssi_div = q.cra_frame_rate_divider;
    s.ssi_srcclk = q.crb_src_clock; s.ssi_shfd = q.crb_shifter; s.ssi_syn = q.crb_synchro;
    s.ssi_mode = q.crb_mode; s.ssi_te = q.crb_te; s.ssi_re = q.crb_re; s.ssi_tie = q.crb_tie;
    s.ssi_rie = q.crb_rie; s.ssi_tx = q.TX; s.ssi_rx = q.RX; s.ssi_tval = q.transmit_value;
    s.ssi_rval = q.received_value; s.ssi_wtx = q.waitFrameTX; s.ssi_wrx = q.waitFrameRX;
    s.ssi_hs = q.dspPlay_handshakeMode_frame;
    s.loop_rep = c.loop_rep; s.pc_on_rep = c.pc_on_rep;
    s.int_state = c.interrupt_state; s.int_fetch = c.interrupt_instr_fetch;
    s.int_save_pc = c.interrupt_save_pc; s.int_ipl = c.interrupt_IplToRaise;
    s.int_count = c.interrupt_pipeline_count; s.int_status = c.interrupt_status;
    s.int_enable = c.interrupt_enable; s.int_mask = c.interrupt_mask;
    for (int i = 0; i < 3; ++i) s.int_level[i] = c.interrupt_mask_level[i];
    s.int_edge = c.interrupt_edgetriggered_mask;
    for (int i = 0; i < 2; ++i) { s.agu_reg[i] = c.agu_pipeline_reg[i]; s.agu_val[i] = c.agu_pipeline_val[i]; }
    s.instr_cycle = c.instr_cycle;
}

void neostWrite(Dsp56001& d, const Snap& s) {
    Dsp56001::Core::State& c = d.core().S;
    for (int i = 0; i < 64; ++i) c.registers[i] = s.registers[i];
    c.pc = uint16_t(s.pc);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 16; ++i) c.stack[j][i] = uint16_t(s.stack[j][i]);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 64; ++i) c.periph[j][i] = s.periph[j][i];
    c.dsp_host_htx = s.htx; c.dsp_host_rtx = s.rtx;
    for (int i = 0; i < 12; ++i) c.hostport[i] = uint8_t(s.hostport[i]);
    auto& q = c.ssi;
    q.cra_word_length = uint16_t(s.ssi_wl); q.cra_word_mask = s.ssi_mask;
    q.cra_frame_rate_divider = uint16_t(s.ssi_div); q.crb_src_clock = uint16_t(s.ssi_srcclk);
    q.crb_shifter = uint16_t(s.ssi_shfd); q.crb_synchro = uint16_t(s.ssi_syn);
    q.crb_mode = uint16_t(s.ssi_mode); q.crb_te = uint16_t(s.ssi_te); q.crb_re = uint16_t(s.ssi_re);
    q.crb_tie = uint16_t(s.ssi_tie); q.crb_rie = uint16_t(s.ssi_rie); q.TX = s.ssi_tx; q.RX = s.ssi_rx;
    q.transmit_value = s.ssi_tval; q.received_value = s.ssi_rval;
    q.waitFrameTX = uint16_t(s.ssi_wtx); q.waitFrameRX = uint16_t(s.ssi_wrx);
    q.dspPlay_handshakeMode_frame = s.ssi_hs;
    c.loop_rep = s.loop_rep; c.pc_on_rep = s.pc_on_rep;
    c.interrupt_state = uint16_t(s.int_state); c.interrupt_instr_fetch = uint16_t(s.int_fetch);
    c.interrupt_save_pc = uint16_t(s.int_save_pc); c.interrupt_IplToRaise = uint16_t(s.int_ipl);
    c.interrupt_pipeline_count = uint16_t(s.int_count); c.interrupt_status = s.int_status;
    c.interrupt_enable = s.int_enable; c.interrupt_mask = s.int_mask;
    for (int i = 0; i < 3; ++i) c.interrupt_mask_level[i] = s.int_level[i];
    c.interrupt_edgetriggered_mask = s.int_edge;
    for (int i = 0; i < 2; ++i) { c.agu_pipeline_reg[i] = uint16_t(s.agu_reg[i]); c.agu_pipeline_val[i] = uint16_t(s.agu_val[i]); }
    c.instr_cycle = uint16_t(s.instr_cycle);
    const uint8_t mapped = (c.registers[dsp56k::DSP_REG_OMR] & 3) == 1;
    c.bootMapped = mapped; c.bootMapTarget = mapped; c.bootMapDelay = 0;
}

void neostReadMem(const Dsp56001& d, Mem& m) {
    const Dsp56001::Core::State& c = d.core().S;
    std::memcpy(m.ramext, c.ramext, sizeof m.ramext);
    std::memcpy(m.ramint, c.ramint, sizeof m.ramint);
}

void neostWriteMem(Dsp56001& d, const Mem& m) {
    Dsp56001::Core::State& c = d.core().S;
    std::memcpy(c.ramext, m.ramext, sizeof m.ramext);
    std::memcpy(c.ramint, m.ramint, sizeof m.ramint);
}

bool neostBootRomPending(const Dsp56001& d) {
    const Dsp56001::Core::State& c = d.core().S;
    return c.bootMapped || c.bootMapDelay;
}
