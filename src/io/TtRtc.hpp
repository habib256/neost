#pragma once

#include "io/Rtc.hpp"
#include <array>
#include <string>
#include <string_view>

class Scheduler;
class Mfp;

// [B] Atari TT030 Hardware Reference Manual, juin 1990, § II.7 et VI :
// MC146818A à quartz 32 768 Hz, RAM sur pile et /IRQ sur GPIP6 de MFP-2.
class TtRtc {
public:
    void connect(Rtc& calendar, Scheduler& scheduler, Mfp& mfp);
    void powerOn();
    void disconnect();
    void select(uint8_t value) { index_ = value & 0x3F; }
    uint8_t read();
    void write(uint8_t value);
    void onEvent();
    void serialize(StateArchive& ar, bool hasAbort = true);

    std::string batteryImage() const;
    bool loadBatteryImage(std::string_view image);

private:
    unsigned divider() const { return (controlA_ >> 4) & 7; }
    bool dividerRunning() const { return divider() <= 2; }
    unsigned secondTicks() const;
    unsigned updateTicks() const;
    bool updateEnabled() const { return dividerRunning() && !(controlB_ & 0x80); }
    unsigned periodicTicks() const;
    uint64_t ticksAt(int64_t cycle) const;
    int64_t cycleAt(uint64_t ticks) const;
    int64_t now() const;
    void schedule(int64_t after);
    void advanceCalendar();
    bool updating(uint64_t tick) const;
    void updateIrq();
    uint8_t encode(int number) const;
    int decode(uint8_t value) const;
    uint8_t calendarByte(uint8_t index, const Rtc::DateTime& date) const;
    void writeCalendar(uint8_t value);

    Rtc* calendar_ = nullptr;
    Scheduler* sched_ = nullptr;
    Mfp* mfp_ = nullptr;
    // [C] TOS 3.06 UK et DE, NVMaccess(2) $E020E2–$E02102 : image
    // initialisée par le logiciel, sans hypothèse sur une pile neuve.
    // Somme des registres 14–61 dans 63, complément dans 62 ($E02104–$E0215E).
    std::array<uint8_t, 50> ram_ = [] {
        std::array<uint8_t, 50> data{};
        data[48] = 0xFF;
        return data;
    }();
    std::array<uint8_t, 3> alarms_{};
    uint8_t index_ = 0;
    uint8_t controlA_ = 0x20;
    uint8_t controlB_ = 0x06;
    uint8_t flags_ = 0;
    int64_t origin_ = 0;
    bool halfSecondLead_ = false;
    uint64_t cancelledStart_ = 0;  // début du transfert annulé par SET, en tics depuis origin_
    bool fallBackDone_ = false;
};
