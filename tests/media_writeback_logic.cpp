// Réécriture des fichiers de l'utilisateur par le lecteur de disquettes :
//  · .wd1772 : les blocs qu'un montage ne sait pas rattacher (compagnon d'un autre dump du
//    même nom, « jeu.stx » et « jeu.ipf ») survivent à ses écritures, et un compagnon qui ne
//    se relit pas en entier est mis de côté avant d'être récrit ;
//  · .msa : un lien symbolique reste un lien, les droits sont gardés, un fichier en lecture
//    seule n'est pas récrit par une reprise d'état (la .st l'a toujours été) ;
//  · reprise d'état avec médias : une image remplacée par une autre taille ou un autre format
//    est refusée avant écriture ; la lecture en cours sur une piste réécrite est conservée.
// Chaque cas échoue sans son correctif.
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "io/DiskImageCodec.hpp"
#include "io/StxImage.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, int64_t got, int64_t expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[media-writeback] FAIL %s: got %lld, expected %lld\n",
                     label, static_cast<long long>(got), static_cast<long long>(expected));
    }
};

void writeFile(const fs::path& p, const Bytes& v) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
}
Bytes readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(f), {});
}

// 80 pistes, 2 faces, `spt` secteurs, BPB juste, contenu nul.
Bytes stImage(unsigned spt = 9) {
    Bytes v(std::size_t(spt) * 160 * 512, 0);
    const unsigned total = spt * 160;
    v[0x0C] = 2; v[0x13] = uint8_t(total); v[0x14] = uint8_t(total >> 8);
    v[0x18] = uint8_t(spt); v[0x1A] = 2;
    return v;
}
Bytes msaImage() {                              // 9 × 2 × 80, pistes non compressées
    const Bytes raw = stImage();
    Bytes out = {0x0E, 0x0F, 0, 9, 0, 1, 0, 0, 0, 79};
    for (std::size_t t = 0; t < 160; ++t) {
        out.push_back(0x12); out.push_back(0x00);
        out.insert(out.end(), raw.begin() + std::ptrdiff_t(t * 4608), raw.begin() + std::ptrdiff_t((t + 1) * 4608));
    }
    return out;
}
// STX à une piste (0, face 0) de `sectors` secteurs simples de 512 octets, remplis de $11.
Bytes stxImage(unsigned sectors) {
    Bytes v = {'R','S','Y',0,3,0,1,0,0,0,1,2,0,0,0,0};
    auto le16 = [&](unsigned x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); };
    auto le32 = [&](unsigned x) { le16(x); le16(x >> 16); };
    le32(16 + sectors * 512); le32(0); le16(sectors); le16(0); le16(6250 * 8);
    v.push_back(0); v.push_back(0);
    v.insert(v.end(), sectors * 512, 0x11);
    return v;
}

// Machine entière (les états avec médias sont les siens) sur une ROM « bra.s * ».
struct Rig {
    std::unique_ptr<Machine> owner = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
    Machine& m = *owner;
    Rig() {
        m.bus.rom.assign(0x30000, 0); m.bus.romBase = 0xE00000;
        const uint8_t program[] = {0,1,0,0, 0,0xE0,0,8, 0x60,0xFE};
        std::copy(std::begin(program), std::end(program), m.bus.rom.begin());
        m.reset(); m.freezeHostClocks();
    }
    explicit Rig(const fs::path& disk) : Rig() { mount(disk); }
    void mount(const fs::path& disk) {
        m.loadDisk(disk.string());
        m.psg.write8(0xFF8800, 7); m.psg.write8(0xFF8802, 0xC0);       // port A en sortie
        m.psg.write8(0xFF8800, 14); m.psg.write8(0xFF8802, 0x05);      // lecteur A, face 0
        m.fdc.refreshDriveSide();
        mode(0x80); data(0x03); frames(120);                           // RESTORE
    }
    void mode(uint16_t v) { m.bus.write16(0xFF8606, v); }
    void data(uint8_t v) { m.bus.write16(0xFF8604, v); }
    uint8_t status() { mode(0x80); return uint8_t(m.bus.read16(0xFF8604)); }
    void reg(uint16_t a, uint8_t v) { mode(uint16_t(0x80 | a)); data(v); }
    void dma(bool write, uint8_t count, uint32_t addr) {
        mode(write ? 0x190 : 0x90); mode(write ? 0x90 : 0x190); mode(write ? 0x190 : 0x90);
        data(count);
        m.bus.write8(0xFF860D, uint8_t(addr)); m.bus.write8(0xFF860B, uint8_t(addr >> 8));
        m.bus.write8(0xFF8609, uint8_t(addr >> 16));
    }
    void frames(int n) { for (int i = 0; i < n; ++i) m.runFrame(); }
    uint8_t writeSector(uint8_t sector, uint8_t fill) {
        std::memset(&m.bus.ram[0x30000], fill, 512);
        reg(4, sector); reg(2, 0); dma(true, 1, 0x30000); mode(0x180); data(0xA0);
        frames(40);
        return status();
    }
    void startRead(uint8_t sector) {
        std::memset(&m.bus.ram[0x40000], 0xEE, 512);
        reg(4, sector); reg(2, 0); dma(false, 1, 0x40000); mode(0x80); data(0x80);
    }
    int readSector(uint8_t sector) {            // premier octet, ou le statut << 8 sur erreur
        startRead(sector);
        frames(40);
        return finished();
    }
    int finished() { const uint8_t st = status(); return (st & 0x1D) ? st << 8 : m.bus.ram[0x40000]; }
};

