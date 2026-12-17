// =============================================================================
//  Spectrum512.cpp — conversion RVB → Spectrum 512 (voir Spectrum512.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Spectrum512.hpp"

#include <algorithm>
#include <cstring>

namespace neost::spectrum512 {

namespace {

// Couleur en seizièmes d'unité 8 bits : la diffusion d'erreur garde ses fractions.
struct Rgb {
    int v[3];
};

constexpr int kScale = 16;
// Poids perceptifs (vert, puis rouge, puis bleu), entiers pour un calcul reproductible.
constexpr int64_t kWeight[3] = {4, 8, 3};

inline int64_t dist(const Rgb& a, const Rgb& b) {
    int64_t s = 0;
    for (int i = 0; i < 3; ++i) {
        const int64_t e = a.v[i] - b.v[i];
        s += kWeight[i] * e * e;
    }
    return s;
}

// Écart de teinte seul (luminance exclue) : la diffusion ne doit pas semer de
// points colorés sur une surface neutre pour atteindre un gris intermédiaire.
inline int64_t chromaDist(const Rgb& a, const Rgb& b) {
    const int64_t dr = a.v[0] - b.v[0], dg = a.v[1] - b.v[1], db = a.v[2] - b.v[2];
    return (dr - dg) * (dr - dg) + (db - dg) * (db - dg);
}

inline int quantizeLevel(int v) {   // v en seizièmes → niveau ST 0..7
    const int l = (v * 7 + 255 * kScale / 2) / (255 * kScale);
    return std::clamp(l, 0, 7);
}

inline Rgb levelColor(int r, int g, int b) {
    return Rgb{{levelToByte(r) * kScale, levelToByte(g) * kScale, levelToByte(b) * kScale}};
}

inline Rgb quantize(const Rgb& c) {
    return levelColor(quantizeLevel(c.v[0]), quantizeLevel(c.v[1]), quantizeLevel(c.v[2]));
}

inline uint16_t toWord(const Rgb& c) {
    return uint16_t(quantizeLevel(c.v[0]) << 8 | quantizeLevel(c.v[1]) << 4 | quantizeLevel(c.v[2]));
}

inline bool fixedSlot(int s) { return (s & 15) == 0; }   // 0, 16, 32 : noirs

// Générateur xorshift32 : la même suite partout.
struct Random {
    uint32_t state;
    uint32_t next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
};

// Pour chaque pixel, ses candidats (registre et index), interdits exclus.
struct Candidates {
    std::array<std::array<int8_t, 16>, kWidth> slot{};
    std::array<std::array<int8_t, 16>, kWidth> index{};
    std::array<int, kWidth> count{};
    std::array<std::vector<int>, 48> window;   // pixels où chaque registre peut servir
};

Candidates candidates(const SlotTable& table) {
    Candidates c;
    for (int x = 0; x < kWidth; ++x) {
        for (int k = 0; k < 16; ++k) {
            const int s = table.slot[x][k];
            if (s < 0 || s >= 48) continue;
            c.slot[x][c.count[x]] = int8_t(s);
            c.index[x][c.count[x]] = int8_t(k);
            ++c.count[x];
            c.window[s].push_back(x);
        }
    }
    return c;
}

// Une ligne vue par le choix des couleurs : chaque pixel est remplacé par les
// sommets du tétraèdre de la grille des 512 teintes qui contient sa couleur, avec
// leurs poids barycentriques. La diffusion d'erreur mélange exactement ces sommets :
// une palette qui les contient rend l'aplat sans bruit coloré ni rayure, même
// quand la teinte tombe entre deux niveaux du ST.
struct Point {
    int x;
    int weight;
    Rgb color;
};

void latticePoints(const Rgb& t, int x, int weight, std::vector<Point>& out) {
    int base[3], frac[3];
    for (int i = 0; i < 3; ++i) {
        const int v = std::clamp(t.v[i], 0, 255 * kScale);
        int b = std::min(6, v * 7 / (255 * kScale));
        while (b < 6 && levelToByte(b + 1) * kScale <= v) ++b;
        while (b > 0 && levelToByte(b) * kScale > v) --b;
        const int lo = levelToByte(b) * kScale, hi = levelToByte(b + 1) * kScale;
        base[i] = b;
        frac[i] = std::clamp((v - lo) * 256 / (hi - lo), 0, 256);
    }
    int order[3] = {0, 1, 2};
    std::sort(order, order + 3, [&](int a, int b) { return frac[a] > frac[b] || (frac[a] == frac[b] && a < b); });
    int level[3] = {base[0], base[1], base[2]};
    int prev = 256;
    for (int k = 0; k <= 3; ++k) {
        const int f = k < 3 ? frac[order[k]] : 0;
        const int w = prev - f;
        if (w >= 16) out.push_back(Point{x, weight * w, levelColor(level[0], level[1], level[2])});
        if (k < 3) level[order[k]] = std::min(7, level[order[k]] + 1);
        prev = f;
    }
}

// Somme pondérée des écarts de la meilleure affectation ; err reçoit l'écart par point.
int64_t assign(const Candidates& cand, const std::vector<Point>& pts, const Rgb* pal, int* chosen, int64_t* err) {
    int64_t total = 0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const Point& p = pts[i];
        int64_t best = INT64_MAX;
        int bs = 0;
        for (int j = 0; j < cand.count[p.x]; ++j) {
            const int s = cand.slot[p.x][j];
            const int64_t d = dist(p.color, pal[s]);
            if (d < best) {
                best = d;
                bs = s;
            }
        }
        best *= p.weight;
        if (chosen) chosen[i] = bs;
        if (err) err[i] = best;
        total += best;
    }
    return total;
}

// Moyenne pondérée des points de chaque registre.
void centroids(const std::vector<Point>& pts, const int* chosen, int64_t (*sum)[3], int64_t* n) {
    for (int s = 0; s < 48; ++s) n[s] = sum[s][0] = sum[s][1] = sum[s][2] = 0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        n[chosen[i]] += pts[i].weight;
        for (int c = 0; c < 3; ++c) sum[chosen[i]][c] += int64_t(pts[i].color.v[c]) * pts[i].weight;
    }
}

