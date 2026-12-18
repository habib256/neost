// =============================================================================
//  HeatMapHarness.cpp — le harnais --heat-at de la fenêtre « Memory Heatmap » :
//  file des commandes et GESTES INJECTÉS.
//
//  Un geste passe par le MÊME chemin qu'un geste réel, pas par un raccourci interne :
//    · pointeur, molette, caractère : les rappels du moteur GLFW d'ImGui
//      (ImGui_ImplGlfw_CursorPosCallback, _ScrollCallback, _CharCallback), qui
//      chaînent vers les rappels de NeoST quand il y en a ;
//    · bouton et touche : ce que fait le rappel du moteur (ImGui_ImplGlfw_
//      MouseButtonCallback / _KeyCallback) — rappel NeoST d'abord (onMouseButton,
//      onKey : c'est là que le ST reçoit ou non l'entrée, et que la carte prend ses
//      raccourcis), puis l'événement ImGui — À UNE DIFFÉRENCE PRÈS : les
//      modificateurs viennent des touches injectées, pas du clavier physique que le
//      moteur interroge (glfwGetKey), sinon Maj + glisser ou Ctrl+G injectés
//      perdraient leur Maj ou leur Ctrl ;
//    · un bouton de la fenêtre se trouve par son LIBELLÉ ImGui (gui/ImGuiProbe,
//      crochets « test engine ») et se clique à sa place, comme une vraie souris.
//
//  Run piloté = entrées PHYSIQUES coupées (heatHarnessInstall) : les rappels GLFW
//  que l'OS appelle (souris, molette, clavier, caractères, entrée/sortie du
//  pointeur, focus) ne mènent plus nulle part ; le moteur ne relit plus le vrai
//  curseur (pointeur « entré » une fois pour toutes) ; les lectures directes de
//  l'état hôte rendent l'état injecté (InputCallbacks host*) ; la capture de la
//  souris par le ST ne prend pas le vrai pointeur ; le presse-papiers est en
//  mémoire ; la disposition du clavier est simulée (QWERTY US par défaut, AZERTY
//  sur demande). Un mouvement de la vraie souris ou une touche pendant le run ne
//  change donc rien — la commande « noise » le vérifie en appelant les rappels
//  installés comme le ferait l'OS. NEOST_HEAT_PHYSICAL=1 laisse les rappels de
//  l'OS en place (contre-épreuve).
//
//  Les commandes s'exécutent DANS L'ORDRE : une commande due attend que le geste
//  précédent soit fini. Une étape par tour de boucle (trame du GUI), sauf les
//  étapes à délai nul, enchaînées dans le même tour. Les événements sont posés après
//  le dessin d'une trame : ImGui les lit au NewFrame suivant.
//
//  Grammaire (une commande par --heat-at N "CMD") :
//    point ADDR | at FX FY | mini FX FY | minibutton | win X Y | out
//          placer le pointeur : centre de la cellule d'ADDR, fraction de la carte,
//          fraction de la minicarte, son bouton, coordonnées de la fenêtre GLFW,
//          ou hors de la fenêtre (sur l'écran ST si une partie en est visible)
//    stmargin                    dans la fenêtre de l'écran ST, hors de l'image (marge)
//    item [FENÊTRE>]LIBELLÉ      pointeur au centre de l'élément ImGui de ce libellé
//                                (libellé visible, ou complet s'il contient « ## »)
//    tab NOM                     pointeur sur l'onglet d'ancrage de la fenêtre NOM
//    inwin NOM [FX FY]           pointeur dans la fenêtre NOM (fraction ; défaut : centre)
//    reveal PARENT/##ENFANT      molette sur la fenêtre parente jusqu'à voir l'enfant
//    wheel DY [DX]               molette, deltas fractionnaires (+DY = zoom avant ;
//                                DX = défilement horizontal), au pointeur
//    burst N DY DX K TAG         N petits deltas, K par trame (défilement inertiel de
//                                trackpad), une ligne d'état TAG.i après chaque trame
//    click [MODS+]left|right|middle, dclick
//    drag [MODS+]left|middle DX DY [N]   presser, N déplacements, relâcher
//    menu LIBELLÉ[/ENTRÉE]       entrée du menu contextuel ouvert (début du libellé ;
//                                « Parent/Entrée » pour un sous-menu)
//    key [MODS+]NOM              appui puis relâche (NOM : a-z 0-9 left right up
//                                down plus minus slash comma… home escape enter…)
//    layout qwerty|azerty|azerty-pc   disposition simulée (caractère de chaque touche)
//    type TEXTE                  caractères (saisie dans un champ)
//    dock CIBLE                  ancrer : « central » (nœud de l'écran ST) ou le nœud
//                                de la fenêtre dont le nom contient CIBLE
//    resize W H                  taille de la fenêtre flottante
//    appsize W H                 taille de la fenêtre GLFW (rétrécit les nœuds)
//    noise                       rafale d'événements « physiques » par les rappels GLFW
//                                installés (doit rester sans effet)
//    dockwatch on|off            une ligne à chaque changement d'ancrage ou de taille
//    wait N                      N tours de boucle
//    state [ÉTIQUETTE]           une ligne d'état sur stderr ([heatmap] state …)
//    tip ÉTIQUETTE               la dernière infobulle de la fenêtre et son âge
//    shot PRÉFIXE                capture de la fenêtre rendue (PRÉFIXE00000.ppm…)
//    keydown|keyup|keyrep [MODS+]NOM   appui, relâche ou répétition (GLFW_REPEAT) seuls :
//                                une touche tenue pendant que le pointeur bouge
//    gl ÉTIQUETTE                profondeur des piles de matrices GL, erreurs en attente
//    lit ÉTIQUETTE               pixels allumés de la prochaine image rendue (noir ?)
//  Un argument invalide (nombre, bouton, libellé vide…) est un échec (« script
//  FAILED »), jamais un geste par défaut ; les répétitions sont bornées (3 600 étapes).
//    + les commandes d'état de heatRunCommand (open, float, select, opts…)
//  MODS : ctrl, shift, alt, super, primary (Cmd sur macOS, Ctrl ailleurs), joints par
//  « + » (ex. shift+left, ctrl+g, primary+a).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/HeatMapWindow.hpp"
#include "gui/HeatMapWindowState.hpp"

#include <algorithm>
#include <cerrno>
#include <cfloat>
#include <cmath>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "imgui_impl_glfw.h"
#include "imgui_internal.h"

#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ImGuiProbe.hpp"
#include "gui/NetDiskNotice.hpp"
#include "gui/PaintEditor.hpp"
#include "gui/InputCallbacks.hpp"
#include "gui/StKeys.hpp"

