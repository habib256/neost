// =============================================================================
//  Png.cpp — cf. Png.hpp (références des formats dans l'en-tête).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Png.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "util/Crc32.hpp"

namespace neost::png {

namespace {

// Flux de bits deflate : poids faible d'abord (RFC 1951 § 3.1.1). Les codes de
// Huffman s'écrivent bit de poids FORT d'abord, d'où leur retournement.
struct BitWriter {
    std::vector<uint8_t>& out;
    uint32_t acc = 0;
    int      n = 0;
    void bits(uint32_t v, int count) {
        acc |= v << n;
        n += count;
        while (n >= 8) { out.push_back(uint8_t(acc)); acc >>= 8; n -= 8; }
    }
    void huff(uint32_t code, int len) {
        uint32_t r = 0;
        for (int i = 0; i < len; ++i) r |= ((code >> i) & 1u) << (len - 1 - i);
        bits(r, len);
    }
    void flush() {
        if (n > 0) out.push_back(uint8_t(acc));
        acc = 0;
        n = 0;
    }
};

// Codes fixes des littéraux et longueurs (RFC 1951 § 3.2.6).
void literal(BitWriter& w, int sym) {
    if (sym < 144) w.huff(uint32_t(0x30 + sym), 8);
    else if (sym < 256) w.huff(uint32_t(0x190 + sym - 144), 9);
    else if (sym < 280) w.huff(uint32_t(sym - 256), 7);
    else w.huff(uint32_t(0xC0 + sym - 280), 8);
}

// Longueurs 3..258 → codes 257..285 ; distances 1..32768 → codes 0..29 (§ 3.2.5).
constexpr uint16_t kLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27,
                                   31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr uint16_t kDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
                                    1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr uint8_t kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8,
                                    9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

void match(BitWriter& w, int len, int dist) {
    int i = 28;
    while (kLenBase[i] > len) --i;
    literal(w, 257 + i);
    if (kLenExtra[i]) w.bits(uint32_t(len - kLenBase[i]), kLenExtra[i]);
    int d = 29;
    while (kDistBase[d] > dist) --d;
    w.huff(uint32_t(d), 5);
    if (kDistExtra[d]) w.bits(uint32_t(dist - kDistBase[d]), kDistExtra[d]);
}

constexpr int kWindow = 32768, kMinMatch = 3, kMaxMatch = 258, kHashBits = 15, kMaxChain = 48;

inline uint32_t hash3(const uint8_t* p) {
    return ((uint32_t(p[0]) << 16 | uint32_t(p[1]) << 8 | p[2]) * 2654435761u) >> (32 - kHashBits);
}

// Un bloc unique à codes fixes, correspondances gloutonnes par chaînes de hachage.
std::vector<uint8_t> deflateFixed(const uint8_t* d, std::size_t n) {
    std::vector<uint8_t> out;
    out.reserve(n / 4 + 64);
    BitWriter w{out};
    w.bits(1, 1);                     // BFINAL
    w.bits(1, 2);                     // BTYPE = 01, Huffman fixe
    std::vector<int32_t> head(std::size_t(1) << kHashBits, -1), prev(kWindow, -1);
    auto insert = [&](std::size_t p) {
        if (p + kMinMatch > n) return;
        const uint32_t h = hash3(d + p);
        prev[p & (kWindow - 1)] = head[h];
        head[h] = int32_t(p);
    };
    std::size_t i = 0;
    while (i < n) {
        int best = 0, bestDist = 0;
        if (i + kMinMatch <= n) {
            const int maxLen = int(std::min<std::size_t>(kMaxMatch, n - i));
            int32_t j = head[hash3(d + i)];
            for (int chain = kMaxChain; j >= 0 && chain > 0; --chain) {
                if (i - std::size_t(j) > std::size_t(kWindow)) break;
                if (d[std::size_t(j) + std::size_t(best)] == d[i + std::size_t(best)]) {
                    int len = 0;
                    while (len < maxLen && d[std::size_t(j) + std::size_t(len)] == d[i + std::size_t(len)]) ++len;
                    if (len > best) {
                        best = len;
                        bestDist = int(i - std::size_t(j));
                        if (len == maxLen) break;
                    }
                }
                const int32_t next = prev[std::size_t(j) & (kWindow - 1)];
                if (next >= j) break;          // entrée écrasée par une position plus récente
                j = next;
            }
        }
        if (best >= kMinMatch) {
            match(w, best, bestDist);
            for (int k = 0; k < best; ++k) insert(i + std::size_t(k));
            i += std::size_t(best);
        } else {
            literal(w, d[i]);
            insert(i);
            ++i;
        }
    }
    literal(w, 256);                  // fin de bloc
    w.flush();
    return out;
}

// Blocs « stockés » (§ 3.2.4) : jamais plus de 5 octets par 65 535.
std::vector<uint8_t> deflateStored(const uint8_t* d, std::size_t n) {
    std::vector<uint8_t> out;
    out.reserve(n + n / 65535 * 5 + 8);
    std::size_t p = 0;
    do {
        const std::size_t len = std::min<std::size_t>(65535, n - p);
        out.push_back(p + len >= n ? 1 : 0);   // BFINAL, BTYPE = 00, aligné sur l'octet
        out.push_back(uint8_t(len));
        out.push_back(uint8_t(len >> 8));
        out.push_back(uint8_t(~len));
        out.push_back(uint8_t(~len >> 8));
        out.insert(out.end(), d + p, d + p + len);
        p += len;
    } while (p < n);
    return out;
}

void put32(std::vector<uint8_t>& o, uint32_t v) {
    o.push_back(uint8_t(v >> 24)); o.push_back(uint8_t(v >> 16)); o.push_back(uint8_t(v >> 8)); o.push_back(uint8_t(v));
}

void chunk(std::vector<uint8_t>& o, const char type[4], const uint8_t* data, std::size_t n) {
    put32(o, uint32_t(n));
    const std::size_t start = o.size();
    o.insert(o.end(), type, type + 4);
    if (n) o.insert(o.end(), data, data + n);
    put32(o, crc32(o.data() + start, n + 4));     // type + données (§ 5.5)
}

// Prédicteur de Paeth (§ 9.4).
inline uint8_t paeth(int a, int b, int c) {
    const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return uint8_t(a);
    return uint8_t(pb <= pc ? b : c);
}

}  // namespace

uint32_t adler32(const uint8_t* p, std::size_t n) {
    uint32_t a = 1, b = 0;
    while (n) {
        const std::size_t k = std::min<std::size_t>(n, 5552);   // ni a ni b ne débordent
        for (std::size_t i = 0; i < k; ++i) { a += p[i]; b += a; }
        a %= 65521u;
        b %= 65521u;
        p += k;
        n -= k;
    }
    return (b << 16) | a;
}

std::vector<uint8_t> deflate(const uint8_t* data, std::size_t n) {
    std::vector<uint8_t> fixed = deflateFixed(data, n);
    if (fixed.size() <= n + n / 65535 * 5 + 5) return fixed;
    return deflateStored(data, n);
}

bool encode(const uint32_t* argb, int w, int h, std::vector<uint8_t>& out) {
    out.clear();
    if (!argb || w <= 0 || h <= 0 || w > (1 << 24) || h > (1 << 24)
        || uint64_t(w) * uint64_t(h) > (uint64_t(1) << 28))
        return false;
    // Lignes filtrées : un octet de filtre puis 3 × w octets RVB.
    const std::size_t stride = std::size_t(w) * 3;
    std::vector<uint8_t> raw((stride + 1) * std::size_t(h));
    std::vector<uint8_t> cur(stride), up(stride, 0), cand[5];
    for (auto& c : cand) c.resize(stride);
    for (int y = 0; y < h; ++y) {
        const uint32_t* row = argb + std::size_t(y) * std::size_t(w);
        for (int x = 0; x < w; ++x) {
            cur[std::size_t(x) * 3 + 0] = uint8_t(row[x] >> 16);
            cur[std::size_t(x) * 3 + 1] = uint8_t(row[x] >> 8);
            cur[std::size_t(x) * 3 + 2] = uint8_t(row[x]);
        }
        // Les cinq filtres (§ 9.2), le plus petit en somme des |octets signés| (§ 12.8).
        long best = -1;
        int bestF = 0;
        for (int f = 0; f < 5; ++f) {
            long sum = 0;
            for (std::size_t i = 0; i < stride; ++i) {
                const int a = i >= 3 ? cur[i - 3] : 0, b = up[i], c = i >= 3 ? up[i - 3] : 0;
                uint8_t v = cur[i];
                switch (f) {
                    case 1: v = uint8_t(v - a); break;
                    case 2: v = uint8_t(v - b); break;
                    case 3: v = uint8_t(v - ((a + b) >> 1)); break;
                    case 4: v = uint8_t(v - paeth(a, b, c)); break;
                    default: break;
                }
                cand[f][i] = v;
                sum += std::abs(int(int8_t(v)));
            }
            if (best < 0 || sum < best) { best = sum; bestF = f; }
        }
        uint8_t* dst = raw.data() + std::size_t(y) * (stride + 1);
        dst[0] = uint8_t(bestF);
        std::memcpy(dst + 1, cand[bestF].data(), stride);
        up.swap(cur);
    }
    // Flux zlib (RFC 1950) : CMF $78 (deflate, fenêtre 32 Ko), FLG $01 (niveau
    // « rapide », FCHECK : $7801 multiple de 31), données, Adler-32 gros-boutiste.
    std::vector<uint8_t> z = {0x78, 0x01};
    const std::vector<uint8_t> def = deflate(raw.data(), raw.size());
    z.insert(z.end(), def.begin(), def.end());
    put32(z, adler32(raw.data(), raw.size()));

    static const uint8_t kSig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    out.assign(kSig, kSig + 8);
    uint8_t ihdr[13];
    ihdr[0] = uint8_t(uint32_t(w) >> 24); ihdr[1] = uint8_t(uint32_t(w) >> 16);
    ihdr[2] = uint8_t(uint32_t(w) >> 8);  ihdr[3] = uint8_t(w);
    ihdr[4] = uint8_t(uint32_t(h) >> 24); ihdr[5] = uint8_t(uint32_t(h) >> 16);
    ihdr[6] = uint8_t(uint32_t(h) >> 8);  ihdr[7] = uint8_t(h);
    ihdr[8] = 8;                          // bits par canal
    ihdr[9] = 2;                          // RVB
    ihdr[10] = ihdr[11] = ihdr[12] = 0;   // deflate, filtres adaptatifs, sans entrelacement
    chunk(out, "IHDR", ihdr, sizeof ihdr);
    chunk(out, "IDAT", z.data(), z.size());
    chunk(out, "IEND", nullptr, 0);
    return true;
}

bool write(const char* path, const uint32_t* argb, int w, int h) {
    std::vector<uint8_t> png;
    if (!path || !encode(argb, w, h, png)) return false;
    std::FILE* f = neost::u8::fopen(path, "wb");
    if (!f) return false;
    bool ok = std::fwrite(png.data(), 1, png.size(), f) == png.size();
    if (std::fclose(f) != 0) ok = false;   // disque plein : l'échec peut n'arriver qu'au flush
    return ok;
}

bool hasPngExtension(const char* path) {
    if (!path) return false;
    const std::size_t n = std::strlen(path);
    if (n < 4) return false;
    const char* e = path + n - 4;
    return e[0] == '.' && std::tolower((unsigned char)e[1]) == 'p' && std::tolower((unsigned char)e[2]) == 'n'
        && std::tolower((unsigned char)e[3]) == 'g';
}

}  // namespace neost::png
