#pragma once
#include "io/Rtc.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

// Dallas DS1287 du Falcon. Les deux ports sur la voie basse du bus
// sélectionnent l'un des 64 octets puis accèdent à son contenu.
// L'amorçage TOS utilise l'heure et la RAM. Les événements périodiques,
// d'alarme et de changement d'heure saisonnier ne sont pas encore générés.
class FalconNvram {
public:
    FalconNvram();
    void reset();
    uint8_t index() const { return index_; }
    // [F] Les six bits d'adresse utiles sont décodés ; les miroirs au-delà
    // de $3F restent à mesurer sur la carte Falcon.
    void select(uint8_t index) { index_ = index & 0x3F; }
    uint8_t read(Rtc* clock) const;
    void write(uint8_t value, Rtc* clock);
    std::string batteryImage() const;
    bool loadBatteryImage(std::string_view hex);

private:
    bool running() const;
    uint8_t encode(int number) const;
    int decode(uint8_t value) const;
    std::array<uint8_t, 64> bytes_{};
    uint8_t index_ = 0;
    Rtc::DateTime held_{};
};
