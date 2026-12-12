// ShifterPixels : le pas rapide de la basse résolution laisse le même état que quatre périodes, et une ligne
// ordinaire sort ses seize pixels par groupe dans l'ordre. Le fond (transcription) se juge à tools/run_stcpu_shifter.py.
#include "core/ShifterPixels.hpp"
#include <cstdio>
#include <random>

int testShifterPixels() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[shifter-pixels] FAIL: %s\n", label); }
    };
    using neost::ShifterPixels;
    // Entrées au hasard, changées au début d'un groupe ; impulsions de haute et de moyenne résolution au milieu.
    std::mt19937 rng(68000);
    ShifterPixels slow, fast;
    slow.setClockPhase(1); fast.setClockPhase(1);
    ShifterPixels::In in;
    bool same = true; long quick = 0;
    for (int group = 0; group < 400000 && same; ++group) {
        const uint32_t r = rng();
        if (!(r & 63)) in.de = !in.de;
        if (!(r & 0x300)) in.load = !in.load;
        if (!(r & 0xFF000)) in.scroll = uint8_t((r >> 20) & 15);
        in.din = uint16_t(r >> 8); in.ink = (r >> 31) != 0;
        const bool pulse = (group % 97) < 5;
        in.mode = pulse ? uint8_t(1 + (group / 97) % 2) : uint8_t(0);
        for (int k = 0; k < 4; ++k) slow.step(in);
        if (fast.canStepLow4(in)) { fast.stepLow4(in); ++quick; }
        else for (int k = 0; k < 4; ++k) fast.step(in);
        same = slow.sameState(fast) && slow.output() == fast.output();
    }
    check(same, "four low-resolution periods at once leave the same state");
    check(quick > 300000, "the quick path is exercised");

    // Une ligne ordinaire : DE à 432, LOAD à DE + 24 puis tous les 16, premier pixel à 529.
    ShifterPixels s; s.setClockPhase(1);
    ShifterPixels::In line; line.load = true;
    const uint16_t words[4] = { 0xAAAA, 0xCCCC, 0xF0F0, 0xFF00 };
    bool order = true;
    for (int t = 0; t < 2048; ++t) {
        line.de = t >= 432 && t < 1712;
        const int since = t - 452;
        line.load = !(since >= 0 && since < 80 * 16 && (since & 15) < 4);
        if (since >= 0 && (since & 15) == 4) line.din = words[(since >> 4) & 3];
        s.step(line);
        if (t >= 529 && t < 529 + 320 * 4 && ((t - 529) & 3) == 0)
            order = order && s.output() == (15 - (((t - 529) >> 2) & 15));
    }
    check(order, "an ordinary line shows its groups of sixteen pixels in order");
    std::printf("[shifter-pixels] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
