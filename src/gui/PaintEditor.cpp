// =============================================================================
//  PaintEditor.cpp — cf. PaintEditor.hpp.
//
//  Écritures : entre deux trames, dans le dessin de l'interface, comme toute action du
//  bureau ; par core/PaintModel (BusMemory) : RAM seulement, caches vidés une fois par
//  lot. Pendant un tracé, l'image visée (adresse, plans, largeur) est figée à son début.
//
//  Trois pièges, et ce qu'on en fait :
//  · Le programme redessine : bouton Pause/Run (la pause du bureau). À l'arrêt, la trame
//    affichée ne change plus ; paintScreenPreview la recopie et repeint chaque groupe de
//    16 pixels touché, SEULEMENT si la trame montrait exactement l'ancien contenu de ce
//    groupe avec la palette du moment (sinon bordure ouverte, défilement fin, autre
//    tampon, raster : le groupe attend la reprise, et la fenêtre le dit). Rien n'avance.
//  · Double tampon : « Follow screen » suit $FF8201/03/0D (comme le Bitmap explorer) ;
//    une base qui alterne entre deux adresses est signalée, avec « Lock address ».
//  · Couleurs changées en cours d'image : Shifter::paletteChangedInDisplay (écritures
//    palette datées de la dernière trame), averti tant qu'il dure.
// =============================================================================
#include "gui/PaintEditor.hpp"
#include "gui/PaintFiles.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <unordered_map>
#include <optional>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "core/BitmapView.hpp"
#include "core/Machine.hpp"
#include "core/PaintModel.hpp"
#include "core/Videl.hpp"
#include "gui/App.hpp"
#include "gui/Panels.hpp"
#include "gui/StScreenView.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "util/Log.hpp"

namespace {
using namespace neost::paint;

enum Tool { kPencil, kEraser, kLine, kRect, kFill, kPicker, kEllipse, kSelect, kText, kToolCount };
struct ToolInfo { const char* label; const char* name; ImGuiKey key; const char* tip; };
const ToolInfo kTools[kToolCount] = {
    {ICON_FA_PENCIL_ALT, "pencil", ImGuiKey_P, "Pencil (P)"},
    {ICON_FA_ERASER, "eraser", ImGuiKey_E, "Eraser (E): paints colour 0"},
    {ICON_FA_SLASH, "line", ImGuiKey_L, "Line (L)"},
    {ICON_FA_VECTOR_SQUARE, "rectangle", ImGuiKey_R, "Rectangle (R); X: filled or not"},
    {ICON_FA_FILL_DRIP, "fill", ImGuiKey_F, "Fill (F): the area of one colour"},
    {ICON_FA_EYEDROPPER, "picker", ImGuiKey_I, "Colour picker (I): left or right button"},
    {"Ellipse", "ellipse", ImGuiKey_O, "Ellipse (O): drag its bounds. X toggles Filled."},
    {"Select", "select", ImGuiKey_S, "Select (S): drag a rectangle, then use Copy."},
    {"Text", "text", ImGuiKey_T, "Text (T): enter a label, then click to stamp it."},
};
constexpr int kZooms[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};
struct FillStyle { const char* name; Pattern pattern; };
constexpr FillStyle kFillStyles[] = {
    {"Solid", kSolidPattern},
    {"Checkerboard", {{0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55}}},
    {"Dots", {{0x88, 0, 0, 0, 0x88, 0, 0, 0}}},
    {"Diagonal", {{0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11}}},
    {"Crosshatch", {{0x88, 0x55, 0x22, 0x55, 0x88, 0x55, 0x22, 0x55}}},
};

struct Selection { Surface surface; Point start, end; };

// Une ligne de l'image présentée : d'où la puce vidéo l'a lue et où elle tombe dans la trame.
// `x0` : colonne du premier pixel lu ; seules les colonnes [winL, winR) montrent la mémoire.
// `exact` : la colonne x0 vient de la géométrie nominale ; sinon (bordure ouverte) elle n'est qu'une
// estimation, et seule une position unique où la trame montre l'ancien contenu est retenue.
struct ShownLine { int row; uint32_t base; int bytes; int x0, winL, winR; bool exact = true; };

struct PaintState {
    int tool = kPencil, toolBeforePick = kPencil;
    bool filled = false;
    int size = 1, fillStyle = 0;
    unsigned colors[2] = {1, 0};               // bouton gauche, bouton droit
    unsigned trueColors[2] = {0xFFFF, 0};      // les mêmes en vrai-couleur (RGB565 du Falcon)
    std::optional<Selection> selection;
    PixelBlock clipboard;
    bool pasting = false;
    char text[256] = {};
    int textSize = 12;
    bool textEditing = false;

    bool follow = true;                        // sinon : adresse verrouillée
    uint32_t lockAddr = 0;
    int lockPlanes = 4, lockStride = 160, lockHeight = 200;
    bool openReq = false;                      // bouton du Bitmap explorer
    uint32_t reqAddr = 0;
    int reqPlanes = 4, reqStride = 160, reqHeight = 200;
    bool reqFollow = true;

    // Tracé en cours.
    bool drawing = false;
    int button = 0;
    Surface surf;                              // figée au début du tracé
    Stroke stroke;
    Point start{0, 0}, last{0, 0};
    History history;

    // Machine à laquelle l'historique appartient.
    const Machine* owner = nullptr;
    uint64_t timeline = 0;
    MachineType type = MachineType::St;
    std::size_t ramSize = 0;

    std::string note;                          // message passager
    long noteUntil = 0;                        // trame de l'interface où il s'efface
    // Base vidéo : dernières valeurs distinctes et changements récents (trames émulées).
    uint32_t seenBase = 0, otherBase = 0;
    bool baseSeen = false;
    std::vector<long> baseChanges;
    long paletteWarnUntil = -1;

    // Aperçu à l'arrêt : chaque octet changé depuis la pause, avec sa valeur d'avant ; palette
    // du moment (registres du Shifter, et couleurs de l'image présentée sur TT et Falcon).
    std::unordered_map<uint32_t, uint8_t> touched;
    std::array<uint16_t,16> originalPalette{};
    uint32_t originalArgb[256] = {};
    int64_t previewClock = -1;
    uint64_t previewTimeline = 0;
    bool previewDirty = false;
    std::vector<uint32_t> previewPixels;
    int previewW = 0, previewH = 0, patched = 0, skipped = 0;
    std::string previewWhy;                    // pourquoi des lignes attendent la reprise

