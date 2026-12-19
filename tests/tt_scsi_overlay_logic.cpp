// =============================================================================
//  tt_scsi_overlay_logic.cpp — calque d'écriture et base des disques SCSI du TT dans l'état
//  autonome (Acsi::DiskBase, Machine::saveStateWithMedia), conduits par les registres du
//  NCR 5380 ; sans ROM de TOS.
//
//  Un état désigne le disque entier : repris dans une autre session, chez un autre joueur ou
//  au milieu d'un transfert, il rend le même. Un état par référence (StateBases::Reference)
//  est refusé là où sa base n'est pas connue, sans toucher à la session.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
using Bytes = std::vector<uint8_t>;
using Bases = Machine::StateBases;

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (ok) return;
    ++g_failures;
    std::fprintf(stderr, "[tt-scsi-overlay] FAIL %s\n", what);
}

Bytes readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(f), {});
}
void writeAll(const fs::path& p, const Bytes& b) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
}
Bytes sector(uint8_t v) { return Bytes(512, v); }

// Un TT sans TOS (vecteurs et bra.s * dans une ROM vide), son disque en cible 0.
struct Tt {
    std::unique_ptr<Machine> m;
    bool based = false;
    Tt(const fs::path& copy, const fs::path& original) {
        m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        m->bus.rom.assign(512u << 10, 0);
        m->bus.romBase = 0xE00000;
        const uint8_t vectors[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};
        std::copy(std::begin(vectors), std::end(vectors), m->bus.rom.begin());
        m->bus.ttScsi.setWriteOverlay(true);
        const bool mounted = m->bus.ttScsi.mount(copy.string());
        based = mounted && (original.empty() ? m->bus.ttScsi.setOverlayStandalone()
                                             : m->bus.ttScsi.setOverlayOrigin(original.string()));
        m->reset();
    }
    // [B] NCR5380 Design Manual §6 et §9 : sélection puis transferts octet par octet (REQ/ACK).
    void reg(unsigned n, uint8_t v) { m->bus.ttScsi.write(m->bus, 0xFF8781u + 2 * n, v); }
    uint8_t reg(unsigned n) { return m->bus.ttScsi.read(m->bus, 0xFF8781u + 2 * n); }
    void out(uint8_t v) { reg(0, v); reg(1, 0x11); reg(1, 0x01); }
    uint8_t in() { const uint8_t v = reg(0); reg(1, 0x10); reg(1, 0); return v; }
    void command(std::initializer_list<uint8_t> cdb) {
        reg(0, 0x81);          // initiateur 7, cible 0
        reg(1, 0x05);          // données sur le bus, SEL
        reg(1, 0x01);          // SEL relâché : phase COMMAND
        for (uint8_t b : cdb) out(b);
    }
    uint8_t finish() { reg(1, 0); const uint8_t st = in(); in(); return st; }   // STATUS, MESSAGE IN
    bool write(uint32_t lba, const Bytes& data) {
        command({0x0A, uint8_t(lba >> 16), uint8_t(lba >> 8), uint8_t(lba), 1, 0});
        for (uint8_t b : data) out(b);
        return finish() == 0;
    }
    Bytes read(uint32_t lba) {
        command({0x08, uint8_t(lba >> 16), uint8_t(lba >> 8), uint8_t(lba), 1, 0});
        reg(1, 0);
        Bytes got;
        for (int i = 0; i < 512; ++i) got.push_back(in());
        if (finish() != 0) got.clear();
        return got;
    }
    Bytes save(Bases bases = Bases::Inline) {
        Bytes st;
        if (!m->saveStateWithMedia(st, bases)) st.clear();
        return st;
    }
    bool load(const Bytes& st) { return m->loadStateWithMedia(st.data(), st.size()); }
};
}  // namespace

