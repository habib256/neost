// Carte de chaleur des accès mémoire (core/HeatMapView.hpp), lot 2 : le dessin.
// Logique pure, sans ROM : fondu et trace, niveaux cumulés, palette à la valeur
// exacte, réduction (partition entière, accès isolé jamais perdu), fond sans
// moiré, allers-retours écran ↔ cellule ↔ adresse, zoom, saut des pages froides,
// repère vidéo, options, dimensionnement 14 Mo + 16 Mo.
//
// Lot 3 (fenêtre du débogueur) : recomposition partielle identique à la complète,
// tampons réutilisés, règles de la fenêtre (grille, encre, âges, saisie, sélection,
// contours, pages visibles), copie figée, cycle de vie de la session (attache,
// détache, effacement au réaffichage, reset et reconfiguration).
//
// Banc chronométré (hors palier, non vérifiant) : NEOST_HEATVIEW_BENCH=1
// ./build/neost-selftest imprime les temps de composition ; avec en plus
// NEOST_HEATVIEW_ROM=<tos.img>, le débit d'une machine EmuTOS sans carte, carte
// attachée par la session, puis la session fermée.
#include "core/HeatMapView.hpp"
#include "core/HeatSession.hpp"
#include "core/Machine.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
using namespace neost::heatview;
using R = HeatMap::Region;

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* label) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "[heatview] FAIL: %s\n", label); }
}

constexpr int64_t kPalFrame = 313 * 512;

// Une carte mémoire d'une seule région de ST-RAM (une colonne, pas de gouttière
// à droite) : le banc d'essai de la réduction et du fond.
MemoryMap stOnly(uint32_t bytes, const uint8_t* data = nullptr) {
    MemoryMap m;
    m[R::StRam].bytes = bytes;
    m[R::StRam].data = data;
    m[R::StRam].dataBytes = data ? bytes : 0;
    return m;
}

ComposeParams params(const HeatMap& heat, const MemoryMap& map, const Layout& l, const LevelTable& lv,
                     const Transform& t, double w, double h) {
    ComposeParams p;
    p.heat = &heat;
    p.map = &map;
    p.layout = &l;
    p.levels = &lv;
    p.t = t;
    p.viewW = w;
    p.viewH = h;
    p.now = heat.lastStamp();
    return p;
}

// ---- Niveaux ---------------------------------------------------------------------
void testLevels() {
    check(horizonStamps(25, kPalFrame) == 25u * 313u, "PAL horizon = 25 frames x 313 lines");
    check(horizonStamps(1, 0) == 313u, "frameCycles <= 0 falls back to PAL");
    check(horizonStamps(0, kPalFrame) == horizonStamps(1, kPalFrame), "fade clamps to 1 frame");
    check(horizonStamps(99999, kPalFrame) == horizonStamps(1500, kPalFrame), "fade clamps to 1500 frames");
    check(horizonStamps(1500, 501 * 224) == 328782u, "mono horizon rounds up");

    LevelTable lv;
    check(lv.configure(25, kPalFrame, true), "first configure builds");
    check(!lv.configure(25, kPalFrame, true), "same settings: no rebuild");
    check(lv.rebuilds() == 1, "one build so far");
    const uint32_t h = lv.horizon(), now = 100000;
    check(lv.level(0, now) == 0, "never touched = 0");
    check(lv.level(now, now) == 255, "age 0 = 255");
    check(lv.level(now + 5, now) == 255, "stamp after now = age 0");
    check(lv.level(now - (h - 1), now) == LevelTable::kFloor, "last age in the horizon = floor");
    check(lv.level(now - h, now) == LevelTable::kTrail, "beyond the horizon = trail");
    bool mono = true, floor = true;
    for (uint32_t age = 1; age < h + 10; ++age) {
        mono = mono && lv.level(now - age, now) <= lv.level(now - age + 1, now);
        if (age < h) floor = floor && lv.level(now - age, now) >= LevelTable::kFloor;
    }
    check(mono, "fade is non-increasing with age");
    check(floor, "an access in the horizon stays at or above the floor");
    check(LevelTable::kTrail < LevelTable::kFloor, "trail sits below the fade floor");
    check(lv.configure(25, kPalFrame, false), "trail change rebuilds");
    check(lv.level(now - h, now) == 0, "trail off: beyond the horizon = 0");
    check(lv.configure(25, 263 * 508, false), "frame length change rebuilds");
    check(lv.configure(50, 263 * 508, false), "fade change rebuilds");
    check(lv.rebuilds() == 4, "four builds");

    check(cumulativeLevel(0, 100) == 0 && cumulativeLevel(5, 0) == 0, "cumulative: zero count or max = 0");
    check(cumulativeLevel(1, 1) == 255 && cumulativeLevel(777, 777) == 255, "cumulative: the max = 255");
    check(cumulativeLevel(1, (1u << 20) - 1) == 65, "cumulative: log2(2)/log2(2^20) above the floor");
    bool cmono = true;
    for (uint32_t c = 2; c <= 5000; ++c) cmono = cmono && cumulativeLevel(c, 5000) >= cumulativeLevel(c - 1, 5000);
    check(cmono && cumulativeLevel(1, 5000) >= kCumFloor, "cumulative: monotone, floor kept");
    check(cumulativeLevel(0xFFFFFFFFu, 0xFFFFFFFFu) == 255, "cumulative: saturated counts");
}

// ---- Palette -----------------------------------------------------------------------
void testPalette() {
    HeatCell c;
    check(composeColor(c, true) == 0xFF090A0Du, "empty cell = dim cool background");
    check(wordLuma(0) == 0 && wordLuma(1) == 27 && wordLuma(0xFFFF) == 72 && wordLuma(0x8001) == 30,
          "word luma from its bits set");
    c.k[HeatMap::Write] = 255;
    check(composeColor(c, false) == 0xFFFF1A1Du, "write, cumulative: red saturated, others dim");
    check(composeColor(c, true) == 0xFFFF6365u, "write, recent: flash toward white");
    c.k[HeatMap::Read] = 255;
    check(composeColor(c, false) == 0xFFFF5AFFu, "read + write = magenta");
    c.k[HeatMap::Exec] = 255;
    c.k[HeatMap::Master] = 255;
    check(composeColor(c, false) == 0xFFFFFFFFu, "four kinds saturate to white, nothing wraps");
    HeatCell d;
    d.k[HeatMap::Write] = 232;
    check(composeColor(d, true) == composeColor(d, false), "no flash at level 232");
    d.k[HeatMap::Write] = 233;
    check(composeColor(d, true) != composeColor(d, false), "flash from level 233");
    HeatCell v;
    v.flags = kVoid;
    v.k[0] = 255;
    check(composeColor(v, true) == 0 && glowColor(v) == 0, "void cell is transparent");
    HeatCell g;
    g.k[HeatMap::Exec] = 200;
    check(glowColor(g) == 0, "no glow at level 200");
    g.k[HeatMap::Exec] = 255;
    check(glowColor(g) == 0xFF10E040u, "glow of a fresh exec = its hue, alpha full");
    // Lueur au quart, bord transparent.
    std::vector<HeatCell> cells(16 * 8);
    cells[3 * 16 + 9].k[HeatMap::Write] = 255;
    std::vector<uint32_t> glow;
    int gw = 0, gh = 0;
    glowImage(cells.data(), 16, 8, glow, gw, gh);
    check(gw == 4 && gh == 2 && glow.size() == 6u * 4u, "glow at a quarter, one texel of border");
    bool border = true;
    for (int x = 0; x < 6; ++x) border = border && glow[std::size_t(x)] == 0 && glow[std::size_t(3 * 6 + x)] == 0;
    for (int y = 0; y < 4; ++y) border = border && glow[std::size_t(y * 6)] == 0 && glow[std::size_t(y * 6 + 5)] == 0;
    check(border, "glow border transparent");
    check(glow[std::size_t(1 * 6 + 3)] == glowColor(cells[3 * 16 + 9]), "glow keeps an isolated hot cell");
}

// ---- Réduction ---------------------------------------------------------------------
void testAxisPartition() {
    // Toutes les largeurs réduites d'une étendue de N cellules : partition entière,
    // pixels jamais vides, bornes extrêmes exactes.
    const int N = 97;
    bool ok = true;
    for (int w = 1; w < N; ++w) {
        const Axis a = makeAxis(0, N, 0, double(w) / N, w);
        ok = ok && a.pooled && a.count() == w && a.bounds.front() == 0 && a.bounds.back() == N;
        for (int i = 0; i < a.count(); ++i) ok = ok && a.bounds[std::size_t(i) + 1] > a.bounds[std::size_t(i)];
    }
    check(ok, "pooled axis: integer partition at every reduced width");
    // Panoramique et échelle quelconques : bornes contiguës et croissantes.
    bool ok2 = true;
    for (int s = 1; s < 40; ++s)
        for (int pan = -30; pan < 200; pan += 7) {
            const double scale = s / 41.0;
            const Axis a = makeAxis(10, 310, pan + 0.37, scale, 64);
            for (std::size_t i = 1; i < a.bounds.size(); ++i) ok2 = ok2 && a.bounds[i] >= a.bounds[i - 1];
            if (a.count()) ok2 = ok2 && a.bounds.front() >= 10 && a.bounds.back() <= 310;
            // Intérieur : un pixel contient au moins une cellule.
            for (int i = 1; i + 1 < a.count(); ++i)
                ok2 = ok2 && a.bounds[std::size_t(i) + 1] > a.bounds[std::size_t(i)];
        }
    check(ok2, "pooled axis: contiguous bounds under any pan and scale");
    const Axis n = makeAxis(0, 100, 10.5, 4.0, 40);
    check(!n.pooled && n.bounds.front() == 10 && n.bounds.back() == 21 && n.count() == 11
          && n.s0 == -2.0 && n.s1 == 42.0, "native axis: one texel per visible cell");
}

// Une cellule chaude isolée reste visible à toutes les largeurs réduites d'une ligne,
// dans le pixel dont la partition la contient — et dans aucun autre.
void testIsolatedCellSurvives() {
    const int W = 64;
    const MemoryMap map = stOnly(W * 2);
    Options o;
    o.rowCells = W;
    const Layout l = makeLayout(map, o);
    check(l.columns.size() == 1 && l.height == 1.0 && l.columns[0].x == 8.0, "one 64-cell row, gutter 8");
    LevelTable lv;
    lv.configure(25, kPalFrame, true);
    bool seen = true, single = true, owner = true, filled = true;
    for (int viewW = 2; viewW < int(l.width); ++viewW) {
        const Transform t = fit(l, viewW, 1, true);
        for (int c = 0; c < W; ++c) {
            HeatMap heat;
            heat.setManualClock(4096);
            heat.note(HeatMap::Write, R::StRam, uint32_t(c) * 2, 2);
            const ComposeParams p = params(heat, map, l, lv, t, viewW, 1);
            ColumnImage img;
            composeColumn(p, 0, img);
            int hot = 0, at = -1;
            for (int i = 0; i < img.w; ++i) {
                if (img.cells[std::size_t(i)].k[HeatMap::Write] == 255) { ++hot; at = i; }
                // Un pixel de bord peut ne couvrir que la gouttière et une fraction
                // de la cellule extrême (son centre tombe dans le pixel voisin) : il
                // reste vide, transparent. L'intérieur, jamais.
                if (i > 0 && i + 1 < img.w) filled = filled && !(img.cells[std::size_t(i)].flags & kVoid);
            }
            seen = seen && hot >= 1;
            single = single && hot == 1;
            const Axis ax = makeAxis(l.columns[0].x, l.columns[0].x + W, t.panX, t.sx, viewW);
            if (at >= 0) owner = owner && ax.bounds[std::size_t(at)] - 8 <= c && c < ax.bounds[std::size_t(at) + 1] - 8;
        }
    }
    check(seen, "isolated hot cell visible at every reduced width");
    check(single, "isolated hot cell in exactly one pixel");
    check(owner, "hot pixel is the one whose partition holds the cell");
    check(filled, "no empty pixel inside a fitted row (edges excepted)");

    // Même chose en Y : 16 cellules par ligne, 48 lignes, une ligne chaude.
    const MemoryMap tall = stOnly(16 * 48 * 2);
    Options oy;
    oy.rowCells = 16;
    for (bool up : {true, false}) {
        oy.bottomUp = up;
        const Layout ly = makeLayout(tall, oy);
        bool ys = true;
        for (int viewH = 2; viewH < 48; ++viewH) {
            const Transform t = fit(ly, ly.width, viewH, true);
            for (int r = 0; r < 48; r += 5) {
                HeatMap heat;
                heat.setManualClock(4096);
                heat.note(HeatMap::Read, R::StRam, uint32_t(r * 16 + 7) * 2, 2);
                ColumnImage img;
                composeColumn(params(heat, tall, ly, lv, t, ly.width, viewH), 0, img);
                int hot = 0;
                for (const HeatCell& c : img.cells) hot += c.k[HeatMap::Read] == 255;
                ys = ys && img.pooledY && hot == 1;
            }
        }
        check(ys, up ? "hot row kept in exactly one texel row (bottom-up)"
                     : "hot row kept in exactly one texel row (top-down)");
    }
}

