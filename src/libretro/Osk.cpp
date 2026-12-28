// =============================================================================
//  Osk.cpp — Clavier virtuel du ST et écran d'aide du cœur libretro (cf. Osk.hpp).
//
//  Disposition : celle du clavier du 520/1040 ST, en quarts de touche — rangée des
//  fonctions F1-F10, bloc principal (Control à gauche de A, Alternate et Caps Lock de
//  part et d'autre de l'espace, Return d'une rangée, \ à sa droite), bloc curseur
//  surmonté de Help et Undo, pavé numérique à parenthèses. Scancodes : ceux de la table
//  du GUI (src/gui/KeyboardWindow.cpp) et de l'adaptateur (scancodeFor).
//  [B] Ordre et position des touches : dessin du clavier américain, Mega STE Owner's Manual rév. B (1991), PDF p. 16
//      (p. 2-8), sha256 85eceba6. [F] Largeurs approchées, arrondies au quart de touche (écarts : cf.
//      src/gui/StKeyboardLayout.cpp) ; seule la POSITION relative compte pour la navigation. Tranché par : une photo
//      cotée du clavier du 520/1040 ST.
//  La touche ISO $60 (< > à gauche de Z) n'existe que si la ROM lui donne un caractère :
//  absente des tables US, présente des tables UK, DE, FR, ES (relevé ci-dessous).
//
//  Légendes : lues dans la ROM du TOS chargé, pas dans une table par pays.
//  [C] TOS 1.00 FR, 1.04 US/UK/DE/FR/ES, 2.06 DE, 3.06 UK, 4.04, EmuTOS 192/256 US/FR
//      (relevé du 2026-12-02 sur roms/) : trois tables de 128 octets consécutives,
//      non shiftée, shiftée, verrouillage majuscules (celles que rend Keytbl, XBIOS 16),
//      reconnaissables à Esc ($1B) en 1, Backspace ($08) en $0E, Tab ($09) en $0F,
//      Return ($0D) en $1C, espace en $39. EmuTOS 512 Ko et TOS 4 portent plusieurs
//      claviers : celui en service est désigné par le triplet Keytbl en RAM (oskFollowTos).
//      Les codes 1 et 2 d'EmuTOS FR en $1A sont ses touches mortes (circonflexe, tréma :
//      [C] même position que ^ et ¨ = $B9 dans TOS 1.04 FR).
//  Caractères : jeu de l'Atari ST, converti en Unicode pour la police intégrée.
//  [C] Validé par les mêmes tables : la rangée des chiffres de TOS 1.04 FR lit
//      « & $82 " ' ( $DD $8A ! $87 $85 ) - » = « & é " ' ( § è ! ç à ) - », la vraie
//      rangée AZERTY ; $81 ü, $84 ä, $94 ö, $9E ß en DE ; $9C £ en UK ; $A4 ñ en ES.
//
//  Police : 3 × 5 pixels intégrée (capitales, chiffres, ponctuation), plus une rangée
//  d'accent au-dessus et une de cédille au-dessous ; mise à l'échelle entière selon la
//  trame (320 × 200 → 1, 640 × 200 → 2 × 1, 640 × 400 → 2 × 2, TT 1280 × 960 → 4).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/Osk.hpp"

#include "core/TosLanguage.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>

#ifndef NEOST_VERSION_STR
#define NEOST_VERSION_STR "dev"
#endif

// -----------------------------------------------------------------------------
//  Pourquoi l'état est sérialisé
// -----------------------------------------------------------------------------
//  Le cadrage (FramingLatch) est un état de spectateur : il ne décide que de ce qu'on
//  MONTRE, et le recalculer après une reprise ne change rien à l'Atari. Le clavier
//  virtuel, lui, décide de TOUCHES : quelle touche le bouton A frappe dépend du curseur,
//  qui dépend des fronts de la croix et du compteur de répétition. Laissé hors de l'état :
//   · anticipation à une instance : chaque trame de l'hôte joue 1 + N fois retro_run ;
//     le compteur de répétition avancerait N + 1 fois trop vite, et le curseur avec ;
//   · anticipation à DEUX instances : l'image montrée vient de la seconde instance,
//     rechargée depuis la première à chaque trame — sans le bloc, elle dessinerait SON
//     clavier (fermé si elle est née clavier ouvert) au lieu de celui du joueur ;
//   · netplay : un retour arrière rejoue des trames avec l'entrée corrigée ; des fronts
//     calculés contre une « manette précédente » non restaurée ne se rejouent pas, et
//     les deux pairs taperaient des touches différentes ;
//   · retour arrière : la trame rejouée doit retrouver la touche tenue qu'elle tenait.
//  Tout ce qui décide d'une touche voyage donc dans 32 octets en fin d'état (oskSave),
//  calculé à partir de la seule manette du joueur 1 — que le netplay transmet. Le
//  clavier est ainsi un périphérique d'entrée émulé comme un autre : deux pairs qui
//  reçoivent les mêmes manettes tapent les mêmes touches à la même trame, et une trame
//  cachée de l'anticipation produit exactement les touches de la trame montrée.
//  Les touches partent par Machine::keyEvent, le chemin du clavier hôte : rien de
//  propre au clavier virtuel dans l'IKBD.
//  Restent locaux (et le disent) : le toucher et la souris (RETRO_DEVICE_POINTER n'est
//  pas transmis par le netplay — en réseau, piloter le clavier à la manette), et le
//  DESSIN (composeOverlay : jamais appelé sur une trame cachée, ne lit que l'état).
//  Conséquence voulue : une sauvegarde prise clavier ouvert se recharge clavier ouvert,
//  avec ses touches tenues — l'Atari de l'état les tient aussi.
//  L'option de pause est une option du cœur : en netplay, les deux pairs doivent avoir
//  la même (comme toutes les options qui changent l'émulation).

