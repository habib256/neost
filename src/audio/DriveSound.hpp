// =============================================================================
//  DriveSound.hpp — Sortie hôte des bruits mécaniques du lecteur de disquette.
//
//  Le FDC transmet ses événements au mixeur d'échantillons par une file SPSC.
//  Ce périphérique hôte représente le bruit entendu près du boîtier.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <string>

#include "audio/DriveSoundMix.hpp"

class DriveSound {
public:
    ~DriveSound() { shutdown(); }
    explicit DriveSound(bool silent) : silent_(silent) {}
    DriveSound(const DriveSound&) = delete;
    DriveSound& operator=(const DriveSound&) = delete;

    bool init(const std::string& dir);
    void shutdown();

    void onEvent(FdcSound event);
    void setMotor(bool on) { motor_.store(on, std::memory_order_relaxed); }
    void setEnabled(bool on) { enabled_.store(on, std::memory_order_relaxed); }
    void setGain(float gain) { gain_.store(gain, std::memory_order_relaxed); }
    void setSpeed(int percent) { speed_.store(percent, std::memory_order_relaxed); }

private:
    const bool silent_;   // reste valable au changement de jeu d'échantillons
    void render(float* stereo, uint32_t frames);

    static constexpr uint32_t kEventCapacity = 64;
    std::array<FdcSound, kEventCapacity> events_{};
    std::atomic<uint32_t> read_{0}, write_{0};
    std::atomic<bool> motor_{false}, enabled_{false};
    std::atomic<float> gain_{1.0f};
    std::atomic<int> speed_{100};
    neost::DriveSoundMix mixer_;
    void* device_ = nullptr;  // ma_device opaque
};
