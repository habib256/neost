// Cycles de bus du 68030 sur Falcon et TT (Cpu68k.cpp, NeostMoira::bus030Cycle).
// Moira compte la table du MC68030 UM § 11.6, où chaque cycle de bus dure deux horloges
// sur un port de 32 bits ; l'adaptateur ajoute la durée réelle de chaque cycle physique.
// Le banc compare deux instructions de même longueur, caches coupés (CACR nul au reset),
// programme en ROM : seul le cycle de données diffère.
// Falcon : port de 16 bits, cycle asynchrone de 4 horloges à 16 MHz ([B] Service Guide
//   § 2.1.4), 4 aussi à 8 MHz ([A], Atari-Forum p484120). Un mot long y fait deux cycles, un mot un seul.
// TT : la ST-RAM attend son créneau de 250 ns ([B] manuel TT § II.4), la TT-RAM non.
#include "core/Machine.hpp"
#include "core/Overlap030.hpp"
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {
int g_fail = 0;
void expect(bool ok, const char* label, long long got) {
    if (!ok) { ++g_fail; std::fprintf(stderr, "[bus030] FAIL: %s (got %lld)\n", label, got); }
}
std::vector<uint8_t> romWith(std::initializer_list<uint16_t> prog) {
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x0000); word(0x8000); word(0x00E0); word(0x0030);   // SSP = $8000, PC = $E00030
    while (at < 0x30) word(0);
    for (uint16_t v : prog) word(v);
    return rom;
}
// Durées (cycles de l'ordonnanceur, 8 MHz) des `n` instructions suivantes.
std::vector<int64_t> stepTimes(Machine& m, int n) {
    std::vector<int64_t> d;
    for (int i = 0; i < n; ++i) {
        const int64_t t = m.sched.now();
        m.stepInstruction();
        d.push_back(m.sched.now() - t);
    }
    return d;
}

void testFalcon() {
    // TST.W (A0) puis TST.L (A0), ST-RAM puis ROM. NOP intercalés pour que chaque instruction
    // mesurée commence un mot long de code (même coût de prélecture). TST (An) vaut 5 horloges
    // au tableau, et Moira garde l'horloge impaire pour l'instruction suivante
    // (syncCyclePenalty) : chaque mesure porte donc sur deux exécutions, NOP compris.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x41F8, 0x1000,                     // E00034 lea $1000.w,a0
        0x43F9, 0x00E0, 0x0100,             // E00038 lea $E00100,a1
        0x4E71,                             // E0003E nop
        0x4A50, 0x4E71, 0x4A50, 0x4E71,     // E00040 tst.w (a0) ; nop, deux fois
        0x4A90, 0x4E71, 0x4A90, 0x4E71,     // tst.l (a0) ; nop, deux fois
        0x4A51, 0x4E71, 0x4A51, 0x4E71,     // tst.w (a1) ; nop, deux fois
        0x4A91, 0x4E71, 0x4A91, 0x4E71,     // tst.l (a1) ; nop, deux fois
        0x11FC, 0x0021, 0x8007,             // move.b #$21,$ffff8007.w (16 MHz)
        0x4E71,                             // nop
        0x4A50, 0x4E71, 0x4A50, 0x4E71,
        0x4A90, 0x4E71, 0x4A90, 0x4E71,
        0x4A51, 0x4E71, 0x4A51, 0x4E71,
        0x4A91, 0x4E71, 0x4A91, 0x4E71,
        0x60FE,                             // bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 4);
    const auto four = [](const std::vector<int64_t>& d, int i) { return d[i] + d[i + 1] + d[i + 2] + d[i + 3]; };
    const auto slow = stepTimes(m, 16);
    expect((m.bus.falconBusControl() & 1) == 0, "Falcon : 8 MHz au reset", m.bus.falconBusControl());
    // 8 MHz : un cycle de 4 horloges = 4 cycles d'ordonnanceur. Le second mot d'un mot long
    // coûte 3 de plus que le mot seul (la table n'en compte qu'un).
    expect(four(slow, 4) - four(slow, 0) == 8, "Falcon 8 MHz : 2 x (TST.L (A0) - TST.W (A0)) en ST-RAM = 8", four(slow, 4) - four(slow, 0));
    expect(four(slow, 12) - four(slow, 8) == 8, "Falcon 8 MHz : 2 x (TST.L (A1) - TST.W (A1)) en ROM = 8", four(slow, 12) - four(slow, 8));
    stepTimes(m, 2);
    expect((m.bus.falconBusControl() & 1) == 1, "Falcon : 16 MHz après $FF8007", m.bus.falconBusControl());
    const auto fast = stepTimes(m, 16);    // 16 MHz, 2 horloges par cycle d'ordonnanceur : le second mot coûte 4 horloges en ST-RAM, 5 en
    // ROM (une attente d'origine, cf. Cpu68k.cpp, bus030Clocks).
    expect(four(fast, 4) - four(fast, 0) == 4, "Falcon 16 MHz : 2 x (TST.L (A0) - TST.W (A0)) en ST-RAM = 8 horloges", four(fast, 4) - four(fast, 0));
    expect(four(fast, 12) - four(fast, 8) == 5, "Falcon 16 MHz : 2 x (TST.L (A1) - TST.W (A1)) en ROM = 10 horloges", four(fast, 12) - four(fast, 8));
}

void testTt() {
    // TST.L (d,A0) en ST-RAM contre TST.L (d,A1) en TT-RAM, quatre lignes de 16 octets chacun :
    // une adresse déjà lue sortirait des verrous de 64 bits du MCU, sans attendre de créneau.
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x41F8, 0x1000,                     // E00034 lea $1000.w,a0
        0x43F9, 0x0100, 0x0000,             // E00038 lea $1000000,a1
        0x4E71,                             // E0003E nop
        0x4AA8, 0x0000, 0x4AA8, 0x0010, 0x4AA8, 0x0020, 0x4AA8, 0x0030,   // E00040
        0x4AA9, 0x0000, 0x4AA9, 0x0010, 0x4AA9, 0x0020, 0x4AA9, 0x0030,   // E00050
        0x60FE,
    });
    tt.bus.romBase = 0xE00000;
    expect(tt.setTtRamSize(4u << 20), "TT : TT-RAM installée", 0);
    tt.freezeHostClocks();
    tt.reset();
    stepTimes(tt, 4);
    const auto d = stepTimes(tt, 8);
    int64_t st = 0, fast = 0;
    for (int i = 0; i < 4; ++i) { st += d[i]; fast += d[4 + i]; }
    // 32 MHz, 4 horloges par cycle d'ordonnanceur. TT-RAM : 8 ou 9 horloges. ST-RAM : attente
    // de la tranche (0 à 7) puis 10 (cf. Cpu68k.cpp, bus030Clocks), soit 1 à 9 horloges de plus
    // par lecture et 1 à 9 cycles pour quatre. Le modèle sans tranche (différence nulle) échoue.
    expect(st - fast >= 1 && st - fast <= 9, "TT : 4 lectures en ST-RAM coûtent 1 à 9 cycles de plus", st - fast);
}
}

