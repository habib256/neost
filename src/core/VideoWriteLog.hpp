// =============================================================================
//  VideoWriteLog.hpp — ce que l'inspecteur du faisceau lit du Shifter pendant une
//  trame : les écritures vers ses registres et ceux de la GLUE ($FF8200-$FF82FF :
//  base vidéo, synchro, résolution, palette, défilement fin et largeur du STE), avec
//  leur cycle dans la trame et le PC de l'instruction, et l'adresse de départ de
//  chaque ligne lue par le compteur vidéo.
//
//  OBSERVATION SEULE. Le Shifter n'écrit ici que si un journal lui est attaché
//  (Shifter::setWriteLog), c'est-à-dire fenêtre « Beam inspector » ouverte ; sinon un
//  test de pointeur nul par écriture de registre vidéo, rien d'autre. Le journal lit
//  l'horloge vive et le PC, n'avance rien : le timing émulé est le même, attaché ou non
//  (tests/beam_inspect_logic.cpp compare l'empreinte de la machine après des trames
//  journalisées et non journalisées). Hors état sauvegardé.
//
//  Dates : la grille de trame du Shifter (horloge vive − début de trame, celle des
//  écritures de palette datées du Spectrum 512), relevée après le traitement de
//  l'écriture (attente de bus comprise). Le PC est celui de l'instruction qui écrit
//  (Moira getPC0) ; une écriture du blitter porte celui du CPU à cet instant.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace neost {

struct VideoWrite {
    int32_t  frameCycle = 0;   // cycle dans la trame (−1 : hors trame)
    uint32_t addr = 0;         // registre ; palette : $FF8240 + 2 × index
    uint16_t value = 0;        // octet écrit ; palette : la couleur stockée après l'écriture
    uint32_t pc = 0;
};

struct VideoLineFetch {
    uint32_t base = 0;         // adresse du premier octet lu par la ligne
    int      bytes = -1;       // octets lus (−1 : ligne non lue)
};

class VideoWriteLog {
public:
    static constexpr std::size_t kMaxWrites = 32768;   // ~6 écritures par cycle de ligne : large
    static constexpr int kMaxLines = 1024;

    // Début de trame du Shifter (ST, STE, Mega ; aussi TT et Falcon, sans lignes lues).
    void beginFrame() {
        writes.clear();
        for (VideoLineFetch& l : lines) l = {};
        dropped = 0;
        fromFrameStart = true;
    }
    // Attaché en cours de trame : ce qui précède manque.
    void attached() { writes.clear(); for (VideoLineFetch& l : lines) l = {}; dropped = 0; fromFrameStart = false; }

    void record(int32_t frameCycle, uint32_t addr, uint16_t value, uint32_t pc) {
        // Un mot de palette arrive en deux octets au même cycle : une seule entrée, la valeur finale.
        if (!writes.empty()) {
            VideoWrite& last = writes.back();
            if (last.addr == addr && last.frameCycle == frameCycle && addr >= 0xFF8240 && addr < 0xFF8260) {
                last.value = value;
                return;
            }
        }
        if (writes.size() >= kMaxWrites) { ++dropped; return; }
        writes.push_back({frameCycle, addr, value, pc});
    }
    void noteLine(int scanline, uint32_t base, int bytes) {
        if (scanline < 0 || scanline >= kMaxLines) return;
        if (lines.size() <= std::size_t(scanline)) lines.resize(std::size_t(scanline) + 1);
        lines[std::size_t(scanline)] = {base, bytes};
    }

    std::vector<VideoWrite> writes;       // dans l'ordre d'exécution
    std::vector<VideoLineFetch> lines;    // par ligne de trame
    std::size_t dropped = 0;              // écritures au-delà de kMaxWrites
    bool fromFrameStart = false;          // faux : attaché en cours de trame
};

}  // namespace neost
