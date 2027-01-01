// =============================================================================
//  Videl.hpp — Puce vidéo du Falcon030 (VIDEL) : registres, géométrie, cadence,
//  rendu ligne par ligne, compteur vidéo.
//
//  Objet par instance, sans état global. Le Bus lui route $FF8200-$FF82FF et la
//  palette $FF9800-$FF9BFF sur le profil Falcon ; le Shifter lui demande à chaque
//  début de trame sa géométrie (cycles par ligne, lignes par trame, fenêtre d'affichage)
//  et lui fait rendre chaque ligne affichée à la fin de son Display Enable.
//
//  Modèle, en bref (sources et grades dans Videl.cpp) :
//   - compteurs en unités d'horloge de la base de temps (TGC) : une demi-ligne vaut
//     HHT + 2 unités, une trame VFT + 1 demi-lignes ; registres verticaux en
//     demi-lignes ;
//   - horloge : 25,175 MHz (VCO bit 2) ou VID32MHZ, c'est-à-dire le quartz du bus ;
//     diviseur 16 en mode compatible ST, sinon d'après VMD et le moniteur ;
//   - bordures d'après HBE/HBB/HDB/HDE et VBE/VBB/VDB/VDE, aucune en monochrome ;
//   - 1, 2, 4, 8 plans, 16 bits (RGB565, mode overlay RGB555 + X), palette ST
//     (STE 12 bits) ou Falcon (RGB666), défilement fin $FF8264/65, doublage de ligne,
//     entrelacé.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Les formules des décalages de bordure,
//  la programmation par $FF8260 et la règle de profondeur reprennent Hatari
//  src/falcon/videl.c (c) the Hatari developers, GPL v2 ou ultérieure : voir
//  Videl.cpp et packaging/licenses/THIRD-PARTY.txt.
// =============================================================================
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/FalconRam.hpp"

class StateArchive;

class Videl {
public:
    // M1:M0 du connecteur vidéo, relus dans $FF8006 bits 7-6 ([B] Toolkit v1.1 Hardware.14-15).
    enum class Monitor : uint8_t { Mono = 0, Rgb = 1, Vga = 2, Tv = 3 };

    // Limite de PRÉSENTATION de l'image (bordures comprises), annoncée aux frontends.
    // Largeur : 2048. [C] « 1600 x 600 » (Archangel, 1995) programme LWD = $190 (400 mots,
    // 1 600 pixels en 4 plans), VMD = $A (une horloge par pixel, entrelacé) sur les timings
    // RGB de TOS ; le texte de la démo dit l'avoir vue sur un SC1224. La limite de 1 024 en
    // coupait les 576 derniers pixels. [F] Largeur la plus grande que le VIDEL sert
    // vraiment : bornée par sa ligne (HHT), non relevée.
    static constexpr int kMaxWidth = 2048;
    static constexpr int kMaxHeight = 1024;
    // Plus grande image gardée dans un état : 896 × 640, au-dessus du RGB entrelacé avec
    // bordures et du VGA. RetroArch réserve la taille annoncée pour chaque retour en arrière ;
    // y compter 2048 × 1024 pixels triplait l'état du Falcon. Au-delà, l'image n'est pas dans
    // l'état : la trame suivante la redessine, et l'entrelacé garde l'autre champ à l'écran.
    static constexpr size_t kMaxStatePicture = size_t(896) * 640;
    // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 2 (p. PDF 156) : U41 « 25.175MHZ » → L121 → 25M ;
    //     f. 4 (p. 158) : CLK25 (br. 73) du VIDEL U34 ← 25M.
    static constexpr int64_t kOsc25Hz = 25175000;   // [B] Service Guide, nomenclature « OSC 25.175MHZ »

    // Registres décodés par la puce : plage du Shifter et palette Falcon.
    static bool decodes(uint32_t a) {
        return (a >= 0xFF8200u && a <= 0xFF82FFu) || (a >= 0xFF9800u && a <= 0xFF9BFFu);
    }

    Videl() { reset(); }
    void reset();                                       // /RESET système
    void setMonitor(Monitor m) { monitor_ = m; }
    Monitor monitor() const { return monitor_; }
    // Horloge du faisceau : cycles du bus écoulés depuis le début de la trame (−1 : inconnue).
    void setBeamClock(std::function<int64_t()> fn) { beam_ = std::move(fn); }

