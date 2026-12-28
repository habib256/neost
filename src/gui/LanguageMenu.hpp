// =============================================================================
//  LanguageMenu.hpp — langue du TOS et de son clavier, dans la barre d'outils.
//
//  Le menu, à droite de celui du modèle, liste les langues que les images TOS et EmuTOS de roms/ (et du roms/ de
//  l'utilisateur) offrent au modèle en marche. Le choix change d'image, ou écrit la NVRAM quand le TOS contient toutes les
//  langues (TOS 4). Le clavier suit : celui de l'hôte (StKeys) et la fenêtre « Keyboard ».
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <string>
#include <vector>

#include "core/TosLanguage.hpp"

struct App;
class Machine;

struct LanguageMenu {
    std::vector<neost::LanguageChoice> choices;
    std::vector<std::string>           paths;     // image de chaque choix
    std::vector<neost::TosInfo>        infos;     // en-tête de chaque choix
};
// Relue quand la machine ou sa ROM change, ou si `rescan`.
const LanguageMenu& languageMenu(App& A, bool rescan = false);

// Pays du texte du TOS en marche ; pendant le démarrage de TOS 4, celui de la NVRAM.
int currentLanguage(Machine& m);
// Écrit la langue et le clavier dans la NVRAM (TT, Falcon). Faux sans NVRAM.
bool storeNvramLanguage(Machine& m, int country);

// Le menu déroulant. Rend l'indice du choix cliqué, -1 sinon ; `openRoms` : la dernière ligne a été choisie.
int drawLanguageCombo(App& A, float width, bool preview, bool& openRoms);
float languageComboWidth();