// Fond : motif 0000/FFFF alterné, sans moiré à toute échelle réduite ou lissée.
void testBackgroundNoMoire() {
    const int W = 256, rows = 64;
    std::vector<uint8_t> data(std::size_t(W) * rows * 2);
    for (std::size_t i = 0; i < data.size() / 2; ++i)
        data[2 * i] = data[2 * i + 1] = (i & 1) ? 0xFF : 0x00;
    const MemoryMap map = stOnly(uint32_t(data.size()), data.data());
    Options o;
    o.rowCells = W;
    const Layout l = makeLayout(map, o);
    LevelTable lv;
    lv.configure(25, kPalFrame, true);
    HeatMap heat;
    const uint8_t mid = 36;     // (0 + 72) / 2
    int worst = 0;
    // Réduit : 0,25 à 0,99 pixel par cellule ; lissé : 1 à 2,9.
    for (double s = 0.25; s < 3.0; s += 0.0371) {
        const double vw = std::floor(l.width * s), vh = rows;
        const Transform t = fit(l, vw, vh, true);
        ColumnImage img;
        composeColumn(params(heat, map, l, lv, t, vw, vh), 0, img);
        for (int j = 0; j < img.h; ++j)
            for (int i = 2; i + 2 < img.w; ++i)       // hors bords de ligne (miroir)
                worst = std::max(worst, std::abs(int(img.cells[std::size_t(j * img.w + i)].bg) - mid));
    }
    check(worst <= 1, "alternating 0000/FFFF: uniform background below 3 px per cell");
    // Natif au-delà de 3 px : les cellules se voient une à une, le motif aussi.
    {
        const Transform t = fit(l, l.width * 4, rows * 4, true);
        ColumnImage img;
        composeColumn(params(heat, map, l, lv, t, l.width * 4, rows * 4), 0, img);
        check(!img.pooledX && img.cells[0].bg != img.cells[1].bg, "native at 4 px: the pattern shows");
    }
    // Lignes alternées (toutes les cellules d'une ligne 0000, la suivante FFFF).
    std::vector<uint8_t> stripes(data.size());
    for (int r = 0; r < rows; ++r)
        std::memset(stripes.data() + std::size_t(r) * W * 2, (r & 1) ? 0xFF : 0x00, std::size_t(W) * 2);
    const MemoryMap smap = stOnly(uint32_t(stripes.size()), stripes.data());
    int worstY = 0;
    for (int vh = 3; vh < rows; ++vh) {
        const Transform t = fit(l, l.width, vh, true);
        ColumnImage img;
        composeColumn(params(heat, smap, l, lv, t, l.width, vh), 0, img);
        for (int j = 0; j < img.h; ++j)
            worstY = std::max(worstY, std::abs(int(img.cells[std::size_t(j * img.w + 3)].bg) - mid));
    }
    check(worstY <= 1, "alternating rows: uniform background when rows are pooled");
    // E/S : pas de valeur, fond neutre.
    MemoryMap io;
    io[R::Io].bytes = 0x8000;
    io[R::Io].base = 0xFF8000;
    const Layout li = makeLayout(io, o);
    ColumnImage img;
    composeColumn(params(heat, io, li, lv, fit(li, 300, 300, true), 300, 300), 0, img);
    bool neutral = img.w > 0;
    for (const HeatCell& c : img.cells) neutral = neutral && c.bg == kNeutralLuma;
    check(neutral, "I/O has no value: neutral background");
}

// ---- Disposition et transformation ---------------------------------------------------
MemoryMap fullMap() {
    MemoryMap m;
    m[R::StRam].bytes = 1u << 20;
    m[R::TtRam].bytes = 4u << 20;
    m[R::TtRam].base = 0x01000000u;
    m[R::Rom].bytes = 256u << 10;
    m[R::Rom].base = 0xE00000u;
    m[R::Cart].bytes = 0x20000;
    m[R::Cart].base = 0xFA0000u;
    m[R::Io].bytes = 0x8000;
    m[R::Io].base = 0xFF8000u;
    m.addressDigits = 8;
    return m;
}

void testRoundTrips() {
    const MemoryMap map = fullMap();
    bool all = true, addr = true, screen = true, outside = true;
    for (int row : {512, 80, 4096})
        for (bool up : {true, false}) {
            Options o;
            o.rowCells = row;
            o.bottomUp = up;
            const Layout l = makeLayout(map, o);
            // ST-RAM, quatre tuiles d'1 Mio de TT-RAM, la tuile des périphériques.
            all = all && l.columns.size() == 6 && l.columns.back().segs == 3;
            const double w = 1100, h = 700;
            Transform zoomed = fit(l, w, h, true);
            for (int ri = 0; ri < kRegions; ++ri) {
                const Region r = Region(ri);
                const uint32_t cells = map[r].bytes >> 1;
                if (!cells) continue;
                const uint32_t W = uint32_t(l.columns[std::size_t(locateAddress(l, map, map[r].base).column)].rowCells);
                for (uint32_t c : {0u, 1u, W - 1, W, W + 1, cells / 2, cells - W, cells - 2, cells - 1}) {
                    double cx = 0, cy = 0;
                    if (!cellOrigin(l, r, c, cx, cy)) { all = false; continue; }
                    const CellRef a = hit(l, cx + 0.5, cy + 0.5);
                    all = all && a.valid() && a.region == r && a.cell == c;
                    const CellRef corner = hit(l, cx, cy);
                    all = all && corner.valid() && corner.cell == c;
                    const uint32_t ad = cellAddress(map, r, c);
                    const CellRef b = locateAddress(l, map, ad);
                    addr = addr && b.valid() && b.region == r && b.cell == c && b.column == a.column;
                    const CellRef b1 = locateAddress(l, map, ad + 1);
                    addr = addr && b1.valid() && b1.cell == c;
                    // Écran, au zoom maximal centré sur la cellule.
                    Transform t = zoomed;
                    centreOn(t, l, w, h, cx + 0.5, cy + 0.5, kMaxPixelsPerCell);
                    const double px = t.toScreenX(cx + 0.5), py = t.toScreenY(cy + 0.5);
                    const CellRef s = hitScreen(l, t, px, py);
                    screen = screen && px >= 0 && px < w && py >= 0 && py < h && s.valid() && s.cell == c
                          && s.region == r;
                }
            }
            double x = 0, romY = 0, cartY = 0, ioY = 0;
            all = all && cellOrigin(l, R::Rom, 0, x, romY)
                      && cellOrigin(l, R::Cart, 0, x, cartY)
                      && cellOrigin(l, R::Io, 0, x, ioY)
                      && romY < cartY && romY < ioY;
            // Hors tuile : gouttière, au-dessus et au-dessous des lignes, intervalle cartouche/E/S.
            for (const Column& c : l.columns) {
                outside = outside && !hit(l, c.x - 0.5, c.y + 0.5).valid();
                outside = outside && !hit(l, c.x + 1, c.y - 0.5).valid();
                outside = outside && !hit(l, c.x + 1, c.y + c.rows + 0.5).valid();
            }
            outside = outside && !hit(l, l.width + 3, 0.5).valid();
            const Column& ci = l.columns.back();
            const uint32_t gapRow = ci.seg[0].row0 + ci.seg[0].rows;
            outside = outside && ci.seg[1].row0 > gapRow
                   && !hit(l, ci.x + 1, rowTop(l, ci, gapRow) + 0.5).valid();
            // La tuile des périphériques a sa propre largeur de ligne, et n'est pas plus
            // haute qu'une tuile d'1 Mio.
            outside = outside && ci.rowCells % 16 == 0 && ci.rows <= l.columns[0].rows;
            outside = outside && !locateAddress(l, map, 0x00F00000u).valid();
        }
    check(all, "cell -> canvas -> cell on every region and edge, both axis senses");
    check(addr, "cell -> address -> cell on every region and edge");
    check(screen, "cell -> screen -> cell at full zoom");
    check(outside, "gutter, gap, beyond the column and unmapped address hit nothing");

    // Adresse basse en bas par défaut, en haut si inversé.
    Options o;
    const Layout up = makeLayout(map, o);
    double cx = 0, cy0 = 0, cy1 = 0;
    cellOrigin(up, R::StRam, 0, cx, cy0);
    cellOrigin(up, R::StRam, 512, cx, cy1);
    check(cy0 == up.columns[0].y + up.columns[0].rows - 1 && cy0 == up.height - 1 && cy1 < cy0,
          "bottom-up: address 0 on the bottom row");
    o.bottomUp = false;
    const Layout down = makeLayout(map, o);
    cellOrigin(down, R::StRam, 0, cx, cy0);
    check(cy0 == 0, "top-down: address 0 on the top row");
}

void testStRamBanks() {
    constexpr uint32_t bank = kStRamBlockBytes;
    const MemoryMap mem = stOnly(2 * bank + bank / 2);
    Options o;
    o.rowCells = 80;
    o.stRamBanks = 0b101;
    check(parseOptions(optionsText(o)).stRamBanks == 0b101 &&
          parseOptions("rom=0").stRamBanks == 0xFFFF, "ST-RAM bank filter persists and defaults to all");
    for (bool bottomUp : {false, true}) {
        o.bottomUp = bottomUp;
        const Layout l = makeLayout(mem, o);
        const CellRef upper = locateAddress(l, mem, 2 * bank);
        double x = 0, y = 0;
        const bool positioned = upper.valid() && cellOrigin(l, upper.region, upper.cell, x, y);
        const CellRef clicked = hit(l, x + 0.5, y + 0.5);
        check(positioned && clicked.valid() && cellAddress(mem, clicked.region, clicked.cell) == 2 * bank &&
              !locateAddress(l, mem, bank).valid() && l.columns[1].seg[0].cells == bank / 4 &&
              l.columns[0].x < l.columns[1].x && upper.column == 1,
              "hidden middle bank leaves the partial upper bank at its physical address");
        const auto pages = visiblePages(l, fit(l, 800, 600, true), 800, 600);
        check(pages.size() == 2 && pages[0].end == bank / HeatMap::kPageBytes &&
              pages[1].first == 2 * bank / HeatMap::kPageBytes, "hidden ST-RAM pages stay out of the visible page spans");
    }
    o.stRamBanks = 0;
    check(makeLayout(mem, o).columns.empty(), "all ST-RAM banks can be hidden");
}

void testZoom() {
    const MemoryMap map = fullMap();
    const Layout l = makeLayout(map, Options{});
    const double w = 900, h = 600;
    for (bool fill : {true, false}) {
        Transform t = fit(l, w, h, fill);
        check(std::fabs(t.zoom - fitZoom(l, w, h)) < 1e-12, "fit = the fit zoom");
        if (fill) check(std::fabs(t.sx * l.width - w) < 1e-6 && std::fabs(t.sy * l.height - h) < 1e-6,
                        "fill: the canvas covers the view at the fit");
        const double px = w * 0.5, py = h * 0.5;
        const double cx = t.toCanvasX(px), cy = t.toCanvasY(py);
        zoomAt(t, l, w, h, px, py, 40.0);
        check(std::fabs(t.toCanvasX(px) - cx) < 1e-6 && std::fabs(t.toCanvasY(py) - cy) < 1e-6,
              "zoomAt keeps the point under the pointer");
        const double qx = w * 0.3, qy = h * 0.7;
        const double dx = t.toCanvasX(qx), dy = t.toCanvasY(qy);
        zoomAt(t, l, w, h, qx, qy, 1.7);
        check(std::fabs(t.toCanvasX(qx) - dx) < 1e-6 && std::fabs(t.toCanvasY(qy) - dy) < 1e-6,
              "zoomAt keeps an off-centre point");
        zoomAt(t, l, w, h, qx, qy, 1e9);
        check(t.zoom == kMaxPixelsPerCell && t.sx == kMaxPixelsPerCell && t.sy == kMaxPixelsPerCell,
              "zoom capped at 64 px per cell");
        zoomAt(t, l, w, h, qx, qy, 1e-9);
        check(t.zoom == fitZoom(l, w, h), "zoom floored at the fit");
    }
    // Plage visible : à 64 px par cellule, une vue de 640 × 320 couvre 10 × 5 cellules.
    Transform t = fit(l, 640, 320, true);
    centreOn(t, l, 640, 320, l.columns[0].x + 100.0, l.height - 199.5, kMaxPixelsPerCell);
    const VisibleSpan v = visibleSpan(l, t, 640, 320, 0);
    check(v.any && v.cell1 - v.cell0 == 10 && v.row1 - v.row0 == 5 && v.cell0 == 95 && v.row0 == 197,
          "visible span at full zoom");
    check(!visibleSpan(l, t, 640, 320, 3).any, "column out of view: nothing to compose");
}

