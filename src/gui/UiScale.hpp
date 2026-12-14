// Zoom du chrome NeoST. Indépendant de la résolution de l’Atari et d’ImGui.
#pragma once

#include <algorithm>
#include <cmath>

namespace neost::uiScale {
inline constexpr float kMin = 0.75f;
inline constexpr float kMax = 6.0f;

inline float initial(int width, int height) {
    // La fenêtre garde assez de place sur les écrans étroits ou bas. En 4K,
    // textes et commandes occupent la même proportion qu’en 1080p.
    const float relative = std::min(width / 1920.0f, height / 1080.0f);
    return std::clamp(std::round(relative * 10.0f) / 10.0f, 1.0f, 2.0f);
}
} // namespace neost::uiScale
