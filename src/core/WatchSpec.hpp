// =============================================================================
//  WatchSpec.hpp — la saisie d'un watchpoint, commune au débogueur du GUI et à
//  `neost-headless --watch` : un octet (garde de Moira, tout accès) ou une plage
//  typée (Cpu68k::setWatchRange). Logique pure, testée par neost-selftest
//  (tests/watchrange_logic.cpp).
//
//    ADDR            garde d'un octet : toute lecture ou écriture (prélectures comprises)
//    LO-HI[:r|w|rw]  plage [LO, HI], bornes incluses, lecture / écriture / les deux
//    ADDR:r|w|rw     plage d'un octet, typée
//  Adresses hexadécimales, « $ » ou « 0x » facultatif, 1 à 8 chiffres ; espaces
//  autour tolérés. Type absent d'une plage = les deux.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace neost::watchspec {

struct Spec {
    bool     range = false;      // faux : garde d'un octet à `lo`
    uint32_t lo = 0, hi = 0;     // bornes incluses, lo <= hi
    uint8_t  kind = 3;           // plage : 1 lecture, 2 écriture, 3 les deux
};

inline bool parseHex(std::string_view t, uint32_t& out) {
    while (!t.empty() && t.front() == ' ') t.remove_prefix(1);
    while (!t.empty() && t.back() == ' ') t.remove_suffix(1);
    if (!t.empty() && t.front() == '$') t.remove_prefix(1);
    else if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) t.remove_prefix(2);
    if (t.empty() || t.size() > 8) return false;
    uint32_t v = 0;
    for (char c : t) {
        int d = -1;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        if (d < 0) return false;
        v = (v << 4) | uint32_t(d);
    }
    out = v;
    return true;
}

// Faux si la saisie est mal formée (out inchangé).
inline bool parse(std::string_view text, Spec& out) {
    Spec s;
    std::string_view addr = text, type;
    const std::size_t colon = text.find(':');
    if (colon != std::string_view::npos) {
        addr = text.substr(0, colon);
        type = text.substr(colon + 1);
        while (!type.empty() && type.front() == ' ') type.remove_prefix(1);
        while (!type.empty() && type.back() == ' ') type.remove_suffix(1);
        if (type == "r" || type == "R") s.kind = 1;
        else if (type == "w" || type == "W") s.kind = 2;
        else if (type == "rw" || type == "RW" || type == "wr" || type == "WR") s.kind = 3;
        else return false;
        s.range = true;
    }
    // Le tiret sépare deux bornes ; « 0x » ne contient pas de tiret, rien d'ambigu.
    const std::size_t dash = addr.find('-');
    if (dash != std::string_view::npos) {
        if (!parseHex(addr.substr(0, dash), s.lo) || !parseHex(addr.substr(dash + 1), s.hi)) return false;
        if (s.lo > s.hi) std::swap(s.lo, s.hi);
        s.range = true;
    } else {
        if (!parseHex(addr, s.lo)) return false;
        s.hi = s.lo;
    }
    out = s;
    return true;
}

// Texte d'un type : "R", "W", "RW".
inline const char* kindText(uint8_t kind) {
    return kind == 1 ? "R" : kind == 2 ? "W" : "RW";
}

// Adresse d'un champ « adresse ou symbole » (« show code at » du débogueur) : un
// symbole chargé de ce nom l'emporte (un symbole `fade` reste `fade`, pas $FADE) ;
// sinon la saisie entière doit être hexadécimale (parseHex). Un nom inconnu n'est
// jamais lu comme un préfixe hexadécimal (`start` n'est pas $0). `lookup(name, out)`
// rend vrai si le symbole existe.
template <class Lookup>
inline bool parseAddressOrSymbol(std::string_view text, Lookup&& lookup, uint32_t& out) {
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
    while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
    if (text.empty()) return false;
    uint32_t a = 0;
    if (lookup(std::string(text), a)) { out = a; return true; }
    return parseHex(text, out);
}

}  // namespace neost::watchspec