// Palette d'une ligne : plusieurs départs de k-moyennes, arrondi aux 512 teintes
// dans les dernières itérations, puis retour aux couleurs de la ligne précédente
// quand elles coûtent presque autant (pas de rayure ni de saut de palette).
void choosePalette(const Candidates& cand, const std::vector<Point>& pts, const Rgb* previous, int line,
                   const Options& opt, Rgb* out) {
    const int trials = std::max(2, 8 * opt.effort / 100);
    constexpr int kIterations = 16, kQuantized = 10;
    Random rng{uint32_t(0x9E3779B9u ^ (uint32_t(line) * 2654435761u)) | 1u};
    const Rgb black{{0, 0, 0}};
    // Points utilisables par chaque registre.
    std::array<std::vector<int>, 48> window;
    for (std::size_t i = 0; i < pts.size(); ++i)
        for (int j = 0; j < cand.count[pts[i].x]; ++j) window[cand.slot[pts[i].x][j]].push_back(int(i));
    int64_t bestCost = INT64_MAX;
    Rgb best[48];
    Rgb p[48], q[48];
    std::vector<int> chosen(pts.size());
    std::vector<int64_t> err(pts.size());
    int64_t sum[48][3], n[48];
    for (int trial = 0; trial < trials; ++trial) {
        for (int s = 0; s < 48; ++s) {
            const auto& w = window[s];
            if (previous && trial == 0) p[s] = previous[s];
            else if (w.empty()) p[s] = black;
            else if (trial == 1) p[s] = pts[w[w.size() / 2]].color;
            else p[s] = pts[w[rng.next() % w.size()]].color;
            if (fixedSlot(s)) p[s] = black;
        }
        for (int it = 0; it < kIterations; ++it) {
            const bool quantized = it >= kQuantized;
            const Rgb* use = p;
            if (quantized) {
                for (int s = 0; s < 48; ++s) q[s] = quantize(p[s]);
                use = q;
            }
            const int64_t cost = assign(cand, pts, use, chosen.data(), err.data());
            if (quantized && cost < bestCost) {
                bestCost = cost;
                std::copy(q, q + 48, best);
            }
            centroids(pts, chosen.data(), sum, n);
            for (int s = 0; s < 48; ++s) {
                if (fixedSlot(s)) continue;
                if (n[s]) {
                    for (int c = 0; c < 3; ++c) p[s].v[c] = int(sum[s][c] / n[s]);
                } else if (!window[s].empty()) {
                    // Registre inutilisé : il prend le point le plus mal servi de sa fenêtre.
                    int z = window[s][0];
                    for (int i : window[s])
                        if (err[i] > err[z]) z = i;
                    p[s] = pts[z].color;
                    err[z] = 0;
                }
            }
        }
    }
    // Continuité : un registre garde la couleur de la ligne précédente tant que le
    // changement ne gagne pas au moins `keep` sur l'écart de la ligne. Les registres
    // qui changent sont ensuite recentrés sur les points qui leur restent.
    if (previous && opt.keep > 0) {
        const int64_t lambda = int64_t(opt.keep) * 15 * kScale * kScale * 256;
        int64_t cost = assign(cand, pts, best, nullptr, nullptr);
        for (int pass = 0; pass < 2; ++pass) {
            for (int s = 0; s < 48; ++s) {
                if (fixedSlot(s) || toWord(best[s]) == toWord(previous[s])) continue;
                const Rgb was = best[s];
                best[s] = previous[s];
                const int64_t c = assign(cand, pts, best, nullptr, nullptr);
                if (c - cost <= lambda) cost = c;
                else best[s] = was;
            }
            for (int it = 0; it < 3; ++it) {
                assign(cand, pts, best, chosen.data(), nullptr);
                centroids(pts, chosen.data(), sum, n);
                Rgb trial[48];
                std::copy(best, best + 48, trial);
                for (int s = 0; s < 48; ++s) {
                    if (fixedSlot(s) || !n[s] || toWord(best[s]) == toWord(previous[s])) continue;
                    Rgb m;
                    for (int c = 0; c < 3; ++c) m.v[c] = int(sum[s][c] / n[s]);
                    trial[s] = quantize(m);
                    if (toWord(trial[s]) == toWord(previous[s])) trial[s] = best[s];   // ne pas compter un faux changement
                }
                const int64_t c = assign(cand, pts, trial, nullptr, nullptr);
                if (c >= cost) break;
                cost = c;
                std::copy(trial, trial + 48, best);
            }
        }
    }
    std::copy(best, best + 48, out);
}

}  // namespace

