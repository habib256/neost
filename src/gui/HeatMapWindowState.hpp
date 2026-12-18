// =============================================================================
//  HeatMapWindowState.hpp — l'état interne de la fenêtre « Memory Heatmap »,
//  partagé par ses deux unités : HeatMapWindow.cpp (cycle de vie, barre
//  d'outils, ligne d'état, clavier) et HeatMapCanvas.cpp (vue, composition,
//  textures, dessin de la carte et de ses repères). Rien d'autre ne l'inclut.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

#include "core/HeatMap.hpp"
#include "core/HeatMapView.hpp"
#include "core/HeatSession.hpp"
#include "gui/GlHeaders.hpp"

struct App;
class Machine;

namespace hv = neost::heatview;

// Une colonne affichée : sa dernière composition, ses tampons de travail et ses
// deux textures (texels, lueur). La clé dit pour QUELLE vue l'image est valable.
struct HeatViewKey {
    double zoom = 0, sx = 0, sy = 0, panX = 0, panY = 0, w = 0, h = 0;
    uint64_t layoutSig = 0, epoch = 0;
    uint32_t horizon = 0, maxRef = 0;
    uint8_t  show = 0;
    bool     cumulative = false, trail = false, frozen = false;
    bool operator==(const HeatViewKey& o) const {
        return zoom == o.zoom && sx == o.sx && sy == o.sy && panX == o.panX && panY == o.panY && w == o.w
            && h == o.h && layoutSig == o.layoutSig && epoch == o.epoch && horizon == o.horizon
            && maxRef == o.maxRef && show == o.show && cumulative == o.cumulative && trail == o.trail
            && frozen == o.frozen;
    }
    bool operator!=(const HeatViewKey& o) const { return !(*this == o); }
};

struct HeatColumnCache {
    hv::ColumnImage    img;
    hv::ComposeScratch scratch;
    HeatViewKey        key;
    bool               valid = false;
    GLuint tex = 0;
    int    texW = 0, texH = 0;
    GLuint glowTex = 0;
    int    glowW = 0, glowH = 0;       // texture de lueur (gw + 2) × (gh + 2)
    int    gw = 0, gh = 0;
    bool   glowValid = false;
    std::vector<uint32_t> glowPx;
};

// Commande de harnais différée : appliquée quand la vue est connue.
struct HeatPending {
    bool   fit = false;
    double zoom = 0;                 // px par cellule, autour de la sélection ou du centre
    bool   haveGoto = false;
    std::string gotoText;
    bool   haveSelect = false;
    uint32_t selectAddr = 0;
    int    collapse = -1;            // 1 = replier, 0 = déplier
    bool   floatWin = false;
    float  fx = 0, fy = 0, fw = 0, fh = 0;
    bool   freeze = false, clear = false;
    // Lot 4.
    bool   haveRange = false;
    uint32_t rangeA = 0, rangeB = 0;
    int    open = -1;                // saut de la sélection : 0 auto, 1 mémoire, 2 désassembleur
    int    nav = 0;                  // -1 retour, +1 avance
    bool   haveExport = false;
    std::string exportPath;
    int    watchRange = -1;          // type à poser sur la plage (0 retire), -1 rien
    // Lot 6 : ancrage et taille pilotés.
    unsigned dockTo = 0;             // nœud d'ancrage où poser la fenêtre (0 : rien)
    bool   resize = false;
    float  rw = 0, rh = 0;
};

// Ancrage de la fenêtre à la dernière trame dessinée (harnais : state, dockwatch).
struct HeatDockState {
    bool     docked = false;
    unsigned node = 0;
    float    x = 0, y = 0, w = 0, h = 0;
    bool operator==(const HeatDockState& o) const {
        return docked == o.docked && node == o.node && x == o.x && y == o.y && w == o.w && h == o.h;
    }
};

struct HeatWindow {
    hv::Session session;
    hv::Options opt;
    std::string optText;             // dernier texte écrit dans App::heatOpts
    bool        optParsed = false;
    hv::LevelTable levels;

