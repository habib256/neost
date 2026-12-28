// =============================================================================
//  StScreenView.cpp — cf. StScreenView.hpp.
//
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/StScreenView.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "imgui.h"

#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

// Applique la passe d'effets CRT si activée. Renvoie la texture à afficher :
// l'écran ST brut (s.tex) si les effets sont off, indisponibles (échec shader /
// contexte 2.1 macOS) ou si process() échoue — passthrough sans surprise.
// dstW×dstH = taille écran cible (pilote l'anti-alias analytique scanline/masque).
GLuint crtApply(App& A, const GlScreen& s, int dstW, int dstH) {
    if (s.tex == 0) return s.tex;
    // ⚠ LA PASSE SERT AUSSI DE RÉÉCHANTILLONNEUR QUAND LES EFFETS SONT ÉTEINTS.
    // Sinon `ImGui::Image` étire la texture ST BRUTE (416×276) en GL_NEAREST à une
    // échelle presque toujours NON ENTIÈRE : chaque ligne source reçoit alors 2 ou 3
    // rangées écran selon sa position. Mesuré (NEOST_SCALE_DIAG=1) dans la disposition
    // par défaut : 549 px pour 200 lignes = 2,745 px/ligne, donc 149 lignes à 3 px et
    // 51 à 2 px — un quart des lignes 33 % plus fines que les autres. Sur des détails
    // horizontaux fins (marquages de route, séparateurs du bandeau), ça se voit comme
    // des BANDES pleine largeur, à hauteur arbitraire, claires ou sombres, qui se
    // déplacent quand l'image défile. C'est le défaut rapporté sur Super Hang-On le
    // 2026-09-02 — et il est STABLE d'une trame à l'autre, ce qui l'a longtemps caché :
    // comparer deux trames consécutives ne le montre pas, il faut comparer à la vérité.
    // La passe, elle, force GL_LINEAR sur la source et interpole en Catmull-Rom dès
    // qu'elle agrandit (cf. sampleSrc) : les lignes y gardent toutes le même poids.
    const bool neutral = !A.crtOn;
    if (!A.crt.available()) {
        if (A.crtInit) return s.tex;        // déjà tenté et échoué → brut
        A.crtInit = true;
        if (!A.crt.initialize()) return s.tex;
    }
    if (neutral) {
        // Tous les post-effets à leur valeur PLATE : la passe ne fait plus que
        // redimensionner. `sharpness` 0.5 = passthrough, `persistence` 0 = aucune
        // rémanence (donc aucune dépendance à la trame précédente : le rendu reste
        // reproductible, ce dont dépendent le boot GUI du palier et --shot-window).
        neost::CrtParams flat;
        flat.sharpness = 0.5f; flat.persistence = 0.0f;
        flat.scanlines = 0.0f; flat.barrel = 0.0f;
        flat.shadowMask = neost::CrtParams::ShadowMask::Off;
        flat.luminanceGain = 1.0f; flat.centerLighting = 1.0f; flat.phosphorGamma = 1.0f;
        A.crt.setParams(flat);
    } else {
        A.crt.setParams(A.crtParams);
    }
    const GLuint out = A.crt.process(s.tex, s.w, s.h, dstW, dstH);
    return out ? out : s.tex;
}

namespace {

struct ScreenFit {
    float w, h;                 // dimensions affichées
    float u0, v0, u1, v1;       // rectangle dans la texture du tampon
    int fullW, fullH;           // taille de la passe CRT avant rognage
};

// Le Falcon et le TT affichent le rectangle actif à sa position réelle.
// Sur ST, on peut encore montrer les bordures latérales si l'espace le permet.
ScreenFit fitScreen(const GlScreen& s, neost::ContentRegion r, float areaW, float areaH,
                    bool showSideBorders) {
    const float scale = std::min(areaW / (r.w * s.sx), areaH / (r.h * s.sy * s.stretch));
    const float stepX = s.sx * scale, stepY = s.sy * s.stretch * scale;
    float left = float(r.x), width = float(r.w);
    if (showSideBorders) {
        width = std::clamp(areaW / stepX, width, float(s.w));
        left = std::clamp(left + (r.w - width) * 0.5f, 0.f, s.w - width);
    }
    return {width * stepX, r.h * stepY,
            left / s.w, float(r.y) / s.h, (left + width) / s.w, float(r.y + r.h) / s.h,
            std::max(1, int(std::lround(s.w * stepX))),
            std::max(1, int(std::lround(s.h * stepY)))};
}

}  // namespace

