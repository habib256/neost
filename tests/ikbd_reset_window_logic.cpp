// Remise à zéro de l'IKBD ($80 $01) : octets reçus pendant l'auto-test et touches tenues.
// Le même scénario passe sur le modèle par défaut et, si la ROM du clavier est là (jamais versionnée), sur le HD6301.
// [C] ROM HD6301V1 : $F0A3-$F0CD (relâchement de la première touche tenue), $FEE2-$FEF6 (ORFE avant RDRF).
// [A] rapporté : C. Zietz, dans EmuTOS bios/ikbd.c @ 53a14a21 (ikbd_reset) : Ctrl+Alt+Suppr tenues rendent
//     $9D $F1 $1D $38 $53.
#include "core/Machine.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

namespace {
std::string resetReply(Machine& m, const std::string& after, const std::string& keys) {
    auto& k = m.ikbd;
    std::string out;
    auto run = [&](int64_t cycles) {
        for (const int64_t end = m.sched.liveNow() + cycles; m.sched.liveNow() < end;) {
            m.stepInstruction();
            if (!(k.read8(0xFFFC00) & 1)) continue;
            char b[4];
            std::snprintf(b, sizeof b, "%02X ", k.read8(0xFFFC02));
            out += b;
        }
    };
    m.reset();
    k.write8(0xFFFC00, 0x03);
    k.write8(0xFFFC00, 0x96);
    run(5000000);
    for (char c : keys) k.keyEvent(uint8_t(c), true);
    run(200000);
    out.clear();
    for (char c : std::string("\x80\x01") + after) {
        while (!(k.read8(0xFFFC00) & 2)) m.stepInstruction();
        k.write8(0xFFFC02, uint8_t(c));
    }
    run(2500000);
    if (keys.empty()) { k.keyEvent(0x1E, true); run(200000); }   // l'IKBD parle-t-il encore ?
    return out;
}
}

int testIkbdResetWindow() {
    int checks = 0, failures = 0;
    struct Case { const char* name; std::string after, keys; const char* want; };
    const Case cases[] = {
        {"plain reset", "", "", "F1 1E "},
        {"one byte held in RDR runs after the boot ($13 pauses)", "\x13", "", "F1 "},
        {"$11 $13 overrun: both lost, no pause", "\x11\x13", "", "F1 1E "},
        {"Ctrl+Alt+Del held", "", "\x1D\x38\x53", "9D F1 1D 38 53 "},
    };
    const char* env = std::getenv("NEOST_IKBD_ROM");
    std::string rom;
    for (const char* p : {env ? env : "", "roms/ikbd.rom", "extern/mistery/ikbd/rom/IKBD.ROM"}) {
        auto m = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
        if (*p && m->ikbd.loadMcuRom(p)) { rom = p; break; }
    }
    for (int mcu = 0; mcu <= (rom.empty() ? 0 : 1); ++mcu)
        for (const Case& c : cases) {
            auto m = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
            if (mcu) m->ikbd.loadMcuRom(rom.c_str());
            auto& r = m->bus.rom;
            r.assign(192 * 1024, 0);
            m->bus.romBase = 0xFC0000;
            const uint8_t boot[] = {0x00, 0x00, 0x80, 0x00, 0x00, 0xFC, 0x00, 0x08, 0x60, 0xFE};   // pile, PC, bra *
            for (size_t i = 0; i < sizeof boot; ++i) r[i] = boot[i];
            const std::string got = resetReply(*m, c.after, c.keys);
            ++checks;
            if (got == c.want) continue;
            ++failures;
            std::fprintf(stderr, "[ikbd-reset-window] FAIL %s, %s: %s!= %s\n", mcu ? "HD6301" : "model", c.name,
                         got.c_str(), c.want);
        }
    std::fprintf(stderr, "[ikbd-reset-window] %d checks, %d FAIL%s\n", checks, failures,
                 rom.empty() ? " (no keyboard ROM: model only)" : "");
    return failures;
}
