// =============================================================================
//  VideoCounter.cpp — le COMPTEUR VIDÉO et l'avance du faisceau (A32, 2026-08-28).
//
//  Rôle 3 des six que portait Shifter.cpp : l'adresse vidéo courante lue en
//  $FF8205/07/09, son avance par ligne (endVideoLine), le commit d'une scanline,
//  le restart mi-trame (RestartVideoCounter) et la position du faisceau.
//
//  C'est ici que vivait le pire du fichier : `videoCounter()` faisait 208 lignes
//  et se déclarait `const` tout en avançant la machine Glue à travers QUATRE
//  `const_cast`. Elle n'est plus const (A32) — son seul appelant, Shifter::read8,
//  ne l'est pas non plus.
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

// Octets RÉELLEMENT lus par le shifter sur la scanline `scanline` (hors line-offset
// STE et scroll, ajoutés par l'appelant) : 160 nominal, modulé par les drapeaux de
// bordure de la machine Glue (port BORDERBYTES_* / Video_CopyScreenLineColor). Sans
// écriture freq/res cette trame (cas ultra-majoritaire), renvoie le bpl nominal.
// Ancre verticale du commit de scanlines (endVideoLine/commitScanline) : la 1ʳᵉ
// scanline dont le commit avance le compteur vidéo. Base = glue_.liveStartHBL (sticky,
// chemin historique, zéro régression hors tricks). Sur une trame à écritures
// freq/res, la fenêtre verticale RÉELLE fait foi : glue_.startHBL (machine Glue
// LIVE, port fidèle du nStartHBL d'Hatari — une paire 60/50 trop tôt dans la
// ligne n'ouvre PAS le haut, contrairement au sticky). max() : un vrai retrait
// haut donne 34 des deux côtés ; le sticky bogus (34 vs Glue 63) suit la Glue.
// LATCHÉE au 1er commit de la trame (reset à beginFrame) : si la Glue re-ferme le
// haut APRÈS le début des commits, l'ancre ne bouge plus — sl reste monotone et
// lineSnap_/vc_.lineY gardent une indexation stable (verrou Cuddly conservé).
int Shifter::commitAnchor() {
    if (commitAnchor_ >= 0) return commitAnchor_;
    int a = glue_.liveStartHBL;
    if (frameMode_ != Mode::High && !glue_.syncWrites.empty() && glue_.vdeOn > a)
        a = glue_.vdeOn;
    return a;
}