struct TempDir {
    fs::path path;
    TempDir() {
        for (int n = 0; n < 1000; ++n) {
            path = neost::testtmp::root() / ("neost-media-writeback-" + std::to_string(n));
            std::error_code ec;
            if (fs::create_directory(path, ec)) return;
        }
        path.clear();
    }
    ~TempDir() { std::error_code ec; if (!path.empty()) fs::remove_all(path, ec); }
};

void testCompanion(Checks& c, const fs::path& dir) {
    // Deux dumps du même jeu : neuf secteurs et trois (le contenu décide du format, pas
    // l'extension). Le secteur 5 n'existe que sur le premier.
    writeFile(dir / "game.stx", stxImage(9));
    writeFile(dir / "game.ipf", stxImage(3));
    { Rig r(dir / "game.stx"); c.equal("écriture STX", r.writeSector(5, 0x77), 0x80); }
    { Rig r(dir / "game.ipf"); c.equal("écriture de l'autre dump", r.writeSector(2, 0x55), 0x80); }
    { Rig r(dir / "game.stx"); c.equal("sauvegarde du premier dump gardée", r.readSector(5), 0x77); }
    { Rig r(dir / "game.ipf"); c.equal("sauvegarde du second dump gardée", r.readSector(2), 0x55); }
    // Deux tours : la conservation ne dépend pas de qui a écrit en dernier.
    { Rig r(dir / "game.stx"); r.writeSector(6, 0x66); }
    { Rig r(dir / "game.ipf"); r.writeSector(3, 0x33); }
    { Rig r(dir / "game.stx"); c.equal("deuxième tour, 5", r.readSector(5), 0x77);
                               c.equal("deuxième tour, 6", r.readSector(6), 0x66); }
    // Une reprise d'état à overlay vide efface les écritures de CETTE image, pas les autres.
    {
        writeFile(dir / "two.stx", stxImage(9)); writeFile(dir / "two.ipf", stxImage(3));
        { Rig r(dir / "two.stx"); r.writeSector(5, 0x77); }
        Rig r(dir / "two.ipf");
        Bytes state;
        c.equal("état sans écriture", r.m.saveStateWithMedia(state), true);
        r.writeSector(1, 0x44);
        c.equal("reprise", r.m.loadStateWithMedia(state.data(), state.size()), true);
        Rig s(dir / "two.stx");
        c.equal("reprise : sauvegarde du premier dump gardée", s.readSector(5), 0x77);
        c.equal("reprise : écriture annulée", s.readSector(1), 0x11);
    }
    // Écritures jetées puis gardées (Fdc::persistDisk, cœur libretro), overlay vide : le
    // compagnon d'un autre dump du même nom reste.
    {
        writeFile(dir / "keep.stx", stxImage(9)); writeFile(dir / "keep.ipf", stxImage(3));
        { Rig r(dir / "keep.stx"); r.writeSector(5, 0x77); }
        { Rig r(dir / "keep.ipf"); r.m.fdc.persistDisk(0); }
        Rig s(dir / "keep.stx");
        c.equal("persistDisk : sauvegarde du premier dump gardée", s.readSector(5), 0x77);
    }
    // Bloc d'identifiant inconnu : recopié tel quel.
    {
        writeFile(dir / "x.stx", stxImage(9));
        { Rig r(dir / "x.stx"); r.writeSector(5, 0x77); }
        Bytes w = readFile(dir / "x.wd1772");
        const Bytes extra = {'Z','Z','Z','Z', 0,0,0,8, 1,2,3,4};
        w.insert(w.end(), extra.begin(), extra.end());
        writeFile(dir / "x.wd1772", w);
        { Rig r(dir / "x.stx"); r.writeSector(6, 0x66); }
        w = readFile(dir / "x.wd1772");
        c.equal("bloc inconnu recopié", std::search(w.begin(), w.end(), extra.begin(), extra.end()) != w.end(), true);
    }
    // Compagnon illisible (version inconnue) ou tronqué : mis de côté, jamais écrasé.
    for (const bool truncated : {false, true}) {
        const std::string name = truncated ? "cut" : "ver";
        writeFile(dir / (name + ".stx"), stxImage(9));
        { Rig r(dir / (name + ".stx")); r.writeSector(5, 0x77); r.writeSector(6, 0x78); }
        Bytes w = readFile(dir / (name + ".wd1772"));
        if (truncated) w.resize(w.size() - 10); else w[6] = 2;
        writeFile(dir / (name + ".wd1772"), w);
        { Rig r(dir / (name + ".stx")); r.writeSector(1, 0x01); r.writeSector(2, 0x02); }
        c.equal(truncated ? "compagnon tronqué mis de côté" : "compagnon d'une autre version mis de côté",
                readFile(dir / (name + ".wd1772.bak")) == w, true);
        { Rig r(dir / (name + ".stx")); c.equal("écriture suivante persistée", r.readSector(1), 0x01); }
        // Un second incident ne remplace pas la première copie.
        Bytes again = w; again[7] = 9;
        writeFile(dir / (name + ".wd1772"), again);
        { Rig r(dir / (name + ".stx")); r.writeSector(1, 0x01); }
        c.equal("première copie gardée", readFile(dir / (name + ".wd1772.bak")) == w, true);
        c.equal("seconde copie", readFile(dir / (name + ".wd1772.bak1")) == again, true);
    }
}

