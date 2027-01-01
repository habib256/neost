// =============================================================================
//  Shifter.cpp — Décodage planaire ST (basse/moyenne/haute) → buffer ARGB.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/ShifterInternal.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "core/BitmapView.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "core/VideoGlue.hpp"
#include "core/Shifter.hpp"
#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "io/Mfp.hpp"
#include "core/Pacing.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

// Décalage d'alignement pixel↔couleur du re-rendu spec512, en cycles (8 MHz).
// Port de l'alignement d'Hatari (spec512.c Spec512_StartScanLine) : avant de tracer
// le 1ᵉʳ pixel affiché, Hatari fait avancer ScanLineCycleCount de (LineStartCycle/4 + 7)
// périodes de 4 cycles, soit LineStartCycle + 28 — le « +7 » étant le décalage
// pipeline du shifter documenté (« [NP] '7' is required to align pixels and colors »).
// Une écriture à la position-ligne L apparaît donc au pixel (L − LineStartCycle − 28).
// Côté NeoST, Moira date l'écriture au DÉBUT du cycle bus (~4 cyc avant la convention
// Hatari instr_end−8). Indissociable de applyShifterBusAlignment (sans le recalage des
// wait states bus, la position dérive de −2 cyc/ligne).
// **−25 (2026-07-03) = modèle spec512.c EXACT.** Hatari stocke la position d'écriture
// 4-alignée (bus) et l'applique par CELLULES de 4 cycles : premier pixel affecté =
// cyc_hatari − 84 (50 Hz : pré-spans (56−0)/4 + 7 = 21 → count 84 au 1ᵉʳ pixel visible,
// cf. Spec512_StartScanLine). Les écritures NeoST étant TOUTES ≡2 mod 4 (syncCpuBus,
// convention −2 vs Hatari), −25 place le front à c = w−82 = (w+2)−84 ≡ 0 mod 4 —
// quantification de cellule REPRODUITE par le seul offset, sans code de plus.
// VALIDÉ : diaporama étalon spectrum_512_auto_diapo — les **10** images du cycle à
// **0 px** vs oracle Hatari fastfdc aligné trame-à-trame (l'ancien −23 laissait
// 350/23/415/666/15/6 px sur 6 des 10 : marges d'index serrées autour des fronts ;
// les traces NEOST_SPEC512_TRACE ↔ TRACE_VIDEO_COLOR matchaient déjà à Δ=+2 constant
// sur les 9552 écritures/trame → seule la règle de quantification différait).
static constexpr int kSpec512AlignCyc = -25;

// Lecture d'un verrou d'environnement booléen, avec la MÊME règle partout :
// variable absente → défaut, sinon « 0 » (ou toute valeur nulle) = OFF. Les trois
// sites NEOST_LINELEN de ce fichier testaient la seule PRÉSENCE de la variable,
// alors que Machine.cpp lit sa valeur : NEOST_LINELEN=0, censé désactiver le
// mécanisme pour l'A/B, désactivait la moitié Machine et ACTIVAIT la moitié
// Shifter — l'A/B mesurait donc un hybride jamais validé.

// A16 (2026-08-27) — le tranchage du verrou NEOST_LINELEN, instruit par la mesure.
// Historique : jusqu'au 2026-07-08 tous les sites (Machine + Shifter) partageaient
// UNE variable, OFF par défaut. Le tranchage WS3 (45f9a65) a basculé le défaut à ON
// côté Machine SEULEMENT — les quatre sites de ce fichier sont restés OFF, et la
// production exécute depuis un couple Machine-ON/Shifter-OFF… qui est en réalité LA
// configuration validée par la suite (étalons TOUS OK, avant comme aujourd'hui).
// Tenté le 2026-08-27 : unifier le défaut à ON → le glue-selftest SEGFAULTE
// (SIGSEGV, reproduit aussi sur le code d'avant avec NEOST_LINELEN=1 — la recette
// d'A/B documentée crashait donc déjà). Les deux moitiés sont DEUX fonctionnalités :
//  · NEOST_LINELEN (défaut ON, =0 pour l'A/B) — le canal HBL_Pos/nCyclesPerLine
//    côté Machine, validé WS3. Lecteur unique : lineLenEnv(), partagé avec
//    Machine.cpp (lineLenOn_).
//  · NEOST_LINELEN_ATTR (défaut ON depuis le 2026-09-01) — l'ATTRIBUTION à la
//    grille réelle des débuts de ligne (glue_.lineStart) côté Shifter : le chantier
//    V3, CLOS à l'oracle (cf. la fin de ce bandeau). =0 rétablit la grille fixe
//    frameCycle/512 pour un A/B — et fait rougir l'étalon freq_switch.
// Séparer les variables ferme le piège : poser NEOST_LINELEN=1 pour un A/B
// n'arme plus silencieusement un chemin expérimental non validé.
//
// A16b (2026-08-28) — le SEGFAULT est corrigé, et la cause n'était pas dans le
// selftest. L'hypothèse portée au TODO (« glue_.lineStart vraisemblablement vide ou
// désynchronisé ») est CONFIRMÉE à la ligne près par ASan+UBSan :
//     runtime error: reference binding to null pointer of type 'long long'
//     AddressSanitizer: SEGV on unknown address 0x000000000000 (READ)
//       #0 Shifter::liveGlueCatchUp(int)   Shifter.cpp:537
//       #1 Shifter::liveLineDisplayed(int) Shifter.cpp:1259
//       #2 Shifter::glueSelfTest()         Shifter.cpp:2219
// glue_.lineStart était VIDE — donc data() == nullptr — parce que seul beginFrame()
// le dimensionnait, et que glue_.replayGlue() redimensionnait glue_.lines SEUL. Le
// glue-selftest appelle glue_.replayGlue() sans beginFrame() : il tombait dessus à coup
// sûr. Mais le même trou existait EN PRODUCTION, silencieusement, pour une trame
// dont lpf change en cours de route — cas que le commentaire de Shifter::serialize
// admet explicitement. Le correctif tient l'invariant dans replayGlue (cf. la note
// A16b là-bas) ; l'auto-test `glue_selftest_attr` du manifeste le garde armé.
// V3 CLOS le 2026-09-01. Le « vert avec le verrou armé » ne prouvait rien, et pour
// une raison qu'on ne soupçonnait pas : le verrou NE FAISAIT RIEN. Sous
// NEOST_LINELEN_ATTR la longueur de ligne retombait à cpl à chaque ligne et n'était
// corrigée que par un Freq_match tombant SUR la ligne — 140 lignes de 60 Hz sans
// écriture restaient à 512, la grille réelle ne dérivait jamais. Exhibiteur construit
// exprès (tools/make_freqswitch_test.py, étalon `freq_switch`) : plage de 140 lignes
// 60 Hz (dérive 560 cyc) puis bascules alternées. Trace `video_sync` d'Hatari contre
// `[attr]` (NEOST_VARLINE_TRACE) : avec la longueur de base posée par l'état freq/res
// au début de ligne (glueLineLenFor, ≙ Video_StartHBL → nCyclesPerLine), NeoST
// attribue les 18 écritures de la trame à la MÊME ligne et au MÊME cycle qu'Hatari
// (169/336 174/268 … 242/508 247/468) ; la grille fixe en manque 17 sur 18, d'une à
// deux lignes. Palier pixel entier à 0 px avec le canal armé : rien d'existant ne
// bouge, seul l'exhibiteur le voit — c'est ce qu'il fallait prouver.
bool Shifter::lineLenEnv() {
    static const bool on = envFlag("NEOST_LINELEN", true);
    return on;
}


// Seuil de détection « image spec512 » : nombre d'écritures palette MOT par trame
// à partir duquel on bascule sur le re-rendu intra-ligne. **1 = le défaut Hatari**
// ([D] configuration.c:769 @ f0736b24 nSpec512Threshold = 1 ; [D] spec512.c:222 @ f0736b24 compare en >=) : la
// PREMIÈRE écriture palette de la trame suffit — toute trame qui touche la palette
// est rendue palette-par-pixel, datation −25/alignement bus compris. C'est ce qui
// rend l'écriture palette mid-ligne byte-exacte face à l'oracle même HORS image
// Spectrum 512 (banc poll : bascule de couleur à x=49..61 selon le cycle d'écriture,
// l'ancien seuil 512 laissait ces trames au rendu ligne-à-ligne → bascule figée au
// début d'aire active, ~1330 px/trame de résidu). L'ancien seuil élevé (512 mots,
// « ne jamais toucher les trames ordinaires ») divergeait de Hatari par principe.
static constexpr int kSpec512Threshold = 1;

// Correction de datation de la LECTURE du compteur vidéo $FF8205/07/09, en cycles.
// Pendant côté lecture de kSpec512AlignCyc (qui aligne les ÉCRITURES). Port du modèle
// Hatari Video_CalculateAddress : Hatari date la lecture PLUS TÔT que le cycle de bus
// brut — FrameCycles = Video_GetCyclesSinceVbl_OnReadAccess() − 8 (le « magic 8 »),
// plus l'offset « read effective N cyc avant la fin de l'instruction » (cycles.c,
// Cycles_GetInternalCycleOnReadAccess). NeoST échantillonne au cycle de lecture brut de
// Moira (liveNow) → 2 cyc trop tard. Sans correction, la valeur tombe PILE sur la
// frontière de cellule-mot de la quantification (X−lineStart)>>1 &~1 (granularité 4 cyc) :
// les démos spec512 à auto-synchro (BEE512…) qui lisent $FF8209 puis sautent dans un
// nop-slide calculé atterrissent ±4 cyc une trame sur deux → image STATIQUE qui clignote
// à 25 Hz (~1418 px/trame). −2 cyc recentre la lecture dans la cellule. Valeur EXACTE
// (pas un simple ≡2 mod 4 anti-flicker) calée sur l'oracle Hatari (TRACE_VIDEO_COLOR) :
// 1ʳᵉ écriture palette ligne 64 datée cyc=80 stable côté Hatari ; NeoST sans correction
// oscille 76↔80, avec −2 se verrouille sur 80 (= Hatari). Flicker plein-diaporama
// (BEE512/sun/PLANET/ANIMAL, fenêtre 540..1010) : 111 paires → 0.
// Datation des LECTURES du compteur vidéo $FF8205/07/09 — VALEUR FIDÈLE
// THÉORIQUE **−6** (2026-07-03) = la dérivation « fin d'accès − 8 » de
// Video_CalculateAddrees (doc convergence §8, cible #1). L'ancien −14
// « calibré à l'oracle » (2026-07-02, banc poll) était CO-CALIBRÉ avec
// l'ancienne datation write (−6) autour d'un résidu commun de +8 : les DEUX
// datations ont été ramenées ENSEMBLE (+8 chacune) à leurs valeurs fidèles
// de la table §8 (read −6, write +2). Mesure décisive (menu robot Cuddly,
// oracle video_addr + cpu_disasm) : chemin CPU inter-trame et ancre VBL
// IDENTIQUES à Hatari, mais valeur $8209 lue 4-6 octets PLUS PETITE au même
// instant → la sortie du synchroniseur (pc=f264, octet bas > $40 en SIGNÉ)
// glissait de L34 à L36 ~1 trame/10 → clignotement vertical bistable.
// Validé ENSEMBLE : Cuddly 250/250 verrouillées (225/250 avant), EL top-trick
// 40/40, LX titre propre, SHO byte-identique, étalons 19/19 + TOUS OK.
// NEOST_VC_OFF ajuste pour le diagnostic/A/B (−8 → ancien −14).

// La machine GLUE (masques de bordure, table de timings, wakeup state) vit
// désormais dans core/VideoGlue.hpp — cf. A32.

Shifter::Shifter(Bus& bus) : bus_(bus) {
    resizeFor(mode);
    glue_.border336At = [this](int line) { return lineBorder336(line); };
    glue_.machine = &bus_.machine;
    glue_.wakeState = glue::defaultWakeState();
    syncGlueFrame();
}

// Remise à zéro au RESET machine — port fidèle de Video_Reset ([D] video.c:812 @ f0736b24).
// Hatari remet : la base vidéo (VideoBase = 0), les registres STE (LineWidth,
// HWScrollCount) et leurs modifications DIFFÉRÉES (NewLineWidth/NewHWScrollCount
// = −1, VideoCounterDelayedOffset = 0), l'état mémorisé de la Glue
// (ShifterFrame.Freq/Res = −1) et les lignes par-trame (Video_InitShifterLines).
// Video_Reset_Glue ([D] video.c:906 @ f0736b24) remet en plus freq $FF820A = 0 et la résolution
// à basse (moniteur couleur — le mono est piloté ailleurs, bit7 GPIP).
// ⚠ Video_Reset ne touche PAS la palette : les registres couleur survivent au
// reset (vérifié : aucun accès à HBLPalettes/IoMem $FF8240 dans Video_Reset).
void Shifter::reset() {
    nativeFrame_.clear();
    nativeWidth_ = nativeHeight_ = 0;
    ttFrame_ = false;
    videlFrame_ = videlCadence_ = false;
    nativeActiveX_ = nativeActiveY_ = nativeActiveW_ = nativeActiveH_ = 0;
    nativeVidelColumnUnits_ = nativeVidelRowUnits_ = 0;
    nativeVidelLeft_ = nativeVidelRight_ = 0;
    ttResolution_ = 0;
    ttFrameBase_ = ttHeldColor_ = 0;
    ttDrawLine_ = -1;
    ttDrawPixel_ = 0;
    ttScreenReadable_ = false;
    ttRaster_.clear();
    videoBase = 0;                       // VideoBase = 0L
    glue_.lateHiOn = false;
    // Video_Reset_Glue : freq et résolution à 0 (le RESET 68000 remet la Glue à
    // 60 Hz / basse rés ; TOS reprogramme aussitôt).
    sync = 0;
    mode = Mode::Low;
    // Registres STE + modifications différées annulées (« cancel pending
    // modifications set before the reset », [D] video.c:852-853 @ f0736b24).
    lineWidth            = 0;
    hwScrollCount        = 0;
    hwScrollPrefetch     = false;
    hwScrollReg8264_     = 0;
    steBorderFlag_       = false;
    newSteBorderFlag_    = false;
    noscroll_            = true;   // [B] ST-4081 feuille 10 : NOSCROLL à 1 au reset
    newLineWidth_        = -1;
    newHwScrollCount_    = -1;
    newHwScrollPrefetch_ = false;
    vc_.clearPendingWrites();
    // Résolution côté Shifter (ShifterFrame.Res_Shifter = −1, ResPosStop_Shifter
    // effacé, VideoRasterDelayedInc et DisplayPixelShift par ligne remis à 0).
    shifterRes_       = static_cast<uint8_t>(mode);
    lastShifterRes_   = -1;
    shifterResCyc_    = -1;
    shifterResLine_   = -1;
    stopFromFc_       = -1;
    lastStopFromFc_   = -1;
    lastStopToFc_     = -1;
    vc_.clearStopInc();
    shifterStopLine_  = -1;
    shifterStopShift_ = 0;
    // ShifterFrame.Freq/Res = −1 ([D] video.c:824-825 @ f0736b24) : le filtre « même valeur
    // ignorée » de recordSyncWrite repart neutre — la 1ʳᵉ écriture freq/res
    // après reset est TOUJOURS traitée.
    glue_.lastFreq = -1;
    glue_.lastRes  = -1;
    // Compteur vidéo matérialisé (≙ pVideoRaster = &STRam[0]) + restart fin de trame.
    vc_.resetAll();
    // État glue PAR-TRAME (≙ Video_InitShifterLines + Video_ClearOnVBL) : écritures
    // datées purgées, curseurs live remis, bordures nominales, spec512 désarmé.
    // beginFrame ré-écrase tout au prochain début de trame ; on garantit ici un
    // état cohérent pour les lectures $FF8205/07/09 d'ici là.
    glue_.syncWrites.clear();
    colorWrites_.clear();
    scrollWrites_.clear();
    counterWritten_ = counterSplit_ = false;
    if (!scrollDates_.empty()) frameStartScroll_ = scrollDates_.back().count;
    scrollDates_.clear();
    paletteAccesses_ = 0;
    spec512Active_   = false;
    glue_.bordersTrick    = false;
    frameMode_ = mode;
    frameStartRes_ = static_cast<int>(mode) & 3;
    frameSync_ = sync;
    syncGlueFrame();
    resizeFor(frameMode_);
    const Geometry g = geometry();
    glue_.liveStartHBL   = g.dispStartLine;
    glue_.vdeOn   = g.dispStartLine;
    glue_.vdeOff     = g.dispStartLine + g.displayLines;
    glue_.vOverscan  = 0;
    glue_.blankLines = 0;
    glue_.hblPos     = -1;
    glue_.cyclesLine = -1;
    glue_.screenRefreshRate = (sync & 0x02) ? 50 : 60;
    glue_.liveLine   = -1;
    glue_.preStartLine = -1;
    glue_.liveWi     = 0;
    glue_.liveRes    = 0;
    glue_.liveFreq50 = (sync & 0x02) ? 1 : 0;
    glue_.liveLen    = g.cyclesPerLine;
    std::fill(glue_.lines.begin(), glue_.lines.end(), GlueLine{ -1, 0, 0, 0 });
    std::fill(glue_.lineStart.begin(), glue_.lineStart.end(), int64_t{0});
    std::fill(lineSnapLen_.begin(), lineSnapLen_.end(), static_cast<uint16_t>(0));
}

uint32_t Shifter::stColorToArgb(uint16_t c) {
    // Format STE : %0000 RRRR GGGG BBBB (4 bits par canal). Le ST n'utilise que
    // les 3 bits bas de chaque nibble ; le STE ajoute un 4e bit (bit3) qui pèse
    // une DEMI-marche, d'où des teintes intermédiaires. Port fidèle de Hatari
    // conv_st.c (ConvST_SetupRGBTable) : v8 = ((c4&0x7)<<1)|((c4&0x8)>>3) puis
    // v8 |= v8<<4 (réplique le nibble pour étirer 4→8 bits). Pour un coloris ST
    // (bit3=0) cela donne la même nuance qu'avant (ex. 7 → 0xEE).
    const uint8_t r4 = (c >> 8) & 0xF;
    const uint8_t g4 = (c >> 4) & 0xF;
    const uint8_t b4 = (c >> 0) & 0xF;
    auto ex = [](uint8_t c4) -> uint32_t {
        uint32_t v = ((c4 & 0x7u) << 1) | ((c4 & 0x8u) >> 3);
        v |= v << 4;
        return v;
    };
    return 0xFF000000u | (ex(r4) << 16) | (ex(g4) << 8) | ex(b4);
}

Shifter::FrameGeometry Shifter::frameGeometry(Mode m, bool showPalTop) {
    // Lignes ACTIVES (display-enable) décodées et offset de l'écran actif dans le
    // buffer. En basse rés bordée, le buffer overscan ajoute des bordures autour
    // de l'écran 320×200 (cf. kBorder*). Sinon le buffer = l'écran actif (offset 0).
    int aw = 320, ah = 200;                       // dimensions de l'écran ACTIF
    switch (m) {
        case Mode::Low:    aw = 320; ah = 200; break;   // 16 couleurs
        case Mode::Medium: aw = 640; ah = 200; break;   // 4 couleurs
        case Mode::High:   aw = 640; ah = 400; break;   // monochrome
    }
    const bool border = (m == Mode::Low) && kBordersEnabled;
    FrameGeometry g;
    g.x  = border ? kBorderLeftPx   : 0;
    g.y  = border ? kBorderTopLines + (showPalTop ? kPalTopBackground : 0) : 0;
    g.w  = border ? (kBorderLeftPx + aw + kBorderRightPx) : aw;
    g.h  = border ? (g.y + ah + kBorderBotLines) : ah;
    g.ah = ah;
    return g;
}

void Shifter::resizeFor(Mode m) {
    const FrameGeometry g = frameGeometry(m, supportsPalTop());
    activeX_ = g.x;
    activeY_ = g.y;
    const int w = g.w;
    const int h = g.h;
    curAH_ = g.ah;
    // La taille du tampon fait partie du test : sans elle, une géométrie restaurée
    // d'un save-state qui coïncide avec celle du mode courant sauterait la
    // réallocation et laisserait frame_ sous-dimensionné (cf. l'invariant posé
    // dans Shifter::serialize).
    if (w == curW_ && h == curH_ &&
        frame_.size() == static_cast<std::size_t>(w) * static_cast<std::size_t>(h)) return;
    curW_ = w; curH_ = h;
    frame_.assign(static_cast<std::size_t>(w) * h, 0xFF000000u);
}

// Broche /RESET du 68000 (instruction RESET, Bus::peripheralReset).
//  • ST et STE : fréquence $FF820A = 0 (60 Hz) et résolution basse — port de
//    Video_Reset_Glue ([D] video.c:906 @ f0736b24, appelé par customreset,
//    cpu/hatari-glue.c:54 @ f0736b24). [B] ST-4081 feuille 10 : PAL (PA027), synchro
//    externe (PA034) et MDE0/MDE1 (PA033/PA024) ont leur XR tiré de NA2(RESB, PORB) (PA039).
//    La palette n'est pas touchée : [B] Atari, Engineering Hardware Specification of the ST, 7 janvier 1986,
//    p. PDF 10 (§ 3.2) : « reset: not affected » ; « all zeros » pour la résolution, et pour $FF820A p. PDF 16.
//  • STE seulement — le GST MCU efface aussi, sur la même ligne :
//    - la largeur de ligne $FF820F et la base vidéo $FF8201/03/0D : [B] ST-4081 feuille 12,
//      bascules HOFF (PC075…) et base (PC085…, PC094…, PC102…) remises par LRESB
//      (PC084/PC083, PC093) ; [D] gstmcu.v:401-405 @ 4a6db7cc ;
//    - NOSCROLL, remis à 1 : [B] feuille 10, latch PA017, XS = NA2(RES, PORB) (PA016) ;
//      [D] gstmcu.v:340 @ 4a6db7cc. Le scroll ne prefetche plus, le latch 336 px tombe.
//    Hatari (customreset) ne touche à aucun des trois : écart voulu, la netlist prime.
//    Le DÉCALAGE de pixels du Shifter ($FF8265, 4 bits) est GARDÉ : [D] gstshifter.v:142-146
//    @ a00deb5b l'efface, mais ce Shifter de MiSTery est une conception propre, pas un relevé
//    du GST Shifter ; Hatari le garde. [B] Le GST Shifter n'a pas de broche RESET : schémas Atari
//    STe C300780-001 rév. A, feuille 4 (U401), et Mega STE rév. 2 du 25 avril 1990, feuille 5 (U502).
//    ⚠ Le Shifter du ST non plus (C070231, feuille 2, U31, 40 broches) : sa copie de la résolution
//    ne tombe pas par une broche. [D-schéma] ijor, puce décapsulée (Atari-Forum t=29658, p333240,
//    30 nov. 2017) : elle a un reset interne, actif quand LOAD et CS sont actifs ensemble, état propre
//    au reset. Le « reset: all zeros » de 1986 tient donc pour le ST. GST Shifter du STE : non relevé.
//    Le compteur vidéo continue (il n'est pas dans ces latches) ; le TOS reprogramme la base
//    à l'amorçage, pas $FF820F ni $FF8264/65 (TOS 1.62/2.06 : aucune écriture relevée).
//  • Le son DMA n'est PAS coupé : [B] feuille 13, le latch SNDON (PD105) n'a pour reset que
//    PORB, ITESTB (PD109) et STOFF (PD110), pas LRESB. [D] gstmcu.v:438 @ 4a6db7cc le coupe
//    sur resb : écart du RTL, non suivi. Ses adresses, elles, tombent : DmaSound::resbReset.
void Shifter::resetGlue(bool mono) {
    sync = 0;                                   // $FF820A = 0 → 60 Hz
    mode = mono ? Mode::High : Mode::Low;       // ST_HIGH_RES / ST_LOW_RES
    // Video_Reset_Glue écrit IoMem[$FF8260] sans passer par le handler : la valeur
    // est la même côté Shifter, sans toucher au filtre Res_Shifter.
    shifterRes_ = static_cast<uint8_t>(mode);
    if (!machineIsSte(bus_.machine)) return;
    if (hwScrollCount != 0) NEOST_F("shifter.ste_reset_finescroll");
    lineWidth = 0; newLineWidth_ = -1;
    videoBase = 0;
    noscroll_ = true;
    hwScrollPrefetch = false; steBorderFlag_ = false;
    newHwScrollPrefetch_ = false; newSteBorderFlag_ = false;
}

