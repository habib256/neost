// Recherche dans la vue CPU du débogueur. Le lecteur signale les trous et
// les E/S, qui interrompent un motif même à la place d'un joker.
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace neost {

struct MemoryPattern {
    // Shift-And : le bit i de chaque masque indique si l'octet convient
    // en position i. Un seul peek par adresse, même pour les motifs répétitifs.
    std::array<uint64_t, 256> accepts{};
    unsigned size = 0;

    static std::optional<MemoryPattern> parse(std::string_view text, bool hex) {
        MemoryPattern pattern;
        while (!text.empty()) {
            if (hex && text.front() == ' ') { text.remove_prefix(1); continue; }
            if (pattern.size == 64) return std::nullopt;
            const uint64_t bit = uint64_t{1} << pattern.size++;
            if (!hex) {
                pattern.accepts[uint8_t(text.front())] |= bit;
                text.remove_prefix(1);
                continue;
            }
            if (text.size() < 2) return std::nullopt;
            unsigned value = 0, mask = 0;
            for (char c : text.substr(0, 2)) {
                value <<= 4;
                mask <<= 4;
                if (c == '?') continue;
                if (c >= '0' && c <= '9') value |= c - '0';
                else if (c >= 'a' && c <= 'f') value |= c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') value |= c - 'A' + 10;
                else return std::nullopt;
                mask |= 15;
            }
            for (unsigned byte = 0; byte < 256; ++byte)
                if ((byte & mask) == value) pattern.accepts[byte] |= bit;
            text.remove_prefix(2);
        }
        if (!pattern.size) return std::nullopt;
        return pattern;
    }

    template<class Peek>
    std::optional<uint32_t> find(uint64_t start, uint64_t end, Peek peek) const {
        uint64_t matches = 0;
        if (!size) return std::nullopt;
        for (uint64_t addr = start; addr < end; ++addr) {
            uint8_t byte;
            matches = peek(uint32_t(addr), byte) ? ((matches << 1) | 1) & accepts[byte] : 0;
            if (matches & (uint64_t{1} << (size - 1))) return uint32_t(addr + 1 - size);
        }
        return std::nullopt;
    }
};

} // namespace neost