void drawStKiosk(App& A, const GlScreen& s, int fbw, int fbh, neost::ContentRegion content) {
    if (s.w <= 0 || s.h <= 0 || fbw <= 0 || fbh <= 0 || content.w <= 0 || content.h <= 0)
        return;
    // Les bandeaux utilisent les points ImGui, indépendamment du facteur Retina.
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    A.stRectX0 = 0; A.stRectY0 = 0;
    A.stRectX1 = disp.x; A.stRectY1 = disp.y; A.stRectValid = true;
    const auto fit = fitScreen(s, content, float(fbw), float(fbh), !A.machine->shifter.hasNativeFrame());
    const GLuint texture = crtApply(A, s, fit.fullW, fit.fullH);
    glViewport(int(std::lround((fbw - fit.w) * 0.5f)), int(std::lround((fbh - fit.h) * 0.5f)),
               std::max(1, int(std::lround(fit.w))), std::max(1, int(std::lround(fit.h))));
    GlScreen::blitTexFullscreen(texture, fit.u0, fit.v0, fit.u1, fit.v1);
}

// Fenêtre de l'écran ST : fenêtre de BASE (toujours là, jamais au premier plan).
// Placée sous les barres au 1er lancement, puis DÉPLAÇABLE par glissé de sa barre de
// titre (ImGui mémorise sa position). La taille d'affichage suit la résolution
// COURANTE du buffer en respectant l'aspect pixel ST : basse rés ×2/×2, moyenne
// ×1/×2, mono ×1/×1 — l'écran actif occupe ~640×400 en mono, ~640×457 en couleur, dont
// les lignes suivent le SC1224 (neost::lineStretch).
// Le clic sur la molette ou Ctrl+Alt+G accroche/décroche la souris.
//
void drawStScreen(App& A, const GlScreen& s, bool captured, float topOffset,
                  neost::ContentRegion content) {
    if (s.w <= 0 || s.h <= 0 || content.w <= 0 || content.h <= 0) return;
    // Le nœud d'ancrage fixe la taille de la fenêtre. La contrainte de ratio
    // n'est utile que pour une fenêtre flottante.
    static bool s_docked = false;
    const bool native = A.machine->shifter.hasNativeFrame();
    const float nativeW = float((native ? content.w : s.w) * s.sx);
    const float nativeH = float(content.h * s.sy) * s.stretch;
    const float aspect = nativeW / nativeH;
    static float s_aspect = aspect;   // capté pour le callback (mono/couleur → maj)
    s_aspect = aspect;
    if (!s_docked) {
        // FirstUseEver (et non Always) : on ne fixe la position qu'au tout 1er affichage,
        // sinon la fenêtre serait re-ancrée à chaque trame et impossible à déplacer.
        ImGui::SetNextWindowPos(ImVec2(0.0f, topOffset), ImGuiCond_FirstUseEver);
        // Taille par défaut = native (au 1er affichage) ; ensuite LIBREMENT redimensionnable.
        ImGui::SetNextWindowSize(ImVec2(nativeW, nativeH + 34.f), ImGuiCond_FirstUseEver);
        // Contrainte de ratio : la FENÊTRE garde l'aspect ST (l'image remplit alors sans
        // bandes). ImGui appelle ce callback pendant le redimensionnement.
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(160.f, 120.f), ImVec2(FLT_MAX, FLT_MAX),
            [](ImGuiSizeCallbackData* d) {
                const float extra = 34.f;   // barre de titre + ligne d'aide (approx.)
                const float a = *static_cast<float*>(d->UserData);
                d->DesiredSize.y = (d->DesiredSize.x / a) + extra;
            }, &s_aspect);
    }
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse |
                 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                 ImGuiWindowFlags_NoBringToFrontOnFocus;
    // Souris capturée → tout le mouvement va au ST (curseur verrouillé) : on FIGE la
    // fenêtre (pas de glissé). Une fois libérée (molette/Ctrl+Alt+G), elle redevient déplaçable.
    if (captured || (A.desktopMouse && A.desktopPointer.hovered)) flags |= ImGuiWindowFlags_NoMove;
    // Onglet caché derrière une autre fenêtre ancrée : rien n'est dessiné, et le
    // rectangle de l'image ne doit pas survivre (il désignait l'onglet, pas l'image).
    const bool screenShown = ImGui::Begin("Atari ST Screen", nullptr, flags);
#ifdef IMGUI_HAS_DOCK
    s_docked = ImGui::IsWindowDocked();   // pour la trame SUIVANTE (cf. plus haut)
