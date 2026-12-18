// Raccourcis, à propos, remerciements, palette de commandes. Voir InfoWindows.hpp.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

#include "BuildInfo.hpp"
#include "gui/App.hpp"
#include "gui/DebuggerKeys.hpp"
#include "gui/Credits.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Panels.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

// --- raccourcis ---------------------------------------------------------------
void drawShortcutsWindow(App& A) {
    ImGui::SetNextWindowSize(ImVec2(520, 560), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kShortcutsWindowTitle, &A.showShortcuts)) { ImGui::End(); return; }
    struct Key { const char* group; const char* keys; const char* what; };
    static constexpr Key kKeys[] = {
        {"Find anything", "Ctrl+Alt+K", "command palette: type what you want to do"},
        {"Machine", "Ctrl+Alt+P", "pause or resume"},
        {"Machine", "Ctrl+Alt+R", "go back in time (hold)"},
        {"Machine", "Ctrl+Alt+F5", "save the state of the machine"},
        {"Machine", "Ctrl+Alt+F7", "go back to the saved state"},
        {"Machine", "Ctrl+Alt+S", "take a picture of the screen"},
        {"Machine", "Ctrl+Alt+V", "start or stop recording a video"},
        {"Machine", "Ctrl+Alt+N", "next instruction, while paused"},
        {"Machine", "Ctrl+Alt+L", "slow motion: switch between 100% and the last other speed (10% at first)"},
        {"Screen and mouse", "Alt+Enter", "full screen"},
        {"Screen and mouse", "Click", "on the Atari's screen: give it the mouse"},
        {"Screen and mouse", "Middle click", "take the mouse back, or give it to the Atari"},
        {"Screen and mouse", "Ctrl+Alt+G", "the same, without a middle button"},
        {"Screen and mouse", "Ctrl+Alt+0", "reset the interface zoom to 100%"},
        {"Keyboard", "F11", "play with the arrows and the right Alt key as a joystick"},
        {"Keyboard", "F1 to F10", "go to the Atari, unless the Debugger window has the focus"},
        {"NeoST Workstation", "Any key, click", "during the fast start: back to real speed"},
        {"NeoST Workstation", "Ctrl+Alt+K", "\"shut down workstation\": FreeMiNT writes its disk, then turns off"},
        {"NeoST Workstation", "Ctrl+Alt+H", "typed on the Atari desktop: XaAES offers to halt the system"},
        {"Kiosk", "Ctrl+Alt+F", "enter or leave kiosk mode"},
        {"Kiosk", "Ctrl+Alt+F9", "game menu"},
        {"Kiosk", "Ctrl+Alt+F10", "adaptive zoom"},
        {"Kiosk", "F12", "keyboard and mouse help"},
        {"Paint editor", "P E L R F I", "pencil, eraser, line, rectangle, fill, colour picker (window in front)"},
        {"Paint editor", "O S T", "ellipse, select, text"},
        {"Paint editor", "Ctrl+C / Ctrl+V", "copy selection / place copy (Cmd on a Mac)"},
        {"Paint editor", "Drag and drop", "preview PNG, JPEG, BMP, Degas, NEOchrome or Spectrum 512"},
        {"Paint editor", "Ctrl+Z", "undo; Ctrl+Shift+Z redoes (Cmd on a Mac)"},
        {"Paint editor", "[ and ]", "pen size; X: filled rectangle; G: grid; + - 0: zoom"},
        {"Paint editor", "Esc", "cancel the stroke being drawn"},
        {"Files", "Ctrl+Alt+D", "next disk of the game in drive A"},
        {"Files", "Ctrl+Alt+O", "open a file and start it"},
        {"Files", "Drag and drop", "floppy: drive A; folder: drive C; hard disk: ACSI; TOS: ROM"},
    };
    const char* group = "";
    for (const Key& k : kKeys) {
        if (std::strcmp(group, k.group)) { group = k.group; theme::heading(group); }
        theme::chip(k.keys, theme::palette().accent);
        ImGui::SameLine(ImGui::GetFontSize() * 9.5f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(k.what);
        ImGui::PopTextWrapPos();
    }
    // Débogueur : la même table que la fenêtre (gui/DebuggerKeys.hpp).
    theme::heading("Debugger (window in front)");
    std::size_t n = 0;
    const neost::dbgkeys::Binding* b = neost::dbgkeys::bindings(n);
    for (std::size_t i = 0; i < n; ++i) {
        theme::chip(b[i].keys, theme::palette().accent);
        ImGui::SameLine(ImGui::GetFontSize() * 9.5f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(b[i].what);
        ImGui::PopTextWrapPos();
    }
    ImGui::TextDisabled("Right-click a line, its operand, a byte of Memory, a Watch line or a heatmap cell:");
    ImGui::TextDisabled("break on execute, read or write, or add it to Watch.");
    ImGui::TextDisabled("Start on a session: neost --load-state FILE --symbols FILE --load ADDR:FILE");
    ImGui::TextDisabled("--break ADDR|SYMBOL --stop (neost --help). Window > Layout keeps your own layouts.");
    ImGui::TextDisabled("Beam inspector: right-click the picture to run to that beam position (breakpoints stop");
    ImGui::TextDisabled("it as they stop Continue); click a write to see its instruction in the Debugger.");
    ImGui::TextDisabled("Ctrl is Cmd on a Mac too. With the Debugger in front, no key goes to the Atari:");
    ImGui::TextDisabled("click the Atari screen to type into it again.");
    ImGui::End();
}

// --- à propos -----------------------------------------------------------------
void drawAboutWindow(App& A) {
    ImGui::SetNextWindowSize(ImVec2(480, 0), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kAboutWindowTitle, &A.showAbout, ImGuiWindowFlags_NoDocking)) { ImGui::End(); return; }
    const float big = ImGui::GetStyle().FontSizeBase * 2.0f;
    ImGui::PushFont(nullptr, big);
    ImGui::TextColored(theme::palette().accent, "NeoST");
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", NEOST_VERSION);
    ImGui::TextWrapped("An Atari ST, STE, Mega STE, TT030 and Falcon030 emulator. It aims at the behaviour of the real "
                       "machines, and says what it does not know yet.");
    ImGui::Spacing();
    const std::string build = std::string("NeoST ") + NEOST_VERSION + " (commit " + neost::build::kCommit + ", " + neost::build::kDate + ")";
    theme::dimWrapped("%s", build.c_str());
    if (ImGui::SmallButton(ICON_FA_CLONE " Copy for a bug report")) ImGui::SetClipboardText(build.c_str());
    ImGui::Spacing();
    ImGui::TextUnformatted("(c) 2026 Arnaud Verhille");
    theme::dimWrapped("Free software under the GNU General Public License, version 3 or later. EmuTOS, its free TOS, is under "
                      "version 2. Atari's TOS is not supplied.");
    ImGui::TextLinkOpenURL("github.com/habib256/neost", "https://github.com/habib256/neost");
    ImGui::Separator();
    if (ImGui::Button(ICON_FA_HEART " Thank you")) showPanel(A, "thanks");
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_QUESTION " Shortcuts")) showPanel(A, "shortcuts");
    ImGui::End();
}