// ---- Grille de tuiles : les cinq machines de référence -----------------------------------
// ST 1 Mo, STE 4 Mo, Falcon 14 Mo, TT 4 Mo + 16 Mo, TT 10 Mo + 64 Mo : aucune tuile
// n'en recouvre une autre (en-tête compris), l'ordre de lecture suit les adresses,
// chaque adresse revient par locateAddress → cellOrigin → hit, et le cadrage isotrope
// occupe une bonne part de la vue au lieu d'écraser la mémoire dans un coin.
void testTileGrid() {
    struct Cfg { const char* name; MachineType type; uint32_t st, tt; };
    const Cfg cfgs[] = {{"ST 1 MB", MachineType::St, 1u << 20, 0},
                        {"STE 4 MB", MachineType::Ste, 4u << 20, 0},
                        {"Falcon 14 MB", MachineType::Falcon, 14u << 20, 0},
                        {"TT 4 MB + 16 MB", MachineType::Tt, 4u << 20, 16u << 20},
                        {"TT 10 MB + 64 MB", MachineType::Tt, 10u << 20, 64u << 20}};
    int overlap = 0, outside = 0, order = 0, trip = 0, trips = 0, tooMany = 0, gutter = 0;
    double worstUse = 1.0;
    for (const Cfg& cfg : cfgs) {
        Machine m(cfg.st, CpuCore::Moira, cfg.type);
        if (cfg.tt) m.bus.ttRam.resize(cfg.tt);
        const MemoryMap map = describeBus(m.bus);
        for (bool up : {true, false})
            for (double header : {0.0, 0.12})
                for (double aspect : {0.6, 1.0, 1.6, 2.4}) {
                    Options o;
                    o.bottomUp = up;
                    const Layout l = makeLayout(map, o, aspect, header);
                    if (l.columns.size() > 16 + 16 + 1) ++tooMany;
                    for (std::size_t i = 0; i < l.columns.size(); ++i) {
                        const Column& a = l.columns[i];
                        const double ax0 = a.x, ax1 = a.x + a.rowCells, ay0 = a.y - l.gapY, ay1 = a.y + a.rows;
                        if (ax0 < 0 || ax1 > l.width || ay0 < 0 || ay1 > l.height) ++outside;
                        for (std::size_t j = i + 1; j < l.columns.size(); ++j) {
                            const Column& b = l.columns[j];
                            if (ax0 < b.x + b.rowCells && b.x < ax1 && ay0 < b.y + b.rows && b.y - l.gapY < ay1) ++overlap;
                        }
                        if (i) {
                            const Column& p = l.columns[i - 1];
                            // Même étagère : à droite de la précédente, une gouttière entre les deux ;
                            // étagère suivante : au-dessus si l'adresse basse est en bas.
                            if (p.shelf == a.shelf) {
                                if (!(a.x > p.x)) ++order;
                                if (a.x - (p.x + p.rowCells) < l.gutter - 1e-9) ++gutter;
                            } else if (a.shelf != p.shelf + 1 || (up ? !(a.y + a.rows <= p.y) : !(a.y >= p.y + p.rows))) {
                                ++order;
                            }
                        }
                        // Aller-retour : début, deuxième cellule, fin de la première ligne, milieu, fin.
                        for (int s = 0; s < a.segs; ++s) {
                            const Segment& g = a.seg[s];
                            const uint32_t W = uint32_t(a.rowCells);
                            for (uint32_t k : {0u, 1u, W - 1, W, g.cells / 2, g.cells - 1}) {
                                if (k >= g.cells) continue;
                                const uint32_t cell = g.firstCell + k;
                                const uint32_t addr = cellAddress(map, g.region, cell);
                                const CellRef at = locateAddress(l, map, addr);
                                double cx = 0, cy = 0;
                                const bool placed = at.valid() && cellOrigin(l, at.region, at.cell, cx, cy);
                                const CellRef back = placed ? hit(l, cx + 0.5, cy + 0.5) : CellRef{};
                                ++trips;
                                if (!back.valid() || back.region != g.region || back.cell != cell || back.column != int(i)
                                    || at.column != int(i))
                                    ++trip;
                            }
                        }
                    }
                    // Part de la vue couverte par les tuiles au cadrage isotrope (sans fill).
                    if (l.columns.size() >= 6) {
                        const double vw = 600.0 * aspect, vh = 600.0;
                        const Transform t = fit(l, vw, vh, false);
                        double area = 0;
                        for (const Column& c : l.columns) area += double(c.rowCells) * double(c.rows) * t.sx * t.sy;
                        worstUse = std::min(worstUse, area / (vw * vh));
                    }
                }
    }
    std::printf("[heatview] tile grid: %d round trips, worst isotropic use of the view %.2f\n", trips, worstUse);
    check(overlap == 0, "tile grid: no tile (title band included) overlaps another");
    check(outside == 0, "tile grid: every tile inside the canvas");
    check(order == 0, "tile grid: addresses grow left to right, then shelf by shelf in the axis sense");
    check(gutter == 0, "tile grid: a full gutter between neighbouring tiles");
    check(trip == 0, "tile grid: address -> cell -> canvas -> cell on every tile of the five machines");
    check(tooMany == 0, "tile grid: at most 16 TT-RAM tiles");
    check(worstUse >= 0.40, "tile grid: the fitted grid fills a good part of the view (Falcon, TT)");
    // TT 64 Mo : des tuiles de 4 Mio, quatre fois plus larges, à la hauteur d'une tuile d'1 Mio.
    {
        Machine m(10u << 20, CpuCore::Moira, MachineType::Tt);
        m.bus.ttRam.resize(64u << 20);
        const Layout l = makeLayout(describeBus(m.bus), Options{});
        int wide = 0;
        for (const Column& c : l.columns)
            wide += c.seg[0].region == R::TtRam && c.rowCells == 4 * 512 && c.rows == 1024 && c.seg[0].cells == (2u << 20);
        check(wide == 16, "64 MB of TT-RAM: 16 tiles of 4 MiB, as tall as a 1 MiB tile");
        // La ST-RAM à côté : groupée par blocs de 4 Mio, même largeur (4 + 4 + 2 Mio,
        // le bloc partiel moitié moins haut), au lieu de dix tuiles quatre fois plus étroites.
        int st = 0, stOk = 0, sameWidth = 0, ram = 0;
        for (const Column& c : l.columns) {
            if (!c.ram()) continue;
            ++ram;
            sameWidth += c.rowCells == 4 * 512;
            if (c.seg[0].region != R::StRam) continue;
            const uint32_t first = c.seg[0].firstCell << HeatMap::kCellShift, bytes = c.seg[0].cells << HeatMap::kCellShift;
            stOk += (st == 0 && first == 0 && bytes == (4u << 20) && c.rows == 1024)
                  || (st == 1 && first == (4u << 20) && bytes == (4u << 20) && c.rows == 1024)
                  || (st == 2 && first == (8u << 20) && bytes == (2u << 20) && c.rows == 512);
            ++st;
        }
        check(st == 3 && stOk == 3, "TT 10 MB + 64 MB: ST-RAM in blocks of 4 MiB (4 + 4 + 2)");
        check(ram == 19 && sameWidth == ram, "TT 10 MB + 64 MB: every RAM tile has the same width");
        // Étagères régulières : toutes pleines sauf la dernière, qui garde au moins la moitié.
        std::vector<int> per(std::size_t(l.shelves), 0);
        for (const Column& c : l.columns) ++per[std::size_t(c.shelf)];
        bool regular = true;
        for (int k = 0; k + 1 < l.shelves; ++k) regular = regular && per[std::size_t(k)] == per[0];
        regular = regular && 2 * per.back() >= per[0];
        check(l.shelves >= 2 && regular, "TT 10 MB + 64 MB: regular shelves");
        // Un bloc groupé reste montré tant que l'un de ses Mio l'est.
        Options o;
        o.stRamBanks = 0xFFFF & ~uint16_t(0x00F0);   // Mio 4 à 7 cachés : le 2e bloc disparaît
        int st2 = 0;
        for (const Column& c : makeLayout(describeBus(m.bus), o).columns) st2 += c.ram() && c.seg[0].region == R::StRam;
        o.stRamBanks = 0xFFFF & ~uint16_t(0x0070);   // Mio 4 à 6 cachés, le 7 montré : gardé
        int st3 = 0;
        for (const Column& c : makeLayout(describeBus(m.bus), o).columns) st3 += c.ram() && c.seg[0].region == R::StRam;
        check(st2 == 2 && st3 == 3, "grouped ST-RAM block: shown while one of its MiB is");
    }
    // TT 4 Mo + 16 Mo : des blocs d'1 Mio partout, rien de groupé.
    {
        Machine m(4u << 20, CpuCore::Moira, MachineType::Tt);
        m.bus.ttRam.resize(16u << 20);
        int st = 0, narrow = 0;
        for (const Column& c : makeLayout(describeBus(m.bus), Options{}).columns)
            if (c.ram()) { st += c.seg[0].region == R::StRam; narrow += c.rowCells == 512; }
        check(st == 4 && narrow == 20, "TT 4 MB + 16 MB: 1 MiB tiles, none grouped");
    }
    // La forme de la vue change le rangement : plus haute → plus d'étagères.
    {
        Machine m(14u << 20, CpuCore::Moira, MachineType::Falcon);
        const MemoryMap map = describeBus(m.bus);
        const Layout tall = makeLayout(map, Options{}, 0.5), wide = makeLayout(map, Options{}, 3.0);
        check(tall.shelves > wide.shelves && wide.shelves >= 1, "Falcon 14 MB: a taller view gets more shelves");
    }
}

// ---- Pages froides ------------------------------------------------------------------
void testColdPages() {
    const MemoryMap map = stOnly(64 * 1024);
    Options o;
    const Layout l = makeLayout(map, o);
    LevelTable lv;
    lv.configure(25, kPalFrame, false);
    HeatMap heat;
    heat.setManualClock(1000);
    heat.note(HeatMap::Write, R::StRam, 0x0100, 64);        // page 0
    heat.setManualClock(int64_t(1000) + int64_t(lv.horizon() + 10) * 512);
    heat.syncClock();                                         // longtemps après
    const Transform t = fit(l, 256, 128, true);
    ComposeStats st;
    ColumnImage img;
    composeColumn(params(heat, map, l, lv, t, 256, 128), 0, img, &st);
    check(st.pageVisits > 0 && st.pagesSkipped == st.pageVisits && st.stampCells == 0,
          "cold page, no trail: never read, only its background");
    bool dark = true;
    for (const HeatCell& c : img.cells) dark = dark && c.k[HeatMap::Write] == 0;
    check(dark, "cold page shows no heat");
    // Trace : la page froide est lue, ses cellules touchées portent la trace.
    lv.configure(25, kPalFrame, true);
    ComposeStats st2;
    composeColumn(params(heat, map, l, lv, t, 256, 128), 0, img, &st2);
    int trail = 0;
    for (const HeatCell& c : img.cells) trail += c.k[HeatMap::Write] == LevelTable::kTrail;
    check(st2.stampCells > 0 && trail > 0, "trail on: a cold page shows its trace");
    // Une page chaude à côté : seule elle est lue (trace coupée).
    lv.configure(25, kPalFrame, false);
    heat.note(HeatMap::Read, R::StRam, 0x1000 + 0x40, 2);    // page 1
    ComposeStats st3;
    composeColumn(params(heat, map, l, lv, t, 256, 128), 0, img, &st3);
    check(st3.stampCells > 0 && st3.stampCells <= HeatMap::kCellsPerPage && st3.pagesSkipped > 0,
          "hot page read, cold page skipped");
    std::vector<uint32_t> changed;
    const uint32_t since = heat.lastStamp() - 1;
    changedPages(heat, R::StRam, kShowAll, since, lv.horizon(), false, changed);
    check(changed.size() == 1 && changed[0] == 1, "changed pages: only the one touched since");
    check(!pageChanged(heat.page(R::StRam, 0), kShowAll, since, lv.horizon(), false),
          "a page cold at the last composition did not change");
    check(pageChanged(heat.page(R::StRam, 1), kShowAll, since + 5, lv.horizon(), false),
          "a page still fading changes");
    check(!pageChanged(heat.page(R::StRam, 1), kShowAll, since + 5, lv.horizon(), true),
          "cumulative: only a page touched since changes");
    check(!pageChanged(heat.page(R::StRam, 1), 0x2, since, lv.horizon(), false),
          "a page touched only in a hidden kind did not change");
    // Filtre par type : un type masqué n'est ni lu ni dessiné.
    {
        HeatMap both;
        both.setManualClock(2048);
        both.note(HeatMap::Write, R::StRam, 0x800, 2);
        both.note(HeatMap::Read, R::StRam, 0x800, 2);
        ComposeParams pf = params(both, map, l, lv, t, 256, 128);
        pf.show = uint8_t(1u << HeatMap::Read);
        ComposeStats sf;
        composeColumn(pf, 0, img, &sf);
        int reads = 0, writes = 0;
        for (const HeatCell& c : img.cells) { reads += c.k[HeatMap::Read] == 255; writes += c.k[HeatMap::Write] != 0; }
        check(reads == 1 && writes == 0, "kind filter: hidden writes not drawn");
        check(sf.stampCells > 0 && sf.stampCells <= HeatMap::kCellsPerPage, "kind filter: one kind read");
    }
    // Cumulatif sans couche détail : niveau nul et indicateur.
    ComposeParams pc = params(heat, map, l, lv, t, 256, 128);
    pc.cumulative = true;
    pc.maxCount = 10;
    ComposeStats st4;
    composeColumn(pc, 0, img, &st4);
    bool none = true;
    for (const HeatCell& c : img.cells) none = none && !c.k[0] && !c.k[1] && !c.k[2] && !c.k[3];
    check(st4.missingDetail && none, "cumulative without detail: no heat, flagged");
    // Avec la couche détail : log des comptes, le plus compté = 255.
    HeatMap counted;
    counted.setDetail(true);
    counted.setManualClock(512);
    for (int i = 0; i < 9; ++i) counted.note(HeatMap::Exec, R::StRam, 0x200, 2);
    counted.note(HeatMap::Exec, R::StRam, 0x400, 2);
    const uint32_t most = regionMaxCount(counted, R::StRam, kShowAll);
    check(most == 9, "region max count");
    const Transform tz = fit(l, l.width, l.height, true);      // 1 px par cellule
    ComposeParams pz = params(counted, map, l, lv, tz, l.width, l.height);
    pz.cumulative = true;
    pz.maxCount = most;
    composeColumn(pz, 0, img);
    int full = 0, part = 0;
    for (const HeatCell& c : img.cells) {
        full += c.k[HeatMap::Exec] == 255;
        part += c.k[HeatMap::Exec] == cumulativeLevel(1, 9);
    }
    check(full == 1 && part == 1, "cumulative levels from counts");
}

// ---- Repère vidéo ---------------------------------------------------------------------
void testScreenSpot() {
    const uint32_t base = 0x78000;
    struct Mode { int mode, blocks, planes, lines; };
    for (const Mode m : {Mode{0, 20, 4, 200}, Mode{1, 40, 2, 200}, Mode{2, 40, 1, 400}}) {
        const ScreenGeometry g = stScreenGeometry(base, m.mode);
        const CellSpan s = screenCells(g);
        check(s.first == base / 2 && s.end == (base + 32000) / 2, "screen span = 32000 bytes");
        int shown = 0;
        bool inverse = true, ranges = true;
        for (uint32_t c = s.first; c < s.end; ++c) {
            const ScreenSpot sp = screenSpot(g, c);
            if (!sp.shown) continue;
            ++shown;
            inverse = inverse && spotCell(g, sp.line, sp.block, sp.plane) == c;
            ranges = ranges && sp.line < m.lines && sp.block < m.blocks && sp.plane < m.planes
                  && sp.x0 == sp.block * 16;
        }
        check(shown == 16000 && inverse, "screenSpot inverse exact on every word of the screen");
        check(ranges, "screenSpot within the mode's lines, blocks and planes");
        check(!screenSpot(g, s.first - 1).shown && !screenSpot(g, s.end).shown, "outside the screen: no spot");
    }
    // STE : LINEWID 4 mots, scroll fin avec prefetch.
    const ScreenGeometry g = stScreenGeometry(base, 0, 4, 5, true);
    check(g.fetchBytes == 168 && g.strideBytes == 176 && g.shiftPx == -5, "STE geometry: prefetch and line width");
    const CellSpan s = screenCells(g);
    int skipped = 0, shown = 0;
    bool inverse = true;
    for (uint32_t c = s.first; c < s.end; ++c) {
        const ScreenSpot sp = screenSpot(g, c);
        skipped += sp.skipped;
        if (sp.shown) { ++shown; inverse = inverse && spotCell(g, sp.line, sp.block, sp.plane) == c; }
    }
    check(shown == 200 * 84 && skipped == 199 * 4 && inverse, "STE: skipped words and inverse");
    const ScreenGeometry n = stScreenGeometry(base, 1, 0, 3, false);
    check(n.fetchBytes == 160 && n.shiftPx == 13, "STE without prefetch: display starts later");
}

// ---- Options ------------------------------------------------------------------------
void testOptions() {
    Options o;
    o.cumulative = true;
    o.fadeFrames = 333;
    o.trail = false;
    o.show = 0x5;
    o.rowCells = 80;
    o.bottomUp = false;
    o.fill = false;
    o.glow = false;
    o.showTtRam = false;
    o.showRom = false;
    o.showCartIo = false;
    o.regions = false;
    o.video = false;
    o.symbols = false;
    o.inspector = true;
    o.minimap = false;
    const Options b = parseOptions(optionsText(o));
    check(optionsText(b) == optionsText(o) && b.cumulative && b.fadeFrames == 333 && !b.trail && b.show == 0x5
          && b.rowCells == 80 && !b.bottomUp && !b.fill && !b.glow && !b.showTtRam && !b.showRom
          && !b.showCartIo && !b.regions && !b.video && !b.symbols && b.inspector && !b.minimap,
          "options round trip");
    check(!Options{}.inspector && Options{}.minimap && !parseOptions("mode=recent").inspector,
          "inspector closed and minimap on by default (older text without the keys)");
    const Options d = parseOptions("future=thing junk fade=0 row=100 mode=recent show=11");
    check(optionsText(Options{}) == optionsText(parseOptions("")), "empty text = defaults");
    check(d.fadeFrames == 1 && d.rowCells == 128 && !d.cumulative && d.show == kShowAll,
          "unknown words skipped, bounds clamped, malformed show ignored");
    check(parseOptions("fade=99999").fadeFrames == 1500 && parseOptions("fade=-3").fadeFrames == 25,
          "fade clamped, non-number ignored");
    check(normalizeRowCells(80) == 80 && normalizeRowCells(1) == 16 && normalizeRowCells(1 << 20) == 4096
          && normalizeRowCells(700) == 512 && normalizeRowCells(800) == 1024, "row width normalized");
}

