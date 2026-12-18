// =============================================================================
//  HeatMapCanvas.cpp — la carte de la fenêtre « Memory Heatmap » : vue, souris,
//  composition incrémentale, textures et repères dessinés par-dessus (grille,
//  axe des adresses, valeurs, symboles, régions, repère vidéo, survol,
//  sélection, plage, minicarte). Cf. HeatMapWindow.hpp ; les règles viennent de
//  core/HeatMapView.
//
//  Écran haute densité : la composition se fait à la résolution du FRAMEBUFFER
//  (S.fbScale pixels par pixel logique, hv::scaledTransform), puis l'image est
//  posée dans le rectangle logique. Les coordonnées d'une ColumnImage sont donc
//  des pixels du framebuffer ; tout ce qui la place ou l'échantillonne divise
//  par l'échelle.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/HeatMapWindowState.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/DebugWindows.hpp"
#include "gui/UiCommon.hpp"

namespace {

using Region = hv::Region;

constexpr ImU32 kCanvasBg   = IM_COL32(22, 23, 27, 255);    // = fond du rendu headless
constexpr ImU32 kAxisBg     = IM_COL32(16, 17, 20, 255);
constexpr ImU32 kLabelBg    = IM_COL32(0, 0, 0, 150);
constexpr ImU32 kLabelInk   = IM_COL32(205, 208, 218, 230);
constexpr ImU32 kDimInk     = IM_COL32(150, 154, 166, 220);
constexpr ImU32 kSelect     = IM_COL32(255, 214, 64, 255);
constexpr ImU32 kVideo      = IM_COL32(242, 242, 242, 255);
constexpr ImU32 kSymbol     = IM_COL32(255, 120, 220, 235);
constexpr ImU32 kRange      = IM_COL32(110, 255, 200, 235);
// Cartes des tuiles, par famille : ST-RAM (bleu-gris), TT-RAM (violet-gris),
// ROM / cartouche / E/S (brun-gris). Des teintes à peine marquées, sur le fond sombre.
constexpr ImU32 kCardBg[3]    = {IM_COL32(29, 36, 50, 255), IM_COL32(40, 31, 52, 255), IM_COL32(46, 38, 28, 255)};
constexpr ImU32 kCardEdge[3]  = {IM_COL32(66, 88, 128, 255), IM_COL32(104, 74, 136, 255), IM_COL32(128, 102, 62, 255)};
constexpr ImU32 kTitleInk[3]  = {IM_COL32(146, 172, 220, 240), IM_COL32(190, 158, 228, 240), IM_COL32(222, 188, 132, 240)};
constexpr ImU32 kCardFocus    = IM_COL32(200, 206, 222, 255);

// Minicarte : un quart de la vue au plus, 300 px de grand côté, à 10 px du bord.
constexpr double kMiniFrac = 0.24, kMiniMaxPx = 300.0, kMiniMargin = 10.0;
constexpr float  kMiniButton = 18.0f;

// Lueur : mélange ADDITIF le temps d'une image, puis retour au mélange que le
// moteur OpenGL2 d'ImGui pose pour tout son rendu (glBlendFunc(GL_SRC_ALPHA,
// GL_ONE_MINUS_SRC_ALPHA), imgui_impl_opengl2.cpp, SetupRenderState). Ces rappels ne
// touchent QUE le mélange. ⚠ Pas de DrawCallback_ResetRenderState : dans ce moteur,
// il rappelle SetupRenderState, qui EMPILE les matrices de projection et de vue
// (glPushMatrix) qu'un seul dépilement par rendu ne compense pas — les piles
// débordaient (GL_STACK_OVERFLOW) et le plein écran comme la borne restaient noirs
// pour toute la session. glPopAttrib restaure le mélange en fin de rendu.
void glowBlendOn(const ImDrawList*, const ImDrawCmd*) { glBlendFunc(GL_SRC_ALPHA, GL_ONE); }
void glowBlendOff(const ImDrawList*, const ImDrawCmd*) { glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }

// `need` (facultatif) : rangées réellement recomposées — seules leurs suites
// contiguës sont téléversées, pas toute la bande [row0, row1).
void uploadTexture(GLuint& tex, int& tw, int& th, const uint32_t* px, int w, int h, int row0, int row1,
                   bool linear, const std::vector<uint8_t>* need = nullptr) {
    if (!tex) {
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        const GLint f = linear ? GL_LINEAR : GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        tw = th = 0;
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (tw != w || th != h) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, px);
        tw = w;
        th = h;
    } else if (row1 > row0) {
        auto put = [&](int a, int b) {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, a, w, b - a, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV,
                            px + std::size_t(a) * std::size_t(w));
        };
        if (!need || int(need->size()) < row1) { put(row0, row1); return; }
        for (int r = row0; r < row1;) {
            if (!(*need)[std::size_t(r)]) { ++r; continue; }
            int e = r + 1;
            while (e < row1 && (*need)[std::size_t(e)]) ++e;
            put(r, e);
            r = e;
        }
    }
}

// Le segment d'une région dans la disposition, et sa colonne.
const hv::Segment* segmentOf(const hv::Layout& l, Region r, uint32_t cell, int* column = nullptr) {
    for (std::size_t c = 0; c < l.columns.size(); ++c)
        for (int s = 0; s < l.columns[c].segs; ++s)
            if (l.columns[c].seg[s].region == r && l.columns[c].seg[s].contains(cell)) {
                if (column) *column = int(c);
                return &l.columns[c].seg[s];
            }
    return nullptr;
}

void labelBox(ImDrawList* dl, ImVec2 at, const char* text, ImU32 ink, ImU32 bg = kLabelBg) {
    const ImVec2 sz = ImGui::CalcTextSize(text);
    dl->AddRectFilled(ImVec2(at.x - 2, at.y), ImVec2(at.x + sz.x + 2, at.y + sz.y), bg, 2.0f);
    dl->AddText(at, ink, text);
}

// Une famille de colonnes (la vue, ou la minicarte) : composition incrémentale et
// téléversement pour la transformation `t` et la taille `w × h`, en pixels du
// FRAMEBUFFER. La clé de chaque colonne dit pour quelle vue son image vaut : tout
// changement de vue, d'options ou d'échelle la recompose entièrement. Renvoie les
// rangées recomposées.
uint64_t composeSet(HeatWindow& S, std::vector<HeatColumnCache>& cols, const HeatMap* heat, const hv::MemoryMap& mem,
                    const hv::Transform& t, double w, double h, uint32_t now, bool clockMoved, bool refresh,
                    bool wantGlow, bool minimap = false) {
    const hv::Layout& L = S.layout;
    if (cols.size() != L.columns.size()) {
        for (HeatColumnCache& c : cols) {
            if (c.tex) glDeleteTextures(1, &c.tex);
            if (c.glowTex) glDeleteTextures(1, &c.glowTex);
        }
        cols.clear();
        cols.resize(L.columns.size());
    }
    const uint64_t epoch = heat ? heat->epoch() : 0;
    uint64_t rows = 0;
    for (std::size_t c = 0; c < L.columns.size(); ++c) {
        HeatColumnCache& C = cols[c];
        HeatViewKey key;
        key.zoom = t.zoom; key.sx = t.sx; key.sy = t.sy; key.panX = t.panX; key.panY = t.panY;
        key.w = w; key.h = h; key.layoutSig = S.layoutGen; key.epoch = epoch; key.horizon = S.levels.horizon();
        key.show = S.opt.show; key.cumulative = S.opt.cumulative; key.trail = S.opt.trail; key.frozen = S.frozen;
        uint32_t most = 0;
        for (int s = 0; s < L.columns[c].segs; ++s) most = std::max(most, S.regionMax[int(L.columns[c].seg[s].region)]);
        key.maxRef = S.opt.cumulative ? hv::cumulativeReference(most) : 0;
        hv::ComposeParams p;
        p.heat = heat;
        p.map = &mem;
        p.layout = &L;
        p.levels = &S.levels;
        p.t = t;
        p.viewW = w;
        p.viewH = h;
        p.now = now;
        p.cumulative = S.opt.cumulative;
        p.show = S.opt.show;
        p.maxCount = key.maxRef;
        const bool full = !C.valid || C.key != key || refresh;
        if (!full && !clockMoved) continue;                       // rien n'a pu bouger
        if (!full)
            for (int s = 0; s < L.columns[c].segs; ++s) {
                const int r = int(L.columns[c].seg[s].region);
                p.changed[r] = &S.changed[r];
            }
        hv::ComposeStats st;
        hv::composeColumn(p, int(c), C.img, &st, &C.scratch);
        rows += st.rowsComposed;
        C.key = key;
        C.valid = true;
        if (C.img.w <= 0 || C.img.h <= 0) continue;
        if (minimap) hv::boostMinimap(C.img);            // vignette lisible d'un coup d'œil
        uploadTexture(C.tex, C.texW, C.texH, C.img.px.data(), C.img.w, C.img.h, C.img.dirty0, C.img.dirty1, false,
                      &C.scratch.need);
        if (wantGlow && (C.img.dirty1 > C.img.dirty0 || !C.glowValid)) {
            hv::glowImage(C.img.cells.data(), C.img.w, C.img.h, C.glowPx, C.gw, C.gh);
            int gw = C.gw + 2, gh = C.gh + 2;
            uploadTexture(C.glowTex, C.glowW, C.glowH, C.glowPx.data(), gw, gh, 0, gh, true);
            C.glowValid = true;
        }
        if (!wantGlow) C.glowValid = false;
    }
    return rows;
}

}  // namespace