namespace neost::lr {
namespace {

// =============================================================================
//  Police 3 × 5 (+ rangée d'accent, + rangée de cédille)
// =============================================================================
// Une rangée = 3 bits, bit 2 à gauche.
struct Body { uint8_t r[5]; };
constexpr Body kAscii[95] = {
    {{0,0,0,0,0}}, {{2,2,2,0,2}}, {{5,5,0,0,0}}, {{5,7,5,7,5}}, {{3,6,2,3,6}}, {{5,1,2,4,5}},   //  !"#$%
    {{2,5,2,5,3}}, {{2,2,0,0,0}}, {{1,2,2,2,1}}, {{4,2,2,2,4}}, {{0,5,2,5,0}}, {{0,2,7,2,0}},   // &'()*+
    {{0,0,0,2,4}}, {{0,0,7,0,0}}, {{0,0,0,0,2}}, {{1,1,2,4,4}},                                 // ,-./
    {{7,5,5,5,7}}, {{2,6,2,2,7}}, {{6,1,2,4,7}}, {{6,1,2,1,6}}, {{5,5,7,1,1}},                  // 0-4
    {{7,4,6,1,6}}, {{3,4,7,5,7}}, {{7,1,1,2,2}}, {{7,5,7,5,7}}, {{7,5,7,1,6}},                  // 5-9
    {{0,2,0,2,0}}, {{0,2,0,2,4}}, {{1,2,4,2,1}}, {{0,7,0,7,0}}, {{4,2,1,2,4}}, {{6,1,2,0,2}},   // :;<=>?
    {{2,5,7,4,3}},                                                                              // @
    {{2,5,7,5,5}}, {{6,5,6,5,6}}, {{3,4,4,4,3}}, {{6,5,5,5,6}}, {{7,4,6,4,7}}, {{7,4,6,4,4}},   // A-F
    {{3,4,5,5,3}}, {{5,5,7,5,5}}, {{7,2,2,2,7}}, {{1,1,1,5,2}}, {{5,5,6,5,5}}, {{4,4,4,4,7}},   // G-L
    {{5,7,7,5,5}}, {{6,5,5,5,5}}, {{2,5,5,5,2}}, {{6,5,6,4,4}}, {{2,5,5,6,3}}, {{6,5,6,5,5}},   // M-R
    {{3,4,2,1,6}}, {{7,2,2,2,2}}, {{5,5,5,5,7}}, {{5,5,5,5,2}}, {{5,5,7,7,5}}, {{5,5,2,5,5}},   // S-X
    {{5,5,2,2,2}}, {{7,1,2,4,7}},                                                               // Y Z
    {{6,4,4,4,6}}, {{4,4,2,1,1}}, {{3,1,1,1,3}}, {{2,5,0,0,0}}, {{0,0,0,0,7}}, {{4,2,0,0,0}},   // [\]^_`
    {{2,5,7,5,5}}, {{6,5,6,5,6}}, {{3,4,4,4,3}}, {{6,5,5,5,6}}, {{7,4,6,4,7}}, {{7,4,6,4,4}},   // a-f (= A-F)
    {{3,4,5,5,3}}, {{5,5,7,5,5}}, {{7,2,2,2,7}}, {{1,1,1,5,2}}, {{5,5,6,5,5}}, {{4,4,4,4,7}},
    {{5,7,7,5,5}}, {{6,5,5,5,5}}, {{2,5,5,5,2}}, {{6,5,6,4,4}}, {{2,5,5,6,3}}, {{6,5,6,5,5}},
    {{3,4,2,1,6}}, {{7,2,2,2,2}}, {{5,5,5,5,7}}, {{5,5,5,5,2}}, {{5,5,7,7,5}}, {{5,5,2,5,5}},
    {{5,5,2,2,2}}, {{7,1,2,4,7}},
    {{3,2,6,2,3}}, {{2,2,2,2,2}}, {{6,2,3,2,6}}, {{0,0,3,6,0}},                                 // {|}~
};

// Glyphes hors ASCII : symboles des claviers européens et flèches du bloc curseur.
constexpr uint32_t kArrowUp = 0xE000, kArrowDown = 0xE001, kArrowLeft = 0xE002, kArrowRight = 0xE003;
struct Special { uint32_t cp; Body b; };
constexpr Special kSpecial[] = {
    {0x00DF, {{2,5,6,5,6}}},   // ß
    {0x00A3, {{3,4,6,4,7}}},   // £
    {0x00A7, {{3,6,5,3,6}}},   // §
    {0x00B0, {{2,5,2,0,0}}},   // °
    {0x00B5, {{0,5,5,6,4}}},   // µ
    {0x00A8, {{0,5,0,0,0}}},   // ¨
    {0x00B4, {{1,2,0,0,0}}},   // ´
    {0x00A1, {{2,0,2,2,2}}},   // ¡
    {0x00BF, {{2,0,2,4,3}}},   // ¿
    {0x00AC, {{0,7,1,0,0}}},   // ¬
    {0x00B7, {{0,0,2,0,0}}},   // ·
    {0x2022, {{0,0,2,0,0}}},   // •
    {0x00A2, {{2,7,4,7,2}}},   // ¢
    {0x00A5, {{5,2,7,2,2}}},   // ¥
    {0x00D8, {{3,5,7,5,6}}}, {0x00F8, {{3,5,7,5,6}}},   // Ø ø
    {0x00C6, {{3,6,7,6,7}}}, {0x00E6, {{3,6,7,6,7}}},   // Æ æ
    {0x0152, {{3,6,7,6,3}}}, {0x0153, {{3,6,7,6,3}}},   // Œ œ
    {0x00AB, {{0,1,4,1,0}}}, {0x00BB, {{0,4,1,4,0}}},   // « »
    {0x2014, {{0,0,7,0,0}}}, {0x2013, {{0,0,7,0,0}}},   // — –
    {kArrowUp, {{2,7,2,2,2}}}, {kArrowDown, {{2,2,2,7,2}}},
    {kArrowLeft, {{2,4,7,4,2}}}, {kArrowRight, {{2,1,7,1,2}}},
};

// Lettres accentuées : lettre de base + accent (rangée du dessus) + cédille éventuelle.
enum Accent : uint8_t { kNone = 0, kAcute = 1, kGrave = 4, kCirc = 2, kDiaer = 5, kRing = 2, kTilde = 3 };
struct Accented { uint32_t cp; char base; uint8_t accent; bool cedilla; };
constexpr Accented kAccented[] = {
    {0xC0,'A',kGrave,false}, {0xC1,'A',kAcute,false}, {0xC2,'A',kCirc,false}, {0xC3,'A',kTilde,false},
    {0xC4,'A',kDiaer,false}, {0xC5,'A',kRing,false},  {0xC7,'C',kNone,true},  {0xC8,'E',kGrave,false},
    {0xC9,'E',kAcute,false}, {0xCA,'E',kCirc,false},  {0xCB,'E',kDiaer,false}, {0xCC,'I',kGrave,false},
    {0xCD,'I',kAcute,false}, {0xCE,'I',kCirc,false},  {0xCF,'I',kDiaer,false}, {0xD1,'N',kTilde,false},
    {0xD2,'O',kGrave,false}, {0xD3,'O',kAcute,false}, {0xD4,'O',kCirc,false}, {0xD5,'O',kTilde,false},
    {0xD6,'O',kDiaer,false}, {0xD9,'U',kGrave,false}, {0xDA,'U',kAcute,false}, {0xDB,'U',kCirc,false},
    {0xDC,'U',kDiaer,false}, {0xDD,'Y',kAcute,false}, {0xFF,'Y',kDiaer,false},
};

struct Glyph { uint8_t accent; Body b; bool cedilla; };

Glyph glyphFor(uint32_t cp) {
    if (cp >= 0x20 && cp < 0x7F) return {0, kAscii[cp - 0x20], false};
    for (const Special& s : kSpecial) if (s.cp == cp) return {0, s.b, false};
    const uint32_t upper = (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) ? cp - 0x20 : cp;
    for (const Accented& a : kAccented)
        if (a.cp == upper || a.cp == cp) return {a.accent, kAscii[a.base - 0x20], a.cedilla};
    if (cp == 0xB2) return {0, kAscii['2' - 0x20], false};
    if (cp == 0xB3) return {0, kAscii['3' - 0x20], false};
    return {0, kAscii['?' - 0x20], false};
}

// Jeu de caractères de l'Atari ST, $80-$FF → Unicode (0 : pas de glyphe).
// [C] Relu glyphe par glyphe sur la police « 8x16 system font » de TOS 1.04 US (en-tête à $FEA922,
// dessins à $FE9922), et recoupé par les tables Keytbl citées en tête.
constexpr uint16_t kAtariHigh[128] = {
    0xC7,0xFC,0xE9,0xE2,0xE4,0xE0,0xE5,0xE7,0xEA,0xEB,0xE8,0xEF,0xEE,0xEC,0xC4,0xC5,   // $80
    0xC9,0xE6,0xC6,0xF4,0xF6,0xF2,0xFB,0xF9,0xFF,0xD6,0xDC,0xA2,0xA3,0xA5,0xDF,0,      // $90
    0xE1,0xED,0xF3,0xFA,0xF1,0xD1,0xAA,0xBA,0xBF,0,0xAC,0,0,0xA1,0xAB,0xBB,            // $A0
    0xE3,0xF5,0xD8,0xF8,0x153,0x152,0xC0,0xC3,0xD5,0xA8,0xB4,0,0,0,0,0,                // $B0
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,                                                   // $C0
    0,0,0,0,0,0,0,0,0,0,0,0,0,0xA7,0,0,                                                // $D0
    0,0xDF,0,0,0,0,0xB5,0,0,0,0,0,0,0,0,0,                                             // $E0
    0,0,0,0,0,0,0,0,0xB0,0,0xB7,0,0,0xB2,0xB3,0,                                       // $F0
};

uint32_t atariToUnicode(uint8_t c) {
    if (c >= 0x20 && c < 0x7F) return c;
    if (c >= 0x80) return kAtariHigh[c - 0x80];
    if (c == 0x01) return '^';        // touches mortes d'EmuTOS (cf. tête du fichier)
    if (c == 0x02) return 0xA8;
    return 0;
}

std::vector<uint32_t> decodeUtf8(const std::string& s) {
    std::vector<uint32_t> out;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
        bool ok = n >= 0 && i + std::size_t(std::max(n, 0)) < s.size();
        uint32_t cp = n == 0 ? c : uint32_t(c & (0x3F >> std::max(n, 0)));
        for (int k = 1; ok && k <= n; ++k) {
            const auto d = static_cast<unsigned char>(s[i + std::size_t(k)]);
            ok = (d & 0xC0) == 0x80;
            cp = (cp << 6) | (d & 0x3Fu);
        }
        out.push_back(ok ? cp : uint32_t('?'));
        i += ok ? std::size_t(n) + 1 : 1;
    }
    return out;
}

// =============================================================================
//  Disposition (quarts de touche ; rangée 0 = fonctions, 1-5 = bloc principal)
// =============================================================================
enum KeyFlags : uint8_t { kLegend = 1, kSticky = 2, kIsoOnly = 4, kUsOnly = 8 };
struct Key { uint8_t sc; uint8_t x, row, w, h; uint8_t flags; const char* label; };
constexpr int kUnits = 94;      // largeur totale : principal 62, curseur 12, pavé 16, deux écarts de 2

constexpr Key kKeys[] = {
    // Rangée des fonctions
    {0x3B,1,0,6,1,0,"F1"}, {0x3C,7,0,6,1,0,"F2"}, {0x3D,13,0,6,1,0,"F3"}, {0x3E,19,0,6,1,0,"F4"},
    {0x3F,25,0,6,1,0,"F5"}, {0x40,31,0,6,1,0,"F6"}, {0x41,37,0,6,1,0,"F7"}, {0x42,43,0,6,1,0,"F8"},
    {0x43,49,0,6,1,0,"F9"}, {0x44,55,0,6,1,0,"F10"},
    // Rangée 1 : Esc 1 … = ` Backspace | Help Undo | ( ) / *
    {0x01, 0,1,4,1,0,"ESC"},
    {0x02, 4,1,4,1,kLegend,nullptr}, {0x03, 8,1,4,1,kLegend,nullptr}, {0x04,12,1,4,1,kLegend,nullptr},
    {0x05,16,1,4,1,kLegend,nullptr}, {0x06,20,1,4,1,kLegend,nullptr}, {0x07,24,1,4,1,kLegend,nullptr},
    {0x08,28,1,4,1,kLegend,nullptr}, {0x09,32,1,4,1,kLegend,nullptr}, {0x0A,36,1,4,1,kLegend,nullptr},
    {0x0B,40,1,4,1,kLegend,nullptr}, {0x0C,44,1,4,1,kLegend,nullptr}, {0x0D,48,1,4,1,kLegend,nullptr},
    {0x29,52,1,4,1,kLegend,nullptr}, {0x0E,56,1,6,1,0,"BKSP"},
    {0x62,64,1,6,1,0,"HELP"}, {0x61,70,1,6,1,0,"UNDO"},
    {0x63,78,1,4,1,0,"("}, {0x64,82,1,4,1,0,")"}, {0x65,86,1,4,1,0,"/"}, {0x66,90,1,4,1,0,"*"},
    // Rangée 2 : Tab Q … ] Delete | Insert ↑ Clr/Home | 7 8 9 -
    {0x0F, 0,2,6,1,0,"TAB"},
    {0x10, 6,2,4,1,kLegend,nullptr}, {0x11,10,2,4,1,kLegend,nullptr}, {0x12,14,2,4,1,kLegend,nullptr},
    {0x13,18,2,4,1,kLegend,nullptr}, {0x14,22,2,4,1,kLegend,nullptr}, {0x15,26,2,4,1,kLegend,nullptr},
    {0x16,30,2,4,1,kLegend,nullptr}, {0x17,34,2,4,1,kLegend,nullptr}, {0x18,38,2,4,1,kLegend,nullptr},
    {0x19,42,2,4,1,kLegend,nullptr}, {0x1A,46,2,4,1,kLegend,nullptr}, {0x1B,50,2,4,1,kLegend,nullptr},
    {0x53,54,2,8,1,0,"DEL"},
    {0x52,64,2,4,1,0,"INS"}, {0x48,68,2,4,1,0,"\x01"}, {0x47,72,2,4,1,0,"CLR"},
    {0x67,78,2,4,1,0,"7"}, {0x68,82,2,4,1,0,"8"}, {0x69,86,2,4,1,0,"9"}, {0x4A,90,2,4,1,0,"-"},
    // Rangée 3 : Control A … ' Return \ | ← ↓ → | 4 5 6 +
    {0x1D, 0,3,7,1,kSticky,"CTRL"},
    {0x1E, 7,3,4,1,kLegend,nullptr}, {0x1F,11,3,4,1,kLegend,nullptr}, {0x20,15,3,4,1,kLegend,nullptr},
    {0x21,19,3,4,1,kLegend,nullptr}, {0x22,23,3,4,1,kLegend,nullptr}, {0x23,27,3,4,1,kLegend,nullptr},
    {0x24,31,3,4,1,kLegend,nullptr}, {0x25,35,3,4,1,kLegend,nullptr}, {0x26,39,3,4,1,kLegend,nullptr},
    {0x27,43,3,4,1,kLegend,nullptr}, {0x28,47,3,4,1,kLegend,nullptr},
    {0x1C,51,3,7,1,0,"RET"}, {0x2B,58,3,4,1,kLegend,nullptr},
    {0x4B,64,3,4,1,0,"\x03"}, {0x50,68,3,4,1,0,"\x02"}, {0x4D,72,3,4,1,0,"\x04"},
    {0x6A,78,3,4,1,0,"4"}, {0x6B,82,3,4,1,0,"5"}, {0x6C,86,3,4,1,0,"6"}, {0x4E,90,3,4,1,0,"+"},
    // Rangée 4 : Shift (ISO : Shift étroit + $60) Z … / Shift | 1 2 3 Enter
    {0x2A, 0,4,9,1,kSticky | kUsOnly,"SHIFT"},
    {0x2A, 0,4,5,1,kSticky | kIsoOnly,"SHFT"}, {0x60, 5,4,4,1,kLegend | kIsoOnly,nullptr},
    {0x2C, 9,4,4,1,kLegend,nullptr}, {0x2D,13,4,4,1,kLegend,nullptr}, {0x2E,17,4,4,1,kLegend,nullptr},
    {0x2F,21,4,4,1,kLegend,nullptr}, {0x30,25,4,4,1,kLegend,nullptr}, {0x31,29,4,4,1,kLegend,nullptr},
    {0x32,33,4,4,1,kLegend,nullptr}, {0x33,37,4,4,1,kLegend,nullptr}, {0x34,41,4,4,1,kLegend,nullptr},
    {0x35,45,4,4,1,kLegend,nullptr}, {0x36,49,4,13,1,kSticky,"SHIFT"},
    {0x6D,78,4,4,1,0,"1"}, {0x6E,82,4,4,1,0,"2"}, {0x6F,86,4,4,1,0,"3"}, {0x72,90,4,4,2,0,"ENT"},
    // Rangée 5 : Alternate Espace Caps Lock | 0 .
    {0x38, 4,5,6,1,kSticky,"ALT"}, {0x39,10,5,40,1,0,"SPACE"}, {0x3A,50,5,6,1,0,"CAPS"},
    {0x70,78,5,8,1,0,"0"}, {0x71,86,5,4,1,0,"."},
};
constexpr int kKeyCount = int(std::size(kKeys));

constexpr int keyIndex(uint8_t sc) {
    for (int i = 0; i < kKeyCount; ++i) if (kKeys[i].sc == sc) return i;
    return 0;
}
constexpr int kInitialCursor = keyIndex(0x1E);    // A (position QWERTY), le cœur du clavier

// Collants : Shift gauche, Shift droit, Control, Alternate.
constexpr uint8_t kStickySc[4] = {0x2A, 0x36, 0x1D, 0x38};
int stickyBit(uint8_t sc) {
    for (int i = 0; i < 4; ++i) if (kStickySc[i] == sc) return 1 << i;
    return 0;
}

// --- Légendes -----------------------------------------------------------------------
// Repli : les tables américaines (celles de TOS 1.04 US relevées en tête), pour un TOS
// dont les tables ne se trouvent pas.
std::array<uint8_t, 128> usTable(bool shifted) {
    std::array<uint8_t, 128> t{};
    auto put = [&t](int at, const char* s) { for (; *s; ++s) t[std::size_t(at++)] = uint8_t(*s); };
    put(0x02, shifted ? "!@#$%^&*()_+" : "1234567890-=");
    put(0x10, shifted ? "QWERTYUIOP{}" : "qwertyuiop[]");
    put(0x1E, shifted ? "ASDFGHJKL:\"~" : "asdfghjkl;'`");
    put(0x2B, shifted ? "|" : "\\");
    put(0x2C, shifted ? "ZXCVBNM<>?" : "zxcvbnm,./");
    return t;
}

struct Legends {
    std::array<uint8_t, 128> norm = usTable(false), shift = usTable(true);
    bool iso = false;       // touche $60 présente
    bool fromRom = false;
};

bool looksLikeKeytbl(const std::vector<uint8_t>& b, std::size_t o) {
    return o + 128 <= b.size() && b[o + 1] == 0x1B && b[o + 0x0E] == 0x08 && b[o + 0x0F] == 0x09 &&
           b[o + 0x1C] == 0x0D && b[o + 0x39] == 0x20;
}

Legends readLegends(const std::vector<uint8_t>& rom, std::size_t from = 0) {
    Legends l;
    for (std::size_t o = from; o + 256 <= rom.size(); ++o) {
        if (!looksLikeKeytbl(rom, o) || !looksLikeKeytbl(rom, o + 128)) continue;
        if (rom[o + 0x02] == rom[o + 128 + 0x02]) continue;   // pas une paire normal/shift
        std::copy_n(rom.begin() + std::ptrdiff_t(o), 128, l.norm.begin());
        std::copy_n(rom.begin() + std::ptrdiff_t(o + 128), 128, l.shift.begin());
        l.fromRom = true;
        break;
    }
    l.iso = l.norm[0x60] != 0;
    return l;
}

// =============================================================================
//  État
// =============================================================================
constexpr int kLongPressFrames = 36;      // L3 tenu ≈ 0,7 s à 50 Hz → aide
unsigned g_pressFrames = 1;
unsigned g_repeatDelay = 18;              // croix tenue : première répétition (≈ 0,36 s)
unsigned g_repeatPeriod = 4;              // puis toutes les 4 trames

constexpr uint32_t bit(unsigned id) { return 1u << id; }

struct State {
    uint8_t open = 0, bottom = 1, cursor = 0;
    enum class Help : uint8_t { Off, Controls, Media, Performance } help = Help::Off;
    uint32_t prev = 0;        // manette brute de la trame précédente (fronts)
    uint32_t swallow = 0;     // boutons cachés au jeu jusqu'à leur relâchement
    uint8_t padKey = 0;       // scancode tenu par la manette
    uint8_t padBtn = 0;       // bouton qui le tient (RETRO_DEVICE_ID_JOYPAD_*) + 1
    uint8_t padHold = 0;      // trames restantes de l'appui minimum
    uint8_t ptrKey = 0;       // scancode tenu par le pointeur
    uint8_t sticky = 0;       // collants armés (bits de kStickySc)
    uint8_t repDir = 0;       // direction tenue (RETRO_DEVICE_ID_JOYPAD_* + 1)
    uint8_t l3Used = 0;       // appui long déjà servi
    uint8_t ptrFlags = 0;     // bit 0 : pressé, bit 1 : deux doigts, bit 2 : capturé
    enum class Shot : uint8_t { Off, Selecting, Release } shot = Shot::Off;
    uint16_t repCount = 0, l3Count = 0;
};

State g;
Legends g_leg;
std::vector<uint32_t> g_keySets;           // jeux de tables de la ROM, vide si les légendes sont imposées
int g_keySet = -1;
OskHost g_host;
bool g_defaultBinding = true;
bool g_pauseOnHelp = true;
int g_lastW = 0, g_lastH = 0;             // dernière image composée (pointeur)
std::vector<uint32_t> g_frame;
std::vector<std::pair<std::string, std::string>> g_controls = {
    {"D-pad", "Joystick (port 1)"},
    {"B", "Fire"},
    {"A", "Jump (up), or Space / Fire (option)"},
    {"Y, Start", "Space"},
    {"X", "Return"},
    {"Select", "Esc"},
    {"L / R", "F1 / F2"},
    {"L2 / R2", "Mouse buttons"},
    {"Right stick", "Mouse"},
    {"R3", "Next disk"},
    {"L3", "On-screen keyboard"},
    {"Hold L3", "This help"},
};

bool visible(const Key& k) {
    if ((k.flags & kIsoOnly) && !g_leg.iso) return false;
    if ((k.flags & kUsOnly) && g_leg.iso) return false;
    return true;
}

void emit(uint8_t sc, bool down) {
    if (g_host.key && sc) g_host.key(sc, down);
}

void setHeld(uint8_t& holder, uint8_t sc) {
    const uint8_t previous = holder;
    if (previous == sc) return;
    const bool alreadyHeld = oskKeyHeld(sc);
    holder = sc;
    if (previous && !oskKeyHeld(previous)) emit(previous, false);
    if (sc && !alreadyHeld) emit(sc, true);
}

void releaseStickies() {
    const uint8_t previous = g.sticky;
    g.sticky = 0;
    for (int i = 0; i < 4; ++i)
        if ((previous & (1 << i)) && !oskKeyHeld(kStickySc[i])) emit(kStickySc[i], false);
}

// Une touche non collante relâchée fait retomber les collants (comme le GUI).
void releaseHeld(uint8_t& holder) {
    if (!holder) return;
    setHeld(holder, 0);
    releaseStickies();
}

void releaseAll() {
    setHeld(g.padKey, 0);
    g.padBtn = g.padHold = 0;
    setHeld(g.ptrKey, 0);
    releaseStickies();
}

// Frappe : collant → bascule (make à l'armement, break au désarmement) ; sinon make,
// tenu par `holder` jusqu'au relâchement de ce qui l'a frappé.
void pressScancode(uint8_t sc, uint8_t& holder) {
    if (const int b = stickyBit(sc)) {
        const bool previous = oskKeyHeld(sc);
        g.sticky ^= uint8_t(b);
        const bool down = oskKeyHeld(sc);
        if (down != previous) emit(sc, down);
        return;
    }
    setHeld(holder, sc);
    if (sc && g.shot == State::Shot::Selecting) {
        g.open = 0;
        g.repDir = 0;
        g.swallow |= g.prev;
        // L'IKBD reçoit le break après une trame émulée, pas en même temps que le make.
        g.shot = State::Shot::Release;
    }
}

// --- Navigation ----------------------------------------------------------------------
// Voisin géométrique : même bande de rangées à gauche/droite (en boucle), rangée la plus
// proche au-dessus/au-dessous, puis centre le plus proche. Calculé à la volée (96 touches).
int neighbour(int from, unsigned dir) {
    const Key& a = kKeys[from];
    const int acx2 = a.x * 2 + a.w;                       // centres doublés (entiers)
    int best = -1;
    long bestScore = 0;
    for (int i = 0; i < kKeyCount; ++i) {
        const Key& b = kKeys[i];
        if (i == from || !visible(b)) continue;
        const int bcx2 = b.x * 2 + b.w;
        const bool overlapRows = b.row < a.row + a.h && a.row < b.row + b.h;
        long score;
        switch (dir) {
        case RETRO_DEVICE_ID_JOYPAD_RIGHT:
            if (!overlapRows) continue;
            score = bcx2 > acx2 ? bcx2 - acx2 : 10000 + bcx2;           // en boucle : le plus à gauche
            break;
        case RETRO_DEVICE_ID_JOYPAD_LEFT:
            if (!overlapRows) continue;
            score = bcx2 < acx2 ? acx2 - bcx2 : 10000 + (1000 - bcx2);   // en boucle : le plus à droite
            break;
        case RETRO_DEVICE_ID_JOYPAD_UP:
            if (b.row + b.h > a.row) continue;
            score = long(a.row - (b.row + b.h)) * 1000 + std::abs(bcx2 - acx2);
            break;
        case RETRO_DEVICE_ID_JOYPAD_DOWN:
            if (b.row < a.row + a.h) continue;
            score = long(b.row - (a.row + a.h)) * 1000 + std::abs(bcx2 - acx2);
            break;
        default: continue;
        }
        if (best < 0 || score < bestScore) { best = i; bestScore = score; }
    }
    return best < 0 ? from : best;
}

void move(unsigned dir) { g.cursor = uint8_t(neighbour(g.cursor, dir)); }

void validateCursor() {
    if (g.cursor >= kKeyCount || !visible(kKeys[g.cursor])) {
        // Shift gauche US ↔ ISO : la touche jumelle, sinon le point de départ.
        int twin = -1;
        if (g.cursor < kKeyCount)
            for (int i = 0; i < kKeyCount; ++i)
                if (kKeys[i].sc == kKeys[g.cursor].sc && visible(kKeys[i])) twin = i;
        g.cursor = uint8_t(twin >= 0 ? twin : kInitialCursor);
    }
}

void closeKeyboard() {
    releaseAll();
    g.open = 0;
    g.shot = State::Shot::Off;
    g.repDir = 0;
    g.swallow |= g.prev;
}

void openHelp(bool on) {
    if (!on && helpOpen()) g.swallow |= g.prev;
    g.help = on ? State::Help::Controls : State::Help::Off;
}

// =============================================================================
//  Dessin
// =============================================================================
constexpr uint32_t rgb(int r, int g_, int b) { return uint32_t(r) << 16 | uint32_t(g_) << 8 | uint32_t(b); }

inline uint32_t mix(uint32_t a, uint32_t b, unsigned t) {   // t/256 de b
    const unsigned u = 256 - t;
    const unsigned r = (((a >> 16) & 0xFF) * u + ((b >> 16) & 0xFF) * t) >> 8;
    const unsigned gg = (((a >> 8) & 0xFF) * u + ((b >> 8) & 0xFF) * t) >> 8;
    const unsigned bb = ((a & 0xFF) * u + (b & 0xFF) * t) >> 8;
    return r << 16 | gg << 8 | bb;
}

struct Canvas {
    uint32_t* px;
    int w, h;
    void fill(int x0, int y0, int x1, int y1, uint32_t c, unsigned alpha) {
        x0 = std::max(x0, 0); y0 = std::max(y0, 0); x1 = std::min(x1, w); y1 = std::min(y1, h);
        for (int y = y0; y < y1; ++y) {
            uint32_t* row = px + std::size_t(y) * std::size_t(w);
            if (alpha >= 256) std::fill(row + x0, row + std::max(x0, x1), c);
            else for (int x = x0; x < x1; ++x) row[x] = mix(row[x], c, alpha);
        }
    }
    void frame(int x0, int y0, int x1, int y1, uint32_t c) {
        fill(x0, y0, x1, y0 + 1, c, 256); fill(x0, y1 - 1, x1, y1, c, 256);
        fill(x0, y0, x0 + 1, y1, c, 256); fill(x1 - 1, y0, x1, y1, c, 256);
    }
};

// Cellule d'un caractère : 4 colonnes (3 + espace) × 7 rangées (accent, corps 5, cédille).
void drawGlyph(Canvas& cv, int x, int y, int sx, int sy, uint32_t cp, uint32_t c) {
    const Glyph gl = glyphFor(cp);
    auto rowBits = [&](int r) -> uint8_t {
        if (r == 0) return gl.accent;
        if (r <= 5) return gl.b.r[r - 1];
        return gl.cedilla ? 2 : 0;
    };
    for (int r = 0; r < 7; ++r) {
        const uint8_t bits = rowBits(r);
        for (int col = 0; col < 3; ++col)
            if (bits & (4 >> col)) cv.fill(x + col * sx, y + r * sy, x + (col + 1) * sx, y + (r + 1) * sy, c, 256);
    }
}

void drawDriveBadges(Canvas& cv, const std::array<char, 2>& drives) {
    const int scale = std::clamp(std::min(cv.w / 96, cv.h / 200), 1, 3);
    if (cv.w < 28 * scale || cv.h < 14 * scale) return;
    for (int drive = 0; drive < 2; ++drive) {
        const char status = drives[drive];
        if (!status) continue;
        const int x = cv.w - (26 - 12 * drive) * scale, y = 2 * scale;
        const uint32_t color = status == 'R' ? rgb(110, 230, 160)
                             : status == 'W' ? rgb(255, 115, 115)
                             : status == 'M' ? rgb(255, 210, 115) : rgb(195, 205, 215);
        cv.fill(x, y, x + 11 * scale, y + 10 * scale, rgb(16, 20, 28), 256);
        drawGlyph(cv, x + 2 * scale, y + 2 * scale, scale, scale, 'A' + drive, rgb(240, 244, 250));
        drawGlyph(cv, x + 6 * scale, y + 2 * scale, scale, scale, status, color);
    }
}

int textWidth(std::size_t n, int sx) { return n ? int(n) * 4 * sx - sx : 0; }

// Écrit au plus ce qui tient dans `maxW` pixels.
void drawText(Canvas& cv, int x, int y, int sx, int sy, const std::vector<uint32_t>& s, uint32_t c,
              int maxW = 1 << 30) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (textWidth(i + 1, sx) > maxW) break;
        drawGlyph(cv, x + int(i) * 4 * sx, y, sx, sy, s[i], c);
    }
}