void testAtomicRewrite(Checks& c, const fs::path& dir) {
    const Bytes msa = msaImage();
    writeFile(dir / "p.msa", msa);
#if !defined(_WIN32)
    fs::permissions(dir / "p.msa", fs::perms(0600));
    { Rig r(dir / "p.msa"); c.equal("écriture .msa", r.writeSector(5, 0x77), 0x80); }
    c.equal("droits de la .msa gardés", int(fs::status(dir / "p.msa").permissions()), 0600);
    fs::create_directory(dir / "real");
    writeFile(dir / "real" / "g.msa", msa);
    fs::create_symlink(fs::path("real") / "g.msa", dir / "link.msa");
    { Rig r(dir / "link.msa"); r.writeSector(5, 0x77); }
    c.equal("le lien reste un lien", fs::is_symlink(dir / "link.msa"), true);
    c.equal("le fichier désigné est écrit", readFile(dir / "real" / "g.msa") != msa, true);
    { Rig r(dir / "real" / "g.msa"); c.equal("écriture relue", r.readSector(5), 0x77); }
    writeFile(dir / "real" / "g.stx", stxImage(9)); writeFile(dir / "real" / "g.wd1772", {});
    fs::create_symlink(fs::path("real") / "g.stx", dir / "l.stx");
    writeFile(dir / "real" / "w.wd1772", {});
    fs::create_symlink(fs::path("real") / "w.wd1772", dir / "l.wd1772");
    { Rig r(dir / "l.stx"); r.writeSector(5, 0x77); }
    c.equal("compagnon : le lien reste un lien", fs::is_symlink(dir / "l.wd1772"), true);
#endif
    // Reprise d'un état plus ancien : le fichier protégé depuis par l'utilisateur ne bouge pas.
    for (const char* name : {"ro.msa", "ro.st"}) {
        writeFile(dir / name, std::string(name) == "ro.msa" ? msa : stImage());
        Rig r(dir / name);
        Bytes state;
        r.m.saveStateWithMedia(state);
        r.writeSector(5, 0x77);
        const Bytes kept = readFile(dir / name);
        fs::permissions(dir / name, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                        fs::perm_options::remove);
        c.equal("reprise", r.m.loadStateWithMedia(state.data(), state.size()), true);
        c.equal(name, readFile(dir / name) == kept, true);
        fs::permissions(dir / name, fs::perms::owner_all, fs::perm_options::add);
    }
}

