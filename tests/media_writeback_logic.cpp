// Réécriture des fichiers de l'utilisateur par le lecteur de disquettes :
//  · .wd1772 : les blocs qu'un montage ne sait pas rattacher (compagnon d'un autre dump du
//    même nom, « jeu.stx » et « jeu.ipf ») survivent à ses écritures, et un compagnon qui ne
//    se relit pas en entier est mis de côté avant d'être récrit ;
//  · .msa : un lien symbolique reste un lien, les droits sont gardés, un fichier en lecture
//    seule n'est pas récrit par une reprise d'état (la .st l'a toujours été) ;
//  · reprise d'état avec médias : image d'une autre taille refusée (elle laissait un mélange
//    des deux), secteur en cours de lecture sur une piste réécrite en mémoire gardé.
// Chaque cas échoue sans son correctif.
#include "core/Machine.hpp"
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
            path = fs::temp_directory_path() / ("neost-media-writeback-" + std::to_string(n));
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
    testStateSize(c, tmp.path);
    testWrittenTrackState(c, tmp.path);
    std::printf("[media-writeback] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}