// ---- Dimensionnement ------------------------------------------------------------------
void testLargeMemory() {
    MemoryMap map = fullMap();
    map[R::StRam].bytes = 14u << 20;
    map[R::TtRam].bytes = 16u << 20;
    HeatMap heat;
    heat.setManualClock(1 << 20);
    heat.note(HeatMap::Write, R::TtRam, (16u << 20) - 2, 2);  // dernière cellule
    heat.note(HeatMap::Exec, R::StRam, 0x400, 2);
    const Layout l = makeLayout(map, Options{});
    int ttTiles = 0;
    for (const Column& c : l.columns) ttTiles += c.seg[0].region == R::TtRam && c.rows == 1024 && c.rowCells == 512;
    check(ttTiles == 16 && l.columns.size() == 14 + 16 + 1, "16 MB of TT-RAM = 16 tiles of 1024 rows of 1 KB");
    LevelTable lv;
    lv.configure(25, kPalFrame, true);
    const double w = 1280, h = 800;
    bool bounded = true, seen = false;
    std::size_t texels = 0;
    for (int z = 0; z < 2; ++z) {
        Transform t = fit(l, w, h, true);
        if (z) zoomAt(t, l, w, h, w * 0.5, h * 0.5, 30.0);
        for (std::size_t c = 0; c < l.columns.size(); ++c) {
            ColumnImage img;
            composeColumn(params(heat, map, l, lv, t, w, h), int(c), img);
            bounded = bounded && img.w <= int(w) + 1 && img.h <= int(h) + 1
                   && img.cells.capacity() <= std::size_t(w + 1) * std::size_t(h + 1);
            texels += img.cells.size();
            if (!z && l.columns[c].seg[0].region == R::TtRam)
                for (const HeatCell& cell : img.cells) seen = seen || cell.k[HeatMap::Write] == 255;
        }
    }
    check(bounded, "14 MB + 16 MB: no texture larger than the view");
    check(texels <= std::size_t(2 * w * h), "texels bounded by the visible area");
    check(seen, "the last TT-RAM cell is visible at the fit");
    check(heat.allocatedPages() == 2, "the recorder holds two pages, not 30 MB");
}

// ---- Régions nommées --------------------------------------------------------------------
void testNamedRanges() {
    Machine ste(4u << 20, CpuCore::Moira, MachineType::Ste);
    const auto v = namedRanges(ste.bus);
    auto has = [&](R r, const char* tag) {
        for (const NamedRange& n : v) if (n.region == r && !std::strcmp(n.tag, tag)) return true;
        return false;
    };
    check(has(R::StRam, "VEC") && has(R::StRam, "SYSVAR") && has(R::StRam, "RAM") && has(R::Cart, "CART"),
          "named RAM and cartridge ranges");
    check(has(R::Io, "shifter") && has(R::Io, "dmasound") && has(R::Io, "blitter") && has(R::Io, "mfp")
          && has(R::Io, "acia-ikbd") && has(R::Io, "MMU"), "STE I/O blocks from the MMIO table");
    const NamedRange* sv = rangeAt(v, R::StRam, 0x42E);
    check(sv && !std::strcmp(sv->tag, "SYSVAR"), "phystop lies in the system variables");
    const NamedRange* mfp = rangeAt(v, R::Io, 0xFFFA01 - 0xFF8000);
    check(mfp && !std::strcmp(mfp->tag, "mfp") && mfp->lo == 0x7A00, "MFP block at $FFFA00");
    Machine st(1u << 20, CpuCore::Moira, MachineType::St);
    const auto w = namedRanges(st.bus);
    bool dma = false;
    for (const NamedRange& n : w) dma = dma || !std::strcmp(n.tag, "dmasound");
    check(!dma, "ST: no DMA sound block");
    const MemoryMap m = describeBus(ste.bus);
    check(m[R::StRam].bytes == (4u << 20) && m[R::Io].data == nullptr && m[R::Cart].bytes == 0x20000
          && m[R::TtRam].bytes == 0 && m.addressDigits == 6, "describeBus of a 4 MB STE");
}


// ---- Lot 3 : recomposition partielle -----------------------------------------------------
// Une composition partielle (pages changées seulement) doit donner EXACTEMENT les
// texels d'une composition complète faite au même instant.
void testPartialCompose() {
    std::vector<uint8_t> ram(256 * 1024);
    uint32_t x = 99;
    for (auto& b : ram) { x = x * 1103515245u + 12345u; b = uint8_t(x >> 24); }
    const MemoryMap map = stOnly(uint32_t(ram.size()), ram.data());
    const Layout l = makeLayout(map, Options{});
    bool same = true, fewer = true, nothingWhenIdle = true, reused = true;
    for (int trail = 0; trail < 2; ++trail)
        for (int view = 0; view < 3; ++view) {
            LevelTable lv;
            lv.configure(4, kPalFrame, trail != 0);
            HeatMap heat;
            heat.setManualClock(1 << 20);
            heat.note(HeatMap::Write, R::StRam, 0x100, 64);
            heat.note(HeatMap::Read, R::StRam, 0x9000, 8);
            heat.note(HeatMap::Exec, R::StRam, 0x30000, 512);
            const double w = 300, h = 220;
            Transform t = fit(l, w, h, true);
            if (view == 1) centreOn(t, l, w, h, l.columns[0].x + 100, l.height - 60, 3.0);
            if (view == 2) centreOn(t, l, w, h, l.columns[0].x + 30, l.height - 72, 24.0);
            ComposeScratch scratch;
            ColumnImage inc;
            ComposeParams p = params(heat, map, l, lv, t, w, h);
            composeColumn(p, 0, inc, nullptr, &scratch);
            const std::size_t cap = inc.cells.capacity();
            uint32_t since = heat.lastStamp();
            // Trois pas : le fondu qui franchit l'horizon (plancher puis trace), puis
            // une écriture qui change la valeur et la date, puis rien.
            for (int step = 0; step < 3; ++step) {
                if (step == 0) {
                    heat.setManualClock((1 << 20) + int64_t(lv.horizon() + 700) * 512);
                    heat.syncClock();
                } else if (step == 1) {
                    heat.setManualClock((1 << 20) + int64_t(lv.horizon() + 900) * 512);
                    ram[0x9002] ^= 0xFF;
                    heat.note(HeatMap::Write, R::StRam, 0x9002, 2);
                }
                const uint32_t now = heat.lastStamp();
                std::vector<uint32_t> ch;
                changedPages(heat, R::StRam, kShowAll, since, lv.horizon(), false, ch);
                ComposeParams pp = params(heat, map, l, lv, t, w, h);
                pp.now = now;
                pp.changed[int(R::StRam)] = &ch;
                ComposeStats st;
                composeColumn(pp, 0, inc, &st, &scratch);
                ColumnImage full;
                ComposeParams pf = params(heat, map, l, lv, t, w, h);
                pf.now = now;
                composeColumn(pf, 0, full);
                same = same && inc.w == full.w && inc.h == full.h && inc.px == full.px;
                for (std::size_t i = 0; same && i < full.cells.size(); ++i) {
                    const HeatCell& a = inc.cells[i];
                    const HeatCell& b = full.cells[i];
                    same = !std::memcmp(a.k, b.k, sizeof a.k) && a.bg == b.bg && a.flags == b.flags;
                }
                if (step == 1) fewer = fewer && (view == 2 || st.rowsComposed > 0) && st.rowsComposed < uint64_t(inc.h);
                if (step == 2) {
                    // Aucune page signalée (la fenêtre ne demande rien quand l'horloge
                    // n'a pas bougé) : aucune rangée, l'image reste.
                    const std::vector<uint32_t> none;
                    ComposeParams pz = pp;
                    pz.changed[int(R::StRam)] = &none;
                    ComposeStats sz;
                    composeColumn(pz, 0, inc, &sz, &scratch);
                    nothingWhenIdle = nothingWhenIdle && sz.rowsComposed == 0
                                   && inc.dirty0 == inc.dirty1 && inc.px == full.px;
                }
                since = now;
            }
            reused = reused && inc.cells.capacity() == cap;
        }
    check(same, "partial recomposition = full composition (write, fade, trail; fit, 3 px, 24 px)");
    check(fewer, "a write recomposes only the rows that read its page");
    check(nothingWhenIdle, "nothing changed: no row recomposed, image kept");
    check(reused, "buffers reused from one composition to the next");
    // Géométrie différente : la demande partielle retombe sur une composition complète.
    LevelTable lv;
    lv.configure(25, kPalFrame, true);
    HeatMap heat;
    heat.setManualClock(4096);
    heat.note(HeatMap::Write, R::StRam, 0, 2);
    ColumnImage img;
    composeColumn(params(heat, map, l, lv, fit(l, 200, 100, true), 200, 100), 0, img);
    std::vector<uint32_t> none;
    ComposeParams p = params(heat, map, l, lv, fit(l, 260, 100, true), 260, 100);
    p.changed[int(R::StRam)] = &none;
    ComposeStats st;
    composeColumn(p, 0, img, &st);
    check(st.rowsComposed == uint64_t(img.h) && img.dirty0 == 0 && img.dirty1 == img.h,
          "partial request on a new geometry: full composition");
}