namespace {

using Step = HeatWindow::HarnessStep;

const char* const kStateWords[] = {"open", "close", "collapse", "expand", "float", "fit", "zoom", "select", "goto",
                                   "mode", "opts", "freeze", "unfreeze", "clear", "stats", "range", "jump",
                                   "memview", "disasm", "back", "forward", "export", "watchrange", "hidpi", "hot"};
const char* const kGestureWords[] = {"point", "at", "mini", "minibutton", "win", "out", "stmargin", "item", "tab", "inwin", "reveal", "wheel",
                                     "burst", "click", "dclick", "drag", "menu", "key", "keydown", "keyup", "keyrep",
                                     "gl", "lit", "layout", "type", "dock",
                                     "resize", "appsize", "noise", "dockwatch", "wait", "state", "tip", "shot", "dump"};

// ---- Disposition simulée -------------------------------------------------------------------
// Caractère non décalé de chaque touche (jeton GLFW = position sur un clavier US), ce que
// glfwGetKeyName rendrait sous cette disposition. Lettres et chiffres absents de la table :
// identiques au QWERTY US (lettre minuscule, chiffre).
// Sources : disposition « Français » de macOS (AZERTY Mac) et « Français » de Windows
// (KBDFR, AZERTY PC), rangée par rangée — ce sont des dispositions d'hôte, pas du matériel
// Atari.
struct KeyChar { int key; const char* ch; };
const KeyChar kUs[] = {
    {GLFW_KEY_MINUS, "-"}, {GLFW_KEY_EQUAL, "="}, {GLFW_KEY_LEFT_BRACKET, "["}, {GLFW_KEY_RIGHT_BRACKET, "]"},
    {GLFW_KEY_BACKSLASH, "\\"}, {GLFW_KEY_SEMICOLON, ";"}, {GLFW_KEY_APOSTROPHE, "'"}, {GLFW_KEY_GRAVE_ACCENT, "`"},
    {GLFW_KEY_COMMA, ","}, {GLFW_KEY_PERIOD, "."}, {GLFW_KEY_SLASH, "/"}};
const KeyChar kAzertyMac[] = {
    {GLFW_KEY_Q, "a"}, {GLFW_KEY_A, "q"}, {GLFW_KEY_W, "z"}, {GLFW_KEY_Z, "w"}, {GLFW_KEY_M, ","},
    {GLFW_KEY_SEMICOLON, "m"}, {GLFW_KEY_COMMA, ";"}, {GLFW_KEY_PERIOD, ":"}, {GLFW_KEY_SLASH, "="},
    {GLFW_KEY_MINUS, ")"}, {GLFW_KEY_EQUAL, "-"}, {GLFW_KEY_LEFT_BRACKET, "^"}, {GLFW_KEY_RIGHT_BRACKET, "$"},
    {GLFW_KEY_APOSTROPHE, "\xC3\xB9"}, {GLFW_KEY_BACKSLASH, "`"}, {GLFW_KEY_GRAVE_ACCENT, "@"},
    {GLFW_KEY_1, "&"}, {GLFW_KEY_2, "\xC3\xA9"}, {GLFW_KEY_3, "\""}, {GLFW_KEY_4, "'"}, {GLFW_KEY_5, "("},
    {GLFW_KEY_6, "\xC2\xA7"}, {GLFW_KEY_7, "\xC3\xA8"}, {GLFW_KEY_8, "!"}, {GLFW_KEY_9, "\xC3\xA7"},
    {GLFW_KEY_0, "\xC3\xA0"}};
const KeyChar kAzertyPc[] = {
    {GLFW_KEY_Q, "a"}, {GLFW_KEY_A, "q"}, {GLFW_KEY_W, "z"}, {GLFW_KEY_Z, "w"}, {GLFW_KEY_M, ","},
    {GLFW_KEY_SEMICOLON, "m"}, {GLFW_KEY_COMMA, ";"}, {GLFW_KEY_PERIOD, ":"}, {GLFW_KEY_SLASH, "!"},
    {GLFW_KEY_MINUS, ")"}, {GLFW_KEY_EQUAL, "="}, {GLFW_KEY_LEFT_BRACKET, "^"}, {GLFW_KEY_RIGHT_BRACKET, "$"},
    {GLFW_KEY_APOSTROPHE, "\xC3\xB9"}, {GLFW_KEY_BACKSLASH, "*"}, {GLFW_KEY_GRAVE_ACCENT, "\xC2\xB2"},
    {GLFW_KEY_1, "&"}, {GLFW_KEY_2, "\xC3\xA9"}, {GLFW_KEY_3, "\""}, {GLFW_KEY_4, "'"}, {GLFW_KEY_5, "("},
    {GLFW_KEY_6, "-"}, {GLFW_KEY_7, "\xC3\xA8"}, {GLFW_KEY_8, "_"}, {GLFW_KEY_9, "\xC3\xA7"},
    {GLFW_KEY_0, "\xC3\xA0"}};

const KeyChar* g_layout = nullptr;
std::size_t g_layoutN = 0;
std::string g_layoutName = "qwerty";

const char* simulatedKeyName(int key, int) {
    for (std::size_t i = 0; i < g_layoutN; ++i)
        if (g_layout[i].key == key) return g_layout[i].ch;
    for (const KeyChar& k : kUs)
        if (k.key == key) return k.ch;
    static char one[2] = {0, 0};
    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z) { one[0] = char('a' + (key - GLFW_KEY_A)); return one; }
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) { one[0] = char('0' + (key - GLFW_KEY_0)); return one; }
    return nullptr;                                     // espace, non imprimables : positionnel
}

bool setLayout(const std::string& name) {
    if (name == "qwerty") { g_layout = nullptr; g_layoutN = 0; }
    else if (name == "azerty") { g_layout = kAzertyMac; g_layoutN = sizeof kAzertyMac / sizeof kAzertyMac[0]; }
    else if (name == "azerty-pc") { g_layout = kAzertyPc; g_layoutN = sizeof kAzertyPc / sizeof kAzertyPc[0]; }
    else return false;
    g_layoutName = name;
    return true;
}

// ---- Touches -------------------------------------------------------------------------------
struct KeyName { const char* name; int glfw; ImGuiKey imgui; };
const KeyName kKeys[] = {
    {"left", GLFW_KEY_LEFT, ImGuiKey_LeftArrow},   {"right", GLFW_KEY_RIGHT, ImGuiKey_RightArrow},
    {"up", GLFW_KEY_UP, ImGuiKey_UpArrow},         {"down", GLFW_KEY_DOWN, ImGuiKey_DownArrow},
    {"plus", GLFW_KEY_EQUAL, ImGuiKey_Equal},      {"equal", GLFW_KEY_EQUAL, ImGuiKey_Equal},
    {"minus", GLFW_KEY_MINUS, ImGuiKey_Minus},     {"kpplus", GLFW_KEY_KP_ADD, ImGuiKey_KeypadAdd},
    {"kpminus", GLFW_KEY_KP_SUBTRACT, ImGuiKey_KeypadSubtract},
    {"slash", GLFW_KEY_SLASH, ImGuiKey_Slash},     {"comma", GLFW_KEY_COMMA, ImGuiKey_Comma},
    {"period", GLFW_KEY_PERIOD, ImGuiKey_Period},  {"semicolon", GLFW_KEY_SEMICOLON, ImGuiKey_Semicolon},
    {"apostrophe", GLFW_KEY_APOSTROPHE, ImGuiKey_Apostrophe},
    {"lbracket", GLFW_KEY_LEFT_BRACKET, ImGuiKey_LeftBracket},
    {"rbracket", GLFW_KEY_RIGHT_BRACKET, ImGuiKey_RightBracket},
    {"backslash", GLFW_KEY_BACKSLASH, ImGuiKey_Backslash}, {"grave", GLFW_KEY_GRAVE_ACCENT, ImGuiKey_GraveAccent},
    {"home", GLFW_KEY_HOME, ImGuiKey_Home},        {"escape", GLFW_KEY_ESCAPE, ImGuiKey_Escape},
    {"esc", GLFW_KEY_ESCAPE, ImGuiKey_Escape},     {"enter", GLFW_KEY_ENTER, ImGuiKey_Enter},
    {"kpenter", GLFW_KEY_KP_ENTER, ImGuiKey_KeypadEnter},
    {"space", GLFW_KEY_SPACE, ImGuiKey_Space},     {"backspace", GLFW_KEY_BACKSPACE, ImGuiKey_Backspace},
    {"tab", GLFW_KEY_TAB, ImGuiKey_Tab},
};
bool keyByName(const std::string& n, int& glfw, ImGuiKey& imgui) {
    if (n.size() == 1 && n[0] >= 'a' && n[0] <= 'z') {
        glfw = GLFW_KEY_A + (n[0] - 'a');
        imgui = ImGuiKey(ImGuiKey_A + (n[0] - 'a'));
        return true;
    }
    if (n.size() == 1 && n[0] >= '0' && n[0] <= '9') {
        glfw = GLFW_KEY_0 + (n[0] - '0');
        imgui = ImGuiKey(ImGuiKey_0 + (n[0] - '0'));
        return true;
    }
    for (int i = 0; i < 10; ++i) {
        if (n == "f" + std::to_string(i + 1)) {
            glfw = GLFW_KEY_F1 + i;
            imgui = ImGuiKey(ImGuiKey_F1 + i);
            return true;
        }
    }
    for (const KeyName& k : kKeys)
        if (n == k.name) { glfw = k.glfw; imgui = k.imgui; return true; }
    return false;
}

