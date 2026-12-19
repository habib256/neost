// GEMDOS hôte : noms mal formés et états de reprise.
//  · nom fini par « \ » ou « \. » derrière un fichier : introuvable, jamais ouvert, tronqué
//    ni détruit ; joker dans un nom à créer : EACCDN. [C] TOS 1.04, 2.06 et EmuTOS exécutés
//    (tools/run_gemdos_ab.py, appels $140-$17B : même programme depuis une disquette .st) ;
//  · un Fsfirst refusé, une recherche dont le dossier n'est plus lisible, un fichier ouvert
//    passé en lecture seule : l'état sauvé se recharge.
// Chaque cas échoue sans son correctif.
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
namespace fs = std::filesystem;

struct Rig {
    std::unique_ptr<Machine> machine = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, MachineType::St);
    Bus& bus = machine->bus;
    Cpu68k& cpu = machine->cpu;
    explicit Rig(const fs::path& root) {
        bus.rom.assign(0x30000, 0); bus.romBase = 0xE00000;
        const uint8_t program[] = {0,1,0,0, 0,0xE0,0,8, 0x60,0xFE};
        std::copy(std::begin(program), std::end(program), bus.rom.begin());
        machine->gemdos.setDirectory(root.string()); machine->reset(); machine->runFrame();
        bus.write32(0x4F2, 0x2000); bus.write32(0x2028, 0x2200);       // osheader -> act_pd
        bus.write32(0x2200, 0x2400); bus.write32(0x2420, 0x2800);      // basepage -> DTA
        machine->gemdos.handleOpcode(10);
    }
    // Nom sans lettre de lecteur : relatif au dossier courant du lecteur redirigé.
    uint32_t name(const std::string& raw, uint32_t at = 0x3000) {
        const std::string s = raw.size() > 1 && raw[1] == ':' ? raw : "C:" + raw;
        for (std::size_t i = 0; i <= s.size(); ++i) bus.write8(at + uint32_t(i), i < s.size() ? uint8_t(s[i]) : 0);
        return at;
    }
    uint32_t text(const std::string& s, uint32_t at) {
        for (std::size_t i = 0; i < s.size(); ++i) bus.write8(at + uint32_t(i), uint8_t(s[i]));
        return at;
    }
    // Appel depuis le mode superviseur : mots et longs à la suite du numéro de fonction.
    struct Arg { uint32_t value; bool isLong; };
    static Arg w(uint32_t v) { return {v, false}; }
    static Arg l(uint32_t v) { return {v, true}; }
    int call(int op, std::initializer_list<Arg> args) {
        cpu.setReg(15, 0x1000); cpu.setSr(0x2700);
        bus.write16(0x1000, 0x2700); bus.write32(0x1002, 0x2000); bus.write16(0x1006, uint16_t(op));
        uint32_t at = 0x1008;
        for (const Arg& a : args) {
            if (a.isLong) { bus.write32(at, a.value); at += 4; } else { bus.write16(at, uint16_t(a.value)); at += 2; }
        }
        machine->gemdos.handleOpcode(8);
        return int32_t(cpu.reg(0));
    }
    int create(const std::string& s, int attr = 0) { return call(0x3C, {l(name(s)), w(uint32_t(attr))}); }
    int open(const std::string& s, int mode = 0)   { return call(0x3D, {l(name(s)), w(uint32_t(mode))}); }
    int close(int h)                               { return call(0x3E, {w(uint32_t(h))}); }
    int write(int h, const std::string& s) { return call(0x40, {w(uint32_t(h)), l(uint32_t(s.size())), l(text(s, 0x4000))}); }
    int remove(const std::string& s)               { return call(0x41, {l(name(s))}); }
    int attrib(const std::string& s)               { return call(0x43, {l(name(s)), w(0), w(0)}); }
    int protect(const std::string& s)              { return call(0x43, {l(name(s)), w(1), w(1)}); }
    int mkdir(const std::string& s)                { return call(0x39, {l(name(s))}); }
    int rename(const std::string& a, const std::string& b) { return call(0x56, {w(0), l(name(a)), l(name(b, 0x3400))}); }
    int first(const std::string& s)                { return call(0x4E, {l(name(s)), w(0x16)}); }
    // Sauvegarde, puis reprise dans la même session.
    bool trip() {
        std::vector<uint8_t> s;
        return machine->saveState(s) && machine->loadState(s.data(), s.size());
    }
};

std::string contents(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
}  // namespace

