// =============================================================================
//  MediaScan.cpp — cf. MediaScan.hpp. Déplacé depuis main.cpp (kioskScanDisks)
//  SANS changement de comportement : mêmes bornes, même ordre de tri.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/MediaScan.hpp"
#include "util/ArchiveDisks.hpp"
#include "util/RomProbe.hpp"

#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <unordered_set>

namespace fs = std::filesystem;

namespace neost {
namespace {

std::string lowerOf(std::string s) {
    for (auto& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}

}  // namespace

std::size_t commonPrefixLenCI(const std::string& a, const std::string& b) {
    const std::size_t n = std::min(a.size(), b.size());
    std::size_t i = 0;
    while (i < n && std::tolower((unsigned char)a[i]) == std::tolower((unsigned char)b[i])) ++i;
    return i;
}

bool areSiblingImages(const std::string& a, const std::string& b) {
    if (a == b) return true;
    const std::size_t p = commonPrefixLenCI(a, b);
    if (p < 3) return false;
    std::size_t s = 0;
    const std::size_t maxS = std::min(a.size(), b.size()) - p;   // ne pas empiéter sur le préfixe
    while (s < maxS && a[a.size() - 1 - s] == b[b.size() - 1 - s]) ++s;
    const std::size_t gapA = a.size() - p - s, gapB = b.size() - p - s;
    if (gapA > 12 || gapB > 12) return false;              // le morceau qui diffère doit être court
    return (p + s) * 2 >= std::min(a.size(), b.size());     // préfixe+suffixe couvrent l'essentiel
}

namespace {
// Un jeton d'indice de disquette : « 1 », « b », « d2 », « disk3 », « side a ».
bool diskIndexToken(std::string t) {
    for (const char* p : {"disk", "disc", "side", "face", "d", "s"})
        if (t.size() > std::strlen(p) && t.rfind(p, 0) == 0) { t = t.substr(std::strlen(p)); break; }
    if (t.size() == 1 && t[0] >= 'a' && t[0] <= 'h') return true;
    if (t.empty() || t.size() > 2) return false;
    for (char c : t) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return std::atoi(t.c_str()) <= 9;
}
}  // namespace

bool sameGameOtherDisk(const std::string& a, const std::string& b) {
    if (a == b || !areSiblingImages(a, b)) return false;
    std::size_t i = 0;
    while (i < a.size() && i < b.size() && a[i] == b[i]) ++i;
    auto token = [i](const std::string& s) {
        auto alnum = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; };
        std::size_t lo = i, hi = i;
        while (lo > 0 && alnum(s[lo - 1])) --lo;
        while (hi < s.size() && alnum(s[hi])) ++hi;
        return s.substr(lo, hi - lo);
    };
    return diskIndexToken(token(a)) && diskIndexToken(token(b));
}

std::vector<std::string> gameDisks(const std::string& path, std::size_t& index) {
    index = 0;
    std::vector<std::string> out{path};
    const fs::path p = fs::path(path);
    const std::string self = lowerOf(p.filename().string()), stem = fs::path(self).stem().string();
    const bool archived = archive::isFloppyArchiveName(path);
    std::error_code ec;
    const fs::path folder = p.has_parent_path() ? p.parent_path() : fs::path(".");
    int seen = 0;
    for (fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end && ++seen < 20000 && out.size() < 16; it.increment(ec)) {
        std::error_code e2;
        if (!it->is_regular_file(e2)) continue;
        const std::string name = lowerOf(it->path().filename().string());
        if (name == self) continue;
        // Un lot garde sa nature : des images avec des images, des archives avec des archives.
        const bool fits = archived ? archive::isFloppyArchiveName(name)
                                   : romprobe::isFloppyImageExtension(fs::path(name).extension().string());
        if (fits && sameGameOtherDisk(stem, fs::path(name).stem().string())) out.push_back(it->path().string());
    }
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        return lowerOf(fs::path(a).filename().string()) < lowerOf(fs::path(b).filename().string());
    });
    index = std::size_t(std::find(out.begin(), out.end(), path) - out.begin());
    return out;
}