    uint8_t read8(uint32_t a);
    // `width` : taille de l'accès CPU (1 octet, 2 mot, 4 long), pour la réplication d'octet.
    void write8(uint32_t a, uint8_t v, int width = 1);

    // --- Mode courant, d'après les registres --------------------------------------
    int bpp() const;                                    // 1, 2, 4, 8 ou 16
    bool stCompatible() const { return stShifter_; }    // dernière écriture : $FF8260
    uint32_t base() const;
    bool     beforeFirstFetch() const;                              // $FF8201/03/0D, alignée
    int cyclesPerPixel() const;                         // horloges de base par pixel (VMD)
    int divider() const;                                // horloges de base par unité TGC
    int64_t baseHz(int64_t busHz) const;                // 25,175 MHz ou VID32MHZ
    uint16_t reg16(unsigned off) const;                 // registre mot à $FF82xx (off pair)
    // Palette Falcon $FF9800-$FF9BFF (R G 0 B), lue sans effet de bord (débogueur).
    uint8_t falconPaletteByte(unsigned i) const { return falconPal_[i & 1023u]; }

    // Image : zone active et bordures, en pixels de l'image présentée.
    struct Layout {
        bool valid = false;
        int bpp = 4;
        int xsize = 0, ysize = 0;                       // zone affichée
        int left = 0, right = 0, top = 0, bottom = 0;   // bordures
        int width = 0, height = 0;                      // image présentée
        int dbl = 1;                                    // lignes doublées (VMD bit 0)
        bool interlace = false;                         // VMD bit 1
    };
    Layout layout() const;

    // Cadence : géométrie de la trame en cycles du bus. Une « ligne » NeoST est une
    // ligne SOURCE : deux lignes du moniteur en mode doublé.
    struct Timing {
        bool valid = false;
        int cyclesPerLine = 0, linesPerFrame = 0;
        int displayLines = 0, dispStartLine = 0;
        int lineStartCycle = 0, lineEndCycle = 0;      // Display Enable dans la ligne
        int dbl = 1;
        bool interlace = false;
        int unitsPerLine = 0;                           // 2 × (HHT + 2)
        int halfLines = 0;                              // VFT + 1
        double unitCycles = 0;                          // cycles du bus par unité TGC
        double lineHz = 0, fieldHz = 0;
    };
    Timing timing(int64_t busHz, int field) const;

    // Ligne NeoST telle que le VIDEL la prend à son début (cf. Videl.cpp, « Balayage ») :
    // longueur, Display Enable et durée d'un pixel, d'après les registres horizontaux, VCO
    // et VMD bits 3-2 du moment ; fenêtre visible (HBE, HBB) et largeur lue (LWD) de la
    // ligne ; ligne affichée et ligne effacée d'après les registres verticaux comparés au
    // compteur (format v81). Sans bourrage (15 × 32 bits) : sérialisée par podVec.
    struct LineTiming {
        int32_t start = 0;                              // cycle du bus depuis le début de la trame
        int32_t cycles = 0;                             // longueur de la ligne
        int32_t deStart = 0, deEnd = 0;                 // Display Enable dans la ligne
        int32_t units = 0;                              // unités TGC de la ligne NeoST
        int32_t div = 0;                                // horloges de base par unité
        int32_t clk25 = 0;                              // VCO bit 2 : 25,175 MHz
        int32_t pixNum = 1, pixDen = 1;                 // durée d'un pixel / celle de la trame
        int32_t pixels = 0;                             // pixels du DE (LWD de la ligne)
        int32_t visStart = 0, visEnd = 0;               // fin de HBE, début de HBB (cycles de la ligne)
        int32_t hStart = 0, hEnd = 0;                   // début et fin vrais de la ligne (compteur à 0)
        int32_t flags = kLineDisplay;                   // kLineDisplay, kLineBlank
    };
    static constexpr int32_t kLineDisplay = 1;          // VDB ≤ compteur < VDE
    static constexpr int32_t kLineBlank = 2;            // hors de la fenêtre VBE … VBB
    static constexpr int32_t kLinePair = 4;             // première ligne d'une paire doublée en cours de trame
    static constexpr int32_t kLineRepeat = 8;           // seconde ligne de la paire : même adresse
    // Ligne `line` affichée (Timer B, rendu) : latchée à son début, sinon d'après les
    // registres verticaux du moment.
    bool lineDisplayed(int line) const;
    // Ligne qui compte pour le Timer B : affichée, une seule fois par paire doublée.
    bool lineCounted(int line) const;
    // Lignes de la trame en cours d'après VFT au moment présent (comparé en direct au
    // compteur vertical), au moins `cur` + 1 : la trame finit au plus tard avec la ligne en cours.
    int liveLinesPerFrame(int cur) const;
    // Le compteur vertical a atteint VBB au début de la ligne `line` (registre du moment) :
    // la VBL du champ tombe à la première ligne où c'est vrai (cf. Videl.cpp, « VBL »).
    bool vblAtLine(int line) const;
    // Frontière de ligne (Machine, à chaque HBL de la grille du VIDEL) : latche la ligne
    // `line`, qui suit la précédente, et rend sa longueur en cycles du bus.
    int startLine(int line);
    // Ligne `line` de la trame : celle latchée, sinon extrapolée de la dernière (lignes à
    // venir) ou de la trame (lignes négatives, aucune ligne latchée).
    LineTiming lineTiming(int line) const;

