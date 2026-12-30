// Gardes de montage disquette et ACSI (lot « disquette et ACSI », 2026-11-12).
//  · .dim « secteurs utilisés » (FastCopy) : reconstruit d'après la seconde FAT, lecture
//    seule ([D] Hatari floppies/dim.c:262-306 @ 36a8acf0) ; mal formé : brut, lecture seule ;
//  · .dim à en-tête lâche : en-tête retiré, lecture seule ([D] Hatari floppies/dim.c:75-90
//    @ f0736b24 ne teste que la signature) ;
//  · une image, un lecteur : refus dans Fdc::loadImage ([D] Hatari floppy.c:403-408 @ f0736b24) ;
//  · WRITE SECTOR / WRITE TRACK sans disquette : WRITE PROTECT ([B] WD177X-00 p. 1-9, 1-14 ;
//    lecteur vide = protégé, [D] Hatari fdc.c:4875-4880 @ f0736b24) au lieu de BUSY sans fin ;
//  · STX dont le fichier est en lecture seule : protégée ([D] Hatari floppy.c:205-225 @ f0736b24) ;
//  · save-state pris avec une image ACSI : refusé sans elle ou avec une autre (en-tête v64).
// Chaque cas échoue sans son correctif.
#include "core/Bus.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Machine.hpp"
#include "core/Scheduler.hpp"
#include "core/YM2149.hpp"
#include "io/Fdc.hpp"
#include "io/DiskImageCodec.hpp"
#include "io/Mfp.hpp"
#include "io/WrittenTrack.hpp"
#include "core/StateArchive.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, int64_t got, int64_t expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[fdc-mount-guard] FAIL %s: got %lld, expected %lld\n",
                     label, static_cast<long long>(got), static_cast<long long>(expected));
    }
};

struct Rig {
    Bus bus{512 * 1024};
    YM2149 psg;
    Mfp mfp;
    Scheduler sched;
    Fdc fdc{bus, psg, mfp};
    int64_t live = 0;
    Rig() {
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::FDC, [this] { fdc.onFdcEvent(); });
        fdc.setScheduler(&sched);
        fdc.setHostWriteBack(false);
        psg.setPortASink([this](uint8_t) { fdc.refreshDriveSide(); });
        psg.reset(); fdc.reset(true); mfp.reset();
        mfp.write8(0xFFFA09, 0x80);
    }
    void select(uint8_t value) { psg.write8(0xFF8800, 7); psg.write8(0xFF8802, 0xC0); psg.write8(0xFF8800, 14); psg.write8(0xFF8802, value); }
    void mode(uint16_t value) { fdc.write8(0xFF8606, uint8_t(value >> 8)); fdc.write8(0xFF8607, uint8_t(value)); }
    void data(uint8_t value) { fdc.write8(0xFF8604, 0); fdc.write8(0xFF8605, value); }
    uint8_t reg(uint16_t a) { mode(0x80 | a); return fdc.read8(0xFF8605); }
    void reg(uint16_t a, uint8_t v) { mode(0x80 | a); data(v); }
    bool irq() { return !(mfp.read8(0xFFFA01) & 0x20); }
    // Avance événement par événement, VBL comprises (transitions de média), dans un budget
    // de temps émulé : une commande qui ne finit jamais rend false au lieu de boucler.
    bool finish(int64_t budget = 8'000'000LL * 10) {
        const int64_t end = live + budget;
        for (unsigned n = 0; n < 2000000 && !irq() && live < end; ++n) {
            const int64_t due = sched.nextDue();
            if (due < 0) return false;
            for (int64_t b = (live / 160000 + 1) * 160000; b <= due; b += 160000) {
                live = b; sched.runTo(b); fdc.onVbl();
            }
            live = due; sched.runTo(due);
        }
        return irq();
    }
    void dma(bool write, uint8_t count, uint32_t addr = 0x20000) {
        mode(write ? 0x190 : 0x90); mode(write ? 0x090 : 0x190); mode(write ? 0x190 : 0x90);
        data(count);
        fdc.write8(0xFF860D, uint8_t(addr)); fdc.write8(0xFF860B, uint8_t(addr >> 8));
        fdc.write8(0xFF8609, uint8_t(addr >> 16));
    }
    // Commande + attente ; rend le registre d'état (ou 0xFF si pas d'INTRQ).
    uint8_t cmd(bool write, uint8_t c) {
        mode(write ? 0x180 : 0x80); data(c);
        if (!finish()) return 0xFF;
        return reg(0);
    }
};

void writeFile(const fs::path& p, const std::vector<uint8_t>& v) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
}
std::vector<uint8_t> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

// 720 Ko, BPB 9 spt × 2 faces, chaque secteur rempli de son numéro logique.
std::vector<uint8_t> stImage() {
    std::vector<uint8_t> v(737280);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = uint8_t(i / 512);
    v[0] = 0x60; v[1] = 0x1C;
    v[0x0B] = 0x00; v[0x0C] = 0x02; v[0x13] = 0xA0; v[0x14] = 0x05;
    v[0x18] = 9; v[0x1A] = 2;
    return v;
}

// STX minimale : une piste (0, face 0), secteurs de 512 o (cf. stx_sector_rewrite_logic).
std::vector<uint8_t> stxImage(unsigned count = 1) {
    std::vector<uint8_t> image = {'R','S','Y',0,3,0,0,0,0,0,1,0,0,0,0,0};
    auto le16 = [&](unsigned value) { image.push_back(uint8_t(value)); image.push_back(uint8_t(value >> 8)); };
    auto le32 = [&](unsigned value) { le16(value); le16(value >> 16); };
    le32(16 + count * 512); le32(0); le16(count); le16(0); le16(6268 * 8);
    image.push_back(0); image.push_back(0);
    image.insert(image.end(), count * 512, 0xA5);
    return image;
}

struct TempDir {
    fs::path path;
    TempDir() {
        for (int n = 0; n < 1000; ++n) {
            path = neost::testtmp::root() / ("neost-fdc-mount-guard-" + std::to_string(n));
            std::error_code ec;
            if (fs::create_directory(path, ec)) return;
        }
        path.clear();
    }
    ~TempDir() {
        if (path.empty()) return;
        std::error_code ec;
        for (auto& e : fs::recursive_directory_iterator(path, ec))   // lecture seule → effaçable
            fs::permissions(e.path(), fs::perms::owner_all, fs::perm_options::add, ec);
        fs::remove_all(path, ec);
    }
};

