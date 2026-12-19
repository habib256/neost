// =============================================================================
//  HostPath.cpp — implémentation. Voir HostPath.hpp pour la raison d'être.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/HostPath.hpp"

#include <cctype>
#include <string_view>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include <direct.h>              // _getcwd
#define neost_getcwd _getcwd
#else
#include <unistd.h>              // getcwd
#define neost_getcwd getcwd
#endif

namespace neost::hostpath {

bool hasDriveLetter(const std::string& p) {
    return p.size() >= 2 && std::isalpha((unsigned char)p[0]) && p[1] == ':';
}

bool isAbsolute(const std::string& p, Style style) {
    if (p.empty()) return false;
    if (style == Style::Windows) {
        if (hasDriveLetter(p)) return true;
        // Racine UNC : « \\serveur\partage » — testée sur les DEUX séparateurs,
        // la normalisation pouvant avoir déjà eu lieu.
        if (p.size() >= 2 && (p[0] == '\\' || p[0] == SEP)
                          && (p[1] == '\\' || p[1] == SEP)) return true;
    }
    return p[0] == SEP || (style == Style::Windows && p[0] == '\\');
}

std::string normalizeSeparators(std::string p, Style style) {
    if (style == Style::Windows)
        for (char& c : p) if (c == '\\') c = SEP;
    return p;
}

std::string stripTrailingSep(std::string p, Style style) {
    p = normalizeSeparators(std::move(p), style);
    // Garder les racines (et le préfixe double, qui peut avoir un sens sous POSIX).
    const bool doubleRoot = p.compare(0, 2, "//") == 0 && (p.size() == 2 || p[2] != SEP);
    std::size_t keep = doubleRoot ? 2 : 1;
    if (style == Style::Windows && p.size() >= 3 && hasDriveLetter(p) && p[2] == SEP)
        keep = 3;
    while (p.size() > keep && p.back() == SEP) p.pop_back();
    return p;
}

std::string join(const std::string& base, const std::string& tail, Style style) {
    if (base.empty() || isAbsolute(tail, style)) return normalizeSeparators(tail, style);
    if (tail.empty()) return normalizeSeparators(base, style);
    std::string out = stripTrailingSep(base, style);
    const bool bareDrive = style == Style::Windows && out.size() == 2 && hasDriveLetter(out);
    if (!bareDrive && out.back() != SEP) out.push_back(SEP);
    out += normalizeSeparators(tail, style);
    return out;
}

// Frontière de la racine (ou du préfixe de lecteur relatif) dans un chemin
// dont les séparateurs sont déjà normalisés.
static std::size_t rootPrefixLen(const std::string& path, Style style) {
    if (style == Style::Windows) {
        if (path.compare(0, 2, "//") == 0) {
            const std::size_t serverEnd = path.find(SEP, 2);
            if (serverEnd == std::string::npos) return path.size();
            const std::size_t share = path.find_first_not_of(SEP, serverEnd);
            if (share == std::string::npos) return path.size();
            const std::size_t shareEnd = path.find(SEP, share);
            return shareEnd == std::string::npos ? path.size() : shareEnd + 1;
        }
        if (hasDriveLetter(path)) return path.size() >= 3 && path[2] == SEP ? 3 : 2;
    }
    if (path.compare(0, 2, "//") == 0 && (path.size() == 2 || path[2] != SEP)) return 2;
    return !path.empty() && path.front() == SEP ? 1 : 0;
}

std::string lexicalAbsolute(const std::string& p, const std::string& cwd, Style style) {
    std::string src = normalizeSeparators(p, style);
    const std::string base = normalizeSeparators(cwd, style);
    // Win32 distingue le chemin ancré sur le lecteur courant ("/jeu.st") de
    // celui qui part du répertoire courant d'un lecteur donné ("C:jeu.st").
    // https://learn.microsoft.com/dotnet/standard/io/file-path-formats
    if (style == Style::Windows && base.size() >= 3 && hasDriveLetter(base) && base[2] == SEP) {
        if (!src.empty() && src.front() == SEP && src.compare(0, 2, "//") != 0) {
            src.insert(0, base, 0, 2);
        } else if (hasDriveLetter(src) && (src.size() == 2 || src[2] != SEP)
                   && std::tolower(static_cast<unsigned char>(src[0])) ==
                      std::tolower(static_cast<unsigned char>(base[0]))) {
            src = join(base, src.substr(2), style);
        }
    }
    if (!isAbsolute(src, style) && !base.empty()) src = join(base, src, style);
    if (src.empty()) return src;

    const std::size_t prefix = rootPrefixLen(src, style);
    const bool driveRelative = style == Style::Windows && prefix == 2 && hasDriveLetter(src);
    const bool rooted = prefix != 0 && !driveRelative;
    const std::string_view path(src);
    std::vector<std::string_view> components;
    std::size_t pos = prefix;
    while ((pos = path.find_first_not_of(SEP, pos)) != std::string_view::npos) {
        const std::size_t end = path.find(SEP, pos);
        const std::string_view part = path.substr(pos, end == std::string_view::npos ? end : end - pos);
        pos = end;
        if (part == ".") continue;
        if (part == "..") {
            if (!components.empty() && components.back() != "..") {
                components.pop_back();
                continue;
            }
            if (rooted) continue;
        }
        components.push_back(part);
    }

    std::string out = src.substr(0, prefix);
    out.reserve(src.size());
    for (const auto part : components) {
        if (!out.empty() && out.back() != SEP && !(driveRelative && out.size() == prefix))
            out.push_back(SEP);
        out += part;
    }
    if (out.empty()) out = ".";
    if (src.back() == SEP && out.back() != SEP && !(driveRelative && out.size() == prefix))
        out.push_back(SEP);
    return out;
}

std::string currentDir() {
    char buf[4096];
    if (!neost_getcwd(buf, sizeof(buf))) return {};
    // Sous Windows getcwd() rend des '\' : sans cette normalisation, tout chemin
    // relatif préfixé du cwd ressortait en séparateurs mélangés.
    return normalizeSeparators(std::string(buf), kNative);
}

std::string makeAbsolute(const std::string& p) {
    return lexicalAbsolute(p, currentDir(), kNative);
}

}  // namespace neost::hostpath

