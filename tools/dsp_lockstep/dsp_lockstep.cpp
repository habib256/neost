// =============================================================================
//  dsp_lockstep.cpp — banc différentiel du DSP56001 : le cœur NeoST (src/io/Dsp56001*)
//  contre dsp_cpu.c et dsp_core.c de Hatari, compilés à part, instruction par
//  instruction, sur des flux aléatoires d'instructions valides.
//
//  POURQUOI. Le cœur NeoST est un portage de Hatari corrigé là où le manuel Motorola le
//  contredit. Le banc vérifie deux choses : que le portage est exact partout ailleurs
//  (tout écart non classé est un bug de NeoST), et que chaque correction voulue ne
//  touche que les cas qu'elle vise. Une correction voulue est « neutralisée » côté
//  Hatari et comptée : dans le code (patch_hatari.py remplace trois fonctions de
//  dsp_cpu.c par le calcul du manuel en comptant les cas où l'original diffère) ou
//  ici, après l'instruction. L'arrêt d'une exécution avant une instruction
//  volontairement différente (SWI, WAIT, STOP, RESET) est compté aussi.
//
//  Méthode reprise de APDSP56001 tb/tb_lockstep.cpp et tb/tb_tests.cpp @ a8d5b06c81cf
//  (© 2026 Adam Polkosnik, GPL-2.0-or-later), sans RTL : ici les deux modèles sont du
//  logiciel.
//
//  Construction : tools/dsp_lockstep/build.sh (Hatari configuré dans extern/hatari).
//  Usage : dsp_lockstep [--seeds N] [--insns M] [--seed0 S] [--tos-bcr] [--verbose]
//          dsp_lockstep --mips     (coût par instruction sur une boucle MAC)
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <map>
#include <string>
#include <vector>

extern "C" {
#include "dsp_core.h"
#include "dsp_cpu.h"
extern int hatari_sc1_calls, hatari_sc2_calls;
extern uint32_t hatari_sc2_last;
extern uint64_t hatari_dev_bitrev, hatari_dev_limiter, hatari_dev_enddo;   // patch_hatari.py
}

#include "io/Dsp56001.hpp"
#include "util/Log.hpp"
#include "snap.hpp"
#include "gen.hpp"
#include "opnames.inc"   // hatari_opcodes8h[512], hatari_opcodes_alu[256] (build.sh)

bool alu_defined(uint32_t a) { return std::strcmp(hatari_opcodes_alu[a & 255], "dsp_undefined") != 0; }

