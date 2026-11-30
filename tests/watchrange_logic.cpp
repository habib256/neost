// Watchpoints de PLAGE typés (Cpu68k::setWatchRange, liste WatchRanges du patch
// Moira, cf. extern/moira/NEOST_VENDOR.md). Un 68000 réel sur une ROM synthétique
// exécute une suite d'accès connus ; chaque cas compte les arrêts et leurs adresses :
// lecture seule contre écriture, bornes exclues et incluses, accès mot ou long à
// cheval sur une borne, donnée relative au PC (lecture) contre prélectures (jamais),
// grande plage sans coût proportionnel, suppression, coexistence avec les gardes
// d'un octet (drapeau CHECK_WP partagé), drapeaux hôte hors état sauvegardé.
#include "core/Machine.hpp"
#include "core/WatchSpec.hpp"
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
double timedFrames(uint32_t lo, uint32_t hi, int frames) {
    const Prog p = loopProgram();
    double best = 1e30;
    for (int rep = 0; rep < 3; ++rep) {
        auto m = boot(p);
        if (hi >= lo) m->cpu.setWatchRange(lo, hi, Cpu68k::WatchReadWrite);
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < frames; ++i) m->runFrame();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        check(!m->cpu.breakpointHit(), "cost bench: the far range never stops");
        best = std::min(best, ms);
    }
    return best;
}

void testCost() {
    const int frames = 40;
    const double none = timedFrames(1, 0, frames);
    const double small = timedFrames(0x100000, 0x100001, frames);
    const double big = timedFrames(0x040000, 0xDFFFFF, frames);   // 13,75 Mo (ni ROM ni E/S)
    std::printf("[watchrange] cost, %d frames of a read/write loop: none %.1f ms, 2-byte range %.1f ms, "
                "13.75 MB range %.1f ms\n", frames, none, small, big);
    // Même coût, marge large pour le bruit de l'hôte — une garde par octet en ferait 14 M.
    check(big < small * 1.5 + 2.0, "a 13.75 MB range costs what a 2-byte range costs");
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

}  // namespace

int testWatchRanges() {
    g_checks = g_failures = 0;
    testSpec();
    testKinds();
    testBounds();
    testStreams();
    testListAndGuards();
    testCost();
    std::printf("[watchrange] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
