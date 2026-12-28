// =============================================================================
//  Audio.cpp — Implémentation miniaudio (l'unité qui DÉFINIT miniaudio).
//
//  Un seul .cpp doit poser MINIAUDIO_IMPLEMENTATION dans tout le projet ; il
//  fournit l'API ma_device utilisée par DriveSound.cpp sur une sortie hôte distincte.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "util/Log.hpp"

#include "audio/Audio.hpp"
#include "audio/Mt32Synth.hpp"
#include "audio/GmSynth.hpp"
#include "core/AudioMix.hpp"
#include "core/YM2149.hpp"
#include "core/DmaSound.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>

namespace {
// Callback du thread audio : pUserData pointe sur la sortie audio de la machine.
void dataCallback(ma_device* dev, void* output, const void* /*input*/, ma_uint32 frames) {
    static_cast<Audio*>(dev->pUserData)->render(static_cast<float*>(output), frames, dev->sampleRate);
}
} // namespace

Audio::Audio(YM2149& psg, DmaSound* dma) : psg_(psg), dma_(dma) {}

Audio::~Audio() { stop(); }

// CONSOMMATEUR (thread audio) : lit l'anneau rempli par produceFrame. Pendant
// l'amorçage il garde la réserve en cours de remplissage et sort du silence.
void Audio::render(float* out, uint32_t frames, uint32_t /*sampleRate*/) {
    const uint32_t need = frames * 2;                       // sortie stéréo entrelacée
    const bool adaptive = adaptiveFalcon_.load(std::memory_order_relaxed);
    const uint32_t prime = adaptive ? falconPrimeSamples_ : primeSamples_;
    // Diagnostic : taille réelle des blocs demandés par le backend (3 premiers
    // callbacks). Un bloc PLUS GRAND que le coussin (primeSamples_) rendrait
    // l'underrun STRUCTUREL : chaque callback viderait l'anneau tout juste amorcé.
    static int dbg = 0;
    if (dbg < 3 && neost::log::verbose()) { std::fprintf(stderr, "[Audio] callback: %u frames (ring %zu floats, cushion %u frames)\n",
                                frames, ring_.available(), prime); ++dbg; }
    bool fadeIn = false;
    if (!primed_) {
        // Le Falcon retrouve sa réserve complète avant de relancer le lecteur.
        // Sur les autres machines, un petit coussin suffit après un micro-décrochage.
        const uint32_t threshold = adaptive
            ? std::max(frames, prime)
            : neost::pacing::refillThreshold(
                played_, dryFrames_, frames, prime, recoverSamples_, longGapFrames_);
        // Un bloc plus grand que l'anneau est servi avec le silence de pull().
        const size_t needed = std::min(ring_.capacity(), size_t(threshold) * 2);
        if (ring_.available() < needed) {
            std::fill(out, out + need, 0.0f);
            if (played_ && dryFrames_ < 0x7FFFFFFFu - frames) dryFrames_ += frames;
            return;
        }
        fadeIn  = played_;                                // reprise après coupure : fondu
        primed_ = true;                                   // coussin atteint → on démarre la lecture
        played_ = true;
        dryFrames_ = 0;
    }
    if (adaptive && fadeIn) falconClock_.gain = 0.0;
    const size_t got = adaptive
        ? ring_.pullAdaptiveStereo(out, frames, falconClock_, prime, rate_) * 2
        : ring_.pull(out, need);
    if (!adaptive) {
        falconClock_ = {};
        if (fadeIn) neost::pacing::fadeStereo(out, frames, std::min<uint32_t>(frames, rate_ / 500), true);
    }
    if (got < need) {                                       // underrun → on reconstitue le coussin
        // Fondu de sortie sur la fin de ce qui restait (~2 ms) : la coupure franche cliquait.
        const uint32_t validFrames = uint32_t(got / 2);
        if (adaptive) falconClock_ = {0.0, 1.0, 0.0};
        else neost::pacing::fadeStereo(out, validFrames, std::min<uint32_t>(validFrames, rate_ / 500), false);
        primed_ = false;
        dryFrames_ = frames - validFrames;                  // à sec depuis ce bloc
        underruns_.fetch_add(1, std::memory_order_relaxed); // diagnostic « son haché »
    }
}

