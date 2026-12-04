// =============================================================================
//  Mc146818.hpp — Ce que le MC146818A du TT (TtRtc) et le DS1287 du Falcon
//  (FalconNvram) ont en commun : codage des octets d'heure, période de
//  l'interruption périodique, code « indifférent » des alarmes.
//
//  [B] Motorola MC146818A, Advance Information (ADI-1026), table 5 p. 13 et
//      « Register B » ; [B] Dallas DS12887 rév. 022798 (description complète
//      du DS1287, à laquelle renvoie sa fiche d'une page), table 1 p. 3, p. 6 et
//      tableau 2 p. 6. Les deux puces sont identiques sur ces points.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>

namespace mc146818 {

constexpr uint64_t kCrystalHz = 32768;
// Registre B.
constexpr uint8_t kSet = 0x80, kPie = 0x40, kAie = 0x20, kUie = 0x10;
constexpr uint8_t kBinary = 0x04, kHour24 = 0x02, kDse = 0x01;
// Registre C.
constexpr uint8_t kIrqf = 0x80, kPf = 0x40, kAf = 0x20, kUf = 0x10;

// Période de l'interruption périodique en tics du quartz 32 768 Hz (0 = aucune).
// [B] MC146818A table 5 p. 13, DS12887 table 1 p. 3 : RS = 1 et 2 rebouclent sur
// 256 et 128 Hz avec ce quartz.
inline unsigned periodicTicks(uint8_t regA) {
    const unsigned rate = regA & 15;
    if (rate == 0) return 0;
    if (rate < 3) return 1u << (rate + 6);
    return 1u << (rate - 1);
}

// Octet d'heure selon DM (binaire ou BCD).
inline uint8_t encode(uint8_t regB, int number) {
    return uint8_t((regB & kBinary) ? number : ((number / 10) << 4) | (number % 10));
}

// Heures 0-23 selon 24/12 : [B] DS12887 tableau 2 p. 6, bit 7 = PM en mode 12 h.
inline uint8_t encodeHour(uint8_t regB, int hour) {
    if (regB & kHour24) return encode(regB, hour);
    return uint8_t(encode(regB, (hour + 11) % 12 + 1) | (hour >= 12 ? 0x80 : 0));
}

// [B] DS12887 p. 6 ; MC146818A « Alarm » : C0h-FFh = « indifférent ».
inline bool alarmMatches(uint8_t alarm, uint8_t value) {
    return (alarm & 0xC0) == 0xC0 || alarm == value;
}

}  // namespace mc146818
