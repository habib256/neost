// Garde des états GEMDOS : le CONTENU des fichiers ouverts (io/GemdosContent.hpp).
//  · un fichier réécrit à taille égale garde sa date (le TOS garde celle de l'entrée, cf.
//    GemdosHd::gemWrite) : l'état d'une autre session, ou le fichier changé hors de l'invité
//    puis redaté, sont refusés, la session intacte et le fichier nommé ;
//  · retour arrière et exécution anticipée de la MÊME session, dont les écritures de l'invité
//    ont éloigné le fichier : acceptés comme avant, un journal par fichier ;
//  · coût : un fichier n'est lu en entier qu'une fois, puis par blocs touchés.
// Les refus échouent sans le correctif.
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/StateArchive.hpp"
#include "io/GemdosContent.hpp"
#include "util/Log.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

int g_failures = 0, g_checks = 0;
void eq(const char* label, int64_t got, int64_t expected) {
    ++g_checks;
    if (got == expected) return;
    ++g_failures;
    std::fprintf(stderr, "[gemdos-content] FAIL %s: %lld != %lld\n", label, (long long)got, (long long)expected);
}

struct Rig {
    std::unique_ptr<Machine> machine = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
    Bus& bus = machine->bus;
    Cpu68k& cpu = machine->cpu;
    GemdosHd& hd = machine->gemdos;
    explicit Rig(const fs::path& root) {
        bus.rom.assign(0x30000, 0); bus.romBase = 0xE00000;
        const uint8_t program[] = {0,1,0,0, 0,0xE0,0,8, 0x60,0xFE};
        std::copy(std::begin(program), std::end(program), bus.rom.begin());
        hd.setDirectory(root.string()); machine->reset(); machine->runFrame();
        machine->freezeHostClocks();
        bus.write32(0x4F2, 0x2000); bus.write32(0x2028, 0x2200);
        bus.write32(0x2200, 0x2400); bus.write32(0x2420, 0x2800);
        hd.handleOpcode(10);
    }
    struct Arg { uint32_t value; bool isLong; };
    static Arg w(uint32_t v) { return {v, false}; }
    static Arg l(uint32_t v) { return {v, true}; }
    uint32_t text(const std::string& s, uint32_t at = 0x3000) {
        for (std::size_t i = 0; i <= s.size(); ++i) bus.write8(at + uint32_t(i), i < s.size() ? uint8_t(s[i]) : 0);
        return at;
    }
    int call(int op, std::initializer_list<Arg> args) {
        cpu.setReg(15, 0x1000); cpu.setSr(0x2700);
        bus.write16(0x1000, 0x2700); bus.write32(0x1002, 0x2000); bus.write16(0x1006, uint16_t(op));
        uint32_t at = 0x1008;
        for (const Arg& a : args) {
            if (a.isLong) { bus.write32(at, a.value); at += 4; } else { bus.write16(at, uint16_t(a.value)); at += 2; }
        }
        hd.handleOpcode(8);
        return int32_t(cpu.reg(0));
    }
    int open(const std::string& s, int mode = 2)   { return call(0x3D, {l(text("C:\\" + s)), w(uint32_t(mode))}); }
    int create(const std::string& s, int attr = 0) { return call(0x3C, {l(text("C:\\" + s)), w(uint32_t(attr))}); }
    int close(int h)                               { return call(0x3E, {w(uint32_t(h))}); }
    int remove(const std::string& s)               { return call(0x41, {l(text("C:\\" + s))}); }
    int rename(const std::string& a, const std::string& b) { return call(0x56, {w(0), l(text("C:\\" + a)), l(text("C:\\" + b, 0x3400))}); }
    int seek(int h, int at)                        { return call(0x42, {l(uint32_t(at)), w(uint32_t(h)), w(0)}); }
    int write(int h, const std::string& s)         { return call(0x40, {w(uint32_t(h)), l(uint32_t(s.size())), l(text(s, 0x4000))}); }
    int read(int h)                                { bus.write8(0x5000, 0); const int n = call(0x3F, {w(uint32_t(h)), l(1), l(0x5000)});
                                                     return n == 1 ? bus.read8(0x5000) : -1; }
    Bytes save() { Bytes s; machine->saveState(s); return s; }
    bool load(const Bytes& s) { return machine->loadState(s.data(), s.size()); }
};

