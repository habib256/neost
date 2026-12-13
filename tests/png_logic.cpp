// Encodeur PNG (util/Png) : l'image écrite se relit par le décodeur stb_image du dépôt
// (extern/stb, compilé ici en statique, PNG seul) et redonne les pixels EXACTS ; la
// structure est vérifiée à part (signature, IHDR, CRC-32 de chaque bloc, en-tête zlib,
// Adler-32 du flux décompressé), le deflate seul aussi (aléatoire, répétitif, vide,
// long). Références des formats : src/util/Png.hpp.
#include "util/Archive.hpp"
#include "util/Crc32.hpp"
#include "util/Png.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wcast-qual"
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#pragma GCC diagnostic ignored "-Wuseless-cast"
#pragma GCC diagnostic ignored "-Wold-style-cast"
#endif
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace {

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "[png] FAIL: %s\n", label); }
}

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

// Une image façon carte de chaleur : fond sombre uni, colonnes, taches vives, bruit.
std::vector<uint32_t> sample(int w, int h, uint32_t seed) {
    std::vector<uint32_t> px(std::size_t(w) * std::size_t(h), 0xFF16171Bu);
    uint32_t s = seed;
    auto rnd = [&]() { s = s * 1664525u + 1013904223u; return s >> 8; };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint32_t& p = px[std::size_t(y) * std::size_t(w) + std::size_t(x)];
            if (x % 97 < 3) p = 0xFF4E525Bu;
            if ((x / 7 + y / 5) % 11 == 0) p = 0xFF000000u | (rnd() & 0xFFFFFFu);
            if (y % 64 == 0) p = 0xFFF2F2F2u;
        }
    return px;
}

// Décode par stb_image et compare chaque pixel (RVB).
bool roundTrip(const std::vector<uint32_t>& px, int w, int h, std::vector<uint8_t>* outPng = nullptr) {
    std::vector<uint8_t> png;
    if (!neost::png::encode(px.data(), w, h, png)) return false;
    int dw = 0, dh = 0, comp = 0;
    unsigned char* d = stbi_load_from_memory(png.data(), int(png.size()), &dw, &dh, &comp, 3);
    if (!d) return false;
    bool same = dw == w && dh == h && comp == 3;
    for (std::size_t i = 0; same && i < px.size(); ++i)
        same = d[i * 3] == uint8_t(px[i] >> 16) && d[i * 3 + 1] == uint8_t(px[i] >> 8) && d[i * 3 + 2] == uint8_t(px[i]);
    stbi_image_free(d);
    if (outPng) *outPng = png;
    return same;
}

void testStructure() {
    const int w = 333, h = 77;
    const std::vector<uint32_t> px = sample(w, h, 7);
    std::vector<uint8_t> png;
    check(roundTrip(px, w, h, &png), "PNG decodes (stb_image) to the exact pixels");
    static const uint8_t kSig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    check(png.size() > 8 && std::memcmp(png.data(), kSig, 8) == 0, "PNG signature");
    // Blocs : longueur, type, CRC sur type + données.
    std::size_t p = 8;
    std::vector<std::string> types;
    std::vector<uint8_t> idat;
    bool crcOk = true, ihdrOk = false;
    while (p + 12 <= png.size()) {
        const uint32_t len = be32(&png[p]);
        if (p + 12 + len > png.size()) { crcOk = false; break; }
        const std::string type(reinterpret_cast<const char*>(&png[p + 4]), 4);
        types.push_back(type);
        crcOk = crcOk && be32(&png[p + 8 + len]) == neost::crc32(&png[p + 4], len + 4);
        const uint8_t* data = &png[p + 8];
        if (type == "IHDR")
            ihdrOk = len == 13 && be32(data) == uint32_t(w) && be32(data + 4) == uint32_t(h) && data[8] == 8
                  && data[9] == 2 && data[10] == 0 && data[11] == 0 && data[12] == 0;
        if (type == "IDAT") idat.insert(idat.end(), data, data + len);
        p += 12 + len;
    }
    check(p == png.size() && crcOk, "every chunk CRC-32 matches");
    check(types.size() == 3 && types[0] == "IHDR" && types[1] == "IDAT" && types[2] == "IEND",
          "chunks: IHDR, IDAT, IEND");
    check(ihdrOk, "IHDR: size, 8-bit RGB, no interlace");
    // zlib : en-tête (FCHECK), corps deflate, Adler-32 des lignes filtrées.
    check(idat.size() > 6 && idat[0] == 0x78 && ((idat[0] << 8) | idat[1]) % 31 == 0 && !(idat[1] & 0x20),
          "zlib header: deflate, 32 KB window, FCHECK, no dictionary");
    int rawLen = 0;
    char* raw = stbi_zlib_decode_malloc(reinterpret_cast<const char*>(idat.data()), int(idat.size()), &rawLen);
    check(raw && rawLen == (w * 3 + 1) * h, "zlib stream inflates to h filtered rows");
    if (raw) {
        check(be32(&idat[idat.size() - 4]) == neost::png::adler32(reinterpret_cast<const uint8_t*>(raw), std::size_t(rawLen)),
              "Adler-32 of the inflated rows matches the stream trailer");
        bool filters = true;
        for (int y = 0; y < h; ++y) filters = filters && uint8_t(raw[y * (w * 3 + 1)]) <= 4;
        check(filters, "row filter types within 0..4");
        STBI_FREE(raw);
    }
    // Compression réelle : bien plus petit que les lignes brutes.
    check(png.size() < std::size_t(w * 3 + 1) * std::size_t(h) / 2, "heat-map-like image compresses (< 1/2 raw)");
}

