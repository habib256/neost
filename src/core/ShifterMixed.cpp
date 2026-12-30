// =============================================================================
//  ShifterMixed — trames truquées du ST et du STE rendues par ShifterPixels.
//
//  renderGlueFrame place les pixels par recopie et décalages, réglés ligne type par ligne type. Le Shifter, lui,
//  garde ses mots, son compteur de pixels et les cinq pixels déjà partis vers l'écran : une résolution changée en
//  pleine ligne, un retrait sans stabilisateur ou un scroll fin se lisent sur la suite, d'une ligne à l'autre et
//  d'une trame à l'autre. Le modèle les suit période par période.
//  [A] rapporté : VibeCoding (Defence Force), capture OSSC de l'auteur sur son STE, mêmes pixels parasites entre
//  les deux résolutions ; {Closure}, capture composite d'un STE (docs/CLOSURE_CHANTIER.md § Cycle 9).
//
//  Dates, en périodes de 32 MHz depuis la chute de HSYNC, pour une écriture ou un DE au cycle c de la ligne :
//  [D-RTL] GSTMCU + gstshifter @ 4a6db7cc, signaux internes relevés : résolution 193 + 4c, scroll 192 + 4c,
//  DE 208 + 4c, LOAD à DE + 24 puis tous les 16, pixel de la colonne c sur R, G, B à 305 + 4c.
//
//  Le STF : quatre puces au lieu d'une. Le Shifter reçoit le 32 MHz et fournit le 16 MHz au MMU, qui le divise à
//  son tour : à la mise sous tension, le diviseur par quatre du Shifter tombe donc sur l'une de deux phases.
//  [B] schéma du 1040 STf ; de même 520ST/260ST C070231, feuille 2 (U31 br. 2, 32 MHz ; br. 39, 16 MHz sortie).
//  Deux constantes, déduites de trois témoins :
//    - l'écriture de résolution atteint le Shifter deux périodes plus tard que sur le STE (195 + 4c) ;
//    - la phase du Shifter vaut 1 ou 3 au début de ligne (état 1 ou 2, NEOST_SHIFTER_STATE, défaut 2).
//  [A] rapporté : {Closure} juste en WS1, WS3 et WS4, « WS2 – but depending on Shifter state » (Troed, STNICCC 2015,
//      diapo 20) ; plein écran d'Omega Demo filmé sur un ST en WS2 (VideoDB de DHS n° 51), un mot sur deux perdu :
//      c'est l'état 1, et l'état 2 rend l'écran tel que dessiné. Son défileur (1988) conseille d'éteindre le ST dix à
//      vingt secondes si l'écran ne marche pas, « then it will maybe work ». Sur 13 retards et 4 phases essayés, un
//      seul retard satisfait ces témoins dans deux phases écartées de deux périodes.
//  [F] Retard à une période près ; fin de ligne une colonne avant celle que l'OSSC relève en WS1 et WS3 (renderGlueFrame suit
//      le relevé).
//      [A] ijor, ST, analyseur logique (Atari-Forum p300174) : CS remonte 7,0 périodes après LOAD, comme dans le modèle du STE
//      (7). Le retard de deux périodes serait donc interne au Shifter, et les dix portes d'ijor (p299888) n'en font qu'une demie.
//      Tranché par : les pixels d'un STF après une bascule datée. → docs/ATARI_FORUM_MESURES.md
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. GPL v3.
// =============================================================================
#include "core/Shifter.hpp"
#include "util/Env.hpp"
#include "core/Bus.hpp"
#include "core/ShifterInternal.hpp"
#include <algorithm>
#include <cstdlib>

// NEOST_SHIFTER_MODEL=0 rend ces lignes par l'ancienne recopie (comparaison).
static constexpr int kResSte = 193, kResStf = 195;   // date d'une écriture de résolution, cf. bandeau
static constexpr int kInk = 188;                     // date de l'encre, bit 0 de $FF8240, cf. pixelInkEdges
static constexpr int kScrollLag = 2;    // [D-RTL] GSTMCU @ 4a6db7cc, du cycle relevé par le CPU à la bascule du Shifter

// Le Shifter répond par le GSTMCU, servi un créneau sur quatre cycles : une écriture demandée au cycle 82 arrive à
// 84. La Glue de NeoST garde la date de la demande ; deux cycles suffisent à changer la phase du Shifter, et elle
// reste. [B] ST-4081 feuille 19 (CMAP au créneau) ; [D-RTL] GSTMCU @ 4a6db7cc, tools/run_stcpu_raster.py, cas med2.
static constexpr int64_t busSlot(int64_t cycle) { return (cycle + 3) & ~int64_t(3); }

