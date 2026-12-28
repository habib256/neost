// =============================================================================
//  UiCommon.hpp — briques d'interface partagées entre main.cpp et les pages.
//
//  Extrait de main.cpp lors de son découpage : les pictogrammes et le bouton à
//  icône seule servaient à la fois à la barre de menus, aux fenêtres de débogage
//  et aux pages de configuration, donc ils ne pouvaient rester `static` dans une
//  seule TU.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

// --- Pictogrammes Font Awesome 5 Free Solid (fonts/fa-solid-900.ttf, fusionnés dans
// la police ImGui — cf. chargement dans main()). Chaînes UTF-8 des codepoints FA de la
// zone à usage privé. À préfixer à un libellé : ICON_FA_REDO " Reset".
#define ICON_FA_MUSIC         "\xef\x80\x81"   // U+F001 — page MIDI
#define ICON_FA_STAR          "\xef\x80\x85"
#define ICON_FA_POWER_OFF     "\xef\x80\x91"
#define ICON_FA_HISTORY       "\xef\x87\x9a"   // U+F1DA — retour dans le temps
#define ICON_FA_REDO          "\xef\x80\x9e"
#define ICON_FA_VOLUME_OFF    "\xef\x80\xa6"
#define ICON_FA_VOLUME_DOWN   "\xef\x80\xa7"
#define ICON_FA_VOLUME_UP     "\xef\x80\xa8"
#define ICON_FA_VOLUME_MUTE   "\xef\x9a\xa9"
#define ICON_FA_ADJUST        "\xef\x81\x82"
#define ICON_FA_EJECT         "\xef\x81\x92"
#define ICON_FA_LOCK          "\xef\x80\xa3"
#define ICON_FA_LOCK_OPEN     "\xef\x8f\x81"
#define ICON_FA_PRINT         "\xef\x80\xaf"   // U+F02F print — fenêtre de l'imprimante
#define ICON_FA_WARNING       "\xef\x81\xb1"   // U+F071 exclamation-triangle — CPU halté (A42)
#define ICON_FA_INFO_CIRCLE   "\xef\x81\x9a"   // U+F05A info-circle — ROM choisie avec la machine
#define ICON_FA_HDD           "\xef\x82\xa0"
#define ICON_FA_FOLDER_OPEN   "\xef\x81\xbc"
#define ICON_FA_SAVE          "\xef\x83\x87"
#define ICON_FA_BOLT          "\xef\x83\xa7"
#define ICON_FA_DESKTOP       "\xef\x84\x88"
#define ICON_FA_GLOBE         "\xef\x82\xac"   // U+F0AC — langue du TOS
#define ICON_FA_GAMEPAD       "\xef\x84\x9b"
#define ICON_FA_KEYBOARD      "\xef\x84\x9c"
#define ICON_FA_SERVER        "\xef\x88\xb3"
#define ICON_FA_CLONE         "\xef\x89\x8d"
#define ICON_FA_MICROCHIP     "\xef\x8b\x9b"
#define ICON_FA_SIGN_OUT_ALT  "\xef\x8b\xb5"
#define ICON_FA_COMPACT_DISC  "\xef\x94\x9f"
// Keep the window ID used by existing ImGui layouts.
inline constexpr char kDiskLibraryWindowTitle[] = ICON_FA_COMPACT_DISC " Disk Library###" ICON_FA_SAVE " Floppies";
#define ICON_FA_MEMORY        "\xef\x94\xb8"
#define ICON_FA_PALETTE       "\xef\x94\xbf"
#define ICON_FA_FIRE          "\xef\x81\xad"   // U+F06D fire — carte de chaleur des accès mémoire
#define ICON_FA_TIMES         "\xef\x80\x8d"
#define ICON_FA_PLUS          "\xef\x81\xa7"
#define ICON_FA_BUG           "\xef\x86\x88"
#define ICON_FA_PLAY          "\xef\x81\x8b"
#define ICON_FA_PAUSE         "\xef\x81\x8c"
#define ICON_FA_STEP_FORWARD  "\xef\x81\x91"
#define ICON_FA_EXPAND        "\xef\x81\xa5"
// Engrenage U+F013 : la plage 0xf000-0xf8ff chargée dans la police le couvre déjà.
#define ICON_FA_COG           "\xef\x80\x93"
// WiFi U+F1EB (page Network) : même plage de police.
#define ICON_FA_WIFI          "\xef\x87\xab"
// Clé U+F084 (page Dongles) : même plage de police.
#define ICON_FA_KEY           "\xef\x82\x84"