// ---- Lot 3 : règles de la fenêtre -------------------------------------------------------
void testWindowRules() {
    check(gridStep(1.0, 12) == 16 && gridStep(12.0, 12) == 1 && gridStep(0.1, 50) == 512
          && gridStep(0, 10) == (1u << 30), "grid step: power of two reaching the spacing");
    check(darkInkOn(0xFFFFFFFFu) && !darkInkOn(0xFF000000u) && darkInkOn(0xFFFFFF00u) && !darkInkOn(0xFF1840FFu),
          "ink: dark on light, light on dark (pure blue counts as dark)");
    check(readableZoom(7, 13, 4) == 32 && readableZoom(100, 13, 4) == kMaxPixelsPerCell,
          "readable zoom: four characters and margins, capped");
    const int64_t fc = 313 * 512, hz = 8021247;
    const uint32_t frameUnits = uint32_t(fc >> HeatMap::kClockShift);
    check(ageText(0, 100, fc, hz) == "never" && ageText(100, 100, fc, hz) == "now"
          && ageText(100, 100 + frameUnits - 1, fc, hz) == "now"
          && ageText(100, 100 + 3 * frameUnits, fc, hz) == "3 fr ago"
          && ageText(100, 100 + 250 * frameUnits, fc, hz) == "5.0 s ago"
          && ageText(1, 1 + uint32_t(200.5 * double(hz) / 512), fc, hz) == "200 s ago",
          "ages: never, now, frames, seconds");
    uint32_t a = 7;
    check(parseHexAddress("$FC0000", a) && a == 0xFC0000 && parseHexAddress(" 0x1f ", a) && a == 0x1F
          && parseHexAddress("ff8240", a) && a == 0xFF8240 && parseHexAddress("FFFF8240", a) && a == 0xFFFF8240,
          "hex address forms");
    a = 7;
    check(!parseHexAddress("", a) && !parseHexAddress("$", a) && !parseHexAddress("123456789", a)
          && !parseHexAddress("12G4", a) && !parseHexAddress("_start", a) && a == 7,
          "bad hex refused, value untouched");

    // Sélection au clavier.
    const MemoryMap map = fullMap();
    Options o;
    const Layout up = makeLayout(map, o);
    const CellRef c0 = locateAddress(up, map, 0x1000);
    const CellRef upKey = stepCell(up, c0, 0, -1);
    const CellRef right = stepCell(up, c0, 1, 0);
    check(upKey.cell == c0.cell + 512 && right.cell == c0.cell + 1, "bottom-up: up arrow = next row");
    const CellRef zero = locateAddress(up, map, 0);
    check(stepCell(up, zero, -1, 0).cell == 0 && stepCell(up, zero, 0, 1).cell == 0,
          "selection stays inside its region");
    o.bottomUp = false;
    const Layout down = makeLayout(map, o);
    check(stepCell(down, locateAddress(down, map, 0x1000), 0, -1).cell == 0x800 - 512,
          "top-down: up arrow = previous row");

    // Contours : une ligne partielle = un rectangle ; trois lignes = l'escalier.
    const std::vector<CanvasPoint> r1 = rangeOutline(up, R::StRam, 4, 9);
    check(r1.size() == 4 && r1[0].x == up.columns[0].x + 4 && r1[1].x == up.columns[0].x + 10
          && r1[0].y == up.columns[0].y + up.columns[0].rows && r1[2].y == r1[0].y - 1, "outline of a part of one row");
    const std::vector<CanvasPoint> r3 = rangeOutline(up, R::StRam, 10, 2 * 512 + 3);
    check(r3.size() == 8, "outline of a range over three rows: eight corners");
    const std::vector<CanvasPoint> rf = rangeOutline(up, R::StRam, 0, 2 * 512 - 1);
    check(rf.size() == 4, "whole rows: a plain rectangle");
    check(rangeOutline(up, R::TtRam, 0, 1).size() == 4 && rangeOutline(makeLayout(stOnly(4096), Options{}), R::Rom, 0, 1).empty(),
          "outline only where the region is shown");
    // Le contour enclôt chaque cellule de la plage et aucune autre (test par le centre).
    auto inside = [](const std::vector<CanvasPoint>& poly, double px, double py) {
        bool in = false;
        for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
            if ((poly[i].y > py) != (poly[j].y > py)
                && px < (poly[j].x - poly[i].x) * (py - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x)
                in = !in;
        return in;
    };
    bool exact = true;
    for (uint32_t c = 0; c < 4 * 512; c += 7) {
        double cx = 0, cy = 0;
        cellOrigin(up, R::StRam, c, cx, cy);
        exact = exact && inside(r3, cx + 0.5, cy + 0.5) == (c >= 10 && c <= 2 * 512 + 3);
    }
    check(exact, "the outline encloses exactly the cells of the range");

    // Pages visibles : au cadrage, tout ; zoomé, la page sous le centre.
    const std::vector<PageSpan> all = visiblePages(up, fit(up, 800, 600, true), 800, 600);
    bool covers = false;
    for (const PageSpan& s : all)
        covers = covers || (s.region == R::StRam && s.first == 0 && s.end == (map[R::StRam].bytes >> 12));
    check(covers && all.size() == 5, "fit: every page of every shown region");
    // 64 px par cellule, 256 px de haut = 4 lignes de 512 cellules = une page ; on
    // centre sur la frontière des lignes 37 et 38 : lignes 36 à 39, la page 9.
    Transform tz = fit(up, 640, 256, true);
    double cx = 0, cy = 0;
    cellOrigin(up, R::StRam, 37 * 512, cx, cy);
    centreOn(tz, up, 640, 256, cx + 0.5, cy, kMaxPixelsPerCell);
    const std::vector<PageSpan> one = visiblePages(up, tz, 640, 256);
    check(one.size() == 1 && one[0].region == R::StRam && one[0].first == 9 && one[0].end == 10,
          "zoomed: only the page under the view");

    ColumnImage img;
    img.x0 = 10; img.x1 = 110; img.y0 = 0; img.y1 = 40;
    double gx0, gy0, gx1, gy1;
    glowBounds(img, 25, 10, gx0, gy0, gx1, gy1);
    check(gx0 == 6 && gx1 == 114 && gy0 == -4 && gy1 == 44, "glow image: one glow texel of margin");
    check(cumulativeReference(0) == 0 && cumulativeReference(1) == 1 && cumulativeReference(5) == 8
          && cumulativeReference(8) == 8 && cumulativeReference(0x80000001u) == 0xFFFFFFFFu,
          "cumulative reference: next power of two");
    HeatMap counted;
    counted.setDetail(true);
    counted.setManualClock(512);
    for (int i = 0; i < 5; ++i) counted.note(HeatMap::Write, R::StRam, 0x2000, 2);
    counted.note(HeatMap::Read, R::StRam, 0x5000, 2);
    check(pagesMaxCount(counted, R::StRam, kShowAll, {2, 5}) == 5
          && pagesMaxCount(counted, R::StRam, kShowAll, {5}) == 1
          && pagesMaxCount(counted, R::StRam, uint8_t(1u << HeatMap::Read), {2}) == 0,
          "max count over listed pages and shown kinds");
}

// ---- Lot 3 : copie figée -------------------------------------------------------------------
void testFreeze() {
    HeatMap live;
    live.setDetail(true);
    live.setManualClock(10000);
    live.note(HeatMap::Write, R::StRam, 0x1000, 2);
    live.note(HeatMap::Exec, R::StRam, 0x3000, 4);
    live.note(HeatMap::Read, R::Rom, 0x10, 2);
    HeatMap frozen;
    frozen.freezeClockFrom(live);
    const std::size_t used = frozen.copyPages(live, R::StRam, 0, 4, std::size_t(1) << 30);
    check(used == 2 * (HeatMap::kPageMemory + HeatMap::kDetailMemory) && frozen.allocatedPages() == 2,
          "freeze copies the touched pages of the span, detail included");
    check(frozen.lastStamp() == live.lastStamp() && frozen.detail()
          && frozen.stamp(HeatMap::Write, R::StRam, 0x1000) == live.stamp(HeatMap::Write, R::StRam, 0x1000)
          && frozen.count(HeatMap::Exec, R::StRam, 0x3002) == 1 && frozen.stamp(HeatMap::Read, R::Rom, 0x10) == 0,
          "frozen copy: same clock, same cells, only the requested region");
    live.setManualClock(20000);
    live.note(HeatMap::Write, R::StRam, 0x1000, 2);
    check(frozen.stamp(HeatMap::Write, R::StRam, 0x1000) < live.stamp(HeatMap::Write, R::StRam, 0x1000),
          "recording goes on, the copy stays");
    HeatMap capped;
    capped.freezeClockFrom(live);
    check(capped.copyPages(live, R::StRam, 0, 4, HeatMap::kPageMemory + HeatMap::kDetailMemory) > 0
          && capped.allocatedPages() == 1, "freeze budget: pages beyond it are left out");
}


// ---- Lot 3 : variables système, blocs TT/Falcon, cartouche relogée -------------------------
void testSystemVariables() {
    const auto& v = systemVariables();
    bool sorted = !v.empty();
    for (std::size_t i = 1; i < v.size(); ++i) sorted = sorted && v[i - 1].addr + v[i - 1].bytes <= v[i].addr;
    check(sorted && v.front().addr == 0x380 && v.back().addr == 0x5B0, "system variables sorted, disjoint, $380-$5B3");
    auto name = [](uint32_t off) {
        const SystemVariable* s = systemVariableAt(off);
        return std::string(s ? s->name : "");
    };
    check(name(0x4BA) == "_hz_200" && name(0x4BD) == "_hz_200" && name(0x42E) == "_phystop"
          && name(0x432) == "_membot" && name(0x436) == "_memtop" && name(0x44E) == "_v_bas_ad"
          && name(0x462) == "_vbclock" && name(0x466) == "_frclock" && name(0x4F2) == "_sysbase"
          && name(0x5A0) == "_p_cookies" && name(0x400) == "_etv_timer" && name(0x424) == "memctrl"
          && name(0x420) == "_memvalid" && name(0x45E) == "_screenpt",
          "system variables at their EmuTOS addresses");
    check(name(0x3E0) == "_proc_stk" && name(0x3EC).empty() && name(0x5B4).empty() && name(0x200).empty()
          && name(0x41E) == "_etv_xtra", "gaps and bounds");
}

void testMachineIoBlocks() {
    Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
    Machine falcon(4u << 20, CpuCore::Moira, MachineType::Falcon);
    Machine st(1u << 20, CpuCore::Moira, MachineType::St);
    const auto vt = namedRanges(tt.bus), vf = namedRanges(falcon.bus), vs = namedRanges(st.bus);
    auto tag = [](const std::vector<NamedRange>& v, uint32_t addr) {
        const NamedRange* n = rangeAt(v, R::Io, addr - 0xFF8000u);
        return std::string(n ? n->tag : "");
    };
    check(tag(vt, 0xFF8400) == "tt-palette" && tag(vt, 0xFF85FF) == "tt-palette" && tag(vt, 0xFF8262) == "tt-video"
          && tag(vt, 0xFF8781) == "scsi" && tag(vt, 0xFF8701) == "scsi-dma" && tag(vt, 0xFF8963) == "tt-rtc"
          && tag(vt, 0xFF8C01) == "scc-dma" && tag(vt, 0xFFFA81) == "tt-mfp" && tag(vt, 0xFF9200) == "dip",
          "TT: its own register blocks are named");
    check(tag(vf, 0xFF9800) == "videl-palette" && tag(vf, 0xFF8282) == "videl" && tag(vf, 0xFF82C2) == "videl"
          && tag(vf, 0xFF8963) == "nvram" && tag(vf, 0xFF8007) == "falcon-cfg" && tag(vf, 0xFF8941) == "crossbar",
          "Falcon: Videl, NVRAM, configuration and GPIO named");
    check(tag(vf, 0xFF8400) != "tt-palette" && tag(vt, 0xFF9800).empty() && tag(vt, 0xFFA200).empty()
          && tag(vf, 0xFFA200) == "dsp" && tag(vs, 0xFFA207).empty(),
          "a block is named only where this machine decodes it (DSP host port on the Falcon only)");
    bool none = true;
    for (uint32_t a : {0xFF8400u, 0xFF8262u, 0xFF8781u, 0xFF8701u, 0xFF8963u, 0xFF8C01u, 0xFF9800u, 0xFF8282u,
                       0xFF8007u, 0xFF8941u}) {
        const std::string t = tag(vs, a);
        none = none && t != "tt-palette" && t != "tt-video" && t != "scsi" && t != "scsi-dma" && t != "tt-rtc"
            && t != "scc-dma" && t != "videl-palette" && t != "videl" && t != "nvram" && t != "falcon-cfg"
            && t != "crossbar";
    }
    check(none, "ST: no TT or Falcon block named");
    const MemoryMap nativeFalcon = describeBus(falcon.bus);
    const CellRef ide = locateAddress(makeLayout(nativeFalcon, Options{}), nativeFalcon, 0xF0003F);
    check(ide.valid() && ide.region == R::Ide && !nativeFalcon[R::Ide].data
          && !describeBus(tt.bus)[R::Ide].bytes, "Falcon IDE has its own register space only on Falcon");
    Session session;
    session.frame(falcon, Presence::Shown, true);
    (void)falcon.bus.read8(0xF00000);
    check(session.map()->count(HeatMap::Master, R::Ide, 0) > 0, "Falcon IDE reads reach the heat recorder");
    session.frame(falcon, Presence::Closed, false);

    falcon.bus.setFalcon040(true);
    falcon.bus.ttRam.resize(4u << 20);
    const MemoryMap fast = describeBus(falcon.bus);
    const CellRef last = locateAddress(makeLayout(fast, Options{}), fast, Bus::kTtRamBase + (4u << 20) - 2);
    check(fast.falconFastRam && last.valid() && last.region == R::TtRam &&
          HeatMap::regionLimit(R::TtRam) == (1u << 30), "wide Falcon Fast RAM and the full TT-RAM limit");

}

void testRelocatedCartridge() {
    Machine ste(1u << 20, CpuCore::Moira, MachineType::Ste);
    const Layout l = makeLayout(describeBus(ste.bus), Options{});
    MemoryMap m = describeBus(ste.bus);
    check(cellAddress(m, R::Cart, 0) == 0xFA0000u && cellAddress(m, R::Cart, 0x8000) == 0xFB0000u
          && locateAddress(l, m, 0xFA0010).cell == 8 && !locateAddress(l, m, 0xD80010).valid(),
          "cartridge at $FA0000 when not relocated");
    ste.bus.gameCart = true;
    m = describeBus(ste.bus);
    const CellRef a = locateAddress(l, m, 0xD80010), mirror = locateAddress(l, m, 0xD90010),
                  b = locateAddress(l, m, 0xDC0002), top = locateAddress(l, m, 0xDFFFFE);
    check(cellAddress(m, R::Cart, 0) == 0xD80000u && cellAddress(m, R::Cart, 0x8000) == 0xDC0000u
          && cellAddress(m, R::Cart, 0xFFFF) == 0xDCFFFEu,
          "gamecart: addresses follow the $D80000 / $DC0000 window");
    check(a.valid() && a.region == R::Cart && a.cell == 8 && mirror.valid() && mirror.cell == 8
          && b.valid() && b.cell == 0x8001 && top.valid() && top.cell == 0xFFFF
          && !locateAddress(l, m, 0xFA0010).valid() && !locateAddress(l, m, 0xE00000).valid()
          && locateAddress(l, m, 0x1000).region == R::StRam,
          "gamecart: address -> cell in both halves (mirrors included), $FA0000 no longer shown");
    // La relecture de la note du Bus pour une adresse relogée tombe sur la même cellule.
    HeatMap heat;
    ste.attachHeatMap(&heat);
    heat.setManualClock(4096);
    ste.bus.heatNoteAccess(0xDC0002, 2, false, true);
    ste.bus.heatNoteAccess(0xFA0010, 2, false, true);   // plus le port : rien à noter
    ste.attachHeatMap(nullptr);
    check(heat.stamp(HeatMap::Master, R::Cart, uint32_t(a.cell) << HeatMap::kCellShift) == 0,
          "gamecart: an access at $FA0000 is not recorded in the cartridge region");
    // (Hors instruction, l'accès est celui de l'hôte : noté Master.)
    check(heat.stamp(HeatMap::Master, R::Cart, uint32_t(b.cell) << HeatMap::kCellShift) != 0,
          "the cell the Bus records is the cell the map shows at that address");
    // Surveillance d'une plage qui franchit la moitié de la cartouche relogée : deux
    // intervalles CPU, un par fenêtre.
    CellRange cr;
    cr.valid = true;
    cr.region = R::Cart;
    cr.lo = 0x7FFE;
    cr.hi = 0x8001;
    const std::vector<WatchSpan> ws = watchSpans(m, cr);
    check(ws.size() == 2 && ws[0].lo == 0xD8FFFCu && ws[0].hi == 0xD8FFFFu && ws[1].lo == 0xDC0000u
          && ws[1].hi == 0xDC0003u, "watch: a range across the gamecart halves gives two CPU intervals");
    ste.bus.gameCart = false;
    m = describeBus(ste.bus);
    check(cellAddress(m, R::Cart, 0) == 0xFA0000u && locateAddress(l, m, 0xFA0010).cell == 8,
          "bit cleared: back to $FA0000");
}

// ---- Repères écrits : axe des adresses, noms de région, minicarte -----------------------------
void testLabelsAndMinimap() {
    const MemoryMap map = fullMap();
    const double lineH = 17.0, w = 520, h = 700;
    int cases = 0, overlaps = 0, cut = 0, offTick = 0, empty = 0, focusMissing = 0;
    for (bool bottomUp : {true, false})
        for (int rowCells : {512, 80, 16})
            for (bool fill : {true, false}) {
                Options o;
                o.bottomUp = bottomUp;
                o.rowCells = rowCells;
                const Layout l = makeLayout(map, o);
                for (double zoom : {0.0, 0.7, 1.0, 1.6, 2.0, 3.0, 4.7, 8.0, 11.0, 16.0, 17.5, 24.0, 40.0, 64.0}) {
                    for (int c = 0; c < int(l.columns.size()); ++c) {
                        const Column& col = l.columns[std::size_t(c)];
                        const double colTop = col.y;
                        // Balayage vertical de la colonne, bords compris.
                        for (int k = 0; k <= 12; ++k) {
                            Transform t = fit(l, w, h, fill);
                            const double cy = colTop + col.rows * (double(k) / 12.0);
                            if (zoom > 0) centreOn(t, l, w, h, col.x + 3.0, cy, zoom);
                            const uint32_t fr = uint32_t(std::min<double>(col.rows - 1, col.rows * k / 12.0));
                            for (int f = 0; f < 2; ++f) {
                                const std::vector<AxisLabel> v = axisLabels(l, t, w, h, c, lineH, f ? 0 : -1, fr);
                                ++cases;
                                const VisibleSpan vs = visibleSpan(l, t, w, h, c);
                                bool visibleCells = false;
                                for (int i = 0; vs.any && i < col.segs; ++i) {
                                    const Segment& seg = col.seg[i];
                                    visibleCells |= vs.row0 < seg.row0 + seg.rows && vs.row1 > seg.row0;
                                }
                                if (visibleCells && v.empty()) ++empty;
                                bool hasFocus = !f;
                                for (std::size_t i = 0; i < v.size(); ++i) {
                                    if (v[i].y < -1e-9 || v[i].y + lineH > h + 1e-9) ++cut;
                                    if (v[i].tick < 0 || v[i].tick > h) ++offTick;
                                    if (i && v[i].y - v[i - 1].y < lineH + kAxisLabelGap - 1e-9) ++overlaps;
                                    hasFocus = hasFocus || v[i].focus;
                                }
                                // Le repère est là dès que son trait est à l'écran.
                                if (f) {
                                    const double ya = t.toScreenY(rowEdge(l, col, col.seg[0].row0 + fr));
                                    const double yb = t.toScreenY(rowEdge(l, col, col.seg[0].row0 + fr + 1));
                                    const double tick = std::fabs(yb - ya) >= lineH ? (ya + yb) * 0.5 : ya;
                                    if (tick >= 0 && tick <= h && !hasFocus) ++focusMissing;
                                }
                            }
                        }
                    }
                }
            }
    std::printf("[heatview] axis labels: %d views checked\n", cases);
    check(overlaps == 0, "axis: no two labels overlap, at every scale, both directions");
    check(cut == 0, "axis: no label is cut at the top or the bottom of the view");
    check(offTick == 0, "axis: every label's tick is in the view");
    check(empty == 0, "axis: a visible memory segment always has at least one label");
    check(focusMissing == 0, "axis: the focus label is always shown when its tick is in the view");
    // Le cas vu sur capture : en haut de vue, la ligne du bord rentrée sous la suivante.
    {
        Options o;
        const Layout l = makeLayout(map, o);
        Transform t = fit(l, w, h, true);
        centreOn(t, l, w, h, l.columns[0].x + 3.0, l.height - 0x6200 / 1024.0, 6.0);
        for (double dy = 0; dy < 40; dy += 0.25) {
            Transform u = t;
            u.panY += dy / u.sy;
            const auto v = axisLabels(l, u, w, h, 0, lineH);
            for (std::size_t i = 1; i < v.size(); ++i)
                if (v[i].y - v[i - 1].y < lineH) { check(false, "axis: top-edge sweep keeps labels apart"); i = v.size(); dy = 99; }
        }
    }
    // Noms de région : entiers dans la vue, dans la plage quand elle a la place.
    double y = 0;
    check(placeTag(690, 600, 720, 0, 700, lineH, y) && y == 700 - lineH, "tag: pushed up into the view (VEC at the bottom)");
    check(placeTag(-5, -100, 300, 0, 700, lineH, y) && y == 0, "tag: pushed down at the top");
    check(placeTag(200, 150, 400, 0, 700, lineH, y) && y == 200, "tag: in place when it fits");
    check(placeTag(395, 150, 400, 0, 700, lineH, y) && y == 400 - lineH, "tag: kept inside its range");
    check(placeTag(100, 95, 105, 0, 700, lineH, y) && y >= 0 && y + lineH <= 700, "tag: range shorter than the text");
    check(!placeTag(100, 710, 900, 0, 700, lineH, y) && !placeTag(100, -50, 0, 0, 700, lineH, y),
          "tag: range off screen, no tag");
    check(!placeTag(0, 0, 10, 0, 10, lineH, y), "tag: view lower than the text, no tag");
    // Minicarte : un accès faible reste lisible, l'ordre des niveaux tient, le fond se
    // détache du cadre, le vide reste transparent.
    auto luma = [](uint32_t c) { return (299u * ((c >> 16) & 255u) + 587u * ((c >> 8) & 255u) + 114u * (c & 255u)) / 1000u; };
    HeatCell faint, strong, bgOnly, none;
    faint.k[HeatMap::Write] = 8;
    strong.k[HeatMap::Write] = 255;
    bgOnly.bg = 0;
    none.flags = kVoid;
    check(luma(minimapColor(faint)) >= 2 * luma(composeColor(faint, false)) && luma(minimapColor(faint)) >= 40,
          "minimap: a faint access is raised to a readable level");
    check(luma(minimapColor(strong)) >= luma(minimapColor(faint)), "minimap: level order kept");
    check(luma(minimapColor(bgOnly)) > luma(composeColor(bgOnly, false)), "minimap: background lifted");
    check(minimapColor(none) == 0, "minimap: void stays transparent");
    ColumnImage img;
    img.w = 2; img.h = 1; img.dirty0 = 0; img.dirty1 = 1;
    img.cells = {faint, strong};
    img.px = {composeColor(faint, true), composeColor(strong, true)};
    boostMinimap(img);
    check(img.px[0] == minimapColor(faint) && img.px[1] == minimapColor(strong), "minimap: dirty rows recoloured");
    // Raccourcis par caractère (disposition hôte), pas par position QWERTY.
    check(mapKeyForChar('=') == MapKey::ZoomIn && mapKeyForChar('+') == MapKey::ZoomIn
          && mapKeyForChar('-') == MapKey::ZoomOut && mapKeyForChar('c') == MapKey::Clear
          && mapKeyForChar('C') == MapKey::Clear && mapKeyForChar('g') == MapKey::GoTo
          && mapKeyForChar(')') == MapKey::None && mapKeyForChar(0xE9) == MapKey::None
          && mapKeyForChar('q') == MapKey::None, "shortcuts by character");
}

// ---- Lot 3 : cycle de vie de la session -----------------------------------------------------
void testSession() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::St);
    const uint32_t fast = m.bus.mmuFastLimitNow();
    bool ok = true;
    {
        Session s;
        s.frame(m, Presence::Shown, false);
        ok = ok && s.attached() && m.bus.heatSink() == s.map() && m.bus.cpuFastLimitNow() == 0;
        check(ok, "shown: attached, CPU shortcuts closed");
        HeatMap* first = s.map();
        first->setManualClock(1024);
        first->note(HeatMap::Write, R::StRam, 0x800, 2);
        s.frame(m, Presence::Shown, false);
        check(s.map() == first && s.attaches() == 1 && first->allocatedPages() == 1,
              "shown again: same map, no re-attach, nothing lost");
        s.frame(m, Presence::Hidden, false);
        check(!s.attached() && s.map() == first && m.bus.heatSink() == nullptr
              && m.bus.cpuFastLimitNow() == m.bus.mmuFastLimitNow() && m.bus.cpuFastLimitNow() == fast,
              "hidden: detached, shortcuts reopened, map kept");
        s.frame(m, Presence::Shown, true);
        check(s.attached() && s.map() == first && first->allocatedPages() == 0 && first->detail(),
              "shown after hidden: the map is cleared (no gap passed off as live), detail on demand");
        s.frame(m, Presence::Closed, false);
        check(!s.attached() && !s.map() && m.bus.heatSink() == nullptr, "closed: detached and freed");
        // Ouvrir, replier, fermer, à travers des resets et des changements de machine.
        bool cycles = true;
        const MachineType kinds[] = {MachineType::Ste, MachineType::MegaSte, MachineType::St, MachineType::Tt};
        for (int i = 0; i < 40; ++i) {
            s.frame(m, Presence::Shown, (i & 1) != 0);
            if (i % 5 == 1) m.reset();
            if (i % 7 == 3) m.reconfigure(std::size_t(1 + (i & 3)) << 20, CpuCore::Moira, kinds[(i / 7) % 4]);
            cycles = cycles && m.bus.heatSink() == s.map() && s.map();
            const MemoryMap mm = describeBus(m.bus);
            cycles = cycles && mm[R::StRam].bytes == m.bus.ram.size() && mm[R::StRam].data == m.bus.ram.data();
            s.frame(m, (i % 3) ? Presence::Hidden : Presence::Closed, false);
            cycles = cycles && m.bus.heatSink() == nullptr && m.bus.cpuFastLimitNow() == m.bus.mmuFastLimitNow();
        }
        check(cycles, "open / collapse / close 40 times across resets and machine changes");
        s.frame(m, Presence::Shown, false);
    }
    check(m.bus.heatSink() == nullptr && m.bus.cpuFastLimitNow() == m.bus.mmuFastLimitNow(),
          "session destroyed: the machine is detached");
    Machine other(1u << 20, CpuCore::Moira, MachineType::Ste);
    {
        Session s;
        s.frame(m, Presence::Shown, false);
        s.frame(other, Presence::Shown, false);
        check(m.bus.heatSink() == nullptr && other.bus.heatSink() == s.map() && s.attaches() == 2,
              "another machine: the previous one is detached first");
    }
    check(other.bus.heatSink() == nullptr, "and released at the end");
}

