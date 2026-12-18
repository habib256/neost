// =============================================================================
//  HeatMapView.cpp — Dessin de la carte de chaleur (cf. HeatMapView.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/HeatMapView.hpp"
#include "core/Bus.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace neost::heatview {

namespace {

constexpr uint32_t kCellsPerPage = HeatMap::kCellsPerPage;

// Cellules d'une étendue en octets (une cellule entamée compte).
uint32_t cellsOf(uint32_t bytes) {
    return uint32_t((uint64_t(bytes) + HeatMap::kCellMask) >> HeatMap::kCellShift);
}

uint32_t rowsOf(uint32_t cells, int rowCells) {
    return uint32_t((uint64_t(cells) + uint64_t(rowCells) - 1) / uint64_t(rowCells));
}

// log2(x) en Q8, x ≥ 1 : position du bit de poids fort plus la mantisse linéaire
// (approximation de Mitchell). Monotone, exacte aux puissances de deux.
uint32_t log2q8(uint64_t x) {
    const int msb = 63 - __builtin_clzll(x);
    const uint64_t rest = x - (uint64_t(1) << msb);
    const uint64_t frac = msb >= 8 ? rest >> (msb - 8) : rest << (8 - msb);
    return uint32_t(msb) * 256u + uint32_t(frac);
}

// Poids Q8 d'une fenêtre [lo, lo + width) sur des cases entières [first, last] :
// recouvrement / largeur, arrondis puis corrigés pour sommer EXACTEMENT 256 —
// une entrée uniforme ressort alors uniforme, sans biais de quantification.
using Tap = ComposeTap;
void windowTaps(double lo, double width, std::vector<Tap>& taps) {
    const int64_t first = int64_t(std::floor(lo));
    const int64_t last  = int64_t(std::ceil(lo + width)) - 1;
    const std::size_t start = taps.size();
    int64_t sum = 0;
    std::size_t big = start;                     // la prise la plus lourde absorbe l'écart
    for (int64_t c = first; c <= last; ++c) {
        const double ov = std::min(lo + width, double(c + 1)) - std::max(lo, double(c));
        if (ov <= 0) continue;
        const uint32_t w = uint32_t(std::lround(256.0 * ov / width));
        taps.push_back({c, w});
        sum += w;
        if (taps.size() - 1 == start || w > taps[big].w) big = taps.size() - 1;
    }
    if (taps.size() > start) {
        const int64_t fixed = int64_t(taps[big].w) + (256 - sum);
        taps[big].w = uint32_t(std::max<int64_t>(0, fixed));
    }
}

// Largeur de la boîte du fond pour une empreinte de `cells` cellules par pixel :
// la puissance de deux qui la couvre, au moins 2 (cf. composeColumn).
double boxWidth(double cells) {
    double w = 2.0;
    while (w < cells - 1e-9) w *= 2.0;
    return w;
}

// Max élément par élément de `n` entiers (vectorisé par le compilateur).
inline void maxInto(uint32_t* __restrict acc, const uint32_t* __restrict src, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) acc[i] = acc[i] > src[i] ? acc[i] : src[i];
}

}  // namespace

// =============================================================================
//  Mémoire décrite
// =============================================================================
MemoryMap describeBus(const Bus& bus) {
    MemoryMap m;
    auto clampTo = [](std::size_t n, Region r) {
        return uint32_t(std::min<std::size_t>(n, HeatMap::regionLimit(r)));
    };
    RegionSpan& st = m[Region::StRam];
    st.bytes = clampTo(bus.ram.size(), Region::StRam);
    st.base = stmap::RAM_BASE;
    st.data = bus.ram.data();
    st.dataBytes = st.bytes;
    if (bus.wide32() && !bus.ttRam.empty()) {
        RegionSpan& tt = m[Region::TtRam];
        tt.bytes = clampTo(bus.ttRam.size(), Region::TtRam);
        tt.base = Bus::kTtRamBase;
        tt.data = bus.ttRam.data();
        tt.dataBytes = tt.bytes;
    }
    // ROM : le fichier TOS chargé. La fenêtre décodée (Bus::romWindowSize) est plus
    // large ; une lecture au-delà du fichier, enregistrée par la carte, n'a pas de
    // colonne ici — choix d'affichage, la colonne resterait vide aux 3/4 sur STE.
    RegionSpan& rom = m[Region::Rom];
    rom.bytes = clampTo(bus.rom.size(), Region::Rom);
    rom.base = bus.romBase;
    rom.data = bus.rom.data();
    rom.dataBytes = rom.bytes;
    // Port cartouche : les 128 Ko décodés, avec ou sans cartouche (le TOS y lit le
    // mot magique à chaque démarrage). Adresses de stmap ; la fenêtre relogée du
    // registre « gamecart » STE ($D80000) est notée aux mêmes décalages et affichée
    // à ses propres adresses ; $FA0000 n'y est plus montré (bus error, cf.
    // Bus::cartPortSelect).
    RegionSpan& cart = m[Region::Cart];
    cart.bytes = stmap::CART_END - stmap::CART_BASE;
    cart.base = stmap::CART_BASE;
    if (bus.steCartRelocated()) {
        // Bit « gamecart » ($FF9000) : /ROM4 en $D80000-$DBFFFF, /ROM3 en
        // $DC0000-$DFFFFF, 64 Ko répétés dans chaque fenêtre de 256 Ko — le
        // décalage que Bus::heatLocate note (bit 16 = /ROM3, puis A15-A0).
        // [B] netlist Atari du 4081 (archive ASIC de C. Zietz, 4081P10, bascule
        //     GAMECART ; page 2, sélections IROM3/IROM4), telle que Bus.hpp
        //     (gameCart, cartPortSelect) la cite.
        cart.base = 0xD80000u;
        cart.half = 0x10000u;
        cart.base2 = 0xDC0000u;
        cart.window = 0x40000u;
    }
    cart.data = bus.cart.empty() ? nullptr : bus.cart.data();
    cart.dataBytes = uint32_t(std::min<std::size_t>(bus.cart.size(), cart.bytes));
    // E/S : $FF8000-$FFFFFF, sans valeur (un registre ne se lit pas sans effet).
    RegionSpan& io = m[Region::Io];
    io.bytes = HeatMap::regionLimit(Region::Io);
    io.base = stmap::MMIO_BASE;
    if (bus.falconIdeSelect(0xF00000u)) {
        m[Region::Ide].base = 0xF00000u;
        m[Region::Ide].bytes = HeatMap::regionLimit(Region::Ide);
    }
    m.falconFastRam = bus.falconFastRam();
    m.addressDigits = bus.addressMask() > 0xFFFFFFu ? 8 : 6;
    return m;
}

// =============================================================================
//  Options
// =============================================================================
int normalizeRowCells(int cells) {
    if (cells == kScreenRowCells) return cells;
    cells = std::clamp(cells, kMinRowCells, kMaxRowCells);
    int p = kMinRowCells;
    while (p * 2 <= cells) p *= 2;
    return (p < kMaxRowCells && cells - p > 2 * p - cells) ? 2 * p : p;
}

std::string optionsText(const Options& o) {
    std::string t;
    auto put = [&](const char* k, const std::string& v) {
        if (!t.empty()) t += ' ';
        t += k;
        t += '=';
        t += v;
    };
    auto flag = [](bool b) { return std::string(b ? "1" : "0"); };
    put("mode", o.cumulative ? "cumulative" : "recent");
    put("fade", std::to_string(o.fadeFrames));
    put("trail", flag(o.trail));
    std::string show;
    for (int k = 0; k < kKinds; ++k) show += shows(o.show, k) ? '1' : '0';
    put("show", show);
    put("row", std::to_string(o.rowCells));
    put("bottomup", flag(o.bottomUp));
    put("fill", flag(o.fill));
    put("glow", flag(o.glow));
    put("stram", std::to_string(o.stRamBanks));
    put("ttram", flag(o.showTtRam));
    put("rom", flag(o.showRom));
    put("cartio", flag(o.showCartIo));
    put("regions", flag(o.regions));
    put("video", flag(o.video));
    put("symbols", flag(o.symbols));
    put("inspector", flag(o.inspector));
    put("minimap", flag(o.minimap));
    return t;
}

bool optionsWordsValid(std::string_view text) {
    bool any = false;
    auto digits = [](std::string_view v) {
        if (v.empty() || v.size() > 9) return false;
        for (char ch : v) if (ch < '0' || ch > '9') return false;
        return true;
    };
    while (!text.empty()) {
        const std::size_t sp = text.find_first_of(" \t");
        const std::string_view word = text.substr(0, sp);
        text = sp == std::string_view::npos ? std::string_view{} : text.substr(sp + 1);
        if (word.empty()) continue;
        const std::size_t eq = word.find('=');
        if (eq == std::string_view::npos) return false;
        const std::string_view k = word.substr(0, eq), v = word.substr(eq + 1);
        if (k == "mode") { if (v != "recent" && v != "cumulative") return false; }
        else if (k == "fade") { if (!digits(v)) return false; }
        else if (k == "row" || k == "stram") { if (!digits(v)) return false; }
        else if (k == "show") {
            if (v.size() != std::size_t(kKinds)) return false;
            for (char ch : v) if (ch != '0' && ch != '1') return false;
        }
        else if (k == "trail" || k == "bottomup" || k == "fill" || k == "glow" || k == "ttram" || k == "rom" ||
                 k == "cartio" || k == "regions" || k == "video" || k == "symbols" || k == "inspector" ||
                 k == "minimap") { if (v != "0" && v != "1") return false; }
        else return false;
        any = true;
    }
    return any;
}

Options parseOptions(std::string_view text) {
    Options o;
    auto number = [](std::string_view v, int lo, int hi, int& out) {
        if (v.empty() || v.size() > 9) return;
        int n = 0;
        for (char ch : v) {
            if (ch < '0' || ch > '9') return;
            n = n * 10 + (ch - '0');
        }
        out = std::clamp(n, lo, hi);
    };
    auto flag = [](std::string_view value, bool& out) {
        if (value == "0" || value == "1") out = value == "1";
    };
    while (!text.empty()) {
        const std::size_t sp = text.find_first_of(" \t");
        const std::string_view word = text.substr(0, sp);
        text = sp == std::string_view::npos ? std::string_view{} : text.substr(sp + 1);
        const std::size_t eq = word.find('=');
        if (eq == std::string_view::npos) continue;
        const std::string_view k = word.substr(0, eq), v = word.substr(eq + 1);
        if (k == "mode") {
            if (v == "recent" || v == "cumulative") o.cumulative = v == "cumulative";
        }
        else if (k == "fade") number(v, 1, 1500, o.fadeFrames);
        else if (k == "trail") flag(v, o.trail);
        else if (k == "show" && v.size() == std::size_t(kKinds) && v.find_first_not_of("01") == std::string_view::npos) {
            uint8_t m = 0;
            for (int i = 0; i < kKinds; ++i) m |= uint8_t((v[std::size_t(i)] == '1') << i);
            o.show = m;
        }
        else if (k == "row") { int r = o.rowCells; number(v, 0, 1 << 20, r); o.rowCells = normalizeRowCells(r); }
        else if (k == "bottomup") flag(v, o.bottomUp);
        else if (k == "fill") flag(v, o.fill);
        else if (k == "glow") flag(v, o.glow);
        else if (k == "stram") { int mask = o.stRamBanks; number(v, 0, 0xFFFF, mask); o.stRamBanks = uint16_t(mask); }
        else if (k == "ttram") flag(v, o.showTtRam);
        else if (k == "rom") flag(v, o.showRom);
        else if (k == "cartio") flag(v, o.showCartIo);
        else if (k == "regions") flag(v, o.regions);
        else if (k == "video") flag(v, o.video);
        else if (k == "symbols") flag(v, o.symbols);
        else if (k == "inspector") flag(v, o.inspector);
        else if (k == "minimap") flag(v, o.minimap);
    }
    return o;
}

// =============================================================================
//  Niveaux
// =============================================================================
uint32_t horizonStamps(int fadeFrames, int64_t frameCycles) {
    fadeFrames = std::clamp(fadeFrames, 1, 1500);
    if (frameCycles <= 0) frameCycles = 313 * 512;
    // Une trame réelle fait au plus ~160 000 cycles du bus : 1 << 20 borne la table des
    // niveaux (1 500 trames × 2 048 dates ≈ 3 Mo) contre une valeur aberrante, et le
    // résultat tient dans 32 bits AVANT la conversion (au moins 1).
    frameCycles = std::min<int64_t>(frameCycles, int64_t(1) << 20);
    const uint64_t cycles = uint64_t(fadeFrames) * uint64_t(frameCycles);
    const uint64_t unit = uint64_t(1) << HeatMap::kClockShift;
    return uint32_t(std::clamp<uint64_t>((cycles + unit - 1) / unit, 1, 0xFFFFFFFFu));
}

bool LevelTable::configure(int fadeFrames, int64_t frameCycles, bool trail) {
    if (fadeFrames == fade_ && frameCycles == frameCycles_ && trail == trail_ && !table_.empty())
        return false;
    fade_ = fadeFrames;
    frameCycles_ = frameCycles;
    trail_ = trail;
    horizon_ = horizonStamps(fadeFrames, frameCycles);
    table_.resize(horizon_);
    // Fondu linéaire de 255 (âge 0) vers le plancher kFloor (âge horizon − 1) :
    // niveau = kFloor + (255 − kFloor) × (h − âge) / h, arrondi.
    const uint64_t h = horizon_;
    for (uint64_t age = 0; age < h; ++age)
        table_[std::size_t(age)] = uint8_t(kFloor + ((255u - kFloor) * (h - age) + h / 2) / h);
    ++rebuilds_;
    return true;
}