std::vector<uint32_t> ascii(const char* s) {
    std::vector<uint32_t> v;
    for (; *s; ++s) {
        const auto c = static_cast<unsigned char>(*s);
        v.push_back(c == 1 ? kArrowUp : c == 2 ? kArrowDown : c == 3 ? kArrowLeft : c == 4 ? kArrowRight : c);
    }
    return v;
}

// Géométrie du panneau : échelle entière selon la trame, panneau de 72 rangées
// virtuelles (ligne d'état, fonctions, 5 rangées), en haut ou en bas.
struct Geo { int sx, sy, x0, kbW, top; };
constexpr int kPanelRows = 72;

Geo geometry(int w, int h) {
    Geo o{};
    o.sx = std::max(1, w / 320);
    o.sy = std::max(1, h / 200);
    o.x0 = 2 * o.sx;
    o.kbW = std::max(kUnits, w - 4 * o.sx);
    o.top = g.bottom ? std::max(0, h - kPanelRows * o.sy) : 0;
    return o;
}

struct Box { int x0, y0, x1, y1; };
// Touches de fonction : parallélogrammes penchés à droite. Décalage de la ligne y, en pixels.
int slantAt(const Geo& o, const Key& k, const Box& b, int y) {
    if (k.row != 0) return 0;
    const int h = b.y1 - b.y0;
    return 3 * o.sx - ((y - b.y0) * 6 * o.sx + (h - 1) / 2) / (h - 1);
}
Box keyBox(const Geo& o, const Key& k) {
    const int rowY = k.row == 0 ? 9 : 21 + (k.row - 1) * 10;
    Box b;
    b.x0 = o.x0 + k.x * o.kbW / kUnits;
    b.x1 = o.x0 + (k.x + k.w) * o.kbW / kUnits - o.sx;
    b.y0 = o.top + rowY * o.sy;
    b.y1 = b.y0 + (k.h * 10 - 1) * o.sy;
    return b;
}