void put(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary | std::ios::trunc) << s; }
std::string get(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
// Réécrit hors de l'invité, puis remet la date.
void rewriteKeepingDate(const fs::path& p, const std::string& s) {
    const auto t = fs::last_write_time(p);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));   // date de changement : pas fin d'horloge
    put(p, s);
    fs::last_write_time(p, t);
}

struct Lines {
    std::string all;
    Lines() { neost::log::setSink([](const char* t, void* u) { static_cast<Lines*>(u)->all += t; }, this); }
    ~Lines() { neost::log::setSink(nullptr); }
    int count(const std::string& what) const {
        int n = 0;
        for (std::size_t p = all.find(what); p != std::string::npos; p = all.find(what, p + 1)) ++n;
        return n;
    }
};

void sessions(const fs::path& root) {
    const fs::path file = root / "A.TXT";
    // État d'une autre session : accepté sur le même contenu, refusé sur un autre.
    {
        put(file, "abcdef");
        Rig first(root);
        const int h = first.open("A.TXT");
        first.seek(h, 2);
        const Bytes state = first.save();
        eq("état sauvé", state.empty(), false);
        { Rig same(root); eq("autre session, même contenu", same.load(state), true); eq("position", same.read(h), 'c'); }
        first.seek(h, 0); first.write(h, "XYZ");                  // taille et date inchangées
        Rig other(root);
        put(root / "B.TXT", "uvw");
        const int mine = other.open("B.TXT");
        eq("B ouvert", other.read(mine), 'u');
        other.bus.write32(0x6000, 0x12345678);
        Lines lines;
        eq("autre session, contenu réécrit : refusé", other.load(state), false);
        eq("fichier nommé", lines.count("rewritten since the state was saved") == 1 && lines.count("A.TXT") >= 1, true);
        eq("session intacte, RAM", other.bus.peek16(0x6000), 0x1234);
        eq("session intacte, handle", other.read(mine), 'v');
        eq("fichier de l'hôte non touché", get(file) == "XYZdef", true);
    }
    // Retour arrière de la même session, fermé et rouvert entre-temps compris.
    {
        put(file, "abcdef");
        Rig r(root);
        int h = r.open("A.TXT");
        const Bytes state = r.save();
        r.write(h, "XYZ");
        Lines lines;
        eq("retour arrière", r.load(state), true);
        eq("position rendue, contenu gardé", r.read(h), 'X');
        r.close(h); h = r.open("A.TXT"); r.write(h, "123"); r.close(h);
        eq("retour arrière après fermeture et réouverture", r.load(state), true);
        eq("contenu présent", r.read(h), '1');
        eq("un journal par fichier", lines.count("do not go back in time"), 1);
        // L'état du contenu présent sert aussi ailleurs.
        const Bytes now = r.save();
        Rig other(root);
        eq("état du contenu présent, autre session", other.load(now), true);
        // ... puis cette autre session y revient après ses propres écritures.
        other.seek(h, 0); other.write(h, "789");
        eq("état chargé puis rejoué", other.load(now), true);
        eq("état jamais vu par cette session", other.load(state), false);
    }
#if !defined(_WIN32)
    // Réécrit hors de l'invité pendant la session, date remise : refusé (date de changement).
    {
        put(file, "abcdef");
        Rig r(root);
        const int h = r.open("A.TXT");
        const Bytes before = r.save();
        r.write(h, "XYZ");
        const Bytes after = r.save();
        rewriteKeepingDate(file, "QQQQQQ");
        eq("réécrit dehors : état présent refusé", r.load(after), false);
        eq("réécrit dehors : état ancien refusé", r.load(before), false);
        rewriteKeepingDate(file, "abcdef");                       // rétabli tel qu'à la sauvegarde
        eq("rétabli : état de ce contenu accepté", r.load(before), true);
        eq("rétabli : l'autre reste refusé", r.load(after), false);
        // Droits ou date de changement touchés dehors, contenu intact : rien ne change.
        fs::permissions(file, fs::perms::others_read, fs::perm_options::remove);
        eq("droits changés dehors", r.load(before), true);
    }
#endif
}