// --- Recomposition Unicode NFD → NFC (cf. HostPath.hpp) -----------------------
// Table PORTÉE TELLE QUELLE de `mapDecomposedPrecomposed` (hatari/src/str.c:658-712) :
// 53 couples (lettre ASCII, marque combinante U+03xx) → point de code précomposé
// Latin-1. C'est volontairement le SEUL sous-ensemble couvert : ce sont les accents
// qui existent dans le jeu de caractères Atari, et recomposer au-delà produirait des
// noms que le TOS ne saurait de toute façon pas représenter.
namespace {
struct Precomp { char base; unsigned short comb; unsigned short pre; };
const Precomp kPrecomp[] = {
    { 'A', 0x0300, 0xC0 }, { 'A', 0x0301, 0xC1 }, { 'A', 0x0302, 0xC2 }, { 'A', 0x0303, 0xC3 }, { 'A', 0x0308, 0xC4 }, { 'A', 0x030A, 0xC5 },
    { 'C', 0x0327, 0xC7 }, { 'E', 0x0300, 0xC8 }, { 'E', 0x0301, 0xC9 }, { 'E', 0x0302, 0xCA }, { 'E', 0x0308, 0xCB }, { 'I', 0x0300, 0xCC },
    { 'I', 0x0301, 0xCD }, { 'I', 0x0302, 0xCE }, { 'I', 0x0308, 0xCF }, { 'N', 0x0303, 0xD1 }, { 'O', 0x0300, 0xD2 }, { 'O', 0x0301, 0xD3 },
    { 'O', 0x0302, 0xD4 }, { 'O', 0x0303, 0xD5 }, { 'O', 0x0308, 0xD6 }, { 'U', 0x0300, 0xD9 }, { 'U', 0x0301, 0xDA }, { 'U', 0x0302, 0xDB },
    { 'U', 0x0308, 0xDC }, { 'Y', 0x0301, 0xDD }, { 'a', 0x0300, 0xE0 }, { 'a', 0x0301, 0xE1 }, { 'a', 0x0302, 0xE2 }, { 'a', 0x0303, 0xE3 },
    { 'a', 0x0308, 0xE4 }, { 'a', 0x030A, 0xE5 }, { 'c', 0x0327, 0xE7 }, { 'e', 0x0300, 0xE8 }, { 'e', 0x0301, 0xE9 }, { 'e', 0x0302, 0xEA },
    { 'e', 0x0308, 0xEB }, { 'i', 0x0300, 0xEC }, { 'i', 0x0301, 0xED }, { 'i', 0x0302, 0xEE }, { 'i', 0x0308, 0xEF }, { 'n', 0x0303, 0xF1 },
    { 'o', 0x0300, 0xF2 }, { 'o', 0x0301, 0xF3 }, { 'o', 0x0302, 0xF4 }, { 'o', 0x0303, 0xF5 }, { 'o', 0x0308, 0xF6 }, { 'u', 0x0300, 0xF9 },
    { 'u', 0x0301, 0xFA }, { 'u', 0x0302, 0xFB }, { 'u', 0x0308, 0xFC }, { 'y', 0x0301, 0xFD }, { 'y', 0x0308, 0xFF },
};
} // namespace

