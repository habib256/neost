// Fils de la carte mère qui changent d'un modèle à l'autre.
// [B] Atari 520ST C070231 rév. M f. 1 et Mega ST4 C100166 rév. 9 (PDF p. 4) : BUSY attaque I0 (br. 22)
//     ET TAI (br. 19) du 68901. STE : TAI = XSINT du son DMA (Addendum STE p. 24).
// [B] Connecteur du clavier : J12 du 520ST porte RESET (br. 16) ; J5 du Mega ST4, J303 du Mega STE et
//     J302 du TT (C301762-001 f. 3) ne portent que +5 V, TXD, RXD et la masse.
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testBoardWiring() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* what, MachineType t) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[board-wiring] FAIL %s (%s)\n", what, machineName(t)); }
    };
    for (MachineType t : {MachineType::St, MachineType::MegaSt, MachineType::Ste, MachineType::MegaSte,
                          MachineType::Tt}) {
        const bool st = t == MachineType::St || t == MachineType::MegaSt;
        auto m = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, t);
        m->reset();
        auto& b = m->bus;

        // Timer A en event-count, front descendant (AER bit 4 = 0) : imprimante qui devient prête.
        b.write8(0xFFFA19, 0);
        b.write8(0xFFFA1F, 10);
        b.write8(0xFFFA19, 8);
        m->mfp.setBusyLine(true);                        // broche 1 → 0
        check(b.read8(0xFFFA1F) == (st ? 9 : 10), "BUSY falling edge on TAI", t);
        m->mfp.setBusyLine(false);                       // 0 → 1 : front non choisi
        check(b.read8(0xFFFA1F) == (st ? 9 : 10), "BUSY rising edge ignored", t);

        // Un état relu garde la broche au niveau de BUSY : le même front compte encore une fois.
        std::vector<uint8_t> state;
        auto save = StateArchive::saver(state); m->mfp.serialize(save);
        auto load = StateArchive::loader(state.data(), state.size()); m->mfp.serialize(load);
        m->mfp.setBusyLine(true);
        check(load.ok() && b.read8(0xFFFA1F) == (st ? 8 : 10), "TAI level after a state load", t);

        // RESET du 68000 puis bouton : le mode du clavier ne tombe que si le fil existe.
        const bool wired = machineHasKeyboardReset(t);
        for (const bool button : {false, true}) {
            m->hardReset();
            b.write8(0xFFFC00, 0x03); b.write8(0xFFFC00, 0x96);   // ACIA ouverte comme par le TOS
            m->sched.runTo(m->sched.now() + 2000000);    // $F1 d'amorçage passé
            b.read8(0xFFFC02);
            check(m->ikbd.desktopMouseReady(), "mouse enabled after power-up", t);
            m->ikbd.receiveSerialByte(0x12);                   // souris coupée
            check(!m->ikbd.desktopMouseReady(), "mouse disabled by $12", t);
            if (t == MachineType::MegaSte) {
                b.write8(0xFF8E21, 0x03);                      // 16 MHz et cache
                b.write8(0xFF8901, 0x03);                      // son DMA en boucle
            }
            if (button) m->reset(); else b.peripheralReset();
            if (t == MachineType::MegaSte) {
                check((b.read8(0xFF8E21) & 3) == 0, "speed and cache cleared by XRESET", t);
                check(!m->cpu.megaSte16Mhz(), "CPU back to 8 MHz", t);
                check((b.read8(0xFF8901) & 3) == 0, "DMA sound stopped by XRESET", t);
            }
            m->sched.runTo(m->sched.now() + 2000000);    // auto-test du clavier, puis $F1 lu
            b.read8(0xFFFC02);
            check(m->ikbd.desktopMouseReady() == wired, button ? "reset button" : "RESET instruction", t);
        }
    }
    std::fprintf(stderr, "[board-wiring] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