// PRODUCTEUR (thread d'émulation, après runFrame) : génère le son de la trame et le
// pousse dans l'anneau. Le PSG est synthétisé en REJOUANT ses écritures horodatées
// (synthesizeFrame → modulations sous-buffer : digidrums, sync-buzzer), puis on mixe le
// son DMA STE, le volume et la tonalité LMC1992, avant clamp.
void Audio::produceFrame(int64_t frameCycles, int64_t frameEndCycle, int speed) {
    if (!started_) {                                  // pas de périphérique : on draine juste les événements
        psg_.clearEvents();
        if (dma_) dma_->clearEvents();
        // Le MT-32 était OUBLIÉ ici : Mt32Synth::byteAt empile dès que le synthé est
        // ouvert, mais sa file n'est vidée que par render(), qui est justement ce
        // qu'on saute. Sans périphérique audio, elle grossissait donc sans fin — et
        // au retour du son (cf. la reprise automatique ci-dessous) tout le retard
        // partait d'un coup dans une seule trame. Devenu atteignable par tous depuis
        // que le MT-32 est actif par défaut.
        if (mt32_) mt32_->clearEvents();
        if (gm_) gm_->clearEvents();               // même file, même dérive sinon
        return;
    }
    // Périphérique hôte PERDU (débranché, suspend/resume, backend brut) : le thread audio
    // meurt en silence — plus d'underrun signalé, anneau saturé, son mort jusqu'au
    // redémarrage. On surveille l'état du device et on retente un start ~1×/s.
    if (device_) {
        auto* dev = static_cast<ma_device*>(device_);
        if (ma_device_get_state(dev) == ma_device_state_stopped) {
            if (devLostFrames_++ == 0)
                std::fprintf(stderr, "[Audio] audio device stopped — auto-resuming…\n");
            if (devLostFrames_ % 50 == 0 && ma_device_start(dev) == MA_SUCCESS) {
                std::fprintf(stderr, "[Audio] audio device resumed\n");
                devLostFrames_ = 0;
            }
        } else devLostFrames_ = 0;
    }

    const neost::FalconAudio* falcon = falconSource_ ? falconSource_() : nullptr;
    // Ralenti du débogueur (1 à 10 %) : silence, mais les journaux du PSG et du DMA sont
    // vidés comme à l'anneau saturé ci-dessous (contrat de mixEmulatedFrame ; MT-32 et GM
    // gardés de même, bornés par leur file). L'anneau s'assèche une fois, puis le rappel
    // joue du silence sans compter d'autre décrochage ; au retour à 25 % et plus, il se
    // regarnit comme après une pause.
    if (!neost::pacing::audibleSpeed(speed)) {
        neost::mixEmulatedFrame(psg_, dma_, false, 0, 0, frameCycles, mixBuf_, 1.0f, 1.0f, falcon);
        return;
    }
    const bool adaptive = falcon && falcon->crossbar;
    adaptiveFalcon_.store(adaptive, std::memory_order_relaxed);
    // Éviter de moduler le rendu du DAC d'une trame à l'autre. Le lecteur
    // fractionnaire rattrape la dérive de l'hôte sur le flux déjà synthétisé.
    const uint32_t guestRate = neost::pacing::guestAudioRate(rate_, speed);
    const int n = adaptive ? pacer_.nominalSamplesForFrame(frameCycles, guestRate)
                           : pacer_.samplesForFrame(frameCycles, guestRate,
                                                    int(primeSamples_), int(ring_.available() / 2));
    // Anneau saturé : on draine PSG/DMA (un échantillon perdu ne laisse pas de trace).
    // Le MT-32, lui, est DÉLIBÉRÉMENT conservé : jeter un Note-Off laisserait une note
    // bloquée. C'est transitoire, les événements repartent à la trame suivante, et
    // kMaxPending (Mt32Synth) borne le pire cas.
    if (n <= 0) {
        neost::mixEmulatedFrame(psg_, dma_, false, 0, 0, frameCycles, mixBuf_, 1.0f, 1.0f, falcon);
        return;
    }

    // Chaîne YM horodaté + DMA STE + LMC1992 : PARTAGÉE avec le headless et le
    // frontend web (core/AudioMix.cpp). Elle vivait ici en clair, recopiée dans les
    // deux autres — et la copie web avait dérivé sur l'ancienne API mono non
    // horodatée (samples inaudibles dans le navigateur).
    // Branche DMA gatée par le MODÈLE COURANT (cf. setDmaGate) : sur ST/Mega ST le
    // gain de rattrapage LMC ×2 (compensation du ½-YM STE, outScale_ 0.5) doublerait
    // un YM à pleine échelle (outScale_ 1.0) → clipping ; et l'état microwire d'une
    // session STE (reconfigure à chaud) colorerait le ST.
    const bool dmaOn = dma_ && (!dmaGate_ || dmaGate_());
    float* st = neost::mixEmulatedFrame(psg_, dma_, dmaOn,
                                        uint32_t(n), guestRate, frameCycles, mixBuf_, gainYm_, gainDma_,
                                        falcon);
    if (!st) return;
    // Roland MT-32/CM-32L (Munt) : événements MIDI datés de la trame → rendu → mix.
    if (mt32_ && mt32_->isOpen()) {
        mt32_->setGain(0.9f * gainMt32_);
        mt32_->render(st, n, frameEndCycle >= 0 ? frameEndCycle - frameCycles : 0, frameCycles);
    }
    // Synthé GM intégré (TinySoundFont) : même contrat que le MT-32.
    if (gm_ && gm_->isOpen()) {
        gm_->setGain(0.9f * gainGm_);
        gm_->render(st, n, frameEndCycle >= 0 ? frameEndCycle - frameCycles : 0, frameCycles);
    }
    if (tap_) tap_(st, n);
    // Volume maître utilisateur (menu), appliqué en RAMPE linéaire sur le bloc depuis la
    // valeur effective du bloc précédent : un saut instantané (mute 1→0 en plein signal,
    // drag du slider) posait une marche d'amplitude par bloc de ~20 ms (clic / zipper).
    pacer_.applyMasterVolume(st, n, masterVol_);
    neost::pacing::AudioPacer::clampStereo(st, n);         // garde-fou anti-saturation

    // Un périphérique suspendu peut finir par remplir l'anneau. Si une partie
    // du signal a été perdue, amortir la reprise depuis la dernière paire
    // effectivement mise en file, avant le rééchantillonnage de l'hôte.
    if (adaptive && falconOutputGap_) {
        const uint32_t blendFrames = std::min(uint32_t(n), std::max(1u, rate_ * 3 / 1000));
        for (uint32_t i = 0; i < blendFrames; ++i) {
            const float blend = float(i) / float(blendFrames);
            st[2 * i] = lastQueuedLeft_ + blend * (st[2 * i] - lastQueuedLeft_);
            st[2 * i + 1] = lastQueuedRight_ + blend * (st[2 * i + 1] - lastQueuedRight_);
        }
    }
    const size_t queued = ring_.push(st, size_t(2 * n));
    if (adaptive && queued >= 2) {
        lastQueuedLeft_ = st[queued - 2];
        lastQueuedRight_ = st[queued - 1];
    }
    falconOutputGap_ = adaptive && queued < size_t(2 * n);

    // Diagnostic : un underrun isolé peut arriver (chargement, déplacement de fenêtre) ;
    // RÉPÉTÉ, c'est que la boucle d'émulation ne tient pas la cadence des trames (son
    // haché + temps émulé ralenti). On signale avec la CADENCE OBSERVÉE de la boucle
    // (appels produceFrame/s réels) pour rendre le déficit lisible — limité ~1 msg/5 s.
    using dclock = std::chrono::steady_clock;
    static dclock::time_point t0 = dclock::now();
    static long calls = 0;
    ++calls;
    if (underrunMuteFrames_ > 0) --underrunMuteFrames_;
    const uint32_t u = underruns_.load(std::memory_order_relaxed);
    // Terminal sobre (GUI) : un décrochage ISOLÉ — bascule borne/bureau, Apply, chargement
    // d'une disquette, l'émulation s'est arrêtée un instant — n'est pas un défaut. On ne
    // prévient que s'il se RÉPÈTE (3 depuis le dernier message), signe que l'hôte ne tient
    // pas la cadence. En --verbose, chaque décrochage est signalé comme avant.
    const bool report = neost::log::verbose() ? (u != underrunsSeen_) : (u >= underrunsSeen_ + 3);
    if (report && underrunMuteFrames_ <= 0) {
        const double secs = std::chrono::duration<double>(dclock::now() - t0).count();
        // ⚠ « 50/60 » était FAUX en haute résolution : le mode mono tourne à 71,2 Hz,
        // et l'on y lisait « 71.4 real frames/s (expected ~50/60) » comme un emballement
        // alors que la boucle était À L'HEURE. Les trois cadences nominales sont donc
        // citées ; ce qui signale un vrai problème, c'est l'underrun lui-même.
        std::fprintf(stderr, "[Audio] ring underrun (total %u) — emulation loop: %.1f real frames/s "
                             "(nominal 50 PAL / 60 NTSC / 71 mono), ring %zu\n",
                     u, secs > 0 ? calls / secs : 0.0, ring_.available());
        underrunsSeen_ = u;
        underrunMuteFrames_ = 250;                        // ≈ 5 s à 50 trames/s
        t0 = dclock::now(); calls = 0;                    // fenêtre de mesure suivante
    }
}

