// L'horloge de l'IKBD compte le temps réel, pas des cycles à 8 MHz, une fois réglée ; à zéro et arrêtée avant.
// [B] HD6301 Handbook : l'IKBD a son propre oscillateur ; une seconde vaut cpuHz cycles CPU, la
//     convention des autres délais de Ikbd.cpp. La trame PAL dure 160 256 / 8 021 248 s = 19 979 µs.
#include "core/Machine.hpp"
#include "core/Pacing.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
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
        if (q == neost::pacing::Quartz::Pal) {
            // Mise sous tension : horloge à zéro et arrêtée (mois 0) tant qu'elle n'est pas réglée,
            // jamais l'heure de l'hôte. [C] ROM HD6301V1 $F000-$F009 (efface $80-$FF) et $FDB6.
            // Les secondes restent le dernier octet d'un $1C : à 39, le RDR gardait $39 = Espace.
            m->ikbd.clockBcd(last);
            bool zero = true;
            for (uint8_t v : last) zero = zero && v == 0;
            check(zero, "power-on IKBD clock reads 00-00-00 00:00:00");
            for (int f = 0; f < 120; ++f) m->runFrame();
            m->ikbd.clockBcd(now);
            check(now[5] == 0 && now[4] == 0, "an IKBD clock never set does not run");
        }
        m->ikbd.setClock(26, 1, 1, 12, 0, 0);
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

    // Vrai 6301 (ROM locale, jamais versionnée : NEOST_IKBD_ROM, roms/ikbd.rom ou extern/mistery) :
    // à la mise sous tension la ROM efface $82-$87 et rien n'y est posé ; un $1B de l'Atari règle
    // l'horloge, qui tourne ensuite. [C] IKBD.ASM $F000-$F009 (effacement), $1B ($FA88), $FDB6.
    const char* env = std::getenv("NEOST_IKBD_ROM");
    for (const char* path : {env ? env : "", "roms/ikbd.rom", "extern/mistery/ikbd/rom/IKBD.ROM"}) {
        auto m = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
        if (!*path || !m->ikbd.loadMcuRom(path)) continue;
        m->reset();
        uint8_t c[6];
        for (int f = 0; f < 120; ++f) m->runFrame();
        m->ikbd.clockBcd(c);
        check(c[0] == 0 && c[1] == 0 && c[3] == 0 && c[4] == 0 && c[5] == 0,
              "HD6301: power-on clock stays 00-00-00 00:00:00, host time never written");
        m->ikbd.write8(0xFFFC00, 0x03);   // reset maître de l'ACIA, puis /64 8N1 comme le TOS
        m->ikbd.write8(0xFFFC00, 0x96);
        for (uint8_t v : {uint8_t(0x1B), uint8_t(0x26), uint8_t(0x01), uint8_t(0x01),
                          uint8_t(0x12), uint8_t(0x00), uint8_t(0x00)}) {
            for (int f = 0; f < 50 && !(m->ikbd.read8(0xFFFC00) & 2); ++f) m->runFrame();
            m->ikbd.write8(0xFFFC02, v);
            m->runFrame();
        }
        for (int f = 0; f < 150; ++f) m->runFrame();
        m->ikbd.clockBcd(c);
        check(c[0] == 0x26 && c[1] == 0x01 && c[3] == 0x12 && c[4] == 0x00 && c[5] >= 0x02 && c[5] <= 0x05,
              "HD6301: clock set by $1B, then running");
        std::fprintf(stderr, "[ikbd-clock-rate] HD6301 %s: %02X-%02X-%02X %02X:%02X:%02X\n", path,
                     c[0], c[1], c[2], c[3], c[4], c[5]);
        break;
    }
    std::fprintf(stderr, "[ikbd-clock-rate] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
