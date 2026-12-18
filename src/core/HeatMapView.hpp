// =============================================================================
//  HeatMapView.hpp — Carte de chaleur des accès mémoire, lot 2 : le DESSIN.
//
//  Tout ce qui fait passer l'enregistreur (core/HeatMap.hpp) à des pixels, sans
//  OpenGL ni ImGui : niveaux par type d'accès, fond tiré de la valeur des mots,
//  réduction quand une cellule fait moins d'un pixel, palette, disposition des
//  colonnes, transformation écran ↔ cellule ↔ adresse, régions nommées, repère
//  vidéo et options persistables. Déterministe, couvert par neost-selftest
//  (tests/heatmapview_logic.cpp). La fenêtre du débogueur ne fait qu'appeler ce
//  module et téléverser ses tampons ; `neost-headless --heatmap` l'utilise aussi.
//
//  Le modèle en trois étages, qui fixe le coût :
//    1. Dates → NIVEAUX (0-255 par type). La réduction se fait sur les DATES
//       (ou les comptes), pas sur les niveaux : le niveau croît avec la date,
//       donc max(niveau) = niveau(max(date)). Une table indexée par l'âge
//       convertit une fois par TEXEL, pas une fois par cellule.
//    2. Texels → couleur par tables entières (composeColor).
//    3. On ne compose QUE la partie visible d'une colonne, à la résolution de
//       l'écran : une texture n'est jamais plus grande que la zone affichée, quelle
//       que soit la mémoire émulée (14 Mo de ST-RAM Falcon, 16 Mo de TT-RAM).
//
//  Pixels : uint32_t 0xAARRGGBB, l'ordre que GlScreen::update
//  (gui/StScreenView.hpp) téléverse en GL_BGRA / GL_UNSIGNED_INT_8_8_8_8_REV et
//  que observe::writePpm lit. Ligne 0 de chaque image = HAUT de l'écran.
//
//  Aucune dépendance GUI. (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "core/HeatMap.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class Bus;