std::string neost::hostpath::precomposeUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        // Une marque combinante U+0300-U+03FF s'encode « 110011xx 10xxxxxx » en UTF-8,
        // d'où le masque 0xFC == 0xCC sur le premier octet (≙ str.c:733).
        if (i + 2 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xFC) == 0xCC) {
            const unsigned cp = ((static_cast<unsigned char>(s[i + 1]) & 31u) << 6)
                              |  (static_cast<unsigned char>(s[i + 2]) & 63u);
            bool done = false;
            for (const auto& e : kPrecomp) {
                if (static_cast<unsigned char>(e.base) == c && e.comb == cp) {
                    out.push_back(static_cast<char>(0xC0 | (e.pre >> 6)));   // UTF-8 1er octet
                    out.push_back(static_cast<char>(0x80 | (e.pre & 63)));   // UTF-8 2e octet
                    i += 3;                                                  // base + 2 octets
                    done = true;
                    break;
                }
            }
            if (done) continue;
        }
        out.push_back(s[i++]);
    }
    return out;
}

// --- Jeu de caractères de l'Atari ↔ UTF-8 (cf. HostPath.hpp) -----------------
namespace {
// [B] ATARIST.TXT (Unicode Consortium) ; ≙ [D] hatari/src/str.c:396-414 @ 36a8acf0.
const unsigned short kAtariToUnicode[128] = {
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
    0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
    0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x00DF, 0x0192,
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
    0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x00E3, 0x00F5, 0x00D8, 0x00F8, 0x0153, 0x0152, 0x00C0, 0x00C3,
    0x00D5, 0x00A8, 0x00B4, 0x2020, 0x00B6, 0x00A9, 0x00AE, 0x2122,
    0x0133, 0x0132, 0x05D0, 0x05D1, 0x05D2, 0x05D3, 0x05D4, 0x05D5,
    0x05D6, 0x05D7, 0x05D8, 0x05D9, 0x05DB, 0x05DC, 0x05DE, 0x05E0,
    0x05E1, 0x05E2, 0x05E4, 0x05E6, 0x05E7, 0x05E8, 0x05E9, 0x05EA,
    0x05DF, 0x05DA, 0x05DD, 0x05E3, 0x05E5, 0x00A7, 0x2227, 0x221E,
    0x03B1, 0x03B2, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
    0x03A6, 0x0398, 0x03A9, 0x03B4, 0x222E, 0x03C6, 0x2208, 0x2229,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
    0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x00B3, 0x00AF,
};
} // namespace

std::string neost::hostpath::atariToUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (const char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c < 0x80) { out.push_back(ch); continue; }
        const unsigned cp = kAtariToUnicode[c - 0x80];
        if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        } else {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 63)));
        }
        out.push_back(static_cast<char>(0x80 | (cp & 63)));
    }
    return out;
}

bool neost::hostpath::utf8ToAtari(const std::string& s, std::string& out) {
    out.clear();
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { out.push_back(s[i++]); continue; }
        // Séquences de 2 ou 3 octets seulement : le jeu de l'Atari est tout entier sous U+FFFF.
        unsigned cp = 0;
        std::size_t len = 0;
        if ((c & 0xE0) == 0xC0) { cp = c & 0x1Fu; len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0Fu; len = 3; }
        else return false;
        if (i + len > s.size()) return false;
        for (std::size_t k = 1; k < len; ++k) {
            const unsigned char t = static_cast<unsigned char>(s[i + k]);
            if ((t & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (t & 0x3Fu);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800)) return false;   // forme trop longue
        int found = -1;
        for (int k = 0; k < 128; ++k) if (kAtariToUnicode[k] == cp) { found = k; break; }
        if (found < 0) return false;
        out.push_back(static_cast<char>(0x80 + found));
        i += len;
    }
    return true;
}