uint8_t cumulativeLevel(uint32_t count, uint32_t maxCount) {
    if (!count || !maxCount) return 0;
    if (count >= maxCount) return 255;
    const uint32_t l = log2q8(uint64_t(count) + 1), lm = log2q8(uint64_t(maxCount) + 1);
    return uint8_t(kCumFloor + uint64_t(255u - kCumFloor) * l / lm);
}

uint32_t regionMaxCount(const HeatMap& heat, Region r, uint8_t show) {
    uint32_t most = 0;
    for (std::size_t pi = 0; pi < heat.pageSlots(r); ++pi) {
        const HeatMap::Page* p = heat.page(r, pi);
        if (!p || !p->detail) continue;
        for (int k = 0; k < kKinds; ++k) {
            if (!shows(show, k) || !p->last[k]) continue;
            const uint32_t* c = p->detail->count[k];
            for (uint32_t i = 0; i < kCellsPerPage; ++i) most = std::max(most, c[i]);
        }
    }
    return most;
}

// =============================================================================
//  Couleur
// =============================================================================
uint8_t wordLuma(uint16_t word) {
    return word ? uint8_t(24u + 3u * unsigned(__builtin_popcount(word))) : uint8_t(0);
}

namespace {
// Luminance de `n` mots consécutifs (octets bruts, gros-boutistes — l'ordre des
// octets ne change pas le nombre de bits). Quatre mots à la fois, sans branche :
// popcount SWAR par voie de 16 bits, puis table des 17 luminances. Les octets
// sont assemblés explicitement (indépendant de l'hôte ; une seule lecture sur un
// hôte petit-boutiste).
void lumaRun(const uint8_t* src, std::size_t n, uint8_t* out) {
    static const struct Table {
        uint8_t v[17];
        Table() { for (unsigned b = 0; b < 17; ++b) v[b] = b ? uint8_t(24u + 3u * b) : uint8_t(0); }
    } lut;
    std::size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        const uint8_t* b = src + 2 * i;
        uint64_t v = 0;
        for (int k = 0; k < 8; ++k) v |= uint64_t(b[k]) << (8 * k);
        v = v - ((v >> 1) & 0x5555555555555555ull);
        v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
        v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0Full;
        v = (v + (v >> 8)) & 0x001F001F001F001Full;
        out[i]     = lut.v[v & 0x1F];
        out[i + 1] = lut.v[(v >> 16) & 0x1F];
        out[i + 2] = lut.v[(v >> 32) & 0x1F];
        out[i + 3] = lut.v[(v >> 48) & 0x1F];
    }
    for (; i < n; ++i) out[i] = wordLuma(uint16_t((src[2 * i] << 8) | src[2 * i + 1]));
}
}  // namespace

Rgb kindColor(int kind) {
    // Teintes proches des primaires pour que l'addition reste lisible : lecture +
    // écriture = magenta, écriture + exécution = jaune, lecture + exécution = cyan.
    switch (kind) {
        case HeatMap::Write:  return {255, 16, 16};
        case HeatMap::Read:   return {24, 64, 255};
        case HeatMap::Exec:   return {16, 224, 64};
        case HeatMap::Master: return {255, 168, 0};
    }
    return {255, 255, 255};
}

const char* kindName(int kind) {
    switch (kind) {
        case HeatMap::Read:   return "read";
        case HeatMap::Write:  return "written";
        case HeatMap::Exec:   return "executed";
        case HeatMap::Master: return "bus master";
    }
    return "?";
}

namespace {
// Tables de la palette. Les trois canaux sont rangés dans un mot de 64 bits
// (bleu 0-15, vert 16-31, rouge 32-47) : additionner le fond et quatre types
// tient en cinq additions, sans débordement d'un champ sur l'autre (5 × 255).
struct Palette {
    uint64_t bg[256];
    uint64_t kind[kKinds][256];
    uint32_t bgOnly[256];    // couleur finale d'un texel sans chaleur
    uint16_t flash[256];     // ×1/256 vers le blanc
    static uint64_t pack(unsigned r, unsigned g, unsigned b) {
        return (uint64_t(r) << 32) | (uint64_t(g) << 16) | uint64_t(b);
    }
    Palette() {
        for (unsigned v = 0; v < 256; ++v) {
            // Fond sombre, légèrement froid (le bleu monte plus vite).
            const unsigned r = 9 + v * 55 / 100, g = 10 + v * 58 / 100, b = 13 + v * 70 / 100;
            bg[v] = pack(r, g, b);
            bgOnly[v] = 0xFF000000u | (std::min(r, 255u) << 16) | (std::min(g, 255u) << 8) | std::min(b, 255u);
            // Éclat : 0 jusqu'à 232, puis jusqu'à 82/256 (≈ 0,32) à 255.
            flash[v] = uint16_t(v > 232 ? (82 * (v - 232) + 11) / 23 : 0);
        }
        for (int k = 0; k < kKinds; ++k) {
            const Rgb c = kindColor(k);
            for (unsigned l = 0; l < 256; ++l)
                kind[k][l] = pack(c.r * l / 255, c.g * l / 255, c.b * l / 255);
        }
    }
};
const Palette& palette() {
    static const Palette p;
    return p;
}
}  // namespace