// « shift+ctrl+left » → modificateurs GLFW et le dernier mot.
int parseMods(const std::string& spec, std::string& rest) {
    int mods = 0;
    std::string s = spec;
    for (;;) {
        const std::size_t p = s.find('+');
        if (p == std::string::npos || p + 1 >= s.size()) break;
        const std::string m = s.substr(0, p);
        if (m == "ctrl") mods |= GLFW_MOD_CONTROL;
        else if (m == "shift") mods |= GLFW_MOD_SHIFT;
        else if (m == "alt") mods |= GLFW_MOD_ALT;
        else if (m == "super") mods |= GLFW_MOD_SUPER;
        // Modificateur des raccourcis d'édition (tout sélectionner…) : Cmd sur macOS
        // (ImGui io.ConfigMacOSXBehaviors), Ctrl ailleurs.
        else if (m == "primary") mods |= ImGui::GetIO().ConfigMacOSXBehaviors ? GLFW_MOD_SUPER : GLFW_MOD_CONTROL;
        else break;
        s = s.substr(p + 1);
    }
    rest = s;
    return mods;
}

// ---- Entrées physiques coupées ----------------------------------------------------------------
void dropCursorPos(GLFWwindow*, double, double) {}
void dropCursorEnter(GLFWwindow*, int) {}
void dropMouseButton(GLFWwindow*, int, int, int) {}
void dropScroll(GLFWwindow*, double, double) {}
void dropKey(GLFWwindow*, int, int, int, int) {}
void dropChar(GLFWwindow*, unsigned int) {}
void dropFocus(GLFWwindow*, int) {}

std::string g_clipboard;
const char* clipGet(ImGuiContext*) { return g_clipboard.c_str(); }
void clipSet(ImGuiContext*, const char* t) { g_clipboard = t ? t : ""; }

// ---- Injection ------------------------------------------------------------------------------
void postMods(int mods) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl, (mods & GLFW_MOD_CONTROL) != 0);
    io.AddKeyEvent(ImGuiMod_Shift, (mods & GLFW_MOD_SHIFT) != 0);
    io.AddKeyEvent(ImGuiMod_Alt, (mods & GLFW_MOD_ALT) != 0);
    io.AddKeyEvent(ImGuiMod_Super, (mods & GLFW_MOD_SUPER) != 0);
}

void injPos(App& A, HeatWindow& S, float x, float y) {
    if (!S.injEntered) {
        // Pointeur « entré » : le moteur ne lit plus la position du vrai curseur à
        // chaque trame (ImGui_ImplGlfw_UpdateMouseData), seulement nos événements.
        ImGui_ImplGlfw_CursorEnterCallback(A.window, 1);
        S.injEntered = true;
    }
    S.injX = x;
    S.injY = y;
    A.harnessCursorX = double(x);
    A.harnessCursorY = double(y);
    ImGui_ImplGlfw_CursorPosCallback(A.window, double(x), double(y));
}

void injButton(App& A, HeatWindow& S, int button, bool down) {
    if (down) A.harnessButtons |= 1 << button;
    else A.harnessButtons &= ~(1 << button);
    onMouseButton(A.window, button, down ? GLFW_PRESS : GLFW_RELEASE, S.injMods);
    postMods(S.injMods);
    ImGui::GetIO().AddMouseButtonEvent(button, down);
}

void injKey(App& A, HeatWindow& S, int key, ImGuiKey ikey, bool down) {
    onKey(A.window, key, glfwGetKeyScancode(key), down ? GLFW_PRESS : GLFW_RELEASE, S.injMods);
    postMods(S.injMods);
    ImGui::GetIO().AddKeyEvent(ikey, down);
}

// Touches physiques des modificateurs : appuyées (ou relâchées) une à une, comme au clavier.
void injModKeys(App& A, HeatWindow& S, int mods, bool down) {
    static const struct { int mod, key; ImGuiKey ikey; } kModKeys[] = {
        {GLFW_MOD_CONTROL, GLFW_KEY_LEFT_CONTROL, ImGuiKey_LeftCtrl},
        {GLFW_MOD_SHIFT, GLFW_KEY_LEFT_SHIFT, ImGuiKey_LeftShift},
        {GLFW_MOD_ALT, GLFW_KEY_LEFT_ALT, ImGuiKey_LeftAlt},
        {GLFW_MOD_SUPER, GLFW_KEY_LEFT_SUPER, ImGuiKey_LeftSuper}};
    for (const auto& m : kModKeys) {
        if (!(mods & m.mod)) continue;
        if (down) S.injMods |= m.mod; else S.injMods &= ~m.mod;
        injKey(A, S, m.key, m.ikey, down);
    }
}

// -1 : nom inconnu (« click bogus » devenait un clic gauche).
int buttonByName(const std::string& n) {
    if (n == "left") return GLFW_MOUSE_BUTTON_LEFT;
    if (n == "right") return GLFW_MOUSE_BUTTON_RIGHT;
    if (n == "middle") return GLFW_MOUSE_BUTTON_MIDDLE;
    return -1;
}