uint8_t levelToByte(int level) { return uint8_t((level * 255 + 3) / 7); }

int formatSlot(int x, int c) {
    const int x1 = 10 * c + ((c & 1) ? -5 : 1);
    if (x < x1) return c;
    if (x < x1 + 160) return c + 16;
    return c + 32;
}

SlotTable formatTable() {
    SlotTable t;
    for (int x = 0; x < kWidth; ++x)
        for (int c = 0; c < 16; ++c) t.slot[x][c] = int8_t(formatSlot(x, c));
    return t;
}

Picture convert(const uint8_t* rgb, const SlotTable& table, const Options& opt) {
    Picture pic;
    const Candidates cand = candidates(table);
    const int strength = std::clamp(opt.dither, 0, 100);
    const int64_t calm = int64_t(std::clamp(opt.calm, 0, 1000)) * 4;
    // Erreurs diffusées : ligne courante et suivante, une marge de chaque côté.
    std::vector<Rgb> cur(kWidth + 2, Rgb{{0, 0, 0}}), nxt(kWidth + 2, Rgb{{0, 0, 0}});
    Rgb previous[48], pal[48];
    std::vector<Point> pts;
    for (int y = 0; y < kHeight; ++y) {
        const uint8_t* row = rgb + std::size_t(y) * kWidth * 3;
        pts.clear();
        // Poids de visibilité : une erreur se voit davantage sur un aplat que dans un
        // détail (masquage). Les surfaces calmes reçoivent donc plus de registres.
        for (int x = 0; x < kWidth; ++x) {
            int activity = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const int yy = std::clamp(y + dy, 0, kHeight - 1), xx = std::clamp(x + dx, 0, kWidth - 1);
                    const uint8_t* a = rgb + (std::size_t(yy) * kWidth + xx) * 3;
                    for (int i = 0; i < 3; ++i) activity += std::abs(int(a[i]) - int(row[x * 3 + i]));
                }
            const int weight = 1 + opt.flat * 24 / (100 * (24 + activity / 8));
            Rgb t;
            for (int i = 0; i < 3; ++i) t.v[i] = row[x * 3 + i] * kScale + cur[x + 1].v[i] / 2;
            latticePoints(t, x, weight, pts);
        }
        choosePalette(cand, pts, y ? previous : nullptr, y, opt, pal);
        std::copy(pal, pal + 48, previous);
        for (int s = 0; s < 48; ++s) pic.palette[std::size_t(y) * 48 + s] = toWord(pal[s]);
        // Diffusion de Floyd et Steinberg, serpentine.
        const int d = (y & 1) ? -1 : 1;
        uint16_t* words = &pic.bitmap[std::size_t(y + 1) * 80];
        for (int j = 0; j < kWidth; ++j) {
            const int x = d > 0 ? j : kWidth - 1 - j;
            Rgb v;
            for (int i = 0; i < 3; ++i)
                v.v[i] = std::clamp(row[x * 3 + i] * kScale + cur[x + 1].v[i], -20 * kScale, 275 * kScale);
            const Rgb src{{row[x * 3] * kScale, row[x * 3 + 1] * kScale, row[x * 3 + 2] * kScale}};
            int64_t best = INT64_MAX;
            int bi = 0, bs = 0;
            for (int k = 0; k < cand.count[x]; ++k) {
                const Rgb& q = pal[cand.slot[x][k]];
                const int64_t e = dist(v, q) * 100 + calm * chromaDist(src, q);
                if (e < best) {
                    best = e;
                    bi = cand.index[x][k];
                    bs = cand.slot[x][k];
                }
            }
            for (int p = 0; p < 4; ++p)
                if (bi >> p & 1) words[(x >> 4) * 4 + p] |= uint16_t(0x8000 >> (x & 15));
            for (int i = 0; i < 3; ++i) {
                const int e = (v.v[i] - pal[bs].v[i]) * strength / 100;
                cur[x + 1 + d].v[i] += e * 7 / 16;
                nxt[x + 1 - d].v[i] += e * 3 / 16;
                nxt[x + 1].v[i] += e * 5 / 16;
                nxt[x + 1 + d].v[i] += e / 16;
            }
        }
        cur.swap(nxt);
        std::fill(nxt.begin(), nxt.end(), Rgb{{0, 0, 0}});
    }
    return pic;
}

