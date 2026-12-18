// =============================================================================
//  HeatReport.hpp — Sorties headless de la carte de chaleur (--heatmap,
//  --heatmap-top) : l'image de toute la mémoire, dessinée par core/HeatMapView
//  comme la fenêtre du débogueur la dessinera, et la liste des cellules les plus
//  sollicitées.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "core/Bus.hpp"
#include "core/HeatMap.hpp"
#include "core/HeatMapView.hpp"
#include "core/Machine.hpp"
#include "core/Symbols.hpp"
#include "headless/Observe.hpp"
#include "util/Png.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace neost::heatreport {

// Image de toute la mémoire au cadrage complet, par core/HeatMapView : grille de
// tuiles ST-RAM, TT-RAM, puis ROM | cartouche + E/S, `width` pixels de large. Dans la
// gouttière à gauche de chaque colonne, deux rails : les régions nommées (gris
// alternés, une borne = un changement de gris) et, sur la ST-RAM, la mémoire que
// la vidéo affiche (blanc). Pas de texte ni de lueur : ce sont les affaires de la
// fenêtre. `frameCycles` = Machine::frameCycles() (durée d'une trame du fondu).
// Format choisi par l'extension : « .png » (casse indifférente) → PNG compressé
// (util/Png), sinon PPM (P6) brut.
inline bool writeHeatImage(const HeatMap& heat, const Machine& machine, const char* path,
                           const heatview::Options& opt, int64_t frameCycles, int width = 1024) {
    namespace hv = heatview;
    const Bus& bus = machine.bus;
    const hv::MemoryMap map = hv::describeBus(bus);
    // Grille de tuiles rangée pour une image au rapport par défaut ; pas de titre ici,
    // donc la disposition compacte (un simple intervalle entre deux étagères).
    const hv::Layout layout = hv::makeLayout(map, opt, hv::kDefaultAspect, 0.0);
    if (layout.columns.empty()) return false;
    // Hauteur : celle qui garderait les cellules carrées, bornée à [512, width] —
    // au moins une ligne de 1 Ko par pixel pour 512 Ko de ST-RAM.
    const int height = std::clamp(int(std::lround(double(width) * layout.height / layout.width)),
                                  std::min(512, width), width);
    const hv::Transform t = hv::fit(layout, width, height, opt.fill);
    hv::LevelTable levels;
    levels.configure(opt.fadeFrames, frameCycles, opt.trail);
    hv::ComposeParams p;
    p.heat = &heat;
    p.map = &map;
    p.layout = &layout;
    p.levels = &levels;
    p.t = t;
    p.viewW = width;
    p.viewH = height;
    p.now = heat.lastStamp();
    p.cumulative = opt.cumulative;
    p.show = opt.show;
    constexpr uint32_t kCanvas = 0xFF16171Bu;
    std::vector<uint32_t> px(std::size_t(width) * std::size_t(height), kCanvas);
    auto fill = [&](double x0, double y0, double x1, double y1, uint32_t c) {
        const int ix0 = std::max(0, int(std::floor(x0))), ix1 = std::min(width, int(std::ceil(x1)));
        const int iy0 = std::max(0, int(std::floor(y0))), iy1 = std::min(height, int(std::ceil(y1)));
        for (int y = iy0; y < iy1; ++y)
            for (int x = ix0; x < ix1; ++x) px[std::size_t(y) * std::size_t(width) + std::size_t(x)] = c;
    };
    // Fond des tuiles, à peine teinté par famille (ST-RAM, TT-RAM, périphériques),
    // comme dans la fenêtre.
    for (const hv::Column& col : layout.columns) {
        const uint32_t tint = !col.ram() ? 0xFF2A251Eu : col.seg[0].region == hv::Region::TtRam ? 0xFF25202Eu : 0xFF1F232Cu;
        fill(t.toScreenX(col.x) - 2, t.toScreenY(col.y) - 2, t.toScreenX(col.x + col.rowCells) + 2,
             t.toScreenY(col.y + col.rows) + 2, tint);
    }
    hv::ColumnImage img;
    bool missingDetail = false;
    for (std::size_t c = 0; c < layout.columns.size(); ++c) {
        if (opt.cumulative) {
            uint32_t most = 0;
            for (int s = 0; s < layout.columns[c].segs; ++s)
                most = std::max(most, hv::regionMaxCount(heat, layout.columns[c].seg[s].region, opt.show));
            p.maxCount = most;
        }
        hv::ComposeStats st;
        hv::composeColumn(p, int(c), img, &st);
        missingDetail = missingDetail || st.missingDetail;
        // Texels → pixels, au plus proche (réduit : un texel par pixel).
        const double sw = (img.x1 - img.x0) / std::max(1, img.w), sh = (img.y1 - img.y0) / std::max(1, img.h);
        for (int y = std::max(0, int(img.y0)); y < std::min(height, int(std::ceil(img.y1))); ++y) {
            const int ty = int((y + 0.5 - img.y0) / sh);
            if (ty < 0 || ty >= img.h) continue;
            for (int x = std::max(0, int(img.x0)); x < std::min(width, int(std::ceil(img.x1))); ++x) {
                const int tx = int((x + 0.5 - img.x0) / sw);
                if (tx < 0 || tx >= img.w) continue;
                const uint32_t v = img.px[std::size_t(ty) * std::size_t(img.w) + std::size_t(tx)];
                if (v >> 24) px[std::size_t(y) * std::size_t(width) + std::size_t(x)] = v;
            }
        }
    }
    // Rails : régions nommées, puis mémoire écran (ST / STE seulement : le TT et
    // le Videl du Falcon ont leurs propres modes, cf. HeatMapView stScreenGeometry).
    // Lignes d'une plage d'octets [lo, hi] dans une tuile (la part qui y tombe).
    auto rowsSpan = [&](const hv::Column& col, hv::Region r, uint32_t lo, uint32_t hi,
                        double& y0, double& y1) {
        const uint32_t cell = uint32_t(col.rowCells);
        for (int s = 0; s < col.segs; ++s) {
            const hv::Segment& g = col.seg[s];
            if (g.region != r || !g.cells) continue;
            const uint32_t cLo = std::max(lo >> HeatMap::kCellShift, g.firstCell);
            const uint32_t cHi = std::min(hi >> HeatMap::kCellShift, g.firstCell + g.cells - 1);
            if (cHi < cLo) continue;
            const uint32_t rLo = g.row0 + (cLo - g.firstCell) / cell;
            const uint32_t rHi = g.row0 + (cHi - g.firstCell) / cell;
            const double a = t.toScreenY(hv::rowTop(layout, col, rLo)), b = t.toScreenY(hv::rowTop(layout, col, rHi));
            y0 = std::min(a, b);
            y1 = std::max(a, b) + t.sy;
            return true;
        }
        return false;
    };
    const auto ranges = hv::namedRanges(bus);
    for (const hv::Column& col : layout.columns) {
        const double rx0 = t.toScreenX(col.x - layout.gutter * 0.70), rx1 = t.toScreenX(col.x - layout.gutter * 0.45);
        int alt = 0;
        for (const hv::NamedRange& n : ranges) {
            double y0 = 0, y1 = 0;
            if (!rowsSpan(col, n.region, n.lo, n.hi, y0, y1)) continue;
            fill(rx0, y0, rx1, y1, (alt++ & 1) ? 0xFF8A8F99u : 0xFF4E525Bu);
        }
    }
    const bool stVideo = bus.machine != MachineType::Tt && bus.machine != MachineType::Falcon;
    if (stVideo && opt.video) {
        const Shifter& sh = machine.shifter;
        const int mode = sh.mode == Shifter::Mode::High ? 2 : sh.mode == Shifter::Mode::Medium ? 1 : 0;
        const hv::ScreenGeometry g = hv::stScreenGeometry(sh.videoBase, mode, sh.lineWidth,
                                                          sh.hwScrollCount, sh.hwScrollPrefetch);
        const hv::CellSpan s = hv::screenCells(g, bus.ram.size());
        for (const hv::Column& col : layout.columns) {
            double y0 = 0, y1 = 0;
            if (s.end > s.first && rowsSpan(col, hv::Region::StRam, s.first << HeatMap::kCellShift,
                                            (s.end - 1) << HeatMap::kCellShift, y0, y1))
                fill(t.toScreenX(col.x - layout.gutter * 0.35), y0, t.toScreenX(col.x - layout.gutter * 0.12), y1,
                     0xFFF2F2F2u);
        }
    }
    if (missingDetail)
        std::fprintf(stderr, "[headless] heatmap: cumulative mode without counts (detail layer off)\n");
    std::fprintf(stderr, "[headless] heatmap: %dx%d, %zu column(s), %d cell(s) per row, %s, fade %d frame(s)\n",
                 width, height, layout.columns.size(), layout.rowCells,
                 opt.cumulative ? "cumulative" : "recent", opt.fadeFrames);
    if (png::hasPngExtension(path)) return png::write(path, px.data(), width, height);
    return observe::writePpm(path, px.data(), width, height);
}

