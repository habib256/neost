//  MouseScale.hpp — Mise à l'échelle du delta de la souris HÔTE vers l'IKBD.
//
//  La souris du ST est mécanique, ~200 points par pouce, sans accélération réglable
//  au TOS ; une souris moderne (1600 à 8000 dpi) envoie jusqu'à 40 fois plus de pas.
//  Le curseur « Emulated mouse speed » (page Input) divise le delta hôte AVANT
//  qu'il n'atteigne l'IKBD.
//
//  Le point délicat est le RESTE : sous 1,0 la plupart des deltas mis à l'échelle
//  valent moins d'un pas entier ; les tronquer sans les reporter perdrait tous les
//  mouvements lents. Règle exercée par tests/selftest_logic.cpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once

#include <algorithm>
#include <cmath>

namespace neost::mousescale {

// Plage du curseur, et bornes de relecture du neost.cfg (cf. AppConfig.cpp).
// Le plancher n'est PAS 0 : à 0 la souris serait figée sans que rien ne le dise.
inline constexpr float kMin = 0.05f, kMax = 4.0f, kDefault = 1.0f;

// Ajoute `raw` (delta hôte, en pixels écran) mis à l'échelle par `speed` au
// reste `acc`, puis en retire le pas ENTIER rendu. `acc` conserve la fraction
// pour l'appel suivant. Rend 0 tant que le cumul n'atteint pas un pas entier.
//
// `speed` non fini ou hors plage est ramené dans les bornes : un `mousespeed=nan`
// rendrait `acc` NaN, et `int(NaN)` est un comportement INDÉFINI.
inline int step(double raw, float speed, double& acc) {
    if (!std::isfinite(speed)) speed = kDefault;
    if (speed < kMin) speed = kMin;
    if (speed > kMax) speed = kMax;
    if (!std::isfinite(acc)) acc = 0.0;          // idem, par prudence sur l'état
    if (!std::isfinite(raw)) return 0;
    // Même plafond qu'un déplacement accumulé par l'IKBD.
    constexpr double kMaxDelta = 1 << 20;
    const double scaled = std::clamp(raw * speed + acc, -kMaxDelta, kMaxDelta);
    const int whole = static_cast<int>(scaled);   // troncature vers zéro
    acc = scaled - whole;
    return whole;
}

}  // namespace neost::mousescale
