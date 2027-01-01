// =============================================================================
//  ArchiveDisks.cpp — cf. ArchiveDisks.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/ArchiveDisks.hpp"
#include "io/KryoFlux.hpp"
#include "util/Utf8Io.hpp"

#include "util/Archive.hpp"
#include "util/ImageKey.hpp"
#include "util/RomProbe.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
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

// Lit l'archive APRÈS avoir contrôlé sa nature et sa taille : lue jusqu'à la fin du flux,
// une archive de plusieurs gigaoctets occuperait autant de mémoire avant d'être refusée,
// et un tube ou /dev/zero n'en finirait pas.
bool readAll(const std::string& path, std::vector<uint8_t>& out, std::string& why) {
    std::error_code ec;
    const fs::file_status status = fs::status(path, ec);
    if (ec || !fs::exists(status)) { why = "cannot read the archive"; return false; }
    if (!fs::is_regular_file(status)) { why = "not a regular file"; return false; }
    const std::uintmax_t size = fs::file_size(path, ec);
    if (ec) { why = "cannot read the archive"; return false; }
    if (size > kMaxArchiveBytes) { why = "archive too large (more than 1 GB)"; return false; }
    std::ifstream f(neost::u8::path(path), std::ios::binary);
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
        std::ofstream f(neost::u8::path(tmp), std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        if (!f) { f.close(); fs::remove(tmp, ec); return false; }
    }
    fs::rename(tmp, path, ec);
    if (ec) { fs::remove(tmp, ec); return false; }
    return true;
}

constexpr uint32_t kNoDate = (1u << 5 | 1u) << 16;   // 1er janvier 1980 : l'archive ne dit rien

uint32_t stampOf(const Member& m) {
    const int day = m.dosDate & 31, month = m.dosDate >> 5 & 15;
    const int hour = m.dosTime >> 11, minute = m.dosTime >> 5 & 63, second = (m.dosTime & 31) * 2;
    const bool valid = day && month >= 1 && month <= 12 && hour < 24 && minute < 60 && second < 60;
    return valid ? uint32_t(m.dosDate) << 16 | m.dosTime : kNoDate;
}

// Heure LOCALE de l'hôte, comme GemdosHd la relit : l'Atari retrouve la date de l'archive.
std::time_t hostTime(uint32_t stamp) {
    std::tm t{};
    t.tm_year = int(stamp >> 25) + 80;
    t.tm_mon = int(stamp >> 21 & 15) - 1;
    t.tm_mday = int(stamp >> 16 & 31);
    t.tm_hour = int(stamp >> 11 & 31);
    t.tm_min = int(stamp >> 5 & 63);
    t.tm_sec = int(stamp & 31) * 2;
    t.tm_isdst = -1;
    return std::mktime(&t);
}

}  // namespace

void UnpackedDates::file(const fs::path& path, const Member& m) {
    const uint32_t stamp = stampOf(m);
    const std::time_t when = hostTime(stamp);
    if (when == std::time_t(-1)) return;
    struct utimbuf tb{};
    tb.actime = tb.modtime = when;
    if (neost::u8::utime(neost::u8::string(path).c_str(), &tb) == 0) files_[path] = stamp;
}

void UnpackedDates::folder(const fs::path& path, const Member& m) {
    if (m.dosDate) folders_[path] = stampOf(m);
}

void UnpackedDates::folders(const fs::path& root) const {
    if (files_.empty()) return;
    std::error_code ec;
    std::vector<fs::path> dirs{root};
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e2;
        if (!it->is_symlink(e2) && it->is_directory(e2)) dirs.push_back(it->path());
    }
    std::map<fs::path, uint32_t> newest;
    for (const auto& [path, stamp] : files_)
        for (fs::path up = path.parent_path(); ; up = up.parent_path()) {
            uint32_t& n = newest[up];
            n = std::max(n, stamp);
            if (up == root || up == up.parent_path()) break;
        }
    for (const auto& dir : dirs) {
        uint32_t stamp = kNoDate;
        if (const auto own = folders_.find(dir); own != folders_.end()) stamp = own->second;
        else if (const auto inside = newest.find(dir); inside != newest.end()) stamp = inside->second;
        const std::time_t when = hostTime(stamp);
        if (when == std::time_t(-1)) continue;
        struct utimbuf tb{};
        tb.actime = tb.modtime = when;
        neost::u8::utime(neost::u8::string(dir).c_str(), &tb);
    }
}

// Bornes de Fdc::loadImage : les plus grosses STX font environ 3 Mo, une capture de flux des dizaines.
static uint64_t maxFloppyBytes(const std::string& name) {
    if (kryoflux::isFirstTrack(name)) return kryoflux::kMaxTrack;
    const std::string ext = extOf(name);
    return ext == ".scp" ? 192u << 20 : ext == ".ctr" ? 64u << 20 : 8u << 20;
}

bool isMacMetadata(const fs::path& rel) {
    return rel.filename().string().rfind("._", 0) == 0 ||
           std::find(rel.begin(), rel.end(), "__MACOSX") != rel.end();
}

