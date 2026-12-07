// =============================================================================
//  InputMap.hpp — Les entrées du cœur libretro : liaisons par bouton, tir
//  automatique, périphériques par port, échange des ports, profils par jeu.
//
//  Ce module traduit l'état des manettes RetroPad en ce que la Machine attend
//  (octets joystick des deux DB9 de l'IKBD, manettes des DB15 du STE, adaptateur
//  parallèle quatre joueurs, touches et souris). Il ne connaît pas `Machine` :
//  l'adaptateur (neost_libretro.cpp) lit les manettes, appelle step() et pose le
//  résultat. Tout ce qui décide d'une trame tient dans la configuration (options,
//  profil, périphériques choisis) et dans un petit état sérialisé (saveState) :
//  le tir automatique et les fronts se rejouent à l'identique sous anticipation,
//  retour arrière et netplay.
//
//  Ordre de priorité d'une liaison : option explicite > profil du jeu > défaut.
//
//  Interface et journaux en anglais ; commentaires en français (CLAUDE.md).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "libretro/libretro.h"

namespace lrinput {

// Ports libretro lus : 0 et 1 = joueurs 1 et 2 (DB9 du ST, ou DB15 du STE) ; 2 et 3 =
// joueurs 3 et 4 (adaptateur parallèle), ou clavier et souris du netplay.
constexpr unsigned kPorts = 4;
// Ports dont chaque bouton a son option (joueurs 1 et 2).
constexpr unsigned kBindPorts = 2;
// Boutons RetroPad liables, dans l'ordre des options.
constexpr unsigned kBindButtons = 12;

// Ce qu'un appui produit.
enum class Act : uint8_t {
    Auto,        // défaut du périphérique, ou liaison du profil
    None,
    Fire, AutoFire, Up, Down, Left, Right,
    Key,         // arg = scancode ST
    MouseL, MouseR,
    Osk, Help, NextDisk, PrevDisk, SwapPorts, Turbo,
    Jag,         // arg = bouton StePads::JAG_* (manette complète seulement)
    OskOneShot,
    SwapDiskDrives,
    WarmReset, ColdReset,
    MouseSlow, MouseFast,
};

struct Bind {
    Act act = Act::Auto;
    uint32_t arg = 0;
};

// Périphérique effectif d'un port.
enum class Dev : uint8_t { None, Joystick, Mouse, Jagpad, Paddles, Parallel, Keyboard, NetMouse };

// Actions à front (appui) rendues par step().
enum : uint32_t {
    kActOsk = 1u << 0, kActHelp = 1u << 1, kActNextDisk = 1u << 2, kActPrevDisk = 1u << 3,
    kActSwapPorts = 1u << 4,
    kActOskOneShot = 1u << 5,
    kActSwapDiskDrives = 1u << 6,
    kActWarmReset = 1u << 7, kActColdReset = 1u << 8,
};

// État des manettes d'une trame, tel que lu chez le frontend.
struct PadState {
    uint32_t buttons = 0;        // bits RETRO_DEVICE_ID_JOYPAD_*
    int16_t lx = 0, ly = 0;      // stick gauche
    int16_t rx = 0, ry = 0;      // stick droit
};

// Ce que la Machine reçoit pour une trame.
struct Frame {
    uint8_t ikbd[2] = {0, 0};            // DB9 : port 0 (souris), port 1 (jeux), bits stjoy::
    bool steWired = false;               // au moins un DB15 du STE porte une manette
    uint8_t steDir[2] = {0, 0};          // pads A, B : directions + feu (bits stjoy::)
    uint32_t steBtn[2] = {0, 0};         // pads A, B : StePads::JAG_*
    bool steAnalog[2] = {false, false};  // pads A, B : palettes analogiques à poser
    float steAx[2] = {0, 0}, steAy[2] = {0, 0};
    bool parallel = false;               // adaptateur parallèle branché
    uint8_t par[2] = {0, 0};             // joueurs 3 et 4 (bits stjoy::)
    std::array<bool, 128> keys{};        // scancodes tenus par les manettes
    bool mouseL = false, mouseR = false; // boutons de souris tenus par les manettes
    double mouseDx = 0, mouseDy = 0;     // déplacement de souris (pixels, avant la vitesse)
    uint32_t actions = 0;                // kAct* sur front montant
    bool turbo = false;                  // avance rapide tenue
    bool held = false;                   // une entrée de manette tenue (cf. chargement accéléré)
};

// --- Options du cœur ---------------------------------------------------------------
// Catégories « pad1 » et « pad2 » (boutons des joueurs 1 et 2) et options de la
// catégorie « input ». Les chaînes vivent jusqu'à la fin du processus.
void appendOptions(std::vector<retro_core_option_v2_definition>& defs, bool french);
using OptionGetter = std::string (*)(const char* key, const char* dflt);
// `mouseStick` : l'option du stick droit (« neost_mouse_stick ») ; L2 et R2 automatiques
// n'y sont des boutons de souris que si elle est active.
void readOptions(OptionGetter get, bool mouseStick);

// --- Périphériques par port (SET_CONTROLLER_INFO) ------------------------------------
const retro_controller_info* controllerInfo();
void setPortDevice(unsigned port, unsigned device);
Dev effectiveDevice(unsigned port);
// Le port porte-t-il une manette à lire (et non le clavier ou la souris du netplay) ?
bool readsPad(unsigned port);

// --- Profils par jeu ---------------------------------------------------------------
// Table livrée (data/libretro/input_profiles.txt, compilée dans le module) et, avant
// elle, un fichier du même format dans le dossier système (`neost/input_profiles.txt`).
void loadProfiles(const std::string& systemNeostDir);
// Choisit le profil du contenu (chemins : contenu chargé, disquettes de la liste).
// Rend le titre du profil, vide s'il n'y en a pas.
std::string selectProfile(const std::vector<std::string>& contentPaths);
const std::string& profileTitle();

// --- Trames ------------------------------------------------------------------------
// Au chargement d'un contenu : compteurs et fronts à zéro, ports selon l'option/profil.
void resetRuntime();
// `pads[0].buttons` : ce que le clavier virtuel laisse au jeu (OskFilter::pad).
Frame step(const PadState pads[kPorts]);
// Bascules « clavier virtuel » et « aide » liées aux boutons du joueur 1, prises sur sa
// manette BRUTE (le clavier ouvert ne laisse rien à step) : à appeler juste après
// oskInput. `uiWasOpen` : clavier ou aide ouverts avant oskInput ; `uiChanged` : oskInput
// les a ouverts ou fermés (le front était le sien). La manette de la trame précédente
// voyage dans l'état sérialisé : la bascule se rejoue sous retour arrière et anticipation.
void oskBindings(uint32_t raw0, bool uiWasOpen, bool uiChanged);
// L3 du joueur 1 lié au clavier virtuel (défaut) : Osk.cpp garde alors sa liaison
// (L3 bref : clavier, tenu : aide ; deux doigts : clavier).
bool l3IsDefaultOsk();
// Lignes « commande — effet » de l'écran d'aide pour le mappage et le profil en vigueur.
std::vector<std::pair<std::string, std::string>> helpLines();
bool portsSwapped();

// SET_INPUT_DESCRIPTORS : chaque bouton nommé par ce qu'il fait (libellé du profil
// d'abord). À republier quand une option, un périphérique ou le profil change ; pose
// aussi la liaison L3 du clavier virtuel et les lignes de son écran d'aide.
void publishDescriptors(retro_environment_t env);
// SET_FASTFORWARDING_OVERRIDE quand l'avance rapide tenue change.
void applyTurbo(retro_environment_t env, bool held);

// --- État sérialisé (queue du tampon de retro_serialize) ---------------------------
// « LRINPT1\0 », échange des ports, boutons de la trame précédente, compteurs du tir
// automatique, manette brute du joueur 1 et touches directionnelles tenues. Taille fixe.
// Placé avant le bloc « LROSK2 » :
// un lecteur qui ne connaît que celui-ci (et LRPACE1, LRTRAY1) l'ignore.
constexpr std::size_t kStateBytes = 8 + 4 + 4 * kPorts + 4 * kPorts + 4;
void saveState(uint8_t* out, const std::array<bool, 128>& heldKeys);
// Faux si le bloc n'en est pas un (ancien état, ou nul) : l'état d'entrée est remis à
// zéro, sauf l'échange des ports.
bool loadState(const uint8_t* in);

// Touches que tiennent les manettes à la trame précédente (état restauré compris) :
// l'adaptateur s'en sert après loadState pour savoir ce que l'IKBD restauré tient déjà.
std::array<bool, 128> keysBefore();

// Pour les tests et le journal : la liaison résolue d'un bouton.
Bind resolvedBind(unsigned port, unsigned button);
const char* actionValue(const Bind& b);

}  // namespace lrinput