// Entier strict dans [lo, hi] (atoi lisait n'importe quoi, et un N démesuré empilait
// autant d'étapes).
bool intArg(const std::string& t, long lo, long hi, long& out) {
    if (t.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const long v = std::strtol(t.c_str(), &end, 10);
    if (errno || !end || *end != '\0' || v < lo || v > hi) return false;
    out = v;
    return true;
}
// Bornes des répétitions d'un geste : de quoi tenir une minute de trames, pas plus.
constexpr long kMaxSteps = 3600;

// « Bruit » physique : ce que l'OS ferait arriver par les rappels GLFW INSTALLÉS (lus
// en les reposant aussitôt). Run piloté : ils ne mènent nulle part, rien ne bouge.
void physicalNoise(App& A) {
    GLFWwindow* w = A.window;
    int ww = 0, wh = 0;
    glfwGetWindowSize(w, &ww, &wh);
    const double cx = ww * 0.5, cy = wh * 0.5;
    const GLFWcursorenterfun enter = glfwSetCursorEnterCallback(w, nullptr);
    glfwSetCursorEnterCallback(w, enter);
    const GLFWcursorposfun pos = glfwSetCursorPosCallback(w, nullptr);
    glfwSetCursorPosCallback(w, pos);
    const GLFWmousebuttonfun btn = glfwSetMouseButtonCallback(w, nullptr);
    glfwSetMouseButtonCallback(w, btn);
    const GLFWscrollfun scroll = glfwSetScrollCallback(w, nullptr);
    glfwSetScrollCallback(w, scroll);
    const GLFWkeyfun key = glfwSetKeyCallback(w, nullptr);
    glfwSetKeyCallback(w, key);
    const GLFWcharfun chr = glfwSetCharCallback(w, nullptr);
    glfwSetCharCallback(w, chr);
    const GLFWwindowfocusfun focus = glfwSetWindowFocusCallback(w, nullptr);
    glfwSetWindowFocusCallback(w, focus);
    if (enter) { enter(w, 0); enter(w, 1); }
    if (pos) { pos(w, 3.0, 3.0); pos(w, cx, cy); }
    if (btn) { btn(w, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0); btn(w, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0); }
    if (btn) { btn(w, GLFW_MOUSE_BUTTON_MIDDLE, GLFW_PRESS, 0); btn(w, GLFW_MOUSE_BUTTON_MIDDLE, GLFW_RELEASE, 0); }
    if (scroll) { scroll(w, 0.0, 3.0); scroll(w, 2.0, 0.0); }
    const int sc = glfwGetKeyScancode(GLFW_KEY_A);
    if (key) { key(w, GLFW_KEY_A, sc, GLFW_PRESS, 0); key(w, GLFW_KEY_A, sc, GLFW_RELEASE, 0); }
    if (key) { key(w, GLFW_KEY_C, glfwGetKeyScancode(GLFW_KEY_C), GLFW_PRESS, 0); }
    if (key) { key(w, GLFW_KEY_C, glfwGetKeyScancode(GLFW_KEY_C), GLFW_RELEASE, 0); }
    if (chr) chr(w, 'x');
    if (focus) { focus(w, 0); focus(w, 1); }
    std::fprintf(stderr, "[heatmap] noise: %s\n",
                 enter == dropCursorEnter && pos == dropCursorPos && btn == dropMouseButton ? "dropped (physical input cut)"
                                                                                           : "delivered (physical input live)");
}

// ---- Positions ------------------------------------------------------------------------------
bool cellPoint(const HeatWindow& S, uint32_t addr, float& x, float& y) {
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    const hv::CellRef c = hv::locateAddress(S.layout, mem, addr);
    double cx = 0, cy = 0;
    if (!c.valid() || !hv::cellOrigin(S.layout, c.region, c.cell, cx, cy)) return false;
    const double sx = S.t.toScreenX(cx + 0.5), sy = S.t.toScreenY(cy + 0.5);
    if (sx < 0 || sx >= S.viewW || sy < 0 || sy >= S.viewH) return false;
    x = S.origin.x + float(sx);
    y = S.origin.y + float(sy);
    return true;
}

// Un point de la fenêtre GLFW hors de la fenêtre de la carte : l'écran ST s'il est
// dessiné ailleurs, sinon un coin de l'écran libre.
bool outsidePoint(const App& A, const HeatWindow& S, float& x, float& y) {
    auto outside = [&](float px, float py) {
        return px < S.winMin.x || px >= S.winMax.x || py < S.winMin.y || py >= S.winMax.y;
    };
    if (A.stRectValid) {
        // L'écran ST : son centre, sinon le milieu de la bande que la carte ne couvre pas.
        const float cx = (A.stRectX0 + A.stRectX1) * 0.5f, cy = (A.stRectY0 + A.stRectY1) * 0.5f;
        const float cand[][2] = {{cx, cy},
                                 {(std::max(A.stRectX0, S.winMax.x) + A.stRectX1) * 0.5f, cy},
                                 {(A.stRectX0 + std::min(A.stRectX1, S.winMin.x)) * 0.5f, cy},
                                 {cx, (std::max(A.stRectY0, S.winMax.y) + A.stRectY1) * 0.5f}};
        for (const auto& c : cand)
            if (c[0] > A.stRectX0 + 2 && c[0] < A.stRectX1 - 2 && c[1] > A.stRectY0 + 2 && c[1] < A.stRectY1 - 2
                && outside(c[0], c[1])) {
                x = c[0];
                y = c[1];
                return true;
            }
    }
    const ImVec2 d = ImGui::GetIO().DisplaySize;
    const float cand[][2] = {{d.x - 8, d.y * 0.5f}, {8, d.y * 0.5f}, {d.x * 0.5f, d.y - 8}, {d.x - 8, d.y - 30}};
    for (const auto& c : cand)
        if (outside(c[0], c[1])) { x = c[0]; y = c[1]; return true; }
    return false;
}

// Fenêtre ImGui dont le nom contient `part` (la plus récemment active d'abord).
ImGuiWindow* windowNamed(const std::string& part) {
    ImGuiContext& g = *ImGui::GetCurrentContext();
    for (int i = g.Windows.Size - 1; i >= 0; --i) {
        ImGuiWindow* w = g.Windows[i];
        // Une fenêtre enfant s'appelle « Parent/enfant » ; une fenêtre ANCRÉE porte aussi le
        // drapeau ChildWindow, d'où le test par le nom.
        if (w && std::strstr(w->Name, part.c_str()) && !std::strchr(w->Name, '/')) return w;
    }
    return nullptr;
}

// Le débogueur est-il ancré dans le nœud central, en onglet par-dessus l'écran ST ?
int dbgCentral(const App& A) {
    ImGuiWindow* w = windowNamed("Debugger");
    ImGuiDockNode* c = A.dockId ? ImGui::DockBuilderGetCentralNode(A.dockId) : nullptr;
    return w && c && w->DockId == c->ID ? 1 : 0;
}

std::string hexOr(bool ok, uint32_t v, int digits) {
    if (!ok) return "-";
    char b[16];
    std::snprintf(b, sizeof b, "$%0*X", digits, v);
    return b;
}

// Barre d'outils : paires d'éléments qui se recouvrent, et éléments qui débordent à droite.
void toolbarFaults(const HeatWindow& S, int& over, int& clip) {
    over = clip = 0;
    for (std::size_t i = 0; i < S.tbRects.size(); ++i) {
        const ImVec4& a = S.tbRects[i];
        if (a.z > S.tbRight + 0.5f) ++clip;
        for (std::size_t j = i + 1; j < S.tbRects.size(); ++j) {
            const ImVec4& b = S.tbRects[j];
            if (a.x < b.z - 0.5f && b.x < a.z - 0.5f && a.y < b.w - 0.5f && b.y < a.w - 0.5f) ++over;
        }
    }
}

// Options en une chaîne sans espace : C cumul, S types, F fondu, W mots par ligne,
// puis un chiffre par bascule (TT-RAM ROM Cart/IO régions symboles vidéo bas plein
// trace lueur inspecteur minicarte).
std::string optCode(const hv::Options& o) {
    char b[96];
    std::snprintf(b, sizeof b, "C%dS%uF%dW%d:%d%d%d%d%d%d%d%d%d%d%d%d", o.cumulative ? 1 : 0, unsigned(o.show),
                  o.fadeFrames, o.rowCells, o.showTtRam, o.showRom, o.showCartIo, o.regions, o.symbols, o.video,
                  o.bottomUp, o.fill, o.trail, o.glow, o.inspector, o.minimap);
    return b;
}

void logState(App& A, HeatWindow& S, const std::string& tag) {
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    const int d = mem.addressDigits;
    ImGuiIO& io = ImGui::GetIO();
    auto cellText = [&](const hv::CellRef& c) {
        return hexOr(c.valid(), c.valid() ? hv::cellAddress(mem, c.region, c.cell) : 0, d);
    };
    const double mx = double(io.MousePos.x - S.origin.x), my = double(io.MousePos.y - S.origin.y);
    const HeatMap* live = S.session.map();
    const uint32_t acia = live && live->detail() ? live->count(HeatMap::Read, hv::Region::Io, 0x7C02) : 0;
    // Presse-papiers : seulement s'il porte une adresse (« Copy address ») — le reste
    // appartient à l'utilisateur et n'a rien à faire dans un journal.
    const char* clipRaw = ImGui::GetClipboardText();
    std::string clip = "other";
    if (clipRaw && clipRaw[0] == '$' && std::strlen(clipRaw) <= 12 && !std::strchr(clipRaw, ' ')) clip = clipRaw;
    std::string range = "-";
    if (S.range.valid)
        range = cellText(hv::relocateCell(S.layout, hv::CellRef{0, S.range.region, S.range.lo})) + "-"
              + hexOr(true, hv::cellAddress(mem, S.range.region, S.range.hi) + HeatMap::kCellMask, d);
    int tbOver = 0, tbClip = 0;
    toolbarFaults(S, tbOver, tbClip);
    const double ccx = S.t.toCanvasX(S.viewW * 0.5), ccy = S.t.toCanvasY(S.viewH * 0.5);
    int wr = 0, wwk = 0, bpCond = 0;
    // Liste unique du débogueur : le type de chaque entrée, dans l'ordre (x r w b a).
    std::string blKinds;
    if (A.machine) A.breaks.reconcile(A.machine->cpu);
    for (const auto& e : A.breaks.entries()) blKinds += "xrwba"[int(e.kind)];
    if (blKinds.empty()) blKinds = "-";
    if (A.machine) {
        for (int i = 0; i < A.machine->cpu.breakpointCount(); ++i) {
            uint32_t a = 0;
            Cpu68k::BreakCondition c{};
            if (A.machine->cpu.breakpointByIndex(i, a) && A.machine->cpu.breakpointCondition(a, c)) ++bpCond;
        }
        wr = A.machine->cpu.watchRangeCount();
        uint32_t lo = 0, hi = 0;
        uint8_t k = 0;
        if (wr && A.machine->cpu.watchRangeByIndex(0, lo, hi, k)) wwk = k;
    }
    std::fprintf(stderr,
                 "[heatmap] state %s: ui=%d frame=%ld zoom=%.4f sx=%.4f sy=%.4f pan=%.3f,%.3f fit=%d sel=%s hover=%s "
                 "ptr=%.1f,%.1f under=%.3f,%.3f centre=%.3f,%.3f range=%s nav=%zu/%d mini=%d corner=%d minimap=%d "
                 "insp=%d epoch=%llu frozen=%d pages=%zu maphover=%d wantkbd=%d stkeys=%ld stsc=$%02X acia=%u "
                 "hex=$%06X mark=$%06X/%u dbg=%s view=$%06X bp=%d bpcond=%d wp=%d wr=%d wrkind=%d captured=%d shown=%d "
                 "clip=%s docked=%d node=%08X wpos=%.0f,%.0f wsize=%.0fx%.0f viewsz=%.0fx%.0f attached=%d drawn=%d "
                 "tbover=%d tbclip=%d layout=%s opt=%s dbgcentral=%d popup=%d hottab=%d stwin=%d tiles=%zu shelves=%d "
                 "bl=%zu blkind=%s watch=%zu watchwin=%d\n",
                 tag.c_str(), int(ImGui::GetStyle().FontScaleMain * 100.0f + 0.5f), A.emuFrame, S.t.zoom, S.t.sx, S.t.sy, S.t.panX, S.t.panY, S.atFit ? 1 : 0,
                 cellText(S.sel).c_str(), cellText(S.hover).c_str(), mx, my, S.t.toCanvasX(mx), S.t.toCanvasY(my),
                 ccx, ccy, range.c_str(), S.nav.backSize(), S.nav.canForward() ? 1 : 0, S.mini.shown ? 1 : 0,
                 S.mini.corner, S.opt.minimap ? 1 : 0, S.opt.inspector ? 1 : 0,
                 static_cast<unsigned long long>(live ? live->epoch() : 0), S.frozen ? 1 : 0,
                 live ? live->allocatedPages() : std::size_t(0), A.heatKeys.mapHovered ? 1 : 0,
                 io.WantCaptureKeyboard ? 1 : 0, A.stKeyMakes, unsigned(A.stLastScancode), acia, A.hexBase,
                 A.hexMarkLen ? A.hexMark : 0u, A.hexMarkLen, A.dbgFollowPc ? "pc" : "addr", A.dbgViewAddr,
                 A.machine ? A.machine->cpu.breakpointCount() : 0, bpCond, A.machine ? A.machine->cpu.watchpointCount() : 0,
                 wr, wwk, A.mouseCaptured ? 1 : 0, A.showHeat ? 1 : 0, clip.c_str(), S.dock.docked ? 1 : 0,
                 S.dock.node, S.dock.x, S.dock.y, S.dock.w, S.dock.h, S.viewW, S.viewH,
                 S.session.attached() ? 1 : 0, S.drawnFrame == ImGui::GetFrameCount() ? 1 : 0, tbOver, tbClip,
                 g_layoutName.c_str(), optCode(S.opt).c_str(), dbgCentral(A), S.popupOpen ? 1 : 0, S.hotTab,
                 A.stWindowHovered ? 1 : 0, S.layout.columns.size(), S.layout.shelves, A.breaks.entries().size(),
                 blKinds.c_str(), A.watches.items().size(), A.showWatch ? 1 : 0);
    if (A.showPaint) paintLogState(A, tag);   // éditeur de dessin ouvert : sa ligne aussi
    netDiskLogState(tag);                     // « This disk needs the network card »
    if (A.machine) {                           // débogueur : registres et octets de la vue mémoire
        Cpu68k& cpu = A.machine->cpu;
        char mem[3 * 8 + 1] = "";
        for (uint32_t i = 0; i < 8; ++i) {
            uint8_t b = 0;
            const bool ok = A.machine->bus.peekMapped8(A.hexBase + i, b);
            std::snprintf(mem + 3 * i, 4, ok ? "%02X " : "-- ", b);
        }
        std::string views;                     // vues supplémentaires ouvertes : m2@ADDR:EXPR d2@ADDR:EXPR
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < App::kExtraViews; ++i)
                if (k ? A.dasmViewOpen(i) : A.memViewOpen(i)) {
                    const App::ExtraView& v = k ? A.dasmViews[std::size_t(i)] : A.memViews[std::size_t(i)];
                    char b[96];
                    std::snprintf(b, sizeof b, "%s%c%d@%X:%s", views.empty() ? "" : ",", k ? 'd' : 'm', i + 2, v.addr,
                                  v.follow[0] ? v.follow : "-");
                    views += b;
                }
        std::fprintf(stderr, "[heatmap] dbgstate %s: paused=%d pc=$%08X d0=$%08X a0=$%08X a7=$%08X sr=$%04X usp=$%08X "
                             "views=%s mem=%s\n",
                     tag.c_str(), A.dbgPaused ? 1 : 0, cpu.pc(), cpu.reg(0), cpu.reg(8), cpu.reg(15), cpu.sr(),
                     cpu.usp(), views.empty() ? "-" : views.c_str(), mem);
    }
}

