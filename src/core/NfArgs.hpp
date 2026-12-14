#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

// Les pilotes passent des adresses logiques. Le processeur fournit l'accès
// contrôlé à la mémoire de l'invité, les tests peuvent fournir une RAM isolée.
struct NfArgs {
    std::function<bool(uint32_t, void*, size_t)> read;
    std::function<bool(uint32_t, const void*, size_t)> write;
    uint32_t base = 0;
    mutable bool fault = false;

    uint32_t operator[](unsigned index) const {
        uint8_t bytes[4];
        if (index > (UINT32_MAX - base) / 4 || !read(base + index * 4, bytes, 4)) {
            fault = true;
            return 0;
        }
        return uint32_t(bytes[0]) << 24 | uint32_t(bytes[1]) << 16 |
               uint32_t(bytes[2]) << 8 | bytes[3];
    }
};
