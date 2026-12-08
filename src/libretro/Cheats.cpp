// =============================================================================
//  Cheats.cpp — cf. Cheats.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/Cheats.hpp"

#include <cctype>
#include <cstdio>

namespace neost::lr {

namespace {

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

// Nombre hexadécimal, préfixe `$` ou `0x` permis. `digits` rend le nombre de chiffres
// (sans préfixe) : il fixe la taille d'une valeur.
bool parseHex(std::string t, uint32_t& out, int& digits) {
    t = trim(t);
    if (!t.empty() && t[0] == '$') t.erase(0, 1);
    else if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) t.erase(0, 2);
    if (t.empty() || t.size() > 8) return false;
    uint32_t v = 0;
    for (char c : t) {
        const int d = std::isdigit(static_cast<unsigned char>(c)) ? c - '0'
                    : (c >= 'a' && c <= 'f') ? c - 'a' + 10
                    : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
        if (d < 0) return false;
        v = (v << 4) | uint32_t(d);
    }
    out = v;
    digits = int(t.size());
    return true;
}

uint8_t sizeForDigits(int digits) { return digits <= 2 ? 1 : digits <= 4 ? 2 : 4; }

bool parseOne(const std::string& code, CheatWrite& w, std::string& err) {
    std::size_t sep = code.find_first_of(":=");
    std::string left, right;
    if (sep != std::string::npos) {
        left = code.substr(0, sep);
        right = code.substr(sep + 1);
    } else {
        // « AAAAAA VV » : exactement deux mots.
        const std::size_t sp = code.find_first_of(" \t");
        if (sp == std::string::npos) { err = "expected ADDRESS:VALUE"; return false; }
        left = code.substr(0, sp);
        right = trim(code.substr(sp));
        if (right.find_first_of(" \t") != std::string::npos) { err = "expected ADDRESS:VALUE"; return false; }
    }
    std::string addrText = left, cmpText;
    const std::size_t q = left.find('?');
    if (q != std::string::npos) {
        addrText = left.substr(0, q);
        cmpText = left.substr(q + 1);
    }
    int digits = 0;
    if (!parseHex(addrText, w.addr, digits)) { err = "bad address \"" + trim(addrText) + "\""; return false; }
    if (!parseHex(right, w.value, digits)) { err = "bad value \"" + trim(right) + "\""; return false; }
    w.bytes = sizeForDigits(digits);
    w.conditional = q != std::string::npos;
    if (w.conditional) {
        int cmpDigits = 0;
        if (!parseHex(cmpText, w.compare, cmpDigits)) { err = "bad compare value \"" + trim(cmpText) + "\""; return false; }
        if (sizeForDigits(cmpDigits) > w.bytes) { err = "compare value wider than the value"; return false; }
    }
    return true;
}

const CheatBank* bankFor(const std::vector<CheatBank>& banks, uint32_t addr, uint8_t bytes) {
    for (const CheatBank& b : banks)
        if (b.data && addr >= b.base && uint64_t(addr) - b.base + bytes <= b.size) return &b;
    return nullptr;
}

}  // namespace

bool parseCheat(const std::string& code, std::vector<CheatWrite>& out, std::string& err) {
    out.clear();
    // Découpe en codes : `+`, `;`, `,`, fin de ligne. Une pièce qui porte `:`/`=` et des
    // espaces internes en contient plusieurs (« 01:02 03:04 »). Les espaces autour
    // de la ponctuation appartiennent au code (« 01 ? 02 : 03 »).
    std::vector<std::string> pieces;
    std::string cur;
    auto flush = [&] {
        const std::string t = trim(cur);
        cur.clear();
        if (t.empty()) return;
        if (t.find_first_of(":=") != std::string::npos && t.find_first_of(" \t") != std::string::npos) {
            const std::string operators = "?=:";
            std::size_t start = 0;
            std::string word;
            for (std::size_t gap = t.find_first_of(" \t"); gap != std::string::npos;
                 gap = t.find_first_of(" \t", start)) {
                word.append(t, start, gap - start);
                start = t.find_first_not_of(" \t", gap);
                if (operators.find(t[gap - 1]) != std::string::npos ||
                    operators.find(t[start]) != std::string::npos) continue;
                pieces.push_back(std::move(word));
                word.clear();
            }
            word.append(t, start);
            pieces.push_back(std::move(word));
        } else {
            pieces.push_back(t);
        }
    };
    for (char c : code) {
        if (c == '+' || c == ';' || c == ',' || c == '\n' || c == '\r') flush();
        else cur += c;
    }
    flush();
    if (pieces.empty()) { err = "empty code"; return false; }
    if (pieces.size() > 256) { err = "more than 256 writes"; return false; }
    for (const std::string& p : pieces) {
        CheatWrite w;
        std::string e;
        if (!parseOne(p, w, e)) { err = "\"" + p + "\": " + e; out.clear(); return false; }
        out.push_back(w);
    }
    return true;
}

bool Cheats::set(unsigned index, bool enabled, const std::string& code,
                 const std::vector<CheatBank>& banks, std::string& err) {
    entries_.erase(index);
    if (!enabled) return true;
    std::vector<CheatWrite> writes;
    if (!parseCheat(code, writes, err)) return false;
    for (const CheatWrite& w : writes) {
        if (!bankFor(banks, w.addr, w.bytes)) {
            char buf[96];
            std::snprintf(buf, sizeof buf, "address $%06X (%u bytes) outside RAM", unsigned(w.addr), unsigned(w.bytes));
            err = buf;
            return false;
        }
    }
    entries_[index] = std::move(writes);
    return true;
}

void Cheats::apply(const std::vector<CheatBank>& banks) const {
    for (const auto& [index, writes] : entries_) {
        (void)index;
        for (const CheatWrite& w : writes) {
            const CheatBank* b = bankFor(banks, w.addr, w.bytes);
            if (!b) continue;
            uint8_t* p = b->data + (w.addr - b->base);
            if (w.conditional) {
                uint32_t now = 0;
                for (int i = 0; i < w.bytes; ++i) now = (now << 8) | p[i];   // 68000 : grand-boutiste
                if (now != w.compare) continue;
            }
            for (int i = 0; i < w.bytes; ++i) p[i] = uint8_t(w.value >> (8 * (w.bytes - 1 - i)));
        }
    }
}

}  // namespace neost::lr
