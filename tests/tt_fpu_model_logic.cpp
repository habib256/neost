// Coprocesseur du TT : MC68882 par défaut, MC68881 sur demande (Cpu68k::setFpu68881).
// [B] Atari TT030 Hardware Reference Manual, juin 1990, § II.2 : MC68881 en support,
//     remplaçable par une MC68882. [B] MC68881/MC68882 User's Manual (1987, extern/datasheets),
//     § 4 FSAVE et § 6.4.2.2 : cadre d'état au repos de $18 octets (68881) ou $38 (68882) ;
//     l'octet de version ($1F ici) est celui que Moira rend, le manuel le laisse au fondeur.
#include "core/Machine.hpp"

#include <cstdio>
#include <memory>

int testTtFpuModel() {
    int failures = 0;
    for (const bool mc68881 : {false, true}) {
        auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        m->bus.rom.assign(512u << 10, 0);
        m->bus.romBase = 0xE00000;
        // SSP $10000, PC $E00008 : FNOP ; FSAVE -(A7) ; BRA.S *
        const uint8_t code[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0xF2, 0x80, 0, 0, 0xF3, 0x27, 0x60, 0xFE};
        std::copy(std::begin(code), std::end(code), m->bus.rom.begin());
        m->cpu.setFpu68881(mc68881);
        m->reset();
        m->runFrame();
        const uint32_t size = mc68881 ? 24 : 56;
        const uint32_t frame = 0x10000u - 4 - size;
        const uint32_t word = uint32_t(m->bus.read16(frame)) << 16 | m->bus.read16(frame + 2);
        const uint32_t want = 0x1F000000u | size << 16;
        if (word != want) {
            ++failures;
            std::fprintf(stderr, "[tt-fpu-model] FAIL %s: FSAVE idle frame $%08X (want $%08X)\n",
                         mc68881 ? "MC68881" : "MC68882", word, want);
        }
    }
    return failures;
}