namespace neost::heatview {

using Region = HeatMap::Region;
constexpr int kKinds = HeatMap::kKinds;
constexpr int kRegions = HeatMap::kRegions;

// Masque des types affichés : bit k = HeatMap::Kind k.
constexpr uint8_t kShowAll = 0x0F;
inline bool shows(uint8_t mask, int kind) { return (mask >> kind) & 1u; }

// =============================================================================
//  Mémoire décrite par l'appelant
// =============================================================================
// Une région telle que la carte la montre. `bytes` = étendue affichée (0 = pas de
// colonne) ; `base` = adresse CPU de l'octet 0 ; `data`/`dataBytes` = les octets
// PHYSIQUES de la région, lus tels quels pour le fond (jamais de lecture qui
// dispatche vers une puce). `data == nullptr` : pas de valeur (E/S) → fond neutre.
struct RegionSpan {
    uint32_t       bytes = 0;
    uint32_t       base = 0;
    const uint8_t* data = nullptr;
    uint32_t       dataBytes = 0;
    // Fenêtre décodée en deux moitiés (cartouche STE relogée, cf. describeBus) :
    // `half` ≠ 0 → l'octet off ≥ half est à base2 + (off − half) ; chaque moitié
    // occupe `window` octets d'adresses, où ses `half` octets se répètent.
    uint32_t       half = 0, base2 = 0, window = 0;
};
struct MemoryMap {
    RegionSpan region[kRegions];
    bool falconFastRam = false;
    int addressDigits = 6;                      // 8 sur TT (adresses 32 bits)
    RegionSpan&       operator[](Region r)       { return region[int(r)]; }
    const RegionSpan& operator[](Region r) const { return region[int(r)]; }
};
// La carte d'un Bus : ST-RAM (Bus::ram), TT-RAM, ROM TOS (le fichier chargé),
// port cartouche (128 Ko décodés, données = la ROM insérée), E/S $FF8000-$FFFFFF
// (sans valeur). Pointeurs valides tant que le Bus ne réalloue pas ses tableaux.
// Adresses de la cartouche : celles de la fenêtre décodée À CET INSTANT — $FA0000
// et $FB0000, ou $D80000 et $DC0000 quand le bit « gamecart » du STE la reloge.
MemoryMap describeBus(const Bus& bus);

// =============================================================================
//  Options (une chaîne « clé=valeur » pour neost.cfg)
// =============================================================================
constexpr int kMinRowCells = 16;
constexpr int kMaxRowCells = 4096;
// Une ligne d'écran ST basse ou moyenne résolution : 160 octets = 80 mots.
// [B] Atari ST Hardware Specification (Atari Corp., 1985), § Video Display —
// 320 × 4 plans ou 640 × 2 plans, 16 pixels par groupe d'un mot par plan.
constexpr int kScreenRowCells = 80;

struct Options {
    bool    cumulative = false;     // comptes depuis Clear au lieu de la fraîcheur
    int     fadeFrames = 25;        // Recent : horizon du fondu, en trames (1..1500)
    bool    trail = true;           // trace faible de tout ce qui a été touché
    uint8_t show = kShowAll;        // filtre par type (bit k = HeatMap::Kind k)
    int     rowCells = 512;         // cellules par ligne : puissance de 2 ou 80
    bool    bottomUp = true;        // adresse basse en bas
    bool    fill = true;            // cadrage complet étiré sur les deux axes
    bool    glow = true;            // lueur des accès frais (Recent)
    uint16_t stRamBanks = 0xFFFF;   // un bit par bloc de 1 Mio
    bool    showTtRam = true, showRom = true, showCartIo = true;
    bool    regions = true;         // noms des régions (fenêtre)
    bool    video = true;           // repère de la mémoire écran
    bool    symbols = true;         // symboles chargés (fenêtre)
    bool    inspector = false;      // panneau latéral de l'inspecteur (fenêtre, lot 4)
    bool    minimap = true;         // vignette de la carte entière quand on zoome (fenêtre)
};
// Largeur de ligne valide la plus proche : 80, ou une puissance de deux bornée.
int  normalizeRowCells(int cells);
std::string optionsText(const Options& o);
// Mots inconnus ignorés, absents = défaut, valeurs hors bornes ramenées.
Options parseOptions(std::string_view text);
// Saisie stricte (harnais) : chaque mot est « clé=valeur » d'une clé connue, valeur
// valide (0/1, recent/cumulative, nombre, quatre 0/1 pour show). Faux sinon, ou si vide.
bool optionsWordsValid(std::string_view text);

// =============================================================================
//  Niveaux
// =============================================================================
// Horizon du fondu en unités d'horloge de la carte (≈ lignes : cycles >> 9) :
// fadeFrames × frameCycles / 512, au moins 1. `frameCycles` = Machine::frameCycles()
// (313 × 512 en PAL, 263 × 508 en NTSC, 501 × 224 en monochrome) ; ≤ 0 → PAL.
uint32_t horizonStamps(int fadeFrames, int64_t frameCycles);

// Mode Recent. Table indexée par l'âge, reconstruite seulement quand l'horizon ou
// la trace changent. Niveau 255 à l'âge 0, décroissance linéaire jusqu'au plancher
// kFloor (un accès encore dans l'horizon reste visible), puis kTrail (trace
// activée) ou 0 au-delà.
class LevelTable {
public:
    static constexpr uint8_t kFloor = 46;
    static constexpr uint8_t kTrail = 33;
    // Vrai si la table a été reconstruite.
    bool configure(int fadeFrames, int64_t frameCycles, bool trail);
    uint32_t horizon() const { return horizon_; }
    bool     trail() const { return trail_; }
    unsigned rebuilds() const { return rebuilds_; }
    uint8_t level(uint32_t stamp, uint32_t now) const {
        if (!stamp) return 0;
        const uint32_t age = stamp >= now ? 0u : now - stamp;
        return age < horizon_ ? table_[age] : (trail_ ? kTrail : uint8_t{0});
    }
private:
    std::vector<uint8_t> table_;
    uint32_t horizon_ = 0;
    int      fade_ = -1;
    int64_t  frameCycles_ = -1;
    bool     trail_ = false;
    unsigned rebuilds_ = 0;
};

// Mode Cumulative : log2(compte + 1) / log2(max + 1), de kCumFloor à 255 ; 0 pour
// un compte nul ou un max nul. Logarithme entier (approximation de Mitchell, Q8),
// monotone.
constexpr uint8_t kCumFloor = 56;
uint8_t cumulativeLevel(uint32_t count, uint32_t maxCount);
// Le plus grand compte des types affichés sur une région (couche détail ; 0 sans).
uint32_t regionMaxCount(const HeatMap& heat, Region r, uint8_t show);

// =============================================================================
//  Cellules et couleur
// =============================================================================
// Ce qu'un texel montre avant de devenir une couleur.
struct HeatCell {
    uint8_t k[kKinds] = {0, 0, 0, 0};   // niveau par type
    uint8_t bg = 0;                      // luminance du fond
    uint8_t flags = 0;                   // kVoid : aucune cellule (transparent)
};
constexpr uint8_t kVoid = 1;

// Fond d'un mot : 0 pour $0000, sinon 24 + 3 × (bits à 1) — de 27 à 72.
uint8_t wordLuma(uint16_t word);
// Fond d'une cellule sans valeur (E/S, au-delà des données) : uniforme, distinct de $0000.
constexpr uint8_t kNeutralLuma = 14;

// Couleurs pleines des types (avant addition au fond).
struct Rgb { uint8_t r, g, b; };
Rgb kindColor(int kind);
const char* kindName(int kind);   // "read", "written", "executed", "bus master"

// Fond sombre légèrement froid + teintes ADDITIONNÉES et saturées (lecture +
// écriture = magenta) ; en mode Recent, éclat vers le blanc au-dessus du niveau
// 232. Tables entières, aucune opération flottante. Texel vide → 0 (transparent).
uint32_t composeColor(const HeatCell& c, bool recent);
// La part fraîche d'un texel pour la lueur (niveaux > 200), alpha = fraîcheur.
// 0 = rien à ajouter. Couleur NON prémultipliée, pour un mélange additif.
uint32_t glowColor(const HeatCell& c);
// Lueur au quart de la résolution des texels (max-pooling par type, partition
// entière), entourée d'un texel transparent : (gw + 2) × (gh + 2) pixels.
void glowImage(const HeatCell* cells, int w, int h, std::vector<uint32_t>& out, int& gw, int& gh);

// =============================================================================
//  Disposition (le « canevas », une unité = une cellule)
// =============================================================================
// La carte est une GRILLE DE TUILES rangées en étagères. Une tuile (« colonne » dans le
// code) = un bloc de 1 Mio de ST-RAM, un bloc de TT-RAM (1 Mio, ou plus large quand
// la TT-RAM dépasse 16 Mio : au plus 16 tuiles), puis la tuile ROM / cartouche / E/S
// (IDE inclus sur Falcon). Les adresses croissent de gauche à droite, puis d'étagère
// en étagère dans le sens de l'option bottomUp (l'étagère des adresses basses en bas
// quand l'adresse basse est en bas). Le nombre de tuiles par étagère est choisi pour
// que le canevas ait à peu près le rapport largeur/hauteur de la vue : rien n'est
// écrasé dans un coin, quelle que soit la mémoire (14 Mio de Falcon, 64 Mio de TT).
// Toutes les tuiles de RAM d'1 Mio ont la même hauteur (largeur de ligne de l'option) ;
// une tuile de TT-RAM de k Mio est k fois plus large, à la même hauteur, et la ST-RAM est
// alors groupée en tuiles de k Mio de la même largeur (TT 10 Mo + 64 Mo) ; la tuile des
// périphériques prend sa propre largeur de ligne pour approcher cette hauteur.
// Au-dessus de chaque étagère, une bande d'en-tête (gapY) reçoit les titres.
inline bool registerRegion(Region region) { return region == Region::Io || region == Region::Ide; }
constexpr uint32_t kStRamBlockBytes = 1u << 20;
// Au plus kMaxTtTiles tuiles de TT-RAM : au-delà, des blocs de 2, 4, 8… Mio.
constexpr uint32_t kMaxTtTiles = 16;
// Rapport largeur/hauteur de vue supposé sans fenêtre (headless, tests).
constexpr double kDefaultAspect = 1.6;
struct Segment {
    Region   region = Region::StRam;
    uint32_t firstCell = 0;  // index dans la région physique
    uint32_t cells = 0;      // cellules du segment
    bool contains(uint32_t cell) const { return cell >= firstCell && cell - firstCell < cells; }
    uint32_t row0 = 0;       // première ligne de colonne du segment (depuis l'adresse basse)
    uint32_t rows = 0;
};
struct Column {
    double   x = 0;          // bord gauche, unités du canevas
    double   y = 0;          // bord HAUT des lignes de la tuile, unités du canevas
    int      rowCells = 512; // cellules par ligne de CETTE tuile
    int      shelf = 0;      // étagère (0 = adresses les plus basses)
    uint32_t rows = 0;       // lignes de la colonne, segments et intervalle compris
    Segment  seg[4];  // ROM, cartouche, I/O et IDE partagent la dernière colonne
    int      segs = 0;
    bool     ram() const { return segs == 1 && (seg[0].region == Region::StRam || seg[0].region == Region::TtRam); }
};
struct Layout {
    int      rowCells = 512;          // largeur de ligne de l'option (tuiles de ST-RAM)
    double   gutter = 64;             // gouttière horizontale entre deux tuiles
    double   gapY = 0;                // bande d'en-tête au-dessus de chaque étagère (0 : compacte)
    double   width = 0, height = 0;   // canevas
    int      shelves = 0;
    bool     bottomUp = true;
    std::vector<Column> columns;
};
// `aspect` = largeur / hauteur de la vue où la carte sera cadrée ; ≤ 0 → défaut.
// `headerFrac` = part de la hauteur d'une étagère réservée à son en-tête (titres de
// la fenêtre), bornée à [0,04 ; 0,35] ; ≤ 0 → pas d'en-tête : disposition compacte,
// un simple intervalle entre deux étagères (une seule étagère : le canevas est
// exactement la hauteur de la tuile la plus haute).
Layout makeLayout(const MemoryMap& map, const Options& o, double aspect = kDefaultAspect, double headerFrac = 0);
// Ordonnée canevas (haut) de la ligne `row` d'une colonne.
double rowTop(const Layout& l, const Column& c, uint32_t row);

// Une cellule repérée : colonne, région, index de cellule dans la région.
struct CellRef {
    int      column = -1;
    Region   region = Region::StRam;
    uint32_t cell = 0;
    bool valid() const { return column >= 0; }
};
// Point du canevas → cellule ; hors colonne, dans un intervalle ou au-delà de la
// dernière cellule → invalide.
CellRef hit(const Layout& l, double cx, double cy);
// Coin haut-gauche d'une cellule sur le canevas ; faux si la région n'est pas affichée.
bool cellOrigin(const Layout& l, Region r, uint32_t cell, double& cx, double& cy);
// Adresse CPU d'une cellule (son premier octet), et l'inverse. Les adresses sont
// celles de MemoryMap::base : ST-RAM en traduction identité (une cellule vue par un
// miroir MMU est la cellule PHYSIQUE), E/S sur 24 bits (l'appelant TT normalise
// $FFFF8xxx par Bus::normalizeAddress).
uint32_t cellAddress(const MemoryMap& map, Region r, uint32_t cell);
CellRef  locateAddress(const Layout& l, const MemoryMap& map, uint32_t addr);

// =============================================================================
//  Transformation canevas ↔ écran
// =============================================================================
// écran = (canevas − pan) × échelle, par axe. `zoom` est l'échelle isotrope ;
// avec `fill`, chaque axe vaut au moins ce qui remplit la vue : au cadrage
// complet le canevas occupe toute la vue (cellules non carrées), et les cellules
// redeviennent carrées quand le zoom dépasse l'étirement.
struct Transform {
    double zoom = 1, sx = 1, sy = 1;
    double panX = 0, panY = 0;
    bool   fill = true;
    double toScreenX(double cx) const { return (cx - panX) * sx; }
    double toScreenY(double cy) const { return (cy - panY) * sy; }
    double toCanvasX(double px) const { return px / sx + panX; }
    double toCanvasY(double py) const { return py / sy + panY; }
};
constexpr double kMaxPixelsPerCell = 64.0;
double   fitZoom(const Layout& l, double w, double h);
Transform fit(const Layout& l, double w, double h, bool fill);
void applyAspect(Transform& t, const Layout& l, double w, double h);
void clampPan(Transform& t, const Layout& l, double w, double h);
// Zoom par `factor` en gardant fixe le point du canevas sous (px, py), entre le
// cadrage complet et maxPx pixels par cellule, puis bornage du panoramique.
void zoomAt(Transform& t, const Layout& l, double w, double h, double px, double py,
            double factor, double maxPx = kMaxPixelsPerCell);
// Centre la vue sur un point du canevas, au zoom donné (au moins le cadrage).
void centreOn(Transform& t, const Layout& l, double w, double h, double cx, double cy, double zoom);
CellRef hitScreen(const Layout& l, const Transform& t, double px, double py);

// =============================================================================
//  Échantillonnage d'un axe et partie visible
// =============================================================================
// Un axe d'une colonne à l'écran. Natif (échelle ≥ 1) : un texel par cellule,
// `bounds` = cellules successives. Réduit (échelle < 1) : un texel par pixel
// d'écran, `bounds[i]..bounds[i+1]` = les cellules dont le CENTRE tombe dans le
// pixel i — une partition entière : chaque cellule tombe dans exactement un pixel,
// et un pixel en contient au moins une (sauf, éventuellement, aux bords de la
// colonne : texel vide). `s0..s1` : où dessiner les texels, en pixels de la vue.
// Coordonnées des bornes : unités ENTIÈRES du canevas.
struct Axis {
    bool pooled = false;
    std::vector<int64_t> bounds;
    double s0 = 0, s1 = 0;
    int count() const { return bounds.size() < 2 ? 0 : int(bounds.size() - 1); }
};
// e0..e1 : étendue de la colonne sur l'axe (canevas) ; vue de `view` pixels.
Axis makeAxis(double e0, double e1, double pan, double scale, double view);

// Rectangle visible d'une colonne : cellules [cell0, cell1) d'une ligne et lignes
// de colonne [row0, row1) — ce qu'il faut composer, et rien d'autre.
struct VisibleSpan {
    bool     any = false;
    uint32_t cell0 = 0, cell1 = 0;
    uint32_t row0 = 0, row1 = 0;
};
VisibleSpan visibleSpan(const Layout& l, const Transform& t, double w, double h, int column);

// =============================================================================
//  Composition
// =============================================================================
struct ComposeParams {
    const HeatMap*    heat = nullptr;
    const MemoryMap*  map = nullptr;
    const Layout*     layout = nullptr;
    const LevelTable* levels = nullptr;   // mode Recent
    Transform t;
    double   viewW = 0, viewH = 0;
    uint32_t now = 0;                     // HeatMap::lastStamp() / syncClock()
    bool     cumulative = false;
    uint8_t  show = kShowAll;
    uint32_t maxCount = 0;                // Cumulative : regionMaxCount de la colonne
    // Recomposition PARTIELLE (lot 3). Non nul : pages de chaque région qui ont pu
    // changer depuis la composition que `out` contient déjà (changedPages, triées),
    // et seules les rangées de texels qui LISENT l'une d'elles — dates ou fond — sont
    // recalculées. L'appelant garantit que tout le reste est identique (vue, options,
    // table des niveaux, maxCount) ; si la géométrie de `out` ne correspond plus,
    // tout est recomposé. Nul : composition complète.
    const std::vector<uint32_t>* changed[kRegions] = {};
};
// Instrumentation (tests, banc) : ce que la composition a réellement lu.
struct ComposeStats {
    uint64_t stampCells = 0;     // dates (ou comptes) lues, tous types confondus
    uint64_t valueCells = 0;     // mots lus pour le fond
    uint64_t pageVisits = 0;     // morceaux de page parcourus pour la chaleur
    uint64_t pagesSkipped = 0;   // dont : page froide, aucune date lue
    uint64_t rowsComposed = 0;   // rangées de texels recalculées
    bool     missingDetail = false;   // Cumulative sans couche détail
};
// Une colonne composée : `w × h` texels (ligne 0 en haut), à dessiner dans le
// rectangle [x0, x1) × [y0, y1) de la vue, échantillonnage au plus proche.
// [dirty0, dirty1) : rangées recalculées par le dernier appel (toutes après une
// composition complète, aucune si rien n'a changé) — la bande à re-téléverser.
struct ColumnImage {
    int    column = -1;
    int    w = 0, h = 0;
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool   pooledX = false, pooledY = false;
    int    dirty0 = 0, dirty1 = 0;
    std::vector<HeatCell> cells;
    std::vector<uint32_t> px;
};
// Tampons de travail de composeColumn, gardés d'un appel à l'autre par l'appelant
// qui compose à chaque trame (la fenêtre) : plus aucune allocation en régime établi.
struct ComposeTap { int64_t at; uint32_t w; };
struct ComposeScratch {
    std::vector<uint32_t>   acc, vacc, xt0, yt0;
    std::vector<int32_t>    tx;
    std::vector<ComposeTap> xt, yt;
    std::vector<uint8_t>    lumaRows, need;
    std::vector<int64_t>    rowY;
};
void composeColumn(const ComposeParams& p, int column, ColumnImage& out, ComposeStats* stats = nullptr,
                   ComposeScratch* scratch = nullptr);

// =============================================================================
//  Recomposition incrémentale (lot 3)
// =============================================================================
// Une page a-t-elle pu changer d'aspect depuis une composition faite à `since` ?
// Recent : vrai si l'un des types affichés a une date dans l'horizon à `since`
// (le fondu l'a fait bouger) ou plus récente (touchée depuis). Cumulative : vrai si
// touchée depuis, date de la composition comprise (un accès de la même tranche a pu
// suivre la composition) — un changement du max de la région impose de tout recomposer.
bool pageChanged(const HeatMap::Page* page, uint8_t show, uint32_t since, uint32_t horizon,
                 bool cumulative);
// Index des pages d'une région qui ont pu changer depuis `since`.
void changedPages(const HeatMap& heat, Region r, uint8_t show, uint32_t since, uint32_t horizon,
                  bool cumulative, std::vector<uint32_t>& out);

// =============================================================================
//  Régions nommées
// =============================================================================
struct NamedRange {
    Region      region = Region::StRam;
    uint32_t    lo = 0, hi = 0;     // octets de la région, bornes INCLUSES
    const char* tag = "";           // court, dessiné sur la carte
    const char* name = "";          // survol / inspecteur
};
// Vecteurs, variables système, RAM protégée, RAM utilisateur, ROM TOS, port
// cartouche et blocs de registres présents sur la machine du Bus (table MMIO).
std::vector<NamedRange> namedRanges(const Bus& bus);
// La plage la plus PRÉCISE (la plus courte) qui contient l'octet : un bloc propre à
// la machine l'emporte sur un bloc plus large de la table MMIO qui le recouvre.
const NamedRange* rangeAt(const std::vector<NamedRange>& v, Region r, uint32_t off);

// Variables système du TOS, une à une ($380-$5B3 de la ST-RAM) : nom tel que la
// source citée l'écrit, octets couverts, description courte.
struct SystemVariable { uint32_t addr, bytes; const char* name; const char* what; };
const std::vector<SystemVariable>& systemVariables();
// Celle qui couvre l'octet `off` de la ST-RAM, nullptr sinon.
const SystemVariable* systemVariableAt(uint32_t off);

// =============================================================================
//  Repère vidéo
// =============================================================================
// Géométrie d'une image en plans entrelacés : `planes` mots par groupe de 16
// pixels, `fetchBytes` octets lus par ligne, `strideBytes` d'une ligne à la
// suivante (fetch + saut LINEWID), `lines` lignes ; `shiftPx` = abscisse du
// premier pixel du groupe 0 (négative quand le scroll fin pousse la ligne à gauche).
struct ScreenGeometry {
    uint32_t base = 0;          // octet physique de la ST-RAM
    int      planes = 4;
    uint32_t fetchBytes = 160;
    uint32_t strideBytes = 160;
    int      lines = 200;
    int      shiftPx = 0;
};
// Écran ST ou STE : mode 0 basse, 1 moyenne, 2 haute résolution.
ScreenGeometry stScreenGeometry(uint32_t base, int mode, int lineWidthWords = 0,
                              int hscroll = 0, bool prefetch = false);
// Cellules de la ST-RAM couvertes par l'image : [first, end), bornées aux `ramBytes`
// octets de la ST-RAM (un écran posé près de la fin de la RAM s'y arrête).
struct CellSpan { uint32_t first = 0, end = 0; };
CellSpan screenCells(const ScreenGeometry& g, uint64_t ramBytes = uint64_t(1) << 32);
// Où une cellule apparaît : ligne d'écran, groupe de 16 pixels, plan, et premier
// pixel du groupe (scroll fin déduit). `skipped` : mot sauté (LINEWID).
struct ScreenSpot {
    bool shown = false, skipped = false;
    int  line = 0, block = 0, plane = 0;
    int  x0 = 0;
};
ScreenSpot screenSpot(const ScreenGeometry& g, uint32_t cell);
// L'inverse : la cellule d'un (ligne, groupe, plan).
uint32_t spotCell(const ScreenGeometry& g, int line, int block, int plane);


// =============================================================================
//  Fenêtre du débogueur (lot 3) : règles pures, sans ImGui
// =============================================================================
// Pas d'une grille ou d'un axe, en cellules (ou lignes) : la plus petite puissance
// de deux dont l'écart à l'écran atteint `minPx`. `pxPerUnit` ≤ 0 → 1 << 30.
uint32_t gridStep(double pxPerUnit, double minPx);
// Encre lisible sur un fond 0xAARRGGBB : vrai = encre SOMBRE (fond clair).
// Luminance Rec. 601 entière, seuil à mi-course.
bool darkInkOn(uint32_t argb);
// Taille d'une cellule (px) à partir de laquelle `chars` caractères y tiennent, une
// marge de 2 px de chaque côté comprise ; bornée à kMaxPixelsPerCell.
double readableZoom(double charW, double lineH, int chars = 4);
// Âge d'un accès lisible : "never" (date 0), "now" (moins d'une trame), "N fr ago"
// (moins de 100 trames), puis "x.x s ago" et "N s ago". `frameCycles` et `cpuHz` :
// cycles du bus par trame et par seconde (≤ 0 → PAL, 8 MHz).
std::string ageText(uint32_t stamp, uint32_t now, int64_t frameCycles, int64_t cpuHz);
// Adresse hexadécimale saisie : "$FC0000", "0xfc0000", "fc0000", espaces autour
// tolérés ; 1 à 8 chiffres. Faux sinon (out inchangé).
bool parseHexAddress(std::string_view text, uint32_t& out);
// Molette en lignes entières, sans perdre les fractions : `rest` (gardé par
// l'appelant) accumule ce que la troncature laisse, si bien que les petits deltas
// d'un trackpad finissent par faire défiler. Changement de sens : le reste repart de
// zéro. Valeur non finie ignorée.
int64_t wheelRows(float delta, float& rest);
// Nom d'un fichier d'export : .png ou .ppm (casse indifférente) ; sans extension,
// « .png » est ajouté (`path` modifié) ; toute autre extension (.jpg…) est refusée
// — l'export écrivait du PPM sous ce nom, en silence.
enum class ExportType : uint8_t { Png, Ppm, Unknown };
ExportType exportType(std::string& path);
// Déplacement d'une sélection au clavier, dans sa région : dx = ±1 cellule ;
// dy = ±1 ligne À L'ÉCRAN (−1 = vers le haut), donc vers les adresses hautes quand
// l'adresse basse est en bas. Une ligne finale incomplète borne le mouvement
// vertical à sa dernière cellule. Hors de la région, la sélection ne bouge pas.
CellRef stepCell(const Layout& l, CellRef c, int dx, int dy);
// Ordonnée canevas de la FRONTIÈRE basse d'adresse de la ligne `row` d'une colonne
// (la ligne `row` occupe l'intervalle entre rowEdge(row) et rowEdge(row + 1)).
double rowEdge(const Layout& l, const Column& c, uint32_t row);
// Contour d'une plage de cellules [lo, hi] (bornes incluses) d'une région : polygone
// en « escalier » de 4 à 8 sommets, en coordonnées du canevas. Vide si la région
// n'est pas affichée ou la plage vide.
struct CanvasPoint { double x, y; };
std::vector<CanvasPoint> segmentOutline(const Layout& l, const Column& col, const Segment& seg, uint32_t lo, uint32_t hi);
std::vector<CanvasPoint> rangeOutline(const Layout& l, Region r, uint32_t lo, uint32_t hi);
// Pages (de HeatMap) d'une région que la vue montre, par colonne visible : ce que
// Freeze copie. Intervalles [first, end) triés et fusionnés par région.
struct PageSpan { Region region; uint32_t first, end; };
std::vector<PageSpan> visiblePages(const Layout& l, const Transform& t, double w, double h);
// Rectangle (pixels de la vue) où poser l'image de glowImage d'une colonne : celui
// des texels, élargi d'un texel de lueur de chaque côté (le bord transparent).
void glowBounds(const ColumnImage& img, int gw, int gh, double& x0, double& y0, double& x1, double& y1);
// Maximum de référence du mode Cumulative : la puissance de deux ≥ max. Il ne
// change qu'au doublement : la colonne n'est pas recomposée en entier à chaque
// trame parce que la cellule la plus comptée l'a été une fois de plus.
uint32_t cumulativeReference(uint32_t maxCount);
// Plus grand compte des types affichés sur une LISTE de pages (changedPages) :
// les comptes ne font que croître entre deux effacements, le maximum d'une région
// se tient donc à jour sans relire les pages qui n'ont pas bougé.
uint32_t pagesMaxCount(const HeatMap& heat, Region r, uint8_t show, const std::vector<uint32_t>& pages);

// =============================================================================
//  Navigation et inspection (lot 4) : règles pures, sans ImGui
// =============================================================================
// ---- Les cellules les plus sollicitées (inspecteur, --heatmap-top) ------------------
// Couche détail requise (les comptes) : sans elle, aucune cellule.
struct HotCell {
    Region   region = Region::StRam;
    uint32_t cell = 0;
    uint32_t count = 0;
};
// Ordre total : compte décroissant, puis région, puis cellule (croissantes) — deux
// parcours de la même carte donnent la même liste.
bool hotterThan(const HotCell& a, const HotCell& b);

// Les N cellules les plus comptées par type, calculées PAR MORCEAUX : chaque step()
// parcourt au plus `pageBudget` pages allouées (les emplacements vides ne coûtent
// rien), et la liste publiée n'est remplacée qu'à la fin d'un parcours complet. Une
// carte de 14 Mo (3 584 pages) n'est donc jamais triée en une trame : à 32 pages
// par trame (la fenêtre), un parcours prend 112 trames. Coût d'une page : une
// comparaison par cellule et par type touché (seuil du tas) ; le tas ne bouge que
// pour un candidat — à chaque cellule au pire (comptes croissants avec l'adresse).
// Effacement de la carte (époque) ou couche détail coupée : parcours repris de zéro,
// liste publiée vidée — elle désignerait des comptes qui n'existent plus.
class HotList {
public:
    static constexpr int kDefault = 12;
    explicit HotList(int n = kDefault) : n_(n < 1 ? 1 : n) {}
    // Vrai quand un parcours vient de s'achever (liste publiée renouvelée).
    bool step(const HeatMap& heat, std::size_t pageBudget);
    void restart();
    const std::vector<HotCell>& top(int kind) const { return pub_[kind & 3]; }
    bool     ready() const { return ready_; }   // un parcours publié depuis l'invalidation
    uint64_t passes() const { return passes_; }
    std::size_t pagesScanned() const { return scanned_; }   // instrumentation (tests)
private:
    int n_;
    std::vector<HotCell> heap_[kKinds], pub_[kKinds];
    int      region_ = 0;
    std::size_t slot_ = 0;
    uint64_t epoch_ = ~uint64_t(0);
    uint64_t passes_ = 0;
    bool ready_ = false;
    std::size_t scanned_ = 0;
};
// Parcours complet d'un coup (headless, tests) : les N plus comptées d'un type.
std::vector<HotCell> hottest(const HeatMap& heat, int kind, int n);

// ---- Plage de cellules (Maj + glisser) ---------------------------------------------------
struct CellRange {
    bool     valid = false;
    Region   region = Region::StRam;
    uint32_t lo = 0, hi = 0;          // cellules de la région, bornes INCLUSES
    uint32_t cells() const { return valid ? hi - lo + 1 : 0; }
};
// La plage entre deux cellules d'une même région, dans l'ordre des adresses ;
// régions différentes ou cellule invalide → plage invalide.
CellRange spanCells(CellRef a, CellRef b);
// Ce que la plage a vu depuis Clear : cellules touchées par type et au moins une
// fois, accès comptés (couche détail ; 0 sans). Les pages froides d'un type ne sont
// pas lues (Page::last). Borné par la plage : l'appelant ne le relance qu'au
// changement de plage ou à cadence réduite.
struct RangeSummary {
    uint32_t cells = 0;
    uint32_t touched[kKinds] = {0, 0, 0, 0};
    uint32_t anyTouched = 0;
    uint64_t counts[kKinds] = {0, 0, 0, 0};
};
RangeSummary summarizeRange(const HeatMap& heat, const CellRange& range);
// Surveillance d'une plage : les intervalles d'ADRESSES CPU à donner aux
// watchpoints de plage du débogueur (Cpu68k::setWatchRange, un test par accès quelle
// que soit la taille). Un seul, sauf quand la plage franchit la moitié de la
// cartouche (deux fenêtres CPU disjointes) : deux. Bornes incluses, arrêtées au
// dernier octet de la région. Plage invalide : aucun.
struct WatchSpan { uint32_t lo = 0, hi = 0; };
std::vector<WatchSpan> watchSpans(const MemoryMap& map, const CellRange& range);

// ---- Historique de navigation (Go to, sauts ; Alt+← / Alt+→) ---------------------------------
// Un endroit de la carte : la cellule visée (sélection, sinon le centre de la vue ;
// invalide = carte entière) et le zoom.
struct NavSpot {
    CellRef cell;
    double  zoom = 0;
    bool    whole = false;            // la vue était au cadrage complet
    bool    selected = false;         // `cell` était la sélection (sinon : le centre)
};
// La même cellule dans une autre disposition (colonnes affichées ou masquées depuis) :
// colonne recalculée, invalide si sa région n'est plus affichée.
CellRef relocateCell(const Layout& l, CellRef c);
// Pile bornée à la manière d'un navigateur : un saut empile l'endroit QUITTÉ et
// oublie l'avant ; reculer rend l'endroit précédent et garde l'endroit courant pour
// avancer. Au-delà de la borne, le plus ancien est oublié.
class NavHistory {
public:
    static constexpr std::size_t kDefault = 64;
    explicit NavHistory(std::size_t cap = kDefault) : cap_(cap ? cap : 1) {}
    void jumped(const NavSpot& from);
    bool back(const NavSpot& here, NavSpot& out);
    bool forward(const NavSpot& here, NavSpot& out);
    bool canBack() const { return !back_.empty(); }
    bool canForward() const { return !fwd_.empty(); }
    std::size_t backSize() const { return back_.size(); }
    void clear() { back_.clear(); fwd_.clear(); }
private:
    std::size_t cap_;
    std::vector<NavSpot> back_, fwd_;
};

// ---- Minicarte ---------------------------------------------------------------------------
// Vignette de la carte entière au cadrage complet, dans un coin de la vue, avec le
// cadre de ce que la vue montre. Taille : `frac` de la vue (même rapport que la vue
// en mode fill, celui du canevas sinon), le plus grand côté borné à `maxPx`, au
// moins kMinimapMinPx de côté — sinon pas de vignette. Coin : bas-droite,
// bas-gauche, haut-droite, haut-gauche, le premier qui ne couvre pas la sélection
// (selX, selY : son centre à l'écran) ; aucun ne convient → bas-droite.
constexpr double kMinimapMinPx = 48.0;
struct Minimap {
    bool      shown = false;
    double    x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // pixels de la vue
    Transform t;                                // canevas → vignette (origine x0, y0)
    int       corner = 0;                       // 0 BD, 1 BG, 2 HD, 3 HG
};
// La vignette n'a de sens que zoomé : faux au cadrage complet.
bool minimapWanted(const Layout& l, const Transform& view, double w, double h);
Minimap placeMinimap(const Layout& l, double w, double h, bool fill, double frac, double maxPx,
                     double margin, bool haveSel, double selX, double selY);
// Cadre de la vue principale dans la vignette, borné à la vignette (pixels de la vue).
void minimapFrame(const Minimap& m, const Transform& view, double w, double h,
                  double& x0, double& y0, double& x1, double& y1);
// Point de la vue (px, py) dans la vignette → point du canevas ; faux hors vignette.
// `clampInside` : un glisser qui sort de la vignette reste sur son bord.
bool minimapToCanvas(const Minimap& m, const Layout& l, double px, double py, bool clampInside,
                     double& cx, double& cy);

// ---- Composition à la résolution du framebuffer (écran haute densité) -------------------
// La vue en pixels LOGIQUES (t, w, h) devient la même vue en pixels du framebuffer
// (× scale) : seules les échelles et la taille changent, le panoramique (en unités du
// canevas) est le même. Les coordonnées d'une ColumnImage composée ainsi sont des
// pixels du framebuffer : diviser par `scale` pour dessiner.
Transform scaledTransform(const Transform& t, double scale);

// ---- Repères écrits sur la carte : jamais coupés, jamais l'un sur l'autre ---------------
// Axe des adresses (bande à gauche de la carte) pour une colonne : une étiquette par
// pas de lignes (gridStep sur 1,6 × lineH), plus celle de la ligne du repère (survol
// ou sélection : `focusSeg` ≥ 0, ligne `focusRow` de la colonne). `tick` = ordonnée
// du trait (frontière basse d'adresse de la ligne, ou son milieu si la ligne est plus
// haute que le texte), `y` = haut du texte, pixels de la vue. Règle, à toute échelle
// et dans les deux sens d'axe : un trait hors de [0, h] n'a pas d'étiquette ; une
// étiquette est ENTIÈRE dans [0, h − lineH] (rentrée au bord si besoin) ; deux
// étiquettes sont à lineH + kAxisLabelGap l'une de l'autre au moins. En cas de conflit : le repère
// d'abord, puis les étiquettes à leur place, puis celles rentrées au bord. Triées par y.
constexpr double kAxisLabelGap = 2.0;
struct AxisLabel {
    int      seg = 0;           // segment de la colonne
    uint32_t row = 0;           // ligne de la colonne
    double   y = 0, tick = 0;
    bool     focus = false;
    bool     moved = false;     // rentrée dans la vue (hors de sa place idéale)
};
std::vector<AxisLabel> axisLabels(const Layout& l, const Transform& t, double w, double h, int column,
                                  double lineH, int focusSeg = -1, uint32_t focusRow = 0);
// Nom d'une région posé sur la carte : idéalement en `ideal` (haut du texte), la
// plage occupant [rangeTop, rangeBot) à l'écran. Rentré ENTIER dans la vue [viewTop,
// viewBot − lineH], et dans la plage si elle a la place ; faux si la plage n'est pas
// à l'écran ou la vue plus basse que le texte.
bool placeTag(double ideal, double rangeTop, double rangeBot, double viewTop, double viewBot, double lineH,
              double& y);

// ---- Raccourcis imprimables de la carte, par CARACTÈRE ----------------------------------
// Une touche imprimable est reconnue par le caractère que la disposition hôte lui
// donne (glfwGetKeyName, sans modificateur), pas par sa position QWERTY : « + » et
// « − » sont ailleurs sur un AZERTY (Mac : « = » au 3ᵉ rang, « - » à la place du « = »
// QWERTY ; PC : « - » sur le 6). '+' ou '=' → ZoomIn (« = » est le « + » non décalé
// des deux), '-' → ZoomOut, 'c' → Clear, 'g' → GoTo (avec Ctrl). Le pavé numérique,
// les flèches, Home, Échap et Entrée ne dépendent pas de la disposition.
enum class MapKey : uint8_t { None, ZoomIn, ZoomOut, Clear, GoTo };
MapKey mapKeyForChar(uint32_t ch);

// ---- Minicarte lisible d'un coup d'œil ---------------------------------------------------
// Couleur d'un texel de la vignette : tout accès encore visible relevé d'au moins
// kMiniFloor (ordre des niveaux conservé : floor + k × (255 − floor) / 255), fond
// éclairci de kMiniBgLift pour que les colonnes se détachent du cadre. Vide → 0.
constexpr uint8_t kMiniFloor = 150;
constexpr uint8_t kMiniBgLift = 22;
uint32_t minimapColor(const HeatCell& c);
// Recolore les rangées [dirty0, dirty1) d'une image composée pour la vignette.
void boostMinimap(ColumnImage& img);

}  // namespace neost::heatview
