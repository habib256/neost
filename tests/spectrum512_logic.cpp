// =============================================================================
//  spectrum512_logic.cpp — autotest du convertisseur Spectrum 512 (util/Spectrum512).
//
//  1. Règle de position : formatSlot est la formule de tools/run_spec512_truth.py
//     (couleur c au pixel 10c + 1 si c pair, 10c − 5 si c impair, puis 160 plus loin).
//  2. SPU ST, STE et Enhanced, SPC et fichiers incomplets.
//  3. Conversion d'une image de synthèse (dégradés, aplats sombres, gris, bords
//     nets) : registres 0, 16 et 32 noirs, index interdit jamais employé, même
//     sortie à chaque appel, écart borné après flou léger, et aucune rupture de
//     qualité aux colonnes où les registres basculent. Aplat exact en STE.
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

uint64_t hashBytes(const std::vector<uint8_t>& bytes) {
    uint64_t hash = 14695981039346656037ull;
    for (uint8_t b : bytes) {
        hash ^= b;
        hash *= 1099511628211ull;
    }
    return hash;
}

void checkSpc(Checks& t) {
    // Fichier construit sans l'encodeur : quatre plans distincts, littéraux,
    // répétitions de 130 et de 28 octets, puis deux couleurs en ordre croissant.
    constexpr std::size_t paletteStart = 12 + 508;
    std::vector<uint8_t> file{0x53, 0x50, 0, 0, 0, 0, 0x01, 0xFC, 0, 0, 0x04, 0xAE};
    for (int plane = 0; plane < 4; ++plane) {
        file.insert(file.end(), {1, uint8_t(0x12 + plane), uint8_t(0x34 + plane)});
        for (int run = 0; run < 61; ++run)
            file.insert(file.end(), {128, uint8_t(0x56 + plane)});
        file.insert(file.end(), {230, uint8_t(0x78 + plane)});
    }
    // Bit 15 parasite sans mot associé, signalé dans ST NEWS.
    file.insert(file.end(), {0xC0, 0x02, 0x08, 0x4F, 0x01, 0x23});
    file.resize(paletteStart + 1198, 0);

    Picture pic;
    t.that("spc: independent fixture", decodeSpc(file.data(), file.size(), pic));
    t.that("spc: first line omitted", pic.bitmap[0] == 0 && pic.bitmap[79] == 0);
    for (int plane = 0; plane < 4; ++plane) {
        t.that("spc: plane order", pic.bitmap[80 + plane] == uint16_t(0x1234 + 0x101 * plane));
        t.that("spc: long run", pic.bitmap[84 + plane] == uint16_t(0x5656 + 0x101 * plane));
        t.that("spc: last word", pic.bitmap[15996 + plane] == uint16_t(0x7878 + 0x101 * plane));
    }
    t.that("spc: palette mask", pic.palette[0] == 0 && pic.palette[1] == 0x84F &&
                                 pic.palette[14] == 0x123 && pic.palette[15] == 0 && pic.palette[16] == 0);
    t.that("spc: STE detected", isSte(pic));

    const auto encoded = encodeSpc(pic);
    Picture copy;
    t.that("spc: decode encoded fixture", decodeSpc(encoded.data(), encoded.size(), copy));
    t.that("spc: lossless round trip", copy.bitmap == pic.bitmap && copy.palette == pic.palette);
    t.that("spc: canonical header and palette", encoded.size() > 1198 && encoded[0] == 0x53 &&
           encoded[1] == 0x50 && encoded[2] == 0 && encoded[3] == 0 &&
           encoded[encoded.size() - 1198] == 0x40 && encoded[encoded.size() - 1197] == 0x02);
    pic.palette[15] = 0x123;
    t.that("spc: reserved palette entry refused", encodeSpc(pic).empty());
    pic.palette[15] = 0;

    t.that("spc: null refused", !decodeSpc(nullptr, file.size(), copy));
    t.that("spc: truncated header refused", !decodeSpc(file.data(), 11, copy));
    t.that("spc: truncated file refused", !decodeSpc(file.data(), file.size() - 1, copy));
    file[7] = 0xFB;   // La section RLE s'arrête sur le contrôle du dernier paquet.
    file[11] = 0xAF;
    t.that("spc: truncated RLE packet refused", !decodeSpc(file.data(), file.size(), copy));
    file[7] = 0xFC;
    file[11] = 0xAE;
    file[paletteStart - 2] = 229;   // Un octet décompressé de trop.
    t.that("spc: RLE overrun refused", !decodeSpc(file.data(), file.size(), copy));
    file[paletteStart - 2] = 230;
    file.back() = 0x02;   // Le dernier masque annonce un mot absent.
    t.that("spc: truncated palette word refused", !decodeSpc(file.data(), file.size(), copy));
    t.that("spc: failed decode leaves picture intact", copy.bitmap == pic.bitmap && copy.palette == pic.palette);
}

