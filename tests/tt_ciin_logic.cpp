// Entrée CIIN du 68030 sur TT : les E/S ne passent jamais par le cache de données.
// [B] Atari, TT030 Hardware Reference Manual, juin 1990, § V p. 21-22, colonne
//     « cacheable » (cf. Cpu68k.cpp, NeostMoira::ciin).
// Le 68030 tourne cache de données actif et PMMU coupée. Il lit deux fois le compteur
// du Timer A du MFP-ST, en marche, à la même adresse : un registre mis en cache
// rendrait deux fois la même valeur. Contrôle : deux lectures d'un mot de ST-RAM
// réécrit par l'hôte entre elles rendent l'ancien contenu, servi par le cache.
#include "core/Machine.hpp"
#include <cstdio>
#include <vector>

int testTtCiin() {
    int failures = 0;
    auto check = [&](bool ok, const char* label, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-ciin] FAIL: %s (got $%X)\n", label, got); }
    };
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    auto put = [&](std::size_t o, std::initializer_list<uint16_t> ws) {
        for (uint16_t w : ws) { rom[o++] = uint8_t(w >> 8); rom[o++] = uint8_t(w); }
    };
    put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
    put(0x30, {
        0x2E7C, 0x001F, 0xF000,                 // E00030 MOVEA.L #$1FF000,A7
        0x203C, 0x0000, 0x0100,                 // E00036 MOVE.L #$100,D0
        0x4E7B, 0x0002,                         // E0003C MOVEC D0,CACR (ED)
        0x13FC, 0x00FF, 0xFFFF, 0xFA1F,         // E00040 MOVE.B #$FF,$FFFFFA1F (TADR)
        0x13FC, 0x0001, 0xFFFF, 0xFA19,         // E00048 MOVE.B #1,$FFFFFA19 (délai /4)
        0x1239, 0xFFFF, 0xFA1F,                 // E00050 MOVE.B $FFFFFA1F,D1
        0x2839, 0x0000, 0x0800,                 // E00056 MOVE.L $800,D4 (remplit le cache)
        0x7614,                                 // E0005C MOVEQ #20,D3
        0x51CB, 0xFFFE,                         // E0005E DBRA D3,*
        0x1439, 0xFFFF, 0xFA1F,                 // E00062 MOVE.B $FFFFFA1F,D2
        0x13C1, 0x0000, 0x0900,                 // E00068 MOVE.B D1,$900
        0x13C2, 0x0000, 0x0901,                 // E0006E MOVE.B D2,$901
        0x4E71,                                 // E00074 NOP (l'hôte réécrit $800 ici)
        0x2A39, 0x0000, 0x0800,                 // E00076 MOVE.L $800,D5
        0x23C5, 0x0000, 0x0904,                 // E0007C MOVE.L D5,$904
        0x60FE,                                 // E00082 BRA.S *
    });
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = rom; tt.bus.romBase = 0xE00000;
    tt.freezeHostClocks();
    tt.reset();
    tt.bus.write32(0x800, 0x11223344u);
    auto runTo = [&](uint32_t pc) {
        tt.cpu.setBreakpoint(pc);
        for (int i = 0; i < 40 && !tt.cpu.breakpointHit(); ++i) tt.cpu.run(100);
        const bool hit = tt.cpu.breakpointHit();
        tt.cpu.clearAllBreakpoints();
        tt.cpu.clearBreakpointHit();
        return hit;
    };
    check(runTo(0xE00074), "program reaches the host write point", 0);
    tt.bus.write32(0x800, 0x55667788u);         // derrière le dos du CPU, sans cycle snoopé
    tt.cpu.run(2000);
    const unsigned first = tt.bus.read8(0x900), second = tt.bus.read8(0x901);
    check(first != second, "two cached-enabled reads of MFP TADR differ (CIIN)", second);
    check(tt.bus.read32(0x904) == 0x11223344u, "ST-RAM read is served by the data cache",
          tt.bus.read32(0x904));
    return failures;
}
