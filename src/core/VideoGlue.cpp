// =============================================================================
//  VideoGlue.cpp — la MACHINE À ÉTATS du GLUE vidéo (chantier A32, 2026-08-28).
//
//  Rôle 2 des six que portait Shifter.cpp : décider, ligne par ligne, où commence
//  et où finit le display-enable, quelles bordures sont retirées, et où tombe le
//  tic Timer B. C'est le port de Video_Update_Glue_State / Video_WriteToGlueRes
//  (Hatari video.c) — le cœur des tricks d'overscan.
//
//  Ces méthodes restent MEMBRES de Shifter : elles partagent son état par-ligne
//  (glue_.lines, glue_.lineStart, liveGlue*). Les séparer en une classe demande
//  d'abord de trancher qui possède cet état — c'est la suite du chantier, écrite
//  au TODO. Ce que ce fichier apporte tout de suite : on ouvre VideoGlue.cpp pour
//  une bordure, VideoCounter.cpp pour $FF8205/07/09, Shifter.cpp pour un pixel.
//
//  Les CONSTANTES et la table de timings vivent dans core/VideoGlue.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/ShifterInternal.hpp"
#include "util/Env.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "core/VideoGlue.hpp"
#include "core/Shifter.hpp"
#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

// Lue une fois : chaque écriture de synchro passe par ici (cf. Env.hpp).
static bool syncTraceEnv() {
    static const bool on = neost::env::get("NEOST_SYNC_TRACE") != nullptr;
    return on;
}

// Wakeup state STF tranché (WS3, NEOST_WS pour A/B) — exposé à Machine pour la
// position de l'IRQ HBL (cpl−4 en WS1, cpl sinon) et la VBL STF (60/64).
void Shifter::setWakeState(int ws) {
    if (ws >= 1 && ws <= 4) glue_.wakeState = ws;
}

// Avance la machine Glue LIVE jusqu'à la ligne `targetLine` incluse : startHBL sur
// les lignes nouvellement atteintes + consommation des écritures freq/res déjà
// enregistrées, en ordre chronologique — exactement la boucle de replayGlue, mais
// au fil de la trame (les écritures arrivent triées : recordSyncWrite est daté live).
// Position ABSOLUE (cycle trame) du tic Timer B de la ligne `line`, sur la grille
// RÉELLE des débuts de ligne (glue_.lineStart, canal NEOST_LINELEN_ATTR) quand elle est
// disponible — la même échelle que la lecture du compteur $8209. Renvoie -1 si la
// trame n'a pas de grille réelle (pas d'écritures freq/res, LINELEN off…) : la
// Machine retombe alors sur la planification nominale historique. Sans cette
// échelle, le balayage per-line de Closure (lignes 508) décalait le callback : aux
// phases défavorables il tombait AVANT l'écriture 60 Hz@374 → tic à la position
// par défaut (400) au lieu du DE réel (488) — 2 phases sur 5, mesuré vs oracle.
int64_t Shifter::timerBFrameCycleForLine(int line, bool startOfLine) {
    if (nativeTiming()) return -1;
    const bool lineLen = lineLenAttrEnv();
    static const bool dbg = neost::env::get("NEOST_TBGRID_DIAG") != nullptr;
    if (!lineLen || frameMode_ == Mode::High || glue_.syncWrites.empty()
        || line < 0 || static_cast<std::size_t>(line) >= glue_.lineStart.size()) {
        if (dbg) neost::log::err("[TBG] line=%d -1 (ll=%d hi=%d sw=%zu sz=%zu)\n",
                                 line, lineLen ? 1 : 0, frameMode_ == Mode::High ? 1 : 0,
                                 glue_.syncWrites.size(), glue_.lineStart.size());
        return -1;
    }
    const int pos = timerBPosForLine(line, startOfLine);   // fait le catch-up jusqu'à `line`
    if (glue_.liveLine < line) {                            // grille pas encore construite
        if (dbg) neost::log::err("[TBG] line=%d -1 (glueLine=%d)\n", line, glue_.liveLine);
        return -1;
    }
    if (dbg) neost::log::err("[TBG] line=%d pos=%d start=%lld -> %lld (nominal %lld)\n",
                             line, pos, (long long)glue_.lineStart[line],
                             (long long)(glue_.lineStart[line] + pos),
                             (long long)(static_cast<int64_t>(line) * geometry().cyclesPerLine + pos));
    return glue_.lineStart[static_cast<std::size_t>(line)] + pos;
}

// Cf. la déclaration (Shifter.hpp) : position du tic Timer B pour UNE ligne, DE
// réel de la machine Glue compris — port de Video_TimerB_GetPosFromDE appliqué à
// ShifterLines[n]. Hors trame à écritures freq/res : défaut global historique.
int Shifter::timerBPosForLine(int line, bool startOfLine) {
    if (videlGrid()) {   // Falcon : DE de la ligne latchée (Videl::startLine)
        const Videl::LineTiming lt = videlLine(line);
        return startOfLine ? lt.deStart : lt.deEnd;
    }
    if (nativeTiming()) return timerBLinePos(startOfLine);
    if (frameMode_ != Mode::High && !glue_.syncWrites.empty()
        && line >= 0 && static_cast<std::size_t>(line) + 1 < glue_.lines.size()) {
        glue_.liveGlueCatchUp(line);
        const GlueLine& L = glue_.lines[static_cast<std::size_t>(line)];
        if (L.displayStartCycle >= 0 && L.displayEndCycle > 0
            && !(L.borderMask & glue::NO_DE)) {
            constexpr int kOffset = 24;      // TIMERB_VIDEO_CYCLE_OFFSET
            return (startOfLine ? L.displayStartCycle : L.displayEndCycle) + kOffset;
        }
    }
    return timerBLinePos(startOfLine);
}

// Longueur de ligne IMPLIQUÉE par l'état freq/res au début d'une ligne — ce que
// Video_StartHBL pose dans nCyclesPerLine chez Hatari, ligne après ligne, écriture
// ou pas. Chantier V3 (2026-09-01) : jusqu'ici, sous NEOST_LINELEN_ATTR, la longueur
// retombait à cpl à CHAQUE ligne et n'était corrigée que par un « Freq_match » tombant
// SUR la ligne ; 140 lignes de 60 Hz sans écriture restaient donc à 512 et la grille
// réelle ne dérivait jamais — le verrou ne pouvait pas produire l'effet pour lequel
// il existe (mesuré sur l'exhibiteur make_freqswitch_test.py : le cycle bougeait de
// 4, la ligne jamais, alors qu'Hatari attribuait 1 à 2 lignes plus loin).
static inline int glueLineLenFor(int freqHz) {
    return (freqHz == 71) ? glue::CyclesLine_Hi
         : (freqHz == 60) ? glue::CyclesLine_60 : glue::CyclesLine_50;
}

void VideoGlue::liveGlueCatchUp(int targetLine) {
    if (frame.mode == kHigh || lines.size() < 2) return;
    const int maxLine = static_cast<int>(lines.size()) - 2;
    if (targetLine > maxLine) targetLine = maxLine;
    const int cpl = frame.geo.cyclesPerLine;
    // NEOST_LINELEN_ATTR : attribution des écritures à la grille RÉELLE (échelle des
    // débuts de ligne lineStart, alimentée à chaque avance de ligne ;
    // longueur courante déplacée par les « Freq_match » via cyclesLine).
    const bool lineLen = lineLenAttrEnv();
    for (;;) {
        // Écriture en attente sur une ligne déjà initialisée → consommer AVANT
        // d'avancer (elle conditionne res/freq des lignes suivantes).
        if (liveWi < syncWrites.size()) {
            const SyncWrite& w = syncWrites[liveWi];
            int wl; int lc;
            if (lineLen) {
                // Ligne = position dans l'échelle réelle (recherche descendante
                // depuis la ligne courante — les écritures arrivent quasi triées).
                wl = liveLine < 0 ? 0 : liveLine;
                while (wl > 0 && w.frameCycle < lineStart[wl]) --wl;
                // L'écriture est-elle au-delà de la fin de la ligne courante ?
                // (fin = start + longueur courante) → il faut d'abord avancer.
                if (wl == liveLine && liveLine >= 0
                    && w.frameCycle >= lineStart[wl] + liveLen && liveLine < targetLine) {
                    wl = liveLine + 1;   // force l'avance ci-dessous
                }
                lc = static_cast<int>(w.frameCycle - lineStart[wl]);
            } else {
                wl = static_cast<int>(w.frameCycle / cpl);
                lc = static_cast<int>(w.frameCycle % cpl);
            }
            if (wl > maxLine) { wl = maxLine; if (!lineLen) lc = static_cast<int>(w.frameCycle % cpl); }
            if (wl <= liveLine) {
                const int startedRes = liveRes, startedFreq50 = liveFreq50;   // diag [GLUR]
                if (w.isRes) liveRes    = w.val & 0x03;
                else         liveFreq50 = (w.val & 0x02) ? 1 : 0;
                // La GLUE ne décode que le bit 1 de $FF8260 : res 3 = haute
                // résolution pour elle (Hatari Video_Update_Glue_State,
                // « IoMem[0xff8260] & 2 » — trick « stop the shifter » Troed/Sync).
                const int freqHz = (liveRes & 0x02) ? 71 : (liveFreq50 ? 50 : 60);
                // DIAG (NEOST_GLUE_DIAG) : chaque écriture appliquée à la Glue, avec
                // sa datation ligne/cycle et le masque résultant — à diff'er contre
                // Hatari `video_border_h` (les « detect ... » de Video_Update_Glue_State).
                static const bool glueDiag = neost::env::get("NEOST_GLUE_DIAG") != nullptr;
                // Une requête Timer B peut avoir préparé N+1 (startHBL) AVANT les
                // dernières écritures de N. [D] Hatari video.c:3541-3600 @ f0736b24 :
                // Video_StartHBL ne s'exécute qu'à la vraie HBL, donc APRÈS elles, avec
                // la res/freq qu'elles laissent. Écriture tardive de N = liveLine − 1 :
                // rendre à N+1 son état d'avant l'initialisation prématurée, appliquer
                // l'écriture (elle peut pré-positionner N+1 : retrait gauche, ligne
                // blanche), puis refaire l'initialisation dans l'ordre d'Hatari.
                // Cas : menu Pompey Pirates n° 1 v2 (LGD CD, PP_001V2) — retrait bas
                // en 60 Hz à 262/492, haute résolution à 262/508 : N+1 démarré en
                // « 60 Hz basse » gardait left+2 sous le retrait gauche → 232 octets,
                // tout le bas de l'écran décalé d'un mot (plans permutés).
                const bool restart = wl == liveLine - 1 && preStartLine == liveLine;
                if (restart) lines[liveLine] = preStart;
                updateGlueState(wl, lc, w.isRes, freqHz, (startedRes & 0x02) != 0);
                if (restart) {
                    if (glueDiag)
                        neost::log::err("[GLUR] line=%d restart after late write line=%d cyc=%d %s"
                                        " (startHBL was res=%d freq50=%d)\n", liveLine, wl, lc,
                                        w.isRes ? "res" : "sync", startedRes, startedFreq50);
                    preStart = lines[liveLine];
                    // Décode de Video_StartHBL, comme à l'avance ci-dessous.
                    const int hzStart = ((liveRes & 0x03) == 0x02) ? 71 : (liveFreq50 ? 50 : 60);
                    startHBL(liveLine, liveRes, hzStart);
                    if (lineLen) liveLen = glueLineLenFor(hzStart);   // nCyclesPerLine de la HBL
                } else if (wl < liveLine && lines[wl + 1].displayStartCycle < 0) {
                    // Plusieurs lignes d'avance : seul le départ annulé se répare.
                    // Régression : shforstv, ligne BLANK + RIGHT_OFF comptée 160 au
                    // lieu de 204 octets ; tous les plans suivants étaient décalés.
                    startHBL(wl + 1, liveRes,
                             liveRes == 2 ? 71 : (liveFreq50 ? 50 : 60));
                }
                // Canal HBL_Pos/nCyclesPerLine → Machine (reprogramme l'IRQ HBL de la
                // ligne et cumule le raccourcissement) — gated NEOST_LINELEN côté Machine.
                if (hblPos > 0 && lineGeom) lineGeom(wl, hblPos, cyclesLine);
                // La longueur de la ligne COURANTE suit le dernier « Freq_match ».
                if (lineLen && wl == liveLine && cyclesLine > 0) liveLen = cyclesLine;
                if (glueDiag)
                    neost::log::err("[GLUP] line=%d cyc=%d %s freq=%d -> mask=%03x de=%d..%d"
                                    " vdeOn=%d vdeOff=%d vo=%02x refresh=%d\n",
                                    wl, lc, w.isRes ? "res" : "sync", freqHz,
                                    lines[wl].borderMask, lines[wl].displayStartCycle,
                                    lines[wl].displayEndCycle,
                                    vdeOn, vdeOff, vOverscan, screenRefreshRate);
                ++liveWi;
                continue;
            }
        }
        if (liveLine >= targetLine) break;
        // Avance d'une ligne : mémorise le début RÉEL de la nouvelle ligne
        // (start précédent + longueur réelle) et repart à la longueur nominale.
        const int64_t prevStart = (liveLine >= 0 && lineLen) ? lineStart[liveLine] : 0;
        // DIAG (NEOST_LLEN_DUMP=1) : longueur RÉELLE de la ligne qui se termine —
        // à diff'er contre les « HBL n start= » d'Hatari (--trace video_hbl).
        static const bool llenDump = neost::env::get("NEOST_LLEN_DUMP") != nullptr;
        if (llenDump && lineLen && liveLine >= 0 && liveLen != cpl)
            neost::log::err("[LLD] line=%d len=%d\n", liveLine, liveLen);
        ++liveLine;
        if (lineLen) {
            if (static_cast<std::size_t>(liveLine) < lineStart.size())
                lineStart[liveLine] = (liveLine == 0) ? 0 : prevStart + liveLen;
            liveLen = glueLineLenFor(((liveRes & 0x03) == 0x02) ? 71
                                         : (liveFreq50 ? 50 : 60));
        }
        // ⚠ Décode de Video_StartHBL : hi SEULEMENT si (res & 3) == 2 — res 3 suit
        // le bit freq de $FF820A ([D] video.c:3541-3581 @ f0736b24). Le décode « bit 1 = 71 Hz »
        // (res & 2, utilisé par updateGlueState) enverrait une ligne res 3 d'un
        // écran 50 Hz dans la branche 60 Hz (DE 52-372 + left+2/right-2).
        const int freqHz = ((liveRes & 0x03) == 0x02) ? 71 : (liveFreq50 ? 50 : 60);
        if (static_cast<std::size_t>(liveLine) < lines.size()) {
            preStart = lines[liveLine];
            preStartLine = liveLine;
        }
        startHBL(liveLine, liveRes, freqHz);
    }
}


// Video_Update_Glue_State mémorise FreqHz aux quatre comparaisons VBlank ;
// Video_EndHBL applique le résultat à la ligne SUIVANTE (cycle de test fixe502,
// indépendant du wakestate). Le même réducteur sert au compteur live et au rendu.
// [B] STE : ST-4081 rév. A feuille 30, comparateurs 15 et 24 (PU004, PU001), 257 et 307 (PU011, PU008), remise par
//     VSYNC (PU057) ; feuille 29, /BLANK ne sort que de HBLANK et VBLANK (PT062). STF : mêmes lignes,
//     [D] Hatari video.c @ 36a8acf0.
// ⚠ La page OSSC de DHS décrit 308 et 309 comme du fond, mais l'écrit en supposition : docs/HARDWARE_SOURCES.md.
bool VideoGlue::vblankAtLine(int scanline) const {
    if (frame.mode == kHigh) return false;   // CopyScreenLineMono ignore VBlank
    struct Check { int line, cycle, freq; bool signal, vsync; };
    const int restartPos = machineIsSte(*machine) ? 60 : 56;
    const Check checks[] = {{15,502,60,false,false}, {24,502,50,false,false},
                            {257,502,60,true,false}, {260,restartPos,60,true,true},
                            {307,502,50,true,false}, {310,restartPos,50,true,true}};
    // Video_ClearOnVBL appelle ResetShifterTimings à chaque VBL : ON en couleur,
    // OFF en mono, même si tous les checks ON de la trame précédente ont raté.
    bool signal = true;
    const int cpl = frame.geo.cyclesPerLine;
    for (const auto& check : checks) {
        if (scanline < check.line || (!check.vsync && scanline == check.line)) break;
        // VSYNC260 n'est testé que sur une trame60Hz ; VSYNC310 selon le bit
        // freq au restart, quelle que soit la résolution courante ([D] video.c:3280 @ f0736b24).
        if (check.vsync && check.line == 260 && (frame.sync & 2)) continue;
        int64_t start = int64_t(check.line) * cpl;
        int64_t end = start + cpl;
        // Une ligne raccourcie/longue conserve sa position dans la grille V3.
        // En live le HBL a déjà construit le début de la ligne suivante ; le
        // replay conserve cette grille, comme le lecteur du compteur vidéo.
        if (lineLenAttrEnv() && check.line + 1 < static_cast<int>(lineStart.size())
            && lineStart[check.line] > 0) {
            start = lineStart[check.line];
            if (lineStart[check.line + 1] > start) end = lineStart[check.line + 1];
            else end = start + cpl;
        }
        int res = frame.startRes;
        int freq50 = (frame.sync & 2) != 0;
        // ResetShifterTimings initialise les latches par la fréquence de trame
        // (res3 est couleur ici). Après une écriture, Update_Glue_State décode
        // res&2 et res3 devient71Hz pour ces comparateurs, comme chez Hatari.
        int freq = freq50 ? 50 : 60;
        for (const auto& w : syncWrites) {
            if (w.frameCycle >= end || w.frameCycle > start + check.cycle + 1) break;
            // STF : la résolution est latchée un cycle avant la fréquence.
            const int lead = w.isRes && !check.vsync && !machineIsSte(*machine) ? 1 : 0;
            if (w.frameCycle > start + check.cycle + lead) continue;
            if (w.isRes) res = w.val & 3;
            else freq50 = (w.val & 2) != 0;
            freq = (res & 2) ? 71 : (freq50 ? 50 : 60);
        }
        if (check.vsync) freq = freq50 ? 50 : 60;
        if (freq == check.freq) signal = check.signal;
    }
    return signal;
}

