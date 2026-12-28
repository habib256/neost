// Commandes tactiles de la page web : un appui bref (appui et relâchement reçus entre
// deux trames) doit être vu par l'IKBD en mode joystick ($12 + $14), qui ne lit les
// boutons et le joystick qu'à sa scrutation (150000 cycles). Même boucle que
// src/web/main_web.cpp : relevé des entrées, trame, puis touchFrameDone.
// Sans util/TouchHold.hpp : bouton 2 (souris) perdu 200 fois sur 200, FIRE tenu une
// seule trame perdu 16/200 à 60 Hz et 38/200 à 71 Hz (mesure du 2026-12-16).
#include "io/Ikbd.hpp"
#include "io/Mfp.hpp"
#include "util/TouchHold.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>
namespace {
struct Rig {
    Scheduler sched;
    Mfp mfp;
    Ikbd ikbd{mfp};
    int64_t live = 0;
    std::vector<uint8_t> out;
    Rig() {
        ikbd.setScheduler(&sched);
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::IKBD_AUTOSEND, [this] { ikbd.onAutoSend(); });
        sched.setCallback(Scheduler::IKBD_RX, [this] { ikbd.onRxDeliver(); });
        sched.setCallback(Scheduler::IKBD_TX, [this] { ikbd.onTxEmpty(); });
        sched.setCallback(Scheduler::IKBD, [this] { ikbd.onResetResponse(); });
        sched.setCallback(Scheduler::IKBD_MONITOR, [this] { ikbd.onJoystickMonitor(); });
        ikbd.write8(0xFFFC00, 0x96);
        ikbd.startAutoSend();
        for (int i = 0; i < 21; ++i) ikbd.onVbl(20000);
        ikbd.receiveSerialByte(0x12);           // souris coupée
        ikbd.receiveSerialByte(0x14);           // joystick en événements
    }
    void advance(int64_t t) {                   // lit l'ACIA au fil de l'eau
        while (live < t) {
            live = std::min(t, live + 2000);
            sched.runTo(live);
            if (ikbd.read8(0xFFFC00) & 1) out.push_back(ikbd.read8(0xFFFC02));
        }
    }
    bool fireSeen(int port) const {             // paquet $FE (port 0) ou $FF (port 1), feu
        for (std::size_t i = 0; i + 1 < out.size(); ++i)
            if (out[i] == (port ? 0xFF : 0xFE) && (out[i + 1] & 0x80)) return true;
        return false;
    }
};
// what : 0 = FIRE (joystick port 1), 1 = bouton gauche, 2 = bouton droit.
int seenOf200(int64_t frame, int what) {
    int seen = 0;
    for (int trial = 0; trial < 200; ++trial) {
        Rig r;
        neost::touchhold::State touch;
        int64_t t = 1000000 + trial * 997;      // phase de la scrutation
        r.advance(t);
        r.out.clear();
        // Appui et relâchement reçus ensemble, avant la trame.
        auto buttons = [&](bool l, bool rr) { touch.buttons(l, rr); r.ikbd.mouseEvent(0, 0, touch.left(), touch.right()); };
        if (what == 0) { touch.setJoy(0x80); touch.setJoy(0); }
        else if (what == 1) { buttons(true, false); buttons(false, false); }
        else { buttons(false, true); buttons(false, false); }
        for (int f = 0; f < 6; ++f) {
            r.ikbd.setJoystick(0, touch.joyBits());          // pollHostInput
            t += frame; r.advance(t);                         // runFrame
            if (touch.frameDone()) r.ikbd.mouseEvent(0, 0, touch.left(), touch.right());
        }
        // Feu du port 0 = bouton gauche, du port 1 = bouton droit (ligne partagée).
        seen += r.fireSeen(what == 1 ? 0 : 1);
    }
    return seen;
}
// Manette ou joystick au clavier (JoyHold) : `polls` relevés d'état (1 = appui vu par une
// seule scrutation, relâché à la suivante ; 0 = appui signalé par un événement seulement,
// relâché avant toute scrutation), `framesBetween` trames entre deux tours de boucle.
int padSeenOf200(int64_t frame, int framesBetween, bool hold) {
    int seen = 0;
    for (int trial = 0; trial < 200; ++trial) {
        Rig r;
        neost::touchhold::JoyHold pad;
        int64_t t = 1000000 + trial * 997;
        r.advance(t);
        r.out.clear();
        auto tour = [&](uint8_t polled, int frames) {
            r.ikbd.setJoystick(0, hold ? pad.sample(polled) : polled);
            for (int f = 0; f < frames; ++f) { t += frame; r.advance(t); pad.frameDone(); }
        };
        tour(0x80, framesBetween);          // l'appui (vu une fois, ou par son événement)
        for (int k = 0; k < 6; ++k) tour(0, 1);
        seen += r.fireSeen(1);
    }
    return seen;
}
// Tir automatique (passe 7) : l'hôte alterne appui et relâchement, `perFrame` relevés par
// trame (1 = un changement par trame, 4 = vitesse ralentie à 25 %). Rend le nombre d'appuis
// vus par l'IKBD sur 40 trames ; `released` dit si le feu est relâché 4 trames après l'arrêt
// (pas de file qui retarde). button : bouton gauche de la page (State) au lieu de FIRE.
int autofireSeen(int64_t frame, int perFrame, bool button, bool& released) {
    Rig r;
    neost::touchhold::JoyHold pad;
    neost::touchhold::State touch;
    int64_t t = 1000000;
    r.advance(t);
    r.out.clear();
    bool on = false;
    auto push = [&] {
        if (button) r.ikbd.mouseEvent(0, 0, touch.left(), false);
        else r.ikbd.setJoystick(1, pad.value());
    };
    for (int f = 0; f < 44; ++f) {
        for (int k = 0; k < perFrame; ++k) {
            on = f < 40 && !on;
            if (button) touch.buttons(on, false); else pad.sample(on ? 0x80 : 0);
        }
        push();
        t += frame; r.advance(t);
        if (touch.frameDone() && button) push();
        pad.frameDone();
    }
    released = button ? !touch.left() : pad.value() == 0;
    int seen = 0, st = 0;
    for (std::size_t i = 0; i + 1 < r.out.size(); ++i)
        if (r.out[i] == (button ? 0xFE : 0xFF)) {
            const int fire = (r.out[i + 1] & 0x80) ? 1 : 0;
            seen += fire && !st;
            st = fire;
        }
    return seen;
}
}  // namespace

