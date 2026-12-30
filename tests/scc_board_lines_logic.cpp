// Lignes de la carte autour du SCC et du SCU : CTS et DCD au repos, /TRxCA, IRQ3 du VME.
// [B] TI SN75189/MC1489 (SLLS095D, 1998) p. 4 : entrée ouverte = sortie haute. Schémas Mega STE
//     rév. 2 f. 10 et TT C301762-001 f. 9 : DCD tirée au +12 V, CTS sans rappel ; Falcon rév. L f. 10 :
//     voie B, aucun rappel. /TRxCA = horloge du LAN sur les trois.
// [B] Mega STE f. 8 et TT f. 6 ; spécification du SCU : $FF8E07 bit 0 → XSIRQ → entrée VME 3.
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testSccBoardLines() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* what, MachineType t) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[scc-board-lines] FAIL %s (%s)\n", what, machineName(t)); }
    };
    for (MachineType t : {MachineType::MegaSte, MachineType::Tt, MachineType::Falcon}) {
        auto m = std::make_unique<Machine>(t == MachineType::Tt ? 2u << 20 : 4u << 20, CpuCore::Moira, t);
        m->reset();
        auto& scc = m->scc;
        auto wr = [&](int c, int r, int v) { scc.write8(0xFF8C81u + 4u * c, uint8_t(r)); scc.write8(0xFF8C81u + 4u * c, uint8_t(v)); };
        auto rr0 = [&](int c) { scc.write8(0xFF8C81u + 4u * c, 0); return scc.read8(0xFF8C81u + 4u * c); };
        for (int c = 0; c < 2; ++c) wr(c, 15, 0);        // broches vivantes, sans verrou

        for (int c = 0; c < 2; ++c) check(!(rr0(c) & 0x20), "CTS inactive with no cable", t);
        check(rr0(0) & 0x08, "DCD A pulled up with no cable", t);
        check(bool(rr0(1) & 0x08) == (t != MachineType::Falcon), "DCD B idle level", t);

        // Auto Enables sans câble : l'octet reste dans le TDR. Un appareil branché le fait partir.
        wr(1, 4, 0x04); wr(1, 11, 0x50); wr(1, 12, 0); wr(1, 13, 0); wr(1, 14, 3);
        wr(1, 3, 0xE1); wr(1, 5, 0x6A);
        scc.write8(0xFF8C87u, 0x5A);
        m->sched.runTo(m->sched.now() + 2000);
        check(!(rr0(1) & 0x04), "Auto Enables hold TX with no cable", t);
        std::vector<uint8_t> out;
        scc.setSerialSink([&](int c, uint8_t b) { if (c == 1) out.push_back(b); }, 2);
        check((rr0(1) & 0x28) == 0x28, "device asserts CTS and DCD on its channel", t);
        check(!(rr0(0) & 0x20), "other channel stays unplugged", t);
        // DSR du connecteur = /SYNC, lue en RR0 D4 : schémas des trois cartes (cf. Scc::setSyncInput).
        check(!(rr0(1) & 0x10), "DSR inactive with no cable", t);
        scc.setSyncInput(1, true); check(rr0(1) & 0x10, "DSR from the device reads in RR0 D4", t);
        scc.setSyncInput(1, false);
        m->sched.runTo(m->sched.now() + 2000);
        check(out == std::vector<uint8_t>{0x5A}, "CTS from the device releases the held byte", t);
        scc.setDcdInput(1, false);
        check(!(rr0(1) & 0x08) && (rr0(1) & 0x20), "device drives DCD without touching CTS", t);
        scc.setDcdInput(1, true);
        scc.setSerialSink({});
        check(!(rr0(1) & 0x20) && bool(rr0(1) & 0x08) == (t != MachineType::Falcon), "unplugging restores idle lines", t);

        // État d'avant la version 101 (CTS assertée sans appareil) : l'alignement rend le repos de
        // la carte, sans faux front External/Status.
        for (int ie : {0, 0x28}) {
            wr(1, 9, 8); wr(1, 1, 1); wr(1, 15, ie);
            scc.setSerialSink([](int, uint8_t) {}, 2);
            for (int i = 0; i < 2; ++i) scc.write8(0xFF8C85u, 0x10);
            std::vector<uint8_t> state;
            auto save = StateArchive::saver(state); scc.serialize(save);
            scc.setSerialSink({});
            for (int i = 0; i < 2; ++i) scc.write8(0xFF8C85u, 0x10);
            auto load = StateArchive::loader(state.data(), state.size()); scc.serialize(load);
            scc.alignModemInputs();
            check(load.ok() && !(rr0(1) & 0x20) && !scc.irqActive(), "old state takes the board idle lines", t);
        }
        wr(1, 15, 0); wr(1, 1, 0);

        // Prise de bouclage : CTS suit RTS, DCD suit DTR, comme avant.
        wr(1, 3, 0xC1);
        scc.setLoopback(true);
        wr(1, 5, 0xEA); check((rr0(1) & 0x28) == 0x28, "loopback plug asserts CTS and DCD", t);
        wr(1, 5, 0x68); check(!(rr0(1) & 0x28), "loopback plug releases CTS and DCD", t);
        scc.setLoopback(false);

        // Appareil LAN de la voie A.
        scc.setSdlcSink([](const std::vector<uint8_t>&) {});
        check((rr0(0) & 0x28) == 0x28, "LAN device asserts the channel A inputs", t);
        scc.setSdlcSink({});

        // /TRxC : voie B sur BCLK, voie A sans horloge.
        for (int c = 0; c < 2; ++c) {
            out.clear();
            scc.setSerialSink([&](int ch, uint8_t b) { if (ch == c) out.push_back(b); });
            wr(c, 4, 0x04); wr(c, 11, 0x08); wr(c, 3, 0xC1); wr(c, 5, 0x68);
            scc.write8(0xFF8C83u + 4u * c, 0x33);
            m->sched.runTo(m->sched.now() + 200000);
            check(out.size() == size_t(c), c ? "TRxCB = BCLK shifts" : "TRxCA without LAN clock does not shift", t);
            scc.setSerialSink({});
        }

        if (t == MachineType::Falcon) {
            // [B] Atari Production Diagnostic 1.21, SCC.S (dcb6f01f…), scctbl1/2,
            // scclpbk, sccasn, sccmcl et sccmc. Contrôler les valeurs stabilisées,
            // sans déduire un délai électrique des boucles d'attente du diagnostic.
            scc.setLoopback(true);
            auto configure = [&](int c, bool sendBreak) {
                wr(c, 9, 0xC0);
                wr(c, 4, 0x44); wr(c, 3, 0xC0); wr(c, 5, sendBreak ? 0x70 : 0xE2);
                wr(c, 9, 0); wr(c, 10, 0); wr(c, 11, 0x50); wr(c, 12, 24); wr(c, 13, 0);
                wr(c, 14, 2); wr(c, 14, 3); wr(c, 3, 0xC1); wr(c, 5, sendBreak ? 0x78 : 0xEA);
                wr(c, 15, 0);
            };
            configure(1, true);
            m->sched.runTo(m->sched.now() + 12000);
            check(rr0(1) & 0x80, "Falcon diagnostic detects BREAK on B", t);
            for (int c : {0, 1}) {
                configure(c, false);
                const uint32_t ctrl = 0xFF8C81u + 4u * c;
                bool ok = true;
                for (int b = 0; b < 256; ++b) {
                    scc.write8(ctrl + 2, uint8_t(b));
                    m->sched.runTo(m->sched.now() + 12000);
                    const int status = rr0(c);
                    scc.write8(ctrl, 1);
                    const int errors = scc.read8(ctrl) & 0x70;
                    const int data = scc.read8(ctrl + 2);
                    if ((status & 5) != 5 || errors || data != b) { ok = false; break; }
                }
                check(ok, c ? "Falcon B external loop 00-FF" : "Falcon LAN external loop 00-FF", t);
                const int mask = c ? 0x38 : 0x08;
                wr(c, 5, 0x68); check(!(rr0(c) & mask), "Falcon modem lines released", t);
                wr(c, 5, 0xE8); check((rr0(c) & mask) == (0x18 & mask), "Falcon DTR return", t);
                if (c) {
                    wr(c, 5, 0x6A);
                    check((rr0(c) & mask) == 0x20, "Falcon B RTS return alone", t);
                }
            }
            scc.setLoopback(false);
            continue;  // pas de SCU
        }
        auto& scu = m->bus.scu;
        auto level = [&] { scu.syncState(false, false, false, false); return scu.gatedLevel(); };
        m->bus.write8(0xFF8E01u, 0x08); m->bus.write8(0xFF8E0Du, 0x08);
        check(level() == 0, "no VME IRQ3 at rest", t);
        m->bus.write8(0xFF8E07u, 1);
        check(level() == 3, "VME interrupter raises level 3", t);
        m->bus.write8(0xFF8E01u, 0x00);
        check(level() == 0, "system mask 3 gates the output", t);
        m->bus.write8(0xFF8E01u, 0x08); m->bus.write8(0xFF8E0Du, 0x00);
        check(level() == 0, "VME mask 3 gates the input", t);
        m->bus.write8(0xFF8E0Du, 0x08); check(level() == 3, "level 3 stays until cleared", t);
        m->bus.write8(0xFF8E07u, 0); check(level() == 0, "clearing bit 0 removes level 3", t);

        // Le bouton reset ne tire que XRES : le SCU n'écoute que XPOR ([B] sources : Scu.hpp, reset).
        m->bus.write8(0xFF8E01u, 0x14); m->bus.write8(0xFF8E0Du, 0x60);
        m->bus.write8(0xFF8E09u, 0x5A); m->bus.write8(0xFF8E0Bu, 0xA5);
        m->reset();
        check(scu.sysIntMask == 0x14 && scu.vmeIntMask == 0x60, "reset button keeps the SCU masks", t);
        check(scu.gpr1 == 0x5A && scu.gpr2 == 0xA5, "reset button keeps the SCU GPRs", t);
        m->hardReset();
        check(!scu.sysIntMask && !scu.vmeIntMask && !scu.gpr1 && !scu.gpr2, "power-on clears the SCU", t);
        // [B] Spécification du SCU, carte des registres : bit 0 câblé à 0, 1, 0, 0.
        m->bus.write8(0xFF8E01u, 0xFF); check(m->bus.read8(0xFF8E01u) == 0xFE, "system mask bit 0 reads 0", t);
        m->bus.write8(0xFF8E0Du, 0xFF); check(m->bus.read8(0xFF8E0Du) == 0xFE, "VME mask bit 0 reads 0", t);
        check(m->bus.read8(0xFF8E03u) & 1, "system state bit 0 reads 1", t);
        check(!(m->bus.read8(0xFF8E0Fu) & 1), "VME state bit 0 reads 0", t);
    }
    std::fprintf(stderr, "[scc-board-lines] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
