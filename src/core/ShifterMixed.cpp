// =============================================================================
//  ShifterMixed — trames truquées du STE rendues par ShifterPixels.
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
//  (c) 2026 VERHILLE Arnaud — projet NeoST. GPL v3.
// =============================================================================
#include "core/Shifter.hpp"
#include "core/Bus.hpp"
#include "core/ShifterInternal.hpp"
#include <algorithm>
#include <cstdlib>

// NEOST_SHIFTER_MODEL=0 rend ces lignes par l'ancienne recopie (comparaison).
static constexpr int kScrollLag = 2;    // [D-RTL] du cycle relevé par le CPU à la bascule du Shifter

// Le Shifter répond par le GSTMCU, servi un créneau sur quatre cycles : une écriture demandée au cycle 82 arrive à
// 84. La Glue de NeoST garde la date de la demande ; deux cycles suffisent à changer la phase du Shifter, et elle
// reste. [B] ST-4081 feuille 19 (CMAP au créneau) ; [D-RTL] tools/run_stcpu_raster.py, cas med2.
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

// Le modèle rend les trames du STE à écritures de résolution ou de fréquence. Il reçoit ses mots de la Glue de
// NeoST : une haute résolution tenue plus de 24 cycles change la longueur des lignes d'une façon où elle s'écarte
// du modèle matériel (460 → 508, 0 → 48), et le Shifter garderait un état faux. Ces trames restent à la recopie.
// [F] Seuil : 24 cycles couvre toutes les démos relevées. Tranché par : la longueur de ces lignes sur un STE.
bool Shifter::pixelModelFrame() const {
    static const bool enabled = [] { const char* s = std::getenv("NEOST_SHIFTER_MODEL"); return !s || std::atoi(s) != 0; }();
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

// Fait avancer le modèle sur la scanline `sl`. `out` reçoit, pour chaque colonne du buffer, les indices des deux
// demi-pixels (égaux en basse résolution). `words` vient de la capture de la ligne.
void Shifter::stepPixelModel(int sl, int ds, const uint8_t* words, int count, int visFirst, int width,
                             std::vector<uint8_t>& out) {
    const int64_t line = 4 * renderLineStart(sl), next = 4 * renderLineStart(sl + 1);
    if (count > 0) {
        pixelNext_ = { line + 208 + 4 * ds, line + 208 + 4 * ds + 16 * count, count, {} };
        std::copy_n(words, std::size_t(count) * 2, pixelNext_.bytes.begin());
    } else {
        pixelNext_.count = 0;
    }
    out.assign(std::size_t(width) * 2, 0);
    for (int64_t t = line; t < next; ++t) {
        while (pixelRes_ < glue_.syncWrites.size() && 193 + 4 * busSlot(glue_.syncWrites[pixelRes_].frameCycle) <= t) {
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
        const bool quiet = !(t & 3) && pixelModel_.canStepLow4(pixelIn_)
            && (pixelRes_ >= glue_.syncWrites.size() || 193 + 4 * busSlot(glue_.syncWrites[pixelRes_].frameCycle) > t + 3);
        if (quiet) {                                   // rien avant quatre périodes : un pixel de basse résolution
            pixelModel_.stepLow4(pixelIn_);
            const int64_t x = t - (line + 304 + 4 * visFirst);
            if (x >= 0 && x < int64_t(width) * 4) out[std::size_t(x >> 1)] = out[std::size_t(x >> 1) + 1] = pixelModel_.output();
            t += 3;
            continue;
        }
        pixelModel_.step(pixelIn_);
        const int64_t r = t - (line + 305 + 4 * visFirst);
        if (r >= 0 && r < int64_t(width) * 4 && !(r & 1))
            out[std::size_t(r >> 1)] = pixelIn_.mode == 2 ? 0 : pixelModel_.output();
    }
}
