// =============================================================================
//  KeyboardWindow.cpp — cf. KeyboardWindow.hpp.
//
//  Le clavier est DESSINÉ depuis la table de gui/StKeyboardLayout (scancodes,
//  cases, légendes : sources et grades là-bas), à la largeur de la fenêtre.
//  Jusqu'au 2026-12-08 les zones cliquables étaient posées sur une image
//  (pic/Black_Keyboard_AtariST.jpeg) qui n'était pas un clavier de ST : huit
//  touches de fonction libellées F1-F6, F9, F10 (F7 et F8 inatteignables), Help
//  et Undo à gauche des chiffres, Esc dans le bloc curseur, pas de touche « \ »,
//  et des légendes (« Control » sur Shift gauche, « Num Lock », « PgDn ») que la
//  table contredisait touche par touche.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/KeyboardWindow.hpp"
#include "gui/InputCallbacks.hpp"
#include "gui/StKeyboardLayout.hpp"

#include <algorithm>
#include <cfloat>

#include "imgui.h"
#include "core/Machine.hpp"

namespace {
using neost::stkbd::Key;

bool g_sticky[256] = {false};      // modificateurs armés (par scancode)
int  g_heldKey = -1;               // index de la touche enfoncée à la souris

void releaseSticky(Machine& machine) {
    const Key* keys = neost::stkbd::keys();
    for (std::size_t i = 0; i < neost::stkbd::keyCount(); ++i) {
        const Key& k = keys[i];
        if (k.sticky && g_sticky[k.sc]) { onScreenKey(machine, k.sc, false); g_sticky[k.sc] = false; }
    }
}

// Flèche du bloc curseur : la police de l'interface n'a pas ces glyphes.
void drawArrow(ImDrawList* dl, uint8_t sc, const ImVec2& c, float r, ImU32 col) {
    switch (sc) {
        case 0x48: dl->AddTriangleFilled({c.x, c.y - r}, {c.x - r, c.y + r}, {c.x + r, c.y + r}, col); break;
        case 0x50: dl->AddTriangleFilled({c.x, c.y + r}, {c.x + r, c.y - r}, {c.x - r, c.y - r}, col); break;
        case 0x4B: dl->AddTriangleFilled({c.x - r, c.y}, {c.x + r, c.y + r}, {c.x + r, c.y - r}, col); break;
        default:   dl->AddTriangleFilled({c.x + r, c.y}, {c.x - r, c.y - r}, {c.x - r, c.y + r}, col); break;
    }
}
bool isArrow(uint8_t sc) { return sc == 0x48 || sc == 0x50 || sc == 0x4B || sc == 0x4D; }
} // namespace

void keyboardWindowReleaseAll(Machine& machine) {
    if (g_heldKey >= 0) { onScreenKey(machine, neost::stkbd::keys()[g_heldKey].sc, false); g_heldKey = -1; }
    releaseSticky(machine);
}

void drawKeyboardWindow(bool* open, Machine& machine) {
    ImGui::SetNextWindowSize(ImVec2(900, 330), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Keyboard", open) || !*open) {   // repliée ou fermée : rien ne reste enfoncé
        keyboardWindowReleaseAll(machine);
        ImGui::End();
        return;
    }
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Click a key (held while the mouse button is). Shift/Control/Alternate are "
                       "sticky: click to arm, released after the next clicked key (or a second click). "
                       "US legends: the loaded TOS decides the character typed.");
    ImGui::PopStyleColor();
    // Quart de touche à la largeur disponible ; une touche simple est carrée. La rangée
    // des fonctions est plus basse et détachée du bloc, comme sur la machine.
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float unit = std::max(avail.x / float(neost::stkbd::kUnits), 2.f);
    const float rowH = unit * 4.f, fnH = rowH * 0.7f, fnGap = rowH * 0.4f, pad = std::max(unit * 0.15f, 1.f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    const float baseSize = ImGui::GetFontSize();
    const Key* keys = neost::stkbd::keys();

    for (int i = 0; i < int(neost::stkbd::keyCount()); ++i) {
        const Key& k = keys[i];
        const float y0 = k.row == 0 ? 0.f : fnH + fnGap + float(k.row - 1) * rowH;
        const float h  = k.row == 0 ? fnH : float(k.h) * rowH;
        const ImVec2 p0(origin.x + float(k.x) * unit + pad, origin.y + y0 + pad);
        const ImVec2 p1(origin.x + float(k.x + k.w) * unit - pad, origin.y + y0 + h - pad);
        ImGui::SetCursorScreenPos(p0);
        ImGui::PushID(i);
        ImGui::InvisibleButton("k", ImVec2(std::max(p1.x - p0.x, 1.f), std::max(p1.y - p0.y, 1.f)));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemActivated()) {
            if (k.sticky) {
                g_sticky[k.sc] = !g_sticky[k.sc];
                onScreenKey(machine, k.sc, g_sticky[k.sc]);
            } else {
                onScreenKey(machine, k.sc, true);
                g_heldKey = i;
            }
        }
        if (ImGui::IsItemDeactivated() && !k.sticky && g_heldKey == i) {
            onScreenKey(machine, k.sc, false);
            g_heldKey = -1;
            releaseSticky(machine);                 // les modificateurs retombent après la touche
        }
        ImGui::PopID();
        const bool lit = (k.sticky && g_sticky[k.sc]) || g_heldKey == i;
        const ImU32 fill = lit ? IM_COL32(60, 150, 210, 255)
                         : k.row == 0 ? IM_COL32(120, 120, 116, 255) : IM_COL32(58, 58, 62, 255);
        dl->AddRectFilled(p0, p1, fill, 3.f);
        dl->AddRect(p0, p1, hovered ? IM_COL32(255, 255, 255, 220) : IM_COL32(20, 20, 22, 255), 3.f, 0,
                    hovered ? 2.f : 1.f);
        const ImVec2 center((p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f);
        const ImU32 ink = IM_COL32(235, 235, 235, 255);
        if (isArrow(k.sc)) {
            drawArrow(dl, k.sc, center, std::min(p1.x - p0.x, p1.y - p0.y) * 0.2f, ink);
        } else if (k.label[0]) {
            // La légende rétrécit avec la touche plutôt que de déborder sur la voisine.
            const ImVec2 full = font->CalcTextSizeA(baseSize, FLT_MAX, 0.f, k.label);
            const float fit = std::min({1.f, (p1.x - p0.x - 2.f) / std::max(full.x, 1.f),
                                        (p1.y - p0.y - 2.f) / std::max(full.y, 1.f)});
            const float size = baseSize * std::max(fit, 0.1f);
            const ImVec2 ts = font->CalcTextSizeA(size, FLT_MAX, 0.f, k.label);
            dl->AddText(font, size, ImVec2(center.x - ts.x * 0.5f, center.y - ts.y * 0.5f), ink, k.label);
        }
        if (hovered) ImGui::SetTooltip("%s  ($%02X)", k.name, k.sc);
    }
    // Réserver la hauteur dessinée : les InvisibleButton ont déplacé le curseur.
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(avail.x, fnH + fnGap + float(neost::stkbd::kRows - 1) * rowH));
    ImGui::End();
}