// Fin de Video_CopyScreenLine ([D] video.c:3853-3873 @ f0736b24), adaptée au modèle NeoST : la
// ligne active vient d'être décodée → le compteur vidéo avance de son stride réel,
// puis les modifications STE différées pendant la ligne s'appliquent, dans l'ordre
// d'Hatari : scroll-prefetch (+1 mot), line-offset, offset compteur ($FF8205/07/09
// écrits pendant le DE), nouveau scroll fin, nouvelle largeur de ligne.
void Shifter::endVideoLine() {
    // Stride réel de la scanline qui se termine : les retraits de bordure de CETTE
    // ligne modifient le nombre d'octets lus (accumulation inter-lignes — la
    // calibration fullscreen d'Enchanted Land mesure $FF8209 à travers des lignes
    // élargies/raccourcies). Sans trick, glueLineBytes == bpl (chemin historique).
    if (!glue_.syncWrites.empty())
        glue_.liveGlueCatchUp(commitAnchor() + vc_.lineY);
    // Ancre verticale du commit : commitAnchor() = max(glue_.liveStartHBL, glue_.startHBL)
    // sur une trame à tricks, LATCHÉE au 1er commit de la trame (cf. déclaration).
    // glue_.liveStartHBL (sticky) passe à 34 sur TOUTE bascule 60 Hz avant la ligne 63 —
    // y compris une paire 60/50 qui n'ouvre PAS réellement le haut (Hatari exige que
    // le 60 Hz couvre la comparaison de fin de ligne 33). La calibration de Lethal
    // Xcess émet une telle paire à la ligne 32 : committer sur l'ancre sticky 34
    // faisait avancer le compteur vidéo de 29 lignes de bordure haute (160 octets
    // chacune, glueLineBytes ne connaissant pas la fenêtre VERTICALE) → le poll
    // $FF8209 de fin de trame lisait base+228 lignes au lieu de base+199 → le jeu
    // croyait son overscan ouvert → écran en jeu déchiré puis chargements en échec
    // (2026-07-12, oracle Hatari byte-exact sur ce poll).
    if (commitAnchor_ < 0) commitAnchor_ = commitAnchor();   // latch au 1er commit
    const int sl  = commitAnchor_ + vc_.lineY;
    const int bpl = glueLineBytes(sl);
    if (writeLog_) writeLog_->noteLine(sl, vc_.lineBase & kVideoAddrMask, bpl);   // inspecteur : observation
    // Capture les octets que le shifter vient de lire sur CETTE ligne (échantillon
    // daté au faisceau, cf. lineSnap_) : bpl + marge d'arrondi au groupe de 16 px
    // du décodage fenêtré (+ avance scroll STE). En basse résolution PAL sur ST/STE,
    // une bascule tardive peut faire rejouer toute la trame par le modèle du Shifter.
    // Capturer aussi les lignes précédentes : la RAM peut changer après leur balayage.
    // DEBUG (NEOST_NO_SNAP=1) : neutralise la capture par-ligne → renderGlueFrame
    // retombe sur la relecture RAM de fin de trame. Discrimine « instant de capture
    // faux » vs « autre cause » quand un moteur redessine en course avec le faisceau.
    static const bool noSnap = envFlag("NEOST_NO_SNAP", false);
    const bool modelCapture = frameMode_ == Mode::Low && (frameSync_ & 2) != 0
        && (machineIsSte(bus_.machine) || machineHasWakeState(bus_.machine));
    if (!noSnap && (modelCapture || !glue_.syncWrites.empty() || spec512Active_ || shifterStopLine_ >= 0 || !scrollWrites_.empty() || counterWritten_ || !lateWrites_.empty()) && bpl > 0 &&
        sl >= 0 && sl < static_cast<int>(lineSnapLen_.size())) {
        int n = bpl + scrollCounterAdvance(sl) + 8;
        if (n > kLineSnapBytes - kSnapLead) n = kLineSnapBytes - kSnapLead;
        uint8_t* snap = lineSnap_.data() + static_cast<std::size_t>(sl) * kLineSnapBytes;
        // kSnapLead octets de garde AVANT la base de ligne (offsets sources
        // négatifs du scroll hard, cf. déclaration kSnapLead) puis la ligne.
        const uint32_t start = (vc_.lineBase - kSnapLead) & kVideoAddrMask;
        const uint32_t end = start + n + kSnapLead;
        if (vc_.spliceCount == 0 && end <= kVideoAddrMask + 1 && end <= bus_.mmuFastLimitNow()) {
            std::memcpy(snap, bus_.ram.data() + start, n + kSnapLead);
        } else {
            const int64_t frameStart = bus_.cpu && liveFrameClock_
                ? bus_.cpu->busClockNow() - liveFrameClock_() : 0;
            const int64_t lineStart = sl <= glue_.liveLine && lineLenAttrEnv()
                ? glue_.lineStart[sl] : int64_t(sl) * geometry().cyclesPerLine;
            int fetchStart = geometry().lineStartCycle;
            if (glue_.lines[sl].displayStartCycle >= 0)
                fetchStart = glue_.lines[sl].displayStartCycle - glue::timing(bus_.machine, wakestate()).inc;
            if (hwScrollCount && hwScrollPrefetch) fetchStart -= 16;
            // [B] ST-4081 feuille 21 (ST4081S.PDF, sha256 935c4dd9), PL025 à PL030 : DCYC = TIME1,
            // ADDRSELB et VIDEN, un par créneau vidéo. [D] GSTMCU mcucontrol.v:190-195 @ 4a6db7cc : le premier front montant LOAD est à DE+6 cycles, puis tous les 4 cycles.
            // Relevé par tools/probe_video_load.py. [A] ijor, ST (Atari-Forum p300174) : LOAD remonte 26 ns après la chute
            // d'AS, dans le créneau pris ici.
            // [B] STE : 750 ns, donc 6 cycles. ST-4081 f. 29 : DE sort sur M2CLOCK↑ (demi-période 14 de 16 MHz) ; f. 20 : VIDEN suit à 9
            // du créneau suivant ; chronogramme d'Atari du 4 avril 1988 (4081NEW.PDF p. 57, sha256 bb4a61be…) : /DCYC remonte à 6.
            // [F] ST : 3 à 6 cycles selon l'état de réveil (Steven Seagal, cité en p336050), 6 ici pour tous. Tranché
            // par : ce délai relevé état par état.
            // La date ne sert qu'hors RAM (Bus::videoRead16At : la RAM se relit au commit) ;
            // le compteur vc.load_phase_st y est posé, là où décaler la date change le mot.
            for (int i = 0; i < n + kSnapLead; i += 2) {
                const uint16_t word = bus_.videoRead16At(
                    (start + i + static_cast<uint32_t>(vc_.spliceDelta(i - kSnapLead))) & kVideoAddrMask,
                    frameStart + lineStart + fetchStart + 6 + (i - kSnapLead) * 2);
                snap[i] = uint8_t(word >> 8); snap[i + 1] = uint8_t(word);
            }
        }
        for (const LateWrite& w : lateWrites_) {           // mots réécrits après leur lecture (noteRamWrite)
            const uint32_t off = (w.addr - start) & kVideoAddrMask;
            if (vc_.spliceCount == 0 && off + 1 < static_cast<uint32_t>(n + kSnapLead)) {
                snap[off] = uint8_t(w.old >> 8); snap[off + 1] = uint8_t(w.old);
            }
        }
        lineSnapLen_[sl] = static_cast<uint16_t>(n);
    }
    // Métadonnées TOUJOURS capturées, même sans copie RAM : une première écriture
    // palette tardive peut déclencher le replay de lignes déjà terminées. Leur
    // latch ne doit pas devenir celui de fin de trame (split 320/336, par ex.).
    // Bit 7 = Shifter arrêté (res 3), 6 = ligne committée, 5 = latch 336 px,
    // 4 = prefetch, 0-3 = scroll.
    if (sl >= 0 && sl < static_cast<int>(lineScrollSnap_.size()))
        lineScrollSnap_[sl] = uint8_t(0x40 | hwScrollCount | (hwScrollPrefetch ? 0x10 : 0)
                                     | (steBorderFlag_ ? 0x20 : 0)
                                     | (lineStoppedOver(sl) ? 0x80 : 0));
    // Prefetch scroll et line-offset STE, lus AVANT les latches HSCROLL/LINEWIDTH ci-dessous ;
    // appliqués par advanceLine sur une ligne réellement affichée seulement (bpl > 0).
    const uint32_t extra = static_cast<uint32_t>(scrollCounterAdvance(sl))
                         + static_cast<uint32_t>(lineWidth) * 2u;
    // Prefetch et line-offset STE ne s'appliquent QUE sur une ligne réellement
    // affichée : chez Hatari les deux sont dans la branche « else » de la ligne
    // totalement blanche ([D] video.c:4007 @ f0736b24 → :4246 « pVideoRaster += LineWidth*2 »),
    // seuls l'offset différé et les latches HSCROLL/LINEWIDTH ci-dessous en sont
    // dehors ([D] video.c:3857-3873 @ f0736b24). Les appliquer sur une ligne NO_DE faisait dériver
    // le compteur vidéo d'autant d'octets par ligne non affichée — visible sur STE
    // à scrolling matériel dès qu'une trame se termine avant sa fin nominale.
    // Le compteur avance (stride, extra, écritures différées, « Shifter arrêté », 22 bits) :
    // ces effets ne lisent ni n'écrivent les latches HSCROLL/LINEWIDTH qui suivent, d'où leur
    // regroupement dans VideoCounter::advanceLine sans changer l'ordre observable.
    vc_.advanceLine(bpl, extra, kVideoAddrMask);
    if (newHwScrollCount_ >= 0) {                          // HSCROLL différé (NewHWScrollCount)
        hwScrollCount    = static_cast<uint8_t>(newHwScrollCount_);
        hwScrollPrefetch = newHwScrollPrefetch_;
        steBorderFlag_  = newSteBorderFlag_;
        newHwScrollCount_ = -1;
    }
    if (newLineWidth_ >= 0) {                              // LINEWIDTH différé (NewLineWidth)
        lineWidth = static_cast<uint8_t>(newLineWidth_);
        newLineWidth_ = -1;
    }
    // Scroll hard « Shifter arrêté » (port VideoRasterDelayedInc, [D] video.c:4410-4416 @ f0736b24,
    // appliqué quelle que soit la ligne) et repli sur 22 bits ([D] video.c:4423 @ f0736b24 :
    // A1..A21 seulement) : faits par advanceLine ci-dessus.
    updateRasterWindow();
}