// Début d'une ligne en cycles de trame. Une ligne à 60 Hz dure 508 cycles et non 512 : après trente-deux d'entre
// elles (bordure haute ouverte en 60 Hz), tout ce qui suit vient 128 cycles plus tôt que sur une grille fixe.
// Exhibiteur : le plein écran d'Omega Demo ; couleurs de fond changées au bon endroit, dans le blanc, comme sur la
// capture d'un vrai ST (VideoDB de DHS n° 51). La grille est celle que tient la Glue pendant la trame.
int64_t Shifter::renderLineStart(int sl) const {
    const int cpl = geometry().cyclesPerLine;
    if (!lineLenAttrEnv() || glue_.syncWrites.empty() || glue_.liveLine < 0 || sl <= 0) return int64_t(sl) * cpl;
    const int known = std::min(sl, glue_.liveLine);
    const int64_t start = glue_.lineStart[static_cast<std::size_t>(known)];
    if (known > 0 && start <= 0) return int64_t(sl) * cpl;
    return start + int64_t(sl - known) * cpl;
}

// Phase du diviseur du Shifter au début d'une ligne. Le STE, puce unique, n'en a qu'une.
uint8_t Shifter::pixelClockPhase() const {
    static const int state = [] { const char* s = neost::env::get("NEOST_SHIFTER_STATE"); return s ? std::atoi(s) : 2; }();
    return machineIsSte(bus_.machine) || state == 1 ? 1 : 3;
}

// Le modèle rend les trames du ST et du STE à écritures de résolution ou de fréquence. Il reçoit ses mots de la Glue de
// NeoST : une haute résolution tenue plus de 24 cycles change la longueur des lignes d'une façon où elle s'écarte
// du modèle matériel (460 → 508, 0 → 48), et le Shifter garderait un état faux. Ces trames restent à la recopie.
// [F] Seuil : 24 cycles couvre toutes les démos relevées. Tranché par : la longueur de ces lignes sur un STE.
bool Shifter::pixelModelFrame() const {
    if (!machineIsSte(bus_.machine) && !machineHasWakeState(bus_.machine)) return false;
    static const bool enabled = [] { const char* s = neost::env::get("NEOST_SHIFTER_MODEL"); return !s || std::atoi(s) != 0; }();
    if (!enabled || glue_.syncWrites.empty()) return false;
    constexpr int kMaxHighCycles = 24;
    int mode = frameStartRes_ & 3;
    if (mode >= 2) return false;
    int32_t since = 0;
    for (const auto& w : glue_.syncWrites) {
        if (!w.isRes) continue;
        const int next = w.val & 3;
        if (next == 3) return false;                   // Shifter arrêté : hors du modèle
        if (mode == 2 && next != 2 && w.frameCycle - since > kMaxHighCycles) return false;
        if (next == 2 && mode != 2) since = w.frameCycle;
        mode = next;
    }
    return mode != 2;
}

// [D-RTL] gstshifter.v:166-173,221-224 et shifter_video.v:62 @ 4a6db7cc : le bit 0 de
// $FF8240 alimente le dernier registre à décalage en haute résolution dès le latch palette.
// Date : la chute de CS plus une période, soit LOAD + 4, cinq périodes avant une résolution du même créneau (LOAD + 9).
// [D-RTL] gstshifter.v @ 4a6db7cc, encre relevée sur 11 écritures ; [D-schéma] ijor, puce décapsulée (Atari-Forum p378737) : les registres
// de palette sont des verrous transparents ; [A] ijor, ST (p300174) : CS tombe 2,9 périodes après LOAD, 3 dans le modèle.
std::vector<int64_t> Shifter::pixelInkEdges() const {
    std::vector<int64_t> edges;
    bool ink = (frameStartPalette_[0] & 1) != 0;
    for (const auto& write : colorWrites_) {
        const bool next = (write.colour & 1) != 0;
        if (write.index != 0 || next == ink) continue;
        edges.push_back(kInk + 4 * busSlot(int64_t(write.frameCycle) + 2));
        ink = next;
    }
    return edges;
}