    // Dessin de la vue.
    GlScreen tex;
    std::vector<uint8_t> bytes, valid;
    std::vector<uint32_t> argb;
    uint32_t pal[256] = {};
    float scale = 1.0f;
    int hoverX = -1, hoverY = -1;
    bool nonRam = false;
    std::string status = "x 0";                // ligne d'état de la trame précédente (sa hauteur)
};
PaintState P;

void say(const std::string& text) {
    P.note = text;
    P.noteUntil = ImGui::GetFrameCount() + 360;
    if (neost::log::verbose()) std::fprintf(stderr, "[paint] %s\n", text.c_str());
}

// ---- Ce que la puce vidéo montre : ST et STE (Shifter), TT (vidéo du TT), Falcon (VIDEL) ----

bool isTt(const Machine& m) { return m.machineType() == MachineType::Tt; }
bool isFalcon(const Machine& m) { return m.machineType() == MachineType::Falcon; }
unsigned ttResolution(const Machine& m) { return (m.bus.ttVideoMode() >> 8) & 7u; }

// Image présentée : base latchée au début de la trame (pas le registre, qui peut déjà
// désigner le tampon suivant), géométrie programmée.
uint32_t shownBase(Machine& m) {
    if (isFalcon(m)) return m.bus.videl().frameBase() & 0xFFFFFEu;
    return m.shifter.shownFrameBase() & (isTt(m) ? 0xFFFFFEu : 0x3FFFFEu);
}
neost::BitmapLayout shownLayout(Machine& m) {
    if (isFalcon(m)) return neost::videlBitmapLayout(m.bus.videl());
    return neost::screenBitmapLayout(m.bus, m.shifter);
}

// Couleurs des index d'une image de `planes` ≤ 8 plans, comme la puce vidéo les sort.
void surfacePalette(Machine& m, int planes, uint32_t out[256]) {
    std::fill(out, out + 256, 0xFF000000u);
    if (planes > 8) return;
    if (isFalcon(m)) neost::videlBitmapPalette(m.bus.videl(), planes, out);
    else if (isTt(m)) neost::ttBitmapPalette(m.bus, ttResolution(m), planes, out);
    else neost::bitmapPalette(m.shifter.palette.data(), std::min(planes, 4), m.shifter.mode == Shifter::Mode::High,
                              false, out);
}
void shownPalette(Machine& m, uint32_t out[256]) { surfacePalette(m, shownLayout(m).planes, out); }

// TT : en mode « smear » (bit 15 de $FF8262, hors haute résolution), l'index 0 répète la
// couleur précédente. [B] Manuel TT030 § V ; même règle que Shifter::renderTtLine.
bool ttHold(const Machine& m) { return isTt(m) && ttResolution(m) != 6 && (m.bus.ttVideoMode() & 0x8000); }

// Vrai-couleur du Falcon : RRRRRGGGGGGBBBBB, comme decodeBitmap (core/BitmapView).
uint32_t rgb565ToArgb(unsigned p) {
    const unsigned r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
    return 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}
unsigned argbToRgb565(float r, float g, float b) {
    auto q = [](float v, int max) { return unsigned(std::lround(std::clamp(v, 0.0f, 1.0f) * float(max))); };
    return q(r, 31) << 11 | q(g, 63) << 5 | q(b, 31);
}

// Le Bus, et pour l'aperçu à l'arrêt la valeur d'avant de chaque octet touché.
struct GuiMemory : Memory {
    BusMemory bus;
    Machine& m;
    const Surface* surf = nullptr;
    bool record = false;
    GuiMemory(Machine& machine, bool paused) : bus(machine.bus, &machine.cpu), m(machine), record(paused) {}
    bool read(uint32_t a, uint8_t& v) const override { return bus.read(a, v); }
    bool write(uint32_t a, uint8_t v) override {
        if (record) remember(a);
        return bus.write(a, v);
    }
    // Valeur d'avant de l'octet `a`, la première fois qu'on l'écrit à l'arrêt.
    void remember(uint32_t a) {
        if (P.touched.empty()) {
            P.originalPalette = m.shifter.palette;
            shownPalette(m, P.originalArgb);
            P.previewClock = m.sched.now();
            P.previewTimeline = m.timeline();
        }
        P.previewDirty = true;
        a &= m.bus.addressMask();
        if (P.touched.count(a)) return;
        uint8_t v = 0;
        if (m.bus.peekMapped8(a, v)) P.touched.emplace(a, v);
    }
};

void forgetPreview() {
    P.touched.clear();
    P.previewDirty = false;
    P.patched = P.skipped = 0;
}

Surface currentSurface(Machine& m) {
    const uint32_t mask = m.bus.addressMask();
    if (!P.follow) return makeSurface(P.lockAddr, P.lockPlanes, P.lockStride, P.lockHeight, mask);
    const neost::BitmapLayout l = shownLayout(m);
    // Mode réservé du TT : pas d'image (planes 0) ; makeSurface retomberait sur 4 plans.
    if (l.planes == 0 || l.strideBytes <= 0) return makeSurface(shownBase(m), 4, 0, 0, mask);
    return makeSurface(shownBase(m), l.planes, l.strideBytes, l.height, mask);
}

bool sameSurface(const Surface& a, const Surface& b) {
    return a.base == b.base && a.planes == b.planes && a.strideBytes == b.strideBytes
        && a.width == b.width && a.height == b.height && a.addrMask == b.addrMask;
}

unsigned strokeColor() {
    if (P.tool == kEraser) return 0u;
    if (P.surf.planes == 16) return P.trueColors[P.button] & 0xFFFFu;
    return P.colors[P.button] & (colorCount(P.surf.planes) - 1);
}
bool closedShape() { return P.tool == kRect || P.tool == kEllipse; }
const Pattern& fillPattern() { return kFillStyles[P.fillStyle].pattern; }

void chooseTool(int tool) {
    if (tool == kPicker && P.tool != kPicker) P.toolBeforePick = P.tool;
    P.tool = tool;
    P.pasting = false;
}

void copySelection(Machine& m) {
    if (!P.selection || P.drawing) return;
    GuiMemory mem(m, false);
    Stroke none;
    const Selection& sel = *P.selection;
    P.clipboard = Canvas(mem, sel.surface, none).copy(sel.start, sel.end);
    P.pasting = false;
    say("Copied " + std::to_string(P.clipboard.width) + " x " + std::to_string(P.clipboard.height) + " pixels.");
}

void commitStroke(const char* why = nullptr) {
    if (!P.drawing) return;
    P.drawing = false;
    P.stroke.finish();
    const std::size_t n = P.stroke.edits.size(), refused = P.stroke.refused();
    if (neost::log::verbose() && n) {
        uint32_t lo = ~0u, hi = 0;
        for (const ByteEdit& e : P.stroke.edits) { lo = std::min(lo, e.addr); hi = std::max(hi, e.addr); }
        std::fprintf(stderr, "[paint] stroke %s: %zu bytes, %zu refused, $%06X-$%06X\n", P.pasting ? "paste" : kTools[P.tool].name, n,
                     refused, unsigned(lo), unsigned(hi));
    }
    P.history.push(std::move(P.stroke));
    P.stroke = Stroke{};
    if (refused) say(std::to_string(refused) + " bytes outside RAM were left as they are.");
    else if (why) say(why);
}

void cancelStroke(Machine& m) {
    if (!P.drawing) return;
    if (P.tool == kPencil || P.tool == kEraser) {
        GuiMemory mem(m, false);
        History::revert(mem, P.stroke);
        P.previewDirty = true;               // groupes déjà notés au tracé : l'aperçu se refait
    }
    P.drawing = false;
    P.stroke = Stroke{};
    say("Stroke cancelled.");
}

void undoRedo(Machine& m, const Surface& s, bool redo, bool paused) {
    if (P.drawing) return;
    GuiMemory mem(m, paused);
    mem.surf = &s;
    const History::Result r = redo ? P.history.redo(mem) : P.history.undo(mem);
    if (!r.done) return;
    if (r.palette) {
        const auto& change = *r.palette;
        // Palette ST ($FF8240) : registres du Shifter, banque TT ou registres ST du VIDEL.
        for (size_t i=0;i<change.before.size();++i) {
            const uint16_t current=m.bus.stPaletteWord(unsigned(i));
            if (current==(redo ? change.before[i] : change.after[i]))
                m.bus.setStPaletteWord(unsigned(i),redo ? change.after[i] : change.before[i]);
        }
        P.previewDirty=true;
    }
    if (neost::log::verbose())
        std::fprintf(stderr, "[paint] %s: %d restored, %d kept\n", redo ? "redo" : "undo", r.restored, r.kept);
    if (r.kept) say(std::to_string(r.kept) + (r.kept == 1 ? " byte was" : " bytes were") +
                    " changed by the program since: kept as it is.");
}

// L'historique n'appartient qu'à la machine, et à la mémoire, qui l'ont vu naître.
void checkOwner(Machine& m) {
    const bool same = P.owner == &m && P.timeline == m.timeline() && P.type == m.machineType()
                   && P.ramSize == m.bus.ram.size();
    if (same) return;
    const bool had = P.history.canUndo() || P.history.canRedo() || P.drawing;
    if (P.drawing) { P.drawing = false; P.stroke = Stroke{}; }
    P.selection.reset();
    P.pasting = false;
    P.history.clear();
    forgetPreview();
    if (P.owner && (P.type != m.machineType() || P.ramSize != m.bus.ram.size())) P.follow = true;
    P.owner = &m; P.timeline = m.timeline(); P.type = m.machineType(); P.ramSize = m.bus.ram.size();
    if (had) say("History cleared: the machine restarted or changed.");
}

// ---- Petites briques d'interface ---------------------------------------------------------

// Sur la même ligne si l'élément suivant (largeur w) y tient, sinon à la ligne.
bool flow(float w) {
    const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + w > right) return false;
    ImGui::SameLine();
    return true;
}
float buttonWidth(const char* label) {
    return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}
bool toggleButton(const char* label, bool on, const char* tip) {
    if (on) {
        ImGui::PushStyleColor(ImGuiCol_Button, theme::palette().accentDim);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme::palette().accent);
    }
    const bool hit = ImGui::Button(label);
    if (on) ImGui::PopStyleColor(2);
    theme::tooltip(tip);
    return hit;
}
ImU32 toImU32(uint32_t argb) {
    return IM_COL32((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF, 0xFF);
}

void drawToolbar(App& A, Machine& m, const Surface& s, bool drawable) {
    // Pause et reprise : la pause du bureau (Ctrl+Alt+P), appliquée entre deux trames.
    const char* run = A.dbgPaused ? ICON_FA_PLAY " Run##pause" : ICON_FA_PAUSE " Pause##pause";
    if (toggleButton(run, A.dbgPaused, A.dbgPaused ? "Let the program run again (Ctrl+Alt+P)"
                                                   : "Stop the program, to draw on a still picture (Ctrl+Alt+P)"))
        A.pauseToggleReq = true;
    ImGui::BeginDisabled(!P.history.canUndo() || P.drawing);
    flow(buttonWidth(ICON_FA_UNDO "##undo"));
    if (ImGui::Button(ICON_FA_UNDO "##undo")) undoRedo(m, s, false, A.dbgPaused);
    theme::tooltip("Undo (Ctrl+Z)");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(!P.history.canRedo() || P.drawing);
    flow(buttonWidth(ICON_FA_REDO "##redo"));
    if (ImGui::Button(ICON_FA_REDO "##redo")) undoRedo(m, s, true, A.dbgPaused);
    theme::tooltip("Redo (Ctrl+Shift+Z)");
    ImGui::EndDisabled();

    ImGui::BeginDisabled(!drawable || P.drawing);
    for (int t = 0; t < kToolCount; ++t) {
        ImGui::PushID(t);
        if (flow(buttonWidth(kTools[t].label) + (t == 0 ? ImGui::GetStyle().ItemSpacing.x : 0.0f)) && t == 0)
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x);
        if (toggleButton((std::string(kTools[t].label) + "##" + kTools[t].name).c_str(), P.tool == t && !P.pasting, kTools[t].tip))
            chooseTool(t);
        ImGui::PopID();
    }

    ImGui::BeginDisabled(!P.selection);
    flow(buttonWidth("Copy"));
    if (ImGui::Button("Copy")) copySelection(m);
    theme::tooltip("Copy the selected pixels within the Paint editor (Ctrl/Cmd+C)");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(P.clipboard.empty());
    flow(buttonWidth("Paste"));
    if (toggleButton("Paste", P.pasting, "Click the picture to place the copy (Ctrl/Cmd+V, Esc to cancel). "
                     "Fewer planes keep the low bits of each colour index."))
        P.pasting = !P.pasting;
    ImGui::EndDisabled();
    ImGui::EndDisabled();
}