int Shifter::glueLineBytes(int scanline) const {
    const int bpl = (frameMode_ == Mode::High) ? 80 : 160;
    // VBlank efface la ligne SANS lecture RAM ni avance pVideoRaster, à la
    // différence d'une ligne BLANK ([D] video.c:4007/4113 @ f0736b24).
    if (glue_.vblankAtLine(scanline)) return 0;
    if (frameMode_ == Mode::High || glue_.syncWrites.empty()) return bpl;
    if (scanline < 0 || scanline + 1 >= static_cast<int>(glue_.lines.size())) return bpl;
    const GlueLine& L = glue_.lines[static_cast<std::size_t>(scanline)];
    if (L.displayStartCycle < 0) return bpl;             // ligne sans état glue calculé
    if (L.borderMask & glue::NO_DE) return 0;            // ligne sans display-enable
    // DE vertical jamais activé de toute la trame : Hatari efface la ligne SANS
    // avancer pVideoRaster ([D] video.c:4007 @ f0736b24) — le compteur reste donc figé sur la base
    // vidéo, ce qu'un programme relit en $FF8205/07/09 pour savoir si son retrait
    // de bordure haute a échoué.
    if (glue_.vOverscan & glue::VO_NO_DE) return 0;
    // Hors de la fenêtre verticale [nStartHBL, nEndHBL + BlankLines) : même branche
    // « total blank line » d'Hatari, qui n'avance pas non plus pVideoRaster
    // ([D] video.c:4007 @ f0736b24). Le garde-fou de commitScanline ne couvrait QUE le cas d'une
    // fenêtre plus LONGUE que curAH_ (bordure basse retirée) car il est imbriqué
    // dans `vc_.lineY >= curAH_` ; une fenêtre plus COURTE — VO_BOTTOM_SHORT_50, un
    // écran 50 Hz qui se termine à la position 60 Hz, soit 29 lignes de moins —
    // laissait le compteur avancer sur des lignes non affichées. On borne ici
    // plutôt que dans la boucle de commit : la CADENCE de capture lineSnap_ reste
    // intacte (c'est elle qui tient les sprites d'Enchanted Land et l'ancre de
    // Lethal Xcess), seul le stride devient nul, comme chez Hatari.
    if (scanline < glue_.vdeOn || scanline >= glue_.vdeOff + glue_.blankLines) return 0;
    if (L.borderMask & glue::LEFT_CUT) return 14;        // DE de 4 à 32, cf. updateGlueState
    if (L.borderMask & glue::LINE_CARRY) return glue::CARRY_LINE_BYTES;
    int bytes = 160;                                     // BORDERBYTES_NORMAL
    const uint32_t bm = L.borderMask;
    const bool leftOff = bm & (glue::LEFT_OFF | glue::LEFT_OFF_MED);
    const bool leftOff2 = bm & (glue::LEFT_OFF_2_STE | glue::LEFT_OFF_2_STE_MED);
    if (leftOff) bytes += 26;                            // BORDERBYTES_LEFT (hi/lo OU hi/med)
    else if (leftOff2) bytes += 20;                      // BORDERBYTES_LEFT_2_STE
    // Écran entier à 60 Hz sur STE : la ligne nominale va de 52 à 372, et les constantes d'Hatari supposent 56 à
    // 376. Les masques de position n'y disent plus l'écart à 160 : un début à 56, une fin à 376 ou une gauche
    // retirée se comptent depuis les fenêtres. [D] gstmcu @ 4a6db7cc, tools/run_glue_sweep.py, passe à 60 Hz :
    // 1024 impulsions de retour à 50 Hz sans écart. [D] Hatari video.c:3932-3941 @ f0736b24 n'annule que
    // LEFT_PLUS_2 et RIGHT_MINUS_2 posés ensemble : un aller-retour par 50 Hz y laisse un masque seul, compté 2 octets.
    const bool whole60 = glue_.screenRefreshRate == 60
                      && (bus_.machine == MachineType::Ste || bus_.machine == MachineType::MegaSte);
    const auto& T60 = glue::timing(bus_.machine, wakestate());
    if (whole60) {
        if (!leftOff && !leftOff2 && L.displayStartCycle == T60.HDE_On_Low_50) bytes -= 2;
    } else if (bm & glue::LEFT_PLUS_2) bytes += 2;
    if (bm & glue::STOP_MIDDLE)        bytes -= whole60 ? 104 : 106;
    else if (whole60 && !(bm & glue::RIGHT_OFF)) {
        if (L.displayEndCycle == T60.HDE_Off_Low_50) { if (!leftOff && !leftOff2) bytes += 2; }
        else if (leftOff || leftOff2) bytes -= 2;
    } else if (!whole60 && (bm & glue::RIGHT_MINUS_2)) bytes -= 2;
    else if (bm & glue::RIGHT_OFF)     bytes += 44;      // BORDERBYTES_RIGHT
    if (bm & glue::RIGHT_OFF_FULL)     bytes += 22;      // BORDERBYTES_RIGHT_FULL
    if (bm & glue::RIGHT_CARRY)        bytes += 2;       // DE jusqu'au cycle 512
    // DIAG (NEOST_GLUE_DIAG) : décision Glue par ligne à tricks — à diff'er contre
    // la trace Hatari `video_res,video_sync` (detect remove/extend border).
    static const bool glueDiag = neost::env::get("NEOST_GLUE_DIAG") != nullptr;
    if (glueDiag && bytes != 160)
        neost::log::err("[GLUE] line=%d mask=%03x de=%d..%d bytes=%d\n",
                        scanline, L.borderMask, L.displayStartCycle, L.displayEndCycle, bytes);
    return bytes;
}

// Datation d'une écriture freq/res (Glue OU Shifter) : cycle trame, −1 si hors
// trame. Port de Video_GetPosition_OnWriteAccess, commun à Video_WriteToGlueRes et
// Video_WriteToShifterRes — même loi de datation pour $FF820A, $FF8260 et $FF8261.
int64_t Shifter::datedResWriteCycle() const {
    if (!liveFrameClock_) return -1;
    int64_t fc = liveFrameClock_();
    if (fc < 0) return -1;
    // Datation par PARITÉ de la position de l'accès dans l'instruction (défaut ;
    // NEOST_SYNC_MODE=0 restaure le « fcRaw + 2 » constant pour l'A/B). Loi Hatari
    // CE (Cycles_GetInternalCycleOnWriteAccess : « currcycle + 4 » = position
    // WinUAE de l'accès + 4) transposée à Moira : pour les accès que Moira place à
    // into ≡ 2 (mod 4) — la classe historique : move Dn,(An)/abs, l'écrasante
    // majorité — l'accès WinUAE est 2 cyc PLUS TÔT → datation = fcRaw + 2
    // (l'ancienne constante, tout le parc calibré inchangé : nocooper oracle 0 px
    // exige start+8 pour les move vers abs.w, into=6 → +2 ✓). Pour into ≡ 0
    // (mod 4) — move An,(An) du classificateur de wakeup state de Closure — Moira
    // place l'accès PILE où WinUAE le date → +0 (l'ancien +2 donnait 56 >
    // Line_Set_Pal 55 → Freq_match refusé → ligne 64 restée 508 → grille −4 →
    // right-off manqué → delta $A2 → verdict 0 → opcode $19C0 illégal → crash).
    // Mesures : 60Hz into=2 : 38+2=40 = oracle ; 50Hz into=4 : 54+0=54 = oracle.
    // Chaîne causale complète → docs/CLOSURE_CHANTIER.md § Cycles 4-5.
    static const int syncMode = [] { const char* s = neost::env::get("NEOST_SYNC_MODE");
                                     return s ? std::atoi(s) : 1; }();
    if (syncMode == 1 && bus_.cpu) {
        fc += (bus_.cpu->cyclesIntoInstr() & 2) ? kSyncWriteOffsetCyc : 0;
    } else {
        fc += kSyncWriteOffsetCyc;
    }
    // DEBUG (NEOST_SYNC_OFF) : offset ADDITIONNEL de datation des écritures freq/res —
    // sert à mesurer un écart systématique de datation CPU↔glue contre l'oracle.
    static const int syncOff = [] { const char* s = neost::env::get("NEOST_SYNC_OFF"); return s ? std::atoi(s) : 0; }();
    fc += syncOff;
    if (fc < 0) fc = 0;
    return fc;
}

void Shifter::recordSyncWrite(bool isRes, uint8_t val) {
    // $FF820A sur STE : le modèle réagit 3 cycles plus tôt que cette date, à la chute d'AS + 5.
    // [D] gstmcu @ 4a6db7cc + fx68k @ 0602ee46, tools/run_glue_sweep.py, tools/run_stcpu_raster.py.
    // NON retenu : avancer de 4 casse des démos écrites sur de vrais STE (DHS More or Less Zero, 77 % de
    // pixels faux à la trame 4000 ; Double Rez Trouble, 10 %). Le logiciel réel prime sur le modèle.
    // [F] Modèle ou table d'Hatari, l'écart reste à expliquer. Tranché par : une capture AS / HSYNC.
    const int64_t fc = datedResWriteCycle();
    if (fc < 0) return;
    // DEBUG (NEOST_SYNC_TRACE) : trace TOUTES les écritures freq/res (ligne/cycle) pour
    // diagnostiquer la détection des retraits de bordure (≠ NEOST_BORDER_TRACE qui n'émet
    // QUE si un trick est déjà armé). Cf. menu Cuddly : retrait bordure basse non détecté.
    if (syncTraceEnv()) {
        const int cpl = geometry().cyclesPerLine;
        neost::log::err("[SYNC] %s val=%02x line=%lld cyc=%lld pc=%06x\n",
            isRes ? "res " : "freq", val, static_cast<long long>(fc / cpl),
            static_cast<long long>(fc % cpl), bus_.cpu ? bus_.cpu->pc() : 0);
    }
    // DIAG (NEOST_WRITE_DIAG) : tranche le modèle de datation. fcRaw = liveFrameClock
    // (avant offset) ; into = cycles BUS écoulés DANS l'instruction au write8 (≈ P+2 si
    // liveFrameClock est LIVE, ≈0 s'il est épinglé au début d'instr). Permet de comparer
    // au modèle Hatari CE (fin d'accès = fcRaw + 2).
    // CONCLU (2026-06-18) : into=2..16 selon l'instr → liveFrameClock est LIVE, capte DÉJÀ
    // la position sous-instr → la datation faithful Hatari-CE = fcRaw+2 CONSTANT (pas
    // par-instruction). Cf. docs/MOIRA_WINUAE_CONVERGENCE.md §7 : datation par-instruction
    // RÉFUTÉE. Le résidu EL = un stabilisateur nop-slide qui ne verrouille pas (videoCounter
    // read daté +10 vs Hatari) + hacks write(+16 ≥+14 loader)/read(+4) co-calibrés → refonte
    // coordonnée, pas la datation d'écriture seule.
    static const bool writeDiag = neost::env::get("NEOST_WRITE_DIAG") != nullptr;
    if (writeDiag && bus_.cpu) {
        const int cpl = geometry().cyclesPerLine;
        const int64_t fcRaw = liveFrameClock_();
        const int64_t into = bus_.cpu->cyclesIntoInstr();
        neost::log::err("[WDIAG] %s val=%02x line=%lld cyc=%lld into=%lld pc=%06x\n",
            isRes ? "res " : "freq", val, static_cast<long long>(fcRaw / cpl),
            static_cast<long long>(fcRaw % cpl), static_cast<long long>(into),
            bus_.cpu->pc());
    }
    // Filtre Hatari « écriture de la même valeur ignorée » : Video_Sync_WriteByte
    // compare Freq = $FF820A & 2 à ShifterFrame.Freq ([D] video.c:3055-3057 @ f0736b24) et
    // Video_WriteToGlueRes compare Res = $FF8260 & 3 à ShifterFrame.Res
    // ([D] video.c:1629-1631 @ f0736b24) AVANT Video_Update_Glue_State — une réécriture
    // redondante n'atteint jamais la machine Glue. Sans ce filtre, réécrire #0
    // dans $FF820A en 60 Hz déclenchait un RIGHT_MINUS_2 parasite (ligne 158
    // octets). Le dernier Freq/Res vu PERSISTE à travers les trames (remis à −1
    // au seul reset, comme ShifterFrame). Restent HORS filtre, comme Hatari : le
    // wait state bus et le stockage du registre (`sync = v` / `mode = ...` dans
    // write8, ≙ IoMem qui garde la valeur) et les traces ci-dessus (≙ LOG_TRACE,
    // émis avant le filtre).
    if (isRes) {
        const int res = val & 0x03;
        if (res == glue_.lastRes) return;                 // même Res → Glue inchangée
        glue_.lastRes = res;
    } else {
        const int freq = val & 0x02;
        if (freq == glue_.lastFreq) return;               // même Freq → Glue inchangée
        glue_.lastFreq = freq;
    }
    glue_.syncWrites.push_back({ static_cast<int32_t>(fc), val, isRes });
    glue_.updateLiveStartHBL(static_cast<int32_t>(fc), isRes, val);   // VDE_On live (retrait haut)
    // Machine Glue LIVE : consomme l'écriture immédiatement (fenêtre DE de la ligne
    // courante à jour pour les lectures $FF8209 qui suivent).
    glue_.liveGlueCatchUp(static_cast<int>(fc / geometry().cyclesPerLine));
}

// Écriture de la résolution CÔTÉ SHIFTER ($FF8260 ou $FF8261) — port de
// Video_WriteToShifterRes ([D] video.c:1888-2006 @ f0736b24). La valeur 3 ARRÊTE le Shifter (il
// n'absorbe plus les mots que le MMU continue de lui livrer). Trick Troed/Sync
// « scroll hard 4 px sans retrait de bordure » (STF) : res=3 posé quand le DE est
// actif (cycle-ligne ≥ 64), retour au cycle-ligne ≥ 72 et au plus 32 cycles après, en
// basse/moyenne → le Shifter a perdu 0..3 mots : toutes les lignes SUIVANTES
// sortent décalées de 0/4/8/12 px à gauche, et le compteur prend −0/−2/−4/−6
// octets en fin de ligne courante. La ligne du stop elle-même n'est pas décalée.
// Positions arrondies au créneau bus de 4 cycles, comme Hatari. ⚠ Hatari (et donc
// NeoST) ne montre pas les pixels noirs pendant l'arrêt et ne garde le décalage que
// pour la trame courante (TODO [D] video.c:1914-1915 @ f0736b24) ; aucune distinction STF/STE n'y
// est faite non plus — le comportement STE du trick n'est pas documenté.
void Shifter::writeShifterRes(uint8_t res) {
    res &= 0x03;
    shifterRes_ = res;                                   // registre (relu par $FF8260/61)
    if (static_cast<int>(res) == lastShifterRes_) return;   // même valeur → rien ([D] video.c:1904 @ f0736b24)
    const int64_t fc  = datedResWriteCycle();
    int line = -1, lineCyc = -1;
    if (fc >= 0) realLinePos(fc, line, lineCyc);
    // Le « ≤ 32 » d'Hatari ne compare que des cycles-LIGNE (ResPosStop_Shifter.
    // LineCycles) : un arrêt posé à la ligne N et levé à la ligne N+1 (des centaines
    // de cycles) passe le test avec une durée négative ou faussement courte, et la
    // normalisation modulo 16 en faisait un décalage −4/−8/−12 px. On exige la MÊME
    // ligne : la durée réelle est alors ≤ 32 cycles, ce que décrit le trick
    // Troed/Sync. ⚠ Divergence assumée : sur une durée négative Hatari réécrit
    // DisplayPixelShift = 0 sur les lignes suivantes (aucun cas du « % 16 » signé ne
    // tombe) ; sur une durée positive trans-ligne il arme un décalage. Le
    // comportement matériel d'un arrêt aussi long n'est pas documenté : on n'arme rien.
    if (lastShifterRes_ == 3 && fc >= 0
        && line == shifterResLine_                       // même ligne (durée réelle)
        && shifterResCyc_ >= 64                          // arrêt posé DE actif
        && lineCyc >= 64 + 8                             // retour ≥ 72 (« au moins 8 cycles » depuis 64)
        && lineCyc - shifterResCyc_ <= 32) {             // et au plus 32
        const int posOld  = (shifterResCyc_ + 3) & ~3;
        const int posNew  = (lineCyc + 3) & ~3;
        const int stopped = posNew - posOld;             // ≥ 0 : même ligne
        int shift = 0, inc = 0;
        switch (stopped % 16) {
            case 4:  inc = -6; shift = -12; break;       // 88 + 16n
            case 0:  inc =  0; shift =   0; break;       // 84 + 16n
            case 12: inc = -2; shift =  -4; break;       // 80 + 16n
            case 8:  inc = -4; shift =  -8; break;       // 76 + 16n
            default: break;
        }
        if (inc != 0) vc_.setStopInc(inc);                // ≙ VideoRasterDelayedInc
        shifterStopLine_  = line;                        // lignes > line décalées
        shifterStopShift_ = shift;
        if (syncTraceEnv())
            neost::log::err("[SYNC] shifter stop line=%d cyc=%d..%d shift=%d inc=%d\n",
                            line, shifterResCyc_, lineCyc, shift, inc);
    }
    // Intervalle « Shifter arrêté » (rendu noir, cf. lineStoppedOver).
    if (res == 3) {
        stopFromFc_ = (fc >= 0) ? fc : 0;
    } else if (lastShifterRes_ == 3 && stopFromFc_ >= 0) {
        lastStopFromFc_ = stopFromFc_;
        lastStopToFc_   = fc;                            // −1 hors trame : ne couvre rien
        stopFromFc_     = -1;
    }
    lastShifterRes_ = res;
    shifterResCyc_  = lineCyc;                           // ≙ ResPosStop_Shifter.LineCycles
    shifterResLine_ = line;                              // ≙ ResPosStop_Shifter.HBL
}

// Datation sur la grille RÉELLE (port de Video_ConvertPosition, [D] video.c:1224 @ f0736b24 :
// LineCycles = FrameCycles − ShifterLines[nHBL].StartCycle) : la machine Glue
// attribue les mêmes écritures freq/res sur l'échelle glue_.lineStart (lignes de 508
// cycles d'un moteur sync-scroll dans une trame 50 Hz…). La grille nominale fc/cpl
// dérivait de 4 cycles par ligne courte : seuils « DE actif » (64/72) évalués à la
// mauvaise position, ligne du stop décalée d'une ligne entière à terme. Sans
// écriture Glue dans la trame, les deux grilles coïncident.
void Shifter::realLinePos(int64_t fc, int& line, int& lineCyc) {
    const int cpl = geometry().cyclesPerLine;
    line    = static_cast<int>(fc / cpl);
    lineCyc = static_cast<int>(fc % cpl);
    if (!lineLenAttrEnv() || frameMode_ == Mode::High || glue_.syncWrites.empty()
        || static_cast<std::size_t>(line) + 2 >= glue_.lineStart.size())
        return;
    glue_.liveGlueCatchUp(line);                               // même rattrapage que recordSyncWrite
    if (glue_.liveLine < 0) return;
    int wl = glue_.liveLine;
    while (wl > 0 && fc < glue_.lineStart[static_cast<std::size_t>(wl)]) --wl;
    int64_t start = glue_.lineStart[static_cast<std::size_t>(wl)];
    // Au-delà de la fin de la ligne Glue courante (grille réelle en avance sur la
    // nominale) : ligne suivante, sans l'initialiser (≙ test nCyclesPerLine de
    // Video_ConvertPosition, HBL pas encore traité).
    if (wl == glue_.liveLine && fc >= start + glue_.liveLen) { ++wl; start += glue_.liveLen; }
    line    = wl;
    lineCyc = static_cast<int>(fc - start);
}