uint32_t composeColor(const HeatCell& c, bool recent) {
    if (c.flags & kVoid) return 0;
    const Palette& t = palette();
    const unsigned top = std::max(std::max(c.k[0], c.k[1]), std::max(c.k[2], c.k[3]));
    if (!top) return t.bgOnly[c.bg];
    const uint64_t s = t.bg[c.bg] + t.kind[0][c.k[0]] + t.kind[1][c.k[1]]
                     + t.kind[2][c.k[2]] + t.kind[3][c.k[3]];
    unsigned r = std::min(unsigned(s >> 32) & 0xFFFFu, 255u);
    unsigned g = std::min(unsigned(s >> 16) & 0xFFFFu, 255u);
    unsigned b = std::min(unsigned(s) & 0xFFFFu, 255u);
    if (recent && top > 232) {
        const unsigned f = t.flash[top];
        r += ((255u - r) * f + 128u) >> 8;
        g += ((255u - g) * f + 128u) >> 8;
        b += ((255u - b) * f + 128u) >> 8;
    }
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

uint32_t glowColor(const HeatCell& c) {
    if (c.flags & kVoid) return 0;
    unsigned r = 0, g = 0, b = 0, a = 0;
    for (int k = 0; k < kKinds; ++k) {
        const unsigned l = c.k[k];
        if (l <= 200) continue;
        const unsigned f = (l - 200u) * 255u / 55u;        // 0..255
        const Rgb kc = kindColor(k);
        r += kc.r * f / 255u;
        g += kc.g * f / 255u;
        b += kc.b * f / 255u;
        a = std::max(a, f);
    }
    if (!a) return 0;
    return (a << 24) | (std::min(r, 255u) << 16) | (std::min(g, 255u) << 8) | std::min(b, 255u);
}

void glowImage(const HeatCell* cells, int w, int h, std::vector<uint32_t>& out, int& gw, int& gh) {
    gw = std::max(1, (w + 3) / 4);
    gh = std::max(1, (h + 3) / 4);
    const int ow = gw + 2, oh = gh + 2;
    out.assign(std::size_t(ow) * std::size_t(oh), 0u);
    if (w <= 0 || h <= 0 || !cells) return;
    for (int j = 0; j < gh; ++j) {
        const int r0 = j * h / gh, r1 = std::max(r0 + 1, (j + 1) * h / gh);
        for (int i = 0; i < gw; ++i) {
            const int c0 = i * w / gw, c1 = std::max(c0 + 1, (i + 1) * w / gw);
            HeatCell m;
            bool any = false;
            for (int y = r0; y < r1; ++y)
                for (int x = c0; x < c1; ++x) {
                    const HeatCell& s = cells[std::size_t(y) * std::size_t(w) + std::size_t(x)];
                    if (s.flags & kVoid) continue;
                    any = true;
                    for (int k = 0; k < kKinds; ++k) m.k[k] = std::max(m.k[k], s.k[k]);
                }
            if (any) out[std::size_t(j + 1) * std::size_t(ow) + std::size_t(i + 1)] = glowColor(m);
        }
    }
}

// =============================================================================
//  Disposition
// =============================================================================
Layout makeLayout(const MemoryMap& map, const Options& o, double aspect, double headerFrac) {
    Layout l;
    l.rowCells = normalizeRowCells(o.rowCells);
    l.bottomUp = o.bottomUp;
    if (!(aspect > 0) || !std::isfinite(aspect)) aspect = kDefaultAspect;
    aspect = std::clamp(aspect, 0.05, 20.0);
    // Sans en-tête (headerFrac ≤ 0) : disposition compacte, seul un intervalle sépare
    // deux étagères ; une seule étagère = les tuiles bord à bord du canevas en hauteur.
    const bool headers = headerFrac > 0 && std::isfinite(headerFrac);
    headerFrac = headers ? std::clamp(headerFrac, 0.04, 0.35) : 0.06;
    const int W = l.rowCells;
    l.gutter = double(std::max(8, W / 8));
    // Hauteur d'une tuile pleine d'1 Mio : l'étalon des autres.
    const uint32_t unitRows = rowsOf(cellsOf(kStRamBlockBytes), W);
    std::vector<Column> tiles;
    auto single = [&](Region r, uint32_t first, uint32_t bytes, int width) {
        Column c;
        c.rowCells = width;
        c.seg[0].region = r;
        c.seg[0].firstCell = cellsOf(first);
        c.seg[0].cells = cellsOf(bytes);
        c.seg[0].rows = rowsOf(c.seg[0].cells, width);
        c.segs = 1;
        c.rows = c.seg[0].rows;
        tiles.push_back(c);
    };
    // TT-RAM : des blocs de k Mio (k puissance de deux) larges de k lignes d'option,
    // donc de la hauteur d'une tuile d'1 Mio ; au plus kMaxTtTiles tuiles.
    const uint32_t ttBytes = map[Region::TtRam].bytes;
    const bool showTt = o.showTtRam && ttBytes;
    uint64_t k = 1;
    while (showTt && (uint64_t(ttBytes) + k * kStRamBlockBytes - 1) / (k * kStRamBlockBytes) > kMaxTtTiles) k *= 2;
    // ST-RAM : des blocs d'1 Mio ; à côté de blocs de TT-RAM de k > 1 Mio, des blocs de
    // k Mio aussi (même largeur ; un bloc partiel est moins haut), sans quoi dix tuiles
    // étroites se mêleraient à des tuiles k fois plus larges (TT 10 Mo + 64 Mo). Un
    // bloc groupé est montré si l'un de ses Mio l'est (option stRamBanks).
    const uint32_t ramBytes = map[Region::StRam].bytes;
    const uint32_t stBlock = uint32_t(k) * kStRamBlockBytes;
    for (uint32_t first = 0; first < ramBytes; first += stBlock) {
        const unsigned bank = first / kStRamBlockBytes;
        if (bank >= 16) break;
        const uint64_t banks = ((uint64_t(1) << std::min<uint64_t>(k, 16)) - 1u) << bank;
        if (!(uint64_t(o.stRamBanks) & banks)) continue;
        single(Region::StRam, first, std::min(stBlock, ramBytes - first), int(k) * W);
    }
    if (showTt) {
        const uint64_t block = k * kStRamBlockBytes;
        for (uint64_t first = 0; first < ttBytes; first += block)
            single(Region::TtRam, uint32_t(first), uint32_t(std::min<uint64_t>(block, ttBytes - first)), int(k) * W);
    }
    // Tuile des périphériques : ses segments empilés, sa largeur de ligne (multiple de
    // 16 cellules) choisie pour que sa hauteur approche celle d'une tuile d'1 Mio.
    Column peripherals;
    Region order[4];
    int n = 0;
    auto want = [&](Region region, bool shown) { if (shown && map[region].bytes) order[n++] = region; };
    // Le sens des lignes suit l'option, mais la ROM reste au-dessus du bloc Cart/IO.
    if (!o.bottomUp) want(Region::Rom, o.showRom);
    want(Region::Cart, o.showCartIo);
    want(Region::Io, o.showCartIo);
    want(Region::Ide, o.showCartIo);
    if (o.bottomUp) want(Region::Rom, o.showRom);
    auto stack = [&](int width) {
        Column c;
        c.rowCells = width;
        for (int i = 0; i < n; ++i) {
            Segment& segment = c.seg[c.segs];
            segment.region = order[i];
            segment.cells = cellsOf(map[order[i]].bytes);
            segment.rows = rowsOf(segment.cells, width);
            if (c.segs) {
                // Les plages ne sont pas contiguës : laisser quelques lignes vides.
                const uint32_t previousRows = c.seg[c.segs - 1].rows;
                c.rows += std::max<uint32_t>(2, (previousRows + segment.rows) / 16);
            }
            segment.row0 = c.rows;
            c.rows += segment.rows;
            ++c.segs;
        }
        return c;
    };
    if (n) {
        uint64_t cells = 0;
        for (int i = 0; i < n; ++i) cells += cellsOf(map[order[i]].bytes);
        int wp = int(std::max<uint64_t>(16, ((cells + unitRows - 1) / unitRows + 15) / 16 * 16));
        peripherals = stack(wp);
        while (peripherals.rows > unitRows && wp < (1 << 20)) peripherals = stack(wp += 16);
        tiles.push_back(peripherals);
    }

    const double gx = l.gutter;
    const double band = double(std::max<uint32_t>(2, uint32_t(std::lround(double(unitRows) * headerFrac / (1.0 - headerFrac)))));
    l.gapY = headers ? band : 0.0;
    // Sous l'étagère du bas (en-têtes) ; entre deux étagères (compact).
    const double margin = headers ? std::max(2.0, std::round(band * 0.25)) : 0.0;
    const double between = headers ? 0.0 : band;
    if (tiles.empty()) {
        l.width = double(W);
        l.height = 1;
        return l;
    }
    // Étagères : remplissage glouton sous une largeur intérieure T ; T parcourt la
    // largeur de chaque suite de tuiles consécutives (largeurs mêlées : les tuiles de
    // TT-RAM de 4 Mio à côté de celles d'1 Mio). Retenu, à égalité le moins d'étagères :
    //  - sans fill, le rangement qui donne la plus grande échelle isotrope dans une vue
    //    de rapport `aspect` ;
    //  - avec fill (le canevas est étiré sur toute la vue), la plus grande part du
    //    canevas couverte par les tuiles, pondérée par la racine de l'écart de forme
    //    (min(r, 1/r), r = forme du canevas / forme de la vue) : peu de cases vides en
    //    bout d'étagère, sans étirer les cellules à l'excès.
    double tileArea = 0;
    for (const Column& c : tiles) tileArea += double(c.rowCells) * double(c.rows);
    std::vector<int> shelfOf(tiles.size()), best;
    double bestScore = -1, bestW = 0, bestH = 0;
    std::vector<double> widths;
    for (std::size_t a = 0; a < tiles.size(); ++a) {
        double run = 0;
        for (std::size_t b = a; b < tiles.size(); ++b) {
            run += (b > a ? gx : 0.0) + double(tiles[b].rowCells);
            widths.push_back(run);
        }
    }
    std::sort(widths.begin(), widths.end());
    widths.erase(std::unique(widths.begin(), widths.end()), widths.end());
    for (const double T : widths) {
        int shelf = 0;
        double run = -gx, widest = 0, height = 0;
        uint32_t tallest = 0;
        for (std::size_t i = 0; i < tiles.size(); ++i) {
            const double tw = double(tiles[i].rowCells);
            if (i && run + gx + tw > T + 0.5) {
                widest = std::max(widest, run);
                height += l.gapY + double(tallest) + between;
                ++shelf;
                run = -gx;
                tallest = 0;
            }
            run += gx + tw;
            tallest = std::max(tallest, tiles[i].rows);
            shelfOf[i] = shelf;
        }
        widest = std::max(widest, run);
        height += l.gapY + double(tallest) + margin;
        const double cw = widest + gx * 1.5;
        double score = std::min(aspect / cw, 1.0 / height);
        if (o.fill) {
            const double r = (cw / height) / aspect;
            score = tileArea / (cw * height) * std::sqrt(std::min(r, 1.0 / r));
        }
        if (score >= bestScore * (1.0 - 1e-9)) {
            bestScore = score;
            best = shelfOf;
            bestW = cw;
            bestH = height;
        }
    }
    l.shelves = best.back() + 1;
    // Hauteur de chaque étagère, puis ordonnées : l'étagère 0 en bas si bottomUp.
    std::vector<uint32_t> shelfRows(std::size_t(l.shelves), 0);
    for (std::size_t i = 0; i < tiles.size(); ++i)
        shelfRows[std::size_t(best[i])] = std::max(shelfRows[std::size_t(best[i])], tiles[i].rows);
    std::vector<double> shelfTop(std::size_t(l.shelves), 0);
    double y = 0;
    for (int k = 0; k < l.shelves; ++k) {
        const int s = l.bottomUp ? l.shelves - 1 - k : k;
        y += k ? l.gapY + between : l.gapY;
        shelfTop[std::size_t(s)] = y;
        y += double(shelfRows[std::size_t(s)]);
    }
    // Avec fill, un canevas plus étroit que la vue est étiré en largeur, gouttières
    // comprises : elles sont ramenées à 2 % de la largeur des tuiles de l'étagère la
    // plus large (au plus la gouttière nominale), sans quoi un ST de 1 Mo montrerait un
    // large couloir vide entre la RAM et la ROM.
    double gxs = gx;
    if (o.fill && bestW / bestH < aspect) {
        double tilesW = 0, sum = 0;
        for (std::size_t i = 0; i < tiles.size(); ++i) {
            if (i && best[i] != best[i - 1]) { tilesW = std::max(tilesW, sum); sum = 0; }
            sum += double(tiles[i].rowCells);
        }
        tilesW = std::max(tilesW, sum);
        gxs = std::clamp(std::round(tilesW * 0.02), 4.0, gx);
        double widest = 0, run = 0;
        for (std::size_t i = 0; i < tiles.size(); ++i) {
            if (i && best[i] != best[i - 1]) { widest = std::max(widest, run); run = 0; }
            run += (run > 0 ? gxs : 0.0) + double(tiles[i].rowCells);
        }
        bestW = std::max(widest, run) + gxs * 1.5;
    }
    l.gutter = gxs;
    double x = gxs;
    for (std::size_t i = 0; i < tiles.size(); ++i) {
        Column& c = tiles[i];
        if (i && best[i] != best[i - 1]) x = gxs;
        c.shelf = best[i];
        c.x = x;
        const double top = shelfTop[std::size_t(c.shelf)];
        // Les tuiles d'une étagère partent toutes de son bord d'adresses basses.
        c.y = l.bottomUp ? top + double(shelfRows[std::size_t(c.shelf)] - c.rows) : top;
        x += double(c.rowCells) + gxs;
    }
    l.columns = std::move(tiles);
    l.width = bestW;
    l.height = bestH;
    return l;
}

double rowTop(const Layout& l, const Column& c, uint32_t row) {
    return l.bottomUp ? c.y + double(c.rows) - 1.0 - double(row) : c.y + double(row);
}

double rowEdge(const Layout& l, const Column& c, uint32_t row) {
    return l.bottomUp ? c.y + double(c.rows) - double(row) : c.y + double(row);
}

CellRef hit(const Layout& l, double cx, double cy) {
    CellRef ref;
    if (!(cy >= 0.0 && cy < l.height) || !std::isfinite(cx)) return ref;
    const int64_t y = int64_t(std::floor(cy));
    for (std::size_t i = 0; i < l.columns.size(); ++i) {
        const Column& c = l.columns[i];
        const double x = cx - c.x;
        if (!(x >= 0.0 && x < double(c.rowCells))) continue;
        const int64_t top = int64_t(c.y);
        if (y < top || y >= top + int64_t(c.rows)) continue;
        const int64_t row = l.bottomUp ? top + int64_t(c.rows) - 1 - y : y - top;
        for (int s = 0; s < c.segs; ++s) {
            const Segment& g = c.seg[s];
            if (row < int64_t(g.row0) || row >= int64_t(g.row0) + int64_t(g.rows)) continue;
            const uint64_t cell = uint64_t(row - int64_t(g.row0)) * uint64_t(c.rowCells)
                                + uint64_t(std::floor(x));
            if (cell >= g.cells) return ref;
            ref.column = int(i);
            ref.region = g.region;
            ref.cell = g.firstCell + uint32_t(cell);
            return ref;
        }
        return ref;
    }
    return ref;
}

bool cellOrigin(const Layout& l, Region r, uint32_t cell, double& cx, double& cy) {
    for (const Column& c : l.columns)
        for (int s = 0; s < c.segs; ++s) {
            const Segment& g = c.seg[s];
            if (g.region != r || !g.contains(cell)) continue;
            cell -= g.firstCell;
            const uint32_t W = uint32_t(c.rowCells);
            cx = c.x + double(cell % W);
            cy = rowTop(l, c, g.row0 + cell / W);
            return true;
        }
    return false;
}

uint32_t cellAddress(const MemoryMap& map, Region r, uint32_t cell) {
    const RegionSpan& s = map[r];
    const uint32_t off = cell << HeatMap::kCellShift;
    if (s.half && off >= s.half) return s.base2 + (off - s.half);
    return s.base + off;
}

CellRef locateAddress(const Layout& l, const MemoryMap& map, uint32_t addr) {
    CellRef ref;
    for (int ri = 0; ri < kRegions; ++ri) {
        const RegionSpan& s = map.region[ri];
        if (!s.bytes) continue;
        uint32_t off = 0;
        if (s.half && s.window) {
            if (addr - s.base < s.window) off = (addr - s.base) % s.half;
            else if (addr - s.base2 < s.window) off = s.half + (addr - s.base2) % s.half;
            else continue;
            if (off >= s.bytes) continue;
        } else {
            if (addr - s.base >= s.bytes) continue;
            off = addr - s.base;
        }
        const uint32_t cell = off >> HeatMap::kCellShift;
        for (std::size_t i = 0; i < l.columns.size(); ++i)
            for (int g = 0; g < l.columns[i].segs; ++g)
                if (l.columns[i].seg[g].region == Region(ri) && l.columns[i].seg[g].contains(cell)) {
                    ref.column = int(i);
                    ref.region = Region(ri);
                    ref.cell = cell;
                    return ref;
                }
        return ref;
    }
    return ref;
}

// =============================================================================
//  Transformation
// =============================================================================
namespace {
// Une vue ou un point non fini (NaN, infini) ne doit jamais entrer dans la
// transformation : il l'empoisonnerait pour toutes les trames suivantes.
bool finite(double v) { return std::isfinite(v); }
}  // namespace

double fitZoom(const Layout& l, double w, double h) {
    if (!(l.width > 0) || !(l.height > 0) || !(w > 0) || !(h > 0) ||
        !finite(l.width) || !finite(l.height) || !finite(w) || !finite(h)) return 1.0;
    return std::min(w / l.width, h / l.height);
}

void applyAspect(Transform& t, const Layout& l, double w, double h) {
    t.sx = t.zoom;
    t.sy = t.zoom;
    if (t.fill && l.width > 0 && l.height > 0) {
        t.sx = std::max(t.zoom, w / l.width);
        t.sy = std::max(t.zoom, h / l.height);
    }
}

void clampPan(Transform& t, const Layout& l, double w, double h) {
    if (!finite(w) || !finite(h)) return;
    // Transformation déjà empoisonnée (valeur non finie venue d'ailleurs) : on repart
    // du cadrage plutôt que de propager le NaN.
    if (!finite(t.zoom) || !(t.zoom > 0)) t.zoom = fitZoom(l, w, h);
    if (!finite(t.panX)) t.panX = 0;
    if (!finite(t.panY)) t.panY = 0;
    applyAspect(t, l, w, h);
    auto axis = [](double& pan, double extent, double view) {
        if (view >= extent) pan = (extent - view) * 0.5;      // centré
        else pan = std::clamp(pan, 0.0, extent - view);
    };
    axis(t.panX, l.width, w / t.sx);
    axis(t.panY, l.height, h / t.sy);
}

Transform fit(const Layout& l, double w, double h, bool fill) {
    Transform t;
    t.fill = fill;
    t.zoom = fitZoom(l, w, h);
    clampPan(t, l, w, h);
    return t;
}

void zoomAt(Transform& t, const Layout& l, double w, double h, double px, double py,
            double factor, double maxPx) {
    if (!finite(px) || !finite(py) || !finite(factor) || !(factor > 0) || !finite(maxPx) ||
        !finite(w) || !finite(h)) return;
    const double cx = t.toCanvasX(px), cy = t.toCanvasY(py);
    const double least = fitZoom(l, w, h);
    t.zoom = std::clamp(t.zoom * factor, least, std::max(least, maxPx));
    applyAspect(t, l, w, h);
    t.panX = cx - px / t.sx;
    t.panY = cy - py / t.sy;
    clampPan(t, l, w, h);
}

void centreOn(Transform& t, const Layout& l, double w, double h, double cx, double cy, double zoom) {
    if (!finite(cx) || !finite(cy) || !finite(w) || !finite(h)) return;
    if (!finite(zoom)) zoom = t.zoom;
    t.zoom = std::clamp(zoom, fitZoom(l, w, h), std::max(fitZoom(l, w, h), kMaxPixelsPerCell));
    applyAspect(t, l, w, h);
    t.panX = cx - w * 0.5 / t.sx;
    t.panY = cy - h * 0.5 / t.sy;
    clampPan(t, l, w, h);
}

CellRef hitScreen(const Layout& l, const Transform& t, double px, double py) {
    return hit(l, t.toCanvasX(px), t.toCanvasY(py));
}

// =============================================================================
//  Échantillonnage
// =============================================================================
Axis makeAxis(double e0, double e1, double pan, double scale, double view) {
    Axis a;
    if (!(scale > 0) || !(view > 0) || !(e1 > e0)) return a;
    // Valeurs non finies ou démesurées : aucune conversion double → int64 hors plage
    // (comportement indéfini), aucune table géante. 2⁴⁰ dépasse de loin tout canevas
    // (16 Mo de cellules) et toute vue.
    constexpr double kLimit = 1099511627776.0;   // 2⁴⁰
    for (double v : {e0, e1, pan, scale, view})
        if (!finite(v) || std::fabs(v) > kLimit) return a;
    if (view * scale > kLimit || view / scale > kLimit) return a;
    const double vis0 = std::max(e0, pan), vis1 = std::min(e1, pan + view / scale);
    if (!(vis1 > vis0)) return a;
    if (scale >= 1.0) {
        const int64_t c0 = int64_t(std::floor(vis0)), c1 = int64_t(std::ceil(vis1));
        a.bounds.resize(std::size_t(c1 - c0 + 1));
        for (int64_t c = c0; c <= c1; ++c) a.bounds[std::size_t(c - c0)] = c;
        a.s0 = (double(c0) - pan) * scale;
        a.s1 = (double(c1) - pan) * scale;
        return a;
    }
    a.pooled = true;
    const int64_t p0 = std::max<int64_t>(0, int64_t(std::floor((vis0 - pan) * scale)));
    const int64_t p1 = std::min<int64_t>(int64_t(std::ceil(view)), int64_t(std::ceil((vis1 - pan) * scale)));
    if (p1 <= p0) return a;
    const int64_t lo = int64_t(e0), hi = int64_t(e1);
    a.bounds.resize(std::size_t(p1 - p0 + 1));
    for (int64_t p = p0; p <= p1; ++p) {
        // Cellules dont le centre (c + 0,5) tombe dans le pixel p.
        const int64_t c = int64_t(std::ceil(double(p) / scale + pan - 0.5));
        a.bounds[std::size_t(p - p0)] = std::clamp(c, lo, hi);
    }
    // Bords de colonne visibles : la partition couvre la colonne entière.
    if (vis0 <= e0) a.bounds.front() = lo;
    if (vis1 >= e1) a.bounds.back() = hi;
    for (std::size_t i = 1; i < a.bounds.size(); ++i)
        a.bounds[i] = std::max(a.bounds[i], a.bounds[i - 1]);
    a.s0 = double(p0);
    a.s1 = double(p1);
    return a;
}

namespace {
double columnY0(const Layout&, const Column& c) { return c.y; }
// Ligne du canevas → ligne de la colonne (peut sortir de [0, rows)).
int64_t columnRow(const Layout& l, const Column& c, int64_t y) {
    const int64_t top = int64_t(c.y);
    return l.bottomUp ? top + int64_t(c.rows) - 1 - y : y - top;
}
}  // namespace

VisibleSpan visibleSpan(const Layout& l, const Transform& t, double w, double h, int column) {
    VisibleSpan v;
    if (column < 0 || std::size_t(column) >= l.columns.size()) return v;
    const Column& c = l.columns[std::size_t(column)];
    const double y0 = columnY0(l, c);
    const Axis ax = makeAxis(c.x, c.x + c.rowCells, t.panX, t.sx, w);
    const Axis ay = makeAxis(y0, y0 + c.rows, t.panY, t.sy, h);
    if (!ax.count() || !ay.count()) return v;
    v.any = true;
    v.cell0 = uint32_t(ax.bounds.front() - int64_t(c.x));
    v.cell1 = uint32_t(ax.bounds.back() - int64_t(c.x));
    if (l.bottomUp) {
        v.row0 = uint32_t(columnRow(l, c, ay.bounds.back() - 1));
        v.row1 = uint32_t(columnRow(l, c, ay.bounds.front()) + 1);
    } else {
        v.row0 = uint32_t(columnRow(l, c, ay.bounds.front()));
        v.row1 = uint32_t(columnRow(l, c, ay.bounds.back()));
    }
    return v;
}

// =============================================================================
//  Composition
// =============================================================================
void composeColumn(const ComposeParams& p, int column, ColumnImage& out, ComposeStats* stats,
                   ComposeScratch* scratch) {
    ComposeScratch local;
    ComposeScratch& S = scratch ? *scratch : local;
    // Ce que `out` tient déjà : une recomposition partielle n'a de sens que sur la
    // même géométrie (cf. ComposeParams::changed).
    const int prevColumn = out.column, prevW = out.w, prevH = out.h;
    const double pX0 = out.x0, pY0 = out.y0, pX1 = out.x1, pY1 = out.y1;
    out.column = column;
    out.dirty0 = out.dirty1 = 0;
    auto nothing = [&] { out.w = out.h = 0; out.cells.clear(); out.px.clear(); };
    if (!p.layout || !p.map || column < 0 || std::size_t(column) >= p.layout->columns.size()) {
        nothing();
        return;
    }
    const Layout& L = *p.layout;
    const Column& col = L.columns[std::size_t(column)];
    const Transform& t = p.t;
    const int64_t W = col.rowCells;
    const int64_t colX = int64_t(col.x);
    const double ey0 = columnY0(L, col);
    const Axis ax = makeAxis(col.x, col.x + double(W), t.panX, t.sx, p.viewW);
    const Axis ay = makeAxis(ey0, ey0 + double(col.rows), t.panY, t.sy, p.viewH);
    if (!ax.count() || !ay.count()) { nothing(); return; }
    const int w = ax.count(), h = ay.count();
    const std::size_t texels = std::size_t(w) * std::size_t(h);
    bool partial = false;
    for (const auto* c : p.changed) partial = partial || c != nullptr;
    partial = partial && prevColumn == column && prevW == w && prevH == h && pX0 == ax.s0 && pX1 == ax.s1
           && pY0 == ay.s0 && pY1 == ay.s1 && out.cells.size() == texels && out.px.size() == texels;
    out.w = w;
    out.h = h;
    out.pooledX = ax.pooled;
    out.pooledY = ay.pooled;
    out.x0 = ax.s0; out.x1 = ax.s1;
    out.y0 = ay.s0; out.y1 = ay.s1;
    if (!partial) out.cells.assign(texels, HeatCell{});

    // Ligne du canevas → (segment, ligne dans le segment) ; nullptr = intervalle.
    auto segmentOf = [&](int64_t y, uint32_t& rowIn) -> const Segment* {
        const int64_t row = columnRow(L, col, y);
        if (row < 0) return nullptr;
        for (int s = 0; s < col.segs; ++s) {
            const Segment& g = col.seg[s];
            if (row >= int64_t(g.row0) && row < int64_t(g.row0) + int64_t(g.rows)) {
                rowIn = uint32_t(row - int64_t(g.row0));
                return &g;
            }
        }
        return nullptr;
    };

    // ---- 0. Prises du fond (cf. étape 2), calculées d'abord : elles disent aussi
    // quelles lignes du canevas une rangée de texels lit, donc ce qu'une
    // recomposition partielle doit refaire.
    bool anyData = false;
    for (int s = 0; s < col.segs; ++s)
        anyData |= (*p.map)[col.seg[s].region].data != nullptr && (*p.map)[col.seg[s].region].dataBytes > 0;
    std::vector<Tap>& xt = S.xt;
    std::vector<Tap>& yt = S.yt;
    std::vector<uint32_t>& xt0 = S.xt0;
    std::vector<uint32_t>& yt0 = S.yt0;
    int64_t lx = 0, hx = 0;
    std::size_t maxRows = 1;
    if (anyData) {
        // Prises en X (cellules locales à la ligne) par texel.
        xt.clear();
        xt0.assign(std::size_t(w) + 1, 0);
        xt.reserve(std::size_t(w) * 3);
        for (int i = 0; i < w; ++i) {
            xt0[std::size_t(i)] = uint32_t(xt.size());
            if (ax.pooled) {
                const double centre = (ax.s0 + i + 0.5) / t.sx + t.panX - col.x;
                const double wid = std::min(double(W), boxWidth(1.0 / t.sx));
                windowTaps(std::clamp(centre - wid * 0.5, 0.0, double(W) - wid), wid, xt);
            } else {
                const int64_t x = ax.bounds[std::size_t(i)] - colX;
                if (t.sx < 3.0) {
                    // Extrémités de ligne en miroir.
                    xt.push_back({x > 0 ? x - 1 : x + 1, 64});
                    xt.push_back({x, 128});
                    xt.push_back({x < W - 1 ? x + 1 : x - 1, 64});
                } else {
                    xt.push_back({x, 256});
                }
            }
        }
        xt0[std::size_t(w)] = uint32_t(xt.size());
        lx = W;
        hx = 0;
        for (const Tap& tp : xt) { lx = std::min(lx, tp.at); hx = std::max(hx, tp.at + 1); }
        lx = std::max<int64_t>(0, lx);
        hx = std::min<int64_t>(W, hx);
        for (Tap& tp : xt) tp.at = std::clamp(tp.at, lx, hx - 1) - lx;   // index dans la ligne lue
        // Prises en Y (lignes du canevas) par rangée de texels.
        yt.clear();
        yt0.assign(std::size_t(h) + 1, 0);
        for (int j = 0; j < h; ++j) {
            yt0[std::size_t(j)] = uint32_t(yt.size());
            if (ay.pooled) {
                const double centre = (ay.s0 + j + 0.5) / t.sy + t.panY;
                const double hgt = std::min(double(col.rows), boxWidth(1.0 / t.sy));
                windowTaps(std::clamp(centre - hgt * 0.5, ey0, ey0 + double(col.rows) - hgt), hgt, yt);
            } else {
                yt.push_back({ay.bounds[std::size_t(j)], 256});
            }
            maxRows = std::max<std::size_t>(maxRows, yt.size() - yt0[std::size_t(j)]);
        }
        yt0[std::size_t(h)] = uint32_t(yt.size());
    }

    // ---- Rangées à refaire ----------------------------------------------------------
    // Une rangée est refaite si l'une des lignes du canevas qu'elle lit (dates : sa
    // partition ; fond : ses prises) recouvre une page signalée. Prudent en X : une
    // page hors de la partie visible d'une ligne compte aussi.
    std::vector<uint8_t>& need = S.need;
    need.assign(std::size_t(h), uint8_t(1));
    if (partial) {
        auto pageListed = [&](Region r, uint32_t firstPage, uint32_t lastPage) {
            const std::vector<uint32_t>* v = p.changed[int(r)];
            if (!v || v->empty()) return false;
            auto it = std::lower_bound(v->begin(), v->end(), firstPage);
            return it != v->end() && *it <= lastPage;
        };
        auto readsChanged = [&](int64_t ylo, int64_t yhi) {     // lignes du canevas [ylo, yhi)
            if (yhi <= ylo) return false;
            // Lignes de colonne [r0, r1).
            const int64_t r0 = L.bottomUp ? columnRow(L, col, yhi - 1) : columnRow(L, col, ylo);
            const int64_t r1 = L.bottomUp ? columnRow(L, col, ylo) + 1 : columnRow(L, col, yhi);
            for (int s = 0; s < col.segs; ++s) {
                const Segment& g = col.seg[s];
                const int64_t a = std::max<int64_t>(r0, g.row0), b = std::min<int64_t>(r1, int64_t(g.row0) + g.rows);
                if (b <= a) continue;
                const uint64_t c0 = uint64_t(a - g.row0) * uint64_t(W);
                const uint64_t c1 = std::min<uint64_t>(uint64_t(b - g.row0) * uint64_t(W), g.cells);
                if (c1 <= c0) continue;
                if (pageListed(g.region, uint32_t((g.firstCell + c0) / kCellsPerPage), uint32_t((g.firstCell + c1 - 1) / kCellsPerPage)))
                    return true;
            }
            return false;
        };
        for (int j = 0; j < h; ++j) {
            int64_t ylo = ay.bounds[std::size_t(j)], yhi = ay.bounds[std::size_t(j) + 1];
            if (anyData)
                for (uint32_t q = yt0[std::size_t(j)]; q < yt0[std::size_t(j) + 1]; ++q) {
                    ylo = std::min(ylo, yt[q].at);
                    yhi = std::max(yhi, yt[q].at + 1);
                }
            need[std::size_t(j)] = readsChanged(ylo, yhi) ? 1 : 0;
        }
    }
    int first = -1, last = -1;
    for (int j = 0; j < h; ++j)
        if (need[std::size_t(j)]) { if (first < 0) first = j; last = j; }
    if (first < 0) return;                 // rien n'a changé : `out` reste tel quel
    out.dirty0 = first;
    out.dirty1 = last + 1;
    if (partial)
        for (int j = first; j <= last; ++j)
            if (need[std::size_t(j)])
                std::fill_n(out.cells.data() + std::size_t(j) * std::size_t(w), std::size_t(w), HeatCell{});

    // ---- 1. Chaleur : max des DATES (ou comptes) par type, puis niveau par texel --
    // Pour chaque rangée de texels : max, cellule par cellule, des lignes sources
    // de la rangée (boucles contiguës, vectorisées), puis max sur la partition X de
    // chaque texel, puis UNE conversion en niveau par texel et par type.
    const HeatMap* heat = p.heat;
    const bool cumulative = p.cumulative;
    const bool readHeat = heat && (!cumulative || heat->detail());
    if (cumulative && heat && !heat->detail() && stats) stats->missingDetail = true;
    const uint32_t horizon = p.levels ? p.levels->horizon() : 1u;
    const bool trail = p.levels && p.levels->trail();
    const int64_t xa = ax.bounds.front() - colX, xb = ax.bounds.back() - colX;
    const std::size_t nx = std::size_t(xb - xa);
    std::vector<uint32_t>& acc = S.acc;
    acc.resize(std::size_t(kKinds) * nx);
    std::vector<int32_t>& tx = S.tx;                  // partition X, indices dans acc
    tx.resize(std::size_t(w) + 1);
    for (int i = 0; i <= w; ++i) tx[std::size_t(i)] = int32_t(ax.bounds[std::size_t(i)] - colX - xa);
    // Une page n'a rien à montrer pour un type quand : jamais touchée, ou froide
    // (dernier accès hors horizon) sans trace en mode Recent. Elle n'est pas lue.
    auto coldKind = [&](const HeatMap::Page* pg, int k) {
        const uint32_t lastK = pg->last[k];
        if (!lastK) return true;
        if (cumulative) return !pg->detail;
        return !trail && lastK < p.now && p.now - lastK >= horizon;
    };
    for (int j = first; j <= last; ++j) {
        if (!need[std::size_t(j)]) continue;
        if (stats) ++stats->rowsComposed;
        bool touched[kKinds] = {false, false, false, false};   // acc du type remis à zéro et servi
        int64_t rowLen = 0;          // cellules réelles de la ligne la plus longue
        for (int64_t y = ay.bounds[std::size_t(j)]; y < ay.bounds[std::size_t(j) + 1]; ++y) {
            uint32_t rowIn = 0;
            const Segment* g = segmentOf(y, rowIn);
            if (!g) continue;
            const uint64_t firstCell = uint64_t(rowIn) * uint64_t(W);
            const int64_t n = int64_t(std::min<uint64_t>(uint64_t(W), g->cells - firstCell));
            rowLen = std::max(rowLen, n);
            if (!readHeat || xa >= n) continue;
            uint32_t c = uint32_t(g->firstCell + firstCell + uint64_t(xa));
            uint32_t todo = uint32_t(std::min(xb, n) - xa);
            std::size_t dst = 0;
            while (todo) {
                const uint32_t within = c % kCellsPerPage;
                const uint32_t m = std::min(todo, kCellsPerPage - within);
                if (const HeatMap::Page* pg = heat->page(g->region, c / kCellsPerPage)) {
                    bool any = false;
                    for (int k = 0; k < kKinds; ++k) {
                        if (!shows(p.show, k) || coldKind(pg, k)) continue;
                        uint32_t* a = acc.data() + std::size_t(k) * nx;
                        if (!touched[k]) { std::fill_n(a, nx, 0u); touched[k] = true; }
                        const uint32_t* src = cumulative ? pg->detail->count[k] + within
                                                         : pg->stamp[k] + within;
                        maxInto(a + dst, src, m);
                        any = true;
                        if (stats) stats->stampCells += m;
                    }
                    if (stats) {
                        ++stats->pageVisits;
                        if (!any) ++stats->pagesSkipped;
                    }
                }
                c += m;
                dst += m;
                todo -= m;
            }
        }
        HeatCell* row = out.cells.data() + std::size_t(j) * std::size_t(w);
        const int64_t realEnd = rowLen - xa;              // au-delà : aucune cellule
        for (int i = 0; i < w; ++i)
            if (tx[std::size_t(i)] >= realEnd || tx[std::size_t(i) + 1] <= tx[std::size_t(i)])
                row[i].flags = kVoid;
        for (int k = 0; k < kKinds; ++k) {
            if (!touched[k]) continue;
            const uint32_t* a = acc.data() + std::size_t(k) * nx;
            for (int i = 0; i < w; ++i) {
                const int32_t lo = tx[std::size_t(i)], hi = tx[std::size_t(i) + 1];
                if (hi <= lo) continue;
                uint32_t mx = a[lo];
                for (int32_t x = lo + 1; x < hi; ++x) mx = mx > a[x] ? mx : a[x];
                if (!mx) continue;
                row[i].k[k] = cumulative ? cumulativeLevel(mx, p.maxCount)
                                         : (p.levels ? p.levels->level(mx, p.now) : uint8_t(0));
            }
        }
    }

    // ---- 2. Fond : luminance des mots, filtrée ----------------------------------
    // Réduit : boîte centrée sur le pixel, d'une largeur en cellules égale à la
    // PUISSANCE DE DEUX qui couvre l'empreinte du pixel (au moins 2), poids
    // fractionnaires aux bords. Pourquoi une puissance de deux : une boîte de
    // largeur L annule exactement toute période qui divise L, et la mémoire du ST
    // est pleine de périodes de 2, 4, 8 mots (plans entrelacés, motifs 0000/FFFF).
    // Une largeur quelconque (3,1 cellules) laisse un résidu d'un pixel à l'autre
    // (± 10 sur 36 mesuré sur 0000/FFFF) ; une moyenne entière de 1 ou 2 cellules
    // fait des bandes. Le flou du fond va au plus du simple au double : c'est une
    // texture, la chaleur garde sa propre réduction (max). Natif de 1 à 3 px par
    // cellule : [1 2 1]/4 le long de la ligne (zéro à la période 2). Au-delà : la
    // cellule seule. Prises : étape 0.
    if (!anyData) {
        for (int j = first; j <= last; ++j) {
            if (!need[std::size_t(j)]) continue;
            HeatCell* row = out.cells.data() + std::size_t(j) * std::size_t(w);
            for (int i = 0; i < w; ++i) row[i].bg = kNeutralLuma;
        }
    } else {
        // Anneau des lignes de luminance : les fenêtres Y avancent de façon
        // monotone, une ligne sortie de l'anneau ne resservira plus. Ordre des
        // calculs : somme pondérée VERTICALE d'abord (boucles contiguës, que le
        // compilateur vectorise), filtre horizontal ensuite, une fois par rangée de
        // texels — et non une fois par ligne source (×4,5 à 4 Mo au cadrage).
        const std::size_t ring = maxRows + 1;
        const std::size_t nl = std::size_t(std::max<int64_t>(0, hx - lx));
        std::vector<uint8_t>& lumaRows = S.lumaRows;
        lumaRows.resize(ring * nl);
        std::vector<int64_t>& rowY = S.rowY;
        rowY.assign(ring, INT64_MIN);
        std::vector<uint32_t>& vacc = S.vacc;
        vacc.resize(nl);
        auto lumaRow = [&](int64_t y) -> const uint8_t* {
            const std::size_t slot = std::size_t(y % int64_t(ring));
            uint8_t* Lr = lumaRows.data() + slot * nl;
            if (rowY[slot] == y) return Lr;
            rowY[slot] = y;
            uint32_t rowIn = 0;
            const Segment* g = segmentOf(y, rowIn);
            if (!g) { std::fill_n(Lr, nl, uint8_t(0)); return Lr; }
            const RegionSpan& span = (*p.map)[g->region];
            const uint64_t firstCell = uint64_t(rowIn) * uint64_t(W);
            const int64_t n = int64_t(std::min<uint64_t>(uint64_t(W), g->cells - firstCell));
            // Cellules [lx, hx) : valeur lue, neutre sans valeur, 0 au-delà de la
            // région (ligne partielle).
            const int64_t realEnd = std::max(lx, std::min(hx, n));
            int64_t x = lx;
            if (span.data) {
                const int64_t valued = int64_t(span.dataBytes >> HeatMap::kCellShift) - int64_t(g->firstCell + firstCell);
                const int64_t dataEnd = std::clamp(valued, lx, realEnd);
                if (dataEnd > lx)
                    lumaRun(span.data + ((g->firstCell + firstCell + uint64_t(lx)) << HeatMap::kCellShift),
                            std::size_t(dataEnd - lx), Lr);
                x = dataEnd;
            }
            std::fill(Lr + (x - lx), Lr + (realEnd - lx), kNeutralLuma);
            std::fill(Lr + (realEnd - lx), Lr + (hx - lx), uint8_t(0));
            if (stats) stats->valueCells += uint64_t(realEnd - lx);
            return Lr;
        };
        for (int j = first; j <= last; ++j) {
            if (!need[std::size_t(j)]) continue;
            std::fill(vacc.begin(), vacc.end(), 0u);
            uint32_t* va = vacc.data();
            for (uint32_t q = yt0[std::size_t(j)]; q < yt0[std::size_t(j) + 1]; ++q) {
                const uint8_t* Lr = lumaRow(yt[q].at);
                const uint32_t wy = yt[q].w;
                for (std::size_t x = 0; x < nl; ++x) va[x] += wy * Lr[x];
            }
            HeatCell* row = out.cells.data() + std::size_t(j) * std::size_t(w);
            for (int i = 0; i < w; ++i) {
                uint32_t sum = 0;
                for (uint32_t q = xt0[std::size_t(i)]; q < xt0[std::size_t(i) + 1]; ++q)
                    sum += xt[q].w * va[xt[q].at];
                row[i].bg = uint8_t(std::min<uint32_t>(255u, (sum + 32768u) >> 16));
            }
        }
    }

    // ---- 3. Couleur --------------------------------------------------------------
    out.px.resize(texels);
    for (int j = first; j <= last; ++j) {
        if (!need[std::size_t(j)]) continue;
        const std::size_t o = std::size_t(j) * std::size_t(w);
        for (std::size_t i = o; i < o + std::size_t(w); ++i) out.px[i] = composeColor(out.cells[i], !cumulative);
    }
}

// =============================================================================
//  Recomposition incrémentale
// =============================================================================
bool pageChanged(const HeatMap::Page* page, uint8_t show, uint32_t since, uint32_t horizon,
                 bool cumulative) {
    if (!page) return false;
    for (int k = 0; k < kKinds; ++k) {
        if (!shows(show, k) || !page->last[k]) continue;
        const uint64_t last = page->last[k];
        // Cumulative : un accès daté de la tranche même de la composition précédente
        // (last == since) a pu tomber APRÈS elle — il compte comme touché depuis.
        // Recent : le second test couvre déjà ce cas (horizon ≥ 1).
        if (last > since || (cumulative && last == since)) return true;   // touchée depuis
        if (!cumulative && last + horizon > since) return true;      // fondait encore
    }
    return false;
}

void changedPages(const HeatMap& heat, Region r, uint8_t show, uint32_t since, uint32_t horizon,
                  bool cumulative, std::vector<uint32_t>& out) {
    out.clear();
    for (std::size_t i = 0; i < heat.pageSlots(r); ++i)
        if (pageChanged(heat.page(r, i), show, since, horizon, cumulative)) out.push_back(uint32_t(i));
}

// =============================================================================
//  Régions nommées
// =============================================================================
namespace {
// Nom long d'une ligne de la table MMIO du Bus (Bus::mmioRanges).
const char* chipLongName(const char* tag) {
    static const struct { const char* tag; const char* name; } kNames[] = {
        {"shifter",    "Video (Shifter)"},
        {"ym2149",     "Sound chip YM2149 (PSG)"},
        {"fdc/dma",    "Floppy / DMA (WD1772)"},
        {"dmasound",   "DMA sound"},
        {"blitter",    "Blitter"},
        {"scc",        "Serial SCC Z85C30"},
        {"scu",        "System control unit (interrupts)"},
        {"mste-cache", "Mega STE cache and CPU speed"},
        {"stepads",    "STE joypads"},
        {"mfp",        "MFP 68901 (timers, interrupts)"},
        {"tt-mfp",     "TT second MFP"},
        {"fpu",        "FPU MC68881 (peripheral)"},
        {"acia-ikbd",  "ACIA keyboard (IKBD)"},
        {"acia-midi",  "ACIA MIDI"},
        {"rtc",        "Real-time clock"},
        {"falcon-cfg", "Falcon configuration and bus control"},
        {"videl",      "Videl video timing and mode"},
        {"crossbar",   "Crossbar, DMA sound and codec (Falcon)"},
        {"nvram",      "NVRAM / clock (Falcon)"},
        {"videl-palette", "Videl palette (256 colours)"},
        {"dsp",        "DSP56001 host port"},
    };
    for (const auto& n : kNames)
        if (!std::strcmp(n.tag, tag)) return n.name;
    return tag;
}
}  // namespace

std::vector<NamedRange> namedRanges(const Bus& bus) {
    std::vector<NamedRange> v;
    const uint32_t ram = uint32_t(std::min<std::size_t>(bus.ram.size(), HeatMap::regionLimit(Region::StRam)));
    auto stRam = [&](uint32_t lo, uint32_t hi, const char* tag, const char* name) {
        if (lo < ram) v.push_back({Region::StRam, lo, std::min(hi, ram - 1), tag, name});
    };
    // [B] M68000UM Rev 8 (sha256 e41cbe7e) § 6.2.1, Table 6-2 p. 6-7 : la table des
    //     vecteurs fait 512 mots (1 024 octets) à partir de l'adresse 0.
    stRam(0x000, 0x3FF, "VEC", "Exception vectors");
    // [C] EmuTOS tosvars.ld @ VERSION_1_4 (978e3756, sha256 f4af17c7…) : variables
    //     système à adresses fixes de $400 (etv_timer) à $5B3 (kcl_hook), « the
    //     sysvars region ends at 0x800 ». Bloc $400-$5FF ; les variables une à une :
    //     systemVariables() ci-dessous.
    stRam(0x400, 0x5FF, "SYSVAR", "TOS system variables");
    // [D] Hatari src/cpu/memory.c:671-684 @ 36a8acf0 — les $800 premiers octets ne
    //     répondent qu'en superviseur (bus error en mode utilisateur), comme
    //     Bus::busFault le modélise. La carte indique ici les droits
    // d'accès sans attribuer ces octets à une structure du TOS.
    stRam(0x600, 0x7FF, "SUPER", "Supervisor-only RAM");
    stRam(0x800, 0xFFFFFFFFu, "RAM", "User RAM");
    if (bus.wide32() && !bus.ttRam.empty()) {
        const uint32_t n = uint32_t(std::min<std::size_t>(bus.ttRam.size(), HeatMap::regionLimit(Region::TtRam)));
        if (bus.falconFastRam()) v.push_back({Region::TtRam, 0, n - 1, "FAST", "Falcon Fast RAM"});
        else v.push_back({Region::TtRam, 0, n - 1, "TTRAM", "TT-RAM (Fast RAM)"});
    }
    if (!bus.rom.empty()) {
        const uint32_t n = uint32_t(std::min<std::size_t>(bus.rom.size(), HeatMap::regionLimit(Region::Rom)));
        v.push_back({Region::Rom, 0, n - 1, "TOS", "TOS ROM"});
    }
    // Port cartouche : stmap::CART_BASE..CART_END (Bus.hpp).
    v.push_back({Region::Cart, 0, stmap::CART_END - stmap::CART_BASE - 1, "CART", "Cartridge port"});
    if (bus.falconIdeSelect(0xF00000u))
        v.push_back({Region::Ide, 0, HeatMap::regionLimit(Region::Ide) - 1, "IDE", "Falcon IDE registers"});
    // E/S : le registre de configuration MMU (stmap::MMU_CONFIG), puis les blocs de
    // la table MMIO du Bus dont la puce répond sur CETTE machine. Les blocs propres
    // au TT et au Falcon décodés hors de la table (palette TT, SCSI, Videl…) ne
    // sont pas nommés ici.
    v.push_back({Region::Io, stmap::MMU_CONFIG - stmap::MMIO_BASE, stmap::MMU_CONFIG - stmap::MMIO_BASE,
                 "MMU", "Memory configuration"});
    for (const Bus::MmioRange& r : Bus::mmioRanges()) {
        // La ligne elle-même doit répondre ici : deux lignes de profils différents peuvent
        // couvrir la même plage (Shifter et VIDEL en $FF8200).
        auto decodes = [&](uint32_t a) { const char* c = bus.mmioChipAt(a); return c && !std::strcmp(c, r.name); };
        if (!decodes(r.lo) && !decodes(r.lo | 1u)) continue;
        v.push_back({Region::Io, r.lo - stmap::MMIO_BASE, r.hi - stmap::MMIO_BASE, r.name,
                     chipLongName(r.name)});
    }
    // Blocs propres au TT et au Falcon, décodés hors de la table (Bus::machineIoBlocks
    // en donne les sources). `name` pointe dans des littéraux : durée de vie statique.
    for (const Bus::IoBlock& b : bus.machineIoBlocks())
        v.push_back({Region::Io, b.lo - stmap::MMIO_BASE, b.hi - stmap::MMIO_BASE, b.name, b.longName});
    std::stable_sort(v.begin(), v.end(), [](const NamedRange& a, const NamedRange& b) {
        return a.region != b.region ? a.region < b.region : a.lo < b.lo;
    });
    return v;
}

const NamedRange* rangeAt(const std::vector<NamedRange>& v, Region r, uint32_t off) {
    const NamedRange* best = nullptr;
    for (const NamedRange& n : v)
        if (n.region == r && off >= n.lo && off <= n.hi && (!best || n.hi - n.lo < best->hi - best->lo))
            best = &n;
    return best;
}

// [C] EmuTOS tosvars.ld @ VERSION_1_4 (commit 978e37569bff95841e42675d11fcc6799aad8483,
//     sha256 f4af17c79f80…), lignes 23-110 : chaque adresse ci-dessous y a été relue.
//     Le fichier renvoie à la documentation d'Atari (« officially documented by
//     Atari ») ; noms tels que l'éditeur de liens d'EmuTOS les écrit. Longueurs :
//     jusqu'à la variable suivante, sauf _proc_stk (16 mots) et la dernière (un long).
//     Recoupé sur NeoST (neost-headless --heatmap-top, EmuTOS 192 Ko, 300 trames) :
//     $4BA écrit ~200 fois par seconde et lu en boucle (_hz_200), $466 écrit une fois
//     par trame (_frclock). Les variables propres à EmuTOS ($6FC, $700) sont omises.
const std::vector<SystemVariable>& systemVariables() {
    static const std::vector<SystemVariable> v = [] {
        struct Row { uint32_t addr; const char* name; const char* what; };
        static const Row rows[] = {
            {0x380, "_proc_lives", "crash page valid if $12345678"},
            {0x384, "_proc_dregs", "crash: saved D0-D7"},
            {0x3A4, "_proc_aregs", "crash: saved A0-A7"},
            {0x3C4, "_proc_enum", "crash: exception vector number"},
            {0x3C8, "_proc_usp", "crash: saved user stack pointer"},
            {0x3CC, "_proc_stk", "crash: 16 words of exception stack"},
            {0x400, "_etv_timer", "GEM event timer vector"},
            {0x404, "_etv_critic", "GEM critical error handler"},
            {0x408, "_etv_term", "GEM program termination vector"},
            {0x40C, "_etv_xtra", "GEM additional vectors (unused)"},
            {0x420, "_memvalid", "memory configuration valid if $752019F3"},
            {0x424, "memctrl", "copy of $FFFF8001 (memory controller)"},
            {0x426, "resvalid", "reset vector valid if $31415926"},
            {0x42A, "resvector", "reset vector"},
            {0x42E, "_phystop", "physical top of RAM"},
            {0x432, "_membot", "start of TPA (user memory)"},
            {0x436, "_memtop", "end of TPA (user memory)"},
            {0x43A, "_memval2", "memory configuration valid if $237698AA"},
            {0x43E, "_flock", "floppy VBL routine disabled if not 0"},
            {0x440, "_seekrate", "floppy seek rate"},
            {0x442, "_timer_ms", "time between timer calls (ms)"},
            {0x444, "_fverify", "verify floppy writes if not 0"},
            {0x446, "_bootdev", "boot drive"},
            {0x448, "_palmode", "0 = NTSC, else PAL"},
            {0x44A, "_defshiftmod", "default video resolution"},
            {0x44C, "_sshiftmod", "copy of $FFFF8260 (resolution)"},
            {0x44E, "_v_bas_ad", "screen base address"},
            {0x452, "_vblsem", "VBL routine runs if > 0"},
            {0x454, "_nvbls", "number of VBL routines"},
            {0x456, "_vblqueue", "pointer to the VBL routine list"},
            {0x45A, "_colorptr", "palette to load at next VBL"},
            {0x45E, "_screenpt", "screen address for next VBL"},
            {0x462, "_vbclock", "VBL routines executed"},
            {0x466, "_frclock", "VBL interrupts processed"},
            {0x46A, "_hdv_init", "hard disk init vector"},
            {0x46E, "_swv_vec", "resolution change vector"},
            {0x472, "_hdv_bpb", "hard disk getbpb vector"},
            {0x476, "_hdv_rw", "hard disk read/write vector"},
            {0x47A, "_hdv_boot", "hard disk boot vector"},
            {0x47E, "_hdv_mediach", "hard disk media change vector"},
            {0x482, "_cmdload", "load COMMAND.PRG after boot if not 0"},
            {0x484, "_conterm", "console attributes"},
            {0x486, "trp14ret", "trap #14 return address (unused)"},
            {0x48A, "criticret", "critical error handler return address"},
            {0x48E, "_themd", "first memory descriptor"},
            {0x49E, "____md", "space for more memory descriptors"},
            {0x4A2, "_savptr", "BIOS register save area"},
            {0x4A6, "_nflops", "number of floppy drives"},
            {0x4A8, "_con_state", "screen output vector"},
            {0x4AC, "_save_row", "saved cursor row (ESC Y)"},
            {0x4AE, "sav_context", "exception save area pointer"},
            {0x4B2, "_bufl", "GEMDOS buffer list pointers"},
            {0x4BA, "_hz_200", "200 Hz system timer counter"},
            {0x4BE, "the_env", "default environment string"},
            {0x4C2, "_drvbits", "connected drives bitmap"},
            {0x4C6, "_dskbufp", "disk buffer pointer"},
            {0x4CA, "_autopath", "auto-execute path pointer"},
            {0x4CE, "_vbl_list", "8 VBL routine pointers"},
            {0x4EE, "_dumpflg", "screen dump flag"},
            {0x4F0, "_prtabt", "printer abort flag"},
            {0x4F2, "_sysbase", "pointer to the OS header"},
            {0x4F6, "_shell_p", "shell pointer"},
            {0x4FA, "_end_os", "end of the OS"},
            {0x4FE, "_exec_os", "OS entry point"},
            {0x502, "_dump_vec", "screen dump routine"},
            {0x506, "_prt_stat", "printer output status routine"},
            {0x50A, "_prt_vec", "printer output routine"},
            {0x50E, "_aux_stat", "serial output status routine"},
            {0x512, "_aux_vec", "serial output routine"},
            {0x516, "_pun_ptr", "AHDI pun_info pointer"},
            {0x51A, "_memval3", "memory configuration valid if $5555AAAA"},
            {0x51E, "_bconstat_vec", "8 input status routines"},
            {0x53E, "_bconin_vec", "8 input routines"},
            {0x55E, "_bcostat_vec", "8 output status routines"},
            {0x57E, "_bconout_vec", "8 output routines"},
            {0x59E, "_longframe", "long stack frames (not 68000) if not 0"},
            {0x5A0, "_p_cookies", "cookie jar pointer"},
            {0x5A4, "_ramtop", "top of TT-RAM, 0 if none"},
            {0x5A8, "_ramvalid", "ramtop valid if $1357BD13"},
            {0x5AC, "_bell_hook", "system bell routine"},
            {0x5B0, "_kcl_hook", "key click routine"},
        };
        std::vector<SystemVariable> out;
        const std::size_t n = sizeof rows / sizeof rows[0];
        for (std::size_t i = 0; i < n; ++i) {
            uint32_t bytes = i + 1 < n ? rows[i + 1].addr - rows[i].addr : 4u;
            if (!std::strcmp(rows[i].name, "_proc_stk")) bytes = 32;
            out.push_back({rows[i].addr, bytes, rows[i].name, rows[i].what});
        }
        return out;
    }();
    return v;
}

const SystemVariable* systemVariableAt(uint32_t off) {
    const auto& v = systemVariables();
    auto it = std::upper_bound(v.begin(), v.end(), off,
                               [](uint32_t o, const SystemVariable& s) { return o < s.addr; });
    if (it == v.begin()) return nullptr;
    --it;
    return off < it->addr + it->bytes ? &*it : nullptr;
}

// =============================================================================
//  Repère vidéo
// =============================================================================
ScreenGeometry stScreenGeometry(uint32_t base, int mode, int lineWidthWords, int hscroll, bool prefetch) {
    // [B] Atari ST Hardware Specification (Atari Corp., 1985), § Video Display :
    //     plans entrelacés par mots, 4 / 2 / 1 mots par groupe de 16 pixels,
    //     160 / 160 / 80 octets par ligne, 200 / 200 / 400 lignes.
    ScreenGeometry g;
    mode = std::clamp(mode, 0, 2);
    g.base = base;
    g.planes = mode == 2 ? 1 : mode == 1 ? 2 : 4;
    const uint32_t bpl = mode == 2 ? 80u : 160u;
    g.lines = mode == 2 ? 400 : 200;
    // Scroll fin STE ($FF8264/65) et LINEWID ($FF820F) : même modèle que le Shifter
    // de NeoST (Shifter::decodeLineIndices, scrollCounterAdvance).
    // [D] Hatari video.c:3850-3856 @ 36a8acf0 (mono : +1 mot si scroll, puis
    //     LineWidth*2), :4182-4183 et :4216-4217 (couleur : +2 ou +4 mots avec le
    //     prefetch de $FF8265, rien avec $FF8264).
    const int scroll = hscroll & 15;
    uint32_t extra = 0;
    if (scroll) extra = mode == 2 ? 2u : prefetch ? (mode == 1 ? 4u : 8u) : 0u;
    g.fetchBytes = bpl + extra;
    g.strideBytes = g.fetchBytes + 2u * uint32_t(std::max(0, lineWidthWords));
    // Décalage des pixels : avec prefetch (et en mono) la ligne part à gauche de
    // `scroll` pixels ; sans prefetch l'affichage démarre 16 pixels plus tard.
    g.shiftPx = !scroll ? 0 : (prefetch || mode == 2) ? -scroll : 16 - scroll;
    // [F] Inconnu assumé : bordures ouvertes (overscan), changements de base ou
    //     de LINEWID en cours de trame, modes TT et Videl (Falcon, dont le mode
    //     16 bits sans plans). Le paramètre de pas suffit aux modes TT en plans
    //     (ScreenGeometry à la main) ; le reste demande le compteur vidéo réel de
    //     chaque ligne. Tranché par : un relevé ligne à ligne du compteur.
    return g;
}

CellSpan screenCells(const ScreenGeometry& g, uint64_t ramBytes) {
    CellSpan s;
    if (g.lines <= 0 || !g.fetchBytes || g.base >= ramBytes) return s;
    const uint64_t endByte = std::min<uint64_t>(
        ramBytes, uint64_t(g.base) + uint64_t(g.lines - 1) * g.strideBytes + g.fetchBytes);
    s.first = g.base >> HeatMap::kCellShift;
    s.end = uint32_t(std::min<uint64_t>(0xFFFFFFFFu, (endByte + HeatMap::kCellMask) >> HeatMap::kCellShift));
    return s;
}

ScreenSpot screenSpot(const ScreenGeometry& g, uint32_t cell) {
    ScreenSpot s;
    const uint64_t off = uint64_t(cell) << HeatMap::kCellShift;
    if (off < g.base || !g.strideBytes || g.planes <= 0) return s;
    const uint64_t d = off - g.base;
    const uint64_t line = d / g.strideBytes;
    if (line >= uint64_t(std::max(0, g.lines))) return s;
    const uint32_t in = uint32_t(d % g.strideBytes);
    s.line = int(line);
    if (in >= g.fetchBytes) { s.skipped = true; return s; }
    const int word = int(in >> 1);
    s.shown = true;
    s.block = word / g.planes;
    s.plane = word % g.planes;
    s.x0 = s.block * 16 + g.shiftPx;
    return s;
}

uint32_t spotCell(const ScreenGeometry& g, int line, int block, int plane) {
    const uint64_t off = uint64_t(g.base) + uint64_t(line) * g.strideBytes
                       + (uint64_t(block) * uint64_t(g.planes) + uint64_t(plane)) * 2u;
    return uint32_t(off >> HeatMap::kCellShift);
}


// =============================================================================
//  Fenêtre du débogueur (lot 3)
// =============================================================================
uint32_t gridStep(double pxPerUnit, double minPx) {
    if (!(pxPerUnit > 0)) return 1u << 30;
    uint32_t s = 1;
    while (double(s) * pxPerUnit < minPx && s < (1u << 30)) s <<= 1;
    return s;
}

bool darkInkOn(uint32_t argb) {
    const unsigned r = (argb >> 16) & 0xFFu, g = (argb >> 8) & 0xFFu, b = argb & 0xFFu;
    return (299u * r + 587u * g + 114u * b) / 1000u >= 128u;
}

double readableZoom(double charW, double lineH, int chars) {
    const double need = std::max(double(std::max(chars, 1)) * charW + 4.0, lineH + 2.0);
    return std::clamp(need, 1.0, kMaxPixelsPerCell);
}

std::string ageText(uint32_t stamp, uint32_t now, int64_t frameCycles, int64_t cpuHz) {
    if (!stamp) return "never";
    if (frameCycles <= 0) frameCycles = 313 * 512;
    if (cpuHz <= 0) cpuHz = 8021247;     // horloge PAL du ST, cf. core/Pacing.hpp
    const uint64_t age = now > stamp ? uint64_t(now - stamp) : 0u;
    const uint64_t cycles = age << HeatMap::kClockShift;
    char buf[32];
    if (cycles < uint64_t(frameCycles)) return "now";
    const uint64_t frames = cycles / uint64_t(frameCycles);
    if (frames < 100) {
        std::snprintf(buf, sizeof buf, "%llu fr ago", static_cast<unsigned long long>(frames));
        return buf;
    }
    const double s = double(cycles) / double(cpuHz);
    if (s < 100.0) std::snprintf(buf, sizeof buf, "%.1f s ago", s);
    else std::snprintf(buf, sizeof buf, "%llu s ago", static_cast<unsigned long long>(s));
    return buf;
}

bool parseHexAddress(std::string_view text, uint32_t& out) {
    constexpr std::string_view whitespace = " \t\r\n\f\v";
    const std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) return false;
    text = text.substr(first, text.find_last_not_of(whitespace) - first + 1);
    if (!text.empty() && text.front() == '$') text.remove_prefix(1);
    else if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text.remove_prefix(2);
    if (text.empty() || text.size() > 8) return false;
    uint32_t v = 0;
    for (char ch : text) {
        unsigned d;
        if (ch >= '0' && ch <= '9') d = unsigned(ch - '0');
        else if (ch >= 'a' && ch <= 'f') d = unsigned(ch - 'a' + 10);
        else if (ch >= 'A' && ch <= 'F') d = unsigned(ch - 'A' + 10);
        else return false;
        v = (v << 4) | d;
    }
    out = v;
    return true;
}