int testGemdosNames() {
    int checks = 0, failures = 0;
    auto eq = [&](const char* label, int64_t got, int64_t expected) {
        ++checks;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[gemdos-names] FAIL %s: %lld != %lld\n", label, (long long)got, (long long)expected);
    };
    fs::path work;
    for (int n = 0; n < 1000; ++n) {
        work = neost::testtmp::root() / ("neost-gemdos-names-" + std::to_string(n));
        std::error_code ec;
        if (fs::create_directory(work, ec)) break;
        if (n == 999) return 1;
    }
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code ec;
            fs::permissions(p / "root" / "LOCKED", fs::perms::owner_all, ec);
            fs::remove_all(p, ec);
        }
    } cleanup{work};
    const fs::path root = work / "root";
    fs::create_directories(root / "SUBD");
    auto hello = [&](const char* n) { std::ofstream(root / n, std::ios::binary) << "hello"; };

    // --- Noms ---------------------------------------------------------------
    {
        Rig r(root);
        for (const char* n : {"F1.TXT", "F2.TXT", "F3.TXT"}) hello(n);
        eq("Fopen « F1.TXT\\ »", r.open("F1.TXT\\"), -33);
        eq("Fopen « C:\\F1.TXT\\. »", r.open("C:\\F1.TXT\\."), -33);
        eq("Fattrib « F1.TXT\\ »", r.attrib("F1.TXT\\"), -33);
        eq("Fcreate « F1.TXT\\ »", r.create("F1.TXT\\"), -34);
        eq("F1.TXT intact", contents(root / "F1.TXT") == "hello", true);
        eq("Fdelete « F2.TXT\\ »", r.remove("F2.TXT\\"), -33);
        eq("Fdelete « F3.TXT\\. »", r.remove("F3.TXT\\."), -33);
        eq("F2.TXT intact", fs::exists(root / "F2.TXT"), true);
        eq("F3.TXT intact", fs::exists(root / "F3.TXT"), true);
        eq("Fcreate « NEW.TXT\\ »", r.create("NEW.TXT\\"), -34);
        eq("rien de créé", fs::exists(root / "NEW.TXT"), false);
        eq("Frename « F1.TXT\\ »", r.rename("F1.TXT\\", "F9.TXT") < 0, true);
        eq("source en place", fs::exists(root / "F1.TXT"), true);
        eq("Fsfirst « SUBD\\*.* » garde son sens", r.first("SUBD\\*.*"), 0);
        eq("Dsetpath « \\SUBD\\ »", r.call(0x3B, {Rig::l(r.name("\\SUBD\\"))}), 0);
        eq("Dsetpath « \\ »", r.call(0x3B, {Rig::l(r.name("\\"))}), 0);

        eq("Dcreate « SU* »", r.mkdir("SU*"), -36);
        eq("Frename vers « F?.TXT »", r.rename("F1.TXT", "F?.TXT"), -36);
        eq("Frename vers un dossier absent", r.rename("F1.TXT", "NODIR\\F1.TXT"), -34);
        eq("Frename d'un dossier vers « SU* »", r.rename("SUBD", "SU*"), -36);
        eq("source du Frename en place", contents(root / "F1.TXT") == "hello", true);
        for (const auto& e : fs::directory_iterator(root))
            eq("aucun nom hôte à joker", e.path().filename().string().find_first_of("*?") == std::string::npos, true);
        eq("Fcreate « SUBD\\ »", r.create("SUBD\\"), -34);
        eq("Fcreate « . »", r.create("."), -34);
        eq("Fcreate « .. »", r.create(".."), -34);
        eq("Fcreate d'un dossier nommé", r.create("SUBD"), -36);
        eq("Fdelete « F1.TXT\\X »", r.remove("F1.TXT\\X"), -33);
        eq("Fsfirst « SUBD\\ »", r.first("SUBD\\"), -33);
        eq("Fsfirst « NODIR\\ »", r.first("NODIR\\"), -34);
        // EmuTOS (« ETOS » dans l'en-tête de la ROM) refuse tout joker dans un nom à créer.
        Rig e(root);
        const char etos[] = "ETOS";
        std::copy(etos, etos + 4, e.bus.rom.begin() + 0x2C);
        eq("EmuTOS : Dcreate « W?D »", e.mkdir("W?D"), -36);
        eq("EmuTOS : Frename, source absente", e.rename("NOFILE.TXT", "W*.TXT"), -36);
        eq("EmuTOS : rien de créé", fs::exists(root / "W?D"), false);
        for (const char* n : {"F1.TXT", "F2.TXT", "F3.TXT"}) fs::remove(root / n);
    }

    // --- États --------------------------------------------------------------
    {
        Rig r(root);
        eq("reprise de référence", r.trip(), true);
        hello("F1.TXT");
#if !defined(_WIN32)
        // Lien vers un dossier hors du montage : Fsfirst refusé (EPTHNF), reprise intacte.
        fs::create_directory(work / "other");
        fs::create_directory_symlink(fs::path("..") / "other", root / "OTHER");
        eq("Fsfirst hors du montage", r.first("C:\\OTHER\\*.*"), -34);
        eq("reprise après Fsfirst refusé", r.trip(), true);
        // Dossier sans droits : refusé à la recherche, puis retiré sous une recherche en cours.
        fs::create_directories(root / "LOCKED" / "IN");
        std::ofstream(root / "LOCKED" / "IN" / "A.TXT") << "a";
        fs::permissions(root / "LOCKED", fs::perms::none);
        r.first("C:\\LOCKED\\IN\\*.*");
        eq("reprise après Fsfirst dans un dossier sans droits", r.trip(), true);
        fs::permissions(root / "LOCKED", fs::perms::owner_all);
        eq("Fsfirst dans le dossier rendu", r.first("C:\\LOCKED\\IN\\*.*"), 0);
        fs::permissions(root / "LOCKED", fs::perms::none);
        eq("reprise d'une recherche au dossier repris", r.trip(), true);
        fs::permissions(root / "LOCKED", fs::perms::owner_all);
#endif
        // Fichier ouvert passé en lecture seule : le handle reste inscriptible, le fichier
        // reste protégé.
        const int created = r.create("C:\\RO.TXT", 1);
        eq("Fcreate lecture seule", created >= 88, true);
        eq("écrit avant", r.write(created, "abc"), 3);
        eq("reprise, fichier créé en lecture seule", r.trip(), true);
        eq("écrit après reprise", r.write(created, "def"), 3);
        eq("Fclose", r.close(created), 0);
        eq("contenu", contents(root / "RO.TXT") == "abcdef", true);
        eq("toujours en lecture seule", r.attrib("C:\\RO.TXT") & 1, 1);
        const int opened = r.open("C:\\F1.TXT", 2);
        eq("Fattrib lecture seule sur un fichier ouvert", r.protect("C:\\F1.TXT"), 1);
        eq("reprise, fichier protégé ouvert", r.trip(), true);
        eq("handle gardé", r.write(opened, "H"), 1);
        r.close(opened);
        std::error_code ec;
        fs::permissions(root / "RO.TXT", fs::perms::owner_all, ec);
        fs::permissions(root / "F1.TXT", fs::perms::owner_all, ec);
    }
