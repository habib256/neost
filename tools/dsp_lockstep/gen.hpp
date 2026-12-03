// =============================================================================
//  gen.hpp — encodeurs DSP56001 et générateur de flux d'instructions aléatoires
//  valides, pour le banc différentiel tools/dsp_lockstep.
//
//  Adapté de APDSP56001 (https://github.com/apolkosnik/APDSP56001) tb/tb_gen.h et
//  tb/tb_gen.cpp @ a8d5b06c81cf, © 2026 Adam Polkosnik, GNU GPL version 2 ou (au
//  choix) toute version ultérieure. Modifié pour NeoST (2026) : sans Verilator, état
//  aléatoire ramené à une structure simple, RESET exclu par défaut (testé dans le
//  selftest), SHFD de CRB rarement posé. Outil de développement, non livré.
// =============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { if (!s) s = 1; }
    uint32_t u32() {
        s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
        return (uint32_t)((s * 0x2545F4914F6CDD1Dull) >> 32);
    }
    uint32_t below(uint32_t n) { return n ? u32() % n : 0; }
    bool chance(uint32_t pct) { return below(100) < pct; }
};

// Registres de départ (numérotation des registres DSP de Hatari).
struct RegState {
    uint32_t x0, x1, y0, y1, a0, a1, a2, b0, b1, b2;
    uint32_t r[8], n[8], m[8];
    uint32_t sr, omr, sp, la, lc;
    uint32_t ssh[16], ssl[16];
    uint16_t pc;
};

enum {
    RSR = 0x39, ROMR, RSP, RSSH, RSSL, RLA, RLC
};

namespace enc {
    inline uint32_t ea(int mode, int r) { return ((mode & 7) << 3) | (r & 7); }
    const uint32_t EA_ABS = 0x30, EA_IMM = 0x34;

