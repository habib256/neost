// =============================================================================
//  Cheats.cpp — cf. Cheats.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/Cheats.hpp"

#include <cctype>
#include <cstdio>
#include <string_view>
#include <utility>

namespace neost::lr {

namespace {

constexpr std::string_view kBlanks = " \t\v\f";

void skip(std::string_view& text, std::string_view chars) {
    const std::size_t first = text.find_first_not_of(chars);
    text.remove_prefix(first == std::string_view::npos ? text.size() : first);
}

std::string_view word(std::string_view& text) {
    skip(text, kBlanks);
    const auto value = text.substr(0, text.find_first_of(" \t\v\f?:=+;,\r\n"));
    text.remove_prefix(value.size());
    return value;
}

// Nombre hexadécimal, préfixe `$` ou `0x` permis. `digits` rend le nombre de chiffres
// (sans préfixe) : il fixe la taille d'une valeur.
bool parseHex(std::string_view t, uint32_t& out, int& digits) {
    if (!t.empty() && t[0] == '$') t.remove_prefix(1);
    else if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) t.remove_prefix(2);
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

bool parseOne(std::string_view& text, CheatWrite& w, std::string& err) {
    const auto addr = word(text);
    int digits = 0;
    if (!parseHex(addr, w.addr, digits)) { err = "bad address \"" + std::string(addr) + "\""; return false; }
    skip(text, kBlanks);
    int cmpDigits = 0;
    if (!text.empty() && text.front() == '?') {
        text.remove_prefix(1);
        w.conditional = true;
        const auto compare = word(text);
        if (!parseHex(compare, w.compare, cmpDigits)) {
            err = "bad compare value \"" + std::string(compare) + "\"";
            return false;
        }
        skip(text, kBlanks);
    }
    if (!text.empty() && (text.front() == ':' || text.front() == '=')) text.remove_prefix(1);
    const auto value = word(text);
    if (!parseHex(value, w.value, digits)) { err = "bad value \"" + std::string(value) + "\""; return false; }
    w.bytes = sizeForDigits(digits);
    if (w.conditional && sizeForDigits(cmpDigits) > w.bytes) {
        err = "compare value wider than the value";
        return false;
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
    err.clear();
    std::string_view text(code);
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);

    std::vector<CheatWrite> writes;
    // Entre deux écritures, l'espace est aussi valable que la ponctuation :
    // chaque écriture lit exactement une adresse, un comparateur optionnel et une valeur.
    constexpr std::string_view separators = " \t\v\f+;,\r\n";
    skip(text, separators);
    while (!text.empty()) {
        if (writes.size() == 256) { err = "more than 256 writes"; return false; }
        CheatWrite write;
        if (!parseOne(text, write, err)) return false;
        writes.push_back(write);
        skip(text, separators);
    }
    if (writes.empty()) { err = "empty code"; return false; }
    out = std::move(writes);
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
