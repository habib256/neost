// =============================================================================
//  InputMap.cpp — Les entrées du cœur libretro (cf. InputMap.hpp).
//
//  Une seule table d'actions (kActions) sert les vingt-quatre options de boutons,
//  les profils par jeu et les descripteurs : ajouter une touche, c'est ajouter une
//  ligne. Les défauts reproduisent le comportement d'avant ces options : B tire,
//  A pousse le manche vers le haut (saut), Y et Start tapent Espace, X Return,
//  Select Esc, L et R F1 et F2, L2 et R2 sont les boutons de la souris, R3 change
//  de disquette — sur la manette du joueur 1 ; celle du joueur 2 tire et saute.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/InputMap.hpp"
#include "util/Log.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <iterator>
#include <optional>
#include <string_view>
#include <sstream>

#include "io/StJoyBits.hpp"
#include "io/StePads.hpp"
#include "libretro/Osk.hpp"

namespace lrinput {
namespace {

// --- Table des boutons liables ------------------------------------------------------
struct ButtonDef {
    unsigned id;          // RETRO_DEVICE_ID_JOYPAD_*
    const char* key;      // suffixe de l'option et nom dans les profils
    const char* en;
    const char* fr;
};
constexpr ButtonDef kButtons[kBindButtons] = {
    {RETRO_DEVICE_ID_JOYPAD_B, "b", "B button", "Bouton B"},
    {RETRO_DEVICE_ID_JOYPAD_A, "a", "A button", "Bouton A"},
    {RETRO_DEVICE_ID_JOYPAD_Y, "y", "Y button", "Bouton Y"},
    {RETRO_DEVICE_ID_JOYPAD_X, "x", "X button", "Bouton X"},
    {RETRO_DEVICE_ID_JOYPAD_L, "l", "L button", "Bouton L"},
    {RETRO_DEVICE_ID_JOYPAD_R, "r", "R button", "Bouton R"},
    {RETRO_DEVICE_ID_JOYPAD_L2, "l2", "L2 button", "Bouton L2"},
    {RETRO_DEVICE_ID_JOYPAD_R2, "r2", "R2 button", "Bouton R2"},
    {RETRO_DEVICE_ID_JOYPAD_L3, "l3", "L3 (left stick click)", "L3 (clic du stick gauche)"},
    {RETRO_DEVICE_ID_JOYPAD_R3, "r3", "R3 (right stick click)", "R3 (clic du stick droit)"},
    {RETRO_DEVICE_ID_JOYPAD_SELECT, "select", "Select", "Select"},
    {RETRO_DEVICE_ID_JOYPAD_START, "start", "Start", "Start"},
};
enum BtnIdx { kB, kA, kY, kX, kL, kR, kL2, kR2, kL3, kR3, kSelect, kStart };

// --- Table des actions -----------------------------------------------------------
// Valeur d'option, libellés, action. Les touches sont des scancodes ST : la position
// sur le clavier, pas la lettre gravée (un TOS français lit « Q » sur la touche A).
struct ActionDef {
    const char* value;
    const char* en;
    const char* fr;
    Act act;
    uint32_t arg;
};
using J = StePads;
const ActionDef kActions[] = {
    {"auto", "Automatic", "Automatique", Act::Auto, 0},
    {"none", "Nothing", "Rien", Act::None, 0},
    {"fire", "Fire", "Tir", Act::Fire, 0},
    {"autofire", "Autofire", "Tir automatique", Act::AutoFire, 0},
    {"up", "Joystick up (jump)", "Manche vers le haut (saut)", Act::Up, 0},
    {"down", "Joystick down", "Manche vers le bas", Act::Down, 0},
    {"left", "Joystick left", "Manche à gauche", Act::Left, 0},
    {"right", "Joystick right", "Manche à droite", Act::Right, 0},
    {"mouse_l", "Mouse left button", "Bouton gauche de la souris", Act::MouseL, 0},
    {"mouse_r", "Mouse right button", "Bouton droit de la souris", Act::MouseR, 0},
    {"mouse_slow", "Mouse precision (hold)", "Souris de précision (tenir)", Act::MouseSlow, 0},
    {"mouse_fast", "Mouse fast (hold)", "Souris rapide (tenir)", Act::MouseFast, 0},
    {"osk", "Virtual keyboard", "Clavier virtuel", Act::Osk, 0},
    {"osk_one_shot", "Virtual keyboard (one key)", "Clavier virtuel (une touche)", Act::OskOneShot, 0},
    {"help", "Help screen", "Écran d'aide", Act::Help, 0},
    {"next_disk", "Next disk", "Disquette suivante", Act::NextDisk, 0},
    {"prev_disk", "Previous disk", "Disquette précédente", Act::PrevDisk, 0},
    {"swap_disk_drives", "Select drive A/B", "Sélectionner le lecteur A/B", Act::SwapDiskDrives, 0},
    {"swap_ports", "Swap joystick ports", "Échanger les ports joystick", Act::SwapPorts, 0},
    {"reset_warm", "Warm reset", "Reset à chaud", Act::WarmReset, 0},
    {"reset_cold", "Cold boot", "Démarrage à froid", Act::ColdReset, 0},
    {"turbo", "Fast forward (hold)", "Avance rapide (tenir)", Act::Turbo, 0},
    {"key_space", "Space", "Espace", Act::Key, 0x39},
    {"key_return", "Return", "Retour", Act::Key, 0x1C},
    {"key_esc", "Esc", "Échap", Act::Key, 0x01},
    {"key_backspace", "Backspace", "Retour arrière", Act::Key, 0x0E},
    {"key_tab", "Tab", "Tabulation", Act::Key, 0x0F},
    {"key_delete", "Delete", "Delete", Act::Key, 0x53},
    {"key_insert", "Insert", "Insert", Act::Key, 0x52},
    {"key_home", "Clr/Home", "Clr/Home", Act::Key, 0x47},
    {"key_help", "Help", "Help", Act::Key, 0x62},
    {"key_undo", "Undo", "Undo", Act::Key, 0x61},
    {"key_f1", "F1", "F1", Act::Key, 0x3B},
    {"key_f2", "F2", "F2", Act::Key, 0x3C},
    {"key_f3", "F3", "F3", Act::Key, 0x3D},
    {"key_f4", "F4", "F4", Act::Key, 0x3E},
    {"key_f5", "F5", "F5", Act::Key, 0x3F},
    {"key_f6", "F6", "F6", Act::Key, 0x40},
    {"key_f7", "F7", "F7", Act::Key, 0x41},
    {"key_f8", "F8", "F8", Act::Key, 0x42},
    {"key_f9", "F9", "F9", Act::Key, 0x43},
    {"key_f10", "F10", "F10", Act::Key, 0x44},
    {"key_up", "Cursor up", "Flèche haut", Act::Key, 0x48},
    {"key_down", "Cursor down", "Flèche bas", Act::Key, 0x50},
    {"key_left", "Cursor left", "Flèche gauche", Act::Key, 0x4B},
    {"key_right", "Cursor right", "Flèche droite", Act::Key, 0x4D},
    {"key_1", "1", "1", Act::Key, 0x02}, {"key_2", "2", "2", Act::Key, 0x03},
    {"key_3", "3", "3", Act::Key, 0x04}, {"key_4", "4", "4", Act::Key, 0x05},
    {"key_5", "5", "5", Act::Key, 0x06}, {"key_6", "6", "6", Act::Key, 0x07},
    {"key_7", "7", "7", Act::Key, 0x08}, {"key_8", "8", "8", Act::Key, 0x09},
    {"key_9", "9", "9", Act::Key, 0x0A}, {"key_0", "0", "0", Act::Key, 0x0B},
    {"key_a", "A", "A", Act::Key, 0x1E}, {"key_b", "B", "B", Act::Key, 0x30},
    {"key_c", "C", "C", Act::Key, 0x2E}, {"key_d", "D", "D", Act::Key, 0x20},
    {"key_e", "E", "E", Act::Key, 0x12}, {"key_f", "F", "F", Act::Key, 0x21},
    {"key_g", "G", "G", Act::Key, 0x22}, {"key_h", "H", "H", Act::Key, 0x23},
    {"key_i", "I", "I", Act::Key, 0x17}, {"key_j", "J", "J", Act::Key, 0x24},
    {"key_k", "K", "K", Act::Key, 0x25}, {"key_l", "L", "L", Act::Key, 0x26},
    {"key_m", "M", "M", Act::Key, 0x32}, {"key_n", "N", "N", Act::Key, 0x31},
    {"key_o", "O", "O", Act::Key, 0x18}, {"key_p", "P", "P", Act::Key, 0x19},
    {"key_q", "Q", "Q", Act::Key, 0x10}, {"key_r", "R", "R", Act::Key, 0x13},
    {"key_s", "S", "S", Act::Key, 0x1F}, {"key_t", "T", "T", Act::Key, 0x14},
    {"key_u", "U", "U", Act::Key, 0x16}, {"key_v", "V", "V", Act::Key, 0x2F},
    {"key_w", "W", "W", Act::Key, 0x11}, {"key_x", "X", "X", Act::Key, 0x2D},
    {"key_y", "Y", "Y", Act::Key, 0x15}, {"key_z", "Z", "Z", Act::Key, 0x2C},
    {"key_lshift", "Left Shift", "Maj gauche", Act::Key, 0x2A},
    {"key_rshift", "Right Shift", "Maj droite", Act::Key, 0x36},
    {"key_control", "Control", "Control", Act::Key, 0x1D},
    {"key_alternate", "Alternate", "Alternate", Act::Key, 0x38},
    {"key_capslock", "Caps Lock", "Verr. maj.", Act::Key, 0x3A},
    {"key_kp_enter", "Keypad Enter", "Enter du pavé", Act::Key, 0x72},
    {"key_kp_plus", "Keypad +", "+ du pavé", Act::Key, 0x4E},
    {"key_kp_minus", "Keypad -", "- du pavé", Act::Key, 0x4A},
    // Manette complète du STE (Jagpad). A est le tir (« fire »).
    {"jag_b", "Jagpad B", "Jagpad B", Act::Jag, J::JAG_B},
    {"jag_c", "Jagpad C", "Jagpad C", Act::Jag, J::JAG_C},
    {"jag_option", "Jagpad Option", "Jagpad Option", Act::Jag, J::JAG_OPTION},
    {"jag_pause", "Jagpad Pause", "Jagpad Pause", Act::Jag, J::JAG_PAUSE},
    {"jag_1", "Jagpad 1", "Jagpad 1", Act::Jag, J::JAG_1}, {"jag_2", "Jagpad 2", "Jagpad 2", Act::Jag, J::JAG_2},
    {"jag_3", "Jagpad 3", "Jagpad 3", Act::Jag, J::JAG_3}, {"jag_4", "Jagpad 4", "Jagpad 4", Act::Jag, J::JAG_4},
    {"jag_5", "Jagpad 5", "Jagpad 5", Act::Jag, J::JAG_5}, {"jag_6", "Jagpad 6", "Jagpad 6", Act::Jag, J::JAG_6},
    {"jag_7", "Jagpad 7", "Jagpad 7", Act::Jag, J::JAG_7}, {"jag_8", "Jagpad 8", "Jagpad 8", Act::Jag, J::JAG_8},
    {"jag_9", "Jagpad 9", "Jagpad 9", Act::Jag, J::JAG_9}, {"jag_0", "Jagpad 0", "Jagpad 0", Act::Jag, J::JAG_0},
    {"jag_star", "Jagpad *", "Jagpad *", Act::Jag, J::JAG_STAR},
    {"jag_hash", "Jagpad #", "Jagpad #", Act::Jag, J::JAG_HASH},
};
constexpr std::size_t kActionCount = sizeof(kActions) / sizeof(kActions[0]);
static_assert(kActionCount + 1 < RETRO_NUM_CORE_OPTION_VALUES_MAX, "too many actions for one option");

const ActionDef* findAction(const std::string& value) {
    for (const auto& a : kActions)
        if (value == a.value) return &a;
    return nullptr;
}
const ActionDef* findAction(const Bind& b) {
    for (const auto& a : kActions)
        if (a.act == b.act && a.arg == b.arg) return &a;
    return nullptr;
}
Bind bindOf(Act act, uint32_t arg = 0) { return Bind{act, arg}; }
Bind keyBind(uint8_t sc) { return Bind{Act::Key, sc}; }

// --- Configuration (options, profil, périphériques) ---------------------------------
enum class Route : uint8_t { Auto, None, Joystick, Mouse, Cursor, Wasd, Keypad, Paddle };
enum DirectionSource { Dpad, LeftStick, RightStick, DirectionSourceCount };
constexpr const char* kDirectionNames[] = {"dpad", "left_stick", "right_stick"};
struct RouteDef { Route route; const char* value; const char* en; const char* fr; };
constexpr RouteDef kRoutes[] = {
    {Route::Auto, "auto", "Automatic", "Automatique"},
    {Route::None, "none", "Disabled", "Désactivé"},
    {Route::Joystick, "joystick", "Joystick", "Joystick"},
    {Route::Mouse, "mouse", "Mouse", "Souris"},
    {Route::Cursor, "cursor", "Cursor keys", "Touches fléchées"},
    {Route::Wasd, "wasd", "WASD", "Positions WASD"},
    {Route::Keypad, "keypad", "Numeric keypad", "Pavé numérique"},
};
// Ordre du masque stjoy : haut, bas, gauche, droite.
constexpr uint8_t kDirectionKeys[] = {0x48, 0x50, 0x4B, 0x4D, 0x11, 0x1F, 0x1E, 0x20, 0x68, 0x6E, 0x6A, 0x6C};

const RouteDef* findRoute(const std::string& value) {
    for (const auto& route : kRoutes)
        if (value == route.value) return &route;
    return nullptr;
}

struct Options {
    Bind binds[kBindPorts][kBindButtons];     // Auto = non réglé
    Route routes[kPorts][DirectionSourceCount]{};
    enum class Ports { Auto, Normal, Swapped } ports = Ports::Auto;
    int autofirePeriod = 4;                   // trames par cycle (appuyé puis relâché)
    bool leftStick = true;
    double deadzone = 0.15;
    double mouseDeadzone = 0.15;
    bool mouseRadial = false;
    int accel = 2;                            // exposant de la courbe stick → souris
    bool profiles = true;
    bool mouseStick = true;
};
Options g_opt;

struct Profile {
    std::string title;
    std::vector<std::string> names;           // motifs normalisés (« contient »)
    std::vector<uint32_t> crcs;               // CRC-32 exacts
    Options::Ports ports = Options::Ports::Auto;
    Dev device[kPorts] = {Dev::None, Dev::None, Dev::None, Dev::None};
    bool hasDevice[kPorts] = {false, false, false, false};
    Bind binds[kBindPorts][kBindButtons];
    Route routes[kPorts][DirectionSourceCount]{};
    std::string labels[kBindPorts][kBindButtons];
};
std::vector<Profile> g_profiles;
int g_profile = -1;
std::string g_profileTitle;

unsigned g_device[kPorts] = {RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD, RETRO_DEVICE_NONE, RETRO_DEVICE_NONE};

// Identifiants libretro des périphériques (SET_CONTROLLER_INFO).
constexpr unsigned kDevAuto = RETRO_DEVICE_JOYPAD;
constexpr unsigned kDevJoystick = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0);
constexpr unsigned kDevJagpad = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1);
constexpr unsigned kDevParallel = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2);
constexpr unsigned kDevMouse = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 0);
constexpr unsigned kDevPaddles = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_ANALOG, 0);

