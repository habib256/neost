// =============================================================================
//  Framing.hpp — Région de CONTENU de la trame courante : le cœur du ZOOM
//  ADAPTATIF, extrait de main.cpp (stContentRegion) pour être partagé.
//
//  Trois consommateurs : le kiosk (viewport GL), la fenêtre « Atari ST Screen »
//  du bureau (UV d'image), et le plein écran du frontend WASM (UV + taille
//  intrinsèque du canvas). La règle est la même partout ; seule la façon de
//  l'appliquer diffère — c'est exactement la frontière modèle/rendu.
//
//  Cadrages francs, jamais au pixel (→ zéro saccade) :
//   · Défaut (99 % des jeux) : cadre FIXE sur la ZONE ACTIVE (rectangle net donné
//     par le matériel — activeTop/activeHeight), qui ne bouge JAMAIS. Un champ
//     d'étoiles, un fond noir : rien ne fait « respirer » le zoom.
//   · Overscan : quand la Glue signale une bordure retirée, on cadre sur ce qu'elle
//     AFFICHE vraiment — étendue verticale live, et largeur élargie aux bordures
//     latérales SEULEMENT si elles débordent sur une part significative des lignes.
//     Hystérésis (latch ~0,6 s) + rétention de l'UNION des étendues vues pendant le
//     latch : le cadre ne rétrécit jamais en cours de scène. Une bordure haute ou
//     basse noire ne compte pas. Si seuls les 8 rangs voisins de la zone active
//     sont utilisés, on ne garde que cette marge de 8 lignes.
//
//  ⚠ CE QUE LA RÈGLE PRÉCÉDENTE RATAIT (corrigé le 2026-09-02). Elle ne connaissait
//  que deux cas — « zone active » ou « buffer entier » — et décidait des DEUX sur un
//  signal unique, `bordersOpen()`, qui est vrai dès qu'une bordure HAUTE, BASSE ou
//  LATÉRALE bouge. Conséquence sur Enchanted Land, qui n'ouvre que le haut : le cadre
//  passait à 416 px de large pour une image qui n'en occupe que 320 → zoom 1,3× trop
//  petit et deux bandes noires ; et son cas « bordure haute seule » remontait le cadre
//  de 2 lignes en gardant la hauteur active, ce qui ROGNAIT les 2 dernières lignes de
//  l'image (29 sur l'étalon overscan_top, qui dessine vraiment dans sa bordure haute).
//  Les mesures qui ont tranché sont dans le CHANGELOG ; l'instrument est
//  `NEOST_FRAMING_DIAG=1` sur neost-headless.
//
//  À appeler UNE fois par trame RENDUE : l'hystérésis se compte en trames.
//  Les latches vivent dans un FramingLatch tenu par l'appelant (2026-11-24) : ils
//  étaient des statiques de fonction, qu'un nouveau jeu dans le même processus
//  (libretro : retro_load_game après retro_unload_game, docs/LIBRETRO.md) héritait
//  de la session précédente. Le GUI garde UN latch pour tout le processus, si bien
//  qu'un aller-retour bureau ⇄ kiosk ne réinitialise toujours pas l'hystérésis.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include "core/MachineType.hpp"

class Shifter;

namespace neost {

// Rectangle de contenu en pixels du tampon présenté, bord droit et bas exclus.
struct ContentRegion { int x = 0, y = 0, w = 0, h = 0; };

// Hystérésis du cadrage (cf. Framing.cpp). Un par affichage ; reset() pour repartir
// à froid (nouveau jeu, nouvelle machine).
struct FramingLatch {
    int  overscanLatch = 0;   // trames de maintien restantes, bordure ouverte (haut ou bas)
    int  openStreak = 0;      // trames CONSÉCUTIVES à bordure ouverte (cf. kAttack)
    int  latchTop = 0, latchBot = 0;   // étendue verticale retenue, relative au haut de ST-LOW
    bool latchWide = false;   // largeur RETENUE : buffer entier ?
    bool updateOverscan(bool open);   // maintien du cadre entre deux ouvertures
    void reset() { *this = FramingLatch{}; }
};

ContentRegion stContentRegion(const Shifter& sh, FramingLatch& latch);

// Facteurs d'aspect de l'image présentée : un point du tampon couvre sx × sy points d'un
// écran de 640 × 400 (moniteur monochrome, VGA). Règle commune du GUI, de la borne, du web,
// de l'APK et du cœur libretro.
void displayScale(const Shifter& sh, int& sx, int& sy);

// Moniteur couleur SC1224. [B] Atari, « Atari Monitor Summary Specifications », 14 mai 1986, p. PDF 2 (sha256 b543f7c7…),
// à 60 Hz : image active réglée en usine à 210 × 150 mm, soit 1,40, contre 210 × 131 mm (1,60) pour le SM124. Une ligne
// y est donc 8/7 plus haute que ne le dit displayScale.
// Même hauteur de ligne à 50 Hz : la rampe verticale a une pente fixe. [B] Schéma du SC1224, dossier Atari France, p. PDF 18
// et 19 (sha256 d47ade41…) : la synchro n'entre que dans l'oscillateur d'IC701 ; la rampe se charge par des composants fixes, sans
// commutation 50/60 Hz. Reste [F] la linéarité en bas de l'écran, où les 50 Hz vont plus loin.
// Les captures et les enregistrements gardent des pixels entiers, sans cet étirement.
constexpr float kSc1224Ratio = 210.0f / 150.0f;
constexpr float kSquareRatio = 320.0f / 200.0f;        // pixels carrés, et image du SM124
constexpr float kSc1224LineStretch = kSquareRatio / kSc1224Ratio;
constexpr float kRatioMin = 1.20f, kRatioMax = 1.80f;  // bornes du réglage du bureau

// Formes proposées par le bureau : largeur / hauteur de la zone active 320 × 200.
// Téléviseurs 4:3 : horloge « pixels carrés » de la norme (14,75 MHz en 625 lignes, 12 3/11 en 525) sur celle du ST,
// [B] TVP5146 Data Manual SLES084C tableau 2-2, et la même incertitude [F] que libretro/Aspect.cpp, qui fait le calcul.
struct PictureShape { const char* label; float ratio; const char* tip; };
inline constexpr PictureShape kPictureShapes[] = {
    {"Atari SC1224 monitor",  kSc1224Ratio, "Atari's own color monitor, as set at the factory (default)"},
    {"NTSC television",       1.224f,       "A 4:3 television on a 60 Hz ST"},
    {"4:3",                   4.0f / 3.0f,  "The 320x200 picture fills a 4:3 screen exactly"},
    {"PAL television",        1.471f,       "A 4:3 television on a 50 Hz ST"},
    {"In between",            1.50f,        "Halfway between the SC1224 and square pixels"},
    {"Square pixels",         kSquareRatio, "Same width and height for every pixel, as on the monochrome SM124"},
    {"Wide 16:9",             16.0f / 9.0f, "Fills a wide screen; stretched, no Atari monitor looked like this"},
};

// Vrai pour l'image couleur d'un ST, Mega ST, STE ou Mega STE, la seule dont la forme se règle.
bool pictureShapeApplies(const Shifter& sh, MachineType machine);
// Étirement vertical de l'image présentée, d'après la forme voulue (SC1224 par défaut) ; 1 en mono, TT et Falcon.
float lineStretch(const Shifter& sh, MachineType machine, float ratio = kSc1224Ratio);

}  // namespace neost