// Verrouille la résolution ET la fréquence de la trame : le décodage ligne à
// ligne s'y tient (un changement de $FF8260 ou $FF820A en cours de trame ne prend
// effet qu'à la suivante, comme l'ancien renderFrame qui figeait la rés. au moment
// du décodage). La géométrie de la trame (cycles/ligne, lignes/trame) découle de
// ce couple — cf. geometry() — et est lue par Machine juste après cet appel.
void Shifter::beginFrame() {
    if (writeLog_) writeLog_->beginFrame();   // inspecteur ouvert : journal de la trame qui commence
    ttFrame_ = bus_.machine == MachineType::Tt;
    if (ttFrame_) { beginTtFrame(); return; }
    videlFrame_ = bus_.machine == MachineType::Falcon;
    if (videlFrame_) { beginVidelFrame(); return; }
    // État de LIGNE de la Glue, hors save-state : remis à zéro à chaque trame pour que
    // le direct, le rejeu de fin de trame et une reprise d'état partent du même point.
    glue_.lateHiOn = false;
    frameMode_ = mode;
    frameStartRes_ = static_cast<int>(mode) & 3;
    // Une trame qui démarre en moyenne résolution peut mêler des lignes basses : DHS Double Rez
    // Trouble termine chaque trame en res=1 après des impulsions hi/low. Le chemin moyenne
    // décode toute la trame en 2 plans, sans bordures : on garde le chemin bas, qui décide
    // ligne par ligne (cf. renderGlueFrame). [D] Hatari video.c, Video_StoreResolution @ f0736b24.
    if (mode == Mode::Medium)
        for (const auto& w : glue_.syncWrites)
            if (w.isRes && (w.val & 3) != 1) { frameMode_ = Mode::Low; break; }
    // Même chemin bas (bordé) pour une trame moyenne quand la trame précédente a OUVERT une
    // bordure (glue_.bordersTrick / vOverscan, résultat du replay de fin de trame, sérialisés).
    // Le chemin moyenne n'a pas de bordure : leur contenu disparaissait. Mesuré sur Closure,
    // trames 2603-3130 (l'image du personnage sur fond blanc, juste après la partie SYNC) :
    // 3 trames sur 8 démarraient en moyenne sans écriture « basse » dans la trame d'avant,
    // passaient en 640×200 sans bordure, et le haut et le bas de l'image, dessinés DANS les
    // bordures, clignotaient (rapport de l'auteur, 2026-11-13). Le chemin bas décode les
    // lignes moyennes ligne par ligne (lineMed, cf. renderGlueFrame).
    // [D] Hatari conv_st.c:150-153 + convert/med640x32.c:19-31 @ f0736b24 — la conversion
    // moyenne parcourt la MÊME fenêtre bordée que la basse (STScreenStartHorizLine..End,
    // STScreenLeftSkipBytes) et choisit la résolution ligne par ligne.
    // [F] Le pronostic se fait sur la trame PRÉCÉDENTE (le mode se verrouille avant que la
    // trame ne coure) : la 1ʳᵉ trame qui ouvre ses bordures en moyenne les perd encore.
    // Tranché par : un buffer qui changerait de géométrie en fin de trame.
    if (frameMode_ == Mode::Medium && (glue_.bordersTrick || glue_.vOverscan != 0)) {
        NEOST_F("shifter.med_border_prev_frame");
        frameMode_ = Mode::Low;
    }
    frameSync_ = sync;
    syncGlueFrame();                  // A32 : mode et fréquence de la trame enfin verrouillés
    resizeFor(frameMode_);
    // Réinitialise l'enregistrement spec512 de la trame qui commence. La palette
    // courante devient la base du replay (= état de fin de trame précédente ; les
    // écritures palette de CETTE trame seront rejouées par-dessus, datées).
    colorWrites_.clear();
    scrollWrites_.clear();
    counterWritten_ = counterSplit_ = false;
    if (!scrollDates_.empty()) frameStartScroll_ = scrollDates_.back().count;
    scrollDates_.clear();
    paletteAccesses_ = 0;
    spec512Active_   = false;
    frameStartPalette_ = palette;
    glue_.syncWrites.clear();
    glue_.bordersTrick = false;
    glue_.sideTrick    = false;
    glue_.sideTrickLines = 0;
    // VDE_On live du compteur vidéo : valeur nominale selon la fréquence verrouillée
    // (50 Hz → 63, 60 Hz → 34). En MONO (haute rés), Hatari force nStartHBL =
    // VIDEO_START_HBL_71HZ = 34 QUELLE QUE SOIT la fréquence du registre $FF820A
    // (Video_ResetShifterTimings, [D] video.c:4498-4504 @ f0736b24 : haute rés ⇒ 71 Hz ⇒ 34) —
    // cohérent avec geometryFor(High) qui pose déjà dispStartLine = 34. Les
    // bascules freq de la trame peuvent l'avancer (retrait bordure haute) via
    // updateLiveStartHBL.
    glue_.liveStartHBL = (frameMode_ == Mode::High) ? 34
                                               : ((frameSync_ & 0x02) ? 63 : 34);
    // Compteur vidéo matérialisé : LATCH de la base au début de trame (port
    // Video_ClearOnVBL → Video_RestartVideoCounter : pVideoRaster = &STRam[VideoBase]).
    // Une écriture $FF8201/03 en cours de trame ne réapparaîtra qu'ici, à la trame
    // suivante — comme sur le vrai matériel. Les écritures différées (NewHWScrollCount,
    // NewLineWidth, offset compteur) ne sont PAS effacées : Hatari ne les purge qu'au
    // reset vidéo, elles s'appliquent à la prochaine fin de ligne active.
    // VSYNC recharge continûment le compteur : retenir la base à sa FIN,
    // donc aussi une écriture entre le début du restart (310/260) et la ligne 0.
    // shforstv écrit à 310:82 en sortie de pause ; figer à 310:56 mélangeait
    // l'ancienne base et le nouveau programme de lignes pendant une trame.
    vc_.beginFrame(videoBase, kVideoAddrMask);   // base de trame, restart consommé, ligne 0
    updateRasterWindow();
    // Scroll hard « Shifter arrêté » : comme le DisplayPixelShift d'Hatari
    // (Video_InitShifterLines à chaque VBL), le décalage ne vaut que pour la trame
    // où le stop a eu lieu. ⚠ Hatari note lui-même (TODO [D] video.c:1915 @ f0736b24) que sur le
    // vrai STF le décalage devrait PERSISTER aux trames suivantes ; faute de mesure
    // matérielle, on garde le comportement de la référence.
    shifterStopLine_  = -1;
    shifterStopShift_ = 0;
    // Les positions du dernier changement de résolution Shifter sont en cycles de
    // la trame PRÉCÉDENTE : la ligne n'a plus de sens (un stop à la ligne 100 de la
    // trame k ne se compare pas à la ligne 100 de la trame k+1), et un arrêt qui
    // chevauche le VBL repart du cycle 0 de la nouvelle trame.
    shifterResLine_  = -1;
    if (stopFromFc_ >= 0) stopFromFc_ = 0;
    lastStopFromFc_  = -1;
    lastStopToFc_    = -1;
    commitAnchor_ = -1;   // ancre verticale du commit : re-latchée au 1er commit
    // Fond bordure : remplit tout le buffer overscan avec la couleur de bordure
    // (registre 0) au début de trame. Les lignes actives écrasent leur zone ; les
    // bordures haut/bas et les côtés non réécrits restent à cette couleur. (Phase 1 :
    // couleur de bordure figée à la trame ; les barres raster en bordure haut/bas
    // viendront avec le retrait de bordures et le suivi du registre 0 par ligne.)
    if (bordered()) {
        const uint32_t bg = stColorToArgb(palette[0]);
        std::fill(frame_.begin(), frame_.end(), bg);
    }
    // Base du latch bord gauche : la 1ʳᵉ ligne active prend le registre 0 de début de
    // trame (aucune ligne active « précédente » encore). Réamorcé à chaque trame.
    leftBorderPal0_ = palette[0];
    // Machine Glue LIVE : prépare l'état par-ligne de la nouvelle trame. Mêmes
    // structures que replayGlue — qui ré-écrase TOUT en fin de trame à partir des
    // mêmes glue_.syncWrites, donc live et replay donnent le même résultat ; entre-temps
    // videoCounter() peut consulter la fenêtre DE réelle de la ligne courante.
    if (frameMode_ != Mode::High) {
        const Geometry g = geometry();
        glue_.lines.assign(static_cast<std::size_t>(g.linesPerFrame) + 2, GlueLine{ -1, 0, 0, 0 });
        // Capture par ligne (cf. lineSnap_) : remise à zéro des longueurs — le gros
        // tampon d'octets n'a pas besoin d'être effacé (len fait foi).
        lineSnapLen_.assign(glue_.lines.size(), 0);
        lineSnap_.resize(glue_.lines.size() * static_cast<std::size_t>(kLineSnapBytes));
        lineScrollSnap_.assign(glue_.lines.size(), 0);   // scroll fin STE par ligne (cf. renderGlueFrame)
        glue_.vdeOn   = g.dispStartLine;
        glue_.vdeOff     = g.dispStartLine + g.displayLines;
        glue_.vOverscan  = 0;
        glue_.blankLines = 0;
        glue_.screenRefreshRate = (frameSync_ & 0x02) ? 50 : 60;
    }
    glue_.liveLine   = -1;
    glue_.preStartLine = -1;
    glue_.liveWi     = 0;
    glue_.liveRes    = frameStartRes_ == 3 ? 0 : frameStartRes_;
    glue_.liveFreq50 = (frameSync_ & 0x02) ? 1 : 0;
    // LINELEN : échelle des débuts de ligne réels (remplie au fil des avances).
    glue_.lineStart.assign(glue_.lines.size(), 0);
    glue_.liveLen = geometry().cyclesPerLine;
}

// Décode les index de palette (ou bit mono) d'UNE scanline dans `idx`, selon la
// résolution VERROUILLÉE de la trame. Renvoie le décalage scroll fin STE.
int Shifter::decodeLineIndices(int y, uint8_t* idx) const {
    const int  W      = rasterWidth() + ((steBorderFlag_ && bordered()) ? 16 : 0);
    const bool hi     = (frameMode_ == Mode::High);
    const int  planes = hi ? 1 : (frameMode_ == Mode::Medium ? 2 : 4);  // plans entrelacés
    const int  bpl    = hi ? 80 : 160;                  // octets/ligne AFFICHÉE
    const int  groupB = 2 * planes;                     // octets pour 16 px (1 mot/plan)
    const int  groups = W / 16;                         // groupes de 16 px affichés
    const int  scroll = hwScrollCount;                  // 0 hors STE scrollé ($FF8264/65)

    // Line-offset STE ($FF820F) : le shifter saute `lineWidth` MOTS en fin de ligne
    // → la ligne suivante démarre `bpl + lineWidth*2` octets plus loin (stride). Sur
    // ST/STF lineWidth=0 → stride = bpl (rendu strictement inchangé). Le scroll fin
    // avec prefetch ajoute 1 mot par plan (cf. scrollCounterAdvance).
    const uint32_t stride = static_cast<uint32_t>(bpl) + static_cast<uint32_t>(lineWidth) * 2u
                          + static_cast<uint32_t>(scrollCounterAdvance());
    // Adresse de la ligne : le compteur MATÉRIALISÉ (vc_.lineBase, ≙ pVideoRaster) pour
    // le rendu live séquentiel — il accumule les strides RÉELS (lineWidth variable,
    // écritures du compteur $FF8205/07/09, scroll) — sinon repli analytique depuis la
    // base latchée de la trame (re-rendus spec512/renderFrame, où ces effets STE
    // dynamiques ne sont pas rejoués).
    uint32_t base = (y == vc_.lineY) ? vc_.lineBase
                                    : vc_.frameBase + static_cast<uint32_t>(y) * stride;
    // En moyenne résolution, la fenêtre hôte commence au pixel actif : les
    // 8 octets supplémentaires à gauche restent hors du framebuffer.
    if (steBorderFlag_ && frameMode_ == Mode::Medium) base += 8;

    // Deux variantes matérielles (port Video_CopyScreenLineColor) :
    //  • $FF8265 (PREFETCH) : le shifter lit un groupe de 16 px DE PLUS (1 mot par
    //    plan, juste après la ligne) pour fournir les `scroll` pixels qui entrent
    //    par la droite — la ligne entière est décalée À GAUCHE de `scroll` px.
    //  • $FF8264 (SANS prefetch) : aucun mot supplémentaire — l'affichage démarre
    //    16 px plus tard (premiers 16 px = couleur 0) et s'arrête au point normal :
    //    dst[c] = source[c-16+scroll]. On pré-transforme idx pour que l'émetteur
    //    (`idx[c + scroll]`) produise ce résultat : données décodées à partir de
    //    idx[16], puis idx[0..16+scroll) mis à l'index 0 (memmove+memset d'Hatari).
    //    En MONO, Hatari ne distingue pas le prefetch (Video_CopyScreenLineMono) →
    //    toujours le modèle prefetch.
    const bool prefetch = hwScrollPrefetch || hi;
    const int decodeGroups = (scroll && prefetch) ? groups + 1 : groups;
    int px = (scroll && !prefetch) ? 16 : 0;
    const bool late = !lateWrites_.empty() && y == vc_.lineY;   // cf. noteRamWrite
    const auto word = [&](uint32_t a) {
        return late ? fetchedWord(a & kVideoAddrMask) : bus_.ramCycleRead16(a & kVideoAddrMask);
    };
    for (int g = 0; g < decodeGroups; ++g) {
        // Chaque mot est adressé modulo 4 Mo (compteur 22 bits, cf. kVideoAddrMask —
        // port video_memcpy_mmu) : une ligne qui chevauche $3FFFFF reprend en $000000.
        const uint32_t a  = base + static_cast<uint32_t>(g) * groupB;
        const uint16_t p0 = word(a);
        const uint16_t p1 = planes > 1 ? word(a + 2) : 0;
        const uint16_t p2 = planes > 2 ? word(a + 4) : 0;
        const uint16_t p3 = planes > 3 ? word(a + 6) : 0;
        // Dé-entrelacement des plans par TABLE, 8 pixels d'un coup (cf. kSpread) :
        // la boucle bit à bit qu'il y avait ici pesait ~10 % des instructions du
        // programme au profil callgrind — c'est le point chaud n°1 de la vidéo, appelé
        // pour chaque groupe de 16 px de chaque ligne affichée de chaque trame.
        // Chaque octet de kSpread[b] vaut 0 ou 1 : les décalages de 1, 2 et 3 restent
        // donc CONFINÉS à leur octet (valeur max 8), sans retenue d'un octet sur
        // l'autre — c'est ce qui permet de composer les quatre plans en une seule
        // opération 64 bits, et ce qui la rend indépendante du boutisme de l'hôte.
        for (int half = 0; half < 2; ++half) {
            const int sh = half ? 0 : 8;               // octet fort d'abord (px croissants)
            const uint64_t v = kSpread[(p0 >> sh) & 0xFF]
                             | (kSpread[(p1 >> sh) & 0xFF] << 1)
                             | (kSpread[(p2 >> sh) & 0xFF] << 2)
                             | (kSpread[(p3 >> sh) & 0xFF] << 3);
            std::memcpy(idx + px, &v, 8);
            px += 8;
        }
    }
    if (scroll && !prefetch)
        std::memset(idx, 0, static_cast<std::size_t>(16 + scroll));   // bord gauche couleur 0
    return scroll;
}

// Avance SUPPLÉMENTAIRE du compteur vidéo par ligne due au scroll fin (port des
// `pVideoRaster += n*2` de Video_CopyScreenLine*) : avec PREFETCH ($FF8265) le
// shifter a consommé 1 mot PAR PLAN de plus (8 octets en basse rés, 4 en moyenne) ;
// sans prefetch ($FF8264) : rien. En mono, Hatari avance toujours d'1 mot.
int Shifter::steBorderBytes(uint32_t bm) {
    // Priorités des branches de recopie Hatari [D] video.c:4020-4075 @ f0736b24. Le retrait
    // court STE LOW se cumule avec +8 octets, pas le retrait MED ni LEFT_PLUS_2.
    // Le retrait long précharge un mot, en mode 336 px comme avec le scroll fin (cf. prefetchBytes).
    if (bm & glue::LEFT_OFF) return 2;
    return (bm & (glue::LEFT_OFF_MED | glue::LEFT_OFF_2_STE_MED | glue::LEFT_PLUS_2)) ? 0 : 8;
}

// Octets de plus lus par le scroll fin avec prefetch ($FF8265) : un mot par plan. Le retrait
// gauche ouvre la ligne en haute résolution, où un mot suffit : 2 octets, pas 8 (ligne de
// 230 + 2 = 232 octets).
// [B] STE Developer Addendum, 1989, p. PDF 8 : une lecture de plus, quatre mots en basse résolution, un en
//     monochrome ; deux en moyenne : déduit. Le cas du retrait gauche n'y est pas.
// [D] Hatari video.c:4233-4240 @ 36a8acf0 (« we don't add 8 bytes (see above), but 2 », limité à
//     la ligne de 230 octets) ; [D] Steem SSE 4.2.1 glue.cpp:712 @ SVN r1514 (haute résolution au
//     début de DE, bordure droite ouverte ou non).
// [D-RTL] GSTMCU @ 4a6db7cc (transcription du schéma ST-4081) : sans NOSCROLL, la haute résolution
//     avance DE d'un seul étage (gstmcu.v:892). Compteur lu par fx68k en fin de ligne, 2026-12-12 :
//     186 octets sans préchargement, 188 avec, en scroll fin comme en mode 336 px.
// [B] ST-4081 rév. A f. 29 (sha256 935c4dd9…) : PT030, PT026, PT017, PT010 et PT004 forment un registre à décalage à 2 MHz.
//     Sans NOSCROLL, HDE part de PT030, ou de PT017 en moyenne ; avec, de PT004, ou de PT026 en haute. Soit 4, 2 et
//     1 étages de 500 ns d'avance : 8, 4 et 2 octets.
int Shifter::prefetchBytes(uint32_t bm, Mode mode) {
    if (bm & (glue::LEFT_OFF | glue::HI_STAB)) return 2;
    return mode == Mode::Medium ? 4 : 8;
}

int Shifter::scrollCounterAdvance(int scanline) const {
    const uint32_t bm = scanline >= 0 && scanline < static_cast<int>(glue_.lines.size())
        ? glue_.lines[scanline].borderMask : 0;
    if (steBorderFlag_ && frameMode_ != Mode::High) return steBorderBytes(bm);
    if (!hwScrollCount) return 0;
    if (frameMode_ == Mode::High) return 2;
    if (!hwScrollPrefetch) return 0;
    return prefetchBytes(bm, frameMode_);
}

// Décode UNE scanline active (display-enable) avec l'état COURANT des registres
// (palette, base vidéo) et la place à l'offset bordure dans le buffer overscan.
void Shifter::renderLine(int y) {
    if (ttFrame_) { renderTtLine(y, ttWidth_); return; }
    if (videlFrame_) {
        if (videlCadence_) bus_.videl().renderLine(y, bus_.ram.data(), bus_.ram.size());
        return;
    }
    if (y < 0 || y >= curAH_) return;
    // Commit PARESSEUX du compteur matérialisé (2026-07-02, fidèle Video_EndHBL) :
    // les lignes < y sont committées ICI (au rendu de la ligne y = cycle
    // y·cpl+376), donc APRÈS toute écriture freq/res de FIN de ligne y−1 (ex.
    // impulsion 60→50 Hz à cyc 372-376 ouvrant la bordure droite : la calibration
    // du loader d'Enchanted Land lit $FF8209 8 cycles après l'impulsion et doit
    // voir le compteur ENCORE en marche jusqu'à 460, puis la ligne créditée de
    // 204 octets). L'ancien commit à DE_end (376) de la ligne COURANTE figeait
    // la ligne à 160 octets AVANT que l'écriture datée 376 ne soit consommée →
    // valeur figée (base+160) au lieu d'avancer (base+164) = delta nul → le
    // scan de calibration EL ne détectait jamais l'ouverture (loader bloqué).
    // Les lectures sur lignes non-committées passent par l'extrapolation
    // glueLineBytes (live) de videoCounter — mêmes valeurs, mais la fenêtre DE
    // de la ligne courante est consultée EN DIRECT. Le re-rendu hors séquence
    // (spec512/renderFrame) n'avance jamais le compteur (y ≤ vc_.lineY).
    while (vc_.lineY < y) endVideoLine();
    // Palette écrite dans la trame : renderGlueFrame() repeindra toutes les lignes en fin de trame
    // (finishFrame). Dessiner celle-ci serait perdu ; seul le latch du bord gauche fait partie de l'état.
    if (spec512Active_ && frameMode_ != Mode::High) {
        if (bordered()) leftBorderPal0_ = palette[0];
        return;
    }
    const int lead = (steBorderFlag_ && bordered()) ? 16 : 0;
    const int  W   = rasterWidth() + lead;
    const bool hi  = (frameMode_ == Mode::High);

    uint8_t idx[660];                                   // max (640/16 + 1) * 16 = 656
    const int scroll = decodeLineIndices(y, idx);

    // Début de la zone ACTIVE dans le buffer (décalée des bordures gauche/haut).
    uint32_t* dst = frame_.data() + static_cast<std::size_t>(activeY_ + y) * curW_ + activeX_ - lead;

    // Shifter ARRÊTÉ (res 3 côté Shifter) : il n'absorbe plus les mots du MMU et ne
    // sort aucun pixel — l'aire active sort NOIRE (Hatari [D] video.c:1911-1912 @ f0736b24 « all pixels
    // will be black during the time when shifter is stopped », observation Troed/
    // Sync sur STF). ⚠ Incertain : noir franc vs couleur 0, et comportement STE non
    // documenté — on applique le modèle STF aux deux, comme Hatari. Les bordures,
    // produites hors DE, gardent leur couleur.
    const bool stopped = (shifterRes_ == 3);

    // Émet W pixels à partir de l'offset `scroll`. En haute résolution = moniteur
    // MONOCHROME : seule la polarité vient du registre 0 de la palette — reg0
    // bit 0 nul = blanc sur noir. [B] Engineering Hardware Specification du 7 janvier 1986,
    // p. PDF 10 et 29 : l'inverseur suit ce SEUL bit. ⚠ Hatari teste tout le registre
    // ([D] conv_st.c:526 @ 36a8acf0, « HBLPalettes[0] & 0x777 ») : écart voulu sur $770.
    // palette[1] reste ignoré (sinon un palette[1] non noir — ex. rouge sous TOS 1.02 —
    // colorerait l'écran à tort).
    if (stopped) {
        for (int c = 0; c < W; ++c) dst[c] = 0xFF000000u;
    } else if (hi) {
        const uint8_t inv = (palette[0] & 1) ? 0 : 1;
        for (int c = 0; c < W; ++c)
            dst[c] = ((idx[c + scroll] ^ inv) & 1) ? 0xFF000000u : 0xFFFFFFFFu;
    } else {
        // Conversion $0RGB → ARGB8888 SORTIE de la boucle : elle était refaite pour
        // chacun des 320 à 640 pixels de chaque ligne, alors que `palette` ne peut
        // pas changer pendant l'émission (aucune émulation ne tourne ici — les
        // changements en cours de ligne passent par le re-rendu spec512, qui rappelle
        // renderLine). 16 conversions par ligne au lieu de W.
        uint32_t argb[16];
        for (int i = 0; i < 16; ++i) argb[i] = stColorToArgb(palette[i]);
        const uint8_t* src = idx + scroll;
        for (int c = 0; c < W; ++c) dst[c] = argb[src[c]];
    }

    // Bordures latérales de CETTE ligne. Le registre 0 (couleur de bordure) est écrit
    // par le handler HBL vers cyc 508 (fin de ligne), pour la ligne SUIVANTE. Or les
    // pixels du bord GAUCHE sortent en tout début de ligne (cyc ~0-56), AVANT cette
    // écriture → ils gardent le registre 0 latché en FIN de ligne précédente (mesuré à
    // l'oracle Hatari : bord gauche[N] == active[N−1]). Le bord DROIT sort après l'aire
    // active (cyc ~376+) → registre 0 COURANT (bord droit[N] == active[N], déjà fidèle).
    if (bordered()) {
        const uint32_t bgLeft  = stColorToArgb(leftBorderPal0_);   // ligne précédente
        const uint32_t bgRight = stColorToArgb(palette[0]);        // courant
        uint32_t* row = frame_.data() + static_cast<std::size_t>(activeY_ + y) * curW_;
        for (int x = 0; x < activeX_ - lead; ++x) row[x] = bgLeft;
        for (int x = activeX_ + rasterWidth(); x < curW_; ++x) row[x] = bgRight;
        leftBorderPal0_ = palette[0];   // pour le bord gauche de la ligne suivante
    }

}

