#include "io/FalconNvram.hpp"
#include <charconv>

// Octets utilisateur du Dallas ($0E..$3F), checksum Atari compris. Le
// calendrier a sa propre persistance et les registres de statut sont volatils.
std::string FalconNvram::batteryImage() const {
    constexpr char digits[] = "0123456789abcdef";
    std::string hex;
    for (size_t i = 14; i < bytes_.size(); ++i) {
        hex.push_back(digits[bytes_[i] >> 4]);
        hex.push_back(digits[bytes_[i] & 15]);
    }
    return hex;
}

bool FalconNvram::loadBatteryImage(std::string_view hex) {
    if (hex.size() != 2 * (bytes_.size() - 14)) return false;
    auto next = bytes_;
    for (size_t i = 14; i < next.size(); ++i) {
        const char* end = hex.data() + 2;
        const auto parsed = std::from_chars(hex.data(), end, next[i], 16);
        if (parsed.ec != std::errc{} || parsed.ptr != end) return false;
        hex.remove_prefix(2);
    }
    bytes_ = next;
    return true;
}

FalconNvram::FalconNvram() {
    bytes_[10] = 0x20;  // diviseur en marche, quartz interne 32 768 Hz
    bytes_[11] = 0x06;  // données binaires, 24 heures (attendu par TOS 4)
    bytes_[13] = 0x80;  // VRT : pile en état

    // Image initiale du profil VGA. [C] TOS 4.02 $E021F8 additionne $0E..$3D.
    // [D] Disposition des préférences Atari : Hatari falcon/nvram.c @ 36a8acf0.
    bytes_[22] = 0x11;  // format de date et d'heure
    bytes_[23] = '.';
    bytes_[29] = 0x1A;  // 80 colonnes, VGA, 16 couleurs
    bytes_[30] = 0x87;  // initiateur SCSI 7, sans arbitrage
    uint8_t sum = 0;
    for (unsigned i = 14; i < 62; ++i) sum += bytes_[i];
    bytes_[62] = uint8_t(~sum);
    bytes_[63] = sum;
}

void FalconNvram::reset() {
    index_ = 0;
    bytes_[11] &= 0x87; // RESET efface PIE, AIE, UIE et SQWE. La RAM est sur pile.
}

bool FalconNvram::running() const {
    return (bytes_[10] & 0x70) == 0x20 && !(bytes_[11] & 0x80);
}

uint8_t FalconNvram::encode(int number) const {
    return uint8_t((bytes_[11] & 4) ? number : ((number / 10) << 4) | (number % 10));
}

int FalconNvram::decode(uint8_t value) const {
    return (bytes_[11] & 4) ? value : 10 * (value >> 4) + (value & 15);
}

uint8_t FalconNvram::read(Rtc* clock) const {
    // [B] Dallas DS12887, figure 3 : UIP monte huit périodes de quartz
    // (244 µs) avant le transfert du calendrier. Transfert modélisé atomique.
    if (index_ == 10 && clock && running() && clock->subsecondTicks() >= 32768 - 8)
        return bytes_[10] | 0x80;
    if (index_ >= 10 || index_ == 1 || index_ == 3 || index_ == 5)
        return bytes_[index_];
    const auto date = clock && running() ? clock->getDateTime() : held_;
    switch (index_) {
    case 0: return encode(date.sec);
    case 2: return encode(date.min);
    case 4:
        if (bytes_[11] & 2) return encode(date.hour);
        return uint8_t(encode((date.hour + 11) % 12 + 1) | (date.hour >= 12 ? 0x80 : 0));
    case 6: return encode(date.wday + 1);
    case 7: return encode(date.day);
    case 8: return encode(date.month);
    case 9: return encode((date.year + 12) % 100); // [C] TOS 4.04 $E02052, époque 1968
    default: return 0;
    }
}

void FalconNvram::write(uint8_t value, Rtc* clock) {
    if (index_ == 12 || index_ == 13) return;  // statuts en lecture seule
    if (index_ == 10 || index_ == 11) {
        const bool wasRunning = running();
        const auto date = clock && wasRunning ? clock->getDateTime() : held_;
        if (index_ == 10) bytes_[10] = value & 0x7F; // UIP appartient au circuit
        else bytes_[11] = (value & 0x80) ? value & 0xEF : value;
        if (wasRunning && !running()) held_ = date;
        if (!wasRunning && running() && clock) {
            clock->setDateTime(held_);
            clock->getDateTime(); // origine de la prochaine seconde
        }
        return;
    }
    if (index_ >= 14 || index_ == 1 || index_ == 3 || index_ == 5) {
        bytes_[index_] = value;
        return;
    }
    auto date = clock && running() ? clock->getDateTime() : held_;
    const int n = decode(value);
    switch (index_) {
    case 0: if (n < 60) date.sec = n; break;
    case 2: if (n < 60) date.min = n; break;
    case 4:
        if (bytes_[11] & 2) {
            if (n < 24) date.hour = n;
        } else {
            const int hour = decode(value & 0x7F);
            if (hour >= 1 && hour <= 12) date.hour = hour % 12 + ((value & 0x80) ? 12 : 0);
        }
        break;
    case 6: if (n >= 1 && n <= 7) date.wday = n - 1; break;
    case 7: if (n >= 1 && n <= 31) date.day = n; break;
    case 8: if (n >= 1 && n <= 12) date.month = n; break;
    case 9: if (n < 100) date.year = (n + 88) % 100; break;
    }
    held_ = date;
    if (clock && running()) {
        clock->setDateTime(date);
        clock->getDateTime();
    }
}