    // Ce que la carte montre, reconstruit quand la machine change de forme.
    hv::MemoryMap map;
    hv::Layout    layout;
    uint64_t      layoutSig = 0;
    // Génération de la disposition (change aussi quand seul le rangement des tuiles
    // suit la forme de la vue) : clé des images composées.
    uint64_t      layoutGen = 0;
    // Forme de vue et hauteur de ligne pour lesquelles la grille de tuiles a été rangée.
    double        layoutAspect = 0, layoutViewH = 0, layoutLineH = 0;
    uint64_t      regionsSig = 0;    // tailles et bases seules (changement de machine)
    std::vector<hv::NamedRange> ranges;
    std::vector<HeatColumnCache> cols;

    // Vue.
    hv::Transform t;
    bool   haveView = false, atFit = true;
    double viewW = 0, viewH = 0;
    ImVec2 origin{0, 0};             // coin haut-gauche de la carte, écran
    float  axisW = 0;                // bande de l'axe des adresses, à gauche

    // Recomposition incrémentale.
    uint32_t composedNow = 0;        // date de la dernière composition
    uint64_t epochSeen = ~uint64_t(0);
    int      framesToRefresh = 0;    // composition complète périodique (valeurs non notées)
    uint32_t regionMax[HeatMap::kRegions] = {};
    uint64_t maxEpoch = ~uint64_t(0);
    bool     maxDetail = false;
    uint8_t  maxShow = 0;
    std::vector<uint32_t> changed[HeatMap::kRegions];
    double   composeMs = 0;          // moyenne glissante, composition + téléversement
    double   composeMsLast = 0;
    uint64_t rowsLast = 0;

    // Interaction.
    hv::CellRef hover, sel, ctx;
    bool   dragArmed = false, dragging = false;
    int    dragButton = 0;
    ImVec2 dragStart{0, 0};
    double dragPanX = 0, dragPanY = 0;
    char   gotoBuf[96] = "";
    bool   focusGoto = false;
    std::string gotoMsg;
    int    gotoMsgFrames = 0;

    // Freeze : copie des pages visibles au moment du gel et des octets des régions.
    bool frozen = false;
    std::unique_ptr<HeatMap> frozenMap;
    std::vector<uint8_t> frozenData[HeatMap::kRegions];
    hv::MemoryMap frozenMem;
    std::size_t frozenBytes = 0, frozenPagesLeft = 0;

    // Lot 4 : inspecteur (les plus sollicitées, par morceaux), plage, historique,
    // minicarte, export, résolution de composition.
    hv::HotList hot;
    const HeatMap* hotSrc = nullptr; // carte parcourue (vivante ou figée)
    uint64_t hotEpoch = ~uint64_t(0);
    bool     hotFrozen = false;
    int      hotWait = 0;            // trames avant le prochain parcours
    hv::CellRange range;             // Maj + glisser
    bool     rangeDrag = false;
    hv::CellRef rangeA;
    hv::CellRange rangeSumOf;
    hv::RangeSummary rangeSum;
    int      rangeSumAge = 0;
    hv::NavHistory nav;
    hv::Minimap mini;
    std::vector<HeatColumnCache> miniCols;
    bool     miniDrag = false;
    bool     exportOpen = false;
    char     exportBuf[512] = "";
    std::string exportConfirm;          // nom existant dont l'écrasement attend un second Save
    std::string exportProblem;          // refus affiché dans le popup
    std::string note;                // message transitoire de la ligne d'état
    int      noteFrames = 0;
    bool     noteError = false;
    double   fbScale = 1.0;          // pixels du framebuffer par pixel logique (composition)
    int      hidpi = -1;             // harnais : -1 auto, 0 pixels logiques, 1 framebuffer

    // Clavier et harnais.
    bool     mapHovered = false;     // le pointeur survole la carte (dernière trame)
    bool     popupOpen = false;      // un menu de la fenêtre est ouvert
    int      hotTab = -1;            // onglet ouvert du classement de l'inspecteur (harnais)
    // Échap avec un menu ouvert : ses menus se ferment jusqu'à cette trame ImGui. La
    // navigation clavier d'ImGui est coupée dans NeoST (le clavier va au ST) : Échap ne
    // ferme rien de lui-même, la fenêtre le fait (heatCloseMenus).
    int      closeMenusUntil = -1;
    ImVec2   winMin{0, 0}, winMax{0, 0};   // rectangle de la fenêtre (écran)
    bool     miniBtnShown = false;   // bouton de repli/dépli de la minicarte (écran)
    ImVec2   miniBtnMin{0, 0}, miniBtnMax{0, 0};
    std::vector<std::pair<std::string, ImVec4>> menuRects;   // entrées du menu contextuel (écran)
    struct HarnessStep { int delay = 0; std::function<void()> act; };
    std::deque<HarnessStep> script;  // gestes en cours, une étape par tour de boucle
    int      injMods = 0;            // modificateurs injectés tenus (GLFW_MOD_*)
    bool     injEntered = false;     // pointeur injecté « entré » dans la fenêtre GLFW
    float    injX = 0, injY = 0;     // dernière position injectée

