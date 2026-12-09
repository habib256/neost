// =============================================================================
//  StKeyboardLayout — disposition du clavier du ST pour la fenêtre « Keyboard ».
//
//  Table PURE (ni ImGui, ni GLFW, ni Machine) : une entrée par touche, avec son
//  scancode IKBD, sa case en quarts de touche, sa légende et son nom anglais.
//  Séparée de KeyboardWindow.cpp pour que neost-selftest la verrouille
//  (tests/stkeyboard_layout_logic.cpp) : la fenêtre précédente posait ses zones
//  sur une image qui ne montrait que huit touches de fonction, libellées
//  F1-F6, F9, F10 ; F7 ($41) et F8 ($42) n'y existaient pas, et aucun test ne
//  lisait la table (2026-12-08).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstddef>
#include <cstdint>

namespace neost::stkbd {

struct Key {
    uint8_t sc;          // scancode « make » de l'IKBD
    uint8_t x, row;      // colonne en quarts de touche ; rangée 0 = fonctions, 1-5 = blocs
    uint8_t w, h;        // largeur en quarts de touche, hauteur en rangées
    bool sticky;         // Shift, Control, Alternate : un clic arme, le suivant relâche
    const char* label;   // légende gravée (clavier américain, sans Shift)
    const char* name;    // nom complet, pour l'infobulle
};

// Largeur totale en quarts de touche : principal 62, curseur 12, pavé 16, deux écarts de 2.
constexpr int kUnits = 94;
constexpr int kRows  = 6;

const Key* keys();
std::size_t keyCount();

} // namespace neost::stkbd
