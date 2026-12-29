// Aucune lecture de l'environnement pendant l'émulation (issue n° 49) : sous Windows, getenv coûte en
// proportion du nombre de variables, et une trace de diagnostic l'appelait à chaque écriture de palette.
// Ce fichier fournit neost::env::get à tout neost-selftest : l'éditeur de liens ne tire alors pas Env.o de
// l'archive, comme pour le module libretro (cf. util/Env.hpp).
#include "util/Env.hpp"
#include "core/Machine.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {
std::atomic<int> g_lookups{0};
std::atomic<const char*> g_last{""};
}

const char* neost::env::get(const char* name) {
    ++g_lookups;
    g_last = name;
    return std::getenv(name);
}

int testEnvLookup() {
    struct Case { MachineType type; const char* name; uint32_t rom; size_t romSize; };
    const Case cases[] = {
        {MachineType::St, "st", 0xFC0000, 192 * 1024},      {MachineType::MegaSt, "megast", 0xFC0000, 192 * 1024},
        {MachineType::Ste, "ste", 0xE00000, 256 * 1024},    {MachineType::MegaSte, "megaste", 0xE00000, 256 * 1024},
        {MachineType::Tt, "tt", 0xE00000, 512 * 1024},      {MachineType::Falcon, "falcon", 0xE00000, 512 * 1024},
    };
    int failures = 0;
    for (const Case& c : cases) {
        std::vector<uint8_t> rom(c.romSize, 0xFF);
        size_t at = 0;
        auto word = [&](uint32_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
        word(0x602E); word(0x0206); word(c.rom >> 16); word(0x0030);
        while (at < 0x30) word(0);
        word(0x46FC); word(0x2700);                                    // move #$2700,sr
        word(0x7002);                                                  // moveq #2,d0
        const size_t loop = at;
        for (int i = 0; i < 16; ++i) { word(0x31C1); word(0x8240 + 2 * i); }   // move.w d1,$FFFF8240+2i
        word(0x5241);                                                  // addq.w #1,d1
        word(0x11C1); word(0x820A);                                    // move.b d1,$FFFF820A : synchro, 50 et 60 Hz
        word(0x11C0); word(0x820A);                                    // move.b d0,$FFFF820A
        word(0x11C0); word(0x8260);                                    // move.b d0,$FFFF8260 : résolution
        word(0x4238); word(0x8260);                                    // clr.b $FFFF8260
        word(0x1438); word(0x8209);                                    // move.b $FFFF8209,d2 : compteur vidéo
        word(0x11C1); word(0x8800);                                    // move.b d1,$FFFF8800 : YM
        word(0x1438); word(0xFA01);                                    // move.b $FFFFFA01,d2 : MFP
        word(0x1438); word(0xFC00);                                    // move.b $FFFFFC00,d2 : ACIA
        word(0x11C1); word(0x4000);                                    // move.b d1,$4000 : RAM
        word(0x6000); word(uint32_t(int(loop) - int(at)) & 0xFFFF);    // bra.w loop

        auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, c.type);
        m->bus.rom = rom; m->bus.romBase = c.rom;
        m->reset();
        for (int i = 0; i < 4; ++i) m->runFrame();                     // premières lectures, légitimes
        g_lookups = 0; g_last = "";
        for (int i = 0; i < 4; ++i) m->runFrame();
        if (g_lookups) {
            ++failures;
            std::fprintf(stderr, "[env-lookup] FAIL: %s: %d lookups in 4 frames, last %s\n",
                         c.name, g_lookups.load(), g_last.load());
        }
    }
    std::printf("[env-lookup] %d machines, %d failures\n", int(sizeof cases / sizeof *cases), failures);
    return failures;
}