// Ligne « Shifter arrêté » d'après la fenêtre DE de CETTE scanline : noire si un
// arrêt (en cours, ou le dernier terminé) couvre tout [début de ligne + ds, + de).
// L'échantillon de shifterRes_ au commit (HBL, APRÈS le DE) attribuait l'arrêt à la
// mauvaise ligne : posé après la fin du DE de N et levé après celle de N+1, il
// noircissait N (intacte sur le matériel) et laissait N+1 visible. Un arrêt
// partiel (trick Troed/Sync, 8..32 cycles) ne noircit pas la ligne — comme Hatari,
// qui ne montre pas ces pixels (TODO [D] video.c:1914 @ f0736b24).
bool Shifter::lineStoppedOver(int sl) const {
    if (stopFromFc_ < 0 && lastStopFromFc_ < 0) return false;
    const Geometry g = geometry();
    int64_t start = static_cast<int64_t>(sl) * g.cyclesPerLine;
    int ds = g.lineStartCycle, de = g.lineEndCycle;
    if (frameMode_ != Mode::High && !glue_.syncWrites.empty() && sl >= 0 && sl <= glue_.liveLine
        && static_cast<std::size_t>(sl) < glue_.lines.size()) {
        if (lineLenAttrEnv() && static_cast<std::size_t>(sl) < glue_.lineStart.size())
            start = glue_.lineStart[static_cast<std::size_t>(sl)];
        const GlueLine& L = glue_.lines[static_cast<std::size_t>(sl)];
        if (L.displayEndCycle > L.displayStartCycle) { ds = L.displayStartCycle; de = L.displayEndCycle; }
    }
    const int64_t w0 = start + ds, w1 = start + de;
    if (stopFromFc_ >= 0 && stopFromFc_ <= w0) return true;          // arrêt toujours en cours
    return lastStopFromFc_ >= 0 && lastStopFromFc_ <= w0 && lastStopToFc_ >= w1;
}

// Met à jour le VDE_On LIVE du compteur vidéo sur une écriture freq — détection du
// RETRAIT de bordure HAUTE (port du comportement de Hatari Video_Update_Glue_State /
// nStartHBL, video.c ~2895). Sur le vrai matériel, une bascule 60 Hz pendant la
// bordure haute (avant VDE_On 50 Hz = ligne 63) ouvre le haut de l'écran : la 1ʳᵉ
// ligne affichée passe à 34 (VDE_On 60 Hz) et le compteur d'adresse vidéo commence
// donc à monter dès la ligne 34 au lieu de 63. C'est exactement ce dont dépendent les
// boucles d'auto-synchro fullscreen (Cuddly Demo) qui sondent $FF8209 pour se caler.
//
// Modèle (approximation fidèle au RÉSULTAT) : toute bascule 60 Hz dans la bordure haute
// VERROUILLE VDE_On=34 pour la trame — on ne fait que BAISSER (jamais remonter). En
// effet la boucle d'auto-synchro toggle 60→50 Hz à chaque itération ; sur le matériel
// la décision est latchée au passage de la ligne et le 50 Hz qui suit ne la ré-ferme
// pas. Un retrait gauche/droite (sur les lignes AFFICHÉES ≥ 63) ou bas (ligne 262)
// n'entre pas dans la fenêtre [0,63) → non concerné. Un écran 50 Hz ordinaire ne fait
// AUCUNE bascule freq → glue_.liveStartHBL reste 63 (zéro régression). On NE touche QUE
// glue_.liveStartHBL (lu par videoCounter) ; la géométrie de rendu (replayGlue) est inchangée.
void VideoGlue::updateLiveStartHBL(int32_t frameCycle, bool isRes, uint8_t val) {
    if (frame.mode == kHigh) return;            // mono : pas concerné
    if (isRes) return;                               // seules les bascules freq bougent VDE_On ici
    const VideoGeometry g = frame.geo;
    const int line = frameCycle / g.cyclesPerLine;
    constexpr int VDE_On_50 = 63, VDE_On_60 = 34;
    const bool freq60 = !(val & 0x02);               // bit1=0 → 60 Hz
    if (freq60 && line < VDE_On_50 && VDE_On_60 < liveStartHBL)
        liveStartHBL = VDE_On_60;                   // retrait haut verrouillé (sticky)
}

// Scanline affichée d'après la machine Glue LIVE (cf. déclaration).
bool VideoGlue::liveLineDisplayed(int line) {
    if (frame.mode != kHigh && !syncWrites.empty()
        && static_cast<std::size_t>(line) + 1 < lines.size()) {
        liveGlueCatchUp(line);
        // Fenêtre verticale [nStartHBL, nEndHBL + BlankLines) comme Hatari
        // ([D] video.c:3667 @ f0736b24) : les lignes blanches no-sync repoussent la fin d'autant.
        // Le même test d'Hatari exclut aussi la trame sans DE vertical.
        if (vOverscan & glue::VO_NO_DE) return false;
        if (line < vdeOn || line >= vdeOff + blankLines) return false;
        return !(lines[static_cast<std::size_t>(line)].borderMask & glue::NO_DE);
    }
    const VideoGeometry g = frame.geo;                       // fenêtre nominale (zéro trick)
    return line >= g.dispStartLine && line < g.dispStartLine + g.displayLines;
}

// Valeurs par défaut d'une scanline selon res/freq COURANTS au début de la ligne
// (port de Hatari Video_StartHBL). DisplayStartCycle n'est posé que s'il vaut -1
// (une écriture de la ligne précédente a pu le pré-positionner : right-off full).
void VideoGlue::startHBL(int line, int curRes, int freqHz) {
    // ⚠ GARDE DE BORNES. `line` vient soit du curseur live liveLine (restauré
    // d'un save-state), soit de la boucle de replay bornée par lpf — deux valeurs
    // qu'un fichier forgé désynchronise de lines. Sans cette garde, le
    // « L.borderMask |= … » ci-dessous est un read-modify-write à un offset
    // arbitraire du tas (12 octets par unité), répété sur toute la plage rattrapée.
    if (line < 0 || static_cast<std::size_t>(line) >= lines.size()) return;
    const glue::Timing& T = glue::timing(*machine, wakeState);
    GlueLine& L = lines[line];
    if (L.borderMask & glue::LINE_CARRY) return;         // fenêtre déjà posée par la ligne d'avant
    if (curRes == 2) {                                   // haute résolution (71 Hz)
        if (L.displayStartCycle == -1) L.displayStartCycle = T.HDE_On_Hi;   // 4 (+inc)
        L.displayEndCycle = T.HDE_Off_Hi;                // 164 (+inc)
        if (screenRefreshRate != 71) {                 // ligne hi dans écran non-71 → retrait gauche par défaut
            L.borderMask |= glue::LEFT_OFF;
            L.displayPixelShift = -4;
        }
    } else if (freqHz == 50) {
        if (L.displayStartCycle == -1) L.displayStartCycle = T.HDE_On_Low_50;  // 56 (+inc)
        L.displayEndCycle = T.HDE_Off_Low_50;            // 376 (+inc)
    } else {                                             // 60 Hz
        if (L.displayStartCycle == -1) L.displayStartCycle = T.HDE_On_Low_60;  // 52 (+inc)
        L.displayEndCycle = T.HDE_Off_Low_60;            // 372 (+inc)
        if (screenRefreshRate == 50)                   // ligne 60 Hz dans écran 50 Hz → left+2/right-2
            L.borderMask |= (glue::LEFT_PLUS_2 | glue::RIGHT_MINUS_2);
    }
}