namespace {

const char* hatariClass(uint32_t w) {
    if (w >= 0x100000) {
        switch ((w >> 20) & 15) {
        case 1: return "dsp_pm_1";
        case 2: case 3: return "dsp_pm_2";
        case 4: return ((w & 0xf40000) == 0x400000) ? "dsp_pm_4x" : "dsp_pm_5";
        case 5: case 6: case 7: return "dsp_pm_5";
        default: return "dsp_pm_8";
        }
    }
    uint32_t v = ((w >> 11) & (63 << 3)) + ((w >> 5) & 7);
    return hatari_opcodes8h[v];
}

// ---- côté Hatari ---------------------------------------------------------------
int g_hreq = 0;
void hostIrq(int set) { g_hreq = set ? 1 : 0; }

void hatariRead(Snap& s) {
    std::memset(&s, 0, sizeof s);
    for (int i = 0; i < 64; ++i) s.registers[i] = dsp_core.registers[i];
    s.pc = dsp_core.pc;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 16; ++i) s.stack[j][i] = dsp_core.stack[j][i];
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 64; ++i) s.periph[j][i] = dsp_core.periph[j][i];
    s.htx = dsp_core.dsp_host_htx; s.rtx = dsp_core.dsp_host_rtx;
    for (int i = 0; i < 12; ++i) s.hostport[i] = dsp_core.hostport[i];
    const dsp_core_ssi_t& q = dsp_core.ssi;
    s.ssi_wl = q.cra_word_length; s.ssi_mask = q.cra_word_mask; s.ssi_div = q.cra_frame_rate_divider;
    s.ssi_srcclk = q.crb_src_clock; s.ssi_shfd = q.crb_shifter; s.ssi_syn = q.crb_synchro;
    s.ssi_mode = q.crb_mode; s.ssi_te = q.crb_te; s.ssi_re = q.crb_re; s.ssi_tie = q.crb_tie;
    s.ssi_rie = q.crb_rie; s.ssi_tx = q.TX; s.ssi_rx = q.RX; s.ssi_tval = q.transmit_value;
    s.ssi_rval = q.received_value; s.ssi_wtx = q.waitFrameTX; s.ssi_wrx = q.waitFrameRX;
    s.ssi_hs = q.dspPlay_handshakeMode_frame;
    s.loop_rep = dsp_core.loop_rep; s.pc_on_rep = dsp_core.pc_on_rep;
    s.int_state = dsp_core.interrupt_state; s.int_fetch = dsp_core.interrupt_instr_fetch;
    s.int_save_pc = dsp_core.interrupt_save_pc; s.int_ipl = dsp_core.interrupt_IplToRaise;
    s.int_count = dsp_core.interrupt_pipeline_count; s.int_status = dsp_core.interrupt_status;
    s.int_enable = dsp_core.interrupt_enable; s.int_mask = dsp_core.interrupt_mask;
    for (int i = 0; i < 3; ++i) s.int_level[i] = dsp_core.interrupt_mask_level[i];
    s.int_edge = dsp_core.interrupt_edgetriggered_mask;
    for (int i = 0; i < 2; ++i) { s.agu_reg[i] = dsp_core.agu_pipeline_reg[i]; s.agu_val[i] = dsp_core.agu_pipeline_val[i]; }
    s.instr_cycle = dsp_core.instr_cycle;
}

void hatariWrite(const Snap& s) {
    for (int i = 0; i < 64; ++i) dsp_core.registers[i] = s.registers[i];
    dsp_core.pc = uint16_t(s.pc);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 16; ++i) dsp_core.stack[j][i] = uint16_t(s.stack[j][i]);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 64; ++i) dsp_core.periph[j][i] = s.periph[j][i];
    dsp_core.dsp_host_htx = s.htx; dsp_core.dsp_host_rtx = s.rtx;
    for (int i = 0; i < 12; ++i) dsp_core.hostport[i] = uint8_t(s.hostport[i]);
    dsp_core_ssi_t& q = dsp_core.ssi;
    q.cra_word_length = uint16_t(s.ssi_wl); q.cra_word_mask = s.ssi_mask;
    q.cra_frame_rate_divider = uint16_t(s.ssi_div); q.crb_src_clock = uint16_t(s.ssi_srcclk);
    q.crb_shifter = uint16_t(s.ssi_shfd); q.crb_synchro = uint16_t(s.ssi_syn);
    q.crb_mode = uint16_t(s.ssi_mode); q.crb_te = uint16_t(s.ssi_te); q.crb_re = uint16_t(s.ssi_re);
    q.crb_tie = uint16_t(s.ssi_tie); q.crb_rie = uint16_t(s.ssi_rie); q.TX = s.ssi_tx; q.RX = s.ssi_rx;
    q.transmit_value = s.ssi_tval; q.received_value = s.ssi_rval;
    q.waitFrameTX = uint16_t(s.ssi_wtx); q.waitFrameRX = uint16_t(s.ssi_wrx);
    q.dspPlay_handshakeMode_frame = s.ssi_hs;
    dsp_core.loop_rep = s.loop_rep; dsp_core.pc_on_rep = s.pc_on_rep;
    dsp_core.interrupt_state = uint16_t(s.int_state); dsp_core.interrupt_instr_fetch = uint16_t(s.int_fetch);
    dsp_core.interrupt_save_pc = uint16_t(s.int_save_pc); dsp_core.interrupt_IplToRaise = uint16_t(s.int_ipl);
    dsp_core.interrupt_pipeline_count = uint16_t(s.int_count); dsp_core.interrupt_status = s.int_status;
    dsp_core.interrupt_enable = s.int_enable; dsp_core.interrupt_mask = s.int_mask;
    for (int i = 0; i < 3; ++i) dsp_core.interrupt_mask_level[i] = s.int_level[i];
    dsp_core.interrupt_edgetriggered_mask = s.int_edge;
    for (int i = 0; i < 2; ++i) { dsp_core.agu_pipeline_reg[i] = uint16_t(s.agu_reg[i]); dsp_core.agu_pipeline_val[i] = uint16_t(s.agu_val[i]); }
    dsp_core.instr_cycle = uint16_t(s.instr_cycle);
}

