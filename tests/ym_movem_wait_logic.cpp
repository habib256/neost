// Attentes du YM2149 par instruction, contre les durées relevées sur un STF.
// [A] rapporté : Hatari psg.c:118-142 @ 36a8acf0 (« verified wait states », « measured on real STF »).
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testYmMovemWait() {
    // Opcode (mots), durée relevée en cycles ; a1 = $FF8800.
    struct Case { std::vector<uint16_t> code; int cycles; const char* name; };
    const std::vector<Case> cases = {
        {{0x1281}, 12, "move.b d1,(a1)"},
        {{0x3281}, 12, "move.w d1,(a1)"},
        {{0x2281}, 16, "move.l d1,(a1)"},
        {{0x0389, 0x0000}, 20, "movep.w d1,0(a1)"},
        {{0x03C9, 0x0000}, 28, "movep.l d1,0(a1)"},
        {{0x48D1, 0x0002}, 20, "movem.l d1,(a1)"},
        {{0x48D1, 0x0006}, 28, "movem.l d1-d2,(a1)"},
        {{0x48D1, 0x000E}, 40, "movem.l d1-d3,(a1)"},
        {{0x48D1, 0x001E}, 48, "movem.l d1-d4,(a1)"},
        {{0x48D1, 0x003E}, 60, "movem.l d1-d5,(a1)"},
        {{0x48D1, 0x007E}, 68, "movem.l d1-d6,(a1)"},
        {{0x48D1, 0x00FE}, 80, "movem.l d1-d7,(a1)"},
        {{0x48D1, 0x00FF}, 88, "movem.l d0-d7,(a1)"},
        {{0x4211}, 20, "clr.b (a1)"},
        {{0x4AD1}, 16, "tas (a1)"},
    };
    std::vector<uint8_t> rom(256 * 1024, 0xFF);
    size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x602E); word(0x0206); word(0x00E0); word(0x0030);
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);                    // move #$2700,sr
    word(0x43F9); word(0x00FF); word(0x8800);      // lea $FF8800,a1
    for (int d = 0; d < 8; ++d) word(uint16_t(0x7000 | d << 9));   // moveq #0,d0-d7
    word(0x4EF9); word(0x0000); word(0x4000);      // jmp $4000 : les durées ont été relevées en RAM

    auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, MachineType::Ste);
    m->bus.rom = rom; m->bus.romBase = 0xE00000;
    m->reset();
    // Deux nop après chaque cas : le premier absorbe le réalignement d'une écriture finale (clr.b).
    uint32_t ramAt = 0x4000;
    auto ramWord = [&](uint16_t v) { m->bus.ram[ramAt++] = uint8_t(v >> 8); m->bus.ram[ramAt++] = uint8_t(v); };
    ramWord(0x4E71); ramWord(0x4E71);
    for (const auto& c : cases) { for (uint16_t w : c.code) ramWord(w); ramWord(0x4E71); ramWord(0x4E71); }
    for (int i = 0; i < 13; ++i) m->stepInstruction();   // sr, lea, 8 moveq, jmp, 2 nop
    int failures = 0;
    for (const auto& c : cases) {
        const int64_t t0 = m->sched.liveNow();
        m->stepInstruction();
        m->stepInstruction();                      // nop : 4 cycles
        const int got = int(m->sched.liveNow() - t0) - 4;
        m->stepInstruction();
        if (got != c.cycles) {
            ++failures;
            std::fprintf(stderr, "[ym-movem-wait] FAIL: %s: %d cycles (expected %d)\n", c.name, got, c.cycles);
        }
    }
    std::printf("[ym-movem-wait] %d instructions, %d failures\n", int(cases.size()), failures);
    return failures;
}