// Port FIDÈLE de Video_Update_Glue_State (chemins STF ET STE — [D] video.c:2214 @ f0736b24) :
// applique une écriture freq/res au cycle `lineCycles` de la scanline `line`. Met à
// jour la GlueLine (DE start/end, BorderMask, PixelShift), les lignes voisines
// (right-off full), et les bordures haut/bas (startHBL/endHBL +
// vOverscan). La PHASE 1 (freq avant DE_start) diffère par machine (le GST MCU
// STE teste les positions de PRELOAD du MMU) ; les phases 2/3 sont communes.
void VideoGlue::updateGlueState(int line, int lineCycles, bool writeToRes, int freqHz, bool wasHi) {
    using namespace glue;
    const bool  ste = machineIsSte(*machine);
    const Timing& T = timing(*machine, wakeState);
    // Positions de la table machine (shadowent les noms du namespace : le corps
    // reste la transcription ligne-à-ligne de video.c).
    const int HDE_On_Hi         = T.HDE_On_Hi;
    const int HBlank_Off_Low_60 = T.HBlank_Off_Low_60;
    const int HBlank_Off_Low_50 = T.HBlank_Off_Low_50;
    const int HDE_On_Low_60     = T.HDE_On_Low_60;
    const int Line_Set_Pal      = T.Line_Set_Pal;
    const int HDE_On_Low_50     = T.HDE_On_Low_50;
    const int HDE_Off_Hi        = T.HDE_Off_Hi;
    const int HDE_Off_Low_60    = T.HDE_Off_Low_60;
    const int HDE_Off_Low_50    = T.HDE_Off_Low_50;
    const int HSync_On_Off_Low  = T.HSync_On_Off_Low;
    const int HSync_Off_Off_Low = T.HSync_Off_Off_Low;
    const int RemoveTopBorder_Pos    = T.RemoveTopBorder_Pos;
    const int RemoveBottomBorder_Pos = T.RemoveBottomBorder_Pos;
    const int Hbl_Pos_Hi     = T.Hbl_Pos_Hi;
    const int Hbl_Pos_Low_60 = T.Hbl_Pos_Low_60;
    const int Hbl_Pos_Low_50 = T.Hbl_Pos_Low_50;

    // GLUE STF latche la res 1 cyc avant la freq — PAS le GST MCU du STE
    // ([D] video.c:2239-2240 @ f0736b24 : « this is not the case for the STE GST MCU »).
    if (writeToRes && !ste) lineCycles--;

    GlueLine& GL = lines[line];
    int DE_start = GL.displayStartCycle;
    int DE_end   = GL.displayEndCycle;
    uint32_t BorderMask = GL.borderMask;
    // Ligne prolongée par un HSYNC manqué : ljbk n'y trouve aucune bascule qui agisse, hors 60 Hz en tout début (254 octets) et
    // la répétition de la même bascule, tous deux non portés, cf. TODO « HSYNC manqué ». Seules les bordures haute et basse suivent.
    const bool carried = (BorderMask & LINE_CARRY) != 0;
    bool Freq_match_found = carried;
    const int cpl = frame.geo.cyclesPerLine;
    // Canal HBL_Pos/nCyclesPerLine (video.c 2231-2232 + application 2849-2877) :
    // posé par les branches « Freq_match » de phase 1 ci-dessous, lu par l'appelant
    // (liveGlueCatchUp → Machine, replayGlue → attribution) après chaque écriture.
    hblPos     = -1;
    cyclesLine = -1;

    // ===== Phase 1 : valeur de Freq AVANT DE_start — PAR MACHINE =====
    // [A] rapporté : ljbk, son STF dans deux états de réveil, et MiggyMog, STE (Atari-Forum t=9527, 2006, p76101,
    // p76139, p79151 et p79880). Lignes de 162 et de 0 octet : 90 verdicts sur 90 (tools/check_ljbk_lines.py), qui
    // bornent HDE_On_Low_60, Line_Set_Pal et HDE_On_Low_50 à deux cycles près en WS2, en WS3 et sur STE.
    if (carried) {
    } else if (!ste) {
    // ----- STF (video.c 2244-2438) -----
    if (freqHz == 71 && lineCycles <= HDE_On_Hi) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) {
            DE_start = HDE_On_Hi; DE_end = HDE_Off_Hi;
            BorderMask |= LEFT_OFF; GL.displayPixelShift = -4;
            BorderMask &= ~LEFT_PLUS_2;
        }
    } else if (freqHz == 71 && lineCycles <= HBlank_Off_Low_50) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Hi; BorderMask |= (BLANK | NO_DE); }
        BorderMask &= ~LEFT_PLUS_2;
    } else if (freqHz == 71 && lineCycles <= HDE_On_Low_50) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Hi; BorderMask |= NO_DE; }
        BorderMask &= ~LEFT_PLUS_2;
    } else if (freqHz != 71) {
        if (lineCycles <= HDE_On_Hi && (BorderMask & LEFT_OFF)) {
            if (freqHz == 50) DE_start = HDE_On_Low_50;
            else { DE_start = HDE_On_Low_60; BorderMask |= LEFT_PLUS_2; }
            BorderMask &= ~LEFT_OFF; GL.displayPixelShift = 0;
        }
        if (lineCycles <= HBlank_Off_Low_50 && (BorderMask & (BLANK | NO_DE)) && !(BorderMask & NO_COUNT)) {
            BorderMask &= ~(BLANK | NO_DE);
        } else if (lineCycles <= HDE_On_Low_50 && (BorderMask & NO_DE) && !(BorderMask & BLANK) && !(BorderMask & NO_COUNT)) {
            BorderMask &= ~NO_DE;
        }
    }

    // Ligne 50 Hz qui continue en 60 Hz (et réciproque) — video.c 2342-2421
    if (freqHz == 60 && lineCycles < Line_Set_Pal) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_60; cyclesLine = CyclesLine_60;
        if (!(BorderMask & NO_DE)) {
            if (DE_start > 0) { DE_end = HDE_Off_Low_60; BorderMask |= RIGHT_MINUS_2; }
            if (lineCycles > HBlank_Off_Low_60 && lineCycles <= HBlank_Off_Low_50) BorderMask |= BLANK;
            if (DE_start == HDE_On_Low_50) { DE_start = HDE_On_Low_60; BorderMask |= LEFT_PLUS_2; }
        }
    } else if (freqHz == 50 && lineCycles <= HDE_On_Low_60) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_50; cyclesLine = CyclesLine_50;
        if (!(BorderMask & NO_DE)) {
            DE_end = HDE_Off_Low_50;
            BorderMask &= ~RIGHT_MINUS_2;
            if (DE_start == HDE_On_Low_60) { DE_start = HDE_On_Low_50; BorderMask &= ~LEFT_PLUS_2; }
        }
    } else if (freqHz == 50 && lineCycles <= Line_Set_Pal) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_50; cyclesLine = CyclesLine_50;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Low_50; BorderMask &= ~RIGHT_MINUS_2; }
    }

    if (freqHz == 60 && lineCycles > HDE_On_Low_60 && lineCycles <= HDE_On_Low_50 && !(BorderMask & NO_DE)) {
        Freq_match_found = true;
        if (DE_start == HDE_On_Low_50) { DE_start = 0; DE_end = 0; BorderMask |= NO_DE; }
    }
    } else {
    // ----- STE (video.c 2444-2651) : le GST MCU teste les positions de PRELOAD
    // du MMU (le shifter commence à charger 16 cyc avant DE : 36/40 au lieu des
    // fenêtres 52/56 du STF) et offre le retrait gauche COURT (LEFT_OFF_2_STE :
    // hi→lo repassé PILE au cycle 4 → +20 octets, écran décalé de 8 px). -----
    // Haute résolution posée à 4 : trop tard pour retirer la bordure gauche, contrairement à ce
    // que permet le STF. [D] gstmcu @ 4a6db7cc, tools/run_glue_sweep.py : ligne normale.
    // [D] Hatari video.c @ f0736b24 écrit ≤ : non retenu, bloc « fort » en face.
    if (freqHz == 71 && lineCycles < HDE_On_Hi) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) {
            DE_start = HDE_On_Hi; DE_end = HDE_Off_Hi;
            BorderMask |= LEFT_OFF; GL.displayPixelShift = -4;
            BorderMask &= ~LEFT_PLUS_2;
        }
    } else if (freqHz == 71 && lineCycles <= HBlank_Off_Low_50) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Hi; BorderMask |= (BLANK | NO_DE); }
        BorderMask &= ~LEFT_PLUS_2;
    } else if (freqHz == 71 && lineCycles <= T.HDE_On_Low_50) {              // 56, comme le STF
        // Netlist du GST MCU (SYNC.PIN, 4081P26 SYM 18-31 et 4081P29 SYM 38-40) : la
        // longueur de ligne est fixée par MDE1 au rechargement du compteur HSC, dont le
        // bord tombe au cycle ~56 (= Line_Set_Pal), et HDE n'est jamais posé si MDE1
        // vaut 1 à ~44 puis MDE1B 0 à ~56 → « no DE » + ligne 224 jusqu'à 56 inclus.
        // Hatari ([D] video.c:2503 @ f0736b24) arrête cette détection à Preload_Start_Low_50 = 40 et
        // rend STOP_MIDDLE + 512 entre 40 et 56 : rien dans la netlist ne le soutient.
        // Le cycle 56 lui-même reste à ±4 (phase du strobe d'écriture non mesurée).
        Freq_match_found = true;
        hblPos = Hbl_Pos_Hi; cyclesLine = CyclesLine_Hi;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Hi; BorderMask |= NO_DE; }
        BorderMask &= ~LEFT_PLUS_2;
        lateHiOn = lineCycles > T.Preload_Start_Low_50;
    } else if (freqHz != 71) {
        // Haute résolution posée après 40 et retirée à 56 au plus tard : la ligne reste normale.
        // [D] gstmcu @ 4a6db7cc, tools/run_glue_sweep.py. [B] netlist ST-4081 : MDE1 lu au rechargement de HSC,
        // vers 56 (cf. ci-dessus). Inexact à 44 : le modèle y pose DE dès 44, 6 octets de plus, non porté.
        if (lateHiOn && lineCycles <= T.HDE_On_Low_50 && (BorderMask & NO_DE)
            && !(BorderMask & BLANK) && !(BorderMask & NO_COUNT)) {
            BorderMask &= ~NO_DE;
            if (DE_start == HDE_On_Low_50) DE_end = HDE_Off_Low_50;
        }
        lateHiOn = false;
        if (lineCycles < HDE_On_Hi && (BorderMask & LEFT_OFF)) {             // STRICT < (≠ STF : ≤)
            if (freqHz == 50) DE_start = HDE_On_Low_50;
            else { DE_start = HDE_On_Low_60; BorderMask |= LEFT_PLUS_2; }
            BorderMask &= ~LEFT_OFF; GL.displayPixelShift = 0;
        } else if (lineCycles == HDE_On_Hi && (BorderMask & LEFT_OFF)) {     // PILE à 4 : variante courte
            DE_start = T.Preload_Start_Hi + 16;                              // 16
            BorderMask &= ~LEFT_OFF;
            BorderMask |= LEFT_OFF_2_STE;
            GL.displayPixelShift = -8;                   // écran décalé de 8 px à gauche
        }
        if (lineCycles <= HBlank_Off_Low_50 && (BorderMask & (BLANK | NO_DE)) && !(BorderMask & NO_COUNT)) {
            BorderMask &= ~(BLANK | NO_DE);
        } else if (lineCycles <= T.Preload_Start_Low_50 && (BorderMask & NO_DE) && !(BorderMask & BLANK) && !(BorderMask & NO_COUNT)) {
            BorderMask &= ~NO_DE;                        // « line no de » annulable, pas « blank no de »
        }
    }

    // Ligne 50 Hz qui continue en 60 Hz (et réciproque) — video.c 2547-2634
    if (freqHz == 60 && lineCycles < Line_Set_Pal) {                         // Line_Set_Pal STE = 58
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_60; cyclesLine = CyclesLine_60;
        if (!(BorderMask & NO_DE)) {
            // [D] Hatari video.c:2574-2579 @ f0736b24. Sur un écran entier à 60 Hz, glueLineBytes ignore ce masque.
            if (DE_start > 0) { DE_end = HDE_Off_Low_60; BorderMask |= RIGHT_MINUS_2; }
            if (lineCycles > HBlank_Off_Low_60 && lineCycles <= HBlank_Off_Low_50) BorderMask |= BLANK;
            if (lineCycles <= T.Preload_Start_Low_60) {                      // fenêtre PRELOAD 36 (≠ STF)
                if (DE_start == HDE_On_Low_50) { DE_start = HDE_On_Low_60; BorderMask |= LEFT_PLUS_2; }
            }   // sinon : ligne normale démarrée à 56 qui continue en 60 Hz — rien de spécial
        }
    } else if (freqHz == 50 && lineCycles <= T.Preload_Start_Low_60) {       // 36 (≠ STF : 52)
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_50; cyclesLine = CyclesLine_50;
        if (!(BorderMask & NO_DE)) {
            DE_end = HDE_Off_Low_50;
            BorderMask &= ~RIGHT_MINUS_2;
            if (DE_start == HDE_On_Low_60) { DE_start = HDE_On_Low_50; BorderMask &= ~LEFT_PLUS_2; }
        }
    } else if (freqHz == 50 && lineCycles <= Line_Set_Pal) {
        Freq_match_found = true;
        hblPos = Hbl_Pos_Low_50; cyclesLine = CyclesLine_50;
        if (!(BorderMask & NO_DE)) { DE_end = HDE_Off_Low_50; BorderMask &= ~RIGHT_MINUS_2; }
    }

    if (freqHz == 60 && lineCycles > T.Preload_Start_Low_60 && lineCycles <= T.Preload_Start_Low_50
        && !(BorderMask & NO_DE)) {                                          // fenêtre preload (36,40]
        Freq_match_found = true;
        if (DE_start == HDE_On_Low_50) { DE_start = 0; DE_end = 0; BorderMask |= NO_DE; }
    }
    }

    // Ligne de 14 octets : bordure gauche ouverte en haute résolution, basse rendue entre 32 et 54.
    // [A] rapporté : ljbk, 1040 STF rév. C, classeur joint à Atari-Forum p235815 (t=24855, 2013) : gauche ouverte si
    //     le retour vient à 32 au plus tard, ligne de 14 octets s'il vient de 34 à 56 (dates du classeur en WS3 et
    //     WS4, 2 de plus que les nôtres). Photo de troed, STF en WS3 (p235953) : compteur relu 31854, soit 31840 + 14.
    // [D] gstmcu.v:803, 818 et hdegen.v:40-72 @ 4a6db7cc, tools/run_glue_sweep.py --kinds hi --widths 36,40,48 : la
    //     haute résolution décode un HSYNC de plus au pas 121, vers le cycle 28. Il coupe DE (4 → 32) et laisse la
    //     ligne noire. Retour à 56 ou après : la ligne se redessine, non porté. Il faut donc la haute résolution
    //     jusqu'à cette écriture (`wasHi`) : une bascule moyenne/basse de stabilisation n'y change rien.
    // [D] Hatari video.c:2244-2438 @ f0736b24 ne prévoit pas ce cas et garde 186 octets.
    if ((BorderMask & LEFT_CUT)
        || (wasHi && freqHz != 71 && (BorderMask & LEFT_OFF) && !(BorderMask & NO_DE)
            && lineCycles > HBlank_Off_Low_50 + 1 && lineCycles < HDE_On_Low_50 - 2)) {
        BorderMask |= LEFT_CUT | BLANK;
        BorderMask &= ~(LEFT_PLUS_2 | RIGHT_MINUS_2);
        DE_start = HDE_On_Hi; DE_end = HDE_On_Hi + 28;
    }

    // ===== Phase 2 : valeur de Freq ENTRE DE_start et DE_end (video.c 2667-2841) =====
    if (!Freq_match_found) {
        GlueLine& NX = lines[line + 1];             // ligne suivante (right-off full, no-sync)
        if (freqHz == 71 && lineCycles <= DE_end && lineCycles <= HDE_Off_Hi && !(BorderMask & NO_DE)) {
            DE_end = HDE_Off_Hi; BorderMask |= STOP_MIDDLE; BorderMask &= ~RIGHT_MINUS_2;
        } else if (freqHz == 71 && lineCycles <= DE_end && !(BorderMask & NO_DE)) {
            DE_end = LINE_END_FULL;
            BorderMask |= (RIGHT_OFF | RIGHT_OFF_FULL);
            NX.borderMask |= LEFT_OFF; NX.displayStartCycle = HDE_On_Hi;
        // HSYNC manqué. [A] rapporté : ljbk, STF dans ses deux états de réveil (Atari-Forum p77987, 5 nov. 2006) : bordure
        // droite fermée, la ligne suivante est vide et ne lit rien, l'écran gagne une ligne en bas. Même résultat dans
        // [D] gstmcu.v @ 4a6db7cc. Droite ouverte ou bascule répétée : voir plus bas.
        } else if (freqHz == 71 && lineCycles <= cpl + HSync_On_Off_Low) {
            BorderMask |= NO_SYNC;
            NX.borderMask |= (BLANK | NO_DE | NO_COUNT); NX.displayStartCycle = 0; NX.displayEndCycle = 0;
            blankLines++;
        } else if (freqHz == 71 && lineCycles <= cpl + HSync_Off_Off_Low) {
            BorderMask |= SYNC_HIGH;
            NX.borderMask |= (BLANK | NO_DE | NO_COUNT); NX.displayStartCycle = 0; NX.displayEndCycle = 0;
            blankLines++;
        } else if (freqHz == 71) {
            NX.borderMask |= LEFT_OFF;
            NX.displayStartCycle = HDE_On_Hi; NX.displayEndCycle = HDE_Off_Hi; NX.displayPixelShift = -4;
        }

        if (freqHz == 60 && lineCycles <= DE_end && lineCycles <= HDE_Off_Low_60 && !(BorderMask & NO_DE)) {
            if (DE_end == HDE_Off_Low_50) BorderMask |= RIGHT_MINUS_2;
            DE_end = HDE_Off_Low_60;
            if (BorderMask & STOP_MIDDLE) BorderMask &= ~STOP_MIDDLE;
            else if (BorderMask & (RIGHT_OFF | RIGHT_OFF_FULL)) {
                BorderMask &= ~(RIGHT_OFF | RIGHT_OFF_FULL);
                NX.borderMask &= ~LEFT_OFF; NX.displayStartCycle = -1;
            }
        } else if (freqHz == 50 && lineCycles <= DE_end && lineCycles <= HDE_Off_Low_50 && !(BorderMask & NO_DE)) {
            DE_end = HDE_Off_Low_50;
            if (BorderMask & RIGHT_MINUS_2) BorderMask &= ~RIGHT_MINUS_2;
            else if (BorderMask & STOP_MIDDLE) BorderMask &= ~STOP_MIDDLE;
            else if (BorderMask & (RIGHT_OFF | RIGHT_OFF_FULL)) {
                BorderMask &= ~(RIGHT_OFF | RIGHT_OFF_FULL);
                NX.borderMask &= ~LEFT_OFF; NX.displayStartCycle = -1;
            }
        } else if (freqHz == 60 && lineCycles <= DE_end && lineCycles > HDE_Off_Low_60
                   && lineCycles <= HDE_Off_Low_50 && !(BorderMask & NO_DE)) {
            if (DE_end == HDE_Off_Low_50) {              // retrait bordure DROITE
                DE_end = cpl + HSync_On_Off_Low;        // 462 (50 Hz) — l'affichage va jusqu'au HSYNC
                BorderMask |= RIGHT_OFF;
                BorderMask &= ~RIGHT_MINUS_2;
            }
        } else if (freqHz != 71 && lineCycles <= cpl + HSync_On_Off_Low) {
            if (lineCycles <= DE_end) {
                DE_end = cpl + HSync_On_Off_Low;
                if (BorderMask & RIGHT_OFF_FULL) {
                    BorderMask &= ~RIGHT_OFF_FULL;
                    NX.borderMask &= ~LEFT_OFF; NX.displayStartCycle = -1;
                }
            } else if (BorderMask & NO_SYNC) {
                BorderMask &= ~NO_SYNC;
                NX.borderMask &= ~(BLANK | NO_DE | NO_COUNT); NX.displayStartCycle = -1; blankLines--;
            }
        // Haute résolution posée avant HSYNC et rendue juste après. Droite ouverte : DE ne retombe qu'au HSYNC suivant, la ligne
        // d'après est noire, l'écran gagne une ligne. Droite fermée, sur une ligne déjà vidée : la suivante redevient normale.
        // Fenêtre du STF : [A] rapporté, ljbk, deux états de réveil (p77987), retours de 468 à 480 (p75800 : 2, 3 et 4 couples de
        //     move.b à 0, 1 et 2 nops). [F] Au-delà de 480 : non relevé, l'ancienne règle reste. Tranché par : le même essai, retour après 480.
        // Fenêtre du STE : [D] gstmcu.v @ 4a6db7cc, retour de 463 à 467. De 468 à 484 il coupe DE à 544 ou laisse les lignes vides.
        } else if (wasHi && freqHz != 71 && lineCycles <= cpl + HSync_On_Off_Low + (ste ? 7 : 17)
                   && ((BorderMask & RIGHT_OFF_FULL) || ((BorderMask & NO_SYNC) && (BorderMask & NO_COUNT)))) {
            if (BorderMask & RIGHT_OFF_FULL) {
                BorderMask |= RIGHT_CARRY;
                NX.borderMask = LINE_CARRY | BLANK;
                NX.displayStartCycle = 0; NX.displayEndCycle = cpl + HSync_On_Off_Low; NX.displayPixelShift = 0;
                blankLines++;
            } else {
                NX.borderMask &= ~(BLANK | NO_DE | NO_COUNT); NX.displayStartCycle = -1;   // blankLines reste compté
            }
        } else if (freqHz != 71 && lineCycles <= cpl + HSync_Off_Off_Low) {
            if (BorderMask & SYNC_HIGH) {
                BorderMask &= ~SYNC_HIGH;
                NX.borderMask &= ~(BLANK | NO_DE | NO_COUNT); NX.displayStartCycle = -1; blankLines--;
            }
        }
    }

    // ===== Bordures HAUT/BAS (video.c 2896-2991) =====
    // Top : tant que la 1ʳᵉ ligne affichée n'est pas atteinte, on peut la déplacer.
    if (line < vdeOn - 1
        || (line == vdeOn - 1 && lineCycles <= RemoveTopBorder_Pos)) {
        int Top_Pos = (freqHz == 71) ? VDE_On_Hi : (freqHz == 60 ? VDE_On_60 : VDE_On_50);
        if (Top_Pos != vdeOn
            && (line < Top_Pos - 1 || (line == Top_Pos - 1 && lineCycles <= RemoveTopBorder_Pos))) {
            vdeOn = Top_Pos;
            if (screenRefreshRate == 50 && vdeOn < VDE_On_50) vOverscan |= VO_NO_TOP;
            else vOverscan &= ~VO_NO_TOP;
            vOverscan &= ~VO_NO_DE;
        } else {
            if (screenRefreshRate == 50 && freqHz != 50) vOverscan |= VO_NO_DE;
            else vOverscan &= ~VO_NO_DE;
        }
    }
    // Bottom : tant que la dernière ligne affichée n'est pas atteinte.
    if (line < vdeOff - 1
        || (line == vdeOff - 1 && lineCycles <= RemoveBottomBorder_Pos)) {
        int Bottom_Pos = (freqHz == 71) ? VDE_Off_Hi : (freqHz == 60 ? VDE_Off_60 : VDE_Off_50);
        if (line < VDE_Off_60 - 1
            || (line == VDE_Off_60 - 1 && lineCycles <= RemoveBottomBorder_Pos)) {
            if (screenRefreshRate == 60 && freqHz != 60) { vdeOff = VDE_Off_NoBottom_60; vOverscan |= VO_NO_BOTTOM_60; }
            else if (screenRefreshRate == 50 && freqHz == 60) { vdeOff = VDE_Off_60; vOverscan |= VO_BOTTOM_SHORT_50; }
            else { vdeOff = Bottom_Pos; vOverscan &= ~(VO_NO_BOTTOM_60 | VO_BOTTOM_SHORT_50); }
        } else if (line < VDE_Off_50 - 1
                   || (line == VDE_Off_50 - 1 && lineCycles <= RemoveBottomBorder_Pos)) {
            if (vOverscan & VO_NO_BOTTOM_60) { /* déjà retiré, inchangeable */ }
            else if (screenRefreshRate == 50 && freqHz != 50) { vdeOff = VDE_Off_NoBottom_50; vOverscan |= VO_NO_BOTTOM_50; }
            else { vdeOff = Bottom_Pos; vOverscan &= ~VO_NO_BOTTOM_50; }
        } else if (line < VDE_Off_Hi - 1
                   || (line == VDE_Off_Hi - 1 && lineCycles <= RemoveBottomBorder_Pos)) {
            if (vOverscan & VO_NO_BOTTOM_50) { /* déjà retiré */ }
            else { vdeOff = Bottom_Pos; }
        }
    }

    GL.displayStartCycle = static_cast<int16_t>(DE_start);
    GL.displayEndCycle   = static_cast<int16_t>(DE_end);
    GL.borderMask        = BorderMask;
}