// Adresse affichable d'une cellule : l'adresse CPU de la région (ST-RAM : index
// physique, égal à l'adresse logique en traduction identité ; cartouche : la
// fenêtre décodée à cet instant, relogée ou non — cf. heatview::describeBus).
inline uint32_t displayAddress(const Bus& bus, HeatMap::Region r, uint32_t off) {
    return heatview::cellAddress(heatview::describeBus(bus), r, off >> HeatMap::kCellShift)
         + (off & HeatMap::kCellMask);
}

// Symbole le plus proche en dessous, s'il est à moins d'1 Ko (au-delà, le nom ne
// dit plus rien de la cellule).
inline std::string symbolSuffix(const SymbolTable& symbols, uint32_t addr) {
    uint32_t off = 0;
    const std::string name = symbols.nameFor(addr, &off);
    if (name.empty() || off >= 0x400) return {};
    if (!off) return " <" + name + ">";
    char buf[16];
    std::snprintf(buf, sizeof buf, "+$%X", static_cast<unsigned>(off));
    return " <" + name + buf + ">";
}

// Par type, les N cellules aux plus grands comptes (couche détail requise) :
//   heat: R $00ABCD count=… pc=$…        (lecture/écriture : PC du dernier accès CPU)
//   heat: X $00ABCD count=…              (exécution)
//   heat: M $00ABCD count=… src=disk     (autre maître)
// Le classement est celui de l'inspecteur de la fenêtre (heatview::hottest) : même
// ordre, compte décroissant puis région et adresse croissantes.
inline void printTop(const HeatMap& heat, const Bus& bus, const SymbolTable& symbols, int n) {
    static const char kLetter[HeatMap::kKinds] = { 'R', 'W', 'X', 'M' };
    static const char* const kSource[] = { "none", "blitter", "disk", "sound", "host" };
    const int addrDigits = bus.addressMask() > 0xFFFFFFu ? 8 : 6;
    for (int k = 0; k < HeatMap::kKinds; ++k) {
        for (const heatview::HotCell& h : heatview::hottest(heat, k, n)) {
            const uint32_t off = h.cell << HeatMap::kCellShift;
            const uint32_t addr = displayAddress(bus, h.region, off);
            std::printf("heat: %c $%0*X count=%u", kLetter[k], addrDigits, addr, h.count);
            const auto kind = HeatMap::Kind(k);
            if (kind == HeatMap::Read || kind == HeatMap::Write) {
                const uint32_t pc = heat.lastPc(kind, h.region, off);
                std::printf(" pc=$%0*X%s", addrDigits, pc, symbolSuffix(symbols, pc).c_str());
            } else if (kind == HeatMap::Master) {
                const auto src = static_cast<unsigned>(heat.masterSource(h.region, off));
                std::printf(" src=%s", src < 5 ? kSource[src] : "?");
            }
            std::printf("%s\n", symbolSuffix(symbols, addr).c_str());
        }
    }
}

}  // namespace neost::heatreport
