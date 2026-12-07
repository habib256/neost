// =============================================================================
//  Osk.hpp — Clavier virtuel du ST et écran d'aide du cœur libretro.
//
//  Le cœur libretro n'a ni fenêtre ni ImGui : le clavier est DESSINÉ dans une copie
//  de la trame avant video_refresh (jamais dans le tampon du Shifter), et piloté par
//  la manette du joueur 1, la souris ou le toucher (RETRO_DEVICE_POINTER). Les touches
//  qu'il produit passent par Machine::keyEvent, le chemin du clavier hôte.
//
//  Ce module ne connaît ni Machine ni la session de l'adaptateur : l'adaptateur lui
//  donne un rappel de touche et un rappel d'informations (oskSetHost), lui passe la
//  manette brute à chaque trame (oskInput) et lui confie l'image (oskCompose).
//
//  ⚠ Déterminisme — choix documenté dans Osk.cpp, « Pourquoi l'état est sérialisé ».
//  En bref : TOUT ce qui décide d'une touche du ST (ouvert/fermé, curseur, touches
//  tenues, modificateurs collants, compteurs de répétition, manette de la trame
//  précédente, aide et pause) voyage dans un bloc de 32 octets en fin d'état
//  (oskSave / oskLoad). Seul le DESSIN est un état de spectateur.
//
//  Interface en anglais ; commentaires en français (CLAUDE.md).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "libretro/libretro.h"

namespace neost::lr {

// --- Bascules publiques (liaison choisie par l'adaptateur) ----------------------------
// À appeler depuis retro_run (avant oskInput de préférence), sur un FRONT d'entrée
// rejouable : une bascule déclenchée par un front calculé contre un état NON sérialisé
// (padPrev de l'adaptateur) ne se rejoue pas sous retour arrière du netplay — cf.
// Osk.cpp. Les boutons tenus au moment de la fermeture sont masqués au jeu jusqu'à
// leur relâchement (pas d'Échap fantôme en refermant le clavier avec Select).
void oskToggle();
void oskOneShotToggle();
void helpToggle();
bool oskOpen();
bool helpOpen();

// Liaison par défaut : L3 bref = clavier, L3 tenu (~0,6 s) = aide ; deux doigts posés
// ensemble = clavier. Le lot qui refait la liaison des boutons peut la couper.
void oskUseDefaultBinding(bool on);

// --- Branchement par l'adaptateur -----------------------------------------------------
struct OskInfo {
    std::string machine;   // « Atari STE »
    std::string tos;       // « EmuTOS FR, 50 Hz »
    std::string media;     // « A: Bubble Ghost (1/2) »
    bool paused = false;   // rempli par le module
};
struct OskHost {
    void (*key)(uint8_t scancode, bool down) = nullptr;   // → Machine::keyEvent
    OskInfo (*info)() = nullptr;                          // lu seulement aide ouverte
};
void oskSetHost(const OskHost& host);

// Lignes « commande — effet » de l'écran d'aide. Par défaut, la liaison actuelle de
// l'adaptateur ; le lot qui refait la liaison les remplace.
void oskSetHelpControls(std::vector<std::pair<std::string, std::string>> lines);

// Option « Pause while help is shown ».
void oskSetPauseOnHelp(bool on);
// Trames d'entrée du frontend. Un délai nul désactive la répétition de la croix.
void oskSetTiming(unsigned pressFrames, unsigned repeatDelay, unsigned repeatPeriod);

// Nouveau contenu (ou nouvelle Machine) : clavier fermé, rien de tenu, légendes relues
// dans la ROM du TOS (tables Keytbl, cf. Osk.cpp). Aucun événement envoyé.
void oskReset(const std::vector<uint8_t>& rom);
// Remplace les légendes par les tables d'une autre ROM reconnue.
bool oskSetLegends(const std::vector<uint8_t>& rom);

// Remise sous tension : l'IKBD a tout oublié, le clavier virtuel aussi (sans événement).
void oskForgetHeld();

// Une touche tenue par le pointeur, la manette ou un modificateur collant.
bool oskKeyHeld(uint8_t scancode);

// --- Par trame ----------------------------------------------------------------------
struct OskFilter {
    uint32_t pad = 0;          // boutons du joueur 1 laissés au jeu
    bool pointerOwned = false; // pointeur/souris pris par le clavier ou l'aide
    bool busy = false;         // une touche tenue : pas de trames accélérées
};
// `pad` : RetroPad brut du joueur 1 (bits RETRO_DEVICE_ID_JOYPAD_*). `input` sert à lire
// RETRO_DEVICE_POINTER (port 0) ; nul : pas de pointeur.
OskFilter oskInput(uint32_t pad, retro_input_state_t input);

// Émulation suspendue (aide ouverte, option de pause).
bool oskPaused();

// Image : `src` pointe le premier pixel du cadre (XRGB8888), `pitchPixels` la largeur du
// tampon. Rend une copie avec le clavier ou l'aide par-dessus (pitch = w pixels), ou
// nullptr quand rien n'est à dessiner — l'adaptateur envoie alors le tampon tel quel.
const uint32_t* oskCompose(const uint32_t* src, std::size_t pitchPixels, int w, int h);

// --- État (fin du tampon de retro_serialize) ---------------------------------------
constexpr std::size_t kOskStateBytes = 32;    // « LROSK2\0 » + 24 octets
void oskSave(uint8_t* out);                   // kOskStateBytes octets
// Relit un bloc ; faux (et clavier fermé, rien de tenu) s'il est absent ou étranger.
bool oskLoad(const uint8_t* in);

}  // namespace neost::lr
