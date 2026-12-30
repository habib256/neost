// Colle CPU/bus : largeur d'accès après une bus error levée par un périphérique,
// broches d'interruption au reset, plusieurs machines vivantes, FMOVE sortant du 68881.
#include "core/Machine.hpp"
#include "io/Fpu.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace {
using W = std::vector<uint16_t>;
void poke(Machine& m, uint32_t at, const W& ws) {
    for (uint16_t w : ws) { m.bus.ram[at++] = uint8_t(w >> 8); m.bus.ram[at++] = uint8_t(w); }
}
std::unique_ptr<Machine> boot(MachineType t, const W& program) {
    auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, t);
    m->bus.rom.assign(256 * 1024, 0);
    const uint8_t vec[8] = {0, 8, 0, 0, 0, 1, 0, 0};          // SSP $80000, PC $10000
    std::memcpy(m->bus.rom.data(), vec, 8);
    m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    poke(*m, 0x10000, program);
    m->reset();
    return m;
}
}   // namespace

int testCpuGlue() {
    int checks = 0, failures = 0;
    auto eq = [&](const char* name, long got, long want) {
        ++checks;
        if (got != want) { ++failures; std::printf("  FAIL cpu glue %s: %ld, expected %ld\n", name, got, want); std::fflush(stdout); }
    };

    // 1. STE : MOVE.W vers $FF9200 (lecture seule, /BERR) levée au milieu d'un accès mot.
    //    La largeur d'accès doit retomber à l'octet : l'ombre impaire du PSG reste vivante
    //    et l'octet $FF8604 faute encore.
    //    Mega STE : même GSTMCU, donc même faute.
    for (MachineType type : {MachineType::Ste, MachineType::MegaSte}) {
        auto m = boot(type, {
            0x46FC, 0x2700, 0x23FC, 0x0001, 0x1000, 0x0000, 0x0008,   // vecteur 2 = $11000
            0x33FC, 0x1234, 0x00FF, 0x9200,                           // $1000E
            0x13FC, 0x0000, 0x00FF, 0x8801, 0x13FC, 0x005A, 0x00FF, 0x8803,   // $10016
            0x1639, 0x00FF, 0x8604,                                   // $10026 : MOVE.B $FF8604,D3
            0x4E71, 0x60FE});                                         // $1002C
        // Gestionnaire : D7 compte ; 1re faute → $10016, 2e → $1002C.
        poke(*m, 0x11000, {0x5287, 0x508F, 0x2F7C, 0x0001, 0x0016, 0x0002,
                           0x0C47, 0x0001, 0x6708, 0x2F7C, 0x0001, 0x002C, 0x0002, 0x4E73});
        m->cpu.run(4000);
        eq("bus errors ($FF9200.w, $FF8604.b)", m->cpu.reg(7), 2);
        eq("access width back to a byte", m->bus.ioAccessWidth(), 1);
        eq("PSG written through the odd shadow", m->psg.regs_[0], 0x5A);
    }

    // 1 bis. $FFFC08-$FFFDFF, horloge des Mega comprise : un cycle /VPA, payé comme un accès à l'ACIA.
    //    [B] COMB.PRN (Atari, 4081) : $FFFC20 rend /RTCCS = 0, /VPA = 0, /DTACK = 1. Schéma du Mega ST C100166 f. 1 :
    //    la PAL de l'horloge reçoit /VMA et ne rend pas /DTACK.
    {
        auto loops = [&](MachineType type, uint16_t low) {
            auto m = boot(type, {0x46FC, 0x2700, 0x207C, 0x00FF, low,   // MOVEA.L #$FFxxxx,A0
                                 0x1010, 0x5287, 0x60FA});              // MOVE.B (A0),D0 / ADDQ.L #1,D7 / BRA
            m->cpu.run(20000);
            return long(m->cpu.reg(7));
        };
        for (MachineType type : {MachineType::Ste, MachineType::MegaSte}) {
            const long acia = loops(type, 0xFC00);
            eq("VPA cycle at $FFFC21", loops(type, 0xFC21), acia);
            eq("VPA cycle at $FFFD00", loops(type, 0xFD00), acia);
        }
        eq("Mega ST clock is a VPA cycle", loops(MachineType::MegaSt, 0xFC21), loops(MachineType::MegaSt, 0xFC00));
        eq("a VPA cycle is slower than a plain one",
           loops(MachineType::MegaSt, 0xFC21) < loops(MachineType::MegaSt, 0x8240), 1);
    }

    // 1 ter. [B] Relecture des registres du GSTMCU, vecteurs de test d'Atari (COMB.PRN, 4 mai 1988, sha256 0b673f09…) :
    //    chaque registre écrit à $AA puis $55, puis relu. Un masque par registre.
    //    ($FF8901 à $55 rend $04 : bit 0 posé sur une trame vide, coupée aussitôt.)
    {
        auto m = boot(MachineType::Ste, {0x46FC, 0x2700, 0x60FE});
        struct Reg { uint32_t a; uint8_t aa, x55; };
        for (const Reg& r : {Reg{0xFF8001, 0x0A, 0x05}, Reg{0xFF8201, 0x2A, 0x15}, Reg{0xFF8203, 0xAA, 0x55},
                             Reg{0xFF820D, 0xAA, 0x54}, Reg{0xFF8609, 0xAA, 0x55}, Reg{0xFF860B, 0xAA, 0x55},
                             Reg{0xFF860D, 0xAA, 0x54}, Reg{0xFF8901, 0x0A, 0x04}, Reg{0xFF8903, 0x2A, 0x15},
                             Reg{0xFF8905, 0xAA, 0x55}, Reg{0xFF8907, 0xAA, 0x54}, Reg{0xFF890F, 0x2A, 0x15},
                             Reg{0xFF8911, 0xAA, 0x55}, Reg{0xFF8913, 0xAA, 0x54}, Reg{0xFF820F, 0xAA, 0x55}}) {
            char name[48];
            m->bus.write8(r.a, 0xAA);
            std::snprintf(name, sizeof name, "$%06X after $AA", unsigned(r.a));
            eq(name, m->bus.read8(r.a), r.aa);
            if (r.a >= 0xFF8903 && r.a <= 0xFF8907) eq("sound counter follows the base at rest", m->bus.read8(r.a + 6), r.aa);
            m->bus.write8(r.a, 0x55);
            std::snprintf(name, sizeof name, "$%06X after $55", unsigned(r.a));
            eq(name, m->bus.read8(r.a), r.x55);
            if (r.a >= 0xFF8903 && r.a <= 0xFF8907) eq("sound counter follows the base at rest", m->bus.read8(r.a + 6), r.x55);
            m->bus.write8(r.a, 0);
        }
        // Au-delà de 4 Mo, un cycle DMA ne revient pas en bas de la RAM (feuille 19, porte PJ002).
        m->bus.ram[0x1000] = 0x5A;
        m->bus.dmaWrite8(0x401000, 0xFF);
        eq("DMA write above 4 MB is lost", m->bus.ram[0x1000], 0x5A);
        m->bus.write8(0xFF820A, 2);
        eq("$FF820A after 2", m->bus.read8(0xFF820A) & 3, 2);
        m->bus.write8(0xFF820A, 1);
        eq("$FF820A after 1", m->bus.read8(0xFF820A) & 3, 1);
        m->bus.write8(0xFF820A, 0);
        eq("$FF820A after 0", m->bus.read8(0xFF820A) & 3, 0);
        m->bus.write8(0xFF9000, 1);
        eq("$FF9000 after 1", m->bus.read8(0xFF9000) & 3, 1);
        m->bus.write8(0xFF9000, 0);
        eq("$FF9000 after 0", m->bus.read8(0xFF9000) & 3, 0);
    }

    // 2. VBL et HBL retenues par le masque : un reset (chaud ou froid) les efface, comme
    //    l'instruction RESET. Avant la première VBL suivante, aucune ne doit être prise.
    for (bool cold : {false, true}) {
        auto m = boot(MachineType::MegaSte, {0x46FC, 0x2700, 0x60FE});
        for (int i = 0; i < 4; ++i) m->runFrame();
        if (cold) m->hardReset(); else m->reset();
        m->glue.memConfig_ = 0x0A;
        poke(*m, 0x10000, {0x46FC, 0x2700, 0x23FC, 0x0001, 0x1000, 0x0000, 0x0070,
                           0x23FC, 0x0001, 0x1000, 0x0000, 0x0068,
                           0x13FC, 0x0014, 0x00FF, 0x8E01, 0x46FC, 0x2000, 0x60FE});
        poke(*m, 0x11000, {0x5287, 0x4E73});
        m->cpu.run(260);
        eq(cold ? "stale VBL/HBL after a cold reset" : "stale VBL/HBL after a warm reset", m->cpu.reg(7), 0);
    }

    // 3. [B] MC68881/MC68882 User's Manual (1987), FMOVE FPn,<ea> : « Condition Codes:
    //    Not affected ». FCMP pose Z, FMOVE.L FP1,<ea> ne doit pas y toucher.
    {
        Fpu f;
        f.reset();
        auto cmd = [&](uint16_t c) { f.write8(Fpu::BASE + 0x0A, uint8_t(c >> 8)); f.write8(Fpu::BASE + 0x0B, uint8_t(c)); };
        auto put = [&](uint32_t v) { for (int i = 0; i < 4; ++i) f.write8(Fpu::BASE + 0x10 + i, uint8_t(v >> (24 - 8 * i))); };
        auto get = [&] { uint32_t v = 0; for (int i = 0; i < 4; ++i) v = v << 8 | f.read8(Fpu::BASE + 0x10 + i); return v; };
        cmd(0x4000); put(1);                 // FMOVE.L #1,FP0
        cmd(0x4080); put(uint32_t(-5));      // FMOVE.L #-5,FP1
        cmd(0x0038);                         // FCMP FP0,FP0
        cmd(0xA800);
        eq("FCMP sets Z", get() >> 24, 0x04);
        cmd(0x6080);
        eq("FMOVE.L FP1,<ea>", int32_t(get()), -5);
        cmd(0xA800);
        eq("FMOVE to <ea> leaves the condition codes", get() >> 24, 0x04);
    }
    // 4. La dernière machine construite détruite, la première tourne encore (les
    //    crochets passent par l'instance, pas par la dernière activée), et deux machines
    //    de types différents ne s'empruntent pas leurs broches.
    {
        const W hbl = {0x46FC, 0x2700, 0x13FC, 0x000A, 0x00FF, 0x8001,
                       0x23FC, 0x0001, 0x1000, 0x0000, 0x0068, 0x23FC, 0x0001, 0x1004, 0x0000, 0x0070,
                       0x46FC, 0x2100, 0xC2C3, 0x60FC};
        auto make = [&](MachineType t) { auto m = boot(t, hbl); poke(*m, 0x11000, {0x5287, 0x4E73, 0x5286, 0x4E73}); return m; };
        auto alone = make(MachineType::Ste);
        for (int i = 0; i < 20; ++i) alone->runFrame();
        std::vector<uint8_t> want, got;
        alone->saveState(want);
        alone.reset();
        auto m = make(MachineType::Ste);
        for (int i = 0; i < 10; ++i) m->runFrame();
        { auto other = make(MachineType::St); other->runFrame(); }
        for (int i = 0; i < 10; ++i) m->runFrame();      // l'autre est détruite
        m->saveState(got);
        eq("a machine outlives the last one built", got == want, 1);
        auto a = make(MachineType::Ste), b = make(MachineType::MegaSte);
        for (int i = 0; i < 20; ++i) { b->runFrame(); a->runFrame(); }
        a->saveState(got);
        eq("alternating with another machine type", got == want, 1);
    }

    std::printf("[selftest-cpu-glue] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