// --- État de la session, sérialisé ---------------------------------------------------
struct Runtime {
    bool swap = false;
    uint32_t prev[kPorts] = {0, 0, 0, 0};     // boutons de la trame précédente
    uint32_t autofire[kPorts] = {0, 0, 0, 0}; // trames depuis l'appui du tir automatique
    uint32_t raw0 = 0;                        // manette brute du joueur 1 (bascules, oskBindings)
    uint16_t directionKeys = 0;               // scancodes de kDirectionKeys tenus à la trame précédente
};
Runtime g_rt;
bool g_lastPortsResolved = false;            // dernière valeur posée par option/profil
bool g_turbo = false;

const Profile* activeProfile() {
    return (g_opt.profiles && g_profile >= 0) ? &g_profiles[std::size_t(g_profile)] : nullptr;
}

bool resolvedPortsSwapped() {
    if (g_opt.ports != Options::Ports::Auto) return g_opt.ports == Options::Ports::Swapped;
    const Profile* p = activeProfile();
    return p && p->ports == Options::Ports::Swapped;
}

bool validOn(unsigned port, Dev d) {
    switch (d) {
    case Dev::Joystick: case Dev::Mouse: case Dev::Jagpad: case Dev::Paddles: return port < 2;
    case Dev::Parallel: return port >= 2;
    case Dev::None: return true;
    default: return false;
    }
}