void dimCases(Checks& c, const fs::path& dir) {
    // En-tête « lâche » : signature d'Hatari, champs de géométrie à 0.
    std::vector<uint8_t> dim(32, 0);
    dim[0] = dim[1] = 0x42;
    const std::vector<uint8_t> st = stImage();
    dim.insert(dim.end(), st.begin(), st.end());
    const fs::path lax = dir / "lax.dim";
    writeFile(lax, dim);
    {
        Rig r;
        c.equal("dim laxe : montage", r.fdc.loadImage(lax.string()), true);
        r.select(5);
        r.reg(4, 2); r.dma(false, 1);
        const uint8_t s = r.cmd(false, 0x88);
        c.equal("dim laxe : lecture T0S2 sans erreur", s & 0x1C, 0);
        // Secteur logique 1 : tout l'octet vaut 1 — avec l'en-tête resté en place, les 32
        // premiers octets seraient la fin du secteur 0.
        c.equal("dim laxe : secteur 2 au bon offset", std::all_of(r.bus.ram.begin() + 0x20000,
                r.bus.ram.begin() + 0x20200, [](uint8_t b) { return b == 1; }), true);
        r.reg(0, 0xD0);
        c.equal("dim laxe : lecture seule (WPRT)", (r.reg(0) >> 6) & 1, 1);
    }
    // Même contenu sous une extension .st : pas d'en-tête retiré (un secteur de boot qui
    // commence par $4242 n'est pas un .dim), monté brut et lecture seule comme avant.
    const fs::path asSt = dir / "lax_as.st";
    writeFile(asSt, dim);
    {
        Rig r;
        c.equal("faux dim .st : montage", r.fdc.loadImage(asSt.string()), true);
        r.select(5);
        r.reg(4, 1); r.dma(false, 1);
        r.cmd(false, 0x88);
        c.equal("faux dim .st : en-tête non retiré", r.bus.ram[0x20000], 0x42);
    }
}

// .dim « Get Sectors Used » de FastCopy : 720 Ko (BPB 2 secteurs/cluster, FAT de 5
// secteurs, racine de 7), seconde FAT en 6, données en 18. Clusters 2→3 et 5 utilisés,
// 7 défectueux ($FF7), le reste libre : le fichier ne garde que 0-17, puis 2, 3 et 5.
void dimUsedCases(Checks& c, const fs::path& dir) {
    std::vector<uint8_t> disk = stImage();
    const unsigned datrec = 18, fatrec = 6, clsiz = 2;
    auto setFat = [&](unsigned cl, unsigned v) {
        uint8_t* e = disk.data() + fatrec * 512 + cl * 3 / 2;
        if (cl & 1) { e[0] = uint8_t((e[0] & 0x0F) | (v << 4)); e[1] = uint8_t(v >> 4); }
        else        { e[0] = uint8_t(v); e[1] = uint8_t((e[1] & 0xF0) | ((v >> 8) & 0x0F)); }
    };
    std::fill(disk.begin() + fatrec * 512, disk.begin() + (fatrec + 5) * 512, 0);
    setFat(0, 0xFF9); setFat(1, 0xFFF);                  // entrées réservées du média
    setFat(2, 3); setFat(3, 0xFFF); setFat(5, 0xFFF); setFat(7, 0xFF7);
    std::vector<uint8_t> hdr(32, 0);
    hdr[0] = hdr[1] = 0x42; hdr[2] = 1; hdr[3] = 1;      // géométrie du BPB, secteurs utilisés
    hdr[0x06] = 1; hdr[0x08] = 9; hdr[0x0C] = 79;         // 2 faces, 9 spt, pistes 0-79
    auto be16 = [&](std::size_t o, unsigned v) { hdr[o] = uint8_t(v >> 8); hdr[o + 1] = uint8_t(v); };
    be16(0x0E, 512); be16(0x10, clsiz); be16(0x12, 1024); be16(0x14, 7); be16(0x16, 5);
    be16(0x18, fatrec); be16(0x1A, datrec); be16(0x1C, 711); be16(0x1E, 0);
    std::vector<uint8_t> dim = hdr;
    dim.insert(dim.end(), disk.begin(), disk.begin() + datrec * 512);
    std::vector<uint8_t> expect(disk.size(), 0);
    std::copy(disk.begin(), disk.begin() + datrec * 512, expect.begin());
    for (unsigned cl : {2u, 3u, 5u}) {
        const std::size_t off = (datrec + (cl - 2) * clsiz) * 512u;
        dim.insert(dim.end(), disk.begin() + std::ptrdiff_t(off), disk.begin() + std::ptrdiff_t(off + clsiz * 512));
        std::copy_n(disk.begin() + std::ptrdiff_t(off), clsiz * 512, expect.begin() + std::ptrdiff_t(off));
    }
    std::vector<uint8_t> out;
    c.equal("dim utilisés : décodé", diskimg::decodeContainer(dim, out), true);
    c.equal("dim utilisés : disque reconstruit", out == expect, true);
    std::vector<uint8_t> extra = dim;                    // un secteur de trop : refusé
    extra.insert(extra.end(), 512, 0);
    out.clear();
    c.equal("dim utilisés : secteur en trop refusé", diskimg::decodeContainer(extra, out), false);
    const fs::path used = dir / "used.dim";
    writeFile(used, dim);
    {
        Rig r;
        c.equal("dim utilisés : montage", r.fdc.loadImage(used.string()), true);
        r.select(5);
        r.reg(4, 2); r.dma(false, 1);
        c.equal("dim utilisés : lecture T0S2 sans erreur", r.cmd(false, 0x88) & 0x1C, 0);
        c.equal("dim utilisés : secteur 1 lu", r.bus.ram[0x20000], 1);
        r.reg(0, 0xD0);
        c.equal("dim utilisés : lecture seule (WPRT)", (r.reg(0) >> 6) & 1, 1);
    }
    // Tronquée d'un secteur : refusée par le décodeur, montée brute et protégée (sinon
    // writeBack écraserait le fichier source avec des secteurs décalés).
    std::vector<uint8_t> cut(dim.begin(), dim.end() - 512);
    const fs::path bad = dir / "used_cut.dim";
    writeFile(bad, cut);
    {
        Rig r;
        c.equal("dim utilisés tronquée : montage", r.fdc.loadImage(bad.string()), true);
        r.select(5);
        r.reg(0, 0xD0);
        c.equal("dim utilisés tronquée : lecture seule (WPRT)", (r.reg(0) >> 6) & 1, 1);
    }
}

