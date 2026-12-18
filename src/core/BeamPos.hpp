// =============================================================================
//  BeamPos.hpp — où en est le faisceau, vu par le débogueur (Machine::beamPosition).
//
//  Lecture seule : rien ici ne touche au timing émulé. Sur ST, STE et Mega ST/STE, la
//  ligne et le cycle viennent de la grille de la trame courante, celle que lit aussi le
//  compteur vidéo (Shifter::beamPos) : (horloge − début de trame) ÷ cycles par ligne.
//  Une ligne dure 512 cycles à 50 Hz, 508 à 60 Hz, 224 en haute résolution :
//    [D] Hatari src/includes/video.h:47-48 @ 36a8acf0 (CYCLES_PER_LINE_50HZ 512, _60HZ 508) ;
//    [D] MiSTery gstmcu/hdl/gstmcu.v:796-816 @ a00deb5 : compteur horizontal `hsc` à
//        2 MHz (m2clock_en_p, 4 cycles CPU), rechargé à 127 depuis 0 (PAL) ou 1 (NTSC),
//        soit 128 ou 127 positions : 512 ou 508 cycles.
//  La fenêtre affichée est la géométrie NOMINALE de la trame (Shifter::Geometry : début
//  et fin de Display-Enable, première ligne affichée) ; une bordure ouverte par le
//  programme n'y figure pas — l'inspecteur d'écran le dira ligne à ligne.
//
//  TT et Falcon : la ligne seulement, celle que la machine a commencée (grille HBL ; le
//  VIDEL donne la longueur de chaque ligne sur Falcon). Le cycle dans la ligne n'y est
//  pas affiché : ses phases sont en partie [F] (cf. Shifter.cpp, configureTtFrame, et
//  docs/FALCON_BRINGUP.md), on n'invente rien.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>

namespace neost {

struct BeamPosition {
    bool     valid = false;      // faux : aucune trame commencée
    bool     hasCycle = false;   // le cycle dans la ligne a un sens (ST, STE, Mega)
    int      line = 0;           // ligne de la trame, 0 = celle de la VBL
    int      cycle = 0;          // cycle CPU (8 MHz) dans la ligne, si hasCycle
    int      cyclesPerLine = 0;  // 512 / 508 / 224 (ST) ; ligne du modèle sinon
    int      linesPerFrame = 0;  // 313 / 263 / 501 (ST)
    int      firstDisplayLine = 0, displayLines = 0;   // fenêtre verticale nominale
    int      deStart = 0, deEnd = 0;                    // fenêtre horizontale nominale (cycles)
    uint64_t frames = 0;         // trames finies depuis la création de la machine (hors état)
};

enum class BeamZone { Display, Horizontal, Vertical, Unknown };

// Zone du faisceau : affichée, bordure gauche ou droite et retour de ligne, bordure haute
// ou basse et retour de trame. Sans cycle (TT, Falcon), seule la verticale est dite.
inline BeamZone beamZone(const BeamPosition& b) {
    if (!b.valid || b.displayLines <= 0) return BeamZone::Unknown;
    if (b.line < b.firstDisplayLine || b.line >= b.firstDisplayLine + b.displayLines) return BeamZone::Vertical;
    if (!b.hasCycle) return BeamZone::Display;
    if (b.cycle < b.deStart || b.cycle >= b.deEnd) return BeamZone::Horizontal;
    return BeamZone::Display;
}

inline const char* beamZoneName(BeamZone z) {
    switch (z) {
        case BeamZone::Display:    return "display";
        case BeamZone::Horizontal: return "side border";
        case BeamZone::Vertical:   return "top/bottom border";
        default:                   return "";
    }
}

}  // namespace neost