// ---- Expansion d'une commande en étapes -------------------------------------------------------
void push(HeatWindow& S, int delay, std::function<void()> act) { S.script.push_back(Step{delay, std::move(act)}); }

// Entrée « Parent/Entrée » du menu contextuel : chaque morceau est un DÉBUT de libellé.
bool menuMatch(const std::string& label, const std::string& arg) {
    const std::size_t a = arg.find('/'), l = label.find('/');
    if (a == std::string::npos) return l == std::string::npos && label.compare(0, arg.size(), arg) == 0;
    if (l == std::string::npos) return false;
    const std::string ap = arg.substr(0, a), lp = label.substr(0, l), ae = arg.substr(a + 1), le = label.substr(l + 1);
    return lp.compare(0, ap.size(), ap) == 0 && le.compare(0, ae.size(), ae) == 0;
}

void expand(App& A, HeatWindow& S, const std::string& cmd) {
    const std::string word = cmd.substr(0, cmd.find(' '));
    const std::string arg = cmd.size() > word.size() ? cmd.substr(word.size() + 1) : std::string();
    auto note = [cmd]() { std::fprintf(stderr, "[heatmap] script: %s\n", cmd.c_str()); };
    auto fail = [](const std::string& why) { std::fprintf(stderr, "[heatmap] script FAILED: %s\n", why.c_str()); };
    for (const char* w : kStateWords)
        if (word == w) {
            push(S, 0, [&A, &S, cmd]() { heatRunCommand(A, S, cmd); });
            return;
        }
    App* pa = &A;
    HeatWindow* ps = &S;
    if (word == "point") {
        push(S, 0, [=]() {
            note();
            uint32_t addr = 0;
            float x = 0, y = 0;
            if (!hv::parseHexAddress(arg, addr) || !cellPoint(*ps, addr, x, y)) return fail("cell not on screen: " + arg);
            injPos(*pa, *ps, x, y);
        });
    } else if (word == "at" || word == "mini" || word == "win") {
        push(S, 0, [=]() {
            note();
            float fx = 0, fy = 0;
            if (std::sscanf(arg.c_str(), "%f %f", &fx, &fy) != 2) return fail("expects two numbers: " + cmd);
            if (word == "win") return injPos(*pa, *ps, fx, fy);
            if (word == "at")
                return injPos(*pa, *ps, ps->origin.x + fx * float(ps->viewW), ps->origin.y + fy * float(ps->viewH));
            if (!ps->mini.shown) return fail("no minimap shown");
            injPos(*pa, *ps, ps->origin.x + float(ps->mini.x0 + fx * (ps->mini.x1 - ps->mini.x0)),
                   ps->origin.y + float(ps->mini.y0 + fy * (ps->mini.y1 - ps->mini.y0)));
        });
    } else if (word == "minibutton") {
        push(S, 0, [=]() {
            note();
            if (!ps->miniBtnShown) return fail("no minimap button");
            injPos(*pa, *ps, (ps->miniBtnMin.x + ps->miniBtnMax.x) * 0.5f, (ps->miniBtnMin.y + ps->miniBtnMax.y) * 0.5f);
        });
    } else if (word == "out") {
        push(S, 0, [=]() {
            note();
            float x = 0, y = 0;
            if (!outsidePoint(*pa, *ps, x, y)) return fail("no point outside the heatmap window");
            injPos(*pa, *ps, x, y);
        });
    } else if (word == "item") {
        push(S, 0, [=]() {
            note();
            if (arg.empty()) return fail("item expects a label");
            const imguiprobe::Item* it = imguiprobe::find(arg, "Memory Heatmap");
            if (!it) return fail("no visible ImGui item labelled '" + arg + "'");
            const ImVec2 c((it->min.x + it->max.x) * 0.5f, (it->min.y + it->max.y) * 0.5f);
            // Une vraie souris cliquerait la fenêtre du DESSUS : l'élément doit l'être.
            ImGuiWindow* top = nullptr;
            ImGuiWindow* under = nullptr;
            ImGui::FindHoveredWindowEx(c, false, &top, &under);
            if (top && !std::strstr(it->window.c_str(), top->RootWindow->Name)
                && !std::strstr(top->Name, it->window.c_str()))
                return fail("item '" + arg + "' is covered by window '" + std::string(top->Name) + "'");
            injPos(*pa, *ps, c.x, c.y);
        });
    } else if (word == "stmargin") {
        // Pointeur dans la fenêtre « Atari ST Screen » HORS de l'image : la bande entre le
        // haut du contenu (ligne d'aide comprise) et l'image, sinon celle du dessous.
        push(S, 0, [=]() {
            note();
            ImGuiWindow* w = windowNamed("Atari ST Screen");
            if (!w || !w->Active || !pa->stRectValid) return fail("no visible ST screen window");
            const float top = w->Pos.y + w->TitleBarHeight, bottom = w->Pos.y + w->Size.y;
            float y = -1;
            if (pa->stRectY0 - top > 6.0f) y = (top + pa->stRectY0) * 0.5f;
            else if (bottom - pa->stRectY1 > 6.0f) y = (pa->stRectY1 + bottom) * 0.5f;
            if (y < 0) return fail("the ST image fills its window: no margin");
            // Abscisse : dans la fenêtre, hors de la carte flottante.
            const float x0 = std::max(w->Pos.x + 4.0f, ps->winMax.x + 4.0f), x1 = w->Pos.x + w->Size.x - 4.0f;
            if (x1 <= x0) return fail("the ST screen window is covered by the heatmap");
            injPos(*pa, *ps, (x0 + x1) * 0.5f, y);
        });
    } else if (word == "dump") {
        push(S, 0, [=]() {
            if (arg.rfind("windows", 0) == 0) {
                ImGuiContext& g = *ImGui::GetCurrentContext();
                std::fprintf(stderr, "[heatmap] st image %d: %.0f,%.0f-%.0f,%.0f hovered=%d\n", pa->stRectValid ? 1 : 0,
                             pa->stRectX0, pa->stRectY0, pa->stRectX1, pa->stRectY1, pa->desktopPointer.hovered ? 1 : 0);
                for (ImGuiWindow* w : g.Windows)
                    std::fprintf(stderr, "[heatmap] window '%s' active=%d dock=%08X docked=%d pos=%.0f,%.0f size=%.0fx%.0f\n",
                                 w->Name, w->Active ? 1 : 0, w->DockId, w->DockIsActive ? 1 : 0, w->Pos.x, w->Pos.y,
                                 w->Size.x, w->Size.y);
                return;
            }
            const std::string f = arg.size() > 6 ? arg.substr(6) : std::string();
            for (const imguiprobe::Item& it : imguiprobe::items())
                if (f.empty() || it.label.find(f) != std::string::npos || it.window.find(f) != std::string::npos)
                    std::fprintf(stderr, "[heatmap] item '%s' in '%s' vis=%d at %.0f,%.0f-%.0f,%.0f\n", it.label.c_str(),
                                 it.window.c_str(), it.visible ? 1 : 0, it.min.x, it.min.y, it.max.x, it.max.y);
        });
    } else if (word == "inwin") {
        // inwin NOM [FX FY] : fraction de la fenêtre (défaut : son centre).
        std::string name = arg;
        float fx = 0.5f, fy = 0.5f;
        {
            const std::size_t b = arg.rfind(' ');
            const std::size_t a = b == std::string::npos ? b : arg.rfind(' ', b - 1);
            float x = 0, y = 0;
            if (a != std::string::npos && std::sscanf(arg.c_str() + a + 1, "%f %f", &x, &y) == 2) {
                name = arg.substr(0, a);
                fx = x;
                fy = y;
            }
        }
        push(S, 0, [=]() {
            note();
            ImGuiWindow* w = windowNamed(name);
            if (!w || !w->Active) return fail("no visible window '" + name + "'");
            injPos(*pa, *ps, w->Pos.x + w->Size.x * fx, w->Pos.y + w->Size.y * fy);
        });
    } else if (word == "reveal") {
        // reveal PARENT/##ENFANT : fait défiler la fenêtre parente À LA MOLETTE, un cran par
        // trame (pointeur sur elle), jusqu'à ce que la fenêtre enfant soit entièrement
        // visible — ce que ferait l'utilisateur pour atteindre une liste hors de vue.
        auto done = std::make_shared<bool>(false);
        push(S, 0, note);
        for (int i = 0; i < 60; ++i)
            push(S, 1, [=]() {
                if (*done) return;
                ImGuiContext& g = *ImGui::GetCurrentContext();
                ImGuiWindow* w = nullptr;
                for (ImGuiWindow* c : g.Windows)
                    if (c && std::strstr(c->Name, arg.c_str())) w = c;
                if (!w || !w->ParentWindow) { *done = true; return fail("no child window '" + arg + "'"); }
                ImGuiWindow* p = w->ParentWindow;
                const ImRect clip = p->InnerClipRect;
                if (w->Pos.y >= clip.Min.y && w->Pos.y + w->Size.y <= clip.Max.y) { *done = true; return; }
                injPos(*pa, *ps, p->Pos.x + p->Size.x * 0.5f, std::max(clip.Min.y + 4.0f, p->Pos.y + 30.0f));
                ImGui_ImplGlfw_ScrollCallback(pa->window, 0.0, w->Pos.y + w->Size.y > clip.Max.y ? -1.0 : 1.0);
            });
        push(S, 1, [=]() { if (!*done) fail("could not scroll '" + arg + "' into view"); });
    } else if (word == "tab") {
        push(S, 0, [=]() {
            note();
            ImGuiWindow* w = windowNamed(arg);
            if (!w || !w->DockNode || !w->DC.DockTabItemRect.GetWidth()) return fail("no docked tab for window '" + arg + "'");
            const ImRect& r = w->DC.DockTabItemRect;
            injPos(*pa, *ps, (r.Min.x + r.Max.x) * 0.5f, (r.Min.y + r.Max.y) * 0.5f);
        });
    } else if (word == "wheel") {
        double dy = 0, dx = 0;
        char extra = 0;
        const int got = std::sscanf(arg.c_str(), "%lf %lf %c", &dy, &dx, &extra);
        if ((got != 1 && got != 2) || !std::isfinite(dy) || !std::isfinite(dx)) {
            push(S, 0, [=]() { fail("wheel expects DY [DX]: " + cmd); });
            return;
        }
        push(S, 0, [=]() { note(); ImGui_ImplGlfw_ScrollCallback(pa->window, dx, dy); });
    } else if (word == "burst") {
        int n = 0, k = 1;
        double dy = 0, dx = 0;
        char tag[64] = "B";
        if (std::sscanf(arg.c_str(), "%d %lf %lf %d %63s", &n, &dy, &dx, &k, tag) < 4 || n <= 0 || k <= 0
            || n > kMaxSteps * 16 || k > n || !std::isfinite(dy) || !std::isfinite(dx)) {
            push(S, 0, [=]() { fail("burst expects N DY DX PERFRAME [TAG] (N <= 57600, PERFRAME <= N)"); });
            return;
        }
        const std::string t = tag;
        const int steps = (n + k - 1) / k;
        push(S, 0, note);
        for (int s = 0; s <= steps; ++s)
            push(S, s ? 1 : 0, [=]() {
                if (s) logState(*pa, *ps, t + "." + std::to_string(s - 1));
                if (s == steps) return;
                for (int e = s * k; e < std::min(n, (s + 1) * k); ++e) ImGui_ImplGlfw_ScrollCallback(pa->window, dx, dy);
            });
    } else if (word == "click" || word == "dclick") {
        std::string rest;
        const int mods = parseMods(arg.empty() ? std::string("left") : arg, rest);
        const int b = buttonByName(rest);
        if (b < 0) {
            push(S, 0, [=]() { fail("unknown mouse button: " + cmd); });
            return;
        }
        push(S, 0, [=]() { note(); injModKeys(*pa, *ps, mods, true); });
        const int clicks = word == "dclick" ? 2 : 1;
        for (int i = 0; i < clicks; ++i) {
            push(S, 1, [=]() { injButton(*pa, *ps, b, true); });
            push(S, 1, [=]() { injButton(*pa, *ps, b, false); });
        }
        push(S, 1, [=]() { injModKeys(*pa, *ps, mods, false); });
    } else if (word == "drag") {
        std::string spec, rest;
        float dx = 0, dy = 0;
        int n = 8;
        char buf[64] = "";
        if (std::sscanf(arg.c_str(), "%63s %f %f %d", buf, &dx, &dy, &n) < 3 || n < 1 || n > kMaxSteps
            || !std::isfinite(dx) || !std::isfinite(dy)) {
            push(S, 0, [=]() { fail("drag expects BUTTON DX DY [N] (1 <= N <= 3600)"); });
            return;
        }
        spec = buf;
        const int mods = parseMods(spec, rest);
        const int b = buttonByName(rest);
        if (b < 0) {
            push(S, 0, [=]() { fail("unknown mouse button: " + cmd); });
            return;
        }
        auto origin = std::make_shared<ImVec2>();
        push(S, 0, [=]() { note(); *origin = ImVec2(ps->injX, ps->injY); injModKeys(*pa, *ps, mods, true); });
        push(S, 1, [=]() { injButton(*pa, *ps, b, true); });
        for (int i = 1; i <= n; ++i)
            push(S, 1, [=]() { injPos(*pa, *ps, origin->x + dx * float(i) / float(n), origin->y + dy * float(i) / float(n)); });
        push(S, 1, [=]() { injButton(*pa, *ps, b, false); });
        push(S, 1, [=]() { injModKeys(*pa, *ps, mods, false); });
    } else if (word == "menu") {
        // Le menu s'ouvre une trame après le clic et se dimensionne la suivante :
        // le rectangle de l'entrée est lu quand il est stable.
        auto found = std::make_shared<bool>(false);
        push(S, 3, [=]() {
            note();
            for (const auto& [label, r] : ps->menuRects)
                if (menuMatch(label, arg)) {
                    *found = true;
                    injPos(*pa, *ps, (r.x + r.z) * 0.5f, (r.y + r.w) * 0.5f);
                    return;
                }
            fail("no context menu entry starting with '" + arg + "'");
        });
        push(S, 1, [=]() { if (*found) injButton(*pa, *ps, GLFW_MOUSE_BUTTON_LEFT, true); });
        push(S, 1, [=]() { if (*found) injButton(*pa, *ps, GLFW_MOUSE_BUTTON_LEFT, false); });
    } else if (word == "key") {
        std::string rest;
        const int mods = parseMods(arg, rest);
        int key = 0;
        ImGuiKey ikey = ImGuiKey_None;
        if (!keyByName(rest, key, ikey)) {
            push(S, 0, [=]() { fail("unknown key: " + arg); });
            return;
        }
        push(S, 0, [=]() { note(); injModKeys(*pa, *ps, mods, true); });
        push(S, 1, [=]() { injKey(*pa, *ps, key, ikey, true); });
        push(S, 1, [=]() { injKey(*pa, *ps, key, ikey, false); });
        push(S, 1, [=]() { injModKeys(*pa, *ps, mods, false); });
    } else if (word == "keydown" || word == "keyup" || word == "keyrep") {
        // Une touche TENUE : appui, répétitions (GLFW_REPEAT, comme l'OS en envoie) et
        // relâche séparés, pour suivre à qui appartient une touche quand le pointeur
        // entre dans la carte ou en sort (heatMapClaimsKey). Modificateurs : ceux de
        // la touche seule, pas de touches de modificateur injectées.
        std::string rest;
        const int mods = parseMods(arg, rest);
        int key = 0;
        ImGuiKey ikey = ImGuiKey_None;
        if (!keyByName(rest, key, ikey)) {
            push(S, 0, [=]() { fail("unknown key: " + arg); });
            return;
        }
        const int act = word == "keydown" ? GLFW_PRESS : word == "keyup" ? GLFW_RELEASE : GLFW_REPEAT;
        push(S, 0, [=]() {
            note();
            const int saved = ps->injMods;
            ps->injMods = mods;
            onKey(pa->window, key, glfwGetKeyScancode(key), act, mods);
            postMods(mods);
            if (act != GLFW_REPEAT) ImGui::GetIO().AddKeyEvent(ikey, act == GLFW_PRESS);
            ps->injMods = saved;
        });
    } else if (word == "gl") {
        // Profondeur des piles de matrices et erreurs GL en attente (garde du rappel de
        // lueur : rien ne doit rester empilé d'une trame à l'autre).
        push(S, 0, [=]() {
            GLint pd = -1, md = -1;
            glGetIntegerv(GL_PROJECTION_STACK_DEPTH, &pd);
            glGetIntegerv(GL_MODELVIEW_STACK_DEPTH, &md);
            GLenum e, first = GL_NO_ERROR;
            int n = 0;
            while ((e = glGetError()) != GL_NO_ERROR && n < 64) { if (!n) first = e; ++n; }
            std::fprintf(stderr, "[heatmap] gl %s: projdepth=%d mvdepth=%d glerrors=%d first=0x%X\n",
                         arg.empty() ? "-" : arg.c_str(), pd, md, n, unsigned(first));
        });
    } else if (word == "lit") {
        // Pixels allumés du dernier rendu (tampon arrière, avant présentation) : une
        // image noire en plein écran ou en borne se voit ici.
        push(S, 0, [=]() { pa->litProbeTag = arg.empty() ? std::string("-") : arg; });
    } else if (word == "layout") {
        push(S, 0, [=]() { note(); if (!setLayout(arg)) fail("unknown layout: " + arg); });
    } else if (word == "type") {
        push(S, 0, note);
        for (unsigned char ch : arg) push(S, 1, [=]() { ImGui_ImplGlfw_CharCallback(pa->window, ch); });
    } else if (word == "dock") {
        push(S, 0, [=]() {
            note();
            ImGuiID id = 0;
            if (arg == "central") {
                if (ImGuiDockNode* n = ImGui::DockBuilderGetCentralNode(pa->dockId)) id = n->ID;
            } else if (ImGuiWindow* w = windowNamed(arg)) {
                id = w->DockId;
                if (!id) return fail("window '" + std::string(w->Name) + "' is not docked");
            }
            if (!id) return fail("no dock node for '" + arg + "'");
            ps->pend.dockTo = id;
        });
    } else if (word == "resize" || word == "appsize") {
        float w = 0, h = 0;
        char extra = 0;
        if (std::sscanf(arg.c_str(), "%f %f %c", &w, &h, &extra) != 2 || !std::isfinite(w) || !std::isfinite(h)
            || w > 16384 || h > 16384) w = h = 0;
        push(S, 0, [=]() {
            note();
            if (w <= 0 || h <= 0) return fail("expects W H: " + cmd);
            if (word == "appsize") { glfwSetWindowSize(pa->window, int(w), int(h)); return; }
            ps->pend.resize = true;
            ps->pend.rw = w;
            ps->pend.rh = h;
        });
    } else if (word == "noise") {
        push(S, 0, [=]() { note(); physicalNoise(*pa); });
    } else if (word == "dockwatch") {
        if (arg != "on" && arg != "off") {
            push(S, 0, [=]() { fail("dockwatch expects on or off"); });
            return;
        }
        push(S, 0, [=]() { note(); ps->dockWatch = arg != "off"; ps->dockLogged = HeatDockState{}; });
    } else if (word == "wait") {
        long n = 0;
        if (!intArg(arg, 0, kMaxSteps, n)) {
            push(S, 0, [=]() { fail("wait expects 0..3600: " + cmd); });
            return;
        }
        push(S, int(n), []() {});
    } else if (word == "state") {
        push(S, 0, [=]() { logState(*pa, *ps, arg.empty() ? std::string("-") : arg); });
    } else if (word == "tip") {
        push(S, 0, [=]() {
            int frame = -1;
            std::string t = heatLastTip(frame);
            for (char& c : t) if (c == '\n') c = '|';
            std::fprintf(stderr, "[heatmap] tip %s: age=%d text=%s\n", arg.c_str(),
                         frame < 0 ? -1 : ImGui::GetFrameCount() - frame, t.c_str());
        });
    } else if (word == "shot") {
        push(S, 0, [=]() {
            note();
            if (arg.empty()) return fail("shot expects a file prefix");
            // Même capture que --shot-window, à cette trame : la fenêtre rendue.
            pa->shotWinPrefix = arg;
            pa->shotWinFrom = 0;
            pa->shotWinMax = pa->shotWinDone + 1;
        });
    }
}

}  // namespace

