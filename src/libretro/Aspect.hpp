// =============================================================================
//  Aspect.hpp — Rapport d'aspect annoncé au frontend (option « Aspect ratio »).
//
//  Modes liés au matériel :
//   · Moniteur (défaut) : celle du bureau (src/gui/StScreenView.cpp). Un pixel de basse
//     résolution vaut 2 × 2 pixels mono ; zone active basse, moyenne et mono donnent le
//     même 1,6. [F] Convention : un moniteur SC1224 se règle à la main (amplitudes
//     horizontale et verticale), il n'a pas d'aspect qui fasse foi. Tranché par : la
//     mesure d'un SC1224 réglé d'usine (largeur et hauteur de la zone active).
//   · Téléviseur automatique, PAL ou NTSC : un téléviseur 4:3 a une géométrie fixée par sa norme. Le pixel du ST
//     y prend la largeur que donne son horloge face à l'horloge « pixels carrés » de la
//     norme, et chaque ligne du ST (non entrelacée) la hauteur de deux lignes de l'image
//     entrelacée. D'où un aspect différent à 50 et à 60 Hz (TODO « Rapport d'aspect selon
//     la cadence »).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

namespace neost::lr {

enum class AspectMode { Monitor, Tv, TvPal, TvNtsc, Square, FourThree };

struct AspectInput {
    int  rectW = 0, rectH = 0;      // cadre envoyé (pixels du tampon)
    int  bufferW = 0, bufferH = 0;  // tampon du Shifter
    bool sixtyHz = false;           // trame de 263 lignes (norme 525/60) plutôt que 313
    bool stFamily = true;           // ST, STE, Mega : faux sur TT et Falcon (règle moniteur)
    double cpuHz = 8021247.0;       // horloge du 68000 (quartz / 4)
    float crtWidth = 1.0f;          // correction de largeur des modes moniteur et TV
    int  scaleX = 0, scaleY = 0;    // neost::displayScale ; 0 = règle des dimensions du tampon
};

// Rapport largeur / hauteur de l'image envoyée.
float stAspect(const AspectInput& in, AspectMode mode);

// Rapport d'aspect d'un pixel du tampon sur un téléviseur (largeur / hauteur), pour le
// banc et la doc. `pixelHz` : horloge des pixels du tampon.
double tvPixelAspect(double pixelHz, bool sixtyHz);

}  // namespace neost::lr
