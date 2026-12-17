// Theme — voir Theme.hpp.
#include "gui/Theme.hpp"
#include "gui/UiScale.hpp"

#include <algorithm>
#include <cstdarg>
#include <cstring>

namespace theme {
namespace {
constexpr ImVec4 hex(unsigned v, float a = 1.0f) {
    return ImVec4(float((v >> 16) & 0xFF) / 255.0f, float((v >> 8) & 0xFF) / 255.0f, float(v & 0xFF) / 255.0f, a);
}
ImVec4 mix(const ImVec4& a, const ImVec4& b, float t) {
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1.0f);
}
ImVec4 alpha(ImVec4 c, float a) { c.w = a; return c; }

struct Spec { Accent name; unsigned base, light, dark; };
constexpr Spec kSpecs[] = {
    {{"blue",  "Blue"},              0x5B9DFF, 0x8CBBFF, 0x3C78D8},
    {{"green", "Green (GEM desktop)"}, 0x3ED67A, 0x74E8A0, 0x28A85A},
    {{"amber", "Amber"},             0xFFB347, 0xFFCB80, 0xD98B1F},
    {{"red",   "Red (Fuji)"},        0xF2555A, 0xFF8286, 0xC33A3F},
    {{"grey",  "Grey (ST case)"},    0x9AA3B2, 0xBCC3CF, 0x737C8C},
};
constexpr std::size_t kCount = sizeof kSpecs / sizeof *kSpecs;

// Du plus sombre au plus clair : fond, menus déroulants, cadres, survol, appui. Un menu reste plus sombre que les
// cadres qu'il contient, sinon le rail d'un curseur y disparaît.
constexpr ImVec4 kBack = hex(0x0E0F13), kPopup = hex(0x16181E), kFrame = hex(0x20232B), kHover = hex(0x2B2F39),
                 kPress = hex(0x373C48), kLine = hex(0x2C303A), kText = hex(0xE2E5EC), kDim = hex(0x9097A6);

Palette make(const Spec& s) {
    return {hex(s.base), hex(s.base, 0.55f), hex(0x46D08A), hex(0xFFB454), hex(0xFF6464), hex(0x66B2FF),
            kText, kDim, kLine, hex(0x3A3F4A)};
}
Palette g_palette = make(kSpecs[0]);
float   g_scale = 1.0f;
}  // namespace

const Accent* accents(std::size_t& count) {
    static Accent list[kCount];
    for (std::size_t i = 0; i < kCount; ++i) list[i] = kSpecs[i].name;
    count = kCount;
    return list;
}
std::size_t accentIndex(const std::string& id) {
    for (std::size_t i = 0; i < kCount; ++i) if (id == kSpecs[i].name.id) return i;
    return 0;
}
const Palette& palette() { return g_palette; }

float zoomSlider(float scale) {
    constexpr char label[] = "##uiscale";
    const ImGuiID id = ImGui::GetID(label);
    ImGuiStorage* storage = ImGui::GetStateStorage();
    int percent = storage->GetInt(id);
    if (percent == 0) percent = int(std::lround(scale * 100.0f));
    ImGui::SliderInt(label, &percent, int(neost::uiScale::kMin * 100),
                     int(neost::uiScale::kMax * 100), "%d %%", ImGuiSliderFlags_AlwaysClamp);
    // Changer le style pendant le glissement déplacerait le curseur sous la souris.
    storage->SetInt(id, ImGui::IsItemActive() ? percent : 0);
    return ImGui::IsItemDeactivatedAfterEdit() ? percent / 100.0f : 0.0f;
}