// Rejoue la machine Glue sur les écritures freq/res datées de la trame, ligne par
// ligne (StartHBL defaults → écritures via updateGlueState). Remplit lines,
// startHBL/endHBL et arme bordersTrick si une bordure est retirée.
// V2 — port de Video_WriteToGlueRes ([D] video.c:1622 @ f0736b24), post-traitement d'une
// écriture $FF8260 APRÈS la machine d'état commune. Les fenêtres LINE_* sont des
// constantes FIXES (hors table wakestate). Non portés, documentés : les hacks
// « TEMP » Closure/DOLB (reniflage du PC/opcode chez Hatari, [D] video.c:1808-1836 @ f0736b24).
// Le hardscroll 4 px plein écran de Paulo Simoes est porté à part (detectPhaseScroll).
void VideoGlue::updateGlueRes(int line, int lineCycles, int prevRes, int newRes) {
    using namespace glue;
    const Timing& T = timing(*machine, wakeState);
    GlueLine& GL = lines[line];
    if (GL.borderMask & LINE_CARRY) return;              // aucune bascule n'y agit, cf. updateGlueState
    static const bool medDiag = neost::env::get("NEOST_MED_DIAG") != nullptr;
    if (medDiag && newRes == 1) {
        static long n = 0;
        if (++n % 200 == 0)
            neost::log::err("[MEDR] line=%d lc=%d prev=%d bm=%05x\n",
                            line, lineCycles, prevRes, GL.borderMask);
    }

    // hi → med tôt dans la ligne avec retrait gauche déjà posé : le retrait
    // devient LEFT_OFF_MED et la ligne passe en med res overscan, source +2 o
    // (un scroll hardware peut encore être détecté plus bas). ([D] video.c:1637 @ f0736b24)
    if (prevRes == 2 && newRes == 1 && lineCycles <= 0 + 20        // LINE_START_CYCLE_71 + 20
        && (GL.borderMask & LEFT_OFF)) {
        GL.borderMask &= ~LEFT_OFF;
        GL.borderMask |= LEFT_OFF_MED;
        GL.borderMask = (GL.borderMask & ~MED_OFFSET_MASK) | OVERSCAN_MED_RES | (2u << 20);
        GL.displayStartCycle = static_cast<int16_t>(T.HDE_On_Hi);
    }

    // Retrait gauche hi/lo suivi d'une bascule MED aux cycles No Cooper / PYM :
    // la ligne overscan est en MOYENNE résolution (décalage source 0 ou 2 octets).
    // ([D] video.c:1655 @ f0736b24 — « No Cooper greetings », « Best Part Of The Creation / PYM »)
    if ((GL.borderMask & LEFT_OFF) && newRes == 1) {
        if (lineCycles == LINE_LEFT_MED_CYCLE_1 || lineCycles == LINE_LEFT_MED_CYCLE_1 + 16)
            GL.borderMask = (GL.borderMask & ~MED_OFFSET_MASK) | OVERSCAN_MED_RES | (0u << 20);
        else if (lineCycles == LINE_LEFT_MED_CYCLE_2)
            GL.borderMask = (GL.borderMask & ~MED_OFFSET_MASK) | OVERSCAN_MED_RES | (2u << 20);
    }

    // Variante STE : retrait gauche COURT (LEFT_OFF_2_STE) re-basculé med pile au
    // cycle 4 → LEFT_OFF_2_STE_MED, écran décalé de 16 px. ([D] video.c:1671 @ f0736b24)
    if ((GL.borderMask & LEFT_OFF_2_STE) && newRes == 1 && lineCycles == T.HDE_On_Hi) {
        GL.borderMask &= ~LEFT_OFF_2_STE;
        GL.borderMask |= LEFT_OFF_2_STE_MED;
        GL.displayPixelShift = -16;
    }

    // Hatari Video_WriteToGlueRes : le retrait court LOW se cumule avec le
    // latch 336 px (28 octets à gauche, DE au cycle 0). Le replay utilise le
    // latch capturé sur la ligne, le calcul live celui des registres courants.
    const bool border336 = border336At && border336At(line);   // latch 336 px du STE (Shifter)
    if ((GL.borderMask & LEFT_OFF_2_STE) && newRes == 0 && border336) {
        GL.displayStartCycle = static_cast<int16_t>(T.Preload_Start_Hi);
        GL.displayPixelShift = -8;
    }

    // Retrait gauche hi/MED puis retour LO tôt : c'était un stab med (retrait
    // gauche low « propre ») ou un scroll hardware droite 13/9/5/1 px — la ligne
    // n'est PAS en med res. ([D] video.c:1704 @ f0736b24)
    if ((GL.borderMask & LEFT_OFF_MED) && newRes == 0 && lineCycles <= LINE_SCROLL_1_CYCLE) {
        GL.borderMask &= ~OVERSCAN_MED_RES;
        if      (lineCycles == LINE_LEFT_STAB_LOW)   GL.displayPixelShift = 0;
        else if (lineCycles == LINE_SCROLL_13_CYCLE) GL.displayPixelShift = 13;
        else if (lineCycles == LINE_SCROLL_9_CYCLE)  GL.displayPixelShift = 9;
        else if (lineCycles == LINE_SCROLL_5_CYCLE)  GL.displayPixelShift = 5;
        else if (lineCycles == LINE_SCROLL_1_CYCLE)  GL.displayPixelShift = 1;
    }

    // Retrait gauche hi/lo, puis med, puis retour LO (méthode « 3 bascules » de
    // ST Connexion) : scroll hardware low res, on annule le med. ([D] video.c:1704-1710 @ f0736b24)
    if ((GL.borderMask & OVERSCAN_MED_RES) && (GL.borderMask & MED_OFFSET_MASK) == 0
        && newRes == 0 && lineCycles <= 40) {
        GL.borderMask &= ~OVERSCAN_MED_RES;
        if      (lineCycles == 28) GL.displayPixelShift = 13;
        else if (lineCycles == 32) GL.displayPixelShift = 9;
        else if (lineCycles == 36) GL.displayPixelShift = 5;
        else if (lineCycles == 40) GL.displayPixelShift = 1;
    }
    // Haute résolution TENUE 16 cycles en tête de ligne, puis basse : la ligne plein écran
    // « optimisée » de Closure (r10, 2026-12-05, docs/CLOSURE_CHANTIER.md § Cycle 8).
    // [A] tiers, témoin : Troed (Sync, auteur de la démo), *Overscan and sync scrolling*,
    //     STNICCC 2015, diapos 18-20 (https://www.stniccc.com/html/down2015/sync.pptx, SHA-256
    //     0ad3e27d…29fa3f) : « 0: HI 8: 50Hz 16: LO 376: 60Hz », sans stabilisateur, à côté de la
    //     ligne à stab moyen « 0: HI 8: MED 16: LO 24: 50Hz » ; état annoncé « ST WS1, WS3, WS4 /
    //     ST WS2 – but depending on Shifter state / STE – maybe ». Protocole non publié.
    // La démo mesure la machine et prend la première ligne sur STE et en WS2 (NEOST_SYNC_TRACE :
    // hi@0/lo@16 sur STE, hi@4/lo@20 en WS2), la seconde en WS1/3/4.
    // Déduction (logique de rechargement de [D] shifter_video.v @ 4a6db7cc, Shifter d'après le
    // décapsulage d'ijor, atari-forum t=29658) : le Shifter recharge quand il a reçu quatre mots
    // ET que son compteur de pixels vaut 15 ; ce compteur tourne quatre fois plus vite en haute
    // résolution, qui fait donc recharger dès le quatrième mot, comme la moyenne : la ligne est
    // stabilisée, pas un retrait gauche simple. Le banc RTL ne le montre qu'une fois corrigé de
    // son avance sur les écritures de résolution (cf. Shifter::renderGlueFrame, cas HI_STAB) ; à
    // la date nominale il rend l'ancienne géométrie de NeoST.
    // [D] Hatari video.c:1811-1839 @ 36a8acf0 reconnaît la même ligne par l'opcode `$32883088`
    //     à PC−4 (rustine, NON portée) ; ici, la seule fenêtre de cycles.
    // [F] Fenêtre exacte (16 cycles pile, haute posée sur la ligne même) : seul cas exhibé. Le
    //     banc RTL corrigé rend une autre géométrie à 20 cycles et une ligne instable à 24.
    //     Tranché par : une capture d'un vrai STE ou d'un STF en WS2.
    // Seule l'impulsion qui OUVRE la bordure compte : un stabilisateur de fin de ligne tenu 16 cycles
    // (440 → 456) laisse une ligne classique. [D-RTL] fx68k + GSTMCU + Shifter (shifter_video.v
    // @ 4a6db7cc) : mots affichés identiques à ceux de la ligne 0/8, tools/run_stcpu_shifter.py.
    // Impulsion de fin de ligne du listing OSSC à 230 octets. Les bords mesurés
    // ne renseignent pas la sortie pour une impulsion d'une autre durée.
    // À 504, après HSYNC, la boucle à 224 octets prépare le bord gauche suivant.
    if (lineCycles >= T.HDE_Off_Low_50 && lineCycles < CyclesLine_50 + T.HSync_On_Off_Low) {
        const bool stabilized = prevRes == 2 && newRes == 0 && hiLine == line
                             && hiCyc == 444 && lineCycles == 456;
        GL.lateResolution = stabilized ? LateResolution::Stabilized : LateResolution::Other;
    }
    if (newRes == 2) { hiLine = line; hiCyc = lineCycles; }
    static const int hiStab = [] { const char* s = neost::env::get("NEOST_HISTAB"); return s ? std::atoi(s) : 3; }();
    if (prevRes == 2 && newRes == 0 && hiLine == line && hiCyc <= LINE_HI_STAB_OPEN && (GL.borderMask & LEFT_OFF)
        && lineCycles - hiCyc == LINE_HI_STAB_LEN && (hiStab & (machineIsSte(*machine) ? 2 : 1))) {
        NEOST_F("glue.hi_stab_window");
        GL.borderMask = (GL.borderMask & ~LEFT_OFF) | LEFT_OFF_MED | HI_STAB;
        GL.displayPixelShift = 0;
    }
    // Bordure ouverte, basse résolution rendue au cycle 12 et non 8 : ligne classique sans scroll fin, autre
    // alignement des plans quand le STE précharge un mot (cf. Shifter::renderGlueFrame). Seule la date du
    // retour compte, pas la durée : [D-RTL] GSTMCU @ 4a6db7cc, 0 → 12 et 508 → 12 identiques (tools/run_stcpu_shifter.py).
    if (prevRes == 2 && newRes == 0 && lineCycles == LINE_LEFT_LOW_12 && (GL.borderMask & LEFT_OFF)
        && machineIsSte(*machine)) {
        NEOST_F("glue.left_low_12");
        GL.borderMask |= LEFT_OFF_LO12;
    }
}

// Hardscroll 4 px « LO/MED/LO » de Paulo Simoes (beescrn4.prg, shforstv) : la moyenne
// résolution posée au cycle 84 d'une ligne, la basse reposée 8 à 20 cycles plus tard.
// Détection d'Hatari ([D] video.c:1772-1803 @ f0736b24 : ResPosMed.LineCycles == 84, retour
// à 92/96/100/104). NeoST exige en plus la MÊME ligne : Hatari ne compare que des cycles-ligne.
//
// Ce que la bascule fait, d'après le modèle du Shifter. [D] shifter_video.v @ 4a6db7cc (bloc
// « moyen ») : le compteur de pixels (pixCntr) avance à l'horloge pixel, deux fois plus vite
// en moyenne résolution ; le rechargement attend pixCntr = 15 ET quatre mots chargés (rdelay).
// D cycles en moyenne avancent le compteur de D pixels : le rechargement vient D cycles plus
// tôt, avec les quatre derniers mots reçus, soit D/4 mots plus tôt. L'image glisse de D px
// (modulo 16) vers la gauche et les plans tournent de D/2 octets. Le MMU n'en sait rien
// (aucune entrée du Shifter dans gstmcu.v) : le compteur vidéo et la RAM lue sont inchangés.
// Banc fx68k @ 0602ee46 + GSTMCU @ 4a6db7cc (tools/run_stcpu_raster.py, cas med2) : bascules de
// 8, 12, 16 et 20 cycles → −8, −12, 0 et −4 px, plans tournés d'autant, la phase s'additionnant
// d'une bascule à l'autre. Toutes les lignes sont identiques au pixel, sauf les deux lignes de
// bascule (15 à 44 px) : le Shifter y sort des pixels moyenne résolution pendant la fenêtre,
// non modélisé, et la colonne exacte du rechargement dépend de sa phase. Sans ce port :
// 9 232 px faux sur 31 lignes (largeur 8). [A] tiers, Paulo Simoes (ljbk), atari-forum t=24855 (« horizontal scrolling on
// ST »), relu par extrait de recherche le 2026-11-12 : le scroll « 4 pixels » décale l'écran
// de 0, 4, 8 ou 12 px en laissant au Shifter un nombre de mots « dans la poche », et dépend
// du wakestate (sous-état « band »). Protocole et machine non consignés : témoin, pas mesure.
//
// ⚠ Divergence assumée avec Hatari, qui rend +13/+9/+5/+1 px (le jeu du retrait gauche
// de ST Connexion, recopié) et recule le pointeur vidéo de 0/2/4/6 octets : les mêmes plans
// que le modèle, mais l'image 13 px plus à droite, la ligne de la bascule décalée en entier,
// et le compteur vidéo modifié. Aucune image réelle ne tranche : beescrn4.prg n'est pas au
// dépôt.
// [D-schéma] La phase est CUMULATIVE et survit à la trame : ijor, puce décapsulée (Atari-Forum p294554, 6 mai 2016),
// « Shifter will never reset it », car une ligne de 512 cycles est un multiple de 16.
// [F] Ici, comme chez Hatari, elle repart de 0 à chaque trame ; seul ShifterMixed.cpp la garde, sur les trames
// truquées du ST. Reste à juger : beescrn4.prg sur NeoST, ou une capture sur STF.
// [F] Toute bascule moyenne pendant DE agit ainsi dans le modèle ; seule la fenêtre
// d'Hatari est portée, pour ne pas toucher aux overscans moyenne résolution réglés sur de
// vraies démos (No Cooper, Closure).
void VideoGlue::detectPhaseScroll(int line, int lineCycles, int32_t frameCycle, int prevRes, int newRes) {
    if (newRes == 1) { medLine = line; medCyc = lineCycles; return; }
    if (newRes != 0 || prevRes != 1 || frame.mode != kLow) return;
    const int d = lineCycles - medCyc;
    if (medLine == line && !(medCyc == 84 && d >= 8 && d <= 20 && (d & 3) == 0))
        NEOST_F("glue.phase_scroll_outside_window");
    if (medLine == line && medCyc == 84 && d >= 8 && d <= 20 && (d & 3) == 0) {
        NEOST_F("glue.phase_scroll_persist");
        const int prev = phaseEvents.empty() ? 0 : phaseEvents.back().phase;
        const int phase = -(((-prev) + d) & 15);           // 0, −4, −8 ou −12
        phaseEvents.push_back({ frameCycle, line, phase });
    }
}

void VideoGlue::replayGlue() {
    bordersTrick = false;
    lateHiOn = false;                               // le rejeu repart du début de trame, pas de l'état laissé par le direct
    phaseEvents.clear();
    hiLine = hiCyc = -1;
    medLine = medCyc = -1;
    if (frame.mode == kHigh) return;                // mono : pas de bordures modélisées

    const VideoGeometry g = frame.geo;
    const int lpf = g.linesPerFrame;
    const int cpl = g.cyclesPerLine;
    screenRefreshRate = (frame.sync & 0x02) ? 50 : 60;
    const int baseStart = g.dispStartLine;               // VDE_On de l'écran (63/34)
    const int baseEnd   = baseStart + g.displayLines;    // VDE_Off (263/234)

    lines.assign(static_cast<std::size_t>(lpf) + 2, GlueLine{ -1, 0, 0, 0 });
    // A16b — INVARIANT : lineStart (échelle des débuts de ligne réels, canal
    // NEOST_LINELEN_ATTR) a TOUJOURS la taille de lines. C'est le même invariant
    // que celui revalidé au chargement d'un save-state (cf. Shifter::serialize) : les
    // sites d'attribution (liveGlueCatchUp) indexent lineStart[wl] SANS garde,
    // en s'appuyant sur wl ≤ liveLine < lines.size().
    // Il était tenu par beginFrame — et par lui SEUL. replayGlue redimensionnait
    // lines tout court, ce qui le rompait dans deux cas :
    //   · glueSelfTest(), qui appelle replayGlue() SANS beginFrame() : lineStart
    //     restait VIDE, et le premier liveLineDisplayed() du test déréférençait
    //     data() == nullptr → SIGSEGV muet (aucune sortie, code 139) ;
    //   · en production, une trame dont lpf change en cours de route (le commentaire
    //     de serialize l'admet explicitement) : lineStart restait plus COURT et
    //     les lectures live sortaient du tas — silencieusement.
    // `resize` et non `assign` : les débuts de ligne déjà calculés par le passage LIVE
    // de la trame en cours sont CONSERVÉS (replayGlue rejoue l'état d'affichage, il
    // n'invalide pas l'échelle) ; seules les lignes nouvelles sont mises à zéro.
    if (lineStart.size() != lines.size())
        lineStart.resize(lines.size(), 0);
    vdeOn   = baseStart;
    vdeOff     = baseEnd;
    vOverscan  = 0;
    blankLines = 0;

    std::stable_sort(syncWrites.begin(), syncWrites.end(),
                     [](const SyncWrite& a, const SyncWrite& b){ return a.frameCycle < b.frameCycle; });

    // État res/freq COURANT (début de trame = valeurs verrouillées). res : 0=low,
    // 1=med, 2=hi ; freq : bit1 de $FF820A (1=50 Hz).
    int curRes  = frame.startRes == 3 ? 0 : frame.startRes;
    int curFreq50 = (frame.sync & 0x02) ? 1 : 0;

    // V2 res-switch (opt-in NEOST_V2) : attribution à LONGUEUR DE LIGNE VARIABLE —
    // une ligne où tombe une impulsion hi-res PRÉCOCE (≤56) ne fait que 224 cyc
    // (port HBL_Pos/nCyclesPerLine), COHÉRENT avec le raccourcissement live
    // (Machine setHblShorten) : sans ça l'état glue ne refléterait pas les lignes
    // raccourcies. Hors V2 : attribution fixe `frameCycle/cpl` historique (inchangée).
    static const bool v2 = neost::env::get("NEOST_V2") != nullptr;
    // Longueurs de ligne PAR-LIGNE (NEOST_LINELEN_ATTR) : l'attribution suit la grille
    // RÉELLE — la longueur d'une ligne évolue au fil de ses PROPRES écritures
    // (dernier nCyclesPerLine posé par un « Freq_match », défaut cpl), comme la
    // chaîne StartCycle/nCyclesPerLine de Hatari. Remplace l'heuristique V2
    // « impulsion hi ≤57 → 224 ».
    const bool lineLen = lineLenAttrEnv();
    std::size_t wi = 0;
    const std::size_t nw = syncWrites.size();
    int64_t lineCyc = 0;                                  // cycle-trame du début de la ligne (V2/LINELEN)
    for (int line = 0; line < lpf; ++line) {
        // cf. le feeder live : décode Video_StartHBL, hi si (res & 3) == 2 seulement.
        int freqHz = ((curRes & 0x03) == 0x02) ? 71 : (curFreq50 ? 50 : 60);
        if (benchLineStarts && static_cast<std::size_t>(line) < benchLineStarts->size())
            (*benchLineStarts)[static_cast<std::size_t>(line)] = lineCyc;
        startHBL(line, curRes, freqHz);
        int len = lineLen ? glueLineLenFor(freqHz) : cpl;
        if (v2 && !lineLen) {                            // ligne raccourcie ? (heuristique V2)
            for (std::size_t k = wi; k < nw && syncWrites[k].frameCycle < lineCyc + 57; ++k)
                if (syncWrites[k].isRes && (syncWrites[k].val & 3) == 2) { len = 224; break; }
        }
        // Applique les écritures de CETTE ligne (cycle croissant). En mode LINELEN
        // la borne de fin de ligne (lineCyc+len) est DYNAMIQUE : chaque écriture
        // peut la déplacer via cyclesLine.
        while (wi < nw) {
            const SyncWrite& w = syncWrites[wi];
            if (lineLen || v2) { if (w.frameCycle >= lineCyc + len) break; }
            else               { if (w.frameCycle / cpl != line) break; }
            ++wi;
            const int lc = (lineLen || v2) ? static_cast<int>(w.frameCycle - lineCyc)
                                           : static_cast<int>(w.frameCycle % cpl);
            const int prevRes = curRes;
            if (w.isRes) curRes    = w.val & 0x03;
            else         curFreq50 = (w.val & 0x02) ? 1 : 0;
            freqHz = (curRes & 0x02) ? 71 : (curFreq50 ? 50 : 60);
            updateGlueState(line, lc, w.isRes, freqHz, (prevRes & 0x02) != 0);
            // V2 : détections spécifiques aux bascules de résolution (med res
            // overscan, stab/scrolls hardware) — APRÈS la machine commune, comme
            // Video_WriteToGlueRes. Le cycle passé est BRUT (les fenêtres LINE_*
            // d'Hatari se comparent avant le latch res −1, [D] video.c:1622-1634 @ f0736b24).
            if (w.isRes) updateGlueRes(line, lc, prevRes, curRes);
            if (w.isRes) detectPhaseScroll(line, lc, w.frameCycle, prevRes, curRes);
            if (lineLen && cyclesLine > 0) len = cyclesLine;
            // Chantier V3 : dire à quelle ligne l'écriture a RÉELLEMENT été
            // attribuée dans CE replay, et avec quelle longueur de ligne
            // courante. Le trace `[varline]` voisin compare deux modèles en
            // théorie ; celui-ci dit lequel a tourné — sans quoi on lit un
            // écart annoncé sans savoir s'il a le moindre effet.
            static const bool attrTrace = neost::env::get("NEOST_VARLINE_TRACE") != nullptr;
            if (attrTrace)
                neost::log::err("[attr] lineLen=%d %s=%02x fc=%d -> L%d/c%d len=%d\n",
                                lineLen ? 1 : 0, w.isRes ? "res" : "frq", w.val,
                                static_cast<int>(w.frameCycle), line, lc, len);
        }
        lineCyc += len;
    }

    // Détection : une bordure est-elle retirée ? (haut/bas déplacés, ou une ligne
    // affichée a un DE élargi gauche/droite).
    const bool vertMoved = (vdeOn != baseStart || vdeOff != baseEnd);
    // Les DE stockés par la Glue sont sur la table WS-décalée → les nominaux de
    // comparaison aussi (g.lineStart/EndCycle sont les ancres FIXES du rendu).
    const int nominalOffset = glue::timing(*machine, wakeState).inc;
    const int nomStart = g.lineStartCycle + nominalOffset;
    const int nomEnd   = g.lineEndCycle + nominalOffset;
    // ⚠ Ce balayage n'est plus conditionné à `!bordersTrick`. Il l'était, et c'est
    // ce qui rendait le trick LATÉRAL indétectable dès qu'un trick VERTICAL avait
    // mordu : un titre qui ouvre seulement la bordure HAUTE (Enchanted Land) sortait
    // avec le même signal qu'un titre qui déborde vraiment sur les côtés (Closure),
    // et le cadrage adaptatif élargissait à 416 px une image de 320 (cf.
    // core/Framing.cpp). Le coût est un balayage des lignes affichées par trame.
    // On COMPTE les lignes élargies au lieu de poser un simple booléen : c'est ce qui
    // sépare un vrai débordement latéral d'un artefact de synchro. Mesuré le 2026-09-02 :
    // Closure élargit 272-275 lignes sur 276 (99 %), là où Enchanted Land en élargit 4
    // sur 229 et l'étalon overscan_top 5 sur 229 (~2 %) — chez ces deux-là les lignes
    // élargies rendent du noir, l'image n'occupe que la zone active. Le cadrage adaptatif
    // tranche sur cette proportion (cf. core/Framing.cpp).
    sideTrickLines = 0;
    // vdeOff peut dépasser la trame (434 quand $FF8260=2 est tenu jusqu'à la fin d'une
    // trame couleur 50 Hz) alors que `lines` n'a que lpf+2 entrées : sans la borne, ~1,4 Ko
    // lus hors du tas. Même garde que la boucle voisine.
    for (int sl = vdeOn < 0 ? 0 : vdeOn; sl < vdeOff && sl < int(lines.size()); ++sl) {
        const GlueLine& L = lines[sl];
        if (L.displayStartCycle >= 0
            && (L.displayStartCycle < nomStart || L.displayEndCycle > nomEnd))
            ++sideTrickLines;
    }
    sideTrick = (sideTrickLines > 0);
    if (vertMoved || sideTrick) bordersTrick = true;

    // Stat Glue (gated NEOST_GLUE_STAT) : liste les écritures freq/res datées de la
    // trame (ligne, cycle, registre, valeur) — diagnostic « pourquoi pas de trick ».
    static const bool glueStat = neost::env::get("NEOST_GLUE_STAT") != nullptr;
    if (glueStat && !syncWrites.empty()) {
        neost::log::err("[gluestat] %zu writes:", syncWrites.size());
        for (std::size_t i = 0; i < syncWrites.size() && i < 24; ++i) {
            const SyncWrite& w = syncWrites[i];
            neost::log::err(" %s=%02X@%lld+%d", w.isRes ? "res" : "frq", w.val,
                            (long long)(w.frameCycle / cpl), (int)(w.frameCycle % cpl));
        }
        neost::log::err(" | trick=%d start=%d end=%d\n", bordersTrick ? 1 : 0,
                        vdeOn, vdeOff);
    }

    // Trace bordure (gated NEOST_BORDER_TRACE) : pour le diff oracle Hatari
    // (video_border_h/v). Émet les retraits détectés cette trame, format comparable.
    static const bool borderTrace = neost::env::get("NEOST_BORDER_TRACE") != nullptr;
    if (borderTrace && bordersTrick) {
        if (vdeOn < baseStart)
            neost::log::err("detect remove top (nStartHBL=%d)\n", vdeOn);
        if (vdeOff > baseEnd)
            neost::log::err("detect remove bottom (nEndHBL=%d)\n", vdeOff);
        int nLeft = 0, nRight = 0;
        for (int sl = vdeOn; sl < vdeOff && sl < (int)lines.size(); ++sl) {
            const GlueLine& L = lines[sl];
            if (L.displayStartCycle >= 0 && L.displayStartCycle < nomStart) ++nLeft;
            if (L.displayEndCycle > nomEnd) ++nRight;
        }
        if (nLeft)  neost::log::err("detect remove left x%d\n", nLeft);
        if (nRight) neost::log::err("detect remove right x%d\n", nRight);
    }

    // INSTRUMENTATION (gated NEOST_VARLINE_TRACE) — chantier « longueur de ligne variable » :
    // calcule l'attribution ligne/lineCyc à LONGUEUR VARIABLE (508 pour une ligne 60 Hz,
    // 512 pour 50 Hz, 224 hi — façon Hatari ShifterLines[].StartCycle / Video_ConvertPosition)
    // et la compare à l'attribution FIXE (fc/cpl) utilisée actuellement. Ne change RIEN au
    // comportement ; sert à mesurer la divergence avant de porter le modèle. La longueur d'une
    // ligne est fixée par la freq au comparateur HBL (~cyc 502).
    static const bool varlineTrace = neost::env::get("NEOST_VARLINE_TRACE") != nullptr;
    if (varlineTrace && !syncWrites.empty()) {
        int res = (frame.mode == kMedium) ? 1 : (frame.mode == kHigh ? 2 : 0);
        int f50 = (frame.sync & 0x02) ? 1 : 0;
        int64_t cyc = 0; int vline = 0; std::size_t i = 0; int ndiff = 0, nshown = 0;
        while (vline < lpf + 2 && i < nw) {
            int r2 = res, f2 = f50; std::size_t j = i;        // freq au comparateur (~502)
            while (j < nw && syncWrites[j].frameCycle < cyc + 502) {
                if (syncWrites[j].isRes) r2 = syncWrites[j].val & 3;
                else                      f2 = (syncWrites[j].val & 2) ? 1 : 0;
                ++j;
            }
            const int freqHz = (r2 & 0x02) ? 71 : (f2 ? 50 : 60);
            const int len = (freqHz == 71) ? 224 : (freqHz == 60 ? 508 : 512);
            while (i < nw && syncWrites[i].frameCycle < cyc + len) {
                const SyncWrite& w = syncWrites[i];
                const int fixedLine = static_cast<int>(w.frameCycle / cpl);
                if (fixedLine != vline) {
                    ++ndiff;
                    if (++nshown <= 24)
                        neost::log::err("[varline] %s=%02x fc=%d : fixed=L%d/c%d  var=L%d/c%d\n",
                            w.isRes ? "res" : "frq", w.val, w.frameCycle, fixedLine,
                            static_cast<int>(w.frameCycle % cpl), vline,
                            static_cast<int>(w.frameCycle - cyc));
                }
                if (w.isRes) res = w.val & 3; else f50 = (w.val & 2) ? 1 : 0;
                ++i;
            }
            cyc += len; ++vline;
        }
        neost::log::err("[varline] %d/%zu writes misattributed (fixed!=variable) | final drift=%lld cyc\n",
                        ndiff, nw, static_cast<long long>(cyc - static_cast<int64_t>(vline) * cpl));
    }
}

