// =============================================================================
//  Shifter.hpp — Puce vidéo de l'Atari ST (extraction du framebuffer).
//
//  PUR DÉCODEUR : le Shifter lit la RAM vidéo de façon planaire et produit un
//  buffer ARGB linéaire (Data-Oriented). Aucune dépendance graphique ici — le
//  frontend (GUI) téléverse pixels() dans une texture, le mode headless les
//  ignore ou les dump. C'est ce découplage qui permet de tourner sans GL/GLFW.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "core/ShifterPixels.hpp"
#include "core/BeamInspect.hpp"   // inspecteur du faisceau : géométrie, état des lignes (observation)
#include <algorithm>
#include <cstdint>
#include <array>
#include <functional>
#include <vector>

#include "core/StateArchive.hpp"
#include "core/Bus.hpp"

// Géométrie verrouillée d'une trame (A32 : sortie du Shifter pour être partagée avec VideoGlue).
struct VideoGeometry {
    int cyclesPerLine;    // 512 (50 Hz) / 508 (60 Hz) / 224 (71 Hz mono)
    // [B] STE : ST-4081 rév. A feuille 27, compteur rechargé à 200 en PAL, 250 en NTSC et 12 en mono, puis compté
    //     jusqu'à 511, plus une ligne de rechargement (déduit ; concorde avec le RTL gstmcu simulé en 50 et 60 Hz).
    int linesPerFrame;    // 313 / 263 / 501
    int displayLines;     // scanlines affichées (= height) : 200 couleur / 400 mono
    int lineStartCycle;   // début Display-Enable : 56 / 52 / 0
    int lineEndCycle;     // fin Display-Enable (→ rendu de la scanline) : 376 / 372 / 160
    // Numéro de la PREMIÈRE scanline affichée dans la trame (VDE_On), port des
    // constantes Hatari VIDEO_START_HBL_* : 63 (50 Hz) / 34 (60 Hz) / 34 (71 Hz).
    // Avant ce champ, NeoST faisait commencer l'affichage actif à la ligne 0 (pas
    // de bordure HAUTE dans la timeline) ; aligner sur VDE_On place l'affichage au
    // bon endroit de la trame (lignes 63..262 en 50 Hz) — prérequis du retrait de
    // bordures (les manipulations 50/60 Hz se font DANS les bordures haut/bas) et
    // corrige le décalage dLine du spec512. La fin d'affichage = dispStartLine +
    // displayLines (VDE_Off : 263 / 234 / 434).
    // [B] Monochrome : SM124 Service Manual, châssis MT-9, p. PDF 9 (Timing Chart) : VSYNC 1 ligne,
    // puis 34, 400 et 66 lignes, soit 501 ; ligne de 3 + 25 µs, 224 cycles à 8 MHz, dont 20 µs d'image
    // (160 cycles). L'origine de la ligne 0 par rapport à VSYNC n'y est pas : elle vient d'Hatari (grade D).
    int dispStartLine;
};

// État de la machine Glue vidéo (A32, 2026-11-11) : écritures freq/res datées de la trame, état
// par scanline (port SHIFTER_LINE), fenêtre verticale, curseur LIVE et grille réelle des débuts de
// ligne. Possédé par le Shifter (membre glue_), manipulé par VideoGlue.cpp ; prochain pas : ses
// méthodes. Les noms courts reprennent ceux d'Hatari quand ils existent (nStartHBL → startHBL).
class VideoGlue {
public:
    // Dernier Freq (bit1 de $FF820A) / dernière Res ($FF8260 & 3) VUS par la Glue —
    // port de ShifterFrame.Freq / ShifterFrame.Res : une réécriture de la MÊME
    // valeur est IGNORÉE par la machine Glue (Video_Sync_WriteByte [D] video.c:3056 @ f0736b24,
    // Video_WriteToGlueRes [D] video.c:1630 @ f0736b24 — `if (Freq == ShifterFrame.Freq) return;`).
    // Persistants À TRAVERS les trames ; remis à −1 SEULEMENT au reset (Video_Reset
    // [D] video.c:824-825 @ f0736b24), jamais à beginFrame. −1 = aucune écriture vue.
    int lastFreq = -1;
    int lastRes  = -1;
    // VDE_On LIVE pour le compteur vidéo $FF8205/07/09 (port du retrait de bordure
    // HAUTE de Hatari Video_Update_Glue_State / Video_EndHBL). Le compteur d'adresse
    // n'avance qu'à partir de la 1ʳᵉ ligne AFFICHÉE (VDE_On) ; une bascule 60 Hz dans
    // la bordure haute (ligne < 63) avance ce VDE_On à 34 (retrait haut), ce qui
    // fait monter $FF8209 PLUS TÔT. Les boucles d'auto-synchro fullscreen (Cuddly Demo)
    // sondent $FF8209 et S'EN SERVENT pour se verrouiller : sans VDE_On live, le compteur
    // ne monte qu'à la ligne 63 (50 Hz) et le verrouillage échoue → flicker. Mis à jour
    // par recordSyncWrite (écritures freq), lu par videoCounter. 50 Hz normal → reste 63
    // (zéro régression). Réinitialisé à beginFrame.
    int liveStartHBL = 63;
    // Une écriture freq($FF820A)/res($FF8260) datée, pour rejouer la machine Glue
    // hors-ligne en fin de trame (la timeline live est inchangée → zéro régression).
    struct SyncWrite { int32_t frameCycle; uint8_t val; bool isRes; };
    std::vector<SyncWrite> syncWrites;             // écritures freq/res de la trame
    bool   bordersTrick = false;                   // ≥1 ligne avec une bordure retirée
    // Moitié LATÉRALE du signal ci-dessus (≥1 ligne affichée dont le DE déborde des
    // cycles nominaux) — calculée séparément par replayGlue. NON SÉRIALISÉE À DESSEIN :
    // entièrement re-dérivée à chaque finishFrame, elle ne pilote que le CADRAGE de
    // l'interface. La sérialiser imposerait un bump du format de save-state pour un
    // champ cosmétique dont la valeur est reconstruite à la trame suivante.
    bool   sideTrick = false;
    int    sideTrickLines = 0;                     // NOMBRE de lignes élargies (cf. sideTrick)
    // État d'affichage d'UNE scanline, port de Hatari SHIFTER_LINE. Calculé par le
    // replay Glue (replayGlue) puis consommé par le rendu fenêtré (renderGlueFrame).
    enum class LateResolution : uint8_t { Unchanged, Stabilized, Other };
    struct GlueLine {
        int16_t  displayStartCycle;   // début DE (cycle dans la ligne) ; -1 = pas encore posé
        int16_t  displayEndCycle;     // fin DE (0/160/372/376/458/512…)
        int16_t  displayPixelShift;   // décalage pixels (<0 = vers la gauche)
        uint32_t borderMask;          // BORDERMASK_* (cf. Shifter.cpp)
        LateResolution lateResolution = LateResolution::Unchanged;  // recalculé au rejeu
    };
    std::vector<GlueLine> lines;               // état par scanline (taille lpf+2)
    bool lateHiOn = false;                     // rejeu STE : haute résolution posée dans (40, 56]
    // Hardscroll 4 px « LO/MED/LO » (Paulo Simoes, cf. VideoGlue::replayGlue) : chaque bascule
    // détectée change la phase du Shifter à partir de sa date. Dérivé des syncWrites à chaque
    // rejeu, donc NON SÉRIALISÉ : rien à sauver que les écritures ne portent déjà.
    struct PhaseEvent { int32_t frameCycle; int line; int phase; };   // phase après : 0/−4/−8/−12 px
    std::vector<PhaseEvent> phaseEvents;
    int medLine = -1, medCyc = -1;             // dernière bascule MED vue par le rejeu
    int hiLine = -1, hiCyc = -1;               // dernière bascule HAUTE vue par le rejeu (ligne stabilisée en haute, cf. updateGlueRes)
    std::vector<int64_t>* benchLineStarts = nullptr;    // banc seul : débuts de ligne vus par le rejeu
    std::vector<int64_t> benchStarts;
    int  vdeOn   = 63;                       // nStartHBL : 1ʳᵉ ligne affichée (peut baisser → top retiré)
    int  vdeOff     = 263;                      // nEndHBL : dernière ligne+1 (peut monter → bottom retiré)
    uint32_t vOverscan = 0;                     // V_OVERSCAN_* (NO_TOP/NO_BOTTOM/NO_DE…)
    int  blankLines = 0;                        // lignes blanches insérées (no-sync)
    // Snapshot Glue de la DERNIÈRE trame RENDUE — capturé à la fin de finishFrame()
    // après replayGlue(). Non écrasé par beginFrame_() : stable entre trames.
    int      snapStart      = 63;
    int      snapEnd        = 263;
    uint32_t snapVOverscan  = 0;
    int      snapBlankLines = 0;
    bool     snapBordersTrick   = false;
    bool     snapSideTrick      = false;   // cf. sideTrick (non sérialisé)
    int      snapSideTrickLines = 0;
    // Sortie du canal HBL_Pos/nCyclesPerLine de updateGlueState (−1 = pas de match
    // freq sur cette écriture ; sinon position IRQ HBL et longueur de ligne).
    int  hblPos     = -1;
    int  cyclesLine = -1;
    // LINELEN : grille réelle du chemin live — début (cycle-trame) de chaque ligne
    // atteinte, et longueur courante de la ligne en cours (déplacée par les matches).
    std::vector<int64_t> lineStart;
    int  liveLen = 512;
    int  screenRefreshRate = 50;                   // fréquence NOMINALE de l'écran (50/60), cf. replayGlue
    int         liveLine   = -1;   // dernière ligne initialisée (startHBL) par le live
    std::size_t liveWi     = 0;    // prochaine écriture syncWrites à consommer
    int         liveRes    = 0;    // res courante du curseur live (0/1/2)
    int         liveFreq50 = 1;    // freq courante du curseur live (bit1 $FF820A)
    // Ligne liveLine telle qu'elle était JUSTE AVANT son startHBL live (cf.
    // liveGlueCatchUp) : une écriture tardive de la ligne précédente la restaure puis
    // refait startHBL avec l'état à jour. Valide si preStartLine == liveLine. Transitoire,
    // NON SÉRIALISÉ : il ne vit qu'entre deux avances d'une même trame, et les états se
    // prennent entre deux trames (beginFrame remet liveLine et preStartLine à −1).
    GlueLine    preStart{ -1, 0, 0, 0 };
    int         preStartLine = -1;
    // --- Ce que la Glue sait de la trame et de la machine (A32, 2026-11-11) : posé par le Shifter
    // à chaque verrou de trame (Shifter::syncGlueFrame), jamais lu ailleurs que dans ses méthodes.
    enum : int { kLow = 0, kMedium = 1, kHigh = 2 };
    struct Frame {
        int           mode     = kLow;       // résolution verrouillée de la trame (0/1/2)
        uint8_t       sync     = 0x02;       // $FF820A verrouillé
        int           startRes = 0;          // $FF8260 au début de la trame
        VideoGeometry geo{};
    };
    Frame frame;
    const MachineType* machine = nullptr;               // profil du bus, lu EN DIRECT (pas un instantané)
    int wakeState = 3;                                  // configuration STF/Mega ST de cette instance
    std::function<int64_t()>          liveFrameClock;   // cycle live dans la trame
    std::function<void(int, int, int)> lineGeom;        // (ligne, hblPos, cyclesLine), Timer B
    std::function<bool(int)>          border336At;      // latch 336 px du STE sur la ligne (Shifter)