std::vector<uint32_t> keyLabel(const Key& k) {
    if (!(k.flags & kLegend)) return ascii(k.label);
    const bool shifted = (g.sticky & 3) != 0;
    uint8_t c = (shifted ? g_leg.shift : g_leg.norm)[k.sc & 127];
    uint32_t cp = atariToUnicode(c);
    if (!cp) cp = atariToUnicode((shifted ? usTable(true) : usTable(false))[k.sc & 127]);
    if (cp >= 'a' && cp <= 'z') cp -= 0x20;            // capitales, comme les touches
    return cp ? std::vector<uint32_t>{cp} : std::vector<uint32_t>{};
}

void drawKeyboard(Canvas& cv) {
    const Geo o = geometry(cv.w, cv.h);
    cv.fill(0, o.top, cv.w, o.top + kPanelRows * o.sy, rgb(14, 16, 28), 176);
    const auto status = ascii("A/B TYPE  Y SPACE  X RETURN  L SHIFT  R MOVE  START HELP  SELECT CLOSE");
    drawText(cv, o.x0, o.top + 1 * o.sy, o.sx, o.sy, status, rgb(190, 196, 214), o.kbW);
    for (int i = 0; i < kKeyCount; ++i) {
        const Key& k = kKeys[i];
        if (!visible(k)) continue;
        const Box b = keyBox(o, k);
        const bool cur = i == g.cursor;
        const bool held = (g.padKey == k.sc && g.padKey) || (g.ptrKey == k.sc && g.ptrKey) ||
                          (stickyBit(k.sc) & g.sticky);
        uint32_t fill = rgb(70, 74, 96), text = rgb(240, 240, 244);
        unsigned alpha = 200;
        if (held) { fill = cur ? rgb(255, 150, 40) : rgb(90, 175, 255); text = 0; alpha = 256; }
        else if (cur) { fill = rgb(250, 205, 60); text = 0; alpha = 256; }
        const uint32_t edge = cur ? rgb(255, 255, 255) : rgb(150, 156, 182);
        if (k.row == 0) {
            for (int y = b.y0; y < b.y1; ++y) {
                const int s = slantAt(o, k, b, y);
                const bool cap = y == b.y0 || y == b.y1 - 1;
                cv.fill(b.x0 + s, y, b.x1 + s, y + 1, cap ? edge : fill, cap ? 256 : alpha);
                if (!cap) { cv.fill(b.x0 + s, y, b.x0 + s + 1, y + 1, edge, 256); cv.fill(b.x1 + s - 1, y, b.x1 + s, y + 1, edge, 256); }
            }
        } else {
            cv.fill(b.x0, b.y0, b.x1, b.y1, fill, alpha);
            cv.frame(b.x0, b.y0, b.x1, b.y1, edge);
        }
        const auto label = keyLabel(k);
        const int inner = b.x1 - b.x0 - 2;
        std::size_t n = label.size();
        while (n > 0 && textWidth(n, o.sx) > inner) --n;   // tronquée si la touche est étroite
        const int tx = b.x0 + (b.x1 - b.x0 - textWidth(n, o.sx)) / 2;
        const int ty = b.y0 + ((b.y1 - b.y0) - 7 * o.sy) / 2;
        drawText(cv, tx, ty, o.sx, o.sy, std::vector<uint32_t>(label.begin(), label.begin() + std::ptrdiff_t(n)), text);
    }
}