void Shifter::updateRasterWindow() {
    lateWrites_.clear();
    // Une ligne lit au plus 230 octets ; les 26 suivants couvrent le mot de scroll et l'arrondi.
    if (nativeTiming()) bus_.setRasterWindow(0, 0);
    else bus_.setRasterWindow(vc_.lineBase & kVideoAddrMask, 256);
}

// Écriture en RAM dans la ligne que le MMU est en train de lire. Un mot déjà lu garde son ancienne valeur à
// l'écran ; NeoST relisait toute la ligne à la fin de celle-ci et montrait la nouvelle.
// [A] ljbk (Paulo Simoes), 1040 STF, mmuupd0.prg, Atari-Forum p=236067 (13 août 2013), programme sha256 88156545… :
//     le dernier mot de la ligne 1, réécrit au cycle 384, reste affiché (16 pixels gris) ; réécrit à 380, il change.
//     Hatari et Steem se trompaient tous deux. Rejoué par tools/check_ljbk_mmuupd.py, quatre états de réveil.
// Ces deux dates bornent le décalage entre −4 et −7 cycles. La valeur retenue est celle de l'écriture du compteur
//     (kCounterWriteLeadCyc ci-dessous) : même créneau du MMU.
// [F] Un DMA disque qui écrit dans la ligne affichée n'est pas suivi (Bus::ramCycleWrite8).
static constexpr int kCounterWriteLeadCyc = 6;   // [D-RTL] GSTMCU @ 4a6db7cc, de la date d'écriture au dernier mot compté
void Shifter::noteRamWrite(uint32_t addr) {
    if (!liveFrameClock_ || vc_.spliceCount) return;
    int64_t fc = liveFrameClock_();
    if (fc < 0) return;
    if (bus_.blitterMasterAccess) fc += 2;   // début de l'accès → milieu, cf. recordColorWrite
    addr &= ~1u;
    const uint32_t cur = vc_.read(fc - kCounterWriteLeadCyc, *this, lineLenAttrEnv());
    if (addr < vc_.lineBase || addr >= cur || cur - vc_.lineBase > 256) return;   // pas encore lu, ou autre ligne
    for (const LateWrite& w : lateWrites_) if (w.addr == addr) return;             // la première valeur est la bonne
    lateWrites_.push_back({ addr, bus_.ramCycleRead16(addr) });
}

// Commit des scanlines TERMINÉES au HBL de chaque ligne (port de l'appel
// Video_EndHBL du handler HBL d'Hatari, [D] video.c:3337 @ f0736b24) : la capture lineSnap_
// d'une ligne se fait à SA fin de ligne (~cycle 512). Avant, le commit paresseux
// n'était tiré que par renderLine(y+1) au cycle 376 de la ligne active SUIVANTE
// (~380 cycles plus tard) — et en overscan HAUT (Enchanted Land en jeu), la grille
// RENDER restant ancrée sur dispStartLine=63 alors que l'affichage commence à 34,
// les captures traînaient de 29 lignes entières (~15 000 cycles). Un moteur qui
// efface/redessine ses sprites en CHASSANT le faisceau tombait dans cette
// fenêtre : les lignes du sprite étaient capturées APRÈS son effacement → sprite
// invisible ou tronqué selon sa position verticale (sprite EL absent en saut).
// Plafond : curAH_ (mêmes lignes que finishFrame) pour une trame ordinaire ; sur
// une trame à tricks (écritures freq/res), on étend aux lignes AFFICHÉES par la
// machine Glue LIVE au-delà de curAH_ (bordure basse retirée : l'affichage
// continue jusqu'à glue_.endHBL — sans capture, ces lignes du bas retombaient sur
// la RAM de fin de trame et l'artefact sprite y persistait). Le rattrapage de
// renderLine/finishFrame reste en filet (CPU halté, bordure haute mi-trame).
void Shifter::commitScanline(int line) {
    if (nativeTiming()) return;
    // Met la Glue LIVE à jour jusqu'à la ligne qui se termine AVANT d'évaluer
    // l'ancre : commitAnchor() consulte glue_.startHBL (fenêtre verticale réelle).
    if (frameMode_ != Mode::High && !glue_.syncWrites.empty())
        glue_.liveGlueCatchUp(line);
    while (true) {
        const int sl = commitAnchor() + vc_.lineY;
        if (sl > line) break;
        if (vc_.lineY >= curAH_) {
            if (frameMode_ == Mode::High || glue_.syncWrites.empty()) break;
            if (sl + 1 >= static_cast<int>(glue_.lines.size())) break;
            glue_.liveGlueCatchUp(sl);
            if (sl >= glue_.vdeOff + glue_.blankLines) break;   // fin d'affichage LIVE
        }
        endVideoLine();
    }
}