bool isArchiveName(const std::string& path) {
    const std::string e = extOf(path);
    return e == ".zip" || e == ".7z" || e == ".gz";
}

bool isZipArchiveName(const std::string& path) {
    const std::string e = extOf(path);
    return e == ".zip" || e == ".gemdos";   // `.gemdos` : le ZIP d'un disque dur (docs/LIBRETRO.md)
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

namespace {

struct ArchiveEntry { fs::path rel; std::size_t index; };

#ifdef _WIN32
bool usableArchivePath(const fs::path& path) {
    for (const auto& part : path) {
        const std::string name = part.string();
        if (name.find_first_of("<>:\"|?*") != std::string::npos || name.back() == '.' || name.back() == ' ')
            return false;
        auto base = lowerOf(name.substr(0, name.find('.')));
        base.erase(base.find_last_not_of(' ') + 1);
        if (base == "con" || base == "prn" || base == "aux" || base == "nul" ||
            base == "conin$" || base == "conout$" ||
            (base.size() == 4 && (base.compare(0, 3, "com") == 0 || base.compare(0, 3, "lpt") == 0)
             && base[3] >= '0' && base[3] <= '9')) return false;
    }
    return true;
}
#endif

bool unpackGemdos(Reader& reader, const std::vector<ArchiveEntry>& entries,
                  const fs::path& root, std::string& gemdosDir, std::string& err) {
    const auto& members = reader.members();
    uint64_t size = 0;
    for (const auto& entry : entries) size += members[entry.index].size;
    if (size > Reader::kMaxUnpacked) { err = "GEMDOS archive too large"; return false; }

    // Comme dans le lecteur web, retire le dossier d'emballage d'un seul jeu,
    // sauf s'il désigne une lettre de lecteur GEMDOS.
    const fs::path top = *entries.front().rel.begin();
    const std::string letter = lowerOf(top.string());
    const bool driveLetter = letter.size() == 1 && letter[0] >= 'c' && letter[0] <= 'z';
    const bool unwrap = !driveLetter && std::all_of(entries.begin(), entries.end(), [&](const ArchiveEntry& e) {
        return *e.rel.begin() == top && (e.rel != top || members[e.index].directory);
    });

    const fs::path drive = root / "drive";
    std::error_code ec;
    if (fs::is_directory(fs::symlink_status(drive, ec))) { gemdosDir = drive.string(); return true; }
    err = "cannot create the GEMDOS archive cache";
    fs::create_directories(root.parent_path(), ec);
    if (ec) return false;
    // Une extraction complète devient visible en un seul renommage. Le dossier
    // « drive » distingue une copie publiée, même si le jeu a effacé son contenu.
    fs::path stage;
    for (int i = 0; i < 128; ++i) {
        const auto candidate = root.string() + ".part-" + std::to_string(i);
        if (fs::create_directory(candidate, ec)) { stage = candidate; break; }
        if (ec && ec != std::errc::file_exists) return false;
    }
    if (stage.empty()) return false;
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code ignored; if (!path.empty()) fs::remove_all(path, ignored); }
    } cleanup{stage};
    if (!fs::create_directory(stage / "drive", ec)) return false;
    std::vector<uint8_t> data;
    UnpackedDates dates;
    for (const auto& entry : entries) {
        if (unwrap && entry.rel == top) continue;
        const fs::path path = stage / "drive" / (unwrap ? entry.rel.lexically_relative(top) : entry.rel);
        err = "cannot write " + entry.rel.generic_string();
        if (members[entry.index].directory) {
            fs::create_directories(path, ec);
            if (ec) return false;
            dates.folder(path.lexically_normal(), members[entry.index]);
            continue;
        }
        fs::create_directories(path.parent_path(), ec);
        if (ec) return false;
        const bool exists = fs::exists(path, ec);
        if (exists || ec) return false;
        if (!reader.extract(entry.index, data, &err)) return false;
        std::ofstream file(neost::u8::path(path), std::ios::binary);
        if (!data.empty()) file.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        file.close();
        if (!file) { err = "cannot write " + entry.rel.generic_string(); return false; }
        dates.file(path, members[entry.index]);
    }
    dates.folders(stage / "drive");
    fs::rename(stage, root, ec);
    if (!ec) cleanup.path.clear();
    else if (!fs::is_directory(fs::symlink_status(drive, ec))) {
        err = "cannot publish the GEMDOS archive cache";
        return false;
    }
    gemdosDir = drive.string();
    return true;
}

enum class ArchiveUse { Floppies, DetectMedia, GemdosZip };