    // --- Trame ----------------------------------------------------------------------
    // Verrouille cadence, image et base ; `field` alterne d'une trame à l'autre.
    void beginFrame(int64_t busHz);
    const Timing& frameTiming() const { return frame_.timing; }
    const Layout& frameLayout() const { return frame_.layout; }
    int framePixelCycles() const { return frame_.refCpp; }
    int field() const { return field_; }
    // Rend la ligne affichée `y` (0 … displayLines − 1), à la fin de son DE : mode latché
    // au début du DE, palette rejouée au pixel (écritures datées pendant le DE).
    void renderLine(int y, const uint8_t* ram, std::size_t ramSize);
    // Toute l'image d'un bloc, entrelacé compris (repli sans cadence VIDEL).
    void renderAll(const uint8_t* ram, std::size_t ramSize);
    // Bordures (haute, basse, gauche, droite), à la fin de la trame, chaque pixel avec la
    // couleur de bordure de son instant.
    void finishFrame();
    bool hasPicture() const { return frame_.layout.valid && !picture_.empty(); }
    const std::vector<uint32_t>& picture() const { return picture_; }
    int pictureWidth() const { return picW_; }
    int pictureHeight() const { return picH_; }
    // Étendue horizontale du DE, bord droit exclu, sur les lignes de l'image.
    void pictureHorizontalSpan(int& left, int& right) const;
    int activeLeft() const { return frame_.layout.left; }
    int activeTop() const { return frame_.layout.top; }
    // Base latchée au début de la trame : celle de l'image présentée (éditeur de dessin).
    uint32_t frameBase() const { return frame_.base; }

    // Attente due à la lecture vidéo en ST-RAM pour un accès de `cycle` horloges commencé `ahead`
    // horloges après le faisceau, en horloges de 16 MHz (cf. core/FalconRam.hpp).
    int ramWait16(int halfBusCycle, int ahead = 0, int cycle = 4) const;
    falcon_ram::Occupation ramOccupation(int halfBusCycle, int ahead, int cycle) const;
    uint32_t counter() const;                           // $FF8205/07/09 au faisceau courant

    void serialize(StateArchive& ar, bool hasFetch = true);

private:
    // Mode d'une ligne : ce que le VIDEL prend au début du DE de chaque ligne (cf. Videl.cpp,
    // « Balayage »). Profondeur, palette ST ou Falcon, banque, largeur lue, défilement fin.
    struct LineMode {
        uint8_t stShift = 0;
        bool stShifter = false;
        uint16_t spshift = 0;
        uint16_t lwd = 0;
        uint16_t fetch = 0;                             // mots lus pendant le DE, LWD au moins (deWords)
        uint8_t scroll = 0;
        bool prefetch = false;
    };
    // Écriture de palette tombée dans le DE de la ligne en cours, rejouée au pixel `x`.
    // `slot` < 16 : registre ST ; sinon octet `slot − 0x100` de la palette Falcon. Sans
    // bourrage (4 × 16 bits) : sérialisé par podVec.
    struct PalWrite {
        int16_t x = 0;
        uint16_t slot = 0;
        uint16_t before = 0, after = 0;
    };
    static constexpr std::size_t kMaxPalWrites = 4096;   // borne par ligne (au-delà : perdues)

