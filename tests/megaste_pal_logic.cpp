// Mega STE : ce que disent les équations d'Atari de ses PAL.
// [B] archive.org, atari-hq-archive-1, TECHDOCS/MSTE/PALS : CCTL.DOC (U12, cache), SCCCTL.DOC (UA03, SCC),
//     CLKCTL16.DOC (U407, densité). Équations de conception, pas un relevé de puce.
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testMegaStePal() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* what, int got) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[megaste-pal] FAIL: %s (got %d)\n", what, got); }
    };
    std::vector<uint8_t> rom(256 * 1024, 0xFF);
    size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x602E); word(0x0206); word(0x00E0); word(0x0030);
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);                                   // move #$2700,sr
    word(0x43F9); word(0x00FF); word(0x8C81);                     // lea $FF8C81,a1
    word(0x45F9); word(0x00E0); word(0x0101);                     // lea $E00101,a2
    word(0x1011);                                                 // move.b (a1),d0 : SCC
    word(0x1010);                                                 // move.b (a0),d0 : ROM, a0 = $E00100
    word(0x13FC); word(0x0003); word(0x00FF); word(0x8E21);       // move.b #3,$FF8E21 : 16 MHz et cache
    word(0x1012);                                                 // move.b (a2),d0
    rom[0x100] = 0x12; rom[0x101] = 0x34;

    auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, MachineType::MegaSte);
    m->bus.rom = rom; m->bus.romBase = 0xE00000;
    m->reset();
    for (int i = 0; i < 3; ++i) m->stepInstruction();
    int64_t t0 = m->sched.liveNow();
    m->stepInstruction();
    // 8 cycles sans attente ; DTACK au 4e front de CLK8 au lieu du 1er : trois de plus.
    check(m->sched.liveNow() - t0 == 11, "SCC access takes three wait states", int(m->sched.liveNow() - t0));
    m->stepInstruction();
    m->stepInstruction();                                         // cache allumé
    uint16_t cached = 0;
    check(!m->bus.megaSteCacheRead(0xE00100, 2, cached, true), "ROM word not cached yet", cached);
    m->stepInstruction();
    check(m->bus.megaSteCacheRead(0xE00100, 2, cached, true) && cached == 0x1234,
          "a ROM byte read fills the whole word", cached);

    // U407 : XRESET, donc aussi le bouton, remet la densité en DD.
    m->bus.write16(0xFF860E, 0x0003);
    check(m->fdc.densityMode() == 3, "density latch written", m->fdc.densityMode());
    m->fdc.reset(false);
    check(m->fdc.densityMode() == 0, "warm reset clears the density latch", m->fdc.densityMode());

    std::printf("[megaste-pal] %d checks, %d failures\n", checks, failures);
    return failures;
}
