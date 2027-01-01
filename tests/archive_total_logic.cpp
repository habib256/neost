// Zip : la taille TOTALE des disquettes extraites est bornée comme celle d'un 7z, et un
// membre plus gros qu'une disquette montable n'est pas extrait. Les membres d'un zip peuvent
// partager un même flux : 33 Ko donnaient 402 Mo dans le cache, sans autre limite que les
// 65 534 entrées du format. Échoue sans le correctif.
#include "util/Archive.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "util/ArchiveDisks.hpp"
#include "util/Crc32.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

void le16(Bytes& v, unsigned x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
void le32(Bytes& v, uint32_t x) { le16(v, x & 0xFFFF); le16(v, x >> 16); }

// Zip « stocké » (méthode 0) de `names`, tous sur le MÊME flux de `size` octets nuls
// ([B] PKWARE APPNOTE.TXT 6.3 § 4.3.7, 4.3.12, 4.3.16). `declared` : taille annoncée au
// répertoire, quand elle doit mentir.
Bytes sharedZip(const std::vector<std::string>& names, std::size_t size, uint32_t declared) {
    const Bytes data(size, 0);
    const uint32_t crc = neost::crc32(data.data(), data.size());
    Bytes out;
    le32(out, 0x04034B50); le16(out, 20); le16(out, 0); le16(out, 0); le32(out, 0); le32(out, crc);
    le32(out, uint32_t(size)); le32(out, uint32_t(size)); le16(out, 1); le16(out, 0);
    out.push_back('x');
    out.insert(out.end(), data.begin(), data.end());
    const std::size_t directory = out.size();
    for (const std::string& n : names) {
        le32(out, 0x02014B50); le16(out, 20); le16(out, 20); le16(out, 0); le16(out, 0); le32(out, 0);
        le32(out, crc); le32(out, uint32_t(size)); le32(out, declared);
        le16(out, unsigned(n.size())); le16(out, 0); le16(out, 0); le16(out, 0); le16(out, 0);
        le32(out, 0); le32(out, 0);
        out.insert(out.end(), n.begin(), n.end());
    }
    const std::size_t end = out.size();
    le32(out, 0x06054B50); le16(out, 0); le16(out, 0); le16(out, unsigned(names.size()));
    le16(out, unsigned(names.size())); le32(out, uint32_t(end - directory)); le32(out, uint32_t(directory)); le16(out, 0);
    return out;
}
}  // namespace