Shifter::Geometry Shifter::geometry() const {
    return nativeTiming() ? ttGeometry_ : geometryFor(frameMode_, frameSync_);
}

void Shifter::configureTtFrame() {
    const auto layout = neost::ttBitmapLayout(ttResolution_);
    ttWidth_ = neost::bitmapWidthPx(layout);
    ttDepth_ = layout.planes;
    ttPitch_ = layout.strideBytes;
    // [B] TTM195 Monitor Service Manual, §3 : 1792 points, 1004 lignes,
    // 960 lignes actives, 4 lignes de VSYNC, 36 de retour vertical.
    // [B] TT030/32 C301762-001 feuille 12 : CLK8 puis PLL DP8530 et
    // sérialiseur DP8516 à 16 voies (16 points par cycle, 112 cycles/ligne).
    // [B] Même schéma, feuille 2 : TTVIDEO (U204) sort lui-même DE, HSYNC et VSYNC, broches 7, 8 et 9.
    // [F] Origine HDE (12), phases DE/HSYNC et temps de propagation du Timer B : ni le manuel
    // matériel ni celui de maintenance ne les donnent. Tranché par un analyseur logique sur ces broches.
    if (ttResolution_ == 6) ttGeometry_ = {112, 1004, 960, 12, 92, 40};
    // [B] Fiche Atari PTC1426 : 31,46 kHz sur l'entrée couleur. [B] Schéma TT030/32
    // C301762-001 feuille 2 : oscillateur unique U203 de 32,215905 MHz, soit 8 053 976 Hz
    // sur la grille (Machine::resolveQuartz) ; 256 cycles par ligne donnent 31,46 kHz.
    // [F] Le total de 526 lignes (59,81 Hz) reste à relever : aucun document Atari lu ne le donne. Les modes ST à 200 lignes sont doublés sur le connecteur (FAQ TT,
    // The Paranoid), ici modélisés par une ligne logique sur deux. Les phases
    // et le total de lignes VGA demandent un relevé de TTVIDEO.
    else if (ttResolution_ <= 1) ttGeometry_ = {512, 263, 200, 28, 188, 34};
    else if (ttResolution_ == 2) ttGeometry_ = {256, 526, 400, 28, 188, 68};
    else ttGeometry_ = {256, 526, 480, 28, 188, 36};
}

void Shifter::beginTtFrame() {
    ttResolution_ = (bus_.ttVideoMode() >> 8) & 7u;
    configureTtFrame();
    ttFrameBase_ = videoBase & kTtVideoAddrMask;
    ttDrawLine_ = -1;
    ttDrawPixel_ = 0;
    const size_t span = size_t(ttGeometry_.displayLines) * ttPitch_;
    const bool mono = bus_.mfp && !bus_.mfp->colorMonitor();
    ttScreenReadable_ = ttWidth_ != 0 && (!bus_.mfp || mono == (ttResolution_ == 6)) &&
                        ttFrameBase_ <= bus_.ram.size() && span <= bus_.ram.size() - ttFrameBase_;
    ttRaster_.resize(size_t(ttWidth_) * ttGeometry_.displayLines);
    if (!ttScreenReadable_) std::fill(ttRaster_.begin(), ttRaster_.end(), 0xFF000000u);
}

void Shifter::renderTtLine(int y, int endPixel) {
    if (!ttScreenReadable_ || ttRaster_.empty() ||
        y < 0 || y >= ttGeometry_.displayLines || y < ttDrawLine_) return;
    const uint16_t mode = bus_.ttVideoMode();
    // [B] Bit 15 : « sample and hold mode », TT030 Hardware Reference Manual § V, p. PDF 24. Effet : TT030 TOS
    // Release Notes, 6 septembre 1991, p. 19 (EsetSmear), « repeat (smear) the last non-zero color encountered
    // whenever zero values are retrieved ». [F] Sans effet en 1280 × 960 : aucun des deux ne le dit.
    const bool hold = ttResolution_ != 6 && (mode & 0x8000);
    if (y == ttDrawLine_ && endPixel <= ttDrawPixel_) return;
    std::array<uint32_t, 256> colors;
    neost::ttBitmapPalette(bus_, ttResolution_, ttDepth_, colors.data());
    if (y != ttDrawLine_) {
        ttDrawLine_ = y;
        ttDrawPixel_ = 0;
        // [F] Réinitialisation au retour horizontal : les deux documents ci-dessus n'en parlent pas. Tranché par une
        // ligne qui commence par des index 0 sous une ligne finie en couleur, sur un vrai TT.
        ttHeldColor_ = colors[0];
    }

    const uint8_t* line = bus_.ram.data() + ttFrameBase_ + size_t(y) * ttPitch_;
    uint32_t* dst = ttRaster_.data() + size_t(y) * ttWidth_;
    // Curseur, couleur tenue et profondeur en variables locales : membres, ils étaient
    // relus après chaque écriture de `dst` (un uint32_t peut les désigner, l'optimiseur
    // doit le supposer). Mêmes pixels, mêmes valeurs finales de ttDrawPixel_ et
    // ttHeldColor_ (état sérialisé) : docs/PERFORMANCE.md § 7.
    int px = ttDrawPixel_;
    uint32_t held = ttHeldColor_;
    const int depth = ttDepth_;
    while (px < endPixel) {
        const uint8_t* src = line + (px / 16) * depth * 2 + ((px >> 3) & 1);
        uint64_t packed = 0;
        for (int p = 0; p < depth; ++p) packed |= kSpread[src[2 * p]] << p;
        uint8_t indices[8];
        std::memcpy(indices, &packed, sizeof(indices));
        const int end = std::min((px | 7) + 1, endPixel);
        if (hold) {
            for (; px < end; ++px) {
                const uint8_t index = indices[px & 7];
                if (index) held = colors[index];
                dst[px] = held;
            }
        } else {
            for (; px < end; ++px) dst[px] = colors[indices[px & 7]];
            held = colors[indices[(end - 1) & 7]];
        }
    }
    ttDrawPixel_ = px;
    ttHeldColor_ = held;
}

void Shifter::beforeTtPaletteChange() {
    if (!ttFrame_ || !beamClock_) return;
    int line, cycle;
    if (!beamPos(line, cycle) || cycle <= ttGeometry_.lineStartCycle) return;
    const int active = std::min(cycle, ttGeometry_.lineEndCycle) - ttGeometry_.lineStartCycle;
    renderTtLine(line - ttGeometry_.dispStartLine,
                 active * ttWidth_ / (ttGeometry_.lineEndCycle - ttGeometry_.lineStartCycle));
}

void Shifter::finishTtFrame() {
    if (ttRaster_.empty() && ttWidth_ != 0) return;
    nativeWidth_ = ttWidth_;
    nativeHeight_ = ttWidth_ == 0 ? 0 : ttGeometry_.displayLines;
    nativeActiveX_ = nativeActiveY_ = 0;
    nativeActiveW_ = nativeWidth_;
    nativeActiveH_ = nativeHeight_;
    nativeFrame_.swap(ttRaster_);
    ttRaster_.clear();
}

void Shifter::serializeTtVideo(StateArchive& ar) {
    if (bus_.machine != MachineType::Tt) return;
    ar(ttFrame_);
    ar(ttResolution_);
    ar(ttFrameBase_);
    ar(ttDrawLine_);
    ar(ttDrawPixel_);
    ar(ttHeldColor_);
    ar(ttScreenReadable_);
    ar(nativeWidth_);
    ar(nativeHeight_);
    ar.podVec(nativeFrame_);
    ar.podVec(ttRaster_);
    if (!ar.loading()) return;

    ar.check(ttResolution_ <= 7 && (ttFrameBase_ & ~kTtVideoAddrMask) == 0,
             "TT video mode or frame base out of range");
    if (!ar.ok()) return;
    configureTtFrame();
    const size_t activePixels = size_t(ttWidth_) * ttGeometry_.displayLines;
    ar.check(ttDrawLine_ >= -1 && ttDrawLine_ < ttGeometry_.displayLines &&
             ttDrawPixel_ >= 0 && ttDrawPixel_ <= ttWidth_ &&
             (ttRaster_.empty() || ttRaster_.size() == activePixels),
             "TT raster cursor or buffer out of range");
    ar.check(nativeWidth_ >= 0 && nativeWidth_ <= 1280 && nativeHeight_ >= 0 &&
             nativeHeight_ <= 960 && nativeFrame_.size() == size_t(nativeWidth_) * nativeHeight_,
             "TT display buffer geometry out of range");
    if (ttScreenReadable_)
        ar.check(ttWidth_ > 0 && ttFrameBase_ <= bus_.ram.size() &&
                 size_t(ttPitch_) * ttGeometry_.displayLines <= bus_.ram.size() - ttFrameBase_,
                 "TT scanout lies outside ST-RAM");
}

// Hauteur à l'écran d'une ligne de l'image du VIDEL (cf. Shifter.hpp). Trois facteurs :
//  · lignes doublées (VMD bit 0) : chaque ligne de données est balayée deux fois ;
//  · moniteur 15 kHz (RGB, TV) : une ligne y couvre la hauteur de deux lignes d'un VGA à
//    31 kHz, comme les 200 lignes de la basse résolution ST couvrent l'écran ;
//  · entrelacé (VMD bit 1) : l'image présentée porte les deux trames, chacune de ses lignes
//    ne couvre qu'une demi-ligne de balayage.
// [B] Spécification Falcon 1992 § 4.4.2 (registres verticaux en demi-lignes) ; [D] Hatari
//     VIDEL_getScreenHeight @ a03cd7c3 et [C] EmuTOS get_videl_height : hauteur divisée par
//     2 hors entrelacé puis par 2 en lignes doublées — les mêmes sources que Videl::layout.
//     Le facteur 15 kHz reprend la règle des 200 lignes du ST (cf. displayScale). [B] Les deux
//     familles : VTG Cook Book rév. A2 (Atari, 12-12-91, préliminaire), exemples 1 et 3 : ligne de 64 µs
//     (15,6 kHz) en couleur, 800 points à 25 MHz (31,3 kHz) en VGA. [F] Le seuil de 22 kHz est choisi ici,
//     entre elles ; seul un mode programmé entre les deux en dépend.
// Sonolumineszenz (Avena) : 384 × 100 doublé sur RGB, soit 200 lignes de balayage ;
// l'image sortait aplatie de moitié (bandeau) tant que l'affichage ignorait le doublement.
namespace {
struct VidelPixelUnits { uint8_t x, y; };

VidelPixelUnits pixelUnits(const Videl& v) {
    const Videl::Layout& L = v.frameLayout();
    const Videl::Timing& t = v.frameTiming();
    if (!L.valid || !t.valid || t.lineHz <= 0) return {0, 0};
    const bool rgbRate = t.lineHz < 22000.0;
    int y = std::max(1, L.dbl) * (rgbRate ? 2 : 1);
    if (L.interlace) y = std::max(1, y / 2);
    // Largeur : le diviseur du pixel est verrouillé par le VIDEL (VMD $FF82C2).
    // Les modes TOS 640 colonnes utilisent deux horloges en RGB, une en VGA.
    // À 15 kHz, le diviseur 1 donne donc un demi-point, représenté en doublant y.
    const int cpp = v.framePixelCycles();
    if (rgbRate && cpp == 1) y *= 2;
    const int x = rgbRate ? std::max(1, cpp / 2) : cpp;
    return {uint8_t(x), uint8_t(y)};
}
}  // namespace

bool Shifter::videlFrameShown() {
    Videl& v = bus_.videl();
    if (!videlFrame_) return nativeFrame_.empty() && nativeWidth_ == 0 && nativeHeight_ == 0;
    if (!v.hasPicture()) {
        constexpr int w = 640, h = 480;      // cf. blankVidelFrame
        return nativeWidth_ == w && nativeHeight_ == h && nativeActiveX_ == 0 && nativeActiveY_ == 0
            && nativeActiveW_ == w && nativeActiveH_ == h && nativeFrame_.size() == size_t(w) * h
            && std::all_of(nativeFrame_.begin(), nativeFrame_.end(),
                           [](uint32_t c) { return c == 0xFF000000u; });
    }
    const Videl::Layout& L = v.frameLayout();
    const auto units = pixelUnits(v);
    int left = L.left, right = L.left + L.xsize;
    if (videlCadence_) v.pictureHorizontalSpan(left, right);
    return nativeVidelColumnUnits_ == units.x && nativeVidelRowUnits_ == units.y
        && nativeVidelLeft_ == left && nativeVidelRight_ == right
        && nativeWidth_ == v.pictureWidth() && nativeHeight_ == v.pictureHeight()
        && nativeActiveX_ == L.left && nativeActiveY_ == L.top && nativeActiveW_ == L.xsize
        && nativeActiveH_ == L.ysize && nativeFrame_ == v.picture();
}

// Machine recharge d'abord le VIDEL. Si son image diffère de la dernière
// trame affichée (débogueur en pleine trame), l'état contient aussi la géométrie,
// le tampon présenté et, depuis la v93, son aspect.
void Shifter::serializeVidelFrame(StateArchive& ar, bool hasPixelUnits) {
    if (bus_.machine != MachineType::Falcon) return;
    ar(videlFrame_); ar(videlCadence_); ar(videlHz_);
    Geometry& g = ttGeometry_;
    ar(g.cyclesPerLine); ar(g.linesPerFrame); ar(g.displayLines);
    ar(g.lineStartCycle); ar(g.lineEndCycle); ar(g.dispStartLine);
    bool own = ar.loading() ? false : !videlFrameShown();   // image affichée propre
    ar(own);
    if (own) {
        ar(nativeWidth_); ar(nativeHeight_);
        ar(nativeActiveX_); ar(nativeActiveY_); ar(nativeActiveW_); ar(nativeActiveH_);
        if (hasPixelUnits) {
            ar(nativeVidelColumnUnits_);
            ar(nativeVidelRowUnits_);
            ar(nativeVidelLeft_); ar(nativeVidelRight_);
            const auto x = nativeVidelColumnUnits_, y = nativeVidelRowUnits_;
            ar.check((x == 0 && y == 0) ||
                     ((x == 1 || x == 2 || x == 4) && (y == 1 || y == 2 || y == 4 || y == 8)),
                     "VIDEL pixel units out of range");
            ar.check(nativeVidelLeft_ >= 0 && nativeVidelLeft_ <= nativeActiveX_ &&
                     int64_t(nativeActiveX_) + nativeActiveW_ <= nativeVidelRight_ &&
                     nativeVidelRight_ <= nativeWidth_, "VIDEL content bounds out of range");
        } else if (ar.loading()) {
            // Anciens états : le mode du VIDEL courant est la seule référence disponible.
            const auto units = videlFrame_ ? pixelUnits(bus_.videl()) : VidelPixelUnits{0, 0};
            nativeVidelColumnUnits_ = units.x;
            nativeVidelRowUnits_ = units.y;
            nativeVidelLeft_ = nativeActiveX_;
            nativeVidelRight_ = int(std::clamp<int64_t>(int64_t(nativeActiveX_) + nativeActiveW_,
                                                       0, kFalconMaxWidth));
        }
        ar.podVec(nativeFrame_);
    }
    if (!ar.loading()) return;
    // Bornes des boucles de rendu (Machine::finalizeFrame_ jusqu'à displayLines) et des
    // divisions du compteur vidéo. Fréquence : un mode que Videl::timing déclare valide
    // (ligne ≥ 32 cycles, trame ≥ 32 lignes) va jusqu'à ~7,8 kHz ; 1 000 refusait ces modes. Avant la première trame (machine à peine construite),
    // la géométrie est encore nulle.
    ar.check(!videlFrame_ || (g.cyclesPerLine > 0 && g.cyclesPerLine <= 4096 && g.linesPerFrame > 0
                              && g.linesPerFrame <= 4096 && g.displayLines >= 0 && g.displayLines <= 4096
                              && g.dispStartLine >= 0 && g.dispStartLine <= 4096 && g.lineStartCycle >= 0
                              && g.lineEndCycle > g.lineStartCycle && g.lineEndCycle <= 8192
                              && videlHz_ > 0 && videlHz_ <= 20000),
             "VIDEL frame geometry out of range");
    // Avant la première trame du VIDEL (état pris dès la sortie du reset), l'image affichée
    // est encore vide : largeur et hauteur nulles, tampon vide. C'est un état légitime.
    if (own)
        ar.check(nativeWidth_ >= 0 && nativeHeight_ >= 0 && nativeWidth_ <= kFalconMaxWidth
                     && nativeHeight_ <= kFalconMaxHeight
                     && nativeFrame_.size() == size_t(nativeWidth_) * size_t(nativeHeight_)
                     && nativeActiveX_ >= 0 && nativeActiveY_ >= 0 && nativeActiveW_ >= 0
                     && nativeActiveH_ >= 0 && int64_t(nativeActiveX_) + nativeActiveW_ <= nativeWidth_
                     && int64_t(nativeActiveY_) + nativeActiveH_ <= nativeHeight_,
                 "VIDEL displayed picture out of range");
    if (!ar.ok()) return;
    ttFrame_ = false;
    if (own) return;
    if (!videlFrame_) {
        nativeFrame_.clear();
        nativeWidth_ = nativeHeight_ = 0;
        nativeVidelColumnUnits_ = nativeVidelRowUnits_ = 0;
        nativeVidelLeft_ = nativeVidelRight_ = 0;
        return;
    }
    presentVidelFrame(false);
}

// --- Falcon : trame du VIDEL (lot A) -----------------------------------------------
// La cadence (cycles par ligne, lignes par trame, fenêtre d'affichage, Display Enable du
// Timer B) vient des registres du VIDEL, verrouillés au début de trame : cf.
// Videl::timing pour les sources et les [F]. Chaque ligne affichée est rendue à la fin de
// son DE par Machine::onRender, avec la palette du moment (rasters par Timer B).
// Repli, choix de NeoST, tant que les registres ne décrivent pas une trame plausible (mise sous
// tension, programmation en cours) ou avec NEOST_VIDEL_CADENCE=0 (A/B) : trame ST tirée
// de $FF8260/$FF820A, comme avant le lot A, et image rendue d'un bloc en fin de trame.
void Shifter::beginVidelFrame() {
    Videl& v = bus_.videl();
    v.beginFrame(neost::pacing::busHzExact());
    const Videl::Timing& t = v.frameTiming();
    static const bool cadence = [] {
        const char* s = neost::env::get("NEOST_VIDEL_CADENCE");
        return !s || std::atoi(s) != 0;
    }();
    videlCadence_ = cadence && t.valid;
    if (videlCadence_) {
        ttGeometry_ = {t.cyclesPerLine, t.linesPerFrame, t.displayLines,
                       t.lineStartCycle, t.lineEndCycle, t.dispStartLine};
        videlHz_ = int(std::lround(t.fieldHz));
        return;
    }
    const unsigned st = v.read8(0xFF8260) & 3;
    const Mode m = st == 2 ? Mode::High : st == 1 ? Mode::Medium : Mode::Low;
    const uint8_t sy = v.read8(0xFF820A);
    ttGeometry_ = geometryFor(m, sy);
    videlHz_ = m == Mode::High ? 71 : (sy & 2) ? 50 : 60;
}

// Couche du VIDEL invalide (LWD = 0, largeur nulle) avec une cadence valide : aucune
// donnée lue. L'image ST du Shifter, jamais rendue sur Falcon, ne doit pas réapparaître
// (relecture du 2026-12-04). [F] Écran noir de 640 × 480. ⚠ [B] La spécification Falcon du 26 août 1992
// (§ 4.1, antérieure au VIDEL livré) donne à la bordure une entrée de la palette : sans donnée lue, l'écran
// prendrait cette couleur (déduit). Tranché par une capture avec LWD = 0. Taille fixe, pour qu'une reprise d'état (l'image n'est
// pas dans l'état) rende la même chose que l'exécution continue.
void Shifter::blankVidelFrame() {
    constexpr int w = 640, h = 480;
    nativeFrame_.assign(std::size_t(w) * std::size_t(h), 0xFF000000u);
    nativeWidth_ = w;
    nativeHeight_ = h;
    nativeActiveX_ = nativeActiveY_ = 0;
    nativeActiveW_ = w;
    nativeActiveH_ = h;
    nativeVidelColumnUnits_ = nativeVidelRowUnits_ = 0;
    nativeVidelLeft_ = 0;
    nativeVidelRight_ = w;
}

void Shifter::finishVidelFrame() {
    Videl& v = bus_.videl();
    if (!videlCadence_) v.renderAll(bus_.ram.data(), bus_.ram.size());
    v.finishFrame();
    presentVidelFrame(true);
}

void Shifter::presentVidelFrame(bool retainField) {
    const Videl& v = bus_.videl();
    if (!v.hasPicture()) { blankVidelFrame(); return; }
    const Videl::Layout& L = v.frameLayout();
    int left = L.left, right = L.left + L.xsize;
    if (videlCadence_) v.pictureHorizontalSpan(left, right);
    // L'autre champ reste dans le tampon quand le mode entrelacé se poursuit.
    if (retainField && videlCadence_ && L.interlace && nativeWidth_ == L.width && nativeHeight_ == L.height &&
        nativeActiveX_ == L.left && nativeActiveY_ == L.top && nativeActiveW_ == L.xsize &&
        nativeActiveH_ == L.ysize) {
        left = std::min(left, nativeVidelLeft_);
        right = std::max(right, nativeVidelRight_);
    }
    nativeFrame_ = v.picture();
    nativeWidth_ = v.pictureWidth();
    nativeHeight_ = v.pictureHeight();
    nativeActiveX_ = L.left;
    nativeActiveY_ = L.top;
    nativeActiveW_ = L.xsize;
    nativeActiveH_ = L.ysize;
    const auto units = pixelUnits(v);
    nativeVidelColumnUnits_ = units.x;
    nativeVidelRowUnits_ = units.y;
    nativeVidelLeft_ = left;
    nativeVidelRight_ = right;
}

