// =============================================================================
//  M68kOperand.hpp — lire les opérandes d'une ligne désassemblée par Moira, pour le
//  débogueur : quelle adresse mémoire une ligne touche, sans réexécuter l'instruction.
//
//  On part du TEXTE de Cpu68k::disassemble (syntaxe Moira : `move.w  ($c,A1), D3`,
//  `$ff8240.l`, `$8007.w`, `($10,PC), A0; ($10012)`) plutôt que de redécoder l'opcode :
//  le désassembleur a déjà fait le travail, opérande par opérande, et son commentaire
//  donne l'adresse résolue d'un (d16,PC). Ce qu'on ne sait pas lire (adressage indirect
//  mémoire du 68020+, `[...]`, listes de registres, champs de bits) rend « pas
//  d'adresse » : rien plutôt qu'une valeur fausse.
//
//  Logique pure, testée par neost-selftest (tests/breaklist_logic.cpp) sur le
//  texte réel de Moira.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace neost::m68kop {

struct Operand {
    enum class Mode {
        Other,      // non lu (liste de registres, indirect mémoire, champ de bits…)
        DataReg,    // Dn
        AddrReg,    // An
        Ind,        // (An)
        PostInc,    // (An)+
        PreDec,     // -(An)
        Disp,       // (d16,An)
        Index,      // (d8,An,Xn[.s][*k])
        AbsW,       // $xxxx.w (étendu en signe)
        AbsL,       // $xxxxxx.l
        PcDisp,     // (d16,PC)
        PcIndex,    // (d8,PC,Xn)
        Imm,        // #imm
        Target,     // adresse de branchement écrite telle quelle (Bcc, DBcc, BSR)
    };
    Mode mode = Mode::Other;
    int      reg = 0;          // An ou Dn (0-7)
    int32_t  disp = 0;         // déplacement (Disp, Index, PcDisp, PcIndex)
    int      xreg = 0;         // index : 0-7 D0-D7, 8-15 A0-A7
    bool     xlong = false;    // index .l
    int      scale = 1;        // index *k (ignoré par le 68000)
    uint32_t value = 0;        // AbsW (déjà étendu), AbsL, Imm, Target
    std::string text;          // texte de l'opérande, tel quel
};

struct Line {
    bool ok = false;           // texte lu (pas un `dc.w`)
    std::string mnemonic;      // en minuscules, sans le suffixe de taille (move, bne, dbra…)
    int size = 0;              // 1, 2, 4 octets d'après le suffixe ; 0 sans suffixe
    std::vector<Operand> ops;  // dans l'ordre écrit : source, destination
    std::optional<uint32_t> pcResolved;   // commentaire `; ($xxxx)` d'un (d16,PC)
};

Line parse(const char* text);

// Adresse que l'opérande désigne sans dépendre des registres : absolue (.w étendu en
// signe, puis masquée), relative au PC (commentaire de Moira), cible de branchement.
// Rien pour les autres modes.
std::optional<uint32_t> staticAddress(const Line& line, const Operand& op, uint32_t addressMask);

// Opérandes qui désignent une adresse mémoire connue sans registres, dans l'ordre.
std::vector<uint32_t> staticAddresses(const Line& line, uint32_t addressMask);

}  // namespace neost::m68kop