    // --- La machine Glue (VideoGlue.cpp) ---
    // Valeurs par défaut d'une ligne selon res/freq courants (port Video_StartHBL).
    void startHBL(int line, int curRes, int curFreqHz);
    // Port fidèle de Video_Update_Glue_State (chemin STF) : applique une écriture
    // freq/res au cycle `lineCycles` de la scanline `line` → met à jour la GlueLine
    // (DE start/end, BorderMask, PixelShift) et les bordures haut/bas (nStartHBL/End).
    void updateGlueState(int line, int lineCycles, bool writeToRes, int curFreqHz, bool wasHi);
    // V2 — post-traitement d'une écriture RES ($FF8260) APRÈS updateGlueState :
    // détections spécifiques aux bascules de résolution (Video_WriteToGlueRes,
    // [D] video.c:1637-1753 @ f0736b24) — overscan MED-RES (No Cooper/PYM), retrait gauche med
    // (LEFT_OFF_MED), variante courte STE, stab med et scrolls « hardware »
    // 13/9/5/1 px. `prevRes`/`newRes` = valeur $FF8260&3 avant/après l'écriture.
    void updateGlueRes(int line, int lineCycles, int prevRes, int newRes);
    // Hardscroll 4 px « LO/MED/LO » : remplit phaseEvents (cf. VideoGlue.cpp).
    void detectPhaseScroll(int line, int lineCycles, int32_t frameCycle, int prevRes, int newRes);
    // Machine Glue LIVE : curseur incrémental qui fait tourner startHBL/updateGlueState
    // AU FIL de la trame (mêmes structures que replayGlue, qui ré-écrase tout en fin de
    // trame). Permet à videoCounter() de refléter EN DIRECT la fenêtre DE réelle de la
    // ligne courante (bascules 60/50 mi-ligne : right-2, stop, retraits) — c'est ce que
    // mesurent les routines de calibration fullscreen (Enchanted Land) sur $FF8209.
    void liveGlueCatchUp(int targetLine);
    void updateLiveStartHBL(int32_t frameCycle, bool isRes, uint8_t val);
    // La scanline est-elle AFFICHÉE (Display-Enable vertical) d'après la machine
    // Glue LIVE ? Fenêtre nominale [VDE_On, VDE_Off) sans écriture freq/res ; avec
    // tricks, glue_.startHBL/glue_.endHBL + NO_DE par ligne (avance liveGlueCatchUp).
    // Pilote les tics Timer B event-count (Machine::onTimerB), comme Hatari
    // Video_AddInterruptTimerB recalculé par ligne.
    bool liveLineDisplayed(int line);
    // Signal VBlank reconstruit depuis la même histoire freq/res, en live et
    // au replay : aucun état supplémentaire dans les save-states.
    bool vblankAtLine(int scanline) const;
    // Rejoue la machine Glue sur les glue_.syncWrites de la trame (ligne par ligne :
    // StartHBL defaults + Update_Glue_State par écriture + détection top/bottom) →
    // remplit glue_.lines / glue_.startHBL / glue_.endHBL et arme glue_.bordersTrick.
    void replayGlue();

};

// Ce que le compteur vidéo lit de la Glue et du faisceau (A32, 2026-11-11). Le Shifter l'implémente ;
// le VIDEL du Falcon et la vidéo du TT, qui n'ont pas de Glue ST, en fourniront la leur. Valeurs
// simples seulement : aucun type interne du Shifter ne traverse l'interface.
class GlueView {
public:
    struct Frame { int cyclesPerLine; int displayLines; int lineStartCycle; bool hi; };
    virtual Frame    frame() const = 0;                 // géométrie verrouillée de la trame
    virtual bool     hasSyncWrites() const = 0;         // écritures freq/res dans la trame
    virtual void     catchUp(int line) = 0;             // machine Glue LIVE jusqu'à `line` (l'avance)
    virtual int      lineCount() const = 0;             // lignes Glue disponibles
    // État Glue d'une ligne : faux si son début de DE n'est pas encore posé.
    virtual bool     lineState(int line, int& displayStartCycle, uint32_t& borderMask) const = 0;
    virtual int      lineStartCount() const = 0;        // débuts de ligne réels (grille Glue)
    virtual int64_t  lineStart(int line) const = 0;
    virtual int      liveLine() const = 0;              // dernière ligne initialisée par le live
    virtual int      vdeStart() const = 0;              // VDE_On/Off : nStartHBL / nEndHBL d'Hatari
    virtual int      vdeEnd() const = 0;
    virtual int      blankLines() const = 0;
    virtual int      liveStartHBL() const = 0;          // fenêtre « sticky » historique
    virtual int      lineBytes(int scanline) const = 0; // octets lus sur la ligne (bordures)
    virtual int      scrollAdvance(int scanline) const = 0;
    virtual int      lineWidthWords() const = 0;        // line-offset STE $FF820F
    virtual bool     scrollPrefetch() const = 0;        // scroll fin armé avec prefetch
    virtual bool     steBorder() const = 0;             // latch 336 px du STE
    virtual void     traceSyncWrites() const = 0;       // diagnostic NEOST_VC_TRACE
protected:
    ~GlueView() = default;
};

// État du compteur vidéo ($FF8205/07/09), lu et avancé par VideoCounter.cpp (A32). Premier pas vers un objet
// à part entière : les méthodes restent sur Shifter, car elles lisent la machine Glue et le faisceau.
struct VideoCounter {
    uint32_t frameBase = 0;       // base latchée au début de trame (lecture bordure haute)
    uint32_t lineBase  = 0;       // adresse de début de la PROCHAINE ligne active à rendre
    int      lineY     = 0;       // index (0..disp-1) de cette ligne active
    int      delayedOffset = 0;   // écart compteur (écriture $FF8205/07/09 pendant le DE)
    int32_t  delayedAddr   = -1;  // adresse absolue (même écriture en bordure droite) ; −1 = rien
    int64_t  restartBase   = -1;  // base relatchée au restart de fin de trame ; −1 = pas encore, cf. restartVideoCounter
    int      restartLine   = 0;   // ligne absolue du restart effectué
    int      stopInc       = 0;   // ≙ VideoRasterDelayedInc (appliqué par endVideoLine)
    // Compteur réécrit pendant que la ligne se lit : à partir de l'octet `byte` de la ligne, les mots
    // viennent de l'adresse normale + `delta`. Huit suffisent (quatre MOVEP ou huit MOVE.B en 115 mots) ;
    // au-delà, la dernière remplace.
    struct Splice { uint16_t byte = 0; int32_t delta = 0; };
    static constexpr int kMaxSplices = 8;
    std::array<Splice, kMaxSplices> splices{};
    uint8_t  spliceCount   = 0;

    // --- Écritures (A32, 2026-11-11) : SEULES ces méthodes modifient l'état ci-dessus. Les
    // calculs qui dépendent de la Glue et du faisceau (octets lus par ligne, position, fenêtre
    // verticale) restent au Shifter, qui passe des valeurs : ces signatures dessinent
    // l'interface vers la Glue que le VIDEL et la vidéo du TT réutiliseront.
    // Le compteur matériel n'a que A1..A21 ([B] STE : ST-4081 feuille 15, PF010 à PF059 ; ST : [D] video.c:4423 @ f0736b24 « pVideoRaster & VideoMask »).
    static constexpr uint32_t kAddrMask = 0x3FFFFFu;
    enum class WriteMode { Immediate, DelayedAbsolute, DelayedRelative };

    void resetAll() { frameBase = 0; lineBase = 0; lineY = 0; restartBase = -1; restartLine = 0; }
    void clearPendingWrites() { delayedOffset = 0; delayedAddr = -1; spliceCount = 0; }
    void addSplice(int byte, int delta) {
        if (spliceCount < kMaxSplices) ++spliceCount;
        splices[spliceCount - 1] = { static_cast<uint16_t>(byte), delta };
    }
    // Écart d'adresse du mot placé à l'octet `byte` de la ligne en cours.
    int spliceDelta(int byte) const {
        int d = 0;
        for (int i = 0; i < spliceCount; ++i) if (byte >= splices[i].byte) d = splices[i].delta;
        return d;
    }
    void clearStopInc() { stopInc = 0; }
    void setStopInc(int inc) { stopInc = inc; }
    // Fin de VSYNC : retenir la dernière base, y compris une écriture après le
    // début du reload. Le compteur reste transparent pendant VSYNC : [D] GSTMCU
    // @ 4a6db7cc, vid_xll/vid_xlm/vid_xlh = wloc* & frame.
    void beginFrame(uint32_t videoBase, uint32_t mask) {
        frameBase   = videoBase & mask;
        restartBase = -1;
        lineBase    = frameBase;
        lineY       = 0;
    }
    // Trame rendue d'un bloc : `lines` lignes déjà committées depuis `base`.
    void latchFrame(uint32_t base, int lines) { frameBase = base; lineBase = base; lineY = lines; }
    void baseWritten(uint32_t base) {
        if (restartBase >= 0) restartBase = base & kAddrMask;
    }
    void restart(uint32_t base, int line) { restartBase = static_cast<int64_t>(base); restartLine = line; }
    // Fin d'une ligne active ([D] video.c:3853-3873, 4007, 4410-4423 @ f0736b24) : stride réel
    // `bpl`, `extra` (prefetch scroll + line-offset STE) sur une ligne affichée seulement, puis
    // les écritures différées et le décalage « Shifter arrêté », repli sur 22 bits.
    void advanceLine(int bpl, uint32_t extra, uint32_t mask) {
        lineBase += static_cast<uint32_t>(bpl);
        if (bpl > 0) lineBase += extra;
        if (delayedOffset != 0) {                      // écriture compteur pendant le DE
            lineBase += static_cast<uint32_t>(delayedOffset & ~1);
            delayedOffset = 0;
        }
        if (delayedAddr >= 0) {                        // écriture en bordure droite
            lineBase = static_cast<uint32_t>(delayedAddr);
            delayedAddr = -1;
        }
        if (stopInc != 0) {
            lineBase += static_cast<uint32_t>(stopInc);
            stopInc = 0;
        }
        lineBase &= mask;
        spliceCount = 0;
        ++lineY;
    }
    // Écriture $FF8205/07/09 : `an` nouvelle adresse, `cur` compteur courant (port de
    // Video_ScreenCounter_WriteByte, [D] video.c:5177 @ f0736b24).
    void applyWrite(uint32_t an, uint32_t cur, WriteMode mode) {
        switch (mode) {
            case WriteMode::Immediate:       lineBase = an; delayedOffset = 0; delayedAddr = -1; break;
            case WriteMode::DelayedAbsolute: delayedOffset = 0; delayedAddr = static_cast<int32_t>(an); break;
            case WriteMode::DelayedRelative:
                delayedOffset = static_cast<int>(an) - static_cast<int>(cur);
                delayedAddr = -1;
                break;
        }
    }
    // Adresse vidéo courante au cycle de trame `fc` (port de Video_CalculateAddress,
    // VideoCounter.cpp). Ne modifie pas le compteur ; avance la Glue LIVE par `glue.catchUp`.
    uint32_t read(int64_t fc, GlueView& glue, bool lineLenRead) const;
    // Auto-tests de la Glue seulement : place le compteur sur une ligne donnée.
    void setLineForTest(int y) { lineY = y; }
    void setLineForTest(uint32_t base, int y) { lineBase = base; lineY = y; }
};

class Shifter : private GlueView {
public:
    // Images du TT portées par l'état (serializeTtVideo), en octets : vides avant la première trame.
    std::size_t ttStateImageBytes() const { return (nativeFrame_.size() + ttRaster_.size()) * sizeof(uint32_t); }
    static constexpr int kFalconMaxWidth = Videl::kMaxWidth;     // limites de présentation du VIDEL
    static constexpr int kFalconMaxHeight = Videl::kMaxHeight;
    // Résolutions ST, sélectionnées par le registre $FF8260 :
    //   0 = basse  (320x200, 16 couleurs, 4 plans)
    //   1 = moyenne(640x200,  4 couleurs, 2 plans)
    //   2 = haute  (640x400, monochrome,  1 plan)
    enum class Mode : uint8_t { Low = 0, Medium = 1, High = 2 };

