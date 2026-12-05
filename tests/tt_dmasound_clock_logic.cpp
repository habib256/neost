// Cadence du son DMA du TT : quartz maître contre oscillateur séparé du STE.
// [B] Schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuilles 2 et 8 :
//     le shifter son U800 n'a
//     que CLK16F et CLK2, tirés de l'oscillateur U203 (cf. DmaSound.cpp, dacRatio).
// [D] Hatari dmaSnd.c:219-222 @ a03cd7c3 : 32 215 905 / 640 à 50 kHz, soit 160 cycles
//     de l'ordonnanceur par échantillon.
#include "core/Bus.hpp"
#include "core/DmaSound.hpp"
#include "core/Pacing.hpp"
#include "core/Scheduler.hpp"
#include <cstdio>

namespace {
constexpr uint32_t kStart = 0x020000;

// Joue une trame mono et renvoie le compteur d'adresse après `cycles`, HBL à 512 cycles.
uint32_t played(MachineType machine, uint8_t mode, int64_t cycles) {
    Bus bus{1024u * 1024u};
    Scheduler sched;
    DmaSound snd{bus};
    bus.machine = machine;
    snd.setScheduler(&sched);
    const uint32_t end = kStart + 0x60000;
    snd.write8(0xFF8903, uint8_t(kStart >> 16)); snd.write8(0xFF8905, 0); snd.write8(0xFF8907, 0);
    snd.write8(0xFF890F, uint8_t(end >> 16)); snd.write8(0xFF8911, 0); snd.write8(0xFF8913, 0);
    snd.write8(0xFF8921, mode);
    snd.write8(0xFF8901, 1);
    for (int64_t t = 512; t <= cycles; t += 512) { sched.runTo(t); snd.onHbl(); }
    return (uint32_t(snd.read8(0xFF8909)) << 16) | (uint32_t(snd.read8(0xFF890B)) << 8)
         | uint32_t(snd.read8(0xFF890D));
}
}  // namespace

int testTtDmaSoundClock() {
    int failures = 0;
    auto check = [&](bool ok, const char* label, long got, long want) {
        if (!ok) {
            ++failures;
            std::fprintf(stderr, "[tt-dmasound-clock] FAIL: %s (got %ld, want %ld)\n", label, got, want);
        }
    };
    const neost::pacing::Quartz saved = neost::pacing::quartz();
    // 1 600 000 cycles à 50 kHz : 10 000 échantillons pile sur TT. Le compteur montre
    // l'adresse de fetch, en avance de la FIFO (8 octets au plus).
    neost::pacing::setQuartzGlobal(neost::pacing::Quartz::Q32216);
    const long tt50 = long(played(MachineType::Tt, 0x83, 1600000) - kStart);
    check(tt50 >= 10000 && tt50 <= 10008, "TT 50 kHz: one sample per 160 cycles", tt50, 10000);
    const long tt6 = long(played(MachineType::Tt, 0x80, 1600000) - kStart);
    check(tt6 >= 1250 && tt6 <= 1258, "TT 6 kHz: one sample per 1280 cycles", tt6, 1250);
    // Le STE garde son oscillateur séparé : 50 066 Hz rapportés au quartz en service.
    const long ste50 = long(played(MachineType::Ste, 0x83, 1600000) - kStart);
    const long steWant = long(1600000LL * 50066 / neost::pacing::cpuHzInt());
    check(ste50 >= steWant && ste50 <= steWant + 8, "STE 50 kHz keeps its own oscillator", ste50, steWant);
    // Sur TT, le nombre de cycles par échantillon ne dépend pas du quartz choisi.
    neost::pacing::setQuartzGlobal(neost::pacing::Quartz::Pal);
    const long ttPal = long(played(MachineType::Tt, 0x83, 1600000) - kStart);
    check(ttPal == tt50, "TT sample period is a fixed cycle count", ttPal, tt50);
    neost::pacing::setQuartzGlobal(saved);
    return failures;
}