void testFalconCacheCase() {
    // Patch NeoST de Moira (extern/moira/NEOST_VENDOR.md, 2026-12-04), caches actifs, second
    // tour d'une boucle : aucun cycle de bus, seule la table compte.
    // [B] MC68030 UM 3e éd. § 11.6.15 : BRA (Bcc pris) 6 horloges, cas cache.
    // [B] UM § 11.4 règle 1c : fea (xxx).W (queue 2) servi par le cache de données, une
    //   horloge de moins. Moira compte TST.W (xxx).W 6 : 5 avec la remise.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x7201,                             // E00044 moveq #1,d1
        0x4A78, 0x1000,                     // E00046 tst.w $1000.w
        0x4A78, 0x1000,                     // E0004A tst.w $1000.w
        0x6002,                             // E0004E bra.b E00052
        0x4E71,                             // E00050 nop (sauté)
        0x51C9, 0xFFF2,                     // E00052 dbf d1,E00046
        0x60FE,                             // E00056 bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 5 + 4);                     // préparation et premier tour (remplissage)
    const auto d = stepTimes(m, 4);
    expect(m.cpu.pc() == 0xE00056, "Falcon caches : sortie de boucle", m.cpu.pc());
    // 16 MHz : 2 horloges par cycle d'ordonnanceur. Sans le patch : 6 + 6 et 10 horloges.
    expect(d[0] + d[1] == 5, "Falcon caches : 2 x TST.W (xxx).W servis par le cache = 10 horloges", d[0] + d[1]);
    expect(d[2] == 3, "Falcon caches : BRA.B = 6 horloges", d[2]);
}

void testFalconOperands() {
    // Deux opérandes consécutifs en mémoire restent deux transferts : chacun a ses deux
    // horloges de table, la suite d'un opérande (second mot d'un mot long sur le port de
    // 16 bits) n'en a aucune. [B] MC68030 UM 3e éd. § 7.2.3, tableau 7-6 (cycles par
    // opérande selon le port) et § 11.6 (deux horloges par lecture dans la table).
    // Falcon 16 MHz, caches coupés, données en ST-RAM (4 horloges par cycle).
    // Le rafraîchissement de la DRAM (core/FalconRam.hpp) allonge au hasard de la phase
    // une instruction sur dix environ : chaque durée est la plus courte de trois exécutions
    // décalées par `warmup` tours d'une boucle placée avant la mesure.
    auto run = [](uint16_t warmup) {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x323C, warmup,                     // E0003A move.w #warmup,d1
        0x51C9, 0xFFFE,                     // E0003E dbf d1,*
        0x41F8, 0x1000, 0x43F8, 0x2000,     // lea $1000.w,a0 ; lea $2000.w,a1
        0x4E71,                             // nop
        0xB148, 0xB148,                     // E0004C cmpm.w (a0)+,(a0)+ (deux fois)
        0xB149, 0xB149,                     // E00050 cmpm.w (a1)+,(a0)+ (deux fois)
        0x4CD0, 0x0003,                     // E00054 movem.l (a0),d0-d1
        0x4CD0, 0x0007,                     // E00058 movem.l (a0),d0-d2
        0x4C90, 0x0003,                     // E0005C movem.w (a0),d0-d1
        0x4C90, 0x0007,                     // E00060 movem.w (a0),d0-d2
        0x60FE,                             // E00064 bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 3 + warmup + 1 + 3);
    const auto times = stepTimes(m, 8);
    expect(m.cpu.pc() == 0xE00064, "Falcon opérandes : fin du programme", m.cpu.pc());
    return times;
    };
    auto d = run(0);
    for (uint16_t warmup : {uint16_t(3), uint16_t(7)}) {
        const auto other = run(warmup);
        for (std::size_t i = 0; i < d.size(); ++i) d[i] = std::min(d[i], other[i]);
    }
    // 16 MHz : 2 horloges par cycle d'ordonnanceur ; CMPM compte un nombre impair
    // d'horloges, d'où les paires. Avant le 2026-12-05, le second opérande de
    // CMPM (A0)+,(A0)+ passait pour la suite du premier : 2 horloges de plus chacun.
    expect(d[0] + d[1] == d[2] + d[3], "Falcon : 2 x CMPM.W (A0)+,(A0)+ = 2 x CMPM.W (A1)+,(A0)+",
           d[0] + d[1] - d[2] - d[3]);
    // [B] MC68030 UM 3e éd. § 11.6.7, p. 11-39, MOVEM EA,RL : 8 + 4n, deux attentes au plus par
    // registre absorbées par le calcul interne. Un registre de plus coûte donc ses seuls cycles
    // de bus : deux de 4 horloges en .L, un en .W (10 et 6 avant le 2026-12-26).
    expect(d[5] - d[4] == 4, "Falcon : MOVEM.L, un registre de plus = 8 horloges", d[5] - d[4]);
    expect(d[7] - d[6] == 2, "Falcon : MOVEM.W, un registre de plus = 4 horloges", d[7] - d[6]);
}

void testFalconVidelBus() {
    // [A] redpixel, Falcon030 à 16 MHz, Atari-Forum p484031 et p484047, captures 4 à 6.
    // Minimum de quatre CPUCLK entre AS descendants en lecture comme en écriture.
    // Les adresses ne sont pas sondées. On choisit ici la palette pour exercer le port
    // de 16 bits sans changer le mode vidéo. Un long de plus vaut deux transferts.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // move.b #$21,$ffff8007.w
        0x41F9, 0x00FF, 0x9800,             // lea $ff9800,a0
        0x4CD0, 0x0001, 0x4CD0, 0x0003,     // movem.l (a0),d0 puis d0-d1
        0x48D0, 0x0001, 0x48D0, 0x0003,     // movem.l d0 puis d0-d1,(a0)
        0x60FE
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 3);
    const auto d = stepTimes(m, 4);
    expect(m.cpu.pc() == 0xE00050, "Falcon VIDEL : fin des MOVEM", m.cpu.pc());
    expect(d[1] - d[0] == 4, "Falcon VIDEL : lecture de deux mots en huit horloges", d[1] - d[0]);
    expect(d[3] - d[2] == 4, "Falcon VIDEL : écriture de deux mots en huit horloges", d[3] - d[2]);
}

void testFalconFullFormatCache() {
    // Remise du cache de données sur le calcul d'adresse (patch NeoST de readOp) : une
    // horloge pour une queue de 1 ou 2, rien pour une queue nulle.
    // [B] MC68030 UM 3e éd. § 11.4, règles 1a-1c et 2 ; § 11.6.1 p. 11-26 et 11-27 : queue 2
    //   pour (d8,An,Xn) au format bref, 0 pour tout le format complet, indirections comprises.
    // Cas cache du même tableau, plus 2 pour TST : bref 6 + 2 - 1 ; (B) 6 + 2 ; ([B]) 10 + 2.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x41F8, 0x1000,                     // E00044 lea $1000.w,a0
        0x2088,                             // E00048 move.l a0,(a0) : ($1000) = $1000
        0x7000,                             // E0004A moveq #0,d0
        0x7201,                             // E0004C moveq #1,d1
        0x4A70, 0x0000,                     // E0004E tst.w (0,a0,d0.w)   format bref
        0x4A70, 0x0000,                     // E00052 tst.w (0,a0,d0.w)
        0x4A70, 0x0110,                     // E00056 tst.w (a0,d0.w)     format complet, bd nul
        0x4A70, 0x0110,                     // E0005A tst.w (a0,d0.w)
        0x4A70, 0x0151,                     // E0005E tst.w ([a0])        indirect, index supprimé
        0x4A70, 0x0151,                     // E00062 tst.w ([a0])
        0x6002,                             // E00066 bra.b E0006A
        0x4E71,                             // E00068 nop (sauté)
        0x51C9, 0xFFE2,                     // E0006A dbf d1,E0004E
        0x60FE,                             // E0006E bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 8 + 8);                     // préparation et premier tour (remplissage)
    const auto d = stepTimes(m, 8);
    expect(m.cpu.pc() == 0xE0006E, "Falcon format complet : sortie de boucle", m.cpu.pc());
    expect(d[0] + d[1] == 7, "Falcon caches : 2 x TST.W (d8,A0,D0) bref = 2 x 7 horloges", d[0] + d[1]);
    expect(d[2] + d[3] == 8, "Falcon caches : 2 x TST.W (A0,D0) complet = 2 x 8 horloges, sans remise", d[2] + d[3]);
    expect(d[4] + d[5] == 12, "Falcon caches : 2 x TST.W ([A0]) = 2 x 12 horloges, sans remise", d[4] + d[5]);
}