void drawToolOptions(bool drawable) {
    P.textEditing = false;
    if (P.pasting) return;
    ImGui::BeginDisabled(!drawable || P.drawing);
    if (closedShape()) {
        ImGui::Checkbox("Filled", &P.filled);
        theme::tooltip("Filled shape (X)");
    }
    if (P.tool == kFill || (closedShape() && P.filled)) {
        const float w = ImGui::GetFontSize() * 9.0f;
        if (closedShape()) flow(w + ImGui::CalcTextSize("Pattern").x + ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::SetNextItemWidth(w);
        if (ImGui::BeginCombo("Pattern", kFillStyles[P.fillStyle].name)) {
            for (int i = 0; i < int(std::size(kFillStyles)); ++i) {
                if (ImGui::Selectable(kFillStyles[i].name, i == P.fillStyle)) P.fillStyle = i;
                if (i == P.fillStyle) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        theme::tooltip("The pattern repeats from the top left of the picture. Gaps keep the existing colour.");
    }
    if (P.tool == kPencil || P.tool == kEraser || P.tool == kLine || (closedShape() && !P.filled)) {
        const float w = ImGui::GetFontSize() * 6.0f;
        flow(w);
        ImGui::SetNextItemWidth(w);
        ImGui::SliderInt("##size", &P.size, 1, 8, "Size %d");
        theme::tooltip("Pen size in pixels ([ and ])");
    }
    if (P.tool == kText) {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
        ImGui::InputTextWithHint("##stamptext", "Text to stamp", P.text, sizeof P.text);
        P.textEditing = ImGui::IsItemActive();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0f);
        flow(ImGui::GetFontSize() * 7.0f);
        ImGui::SliderInt("##textsize", &P.textSize, 8, 48, "%d px");
        theme::tooltip("Text size in picture pixels");
    }
    ImGui::EndDisabled();
}

// Vrai-couleur : pas de palette, deux couleurs choisies librement (RGB565).
void drawTrueColors() {
    for (int b = 0; b < 2; ++b) {
        if (b) flow(ImGui::GetFrameHeight() * 6.0f);
        const uint32_t c = rgb565ToArgb(P.trueColors[b]);
        float rgb[3] = {float((c >> 16) & 0xFF) / 255.0f, float((c >> 8) & 0xFF) / 255.0f, float(c & 0xFF) / 255.0f};
        if (ImGui::ColorEdit3(b ? "Right##truecolor" : "Left##truecolor", rgb, ImGuiColorEditFlags_NoInputs))
            P.trueColors[b] = argbToRgb565(rgb[0], rgb[1], rgb[2]);
        theme::tooltip(b ? "Colour of the right button (true colour, 5-6-5 bits)"
                         : "Colour of the left button (true colour, 5-6-5 bits)");
    }
}

void drawPalette(int planes) {
    if (planes == 16) { drawTrueColors(); return; }
    const int n = planes > 8 ? 0 : 1 << planes;
    if (!n) return;
    const theme::Palette& tp = theme::palette();
    const float gap = n > 16 ? 1.0f : 3.0f;
    const float avail = ImGui::GetContentRegionAvail().x;
    // 256 couleurs : seize par rangée, sans numéro (l'infobulle le donne).
    const float sz = n > 16 ? std::clamp(std::floor((avail + gap) / 16.0f - gap), 5.0f, std::floor(ImGui::GetFrameHeight() * 0.45f))
                            : std::floor(ImGui::GetFrameHeight() * 1.15f);
    const int perRow = n > 16 ? 16 : std::clamp(int((avail + gap) / (sz + gap)), 1, n);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < n; ++i) {
        if (i % perRow) ImGui::SameLine(0.0f, gap);
        ImGui::PushID(i);
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##swatch", ImVec2(sz, sz), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) P.colors[0] = unsigned(i);
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) P.colors[1] = unsigned(i);
        const uint32_t c = P.pal[i];
        const ImVec2 p1(p0.x + sz, p0.y + sz);
        dl->AddRectFilled(p0, p1, toImU32(c));
        // Numéro lisible sur la teinte : clair sur sombre, sombre sur clair.
        const int lum = int((c >> 16) & 0xFF) * 3 + int((c >> 8) & 0xFF) * 6 + int(c & 0xFF);
        char num[4];
        std::snprintf(num, sizeof num, "%d", i);
        const ImVec2 ts = ImGui::CalcTextSize(num);
        if (n <= 16) dl->AddText(ImVec2(p0.x + (sz - ts.x) * 0.5f, p0.y + (sz - ts.y) * 0.5f),
                    lum > 1150 ? IM_COL32(0, 0, 0, 255) : IM_COL32(255, 255, 255, 255), num);
        if (unsigned(i) == P.colors[0]) dl->AddRect(p0, p1, ImGui::GetColorU32(tp.accent), 0.0f, 0, 3.0f);
        if (unsigned(i) == P.colors[1])
            dl->AddRect(ImVec2(p0.x + 3, p0.y + 3), ImVec2(p1.x - 3, p1.y - 3), ImGui::GetColorU32(tp.text), 0.0f, 0, 1.5f);
        else dl->AddRect(p0, p1, ImGui::GetColorU32(tp.line));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Colour %d = #%06X\nLeft click: left button\nRight click: right button", i, unsigned(c & 0xFFFFFF));
        ImGui::PopID();
    }
}

// Registre de couleur de l'index `i` : $FF8240 + 2i sur ST et STE (3 ou 4 bits par canal) ;
// $FF8400 + 2 × (banque × 16 + i) sur TT ; $FF9800 + 4i (R, G, -, B) en mode Falcon.
void colorRegister(Machine& m, int planes, unsigned i, char* text, std::size_t size, bool right) {
    const char* side = right ? "Right" : "Left";
    if (isTt(m)) {
        const unsigned index = planes == 8 ? i : ((m.bus.ttVideoMode() & 15u) * 16u + i) & 255u;
        std::snprintf(text, size, "%s %u  $%03X", side, i, unsigned(m.bus.ttVideoPalette(uint8_t(index)) & 0xFFF));
    } else if (isFalcon(m) && !(m.bus.videl().stCompatible() && planes <= 4)) {
        Videl& v = m.bus.videl();
        const unsigned at = ((planes == 4 ? (v.reg16(0x66) & 15u) * 16u : 0u) + i) & 255u;
        std::snprintf(text, size, "%s %u  $%02X%02X00%02X", side, i, v.falconPaletteByte(at * 4),
                      v.falconPaletteByte(at * 4 + 1), v.falconPaletteByte(at * 4 + 3));
    } else if (isFalcon(m)) {
        std::snprintf(text, size, "%s %u  $%03X", side, i, unsigned(m.bus.videl().reg16(0x40 + 2 * (i & 15)) & 0xFFF));
    } else {
        std::snprintf(text, size, "%s %u  $%03X", side, i, unsigned(m.shifter.palette[i & 15] & 0xFFF));
    }
}

void drawColorLine(Machine& m, int planes) {
    if (planes > 8) return;
    for (int b = 0; b < 2; ++b) {
        const unsigned i = P.colors[b] & ((1u << planes) - 1);
        char text[48];
        colorRegister(m, planes, i, text, sizeof text, b != 0);
        const float w = ImGui::GetFrameHeight() * 0.7f + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(text).x;
        if (b && flow(w + ImGui::GetStyle().ItemSpacing.x * 2))
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x * 2);
        const float sz = ImGui::GetFrameHeight() * 0.7f;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const float dy = (ImGui::GetTextLineHeight() - sz) * 0.5f;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p0.x, p0.y + dy), ImVec2(p0.x + sz, p0.y + dy + sz), toImU32(P.pal[i]));
        ImGui::Dummy(ImVec2(sz, ImGui::GetTextLineHeight()));
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::TextUnformatted(text);
    }
}

