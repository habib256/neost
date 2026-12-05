// Modes pulse des timers A/B (TxCR 9-15) : table de vérité tirée de la fiche.
// [B] MC68901 Advance Information (Motorola, janv. 1984) § 2.1.6.2 et § 5.1.2, p. 5-2 et 5-3,
//     extern/datasheets/MC68901_Jan84.pdf (sha256 5441a092).
// [B] MK68901 (SGS-Thomson) p. 9 et 12, extern/datasheets/MK68901.pdf (sha256 8a032fa1).
#include "core/Scheduler.hpp"
#include "io/Mfp.hpp"
#include <cstdint>
#include <algorithm>
#include <cstdio>

namespace {

constexpr uint32_t kAer = 0x03, kIera = 0x07, kIerb = 0x09, kIpra = 0x0B, kIprb = 0x0D,
                   kTacr = 0x19, kTbcr = 0x1B, kTadr = 0x1F, kTbdr = 0x21;
constexpr uint8_t kTimerAIpra = 0x20, kTimerBIpra = 0x01, kI4Iprb = 0x40, kI3Iprb = 0x08;
// /4 sur 100 comptes : 400 cycles MFP, soit 1305,5 cycles CPU à 8 021 248 Hz.
constexpr int64_t kPeriod = 1306;

struct Rig {
    Scheduler sched;
    Mfp mfp;
    int expiredA = 0, expiredB = 0;
    Rig() {
        mfp.setScheduler(&sched);
        sched.setCallback(Scheduler::TIMER_A, [this] { mfp.onTimerExpire(0); ++expiredA; });
        sched.setCallback(Scheduler::TIMER_B_DELAY, [this] { mfp.onTimerExpire(1); ++expiredB; });
        mfp.write8(kIera, 0x21);       // canaux Timer A et Timer B
        mfp.write8(kIerb, 0x48);       // canaux I4 et I3
    }
    void advance(int64_t cycles) { sched.runTo(sched.now() + cycles); }
};

}  // namespace

