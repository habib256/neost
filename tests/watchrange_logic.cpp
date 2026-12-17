// Watchpoints de PLAGE typés (Cpu68k::setWatchRange, liste WatchRanges du patch
// Moira, cf. extern/moira/NEOST_VENDOR.md). Un 68000 réel sur une ROM synthétique
// exécute une suite d'accès connus ; chaque cas compte les arrêts et leurs adresses :
// lecture seule contre écriture, bornes exclues et incluses, accès mot ou long à
// cheval sur une borne, donnée relative au PC (lecture) contre prélectures (jamais),
// grande plage sans coût proportionnel, suppression, coexistence avec les gardes
// d'un octet (drapeau CHECK_WP partagé), drapeaux hôte hors état sauvegardé.
#include "core/Machine.hpp"
#include "core/WatchSpec.hpp"
#include "core/MemorySearch.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "[watchrange] FAIL: %s\n", label); }
}

// ROM : vecteurs, SR $2700, pile, MMU 4 Mo, saut au programme en RAM $10000.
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

// Programme à $10000 : une suite d'accès aux adresses connues, puis bra.s *.
struct Prog {
    std::vector<uint8_t> bytes;
    uint32_t afterRead = 0;       // instruction qui suit la lecture mot de $20000
    uint32_t table = 0;           // mot lu en d16(PC)
    uint32_t end = 0;             // bra.s *
};
Prog accessProgram() {
    Prog p;
    auto& b = p.bytes;
    const uint32_t base = 0x10000;
    auto word = [&](uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); };
    auto lng = [&](uint32_t v) { word(uint16_t(v >> 16)); word(uint16_t(v)); };
    auto here = [&] { return base + uint32_t(b.size()); };
    word(0x41F9); lng(0x20000);                     // lea $20000,a0
    word(0x3210);                                   // move.w (a0),d1        lecture  $20000-$20001
    p.afterRead = here();
    word(0x33C1); lng(0x20010);                     // move.w d1,$20010      écriture $20010-$20011
    word(0x1439); lng(0x20021);                     // move.b $20021,d2      lecture  $20021
    word(0x23C1); lng(0x2002E);                     // move.l d1,$2002E      écriture $2002E-$20031
    word(0x2639); lng(0x2004E);                     // move.l $2004E,d3      lecture  $2004E-$20051
    const uint32_t loadPc = here();
    const std::size_t disp = b.size() + 2;
    word(0x383A); word(0);                          // move.w table(pc),d4   lecture  table
    p.end = here();
    word(0x60FE);                                   // bra.s *
    p.table = here();
    word(0xABCD);
    const int16_t d = int16_t(int(p.table) - int(loadPc + 2));
    b[disp] = uint8_t(uint16_t(d) >> 8); b[disp + 1] = uint8_t(d);
    return p;
}

// Boucle serrée lecture + écriture à $30000 (banc de coût).
Prog loopProgram() {
    Prog p;
    auto& b = p.bytes;
    auto word = [&](uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); };
    auto lng = [&](uint32_t v) { word(uint16_t(v >> 16)); word(uint16_t(v)); };
    word(0x41F9); lng(0x30000);                     // lea $30000,a0
    word(0x3010);                                   // loop: move.w (a0),d0
    word(0x3140); word(0x0002);                     //       move.w d0,2(a0)
    word(0x60F8);                                   //       bra.s loop
    return p;
}

std::unique_ptr<Machine> boot(const Prog& p) {
    auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, MachineType::Ste);
    m->bus.rom = bootRom(); m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    std::copy(p.bytes.begin(), p.bytes.end(), m->bus.ram.begin() + 0x10000);
    m->reset();
    return m;
}

// Arrêts pendant quelques trames : adresse d'accès de chacun (bpAddr) et PC à l'arrêt.
struct Stop { uint32_t addr, pc; bool range; };
std::vector<Stop> runStops(Machine& m, int frames = 3) {
    std::vector<Stop> v;
    for (int i = 0; i < frames * 20 && v.size() < 64; ++i) {
        m.runFrame();
        if (m.cpu.breakpointHit()) {
            uint32_t lo = 0, hi = 0;
            uint8_t k = 0;
            const bool r = m.cpu.watchRangeHit(lo, hi, k);
            if (m.cpu.breakpointHitIsWatch()) v.push_back({m.cpu.breakpointHitAddr(), m.cpu.archState().pc0, r});
            m.cpu.clearBreakpointHit();
        } else if (i >= frames) {
            break;
        }
    }
    return v;
}

std::vector<Stop> withRange(uint32_t lo, uint32_t hi, uint8_t kind) {
    const Prog p = accessProgram();
    auto m = boot(p);
    m->cpu.setWatchRange(lo, hi, kind);
    return runStops(*m);
}

bool stopsAt(const std::vector<Stop>& v, std::initializer_list<uint32_t> addrs) {
    if (v.size() != addrs.size()) return false;
    std::size_t i = 0;
    for (uint32_t a : addrs) if (v[i++].addr != a) return false;
    return true;
}