void drawAddressRow(Machine& m, const Surface& s) {
    if (ImGui::RadioButton("Follow screen", P.follow) && !P.drawing) P.follow = true;
    theme::tooltip("Draw where the video chip reads the screen ($FF8201)");
    flow(ImGui::GetFrameHeight() + ImGui::CalcTextSize("Lock address").x + ImGui::GetStyle().ItemInnerSpacing.x);
    if (ImGui::RadioButton("Lock address", !P.follow) && P.follow && !P.drawing) {
        P.follow = false;
        P.lockAddr = s.base; P.lockPlanes = s.planes; P.lockStride = s.strideBytes; P.lockHeight = s.height;
        if (neost::log::verbose()) std::fprintf(stderr, "[paint] lock $%06X\n", unsigned(s.base));
    }
    theme::tooltip("Keep drawing at this address, even when the program shows another screen");
    const int aw = m.bus.addressMask() > 0xFFFFFFu ? 8 : 6;
    char geo[64];
    std::snprintf(geo, sizeof geo, "%d x %d, %d plane%s", s.width, s.height, s.planes, s.planes > 1 ? "s" : "");
    if (P.follow) {
        char text[16];
        std::snprintf(text, sizeof text, "$%0*X", aw, unsigned(s.base));
        flow(ImGui::CalcTextSize(text).x);
        ImGui::TextDisabled("%s", text);
        flow(ImGui::CalcTextSize(geo).x);
        ImGui::TextDisabled("%s", geo);
        return;
    }
    const float w = ImGui::CalcTextSize("00000000").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    flow(w);
    ImGui::SetNextItemWidth(w);
    uint32_t addr = P.lockAddr;
    ImGui::BeginDisabled(P.drawing);
    if (ImGui::InputScalar("##lockaddr", ImGuiDataType_U32, &addr, nullptr, nullptr, aw == 8 ? "%08X" : "%06X",
                           ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue))
        P.lockAddr = addr & m.bus.addressMask() & ~1u;
    ImGui::EndDisabled();
    theme::tooltip("Address of the picture (Enter)");
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);   // rend le clavier au ST
    flow(ImGui::CalcTextSize(geo).x);
    ImGui::TextDisabled("%s", geo);
}

void drawViewRow(App& A) {
    auto zoomStep = [&](int dir) {
        int i = 0;
        const float cur = A.paintZoom ? float(A.paintZoom) : P.scale;
        if (dir > 0) { while (i < int(std::size(kZooms)) - 1 && float(kZooms[i]) <= cur + 0.01f) ++i; }
        else { i = int(std::size(kZooms)) - 1; while (i > 0 && float(kZooms[i]) >= cur - 0.01f) --i; }
        A.paintZoom = kZooms[i];
    };
    if (ImGui::Button(ICON_FA_SEARCH_MINUS "##zoomout")) zoomStep(-1);
    theme::tooltip("Zoom out (-, or the wheel over the picture)");
    flow(buttonWidth(ICON_FA_SEARCH_PLUS "##zoomin"));
    if (ImGui::Button(ICON_FA_SEARCH_PLUS "##zoomin")) zoomStep(1);
    theme::tooltip("Zoom in (+, or the wheel over the picture)");
    flow(buttonWidth("Fit"));
    if (toggleButton("Fit", A.paintZoom == 0, "Fit the picture to the window (0)")) A.paintZoom = 0;
    char z[16];
    std::snprintf(z, sizeof z, "%.0f %%", double(P.scale * 100.0f));
    flow(ImGui::CalcTextSize(z).x);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", z);
    flow(ImGui::GetFrameHeight() + ImGui::CalcTextSize("Grid").x + ImGui::GetStyle().ItemInnerSpacing.x);
    ImGui::Checkbox("Grid", &A.paintGrid);
    theme::tooltip("Pixel grid from 600 %, with a line every 16 pixels (G)");
}

// Avertissements : seulement quand ils disent quelque chose.
void drawNotices(App& A, Machine& m, const Surface& s) {
    const theme::Palette& tp = theme::palette();
    auto warn = [&](const char* text) {
        ImGui::PushStyleColor(ImGuiCol_Text, tp.warn);
        ImGui::TextWrapped(ICON_FA_WARNING " %s", text);
        ImGui::PopStyleColor();
    };
    if (P.nonRam) warn("Part of this picture is not RAM: it stays as it is.");
    // Double tampon : la base a changé au moins trois fois en deux secondes, entre deux adresses.
    const long now = A.emuFrame;
    P.baseChanges.erase(std::remove_if(P.baseChanges.begin(), P.baseChanges.end(),
                                       [&](long f) { return f < now - 100; }), P.baseChanges.end());
    if (P.baseChanges.size() >= 3 && P.otherBase != P.seenBase) {
        char text[160];
        std::snprintf(text, sizeof text, "The screen alternates between $%06X and $%06X (double buffer).",
                      unsigned(P.seenBase), unsigned(P.otherBase));
        warn(text);
        if (P.follow) {
            char lbl[48];
            std::snprintf(lbl, sizeof lbl, ICON_FA_LOCK " Lock $%06X", unsigned(s.base));
            if (ImGui::Button(lbl) && !P.drawing) {
                P.follow = false;
                P.lockAddr = s.base; P.lockPlanes = s.planes; P.lockStride = s.strideBytes; P.lockHeight = s.height;
                if (neost::log::verbose()) std::fprintf(stderr, "[paint] lock $%06X\n", unsigned(s.base));
            }
            theme::tooltip("Keep drawing in this buffer; pause to see it if the program shows the other one");
        }
    }
    if (m.shifter.paletteChangedInDisplay()) P.paletteWarnUntil = now + 100;
    if (now < P.paletteWarnUntil)
        warn("The program changes colours while the picture is drawn: the screen may show other colours than these.");
    if (ttHold(m)) warn("Smear mode: on the screen, colour 0 repeats the colour on its left.");
    if (A.dbgPaused && P.skipped > 0)
        warn("Paused: some changes will show on the screen when the program runs.");
    if (ImGui::GetFrameCount() < P.noteUntil) {
        ImGui::PushStyleColor(ImGuiCol_Text, tp.info);
        ImGui::TextWrapped("%s", P.note.c_str());
        ImGui::PopStyleColor();
    }
}

void handleKeys(App& A, Machine& m, const Surface& s, bool drawable) {
    // Fenêtre au premier plan : le clavier est à elle, aucune touche ne part à l'Atari
    // (InputCallbacks lit WantCaptureKeyboard) ; sans le focus, rien n'est pris ici.
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) return;
    ImGui::SetNextFrameWantCaptureKeyboard(true);
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput || P.textEditing) return;
    auto pressed = [](ImGuiKey k) { return ImGui::IsKeyPressed(k, false); };
    if (pressed(ImGuiKey_Escape)) {
        if (P.drawing) cancelStroke(m);
        else if (P.pasting) P.pasting = false;
        else P.selection.reset();
        return;
    }
    const bool cmd = io.KeyCtrl || io.KeySuper;          // Cmd sur Mac, Ctrl ailleurs
    if (cmd && !io.KeyAlt) {
        if (pressed(ImGuiKey_Z)) undoRedo(m, s, io.KeyShift, A.dbgPaused);
        if (pressed(ImGuiKey_Y)) undoRedo(m, s, true, A.dbgPaused);
        if (drawable && !P.drawing && !io.KeyShift) {
            if (pressed(ImGuiKey_C)) copySelection(m);
            if (pressed(ImGuiKey_V) && !P.clipboard.empty()) P.pasting = true;
        }
        return;
    }
    if (cmd || io.KeyAlt || P.drawing) return;
    if (drawable)
        for (int t = 0; t < kToolCount; ++t)
            if (pressed(kTools[t].key)) chooseTool(t);
    if (pressed(ImGuiKey_X)) P.filled = !P.filled;
    if (pressed(ImGuiKey_G)) A.paintGrid = !A.paintGrid;
    if (pressed(ImGuiKey_LeftBracket)) P.size = std::max(1, P.size - 1);
    if (pressed(ImGuiKey_RightBracket)) P.size = std::min(8, P.size + 1);
    if (pressed(ImGuiKey_0) || pressed(ImGuiKey_Keypad0)) A.paintZoom = 0;
    const int dir = pressed(ImGuiKey_Equal) || pressed(ImGuiKey_KeypadAdd) ? 1
                  : pressed(ImGuiKey_Minus) || pressed(ImGuiKey_KeypadSubtract) ? -1 : 0;
    if (dir) {
        int i = 0;
        const float cur = A.paintZoom ? float(A.paintZoom) : P.scale;
        if (dir > 0) { while (i < int(std::size(kZooms)) - 1 && float(kZooms[i]) <= cur + 0.01f) ++i; }
        else { i = int(std::size(kZooms)) - 1; while (i > 0 && float(kZooms[i]) >= cur - 0.01f) --i; }
        A.paintZoom = kZooms[i];
    }
}