ExportType exportType(std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    const std::size_t start = slash == std::string::npos ? 0 : slash + 1;
    const std::string_view name = std::string_view(path).substr(start);
    if (name.empty() || name == "." || name == "..") return ExportType::Unknown;
    const std::size_t dot = name.find_last_of('.');
    if (dot == std::string_view::npos || dot == 0) {       // « .bashrc » n'a pas d'extension
        path += ".png";
        return ExportType::Png;
    }
    std::string ext(name.substr(dot + 1));
    for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (ext == "png") return ExportType::Png;
    if (ext == "ppm") return ExportType::Ppm;
    return ExportType::Unknown;
}

int64_t wheelRows(float delta, float& rest) {
    if (!std::isfinite(delta) || !std::isfinite(rest)) { rest = 0.0f; return 0; }
    if ((delta > 0.0f && rest < 0.0f) || (delta < 0.0f && rest > 0.0f)) rest = 0.0f;
    const double total = std::clamp(double(rest) + double(delta), -1.0e6, 1.0e6);
    const int64_t rows = int64_t(total);            // vers zéro
    rest = float(total - double(rows));
    return rows;
}

CellRef stepCell(const Layout& l, CellRef c, int dx, int dy) {
    if (!c.valid()) return c;
    if (c.column < 0 || c.column >= int(l.columns.size())) return c;
    const int64_t rows = l.bottomUp ? -int64_t(dy) : int64_t(dy);
    const int64_t width = l.columns[std::size_t(c.column)].rowCells;
    const int64_t n = int64_t(c.cell) + int64_t(dx) + rows * width;
    if (n < 0 || n > UINT32_MAX) return c;
    CellRef next = relocateCell(l, {c.column, c.region, uint32_t(n)});
    if (next.valid()) return next;
    if (dx != 0 || dy == 0 || c.column >= int(l.columns.size())) return c;
    const Column& col = l.columns[c.column];
    for (int i = 0; i < col.segs; ++i) {
        const Segment& seg = col.seg[i];
        if (seg.region != c.region || !seg.contains(c.cell)) continue;
        // La dernière ligne peut être incomplète. Le mouvement vertical y garde
        // la cellule la plus proche quand la colonne demandée n'existe pas.
        const int64_t last = int64_t(seg.firstCell) + seg.cells - 1;
        if (n > last && n - seg.firstCell < int64_t(seg.rows) * width)
            return {c.column, c.region, uint32_t(last)};
        break;
    }
    return c;
}