    explicit Shifter(Bus& bus);

    // Décode tout le framebuffer visible selon la résolution courante.
    void renderFrame();

    // --- Rendu scanline-par-scanline (cycle-accuracy, cf. docs/CYCLE_ACCURACY.md)
    //  `beginFrame()` verrouille la résolution ET la fréquence (50/60/71 Hz) de la
    //  trame (ni l'une ni l'autre ne peut changer en cours de décodage) ;
    //  `renderLine(y)` décode UNE ligne avec l'état COURANT des registres
    //  (palette/base vidéo) → les changements en cours de trame (rasters, scroll
    //  par base) s'appliquent ligne à ligne.
    void beginFrame();
    void renderLine(int y);

    // Fin de trame : si une image Spectrum 512 / du color-cycling a été détecté
    // (palette réécrite intra-ligne, cf. recordColorWrite), re-rend TOUTES les
    // lignes affichées avec une palette qui change AU CYCLE de chaque écriture
    // (port du modèle Hatari spec512.c → jusqu'à 512 couleurs). Sinon ne fait
    // rien : le rendu ligne-à-ligne (palette figée par ligne) suffit et reste
    // strictement inchangé (zéro régression hors spec512).
    void finishFrame();
    // Commit des scanlines TERMINÉES, appelé au HBL de chaque ligne (port de
    // l'appel Video_EndHBL du handler HBL d'Hatari, [D] video.c:3337 @ f0736b24) : la capture
    // lineSnap_ d'une ligne se fait à SA fin de ligne (~cycle 512). Cf. Shifter.cpp.
    void commitScanline(int line);
    bool spec512Active() const { return spec512Active_; }

    // Remise à zéro au RESET machine — port de Video_Reset ([D] video.c:810 @ f0736b24) : base
    // vidéo, registres STE (line-offset/scroll + modifications différées), compteur
    // vidéo matérialisé, dernier Freq/Res vus par la Glue (ShifterFrame.Freq/Res =
    // −1 → le filtre « même valeur ignorée » repart neutre) et état glue par-trame.
    // Ne touche PAS la palette (Video_Reset ne la réinitialise pas : le contenu des
    // registres couleur survit au reset, seul TOS la reprogramme). Appelé par
    // Machine::reset() (branché par l'orchestrateur).
    void reset();
    // Broche /RESET du 68000 (instruction RESET) : ce que la ligne RESB remet à zéro dans
    // la Glue (ST) ou le GST MCU (STE). `mono` vient du bit 7 du GPIP (moniteur branché).
    // Détail et preuves : Shifter.cpp.
    void resetGlue(bool mono);

    // Auto-test DÉTERMINISTE de la machine Glue (chemin STF) : injecte des écritures
    // freq/res synthétiques à des cycles EXACTS et vérifie l'état d'affichage résultant
    // (DisplayStartCycle/EndCycle/BorderMask, nStartHBL/nEndHBL) contre les valeurs
    // documentées d'Hatari (Video_Update_Glue_State). Valide les retraits gauche/droite/
    // haut/bas sans dépendre du timing CPU (≠ test 68k cycle-exact). Renvoie true si OK ;
    // détaille les échecs sur stderr. Appelé par neost-headless --glue-selftest.
    bool glueSelfTest();
    // Banc de la machine GLUE (tools/glue_bare_bench.cpp) : rejoue des écritures {ligne, cycle,
    // résolution ?, valeur} sur une trame basse résolution 50 Hz, puis lit une ligne.
    struct GlueProbe { int start, end, bytes; uint32_t mask; int64_t lineStart; };
    // Le faisceau est-il hors de la fenêtre DE horizontale de la ligne courante ? Fréquence courante, y compris
    // sur les lignes de bordure : c'est HDE1, pas DE. [D] gstmcu @ 4a6db7cc, hdegen.v, cf. DmaSound::liveCounter.
    bool outsideHorizontalDe();
    // Premier cycle frame-relatif ≥ fc hors de la fenêtre DE horizontale, même règle
    // qu'outsideHorizontalDe. La ligne courante vient de la grille réelle ; les suivantes
    // sont extrapolées sur la grille nominale. Sert à dater le fetch du son DMA (STE).
    int64_t fetchWindowFrom(int64_t fc);
    void glueBenchReplay(const std::vector<std::array<int, 4>>& writes, uint8_t sync = 0x02);
    GlueProbe glueBenchLine(int line) const;

    // NEOST_LINELEN : l'UNIQUE lecteur du verrou « longueurs de ligne par-ligne »
    // côté Machine (défaut ON, =0 pour l'A/B). L'attribution expérimentale côté
    // Shifter vit sur SON verrou (NEOST_LINELEN_ATTR, ON depuis le 2026-09-01) — l'historique du défaut
    // divergent et le segfault qui ont motivé la séparation : définition (A16).
    static bool lineLenEnv();

    // Auto-test DÉTERMINISTE du re-rendu Spectrum 512 (palette intra-ligne). Sans
    // boot ni oracle : remplit une RAM vidéo synthétique (tous pixels = index 1),
    // injecte des écritures palette DATÉES au cycle sur l'index 1, force le rendu
    // spec512 (finishFrame) et vérifie OCTET-EXACT la couleur de chaque pixel contre
    // le modèle attendu (position de bascule = f(kSpec512AlignCyc, géométrie)). Toute
    // dérive de l'alignement palette↔pixel (la cause classique du « scramble spec512 »)
    // décale les frontières et fait échouer le test. Renvoie true si OK ; détaille les
    // échecs sur stderr. Appelé par neost-headless --spec512-selftest.
    bool spec512SelfTest();

    // Horloge « live » = cycle EXACT dans la trame (delta intra-quantum CPU inclus)
    // au moment d'une écriture palette. Indispensable au spec512 : plusieurs
    // écritures par ligne doivent être datées au cycle près, pas au quantum.
    // Posée par Machine (sched.liveNow() - frameStart_). Cf. setBeamClock.
    void setLiveFrameClock(std::function<int64_t()> fn) { liveFrameClock_ = fn; glue_.liveFrameClock = std::move(fn); }

    // Géométrie d'une trame, dérivée de la résolution (mono = 71 Hz) et, en
    // basse/moyenne, de la fréquence 50/60 Hz ($FF820A bit1). Port des constantes
    // STF de `extern/hatari/src/includes/video.h` (CYCLES_PER_LINE_*,
    // SCANLINES_PER_FRAME_*, LINE_START/END_CYCLE_*). Verrouillée à beginFrame.
    using Geometry = VideoGeometry;                 // cf. VideoGeometry (A32 : partagé avec VideoGlue)
    // Géométrie de la trame VERROUILLÉE (cf. frameMode_/frameSync_, posés par beginFrame).
    Geometry geometry() const;
    // Longueur par défaut de la ligne qui COMMENCE d'après la FRÉQUENCE live ($FF820A
    // bit 1 : 512 / 508), lue par Machine::onHbl à chaque HBL indépendamment du verrou de
    // trame (≙ Hatari Video_StartHBL pour la fréquence ; mux de rechargement du compteur
    // hsc du GST MCU). La RÉSOLUTION n'entre pas ici : l'événement HBL de NeoST tombe
    // quelques cycles après le début de la ligne, quand une démo plein écran est encore
    // dans son impulsion hi-res de retrait de bordure gauche (504→8) — lire 224 à cet
    // instant raccourcissait des lignes que le GLUE (décision au rechargement, ~56)
    // garde pleines (Cuddly : 11 trames d'avance). La résolution vient donc du VERROU de
    // trame (frameMode_ : trame mono = 224) ; les lignes 224 isolées restent décidées par
    // les Freq_match 71 Hz du Glue (re-pose du HBL) et setHblShorten.
    int liveLineLength() const {
        if (nativeTiming()) return geometry().cyclesPerLine;
        return ((static_cast<int>(frameMode_) & 3) == 2) ? 224 : (sync & 0x02) ? 512 : 508;
    }
    bool frameTimingChanged() const {
        if (nativeTiming()) return false;
        const Geometry current = geometryFor(mode, sync);
        const Geometry latched = geometry();
        return current.cyclesPerLine != latched.cyclesPerLine
            || current.linesPerFrame != latched.linesPerFrame;
    }