// Aperçu avant relâchement, dans les pixels du bureau. Une texture suffit même
// pour un damier plein écran, sans dépasser les indices 16 bits d'ImGui.
void previewShape(const Surface& s) {
    if (!P.drawing || (P.tool != kLine && !closedShape()) || !sameSurface(s, P.surf)) return;
    const uint32_t color = s.planes == 16 ? rgb565ToArgb(strokeColor()) : P.pal[strokeColor() & 255];
    auto block = [&](int x0, int y0, int x1, int y1, const Pattern& pattern) {
        for (int y = std::max(y0, 0); y <= std::min(y1, s.height - 1); ++y)
            for (int x = std::max(x0, 0); x <= std::min(x1, s.width - 1); ++x)
                if (pattern.covers(x, y)) P.argb[std::size_t(y) * s.width + x] = color;
    };
    const int before = (P.size - 1) / 2, after = P.size - 1 - before;
    auto line = [&](int x0, int y0, int x1, int y1) {
        for (const Point& p : linePoints(x0, y0, x1, y1))
            block(p.x - before, p.y - before, p.x + after, p.y + after, kSolidPattern);
    };
    if (P.tool == kLine) {
        line(P.start.x, P.start.y, P.last.x, P.last.y);
    } else if (P.tool == kEllipse) {
        const int lo = P.filled ? 0 : before, hi = P.filled ? 0 : after;
        const Pattern& pattern = P.filled ? fillPattern() : kSolidPattern;
        for (const Span& row : ellipseSpans(P.start, P.last, P.filled, -hi, s.height - 1 + lo))
            block(row.left - lo, row.y - lo, row.right + hi, row.y + hi, pattern);
    } else {
        const auto [x0, x1] = std::minmax(P.start.x, P.last.x);
        const auto [y0, y1] = std::minmax(P.start.y, P.last.y);
        if (P.filled) block(x0, y0, x1, y1, fillPattern());
        else {
            line(x0, y0, x1, y0);
            line(x0, y1, x1, y1);
            line(x0, y0, x0, y1);
            line(x1, y0, x1, y1);
        }
    }
}

// Lecture de l'image (sans effet de bord) et texture ; les rangées hors RAM sont notées.
void readPicture(Machine& m, const Surface& s) {
    neost::BitmapLayout lay;
    lay.planes = s.planes; lay.strideBytes = s.strideBytes; lay.height = s.height;
    const std::size_t n = neost::bitmapBytes(lay);
    P.bytes.assign(n, 0);
    P.valid.assign(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        uint8_t v = 0;
        if (m.bus.peekMapped8((s.base + uint32_t(i)) & s.addrMask, v)) { P.bytes[i] = v; P.valid[i] = 1; }
    }
    P.nonRam = false;
    for (int y = 0; y < s.height && !P.nonRam; ++y) {
        const uint32_t row = s.base + uint32_t(y) * uint32_t(s.strideBytes);
        P.nonRam = !m.bus.ramAt(row & s.addrMask) || !m.bus.ramAt((row + uint32_t(s.strideBytes) - 1) & s.addrMask);
    }
    surfacePalette(m, s.planes, P.pal);
    P.argb.assign(std::size_t(s.width) * std::size_t(s.height), 0xFF000000u);
    // TT en mode « smear » : la vue suit l'image (index 0 = couleur précédente), comme le Bitmap explorer.
    neost::decodeBitmap(lay, P.bytes.data(), P.valid.data(), P.pal, 0xFF402040u, P.argb.data(),
                        P.follow && ttHold(m));
    previewShape(s);
    if (P.tex.tex == 0) P.tex.init();
    P.tex.update(P.argb.data(), s.width, s.height);
}

// Les glyphes viennent de la police du bureau. Dans l'image Atari, le seuil
// d'alpha donne une encre d'un seul index et garde le fond transparent.
void stampText(Canvas& canvas, Point at, unsigned color) {
    ImFont* font = ImGui::GetFont();
    ImFontAtlas* atlas = font->OwnerAtlas;
    ImFontBaked* baked = font->GetFontBaked(float(P.textSize), 1.0f);
    if (!baked) return;
    const char* end = P.text + std::strlen(P.text);
    float pen = float(at.x);
    for (const char* p = P.text; p < end && pen < float(canvas.surface().width);) {
        unsigned code;
        p += ImTextCharFromUtf8(&code, p, end);
        const ImFontGlyph* glyph = baked->FindGlyph(code <= IM_UNICODE_CODEPOINT_MAX ? ImWchar(code) : ImWchar(0xFFFD));
        if (!glyph) continue;
        // FindGlyph peut agrandir l'atlas : on lit la position et la texture après cet appel.
        ImFontAtlasRect rect;
        if (glyph->Visible && atlas->GetCustomRect(glyph->PackId, &rect)) {
            const ImTextureData& texture = *atlas->TexData;
            const int x0 = int(std::floor(pen + glyph->X0)), y0 = at.y + int(std::floor(glyph->Y0));
            const int bpp = texture.BytesPerPixel;
            for (int y = 0; y < rect.h; ++y) {
                const uint8_t* row = texture.Pixels + (std::size_t(rect.y + y) * texture.Width + rect.x) * bpp;
                for (int x = 0; x < rect.w; ++x)
                    if (row[x * bpp + bpp - 1] >= 128) canvas.setPixel(x0 + x, y0 + y, color);
            }
        }
        pen += glyph->AdvanceX;
    }
}

void beginStroke(Machine& m, const Surface& s, int button, int x, int y, bool paused) {
    P.button = button;
    if (P.tool == kPicker && !P.pasting) {
        GuiMemory mem(m, false);
        Stroke none;
        const int v = Canvas(mem, s, none).pixel(x, y);
        if (v >= 0) (s.planes == 16 ? P.trueColors : P.colors)[button] = unsigned(v);
        P.tool = P.toolBeforePick;
        return;
    }
    P.surf = s;
    P.stroke = Stroke{};
    P.start = P.last = {x, y};
    P.drawing = true;
    GuiMemory mem(m, paused);
    mem.surf = &P.surf;
    Canvas c(mem, P.surf, P.stroke);
    if (P.pasting) {
        c.paste(P.start, P.clipboard);
        commitStroke();
        P.pasting = false;
    } else if (P.tool == kText) {
        stampText(c, P.start, strokeColor());
        commitStroke();
    } else if (P.tool == kFill) {
        c.fill(x, y, strokeColor(), fillPattern());
        commitStroke();
    } else if (P.tool == kPencil || P.tool == kEraser) {
        c.brush(x, y, P.size, strokeColor());
    }
}

void continueStroke(Machine& m, int x, int y, bool released, bool paused) {
    if (P.tool == kSelect) {
        P.last = {std::clamp(x, 0, P.surf.width - 1), std::clamp(y, 0, P.surf.height - 1)};
        if (released) {
            P.selection = Selection{P.surf, P.start, P.last};
            P.drawing = false;
        }
        return;
    }
    // Bornes larges : un pointeur parti loin hors de l'image ne coûte pas une ligne immense.
    x = std::clamp(x, -64, P.surf.width + 64);
    y = std::clamp(y, -64, P.surf.height + 64);
    GuiMemory mem(m, paused);
    mem.surf = &P.surf;
    Canvas c(mem, P.surf, P.stroke);
    if (P.tool == kPencil || P.tool == kEraser) {
        if (x != P.last.x || y != P.last.y) c.line(P.last.x, P.last.y, x, y, P.size, strokeColor());
        P.last = {x, y};
    } else {
        P.last = {x, y};
    }
    if (!released) return;
    if (P.tool == kLine) c.line(P.start.x, P.start.y, P.last.x, P.last.y, P.size, strokeColor());
    if (P.tool == kRect) c.rect(P.start.x, P.start.y, P.last.x, P.last.y, P.filled, P.size, strokeColor(), fillPattern());
    if (P.tool == kEllipse) c.ellipse(P.start, P.last, P.filled, P.size, strokeColor(), fillPattern());
    commitStroke();
}

