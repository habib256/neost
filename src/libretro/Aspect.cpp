// =============================================================================
//  Aspect.cpp — cf. Aspect.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/Aspect.hpp"

namespace neost::lr {

// Horloges « pixels carrés » d'un téléviseur 4:3 : la fréquence d'échantillonnage pour
// laquelle un pixel est aussi large qu'une ligne de l'image ENTRELACÉE est haute.
// [E] 14,75 MHz en 625/50 et 12 3/11 MHz (SMPTE 244M) en 525/59,94, relevés dans le
//     Lurker's Guide (lurkertech.com, « Square and Non-Square Pixels » et « Non-Square
//     Pixel Aspect Ratio Derivation », consultés le 2026-12-02) ; ni la norme SMPTE 244M
//     ni une recommandation UIT n'ont été relues ici. Tranché par : la norme, puis une
//     capture d'un ST branché en Péritel sur un téléviseur 4:3 (rapport largeur/hauteur
//     de la zone active 320 × 200, attendu ≈ 1,47 à 50 Hz et ≈ 1,23 à 60 Hz).
constexpr double kSquareHz625 = 14750000.0;
constexpr double kSquareHz525 = 12000000.0 + 3000000.0 / 11.0;

double tvPixelAspect(double pixelHz, bool sixtyHz) {
    // Largeur d'un pixel en « pixels carrés » de la norme : carré / horloge. Hauteur :
    // une ligne du ST, non entrelacée, couvre deux lignes de l'image entrelacée.
    return ((sixtyHz ? kSquareHz525 : kSquareHz625) / pixelHz) / 2.0;
}

float stAspect(const AspectInput& in, AspectMode mode) {
    if (in.rectW <= 0 || in.rectH <= 0) return 4.0f / 3.0f;
    if (mode == AspectMode::Square) return float(in.rectW) / float(in.rectH);
    if (mode == AspectMode::FourThree) return 4.0f / 3.0f;
    // Mono 71 Hz (tampon de plus de 300 lignes : SM124 seulement, jamais un téléviseur),
    // TT et Falcon : règle moniteur.
    const bool tv = mode != AspectMode::Monitor && in.stFamily && in.bufferH <= 300;
    if (!tv) {
        const float sx = in.scaleX > 0 ? float(in.scaleX) : (in.bufferW <= 480 ? 2.0f : 1.0f);
        const float sy = in.scaleY > 0 ? float(in.scaleY) : (in.bufferH <= 300 ? 2.0f : 1.0f);
        return (float(in.rectW) * sx * in.crtWidth) / (float(in.rectH) * sy);
    }
    // Horloge des pixels du tampon : basse résolution 8 MHz, moyenne 16 MHz (tampon de
    // 640 de large). Le tampon de NeoST garde un point par pixel de la résolution
    // (src/core/Shifter.hpp, width()). [E] Basse résolution : 4 plans, un mot de chaque
    // plan pour 16 pixels toutes les 16 périodes de 8 MHz, soit un pixel par cycle du
    // 68000 (320 pixels en 40 µs sur une ligne de 64 µs) ; moyenne, le double. Affirmé ici
    // d'après le modèle du Shifter, sans fiche relue. Tranché par : la documentation
    // Atari du Shifter (horloge pixel) ou une capture du signal vidéo.
    const double pixelHz = in.cpuHz * (in.bufferW > 480 ? 2.0 : 1.0);
    const bool ntsc = mode == AspectMode::TvNtsc || (mode == AspectMode::Tv && in.sixtyHz);
    return float(double(in.rectW) * tvPixelAspect(pixelHz, ntsc) * in.crtWidth / double(in.rectH));
}

}  // namespace neost::lr