void hatariReadMem(Mem& m) {
    std::memcpy(m.ramext, dsp_core.ramext, sizeof m.ramext);
    std::memcpy(m.ramint, dsp_core.ramint, sizeof m.ramint);
}

// ---- comparaison -------------------------------------------------------------------
struct Diff {
    int n = 0;
    std::string first;
    void add(const char* name, int idx, uint32_t h, uint32_t o) {
        if (h == o) return;
        if (n < 6) {
            char b[96];
            if (idx >= 0) std::snprintf(b, sizeof b, " %s[%d] hatari=%06x neost=%06x", name, idx, h, o);
            else std::snprintf(b, sizeof b, " %s hatari=%06x neost=%06x", name, h, o);
            first += b;
        }
        ++n;
    }
};

Diff compare(const Snap& h, const Snap& o) {
    Diff d;
    for (int i = 0; i < 64; ++i) d.add("reg", i, h.registers[i], o.registers[i]);
    d.add("pc", -1, h.pc, o.pc);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 16; ++i) d.add(j ? "ssl" : "ssh", i, h.stack[j][i], o.stack[j][i]);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 64; ++i) d.add(j ? "Y:periph" : "X:periph", i, h.periph[j][i], o.periph[j][i]);
    d.add("htx", -1, h.htx, o.htx); d.add("rtx", -1, h.rtx, o.rtx);
    for (int i = 0; i < 12; ++i) d.add("hostport", i, h.hostport[i], o.hostport[i]);
#define C(f) d.add(#f, -1, h.f, o.f)
    C(ssi_wl); C(ssi_mask); C(ssi_div); C(ssi_srcclk); C(ssi_shfd); C(ssi_syn); C(ssi_mode); C(ssi_te);
    C(ssi_re); C(ssi_tie); C(ssi_rie); C(ssi_tx); C(ssi_rx); C(ssi_tval); C(ssi_rval); C(ssi_wtx);
    C(ssi_wrx); C(ssi_hs); C(loop_rep); C(pc_on_rep); C(int_state); C(int_fetch); C(int_save_pc);
    C(int_count); C(int_status); C(int_enable); C(int_mask); C(int_edge); C(instr_cycle);
    if (h.int_state) C(int_ipl);
#undef C
    for (int i = 0; i < 3; ++i) d.add("int_level", i, h.int_level[i], o.int_level[i]);
    d.add("agu_reg", 0, h.agu_reg[0], o.agu_reg[0]);
    if (h.agu_reg[0]) d.add("agu_val", 0, h.agu_val[0], o.agu_val[0]);
    return d;
}

Diff compareMem(const Mem& h, const Mem& o) {
    Diff d;
    if (std::memcmp(&h, &o, sizeof h) == 0) return d;
    for (int i = 0; i < 32768; ++i) d.add("ramext", i, h.ramext[i], o.ramext[i]);
    for (int s = 0; s < 3; ++s)
        for (int i = 0; i < 512; ++i) d.add(s == 0 ? "X:int" : s == 1 ? "Y:int" : "P:int", i, h.ramint[s][i], o.ramint[s][i]);
    return d;
}

