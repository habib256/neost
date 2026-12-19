// =============================================================================
//  ElfDebug.hpp — symboles et lignes de source d'un exécutable ELF 68000 (gcc m68k-elf,
//  vbcc, binutils), pour le débogueur : `--symbols prog.elf`.
//
//  Lu sans dépendance : ELF32 gros-boutiste (en-tête, sections), table .symtab/.strtab
//  (fonctions, objets, étiquettes), et le programme de lignes DWARF de .debug_line
//  (versions 2 à 5 ; forme 32 bits) : adresse → fichier:ligne, et retour.
//  [B] DWARF Debugging Information Format, version 4 (2010) § 6.2 et version 5 (2017)
//  § 6.2.4 ; System V ABI, chap. 4 « Object Files » (ELF), pour l'en-tête et les sections.
//
//  Les adresses lues sont celles du fichier, décalées de `base` (programme relogé). Objet
//  relogeable (ET_REL : gcc -c, vasm -Felf) : sections chargées posées bout à bout, et
//  .rela.debug_line appliquée (adresses, chaînes de DWARF 5).
//  Logique pure, testée par neost-selftest sur un ELF fabriqué par le test et sur de vrais ELF
//  de m68k-elf-gcc et de vasm (tests/elf).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace neost::elfdebug {

struct Symbol { std::string name; uint32_t addr = 0; };
struct LineRow {
    uint32_t addr = 0;
    uint32_t file = 0;           // index dans Info::files
    uint32_t line = 0;
    bool     end = false;        // fin de séquence : aucune ligne à partir d'ici
    bool     stmt = true;        // is_stmt : début d'instruction de source (point d'arrêt conseillé)
};
struct Info {
    std::vector<Symbol> symbols;
    std::vector<std::string> files;   // chemins tels que DWARF les donne (dossier/nom)
    std::vector<LineRow> lines;       // triées par adresse
};

bool isElf(const uint8_t* data, std::size_t size);
// Faux, avec la raison en anglais, si le fichier n'est pas un ELF 68000 lisible. Un ELF
// sans .debug_line rend vrai (symboles seuls).
bool read(const std::vector<uint8_t>& data, uint32_t base, Info& out, std::string& err);

}  // namespace neost::elfdebug