// RESTART du compteur vidéo en fin de trame — port de Video_RestartVideoCounter
// (video.c, ULM DSOTS) : à la ligne 310 (50 Hz) / 260 (60 Hz), cycle 56 (STF),
// le GLUE recharge le compteur depuis $FF8201/03. La base est relue À CET INSTANT
// (≠ début de trame NeoST) : un jeu double-buffer qui pose sa nouvelle base dans
// son handler VBL (APRÈS la ligne 0) est donc bien pris en compte — c'est ce que
// mesure le stabilisateur beam-sync d'Enchanted Land en jeu (poll $FF8209).
// VSYNC garde le reload actif : baseWritten actualise cette base jusqu’à beginFrame.
void Shifter::restartVideoCounter(int line) {
    vc_.restart(videoBase & kVideoAddrMask, line);
}

// Position du faisceau (ligne absolue + cycle dans la ligne) depuis l'horloge de
// trame. Sert aux décisions immédiat/différé des écritures STE (port
// Video_GetPosition_OnWriteAccess). false si aucune horloge n'est branchée (tests).
bool Shifter::beamPos(int& line, int& lineCyc) const {
    if (!beamClock_) return false;
    const Geometry g = geometry();
    const int64_t fc = beamClock_();
    if (fc < 0) return false;
    line    = static_cast<int>(fc / g.cyclesPerLine);
    lineCyc = static_cast<int>(fc % g.cyclesPerLine);
    return true;
}

// Reconstruit l'adresse vidéo courante — port fidèle de Hatari Video_CalculateAddress :
//   addr = videoBase + ligne*bpl + NbBytes, avec NbBytes = ((X - LineStartCycle) >> 1) & ~1
// où X = cycles DANS la ligne et le shifter lit 2 cycles/octet entre LineStartCycle
// (56 en 50 Hz, 52 en 60 Hz ; 0 en haute rés) et LineEndCycle (376). Après la dernière
// ligne affichée, le compteur reste figé jusqu'au rechargement VBL. (L'ancienne version
// supposait 1 octet/cycle depuis le cycle 216 — faux en milieu de ligne, d'où l'échec
// du test « T0 » des diagnostics qui relisent $FF8205/07/09 au cycle près.)
uint32_t Shifter::videoCounter() {
    if (bus_.machine == MachineType::Tt)
        return ttFrame_ && beamClock_ ? ttVideoCounter(beamClock_()) : videoBase & kTtVideoAddrMask;
    if (bus_.machine == MachineType::Falcon) return bus_.videl().counter();   // lot A
    if (!beamClock_) return videoBase & kVideoAddrMask; // pas d'horloge → base brute
    int64_t fc = beamClock_();                          // cycles dans la trame
    fc += kVideoCounterReadOffsetCyc;                   // datation lecture fidèle Hatari (fin d'accès − 8)
    // (NEOST_VC_OFF est déjà intégré à kVideoCounterReadOffsetCyc — ne pas l'ajouter
    // une 2ᵉ fois ici ; l'ancien double-ajout faussait les balayages de calibration.)
    const uint32_t cur = vc_.read(fc, *this, lineLenAttrEnv());
    if (vc_.delayedOffset == 0 && vc_.delayedAddr < 0) return cur;
    // Compteur réécrit pendant cette ligne : la relecture rend la nouvelle valeur aussitôt. [B] STE Developer
    // Addendum, « Video Modifications », p. PDF 7. Exhibiteur : POV 136, qui reconnaît ainsi un STE ; Hatari l'annonce
    // non géré (doc/compatibility.html).
    int line = 0, cyc = 0;
    if (!beamPos(line, cyc) || line - glue_.liveStartHBL != vc_.lineY) return cur;
    if (vc_.delayedAddr >= 0) return static_cast<uint32_t>(vc_.delayedAddr);
    return (cur + static_cast<uint32_t>(vc_.delayedOffset)) & kVideoAddrMask;
}

uint32_t Shifter::ttVideoCounter(int64_t fc) const {
    const Geometry& g = ttGeometry_;
    fc -= int64_t(g.dispStartLine) * g.cyclesPerLine;
    if (fc < 0) return ttFrameBase_;
    const int64_t line = fc / g.cyclesPerLine;
    if (line >= g.displayLines)
        return (ttFrameBase_ + g.displayLines * ttPitch_) & kTtVideoAddrMask;
    const int cycle = static_cast<int>(fc % g.cyclesPerLine);
    const int active = std::clamp(cycle, g.lineStartCycle, g.lineEndCycle) - g.lineStartCycle;
    // [B] Atari TT030 Hardware Reference Manual §III.8.2 et V : lectures
    // par blocs de 64 bits, les trois bits bas du compteur sont à zéro.
    // [B] § II.4, p. PDF 7 : la RAM alterne processeur et vidéo par tranches de 250 ns. Déduit : 320 octets
    // en 160 cycles font une lecture toutes les 500 ns, un créneau vidéo sur un ; la répartition est donc
    // uniforme dans les modes de 153 600 octets. [F] Modes ST à 32 000 octets : supposée uniforme aussi.
    // [F] La phase du premier accès et l'avance du FIFO demandent un relevé sur TT.
    const int bytes = (active * ttPitch_ / (g.lineEndCycle - g.lineStartCycle)) & ~7;
    return (ttFrameBase_ + static_cast<uint32_t>(line) * ttPitch_ + bytes) & kTtVideoAddrMask;
}