// ---- Lot 4 : les plus sollicitées, par morceaux --------------------------------------------
void testHotList() {
    HeatMap heat;
    heat.setDetail(true);
    heat.setManualClock(4096);
    // Comptes connus sur trois régions et une dizaine de pages, avec des égalités.
    uint32_t x = 99;
    for (int i = 0; i < 400; ++i) {
        x = x * 1103515245u + 12345u;
        const R r = (x >> 30) == 0 ? R::Rom : (x >> 30) == 1 ? R::TtRam : R::StRam;
        const uint32_t off = ((x >> 8) % (40u << 10)) & ~1u;
        const int reps = 1 + int((x >> 4) % 7);
        for (int k = 0; k < reps; ++k) heat.note(HeatMap::Kind((x >> 2) & 3), r, off, 2);
    }
    // Référence : toutes les cellules comptées, triées.
    std::vector<HotCell> all[kKinds];
    for (int ri = 0; ri < kRegions; ++ri)
        for (std::size_t pi = 0; pi < heat.pageSlots(R(ri)); ++pi)
            if (const HeatMap::Page* p = heat.page(R(ri), pi))
                for (int k = 0; k < kKinds; ++k)
                    for (uint32_t c = 0; c < HeatMap::kCellsPerPage; ++c)
                        if (p->detail->count[k][c])
                            all[k].push_back({R(ri), uint32_t(pi) * HeatMap::kCellsPerPage + c, p->detail->count[k][c]});
    bool same = true;
    for (int k = 0; k < kKinds; ++k) {
        std::sort(all[k].begin(), all[k].end(), hotterThan);
        all[k].resize(std::min<std::size_t>(all[k].size(), 12));
        const std::vector<HotCell> got = hottest(heat, k, 12);
        same = same && got.size() == all[k].size();
        for (std::size_t i = 0; same && i < got.size(); ++i)
            same = got[i].region == all[k][i].region && got[i].cell == all[k][i].cell && got[i].count == all[k][i].count;
    }
    check(same, "hottest: the twelve most counted cells per kind, ties by region then address");

    // Par morceaux : une page par pas ; la liste publiée ne change qu'en fin de parcours.
    HotList inc;
    const std::size_t pages = heat.allocatedPages();
    std::size_t steps = 0, maxPerStep = 0;
    bool published = false;
    while (!published && steps < 10000) {
        const std::size_t before = inc.pagesScanned();
        published = inc.step(heat, 1);
        maxPerStep = std::max(maxPerStep, inc.pagesScanned() - before);
        ++steps;
        if (!published) check(!inc.ready() && inc.top(0).empty(), "nothing published before the pass ends");
    }
    bool incSame = published && inc.ready() && inc.passes() == 1;
    for (int k = 0; k < kKinds && incSame; ++k) {
        incSame = inc.top(k).size() == all[k].size();
        for (std::size_t i = 0; incSame && i < all[k].size(); ++i)
            incSame = inc.top(k)[i].cell == all[k][i].cell && inc.top(k)[i].count == all[k][i].count;
    }
    check(incSame && maxPerStep == 1 && steps == pages,
          "incremental pass, one page per step: same list as the full scan, published once");
    // Effacement : la liste publiée tombe, le parcours repart.
    heat.clear();
    inc.step(heat, 1);
    check(inc.top(0).empty() && inc.top(2).empty(), "cleared map: the published list is dropped");
    heat.note(HeatMap::Exec, R::StRam, 0x100, 2);
    while (!inc.step(heat, 4)) {}
    check(inc.top(HeatMap::Exec).size() == 1 && inc.top(HeatMap::Exec)[0].cell == 0x80, "and refilled by the next pass");
    heat.setDetail(false);
    inc.step(heat, 4);
    check(inc.top(HeatMap::Exec).empty(), "no counts (detail off): nothing published");
    HeatMap plain;
    plain.setManualClock(512);
    plain.note(HeatMap::Read, R::StRam, 0, 64);
    check(hottest(plain, HeatMap::Read, 12).empty(), "without the detail layer there is no ranking");
}