void runAhead(const fs::path& root) {
    const fs::path file = root / "SCORE.DAT";
    put(file, std::string(20000, 'a'));
    Rig r(root);
    const int h = r.open("SCORE.DAT");
    r.call(0x46, {Rig::w(1), Rig::w(uint32_t(h))});               // Fforce(1), puis deux Fdup
    const int dup = r.call(0x45, {Rig::w(1)});
    eq("Fdup", dup > h, true);
    Lines lines;
    int refused = 0, wrong = 0;
    for (int frame = 0; frame < 300; ++frame) {
        r.seek(h, (frame * 37) % 19000);                          // la trame réelle
        r.write(dup, "frame" + std::to_string(1000 + frame));
        const Bytes real = r.save();                              // anticipation : sauve, joue, reprend
        r.seek(h, (frame * 91) % 19000);
        r.write(h, "ahead" + std::to_string(5000 + frame));
        if (!r.load(real)) ++refused;
        if (r.call(0x42, {Rig::l(0), Rig::w(uint32_t(dup)), Rig::w(1)}) != (frame * 37) % 19000 + 9) ++wrong;
    }
    eq("anticipation : aucun refus", refused, 0);
    eq("anticipation : position partagée rendue", wrong, 0);
    eq("anticipation : un journal", lines.count("do not go back in time"), 1);
    eq("anticipation : taille", int64_t(fs::file_size(file)), 20000);
}

void otherPaths(const fs::path& root) {
    // Fichier en lecture seule ouvert en écriture (reprise par droit provisoire).
    {
        Rig r(root);
        const int h = r.create("RO.TXT", 1);
        r.write(h, "abc");
        const Bytes state = r.save();
        r.seek(h, 0); r.write(h, "xyz");
        bool ok = true;
        for (int i = 0; i < 5; ++i) ok = ok && r.load(state);
        eq("lecture seule : reprises", ok, true);
        r.close(h);
        std::error_code ec;
        fs::permissions(root / "RO.TXT", fs::perms::owner_all, ec);
    }
    // Détruit puis recréé par l'invité ; renommé et remis.
    {
        Rig r(root);
        r.machine->ikbd.setClock(26, 1, 1, 12, 0, 0);
        int h = r.create("D.TXT");
        r.write(h, "one");
        const Bytes state = r.save();
        r.close(h); r.remove("D.TXT");
        eq("détruit : refusé", r.load(state), false);
        h = r.create("D.TXT"); r.write(h, "two"); r.close(h);
        fs::last_write_time(root / "D.TXT", fs::last_write_time(root / "D.TXT"));
        eq("recréé par l'invité : reprise", r.load(state), true);
        r.close(h);
        eq("renommé", r.rename("D.TXT", "E.TXT"), 0);
        eq("renommé : refusé", r.load(state), false);
        eq("remis", r.rename("E.TXT", "D.TXT"), 0);
        eq("remis : reprise", r.load(state), true);
    }
    // Fdatime sur un fichier ouvert, puis écriture : la date posée est rendue avec l'état.
    {
        put(root / "T.TXT", "abc");
        Rig r(root);
        const int h = r.open("T.TXT");
        r.bus.write16(0x7000, 12 << 11); r.bus.write16(0x7002, (20 << 9) | (3 << 5) | 4);
        eq("Fdatime", r.call(0x57, {Rig::l(0x7000), Rig::w(uint32_t(h)), Rig::w(1)}), 0);
        const Bytes state = r.save();
        r.write(h, "xyz");
        eq("Fdatime : reprise", r.load(state), true);
        r.close(h);
    }
    // --gemdos-ro : rien ne s'écrit, l'état se reprend ; réécrit dehors, refusé.
    {
        put(root / "P.TXT", "abc");
        Rig r(root);
        r.hd.setWriteProtect(true);
        const int h = r.open("P.TXT", 0);
        const Bytes state = r.save();
        eq("lecteur protégé : écriture refusée", r.write(h, "x") < 0, true);
        eq("lecteur protégé : reprise", r.load(state), true);
        rewriteKeepingDate(root / "P.TXT", "xyz");
        Rig other(root);
        other.hd.setWriteProtect(true);
        eq("lecteur protégé, réécrit dehors : refusé", other.load(state), false);
    }
    // Essai à blanc : lu et jugé, rien d'engagé.
    {
        put(root / "A.TXT", "abcdef");
        Rig r(root);
        const int h = r.open("A.TXT");
        r.seek(h, 1);
        Bytes component;
        { StateArchive out = StateArchive::saver(component); r.hd.serialize(out); }
        r.seek(h, 4);
        StateArchive trial = StateArchive::trialLoader(component.data(), component.size());
        r.hd.serialize(trial);
        eq("essai accepté", trial.ok(), true);
        eq("essai : position de la session", r.read(h), 'e');
        rewriteKeepingDate(root / "A.TXT", "ghijkl");
        Rig other(root);
        StateArchive refused = StateArchive::trialLoader(component.data(), component.size());
        other.hd.serialize(refused);
        eq("essai refusé", refused.ok(), false);
    }
}