const char* heatRegionName(Region r, const hv::MemoryMap& map) {
    switch (r) {
        case Region::StRam: return "ST-RAM";
        case Region::TtRam: return map.falconFastRam ? "Fast RAM" : "TT-RAM";
        case Region::Rom:   return "ROM";
        case Region::Cart:  return "Cartridge";
        case Region::Io:    return "I/O";
        case Region::Ide:   return "IDE";
    }
    return "?";
}

namespace {
// Libellés d'une tuile, du plus complet au plus court : le titre retient le premier
// qui tient dans sa largeur (jamais tronqué).
std::vector<std::string> heatTileTitles(const hv::Column& col, const hv::MemoryMap& mem, bool bottomUp) {
    std::vector<std::string> v;
    if (!col.segs) return v;
    const hv::Segment& first = col.seg[0];
    if (col.ram()) {
        const bool tt = first.region == Region::TtRam;
        const uint32_t addr = hv::cellAddress(mem, first.region, first.firstCell);
        const uint32_t bytes = first.cells << HeatMap::kCellShift;
        char a[16], size[24];
        std::snprintf(a, sizeof a, "$%0*X", mem.addressDigits, addr);
        if (bytes >= (1u << 20) && !(bytes & 0xFFFFF)) std::snprintf(size, sizeof size, "%u MiB", bytes >> 20);
        else if (bytes >= 1024) std::snprintf(size, sizeof size, "%u KiB", bytes >> 10);
        else std::snprintf(size, sizeof size, "%u B", bytes);
        const std::string name = heatRegionName(first.region, mem);
        const std::string tag = tt ? (mem.falconFastRam ? "Fast" : "TT") : "ST";
        // Forme courte : la famille et le début du bloc en Mio (« ST 3M »).
        char mib[24];
        std::snprintf(mib, sizeof mib, "%s %uM", tag.c_str(), unsigned((first.firstCell << HeatMap::kCellShift) >> 20));
        v.push_back(name + "  " + a + "  " + size);
        v.push_back(tag + " " + a + "  " + size);
        v.push_back(tag + " " + a);
        v.push_back(a);
        v.push_back(mib);
        v.push_back(tag);
        return v;
    }
    // Tuile des périphériques : les régions dans l'ordre d'affichage, de haut en bas.
    std::string full, brief;
    for (int i = 0; i < col.segs; ++i) {
        const Region r = col.seg[bottomUp ? col.segs - 1 - i : i].region;
        if (i) { full += " | "; brief += " "; }
        full += heatRegionName(r, mem);
        brief += r == Region::Cart ? "Cart" : heatRegionName(r, mem);
    }
    v.push_back(full);
    v.push_back(brief);
    if (col.segs > 1) {
        const Region top = col.seg[bottomUp ? col.segs - 1 : 0].region;
        v.push_back(top == Region::Rom ? "ROM, I/O" : "I/O, ROM");
        v.push_back(heatRegionName(top, mem));
    }
    return v;
}
}  // namespace

void heatFreeTextures(HeatWindow& S) {
    for (std::vector<HeatColumnCache>* set : {&S.cols, &S.miniCols})
        for (HeatColumnCache& c : *set) {
            if (c.tex) glDeleteTextures(1, &c.tex);
            if (c.glowTex) glDeleteTextures(1, &c.glowTex);
            c.tex = c.glowTex = 0;
            c.texW = c.texH = c.glowW = c.glowH = 0;
            c.valid = c.glowValid = false;
        }
}

void heatZoomTo(HeatWindow& S, hv::CellRef c, double pxPerCell) {
    if (!c.valid() || !S.haveView) return;
    double cx = 0, cy = 0;
    if (!hv::cellOrigin(S.layout, c.region, c.cell, cx, cy)) return;
    hv::centreOn(S.t, S.layout, S.viewW, S.viewH, cx + 0.5, cy + 0.5, std::max(pxPerCell, S.t.zoom));
    S.atFit = false;
    S.sel = c;
}

hv::NavSpot heatHere(const HeatWindow& S) {
    hv::NavSpot s;
    s.zoom = S.t.zoom;
    s.whole = S.atFit;
    if (S.sel.valid()) {
        s.cell = S.sel;
        s.selected = true;
    } else if (S.haveView) {
        s.cell = hv::hitScreen(S.layout, S.t, S.viewW * 0.5, S.viewH * 0.5);
    }
    return s;
}

void heatJump(HeatWindow& S, hv::CellRef c, double pxPerCell) {
    if (!c.valid() || !S.haveView) return;
    S.nav.jumped(heatHere(S));
    heatZoomTo(S, c, pxPerCell);
}

void heatGoSpot(HeatWindow& S, const hv::NavSpot& s) {
    const hv::CellRef c = hv::relocateCell(S.layout, s.cell);
    if (s.selected) S.sel = c;
    if (s.whole || !c.valid()) {
        S.atFit = true;
        S.haveView = false;
        return;
    }
    double cx = 0, cy = 0;
    if (!S.haveView || !hv::cellOrigin(S.layout, c.region, c.cell, cx, cy)) return;
    hv::centreOn(S.t, S.layout, S.viewW, S.viewH, cx + 0.5, cy + 0.5, s.zoom);
    S.atFit = false;
}