std::vector<CanvasPoint> segmentOutline(const Layout& l, const Column& col, const Segment& seg,
                                        uint32_t lo, uint32_t hi) {
    std::vector<CanvasPoint> pts;
    if (!seg.cells || lo > hi || hi < seg.firstCell || lo >= seg.firstCell + seg.cells) return pts;
    lo = std::max(lo, seg.firstCell) - seg.firstCell;
    hi = std::min(hi - seg.firstCell, seg.cells - 1);
    const uint32_t W = uint32_t(col.rowCells);
    const uint32_t rowA = lo / W, colA = lo % W, rowB = hi / W, colB = hi % W + 1;
    auto at = [&](uint32_t u, uint32_t v) {
        const CanvasPoint p{col.x + double(u), rowEdge(l, col, seg.row0 + v)};
        if (pts.empty() || pts.back().x != p.x || pts.back().y != p.y) pts.push_back(p);
    };
    if (rowA == rowB) {
        at(colA, rowA); at(colB, rowA); at(colB, rowA + 1); at(colA, rowA + 1);
    } else {
        at(colA, rowA); at(W, rowA); at(W, rowB); at(colB, rowB);
        at(colB, rowB + 1); at(0, rowB + 1); at(0, rowA + 1); at(colA, rowA + 1);
    }
    if (pts.size() > 1 && pts.front().x == pts.back().x && pts.front().y == pts.back().y) pts.pop_back();
    // Sommets alignés (lignes entières, début ou fin de ligne) : retirés, le polygone
    // garde ses seuls coins.
    for (bool again = true; again && pts.size() > 4;) {
        again = false;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const CanvasPoint& a = pts[(i + pts.size() - 1) % pts.size()];
            const CanvasPoint& b = pts[i];
            const CanvasPoint& c = pts[(i + 1) % pts.size()];
            if ((a.x == b.x && b.x == c.x) || (a.y == b.y && b.y == c.y)) {
                pts.erase(pts.begin() + std::ptrdiff_t(i));
                again = true;
                break;
            }
        }
    }
    return pts;
}

