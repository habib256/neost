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
    int&  overscanLatch = latch.overscanLatch;
    int&  openStreak    = latch.openStreak;
    int&  latchTop      = latch.latchTop;
    int&  latchBot      = latch.latchBot;
    bool& latchWide     = latch.latchWide;

    // snapBordersOpen/snapLive* : snapshot capturé à finishFrame(), stable au rendu
    // (les champs live glueStartHBL_/glueEndHBL_ sont remis à zéro par beginFrame_()
    // du cycle suivant AVANT que le rendu ne s'exécute).
    // ⚠ IL FAUT QUE LA BORDURE RESTE OUVERTE POUR QUE LE CADRE CHANGE.
    // L'hystérésis d'origine ne protégeait QUE le retour : elle empêchait de rebasculer
    // trop vite, mais UNE SEULE trame à bordure ouverte suffisait à élargir le cadre —
    // et le verrou le maintenait alors élargi 30 trames, soit 0,6 s. Mesuré sur Super
    // Hang-On (rapport utilisateur du 2026-09-02, « des bandes pleine largeur qui
    // apparaissent de temps en temps, souvent noires ») : un transitoire d'UNE trame
    // (f=2, `live=58+197` contre une zone active `29+200`) faisait passer le cadre de
    // `top=29 h=200 w=320` à `top=29 h=226 w=416` pendant 29 trames — l'image saute,
    // se redimensionne, et les BORDURES NOIRES entrent dans le cadre. C'est la bande.
    // Une vraie démo overscan, elle, ouvre ses bordures à CHAQUE trame : exiger kAttack
    // trames consécutives ne lui coûte que 60 ms, imperceptibles, et immunise le cadre
    // contre les transitoires isolés.
    constexpr int kAttack = 3;
    if (sh.snapBordersOpen()) { if (openStreak < kAttack) ++openStreak; }
    else openStreak = 0;
    if (openStreak >= kAttack) overscanLatch = 30;   // ~0,6 s de maintien au relâchement
    else if (overscanLatch > 0) --overscanLatch;

    if (overscanLatch == 0) {                       // régime normal : zone active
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

    // --- BORDURE OUVERTE MAIS NOIRE (corrigé le 2026-11-13, Enchanted Land) ------
    // Ouvrir la bordure ne veut pas dire y dessiner. Enchanted Land retire la bordure
    // haute pour son scrolling (`live=0+229`), mais ses ~30 premières lignes restent
    // NOIRES : le cadre montrait une bande noire au-dessus du ciel, stable, sur tous
    // les écrans du jeu (capture de l'auteur, écran « GRAPHIXX BY »). Une bordure
    // haute (ou basse) dont TOUTES les lignes sont noires est donc ignorée — la zone
    // active reste le plancher du cadre. Le noir seul compte : une bordure peinte d'un
    // dégradé (raster) est du contenu.
    // ⚠ TOUT OU RIEN, et PAS en plein overscan. Rogner ligne à ligne faisait grandir
    // le cadre d'une poignée de lignes à chaque trame quand une scène de Closure fait
    // entrer son image dans la bordure (trames 4178, 5703) : le zoom « respirait ».
    // Une bordure compte donc entière dès qu'une seule de ses lignes porte du contenu,
    // et le plein overscan (bordures latérales ouvertes, `wide`) garde l'étendue live
    // telle quelle : son image occupe l'écran entier par construction.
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
        if (liveTop < aTop && blackRows(liveTop, std::min(aTop, liveBot))) liveTop = aTop;
        if (liveBot > aBot && blackRows(std::max(aBot, liveTop), liveBot)) liveBot = aBot;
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

}  // namespace neost