// Défaut d'un bouton selon le périphérique (cf. en-tête du fichier).
Bind defaultBind(unsigned port, unsigned btn, Dev dev) {
    if (dev == Dev::Jagpad) {
        static const Bind jag[kBindButtons] = {
            bindOf(Act::Fire), bindOf(Act::Jag, J::JAG_B), bindOf(Act::Jag, J::JAG_C), bindOf(Act::Jag, J::JAG_0),
            bindOf(Act::Jag, J::JAG_1), bindOf(Act::Jag, J::JAG_2), bindOf(Act::Jag, J::JAG_3), bindOf(Act::Jag, J::JAG_4),
            bindOf(Act::Jag, J::JAG_STAR), bindOf(Act::Jag, J::JAG_HASH), bindOf(Act::Jag, J::JAG_OPTION),
            bindOf(Act::Jag, J::JAG_PAUSE)};
        return jag[btn];
    }
    if (dev == Dev::Mouse && btn == kB) return bindOf(Act::MouseL);
    if (dev == Dev::Mouse && btn == kA) return bindOf(Act::MouseR);
    // [B] STE Developer Addendum, 25 mai 1989, p. 5 « Paddles » : les gâchettes des
    //     palettes se lisent sur les lignes gauche et droite du joystick.
    // [B] Atari STe Field Service Manual rév. A § 2.12.8.2 (et sa source, techpubs WP/STE/STE_CH2.TXT) :
    //     « bits one and two of FF9202 (JOY0 Left and Right) ». Les lignes sont nommées : on suit les
    //     noms, et non les numéros, qui donneraient bas et gauche.
    if (dev == Dev::Paddles && btn == kB) return bindOf(Act::Left);
    if (dev == Dev::Paddles && btn == kA) return bindOf(Act::Right);
    if (btn == kB) return bindOf(Act::Fire);
    if (btn == kA) return bindOf(Act::Up);
    if (port != 0) return bindOf(Act::None);
    switch (btn) {
    case kY: case kStart: return keyBind(0x39);          // Espace : « press space to start »
    case kX: return keyBind(0x1C);                       // Return
    case kSelect: return keyBind(0x01);                  // Esc
    case kL: return keyBind(0x3B);                       // F1
    case kR: return keyBind(0x3C);                       // F2
    case kL2: return bindOf(g_opt.mouseStick ? Act::MouseL : Act::None);
    case kR2: return bindOf(g_opt.mouseStick ? Act::MouseR : Act::None);
    case kL3: return bindOf(Act::Osk);
    case kR3: return bindOf(Act::NextDisk);
    default: return bindOf(Act::None);
    }
}

std::string normalizeName(const std::string& s) {
    std::string out;
    // ASCII seul, sans la locale du frontend (cf. asciiAlnum, neost_libretro.cpp) : le
    // même nom donne le même profil sur tous les hôtes d'une partie en réseau.
    for (char c : s) {
        if (c >= 'A' && c <= 'Z') out += char(c - 'A' + 'a');
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
    }
    return out;
}

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    const auto b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::optional<int> decimalOption(std::string_view value) {
    int number = 0;
    const char* end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, number);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return std::nullopt;
    return number;
}

Dev devFromName(const std::string& v, bool& ok) {
    ok = true;
    if (v == "joystick") return Dev::Joystick;
    if (v == "mouse") return Dev::Mouse;
    if (v == "jagpad") return Dev::Jagpad;
    if (v == "paddles") return Dev::Paddles;
    if (v == "parallel") return Dev::Parallel;
    if (v == "none") return Dev::None;
    ok = false;
    return Dev::None;
}

// Format (data/libretro/input_profiles.txt) : sections « [Titre] », lignes « clé = valeur »,
// « # » en tête de ligne pour un commentaire. Une ligne mal formée est ignorée, journal
// à l'appui : un profil abîmé ne doit pas empêcher le jeu de démarrer.
void parseProfiles(const std::string& text, const char* origin, std::vector<Profile>& out) {
    std::istringstream in(text);
    std::string line;
    Profile* cur = nullptr;
    int n = 0;
    while (std::getline(in, line)) {
        ++n;
        if (n == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line.front() == '[' && line.back() == ']') {
            const std::string title = trim(line.substr(1, line.size() - 2));
            if (title.empty()) {
                cur = nullptr;
                neost::log::err("[NeoST] %s:%d: ignored unnamed profile\n", origin, n);
                continue;
            }
            out.emplace_back();
            cur = &out.back();
            cur->title = title;
            continue;
        }
        const auto eq = line.find('=');
        if (!cur || eq == std::string::npos) {
            neost::log::err("[NeoST] %s:%d: ignored line\n", origin, n);
            continue;
        }
        std::string key = trim(line.substr(0, eq)), val = trim(line.substr(eq + 1));
        for (char& c : key) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        if (key == "match") {
            std::stringstream ss(val);
            std::string item;
            while (std::getline(ss, item, ','))
                if (!normalizeName(item).empty()) cur->names.push_back(normalizeName(item));
        } else if (key == "crc32") {
            std::stringstream ss(val);
            std::string item;
            while (ss >> item) {
                std::string_view digits = item;
                if (digits.substr(0, 2) == "0x" || digits.substr(0, 2) == "0X") digits.remove_prefix(2);
                uint32_t crc = 0;
                const char* end = digits.data() + digits.size();
                const auto parsed = std::from_chars(digits.data(), end, crc, 16);
                if (parsed.ec == std::errc{} && parsed.ptr == end) cur->crcs.push_back(crc);
                else neost::log::err("[NeoST] %s:%d: ignored invalid CRC-32 %s\n", origin, n, item.c_str());
            }
        } else if (key == "ports") {
            if (val == "swapped") cur->ports = Options::Ports::Swapped;
            else if (val == "normal") cur->ports = Options::Ports::Normal;
            else if (val == "auto") cur->ports = Options::Ports::Auto;
            else neost::log::err("[NeoST] %s:%d: ignored invalid ports setting %s\n", origin, n, val.c_str());
        } else if (key.size() == 7 && key.compare(0, 6, "device") == 0 && key[6] >= '1' && key[6] <= '4') {
            bool ok = false;
            const unsigned port = unsigned(key[6] - '1');
            const Dev d = devFromName(val, ok);
            if (ok && validOn(port, d)) { cur->device[port] = d; cur->hasDevice[port] = true; }
            else neost::log::err("[NeoST] %s:%d: device %s not available on player %u\n", origin, n, val.c_str(), port + 1);
        } else if (key.size() > 3 && key[0] == 'p' && key[1] >= '1' && key[1] <= '4' && key[2] == '.') {
            const unsigned port = unsigned(key[1] - '1');
            const std::string bname = key.substr(3);
            const auto* source = std::find(std::begin(kDirectionNames), std::end(kDirectionNames), bname);
            if (source != std::end(kDirectionNames)) {
                if (const auto* route = findRoute(val)) cur->routes[port][source - kDirectionNames] = route->route;
                else neost::log::err("[NeoST] %s:%d: unknown direction mapping %s\n", origin, n, val.c_str());
                continue;
            }
            unsigned btn = kBindButtons;
            for (unsigned i = 0; i < kBindButtons; ++i)
                if (bname == kButtons[i].key) btn = i;
            const auto sp = val.find_first_of(" \t");
            const std::string act = val.substr(0, sp);
            const ActionDef* a = findAction(act);
            if (port >= kBindPorts || btn == kBindButtons || !a) {
                neost::log::err("[NeoST] %s:%d: unknown binding %s = %s\n", origin, n, key.c_str(), act.c_str());
                continue;
            }
            cur->binds[port][btn] = Bind{a->act, a->arg};
            cur->labels[port][btn] = sp == std::string::npos ? std::string() : trim(val.substr(sp));
        } else if (key != "source" && key != "note") {
            neost::log::err("[NeoST] %s:%d: unknown key %s\n", origin, n, key.c_str());
        }
    }
}

