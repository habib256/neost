// =============================================================================
//  EmulationLevels — à quel niveau NeoST émule chaque partie de la machine (LLE ou HLE).
//
//  Données seules : la fenêtre « Emulation levels » les montre, docs/LLE_HLE.md les explique. Les deux se modifient
//  ensemble ; tests/levels_logic.cpp le vérifie.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>

namespace neost {

// L0 à L2 : bas niveau (le logiciel d'Atari parle à une puce). H1 et H2 : haut niveau (l'hôte rend le service).
enum class Level {
    L0,   // logique interne de la puce, au cycle ou à l'instruction ; le vrai programme tourne dessus
    L1,   // registres, protocole et durées de la puce ; l'intérieur n'est pas reproduit
    L2,   // vrai contrôleur et vrais pilotes, appareil fourni par l'hôte au bout du câble
    H1,   // programme de la puce ou du système imité par NeoST
    H2,   // service de l'hôte, sans équivalent matériel
};
const char* levelName(Level l);                       // « L0 »
const char* levelTitle(Level l);                      // « Chip logic »
const char* levelHelp(Level l);
constexpr bool levelIsLow(Level l) { return l <= Level::L2; }

// Présence, évaluée par l'interface d'après la machine.
enum class Presence { Always, StFamily, Ste, MegaSte, Has68030, Tt, Falcon, KeyboardRom, NoKeyboardRom, Fpu, Blitter,
                      GemdosDrive, AcsiDisk, FalconIde, ScsiDisk, NetworkCard, UsbHost, Mt32, GmSynth, Printer,
                      FastFloppy, AccurateFloppy, SerialModem, Nova, NatFeats };

struct LevelEntry {
    const char* id;
    const char* group;
    const char* name;
    Level       level;
    Presence    presence;
    const char* modelled;      // ce qui est reproduit
    const char* note;          // limite connue, ou ce qui l'a vérifié
};
const LevelEntry* levelEntries(std::size_t& count);   // groupes contigus

}  // namespace neost