void testKinds() {
    using C = Cpu68k;
    // Lecture seule / écriture seule sur la cible de l'écriture mot.
    check(withRange(0x20010, 0x20011, C::WatchRead).empty(), "read-only range ignores a write");
    check(stopsAt(withRange(0x20010, 0x20011, C::WatchWrite), {0x20010}), "write range stops on the write");
    check(stopsAt(withRange(0x20010, 0x20011, C::WatchReadWrite), {0x20010}), "read/write range stops on the write");
    // Et l'inverse sur la source de la lecture mot.
    check(withRange(0x20000, 0x20001, C::WatchWrite).empty(), "write-only range ignores a read");
    check(stopsAt(withRange(0x20000, 0x20001, C::WatchRead), {0x20000}), "read range stops on the read");
    // Arrêt APRÈS l'instruction (break-after-access), comme les gardes d'un octet.
    {
        const auto v = withRange(0x20000, 0x20001, C::WatchRead);
        check(v.size() == 1 && v[0].pc == accessProgram().afterRead && v[0].range,
              "stop after the accessing instruction, reported as a range hit");
    }
}

void testBounds() {
    using C = Cpu68k;
    // Lecture octet à $20021 : bornes incluses, voisins exclus.
    check(stopsAt(withRange(0x20021, 0x20021, C::WatchRead), {0x20021}), "one-byte range on the byte read");
    check(withRange(0x20022, 0x2002D, C::WatchRead).empty(), "range starting after the byte read: nothing");
    check(withRange(0x20012, 0x20020, C::WatchRead).empty(), "range ending before the byte read: nothing");
    // Écriture longue $2002E-$20031 : à cheval sur chaque borne.
    check(withRange(0x20022, 0x2002D, C::WatchWrite).empty(), "range just below the long write: nothing");
    check(stopsAt(withRange(0x20031, 0x2003F, C::WatchWrite), {0x2002E}), "long write straddling the low bound");
    check(stopsAt(withRange(0x20020, 0x2002E, C::WatchWrite), {0x2002E}), "long write straddling the high bound");
    check(withRange(0x20032, 0x2003F, C::WatchWrite).empty(), "range just above the long write: nothing");
    // Lecture longue $2004E-$20051 : seul son dernier mot dans la plage.
    check(stopsAt(withRange(0x20050, 0x2FFFF, C::WatchRead), {0x2004E}), "long read straddling the low bound");
    // Ordre des bornes indifférent.
    check(stopsAt(withRange(0x20011, 0x20010, C::WatchWrite), {0x20010}), "bounds given in reverse order");
}

void testStreams() {
    using C = Cpu68k;
    // Plage sur tout le programme en lecture : la table lue en d16(PC) seule — les
    // prélectures (flux d'instructions) ne déclenchent pas une plage.
    const Prog p = accessProgram();
    const auto v = withRange(0x10000, 0x1FFFF, C::WatchRead);
    check(stopsAt(v, {p.table}), "PC-relative data read hits, prefetches do not");
    check(withRange(0x10000, 0x1FFFF, C::WatchWrite).empty(), "code range in write: nothing");
    // Grande plage (128 Ko) en lecture et écriture : chaque accès de données, dans l'ordre.
    check(stopsAt(withRange(0x20000, 0x3FFFF, C::WatchReadWrite),
                  {0x20000, 0x20010, 0x20021, 0x2002E, 0x2004E}),
          "128 KB range: every data access, in order");
}