void drawCanvas(App& A, Machine& m, const Surface& s, bool drawable) {
    // Place de la ligne d'état, repliée à la largeur de la fenêtre (texte de la trame précédente).
    const float statusH = ImGui::CalcTextSize(P.status.c_str(), nullptr, false, ImGui::GetContentRegionAvail().x).y
                        + ImGui::GetStyle().ItemSpacing.y * 2.0f;
    // Toujours une vue utilisable : dans une fenêtre basse, la fenêtre défile plutôt que d'écraser l'image.
    const float viewH = std::max(ImGui::GetContentRegionAvail().y - statusH, ImGui::GetFontSize() * 12.0f);
    ImGui::BeginChild("##paintview", ImVec2(0, viewH), true,
                      ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    ImGuiIO& io = ImGui::GetIO();
    float sc = float(A.paintZoom);
    if (A.paintZoom == 0)
        sc = std::clamp(std::min((avail.x - 1.0f) / float(s.width), (avail.y - 1.0f) / float(s.height)), 0.25f, 32.0f);
    // Molette : un cran de zoom, le pixel sous le pointeur reste sous le pointeur.
    if (ImGui::IsWindowHovered() && io.MouseWheel != 0.0f) {
        int i = 0;
        if (io.MouseWheel > 0) { while (i < int(std::size(kZooms)) - 1 && float(kZooms[i]) <= sc + 0.01f) ++i; }
        else { i = int(std::size(kZooms)) - 1; while (i > 0 && float(kZooms[i]) >= sc - 0.01f) --i; }
        const float next = float(kZooms[i]);
        if (next != sc) {
            const ImVec2 cur = ImGui::GetCursorScreenPos();
            const float ax = io.MousePos.x - cur.x, ay = io.MousePos.y - cur.y;   // depuis l'origine de l'image
            const ImVec2 win = ImGui::GetWindowPos();
            const float vx = io.MousePos.x - win.x, vy = io.MousePos.y - win.y;  // dans la vue
            A.paintZoom = kZooms[i];
            ImGui::SetScrollX(std::max(0.0f, ax / sc * next - vx + ImGui::GetStyle().WindowPadding.x));
            ImGui::SetScrollY(std::max(0.0f, ay / sc * next - vy + ImGui::GetStyle().WindowPadding.y));
            sc = next;
        }
    }
    P.scale = sc;
    const ImVec2 size(float(s.width) * sc, float(s.height) * sc);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
                                             | ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddImage((ImTextureID)(intptr_t)P.tex.tex, o, ImVec2(o.x + size.x, o.y + size.y));

    // Grille : chaque pixel à fort zoom, et une ligne tous les 16 (un groupe de mots).
    if (A.paintGrid && sc >= 6.0f) {
        const ImVec2 c0 = ImGui::GetWindowDrawList()->GetClipRectMin(), c1 = ImGui::GetWindowDrawList()->GetClipRectMax();
        const int x0 = std::max(0, int((c0.x - o.x) / sc)), x1 = std::min(s.width, int((c1.x - o.x) / sc) + 1);
        const int y0 = std::max(0, int((c0.y - o.y) / sc)), y1 = std::min(s.height, int((c1.y - o.y) / sc) + 1);
        const ImU32 thin = IM_COL32(128, 128, 128, 70), word = IM_COL32(160, 160, 160, 150);
        for (int x = x0; x <= x1; ++x)
            dl->AddLine(ImVec2(o.x + float(x) * sc, o.y + float(y0) * sc), ImVec2(o.x + float(x) * sc, o.y + float(y1) * sc),
                        x % 16 ? thin : word);
        for (int y = y0; y <= y1; ++y)
            dl->AddLine(ImVec2(o.x + float(x0) * sc, o.y + float(y) * sc), ImVec2(o.x + float(x1) * sc, o.y + float(y) * sc), thin);
    }
    // Rangées hors RAM : voilées.
    if (P.nonRam)
        for (int y = 0; y < s.height; ++y) {
            const uint32_t row = s.base + uint32_t(y) * uint32_t(s.strideBytes);
            if (m.bus.ramAt(row & s.addrMask) && m.bus.ramAt((row + uint32_t(s.strideBytes) - 1) & s.addrMask)) continue;
            dl->AddRectFilled(ImVec2(o.x, o.y + float(y) * sc), ImVec2(o.x + size.x, o.y + float(y + 1) * sc),
                              IM_COL32(200, 40, 40, 90));
        }
    const bool mouseValid = ImGui::IsMousePosValid();
    const int px = mouseValid ? int(std::floor((io.MousePos.x - o.x) / sc)) : P.last.x;
    const int py = mouseValid ? int(std::floor((io.MousePos.y - o.y) / sc)) : P.last.y;
    const bool inside = px >= 0 && py >= 0 && px < s.width && py < s.height;
    P.hoverX = hovered && inside ? px : -1;
    P.hoverY = hovered && inside ? py : -1;
    const ImU32 accent = ImGui::GetColorU32(theme::palette().accent);
    auto outline = [&](Point a, Point b) {
        dl->AddRect(ImVec2(o.x + float(std::min(a.x, b.x)) * sc, o.y + float(std::min(a.y, b.y)) * sc),
                    ImVec2(o.x + float(std::max(a.x, b.x) + 1) * sc, o.y + float(std::max(a.y, b.y) + 1) * sc),
                    accent);
    };
    if (P.drawing && P.tool == kSelect) {
        if (sameSurface(s, P.surf)) outline(P.start, P.last);
    } else if (P.selection && sameSurface(s, P.selection->surface)) {
        outline(P.selection->start, P.selection->end);
    }
    // Contour du crayon sous le pointeur.
    if (hovered && inside && drawable) {
        if (P.pasting) {
            outline({px, py}, {std::min(s.width - 1, px + P.clipboard.width - 1),
                               std::min(s.height - 1, py + P.clipboard.height - 1)});
        } else if (P.tool != kFill && P.tool != kPicker && (!P.drawing || P.tool != kSelect)) {
            const int n = (closedShape() && P.filled) || P.tool == kSelect || P.tool == kText ? 1 : P.size;
            const int half = (n - 1) / 2;
            outline({px - half, py - half}, {px - half + n - 1, py - half + n - 1});
        }
    }

    // Souris : gauche = couleur de gauche, droit = couleur de droite, milieu = déplacer.
    if (active && ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
        ImGui::SetScrollX(ImGui::GetScrollX() - io.MouseDelta.x);
        ImGui::SetScrollY(ImGui::GetScrollY() - io.MouseDelta.y);
    }
    if (P.drawing) {
        continueStroke(m, px, py, !ImGui::IsMouseDown(P.button), A.dbgPaused);
    } else if (hovered && inside && drawable) {
        if (P.pasting && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            P.pasting = false;
        } else {
            const int buttons = P.pasting || P.tool == kSelect ? 1 : 2;
            for (int b = 0; b < buttons; ++b)
                if (ImGui::IsMouseClicked(b)) { beginStroke(m, s, b, px, py, A.dbgPaused); break; }
        }
    }
    ImGui::EndChild();

    // Ligne d'état : position, mot, index ; repliée dans une fenêtre étroite.
    char line[96];
    if (drawable && P.pasting) {
        P.status = "Click to place the copy. Esc cancels.";
        ImGui::TextWrapped("%s", P.status.c_str());
    } else if (P.hoverX >= 0) {
        GuiMemory mem(m, false);
        Stroke none;
        const int v = Canvas(mem, s, none).pixel(P.hoverX, P.hoverY);
        const int aw = m.bus.addressMask() > 0xFFFFFFu ? 8 : 6;
        char what[24];
        if (v >= 0 && s.planes == 16) std::snprintf(what, sizeof what, "colour $%04X", v);
        else if (v >= 0) std::snprintf(what, sizeof what, "colour %d", v);
        else std::snprintf(what, sizeof what, "not mapped");
        std::snprintf(line, sizeof line, "x %d  y %d   word $%0*X   %s", P.hoverX, P.hoverY, aw,
                      unsigned(wordAddress(s, P.hoverX, P.hoverY)), what);
        P.status = line;
        ImGui::TextWrapped("%s", line);
    } else {
        P.status = drawable ? "Left button: left colour. Right button: right colour. Middle: move."
                            : "Nothing to draw on here.";
        if (P.tool == kSelect) P.status = "Drag to select pixels. Use Copy to keep them.";
        if (P.tool == kText) P.status = "Enter text, then click the picture to stamp it.";
        ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().dim);
        ImGui::TextWrapped("%s", P.status.c_str());
        ImGui::PopStyleColor();
    }
}

// Base vidéo : relevée à chaque trame de l'interface, fenêtre ouverte.
void watchBase(App& A, Machine& m) {
    const uint32_t base = shownBase(m);
    if (!P.baseSeen) { P.seenBase = P.otherBase = base; P.baseSeen = true; return; }
    if (base == P.seenBase) return;
    P.otherBase = P.seenBase;
    P.seenBase = base;
    P.baseChanges.push_back(A.emuFrame);
}
}  // namespace

void openPaintEditorAt(App& A, uint32_t addr, int planes, int strideBytes, int height, bool follow) {
    P.openReq = true;
    P.reqAddr = addr; P.reqPlanes = planes; P.reqStride = strideBytes; P.reqHeight = height; P.reqFollow = follow;
    showPanel(A, "paint");
}

