// Zip : la taille TOTALE des disquettes extraites est bornée comme celle d'un 7z, et un
// membre plus gros qu'une disquette montable n'est pas extrait. Les membres d'un zip peuvent
// partager un même flux : 33 Ko donnaient 402 Mo dans le cache, sans autre limite que les
// 65 534 entrées du format. Échoue sans le correctif.
#include "util/Archive.hpp"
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
        dir = fs::temp_directory_path() / ("neost-archive-total-" + std::to_string(n));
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
    // Plus gros qu'une image montable (Fdc::loadImage, 8 Mo) : pas extrait.
    eq("membre de 9 Mo", unpack({"big.st"}, 9u << 20, 9u << 20, disks), false);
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
