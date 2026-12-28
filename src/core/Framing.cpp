// =============================================================================
//  Framing.cpp — cf. Framing.hpp. Déplacé depuis main.cpp (stContentRegion).
//
//  RÉVISÉ le 2026-09-02 (chantier « autozoom Enchanted Land »), cf. le bandeau
//  de Framing.hpp pour la règle et le CHANGELOG pour les mesures.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Framing.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "core/Shifter.hpp"

namespace neost {

namespace {
// Part des lignes affichées qui doivent déborder latéralement pour qu'on élargisse
// le cadre aux bordures gauche/droite. MESURÉ, pas choisi au goût (2026-09-02) :
// Closure élargit 272-275 lignes sur 276 (99 %), Enchanted Land 4 sur 229 et
// l'étalon overscan_top 5 sur 229 (~2 %). Un quart sépare les deux régimes avec
// deux ordres de grandeur de marge de chaque côté.
constexpr int kSideNum = 1, kSideDen = 4;
}  // namespace

// Une ouverture isolée (Super Hang-On au démarrage) ne doit pas changer
// le cadre. Une fois l'overscan établi, une démo peut en revanche alterner
// les trames ouvertes et fermées : attendre 30 fermées de suite pour sortir.
bool FramingLatch::updateOverscan(bool open) {
    constexpr int kAttack = 3, kRelease = 30;
    if (open) {
        if (openStreak < kAttack) ++openStreak;
        if (openStreak >= kAttack || overscanLatch > 0) overscanLatch = kRelease;
    } else {
        openStreak = 0;
        if (overscanLatch > 0) --overscanLatch;
    }
    return overscanLatch > 0;
}

ContentRegion stContentRegion(const Shifter& sh, FramingLatch& latch) {
    const int W = sh.width(), H = sh.height();
    if (sh.hasNativeFrame()) {
        // VIDEL (Falcon) et TT : suivre la position et la taille de l'image active.
        // Le VIDEL peut placer le début du DE loin du centre du tampon.
        latch.reset();
        const int left = sh.videlColumnUnits() ? sh.videlContentLeft() : sh.activeLeft();
        const int width = sh.videlColumnUnits() ? sh.videlContentRight() - left : sh.activeWidth();
        const ContentRegion active{left, sh.activeTop(), width, sh.activeHeight()};
        if (active.x < 0 || active.y < 0 || active.w <= 0 || active.h <= 0 ||
            active.w > W - active.x || active.h > H - active.y)
            return {0, 0, W, H};
        return active;
    }
    int&  latchTop      = latch.latchTop;
    int&  latchBot      = latch.latchBot;
    bool& latchWide     = latch.latchWide;

    // snapBordersOpen/snapLive* : snapshot capturé à finishFrame(), stable au rendu
    // (les champs live glueStartHBL_/glueEndHBL_ sont remis à zéro par beginFrame_()
    // du cycle suivant AVANT que le rendu ne s'exécute).
    if (!latch.updateOverscan(sh.snapBordersOpen())) {   // régime normal : zone active
        latchTop = latchBot = 0; latchWide = false;
        // (openStreak n'est PAS remis ici : il suit l'état de la Glue, pas le verrou.)
        const int activeW = std::max(1, sh.activeWidth());
        return {(W - activeW) / 2, sh.activeTop(), activeW, sh.activeHeight()};
    }

    // --- VERTICAL : ce que la Glue AFFICHE réellement ---------------------------
    // On prend l'étendue LIVE (haut et bas), et non plus « zone active remontée de
    // 2 lignes ». Ce -2 était un ajustement cosmétique qui ROGNAIT du contenu :
    // sur Enchanted Land il coupait les 2 dernières lignes de l'image, et sur
    // l'étalon overscan_top les 29 lignes du haut, que ce programme dessine
    // vraiment (mesuré : sa boîte de contenu commence à y=0).
    int liveTop = std::max(0, sh.snapLiveTop());
    int liveBot = std::min(sh.height(), liveTop + std::max(1, sh.snapLiveHeight()));

    // --- LARGEUR : la moitié LATÉRALE du trick, en PROPORTION -------------------
    // `snapBordersOpen()` est vrai dès qu'une bordure — HAUTE, BASSE ou LATÉRALE —
    // bouge, et l'ancien code en déduisait « l'image occupe aussi les bordures
    // latérales → tout le buffer ». C'était faux pour tout titre qui n'ouvre que le
    // haut : Enchanted Land voyait son cadre élargi à 416 px pour une image qui n'en
    // occupe que 320, donc un zoom 1,3× trop petit et deux bandes noires. On tranche
    // désormais sur la PROPORTION de lignes réellement élargies (cf. kSideNum/Den).
    const int shown = std::max(1, liveBot - liveTop);
    const bool wide = sh.snapSideTrickLines() * kSideDen >= shown * kSideNum;

    // Hors plein overscan, garder la zone active et deux paliers par bordure :
    // une marge de 8 lignes, puis la bordure entière. Dans Enchanted Land, le
    // score dépasse de 4 lignes : montrer les 29 décentrait toute l'image.
    // Les paliers évitent de suivre au pixel une animation qui entre dans le
    // cadre. Toute couleur, même un seul point de raster, doit rester visible.
    constexpr int kMargin = 8;
    const int aTop = sh.activeTop(), aBot = aTop + sh.activeHeight();
    const uint32_t* px = sh.pixels();
    auto blackRows = [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            const uint32_t* r = px + static_cast<std::size_t>(y) * W;
            for (int x = 0; x < W; ++x) if (r[x] & 0xFFFFFFu) return false;
        }
        return true;
    };
    const int topBackground = sh.palTopBackgroundRows();
    if (px && topBackground > 0 && liveTop == topBackground && !blackRows(0, topBackground)) liveTop = 0;
    if (px && !wide && !latchWide) {
        const int innerTop = std::max(liveTop, aTop - kMargin);
        const int innerBot = std::min(liveBot, aBot + kMargin);
        if (liveTop < aTop && blackRows(liveTop, innerTop))
            liveTop = blackRows(innerTop, std::min(aTop, liveBot)) ? aTop : innerTop;
        if (liveBot > aBot && blackRows(innerBot, liveBot))
            liveBot = blackRows(std::max(aBot, liveTop), innerBot) ? aBot : innerBot;
    }

