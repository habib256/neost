// =============================================================================
//  ArchiveDisks.cpp — cf. ArchiveDisks.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/ArchiveDisks.hpp"

#include "util/Archive.hpp"
#include "util/ImageKey.hpp"
#include "util/RomProbe.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

namespace fs = std::filesystem;

namespace neost::archive {

namespace {

std::string lowerOf(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string extOf(const std::string& path) { return lowerOf(fs::path(path).extension().string()); }

// Plafond d'une archive lue en mémoire. Les disquettes qu'elle rend tiennent dans
// Reader::kMaxUnpacked (256 Mo) ; la marge couvre les membres qui ne sont pas extraits
// (documents, image de disque dur).
constexpr std::uintmax_t kMaxArchiveBytes = std::uintmax_t(1) << 30;

// Lit l'archive après avoir contrôlé sa nature et sa taille. L'ancienne lecture allait
// jusqu'à la fin du flux sans rien vérifier : une archive de plusieurs gigaoctets occupait
// autant de mémoire avant d'être refusée, un tube ou /dev/zero n'en finissait pas.
bool readAll(const std::string& path, std::vector<uint8_t>& out, std::string& why) {
    std::error_code ec;
    const fs::file_status status = fs::status(path, ec);
    if (ec || !fs::exists(status)) { why = "cannot read the archive"; return false; }
    if (!fs::is_regular_file(status)) { why = "not a regular file"; return false; }
    const std::uintmax_t size = fs::file_size(path, ec);
    if (ec) { why = "cannot read the archive"; return false; }
    if (size > kMaxArchiveBytes) { why = "archive too large (more than 1 GB)"; return false; }
    std::ifstream f(path, std::ios::binary);
    out.resize(std::size_t(size));
    if (!f || (size && !f.read(reinterpret_cast<char*>(out.data()), std::streamsize(size)))) {
        out.clear();
        why = "cannot read the archive";
        return false;
    }
    return true;
}

// Écrit `data` en `path` s'il n'existe pas. Passe par un fichier « .part » renommé :
// une extraction interrompue ne laisse pas une image tronquée que la règle « jamais
// réécrit » rendrait définitive.
bool writeIfAbsent(const fs::path& path, const std::vector<uint8_t>& data) {
    std::error_code ec;
    if (fs::exists(path, ec)) return fs::is_regular_file(path, ec);
    fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".part";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        if (!f) { f.close(); fs::remove(tmp, ec); return false; }
    }
    fs::rename(tmp, path, ec);
    if (ec) { fs::remove(tmp, ec); return false; }
    return true;
}

}  // namespace

// Borne de Fdc::loadImage (kMaxImage) : les plus grosses STX font environ 3 Mo.
static constexpr uint64_t kMaxFloppyBytes = 8u << 20;

bool isMacMetadata(const fs::path& rel) {
    return rel.filename().string().rfind("._", 0) == 0 ||
           std::find(rel.begin(), rel.end(), "__MACOSX") != rel.end();
}

bool isArchiveName(const std::string& path) {
    const std::string e = extOf(path);
    return e == ".zip" || e == ".7z" || e == ".gz";
}

bool isFloppyArchiveName(const std::string& path) {
    const std::string e = extOf(path);
    if (e == ".zip" || e == ".7z") return true;
    return e == ".gz" && romprobe::isFloppyImageName(fs::path(path).stem().string());
}

// La collection parcourt les noms et tailles sans ouvrir les archives encore
// jamais montées. L'empreinte départage les homonymes de même taille.
static fs::path cacheGroup(const fs::path& archive, const fs::path& cacheRoot, std::uintmax_t size) {
    return cacheRoot / "v2" / archive.filename() / std::to_string(size);
}

std::string cachedUnpackDir(const std::string& archive, const std::string& cacheRoot) {
    std::error_code ec;
    const auto size = fs::file_size(archive, ec);
    if (ec) return {};
    const auto group = cacheGroup(archive, cacheRoot, size);
    if (!fs::is_directory(group, ec)) return {};
    // Une copie peut conserver taille et date en remplaçant les octets.
    const auto key = fileImageKey(archive);
    if (key.empty()) return {};
    const auto dir = group / key;
    return fs::is_directory(dir, ec) ? dir.string() : std::string();
}

bool unpackFloppies(const std::string& archive, const std::string& cacheRoot,
                    std::vector<std::string>& disks, std::string* err) {
    disks.clear();
    auto fail = [&](const std::string& why) { if (err) *err = why; return false; };
    std::vector<uint8_t> raw;
    std::string why;
    if (!readAll(archive, raw, why)) return fail(why);
    const auto key = imageKey(hashImageBytes(imageNameHash(archive), raw.data(), raw.size()));
    const auto root = cacheGroup(archive, cacheRoot, raw.size()) / key;
    std::string e;

    if (isGzip(raw)) {
        std::vector<uint8_t> out;
        std::string name;
        if (!gunzip(raw, out, &name, &e)) return fail(e);
        name = safeMemberPath(fs::path(name).filename().string());
        if (!romprobe::isFloppyImageName(name)) name = fs::path(archive).stem().string();
        if (!romprobe::isFloppyImageName(name)) return fail("not a floppy image: " + name);
        const fs::path dst = root / name;
        if (!writeIfAbsent(dst, out)) return fail("cannot write " + dst.string());
        disks.push_back(dst.string());
        return true;
    }

    Reader reader;
    if (!reader.open(raw, &e)) return fail(e);
    struct Found { std::string key, rel; std::size_t index; };
    std::vector<Found> found;
    for (std::size_t i = 0; i < reader.members().size(); ++i) {
        const Member& m = reader.members()[i];
        if (m.directory) continue;
        const std::string rel = safeMemberPath(m.name);
        if (rel.empty() || isMacMetadata(rel) || !romprobe::isFloppyImageName(rel)) continue;
        if (m.size > kMaxFloppyBytes) continue;          // Fdc::loadImage ne le monterait pas
        found.push_back({lowerOf(rel), rel, i});
    }
    if (found.empty()) return fail("no floppy image in the archive");
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.key < b.key; });
    std::string lastErr;
    for (const Found& f : found) {
        const fs::path dst = root / f.rel;
        std::error_code ec;
        if (fs::exists(dst, ec)) {
            if (!fs::is_regular_file(dst, ec)) { lastErr = f.rel + ": not a regular file"; continue; }
        } else {
            std::vector<uint8_t> out;
            std::string e2;
            if (!reader.extract(f.index, out, &e2)) { lastErr = f.rel + ": " + e2; continue; }
            if (!writeIfAbsent(dst, out)) { lastErr = "cannot write " + dst.string(); continue; }
        }
        disks.push_back(dst.string());
    }
    if (disks.empty()) return fail(lastErr.empty() ? std::string("no floppy could be unpacked") : lastErr);
    return true;
}

std::vector<std::string> unpackedFloppies(const std::string& dir) {
    std::vector<std::pair<std::string, std::string>> found;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return {};
    fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (!it->is_regular_file(e2) || !romprobe::isFloppyImageName(it->path().string())) continue;
        const fs::path rel = it->path().lexically_relative(dir);
        if (!isMacMetadata(rel)) found.push_back({lowerOf(rel.generic_string()), it->path().string()});
    }
    // Même ordre qu'unpackFloppies : chemin relatif en minuscules (« Disk 1 of 2 » d'abord).
    std::sort(found.begin(), found.end());
    std::vector<std::string> out;
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

}  // namespace neost::archive
