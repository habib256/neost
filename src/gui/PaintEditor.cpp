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
#include <optional>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "core/BitmapView.hpp"
#include "core/Machine.hpp"
#include "core/PaintModel.hpp"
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

// Contenu d'un groupe de 16 pixels avant le premier changement fait à l'arrêt.
struct Touched { uint8_t orig[8]; int planes, x, y; };

struct PaintState {
    int tool = kPencil, toolBeforePick = kPencil;
    bool filled = false;
    int size = 1, fillStyle = 0;
    unsigned colors[2] = {1, 0};               // bouton gauche, bouton droit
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

    // Aperçu à l'arrêt.
    std::map<uint32_t, Touched> touched;
    std::array<uint16_t,16> originalPalette{};
    int64_t previewClock = -1;
    uint64_t previewTimeline = 0;
    bool previewDirty = false;
    std::vector<uint32_t> previewPixels;
    int previewW = 0, previewH = 0, patched = 0, skipped = 0;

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

// Le Bus, et pour l'aperçu à l'arrêt l'ancien contenu de chaque groupe touché.
struct GuiMemory : Memory {
    BusMemory bus;
    Machine& m;
    const Surface* surf = nullptr;
    bool record = false;
    GuiMemory(Machine& machine, bool paused) : bus(machine.bus, &machine.cpu), m(machine), record(paused) {}
    bool read(uint32_t a, uint8_t& v) const override { return bus.read(a, v); }
    bool write(uint32_t a, uint8_t v) override {
        if (record && surf) remember(a);
        return bus.write(a, v);
    }
    void remember(uint32_t a) {
        const Surface& s = *surf;
        if (s.planes > 4 || s.strideBytes <= 0) return;
        const uint32_t off = (a - s.base) & s.addrMask;
        if (off >= uint32_t(s.strideBytes) * uint32_t(s.height)) return;
        const int y = int(off / uint32_t(s.strideBytes)), g = int(off % uint32_t(s.strideBytes)) / (2 * s.planes);
        if ((g + 1) * 16 > s.width) return;
        const uint32_t group = (s.base + uint32_t(y * s.strideBytes + g * 2 * s.planes)) & s.addrMask;
        if (P.touched.empty()) { P.originalPalette = m.shifter.palette; P.previewClock = m.sched.now(); P.previewTimeline = m.timeline(); }
        P.previewDirty = true;
        if (P.touched.count(group)) return;
        Touched t{};
        for (int i = 0; i < 2 * s.planes; ++i) m.bus.peekMapped8((group + uint32_t(i)) & s.addrMask, t.orig[i]);
        t.planes = s.planes; t.x = g * 16; t.y = y;
        P.touched[group] = t;
    }
};

void forgetPreview() {
    P.touched.clear();
    P.previewDirty = false;
    P.patched = P.skipped = 0;
}

bool machineSupported(const Machine& m) {
    const MachineType t = m.machineType();
    return t != MachineType::Tt && t != MachineType::Falcon;
}

Surface currentSurface(Machine& m) {
    const uint32_t mask = m.bus.addressMask();
    if (!P.follow) return makeSurface(P.lockAddr, P.lockPlanes, P.lockStride, P.lockHeight, mask);
    const neost::BitmapLayout l = neost::screenBitmapLayout(m.bus, m.shifter);
    return makeSurface(m.shifter.videoBase & 0xFFFFFEu, l.planes, l.strideBytes, l.height, mask);
}

bool sameSurface(const Surface& a, const Surface& b) {
    return a.base == b.base && a.planes == b.planes && a.strideBytes == b.strideBytes
        && a.width == b.width && a.height == b.height && a.addrMask == b.addrMask;
}

unsigned strokeColor() { return P.tool == kEraser ? 0u : P.colors[P.button] & (colorCount(P.surf.planes) - 1); }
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
        for (size_t i=0;i<change.before.size();++i) {
            auto& current=m.shifter.palette[i];
            if (current==(redo ? change.before[i] : change.after[i]))
                current=redo ? change.after[i] : change.before[i];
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

void drawPalette(int planes) {
    const int n = planes > 4 ? 0 : 1 << planes;
    if (!n) return;
    const theme::Palette& tp = theme::palette();
    const float sz = std::floor(ImGui::GetFrameHeight() * 1.15f);
    const float gap = 3.0f;
    const float avail = ImGui::GetContentRegionAvail().x;
    const int perRow = std::clamp(int((avail + gap) / (sz + gap)), 1, n);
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
        dl->AddText(ImVec2(p0.x + (sz - ts.x) * 0.5f, p0.y + (sz - ts.y) * 0.5f),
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

void drawColorLine(const Machine& m, int planes) {
    if (planes > 4) return;
    for (int b = 0; b < 2; ++b) {
        const unsigned i = P.colors[b] & ((1u << planes) - 1);
        char text[48];
        // Valeur du registre $FF8240 + 2i : 3 bits par canal sur ST, 4 sur STE.
        std::snprintf(text, sizeof text, "%s %u  $%03X", b ? "Right" : "Left", i, unsigned(m.shifter.palette[i & 15] & 0xFFF));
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
    const uint32_t color = P.pal[strokeColor()];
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
    std::fill(std::begin(P.pal), std::end(P.pal), 0xFF000000u);
    neost::bitmapPalette(m.shifter.palette.data(), s.planes, m.shifter.mode == Shifter::Mode::High, false, P.pal);
    P.argb.assign(std::size_t(s.width) * std::size_t(s.height), 0xFF000000u);
    neost::decodeBitmap(lay, P.bytes.data(), P.valid.data(), P.pal, 0xFF402040u, P.argb.data());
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
        if (v >= 0) P.colors[button] = unsigned(v);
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
        if (v >= 0) std::snprintf(what, sizeof what, "colour %d", v);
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
void watchBase(App& A, const Machine& m) {
    const uint32_t base = m.shifter.videoBase & 0xFFFFFEu;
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
    auto& pal=m.shifter.palette;
    PaletteEdit change{pal,pal};
    std::copy_n(picture.palette.begin(),1<<s.planes,change.after.begin());
    if (change.before!=change.after) {
        stroke.palette=change;
        pal=change.after;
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
    if (!machineSupported(machine)) {
        commitStroke();
        theme::dimWrapped("ST and STE only for now. The TT and the Falcon will follow.");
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
    const bool drawable = s.planes <= 4 && s.width > 0 && s.height > 0;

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
    else theme::dimWrapped("This picture has %d planes: the editor draws in 1, 2 or 4 for now.", s.planes);
    ImGui::End();
}

const uint32_t* paintScreenPreview(App& A, Machine& machine, int& width, int& height) {
    if (P.touched.empty()) return nullptr;
    const Shifter& sh = machine.shifter;
    if (!A.dbgPaused || A.kiosk || sh.hasNativeFrame() || machine.sched.now() != P.previewClock
        || machine.timeline() != P.previewTimeline) {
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
        const int ax = sh.activeLeft(), ay = sh.activeTop();
        const uint32_t mask = machine.bus.addressMask();
        for (const auto& [group, t] : P.touched) {
            uint32_t pal[16], before[16];
            neost::bitmapPalette(P.originalPalette.data(), t.planes, sh.mode == Shifter::Mode::High, false, before);
            neost::bitmapPalette(sh.palette.data(), t.planes, sh.mode == Shifter::Mode::High, false, pal);
            const int fx = ax + t.x, fy = ay + t.y;
            bool ok = fx >= 0 && fy >= 0 && fx + 16 <= W && fy < H;
            uint8_t now[8] = {};
            for (int i = 0; ok && i < 2 * t.planes; ++i) ok = machine.bus.peekMapped8((group + uint32_t(i)) & mask, now[i]);
            // La trame doit montrer l'ancien contenu du groupe, pixel pour pixel : sinon elle
            // vient d'ailleurs (autre tampon, bordure ouverte, défilement fin, raster).
            const std::size_t at = ok ? std::size_t(fy) * std::size_t(W) + std::size_t(fx) : 0;
            for (int i = 0; ok && i < 16; ++i) ok = raw[at + i] == before[neost::bitmapPixelIndex(t.orig, t.planes, i)];
            if (!ok) { ++P.skipped; continue; }
            for (int i = 0; i < 16; ++i) P.previewPixels[at + i] = pal[neost::bitmapPixelIndex(now, t.planes, i)];
            ++P.patched;
        }
        if (neost::log::verbose())
            std::fprintf(stderr, "[paint] preview: %d groups shown, %d left for the next frame\n", P.patched, P.skipped);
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
    if (P.hoverX >= 0 && s.planes <= 4) {
        GuiMemory mem(m, false);
        Stroke none;
        px = Canvas(mem, s, none).pixel(P.hoverX, P.hoverY);
        uint32_t pal[16];
        neost::bitmapPalette(m.shifter.palette.data(), s.planes, m.shifter.mode == Shifter::Mode::High, false, pal);
        if (px >= 0) argb = pal[px & 15] & 0xFFFFFF;
        fx = m.shifter.activeLeft() + P.hoverX;
        fy = m.shifter.activeTop() + P.hoverY;
        // Ce que l'écran montre là : l'aperçu à l'arrêt, sinon la trame du Shifter.
        int w = m.shifter.width(), h = m.shifter.height();
        const uint32_t* shown = paintScreenPreview(A, m, w, h);
        if (!shown) shown = m.shifter.pixels();
        if (fx >= 0 && fy >= 0 && fx < w && fy < h) screen = shown[std::size_t(fy) * std::size_t(w) + std::size_t(fx)] & 0xFFFFFF;
    }
    std::fprintf(stderr,
                 "[paint] state %s: open=%d base=$%06X planes=%d follow=%d tool=%s colors=%u/%u size=%d undo=%zu "
                 "redo=%zu paused=%d hover=%d,%d px=%d screen=%d,%d argb=%06X shown=%06X zoom=%d grid=%d preview=%d/%d "
                 "dbuf=%zu palwarn=%d wantkbd=%d stkeys=%ld\n",
                 tag.c_str(), A.showPaint ? 1 : 0, unsigned(s.base), s.planes, P.follow ? 1 : 0, kTools[P.tool].name,
                 P.colors[0], P.colors[1], P.size, P.history.undoCount(), P.history.redoCount(), A.dbgPaused ? 1 : 0,
                 P.hoverX, P.hoverY, px, fx, fy, unsigned(argb), unsigned(screen), A.paintZoom, A.paintGrid ? 1 : 0, P.patched, P.skipped,
                 P.baseChanges.size(), A.emuFrame < P.paletteWarnUntil ? 1 : 0, ImGui::GetIO().WantCaptureKeyboard ? 1 : 0,
                 A.stKeyMakes);
}