// Auto-test déterministe de la machine Glue (cf. déclaration). Chaque scénario
// injecte des écritures freq/res à des cycles exacts puis vérifie l'état calculé
// contre les valeurs Hatari. Affiche un récap sur stderr ; renvoie true si tout OK.
bool Shifter::outsideHorizontalDe() {
    if (!liveFrameClock_) return true;
    const int64_t fc = liveFrameClock_();
    if (fc < 0) return true;
    int line = 0, cyc = 0;
    realLinePos(fc, line, cyc);
    const glue::Timing& T = glue::timing(bus_.machine, wakestate());
    const bool ntsc = (sync & 0x02) == 0;
    const int on = ntsc ? T.HDE_On_Low_60 : T.HDE_On_Low_50, off = ntsc ? T.HDE_Off_Low_60 : T.HDE_Off_Low_50;
    return cyc < on || cyc >= off;
}

int64_t Shifter::fetchWindowFrom(int64_t fc) {
    if (!liveFrameClock_) return fc;
    const int64_t now = liveFrameClock_();
    if (now < 0 || fc < now) return fc;
    int line = 0, cyc = 0;
    realLinePos(now, line, cyc);
    const int cpl = geometry().cyclesPerLine;
    if (cpl <= 0) return fc;
    const glue::Timing& T = glue::timing(bus_.machine, wakestate());
    const bool ntsc = (sync & 0x02) == 0;
    const int on = ntsc ? T.HDE_On_Low_60 : T.HDE_On_Low_50, off = ntsc ? T.HDE_Off_Low_60 : T.HDE_Off_Low_50;
    const int64_t lineStart = now - cyc;
    const int c = static_cast<int>((fc - lineStart) % cpl);
    const int end = off < cpl ? off : cpl;        // haute résolution : DE court jusqu'à la fin de ligne
    return (c >= on && c < end) ? fc + (end - c) : fc;
}

void Shifter::glueBenchReplay(const std::vector<std::array<int, 4>>& writes, uint8_t sync) {
    frameMode_ = Mode::Low;
    frameSync_ = sync;
    syncGlueFrame();
    glue_.screenRefreshRate = (sync & 0x02) ? 50 : 60;
    resizeFor(frameMode_);
    const int cpl = geometry().cyclesPerLine;
    glue_.syncWrites.clear();
    for (const auto& v : writes)
        glue_.syncWrites.push_back({ v[0] * cpl + v[1], static_cast<uint8_t>(v[3]), v[2] != 0 });
    std::vector<int64_t> starts(1024, 0);                  // plus que toute trame
    glue_.benchLineStarts = &starts;
    glue_.replayGlue();
    glue_.benchLineStarts = nullptr;
    glue_.benchStarts = std::move(starts);
}

Shifter::GlueProbe Shifter::glueBenchLine(int line) const {
    const auto i = static_cast<std::size_t>(line);
    const GlueLine& L = glue_.lines[i];
    return { L.displayStartCycle, L.displayEndCycle, glueLineBytes(line), L.borderMask, glue_.benchStarts[i] };
}