void heatCanvas(App& A, HeatWindow& S, Machine& m, const HeatMap* heat, uint32_t now, ImVec2 size) {
    using clk = std::chrono::steady_clock;
    const hv::Layout& L = S.layout;
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    const float lineH = ImGui::GetTextLineHeight();
    const float charW = ImGui::CalcTextSize("0").x;
    {
        char probe[16];
        std::snprintf(probe, sizeof probe, "$%0*X", S.map.addressDigits, 0u);
        S.axisW = ImGui::CalcTextSize(probe).x + 12.0f;
    }
    size.x = std::max(size.x, S.axisW + 16.0f);
    size.y = std::max(size.y, 16.0f);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##heatcanvas", size,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
                           | ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    S.mapHovered = hovered;
    if (hovered) {
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelX);
    }
    S.origin = ImVec2(p0.x + S.axisW, p0.y);
    const double w = double(size.x - S.axisW), h = double(size.y);

    // ---- Vue : cadrage, redimensionnement ------------------------------------------
    if (S.t.fill != S.opt.fill) S.t.fill = S.opt.fill;
    if (!S.haveView || S.atFit) {
        S.t = hv::fit(L, w, h, S.opt.fill);
        S.haveView = true;
        S.atFit = true;
    } else if (w != S.viewW || h != S.viewH) {
        const double cx = S.t.toCanvasX(S.viewW * 0.5), cy = S.t.toCanvasY(S.viewH * 0.5);
        hv::centreOn(S.t, L, w, h, cx, cy, S.t.zoom);
    } else {
        hv::clampPan(S.t, L, w, h);
    }
    S.viewW = w;
    S.viewH = h;
    const double readable = hv::readableZoom(charW, lineH, 4);

    // Commandes de harnais qui demandent une vue connue.
    if (S.pend.fit) { S.pend.fit = false; S.atFit = true; S.t = hv::fit(L, w, h, S.opt.fill); }
    if (S.pend.haveSelect) {
        S.pend.haveSelect = false;
        S.sel = hv::locateAddress(L, mem, S.pend.selectAddr);
    }
    if (S.pend.zoom > 0) {
        if (S.sel.valid()) heatZoomTo(S, S.sel, S.pend.zoom);
        else {
            hv::centreOn(S.t, L, w, h, S.t.toCanvasX(w * 0.5), S.t.toCanvasY(h * 0.5), S.pend.zoom);
            S.atFit = false;
        }
        S.pend.zoom = 0;
    }
    if (S.pend.haveRange) {
        S.pend.haveRange = false;
        S.range = hv::spanCells(hv::locateAddress(L, mem, S.pend.rangeA), hv::locateAddress(L, mem, S.pend.rangeB));
    }

    // ---- Minicarte : placée AVANT la souris, ses clics ne touchent pas la carte ---------
    // Coin choisi pour ne pas couvrir la sélection quand elle est à l'écran.
    const bool miniWanted = hv::minimapWanted(L, S.t, w, h);
    S.mini = hv::Minimap{};
    if (miniWanted && S.opt.minimap) {
        double sx = 0, sy = 0, cx = 0, cy = 0;
        bool haveSel = false;
        if (S.sel.valid() && hv::cellOrigin(L, S.sel.region, S.sel.cell, cx, cy)) {
            sx = S.t.toScreenX(cx + 0.5);
            sy = S.t.toScreenY(cy + 0.5);
            haveSel = sx >= 0 && sx < w && sy >= 0 && sy < h;
        }
        S.mini = hv::placeMinimap(L, w, h, S.opt.fill, kMiniFrac, kMiniMaxPx, kMiniMargin, haveSel, sx, sy);
    }
    // Bouton de repli (coin haut-droit de la vignette) ou de dépli (coin bas-droit de la vue).
    bool miniBtn = false;
    double bx0 = 0, by0 = 0;
    if (S.mini.shown) {
        miniBtn = true;
        bx0 = S.mini.x1 - kMiniButton;
        by0 = S.mini.y0;
    } else if (miniWanted && !S.opt.minimap && w > 3 * kMiniButton && h > 3 * kMiniButton) {
        miniBtn = true;
        bx0 = w - kMiniMargin - kMiniButton;
        by0 = h - kMiniMargin - kMiniButton;
    }

    // ---- Souris -----------------------------------------------------------------------
    ImGuiIO& io = ImGui::GetIO();
    const double mx = double(io.MousePos.x - S.origin.x), my = double(io.MousePos.y - S.origin.y);
    const bool inMap = hovered && mx >= 0 && mx < w && my >= 0 && my < h;
    const bool overBtn = inMap && miniBtn && mx >= bx0 && mx < bx0 + kMiniButton && my >= by0 && my < by0 + kMiniButton;
    const bool overMini = inMap && !overBtn && S.mini.shown && mx >= S.mini.x0 && mx < S.mini.x1 && my >= S.mini.y0
                       && my < S.mini.y1;
    S.hover = (inMap && !overMini && !overBtn && !S.miniDrag) ? hv::hitScreen(L, S.t, mx, my) : hv::CellRef{};
    if (hovered) {
        if (io.MouseWheel != 0.0f && inMap && !overMini) {
            hv::zoomAt(S.t, L, w, h, mx, my, std::pow(1.25, double(io.MouseWheel)));
            S.atFit = S.t.zoom <= hv::fitZoom(L, w, h) * (1.0 + 1e-9);
        }
        if (io.MouseWheelH != 0.0f) {
            S.t.panX -= double(io.MouseWheelH) * 48.0 / S.t.sx;
            hv::clampPan(S.t, L, w, h);
            S.atFit = false;
        }
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            if (overBtn) {
                S.opt.minimap = !S.opt.minimap;
            } else if (overMini) {
                S.miniDrag = true;
            } else if (io.KeyShift && S.hover.valid()) {
                // Maj + glisser : une plage de cellules d'une même région.
                S.rangeDrag = true;
                S.rangeA = S.hover;
                S.range = hv::spanCells(S.hover, S.hover);
            } else {
                S.dragArmed = true;
                S.dragging = false;
                S.dragButton = ImGuiMouseButton_Left;
                S.dragStart = io.MousePos;
                S.dragPanX = S.t.panX;
                S.dragPanY = S.t.panY;
            }
        }
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
            S.dragArmed = S.dragging = true;
            S.dragButton = ImGuiMouseButton_Middle;
            S.dragStart = io.MousePos;
            S.dragPanX = S.t.panX;
            S.dragPanY = S.t.panY;
        }
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !overMini && !overBtn && !io.KeyShift) {
            // Double-clic : une cellule s'ouvre dans la vue qui lui va (code exécuté →
            // désassembleur, sinon vue mémoire) ; le vide revient à la carte entière.
            if (S.hover.valid()) {
                heatOpenCell(A, S, heat, S.hover, 0);
            } else {
                S.atFit = true;
                S.t = hv::fit(L, w, h, S.opt.fill);
            }
        }
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && !overMini) {
            S.ctx = S.hover;
            if (S.ctx.valid()) ImGui::OpenPopup("##heatctx");
        }
    }
    if (S.miniDrag) {
        double cx = 0, cy = 0;
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && hv::minimapToCanvas(S.mini, L, mx, my, true, cx, cy)) {
            hv::centreOn(S.t, L, w, h, cx, cy, S.t.zoom);
            S.atFit = false;
        } else {
            S.miniDrag = false;
        }
    }
    if (S.rangeDrag) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const hv::CellRange r = hv::spanCells(S.rangeA, S.hover);
            if (r.valid) S.range = r;                    // hors de la région : la plage reste
        } else {
            S.rangeDrag = false;
        }
    }
    if (S.dragArmed) {
        if (ImGui::IsMouseDown(S.dragButton)) {
            const float dx = io.MousePos.x - S.dragStart.x, dy = io.MousePos.y - S.dragStart.y;
            if (!S.dragging && dx * dx + dy * dy > 9.0f) S.dragging = true;   // au-delà de 3 px
            if (S.dragging) {
                S.t.panX = S.dragPanX - double(dx) / S.t.sx;
                S.t.panY = S.dragPanY - double(dy) / S.t.sy;
                hv::clampPan(S.t, L, w, h);
                S.atFit = false;
            }
        } else {
            // Relâché sans glisser : un clic, qui sélectionne la cellule.
            if (!S.dragging && S.dragButton == ImGuiMouseButton_Left && S.hover.valid()) S.sel = S.hover;
            S.dragArmed = S.dragging = false;
        }
    }

    // ---- Composition incrémentale et téléversement -------------------------------------
    const auto t0 = clk::now();
    const bool cumulative = S.opt.cumulative;
    const uint8_t show = S.opt.show;
    const uint32_t horizon = S.levels.horizon();
    const uint64_t epoch = heat ? heat->epoch() : 0;
    const bool clockMoved = now != S.composedNow;
    for (int r = 0; r < HeatMap::kRegions; ++r) {
        S.changed[r].clear();
        if (heat && clockMoved && !S.frozen)
            hv::changedPages(*heat, Region(r), show, S.composedNow, horizon, cumulative, S.changed[r]);
    }
    if (cumulative && heat) {
        const bool rebuild = epoch != S.maxEpoch || S.maxDetail != heat->detail() || S.maxShow != show;
        for (int r = 0; r < HeatMap::kRegions; ++r)
            S.regionMax[r] = rebuild ? hv::regionMaxCount(*heat, Region(r), show)
                                     : std::max(S.regionMax[r], hv::pagesMaxCount(*heat, Region(r), show, S.changed[r]));
        S.maxEpoch = epoch;
        S.maxDetail = heat->detail();
        S.maxShow = show;
    }
    bool refresh = false;
    if (clockMoved && !S.frozen && --S.framesToRefresh <= 0) {
        // Les valeurs (le fond) changent aussi sans accès noté — machine réinitialisée,
        // RAM effacée par une reconfiguration : une composition complète par ~2 s.
        refresh = true;
        S.framesToRefresh = 120;
    }
    // Échelle du framebuffer (Retina : 2). Le harnais peut la forcer (commande hidpi).
    const double fbs = S.hidpi == 0 ? 1.0 : std::clamp(double(io.DisplayFramebufferScale.x), 1.0, 4.0);
    S.fbScale = fbs;
    const bool wantGlow = !cumulative && S.opt.glow && std::min(S.t.sx, S.t.sy) < 6.0;
    uint64_t rows = composeSet(S, S.cols, heat, mem, hv::scaledTransform(S.t, fbs), w * fbs, h * fbs, now, clockMoved,
                               refresh, wantGlow);
    if (S.mini.shown) {
        const double mw = S.mini.x1 - S.mini.x0, mh = S.mini.y1 - S.mini.y0;
        rows += composeSet(S, S.miniCols, heat, mem, hv::scaledTransform(S.mini.t, fbs), mw * fbs, mh * fbs, now,
                           clockMoved, refresh, false, true);
    }
    S.composedNow = now;
    const double ms = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
    S.composeMsLast = ms;
    S.composeMs = S.composeMs <= 0 ? ms : S.composeMs * 0.9 + ms * 0.1;
    S.rowsLast = rows;

    // ---- Dessin ------------------------------------------------------------------------
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 o = S.origin;
    const ImVec2 o1(o.x + float(w), o.y + float(h));
    auto SX = [&](double cx) { return o.x + float(S.t.toScreenX(cx)); };
    auto SY = [&](double cy) { return o.y + float(S.t.toScreenY(cy)); };
    const float inv = float(1.0 / fbs);
    dl->AddRectFilled(o, o1, kCanvasBg);
    dl->PushClipRect(o, o1, true);

    // Tuile repère de l'axe des adresses : survolée, sinon sélectionnée, sinon (zoom) celle
    // du centre de la vue, sinon la première visible. Son cadre est éclairci : on voit à
    // quelle tuile l'axe se rapporte.
    int focusCol = S.hover.valid() ? S.hover.column : S.sel.valid() ? S.sel.column : -1;
    if (focusCol < 0 && !S.atFit) {
        const double cx = S.t.toCanvasX(w * 0.5), cy = S.t.toCanvasY(h * 0.5);
        for (std::size_t c = 0; c < L.columns.size() && focusCol < 0; ++c) {
            const hv::Column& col = L.columns[c];
            if (cx >= col.x && cx < col.x + col.rowCells && cy >= col.y && cy < col.y + col.rows) focusCol = int(c);
        }
    }
    if (focusCol < 0)
        for (std::size_t c = 0; c < L.columns.size() && focusCol < 0; ++c)
            if (hv::visibleSpan(L, S.t, w, h, int(c)).any) focusCol = int(c);
    if (focusCol >= int(L.columns.size())) focusCol = -1;

    // Étendue d'une tuile à l'écran, et sa « carte » : un fond à peine teinté selon la
    // famille (ST-RAM, TT-RAM, périphériques), l'en-tête du titre au-dessus quand la
    // bande de l'étagère le permet, un cadre fin.
    auto columnYs = [&](const hv::Column& col, float& yTop, float& yBot) {
        yTop = SY(col.y);
        yBot = SY(col.y + double(col.rows));
    };
    const float gutterPx = float(L.gutter * S.t.sx);
    const float pad = std::clamp(gutterPx * 0.16f, 1.0f, 4.0f);
    auto headerPx = [&](const hv::Column& col) {
        // Place libre au-dessus des lignes de la tuile, jusqu'au bas de l'étagère d'au-dessus.
        float room = float(L.gapY * S.t.sy);
        for (const hv::Column& other : L.columns)
            if (other.shelf == col.shelf) room = std::max(room, float((col.y - other.y + L.gapY) * S.t.sy));
        return room - 2.0f;
    };
    auto cardRect = [&](const hv::Column& col, ImVec2& a, ImVec2& b, bool& titleAbove) {
        float yTop, yBot;
        columnYs(col, yTop, yBot);
        titleAbove = headerPx(col) >= lineH + 4.0f;
        a = ImVec2(SX(col.x) - pad, yTop - (titleAbove ? lineH + 4.0f : pad));
        b = ImVec2(SX(col.x + col.rowCells) + pad, yBot + pad);
    };
    auto family = [](const hv::Column& col) {
        return !col.ram() ? 2 : col.seg[0].region == Region::TtRam ? 1 : 0;
    };
    for (std::size_t c = 0; c < L.columns.size(); ++c) {
        const hv::Column& col = L.columns[c];
        ImVec2 a, b;
        bool above = false;
        cardRect(col, a, b, above);
        if (a.x > o1.x || b.x < o.x || a.y > o1.y || b.y < o.y) continue;
        dl->AddRectFilled(a, b, kCardBg[family(col)], 3.0f);
    }
    for (const HeatColumnCache& C : S.cols) {
        if (!C.valid || C.img.w <= 0 || !C.tex) continue;
        dl->AddImage((ImTextureID)(intptr_t)C.tex, ImVec2(o.x + float(C.img.x0) * inv, o.y + float(C.img.y0) * inv),
                     ImVec2(o.x + float(C.img.x1) * inv, o.y + float(C.img.y1) * inv));
    }
    if (wantGlow) {
        bool any = false;
        for (const HeatColumnCache& C : S.cols) any = any || (C.valid && C.glowValid && C.img.w > 0 && C.glowTex);
        if (any) {
            dl->AddCallback(glowBlendOn, nullptr);
            for (const HeatColumnCache& C : S.cols) {
                if (!C.valid || !C.glowValid || C.img.w <= 0 || !C.glowTex) continue;
                double gx0, gy0, gx1, gy1;
                hv::glowBounds(C.img, C.gw, C.gh, gx0, gy0, gx1, gy1);
                dl->AddImage((ImTextureID)(intptr_t)C.glowTex, ImVec2(o.x + float(gx0) * inv, o.y + float(gy0) * inv),
                             ImVec2(o.x + float(gx1) * inv, o.y + float(gy1) * inv));
            }
            dl->AddCallback(glowBlendOff, nullptr);
        }
    }

    // Cadres : par-dessus les images, celui de la tuile repère plus clair.
    for (std::size_t c = 0; c < L.columns.size(); ++c) {
        const hv::Column& col = L.columns[c];
        ImVec2 a, b;
        bool above = false;
        cardRect(col, a, b, above);
        if (a.x > o1.x || b.x < o.x || a.y > o1.y || b.y < o.y) continue;
        const bool focus = int(c) == focusCol;
        dl->AddRect(a, b, focus ? kCardFocus : kCardEdge[family(col)], 3.0f, 0, 1.0f);
    }

    // Grille : à partir de 2 px par cellule, pas adapté (≥ 8 px), une ligne sur huit
    // plus marquée.
    for (std::size_t c = 0; c < L.columns.size(); ++c) {
        const hv::Column& col = L.columns[c];
        const hv::VisibleSpan v = hv::visibleSpan(L, S.t, w, h, int(c));
        if (!v.any) continue;
        float yTop, yBot;
        columnYs(col, yTop, yBot);
        const float xl = SX(col.x), xr = SX(col.x + col.rowCells);
        if (S.t.sx >= 2.0) {
            const uint32_t step = hv::gridStep(S.t.sx, 8.0);
            const int alpha = S.t.sx * step >= 24 ? 34 : 20;
            for (uint32_t x = (v.cell0 + step - 1) / step * step; x <= v.cell1; x += step) {
                const bool major = x % (step * 8) == 0;
                dl->AddLine(ImVec2(SX(col.x + x), yTop), ImVec2(SX(col.x + x), yBot),
                            IM_COL32(255, 255, 255, major ? alpha + 30 : alpha));
            }
        }
        if (S.t.sy >= 2.0) {
            const uint32_t step = hv::gridStep(S.t.sy, 8.0);
            const int alpha = S.t.sy * step >= 24 ? 34 : 20;
            for (uint32_t r = (v.row0 + step - 1) / step * step; r <= v.row1; r += step) {
                const bool major = r % (step * 8) == 0;
                const float y = SY(hv::rowEdge(L, col, r));
                dl->AddLine(ImVec2(xl, y), ImVec2(xr, y), IM_COL32(255, 255, 255, major ? alpha + 30 : alpha));
            }
        }
    }

    // Repère vidéo : rail dans la gouttière de la ST-RAM et contour de la plage que
    // le Shifter affiche (registres lus tels quels, sans accès bus).
    const bool stVideo = m.machineType() != MachineType::Tt && m.machineType() != MachineType::Falcon;
    if (S.opt.video && stVideo && !L.columns.empty()) {
        const Shifter& sh = m.shifter;
        const int mode = sh.mode == Shifter::Mode::High ? 2 : sh.mode == Shifter::Mode::Medium ? 1 : 0;
        const hv::ScreenGeometry g = hv::stScreenGeometry(sh.videoBase, mode, sh.lineWidth, sh.hwScrollCount,
                                                          sh.hwScrollPrefetch);
        const hv::CellSpan span = hv::screenCells(g, m.bus.ram.size());
        for (const hv::Column& col : L.columns)
            for (int i = 0; i < col.segs && span.end > span.first; ++i) {
                const hv::Segment& seg = col.seg[i];
                if (seg.region != Region::StRam) continue;
                const uint32_t first = std::max(span.first, seg.firstCell);
                const uint32_t end = std::min(span.end, seg.firstCell + seg.cells);
                if (end <= first) continue;
                const uint32_t W = uint32_t(col.rowCells);
                const float y0 = SY(hv::rowEdge(L, col, seg.row0 + (first - seg.firstCell) / W));
                const float y1 = SY(hv::rowEdge(L, col, seg.row0 + (end - 1 - seg.firstCell) / W + 1));
                float x1 = SX(col.x - L.gutter * 0.12), x0 = SX(col.x - L.gutter * 0.35);
                if (x1 - x0 < 3.0f) x0 = x1 - 3.0f;
                dl->AddRectFilled(ImVec2(x0, std::min(y0, y1)), ImVec2(x1, std::max(y0, y1) + 1.0f), kVideo);
                const auto poly = hv::segmentOutline(L, col, seg, first, end - 1);
                if (poly.size() >= 3) {
                    std::vector<ImVec2> pts;
                    for (const hv::CanvasPoint& q : poly) pts.emplace_back(SX(q.x), SY(q.y));
                    dl->AddPolyline(pts.data(), int(pts.size()), IM_COL32(242, 242, 242, 150), ImDrawFlags_Closed, 1.0f);
                }
            }
    }

    // Régions nommées : étiquettes discrètes au début de chaque plage, sans
    // chevauchement ; la plage survolée (sinon sélectionnée) est contourée.
    if (S.opt.regions) {
        std::vector<std::pair<float, float>> taken;     // intervalles Y occupés, par colonne
        std::vector<ImVec4> tags;                        // rectangles des noms de région (écran)
        int takenCol = -1;
        for (const hv::NamedRange& n : S.ranges) {
            int ci = -1;
            const uint32_t first = n.lo >> HeatMap::kCellShift;
            const hv::Segment* seg = segmentOf(L, n.region, first, &ci);
            if (!seg) continue;
            if (ci != takenCol) { taken.clear(); takenCol = ci; }
            const hv::Column& col = L.columns[std::size_t(ci)];
            const uint32_t W = uint32_t(col.rowCells);
            const uint32_t cellLo = first - seg->firstCell;
            const uint32_t row = seg->row0 + cellLo / W;
            const uint32_t rowHi = seg->row0 + std::min((n.hi >> HeatMap::kCellShift) - seg->firstCell, seg->cells - 1) / W;
            const float ya = SY(hv::rowEdge(L, col, row)), yb = SY(hv::rowEdge(L, col, row + 1));
            const float yc = SY(hv::rowEdge(L, col, rowHi)), yd = SY(hv::rowEdge(L, col, rowHi + 1));
            // Le libellé s'appuie sur la frontière basse de la plage, du côté de la plage,
            // jamais au-dessus du bord haut de la colonne (là vit son titre), et ENTIER
            // dans la vue (hv::placeTag : « VEC » n'est plus rogné en bas de carte).
            float cTop, cBot;
            columnYs(col, cTop, cBot);
            const float ideal = std::max(L.bottomUp ? std::max(ya, yb) - lineH : std::min(ya, yb), cTop);
            double placed = 0;
            if (!hv::placeTag(ideal, std::min({ya, yb, yc, yd}), std::max({ya, yb, yc, yd}), o.y, o1.y, lineH, placed))
                continue;
            const float y = float(placed);
            const float x = std::max(SX(col.x) + 3.0f, o.x + 3.0f);
            if (x > o1.x || SX(col.x + W) < o.x) continue;
            // Le nom tient dans sa tuile (une tuile étroite de la grille : pas de nom
            // débordant sur la voisine ni coupé au bord de la vue).
            if (x + ImGui::CalcTextSize(n.tag).x + 2.0f > std::min(SX(col.x + W) + pad, o1.x)) continue;
            bool clash = false;
            for (const auto& tk : taken) clash = clash || (y < tk.second && y + lineH > tk.first);
            if (clash) continue;
            taken.emplace_back(y, y + lineH);
            labelBox(dl, ImVec2(x, y), n.tag, kLabelInk);
            tags.emplace_back(x - 2.0f, y, x + ImGui::CalcTextSize(n.tag).x + 2.0f, y + lineH);
        }
        // Variables système du TOS, une à une, quand la cellule a la place d'un nom ;
        // un symbole chargé à la même adresse garde la priorité.
        const hv::Segment* stSeg = segmentOf(L, Region::StRam, 0);
        // Valeurs affichées (cf. plus bas) : le nom prend le haut de la cellule et la
        // valeur descend, seulement quand la cellule a la hauteur de deux lignes.
        const bool valuesToo = S.t.sx >= readable && S.t.sy >= double(lineH) + 2.0;
        if (stSeg && S.t.sx >= 4.0 && S.t.sy >= double(lineH)
            && (!valuesToo || S.t.sy >= 2.0 * double(lineH) + 2.0)) {
            float lastEnd = -1e9f, lastY = -1e9f;
            for (const hv::SystemVariable& sv : hv::systemVariables()) {
                const uint32_t cell = sv.addr >> HeatMap::kCellShift;
                if (cell >= stSeg->cells) break;
                double cx = 0, cy = 0;
                hv::cellOrigin(L, Region::StRam, cell, cx, cy);
                const float xa = SX(cx), ya = SY(cy);
                if (xa > o1.x || ya > o1.y || ya + lineH < o.y || xa + 4 < o.x) continue;
                uint32_t symOff = 1;
                if (S.opt.symbols && A.symbols.count() && !A.symbols.nameFor(sv.addr, &symOff).empty() && !symOff)
                    continue;
                if (std::fabs(ya - lastY) < 1.0f && xa < lastEnd) continue;
                // Liseré au début de la variable, nom à droite si la place le permet —
                // sauf par-dessus le nom d'une région (« SYSVAR » restait illisible).
                dl->AddLine(ImVec2(xa, ya), ImVec2(xa, SY(cy + 1)), IM_COL32(120, 200, 255, 200), 2.0f);
                const float nx0 = xa + 1.0f, nx1 = xa + 5.0f + ImGui::CalcTextSize(sv.name).x;
                bool onTag = false;
                for (const ImVec4& r : tags) onTag = onTag || (nx0 < r.z && nx1 > r.x && ya < r.w && ya + lineH > r.y);
                if (onTag) continue;
                labelBox(dl, ImVec2(xa + 3.0f, ya), sv.name, IM_COL32(150, 210, 255, 235), IM_COL32(0, 0, 0, 170));
                lastEnd = xa + 6.0f + ImGui::CalcTextSize(sv.name).x;
                lastY = ya;
            }
        }
        const hv::CellRef focus = S.hover.valid() ? S.hover : S.sel;
        if (focus.valid())
            if (const hv::NamedRange* n = hv::rangeAt(S.ranges, focus.region, focus.cell << HeatMap::kCellShift)) {
                const hv::Column& col = L.columns[std::size_t(focus.column)];
                const hv::Segment* seg = segmentOf(L, focus.region, focus.cell);
                const auto poly = seg ? hv::segmentOutline(L, col, *seg, n->lo >> HeatMap::kCellShift,
                                                           n->hi >> HeatMap::kCellShift) : std::vector<hv::CanvasPoint>{};
                if (poly.size() >= 3) {
                    std::vector<ImVec2> pts;
                    for (const hv::CanvasPoint& q : poly) pts.emplace_back(SX(q.x), SY(q.y));
                    dl->AddPolyline(pts.data(), int(pts.size()), IM_COL32(120, 200, 255, 170), ImDrawFlags_Closed, 1.5f);
                }
            }
    }

    // Valeurs des mots, quand quatre chiffres tiennent dans la cellule. Encre sombre
    // ou claire selon la couleur réelle du texel (image en pixels du framebuffer).
    const bool values = S.t.sx >= readable && S.t.sy >= double(lineH) + 2.0;
    if (values) {
        for (std::size_t c = 0; c < L.columns.size(); ++c) {
            const HeatColumnCache& C = S.cols[c];
            const hv::VisibleSpan v = hv::visibleSpan(L, S.t, w, h, int(c));
            if (!v.any || C.img.w <= 0) continue;
            const hv::Column& col = L.columns[c];
            const uint32_t W = uint32_t(col.rowCells);
            const double tw = (C.img.x1 - C.img.x0) / C.img.w, th = (C.img.y1 - C.img.y0) / C.img.h;
            for (int s = 0; s < col.segs; ++s) {
                const hv::Segment& g = col.seg[s];
                const hv::RegionSpan& rs = mem[g.region];
                if (!rs.data) continue;                       // E/S : aucune lecture
                const uint32_t r0 = std::max(v.row0, g.row0), r1 = std::min(v.row1, g.row0 + g.rows);
                for (uint32_t row = r0; row < r1; ++row)
                    for (uint32_t x = v.cell0; x < v.cell1; ++x) {
                        const uint64_t local = uint64_t(row - g.row0) * W + x;
                        const uint64_t cell = g.firstCell + local;
                        if (local >= g.cells || (cell << HeatMap::kCellShift) + 1 >= rs.dataBytes) continue;
                        const uint8_t* b = rs.data + (cell << HeatMap::kCellShift);
                        char txt[8];
                        std::snprintf(txt, sizeof txt, "%04X", unsigned((b[0] << 8) | b[1]));
                        double cx = 0, cy = 0;
                        hv::cellOrigin(L, g.region, uint32_t(cell), cx, cy);
                        const float xa = SX(cx), xb = SX(cx + 1), ya = SY(cy), yb = SY(cy + 1);
                        const double fx = (double(xa + xb) * 0.5 - o.x) * fbs, fy = (double(ya + yb) * 0.5 - o.y) * fbs;
                        const int ti = std::clamp(int((fx - C.img.x0) / tw), 0, C.img.w - 1);
                        const int tj = std::clamp(int((fy - C.img.y0) / th), 0, C.img.h - 1);
                        const uint32_t bg = C.img.px[std::size_t(tj) * std::size_t(C.img.w) + std::size_t(ti)];
                        const ImU32 ink = hv::darkInkOn(bg) ? IM_COL32(10, 10, 12, 230) : IM_COL32(232, 234, 240, 225);
                        const ImVec2 ts = ImGui::CalcTextSize(txt);
                        float ty = (ya + yb - ts.y) * 0.5f;
                        // Début d'une variable système : son nom occupe le haut de la cellule.
                        if (S.opt.regions && g.region == Region::StRam && yb - ya >= 2.0f * lineH + 2.0f)
                            if (const hv::SystemVariable* sv = hv::systemVariableAt(uint32_t(cell << HeatMap::kCellShift)))
                                if (sv->addr == uint32_t(cell << HeatMap::kCellShift)) ty = ya + lineH + 1.0f;
                        dl->AddText(ImVec2((xa + xb - ts.x) * 0.5f, ty), ink, txt);
                    }
            }
        }
    }

    // Symboles chargés : un triangle au coin de la cellule, le nom quand il a la place.
    if (S.opt.symbols && A.symbols.count()) {
        const auto& syms = A.symbols.all();
        int drawn = 0;
        for (std::size_t c = 0; c < L.columns.size() && drawn < 400; ++c) {
            const hv::VisibleSpan v = hv::visibleSpan(L, S.t, w, h, int(c));
            if (!v.any) continue;
            const hv::Column& col = L.columns[c];
            const uint32_t W = uint32_t(col.rowCells);
            for (int s = 0; s < col.segs && drawn < 400; ++s) {
                const hv::Segment& g = col.seg[s];
                const uint32_t r0 = std::max(v.row0, g.row0), r1 = std::min(v.row1, g.row0 + g.rows);
                if (r1 <= r0) continue;
                const uint32_t lo = hv::cellAddress(mem, g.region, g.firstCell + (r0 - g.row0) * W);
                const uint32_t hi = hv::cellAddress(mem, g.region, g.firstCell + std::min<uint64_t>(uint64_t(r1 - g.row0) * W, g.cells) - 1) + 2;
                auto it = std::lower_bound(syms.begin(), syms.end(), lo,
                                           [](const SymbolTable::Sym& a, uint32_t v2) { return a.addr < v2; });
                float lastEnd = -1e9f, lastY = -1e9f;
                for (; it != syms.end() && it->addr < hi && drawn < 400; ++it) {
                    const hv::CellRef cr = hv::locateAddress(L, mem, it->addr);
                    if (!cr.valid() || cr.region != g.region) continue;
                    double cx = 0, cy = 0;
                    hv::cellOrigin(L, cr.region, cr.cell, cx, cy);
                    const float xa = SX(cx), ya = SY(cy);
                    if (xa > o1.x || ya > o1.y || xa + 8 < o.x || ya + 8 < o.y) continue;
                    const float cellPx = float(std::min(S.t.sx, S.t.sy));
                    const float tri = std::clamp(cellPx * 0.5f, 4.0f, 8.0f);
                    dl->AddTriangleFilled(ImVec2(xa, ya), ImVec2(xa + tri, ya), ImVec2(xa, ya + tri), kSymbol);
                    ++drawn;
                    if (S.t.sy >= double(lineH) && S.t.sx >= 4.0) {
                        const float tx = xa + tri + 2.0f;
                        if (std::fabs(ya - lastY) < lineH && tx < lastEnd) continue;
                        labelBox(dl, ImVec2(tx, ya), it->name.c_str(), kSymbol);
                        lastEnd = tx + ImGui::CalcTextSize(it->name.c_str()).x + 6.0f;
                        lastY = ya;
                    }
                }
            }
        }
    }

    // Titres des tuiles, dans l'en-tête de leur carte quand l'étagère en a la place,
    // sinon en surimpression au haut de la tuile ; le plus long libellé qui tient dans
    // la largeur de la tuile, jamais coupé. Bord haut hors de la vue (zoom) : pas de
    // titre, la règle des décalages et l'axe le remplacent.
    for (std::size_t c = 0; c < L.columns.size(); ++c) {
        const hv::Column& col = L.columns[c];
        ImVec2 ca, cb;
        bool above = false;
        cardRect(col, ca, cb, above);
        float yTop, yBot;
        columnYs(col, yTop, yBot);
        const float x0 = std::max(SX(col.x), o.x), x1 = std::min(SX(col.x + col.rowCells), o1.x);
        if (x1 <= x0 || yTop < o.y - 1.0f) continue;
        const float y = above ? yTop - lineH - 2.0f : yTop + 2.0f;
        if (y < o.y || y + lineH > o1.y) continue;
        for (const std::string& name : heatTileTitles(col, mem, L.bottomUp)) {
            if (ImGui::CalcTextSize(name.c_str()).x + 6.0f > x1 - x0) continue;
            const ImU32 ink = int(c) == focusCol ? kLabelInk : kTitleInk[family(col)];
            if (above) dl->AddText(ImVec2(x0 + 3.0f, y), ink, name.c_str());
            else labelBox(dl, ImVec2(x0 + 3.0f, y), name.c_str(), ink, IM_COL32(0, 0, 0, 150));
            break;
        }
    }

    // Règle des décalages dans la ligne (octets), en haut de la vue, dès qu'une cellule
    // est assez large pour qu'on veuille savoir laquelle on regarde.
    if (S.t.sx >= 3.0) {
        const float labelW = ImGui::CalcTextSize("+$0000").x + 10.0f;
        const uint32_t step = hv::gridStep(S.t.sx, double(labelW));
        for (std::size_t c = 0; c < L.columns.size(); ++c) {
            const hv::VisibleSpan v = hv::visibleSpan(L, S.t, w, h, int(c));
            if (!v.any) continue;
            const hv::Column& col = L.columns[c];
            float yTop, yBot;
            columnYs(col, yTop, yBot);
            if (yTop > o.y + 1.0f) continue;              // titre visible : pas de règle
            for (uint32_t x = (v.cell0 + step - 1) / step * step; x < v.cell1; x += step) {
                char txt[16];
                std::snprintf(txt, sizeof txt, "+$%X", unsigned(x << HeatMap::kCellShift));
                const float xs = SX(col.x + x);
                if (xs + 5.0f + ImGui::CalcTextSize(txt).x > o1.x) break;   // jamais coupée à droite…
                if (xs < o.x) continue;                                      // …ni à gauche
                dl->AddLine(ImVec2(xs, o.y), ImVec2(xs, o.y + lineH + 2.0f), IM_COL32(255, 255, 255, 120));
                labelBox(dl, ImVec2(xs + 3.0f, o.y + 1.0f), txt, kDimInk, IM_COL32(0, 0, 0, 170));
            }
        }
    }

    // Plage (Maj + glisser) : contour vert d'eau, double pour rester visible sur
    // n'importe quelle chaleur.
    if (S.range.valid)
        for (const hv::Column& col : L.columns)
            for (int i = 0; i < col.segs; ++i) {
                const hv::Segment& seg = col.seg[i];
                if (seg.region != S.range.region) continue;
                const auto poly = hv::segmentOutline(L, col, seg, S.range.lo, S.range.hi);
                if (poly.size() < 3) continue;
                std::vector<ImVec2> pts;
                for (const hv::CanvasPoint& q : poly) pts.emplace_back(SX(q.x), SY(q.y));
                dl->AddPolyline(pts.data(), int(pts.size()), IM_COL32(0, 0, 0, 190), ImDrawFlags_Closed, 4.0f);
                dl->AddPolyline(pts.data(), int(pts.size()), kRange, ImDrawFlags_Closed, 2.0f);
            }

    // Survol : croix de visée et cadre ; sélection : cadre visible même minuscule.
    auto cellRect = [&](hv::CellRef c, ImVec2& a, ImVec2& b) {
        double cx = 0, cy = 0;
        if (!hv::cellOrigin(L, c.region, c.cell, cx, cy)) return false;
        a = ImVec2(SX(cx), SY(cy));
        b = ImVec2(SX(cx + 1), SY(cy + 1));
        return true;
    };
    auto atLeast = [](ImVec2& a, ImVec2& b, float minSide) {
        const float cx = (a.x + b.x) * 0.5f, cy = (a.y + b.y) * 0.5f;
        const float hw = std::max((b.x - a.x) * 0.5f, minSide * 0.5f), hh = std::max((b.y - a.y) * 0.5f, minSide * 0.5f);
        a = ImVec2(cx - hw, cy - hh);
        b = ImVec2(cx + hw, cy + hh);
    };
    ImVec2 a, b;
    if (S.hover.valid() && cellRect(S.hover, a, b) && !S.dragging) {
        const float cx = (a.x + b.x) * 0.5f, cy = (a.y + b.y) * 0.5f;
        dl->AddLine(ImVec2(o.x, cy), ImVec2(o1.x, cy), IM_COL32(255, 255, 255, 36));
        dl->AddLine(ImVec2(cx, o.y), ImVec2(cx, o1.y), IM_COL32(255, 255, 255, 36));
        atLeast(a, b, 5.0f);
        dl->AddRect(a, b, IM_COL32(255, 255, 255, 210), 0.0f, 0, 1.0f);
    }
    if (S.sel.valid() && cellRect(S.sel, a, b)) {
        atLeast(a, b, 9.0f);
        dl->AddRect(ImVec2(a.x - 1, a.y - 1), ImVec2(b.x + 1, b.y + 1), IM_COL32(0, 0, 0, 200), 0.0f, 0, 3.0f);
        dl->AddRect(a, b, kSelect, 0.0f, 0, 2.0f);
    }

    // Minicarte : la carte entière, translucide, le cadre de la vue par-dessus ; la
    // sélection y est pointée. Un clic ou un glisser recentre la vue.
    if (S.mini.shown) {
        const ImVec2 m0(o.x + float(S.mini.x0), o.y + float(S.mini.y0)), m1(o.x + float(S.mini.x1), o.y + float(S.mini.y1));
        // Fond nettement plus clair que la carte : les colonnes (sombres) s'en
        // détachent ; ombre portée pour la séparer de la carte en dessous.
        dl->AddRectFilled(ImVec2(m0.x - 2, m0.y - 2), ImVec2(m1.x + 6, m1.y + 6), IM_COL32(0, 0, 0, 120), 4.0f);
        dl->AddRectFilled(ImVec2(m0.x - 4, m0.y - 4), ImVec2(m1.x + 4, m1.y + 4), IM_COL32(62, 67, 80, 245), 3.0f);
        for (const HeatColumnCache& C : S.miniCols) {
            if (!C.valid || C.img.w <= 0 || !C.tex) continue;
            const ImVec2 c0(m0.x + float(C.img.x0) * inv, m0.y + float(C.img.y0) * inv);
            const ImVec2 c1(m0.x + float(C.img.x1) * inv, m0.y + float(C.img.y1) * inv);
            dl->AddImage((ImTextureID)(intptr_t)C.tex, c0, c1);
            dl->AddRect(ImVec2(c0.x - 1, c0.y - 1), ImVec2(c1.x + 1, c1.y + 1), IM_COL32(0, 0, 0, 200));
        }
        double fx0, fy0, fx1, fy1;
        hv::minimapFrame(S.mini, S.t, w, h, fx0, fy0, fx1, fy1);
        ImVec2 f0(o.x + float(fx0), o.y + float(fy0)), f1(o.x + float(fx1), o.y + float(fy1));
        atLeast(f0, f1, 5.0f);
        // Cadre de la vue : trait jaune vif bordé de noir, lisible sur n'importe quelle chaleur.
        dl->AddRectFilled(f0, f1, IM_COL32(255, 214, 64, 46));
        dl->AddRect(ImVec2(f0.x - 1, f0.y - 1), ImVec2(f1.x + 1, f1.y + 1), IM_COL32(0, 0, 0, 230), 0.0f, 0, 3.0f);
        dl->AddRect(f0, f1, IM_COL32(255, 214, 64, 255), 0.0f, 0, 1.5f);
        double cx = 0, cy = 0;
        if (S.sel.valid() && hv::cellOrigin(L, S.sel.region, S.sel.cell, cx, cy)) {
            const ImVec2 sp(m0.x + float(S.mini.t.toScreenX(cx + 0.5)), m0.y + float(S.mini.t.toScreenY(cy + 0.5)));
            dl->AddCircle(sp, 4.0f, IM_COL32(0, 0, 0, 220), 0, 3.0f);
            dl->AddCircle(sp, 4.0f, IM_COL32(255, 255, 255, 255), 0, 1.5f);
        }
        dl->AddRect(ImVec2(m0.x - 4, m0.y - 4), ImVec2(m1.x + 4, m1.y + 4),
                    overMini || S.miniDrag ? IM_COL32(255, 255, 255, 200) : IM_COL32(255, 255, 255, 110), 3.0f, 0, 1.5f);
    }
    S.miniBtnShown = miniBtn;
    if (miniBtn) {
        S.miniBtnMin = ImVec2(o.x + float(bx0), o.y + float(by0));
        S.miniBtnMax = ImVec2(S.miniBtnMin.x + kMiniButton, S.miniBtnMin.y + kMiniButton);
        // Repli : un « − » sur la vignette ; dépli : un petit plan de la mémoire.
        const ImVec2 q0(o.x + float(bx0), o.y + float(by0)), q1(q0.x + kMiniButton, q0.y + kMiniButton);
        dl->AddRectFilled(q0, q1, overBtn ? IM_COL32(70, 74, 86, 240) : IM_COL32(34, 36, 44, 230), 3.0f);
        dl->AddRect(q0, q1, IM_COL32(255, 255, 255, 90), 3.0f);
        const ImU32 ink = IM_COL32(225, 228, 236, 255);
        if (S.mini.shown) {
            dl->AddLine(ImVec2(q0.x + 4, (q0.y + q1.y) * 0.5f), ImVec2(q1.x - 4, (q0.y + q1.y) * 0.5f), ink, 2.0f);
        } else {
            dl->AddRect(ImVec2(q0.x + 4, q0.y + 4), ImVec2(q1.x - 4, q1.y - 4), ink, 0.0f, 0, 1.5f);
            dl->AddRectFilled(ImVec2(q0.x + 7, q0.y + 7), ImVec2(q0.x + 11, q0.y + 11), ink);
        }
        if (overBtn) heatTip(S.mini.shown ? "Hide the overview" : "Show the overview of the whole memory");
    }
    dl->PopClipRect();

    // ---- Axe des adresses (bande de gauche) : la colonne survolée, sinon sélectionnée,
    // sinon la première visible ; une étiquette par pas adapté de lignes.
    const ImVec2 a0 = p0, a1(p0.x + S.axisW, p0.y + float(h));
    dl->AddRectFilled(a0, a1, kAxisBg);
    if (focusCol >= 0) {
        // Étiquettes placées par hv::axisLabels : jamais coupées, jamais l'une sur
        // l'autre (celle du repère d'abord). Ligne assez haute : libellé centré sur la
        // ligne ; sinon sur sa frontière basse d'adresse, que la graduation désigne.
        dl->PushClipRect(a0, a1, true);
        const hv::Column& col = L.columns[std::size_t(focusCol)];
        const uint32_t W = uint32_t(col.rowCells);
        const hv::CellRef focus = S.hover.valid() ? S.hover : S.sel;
        int focusSeg = -1;
        uint32_t focusRow = 0;
        if (focus.valid() && focus.column == focusCol)
            for (int s = 0; s < col.segs; ++s)
                if (col.seg[s].region == focus.region && col.seg[s].contains(focus.cell)) {
                    focusSeg = s;
                    focusRow = col.seg[s].row0 + (focus.cell - col.seg[s].firstCell) / W;
                }
        for (const hv::AxisLabel& lb : hv::axisLabels(L, S.t, w, h, focusCol, double(lineH), focusSeg, focusRow)) {
            const hv::Segment& g = col.seg[lb.seg];
            const uint32_t addr = hv::cellAddress(mem, g.region, g.firstCell + (lb.row - g.row0) * W);
            char txt[16];
            std::snprintf(txt, sizeof txt, "$%0*X", mem.addressDigits, addr);
            const ImU32 ink = lb.focus ? IM_COL32(255, 230, 140, 255) : kDimInk;
            const float y = a0.y + float(lb.y), tick = a0.y + float(lb.tick);
            const ImVec2 ts = ImGui::CalcTextSize(txt);
            if (lb.focus) dl->AddRectFilled(ImVec2(a1.x - ts.x - 10, y), ImVec2(a1.x, y + lineH), IM_COL32(40, 36, 20, 255));
            dl->AddText(ImVec2(a1.x - ts.x - 8, y), ink, txt);
            dl->AddLine(ImVec2(a1.x - 5, tick), ImVec2(a1.x, tick), ink);
        }
        dl->PopClipRect();
    }

    // ---- Menu contextuel -----------------------------------------------------------------
    if (ImGui::BeginPopup("##heatctx")) {
        S.popupOpen = true;
        heatCloseMenus(S);
        S.menuRects.clear();
        // Rectangle de chaque entrée, pour le harnais (commande « menu LIBELLÉ »).
        auto rec = [&S](const std::string& label) {
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            S.menuRects.emplace_back(label, ImVec4(a.x, a.y, b.x, b.y));
        };
        const hv::CellRef c = S.ctx;
        if (c.valid()) {
            const uint32_t addr = hv::cellAddress(mem, c.region, c.cell);
            char head[48];
            std::snprintf(head, sizeof head, "%s $%0*X", heatRegionName(c.region, mem), mem.addressDigits, addr);
            ImGui::TextDisabled("%s", head);
            ImGui::Separator();
            if (ImGui::MenuItem("Copy address")) {
                char txt[16];
                std::snprintf(txt, sizeof txt, "$%0*X", mem.addressDigits, addr);
                ImGui::SetClipboardText(txt);
            }
            rec("Copy address");
            if (ImGui::MenuItem("Zoom to this cell")) heatJump(S, c, readable);
            rec("Zoom to this cell");
            ImGui::Separator();
            // Les autres vues du débogueur, ouvertes si besoin. Une cellule d'E/S n'a
            // pas de code : pas de désassemblage (la vue mémoire la montre « -- »).
            const bool code = !hv::registerRegion(c.region);
            if (ImGui::MenuItem("Show in memory view", "Enter")) heatOpenCell(A, S, heat, c, 1);
            rec("Show in memory view");
            if (ImGui::MenuItem("Show in disassembly", nullptr, false, code)) heatOpenCell(A, S, heat, c, 2);
            rec("Show in disassembly");
            ImGui::Separator();
            // Points d'arrêt et Watch : les MÊMES entrées que le clic droit du débogueur,
            // posées dans sa liste unique (désactivation, compteur, laisser passer N,
            // condition, raison de l'arrêt) et dans la fenêtre Watch. Le mot de la cellule.
            breakMenu(A, m, addr, 2, code, rec);
            // Plage sélectionnée (Maj + glisser) qui contient la cellule : lecture,
            // écriture ou les deux sur toute la plage (une entrée par intervalle d'adresses
            // CPU : la cartouche coupée en deux fenêtres en donne deux).
            if (S.range.valid && S.range.region == c.region && c.cell >= S.range.lo && c.cell <= S.range.hi) {
                ImGui::Separator();
                char lbl[64];
                std::snprintf(lbl, sizeof lbl, "The range (%u bytes)", S.range.cells() << HeatMap::kCellShift);
                const bool open = ImGui::BeginMenu(lbl);
                rec(lbl);
                if (open) {
                    const uint8_t kind = heatWatchKind(A, m, mem, S.range);
                    static const struct { const char* label; uint8_t kind; } kItems[] = {
                        {"Break on read", Cpu68k::WatchRead},
                        {"Break on write", Cpu68k::WatchWrite},
                        {"Break on read or write", Cpu68k::WatchReadWrite}};
                    for (const auto& it : kItems) {
                        // Comme dans le débogueur : l'entrée cochée se retire d'un clic.
                        if (ImGui::MenuItem(it.label, nullptr, kind == it.kind))
                            heatSetWatch(A, m, mem, S.range, kind == it.kind ? 0 : it.kind);
                        rec(std::string(lbl) + "/" + it.label);
                    }
                    if (ImGui::MenuItem("Add to Watch")) {
                        char expr[16];
                        const uint32_t lo = hv::cellAddress(mem, S.range.region, S.range.lo);
                        std::snprintf(expr, sizeof expr, "$%0*X", mem.addressDigits, lo);
                        A.watches.add(expr, neost::watchlist::Format::Long);
                        A.showWatch = true;
                    }
                    rec(std::string(lbl) + "/Add to Watch");
                    ImGui::EndMenu();
                }
                if (ImGui::MenuItem("Clear the range", "Esc")) S.range = hv::CellRange{};
                rec("Clear the range");
            }
        }
        ImGui::EndPopup();
    }
}
