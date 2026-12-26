// Horloges de la voie B du SCC du TT : /RTxCB = TCCLK (sortie du Timer C du MFP-TT),
// /TRxCB = BCLK (2,4576 MHz).
// [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 », 7 mai 1990), SHA-256
//     e9c28f0e…, f. 9 : RTxCB (br. 32) = TCCLK, TRxCB (br. 30) = BCLK ; f. 6 : TCCLK = TCO du
//     MFP-TT, BCLK = son quartz Y600.
// [C] Pilote Linux/m68k drivers/char/atari_SCC.c (linux-2.2.26, SHA-256 e2efcbc2…),
//     l. 183-206 et 1013-1021 : Timer C en /4, donnée 1 (TCO à 307 200 Hz) ; 19200 bauds =
//     RTxC ×16 direct, 2400 = BRG de constante 2 sur RTxC, 38400 = TRxC ×64.
#include "io/Scc.hpp"
#include <cstdio>
#include <vector>

int testTtSccClock() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-scc-clock] FAIL %s\n", name); }
    };
    struct Rig {
        Scheduler sched; Scc s; int timerDiv; int brgEvents = 0; std::vector<uint8_t> out;
        explicit Rig(int div) : timerDiv(div) {
            s.setScheduler(&sched);
            s.setTtClock([this] { return timerDiv; });
            s.setSerialSink([this](int, uint8_t b) { out.push_back(b); });
            for (int c = 0; c < 2; ++c) {
                sched.setCallback(c ? Scheduler::SCC_TX_B : Scheduler::SCC_TX_A, [this, c] { s.onSerialEvent(c, true); });
                sched.setCallback(c ? Scheduler::SCC_RX_B : Scheduler::SCC_RX_A, [this, c] { s.onSerialEvent(c, false); });
                sched.setCallback(c ? Scheduler::SCC_BRG_B : Scheduler::SCC_BRG_A,
                                  [this, c] { ++brgEvents; s.onBrgEvent(c); });
            }
        }
        void wr(int c, int r, int v) { s.write8(0x81 + 4 * c, uint8_t(r)); s.write8(0x81 + 4 * c, uint8_t(v)); }
        void tx(int c, uint8_t b) { s.write8(0x83 + 4 * c, b); }
    };
    const int64_t hz = neost::pacing::cpuHzInt();
    // Timer C /4, donnée 1 : TCO bascule tous les 4 coups de BCLK, période de 8.
    {
        Rig r(8);
        r.wr(1, 4, 0x44); r.wr(1, 11, 0x00); r.wr(1, 3, 0xC1);   // ×16, RxC = TxC = /RTxC
        check(r.s.asyncBaud(1) == 19200, "RTxCB x16 on TCCLK (Timer C /4, 1) = 19200 baud");
        r.wr(0, 4, 0x44); r.wr(0, 11, 0x00); r.wr(0, 3, 0xC1);
        check(r.s.asyncBaud(0) == 229500, "RTxCA stays on the 3.672 MHz oscillator");
        // BRG sur /RTxC, constante 2 : 307 200 / (2 × 4) / 16 = 2400 bauds.
        r.wr(1, 12, 2); r.wr(1, 13, 0); r.wr(1, 11, 0x50); r.wr(1, 14, 0x01);
        check(r.s.asyncBaud(1) == 2400, "BRG fed by TCCLK = 2400 baud");
        // Période du BRG : (TC + 2) coups de TCCLK de 8 coups de BCLK, plus deux coups au départ
        // ([B] UM0109 p.172).
        const int64_t first = (hz * 6 * 8 + 2457599) / 2457600;
        r.sched.runTo(first - 1);
        check(r.brgEvents == 0, "TCCLK BRG zero count not early");
        r.sched.runTo(first);
        check(r.brgEvents == 1, "TCCLK BRG zero count after start delay + (TC+2) Timer C periods");
        // Un état sauvé avec ce diviseur se relit.
        std::vector<uint8_t> state;
        auto save = StateArchive::saver(state); r.s.serialize(save);
        Rig other(8);
        auto load = StateArchive::loader(state.data(), state.size()); other.s.serialize(load);
        check(load.ok(), "TCCLK BRG state reloads");
        {
            // Chasse du 2026-12-08 : TCCLK le plus lent (Timer C /200, donnée 0 : diviseur
            // 102 400) et constante $FFFF. La période du BRG dépasse une seconde : la garde
            // de serialize refusait cet état, donc toute sauvegarde. Le caractère (×64,
            // 11 bits) dure environ 3,1e13 cycles ; le produit débordait 2^63 et l'émettait
            // vers 8,2e11. Les deux cas échouent sans leur correctif.
            Rig slow(102400);
            slow.wr(1, 4, 0xCC); slow.wr(1, 11, 0x50); slow.wr(1, 12, 0xFF); slow.wr(1, 13, 0xFF);
            slow.wr(1, 5, 0x68); slow.wr(1, 14, 0x01);
            std::vector<uint8_t> blob;
            auto saver = StateArchive::saver(blob); slow.s.serialize(saver);
            check(saver.ok(), "slowest TCCLK BRG state saves");
            Rig back(102400);
            auto loader = StateArchive::loader(blob.data(), blob.size()); back.s.serialize(loader);
            check(loader.ok(), "slowest TCCLK BRG state reloads");
            slow.tx(1, 0x55);
            slow.sched.runTo(int64_t(2) * 1000 * 1000 * 1000 * 1000);
            check(slow.out.empty(), "slowest TCCLK character not sent 38 times too early");
        }
        // Timer C arrêté : plus d'horloge sur /RTxCB, le BRG ne compte plus.
        r.timerDiv = 0; r.s.updateTtClock();
        check(r.s.asyncBaud(1) == 0, "stopped Timer C leaves RTxCB without a clock");
        const int events = r.brgEvents;
        r.sched.runTo(r.sched.now() + hz / 100);
        check(r.brgEvents == events, "stopped Timer C stops the BRG fed by RTxCB");
        // Timer C relancé : le BRG repart sur la nouvelle période.
        r.timerDiv = 16; r.s.updateTtClock();
        check(r.s.asyncBaud(1) == 1200, "Timer C /4, 2 halves the BRG rate");
    }
    // /TRxCB = BCLK : émission ×64 à 38 400 bauds, Timer C arrêté ou non.
    for (int div : {0, 8}) {
        Rig r(div);
        r.wr(1, 4, 0xC4); r.wr(1, 11, 0x08); r.wr(1, 5, 0x68);   // ×64, TxC = /TRxC
        r.tx(1, 0x55);
        const int64_t due = (hz * 64 * 20 + 2 * 2457600 - 1) / (2 * 2457600);
        r.sched.runTo(due - 1);
        check(r.out.empty(), "TRxCB character not early");
        r.sched.runTo(due);
        check(r.out.size() == 1, div ? "TRxCB = BCLK, independent of Timer C"
                                     : "TRxCB = BCLK while Timer C is stopped");
    }
    // /TRxCA : LCLK, aucune horloge externe sur le TT → pas d'émission.
    {
        Rig r(8);
        r.wr(0, 4, 0x04); r.wr(0, 11, 0x08); r.wr(0, 5, 0x68);
        r.tx(0, 0x55);
        r.sched.runTo(hz / 10);
        check(r.out.empty(), "TRxCA without LAN clock does not shift");
    }
    std::fprintf(stderr, "[tt-scc-clock] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