void testProtectedCompanion(Checks& c, const fs::path& dir) {
    for (const std::string protection : {"base", "companion", "directory"}) {
        const auto disk = dir / (protection + ".stx");
        const auto companion = dir / (protection + ".wd1772");
        writeFile(disk, stxImage(9));
        Rig r(disk);
        Bytes state;
        c.equal("état sans écriture STX", r.m.saveStateWithMedia(state), true);
        c.equal("écriture STX persistée", r.writeSector(5, 0x77), 0x80);
        const Bytes written = readFile(companion);
        c.equal("compagnon créé", !written.empty(), true);

        const auto protectedFile = protection == "base" ? disk : companion;
        if (protection == "directory") {
            fs::rename(companion, dir / "moved.wd1772");
            fs::create_directory(companion);
        } else {
            fs::permissions(protectedFile, fs::perms::owner_write | fs::perms::group_write |
                            fs::perms::others_write, fs::perm_options::remove);
        }
        if (protection == "base") {
            r.writeSector(6, 0x55);
            c.equal("écriture en cours de session gardée en mémoire", readFile(companion) == written, true);
        }
        c.equal("reprise de l'overlay en mémoire", r.m.loadStateWithMedia(state.data(), state.size()), true);
        c.equal("ancien secteur visible dans la session", r.readSector(5), 0x11);
        if (protection == "directory") {
            c.equal("répertoire au chemin du compagnon conservé", fs::is_directory(companion), true);
        } else {
            c.equal("compagnon protégé préservé", readFile(companion) == written, true);
            r.m.fdc.persistDisk(0);
            c.equal("persistance explicite respecte la protection", readFile(companion) == written, true);
            if (fs::exists(protectedFile))
                fs::permissions(protectedFile, fs::perms::owner_write, fs::perm_options::add);
            r.m.fdc.persistDisk(0);
            c.equal("compagnon effacé après remise en écriture", fs::exists(companion), false);
        }
    }
}

void testChangedCompanion(Checks& c, const fs::path& dir) {
    const auto disk = dir / "external.stx";
    const auto companion = dir / "external.wd1772";
    writeFile(disk, stxImage(9));
    Rig active(disk);
    Bytes state;
    c.equal("état sans écriture de la session active", active.m.saveStateWithMedia(state), true);
    c.equal("écriture de la session active", active.writeSector(5, 0x77), 0x80);
    const Bytes own = readFile(companion);
    {
        Rig other(disk);
        c.equal("écriture d'une autre session", other.writeSector(6, 0x66), 0x80);
    }
    const Bytes external = readFile(companion);
    c.equal("compagnon modifié par l'autre session", !external.empty() && external != own, true);
    c.equal("reprise de l'overlay en mémoire", active.m.loadStateWithMedia(state.data(), state.size()), true);
    c.equal("secteur d'origine dans la session active", active.readSector(5), 0x11);
    c.equal("compagnon modifié préservé à la reprise", readFile(companion) == external, true);
    active.m.fdc.persistDisk(0);
    c.equal("compagnon modifié préservé à la persistance explicite", readFile(companion) == external, true);
    c.equal("écriture suivante dans la session active", active.writeSector(7, 0x55), 0x80);
    c.equal("compagnon modifié préservé après l'écriture suivante", readFile(companion) == external, true);

    Rig fresh(disk);
    c.equal("écriture de l'autre session retrouvée", fresh.readSector(6), 0x66);
    c.equal("écriture après remontage", fresh.writeSector(7, 0x88), 0x80);
    c.equal("compagnon mis à jour après remontage", readFile(companion) != external, true);
}

