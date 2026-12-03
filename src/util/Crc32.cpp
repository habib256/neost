// =============================================================================
//  Crc32.cpp — cf. Crc32.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Crc32.hpp"

#include <cstring>

#if defined(__ARM_FEATURE_CRC32)
#include <arm_acle.h>
#endif

namespace neost {

namespace {

// Tables du découpage par 8 : t[0] est la table classique octet par octet, t[k] fait
// avancer un octet de k positions supplémentaires.
struct Tables {
    uint32_t t[8][256];
};

const Tables& tables() {
    static const Tables k = [] {
        Tables x{};
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int b = 0; b < 8; ++b) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
            x.t[0][i] = c;
        }
        for (uint32_t i = 0; i < 256; ++i)
            for (int s = 1; s < 8; ++s)
                x.t[s][i] = (x.t[s - 1][i] >> 8) ^ x.t[0][x.t[s - 1][i] & 0xFFu];
        return x;
    }();
    return k;
}

constexpr bool kLittleEndian =
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
    __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__;
#else
    false;   // ordre inconnu : le chemin octet par octet, toujours juste
#endif

}  // namespace

uint32_t crc32Bytewise(const uint8_t* p, std::size_t n) {
    const auto& t = tables().t[0];
    uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) c = t[(c ^ p[i]) & 0xFFu] ^ (c >> 8);
    return ~c;
}

uint32_t crc32Sliced(const uint8_t* p, std::size_t n) {
    if (!kLittleEndian) return crc32Bytewise(p, n);
    const auto& t = tables().t;
    uint32_t c = 0xFFFFFFFFu;
    while (n >= 8) {
        uint32_t lo, hi;
        std::memcpy(&lo, p, 4);
        std::memcpy(&hi, p + 4, 4);
        lo ^= c;
        c = t[7][lo & 0xFFu] ^ t[6][(lo >> 8) & 0xFFu] ^ t[5][(lo >> 16) & 0xFFu] ^ t[4][lo >> 24]
          ^ t[3][hi & 0xFFu] ^ t[2][(hi >> 8) & 0xFFu] ^ t[1][(hi >> 16) & 0xFFu] ^ t[0][hi >> 24];
        p += 8; n -= 8;
    }
    while (n--) c = t[0][(c ^ *p++) & 0xFFu] ^ (c >> 8);
    return ~c;
}

bool crc32Hardware() {
#if defined(__ARM_FEATURE_CRC32)
    return true;
#else
    return false;
#endif
}

#if defined(__ARM_FEATURE_CRC32)
namespace {

// Arithmétique dans GF(2)[x] modulo le polynôme, en ordre réfléchi (bit 31 = x^0) : de
// quoi recoller deux CRC calculés séparément. Le registre d'un CRC est linéaire : partir
// de l'état s sur un bloc B de L octets donne (s · x^(8L) mod P) ⊕ (l'état obtenu sur B
// en partant de 0). C'est la « combinaison » de zlib (crc32_combine), refaite ici.
constexpr uint32_t kPoly = 0xEDB88320u;

// a · b mod P.
uint32_t multModP(uint32_t a, uint32_t b) {
    uint32_t m = 1u << 31, prod = 0;
    for (;;) {
        if (a & m) {
            prod ^= b;
            if ((a & (m - 1)) == 0) break;
        }
        m >>= 1;
        b = (b & 1u) ? (b >> 1) ^ kPoly : b >> 1;
    }
    return prod;
}

// x^(8·n) mod P, par carrés successifs : x^(2^k) pour k = 3, 4, …
uint32_t xPow8n(std::size_t n) {
    static const auto table = [] {
        struct { uint32_t t[64]; } x{};
        uint32_t p = 1u << 30;   // x^1
        for (auto& e : x.t) { e = p; p = multModP(p, p); }
        return x;
    }();
    uint32_t p = 1u << 31;       // x^0
    for (unsigned k = 3; n; n >>= 1, ++k)
        if (n & 1) p = multModP(table.t[k], p);
    return p;
}

uint32_t hwRun(uint32_t c, const uint8_t* p, std::size_t n) {
    while (n >= 8) {
        uint64_t v;
        std::memcpy(&v, p, 8);
        c = __crc32d(c, v);
        p += 8; n -= 8;
    }
    while (n--) c = __crc32b(c, *p++);
    return c;
}

}  // namespace
#endif

uint32_t crc32(const uint8_t* p, std::size_t n) {
#if defined(__ARM_FEATURE_CRC32)
    // [B] Arm Architecture Reference Manual (DDI 0487), CRC32B/CRC32X : polynôme
    // $04C11DB7 en ordre réfléchi, sans inversion — l'appelant pose init et inversion,
    // comme pour la table. Mots lus en petit-boutiste (AArch64 sous macOS, Linux, Android).
    //
    // Trois flux entrelacés au-delà de 48 Ko : CRC32X a une latence de quelques cycles
    // pour un débit d'une par cycle, si bien qu'une seule chaîne attend son propre
    // résultat. Trois tiers indépendants, recollés par multModP : même valeur (selftest),
    // 3 fois plus vite mesuré le 2026-12-02 sur Apple M1 (1,9 Mo : 231 → 76 µs).
    uint32_t c = 0xFFFFFFFFu;
    if (n >= 3 * 16384) {
        const std::size_t block = (n / 3) & ~std::size_t(7);
        const uint8_t* p1 = p + block;
        const uint8_t* p2 = p + 2 * block;
        uint32_t c1 = 0, c2 = 0;
        for (std::size_t i = 0; i < block; i += 8) {
            uint64_t v0, v1, v2;
            std::memcpy(&v0, p + i, 8);
            std::memcpy(&v1, p1 + i, 8);
            std::memcpy(&v2, p2 + i, 8);
            c = __crc32d(c, v0);
            c1 = __crc32d(c1, v1);
            c2 = __crc32d(c2, v2);
        }
        const uint32_t shift = xPow8n(block);
        c = multModP(shift, c) ^ c1;
        c = multModP(shift, c) ^ c2;
        return ~hwRun(c, p + 3 * block, n - 3 * block);
    }
    while (n >= 8) {
        uint64_t v;
        std::memcpy(&v, p, 8);
        c = __crc32d(c, v);
        p += 8; n -= 8;
    }
    while (n--) c = __crc32b(c, *p++);
    return ~c;
#else
    return crc32Sliced(p, n);
#endif
}

}  // namespace neost
