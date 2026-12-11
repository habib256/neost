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

static int testCiin(MachineType type) {
    int failures = 0;
    auto check = [&](bool ok, const char* label, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[%s-ciin] FAIL: %s (got $%X)\n",
            type == MachineType::Tt ? "tt" : "falcon", label, got); }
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
    if (type == MachineType::Falcon) {
        // [B] MC68030UM § 9.7.3 : TT1.CI agit aussi avec TC.E à zéro.
        // Le Falcon ne câble pas CIIN. Le préambule couvre $FFxxxxxx et
        // rejoint le programme commun, qui vérifie aussi le cache en RAM basse.
        put(4, {0x00e0, 0x0100});  // PC initial
        put(0x100, {0xf039, 0x0c00, 0x00e0, 0x0110,  // pmove $E00110,tt1
                    0x4ef9, 0x00e0, 0x0030});
        put(0x110, {0xff00, 0x8507});
    }
    Machine machine(2u << 20, CpuCore::Moira, type);
    machine.bus.rom = rom; machine.bus.romBase = 0xE00000;
    machine.freezeHostClocks();
    machine.reset();
    machine.bus.write32(0x800, 0x11223344u);
    auto runTo = [&](uint32_t pc) {
        machine.cpu.setBreakpoint(pc);
        // Un seul quantum : cpu.run n'avance pas l'ordonnanceur, et une lecture du MFP dans
        // un quantum suivant verrait un compteur daté de travers (artefact du banc).
        for (int i = 0; i < 4 && !machine.cpu.breakpointHit(); ++i) machine.cpu.run(4000);
        const bool hit = machine.cpu.breakpointHit();
        machine.cpu.clearAllBreakpoints();
        machine.cpu.clearBreakpointHit();
        return hit;
    };
    check(runTo(0xE00074), "program reaches the host write point", 0);
    machine.bus.write32(0x800, 0x55667788u);         // derrière le dos du CPU, sans cycle snoopé
    machine.cpu.run(2000);
    const unsigned first = machine.bus.read8(0x900), second = machine.bus.read8(0x901);
    check(first != second, "two cached-enabled reads of MFP TADR differ (CIIN)", second);
    check(machine.bus.read32(0x904) == 0x11223344u, "ST-RAM read is served by the data cache",
          machine.bus.read32(0x904));
    return failures;
}

int testTtCiin() {
    return testCiin(MachineType::Tt) + testCiin(MachineType::Falcon);
}

// Entrée CBACK du 68030 sur TT : seule la TT-RAM remplit une ligne du cache en rafale.
// [B] Schéma TT030/32 C301762-001, feuilles 1 et 11 ; manuel TT § II.4 (cf. Cpu68k.cpp,
//     NeostMoira::cback). Cache de données actif avec DBE, PMMU coupée. Le 68030 lit le
//     premier mot long d'une ligne en ST-RAM puis en TT-RAM (lignes 1 et 0 du cache :
//     deux lignes distinctes, sinon la seconde évince la première) ; l'hôte réécrit ensuite le
//     deuxième mot long des deux lignes, comme un DMA. Sans rafale, la relecture en ST-RAM
//     manque le cache et rend la valeur neuve ; en TT-RAM, la rafale avait rempli la ligne
//     et la relecture rend l'ancienne. C'est le cas du tampon SCSI de MetaDOS sous TOS 3.06
//     (docs/CASE_STUDIES.md, « MetaDOS sur le SCSI du TT »).
int testTtCback() {
    int failures = 0;
    auto check = [&](bool ok, const char* label, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-cback] FAIL: %s (got $%X)\n", label, got); }
    };
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    auto put = [&](std::size_t o, std::initializer_list<uint16_t> ws) {
        for (uint16_t w : ws) { rom[o++] = uint8_t(w >> 8); rom[o++] = uint8_t(w); }
    };
    put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
    put(0x30, {
        0x2E7C, 0x001F, 0xF000,                 // E00030 MOVEA.L #$1FF000,A7
        0x203C, 0x0000, 0x1100,                 // E00036 MOVE.L #$1100,D0
        0x4E7B, 0x0002,                         // E0003C MOVEC D0,CACR (ED + DBE)
        0x2839, 0x0000, 0x0810,                 // E00040 MOVE.L $810,D4 (ST-RAM, ligne 1)
        0x2A39, 0x0100, 0x0000,                 // E00046 MOVE.L $1000000,D5 (TT-RAM, ligne 0)
        0x4E71,                                 // E0004C NOP (l'hôte réécrit $814 et $1000004)
        0x2C39, 0x0000, 0x0814,                 // E0004E MOVE.L $814,D6
        0x2E39, 0x0100, 0x0004,                 // E00054 MOVE.L $1000004,D7
        0x23C6, 0x0000, 0x0900,                 // E0005A MOVE.L D6,$900
        0x23C7, 0x0000, 0x0904,                 // E00060 MOVE.L D7,$904
        0x60FE,                                 // E00066 BRA.S *
    });
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = rom; tt.bus.romBase = 0xE00000;
    check(tt.setTtRamSize(4u << 20), "TT-RAM can be installed", 0);
    tt.freezeHostClocks();
    tt.reset();
    tt.bus.write32(0x814, 0x11111111u);
    tt.bus.write32(0x1000004, 0x22222222u);
    tt.cpu.setBreakpoint(0xE0004C);
    for (int i = 0; i < 40 && !tt.cpu.breakpointHit(); ++i) tt.cpu.run(100);
    check(tt.cpu.breakpointHit(), "program reaches the host write point", 0);
    tt.cpu.clearAllBreakpoints();
    tt.cpu.clearBreakpointHit();
    tt.bus.write32(0x814, 0x33333333u);          // derrière le dos du CPU, comme un DMA
    tt.bus.write32(0x1000004, 0x44444444u);
    tt.cpu.run(2000);
    check(tt.bus.read32(0x900) == 0x33333333u, "ST-RAM miss loads a single entry (no CBACK)",
          tt.bus.read32(0x900));
    check(tt.bus.read32(0x904) == 0x22222222u, "TT-RAM miss fills the line in a burst",
          tt.bus.read32(0x904));
    return failures;
}