void sameFileCases(Checks& c, const fs::path& dir) {
    const fs::path a = dir / "same.st", b = dir / "other.st";
    writeFile(a, stImage());
    writeFile(b, stImage());
    Rig r;
    c.equal("même image : A", r.fdc.loadImage(a.string(), 0), true);
    c.equal("même image : refusée en B", r.fdc.loadImage(a.string(), 1), false);
    c.equal("même image : B resté vide", r.fdc.inserted(1), false);
    const std::string spelled = (dir / "." / "same.st").string();
    c.equal("même image, autre graphie : refusée en B", r.fdc.loadImage(spelled, 1), false);
    c.equal("autre image en B", r.fdc.loadImage(b.string(), 1), true);
    c.equal("réinsertion dans le même lecteur", r.fdc.loadImage(a.string(), 0), true);
    c.equal("A en B quand B l'a : refusée", r.fdc.loadImage(b.string(), 0), false);
    c.equal("A intact après refus", Fdc::sameHostFile(r.fdc.mountedPath(0), a.string()), true);
    r.fdc.eject(0);
    c.equal("après éjection de A, B peut prendre l'image", r.fdc.loadImage(a.string(), 0), true);

    // STX : « jeu.stx » et « jeu.ipf » partageraient « jeu.wd1772 ».
    const fs::path stx = dir / "game.stx", ipfName = dir / "game.ipf";
    writeFile(stx, stxImage());
    writeFile(ipfName, stxImage());   // contenu STX (« RSY ») : se monte comme tel
    Rig s;
    c.equal("STX en A", s.fdc.loadImage(stx.string(), 0), true);
    c.equal("même compagnon .wd1772 : refusé en B", s.fdc.loadImage(ipfName.string(), 1), false);
    writeFile(ipfName, stImage());
    c.equal("image brute nommée .ipf : pas de compagnon", s.fdc.loadImage(ipfName.string(), 1), true);

    const auto custom = dir / "custom.img";
    const auto suffixed = dir / "custom.img.stx";
    writeFile(custom, stxImage());
    writeFile(suffixed, stxImage());
    c.equal("STX avec suffixe standard en A", s.fdc.loadImage(suffixed.string(), 0), true);
    c.equal("STX avec suffixe libre : même compagnon refusé", s.fdc.loadImage(custom.string(), 1), false);
    c.equal("lecteur B gardé après refus", s.fdc.mountedPath(1) == ipfName.string(), true);

    const auto companion = dir / "custom.img.wd1772";
    writeFile(companion, stImage());
    c.equal("compagnon utilisé comme image en B : refus", s.fdc.loadImage(companion.string(), 1), false);
    s.fdc.eject(0);
    c.equal("média brut en B après éjection de A", s.fdc.loadImage(companion.string(), 1), true);
    c.equal("image en B utilisée comme compagnon de A : refus", s.fdc.loadImage(custom.string(), 0), false);

    s.fdc.eject(1);
    const auto aliasedBase = dir / "aliased.stx";
    const auto aliasedCompanion = dir / "aliased.wd1772";
    const auto original = stxImage();
    writeFile(aliasedBase, original);
    std::error_code ec;
    fs::create_hard_link(aliasedBase, aliasedCompanion, ec);
    if (ec == std::errc::operation_not_supported) return;
    c.equal("lien entre image et propre compagnon", !ec, true);
    if (ec) return;
    c.equal("image et propre compagnon aliasés : refus", s.fdc.loadImage(aliasedBase.string(), 0), false);
    c.equal("image d'origine intacte", readFile(aliasedBase) == original, true);
}

// L'enveloppe de l'état vérifie le CRC, le lecteur vérifie ensuite la cohérence
// du média. Construire ici la partie lecteur seule, sans dépendre de la machine.
void mediaArchiveCases(Checks& c) {
    struct Fixture {
        uint8_t present = 1, stx = 0, flags = 0;
        std::string path = "drive.st";
        std::vector<uint8_t> image = std::vector<uint8_t>(512);
        std::vector<int32_t> keys{0}, positions{3};
        unsigned dataSize = 512;
        bool accepted() {
            std::vector<uint8_t> blob;
            auto out = StateArchive::saver(blob);
            uint8_t writable = 1;
            out(present); out(stx); out(writable);
            std::vector<uint8_t> name(path.begin(), path.end());
            out.vec(name); out.vec(image);
            uint32_t count = uint32_t(keys.size());
            out(count);
            for (auto key : keys) {
                out(key);
                // Deux ID identiques sans données, à des positions distinctes.
                // Chaque F7 occupe deux octets sur la piste relue.
                std::vector<uint8_t> raw = {0xF5,0xF5,0xF5,0xFE,0,0,1,2,0xF7};
                const auto second = raw;
                raw.insert(raw.end(), second.begin(), second.end());
                out.vec(raw);
                uint32_t n = uint32_t(positions.size());
                out(n);
                for (auto pos : positions) {
                    uint8_t tr = 0, hd = 0, sr = 1, sz = 2;
                    uint16_t crc = 0;
                    out(tr); out(hd); out(sr); out(sz); out(pos); out(crc); out(flags);
                    std::vector<uint8_t> data(dataSize);
                    out.vec(data);
                }
            }
            auto in = StateArchive::loader(blob.data(), blob.size());
            return Fdc::readMediaCopy(in) && in.consumed();
        }
    };
    Fixture f;
    f.positions = {3, 13};
    c.equal("état : ID répétés à des positions distinctes", f.accepted(), true);
    f.keys = {0, 0};
    c.equal("état : même piste physique deux fois", f.accepted(), false);
    f.keys = {0, 511};
    c.equal("état : deux pistes distinctes", f.accepted(), true);
    f.keys = {0};
    for (auto pos : {-1, 3, 8, 20}) {
        f.positions = {3, pos};
        c.equal("état : position d'ID incohérente", f.accepted(), false);
    }
    f.positions = {3};
    f.dataSize = 511;
    c.equal("état : taille de secteur incohérente", f.accepted(), false);
    f.dataSize = 512;
    f.flags = 0x80;
    c.equal("état : indicateur de secteur inconnu", f.accepted(), false);
    f.flags = 0;
    f.path.insert(2, 1, '\0');
    c.equal("état : chemin contenant un octet nul", f.accepted(), false);
    f.path = "drive.st";
    f.image.clear();
    c.equal("état : image brute vide", f.accepted(), false);
    f.stx = 1;
    c.equal("état : piste brute sur STX", f.accepted(), false);
    f.stx = 0; f.present = 0; f.path.clear();
    c.equal("état : piste sur lecteur vide", f.accepted(), false);
    f.keys.clear();
    c.equal("état : lecteur vide", f.accepted(), true);
    f.stx = 1;
    c.equal("état : lecteur vide déclaré STX", f.accepted(), false);
}