// Le calcul lui-même (A32, 2026-11-11) : il ne lit plus le Shifter que par la vue `glue`.
uint32_t VideoCounter::read(int64_t fc, GlueView& glue, bool lineLenRead) const {
    // Géométrie VERROUILLÉE de la trame (cycles/ligne et début DE dépendent de la
    // fréquence 50/60/71 Hz : avant, 512 et 56/52 étaient figés → compteur faux en
    // 60 Hz). frameSync_ est posé par beginFrame, comme frameMode_.
    const GlueView::Frame g = glue.frame();
    const int  kCyclesPerLine = g.cyclesPerLine;
    const bool hi   = g.hi;
    const int  bpl  = hi ? 80 : 160;                    // octets/ligne affichée
    const int  disp = g.displayLines;                   // lignes affichées
    const int  lineStart = g.lineStartCycle;            // début Display-Enable (50/60/71 Hz)
    // Stride réel d'une ligne = octets affichés + line-offset STE ($FF820F, en mots)
    // + 1 mot PAR PLAN si scroll fin avec prefetch (cf. scrollCounterAdvance).
    // lineWidth=0 et scroll=0 sur ST/STF → bpl.
    const int  stride = bpl + glue.lineWidthWords() * 2 + glue.scrollAdvance(-1);
    // Compteur MATÉRIALISÉ (≙ pVideoRaster) : vc_.lineBase = début de la ligne active
    // vc_.lineY (les lignes déjà rendues ont déjà accumulé leur stride réel — lineWidth
    // variable, écritures du compteur, scroll). L'affichage couvre les lignes
    // [dispStart, dispStart+disp) (VDE_On..VDE_Off) ; avant (bordure HAUTE) le
    // compteur reste à la base latchée ; pendant, il vaut base de ligne + offset
    // intra-ligne ; après (bordure BASSE), il reste figé sur l'écran entièrement lu.
    // VDE_On/Off LIVE : sur une trame à écritures freq/res, on consulte la machine
    // Glue LIVE (glue_.startHBL/glue_.endHBL, mêmes règles que Hatari nStartHBL/nEndHBL,
    // re-fermeture comprise) — l'ancien modèle « sticky » (glue_.liveStartHBL, retrait
    // verrouillé à la 1ʳᵉ bascule) MENTAIT aux calibrations qui testent une impulsion
    // puis vérifient si elle a réellement ouvert le haut (Enchanted Land en jeu :
    // le moteur croyait sa visée bonne alors que le GLUE la refusait). Un écran sans
    // écriture freq/res garde le chemin historique (glue_.liveStartHBL = 63, zéro régression).
    int line = static_cast<int>(fc / kCyclesPerLine);
    int X    = static_cast<int>(fc % kCyclesPerLine);
    // NEOST_LINELEN_ATTR : la LECTURE du compteur se mappe sur la GRILLE RÉELLE des
    // débuts de ligne (glue_.lineStart), pas sur la grille fixe 512 — port du
    // Video_ConvertPosition sur nCyclesPerLine réel qu'utilise
    // Video_CalculateAddress (video.c). Décisif pour The Cuddly Demos (menu
    // robot) : le synchroniseur de la démo (pc=f264) émet une paire 60/50 Hz
    // PAR LIGNE → ces lignes font 508 cycles au comparateur HBL → chez Hatari le
    // compteur de chaque ligne suivante démarre 4 cyc plus tôt (+2 octets lus
    // par paire émise). En grille fixe, NeoST lisait 4-6 octets de MOINS que
    // Hatari au même instant → la sortie du poll (octet bas > $40, comparaison
    // SIGNÉE) glissait de la ligne 34 à la ligne 36 ~1 trame sur 10 → le
    // clignotement vertical bistable (fenêtre 34..310 ↔ 63..263). Mesuré à
    // l'oracle (traces video_addr + cpu_disasm, 2026-07-03) : chemin CPU et
    // ancre VBL identiques, seule la fonction valeur(t) différait.
    if (lineLenRead && !hi && glue.hasSyncWrites()
        && static_cast<std::size_t>(line) + 2 < static_cast<std::size_t>(glue.lineStartCount())) {
        glue.catchUp(line + 1);
        int wl = glue.liveLine() < line + 1 ? glue.liveLine() : line + 1;
        if (wl >= 0) {
            while (wl > 0 && fc < glue.lineStart(wl)) --wl;
            while (wl < glue.liveLine()
                   && static_cast<std::size_t>(wl) + 1 < static_cast<std::size_t>(glue.lineStartCount())
                   && fc >= glue.lineStart(wl + 1)) ++wl;
            line = wl;
            X = static_cast<int>(fc - glue.lineStart(wl));
        }
    }
    // VSYNC maintient le rechargement actif : les changements de la base
    // restent visibles jusqu'à sa fin, ce n'est pas un latch sur son seul front.
    // [B] ST-4081 (ST4081S.PDF, sha256 935c4dd9), feuille 20 : FRAME = IVSYNC relu par PK005 ;
    //     feuille 15 : FRAME tient les entrées de chargement du compteur (PF062, PF067, PF072).
    if (restartBase >= 0 && line >= restartLine)
        return static_cast<uint32_t>(restartBase) & kAddrMask;
    int dispStart = glue.liveStartHBL();
    int disp2     = disp;
    if (!hi && glue.hasSyncWrites()
        && static_cast<std::size_t>(line) + 1 < static_cast<std::size_t>(glue.lineCount())) {
        glue.catchUp(line);
        dispStart = glue.vdeStart();
        // Bordure basse retirée → plus long ; + BlankLines (lignes blanches no-sync
        // insérées) comme le `nEndHBL + BlankLines` de Video_CalculateAddress
        // ([D] video.c:1568 @ f0736b24) — ces lignes sont NO_DE (glueLineBytes = 0), elles ne font
        // pas avancer le compteur mais restent dans la fenêtre active.
        disp2     = glue.vdeEnd() + glue.blankLines() - glue.vdeStart();
    }
    const int  la   = line - dispStart;                 // index de ligne active du faisceau
    uint32_t addr = lineBase;
    if (la >= 0) {
        // Ligne au-delà de celle du compteur matérialisé (rendu pas encore passé) :
        // extrapole au stride courant. Bordure basse : figé à l'écran entièrement lu.
        const int laEff = la < disp2 ? la : disp2;
        if (laEff > lineY) {
            if (glue.hasSyncWrites() && !hi) {
                // Trame à tricks : somme des octets RÉELS par ligne (machine Glue
                // live) — une ligne élargie (left/right off) ou raccourcie (-2)
                // décale toutes les suivantes (accumulation inter-lignes, port de
                // Video_CalculateAddress qui parcourt ShifterLines[]).
                glue.catchUp(line);
                // `extra` (prefetch scroll + line-offset STE) ne s'applique qu'aux
                // lignes RÉELLEMENT affichées, exactement comme le chemin de commit
                // endVideoLine (`if (bpl > 0)`, Shifter.cpp:785 ≙ [D] video.c:4007 @ f0736b24). Une
                // ligne NO_DE (glueLineBytes == 0 : trick freq, fenêtre verticale
                // raccourcie) ne fait avancer NI line-offset NI prefetch — l'ajouter
                // ici faisait diverger l'extrapolation du commit, et le compteur
                // reculait entre deux lectures $FF8205/07/09 encadrant un HBL.
                for (int y = lineY; y < laEff; ++y) {
                    const int lb = glue.lineBytes(dispStart + y);
                    const int extra = glue.lineWidthWords() * 2 + glue.scrollAdvance(dispStart + y);
                    addr += static_cast<uint32_t>(lb + (lb > 0 ? extra : 0));
                }
            } else {
                addr += static_cast<uint32_t>(laEff - lineY) * static_cast<uint32_t>(stride);
            }
        }
        // Offset intra-ligne UNIQUEMENT si la ligne courante n'a pas déjà été rendue
        // (la < vc_.lineY = bordure droite : le stride de la ligne est déjà accumulé).
        if (la < disp2 && laEff >= lineY) {
            // Départ (ds) et taille de la ligne depuis le borderMask, comme Video_CalculateAddress
            // ([D] video.c:1600 @ f0736b24) : fin = ds + taille × 2, par la table de bordures
            // (fullscreen = 230). Le retrait gauche part du cycle 4, date d'ouverture du DE.
            // [D-RTL] GSTMCU @ 4a6db7cc (transcription du schéma ST-4081) lu par fx68k, compteur
            // relevé tous les 16 cycles de la ligne, 2026-12-12. Hatari part du cycle 0 et retire
            // 2 octets : même valeur pendant la ligne, 2 octets de moins une fois le DE fermé.
            // L'ancienne version NeoST (ds = displayStartCycle, taille = (End−Start)/2 = 229)
            // était fausse de 2-4 octets sur les lignes à tricks → le stabilisateur
            // beam-sync d'Enchanted Land en jeu (poll $8209 sur lignes fullscreen)
            // se calait −16 cyc vs Hatari (freq 360/368 au lieu de 376/384) → ses
            // impulsions rataient la fenêtre bordure-droite (372,376] → scroll qui
            // saute. Trame SANS écriture freq/res → chemin historique inchangé.
            int ds = lineStart, lineBytes = bpl;
            bool leftOff = false;
            uint32_t bm = 0;
            bool haveGlue = false;
            int dsc = -1;
            if (!hi && glue.hasSyncWrites()
                && static_cast<std::size_t>(line) + 1 < static_cast<std::size_t>(glue.lineCount())) {
                glue.catchUp(line);
                uint32_t lineMask = 0;
                if (glue.lineState(line, dsc, lineMask) && dsc >= 0) {
                    haveGlue = true;
                    bm = lineMask;
                    leftOff = (bm & glue::LEFT_OFF) != 0;
                    int curSize = 160;                                // BORDERBYTES_NORMAL
                    const bool preload = glue.steBorder() || glue.scrollPrefetch();
                    if (leftOff)                       curSize += 26 + (preload ? 2 : 0);
                    // Retrait gauche COURT du STE : +20 o comme les autres masques
                    // ([D] video.c:1514-1517 @ f0736b24, BORDERBYTES_LEFT_2_STE). Il manquait ici
                    // alors que glueLineBytes() le crédite déjà — la ligne faisait
                    // donc 180 o pour l'accumulation inter-lignes mais 160 pour
                    // l'offset intra-ligne, et la borne de gel LineEndCycle tombait
                    // 40 cycles trop tôt. Ordre repris d'Hatari : LEFT_OFF garde la
                    // priorité, LEFT_PLUS_2 reste APRÈS les variantes STE.
                    else if (bm & glue::LEFT_OFF_2_STE) curSize += 20 + (preload ? 8 : 0);
                    else if (bm & glue::LEFT_OFF_2_STE_MED) curSize += 20;
                    else if (bm & glue::LEFT_PLUS_2)   curSize += 2;
                    else if (glue.steBorder())        curSize += 8;
                    else if (glue.scrollPrefetch())   curSize += 8;
                    if (bm & glue::STOP_MIDDLE)        curSize -= 106;
                    else if (bm & glue::RIGHT_MINUS_2) curSize -= 2;
                    else if (bm & glue::RIGHT_OFF)     curSize += 44; // BORDERBYTES_RIGHT
                    if (bm & glue::RIGHT_OFF_FULL)     curSize += 22; // BORDERBYTES_RIGHT_FULL
                    if (bm & glue::RIGHT_CARRY)        curSize += 2;  // DE jusqu'au cycle 512
                    if (bm & glue::LEFT_CUT)           curSize = 14;  // DE de 4 à 32
                    if (bm & glue::LINE_CARRY)         curSize = glue::CARRY_LINE_BYTES;
                    if (bm & glue::LEFT_PLUS_2)        ds = 52;       // LINE_START_CYCLE_60
                    else if (leftOff)                  ds = preload ? 0 : 4;   // HDE_On en haute résolution, un mot plus tôt avec préchargement
                    // Retrait court du STE : 20 octets, donc 40 cycles plus tôt ; le préchargement
                    // du scroll fin en ajoute 16 ([D-RTL] GSTMCU @ 4a6db7cc, même relevé).
                    else if (bm & glue::LEFT_OFF_2_STE) ds = lineStart - 40 - (preload ? 16 : 0);
                    else if (preload)                  ds = lineStart - 16;
                    if (bm & glue::LINE_CARRY)         ds = 0;
                    lineBytes = curSize;
                }
            }
            // Scroll fin STE avec PREFETCH hors trame à tricks : le MMU démarre 16
            // cycles avant le HDE_On et lit 8 octets de plus (l'ANCRE que mesure la
            // calibration sync-scroll d'EL — sans ce −16 ses impulsions visaient
            // ~16 cyc trop tôt et aucun comparateur n'était enjambé).
            if (!haveGlue && !hi
                && (glue.steBorder() || glue.scrollPrefetch())) { ds -= 16; lineBytes += 8; }
            int Xc = X;
            if (Xc < ds) Xc = ds;
            else if (Xc > ds + lineBytes * 2) {
                Xc = ds + lineBytes * 2;               // affichage désactivé (bordure droite)
                addr += static_cast<uint32_t>(glue.lineWidthWords()) * 2u;   // STE : mots sautés dès DE off
            }
            int nb = (Xc - ds) >> 1;                    // 2 cycles par octet
            nb &= ~1;                                   // le shifter lit par MOTS
            if (bm & glue::NO_DE) nb = 0;
            addr += static_cast<uint32_t>(nb);
        }
    }
    // RESTART du compteur en fin de trame (Video_RestartVideoCounter, HBL 310/260
    // cycle 56, ULM DSOTS) : PORTÉ (2026-07-02) — cf. le early-return vc_.restartBase
    // en tête. Indispensable aux moteurs double-buffer beam-syncés (Enchanted Land
    // en jeu) : la base du handler VBL est posée APRÈS la ligne 0 → le latch
    // begin-frame seul renvoyait l'ANCIEN buffer toute la trame et le stabilisateur
    // ($8209) tournait à vide. ⚠ L'ancienne crainte (« un poll compteur==base sort à
    // la ligne 310 et bascule 60 Hz à la frontière → géométrie de trame flip ») est
    // re-testée aux étalons : overscan_top et make_overscan_test restent verts.
    // DIAG (NEOST_VC_TRACE=1) : chaque lecture du compteur vidéo, datée au cycle
    // trame — à diff'er entre builds/против Hatari video_addr (calibrations LX/EL).
    static const bool vcTrace = neost::env::get("NEOST_VC_TRACE") != nullptr;
    if (vcTrace) {
        neost::log::err("[VC] fc=%lld line=%d X=%d addr=%06X vcY=%d vcB=%06X"
                        " dispStart=%d disp2=%d la=%d ",
                        (long long)fc, line, X, addr & 0xFFFFFF, lineY, lineBase,
                        dispStart, disp2, la);
        glue.traceSyncWrites();
    }
    // Compteur 22 bits : l'intra-ligne/l'extrapolation ne peuvent pas « déborder »
    // au-delà de $3FFFFF (registre $FF8205 sur 6 bits utiles, cf. kVideoAddrMask).
    return addr & kAddrMask;
}