void testFalconFullFormatWordDisplacement() {
    // [B] MC68030 UM 3e éd. § 11.6.1 p. 11-27, cas cache, plus 2 pour TST : (d16,An,Xn) 6, (d16,B) 8,
    // ([d16,An]) 10, ([d16,B]) 12 avec l'index dans les crochets.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x41F8, 0x1000,                     // E00044 lea $1000.w,a0
        0x2088,                             // E00048 move.l a0,(a0)
        0x7000,                             // E0004A moveq #0,d0
        0x7201,                             // E0004C moveq #1,d1
        0x4A70, 0x0120, 0x0000,             // E0004E tst.w (0.w,a0,d0.w)
        0x4A70, 0x0120, 0x0000,             // E00054
        0x4A70, 0x01A0, 0x1000,             // E0005A tst.w ($1000.w,za0,d0.w)
        0x4A70, 0x01A0, 0x1000,             // E00060
        0x4A70, 0x0161, 0x0000,             // E00066 tst.w ([0.w,a0])
        0x4A70, 0x0161, 0x0000,             // E0006C
        0x4A70, 0x0121, 0x0000,             // E00072 tst.w ([0.w,a0,d0.w])
        0x4A70, 0x0121, 0x0000,             // E00078
        0x51C9, 0xFFCE,                     // E0007E dbf d1,E0004E
        0x60FE,                             // E00082 bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 8 + 9);
    const auto d = stepTimes(m, 9);
    expect(m.cpu.pc() == 0xE00082, "Falcon déplacement .W complet : sortie de boucle", m.cpu.pc());
    expect(d[0] + d[1] == 8, "Falcon caches : 2 x TST.W (d16,A0,D0) complet = 2 x 8 horloges", d[0] + d[1]);
    expect(d[2] + d[3] == 10, "Falcon caches : 2 x TST.W (d16,B) = 2 x 10 horloges", d[2] + d[3]);
    expect(d[4] + d[5] == 12, "Falcon caches : 2 x TST.W ([d16,A0]) = 2 x 12 horloges", d[4] + d[5]);
    expect(d[6] + d[7] == 14, "Falcon caches : 2 x TST.W ([d16,A0,D0]) = 2 x 14 horloges", d[6] + d[7]);
}

void testFalconFieaCache() {
    // Remise du cache de données selon la forme fiea (patch NeoST de readOp, fieaImm) :
    // [B] MC68030 UM 3e éd. § 11.6.2 p. 11-28 (colonnes Head/Tail) : #.W,(An) queue 1,
    //   #.L,(An) queue 0, #.W,(d16,An) queue 0 ; § 11.6.1 p. 11-26 : fea (d16,An) queue 2.
    //   § 11.4 règles 1a-1c : une horloge de moins pour une queue de 1 ou 2, rien pour 0.
    // CMPI #,<ea> prend le temps fiea (§ 11.6.9, renvoi « ** »). fiea compte #.W,(An) 3 et
    // #.L,(An) 4 : avec la remise, deux horloges séparent CMPI.W et CMPI.L #,(An).
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x41F8, 0x1000,                     // E00044 lea $1000.w,a0
        0x7201,                             // E00048 moveq #1,d1
        0x0C50, 0x0000,                     // E0004A cmpi.w #0,(a0)        fiea queue 1
        0x0C50, 0x0000,                     // E0004E cmpi.w #0,(a0)
        0x0C90, 0x0000, 0x0000,             // E00052 cmpi.l #0,(a0)        fiea queue 0
        0x0C90, 0x0000, 0x0000,             // E00058 cmpi.l #0,(a0)
        0x0C68, 0x0000, 0x0004,             // E0005E cmpi.w #0,(4,a0)      fiea queue 0
        0x0C68, 0x0000, 0x0004,             // E00064 cmpi.w #0,(4,a0)
        0x4A68, 0x0004,                     // E0006A tst.w (4,a0)          fea queue 2
        0x4A68, 0x0004,                     // E0006E tst.w (4,a0)
        0x6002,                             // E00072 bra.b E00076
        0x4E71,                             // E00074 nop (sauté)
        0x51C9, 0xFFD2,                     // E00076 dbf d1,E0004A
        0x60FE,                             // E0007A bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 6 + 10);                    // préparation et premier tour (remplissage)
    const auto d = stepTimes(m, 8);
    expect(m.cpu.pc() == 0xE00072, "Falcon fiea : second tour mesuré", m.cpu.pc());
    // 16 MHz : 2 horloges par cycle d'ordonnanceur. Avant le 2026-12-05 (fea et fiea
    // confondus) : les deux paires de CMPI (An) égales, CMPI.W (4,A0) remis (12 horloges).
    expect(d[2] + d[3] - (d[0] + d[1]) == 2,
           "Falcon caches : 2 x CMPI.L #,(A0) = 2 x CMPI.W #,(A0) + 4 horloges (queue 0, sans remise)",
           d[2] + d[3] - (d[0] + d[1]));
    expect(d[4] + d[5] == 6, "Falcon caches : 2 x CMPI.W #,(4,A0) = 12 horloges, sans remise (queue fiea 0)", d[4] + d[5]);
    expect(d[6] + d[7] == 5, "Falcon caches : 2 x TST.W (4,A0) = 10 horloges, remis (queue fea 2)", d[6] + d[7]);
}

void testFalconPcRelativeDataCache() {
    // [B] MC68030 UM 3e éd. § 6.1.2, p. 6-6 : le cache de données garde les opérandes relatifs au PC, et son
    // étiquette porte FC0, FC1 et FC2. Une donnée lue par le PC (FC 6) et la même adresse lue par An (FC 5)
    // sont donc deux entrées : une écriture en FC 5 laisse périmée celle de FC 6, et la lecture en FC 5 qui
    // suit rate, puis remplace l'étiquette. L'interruption d'Enraged (Avena) recharge ainsi son compteur.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x203C, 0x0000, 0x0101,             // E00034 move.l #$0101,d0 (EI + ED, sans WA)
        0x4E7B, 0x0002,                     // E0003A movec d0,cacr
        0x31FC, 0x1111, 0x1000,             // E0003E move.w #$1111,$1000.w
        0x207C, 0xFF20, 0x0FB4,             // E00044 movea.l #$1000-$E0004C,a0
        0x343B, 0x8800,                     // E0004A move.w (0,pc,a0.l),d2   FC 6 : raté, $1111 en cache
        0x31FC, 0x2222, 0x1000,             // E0004E move.w #$2222,$1000.w   FC 5 : l'entrée FC 6 ne bouge pas
        0x363B, 0x88F6,                     // E00054 move.w (-10,pc,a0.l),d3 FC 6 : servi, $1111
        0x3838, 0x1000,                     // E00058 move.w $1000.w,d4       FC 5 : raté, mémoire
        0x60FE,                             // E0005C bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 10);
    expect(m.cpu.pc() == 0xE0005C, "Falcon cache D, relatif au PC : fin du programme", m.cpu.pc());
    expect((m.cpu.reg(2) & 0xFFFF) == 0x1111, "Falcon cache D : première lecture par le PC", m.cpu.reg(2));
    expect((m.cpu.reg(3) & 0xFFFF) == 0x1111, "Falcon cache D : (d8,PC,Xn) servi par son entrée FC 6, pas mise à jour en FC 5",
           m.cpu.reg(3));
    expect((m.cpu.reg(4) & 0xFFFF) == 0x2222, "Falcon cache D : la même adresse en FC 5 rate l'entrée FC 6", m.cpu.reg(4));
}