void writtenTrackArchiveCase(Checks& c, const fs::path& dir, bool stx) {
    const auto path = dir / (stx ? "formatted.stx" : "partial.st");
    writeFile(path, stx ? stxImage() : stImage());
    Rig r;
    r.fdc.setHostWriteBack(false);
    c.equal("état : montage avant formatage partiel", r.fdc.loadImage(path.string()), true);
    r.select(5);
    std::vector<uint8_t> flux(60, 0x4E);
    for (uint8_t id : {1, 2}) {
        flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFE,0,0,id,2,0xF7});
        flux.insert(flux.end(), 12, 0);
        flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFB});
        flux.insert(flux.end(), 512, 0);
        flux.push_back(0xF7);
        flux.insert(flux.end(), 60, 0x4E);
    }
    // Troisième ID sans marque de données, à l'octet 1263 après expansion.
    flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFE,0,0,3,2,0xF7});
    // CRC volontairement faux, à ne réparer qu'après écriture de ce secteur.
    flux.insert(flux.end(), 600, 0x4E);
    flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFE,0,0,4,2,0xF7});
    flux.insert(flux.end(), 12, 0);
    flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFB});
    flux.insert(flux.end(), 512, 0x45);
    flux.insert(flux.end(), {0, 0});
    flux.resize(6656, 0x4E);
    std::copy(flux.begin(), flux.end(), r.bus.ram.begin() + 0x20000);
    r.dma(true, 13);
    c.equal("état : formatage partiel", r.cmd(true, 0xF8) & 0x5C, 0);
    std::fill_n(r.bus.ram.begin() + 0x20000, 512, 0xF7);
    r.reg(4, 2); r.dma(true, 1);
    c.equal("état : réécriture après formatage", r.cmd(true, 0xA9) & 0x5C, 0);
    std::fill_n(r.bus.ram.begin() + 0x20000, 512, 0xF5);
    r.reg(4, 3); r.dma(true, 1);
    c.equal("piste : ajout du champ de données absent", r.cmd(true, 0xA8) & 0x5C, 0);
    auto checkTrack = [&](Rig& drive) {
        drive.select(5);
        drive.reg(4, 2); drive.dma(false, 1, 0x30000);
        c.equal("secteur : marque effacée et F7 littéral",
                (drive.cmd(false, 0x88) & 0x3C) == 0x20 && drive.bus.ram[0x301FF] == 0xF7, true);
        drive.dma(false, 13, 0x40000);
        c.equal("piste : READ TRACK termine", drive.cmd(false, 0xE8) & 0x1C, 0);
        const auto* raw = drive.bus.ram.data() + 0x40000;
        auto record = [&](int pos, uint8_t mark, uint8_t value) {
            // Le premier $A1 de la synchro se relit $14 ([A] 26 images STX, src/io/Fdc.cpp, FIRST_SYNC_READ),
            // mais compte pour $A1 dans le CRC.
            const auto* p = raw + pos;
            std::vector<uint8_t> written(p, p + 516);
            written[0] = 0xA1;
            const auto crc = wdtrack::crc16(written.data(), 516);
            return p[0] == 0x14 && p[1] == 0xA1 && p[2] == 0xA1 && p[3] == mark
                && std::all_of(p + 4, p + 516, [=](uint8_t b) { return b == value; })
                && p[516] == (crc >> 8) && p[517] == (crc & 255);
        };
        c.equal("piste : premier secteur inchangé", record(82, 0xFB, 0), true);
        c.equal("piste : marque effacée, F7 littéral et CRC", record(682, 0xF8, 0xF7), true);
        c.equal("piste : marque créée, F5 littéral et CRC", record(1304, 0xFB, 0xF5), true);
        c.equal("piste : CRC faux voisin conservé", raw[1892 + 516] == 0
                && raw[1892 + 517] == 0 && !record(1892, 0xFB, 0x45), true);
    };
    checkTrack(r);
    std::vector<uint8_t> blob;
    auto out = StateArchive::saver(blob);
    r.fdc.writeMedia(out, 0);
    auto in = StateArchive::loader(blob.data(), blob.size());
    const auto copy = Fdc::readMediaCopy(in);
    Rig fresh;
    fresh.fdc.setHostWriteBack(false);
    c.equal("état : reprise du formatage et des écritures suivantes",
            out.ok() && copy && in.consumed() && fresh.fdc.restoreMedia(0, *copy), true);
    if (!stx) {
        uint8_t bytes[512]{};
        c.equal("ST : le catalogue relit le secteur réécrit",
                fresh.fdc.readLogicalSector(0, 1, bytes) && bytes[511] == 0xF7, true);
    }
    checkTrack(fresh);
    if (stx) {
        fresh.fdc.setHostWriteBack(true);
        fresh.fdc.persistDisk(0);
        Rig reopened;
        c.equal("STX : remontage du compagnon formaté", reopened.fdc.loadImage(path.string()), true);
        checkTrack(reopened);
        fresh.fdc.setHostWriteBack(false);
    }
    std::fill_n(fresh.bus.ram.begin() + 0x20000, 512, 0x45);
    fresh.reg(4, 4); fresh.dma(true, 1);
    c.equal("piste : mêmes données réécrites", fresh.cmd(true, 0xA8) & 0x5C, 0);
    fresh.dma(false, 13, 0x40000);
    c.equal("piste : relecture après réparation", fresh.cmd(false, 0xE8) & 0x1C, 0);
    const auto* field = fresh.bus.ram.data() + 0x40000 + 1892;
    std::vector<uint8_t> repaired(field, field + 516);
    repaired[0] = 0xA1;
    c.equal("piste : CRC réparé sans changement des données",
            field[0] == 0x14 && wdtrack::crc16(repaired.data(), 516) == ((field[516] << 8) | field[517]), true);
    std::fill_n(fresh.bus.ram.begin() + 0x20000, 6656, 0x4E);
    fresh.dma(true, 13);
    c.equal("piste : effacement sans ID", fresh.cmd(true, 0xF8) & 0x5C, 0);
    auto checkBlank = [&](Rig& drive) {
        drive.select(5);
        drive.dma(false, 13, 0x40000);
        c.equal("piste : READ TRACK après effacement", drive.cmd(false, 0xE8) & 0x1C, 0);
        const auto* start = drive.bus.ram.data() + 0x40000;
        c.equal("piste : octets écrits sans ID", std::all_of(start, start + 6256,
                [](uint8_t b) { return b == 0x4E; }), true);
    };
    checkBlank(fresh);
    if (stx) {
        fresh.fdc.setHostWriteBack(true);
        fresh.fdc.persistDisk(0);
        Rig blank;
        c.equal("STX : remontage de la piste sans ID", blank.fdc.loadImage(path.string()), true);
        checkBlank(blank);
    }
}

void noDiskCases(Checks& c) {
    for (const uint8_t command : {uint8_t(0xA8), uint8_t(0xF8)}) {   // WRITE SECTOR / TRACK, h=1
        Rig r;
        r.select(5);                              // lecteur A sélectionné, aucune disquette
        r.reg(4, 1); r.dma(true, 1);
        const uint8_t s = r.cmd(true, command);
        const bool sector = command == 0xA8;
        c.equal(sector ? "WS sans disque : INTRQ" : "WT sans disque : INTRQ", s != 0xFF, true);
        c.equal(sector ? "WS sans disque : WPRT" : "WT sans disque : WPRT", (s >> 6) & 1, 1);
        c.equal(sector ? "WS sans disque : plus BUSY" : "WT sans disque : plus BUSY", s & 1, 0);
    }
}