// --- remerciements ------------------------------------------------------------
// Un générique de fin : il monte lentement, la molette le déplace, un clic l'arrête.
void drawThanksWindow(App& A) {
    static float scroll = -1.0f, hold = 0.0f;
    static bool  paused = false;
    if (!A.showThanks) { scroll = -1.0f; return; }
    ImGui::SetNextWindowSize(ImVec2(620, 600), ImGuiCond_FirstUseEver);
    centerOnce();
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 1));
    const bool visible = ImGui::Begin(kThanksWindowTitle, &A.showThanks,
                                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
                                          | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor();
    if (!visible) { ImGui::End(); return; }

    const ImVec2 at = ImGui::GetCursorScreenPos(), area = ImGui::GetContentRegionAvail();
    const ImGuiIO& io = ImGui::GetIO();
    const float base = ImGui::GetFontSize();
    const float size[]   = {base * 1.15f, base * 1.6f, base, base};                    // Name, Title, Note, Space
    const float height[] = {base * 1.75f, base * 3.1f, base * 1.6f, base * 1.3f};
    float total = 0.0f;
    for (const CreditLine& l : kCredits) total += height[l.kind];

    ImGui::InvisibleButton("##roll", ImVec2(std::max(area.x, 1.0f), std::max(area.y, 1.0f)));
    if (ImGui::IsItemClicked()) paused = !paused;
    if (scroll < 0.0f) { scroll = area.y * 0.62f; hold = 2.5f; paused = false; }       // s'ouvre sur le titre
    if (ImGui::IsItemHovered() && io.MouseWheel != 0.0f) { scroll -= io.MouseWheel * base * 4.0f; hold = 0.0f; }
    if (hold > 0.0f) hold -= io.DeltaTime;
    else if (!paused) scroll += io.DeltaTime * base * 1.8f;
    const float lap = total + area.y;
    scroll = std::fmod(scroll + lap, lap);

    const theme::Palette& p = theme::palette();
    const ImU32 colors[] = {ImGui::GetColorU32(p.text), ImGui::GetColorU32(p.accent), ImGui::GetColorU32(p.dim), 0};
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    dl->PushClipRect(at, ImVec2(at.x + area.x, at.y + area.y), true);
    float y = at.y + area.y - scroll;
    for (const CreditLine& l : kCredits) {
        const float h = height[l.kind];
        if (l.kind != CreditLine::Space && y + h > at.y && y < at.y + area.y) {
            const float s = size[l.kind];
            const char* bar = l.kind == CreditLine::Name ? std::strchr(l.text, '|') : nullptr;
            const float rs = s * 0.84f, gap = bar ? s * 0.7f : 0.0f;
            const float nameW = font->CalcTextSizeA(s, FLT_MAX, 0.0f, l.text, bar).x;
            const float roleW = bar ? font->CalcTextSizeA(rs, FLT_MAX, 0.0f, bar + 1).x : 0.0f;
            const float x = at.x + (area.x - nameW - gap - roleW) * 0.5f;
            dl->AddText(font, s, ImVec2(x, y + (h - s) * 0.5f), colors[l.kind], l.text, bar);
            if (bar) dl->AddText(font, rs, ImVec2(x + nameW + gap, y + (h - rs) * 0.5f), colors[2], bar + 1);
        }
        y += h;
    }
    const float fade = std::min(60.0f, area.y * 0.2f);
    const ImU32 black = IM_COL32(0, 0, 0, 255), clear = IM_COL32(0, 0, 0, 0);
    dl->AddRectFilledMultiColor(at, ImVec2(at.x + area.x, at.y + fade), black, black, clear, clear);
    dl->AddRectFilledMultiColor(ImVec2(at.x, at.y + area.y - fade), ImVec2(at.x + area.x, at.y + area.y), clear, clear, black, black);
    if (paused) dl->AddText(ImVec2(at.x + 8, at.y + area.y - base - 6), colors[2], "paused - click to resume, wheel to move");
    dl->PopClipRect();
    ImGui::End();
}