// Le suivi seul : coût, et empreinte incrémentale égale à celle d'une lecture entière.
void tracking(const fs::path& root) {
    const fs::path path = root / "BIG.DAT";
    const std::string name = path.string();
    std::string data(10u << 20, '\0');
    uint32_t x = 0x12345678;
    for (char& c : data) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; c = char(x); }
    put(path, data);
    std::FILE* fp = std::fopen(name.c_str(), "rb+");
    GemdosContent t;
    uint64_t h0 = 0, h = 0;
    eq("10 Mo lus", t.hash(name, fp, h0), true);
    eq("10 Mo : une lecture", int64_t(t.bytesRead()), 10 << 20);
    for (int i = 0; i < 1000; ++i) t.hash(name, fp, h);
    eq("mille sauvegardes : aucune relecture", int64_t(t.bytesRead()), 10 << 20);
    eq("même empreinte", h == h0, true);
    auto guestWrite = [&](int64_t at, const std::string& s) {
        const GemdosContent::GuestEdit edit(t, name);
        std::fseek(fp, long(at), SEEK_SET);
        std::fwrite(s.data(), 1, s.size(), fp);
        std::fflush(fp);
        t.wrote(name, at, int64_t(s.size()));
    };
    uint64_t before = t.bytesRead();
    guestWrite(5000000, "hello");
    t.hash(name, fp, h);
    eq("une écriture : un bloc", int64_t(t.bytesRead() - before), 4096);
    eq("empreinte changée", h != h0, true);
    guestWrite(5000000, data.substr(5000000, 5));
    t.hash(name, fp, h);
    eq("contenu rendu, empreinte rendue", h == h0, true);
    // Écritures de tailles et de places quelconques, allongements compris.
    int differs = 0;
    int64_t size = int64_t(data.size());
    for (int i = 0; i < 60; ++i) {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        const std::string s(1 + x % 9000, char(i));
        const int64_t at = i % 3 == 0 ? size : int64_t(x >> 8) % (size - 10000);
        guestWrite(at, s);
        size = std::max(size, at + int64_t(s.size()));
        if (i % 2) continue;
        GemdosContent whole;
        uint64_t a = 0, b = 0;
        t.hash(name, fp, a); whole.hash(name, fp, b);
        if (a != b) ++differs;
    }
    eq("incrémental = lecture entière", differs, 0);
    std::fclose(fp);

    // Bornes : le plus ancien contenu est oublié, pas les récents.
    GemdosContent b;
    const std::size_t n = GemdosContent::kMaxContents;
    for (std::size_t i = 0; i <= n; ++i) b.saw("f", i + 1);
    eq("plus ancien contenu oublié", b.seen("f", 1), false);
    eq("suivant gardé", b.seen("f", 2) && b.seen("f", n + 1), true);
    for (std::size_t i = 0; i < GemdosContent::kMaxFiles; ++i) b.saw("g" + std::to_string(i), 1);
    eq("fichier le moins récent oublié", b.seen("f", 2), false);
    eq("autres fichiers gardés", b.seen("g0", 1), true);
}
}  // namespace

int testGemdosContent() {
    g_failures = g_checks = 0;
    fs::path work;
    for (int n = 0; n < 1000; ++n) {
        work = neost::testtmp::root() / ("neost-gemdos-content-" + std::to_string(n));
        std::error_code ec;
        if (fs::create_directory(work, ec)) break;
        if (n == 999) return 1;
    }
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code ec; fs::remove_all(p, ec); } } cleanup{work};
    sessions(work);
    runAhead(work);
    otherPaths(work);
    tracking(work);
    std::printf("[gemdos-content] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
