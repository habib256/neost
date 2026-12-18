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

#include "imgui.h"

struct App;
struct ConfigUi;

inline constexpr int kStateSlots = 10;

std::string stateSlotPath(const App& A, int slot);
// Un état refusé parce qu'il vient d'une autre machine : vrai si son emplacement sait laquelle, et que ce n'est pas celle-ci.
bool        stateNeedsOtherSetup(const App& A, int slot);
std::string stateSetupPath(const App& A, int slot);
std::string stateSlotSummary(const App& A, int slot);     // « 1040 STE, closure.msa »
void        drawStateSwitch(App& A, ConfigUi& ui);        // la question, quand A.stateSwitchSlot >= 0
void        noteStateSaved(App& A, int slot);             // image et texte, après une sauvegarde réussie
void        drawStatesWindow(App& A);                     // pose A.saveSlotReq et A.loadSlotReq
// Écran de l'Atari tel qu'on le voit, en PNG. `maxWidth` : réduit d'un facteur entier ; 0 = taille réelle.
bool        writeScreenPng(App& A, const std::string& path, int maxWidth = 0);
std::string userFileBase(const App& A, const char* dir);
// Dossier « name » à côté de neost.cfg (créé), sous harnais dans le dossier temporaire du harnais.
std::string userFolder(const App& A, const char* name);    // « …/recordings/closure-20261213-141500 », sans extension
// Vignette d'une disquette de la bibliothèque, par chemin.
std::string mediaPicturePath(const App& A, const std::string& media);
void        autoMediaPicture(App& A);                     // une fois par tour : image de la disquette après une minute de jeu
void        forgetMediaPicture();                         // le fichier a changé : le relire
bool        mediaPicture(const App& A, const std::string& media, ImTextureID& tex, int& w, int& h);
std::string takeScreenshot(App& A);                       // chemin écrit, vide si l'écriture a échoué