bool unpackArchive(const std::string& archive, const std::string& cacheRoot, ArchiveUse use,
                   std::vector<std::string>& disks, std::string* gemdosDir, std::string* err) {
    disks.clear();
    if (err) err->clear();
    auto fail = [&](const std::string& why) { if (err) *err = why; return false; };
    std::vector<uint8_t> raw;
    std::string why;
    if (!readAll(archive, raw, why)) return fail(why);
    const bool zip = isZip(raw);
    const bool forceGemdos = use == ArchiveUse::GemdosZip;
    if (forceGemdos && !zip) return fail("not a ZIP archive");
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
        if (out.empty() || out.size() > maxFloppyBytes(name)) return fail("invalid floppy size: " + name);
        const fs::path dst = root / name;
        if (!writeIfAbsent(dst, out)) return fail("cannot write " + dst.string());
        disks.push_back(dst.string());
        return true;
    }

    Reader reader;
    if (!reader.open(raw, &e)) return fail(e);
    struct Found { std::string key, rel; std::size_t index; };
    std::vector<Found> found;
    // Deux membres homonymes auraient le même fichier dans le cache. Détecter
    // l'ambiguïté avant la première écriture, y compris pour les pistes annexes.
    std::unordered_set<std::string> paths;
    std::vector<ArchiveEntry> entries;
    const bool allowGemdos = use != ArchiveUse::Floppies && zip;
    bool hasFloppy = false, hasProgram = false;
    for (std::size_t i = 0; i < reader.members().size(); ++i) {
        const Member& m = reader.members()[i];
        const std::string rel = safeMemberPath(m.name);
        if (rel.empty() || isMacMetadata(rel)) continue;
        if (!forceGemdos && !m.directory && romprobe::isFloppyImageName(rel)) {
            hasFloppy = true;
            if (!paths.insert(rel).second) return fail("duplicate floppy image: " + rel);
            if (m.size && m.size <= maxFloppyBytes(rel)) found.push_back({lowerOf(rel), rel, i});
        }
        if (allowGemdos && rel.find(':') == std::string::npos && fs::path(rel).filename() != ".DS_Store") {
#ifdef _WIN32
            if (!usableArchivePath(rel)) continue;
#endif
            entries.push_back({fs::path(rel), i});
            if (!m.directory) {
                const std::string ext = extOf(rel);
                hasProgram = hasProgram || ext == ".prg" || ext == ".tos";
            }
        }
    }
    if (!hasFloppy && allowGemdos && (hasProgram || forceGemdos)) {
        if (entries.empty()) return fail("no usable files or folders in the ZIP");
        const auto gemdosRoot = cacheGroup(archive, fs::path(cacheRoot) / "gemdos", raw.size()) / key;
        return unpackGemdos(reader, entries, gemdosRoot, *gemdosDir, e) ? true : fail(e);
    }
    if (found.empty()) return fail(allowGemdos && !hasFloppy
        ? "no floppy image or PRG/TOS program in the archive" : "no floppy image in the archive");
    // Une capture STREAM forme une seule disquette. Extraire ses pistes annexes
    // avant de publier la première dans le cache, sans y ajouter les .raw de disques durs.
    std::unordered_map<std::string, uint64_t> streams;
    for (const auto& f : found)
        if (kryoflux::isFirstTrack(f.rel)) streams.emplace(f.rel, reader.members()[f.index].size);
    if (!streams.empty()) {
        uint64_t total = 0;
        for (const auto& f : found) total += reader.members()[f.index].size;
        std::vector<Found> siblings;
        for (std::size_t i = 0; i < reader.members().size(); ++i) {
            const auto& member = reader.members()[i];
            if (member.directory) continue;
            const auto rel = safeMemberPath(member.name);
            const auto first = kryoflux::firstTrack(rel);
            const auto group = streams.find(first);
            if (first == rel || group == streams.end()) continue;
            if (!paths.insert(rel).second) return fail("duplicate KryoFlux track: " + rel);
            if (!member.size || member.size > kryoflux::kMaxTrack)
                return fail("invalid KryoFlux track size: " + rel);
            total += member.size;
            group->second += member.size;
            if (group->second > kryoflux::kMaxDisk || total > Reader::kMaxUnpacked)
                return fail("KryoFlux archive too large");
            siblings.push_back({{}, rel, i});
        }
        for (const auto& f : siblings) {
            std::error_code ec;
            if (fs::is_regular_file(root / f.rel, ec)) continue;
            std::vector<uint8_t> data;
            if (!reader.extract(f.index, data, &e)) return fail(f.rel + ": " + e);
            if (!writeIfAbsent(root / f.rel, data)) return fail("cannot write " + f.rel);
        }
    }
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

}  // namespace

bool unpackFloppies(const std::string& archive, const std::string& cacheRoot,
                    std::vector<std::string>& disks, std::string* err) {
    return unpackArchive(archive, cacheRoot, ArchiveUse::Floppies, disks, nullptr, err);
}

bool unpackMedia(const std::string& archive, const std::string& cacheRoot,
                 std::vector<std::string>& disks, std::string& gemdosDir, std::string* err) {
    gemdosDir.clear();
    return unpackArchive(archive, cacheRoot, ArchiveUse::DetectMedia, disks, &gemdosDir, err);
}

bool unpackGemdosZip(const std::string& archive, const std::string& cacheRoot,
                     std::string& gemdosDir, std::string* err) {
    gemdosDir.clear();
    std::vector<std::string> disks;
    return unpackArchive(archive, cacheRoot, ArchiveUse::GemdosZip, disks, &gemdosDir, err);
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
