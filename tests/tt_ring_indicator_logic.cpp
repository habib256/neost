// Ring Indicator du port Modem 2 (SCC B) du TT sur GPIP3 du MFP2, actif bas.
// [B] Atari, TT030 Hardware Reference Manual, juin 1990, § V p. 30 du PDF ; schéma TT030/32
//     C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 (XBRIRQ sur IO3 de U607).
//     Front choisi par l'AER
//     ([B] MC68901 : un bit AER à 0 déclenche sur le front descendant).
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>

int testTtRingIndicator() {
    int failures = 0;
    auto check = [&](bool ok, const char* what, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-ring] FAIL %s (got $%02X)\n", what, got); }
    };
    auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
    m->reset();
    auto gpip = [&] { return unsigned(m->bus.read8(0xFFFA81u)); };
    auto iprb = [&] { return unsigned(m->bus.read8(0xFFFA8Du)) & 0x08u; };
    m->bus.write8(0xFFFA89u, 0x08);                      // IERB : canal GPIP3
    m->bus.write8(0xFFFA83u, 0x00);                      // AER : front descendant
    check((gpip() & 0x08) != 0, "GPIP3 idles high without ring", gpip());
    m->setModem2RingIndicator(true);
    check((gpip() & 0x08) == 0, "ring pulls GPIP3 low", gpip());
    check(iprb() != 0, "falling edge pends GPIP3 with AER=0", iprb());
    m->bus.write8(0xFFFA8Du, 0xF7);                      // efface le bit en attente
    m->setModem2RingIndicator(false);
    check(iprb() == 0, "rising edge ignored with AER=0", iprb());
    m->bus.write8(0xFFFA83u, 0x08);                      // AER : front montant
    m->bus.write8(0xFFFA8Du, 0xF7);                      // un changement d'AER peut lui-même armer
    m->setModem2RingIndicator(true);
    check(iprb() == 0, "falling edge ignored with AER=1", iprb());
    m->setModem2RingIndicator(false);
    check(iprb() != 0, "rising edge pends GPIP3 with AER=1", iprb());
    check((m->bus.read8(0xFFFA01u) & 0x40) != 0, "MFP-ST RI (GPIP6) untouched", m->bus.read8(0xFFFA01u));
    // Falcon : GPIP6 du MFP ([B] Service Guide C303062-001 § 2.3.3). Mega STE : récepteur sans sortie reliée.
    for (MachineType type : {MachineType::Falcon, MachineType::MegaSte}) {
        auto f = std::make_unique<Machine>(1u << 20, CpuCore::Moira, type);
        f->reset();
        auto ri = [&] { return unsigned(f->bus.read8(0xFFFA01u)) & 0x40u; };
        const unsigned idle = ri();
        f->setModem2RingIndicator(true);
        const unsigned rung = ri();
        f->setModem2RingIndicator(false);
        check(idle != 0 && ri() != 0, "GPIP6 idles high", idle);
        check((rung == 0) == (type == MachineType::Falcon), "ring reaches GPIP6 on Falcon only", rung);
    }
    return failures;
}
