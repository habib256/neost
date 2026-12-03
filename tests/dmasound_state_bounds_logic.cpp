// Dates du son DMA relues d'un état : une date absurde figeait updateDac (boucle de plusieurs
// milliards d'échantillons) ou débordait en signé. [interne] Même garde que Scheduler::serialize.
#include "core/Bus.hpp"
#include "core/DmaSound.hpp"
#include "core/Pacing.hpp"
#include "core/Scheduler.hpp"
#include <cstdio>
#include <cstring>
#include <vector>

int testDmaSoundStateBounds() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[dmasound-state-bounds] FAIL %s\n", name); }
    };
    // ctrl, mode, pad, cinq adresses, FIFO (8 + 2 + 2) : dacLast_ puis dacRem_.
    constexpr size_t kLast = 3 + 20 + 8 + 4, kRem = kLast + 8;
    struct Rig {
        Bus bus; Scheduler sched; DmaSound snd{bus};
        explicit Rig(bool play) {
            bus.machine = MachineType::Ste; bus.dmasnd = &snd; snd.setScheduler(&sched);
            sched.runTo(int64_t(1) << 40);          // longue session, son jamais joué : dacLast_ ancien
            bus.write8(0xFF8903, 1); bus.write8(0xFF890F, 2); bus.write8(0xFF8921, 3);
            if (play) { bus.write8(0xFF8901, 3); sched.runTo(sched.now() + 512); snd.onHbl(); }
        }
    };
    auto accepted = [](bool play, size_t off, int64_t value, bool patch) {
        Rig r(play);
        std::vector<uint8_t> state;
        auto save = StateArchive::saver(state); r.snd.serialize(save);
        if (patch) std::memcpy(&state[off], &value, sizeof value);
        Rig other(false);
        other.sched.runTo(r.sched.now());
        auto load = StateArchive::loader(state.data(), state.size()); other.snd.serialize(load);
        return load.ok();
    };
    check(accepted(false, 0, 0, false), "idle DAC, very old date: accepted");
    check(accepted(true, 0, 0, false), "playing state accepted");
    check(!accepted(true, kLast, 0, true), "playing with a date hours in the past: refused");
    check(!accepted(true, kLast, INT64_MIN + 1, true), "negative date: refused");
    check(!accepted(false, kLast, -1, true), "negative date while idle: refused");
    check(!accepted(true, kLast, INT64_MAX, true), "date far in the future: refused");
    check(!accepted(true, kRem, -1, true), "negative remainder: refused");
    check(!accepted(true, kRem, neost::pacing::cpuHzInt(), true), "remainder above one second: refused");
    std::fprintf(stderr, "[dmasound-state-bounds] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
