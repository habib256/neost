//  MmuGlue.hpp — le MMU et la part « colle système » du GLUE.
//  ⚠ CE N'EST PAS le GLUE vidéo : les retraits de bordure et les positions DE/HBL vivent
//  dans core/VideoGlue.hpp.
//  Sur ST, le MMU décode les banques RAM et arbitre l'accès RAM CPU/Shifter ; le GLUE
//  génère les chip selects et route les IRQ (HBL, VBL) et les accès MFP/ACIA.
//  Ici, squelette unifié : "fourre-tout" MMIO par défaut, qui porte la config mémoire.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once
#include <cstdint>

class MmuGlue {
public:
    uint8_t read8(uint32_t addr) {
        if (addr == 0xFF8001) return memConfig_;   // config banques RAM
        // Repli de Bus::mmioRead8 : le MFP et les ACIA ont leurs propres cases dans le Bus.
        return 0xFF;
    }

    void write8(uint32_t addr, uint8_t v) {
        if (addr == 0xFF8001) { memConfig_ = v; return; }
        // Repli de Bus::mmioWrite8 : toute autre écriture arrivée ici est ignorée.
    }

    // $FF8001 : 2 bits par banque (00=128Ko, 01=512Ko, 10=2Mo). Défaut : 512 Ko.
    // [B] Atari ST Engineering Hardware Specification, 7 janv. 1986, § 9, p. PDF 29 (impr. 27).
    uint8_t memConfig_ = 0b0100;
};