    inline uint32_t nop() { return 0x000000; }
    inline uint32_t rti() { return 0x000004; }
    inline uint32_t illegal() { return 0x000005; }
    inline uint32_t swi() { return 0x000006; }
    inline uint32_t rts() { return 0x00000c; }
    inline uint32_t reset() { return 0x000084; }
    inline uint32_t wait_() { return 0x000086; }
    inline uint32_t stop() { return 0x000087; }
    inline uint32_t enddo() { return 0x00008c; }
    inline uint32_t andi(int dst, uint32_t imm) { return 0x0000b8 | ((imm & 0xff) << 8) | (dst & 3); }
    inline uint32_t ori(int dst, uint32_t imm) { return 0x0000f8 | ((imm & 0xff) << 8) | (dst & 3); }
    inline uint32_t div_(int src, int d) { return 0x018040 | ((src & 3) << 4) | ((d & 1) << 3); }
    inline uint32_t norm(int rn, int d) { return 0x01d815 | ((rn & 7) << 8) | ((d & 1) << 3); }
    inline uint32_t tcc(int cc, int idx, bool s2d2 = false, int r_src = 0, int r_dst = 0) {
        return 0x020000 | (s2d2 ? 0x10000 : 0) | ((cc & 15) << 12) | ((r_src & 7) << 8) |
               ((idx & 15) << 3) | (r_dst & 7);
    }
    inline uint32_t lua(int ea5, bool to_n, int dst) {
        return 0x044000 | ((ea5 & 31) << 8) | (to_n ? 8 : 0) | (dst & 7);
    }
    inline uint32_t movec_imm(uint32_t imm, int c) { return 0x050080 | ((imm & 0xff) << 8) | (c & 0x3f); }
    inline uint32_t movec_reg(bool to_c, int reg, int c) {
        return 0x044080 | (to_c ? 0x8000 : 0) | ((reg & 0x3f) << 8) | (c & 0x3f);
    }
    inline uint32_t movec_aa(bool to_c, int sp, int aa, int c) {
        return 0x050000 | (to_c ? 0x8000 : 0) | ((aa & 0x3f) << 8) | ((sp & 1) << 6) | (c & 0x3f);
    }
    inline uint32_t movec_ea(bool to_c, int sp, int e, int c) {
        return 0x054000 | (to_c ? 0x8000 : 0) | ((e & 0x3f) << 8) | ((sp & 1) << 6) | (c & 0x3f);
    }
    inline uint32_t do_imm(int cnt) { return 0x060080 | ((cnt & 0xff) << 8) | ((cnt >> 8) & 15); }
    inline uint32_t do_aa(int sp, int aa) { return 0x060000 | ((aa & 0x3f) << 8) | ((sp & 1) << 6); }
    inline uint32_t do_ea(int sp, int e) { return 0x064000 | ((e & 0x3f) << 8) | ((sp & 1) << 6); }
    inline uint32_t do_reg(int reg) { return 0x06c000 | ((reg & 0x3f) << 8); }
    inline uint32_t rep_imm(int cnt) { return 0x0600a0 | ((cnt & 0xff) << 8) | ((cnt >> 8) & 15); }
    inline uint32_t rep_aa(int sp, int aa) { return 0x060020 | ((aa & 0x3f) << 8) | ((sp & 1) << 6); }
    inline uint32_t rep_ea(int sp, int e) { return 0x064020 | ((e & 0x3f) << 8) | ((sp & 1) << 6); }
    inline uint32_t rep_reg(int reg) { return 0x06c020 | ((reg & 0x3f) << 8); }
    inline uint32_t movem_aa(bool to_reg, int aa, int reg) {
        return 0x070000 | (to_reg ? 0x8000 : 0) | ((aa & 0x3f) << 8) | (reg & 0x3f);
    }
    inline uint32_t movem_ea(bool to_reg, int e, int reg) {
        return 0x074080 | (to_reg ? 0x8000 : 0) | ((e & 0x3f) << 8) | (reg & 0x3f);
    }
    inline uint32_t movep_reg(bool to_pp, int sp, int reg, int pp) {
        return 0x084000 | ((sp & 1) << 16) | (to_pp ? 0x8000 : 0) | ((reg & 0x3f) << 8) | (pp & 0x3f);
    }
    inline uint32_t movep_p(bool to_pp, int sp, int e, int pp) {
        return 0x084040 | ((sp & 1) << 16) | (to_pp ? 0x8000 : 0) | ((e & 0x3f) << 8) | (pp & 0x3f);
    }
    inline uint32_t movep_xy(bool to_pp, int pp_sp, int e, int ea_sp, int pp) {
        return 0x084080 | ((pp_sp & 1) << 16) | (to_pp ? 0x8000 : 0) | ((e & 0x3f) << 8) |
               ((ea_sp & 1) << 6) | (pp & 0x3f);
    }
    inline uint32_t bitop_aa(int op, int sp, int aa, int bit) {
        static const uint32_t b[4] = {0x0a0000, 0x0a0020, 0x0b0000, 0x0b0020};
        return b[op & 3] | ((aa & 0x3f) << 8) | ((sp & 1) << 6) | (bit & 31);
    }
    inline uint32_t bitop_ea(int op, int sp, int e, int bit) { return bitop_aa(op, sp, 0, bit) | 0x4000 | ((e & 0x3f) << 8); }
    inline uint32_t bitop_pp(int op, int sp, int pp, int bit) { return bitop_aa(op, sp, 0, bit) | 0x8000 | ((pp & 0x3f) << 8); }
    inline uint32_t bitop_reg(int op, int reg, int bit) {
        static const uint32_t b[4] = {0x0ac040, 0x0ac060, 0x0bc040, 0x0bc060};
        return b[op & 3] | ((reg & 0x3f) << 8) | (bit & 31);
    }
    inline uint32_t jbit_aa(int op, int sp, int aa, int bit) {
        static const uint32_t b[4] = {0x0a0080, 0x0a00a0, 0x0b0080, 0x0b00a0};
        return b[op & 3] | ((aa & 0x3f) << 8) | ((sp & 1) << 6) | (bit & 31);
    }
    inline uint32_t jbit_ea(int op, int sp, int e, int bit) { return jbit_aa(op, sp, 0, bit) | 0x4000 | ((e & 0x3f) << 8); }
    inline uint32_t jbit_pp(int op, int sp, int pp, int bit) { return jbit_aa(op, sp, 0, bit) | 0x8000 | ((pp & 0x3f) << 8); }
    inline uint32_t jbit_reg(int op, int reg, int bit) {
        static const uint32_t b[4] = {0x0ac000, 0x0ac020, 0x0bc000, 0x0bc020};
        return b[op & 3] | ((reg & 0x3f) << 8) | (bit & 31);
    }
    inline uint32_t jmp(int a) { return 0x0c0000 | (a & 0xfff); }
    inline uint32_t jsr(int a) { return 0x0d0000 | (a & 0xfff); }
    inline uint32_t jcc(int cc, int a) { return 0x0e0000 | ((cc & 15) << 12) | (a & 0xfff); }
    inline uint32_t jscc(int cc, int a) { return 0x0f0000 | ((cc & 15) << 12) | (a & 0xfff); }
    inline uint32_t jmp_ea(int e) { return 0x0ac080 | ((e & 0x3f) << 8); }
    inline uint32_t jcc_ea(int cc, int e) { return 0x0ac0a0 | ((e & 0x3f) << 8) | (cc & 15); }
    inline uint32_t jsr_ea(int e) { return 0x0bc080 | ((e & 0x3f) << 8); }
    inline uint32_t jscc_ea(int cc, int e) { return 0x0bc0a0 | ((e & 0x3f) << 8) | (cc & 15); }
    inline uint32_t pm0(int acc, int sp, int e, uint32_t alu) {
        return 0x080000 | ((acc & 1) << 16) | ((sp & 1) << 15) | ((e & 0x3f) << 8) | (alu & 0xff);
    }
    inline uint32_t rupd(int ea5, uint32_t alu) { return 0x204000 | ((ea5 & 31) << 8) | (alu & 0xff); }
    inline uint32_t alu(uint32_t a) { return 0x200000 | (a & 0xff); }
    inline uint32_t rr(int s, int d, uint32_t alu) { return 0x200000 | ((s & 31) << 13) | ((d & 31) << 8) | (alu & 0xff); }
    inline uint32_t imm8(int d, uint32_t v, uint32_t alu) { return 0x200000 | ((d & 31) << 16) | ((v & 0xff) << 8) | (alu & 0xff); }
    inline uint32_t xy(int sp, bool to_reg, int d, bool use_ea, int e_or_aa, uint32_t alu) {
        return 0x400000 | (((d >> 3) & 3) << 20) | ((sp & 1) << 19) | ((d & 7) << 16) |
               (to_reg ? 0x8000 : 0) | (use_ea ? 0x4000 : 0) | ((e_or_aa & 0x3f) << 8) | (alu & 0xff);
    }
    inline uint32_t lmove(int l, bool to_reg, bool use_ea, int e_or_aa, uint32_t alu) {
        return 0x400000 | (((l >> 2) & 1) << 19) | ((l & 3) << 16) | (to_reg ? 0x8000 : 0) |
               (use_ea ? 0x4000 : 0) | ((e_or_aa & 0x3f) << 8) | (alu & 0xff);
    }
    inline uint32_t pm1(uint32_t bits_19_8, uint32_t alu) { return 0x100000 | ((bits_19_8 & 0xfff) << 8) | (alu & 0xff); }
    inline uint32_t xymove(bool xw_reg, int xr, int xmode, int xrn, bool yw_reg, int yr, int ymode, int yrn,
                           uint32_t alu) {
        return 0x800000 | (yw_reg ? 0x400000 : 0) | ((ymode & 3) << 20) | ((xr & 3) << 18) |
               ((yr & 3) << 16) | (xw_reg ? 0x8000 : 0) | ((yrn & 3) << 13) | ((xmode & 3) << 11) |
               ((xrn & 7) << 8) | (alu & 0xff);
    }
}

