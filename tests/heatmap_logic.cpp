// Carte de chaleur des accès mémoire (core/HeatMap.hpp), lot 1 : l'enregistreur.
// Deux étages sans ROM externe : un Bus seul (cellules, régions, maîtres, horloge,
// fermeture et réouverture des raccourcis), puis un 68000 réel sur une ROM
// synthétique (Exec à la retraite, prélectures exclues des lectures, donnée
// relative au PC, instruction qui faute, neutralité à l'octet).
#include "core/Machine.hpp"
#include "core/HeatMap.hpp"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>

namespace {
using R = HeatMap::Region;

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "[heatmap] FAIL: %s\n", label); }
}

bool lit(const HeatMap& h, HeatMap::Kind k, R r, uint32_t off) { return h.stamp(k, r, off) != 0; }

// Nombre de cellules datées pour un type dans une région.
std::size_t litCells(const HeatMap& h, HeatMap::Kind k, R r) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < h.pageSlots(r); ++i)
        if (const HeatMap::Page* p = h.page(r, i))
            for (uint32_t c = 0; c < HeatMap::kCellsPerPage; ++c) n += p->stamp[k][c] != 0;
    return n;
}

void testBareBus() {
    // ---- 1/2/4 octets, lecture et écriture, sans CPU (donnée sans PC) ----------
    {
        Bus bus(512 * 1024);
        bus.bootOverlay = false;
        bus.rom.assign(0x40000, 0x4E); bus.romBase = 0xE00000;
        HeatMap heat;
        heat.setManualClock(1000);
        const uint32_t fastBefore = bus.cpuFastLimitNow();
        check(fastBefore > 0, "identity RAM opens the CPU shortcut");
        bus.setHeatSink(&heat);
        check(bus.cpuFastLimitNow() == 0, "attached map closes the CPU RAM shortcut");
        check(bus.mmuFastLimitNow() == fastBefore, "attached map leaves the video/DMA shortcut open");

        (void)bus.read8(0x1001);
        check(lit(heat, HeatMap::Read, R::StRam, 0x1000), "byte read dates its word cell");
        check(!lit(heat, HeatMap::Read, R::StRam, 0x1002), "byte read dates one cell only");
        check(heat.stamp(HeatMap::Read, R::StRam, 0x1000) == (1000u >> 9) + 1, "stamp = clock >> 9, +1");
        (void)bus.read16(0x2000);
        check(lit(heat, HeatMap::Read, R::StRam, 0x2000) && !lit(heat, HeatMap::Read, R::StRam, 0x2002)
              && !lit(heat, HeatMap::Read, R::StRam, 0x1FFE), "word read dates exactly one cell");
        (void)bus.read32(0x3000);
        check(lit(heat, HeatMap::Read, R::StRam, 0x3000) && lit(heat, HeatMap::Read, R::StRam, 0x3002)
              && !lit(heat, HeatMap::Read, R::StRam, 0x3004), "long read dates two cells");
        bus.write8(0x4003, 1);
        bus.write16(0x5000, 2);
        bus.write32(0x6000, 3);
        check(lit(heat, HeatMap::Write, R::StRam, 0x4002) && !lit(heat, HeatMap::Read, R::StRam, 0x4002),
              "byte write is a Write, not a Read");
        check(lit(heat, HeatMap::Write, R::StRam, 0x5000) && !lit(heat, HeatMap::Write, R::StRam, 0x5002),
              "word write dates one cell");
        check(lit(heat, HeatMap::Write, R::StRam, 0x6000) && lit(heat, HeatMap::Write, R::StRam, 0x6002)
              && !lit(heat, HeatMap::Write, R::StRam, 0x6004), "long write dates two cells");
        check(!lit(heat, HeatMap::Write, R::StRam, 0x1000), "a read leaves Write cold");
        check(bus.ram[0x4003] == 1 && bus.ram[0x5001] == 2 && bus.ram[0x6003] == 3,
              "slow path writes the same RAM bytes");

        // ROM : lecture par la fenêtre (raccourci fermé) et écriture enregistrée.
        (void)bus.read16(0xE00020);
        check(lit(heat, HeatMap::Read, R::Rom, 0x20), "ROM read goes through the slow path and is noted");
        bus.write8(0xE00010, 0x55);
        check(lit(heat, HeatMap::Write, R::Rom, 0x10) && bus.rom[0x10] == 0x4E,
              "ROM write is noted at its target and changes nothing");
        // $0-$7 : la ROM répond aux lectures.
        (void)bus.read16(0x4);
        check(lit(heat, HeatMap::Read, R::Rom, 0x4) && !lit(heat, HeatMap::Read, R::StRam, 0x4),
              "reset vectors read from ROM are noted in ROM");

        // Couche détail absente tant qu'elle n'est pas demandée.
        const HeatMap::Page* p = heat.page(R::StRam, 0x1000 >> HeatMap::kPageShift);
        check(p && !p->detail, "detail layer absent by default");
        check(heat.count(HeatMap::Read, R::StRam, 0x2000) == 0, "no count without detail");

        // Détache : plus rien n'est noté, les raccourcis rouvrent.
        const std::size_t pages = heat.allocatedPages();
        bus.setHeatSink(nullptr);
        check(bus.cpuFastLimitNow() == fastBefore, "detached map restores the CPU shortcut");
        heat.setManualClock(900000);
        (void)bus.read16(0x9000); bus.write16(0x9002, 7); (void)bus.read16(0xE00100);
        check(!lit(heat, HeatMap::Read, R::StRam, 0x9000) && !lit(heat, HeatMap::Write, R::StRam, 0x9002)
              && !lit(heat, HeatMap::Read, R::Rom, 0x100) && heat.allocatedPages() == pages,
              "detached map records nothing");
    }

    // ---- Comptes : un accès large ne compte qu'une fois par cellule ----------------
    {
        Bus bus(512 * 1024);
        bus.bootOverlay = false;
        HeatMap heat;
        heat.setDetail(true);
        bus.setHeatSink(&heat);
        (void)bus.read16(0x2000);
        check(heat.count(HeatMap::Read, R::StRam, 0x2000) == 1, "word read counts its cell once");
        (void)bus.read32(0x2100);
        check(heat.count(HeatMap::Read, R::StRam, 0x2100) == 1 && heat.count(HeatMap::Read, R::StRam, 0x2102) == 1,
              "long read counts each cell once");
        (void)bus.read8(0x2200); (void)bus.read8(0x2201);
        check(heat.count(HeatMap::Read, R::StRam, 0x2200) == 2, "two byte reads count twice");
        const HeatMap::Page* p = heat.page(R::StRam, 0x2000 >> HeatMap::kPageShift);
        check(p && p->detail, "detail allocated once requested");
        heat.setDetail(false);
        check(!p->detail, "detail freed when disabled");
    }

    // ---- Maîtres : DMA disque et blitter ----------------------------------------------
    {
        Bus bus(512 * 1024);
        bus.bootOverlay = false;
        HeatMap heat;
        heat.setDetail(true);
        bus.setHeatSink(&heat);
        for (uint32_t i = 0; i < 4; ++i) bus.dmaWrite8(0x7000 + i, uint8_t(i));
        check(lit(heat, HeatMap::Master, R::StRam, 0x7000) && lit(heat, HeatMap::Master, R::StRam, 0x7002)
              && !lit(heat, HeatMap::Write, R::StRam, 0x7000), "dmaWrite8 is a Master access");
        check(heat.masterSource(R::StRam, 0x7000) == HeatMap::Source::Disk, "dmaWrite8 source = disk");
        check(heat.count(HeatMap::Master, R::StRam, 0x7000) == 1, "DMA byte stream counts each cell once");
        (void)bus.dmaRead8(0x7100);
        check(heat.masterSource(R::StRam, 0x7100) == HeatMap::Source::Disk, "dmaRead8 source = disk");
        check(bus.ram[0x7003] == 3, "DMA bytes still land in RAM");
        bus.blitterMasterAccess = true;
        bus.write16(0x7200, 0xBEEF);
        (void)bus.read16(0x7300);
        bus.blitterMasterAccess = false;
        check(lit(heat, HeatMap::Master, R::StRam, 0x7200) && lit(heat, HeatMap::Master, R::StRam, 0x7300)
              && !lit(heat, HeatMap::Write, R::StRam, 0x7200) && !lit(heat, HeatMap::Read, R::StRam, 0x7300),
              "blitter accesses are Master, not CPU");
        check(heat.masterSource(R::StRam, 0x7200) == HeatMap::Source::Blitter, "blitter source");
        {
            Bus::HeatHostScope host(bus);
            bus.write8(0x7400, 1);
        }
        check(heat.masterSource(R::StRam, 0x7400) == HeatMap::Source::Host
              && !lit(heat, HeatMap::Write, R::StRam, 0x7400), "host actor scope gives Master/host");
        bus.write8(0x7402, 1);
        check(lit(heat, HeatMap::Write, R::StRam, 0x7402), "host scope ends with its block");
    }

    // ---- Miroir MMU : deux adresses logiques, une cellule physique ---------------------
    {
        Bus bus(1024 * 1024);
        MmuGlue glue;
        bus.glue = &glue;
        bus.machine = MachineType::St;
        bus.bootOverlay = false;
        glue.memConfig_ = 0x0A;           // 2 Mo + 2 Mo annoncés, 512 Ko + 512 Ko posés
        std::fill(bus.ram.begin(), bus.ram.end(), 0);
        const uint32_t a = 0x12340;
        bus.write8(a, 0xA5);
        uint32_t alias = 0;
        for (uint32_t b = 0x1000; b < 0x200000 && !alias; b += 2)
            if (b != a && bus.read8(b) == 0xA5) {
                bus.write8(a, 0x5A);
                if (bus.read8(b) == 0x5A) alias = b;
                bus.write8(a, 0xA5);
            }
        check(alias != 0, "found a MMU alias of the probe address");
        HeatMap heat;
        bus.setHeatSink(&heat);
        (void)bus.read8(a);
        (void)bus.read8(alias);
        check(litCells(heat, HeatMap::Read, R::StRam) == 1, "MMU mirror lights a single physical cell");
        bus.write8(0xFF8001, 0x0A);       // registre MMU : E/S enregistrées
        check(lit(heat, HeatMap::Write, R::Io, 0x0), "I/O write noted in the I/O region");
    }

    // ---- Horloge qui recule = effacement ; clear() libère ------------------------------
    {
        Bus bus(512 * 1024);
        bus.bootOverlay = false;
        HeatMap heat;
        bus.setHeatSink(&heat);
        heat.setManualClock(50000);
        (void)bus.read16(0x1000);
        (void)bus.read16(0x40000);
        check(heat.allocatedPages() == 2, "one page per touched 4 KB");
        const uint64_t epoch = heat.epoch();
        heat.setManualClock(100);          // chargement d'état, rewind
        (void)bus.read16(0x2000);
        check(heat.epoch() == epoch + 1, "clock going back clears the map");
        check(!lit(heat, HeatMap::Read, R::StRam, 0x1000) && lit(heat, HeatMap::Read, R::StRam, 0x2000)
              && heat.allocatedPages() == 1, "only post-rewind accesses remain");
        heat.clear();
        check(heat.allocatedPages() == 0 && heat.pageSlots(R::StRam) == 0, "clear frees every page");
    }
}