bool Audio::start(bool falcon, bool silent) {
    if (device_) return true;
    auto* dev = new ma_device();
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format   = ma_format_f32;   // on synthétise en float
    cfg.playback.channels = 2;               // STÉRÉO : son DMA STE L/R + panoramique LMC1992
    cfg.sampleRate        = 48000;
    cfg.dataCallback      = dataCallback;
    cfg.pUserData         = this;            // le callback reçoit l'instance Audio

    // Le périphérique nul continue de drainer les échantillons et préserve
    // le mix de la capture vidéo, sans ouvrir la sortie du bureau.
    const ma_backend sink = ma_backend_null;
    const auto init = silent ? ma_device_init_ex(&sink, 1, nullptr, &cfg, dev)
                             : ma_device_init(nullptr, &cfg, dev);
    if (init != MA_SUCCESS) {
        std::fprintf(stderr, "[Audio] ma_device_init failed\n");
        delete dev;
        return false;
    }
    // TOUT ce que le callback render() lit (rate_, coussin primeSamples_, anneau,
    // amorçage primed_) doit être posé AVANT ma_device_start : le thread audio
    // démarre DANS cet appel et appellerait sinon render() sur un état à moitié
    // initialisé (data race). La fréquence réelle négociée est connue dès
    // ma_device_init.
    rate_    = dev->sampleRate ? dev->sampleRate : cfg.sampleRate;  // fréquence réelle négociée
    primeSamples_ = rate_ * latencyMs_ / 1000; // coussin ≈ latencyMs_ (défaut 85 ms) à la fréquence réelle
    falconPrimeSamples_ = rate_ * effectiveLatencyMs(latencyMs_, true) / 1000;
    adaptiveFalcon_.store(falcon, std::memory_order_relaxed);
    recoverSamples_ = std::max(1u, rate_ / 50); // ≈20 ms ; render() le monte à la taille du callback si besoin
    longGapFrames_  = std::max(1u, rate_ / 20); // ≈50 ms à sec = vraie coupure (cf. refillThreshold)
    dryFrames_      = 0;
    ring_.clear();
    primed_      = false;                     // ré-amorçage propre
    played_      = false;
    falconClock_ = {0.0, 1.0, 0.0};
    falconOutputGap_ = false;
    pacer_.reset();
    if (ma_device_start(dev) != MA_SUCCESS) {
        std::fprintf(stderr, "[Audio] ma_device_start failed\n");
        ma_device_uninit(dev);
        delete dev;
        return false;
    }
    device_  = dev;
    started_ = true;
    if (neost::log::verbose())
        std::printf("[Audio] miniaudio started: %u Hz STEREO, latency ~%u ms (%s)\n",
                    rate_, effectiveLatencyMs(latencyMs_, falcon),
                    dev->pContext->backend == ma_backend_null ? "null output" : "machine output");
    std::fflush(stdout);   // visible même si l'appli est tuée (diagnostic)
    return true;
}

void Audio::stop() {
    if (!device_) return;
    auto* dev = static_cast<ma_device*>(device_);
    ma_device_uninit(dev);
    delete dev;
    device_  = nullptr;
    started_ = false;
}
