#include "io/FalconNvram.hpp"
#include "core/StateArchive.hpp"
#include "io/Mc146818.hpp"
#include <algorithm>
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

// Image de la RAM à la mise sous tension (octets 14-63). [C] TOS 4.02 $E021F8 additionne
// $0E..$3D. [D] Disposition des préférences Atari : Hatari falcon/nvram.c @ 36a8acf0.
// Mode vidéo de démarrage (octets 28-29, mot Vsetmode) : $0082, ST basse compatible, sans
// bit PAL ni VGA, quel que soit le moniteur. [C] TOS 4.04 (désassemblé, puis exécuté) :
//  - NVMaccess(2) ($E021C4, le « reset NVRAM » de Ctrl+Alt+Undo au démarrage, $E00AA2-$E00ADA)
//    efface les octets $0E-$3F puis y écrit les 16 octets de la table ROM $E49B82
//    (`00×9 2F 20 FF FF FF 00 00`) : mot vidéo $0000 ; TOS 4.02 : même table en $E49B22 ;
//  - au démarrage ($E004C2-$E00518, $E0055C-$E00566), une NVRAM à somme fausse prend la même
//    table, et un mot vidéo nul devient $0082. Exécuté sous NeoST : RGB → 320 × 200 à 60 Hz,
//    VGA → ST basse VGA ;
//  - le bureau sans NEWDESK.INF suit l'INF de la ROM ($E597DE, « #E 18 03 00 06 00 82 ») :
//    ST basse quel que soit le mot de la NVRAM (exécuté : NVRAM $001A sur VGA → bureau en
//    ST basse), le bit PAL du mode courant conservé.
// NeoST pose $0082 plutôt que $0000 : TOS 4.0x démarre pareil (le mot nul y devient $0082),
// et EmuTOS, qui prend le mot tel quel ([C] bios/screen.c screen_init_mode, master du
// 2026-12-04), démarre aussi en ST basse au lieu d'un mode de 2 couleurs.
// Les autres octets sont ceux d'une NVRAM configurée, pas ceux de la table de reset : format
// de date $11 '.' et initiateur SCSI $87 ([D] Hatari nvram.c:166 @ 36a8acf0), délai de démarrage
// nul (octet 24, en secondes, attendu en $E00986-$E00A4E ; la table de reset et Hatari y
// mettent $20 = 32 s, que NeoST épargne aux bancs).
// [F] Le contenu d'une NVRAM sortie d'usine (programmée en usine ou vierge) n'est pas
// relevé ; une lecture des octets $0E-$3F d'un Falcon neuf le trancherait. [C] Le diagnostic
// d'Atari (techpubs WP/SPARROW/DIAGS/NVRAM.S) y range des résultats d'essai et un numéro de
// série : elle pouvait donc ne pas être vierge.
std::array<uint8_t, 64> FalconNvram::factoryImage() {
    std::array<uint8_t, 64> b{};
    b[22] = 0x11;  // format de date et d'heure
    b[23] = '.';
    b[28] = 0x00;
    b[29] = 0x82;  // ST basse compatible ([C] défaut de TOS 4.04, cf. ci-dessus)
    b[30] = 0x87;  // initiateur SCSI 7, sans arbitrage
    uint8_t sum = 0;
    for (unsigned i = 14; i < 62; ++i) sum += b[i];
    b[62] = uint8_t(~sum);
    b[63] = sum;
    return b;
}

void FalconNvram::setBootVideoMode(uint16_t mode) {
    bytes_[28] = uint8_t(mode >> 8);
    bytes_[29] = uint8_t(mode);
    // [C] TOS 4.02 $E021F8 : somme des octets $0E..$3D, complément en $3E, somme en $3F.
    uint8_t sum = 0;
    for (unsigned i = 14; i < 62; ++i) sum += bytes_[i];
    bytes_[62] = uint8_t(~sum);
    bytes_[63] = sum;
}

FalconNvram::FalconNvram() {
    bytes_ = factoryImage();
    bytes_[10] = 0x20;  // diviseur en marche, quartz interne 32 768 Hz
    bytes_[11] = 0x06;  // données binaires, 24 heures (attendu par TOS 4)
    bytes_[13] = 0x80;  // VRT : pile en état
}