void testListAndGuards() {
    using C = Cpu68k;
    const Prog p = accessProgram();
    {
        auto m = boot(p);
        m->cpu.setWatchRange(0x20000, 0x2FFFF, C::WatchRead);
        check(m->cpu.watchRangeCount() == 1 && m->cpu.watchpointCount() == 0, "a 64 KB range is ONE entry");
        m->cpu.setWatchRange(0x2FFFF, 0x20000, C::WatchWrite);
        uint32_t lo = 0, hi = 0;
        uint8_t k = 0;
        check(m->cpu.watchRangeCount() == 1 && m->cpu.watchRangeByIndex(0, lo, hi, k) && lo == 0x20000
              && hi == 0x2FFFF && k == C::WatchWrite, "same range again: kind replaced, no duplicate");
        check(m->cpu.watchRangeKind(0x20000, 0x2FFFF) == C::WatchWrite && m->cpu.watchRangeKind(0x20000, 0x20001) == 0,
              "kind lookup by exact bounds");
        m->cpu.clearWatchRange(0x20000, 0x2FFFF);
        check(m->cpu.watchRangeCount() == 0, "range removed");
        check(runStops(*m).empty(), "removed range never stops");
    }
    // Coexistence : la garde d'un octet et la plage partagent CHECK_WP.
    {
        auto m = boot(p);
        m->cpu.setWatchpoint(0x20010);
        m->cpu.setWatchRange(0x20000, 0x20001, C::WatchRead);
        m->cpu.clearWatchpoint(0x20010);          // la liste des gardes se vide…
        check(stopsAt(runStops(*m), {0x20000}), "removing the last guard keeps the range armed");
    }
    {
        auto m = boot(p);
        m->cpu.setWatchRange(0x20000, 0x20001, C::WatchRead);
        m->cpu.setWatchpoint(0x20011);
        m->cpu.clearWatchRange(0x20000, 0x20001); // …ou celle des plages
        const auto v = runStops(*m);
        check(stopsAt(v, {0x20010}) && !v[0].range, "removing the last range keeps the guard armed");
    }
    {
        auto m = boot(p);
        m->cpu.setWatchpoint(0x20011);
        m->cpu.setWatchRange(0x20000, 0x20001, C::WatchRead);
        const auto v = runStops(*m);
        check(stopsAt(v, {0x20000, 0x20010}) && v[0].range && !v[1].range, "guard and range both stop");
        m->cpu.clearAllWatchpoints();
        check(m->cpu.watchpointCount() == 0 && m->cpu.watchRangeCount() == 0, "Clear all removes guards and ranges");
    }
    // Reset du CPU : la plage reste armée (Debugger::reset resynchronise CHECK_WP).
    {
        auto m = boot(p);
        m->cpu.setWatchRange(0x20000, 0x20001, C::WatchRead);
        m->reset();
        check(stopsAt(runStops(*m), {0x20000}), "range survives a CPU reset");
    }
    // Drapeaux hôte hors état : même sauvegarde avec et sans plage ; chargée, la
    // session garde sa plage.
    {
        auto a = boot(p), b = boot(p);
        b->cpu.setWatchRange(0x40000, 0x4FFFF, C::WatchReadWrite);
        for (int i = 0; i < 2; ++i) { a->runFrame(); b->runFrame(); }
        std::vector<uint8_t> sa, sb;
        a->saveState(sa);
        b->saveState(sb);
        check(sa == sb, "save-state identical with and without a range");
        auto c = boot(p);
        c->cpu.setWatchRange(0x20000, 0x20001, C::WatchRead);
        std::vector<uint8_t> s0;
        auto fresh = boot(p);
        fresh->saveState(s0);
        check(c->loadState(s0.data(), s0.size()), "load a state");
        check(stopsAt(runStops(*c), {0x20000}), "a loaded state keeps the session's range armed");
    }
}

// Coût : le test d'une plage ne dépend pas de sa taille. Boucle serrée lecture +
// écriture à $30000, plage hors de portée (aucun arrêt) de 2 octets puis de 13,75 Mo.
// Contrôle DÉTERMINISTE : une plage est UNE entrée (aucune garde par octet, qui en ferait
// 14 M) et ne change rien à l'émulation. La durée n'est qu'affichée : comparée, elle a
// rougi une fois sous charge (Mac partagé avec un build, 2026-12-16).
struct CostRun { double ms; uint64_t cycles; uint32_t pc; int ranges, guards; };
CostRun timedFrames(uint32_t lo, uint32_t hi, int frames) {
    const Prog p = loopProgram();
    CostRun r{1e30, 0, 0, 0, 0};
    for (int rep = 0; rep < 3; ++rep) {
        auto m = boot(p);
        if (hi >= lo) m->cpu.setWatchRange(lo, hi, Cpu68k::WatchReadWrite);
        r.ranges = m->cpu.watchRangeCount();
        r.guards = m->cpu.watchpointCount();
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < frames; ++i) m->runFrame();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        check(!m->cpu.breakpointHit(), "cost bench: the far range never stops");
        r.ms = std::min(r.ms, ms);
        r.cycles = uint64_t(m->sched.now());
        r.pc = m->cpu.pc();
    }
    return r;
}

void testCost() {
    const int frames = 40;
    const CostRun none = timedFrames(1, 0, frames);
    const CostRun small = timedFrames(0x100000, 0x100001, frames);
    const CostRun big = timedFrames(0x040000, 0xDFFFFF, frames);   // 13,75 Mo (ni ROM ni E/S)
    std::printf("[watchrange] cost, %d frames of a read/write loop: none %.1f ms, 2-byte range %.1f ms, "
                "13.75 MB range %.1f ms (shown, not compared)\n", frames, none.ms, small.ms, big.ms);
    check(none.ranges == 0 && small.ranges == 1 && big.ranges == 1, "a 13.75 MB range is one entry, like a 2-byte range");
    check(none.guards == 0 && small.guards == 0 && big.guards == 0, "a range sets no per-byte guard");
    check(small.cycles == none.cycles && big.cycles == none.cycles && small.pc == none.pc && big.pc == none.pc,
          "a far range changes nothing in the emulation (same cycles, same PC)");
}

