// =============================================================================
//  TosLanguage.hpp — langue du TOS chargé et clavier qui va avec.
//
//  Trois sources, toutes dans la machine émulée :
//   · le pays de l'en-tête (os_conf >> 1), pour un TOS d'une seule langue ;
//   · la NVRAM et le témoin _AKP, pour TOS 4, qui les contient toutes (pays 127) ;
//   · les tables de clavier de la ROM : le caractère de chaque touche, tel que ce TOS le tape.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/MachineType.hpp"
#include "core/TosChoice.hpp"

class Bus;

namespace neost {

constexpr int kMultilingualTos = 127;       // os_conf >> 1 de TOS 4

// Tables de clavier d'une image TOS : adresse dans l'image de chaque jeu de trois tables de 128 octets
// (sans Shift, avec Shift, avec Caps Lock), indexées par scancode.
std::vector<uint32_t> findKeyTables(const std::vector<uint8_t>& rom);

// Jeu en service. TOS et EmuTOS gardent en RAM les trois adresses que rend Keytbl (XBIOS 16) : le jeu dont le
// triplet s'y trouve. -1 : aucun (démarrage en cours) et plusieurs jeux possibles.
int activeKeyTables(const std::vector<uint32_t>& sets, uint32_t romBase, const uint8_t* ram, std::size_t ramSize);

// Légende d'une touche en UTF-8 : le caractère sans Shift et celui avec. Une lettre n'a que sa majuscule (`shift` vide).
// Les deux vides : la touche ne tape rien avec ce TOS.
struct KeyLegend { std::string base, shift; };
KeyLegend keyLegend(const std::vector<uint8_t>& rom, uint32_t set, uint8_t scancode);

// Le clavier de ce TOS (et la langue de TOS 4) se choisit dans la NVRAM : TOS 4, et EmuTOS de 512 Ko sur TT et Falcon.
bool keyboardInNvram(const TosInfo& t, MachineType m);

// Pays du texte et du clavier du TOS qui tourne (numéros de os_conf >> 1), -1 si inconnu.
int tosTextCountry(const Bus& bus);
int tosKeyboardCountry(const Bus& bus);

const char* languageName(int country);      // « French », « English (UK) »
const char* languageCode(int country);      // « FR », « UK »
const char* keyboardName(int country);      // « AZERTY », « QWERTZ », « QWERTY »

// Langues offertes pour `m` par les images `infos`, TOS d'Atari puis EmuTOS, chaque famille triée par pays. Pour une
// langue, l'image de la version la plus proche de `cur`, à défaut celle d'origine du modèle.
struct LanguageChoice {
    int  country = 0;
    int  image = -1;                        // indice dans `infos`
    bool emuTos = false;
    bool nvram = false;                     // à écrire dans la NVRAM (keyboardInNvram)
    bool keyboardOnly = false;              // clavier traduit, menus en anglais
    int  keyboard = 0;                      // pays du clavier (TOS 4.00 : toujours le clavier américain)
};
std::vector<LanguageChoice> languageChoices(MachineType m, const TosInfo* cur, const std::vector<TosInfo>& infos);

}  // namespace neost
