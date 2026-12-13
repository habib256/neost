// Frise du retour arrière : une image par seconde gardée, un clic y ramène. Voir InfoWindows.hpp et core/Rewind.hpp.
#include <algorithm>
#include <cmath>

#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/GlHeaders.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

namespace {
// Une seule texture : l'image sous la souris, ou la plus récente.
ImTextureID pictureTexture(const std::vector<uint32_t>& px) {
    static GLuint tex = 0;
    if (px.empty()) return ImTextureID{};
    if (!tex) {
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    std::vector<uint8_t> rgba(px.size() * 4);
    for (std::size_t i = 0; i < px.size(); ++i) {
        rgba[i * 4] = uint8_t(px[i] >> 16); rgba[i * 4 + 1] = uint8_t(px[i] >> 8); rgba[i * 4 + 2] = uint8_t(px[i]);
        rgba[i * 4 + 3] = 0xFF;
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, Rewind::kPictureW, Rewind::kPictureH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    return ImTextureID(tex);
}
}  // namespace

void drawRewindWindow(App& A, ConfigUi& ui) {
    if (!A.showRewind) return;
    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize(ImVec2(em * 44, em * 23), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kRewindWindowTitle, &A.showRewind)) { ImGui::End(); return; }
    bool on = A.rewind.enabled();
    if (ImGui::Checkbox("Keep the last moments in memory", &on)) { ui.rewind = on; ui.cfgDirty = true; }
    const char* blocked = Rewind::blocker(*A.machine);
    const std::size_t n = A.rewind.count();
    if (!on) theme::dimWrapped("Off. Turned on, NeoST keeps one state per second, up to 128 MB, and you can go back to any of them.");
    else if (blocked) theme::dimWrapped("Not available: %s. What was written to a hard disk cannot be taken back.", blocked);
    else if (!n) theme::dimWrapped("The first moment will be here in a second.");
    if (!on || blocked || !n) { ImGui::End(); return; }

    // La frise : du plus ancien, à gauche, à maintenant.
    const float width = ImGui::GetContentRegionAvail().x, height = em * 2.2f;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##timeline", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    const float cell = width / float(n);
    const std::size_t under = hovered ? std::min(n - 1, std::size_t(std::max(0.0f, (ImGui::GetMousePos().x - at.x) / cell))) : n - 1;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(at, ImVec2(at.x + width, at.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);
    const float gap = cell > 4.0f ? 1.0f : 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const ImVec2 a(at.x + cell * float(i) + gap, at.y + 3), b(at.x + cell * float(i + 1) - gap, at.y + height - 3);
        draw->AddRectFilled(a, b, ImGui::GetColorU32(hovered && i == under ? theme::palette().accent : theme::palette().accentDim), 2.0f);
    }
    const double ago = A.rewind.secondsAgo(under);
    ImGui::TextDisabled("%.0f s ago", A.rewind.secondsAgo(0));
    ImGui::SameLine(width - ImGui::CalcTextSize("now").x);
    ImGui::TextDisabled("now");

    const float pictureH = std::max(em * 6, ImGui::GetContentRegionAvail().y - ImGui::GetTextLineHeightWithSpacing() * 2);
    const float pictureW = pictureH * 1.46f;              // 416 x 285, bordures comprises
    if (const ImTextureID tex = pictureTexture(A.rewind.picture(under)))
        ImGui::Image(ImTextureRef(tex), ImVec2(pictureW, pictureH));
    if (hovered) ImGui::Text("%.0f seconds ago. Click to go back there.", ago);
    else         ImGui::TextDisabled("Point at the bar to see each moment, click to go back.");
    theme::dimWrapped("%zu moments, %.0f MB. Floppies go back too.", n, double(A.rewind.bytes()) / 1e6);
    if (clicked) A.rewindTo = int(under);
    ImGui::End();
}