// Saisie commune au débogueur et à --watch (core/WatchSpec.hpp).
void testSpec() {
    namespace ws = neost::watchspec;
    ws::Spec s;
    check(ws::parse("$4C4", s) && !s.range && s.lo == 0x4C4 && s.hi == 0x4C4, "ADDR: one-byte guard");
    check(ws::parse("0x20000-0x2FFFF", s) && s.range && s.lo == 0x20000 && s.hi == 0x2FFFF && s.kind == 3,
          "LO-HI: range, read and write");
    check(ws::parse(" $2FFFF-$20000:w ", s) && s.range && s.lo == 0x20000 && s.hi == 0x2FFFF && s.kind == 2,
          "bounds reordered, write");
    check(ws::parse("ff8240-ff825f:r", s) && s.kind == 1 && s.lo == 0xFF8240, "bare hex, read");
    check(ws::parse("$10:rw", s) && s.range && s.lo == 0x10 && s.hi == 0x10 && s.kind == 3, "ADDR:rw is a typed range");
    ws::Spec keep;
    keep.lo = 7;
    check(!ws::parse("", keep) && !ws::parse("$-", keep) && !ws::parse("123456789", keep)
          && !ws::parse("$10:x", keep) && !ws::parse("$10-zz", keep) && keep.lo == 7,
          "malformed input refused, output untouched");
}

// ---- Chasse du 2026-11-30 ------------------------------------------------------------
// Machine à 68030 (TT, Falcon) sur ROM synthétique : le programme part de la ROM
// ($E00030), en superviseur, caches éteints au reset.
std::unique_ptr<Machine> boot030(MachineType mt, const std::vector<uint16_t>& code) {
    auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, mt);
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x0000); word(0x8000); word(0x00E0); word(0x0030);      // SSP $8000, PC $E00030
    at = 0x30;
    for (uint16_t w : code) word(w);
    m->bus.rom = rom; m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    m->reset();
    return m;
}

// D1 — sur TT et Falcon, un même octet a plusieurs adresses CPU ($FFFF8240 et
// $00FF8240 ; sur TT l'image ST en $FF000000). Le watchpoint les voit toutes, posé
// dans l'une ou l'autre écriture, et rapporte l'adresse réellement accédée.
void testAliases030() {
    using C = Cpu68k;
    const std::vector<uint16_t> code = {
        0x303C, 0x0777,                         // move.w #$777,d0
        0x33C0, 0xFFFF, 0x8240,                 // move.w d0,$FFFF8240
        0x33C0, 0x00FF, 0x8240,                 // move.w d0,$00FF8240
        0x3239, 0xFFFF, 0x8240,                 // move.w $FFFF8240,d1
        0x3439, 0x00FF, 0x8240,                 // move.w $00FF8240,d2
        0x33C0, 0xFF02, 0x0000,                 // move.w d0,$FF020000 (TT : image ST)
        0x33C0, 0x0002, 0x0000,                 // move.w d0,$00020000
        0x60FE,                                 // bra.s *
    };
    for (MachineType mt : {MachineType::Tt, MachineType::Falcon}) {
        const bool tt = mt == MachineType::Tt;
        const char* name = tt ? "TT" : "Falcon";
        char label[160];
        for (uint32_t base : {0x00FF8240u, 0xFFFF8240u}) {
            auto m = boot030(mt, code);
            check(m->cpu.setWatchRange(base, base + 1, C::WatchWrite), "D1: palette range accepted");
            const auto v = runStops(*m);
            std::snprintf(label, sizeof label, "D1 %s: range $%08X:w sees both writes, at the accessed address",
                          name, base);
            check(stopsAt(v, {0xFFFF8240u, 0x00FF8240u}), label);
        }
        {
            auto m = boot030(mt, code);
            m->cpu.setWatchpoint(0xFFFF8241u);
            const auto v = runStops(*m);
            std::snprintf(label, sizeof label, "D1 %s: one-byte guard sees the four accesses of both aliases", name);
            check(v.size() == 4, label);
        }
        if (tt) {
            auto m = boot030(mt, code);
            m->cpu.setWatchRange(0xFF020000u, 0xFF020001u, C::WatchWrite);
            check(stopsAt(runStops(*m), {0xFF020000u, 0x00020000u}), "D1 TT: the ST image at $FF000000 is the same RAM");
            uint32_t lo = 0, hi = 0; uint8_t k = 0;
            check(m->cpu.watchRangeByIndex(0, lo, hi, k) && lo == 0x20000 && hi == 0x20001,
                  "D1 TT: the range is held at its normalized address");
        }
    }
    // D3 — MOVES en espace programme (SFC = 2 ou 6) : une DONNÉE, vue par une plage
    // en lecture ; le flux d'instructions ne déclenche toujours pas.
    {
        const std::vector<uint16_t> moves = {
            0x7006,                             // moveq #6,d0 (programme superviseur)
            0x4E7B, 0x0000,                     // movec d0,sfc
            0x41F9, 0x0003, 0x0000,             // lea $30000,a0
            0x0E50, 0x1000,                     // moves.w (a0),d1
            0x60FE,
        };
        auto m = boot030(MachineType::Tt, moves);
        m->bus.write16(0x30000, 0xBEEF);
        m->cpu.setWatchRange(0x30000, 0x30001, C::WatchRead);
        const auto v = runStops(*m);
        check(stopsAt(v, {0x30000}) && (m->cpu.reg(1) & 0xFFFF) == 0xBEEF, "D3: MOVES program-space read is a READ");
        auto f = boot030(MachineType::Tt, moves);
        f->cpu.setWatchRange(0xE00030, 0xE0003F, C::WatchReadWrite);
        check(runStops(*f).empty(), "D3: the instruction stream still never hits a range");
    }
}