void testDeflate() {
    // Deflate seul, relu par stb_image (sans en-tête zlib).
    auto inflates = [](const std::vector<uint8_t>& in) {
        const std::vector<uint8_t> def = neost::png::deflate(in.data(), in.size());
        int n = 0;
        char* out = stbi_zlib_decode_noheader_malloc(reinterpret_cast<const char*>(def.data()), int(def.size()), &n);
        const bool ok = out && std::size_t(n) == in.size() && (in.empty() || std::memcmp(out, in.data(), in.size()) == 0);
        if (out) STBI_FREE(out);
        return ok;
    };
    std::vector<uint8_t> v;
    check(inflates(v), "deflate: empty input");
    v.assign(100000, 0x2A);
    check(inflates(v) && neost::png::deflate(v.data(), v.size()).size() < 2000, "deflate: long run, matches of 258");
    uint32_t s = 1;
    v.resize(200000);
    for (auto& b : v) { s = s * 1103515245u + 12345u; b = uint8_t(s >> 16); }
    const std::vector<uint8_t> def = neost::png::deflate(v.data(), v.size());
    check(inflates(v) && def.size() <= v.size() + v.size() / 65535 * 5 + 5, "deflate: random data, stored fallback");
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = uint8_t((i % 300) < 150 ? i % 7 : v[i]);
    check(inflates(v), "deflate: mixed literals and distant matches");
    check(neost::png::adler32(reinterpret_cast<const uint8_t*>("Wikipedia"), 9) == 0x11E60398u,
          "Adler-32 of \"Wikipedia\" = $11E60398 (published reference value)");
}

void testEdges() {
    check(roundTrip(std::vector<uint32_t>{0xFFFF0000u}, 1, 1), "1x1 image");
    check(roundTrip(sample(1024, 640, 3), 1024, 640), "1024x640 heat-map export size");
    std::vector<uint8_t> png;
    check(!neost::png::encode(nullptr, 4, 4, png) && !neost::png::encode(sample(4, 4, 1).data(), 0, 4, png),
          "empty or null image refused");
    // Décodeur des vignettes d'états : pixels exacts, refus du tronqué et du trop grand sans rien laisser derrière.
    std::vector<uint8_t> thumb, rgba;
    int tw = 0, th = 0;
    const std::vector<uint32_t> px = sample(40, 25, 5);
    neost::png::encode(px.data(), 40, 25, thumb);
    bool same = neost::archive::decodePng(thumb.data(), thumb.size(), 64, rgba, tw, th) && tw == 40 && th == 25
             && rgba.size() == px.size() * 4;
    for (std::size_t i = 0; same && i < px.size(); ++i)
        same = rgba[i * 4] == uint8_t(px[i] >> 16) && rgba[i * 4 + 1] == uint8_t(px[i] >> 8)
            && rgba[i * 4 + 2] == uint8_t(px[i]) && rgba[i * 4 + 3] == 0xFF;
    check(same, "thumbnail decoder: exact RGBA pixels");
    check(!neost::archive::decodePng(thumb.data(), thumb.size(), 32, rgba, tw, th) && rgba.empty() && tw == 0,
          "thumbnail decoder: larger than allowed is refused");
    check(!neost::archive::decodePng(thumb.data(), 20, 64, rgba, tw, th) && !neost::archive::decodePng(nullptr, 0, 64, rgba, tw, th),
          "thumbnail decoder: truncated or empty data is refused");
    check(neost::png::hasPngExtension("a/b/map.PNG") && neost::png::hasPngExtension("x.png")
          && !neost::png::hasPngExtension("x.ppm") && !neost::png::hasPngExtension("png"),
          "extension test");
}

}  // namespace

int testPng() {
    g_checks = g_failures = 0;
    testStructure();
    testDeflate();
    testEdges();
    std::printf("[png] %d checks, %d FAIL\n", g_checks, g_failures);
    return g_failures;
}
