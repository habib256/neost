// Entrée tenue par l'hôte à travers une reprise d'état ou un reset (io/IkbdHeld.hpp),
// avec l'IKBD réel. Un état pris bouton (ou touche) enfoncé, rechargé après le
// relâchement : sans restore, l'IKBD n'émet rien et le GEM garde le bouton (le TOS
// répète la touche) jusqu'au prochain mouvement ; avec, le relâchement part aussitôt.
// Même gabarit que tests/touch_hold_logic.cpp.
#include "core/StateArchive.hpp"
#include "io/Ikbd.hpp"
#include "io/IkbdHeld.hpp"
#include "io/Mfp.hpp"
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
        advance(400000);
    }
    void advance(int64_t dt) {                  // lit l'ACIA au fil de l'eau
        const int64_t t = live + dt;
        while (live < t) {
            live = std::min(t, live + 2000);
            sched.runTo(live);
            if (ikbd.read8(0xFFFC00) & 1) out.push_back(ikbd.read8(0xFFFC02));
        }
    }
    std::vector<uint8_t> save() {
        std::vector<uint8_t> buf;
        StateArchive ar = StateArchive::saver(buf);
        ikbd.serialize(ar);
        return buf;
    }
    bool load(const std::vector<uint8_t>& buf) {
        StateArchive ar = StateArchive::loader(buf.data(), buf.size());
        ikbd.serialize(ar);
        return ar.ok();
    }
    int restore(const neost::ikbdheld::Held& h) {
        return neost::ikbdheld::restore(ikbd, h,
            [&](uint8_t sc, bool down) { ikbd.keyEvent(sc, down); },
            [&](bool l, bool r) { ikbd.mouseEvent(0, 0, l, r); },
            [&](uint8_t j0, uint8_t j1) { ikbd.setJoystick(j0, j1); });
    }
    // Dernier en-tête de paquet souris relatif ($F8..$FB), -1 si aucun.
    int lastMouseHeader() const {
        int h = -1;
        for (std::size_t i = 0; i + 2 < out.size(); ++i)
            if ((out[i] & 0xFC) == 0xF8) h = out[i];
        return h;
    }
    bool has(uint8_t b) const { return std::find(out.begin(), out.end(), b) != out.end(); }
};
}  // namespace

int testIkbdHeld() {
    int count = 0, failed = 0;
    auto eq = [&](const char* label, long got, long want) {
        ++count; if (got == want) return; ++failed;
        std::fprintf(stderr, "[ikbd-held] FAIL %s: got %ld expected %ld\n", label, got, want);
    };
    {   // Bouton gauche tenu à la sauvegarde, lâché avant la reprise : relâchement émis.
        Rig r;
        r.ikbd.mouseEvent(0, 0, true, false); r.advance(200000);
        eq("press reported", r.lastMouseHeader(), 0xFA);
        const auto st = r.save();
        r.ikbd.mouseEvent(0, 0, false, false); r.advance(200000);
        r.out.clear();
        const auto held = neost::ikbdheld::capture(r.ikbd);
        eq("state loads", r.load(st), 1);
        eq("one event (mouse)", r.restore(held), 1);
        r.advance(400000);
        eq("release packet after the load", r.lastMouseHeader(), 0xF8);
    }
    {   // Bouton toujours tenu : rien à renvoyer, aucun paquet ajouté.
        Rig r;
        r.ikbd.mouseEvent(0, 0, true, false); r.advance(200000);
        const auto st = r.save();
        r.out.clear();
        const auto held = neost::ikbdheld::capture(r.ikbd);
        r.load(st);
        eq("nothing to send", r.restore(held), 0);
        r.advance(400000);
        eq("no packet", r.lastMouseHeader(), -1);
    }
    {   // Touche A ($1E) tenue à la sauvegarde, lâchée depuis : BREAK $9E. Touche S ($1F)
        // tenue maintenant, absente de l'état : MAKE $1F (son BREAK viendra du relâchement).
        Rig r;
        r.ikbd.keyEvent(0x1E, true); r.advance(200000);
        const auto st = r.save();
        r.ikbd.keyEvent(0x1E, false); r.ikbd.keyEvent(0x1F, true); r.advance(200000);
        r.out.clear();
        const auto held = neost::ikbdheld::capture(r.ikbd);
        r.load(st);
        eq("two events (keys)", r.restore(held), 2);
        r.advance(400000);
        eq("break of the released key", r.has(0x9E), 1);
        eq("make of the key held now", r.has(0x1F), 1);
        eq("IKBD agrees with the host (A)", r.ikbd.hostKeyDown(0x1E), 0);
        eq("IKBD agrees with the host (S)", r.ikbd.hostKeyDown(0x1F), 1);
    }
    {   // Joystick : feu tenu à la sauvegarde ($14, événements), lâché depuis.
        Rig r;
        r.ikbd.receiveSerialByte(0x14); r.advance(200000);
        r.ikbd.setJoystick(0, 0x80); r.advance(400000);
        const auto st = r.save();
        r.ikbd.setJoystick(0, 0); r.advance(400000);
        r.out.clear();
        const auto held = neost::ikbdheld::capture(r.ikbd);
        r.load(st);
        eq("one event (joystick)", r.restore(held), 1);
        r.advance(400000);
        uint8_t j0 = 0xFF, j1 = 0xFF; r.ikbd.hostJoystick(j0, j1);
        eq("joystick released", j1, 0);
        eq("release event $FF $00", r.out.size() >= 2 && r.out[r.out.size() - 2] == 0xFF && r.out.back() == 0, 1);
    }
    {   // Reset pendant qu'un doigt tient le bouton : rendu à l'IKBD, émis après $F1.
        Rig r;
        r.ikbd.mouseEvent(0, 0, true, false); r.advance(200000);
        const auto held = neost::ikbdheld::capture(r.ikbd);
        r.out.clear();
        r.ikbd.resetHw();
        eq("one event (mouse after reset)", r.restore(held), 1);
        r.advance(1200000);
        const auto f1 = std::find(r.out.begin(), r.out.end(), uint8_t(0xF1));
        eq("reset answered", f1 != r.out.end(), 1);
        eq("button held after the reset", r.lastMouseHeader(), 0xFA);
    }
    std::printf("[ikbd-held] %d/%d OK\n", count - failed, count);
    return failed;
}