std::vector<std::string> scanDiskImages(const std::vector<std::string>& dirs,
                                        const std::string& mounted,
                                        const std::string& archiveCache) {
    std::vector<std::string> out;
    std::unordered_set<fs::path> seenPaths;
    std::error_code mountError;
    const fs::path mountedPath = mounted.empty() ? fs::path{} : fs::canonical(mounted, mountError);
    auto add = [&](const std::string& p) {
        // Le même fichier peut provenir de deux dossiers ROM qui se recouvrent,
        // dont l'un est relatif ou passe par un lien symbolique.
        std::error_code ec;
        fs::path key = fs::canonical(p, ec);
        if (ec) key = fs::path(p).lexically_normal();
        if (seenPaths.insert(key).second)
            out.push_back(!mountedPath.empty() && key == mountedPath ? mounted : p);
    };

    auto scanInto = [&add, &archiveCache](const std::string& dir) {
        std::error_code e2;
        if (dir.empty() || !fs::is_directory(dir, e2)) return;
        // ⚠ Le range-for incrémente via operator++() qui LANCE filesystem_error sur un
        // dossier illisible (EACCES) : itération manuelle + skip_permission_denied.
        fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, e2), end;
        // BORNES DURES : profondeur, nombre d'entrées et budget de temps. Ce scan
        // tourne dans le thread d'interface ; sans elles, un dossier vaste le fige.
        constexpr int  kMaxDepth   = 6;
        constexpr long kMaxEntries = 40000;
        const auto     tStart      = std::chrono::steady_clock::now();
        long seen = 0;
        while (!e2 && it != end) {
            if (++seen > kMaxEntries) break;
            if ((seen & 0x3FF) == 0 &&
                std::chrono::steady_clock::now() - tStart > std::chrono::milliseconds(800)) break;
            if (it.depth() >= kMaxDepth) it.disable_recursion_pending();
            const fs::directory_entry& e = *it;
            std::error_code e3;
            if (e.is_regular_file(e3)) {
                const std::string ext = lowerOf(e.path().extension().string());
                if (neost::romprobe::isFloppyImageExtension(ext)) {
                    add(e.path().string());
                } else if (!archiveCache.empty() && archive::isFloppyArchiveName(e.path().string())) {
                    // Archive : ses disquettes si elles sont déjà extraites, sinon
                    // l'archive, que le montage extrait.
                    const auto disks = archive::unpackedFloppies(
                        archive::cachedUnpackDir(e.path().string(), archiveCache));
                    for (const auto& d : disks) add(d);
                    if (disks.empty()) add(e.path().string());
                }
            }
            it.increment(e2);
        }
    };
    for (const auto& d : dirs) scanInto(d);

    const std::string mref = lowerOf(fs::path(mounted).filename().string());
    std::sort(out.begin(), out.end(), [&](const std::string& a, const std::string& b) {
        if ((a == mounted) != (b == mounted)) return a == mounted;
        const std::string an = lowerOf(fs::path(a).filename().string());
        const std::string bn = lowerOf(fs::path(b).filename().string());
        // 1) les VRAIES suites du jeu monté (face A/B, partie 1/2/3) en tête
        if (!mref.empty()) {
            const bool sa = areSiblingImages(an, mref), sb = areSiblingImages(bn, mref);
            if (sa != sb) return sa;
        }
        // 2) puis par proximité de nom (préfixe commun), 3) alphabétique
        const std::size_t pa = commonPrefixLenCI(an, mref);
        const std::size_t pb = commonPrefixLenCI(bn, mref);
        if (pa != pb) return pa > pb;
        return an != bn ? an < bn : a < b;
    });
    return out;
}

}  // namespace neost
