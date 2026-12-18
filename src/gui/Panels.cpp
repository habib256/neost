// Panels — voir Panels.hpp.
#include "gui/Panels.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "imgui_internal.h"   // GImGui->SettingsDirtyTimer

#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/StateSlots.hpp"   // userFolder : layouts/ à côté de neost.cfg
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

namespace {
const Panel kPanels[] = {
    {"library", ICON_FA_COMPACT_DISC, "Disk library", "Everyday", kDiskLibraryWindowTitle,
     "Floppies, hard disks, cartridges and CD-ROMs: search, mount, eject", &App::showFloppy},
    {"config", ICON_FA_COG, "Configuration", "Everyday", ICON_FA_COG " Configuration",
     "Machine, memory, screen, sound, devices", &App::showCfg},
    {"states", ICON_FA_HISTORY, "Saved states", "Everyday", kStatesWindowTitle,
     "Ten places to freeze the machine, with a picture of each", &App::showStates},
    {"rewind", ICON_FA_HISTORY, "Rewind", "Everyday", kRewindWindowTitle,
     "Go back to any of the last seconds, chosen by its picture", &App::showRewind},
    {"codewheel", ICON_FA_KEY, "Code wheel", "Everyday", kCodeWheelWindowTitle,
     "Turn a code wheel loaded from a local file", &App::showCodeWheel},
    {"roms", ICON_FA_MICROCHIP, "ROMs", "Everyday", kRomsWindowTitle,
     "Which ROM images you have, which model each one runs, and what is missing", &App::showRoms},
    {"levels", ICON_FA_LAYER_GROUP, "Emulation levels", "Everyday", kLevelsWindowTitle,
     "What runs as a real chip and what NeoST imitates (LLE / HLE)", &App::showLevels},
    {"keyboard", ICON_FA_KEYBOARD, "Atari keyboard", "Devices", "Keyboard",
     "A clickable Atari keyboard, for the keys yours does not have", &App::showKbd},
    {"joysticks", ICON_FA_GAMEPAD, "Joysticks", "Devices", "Joystick",
     "Gamepads, ports and the keyboard joystick", &App::showJoy},
    {"printer", ICON_FA_PRINT, "Printer", "Devices", ICON_FA_PRINT " Printer",
     "Epson FX-80 on the parallel port, and its sheet", &App::showPrinter},
    {"crt", ICON_FA_DESKTOP, "Monitor look", "Devices", "CRT Effects",
     "Scanlines, mask, curvature and colour of the screen", &App::showCrt},
    {"debugger", ICON_FA_BUG, "Debugger", "Developer", ICON_FA_BUG " Debugger",
     "Disassembly, breakpoints, step by step", &App::showDbg},
    {"cpu", ICON_FA_MICROCHIP, "CPU registers", "Developer", "CPU 68000",
     "Registers and status of the processor", &App::showCpu},
    {"memory", ICON_FA_MEMORY, "Memory", "Developer", "Memory (hex)",
     "Hexadecimal view of the Atari's memory", &App::showHex},
    {"bitmap", ICON_FA_PALETTE, "Bitmap explorer", "Developer", ICON_FA_PALETTE " Bitmap explorer",
     "Finds pictures in memory, in the Atari's bit planes", &App::showBitmap},
    {"paint", ICON_FA_BRUSH, "Paint editor", "Developer", kPaintWindowTitle,
     "Draw straight into the Atari's memory, on the screen it shows", &App::showPaint},
    {"chips", ICON_FA_SERVER, "Chips", "Developer", ICON_FA_MICROCHIP " Chips",
     "Registers of the video, sound, timer and disk chips", &App::showChips},
    {"watch", ICON_FA_SEARCH, "Watch", "Developer", "Watch",
     "Values of chosen addresses, highlighted when they change; never stops the machine", &App::showWatch},
    {"beam", ICON_FA_CROSSHAIRS, "Beam inspector", "Developer", ICON_FA_CROSSHAIRS " Beam inspector",
     "The frame, the beam, and line by line the borders, palette and video writes", &App::showBeam},
    {"heatmap", ICON_FA_FIRE, "Memory heatmap", "Developer", ICON_FA_FIRE " Memory Heatmap",
     "Every byte of memory, lit when it is read, written or executed", &App::showHeat},
    {"welcome", ICON_FA_HOME, "Welcome", "Help", kWelcomeWindowTitle,
     "Start a demo, open a file, pick a model", &App::showWelcome},
    {"messages", ICON_FA_COMMENT, "Messages", "Help", kMessagesWindowTitle,
     "What NeoST said since it started", &App::showMessages},
    {"shortcuts", ICON_FA_QUESTION, "Keyboard shortcuts", "Help", kShortcutsWindowTitle,
     "Every shortcut of the emulator", &App::showShortcuts},
    {"about", ICON_FA_INFO_CIRCLE, "About NeoST", "Help", kAboutWindowTitle,
     "Version, build and licences", &App::showAbout},
    {"thanks", ICON_FA_HEART, "Thank you", "Help", kThanksWindowTitle,
     "The people and projects NeoST stands on", &App::showThanks},
};
const Layout kLayouts[] = {
    {"play",  ICON_FA_GAMEPAD, "Play",  "The screen and the disk library"},
    {"studio", ICON_FA_MUSIC,  "Music", "The screen, the MIDI page and the Atari keyboard"},
    {"debug", ICON_FA_BUG,     "Debug", "Screen, debugger, registers and memory"},
};
}  // namespace