#define ICON_FA_VIDEO         "\xef\x80\xbd"   // U+F03D
#define ICON_FA_STOP          "\xef\x81\x8d"   // U+F04D
#define ICON_FA_CAMERA        "\xef\x80\xb0"   // U+F030
#define ICON_FA_HOME          "\xef\x80\x95"   // U+F015
#define ICON_FA_COMMENT       "\xef\x81\xb5"   // U+F075
#define ICON_FA_HEART         "\xef\x80\x84"   // U+F004
#define ICON_FA_SEARCH        "\xef\x80\x82"   // U+F002
#define ICON_FA_CHECK_CIRCLE  "\xef\x81\x98"   // U+F058
#define ICON_FA_QUESTION      "\xef\x81\x99"   // U+F059
#define ICON_FA_EXCHANGE      "\xef\x8d\xa2"   // U+F362
#define ICON_FA_LAYER_GROUP   "\xef\x97\xbd"   // U+F5FD
#define ICON_FA_TERMINAL      "\xef\x84\xa0"   // U+F120
#define ICON_FA_COLUMNS       "\xef\x83\x9b"   // U+F0DB
#define ICON_FA_LINK          "\xef\x83\x81"   // U+F0C1
#define ICON_FA_BRUSH         "\xef\x87\xbc"   // U+F1FC
// Éditeur de dessin (gui/PaintEditor) : ses outils.
#define ICON_FA_PENCIL_ALT    "\xef\x8c\x83"   // U+F303
#define ICON_FA_ERASER        "\xef\x84\xad"   // U+F12D
#define ICON_FA_SLASH         "\xef\x9c\x95"   // U+F715 — ligne
#define ICON_FA_VECTOR_SQUARE "\xef\x97\x8b"   // U+F5CB — rectangle
#define ICON_FA_FILL_DRIP     "\xef\x95\xb6"   // U+F576 — remplissage
#define ICON_FA_EYEDROPPER    "\xef\x87\xbb"   // U+F1FB — pipette
#define ICON_FA_UNDO          "\xef\x83\xa2"   // U+F0E2
#define ICON_FA_CROSSHAIRS    "\xef\x81\x9b"   // U+F05B
#define ICON_FA_SEARCH_PLUS   "\xef\x80\x8e"   // U+F00E
#define ICON_FA_SEARCH_MINUS  "\xef\x80\x90"   // U+F010
#define ICON_FA_TH            "\xef\x80\x8a"   // U+F00A — grille
#define ICON_FA_COMPRESS      "\xef\x81\xa6"   // U+F066 — ajuster à la fenêtre

// Titres des fenêtres d'information : l'identifiant ImGui suit « ### » et ne change pas avec le texte.
inline constexpr char kRomsWindowTitle[]      = ICON_FA_MICROCHIP " ROMs###roms";
inline constexpr char kLevelsWindowTitle[]    = ICON_FA_LAYER_GROUP " Emulation levels (LLE / HLE)###levels";
inline constexpr char kShortcutsWindowTitle[] = ICON_FA_QUESTION " Keyboard shortcuts###shortcuts";
inline constexpr char kAboutWindowTitle[]     = ICON_FA_INFO_CIRCLE " About NeoST###about";
inline constexpr char kStatesWindowTitle[]    = ICON_FA_HISTORY " Saved states###states";
inline constexpr char kRewindWindowTitle[]    = ICON_FA_HISTORY " Rewind###rewind";
inline constexpr char kProfilerWindowTitle[]  = ICON_FA_BOLT " Profiler###profiler";
inline constexpr char kMessagesWindowTitle[]  = ICON_FA_INFO_CIRCLE " Messages###messages";
inline constexpr char kCodeWheelWindowTitle[] = ICON_FA_KEY " Code wheel###codewheel";
inline constexpr char kWelcomeWindowTitle[]   = "Welcome###welcome";
inline constexpr char kThanksWindowTitle[]    = ICON_FA_HEART " Thank you###thanks";
inline constexpr char kPaintWindowTitle[]     = ICON_FA_BRUSH " Paint editor###paint";

// Première ouverture d'une fenêtre flottante : au milieu. Avant ImGui::Begin.
void centerOnce();
// Bouton à ICÔNE SEULE, infobulle au survol. Renvoie true au clic.
bool IconButton(const char* icon, const char* tooltip);
