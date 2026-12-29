// MC146818A du TT. Les dates sont exprimées en tics de X1, même si le
// logiciel sélectionne un diviseur prévu pour un autre quartz.
#include "core/Scheduler.hpp"
#include "io/Mfp.hpp"
#include "io/TtRtc.hpp"
#include <cstdio>
#include <vector>

namespace {
struct BancRtc {
    Scheduler sched;
    Mfp mfp;
    Rtc date;
    TtRtc rtc;

    BancRtc() {
        date.setDateTime({10, 0, 0, 0, 1, 1, 44});
        rtc.connect(date, sched, mfp);
        sched.setCallback(Scheduler::TT_RTC, [this] { rtc.onEvent(); });
        rtc.powerOn();
    }
    void write(uint8_t reg, uint8_t value) { rtc.select(reg); rtc.write(value); }
    uint8_t read(uint8_t reg) { rtc.select(reg); return rtc.read(); }
    void at(int64_t tick, int delta = 0) {
        sched.syncTo((tick * neost::pacing::cpuHzInt() + 32767) / 32768 + delta);
    }
};
}

int testTtRtc() {
    int failures = 0;
    auto check = [&](const char* label, int got, int expected, int regA = 0x20) {
        if (got != expected) {
            ++failures;
            std::printf("  FAIL TT RTC A=%02x %s: %02x expected %02x\n", regA, label, got, expected);
        }
    };
    // [B] Motorola MC146818A p. 13, tables 4 et 5. Fréquences de la
    // colonne MHz à leur base nominale, avant application du quartz TT.
    constexpr int hz[] = {0,32768,16384,8192,4096,2048,1024,512,256,128,64,32,16,8,4,2};
    constexpr int base[] = {4194304,1048576,32768};
    constexpr int transfer[] = {1040,260,65};
    constexpr int lead[] = {1024,256,8};
    for (int dv = 0; dv <= 2; ++dv) {
        for (int rs = 0; rs < 16; ++rs) {
            BancRtc b;
            const int a = dv * 16 + rs;
            b.write(10, a);
            b.write(11, 0x96); // SET, UIE demandé, PIE masqué
            check("SET clears UIE", b.read(11), 0x86, a);
            if (!rs) {
                b.at(2 * base[dv]);
                check("no source", b.read(12), 0, a);
                continue;
            }
            const int rate = dv == 2 && rs <= 2 ? hz[rs + 7] : hz[rs];
            const int period = base[dv] / rate;
            b.at(period, -1);
            check("before PF", b.read(12), 0, a);
            b.at(period);
            check("masked PF", b.read(12), 0x40, a);
            b.at(2 * period);
            b.write(11, 0xC6);
            check("pending PF enables IRQ", b.read(12), 0xC0, a);
            check("C clears flags", b.read(12), 0, a);
            check("SET freezes seconds", b.read(0), 10, a);
        }
        for (int reset : {0x60, 0x70}) {
            BancRtc b;
            const int a = dv * 16;
            b.write(10, reset | 3);
            b.at(32768);
            check("divider reset", b.read(12), 0, reset);
            b.write(10, a | 0x80);
            b.write(11, 0x16);
            const int start = 32768 + base[dv] / 2;
            b.at(start - lead[dv], -1);
            check("UIP read only", b.read(10), a, a);
            b.at(start - lead[dv]);
            check("UIP advance", b.read(10), a | 128, a);
            b.at(start, -1);
            check("seconds still available", b.read(0), 10, a);
            b.at(start);
            b.write(0, 51);
            b.write(1, 11);
            b.write(14, 0x55);
            b.at(start + transfer[dv], -1);
            check("UIP during transfer", b.read(10), a | 128, a);
            check("RAM available", b.read(14), 0x55, a);
            check("before UF", b.read(12), 0, a);
            b.at(start + transfer[dv]);
            check("UF and IRQ", b.read(12), 0x90, a);
            check("seconds", b.read(0), 11, a);
            check("alarm protected", b.read(1), 0, a);
            check("UIP cleared", b.read(10), a, a);
            b.at(start + transfer[dv] + base[dv]);
            check("full period", b.read(0), 12, a);
        }
        BancRtc b;
        b.write(10, dv * 16);
        b.at(base[dv] + 1);
        b.write(11, 0x86);
        b.write(0, 30);
        b.write(11, 6);
        check("aborted UIP", b.read(10), dv * 16, dv * 16);
        std::vector<uint8_t> bytes;
        auto out = StateArchive::saver(bytes);
        b.rtc.serialize(out);
        b.write(10, 0x70);
        auto in = StateArchive::loader(bytes.data(), bytes.size());
        b.rtc.serialize(in);
        check("restore", in.ok() && out.ok(), 1);
        b.write(11, 6); // reprogrammer l'échéance depuis le seul état RTC
        b.at(base[dv] + transfer[dv]);
        check("aborted UF", b.read(12), 0);
        check("aborted seconds", b.read(0), 30);
        b.at(2 * base[dv] + transfer[dv]);
        check("next update", b.read(0), 31);
    }
    // Un état v107 pris au tic 64 a déjà compté la seconde en DV=010.
    // Les deux autres sélections n'avaient aucune échéance à restaurer.
    for (int dv = 0; dv <= 2; ++dv) {
        BancRtc old;
        old.write(10, dv * 16);
        old.at(32768 + 64);
        std::vector<uint8_t> bytes;
        auto out = StateArchive::saver(bytes);
        old.rtc.serialize(out, false);
        old.rtc.disconnect();
        auto in = StateArchive::loader(bytes.data(), bytes.size());
        old.rtc.serialize(in, false);
        check("v107 load", in.ok() && out.ok(), 1);
        old.at(32768 + 65);
        check("v107 no duplicate", old.read(0), 10);
        old.at((dv == 2 ? 65536 : base[dv]) + transfer[dv]);
        check("v107 next update", old.read(0), 11);
    }
    {
        BancRtc r;
        // [C] TOS 3.06 UK et DE, NVMaccess(2) à $E020E2.
        for (int reg = 14; reg <= 63; ++reg)
            check("NVMaccess(2)", r.read(reg), reg == 62 ? 0xFF : 0);
        r.write(9, 12);
        check("GEMDOS 1980", r.date.getDateTime().year, 0);
        r.write(9, 99);
        check("GEMDOS 2067", r.date.getDateTime().year, 87);
        r.write(10, 0x23);
        r.write(11, 0xFF);
        r.write(63, 0xA5);
        r.at(6);
        r.rtc.powerOn();
        check("reset B", r.read(11), 0x87);
        check("reset C", r.read(12), 0);
        check("battery", r.read(63), 0xA5);
        r.write(13, 0);
        check("VRT read only", r.read(13), 0x80);
        r.at(8);
        check("divider phase survives reset", r.read(12), 0x40);
    }
    // [B] p. 14–15. Alarmes sur l'heure résultante, DSE Motorola.
    BancRtc b;
    b.write(1, 0xC0);
    b.write(3, 0xFF);
    b.write(5, 3);
    b.write(11, 0x27);
    b.date.setDateTime({59,59,1,0,17,4,42});
    b.at(32768 + 65);
    check("previous Sunday", b.read(4), 2);
    check("hour mismatch", b.read(12), 0x10);
    b.date.setDateTime({59,59,1,0,24,4,42});
    b.at(2 * 32768 + 65);
    check("last Sunday in April", b.read(4), 3);
    check("alarm after jump", b.read(12), 0xB0);
    b.date.setDateTime({59,59,1,0,30,10,42});
    b.at(3 * 32768 + 65);
    check("last Sunday in October", b.read(4), 1);
    // Une source ne tire qu'une fois par appel de Scheduler::runTo.
    for (int n = 4; n <= 3603; ++n) b.at(n * 32768LL + 65);
    check("no second fallback", b.read(4), 2);
    return failures;
}