// ---- 68000 réel sur ROM synthétique ----------------------------------------------------
// ROM : vecteurs, init (SR, pile, MMU 4 Mo), saut au programme en RAM $10000.
std::vector<uint8_t> bootRom() {
    std::vector<uint8_t> rom(256 * 1024, 0xFF);
    size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    auto lng = [&](uint32_t v) { word(uint16_t(v >> 16)); word(uint16_t(v)); };
    word(0x602E); word(0x0206); lng(0xE00030);
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);                     // move #$2700,sr
    word(0x4FF9); lng(0x8000);                      // lea $8000,sp
    word(0x13FC); word(0x000A); lng(0xFF8001);      // move.b #$0A,$FF8001 (4 Mo)
    word(0x4EF9); lng(0x10000);                     // jmp $10000
    return rom;
}

struct Prog { std::vector<uint8_t> bytes; uint32_t fault, handler, table, loadPc, end; };
// Programme en RAM à $10000 : remplit $20000-$2001F, lit une table en d16(PC),
// puis écrit dans une E/S absente du STE ($FF8C81, SCC) → bus error → boucle.
Prog program() {
    Prog p{};
    auto& b = p.bytes;
    const uint32_t base = 0x10000;
    auto word = [&](uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); };
    auto lng = [&](uint32_t v) { word(uint16_t(v >> 16)); word(uint16_t(v)); };
    auto here = [&] { return base + uint32_t(b.size()); };
    word(0x41F9); lng(0x20000);                     // lea $20000,a0
    word(0x303C); word(15);                         // move.w #15,d0
    const uint32_t loop = here();
    word(0x30FC); word(0x1234);                     // move.w #$1234,(a0)+
    word(0x51C8); word(uint16_t(int(loop) - int(here())));   // dbf d0,loop
    p.loadPc = here();
    const std::size_t disp = b.size() + 2;
    word(0x323A); word(0);                          // move.w table(pc),d1
    p.fault = here();
    word(0x13C0); lng(0xFF8C81);                    // move.b d0,$FF8C81 → bus error
    word(0x4E71);                                   // nop (jamais atteint)
    p.end = here();
    p.handler = here();
    word(0x60FE);                                   // bra.s * (gestionnaire)
    p.table = here();
    word(0xABCD);                                   // table
    const int16_t d = int16_t(int(p.table) - int(p.loadPc + 2));
    b[disp] = uint8_t(uint16_t(d) >> 8); b[disp + 1] = uint8_t(d);
    return p;
}

