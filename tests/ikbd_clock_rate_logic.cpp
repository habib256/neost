// L'horloge de l'IKBD compte le temps réel, pas des cycles à 8 MHz.
// [B] HD6301 Handbook : l'IKBD a son propre oscillateur ; une seconde vaut cpuHz cycles CPU, la
//     convention des autres délais de Ikbd.cpp. La trame PAL dure 160 256 / 8 021 248 s = 19 979 µs.
#include "core/Machine.hpp"
#include "core/Pacing.hpp"
#include <cmath>
#include <cstdio>
#include <memory>

int testIkbdClockRate() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[ikbd-clock-rate] FAIL %s\n", name); }
    };
    const auto quartz = neost::pacing::quartz();
    for (auto q : {neost::pacing::Quartz::Pal, neost::pacing::Quartz::Q32216}) {
        neost::pacing::setQuartzGlobal(q);
        auto m = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
        m->reset();
        uint8_t now[6], last[6];
        m->ikbd.clockBcd(last);
        auto nextSecond = [&] {
            do { m->runFrame(); m->ikbd.clockBcd(now); } while (now[5] == last[5]);
            last[5] = now[5];
        };
        nextSecond();
        const int64_t from = m->sched.now();
        for (int i = 0; i < 60; ++i) nextSecond();
        const double seconds = double(m->sched.now() - from) / neost::pacing::cpuHz();
        check(std::fabs(seconds - 60.0) < 0.06, "60 IKBD seconds last 60 s of CPU time");
    }
    neost::pacing::setQuartzGlobal(quartz);
    std::fprintf(stderr, "[ikbd-clock-rate] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