void refusedSwapCases(Checks& c, const fs::path& dir) {
    const fs::path first = dir / "session.st", second = dir / "next.st";
    const fs::path unreadable = dir / "incomplete.stx";
    const auto original = stImage();
    writeFile(first, original);
    writeFile(second, original);
    writeFile(unreadable, {'R','S','Y',0,3});
    Rig r;
    r.fdc.setHostWriteBack(true);
    c.equal("échange : montage de travail", r.fdc.loadImage(first.string()), true);
    const auto writable = r.fdc.copyMedia(0);
    {
        // Deux contrôleurs ont le même compteur après leur premier montage.
        Rig other;
        c.equal("sessions : autre montage", other.fdc.loadImage(second.string()), true);
        c.equal("sessions : copie de l'anneau non réutilisable",
                other.fdc.matchesMediaCopy(0, *writable), false);
        c.equal("sessions : même numéro, autre disque", other.fdc.restoreMedia(0, *writable)
                && other.fdc.mountedPath() == first.string(), true);
        std::set<const void*> mounts;
        Fdc::mediaCopyBytes(*writable, &mounts);
        Fdc::mediaCopyBytes(*other.fdc.copyMedia(0), &mounts);
        c.equal("sessions : références hôtes indépendantes", mounts.size(), 2u);
        other.fdc.setDiskHostWriteBack(0, false);
        c.equal("sessions : recopie locale interdite conservée", other.fdc.restoreMedia(0, *writable)
                && !other.fdc.diskHostWriteBack(0), true);
        other.fdc.setMediaPathResolver([](const std::string&) { return std::string(); });
        c.equal("sessions : refus du résolveur respecté", !other.fdc.restoreMedia(0, *writable), true);
    }
    {
        Rig other;
        other.fdc.loadImage(first.string());
        const auto previous = other.fdc.copyMedia(0);
        other.fdc.loadImage(first.string());
        c.equal("remontage explicite : nouvelle référence pour le retour arrière",
                other.fdc.restoreMedia(0, *previous) &&
                other.fdc.mediaGeneration(0) != Fdc::mediaCopyGeneration(*previous), true);
        const auto current = other.fdc.copyMedia(0);
        c.equal("remontage explicite : la nouvelle copie est réutilisable",
                other.fdc.matchesMediaCopy(0, *current), true);
    }
    r.fdc.setDiskHostWriteBack(0, false);
    const auto sessionOnly = r.fdc.copyMedia(0);
    c.equal("instantané distinct après désactivation de la persistance",
            Fdc::mediaCopyGeneration(*writable) != Fdc::mediaCopyGeneration(*sessionOnly), true);
    const auto generation = r.fdc.mediaGeneration(0);
    for (const fs::path& replacement : {dir / "missing.st", unreadable}) {
        c.equal("échange refusé", r.fdc.loadImage(replacement.string()), false);
        c.equal("génération conservée après refus", r.fdc.mediaGeneration(0), generation);
    }
    auto writeSector = [&] {
        r.select(5);
        std::fill_n(r.bus.ram.begin() + 0x20000, 512, uint8_t(0x5A));
        r.reg(4, 2);
        r.dma(true, 1);
        c.equal("écriture du secteur en session", r.cmd(true, 0xA8) & 0x5C, 0);
    };
    writeSector();
    uint8_t sector[512];
    c.equal("écriture visible dans la disquette en mémoire",
            r.fdc.readLogicalSector(0, 1, sector) && sector[0] == 0x5A, true);
    c.equal("fichier précédent conservé après l'échange refusé", readFile(first) == original, true);
    c.equal("montage suivant accepté", r.fdc.loadImage(second.string()), true);
    for (int i = 0; i < 40; ++i) r.fdc.onVbl();
    writeSector();
    c.equal("le nouveau montage écrit dans son propre fichier", readFile(second).at(512), 0x5A);
}

void stxReadOnlyCase(Checks& c, const fs::path& dir) {
    const fs::path stx = dir / "ro.stx";
    writeFile(stx, stxImage());
    std::error_code ec;
    fs::permissions(stx, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                    fs::perm_options::remove, ec);
    Rig r;
    r.fdc.setHostWriteBack(true);
    c.equal("STX lecture seule : montage", r.fdc.loadImage(stx.string()), true);
    r.select(5);
    r.reg(4, 1); r.dma(true, 1);
    const uint8_t s = r.cmd(true, 0xA8);
    c.equal("STX lecture seule : WS refusé (WPRT)", (s >> 6) & 1, 1);
    c.equal("STX lecture seule : pas de .wd1772", fs::exists(dir / "ro.wd1772"), false);
}