// GlueView (A32) : état Glue d'une ligne, et la trace des écritures freq/res.
bool Shifter::lineState(int line, int& displayStartCycle, uint32_t& borderMask) const {
    const GlueLine& L = glue_.lines[static_cast<std::size_t>(line)];
    displayStartCycle = L.displayStartCycle;
    borderMask = L.borderMask;
    return true;
}

void Shifter::traceSyncWrites() const {
    neost::log::err("sw=%zu startHBL=%d [", glue_.syncWrites.size(), glue_.vdeOn);
    for (std::size_t i = 0; i < glue_.syncWrites.size() && i < 8; ++i)
        neost::log::err("%s%c%02x@%d", i ? " " : "",
                        glue_.syncWrites[i].isRes ? 'r' : 'f', glue_.syncWrites[i].val,
                        glue_.syncWrites[i].frameCycle);
    neost::log::err("]\n");
}

// Écriture du compteur vidéo $FF8205/07/09 (STE/TT) — port fidèle de
// Video_ScreenCounter_WriteByte ([D] video.c:5177 @ f0736b24). On reconstruit la nouvelle
// adresse en remplaçant UN octet de la valeur courante (corrigée d'une éventuelle
// modification déjà différée), puis :
//   • affichage pas commencé sur la ligne (cycle ≤ MMUStart = HDE_On − 16 si scroll), ligne
//     déjà terminée, ou faisceau hors zone affichée → application IMMÉDIATE au compteur ;
//   • bordure droite, ou écriture qui déborde sur la ligne suivante avant la fin de ligne →
//     adresse ABSOLUE gardée pour la fin de ligne (pVideoRasterDelayed). [D] Hatari
//     Video_ScreenCounter_WriteByte @ f0736b24. Un écart relatif serait faux : le compteur
//     avance encore jusqu'à la fin de ligne. Étalon : DHS Double Rez Trouble (écrit le compteur
//     à chaque ligne, cycles 484-496, bordure droite ouverte) ;
//   • écriture PENDANT le DE → on mémorise l'ÉCART (vc_.delayedOffset), appliqué à la
//     fin de la ligne (endVideoLine) — sur un vrai STE cela produit des artefacts,
//     l'adresse de fin de ligne est en revanche exacte. Étalons : Stardust Tunnel STE,
//     Braindamage End Part.
// Le faisceau est-il dans la fenêtre verticale réelle ? [D] Hatari video.c @ f0736b24 :
// nHBL >= nStartHBL && nHBL < nEndHBL + BlankLines. Pas les 200 lignes nominales : un écran à
// bordures haute et basse ouvertes en affiche 276. Exhibiteur : DHS Sea of Colour (compteur
// écrit à chaque ligne, bas de l'écran cassé au-delà de la 200e ligne).
bool Shifter::beamLineActive(int line) {
    if (line < 0) return false;
    if (nativeTiming()) return liveLineDisplayed(line);
    if (frameMode_ == Mode::High || glue_.syncWrites.empty()) {
        const int la = line - glue_.liveStartHBL;
        return la >= 0 && la < geometry().displayLines;
    }
    glue_.liveGlueCatchUp(line);
    return line >= glue_.liveStartHBL && line < glue_.vdeOff + glue_.blankLines;
}