// CRC-32 (polynôme réfléchi EDB88320) : celui des fiches TOSEC et No-Intro.
std::optional<uint32_t> crc32File(const std::string& path) {
    static const auto table = [] {
        std::array<uint32_t, 256> values{};
        for (uint32_t i = 0; i < values.size(); ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            values[i] = c;
        }
        return values;
    }();
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    if (!f) return std::nullopt;
    uint32_t crc = 0xFFFFFFFFu;
    char buf[65536];
    std::size_t total = 0;
    while (f) {
        f.read(buf, sizeof buf);
        const std::size_t got = std::size_t(f.gcount());
        total += got;
        if (total > (64u << 20)) return std::nullopt;            // pas une image de disquette
        for (std::size_t i = 0; i < got; ++i) crc = table[(crc ^ uint8_t(buf[i])) & 0xFF] ^ (crc >> 8);
    }
    if (!f.eof() || f.bad() || !total) return std::nullopt;
    return crc ^ 0xFFFFFFFFu;
}

std::string stemOf(const std::string& path) {
    std::size_t slash = path.find_last_of("/\\");
    std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
    const auto dot = name.rfind('.');
    if (dot != std::string::npos && dot > 0) name = name.substr(0, dot);
    return name;
}

// Les chaînes des options et des descripteurs : l'API garde les pointeurs.
std::deque<std::string> g_strings;
const char* keep(std::string s) {
    g_strings.push_back(std::move(s));
    return g_strings.back().c_str();
}

const char* actionLabel(const Bind& b) {
    const ActionDef* a = findAction(b);
    return a ? a->en : "?";
}

uint8_t dpadBits(uint32_t b) {
    uint8_t j = 0;
    if (b & (1u << RETRO_DEVICE_ID_JOYPAD_UP)) j |= stjoy::UP;
    if (b & (1u << RETRO_DEVICE_ID_JOYPAD_DOWN)) j |= stjoy::DOWN;
    if (b & (1u << RETRO_DEVICE_ID_JOYPAD_LEFT)) j |= stjoy::LEFT;
    if (b & (1u << RETRO_DEVICE_ID_JOYPAD_RIGHT)) j |= stjoy::RIGHT;
    return j;
}

Route directionRoute(unsigned port, DirectionSource source, Dev device) {
    Route route = g_opt.routes[port][source];
    if (route != Route::Auto) return route;
    if (const auto* profile = activeProfile()) route = profile->routes[port][source];
    if (route != Route::Auto) return route;
    if (source == Dpad) return device == Dev::Mouse ? Route::Mouse : Route::Joystick;
    if (source == RightStick) return port == 0 && g_opt.mouseStick ? Route::Mouse : Route::None;
    if (device == Dev::Mouse) return Route::Mouse;
    if (device == Dev::Paddles) return Route::Paddle;
    return g_opt.leftStick ? Route::Joystick : Route::None;
}

const char* directionLabel(Route route, Dev device) {
    if (route == Route::Paddle) return "Paddle";
    if (route == Route::Joystick) {
        if (device == Dev::Jagpad) return "Jagpad";
        if (device == Dev::Paddles) return "Paddles";
        if (device == Dev::Parallel) return "Adapter joystick";
    }
    for (const auto& def : kRoutes)
        if (route == def.route) return def.en;
    return "";
}

void addDirectionKeys(uint16_t held, std::array<bool, 128>& keys) {
    for (unsigned i = 0; i < std::size(kDirectionKeys); ++i)
        if (held & (1u << i)) keys[kDirectionKeys[i]] = true;
}

double mouseStickSpeed(double magnitude) {
    const double dead = g_opt.mouseDeadzone;
    if (magnitude <= dead) return 0.0;
    const double s = std::min(1.0, (magnitude - dead) / (1.0 - dead));
    return std::pow(s, double(g_opt.accel)) * 8.0;
}

void addMouseStick(double& dx, double& dy, int x, int y) {
    const double nx = double(x) / 32768.0, ny = double(y) / 32768.0;
    if (g_opt.mouseRadial) {
        const double magnitude = std::hypot(nx, ny);
        if (magnitude != 0.0) {
            const double scale = mouseStickSpeed(magnitude) / magnitude;
            dx += nx * scale;
            dy += ny * scale;
        }
    } else {
        dx += std::copysign(mouseStickSpeed(std::fabs(nx)), nx);
        dy += std::copysign(mouseStickSpeed(std::fabs(ny)), ny);
    }
}

bool padDevice(Dev d) {
    return d == Dev::Joystick || d == Dev::Mouse || d == Dev::Jagpad || d == Dev::Paddles || d == Dev::Parallel;
}

// Touches tenues par un jeu de boutons (pour les fronts : avant et après la trame).
void keysFor(const uint32_t buttons[kPorts], std::array<bool, 128>& keys) {
    keys.fill(false);
    for (unsigned p = 0; p < kPorts; ++p) {
        if (!padDevice(effectiveDevice(p)) || !buttons[p]) continue;
        for (unsigned i = 0; i < kBindButtons; ++i) {
            if (!(buttons[p] & (1u << kButtons[i].id))) continue;
            const Bind b = resolvedBind(p, i);
            if (b.act == Act::Key && b.arg < keys.size()) keys[b.arg] = true;
        }
    }
}

void put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8 * i)); }
uint32_t get32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
constexpr char kStateTag[8] = {'L', 'R', 'I', 'N', 'P', 'T', '1', '\0'};

}  // namespace

// =============================================================================
//  API
// =============================================================================