void sttCases(Checks& c, const fs::path& dir) {
    // Deux secteurs en ordre d'ID non standard, sur une piste sans dump.
    std::vector<uint8_t> disk = {'S','T','E','M',1,0,0,0,1,0,1,0,1,0,20,0,0,0,0,0};
    std::vector<uint8_t> track = {'T','R','C','K',1,0,0,0,0,0,2,0};
    for (uint8_t sector : {uint8_t(7), uint8_t(1)}) {
        const uint8_t id[] = {0xA1,0xA1,0xA1,0xFE,0,0,sector,2};
        const uint16_t crc = wdtrack::crc16(id, sizeof id);
        const unsigned off = 32 + (sector == 7 ? 0 : 512);
        track.insert(track.end(), {0,0,sector,2,uint8_t(crc >> 8),uint8_t(crc),
                                   uint8_t(off),uint8_t(off >> 8),0,2});
    }
    track.insert(track.end(), 512, 0xA5);
    track.insert(track.end(), 512, 0x5A);
    disk[18] = uint8_t(track.size()); disk[19] = uint8_t(track.size() >> 8);
    disk.insert(disk.end(), track.begin(), track.end());
    const auto path = dir / "sectors.stt";
    writeFile(path, disk);
    Rig r;
    r.fdc.setHostWriteBack(true);
    c.equal("STT : montage", r.fdc.loadImage(path.string()), true);
    r.select(5);
    r.reg(4, 7); r.dma(false, 1);
    c.equal("STT : lecture T0S7", r.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : premier secteur de la table", r.bus.ram[0x201FF], 0xA5);
    r.reg(4, 1); r.dma(false, 1);
    c.equal("STT : lecture T0S1", r.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : second secteur de la table (pas de pas de 12 octets)", r.bus.ram[0x201FF], 0x5A);
    const auto before = r.fdc.copyMedia(0);
    std::fill_n(r.bus.ram.begin() + 0x20000, 512, 0x69);
    r.reg(4, 7); r.dma(true, 1);
    c.equal("STT : WRITE SECTOR", r.cmd(true, 0xA8) & 0x5C, 0);
    const auto written = readFile(path);
    c.equal("STT : conteneur original mis à jour", written != disk && !written.empty() && written[0] == 'S', true);
    c.equal("STT : sans fichier compagnon", fs::exists(dir / "sectors.wd1772"), false);
    std::vector<uint8_t> state;
    { StateArchive ar = StateArchive::saver(state); r.fdc.writeMedia(ar, 0); }
    c.equal("STT : retour arrière restaure le fichier", r.fdc.restoreMedia(0, *before) && readFile(path) == disk, true);
    StateArchive ar = StateArchive::loader(state.data(), state.size());
    const auto after = Fdc::readMediaCopy(ar);
    c.equal("STT : état restaure le fichier écrit", after && r.fdc.restoreMedia(0, *after)
            && readFile(path) == written, true);

    Rig reopened;
    c.equal("STT : réouverture de la disquette écrite", reopened.fdc.loadImage(path.string()), true);
    reopened.select(5);
    reopened.reg(4, 7); reopened.dma(false, 1);
    c.equal("STT : secteur écrit relu", reopened.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : contenu persisté", reopened.bus.ram[0x201FF], 0x69);
    reopened.reg(4, 1); reopened.dma(false, 1);
    c.equal("STT : autre secteur intact", reopened.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : données voisines intactes", reopened.bus.ram[0x201FF], 0x5A);
    reopened.reg(4, 7); reopened.dma(true, 1);
    c.equal("STT : écriture en mémoire seule", reopened.cmd(true, 0xA8) & 0x5C, 0);
    c.equal("STT : --disk-ro laisse l'original intact", readFile(path) == written, true);

    std::error_code ec;
    fs::permissions(path, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                    fs::perm_options::remove, ec);
    Rig protectedDisk;
    c.equal("STT : fichier hôte lecture seule monté", protectedDisk.fdc.loadImage(path.string()), true);
    protectedDisk.select(5);
    protectedDisk.reg(4, 7); protectedDisk.dma(true, 1);
    c.equal("STT : fichier hôte lecture seule protégé par le WD1772", protectedDisk.cmd(true, 0xA8) & 0x40, 0x40);
    // La reprise peut modifier la RAM alors que le fichier est protégé.
    c.equal("STT : reprise temporaire en RAM", r.fdc.restoreMedia(0, *before), true);
    c.equal("STT : reprise protégée signalée", r.fdc.hasUnsavedTracks(0), true);
    c.equal("STT : fichier protégé intact", readFile(path) == written, true);
    reopened.fdc.setHostWriteBack(true);
    reopened.fdc.persistDisk(0);
    c.equal("STT : échec de recopie explicite signalé", reopened.fdc.hasUnsavedTracks(0), true);
    fs::permissions(path, fs::perms::owner_write, fs::perm_options::add, ec);

    c.equal("STT : nouvelle tentative de la même reprise", r.fdc.restoreMedia(0, *before)
            && !r.fdc.hasUnsavedTracks(0) && readFile(path) == disk, true);
    c.equal("STT : retour à la version écrite", after && r.fdc.restoreMedia(0, *after)
            && readFile(path) == written, true);
    reopened.fdc.persistDisk(0);
    c.equal("STT : recopie explicite réussie", !reopened.fdc.hasUnsavedTracks(0)
            && readFile(path) != written, true);

    // Changer le fichier hors de l'émulateur pendant qu'il est monté.
    writeFile(path, disk);
    r.reg(4, 7); r.dma(true, 1);
    c.equal("STT : remplacement externe signalé au FDC", r.cmd(true, 0xA8) & 0x40, 0x40);
    c.equal("STT : fichier remplacé par un autre processus préservé", readFile(path) == disk, true);

    const auto broken = dir / "truncated.stt";
    disk.pop_back();
    writeFile(broken, disk);
    c.equal("STT : piste tronquée refusée", r.fdc.loadImage(broken.string()), false);

    // Le dump READ TRACK contient les marqueurs sur disque. Un $F5 du secteur
    // est une donnée ordinaire à lire, même si WRITE TRACK le traiterait comme A1.
    track = {'T','R','C','K',2,0,0,0,0,0,14,0,0,0};
    track.insert(track.end(), 60, 0x4E);
    const uint8_t id[] = {0xA1,0xA1,0xA1,0xFE,0,0,3,2};
    track.insert(track.end(), std::begin(id), std::end(id));
    auto addCrc = [&](std::size_t start) {
        const uint16_t crc = wdtrack::crc16(track.data() + start, int(track.size() - start));
        track.push_back(uint8_t(crc >> 8)); track.push_back(uint8_t(crc));
    };
    addCrc(74);
    track.insert(track.end(), 12, 0);
    const auto mark = track.size();
    track.insert(track.end(), {0xA1,0xA1,0xA1,0xFB});
    track.insert(track.end(), 512, 0xF5);
    addCrc(mark);
    track.resize(14 + 6268, 0x4E);
    track[12] = uint8_t(6268); track[13] = uint8_t(6268 >> 8);
    disk.resize(20);
    disk[18] = uint8_t(track.size()); disk[19] = uint8_t(track.size() >> 8);
    disk.insert(disk.end(), track.begin(), track.end());
    const auto raw = dir / "raw.stt";
    writeFile(raw, disk);
    Rig rr;
    rr.fdc.setHostWriteBack(true);
    c.equal("STT : piste brute sans table montée", rr.fdc.loadImage(raw.string()), true);
    rr.select(5);
    rr.reg(4, 3); rr.dma(false, 1);
    c.equal("STT : lecture secteur depuis la piste brute", rr.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : $F5 préservé dans les données brutes", rr.bus.ram[0x201FF], 0xF5);
    rr.dma(false, 13);
    c.equal("STT : READ TRACK brut", rr.cmd(false, 0xE8) & 0x1C, 0);
    c.equal("STT : synchro dans le dump brut", rr.bus.ram[0x2003C], 0xA1);

    std::fill_n(rr.bus.ram.begin() + 0x20000, 512, 0x9B);
    rr.reg(4, 3); rr.dma(true, 1);
    c.equal("STT : WRITE SECTOR avec DAM effacée sur dump brut", rr.cmd(true, 0xA9) & 0x5C, 0);
    Rig rawReopened;
    c.equal("STT : réouverture après retouche de la piste brute", rawReopened.fdc.loadImage(raw.string()), true);
    rawReopened.select(5);
    rawReopened.reg(4, 3); rawReopened.dma(false, 1);
    c.equal("STT : DAM effacée préservée", rawReopened.cmd(false, 0x88) & 0x3C, 0x20);
    c.equal("STT : données de la piste brute modifiées", rawReopened.bus.ram[0x201FF], 0x9B);
    auto firstTrack = [](const std::vector<uint8_t>& image) {
        const auto offset = uint32_t(image.at(14)) | (uint32_t(image.at(15)) << 8)
                          | (uint32_t(image.at(16)) << 16) | (uint32_t(image.at(17)) << 24);
        const auto length = uint32_t(image.at(18)) | (uint32_t(image.at(19)) << 8);
        if (offset > image.size() || length > image.size() - offset) return std::vector<uint8_t>{};
        return std::vector<uint8_t>(image.begin() + offset, image.begin() + offset + length);
    };
    const auto untouched = firstTrack(readFile(raw));

    // FORMAT sur une face absente : le fichier doit acquérir deux faces et
    // le flux reçu du FDC doit devenir un dump READ TRACK, CRC inclus.
    std::vector<uint8_t> flux(60, 0x4E);
    flux.insert(flux.end(), 12, 0);
    flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFE,0,1,6,2,0xF7});
    flux.insert(flux.end(), 12, 0);
    flux.insert(flux.end(), {0xF5,0xF5,0xF5,0xFB});
    flux.insert(flux.end(), 512, 0xD6);
    flux.push_back(0xF7);
    flux.resize(6656, 0x4E);
    std::copy(flux.begin(), flux.end(), rr.bus.ram.begin() + 0x20000);
    rr.select(4); rr.dma(true, 13);
    c.equal("STT : WRITE TRACK sur la deuxième face", rr.cmd(true, 0xF8) & 0x5C, 0);
    c.equal("STT : enregistrement de l'autre face identique octet par octet",
            !untouched.empty() && firstTrack(readFile(raw)) == untouched, true);
    Rig formatted;
    c.equal("STT : réouverture après formatage", formatted.fdc.loadImage(raw.string()), true);
    formatted.select(4);
    formatted.reg(4, 6); formatted.dma(false, 1);
    c.equal("STT : secteur formaté sur la deuxième face", formatted.cmd(false, 0x88) & 0x1C, 0);
    c.equal("STT : données du formatage relues", formatted.bus.ram[0x201FF], 0xD6);
    formatted.select(5);
    formatted.reg(4, 3); formatted.dma(false, 1);
    c.equal("STT : première face inchangée par le formatage de l'autre", formatted.cmd(false, 0x88) & 0x3C, 0x20);
    c.equal("STT : données de l'autre face préservées", formatted.bus.ram[0x201FF], 0x9B);
}

// Machine nue (ROM « BRA sur place »), comme machine_fdc_media_vbl_logic.
std::unique_ptr<Machine> bareMachine() {
    auto m = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, MachineType::Ste);
    m->bus.rom.assign(0x30000, 0);
    m->bus.romBase = 0xE00000;
    const uint8_t rom[] = {0,1,0,0,0,0xE0,0,8,0x60,0xFE};
    std::copy(std::begin(rom), std::end(rom), m->bus.rom.begin());
    m->cpu.reset();
    m->stepInstruction();
    return m;
}

void acsiStateCases(Checks& c, const fs::path& dir) {
    const fs::path img = dir / "hd.img", other = dir / "hd2.img", bigger = dir / "hd3.img";
    writeFile(img, std::vector<uint8_t>(64 * 1024, 0));
    writeFile(other, std::vector<uint8_t>(64 * 1024, 0));
    std::vector<uint8_t> state;
    {
        auto m = bareMachine();
        c.equal("ACSI : montage", m->fdc.mountAcsi(img.string()), true);
        c.equal("ACSI : état pris", m->saveState(state), true);
        c.equal("ACSI : même config acceptée", m->stateHeaderOk(state.data(), state.size()), true);
    }
    {
        auto m = bareMachine();
        c.equal("ACSI : refus sans image", m->stateHeaderOk(state.data(), state.size()), false);
        c.equal("ACSI : motif sans image",
                m->lastStateError().find("ACSI") != std::string::npos, true);
    }
    {
        auto m = bareMachine();
        m->fdc.mountAcsi(other.string());
        c.equal("ACSI : refus autre image", m->stateHeaderOk(state.data(), state.size()), false);
        c.equal("ACSI : motif autre image",
                m->lastStateError().find("ACSI") != std::string::npos, true);
    }
    {
        auto m = bareMachine();
        m->fdc.mountAcsi(img.string(), 1);
        c.equal("ACSI : refus autre cible", m->stateHeaderOk(state.data(), state.size()), false);
    }
    {
        // Même chemin, taille changée depuis l'état : autre géométrie pour le TOS.
        writeFile(bigger, std::vector<uint8_t>(64 * 1024, 0));
        auto m0 = bareMachine();
        m0->fdc.mountAcsi(bigger.string());
        std::vector<uint8_t> s0;
        m0->saveState(s0);
        writeFile(bigger, std::vector<uint8_t>(128 * 1024, 0));
        auto m = bareMachine();
        m->fdc.mountAcsi(bigger.string());
        c.equal("ACSI : refus image redimensionnée", m->stateHeaderOk(s0.data(), s0.size()), false);
    }
    {
        // État pris SANS disque dur, rechargé avec : refusé aussi (le TOS restauré n'a
        // jamais vu ses partitions).
        auto m0 = bareMachine();
        std::vector<uint8_t> s0;
        m0->saveState(s0);
        auto m = bareMachine();
        m->fdc.mountAcsi(img.string());
        c.equal("ACSI : refus image en trop", m->stateHeaderOk(s0.data(), s0.size()), false);
        c.equal("ACSI : motif image en trop",
                m->lastStateError().find("ACSI") != std::string::npos, true);
        auto same = bareMachine();
        c.equal("sans ACSI des deux côtés : accepté", same->stateHeaderOk(s0.data(), s0.size()), true);
    }
}
// Écritures d'une STX dans l'état autonome (v2, 2026-11-25) et le retour arrière : un
// WRITE SECTOR réel sur la STX minimale, une copie de média avant et une après ; reprendre
// l'une ou l'autre rend l'overlay et le fichier compagnon .wd1772 de CE moment, et un READ
// SECTOR relit le bon contenu. Même chose par le format d'état (writeMedia/readMediaCopy) ;
// un état v1, sans overlay, laisse celui du lecteur tel quel. Sans le correctif, la copie
// ne portait que le chemin : reprendre « avant » gardait l'écriture.
void stxOverlayStateCases(Checks& c, const fs::path& dir) {
    const fs::path stx = dir / "save.stx", wd = dir / "save.wd1772";
    writeFile(stx, stxImage(2));
    Rig r;
    r.fdc.setHostWriteBack(true);
    c.equal("STX état : montage", r.fdc.loadImage(stx.string()), true);
    auto command = [&](bool write, uint8_t cmd, uint32_t addr, uint8_t sector = 1) {
        r.select(5);
        r.reg(4, sector); r.dma(write, 1, addr);
        return r.cmd(write, cmd);
    };
    const auto before = r.fdc.copyMedia(0);
    c.equal("STX état : copie d'avant sans overlay", Fdc::mediaCopyBytes(*before), 0);
    std::vector<uint8_t> emptyState;
    { auto ar = StateArchive::saver(emptyState); r.fdc.writeMedia(ar, 0); }
    std::fill(r.bus.ram.begin() + 0x20000, r.bus.ram.begin() + 0x20200, uint8_t(0x5A));
    // Seule la réécriture du boot donne un BPB lisible au catalogue.
    auto* boot = r.bus.ram.data() + 0x20000;
    boot[0x18] = 2; boot[0x1A] = 1;
    boot[0x19] = boot[0x1B] = 0;
    uint8_t logical[512]{};
    c.equal("STX état : WRITE SECTOR sans erreur", command(true, 0xA8, 0x20000) & 0x5C, 0);
    c.equal("STX état : .wd1772 écrit", fs::exists(wd), true);
    c.equal("STX : le catalogue lit le boot réécrit", r.fdc.readLogicalSector(0, 0, logical)
            && logical[17] == 0x5A, true);
    std::fill_n(r.bus.ram.begin() + 0x20000, 512, 0x39);
    c.equal("STX : réécriture du secteur suivant", command(true, 0xA8, 0x20000, 2) & 0x5C, 0);
    c.equal("STX : le catalogue lit les données réécrites", r.fdc.readLogicalSector(0, 1, logical)
            && logical[511] == 0x39, true);
    const auto after = r.fdc.copyMedia(0);
    c.equal("STX état : copie d'après porte l'overlay", Fdc::mediaCopyBytes(*after) > 0, true);
    // Par le format d'état : écrire le lecteur, relire une copie étrangère.
    std::vector<uint8_t> blob;
    { StateArchive ar = StateArchive::saver(blob); r.fdc.writeMedia(ar, 0); }
    std::shared_ptr<const Fdc::MediaCopy> fromState, fromV1;
    { StateArchive ar = StateArchive::loader(blob.data(), blob.size()); fromState = Fdc::readMediaCopy(ar); }
    c.equal("STX état : relu du format v2", fromState != nullptr, true);

    // Le premier bloc reste lisible. Aucun préfixe de l'état ne doit remplacer
    // le compagnon complet, ni passer la validation des deux lecteurs.
    const auto intact = readFile(wd);
    const auto start = std::search(blob.begin(), blob.end(), intact.begin(), intact.end());
    const uint8_t tag[] = {'S', 'E', 'C', 'T'};
    const auto second = std::find_end(intact.begin(), intact.end(), tag, tag + 4);
    if (start == blob.end() || second - intact.begin() <= 16 || intact.end() - second < 9) {
        c.equal("STX : deux blocs dans la copie", false, true);
    } else {
        for (int field : {4, 8, 0}) {
            auto broken = blob;
            // Longueur excessive, piste absente ou type de bloc inconnu.
            broken[(start - blob.begin()) + (second - intact.begin()) + field] = 0x7F;
            auto ar = StateArchive::loader(broken.data(), broken.size());
            const auto bad = Fdc::readMediaCopy(ar);
            bool called = false;
            c.equal("STX : refus avant chargement du corps", bad &&
                    !r.fdc.restoreMediaPair(bad.get(), nullptr, [&] { called = true; return true; })
                    && !called, true);
            c.equal("STX : second secteur et compagnon intacts", readFile(wd) == intact &&
                    r.fdc.readLogicalSector(0, 1, logical) && logical[511] == 0x39, true);
            r.fdc.restoreMedia(0, *after);
        }
    }
    r.fdc.setHostWriteBack(false);
    c.equal("STX : retrait en RAM en attente", r.fdc.restoreMedia(0, *before)
            && r.fdc.hasUnsavedTracks(0), true);
    c.equal("STX : annuler le retrait éteint l'alerte", r.fdc.restoreMedia(0, *after)
            && !r.fdc.hasUnsavedTracks(0) && readFile(wd) == intact, true);
    r.fdc.setHostWriteBack(true);

    c.equal("STX état : reprise d'avant", r.fdc.restoreMedia(0, *before), true);
    c.equal("STX état : avant = sans overlay", Fdc::mediaCopyBytes(*r.fdc.copyMedia(0)), 0);
    c.equal("STX état : avant = sans .wd1772", fs::exists(wd), false);
    r.fdc.setHostWriteBack(false);
    c.equal("STX : ajout en RAM en attente", r.fdc.restoreMedia(0, *after)
            && r.fdc.hasUnsavedTracks(0), true);
    c.equal("STX : annuler l'ajout éteint l'alerte", r.fdc.restoreMedia(0, *before)
            && !r.fdc.hasUnsavedTracks(0) && !fs::exists(wd), true);
    r.fdc.setHostWriteBack(true);
    std::fill(r.bus.ram.begin() + 0x30000, r.bus.ram.begin() + 0x30200, uint8_t(0));
    command(false, 0x88, 0x30000);
    c.equal("STX état : avant relit l'original", r.bus.ram[0x30000 + 17], 0xA5);

    c.equal("STX état : reprise par l'état", fromState && r.fdc.restoreMedia(0, *fromState), true);
    c.equal("STX état : .wd1772 rétabli", fs::exists(wd), true);
    std::fill(r.bus.ram.begin() + 0x30000, r.bus.ram.begin() + 0x30200, uint8_t(0));
    command(false, 0x88, 0x30000);
    c.equal("STX état : l'état relit l'écriture", r.bus.ram[0x30000 + 17], 0x5A);

    c.equal("STX : le catalogue suit la reprise", r.fdc.readLogicalSector(0, 0, logical)
            && logical[17] == 0x5A, true);
    std::error_code ec;
    fs::permissions(wd, fs::perms::owner_write, fs::perm_options::remove, ec);
    c.equal("STX : reprise avec compagnon protégé", r.fdc.restoreMedia(0, *before)
            && fs::exists(wd) && r.fdc.hasUnsavedTracks(0), true);
    fs::permissions(wd, fs::perms::owner_write, fs::perm_options::add, ec);
    c.equal("STX : nouvelle tentative de la même reprise", r.fdc.restoreMedia(0, *before)
            && !fs::exists(wd) && !r.fdc.hasUnsavedTracks(0), true);
    r.fdc.persistDisk(0);   // isoler la suite si la tentative précédente a échoué
    r.fdc.setHostWriteBack(false);
    c.equal("STX : reprise en mémoire seule", fromState && r.fdc.restoreMedia(0, *fromState)
            && !fs::exists(wd), true);
    r.fdc.setHostWriteBack(true);
    c.equal("STX : reprise identique après réactivation", fromState && r.fdc.restoreMedia(0, *fromState)
            && fs::exists(wd) && !r.fdc.hasUnsavedTracks(0), true);

    // Un nouveau lecteur doit retrouver les deux secteurs modifiés grâce au compagnon.
    Rig fresh;
    c.equal("STX : catalogue après réouverture", fresh.fdc.loadImage(stx.string())
            && fresh.fdc.readLogicalSector(0, 0, logical) && logical[17] == 0x5A, true);

    c.equal("STX : données après réouverture", fresh.fdc.readLogicalSector(0, 1, logical)
            && logical[511] == 0x39, true);

    // Sur disque un bloc étranger reste toléré, sans faire partie de l'état.
    auto mixed = intact;
    mixed.insert(mixed.end(), {'X','T','R','A', 0,0,0,4});
    writeFile(wd, mixed);
    {
        Rig other;
        other.fdc.setHostWriteBack(false);
        c.equal("STX : compagnon mixte au montage", other.fdc.loadImage(stx.string())
                && other.fdc.readLogicalSector(0, 1, logical) && logical[511] == 0x39, true);
        const auto initial = other.fdc.copyMedia(0);
        auto ar = StateArchive::loader(emptyState.data(), emptyState.size());
        const auto empty = Fdc::readMediaCopy(ar);
        c.equal("STX : annulation avec bloc étranger", empty && other.fdc.restoreMedia(0, *empty)
                && other.fdc.hasUnsavedTracks(0) && other.fdc.restoreMedia(0, *initial)
                && !other.fdc.hasUnsavedTracks(0) && readFile(wd) == mixed, true);
    }
    writeFile(wd, intact);

    // État v1 : mêmes octets lus comme une v1 (l'overlay y serait absent) — ici on relit
    // un lecteur STX écrit SANS overlay, dans l'ancien sens « chemin seul ».
    r.fdc.restoreMedia(0, *before);
    std::vector<uint8_t> v1;
    { StateArchive ar = StateArchive::saver(v1); r.fdc.writeMedia(ar, 0); }
    r.fdc.restoreMedia(0, *after);
    { StateArchive ar = StateArchive::loader(v1.data(), v1.size()); fromV1 = Fdc::readMediaCopy(ar, false); }
    c.equal("STX état : v1 relu", fromV1 != nullptr, true);
    c.equal("STX état : v1 garde l'overlay du lecteur", fromV1 && r.fdc.restoreMedia(0, *fromV1)
            && Fdc::mediaCopyBytes(*r.fdc.copyMedia(0)) > 0, true);
}
}  // namespace

int testFdcMountGuards() {
    Checks c;
    TempDir dir;
    if (dir.path.empty()) { std::fprintf(stderr, "[fdc-mount-guard] FAIL temp dir\n"); return 1; }
    dimCases(c, dir.path);
    dimUsedCases(c, dir.path);
    sameFileCases(c, dir.path);
    refusedSwapCases(c, dir.path);
    mediaArchiveCases(c);
    writtenTrackArchiveCase(c, dir.path, false);
    writtenTrackArchiveCase(c, dir.path, true);
    noDiskCases(c);
    stxReadOnlyCase(c, dir.path);
    sttCases(c, dir.path);
    acsiStateCases(c, dir.path);
    stxOverlayStateCases(c, dir.path);
    std::fprintf(stderr, "[fdc-mount-guard] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}