    int drawnFrame = -1;             // ImGui::GetFrameCount() de la dernière trame dessinée
    HeatDockState dock;              // ancrage à la dernière trame dessinée
    HeatDockState dockLogged;        // dernier état journalisé par dockwatch
    bool     dockWatch = false;      // harnais : journaliser chaque changement d'ancrage
    std::vector<ImVec4> tbRects;     // éléments de la barre d'outils (écran), dernière trame
    float    tbRight = 0;            // bord droit de la zone de contenu (écran)
    HeatPending pend;
    std::size_t scriptNext = 0;      // prochaine commande --heat-at à rejouer
};

// HeatMapCanvas.cpp — la carte elle-même (vue, composition, dessin, souris).
// `heat` : la carte affichée (vivante ou figée) ; `now` : sa date courante.
void heatCanvas(App& A, HeatWindow& S, Machine& m, const HeatMap* heat, uint32_t now, ImVec2 size);
// Centre la vue sur une cellule au zoom donné (au moins lisible) et la sélectionne.
void heatZoomTo(HeatWindow& S, hv::CellRef c, double pxPerCell);
// Libère les textures des colonnes (contexte GL courant).
void heatFreeTextures(HeatWindow& S);
// Région affichée : nom court ("ST-RAM", "ROM"…).
const char* heatRegionName(hv::Region r, const hv::MemoryMap& map);
// Lot 4 — navigation. L'endroit courant (sélection, sinon centre de la vue).
hv::NavSpot heatHere(const HeatWindow& S);
// Saut mémorisé dans l'historique : centre et sélectionne la cellule.
void heatJump(HeatWindow& S, hv::CellRef c, double pxPerCell);
// Revient à un endroit de l'historique.
void heatGoSpot(HeatWindow& S, const hv::NavSpot& s);
// Ouvre une cellule dans une autre vue : how 0 = selon son type (exécutée →
// désassembleur, sinon vue mémoire), 1 = vue mémoire, 2 = désassembleur.
void heatOpenCell(App& A, HeatWindow& S, const HeatMap* heat, hv::CellRef c, int how);
// Dans un menu ou une liste de la fenêtre : le ferme si Échap l'a demandé.
void heatCloseMenus(HeatWindow& S);
// Message transitoire de la ligne d'état.
void heatNote(HeatWindow& S, const std::string& text, bool error = false);
// Infobulle de la fenêtre : ImGui::SetTooltip, et son texte gardé pour le harnais
// (commande « tip »), qu'ImGui n'expose pas. heatLastTip : texte et trame ImGui.
void heatTip(const char* fmt, ...) IM_FMTARGS(1);
const std::string& heatLastTip(int& frame);
// Surveillance d'une plage, posée dans la liste unique des points d'arrêt (App::breaks,
// hv::watchSpans) : kind = Cpu68k::WatchRead / WatchWrite / WatchReadWrite, 0 retire.
// Faux si la plage n'a pas d'adresse CPU.
bool heatSetWatch(App& A, Machine& m, const hv::MemoryMap& mem, const hv::CellRange& r, uint8_t kind);
// Type de surveillance posé sur toute la plage (0 : aucune, ou pas la même partout).
uint8_t heatWatchKind(App& A, Machine& m, const hv::MemoryMap& mem, const hv::CellRange& r);
// Harnais --heat-at : une commande d'état (HeatMapWindow.cpp) ; la file des commandes
// et des gestes injectés, une étape par tour de boucle (HeatMapHarness.cpp).
void heatRunCommand(App& A, HeatWindow& S, const std::string& cmd);
void heatHarnessFrame(App& A, HeatWindow& S);
