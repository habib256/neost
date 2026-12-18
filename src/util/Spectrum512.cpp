// =============================================================================
//  Spectrum512.cpp — conversion RVB → Spectrum 512 (voir Spectrum512.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Spectrum512.hpp"

#include <algorithm>
#include <cstdlib>

namespace neost::spectrum512 {

namespace {

// Couleur en seizièmes d'unité 8 bits : la diffusion d'erreur garde ses fractions.
struct Rgb {
    int v[3];
};

constexpr int kScale = 16;
constexpr uint16_t kSteLowBits = 0x0888;
constexpr std::size_t kWordsPerLine = 80;
constexpr std::size_t kPlaneBytes = kHeight * kWidth / 8;
constexpr std::size_t kSpcHeaderSize = 12;

uint16_t readWord(const uint8_t* p) {
    return uint16_t(p[0] << 8 | p[1]);
}

uint32_t readLong(const uint8_t* p) {
    return uint32_t(readWord(p)) << 16 | readWord(p + 2);
}

void appendWord(std::vector<uint8_t>& out, uint16_t word) {
    out.push_back(uint8_t(word >> 8));
    out.push_back(uint8_t(word));
}

bool isEnhanced(const Picture& pic) {
    // Spectrum 512 Enhanced : « 5BIT » dans la ligne non affichée (Atari Wiki).
    return pic.bitmap[0] == 0x3542 && pic.bitmap[1] == 0x4954;
}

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

inline int quantizeLevel(int v, int maxLevel) {
    const int l = (v * maxLevel + 255 * kScale / 2) / (255 * kScale);
    return std::clamp(l, 0, maxLevel);
}

inline int scaledLevel(int level, int maxLevel) {
    return (maxLevel == 15 ? level * 17 : levelToByte(level)) * kScale;
}

inline Rgb levelColor(const int* level, int maxLevel) {
    return Rgb{{scaledLevel(level[0], maxLevel), scaledLevel(level[1], maxLevel),
                scaledLevel(level[2], maxLevel)}};
}

inline Rgb quantize(const Rgb& c, int maxLevel) {
    const int level[3] = {quantizeLevel(c.v[0], maxLevel), quantizeLevel(c.v[1], maxLevel),
                          quantizeLevel(c.v[2], maxLevel)};
    return levelColor(level, maxLevel);
}

// [B] Atari STe Hardware Specification, « Colour palette » : le poids faible
// ajouté sur STE occupe le bit 3 de chaque quartet (ordre 0, 3, 2, 1).
inline int packLevel(int level, int maxLevel) {
    return maxLevel == 15 ? (level >> 1) | ((level & 1) << 3) : level;
}

inline int unpackSteLevel(int nibble) {
    return ((nibble & 7) << 1) | ((nibble >> 3) & 1);
}

inline uint16_t toWord(const Rgb& c, int maxLevel) {
    uint16_t word = 0;
    for (int v : c.v)
        word = uint16_t((word << 4) | packLevel(quantizeLevel(v, maxLevel), maxLevel));
    return word;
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
// sommets du tétraèdre de la grille ST ou STE qui contient sa couleur, avec
// leurs poids barycentriques. La diffusion d'erreur mélange exactement ces sommets :
// une palette qui les contient rend l'aplat sans bruit coloré ni rayure, même
// quand la teinte tombe entre deux niveaux.
struct Point {
    int x;
    int weight;
    Rgb color;
};

void latticePoints(const Rgb& t, int x, int weight, int maxLevel, std::vector<Point>& out) {
    int base[3], frac[3];
    for (int i = 0; i < 3; ++i) {
        const int v = std::clamp(t.v[i], 0, 255 * kScale);
        int b = std::min(maxLevel - 1, v * maxLevel / (255 * kScale));
        while (b < maxLevel - 1 && scaledLevel(b + 1, maxLevel) <= v) ++b;
        while (b > 0 && scaledLevel(b, maxLevel) > v) --b;
        const int lo = scaledLevel(b, maxLevel), hi = scaledLevel(b + 1, maxLevel);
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
        if (w >= 16) out.push_back(Point{x, weight * w, levelColor(level, maxLevel)});
        if (k < 3) level[order[k]] = std::min(maxLevel, level[order[k]] + 1);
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

// Chaque registre possède sa propre fenêtre horizontale. Essayer de le réaffecter
// en mesurant ce que perdraient les pixels qui s'en servent, et ce que gagneraient
// tous les autres pixels de cette fenêtre. Les autres registres ne changent pas.
void refineRegisters(const Candidates& cand, const Rgb* target, int maxLevel, Rgb* pal) {
    struct Choice { int slot; int64_t first, second; };
    Choice choice[kWidth];
    auto update = [&](int x) {
        Choice& c = choice[x];
        c = {-1, INT64_MAX, INT64_MAX};
        for (int i = 0; i < cand.count[x]; ++i) {
            const int s = cand.slot[x][i];
            const auto e = dist(target[x], pal[s]);
            if (e < c.first) c = {s, e, c.first};
            else if (e < c.second) c.second = e;
        }
    };
    Rgb nearest[kWidth];
    for (int x = 0; x < kWidth; ++x) {
        nearest[x] = quantize(target[x], maxLevel);
        update(x);
    }
    for (int pass = 0; pass < 3; ++pass) {
        bool changed = false;
        for (int j = 0; j < 48; ++j) {
            const int s = pass % 2 ? 47 - j : j;
            if (fixedSlot(s) || cand.window[s].empty()) continue;
            const auto& window = cand.window[s];
            Rgb best = pal[s];
            int64_t bestGain = 0;
            auto tryColor = [&](const Rgb& col) {
                int64_t gain = 0;
                for (int x : window) {
                    const auto& c = choice[x];
                    gain += c.first - std::min(dist(target[x], col), c.slot == s ? c.second : c.first);
                }
                if (gain > bestGain) { best = col; bestGain = gain; }
            };
            for (int x : window)
                if (dist(target[x], nearest[x]) < choice[x].first) tryColor(nearest[x]);
            if (bestGain > 0) {
                pal[s] = best;
                for (int x : window) update(x);
                changed = true;
            }
        }
        if (!changed) break;
    }
}

// À palettes fixes, corriger la trame selon l'écart au pixel et l'écart moyen
// local. Combiner les filtres [1 2 1] et [1 1 1] évite de favoriser les motifs
// alternés invisibles au premier filtre. Leurs autocorrélations sur chaque axe
// donnent les deux noyaux ci-dessous, de poids central total 6² + 3² en 2D.
void refineIndices(const uint8_t* src, const Candidates& cand, const SlotTable& table,
                   int maxLevel, int strength, Picture& pic) {
    constexpr int kernel[] = {1, 4, 6, 4, 1};
    constexpr int box[] = {1, 2, 3, 2, 1};
    constexpr int size = kWidth * kHeight;
    std::vector<Rgb> residual(size), colors(48 * kHeight);
    for (int i = 0; i < kHeight * 48; ++i) {
        for (int c = 0; c < 3; ++c) {
            const int v = pic.palette[i] >> (8 - 4 * c);
            const int level = maxLevel == 15 ? unpackSteLevel(v) : (v & 7);
            colors[i].v[c] = scaledLevel(level, maxLevel) / kScale;
        }
    }
    for (int i = 0; i < size; ++i) {
        const int x = i % kWidth, y = i / kWidth;
        if (!cand.count[x]) continue;
        const int s = table.slot[x][pixelIndex(pic, x, y)];
        for (int c = 0; c < 3; ++c)
            residual[i].v[c] = colors[y * 48 + s].v[c] - src[3 * i + c];
    }
    // Garder un poids individuel même à 100 % pour préserver les contours.
    const int pointWeight = (105 - strength) * 168;
    for (int pass = 0; pass < 3; ++pass) {
        for (int j = 0; j < size; ++j) {
            const int i = pass % 2 ? size - 1 - j : j;
            const int x = i % kWidth, y = i / kWidth;
            if (cand.count[x] < 2) continue;
            Rgb sum{};
            for (int dy = -2; dy <= 2; ++dy) {
                for (int dx = -2; dx <= 2; ++dx) {
                    if (x + dx < 0 || x + dx >= kWidth || y + dy < 0 || y + dy >= kHeight) continue;
                    const auto& e = residual[i + dx + dy * kWidth];
                    const int weight = kernel[dx + 2] * kernel[dy + 2] + box[dx + 2] * box[dy + 2];
                    for (int c = 0; c < 3; ++c) sum.v[c] += weight * e.v[c];
                }
            }
            int64_t best = 0;
            int choice = -1;
            for (int k = 0; k < cand.count[x]; ++k) {
                const auto& col = colors[48 * y + cand.slot[x][k]];
                int64_t cost = 0;
                for (int c = 0; c < 3; ++c) {
                    const int e = residual[i].v[c];
                    const int delta = col.v[c] - src[3 * i + c] - e;
                    cost += kWeight[c] * delta * (pointWeight * (2 * e + delta)
                            + strength * (2 * sum.v[c] + 45 * delta));
                }
                if (cost < best) { best = cost; choice = k; }
            }
            if (choice < 0) continue;
            const auto& col = colors[48 * y + cand.slot[x][choice]];
            for (int c = 0; c < 3; ++c) residual[i].v[c] = col.v[c] - src[3 * i + c];
            auto* group = &pic.bitmap[(y + 1) * kWordsPerLine + 4 * (x / 16)];
            const int mask = 0x8000 >> (x & 15);
            for (int p = 0; p < 4; ++p)
                group[p] = uint16_t((group[p] & ~mask) | ((cand.index[x][choice] >> p & 1) ? mask : 0));
        }
    }
}

// Palette d'une ligne : plusieurs départs de k-moyennes, arrondi à la grille
// dans les dernières itérations, puis retour aux couleurs de la ligne précédente
// quand elles coûtent presque autant (pas de rayure ni de saut de palette).
void choosePalette(const Candidates& cand, const std::vector<Point>& pts, const Rgb* previous, int line,
                   const Options& opt, int maxLevel, Rgb* out) {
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
                for (int s = 0; s < 48; ++s) q[s] = quantize(p[s], maxLevel);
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
                if (fixedSlot(s) || toWord(best[s], maxLevel) == toWord(previous[s], maxLevel)) continue;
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
                    if (fixedSlot(s) || !n[s] || toWord(best[s], maxLevel) == toWord(previous[s], maxLevel)) continue;
                    Rgb m;
                    for (int c = 0; c < 3; ++c) m.v[c] = int(sum[s][c] / n[s]);
                    trial[s] = quantize(m, maxLevel);
                    // Ne pas compter un faux changement.
                    if (toWord(trial[s], maxLevel) == toWord(previous[s], maxLevel)) trial[s] = best[s];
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
    const int maxLevel = opt.ste ? 15 : 7;
    const int strength = std::clamp(opt.dither, 0, 100);
    const int64_t calm = int64_t(std::clamp(opt.calm, 0, 1000)) * 4;
    // Erreurs diffusées : ligne courante et suivante, une marge de chaque côté.
    std::vector<Rgb> cur(kWidth + 2, Rgb{{0, 0, 0}}), nxt(kWidth + 2, Rgb{{0, 0, 0}});
    Rgb previous[48], pal[48];
    std::vector<Point> pts;
    for (int y = 0; y < kHeight; ++y) {
        const uint8_t* row = rgb + std::size_t(y) * kWidth * 3;
        Rgb target[kWidth];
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
            target[x] = t;
            latticePoints(t, x, weight, maxLevel, pts);
        }
        choosePalette(cand, pts, y ? previous : nullptr, y, opt, maxLevel, pal);
        if (opt.optimize) refineRegisters(cand, target, maxLevel, pal);
        std::copy(pal, pal + 48, previous);
        for (int s = 0; s < 48; ++s) pic.palette[std::size_t(y) * 48 + s] = toWord(pal[s], maxLevel);
        // Diffusion de Floyd et Steinberg, serpentine.
        const int d = (y & 1) ? -1 : 1;
        uint16_t* words = &pic.bitmap[std::size_t(y + 1) * kWordsPerLine];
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
    if (opt.optimize && strength > 0) refineIndices(rgb, cand, table, maxLevel, strength, pic);
    return pic;
}

int pixelIndex(const Picture& pic, int x, int y) {
    const uint16_t* words = &pic.bitmap[std::size_t(y + 1) * kWordsPerLine + (x >> 4) * 4];
    int c = 0;
    for (int p = 0; p < 4; ++p) c |= (words[p] >> (15 - (x & 15)) & 1) << p;
    return c;
}

bool isSte(const Picture& pic) {
    return std::any_of(pic.palette.begin(), pic.palette.end(),
                       [](uint16_t w) { return (w & kSteLowBits) != 0; });
}

void render(const Picture& pic, const SlotTable& table, uint8_t* rgb) {
    const bool enhanced = isEnhanced(pic);
    const bool ste = enhanced || isSte(pic);
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x) {
            const int c = pixelIndex(pic, x, y);
            int s = table.slot[x][c];
            if (s < 0 || s >= 48) s = formatSlot(x, c);
            const uint16_t w = pic.palette[std::size_t(y) * 48 + s];
            uint8_t* o = rgb + (std::size_t(y) * kWidth + x) * 3;
            for (int ch = 0; ch < 3; ++ch) {
                const int nibble = w >> (8 - 4 * ch);
                if (enhanced) {
                    const int level = (unpackSteLevel(nibble) << 1) | ((w >> (15 - ch)) & 1);
                    o[ch] = uint8_t((level * 255 + 15) / 31);
                } else {
                    o[ch] = ste ? uint8_t(unpackSteLevel(nibble) * 17) : levelToByte(nibble & 7);
                }
            }
        }
}

std::vector<uint8_t> encodeSpu(const Picture& pic) {
    std::vector<uint8_t> out;
    out.reserve(kSpuSize);
    for (uint16_t w : pic.bitmap) appendWord(out, w);
    for (uint16_t w : pic.palette) appendWord(out, w);
    return out;
}

bool decodeSpu(const uint8_t* data, std::size_t size, Picture& pic) {
    if (!data || size != kSpuSize) return false;
    for (auto& w : pic.bitmap) {
        w = readWord(data);
        data += 2;
    }
    for (auto& w : pic.palette) {
        w = readWord(data);
        data += 2;
    }
    return true;
}

namespace {

using PlaneBytes = std::array<uint8_t, 4 * kPlaneBytes>;

// SPC : paquets de 1 à 128 octets littéraux ou de 3 à 130 octets répétés.
// David Baggett, ST Picture Formats, section Spectrum 512 (Compressed).
void compressPlanes(const PlaneBytes& planes, std::vector<uint8_t>& out) {
    const auto startsRun = [&](std::size_t i) {
        return i + 2 < planes.size() && planes[i] == planes[i + 1] && planes[i] == planes[i + 2];
    };
    std::size_t i = 0;
    while (i < planes.size()) {
        const std::size_t start = i;
        if (startsRun(i)) {
            i += 3;
            while (i < planes.size() && i - start < 130 && planes[i] == planes[start]) ++i;
            out.push_back(uint8_t(258 - (i - start)));
            out.push_back(planes[start]);
        } else {
            ++i;
            while (i < planes.size() && i - start < 128 && !startsRun(i)) ++i;
            out.push_back(uint8_t(i - start - 1));
            out.insert(out.end(), planes.data() + start, planes.data() + i);
        }
    }
}

bool expandPlanes(const uint8_t* p, const uint8_t* end, PlaneBytes& planes) {
    std::size_t i = 0;
    while (i < planes.size()) {
        if (p == end) return false;
        const unsigned control = *p++;
        const bool repeat = control >= 128;
        const std::size_t count = repeat ? 258 - control : control + 1;
        if (count > planes.size() - i || end - p < (repeat ? 1 : std::ptrdiff_t(count))) return false;
        if (repeat) {
            std::fill_n(planes.data() + i, count, *p++);
        } else {
            std::copy_n(p, count, planes.data() + i);
            p += count;
        }
        i += count;
    }
    // Les fichiers Spectrum d'époque alignent la palette sur un mot.
    return p == end || (end - p == 1 && *p == 0);
}

}  // namespace

std::vector<uint8_t> encodeSpc(const Picture& pic) {
    if (isEnhanced(pic)) return {};
    for (std::size_t i = 0; i < pic.palette.size(); i += 16) {
        if (pic.palette[i] || pic.palette[i + 15]) return {};
    }

    PlaneBytes planes;
    std::size_t pos = 0;
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t i = kWordsPerLine + plane; i < pic.bitmap.size(); i += 4) {
            const uint16_t w = pic.bitmap[i];
            planes[pos++] = uint8_t(w >> 8);
            planes[pos++] = uint8_t(w);
        }

    std::vector<uint8_t> out(kSpcHeaderSize, 0);
    out[0] = 'S';
    out[1] = 'P';
    compressPlanes(planes, out);
    if (out.size() % 2) out.push_back(0);
    const std::size_t paletteStart = out.size();

    for (std::size_t i = 0; i < pic.palette.size(); i += 16) {
        uint16_t mask = 0;
        const std::size_t maskPos = out.size();
        appendWord(out, 0);
        for (int c = 1; c < 15; ++c) {
            const uint16_t w = pic.palette[i + c];
            if (w == 0) continue;
            mask |= uint16_t(1u << c);
            appendWord(out, w);
        }
        out[maskPos] = uint8_t(mask >> 8);
        out[maskPos + 1] = uint8_t(mask);
    }

    const uint32_t bitmapSize = uint32_t(paletteStart - kSpcHeaderSize);
    const uint32_t paletteSize = uint32_t(out.size() - paletteStart);
    for (int i = 0; i < 4; ++i) {
        const int shift = 24 - 8 * i;
        out[4 + i] = uint8_t(bitmapSize >> shift);
        out[8 + i] = uint8_t(paletteSize >> shift);
    }
    return out;
}

bool decodeSpc(const uint8_t* data, std::size_t size, Picture& pic) {
    if (!data || size < kSpcHeaderSize || readLong(data) != 0x53500000) return false;
    const std::size_t bitmapSize = readLong(data + 4);
    const std::size_t paletteSize = readLong(data + 8);
    if (bitmapSize > size - kSpcHeaderSize || paletteSize != size - kSpcHeaderSize - bitmapSize) return false;
    const uint8_t* p = data + kSpcHeaderSize + bitmapSize;
    const uint8_t* end = p + paletteSize;

    PlaneBytes planes;
    if (!expandPlanes(data + kSpcHeaderSize, p, planes)) return false;
    Picture decoded;
    std::size_t pos = 0;
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t i = kWordsPerLine + plane; i < decoded.bitmap.size(); i += 4) {
            decoded.bitmap[i] = readWord(planes.data() + pos);
            pos += 2;
        }

    for (std::size_t i = 0; i < decoded.palette.size(); i += 16) {
        if (end - p < 2) return false;
        const uint16_t mask = readWord(p);
        p += 2;
        // ST NEWS signale des masques portant le bit 15 sans mot associé.
        for (int c = 0; c < 15; ++c) {
            if (!(mask & (1u << c))) continue;
            if (end - p < 2) return false;
            decoded.palette[i + c] = readWord(p);
            p += 2;
        }
    }
    if (p != end) return false;
    pic = decoded;
    return true;
}

}  // namespace neost::spectrum512
