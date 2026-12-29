// Attente du MFP 68901 selon la mémoire qui porte le programme.
// [A] Dio, STFM, Atari-Forum p=255994 (30 juillet 2014) : trois cycles d'attente, puis un cycle de
// réalignement de l'accès RAM suivant. La ROM n'attend pas ce créneau : trois cycles pour un départ
// aligné, puis quatre pour le départ impair qui en résulte ([B] déduit de la fiche, cf. Cpu68k).
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testMfpWait() {
    int failures = 0, checks = 0;
    for (const MachineType type : {MachineType::St, MachineType::Ste}) {
        for (const bool fromRam : {true, false}) {
            // a1 = $FFFA01 (GPIP) : lecture puis écriture d'un octet, 8 cycles sans attente.
            const std::vector<uint16_t> code = {0x4E71, 0x4E71, 0x1211, 0x4E71, 0x4E71, 0x1281, 0x4E71, 0x4E71};
            std::vector<uint8_t> rom(256 * 1024, 0xFF);
            size_t at = 0;
            auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
            word(0x602E); word(0x0206); word(0x00E0); word(0x0030);
            while (at < 0x30) word(0);
            word(0x46FC); word(0x2700);                    // move #$2700,sr
            word(0x43F9); word(0x00FF); word(0xFA01);      // lea $FFFA01,a1
            if (fromRam) { word(0x4EF9); word(0x0000); word(0x4000); }   // jmp $4000
            else for (uint16_t w : code) word(w);

            auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, type);
            m->bus.rom = rom; m->bus.romBase = 0xE00000;
            m->reset();
            uint32_t ramAt = 0x4000;
            for (uint16_t w : code) { m->bus.ram[ramAt++] = uint8_t(w >> 8); m->bus.ram[ramAt++] = uint8_t(w); }
            for (int i = 0; i < (fromRam ? 5 : 4); ++i) m->stepInstruction();   // sr, lea, (jmp), 2 nop
            for (const char* name : {"read", "write"}) {
                const int64_t t0 = m->sched.liveNow();
                m->stepInstruction(); m->stepInstruction(); m->stepInstruction();   // l'accès et deux nop
                const int got = int(m->sched.liveNow() - t0) - 8, want = fromRam || *name == 'w' ? 12 : 11;
                ++checks;
                if (got == want) continue;
                ++failures;
                std::fprintf(stderr, "[mfp-wait] FAIL: %s from %s: %d cycles (expected %d)\n",
                             name, fromRam ? "RAM" : "ROM", got, want);
            }
        }
    }
    std::printf("[mfp-wait] %d checks, %d failures\n", checks, failures);
    return failures;
}
