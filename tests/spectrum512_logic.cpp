// =============================================================================
//  spectrum512_logic.cpp — autotest du convertisseur Spectrum 512 (util/Spectrum512).
//
//  1. Règle de position : formatSlot est la formule de tools/run_spec512_truth.py
//     (couleur c au pixel 10c + 1 si c pair, 10c − 5 si c impair, puis 160 plus loin).
//  2. .SPU : encodage puis décodage à l'identique, tailles refusées.
//  3. Conversion d'une image de synthèse (dégradés, aplats sombres, gris, bords
//     nets) : registres 0, 16 et 32 noirs, index interdit jamais employé, même
//     sortie à chaque appel, écart borné après flou léger, et aucune rupture de
//     qualité aux colonnes où les registres basculent.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Spectrum512.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace neost::spectrum512;

namespace {

struct Checks {
    int failures = 0;
    void that(const char* label, bool ok) {
        if (ok) return;
        ++failures;
        std::fprintf(stderr, "[spectrum512] FAIL %s\n", label);
    }
};

// Image de synthèse : ciel en dégradé, aplat sombre, gris neutre, damier net.
std::vector<uint8_t> synthetic() {
    std::vector<uint8_t> rgb(std::size_t(kWidth) * kHeight * 3);
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x) {
            uint8_t* p = &rgb[(std::size_t(y) * kWidth + x) * 3];
            int r, g, b;
            if (y < 80) {                      // dégradé violet vers orange
                r = 40 + x * 200 / 319;
                g = 20 + y * 120 / 79;
                b = 160 - x * 120 / 319;
            } else if (y < 120) {              // aplat sombre bleuté
                r = 18, g = 20, b = 34;
            } else if (y < 160) {              // gris neutre entre deux niveaux du ST
                r = g = b = 127;
            } else {                           // bords nets
                const bool on = ((x / 12) + (y / 8)) & 1;
                r = on ? 230 : 30, g = on ? 60 : 200, b = on ? 40 : 220;
            }
            p[0] = uint8_t(r), p[1] = uint8_t(g), p[2] = uint8_t(b);
        }
    return rgb;
}

// Moyenne 3 × 3, pour comparer ce que l'œil intègre plutôt que la trame.
std::vector<int> blur(const std::vector<uint8_t>& rgb) {
    std::vector<int> out(rgb.size());
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x)
            for (int i = 0; i < 3; ++i) {
                int s = 0, n = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int yy = y + dy, xx = x + dx;
                        if (yy < 0 || yy >= kHeight || xx < 0 || xx >= kWidth) continue;
                        s += rgb[(std::size_t(yy) * kWidth + xx) * 3 + i];
                        ++n;
                    }
                out[(std::size_t(y) * kWidth + x) * 3 + i] = s * 16 / n;
            }
    return out;
}

}  // namespace