void testTtMovepStRam() {
    // Même phase initiale et même flux de mots d'instructions en ROM.
    // Deux octets de plus. En écriture : deux créneaux ST-RAM de 16 horloges, dont les
    // quatre horloges de table en plus (14 contre 10) font partie. En lecture, l'octet de
    // $1004 suit le mot long $1000 et sort des verrous de 64 bits en 4 horloges ([B] Atari,
    // « TT MCU », 4133.TXT ; durée [F], cf. Cpu68k.cpp, bus030Clocks) : 4 + 16 - 4 = 16.
    // Le registre de destination et le déplacement sont identiques.
    auto duration = [](uint16_t opcode) {
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        tt.bus.rom = romWith({
            0x46FC, 0x2700,                 // move #$2700,sr
            0x41F8, 0x1000,                 // lea $1000.w,a0
            opcode, 0,                      // movep.w/l en ST-RAM
            0x60FE
        });
        tt.bus.romBase = 0xE00000;
        tt.freezeHostClocks();
        tt.reset();
        stepTimes(tt, 2);
        return stepTimes(tt, 1)[0];
    };
    const auto read = duration(0x0148) - duration(0x0108);
    const auto write = duration(0x01C8) - duration(0x0188);
    expect(read == 4, "TT : deux lectures MOVEP de plus en 16 horloges, une des verrous", read);
    expect(write == 8, "TT : deux écritures MOVEP de plus en 32 horloges", write);
}

void testTtSubroutineStack() {
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = romWith({
        0x46FC, 0x2700, 0x7001, 0x4E7B, 0x0002, // cache I seul
        0x4FF9, 0x0100, 0x1000,                 // pile alignée en TT-RAM
        0x41F9, 0x00E0, 0x005C,                 // lea retour,a0
        0x4E90, 0x4E90, 0x4E90, 0x4E90,         // quatre jsr (a0)
        0x610C, 0x610A, 0x6108, 0x6106,         // quatre bsr.s retour
        0x60EE, 0x4E71, 0x4E71, 0x4E75          // boucle ; retour: rts
    });
    tt.bus.romBase = 0xE00000;
    tt.setTtRamSize(4u << 20);
    tt.freezeHostClocks();
    tt.reset();
    stepTimes(tt, 5 + 17);
    for (const char* label : {"TT : quatre JSR (A0) et RTS", "TT : quatre BSR et RTS"}) {
        const auto start = tt.sched.now();
        stepTimes(tt, 8);
        // Code en cache, un cycle de 8 horloges par accès à la pile en TT-RAM ([F] ajusté sur
        // [A] rapporté, GEMBench 6 « ALT RAM », cf. Cpu68k.cpp), dont deux dans la table.
        // Quatre paires de (6+6) + (9+6) horloges, moins l'horloge de tête du RTS, prise sur l'attente de
        // l'empilement ([B] § 11.6.16) : 4 x 26 horloges, soit 26 cycles à 8 MHz.
        const auto elapsed = tt.sched.now() - start;
        expect(elapsed == 26, label, elapsed);
    }
}

void testTtCompareDisplacement() {
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = romWith({
        0x46FC, 0x2700,                     // move #$2700,sr
        0x203C, 0, 0x0101, 0x4E7B, 0x0002,   // caches I et D actifs
        0x41F8, 0x1000,                     // lea $1000.w,a0
        0xB068, 2, 0xB068, 2,               // deux cmp.w (2,a0),d0
        0xB0E8, 2, 0xB0E8, 2,               // deux cmpa.w (2,a0),a0
        0x60EE                              // bra.s au premier cmp
    });
    tt.bus.romBase = 0xE00000;
    tt.freezeHostClocks();
    tt.reset();
    stepTimes(tt, 4 + 5);
    const auto d = stepTimes(tt, 4);
    // Cache chaud : fea (d16,An) = 4 - 1, plus 2 pour CMP, 4 pour CMPA.
    // 2 × (5 + 7) = 24 horloges, soit 6 cycles d'ordonnanceur.
    const auto elapsed = d[0] + d[1] + d[2] + d[3];
    expect(elapsed == 6, "TT : CMP et CMPA avec déplacement, 24 horloges en cache", elapsed);
}

void testTtImmediateRegister() {
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    tt.bus.rom = romWith({
        0x46FC, 0x2700,                     // move #$2700,sr
        0x7001, 0x4E7B, 0x0002,             // cache d'instructions actif
        0x0600, 0x0001,                     // addi.b #1,d0
        0x0240, 0x00FF,                     // andi.w #$ff,d0
        0x0C80, 0, 1,                       // cmpi.l #1,d0
        0x0A80, 0, 1,                       // eori.l #1,d0
        0x60EA                              // bra.s au premier immédiat
    });
    tt.bus.romBase = 0xE00000;
    tt.freezeHostClocks();
    tt.reset();
    stepTimes(tt, 3 + 5);
    expect(tt.cpu.pc() == 0xE0003A, "TT : boucle immédiate en cache", tt.cpu.pc());
    const auto d = stepTimes(tt, 4);
    // Le TT exécute quatre horloges par cycle de l'ordonnanceur.
    expect(d[0] == 1 && d[1] == 1, "TT : immédiats B et W vers Dn en 4 horloges", d[0] + d[1]);
    expect(d[2] + d[3] == 3, "TT : deux immédiats L vers Dn en 12 horloges", d[2] + d[3]);
}

void testFalconMoveCache() {
    // MOVE au tableau du MC68030 (patch NeoST, Moira::moveCache030, 2026-12-10) :
    // [B] MC68030 UM 3e éd. § 11.6.1 p. 11-26 (fea (An) 3, (d16,An) 4) et § 11.6.6 p. 11-37
    //   (MOVE EA,Dn 2) ; § 11.4 règle 1 : une horloge de moins quand l'opérande vient du cache
    //   de données et que la queue fea vaut 1 ou 2. Attendu : move.w (a0),d2 4 horloges,
    //   move.w (4,a0),d2 5, move.l (a0),d3 4. La colonne 68020 de Moira donnait 5, 6 et 5.
    // [A] NemBench 2.1 (« 16bit read (100% hit) », boucle de move.w (a0),Dn) : ~3,9 horloges
    //   par lecture sur le Falcon de série de Xerus (atari-forum p=212022).
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x41F8, 0x1000,                     // E00044 lea $1000.w,a0
        0x7201,                             // E00048 moveq #1,d1
        0x3410,                             // E0004A move.w (a0),d2      fea (An) 3 + 2 − 1
        0x3410,                             // E0004C move.w (a0),d2
        0x3428, 0x0004,                     // E0004E move.w (4,a0),d2    fea (d16,An) 4 + 2 − 1
        0x3428, 0x0004,                     // E00052 move.w (4,a0),d2
        0x2610,                             // E00056 move.l (a0),d3      3 + 2 − 1
        0x2610,                             // E00058 move.l (a0),d3
        0x6002,                             // E0005A bra.b E0005E
        0x4E71,                             // E0005C nop (sauté)
        0x51C9, 0xFFEA,                     // E0005E dbf d1,E0004A
        0x60FE,                             // E00062 bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 6 + 8);                     // préparation et premier tour (remplissage)
    const auto d = stepTimes(m, 6);
    expect(m.cpu.pc() == 0xE0005A, "Falcon MOVE : second tour mesuré", m.cpu.pc());
    // 16 MHz : 2 horloges par cycle d'ordonnanceur.
    expect(d[0] + d[1] == 4, "Falcon caches : 2 x MOVE.W (A0),D2 = 8 horloges (tableau 68030)", d[0] + d[1]);
    expect(d[2] + d[3] == 5, "Falcon caches : 2 x MOVE.W (4,A0),D2 = 10 horloges (tableau 68030)", d[2] + d[3]);
    expect(d[4] + d[5] == 4, "Falcon caches : 2 x MOVE.L (A0),D3 = 8 horloges (tableau 68030)", d[4] + d[5]);
}