int testMfpPulse() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[mfp-pulse] FAIL %s\n", label); }
    };

    {   // Le comptage suit l'entrée, active au niveau de son bit d'AER.
        Rig r;
        r.mfp.write8(kAer, 0x10);      // TAI actif haut
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x09);     // pulse, /4
        r.advance(kPeriod * 3);
        check(r.expiredA == 0, "TAI inactive: Timer A does not run");
        check(r.mfp.read8(kTadr) == 100, "TAI inactive: counter stays at its value");
        r.mfp.timerA_setLineInput(true);
        r.advance(kPeriod / 2);
        const int mid = r.mfp.read8(kTadr);
        check(mid < 100 && mid > 0, "TAI active: counter runs");
        r.mfp.timerA_setLineInput(false);
        const int frozen = r.mfp.read8(kTadr);
        r.advance(kPeriod * 3);
        check(r.mfp.read8(kTadr) == frozen, "TAI inactive again: counter is frozen");
        check(r.expiredA == 0, "frozen timer does not expire");
        r.mfp.timerA_setLineInput(true);
        r.advance(kPeriod);
        check(r.expiredA == 1, "resumed timer reaches its time out");
        check(r.mfp.read8(kIpra) & kTimerAIpra, "time out still raises the timer channel");
    }
    {   // Niveau actif bas, défini par l'AER : le timer tourne dès le mode posé.
        Rig r;
        r.mfp.write8(kAer, 0x00);
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x09);
        r.advance(kPeriod + 1);
        check(r.expiredA == 1, "edge bit 0: timer runs while TAI is low");
        r.mfp.write8(kAer, 0x10);
        const int frozen = r.mfp.read8(kTadr);
        r.advance(kPeriod * 2);
        check(r.expiredA == 1 && r.mfp.read8(kTadr) == frozen, "writing AER stops the timer");
    }
    {   // L'IRQ de I4 répond à TAI, sur la transition OPPOSÉE à l'AER.
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x09);
        r.mfp.write8(kIprb, 0x00);
        r.mfp.timerA_setLineInput(true);
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "edge bit 1: no I4 interrupt on the rising TAI");
        r.mfp.timerA_setLineInput(false);
        check(r.mfp.read8(kIprb) & kI4Iprb, "edge bit 1: I4 interrupt on the falling TAI");
        r.mfp.write8(kIprb, 0x00);
        r.mfp.setAciaLineKbd(true);
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "real I4 line has no interrupt capability");
        r.mfp.setAciaLineKbd(false);
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "real I4 line has no interrupt capability (other edge)");
        check((r.mfp.read8(0x01) & 0x10) != 0, "I4 can still be read as I/O");
    }
    {   // Sans mode pulse, TAI ne touche pas au canal de I4 (état antérieur conservé).
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kIprb, 0x00);
        r.mfp.timerA_setLineInput(true);
        r.mfp.timerA_setLineInput(false);
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "delay or stopped timer: TAI leaves I4 alone");
    }
    {   // Entrer dans le mode ou changer le bit d'AER peut lever le canal.
        Rig r;
        r.mfp.write8(kAer, 0x00);
        r.mfp.write8(kIprb, 0x00);
        r.mfp.write8(kTacr, 0x09);     // I4 repos haut, vue pulse = !TAI = haut : pas de front
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "entering pulse mode with equal input: no interrupt");
        r.mfp.timerA_setLineInput(true);   // vue passe à 0, égale à l'AER 0 : front actif
        check(r.mfp.read8(kIprb) & kI4Iprb, "edge bit 0: I4 interrupt on the rising TAI");
        r.mfp.write8(kIprb, 0x00);
        r.mfp.write8(kTacr, 0x00);     // retour à I4 : la vue remonte, sans front actif ici
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "leaving pulse mode towards an inactive level");
    }
    {   // TxDR charge le compteur hors impulsion, pas pendant.
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x09);
        r.mfp.write8(kTadr, 50);
        check(r.mfp.read8(kTadr) == 50, "write while inactive reloads the main counter");
        r.mfp.timerA_setLineInput(true);
        r.advance(kPeriod / 4);
        const int before = r.mfp.read8(kTadr);
        r.mfp.write8(kTadr, 200);
        check(r.mfp.read8(kTadr) == before, "write while active leaves the main counter");
        r.advance(kPeriod / 2 + 1);
        check(r.expiredA == 1, "time out from the previous contents");
        check(r.mfp.read8(kTadr) > 150, "new value loaded when counting through 01");
    }
    {   // Mode pulse → arrêt : le compteur figé survit. Arrêt pendant l'impulsion : figé aussi.
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x09);
        r.mfp.timerA_setLineInput(true);
        r.advance(kPeriod / 2);
        r.mfp.timerA_setLineInput(false);
        const int frozen = r.mfp.read8(kTadr);
        r.mfp.write8(kTacr, 0x00);
        check(r.mfp.read8(kTadr) == frozen, "stopping a gated timer keeps its counter");
        r.mfp.write8(kTacr, 0x09);
        r.mfp.timerA_setLineInput(true);
        r.advance(kPeriod / 8);
        const int running = r.mfp.read8(kTadr);
        r.mfp.write8(kTacr, 0x00);
        check(r.mfp.read8(kTadr) == running, "stopping a running pulse timer keeps its counter");
    }
    {   // Le Timer B suit TBI et le canal de I3.
        Rig r;
        r.mfp.write8(kAer, 0x08);
        r.mfp.write8(kTbdr, 100);
        r.mfp.write8(kTbcr, 0x09);
        r.advance(kPeriod * 2);
        check(r.expiredB == 0, "TBI inactive: Timer B does not run");
        r.mfp.setTbiLine(true, r.sched.liveNow());
        // [B] MC68901 § 5.1.1 : le comptage part au front suivant de l'horloge des timers,
        // donc jusqu'à un cycle MFP (≤ 4 cycles CPU) après l'ouverture de la porte.
        r.advance(kPeriod + 4);
        check(r.expiredB == 1, "TBI active: Timer B reaches its time out");
        check(r.mfp.read8(kIpra) & kTimerBIpra, "Timer B channel raised");
        r.mfp.write8(kIprb, 0x00);
        r.mfp.setTbiLine(false, r.sched.liveNow());
        check(r.mfp.read8(kIprb) & kI3Iprb, "I3 interrupt on the falling TBI");
        r.mfp.write8(kIprb, 0x00);
        r.mfp.setBlitterLine(false);
        r.mfp.setBlitterLine(true);
        check(!(r.mfp.read8(kIprb) & kI3Iprb), "blitter line has no interrupt capability");
    }
    {   // [B] MC68HC901 § 6.1.3 p. 6-3, MK68901 p. 13 : en event-count, I4 reste une entrée d'interruption.
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kTadr, 10);
        r.mfp.write8(kTacr, 0x08);
        r.mfp.write8(kIprb, 0x00);
        r.mfp.timerA_setLineInput(true);
        check(!(r.mfp.read8(kIprb) & kI4Iprb), "event count: TAI leaves I4 alone");
        check(r.mfp.read8(kTadr) == 9, "event count: the active edge still counts");
        r.mfp.setAciaLineKbd(true);
        r.mfp.setAciaLineKbd(false);                   // la ligne remonte : le front actif de cet AER
        check(r.mfp.read8(kIprb) & kI4Iprb, "event count: real I4 line keeps its interrupt");
    }
    {   // Timer B en event-count : TBI n'est suivi qu'en mode pulse.
        Rig r;
        r.mfp.write8(kIerb, 0x08);
        r.mfp.write8(kTbcr, 0x08);
        check(!r.mfp.tbiTracked(), "event count: TBI is not tracked");
        r.mfp.write8(kTbcr, 0x09);
        check(r.mfp.tbiTracked(), "pulse: TBI is tracked");
        r.mfp.write8(kTbcr, 0x00);
        check(!r.mfp.tbiTracked(), "stopped: TBI is not tracked");
    }
    {   // Les modes délai et event-count ne changent pas.
        Rig r;
        r.mfp.write8(kTadr, 100);
        r.mfp.write8(kTacr, 0x01);
        r.advance(kPeriod + 1);
        check(r.expiredA == 1, "delay mode ignores TAI");
        check(!r.mfp.timerPulseMode(0), "delay is not a pulse mode");
        r.mfp.write8(kTacr, 0x08);
        check(!r.mfp.timerPulseMode(0), "event count is not a pulse mode");
        r.mfp.write8(kTacr, 0x0F);
        check(r.mfp.timerPulseMode(0), "control 15 is a pulse mode");
    }
    // [B] MC68901 Jan. 1984 § 5.1.1 et Fig. 5-3 : le compteur reste à 1
    // jusqu'à l'impulsion suivante ; l'arrêt ne change pas ce compteur. Ces arrêts tombent
    // plus d'une horloge des timers avant l'échéance (≥ 261 cycles) : aucun décompte n'est
    // encore engagé (cf. plus bas, `tickLatched`). La règle d'Hatari (recharge dans tout le
    // dernier intervalle) reste refusée : elle bloque ST Connexion (docs/CASE_STUDIES.md).
    for (int timer = 0; timer < 4; ++timer) {
        for (int stopAt : {250, 251, 255, 257}) {
            Rig r;
            const uint32_t data = 0x1F + 2 * timer;
            const uint32_t control = timer < 2 ? 0x19 + 2 * timer : 0x1D;
            const uint8_t start = timer == 2 ? 0x10 : 0x01;
            r.mfp.write8(data, 20); // /4 : expiration après 261 cycles CPU
            r.mfp.write8(control, start);
            r.advance(stopAt);
            check(r.mfp.read8(data) == 1, "last prescaler interval reads one");
            r.mfp.write8(control, 0);
            check(r.mfp.read8(data) == 1, "stop preserves one, not reload");
            r.advance(100);
            check(r.mfp.read8(data) == 1, "stopped counter remains one");
            r.mfp.write8(control, start);
            r.advance(5);
            check(r.mfp.read8(data) == 1, "restart uses saved one");
        }
    }
    // Impulsions marche→arrêt courtes : la routine de sauvegarde du MFP de ST Connexion (Punish
    // Your Machine, $4F50) écrit TACR=1 puis TACR=0 à 12 cycles CPU d'intervalle (3,68 horloges
    // des timers, /4) et relit TADR jusqu'à 01 ; puis une impulsion de plus à 01 fait relire la
    // recharge. [D] RTL MiSTery mfp_timer.v:119,145-177,202 @ a00deb5 : le décompte engagé au
    // 4e front a lieu au front suivant même si le timer est arrêté entre-temps. [C] contrat de
    // la routine : un décompte au plus par impulsion, et au moins parfois. Avant `tickLatched`
    // (2026-12-05), le compteur ne bougeait jamais : boucle sans fin, écran noir.
    {
        Rig r;
        r.mfp.write8(kTadr, 0);                    // arrêté : compteur et recharge à 0 (= 256)
        int prev = 256, iterations = 0, counted = 0;
        bool monotonic = true;
        while (iterations < 2000) {
            ++iterations;
            r.mfp.write8(kTacr, 0x01);
            r.advance(12);
            r.mfp.write8(kTacr, 0x00);
            const int now = r.mfp.read8(kTadr) ? r.mfp.read8(kTadr) : 256;
            if (now != prev) { ++counted; if (now != prev - 1) monotonic = false; }
            prev = now;
            r.advance(40);                         // cmpi.b + bne + boucle, ordre de grandeur
            if (now == 1) break;
        }
        check(prev == 1, "12-cycle start/stop pulses count the counter down to 01");
        check(monotonic, "at most one count per 12-cycle pulse");
        check(counted == 255 && iterations > 255, "some 12-cycle pulses miss the count, none counts twice");
        // Une impulsion de plus à 01 : si le décompte tombe dedans, recharge depuis TADR et
        // fin de comptage ([B] MC68901 § 5.1.1) ; sinon 01 reste. Jamais un autre nombre.
        bool reloaded = false;
        for (int k = 0; k < 8 && !reloaded; ++k) {
            r.mfp.write8(kIpra, 0x00);
            r.mfp.write8(kTacr, 0x01);
            r.advance(12);
            r.mfp.write8(kTacr, 0x00);
            const int v = r.mfp.read8(kTadr);
            check(v == 0 || v == 1, "pulse at 01: reload (0 = 256) or still 01");
            if (v == 0) {
                reloaded = true;
                check((r.mfp.read8(kIpra) & kTimerAIpra) != 0, "latched count at 01 raises the time out");
            }
            r.advance(40);
        }
        check(reloaded, "a pulse at 01 eventually reloads the counter");
    }
    // Arrêt dans la dernière horloge des timers avant l'échéance : décompte engagé, recharge et
    // fin de comptage ; l'événement annulé ne tire pas une seconde fois.
    {
        Rig r;
        r.mfp.write8(kTadr, 20);
        r.mfp.write8(kTacr, 0x01);
        const int64_t due = r.sched.rawCyclesUntil(Scheduler::TIMER_A);
        r.advance(due - 2);                        // < 3,26 cycles CPU avant l'échéance
        r.mfp.write8(kTacr, 0x00);
        check(r.mfp.read8(kTadr) == 20, "stop in the last timer clock: latched count reloads");
        check((r.mfp.read8(kIpra) & kTimerAIpra) != 0, "stop in the last timer clock: time out raised");
        r.advance(100);
        check(r.expiredA == 0, "the cancelled event does not fire afterwards");
    }
    // Date de cette fin de comptage : le front du décompte engagé (timerDueSub_), la même que
    // si le timer avait couru, et non l'écriture qui l'arrête. Visibilité CPU = échéance + 4
    // (kIrqDelayToCpu), comparée au même timer laissé en marche.
    for (int early = 1; early <= 3; ++early) {
        Rig run, stop;
        for (Rig* r : {&run, &stop}) {
            r->mfp.write8(0x13, 0x20);             // IMRA : Timer A non masqué
            r->mfp.write8(kTadr, 20);
            r->mfp.write8(kTacr, 0x01);
        }
        const int64_t due = stop.sched.rawCyclesUntil(Scheduler::TIMER_A);
        run.advance(due + 1);
        run.mfp.flushIrqUpdate();
        const int64_t runVisible = run.sched.now() + run.sched.rawCyclesUntil(Scheduler::MFP_IRQ);
        stop.advance(due - early);                 // < 3,26 cycles CPU avant l'échéance
        stop.mfp.write8(kTacr, 0x00);
        stop.mfp.flushIrqUpdate();
        check(stop.mfp.read8(kTadr) == 20, "latched count: reload (stop 1-3 cycles early)");
        const int64_t stopVisible = stop.sched.now() + stop.sched.rawCyclesUntil(Scheduler::MFP_IRQ);
        check(run.expiredA == 1 && runVisible == due + 4, "running timer: IRQ visible at due + 4");
        check(stopVisible == runVisible, "latched count: IRQ dated at the count edge, not the write");
    }
    // Retombée de TAI dans la dernière horloge avant l'échéance : le décompte engagé est perdu,
    // contrairement à TxCR = 0 ([F] Mfp.cpp, updatePulseGate). Le test fixe le choix actuel.
    {
        Rig r;
        r.mfp.write8(kAer, 0x10);
        r.mfp.write8(kTadr, 20);
        r.mfp.write8(kTacr, 0x09);
        r.mfp.timerA_setLineInput(true);
        const int64_t due = r.sched.rawCyclesUntil(Scheduler::TIMER_A);
        r.advance(due - 2);
        r.mfp.timerA_setLineInput(false);
        check(r.mfp.read8(kTadr) == 1, "TAI falling in the last timer clock: latched count dropped");
        check((r.mfp.read8(kIpra) & kTimerAIpra) == 0, "TAI falling in the last timer clock: no time out");
    }
    // [B] MC68901 janv. 1984 § 5.1.3 p. 5-4, § 4.2.2 note p. 4-2 : en event-count, changer
    // le bit de front compte une impulsion quand l'entrée vaut déjà le nouveau bit (XOR).
    {
        Rig r;
        r.mfp.write8(kAer, 0x00);
        r.mfp.write8(kTadr, 10);
        r.mfp.write8(kTacr, 0x08);                 // event-count, TAI au repos (0)
        r.mfp.write8(kAer, 0x10);                  // TAI=0, nouveau bit 1 : pas d'impulsion
        check(r.mfp.read8(kTadr) == 10, "AER4 0->1 with TAI low: no count");
        r.mfp.write8(kAer, 0x00);                  // TAI=0, nouveau bit 0 : impulsion
        check(r.mfp.read8(kTadr) == 9, "AER4 1->0 with TAI low: one count");
        r.mfp.timerA_setLineInput(true);           // front montant, non sélectionné
        check(r.mfp.read8(kTadr) == 9, "TAI rising edge with AER4=0: no count");
        r.mfp.write8(kAer, 0x10);                  // TAI=1, nouveau bit 1 : impulsion
        check(r.mfp.read8(kTadr) == 8, "AER4 0->1 with TAI high: one count");
        r.mfp.write8(kTacr, 0x01);                 // délai : le changement d'AER ne compte plus
        r.mfp.write8(kTacr, 0x00);
        const int stopped = r.mfp.read8(kTadr);
        r.mfp.write8(kAer, 0x00);
        r.mfp.write8(kAer, 0x10);
        check(r.mfp.read8(kTadr) == stopped, "AER4 change outside event-count: no count");
    }
    // [B] MC68901 § 5.1.1 p. 5-1 : le prescaler compte l'horloge des timers, asynchrone du CPU.
    // Un départ frais attend le front suivant : selon la phase de l'écriture, le délai jusqu'à
    // l'expiration varie entre la durée nominale et la durée nominale plus un cycle MFP.
    {
        int64_t lo = INT64_MAX, hi = 0;
        for (int phase = 0; phase < 10; ++phase) {
            Rig r;
            r.advance(1000 + phase);
            r.mfp.write8(kTadr, 100);
            r.mfp.write8(kTacr, 0x01);                     // délai, /4 : 400 cycles MFP
            const int64_t delay = r.sched.rawCyclesUntil(Scheduler::TIMER_A);
            lo = std::min(lo, delay); hi = std::max(hi, delay);
        }
        check(lo >= 1306 && hi <= 1306 + 4, "fresh start delay stays within one MFP cycle");
        check(hi > lo, "fresh start delay jitters with the CPU/MFP clock phase");
    }
    std::fprintf(stderr, "[mfp-pulse] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