    // Image présentée au frontend ou à un dump, en ARGB8888.
    bool hasNativeFrame() const { return !nativeFrame_.empty(); }
    const uint32_t* pixels() const { return hasNativeFrame() ? nativeFrame_.data() : frame_.data(); }
    int width()  const { return hasNativeFrame() ? nativeWidth_ : curW_; }
    int height() const { return hasNativeFrame() ? nativeHeight_ : curH_; }
    int activeHeight() const { return hasNativeFrame() ? nativeActiveH_ : curAH_; }
    int activeWidth() const { return hasNativeFrame() ? nativeActiveW_ : rasterWidth(); }
    int activeLeft() const { return hasNativeFrame() ? nativeActiveX_ : activeX_; }
    int activeTop()  const { return hasNativeFrame() ? nativeActiveY_ : activeY_; }
    int videlContentLeft() const { return nativeVidelLeft_; }
    int videlContentRight() const { return nativeVidelRight_; }
    int palTopBackgroundRows() const {
        return !hasNativeFrame() && supportsPalTop() ? activeY_ - kBorderTopLines : 0;
    }
    // Aspect d'un pixel de la dernière image VIDEL. Zéro hors image du VIDEL.
    int videlColumnUnits() const { return !ttFrame_ && hasNativeFrame() ? nativeVidelColumnUnits_ : 0; }
    int videlRowUnits() const { return !ttFrame_ && hasNativeFrame() ? nativeVidelRowUnits_ : 0; }
    // Lignes rendues par le chemin raster programmé par Machine.
    int rasterLines() const { return nativeTiming() ? ttGeometry_.displayLines : curAH_; }
    // État du Falcon (lot K) : trame du VIDEL côté Shifter (géométrie verrouillée, cadence),
    // après le VIDEL lui-même (Bus::serializeFalcon), dont l'image redevient celle affichée.
    void serializeVidelFrame(StateArchive& ar, bool hasPixelUnits);
    void serializeCounterWrites(StateArchive& ar) {   // format v94
        ar(counterWritten_); ar(counterSplit_); ar(vc_.spliceCount);
        ar.check(vc_.spliceCount <= VideoCounter::kMaxSplices, "Shifter::vc_.spliceCount hors bornes");
        for (VideoCounter::Splice& s : vc_.splices) { ar(s.byte); ar(s.delta); }
    }
    void serializePixelModel(StateArchive& ar) {      // format v95
        pixelModel_.serialize(ar);
        ar(frameStartScroll_); ar.check(frameStartScroll_ < 16, "Shifter::frameStartScroll_");
        ar.objVec(scrollDates_, 5, [](StateArchive& a, ScrollWrite& w) {
            a(w.frameCycle); a(w.count); a.check(w.count < 16, "Shifter::scrollDates_[].count >= 16");
        });
    }
    bool videlFrameShown();          // l'image affichée est celle que la reprise re-dériverait
    // La trame COURANTE retire-t-elle une bordure (overscan démo : haut/bas via
    // glue_.vOverscan, gauche/droite via glue_.bordersTrick) ? Signal MATÉRIEL de la Glue,
    // STABLE — PAS une détection au pixel. Le zoom kiosk s'en sert : cadre FIXE sur la
    // zone active par défaut, élargi à la zone LIVE uniquement quand ceci est vrai.
    bool bordersOpen() const { return glue_.bordersTrick || glue_.vOverscan != 0; }
    // La dernière trame rendue a-t-elle changé une couleur PENDANT ses lignes affichées
    // (raster, Spectrum 512) ? Lit les écritures palette datées de la trame (colorWrites_),
    // rejouées depuis la palette de début de trame : une écriture qui pose la valeur déjà en
    // place ne compte pas, ni celles des bordures haute et basse (gestionnaire de VBL).
    // Lu par l'éditeur de dessin, qui ne peut montrer qu'une palette ; aucun coût ailleurs.
    // Faux pour une image du TT ou du VIDEL (non suivies ici).
    bool paletteChangedInDisplay() const;
    // La trame EN COURS a-t-elle déjà changé une couleur PENDANT les pixels d'une ligne
    // affichée (entre le début et la fin du Display-Enable : Spectrum 512, color-cycling
    // intra-ligne) ? Ces lignes ne sont justes qu'après le re-rendu de finishFrame ; en
    // cours de trame, le tampon n'en a qu'une ébauche (palette figée par ligne). Un
    // raster posé dans la bordure ou au HBL ne compte pas. Lecture seule (débogueur :
    // image montrée à l'arrêt) ; faux pour le TT et le VIDEL.
    bool paletteChangedMidLine() const;
    // Zone affichée par la Glue LIVE en coordonnées buffer (kiosk overscan).
    // En mode standard : == activeTop()/activeHeight(). En overscan haut (EL, LX…) :
    // glue_.startHBL < 63 → liveTop() < activeTop(), liveHeight() > activeHeight().
    // Les lignes basses vides (glue_.blankLines) sont incluses dans liveHeight().
    // 63 serait le début d'affichage 50 Hz seulement : en 60 Hz il vaut 34, et coder
    // la valeur PAL en dur faisait rendre 0 sur une trame 60 Hz à bordure retirée —
    // le cadrage kiosk en concluait alors qu'aucune bordure basse n'était ouverte.
    int liveTop() const {
        return std::max(0, activeY_ + (glue_.vdeOn - geometry().dispStartLine));
    }
    int liveHeight() const {
        const int lt = liveTop();
        return std::min(curH_ - lt, (glue_.vdeOff + glue_.blankLines) - glue_.vdeOn);
    }
    // Snapshot de l'état Glue de la DERNIÈRE trame RENDUE (capturé en fin de
    // finishFrame, après replayGlue). Stable entre trames : les valeurs ne sont pas
    // écrasées par beginFrame_() du cycle suivant, contrairement à glue_.startHBL /
    // glue_.endHBL qui sont resettés à chaque début de trame. Le zoom kiosk DOIT
    // utiliser ces accesseurs (et non liveTop/liveHeight) pour éviter de lire l'état
    // de début de trame N+1 au lieu de fin de trame N.
    int snapLiveTop() const {
        if (hasNativeFrame()) return 0;
        return std::max(0, activeY_ + (glue_.snapStart - geometry().dispStartLine));
    }
    int snapLiveHeight() const {
        if (hasNativeFrame()) return nativeHeight_;
        const int lt = snapLiveTop();
        return std::min(curH_ - lt, (glue_.snapEnd + glue_.snapBlankLines) - glue_.snapStart);
    }
    bool snapBordersOpen() const { return !hasNativeFrame() && (glue_.snapBordersTrick || glue_.snapVOverscan != 0); }
    // Les DEUX MOITIÉS du signal ci-dessus, séparément. Le cadrage adaptatif en a
    // besoin : une bordure LATÉRALE retirée étend l'image en LARGEUR, une bordure
    // haute/basse en HAUTEUR — et les confondre élargit à 416 px une image qui n'en
    // occupe que 320 (cf. core/Framing.cpp, chantier Enchanted Land du 2026-09-02).
    bool snapSideBordersOpen() const { return !hasNativeFrame() && glue_.snapSideTrick; }
    // Nombre de lignes AFFICHÉES dont le DE déborde des cycles nominaux — la moitié
    // LATÉRALE du trick, en proportion et non en booléen (cf. Framing.cpp).
    int  snapSideTrickLines() const { return hasNativeFrame() ? 0 : glue_.snapSideTrickLines; }
    bool snapVertBordersOpen() const { return !hasNativeFrame() && glue_.snapVOverscan != 0; }

    // Fréquence verrouillée pour la trame. Une impulsion hi-res de bordure
    // ne transforme pas l'affichage couleur en écran mono dans le frontend.
    int refreshHz() const {
        if (ttFrame_) return ttResolution_ == 6 ? 72 : 60;
        if (videlFrame_) return videlHz_;
        if (frameMode_ == Mode::High) return 71;
        return (frameSync_ & 0x02) ? 50 : 60;
    }

    // Interface MMIO ($FF8200-$FF8260) appelée par le Bus.
    uint8_t read8(uint32_t addr);
    void    write8(uint32_t addr, uint8_t v) {
        if (!writeLog_) { write8Impl(addr, v); return; }
        write8Impl(addr, v);
        logWrite(addr, v);
    }

    // Inspecteur du faisceau (gui « Beam inspector ») : OBSERVATION seule, rien du timing.
    // Journal attaché fenêtre ouverte, nul sinon (core/VideoWriteLog.hpp).
    void setWriteLog(neost::VideoWriteLog* log) {
        if (log == writeLog_) return;
        writeLog_ = log;
        if (log) log->attached();
    }
    // Tampon ↔ faisceau tel que renderGlueFrame trace (ST, STE, Mega) ; invalide sur TT et Falcon.
    neost::beaminspect::PixelMap pixelMap() const;
    // État de la ligne dans la machine GLUE : à jour jusqu'au faisceau en cours de trame,
    // définitif après le rejeu de fin de trame. Faux hors des lignes connues, TT et Falcon.
    bool inspectLine(int line, neost::beaminspect::LineState& out) const;
    const std::array<uint16_t, 16>& frameStartPaletteView() const { return frameStartPalette_; }
    // Éditeur de dessin (gui/PaintEditor), lecture seule. Base de la trame présentée : latchée à
    // son début (vc_.frameBase ; ttFrameBase_ sur TT), et non le registre $FF8201/03/0D, qui
    // peut déjà désigner le tampon de la trame suivante (double tampon).
    uint32_t shownFrameBase() const { return ttFrame_ ? ttFrameBase_ : vc_.frameBase; }
    // Palette ($0RGB) de chaque colonne de la rangée `row` du tampon, rejouée comme
    // renderGlueFrame la rejoue (écritures datées depuis frameStartPalette_, même cycle par
    // colonne). Faux sur TT, Falcon, en haute résolution et hors du tampon.
    bool rowPalettes(int row, std::vector<std::array<uint16_t, 16>>& out) const;
    void    beforeTtPaletteChange();

    // Wakeup state STF — TRANCHÉ WS3 (défaut oracle Hatari ; NEOST_WS=1..4 pour
    // A/B). Détermine les positions horizontales de la Glue (+0/+3/+1/+2), la
    // position de l'IRQ HBL (cpl−4 en WS1, cpl sinon) et la VBL STF (60/64).
    // Machine s'en sert pour HBL/VBL ; le détail vit dans glue:: (Shifter.cpp).
    int wakestate() const { return machineHasWakeState(bus_.machine) ? glue_.wakeState : 3; }
    // Au changement de configuration, avant le reset ou la reprise de l'état.
    void setWakeState(int ws);


    // Position (cycle DANS la ligne) du tic Timer B en mode event-count, portée de
    // Hatari `Video_TimerB_GetDefaultPos` : on compte les FINS de ligne (DE_end+24)
    // par défaut, ou les DÉBUTS (DE_start+24) si l'AER du MFP sélectionne le front de
    // début (`startOfLine`). Les positions Display-Enable dépendent de la résolution
    // (haute = 71 Hz) et, en basse/moyenne, de la fréquence 50/60 Hz ($FF820A bit1).
    // Constantes de `extern/hatari/src/includes/video.h` (LINE_START/END_CYCLE_*).
    // Remplace l'ancienne position figée au cycle 400 (≙ 50 Hz / fin de ligne seule).
    int timerBLinePos(bool startOfLine) const {
        if (nativeTiming()) return startOfLine ? ttGeometry_.lineStartCycle : ttGeometry_.lineEndCycle;
        constexpr int kOffset = 24;          // TIMERB_VIDEO_CYCLE_OFFSET
        int de;
        if (mode == Mode::High)   de = startOfLine ? 0  : 160;   // 71 Hz mono
        else if (sync & 0x02)     de = startOfLine ? 56 : 376;   // 50 Hz (défaut PAL)
        else                      de = startOfLine ? 52 : 372;   // 60 Hz
        return de + kOffset;
    }

    // Position du tic Timer B pour UNE ligne donnée, DE réel de la ligne compris —
    // port de `Video_TimerB_GetPosFromDE` appliqué à `ShifterLines[n]` : sur une
    // trame à tricks, le DE de la ligne vient de la machine Glue (retrait droit →
    // DE_end 462 → tic à ~488, etc.). Hatari REPROGRAMME l'interruption TB à chaque
    // écriture qui change le DE ([D] video.c:2906 @ f0736b24) ; côté NeoST, Machine::onTimerB
    // re-vérifie cette position au callback et se replanifie si elle a reculé.
    // Chantier Closure (docs/CLOSURE_CHANTIER.md) : la démo CHRONOMÈTRE les tics TB
    // de lignes sondées une à une — position globale seule = mesure hors barème.
    // Hors trame à écritures freq/res : le défaut global historique (zéro régression).
    int timerBPosForLine(int line, bool startOfLine);   // implémentation : Shifter.cpp
    int64_t timerBFrameCycleForLine(int line, bool startOfLine);   // grille RÉELLE ; -1 = indispo

    // Horloge faisceau : renvoie le nombre de cycles écoulés DANS la trame courante
    // (0 au début de trame). Posée par Machine ; sert à reconstruire le compteur
    // d'adresse vidéo $FF8205/07/09 (position courante du balayage). Cf. Hatari
    // Video_ScreenCounter_ReadByte / Video_CalculateAddress.
    void setBeamClock(std::function<int64_t()> fn) { beamClock_ = std::move(fn); }
    void noteRamWrite(uint32_t addr);   // écriture dans la ligne suivie, avant la RAM (Bus::noteRasterWrite)
    // V2 res-switch : signalé à CHAQUE écriture hi-res $FF8260=2 ; la Machine décide
    // si l'impulsion est PRÉCOCE et raccourcit la ligne (cf. Machine setHblShorten).
    void setHblShorten(std::function<void()> fn) { hblShorten_ = std::move(fn); }
    // Canal HBL_Pos/nCyclesPerLine (port Video_Update_Glue_State → Video_AddInterruptHBL,
    // video.c 2849-2877) : appelé par liveGlueCatchUp après CHAQUE écriture freq/res dont
    // la branche « Freq_match » fixe la géométrie de la ligne courante — (ligne, position
    // de l'IRQ HBL dans la ligne, longueur de la ligne en cycles : 224/508/512). La
    // Machine reprogramme l'événement HBL de la ligne et cumule le raccourcissement
    // (lineCarry_) pour décaler les lignes suivantes. Gated NEOST_LINELEN côté Machine.
    void setLineGeom(std::function<void(int, int, int)> fn) { lineGeom_ = fn; glue_.lineGeom = std::move(fn); }

    // $0RGB → ARGB8888, la conversion du rendu ; publique pour l'explorateur de bitmaps
    // (core/BitmapView), qui doit sortir les mêmes teintes que l'écran.
    static uint32_t stColorToArgb(uint16_t c);

    // --- État exposé au débogueur (lecture directe) -------------------------
    uint32_t videoBase = 0;                // adresse RAM du framebuffer (registres haut/milieu/bas)
    std::array<uint16_t, 16> palette{};     // 16 registres couleur $FF8240 ($0RGB, 3 bits/canal)
    Mode mode = Mode::Low;                  // moniteur couleur → basse résolution par défaut
    // Registre de synchro $FF820A : bit1 = 50/60 Hz (1 = 50 Hz), bit0 = sync externe.
    // [B] Atari, Engineering Hardware Specification of the ST, 7 janvier 1986, p. PDF 29 ;
    // STE Developer Addendum, 1989, p. PDF 4 (Genlock).
    // NeoST cadence une trame PAL 50 Hz (313 lignes, cf. Machine), donc ce registre
    // doit refléter 50 Hz (bit1=1) — sinon un logiciel qui LIT la fréquence ici
    // (diagnostics : « 50/60 Hz ») la croit 60 Hz et ses mesures timer/VBL faussent.
    uint8_t sync = 0x02;                    // défaut : 50 Hz PAL (cohérent avec 313 lignes)