void checkSte(Checks& t, const SlotTable& spu) {
    std::vector<uint8_t> shown(std::size_t(kWidth) * kHeight * 3);
    Picture pic;
    pic.palette[0] = 0xF123;   // Le quartet de poids fort est ignoré sur ST.
    render(pic, spu, shown.data());
    t.that("ste: upper nibble alone is not STE", !isSte(pic) &&
           shown[0] == 36 && shown[1] == 73 && shown[2] == 109);
    pic.palette[0] = 0x084F;
    pic.palette[16] = 0x0700;
    auto file = encodeSpu(pic);
    Picture copy;
    t.that("spu: STE words are big-endian", file[32000] == 0x08 && file[32001] == 0x4F);
    t.that("spu: STE round trip", decodeSpu(file.data(), file.size(), copy) &&
           copy.bitmap == pic.bitmap && copy.palette == pic.palette);
    render(copy, spu, shown.data());
    t.that("ste: bit order and picture-wide detection", isSte(copy) &&
           shown[0] == 17 && shown[1] == 136 && shown[2] == 255 && shown[3] == 238);

    file[0] = '5';
    file[1] = 'B';
    file[2] = 'I';
    file[3] = 'T';
    file[32000] = 0xA8;   // Rouge 3, vert 16 et bleu 31 sur la grille à 5 bits.
    t.that("spu: Enhanced byte-exact round trip", decodeSpu(file.data(), file.size(), copy) &&
           encodeSpu(copy) == file);
    render(copy, spu, shown.data());
    t.that("spu: Enhanced fifth bits", shown[0] == 25 && shown[1] == 132 && shown[2] == 255);
    t.that("spc: Enhanced refused", encodeSpc(copy).empty());

    // L'index 15 est exclu pour produire un SPC standard avec convert.
    SlotTable table = spu;
    for (auto& slots : table.slot) slots[15] = -1;
    auto src = shown;
    for (std::size_t i = 0; i < src.size(); i += 3) {
        src[i] = 17;
        src[i + 1] = 136;
        src[i + 2] = 255;
    }
    Options opt;
    opt.ste = true;
    opt.effort = 25;
    const Picture converted = convert(src.data(), table, opt);
    render(converted, table, shown.data());
    t.that("ste: exact solid colour", isSte(converted) && shown == src);
    const auto spc = encodeSpc(converted);
    t.that("ste: converted SPC round trip", decodeSpc(spc.data(), spc.size(), copy) &&
           copy.bitmap == converted.bitmap && copy.palette == converted.palette);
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
    checkSpc(t);
    checkSte(t, spu);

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
    // Empreintes du convertisseur ST avant l'ajout du STE.
    t.that("convert: ST file identical to baseline", hashBytes(encodeSpu(p)) == 0x1192888226DA2823ull);
    t.that("render: ST pixels identical to baseline", hashBytes(shown) == 0xF5DC105713D0A3E0ull);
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

    // En imposant un seul index dont les trois fenêtres sont décalées, vérifier
    // les deux bascules au pixel près, y compris avec une table personnalisée.
    Options optimized = opt;
    optimized.optimize = true;
    optimized.keep = 0;
    SlotTable shifted = spu;
    auto bands = src;
    for (int x = 0; x < kWidth; ++x) {
        const int band = x < 72 ? 0 : x < 232 ? 1 : 2;
        shifted.slot[x].fill(-1);
        shifted.slot[x][7] = 7 + 16 * band;
        for (int y = 0; y < kHeight; ++y)
            for (int c = 0; c < 3; ++c)
                bands[3 * (y * kWidth + x) + c] = c == band ? 255 : 0;
    }
    const Picture stripes = convert(bands.data(), shifted, optimized);
    render(stripes, shifted, shown.data());
    t.that("optimize: custom register windows exact", shown == bands);

    // L'optimisation ne doit pas sacrifier la fidélité pour utiliser plus de teintes.
    const Picture improved = convert(src.data(), spu, optimized);
    render(improved, spu, shown.data());
    const auto smooth = blur(shown);
    long long error = 0;
    for (std::size_t i = 0; i < smooth.size(); ++i) error += std::abs(bs[i] - smooth[i]);
    t.that("optimize: blurred gradient error", error <= total);

    // Un index interdit à une position n'y est jamais employé.
    SlotTable restricted = spu;
    for (int x = 100; x < 140; ++x) restricted.slot[x][5] = -1;
    const Picture r = convert(src.data(), restricted, opt);
    bool unused = true;
    for (int y = 0; y < kHeight; ++y)
        for (int x = 100; x < 140; ++x) unused = unused && pixelIndex(r, x, y) != 5;
    t.that("convert: forbidden index unused", unused);

    optimized.ste = true;
    for (auto& slots : restricted.slot) slots[15] = -1;
    const Picture spcPic = convert(src.data(), restricted, optimized);
    bool valid = true;
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x)
            valid = valid && restricted.slot[x][pixelIndex(spcPic, x, y)] >= 0;
        for (int s : {0, 15, 16, 31, 32, 47}) valid = valid && !spcPic.palette[48 * y + s];
    }
    t.that("optimize: STE restricted indices and SPC slots", valid && !encodeSpc(spcPic).empty());

    std::fprintf(stderr, "[spectrum512] %s (blurred error %lld/16, worst switch column %lld, median %lld)\n",
                 t.failures ? "FAILED" : "ok", mean, worstSwitch, median);
    return t.failures;
}

#ifdef SPECTRUM512_MAIN
int main() { return testSpectrum512() ? 1 : 0; }
#endif
