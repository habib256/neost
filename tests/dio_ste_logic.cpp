// Durées, phases et exceptions du 68000 contre les tables de Dio, relevées sur un STE réel.
// [A] Atari-Forum p142298 (25 mars 2009) et p228066 à p228069 (18 mars 2013), transcrites par
// tools/gen_dio_cases.py. Dio mesure par la HBL et $FF8209, au pas de 4 cycles, NOP de fin déduit.
//
// Lecture des phases : une instruction « L » finit sur la phase impaire, une instruction « A » peut l'accepter ; la
// paire L puis A gagne 4 cycles. Une seule paire témoin par sens : EXG D0,D1 (L) avant, ADD.W -(A2),D6 (A) après.
#include "core/Machine.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>

namespace {

struct DioCycles { const char* op; const char* column; int n; uint16_t w[5]; int cycles, accepts, leaves; };
struct DioFault { const char* op; const char* column; int n; uint16_t w[5]; int bus, late, cycles, pc, read, fc; uint16_t ir; };

#include "dio_ste_cases.inc"

constexpr uint32_t kCode = 0x1000, kHandler = 0x0800, kStack = 0x8000;
constexpr uint16_t kNop = 0x4E71, kLeaves = 0xC141, kAccepts = 0xDC62;

struct Rig {
    Machine m{1u << 20, CpuCore::Moira, MachineType::Ste};
    uint32_t pc = 0;

    Rig() {
        m.bus.rom.assign(256 * 1024, 0);
        m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
        put32(0x08, kHandler); put32(0x0C, kHandler);
        for (uint32_t a = kHandler; a < kHandler + 32; a += 2) put16(a, kNop);
    }
    void put16(uint32_t a, uint16_t v) { m.bus.ram[a] = uint8_t(v >> 8); m.bus.ram[a + 1] = uint8_t(v); }
    void put32(uint32_t a, uint32_t v) { put16(a, uint16_t(v >> 16)); put16(a + 2, uint16_t(v)); }
    uint16_t get16(uint32_t a) const { return uint16_t(m.bus.ram[a] << 8 | m.bus.ram[a + 1]); }
    uint32_t get32(uint32_t a) const { return uint32_t(get16(a)) << 16 | get16(a + 2); }

    void begin(uint32_t a0, uint32_t a1) {
        pc = kCode;
        for (int i = 0; i < 8; ++i) m.cpu.setReg(i, 4);           // D0 = 4 : décalages et index de Dio
        m.cpu.setSr(0x2700);
        m.cpu.setReg(8, a0); m.cpu.setReg(9, a1); m.cpu.setReg(10, 0x6000);
        m.cpu.setReg(15, kStack);
        emit(kNop); emit(kNop); emit(kNop);
    }
    void emit(uint16_t w) { put16(pc, w); pc += 2; }
    void emit(const uint16_t* w, int n) { for (int i = 0; i < n; ++i) emit(w[i]); }
    // Durée de n instructions après les NOP de tête.
    int64_t time(int n) {
        for (int i = 0; i < 6; ++i) emit(kNop);
        m.cpu.debugSetPc(kCode);
        for (int i = 0; i < 3; ++i) m.stepInstruction();
        const int64_t t = m.sched.now();
        for (int i = 0; i < n; ++i) m.stepInstruction();
        return m.sched.now() - t;
    }
};

}  // namespace

int testDioSte() {
    const bool verbose = std::getenv("NEOST_DIO_VERBOSE") != nullptr;
    int failures = 0, checks = 0;
    auto rig = std::make_unique<Rig>();
    // Écart constant entre NeoST et Dio, 4 cycles. [F] Il viendrait de l'étalonnage du testeur, dont le source n'est pas
    // publié : les dates internes de l'exception sont celles de fx68k, pour les deux fautes.
    constexpr int kOffset = 4;
    std::map<std::string, int> matching;
    auto fail = [&](const char* op, const char* column, const char* what, long got, long want) {
        ++failures;
        if (verbose || failures <= 40) std::printf("  FAIL Dio STE, %s %s : %s %ld, relevé %ld\n", op, column, what, got, want);
    };
    for (const DioCycles& c : kDioCycles) {
        const auto run = [&](bool before, bool after) {
            // MOVE #$2200,SR démasque la VBL : machine neuve, avant la première.
            if (std::string(c.op) == "move.w #$2200,sr") rig = std::make_unique<Rig>();
            Rig& r = *rig;
            r.begin(0x4000, 0x5000);
            if (before) r.emit(kLeaves);
            r.emit(c.w, c.n);
            if (after) r.emit(kAccepts);
            return long(r.time(1 + before + after + 2)) - 8 - 8 * before - 12 * after;
        };
        const long alone = run(false, false), led = run(true, false), followed = run(false, true);
        checks += 3;
        if (alone != c.cycles) fail(c.op, c.column, "durée", alone, c.cycles);
        if (alone - led != 4 * c.accepts) fail(c.op, c.column, "gain après une phase impaire", alone - led, 4 * c.accepts);
        if (alone - followed != 4 * c.leaves) fail(c.op, c.column, "gain donné à la suivante", alone - followed, 4 * c.leaves);
    }
    Rig& r = *rig;
    for (const DioFault& f : kDioFaults) {
        const uint32_t odd = f.bus ? 0xFFFFA000 : 0x4001;
        r.begin(f.late ? 0x4000 : odd, f.late ? odd : 0x5000);
        r.emit(f.w, f.n);
        const long t = long(r.time(3)) - 8;
        ++checks;
        const uint32_t sp = r.m.cpu.archState().a[7];
        if (sp != kStack - 14) { fail(f.op, f.column, "pile de la faute", kStack - sp, 14); continue; }
        const uint16_t code = r.get16(sp);
        const std::string kind = std::string(f.bus ? "bus " : "adresse ") + (f.late ? "late " : "early ");
        matching[kind] += t - f.cycles == kOffset;
        checks += 3;
        if (((code >> 4) & 1) != f.read || (code & 7) != f.fc) fail(f.op, f.column, (kind + "code").c_str(), code & 0x1F, f.read << 4 | f.fc);
        if (r.get16(sp + 6) != f.ir) fail(f.op, f.column, (kind + "IR").c_str(), r.get16(sp + 6), f.ir);
        if (int(r.get32(sp + 10) - (kCode + 6)) != f.pc) fail(f.op, f.column, (kind + "PC").c_str(), long(r.get32(sp + 10)) - (kCode + 6), f.pc);
        if (verbose && t - f.cycles != kOffset) std::printf("  durée %s%s %s : %ld, relevé %d\n", kind.c_str(), f.op, f.column, t, f.cycles);
    }
    // Hors compte : 6 opérations .L immédiates vers .L et 55 fautes tardives, où le chronométrage de Dio déborde de la
    // ligne ([A] p142885, il le signale).
    const std::map<std::string, int> expected = {
        {"adresse early ", 682}, {"adresse late ", 174}, {"bus early ", 679}, {"bus late ", 123}};
    for (const auto& e : expected) {
        ++checks;
        if (matching[e.first] != e.second) fail(e.first.c_str(), "", "durées concordantes", matching[e.first], e.second);
    }
    std::printf("[dio-ste] %d contrôles, %d FAIL\n", checks, failures);
    return failures;
}
#ifdef DIO_MAIN
int main() { return testDioSte() != 0; }
#endif