// Prévalider tous les octets avant le premier changement, notamment lorsque
// l’utilisateur a verrouillé une adresse au bord de la RAM. Le pas reste celui
// du STE, même si les colonnes de défilement ne font pas partie du fichier.
static void applyPicture(App& app, Machine& m, const Surface& s, const Indexed& picture) {
    const int width = picture.planes == 4 ? 320 : 640;
    const int row = width * picture.planes / 8;
    if (s.base<8 || s.planes!=picture.planes || s.strideBytes<row ||
        picture.pixels.size()!=size_t(width*s.height)) {
        say("Invalid target. Select a screen in RAM.");
        return;
    }
    for (int y=0;y<s.height;++y) for (int i=0;i<row;++i) {
        const uint32_t a=s.base+uint32_t(y*s.strideBytes+i);
        if (a>s.addrMask || !m.bus.ramAt(a)) {
            say("Picture would extend outside RAM. Nothing written.");
            return;
        }
    }
    app.dbgPaused=true;
    P.pasting=P.textEditing=false;
    GuiMemory mem(m,true);
    mem.surf=&s;
    Stroke stroke;
    Canvas canvas(mem,s,stroke);
    for (int y=0;y<s.height;++y) {
        for (int i=0;i<row;i+=2*s.planes) mem.remember(s.base+uint32_t(y*s.strideBytes+i));
        for (int x=0;x<width;++x) canvas.setPixel(x,y,picture.pixels[size_t(y*width+x)]);
    }
    PaletteEdit change{};
    for (unsigned i=0;i<16;++i) change.before[i]=change.after[i]=m.bus.stPaletteWord(i);
    std::copy_n(picture.palette.begin(),1<<s.planes,change.after.begin());
    if (change.before!=change.after) {
        stroke.palette=change;
        for (unsigned i=0;i<16;++i) m.bus.setStPaletteWord(i,change.after[i]);
        P.previewDirty=true;
    }
    P.history.push(std::move(stroke));
    say("Picture and palette applied. Atari paused.");
}

void drawPaintEditor(App& A, Machine& machine) {
    checkOwner(machine);
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 30.0f, ImGui::GetFontSize() * 36.0f), ImGuiCond_FirstUseEver);
    const bool open = ImGui::Begin(kPaintWindowTitle, &A.showPaint);
    if (!open || !A.showPaint) {
        commitStroke();                       // fenêtre repliée ou fermée en plein tracé
        P.pasting = false;
        P.textEditing = false;
        ImGui::End();
        return;
    }
    if (P.openReq && !P.drawing) {
        P.openReq = false;
        P.follow = P.reqFollow;
        P.lockAddr = P.reqAddr & machine.bus.addressMask() & ~1u;
        P.lockPlanes = P.reqPlanes; P.lockStride = P.reqStride; P.lockHeight = P.reqHeight;
        if (neost::log::verbose())
            std::fprintf(stderr, "[paint] open at $%06X, %d planes, %s\n", unsigned(P.lockAddr), P.lockPlanes,
                         P.follow ? "following the screen" : "locked");
    }
    watchBase(A, machine);
    Surface s = currentSurface(machine);
    // Résolution changée pendant un tracé : il s'arrête là où il en est.
    if (P.drawing && (s.planes != P.surf.planes || s.strideBytes != P.surf.strideBytes || s.height != P.surf.height))
        commitStroke("The resolution changed: the stroke stops there.");
    const bool drawable = s.width > 0 && s.height > 0;

    Indexed imported;
    if (drawPaintFiles(A,s,P.drawing,imported)) applyPicture(A,machine,s,imported);
    drawToolbar(A, machine, s, drawable);
    drawToolOptions(drawable);
    drawAddressRow(machine, s);
    handleKeys(A, machine, s, drawable);
    if (drawable) {
        readPicture(machine, s);
        drawPalette(s.planes);
        drawColorLine(machine, s.planes);
    }
    drawViewRow(A);
    drawNotices(A, machine, s);
    if (drawable) drawCanvas(A, machine, s, drawable);
    else theme::dimWrapped("The video chip shows no picture in this mode (reserved TT mode or no line width).");
    ImGui::End();
}

namespace {
// Lignes de l'image présentée, d'après la base latchée et la géométrie programmée : la
// ligne y vient de base + y × pas, et tombe à la rangée activeTop() + y, à partir de la
// colonne activeLeft(). Sur ST et STE, une bordure ouverte ou un défilement fin déplace la
// ligne : la vérification de paintScreenPreview la refuse alors.
std::vector<ShownLine> nominalLines(Machine& m, int planes, int stride) {
    std::vector<ShownLine> lines;
    const Shifter& sh = m.shifter;
    const int W = sh.width();
    const int left = sh.activeLeft(), right = std::min(W, left + sh.activeWidth());
    const uint32_t base = shownBase(m);
    const int visible = planes == 16 ? 2 * sh.activeWidth() : (sh.activeWidth() + 15) / 16 * 2 * planes;
    for (int y = 0; y < sh.activeHeight(); ++y)
        lines.push_back({sh.activeTop() + y, base + uint32_t(y) * uint32_t(stride), std::min(stride, visible), left, left,
                         right});
    return lines;
}

// ST, STE et Mega, d'après la trame présentée : adresse lue par chaque ligne (journal du
// faisceau, VideoWriteLog::lines, attaché fenêtre ouverte), fenêtre d'affichage et défilement fin
// de la GLUE (Shifter::inspectLine), repère colonne ↔ cycle de Shifter::pixelMap. Vide si le
// journal ne couvre pas toute la trame (fenêtre ouverte machine déjà à l'arrêt).
std::vector<ShownLine> loggedLines(App& A, const Shifter& sh) {
    std::vector<ShownLine> lines;
    const neost::VideoWriteLog& log = A.beamLog;
    const neost::beaminspect::PixelMap pm = sh.pixelMap();
    if (!pm.valid || !log.fromFrameStart || sh.mode == Shifter::Mode::High) return lines;
    const int ppc = pm.pixelsPerCycle;
    for (int sl = 0; sl < int(log.lines.size()); ++sl) {
        const neost::VideoLineFetch& f = log.lines[std::size_t(sl)];
        neost::beaminspect::LineState ls;
        if (f.bytes <= 0 || !sh.inspectLine(sl, ls) || !ls.displayed) continue;
        const int row = pm.topRow + (sl - pm.firstLine);
        if (row < 0 || row >= pm.height) continue;
        const int scroll = std::max(0, neost::beaminspect::fineScroll(ls));
        ShownLine L;
        L.row = row;
        L.base = f.base;
        L.bytes = f.bytes;
        if (ls.borderMask == 0) {
            // Ligne nominale : le premier mot lu sort au début du DE, décalé du défilement fin.
            L.winL = std::max(0, (pm.deStartCycle - pm.visFirstCycle) * ppc);
            L.winR = std::min(pm.width, (pm.deEndCycle - pm.visFirstCycle) * ppc);
            L.x0 = L.winL - scroll;
        } else {
            // Bordure ouverte : fenêtre de la GLUE, resserrée de 8 pixels de chaque côté (sa
            // convention de cycle n'est pas celle du tracé au pixel près).
            L.winL = std::max(0, (ls.deStart - pm.visFirstCycle) * ppc + 8);
            L.winR = std::min(pm.width, (ls.deEnd - pm.visFirstCycle) * ppc - 8);
            L.x0 = L.winL - 8 - scroll;
            L.exact = false;
        }
        lines.push_back(L);
    }
    return lines;
}

// Couleur de l'index `v` (RGB565 en vrai-couleur) dans la palette `pal`.
uint32_t colorOf(int planes, const uint32_t* pal, unsigned v) {
    return planes == 16 ? rgb565ToArgb(v) : pal[v & 255u];
}
}  // namespace