std::unique_ptr<Machine> bootMachine(const Prog& p) {
    auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, MachineType::Ste);
    m->bus.rom = bootRom(); m->bus.romBase = 0xE00000;
    // Horloges de date figées : sinon l'heure de l'IKBD suit l'hôte et deux machines
    // bâties à une seconde d'écart n'ont plus le même état.
    m->freezeHostClocks();
    std::copy(p.bytes.begin(), p.bytes.end(), m->bus.ram.begin() + 0x10000);
    // Vecteur 2 (bus error) → gestionnaire.
    m->bus.ram[8] = uint8_t(p.handler >> 24); m->bus.ram[9] = uint8_t(p.handler >> 16);
    m->bus.ram[10] = uint8_t(p.handler >> 8); m->bus.ram[11] = uint8_t(p.handler);
    m->reset();
    return m;
}

void testCpuProgram() {
    const Prog p = program();
    HeatMap heat;
    heat.setDetail(true);
    auto m = bootMachine(p);
    m->attachHeatMap(&heat);
    for (int i = 0; i < 3; ++i) m->runFrame();
    m->cpu.heatFlush();

    check(!m->cpu.halted(), "probe program does not halt");
    check(m->bus.ram[0x2001E] == 0x12 && m->bus.ram[0x2001F] == 0x34, "fill loop ran");
    // Écritures : exactement la plage remplie, rien d'autre sous $10000-$2FFFF.
    bool fill = true;
    for (uint32_t a = 0x20000; a < 0x20020; a += 2) fill = fill && lit(heat, HeatMap::Write, R::StRam, a);
    check(fill, "fill range is lit in Write");
    std::size_t stray = 0;
    for (uint32_t a = 0x10000; a < 0x30000; a += 2)
        if ((a < 0x20000 || a >= 0x20020) && lit(heat, HeatMap::Write, R::StRam, a)) ++stray;
    check(stray == 0, "nothing outside the fill range is written");
    check(heat.count(HeatMap::Write, R::StRam, 0x20000) == 1, "each filled cell written once");
    check(heat.lastPc(HeatMap::Write, R::StRam, 0x20000) == 0x1000A, "writer PC = start of move.w");

    // Exécution : le programme jusqu'au chargement inclus, pas l'instruction fautive.
    bool exec = true, noRead = true;
    for (uint32_t a = 0x10000; a < p.fault; a += 2) {
        exec = exec && lit(heat, HeatMap::Exec, R::StRam, a);
        noRead = noRead && !lit(heat, HeatMap::Read, R::StRam, a);
    }
    check(exec, "every executed instruction cell is lit in Exec");
    check(noRead, "prefetch of the program is not a Read");
    check(!lit(heat, HeatMap::Exec, R::StRam, p.fault) && !lit(heat, HeatMap::Exec, R::StRam, p.fault + 2)
          && !lit(heat, HeatMap::Exec, R::StRam, p.fault + 4), "faulting instruction is not Exec");
    check(!lit(heat, HeatMap::Exec, R::StRam, p.fault + 6), "unreached nop is not Exec");
    check(lit(heat, HeatMap::Exec, R::StRam, p.handler), "bus error handler is Exec");
    check(heat.count(HeatMap::Exec, R::StRam, 0x1000A) == 16, "loop body retired 16 times");
    // Donnée relative au PC : la table est lue, pas exécutée.
    check(lit(heat, HeatMap::Read, R::StRam, p.table) && !lit(heat, HeatMap::Exec, R::StRam, p.table),
          "d16(PC) table is a Read, not Exec");
    check(heat.lastPc(HeatMap::Read, R::StRam, p.table) == p.loadPc, "reader PC = the d16(PC) load");
    // Faute en E/S : enregistrée à l'adresse visée.
    check(lit(heat, HeatMap::Write, R::Io, 0xC81 & ~1u), "faulting I/O write is noted at its target");
    // Code ROM : Exec, jamais Read ; vecteur lu en donnée.
    check(lit(heat, HeatMap::Exec, R::Rom, 0x30) && !lit(heat, HeatMap::Read, R::Rom, 0x30),
          "ROM code is Exec, not Read");
    check(lit(heat, HeatMap::Read, R::StRam, 0x8), "bus error vector fetch is a Read");

    // Point d'arrêt sur le corps de boucle : chaque passage s'arrête AVANT
    // l'instruction puis la reprend ; elle ne doit être retirée qu'une fois.
    {
        HeatMap heatBp;
        heatBp.setDetail(true);
        auto mb = bootMachine(p);
        mb->attachHeatMap(&heatBp);
        mb->cpu.setBreakpoint(0x1000A);
        int stops = 0;
        for (int i = 0; i < 200 && stops < 100; ++i) {
            mb->runFrame();
            if (mb->cpu.breakpointHit()) { ++stops; mb->cpu.clearBreakpointHit(); }
        }
        mb->cpu.heatFlush();
        check(stops == 16, "breakpoint stops the loop body 16 times");
        check(heatBp.count(HeatMap::Exec, R::StRam, 0x1000A) == 16,
              "an instruction stopped on a breakpoint then resumed retires once");
        check(heatBp.count(HeatMap::Write, R::StRam, 0x2001E) == 1, "fill completes under breakpoints");
        mb->attachHeatMap(nullptr);
    }

    // Neutralité : même machine sans carte, même état à l'octet.
    auto ref = bootMachine(p);
    for (int i = 0; i < 3; ++i) ref->runFrame();
    std::vector<uint8_t> a, b;
    ref->saveState(a);
    m->saveState(b);
    check(ref->bus.ram == m->bus.ram, "RAM identical with and without the map");
    const auto sa = ref->cpu.archState(), sb = m->cpu.archState();
    check(sa.pc0 == sb.pc0 && sa.busClock == sb.busClock && sa.sr == sb.sr, "CPU state identical");
    check(a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin()),
          "full save-state identical with and without the map");
}

