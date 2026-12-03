// Banc commun des tests d'état : une machine sans TOS dont le programme enchaîne des blits
// HOG de plusieurs trames (instruction garée) et plus d'une trame sans blit.
#pragma once
#include "core/Machine.hpp"
#include "util/Crc32.hpp"
#include <cstring>
#include <memory>
#include <vector>

namespace hogrig {
// Programme : blits HOG de 256 Ko en boucle, D7 compte les blits achevés.
inline std::vector<uint8_t> blitLoop() {
    std::vector<uint8_t> b;
    auto w = [&](std::initializer_list<int> v) {
        for (int x : v) { b.push_back(uint8_t(x >> 8)); b.push_back(uint8_t(x)); }
    };
    w({0x46FC, 0x2700, 0x13FC, 0x000A, 0x00FF, 0x8001, 0x7E00});
    const int loop = int(b.size());
    w({0x33FC, 2, 0xFF, 0x8A20, 0x33FC, 2, 0xFF, 0x8A22, 0x23FC, 0x0010, 0, 0xFF, 0x8A24});
    w({0x33FC, 0xFFFF, 0xFF, 0x8A28, 0x33FC, 0xFFFF, 0xFF, 0x8A2A, 0x33FC, 0xFFFF, 0xFF, 0x8A2C});
    w({0x33FC, 2, 0xFF, 0x8A2E, 0x33FC, 2, 0xFF, 0x8A30, 0x23FC, 0x0020, 0, 0xFF, 0x8A32});
    w({0x33FC, 0, 0xFF, 0x8A36, 0x33FC, 1, 0xFF, 0x8A38, 0x33FC, 0x0203, 0xFF, 0x8A3A});
    w({0x33FC, 0xC000, 0xFF, 0x8A3C, 0x0839, 7, 0xFF, 0x8A3C, 0x66F6, 0x5287});
    w({0x303C, 0x3FFF, 0x51C8, 0xFFFE});           // un peu plus d'une trame sans blit
    w({0x6000, uint16_t(loop - int(b.size()) - 2)});
    return b;
}

inline std::unique_ptr<Machine> bare(MachineType t = MachineType::Ste) {
    auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, t);
    m->bus.rom.assign(256 * 1024, 0);
    const uint8_t vec[8] = {0, 8, 0, 0, 0, 1, 0, 0};
    std::memcpy(m->bus.rom.data(), vec, 8);
    m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    return m;
}
inline std::unique_ptr<Machine> boot(MachineType t = MachineType::Ste) {
    auto m = bare(t);
    const auto p = blitLoop();
    std::copy(p.begin(), p.end(), m->bus.ram.begin() + 0x10000);
    m->reset();
    return m;
}

inline bool unpark(Machine& m) {
    for (int i = 0; i < 64 && m.parkedInInstruction(); ++i) m.runFrame();
    return !m.parkedInInstruction();
}
inline bool park(Machine& m) {
    for (int i = 0; i < 64 && !m.parkedInInstruction(); ++i) m.runFrame();
    return m.parkedInInstruction();
}

// Suite de la machine : `frames` trames puis l'état, une fois l'instruction finie.
inline std::vector<uint8_t> follow(Machine& m, int frames) {
    for (int i = 0; i < frames; ++i) m.runFrame();
    std::vector<uint8_t> s;
    if (!unpark(m) || !m.saveState(s)) s.clear();
    return s;
}

inline void resign(std::vector<uint8_t>& st) {
    const uint32_t crc = neost::crc32(st.data() + Machine::kStateHeaderSize, st.size() - Machine::kStateHeaderSize);
    std::memcpy(st.data() + Machine::kStateHeaderSize - 4, &crc, 4);
}
}   // namespace hogrig

