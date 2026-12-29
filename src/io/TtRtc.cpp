#include "io/TtRtc.hpp"
#include "core/Scheduler.hpp"
#include "io/Mc146818.hpp"
#include "io/Mfp.hpp"
#include <algorithm>
#include <charconv>

namespace {
constexpr uint64_t kCrystal = 32768;
constexpr uint8_t kPeriodic = 0x40;
constexpr uint8_t kAlarm = 0x20;
constexpr uint8_t kUpdate = 0x10;
}

void TtRtc::connect(Rtc& calendar, Scheduler& scheduler, Mfp& mfp) {
    calendar_ = &calendar;
    sched_ = &scheduler;
    mfp_ = &mfp;
}

void TtRtc::powerOn() {
    // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 4 : /RST (br. 18)
    // sur le RC d'alimentation (R405/C405/CR403), séparé du reset système /XRES ; X1 (br. 2)
    // attaqué par l'oscillateur Y400 de 32,768 kHz (U402A/B 14069), X2 libre, CKFS au VCC.
    index_ = 0;
    // [B] MC146818A, « Reset » : efface PIE, AIE, UIE, SQWE et le
    // registre C. Le diviseur, le calendrier et les octets sur pile continuent.
    controlB_ &= 0x87;
    flags_ = 0;
    updateIrq();
    schedule(now());
}

void TtRtc::disconnect() {
    if (sched_) sched_->cancel(Scheduler::TT_RTC);
}

int64_t TtRtc::now() const { return sched_ ? sched_->liveNow() : 0; }

uint64_t TtRtc::ticksAt(int64_t cycle) const {
    const uint64_t lead = halfSecondLead_ ? secondTicks() / 2 : 0;
    if (cycle <= origin_) return lead;
    const uint64_t elapsed = uint64_t(cycle) - uint64_t(origin_);
    const uint64_t hz = neost::pacing::cpuHzInt();
    return lead + (elapsed / hz) * kCrystal + (elapsed % hz) * kCrystal / hz;
}

int64_t TtRtc::cycleAt(uint64_t ticks) const {
    if (halfSecondLead_) ticks -= secondTicks() / 2;
    const uint64_t hz = neost::pacing::cpuHzInt();
    return origin_ + int64_t((ticks / kCrystal) * hz
                          + ((ticks % kCrystal) * hz + kCrystal - 1) / kCrystal);
}

// [B] Motorola MC146818A (ab2a1a92…), p. 13, table 4. Sur les 22 étages,
// DV=000/001/010 en court-circuitent 0/2/7. X1 reste à 32 768 Hz sur le TT.
// [F] Mesurer sur TT les périodes déduites hors fréquence nominale en
// chronométrant deux UF successifs (128 s, 32 s). DV=3..5 réservés au test.
unsigned TtRtc::secondTicks() const {
    return divider() == 0 ? 1u << 22 : divider() == 1 ? 1u << 20 : 1u << 15;
}

// [B] Table 6 p. 15 : 248 µs aux deux bases MHz, 1 984 µs à 32 kHz.
// Conversion au tic le plus proche à la fréquence nominale de chaque base.
// [F] Mesurer sur TT la largeur de UIP moins son préavis pour vérifier
// l'arrondi et le maintien du nombre de tics hors fréquence nominale.
unsigned TtRtc::updateTicks() const {
    return divider() == 0 ? 1040 : divider() == 1 ? 260 : 65;
}

// [B] Table 5 p. 13 : les deux premières prises ne rebouclent vers
// 256 et 128 Hz que pour DV=010. RS=0 coupe PF sans arrêter le calendrier.
unsigned TtRtc::periodicTicks() const {
    const unsigned rate = controlA_ & 15;
    if (!dividerRunning() || !rate) return 0;
    if (divider() == 2) return mc146818::periodicTicks(controlA_);
    return secondTicks() >> (16 - rate);
}

void TtRtc::schedule(int64_t after) {
    if (!sched_) return;
    const uint64_t tick = ticksAt(after);
    uint64_t next = UINT64_MAX;
    if (updateEnabled()) {
        const unsigned second = secondTicks();
        uint64_t start = tick - tick % second;
        if (!start || start == cancelledStart_ || tick - start >= updateTicks())
            start += second;
        next = start + updateTicks();
    }
    const unsigned period = periodicTicks();
    if (period && !(flags_ & kPeriodic))
        next = std::min(next, (tick / period + 1) * period);
    if (next == UINT64_MAX) sched_->cancel(Scheduler::TT_RTC);
    else sched_->schedule(Scheduler::TT_RTC, cycleAt(next));
}