bool heatMapScriptCommandValid(const char* cmd) {
    const std::string c = cmd ? cmd : "";
    const std::string w = c.substr(0, c.find(' '));
    for (const char* k : kStateWords)
        if (w == k) return true;
    for (const char* k : kGestureWords)
        if (w == k) return true;
    return false;
}

void heatHarnessInstall(App& A) {
    A.heatHarness = true;
    GLFWwindow* w = A.window;
    const char* live = std::getenv("NEOST_HEAT_PHYSICAL");
    if (!(live && *live == '1')) {
        glfwSetCursorPosCallback(w, dropCursorPos);
        glfwSetCursorEnterCallback(w, dropCursorEnter);
        glfwSetMouseButtonCallback(w, dropMouseButton);
        glfwSetScrollCallback(w, dropScroll);
        glfwSetKeyCallback(w, dropKey);
        glfwSetCharCallback(w, dropChar);
        glfwSetWindowFocusCallback(w, dropFocus);
    }
    ImGuiPlatformIO& pio = ImGui::GetPlatformIO();
    pio.Platform_GetClipboardTextFn = clipGet;
    pio.Platform_SetClipboardTextFn = clipSet;
    neost::stkeys::setKeyNameHook(simulatedKeyName);
    imguiprobe::install();
    std::fprintf(stderr, "[heatmap] harness: physical input %s, clipboard in memory, layout qwerty\n",
                 live && *live == '1' ? "LIVE (NEOST_HEAT_PHYSICAL=1)" : "cut");
}