// ---- statistiques -------------------------------------------------------------------
struct Stats {
    uint64_t insns = 0, mismatching = 0, cycleMatch = 0, hostEvents = 0, ssiEvents = 0;
    uint64_t interrupts = 0, longInterrupts = 0;
    uint64_t runs = 0, stoppedSwiWaitStop = 0, stoppedUndefined = 0, stoppedMode1 = 0, stuck = 0;
    // Écarts voulus, neutralisés côté Hatari.
    uint64_t devIllegalCycles = 0, devOriOmr = 0, devCrbRearm = 0, devSsiNormalFs = 0, devShfd = 0;
    std::map<std::string, uint64_t> classes;
    std::map<std::string, uint64_t> mismatchClasses;
};

struct Options { int seeds = 200; int insns = 20000; int seed0 = 1; bool verbose = false; bool mips = false; bool tosBcr = false; };

// Coût : boucle FIR typique, DO externe + REP interne sur MAC à double transfert
// parallèle (X:(R0)+,X0 Y:(R4)+,Y0), modulo 256 sur R0 et R4. Instructions par
// seconde hôte, NeoST puis Hatari sur le même programme.
void measureMips() {
    const uint32_t mac = enc::xymove(true, 0, 3, 0, true, 0, 3, 0, 0xd2);   // MAC X0,Y0,A X:(R0)+,X0 Y:(R4)+,Y0
    const uint32_t prog[] = {
        enc::do_imm(0xfff), 0x0005,     // 0 DO #4095,$5
        enc::rep_imm(0x20),             // 2 REP #32
        mac,                            // 3
        enc::alu(0x11),                 // 4 RND A  (pas de transfert)
        enc::nop(),                     // 5 fin de boucle
        enc::jmp(0),                    // 6
    };
    const uint64_t target = 400000000;  // cycles DSP (12,5 s de Falcon)
    Dsp56001 d;
    d.skipBootstrap();
    for (unsigned i = 0; i < sizeof prog / sizeof prog[0]; ++i) d.poke(Dsp56001::P, uint16_t(i), prog[i]);
    for (int r : {0x20, 0x24}) d.setReg(unsigned(r), 0xff);               // M0, M4 : modulo 256
    for (int i = 0; i < 256; ++i) { d.poke(Dsp56001::X, uint16_t(i), uint32_t(i * 0x10101)); d.poke(Dsp56001::Y, uint16_t(i), uint32_t(0x7fffff - i)); }
    uint64_t n = 0;
    auto t0 = std::chrono::steady_clock::now();
    while (d.cycles() < target) { d.step(); ++n; }
    double s1 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("NeoST : %llu instructions, %llu cycles DSP en %.3f s : %.1f M instr/s hôte, %.2f × le temps réel (16 MIPS à 32 MHz)\n",
                (unsigned long long)n, (unsigned long long)d.cycles(), s1, n / s1 / 1e6, (d.cycles() / 2.0 / 16e6) / s1);

    dsp_core_reset();
    dsp_core_write_host(0, 0x08);
    dsp_core_write_host(0, 0x00);
    for (unsigned i = 0; i < sizeof prog / sizeof prog[0]; ++i) dsp_core.ramint[2][i] = prog[i];
    dsp_core.registers[DSP_REG_M0] = 0xff; dsp_core.registers[DSP_REG_M4] = 0xff;
    for (int i = 0; i < 256; ++i) { dsp_core.ramint[0][i] = uint32_t(i * 0x10101) & 0xffffff; dsp_core.ramint[1][i] = uint32_t(0x7fffff - i); }
    dsp_core.pc = 0;
    uint64_t hn = 0, hc = 0;
    t0 = std::chrono::steady_clock::now();
    while (hc < target) { dsp56k_execute_instruction(); hc += dsp_core.instr_cycle; ++hn; }
    double s2 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("Hatari : %llu instructions en %.3f s : %.1f M instr/s hôte\n", (unsigned long long)hn, s2, hn / s2 / 1e6);
}

