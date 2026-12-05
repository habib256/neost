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
    m->setTtRingIndicator(true);
    check((gpip() & 0x08) == 0, "ring pulls GPIP3 low", gpip());
    check(iprb() != 0, "falling edge pends GPIP3 with AER=0", iprb());
    m->bus.write8(0xFFFA8Du, 0xF7);                      // efface le bit en attente
    m->setTtRingIndicator(false);
    check(iprb() == 0, "rising edge ignored with AER=0", iprb());
    m->bus.write8(0xFFFA83u, 0x08);                      // AER : front montant
    m->bus.write8(0xFFFA8Du, 0xF7);                      // un changement d'AER peut lui-même armer
    m->setTtRingIndicator(true);
    check(iprb() == 0, "falling edge ignored with AER=1", iprb());
    m->setTtRingIndicator(false);
    check(iprb() != 0, "rising edge pends GPIP3 with AER=1", iprb());
    check((m->bus.read8(0xFFFA01u) & 0x40) != 0, "MFP-ST RI (GPIP6) untouched", m->bus.read8(0xFFFA01u));
    return failures;
}