std::vector<CanvasPoint> rangeOutline(const Layout& l, Region r, uint32_t lo, uint32_t hi) {
    for (const Column& col : l.columns)
        for (int i = 0; i < col.segs; ++i)
            if (col.seg[i].region == r) {
                auto points = segmentOutline(l, col, col.seg[i], lo, hi);
                if (!points.empty()) return points;
            }
    return {};
}

std::vector<PageSpan> visiblePages(const Layout& l, const Transform& t, double w, double h) {
    std::vector<PageSpan> v;
    for (std::size_t ci = 0; ci < l.columns.size(); ++ci) {
        const VisibleSpan span = visibleSpan(l, t, w, h, int(ci));
        if (!span.any) continue;
        const Column& c = l.columns[ci];
        const uint64_t W = uint64_t(c.rowCells);
        for (int s = 0; s < c.segs; ++s) {
            const Segment& g = c.seg[s];
            const uint32_t a = std::max(span.row0, g.row0), b = std::min(span.row1, g.row0 + g.rows);
            if (b <= a) continue;
            const uint64_t c0 = uint64_t(a - g.row0) * W;
            const uint64_t c1 = std::min<uint64_t>(uint64_t(b - g.row0) * W, g.cells);
            if (c1 <= c0) continue;
            v.push_back({g.region, uint32_t((g.firstCell + c0) / kCellsPerPage), uint32_t((g.firstCell + c1 - 1) / kCellsPerPage + 1)});
        }
    }
    std::sort(v.begin(), v.end(), [](const PageSpan& a, const PageSpan& b) {
        return a.region != b.region ? a.region < b.region : a.first < b.first;
    });
    std::vector<PageSpan> merged;
    for (const PageSpan& p : v) {
        if (!merged.empty() && merged.back().region == p.region && p.first <= merged.back().end)
            merged.back().end = std::max(merged.back().end, p.end);
        else merged.push_back(p);
    }
    return merged;
}

