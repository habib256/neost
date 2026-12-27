// =============================================================================
//  Aspect.cpp — cf. Aspect.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "libretro/Aspect.hpp"

#include "core/Framing.hpp"

namespace neost::lr {

// Horloges « pixels carrés » d'un téléviseur 4:3 : la fréquence d'échantillonnage pour
// laquelle un pixel est aussi large qu'une ligne de l'image ENTRELACÉE est haute.
// [B] Texas Instruments, TVP5146 Data Manual, SLES084C, août 2007, p. PDF 27, tableau 2-2,
//     « Square sampling » : 14,75 MHz en 625 lignes (944 points par ligne, 768 utiles) et
//     12,2727 MHz en 525 lignes (780 et 640). 12 3/11 : valeur exacte, déduite de
//     780 × 15,73426 kHz. La norme SMPTE 244M n'a pas été relue.
// [F] Rapport vu sur un téléviseur. Tranché par : une capture d'un ST branché en Péritel sur un
//     téléviseur 4:3 (rapport largeur/hauteur de la zone active 320 × 200, attendu ≈ 1,47
//     à 50 Hz et ≈ 1,23 à 60 Hz).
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
        const float line = in.stFamily && in.bufferH <= 300 ? neost::kSc1224LineStretch : 1.0f;
        return (float(in.rectW) * sx * in.crtWidth) / (float(in.rectH) * sy * line);
    }
    // Horloge des pixels du tampon : basse résolution 8 MHz, moyenne 16 MHz (tampon de
    // 640 de large). Le tampon de NeoST garde un point par pixel de la résolution
    // (src/core/Shifter.hpp, width()). [D-RTL] MiSTery gstmcu/hdl/gstshifter.v:190-195,252-255
    // et shifter_video.v:56-66 @ 4a6db7cc. Le diviseur autorise un pixel tous les
    // quatre coups de clk32 en basse résolution, tous les deux en moyenne.
    // L'indice de palette a respectivement quatre et deux bits.
    const double pixelHz = in.cpuHz * (in.bufferW > 480 ? 2.0 : 1.0);
    const bool ntsc = mode == AspectMode::TvNtsc || (mode == AspectMode::Tv && in.sixtyHz);
    return float(double(in.rectW) * tvPixelAspect(pixelHz, ntsc) * in.crtWidth / double(in.rectH));
}

}  // namespace neost::lr