    // --- HYSTÉRÉSIS : le cadre ne RÉTRÉCIT jamais tant que le latch tient ---------
    // Même intention que les deux latches d'origine — « cadrages francs, jamais au
    // pixel, zéro saccade » — mais appliquée à l'étendue elle-même : on retient
    // l'UNION de ce qui a été affiché pendant la fenêtre de maintien. Une trame
    // isolée qui rouvre une bordure ne fait donc pas « respirer » le zoom, et une
    // démo qui ouvre progressivement ses bordures ne le fait pas sauter en arrière.
    // Repère ST-LOW : les neuf lignes ajoutées ou retirées en tête de tampon
    // déplacent les coordonnées du buffer, pas le contenu suivi par le verrou.
    if (latchBot == 0) { latchTop = liveTop - aTop; latchBot = liveBot - aTop; }
    else {
        latchTop = std::min(latchTop, liveTop - aTop);
        latchBot = std::max(latchBot, liveBot - aTop);
    }
    latchWide = latchWide || wide;

    const int top = std::clamp(aTop + latchTop, 0, H - 1);
    const int height = std::clamp(aTop + latchBot - top, 1, H - top);
    const int width = std::max(1, latchWide ? W : sh.activeWidth());
    return {(W - width) / 2, top, width, height};
}

// Le VIDEL expose l'aspect de la trame présentée. ST/TT suivent leurs classes de résolution.
void displayScale(const Shifter& sh, int& sx, int& sy) {
    const int cols = sh.videlColumnUnits(), rows = sh.videlRowUnits();
    sx = cols > 0 ? cols : (sh.width() <= 480 ? 2 : 1);
    sy = rows > 0 ? rows : (sh.height() <= 300 ? 2 : 1);
}

// Un tampon de plus de 300 lignes vient du moniteur monochrome (SM124).
bool pictureShapeApplies(const Shifter& sh, MachineType machine) {
    return !machineHas68030(machine) && sh.height() <= 300;
}

float lineStretch(const Shifter& sh, MachineType machine, float ratio) {
    return pictureShapeApplies(sh, machine) ? kSquareRatio / std::clamp(ratio, kRatioMin, kRatioMax) : 1.0f;
}

}  // namespace neost