void testStxRewindConflict(Checks& c, const fs::path& dir) {
    const auto path = dir / "rewind.stx", wd = dir / "rewind.wd1772";
    const auto base = stxImage(9);
    auto replacement = base;
    replacement.back() ^= 1;
    writeFile(path, base);
    Rig r(path);
    auto& fdc = r.m.fdc;
    const auto initial = fdc.copyMedia(0);
    fdc.eject();
    { Rig other(path); other.writeSector(6, 0x66); }
    const auto external = readFile(wd);
    c.equal("compagnon créé par une autre session", !external.empty(), true);
    c.equal("retour arrière refusé si un compagnon est apparu", fdc.restoreMedia(0, *initial), false);
    c.equal("compagnon de l'autre session intact", readFile(wd) == external, true);
    c.equal("lecteur toujours vide après refus", fdc.inserted(0), false);
    fdc.eject();
    fs::remove(wd);
    writeFile(path, replacement);
    c.equal("retour arrière refusé après substitution de STX", fdc.restoreMedia(0, *initial), false);
    fdc.eject();
    writeFile(path, base);
    c.equal("retour arrière après rétablissement de la STX", fdc.restoreMedia(0, *initial), true);
    writeFile(path, replacement);
    r.writeSector(5, 0x77);
    c.equal("écriture en mémoire sur la STX initiale", r.readSector(5), 0x77);
    c.equal("aucun compagnon associé à la STX de remplacement", fs::exists(wd), false);
    c.equal("écriture STX non persistée signalée", fdc.hasUnsavedTracks(0), true);
    writeFile(path, base);
    fdc.persistDisk(0);
    c.equal("écriture STX rétablie", fs::exists(wd) && !fdc.hasUnsavedTracks(0), true);
    const auto saved = fdc.copyMedia(0);
    fdc.eject();
    const auto own = readFile(wd);
    auto changed = own;
    if (!changed.empty()) changed.back() ^= 1;
    writeFile(wd, changed);
    c.equal("compagnon de même taille modifié après éjection", fdc.restoreMedia(0, *saved), false);
    c.equal("octets du compagnon modifié préservés", readFile(wd) == changed, true);
    fs::remove(wd);
    c.equal("compagnon supprimé après éjection", fdc.restoreMedia(0, *saved), false);
    c.equal("compagnon supprimé non recréé", fs::exists(wd), false);
    writeFile(wd, own);
    c.equal("remontage avec le compagnon de la session", fdc.restoreMedia(0, *saved), true);
    c.equal("sauvegarde retrouvée après remontage", r.readSector(5), 0x77);
}

void testStateSize(Checks& c, const fs::path& dir) {
    writeFile(dir / "s.st", stImage(9));
    Rig r(dir / "s.st");
    Bytes state;
    c.equal("état", r.m.saveStateWithMedia(state), true);
    Bytes other = stImage(10);
    std::fill(other.begin() + 51200, other.end(), uint8_t(0xBB));
    writeFile(dir / "s.st", other);
    r.mount(dir / "s.st");
    c.equal("image d'une autre taille : état refusé",
            r.m.loadStateWithMedia(state.data(), state.size()), false);
    c.equal("image de l'utilisateur intacte", readFile(dir / "s.st") == other, true);
    writeFile(dir / "s.st", stImage(9));
    r.mount(dir / "s.st");
    c.equal("même taille : reprise", r.m.loadStateWithMedia(state.data(), state.size()), true);
}

void testStateMountedFile(Checks& c, const fs::path& dir) {
    const auto path = dir / "mounted.st";
    const Bytes original = stImage();
    writeFile(path, original);
    Rig r(path);
    Bytes state;
    c.equal("état avec image montée", r.m.saveStateWithMedia(state), true);
    c.equal("secteur modifié par l'invité", r.writeSector(5, 0x77), 0x80);
    Bytes written = original;
    std::fill_n(written.begin() + 4 * 512, 512, uint8_t(0x77));
    c.equal("secteur effectivement persisté", readFile(path) == written, true);

    Bytes replacement = stImage(10);
    std::fill_n(replacement.begin() + 4 * 512, 512, uint8_t(0xBB));
    writeFile(path, replacement);
    c.equal("image montée remplacée : état refusé",
            r.m.loadStateWithMedia(state.data(), state.size()), false);
    c.equal("image de remplacement intacte", readFile(path) == replacement, true);
    c.equal("secteur de la session intact", r.readSector(5), 0x77);

    const Bytes differentFormat = msaImage();
    writeFile(path, differentFormat);
    c.equal("conteneur différent de même taille logique : état refusé",
            r.m.loadStateWithMedia(state.data(), state.size()), false);
    c.equal("nouveau conteneur intact", readFile(path) == differentFormat, true);

    fs::rename(path, dir / "moved.msa");
    c.equal("image montée déplacée : état refusé",
            r.m.loadStateWithMedia(state.data(), state.size()), false);
    c.equal("image déplacée intacte", readFile(dir / "moved.msa") == differentFormat, true);
    c.equal("ancien chemin toujours absent", fs::exists(path), false);

    writeFile(path, written);
    c.equal("image d'origine remise : reprise",
            r.m.loadStateWithMedia(state.data(), state.size()), true);
    c.equal("secteur restauré sur l'hôte", readFile(path) == original, true);

    c.equal("nouvelle écriture de l'invité", r.writeSector(5, 0x77), 0x80);
    writeFile(path, replacement);
    r.m.fdc.setHostWriteBack(false);
    c.equal("sans écriture hôte : reprise en mémoire",
            r.m.loadStateWithMedia(state.data(), state.size()), true);
    c.equal("sans écriture hôte : image de remplacement intacte", readFile(path) == replacement, true);
    c.equal("sans écriture hôte : secteur restauré", r.readSector(5), 0);
}