static int diagnosticCapturePan() {
    static const int capturePan = [] {
        const char* value = neost::env::get("NEOST_RENDER_PAN");
        if (!value) return neost::env::get("NEOST_RENDER_LEFT8") ? 8 : 0;
        if (std::strcmp(value, "left") == 0) return 8;
        return std::strcmp(value, "right") == 0 ? -8 : 0;
    }();
    return capturePan;
}

// Fin de trame : re-rendu spec512 (palette intra-ligne) si détecté. Port du
// modèle Hatari spec512.c — au lieu de mémoriser une palette par ligne (figée à
// DE_END), on rejoue les écritures palette datées et on met à jour une palette
// « roulante » au CYCLE où chaque pixel est balayé. Le 68000 ne peut écrire la
// palette qu'une fois tous les 4 cycles (bus 16 bits), donc au plus ~1 changement
// tous les 4 pixels en basse résolution → jusqu'à 512 couleurs à l'écran.
void Shifter::finishFrame() {
    if (ttFrame_) { finishTtFrame(); return; }
    if (videlFrame_) { finishVidelFrame(); return; }
    nativeFrame_.clear();
    // Commit de la DERNIÈRE ligne active : le commit paresseux de renderLine(y) ne
    // pousse dans endVideoLine que les lignes < y — la ligne curAH_−1 n'était donc
    // JAMAIS committée (pas de capture lineSnap_ pour elle → l'artefact « sprite en
    // course avec le faisceau » pouvait réapparaître sur cette unique ligne). On la
    // committe ici, AVANT le replay/rendu glue. Pas de double-commit (vc_.lineY fait
    // foi) ni de décalage des autres lignes : les lectures $FF8205/07/09 en bordure
    // basse extrapolaient déjà exactement ce stride (mêmes valeurs qu'avant).
    while (vc_.lineY < curAH_) endVideoLine();

    // Mono : ni spec512 ni bordures. [B] Atari ST Engineering Hardware Specification, 7 janv. 1986, § 3.2, p. PDF 10 :
    // « In monochrome mode the border color is always black » ; l'édition du 24 janv. 1985 (p. PDF 9) la faisait suivre le bit 0
    // de la couleur 0, l'édition suivante l'a corrigée.
    if (frameMode_ == Mode::High) {
        // Haute résolution sur MONITEUR COULEUR (Transbeauce 2 le fait pendant ses
        // chargements, ~4,5 s). Le GLUE tient sa propre copie de la résolution et produit
        // les synchros du mode mono quel que soit le moniteur ([B] ST-4081 feuille 10 :
        // latches MDE0/MDE1 PA033/PA024 ; [D] Hatari video.c:5310 @ f0736b24, « resolution
        // register is stored in both the GLUE and the SHIFTER ») : la trame tourne donc
        // bien à 71 Hz, et le compteur vidéo comme les lignes rendues plus haut restent
        // ceux du mode mono. Mais l'image mono sort sur la broche MONO, que le moniteur
        // couleur ne lit pas, et ses synchros sont hors de sa plage : il n'a
        // pas d'image exploitable. [B] MONO est une broche à part (schéma 520ST/260ST C070231,
        // feuille 2, U31 br. 30) ; [B] 35,7 kHz : SM124 Service Manual, châssis MT-9, p. PDF 3. On présente donc une trame NOIRE, à la géométrie mono
        // pour que le cadre ne change pas de forme.
        // [F] Ce que portent les broches RGB du Shifter en mode mono, et ce que montre un
        // vrai SC1224 qui décroche (noir, image qui roule ?), reste inconnu : le schéma montre
        // les broches, pas leur contenu. Tranché par : la logique de sortie interne du Shifter,
        // ou une capture sur un moniteur couleur.
        // ≠ Hatari (grade D) : il rend ces lignes en BASSE résolution avec la palette, un
        // repli qu'il commente lui-même comme incertain (video.c:3734 @ f0736b24) ; sur
        // Transbeauce 2 cela donne une image presque noire.
        if (bus_.mfp && bus_.mfp->colorMonitor()) {
            NEOST_F("shifter.mono_on_colour");
            std::fill(frame_.begin(), frame_.end(), 0xFF000000u);
        }
        return;
    }

    // Rejoue la machine Glue sur les écritures freq/res datées → état d'affichage
    // par scanline + bordures haut/bas (détection de retrait). Bon marché si aucun
    // switch (cas normal → glue_.bordersTrick reste faux).
    glue_.replayGlue();

    // Un état antérieur peut reprendre en cours de trame avec le tampon de
    // 276 lignes. Le rejeu complet restaure les neuf lignes de fond datées.
    const bool reframe = supportsPalTop() && activeY_ == kBorderTopLines;
    if (reframe) resizeFor(frameMode_);

    // DEBUG (NEOST_PAL_TRACE) : dump PAR TRAME des écritures palette (ligne, cyc,
    // idx, couleur, PC), même hors spec512 — diagnostic des rasters « normaux »
    // (raster bars, splits Timer B/HBL). Le fichier est réécrit à chaque trame →
    // il contient la DERNIÈRE trame rendue. Format aligné sur NEOST_SPEC512_TRACE.
    static const char* palTrace = neost::env::get("NEOST_PAL_TRACE");
    // NEOST_PAL_TRACE_ALL=1 : mode CUMULATIF (append + en-tête « frame N ») pour
    // diff multi-trames contre l'oracle Hatari (--trace video_color, continu).
    static const bool palTraceAll = neost::env::get("NEOST_PAL_TRACE_ALL") != nullptr;
    static long palTraceFrame = -1;
    ++palTraceFrame;
    if (palTrace && (palTraceAll || !colorWrites_.empty())) {
        auto ws = colorWrites_;                    // copie : ne pas perturber spec512
        std::stable_sort(ws.begin(), ws.end(),
                         [](const ColorWrite& a, const ColorWrite& b) {
                             return a.frameCycle < b.frameCycle;
                         });
        // 1re ouverture du run en "w" : TRONQUE un fichier survivant d'un run
        // précédent (sinon les en-têtes « frame 0.. » de plusieurs sessions se
        // concaténaient et le diff multi-trames se synchronisait sur le run périmé).
        static bool palTraceFresh = true;
        if (FILE* tf = neost::u8::fopen(palTrace, (palTraceAll && !palTraceFresh) ? "a" : "w")) {
            palTraceFresh = false;
            if (palTraceAll) std::fprintf(tf, "frame %ld\n", palTraceFrame);
            const Geometry gg = geometry();
            for (const auto& w : ws)
                std::fprintf(tf, "line %d cyc=%d idx=%d col=%03x pc=%06x\n",
                             static_cast<int>(w.frameCycle / gg.cyclesPerLine),
                             static_cast<int>(w.frameCycle % gg.cyclesPerLine),
                             w.index, w.colour & 0xFFF, w.pc);
            std::fclose(tf);
        }
    }

    // Rendu fenêtré (palette roulante) si retrait de bordure détecté OU si la
    // palette a été écrite dans la trame (spec512Active_, seuil Hatari = 1) : il
    // gère TOUT — bordures ouvertes, bordures ROULANTES (registre 0 au cycle du
    // faisceau, flancs gauche/droit ET lignes haut/bas compris), raster par ligne,
    // spec512 intra-ligne. C'est le pendant de la conversion écran UNIQUE d'Hatari
    // (spec512.c + video.c) : une écriture palette mid-ligne bascule la couleur au
    // pixel exact, même dans la bordure — l'ancien chemin « actif seul » laissait
    // les bordures au latch par-ligne de renderLine (banc poll : bascules à
    // x=45..47 dans la bordure gauche et pal[0] roulant haut/bas manquants).
    // Sans écriture palette, masque ni retrait : rendu ligne-à-ligne conservé.
    // Deux checks OFF manqués peuvent garder VBlank actif jusqu'à l'aire normale,
    // sans retrait de bordure ni écriture palette : le replay doit aussi l'effacer.
    // NO_DE/BLANK/STOP_MIDDLE peuvent masquer une ligne SANS élargir de bordure.
    // Le rendu live nominal ne connaît pas ces masques ; rejouer même si aucune
    // palette n'a été écrite. Garder glue_.bordersTrick pour les véritables extensions
    // de fenêtre : le cadrage adaptatif s'appuie sur ce signal.
    const bool maskedLine = std::any_of(glue_.lines.begin(), glue_.lines.end(),
        [](const GlueLine& line) {
            return (line.borderMask & (glue::NO_DE | glue::BLANK | glue::STOP_MIDDLE)) != 0;
        });
    const Geometry vg = geometry();
    // Scroll hard « Shifter arrêté » (shifterStopLine_) ou ligne committée Shifter
    // arrêté (bit 7 de lineScrollSnap_) : seul le rendu fenêtré sait décaler/masquer
    // une ligne individuellement.
    const bool stoppedLine = std::any_of(lineScrollSnap_.begin(), lineScrollSnap_.end(),
        [](uint8_t m) { return (m & 0x80) != 0; });
    // Une bascule de résolution peut changer les pixels sans toucher au DE.
    // Le rendu ligne par ligne ne rejoue pas ces écritures en pleine ligne.
    const bool resolutionReplay = frameMode_ == Mode::Low && vg.cyclesPerLine == 512
        && std::any_of(glue_.syncWrites.begin(), glue_.syncWrites.end(), [this](const auto& w) {
            return w.isRes && (w.val & 3) != (frameStartRes_ & 3);
        }) && pixelModelFrame();
    if ((bordered() && diagnosticCapturePan()) || reframe || glue_.bordersTrick || spec512Active_ || maskedLine || shifterStopLine_ >= 0 || stoppedLine
        || !glue_.phaseEvents.empty() || !scrollWrites_.empty() || counterSplit_ || resolutionReplay
        || glue_.vblankAtLine(vg.dispStartLine + vg.displayLines - 1))
        renderGlueFrame();
    else if (bordered() && frameMode_ != Mode::High)
        // Écran sans astuce : le fond de trame a peint la couleur 0 partout, lignes de VBLANK
        // comprises. Le fer y sort du noir ([B] schémas cités dans renderGlueFrame).
        for (int y = 0; y < curH_; ++y) {
            if (y >= activeY_ && y < activeY_ + curAH_) continue;
            if (!glue_.vblankAtLine(vg.dispStartLine - activeY_ + y)) continue;
            const auto row = frame_.begin() + std::ptrdiff_t(y) * curW_;
            std::fill(row, row + curW_, 0xFF000000u);
        }

    // [A] rapporté : Steven Seagal, STE et moniteur CRT, bit 0 de $FF820A mis à 1 : « instant black display » (Atari-Forum
    // p291746). La synchro vient alors de l'extérieur et rien ne la fournit ici. Bit tenu toute la trame seulement.
    // [F] Une bascule plus courte, et le ST : sans effet, faute de relevé. Tranché par : le même essai sur ces deux cas.
    if (machineIsSte(bus_.machine) && (frameSync_ & sync & 1)) std::fill(frame_.begin(), frame_.end(), 0xFF000000u);

    // Snapshot Glue stable pour le zoom kiosk : capturé ICI, après glue_.replayGlue() /
    // renderGlueFrame(), AVANT que beginFrame_() du cycle suivant ne remette à zéro
    // glue_.startHBL/glue_.endHBL. Le rendu GL lit snapLiveTop()/snapLiveHeight().
    glue_.snapStart      = glue_.vdeOn;
    glue_.snapEnd        = glue_.vdeOff;
    glue_.snapVOverscan  = glue_.vOverscan;
    glue_.snapBlankLines = glue_.blankLines;
    glue_.snapBordersTrick   = glue_.bordersTrick;
    glue_.snapSideTrick      = glue_.sideTrick;
    glue_.snapSideTrickLines = glue_.sideTrickLines;
}

// Rejoue HORS-LIGNE les wait states d'alignement bus du shifter (port fidèle de
// Hatari M68000_SyncCpuBus, [D] video.c:5415 @ f0736b24). Les registres couleur ($FF824x) ne
// s'accèdent que sur une frontière de 4 cycles : une écriture mot qui arrive à un
// cycle non multiple de 4 fait patienter le CPU jusqu'à la frontière, soit
// (4 - cyc%4) cycles de gel. Le CPU étant gelé, CE wait DÉCALE D'AUTANT toutes les
// écritures suivantes → on accumule le décalage et on le propage. Moira (68000 pur)
// ne modélise pas ces wait states ; la boucle spec512 (24 move.l (a3)+,(ax)+ + dbra
// = 510 cyc/ligne sous Moira) dérive alors de -2 cyc/ligne au lieu de +4 sur vrai HW.
// En recalant chaque écriture sur sa frontière de 4 cycles ON RECONSTRUIT le timing
// matériel, sans toucher la timeline live (zéro régression). colorWrites_ est déjà
// trié par cycle d'exécution (croissant) en entrée.
void Shifter::applyShifterBusAlignment() {
    int64_t accumWait = 0;                 // total des wait states injectés jusqu'ici
    for (auto& w : colorWrites_) {
        const int64_t arrival = static_cast<int64_t>(w.frameCycle) + accumWait;
        // Même convention que syncCpuBus : Hatari aligne la FIN de l'accès (= cycle
        // enregistré + 2, le cycle live NeoST datant le point-MILIEU de l'accès Moira).
        // syncCpuBus (LIVE) ayant déjà aligné, ceci reste un no-op de garde.
        const int64_t wait = (4 - ((arrival + 2) & 3)) & 3;   // 0..3 jusqu'à la frontière de 4
        accumWait += wait;
        w.frameCycle = static_cast<int32_t>(arrival + wait);
    }
}

bool Shifter::paletteChangedInDisplay() const {
    if (hasNativeFrame() || colorWrites_.empty()) return false;
    const Geometry g = geometry();
    // Cycles de trame (0 = VBL, cf. setLiveFrameClock) du début de la première ligne
    // affichée à la fin de la dernière.
    const int64_t from = int64_t(g.dispStartLine) * g.cyclesPerLine + g.lineStartCycle;
    const int64_t to = int64_t(g.dispStartLine + g.displayLines - 1) * g.cyclesPerLine + g.lineEndCycle;
    std::array<uint16_t, 16> pal = frameStartPalette_;
    for (const ColorWrite& w : colorWrites_) {
        uint16_t& cur = pal[w.index & 15];
        if (w.frameCycle >= from && w.frameCycle < to && cur != w.colour) return true;
        cur = w.colour;
    }
    return false;
}

bool Shifter::paletteChangedMidLine() const {
    if (hasNativeFrame() || colorWrites_.empty()) return false;
    const Geometry g = geometry();
    if (g.cyclesPerLine <= 0) return false;
    std::array<uint16_t, 16> pal = frameStartPalette_;
    for (const ColorWrite& w : colorWrites_) {
        uint16_t& cur = pal[w.index & 15];
        const int64_t line = int64_t(w.frameCycle) / g.cyclesPerLine;
        const int64_t inLine = int64_t(w.frameCycle) - line * g.cyclesPerLine;
        if (cur != w.colour && line >= g.dispStartLine && line < int64_t(g.dispStartLine) + g.displayLines
            && inLine > g.lineStartCycle && inLine < g.lineEndCycle)
            return true;
        cur = w.colour;
    }
    return false;
}

// Enregistre l'écriture palette du registre `index` (valeur déjà posée dans
// palette[index]) avec son cycle live dans la trame, pour le re-rendu spec512.
void Shifter::recordColorWrite(int index) {
    if (!liveFrameClock_) return;
    // Même repère pour les deux maîtres du bus : le MILIEU de l'accès de 4 cycles. Le CPU
    // écrit au milieu de son accès Moira (fc ≡ 2 mod 4 après syncCpuBus) ; le blitter, lui,
    // écrit AVANT de facturer ses 4 cycles (Blitter::writeWord → billCycles), donc au DÉBUT
    // de son accès (fc ≡ 0). Sans ce +2, applyShifterBusAlignment lit chaque alternance
    // blitter/CPU comme une attente de bus de 2 cycles et la propage au reste de la trame :
    // +4 cycles par tranche, bandes et barres décalées.
    // [A] Cyprian, tests BLiTTER sur un STE réel (exxosforum t=79, BLIT_TST.zip sha256
    //     d3f631d0…, photo BLiT_H6a4f.jpg) : centres des barres rouges à −184,4/+72,1 px ST
    //     du centre de la rangée de chiffres ; NeoST −185,8/+71,0, et −125,6/+131,2 sans ce +2
    //     (tools/run_cyprian_blitter.py --photos ; docs/CASE_STUDIES.md).
    // [D] Hatari cycles.c:173,182 @ 36a8acf0 : même convention de fin d'accès pour le
    //     blitter et le CPU.
    // Un accès du blitter commencé hors de la grille de 4 cycles du bus (départ HOG juste après
    // un MULU de 62 cycles : début ≡ 2) se date au milieu du créneau suivant, SANS rien
    // propager : l'horloge live du CPU est déjà juste (le CPU réaligne lui-même ses accès en
    // reprenant le bus), seul le blitter, maître à part, n'attend pas le créneau dans NeoST.
    // Le compter comme une attente du CPU dans applyShifterBusAlignment décalait de 4 px tout
    // le reste de la trame.
    // [A] Cyprian, BLT_STE2 sur un STE réel (BLIT_TST.zip sha256 d3f631d0…, photo
    //     BLT_STE2_HW.JPG sha256 271fa274…) : les rangées 6 à 15, lancées par ASL.W/ADD.W
    //     après la rangée 5 lancée après un MULU, sont décalées de 7,9 px ST (15,4 px photo à
    //     1,96 px photo par px ST) sur les rangées 1 à 5 ; NeoST en donnait 12 avec la
    //     propagation, 8 sans (Hatari 36a8acf0 : 8). → docs/CASE_STUDIES.md.
    int64_t fc = liveFrameClock_();
    if (fc < 0) return;                              // hors trame courante
    if (bus_.blitterMasterAccess) fc = ((fc + 3) & ~int64_t(3)) + 2;   // milieu du créneau
    // DEBUG (NEOST_COL_DIAG) : datation des écritures palette — à confronter aux
    // « write col ... line_cyc_w » de l'oracle (--trace video_color). Chantier
    // Closure : l'effet plein écran est un raster de palette beam-racé, toute
    // erreur de datation par opcode se voit (hachis par segments).
    static const bool colDiag = neost::env::get("NEOST_COL_DIAG") != nullptr;
    if (colDiag) {
        const int cpl = geometry().cyclesPerLine;
        const int64_t into = bus_.cpu ? bus_.cpu->cyclesIntoInstr() : -1;
        neost::log::err("[COL] base=%06x line=%lld cyc=%lld into=%lld idx=%d col=%03x pc=%06x\n",
            vc_.frameBase & 0xFFFFFF,
            static_cast<long long>(fc / cpl), static_cast<long long>(fc % cpl),
            static_cast<long long>(into), index, palette[index] & 0xFFF,
            bus_.cpu ? bus_.cpu->pc() : 0);
    }

    // Une écriture MOT ($FF824x) passe par le bus en DEUX write8 (gros-boutiste,
    // même cycle) : le 1ᵉʳ pose l'octet haut (valeur transitoire haut-neuf/bas-vieux),
    // le 2ᵉ l'octet bas (valeur finale). Sur le vrai 68000 c'est UN seul accès mot.
    // On fusionne donc les deux : si la dernière écriture vise le MÊME registre au
    // MÊME cycle, on met simplement à jour sa couleur (valeur finale) — un seul
    // ColorWrite par mot, comme Hatari (CyclePalettes[] = 1 entrée/écriture mot).
    if (!colorWrites_.empty()) {
        ColorWrite& last = colorWrites_.back();
        if (last.frameCycle == static_cast<int32_t>(fc) &&
            last.index == static_cast<uint8_t>(index)) {
            last.colour = palette[index];
            return;
        }
    }
    const uint32_t wpc = bus_.cpu ? bus_.cpu->pc() : 0;
    colorWrites_.push_back({ static_cast<int32_t>(fc), palette[index],
                             static_cast<uint8_t>(index), wpc });
    if (++paletteAccesses_ >= kSpec512Threshold) spec512Active_ = true;
}

// Wait state de bus 4 cycles (port LIVE de Hatari M68000_SyncCpuBus, cf. .hpp). Hatari
// aligne la FIN de l'accès (Cycles_GetClockCounterOn{Read,Write}Access = currcycle+4)
// sur la frontière de 4. Le cycle live NeoST date le point-MILIEU de l'accès Moira →
// fin d'accès = fc + 2 ; on aligne CETTE fin (cohérent avec chipWait8 qui aligne le
// début d'accès, et avec les offsets de datation write +2 / read −6).
void Shifter::syncCpuBus() {
    if (!liveFrameClock_ || !bus_.cpu) return;
    // Le blitter est maître du bus : ses accès coûtent ses 4 cycles (Blitter::billCycles), pas
    // l'attente d'un cycle CPU. [D] Hatari Blitter_WriteWord @ f0736b24, STMemory_DMA_WriteWord
    // sans état d'attente. Exhibiteur : DHS Sea of Colour, blitter vers la palette à chaque
    // ligne, 688 cycles de retard sur 192 lignes et bordure basse manquée.
    if (bus_.blitterMasterAccess) return;
    const int64_t fc = liveFrameClock_();
    if (fc < 0) return;                                  // hors trame courante
    const int wait = static_cast<int>((4 - ((fc + 2) & 3)) & 3);   // fin d'accès → frontière
    if (wait) bus_.cpu->addBusWaitCycles(wait);
}

// Datation des ÉCRITURES freq/res — VALEUR FIDÈLE THÉORIQUE **+2** (2026-07-03)
// = fin d'accès Moira (fc+2, ≙ WinUAE currcycle+4, callback au point-MILIEU),
// SANS décalage d'origine (doc convergence §8, cible #2). L'« origine −8 »
// mesurée le 2026-07-02 (write −6 / read −14) était un ARTEFACT co-calibré :
// la mesure croisée à l'oracle (menu Cuddly, ancre VBL f02e + chemin CPU
// identique) montre que l'origine d'horloge trame NeoST = Hatari, et que les
// DEUX datations devaient revenir ENSEMBLE (+8 chacune) aux valeurs fidèles
// de la table §8 (read −6, write +2). Historique : le +16 initial puis le −6
// étaient des rustines calibrées autour de biais CPU corrigés depuis (IACK
// sur-compté, alignement bus, double comptage STOP). Validé ENSEMBLE :
// Cuddly menu 250/250 verrouillées, EL loader + top-trick 40/40, LX titre
// propre, SHO byte-identique, étalons 19/19 + TOUS OK.
// NEOST_SYNC_OFF ajuste pour l'A/B (−8 → ancien −6).