void drawHelp(Canvas& cv) {
    const int sx = std::max(1, cv.w / 320), sy = std::max(1, cv.h / 200);
    cv.fill(0, 0, cv.w, cv.h, rgb(8, 10, 22), 238);
    OskInfo info;
    if (g_host.info) info = g_host.info();
    struct Line { std::string a, b; uint32_t color; };
    const uint32_t title = rgb(255, 205, 60), head = rgb(120, 190, 255), body = rgb(228, 230, 236),
                   dim = rgb(160, 164, 180);
    std::vector<Line> lines;
    lines.push_back({std::string("NeoST ") + NEOST_VERSION_STR + " - help", "", title});
    lines.push_back({info.machine + (info.tos.empty() ? "" : " - " + info.tos), "", body});
    lines.push_back({info.media.empty() ? "No media" : info.media, "", body});
    lines.push_back({"", "", body});
    lines.push_back({"Joypad", "", head});
    for (const auto& [k, v] : g_controls) lines.push_back({k, v, body});
    lines.push_back({"", "", body});
    lines.push_back({"On-screen keyboard", "", head});
    lines.push_back({"D-pad", "Move (held: repeat)", body});
    lines.push_back({"A or B", "Type the key (held while held)", body});
    lines.push_back({"Y / X", "Space / Return", body});
    lines.push_back({"L / R", "Shift (sticky) / keyboard at top or bottom", body});
    lines.push_back({"Select, L3", "Close", body});
    lines.push_back({"Touch, click", "Type the key; two fingers open the keyboard", body});
    lines.push_back({"", "", body});
    lines.push_back({oskPaused() ? "Paused. X: media, Y: performance, B: back"
                                 : "Running. X: media, Y: performance, B: back", "", dim});
    const int pitch = std::max(7, std::min(8, (cv.h / sy - 4) / int(lines.size())));
    const int x = 6 * sx, col2 = x + 15 * 4 * sx;
    int y = 2 * sy;
    for (const Line& l : lines) {
        if (y + 7 * sy > cv.h) break;
        drawText(cv, x, y, sx, sy, decodeUtf8(l.a), l.color, (l.b.empty() ? cv.w - 2 * x : col2 - x - 4 * sx));
        if (!l.b.empty()) drawText(cv, col2, y, sx, sy, decodeUtf8(l.b), dim, cv.w - col2 - x);
        y += pitch * sy;
    }
}