    // --- Registres STE supplémentaires (gardés à machineIsSte) ---------------
    // Scroll fin horizontal $FF8264 (sans prefetch) / $FF8265 (avec prefetch) :
    // décalage de 0-15 px CÂBLÉ dans renderLine (décalage à gauche + groupe de 16 px
    // lu en plus à droite, modèle prefetch). Cf. Hatari Video_HorScroll_Write
    // (HWScrollCount/HWScrollPrefetch). Une écriture PENDANT l'affichage d'une ligne
    // est DIFFÉRÉE à la fin de cette ligne (port NewHWScrollCount, cf. write8/endVideoLine).
    uint8_t hwScrollCount = 0;              // 4 bits de scroll fin ($FF8264/65 & 0x0F)
    bool    hwScrollPrefetch = false;       // écriture via $FF8265 → prefetch
    // Largeur de ligne STE $FF820F (line-offset, en MOTS, ajoutés au stride en fin
    // de ligne) — CÂBLÉE dans renderLine et videoCounter. Une écriture APRÈS la fin
    // du Display-Enable de la ligne courante est DIFFÉRÉE (port NewLineWidth).
    uint8_t lineWidth = 0;
    // Dernière valeur BRUTE écrite dans $FF8264 (STE) : Hatari n'intercepte PAS la
    // relecture de ce registre (ioMemTabSTE → Video_HorScroll_Read_8264, [D] video.c:5846 @ f0736b24
    // — IoMem conserve l'octet écrit, y compris les bits hauts non masqués).
    uint8_t hwScrollReg8264_ = 0;

private:
    // Latch STE 336 px : décalage nul alors que NOSCROLL = 0 (cf. write8 $FF8264/65).
    bool steBorderFlag_ = false;
    bool newSteBorderFlag_ = false;
    // Latch NOSCROLL du GST MCU ([B] ST-4081 feuille 10, PA017) : 1 = pas de prefetch.
    // Posé par tout accès LDS à $FF8264-5, mis à 1 par RESB ; cf. write8 et resetGlue.
    bool noscroll_ = true;
    // Géométrie du tampon imposée par une résolution verrouillée (seule source de
    // vérité, partagée par resizeFor et la validation du save-state).
    struct FrameGeometry { int w, h, ah, x, y; };
    static FrameGeometry frameGeometry(Mode m, bool showPalTop = false);
    bool supportsPalTop() const {
        return frameMode_ == Mode::Low && (frameSync_ & 2)
            && (bus_.machine == MachineType::St || bus_.machine == MachineType::Ste);
    }
    void resizeFor(Mode m);                       // ajuste le buffer si la rés. change
    // A32 : NON const. Elle l'était, et se rattrapait avec quatre `const_cast`
    // pour appeler liveGlueCatchUp — une méthode qui AVANCE la machine Glue.
    // Un « const » qui ment coûte plus cher qu'il ne rapporte : le seul appelant
    // est Shifter::read8, qui n'est pas const non plus.
    uint32_t videoCounter();                      // adresse vidéo courante ($FF8205/07/09)

    // --- Compteur vidéo MATÉRIALISÉ (port pVideoRaster d'Hatari, video.c) --------
    // Le compteur n'est plus purement analytique (base + y×stride) : il est LATCHÉ
    // depuis $FF8201/03 au début de trame (≙ Video_ClearOnVBL → RestartVideoCounter)
    // puis AVANCE d'un stride à chaque fin de ligne active (endVideoLine, ≙ fin de
    // Video_CopyScreenLine). Conséquences fidèles au matériel : une écriture de la
    // BASE en cours de trame ne s'applique qu'à la trame suivante ; les écritures du
    // COMPTEUR $FF8205/07/09 (STE) et les changements LINEWIDTH/HSCROLL différés
    // s'accumulent ligne à ligne au lieu de rétro-s'appliquer.
    VideoCounter vc_;
    // Écritures STE différées, appliquées en fin de ligne (port video.c : NewHWScrollCount,
    // NewLineWidth, VideoCounterDelayedOffset). -1 = rien en attente.
    int      newHwScrollCount_   = -1;
    bool     newHwScrollPrefetch_ = false;
    int      newLineWidth_       = -1;
    // RESTART du compteur en fin de trame (port Video_RestartVideoCounter : ligne
    // 310/260, cycle 56 [+4 STE], AVANT le VBL) : base RE-LATCHÉE depuis $FF8201/03
    // à cet instant. −1 = pas (encore) redémarré cette trame. Les lectures
    // $FF8205/07/09 des lignes ≥ ligne de restart renvoient CETTE base (compteur
    // rechargé, figé jusqu'au DE de la trame suivante) ; beginFrame la reprend comme
    // vc_.frameBase. C'est CE relatch (pas le début de trame) que sondent les moteurs
    // double-buffer beam-syncés (Enchanted Land en jeu : le stabilisateur lit $8209
    // et doit voir la base posée par le handler VBL, écrite APRÈS la ligne 0 NeoST).
    // Fin de ligne active (≙ fin de Video_CopyScreenLine) : avance vc_.lineBase du
    // stride (+2 si scroll fin = prefetch d'un mot), applique l'offset compteur
    // différé puis les valeurs HSCROLL/LINEWIDTH en attente. Appelée par renderLine.
    void endVideoLine();
    void commitLinesBeforeBeam();
    // --- Capture PAR LIGNE des octets lus par le shifter (esprit Video_CopyScreenLine
    // d'Hatari : la RAM vidéo est échantillonnée AU FIL DU FAISCEAU, ligne par ligne,
    // jamais en fin de trame). Indispensable aux moteurs à UN buffer qui dessinent
    // puis effacent un sprite EN COURSE avec le faisceau (robot du menu Cuddly) :
    // en fin de trame le sprite n'est déjà plus en RAM, seul l'échantillon daté le
    // voit. Remplie par endVideoLine (commit de la ligne) ; consommée par
    // renderGlueFrame à la place d'une relecture RAM. Indexée par SCANLINE absolue ;
    // len 0 = pas de capture (repli : relecture RAM, comportement historique).
    // Largeur RÉELLE du compteur/de la base vidéo : 22 bits (A1..A21, 4 Mo) sur
    // TOUTES les machines émulées — ST, Mega ST, STE, Mega STE plafonnent à 4 Mo et
    // leur MMU n'a pas de lignes d'adresse au-delà ($FF8201/$FF8205 n'ont que 6 bits
    // utiles). [B] pour le STE : ST-4081 feuilles 12 et 15, bits 6 et 7 relus à 0. Le ST n'a pas de netlist
    // de MMU, et la spécification du 7 janvier 1986 (p. PDF 29) dessine huit bits. Hatari : Video_GetAddrMask() = DMA_MaskAddressHigh()<<16 | $FFFF =
    // $3FFFFF pour ST/STE ≤ 4 Mo ([D] m68000.c:958 @ f0736b24 « same as real HW ») ; les masques
    // $7F/$FF n'existent que pour la RAM « fictive » > 4 Mo ou TT/Falcon (24 bits),
    // non émulés ici. Le compteur se REPLIE donc modulo 4 Mo quand il avance, et
    // chaque mot fetché par le DMA vidéo est adressé modulo 4 Mo (video_memcpy_mmu,
    // [D] video.c:3797 @ f0736b24) — jamais la MMIO $FFxxxx (lectures à effets de bord).
    static constexpr uint32_t kVideoAddrMask = VideoCounter::kAddrMask;
    static constexpr uint32_t kTtVideoAddrMask = 0xFFFFF8u;
    static constexpr int kLineSnapBytes = 256;   // ≥ kSnapLead + 230 (LEFT+RIGHT_OFF) + marge décodage
    // Marge de TÊTE de chaque slot de capture : les octets [base−kSnapLead, base)
    // précèdent la base de ligne — nécessaires quand l'offset source d'une ligne
    // est NÉGATIF (scroll hard 1 px / stab med, cf. renderGlueFrame : srcOff −2).
    // Sans elle, le repli RAM fin-de-trame ré-introduisait l'artefact « dessin en
    // course avec le faisceau » (logo d'intro de Closure : effacé en fin de trame
    // → écran noir).
    static constexpr int kSnapLead = 12;
    std::vector<uint8_t>  lineSnap_;             // [scanline * kLineSnapBytes]
    std::vector<uint16_t> lineSnapLen_;          // octets valides par scanline
    std::vector<uint8_t>  lineScrollSnap_;       // scroll fin STE par scanline committée
                                                 // (bits 0-3 : compteur ; bit 4 : prefetch $FF8265)
    // Octets lus par le shifter sur une scanline (160 nominal, modulé par les
    // drapeaux de bordure glue — port BORDERBYTES_*). Hors line-offset/scroll STE.
    int  glueLineBytes(int scanline) const;
    // Ancre verticale du commit de scanlines (cf. Shifter.cpp) : max(glue_.liveStartHBL,
    // glue_.startHBL) sur trame à tricks, latchée au 1er commit (commitAnchor_).
    int  commitAnchor();
    int  commitAnchor_ = -1;

public:
    // La scanline est-elle AFFICHÉE (Display-Enable vertical) d'après la machine
    // Glue LIVE ? Fenêtre nominale [VDE_On, VDE_Off) sans écriture freq/res ; avec
    // tricks, glue_.startHBL/glue_.endHBL + NO_DE par ligne (avance liveGlueCatchUp).
    // Pilote les tics Timer B event-count (Machine::onTimerB), comme Hatari
    // Video_AddInterruptTimerB recalculé par ligne.
    bool liveLineDisplayed(int line) {
        if (videlGrid()) return bus_.videl().lineCounted(line);   // Falcon : VDB/VDE et doublement en direct
        return nativeTiming() ? line >= ttGeometry_.dispStartLine &&
                          line < ttGeometry_.dispStartLine + ttGeometry_.displayLines
                        : glue_.liveLineDisplayed(line);
    }

    // Falcon : grille ligne à ligne du VIDEL (Videl::startLine), active quand la cadence de
    // la trame vient de ses registres. Machine latche chaque ligne à son début et date ses
    // événements (RENDER, Timer B, TBI) sur la ligne latchée.
    bool videlGrid() const { return videlFrame_ && videlCadence_; }
    int videlStartLine(int line) { return bus_.videl().startLine(line); }
    int videlLiveLines(int line) const { return bus_.videl().liveLinesPerFrame(line); }
    bool videlVblAt(int line) const { return bus_.videl().vblAtLine(line); }
    Videl::LineTiming videlLine(int line) const { return bus_.videl().lineTiming(line); }

    // RESTART du compteur vidéo en fin de trame (port Video_RestartVideoCounter,
    // cf. vc_.restartBase). Appelé par Machine à la ligne 310 (50 Hz) / 260 (60 Hz),
    // cycle 56 (STF) / 60 (STE), si la fréquence du registre sync correspond
    // (check LIVE, comme Hatari qui relit $FF820A à cet instant).
    void restartVideoCounter(int line);

private:
    // Position du faisceau : ligne absolue + cycle dans la ligne. false si pas d'horloge.
    bool beamPos(int& line, int& lineCyc) const;
    // Écriture du compteur vidéo $FF8205/07/09 (STE) — port Video_ScreenCounter_WriteByte.
    void writeVideoCounterByte(uint32_t addr, uint8_t v);