// D2 — une plage qui reboucle ou sort de l'espace d'adressage est refusée.
void testWrapRefused() {
    using C = Cpu68k;
    auto st = boot(accessProgram());
    check(!st->cpu.setWatchRange(0xFFFFF0, 0x1000010, C::WatchRead) && st->cpu.watchRangeCount() == 0,
          "D2 ST: a range across $FFFFFF is refused, nothing set");
    check(!st->cpu.setWatchRange(0, 0xFFFFFFFFu, C::WatchRead), "D2 ST: 0-FFFFFFFF exceeds the 24-bit space");
    check(st->cpu.setWatchRange(0xFFFF8240u, 0xFFFF8241u, C::WatchRead) && st->cpu.watchRangeKind(0xFF8240, 0xFF8241),
          "D2 ST: an 8-digit alias of one block is accepted and normalized");
    auto tt = boot030(MachineType::Tt, {0x60FE});
    check(!tt->cpu.setWatchRange(0xFEFFFFF0u, 0xFF000010u, C::WatchRead), "D2 TT: a range across $FF000000 is refused");
    check(tt->cpu.setWatchRange(0x00F00000u, 0x00FFFFFFu, C::WatchRead), "D2 TT: a plain 32-bit range is accepted");
}

// C6 — le mot que MOVEM (68000) lit en trop est une donnée en d16(PC) comme en (An).
void testMovemExtraRead() {
    Prog p;
    auto& b = p.bytes;
    auto word = [&](uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); };
    word(0x4CBA); word(0x0003); word(0x0006);   // movem.w table(pc),d0-d1  (table = $1000A)
    word(0x60FE);                               // bra.s *
    word(0x4E71);                               // (bourrage)
    word(0x1111); word(0x2222); word(0x3333);   // table à $1000A : 2 mots + le mot lu en trop
    auto m = boot(p);
    m->cpu.setWatchRange(0x1000E, 0x1000F, Cpu68k::WatchRead);
    check(stopsAt(runStops(*m), {0x1000E}), "C6: extra MOVEM word in d16(PC) form is a READ");
}

// A3 — « show code at » : symbole chargé d'abord, sinon hexadécimal STRICT.
void testAddressOrSymbol() {
    namespace ws = neost::watchspec;
    auto syms = [](const std::string& n, uint32_t& o) {
        if (n == "fade") { o = 0x12340; return true; }
        if (n == "start") { o = 0x20000; return true; }
        return false;
    };
    auto none = [](const std::string&, uint32_t&) { return false; };
    uint32_t a = 7;
    check(ws::parseAddressOrSymbol("fade", syms, a) && a == 0x12340, "A3: a loaded symbol beats the hex reading");
    check(ws::parseAddressOrSymbol("start", syms, a) && a == 0x20000, "A3: a symbol name is a symbol");
    a = 7;
    check(!ws::parseAddressOrSymbol("start", none, a) && a == 7, "A3: unknown name is not hex $0");
    check(!ws::parseAddressOrSymbol("fadeIn", none, a) && a == 7, "A3: unknown name is not its hex prefix $FADE");
    check(ws::parseAddressOrSymbol("fade1", syms, a) && a == 0xFADE1, "A3: all-hex text with no such symbol is hex");
    check(ws::parseAddressOrSymbol("fade", none, a) && a == 0xFADE, "A3: without such a symbol, all-hex text is hex");
    check(ws::parseAddressOrSymbol(" $fc0000 ", none, a) && a == 0xFC0000, "A3: $ prefix and spaces");
    check(!ws::parseAddressOrSymbol("123456789", none, a), "A3: nine digits refused");
    check(ws::parseHex("00E00000", a) && a == 0xE00000 && !ws::parseHex("12z", a), "A3: strict hex for breakpoints");
}