void glowBounds(const ColumnImage& img, int gw, int gh, double& x0, double& y0, double& x1, double& y1) {
    const double tw = (img.x1 - img.x0) / double(std::max(1, gw));
    const double th = (img.y1 - img.y0) / double(std::max(1, gh));
    x0 = img.x0 - tw; x1 = img.x1 + tw;
    y0 = img.y0 - th; y1 = img.y1 + th;
}

uint32_t cumulativeReference(uint32_t maxCount) {
    if (!maxCount) return 0;
    if (!(maxCount & (maxCount - 1))) return maxCount;
    if (maxCount > 0x80000000u) return 0xFFFFFFFFu;
    return 1u << (32 - __builtin_clz(maxCount));
}

uint32_t pagesMaxCount(const HeatMap& heat, Region r, uint8_t show, const std::vector<uint32_t>& pages) {
    uint32_t most = 0;
    for (uint32_t pi : pages) {
        const HeatMap::Page* p = heat.page(r, pi);
        if (!p || !p->detail) continue;
        for (int k = 0; k < kKinds; ++k) {
            if (!shows(show, k) || !p->last[k]) continue;
            const uint32_t* c = p->detail->count[k];
            for (uint32_t i = 0; i < kCellsPerPage; ++i) most = std::max(most, c[i]);
        }
    }
    return most;
}

// =============================================================================
//  Navigation et inspection (lot 4)
// =============================================================================
bool hotterThan(const HotCell& a, const HotCell& b) {
    if (a.count != b.count) return a.count > b.count;
    if (a.region != b.region) return a.region < b.region;
    return a.cell < b.cell;
}

void HotList::restart() {
    for (auto& h : heap_) h.clear();
    region_ = 0;
    slot_ = 0;
}

bool HotList::step(const HeatMap& heat, std::size_t pageBudget) {
    if (heat.countEpoch() != epoch_) {
        for (auto& p : pub_) p.clear();
        ready_ = false;
        restart();
        epoch_ = heat.countEpoch();
    }
    if (!heat.detail()) return false;
    std::size_t used = 0;
    // Le tas de chaque type : sa tête est la MOINS chaude des n retenues.
    auto offer = [this](std::vector<HotCell>& h, const HotCell& c) {
        if (int(h.size()) < n_) {
            h.push_back(c);
            std::push_heap(h.begin(), h.end(), hotterThan);
        } else if (hotterThan(c, h.front())) {
            std::pop_heap(h.begin(), h.end(), hotterThan);
            h.back() = c;
            std::push_heap(h.begin(), h.end(), hotterThan);
        }
    };
    while (region_ < kRegions) {
        const Region r = Region(region_);
        const std::size_t slots = heat.pageSlots(r);
        for (; slot_ < slots; ++slot_) {
            const HeatMap::Page* p = heat.page(r, slot_);
            if (!p) continue;
            if (pageBudget && used >= pageBudget) return false;
            ++used;
            ++scanned_;
            if (!p->detail) continue;
            const uint32_t base = uint32_t(slot_) * kCellsPerPage;
            for (int k = 0; k < kKinds; ++k) {
                if (!p->last[k]) continue;
                std::vector<HotCell>& h = heap_[k];
                const uint32_t* cnt = p->detail->count[k];
                for (uint32_t i = 0; i < kCellsPerPage; ++i) {
                    const uint32_t v = cnt[i];
                    // Seuil : le tas plein ne prend qu'un compte STRICTEMENT plus grand que
                    // sa tête — à compte égal, la cellule parcourue plus tôt (région ou
                    // cellule plus basse) l'emporte déjà.
                    if (!v || (int(h.size()) == n_ && v <= h.front().count)) continue;
                    offer(h, HotCell{r, base + i, v});
                }
            }
        }
        ++region_;
        slot_ = 0;
    }
    for (int k = 0; k < kKinds; ++k) {
        pub_[k] = heap_[k];
        std::sort(pub_[k].begin(), pub_[k].end(), hotterThan);
    }
    ++passes_;
    ready_ = true;
    restart();
    return true;
}