// ---- Lot 4 : plage, points de surveillance, historique ---------------------------------------
void testRangeAndHistory() {
    const MemoryMap map = fullMap();
    const Layout l = makeLayout(map, Options{});
    const CellRef a = locateAddress(l, map, 0x2010), b = locateAddress(l, map, 0x2000);
    const CellRange rg = spanCells(a, b);
    check(rg.valid && rg.lo == 0x1000 && rg.hi == 0x1008 && rg.cells() == 9, "range: address order, bounds included");
    check(!spanCells(a, locateAddress(l, map, 0xE00000)).valid && !spanCells(a, CellRef{}).valid,
          "range: one region only");

    HeatMap heat;
    heat.setDetail(true);
    heat.setManualClock(1 << 12);
    heat.note(HeatMap::Write, R::StRam, 0x2000, 4);       // cellules 0x1000, 0x1001
    heat.note(HeatMap::Write, R::StRam, 0x2000, 2);       // 0x1000 une fois de plus
    heat.note(HeatMap::Read, R::StRam, 0x2002, 2);        // 0x1001
    heat.note(HeatMap::Exec, R::StRam, 0x2012, 2);        // hors plage (0x1009)
    heat.note(HeatMap::Master, R::StRam, 0x9000, 2);      // autre page
    const RangeSummary s = summarizeRange(heat, rg);
    check(s.cells == 9 && s.touched[HeatMap::Write] == 2 && s.touched[HeatMap::Read] == 1
          && s.touched[HeatMap::Exec] == 0 && s.touched[HeatMap::Master] == 0 && s.anyTouched == 2
          && s.counts[HeatMap::Write] == 3 && s.counts[HeatMap::Read] == 1, "range summary: touched cells and counts");
    CellRange wide;
    wide.valid = true;
    wide.lo = 0;
    wide.hi = (1u << 19) - 1;
    const RangeSummary w = summarizeRange(heat, wide);
    check(w.cells == (1u << 19) && w.touched[HeatMap::Exec] == 1 && w.touched[HeatMap::Master] == 1 && w.anyTouched == 4,
          "range summary over the whole ST-RAM, cold pages skipped");

    auto spansAre = [](const std::vector<WatchSpan>& v, std::initializer_list<std::pair<uint32_t, uint32_t>> want) {
        if (v.size() != want.size()) return false;
        std::size_t i = 0;
        for (const auto& w : want) { if (v[i].lo != w.first || v[i].hi != w.second) return false; ++i; }
        return true;
    };
    check(spansAre(watchSpans(map, spanCells(b, locateAddress(l, map, 0x2004))), {{0x2000, 0x2005}}),
          "watch: one CPU interval, every byte of the last word");
    CellRange whole;
    whole.valid = true;
    whole.lo = 0;
    whole.hi = (map[R::StRam].bytes >> HeatMap::kCellShift) - 1;
    check(spansAre(watchSpans(map, whole), {{0, map[R::StRam].bytes - 1}}),
          "watch: the whole ST-RAM is one interval (no size cap)");
    CellRange tt;
    tt.valid = true;
    tt.region = R::TtRam;
    tt.lo = tt.hi = 3;
    check(spansAre(watchSpans(map, tt), {{0x01000006u, 0x01000007u}}), "watch: CPU address of the region");
    check(watchSpans(map, CellRange{}).empty(), "watch: invalid range, nothing");

    NavHistory h(3);
    auto spot = [](uint32_t cell) { NavSpot s; s.cell.column = 0; s.cell.cell = cell; s.zoom = double(cell); return s; };
    NavSpot out;
    check(!h.back(spot(0), out) && !h.canForward(), "history: empty");
    h.jumped(spot(1));
    h.jumped(spot(2));
    check(h.back(spot(3), out) && out.cell.cell == 2 && h.canForward(), "back: the place left by the last jump");
    check(h.back(spot(2), out) && out.cell.cell == 1 && !h.canBack(), "back again");
    check(h.forward(spot(1), out) && out.cell.cell == 2 && h.forward(spot(2), out) && out.cell.cell == 3
          && !h.canForward(), "forward retraces the way");
    h.jumped(spot(9));
    check(!h.canForward(), "a new jump forgets the way forward");
    for (uint32_t i = 10; i < 20; ++i) h.jumped(spot(i));
    check(h.backSize() == 3 && h.back(spot(50), out) && out.cell.cell == 19, "bounded: the oldest are forgotten");

    // Une cellule gardée par l'historique survit au masquage d'une colonne.
    const CellRef rom = locateAddress(l, map, 0xE00010);
    Options noTt;
    noTt.showTtRam = false;
    const Layout l2 = makeLayout(map, noTt);
    const CellRef moved = relocateCell(l2, rom);
    check(rom.column == 5 && moved.column == 1 && moved.cell == rom.cell && moved.region == R::Rom,
          "relocate: same cell, new column");
    check(!relocateCell(l2, locateAddress(l, map, 0x01000000)).valid() && !relocateCell(l2, CellRef{}).valid(),
          "relocate: hidden region or nothing → invalid");
}

// ---- Lot 4 : minicarte et composition au framebuffer -----------------------------------------
void testMinimap() {
    const MemoryMap map = fullMap();
    const Layout l = makeLayout(map, Options{});
    const double w = 900, h = 600;
    const Transform whole = fit(l, w, h, true);
    check(!minimapWanted(l, whole, w, h), "minimap: not at the whole-memory view");
    Transform z = whole;
    zoomAt(z, l, w, h, 450, 300, 16.0);
    check(minimapWanted(l, z, w, h), "minimap: as soon as the view is zoomed");

    const Minimap m = placeMinimap(l, w, h, true, 0.25, 400, 10, false, 0, 0);
    check(m.shown && m.corner == 0 && m.x1 == w - 10 && m.y1 == h - 10 && m.x1 - m.x0 == 225 && m.y1 - m.y0 == 150,
          "minimap: a quarter of the view, bottom-right, same shape as the view (fill)");
    const Minimap mb = placeMinimap(l, w, h, true, 0.25, 400, 10, true, w - 50, h - 50);
    const Minimap mc = placeMinimap(l, w, h, true, 0.25, 400, 10, true, w - 50, h - 50 - 1e9);
    check(mb.corner == 1 && mb.x0 == 10 && mc.corner == 0, "minimap: moves away from the selection");
    const Minimap mt = placeMinimap(l, w, h, true, 0.25, 400, 10, true, 20, h - 20);
    check(mt.corner == 0, "selection elsewhere: stays bottom-right");
    const Minimap capped = placeMinimap(l, 4000, 3000, true, 0.25, 300, 10, false, 0, 0);
    check(capped.shown && capped.x1 - capped.x0 == 300 && capped.y1 - capped.y0 == 225, "largest side capped");
    const Minimap noFill = placeMinimap(l, w, h, false, 0.25, 400, 10, false, 0, 0);
    check(noFill.shown && std::fabs((noFill.x1 - noFill.x0) / (noFill.y1 - noFill.y0) - l.width / l.height) < 0.02,
          "minimap without fill: the canvas shape");
    check(!placeMinimap(l, 150, 120, true, 0.25, 400, 10, false, 0, 0).shown, "tiny view: no minimap");

    double x0, y0, x1, y1;
    minimapFrame(m, whole, w, h, x0, y0, x1, y1);
    check(std::fabs(x0 - m.x0) < 1e-6 && std::fabs(x1 - m.x1) < 1e-6 && std::fabs(y0 - m.y0) < 1e-6
          && std::fabs(y1 - m.y1) < 1e-6, "frame of the whole view = the whole minimap");
    minimapFrame(m, z, w, h, x0, y0, x1, y1);
    check(x1 - x0 < (m.x1 - m.x0) * 0.5 && x0 >= m.x0 && y1 <= m.y1, "frame of a zoomed view: inside, smaller");
    // Clic dans la vignette → centre ; le cadre se recentre sous le clic.
    double cx = 0, cy = 0;
    const double px = m.x0 + (m.x1 - m.x0) * 0.3, py = m.y0 + (m.y1 - m.y0) * 0.6;
    check(minimapToCanvas(m, l, px, py, false, cx, cy), "click inside the minimap");
    centreOn(z, l, w, h, cx, cy, z.zoom);
    minimapFrame(m, z, w, h, x0, y0, x1, y1);
    check(std::fabs((x0 + x1) * 0.5 - px) < 1.0 && std::fabs((y0 + y1) * 0.5 - py) < 1.0,
          "the view frame centres on the click");
    check(!minimapToCanvas(m, l, m.x0 - 5, py, false, cx, cy) && minimapToCanvas(m, l, m.x0 - 5, py, true, cx, cy)
          && cx == 0.0, "outside: refused, or kept on the edge while dragging");

    // Composition au framebuffer : ×2 = deux fois plus de texels réduits, même rectangle.
    HeatMap heat;
    heat.setManualClock(1 << 14);
    heat.note(HeatMap::Write, R::StRam, 0x4000, 0x100);
    LevelTable lv;
    lv.configure(25, kPalFrame, true);
    ColumnImage one, two;
    // Vue assez petite pour que les lignes restent réduites même au double.
    const double sw = w / 3, sh = h / 3;
    const Transform small = fit(l, sw, sh, true);
    composeColumn(params(heat, map, l, lv, small, sw, sh), 0, one);
    composeColumn(params(heat, map, l, lv, scaledTransform(small, 2.0), 2 * sw, 2 * sh), 0, two);
    check(one.pooledY && two.pooledY && std::abs(two.h - 2 * one.h) <= 2 && std::fabs(two.x0 / 2 - one.x0) <= 1.0
          && std::fabs(two.y1 / 2 - one.y1) <= 1.0, "framebuffer resolution: twice the texels, same place");
    const Transform s2 = scaledTransform(z, 2.0);
    check(s2.panX == z.panX && s2.sx == 2 * z.sx && s2.zoom == 2 * z.zoom && hitScreen(l, s2, 800, 400).cell
          == hitScreen(l, z, 400, 200).cell, "scaled transform: same canvas under the same logical point");
}