void testStateHostContents(Checks& c, const fs::path& dir) {
    for (const bool msa : {false, true}) {
        const auto path = dir / (msa ? "contents.msa" : "contents.st");
        const Bytes original = msa ? msaImage() : stImage();
        writeFile(path, original);
        Rig r(path);
        Bytes state;
        c.equal("état avec image d'origine", r.m.saveStateWithMedia(state), true);
        c.equal("écriture persistée", r.writeSector(5, 0x77), 0x80);
        const Bytes persisted = readFile(path);
        Bytes replacement = original;
        const auto first = replacement.begin() + 4 * 512 + (msa ? 12 : 0);
        std::fill_n(first, 512, uint8_t(0xBB));
        writeFile(path, replacement);
        c.equal("autre contenu de même format et taille logique : état refusé",
                r.m.loadStateWithMedia(state.data(), state.size()), false);
        c.equal("contenu de remplacement intact", readFile(path) == replacement, true);
        c.equal("contenu de la session intact", r.readSector(5), 0x77);

        writeFile(path, persisted);
        r.m.fdc.setHostWriteBack(false);
        c.equal("écriture en mémoire seule", r.writeSector(5, 0x44), 0x80);
        c.equal("dernière écriture persistée intacte", readFile(path) == persisted, true);
        r.m.fdc.setHostWriteBack(true);
        c.equal("reprise après réactivation des écritures",
                r.m.loadStateWithMedia(state.data(), state.size()), true);
        Rig fresh(path);
        c.equal("secteur d'origine persisté", fresh.readSector(5), 0);

        c.equal("nouvelle écriture de l'invité", r.writeSector(5, 0x77), 0x80);
        writeFile(path, original);
        c.equal("fichier déjà revenu au contenu de l'état",
                r.m.loadStateWithMedia(state.data(), state.size()), true);
        c.equal("conteneur d'origine intact", readFile(path) == original, true);
        c.equal("secteur de la session restauré", r.readSector(5), 0);
    }
}

void testStateWriteBackRange(Checks& c, const fs::path& dir) {
    const auto path = dir / "write-back-range.st";
    const Bytes original = stImage();
    writeFile(path, original);
    Rig r(path);
    Bytes state;
    c.equal("état avant divergence entre invité et hôte", r.m.saveStateWithMedia(state), true);
    c.equal("écriture persistée au secteur 5", r.writeSector(5, 0x77), 0x80);
    Bytes persisted = original;
    std::fill_n(persisted.begin() + 4 * 512, 512, uint8_t(0x77));
    c.equal("secteur 5 différent de l'état sur l'hôte", readFile(path) == persisted, true);

    r.m.fdc.setHostWriteBack(false);
    c.equal("secteur 5 rétabli en mémoire seule", r.writeSector(5, 0), 0x80);
    c.equal("secteur 7 modifié en mémoire seule", r.writeSector(7, 0x44), 0x80);
    c.equal("fichier inchangé sans persistance", readFile(path) == persisted, true);
    r.m.fdc.setHostWriteBack(true);

    c.equal("reprise après divergence sur deux secteurs distincts",
            r.m.loadStateWithMedia(state.data(), state.size()), true);
    c.equal("secteur 7 restauré en mémoire", r.readSector(7), 0);
    c.equal("secteur 5 restauré sur l'hôte", readFile(path) == original, true);

    c.equal("nouvelle écriture persistée au secteur 5", r.writeSector(5, 0x77), 0x80);
    r.m.fdc.setHostWriteBack(false);
    c.equal("image invitée déjà identique à l'état", r.writeSector(5, 0), 0x80);
    c.equal("image hôte encore différente", readFile(path) == persisted, true);
    r.m.fdc.setHostWriteBack(true);
    c.equal("reprise avec image invitée déjà identique à l'état",
            r.m.loadStateWithMedia(state.data(), state.size()), true);
    c.equal("secteur 5 restauré même sans changement en mémoire", readFile(path) == original, true);
}

