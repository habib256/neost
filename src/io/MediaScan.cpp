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
#include <unordered_map>
#include <cstring>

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

namespace {
// Premier indice de disque d'un nom en minuscules, au sens de l'expression
// ((?:[^a-z0-9](?:disk|disc|side|face|d)[ _-]*)(0?[1-9]|[a-h])(?=$|[^a-z0-9])|_([a-h])$)
// cherchée de gauche à droite. Rend le début de la correspondance, et la place de
// l'indice dans `at` et `len`. std::regex coûtait 20 µs par nom, sur le fil de
// l'interface et à chaque relevé de la bibliothèque (toutes les deux secondes).
std::size_t diskMarker(const std::string& s, std::size_t& at, std::size_t& len) {
    auto alnum = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    auto boundary = [&](std::size_t i) { return i == s.size() || !alnum(s[i]); };
    const std::size_t n = s.size();
    for (std::size_t p = 0; p < n; ++p) {
        if (alnum(s[p])) continue;
        for (const char* word : {"disk", "disc", "side", "face", "d"}) {
            const std::size_t w = std::strlen(word);
            if (s.compare(p + 1, w, word) != 0) continue;
            std::size_t r = p + 1 + w;
            while (r < n && (s[r] == ' ' || s[r] == '_' || s[r] == '-')) ++r;
            if (r >= n) continue;
            const char c = s[r];
            if (c == '0' && r + 1 < n && s[r + 1] >= '1' && s[r + 1] <= '9' && boundary(r + 2)) {
                at = r; len = 2; return p;
            }
            if (((c >= '1' && c <= '9') || (c >= 'a' && c <= 'h')) && boundary(r + 1)) {
                at = r; len = 1; return p;
            }
        }
        if (s[p] == '_' && p + 2 == n && s[p + 1] >= 'a' && s[p + 1] <= 'h') {
            at = p + 1; len = 1; return p;
        }
    }
    return std::string::npos;
}
}  // namespace

std::vector<std::vector<std::size_t>> groupLibraryDisks(const std::vector<std::string>& paths) {
    // Conserver le dossier, le format et les mentions d'édition. Un numéro
    // isolé peut être une suite du jeu. N'accepter que les indices explicites.
    std::unordered_map<std::string, std::size_t> first;
    std::vector<std::vector<std::size_t>> groups;
    std::vector<int> rank(paths.size());
    for (std::size_t i = 0; i < paths.size(); ++i) {
        const fs::path file(paths[i]);
        std::string stem = lowerOf(file.stem().string());
        std::size_t at = 0, len = 0;
        const std::size_t found = stem.empty() ? std::string::npos : diskMarker(stem, at, len);
        if (found != std::string::npos && found > 0) {
            const char c = stem[at + len - 1];
            const bool letter = c >= 'a';
            rank[i] = letter ? c - 'a' + 1 : c - '0';
            stem.replace(at, len, letter ? "@letter" : "@number");
            const auto key = file.parent_path().string() + "/" + stem + lowerOf(file.extension().string());
            const auto slot = first.emplace(key, groups.size());
            if (!slot.second) {
                groups[slot.first->second].push_back(i);
                continue;
            }
        }
        groups.push_back({i});
    }
    std::vector<std::vector<std::size_t>> out;
    for (auto& g : groups) {
        if (g.size() > 1) {
            std::stable_sort(g.begin(), g.end(), [&](auto a, auto b) { return rank[a] < rank[b]; });
            // Un lot incomplet ou ambigu ne doit masquer aucune entrée.
            bool complete = true;
            for (std::size_t i = 0; i < g.size(); ++i)
                if (rank[g[i]] != int(i + 1)) complete = false;
            if (!complete) {
                for (auto i : g) out.push_back({i});
                continue;
            }
        }
        out.push_back(std::move(g));
    }
    return out;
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
