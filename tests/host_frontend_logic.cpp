// Défauts des frontends relevés le 2026-12-03 : MTC (discontinuités, silence), rappel du
// statut MIDI IN, reconnexion sans coupure, entrées du menu de la borne, touches reçues
// pendant une bascule, configuration hors du paquet macOS. Logique pure, sans appareil.
#include "audio/MidiEndpoint.hpp"
#include "audio/MidiInHost.hpp"
#include "audio/MidiTimecode.hpp"
#include "gui/NavRepeat.hpp"
#include "gui/StKeys.hpp"
#include "util/ConfigPath.hpp"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <utility>
#include <vector>

int testHostFrontend() {
    int checks = 0, failures = 0;
    auto eq = [&](const char* name, long got, long want) {
        ++checks;
        if (got != want) {
            ++failures;
            std::fprintf(stderr, "[host-frontend] FAIL %s: %ld != %ld\n", name, got, want);
        }
    };

    // ── MTC ──────────────────────────────────────────────────────────────────
    {
        using neost::midi::mtc::Generator;
        const double hz = 8021248.0;
        const int64_t clk = int64_t(hz / 48.0), frame = 160256;   // 120 BPM, trame PAL
        long qf = 0, ff = 0;
        std::vector<uint8_t> lastFf;
        const auto emit = [&](const uint8_t* m, int l, int64_t) {
            if (l == 2) ++qf;
            else { ++ff; lastFf.assign(m, m + l); }
        };
        // Dix secondes de lecture ; rend le cycle de la prochaine horloge.
        const auto play = [&](Generator& g) {
            g.setRate(25);
            g.observe(0xFA, 1000, emit);
            int64_t c = 2000;
            for (int i = 0; i < 480; ++i, c += clk) { g.advance(c, emit); g.observe(0xF8, c, emit); }
            return c;
        };
        {   // Reset de la machine : l'horloge repart de zéro.
            Generator g(hz);
            play(g); qf = ff = 0;
            for (int f = 1; f <= 50 * 30; ++f) g.advance(f * frame, emit);
            eq("mtc: nothing after a machine reset", qf + ff, 0);
            eq("mtc: transport stopped by the reset", g.running(), 0);
            // Un Start d'après repart normalement.
            int64_t c = 50 * 30 * frame + 1000;
            g.observe(0xFA, c, emit);
            for (int i = 0; i < 48; ++i, c += clk) { g.advance(c, emit); g.observe(0xF8, c, emit); }
            eq("mtc: Start after a reset runs again", qf > 90, 1);
        }
        {   // Retour arrière de deux secondes (même règle), sans passer par advance.
            Generator g(hz);
            const int64_t c = play(g); qf = 0;
            g.observe(0xF8, c - int64_t(2 * hz), emit);
            eq("mtc: clock going back stops the transport", g.running(), 0);
        }
        {   // État repris une demi-heure plus loin : pas de rafale.
            Generator g(hz);
            const int64_t c = play(g) + int64_t(1800 * hz); qf = ff = 0;
            for (int f = 0; f < 200; ++f) g.advance(c + f * frame, emit);
            eq("mtc: no burst after a state loaded further", qf + ff, 0);
        }
        {   // Programme planté sans Stop : une demi-seconde de course libre, puis rien.
            Generator g(hz);
            int64_t c = play(g); qf = 0;
            for (int f = 0; f < 50 * 60; ++f) g.advance(c += frame, emit);
            eq("mtc: freewheel bounded", qf <= 51, 1);
            // L'horloge reprend sans Start : la chanson repart d'où elle s'était tue
            // (480 horloges = 10 s), Full Frame compris.
            ff = qf = 0;
            g.observe(0xF8, c, emit);
            eq("mtc: resuming clock announces its position", ff, 1);
            eq("mtc: resumed at 00:00:10:00", lastFf.size() == 10 && lastFf[7] == 10 && lastFf[8] == 0, 1);
            for (int i = 0; i < 48; ++i, c += clk) { g.advance(c, emit); g.observe(0xF8, c, emit); }
            eq("mtc: resumed at the normal rate", qf >= 95 && qf <= 101, 1);
        }
        {   // Pause ordinaire : Stop, cinq secondes de trames, Continue.
            Generator g(hz);
            int64_t c = play(g);
            g.observe(0xFC, c, emit);
            qf = ff = 0;
            for (int f = 0; f < 250; ++f) g.advance(c += frame, emit);
            eq("mtc: nothing while stopped", qf + ff, 0);
            g.observe(0xFB, c, emit);
            eq("mtc: Continue resumes where Stop left", lastFf.size() == 10 && lastFf[7] == 10 && lastFf[8] == 0, 1);
        }
        {   // Un octet daté un peu avant l'ancre de la trame n'est pas un reset.
            Generator g(hz);
            const int64_t c = play(g);
            g.advance(c, emit);
            g.advance(c - 300, emit);
            g.observe(0xF8, c - 200, emit);
            eq("mtc: a byte slightly before the frame anchor is not a reset", g.running(), 1);
        }
        {   // Cadence coupée trois secondes en pleine lecture, puis rallumée.
            Generator g(hz);
            int64_t c = play(g);
            g.setRate(0);
            for (int i = 0; i < 144; ++i, c += clk) g.observe(0xF8, c, emit);
            g.setRate(25); qf = 0;
            for (int i = 0; i < 48; ++i, c += clk) { g.advance(c, emit); g.observe(0xF8, c, emit); }
            eq("mtc: rate off then on keeps the running transport", g.running(), 1);
            eq("mtc: rate back on resumes the Quarter Frames", qf >= 95 && qf <= 101, 1);
        }
    }

    {
        using neost::midi::mtc::Generator;
        for (const bool explicitReset : {true, false}) {
            Generator g(24000);
            g.setRate(24);
            long quarters = 0;
            const auto emit = [&](const uint8_t*, int len, int64_t) { if (len == 2) ++quarters; };
            g.advance(48000, emit);
            if (explicitReset) g.reset();
            g.observe(0xFA, 100, emit);
            g.observe(0xF8, 200, emit);
            g.advance(200, emit);
            eq(explicitReset ? "mtc: Start survives the first frame after reset"
                             : "mtc: a Start after rewind uses the new timeline",
               g.running() && quarters == 1, 1);
        }

        Generator g(24000);
        g.setRate(24);
        std::vector<int64_t> quarters;
        const auto emit = [&](const uint8_t*, int len, int64_t c) { if (len == 2) quarters.push_back(c); };
        g.observe(0xFA, 0, emit);
        g.observe(0xF8, 100, emit);
        g.advance(4100, emit);
        quarters.clear();
        g.setRate(25);
        g.advance(5100, emit);
        eq("mtc: changing rates does not replay Quarter Frames from the old timeline",
           !quarters.empty() && quarters.front() >= 4100, 1);
    }

    // ── MIDI IN : le statut tu est rappelé ──────────────────────────────────
    {
        MidiInHost in;
        const auto note = [&](uint8_t key) {
            const uint8_t on[3] = {0x90, key, 100}, off[3] = {0x90, key, 0};
            in.pushForTest(0, on, 3);
            in.pushForTest(0, off, 3);
        };
        const auto statuses = [&] {
            long n = 0;
            uint8_t b = 0;
            while (in.tryPop(b)) n += (b & 0x80) ? 1 : 0;
            return n;
        };
        note(60);
        eq("midi-in: first status sent once", statuses(), 1);
        for (int i = 0; i < 100; ++i) note(uint8_t(60 + i % 12));   // le ST vient d'être remis à zéro
        const long n = statuses();
        eq("midi-in: status recalled within 16 messages", n >= 10 && n <= 13, 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(320));
        note(64);
        eq("midi-in: status recalled after a silence", statuses(), 1);
    }

    {
        neost::midi::Parser parser;
        std::vector<std::vector<uint8_t>> messages;
        const auto emit = [&](const uint8_t* msg, int len) { messages.emplace_back(msg, msg + len); };
        parser.byte(0xF0, emit);
        for (std::size_t n = 0; n < neost::midi::Parser::kMaxSysex; ++n) parser.byte(0x01, emit);
        parser.byte(0xF8, emit);  // le rejet du dump ne doit pas retarder l'horloge
        parser.byte(0xF7, emit);
        for (uint8_t b : {0x90, 60, 100}) parser.byte(b, emit);
        eq("midi: an oversized SysEx is dropped as a message and decoding resumes",
           messages == std::vector<std::vector<uint8_t>>{{0xF8}, {0x90, 60, 100}}, 1);
    }

    // ── Reconnexion sans couper ce qui est ouvert ───────────────────────────
    {
        using namespace neost::midi;
        const std::vector<Wanted> want = {{"Synth", "1"}, {"Busy", "2"}};
        const std::vector<Endpoint> have = {{"Synth", "1"}, {"Busy", "2"}};
        const std::vector<OpenEndpoint> open = {{"Synth", "1", 0}};
        const auto pick = matchEndpoints(want, have);
        eq("reconnect: a busy device is still worth a try", needsReconnect(want, have, open), 1);
        const auto keep = keepOpen(pick, have, open);
        eq("reconnect: the open one is kept", keep.size() == 2 && keep[0] == 0 && keep[1] == -1, 1);
        // Débranché : son point n'est gardé par personne, donc fermé.
        const auto gone = keepOpen(matchEndpoints(want, {{"Busy", "2"}}), {{"Busy", "2"}}, open);
        eq("reconnect: an unplugged one is not kept", gone[0] == -1 && gone[1] == -1, 1);
        // Homonymes sans identifiant : chacun garde la connexion de SA ligne.
        const std::vector<Endpoint> twins = {{"Pad", ""}, {"Pad", ""}};
        const auto k = keepOpen({0, 1}, twins, {{"Pad", "", 1}, {"Pad", "", 0}});
        eq("reconnect: twins keep their own line", k[0] == 1 && k[1] == 0, 1);
        // Synthé logiciel relancé entre deux relevés : même nom, même identifiant, mais
        // l'ancienne référence ne mène plus nulle part (vu avec un point virtuel CoreMIDI).
        const std::vector<Endpoint> anew = {{"Synth", "1", 20}, {"Busy", "2", 30}};
        const std::vector<OpenEndpoint> stale = {{"Synth", "1", 0, 10}, {"Busy", "2", 1, 30}};
        eq("reconnect: a new handle behind the same id", needsReconnect(want, anew, stale), 1);
        const auto r = keepOpen(matchEndpoints(want, anew), anew, stale);
        eq("reconnect: the stale one reopens, the other is kept", r[0] == -1 && r[1] == 1, 1);
        eq("reconnect: unknown handles (winmm) compare as before",
           needsReconnect(want, have, {{"Synth", "1", 0, 10}, {"Busy", "2", 1}}), 0);
        const std::vector<Endpoint> renamed = {{"New name", "1", 10}};
        const std::vector<OpenEndpoint> known = {{"Synth", "1", 0, 10}};
        eq("reconnect: renaming a live endpoint keeps the connection",
           !needsReconnect({{"Synth", "1"}}, renamed, known)
               && keepOpen({0}, renamed, known)[0] == 0, 1);
        eq("reconnect: a duplicate configured id cannot capture an unrelated twin",
           matchEndpoints({{"Pad", "1"}, {"Pad", "1"}}, {{"Pad", "1"}, {"Pad", "2"}})
               == std::vector<int>{0, -1}, 1);
    }

    // ── Menu de la borne : ce qui est tenu avant l'ouverture n'est pas un appui ─
    {
        neost::MenuInputGate g;
        eq("kiosk: closed menu sees nothing", long(g.filter(false, 64)), 0);
        eq("kiosk: fire held through the opening is ignored", long(g.filter(true, 64)), 0);
        eq("kiosk: another input is seen meanwhile", long(g.filter(true, 64 | 2)), 2);
        eq("kiosk: released", long(g.filter(true, 0)), 0);
        eq("kiosk: pressed again, it counts", long(g.filter(true, 64)), 64);
        eq("kiosk: closing hides it", long(g.filter(false, 64)), 0);
        eq("kiosk: and the next opening ignores it again", long(g.filter(true, 64)), 0);
    }

    // ── Touches reçues pendant une bascule bureau ⇄ borne ───────────────────
    {
        neost::stkeys::KeyGate g;
        std::vector<std::pair<uint8_t, bool>> sent;
        const auto send = [&](uint8_t sc, bool down) { sent.emplace_back(sc, down); };
        eq("keys: normal key goes through", g.keep(0x1D, true), 0);
        g.hold();
        eq("keys: held during the switch", g.keep(0x1D, false) && g.keep(0x38, false), 1);
        eq("keys: nothing sent before the state is back", long(sent.size()), 0);
        g.release(send);
        eq("keys: replayed in order", sent == std::vector<std::pair<uint8_t, bool>>{{0x1D, false}, {0x38, false}}, 1);
        eq("keys: normal again", g.keep(0x38, true), 0);
    }

    // ── neost.cfg hors du paquet macOS ──────────────────────────────────────
    {
        using namespace neost::cfgpath;
        const std::string exe = "/Applications/NeoST.app/Contents/MacOS";
        const auto path = [&](bool existing, const char* home) {
            Probe p;
            p.exists = [=](const std::string& f) { return existing && f == exe + "/../neost.cfg"; };
            p.dirWritable = [](const std::string&) { return true; };
            p.env = [=](const char* n) { return std::string(n) == "HOME" ? std::string(home) : std::string(); };
            return resolve(exe, p, neost::hostpath::Style::Posix);
        };
        eq("cfg: a new one never goes into the bundle", path(false, "/Users/u") == "/Users/u/.config/neost/neost.cfg", 1);
        eq("cfg: an existing one there is still used", path(true, "/Users/u") == exe + "/../neost.cfg", 1);
        eq("cfg: no home at all falls back to the old place", path(false, "") == exe + "/../neost.cfg", 1);
    }

    std::fprintf(stderr, "[host-frontend] %d checks, %d failures\n", checks, failures);
    return failures;
}
