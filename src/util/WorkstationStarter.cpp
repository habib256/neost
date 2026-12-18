// =============================================================================
//  WorkstationStarter.cpp — cf. WorkstationStarter.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/WorkstationStarter.hpp"

#include "core/TosChoice.hpp"
#include "util/Crc32.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <system_error>

#include "7zAlloc.h"
#include "LzmaDec.h"

namespace fs = std::filesystem;

namespace neost::wsstarter {

namespace {

constexpr uint64_t kMaxImage = 256ull << 20;      // un disque IDE de bureau, largement
constexpr uint32_t kMaxDictionary = 64u << 20;    // le fabricant écrit 32 Mio
const ISzAlloc kAlloc = {SzAlloc, SzFree};

bool fail(std::string* err, const std::string& why) {
    if (err) *err = why;
    return false;
}

void trim(std::string& s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    s.erase(0, i);
}

bool parseU64(const std::string& s, uint64_t& v, int base = 10) {
    if (s.empty()) return false;
    char* end = nullptr;
    const unsigned long long r = std::strtoull(s.c_str(), &end, base);
    if (!end || *end || s[0] == '-') return false;
    v = r;
    return true;
}

// Nom de thème sûr pour un chemin et un manifeste : minuscules seulement.
bool plainName(const std::string& s) {
    return !s.empty() && s.size() <= 32 &&
           std::all_of(s.begin(), s.end(), [](char c) { return c >= 'a' && c <= 'z'; });
}

bool writeFile(const fs::path& path, const void* data, std::size_t n, std::string* err) {
    std::FILE* f = neost::u8::fopen(neost::u8::string(path).c_str(), "wb");
    if (!f) return fail(err, "cannot create " + neost::u8::string(path));
    const bool ok = std::fwrite(data, 1, n, f) == n;
    const bool closed = std::fclose(f) == 0;
    return (ok && closed) || fail(err, "cannot write " + neost::u8::string(path));
}

bool readAll(const fs::path& path, std::vector<uint8_t>& out, std::size_t limit) {
    std::FILE* f = neost::u8::fopen(neost::u8::string(path).c_str(), "rb");
    if (!f) return false;
    out.clear();
    uint8_t buf[65536];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
        if (out.size() + n > limit) { std::fclose(f); return false; }
        out.insert(out.end(), buf, buf + n);
    }
    const bool ok = !std::ferror(f);
    std::fclose(f);
    return ok;
}

// Restes d'installations interrompues (plus d'une heure) : jamais pris pour un profil,
// on les retire pour ne pas laisser 31 Mio par essai.
void removeStaleTemporaries(const fs::path& parent) {
    std::error_code ec;
    const auto now = fs::file_time_type::clock::now();
    for (fs::directory_iterator it(parent, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = neost::u8::string(it->path().filename());
        if (name.rfind(".neost-install-", 0) != 0) continue;
        std::error_code e2;
        const auto when = fs::last_write_time(it->path(), e2);
        if (!e2 && now - when > std::chrono::hours(1)) fs::remove_all(it->path(), e2);
    }
}

}  // namespace

const Image* Index::find(const std::string& theme) const {
    for (const auto& image : images)
        if (image.theme == theme) return &image;
    return nullptr;
}

bool readIndex(const std::string& iniPath, Index& out, std::string* err) {
    std::ifstream in(neost::u8::path(iniPath));
    if (!in) return fail(err, "missing " + iniPath);
    out = Index{};
    std::string line, section;
    bool formatOk = false;
    Image* current = nullptr;
    while (std::getline(in, line)) {
        trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (line.front() == '[') {
            if (line.back() != ']') return fail(err, "bad section in " + iniPath);
            section = line.substr(1, line.size() - 2);
            current = nullptr;
            if (section != "starter") {
                if (!plainName(section)) return fail(err, "bad theme name in " + iniPath);
                out.images.push_back(Image{});
                current = &out.images.back();
                current->theme = section;
            }
            continue;
        }
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        if (section == "starter") {
            if (key == "format") formatOk = value == "1";
            else if (key == "archive") out.archive = value;
            else if (key == "archive_size" && !parseU64(value, out.archiveSize)) return fail(err, "bad archive_size");
        } else if (current) {
            uint64_t v = 0;
            if (key == "offset") { if (!parseU64(value, current->offset)) return fail(err, "bad offset"); }
            else if (key == "size") { if (!parseU64(value, current->size)) return fail(err, "bad size"); }
            else if (key == "crc32") {
                if (!parseU64(value, v, 16) || v > 0xFFFFFFFFull) return fail(err, "bad crc32");
                current->crc32 = uint32_t(v);
            }
            else if (key == "resolution") current->resolution = value;
            else if (key == "mint_sha256") current->mintSha256 = value;
            else if (key == "fvdi_sha256") current->fvdiSha256 = value;
        }
    }
    if (!formatOk) return fail(err, "unsupported starter.ini (expected format=1)");
    // Le flux est un fichier voisin, jamais un chemin : pas de séparateur ni de « .. ».
    if (out.archive.empty() || out.archive.find_first_of("/\\:") != std::string::npos || out.archive[0] == '.')
        return fail(err, "bad archive name in starter.ini");
    for (const auto& image : out.images)
        if (image.size == 0 || image.size > kMaxImage || image.size % 512 || image.resolution.empty())
            return fail(err, "bad disk entry for " + image.theme);
    return true;
}

bool lzmaAloneRange(const std::string& path, uint64_t from, uint64_t n, std::vector<uint8_t>& out,
                    std::string* err) {
    if (n > kMaxImage) return fail(err, "requested range too large");
    std::unique_ptr<std::FILE, int (*)(std::FILE*)> f(neost::u8::fopen(path.c_str(), "rb"), std::fclose);
    if (!f) return fail(err, "cannot open " + path);
    uint8_t header[LZMA_PROPS_SIZE + 8];
    if (std::fread(header, 1, sizeof header, f.get()) != sizeof header) return fail(err, "truncated LZMA header");
    const uint32_t dict = uint32_t(header[1]) | uint32_t(header[2]) << 8 | uint32_t(header[3]) << 16 |
                          uint32_t(header[4]) << 24;
    if (header[0] >= 9 * 5 * 5 || dict > kMaxDictionary) return fail(err, "unsupported LZMA properties");
    uint64_t total = 0;
    bool known = false;
    for (int i = 7; i >= 0; --i) {
        total = (total << 8) | header[LZMA_PROPS_SIZE + i];
        if (header[LZMA_PROPS_SIZE + i] != 0xFF) known = true;
    }
    if (known && from + n > total) return fail(err, "range beyond the end of the LZMA stream");

    CLzmaDec dec;
    LzmaDec_CONSTRUCT(&dec);
    if (LzmaDec_Allocate(&dec, header, LZMA_PROPS_SIZE, &kAlloc) != SZ_OK) return fail(err, "out of memory");
    LzmaDec_Init(&dec);
    out.clear();
    out.reserve(std::size_t(n));
    std::vector<uint8_t> in(1 << 20), buf(1 << 20);
    std::size_t inPos = 0, inSize = 0;
    uint64_t pos = 0;
    bool ok = false;
    std::string why = "truncated LZMA stream";
    while (out.size() < n) {
        if (inPos == inSize) {
            inSize = std::fread(in.data(), 1, in.size(), f.get());
            inPos = 0;
            if (inSize == 0) break;
        }
        SizeT outLen = buf.size(), inLen = inSize - inPos;
        ELzmaStatus status;
        if (LzmaDec_DecodeToBuf(&dec, buf.data(), &outLen, in.data() + inPos, &inLen, LZMA_FINISH_ANY, &status) != SZ_OK) {
            why = "corrupt LZMA data";
            break;
        }
        inPos += inLen;
        // Recopier la part de [from, from + n) qui tombe dans ce morceau.
        const uint64_t chunkEnd = pos + outLen;
        if (chunkEnd > from && pos < from + n) {
            const uint64_t a = std::max(pos, from), b = std::min(chunkEnd, from + n);
            out.insert(out.end(), buf.begin() + std::ptrdiff_t(a - pos), buf.begin() + std::ptrdiff_t(b - pos));
        }
        pos = chunkEnd;
        if (status == LZMA_STATUS_FINISHED_WITH_MARK) break;
        if (outLen == 0 && inLen == 0) break;
    }
    ok = out.size() == n;
    LzmaDec_Free(&dec, &kAlloc);
    return ok || fail(err, why);
}

bool install(const std::string& starterDir, const std::string& theme, const std::string& rom,
             const std::string& destination, std::string* err) {
    std::error_code ec;
    const fs::path dest = neost::u8::path(destination);
    if (fs::exists(fs::symlink_status(dest, ec)))
        return fail(err, destination + " already exists");
    Index index;
    const fs::path dir = neost::u8::path(starterDir);
    if (!readIndex(neost::u8::string(dir / "starter.ini"), index, err)) return false;
    const Image* image = index.find(theme);
    if (!image) return fail(err, "the starter disk has no " + theme + " Workstation");
    const fs::path archive = dir / neost::u8::path(index.archive);
    const auto archiveSize = fs::file_size(archive, ec);
    if (ec || (index.archiveSize && archiveSize != index.archiveSize))
        return fail(err, "starter disk missing or incomplete: " + neost::u8::string(archive));

    // ROM d'abord : moins cher qu'une décompression, même verdict que prepareWorkstation.
    std::vector<uint8_t> tos;
    neost::TosInfo info;
    if (!readAll(neost::u8::path(rom), tos, 1u << 20) || !neost::readTosInfo(tos.data(), tos.size(), info) ||
        !info.emuTos || info.size != 512u * 1024 || info.country != 0)
        return fail(err, "expected the 512 KiB US EmuTOS ROM at " + rom);

    std::vector<uint8_t> disk;
    if (!lzmaAloneRange(neost::u8::string(archive), image->offset, image->size, disk, err)) return false;
    if (neost::crc32(disk.data(), disk.size()) != image->crc32) return fail(err, "starter disk CRC mismatch");

    const fs::path parent = dest.parent_path();
    fs::create_directories(parent, ec);
    if (ec) return fail(err, "cannot create " + neost::u8::string(parent));
    removeStaleTemporaries(parent);
    std::random_device rd;
    char tag[16];
    std::snprintf(tag, sizeof tag, "%08x", unsigned(rd()));
    const fs::path temp = parent / neost::u8::path(".neost-install-" + neost::u8::string(dest.filename()) + "-" + tag);
    if (!fs::create_directory(temp, ec) || ec) return fail(err, "cannot create " + neost::u8::string(temp));
    const auto abandon = [&](const std::string& why) {
        std::error_code e2;
        fs::remove_all(temp, e2);
        return fail(err, why);
    };
    std::string why;
    const std::string manifest = "[workstation]\nformat=1\ntheme=" + theme + "\nresolution=" + image->resolution +
                                 "\nmint_sha256=" + image->mintSha256 + "\nfvdi_sha256=" + image->fvdiSha256 +
                                 "\nsource=package\n";
    const std::string readme =
        "NeoST Workstation | FreeMiNT + XaAES + TeraDesk\n"
        "Installed by NeoST from its starter disk. Select this Workstation in the model menu,\n"
        "or start it with neost --workstation <this directory>.\n"
        "Shared is mounted on P: when the Workstation is opened from the model menu.\n"
        "Quit applications before closing NeoST, and keep a backup of workstation.img.\n"
        "Sources and licences: README.TXT on drive C: and docs/WORKSTATION.md.\n";
    if (!writeFile(temp / "workstation.img", disk.data(), disk.size(), &why) ||
        !writeFile(temp / "etos512us.img", tos.data(), tos.size(), &why) ||
        !writeFile(temp / "README.txt", readme.data(), readme.size(), &why) ||
        !fs::create_directory(temp / "Shared", ec) ||
        // Le manifeste en dernier : sans lui, le dossier temporaire n'est pas un profil.
        !writeFile(temp / "workstation.ini", manifest.data(), manifest.size(), &why))
        return abandon(why.empty() ? "cannot write the Workstation files" : why);
    if (fs::exists(fs::symlink_status(dest, ec))) return abandon(destination + " already exists");
    fs::rename(temp, dest, ec);
    if (ec) return abandon("cannot move the Workstation into " + destination + ": " + ec.message());
    return true;
}

}  // namespace neost::wsstarter
