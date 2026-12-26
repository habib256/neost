// =============================================================================
//  PsgAdcTap.hpp — sortie du PSG datée pendant l'émulation, pour l'ADC du codec du
//  Falcon030 (Crossbar::psgLevel).
//
//  Sur le Falcon, le YM2149 entre dans l'ADC du codec ([B] Atari Falcon030 Toolkit
//  v1.1, Hardware.32 : « The PSG signals can optionally be fed to the ADC input » ;
//  Sound.3, soundcmd ADCINPUT). L'ADC alimente la matrice : enregistrement par le DMA,
//  réception du SSI du DSP, sortie externe. Ces chemins sont émulés, donc datés ; la
//  synthèse du YM de NeoST, elle, n'a lieu qu'au rendu (thread audio, AudioMix). Cette
//  sonde est une seconde instance du même générateur (YM2149::tick250), alimentée des
//  mêmes écritures à leur date, avancée sur la grille du PSG du Falcon : CLK2 / 8 =
//  250 000 pas par seconde (YM2149::kFalconYm250Hz), convertis des unités du Scheduler
//  (cycles du bus, busHzExact par seconde) sans dérive.
//
//  Niveau rendu : moyenne de la table du DAC (YM2149::dacTable, 0..1, trois voies à fond
//  = 1) sur les pas écoulés depuis la conversion précédente, moins sa composante
//  continue. [B] Schéma Falcon030 C303007-001 rév. L, f. 9 (Service Guide, p. PDF 163) : AUDIOS
//  traverse R155 9,1 kΩ, R156 1 kΩ à la masse, R154 150 Ω, C140 10 nF, puis C133 et C139,
//  0,47 µF, vers RIN2 et LIN2 ; CS4216 p. 4-78 : au moins 20 kΩ par entrée. Déduit : passe-haut
//  à 17 Hz au plus, passe-bas vers 15 kHz, niveau divisé par 10. Le code s'en tient à un
//  passe-haut de 20 Hz et à un gain de 1 (celui de la voie YM au rendu). [F] La moyenne tient
//  lieu du passe-bas et du filtre du codec ; tranché par un PSG enregistré sur un Falcon.
//
//  La sonde n'avance que pendant que l'ADC numérise le PSG (Crossbar::adcSamplesPsg) ;
//  sinon les écritures ne font que poser les registres et la date (rien à observer).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstdint>

#include "core/StateArchive.hpp"
#include "core/YM2149.hpp"

class PsgAdcTap {
public:
    // Pas de la grille 250 000 Hz atteint à `date` (unités du Scheduler, cycles du bus).
    static int64_t stepOf(int64_t date) {
        const int64_t bus = neost::pacing::busHzExact(), hz = YM2149::kFalconYm250Hz;
        return (date / bus) * hz + (date % bus) * hz / bus;
    }

    // Reset du PSG (même instant que celui du YM de la machine).
    void reset(int64_t date) {
        ym_.reset();
        step_ = stepOf(date);
        acc_ = 0.0; accN_ = 0;
        dc_ = 0.0; last_ = 0.0f; primed_ = false;
    }

    // Écriture d'un registre sonore (R0-R13) à `date`. `live` : l'ADC numérise le PSG ;
    // le générateur est alors amené à `date` avec l'ancien état avant l'écriture.
    void write(int64_t date, uint8_t reg, uint8_t v, bool live) {
        if (live) advance(date);
        else { step_ = std::max(step_, stepOf(date)); acc_ = 0.0; accN_ = 0; }
        ym_.write8(0, reg);
        ym_.write8(2, v);
        ym_.tapApplyRegs();
    }

    // Niveau du PSG vu par l'ADC à `date` (centré, 1,0 = trois voies à fond).
    float sample(int64_t date) {
        advance(date);
        if (accN_ > 0) {
            const double x = acc_ / double(accN_);
            // Passe-haut du 1er ordre par suivi de la moyenne : dc += (x - dc)·k, k = 2π·fc·Δt.
            // Amorcé sur la première valeur (pas d'échelon au branchement).
            if (!primed_) { dc_ = x; primed_ = true; }
            const double k = std::min(1.0, kHpfPerStep * double(accN_));
            dc_ += (x - dc_) * k;
            last_ = float(x - dc_);
            acc_ = 0.0; accN_ = 0;
        }
        return last_;
    }

    void serialize(StateArchive& ar) {
        ym_.serializeGenerator(ar);
        ar(step_); ar(acc_); ar(accN_); ar(dc_); ar(last_); ar(primed_);
        ar.check(step_ >= 0 && accN_ >= 0 && accN_ <= kMaxStepsPerSample, "PsgAdcTap: steps");
    }

private:
    // [F] Coupure de 20 Hz, cf. en tête : 2π·20 / 250 000 par pas.
    static constexpr double kHpfPerStep = 2.0 * 3.14159265358979323846 * 20.0 / YM2149::kFalconYm250Hz;
    // Une conversion tous les 256·N périodes du maître : au plus quelques centaines de pas.
    // Au-delà (sonde reprise après un long arrêt), on saute sans calculer.
    static constexpr int64_t kMaxStepsPerSample = 1 << 16;

    void advance(int64_t date) {
        const int64_t target = stepOf(date);
        int64_t n = target - step_;
        if (n <= 0) return;
        if (n > kMaxStepsPerSample) { step_ = target - kMaxStepsPerSample; n = kMaxStepsPerSample; acc_ = 0.0; accN_ = 0; }
        if (accN_ + n > kMaxStepsPerSample) { acc_ = 0.0; accN_ = 0; }
        acc_ += ym_.tapRaw(int(n));
        accN_ += n;
        step_ = target;
    }

    YM2149 ym_;
    int64_t step_ = 0;       // dernier pas 250 kHz atteint (stepOf)
    double acc_ = 0.0;       // somme des niveaux depuis la dernière conversion
    int64_t accN_ = 0;       // nombre de pas sommés
    double dc_ = 0.0;        // composante continue suivie
    float last_ = 0.0f;      // dernier niveau rendu
    bool primed_ = false;
};