// Fait avancer le modèle sur la scanline `sl`. `out` reçoit, pour chaque colonne du buffer, les indices des deux
// demi-pixels (égaux en basse résolution). `words` vient de la capture de la ligne.
void Shifter::stepPixelModel(int sl, int ds, const uint8_t* words, int count, int visFirst, int width,
                             const std::vector<int64_t>& inkEdges, std::vector<uint8_t>& out) {
    const int64_t line = 4 * renderLineStart(sl), next = 4 * renderLineStart(sl + 1);
    if (count > 0) {
        pixelNext_ = { line + 208 + 4 * ds, line + 208 + 4 * ds + 16 * count, count, {} };
        std::copy_n(words, std::size_t(count) * 2, pixelNext_.bytes.begin());
    } else {
        pixelNext_.count = 0;
    }
    out.assign(std::size_t(width) * 2, 0);
    const int  resBase = machineIsSte(bus_.machine) ? kResSte : kResStf;
    const bool late = pixelClockPhase() == 3;                 // pixels à cheval sur deux colonnes : rangés dans la seconde,
                                                              // où tombent ceux d'une ligne ordinaire
    const auto resAt = [&](std::size_t i) { return resBase + 4 * busSlot(glue_.syncWrites[i].frameCycle); };
    for (int64_t t = line; t < next; ++t) {
        while (pixelInk_ < inkEdges.size() && inkEdges[pixelInk_] <= t) {
            pixelIn_.ink = !pixelIn_.ink;
            ++pixelInk_;
        }
        while (pixelRes_ < glue_.syncWrites.size() && resAt(pixelRes_) <= t) {
            if (glue_.syncWrites[pixelRes_].isRes) pixelIn_.mode = glue_.syncWrites[pixelRes_].val & 3;
            ++pixelRes_;
        }
        while (pixelScroll_ < scrollDates_.size() && 192 + 4 * busSlot(int64_t(scrollDates_[pixelScroll_].frameCycle) + kScrollLag) <= t) {
            pixelIn_.scroll = scrollDates_[pixelScroll_].count;
            ++pixelScroll_;
        }
        if (pixelNext_.count > 0 && t == pixelNext_.on) { pixelFeed_ = pixelNext_; pixelNext_.count = 0; }
        const PixelFeed& f = pixelFeed_;
        pixelIn_.de = t >= f.on && t < f.off && f.count > 0;
        // LOAD repose au niveau haut ; chaque mot le fait tomber quatre périodes avant son front montant.
        const int64_t since = t - (f.on + 20);
        const bool pulse = f.count > 0 && since >= 0 && since < int64_t(f.count) * 16 + 4;
        pixelIn_.load = !(pulse && (since & 15) < 4 && (since >> 4) < f.count);
        if (pulse && (since & 15) == 4) {
            const std::size_t k = std::size_t(since >> 4) * 2;
            pixelIn_.din = uint16_t(f.bytes[k] << 8 | f.bytes[k + 1]);
        }
        // DE et LOAD changent sur un multiple de quatre périodes : en phase 3, au milieu du pixel.
        const auto changesAt = [&](int64_t u) {
            const int64_t s = u - (f.on + 20);
            return (pixelNext_.count > 0 && u == pixelNext_.on) || u == f.on || u == f.off
                || (f.count > 0 && s >= 0 && s < int64_t(f.count) * 16 + 4 && ((s & 15) == 0 || (s & 15) == 4));
        };
        const bool quiet = (t & 3) == (late ? 2 : 0) && t + 3 < next && pixelModel_.canStepLow4(pixelIn_)
            && (pixelRes_ >= glue_.syncWrites.size() || resAt(pixelRes_) > t + 3)
            && (pixelInk_ >= inkEdges.size() || inkEdges[pixelInk_] > t + 3) && !(late && changesAt(t + 2));
        if (quiet) {                                   // rien avant quatre périodes : un pixel de basse résolution
            pixelModel_.stepLow4(pixelIn_);
            const int64_t x = t - (line + 304 - (late ? 2 : 0) + 4 * visFirst);
            if (x >= 0 && x < int64_t(width) * 4) out[std::size_t(x >> 1)] = out[std::size_t(x >> 1) + 1] = pixelModel_.output();
            t += 3;
            continue;
        }
        pixelModel_.step(pixelIn_);
        const int64_t r = t - (line + 305 + 4 * visFirst);
        if (r >= 0 && r < int64_t(width) * 4 && !(r & 1)) {
            const uint8_t idx = pixelIn_.mode == 2 ? 0 : pixelModel_.output();
            if (!late || pixelIn_.mode == 1) out[std::size_t(r >> 1)] = idx;
            else if (!(r & 2)) out[std::size_t(r >> 1)] = out[std::size_t(r >> 1) + 1] = idx;
        }
    }
}