void drawMediaMenu(Canvas& cv) {
    const int sx = std::max(1, cv.w / 320), sy = std::max(1, cv.h / 200);
    const int x = 6 * sx, width = cv.w - 2 * x;
    constexpr int rowHeight = 10;
    cv.fill(0, 0, cv.w, cv.h, rgb(8, 10, 22), 238);
    auto label = [&](int row, const std::string& value, uint32_t color) {
        drawText(cv, x, row * sy, sx, sy, decodeUtf8(value), color, width);
    };
    const unsigned rows = unsigned(std::max(0, (cv.h / sy - 52) / rowHeight));
    const MediaMenu menu = g_host.mediaMenu ? g_host.mediaMenu(rows) : MediaMenu{};
    const uint32_t title = rgb(255, 205, 60), normal = rgb(228, 230, 236);
    label(3, std::string("Media - Drive ") + menu.drive, title);
    label(15, !menu.available ? "Paused. No drive available" :
              menu.open ? "Paused. Tray open" : "Paused. Tray closed", normal);
    label(27, "Up/Down: select (tray open)  A: open/close", normal);
    label(37, "Y: drive A/B  X: help  B: resume", normal);
    for (std::size_t i = 0; i < menu.labels.size(); ++i)
        label(49 + int(i) * rowHeight, (i == menu.selected ? "> " : "  ") + menu.labels[i],
              i == menu.selected ? title : normal);
}

void drawPerformance(Canvas& cv) {
    const int sx = std::max(1, cv.w / 320), sy = std::max(1, cv.h / 200);
    const int x = 6 * sx, width = cv.w - 2 * x;
    cv.fill(0, 0, cv.w, cv.h, rgb(8, 10, 22), 238);
    auto label = [&](int row, const std::string& value, uint32_t color = rgb(228, 230, 236)) {
        drawText(cv, x, row * sy, sx, sy, decodeUtf8(value), color, width);
    };
    label(3, "Performance - host time", rgb(255, 205, 60));
    label(15, "Paused. Y: help  B: resume");
    const auto stats = g_host.performance ? g_host.performance() : PerformanceInfo{};
    if (!stats.enabled) {
        label(32, "Enable Performance counters in Video.");
        return;
    }
    auto window = [](PerformanceInfo::Window w) {
        if (!w.count) return std::string("no samples");
        return std::to_string(w.mean) + " us avg, " + std::to_string(w.peak) + " us peak ("
             + std::to_string(w.count) + " calls)";
    };
    auto latest = [](std::optional<int64_t> us) {
        return us ? std::to_string(*us) + " us" : std::string("-");
    };
    label(32, "Displayed: " + window(stats.displayed));
    label(44, "Hidden: " + window(stats.hidden));
    label(66, "Last reset: " + latest(stats.reset));
    label(78, "Last state save: " + latest(stats.save));
    label(90, "Last state restore: " + latest(stats.restore));
}