#ifndef _WIN32
    // Vérifier que le système de fichiers creuse des trous avant d'étendre le témoin.
    {
        std::unique_ptr<FILE, decltype(&std::fclose)> f(
            std::fopen((root / "LARGE.BIN").string().c_str(), "wb+"), &std::fclose);
        struct stat st{};
        if (!f || ftruncate(fileno(f.get()), 1 << 20) != 0 || fstat(fileno(f.get()), &st) != 0) {
            eq("création du fichier creux de test", false, true);
        } else if (st.st_blocks != 0) {
            std::fprintf(stderr, "[gemdos-names] SKIP filesystem does not preserve sparse holes\n");
        } else {
            eq("fichier de 4 Gio", ftruncate(fileno(f.get()), off_t(uint64_t(1) << 32)), 0);
            eq("préfixe écrit", std::fwrite("abc", 1, 3, f.get()), 3);
            eq("fichier témoin fermé", std::fclose(f.release()), 0);
            Rig r(root);
            const int h = r.open("LARGE.BIN");
            eq("ouverture du fichier de 4 Gio", h >= 88, true);
            auto read = [&](uint32_t count) {
                return r.call(0x3F, {Rig::w(h), Rig::l(count), Rig::l(0x4000)});
            };
            auto seek = [&](int32_t offset, int mode) {
                return r.call(0x42, {Rig::l(uint32_t(offset)), Rig::w(h), Rig::w(mode)});
            };
            eq("Fread à exactement 4 Gio restants", read(2), 2);
            eq("octets du début du fichier", r.bus.read16(0x4000), 0x6162);
            eq("Fseek fin au-delà du résultat signé", seek(0, 2), -64);
            eq("Fseek refusé garde la position", seek(0, 1), 2);
            eq("Fread après Fseek refusé", read(1), 1);
            eq("octet après Fseek refusé", r.bus.read8(0x4000), 'c');
            eq("Fseek à la plus grande position représentable", seek(INT32_MAX, 0), INT32_MAX);
            eq("Fseek relatif au-delà du résultat signé", seek(1, 1), -64);
            eq("position limite conservée", seek(0, 1), INT32_MAX);
            eq("Fclose du fichier de 4 Gio", r.close(h), 0);
        }
    }
#endif
    std::printf("[gemdos-names] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