int testSpectrum512() {
    Checks t;

    // 1. Règle du format.
    for (int c = 0; c < 16; ++c) {
        const int x1 = 10 * c + ((c & 1) ? -5 : 1);
        if (x1 > 0) t.that("rule: before x1", formatSlot(x1 - 1, c) == c);
        t.that("rule: from x1", formatSlot(std::max(x1, 0), c) == c + 16 || x1 < 0);
        t.that("rule: last of palette 1", formatSlot(x1 + 159, c) == c + 16);
        t.that("rule: palette 2", formatSlot(x1 + 160, c) == c + 32);
    }
    t.that("rule: index 1 at x 4", formatSlot(4, 1) == 1 && formatSlot(5, 1) == 17);
    t.that("rule: index 15 at x 305", formatSlot(304, 15) == 31 && formatSlot(305, 15) == 47);
    t.that("rule: index 0 at x 0", formatSlot(0, 0) == 0 && formatSlot(1, 0) == 16);
    const SlotTable spu = formatTable();
    t.that("rule: table", spu.slot[200][7] == formatSlot(200, 7));
    t.that("levels", levelToByte(0) == 0 && levelToByte(7) == 255 && levelToByte(3) == 109);

    // 2. .SPU.
    Picture a;
    for (std::size_t i = 0; i < a.bitmap.size(); ++i) a.bitmap[i] = uint16_t(i * 2654435761u >> 7);
    for (std::size_t i = 0; i < a.palette.size(); ++i) a.palette[i] = uint16_t((i * 40503u) & 0x777);
    const std::vector<uint8_t> file = encodeSpu(a);
    Picture b;
    t.that("spu: size", file.size() == kSpuSize);
    t.that("spu: decode", decodeSpu(file.data(), file.size(), b));
    t.that("spu: round trip", a.bitmap == b.bitmap && a.palette == b.palette);
    t.that("spu: big-endian", file[32000] == a.palette[0] >> 8 && file[32001] == (a.palette[0] & 255));
    t.that("spu: short file refused", !decodeSpu(file.data(), file.size() - 1, b));

    // 3. Conversion.
    const std::vector<uint8_t> src = synthetic();
    Options opt;
    opt.effort = 50;
    const Picture p = convert(src.data(), spu, opt);
    const Picture q = convert(src.data(), spu, opt);
    t.that("convert: deterministic", p.bitmap == q.bitmap && p.palette == q.palette);
    bool black = true, st = true;
    for (int y = 0; y < kHeight; ++y)
        for (int s = 0; s < 48; ++s) {
            const uint16_t w = p.palette[std::size_t(y) * 48 + s];
            if ((s & 15) == 0 && w) black = false;
            if (w & 0xF888) st = false;
        }
    t.that("convert: registers 0, 16, 32 black", black);
    t.that("convert: 512 ST colours", st);
    bool blankLine = true;
    for (int i = 0; i < 80; ++i) blankLine = blankLine && p.bitmap[i] == 0;
    t.that("convert: bitmap line 0 empty", blankLine);

    std::vector<uint8_t> shown(src.size());
    render(p, spu, shown.data());
    const std::vector<int> bs = blur(src), bo = blur(shown);
    long long total = 0;
    std::vector<long long> column(kWidth, 0);
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x)
            for (int i = 0; i < 3; ++i) {
                const std::size_t k = (std::size_t(y) * kWidth + x) * 3 + i;
                const int e = std::abs(bs[k] - bo[k]);
                total += e;
                column[x] += e;
            }
    // Écart moyen en seizièmes de niveau 8 bits : moins de 4 sur 255.
    const long long mean = total / (static_cast<long long>(kWidth) * kHeight * 3);
    if (mean >= 4 * 16) std::fprintf(stderr, "[spectrum512] mean blurred error %lld/16\n", mean);
    t.that("convert: blurred error below 4/255", mean < 4 * 16);
    // Aucune colonne de bascule nettement pire que les autres.
    std::vector<long long> sorted(column.begin() + 2, column.end() - 2);
    std::sort(sorted.begin(), sorted.end());
    const long long median = sorted[sorted.size() / 2];
    long long worstSwitch = 0;
    for (int c = 1; c < 16; ++c) {
        const int x1 = 10 * c + ((c & 1) ? -5 : 1);
        for (int x : {x1 - 1, x1, x1 + 159, x1 + 160})
            if (x >= 2 && x < kWidth - 2) worstSwitch = std::max(worstSwitch, column[x]);
    }
    if (worstSwitch * 2 > median * 3 + 2000)
        std::fprintf(stderr, "[spectrum512] switch column %lld vs median %lld\n", worstSwitch, median);
    t.that("convert: no quality break at register switches", worstSwitch * 2 <= median * 3 + 2000);

    // Un index interdit à une position n'y est jamais employé.
    SlotTable restricted = spu;
    for (int x = 100; x < 140; ++x) restricted.slot[x][5] = -1;
    const Picture r = convert(src.data(), restricted, opt);
    bool unused = true;
    for (int y = 0; y < kHeight; ++y)
        for (int x = 100; x < 140; ++x) unused = unused && pixelIndex(r, x, y) != 5;
    t.that("convert: forbidden index unused", unused);

    std::fprintf(stderr, "[spectrum512] %s (blurred error %lld/16, worst switch column %lld, median %lld)\n",
                 t.failures ? "FAILED" : "ok", mean, worstSwitch, median);
    return t.failures;
}

#ifdef SPECTRUM512_MAIN
int main() { return testSpectrum512() ? 1 : 0; }
#endif