const uint32_t* paintScreenPreview(App& A, Machine& machine, int& width, int& height) {
    if (P.touched.empty()) return nullptr;
    const Shifter& sh = machine.shifter;
    if (!A.dbgPaused || A.kiosk || machine.sched.now() != P.previewClock || machine.timeline() != P.previewTimeline) {
        // La machine a avancé (reprise, pas à pas) : sa trame montre déjà la mémoire.
        forgetPreview();
        return nullptr;
    }
    const int W = sh.width(), H = sh.height();
    if (P.previewDirty || P.previewW != W || P.previewH != H) {
        P.previewDirty = false;
        P.previewW = W; P.previewH = H;
        const uint32_t* raw = sh.pixels();
        P.previewPixels.assign(raw, raw + std::size_t(W) * std::size_t(H));
        P.patched = P.skipped = 0;
        P.previewWhy.clear();
        const neost::BitmapLayout lay = shownLayout(machine);
        const int planes = lay.planes;
        const uint32_t mask = machine.bus.addressMask();
        uint32_t now[256];
        shownPalette(machine, now);
        // TT en mode « smear » : l'index 0 répète la couleur précédente de la ligne, tenue depuis
        // la couleur 0 au début de chaque ligne ([B] Manuel TT030 § V ; [F] remise à zéro au
        // retour horizontal, même règle que Shifter::renderTtLine). Une ligne se compare et se
        // repeint donc d'un seul tenant, depuis son premier pixel.
        const bool hold = ttHold(machine);
        if (planes == 0 || lay.strideBytes <= 0) {
            P.skipped = 1;
            P.previewWhy = "no picture";
        } else {
            const int groupBytes = 2 * planes;  // 16 pixels ; 32 octets en vrai-couleur
            std::vector<uint8_t> oldBytes, newBytes;
            std::vector<ShownLine> lines = loggedLines(A, sh);
            const bool logged = !lines.empty();
            if (!logged) lines = nominalLines(machine, planes, lay.strideBytes);
            // ST et STE : palette de chaque colonne telle que la trame l'a rendue (rasters,
            // Spectrum 512), et les registres changés depuis la pause par l'éditeur (import).
            const bool columns = !sh.hasNativeFrame() && sh.mode != Shifter::Mode::High;
            std::vector<std::array<uint16_t, 16>> colPal;
            std::vector<std::array<uint32_t, 16>> oldArgb, newArgb;
            for (const ShownLine& L : lines) {
                if (L.row < 0 || L.row >= H || L.bytes < groupBytes) continue;
                const int bytes = L.bytes / groupBytes * groupBytes;
                oldBytes.assign(std::size_t(bytes), 0);
                newBytes.assign(std::size_t(bytes), 0);
                bool changed = false, readable = true;
                for (int i = 0; i < bytes && readable; ++i) {
                    const uint32_t a = (L.base + uint32_t(i)) & mask;
                    readable = machine.bus.peekMapped8(a, newBytes[std::size_t(i)]);
                    const auto it = P.touched.find(a);
                    oldBytes[std::size_t(i)] = it != P.touched.end() ? it->second : newBytes[std::size_t(i)];
                    changed |= oldBytes[std::size_t(i)] != newBytes[std::size_t(i)];
                }
                if (!readable || !changed) continue;
                const int n = planes == 16 ? bytes / 2 : bytes / groupBytes * 16;
                if (columns && sh.rowPalettes(L.row, colPal)) {
                    oldArgb.resize(colPal.size());
                    newArgb.resize(colPal.size());
                    for (std::size_t x = 0; x < colPal.size(); ++x)
                        for (int i = 0; i < 16; ++i) {
                            const uint16_t was = colPal[x][std::size_t(i)];
                            oldArgb[x][std::size_t(i)] = Shifter::stColorToArgb(was);
                            const bool edited = sh.palette[std::size_t(i)] != P.originalPalette[std::size_t(i)];
                            newArgb[x][std::size_t(i)] = Shifter::stColorToArgb(edited ? sh.palette[std::size_t(i)] : was);
                        }
                } else {
                    colPal.clear();
                }
                const bool perColumn = !colPal.empty() && int(colPal.size()) >= W;
                auto before = [&](int x, unsigned v) {
                    return perColumn ? oldArgb[std::size_t(x)][v & 15u] : colorOf(planes, P.originalArgb, v);
                };
                auto after = [&](int x, unsigned v) {
                    return perColumn ? newArgb[std::size_t(x)][v & 15u] : colorOf(planes, now, v);
                };
                if (hold) {
                    // Couleur tenue : la ligne entière, à sa place nominale (le TT n'a ni bordure
                    // ouverte ni défilement fin), ancienne image d'abord.
                    const uint32_t* src = raw + std::size_t(L.row) * std::size_t(W);
                    const int from = std::max({L.winL, L.x0, 0}), to = std::min({L.winR, L.x0 + n, W});
                    uint32_t heldOld = P.originalArgb[0], heldNew = now[0];
                    bool same = from < to && from == L.x0;
                    for (int x = L.x0; x < to && same; ++x) {
                        const unsigned v = neost::bitmapPixelIndex(oldBytes.data(), planes, x - L.x0);
                        if (v) heldOld = P.originalArgb[v & 255u];
                        same = x < from || src[x] == heldOld;
                    }
                    if (!same) { ++P.skipped; continue; }
                    uint32_t* dst = P.previewPixels.data() + std::size_t(L.row) * std::size_t(W);
                    for (int x = L.x0; x < to; ++x) {
                        const unsigned v = neost::bitmapPixelIndex(newBytes.data(), planes, x - L.x0);
                        if (v) heldNew = now[v & 255u];
                        if (x >= from) dst[x] = heldNew;
                    }
                    ++P.patched;
                    continue;
                }
                // La trame doit montrer l'ancien contenu de la ligne, pixel pour pixel, avec la
                // palette de chaque colonne : sinon elle vient d'ailleurs (autre tampon, pixels
                // doublés, rendu moyenné) et la ligne attend la reprise.
                const uint32_t* src = raw + std::size_t(L.row) * std::size_t(W);
                auto shownAt = [&](int x0) {
                    const int from = std::max({L.winL, x0, 0}), to = std::min({L.winR, x0 + n, W});
                    if (from >= to) return false;
                    for (int x = from; x < to; ++x)
                        if (src[x] != before(x, neost::bitmapPixelIndex(oldBytes.data(), planes, x - x0))) return false;
                    return true;
                };
                // Position : la nominale si la trame l'y montre ; sinon, à 16 pixels près, la seule
                // où elle la montre (bordure ouverte : jamais la nominale seule, elle n'est qu'estimée).
                int x0 = L.x0, found = 0;
                if (!(L.exact && shownAt(L.x0)))
                    for (int d = -16; d <= 16 && found < 2; ++d)
                        if (shownAt(L.x0 + d)) { x0 = L.x0 + d; ++found; }
                if (!(L.exact && shownAt(L.x0)) && found != 1) { ++P.skipped; continue; }
                uint32_t* dst = P.previewPixels.data() + std::size_t(L.row) * std::size_t(W);
                const int from = std::max({L.winL, x0, 0}), to = std::min({L.winR, x0 + n, W});
                for (int x = from; x < to; ++x)
                    dst[x] = after(x, neost::bitmapPixelIndex(newBytes.data(), planes, x - x0));
                ++P.patched;
            }
            if (P.skipped) P.previewWhy = "the screen does not show this memory as it is";
            if (neost::log::verbose())
                std::fprintf(stderr, "[paint] preview lines from %s, %s palette\n",
                             logged ? "the beam log" : "the video base", columns ? "per-column" : "frame");
        }
        if (neost::log::verbose())
            std::fprintf(stderr, "[paint] preview: %d lines shown, %d left for the next frame%s%s\n", P.patched,
                         P.skipped, P.previewWhy.empty() ? "" : ": ", P.previewWhy.c_str());
    }
    width = W;
    height = H;
    return P.previewPixels.data();
}

void paintLogState(App& A, const std::string& tag) {
    Machine& m = *A.machine;
    const Surface s = currentSurface(m);
    int px = -1;
    uint32_t argb = 0;
    int fx = -1, fy = -1;
    uint32_t screen = 0;
    if (P.hoverX >= 0) {
        GuiMemory mem(m, false);
        Stroke none;
        px = Canvas(mem, s, none).pixel(P.hoverX, P.hoverY);
        uint32_t pal[256];
        surfacePalette(m, s.planes, pal);
        if (px >= 0) argb = colorOf(s.planes, pal, unsigned(px)) & 0xFFFFFF;
        fx = m.shifter.activeLeft() + P.hoverX;
        fy = m.shifter.activeTop() + P.hoverY;
        // ST et STE : couleur de l'index sous le pointeur avec la palette de cette colonne de la
        // trame (rasters), celle qu'un écran sans bordure ouverte ni défilement fin y montre.
        std::vector<std::array<uint16_t, 16>> cols;
        if (px >= 0 && s.planes <= 4 && m.shifter.rowPalettes(fy, cols) && fx >= 0 && fx < int(cols.size()))
            argb = Shifter::stColorToArgb(cols[std::size_t(fx)][unsigned(px) & 15u]) & 0xFFFFFF;
        // Ce que l'écran montre là : l'aperçu à l'arrêt, sinon la trame du Shifter.
        int w = m.shifter.width(), h = m.shifter.height();
        const uint32_t* shown = paintScreenPreview(A, m, w, h);
        if (!shown) shown = m.shifter.pixels();
        if (fx >= 0 && fy >= 0 && fx < w && fy < h) screen = shown[std::size_t(fy) * std::size_t(w) + std::size_t(fx)] & 0xFFFFFF;
    }
    std::fprintf(stderr,
                 "[paint] state %s: open=%d base=$%06X planes=%d follow=%d tool=%s colors=%u/%u size=%d undo=%zu "
                 "redo=%zu paused=%d hover=%d,%d px=%d screen=%d,%d argb=%06X shown=%06X zoom=%d grid=%d preview=%d/%d "
                 "dbuf=%zu palwarn=%d wantkbd=%d stkeys=%ld machine=%s\n",
                 tag.c_str(), A.showPaint ? 1 : 0, unsigned(s.base), s.planes, P.follow ? 1 : 0, kTools[P.tool].name,
                 P.colors[0], P.colors[1], P.size, P.history.undoCount(), P.history.redoCount(), A.dbgPaused ? 1 : 0,
                 P.hoverX, P.hoverY, px, fx, fy, unsigned(argb), unsigned(screen), A.paintZoom, A.paintGrid ? 1 : 0, P.patched, P.skipped,
                 P.baseChanges.size(), A.emuFrame < P.paletteWarnUntil ? 1 : 0, ImGui::GetIO().WantCaptureKeyboard ? 1 : 0,
                 A.stKeyMakes, machineName(m.machineType()));
}