void runSeed(int sd, const Options& opt, Stats& st) {
    Rng rng(sd);
    Gen gen(rng);
    const bool fuzzHost = (sd % 3) == 1, fuzzSsi = (sd % 3) == 2;
    gen.opt.pct_periph = (sd % 4 == 0) ? 20 : 6;

    // Mémoires : programme partout en P (interne et externe), données aléatoires.
    std::vector<uint32_t> prog(0x10000, 0);
    gen.fill_program(prog, 0x0000, 0x8000);
    static Mem mem;
    for (int i = 0; i < 512; ++i) mem.ramint[2][i] = prog[i] & 0xffffff;
    for (int i = 0; i < 32768; ++i) mem.ramext[i] = prog[i] & 0xffffff;
    for (int i = 0; i < 0x200; ++i) mem.ramext[i] = gen.data24();
    for (int i = 0; i < 256; ++i) { mem.ramint[0][i] = gen.data24(); mem.ramint[1][i] = gen.data24(); }
    for (int i = 256; i < 512; ++i) { mem.ramint[0][i] = 0; mem.ramint[1][i] = 0; }
    for (int v = 0; v < 0x40; v += 2) {
        uint32_t k = rng.below(100);
        if (k < 25) mem.ramint[2][v] = enc::jsr(0x40 + rng.below(0x1c0));
        else if (k < 32) mem.ramint[2][v] = enc::jmp(0x40 + rng.below(0x1c0));
        else if (k < 40) { mem.ramint[2][v] = 0; mem.ramint[2][v + 1] = enc::jsr(0x40 + rng.below(0x1c0)); }
    }
    RegState regs;
    gen.random_state(regs);
    // Préambule : priorités d'interruption hôte/SSI, CRA/CRB (SHFD rarement).
    {
        uint16_t pc = regs.pc;
        auto put = [&](uint32_t w0, uint32_t w1) {
            mem.ramint[2][pc & 0x1ff] = w0; mem.ramint[2][(pc + 1) & 0x1ff] = w1 & 0xffffff; pc += 2;
        };
        if (rng.chance(80)) put(enc::movep_xy(true, 0, enc::EA_IMM, 0, 0x3f), rng.below(0x10000) & 0x3c00);
        if (rng.chance(80)) put(enc::movep_xy(true, 0, enc::EA_IMM, 0, 0x28), rng.below(32));
        if (rng.chance(50)) put(enc::movep_xy(true, 0, enc::EA_IMM, 0, 0x2c), rng.u32() & 0x7fff);
        if (rng.chance(50)) put(enc::movep_xy(true, 0, enc::EA_IMM, 0, 0x2d), rng.u32() & (rng.chance(90) ? 0xfa3f : 0xfa7f));
        if (rng.chance(20)) put(enc::movep_xy(true, 0, enc::EA_IMM, 0, 0x23), rng.u32() & 0x3f);
    }

    // Une graine doit donner la même trace seule et dans une série. Le reset
    // seul laisse des données dans le SSI. Repartir des deux cœurs neufs.
    g_hreq = 0;
    dsp_core_init(hostIrq);
    dsp_core_reset();
    // [C] TOS 4.04, $E4AA99–$E4ABC5 : MOVEP #0,X:$FFFE dans les chargeurs.
    // Ne poser cette valeur qu'au départ. Toute écriture du programme reste visible.
    if (opt.tosBcr) dsp_core.periph[DSP_SPACE_X][DSP_BCR] = 0;
    dsp_core_write_host(0, 0x08);
    dsp_core_write_host(0, 0x00);
    std::memcpy(dsp_core.ramext, mem.ramext, sizeof mem.ramext);
    std::memcpy(dsp_core.ramint, mem.ramint, sizeof mem.ramint);
    uint32_t* R = dsp_core.registers;
    R[DSP_REG_X0] = regs.x0; R[DSP_REG_X1] = regs.x1; R[DSP_REG_Y0] = regs.y0; R[DSP_REG_Y1] = regs.y1;
    R[DSP_REG_A0] = regs.a0; R[DSP_REG_A1] = regs.a1; R[DSP_REG_A2] = regs.a2;
    R[DSP_REG_B0] = regs.b0; R[DSP_REG_B1] = regs.b1; R[DSP_REG_B2] = regs.b2;
    for (int i = 0; i < 8; ++i) { R[DSP_REG_R0 + i] = regs.r[i]; R[DSP_REG_N0 + i] = regs.n[i]; R[DSP_REG_M0 + i] = regs.m[i]; }
    R[DSP_REG_SR] = regs.sr; R[DSP_REG_OMR] = regs.omr; R[DSP_REG_SP] = regs.sp;
    R[DSP_REG_LA] = regs.la; R[DSP_REG_LC] = regs.lc;
    for (int i = 0; i < 16; ++i) { dsp_core.stack[0][i] = regs.ssh[i]; dsp_core.stack[1][i] = regs.ssl[i]; }
    R[DSP_REG_SSH] = regs.ssh[regs.sp & 15]; R[DSP_REG_SSL] = regs.ssl[regs.sp & 15];
    dsp_core.pc = regs.pc;

    // NeoST : copie exacte de l'état de départ de Hatari (les écarts de reset sont
    // couverts par le selftest).
    Dsp56001 neo;
    neo.skipBootstrap();
    Snap hs, ns;
    hatariRead(hs);
    neostWrite(neo, hs);
    neostWriteMem(neo, mem);

    ++st.runs;
    const auto startInsns = st.insns;
    uint16_t hist[256];
    int hn = 0, mis = 0;
    for (int i = 0; i < opt.insns; ++i) {
        const uint32_t w = dsp_core.pc < 0x200 ? dsp_core.ramint[2][dsp_core.pc] : dsp_core.ramext[dsp_core.pc & 0x7fff];
        if (w == 0x000006 || w == 0x000086 || w == 0x000087 || w == 0x000084) { ++st.stoppedSwiWaitStop; break; }
        const char* cls = hatariClass(w);
        // Opcode indéfini : NeoST lève III (UM § 8.2.1.2), Hatari boucle. Fin d'exécution.
        const bool op8h0Defined = w == 0x000000 || w == 0x000004 || w == 0x000005 || w == 0x000006
                               || w == 0x00000c || w == 0x000084 || w == 0x000086 || w == 0x000087
                               || w == 0x00008c;
        if (!std::strcmp(cls, "dsp_undefined") || (!std::strcmp(cls, "opcode8h_0") && !op8h0Defined)
            || (w >= 0x100000 && !alu_defined(w & 0xff))
            || (!std::strcmp(cls, "dsp_pm_0") && !alu_defined(w & 0xff))) { ++st.stoppedUndefined; break; }
        st.classes[cls]++;

        Snap pre;
        hatariRead(pre);
        const uint32_t preCrb = dsp_core.periph[0][DSP_SSI_CRB];
        const uint16_t prevState = dsp_core.interrupt_state;

        dsp56k_execute_instruction();
        neo.step();

        // Écarts voulus, rejoués côté Hatari selon le manuel (voir Dsp56001*.cpp).
        if (w == 0x000005) { dsp_core.instr_cycle += 6; ++st.devIllegalCycles; }
        if (!std::strcmp(cls, "dsp_ori") && (w & 3) == 2) {  // ORI #xx,OMR : bits définis seuls
            if (dsp_core.registers[DSP_REG_OMR] & ~0xc7u) ++st.devOriOmr;
            dsp_core.registers[DSP_REG_OMR] &= 0xc7;
        }
        {
            const uint32_t crb = dsp_core.periph[0][DSP_SSI_CRB];
            const bool te = !(preCrb & (1 << DSP_SSI_CRB_TE)) && (crb & (1 << DSP_SSI_CRB_TE));
            const bool re = !(preCrb & (1 << DSP_SSI_CRB_RE)) && (crb & (1 << DSP_SSI_CRB_RE));
            if (te) dsp_core.ssi.waitFrameTX = 1;
            if (re) dsp_core.ssi.waitFrameRX = 1;
            if (te || re) ++st.devCrbRearm;
        }
        if (dsp_core.interrupt_state == DSP_INTERRUPT_DISABLED && dsp_core.interrupt_pipeline_count == 5) ++st.interrupts;
        if (dsp_core.interrupt_state == DSP_INTERRUPT_LONG && prevState != DSP_INTERRUPT_LONG) ++st.longInterrupts;

        // Événements 68030 et SSI, appliqués aux deux modèles entre deux instructions.
        if (fuzzHost && rng.chance(6)) {
            ++st.hostEvents;
            static const int offs[] = {0, 1, 3, 5, 6, 7, 7, 7, 2, 4};
            const int off = offs[rng.below(10)];
            if (rng.chance(55)) {
                uint8_t v = uint8_t(rng.u32());
                if (off == 0) v &= rng.chance(80) ? 0x7b : 0xff;
                if (off == 1 && rng.chance(70)) v &= 0x7f;
                dsp_core_write_host(off, v);
                neo.hostWrite8(unsigned(off), v);
            } else {
                const uint8_t a = dsp_core_read_host(off), b = neo.hostRead8(unsigned(off));
                if (a != b) {
                    // Compté dans st.mismatching : le code de sortie doit le dire (avant le
                    // 2026-12-04, un écart de lecture hôte laissait le banc sortir à 0).
                    ++st.mismatching;
                    st.mismatchClasses["host read"]++;
                    ++mis;
                    std::printf("  seed %d insn %d: host read $FFA20%d hatari=%02x neost=%02x\n", sd, i, off, a, b);
                }
            }
        }
        if (fuzzSsi && rng.chance(8)) {
            ++st.ssiEvents;
            const bool txEn = rng.chance(70), rxEn = rng.chance(70);
            const bool frame = rng.chance(30), rxFrame = rng.chance(30);
            const uint32_t rxData = (uint32_t)(int32_t)(int16_t)rng.u32() & 0xffffff;
            const bool shfd = dsp_core.ssi.crb_shifter != 0;
            if (txEn) {
                // [B] UM p. 11-80 : la synchro de trame lève l'attente en mode normal aussi.
                if (frame && !dsp_core.ssi.crb_mode && dsp_core.ssi.waitFrameTX) { dsp_core.ssi.waitFrameTX = 0; ++st.devSsiNormalFs; }
                dsp_core_ssi_Receive_SC2(frame ? 1 : 0);
                dsp_core_ssi_Receive_SCK();
                neo.ssiTxFrameSync(frame);
                neo.ssiTransmit();
            }
            if (rxEn) {
                dsp_core.ssi.received_value = rxData;
                if (rxFrame && !dsp_core.ssi.crb_mode && dsp_core.ssi.waitFrameRX) { dsp_core.ssi.waitFrameRX = 0; ++st.devSsiNormalFs; }
                dsp_core_ssi_Receive_SC1(rxFrame ? 1 : 0);
                dsp_core_ssi_Receive_SC0();
                neo.ssiRxFrameSync(rxFrame);
                neo.ssiReceive(rxData);
            }
            if (shfd) {                                    // SHFD : NeoST retourne les WL bits
                Snap n2; neostRead(neo, n2);
                dsp_core.ssi.RX = n2.ssi_rx; dsp_core.ssi.transmit_value = n2.ssi_tval;
                ++st.devShfd;
            }
        }

        if (neostBootRomPending(neo)) { ++st.stoppedMode1; break; }

        hatariRead(hs);
        neostRead(neo, ns);
        Diff d = compare(hs, ns);
        ++st.insns;
        if (hs.instr_cycle == ns.instr_cycle) ++st.cycleMatch;
        Diff dm;
        if ((i & 255) == 255 || d.n) {
            static Mem hm, nm;
            hatariReadMem(hm);
            neostReadMem(neo, nm);
            dm = compareMem(hm, nm);
        }
        if (d.n || dm.n) {
            ++st.mismatching;
            ++mis;
            st.mismatchClasses[cls]++;
            if (opt.verbose || mis <= 3)
                std::printf("  seed %d insn %d P:%04x %06x (%s):%s%s\n", sd, i, pre.pc, w, cls,
                            d.first.c_str(), dm.first.c_str());
            hatariWrite(ns);                               // resynchronise et continue
            Mem nm2; neostReadMem(neo, nm2);
            std::memcpy(dsp_core.ramext, nm2.ramext, sizeof nm2.ramext);
            std::memcpy(dsp_core.ramint, nm2.ramint, sizeof nm2.ramint);
            if (mis > 20) break;
        }
        hist[hn & 255] = uint16_t(dsp_core.pc);
        ++hn;
        if (!dsp_core.loop_rep && hn >= 256 && (hn & 63) == 0) {
            int distinct = 0;
            uint16_t seen[16];
            for (int k = 0; k < 256 && distinct <= 12; ++k) {
                bool f = false;
                for (int j = 0; j < distinct; ++j) if (seen[j] == hist[k]) { f = true; break; }
                if (!f) { if (distinct < 16) seen[distinct] = hist[k]; ++distinct; }
            }
            if (distinct <= 12) { ++st.stuck; break; }
        }
    }
    if (opt.verbose)
        std::printf("  seed %d end: %llu instructions, %d mismatches\n", sd,
                    (unsigned long long)(st.insns - startInsns), mis);
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seeds") && i + 1 < argc) opt.seeds = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--insns") && i + 1 < argc) opt.insns = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--seed0") && i + 1 < argc) opt.seed0 = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--verbose")) opt.verbose = true;
        else if (!std::strcmp(argv[i], "--tos-bcr")) opt.tosBcr = true;
        else if (!std::strcmp(argv[i], "--mips")) opt.mips = true;
        else { std::fprintf(stderr, "usage: %s [--seeds N] [--insns M] [--seed0 S] [--tos-bcr] [--verbose] | --mips\n", argv[0]); return 2; }
    }
    neost::log::setVerbose(false);
    if (opt.mips) { dsp_core_init(hostIrq); measureMips(); return 0; }
    if (opt.tosBcr) std::puts("Initial BCR = $0000 on both cores (TOS 4.04 loader)");
    Stats st;
    for (int sd = opt.seed0; sd < opt.seed0 + opt.seeds; ++sd) runSeed(sd, opt, st);

    std::printf("DSP56001 lockstep NeoST vs Hatari: %llu runs, %llu instructions compared, %llu mismatching\n",
                (unsigned long long)st.runs, (unsigned long long)st.insns, (unsigned long long)st.mismatching);
    std::printf("  cycles equal: %llu/%llu; host events %llu, SSI events %llu; interrupts %llu (long %llu)\n",
                (unsigned long long)st.cycleMatch, (unsigned long long)st.insns,
                (unsigned long long)st.hostEvents, (unsigned long long)st.ssiEvents,
                (unsigned long long)st.interrupts, (unsigned long long)st.longInterrupts);
    std::printf("  runs ended: before SWI/WAIT/STOP/RESET %llu, undefined opcode %llu, mode 1 entered %llu, tight loop %llu\n",
                (unsigned long long)st.stoppedSwiWaitStop, (unsigned long long)st.stoppedUndefined,
                (unsigned long long)st.stoppedMode1, (unsigned long long)st.stuck);
    std::printf("  documented deviations neutralised: ENDDO SR %llu, ILLEGAL cycles %llu, ORI OMR %llu, "
                "CRB re-arm %llu, SSI normal-mode frame %llu, SHFD %llu, bit-reverse %llu, limiter %llu\n",
                (unsigned long long)hatari_dev_enddo, (unsigned long long)st.devIllegalCycles,
                (unsigned long long)st.devOriOmr, (unsigned long long)st.devCrbRearm,
                (unsigned long long)st.devSsiNormalFs, (unsigned long long)st.devShfd,
                (unsigned long long)hatari_dev_bitrev, (unsigned long long)hatari_dev_limiter);
    std::printf("  handlers exercised: %d\n", (int)st.classes.size());
    if (!st.mismatchClasses.empty()) {
        std::printf("  mismatches by handler:\n");
        for (auto& c : st.mismatchClasses) std::printf("    %-16s %llu\n", c.first.c_str(), (unsigned long long)c.second);
    }
    return st.mismatching ? 1 : 0;
}