void testFalconBriefAfterFull() {
    // [B] MC68030 UM 3e éd. § 11.6.3 p. 11-31, cea cas cache : (d8,An,Xn) 4, (d16,An,Xn) 6, plus 2 pour LEA.
    // Un format complet ne renchérit pas le format bref qui le suit.
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // E00030 move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
        0x203C, 0x0000, 0x0101,             // E0003A move.l #$0101,d0 (EI + ED)
        0x4E7B, 0x0002,                     // E00040 movec d0,cacr
        0x41F8, 0x1000,                     // E00044 lea $1000.w,a0
        0x7000,                             // E00048 moveq #0,d0
        0x7201,                             // E0004A moveq #1,d1
        0x43F0, 0x0120, 0x0000,             // E0004C lea (0.w,a0,d0.w),a1
        0x43F0, 0x0120, 0x0000,             // E00052
        0x43F0, 0x0000,                     // E00058 lea (0,a0,d0.w),a1
        0x43F0, 0x0000,                     // E0005C
        0x51C9, 0xFFEA,                     // E00060 dbf d1,E0004C
        0x60FE,                             // E00064 bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 7 + 5);
    const auto d = stepTimes(m, 5);
    expect(m.cpu.pc() == 0xE00064, "Falcon LEA bref après complet : sortie de boucle", m.cpu.pc());
    expect(d[0] + d[1] == 8, "Falcon caches : 2 x LEA (d16,A0,D0) complet = 2 x 8 horloges", d[0] + d[1]);
    expect(d[2] + d[3] == 6, "Falcon caches : 2 x LEA (d8,A0,D0) bref = 2 x 6 horloges", d[2] + d[3]);
}

// Autres familles au tableau du MC68030 (patch NeoST du 2026-12-27, 23 gestionnaires).
// [B] MC68030 UM 3e éd. § 11.6.1 à 11.6.3 (fea, fiea, cea), 11.6.8, 11.6.9, 11.6.11 à 11.6.13 et
// 11.6.16 ; § 11.4 règle 1 : une horloge de moins pour un opérande lu dans le cache de données
// quand la queue du tableau n'est pas nulle. Les écritures se jugent par rapport à
// MOVE.W D0,(A1), 3 horloges au tableau, qui fait le même cycle de bus.
void testFalconFamilies() {
    struct Case { std::vector<uint16_t> op; int clocks; const char* name; };
    const std::vector<Case> cases = {
        {{0xD450},         4, "ADD.W (A0),D2"},        // 3 + 2 - 1
        {{0xD4D0},         6, "ADDA.W (A0),A2"},       // 3 + 4 - 1
        {{0xC690},         4, "AND.L (A0),D3"},        // 3 + 2 - 1
        {{0x4A68, 4},      5, "TST.W (4,A0)"},         // 4 + 2 - 1
        {{0x0C50, 1},      4, "CMPI.W #1,(A0)"},       // fiea 3 + 2 - 1
        {{0x0810, 0},      6, "BTST #0,(A0)"},         // fiea 3 + 4 - 1
        {{0x47E8, 4},      4, "LEA (4,A0),A3"},        // cea 2 + 2
        {{0x01C4},         6, "BSET D0,D4"},
        {{0xB450},         4, "CMP.W (A0),D2"},        // 3 + 2 - 1
        {{0xE1AD},         6, "LSL.L D0,D5"},          // compte 1 : la durée ne suit pas le compte
        {{0xEDAD},         6, "LSL.L D6,D5"},          // compte 20
        {{0xEC65},         10, "ASR.W D6,D5"},         // compte 20 > 16 bits
        {{0xE70D},         4, "LSL.B #3,D5"},
        {{0xE79D},         6, "ROL.L #3,D5"},
        {{0xC94D},         4, "EXG A4,A5"},
        {{0xC4C1},         27, "MULU.W D1,D2"},        // [F] 26 mesuré, 28 au plus
        {{0x88C6},         44, "DIVU.W D6,D4"},        // diviseur 20 : D1 compte la boucle et finit à 0
        {{0x4C06, 0x2002}, 46, "MULU.L D6,D2"},        // fiea 2 + 44
        {{0x4C46, 0x2002}, 80, "DIVU.L D6,D2"},        // fiea 2 + 78
        {{0x4C46, 0x2802}, 92, "DIVS.L D6,D2"},        // fiea 2 + 90
        {{0xE8C0, 8},      8, "BFTST D0{0:8}"},        // § 11.6.14
        {{0xEDC0, 0x3008}, 20, "BFFFO D0{0:8},D3"},
        {{0xE8D0, 8},      12, "BFTST (A0){0:8}"},     // ciea 2 + 10
        {{0xE9D0, 0x3008}, 14, "BFEXTU (A0){0:8},D3"}, // ciea 2 + 12
        {{0xE8D0, 0x0100}, 16, "BFTST (A0){4:32}"},    // ciea 2 + 14, cinq octets
        {{0x4386},         8, "CHK.W D6,D1"},          // sans exception
        {{0x02D0, 0},      22, "CMP2.W (A0),D0"},      // fiea 3 + 20 - 1
        {{0x3280},         0, "MOVE.W D0,(A1)"},       // témoin des écritures
        {{0x4251},         2, "CLR.W (A1)"},           // cea 2 + 3, contre 3
        {{0xD151},         2, "ADD.W D0,(A1)"},        // 3 + 3 - 1, contre 3
        {{0x4451},         2, "NEG.W (A1)"},
        {{0x5251},         2, "ADDQ.W #1,(A1)"},
        {{0x0651, 1},      2, "ADDI.W #1,(A1)"},       // fiea 3 + 3 - 1, contre 3
        {{0x50D1},         4, "ST (A1)"},              // cea 2 + 5, contre 3
        {{0xE0D1},         3, "ASR.W (A1)"},           // 3 + 4 - 1, contre 3
    };
    std::vector<uint16_t> prog = {
        0x46FC, 0x2700,                     // move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // Falcon 16 MHz
        0x7201, 0x4E71,                     // moveq #1,d1 ; décalage du départ, voir plus bas
        0x203C, 0x0000, 0x0101,             // caches d'instructions et de données
        0x4E7B, 0x0002,
        0x41F8, 0x1000, 0x43F8, 0x1040,     // lea $1000.w,a0 ; lea $1040.w,a1
        0x7C14, 0x7201,                     // moveq #20,d6 ; moveq #1,d1
    };
    const std::size_t loop = prog.size();
    // Chaque instruction deux fois (16 MHz = 2 horloges par cycle). Un NOP suit chaque écriture : sa tête nulle
    // écarte le recouvrement ([B] § 11.6.16), que testFalconOverlap juge à part.
    const std::size_t writes = std::size_t(std::find_if(cases.begin(), cases.end(), [](const Case& c) { return !c.clocks; }) - cases.begin());
    const auto steps = [&](std::size_t i) { return i < writes ? 2 : 4; };
    int perLap = 0;
    for (std::size_t i = 0; i < cases.size(); ++i) {
        perLap += steps(i);
        for (int k = 0; k < 2; ++k) {
            prog.insert(prog.end(), cases[i].op.begin(), cases[i].op.end());
            if (i >= writes) prog.push_back(0x4E71);
        }
    }
    prog.push_back(0x51C9);                 // dbf d1,boucle
    prog.push_back(uint16_t(-int((prog.size() - loop) * 2)));
    prog.push_back(0x60FE);

    auto run = [&](uint16_t shift) {
        prog[6] = shift;
        Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
        m.bus.rom = romWith({});
        for (std::size_t i = 0; i < prog.size(); ++i) {
            m.bus.rom[0x30 + 2 * i] = uint8_t(prog[i] >> 8);
            m.bus.rom[0x31 + 2 * i] = uint8_t(prog[i]);
        }
        m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
        stepTimes(m, 10 + perLap + 1);           // préparation, premier tour, dbf
        return stepTimes(m, perLap);
    };
    // Le rafraîchissement de la ST-RAM (une demande toutes les 192 horloges) allonge quelques accès : chaque
    // instruction garde le plus court de quatre départs décalés.
    std::vector<int64_t> best(cases.size(), INT64_MAX);
    for (const uint16_t shift : {uint16_t(0x4E71), uint16_t(0xC1C1), uint16_t(0x81C1), uint16_t(0xE3A8)}) {
        const auto d = run(shift);
        for (std::size_t i = 0, at = 0; i < cases.size(); ++i) {
            int64_t sum = 0;
            for (int k = 0; k < steps(i); ++k) sum += d[at++];
            best[i] = std::min(best[i], sum);
        }
    }
    int64_t witness = 0;
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const int64_t pair = best[i];   // cycles pour deux = horloges pour une
        if (cases[i].clocks == 0) { witness = pair; continue; }
        const std::string label = std::string("Falcon caches, tableau 68030 : ") + cases[i].name;
        expect(pair - witness == cases[i].clocks, label.c_str(), pair - witness);
    }
}

