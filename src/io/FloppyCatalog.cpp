// =============================================================================
//  FloppyCatalog.cpp — cf. FloppyCatalog.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/FloppyCatalog.hpp"

#include <algorithm>
#include <bitset>
#include <cctype>
#include <string_view>

namespace neost {
namespace {

uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }

std::string upper(std::string s) {
    for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// Une entrée de répertoire FAT (32 octets) → nom 8.3. Faux pour une entrée libre,
// effacée, « . » / « .. » ou une étiquette de volume.
bool parseEntry(const uint8_t* e, FloppyEntry& out) {
    if (e[0] == 0x00 || e[0] == 0xE5 || e[0] == '.') return false;
    out.attr = e[11];
    if (out.attr & 0x08) return false;
    std::string base(reinterpret_cast<const char*>(e), 8), ext(reinterpret_cast<const char*>(e + 8), 3);
    while (!base.empty() && base.back() == ' ') base.pop_back();
    while (!ext.empty() && ext.back() == ' ') ext.pop_back();
    // Un octet de contrôle ou un séparateur dans le nom brut ne doit pas
    // devenir une partie du chemin GEMDOS proposé au lancement.
    const auto invalid = [](unsigned char c) {
        return c < 32 || std::string_view("\"*/:<>?\\|.").find(char(c)) != std::string_view::npos;
    };
    if (base.empty() || std::any_of(e, e + 11, invalid)) return false;
    out.name = upper(ext.empty() ? base : base + "." + ext);
    out.size = uint32_t(e[28] | (e[29] << 8) | (e[30] << 16) | (uint32_t(e[31]) << 24));
    return true;
}

bool isProgram(const std::string& name) {
    const auto dot = name.rfind('.');
    if (dot == std::string::npos) return false;
    const std::string ext = upper(name.substr(dot + 1));
    return ext == "PRG" || ext == "TOS" || ext == "APP";
}

bool isUtility(const std::string& name) {
    static const char* const kUtil[] = {"INSTALL", "SETUP", "CONFIG", "README", "READ", "LISEZ",
                                        "DOC", "PRINT", "FORMAT", "COPY", "HDINST", "UNINST"};
    const std::string n = upper(name);
    for (const char* u : kUtil)
        if (n.rfind(u, 0) == 0) return true;
    return false;
}

}  // namespace

bool readFloppyCatalog(const SectorReader& read, FloppyCatalog& out) {
    out = FloppyCatalog{};
    uint8_t boot[512];
    if (!read || !read(0, boot)) return false;
    // [B] Atari « ST BIOS » / GEMDOS : un secteur de boot est exécutable quand la somme
    // de ses 256 mots big-endian vaut $1234 (le BIOS l'exécute alors au démarrage).
    uint16_t sum = 0;
    for (int i = 0; i < 512; i += 2) sum = uint16_t(sum + ((boot[i] << 8) | boot[i + 1]));
    out.bootable = sum == 0x1234;

    // [B] BPB du secteur de boot, petit-boutiste : octets par secteur $0B, secteurs par
    // cluster $0D, secteurs réservés $0E, FAT $10, entrées racine $11, secteurs par FAT $16.
    const int bps = le16(boot + 0x0B), spc = boot[0x0D], reserved = le16(boot + 0x0E);
    const int fats = boot[0x10], rootEntries = le16(boot + 0x11), spf = le16(boot + 0x16);
    if (bps != 512 || spc < 1 || spc > 8 || fats < 1 || fats > 2 || rootEntries < 16 || rootEntries > 512
        || spf < 1 || spf > 16)
        return false;
    const int rootStart = (reserved ? reserved : 1) + fats * spf;
    const int rootSectors = (rootEntries * 32 + 511) / 512;
    const int dataStart = rootStart + rootSectors;

    std::vector<std::pair<std::string, int>> dirs;
    std::vector<std::pair<int, uint32_t>> infs;          // DESKTOP.INF, NEWDESK.INF : cluster, taille
    uint8_t sec[512];
    for (int s = 0; s < rootSectors; ++s) {
        if (!read(rootStart + s, sec)) {
            out.root.clear();  // aucun candidat issu d'une racine incomplète
            return false;
        }
        bool end = false;
        // Les octets de remplissage du dernier secteur ne sont pas des entrées.
        const int bytes = std::min(512, rootEntries * 32 - s * 512);
        for (int i = 0; i < bytes; i += 32) {
            if (sec[i] == 0x00) { end = true; break; }
            FloppyEntry e;
            if (!parseEntry(sec + i, e)) continue;
            if (e.attr & 0x10) dirs.push_back({e.name, le16(sec + i + 26)});
            else if (e.name == "DESKTOP.INF" || e.name == "NEWDESK.INF") infs.push_back({le16(sec + i + 26), e.size});
            out.root.push_back(std::move(e));
        }
        if (end) break;
    }
    if (dirs.empty() && infs.empty()) return true;
    std::vector<uint8_t> fat(std::size_t(spf) * 512);
    for (int s = 0; s < spf; ++s)
        if (!read((reserved ? reserved : 1) + s, fat.data() + std::size_t(s) * 512)) return true;
    auto next = [&](int c) {
        const std::size_t off = std::size_t(c) * 3 / 2;
        if (off + 1 >= fat.size()) return 0;
        const int v = fat[off] | (fat[off + 1] << 8);
        return (c & 1) ? (v >> 4) : (v & 0xFFF);
    };
    auto readFolder = [&](int cluster, std::vector<FloppyEntry>& entries) {
        // Une chaîne incomplète peut cacher un autre programme. Seuls une entrée
        // vide ou un marqueur de fin de chaîne terminent le catalogue normalement.
        std::bitset<0xFF0> visited;
        for (int hops = 0; hops < 32; ++hops) {
            if (cluster < 2 || cluster >= 0xFF0 || visited.test(cluster)) return false;
            visited.set(cluster);
            for (int k = 0; k < spc; ++k) {
                if (!read(dataStart + (cluster - 2) * spc + k, sec)) return false;
                for (int i = 0; i < 512; i += 32) {
                    if (sec[i] == 0x00) return true;
                    FloppyEntry e;
                    if (parseEntry(sec + i, e)) entries.push_back(std::move(e));
                }
            }
            cluster = next(cluster);
            if (cluster >= 0xFF8) return true;
        }
        return false;
    };
    for (const auto& [first, size] : infs) {
        // 16 Ko au plus : un DESKTOP.INF fait un demi-Ko, et une taille absurde vient d'une disquette abîmée.
        std::string text;
        const std::size_t want = std::min<std::size_t>(size, 16384);
        std::bitset<0xFF0> visited;
        int cluster = first;
        while (text.size() < want && cluster >= 2 && cluster < 0xFF0 && !visited.test(cluster)) {
            visited.set(cluster);
            bool ok = true;
            for (int k = 0; k < spc && text.size() < want; ++k) {
                if (!read(dataStart + (cluster - 2) * spc + k, sec)) { ok = false; break; }
                text.append(reinterpret_cast<const char*>(sec), std::min<std::size_t>(512, want - text.size()));
            }
            if (!ok) break;
            cluster = next(cluster);
        }
        // Un fragment de fichier ne suffit pas pour décider quoi lancer.
        if (text.size() != want) continue;
        const auto nul = text.find('\0');
        if (nul != std::string::npos) text.resize(nul);
        // « #Z 00 A:\GAME.TOS@ » en début de ligne, y compris après un CR seul.
        std::size_t at = 0;
        while (text.compare(at, 3, "#Z ") != 0) {
            at = text.find_first_of("\r\n", at);
            if (at == std::string::npos) break;
            ++at;
        }
        if (at == std::string::npos || text.size() - at < 6 ||
            !std::isdigit(static_cast<unsigned char>(text[at+3])) ||
            !std::isdigit(static_cast<unsigned char>(text[at+4])) || text[at+5] != ' ') continue;
        const std::size_t from = at + 6, end = text.find_first_of("@\r\n", from);
        if (end == std::string::npos || text[end] != '@') continue;
        const std::string prg = upper(text.substr(from, end - from));
        if (prg.size() > 3 && prg.compare(0, 3, "A:\\") == 0) { out.desktopAutoStart = prg; break; }
    }
    for (const auto& [name, first] : dirs) {
        const bool isAuto = upper(name) == "AUTO";
        if (!isAuto && out.folders.size() >= 16) {
            out.foldersTruncated = true;
            continue;
        }
        std::vector<FloppyEntry> entries;
        const bool complete = readFolder(first, entries);
        if (isAuto) out.autoFolder = std::move(entries);
        else {
            if (!complete) out.foldersTruncated = true;
            out.folders.push_back({name, std::move(entries)});
        }
    }
    return true;
}

std::string pickAutoStartProgram(const FloppyCatalog& cat, const std::string& hint) {
    if (isProgram(cat.desktopAutoStart)) {
        const std::string rel = cat.desktopAutoStart.substr(3);
        const auto slash = rel.find('\\');
        const auto has = [](const std::vector<FloppyEntry>& dir, const std::string& name) {
            return std::any_of(dir.begin(), dir.end(), [&](const FloppyEntry& e) { return !(e.attr & 0x10) && e.name == name; });
        };
        if (slash == std::string::npos) {
            if (has(cat.root, rel)) return cat.desktopAutoStart;
        } else {
            for (const auto& [name, entries] : cat.folders)
                if (name == rel.substr(0, slash) && has(entries, rel.substr(slash + 1))) return cat.desktopAutoStart;
        }
    }
    std::vector<std::string> progs;
    for (const FloppyEntry& e : cat.root)
        if (!(e.attr & 0x10) && isProgram(e.name) && !isUtility(e.name)) progs.push_back(e.name);
    if (progs.size() == 1) return "A:\\" + progs[0];
    if (progs.size() > 1 && !hint.empty()) {
        // Le nom de l'image départage : « Bubble Ghost.stx » → BUBBLE.PRG.
        std::string h;
        for (char c : upper(hint))
            if (std::isalnum(static_cast<unsigned char>(c))) h += c;
        std::string best;
        std::size_t bestLen = 0;
        int ties = 0;
        for (const std::string& p : progs) {
            const std::string base = p.substr(0, p.rfind('.'));
            std::size_t n = 0;
            while (n < base.size() && n < h.size() && base[n] == h[n]) ++n;
            if (n > bestLen) { bestLen = n; best = p; ties = 1; }
            else if (n == bestLen) ++ties;
        }
        if (bestLen >= 3 && ties == 1) return "A:\\" + best;
    }
    if (!progs.empty() || cat.foldersTruncated) return std::string();
    // Aucun programme à la racine : l'unique programme d'un unique dossier qui en porte.
    std::string only;
    int folders = 0;
    for (const auto& [name, entries] : cat.folders) {
        std::vector<std::string> inside;
        for (const FloppyEntry& e : entries)
            if (!(e.attr & 0x10) && isProgram(e.name) && !isUtility(e.name)) inside.push_back(e.name);
        if (inside.empty()) continue;
        if (++folders > 1 || inside.size() > 1) return std::string();
        only = "A:\\" + name + "\\" + inside.front();
    }
    return only;
}

std::string etherNecDriverOnFloppy(const FloppyCatalog& cat) {
    static const char* const kDrivers[] = {"ENEC.STX", "ENEC.XIF", "ENEC3.XIF"};
    auto find = [](const std::vector<FloppyEntry>& dir) -> std::string {
        for (const FloppyEntry& e : dir) {
            if (e.attr & 0x18) continue;                    // dossier, étiquette de volume
            for (const char* d : kDrivers)
                if (e.name == d) return e.name;
        }
        return {};
    };
    std::string hit = find(cat.root);
    if (hit.empty()) hit = find(cat.autoFolder);
    for (const auto& folder : cat.folders) {
        if (!hit.empty()) break;
        hit = find(folder.second);
    }
    return hit;
}

NetCardAdvice netCardAdvice(bool driverFound, bool cardPresent, bool declined, bool cartridgePortTaken) {
    if (!driverFound || cardPresent || declined) return NetCardAdvice::None;
    return cartridgePortTaken ? NetCardAdvice::PortTaken : NetCardAdvice::Offer;
}

}  // namespace neost
