// Blits HOG enchaînés par le 68030 du Falcon : chaque blit part avant que le CPU ne
// réécrive les registres du suivant.
// [B] MC68030 UM, 3e éd. (1990), § 7.7 : un seul maître du bus à la fois ; le premier cycle
//     de bus du 68030 attend la fin du blit. [F] Entre-temps il continue sur ses caches
//     (§ 7.5.3 le dit de HALT ; cf. Cpu68k.cpp, NeostMoira::bus030Cycle).
// Le programme reprend la boucle de remplissage de Beams (tSCc 2005, $227A4-$227CC) :
// source, destination, X, `addq.w #1` sur Y, puis $C0 dans le contrôle, quatre fois de
// suite, cache d'instructions actif. Avant le correctif, le crédit de recouvrement d'un
// blit n'était jamais rendu par un accès du 68030 : le troisième tour réécrivait les
// registres du deuxième blit encore en attente (docs/CASE_STUDIES.md, « Beams »).
#include "core/Machine.hpp"
#include <cstdio>
#include <vector>

int testFalconBlitterCpu030() {
    int failures = 0;
    auto check = [&](bool ok, const char* label, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[falcon-blit030] FAIL: %s (got $%X)\n", label, got); }
    };
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    auto put = [&](std::size_t o, std::initializer_list<uint16_t> ws) {
        for (uint16_t w : ws) { rom[o++] = uint8_t(w >> 8); rom[o++] = uint8_t(w); }
    };
    constexpr int kWords = 64;                       // mots par ligne (X)
    put(0, {0x0000, 0x8000, 0x00E0, 0x0030});        // SSP = $8000, PC = $E00030
    put(0x30, {
        0x2E7C, 0x0010, 0x0000,                 // E00030 MOVEA.L #$100000,A7
        0x13FC, 0x0025, 0xFFFF, 0x8007,         // E00036 MOVE.B #$25,$FFFF8007 (CPU et blitter à 16 MHz, comme TOS 4)
        0x7001,                                 // E0003E MOVEQ #1,D0
        0x4E7B, 0x0002,                         // E00040 MOVEC D0,CACR (cache d'instructions)
        0x31FC, 0x0002, 0x8A20,                 // E00044 MOVE.W #2,$8A20.w (incrément X source)
        0x31FC, 0x0000, 0x8A22,                 // E0004A MOVE.W #0,$8A22.w (incrément Y source)
        0x31FC, 0xFFFF, 0x8A28,                 // E00050 masques de bord 1-3
        0x31FC, 0xFFFF, 0x8A2A,
        0x31FC, 0xFFFF, 0x8A2C,
        0x31FC, 0x0002, 0x8A2E,                 // E00062 MOVE.W #2,$8A2E.w (incrément X destination)
        0x31FC, 0x0000, 0x8A30,                 // E00068 MOVE.W #0,$8A30.w (incrément Y destination)
        0x31FC, 0x0000, 0x8A38,                 // E0006E MOVE.W #0,$8A38.w (Y)
        0x31FC, 0x0203, 0x8A3A,                 // E00074 HOP 2 (source), LOP 3 (source)
        0x11FC, 0x0000, 0x8A3D,                 // E0007A MOVE.B #0,$8A3D.w (skew)
        0x4DF9, 0x0001, 0x0000,                 // E00080 LEA $10000,A6 (sources)
        0x47F9, 0x0002, 0x0000,                 // E00086 LEA $20000,A3 (destinations)
        0x303C, uint16_t(kWords),               // E0008C MOVE.W #64,D0 (X)
        0x7203,                                 // E00090 MOVEQ #3,D1 (quatre tours)
        0x4BF8, 0x8A24,                         // E00092 LEA $8A24.w,A5
        0x2ACE,                                 // E00096 MOVE.L A6,(A5)+ (source)
        0x4BED, 0x000A,                         // E00098 LEA ($A,A5),A5
        0x2ACB,                                 // E0009C MOVE.L A3,(A5)+ (destination)
        0x3AC0,                                 // E0009E MOVE.W D0,(A5)+ (X)
        0x525D,                                 // E000A0 ADDQ.W #1,(A5)+ (Y : 0 → 1 si le blit précédent est fini)
        0x1B7C, 0x00C0, 0x0002,                 // E000A2 MOVE.B #$C0,($2,A5) (BUSY + HOG)
        0x4DEE, 0x1000,                         // E000A8 LEA ($1000,A6),A6
        0x47EB, 0x1000,                         // E000AC LEA ($1000,A3),A3
        0x51C9, 0xFFE0,                         // E000B0 DBRA D1,$E00092
        0x60FE,                                 // E000B4 BRA.S *
    });
    Machine falcon(4u << 20, CpuCore::Moira, MachineType::Falcon);
    falcon.bus.rom = rom; falcon.bus.romBase = 0xE00000;
    falcon.freezeHostClocks();
    falcon.reset();
    for (int line = 0; line < 4; ++line)
        for (int i = 0; i < kWords; ++i)
            falcon.bus.write16(0x10000 + 0x1000 * line + 2 * i, uint16_t(0x1000 * (line + 1) + i));
    falcon.runFrame();                               // le programme tient dans une trame
    falcon.runFrame();
    check(falcon.cpu.pc() == 0xE000B4, "program reaches its end", falcon.cpu.pc());
    for (int line = 0; line < 4; ++line) {
        const uint32_t dst = 0x20000 + 0x1000 * line;
        bool same = true;
        unsigned got = 0;
        for (int i = 0; i < kWords && same; ++i) {
            got = falcon.bus.read16(dst + 2 * i);
            same = got == unsigned(0x1000 * (line + 1) + i);
        }
        check(same, "each blit copies its own line", got);
        check(falcon.bus.read16(dst + 2 * kWords) == 0, "each blit is one line high (Y = 1)",
              falcon.bus.read16(dst + 2 * kWords));
    }
    check((falcon.bus.read8(0xFF8A3C) & 0x80) == 0, "the last blit has finished", falcon.bus.read8(0xFF8A3C));
    return failures;
}