    struct Frame {
        Timing timing;
        Layout layout;
        uint32_t base = 0;                              // base latchée au début de trame
        uint32_t fieldOffset = 0;                       // entrelacé : ligne impaire
        uint32_t stride = 0;                            // octets d'une ligne de l'image à la suivante
        uint32_t advance = 0;                           // octets d'une ligne affichée à la suivante
        uint32_t fetch = 0;                             // octets lus pendant le DE
        int scroll = 0;                                 // décalage fin (0 … 15)
        bool prefetch = false;                          // groupe supplémentaire lu
        bool noSignal = false;                          // horloge externe choisie, absente
        // Référence des lignes (format v79) : quartz du bus, début du DE dans le compteur
        // horizontal et marge NeoST de la trame (unités), pixel de la trame (horloges, VCO).
        int64_t busHz = 0;
        int32_t refStart = 0, refMargin = 0, refCpp = 1, refClk25 = 0;
        // Registres verticaux de la trame, dont l'image tient sa géométrie (format v81).
        int32_t vbb = 0, vbe = 0, vdb = 0, vde = 0;
    };
    // Partie horizontale d'une ligne d'après les registres du moment (cf. timing).
    struct HLine {
        bool valid = false;
        int units = 0;                                  // 2 × (HHT + 2), une ligne du moniteur
        int div = 0, cpp = 1;
        bool clk25 = false;
        double uc = 0;                                  // cycles du bus par unité
        int cycles = 0;                                 // ligne NeoST (doublage compris)
        int start = 0, len = 0;                         // DE : début (compteur) et durée, unités
        int half = 0;                                   // HHT + 2
        int hbe = 0, hbb = 0;                           // fenêtre visible, unités de chaque demi-ligne
    };
    // Position `u` (unités depuis le début vrai de la ligne `h`) en cycles de la ligne NeoST.
    double unitToCycle(const HLine& h, double u) const;
    HLine hline(int64_t busHz, int dbl) const;
    int deDelay() const;                                // de HDB à la broche DE, horloges de base
    // Ligne du faisceau `fc` : numéro, position dans la ligne, latch de la ligne.
    bool locate(int64_t fc, int& line, int64_t& pos, LineTiming& lt) const;
    int linePixel(const LineTiming& lt, int64_t pos) const;   // pixel de la ligne à `pos`
    // Pixels de l'image couverts par le DE de la ligne : [x0, x1).
    void lineSpan(const LineTiming& lt, int& x0, int& x1) const;
    bool lineIsFrame(const LineTiming& lt) const {
        return lt.deStart == frame_.timing.lineStartCycle && lt.pixNum == lt.pixDen
               && lt.pixels == frame_.layout.xsize;
    }
    // Ligne peinte comme le veut la trame pour une rangée active ou de bordure : DE (rangée
    // active), fenêtre visible, affichage, effacement.
    bool lineBordersAsFrame(const LineTiming& lt, bool active) const;
    int deWords(int bpp) const;                         // mots que le DE demande : LWD, ou plus si HDE le prolonge
    int linePixels() const;                             // pixels du DE d'après deWords et la profondeur
    // Drapeaux verticaux d'une ligne d'après les registres du moment (cf. startLine).
    int32_t verticalFlags(int line) const;
    int32_t doubledFlags(int32_t flags, int32_t previous) const;
    // Fenêtre visible (HBE, HHT + 2 + HBB) et bornes vraies d'une ligne (premier moniteur en
    // doublé), en cycles de la ligne NeoST.
    void visibleWindow(const HLine& h, LineTiming& l) const;
    // Couleur de bordure datée dans la trame (cycle du faisceau depuis le début de la
    // trame). Sans bourrage (2 × 32 bits) : sérialisé par podVec.
    struct BorderChange {
        int32_t t = 0;
        uint32_t argb = 0;
    };
    static constexpr std::size_t kMaxBorderChanges = 65536;   // borne par trame
    uint8_t read8Const(unsigned off) const;             // registres sans effet de bord
    uint32_t lineAddress(int y) const;
    LineMode shiftMode() const;                         // profondeur seule, sans fetch
    LineMode currentMode() const;
    static int bppOf(const LineMode& m);
    uint32_t lineFetch(const LineMode& m) const;        // octets lus pendant le DE
    uint32_t lineAdvance(const LineMode& m) const;      // octets d'une ligne affichée à la suivante
    bool beamInDe(int& y, int& x) const;                // faisceau dans le DE de la ligne à rendre
    void latchMode();                                   // avant une écriture de registre de mode
    int pipelinePixels(int bpp) const;                  // pixels entre la broche DE et l'image
    int paletteLag() const { return pipelinePixels(frame_.layout.bpp) + 1; }
    void logPalette(uint16_t slot, uint16_t before, uint16_t after);
    void repaintLate();                                 // après l'écriture journalisée
    void renderRow(int py, uint32_t addr, const LineMode& m, bool replay, const uint8_t* ram,
                   std::size_t ramSize, const LineTiming* lt = nullptr);
    void renderPixels(uint32_t* dst, uint32_t addr, const LineMode& m, bool replay,
                      const uint8_t* ram, std::size_t ramSize, int count = -1);
    uint32_t borderColor(const LineMode& m, const uint16_t* stp, const uint8_t* fp) const;
    void logBorder();                                   // après une écriture de palette ou de mode
    void paintBorders();
    void paintBorderSpan(uint32_t* row, int x0, int x1, int64_t t0) const;
    static uint32_t falconArgb(const uint8_t* fp, unsigned index);
    void buildColors(const LineMode& m, const uint16_t* stp, const uint8_t* fp, std::array<uint32_t, 256>& colors) const;
    void writeSt8260(uint8_t v);

