// Durée des instructions du MC68881/68882 (src/io/FpuTiming.hpp).
// [B] MC68881/MC68882 User's Manual, 1re éd. 1987, § 8 : valeurs relues dans les tables 8-2, 8-3 et 8-6, et exemple
//     calculé de la table 8-5 : 331 horloges sur MC68882. Pour le MC68881 le manuel imprime 593, mais son total de 557
//     oublie la dernière ligne (FMOVE.X FP0,FP1, 33) : ses huit lignes font 590, et 626 avec les 36 d'adresses.
#include "io/FpuTiming.hpp"

#include <algorithm>
#include <cstdio>

using namespace fpu_timing;

namespace {
int g_checks = 0, g_fail = 0;
void equal(const char* label, long long got, long long want) {
    ++g_checks;
    if (got != want) { ++g_fail; std::fprintf(stderr, "[fpu-timing] FAIL: %s (got %lld, expected %lld)\n", label, got, want); }
}
Cost typical(uint16_t ext, bool mc68882) { return arithmetic(ext, mc68882, Kind::Normal, Kind::Normal, false, true); }
// Mots d'extension : classe 000 (FPm) ou 010 (mémoire), format, FPn, opération.
constexpr uint16_t reg(int from, int to, int op) { return uint16_t(from << 10 | to << 7 | op); }
constexpr uint16_t mem(int format, int to, int op) { return uint16_t(0x4000 | format << 10 | to << 7 | op); }
constexpr int kLong = 0, kSingle = 1, kExtended = 2, kPacked = 3, kDouble = 5;
constexpr int kFmove = 0, kFsqrt = 4, kFsin = 0x0E, kFabs = 0x18, kFdiv = 0x20, kFadd = 0x22, kFmul = 0x23, kFrem = 0x25;

void row(const char* label, uint16_t ext, int head, int tail, int total882, int total881) {
    const Cost a = typical(ext, true), b = typical(ext, false);
    equal(label, a.head, head); equal(label, a.tail, tail); equal(label, a.total, total882); equal(label, b.total, total881);
}

int64_t example(bool mc68882) {
    Timeline t;
    int64_t now = 0;
    const auto run = [&](Cost c, int ea) { c.total += ea; if (c.head) c.head += ea; now = t.issue(now, c); };
    const uint16_t store2 = uint16_t(0x6000 | kDouble << 10 | 2 << 7), store1 = uint16_t(0x6000 | kDouble << 10 | 1 << 7);
    run(typical(mem(kDouble, 1, kFmul), mc68882), 6);
    run(store(store2, mc68882, false), 6);
    run(typical(mem(kDouble, 1, kFadd), mc68882), 6);
    run(typical(reg(0, 2, kFmove), mc68882), 0);
    run(typical(mem(kDouble, 2, kFmul), mc68882), 6);
    run(store(store1, mc68882, false), 6);
    run(typical(mem(kDouble, 2, kFadd), mc68882), 6);
    run(typical(reg(0, 1, kFmove), mc68882), 0);
    return std::max(now, t.busyUntil);
}
}

int testFpuTiming() {
    row("FABS FPm", reg(0, 1, kFabs), 17, 17, 38, 35);
    row("FADD FPm", reg(0, 1, kFadd), 17, 35, 56, 51);
    row("FDIV.L", mem(kLong, 1, kFdiv), 21, 106, 146, 132);
    row("FMUL.S", mem(kSingle, 1, kFmul), 30, 58, 89, 92);
    row("FSIN.D", mem(kDouble, 1, kFsin), 36, 376, 413, 416);
    row("FSQRT.X", mem(kExtended, 1, kFsqrt), 42, 92, 135, 130);
    row("FADD.P", mem(kPacked, 1, kFadd), 13, 827, 909, 888);
    row("FMOVE.S", mem(kSingle, 1, kFmove), 34, 0, 34, 52);
    equal("FMOVEM.X, 8 registres vers la mémoire", moveMultiple(0xF0FF, false, 8).total, 237);
    equal("FMOVEM.X, 8 registres depuis la mémoire", moveMultiple(0xD0FF, true, 8).total, 285);
    equal("FMOVE FPCR,<ea>", moveMultiple(0xB000, false, 1).total, 33);
    equal("table 8-5, MC68881", example(false), 626);
    equal("table 8-5, MC68882", example(true), 331);

    // GEMBench 6, « Float Math » : opérandes atteints dès le deuxième tour (FP4 = 0, FP5 infini). Le Falcon d'exxos fait
    // un tour en 305 horloges ([A] rapporté) ; les tables en donnent 321, 305 avec l'interface du 68030 (Cpu68k.cpp).
    struct { int op; Kind src, dst; } loop[] = {
        { kFmul, Kind::Normal, Kind::Normal }, { kFdiv, Kind::Zero, Kind::Infinity }, { kFadd, Kind::Normal, Kind::Normal },
        { 0x1A, Kind::Infinity, Kind::Infinity }, { kFsqrt, Kind::Normal, Kind::Normal }, { 0x38, Kind::Zero, Kind::Infinity },
        { kFabs, Kind::Normal, Kind::Normal }, { kFrem, Kind::Normal, Kind::Zero } };
    for (int saved : { 0, 2 }) {
        Timeline t;
        int64_t now = 0, before = 0;
        for (int turn = 0; turn < 9; ++turn) {
            if (turn == 1) before = t.busyUntil;
            for (const auto& i : loop) {
                Cost c = arithmetic(reg(0, 1, i.op), true, i.src, i.dst, false, true);
                c.total -= saved;
                now = t.issue(now, c);
            }
        }
        const double turn = double(t.busyUntil - before) / 8;
        equal(saved ? "tour de GEMBench, 68030" : "tour de GEMBench, tables", turn > (saved ? 297 : 313) && turn < (saved ? 313 : 329), 1);
    }
    std::printf("[fpu-timing] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