// ---- Banc chronométré (hors palier) -------------------------------------------------------
void bench() {
    using clk = std::chrono::steady_clock;
    LevelTable lv;
    for (uint32_t mb : {1u, 4u, 14u}) {
        std::vector<uint8_t> ram(std::size_t(mb) << 20);
        uint32_t x = 12345;
        for (auto& b : ram) { x = x * 1103515245u + 12345u; b = uint8_t(x >> 24); }
        MemoryMap map = fullMap();
        map[R::TtRam].bytes = 0;
        map[R::StRam].bytes = uint32_t(ram.size());
        map[R::StRam].data = ram.data();
        map[R::StRam].dataBytes = uint32_t(ram.size());
        const Layout l = makeLayout(map, Options{});
        for (int regime = 0; regime < 3; ++regime) {
            // 0 : tout chaud (chaque cellule, quatre types, dans l'horizon) ;
            // 1 : presque tout froid, trace activée ; 2 : idem, trace coupée.
            HeatMap heat;
            lv.configure(25, kPalFrame, regime != 2);
            heat.setManualClock(1 << 16);
            for (int k = 0; k < kKinds; ++k) heat.note(HeatMap::Kind(k), R::StRam, 0, uint32_t(ram.size()));
            if (regime) {
                heat.setManualClock((1 << 16) + int64_t(lv.horizon() + 100) * 512);
                heat.note(HeatMap::Write, R::StRam, 0x10000, 256);   // un peu de chaud
            }
            for (int view = 0; view < 2; ++view) {
                const double w = 1200, h = 900;
                Transform t = fit(l, w, h, true);
                // Vue zoomée : 2 px par cellule, au milieu de la colonne ST-RAM.
                if (view) centreOn(t, l, w, h, l.columns[0].x + l.rowCells * 0.5,
                                   l.height - l.columns[0].rows * 0.5, 2.0);
                std::vector<double> ms;
                ColumnImage img;
                for (int rep = 0; rep < 9; ++rep) {
                    const auto t0 = clk::now();
                    for (std::size_t c = 0; c < l.columns.size(); ++c)
                        composeColumn(params(heat, map, l, lv, t, w, h), int(c), img);
                    ms.push_back(std::chrono::duration<double, std::milli>(clk::now() - t0).count());
                }
                std::sort(ms.begin(), ms.end());
                std::size_t texels = 0;
                for (std::size_t c = 0; c < l.columns.size(); ++c) {
                    composeColumn(params(heat, map, l, lv, t, w, h), int(c), img);
                    texels += img.cells.size();
                }
                std::printf("[heatview-bench] %2u MB ST-RAM  %-22s  %-6s  %7zu texels  median %7.3f ms  min %7.3f ms\n",
                            mb, regime == 0 ? "all hot" : regime == 1 ? "almost all cold, trail" : "almost all cold",
                            view ? "zoomed" : "fit", texels, ms[ms.size() / 2], ms[0]);
            }
        }
        // Lot 4 : les plus sollicitées (inspecteur), tout compté, comptes distincts —
        // le pire cas du seuil du tas. Pas de 128 pages (celui de la fenêtre) et
        // parcours complet.
        HeatMap counted;
        counted.setDetail(true);
        counted.setManualClock(1 << 16);
        for (int k = 0; k < kKinds; ++k) counted.note(HeatMap::Kind(k), R::StRam, 0, uint32_t(ram.size()));
        for (std::size_t pi = 0; pi < counted.pageSlots(R::StRam); ++pi)
            if (const HeatMap::Page* p = counted.page(R::StRam, pi))
                for (int k = 0; k < kKinds; ++k)
                    for (uint32_t c = 0; c < HeatMap::kCellsPerPage; ++c)
                        const_cast<uint32_t&>(p->detail->count[k][c]) = uint32_t(pi * HeatMap::kCellsPerPage + c + 1);
        // Deux répartitions : comptes croissants avec l'adresse (chaque cellule bat la
        // tête du tas : le pire cas), puis pseudo-aléatoires (le cas courant).
        for (int order = 0; order < 2; ++order) {
            if (order)
                for (std::size_t pi = 0; pi < counted.pageSlots(R::StRam); ++pi)
                    if (const HeatMap::Page* p = counted.page(R::StRam, pi))
                        for (int k = 0; k < kKinds; ++k)
                            for (uint32_t c = 0; c < HeatMap::kCellsPerPage; ++c) {
                                x = x * 1103515245u + 12345u;
                                const_cast<uint32_t&>(p->detail->count[k][c]) = 1 + (x >> 8);
                            }
            HotList hl;
            std::vector<double> steps;
            const auto t0 = clk::now();
            for (bool done = false; !done;) {
                const auto s0 = clk::now();
                done = hl.step(counted, 32);
                steps.push_back(std::chrono::duration<double, std::milli>(clk::now() - s0).count());
            }
            const double pass = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
            std::sort(steps.begin(), steps.end());
            std::printf("[heatview-bench] %2u MB ST-RAM  hottest (inspector, %s counts): %zu steps of 32 pages, "
                        "worst %.3f ms, median %.3f ms, whole pass %.2f ms\n", mb, order ? "random" : "increasing",
                        steps.size(), steps.back(), steps[steps.size() / 2], pass);
        }
    }
}
// Banc sur machine réelle (NEOST_HEATVIEW_ROM) : débit sans carte, carte attachée
// par la session, puis session fermée ; et coût de composition par trame, complète
// contre incrémentale (même algorithme que la fenêtre, hors téléversement GL).
void benchMachine(const char* rom, std::size_t ramBytes) {
    using clk = std::chrono::steady_clock;
    Machine m(ramBytes, CpuCore::Moira, MachineType::Ste);
    if (!m.loadTos(rom)) { std::printf("[heatview-bench] cannot load %s\n", rom); return; }
    m.freezeHostClocks();
    m.reset();
    // Bureau atteint et stable avant de mesurer (le démarrage n'a pas la charge du bureau).
    for (int i = 0; i < 1500; ++i) m.runFrame();
    auto run = [&](int frames) {
        const auto t0 = clk::now();
        for (int i = 0; i < frames; ++i) m.runFrame();
        return double(frames) / std::chrono::duration<double>(clk::now() - t0).count();
    };
    // Trois tours entrelacés : jamais attachée, attachée par la session, session fermée.
    Session s;
    std::vector<double> d0, d1, d2;
    for (int rep = 0; rep < 5; ++rep) {
        d0.push_back(run(200));
        s.frame(m, Presence::Shown, false);
        d1.push_back(run(200));
        s.frame(m, Presence::Hidden, false);
        s.frame(m, Presence::Closed, false);
        d2.push_back(run(200));
    }
    auto med = [](std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
    std::printf("[heatview-bench] %zu MB EmuTOS desktop, median of 5: %.0f fps before, %.0f fps attached (x%.2f), "
                "%.0f fps after close (x%.3f, sink %s)\n", ramBytes >> 20, med(d0), med(d1), med(d0) / med(d1),
                med(d2), med(d0) / med(d2), m.bus.heatSink() ? "STILL ATTACHED" : "detached");
    // Composition : la vue de la fenêtre au cadrage et à 2 px par cellule.
    for (int trail = 1; trail >= 0; --trail)
        for (int view = 0; view < 2; ++view) {
            s.frame(m, Presence::Shown, false);
            HeatMap& heat = *s.map();
            const MemoryMap map = describeBus(m.bus);
            const Layout l = makeLayout(map, Options{});
            LevelTable lv;
            lv.configure(25, m.frameCycles(), trail != 0);
            const double w = 1150, h = 640;
            Transform t = fit(l, w, h, true);
            if (view) centreOn(t, l, w, h, l.columns[0].x + 256, l.height - 64, 2.0);
            for (int i = 0; i < 60; ++i) m.runFrame();
            std::vector<ColumnImage> imgs(l.columns.size());
            std::vector<ComposeScratch> scr(l.columns.size());
            std::vector<uint32_t> ch[kRegions];
            double full = 0, inc = 0, glow = 0;
            uint64_t rows = 0, allRows = 0;
            uint32_t since = heat.syncClock();
            const int frames = 120;
            for (int f = 0; f < frames; ++f) {
                m.runFrame();
                const uint32_t now = heat.syncClock();
                ComposeParams p;
                p.heat = &heat; p.map = &map; p.layout = &l; p.levels = &lv; p.t = t;
                p.viewW = w; p.viewH = h; p.now = now;
                auto t0 = clk::now();
                for (std::size_t c = 0; c < l.columns.size(); ++c) {
                    ColumnImage img;
                    composeColumn(p, int(c), img);
                    allRows += uint64_t(img.h);
                }
                full += std::chrono::duration<double, std::milli>(clk::now() - t0).count();
                t0 = clk::now();
                for (int r = 0; r < kRegions; ++r) changedPages(heat, Region(r), kShowAll, since, lv.horizon(), false, ch[r]);
                ComposeParams pi = p;
                if (f) for (int r = 0; r < kRegions; ++r) pi.changed[r] = &ch[r];
                for (std::size_t c = 0; c < l.columns.size(); ++c) {
                    ComposeStats st;
                    composeColumn(pi, int(c), imgs[c], &st, &scr[c]);
                    if (f) rows += st.rowsComposed;
                }
                const double d = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
                if (f) inc += d;
                t0 = clk::now();
                if (!view) {
                    std::vector<uint32_t> g;
                    int gw = 0, gh = 0;
                    for (const ColumnImage& img : imgs) glowImage(img.cells.data(), img.w, img.h, g, gw, gh);
                    glow += std::chrono::duration<double, std::milli>(clk::now() - t0).count();
                }
                since = now;
            }
            std::printf("[heatview-bench] %zu MB live %-6s trail %-3s: full %6.3f ms, incremental %6.3f ms "
                        "(%4.1f%% of rows), glow %5.3f ms per frame\n",
                        ramBytes >> 20, view ? "2px" : "fit", trail ? "on" : "off", full / frames,
                        inc / (frames - 1), 100.0 * double(rows) / double(std::max<uint64_t>(1, allRows - allRows / frames)),
                        view ? 0.0 : glow / frames);
        }
}
// ---- Chasse du 2026-11-30 : règles de la vue -----------------------------------------
void testHuntFixesView() {
    // B1 — Cumulative : un accès noté dans la MÊME tranche que la composition précédente,
    // après elle, est recomposé (partielle == complète).
    {
        const MemoryMap m = stOnly(512u << 10);
        const Layout l = makeLayout(m, Options{});
        const double w = 600, h = 400;
        const Transform t = fit(l, w, h, true);
        HeatMap heat;
        heat.setDetail(true);
        heat.setManualClock(100 * 512 + 10);
        heat.note(HeatMap::Read, R::StRam, 0x1000, 2);
        LevelTable lv;
        lv.configure(25, kPalFrame, true);
        ComposeParams p = params(heat, m, l, lv, t, w, h);
        p.cumulative = true;
        p.now = heat.syncClock();
        p.maxCount = 8;
        ColumnImage img;
        composeColumn(p, 0, img);
        const uint32_t since = p.now;
        heat.setManualClock(100 * 512 + 110);                  // même tranche
        heat.note(HeatMap::Write, R::StRam, 0x40000, 2);
        heat.setManualClock(101 * 512 + 3);
        ComposeParams q = p;
        q.now = heat.syncClock();
        std::vector<uint32_t> ch;
        changedPages(heat, R::StRam, kShowAll, since, lv.horizon(), true, ch);
        q.changed[int(R::StRam)] = &ch;
        composeColumn(q, 0, img);
        ComposeParams f = q;
        f.changed[int(R::StRam)] = nullptr;
        ColumnImage full;
        composeColumn(f, 0, full);
        check(std::find(ch.begin(), ch.end(), 0x40u) != ch.end(), "B1: same-slice access marks its page changed");
        check(img.px == full.px, "B1: cumulative partial compose equals the full one");
        check(pagesMaxCount(heat, R::StRam, kShowAll, ch) == 1, "B1: the max over changed pages sees it");
    }
    // B2 — horizon borné avant la conversion.
    check(horizonStamps(1500, INT64_MAX) == horizonStamps(1500, int64_t(1) << 20) &&
          horizonStamps(1500, INT64_MAX) > 0 && horizonStamps(1500, INT64_MAX) <= 1500u * 2048u,
          "B2: huge frameCycles bounded, never 0, small table");
    check(horizonStamps(1, 1) == 1, "B2: at least 1");
    // B3 — valeurs non finies : la transformation reste saine.
    {
        const MemoryMap m = stOnly(1u << 20);
        const Layout l = makeLayout(m, Options{});
        const double nan = std::nan(""), inf = HUGE_VAL;
        Transform t = fit(l, 500, 300, true);
        const Transform t0 = t;
        zoomAt(t, l, 500, 300, nan, 10, 2.0);
        zoomAt(t, l, 500, 300, 10, 10, nan);
        zoomAt(t, l, 500, 300, 10, 10, inf);
        zoomAt(t, l, 500, 300, 10, 10, -1.0);
        centreOn(t, l, 500, 300, nan, 0, 4.0);
        check(t.zoom == t0.zoom && t.panX == t0.panX && t.panY == t0.panY, "B3: NaN/inf/negative inputs ignored");
        centreOn(t, l, 500, 300, l.columns[0].x + 10, 20, nan);
        check(std::isfinite(t.zoom) && std::isfinite(t.panX) && std::isfinite(t.panY), "B3: NaN zoom keeps the zoom");
        const Transform tf = fit(l, nan, 300, true);
        check(std::isfinite(tf.zoom), "B3: fit with a NaN view stays finite");
        Transform bad = t;
        bad.zoom = nan; bad.panX = inf;
        clampPan(bad, l, 500, 300);
        check(std::isfinite(bad.zoom) && bad.zoom > 0 && std::isfinite(bad.panX), "B3: a poisoned transform recovers");
        check(!makeAxis(0, 512, nan, 1.0, 500).count() && !makeAxis(0, 512, 1e300, 1.0, 500).count()
              && !makeAxis(0, 512, 0, inf, 500).count() && !makeAxis(0, 512, 0, 1e-300, 500).count(),
              "B3: makeAxis refuses non-finite or huge values (no UB conversion)");
        check(makeAxis(0, 512, 0, 1.0, 500).count() > 0, "B3: a sane axis still samples");
    }
    // B4 — registre « gamecart » du STE nommé ; pas sur ST.
    {
        Machine ste(1u << 20, CpuCore::Moira, MachineType::Ste);
        Machine st(1u << 20, CpuCore::Moira, MachineType::St);
        const auto ve = namedRanges(ste.bus), vs = namedRanges(st.bus);
        const NamedRange* ne = rangeAt(ve, R::Io, 0x1000);
        const NamedRange* ns = rangeAt(vs, R::Io, 0x1000);
        check(ne && std::string(ne->tag) == "gamecart", "B4: STE $FF9000 named gamecart");
        check(!ns || std::string(ns->tag) != "gamecart", "B4: not on ST");
    }
    // B5 — écran près de la fin de la RAM : borné à la RAM.
    {
        const ScreenGeometry g = stScreenGeometry(0x7F000, 0);
        const CellSpan sp = screenCells(g, 512u << 10);
        check(sp.first == (0x7F000u >> 1) && sp.end == ((512u << 10) >> 1), "B5: screen span stops at the end of RAM");
        check(screenCells(stScreenGeometry(0x80000, 0), 512u << 10).end == 0, "B5: a screen beyond RAM covers nothing");
        check(screenCells(g).end > ((512u << 10) >> 1), "B5: unbounded call unchanged");
    }
    // A5 — molette accumulée.
    {
        float rest = 0;
        int64_t rows = 0;
        for (int i = 0; i < 30; ++i) rows += wheelRows(0.15f, rest);
        check(rows == 4, "A5: 30 trackpad deltas of 0.15 row scroll 4 rows (truncation lost them all)");
        check(wheelRows(-0.5f, rest) == 0 && rest < 0, "A5: a change of direction drops the rest");
        rest = 0;
        check(wheelRows(std::nanf(""), rest) == 0 && rest == 0, "A5: NaN ignored");
        check(wheelRows(-3.0f, rest) == -3, "A5: whole notches");
    }
    // A8 — nom d'export.
    {
        std::string a = "/tmp/map.png", b = "/tmp/MAP.PPM", c = "/tmp/map", d = "/tmp/map.jpg", e = "/tmp/x.d/map";
        check(exportType(a) == ExportType::Png && a == "/tmp/map.png", "A8: .png");
        check(exportType(b) == ExportType::Ppm, "A8: .PPM (case-insensitive)");
        check(exportType(c) == ExportType::Png && c == "/tmp/map.png", "A8: no extension: .png appended");
        check(exportType(d) == ExportType::Unknown && d == "/tmp/map.jpg", "A8: .jpg refused");
        check(exportType(e) == ExportType::Png && e == "/tmp/x.d/map.png", "A8: a dot in the directory is not an extension");
    }
    // E1 — saisie stricte des options du harnais.
    check(optionsWordsValid("glow=1 fill=0 mode=cumulative fade=30 show=1010 row=64") && !optionsWordsValid("")
          && !optionsWordsValid("glow=2") && !optionsWordsValid("bogus=1") && !optionsWordsValid("glow")
          && !optionsWordsValid("show=12") && !optionsWordsValid("mode=fast"), "E1: options words validated");
}

void testHostEdgeCases() {
    check(parseOptions("rom=invalid").showRom && parseOptions("inspector=1 inspector=").inspector,
          "audit 1: malformed flags leave defaults and previous values alone");
    check(parseOptions("mode=cumulative mode=typo").cumulative,
          "audit 2: malformed mode leaves cumulative selected");
    check(parseOptions("show=0100 show=01x1").show == (1u << 1),
          "audit 3: malformed mask leaves the previous access filters intact");

    uint32_t address = 0;
    check(parseHexAddress(" \r\n$FF8240\r\n", address) && address == 0xFF8240,
          "audit 4: address pasted with a CRLF");
    std::string folder = "/tmp/captures/";
    check(exportType(folder) == ExportType::Unknown && folder == "/tmp/captures/",
          "audit 5: exporting to a directory path does not create a hidden PNG");
    std::string dot = "/tmp/captures/.";
    check(exportType(dot) == ExportType::Unknown && dot == "/tmp/captures/.",
          "audit 6: exporting to a dot directory is rejected");

    HeatMap heat;
    heat.setDetail(true);
    heat.setManualClock(512);
    heat.note(HeatMap::Read, R::StRam, 0, 2);
    heat.note(HeatMap::Read, R::StRam, 4096, 2);
    HotList ranking;
    ranking.step(heat, 0);
    ranking.step(heat, 1);      // Le tas contient la première page, la seconde est en attente.
    heat.setDetail(false);
    heat.setDetail(true);
    heat.note(HeatMap::Read, R::StRam, 4096, 2);
    const bool finished = ranking.step(heat, 1);
    const bool invalidated = !finished && ranking.top(HeatMap::Read).empty() && !ranking.ready();
    ranking.step(heat, 0);
    const auto& top = ranking.top(HeatMap::Read);
    check(invalidated && top.size() == 1 && top.front().cell == 2048 && top.front().count == 1,
          "audit 7: toggling detail between steps drops published and in-flight counts");
    heat.setDetail(false);
    ranking.step(heat, 1);
    check(!ranking.ready() && ranking.top(HeatMap::Read).empty(),
          "audit 8: disabling detail leaves the ranking waiting for a new pass");

    MemoryMap map = stOnly(2 * (16 + 3));
    Options options;
    options.rowCells = 16;
    options.bottomUp = false;
    const Layout partial = makeLayout(map, options);
    const CellRef start = locateAddress(partial, map, 2 * 10);
    check(stepCell(partial, start, 0, 1).cell == 18 &&
          stepCell(partial, locateAddress(partial, map, 2 * 18), 0, 1).cell == 18,
          "audit 9: down arrow reaches the last cell of a short final row");

    const Layout overview = makeLayout(stOnly(1u << 20), Options{});
    const Minimap mini = placeMinimap(overview, 800, 600, true, 0.25, 200, 8, false, 0, 0);
    double cx = 14.0, cy = 15.0;
    check(mini.shown && !minimapToCanvas(mini, overview, std::nan(""), mini.y0, true, cx, cy) &&
          cx == 14.0 && cy == 15.0, "audit 10: a non-finite minimap drag does not change the destination");
}

}  // namespace

int testHeatMapView() {
    g_checks = g_failures = 0;
    testLevels();
    testPalette();
    testAxisPartition();
    testIsolatedCellSurvives();
    testBackgroundNoMoire();
    testRoundTrips();
    testStRamBanks();
    testZoom();
    testTileGrid();
    testColdPages();
    testScreenSpot();
    testOptions();
    testLargeMemory();
    testNamedRanges();
    testPartialCompose();
    testWindowRules();
    testFreeze();
    testSession();
    testSystemVariables();
    testMachineIoBlocks();
    testRelocatedCartridge();
    testHotList();
    testRangeAndHistory();
    testMinimap();
    testLabelsAndMinimap();
    testHuntFixesView();
    testHostEdgeCases();
    std::printf("[heatview] %d checks, %d FAIL\n", g_checks, g_failures);
    if (const char* b = std::getenv("NEOST_HEATVIEW_BENCH"); b && *b == '1') {
        bench();
        if (const char* rom = std::getenv("NEOST_HEATVIEW_ROM"); rom && *rom) {
            benchMachine(rom, std::size_t(1) << 20);
            benchMachine(rom, std::size_t(4) << 20);
        }
    }
    return g_failures;
}