    // Décode les index de palette (ou bit mono) d'une ligne dans `idx` selon la
    // résolution VERROUILLÉE (lecture planaire + scroll fin STE). Partagé par
    // renderLine (palette figée) et finishFrame (palette intra-ligne spec512).
    // `idx` doit pouvoir tenir W + scroll pixels (≤ 656). Renvoie le décalage scroll.
    int decodeLineIndices(int y, uint8_t* idx) const;

    // Avance compteur SUPPLÉMENTAIRE par ligne due au scroll fin (port des
    // `pVideoRaster += n*2` de Video_CopyScreenLine*) : prefetch ($FF8265) =
    // 1 mot PAR PLAN (+8 basse rés, +4 moyenne) ; $FF8264 = 0 ; mono = +2.
    // Le latch 336 px ajoute 8 octets, selon les priorités des bordures Glue.
    int scrollCounterAdvance(int scanline = -1) const;
    static int steBorderBytes(uint32_t borderMask);
    static int prefetchBytes(uint32_t borderMask, Mode mode);

    // Enregistre une écriture palette (registre `index`) avec son cycle live dans
    // la trame, pour le re-rendu spec512. Met à jour le compteur de détection.
    void recordColorWrite(int index);

    // Enregistre une écriture sync $FF820A (50/60 Hz) ou résolution $FF8260 au cycle
    // live, pour la détection de RETRAIT de bordures (port machine Glue Hatari,
    // Video_Update_Glue_State). `isRes` = $FF8260, sinon $FF820A.
    void recordSyncWrite(bool isRes, uint8_t val);
    int64_t datedResWriteCycle() const;           // datation commune des écritures freq/res (−1 hors trame)

    // --- Résolution VUE PAR LE SHIFTER ($FF8260 ET son alias $FF8261) ----------
    // Le registre de résolution existe en DOUBLE : dans la GLUE (timings, DE,
    // bordures) et dans le SHIFTER (décodage des mots livrés par le MMU). $FF8260
    // écrit les deux ; $FF8261 n'écrit QUE le Shifter ([D] ioMemTabST.c:71 @ f0736b24,
    // [D] ioMemTabSTE.c:120 @ f0736b24 — « Resolution in Shifter only », mêmes sur STF et STE).
    // Le Shifter n'a ni UDS ni LDS : il lit TOUJOURS les bits 8-9 du bus de données
    // (Hatari Video_Res_WriteByte, [D] video.c:5736 @ f0736b24). D'où :
    //   • move.b #x,$FF8261 → le 68000 duplique l'octet sur D0-D15 → Shifter = x ;
    //   • move.w #xyab,$FF8260 → Shifter = Glue = xy (l'octet ab, adressé à $8261,
    //     est ignoré par le Shifter) ;
    //   • move.b #x,$FF8260 → les deux reçoivent x.
    // Valeur 3 = Shifter ARRÊTÉ (n'absorbe plus les mots du MMU) ; côté GLUE, une
    // valeur 3 se lit comme « haute rés » (bit 1, déjà géré par la machine Glue).
    uint8_t shifterRes_      = 0;    // ≙ registre res du Shifter (0..3)
    int     lastShifterRes_  = -1;   // ≙ ShifterFrame.Res_Shifter (−1 = aucun, filtre « même valeur »)
    int     shifterResCyc_   = -1;   // ≙ ResPosStop_Shifter.LineCycles (cycle-ligne du dernier changement)
    int     shifterResLine_  = -1;   // ≙ ResPosStop_Shifter.HBL (ligne RÉELLE du dernier changement, −1 = trame précédente)
    // Intervalles « Shifter arrêté » (res 3) en cycles TRAME, pour noircir une ligne
    // d'après sa fenêtre DE et non d'après l'état au HBL (cf. lineStoppedOver) :
    // l'arrêt en cours (−1 = Shifter en marche) et le dernier arrêt terminé.
    int64_t stopFromFc_      = -1;
    int64_t lastStopFromFc_  = -1;
    int64_t lastStopToFc_    = -1;
    // Scroll hard STF « 4 px » par Shifter arrêté (Troed/Sync, port [D] video.c:1906-1973 @ f0736b24) :
    // res=3 pendant 8..32 cycles alors que le DE est actif → toutes les lignes
    // SUIVANTES de la trame sont décalées de 0/−4/−8/−12 px et le compteur vidéo
    // reçoit −0/−2/−4/−6 octets à la fin de la ligne courante (VideoRasterDelayedInc).
    int     shifterStopLine_ = -1;   // ligne du stop (les lignes > celle-ci sont décalées), −1 = aucun
    int     shifterStopShift_ = 0;   // décalage px (≙ DisplayPixelShift) des lignes suivantes
    // Écriture de la résolution côté Shifter (port Video_WriteToShifterRes).
    void writeShifterRes(uint8_t res);
    // Position (ligne, cycle-ligne) d'un cycle trame sur la grille RÉELLE des débuts
    // de ligne (≙ Video_ConvertPosition d'Hatari) — repli fc/cpl hors NEOST_LINELEN_ATTR.
    void realLinePos(int64_t fc, int& line, int& lineCyc);
    // Le Shifter est-il resté arrêté sur TOUTE la fenêtre DE de la scanline sl ?
    bool lineStoppedOver(int sl) const;

    // Wait state de bus 4 cycles (port LIVE de Hatari M68000_SyncCpuBus) : appelé AU
    // DÉBUT d'un accès CPU à un registre couleur ($FF8240-5F) / résolution ($FF8260) /
    // scroll fin ($FF8264/65) du Shifter. Aligne l'accès sur la frontière de bus 4
    // cycles en faisant patienter le CPU (cf. Cpu68k::addBusWaitCycles) → l'écriture
    // palette suivante est datée au cycle ALIGNÉ (recordColorWrite), exactement comme le
    // faisait l'ancien recalage HORS-LIGNE (applyShifterBusAlignment, désormais no-op car
    // les cycles enregistrés sont déjà alignés). Indispensable au timing cycle-exact des
    // démos (spec512, boucles d'auto-synchro fullscreen).
    void syncCpuBus();
    void write8Impl(uint32_t addr, uint8_t v);
    void logWrite(uint32_t addr, uint8_t v);
    neost::VideoWriteLog* writeLog_ = nullptr;   // inspecteur ouvert : journal des écritures (observation)


    // --- Retrait de bordures : MACHINE GLUE (port Hatari Video_Update_Glue_State +
    //     Video_StartHBL + Video_EndHBL, video.c) -------------------------------
    VideoGlue glue_;                           // état de la machine Glue (A32), cf. VideoGlue
    void syncGlueFrame();                      // recopie mode/sync/géométrie verrouillés dans glue_.frame
    bool lineBorder336(int line) const;        // latch 336 px du STE vu par la ligne (snap ou courant)
    using GlueLine  = VideoGlue::GlueLine;
    using SyncWrite = VideoGlue::SyncWrite;
    // --- GlueView (A32) : ce que le compteur vidéo lit de la Glue et du faisceau ---
    Frame   frame() const override {
        const Geometry g = geometry();
        return {g.cyclesPerLine, g.displayLines, g.lineStartCycle, frameMode_ == Mode::High};
    }
    bool    hasSyncWrites() const override { return !glue_.syncWrites.empty(); }
    void    catchUp(int line) override { glue_.liveGlueCatchUp(line); }
    int     lineCount() const override { return static_cast<int>(glue_.lines.size()); }
    bool    lineState(int line, int& displayStartCycle, uint32_t& borderMask) const override;
    int     lineStartCount() const override { return static_cast<int>(glue_.lineStart.size()); }
    int64_t lineStart(int line) const override { return glue_.lineStart[static_cast<std::size_t>(line)]; }
    int     liveLine() const override { return glue_.liveLine; }
    int     vdeStart() const override { return glue_.vdeOn; }
    int     vdeEnd() const override { return glue_.vdeOff; }
    int     blankLines() const override { return glue_.blankLines; }
    int     liveStartHBL() const override { return glue_.liveStartHBL; }
    int     lineBytes(int scanline) const override { return glueLineBytes(scanline); }
    int     scrollAdvance(int scanline) const override { return scrollCounterAdvance(scanline); }
    int     lineWidthWords() const override { return lineWidth; }
    bool    scrollPrefetch() const override { return hwScrollCount && hwScrollPrefetch; }
    bool    steBorder() const override { return steBorderFlag_; }
    void    traceSyncWrites() const override;


    bool beamLineActive(int line);
    // Re-rendu fenêtré : pour chaque scanline affichée [glue_.startHBL, glue_.endHBL),
    // décode [displayStartCycle, displayEndCycle) avec adresse vidéo ACCUMULÉE
    // (Video_CalculateAddress) + palette roulante (raster/spec512). Hors fenêtre =
    // couleur de bordure (registre 0 au cycle courant).
    void renderGlueFrame();

    // Décode `nPix` pixels d'une ligne à partir de l'adresse vidéo `base` (modèle
    // fenêtré pour les bordures) dans `idx`. Comme decodeLineIndices mais largeur
    // explicite et base fournie (pas de stride interne). Applique le scroll fin STE
    // (même modèle prefetch/sans-prefetch que decodeLineIndices) et renvoie le
    // décalage scroll (l'appelant lit idx[s + scroll]). `scroll`/`prefetch` sont
    // fournis PAR LIGNE par l'appelant (valeur snappée au commit, cf.
    // lineScrollSnap_) — les membres vivants portent la valeur de fin de trame,
    // fausse pour un split $FF8264/65 à mi-trame.
    int decodeWindowIndices(uint32_t base, int nPix, uint8_t* idx, bool medLine,
                            int scroll, bool prefetch) const;
    // Variante depuis une CAPTURE de ligne (octets déjà échantillonnés au faisceau,
    // cf. lineSnap_) : même décodage planaire, source tampon au lieu du bus.
    int decodeWindowIndicesFromBytes(const uint8_t* src, int srcLen, int nPix, uint8_t* idx, bool medLine,
                                     int scroll, bool prefetch) const;

    // --- Spec512 : palette intra-ligne (port Hatari spec512.c) --------------
    // Une écriture palette dans la trame, datée au cycle (façon CyclePalettes[]).
    struct ColorWrite { int32_t frameCycle; uint16_t colour; uint8_t index; uint32_t pc; };
    std::vector<ColorWrite>  colorWrites_;          // écritures palette de la trame (ordre d'exécution)
    // Décalage fin STE ($FF8264/65) écrit pendant qu'une ligne s'affiche (format v66) : le Shifter
    // l'applique aussitôt, au pixel près, le reste de la ligne (cf. renderGlueFrame) ; la ligne
    // suivante le prend par le chemin différé habituel (newHwScrollCount_).
    struct ScrollWrite { int32_t frameCycle; uint8_t count; };
    std::vector<ScrollWrite> scrollWrites_;
    // Compteur vidéo écrit dans la trame : les lignes suivantes se capturent ; coupé en pleine ligne : la
    // trame repasse par renderGlueFrame, seul rendu qui lit ces captures (format v94).
    bool counterWritten_ = false, counterSplit_ = false;
    // Trames truquées (ShifterMixed.cpp). Le modèle garde son état d'une trame à l'autre tant qu'elles se
    // suivent ; une trame ordinaire le remet au repos.
    bool pixelModelFrame() const;
    std::vector<int64_t> pixelInkEdges() const;
    uint8_t pixelClockPhase() const;          // 1 ou 3 : état du Shifter du STF à la mise sous tension
    int64_t renderLineStart(int sl) const;   // cycle de trame du début de la ligne, grille réelle
    void stepPixelModel(int sl, int ds, const uint8_t* words, int count, int visFirst, int width,
                        const std::vector<int64_t>& inkEdges, std::vector<uint8_t>& out);
    struct PixelFeed { int64_t on = 0, off = 0; int count = 0; std::array<uint8_t, 256> bytes{}; };
    neost::ShifterPixels     pixelModel_;
    neost::ShifterPixels::In pixelIn_;
    PixelFeed                pixelFeed_, pixelNext_;
    std::size_t              pixelRes_ = 0, pixelScroll_ = 0, pixelInk_ = 0;
    // Toutes les écritures du décalage fin, hors affichage comprises : le Shifter ne vide ses derniers mots que si
    // le décalage est non nul quand le DE retombe. scrollWrites_ ne garde que celles faites en plein DE.
    std::vector<ScrollWrite> scrollDates_;
    uint8_t                  frameStartScroll_ = 0;
    std::array<uint16_t, 16> frameStartPalette_{};  // palette au début de trame (base du replay)
    uint16_t leftBorderPal0_ = 0;                   // registre 0 de la ligne PRÉCÉDENTE (couleur du
                                                    // bord GAUCHE : sorti cyc ~0-56 AVANT l'écriture
                                                    // palette du handler HBL → latché en fin de ligne
                                                    // précédente ; le bord DROIT sort après = courant)
    int  paletteAccesses_ = 0;                      // nb d'écritures palette dans la trame
    bool spec512Active_   = false;                  // seuil franchi → image spec512
    std::function<int64_t()> liveFrameClock_;       // cycle live dans la trame (cf. setLiveFrameClock)

