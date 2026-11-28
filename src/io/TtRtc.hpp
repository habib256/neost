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
    void serialize(StateArchive& ar);

    std::string batteryImage() const;
    bool loadBatteryImage(std::string_view image);

private:
    bool dividerRunning() const { return (controlA_ & 0x70) == 0x20; }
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
    // [F] États de départ de la RAM vierge, checksum Atari nul ; les valeurs
    // d'un TT avec pile neuve demandent un relevé après initialisation TOS.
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
    bool fallBackDone_ = false;
};