void heatHarnessFrame(App& A, HeatWindow& S) {
    if (!S.injEntered && A.heatHarness) {
        // Dès la première trame : pointeur « entré » et hors de tout, le moteur ne relit
        // plus jamais le vrai curseur.
        ImGui_ImplGlfw_CursorEnterCallback(A.window, 1);
        ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        S.injEntered = true;
    }
    if (S.dockWatch && A.showHeat && !(S.dock == S.dockLogged)) {
        std::fprintf(stderr, "[heatmap] dock frame=%ld imgui=%d docked=%d node=%08X pos=%.0f,%.0f size=%.0fx%.0f\n",
                     A.emuFrame, ImGui::GetFrameCount(), S.dock.docked ? 1 : 0, S.dock.node, S.dock.x, S.dock.y,
                     S.dock.w, S.dock.h);
        S.dockLogged = S.dock;
    }
    while (S.scriptNext < A.heatAt.size() && A.heatAt[S.scriptNext].first <= A.emuFrame)
        expand(A, S, A.heatAt[S.scriptNext++].second);
    // Les étapes dues : délai épuisé ; celles à délai nul s'enchaînent dans le tour.
    while (!S.script.empty()) {
        Step& s = S.script.front();
        if (s.delay > 0) { --s.delay; break; }
        std::function<void()> act = std::move(s.act);
        S.script.pop_front();
        if (act) act();
    }
}