void testStateSharedFile(Checks& c, const fs::path& dir) {
    for (const bool stx : {false, true}) {
        const auto left = dir / (stx ? "left.stx" : "left.st");
        const auto right = dir / (stx ? "right.stx" : "right.st");
        const auto writtenPath = stx ? dir / "left.wd1772" : left;
        const auto aliasPath = stx ? dir / "right.wd1772" : right;
        const auto backup = dir / "right-original.st";
        const Bytes original = stx ? stxImage(9) : stImage();
        writeFile(left, original);
        writeFile(right, original);
        Rig r(left);
        c.equal("montage des deux images distinctes", r.m.fdc.loadImage(right.string(), 1), true);
        Bytes state;
        c.equal("état avec deux lecteurs", r.m.saveStateWithMedia(state), true);
        const auto media = r.m.fdc.copyMedia(0);
        c.equal("écriture sur le lecteur A", r.writeSector(5, 0x77), 0x80);
        const Bytes written = readFile(writtenPath);
        c.equal("écriture reçue par l'hôte", !written.empty() && written != original, true);

        if (!stx) fs::rename(aliasPath, backup);
        std::error_code ec;
        fs::create_hard_link(writtenPath, aliasPath, ec);
        if (ec == std::errc::operation_not_supported) {
            std::fprintf(stderr, "[media-writeback] hard link unavailable: %s\n", ec.message().c_str());
            continue;
        }
        c.equal("deux chemins pour un fichier", !ec && fs::equivalent(writtenPath, aliasPath), true);
        if (ec) continue;

        c.equal("reprise avec fichier partagé refusée",
                r.m.loadStateWithMedia(state.data(), state.size()), false);
        c.equal("reprise isolée avec fichier partagé refusée", r.m.fdc.restoreMedia(0, *media), false);
        c.equal("fichier partagé intact", readFile(writtenPath) == written, true);
        c.equal("second chemin intact", readFile(aliasPath) == written, true);
        c.equal("écriture encore présente dans la session", r.readSector(5), 0x77);
        c.equal("lecteur B toujours monté", r.m.fdc.mountedPath(1) == right.string(), true);

        fs::remove(aliasPath);
        if (!stx) fs::rename(backup, aliasPath);
        c.equal("reprise avec chemins de nouveau distincts",
                r.m.loadStateWithMedia(state.data(), state.size()), true);
        c.equal("secteur d'origine restauré", r.readSector(5), stx ? 0x11 : 0);
    }
}

void testStateCompanionAliasedToImage(Checks& c, const fs::path& dir) {
    const auto stx = dir / "cross.stx";
    const auto companion = dir / "cross.wd1772";
    const auto raw = dir / "cross.st";
    writeFile(stx, stxImage(9));
    writeFile(raw, stImage());
    Rig r(stx);
    c.equal("montage de l'image brute en B", r.m.fdc.loadImage(raw.string(), 1), true);
    Bytes state;
    c.equal("état avec les deux médias indépendants", r.m.saveStateWithMedia(state), true);
    c.equal("écriture sur le lecteur STX", r.writeSector(5, 0x77), 0x80);
    const Bytes written = readFile(companion);
    c.equal("compagnon créé sur l'hôte", !written.empty(), true);

    fs::rename(raw, dir / "cross-original.st");
    std::error_code ec;
    fs::create_hard_link(companion, raw, ec);
    if (ec == std::errc::operation_not_supported) return;
    c.equal("image brute et compagnon désormais aliasés", !ec, true);
    if (ec) return;
    c.equal("reprise avec alias croisé refusée", r.m.loadStateWithMedia(state.data(), state.size()), false);
    c.equal("compagnon préservé", readFile(companion) == written, true);
    c.equal("écriture toujours visible dans la session", r.readSector(5), 0x77);
}

