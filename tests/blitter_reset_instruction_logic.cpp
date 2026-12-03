// L'instruction RESET coupe un blit en cours.
// [B] Netlist Atari du blitter (4051/ST-4082) : /RESET efface les verrous BUSY et HOG, et eux
//     seuls ; registres, compteurs et RAM halftone restent (cf. Blitter::reset).
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testBlitterResetInstruction() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[blitter-reset-insn] FAIL %s\n", name); }
    };
    // Blit partagé (non HOG), 128 × 255 mots, puis RESET : les tranches ne doivent plus partir.
    for (uint16_t control : {uint16_t(0x8000), uint16_t(0xC000)}) {
        auto m = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, MachineType::Ste);
        m->reset();
        auto& b = m->bus;
        for (uint32_t a = 0xFF8A00; a < 0xFF8A20; a += 2) b.write16(a, uint16_t(0xA500 + a));
        for (uint32_t a : {0xFF8A28u, 0xFF8A2Au, 0xFF8A2Cu}) b.write16(a, 0xFFFF);
        b.write16(0xFF8A2E, 2); b.write16(0xFF8A30, 2);
        b.write32(0xFF8A32, 0x40000);
        b.write16(0xFF8A36, 128); b.write16(0xFF8A38, 255);
        b.write16(0xFF8A3A, 0x010F);
        b.write16(0xFF8A3C, control);
        check(b.read8(0xFF8A3C) & 0x80, "blit accepted");
        if (control == 0x8000) {
            m->sched.runTo(m->sched.now() + 16);        // première tranche : compteurs entamés
            check(b.read32(0xFF8A32) != 0x40000, "shared blit has started");
        }
        const uint32_t dst = b.read32(0xFF8A32);
        const uint16_t x = b.read16(0xFF8A36), y = b.read16(0xFF8A38);
        b.peripheralReset();                             // broche /RESET (Cpu68k::didExecute)
        check(!(b.read8(0xFF8A3C) & 0xC0), "RESET clears BUSY and HOG");
        check(m->sched.cyclesUntil(Scheduler::BLITTER) < 0, "no slice left in the scheduler");
        check(!b.blitterCountCpu && b.blitterWinStart < 0, "CPU bus counting disarmed");
        m->sched.runTo(m->sched.now() + 200000);
        check(b.read32(0xFF8A32) == dst && b.read16(0xFF8A36) == x && b.read16(0xFF8A38) == y,
              "address and counters frozen, not cleared");
        check(b.read16(0xFF8A04) == uint16_t(0xA500 + 0xFF8A04), "halftone RAM kept");
        check(!(m->mfp.read8(0xFFFA01) & 0x08), "GPIP3 (INT = BUSY) back low");
        check(!(m->mfp.iprb & 0x08), "no channel 3 request left");
        // L'état repris ne contient pas de blit.
        std::vector<uint8_t> state;
        auto save = StateArchive::saver(state); m->blitter.serialize(save);
        auto load = StateArchive::loader(state.data(), state.size()); m->blitter.serialize(load);
        check(load.ok() && !m->blitter.busy(), "saved state holds no blit");
    }
    std::fprintf(stderr, "[blitter-reset-insn] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