#endif
    ImGui::TextDisabled(captured ? "The Atari has the mouse — middle-click or Ctrl+Alt+G takes it back"
                       : A.desktopMouse ? "Desktop mouse — point and click inside the image"
                       : A.cfg.clickCapture ? "Click the screen to give the mouse to the Atari"
                                        : "Middle-click or Ctrl+Alt+G to capture the mouse");
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const auto fit = fitScreen(s, content, std::max(1.f, avail.x), std::max(1.f, avail.y), !native);
    const int dstW = std::max(1, int(std::lround(fit.w)));
    const int dstH = std::max(1, int(std::lround(fit.h)));
    const ImVec2 cur = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(cur.x + (avail.x - dstW) * 0.5f,
                               cur.y + (avail.y - dstH) * 0.5f));
    const ImTextureID id = (ImTextureID)(intptr_t)crtApply(A, s, fit.fullW, fit.fullH);
    { static const bool dz = std::getenv("NEOST_SCALE_DIAG") != nullptr;
      static int lastW = 0, lastH = 0;                           // une ligne par taille nouvelle
      if (dz && (dstW != lastW || dstH != lastH)) { lastW = dstW; lastH = dstH;
        const float srcRows = (fit.v1 - fit.v0) * (float)s.h;      // lignes SOURCE montrées
        std::fprintf(stderr, "[scale] fenetre %.0fx%.0f, image %dx%d px ecran pour %.1f colonnes et %.1f lignes source"
                     " -> %.4f px/ligne (%s)\n", avail.x, avail.y, dstW, dstH, (fit.u1 - fit.u0) * (float)s.w, srcRows,
                     srcRows > 0 ? dstH / srcRows : 0.f,
                     (srcRows > 0 && std::fabs(dstH / srcRows - std::round(dstH / srcRows)) < 0.01f)
                        ? "ENTIER" : "NON ENTIER -> lignes dupliquees inegalement");
      } }
    ImGui::Image(id, ImVec2((float)dstW, (float)dstH), ImVec2(fit.u0, fit.v0), ImVec2(fit.u1, fit.v1));
    // Rectangle EFFECTIF de l'image ST (cf. App::stRectValid) : les bandeaux qui
    // parlent de la machine se centrent dessus, pas sur la fenêtre entière.
    { const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
      A.stRectX0 = a.x; A.stRectY0 = a.y; A.stRectX1 = b.x; A.stRectY1 = b.y;
      A.stRectValid = screenShown && (b.x > a.x && b.y > a.y); }
    auto& pointer = A.desktopPointer;
    pointer.x0 = A.stRectX0; pointer.y0 = A.stRectY0;
    pointer.x1 = A.stRectX1; pointer.y1 = A.stRectY1;
    pointer.u0 = fit.u0; pointer.u1 = fit.u1; pointer.v0 = fit.v0; pointer.v1 = fit.v1;
    pointer.barrel = A.crtOn && A.crt.available() ? A.crtParams.barrel : 0;
    pointer.bufferW = s.w; pointer.bufferH = s.h;
    pointer.left = A.machine->shifter.activeLeft(); pointer.top = A.machine->shifter.activeTop();
    pointer.width = A.machine->shifter.activeWidth(); pointer.height = A.machine->shifter.activeHeight();
    pointer.hovered = screenShown && ImGui::IsItemHovered();
    A.stWindowHovered = screenShown && ImGui::IsWindowHovered();
    ImGui::End();
}

bool drawPictureShape(App& A) {
    float& ratio = A.cfg.pictureRatio;
    bool save = false;
    int nativeW = 0, nativeH = 0;                      // écran fVDI affiché : pixels carrés de l'hôte
    const bool applies = !A.machine->nf.display(nativeW, nativeH)
                      && neost::pictureShapeApplies(A.machine->shifter, A.machine->machineType());
    ImGui::BeginDisabled(!applies);
    for (const auto& shape : neost::kPictureShapes) {
        char label[64];
        std::snprintf(label, sizeof label, "%s (%.2f)", shape.label, shape.ratio);
        if (ImGui::RadioButton(label, std::fabs(ratio - shape.ratio) < 0.003f)) { ratio = shape.ratio; save = true; }
        theme::tooltip(shape.tip);
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12.0f);
    ImGui::SliderFloat("Custom##pictureratio", &ratio, neost::kRatioMin, neost::kRatioMax, "%.2f",
                       ImGuiSliderFlags_AlwaysClamp);
    theme::tooltip("Width divided by height of the 320x200 picture. Ctrl+click to type a value");
    save |= ImGui::IsItemDeactivatedAfterEdit();
    ImGui::EndDisabled();
    if (!applies) ImGui::TextDisabled("Color picture of an ST, STE or Mega only");
    return save;
}