int testArchiveTotal() {
    int checks = 0, failures = 0;
    auto eq = [&](const char* label, int64_t got, int64_t expected) {
        ++checks;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[archive-total] FAIL %s: %lld != %lld\n", label, (long long)got, (long long)expected);
    };
    fs::path dir;
    for (int n = 0; n < 1000; ++n) {
        dir = neost::testtmp::root() / ("neost-archive-total-" + std::to_string(n));
        std::error_code ec;
        if (fs::create_directory(dir, ec)) break;
        if (n == 999) return 1;
    }
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code ec; fs::remove_all(p, ec); } } cleanup{dir};
    auto unpack = [&](const std::vector<std::string>& names, std::size_t size, uint32_t declared,
                      std::vector<std::string>& disks) {
        const Bytes zip = sharedZip(names, size, declared);
        const fs::path path = dir / "disks.zip";
        { std::ofstream o(path, std::ios::binary | std::ios::trunc);
          o.write(reinterpret_cast<const char*>(zip.data()), std::streamsize(zip.size())); }
        std::string err;
        return neost::archive::unpackFloppies(path.string(), (dir / "cache").string(), disks, &err);
    };
    std::vector<std::string> disks;
    eq("deux disquettes", unpack({"a.st", "b.st"}, 512, 512, disks), true);
    eq("deux fichiers", int64_t(disks.size()), 2);
    // 300 noms de 1 Mo : rien n'est écrit dans le cache. Le flux partagé tient la preuve
    // légère (sans correctif : 300 Mo).
    std::vector<std::string> many;
    for (int i = 0; i < 300; ++i) many.push_back("d" + std::to_string(i) + ".st");
    eq("total refusé", unpack(many, 1u << 20, 1u << 20, disks), false);
    eq("aucun fichier", int64_t(disks.size()), 0);
    // Les membres qui ne sont pas des disquettes ne comptent pas : ils ne sont pas extraits.
    std::vector<std::string> docs = {"a.st"};
    for (int i = 0; i < 300; ++i) docs.push_back("doc" + std::to_string(i) + ".bin");
    eq("documents ignorés", unpack(docs, 1u << 20, 1u << 20, disks), true);
    eq("une disquette", int64_t(disks.size()), 1);
    eq("STREAM : une entrée par disque", unpack({"raw/t00.0.raw", "raw/t01.1.raw", "hd.raw", "u00.1.raw"},
        512, 512, disks) && disks.size() == 1 && fs::path(disks.front()).filename() == "t00.0.raw"
        && fs::exists(fs::path(disks.front()).parent_path() / "t01.1.raw")
        && !fs::exists(fs::path(disks.front()).parent_path().parent_path() / "hd.raw"), true);
    // Plus gros qu'une image montable (Fdc::loadImage, 8 Mo) : pas extrait.
    eq("membre de 9 Mo", unpack({"big.st"}, 9u << 20, 9u << 20, disks), false);

    auto media = [&](const std::vector<std::string>& names, std::string& folder) {
        const Bytes zip = sharedZip(names, 512, 512);
        const fs::path path = dir / "media.zip";
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(zip.data()), zip.size());
        return neost::archive::unpackMedia(path.string(), (dir / "cache").string(), disks, folder);
    };
    std::string folder;
    eq("ZIP mixte : la disquette prime", media({"GAME.ST", "GAME.PRG"}, folder) &&
       folder.empty() && disks.size() == 1, true);
    const std::vector<std::string> game = {"Demo/", "Demo/DEMO.ToS", "Demo/EMPTY/", "Demo/DATA/LEVEL.DAT",
                                           "__MACOSX/._DEMO.TOS", "../outside.PRG", ".DS_Store"};
    const bool mounted = media(game, folder);
    eq("ZIP de programme : lecteur GEMDOS", mounted && !folder.empty() && disks.empty(), true);
    if (mounted && !folder.empty()) {
        const fs::path root(folder);
        eq("GEMDOS : dossier d'emballage retiré et données conservées",
           fs::is_regular_file(root / "DEMO.ToS") && fs::is_regular_file(root / "DATA/LEVEL.DAT")
           && fs::is_directory(root / "EMPTY") && !fs::exists(root / "outside.PRG")
           && !fs::exists(root / "__MACOSX"), true);
        std::ofstream(root / "DATA/LEVEL.DAT") << "SAVED";
        fs::remove(root / "DEMO.ToS");
        eq("GEMDOS : écritures et suppressions conservées à la réouverture",
           media(game, folder) && fs::path(folder) == root &&
           fs::file_size(root / "DATA/LEVEL.DAT") == 5 && !fs::exists(root / "DEMO.ToS"), true);
    }
    eq("GEMDOS : chemin ambigu refusé sans dossier partiel",
       !media({"DEMO.PRG", "DATA", "DATA/LEVEL.DAT"}, folder) && folder.empty(), true);
    eq("GEMDOS : les métadonnées ne sont pas un programme",
       !media({"README.TXT", "__MACOSX/DEMO.PRG"}, folder) && folder.empty(), true);
    auto gemdosZip = [&](const std::vector<std::string>& names) {
        const Bytes zip = sharedZip(names, 512, 512);
        const fs::path path = dir / "hard-disk.ZIP";
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(zip.data()), zip.size());
        return neost::archive::unpackGemdosZip(path.string(), (dir / "cache").string(), folder);
    };
    const std::vector<std::string> hdFiles = {"Disk/DATA.TXT", "Disk/COPY.ST"};
    const bool mountedHd = gemdosZip(hdFiles);
    eq("HD ZIP : fichiers de données et image disquette comme fichiers GEMDOS",
       mountedHd && fs::is_regular_file(fs::path(folder) / "DATA.TXT")
       && fs::is_regular_file(fs::path(folder) / "COPY.ST"), true);
    if (mountedHd) {
        const fs::path data = fs::path(folder) / "DATA.TXT";
        std::ofstream(data) << "SAVED";
        std::error_code ec;
        eq("HD ZIP : les écritures restent dans le même cache",
           gemdosZip(hdFiles) && fs::path(folder) == data.parent_path() && fs::file_size(data, ec) == 5,
           true);
    }
    eq("HD ZIP : arborescence à lettres conservée",
       gemdosZip({"Archive/C/README.TXT", "Archive/D/WORK.TXT"})
       && fs::is_regular_file(fs::path(folder) / "C/README.TXT")
       && fs::is_regular_file(fs::path(folder) / "D/WORK.TXT"), true);
    eq("HD ZIP : métadonnées seules refusées",
       !gemdosZip({"__MACOSX/DATA.TXT", ".DS_Store", "../outside"}) && folder.empty(), true);
    // Chasse du 2026-12-08 : l'archive était lue en entier avant tout contrôle. Un fichier
    // creux de plus de 1 Gio occupait autant de mémoire avant d'être refusé comme « pas un
    // zip » ; un dossier nommé .zip passait pour un fichier illisible. Échoue sans le
    // correctif (message). Sans fichier creux (resize_file refusé), premier cas sauté.
    {
        const fs::path big = dir / "big.zip";
        { std::ofstream o(big, std::ios::binary); o << "PK"; }
        std::error_code ec;
        fs::resize_file(big, (uint64_t(1) << 30) + 1, ec);
        if (!ec) {
            std::string err;
            eq("archive de plus de 1 Gio", neost::archive::unpackFloppies(big.string(), (dir / "cache").string(), disks, &err), false);
            eq("refusée sur sa taille", err.find("too large") != std::string::npos, true);
        }
        fs::remove(big, ec);
        fs::create_directory(dir / "folder.zip", ec);
        std::string err;
        eq("dossier nommé .zip", neost::archive::unpackFloppies((dir / "folder.zip").string(), (dir / "cache").string(), disks, &err), false);
        eq("refusé comme non-fichier", err.find("not a regular file") != std::string::npos, true);
    }
    std::printf("[archive-total] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