void testStepOver() {
    // JSR absolu long, touche la pile, revient devant MOVEQ #7,D0.
    Prog jsr;
    jsr.bytes = {0x4e,0xb9,0x00,0x01,0x00,0x0a, 0x70,0x07, 0x60,0xfe,
                 0x70,0x02, 0x4e,0x75};
    for (int stopInside = 0; stopInside < 3; ++stopInside) {
        auto m = boot(jsr);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x10000);
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x10000, "step over: stopped at JSR");
        if (stopInside == 0) cpu.setBreakpointCondition(0x10006, {0, Cpu68k::BreakCompare::Equal, 99});
        if (stopInside == 1) cpu.setBreakpoint(0x1000a);
        if (stopInside == 2) cpu.setWatchRange(0x7ffc, 0x7fff, Cpu68k::WatchWrite);
        check(cpu.beginStepOver(), "step over: armed for JSR");
        m->runFrame();
        if (stopInside) {
            check(cpu.breakpointHit() && cpu.pc() == 0x1000a
                  && cpu.breakpointHitIsWatch() == (stopInside == 2),
                  "step over: user breakpoint or watchpoint interrupts");
            cpu.clearBreakpointHit();
            m->runFrame();
            check(!cpu.breakpointHit() && cpu.pc() == 0x10008, "step over: interrupted request is gone");
        } else {
            check(cpu.breakpointHit() && cpu.pc() == 0x10006 && cpu.reg(0) == 2,
                  "step over: fall-through instruction has not run");
            check(!cpu.beginStepOver(), "step over: MOVEQ falls back to one step");
            m->stepInstruction();
            check(cpu.pc() == 0x10008 && cpu.reg(0) == 7, "step over: one normal instruction");
        }
        check(cpu.hasBreakpoint(0x10000), "step over: user breakpoint is kept");
    }

    // Le sous-programme rejoint le même BSR. Le premier retour à $10008
    // appartient à l'appel imbriqué, avec A7 encore inférieur à $8000.
    Prog recursive;
    recursive.bytes = {0x70,0x02, 0x60,0x02, 0x4e,0x71,
                       0x61,0x02, 0x4e,0x75, 0x53,0x00, 0x66,0xf8, 0x4e,0x75};
    auto m = boot(recursive);
    m->cpu.setBreakpoint(0x10006);
    m->runFrame();
    m->cpu.clearBreakpoint(0x10006);
    check(m->cpu.beginStepOver(), "step over: armed for BSR");
    m->runFrame();
    check(m->cpu.breakpointHit() && m->cpu.pc() == 0x10008 && m->cpu.reg(15) == 0x8000,
          "step over: recursive BSR waits for the original stack");

    // BSR vers l'instruction suivante, qui dépile son adresse (lecture du PC) : A7 ne
    // revient jamais à $8000. Le pas s'arrête à l'arrivée, sur MOVEA, A7 = $7FFC.
    Prog getPc;
    getPc.bytes = {0x61,0x00,0x00,0x02, 0x20,0x5f, 0x70,0x07, 0x60,0xfe};
    auto g = boot(getPc);
    g->cpu.setBreakpoint(0x10000);
    g->runFrame();
    g->cpu.clearBreakpoint(0x10000);
    check(g->cpu.beginStepOver(), "step over: armed for a BSR to the next instruction");
    g->runFrame();
    check(g->cpu.breakpointHit() && g->cpu.pc() == 0x10004 && g->cpu.reg(15) == 0x7ffc && g->cpu.reg(0) != 7,
          "step over: a call landing on its return address stops there");
}