    Monitor monitor_ = Monitor::Vga;
    std::function<int64_t()> beam_;

    // Registres.
    uint8_t baseHi_ = 0, baseMid_ = 0, baseLo_ = 0;
    uint8_t sync_ = 0;                                  // $FF820A bits 1-0
    uint16_t lof_ = 0;                                  // $FF820E, 9 bits
    uint16_t lwd_ = 0;                                  // $FF8210
    std::array<uint16_t, 16> stPal_{};                  // $FF8240-$FF825F, 12 bits
    uint8_t stShift_ = 0;                               // $FF8260 bits 1-0
    bool stShifter_ = false;                            // palette et timings compatibles ST
    uint8_t scroll64_ = 0, scroll65_ = 0;               // $FF8264/65 relus
    uint8_t scroll_ = 0;                                // décalage fin effectif
    bool scrollPrefetch_ = false;
    uint16_t spshift_ = 0;                              // $FF8266
    std::array<uint16_t, 9> hreg_{};                    // $FF8280-$FF8290 (HHC lu en direct)
    std::array<uint16_t, 7> vreg_{};                    // $FF82A0-$FF82AC (VFC lu en direct)
    uint16_t vco_ = 0, vmd_ = 0;                        // $FF82C0, $FF82C2
    std::array<uint8_t, 1024> falconPal_{};             // $FF9800-$FF9BFF, R G 0 B
    int32_t counterAdjust_ = 0;                         // écritures $FF8205/07/09 de la trame

    // Balayage en cours de trame : lignes déjà rendues et octets qu'elles ont parcourus,
    // mode latché au début du DE de la ligne `latchLine_`, écritures de palette de son DE.
    int linesDone_ = 0;
    uint32_t lineOffset_ = 0;
    bool latched_ = false;
    int latchLine_ = -1;
    LineMode latch_;
    int palLine_ = -1;
    std::vector<PalWrite> palLog_;
    // Dernière ligne rendue : ses derniers pixels sortent encore après la fin du DE (cf. paletteLag), une écriture
    // de palette les recolore. Hors état : une sauvegarde dans ces quelques cycles garde l'ancienne couleur.
    struct {
        int y = -1, py = 0, n = 0, from = -1;           // from : premier pixel à recolorer, -1 aucun
        LineMode mode;
    } late_;
    // Couleur de bordure au début de la trame, la dernière journalisée, et ses changements.
    uint32_t borderStart_ = 0xFF000000u;
    uint32_t borderNow_ = 0xFF000000u;
    std::vector<BorderChange> borderLog_;
    // Lignes commencées dans la trame (la 0 : celle de la trame), latchées à leur début.
    std::vector<LineTiming> lines_;
    static constexpr std::size_t kMaxLines = 4096;
    std::array<uint8_t, 4096> lateIdx_{};               // indices de late_ (au moins kMaxWidth)

    // Trame verrouillée et image.
    Frame frame_;
    int field_ = 0;
    std::vector<uint32_t> picture_;
    int picW_ = 0, picH_ = 0;
};