// ---- Chasse du 2026-11-30 : défauts de l'enregistreur, chacun reproduit ici -----------
struct Asm {
    std::vector<uint8_t> b; uint32_t base;
    explicit Asm(uint32_t base_) : base(base_) {}
    void w(uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); }
    void l(uint32_t v) { w(uint16_t(v >> 16)); w(uint16_t(v)); }
    uint32_t here() const { return base + uint32_t(b.size()); }
    void patchLong(std::size_t at, uint32_t v) {
        b[at] = uint8_t(v >> 24); b[at + 1] = uint8_t(v >> 16); b[at + 2] = uint8_t(v >> 8); b[at + 3] = uint8_t(v);
    }
};

std::unique_ptr<Machine> bootAsm(const Asm& p, MachineType mt = MachineType::Ste) {
    auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, mt);
    m->bus.rom = bootRom(); m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    std::copy(p.b.begin(), p.b.end(), m->bus.ram.begin() + p.base);
    m->reset();
    return m;
}

void testHuntFixes() {
    // C1 — code réécrit derrière la file de prélecture : l'instruction N écrit un NOP
    // sur l'opcode de N+1, déjà prélu ; le CPU exécute l'ANCIEN opcode (move.l #imm, 6
    // octets). La longueur vient de l'opcode exécuté, pas du mot en mémoire.
    {
        Asm a(0x10000);
        a.w(0x41F9); a.l(0); const std::size_t fix = a.b.size() - 4;   // lea next,a0
        a.w(0x323C); a.w(0x4E71);                                      // move.w #$4E71,d1
        a.w(0x3081);                                                   // move.w d1,(a0)
        const uint32_t next = a.here();
        a.w(0x203C); a.l(0x12345678);                                  // move.l #$12345678,d0 (prélu)
        const uint32_t after = a.here();
        a.w(0x4E71);                                                   // nop
        a.w(0x60FE);                                                   // bra.s *
        a.patchLong(fix, next);
        auto m = bootAsm(a);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        check(m->cpu.reg(0) == 0x12345678, "C1: the prefetched old opcode is what runs");
        check(lit(heat, HeatMap::Exec, R::StRam, next + 2) && lit(heat, HeatMap::Exec, R::StRam, next + 4),
              "C1: rewritten-after-prefetch instruction lights its extension words");
        check(lit(heat, HeatMap::Exec, R::StRam, after), "C1: the instruction after it is Exec");
        m->attachHeatMap(nullptr);
    }
    // C1 — et la mauvaise longueur ne reste pas en cache : restauré, le move.l est
    // retiré sur ses trois cellules à chaque tour.
    {
        Asm b(0x10000);
        b.w(0x41F9); b.l(0); const std::size_t fix = b.b.size() - 4;   // lea next,a0
        b.w(0x323C); b.w(0x4E71);                                      // move.w #$4E71,d1
        b.w(0x3081);                                                   // move.w d1,(a0)
        const uint32_t next = b.here();
        b.w(0x203C); b.l(0x12345678);                                  // move.l #$12345678,d0
        b.w(0x30BC); b.w(0x203C);                                      // move.w #$203C,(a0) (restaure)
        b.w(0x60F4);                                                   // bra.s next
        b.patchLong(fix, next);
        auto m = bootAsm(b);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        const uint32_t op = heat.count(HeatMap::Exec, R::StRam, next);
        check(op > 100 && heat.count(HeatMap::Exec, R::StRam, next + 2) == op
              && heat.count(HeatMap::Exec, R::StRam, next + 4) == op,
              "C1: no length cached from a rewritten word survives the restore");
        m->attachHeatMap(nullptr);
    }
    // C6 — le mot lu en trop par MOVEM (68000) : Read en (An) comme en d16(PC).
    {
        Asm a(0x10000);
        const std::size_t d = a.b.size() + 4;
        a.w(0x4CBA); a.w(0x0003); a.w(0);                              // movem.w table(pc),d0-d1
        a.w(0x43F9); a.l(0x20000);                                     // lea $20000,a1
        a.w(0x4C91); a.w(0x000C);                                      // movem.w (a1),d2-d3
        a.w(0x60FE);
        const uint32_t table = a.here();
        a.w(0x1111); a.w(0x2222); a.w(0x3333); a.w(0x4444);
        const int16_t disp = int16_t(int(table) - int(0x10000 + 4));
        a.b[d] = uint8_t(uint16_t(disp) >> 8); a.b[d + 1] = uint8_t(disp);
        auto m = bootAsm(a);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        check((m->cpu.reg(0) & 0xFFFF) == 0x1111 && (m->cpu.reg(1) & 0xFFFF) == 0x2222, "C6: movem d16(PC) loads");
        check(lit(heat, HeatMap::Read, R::StRam, 0x20004), "C6: extra MOVEM word noted in (An) form");
        check(lit(heat, HeatMap::Read, R::StRam, table + 4) && !lit(heat, HeatMap::Read, R::StRam, table + 6),
              "C6: extra MOVEM word noted in d16(PC) form too, nothing beyond");
        m->attachHeatMap(nullptr);
    }
    // C5 — 68030 : mot et long désalignés comptent la cellule de leur premier octet.
    {
        Bus bus(4 * 1024 * 1024, MachineType::Falcon);
        bus.bootOverlay = false;
        HeatMap heat; heat.setDetail(true); heat.setManualClock(1000);
        bus.setHeatSink(&heat);
        (void)bus.read16(0x1001);
        check(heat.count(HeatMap::Read, R::StRam, 0x1000) == 1 && heat.count(HeatMap::Read, R::StRam, 0x1002) == 1,
              "C5: misaligned word counts both cells once");
        (void)bus.read32(0x2001);
        check(heat.count(HeatMap::Read, R::StRam, 0x2000) == 1 && heat.count(HeatMap::Read, R::StRam, 0x2002) == 1
              && heat.count(HeatMap::Read, R::StRam, 0x2004) == 1, "C5: misaligned long counts its three cells once");
        bus.write32(0x3003, 0x11223344);
        check(heat.count(HeatMap::Write, R::StRam, 0x3002) == 1 && heat.count(HeatMap::Write, R::StRam, 0x3004) == 1
              && heat.count(HeatMap::Write, R::StRam, 0x3006) == 1, "C5: misaligned long write counts its cells once");
        (void)bus.read16(0x4000);
        check(heat.count(HeatMap::Read, R::StRam, 0x4000) == 1, "C5: aligned word still counts once");
        bus.setHeatSink(nullptr);
    }
    // Mega STE 16 MHz + cache : un hit compte comme une lecture (garde du chasseur).
    {
        Asm a(0x10000);
        a.w(0x13FC); a.w(0x0003); a.l(0xFF8E21);                       // 16 MHz + cache
        a.w(0x3039); a.l(0x20000);                                     // miss
        a.w(0x3239); a.l(0x20000);                                     // hit
        a.w(0x60FE);
        auto m = bootAsm(a, MachineType::MegaSte);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        check(heat.count(HeatMap::Read, R::StRam, 0x20000) == 2, "Mega STE: cache hit counted like a read");
        m->attachHeatMap(nullptr);
    }
    // C4 — reset et chargement d'état, plus tôt OU plus tard : nouvelle époque.
    {
        Asm a(0x10000);
        a.w(0x52B9); a.l(0x20000);                                     // addq.l #1,$20000
        a.w(0x60F8);                                                   // bra.s
        auto m = bootAsm(a);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        for (int i = 0; i < 3; ++i) m->runFrame();
        uint64_t e = heat.epoch();
        m->reset();
        check(heat.epoch() != e && !lit(heat, HeatMap::Write, R::StRam, 0x20000), "C4: reset clears the map");
        m->runFrame();
        std::vector<uint8_t> s3; m->saveState(s3);
        for (int i = 0; i < 2; ++i) m->runFrame();
        std::vector<uint8_t> s5; m->saveState(s5);
        e = heat.epoch();
        check(m->loadState(s3.data(), s3.size()) && heat.epoch() != e, "C4: loading an earlier state clears");
        m->bus.write16(0x30000, 0x1234);                               // l'hôte, chronologie abandonnée
        e = heat.epoch();
        check(m->loadState(s5.data(), s5.size()) && heat.epoch() != e
              && !lit(heat, HeatMap::Master, R::StRam, 0x30000), "C4: loading a LATER state clears too");
        e = heat.epoch();
        m->reconfigure(4 * 1024 * 1024, CpuCore::Moira, MachineType::Ste);
        check(heat.epoch() != e, "C4: reconfigure clears the map");
        m->attachHeatMap(nullptr);
    }
    // C2 — l'observateur de TRAP (--console-log) lit la pile sans que la carte le voie.
    {
        Asm a(0x10000);
        a.w(0x4E4D);                                                   // trap #13
        a.w(0x60FE);
        const uint32_t handler = a.here();
        a.w(0x60FE);
        auto m = bootAsm(a);
        m->bus.ram[0xB4] = uint8_t(handler >> 24); m->bus.ram[0xB5] = uint8_t(handler >> 16);
        m->bus.ram[0xB6] = uint8_t(handler >> 8); m->bus.ram[0xB7] = uint8_t(handler);
        uint32_t observedSp = 0;
        m->cpu.setTrapObserver([&](uint16_t) {
            observedSp = m->cpu.reg(15);
            for (uint32_t o = 0; o < 16; o += 2) (void)m->bus.read16(observedSp + 0x40 + o);
        });
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        bool quiet = observedSp != 0;
        for (uint32_t o = 0; o < 16; o += 2) quiet = quiet && !lit(heat, HeatMap::Read, R::StRam, observedSp + 0x40 + o);
        check(quiet, "C2: the TRAP observer's reads are not noted");
        check(lit(heat, HeatMap::Read, R::StRam, 0xB4), "C2: the CPU's own vector read still is");
        m->cpu.setTrapObserver(nullptr);
        m->attachHeatMap(nullptr);
    }
    // C2 — instruction garée par un blit HOG à cheval sur la fin de trame : un accès
    // de l'hôte pendant ce temps est un maître hôte, pas une écriture du CPU.
    {
        Asm a(0x10000);
        a.w(0x33FC); a.w(2);      a.l(0xFF8A20);                       // src x inc
        a.w(0x33FC); a.w(2);      a.l(0xFF8A22);                       // src y inc
        a.w(0x23FC); a.l(0x100000); a.l(0xFF8A24);                     // src
        a.w(0x33FC); a.w(0xFFFF); a.l(0xFF8A28);                       // masques
        a.w(0x33FC); a.w(0xFFFF); a.l(0xFF8A2A);
        a.w(0x33FC); a.w(0xFFFF); a.l(0xFF8A2C);
        a.w(0x33FC); a.w(2);      a.l(0xFF8A2E);                       // dst x inc
        a.w(0x33FC); a.w(2);      a.l(0xFF8A30);                       // dst y inc
        a.w(0x23FC); a.l(0x200000); a.l(0xFF8A32);                     // dst
        a.w(0x33FC); a.w(0);      a.l(0xFF8A36);                       // x count 65536
        a.w(0x33FC); a.w(1);      a.l(0xFF8A38);                       // y count
        a.w(0x33FC); a.w(0x0203); a.l(0xFF8A3A);                       // HOP source, OP source
        a.w(0x33FC); a.w(0xC000); a.l(0xFF8A3C);                       // BUSY | HOG
        a.w(0x60FE);
        auto m = bootAsm(a);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        bool parked = false;
        for (int i = 0; i < 4 && !parked; ++i) { m->runFrame(); parked = m->parkedInInstruction(); }
        if (parked) {
            m->bus.write16(0x30000, 0x1234);
            check(lit(heat, HeatMap::Master, R::StRam, 0x30000) && !lit(heat, HeatMap::Write, R::StRam, 0x30000),
                  "C2: host access while an instruction is parked is Master/host");
            check(heat.masterSource(R::StRam, 0x30000) == HeatMap::Source::Host, "C2: parked host access source");
            for (int i = 0; i < 8 && m->parkedInInstruction(); ++i) m->runFrame();
            check(!m->parkedInInstruction(), "C2: the parked blit completes");
        }
        m->attachHeatMap(nullptr);
    }
    // A6 — arrêt du débogueur (watchpoint, break-after) : la dernière instruction
    // exécutée attend sa retraite ; heatFlush (appelé par la boucle du GUI à l'arrêt)
    // la valide, et la reprise ne la compte pas deux fois.
    {
        Asm a(0x10000);
        a.w(0x33C0); a.l(0x20000);                                     // move.w d0,$20000
        a.w(0x4E71);                                                   // nop
        a.w(0x60FE);
        auto m = bootAsm(a);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->cpu.setWatchRange(0x20000, 0x20001, Cpu68k::WatchWrite);
        for (int i = 0; i < 4 && !m->cpu.breakpointHit(); ++i) m->runFrame();
        check(m->cpu.breakpointHit(), "A6: the watchpoint stops");
        check(!lit(heat, HeatMap::Exec, R::StRam, 0x10000), "A6: before the flush, the writer is still pending");
        m->cpu.heatFlush();
        check(heat.count(HeatMap::Exec, R::StRam, 0x10000) == 1, "A6: flushed at the stop");
        m->cpu.heatFlush();
        m->cpu.clearAllWatchpoints();
        m->cpu.clearBreakpointHit();
        m->runFrame();
        m->cpu.heatFlush();
        check(heat.count(HeatMap::Exec, R::StRam, 0x10000) == 1 && heat.count(HeatMap::Exec, R::StRam, 0x10006) == 1,
              "A6: resuming does not count it twice");
        m->attachHeatMap(nullptr);
    }
    // C3 — cartouche STE relogée : $FA0000 faute pour le CPU (rien n'est lu sur la
    // cartouche) ; $D80000 la lit et la note au décalage de la cartouche.
    {
        Asm a(0x10000);
        a.w(0x13FC); a.w(0x0001); a.l(0xFF9000);                       // gamecart = 1
        a.w(0x1239); a.l(0xD80010);                                    // move.b $D80010,d1
        a.w(0x1039); a.l(0xFA0012);                                    // move.b $FA0012,d0 → bus error
        a.w(0x60FE);
        const uint32_t handler = a.here();
        a.w(0x60FE);
        auto m = bootAsm(a);
        m->bus.cart.assign(0x20000, 0x5A);
        m->bus.cart[0x10] = 0xC3;
        m->bus.ram[8] = uint8_t(handler >> 24); m->bus.ram[9] = uint8_t(handler >> 16);
        m->bus.ram[10] = uint8_t(handler >> 8); m->bus.ram[11] = uint8_t(handler);
        HeatMap heat; heat.setDetail(true);
        m->attachHeatMap(&heat);
        m->runFrame();
        m->cpu.heatFlush();
        check(m->bus.steCartRelocated() && (m->cpu.reg(1) & 0xFF) == 0xC3, "C3: relocated cartridge read at $D80010");
        check(heat.count(HeatMap::Read, R::Cart, 0x10) == 1, "C3: $D80010 noted at cartridge offset $10");
        check(!lit(heat, HeatMap::Read, R::Cart, 0x12), "C3: the faulting $FA0012 is not a cartridge read");
        check(m->cpu.archState().pc0 == handler, "C3: $FA0012 takes a bus error when relocated");
        m->attachHeatMap(nullptr);
    }
}
}

int testHeatMap() {
    g_checks = g_failures = 0;
    testBareBus();
    testCpuProgram();
    testHuntFixes();
    std::printf("[heatmap] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
