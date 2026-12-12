// =============================================================================
//  SampleRing.hpp — Anneau d'échantillons SPSC (lock-free) émulation → audio.
//
//  Un SEUL producteur (thread d'émulation : Audio::produceFrame, après chaque
//  trame) et un SEUL consommateur (thread audio miniaudio : Audio::render). C'est
//  la frontière du modèle « push » horodaté de la Phase C : la forme d'onde est
//  générée sur l'horloge d'émulation (où les écritures de registres sont datées au
//  cycle près) puis transmise au thread audio pour la lecture.
//
//  Lock-free via deux compteurs atomiques à course libre (write/read) ; capacité
//  = puissance de 2 (masque). Underrun (consommateur trop rapide) → silence ;
//  overflow (producteur trop rapide, ex. avance rapide) → on jette le surplus.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <atomic>
#include <vector>
#include <cstdint>
#include <cstddef>

class SampleRing {
public:
    // capPow2 DOIT être une puissance de 2 (sinon le masque est faux).
    explicit SampleRing(size_t capPow2 = 16384)
        : buf_(capPow2, 0.0f), mask_(capPow2 - 1) {}

    size_t capacity() const { return buf_.size(); }
    // Nombre d'échantillons lisibles (vu producteur ET consommateur, approx. sûre).
    size_t available() const {
        const uint64_t r = r_.load(std::memory_order_acquire);
        return size_t(w_.load(std::memory_order_acquire) - r);
    }
    size_t space() const { return buf_.size() - available(); }

    // Producteur : pousse jusqu'à `n` échantillons. Renvoie le nombre réellement
    // écrit (< n si l'anneau est plein → le surplus est jeté, latence bornée).
    size_t push(const float* src, size_t n) {
        const uint64_t w = w_.load(std::memory_order_relaxed);
        const uint64_t r = r_.load(std::memory_order_acquire);
        const size_t   free = buf_.size() - size_t(w - r);
        const size_t   k = n < free ? n : free;
        for (size_t i = 0; i < k; ++i) buf_[(w + i) & mask_] = src[i];
        w_.store(w + k, std::memory_order_release);
        return k;
    }

    // Consommateur : tire `n` échantillons dans `dst`, complète par du SILENCE en
    // cas d'underrun. Renvoie le nombre réellement lu (avant remplissage à zéro).
    size_t pull(float* dst, size_t n) {
        const uint64_t r = r_.load(std::memory_order_relaxed);
        const uint64_t w = w_.load(std::memory_order_acquire);
        const size_t   avail = size_t(w - r);
        const size_t   k = n < avail ? n : avail;
        for (size_t i = 0; i < k; ++i) dst[i] = buf_[(r + i) & mask_];
        for (size_t i = k; i < n; ++i) dst[i] = 0.0f;        // underrun → silence
        r_.store(r + k, std::memory_order_release);
        return k;
    }

    struct StereoClock {
        double phase = 0.0;
        double speed = 1.0;
        double gain = 1.0;
    };

    // Consommateur Falcon : le producteur rend à débit nominal. Corrige seulement
    // l'horloge de lecture, en interpolant le même flux stéréo à travers les
    // frontières des trames et du tampon circulaire. Aucun verrou ni allocation.
    size_t pullAdaptiveStereo(float* dst, size_t frames, StereoClock& clock,
                              uint32_t cushionFrames, uint32_t sampleRate) {
        uint64_t r = r_.load(std::memory_order_relaxed);
        const uint64_t w = w_.load(std::memory_order_acquire);
        const double queued = double((w - r) / 2);
        const double cushion = std::max(1u, cushionFrames);
        // La réserve absorbe les à-coups. L'asservissement corrige la dérive des
        // horloges sans ralentir la musique quand la file approche du vide.
        const double target = std::clamp(1.0 + 0.04 * (queued / cushion - 0.9), 0.99, 1.01);
        const double slew = 1.0 / std::max(1.0, sampleRate * 0.035);
        const double fade = std::max(1.0, sampleRate * 0.003);
        size_t i = 0;
        for (; i < frames && r < w; ++i) {
            const uint64_t remaining = (w - r) / 2;
            const uint64_t next = remaining > 1 ? r + 2 : r;
            const double phase = clock.phase;
            clock.speed += (target - clock.speed) * slew;
            clock.phase += clock.speed;
            const auto advance = uint64_t(clock.phase);
            clock.phase -= double(advance);
            // Descendre avant le dernier échantillon, même si le vide se produit
            // à la jonction de deux callbacks. La reprise utilise la même rampe.
            const double tailGain = advance >= remaining ? 0.0 : double(remaining - 1) / fade;
            clock.gain = std::min({1.0, clock.gain + 1.0 / fade, tailGain});
            for (size_t channel = 0; channel < 2; ++channel) {
                const double a = buf_[(r + channel) & mask_];
                const double b = buf_[(next + channel) & mask_];
                dst[2 * i + channel] = float((a + phase * (b - a)) * clock.gain);
            }
            r += 2 * std::min(advance, remaining);
        }
        std::fill(dst + 2 * i, dst + 2 * frames, 0.0f);
        r_.store(r, std::memory_order_release);
        return i;
    }

    // Vide l'anneau (consommateur). Sert à amorcer/relancer après une coupure.
    void clear() { r_.store(w_.load(std::memory_order_acquire), std::memory_order_release); }

private:
    std::vector<float>    buf_;
    size_t                mask_;
    std::atomic<uint64_t> w_{0};   // position d'écriture (producteur) — course libre
    std::atomic<uint64_t> r_{0};   // position de lecture (consommateur) — course libre
};