void drawTiming(Canvas& cv, const std::string& timing) {
    const int scale = cv.h >= 400 ? 2 : 1;
    const int width = textWidth(timing.size(), scale);
    if (width + 8 * scale > cv.w || cv.h < 14 * scale) return;
    const int y = cv.h - 12 * scale;
    cv.fill(2 * scale, y, width + 6 * scale, y + 10 * scale, rgb(16, 20, 28), 256);
    drawText(cv, 4 * scale, y + 2 * scale, scale, scale, ascii(timing.c_str()), rgb(240, 244, 250));
}

}  // namespace

// =============================================================================
//  API
// =============================================================================
void oskToggle() {
    if (g.shot == State::Shot::Release) return;
    if (g.open) closeKeyboard();
    else { g.open = 1; validateCursor(); }
}

void oskOneShotToggle() {
    if (g.shot == State::Shot::Release) return;
    if (g.open && g.shot == State::Shot::Selecting) {
        closeKeyboard();
        return;
    }
    releaseAll();
    openHelp(false);
    g.open = 1;
    g.shot = State::Shot::Selecting;
    validateCursor();
}

void helpToggle() { openHelp(!helpOpen()); }
bool oskOpen() { return g.open != 0; }
bool helpOpen() { return g.help != State::Help::Off; }
void oskUseDefaultBinding(bool on) {
    if (g_defaultBinding != on) {
        g.l3Count = 0;
        g.l3Used = 0;
    }
    g_defaultBinding = on;
}
void oskSetHost(const OskHost& host) { g_host = host; }
void oskSetHelpControls(std::vector<std::pair<std::string, std::string>> lines) { g_controls = std::move(lines); }
void oskSetPauseOnHelp(bool on) { g_pauseOnHelp = on; }
void oskSetTiming(unsigned pressFrames, unsigned repeatDelay, unsigned repeatPeriod) {
    g_pressFrames = std::clamp(pressFrames, 1u, 71u);
    g_repeatDelay = std::min(repeatDelay, 180u);
    g_repeatPeriod = std::clamp(repeatPeriod, 1u, 180u);
}
bool oskPaused() {
    return g.help == State::Help::Media || g.help == State::Help::Performance
        || (helpOpen() && g_pauseOnHelp) || g.shot == State::Shot::Selecting;
}

void oskReset(const std::vector<uint8_t>& rom) {
    g = State{};
    g_lastW = g_lastH = 0;
    g.cursor = uint8_t(kInitialCursor);
    g_leg = readLegends(rom);
    g_keySets = findKeyTables(rom);
    g_keySet = -1;
    validateCursor();
}

void oskFollowTos(const std::vector<uint8_t>& rom, uint32_t romBase, const std::vector<uint8_t>& ram) {
    if (g_keySets.size() < 2) return;
    const int active = activeKeyTables(g_keySets, romBase, ram.data(), ram.size());
    if (active < 0 || active == g_keySet) return;
    g_keySet = active;
    g_leg = readLegends(rom, g_keySets[std::size_t(active)]);
    validateCursor();
}

bool oskSetLegends(const std::vector<uint8_t>& rom) {
    const Legends legends = readLegends(rom);
    if (!legends.fromRom) return false;
    g_leg = legends;
    g_keySets.clear();
    validateCursor();
    return true;
}

void oskForgetHeld() {
    g.padKey = g.padBtn = g.padHold = g.ptrKey = g.sticky = 0;
    if (g.shot == State::Shot::Release) g.shot = State::Shot::Off;
}

bool oskKeyHeld(uint8_t sc) {
    return sc && (sc == g.padKey || sc == g.ptrKey || (g.sticky & stickyBit(sc)));
}

OskFilter oskInput(uint32_t pad, retro_input_state_t input) {
    OskFilter out;
    if (g.shot == State::Shot::Release && !g.padHold) {
        releaseAll();
        g.shot = State::Shot::Off;
    }
    const uint32_t pressed = pad & ~g.prev;
    const uint32_t released = g.prev & ~pad;
    g.prev = pad;   // avant les bascules : closeKeyboard masque ce qui est tenu MAINTENANT

    // Liaison par défaut : L3 bref (au relâchement) = clavier ; L3 tenu = aide.
    if (g_defaultBinding) {
        constexpr uint32_t l3 = bit(RETRO_DEVICE_ID_JOYPAD_L3);
        if ((pad & l3) && ((pressed & l3) || g.l3Count)) {
            if (g.l3Count < 0xFFFF) ++g.l3Count;
            if (g.l3Count == kLongPressFrames && !g.l3Used) { g.l3Used = 1; openHelp(!helpOpen()); }
        }
        if (released & l3) {
            if (g.l3Count && !g.l3Used) {
                if (helpOpen()) openHelp(false);
                else oskToggle();
            }
            g.l3Count = 0;
            g.l3Used = 0;
        }
    }

    // Pointeur (toucher, souris de RetroArch) : local, cf. « Pourquoi l'état est sérialisé ».
    if (input) {
        const bool down = input(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED) != 0;
        const bool two = down && input(0, RETRO_DEVICE_POINTER, 1, RETRO_DEVICE_ID_POINTER_PRESSED) != 0;
        const bool was = g.ptrFlags & 1, wasTwo = g.ptrFlags & 2;
        bool capture = g.ptrFlags & 4;
        if (g_defaultBinding && two && !wasTwo) { oskToggle(); capture = true; }
        else if (down && !was) {
            if (helpOpen()) { openHelp(false); capture = true; }
            else if (g.open && g_lastW > 0 && g_lastH > 0) {
                const int px = input(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X);
                const int py = input(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y);
                const int x = int((int64_t(px) + 0x7FFF) * g_lastW / 0xFFFF);
                const int y = int((int64_t(py) + 0x7FFF) * g_lastH / 0xFFFF);
                const Geo o = geometry(g_lastW, g_lastH);
                if (y >= o.top && y < o.top + kPanelRows * o.sy) {
                    capture = true;    // le panneau entier : un toucher à côté d'une touche ne clique pas le GEM
                    for (int i = 0; i < kKeyCount; ++i) {
                        const Box b = keyBox(o, kKeys[i]);
                        const int s = slantAt(o, kKeys[i], b, y);
                        if (!visible(kKeys[i]) || x < b.x0 + s || x >= b.x1 + s || y < b.y0 || y >= b.y1) continue;
                        g.cursor = uint8_t(i);
                        pressScancode(kKeys[i].sc, g.ptrKey);
                        break;
                    }
                }
            }
        }
        if (!down) {
            releaseHeld(g.ptrKey);
            capture = false;
        }
        // Un contact reçu par le clavier ou l'aide reste capturé jusqu'à son
        // relâchement, même si le panneau a été fermé entre-temps.
        const bool track = g.open || helpOpen() || capture;
        g.ptrFlags = uint8_t((track && down ? 1 : 0) | (two ? 2 : 0) | (capture ? 4 : 0));
        out.pointerOwned = capture;
    } else {
        releaseHeld(g.ptrKey);
        g.ptrFlags = 0;
    }

    // Bouton relâché : sa touche aussi, même aide ouverte (ouverte pendant une frappe,
    // l'aide avalait le relâchement et la touche restait tenue).
    if (g.padBtn && !g.padHold && !(pad & bit(g.padBtn - 1u))) {
        releaseHeld(g.padKey);
        g.padBtn = 0;
    }
    if (helpOpen()) {
        constexpr uint32_t back = bit(RETRO_DEVICE_ID_JOYPAD_B) | bit(RETRO_DEVICE_ID_JOYPAD_START) |
                                  bit(RETRO_DEVICE_ID_JOYPAD_SELECT);
        if (pressed & back) openHelp(false);
        else if (g.help == State::Help::Performance) {
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_Y)) openHelp(true);
        } else if (g.help == State::Help::Controls && (pressed & bit(RETRO_DEVICE_ID_JOYPAD_Y))) {
            g.help = State::Help::Performance;
        } else if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_X))
            g.help = g.help == State::Help::Controls ? State::Help::Media : State::Help::Controls;
        else if (g.help == State::Help::Controls && (pressed & bit(RETRO_DEVICE_ID_JOYPAD_A)))
            openHelp(false);
        else if (g.help == State::Help::Media && g_host.mediaAction) {
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_A)) g_host.mediaAction(MediaAction::ToggleTray);
            else if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_Y)) g_host.mediaAction(MediaAction::ToggleDrive);
            else if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_UP)) g_host.mediaAction(MediaAction::Previous);
            else if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_DOWN)) g_host.mediaAction(MediaAction::Next);
        }
        out.pad = 0;
    } else if (g.open) {
        // Croix : un pas au front, puis répétition tant qu'elle est tenue.
        unsigned dir = 0, heldDir = 0;
        for (unsigned d : {RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT,
                           RETRO_DEVICE_ID_JOYPAD_RIGHT}) {
            if (pressed & bit(d)) dir = d + 1;
            else if (pad & bit(d)) heldDir = d + 1;
        }
        if (!dir && g.repDir && (released & bit(g.repDir - 1u))) dir = heldDir;
        if (dir) { move(dir - 1); g.repDir = uint8_t(dir); g.repCount = 0; }
        else if (g.repDir && (pad & bit(g.repDir - 1u))) {
            if (g_repeatDelay && g.repCount < g_repeatDelay + g_repeatPeriod) ++g.repCount;
            if (g_repeatDelay && (g.repCount == g_repeatDelay || g.repCount >= g_repeatDelay + g_repeatPeriod)) {
                move(g.repDir - 1u);
                // Garder la phase dans une fenêtre bornée, même après un appui très long.
                g.repCount = uint16_t(g_repeatDelay);
            }
        } else g.repDir = 0;
        // Frappe : A/B la touche du curseur, Y Espace, X Return ; tenue tant que le bouton l'est.
        for (unsigned b : {RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_Y,
                           RETRO_DEVICE_ID_JOYPAD_X}) {
            if (!(pressed & bit(b))) continue;
            const uint8_t sc = b == RETRO_DEVICE_ID_JOYPAD_Y ? 0x39 : b == RETRO_DEVICE_ID_JOYPAD_X ? 0x1C
                                                                    : kKeys[g.cursor].sc;
            pressScancode(sc, g.padKey);
            if (!stickyBit(sc)) {
                g.padBtn = uint8_t(b + 1);
                g.padHold = uint8_t(g_pressFrames);
            }
            if (!g.open) break;
        }
        if (g.open) {
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_L)) pressScancode(0x2A, g.padKey);
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_R)) g.bottom ^= 1;
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_START)) openHelp(true);
            if (pressed & bit(RETRO_DEVICE_ID_JOYPAD_SELECT)) closeKeyboard();
        }
        out.pad = 0;
    } else {
        out.pad = pad & ~g.swallow;
        if (g_defaultBinding) out.pad &= ~bit(RETRO_DEVICE_ID_JOYPAD_L3);
    }
    g.swallow &= pad;      // un bouton relâché redevient au jeu
    if (g.open || helpOpen()) out.pad = 0;
    out.busy = g.padKey || g.ptrKey || g.sticky;
    if (g.padHold) --g.padHold;
    return out;
}