std::vector<HotCell> hottest(const HeatMap& heat, int kind, int n) {
    HotList l(n);
    l.step(heat, 0);
    return l.top(kind);
}

CellRange spanCells(CellRef a, CellRef b) {
    CellRange r;
    if (!a.valid() || !b.valid() || a.region != b.region) return r;
    r.valid = true;
    r.region = a.region;
    r.lo = std::min(a.cell, b.cell);
    r.hi = std::max(a.cell, b.cell);
    return r;
}

RangeSummary summarizeRange(const HeatMap& heat, const CellRange& rg) {
    RangeSummary s;
    if (!rg.valid || rg.hi < rg.lo) return s;
    s.cells = rg.cells();
    const uint32_t p0 = rg.lo / kCellsPerPage, p1 = rg.hi / kCellsPerPage;
    for (uint32_t pi = p0; pi <= p1; ++pi) {
        const HeatMap::Page* p = heat.page(rg.region, pi);
        if (!p) continue;
        if (!(p->last[0] | p->last[1] | p->last[2] | p->last[3])) continue;
        const uint32_t c0 = pi == p0 ? rg.lo % kCellsPerPage : 0;
        const uint32_t c1 = pi == p1 ? rg.hi % kCellsPerPage : kCellsPerPage - 1;
        for (uint32_t c = c0; c <= c1; ++c) {
            bool any = false;
            for (int k = 0; k < kKinds; ++k) {
                if (!p->last[k] || !p->stamp[k][c]) continue;
                ++s.touched[k];
                any = true;
                if (p->detail) s.counts[k] += p->detail->count[k][c];
            }
            if (any) ++s.anyTouched;
        }
    }
    return s;
}

std::vector<WatchSpan> watchSpans(const MemoryMap& map, const CellRange& rg) {
    std::vector<WatchSpan> v;
    const RegionSpan& s = map[rg.region];
    if (!rg.valid || !s.bytes) return v;
    const uint64_t first = uint64_t(rg.lo) << HeatMap::kCellShift;
    const uint64_t last = std::min<uint64_t>((uint64_t(rg.hi) << HeatMap::kCellShift) + HeatMap::kCellMask,
                                             uint64_t(s.bytes) - 1);
    if (first > last) return v;
    // Décalages [a, b] de la région → adresses CPU ; la cartouche coupée en deux
    // fenêtres (s.half) donne deux intervalles.
    auto put = [&](uint64_t a, uint64_t b) {
        const uint32_t lo = cellAddress(map, rg.region, uint32_t(a >> HeatMap::kCellShift)) + uint32_t(a & HeatMap::kCellMask);
        v.push_back(WatchSpan{lo, lo + uint32_t(b - a)});
    };
    if (s.half && first < s.half && last >= s.half) {
        put(first, s.half - 1);
        put(s.half, last);
    } else {
        put(first, last);
    }
    return v;
}

CellRef relocateCell(const Layout& l, CellRef c) {
    CellRef out;
    if (!c.valid()) return out;
    for (std::size_t i = 0; i < l.columns.size(); ++i)
        for (int s = 0; s < l.columns[i].segs; ++s)
            if (l.columns[i].seg[s].region == c.region && l.columns[i].seg[s].contains(c.cell)) {
                out = c;
                out.column = int(i);
                return out;
            }
    return out;
}

void NavHistory::jumped(const NavSpot& from) {
    back_.push_back(from);
    if (back_.size() > cap_) back_.erase(back_.begin());
    fwd_.clear();
}

bool NavHistory::back(const NavSpot& here, NavSpot& out) {
    if (back_.empty()) return false;
    out = back_.back();
    back_.pop_back();
    fwd_.push_back(here);
    if (fwd_.size() > cap_) fwd_.erase(fwd_.begin());
    return true;
}

bool NavHistory::forward(const NavSpot& here, NavSpot& out) {
    if (fwd_.empty()) return false;
    out = fwd_.back();
    fwd_.pop_back();
    back_.push_back(here);
    if (back_.size() > cap_) back_.erase(back_.begin());
    return true;
}

bool minimapWanted(const Layout& l, const Transform& v, double w, double h) {
    if (l.columns.empty() || !(w > 0) || !(h > 0) || !(v.sx > 0) || !(v.sy > 0)) return false;
    // Une demi-cellule de tolérance : l'arrondi du cadrage ne compte pas pour un zoom.
    return w / v.sx < l.width - 0.5 || h / v.sy < l.height - 0.5;
}

Minimap placeMinimap(const Layout& l, double w, double h, bool fill, double frac, double maxPx,
                     double margin, bool haveSel, double selX, double selY) {
    Minimap m;
    if (l.columns.empty() || !(l.width > 0) || !(l.height > 0) || !(w > 0) || !(h > 0)) return m;
    double mw = w * frac, mh = h * frac;
    if (!fill) {
        const double s = std::min(mw / l.width, mh / l.height);
        mw = l.width * s;
        mh = l.height * s;
    }
    if (maxPx > 0 && std::max(mw, mh) > maxPx) {
        const double s = maxPx / std::max(mw, mh);
        mw *= s;
        mh *= s;
    }
    mw = std::floor(mw);
    mh = std::floor(mh);
    if (mw < kMinimapMinPx || mh < kMinimapMinPx || mw + 2 * margin > w || mh + 2 * margin > h) return m;
    m.shown = true;
    m.t = fit(l, mw, mh, fill);
    // Quelques pixels de marge autour de la sélection : son cadre (≥ 9 px) reste entier.
    constexpr double kSlack = 8.0;
    for (int corner = 0; corner < 4; ++corner) {
        const double x0 = (corner & 1) ? margin : w - margin - mw;
        const double y0 = corner < 2 ? h - margin - mh : margin;
        const bool covers = haveSel && selX >= x0 - kSlack && selX < x0 + mw + kSlack
                         && selY >= y0 - kSlack && selY < y0 + mh + kSlack;
        if (!covers || corner == 0) {
            m.corner = corner;
            m.x0 = x0;
            m.y0 = y0;
            m.x1 = x0 + mw;
            m.y1 = y0 + mh;
            if (!covers) break;
        }
    }
    return m;
}

void minimapFrame(const Minimap& m, const Transform& view, double w, double h,
                  double& x0, double& y0, double& x1, double& y1) {
    const double cx0 = view.panX, cx1 = view.panX + w / view.sx;
    const double cy0 = view.panY, cy1 = view.panY + h / view.sy;
    x0 = std::clamp(m.x0 + m.t.toScreenX(cx0), m.x0, m.x1);
    x1 = std::clamp(m.x0 + m.t.toScreenX(cx1), m.x0, m.x1);
    y0 = std::clamp(m.y0 + m.t.toScreenY(cy0), m.y0, m.y1);
    y1 = std::clamp(m.y0 + m.t.toScreenY(cy1), m.y0, m.y1);
}

bool minimapToCanvas(const Minimap& m, const Layout& l, double px, double py, bool clampInside,
                     double& cx, double& cy) {
    if (!m.shown || !finite(px) || !finite(py)) return false;
    const bool inside = px >= m.x0 && px < m.x1 && py >= m.y0 && py < m.y1;
    if (!inside && !clampInside) return false;
    px = std::clamp(px, m.x0, m.x1);
    py = std::clamp(py, m.y0, m.y1);
    cx = std::clamp(m.t.toCanvasX(px - m.x0), 0.0, l.width);
    cy = std::clamp(m.t.toCanvasY(py - m.y0), 0.0, l.height);
    return true;
}

Transform scaledTransform(const Transform& t, double scale) {
    Transform s = t;
    if (!(scale > 0)) return s;
    s.zoom *= scale;
    s.sx *= scale;
    s.sy *= scale;
    return s;
}

// ---- Repères écrits sur la carte ------------------------------------------------------------
std::vector<AxisLabel> axisLabels(const Layout& l, const Transform& t, double w, double h, int column,
                                  double lineH, int focusSeg, uint32_t focusRow) {
    std::vector<AxisLabel> cand, out;
    if (column < 0 || std::size_t(column) >= l.columns.size() || !(lineH > 0) || h < lineH) return out;
    const Column& col = l.columns[std::size_t(column)];
    const VisibleSpan v = visibleSpan(l, t, w, h, column);
    auto make = [&](int seg, uint32_t row, bool focus, bool atEdge = false) {
        AxisLabel a;
        a.seg = seg;
        a.row = row;
        a.focus = focus;
        const double ya = t.toScreenY(rowEdge(l, col, row)), yb = t.toScreenY(rowEdge(l, col, row + 1));
        const bool tall = std::fabs(yb - ya) >= lineH;
        a.tick = tall ? (ya + yb) * 0.5 : ya;
        if (atEdge) a.tick = std::clamp(a.tick, 0.0, h);
        else if (a.tick < 0 || a.tick > h) return;          // trait hors de la vue
        const double ideal = tall ? (ya + yb - lineH) * 0.5 : ya - lineH * 0.5;
        a.y = std::clamp(ideal, 0.0, h - lineH);
        a.moved = a.y != ideal;
        cand.push_back(a);
    };
    if (focusSeg >= 0 && focusSeg < col.segs) make(focusSeg, focusRow, true);
    if (v.any) {
        const uint32_t step = gridStep(t.sy, lineH * 1.6);
        for (int s = 0; s < col.segs; ++s) {
            const Segment& g = col.seg[s];
            if (!g.rows) continue;
            // Une ligne de marge de chaque côté : le trait d'une ligne à peine hors de
            // la partie visible peut encore tomber dans la vue (frontière basse).
            const uint32_t r0 = std::max(v.row0 ? v.row0 - 1 : 0u, g.row0);
            const uint32_t r1 = std::min(v.row1 + 1, g.row0 + g.rows);
            if (r1 <= r0) continue;
            for (uint64_t r = g.row0 + uint64_t((r0 - g.row0) + step - 1) / step * step; r < r1; r += step)
                if (!(focusSeg == s && uint32_t(r) == focusRow)) make(s, uint32_t(r), false);
        }
    }
    // Au bord d'un intervalle, une portion de mémoire peut être visible sans
    // qu'aucune graduation de la grille ne tombe dans cette portion.
    if (v.any && cand.empty()) {
        for (int i = 0; i < col.segs && cand.empty(); ++i) {
            const Segment& seg = col.seg[i];
            const uint32_t first = std::max(v.row0, seg.row0);
            if (first < std::min(v.row1, seg.row0 + seg.rows)) make(i, first, false, true);
        }
    }
    // Repère, puis à leur place, puis rentrées ; à priorité égale, l'ordre des lignes.
    std::stable_sort(cand.begin(), cand.end(), [](const AxisLabel& a, const AxisLabel& b) {
        const int pa = a.focus ? 0 : a.moved ? 2 : 1, pb = b.focus ? 0 : b.moved ? 2 : 1;
        return pa < pb;
    });
    for (const AxisLabel& a : cand) {
        bool clash = false;
        for (const AxisLabel& b : out) clash = clash || std::fabs(a.y - b.y) < lineH + kAxisLabelGap;
        if (!clash) out.push_back(a);
    }
    std::sort(out.begin(), out.end(), [](const AxisLabel& a, const AxisLabel& b) { return a.y < b.y; });
    return out;
}

bool placeTag(double ideal, double rangeTop, double rangeBot, double viewTop, double viewBot, double lineH,
              double& y) {
    if (rangeTop > rangeBot) std::swap(rangeTop, rangeBot);
    if (viewBot - viewTop < lineH || rangeBot <= viewTop || rangeTop >= viewBot) return false;
    double lo = viewTop, hi = viewBot - lineH;
    // Dans la plage si la partie visible a la hauteur du texte.
    const double rLo = std::max(rangeTop, viewTop), rHi = std::min(rangeBot, viewBot) - lineH;
    if (rHi >= rLo) { lo = rLo; hi = rHi; }
    y = std::clamp(ideal, lo, hi);
    return true;
}

MapKey mapKeyForChar(uint32_t ch) {
    switch (ch) {
        case '+': case '=': return MapKey::ZoomIn;
        case '-': return MapKey::ZoomOut;
        case 'c': case 'C': return MapKey::Clear;
        case 'g': case 'G': return MapKey::GoTo;
        default: return MapKey::None;
    }
}

uint32_t minimapColor(const HeatCell& c) {
    if (c.flags & kVoid) return 0;
    HeatCell b = c;
    for (int k = 0; k < kKinds; ++k)
        if (b.k[k]) b.k[k] = uint8_t(kMiniFloor + unsigned(b.k[k]) * (255u - kMiniFloor) / 255u);
    b.bg = uint8_t(std::min(255u, unsigned(b.bg) + kMiniBgLift));
    return composeColor(b, false);
}

void boostMinimap(ColumnImage& img) {
    if (img.w <= 0 || img.cells.size() < std::size_t(img.w) * std::size_t(img.h) || img.px.size() < img.cells.size()) return;
    const int r0 = std::clamp(img.dirty0, 0, img.h), r1 = std::clamp(img.dirty1, 0, img.h);
    for (std::size_t i = std::size_t(r0) * std::size_t(img.w); i < std::size_t(r1) * std::size_t(img.w); ++i)
        img.px[i] = minimapColor(img.cells[i]);
}

}  // namespace neost::heatview