int pixelIndex(const Picture& pic, int x, int y) {
    const uint16_t* words = &pic.bitmap[std::size_t(y + 1) * 80 + (x >> 4) * 4];
    int c = 0;
    for (int p = 0; p < 4; ++p) c |= (words[p] >> (15 - (x & 15)) & 1) << p;
    return c;
}

void render(const Picture& pic, const SlotTable& table, uint8_t* rgb) {
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x) {
            const int c = pixelIndex(pic, x, y);
            int s = table.slot[x][c];
            if (s < 0) s = formatSlot(x, c);
            const uint16_t w = pic.palette[std::size_t(y) * 48 + s];
            uint8_t* o = rgb + (std::size_t(y) * kWidth + x) * 3;
            o[0] = levelToByte(w >> 8 & 7);
            o[1] = levelToByte(w >> 4 & 7);
            o[2] = levelToByte(w & 7);
        }
}

std::vector<uint8_t> encodeSpu(const Picture& pic) {
    std::vector<uint8_t> out;
    out.reserve(kSpuSize);
    for (uint16_t w : pic.bitmap) {
        out.push_back(uint8_t(w >> 8));
        out.push_back(uint8_t(w));
    }
    for (uint16_t w : pic.palette) {
        out.push_back(uint8_t(w >> 8));
        out.push_back(uint8_t(w));
    }
    return out;
}

bool decodeSpu(const uint8_t* data, std::size_t size, Picture& pic) {
    if (!data || size != kSpuSize) return false;
    for (std::size_t i = 0; i < pic.bitmap.size(); ++i) pic.bitmap[i] = uint16_t(data[2 * i] << 8 | data[2 * i + 1]);
    const uint8_t* p = data + 32000;
    for (std::size_t i = 0; i < pic.palette.size(); ++i) pic.palette[i] = uint16_t(p[2 * i] << 8 | p[2 * i + 1]);
    return true;
}

}  // namespace neost::spectrum512
