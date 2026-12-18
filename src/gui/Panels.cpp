// Panels — voir Panels.hpp.
#include "gui/Panels.hpp"

#include <cstring>
#include <iterator>

#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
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
void applyLayout(App& A, const char* id) {
    const bool debug = !std::strcmp(id, "debug"), studio = !std::strcmp(id, "studio");
    A.showFloppy = !debug;
    A.showCfg    = studio;
    A.showDbg = A.showCpu = A.showHex = A.showWatch = debug;
    A.showKbd = studio;
    A.showBitmap = A.showPaint = A.showChips = A.showHeat = A.showJoy = A.showPrinter = A.showCrt = false;
    A.showRoms = A.showLevels = A.showShortcuts = A.showAbout = A.showThanks = false;
    A.showRewind = A.showStates = A.showMessages = A.showWelcome = false;
    A.showCodeWheel = false;
    if (studio) { A.cfgPage = kCfgMidi; showPanel(A, "config"); A.panelFocusTries = 5; }
    A.dockLayout = id;
    A.dockReset = A.dockOn;
}