void apply(const std::string& accentId, float scale) {
    const Spec& spec = kSpecs[accentIndex(accentId)];
    g_palette = make(spec);
    g_scale   = std::clamp(scale, neost::uiScale::kMin, neost::uiScale::kMax);
    const ImVec4 base = hex(spec.base), light = hex(spec.light), dark = hex(spec.dark);

    ImGuiStyle s;
    ImGui::StyleColorsDark(&s);
    s.WindowRounding = 6.0f;  s.ChildRounding = 5.0f;  s.FrameRounding = 4.0f;  s.PopupRounding = 6.0f;
    s.ScrollbarRounding = 8.0f;  s.GrabRounding = 4.0f;  s.TabRounding = 5.0f;
    s.WindowBorderSize = s.ChildBorderSize = s.PopupBorderSize = 1.0f;  s.FrameBorderSize = 0.0f;
    s.WindowPadding = ImVec2(10, 9);  s.FramePadding = ImVec2(8, 4);  s.CellPadding = ImVec2(6, 4);
    s.ItemSpacing = ImVec2(8, 6);  s.ItemInnerSpacing = ImVec2(6, 4);
    s.ScrollbarSize = 13.0f;  s.GrabMinSize = 10.0f;
    s.WindowTitleAlign = ImVec2(0.02f, 0.5f);
    s.SeparatorTextBorderSize = 1.0f;  s.SeparatorTextPadding = ImVec2(12, 4);

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = kText;                     c[ImGuiCol_TextDisabled] = kDim;
    c[ImGuiCol_WindowBg] = kBack;                 c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = kPopup;                 c[ImGuiCol_Border] = kLine;
    c[ImGuiCol_FrameBg] = kFrame;                 c[ImGuiCol_FrameBgHovered] = kHover;
    c[ImGuiCol_FrameBgActive] = kPress;           c[ImGuiCol_MenuBarBg] = kPopup;
    c[ImGuiCol_TitleBg] = kPopup;                 c[ImGuiCol_TitleBgCollapsed] = kPopup;
    c[ImGuiCol_TitleBgActive] = mix(kFrame, base, 0.22f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0); c[ImGuiCol_ScrollbarGrab] = kPress;
    c[ImGuiCol_ScrollbarGrabHovered] = hex(0x484E5C);  c[ImGuiCol_ScrollbarGrabActive] = base;
    c[ImGuiCol_CheckMark] = base;                 c[ImGuiCol_SliderGrab] = base;
    c[ImGuiCol_SliderGrabActive] = light;         c[ImGuiCol_CheckboxSelectedBg] = mix(kFrame, base, 0.30f);
    c[ImGuiCol_Button] = kFrame;                  c[ImGuiCol_ButtonHovered] = kHover;
    c[ImGuiCol_ButtonActive] = mix(kPress, dark, 0.5f);
    c[ImGuiCol_Header] = alpha(base, 0.22f);      c[ImGuiCol_HeaderHovered] = alpha(base, 0.32f);
    c[ImGuiCol_HeaderActive] = alpha(base, 0.45f);
    c[ImGuiCol_Separator] = kLine;                c[ImGuiCol_SeparatorHovered] = alpha(base, 0.6f);
    c[ImGuiCol_SeparatorActive] = base;
    c[ImGuiCol_ResizeGrip] = alpha(base, 0.15f);  c[ImGuiCol_ResizeGripHovered] = alpha(base, 0.5f);
    c[ImGuiCol_ResizeGripActive] = base;
    c[ImGuiCol_Tab] = kPopup;                     c[ImGuiCol_TabHovered] = mix(kFrame, base, 0.30f);
    c[ImGuiCol_TabSelected] = mix(kHover, base, 0.18f);  c[ImGuiCol_TabSelectedOverline] = base;
    c[ImGuiCol_TabDimmed] = kPopup;               c[ImGuiCol_TabDimmedSelected] = kFrame;
    c[ImGuiCol_TabDimmedSelectedOverline] = alpha(base, 0.35f);
    c[ImGuiCol_PlotLines] = c[ImGuiCol_PlotHistogram] = base;
    c[ImGuiCol_PlotLinesHovered] = c[ImGuiCol_PlotHistogramHovered] = light;
    c[ImGuiCol_TableHeaderBg] = kFrame;           c[ImGuiCol_TableBorderStrong] = hex(0x353A45);
    c[ImGuiCol_TableBorderLight] = hex(0x23262E); c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 0.028f);
    c[ImGuiCol_TextLink] = light;                 c[ImGuiCol_TextSelectedBg] = alpha(base, 0.35f);
    c[ImGuiCol_DragDropTarget] = light;           c[ImGuiCol_NavCursor] = base;
    c[ImGuiCol_ModalWindowDimBg] = hex(0x050507, 0.6f);
#ifdef IMGUI_HAS_DOCK
    c[ImGuiCol_DockingPreview] = alpha(base, 0.45f);  c[ImGuiCol_DockingEmptyBg] = kBack;
#endif
    s.ScaleAllSizes(g_scale);
    s.FontScaleMain = g_scale;
    ImGui::GetStyle() = s;
}

void heading(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.dim);
    ImGui::SeparatorText(text);
    ImGui::PopStyleColor();
}

void chip(const char* text, const ImVec4& color) {
    const ImVec2 pad(ImGui::GetStyle().FramePadding.x * 0.8f, 1.0f), size = ImGui::CalcTextSize(text);
    const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + size.x + 2 * pad.x, a.y + size.y + 2 * pad.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, ImGui::GetColorU32(alpha(color, 0.18f)), 4.0f);
    dl->AddRect(a, b, ImGui::GetColorU32(alpha(color, 0.60f)), 4.0f);
    dl->AddText(ImVec2(a.x + pad.x, a.y + pad.y), ImGui::GetColorU32(color), text);
    ImGui::Dummy(ImVec2(b.x - a.x, b.y - a.y));
}

void led(bool on, const ImVec4& color) {
    const float r = ImGui::GetFontSize() * 0.22f, h = ImGui::GetTextLineHeight();
    const ImVec2 p = ImGui::GetCursorScreenPos(), m(p.x + r * 1.6f, p.y + h * 0.54f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (on) dl->AddCircleFilled(m, r * 1.9f, ImGui::GetColorU32(alpha(color, 0.22f)));
    dl->AddCircleFilled(m, r, ImGui::GetColorU32(on ? color : g_palette.ledOff));
    ImGui::Dummy(ImVec2(r * 3.2f, h));
    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x * 0.6f);
}

void dimWrapped(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.dim);
    ImGui::TextWrappedV(fmt, args);
    ImGui::PopStyleColor();
    va_end(args);
}

bool tooltip(const char* text) {
    const bool over = ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled);
    if (over && text && *text) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    return over;
}

bool selectableText(const char* text, bool selected) {
    if (!std::strstr(text, "##")) return ImGui::Selectable(text, selected);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::PushID(text);
    const bool clicked = ImGui::Selectable("##text", selected, ImGuiSelectableFlags_None,
                                           ImVec2(0.0f, ImGui::CalcTextSize(text, nullptr, false).y));
    ImGui::PopID();
    ImGui::GetWindowDrawList()->AddText(at, ImGui::GetColorU32(ImGuiCol_Text), text);
    return clicked;
}
}  // namespace theme