void appendOptions(std::vector<retro_core_option_v2_definition>& defs, bool fr) {
    auto T = [fr](const char* en, const char* f) { return fr ? f : en; };
    // Valeurs communes à toutes les options de bouton (une table, une liste).
    std::vector<retro_core_option_value> values;
    for (const auto& a : kActions) values.push_back({a.value, fr ? a.fr : a.en});
    auto def = [&](const char* key, const char* desc, const char* descCat, const char* info, const char* cat,
                   const std::vector<retro_core_option_value>& vals, const char* dflt) {
        retro_core_option_v2_definition d{};
        d.key = key; d.desc = desc; d.desc_categorized = descCat;
        d.info = info; d.info_categorized = nullptr; d.category_key = cat;
        std::size_t i = 0;
        for (const auto& v : vals) { if (i + 1 < RETRO_NUM_CORE_OPTION_VALUES_MAX) d.values[i++] = v; }
        d.values[i] = {nullptr, nullptr};
        d.default_value = dflt;
        defs.push_back(d);
    };
    for (unsigned p = 0; p < kBindPorts; ++p) {
        for (unsigned i = 0; i < kBindButtons; ++i) {
            const Bind dj = defaultBind(p, i, Dev::Joystick);
            const ActionDef* da = findAction(dj);
            const char* dLabel = da ? (fr ? da->fr : da->en) : "?";
            const char* key = keep("neost_p" + std::to_string(p + 1) + "_" + kButtons[i].key);
            const char* desc = keep(std::string(fr ? "Joueur " : "Player ") + std::to_string(p + 1) + (fr ? " : " : ": ") +
                                    (fr ? kButtons[i].fr : kButtons[i].en));
            const char* info = keep(fr
                ? std::string("Automatique : la liaison du profil du jeu s'il y en a un, sinon celle du "
                              "périphérique choisi dans Commandes (manette Atari : « ") + dLabel + " »)."
                : std::string("Automatic: the game profile's binding if there is one, otherwise the default "
                              "of the device chosen in Controls (Atari joystick: \"") + dLabel + "\").");
            def(key, desc, fr ? kButtons[i].fr : kButtons[i].en, info, p == 0 ? "pad1" : "pad2", values, "auto");
        }
    }
    std::vector<retro_core_option_value> routeValues;
    for (const auto& route : kRoutes) routeValues.push_back({route.value, fr ? route.fr : route.en});
    const char* directionLabels[] = {T("D-pad", "Croix"), T("Left stick", "Stick gauche"),
                                    T("Right stick", "Stick droit")};
    for (unsigned p = 0; p < kPorts; ++p) {
        const auto player = std::to_string(p + 1);
        for (unsigned source = 0; source < DirectionSourceCount; ++source) {
            const char* key = keep("neost_p" + player + "_" + kDirectionNames[source]);
            const char* desc = keep(T("Player ", "Joueur ") + player + " — " + directionLabels[source]);
            def(key, desc, nullptr, T("Automatic uses the game profile or the controller's default.",
                                        "Automatique utilise le profil du jeu ou le réglage par défaut de la manette."),
                "directions", routeValues, "auto");
        }
    }
    const char* on = T("Enabled", "Activé");
    const char* off = T("Disabled", "Désactivé");
    def("neost_ports", T("Joystick ports", "Ports joystick"), nullptr,
        T("Normal: player 1 on port 1, the games port; player 2 on port 0, the mouse port. Swapped: the reverse, "
          "for the games that read the joystick in port 0. Automatic: the game profile, otherwise normal. "
          "A button set to \"Swap joystick ports\" swaps them while playing.",
          "Normal : joueur 1 au port 1, celui des jeux ; joueur 2 au port 0, celui de la souris. Échangés : "
          "l'inverse, pour les jeux qui lisent le joystick du port 0. Automatique : le profil du jeu, sinon "
          "normal. Un bouton réglé sur « Échanger les ports joystick » les échange en cours de partie."),
        "input", {{"auto", T("Automatic", "Automatique")}, {"normal", T("Normal", "Normal")},
                  {"swapped", T("Swapped", "Échangés")}}, "auto");
    def("neost_autofire_rate", T("Autofire rate", "Cadence du tir automatique"), nullptr,
        T("Atari frames per shot for buttons set to Autofire: pressed half the time, released the other half. "
          "Counted in emulated frames, so it replays the same under run-ahead, rewind and netplay.",
          "Trames de l'Atari par tir pour les boutons réglés sur « Tir automatique » : enfoncé la moitié du "
          "temps, relâché l'autre. Compté en trames émulées : identique sous anticipation, retour arrière et netplay."),
        "input", {{"2", T("Every 2 frames", "Toutes les 2 trames")}, {"3", T("Every 3 frames", "Toutes les 3 trames")},
                  {"4", T("Every 4 frames", "Toutes les 4 trames")}, {"6", T("Every 6 frames", "Toutes les 6 trames")},
                  {"8", T("Every 8 frames", "Toutes les 8 trames")}, {"12", T("Every 12 frames", "Toutes les 12 trames")},
                  {"16", T("Every 16 frames", "Toutes les 16 trames")}}, "4");
    def("neost_left_stick", T("Left stick moves the joystick", "Le stick gauche dirige le joystick"), nullptr,
        T("The left analog stick acts as the joystick directions, past the dead zone.",
          "Le stick analogique gauche donne les directions du joystick, au-delà de la zone morte."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled");
    def("neost_deadzone", T("Analog dead zone", "Zone morte des sticks"), nullptr,
        T("How far a stick must lean before it moves the joystick. Also used for the mouse when its dead zone is linked.",
          "Inclinaison d'un stick avant qu'il ne déplace le joystick. Sert aussi à la souris quand sa zone morte est liée."),
        "input", {{"5", "5 %"}, {"10", "10 %"}, {"15", "15 %"}, {"20", "20 %"}, {"25", "25 %"}, {"30", "30 %"},
                  {"40", "40 %"}, {"50", "50 %"}}, "15");
    def("neost_mouse_deadzone", T("Mouse stick dead zone", "Zone morte du stick souris"), nullptr,
        T("Ignore stick drift without changing the Atari joystick's threshold.",
          "Ignore la dérive du stick souris sans changer le seuil du joystick Atari."),
        "input", {{"linked", T("Follow analog dead zone", "Suivre la zone morte des sticks")},
                  {"0", "0 %"}, {"1", "1 %"}, {"2", "2 %"}, {"3", "3 %"}, {"4", "4 %"},
                  {"5", "5 %"}, {"6", "6 %"}, {"7", "7 %"}, {"8", "8 %"}, {"9", "9 %"},
                  {"10", "10 %"}, {"11", "11 %"}, {"12", "12 %"}, {"13", "13 %"}, {"14", "14 %"},
                  {"15", "15 %"}, {"20", "20 %"}, {"25", "25 %"}, {"30", "30 %"},
                  {"35", "35 %"}, {"40", "40 %"}, {"45", "45 %"}, {"50", "50 %"}}, "linked");
    def("neost_mouse_stick_shape", T("Mouse stick response", "Réponse du stick souris"), nullptr,
        T("Per-axis keeps the classic response. Radial preserves the stick angle and gives diagonal "
          "movement the same maximum speed as a single axis.",
          "Par axe conserve la réponse classique. Radiale préserve l'angle du stick et donne aux "
          "diagonales la même vitesse maximale qu'à un seul axe."),
        "input", {{"axes", T("Per-axis", "Par axe")}, {"radial", T("Radial", "Radiale")}}, "axes");
    def("neost_mouse_accel", T("Stick mouse acceleration", "Accélération de la souris au stick"), nullptr,
        T("How the mouse speed grows with the stick: linear, soft (slow near the centre) or strong.",
          "Comment la vitesse de la souris croît avec le stick : linéaire, douce (lente près du centre) ou forte."),
        "input", {{"1", T("Linear", "Linéaire")}, {"2", T("Soft", "Douce")}, {"3", T("Strong", "Forte")}}, "2");
    def("neost_input_profiles", T("Game input profiles", "Profils d'entrée par jeu"), nullptr,
        T("A recognised game gets its controls without any setting: keys on buttons, joypad or 4-player "
          "adapter, swapped ports. An option set by hand always wins.",
          "Un jeu reconnu reçoit ses commandes sans réglage : touches sur les boutons, manette du STE ou "
          "adaptateur quatre joueurs, ports échangés. Une option réglée à la main l'emporte toujours."),
        "input", {{"enabled", on}, {"disabled", off}}, "enabled");
}

void readOptions(OptionGetter get, bool mouseStick) {
    g_opt.mouseStick = mouseStick;
    for (unsigned p = 0; p < kPorts; ++p) {
        const auto prefix = "neost_p" + std::to_string(p + 1) + "_";
        for (unsigned source = 0; source < DirectionSourceCount; ++source) {
            const auto* route = findRoute(get((prefix + kDirectionNames[source]).c_str(), "auto"));
            g_opt.routes[p][source] = route ? route->route : Route::Auto;
        }
    }
    for (unsigned p = 0; p < kBindPorts; ++p)
        for (unsigned i = 0; i < kBindButtons; ++i) {
            const std::string key = "neost_p" + std::to_string(p + 1) + "_" + kButtons[i].key;
            const ActionDef* a = findAction(get(key.c_str(), "auto"));
            g_opt.binds[p][i] = a ? Bind{a->act, a->arg} : Bind{};
        }
    const Options::Ports previousPorts = g_opt.ports;
    const std::string ports = get("neost_ports", "auto");
    g_opt.ports = ports == "normal" ? Options::Ports::Normal : ports == "swapped" ? Options::Ports::Swapped
                                                                                  : Options::Ports::Auto;
    g_opt.autofirePeriod = std::clamp(decimalOption(get("neost_autofire_rate", "4")).value_or(4), 2, 60);
    g_opt.leftStick = get("neost_left_stick", "enabled") != "disabled";
    g_opt.deadzone = std::clamp(decimalOption(get("neost_deadzone", "15")).value_or(15), 0, 90) / 100.0;
    const auto mouseDeadzone = decimalOption(get("neost_mouse_deadzone", "linked"));
    g_opt.mouseDeadzone = mouseDeadzone ? std::clamp(*mouseDeadzone, 0, 50) / 100.0 : g_opt.deadzone;
    g_opt.mouseRadial = get("neost_mouse_stick_shape", "axes") == "radial";
    g_opt.accel = std::clamp(decimalOption(get("neost_mouse_accel", "2")).value_or(2), 1, 3);
    g_opt.profiles = get("neost_input_profiles", "enabled") != "disabled";
    // L'option des ports (ou le profil) a changé : elle reprend la main sur l'échange à chaud.
    const bool want = resolvedPortsSwapped();
    if (g_opt.ports != previousPorts || want != g_lastPortsResolved) {
        g_rt.swap = want;
        g_lastPortsResolved = want;
    }
}

const retro_controller_info* controllerInfo() {
    static const retro_controller_description pads[] = {
        {"Automatic (Atari joystick, or the game's controller)", kDevAuto},
        {"Atari joystick", kDevJoystick},
        {"Atari mouse (pad moves the pointer)", kDevMouse},
        {"STE enhanced joypad (Jagpad)", kDevJagpad},
        {"STE paddles", kDevPaddles},
        {"None", RETRO_DEVICE_NONE},
    };
    static const retro_controller_description port3[] = {
        {"Automatic (4-player adapter if the game uses it)", kDevAuto},
        {"None", RETRO_DEVICE_NONE},
        {"Keyboard (for netplay)", RETRO_DEVICE_KEYBOARD},
        {"Joystick on the 4-player adapter", kDevParallel},
    };
    static const retro_controller_description port4[] = {
        {"Automatic (4-player adapter if the game uses it)", kDevAuto},
        {"None", RETRO_DEVICE_NONE},
        {"Mouse (for netplay)", RETRO_DEVICE_MOUSE},
        {"Joystick on the 4-player adapter", kDevParallel},
    };
    static const retro_controller_info ports[] = {
        {pads, 6}, {pads, 6}, {port3, 4}, {port4, 4}, {nullptr, 0},
    };
    return ports;
}

void setPortDevice(unsigned port, unsigned device) {
    if (port < kPorts) g_device[port] = device;
}

Dev effectiveDevice(unsigned port) {
    if (port >= kPorts) return Dev::None;
    switch (g_device[port]) {
    case RETRO_DEVICE_ANALOG:   // « RetroPad with analog » d'un frontend : la manette par défaut
    case kDevAuto: {
        const Profile* p = activeProfile();
        if (p && p->hasDevice[port]) return p->device[port];
        return port < 2 ? Dev::Joystick : Dev::None;
    }
    case kDevJoystick: return port < 2 ? Dev::Joystick : Dev::None;
    case kDevMouse: return port < 2 ? Dev::Mouse : Dev::None;
    case kDevJagpad: return port < 2 ? Dev::Jagpad : Dev::None;
    case kDevPaddles: return port < 2 ? Dev::Paddles : Dev::None;
    case kDevParallel: return port >= 2 ? Dev::Parallel : Dev::None;
    case RETRO_DEVICE_KEYBOARD: return Dev::Keyboard;
    case RETRO_DEVICE_MOUSE: return Dev::NetMouse;
    default: return Dev::None;
    }
}

bool readsPad(unsigned port) { return padDevice(effectiveDevice(port)); }

Bind resolvedBind(unsigned port, unsigned btn) {
    if (btn >= kBindButtons || port >= kPorts) return Bind{Act::None, 0};
    if (port < kBindPorts && g_opt.binds[port][btn].act != Act::Auto) return g_opt.binds[port][btn];
    const Profile* p = activeProfile();
    if (port < kBindPorts && p && p->binds[port][btn].act != Act::Auto) return p->binds[port][btn];
    return defaultBind(port, btn, effectiveDevice(port));
}

const char* actionValue(const Bind& b) {
    const ActionDef* a = findAction(b);
    return a ? a->value : "?";
}

void loadProfiles(const std::string& systemNeostDir) {
    g_profiles.clear();
    g_profile = -1;
    // Le fichier du dossier système passe d'abord : l'utilisateur corrige la table livrée.
    if (!systemNeostDir.empty()) {
        const std::string path = systemNeostDir + "/input_profiles.txt";
        std::ifstream f(neost::u8::path(path));
        if (f) {
            const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            parseProfiles(text, path.c_str(), g_profiles);
        }
    }
    static const char kEmbedded[] =
#if defined(__has_include)
#if __has_include("libretro_generated/InputProfiles.inc")
#include "libretro_generated/InputProfiles.inc"
#else
        ""
#endif
#else
        ""
#endif
        ;
    parseProfiles(kEmbedded, "input_profiles.txt", g_profiles);
}

std::string selectProfile(const std::vector<std::string>& contentPaths) {
    g_profile = -1;
    g_profileTitle.clear();
    if (g_profiles.empty()) return {};
    // Empreinte exacte d'abord, sur tous les fichiers ; puis le nom, motif le plus long.
    bool wantCrc = false;
    for (const auto& p : g_profiles) wantCrc |= !p.crcs.empty();
    if (wantCrc) {
        for (const auto& path : contentPaths) {
            const auto crc = crc32File(path);
            if (!crc) continue;
            for (std::size_t i = 0; i < g_profiles.size(); ++i)
                if (std::find(g_profiles[i].crcs.begin(), g_profiles[i].crcs.end(), *crc) != g_profiles[i].crcs.end()) {
                    g_profile = int(i);
                    g_profileTitle = g_profiles[i].title;
                    return g_profileTitle;
                }
        }
    }
    std::size_t best = 0;
    for (const auto& path : contentPaths) {
        const std::string n = normalizeName(stemOf(path));
        for (std::size_t i = 0; i < g_profiles.size(); ++i)
            for (const auto& pat : g_profiles[i].names)
                if (pat.size() > best && n.find(pat) != std::string::npos) {
                    best = pat.size();
                    g_profile = int(i);
                }
    }
    if (g_profile >= 0) g_profileTitle = g_profiles[std::size_t(g_profile)].title;
    return g_profileTitle;
}

const std::string& profileTitle() { return g_profileTitle; }

void resetRuntime() {
    g_rt = Runtime{};
    g_rt.swap = g_lastPortsResolved = resolvedPortsSwapped();
}

bool portsSwapped() { return g_rt.swap; }

Frame step(const PadState pads[kPorts]) {
    Frame f;
    g_rt.directionKeys = 0;
    uint32_t now[kPorts] = {0, 0, 0, 0};
    Dev dev[kPorts];
    for (unsigned p = 0; p < kPorts; ++p) {
        dev[p] = effectiveDevice(p);
        now[p] = padDevice(dev[p]) ? (pads[p].buttons & 0xFFFFu) : 0;
    }
    // Fronts d'abord : un échange des ports vaut dès cette trame.
    for (unsigned p = 0; p < kPorts; ++p) {
        const uint32_t pressed = now[p] & ~g_rt.prev[p];
        if (!pressed) continue;
        for (unsigned i = 0; i < kBindButtons; ++i) {
            if (!(pressed & (1u << kButtons[i].id))) continue;
            switch (resolvedBind(p, i).act) {
            // Joueur 1 : bascules prises sur la manette brute (oskBindings), le clavier
            // ouvert ne lui laissant rien ; joueur 2 : ici, sur ses propres fronts.
            case Act::Osk: if (p != 0) f.actions |= kActOsk; break;
            case Act::OskOneShot: if (p != 0) f.actions |= kActOskOneShot; break;
            case Act::Help: if (p != 0) f.actions |= kActHelp; break;
            case Act::NextDisk: f.actions |= kActNextDisk; break;
            case Act::PrevDisk: f.actions |= kActPrevDisk; break;
            case Act::SwapDiskDrives: f.actions |= kActSwapDiskDrives; break;
            case Act::SwapPorts: f.actions |= kActSwapPorts; break;
            case Act::WarmReset: f.actions |= kActWarmReset; break;
            case Act::ColdReset: f.actions |= kActColdReset; break;
            default: break;
            }
        }
    }
    if (f.actions & kActSwapPorts) g_rt.swap = !g_rt.swap;

    for (unsigned p = 0; p < kPorts; ++p) {
        if (!padDevice(dev[p])) { g_rt.prev[p] = 0; g_rt.autofire[p] = 0; continue; }
        const uint32_t b = now[p];
        const PadState& s = pads[p];
        uint8_t dirs = 0, mouseDirs = 0;
        uint8_t& buttonDirs = dev[p] == Dev::Mouse ? mouseDirs : dirs;
        bool fire = false, autoHeld = false, mouseSlow = false, mouseFast = false;
        double mouseX = 0.0, mouseY = 0.0;
        const Route left = directionRoute(p, LeftStick, dev[p]);
        const auto routeDirections = [&](Route route, bool digital, int x, int y) {
            if (route == Route::None || route == Route::Paddle) return;
            if (route == Route::Mouse && !digital) {
                addMouseStick(mouseX, mouseY, x, y);
                return;
            }
            const uint8_t bits = digital ? dpadBits(b)
                : stjoy::analogDirections(float(x) / 32768.0f, float(y) / 32768.0f, float(g_opt.deadzone));
            f.held |= bits != 0;
            switch (route) {
            case Route::Joystick: dirs |= bits; break;
            case Route::Mouse: mouseDirs |= bits; break;
            case Route::Cursor:
            case Route::Wasd:
            case Route::Keypad:
                // Quatre bits par groupe, dans le même ordre que kDirectionKeys.
                g_rt.directionKeys |= uint16_t(bits << (4 * (unsigned(route) - unsigned(Route::Cursor))));
                break;
            default: break;
            }
        };
        routeDirections(directionRoute(p, Dpad, dev[p]), true, 0, 0);
        routeDirections(left, false, s.lx, s.ly);
        routeDirections(directionRoute(p, RightStick, dev[p]), false, s.rx, s.ry);
        f.held |= b != 0 || (left == Route::Paddle &&
            (std::abs(int(s.lx)) > g_opt.deadzone * 32768.0 || std::abs(int(s.ly)) > g_opt.deadzone * 32768.0));
        uint32_t jag = 0;
        for (unsigned i = 0; i < kBindButtons; ++i) {
            if (!(b & (1u << kButtons[i].id))) continue;
            const Bind bd = resolvedBind(p, i);
            switch (bd.act) {
            case Act::Fire: fire = true; break;
            case Act::AutoFire: autoHeld = true; break;
            case Act::Up: buttonDirs |= stjoy::UP; break;
            case Act::Down: buttonDirs |= stjoy::DOWN; break;
            case Act::Left: buttonDirs |= stjoy::LEFT; break;
            case Act::Right: buttonDirs |= stjoy::RIGHT; break;
            case Act::Key: if (bd.arg < f.keys.size()) f.keys[bd.arg] = true; break;
            case Act::MouseL: f.mouseL = true; break;
            case Act::MouseR: f.mouseR = true; break;
            case Act::MouseSlow: mouseSlow = true; break;
            case Act::MouseFast: mouseFast = true; break;
            case Act::Turbo: f.turbo = true; break;
            case Act::Jag: jag |= bd.arg; break;
            default: break;
            }
        }
        // Tir automatique : compté depuis l'appui, en trames émulées (une par step).
        if (autoHeld) {
            const uint32_t period = uint32_t(g_opt.autofirePeriod);
            fire |= (g_rt.autofire[p] % period) < (period + 1) / 2;
            ++g_rt.autofire[p];
        } else {
            g_rt.autofire[p] = 0;
        }
        // Haut et bas ensemble n'existent pas sur un manche ST : le haut l'emporte.
        if ((dirs & stjoy::UP) && (dirs & stjoy::DOWN)) dirs &= uint8_t(~stjoy::DOWN);
        const uint8_t joy = uint8_t(dirs | (fire ? stjoy::FIRE : 0));
        // Joueur 1 → port 1 du ST (celui des jeux), joueur 2 → port 0 ; l'inverse échangés.
        // Pads du STE : joueur 1 → pad A (apparié au port 1, cf. StePads), joueur 2 → pad B.
        const unsigned db9 = (p == 0) != g_rt.swap ? 1u : 0u;
        const unsigned pad = (p == 0) != g_rt.swap ? 0u : 1u;
        switch (dev[p]) {
        case Dev::Joystick: f.ikbd[db9] |= joy; break;
        case Dev::Jagpad:
            f.steWired = true;
            f.steDir[pad] |= joy;
            f.steBtn[pad] |= jag;
            break;
        case Dev::Paddles:
            f.steWired = true;
            f.steDir[pad] |= joy;
            f.steAnalog[pad] = true;
            f.steAx[pad] = left == Route::Paddle ? float(s.lx) / 32767.0f : 0.0f;
            f.steAy[pad] = left == Route::Paddle ? float(s.ly) / 32767.0f : 0.0f;
            break;
        case Dev::Mouse:
            f.ikbd[db9] |= dirs;    // une direction peut viser le joystick de ce port
            f.mouseL |= fire;
            break;
        case Dev::Parallel:
            // Ports 3 et 4 seuls (setPortDevice) ; la borne rassure aussi GCC 16
            // (-Wstringop-overflow, compilation MinGW du buildbot).
            if (p >= 2 && p - 2 < std::size(f.par)) {
                f.parallel = true;
                f.par[p - 2] |= joy;
            }
            break;
        default: break;
        }
        constexpr double kDpadSpeed = 4.0;
        mouseX += kDpadSpeed * (bool(mouseDirs & stjoy::RIGHT) - bool(mouseDirs & stjoy::LEFT));
        if (mouseDirs & stjoy::UP) mouseY -= kDpadSpeed;
        else if (mouseDirs & stjoy::DOWN) mouseY += kDpadSpeed;
        const double speed = mouseSlow == mouseFast ? 1.0 : mouseSlow ? 0.5 : 2.0;
        f.mouseDx += mouseX * speed;
        f.mouseDy += mouseY * speed;
        f.held |= mouseX != 0.0 || mouseY != 0.0;
        g_rt.prev[p] = b;
    }
    addDirectionKeys(g_rt.directionKeys, f.keys);
    if (f.actions & kActOsk) neost::lr::oskToggle();
    if (f.actions & kActOskOneShot) neost::lr::oskOneShotToggle();
    if (f.actions & kActHelp) neost::lr::helpToggle();
    return f;
}

void oskBindings(uint32_t raw0, bool uiWasOpen, bool uiChanged) {
    const uint32_t pressed = raw0 & ~g_rt.raw0;
    g_rt.raw0 = raw0;
    // oskInput vient d'ouvrir ou de fermer : ce front-là lui appartenait.
    if (!pressed || uiChanged || !padDevice(effectiveDevice(0))) return;
    // Clavier ou aide ouverts, ces boutons les pilotent (Osk.cpp, oskInput) : seuls les
    // autres peuvent porter une bascule liée.
    constexpr uint32_t kOwned = (1u << RETRO_DEVICE_ID_JOYPAD_A) | (1u << RETRO_DEVICE_ID_JOYPAD_B) |
        (1u << RETRO_DEVICE_ID_JOYPAD_X) | (1u << RETRO_DEVICE_ID_JOYPAD_Y) | (1u << RETRO_DEVICE_ID_JOYPAD_L) |
        (1u << RETRO_DEVICE_ID_JOYPAD_R) | (1u << RETRO_DEVICE_ID_JOYPAD_START) |
        (1u << RETRO_DEVICE_ID_JOYPAD_SELECT) | (1u << RETRO_DEVICE_ID_JOYPAD_UP) |
        (1u << RETRO_DEVICE_ID_JOYPAD_DOWN) | (1u << RETRO_DEVICE_ID_JOYPAD_LEFT) |
        (1u << RETRO_DEVICE_ID_JOYPAD_RIGHT);
    bool osk = false, help = false, oneShot = false;
    for (unsigned i = 0; i < kBindButtons; ++i) {
        const uint32_t bit = 1u << kButtons[i].id;
        if (!(pressed & bit) || (uiWasOpen && (kOwned & bit))) continue;
        // L3 automatique : la liaison du clavier virtuel (bref : clavier, tenu : aide).
        if (i == kL3 && l3IsDefaultOsk()) continue;
        const Act a = resolvedBind(0, i).act;
        osk ^= a == Act::Osk;
        oneShot ^= a == Act::OskOneShot;
        help ^= a == Act::Help;
    }
    if (osk) neost::lr::oskToggle();
    if (oneShot) neost::lr::oskOneShotToggle();
    if (help) neost::lr::helpToggle();
}

bool l3IsDefaultOsk() { return resolvedBind(0, kL3).act == Act::Osk; }

std::vector<std::pair<std::string, std::string>> helpLines() {
    std::vector<std::pair<std::string, std::string>> lines;
    const Dev d = effectiveDevice(0);
    const Route cross = directionRoute(0, Dpad, d);
    const bool db9 = cross == Route::Joystick && (d == Dev::Joystick || d == Dev::Mouse);
    std::string pad = std::string(directionLabel(cross, d)) + (db9 ? (g_rt.swap ? " (port 0)" : " (port 1)") : "");
    if (!g_profileTitle.empty() && activeProfile()) pad += " - profile: " + g_profileTitle;
    if (padDevice(d)) lines.push_back({"D-pad", pad});
    // Boutons du joueur 1 regroupés par effet, dans l'ordre des options.
    const Profile* prof = activeProfile();
    std::vector<std::pair<std::string, std::string>> groups;   // effet → boutons
    for (unsigned i = 0; i < kBindButtons && padDevice(d); ++i) {
        const Bind b = resolvedBind(0, i);
        if (b.act == Act::None || (b.act == Act::Jag && d != Dev::Jagpad)) continue;
        if (i == kL3 && b.act == Act::Osk) continue;   // ligne à part, ci-dessous
        std::string label = actionLabel(b);
        if (b.act == Act::Fire && d == Dev::Jagpad) label = "Jagpad A (fire)";
        if (prof && g_opt.binds[0][i].act == Act::Auto && prof->binds[0][i].act != Act::Auto &&
            !prof->labels[0][i].empty())
            label = prof->labels[0][i] + " (" + label + ")";
        std::string key = kButtons[i].key;
        for (char& c : key) c = char(std::toupper(static_cast<unsigned char>(c)));
        if (key == "SELECT") key = "Select";
        if (key == "START") key = "Start";
        auto it = std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return g.second == label; });
        if (it != groups.end()) it->first += ", " + key;
        else groups.push_back({key, label});
    }
    // Gâchettes par paires sur une ligne (« L / R — F1 / F2 ») quand chacune est seule.
    for (const auto& pair : {std::pair<const char*, const char*>{"L", "R"}, {"L2", "R2"}}) {
        const char* a = pair.first;
        const char* b = pair.second;
        auto ia = std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return g.first == a; });
        auto ib = std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return g.first == b; });
        if (ia == groups.end() || ib == groups.end()) continue;
        const bool mouse = ia->second == "Mouse left button" && ib->second == "Mouse right button";
        ia->first = std::string(a) + " / " + b;
        ia->second = mouse ? "Mouse buttons" : ia->second + " / " + ib->second;
        groups.erase(ib);
    }
    std::vector<std::pair<std::string, std::string>> tail;   // gardées quoi qu'il arrive
    if (padDevice(d)) {
        const Route left = directionRoute(0, LeftStick, d);
        const Route right = directionRoute(0, RightStick, d);
        if (left != Route::None && left != cross) tail.push_back({"Left stick", directionLabel(left, d)});
        if (right != Route::None) tail.push_back({"Right stick", directionLabel(right, d)});
    }
    if (l3IsDefaultOsk()) tail.push_back({"L3 / hold L3", "On-screen keyboard / this help"});
    // L'écran d'aide garde la place de douze lignes (Osk.cpp, drawHelp) : au-delà, les
    // derniers boutons cèdent la place à un renvoi.
    constexpr std::size_t kMaxLines = 12;
    const std::size_t room = kMaxLines - lines.size() - tail.size();
    if (groups.size() > room) {
        groups.resize(room - 1);
        groups.push_back({"...", "Quick Menu > Controls"});
    }
    for (const auto& g : groups) lines.push_back(g);
    for (const auto& t : tail) lines.push_back(t);
    return lines;
}