void TtRtc::updateIrq() {
    if (mfp_) mfp_->setTtGpipLine(6, !(flags_ & controlB_ & 0x70));
}

void TtRtc::onEvent() {
    // L'échéance et non le cycle de dispatch fixe les fronts du diviseur.
    const int64_t due = sched_->firingDue();
    const uint64_t tick = ticksAt(due);
    if (const auto period = periodicTicks(); period && tick % period == 0)
        flags_ |= kPeriodic;
    if (updateEnabled() && tick >= secondTicks() && tick % secondTicks() == updateTicks()
        && tick - updateTicks() != cancelledStart_) {
        advanceCalendar();
        flags_ |= kUpdate;
        const auto date = calendar_->getDateTime();
        bool match = true;
        for (unsigned i = 0; i < alarms_.size(); ++i)
            match &= mc146818::alarmMatches(alarms_[i], calendarByte(uint8_t(i * 2), date));
        if (match) flags_ |= kAlarm;
    }
    updateIrq();
    schedule(due);
}

void TtRtc::advanceCalendar() {
    const auto date = calendar_->getDateTime();
    // [B] MC146818A, « Register B » (DSE) : dernier dimanche d'avril
    // et d'octobre. Un verrou empêche de reculer deux fois la même nuit.
    if (date.hour != 1) fallBackDone_ = false;
    if ((controlB_ & 1) && date.wday == 0 && date.hour == 1 && date.min == 59 && date.sec == 59) {
        if (date.month == 4 && date.day >= 24) {
            calendar_->advanceSeconds(3601);
            return;
        }
        if (date.month == 10 && date.day >= 25 && !fallBackDone_) {
            auto earlier = date;
            earlier.min = earlier.sec = 0;
            calendar_->setDateTime(earlier);
            fallBackDone_ = true;
            return;
        }
    }
    calendar_->advanceSeconds(1);
}

bool TtRtc::updating(uint64_t tick) const {
    const uint64_t phase = tick % secondTicks();
    return updateEnabled() && phase < updateTicks() && tick - phase != cancelledStart_
        && tick >= secondTicks();
}

uint8_t TtRtc::encode(int number) const {
    return mc146818::encode(controlB_, number);
}

int TtRtc::decode(uint8_t value) const {
    if (controlB_ & 4) return value;
    if ((value & 15) > 9 || (value >> 4) > 9) return 256;
    return 10 * (value >> 4) + (value & 15);
}

uint8_t TtRtc::calendarByte(uint8_t index, const Rtc::DateTime& date) const {
    switch (index) {
    case 0: return encode(date.sec);
    case 2: return encode(date.min);
    case 4: return mc146818::encodeHour(controlB_, date.hour);
    case 6: return encode(date.wday + 1);
    case 7: return encode(date.day);
    case 8: return encode(date.month);
    // [C] TOS 3.06 UK et DE, $E01F94–$E01FA2 et $E0203E–$E0204C :
    // année GEMDOS (depuis 1980) + 12 dans le registre 9.
    case 9: return encode((date.year + 12) % 100);
    default: return 0;
    }
}

uint8_t TtRtc::read() {
    if (index_ >= 14) return ram_[index_ - 14];
    // [B] Motorola p. 14 : les dix octets sont déconnectés pendant le
    // transfert. La valeur lue est indéfinie, $FF est une convention.
    if (index_ < 10 && updating(ticksAt(now()))) return 0xFF;
    switch (index_) {
    case 1: case 3: case 5: return alarms_[index_ / 2];
    case 10: {
        // [B] MC146818A, « Update Cycle », fig. 15 : UIP monte 244 µs
        // avant et reste haut jusqu'à la fin du transfert du calendrier.
        const uint64_t tick = ticksAt(now());
        const unsigned second = secondTicks();
        const bool uip = updating(tick) ||
            (updateEnabled() && tick % second >= second - second / 4096);
        return uint8_t(controlA_ | (uip ? 0x80 : 0));
    }
    case 11: return controlB_;
    case 12: {
        // [B] MC146818A, « Register C » : lecture efface tous les drapeaux.
        const uint8_t value = uint8_t(flags_ | ((flags_ & controlB_) ? 0x80 : 0));
        flags_ = 0;
        updateIrq();
        schedule(now());
        return value;
    }
    // [B] C301762-001 f. 4 : PS (22) sur R404/C404 côté VBAT, distinct
    // de /RST. Motorola p. 10 et 16 : seul PS bas efface VRT, lecture
    // de D pour le réarmer. On modélise une pile valide, sans coupure.
    // [C] TOS 3.06 UK et DE, $E01F26–$E01F32, teste ce bit avant
    // d’attendre la chute de UIP à $E01F3E–$E01F4A.
    case 13: return 0x80;
    default: return calendar_ ? calendarByte(index_, calendar_->getDateTime()) : 0;
    }
}