// --- palette de commandes -----------------------------------------------------
namespace {
std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = char(std::tolower(static_cast<unsigned char>(c)));
    return r;
}
// Tous les mots tapés doivent figurer, dans n'importe quel ordre. Plus petit = plus proche ; -1 = absent.
int rank(const std::string& label, const std::string& group, const std::string& query) {
    const std::string l = lower(label), all = l + " " + lower(group);
    std::size_t at = 0;
    while (at < query.size()) {
        const std::size_t end = std::min(query.find(' ', at), query.size());
        if (end > at && all.find(query.substr(at, end - at)) == std::string::npos) return -1;
        at = end + 1;
    }
    if (l.rfind(query, 0) == 0) return 0;
    if (l.find(query) != std::string::npos) return 1;
    return 2;
}
}  // namespace

void drawCommandPalette(App& A, const std::vector<UiCommand>& commands) {
    static char query[96] = "";
    static int  selected = 0;
    static bool wasOpen = false;
    if (!A.showPalette) { wasOpen = false; return; }
    const bool opening = !wasOpen;
    if (opening) { query[0] = 0; selected = 0; wasOpen = true; }

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float w = std::min(ImGui::GetFontSize() * 40.0f, vp->WorkSize.x * 0.9f);
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + (vp->WorkSize.x - w) * 0.5f, vp->WorkPos.y + vp->WorkSize.y * 0.12f));
    ImGui::SetNextWindowSize(ImVec2(w, std::min(ImGui::GetFontSize() * 28.0f, vp->WorkSize.y * 0.75f)));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetStyleColorVec4(ImGuiCol_PopupBg));
    ImGui::Begin("##palette", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings
                                           | ImGuiWindowFlags_NoDocking);
    ImGui::PopStyleColor();
    if (opening) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputTextWithHint("##query", ICON_FA_SEARCH " What do you want to do?", query, sizeof query)) selected = 0;

    const std::string q = lower(query);
    std::vector<std::pair<int, const UiCommand*>> found;
    for (const UiCommand& c : commands)
        if (const int r = q.empty() ? 1 : rank(c.label, c.group, q); r >= 0) found.emplace_back(r, &c);
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    const int n = int(found.size());
    bool moved = opening;
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) { ++selected; moved = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))   { --selected; moved = true; }
    selected = n ? (selected % n + n) % n : 0;
    const UiCommand* run = nullptr;
    if (n && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) run = found[std::size_t(selected)].second;

    ImGui::BeginChild("##results", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_NoNav);
    for (int i = 0; i < n; ++i) {
        const UiCommand& c = *found[std::size_t(i)].second;
        ImGui::PushID(i);
        ImGui::BeginDisabled(!c.enabled);
        if (ImGui::Selectable("##row", i == selected)) run = &c;
        ImGui::EndDisabled();
        if (i == selected && moved) ImGui::SetScrollHereY(0.5f);
        ImGui::SameLine(ImGui::GetStyle().ItemSpacing.x);
        ImGui::TextDisabled("%s", c.group.c_str());
        ImGui::SameLine(ImGui::GetFontSize() * 7.5f);
        if (c.enabled) ImGui::TextUnformatted(c.label.c_str()); else ImGui::TextDisabled("%s", c.label.c_str());
        if (c.checked) { ImGui::SameLine(); ImGui::TextColored(theme::palette().accent, ICON_FA_CHECK_CIRCLE); }
        if (!c.keys.empty()) {
            ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(c.keys.c_str()).x);
            ImGui::TextDisabled("%s", c.keys.c_str());
        }
        ImGui::PopID();
    }
    if (!n) ImGui::TextDisabled("Nothing matches.");
    ImGui::EndChild();
    const bool lost = !opening && !ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    ImGui::End();

    if (run && run->enabled) { A.showPalette = false; run->run(); }
    else if (lost || ImGui::IsKeyPressed(ImGuiKey_Escape)) A.showPalette = false;
}