void publishDescriptors(retro_environment_t env) {
    // Le clavier virtuel suit le mappage : L3 lui reste tant qu'il est lié au clavier,
    // et l'écran d'aide montre les liaisons en vigueur.
    neost::lr::oskUseDefaultBinding(l3IsDefaultOsk());
    neost::lr::oskSetHelpControls(helpLines());
    if (!env) return;
    static std::vector<retro_input_descriptor> desc;
    static std::deque<std::string> text;
    desc.clear();
    text.clear();
    auto add = [&](unsigned port, unsigned device, unsigned index, unsigned id, std::string s) {
        text.push_back(std::move(s));
        desc.push_back({port, device, index, id, text.back().c_str()});
    };
    const Profile* prof = activeProfile();
    for (unsigned p = 0; p < kPorts; ++p) {
        const Dev d = effectiveDevice(p);
        if (!padDevice(d)) continue;
        const Route cross = directionRoute(p, Dpad, d);
        if (cross != Route::None) {
            const std::string what = directionLabel(cross, d);
            add(p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT, what + " left");
            add(p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP, what + " up");
            add(p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN, what + " down");
            add(p, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT, what + " right");
        }
        for (unsigned i = 0; i < kBindButtons; ++i) {
            const Bind b = resolvedBind(p, i);
            if (b.act == Act::None || (b.act == Act::Jag && d != Dev::Jagpad)) continue;
            std::string label = actionLabel(b);
            if (p == 0 && i == kL3 && b.act == Act::Osk) label = "On-screen keyboard (hold: help)";
            if (b.act == Act::Fire && d == Dev::Jagpad) label = "Jagpad A (fire)";
            if (b.act == Act::Key) label = "Key " + label;
            // Le profil nomme le bouton par sa fonction dans le jeu, sauf option explicite.
            if (p < kBindPorts && prof && g_opt.binds[p][i].act == Act::Auto && !prof->labels[p][i].empty()
                && prof->binds[p][i].act != Act::Auto)
                label = prof->labels[p][i] + " (" + label + ")";
            add(p, RETRO_DEVICE_JOYPAD, 0, kButtons[i].id, label);
        }
        for (auto source : {LeftStick, RightStick}) {
            const Route route = directionRoute(p, source, d);
            if (route == Route::None) continue;
            const unsigned index = source == LeftStick ? RETRO_DEVICE_INDEX_ANALOG_LEFT : RETRO_DEVICE_INDEX_ANALOG_RIGHT;
            const std::string what = directionLabel(route, d);
            add(p, RETRO_DEVICE_ANALOG, index, RETRO_DEVICE_ID_ANALOG_X, what + " X");
            add(p, RETRO_DEVICE_ANALOG, index, RETRO_DEVICE_ID_ANALOG_Y, what + " Y");
        }
    }
    desc.push_back({0, 0, 0, 0, nullptr});
    env(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, desc.data());
}