void testStepOut() {
    // JSR ; MOVEQ #7,D0 ; boucle. Le sous-programme empile A6, réserve
    // 8 octets, appelle un second sous-programme, puis fait UNLK et RTS.
    Prog framedCall;
    framedCall.bytes = {
        0x4e,0xb9,0x00,0x01,0x00,0x0a, 0x70,0x07, 0x60,0xfe,
        0x4e,0x56,0xff,0xf8, 0x61,0x06, 0x70,0x02, 0x4e,0x5e, 0x4e,0x75,
        0x70,0x01, 0x4e,0x75
    };
    for (int guard = 0; guard < 3; ++guard) {
        auto m = boot(framedCall);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x1000e);
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x1000e && cpu.reg(15) == 0x7ff0,
              "step out: stopped inside a LINK frame");
        if (guard == 1) cpu.setBreakpoint(0x10016);
        if (guard == 2) cpu.setWatchRange(0x7ffc, 0x7fff, Cpu68k::WatchRead);
        check(cpu.beginStepOut(), "step out: armed with a breakpoint at the current PC");
        m->runFrame();
        if (guard == 1) {
            check(cpu.breakpointHit() && !cpu.breakpointHitIsWatch() && cpu.pc() == 0x10016,
                  "step out: inner breakpoint interrupts");
            cpu.clearBreakpointHit();
            m->runFrame();
            check(!cpu.breakpointHit() && cpu.pc() == 0x10008, "step out: interrupted request is gone");
        } else {
            if (cpu.pc() != 0x10006 || cpu.reg(0) != 2 || cpu.reg(15) != 0x8000)
                std::fprintf(stderr, "[step out] guard=%d hit=%d pc=%06x d0=%x sp=%x\n",
                             guard, cpu.breakpointHit(), cpu.pc(), cpu.reg(0), cpu.reg(15));
            check(cpu.breakpointHit() && cpu.pc() == 0x10006 && cpu.reg(0) == 2 && cpu.reg(15) == 0x8000,
                  "step out: skips nested return and stops before caller's next instruction");
            check(cpu.breakpointHitIsWatch() == (guard == 2),
                  "step out: stack watchpoint on the final RTS retains priority");
        }
        check(cpu.hasBreakpoint(0x1000e), "step out: user breakpoint is kept");
    }

    // Le sous-programme dépile sa propre adresse de retour, appelle un second
    // sous-programme (dont le RTS remonte A7 au-dessus du départ), puis revient par JMP (A0).
    // L'arrêt est au retour chez l'appelant, pas après le RTS imbriqué.
    Prog popThenCall;
    popThenCall.bytes = {
        0x4e,0xb9,0x00,0x01,0x00,0x0a, 0x70,0x07, 0x60,0xfe,
        0x20,0x5f, 0x61,0x04, 0x4e,0xd0, 0x4e,0x71, 0x70,0x02, 0x4e,0x75
    };
    {
        auto m = boot(popThenCall);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x1000a);
        m->runFrame();
        cpu.clearBreakpoint(0x1000a);
        check(cpu.breakpointHit() && cpu.reg(15) == 0x7ffc && cpu.beginStepOut(), "step out: armed before the pop");
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x10006 && cpu.reg(0) == 2 && cpu.reg(15) == 0x8000,
              "step out: a nested return after a pop is not the way out; JMP back to the caller is");
    }

    // Gestionnaire d'exception (TRAP #0) : RTE est le retour.
    Prog trapHandler;
    trapHandler.bytes = {
        0x21,0xfc,0x00,0x01,0x00,0x0e,0x00,0x80, 0x4e,0x40, 0x70,0x07, 0x60,0xfe,
        0x70,0x02, 0x4e,0x73
    };
    {
        auto m = boot(trapHandler);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x1000e);
        m->runFrame();
        cpu.clearBreakpoint(0x1000e);
        check(cpu.breakpointHit() && cpu.pc() == 0x1000e && cpu.beginStepOut(), "step out: armed in a TRAP handler");
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x1000a && cpu.reg(0) == 2 && cpu.reg(15) == 0x8000,
              "step out: RTE returns from an exception handler");
    }

    // Le sous-programme dépile sa propre adresse de retour, puis prend une exception
    // (TRAP #0, comme une IRQ) : le RTE de ce gestionnaire imbriqué remonte A7 au-dessus du
    // départ sans être la sortie. L'arrêt est au retour chez l'appelant, par JMP (A0).
    Prog popThenTrap;
    popThenTrap.bytes = {
        0x21,0xfc,0x00,0x01,0x00,0x1a,0x00,0x80,   // move.l #$1001a,$80.w
        0x4e,0xb9,0x00,0x01,0x00,0x12,             // jsr $10012
        0x70,0x07, 0x60,0xfe,                      // moveq #7,d0 ; bra.s *
        0x20,0x5f, 0x4e,0x40, 0x70,0x02, 0x4e,0xd0, // movea.l (sp)+,a0 ; trap #0 ; moveq #2,d0 ; jmp (a0)
        0x4e,0x73                                  // rte
    };
    {
        auto m = boot(popThenTrap);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x10012);
        m->runFrame();
        cpu.clearBreakpoint(0x10012);
        check(cpu.breakpointHit() && cpu.reg(15) == 0x7ffc && cpu.beginStepOut(), "step out: armed before a pop and a TRAP");
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x1000e && cpu.reg(0) == 2 && cpu.reg(15) == 0x8000,
              "step out: the RTE of an exception taken after a pop is not the way out");
    }

    // Même scénario avec une erreur d'adresse du 68000 : sa trame de groupe 0 fait 7 mots,
    // SR en 8(A7) et PC en 10(A7). Le gestionnaire retire les 8 octets de tête avant son RTE,
    // qui dépile alors SR et PC au-dessus de l'emplacement d'une trame à 3 mots.
    // [B] MC68000 User's Manual (M68000UM/AD rév. 8) § 6.3.9.1, figure 6-7 — trame de groupe 0.
    Prog popThenAddressError;
    popThenAddressError.bytes = {
        0x21,0xfc,0x00,0x01,0x00,0x1c,0x00,0x0c,   // move.l #$1001c,$c.w
        0x4e,0xb9,0x00,0x01,0x00,0x12,             // jsr $10012
        0x70,0x07, 0x60,0xfe,                      // moveq #7,d0 ; bra.s *
        0x20,0x5f, 0x32,0x38,0x00,0x01,            // movea.l (sp)+,a0 ; move.w $1.w,d1 (impair)
        0x70,0x02, 0x4e,0xd0,                      // moveq #2,d0 ; jmp (a0)
        0x50,0x8f,                                 // addq.l #8,sp
        0x2f,0x7c,0x00,0x01,0x00,0x18,0x00,0x02,   // move.l #$10018,2(sp)
        0x4e,0x73                                  // rte
    };
    {
        auto m = boot(popThenAddressError);
        auto& cpu = m->cpu;
        cpu.setBreakpoint(0x10012);
        m->runFrame();
        cpu.clearBreakpoint(0x10012);
        check(cpu.breakpointHit() && cpu.reg(15) == 0x7ffc && cpu.beginStepOut(),
              "step out: armed before a pop and an address error");
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == 0x1000e && cpu.reg(0) == 2 && cpu.reg(15) == 0x8000,
              "step out: the RTE of a 68000 group 0 handler after a pop is not the way out");
    }
}