// Une écriture STE ne touche que la ligne du faisceau et les suivantes. La fin d'une ligne se sert à la HBL,
// que le CPU peut devancer de quelques cycles : clore d'abord les lignes finies, sinon LINEWID, le scroll ou le
// compteur écrits au début de la ligne N retombent sur N-1. [D-RTL] GSTMCU @ 4a6db7cc, tools/run_stcpu_counter_write.py.
void Shifter::commitLinesBeforeBeam() {
    int line = 0, cyc = 0;
    if (beamPos(line, cyc) && line > 0) commitScanline(line - 1);
}

void Shifter::writeVideoCounterByte(uint32_t addr, uint8_t v) {
    // Octet haut limité comme la base/DMA : adresses vidéo ≤ $3FFFFF sur les machines
    // ≤ 4 Mo (port DMA_MaskAddressHigh — NeoST plafonne la ST-RAM à 4 Mo).
    if (addr == 0xFF8205) v &= 0x3F;
    commitLinesBeforeBeam();
    int line = 0, cyc = 0;
    const bool havePos = beamPos(line, cyc);
    const int  la      = havePos ? line - glue_.liveStartHBL : -1;
    const bool active  = havePos && beamLineActive(line);
    const bool overlapsNext = active && la > vc_.lineY;   // fin de ligne pas encore servie
    const bool here    = active && la == vc_.lineY;

    // Mots déjà comptés à l'instant de l'écriture. Le compteur est une bascule que chaque LOAD incrémente :
    // écrit, il repart de la nouvelle valeur, compte les mots RESTANTS de la ligne, puis ajoute LINEWID.
    // [B] Atari, STE Developer Addendum, 25 mai 1989, « Video Modifications », p. PDF 7 : l'écriture agit aussitôt.
    // [D-RTL] fx68k + GSTMCU @ 4a6db7cc, image aléatoire : les mots restants valent (380 − c)/4 sur une ligne
    // ordinaire, (468 − c)/4 sur une ligne de 230 octets, c = date de l'écriture ; plus rien ensuite.
    // [D] Hatari video.c:5177 @ f0736b24 garde l'adresse absolue dès la fin nominale du DE (376, 460).
    const uint32_t cur = !beamClock_ ? videoBase & kVideoAddrMask
                       : vc_.read(beamClock_() + (here ? -kCounterWriteLeadCyc : kVideoCounterReadOffsetCyc),
                                  *this, lineLenAttrEnv());
    uint32_t an = vc_.delayedAddr >= 0 ? static_cast<uint32_t>(vc_.delayedAddr)
                                      : (cur + static_cast<uint32_t>(vc_.delayedOffset)) & kVideoAddrMask;
    if (addr == 0xFF8205)      an = (an & 0x00FFFFu) | (uint32_t(v) << 16);
    else if (addr == 0xFF8207) an = (an & 0xFF00FFu) | (uint32_t(v) << 8);
    else                       an = (an & 0xFFFF00u) | uint32_t(v);
    an &= ~1u;      // bit 0 forcé à 0 (compteur aligné mot — [B] ST-4081 feuille 15, PF009 ; Hatari [D] video.c:5179 @ f0736b24 addr_new &= ~1)

    const int counted = static_cast<int>((cur - vc_.lineBase) & kVideoAddrMask);
    const int total   = here ? glueLineBytes(line) + scrollCounterAdvance(line) : 0;
    counterWritten_ = true;
    using WM = VideoCounter::WriteMode;
    if (!havePos || !active || la < vc_.lineY || (here && counted == 0))
        vc_.applyWrite(an, cur, WM::Immediate);                 // rien de lu sur cette ligne
    else if (overlapsNext || counted >= total)
        vc_.applyWrite(an, cur, WM::DelayedAbsolute);           // ligne déjà lue : adresse gardée pour sa fin
    else {
        vc_.applyWrite(an, cur, WM::DelayedRelative);           // la ligne continue à la nouvelle adresse
        vc_.addSplice(counted, vc_.delayedOffset);
        counterSplit_ = true;
        NEOST_F("shifter.counter_write_mid_line");
    }
}