const uint32_t* composeOverlay(const uint32_t* src, std::size_t pitchPixels, int w, int h,
                               const std::array<char, 2>& driveBadges, const std::string& timing) {
    if (w <= 0 || h <= 0) return nullptr;
    g_lastW = w;
    g_lastH = h;
    if (!g.open && !helpOpen() && !driveBadges[0] && !driveBadges[1] && timing.empty()) return nullptr;
    g_frame.resize(std::size_t(w) * std::size_t(h));
    for (int y = 0; y < h; ++y)
        std::memcpy(g_frame.data() + std::size_t(y) * std::size_t(w), src + std::size_t(y) * pitchPixels,
                    std::size_t(w) * sizeof(uint32_t));
    Canvas cv{g_frame.data(), w, h};
    if (g.help == State::Help::Media) drawMediaMenu(cv);
    else if (g.help == State::Help::Performance) drawPerformance(cv);
    else if (helpOpen()) drawHelp(cv);
    else {
        if (g.open) drawKeyboard(cv);
        else if (!timing.empty()) drawTiming(cv, timing);
        drawDriveBadges(cv, driveBadges);
    }
    return g_frame.data();
}

// --- État : « LROSK2\0 » + 24 octets, petit-boutiste -----------------------------------
namespace {
constexpr char kTag[8] = "LROSK2";
constexpr char kLegacyTag[8] = "LROSK1";
void put16(uint8_t* p, uint16_t v) { p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); }
void put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8 * i)); }
uint16_t get16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
uint32_t get32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
}  // namespace

void oskSave(uint8_t* out) {
    std::memcpy(out, kTag, 8);
    uint8_t* p = out + 8;
    p[0] = g.open; p[1] = uint8_t(g.help); p[2] = g.bottom; p[3] = g.cursor;
    put32(p + 4, g.prev);
    put32(p + 8, g.swallow);
    p[12] = g.padKey; p[13] = g.padBtn; p[14] = g.ptrKey; p[15] = g.sticky;
    p[16] = g.repDir; p[17] = uint8_t((g.padHold << 1) | g.l3Used);
    p[18] = g.ptrFlags; p[19] = uint8_t(g.shot);
    put16(p + 20, g.repCount);
    put16(p + 22, g.l3Count);
}

bool oskLoad(const uint8_t* in) {
    const bool current = in && std::memcmp(in, kTag, 8) == 0;
    if (!current && (!in || std::memcmp(in, kLegacyTag, 8) != 0)) {
        // Ancien état ou état sans bloc : clavier fermé, rien de tenu (l'Atari de l'état
        // ne tient rien du clavier virtuel). Aucune touche envoyée.
        const uint8_t bottom = g.bottom;
        g = State{};
        g.bottom = bottom;
        g.cursor = uint8_t(kInitialCursor);
        validateCursor();
        return false;
    }
    const uint8_t* p = in + 8;
    g.open = p[0] ? 1 : 0;
    g.help = current && p[1] == uint8_t(State::Help::Media) ? State::Help::Media
           : current && p[1] == uint8_t(State::Help::Performance) ? State::Help::Performance
           : p[1] ? State::Help::Controls : State::Help::Off;
    g.bottom = p[2] ? 1 : 0; g.cursor = p[3];
    g.prev = get32(p + 4);
    g.swallow = get32(p + 8);
    g.padKey = p[12] & 0x7F; g.padBtn = p[13]; g.ptrKey = p[14] & 0x7F; g.sticky = p[15] & 0x0F;
    g.repDir = p[16]; g.l3Used = p[17] & 1; g.ptrFlags = p[18] & 7;
    g.padHold = current && g.padKey ? std::min<uint8_t>(p[17] >> 1, 71) : 0;
    g.shot = (p[19] == uint8_t(State::Shot::Selecting) && g.open) ||
             (p[19] == uint8_t(State::Shot::Release) && !g.open)
             ? State::Shot(p[19]) : State::Shot::Off;
    g.repCount = get16(p + 20);
    if (g_repeatDelay && g.repCount >= g_repeatDelay)
        g.repCount = uint16_t(g_repeatDelay + (g.repCount - g_repeatDelay) % g_repeatPeriod);
    g.l3Count = get16(p + 22);
    if (g.padBtn > RETRO_DEVICE_ID_JOYPAD_R3 + 1) g.padBtn = 0;
    if (g.repDir > RETRO_DEVICE_ID_JOYPAD_RIGHT + 1) g.repDir = 0;
    validateCursor();
    return true;
}

}  // namespace neost::lr
