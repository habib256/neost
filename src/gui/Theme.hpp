// =============================================================================
//  Theme — couleurs, formes et échelle de l'interface, posées à un seul endroit.
//
//  Règle de couleur : l'accent dit « actif » (coché, sélectionné, en cours), jamais « décoratif ». Vert, orange et
//  rouge gardent leur sens partout : prêt, à savoir, manque ou danger. Les fenêtres lisent theme::palette().
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <string>

#include "imgui.h"

namespace theme {

struct Palette {
    ImVec4 accent, accentDim, ok, warn, danger, info, text, dim, line, ledOff;
};

struct Accent { const char* id; const char* label; };
const Accent* accents(std::size_t& count);
std::size_t   accentIndex(const std::string& id);      // 0 (défaut) si inconnu

// Renvoie le nouveau zoom au relâchement du curseur, sinon 0.
float zoomSlider(float scale);

// Repart d'un style neuf : ScaleAllSizes est cumulatif. Entre deux trames.
void           apply(const std::string& accentId, float scale);
const Palette& palette();

// Briques communes.
void heading(const char* text);                         // titre de groupe discret
void chip(const char* text, const ImVec4& color);       // pastille : niveau, état
void led(bool on, const ImVec4& color);                 // voyant, suivi sur la même ligne
void dimWrapped(const char* fmt, ...) IM_FMTARGS(1);    // prose secondaire, à la largeur de la fenêtre
bool tooltip(const char* text);                         // sur le dernier élément, même grisé
// Selectable d'un texte venu de l'utilisateur (symbole, nom de fichier) : ImGui prend « ## »
// d'un libellé pour le début de l'identifiant et masque la suite. Texte alors tracé à part.
bool selectableText(const char* text, bool selected = false);

}  // namespace theme