const Panel* panels(std::size_t& count) { count = std::size(kPanels); return kPanels; }
const Panel* findPanel(const char* id) {
    for (const Panel& p : kPanels) if (!std::strcmp(p.id, id)) return &p;
    return nullptr;
}
void showPanel(App& A, const char* id) {
    if (const Panel* p = findPanel(id)) { A.*(p->open) = true; A.panelFocus = p->window; A.panelFocusTries = 3; }
}
void applyPanelFocus(App& A) {
    // La fenêtre qui vient de s'ouvrir n'existe qu'après sa première soumission : on réessaie deux trames.
    if (!A.panelFocus) return;
    ImGui::SetWindowFocus(A.panelFocus);
    if (--A.panelFocusTries <= 0) A.panelFocus = nullptr;
}

const Layout* layouts(std::size_t& count) { count = std::size(kLayouts); return kLayouts; }
namespace {
namespace lay = neost::layouts;

// La disposition de l'écran : fenêtres ouvertes et réglages d'ImGui. Prendre une copie
// n'est pas enregistrer : SaveIniSettingsToMemory remet à zéro le compte à rebours de
// l'enregistrement automatique d'imgui.ini, on le rend.
lay::Snapshot captureLayout(App& A) {
    lay::Snapshot s;
    if (ImGui::GetCurrentContext()) {
        ImGuiContext& g = *GImGui;
        const float dirty = g.SettingsDirtyTimer;
        std::size_t n = 0;
        if (const char* ini = ImGui::SaveIniSettingsToMemory(&n)) s.imguiIni.assign(ini, n);
        g.SettingsDirtyTimer = dirty;
    }
    for (const Panel& p : kPanels) if (A.*(p.open)) s.openPanels.emplace_back(p.id);
    return s;
}

// Avant une disposition choisie : celle de l'écran devient « Previous layout ». Rien à
// garder avant la première trame (NEOST_UI_OPEN au démarrage), ni en borne ou plein écran.
void rememberCurrent(App& A) {
    if (!ImGui::GetCurrentContext() || ImGui::GetFrameCount() < 2 || A.kiosk || A.fullscreen) return;
    A.layoutUndo.remember(captureLayout(A));
}
}  // namespace

void startUserLayouts(App& A) {
    if (A.layoutsStarted) return;
    A.layoutsStarted = true;
    A.layoutStore.setDirectory(userFolder(A, "layouts"));
    A.layoutNames = A.layoutStore.list();
}

const std::vector<std::string>& userLayoutNames(App& A) { startUserLayouts(A); return A.layoutNames; }

void applyUserLayout(App& A, const std::string& name) {
    startUserLayouts(A);
    lay::Snapshot s;
    if (!A.layoutStore.load(name, s)) {
        A.stateMsg = "Layout not found: " + name;
        A.stateMsgFrames = 240;
        std::fprintf(stderr, "[layout] FAILED to read '%s'\n", name.c_str());
        return;
    }
    rememberCurrent(A);
    A.layoutPending = std::move(s);
    std::fprintf(stderr, "[layout] applied '%s'\n", name.c_str());
}

bool saveUserLayout(App& A, const std::string& name, std::string& err) {
    startUserLayouts(A);
    const std::string clean = lay::cleanName(name);
    if (!A.layoutStore.save(clean, captureLayout(A), err)) {
        std::fprintf(stderr, "[layout] FAILED to save '%s': %s\n", clean.c_str(), err.c_str());
        return false;
    }
    A.layoutNames = A.layoutStore.list();
    A.stateMsg = "Layout saved: " + clean;
    A.stateMsgFrames = 180;
    std::fprintf(stderr, "[layout] saved '%s'\n", clean.c_str());
    return true;
}

void deleteUserLayout(App& A, const std::string& name) {
    startUserLayouts(A);
    const bool ok = A.layoutStore.remove(name);
    A.layoutNames = A.layoutStore.list();
    A.stateMsg = ok ? "Layout deleted: " + name : "Could not delete layout " + name;
    A.stateMsgFrames = 180;
    std::fprintf(stderr, "[layout] %s '%s'\n", ok ? "deleted" : "FAILED to delete", name.c_str());
}

