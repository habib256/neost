// Opérandes « unnormal » du 68881 : exposant ni 0 ni $7FFF, bit entier explicite à 0.
// [B] MC68881/MC68882 User's Manual (1987), § 3.5.1, p. 3-8 (p. PDF 53) : le nombre est normalisé avant
//     d'être employé, FMOVE vers FPn compris ; une mantisse nulle donne un zéro signé.
// [D] Hatari rend un NaN et OPERR (softfloat.c:1862 @ f0736b24) : écart voulu.
#include "io/Fpu.hpp"
#include <cstdio>

int testFpuUnnormal() {
    struct X { uint16_t se; uint64_t man; };
    constexpr uint32_t kBase = Fpu::BASE;
    int checks = 0, failures = 0;
    auto w16 = [](Fpu& f, uint32_t off, uint16_t v) {
        f.write8(kBase + off, uint8_t(v >> 8)); f.write8(kBase + off + 1, uint8_t(v));
    };
    auto rsp = [](Fpu& f) { f.read8(kBase); f.read8(kBase + 1); };
    auto load = [&](Fpu& f, int op, X x) {                     // op.X <ea>,FP0
        w16(f, 0x0A, uint16_t(0x4800 | op)); rsp(f);
        uint8_t b[12] = {uint8_t(x.se >> 8), uint8_t(x.se), 0, 0};
        for (int i = 0; i < 8; ++i) b[4 + i] = uint8_t(x.man >> (56 - 8 * i));
        for (int i = 0; i < 12; ++i) f.write8(kBase + 0x10 + uint32_t(i & 3), b[i]);
        rsp(f);
    };
    auto fpsr = [&](Fpu& f) {
        w16(f, 0x0A, 0xA800); rsp(f);
        uint32_t v = 0;
        for (uint32_t i = 0; i < 4; ++i) v = v << 8 | f.read8(kBase + 0x10 + i);
        rsp(f);
        return v;
    };
    auto store = [&](Fpu& f) {                                 // FMOVE.X FP0,<ea>
        w16(f, 0x0A, 0x6800); rsp(f);
        uint8_t b[12];
        for (uint32_t i = 0; i < 12; ++i) b[i] = f.read8(kBase + 0x10 + (i & 3));
        rsp(f);
        X x{uint16_t(b[0] << 8 | b[1]), 0};
        for (int i = 4; i < 12; ++i) x.man = x.man << 8 | b[i];
        return x;
    };
    constexpr uint32_t OPERR = 0x2000, DZ = 0x0400, INEX2 = 0x0200, N = 0x08000000, Z = 0x04000000,
                       NANCC = 0x01000000, INF = 0x02000000, kMask = 0x0F00FF00;
    constexpr uint64_t J = 0x8000000000000000ull;
    constexpr X one{0x3FFF, J}, three{0x4000, 0xC000000000000000ull};
    struct Case { const char* name; int op; X d, s, want; uint32_t flags; };
    const Case cases[] = {
        {"FADD 1 + 1",     0x22, one,   {0x4000, J >> 1}, {0x4000, J}, 0},
        {"FMUL 3 * 1",     0x23, three, {0x4001, J >> 2}, three, 0},
        {"FSQRT 2",        0x04, one,   {0x4003, J >> 3}, {0x3FFF, 0xB504F333F9DE6484ull}, INEX2},
        {"FMOVE 1",        0x00, three, {0x4000, J >> 1}, one, 0},
        {"FNEG 1",         0x1A, three, {0x4000, J >> 1}, {0xBFFF, J}, N},
        {"FMOVE -0",       0x00, three, {0xBFFF, 0}, {0x8000, 0}, N | Z},
        {"FMOVE denormal", 0x00, three, {0x0001, J >> 2}, {0x0000, J >> 1}, 0},
        {"FDIV 1 / 0",     0x20, one,   {0x3FFF, 0}, {0x7FFF, 0}, DZ | INF},
    };
    for (const Case& c : cases) {
        Fpu f; f.present = true; f.reset();
        load(f, 0x00, c.d); load(f, c.op, c.s);
        const uint32_t sr = fpsr(f) & kMask;
        const X got = store(f);
        ++checks;
        if (got.se != c.want.se || got.man != c.want.man || (sr & (OPERR | NANCC)) ||
            (c.flags & ~sr)) {
            ++failures;
            std::fprintf(stderr, "[fpu-unnormal] FAIL %s: $%04X %016llX FPSR $%08X\n", c.name, got.se,
                         static_cast<unsigned long long>(got.man), sr);
        }
    }
    {   // FCMP 1 ? 1 : égalité, pas de NaN.
        Fpu f; f.present = true; f.reset();
        load(f, 0x00, one); load(f, 0x38, {0x4000, J >> 1});
        const uint32_t sr = fpsr(f) & kMask;
        ++checks;
        if (sr != Z) { ++failures; std::fprintf(stderr, "[fpu-unnormal] FAIL FCMP: FPSR $%08X\n", sr); }
    }
    std::fprintf(stderr, "[fpu-unnormal] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
