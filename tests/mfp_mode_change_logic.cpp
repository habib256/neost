// Quitter le mode délai sans arrêter le timer garde le compteur vivant.
// [B] MC68901 (Motorola, janv. 1984, MC68901_Jan84.pdf, sha256 5441a092) § 5.1.1 p. 5-1 et
//     § 5.2.1 p. 5-5 : seuls l'expiration et, timer arrêté, l'écriture de TxDR rechargent le
//     compteur principal ; un changement de mode ne le fait pas.
// [D] Hatari mfp.c @ f0736b24 (MFP_TimerACtrl_WriteByte) ne fige le compteur qu'à l'arrêt : écart voulu.
#include "core/Scheduler.hpp"
#include "io/Mfp.hpp"
#include <cstdio>

int testMfpModeChange() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[mfp-mode-change] FAIL %s\n", name); }
    };
    struct Rig {
        Scheduler sched; Mfp mfp; int timer;
        uint32_t data() const { return 0x1F + 2 * timer; }
        uint32_t ctrl() const { return 0x19 + 2 * timer; }
        explicit Rig(int t) : timer(t) {
            mfp.setScheduler(&sched);
            sched.setCallback(Scheduler::TIMER_A, [this] { mfp.onTimerExpire(0); });
            sched.setCallback(Scheduler::TIMER_B_DELAY, [this] { mfp.onTimerExpire(1); });
            mfp.write8(0x03, 0x18);                 // TAI/TBI actives hautes
            mfp.write8(data(), 200); mfp.write8(ctrl(), 0x01);   // délai /4, 200 comptes
        }
        void advance(int64_t n) { sched.runTo(sched.now() + n); }
        int read() { return mfp.read8(data()); }
        void line(bool on) { if (timer == 0) mfp.timerA_setLineInput(on); else mfp.setTbiLine(on, sched.liveNow()); }
    };
    for (int t : {0, 1}) {
        {   // délai → comptage d'événements
            Rig r(t); r.advance(530);               // 40 comptes sur 200
            const int live = r.read();
            check(live > 150 && live < 170, "delay runs");
            r.mfp.write8(r.ctrl(), 0x08);
            check(r.read() == live, "delay to event count keeps the live counter");
            r.advance(5000);
            check(r.read() == live, "event count ignores the clock");
            if (t == 0) { r.line(true); } else r.mfp.hblankAt(r.sched.liveNow());
            check(r.read() == live - 1, "event count goes on from the live counter");
        }
        {   // délai → pulse, entrée active : le décompte continue
            Rig r(t); r.mfp.write8(r.ctrl(), 0x00); r.mfp.write8(r.data(), 200);
            r.mfp.write8(r.ctrl(), 0x09);           // pulse /4, entrée inactive
            r.line(true); r.advance(530);
            const int live = r.read();
            check(live > 150 && live < 170, "active pulse mode runs");
            r.mfp.write8(r.ctrl(), 0x01);           // pulse → délai
            check(r.read() == live, "active pulse to delay keeps the live counter");
            r.advance(530);
            const int next = r.read();
            check(next < live && next > live - 50, "delay goes on from the live counter");
            r.mfp.write8(r.ctrl(), 0x09);           // délai → pulse, entrée toujours active
            check(r.read() == next, "delay to active pulse keeps the live counter");
            r.advance(530);
            check(r.read() < next, "pulse goes on from the live counter");
        }
        {   // délai → pulse, entrée inactive (déjà figé avant ce correctif)
            Rig r(t); r.advance(530);
            const int live = r.read();
            r.mfp.write8(r.ctrl(), 0x09);
            check(r.read() == live, "delay to inactive pulse freezes the live counter");
        }
    }
    std::fprintf(stderr, "[mfp-mode-change] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