void previousLayout(App& A) {
    if (!A.layoutUndo.available()) return;
    if (std::optional<lay::Snapshot> s = A.layoutUndo.swap(captureLayout(A))) A.layoutPending = std::move(*s);
    std::fprintf(stderr, "[layout] previous layout\n");
}

// Entre deux trames, avant NewFrame : aucune fenêtre n'est soumise, aucun nœud d'ancrage
// n'est en usage. Le chargement efface les nœuds, désancre les fenêtres, refait l'arbre
// depuis le texte et y rattache les fenêtres vivantes.
void applyPendingLayout(App& A) {
    if (!A.layoutPending) return;
    const lay::Snapshot s = std::move(*A.layoutPending);
    A.layoutPending.reset();
    const std::string ini = lay::dropDanglingDockIds(s.imguiIni);
    if (!ini.empty() && A.dockOn) {
        ImGui::LoadIniSettingsFromMemory(ini.data(), ini.size());
        ImGui::MarkIniSettingsDirty();
    }
    for (const Panel& p : kPanels)
        A.*(p.open) = std::find(s.openPanels.begin(), s.openPanels.end(), p.id) != s.openPanels.end();
    A.dockReset = false;
    A.dockBottomId = 0;   // l'arbre vient du texte : keepOffStScreen n'y touche pas
}

void layoutMenuItems(App& A) {
    if (ImGui::MenuItem(ICON_FA_UNDO " Previous layout", nullptr, false, A.layoutUndo.available()))
        previousLayout(A);
    theme::tooltip("Put back the layout you had before the last one chosen");
    const std::vector<std::string>& names = userLayoutNames(A);
    for (const std::string& n : names)
        if (ImGui::MenuItem((ICON_FA_COLUMNS " " + n + "##userlayout").c_str())) applyUserLayout(A, n);
    if (ImGui::MenuItem(ICON_FA_SAVE " Save layout as...")) A.layoutSaveReq = true;
    theme::tooltip("Keep the windows and their places under a name of your own");
    if (!names.empty() && ImGui::BeginMenu(ICON_FA_TIMES " Delete layout")) {
        for (const std::string& n : names)
            if (ImGui::MenuItem((n + "##deletelayout").c_str())) deleteUserLayout(A, n);
        ImGui::EndMenu();
    }
}

void drawLayoutDialogs(App& A) {
    static char name[48] = "";
    static std::string error;
    if (std::exchange(A.layoutSaveReq, false)) {
        startUserLayouts(A);
        if (!ImGui::IsPopupOpen("Save layout")) { name[0] = 0; error.clear(); }
        ImGui::OpenPopup("Save layout");
    }
    if (!ImGui::BeginPopupModal("Save layout", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextUnformatted("Name of this layout:");
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    const bool enter = ImGui::InputText("##layoutname", name, sizeof name, ImGuiInputTextFlags_EnterReturnsTrue);
    const std::vector<std::string>& names = userLayoutNames(A);
    const std::string wanted = neost::layouts::cleanName(name);
    const bool exists = std::any_of(names.begin(), names.end(), [&](const std::string& n) {
        return neost::layouts::fileNameFor(n) == neost::layouts::fileNameFor(wanted); });
    if (exists) ImGui::TextDisabled("Replaces the layout of that name.");
    if (!error.empty()) ImGui::TextColored(ImVec4(1.f, .45f, .4f, 1.f), "%s", error.c_str());
    ImGui::BeginDisabled(!neost::layouts::validName(name));
    const bool save = ImGui::Button("Save") || (enter && neost::layouts::validName(name));
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
    else if (save) {
        std::string err;
        // Le dialogue lui-même n'est pas une fenêtre de la disposition : il se ferme d'abord.
        if (saveUserLayout(A, name, err)) ImGui::CloseCurrentPopup();
        else error = err;
    }
    ImGui::EndPopup();
}

void applyLayout(App& A, const char* id) {
    rememberCurrent(A);
    const bool debug = !std::strcmp(id, "debug"), studio = !std::strcmp(id, "studio");
    A.showFloppy = !debug;
    A.showCfg    = studio;
    A.showDbg = A.showCpu = A.showHex = A.showWatch = debug;
    A.showKbd = studio;
    A.showBitmap = A.showPaint = A.showChips = A.showHeat = A.showJoy = A.showPrinter = A.showCrt = A.showBeam = false;
    A.showRoms = A.showLevels = A.showShortcuts = A.showAbout = A.showThanks = false;
    A.showRewind = A.showStates = A.showMessages = A.showWelcome = false;
    A.showCodeWheel = false;
    if (studio) { A.cfgPage = kCfgMidi; showPanel(A, "config"); A.panelFocusTries = 5; }
    A.dockLayout = id;
    A.dockReset = A.dockOn;
}
