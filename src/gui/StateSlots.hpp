// =============================================================================
//  StateSlots — les emplacements d'états : l'état rapide (0) et neuf autres, avec image, date et contenu.
//
//  Un emplacement = trois fichiers : l'état, son image (.png) et une ligne de texte (.txt). Les deux derniers ne
//  servent qu'à l'affichage : perdus, l'état se recharge quand même.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>

struct App;

inline constexpr int kStateSlots = 10;

std::string stateSlotPath(const App& A, int slot);
void        noteStateSaved(App& A, int slot);             // image et texte, après une sauvegarde réussie
void        drawStatesWindow(App& A);                     // pose A.saveSlotReq et A.loadSlotReq
// Écran de l'Atari tel qu'on le voit, en PNG. `maxWidth` : réduit d'un facteur entier ; 0 = taille réelle.
bool        writeScreenPng(App& A, const std::string& path, int maxWidth = 0);
std::string takeScreenshot(App& A);                       // chemin écrit, vide si l'écriture a échoué
