// =============================================================================
//  WatchList.hpp — la fenêtre Watch du débogueur : des adresses ou des symboles,
//  leur valeur en octet, mot, long ou binaire, et ce qui a changé depuis l'arrêt
//  précédent. Elle n'arrête JAMAIS la machine : c'est l'affaire de la liste des points
//  d'arrêt (core/BreakList).
//
//  Lecture par une fonction passée par l'appelant (Bus::peekMapped8 dans le GUI :
//  RAM, ROM, cartouche, sans effet de bord ; un trou ou un registre d'E/S rend « -- »).
//  Gardée dans neost.cfg, une ligne par entrée : `watch=TEXTE,FORMAT` (b, w, l, bin).
//  Logique pure, testée par neost-selftest (tests/breaklist_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace neost::watchlist {

enum class Format : uint8_t { Byte, Word, Long, Binary };
const char* formatKey(Format f);          // « b », « w », « l », « bin »
const char* formatName(Format f);         // « byte », « word », « long », « binary »
int formatBytes(Format f);                // 1, 2, 4, 1

using Peek = std::function<bool(uint32_t, uint8_t&)>;
using Resolve = std::function<bool(const std::string&, uint32_t&)>;   // symbole ou hexadécimal

struct Item {
    std::string expr;                     // tel que saisi : « $FF8240 », « _vbl_count »
    Format format = Format::Word;
    std::optional<uint32_t> atStop;       // valeur au dernier arrêt
    std::optional<uint32_t> beforeStop;   // valeur à l'arrêt d'avant
};

// Valeur lue (big-endian) ; rien si l'adresse ne se résout pas ou n'est pas lisible.
std::optional<uint32_t> read(const Item& item, const Resolve& resolve, const Peek& peek, uint32_t mask,
                             uint32_t* addr = nullptr);
// Texte de la valeur : $12 / $1234 / $12345678 / %0001.0010 ; « -- » si illisible.
std::string text(Format f, std::optional<uint32_t> v);

class List {
public:
    std::vector<Item>& items() { return items_; }
    const std::vector<Item>& items() const { return items_; }
    void add(const std::string& expr, Format f);
    void remove(std::size_t i);
    // Nouvel arrêt : la valeur de l'arrêt précédent passe « avant », la valeur lue « au
    // dernier arrêt ». changed(i) compare les deux.
    void onStop(const Resolve& resolve, const Peek& peek, uint32_t mask);
    bool changed(std::size_t i) const;

    // neost.cfg : lignes « watch=… ».
    std::vector<std::string> toConfig() const;
    void fromConfig(const std::vector<std::string>& lines);

private:
    std::vector<Item> items_;
};

// « $FF8240,w » → Item ; faux si la ligne est vide ou le format inconnu.
bool parseConfig(const std::string& line, Item& out);
std::string toConfig(const Item& item);

}  // namespace neost::watchlist