void testConditionalBreakpoint() {
    using Compare = Cpu68k::BreakCompare;
    constexpr uint32_t loop = 0x10002;
    // moveq #-2,d0 ; loop: addq.l #1,d0 ; bra.s loop.
    Prog count;
    count.bytes = {0x70,0xfe, 0x52,0x80, 0x60,0xfc};
    struct Probe { Compare op; uint32_t value, expected; };
    for (const Probe& p : {
        Probe{Compare::Equal, 2, 2},
        Probe{Compare::NotEqual, 0xfffffffeu, 0xffffffffu},
        Probe{Compare::Less, 1, 0},
        Probe{Compare::LessEqual, 0, 0},
        Probe{Compare::Greater, 0xfffffffeu, 0xffffffffu},
        Probe{Compare::GreaterEqual, 0xffffffffu, 0xffffffffu}
    }) {
        auto m = boot(count);
        auto& cpu = m->cpu;
        check(cpu.setBreakpointCondition(loop | 0xff000000u, {0, p.op, p.value}),
              "conditional breakpoint: install on a 24-bit alias");
        m->runFrame();
        check(cpu.breakpointHit() && cpu.pc() == loop && cpu.reg(0) == p.expected,
              "conditional breakpoint: first matching pass before increment");
    }

    auto m = boot(count);
    auto& cpu = m->cpu;
    check(cpu.setBreakpointCondition(loop, {15, Compare::Equal, 0x8000}),
          "conditional breakpoint: A7 comparison");
    check(!cpu.setBreakpointCondition(loop, {16, Compare::Equal, 0}),
          "conditional breakpoint: invalid register rejected");
    m->runFrame();
    check(cpu.breakpointHit() && cpu.reg(0) == 0xfffffffeu, "conditional breakpoint: A7 hits");
    cpu.clearBreakpointHit();
    m->runFrame();
    check(cpu.breakpointHit() && cpu.reg(0) == 0xffffffffu,
          "conditional breakpoint: resume skips only one pass");
    cpu.setBreakpointCondition(loop, {0, Compare::Equal, 100});
    cpu.runToAddress(loop);
    m->runFrame();
    check(cpu.breakpointHit() && cpu.pc() == loop && cpu.reg(0) == 0,
          "conditional breakpoint: Run to address uses its own stop");
    Cpu68k::BreakCondition stored{};
    check(cpu.breakpointCondition(loop, stored) && stored.value == 100,
          "conditional breakpoint: temporary stop preserves condition");
    cpu.clearBreakpointCondition(loop);
    check(cpu.hasBreakpoint(loop) && !cpu.breakpointCondition(loop, stored),
          "conditional breakpoint: removing condition keeps breakpoint");
    cpu.setBreakpointCondition(loop, {0, Compare::Equal, 100});
    cpu.clearAllBreakpoints();
    check(!cpu.hasBreakpoint(loop) && !cpu.breakpointCondition(loop, stored),
          "conditional breakpoint: clearing all also clears conditions");
    cpu.setBreakpointCondition(loop, {0, Compare::Equal, 100});
    cpu.clearBreakpoint(loop);
    check(!cpu.hasBreakpoint(loop) && !cpu.breakpointCondition(loop, stored),
          "conditional breakpoint: deletion clears its condition");
}

void testMemorySearch() {
    using neost::MemoryPattern;
    const auto text = MemoryPattern::parse("ABA", false);
    const auto hex = MemoryPattern::parse("4? ?? 4a", true);
    auto peek = [](uint32_t addr, uint8_t& value) {
        if (addr >= 6) return false;
        value = "ABABAJ"[addr];
        return true;
    };
    check(text && text->find(0, 6, peek) == 0 && text->find(1, 6, peek) == 2,
          "memory search: overlapping matches");
    check(hex && hex->find(0, 6, peek) == 3, "memory search: masked nibbles");
    check(hex && !hex->find(0, 6, [&](uint32_t a, uint8_t& v) { return a != 4 && peek(a, v); }),
          "memory search: wildcard cannot cross unmapped memory");
    auto fill = [](uint32_t, uint8_t& v) { v = 0xff; return true; };
    const auto full = MemoryPattern::parse(std::string(128, 'F'), true);
    check(full && full->find(0xffffffc0, 1ull << 32, fill) == 0xffffffc0 &&
          !full->find(0xffffffc1, 1ull << 32, fill), "memory search: final 64 bytes");
    for (auto bad : {"", "  ", "4 E", "001", "0g"})
        check(!MemoryPattern::parse(bad, true), "memory search: malformed hex");
    check(!MemoryPattern::parse(std::string(65, 'A'), false), "memory search: text too long");
}

}  // namespace

int testWatchRanges() {
    g_checks = g_failures = 0;
    testStepOver();
    testStepOut();
    testConditionalBreakpoint();
    testMemorySearch();
    testSpec();
    testKinds();
    testBounds();
    testStreams();
    testListAndGuards();
    testAliases030();
    testWrapRefused();
    testMovemExtraRead();
    testAddressOrSymbol();
    testCost();
    std::printf("[watchrange] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