int testTtScsiOverlay() {
    g_checks = g_failures = 0;
    fs::path root;
    bool made = false;
    for (int n = 0; n < 1000 && !made; ++n) {
        root = neost::testtmp::root() / ("neost-tt-scsi-overlay-" + std::to_string(n));
        std::error_code ec;
        made = fs::create_directory(root, ec);
        if (ec) break;
    }
    if (!made) return 1;
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code ec; fs::remove_all(p, ec); } } cleanup{root};

    // Même nom de copie pour les deux joueurs : l'empreinte d'en-tête hache le nom.
    const fs::path original = root / "game.scsi", copy = root / "a" / "img.scsi", other = root / "b" / "img.scsi";
    Bytes pristine(1u << 20, 0);
    pristine[510] = 0x55;
    pristine[511] = 0xAA;
    writeAll(original, pristine);
    for (const auto& p : {copy, other}) { fs::create_directories(p.parent_path()); writeAll(p, pristine); }

    Bytes first;                                     // session 1 : secteur 1000 = $AA
    {
        Tt t(copy, original);
        check(t.based, "origin read");
        check(t.write(1000, sector(0xAA)) && t.read(1000) == sector(0xAA), "write and read back through the 5380");
        check(readAll(copy) == pristine, "the host file is written only at unmount");
        first = t.save();
        check(!first.empty(), "state with an overlay");
    }
    Bytes afterFirst = pristine;
    std::fill(afterFirst.begin() + 1000 * 512, afterFirst.begin() + 1001 * 512, uint8_t(0xAA));
    check(readAll(copy) == afterFirst, "overlay flushed at unmount");

    Bytes second, reference, partial;                // session 2 : secteur 1001 = $BB
    {
        Tt t(copy, original);
        partial = t.save();
        check(t.write(1001, sector(0xBB)), "second session write");
        second = t.save();
        reference = t.save(Bases::Reference);
        check(reference.size() + 512 < second.size(), "a reference state does not carry the base");
        Bytes deferred = t.save(Bases::Deferred);
        const std::size_t end = deferred.size();
        deferred.resize(end + t.m->stateBasesBytes());
        t.m->writeStateBases(deferred.data() + end);
        check(deferred == second, "deferred bases give the inline state");
        check(t.load(first), "state of the previous session");
        check(t.read(1000) == sector(0xAA) && t.read(1001) == sector(0), "disk of the first session");
        check(t.load(reference) && t.read(1001) == sector(0xBB), "reference state, its base known to the session");
        check(t.load(first), "back to the first session");
    }
    check(readAll(copy) == afterFirst, "unmounted as the loaded state had it");

    {                                                // état d'une base vide sur une copie installée
        Tt t(copy, original);
        Tt fresh(other, original);
        const Bytes empty = fresh.save();
        check(t.load(empty) && t.read(1000) == sector(0), "state from before any installation");
        check(t.write(1002, sector(0xCC)), "write over the older disk");
        const Bytes mixed = t.save();
        check(fresh.load(mixed) && fresh.read(1002) == sector(0xCC) && fresh.read(1000) == sector(0),
              "its state carries that disk");
        check(t.load(second) && t.read(1000) == sector(0xAA) && t.read(1001) == sector(0xBB) && t.read(1002) == sector(0),
              "later state again");
        check(t.load(first), "first session again");
    }
    check(readAll(copy) == afterFirst, "copy unchanged after the round trips");

    {                                                // autre joueur, autre installation
        Bytes mine = pristine;
        std::fill(mine.begin() + 1000 * 512, mine.begin() + 1001 * 512, uint8_t(0x11));
        std::fill(mine.begin() + 1500 * 512, mine.begin() + 1501 * 512, uint8_t(0x22));
        writeAll(other, mine);
        Tt g(other, original);
        const Bytes before = g.save();
        check(!g.load(reference), "reference state of another player refused");
        check(g.save() == before && g.read(1500) == sector(0x22), "a refused state leaves the disk");
        Bytes forged = second;
        forged[forged.size() - 4 - 100] ^= 0xFF;     // dans la base, hors CRC
        const Bytes now = g.save();                  // les lectures ont changé les registres du 5380
        check(!g.load(forged), "damaged base refused");
        check(g.save() == now, "a damaged base leaves the session");
        check(g.load(second), "state of another player");
        check(g.save() == second, "same state as the other player");
        check(g.read(1000) == sector(0xAA) && g.read(1001) == sector(0xBB) && g.read(1500) == sector(0),
              "the state's disk, none of mine");
        check(g.load(before) && g.read(1500) == sector(0x22), "back to my own state");
        check(g.load(second), "and again");
    }
    Bytes afterSecond = afterFirst;
    std::fill(afterSecond.begin() + 1001 * 512, afterSecond.begin() + 1002 * 512, uint8_t(0xBB));
    check(readAll(other) == afterSecond, "the other player's copy is the state's disk");

    {                                                // Machine reconstruite dans la session
        auto t = std::make_unique<Tt>(copy, original);
        const Bytes local = t->save(Bases::Reference);
        check(t->write(1003, sector(0xDD)), "write before the restart");
        const auto bases = t->m->bus.ttScsi.disks().bases();
        t.reset();
        Tt again(copy, original);
        check(!again.load(local), "base forgotten: refused");
        again.m->bus.ttScsi.disks().rememberBases(bases);
        check(again.load(local) && again.read(1003) == sector(0), "base remembered across the restart");
        check(again.load(first), "first session");
    }
    check(readAll(copy) == afterFirst, "restart undone on the disk too");

    {                                                // état pris au milieu d'un secteur écrit
        Tt t(copy, original);
        t.command({0x0A, 0, 0x03, 0xEC, 1, 0});      // LBA 1004
        for (int i = 0; i < 200; ++i) t.out(0xEE);
        const Bytes mid = t.save();
        check(!mid.empty(), "state in DATA OUT");
        for (int i = 200; i < 512; ++i) t.out(0xEE);
        check(t.finish() == 0 && t.read(1004) == sector(0xEE), "transfer finished");
        check(t.load(mid), "state in DATA OUT loaded");
        for (int i = 200; i < 512; ++i) t.out(0xEF);
        check(t.finish() == 0, "transfer finished from the state");
        Bytes want = sector(0xEF);
        std::fill(want.begin(), want.begin() + 200, uint8_t(0xEE));
        check(t.read(1004) == want, "sector completed from the state");
        check(t.load(partial) && t.read(1004) == sector(0), "state before the transfer");
    }
    check(readAll(copy) == afterFirst, "unfinished transfer left nothing");

    {                                                // sans original : ce contenu seulement
        Bytes st;
        {
            Tt t(copy, {});
            check(t.based, "standalone base");
            st = t.save();
            check(t.load(st), "same content");
        }
        {
            Tt t(copy, {});
            check(t.load(st), "same content, next session");
            check(!t.load(second), "state with another base refused");
            check(t.write(1005, sector(0x55)), "standalone write");
        }
        Tt t(copy, {});
        check(!t.load(st), "changed content: refused");
        check(t.read(1005) == sector(0x55), "a refused state leaves the disk");
    }
    if (!g_failures) std::printf("[tt-scsi-overlay] %d OK\n", g_checks);
    return g_failures;
}