// Décode `nPix` index planaires à partir de l'adresse vidéo `base` (rendu fenêtré
// des bordures : largeur explicite, base fournie). Applique le SCROLL FIN STE avec
// le même modèle matériel que decodeLineIndices (port Video_CopyScreenLineColor) :
//  • PREFETCH ($FF8265) : 1 groupe de 16 px lu EN PLUS, la ligne est décalée à
//    gauche de `scroll` px (l'appelant consomme idx[s + scroll]) ;
//  • SANS prefetch ($FF8264) : aucun octet en plus, l'affichage démarre 16 px plus
//    tard (bord gauche couleur 0) — données décodées à partir de idx[16] puis
//    idx[0..16+scroll) mis à 0.
// scroll = 0 (ST/STF) → décodage historique strictement inchangé. Renvoie le
// décalage scroll. `idx` doit tenir nPix arrondi au groupe + 16 + 16 octets.
int Shifter::decodeWindowIndices(uint32_t base, int nPix, uint8_t* idx, bool medLine,
                                 int scroll, bool prefetch) const {
    const int planes = (frameMode_ == Mode::Medium || medLine) ? 2 : 4;   // low=4, med=2
    const int groupB = 2 * planes;                             // octets pour 16 px
    const int groups = (nPix + 15) / 16;
    const int  decodeGroups = (scroll && prefetch) ? groups + 1 : groups;
    int px = (scroll && !prefetch) ? 16 : 0;
    for (int gI = 0; gI < decodeGroups; ++gI) {
        const uint32_t a  = base + static_cast<uint32_t>(gI) * groupB;   // repli 22 bits par mot
        const uint16_t p0 = bus_.ramCycleRead16(a & kVideoAddrMask);
        const uint16_t p1 = planes > 1 ? bus_.ramCycleRead16((a + 2) & kVideoAddrMask) : 0;
        const uint16_t p2 = planes > 2 ? bus_.ramCycleRead16((a + 4) & kVideoAddrMask) : 0;
        const uint16_t p3 = planes > 3 ? bus_.ramCycleRead16((a + 6) & kVideoAddrMask) : 0;
        for (int bit = 15; bit >= 0; --bit)
            idx[px++] = static_cast<uint8_t>(((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1)
                                           | (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3));
    }
    if (scroll && !prefetch)
        std::memset(idx, 0, static_cast<std::size_t>(16 + scroll));   // bord gauche couleur 0
    return scroll;
}

int Shifter::decodeWindowIndicesFromBytes(const uint8_t* src, int srcLen, int nPix, uint8_t* idx, bool medLine,
                                          int scroll, bool prefetch) const {
    // Même décodage planaire (et même modèle de scroll fin STE) que
    // decodeWindowIndices, mais depuis la CAPTURE de la ligne (octets
    // échantillonnés au faisceau) au lieu du bus. Au-delà de srcLen (marge de
    // capture épuisée) : octets à 0, comme une RAM vierge.
    const int planes = (frameMode_ == Mode::Medium || medLine) ? 2 : 4;
    const int groupB = 2 * planes;
    const int groups = (nPix + 15) / 16;
    const int  decodeGroups = (scroll && prefetch) ? groups + 1 : groups;
    auto rd16 = [&](int off) -> uint16_t {
        const uint8_t hiB = (off     < srcLen) ? src[off]     : 0;
        const uint8_t loB = (off + 1 < srcLen) ? src[off + 1] : 0;
        return static_cast<uint16_t>((hiB << 8) | loB);
    };
    int px = (scroll && !prefetch) ? 16 : 0;
    for (int gI = 0; gI < decodeGroups; ++gI) {
        const int off     = gI * groupB;
        const uint16_t p0 = rd16(off);
        const uint16_t p1 = planes > 1 ? rd16(off + 2) : 0;
        const uint16_t p2 = planes > 2 ? rd16(off + 4) : 0;
        const uint16_t p3 = planes > 3 ? rd16(off + 6) : 0;
        for (int bit = 15; bit >= 0; --bit)
            idx[px++] = static_cast<uint8_t>(((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1)
                                           | (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3));
    }
    if (scroll && !prefetch)
        std::memset(idx, 0, static_cast<std::size_t>(16 + scroll));
    return scroll;
}

// Re-rendu de la trame AVEC retrait de bordures : pour chaque LIGNE du buffer
// overscan, on calcule la scanline correspondante (sl = baseStart + row - activeY_),
// et si elle est affichée [glue_.startHBL, glue_.endHBL) on décode sa fenêtre
// [DisplayStartCycle, DisplayEndCycle) depuis l'ADRESSE VIDÉO ACCUMULÉE (port de
// Video_CalculateAddress : une ligne plus large lit plus d'octets → décale les
// suivantes). Palette ROULANTE (gère raster par ligne ET spec512 intra-ligne).
// Hors fenêtre (et lignes de bordure) = couleur registre 0 au cycle courant.
void Shifter::renderGlueFrame() {
    const Geometry g    = geometry();
    const int W         = curW_;                           // largeur buffer (overscan)
    const int baseStart = g.dispStartLine;                 // scanline du haut de l'actif (buffer row activeY_)
    // Moyenne résolution : le shifter sort 2 PIXELS PAR CYCLE (640 px sur la même
    // fenêtre DE de 320 cycles, 4 octets par groupe de 16 px au lieu de 8 — port du
    // LineRes par-ligne de Video_CopyScreenLineColor ; le chemin spec512 sans
    // bordure de finishFrame fait déjà ce mapping via c*span/W). Basse rés :
    // 1 px/cycle (chemin historique inchangé).
    const int ppc       = (frameMode_ == Mode::Medium) ? 2 : 1;
    // Cycle du pixel balayé à la colonne x=0 du buffer : bordure gauche incluse en
    // basse rés bordée (56−48=8) ; en moyenne rés le buffer n'a PAS de bordure
    // (bordered() = low seulement) → colonne 0 = début DE nominal.
    // Prises latérales du banc OSSC : observer huit cycles de plus de chaque côté.
    // Les dates du faisceau restent communes aux trois cadrages.
    const int pan = bordered() && ppc == 1 ? diagnosticCapturePan() : 0;
    const int visFirst = g.lineStartCycle - (bordered() ? kBorderLeftPx : 0) - pan;
    // Scroll fin STE : appliqué par decodeWindowIndices* (même modèle que
    // decodeLineIndices) ; l'émetteur lit idx[s + scroll]. 0 sur ST/STF.
    const int scroll    = hwScrollCount;

    std::stable_sort(colorWrites_.begin(), colorWrites_.end(),
                     [](const ColorWrite& a, const ColorWrite& b){ return a.frameCycle < b.frameCycle; });
    // Recalage spec512 (wait states bus + offset pixel↔couleur) UNIQUEMENT pour une
    // vraie image spec512 (palette réécrite intra-ligne). Pour un écran glue ordinaire
    // (desktop 60 Hz, barres raster), la palette est posée une fois hors-affichage :
    // on garde l'ancien chemin (offset 0, pas de wait states) → rendu byte-identique,
    // zéro régression. Les démos overscan spec512 (palette intra-ligne + bordures)
    // bénéficient du même recalage que le chemin sans bordure.
    const int glueAlignCyc = spec512Active_ ? kSpec512AlignCyc : 0;
    if (spec512Active_) applyShifterBusAlignment();

    // DEBUG (NEOST_SPEC512_TRACE) : dump des écritures palette converties en
    // (ligne, position dans la ligne) — format comparable au trace `video_color`
    // d'Hatari (« spec store col line N cyc=H idx=I col=RGB »). Diff oracle.
    // Après tri + alignement bus : datations telles que RENDUES.
    static const char* spcTrace = neost::env::get("NEOST_SPEC512_TRACE");
    if (spcTrace && spec512Active_) {
        const Geometry gg = geometry();
        if (FILE* tf = neost::u8::fopen(spcTrace, "w")) {
            for (const auto& w : colorWrites_)
                std::fprintf(tf, "line %d cyc=%d idx=%d col=%03x pc=%06x\n",
                             static_cast<int>(w.frameCycle / gg.cyclesPerLine),
                             static_cast<int>(w.frameCycle % gg.cyclesPerLine),
                             w.index, w.colour & 0xFFF, w.pc);
            std::fclose(tf);
            neost::log::err("[spec512] %zu palette writes → %s\n",
                            colorWrites_.size(), spcTrace);
        }
    }

    // Convertir au chargement de la palette et à chaque écriture datée.
    std::array<uint32_t, 16> paletteArgb;
    std::transform(frameStartPalette_.begin(), frameStartPalette_.end(),
                   paletteArgb.begin(), stColorToArgb);
    const std::size_t n = colorWrites_.size();
    std::size_t cur = 0;
    uint32_t addr = vc_.frameBase & kVideoAddrMask;         // compteur vidéo latché au VBL (≙ Video_ClearOnVBL)
    const int nLines = static_cast<int>(glue_.lines.size());

    // DIAG (gated NEOST_RENDER_TRACE=<numéro de trame>) : état per-ligne au rendu glue.
    static int s_renderFrame = -1; ++s_renderFrame;
    static const int traceFrame = []{ const char* s = neost::env::get("NEOST_RENDER_TRACE"); return s ? std::atoi(s) : -1; }();
    static const bool renderAll = neost::env::get("NEOST_RENDER_ALL") != nullptr;   // toutes les lignes (≠ 12)
    const bool rtr = (traceFrame >= 0 && s_renderFrame >= traceFrame);
    if (rtr) neost::log::err("[render f%d] base=%06x start=%d end=%d vover=%d\n",
                             s_renderFrame, vc_.frameBase & 0xFFFFFF, glue_.vdeOn, glue_.vdeOff, glue_.vOverscan);

    // Dimensionné pour le PIRE cas décodable : DE_end = LINE_END_FULL (512, hors
    // table — écriture 71 Hz mi-ligne) × 2 px/cycle (ligne med) = 1024 px, arrondi
    // au groupe de 16 + groupe scroll (nDec ≤ 1040). L'ancien [960] débordait la
    // pile sur ce cas pathologique (nPix clampé ci-dessous par ceinture ET bretelles).
    uint8_t idx[1072];
    uint8_t idx2[1072];                                            // 2ᵉ segment d'une ligne (phase changée en cours de ligne)
    // Phase du Shifter (hardscroll « LO/MED/LO », cf. VideoGlue::detectPhaseScroll) : remise à 0
    // à chaque trame, puis suivie événement par événement, lignes croissantes.
    std::size_t phaseNext = 0;
    int curPhase = 0;
    // Décalage fin écrit en plein DE (scrollWrites_, STE) : données brutes de la ligne, sans
    // scroll, que le reste de la ligne relit au nouveau décalage.
    uint8_t idxRaw[1072];
    std::size_t scrollNext = 0;
    const int wsInc = glue::timing(bus_.machine, wakestate()).inc;  // re-normalisation des DE stockés (cf. plus bas)
    // Résolution au début de la ligne, relue au fil des écritures datées (lignes croissantes).
    std::size_t resWrite = 0;
    int lineStartRes = frameStartRes_ == 3 ? 0 : frameStartRes_;
    // Trame truquée : les pixels viennent du modèle du Shifter (ShifterMixed.cpp).
    std::vector<uint8_t> modelIdx;
    std::vector<int64_t> inkEdges;
    const bool pixelModel = ppc == 1 && g.cyclesPerLine == 512 && pixelModelFrame();
    if (pixelModel) {
        pixelRes_ = pixelScroll_ = pixelInk_ = 0;
        pixelModel_.setClockPhase(pixelClockPhase());         // invariant de début de ligne ; change avec la machine
        pixelIn_.mode = uint8_t(frameStartRes_ & 3);
        pixelIn_.ink  = (frameStartPalette_[0] & 1) != 0;
        pixelIn_.scroll = frameStartScroll_;
        pixelFeed_.count = pixelNext_.count = 0;
        inkEdges = pixelInkEdges();
    } else {
        pixelModel_ = neost::ShifterPixels::settled(pixelClockPhase());
    }
    for (int row = 0; row < curH_; ++row) {
        const int sl = baseStart + (row - activeY_);       // scanline de cette ligne buffer
        const int64_t lineFrom = renderLineStart(sl);
        // Fenêtre verticale = [nStartHBL, nEndHBL + BlankLines) comme Hatari
        // ([D] video.c:4010 @ f0736b24, :1572) : les lignes blanches no-sync insérées (glueBlank-
        // Lines_) repoussent la fin d'affichage d'autant. 0 sans trick no-sync.
        // VO_NO_DE : trame 50 Hz dont le DE vertical n'a JAMAIS été activé (bascule
        // de fréquence entre Top_Pos et nStartHBL) — chez Hatari, TOUTES les lignes
        // tombent dans le test « total blank line » ([D] video.c:4007-4010 @ f0736b24) et sortent à
        // l'index couleur 0. Le drapeau est figé dès nStartHBL, donc l'appliquer à
        // la trame entière au rendu équivaut au test par-ligne d'Hatari.
        const bool displayed = (sl >= glue_.vdeOn && sl < glue_.vdeOff + glue_.blankLines
                                && sl >= 0 && sl < nLines
                                && !(glue_.vOverscan & glue::VO_NO_DE));
        int ds = 0, de = 0, shift = 0; uint32_t bm = 0;
        if (displayed) { const GlueLine& L = glue_.lines[sl]; ds = L.displayStartCycle; de = L.displayEndCycle; bm = L.borderMask; shift = L.displayPixelShift; }
        // Scroll hard « Shifter arrêté » (Troed/Sync, port [D] video.c:1968-1972 @ f0736b24) : les
        // lignes APRÈS celle du stop prennent DisplayPixelShift = 0/−4/−8/−12. Chez
        // Hatari, une écriture Glue POSTÉRIEURE sur une de ces lignes (retrait gauche,
        // stab…) réécrit son DisplayPixelShift : on ne l'applique donc qu'aux lignes
        // dont la Glue n'a posé ni décalage ni retrait gauche (approximation : une
        // écriture Glue qui reposerait explicitement 0 n'est pas distinguée).
        const bool stopShifted = displayed && shifterStopLine_ >= 0 && sl > shifterStopLine_
            && shift == 0 && !(bm & (glue::LEFT_OFF | glue::LEFT_OFF_MED));
        if (stopShifted) shift = shifterStopShift_;
        // Re-normalisation wakestate : les DE stockés viennent de la table Glue
        // WS-décalée (≙ ShifterLines d'Hatari, 57/377 en WS3-STF ; inc = 0 sur STE)
        // mais le RENDU est ancré sur les constantes FIXES 56/376 (≙ copie écran
        // Hatari, byte-based, WS-indépendante) — on retire l'incrément, sauf 0
        // (pas de DE) et LINE_END_FULL (512, hors table).
        if (ds > 0) ds -= wsInc;
        if (de > 0 && de != glue::LINE_END_FULL) de -= wsInc;
        // Le latch 336 px suit CETTE scanline, comme le scroll fin (bit 5 du
        // snapshot). Une bascule mid-trame ne doit pas changer les lignes passées.
        const bool snapHere = sl >= 0 && sl < static_cast<int>(lineSnapLen_.size())
                              && lineSnapLen_[sl] > 0;
        const bool scrollSnapped = sl >= 0 && sl < static_cast<int>(lineScrollSnap_.size())
                                   && (lineScrollSnap_[sl] & 0x40);
        const bool lineBorder = scrollSnapped ? (lineScrollSnap_[sl] & 0x20) != 0 : steBorderFlag_;
        if (lineBorder && steBorderBytes(bm)) {
            if (bm & glue::LEFT_OFF_2_STE) ds = 0;
            else ds -= 16;
        }
        const bool lineHasDE = displayed && !(bm & glue::NO_DE) && de > ds;
        // Ligne BLANK (bascule 60/50 près du blanking) : le shifter LIT ses octets
        // (le compteur avance, cf. glueLineBytes) mais le signal vidéo est coupé. On rend du NOIR
        // sur toute la ligne, sans décoder.
        // ⚠ Hatari efface à la couleur 0 ([D] video.c:4113-4114 @ f0736b24) et note lui-même
        //     « really display a black line » comme restant à faire (video.c:4008-4009).
        // [D] gstshifter.v:263-265 @ 4a6db7cc force le noir pendant BLANK, ce que le banc
        //     tools/run_gstmcu_bench.py confirme à l'exécution.
        // [B] Pendant BLANK le fer sort du NOIR, pas pal[0] : le circuit tire les nœuds R, G et B à la masse, quelle
        //     que soit la palette. 520ST/260ST C070231 feuille 2 : diodes CR1 à CR3 ; 1040ST C070787
        //     rév. C feuille 3 : Q13, Q14, CR7 à CR9. Mega ST C100166 (p. PDF 5 et 6) et STE
        //     C300780-001 feuille 4 : broche BLANK du Shifter, sauf le Shifter C025914 (diodes D9 à D11).
        //     STe Field Service Manual, p. 10 : « BLANK shuts off the video output ».
        const bool vblank = glue_.vblankAtLine(sl);
        const bool lineBlank = vblank || (lineHasDE && (bm & glue::BLANK) != 0);
        // Shifter arrêté (res 3) sur toute la fenêtre DE de CETTE ligne (bit 7 posé
        // au commit par lineStoppedOver) : aire active noire (cf. renderLine). La lecture RAM/compteur n'est pas affectée (le MMU continue).
        const bool lineStopped = scrollSnapped && (lineScrollSnap_[sl] & 0x80) != 0;
        // V2 — résolution PAR LIGNE (port Video_StoreResolution, [D] video.c:3729-3733 @ f0736b24) :
        // une ligne marquée OVERSCAN_MED_RES / LEFT_OFF_2_STE_MED se décode en
        // MOYENNE résolution (2 plans, 2 px/cycle) au sein d'une trame basse rés.
        // Le buffer reste à 1 px/cycle → on émet le pixel med PAIR (convention
        // alignée sur la comparaison oracle : Hatari 832 px sous-échantillonné 2×).
        // [D] Hatari video.c, Video_StoreResolution @ f0736b24 : sans masque, la ligne garde la
        // résolution lue à son début ; un masque autre que moyenne force la basse.
        while (resWrite < glue_.syncWrites.size()
               && glue_.syncWrites[resWrite].frameCycle <= lineFrom) {
            if (glue_.syncWrites[resWrite].isRes) lineStartRes = glue_.syncWrites[resWrite].val & 3;
            ++resWrite;
        }
        const bool lineMed = (frameMode_ == Mode::Low)
                           && ((bm & (glue::OVERSCAN_MED_RES | glue::LEFT_OFF_2_STE_MED)) != 0
                               || (bm == 0 && lineStartRes == 1));
        static const bool medDiag = neost::env::get("NEOST_MED_DIAG") != nullptr;
        if (medDiag && displayed && sl == 120) {
            static long n = 0;
            if (++n % 100 == 0)
                neost::log::err("[MED] sl=%d bm=%05x med=%d ds=%d de=%d snap=%d\n",
                                sl, bm, lineMed ? 1 : 0, ds, de,
                                (sl < (int)lineSnapLen_.size() && lineSnapLen_[sl] > 0) ? 1 : 0);
        }
        const int  lppc = lineMed ? 2 : ppc;               // px décodés par cycle de CETTE ligne
        int nPix = lineHasDE ? (de - ds) * lppc : 0;
        if (nPix > 1024) nPix = 1024;                      // garde idx : cf. dimensionnement ci-dessus
        if (rtr && displayed && (renderAll || sl < baseStart + 12))
            neost::log::err("  sl%d ds=%d de=%d bm=%03x sh=%d nPix=%d addr=%06x snap=%d snapLen=%d gbytes=%d\n",
                            sl, ds, de, bm, shift, nPix, addr & 0xFFFFFF,
                            (sl >= 0 && sl < (int)lineSnapLen_.size() && lineSnapLen_[sl] > 0) ? 1 : 0,
                            (sl >= 0 && sl < (int)lineSnapLen_.size()) ? lineSnapLen_[sl] : -1,
                            glueLineBytes(sl));
        // Scroll fin STE PAR LIGNE : la valeur capturée au commit de CETTE scanline
        // (lineScrollSnap_, même datation que lineSnap_) — un split qui change
        // $FF8264/65 à mi-trame était re-rendu tout entier avec le scroll de FIN
        // de trame dès qu'une écriture palette déclenchait renderGlueFrame
        // (spec512Active_, seuil 1). Repli : valeur de fin de trame (lignes non
        // committées — même approximation que la relecture RAM ci-dessous).
        // Compteur (bits 0-3) ET mode prefetch (bit 4) de CETTE ligne : le
        // décodage (groupe en plus / départ à idx[16] / memset de tête) doit
        // suivre la même paire que l'émission — les membres vivants portent la
        // valeur de FIN de trame, fausse pour l'autre moitié d'un split.
        const int  lineScroll = scrollSnapped ? (lineScrollSnap_[sl] & 0x0F) : scroll;
        const bool linePref   = scrollSnapped ? (lineScrollSnap_[sl] & 0x10) != 0
                                              : hwScrollPrefetch;
        // decodeWindowIndices décode des GROUPES de 16 px (+1 groupe si scroll avec
        // prefetch, ou offset 16 sans prefetch) : la plage valide de idx est
        // [0, nDec) — marge pour le DisplayPixelShift et le scroll.
        // Phase du Shifter sur CETTE ligne : celle d'avant la bascule, et celle d'après si une
        // bascule tombe sur la ligne. Basse résolution sans retrait gauche ni moyenne : le seul
        // cas que le banc confronte au modèle.
        int phaseA = curPhase, phaseB = curPhase;
        int64_t phaseFc = -1;
        while (phaseNext < glue_.phaseEvents.size() && glue_.phaseEvents[phaseNext].line <= sl) {
            const VideoGlue::PhaseEvent& ev = glue_.phaseEvents[phaseNext++];
            if (ev.line < sl) phaseA = ev.phase;
            else if (phaseFc < 0) phaseFc = ev.frameCycle;
            phaseB = curPhase = ev.phase;
        }
        if (phaseFc < 0) phaseA = phaseB;
        const bool phaseLine = !lineMed && ppc == 1
            && !(bm & (glue::LEFT_OFF | glue::LEFT_OFF_MED | glue::LEFT_OFF_2_STE));
        if (!phaseLine) phaseA = phaseB = 0;
        const bool phaseSplit = phaseA != phaseB;
        const int  nPixDec = nPix;
        const int  nDec = lineHasDE ? ((nPixDec + 15) / 16) * 16 + (lineScroll ? 16 : 0) : 0;
        // Décalage SOURCE de la ligne med overscan, en OCTETS sur la base de
        // décodage : Hatari VideoOffset = −champ MED_OFFSET (0 No Cooper, −2 PYM)
        // là où le chemin LOW validé (LEFT_OFF) vaut −2 → différentiel
        // (2 − champ) octets. ⚠ EN OCTETS et pas en pixels : le stride d'une
        // ligne overscan (186 o) n'est PAS multiple de 4 — l'appariement des
        // plans (mot p0, mot p1) dépend de l'origine octet, un décalage d'index
        // pixel ne réordonnerait pas les plans (logo « rayé » une ligne sur
        // deux, mesuré sur l'oracle greetings). kMedCal = ajustement d'ÉMISSION
        // en px med : **−4** (le 1er mot med sort 2 cycles après DE_start —
        // même famille que le « +7 » pipeline du spec512) — CALIBRÉ à 0 px
        // contre l'oracle Hatari sur l'écran greetings No Cooper (2026-07-08).
        // NEOST_MED_CAL pour l'A/B.
        static const int kMedCal = [] {
            const char* e = neost::env::get("NEOST_MED_CAL");
            return e ? std::atoi(e) : -4;
        }();
        int medSrcBytes = lineMed
            ? 2 - static_cast<int>((bm & glue::MED_OFFSET_MASK) >> 20) : 0;
        int medSrcPx = lineMed ? kMedCal : 0;
        // Retrait gauche court du STE en moyenne résolution. [D] Hatari video.c,
        // Video_CopyScreenLineColor @ f0736b24 : l'octet b tombe à l'octet 8+b du tampon, puis le
        // tampon glisse de 16 px med. Colonne 8+2b, soit le début de la fenêtre DE (cycle 16) :
        // ni le décalage de source ni la calibration des autres lignes med ne s'y appliquent.
        // Une ligne moyenne sans retrait (bm nul) démarre aussi à sa fenêtre DE.
        // Exhibiteur : DHS Double Rez Trouble (bandes de couleur fausse, texte dédoublé).
        if ((bm & glue::LEFT_OFF_2_STE_MED) || bm == 0) medSrcBytes = medSrcPx = 0;
        // Scroll hardware STF 4 px / stab med (port [D] video.c:3946-3990 @ f0736b24, « ST Cnx »
        // et « 'Closure' demo Troed/Sync ») : le retrait gauche par bascule
        // hi→med→lo déplace CHAQUE ligne selon le cycle de sa bascule retour
        // (displayPixelShift stocké 13/9/5/1, ou 0 = stab). Hatari applique un
        // OFFSET SOURCE en octets (VideoOffset {2,0,−2,−4}, −4 pour le stab :
        // « planes are shifted » — l'octet d'origine PERMUTE les plans, comme le
        // chemin med) PLUS « STF_PixelScroll −= 8 » (le retrait gauche med décale
        // l'affichage de 8 px). Exprimé RELATIVEMENT à notre repère calibré
        // (LEFT_OFF standard shift −4, offset 0, nocooper 0 px ↔ Hatari
        // VideoOffset −2) : srcOff = VideoOffset + 2. Sans ce port, les lignes
        // X-DISTING de Closure sortaient au shift brut sans permutation de
        // plans → damier à marches (+11 px / ~9 lignes) au lieu du slide lisse.
        //
        // A40 (2026-08-30) — LE REPÈRE, établi par le calcul PUIS mesuré. Hatari ne
        // rend pas ces lignes au faisceau : il RECOPIE des octets dans un tampon de
        // SCREENBYTES_LINE = 208 o (24 bordure G + 160 fenêtre + 24 bordure D = 416 px),
        // en partant de `raster + BORDERBYTES_LEFT − SCREENBYTES_LEFT + VideoOffset`
        // = `raster + 2 + VideoOffset` ([D] video.c:4014-4019 @ f0736b24), PUIS décale tout le tampon
        // de STF_PixelScroll ([D] video.c:4273 @ f0736b24+). Dans le repère du buffer NeoST
        // (x = cyc − 8, DE d'une ligne left-off à ds = 4), cela donne
        //     index source Hatari  s_H(x) = x + 4 + 2·VideoOffset − scrollFinal
        // et notre rendu, source décalée de medSrcBytes octets (1 o = 2 px),
        //     s_N(x) = x + 4 − shEff + 2·medSrcBytes.
        // Avec la convention DÉJÀ posée ici (medSrcBytes = VideoOffset + 2), les deux
        // coïncident si et seulement si **shEff = 4 + scrollFinal**.
        // Le stab med de Closure (VideoOffset −4, scrollFinal −8, [D] video.c:3990-3993 @ f0736b24)
        // vaut donc shEff = −4, et PAS −8 : le −8 recopiait le scroll d'Hatari en
        // oubliant que son ancrage de recopie est 4 px à droite du faisceau. C'était
        // A40 : 4 px de décalage sur TOUTE l'image (oracle 64,08 % → 1,81 %, puis
        // 0,02 % avec la règle de queue ci-dessous). Balayage ±6 px et ±3 o autour :
        // aucun autre couple ne descend sous 53 %, l'optimum est isolé.
        // ⚠ Les cas 13/9/5/1 (scroll « hardware » ST Cnx) gardent leurs valeurs : la
        // même algèbre les dit décalés de 4 px, mais AUCUN étalon ne les exhibe —
        // Closure ne produit ces masques que sur des lignes BLANK (rendues à l'index 0,
        // cf. lineBlank) et jamais avec shift 13/9/5/1. Sans exhibiteur mesuré, on ne
        // règle pas. Le −4 du left-off standard, lui, a trouvé le sien (2026-11-18,
        // Transbeauce 2) : l'algèbre s'y vérifie, cf. le cas −4 ci-dessous.
        int shEff = shift;
        // Queue de ligne SANS SOURCE. Le tampon d'Hatari fait SCREENBYTES_LINE, soit
        // exactement la largeur du buffer : décalé de `scrollFinal` pixels vers la
        // gauche, ses |scrollFinal| DERNIERS pixels n'ont plus de source et restent à
        // l'index couleur 0 ([D] video.c:4303 @ f0736b24, « entering pixels to the extreme right
        // should be set to color 0 »). Exprimé en COLONNES du buffer, la règle vaut
        // quelle que soit la largeur rendue (bordures ou non). Sans elle il restait
        // 8 px par ligne, soit 2 083 px sur l'étalon closure.
        int blankTailFrom = W;
        if (!lineMed && (bm & (glue::LEFT_OFF | glue::LEFT_OFF_MED))) {
            switch (shift) {
                case 13: medSrcBytes += 4; shEff = 5;  break;
                case 9:  medSrcBytes += 2; shEff = 1;  break;
                case 5:  medSrcBytes += 0; shEff = -3; break;
                case 1:  medSrcBytes -= 2; shEff = -7; break;
                case 0:  if ((bm & glue::HI_STAB) && machineIsSte(bus_.machine)) {
                             // Ligne stabilisée en haute résolution seule, STE / Mega STE (Closure :
                             // hi@0, 50 Hz@8, lo@16 ; cf. VideoGlue::updateGlueRes). Banc au pixel
                             // fx68k + GSTMCU + Shifter MiSTery ([D] gstmcu/shifter_video.v,
                             // gstshifter.v @ 4a6db7cc ; fx68k @ 0602ee46) : ce RTL prend les
                             // écritures de résolution trop tôt — la ligne plein écran classique
                             // (hi/lo 0/8, stab 444/456), dont la recopie est réglée sur de vraies
                             // démos, n'y sort identique à NeoST (3 px de bord par ligne) que
                             // décalée de +2 ou +4 cycles, jamais à +0 ni +6. Au même décalage, la
                             // ligne de Closure y sort décalée d'un MOT de plus que le stab moyen du
                             // STF : source −4 octets, shEff −7 (1 785 px sur 120 lignes, tous en
                             // colonnes 0-4 et dans la queue). Hatari pose −6/−10 ([D] video.c:
                             // 3977-3985 @ 36a8acf0, « should be measured on real STE »), soit
                             // la même source et 1 px de plus vers la droite. Le délai d'écriture
                             // de la résolution dans ce Shifter a été réglé par son auteur sur
                             // Closure (gstshifter.v:150, « Closure demo likes it », gstmcu d14f43b
                             // puis efd6585, 2019) : réglage sur le logiciel réel, protocole inconnu.
                             // [A] rapporté : capture composite d'un vrai STE (VideoDB de DHS n° 799, YouTube
                             //     w1h-LmqgGZU, 1080p50), calée sur la page de texte de la démo. Six images du
                             //     logo : écart de 0,15 à 0,2 px avec −7, 0,8 avec −6. L'image y remplit la
                             //     ligne jusqu'à la colonne 416 : pas de queue vide ici, au contraire des
                             //     11 colonnes noires reprises d'Hatari jusqu'au 2026-12-12.
                             NEOST_F("shifter.hi_stab_ste_geometry");
                             medSrcBytes -= 4;
                             shEff = -7;                  // 4 + scrollFinal(−11)
                         } else if (bm & glue::LEFT_OFF_MED) {   // stab med (Closure STF)
                             // Aussi la ligne stabilisée en haute seule du STF (WS2) : même
                             // recopie que le stab moyen, comme Hatari ([D] video.c:1811-1824
                             // @ 36a8acf0, « the same border as in ws1/3/4 »).
                             // [F] Géométrie WS2 = celle du stab moyen : aucun modèle du STF ne la
                             //     calcule ; seule l'image de la démo (nette chez l'auteur, diapo 20 :
                             //     « ST WS2 – but depending on Shifter state ») la soutient.
                             if (bm & glue::HI_STAB) NEOST_F("shifter.hi_stab_stf_geometry");
                             medSrcBytes -= 2;            // VideoOffset −4 → srcOff −2
                             shEff = -4;                  // 4 + scrollFinal(−8)
                             blankTailFrom = W - 8;       // |scrollFinal| = 8
                         }
                         break;
                // Retrait gauche STANDARD (impulsion hi/lo, sans scroll 4 px). Même algèbre
                // qu'A40 : Hatari VideoOffset −2, scrollFinal −4 ([D] video.c:3969 et 4280-4303
                // @ f0736b24) → medSrcBytes 0, shEff = 4 + (−4) = 0, et les 4 dernières
                // colonnes sans source à l'index 0. L'ancien −4 recopiait le scroll d'Hatari
                // par-dessus un ancrage qui le compte déjà : TOUTE l'image d'un plein écran
                // sortait 4 px à gauche. Exhibiteur mesuré (2026-11-18) : menu principal de
                // Transbeauce 2 (243 lignes bm=011), image entière à 4 px de l'oracle, exacte
                // une fois décalée. Modèle au cycle : le DE d'une ligne left-off ouvre au cycle
                // 4 et le repère vaut x = cyc − 8, donc le pixel p sort en x = p − 4, là où
                // Hatari le pose ; le −4 en faisait x = p − 8.
                // [F] Repère du faisceau supposé commun aux lignes normales et left-off (même
                // retard pipeline après DE) ; tranché par : une capture réelle d'un écran mêlant
                // lignes normales et plein écran sous un même motif vertical.
                case -4: if (bm & glue::LEFT_OFF) {
                             NEOST_F("shifter.leftoff_beam_ref");
                             shEff = 0;
                             blankTailFrom = W - 4;       // |scrollFinal| = 4
                         }
                         break;
                default: break;
            }
        }
        // Retrait gauche court du STE (left+2) en basse résolution, sans le mode 336 px.
        // [D] Hatari video.c, Video_CopyScreenLineColor @ f0736b24 : l'octet b de la ligne tombe
        // à l'octet 8+b du tampon, puis tout le tampon glisse de 8 px : colonne 8+2b. La fenêtre
        // DE commence ici au cycle 16, donc à cette colonne : le −8 est déjà compté, et le
        // réappliquer décalait l'image de 8 px. Exhibiteurs : DHS More or Less Zero, Double Rez Trouble.
        if (!lineMed && (bm & glue::LEFT_OFF_2_STE) && !lineBorder) shEff = 0;
        // Retrait gauche long avec préchargement, STE : le DE s'ouvre 4 cycles plus tôt, donc le Shifter
        // reçoit un mot de plus avant de « voir » le retour en basse résolution. Il recharge tous les
        // quatre mots, compteur de pixels accéléré tant qu'il se croit en haute résolution : ligne
        // classique (0 → 8), un groupe de quatre mots plus tôt ; haute tenue 16 cycles, trois mots.
        // [D-schéma] logique de rechargement relevée par ijor sur la puce décapsulée (atari-forum
        //     t=29658) ; [D-RTL] shifter_video.v @ 4a6db7cc, mots et colonnes relevés sur image aléatoire
        //     pour $FF8265 = 1, 5 et 15 (tools/run_stcpu_shifter.py), lignes sans scroll en témoin.
        // [A] rapporté : lignes de 230 octets avec scroll sur un vrai STE, Delirious Demo IV (Tekila),
        //     « this one also works on my STE » (S. Seagal, atari-forum p=285614, 2015). Ses lignes (508 → 12)
        //     changent de scroll à chaque ligne : contour lisse ici, donc colonnes justes entre elles.
        // [F] Colonne absolue sur un STE. Tranché par : une capture d'une telle ligne.
        if (lineScroll && linePref && !lineMed && !lineBorder && machineIsSte(bus_.machine)) {
            if (bm & glue::HI_STAB)       { NEOST_F("shifter.leftoff_preload_ste"); medSrcBytes -= 6; }
            else if (bm & glue::LEFT_OFF) {
                NEOST_F("shifter.leftoff_preload_ste");
                const bool lo12 = (bm & glue::LEFT_OFF_LO12) != 0;   // basse rendue au cycle 12 : deux mots de plus
                medSrcBytes -= lo12 ? 12 : 8;
                shEff       -= lo12 ? 11 : 4;
            }
        }
        // Source des pixels : la CAPTURE datée au faisceau de cette scanline si elle
        // existe (cf. lineSnap_ — seul l'échantillon voit un sprite dessiné puis
        // effacé EN COURSE avec le faisceau, ex. robot du menu Cuddly), sinon repli
        // relecture RAM en fin de trame (lignes non committées : bordure haute
        // ouverte, bas de trame au-delà des lignes actives).
        while (scrollNext < scrollWrites_.size()
               && scrollWrites_[scrollNext].frameCycle < lineFrom)
            ++scrollNext;
        const std::size_t swBegin = scrollNext;
        while (scrollNext < scrollWrites_.size()
               && scrollWrites_[scrollNext].frameCycle < renderLineStart(sl + 1))
            ++scrollNext;
        const std::size_t swEnd = scrollNext;
        const bool scrollSplit = swBegin < swEnd && !lineMed && !lineBorder;
        if (nPix > 0 && !lineBlank && !lineStopped) {
            // Les slots de capture portent kSnapLead octets de garde en tête :
            // un offset source négatif (scroll hard / stab med, ≥ −kSnapLead)
            // reste DANS le slot — pas de repli RAM (qui ré-introduirait
            // l'artefact « dessin en course avec le faisceau », cf. kSnapLead).
            const bool haveSnap = snapHere;
            // Phase p (0/−4/−8/−12 px) : le Shifter recharge p/4 mots plus tôt, la source
            // recule de p/2 octets (rotation des plans), l'image glisse de |p| px à gauche.
            auto decodeAt = [&](uint8_t* out, int phase) {
                const int src = medSrcBytes + phase / 2;
                if (haveSnap)
                    decodeWindowIndicesFromBytes(lineSnap_.data() + static_cast<std::size_t>(sl) * kLineSnapBytes
                                                     + kSnapLead + src,
                                                 lineSnapLen_[sl] - src, nPixDec, out, lineMed,
                                                 lineScroll, linePref);
                else
                    decodeWindowIndices(addr + static_cast<uint32_t>(static_cast<int32_t>(src)), nPixDec, out, lineMed,
                                        lineScroll, linePref);
            };
            decodeAt(idx, phaseA);
            if (phaseSplit) decodeAt(idx2, phaseB);
            if (scrollSplit) {                             // 2 groupes de marge : prefetch, décalage
                const int src = medSrcBytes + phaseA / 2;
                if (haveSnap)
                    decodeWindowIndicesFromBytes(lineSnap_.data() + static_cast<std::size_t>(sl) * kLineSnapBytes
                                                     + kSnapLead + src,
                                                 lineSnapLen_[sl] - src, nPix + 32, idxRaw, false, 0, false);
                else
                    decodeWindowIndices(addr + static_cast<uint32_t>(static_cast<int32_t>(src)), nPix + 32,
                                        idxRaw, false, 0, false);
            }
        }
        const int nRaw = ((nPix + 32 + 15) / 16) * 16;
        // Le pixel p (depuis DE) d'une ligne au décalage c vaut D[p + c] avec prefetch (la ligne
        // a commencé 16 px plus tôt), D[p + c − 16] sans (le Shifter retarde de 16 − c px), et
        // D[p] ou D[p + 16] à c = 0. [D] gstshifter.v:296-299 @ 4a6db7cc (ste_shifted[c − 1],
        // retard 16 − c) ; même loi que decodeWindowIndices pour une ligne entière.
        const bool linePrefetched = lineScroll != 0 && linePref;
        int swCount = -1;                                  // −1 : décalage du début de ligne
        std::size_t swCur = swBegin;
        // Toute la ligne vient |p| px plus tôt, comme le premier rechargement : la fenêtre
        // d'émission glisse avec elle (le modèle montre les premiers pixels dans la bordure
        // gauche et la bordure droite |p| px plus tôt), la source restant indexée depuis ds.
        shEff += phaseA;
        // Colonne de la bascule : la date d'une écriture du Shifter au pixel suit la latence
        // des données, celle de la palette (kSpec512AlignCyc, réglé sur 13 images Spectrum 512
        // réelles), qu'une palette ait été écrite dans la trame ou non.

        // Ligne basse rés décalée par Shifter arrêté : chez Hatari TOUTE la ligne de
        // 416 px (bordures comprises) glisse de |shift| px à gauche ([D] video.c:4294 @ f0736b24+) —
        // les premiers pixels actifs débordent dans la bordure gauche et la queue de
        // l'aire active montre la bordure. On décale donc la FENÊTRE d'émission, la
        // source restant indexée depuis ds (s = 0 au premier pixel émis).
        const int winShift = (stopShifted && !lineMed && ppc == 1) ? shift : 0;
        if (winShift) shEff = winShift;
        const int wds = ds + winShift + phaseA, wde = de + winShift + phaseB;
        // [A] Sortie RGB, mesure OSSC des boucles PAL à 230 et 224 octets
        // (disks/etalons/ossc_overscan). Dates exprimées relativement au ST-LOW.
        // [F] Modèle des bords visibles : ces mesures ne datent pas les broches
        // internes. Garder la phase des données et la fenêtre DE indépendantes.
        int blackLeft = 0, blackRight = W;
        int measuredTail = W;                              // [A] fin du dessin relevée ; l'emporte sur le modèle d'un pixel
        int modelTail = W;                                 // fin que donne le modèle ; au-delà, la recopie jusqu'au relevé
        if (blankTailFrom != W) blankTailFrom += pan;
        const bool measuredPal = frameMode_ == Mode::Low && g.cyclesPerLine == 512
                              && !lineMed && !lineScroll && !lineBorder && !stopShifted;
        if (measuredPal && (bus_.machine == MachineType::St || bus_.machine == MachineType::Ste)) {
            // Le test 1 de DHS mesure le fond AU-DESSUS des lignes élargies.
            // La ligne ST-LOW et les lignes de fond ont la même fenêtre RGB.
            // Indices 0 = STE, 1..4 = wakestate du STfm.
            static constexpr int left[] = {51, 51, 48, 51, 49};
            static constexpr int backgroundRight[] = {49, 51, 55, 53, 54};
            static constexpr int graphicsRight[] = {40, 42, 41, 42, 41};
            const int state = bus_.machine == MachineType::Ste ? 0 : wakestate();
            const bool stabilized = (bm & ~glue::LEFT_OFF_LO12) == (glue::LEFT_OFF | glue::RIGHT_OFF)
                && glue_.lines[sl].lateResolution == VideoGlue::LateResolution::Stabilized;
            const bool shortSte = bus_.machine == MachineType::Ste
                && bm == (glue::LEFT_OFF_2_STE | glue::RIGHT_OFF)
                && glue_.lines[sl].lateResolution == VideoGlue::LateResolution::Unchanged;
            if (bm == 0 || stabilized || shortSte) {
                // Boucle courte : le texte donne 48, le dessin 51. Voir HARDWARE_SOURCES.
                const int backgroundLeft = shortSte ? 48 : left[state];
                blackLeft = std::clamp(g.lineStartCycle - backgroundLeft - visFirst, 0, W);
                blackRight = std::clamp(g.lineEndCycle + backgroundRight[state] - visFirst, 0, W);
            }
            // Sur ST, le modèle s'arrête à 41 dans l'état 2 du Shifter (40 dans l'état 1) : en WS1 et WS3, le relevé a un
            // pixel de plus.
            if (stabilized && bus_.machine == MachineType::St)
                modelTail = g.lineEndCycle + (pixelClockPhase() == 3 ? 41 : 40) - visFirst;
            if (stabilized) measuredTail = blankTailFrom = g.lineEndCycle + graphicsRight[state] - visFirst;
        }
        bool fromModel = false;
        if (pixelModel && sl >= 0) {
            // Début réel du DE : un mot plus tôt avec préchargement et retrait gauche long, quatre sinon.
            const bool preload = (lineScroll && linePref) || lineBorder;
            const int  start = (bm & (glue::LEFT_OFF | glue::LEFT_OFF_MED)) ? (preload ? 0 : 4)
                             : (bm & (glue::LEFT_OFF_2_STE | glue::LEFT_OFF_2_STE_MED)) ? (preload ? 0 : 16)
                             : (bm & glue::LEFT_PLUS_2) ? (preload ? 36 : 52)
                             : g.lineStartCycle - (preload ? 16 : 0);
            const int  extra = lineBorder ? steBorderBytes(bm)
                             : (lineScroll && linePref ? prefetchBytes(bm, frameMode_) : 0);
            // [D-RTL] gstshifter.v:207-221, 263-265 @ 4a6db7cc : BLANK masque la sortie RGB.
            // LOAD alimente encore le Shifter et règle la phase des plans pour la ligne suivante.
            const bool fed = lineHasDE && !vblank;
            int count = fed ? std::min((glueLineBytes(sl) + extra) / 2, 120) : 0;
            std::array<uint8_t, 240> fetched;                          // ligne finie avant la première écriture : pas de capture
            const uint8_t* bytes = fetched.data();
            if (snapHere) {
                bytes = lineSnap_.data() + static_cast<std::size_t>(sl) * kLineSnapBytes + kSnapLead;
                count = std::min(count, int(lineSnapLen_[sl]) / 2);
            } else {
                for (int i = 0; i < count; ++i) {
                    const uint16_t w = bus_.ramCycleRead16((addr + static_cast<uint32_t>(i) * 2) & kVideoAddrMask);
                    fetched[i * 2] = uint8_t(w >> 8); fetched[i * 2 + 1] = uint8_t(w);
                }
            }
            stepPixelModel(sl, start, bytes, count, visFirst, W, inkEdges, modelIdx);
            fromModel = fed && !lineBlank;
        }
        uint32_t* dst = frame_.data() + static_cast<std::size_t>(row) * W;
        // Ligne ordinaire : la palette ne change qu'aux écritures datées et la source avance d'un point
        // par colonne. Trois segments (bord, fenêtre, bord) coupés aux écritures donnent les mêmes pixels
        // que la boucle générale ci-dessous, sans ses tests par pixel (docs/PERFORMANCE.md).
        const bool plainLine = !fromModel && !lineMed && !phaseSplit && !scrollSplit && !(lineHasDE && lineStopped);
        if (plainLine) {
            const bool window = lineHasDE && !lineBlank;
            const int from = window ? std::clamp((wds - visFirst) * ppc, 0, W) : W;
            const int to   = window ? std::max(from, std::min({(wde - visFirst) * ppc, blankTailFrom, W})) : W;
            const int src  = (visFirst - ds) * ppc - shEff + lineScroll;     // colonne x → idx[x + src], borné à la ligne décodée
            for (int x = 0; x < W;) {
                const int64_t limit = lineFrom + visFirst + x / ppc - glueAlignCyc;
                for (; cur < n && colorWrites_[cur].frameCycle <= limit; ++cur) {
                    const uint8_t ci = colorWrites_[cur].index;              // borné à la reprise d'un état, retesté ici
                    if (ci < paletteArgb.size()) paletteArgb[ci] = stColorToArgb(colorWrites_[cur].colour);
                }
                int end = W;                                                 // colonne de la prochaine écriture
                if (cur < n)
                    end = int(std::min<int64_t>(W, (colorWrites_[cur].frameCycle - lineFrom - visFirst + glueAlignCyc) * ppc));
                const int a = std::clamp(from, x, end), b = std::clamp(to, a, end);
                std::fill(dst + x, dst + a, paletteArgb[0]);
                if (a < b) {
                    const int head = std::clamp(-src, a, b), tail = std::clamp(nDec - src, head, b);
                    std::fill(dst + a, dst + head, paletteArgb[idx[0]]);
                    for (int i = head; i < tail; ++i) dst[i] = paletteArgb[idx[i + src]];
                    std::fill(dst + tail, dst + b, paletteArgb[idx[nDec - 1]]);
                }
                std::fill(dst + b, dst + end, paletteArgb[0]);
                x = end;
            }
        } else for (int x = 0; x < W; ++x) {
            const int cyc = visFirst + x / ppc;            // cycle du pixel balayé à cette colonne
            const int64_t limit = lineFrom + cyc - glueAlignCyc;
            while (cur < n && colorWrites_[cur].frameCycle <= limit) {
                // `index` est borné à la relecture d'un save-state (cf. serialize) ;
                // on le re-teste ici car c'est ICI que l'écriture a lieu, sur un
                // tableau de PILE de 16 entrées.
                const uint8_t ci = colorWrites_[cur].index;
                if (ci < paletteArgb.size())
                    paletteArgb[ci] = stColorToArgb(colorWrites_[cur].colour);
                ++cur;
            }
            if (fromModel && x < std::min(measuredTail, modelTail)) {
                const uint32_t a = paletteArgb[modelIdx[x * 2]], b = paletteArgb[modelIdx[x * 2 + 1]];
                dst[x] = 0xFF000000u | (((a & b) + (((a ^ b) & 0x00FEFEFE) >> 1)) & 0x00FFFFFF);
            } else if (lineHasDE && lineStopped && cyc >= ds && cyc < de) {
                dst[x] = 0xFF000000u;                      // Shifter arrêté : pas de pixel
            } else if (lineHasDE && !lineBlank && cyc >= wds && cyc < wde) {
                // Décalage pixel de la ligne (Hatari DisplayPixelShift : <0 = vers la
                // gauche, p.ex. -4 sur le retrait gauche hi/lo). 0 pour les lignes
                // normales → aucun effet (top/bottom/écran standard inchangés).
                // En moyenne rés, 2 pixels par cycle (x/ppc + sous-pixel x%ppc).
                // Le scroll fin STE décale la source (idx[s + scroll], cf.
                // decodeWindowIndices — modèle decodeLineIndices).
                // Ligne MED dans trame LOW : 2 px décodés par cycle, le buffer
                // (1 px/cycle) émet la MOYENNE des 2 px med de la colonne (même
                // réduction que l'oracle 2× → un étalon référencé sur l'oracle
                // vérifie les DEUX phases med). Le displayPixelShift du retrait
                // hi (−4) ne s'applique pas au chemin med (Hatari rend ces
                // lignes via VideoOffset seul, [D] video.c:3993-3998 @ f0736b24).
                if (x >= blankTailFrom) {                  // queue sans source (cf. plus haut)
                    dst[x] = paletteArgb[0];
                    continue;
                }
                const int64_t pixT = lineFrom + cyc - kSpec512AlignCyc;
                const bool segB = phaseSplit && pixT >= phaseFc;
                while (swCur < swEnd && scrollWrites_[swCur].frameCycle <= pixT)
                    swCount = scrollWrites_[swCur++].count;
                const int  shSeg = segB ? shEff - phaseA + phaseB : shEff;
                const uint8_t* idxSeg = segB ? idx2 : idx;
                int s = lineMed ? ((cyc - ds) * 2 + medSrcPx)
                                : ((cyc - ds) * ppc + (x % ppc) - shSeg + lineScroll);
                if (s < 0) s = 0; else if (s >= nDec) s = nDec - 1;
                if (lineMed) {
                    const int s2 = (s + 1 < nDec) ? s + 1 : s;
                    const uint32_t a = paletteArgb[idx[s]];
                    const uint32_t b = paletteArgb[idx[s2]];
                    // Moyenne exacte par composante, arrondie vers le bas comme la réduction 2×
                    // de compare_screenshot.py (_downscale2).
                    dst[x] = 0xFF000000u | (((a & b) + (((a ^ b) & 0x00FEFEFE) >> 1)) & 0x00FFFFFF);
                } else if (scrollSplit && swCount >= 0) {
                    const int r = (cyc - ds) * ppc + (x % ppc) - shSeg
                                + (linePrefetched ? 16 : 0) + (swCount ? swCount - 16 : 0);
                    dst[x] = paletteArgb[(r >= 0 && r < nRaw) ? idxRaw[r] : 0];
                } else {
                    dst[x] = paletteArgb[idxSeg[s]];        // dans la fenêtre → contenu
                }
            } else {
                dst[x] = paletteArgb[0];                    // hors fenêtre / bordure / blank → registre 0
            }
        }
        std::fill(dst, dst + blackLeft, 0xFF000000u);
        std::fill(dst + blackRight, dst + W, 0xFF000000u);
        if (lineBlank) std::fill(dst, dst + W, 0xFF000000u);   // BLANK : noir, quelle que soit la palette
        // Adresse vidéo ACCUMULÉE : avance par NOMBRES D'OCTETS FIXES selon les
        // drapeaux de bordure (port de Video_CopyScreenLineColor / BORDERBYTES_*,
        // [D] video.h:111-115 @ f0736b24) et NON par (DE_end-DE_start)/2 : la fenêtre RIGHT_OFF
        // s'arrête à cpl-50=462 mais le shifter lit 160+44=204 octets (bord réel
        // 464) — l'ancien calcul perdait 1 octet PAR LIGNE et le décor dérivait
        // cumulativement vers le bas (loader TDA de Rick Dangerous : bandes de
        // garbage qui empirent ligne à ligne).
        // + line-offset STE ($FF820F, en mots) et avance de scroll fin (prefetch =
        //   1 mot PAR PLAN), comme l'accumulation par ligne de videoCounter — les
        //   `pVideoRaster += LineWidth*2` / `+= n*2` de Video_CopyScreenLineColor.
        //   0 sur ST/STF (chemin historique inchangé).
        if (lineHasDE && !vblank) {
            const int extra = lineBorder ? steBorderBytes(bm)
                : (lineScroll && linePref ? prefetchBytes(bm, frameMode_) : 0);
            addr += static_cast<uint32_t>(glueLineBytes(sl) + static_cast<int>(lineWidth) * 2 + extra);
        }
        // Ajustement « Shifter arrêté » en fin de ligne du stop (≙ vc_.stopInc du
        // compteur live : AddressInc = shift/2, soit 0/−2/−4/−6 octets).
        if (sl == shifterStopLine_) addr += static_cast<uint32_t>(shifterStopShift_ / 2);
    }
}

// Auto-test déterministe du re-rendu Spectrum 512 (cf. header). On construit une
// trame STF basse rés 50 Hz où CHAQUE pixel décode l'index de palette 1, on injecte
// des écritures palette datées sur l'index 1, on force le rendu spec512 (finishFrame)
// et on vérifie octet-exact que la bascule de couleur tombe au pixel prédit par le
// modèle (position = f(kSpec512AlignCyc, géométrie de trame). Aucun boot ni oracle.
bool Shifter::spec512SelfTest() {
    int pass = 0, fail = 0;
    auto chk = [&](const char* name, long got, long want) {
        if (got == want) { ++pass; }
        else { ++fail; neost::log::err("  FAIL %-24s got=%ld want=%ld\n", name, got, want); }
    };

    // 0. Garde-fou : la constante d'alignement calibrée à l'oracle Hatari (spec512.c).
    //    Toute modification accidentelle décale TOUTES les frontières palette → scramble.
    chk("kSpec512AlignCyc", kSpec512AlignCyc, -25);

    // 1. Trame STF basse rés 50 Hz (512 cyc/ligne, DE 56..376, VDE_On ligne 63).
    mode = Mode::Low; sync = 0x02;
    videoBase = 0x20000;                 // dans la RAM (≥ 256k) ; hors vecteurs/système
    beginFrame();                        // verrouille la géométrie + dimensionne le buffer
    const Geometry g = geometry();
    const int W   = rasterWidth();       // 320
    const int cpl = g.cyclesPerLine;     // 512
    const int lst = g.lineStartCycle;    // 56
    const int ds  = g.dispStartLine;     // 63

    // 2. RAM vidéo synthétique : tous les pixels = index 1 (plan 0 = tous les bits à 1,
    //    plans 1..3 = 0). En basse rés : 4 mots entrelacés par groupe de 16 px.
    for (int y = 0; y < curAH_; ++y) {
        const uint32_t rowBase = videoBase + static_cast<uint32_t>(y) * 160u;
        for (int gx = 0; gx < W / 16; ++gx) {
            const uint32_t a = rowBase + static_cast<uint32_t>(gx) * 8u;
            bus_.write16(a,     0xFFFF);   // plan 0 → tous les pixels bit0=1
            bus_.write16(a + 2, 0x0000);   // plan 1
            bus_.write16(a + 4, 0x0000);   // plan 2
            bus_.write16(a + 6, 0x0000);   // plan 3
        }
    }
    // Compteur matérialisé : base latchée = videoBase, TOUTES les lignes committées
    // (vc_.lineY = curAH_) → decodeLineIndices prend la voie analytique base + y·160.
    vc_.latchFrame(videoBase, curAH_);

    // 3. Palette de départ : index 1 = C0. Écritures datées sur l'index 1.
    //    Cycle-pixel du pixel c de la ligne active y : (ds+y)·cpl + lst + c  (span/W=1).
    //    Une écriture de cycle F prend effet au pixel c dès que F ≤ pixCyc(c) + 25, soit
    //    au 1ᵉʳ pixel c ≥ F − (pixCyc(0)+25). On CHOISIT donc F pour viser un pixel exact.
    //    Contraintes : F ≡ 2 (mod 4) → applyShifterBusAlignment est un no-op (cf. syncCpuBus,
    //    toutes les écritures NeoST sont ≡2 mod 4), et pixCyc(0)+25 est impair → pixel ≡1 mod4.
    const uint16_t C0 = 0x111, C1 = 0x700, C2 = 0x070, C3 = 0x007, C4 = 0x777;
    frameStartPalette_.fill(0x000);
    frameStartPalette_[1] = C0;
    auto pixCyc = [&](int y, int c) {
        return static_cast<int64_t>(ds + y) * cpl + lst + c;
    };
    auto cycForPixel = [&](int y, int c) {   // cycle F qui bascule la couleur PILE au pixel c
        return static_cast<int32_t>(pixCyc(y, c) - kSpec512AlignCyc);
    };
    // Frontières visées (pixels ≡1 mod4 → F ≡2 mod4). Ligne 0 : C1@41, C2@101, C3@201.
    const int b1 = 41, b2 = 101, b3 = 201;
    // Ligne 1 : la palette roulante conserve C3 de la ligne 0 jusqu'à b4, puis C4.
    const int b4 = 53;
    colorWrites_.clear();
    colorWrites_.push_back({ cycForPixel(0, b1), C1, 1, 0 });
    colorWrites_.push_back({ cycForPixel(0, b2), C2, 1, 0 });
    colorWrites_.push_back({ cycForPixel(0, b3), C3, 1, 0 });
    colorWrites_.push_back({ cycForPixel(1, b4), C4, 1, 0 });
    paletteAccesses_ = static_cast<int>(colorWrites_.size());
    spec512Active_   = true;             // force la voie de re-rendu spec512

    // Vérifie que les cycles choisis sont bien ≡2 mod4 (sinon le modèle ci-dessous,
    // qui suppose applyShifterBusAlignment neutre, ne tiendrait pas).
    for (const auto& w : colorWrites_) chk("write ≡2 mod4", w.frameCycle & 3, 2);

    // 4. Rendu spec512 (palette roulante par cycle-pixel).
    finishFrame();

    // 5. Vérification octet-exact. Couleur attendue de l'index 1 par pixel, selon les
    //    frontières ; on la passe par stColorToArgb (même conversion que le rendu).
    auto pix = [&](int y, int c) -> uint32_t {
        return frame_[static_cast<std::size_t>(activeY_ + y) * curW_ + activeX_ + c];
    };
    auto expect = [&](int y, int c) -> uint16_t {
        if (y == 0) return c < b1 ? C0 : c < b2 ? C1 : c < b3 ? C2 : C3;
        return c < b4 ? C3 : C4;               // ligne 1 : C3 hérité puis C4
    };
    // Échantillonne largement + précisément AUTOUR de chaque frontière (±1 px), là où
    // un décalage d'alignement d'un seul cycle se voit.
    int mism = 0;
    for (int y = 0; y <= 1; ++y)
        for (int c = 0; c < W; ++c)
            if (pix(y, c) != stColorToArgb(expect(y, c))) ++mism;
    chk("pixels non conformes", mism, 0);
    // Frontières exactes (le pixel juste avant/après doit basculer).
    chk("L0 avant b1", pix(0, b1 - 1) == stColorToArgb(C0), 1);
    chk("L0 à b1",     pix(0, b1)     == stColorToArgb(C1), 1);
    chk("L0 à b2",     pix(0, b2)     == stColorToArgb(C2), 1);
    chk("L0 à b3",     pix(0, b3)     == stColorToArgb(C3), 1);
    chk("L1 hérite C3",pix(1, b4 - 1) == stColorToArgb(C3), 1);
    chk("L1 à b4",     pix(1, b4)     == stColorToArgb(C4), 1);

    // 6. Chemin FENÊTRÉ (spec512 BORDÉ) : ouvre les bordures G+D sur toutes les lignes
    //    actives et vérifie que le re-rendu fenêtré (renderGlueFrame) applique bien la
    //    palette roulante spec512 — c'est le chemin d'une image spec512 à bordures
    //    ouvertes (≠ chemin borderless testé ci-dessus). Smoke test : la voie est armée
    //    (glue_.bordersTrick) et les couleurs injectées apparaissent (palette non figée).
    beginFrame();                         // réinitialise colorWrites_/glue_.syncWrites/glue
    vc_.latchFrame(videoBase, curAH_);
    frameStartPalette_.fill(0x000); frameStartPalette_[1] = C0;
    colorWrites_.clear();
    colorWrites_.push_back({ cycForPixel(0, b2), C2, 1, 0 });
    colorWrites_.push_back({ cycForPixel(1, b4), C4, 1, 0 });
    paletteAccesses_ = 2; spec512Active_ = true;
    // Bordures G (hi@2 / lo@8) + D (60 Hz@374 / 50 Hz@380) sur chaque ligne active —
    // mêmes stimuli validés que glueSelfTest (tombent dans les fenêtres STF WS3 / STE).
    glue_.syncWrites.clear();
    for (int L = ds; L < ds + curAH_; ++L) {
        const int32_t bc = static_cast<int32_t>(L) * cpl;
        glue_.syncWrites.push_back({ bc + 2,   0x02, true  });   // hi-res → LEFT_OFF
        glue_.syncWrites.push_back({ bc + 8,   0x00, true  });   // retour lo-res
        glue_.syncWrites.push_back({ bc + 374, 0x00, false });   // 60 Hz → RIGHT_OFF
        glue_.syncWrites.push_back({ bc + 380, 0x02, false });   // retour 50 Hz
    }
    finishFrame();                        // → replayGlue (glue_.bordersTrick) → renderGlueFrame
    chk("bordé : voie fenêtrée armée", glue_.bordersTrick ? 1 : 0, 1);
    auto hasColor = [&](uint16_t c) {
        const uint32_t argb = stColorToArgb(c);
        for (uint32_t px : frame_) if (px == argb) return true;
        return false;
    };
    chk("bordé : C2 présent (palette roulante)",      hasColor(C2) ? 1 : 0, 1);
    chk("bordé : C4 présent (curseur inter-lignes)",  hasColor(C4) ? 1 : 0, 1);

    neost::log::err("[spec512-selftest] %d OK, %d FAIL\n", pass, fail);
    return fail == 0;
}

// Décode toute la trame d'un coup (repli / appel direct hors ordonnanceur).
void Shifter::renderFrame() {
    if (bus_.machine == MachineType::Tt) {
        beginFrame();
        for (int y = 0; y < rasterLines(); ++y) renderLine(y);
        finishTtFrame();
        return;
    }
    if (bus_.machine == MachineType::Falcon) {
        beginFrame();
        for (int y = 0; y < rasterLines(); ++y) renderLine(y);
        finishVidelFrame();
        return;
    }
    nativeFrame_.clear();
    beginFrame();
    for (int y = 0; y < curAH_; ++y) renderLine(y);   // lignes ACTIVES (bordures déjà posées)
}

uint8_t Shifter::read8(uint32_t addr) {
    // Palette $FF8240-$FF825F : 16 mots, big-endian.
    if (addr >= 0xFF8240 && addr < 0xFF8260) {
        if (bus_.machine != MachineType::Tt) syncCpuBus();
        const int i = (addr - 0xFF8240) / 2;
        return (addr & 1) ? static_cast<uint8_t>(palette[i])
                          : static_cast<uint8_t>(palette[i] >> 8);
    }
    // Compteur d'adresse vidéo (lecture seule) : position courante du balayage.
    // $FF8205 = bits 16-23, $FF8207 = 8-15, $FF8209 = 0-7 (cf. Hatari
    // Video_ScreenCounter_ReadByte). Certains diagnostics (Test Kit) attendent
    // que ce compteur reflète la base vidéo + l'avance du faisceau.
    // Adresse de base vidéo ($FF8201/03, + octet bas STE $FF820D) : RELISIBLE —
    // le ST renvoie la dernière valeur écrite (Hatari : IoMem_ReadWithoutInterception).
    // Indispensable : les diagnostics RÉCUPÈRENT la base écran en relisant ces
    // registres pour calculer leur framebuffer (sans ça → base 0 → ils dessinent
    // sur la table des vecteurs et plantent).
    if (addr == 0xFF8201) return static_cast<uint8_t>(videoBase >> 16);
    if (addr == 0xFF8203) return static_cast<uint8_t>(videoBase >> 8);
    // Octet bas de la base vidéo $FF820D : STE seulement. Sur ST/MegaST le registre
    // n'existe pas : zone VOID → 0xFF ([D] ioMemTabST.c:53 @ f0736b24, IoMem_VoidRead — l'ancien 0
    // suivait Video_BaseLow_ReadByte, qui n'est PAS mappé sur la table ST).
    if (addr == 0xFF820D)
        return (machineIsSte(bus_.machine) || machineHas68030(bus_.machine))
            ? static_cast<uint8_t>(videoBase) : 0xFF;
    // Une écriture en attente sur la ligne en cours se relit aussitôt : videoCounter() l'ajoute.
    if (addr == 0xFF8205 || addr == 0xFF8207 || addr == 0xFF8209) {
        // Wait-state de la lecture du compteur vidéo $FF8205/07/09. La VALEUR est
        // échantillonnée au cycle d'ACCÈS (avant tout wait, façon Hatari
        // Cycles_GetCounterOnReadAccess), PUIS le CPU pourrait être retardé.
        // ⚠ DÉFAUT = 0 (2026-06-18). Mesuré à l'oracle Hatari sur EL EN JEU (poll fullscreen
        // $ee78 lecture simple + $3700 double lecture) AVEC `NEOST_RAM_SLOT` défaut-ON :
        //   $ee78 = 20 cyc/itér (NeoST VC_WAIT=0) = 20 (Hatari) ; VC_WAIT=2 → 24 (+4 FAUX).
        //   $3700 = 36 (NeoST VC_WAIT=0) = 36 (Hatari) ; VC_WAIT=2 → 40 (+4 FAUX).
        // RAM_SLOT (alignement créneau bus) fournit DÉJÀ le +2 que ce wait ajoutait jadis
        // → VC_WAIT=2 DOUBLE-COMPTE (+4) et fait DÉRIVER le poll → SCRAMBLE EL en jeu.
        // VC_WAIT=0 : EL en jeu propre (garbage→paysage net), étalons BYTE-IDENTIQUES
        // (spec512/overscan_top/scroll/glue 19-0). L'ancien commentaire « +2 requis sinon
        // LX/EL noir » datait d'AVANT RAM_SLOT défaut-ON → périmé. Override : NEOST_VC_WAIT.
        const bool tt = bus_.machine == MachineType::Tt;
        const uint32_t vc = videoCounter();
        static const int vcWait = [] { const char* s = neost::env::get("NEOST_VC_WAIT"); return s ? std::atoi(s) : 0; }();
        if (vcWait && bus_.cpu) bus_.cpu->addBusWaitCycles(vcWait);
        // DEBUG (oracle Hatari `--trace video_addr`) : trace chaque lecture du compteur
        // vidéo avec assez d'état pour diff'er au cycle. Gated NEOST_VC_TRACE.
        static const char* vctr = neost::env::get("NEOST_VC_TRACE");
        if (vctr) {
            int64_t fc = beamClock_ ? beamClock_() : 0;
            if (!tt) fc += kVideoCounterReadOffsetCyc;
            const Geometry g = geometry();
            const int ln = g.cyclesPerLine ? static_cast<int>(fc / g.cyclesPerLine) : 0;
            const int X  = g.cyclesPerLine ? static_cast<int>(fc % g.cyclesPerLine) : 0;
            const uint32_t pc = bus_.cpu ? bus_.cpu->pc() : 0;
            const int into = bus_.cpu ? static_cast<int>(bus_.cpu->cyclesIntoInstr()) : -1;
            neost::log::err(
                "VC reg=%05x base=%06x addr=%06x fc=%lld line=%d X=%d start=%d cpl=%d "
                "liveStart=%d sync=%zu pc=%06x into=%d\n",
                addr, videoBase & 0xFFFFFFu, vc, static_cast<long long>(fc), ln, X,
                g.lineStartCycle, g.cyclesPerLine, glue_.liveStartHBL,
                glue_.syncWrites.size(), pc, into);
        }
        if (addr == 0xFF8205) return static_cast<uint8_t>(vc >> 16);
        if (addr == 0xFF8207) return static_cast<uint8_t>(vc >> 8);
        return static_cast<uint8_t>(vc);
    }
    // Synchro $FF820A : bits inutilisés 2-7 lus à 1 (ST et STE), cf. Hatari
    // Video_Sync_ReadByte (IoMem[0xff820a] |= 0xfc). [B] Déduit des schémas : la puce ne pilote que
    // D8 et D9 (STE : ST-4081 feuille 6, UDENB ; ST : C070231 feuille 2, GLUE U12 br. 48 et 49), et
    // 10 kΩ tirent D0-D15 au +5 V (C300780-001 feuille 1, P104 et P105 ; C070231 feuille 2, RP3
    // et RP6). On NE masque PAS le champ
    // stocké `sync` : videoCounter() s'en sert toujours via `sync & 2`.
    // Le bit 0 (synchro externe) est MÉMORISÉ et relu sur STE : [B] ST-4081 feuille 10
    // (ST4081S.PDF, sha256 935c4dd9), bascule DPR PA034 (D = ID8, horloge SYNCSEL en
    // écriture, sortie EXTS) relue sur ID8 par le tampon trois états PA037, à côté de PAL
    // (PA027 → PA030 sur ID9). [D] gstmcu.v:375-380 @ 4a6db7cc relit {pal, 0} : MiSTery n'a
    // pas de synchro externe, il omet EXTS — ne pas s'aligner sur lui. ST : [B] Engineering Hardware
    // Specification du 7 janvier 1986, p. PDF 29 : R/W, bit 0 « External/_Internal Sync ».
    // (Falcon : le VIDEL répond à sa place, cf. Videl.cpp.)
    if (addr == 0xFF820A) return static_cast<uint8_t>((sync & 0x03) | 0xFC);
    // Largeur de ligne STE $FF820F : sur ST/MegaST le registre n'existe pas —
    // zone void → 0xFF (absent de ioMemTable_ST ; Video_LineWidth_ReadByte n'y
    // est mappé que sur STE).
    if (addr == 0xFF820F) return machineIsSte(bus_.machine) ? lineWidth : 0xFF;
    // $FF8260 (résolution GLUE+Shifter) et son alias Shifter-seul $FF8261 partagent la
    // même lecture (Video_ResGlueShifter/ResShifter_ReadByte → Video_Res_ReadByte,
    // [D] video.c:5314 @ f0736b24) : STF/Mega ST forcent les bits inutilisés 2-7 à 1, STE/Mega
    // STE les laissent à 0. (Le moniteur mono impose déjà mode = High = 2 en amont, comme
    // le `if (bUseHighRes) IoMem=2` de Hatari.) Avant : $8260 rendait bits 2-7=0 sur ST
    // (faux) et $8261 tombait en zone void → 0xFF (non géré).
    // La valeur relue est celle du SHIFTER (c'est lui qui pilote le bus de données,
    // commentaire Hatari [D] video.c:5310 @ f0736b24 « the value is read from the SHIFTER ») : elle
    // ne diffère de la Glue qu'après une écriture $FF8261 seule. ⚠ Hatari relit
    // IoMem[adresse] (dernier octet écrit À CETTE adresse) ; le Shifter n'ayant que
    // D8-D9, ce qu'une lecture OCTET de $FF8261 (D0-D7) voit sur le vrai matériel
    // n'est pas documenté — on garde l'alias complet, comme avant.
    if (addr == 0xFF8260 || addr == 0xFF8261) {
        if (bus_.machine != MachineType::Tt) syncCpuBus();
        const uint8_t r = shifterRes_ & 0x03;
        return (machineIsSte(bus_.machine) || machineHas68030(bus_.machine)) ? r : static_cast<uint8_t>(r | 0xFC);
    }
    // Scroll fin (STE seulement — sur ST/MegaST $FF8262-7F est une zone void → 0xFF,
    // [D] ioMemTabST.c:72 @ f0736b24). $FF8264 : Hatari n'intercepte PAS la lecture ([D] video.c:5846 @ f0736b24,
    // Video_HorScroll_Read_8264 = wait state seul) → on renvoie la dernière valeur
    // BRUTE écrite, comme IoMem. $FF8265 : valeur de scroll courante.
    if (addr == 0xFF8264 && machineIsSte(bus_.machine)) { NEOST_F("shifter.scroll_read_lds_b"); syncCpuBus(); return hwScrollReg8264_; }
    if (addr == 0xFF8265) {
        if (!machineIsSte(bus_.machine)) { NEOST_F("shifter.st_8264_void_b"); return 0xFF; }
        // Le Shifter rend la valeur vivante ([D-RTL] gstshifter.v:103 @ 4a6db7cc), même écrite en plein DE. [B] ST-4081 f. 3 et 10 :
        // le verrou NOSCROLL s'ouvre aussi en lecture (cf. write8) et prend ces mêmes D0-D3.
        const uint8_t sc = newHwScrollCount_ >= 0 ? uint8_t(newHwScrollCount_ & 0x0F) : uint8_t(hwScrollCount);
        if (noscroll_ != (sc == 0)) write8(0xFF8265, sc);
        else syncCpuBus();
        return sc;
    }
    // Tout autre registre routé mais non géré : zones « void » du shifter.
    // Port fidèle Hatari (ioMem.c IoMem_VoidRead/IoMem_VoidRead_00) :
    //  - STE/MegaSTE : $FF820B, $FF8262-63 et $FF8266-7F lisent 0x00
    //    (ioMemTabSTE.c IoMem_VoidRead_00) ; le reste (dont $FF820C/$FF820E)
    //    lit 0xFF (IoMem_VoidRead).
    //  - ST/MegaST : TOUTES les zones void lisent 0xFF (ioMemTabST.c).
    if (machineIsSte(bus_.machine) &&
        (addr == 0xFF820B || addr == 0xFF8262 || addr == 0xFF8263 ||
         (addr >= 0xFF8266 && addr <= 0xFF827F)))
        return 0x00;
    return 0xFF;
}

// Inspecteur du faisceau : l'écriture vient d'être traitée (attente de bus comprise). On lit
// l'horloge vive, le PC et le registre ; rien n'est avancé ni modifié dans la machine.
void Shifter::logWrite(uint32_t addr, uint8_t v) {
    const int64_t fc = liveFrameClock_ ? liveFrameClock_() : -1;
    const int32_t cycle = fc >= 0 && fc <= INT32_MAX ? static_cast<int32_t>(fc) : -1;
    const uint32_t pc = bus_.cpu ? bus_.cpu->pc() : 0;
    if (addr >= 0xFF8240 && addr < 0xFF8260) {
        const int i = static_cast<int>(addr - 0xFF8240) / 2;
        writeLog_->record(cycle, 0xFF8240u + uint32_t(2 * i), palette[static_cast<std::size_t>(i)], pc);
    } else {
        writeLog_->record(cycle, addr, v, pc);
    }
}

neost::beaminspect::PixelMap Shifter::pixelMap() const {
    neost::beaminspect::PixelMap m;
    if (hasNativeFrame() || ttFrame_ || videlFrame_) return m;
    const Geometry g = geometry();
    const int ppc = frameMode_ == Mode::Medium ? 2 : frameMode_ == Mode::High ? 4 : 1;
    const int pan = bordered() && ppc == 1 ? diagnosticCapturePan() : 0;
    m.valid = true;
    m.width = curW_;
    m.height = curH_;
    m.topRow = activeY_;
    m.firstLine = g.dispStartLine;
    m.visFirstCycle = g.lineStartCycle - (bordered() ? kBorderLeftPx : 0) - pan;   // ≙ renderGlueFrame
    m.pixelsPerCycle = ppc;
    m.cyclesPerLine = g.cyclesPerLine;
    m.linesPerFrame = g.linesPerFrame;
    m.deStartCycle = g.lineStartCycle;
    m.deEndCycle = g.lineEndCycle;
    m.displayLines = g.displayLines;
    m.bytesPer16Pixels = frameMode_ == Mode::Medium ? 4 : frameMode_ == Mode::High ? 2 : 8;
    return m;
}

bool Shifter::rowPalettes(int row, std::vector<std::array<uint16_t, 16>>& out) const {
    out.clear();
    if (hasNativeFrame() || ttFrame_ || videlFrame_ || frameMode_ == Mode::High || row < 0 || row >= curH_)
        return false;
    const int W = curW_;
    out.assign(static_cast<std::size_t>(W), frameStartPalette_);
    if (colorWrites_.empty()) return true;
    // Même repère que renderGlueFrame : colonne x = cycle visFirst + x / ppc de la ligne,
    // écriture appliquée quand sa date (alignée, triée par le rendu) atteint ce cycle.
    const Geometry g = geometry();
    const int ppc = frameMode_ == Mode::Medium ? 2 : 1;
    const int pan = bordered() && ppc == 1 ? diagnosticCapturePan() : 0;
    const int visFirst = g.lineStartCycle - (bordered() ? kBorderLeftPx : 0) - pan;
    const int align = spec512Active_ ? kSpec512AlignCyc : 0;
    const int64_t lineFrom = renderLineStart(g.dispStartLine + (row - activeY_));
    std::array<uint16_t, 16> pal = frameStartPalette_;
    std::size_t cur = 0;
    for (int x = 0; x < W; ++x) {
        const int64_t limit = lineFrom + visFirst + x / ppc - align;
        while (cur < colorWrites_.size() && colorWrites_[cur].frameCycle <= limit) {
            if (colorWrites_[cur].index < pal.size()) pal[colorWrites_[cur].index] = colorWrites_[cur].colour;
            ++cur;
        }
        out[static_cast<std::size_t>(x)] = pal;
    }
    return true;
}

bool Shifter::inspectLine(int line, neost::beaminspect::LineState& out) const {
    out = {};
    if (hasNativeFrame() || ttFrame_ || videlFrame_ || line < 0 || line >= static_cast<int>(glue_.lines.size())) return false;
    const GlueLine& gl = glue_.lines[static_cast<std::size_t>(line)];
    out.known = true;
    out.deStart = gl.displayStartCycle;
    out.deEnd = gl.displayEndCycle;
    out.borderMask = gl.borderMask;
    out.scrollSnap = line < static_cast<int>(lineScrollSnap_.size()) ? lineScrollSnap_[static_cast<std::size_t>(line)] : 0;
    out.displayed = line >= glue_.vdeOn && line < glue_.vdeOff && !(gl.borderMask & glue::NO_DE);
    return true;
}

void Shifter::write8Impl(uint32_t addr, uint8_t v) {
    // Adresse de base vidéo : octets haut ($FF8201) et milieu ($FF8203). Le bit
    // bas est fixé à 0 (le ST aligne le framebuffer sur 256 octets).
    const bool ste = machineIsSte(bus_.machine);
    const bool cpu030 = machineHas68030(bus_.machine);
    switch (addr) {
        case 0xFF8201:
            // [B] STE : six bascules seulement, A16 à A21, bits 6 et 7 relus à 0 (ST-4081 feuille 12,
            // PC102 à PC107, PC064, PC065).
            // Octet haut masqué comme le compteur $FF8205 (port Hatari [D] video.c:5117 @ f0736b24
            // DMA_MaskAddressHigh) : sans lui, une base $FFxxxx ferait fetcher la
            // MMIO par le rendu (lectures à effets de bord — UDR MFP, STR FDC… —
            // voire bus error déclenchée HORS exécution CPU).
            // [B] Atari TT030 Hardware Reference Manual § V : le TT dispose
            // des huit bits de l’octet haut. Le scanout vérifie la ST-RAM.
            if (!cpu030) v &= 0x3F;
            videoBase = (videoBase & 0x00FF00) | (uint32_t(v) << 16);
            // STE/TT : écrire l'octet haut/milieu remet à 0 l'octet bas $FF820D
            // (cf. Hatari Video_ScreenBase_WriteByte). [B] STE : ST-4081 feuille 12, porte PC093,
            // WVIDBHB et WVIDBMB sur le reset des bascules PC085 à PC091.
            if (ste || cpu030) videoBase &= 0xFFFF00;
            vc_.baseWritten(videoBase);
            return;
        case 0xFF8203:
            videoBase = (videoBase & 0xFF0000) | (uint32_t(v) << 8);
            if (ste || cpu030) videoBase &= 0xFFFF00;
            vc_.baseWritten(videoBase);
            // DIAG beam-sync (gated NEOST_BASE_TRACE) : ligne/cycle/valeur des écritures de
            // base vidéo. Une base jittery trame à trame (joueur immobile) = la boucle de
            // calibration fullscreen du jeu ne converge pas (résidu phase CPU↔faisceau),
            // PAS un trick glue res-switch — cf. EL en jeu (scramble).
            static const bool baseTrace_ = neost::env::get("NEOST_BASE_TRACE") != nullptr;
            if (baseTrace_ && liveFrameClock_) {
                const int64_t fc = liveFrameClock_(); const int cpl = geometry().cyclesPerLine;
                neost::log::err("[base] $8203=%02x line=%lld cyc=%lld\n", v,
                                (long long)(fc>=0?fc/cpl:-1), (long long)(fc>=0?fc%cpl:-1));
            }
            return;
        // $FF820A répond sans créneau : SYNCSEL pose DTACK directement.
        // [B] ST-4081 feuille 8 (ST4081S.PDF, sha256 935c4dd9), porte P8019 ; feuille 19, CMAP = VMAPB/SMAPB
        // seulement. [D] gstmcu.v @ 4a6db7cc, latence 0 mesurée (Vste_tb --dtack). [D] Hatari
        // Video_Sync_WriteByte @ f0736b24 n'aligne pas non plus. STE ; le GLUE du ST reste sans netlist.
        case 0xFF820A:
            if (bus_.machine != MachineType::Tt) recordSyncWrite(false, v);
            sync = v; return;
        // Compteur vidéo $FF8205/07/09 inscriptible sur STE. [B] STE Developer Addendum, 25 mai 1989,
        // p. PDF 7 : « Now read/write ». ST : lecture seule, [B] Engineering Hardware Specification du
        // 7 janvier 1986, p. PDF 29. [B] Manuel TT §V : RO.
        case 0xFF8205: case 0xFF8207: case 0xFF8209:
            if (ste) writeVideoCounterByte(addr, v);
            return;
        // [B] Atari TT030 Hardware Reference Manual § V : les trois bits bas
        // de $FF820D sont nuls sur TT. Le STE impose un alignement pair :
        // [B] ST-4081 feuille 12, pas de bascule pour le bit 0, relu à 0 (PC026).
        case 0xFF820D:
            if (ste || cpu030) {
                const uint32_t mask = bus_.machine == MachineType::Tt ? 0xF8u : 0xFEu;
                videoBase = (videoBase & 0xFFFF00) | (uint32_t(v) & mask);
                vc_.baseWritten(videoBase);
            }
            return;
        // Largeur de ligne STE $FF820F — port Video_LineWidth_WriteByte : applicable
        // IMMÉDIATEMENT si le Display-Enable de la ligne courante n'est pas terminé
        // (ou faisceau hors zone affichée) ; sinon DIFFÉRÉ à la fin de la ligne
        // (NewLineWidth, cf. endVideoLine). Étalon : Pacemaker (bump mapping).
        // [B] STE Developer Addendum, 1989, p. PDF 9 : l'écrire avant que la lecture de la ligne
        // affichée soit finie suffit. Le cycle limite, lui, n'y est pas (cf. ci-dessous).
        case 0xFF820F:
            if (ste) {
                commitLinesBeforeBeam();
                int line = 0, cyc = 0;
                const Geometry g = geometry();
                const bool active = beamPos(line, cyc) && beamLineActive(line);
                // [D] Hatari Video_LineWidth_WriteByte @ f0736b24 : fin de DE de CETTE ligne.
                const int deEnd = !glue_.syncWrites.empty() && line < static_cast<int>(glue_.lines.size())
                                ? glue_.lines[line].displayEndCycle : g.lineEndCycle;
                // Le modèle prend l'écriture jusqu'à 8 cycles avant cette limite. [D] gstmcu @ 4a6db7cc + fx68k @ 0602ee46,
                // tools/run_stcpu_raster.py --kind offset : 64 dates sur 64 identiques au pixel, 62 sans ce retrait ;
                // Pacemaker, More or Less Zero et Double Rez Trouble inchangées.
                if (!active || cyc - 8 <= deEnd) { lineWidth = v; newLineWidth_ = -1; }
                else                                  { newLineWidth_ = v; }
            }
            return;
        case 0xFF8260:
            if (bus_.machine == MachineType::Tt) {
                mode = static_cast<Mode>(v & 3);
                shifterRes_ = v & 3;
                return;
            }
            syncCpuBus(); recordSyncWrite(true, v); mode = static_cast<Mode>(v & 0x3);
            // V2 res-switch : une écriture hi-res ($8260 bit1) peut raccourcir la ligne
            // courante (la Machine vérifie qu'elle est précoce). Cf. setHblShorten.
            if ((v & 0x3) == 2 && hblShorten_) hblShorten_();
            // Le Shifter reçoit la MÊME valeur : en octet comme en mot, il lit les bits
            // 8-9 du bus, c.-à-d. l'octet adressé à $FF8260 (Video_Res_WriteByte).
            writeShifterRes(v & 0x3);
            return;  // résolution (+ bordures + wait state bus)
        // Alias $FF8261 : résolution du SHIFTER SEUL, la Glue n'est pas touchée (ni
        // timings ni bordures — [D] ioMemTabST.c:71 @ f0736b24 / [D] ioMemTabSTE.c:120 @ f0736b24). Seul un accès
        // OCTET compte : dans un move.w vers $FF8260, l'octet bas qui « tombe » ici
        // est ignoré par le Shifter (il lit D8-D9 = l'octet de $FF8260, déjà traité
        // ci-dessus). move.b #x,$FF8261 duplique x sur D8-D15 → Shifter = x.
        case 0xFF8261:
            if (bus_.ioAccessWidth() == 1) { syncCpuBus(); writeShifterRes(v & 0x3); }
            return;
        // Scroll fin horizontal STE. Deux registres dans deux puces :
        //  • le DÉCALAGE (4 bits) vit dans le Shifter, et toute écriture le pose, en $FF8264
        //    comme en $FF8265 (le 68000 recopie un octet sur D0-D7, que lit le Shifter :
        //    [D] gstshifter.v:160 @ a00deb5b, A=$32 → MDOUT[3:0]) ;
        //  • NOSCROLL vit dans le GST MCU et décide du PREFETCH (affichage avancé de 16 px).
        //    [B] ST-4081 feuille 3 (ST4081S.PDF, sha256 935c4dd9), porte P3051 : SCRLSEL =
        //    $FF8264-5 ET ILDS. Feuille 10, latch LHS PA017 : G = SCRLSEL, D = NOR4(ID3..ID0).
        //    [D] gstmcu.v:233,340 @ 4a6db7cc, hdegen.v:69-70. Seul un accès qui active LDS
        //    ($FF8265 en octet, ou $FF8264 en mot, dont le Bus livre l'octet bas ici) le change :
        //    NOSCROLL = (octet bas & $0F) == 0. Un octet en $FF8264 ne touche que le décalage.
        // D'où, sans aucune fenêtre de temps : décalage > 0 et NOSCROLL = 0 → scroll avec
        // prefetch ; décalage > 0 et NOSCROLL = 1 → sans prefetch (304 px, cf. renderLine) ;
        // décalage = 0 et NOSCROLL = 0 → le latch 336 px, qui dure jusqu'au prochain accès LDS.
        // ⚠ [D] Hatari Video_HorScroll_Write (video.c:5876 @ f0736b24) ne pose le latch 336 que
        // si $FF8264 = 0 suit $FF8265 > 0 de 40 cycles au plus, dans la même VBL, et fait
        // d'un octet $FF8264 > 0 un scroll sans prefetch quel que soit $FF8265 : la netlist
        // prime. Banc fx68k + GSTMCU (écart de 48 et 100 cycles) : 62 913 px faux avant, une
        // seule ligne (celle de l'écriture) après. Les logiciels réels relevés (Obsession,
        // Pacemaker : move.w #1,$8264 puis clr.b $8264, 16 à 20 cycles) restent identiques.
        // Une LECTURE active aussi SCRLSEL (pas de R/W dans P3051) : NOSCROLL prend ce que le
        // Shifter pose sur D0-D3, cf. read8. [D] Steem SSE 4.2.1 ior.cpp:132 @ SVN r1514 : idem.
        // Calendrier (port Video_HorScroll_Write) : applicable IMMÉDIATEMENT si l'affichage de
        // la ligne courante n'a pas commencé (cycle ≤ HDE_On, ou faisceau hors zone affichée) ;
        // sinon DIFFÉRÉ à la fin de la ligne (NewHWScrollCount, cf. endVideoLine).
        // ST : pas de registre ; zone void sans wait state, en écriture comme en lecture
        // ([D] ioMemTabST.c:72 @ f0736b24, IoMem_VoidWrite). [F] ST sans netlist de la GLUE.
        case 0xFF8264: case 0xFF8265:
            if (!ste) NEOST_F("shifter.st_8264_void_a");
            if (ste) {
                syncCpuBus();
                commitLinesBeforeBeam();
                const uint8_t sc  = v & 0x0F;
                const bool    lds = (addr == 0xFF8265);
                // $FF8264 : mémorise l'octet BRUT pour la relecture (Hatari laisse
                // IoMem tel quel — la lecture n'est pas interceptée, [D] video.c:5846 @ f0736b24).
                if (!lds) hwScrollReg8264_ = v;
                // Moitié haute d'un mot : le Shifter ne lit que D0-D3, la moitié basse suit.
                if (!lds && bus_.ioAccessWidth() != 1) return;
                if (lds) noscroll_ = (sc == 0);
                if (liveFrameClock_) {
                    const int64_t now = liveFrameClock_();
                    if (now >= 0 && now <= INT32_MAX) scrollDates_.push_back({ static_cast<int32_t>(now), sc });
                }
                // Codage d'Hatari gardé là où les modèles s'accordent : prefetch = 1 après
                // $FF8265, même à 0 ; latch 336 = prefetch 0 + drapeau.
                const bool prefetch = lds || (!noscroll_ && sc != 0);
                const bool add16    = !noscroll_ && sc == 0;
                int line = 0, cyc = 0;
                const Geometry g = geometry();
                const bool active = beamPos(line, cyc) && beamLineActive(line);
                if (!active || cyc <= g.lineStartCycle) {
                    hwScrollCount = sc; hwScrollPrefetch = prefetch; newHwScrollCount_ = -1;
                    steBorderFlag_ = add16;
                } else {
                    NEOST_F("shifter.scroll_write_mid_de");
                    newHwScrollCount_ = sc; newHwScrollPrefetch_ = prefetch;
                    newSteBorderFlag_ = add16;
                    // Le décalage, lui, change aussitôt dans le Shifter : [D] gstshifter.v:160 @ 4a6db7cc
                    // (pixel_offset, bascule D au front de fin d'écriture) lu sans latch par
                    // shifted_color_index (:296-299). Banc fx68k + GSTMCU (run_stcpu_raster.py --kind
                    // scroll) : le reste de la ligne glisse ; 60 dates sur 64 identiques au pixel, datées
                    // comme la palette sans réglage (21 sur 64 avant). Hatari ([D] video.c:5876 @ f0736b24,
                    // Video_HorScroll_Write) attend la ligne suivante, comme NeoST avant le 2026-11-12.
                    // Aucun logiciel connu n'écrit ce registre en plein DE. [F] Tranché par : une
                    // capture sur STE.
                    if (liveFrameClock_) {
                        const int64_t fc = liveFrameClock_();
                        if (fc >= 0 && fc <= INT32_MAX)
                            scrollWrites_.push_back({ static_cast<int32_t>(fc), sc });
                    }
                }
            }
            return;
        default: break;
    }
    if (addr >= 0xFF8240 && addr < 0xFF8260) {
        syncCpuBus();          // wait state bus 4 cycles AVANT de dater l'écriture
        const int i = (addr - 0xFF8240) / 2;
        uint16_t col;
        if (bus_.ioAccessWidth() == 1) {
            // Quirk matériel (port Video_ColorReg_WriteWord) : sur une écriture
            // OCTET, le 68000 pose l'octet sur les DEUX moitiés du bus de données
            // et le Shifter latche le MOT entier → l'octet est dupliqué, que
            // l'adresse soit paire ou impaire (move.b #$07,$FF8240 → couleur $707).
            col = uint16_t((uint16_t(v) << 8) | v);
        } else {
            // Écriture mot/long : le bus la découpe en deux write8 (big-endian).
            col = (addr & 1) ? uint16_t((palette[i] & 0xFF00) | v)
                             : uint16_t((palette[i] & 0x00FF) | (uint16_t(v) << 8));
        }
        // La couleur est STOCKÉE masquée — palette ST 512 couleurs ($777) ou STE
        // 4096 ($FFF) : des jeux écrivent $FFFF et RELISENT pour détecter le STE.
        // [B] Trois bits par couleur sur ST : Engineering Hardware Specification du 7 janvier 1986,
        // p. PDF 10 et 29 ; quatre sur STE, le bit faible au-dessus des trois anciens : STE Developer Addendum,
        // p. PDF 7. Bits 3, 7 et 11 relus sur ST : non garantis (« always mask out unused field bits »,
        // p. PDF 29) ; [D] Hatari video.c:5578-5592 @ 36a8acf0 y met du hasard si le PC est en RAM, NeoST 0.
        palette[i] = col & (ste ? 0x0FFF : 0x0777);
        recordColorWrite(i);   // spec512 : date l'écriture au cycle ALIGNÉ (palette intra-ligne)
    }
    // Tout autre registre nouvellement routé mais non géré ($FF8266-$FF827F) :
    // écriture sans effet (no-op), comme les zones « void » du shifter.
}