struct GenOptions {
    int pct_parallel = 60;
    int pct_control_regs = 12;
    int pct_periph = 8;
    bool allow_reset = false;
};

// Rend vrai si l'octet ALU est défini (table opcodes_alu de Hatari, cf. opnames.inc).
bool alu_defined(uint32_t a);

struct Gen {
    Rng &rng;
    GenOptions opt;
    explicit Gen(Rng &r) : rng(r) {}

    uint32_t data24() {
        static const uint32_t edge[] = {0x000000, 0x000001, 0x7fffff, 0x800000, 0x800001, 0xffffff,
                                        0x400000, 0xc00000, 0x3fffff, 0xbfffff, 0x000002, 0xfffffe};
        if (rng.chance(25)) return edge[rng.below(sizeof(edge) / sizeof(edge[0]))];
        return rng.u32() & 0xffffff;
    }
    uint16_t addr_xy() {
        uint32_t p = rng.below(100);
        if (p < (uint32_t)opt.pct_periph) return 0xffc0 + rng.below(64);
        if (p < 55) return rng.below(0x100);
        if (p < 70) return 0x100 + rng.below(0x100);
        if (p < 95) return 0x200 + rng.below(0x3e00);
        return rng.below(0xffc0);
    }
    uint16_t addr_p() {
        uint32_t p = rng.below(100);
        if (p < 50) return 0x40 + rng.below(0x1c0);
        if (p < 90) return 0x200 + rng.below(0x0e00);
        return rng.below(0x10000);
    }
    int pp() {
        static const int useful[] = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2b, 0x2c,
                                     0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x3e, 0x3f};
        if (rng.chance(70)) return useful[rng.below(sizeof(useful) / sizeof(useful[0]))];
        return rng.below(64);
    }
    int reg_any() {
        if (rng.chance(opt.pct_control_regs)) {
            static const int c[] = {RSR, ROMR, RSP, RSSH, RSSL, RLA, RLC};
            return c[rng.below(7)];
        }
        if (rng.chance(55)) return 4 + rng.below(12);
        return 0x10 + rng.below(24);
    }
    int reg5() { return 4 + rng.below(28); }
    int reg_movec() {
        if (rng.chance(50)) return 0x20 + rng.below(8);
        static const int c[] = {RSR, ROMR, RSP, RSSH, RSSL, RLA, RLC};
        return c[rng.below(7)];
    }
    uint32_t alu_op() {
        for (;;) {
            uint32_t a = rng.below(256);
            if (alu_defined(a)) return a;
        }
    }
    int ea6(bool allow_imm, bool allow_abs, bool &two, uint32_t &w2, bool is_p = false) {
        int mode;
        uint32_t p = rng.below(100);
        if (p < 15) mode = 0;
        else if (p < 30) mode = 1;
        else if (p < 42) mode = 2;
        else if (p < 60) mode = 3;
        else if (p < 75) mode = 4;
        else if (p < 82) mode = 5;
        else if (p < 90 && (allow_abs || allow_imm)) mode = 6;
        else mode = 7;
        int r = rng.below(8);
        if (mode == 6) {
            two = true;
            if (allow_imm && (!allow_abs || rng.chance(50))) {
                r = 4;
                w2 = data24();
            } else {
                r = 0;
                w2 = is_p ? addr_p() : addr_xy();
            }
        }
        return (mode << 3) | r;
    }
    int ea5() { return rng.below(32); }

    int insn(uint16_t pc, uint32_t w[2]) {
        using namespace enc;
        bool two = false;
        uint32_t w2 = 0;
        uint32_t a = alu_op();
        if (rng.chance(opt.pct_parallel)) {
            uint32_t k = rng.below(100);
            if (k < 8) w[0] = alu(a);
            else if (k < 13) w[0] = rupd(ea5(), a);
            else if (k < 22) w[0] = rr(reg5(), reg5(), a);
            else if (k < 30) w[0] = imm8(reg5(), rng.u32(), a);
            else if (k < 40) {
                bool to_reg = rng.chance(50);
                bool use_ea = rng.chance(70);
                int e = use_ea ? ea6(false, true, two, w2) : (int)rng.below(64);
                w[0] = lmove(rng.below(8), to_reg, use_ea, e, a);
            } else if (k < 62) {
                bool to_reg = rng.chance(50);
                bool use_ea = rng.chance(75);
                int e = use_ea ? ea6(to_reg, true, two, w2) : (int)rng.below(64);
                w[0] = xy(rng.below(2), to_reg, reg5(), use_ea, e, a);
            } else if (k < 82) {
                w[0] = xymove(rng.chance(50), rng.below(4), rng.below(4), rng.below(8),
                              rng.chance(50), rng.below(4), rng.below(4), rng.below(4), a);
            } else if (k < 90) {
                int e = ea6(false, true, two, w2);
                w[0] = pm0(rng.below(2), rng.below(2), e, a);
            } else {
                bool to_reg = rng.chance(50);
                int e = ea6(to_reg, true, two, w2);
                uint32_t bits = (rng.below(16) << 8) | (to_reg ? 0x80 : 0) | (rng.below(2) << 6) | e;
                w[0] = pm1(bits, a);
            }
        } else {
            uint32_t k = rng.below(64);
            int sp = rng.below(2);
            int bit = rng.chance(90) ? (int)rng.below(24) : (int)(24 + rng.below(8));
            switch (k) {
            case 0: w[0] = nop(); break;
            case 1: w[0] = andi(rng.below(3), rng.u32() | (rng.chance(80) ? 0xa0 : 0)); break;
            case 2: {
                uint32_t v = rng.u32() & 0xff;
                int d = rng.below(3);
                if (d == 0 && rng.chance(85)) v &= ~0xa0u;
                w[0] = ori(d, v);
                break;
            }
            case 3: case 4: w[0] = div_(rng.below(4), rng.below(2)); break;
            case 5: w[0] = norm(rng.below(8), rng.below(2)); break;
            case 6: {
                static const int idx[] = {0, 1, 8, 9, 10, 11, 12, 13, 14, 15};
                w[0] = tcc(rng.below(16), idx[rng.below(10)], rng.chance(50), rng.below(8), rng.below(8));
                break;
            }
            case 7: w[0] = lua(ea5(), rng.chance(50), rng.below(8)); break;
            case 8: w[0] = movec_imm(rng.u32(), reg_movec()); break;
            case 9: w[0] = movec_reg(rng.chance(50), reg_any(), reg_movec()); break;
            case 10: w[0] = movec_aa(rng.chance(50), sp, rng.below(64), reg_movec()); break;
            case 11: {
                bool to_c = rng.chance(50);
                w[0] = movec_ea(to_c, sp, ea6(to_c, true, two, w2), reg_movec());
                break;
            }
            case 12: case 13: {
                int body = 1 + rng.below(6);
                uint32_t sel = rng.below(10);
                if (sel < 6) w[0] = do_imm(1 + rng.below(rng.chance(80) ? 4 : 40));
                else if (sel < 7) w[0] = do_aa(sp, rng.below(64));
                else if (sel < 8) { int e; do { e = ea6(false, false, two, w2); } while ((e >> 3) == 6); w[0] = do_ea(sp, e); }
                else w[0] = do_reg(reg_any());
                two = true;
                w2 = (uint16_t)(pc + 1 + body);
                break;
            }
            case 14: case 15: {
                uint32_t sel = rng.below(10);
                if (sel < 6) w[0] = rep_imm(rng.below(rng.chance(80) ? 5 : 60));
                else if (sel < 7) w[0] = rep_aa(sp, rng.below(64));
                else if (sel < 8) { int e; do { e = ea6(false, false, two, w2); } while ((e >> 3) == 6); w[0] = rep_ea(sp, e); }
                else w[0] = rep_reg(reg_any());
                break;
            }
            case 16: w[0] = enddo(); break;
            case 17: w[0] = movem_aa(rng.chance(50), rng.below(64), reg_any()); break;
            case 18: w[0] = movem_ea(rng.chance(50), ea6(false, true, two, w2, true), reg_any()); break;
            case 19: case 20: w[0] = movep_reg(rng.chance(50), sp, reg_any(), pp()); break;
            case 21: w[0] = movep_p(rng.chance(50), sp, ea6(false, true, two, w2, true), pp()); break;
            case 22: case 23: {
                bool to_pp = rng.chance(50);
                w[0] = movep_xy(to_pp, sp, ea6(to_pp, true, two, w2), rng.below(2), pp());
                break;
            }
            case 24: case 25: w[0] = bitop_aa(rng.below(4), sp, rng.below(64), bit); break;
            case 26: case 27: w[0] = bitop_ea(rng.below(4), sp, ea6(false, true, two, w2), bit); break;
            case 28: case 29: w[0] = bitop_pp(rng.below(4), sp, pp(), bit); break;
            case 30: case 31: w[0] = bitop_reg(rng.below(4), reg_any(), bit); break;
            case 32: case 33: case 34: case 35: {
                int op = rng.below(4);
                uint32_t sel = rng.below(4);
                if (sel == 0) w[0] = jbit_aa(op, sp, rng.below(64), bit);
                else if (sel == 1) { int e; do { e = ea6(false, true, two, w2); } while ((e >> 3) == 6); w[0] = jbit_ea(op, sp, e, bit); }
                else if (sel == 2) w[0] = jbit_pp(op, sp, pp(), bit);
                else w[0] = jbit_reg(op, reg_any(), bit);
                two = true;
                w2 = addr_p();
                break;
            }
            case 36: w[0] = jmp(addr_p()); break;
            case 37: w[0] = jsr(addr_p()); break;
            case 38: case 39: w[0] = jcc(rng.below(16), addr_p()); break;
            case 40: w[0] = jscc(rng.below(16), addr_p()); break;
            case 41: w[0] = jmp_ea(ea6(false, true, two, w2, true)); if (two) w2 = addr_p(); break;
            case 42: w[0] = jcc_ea(rng.below(16), ea6(false, true, two, w2, true)); if (two) w2 = addr_p(); break;
            case 43: w[0] = jsr_ea(ea6(false, true, two, w2, true)); if (two) w2 = addr_p(); break;
            case 44: w[0] = jscc_ea(rng.below(16), ea6(false, true, two, w2, true)); if (two) w2 = addr_p(); break;
            case 45: w[0] = rts(); break;
            case 46: w[0] = rti(); break;
            case 47: w[0] = rng.chance(30) ? illegal() : nop(); break;
            case 48: w[0] = (opt.allow_reset && rng.chance(20)) ? reset() : nop(); break;
            default: {
                bool to_reg = rng.chance(50);
                w[0] = xy(rng.below(2), to_reg, reg5(), true, ea6(to_reg, true, two, w2), a);
                break;
            }
            }
        }
        if (two) { w[1] = w2 & 0xffffff; return 2; }
        return 1;
    }

    void fill_program(std::vector<uint32_t> &p, uint16_t from, uint16_t to) {
        uint32_t a = from;
        while (a < to) {
            uint32_t w[2];
            int n = insn((uint16_t)a, w);
            p[a & 0xffff] = w[0];
            if (n == 2 && a + 1 < to) p[(a + 1) & 0xffff] = w[1];
            else if (n == 2) p[a & 0xffff] = 0;
            a += n;
        }
    }

    void random_state(RegState &s) {
        memset(&s, 0, sizeof(s));
        s.x0 = data24(); s.x1 = data24(); s.y0 = data24(); s.y1 = data24();
        s.a0 = data24(); s.a1 = data24(); s.b0 = data24(); s.b1 = data24();
        static const uint32_t e8[] = {0x00, 0xff, 0x7f, 0x80, 0x01, 0xfe};
        s.a2 = rng.chance(60) ? ((s.a1 & 0x800000) ? 0xff : 0) : (rng.chance(50) ? e8[rng.below(6)] : (rng.u32() & 0xff));
        s.b2 = rng.chance(60) ? ((s.b1 & 0x800000) ? 0xff : 0) : (rng.chance(50) ? e8[rng.below(6)] : (rng.u32() & 0xff));
        for (int i = 0; i < 8; i++) {
            s.r[i] = addr_xy();
            uint32_t p = rng.below(100);
            if (p < 70) s.n[i] = rng.below(9) - (rng.chance(30) ? 9 : 0);
            else s.n[i] = rng.u32();
            s.n[i] &= 0xffff;
            p = rng.below(100);
            if (p < 65) s.m[i] = 0xffff;
            else if (p < 80) s.m[i] = 1 + rng.below(rng.chance(80) ? 40 : 0x7fff);
            else if (p < 90) { s.m[i] = 0; if (s.n[i] == 0) s.n[i] = 1 << rng.below(8); }
            else if (p < 95) s.m[i] = 0x8000 + rng.below(0x7fff);
            else s.m[i] = rng.u32() & 0xffff;
        }
        s.sr = rng.u32() & 0x0f7f;
        if (rng.chance(4)) s.sr |= 0x2000;
        if (rng.chance(80)) s.sr &= ~0x0300u;
        uint32_t p = rng.below(100);
        s.omr = p < 80 ? 0x02 : (p < 90 ? 0x00 : (rng.u32() & 0xc6));   // NeoST : jamais le mode 1
        s.sp = rng.below(4);
        for (int i = 1; i < 16; i++) { s.ssh[i] = rng.u32() & 0xffff; s.ssl[i] = rng.u32() & 0xffff; }
        if (rng.chance(30)) for (int i = 1; i < 16; i++) s.ssh[i] = 0x40 + rng.below(0x1c0);
        s.la = rng.u32() & 0xffff;
        s.lc = 1 + rng.below(100);
        s.pc = 0x40 + rng.below(0x100);
    }
};