void applyTurbo(retro_environment_t env, bool held) {
    if (!env || held == g_turbo) return;
    g_turbo = held;
    retro_fastforwarding_override ff{};
    ff.ratio = 0.0f;                 // aussi vite que l'hôte le peut
    ff.fastforward = held;
    ff.notification = true;
    ff.inhibit_toggle = held;
    env(RETRO_ENVIRONMENT_SET_FASTFORWARDING_OVERRIDE, &ff);
}

void saveState(uint8_t* out, const std::array<bool, 128>& heldKeys) {
    std::memcpy(out, kStateTag, sizeof kStateTag);
    out[8] = g_rt.swap ? 1 : 0;
    // Deux octets de remplissage PRÉCÉDEMMENT nuls. Les offsets des anciens états restent valides.
    uint16_t directional = 0;
    for (unsigned i = 0; i < std::size(kDirectionKeys); ++i)
        if (heldKeys[kDirectionKeys[i]]) directional |= uint16_t(g_rt.directionKeys & (1u << i));
    out[9] = uint8_t(directional);
    out[10] = uint8_t(directional >> 8);
    out[11] = 0;
    for (unsigned p = 0; p < kPorts; ++p) {
        put32(out + 12 + 4 * p, g_rt.prev[p]);
        put32(out + 12 + 4 * kPorts + 4 * p, g_rt.autofire[p]);
    }
    put32(out + 12 + 8 * kPorts, g_rt.raw0);
}

bool loadState(const uint8_t* in) {
    if (!in || std::memcmp(in, kStateTag, sizeof kStateTag) != 0) {
        const bool swap = g_rt.swap;
        g_rt = Runtime{};
        g_rt.swap = swap;            // ancien état : l'échange des ports reste celui du joueur
        return false;
    }
    g_rt.swap = in[8] != 0;
    g_rt.directionKeys = uint16_t(in[9] | (uint16_t(in[10]) << 8)) & 0x0FFFu;
    for (unsigned p = 0; p < kPorts; ++p) {
        g_rt.prev[p] = get32(in + 12 + 4 * p);
        g_rt.autofire[p] = get32(in + 12 + 4 * kPorts + 4 * p);
    }
    g_rt.raw0 = get32(in + 12 + 8 * kPorts);
    return true;
}

std::array<bool, 128> keysBefore() {
    std::array<bool, 128> k;
    keysFor(g_rt.prev, k);
    addDirectionKeys(g_rt.directionKeys, k);
    return k;
}

}  // namespace lrinput