void TtRtc::writeCalendar(uint8_t value) {
    if (!calendar_) return;
    auto date = calendar_->getDateTime();
    const int n = decode(value);
    switch (index_) {
    case 0: if (n < 60) date.sec = n; break;
    case 2: if (n < 60) date.min = n; break;
    case 4:
        if (controlB_ & 2) {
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
    calendar_->setDateTime(date);
}

void TtRtc::write(uint8_t value) {
    if (index_ >= 14) {
        ram_[index_ - 14] = value;
        return;
    }
    if (index_ < 10 && updating(ticksAt(now()))) return;
    switch (index_) {
    case 1: case 3: case 5: alarms_[index_ / 2] = value; break;
    case 10:
        if ((controlA_ ^ value) & 0x70) {
            origin_ = now();
            cancelledStart_ = 0;
            // [B] MC146818A, « Divider Control » : le premier transfert
            // commence une demi-seconde après libération du reset diviseur.
            halfSecondLead_ = (controlA_ & 0x60) == 0x60 && (value & 0x70) <= 0x20;
        }
        controlA_ = value & 0x7F;
        schedule(now());
        break;
    case 11:
        // [B] MC146818A p. 14–15 : SET annule le transfert en cours et
        // efface UIE et UIP. Sa libération ne ressuscite pas le transfert.
        if ((controlB_ & 0x80) && !(value & 0x80)) {
            const uint64_t tick = ticksAt(now());
            if (tick % secondTicks() < updateTicks())
                cancelledStart_ = tick - tick % secondTicks();
        }
        controlB_ = (value & 0x80) ? value & 0xEF : value;
        updateIrq();
        schedule(now());
        break;
    case 12: case 13: break;
    default: writeCalendar(value); break;
    }
}

void TtRtc::serialize(StateArchive& ar, bool hasAbort) {
    ar.raw(ram_.data(), ram_.size());
    ar.raw(alarms_.data(), alarms_.size());
    ar(halfSecondLead_); ar(fallBackDone_);
    ar(index_); ar(controlA_); ar(controlB_); ar(flags_); ar(origin_);
    if (hasAbort) ar(cancelledStart_);
    else if (ar.loading()) cancelledStart_ = 0;
    ar.check(index_ < 64 && !(controlA_ & 0x80) && !(flags_ & 0x8F), "TtRtc: registres invalides");
    ar.check(origin_ >= 0 && origin_ <= now(), "TtRtc: origine du diviseur invalide");
    ar.check(cancelledStart_ <= ticksAt(now()) && cancelledStart_ % secondTicks() == 0,
             "TtRtc: transfert annulé invalide");
    if (ar.loading() && !hasAbort && dividerRunning()) {
        // Avant v108, aucun événement en DV=000/001 et UF dès le tic 64
        // en DV=010. Ne pas compter deux fois une seconde déjà passée.
        const uint64_t tick = ticksAt(now());
        if (divider() == 2 && tick % secondTicks() == 64)
            cancelledStart_ = tick - 64;
        schedule(now());
    }
}

std::string TtRtc::batteryImage() const {
    constexpr char digits[] = "0123456789abcdef";
    std::string image;
    image.reserve(2 * ram_.size());
    for (uint8_t value : ram_) {
        image.push_back(digits[value >> 4]);
        image.push_back(digits[value & 15]);
    }
    return image;
}

bool TtRtc::loadBatteryImage(std::string_view image) {
    if (image.size() != 2 * ram_.size()) return false;
    auto next = ram_;
    for (auto& value : next) {
        const char* end = image.data() + 2;
        const auto result = std::from_chars(image.data(), end, value, 16);
        if (result.ec != std::errc{} || result.ptr != end) return false;
        image.remove_prefix(2);
    }
    ram_ = next;
    return true;
}