namespace {
// Jours depuis le 1er janvier 1970 (calendrier grégorien proleptique), et retour.
int64_t daysFromCivil(int64_t y, int m, int d) {
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
void civilFromDays(int64_t z, int64_t& y, int& m, int& d) {
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp = (5 * doy + 2) / 153;
    d = int(doy - (153 * mp + 2) / 5 + 1);
    m = int(mp < 10 ? mp + 3 : mp - 9);
    y = yoe + era * 400 + (m <= 2);
}
// Année du calendrier Rtc : 0-99 depuis 1980 (cf. Rtc::DateTime).
int64_t linearSecond(const Rtc::DateTime& t) {
    return daysFromCivil(1980 + t.year, t.month, t.day) * 86400 + t.hour * 3600 + t.min * 60 + t.sec;
}
Rtc::DateTime fromLinear(int64_t s) {
    const int64_t days = s >= 0 ? s / 86400 : (s - 86399) / 86400;
    const int64_t tod = s - days * 86400;
    int64_t y; int m, d;
    civilFromDays(days, y, m, d);
    Rtc::DateTime t;
    t.sec = int(tod % 60); t.min = int(tod / 60 % 60); t.hour = int(tod / 3600);
    t.wday = int(((days % 7) + 11) % 7);   // 1er janvier 1970 = jeudi
    t.day = d; t.month = m; t.year = int(((y - 1980) % 100 + 100) % 100);
    return t;
}
// Jour du mois du n-ième dimanche (n > 0) ou du dernier (n = 0) d'un mois.
int sunday(int64_t year, int month, int n) {
    const int64_t first = daysFromCivil(year, month, 1);
    const int wfirst = int(((first % 7) + 11) % 7);
    const int firstSunday = 1 + (7 - wfirst) % 7;
    if (n > 0) return firstSunday + 7 * (n - 1);
    const int length = int(daysFromCivil(month == 12 ? year + 1 : year, month == 12 ? 1 : month + 1, 1) - first);
    return firstSunday + 7 * ((length - firstSunday) / 7);
}
}  // namespace

void FalconNvram::reset() {
    // [B] DS12887 p. 4 (broche RESET) : efface PIE, AIE, UIE, SQWE et les drapeaux du
    // registre C ; ni l'heure, ni la RAM, ni SET, DM, 24/12, DSE, RS, DV. Sur le Falcon
    // elle ne bouge qu'à la mise sous tension (schéma, cf. en-tête).
    index_ = 0;
    bytes_[11] &= 0x87;
    flags_ = 0;
    synced_ = false;
}

bool FalconNvram::running() const {
    return dividerRunning() && !(bytes_[11] & mc146818::kSet);
}

Rtc::DateTime FalconNvram::internal(Rtc* clock) const {
    return clock && dividerRunning() ? clock->getDateTime() : stopped_;
}

Rtc::DateTime FalconNvram::userCopy(Rtc* clock) const {
    return (bytes_[11] & mc146818::kSet) ? held_ : internal(clock);
}

// Une date posée dans la copie interne garde la phase du diviseur : [B] DS12887 p. 8, seul
// DV remet la chaîne de décompte à zéro.
void FalconNvram::setInternal(Rtc* clock, const Rtc::DateTime& t) {
    if (clock && dividerRunning()) clock->loadDateTime(t);
    else stopped_ = t;
    synced_ = false;                              // saut d'heure : pas de seconde écoulée
}

uint8_t FalconNvram::encode(int number) const { return mc146818::encode(bytes_[11], number); }

int FalconNvram::decode(uint8_t value) const {
    return (bytes_[11] & 4) ? value : 10 * (value >> 4) + (value & 15);
}

// [B] DS12887 p. 9 (DSE) : « On the first Sunday in April the time increments from
// 1:59:59 AM to 3:00:00 AM. On the last Sunday in October when the time first reaches
// 1:59:59 AM it changes to 1:00:00 AM. » (Le MC146818A du TT prend le DERNIER dimanche
// d'avril : écart de la puce, cf. TtRtc.)
void FalconNvram::daylightSaving(Rtc* clock, int64_t from, int64_t& to) {
    int64_t y0; int m, d;
    civilFromDays(from / 86400, y0, m, d);
    for (int64_t y = y0; y <= y0 + 1; ++y) {
        const int64_t spring = daysFromCivil(y, 4, sunday(y, 4, 1)) * 86400 + 2 * 3600;
        if (from < spring && spring <= to) {
            clock->advanceSeconds(3600);
            to += 3600;
        }
        const int64_t autumn = daysFromCivil(y, 10, sunday(y, 10, 0)) * 86400 + 2 * 3600;
        if (from < autumn && autumn <= to && fallBackYear_ != int32_t(y)) {
            to -= 3600;
            clock->loadDateTime(fromLinear(to));   // la phase du diviseur continue
            fallBackYear_ = int32_t(y);
        }
    }
}

void FalconNvram::catchUp(Rtc* clock) {
    if (!clock || !dividerRunning()) { synced_ = false; return; }
    const auto date = clock->getDateTime();
    int64_t second = linearSecond(date);
    if (synced_ && second > lastSecond_ && (bytes_[11] & mc146818::kDse))
        daylightSaving(clock, lastSecond_, second);
    const int64_t tick = second * int64_t(mc146818::kCrystalHz) + clock->subsecondTicks();
    if (!synced_ || tick < lastTick_) {
        synced_ = true;
        lastSecond_ = second;
        lastTick_ = tick;
        return;
    }
    // [B] DS12887 p. 9-10 : PF à chaque front de la prise choisie du diviseur, AF quand
    // l'heure égale l'alarme, UF après chaque mise à jour, posés quels que soient PIE,
    // AIE et UIE. p. 7 : la mise à jour a lieu chaque seconde « regardless of the SET
    // bit » (seule la copie utilisateur est figée) : UF et AF suivent donc SET aussi.
    if (const unsigned period = mc146818::periodicTicks(bytes_[10]);
        period && tick / period != lastTick_ / period)
        flags_ |= mc146818::kPf;
    if (second > lastSecond_) {
        flags_ |= mc146818::kUf;
        // Une seule seconde suffit ; un long silence est borné à un jour, période
        // maximale d'une alarme (heures, minutes et secondes, p. 6).
        for (int64_t s = second; s > lastSecond_ && s > second - 86400; --s) {
            const int64_t tod = ((s % 86400) + 86400) % 86400;
            if (mc146818::alarmMatches(bytes_[1], encode(int(tod % 60)))
                && mc146818::alarmMatches(bytes_[3], encode(int(tod / 60 % 60)))
                && mc146818::alarmMatches(bytes_[5], mc146818::encodeHour(bytes_[11], int(tod / 3600)))) {
                flags_ |= mc146818::kAf;
                break;
            }
        }
    }
    lastSecond_ = second;
    lastTick_ = tick;
}

uint8_t FalconNvram::read(Rtc* clock) {
    catchUp(clock);
    // [B] Dallas DS12887, figure 3 : UIP monte huit périodes de quartz
    // (244 µs) avant le transfert du calendrier. Transfert modélisé atomique.
    if (index_ == 10 && clock && running() && clock->subsecondTicks() >= 32768 - 8)
        return bytes_[10] | 0x80;
    if (index_ == 12) {
        // [B] DS12887 p. 9-10 : IRQF = PF·PIE + AF·AIE + UF·UIE ; lire C efface tout.
        const uint8_t v = uint8_t(flags_ | ((flags_ & bytes_[11] & 0x70) ? mc146818::kIrqf : 0));
        flags_ = 0;
        return v;
    }
    if (index_ >= 10 || index_ == 1 || index_ == 3 || index_ == 5)
        return bytes_[index_];
    const auto date = userCopy(clock);
    switch (index_) {
    case 0: return encode(date.sec);
    case 2: return encode(date.min);
    case 4: return mc146818::encodeHour(bytes_[11], date.hour);
    case 6: return encode(date.wday + 1);
    case 7: return encode(date.day);
    case 8: return encode(date.month);
    case 9: return encode((date.year + 12) % 100); // [C] TOS 4.04 $E02052, époque 1968
    default: return 0;
    }
}

void FalconNvram::write(uint8_t value, Rtc* clock) {
    catchUp(clock);
    if (index_ == 12 || index_ == 13) return;  // statuts en lecture seule
    if (index_ == 10 || index_ == 11) {
        const bool wasDivider = dividerRunning();
        const bool wasSet = (bytes_[11] & mc146818::kSet) != 0;
        const auto inside = internal(clock);
        if (index_ == 10) {
            if ((bytes_[10] ^ value) & 0x70) synced_ = false;   // diviseur arrêté ou relancé
            bytes_[10] = value & 0x7F;                           // UIP appartient au circuit
        } else {
            bytes_[11] = (value & 0x80) ? value & 0xEF : value;  // SET efface UIE (p. 9)
        }
        const bool divider = dividerRunning();
        const bool set = (bytes_[11] & mc146818::kSet) != 0;
        // Chaîne de décompte arrêtée (DV ≠ 010) : la copie interne se fige.
        if (wasDivider && !divider) stopped_ = inside;
        // [B] DS12887 p. 8 (DV) : « The next update will occur at 500 ms after a pattern of 010
        // is written to DV0, DV1, and DV2. » Repartie de la date figée, une demi-seconde déjà
        // écoulée.
        if (!wasDivider && divider && clock) {
            clock->setDateTime(stopped_);
            clock->restartSecond(clock->secondCycles() / 2);
            synced_ = false;
        }
        // [B] DS12887 p. 7 (UPDATE CYCLE) : sous SET, la copie utilisateur est figée, mais
        // « the time countdown chain continues to update the internal copy of the buffer ».
        // p. 5 et p. 8 (SET) : SET sert à initialiser l'heure sans mise à jour au milieu.
        // Au retour de SET à 0 : une heure écrite sous SET passe dans la copie interne (en
        // gardant la phase) ; sans écriture, l'heure n'a rien perdu. [F] Prise en compte
        // octet par octet ou en bloc, et instant du transfert (au retour de SET ou à la
        // mise à jour suivante) : la fiche ne le dit pas ; tranché par une lecture sur un
        // DS1287 (écrire les secondes seules sous SET, attendre, relâcher, relire).
        if (!wasSet && set) { held_ = inside; userWritten_ = false; }
        if (wasSet && !set) {
            if (userWritten_) setInternal(clock, held_);
            userWritten_ = false;
        }
        return;
    }
    if (index_ >= 14 || index_ == 1 || index_ == 3 || index_ == 5) {
        bytes_[index_] = value;
        return;
    }
    auto date = userCopy(clock);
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
    if (bytes_[11] & mc146818::kSet) {
        held_ = date;
        userWritten_ = true;
        return;
    }
    // Hors SET : l'octet écrit va droit dans le décompte, sans en toucher la phase.
    setInternal(clock, date);
}

void FalconNvram::serialize(StateArchive& ar) {
    ar.raw(bytes_.data(), bytes_.size());
    ar(index_); ar(held_); ar(stopped_); ar(userWritten_);
    ar(flags_); ar(synced_); ar(lastSecond_); ar(lastTick_); ar(fallBackYear_);
    ar.check(index_ < 64 && !(flags_ & 0x8F) && !(bytes_[10] & 0x80), "FalconNvram: registres invalides");
    // Seconde linéaire du calendrier (années à quatre chiffres) et son tic : un repère forgé
    // vers INT64_MIN faisait déborder daysFromCivil(...) × 86 400 dans daylightSaving.
    constexpr int64_t kSecondsMax = int64_t(1) << 40;
    ar.check(lastSecond_ >= -kSecondsMax && lastSecond_ <= kSecondsMax
                 && lastTick_ >= -(kSecondsMax << 16) && lastTick_ <= (kSecondsMax << 16),
             "FalconNvram: clock reference out of range");
}