void testStateRecreateGeometry(Checks& c, const fs::path& dir) {
    for (const bool msa : {false, true}) {
        const auto path = dir / (msa ? "recreate.msa" : "recreate.dim");
        Bytes image;
        if (msa) {
            image = msaImage();
            image[12 + 0x1A] = 1;    // Le BPB demande 160 pistes sur une face.
        } else {
            image.resize(32 + 86 * 17 * 512);  // Format valide, sans BPB exploitable.
            image[0] = image[1] = 0x42;
            image[0x08] = 17;
            image[0x0C] = 85;
        }
        image.back() = 0xA5;
        Bytes expected;
        c.equal("conteneur d'origine décodable", diskimg::decodeContainer(image, expected), true);
        writeFile(path, image);
        Rig source;
        c.equal("image d'origine montée", source.m.loadDisk(path.string()), true);
        Bytes state;
        c.equal("état sauvegardé", source.m.saveStateWithMedia(state), true);
        fs::rename(path, dir / (msa ? "original.msa" : "original.dim"));

        Rig fresh;
        c.equal("reprise dans une nouvelle session",
                fresh.m.loadStateWithMedia(state.data(), state.size(), true), true);
        c.equal("image recréée montée", fresh.m.fdc.mountedPath() == path.string(), true);
        Bytes decoded;
        c.equal("conteneur recréé décodable", diskimg::decodeContainer(readFile(path), decoded), true);
        c.equal("secteurs recréés à l'octet près", decoded == expected, true);
    }
}

// Piste 0 formatée en secteurs 10 à 18 : une .st ne sait pas la garder, elle vit en mémoire.
// Un état pris à n'importe quel instant d'un READ SECTOR se reprend dans une session neuve
// avec le même résultat.
void testWrittenTrackState(Checks& c, const fs::path& dir) {
    writeFile(dir / "a.st", stImage());
    Rig r(dir / "a.st");
    std::size_t p = 0x20000;
    auto put = [&](uint8_t b, int n = 1) { while (n-- > 0) r.m.bus.ram[p++] = b; };
    put(0x4E, 60);
    for (uint8_t s = 10; s <= 18; ++s) {
        put(0, 12); put(0xF5, 3); put(0xFE); put(0); put(0); put(s); put(2); put(0xF7);
        put(0x4E, 22); put(0, 12); put(0xF5, 3); put(0xFB); put(s, 512); put(0xF7); put(0x4E, 40);
    }
    put(0x4E, 1000);
    r.reg(6, 0);
    r.dma(true, 14, 0x20000); r.mode(0x180); r.data(0xF0); r.frames(60);
    c.equal("piste réécrite relue", r.readSector(14), 14);
    Rig fresh(dir / "a.st");
    int diverging = 0;
    for (int k = 0; k < 60; ++k) {
        r.frames(1 + k % 7);
        r.startRead(uint8_t(10 + k % 9));
        r.frames(k % 11);
        Bytes state;
        if (!r.m.saveStateWithMedia(state)) { ++diverging; continue; }
        r.frames(40);
        const int expected = r.finished();
        if (!fresh.m.loadStateWithMedia(state.data(), state.size())) { ++diverging; continue; }
        fresh.frames(40);
        if (fresh.finished() != expected) ++diverging;
    }
    c.equal("reprise pendant un READ SECTOR sur piste réécrite", diverging, 0);
}
}  // namespace

int testMediaWriteback() {
    Checks c;
    TempDir tmp;
    if (tmp.path.empty()) { std::fprintf(stderr, "[media-writeback] FAIL temporary directory\n"); return 1; }
    testCompanion(c, tmp.path);
    testAtomicRewrite(c, tmp.path);
    testProtectedCompanion(c, tmp.path);
    testChangedCompanion(c, tmp.path);
    testStxRewindConflict(c, tmp.path);
    testStateSize(c, tmp.path);
    testStateMountedFile(c, tmp.path);
    testStateHostContents(c, tmp.path);
    testStateWriteBackRange(c, tmp.path);
    testStateSharedFile(c, tmp.path);
    testStateCompanionAliasedToImage(c, tmp.path);
    testStateRecreateGeometry(c, tmp.path);
    testWrittenTrackState(c, tmp.path);
    std::printf("[media-writeback] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}
