// =============================================================================
//  Symbols.hpp — Table de symboles pour le débogueur (noms ↔ adresses 68000).
//
//  Deux sources :
//    · fichier TEXTE « nm-style » : une ligne « ADDR [TYPE] NAME » (hex), comme la
//      sortie de `nm`/Hatari (ex. « 00fc0058 T reset »). Adresses ABSOLUES.
//    · exécutable TOS (.PRG/.TOS/.APP, magic $601A) : symboles DRI (+ noms étendus
//      GST) parsés depuis la table du programme, DÉCALÉS d'une base de chargement.
//    · exécutable ELF 68000 (gcc m68k-elf…) : .symtab, et les lignes de source de
//      .debug_line (DWARF 2 à 5, core/ElfDebug) : adresse ↔ fichier:ligne. Une saisie
//      « fichier.c:ligne » se résout alors partout où un symbole est accepté (lookup).
//
//  Sert à : --break-sym NAME (headless / GUI), et à annoter le désassemblage
//  (« $ADDR <name+off> »). Composant du cœur → partagé par les deux frontends.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

#include "core/ElfDebug.hpp"

class SymbolTable {
public:
    struct Sym { std::string name; uint32_t addr; };

    // Auto-détecte le format (magic $601A = exécutable TOS, sinon texte nm-style).
    // baseOffset est l'adresse du segment TEXT, sans effet sur les valeurs absolues.
    // addressMask est celui du bus (24 bits sur ST, 32 sur TT).
    bool load(const std::string& path, uint32_t baseOffset = 0, uint32_t addressMask = 0xFFFFFFu);

    bool loadSymText(const std::string& path);                    // nm-style, adresses absolues
    bool loadTosProgram(const std::string& path, uint32_t base);  // DRI/GST embarqués + base
    bool loadElf(const std::string& path, uint32_t base);         // ELF : .symtab + .debug_line
    const std::string& lastError() const { return lastError_; }   // dernier refus d'un ELF

    // Lignes de source (ELF avec DWARF). `exact` : une ligne commence à cette adresse.
    bool lineFor(uint32_t addr, std::string& file, uint32_t& line, bool* exact = nullptr) const;
    // « fichier.c:ligne » (nom seul ou fin de chemin) → première adresse de la ligne, ou de
    // la première ligne suivante qui a du code dans ce fichier. Faux sinon.
    bool addressOfLine(const std::string& spec, uint32_t& outAddr) const;
    size_t lineCount() const { return lines_.size(); }

    // Résolution nom → adresse (exacte, insensible à la casse). false si inconnu.
    bool lookup(const std::string& name, uint32_t& outAddr) const;

    // Nom pour une adresse : symbole EXACT, sinon le plus proche STRICTEMENT ≤ addr
    // (avec *outOffset = addr - sym.addr). Le premier alias déclaré est affiché.
    // Chaîne vide si aucun symbole ≤ addr.
    std::string nameFor(uint32_t addr, uint32_t* outOffset = nullptr) const;

    void   clear();
    size_t count() const { return syms_.size(); }
    const std::vector<Sym>& all() const { return syms_; }

private:
    void finalize();   // trie par adresse + (re)construit l'index par nom
    uint32_t addressMask_ = 0xFFFFFFu;

    std::vector<Sym> syms_;                                // trié par adresse (nameFor)
    std::vector<std::string> files_;                       // fichiers de source (ELF)
    std::vector<neost::elfdebug::LineRow> lines_;          // triées par adresse
    std::string lastError_;
    std::unordered_map<std::string, uint32_t> byName_;     // nom minuscule → adresse
};