// CAS, CAS2, MOVES et les exceptions de CHK et CHK2, seuls dans leur boucle : ils modifient registres, mémoire ou pile.
// [B] MC68030UM § 11.6.7 et 11.6.16, colonne « cache ».
void testFalconCasMovesChk() {
    // Deux passages à 16 MHz, mesurés en cycles de bus à 8 MHz, donnent les horloges d'une instruction.
    auto measure = [](const std::vector<uint16_t>& op) {
        int64_t best = INT64_MAX;
        for (const uint16_t shift : {uint16_t(0x4E71), uint16_t(0xC1C1), uint16_t(0x81C1), uint16_t(0xE3A8)}) {
            std::vector<uint16_t> prog = {
                0x46FC, 0x2700, 0x11FC, 0x0021, 0x8007,             // Falcon 16 MHz
                0x7201, shift,
                0x203C, 0x0000, 0x0101, 0x4E7B, 0x0002,             // caches d'instructions et de données
                0x7005, 0x4E7B, 0x0000, 0x4E7B, 0x0001,             // SFC = DFC = 5
                0x41F8, 0x1000, 0x4290,                             // lea $1000.w,a0 ; clr.l (a0)
                0x43F8, 0x1002, 0x7800,                             // second mot de CAS2 à $1002, d4=0
                0x21FC, 0x00E0, 0x0100, 0x0018,                     // vecteur CHK : rte en $E00100
                0x7600, 0x7A07, 0x7C14, 0x7215, 0x7E03,             // d3=0, d5=7, d6=20, d1=21 ; quatre tours
            };
            const std::size_t loop = prog.size();
            prog.push_back(0x7005);                                 // d0=5 : le premier CAS trouve toujours 0
            for (int k = 0; k < 2; ++k) {
                prog.insert(prog.end(), op.begin(), op.end());
                prog.push_back(0x4E71);
                if (!k) prog.push_back(0x7005);
            }
            prog.push_back(0x51CF);
            prog.push_back(uint16_t(-int((prog.size() - loop) * 2)));
            prog.push_back(0x60FE);
            Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
            m.bus.rom = romWith({});
            for (std::size_t i = 0; i < prog.size(); ++i) {
                m.bus.rom[0x30 + 2 * i] = uint8_t(prog[i] >> 8);
                m.bus.rom[0x31 + 2 * i] = uint8_t(prog[i]);
            }
            m.bus.rom[0x100] = 0x4E; m.bus.rom[0x101] = 0x73;       // rte
            m.bus.romBase = 0xE00000;
            m.freezeHostClocks();
            m.reset();
            const uint32_t size = uint32_t(2 * op.size());
            const uint32_t first = 0xE00030 + uint32_t(2 * (loop + 1)), second = first + size + 4;
            int64_t sum = 0;
            for (int guard = 0; guard < 120 && m.cpu.pc() != second + size + 2; ++guard) m.stepInstruction();   // un tour à blanc
            expect(m.cpu.pc() == second + size + 2, "Falcon : tour de chauffe terminé", m.cpu.pc());
            for (int i = 0; i < 40; ++i) {
                const uint32_t pc = m.cpu.pc();
                const int64_t t = m.sched.now();
                m.stepInstruction();
                if (pc == first) sum = 0;
                if (pc == first || pc == second || pc == first + size || pc == second + size) sum += m.sched.now() - t;
                if (pc == second + size) best = std::min(best, sum);
            }
        }
        return best - 2;                                            // NOP : deux horloges
    };
    // Attente d'un accès à la ST-RAM, que le tableau compte sans attente : MOVE.W D1,(A0) y vaut 3.
    const int64_t wait = measure({0x3081}) - 3;
    expect(wait == 2, "Falcon : attente d'une écriture en ST-RAM", wait);
    struct Case { std::vector<uint16_t> op; int clocks, accesses; const char* name; };
    for (const Case& c : std::vector<Case>{
             {{0x0CD0, 0x0080}, 13, 1, "CAS.W D0,D2,(A0), différent"},   // lecture verrouillée, hors du cache
             {{0x0CD0, 0x00C3}, 15, 2, "CAS.W D3,D3,(A0), égal"},
             {{0x0CFC, 0x80C0, 0x9104}, 24, 2, "CAS2.W D0:D4,D3:D4,(A0):(A1), différent"},
             {{0x0CFC, 0x80C3, 0x9104}, 24, 4, "CAS2.W D3:D4,D3:D4,(A0):(A1), égal"},
             {{0x02D0, 0x3800}, 20, 0, "CHK2.W (A0),D3, sans exception"}, // fiea 3 + 18 - 1
             {{0x0E50, 0x1000}, 9, 0, "MOVES.W (A0),D1"},
             {{0x0E50, 0x1800}, 7, 1, "MOVES.W D1,(A0)"}}) {
        const std::string label = std::string("Falcon caches, tableau 68030 : ") + c.name;
        const int64_t got = measure(c.op) - c.accesses * wait;
        expect(got == c.clocks, label.c_str(), got);
    }
    // Les deux exceptions empilent la même trame : leur écart ne dépend pas de la mémoire. 28 et 3 + 40 - 1.
    const int64_t chk = measure({0x4386}), chk2 = measure({0x02D0, 0x5800});
    expect(chk2 - chk == 14, "Falcon caches, tableau 68030 : exceptions CHK2.W et CHK.W, écart", chk2 - chk);
    expect(chk >= 28, "Falcon caches, tableau 68030 : exception CHK.W, au moins 28", chk);
}