    // Mots de la ligne en cours réécrits APRÈS leur lecture par le MMU : la ligne affiche l'ancienne
    // valeur. Vidée à chaque ligne ; hors état sauvegardé (une trame s'enregistre lignes finies).
    struct LateWrite { uint32_t addr; uint16_t old; };
    std::vector<LateWrite> lateWrites_;
    void updateRasterWindow();
    uint16_t fetchedWord(uint32_t addr) const {      // mot lu par le MMU, ancienne valeur comprise
        for (const LateWrite& w : lateWrites_) if (w.addr == addr) return w.old;
        return bus_.ramCycleRead16(addr);
    }

    // Aligne les écritures palette sur la frontière de bus 4 cycles du shifter et
    // propage les wait states (port HORS-LIGNE de Hatari M68000_SyncCpuBus). Les
    // registres couleur/résolution ne s'accèdent que tous les 4 cycles : une écriture
    // qui tombe à un cycle non multiple de 4 fait attendre le CPU (4-(cyc&3)) cycles,
    // ce qui DÉCALE toutes les écritures suivantes (le CPU est gelé). Moira est un
    // 68000 PUR (pas de wait states) → sans ce modèle la boucle spec512 (24× move.l
    // + dbra = 510 cyc/ligne) dérive de ~2 cyc/ligne ; avec, elle tient les 512 cyc/
    // ligne du matériel (dérive nulle). Rejoué offline sur colorWrites_ (timeline live
    // INCHANGÉE = zéro régression). Voir CHANGELOG « spec512 ».
    void applyShifterBusAlignment();

    // Géométrie (cycles/ligne, lignes/trame, DE) pour une résolution + fréquence
    // données. Statique : ne dépend que de (mode, sync) → réutilisée pour la trame
    // verrouillée (geometry()) comme pour un calcul ponctuel.
    static Geometry geometryFor(Mode m, uint8_t syncReg) {
        if (m == Mode::High)      return {224, 501, 400, 0, 160, 34};   // 71 Hz monochrome
        if (syncReg & 0x02)       return {512, 313, 200, 56, 376, 63};  // 50 Hz PAL (défaut)
        return                           {508, 263, 200, 52, 372, 34};  // 60 Hz NTSC
    }

    // --- Bordures (overscan) — port des dimensions visibles Hatari (conv_st.h) ----
    // Buffer basse rés couleur = 48+320+48 px × (29 ou 38)+200+47 lignes,
    // l'écran actif 320×200 centré (bordures = couleur registre 0). Phase 1 :
    // bordures VISIBLES, sans encore les tricks de RETRAIT (50/60 Hz, hi/lo res) —
    // ceux-ci élargiront la fenêtre d'affichage par ligne (cf. TODO §Vidéo bordures).
    // Médium/mono restent sans bordure pour l'instant (rares en démo / spec512 = low).
    static constexpr int kBorderLeftPx   = 48;
    static constexpr int kBorderRightPx  = 48;
    static constexpr int kBorderTopLines = 29;    // OVERSCAN_TOP
    // [A] OSSC de DHS : neuf lignes de fond au-dessus des 29 lignes graphiques ouvertes.
    static constexpr int kPalTopBackground = 9;
    static constexpr int kBorderBotLines = 47;    // MAX_OVERSCAN_BOTTOM
    static constexpr bool kBordersEnabled = true;
    bool bordered() const { return frameMode_ == Mode::Low && kBordersEnabled; }

    int rasterWidth() const {
        return curW_ - (bordered() ? kBorderLeftPx + kBorderRightPx : 0);
    }
    // Le TTVIDEO a sa propre grille, indépendante de la Glue ST.
    void beginTtFrame();
    void configureTtFrame();
    void renderTtLine(int y, int endPixel);
    void finishTtFrame();
    void serializeTtVideo(StateArchive& ar);
    uint32_t ttVideoCounter(int64_t frameCycle) const;
    bool ttFrame_ = false;
    // Falcon : trame du VIDEL (lot A). La géométrie (ttGeometry_, partagée avec le TT) vient
    // des registres du VIDEL ; videlCadence_ faux = registres incohérents, repli sur une
    // trame ST et image rendue en fin de trame.
    bool videlFrame_ = false;
    bool videlCadence_ = false;
    int  videlHz_ = 60;
    bool nativeTiming() const { return ttFrame_ || videlFrame_; }
    void beginVidelFrame();
    void finishVidelFrame();
    void presentVidelFrame(bool retainField);
    void blankVidelFrame();
    Geometry ttGeometry_{};
    unsigned ttResolution_ = 0;
    int ttWidth_ = 0, ttDepth_ = 0, ttPitch_ = 0;
    int ttDrawLine_ = -1, ttDrawPixel_ = 0;
    uint32_t ttFrameBase_ = 0, ttHeldColor_ = 0;
    bool ttScreenReadable_ = false;
    std::vector<uint32_t> ttRaster_;
    int nativeWidth_ = 0, nativeHeight_ = 0;
    // Zone active dans l'image native (bordures du VIDEL ; 0 et toute l'image sur TT).
    int nativeActiveX_ = 0, nativeActiveY_ = 0, nativeActiveW_ = 0, nativeActiveH_ = 0;
    uint8_t nativeVidelColumnUnits_ = 0, nativeVidelRowUnits_ = 0;
    int nativeVidelLeft_ = 0, nativeVidelRight_ = 0;

