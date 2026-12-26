// Attentes des ACIA 6850 : chaque cycle VPA du 68000 se cale sur l'horloge E.
// [B] M68000UM Rev. 8 (sha256 e41cbe7e), annexe B, p. B-3 et B-4 (PDF 204-205) ; E = dix horloges, p. 3-8.
// [A] rapporté : Hatari acia.c:128-142 @ 36a8acf0, 520 STF : 8, 8, 12, 16 et 24 cycles, plus 6 par octet lu et
//     l'attente de E. Le modèle attendu ci-dessous part des seuls cycles de bus et doit retrouver ces durées.
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testAciaVpaWait() {
    // Cycles de bus de l'instruction : 'A' accès ACIA, 'R' accès RAM (créneau de quatre cycles).
    struct Case { std::vector<uint16_t> code; const char* bus; const char* name; };
    const std::vector<Case> cases = {
        {{0x1211}, "AR", "move.b (a1),d1"},
        {{0x3211}, "AR", "move.w (a1),d1"},
        {{0x2211}, "AAR", "move.l (a1),d1"},
        {{0x0309, 0x0000}, "RAAR", "movep.w 0(a1),d1"},
        {{0x0349, 0x0000}, "RAAAAR", "movep.l 0(a1),d1"},
        {{0x4211}, "ARA", "clr.b (a1)"},
        {{0x08D1, 0x0000}, "RARA", "bset #0,(a1)"},
    };
    constexpr int kPhases = 5;                     // E contre le créneau RAM : 0, 4, 8, 12, 16 modulo 20
    std::vector<uint8_t> rom(256 * 1024, 0xFF);
    size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x602E); word(0x0206); word(0x00E0); word(0x0030);
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);                    // move #$2700,sr
    word(0x43F9); word(0x00FF); word(0xFC00);      // lea $FFFC00,a1 : movep.l couvre les deux ACIA
    word(0x4EF9); word(0x0000); word(0x4000);      // jmp $4000

    auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, MachineType::St);
    m->bus.rom = rom; m->bus.romBase = 0xE00000;
    m->reset();
    uint32_t ramAt = 0x4000;
    auto ramWord = [&](uint16_t v) { m->bus.ram[ramAt++] = uint8_t(v >> 8); m->bus.ram[ramAt++] = uint8_t(v); };
    ramWord(0x4E71); ramWord(0x4E71);
    for (const auto& c : cases)
        for (int p = 0; p < kPhases * 2; ++p) { for (uint16_t w : c.code) ramWord(w); for (int n = 0; n < 2 + p % 2; ++n) ramWord(0x4E71); }
    for (int i = 0; i < 5; ++i) m->stepInstruction();   // sr, lea, jmp, 2 nop
    int failures = 0, runs = 0;
    bool phases[20] = {};
    for (const auto& c : cases)
        for (int p = 0; p < kPhases * 2; ++p, ++runs) {
            const int64_t t0 = m->cpu.busClockNow();   // origine de E et des créneaux RAM
            phases[t0 % 20] = true;
            int64_t t = t0;
            for (const char* b = c.bus; *b; ++b)
                t = (*b == 'A') ? (t + 9) / 10 * 10 + 10 : (t + 3) / 4 * 4 + 4;
            t = (t + 3) / 4 * 4 + 4;               // nop : préchargement en RAM
            m->stepInstruction();
            m->stepInstruction();
            const int64_t got = m->cpu.busClockNow() - t0;
            if (got != t - t0) {
                ++failures;
                std::fprintf(stderr, "[acia-vpa-wait] FAIL: %s at phase %d: %d cycles (expected %d)\n",
                             c.name, int(t0 % 20), int(got), int(t - t0));
            }
            for (int n = 1; n < 2 + p % 2; ++n) m->stepInstruction();
        }
    int seen = 0;
    for (bool b : phases) seen += b;
    if (seen < kPhases) { ++failures; std::fprintf(stderr, "[acia-vpa-wait] FAIL: only %d phases seen\n", seen); }
    std::printf("[acia-vpa-wait] %d runs, %d phases, %d failures\n", runs, seen, failures);
    return failures;
}