// DSPBench RX 16 bits : même boucle de MOVE.W port → RAM, sans le coût de DBF.
// En cache d'instructions, 7 + (2 × 3 − 2) + (4 − 2) − 2 = 11 horloges
// par mot hors contention. Une paire entière évite l'arrondi du bus à 8 MHz.
void testFalconDspWordRead() {
    auto run = [](uint16_t shift) {         // une instruction de plus, pour décaler le départ
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // Falcon 16 MHz
        0x7201, shift,                      // moveq #1,d1 ; nop, muls d1,d0 ou divu d1,d0
        0x7001, 0x4E7B, 0x0002,             // cache d'instructions seul
        0x41F8, 0xA206, 0x43F8, 0x2000,     // lea $ffffa206.w,a0 ; lea $2000.w,a1
        0x7201,                             // deux tours
        0x32D0, 0x32D0,                     // move.w (a0),(a1)+ deux fois
        0x51C9, 0xFFFA, 0x60FE,             // dbf d1,boucle ; bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 9 + 3);
    const auto d = stepTimes(m, 2);
    return d[0] + d[1];
    };
    // Le plus court de trois départs décalés : le rafraîchissement tombe sur l'un d'eux au plus.
    const int64_t pair = std::min({run(0x4E71), run(0xC1C1), run(0x81C1)});
    expect(pair == 11, "Falcon 16 MHz : deux mots du DSP vers la RAM en 22 horloges", pair);
}

// [A] Nimbench, cache I actif : 7 et 13 horloges par MOVE.W et MOVE.L.
// [A] DSACK0_stock.jpeg : trois intervalles d'environ 187 ns lors d'une écriture
// longue (docs/BUS_FALCON_MESURES.md). Le test porte sur le coût cumulé.
void testFalconDspWrite(bool longword) {
    const uint16_t address = longword ? 0xA204 : 0xA206;
    const uint16_t move = longword ? 0x2080 : 0x3080;
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700,                     // move #$2700,sr
        0x11FC, 0x0021, 0x8007,             // Falcon 16 MHz
        0x7001, 0x4E7B, 0x0002,             // cache d’instructions seul
        0x41F8, address, 0x7201,            // lea adresse.w,a0 ; moveq #1,d1
        move, move,                         // move.w ou move.l d0,(a0) deux fois
        0x51C9, 0xFFFA, 0x60FE,             // dbf d1,boucle ; bra *
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 6 + 3);
    const auto d = stepTimes(m, 2);
    const int64_t clocks = 2 * (d[0] + d[1]);
    expect(clocks == (longword ? 26 : 14), longword ? "Falcon DSP : deux MOVE.L en 26 horloges"
                                                   : "Falcon DSP : deux MOVE.W en 14 horloges", clocks);
}

// Après le premier tour le code est en cache. Chaque tour lit ensuite les deux
// moitiés d'une nouvelle entrée du cache D. Sauver entre les MOVE doit garder
// le crédit du second mot, y compris si l'on exécute la suite avant de restaurer.
void testFalconDspStreamResume() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700, 0x11FC, 0x0021, 0x8007,
        0x203C, 0, 0x0101, 0x4E7B, 0x0002, // caches I et D actifs
        0x41F8, 0x2000, 0x43F8, 0xA206,
        0x7202, 0x3298, 0x3298,            // deux MOVE.W (A0)+,(A1)
        0x51C9, 0xFFFA, 0x60FE,
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 7 + 3 + 1);
    std::vector<uint8_t> saved;
    expect(m.saveState(saved), "Falcon DSP : sauver entre les deux mots", 0);
    std::vector<uint8_t> oldCpu;
    auto oldWriter = StateArchive::saver(oldCpu);
    m.cpu.serialize(oldWriter, false);
    const auto direct = stepTimes(m, 3);
    expect(m.loadState(saved.data(), saved.size()), "Falcon DSP : restaurer le demi-transfert", 0);
    const auto resumed = stepTimes(m, 3);
    expect(direct == resumed, "Falcon DSP : mêmes dates après la reprise du flux", resumed[0]);
    // Une image CPU v91 n'a pas le mot attendu. Comparer les dates prouve que
    // le point de sauvegarde exerce effectivement le crédit sur une paire.
    expect(m.loadState(saved.data(), saved.size()), "Falcon DSP : recharger le point témoin", 0);
    auto oldReader = StateArchive::loader(oldCpu.data(), oldCpu.size());
    m.cpu.serialize(oldReader, false);
    const auto old = stepTimes(m, 3);
    expect(oldReader.ok() && oldReader.consumed() && old[0] == resumed[0] + 1,
           "Falcon DSP : le second mot gagne deux horloges CPU", old[0] - resumed[0]);
}
// Warum et Autowaschen Verboten envoient des MOVE.W (A0)+,(A1) déroulés, sans poignée de main, à une boucle DSP de
// 26 Tc par mot (P:$25A8). Un flux plus rapide écrase un mot et fige la démo : au moins 13 horloges de 16 MHz par mot.
void testFalconDspStreamRate() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = romWith({
        0x46FC, 0x2700, 0x11FC, 0x0021, 0x8007,
        0x203C, 0, 0x0101, 0x4E7B, 0x0002,     // caches I et D actifs
        0x41F8, 0x2000, 0x43F8, 0xA206, 0x7203,
        0x3298, 0x3298, 0x3298, 0x3298,         // MOVE.W (A0)+,(A1)
        0x3298, 0x3298, 0x3298, 0x3298,
        0x3298, 0x3298, 0x3298, 0x3298,
        0x3298, 0x3298, 0x3298, 0x3298,
        0x51C9, 0xFFDE, 0x60FE,
    });
    m.bus.romBase = 0xE00000;
    m.freezeHostClocks();
    m.reset();
    stepTimes(m, 7 + 17);                      // premier tour : la boucle entre en cache
    const int64_t start = m.cpu.coreClock();
    stepTimes(m, 16);
    const int64_t clocks = m.cpu.coreClock() - start;
    expect(clocks >= 16 * 13, "Falcon DSP : 16 mots en flux, 26 Tc par mot au moins", clocks);
}