int testTouchHold() {
    int count = 0, failed = 0;
    auto eq = [&](const char* label, long got, long want) {
        ++count; if (got == want) return; ++failed;
        std::fprintf(stderr, "[touch-hold] FAIL %s: got %ld expected %ld\n", label, got, want);
    };
    // Trames du ST à 50, 60 et 71 Hz (cycles à 8 MHz).
    const int64_t frames[] = {160256, 133604, 112000};
    for (int64_t f : frames) {
        char label[96];
        std::snprintf(label, sizeof label, "brief FIRE seen, frame %lld", (long long)f);
        eq(label, seenOf200(f, 0), 200);
        std::snprintf(label, sizeof label, "brief left button (2 on port 1), frame %lld", (long long)f);
        eq(label, seenOf200(f, 1), 200);
        std::snprintf(label, sizeof label, "brief right button (2 on port 0), frame %lld", (long long)f);
        eq(label, seenOf200(f, 2), 200);
    }
    // Manette ou joystick au clavier : appui vu par une seule scrutation (hôte plus
    // rapide que le ST : 0 ou 1 trame avant la scrutation suivante).
    for (int64_t f : frames) {
        char label[96];
        std::snprintf(label, sizeof label, "pad press seen once, no frame before release, frame %lld", (long long)f);
        eq(label, padSeenOf200(f, 0, true), 200);
        std::snprintf(label, sizeof label, "pad press seen once, one frame, frame %lld", (long long)f);
        eq(label, padSeenOf200(f, 1, true), 200);
    }
    // Témoin : sans maintien, l'appui de la manette scrutée se perd (mesuré ici).
    eq("unheld pad press with no frame is lost", padSeenOf200(160256, 0, false), 0);
    // Une trame à 71 Hz (14 ms) dépasse les 10 ms de l'anti-rebond ([C] ROM $F186) ; 8 ms ne suffisent pas.
    eq("unheld pad press for one 71 Hz frame is seen", padSeenOf200(112000, 1, false), 200);
    eq("unheld pad press for 8 ms is filtered", padSeenOf200(64000, 1, false), 0);
    // Tir automatique : un relâchement bref est vu comme un appui bref. Avant la correction,
    // le maintien de l'appui masquait chaque relâchement : un seul appui vu, feu tenu.
    // Plafond : un changement toutes les deux trames, soit 11 appuis sur 44 trames.
    for (int64_t f : frames) {
        for (int perFrame : {1, 4}) for (bool button : {false, true}) {
            char label[112];
            bool released = false;
            const int seen = autofireSeen(f, perFrame, button, released);
            std::snprintf(label, sizeof label, "autofire %s, %d change(s) per frame, frame %lld: presses seen >= 9",
                          button ? "left button" : "FIRE", perFrame, (long long)f);
            eq(label, seen >= 9 && seen <= 11, 1);
            std::snprintf(label, sizeof label, "autofire %s, %d per frame, frame %lld: released 4 frames after",
                          button ? "left button" : "FIRE", perFrame, (long long)f);
            eq(label, released, 1);
        }
    }
    {
        // Relâchement bref d'un feu tenu (hôte : relâché puis repressé avant la trame) : vu.
        neost::touchhold::JoyHold j;
        j.sample(0x80); j.frameDone(); j.frameDone();
        j.sample(0x00); j.sample(0x80);
        eq("brief release of a held fire: released first", j.value(), 0);
        j.frameDone();
        eq("brief release: still released one frame", j.value(), 0);
        j.frameDone();
        eq("brief release: fire back after two frames", j.value(), 0x80);
        // Au plus un appui et un relâchement en attente : dix allers-retours dans une trame
        // ne retardent pas plus que deux.
        neost::touchhold::JoyHold q;
        for (int k = 0; k < 10; ++k) { q.sample(0x80); q.sample(0x00); }
        int frames = 0;
        while (q.value() && frames < 10) { q.frameDone(); ++frames; }
        eq("ten taps in one frame: released after two frames", frames, 2);
        q.frameDone(); q.frameDone();
        eq("ten taps in one frame: nothing queued after", q.value(), 0);
    }
    {
        // Un doigt tenu n'est pas retardé : relâché après deux trames, il l'est tout de suite.
        neost::touchhold::State s;
        s.buttons(true, false); s.setJoy(0x80);
        s.frameDone(); s.frameDone();
        s.buttons(false, false); s.setJoy(0);
        eq("held button released at once", s.left(), 0);
        eq("held FIRE released at once", s.joyBits(), 0);
        s.frameDone(); s.frameDone();   // le relâchement reste vu deux trames
        // Appui bref : tenu deux trames, puis le relâchement est signalé une fois.
        s.buttons(true, false); s.buttons(false, false);
        eq("brief press kept", s.left(), 1);
        eq("first frame: no change", s.frameDone(), 0);
        eq("second frame: release signalled", s.frameDone(), 1);
        eq("brief press released", s.left(), 0);
        // Passage direct droite → haut d'un doigt posé depuis longtemps : pas de diagonale.
        s.setJoy(0x08); s.frameDone(); s.frameDone(); s.setJoy(0x01);
        eq("no stale direction", s.joyBits(), 0x01);
        // Clic d'un tap : quatre trames, un second tap refusé pendant ce temps.
        eq("tap accepted", s.tapStart(true), 1);
        eq("second tap refused", s.tapStart(false), 0);
        for (int i = 0; i < 3; ++i) s.frameDone();
        eq("tap still held after three frames", s.right(), 1);
        eq("tap released at the fourth", s.frameDone(), 1);
    }
    {
        // Demi-tour bref : gauche vue une scrutation (tenue deux trames), puis droite. Un vrai
        // joystick ne ferme jamais deux contacts opposés : droite remplace gauche aussitôt.
        neost::touchhold::JoyHold j;
        j.sample(0x04);
        j.sample(0x00);
        j.frameDone();
        eq("reversal left then right: no left+right", j.sample(0x08), 0x08);
        // Droite lâchée à son tour avant deux trames : la gauche, finie, ne revient pas.
        eq("reversal: the old direction does not come back", j.sample(0x00), 0x08);
        neost::touchhold::JoyHold u;
        u.sample(0x01);
        eq("up held by the hold, down pressed: down only", u.sample(0x02), 0x02);
        // L'hôte qui tient vraiment deux contacts opposés (deux flèches) les garde, comme avant.
        neost::touchhold::JoyHold both;
        both.sample(0x04); both.frameDone(); both.frameDone();
        eq("host holding both arrows keeps both", both.sample(0x0C), 0x0C);
        // Le feu n'a pas d'opposé : tenu avec une direction.
        neost::touchhold::JoyHold f;
        f.sample(0x80); f.sample(0x00);
        eq("brief fire kept with a direction", f.sample(0x04), 0x84);
    }
    std::printf("[touch-hold] %d/%d OK\n", count - failed, count);
    return failed;
}