bool Shifter::glueSelfTest() {
    frameMode_ = Mode::Low;                       // STF 50 Hz basse rés
    frameSync_ = 0x02;
    syncGlueFrame();
    resizeFor(frameMode_);
    const int cpl = geometry().cyclesPerLine;     // 512
    int pass = 0, fail = 0;

    // Rejoue une liste d'écritures {line, cycle, isRes(0=freq/1=res), val}.
    auto run = [&](std::vector<std::array<int,4>> writes) {
        glue_.syncWrites.clear();
        for (const auto& v : writes)
            glue_.syncWrites.push_back({ v[0] * cpl + v[1],
                                    static_cast<uint8_t>(v[3]), v[2] != 0 });
        glue_.replayGlue();
    };
    auto chk = [&](const char* name, long got, long want) {
        if (got == want) { ++pass; }
        else { ++fail; neost::log::err("  FAIL %-26s got=%ld want=%ld\n", name, got, want); }
    };
    // Attentes sur la table de la MACHINE COURANTE (STF WS3 ou STE) : les stimuli
    // ci-dessous tombent dans les fenêtres des deux machines, les positions
    // attendues suivent la table.
    const glue::Timing& T = glue::timing(bus_.machine, wakestate());

    // 1. Bordure DROITE : 60 Hz @ cyc 374 puis 50 Hz @ 380, ligne 100.
    run({ {100,374,0,0x00}, {100,380,0,0x02} });
    chk("right DE_start", glue_.lines[100].displayStartCycle, T.HDE_On_Low_50);
    chk("right DE_end",   glue_.lines[100].displayEndCycle,   512 + T.HSync_On_Off_Low);   // cpl-50+inc / cpl-52 STE (RIGHT_OFF)
    chk("right mask",     (glue_.lines[100].borderMask & glue::RIGHT_OFF) ? 1 : 0, 1);

    // 2. Bordure GAUCHE : hi-rés @ 2 puis lo-rés @ 8, ligne 100 (le retour lo doit
    // tomber APRÈS la fenêtre de restauration ≤ HDE_On_Hi — 5 en WS3, 4 en WS1 ;
    // l'ancien stimulus @6 (4 cyc d'écart, impossible sur vrai HW) retombait dans
    // la fenêtre WS3 et annulait le trick, fidèlement).
    run({ {100,2,1,0x02}, {100,8,1,0x00} });
    chk("left DE_start",  glue_.lines[100].displayStartCycle, T.HDE_On_Hi);
    chk("left DE_end",    glue_.lines[100].displayEndCycle,   T.HDE_Off_Low_50);
    chk("left mask",      (glue_.lines[100].borderMask & glue::LEFT_OFF) ? 1 : 0, 1);

    // 3. RIGHT-2 (ligne 60 Hz) : 60 Hz @ 100 puis 50 Hz @ 400, ligne 100.
    run({ {100,100,0,0x00}, {100,400,0,0x02} });
    chk("right-2 DE_end", glue_.lines[100].displayEndCycle,   T.HDE_Off_Low_60);
    chk("right-2 mask",   (glue_.lines[100].borderMask & glue::RIGHT_MINUS_2) ? 1 : 0, 1);

    // 4. Retrait HAUT : 60 Hz @ ligne 10, 50 Hz @ ligne 40.
    run({ {10,100,0,0x00}, {40,100,0,0x02} });
    chk("top nStartHBL",  glue_.vdeOn, 34);                        // VDE_On_60
    chk("top NO_TOP",     (glue_.vOverscan & glue::VO_NO_TOP) ? 1 : 0, 1);
    chk("top nEndHBL",    glue_.vdeOff, 263);                         // bas inchangé

    // 5. Retrait BAS : 60 Hz @ ligne 261.
    run({ {261,100,0,0x00} });
    chk("bottom nEndHBL", glue_.vdeOff, 310);                         // VDE_Off_NoBottom_50

    // 4bis. DE vertical JAMAIS activé ([D] video.c:2920-2923 @ f0736b24) : écran 50 Hz dont la
    // fréquence passe à 60 Hz APRÈS Top_Pos (34) et avant nStartHBL (63) sans
    // revenir à 50 Hz à temps. Le drapeau étant STICKY et noircissant toute la
    // trame, la détection est verrouillée ici AVANT ses trois consommateurs
    // (rendu, compteur vidéo, Timer B event-count).
    run({ {45,100,0,0x00} });
    chk("node NO_DE",     (glue_.vOverscan & glue::VO_NO_DE) ? 1 : 0, 1);
    chk("node bytes",     glueLineBytes(100), 0);                    // raster non avancé
    chk("node timerB",    glue_.liveLineDisplayed(100) ? 1 : 0, 0);        // event-count muet
    // Contre-épreuve : la MÊME bascule AVANT Top_Pos est un retrait de bordure
    // haute ordinaire — surtout pas un écran noir (cas 4 ci-dessus).
    run({ {10,100,0,0x00}, {40,100,0,0x02} });
    chk("node !top",      (glue_.vOverscan & glue::VO_NO_DE) ? 1 : 0, 0);
    chk("node !top bytes", glueLineBytes(100), 160);

    // 6. Écran NORMAL (aucune écriture) : aucune bordure retirée.
    run({});
    chk("normal nStartHBL", glue_.vdeOn, 63);
    chk("normal nEndHBL",   glue_.vdeOff, 263);
    chk("normal DE_start",  glue_.lines[100].displayStartCycle, T.HDE_On_Low_50);
    chk("normal DE_end",    glue_.lines[100].displayEndCycle, T.HDE_Off_Low_50);
    chk("normal trick",     glue_.bordersTrick ? 1 : 0, 0);

    // 7. STOP_MIDDLE : hi-rés @ cyc 100 (entre DE, ≤160), ligne 100.
    run({ {100,100,1,0x02}, {100,500,1,0x00} });
    chk("stopmid DE_end", glue_.lines[100].displayEndCycle, T.HDE_Off_Hi);
    chk("stopmid mask",   (glue_.lines[100].borderMask & glue::STOP_MIDDLE) ? 1 : 0, 1);

    // 8. V2 — med res overscan « No Cooper » : hi @0, lo @12 (retrait gauche
    // conservé), MED pile @20 (LINE_LEFT_MED_CYCLE_1) → la ligne overscan est en
    // MOYENNE résolution, décalage source 0 octet.
    run({ {100,0,1,0x02}, {100,12,1,0x00}, {100,20,1,0x01} });
    chk("medov mask",   (glue_.lines[100].borderMask & glue::OVERSCAN_MED_RES) ? 1 : 0, 1);
    chk("medov left",   (glue_.lines[100].borderMask & glue::LEFT_OFF) ? 1 : 0, 1);
    chk("medov field",  (glue_.lines[100].borderMask & glue::MED_OFFSET_MASK) >> 20, 0);
    chk("medov DE_end", glue_.lines[100].displayEndCycle, T.HDE_Off_Low_50);

    // 9. V2 — hi→MED tôt (≤20) : le retrait gauche devient LEFT_OFF_MED, ligne
    // med overscan avec décalage source 2 octets ([D] video.c:1637 @ f0736b24).
    run({ {100,2,1,0x02}, {100,8,1,0x01} });
    chk("himed mask",  (glue_.lines[100].borderMask & glue::LEFT_OFF_MED) ? 1 : 0, 1);
    chk("himed med",   (glue_.lines[100].borderMask & glue::OVERSCAN_MED_RES) ? 1 : 0, 1);
    chk("himed field", (glue_.lines[100].borderMask & glue::MED_OFFSET_MASK) >> 20, 2);
    chk("himed DE_start", glue_.lines[100].displayStartCycle, T.HDE_On_Hi);

    // 10. V2 — stab med (hi/med/lo, retour lo @16) : retrait gauche low propre,
    // pas de med res, shift 0 ([D] video.c:1704 @ f0736b24).
    run({ {100,2,1,0x02}, {100,8,1,0x01}, {100,16,1,0x00} });
    chk("stabmed med",   (glue_.lines[100].borderMask & glue::OVERSCAN_MED_RES) ? 1 : 0, 0);
    chk("stabmed shift", glue_.lines[100].displayPixelShift, 0);

    // 11. V2 — scroll hardware droite 13 px (hi/med/lo, retour lo @20).
    run({ {100,2,1,0x02}, {100,8,1,0x01}, {100,20,1,0x00} });
    chk("scroll13 shift", glue_.lines[100].displayPixelShift, 13);
    chk("scroll13 med",   (glue_.lines[100].borderMask & glue::OVERSCAN_MED_RES) ? 1 : 0, 0);

    // 11b. Haute tenue 16 cycles puis basse, sans moyenne (ligne de Closure sur STE et en
    // WS2, cf. updateGlueRes) : stabilisée, recopiée comme le stab (LEFT_OFF_MED | HI_STAB).
    // À 20 cycles, retrait gauche simple : seule la fenêtre mesurée est prise.
    run({ {100,0,1,0x02}, {100,8,0,0x02}, {100,16,1,0x00} });
    chk("histab mask", (glue_.lines[100].borderMask & (glue::LEFT_OFF | glue::LEFT_OFF_MED | glue::HI_STAB)),
        glue::LEFT_OFF_MED | glue::HI_STAB);
    chk("histab shift", glue_.lines[100].displayPixelShift, 0);
    chk("histab DE_start", glue_.lines[100].displayStartCycle, T.HDE_On_Hi);
    run({ {100,0,1,0x02}, {100,8,0,0x02}, {100,20,1,0x00} });
    chk("histab 20 mask", (glue_.lines[100].borderMask & (glue::LEFT_OFF | glue::HI_STAB)), glue::LEFT_OFF);
    // Basse rendue au cycle 12 (Big Wobble, Tekila) : retrait simple, qualifié sur STE seulement ; à 8, rien.
    {
        const MachineType old = bus_.machine;
        for (const MachineType m : { MachineType::Ste, MachineType::St }) {
            bus_.machine = m;
            run({ {100,0,1,0x02}, {100,12,1,0x00} });
            chk("low12 mask", glue_.lines[100].borderMask & (glue::LEFT_OFF | glue::LEFT_OFF_LO12),
                glue::LEFT_OFF | (m == MachineType::Ste ? glue::LEFT_OFF_LO12 : 0));
            run({ {99,508,1,0x02}, {100,12,1,0x00} });
            chk("low12 508 mask", glue_.lines[100].borderMask & (glue::LEFT_OFF | glue::LEFT_OFF_LO12),
                glue::LEFT_OFF | (m == MachineType::Ste ? glue::LEFT_OFF_LO12 : 0));
            run({ {100,0,1,0x02}, {100,8,1,0x00} });
            chk("low8 mask", glue_.lines[100].borderMask & (glue::LEFT_OFF | glue::LEFT_OFF_LO12), glue::LEFT_OFF);
        }
        bus_.machine = old;
    }

    // 12. STE seulement — retrait gauche COURT (LEFT_OFF_2_STE) : hi-rés @ 2 puis
    // lo-rés PILE au cycle 4 (HDE_On_Hi) → +20 octets, DE_start 16, écran −8 px.
    if (machineIsSte(bus_.machine)) {
        run({ {100,2,1,0x02}, {100,4,1,0x00} });
        chk("left2ste DE_start", glue_.lines[100].displayStartCycle, T.Preload_Start_Hi + 16);
        chk("left2ste mask",  (glue_.lines[100].borderMask & glue::LEFT_OFF_2_STE) ? 1 : 0, 1);
        chk("left2ste shift", glue_.lines[100].displayPixelShift, -8);
        steBorderFlag_ = true;
        run({ {100,2,1,0x02}, {100,4,1,0x00} });
        chk("left2ste 336 DE_start", glue_.lines[100].displayStartCycle, T.Preload_Start_Hi);
        chk("left2ste 336 extra", scrollCounterAdvance(100), 8);
        run({ {100,2,1,0x02}, {100,8,1,0x00} });
        chk("leftoff 336 one word", scrollCounterAdvance(100), 2);
        steBorderFlag_ = false;

        // Latch 336 px et save-state : mêmes MMIO que le programme oracle.
        // Les horloges synthétiques permettent aussi la coupure ENTRE les deux
        // écritures et pendant le changement différé de fin de ligne.
        const auto oldBeam = beamClock_;
        const auto oldLive = liveFrameClock_;
        int64_t fc = 100;
        beamClock_ = [&] { return fc; };
        setLiveFrameClock({});
        reset(); sync = 2; beginFrame();
        auto save = [&] {
            std::vector<uint8_t> bytes;
            auto ar = StateArchive::saver(bytes); serialize(ar); return bytes;
        };
        auto load = [&](const std::vector<uint8_t>& bytes) {
            auto ar = StateArchive::loader(bytes.data(), bytes.size()); serialize(ar);
            chk("336 state valid", ar.ok(), true);
        };
        write8(0xFF8265, 4);
        const auto armed = save();
        reset(); load(armed);
        fc = 140; write8(0xFF8264, 0);
        chk("336 restore armed <=40", steBorderFlag_, true);
        chk("336 stride", scrollCounterAdvance(), 8);
        const auto active = save();
        reset(); load(active);
        chk("336 restore active", steBorderFlag_, true);
        beginFrame();
        chk("336 persists VBL", steBorderFlag_, true);
        write8(0xFF8265, 0);
        chk("336 clear 8265", steBorderFlag_, false);
        // NOSCROLL n'a pas de fenêtre de temps ([B] ST-4081 feuille 10, cf. write8) : la
        // fenêtre de 40 cycles d'Hatari refusait ces deux séquences.
        load(armed); fc = 144; write8(0xFF8264, 0);
        chk("336 accepts >40", steBorderFlag_, true);
        load(armed); beginFrame(); fc = 104; write8(0xFF8264, 0);
        chk("336 accepts next VBL", steBorderFlag_, true);
        // Un octet $FF8264 > 0 ne touche que le décalage : après $FF8265 > 0, le prefetch reste.
        load(armed); write8(0xFF8264, 3);
        chk("8264 keeps prefetch", hwScrollPrefetch, true);
        chk("8264 offset", hwScrollCount, 3);
        chk("8264 stride prefetch", scrollCounterAdvance(), 8);
        // Ligne ouverte en haute résolution (retrait gauche) : un mot, pas un par plan (E605, STE).
        if (glue_.lines.size() <= 100) glue_.lines.resize(101);
        {
            const uint32_t saved = glue_.lines[100].borderMask;
            glue_.lines[100].borderMask = glue::LEFT_OFF;
            chk("leftoff prefetch 1 word", scrollCounterAdvance(100), 2);
            glue_.lines[100].borderMask = glue::RIGHT_OFF;
            chk("rightoff prefetch 4 words", scrollCounterAdvance(100), 8);
            glue_.lines[100].borderMask = saved;
        }
        // … et sans $FF8265 > 0 préalable (NOSCROLL = 1 depuis le reset) : pas de prefetch.
        reset(); sync = 2; beginFrame(); write8(0xFF8264, 3);
        chk("8264 no prefetch", hwScrollPrefetch, false);
        chk("8264 stride", scrollCounterAdvance(), 0);
        // Mot en $FF8264 : seul l'octet bas compte (D0-D3 pour le Shifter comme pour NOSCROLL).
        bus_.write16(0xFF8264, 0x0500);
        chk("word lo=0 offset", hwScrollCount, 0);
        chk("word lo=0 no 336", steBorderFlag_, false);
        bus_.write16(0xFF8264, 0x0003);
        chk("word lo=3 offset", hwScrollCount, 3);
        chk("word lo=3 prefetch", hwScrollPrefetch, true);
        // Relire $FF8265 recharge NOSCROLL avec le décalage lu ; relire l'octet $FF8264 (sans LDS) n'y touche pas.
        write8(0xFF8265, 5); write8(0xFF8264, 0);
        (void)bus_.read8(0xFF8264);
        chk("8264 read keeps 336", steBorderFlag_, true);
        chk("8265 read value", bus_.read8(0xFF8265), 0);
        chk("8265 read ends 336", steBorderFlag_, false);
        write8(0xFF8264, 3);
        chk("8265 read before", hwScrollPrefetch, false);
        chk("8264 word read value", bus_.read16(0xFF8264) & 0xFF, 3);
        chk("8264 word read prefetch", hwScrollPrefetch, true);
        // RESET (RESB) : NOSCROLL à 1, largeur de ligne et base vidéo à 0 ; le décalage du
        // Shifter reste ([B], cf. resetGlue). Puis $FF820A garde la synchro externe (bit 0).
        write8(0xFF820F, 0x55); write8(0xFF8203, 0x12); write8(0xFF8265, 0); write8(0xFF8264, 0);
        write8(0xFF8265, 5); write8(0xFF8264, 0);
        chk("pre-RESET 336", steBorderFlag_, true);
        resetGlue(false);
        chk("RESET noscroll", noscroll_, true);
        chk("RESET 336 off", steBorderFlag_, false);
        chk("RESET line width", lineWidth, 0);
        chk("RESET video base", static_cast<int>(videoBase), 0);
        chk("RESET sync", sync, 0);
        write8(0xFF8264, 0);
        chk("RESET then 8264=0 no 336", steBorderFlag_, false);
        write8(0xFF820A, 0x03);
        chk("820A ext sync read", read8(0xFF820A), 0xFF);
        write8(0xFF820A, 0x02);
        chk("820A pal read", read8(0xFF820A), 0xFE);
        for (const bool pal : {false, true}) {
            reset(); sync = pal ? 2 : 0; beginFrame();
            const Geometry geo = geometry();
            fc = 100 * geo.cyclesPerLine + 100;
            write8(0xFF8265, 4); fc += 16; write8(0xFF8264, 0);
            chk("336 change delayed", steBorderFlag_, false);
            chk("336 pending", newSteBorderFlag_, true);
            const auto pending = save();
            reset(); load(pending);
            vc_.setLineForTest(100 - geo.dispStartLine); commitAnchor_ = geo.dispStartLine; endVideoLine();
            chk("336 restore pending", steBorderFlag_, true);
            chk("336 metadata before latch", lineScrollSnap_[100], 0x40);
            chk("336 RAM snapshot before latch", lineSnapLen_[100], pal ? 168 : 0);
            const uint32_t base = vc_.lineBase;
            endVideoLine();
            chk("336 committed stride", vc_.lineBase - base, 168);
            chk("336 metadata next line", lineScrollSnap_[101], 0x60);
        }
        reset();
        chk("336 reset", steBorderFlag_, false);

        // Mot réécrit dans la ligne en cours (Shifter::noteRamWrite). Horloge au milieu de l'accès du CPU,
        // basse résolution à 50 Hz : premier mot lu au cycle 66, dernier au cycle 382.
        if (!nativeTiming()) {
            const uint32_t oldBase = videoBase;
            setLiveFrameClock([&] { return fc; });
            sync = 2; videoBase = 0x10000; beginFrame();
            const Geometry geo = geometry();
            for (int i = 0; i < 160; i += 2) bus_.write16(0x10000 + i, 0xFFFF);
            commitAnchor_ = geo.dispStartLine;
            const int64_t line = int64_t(geo.dispStartLine) * geo.cyclesPerLine;
            fc = line + 65;  bus_.write16(0x10000, 0x1111);
            chk("raster write before fetch", fetchedWord(0x10000), 0x1111);
            fc = line + 66;  bus_.write16(0x10000, 0x2222); bus_.write16(0x10000, 0x3333);
            chk("raster write after fetch", fetchedWord(0x10000), 0x1111);
            chk("raster RAM still written", bus_.read16(0x10000), 0x3333);
            fc = line + 381; bus_.write16(0x1009C, 0x4444); bus_.write16(0x1009E, 0x5555);
            chk("raster word 78 fetched", fetchedWord(0x1009C), 0xFFFF);
            chk("raster word 79 not fetched", fetchedWord(0x1009E), 0x5555);
            fc = line + 382; bus_.write8(0x1009F, 0x66);
            chk("raster word 79 fetched, byte write", fetchedWord(0x1009E), 0x5555);
            chk("raster byte in RAM", bus_.read16(0x1009E), 0x5566);
            fc = line + 511; endVideoLine();
            const uint8_t* shown = lineSnap_.data() + std::size_t(geo.dispStartLine) * kLineSnapBytes + kSnapLead;
            chk("raster snapshot first word", shown[0] << 8 | shown[1], 0x1111);
            chk("raster snapshot last word", shown[158] << 8 | shown[159], 0x5555);
            chk("raster next line empty", lateWrites_.size(), 0);
            videoBase = oldBase; reset();
        }
        beamClock_ = oldBeam; setLiveFrameClock(oldLive);
    }

    // B15 — compteur et fetch vidéo repliés sur 22 bits ; $FF8261 (Shifter seul) et
    // res 3 (Shifter arrêté, scroll hard Troed/Sync). Horloges synthétiques.
    {
        const auto oldBeam = beamClock_;
        const auto oldLive = liveFrameClock_;
        int64_t fc = 0;
        beamClock_      = [&] { return fc; };
        setLiveFrameClock([&] { return fc; });
        // 1. Le compteur avance au-delà de $3FFFFF → reprend en $000000.
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x3FFF00; beginFrame();
        chk("b15 frame base", vc_.frameBase, 0x3FFF00);
        vc_.setLineForTest(0); commitAnchor_ = 63;
        endVideoLine(); endVideoLine();                  // +160 +160 = $400040
        chk("b15 counter wraps", vc_.lineBase, 0x40);
        // 2. Le fetch d'une ligne qui chevauche $3FFFFF relit le BAS de la RAM.
        {
            const uint32_t probe = 0x18;                 // groupe 19 de la ligne à $3FFF80
            uint16_t saved[4];
            for (int i = 0; i < 4; ++i) saved[i] = bus_.read16(probe + 2u * i);
            bus_.write16(probe, 0x8000); bus_.write16(probe + 2, 0);
            bus_.write16(probe + 4, 0);  bus_.write16(probe + 6, 0);
            vc_.setLineForTest(0x3FFF80, 0);
            uint8_t ix[660];
            decodeLineIndices(0, ix);
            chk("b15 fetch wraps px", ix[19 * 16], 1);
            chk("b15 fetch wraps px+1", ix[19 * 16 + 1], 0);
            for (int i = 0; i < 4; ++i) bus_.write16(probe + 2u * i, saved[i]);
        }
        // 3. Écriture du compteur (STE) : octet haut limité à 6 bits.
        if (machineIsSte(bus_.machine)) {
            fc = 10;                                     // bordure haute → immédiat
            write8(0xFF8205, 0xFF);
            chk("b15 8205 masked", (vc_.lineBase >> 16) & 0xFF, 0x3F);
        }

        // 4. $FF8261 : Shifter seul — ni écriture Glue datée, ni mode Glue changé.
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000; beginFrame();
        fc = 100 * cpl + 200;
        write8(0xFF8261, 1);
        chk("8261 shifter res", shifterRes_, 1);
        chk("8261 glue untouched", static_cast<int>(mode), 0);
        chk("8261 no glue write", static_cast<long>(glue_.syncWrites.size()), 0);
        chk("8261 read back", read8(0xFF8261) & 3, 1);
        // Mot vers $FF8260 : l'octet bas ($8261) est ignoré par le Shifter.
        bus_.write16(0xFF8260, 0x0003);
        chk("8260 word: glue gets high byte", static_cast<int>(mode), 0);
        chk("8260 word: shifter ignores low", shifterRes_, 0);
        write8(0xFF8260, 0);

        // 5. Scroll hard « Shifter arrêté » : durée d'arrêt → décalage / AddressInc.
        auto stop = [&](int from, int to) {
            reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000; beginFrame();
            fc = 100 * cpl + from; write8(0xFF8261, 3);
            fc = 100 * cpl + to;   write8(0xFF8261, 0);
        };
        stop(68, 80);
        chk("stop 12cyc line",  shifterStopLine_, 100);
        chk("stop 12cyc shift", shifterStopShift_, -4);
        chk("stop 12cyc inc",   vc_.stopInc, -2);
        stop(68, 84);  chk("stop 16cyc shift", shifterStopShift_, 0);
                       chk("stop 16cyc inc",   vc_.stopInc, 0);
        stop(68, 88);  chk("stop 20cyc shift", shifterStopShift_, -12);
                       chk("stop 20cyc inc",   vc_.stopInc, -6);
        stop(68, 92);  chk("stop 24cyc shift", shifterStopShift_, -8);
        stop(68, 108); chk("stop too long",    shifterStopLine_, -1);
        stop(40, 56);  chk("stop before DE",   shifterStopLine_, -1);
        stop(64, 66);  chk("stop return < 72", shifterStopLine_, -1);   // retour avant 64+8
        // Arrêt qui chevauche le HBL : durée réelle de centaines de cycles, pas le
        // trick. Hatari passerait le « ≤ 32 » (cycles-ligne 84 − 400 < 0) et la
        // normalisation modulo 16 en faisait −12 px / −6 octets à chaque ligne.
        auto stopX = [&](int from, int to) {
            reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000; beginFrame();
            fc = 100 * cpl + from; write8(0xFF8261, 3);
            fc = 101 * cpl + to;   write8(0xFF8261, 0);
        };
        stopX(400, 84);  chk("stop across HBL line",  shifterStopLine_, -1);
                         chk("stop across HBL inc",   vc_.stopInc, 0);
                         chk("stop across HBL shift", shifterStopShift_, 0);
        stopX(100, 110); chk("stop next line +10",    shifterStopLine_, -1);   // ≤ 32 en cycles-ligne seulement
        // Datation sur la grille RÉELLE : une bascule 60 Hz au début de la ligne 99
        // (retour 50 Hz en cours de ligne) la raccourcit à 508 cycles → la ligne 100
        // commence 4 cycles plus tôt que la grille nominale. Arrêt daté 60/72 en
        // nominal (refusé : < 64), 64/76 en réel (trick 12 cycles → −4 px).
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000; beginFrame();
        fc = 98 * cpl + 500; write8(0xFF820A, 0);
        fc = 99 * cpl + 200; write8(0xFF820A, 2);
        fc = 100 * cpl + 60; write8(0xFF8261, 3);
        fc = 100 * cpl + 72; write8(0xFF8261, 0);
        if (lineLenAttrEnv()) {
            chk("real grid line 100 start", static_cast<long>(glue_.lineStart[100]), static_cast<long>(100 * cpl - 4));
            chk("real grid stop line",  shifterStopLine_, 100);
            chk("real grid stop shift", shifterStopShift_, -4);
        } else {                                         // A/B NEOST_LINELEN_ATTR=0 : grille nominale
            chk("nominal grid no stop", shifterStopLine_, -1);
        }
        // AddressInc appliqué à la fin de la ligne du stop.
        stop(68, 80);
        vc_.setLineForTest(37); commitAnchor_ = 63;
        {
            const uint32_t b0 = vc_.lineBase;
            endVideoLine();
            chk("stop line stride", vc_.lineBase - b0, 158);
            const uint32_t b1 = vc_.lineBase;
            endVideoLine();
            chk("stop next stride", vc_.lineBase - b1, 160);
        }

        // 6. Rendu : lignes après le stop décalées de 4 px à gauche (bordure gauche
        // comprise), la ligne du stop intacte. RAM : p0=$0F00 (px 4-7), p1=$FFFF.
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        palette.fill(0x0000); palette[0] = 0x0070;
        palette[2] = palette[4] = 0x0007;                // fond (plans normaux / tournés)
        palette[3] = palette[6] = 0x0700;                // px 4-7
        beginFrame();
        for (uint32_t a = 0x20000; a < 0x30000; a += 8) {
            bus_.write16(a, 0x0F00); bus_.write16(a + 2, 0xFFFF);
            bus_.write16(a + 4, 0);  bus_.write16(a + 6, 0);
        }
        commitScanline(99);
        fc = 100 * cpl + 68; write8(0xFF8261, 3);
        fc = 100 * cpl + 80; write8(0xFF8261, 0);
        commitScanline(262);
        for (int y = 0; y < curAH_; ++y) renderLine(y);
        finishFrame();
        {
            const int ds0 = geometry().dispStartLine;
            const uint32_t* r100 = frame_.data() + static_cast<std::size_t>(activeY_ + 100 - ds0) * curW_;
            const uint32_t* r150 = frame_.data() + static_cast<std::size_t>(activeY_ + 150 - ds0) * curW_;
            const uint32_t red = stColorToArgb(0x0700), blue = stColorToArgb(0x0007),
                           green = stColorToArgb(0x0070);
            chk("stop render line px4",   r100[activeX_ + 4], red);
            chk("stop render line px0",   r100[activeX_ + 0], blue);
            chk("stop render next px0",   r150[activeX_ + 0], red);
            chk("stop render next px4",   r150[activeX_ + 4], blue);
            chk("stop render next border", r150[activeX_ - 4], blue);
            chk("stop render next tail",  r150[activeX_ + 318], green);
        }

        // 7. Shifter laissé arrêté pendant une ligne : aire active noire, bordures intactes.
        // Ordre RÉEL des événements : écriture puis commit de la ligne au HBL (fin
        // de ligne). Arrêt posé après le DE de 99, levé après le DE de 100 : c'est
        // la ligne 100 qui n'a sorti aucun pixel, la 99 est intacte.
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        palette.fill(0x0777); palette[0] = 0x0070;
        beginFrame();
        for (uint32_t a = 0x20000; a < 0x30000; a += 2) bus_.write16(a, 0xFFFF);
        commitScanline(98);
        fc = 99 * cpl + 400; write8(0xFF8261, 3);
        commitScanline(99);
        fc = 100 * cpl + 400; write8(0xFF8261, 0);
        commitScanline(100);
        commitScanline(262);
        for (int y = 0; y < curAH_; ++y) renderLine(y);
        finishFrame();
        {
            const int ds0 = geometry().dispStartLine;
            const uint32_t* r100 = frame_.data() + static_cast<std::size_t>(activeY_ + 100 - ds0) * curW_;
            const uint32_t* r101 = frame_.data() + static_cast<std::size_t>(activeY_ + 101 - ds0) * curW_;
            const uint32_t* r99  = frame_.data() + static_cast<std::size_t>(activeY_ + 99 - ds0) * curW_;
            chk("line before stop pixels", r99[activeX_ + 100], stColorToArgb(0x0777));
            chk("stopped line black",  r100[activeX_ + 100], 0xFF000000u);
            chk("stopped line border", r100[activeX_ - 10], stColorToArgb(0x0070));
            chk("running line pixels", r101[activeX_ + 100], stColorToArgb(0x0777));
        }
        // 8. Save-state : la résolution Shifter et le stop en attente survivent.
        stop(68, 88);
        {
            std::vector<uint8_t> st;
            auto sv = StateArchive::saver(st); serialize(sv);
            reset();
            auto ld = StateArchive::loader(st.data(), st.size()); serialize(ld);
            chk("stop state valid", ld.ok(), true);
            chk("stop state shift", shifterStopShift_, -12);
            chk("stop state inc",   vc_.stopInc, -6);
        }
        reset();
        beamClock_ = oldBeam; setLiveFrameClock(oldLive);
    }

    // VBlank : limites du comparateur502, quatre checks et forçage par VSYNC.
    auto vb = [&](int hz, std::vector<std::array<int,4>> writes) {
        reset(); mode = Mode::Low; sync = hz == 50 ? 2 : 0; beginFrame();
        for (const auto& w : writes)
            glue_.syncWrites.push_back({w[0] * geometry().cyclesPerLine + w[1],
                                   static_cast<uint8_t>(w[3]), w[2] != 0});
    };
    vb(50, {});
    chk("vblank PAL off before", glue_.vblankAtLine(24), true);
    chk("vblank PAL off after", glue_.vblankAtLine(25), false);
    chk("vblank PAL on before", glue_.vblankAtLine(307), false);
    chk("vblank PAL on after", glue_.vblankAtLine(308), true);
    vb(60, {});
    chk("vblank NTSC off before", glue_.vblankAtLine(15), true);
    chk("vblank NTSC off after", glue_.vblankAtLine(16), false);
    chk("vblank NTSC on before", glue_.vblankAtLine(257), false);
    chk("vblank NTSC on after", glue_.vblankAtLine(258), true);
    for (int hz : {50,60}) for (bool on : {false,true}) {
        const int checkLine = hz == 50 ? (on ? 307 : 24) : (on ? 257 : 15);
        for (int cycle : {502,503}) {
            vb(hz, {{checkLine,cycle,0,hz == 50 ? 0 : 2}});
            chk("vblank freq502 deadline", glue_.vblankAtLine(checkLine + 1),
                cycle == 502 ? !on : on);
        }
    }
    if (!machineIsSte(bus_.machine)) {
        vb(50, {{307,503,1,2}});
        chk("vblank STF res lead", glue_.vblankAtLine(308), false);
        vb(50, {{307,504,1,2}});
        chk("vblank STF res late", glue_.vblankAtLine(308), true);
    }
    vb(50, {{307,500,0,0}, {308,0,0,2}});
    chk("vblank missed check", glue_.vblankAtLine(308), false);
    chk("vblank VSYNC310", glue_.vblankAtLine(310), true);
    vb(60, {{257,500,0,2}, {258,0,0,0}});
    chk("vblank missed NTSC check", glue_.vblankAtLine(258), false);
    chk("vblank VSYNC260", glue_.vblankAtLine(260), true);
    // Grille réelle : une écriture avant502 dans la ligne307 raccourcie doit
    // être attribuée à cette ligne, sans réutiliser la grille nominale.
    if (lineLenAttrEnv()) {
        vb(50, {});
        const int64_t start = int64_t(307) * geometry().cyclesPerLine - 64;
        glue_.lineStart[307] = start; glue_.lineStart[308] = start + 508;
        glue_.syncWrites.push_back({static_cast<int32_t>(start + 503),0,false});
        chk("vblank real grid deadline", glue_.vblankAtLine(308), true);
    }
    // La copie de ligne VBlank ne crédite ni octets, ni prefetch/line-offset.
    vb(50, {});
    vc_.setLineForTest(245); commitAnchor_ = 63; lineWidth = 7;
    hwScrollCount = 4; hwScrollPrefetch = true;
    const uint32_t oldBase = vc_.lineBase;
    endVideoLine();
    chk("vblank no counter stride", vc_.lineBase, oldBase);
    chk("vblank no RAM snapshot", lineSnapLen_[308], 0);
    // Bordure basse : un moteur single-buffer efface la RAM APRÈS le HBL.
    // Le replay doit garder les pixels balayés, y compris au-delà de curAH_.
    // Contre-épreuve sans retrait : les mêmes lignes restent en couleur de bord.
    for (bool openBottom : {false, true}) {
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        palette.fill(0x0700); palette[0] = 0x0070;
        beginFrame();
        // Tous les plans : rouge, indépendamment des mots sautés par le trick. Avant les écritures
        // de synchro : elles sont datées après l'horloge du test, et une écriture en RAM avance la Glue.
        for (uint32_t a = 0x20000; a < 0x30000; a += 2) bus_.write16(a, 0xFFFF);
        if (openBottom) {
            glue_.syncWrites.push_back({262 * geometry().cyclesPerLine + 420, 0, false});
            glue_.syncWrites.push_back({263 * geometry().cyclesPerLine + 40, 2, false});
        }
        commitScanline(280);
        chk("bottom live snapshot", lineSnapLen_[280] > 0, openBottom);
        const uint32_t capturedBase = vc_.lineBase;
        commitScanline(280);
        chk("bottom commit idempotent", vc_.lineBase, capturedBase);
        for (uint32_t a = 0x20000; a < 0x30000; a += 2) bus_.write16(a, 0);
        finishFrame();
        const int row = activeY_ + 280 - geometry().dispStartLine;
        chk("bottom pixels survive erase", frame_[row * curW_ + activeX_ + 32],
            stColorToArgb(openBottom ? 0x0700 : 0x0070));
        // VBLANK : noir de la ligne 308 à la fin du tampon, par les deux chemins de rendu
        // (écran ordinaire et rendu fenêtré). La ligne 307 garde sa bordure.
        const int off = activeY_ + 308 - geometry().dispStartLine;
        chk("vblank black", frame_[off * curW_ + 5], 0xFF000000u);
        chk("vblank black to the end", frame_[curH_ * curW_ - 1], 0xFF000000u);
        chk("last border line", frame_[(off - 1) * curW_ + 5], stColorToArgb(0x0070));
    }
    // Sans écriture palette ni bordure élargie, les lignes NO_DE et STOP_MIDDLE
    // doivent quand même être masquées par le rendu final. BLANK consomme la
    // RAM, NO_DE ne la consomme pas ; STOP_MIDDLE n'en lit que 54 octets.
    for (int trick = 0; trick < 3; ++trick) {
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        palette.fill(0x0777); palette[0] = 0x0070;
        beginFrame();
        const int first = trick == 0 ? 28 : trick == 1 ? 20 : 100;
        const int last = trick == 0 ? 76 : trick == 1 ? 52 : 200;
        for (uint32_t a = 0x20000; a < 0x30000; a += 2) bus_.write16(a, 0xFFFF);
        // Comme en exécution : les écritures de 100 n'existent pas au HBL 99.
        commitScanline(99);
        glue_.syncWrites.push_back({100 * cpl + first, uint8_t(trick == 0 ? 0 : 2), trick != 0});
        glue_.syncWrites.push_back({100 * cpl + last, uint8_t(trick == 0 ? 2 : 0), trick != 0});
        const uint32_t before = vc_.lineBase;
        commitScanline(100);
        chk("masked line stride", vc_.lineBase - before, trick == 0 ? 162 : trick == 1 ? 0 : 54);
        chk("masked no palette", spec512Active_, false);
        for (int y = 0; y < curAH_; ++y) renderLine(y);
        finishFrame();
        const int row = activeY_ + 100 - geometry().dispStartLine;
        // BLANK coupe la vidéo : noir. Sans DE, la bordure sort la couleur 0.
        chk("masked line pixels", frame_[row * curW_ + activeX_ + 250],
            trick == 0 ? 0xFF000000u : stColorToArgb(0x0070));
        if (trick != 0) chk("masked no expanded border", glue_.bordersTrick, false);
    }
    // Haute résolution tenue de 508 à 28, 32, 52 puis 56 : le retour décide entre gauche ouverte et 14 octets.
    for (int back : {28, 32, 52, 56}) {
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        beginFrame();
        commitScanline(98);
        glue_.syncWrites.push_back({99 * cpl + 508, 2, true});
        commitScanline(99);
        glue_.syncWrites.push_back({100 * cpl + back, 0, true});
        commitScanline(100);
        chk("late left return bytes", glueLineBytes(100), back == 32 || back == 52 ? 14 : 186);
    }
    // Stabilisation de Closure et de No Cooper : basse rendue à 8, puis moyenne et basse entre 32 et 54. Gauche ouverte.
    reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
    beginFrame();
    commitScanline(98);
    glue_.syncWrites.push_back({99 * cpl + 508, 2, true});
    commitScanline(99);
    for (int k = 0; k < 3; ++k) glue_.syncWrites.push_back({100 * cpl + (k == 0 ? 8 : 24 + 12 * k), static_cast<uint8_t>(k == 1), true});
    commitScanline(100);
    chk("stabiliser after left return", glueLineBytes(100), 186);
    // HSYNC manqué, haute résolution posée à 440. Droite ouverte : un retour juste après le HSYNC prolonge DE. Trop tôt, trop tard
    // ou au-delà de la fenêtre de la machine, rien de tel. Droite fermée, bascule répétée : une ligne vide sur deux.
    {
        const auto& T = glue::timing(bus_.machine, wakestate());
        const int hs = cpl + T.HSync_On_Off_Low;
        const bool ste = bus_.machine == MachineType::Ste || bus_.machine == MachineType::MegaSte;
        for (const int back : {0, 4, 12, 28}) {
            const bool inside = back == 4 || (back == 12 && !ste);
            reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
            beginFrame();
            glue_.syncWrites.push_back({100 * cpl + T.HDE_Off_Low_60 + 3, 0, false});
            glue_.syncWrites.push_back({100 * cpl + T.HDE_Off_Low_60 + 11, 2, false});
            glue_.syncWrites.push_back({100 * cpl + 440, 2, true});
            glue_.syncWrites.push_back({100 * cpl + hs + back, 0, true});
            commitScanline(100);
            const uint32_t before = vc_.lineBase;
            commitScanline(101);
            chk("missed HSYNC carries DE", (glue_.lines[101].borderMask & glue::LINE_CARRY) != 0, inside);
            if (inside) {
                chk("missed HSYNC total", glueLineBytes(100) + glueLineBytes(101), 204 + 256);
                chk("missed HSYNC stride", vc_.lineBase - before, glueLineBytes(101));
                chk("missed HSYNC black line", (glue_.lines[101].borderMask & glue::BLANK) != 0, true);
                chk("missed HSYNC next line", glueLineBytes(102), 160);
                chk("missed HSYNC extra line", glue_.blankLines, 1);
            }
            reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
            beginFrame();
            std::vector<std::array<int, 4>> writes;
            for (int l = 100; l < 103; ++l) {
                writes.push_back({l, 440, 1, 2});
                writes.push_back({l, hs + back, 1, 0});
            }
            glueBenchReplay(writes, 0x02);
            chk("repeated missed HSYNC, line 1", glueLineBytes(101), back == 0 ? 160 : 0);
            chk("repeated missed HSYNC, line 2", glueLineBytes(102), back == 0 || inside ? 160 : 0);
            chk("repeated missed HSYNC, line 3", glueLineBytes(103), back == 0 ? 160 : 0);
        }
    }
    // NO_SYNC/SYNC_HIGH : une ligne sans DE inhibe l'avance vidéo et Timer B,
    // puis la fenêtre verticale gagne une ligne. Un retour AVANT le comparateur
    // HSYNC concerné annule le masque de la ligne suivante et cette extension.
    for (bool highSync : {false, true}) for (bool cancel : {false, true}) {
        reset(); mode = Mode::Low; sync = 2; videoBase = 0x20000;
        palette.fill(0x0777); palette[0] = 0x0070;
        beginFrame();
        for (uint32_t a = 0x20000; a < 0x30000; a += 2) bus_.write16(a, 0xFFFF);
        commitScanline(99);
        const int first = highSync ? 480 : 420;
        const int last = highSync ? (cancel ? 496 : 524) : (cancel ? 448 : 480);
        glue_.syncWrites.push_back({100 * cpl + first, 2, true});
        glue_.liveGlueCatchUp(100);
        chk("sync pending blank", glue_.blankLines, 1);
        // Retour SYNC_HIGH non annulé sur la ligne suivante : servir le HBL
        // avant d'injecter cette écriture, comme le ferait le CPU.
        if (last >= cpl) commitScanline(100);
        glue_.syncWrites.push_back({100 * cpl + last, 0, true});
        glue_.liveGlueCatchUp(last >= cpl ? 101 : 100);
        if (last < cpl) commitScanline(100);
        chk("sync blank count", glue_.blankLines, cancel ? 0 : 1);
        const uint32_t mask = highSync ? glue::SYNC_HIGH : glue::NO_SYNC;
        chk("sync current mask", (glue_.lines[100].borderMask & mask) != 0, !cancel);
        chk("sync next no count", (glue_.lines[101].borderMask & glue::NO_COUNT) != 0, !cancel);
        chk("sync next Timer B", glue_.liveLineDisplayed(101), cancel);
        const uint32_t before = vc_.lineBase;
        commitScanline(101);
        chk("sync next stride", vc_.lineBase - before, cancel ? 160 : 0);
        chk("sync following stride", glueLineBytes(102), 160);
        chk("sync bottom extended", glue_.liveLineDisplayed(263), !cancel);
        chk("sync after bottom", glue_.liveLineDisplayed(264), false);
        commitScanline(263);
        chk("sync total bytes", vc_.lineBase - vc_.frameBase, 32000);
        for (int y = 0; y < curAH_; ++y) renderLine(y);
        finishFrame();
        const int nextRow = activeY_ + 101 - geometry().dispStartLine;
        const int bottomRow = activeY_ + 263 - geometry().dispStartLine;
        chk("sync next pixels", frame_[nextRow * curW_ + activeX_ + 100],
            stColorToArgb(cancel ? 0x0777 : 0x0070));
        chk("sync bottom pixels", frame_[bottomRow * curW_ + activeX_ + 100],
            stColorToArgb(cancel ? 0x0070 : 0x0777));
        chk("sync replay blank count", glue_.blankLines, cancel ? 0 : 1);
    }
    // Le signal est entièrement reconstructible avec les champs déjà sauvés.
    vb(50, {{307,500,0,0}, {308,0,0,2}});
    std::vector<uint8_t> state;
    auto save = StateArchive::saver(state); serialize(save);
    reset();
    auto load = StateArchive::loader(state.data(), state.size()); serialize(load);
    chk("vblank state valid", load.ok(), true);
    chk("vblank state missed check", glue_.vblankAtLine(308), false);
    chk("vblank state vsync", glue_.vblankAtLine(310), true);
    reset();

    // Régression shforstv : Timer B demande N+1 pendant N, puis le hi/lo
    // de fin N annule un retrait gauche. N+1 doit retrouver son
    // départ nominal après cette annulation, sinon 44 octets se perdent.
    {
        const auto oldClock = liveFrameClock_;
        const auto oldMachine = bus_.machine;
        bus_.machine = MachineType::St;
        int64_t fc = 100 * cpl + 400;
        setLiveFrameClock([&] { return fc; });
        reset(); mode = Mode::Low; sync = 2; beginFrame();
        glue_.liveGlueCatchUp(101);
        chk("future line prepared", glue_.liveLine, 101);
        auto put = [&](int line, int cycle, bool res, uint8_t value) {
            fc = int64_t(line) * cpl + cycle;
            glue_.syncWrites.push_back({int32_t(fc), value, res});
            glue_.liveGlueCatchUp(line);
        };
        put(100, 444, true, 2); put(100, 456, true, 0);
        put(101, 28, false, 0); put(101, 36, false, 2);
        put(101, 376, false, 0); put(101, 384, false, 2);
        fc = 102 * cpl; glue_.liveGlueCatchUp(102);
        chk("late border live start", glue_.lines[101].displayStartCycle, glue::timing(bus_.machine, wakestate()).HDE_On_Low_50);
        chk("late border live bytes", glueLineBytes(101), 204);
        const int liveBytes = glueLineBytes(101);
        glue_.replayGlue();
        chk("late border replay bytes", glueLineBytes(101), liveBytes);
        bus_.machine = oldMachine; setLiveFrameClock(oldClock); reset();
    }

    neost::log::err("[glue-selftest] %d OK, %d FAIL\n", pass, fail);
    return fail == 0;
}


// A32 : recopie dans la Glue ce qu'elle doit savoir de la trame verrouillée et de la machine.
void Shifter::syncGlueFrame() {
    glue_.frame.mode     = static_cast<int>(frameMode_);
    glue_.frame.sync     = frameSync_;
    glue_.frame.startRes = frameStartRes_;
    glue_.frame.geo      = geometryFor(frameMode_, frameSync_);
}

// Latch 336 px du STE vu par la ligne : celui capturé à son commit s'il existe, sinon le courant.
bool Shifter::lineBorder336(int line) const {
    const bool snapped = line >= 0 && line < static_cast<int>(lineScrollSnap_.size())
                         && (lineScrollSnap_[line] & 0x40);
    return snapped ? (lineScrollSnap_[line] & 0x20) != 0 : steBorderFlag_;
}
