// =============================================================================
//  M68kAsm.hpp — assembleur d'UNE ligne 68000 pour le débogueur du bureau.
//
//  « Assemble here... » : le texte tapé sur une ligne du désassemblage devient des
//  octets écrits en RAM à cette adresse. La syntaxe est celle que le désassembleur
//  de NeoST affiche (Motorola, mnémoniques en minuscules, « move.w ($10,A0), D0 »),
//  plus les formes Motorola usuelles :
//
//    Dn  An  SP  (An)  (An)+  -(An)  (d,An)  d(An)  (d,An,Xn[.w|.l][*s])  d(An,Xn)
//    $1234.w  $12345678.l  expr (absolu long)  #expr
//    (d,PC)  (d,PC,Xn) : d est le DÉPLACEMENT, comme l'affiche le désassembleur ;
//    cible(PC)  cible(PC,Xn) : la cible ABSOLUE, le déplacement est calculé.
//    Branchements (Bcc, BRA, BSR, DBcc) : la cible absolue ; .s ou .w imposent la
//    taille, sinon la forme courte quand elle tient.
//    dc.b, dc.w, dc.l : des valeurs. Un « ; » commence un commentaire.
//
//  Nombres : $hex, %binaire, 0xhex, décimal nu (convention Motorola), symboles
//  chargés et sommes (core/DebugExpr en mode décimal). Taille absente : .w.
//
//  COUVERT : le jeu du 68000 (MC68000 User's Manual, M68000PM/AD rév. 1, chap. 4 et
//  tableaux 8-1 à 8-3 [B]) dans tous ses modes d'adressage. PAS COUVERT : les
//  instructions et modes du 68010 et suivants (MOVEC, MOVES, RTD, BKPT, CAS, bitfields,
//  MULx.L, DIVx.L, EXTB, TRAPcc, adressage indexé complet et indirect mémoire, échelle
//  ignorée hors du 68020 mais codée telle quelle), le FPU et la PMMU.
//  Logique pure, testée par neost-selftest (aller-retour avec le désassembleur).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace neost::m68kasm {

struct Result {
    bool ok = false;
    std::vector<uint8_t> bytes;    // gros-boutiste, prêts à écrire à `pc`
    std::string error;             // en anglais (interface)
};

using SymbolLookup = std::function<bool(const std::string&, uint32_t&)>;

// Assemble `line` pour l'adresse `pc`.
Result assemble(const std::string& line, uint32_t pc, const SymbolLookup& symbols = {});

}  // namespace neost::m68kasm
