// Bit 0 de $FF820A (synchro externe) : écran noir sur STE et Mega STE, sans effet sur le reste de la trame.
// [A] rapporté : Steven Seagal, STE et moniteur CRT, Atari-Forum p291746.
#include <algorithm>
#include <cstdio>
#include <memory>

#include "core/Machine.hpp"

int testExternalSync() {
    int failures = 0;
    const struct { MachineType type; bool dark; } kCases[] = {
        {MachineType::St, false}, {MachineType::Ste, true}, {MachineType::MegaSte, true}};
    for (const auto& c : kCases) {
        auto m = std::make_unique<Machine>(512u << 10, CpuCore::Moira, c.type);
        m->freezeHostClocks();
        m->bus.loadTos("roms/etos192us.img");
        m->reset();
        const uint8_t loop[] = {0x46, 0xFC, 0x27, 0x00, 0x60, 0xFE};       // move #$2700,sr ; bra.s *
        std::copy(std::begin(loop), std::end(loop), m->bus.ram.begin() + 0x1000);
        m->cpu.setSr(0x2700);
        m->cpu.debugSetPc(0x1000);
        m->bus.write16(0xFF8240, 0x0700);                                    // bordure rouge
        const auto dark = [&](uint8_t sync) {
            m->bus.write8(0xFF820A, sync);
            for (int i = 0; i < 3; ++i) m->runFrame();
            const uint32_t* px = m->shifter.pixels();
            return std::all_of(px, px + std::size_t(m->shifter.width()) * m->shifter.height(), [](uint32_t p) { return (p & 0xFFFFFF) == 0; });
        };
        const bool ok = !dark(2) && dark(3) == c.dark && !dark(2);
        if (!ok) { ++failures; std::printf("  FAIL : synchro externe, machine %s\n", machineName(c.type)); }
    }
    return failures;
}
