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

// --- Ligne du PC : adresse effective, branchement, cible à suivre ----------------------
// Registres au moment de l'instruction (le PC n'a pas encore avancé).
struct Regs {
    uint32_t d[8] = {}, a[8] = {};   // a[7] : la pile active (USP, ISP ou MSP selon le SR)
    uint16_t sr = 0;
    bool     cpu030 = false;         // 68020+ : le facteur d'échelle de l'index compte
};
// Mots de l'instruction (opcode compris) : base d'un (d8,PC,Xn), retrouvée en cherchant son
// mot d'extension bref (le texte de Moira ne la donne pas).
struct Words {
    uint32_t addr = 0;
    const uint16_t* w = nullptr;
    int n = 0;
};

// Adresse effective de l'opérande AVANT l'exécution de l'instruction : (An), (An)+, -(An)
// (An − taille, 2 pour un octet sur A7), (d16,An), (d8,An,Xn), abs.W, abs.L, (d16,PC),
// (d8,PC,Xn). Index sur 68000 : sans facteur d'échelle ([D] Moira
// MoiraDataflow_cpp.h:112-133 et :161-179 @ 990e3d57, computeEA cas 6 et 10 hors
// C68020 : `xi` sans décalage). Rien pour les autres modes.
std::optional<uint32_t> effectiveAddress(const Line& line, const Operand& op, const Regs& r, const Words& words,
                                         uint32_t addressMask);
// L'instruction lit-elle ou écrit-elle la valeur à cette adresse (move, add, tst…) ? Non pour
// lea, pea, jmp, jsr, movem (liste), chk2… : l'adresse seule a un sens.
bool accessesOperand(const Line& line);

// Condition `cc` (« eq », « ne », « ra », « f »…) sur le CCR ; rien si `cc` n'en est pas une.
// [B] M68000PM/AD rev. 1, table 3-19 « Conditional Tests ».
std::optional<bool> conditionTrue(const std::string& cc, uint16_t sr);

struct Branch {
    bool is = false;                  // Bcc, BRA, BSR, DBcc, JMP, JSR, RTS, RTE, RTR
    std::optional<bool> taken;        // Bcc/DBcc : d'après le CCR (et Dn pour DBcc)
    std::optional<uint32_t> target;   // où le PC ira si le saut a lieu
};
// `readLong` lit la pile sans effet de bord (RTS, RTE, RTR) ; rien si illisible.
using ReadLong = bool (*)(void* ctx, uint32_t addr, uint32_t& out);
// `atPc` : les registres valent pour cette ligne (ligne du PC) ; sinon seuls les sauts
// à cible écrite (Bcc, abs, relatif au PC) sont suivis.
Branch branch(const Line& line, const Regs& r, const Words& words, bool atPc, uint32_t addressMask,
              ReadLong readLong = nullptr, void* ctx = nullptr);
// Droite dans le listing : la cible du saut, sinon l'adresse du premier opérande mémoire.
std::optional<uint32_t> followTarget(const Line& line, const Regs& r, const Words& words, bool atPc,
                                     uint32_t addressMask, ReadLong readLong = nullptr, void* ctx = nullptr);

}  // namespace neost::m68kop
