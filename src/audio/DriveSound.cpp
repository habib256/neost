// =============================================================================
//  DriveSound.cpp — Sortie hôte indépendante pour les bruits du lecteur.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "audio/DriveSound.hpp"
#include "miniaudio.h"
#include "util/Log.hpp"

#include <algorithm>
#include <cstdio>
#include <memory>

bool DriveSound::init(const std::string& dir) {
    shutdown();
    // La mécanique a sa propre sortie, indépendante du volume de l'Atari.
    // Le banc vérifie le chargement des deux jeux sans ouvrir le périphérique hôte.
    if (silent_) {
        if (neost::log::verbose()) std::fprintf(stderr, "[DriveSound] Silent run, no output device\n");
        return mixer_.load(dir, 48000);
    }
    auto device = std::make_unique<ma_device>();
    auto cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate = 48000;
    cfg.pUserData = this;
    cfg.dataCallback = [](ma_device* dev, void* output, const void*, ma_uint32 frames) {
        static_cast<DriveSound*>(dev->pUserData)->render(static_cast<float*>(output), frames);
    };
    if (ma_device_init(nullptr, &cfg, device.get()) != MA_SUCCESS) {
        std::fprintf(stderr, "[DriveSound] Could not open the mechanical effects output\n");
        return false;
    }
    if (!mixer_.load(dir, device->sampleRate) || ma_device_start(device.get()) != MA_SUCCESS) {
        std::fprintf(stderr, "[DriveSound] Could not start mechanical effects (%s)\n", dir.c_str());
        ma_device_uninit(device.get());
        return false;
    }
    device_ = device.release();
    if (neost::log::verbose())
        std::fprintf(stderr, "[DriveSound] Independent mechanical effects output ready\n");
    return true;
}

void DriveSound::shutdown() {
    if (!device_) return;
    auto* device = static_cast<ma_device*>(device_);
    ma_device_uninit(device);
    delete device;
    device_ = nullptr;
    read_.store(0, std::memory_order_relaxed);
    write_.store(0, std::memory_order_relaxed);
    motor_.store(false, std::memory_order_relaxed);
}

void DriveSound::onEvent(FdcSound event) {
    if (silent_) return;  // pas de consommateur de la file
    if (event == FdcSound::MotorOn || event == FdcSound::MotorOff) {
        setMotor(event == FdcSound::MotorOn);
        return;
    }
    if (!enabled_.load(std::memory_order_relaxed)) return;
    const uint32_t write = write_.load(std::memory_order_relaxed);
    if (write - read_.load(std::memory_order_acquire) == kEventCapacity) return;
    events_[write % kEventCapacity] = event;
    write_.store(write + 1, std::memory_order_release);
}

void DriveSound::render(float* stereo, uint32_t frames) {
    const bool enabled = enabled_.load(std::memory_order_relaxed);
    mixer_.setMotor(enabled && motor_.load(std::memory_order_relaxed));
    uint32_t read = read_.load(std::memory_order_relaxed);
    const uint32_t write = write_.load(std::memory_order_acquire);
    for (; read != write; ++read) {
        if (enabled) mixer_.onEvent(events_[read % kEventCapacity]);
    }
    read_.store(read, std::memory_order_release);
    std::fill_n(stereo, std::size_t(frames) * 2, 0.0f);
    mixer_.mix(stereo, int(frames), enabled ? gain_.load(std::memory_order_relaxed) : 0.0f,
               speed_.load(std::memory_order_relaxed) / 100.0);
}