// Horloge E des 6850. [B] Falcon : CPUCLKB/8 (schéma rév. L f. 3 et 13), durées tirées des équations lues dans U62, U63 et
// U67 ([C], cf. Cpu68k::addAciaWaitCycles) et refaites ici état par état. [B] TT : 1 MHz (Atari, « TT MCU »).
void testAciaEClock() {
    for (int start = 0; start < 8; ++start) {
        int qa = 0, qb = 0, qc = 0;
        auto tick = [&] {                    // U67, broches 17, 16 et 15
            const int a = (!qb && !qc) || (qb && qc), b = (qa && !qc) || (!qa && qb), c = (qa && qc) || (!qa && qb);
            qa = a; qb = b; qc = c;
        };
        for (int i = 0; i < start; ++i) tick();
        bool p16 = false, z3a = false; int qd = 1, edges = 0;
        for (;; ++edges) {                   // U62, broches 16 et 14, /VPA bas
            p16 = (qa && !qc) || (qb && p16) || (qb && !qc && qd) || p16;
            z3a = !qb && p16 && qc;
            if (z3a) break;
            tick(); qd = 0;
        }
        // Z3A au front n + 1/2, DSACK1 pris au suivant, fin du cycle une horloge et demie après.
        expect(Cpu68k::falconAciaClocks(start) == edges + 3, "Falcon : cycle 6850 selon les équations des GAL",
               Cpu68k::falconAciaClocks(start) * 100 + edges);
    }
    for (int start = 0; start < 32; ++start) {
        const int n = Cpu68k::ttAciaClocks(start);
        expect(n >= 22 && (start + n) % 32 == 0, "TT : le cycle finit sur un front de E", n);
    }
    // Quatre lectures à la suite : une fois calées, chacune dure un nombre entier de périodes de E.
    const auto period = [](MachineType type, std::initializer_list<uint16_t> prog, int skip) {
        Machine m(2u << 20, CpuCore::Moira, type);
        m.bus.rom = romWith(prog);
        m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
        stepTimes(m, skip);
        const auto d = stepTimes(m, 8);
        int64_t sum = 0;
        for (int64_t v : d) sum += v;
        return sum;
    };
    const auto falcon = period(MachineType::Falcon, {0x46FC, 0x2700, 0x41F8, 0xFC00, 0x11FC, 0x0021, 0x8007, 0x4E71,
        0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x60FE}, 8);
    expect(falcon % 4 == 0 && falcon >= 8 * 4 && falcon <= 8 * 12, "Falcon : tst.b $FFFC00 au pas de E (2 MHz)", falcon);
    const auto tt = period(MachineType::Tt, {0x46FC, 0x2700, 0x41F8, 0xFC00, 0x4E71, 0x4E71,
        0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x4A10, 0x60FE}, 8);
    expect(tt % 8 == 0 && tt >= 8 * 8 && tt <= 8 * 16, "TT : tst.b $FFFC00 au pas de E (1 MHz)", tt);
}
// Recouvrement entre instructions ([B] MC68030 UM 3e éd. § 11.3.4, § 11.5 règle 3a, tableaux § 11.6 ; core/Overlap030.hpp).
void testFalconOverlap() {
    using namespace overlap030;
    expect(tail(0x3080) == 1 && tail(0x3100) == 2 && tail(0x3410) == -1, "queues : MOVE D0,(A0) 1, MOVE D0,-(A0) 2, MOVE (A0),D2 aucune", tail(0x3080));
    expect(head(0xD441, 0) == 2 && head(0x4A41, 0) == 0 && head(0x4840, 0) == 4, "têtes : ADD Dn,Dn 2, TST Dn 0, SWAP 4", head(0xD441, 0));
    expect(head(0x6702, 4) == 6 && head(0x6702, 0) == 4, "têtes : BEQ.B pris 6, non pris 4", head(0x6702, 4));
    expect(tail(0x48D0) == -1, "MOVEM vers la mémoire : hors du calcul", tail(0x48D0));
    // Même boucle en cache, seule change l'instruction qui suit l'écriture : ADD.W D1,D2 (tête 2) ou TST.W D1 (tête 0),
    // deux horloges chacune au tableau. L'écriture en ST-RAM attend deux horloges : queue 1 + 2, gain de 2 par paire.
    const auto loop = [](uint16_t next) {
        Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
        m.bus.rom = romWith({
            0x46FC, 0x2700,                     // E00030 move #$2700,sr
            0x11FC, 0x0021, 0x8007,             // E00034 move.b #$21,$ffff8007.w (16 MHz)
            0x7001, 0x4E7B, 0x0002,             // E0003A moveq #1,d0 ; movec d0,cacr (cache I)
            0x41F8, 0x1000, 0x7203,             // E00040 lea $1000.w,a0 ; moveq #3,d1
            0x4E71,                             // E00046 nop
            0x3080, next, 0x3080, next,         // E00048
            0x3080, next, 0x3080, next,
            0x51C9, 0xFFEE,                     // E00058 dbf d1,E00048
            0x60FE,
        });
        m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
        stepTimes(m, 7 + 9);
        int64_t sum = 0;
        for (int64_t t : stepTimes(m, 8)) sum += t;
        return sum;
    };
    const int64_t with = loop(0xD441), without = loop(0x4A41);
    expect(without - with == 4, "Falcon : quatre écritures suivies d'ADD gagnent 8 horloges sur TST", without - with);
    expect(loads(0x3010) && loads(0xD458) && !loads(0x2443) && !loads(0x51C8) && !loads(0x43E8) && !loads(0x4298),
           "lisent la mémoire : MOVE (A0),D0 et ADD (A0)+,D2 ; pas MOVEA, DBF, LEA ni CLR (A0)+", loads(0x3010));
    expect(moveMemToMem(0x22D3) && !moveMemToMem(0x22C1) && !moveMemToMem(0x2213),
           "copie : MOVE.L (A3),(A1)+ ; pas MOVE.L D1,(A1)+ ni MOVE.L (A3),D1", moveMemToMem(0x22D3));
    expect(covered(0x2443, 0) == 2 && covered(0x51C8, 0) == 6 && covered(0xD0C1, 0) == 4 && covered(0xD1C1, 0) == 2
               && covered(0x4A41, 0) == 0 && covered(0xC0C1, 0) == 0,
           "recouvertes : MOVEA 2, DBF 6, ADDA.W 4, ADDA.L 2 ; ni TST ni MULU", covered(0x51C8, 0));
    // Copie de mémoire à mémoire ([B] UM § 11.5 règle 3a) : MOVEA (tête 2) s'exécute pendant l'écriture, pas TST (tête 0).
    const auto copy = [](uint16_t next) {
        Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
        m.bus.rom = romWith({
            0x46FC, 0x2700, 0x11FC, 0x0021, 0x8007, 0x7001, 0x4E7B, 0x0002,
            0x41F8, 0x1000, 0x7203, 0x43F8, 0x2000,   // lea $1000.w,a0 ; moveq #3,d1 ; lea $2000.w,a1
            0x3290, next, 0x3290, next, 0x3290, next, 0x3290, next,   // move.w (a0),(a1)
            0x51C9, 0xFFEE, 0x60FE,
        });
        m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
        stepTimes(m, 7 + 9);
        int64_t sum = 0;
        for (int64_t t : stepTimes(m, 8)) sum += t;
        return sum;
    };
    const int64_t movea = copy(0x2442), tst = copy(0x4A41);
    expect(tst - movea == 4, "Falcon : quatre copies suivies de MOVEA gagnent 8 horloges sur TST", tst - movea);
}
int testBus030Cycles() {
    g_fail = 0;
    testFalconOverlap();
    testAciaEClock();
    testFalcon();
    testFalconCacheCase();
    testFalconOperands();
    testFalconVidelBus();
    testFalconFullFormatCache();
    testFalconFullFormatWordDisplacement();
    testFalconBriefAfterFull();
    testFalconFieaCache();
    testFalconPcRelativeDataCache();
    testTtMovepStRam();
    testTtSubroutineStack();
    testTtCompareDisplacement();
    testTtImmediateRegister();
    testFalconMoveCache();
    testFalconFamilies();
    testFalconCasMovesChk();
    testFalconDspWordRead();
    testFalconDspWrite(false);
    testFalconDspWrite(true);
    testFalconDspStreamResume();
    testFalconDspStreamRate();
    testTt();
    return g_fail;
}