    Bus&          bus_;
    int           curW_ = 0, curH_ = 0;     // dimensions du buffer (overscan inclus)
    int           curAH_ = 0;               // lignes actives à décoder (200/400)
    int           activeX_ = 0, activeY_ = 0;  // offset de l'écran actif dans le buffer
    Mode          frameMode_ = Mode::Low;   // résolution verrouillée pour la trame
    int           frameStartRes_ = 0;       // $FF8260 au début de la trame (peut différer de frameMode_)
    uint8_t       frameSync_ = 0x02;        // fréquence ($FF820A) verrouillée pour la trame
    std::vector<uint32_t> nativeFrame_;         // instantané TT/VIDEL dérivé de la ST-RAM
    std::vector<uint32_t> frame_;           // curW_*curH_ pixels ARGB
    std::function<int64_t()> beamClock_;    // cycles dans la trame (cf. setBeamClock)
    std::function<void()>    hblShorten_;   // V2 : signal d'impulsion hi-res (cf. setHblShorten)
    std::function<void(int, int, int)> lineGeom_;   // (ligne, hblPos, cyclesLine) — cf. setLineGeom

public:
    // Sérialisation save-state SYMÉTRIQUE (save = append, load = lecture). Transfère
    // TOUS les membres d'état runtime du Shifter : registres vidéo ($FF82xx), palette,
    // géométrie/mode verrouillés, compteur d'adresse matérialisé + écritures STE
    // différées, captures par-ligne, état machine Glue (retrait de bordures), buffers
    // de détection spec512, latches de bordure et le framebuffer ARGB décodé.
    // SKIP : bus_ (référence), les std::function (branchées par Machine à l'init),
    // les membres static/constexpr. Inline dans l'en-tête pour l'accès aux privés.
    void serialize(StateArchive& ar) {
        // --- Registres vidéo publics ($FF8201/03/0D/09/0B, $FF8260/820A, palette) ---
        ar(videoBase);
        ar(palette);
        ar(mode);
        // $FF8260 accepte les 2 bits : la valeur 3 (« stop the shifter », trick
        // Troed/Sync) est un état légalement atteignable par MMIO — un .state
        // pris dans cet état doit rester rechargeable. Seules les valeurs > 3
        // (fichier forgé) sont rejetées.
        ar.check(static_cast<uint8_t>(mode) <= 3);
        ar(sync);
        // Registres STE ($FF8264/65, $FF820F)
        ar(hwScrollCount);
        // Le scroll fin STE est un compteur 4 bits : le chemin MMIO le masque
        // toujours `& 0x0F` ($FF8264/65, Shifter.cpp). Il sert d'OFFSET de lecture
        // `idx[c + hwScrollCount]` dans renderLine (tampon de pile de 660 o) : un
        // .state forgé (CRC valide, cf. campagne de durcissement) posant
        // hwScrollCount=255 provoquerait une lecture hors pile de ~234 o (fuite
        // d'info / crash). On revalide donc l'invariant matériel au chargement.
        ar.check(hwScrollCount < 16);
        ar(hwScrollPrefetch);
        ar(lineWidth);
        ar(hwScrollReg8264_);
        ar(steBorderFlag_);
        ar(newSteBorderFlag_);
        ar(noscroll_);

        // --- Compteur d'adresse vidéo matérialisé + écritures STE différées ---
        ar(vc_.frameBase);
        ar(vc_.lineBase);
        ar(vc_.lineY);
        ar(newHwScrollCount_);
        // Écriture STE différée du même compteur 4 bits : sentinelle -1 (« aucune »)
        // sinon 0..15. Appliqué à hwScrollCount en fin de ligne (Shifter.cpp) → même
        // vecteur de lecture hors-tampon que ci-dessus ; on borne pareil.
        ar.check(newHwScrollCount_ >= -1 && newHwScrollCount_ < 16);
        ar(newHwScrollPrefetch_);
        ar(newLineWidth_);
        ar(vc_.delayedOffset); ar(vc_.delayedAddr);
        ar(frameStartRes_);
        ar.check(frameStartRes_ >= 0 && frameStartRes_ <= 3);
        ar(vc_.restartBase);
        ar(vc_.restartLine);
        // Résolution côté Shifter + scroll hard « Shifter arrêté » (format v50).
        ar(shifterRes_);
        ar.check(shifterRes_ <= 3, "Shifter::shifterRes_ > 3");
        ar(lastShifterRes_);
        ar.check(lastShifterRes_ >= -1 && lastShifterRes_ <= 3, "Shifter::lastShifterRes_ hors bornes");
        ar(shifterResCyc_);
        ar(shifterResLine_);                                  // format v51
        ar.check(shifterResLine_ >= -1 && shifterResLine_ <= 4096, "Shifter::shifterResLine_ hors bornes");
        ar(stopFromFc_);
        ar(lastStopFromFc_);
        ar(lastStopToFc_);
        ar(vc_.stopInc);
        ar.check(vc_.stopInc >= -6 && vc_.stopInc <= 0, "Shifter::vc_.stopInc hors bornes");
        ar(shifterStopLine_);
        ar.check(shifterStopLine_ >= -1 && shifterStopLine_ <= 4096, "Shifter::shifterStopLine_ hors bornes");
        ar(shifterStopShift_);
        ar.check(shifterStopShift_ >= -12 && shifterStopShift_ <= 0, "Shifter::shifterStopShift_ hors bornes");

        // --- Captures par-ligne (échantillon faisceau) ---
        ar.vec(lineSnap_);          // std::vector<uint8_t>
        ar.podVec(lineSnapLen_);    // std::vector<uint16_t>
        ar.vec(lineScrollSnap_);    // bits 0-3 = scroll, 4 = prefetch, 5 = 336 px, 6 = valide, 7 = Shifter arrêté
        // Invariant : les tableaux sont indexés ENSEMBLE (lineSnap_ par tranches
        // de kLineSnapBytes, borné par lineSnapLen_.size()) — un fichier forgé
        // désynchronisé ferait écrire endLine() hors du tas ; lineScrollSnap_ est
        // lu par renderGlueFrame sous la même borne : compteur 4 bits, bit 4 de
        // mode prefetch, bit 5 du latch 336 px et bit 6 de validité (format v20).
        ar.check(lineSnap_.size() == lineSnapLen_.size() * kLineSnapBytes);
        ar.check(lineScrollSnap_.size() == lineSnapLen_.size());
        for (const uint16_t len : lineSnapLen_)
            if (len > kLineSnapBytes - kSnapLead) { ar.check(false, "Shifter::lineSnapLen_ hors du slot"); break; }
        // Bit 7 (format v50) = Shifter arrêté (res 3) au commit de la ligne : les
        // 8 bits sont donc tous légitimes, plus de borne à revalider.

        // --- Filtre Glue « même valeur ignorée » (persistant inter-trames) ---
        ar(glue_.lastFreq);
        ar(glue_.lastRes);
        ar(glue_.liveStartHBL);
        ar(commitAnchor_);   // ancre verticale du commit (latchée mi-trame)

        // --- Machine Glue : retrait de bordures / overscan ---
        // SyncWrite/GlueLine/ColorWrite ont du PADDING interne → champ par champ
        // (objVec) : podVec sérialiserait des octets non initialisés (fichier non
        // byte-déterministe, cf. StateArchive).
        ar.objVec(glue_.syncWrites, 6, [](StateArchive& a, SyncWrite& w) {
            a(w.frameCycle); a(w.val); a(w.isRes);
        });
        ar(glue_.bordersTrick);
        ar.objVec(glue_.lines, 10, [](StateArchive& a, GlueLine& g) {
            a(g.displayStartCycle); a(g.displayEndCycle);
            a(g.displayPixelShift); a(g.borderMask);
        });
        // commitAnchor_ nourrit « sl = commitAnchor_ + vc_.lineY » : borne LARGE
        // (convention cpl_/lpf_ ≤ 4096 de Machine) — un INT_MAX forgé rendait
        // l'addition UB, même si les indexeurs aval re-bornent sl. Pas de borne
        // sur glue_.lines.size() : glue_.replayGlue() peut légitimement redimensionner
        // glue_.lines en cours de trame (lpf changé), l'ancre restant à l'ancienne
        // géométrie jusqu'au beginFrame suivant.
        ar.check(commitAnchor_ >= -1 && commitAnchor_ <= 4096,
                 "Shifter::commitAnchor_ hors [-1, 4096]");
        ar(glue_.vdeOn);
        ar(glue_.vdeOff);
        ar(glue_.vOverscan);
        ar(glue_.blankLines);
        // Bornes de boucle de VideoCounter::read et commitScanline : un vdeOn forgé à
        // −10⁹ faisait tourner UNE trame pendant plus d'une minute. Convention ≤ 4096
        // de Machine pour les lignes.
        ar.check(glue_.vdeOn >= 0 && glue_.vdeOn <= 4096 && glue_.vdeOff >= 0 && glue_.vdeOff <= 4096
                 && glue_.blankLines >= 0 && glue_.blankLines <= 4096
                 && glue_.liveStartHBL >= 0 && glue_.liveStartHBL <= 4096,
                 "VideoGlue::vdeOn/vdeOff/blankLines/liveStartHBL hors [0, 4096]");
        for (const SyncWrite& w : glue_.syncWrites)
            if (w.frameCycle < 0) { ar.check(false, "VideoGlue::syncWrites : cycle négatif"); break; }
        ar(glue_.hblPos);
        ar(glue_.cyclesLine);
        ar.podVec(glue_.lineStart);  // std::vector<int64_t>
        // Invariant : glue_.lineStart est TOUJOURS assigné à glue_.lines.size().
        // Tenu aux DEUX sites qui dimensionnent glue_.lines : beginFrame (assign) et
        // replayGlue (resize — A16b, 2026-08-28). replayGlue ne le tenait PAS : le
        // glue-selftest, qui l'appelle sans beginFrame, déréférençait un vecteur vide
        // (SIGSEGV), et une trame dont lpf change en cours de route lisait hors du tas
        // en silence. L'auto-test `glue_selftest_attr` (etalons.json) garde le cas.
        // liveGlueCatchUp indexe glue_.lineStart[wl]/[glue_.liveLine] (VideoGlue.cpp:116,
        // 120,123,160) où wl ≤ glue_.liveLine < glue_.lines.size() — SANS garde de lecture
        // (seule l'écriture, ligne 169, en a une : le test de taille ligne 168 ; numéros
        // vérifiés le 2026-10-20). Un .state forgé posant un glue_.lineStart
        // plus court → lecture hors-tas d'un int64_t. On revalide l'invariant au load.
        ar.check(glue_.lineStart.size() == glue_.lines.size(),
                 "Shifter::glue_.lineStart désynchronisé de glue_.lines");
        ar(glue_.liveLen);
        ar(glue_.screenRefreshRate);
        ar(glue_.liveLine);
        // glue_.liveLine indexe glue_.lines via startHBL (curseur de rattrapage) :
        // −1 = trame pas encore commencée, sinon une ligne existante. Une valeur
        // négative forgée faisait écrire AVANT le tampon (cf. garde de startHBL).
        ar.check(glue_.liveLine >= -1
                 && glue_.liveLine < static_cast<int>(glue_.lines.size()),
                 "Shifter::glue_.liveLine hors de glue_.lines");
        ar(glue_.liveWi);            // std::size_t
        ar(glue_.liveRes);
        ar(glue_.liveFreq50);
        glue_.preStartLine = -1;     // cliché transitoire, jamais sérialisé (cf. sa déclaration)

        // --- Spec512 : palette intra-ligne ---
        ar.objVec(colorWrites_, 11, [](StateArchive& a, ColorWrite& c) {
            a(c.frameCycle); a(c.colour); a(c.index); a(c.pc);
            // `index` désigne un des 16 registres palette, et le replay spec512
            // en fait un INDICE D'ÉCRITURE : « pal[c.index] = c.colour » sur un
            // std::array<uint16_t,16> de la pile (renderGlueFrame). Non borné, un
            // .state forgé écrivait jusqu'à 510 octets au-delà, à un offset ET
            // avec une valeur choisis. Le chemin live pose toujours 0..15
            // (recordColorWrite) — même garde que YM2149 sur RegEvent::reg.
            a.check(c.index < 16, "Shifter::colorWrites_[].index >= 16");
        });
        ar.objVec(scrollWrites_, 5, [](StateArchive& a, ScrollWrite& w) {
            a(w.frameCycle); a(w.count);
            a.check(w.count < 16, "Shifter::scrollWrites_[].count >= 16");   // idx2[p + décalage]
        });
        ar(frameStartPalette_);
        ar(leftBorderPal0_);
        ar(paletteAccesses_);
        ar(spec512Active_);

        // --- Géométrie / mode verrouillés pour la trame + framebuffer ---
        ar(curW_);
        ar(curH_);
        ar(curAH_);
        ar(activeX_);
        ar(activeY_);
        ar(frameMode_);
        ar(frameSync_);
        // Framebuffer ARGB décodé. Sur Falcon, le Shifter ST ne décode rien (le VIDEL rend
        // l'image, nativeFrame_) : le tampon, inutile, reste hors de l'état (format v75),
        // et repart noir à la géométrie verrouillée. Les états ST, STE, Mega et TT ne
        // changent pas d'un octet.
        if (bus_.machine != MachineType::Falcon) ar.podVec(frame_);
        else if (ar.loading() && curW_ > 0 && curH_ > 0 && int64_t(curW_) * curH_ <= (int64_t(1) << 20))
            frame_.assign(static_cast<std::size_t>(curW_) * static_cast<std::size_t>(curH_), 0xFF000000u);
        // Invariant : le framebuffer est indexé par la géométrie VERROUILLÉE ci-dessus
        // (renderLine écrit à frame_ + (activeY_+y)*curW_ + activeX_). Un fichier forgé
        // qui grossit curW_/curH_ sans grossir frame_ ferait écrire hors du tas — et
        // resizeFor() ne rattrape rien, son court-circuit « même w/h » saute la
        // réallocation. On vérifie donc APRÈS relecture du vecteur.
        ar.check(static_cast<uint8_t>(frameMode_) <= 3);   // 3 possible, cf. `mode` plus haut
        // La géométrie n'est PAS libre : le chemin live la dérive toujours de frameMode_
        // (beginFrame → resizeFor). Des bornes lâches (≤ 1024×512) laissaient passer
        // curW_ = 1024 avec frame_ assorti ; Machine::frameInProgress_ restauré saute
        // le beginFrame qui l'aurait corrigée, et renderLine décodait alors 928 px
        // dans son tampon de pile idx[660] (débordement, SIGABRT). On exige donc
        // EXACTEMENT ce que resizeFor(frameMode_) produirait.
        {
            const FrameGeometry g = frameGeometry(frameMode_, supportsPalTop()
                && activeY_ == kBorderTopLines + kPalTopBackground);
            ar.check(curW_ == g.w && curH_ == g.h && curAH_ == g.ah
                     && activeX_ == g.x && activeY_ == g.y,
                     "Shifter geometry does not match the locked resolution");
        }
        ar.check(frame_.size() == static_cast<std::size_t>(curW_) * static_cast<std::size_t>(curH_));
        // En 64 bits : ar.check évalue tout, même après un refus plus haut, et des valeurs
        // forgées feraient déborder la somme en int (comportement indéfini, UBSan).
        ar.check(curAH_ >= 0 && activeX_ >= 0 && activeY_ >= 0 &&
                 int64_t(activeY_) + curAH_ <= curH_ && int64_t(activeX_) + rasterWidth() <= curW_);
        ar.check(!bordered() || !(steBorderFlag_ || newSteBorderFlag_) || activeX_ >= 16,
                 "Shifter::bordure gauche trop courte pour 336 px");
        // vc_.lineY est le curseur de ligne active, rattrapé par des boucles
        // « while (vc_.lineY < cible) endVideoLine(); » (videoCounter, endFrame).
        // Une valeur très négative forgée les rend praticables mais interminables
        // (~2³¹ tours à ~200 accès bus chacun) : gel à 100 % de CPU, SIGKILL seul
        // recours — même classe que les gels refermés sur frameStart_/lineCarry_.
        // C'est la borne BASSE qui ferme le gel ; l'indexation de lineSnap_ par
        // commitAnchor_ + vc_.lineY est déjà gardée sur place (endVideoLine).
        // ⚠ La borne haute n'est PAS curAH_ : bordure BASSE retirée, commitScanline
        // pousse volontairement vc_.lineY au-delà de curAH_ jusqu'à glue_.endHBL
        // (overscan_top.st le fait) — un plafond curAH_ refusait cet état LÉGITIME.
        // On plafonne donc au nombre de lignes de la trame, seule absurdité visée.
        ar.check(vc_.lineY >= 0
                 && vc_.lineY <= static_cast<int>(glue_.lines.size()) + curAH_,
                 "Shifter::vc_.lineY hors bornes");
        syncGlueFrame();   // A32 : la Glue suit la trame verrouillée rechargée
        serializeTtVideo(ar);
    }
};

