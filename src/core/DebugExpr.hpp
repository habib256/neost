// =============================================================================
//  DebugExpr.hpp — expressions d'adresse et de valeur du débogueur du bureau.
//
//  Saisies acceptées partout où le débogueur attend une valeur : édition d'un
//  registre, adresse suivie par une vue mémoire ou de désassemblage.
//
//    expr  := ['-'] terme (('+' | '-') terme)*
//    terme := '(' expr ')' | '[' expr ']' | atome
//    atome := $HEX | 0xHEX | #DÉCIMAL | %BINAIRE | registre | symbole | HEX
//
//  `[expr]` lit le long (gros-boutiste) à l'adresse calculée, sans effet de bord
//  (lecteur fourni par l'appelant) : « [a7] » est l'adresse de retour d'un BSR.
//  Un mot nu se lit dans cet ordre : registre (d0-d7, a0-a7, sp, pc, sr, usp, ssp),
//  symbole chargé, puis hexadécimal. « a0 » est donc le registre, « $a0 » l'adresse.
//  Calcul sur 32 bits, modulo 2^32. Logique pure, testée par neost-selftest
//  (tests/debugger_tools_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace neost::dbgexpr {

struct Context {
    // Nom → valeur ; nom en minuscules pour les registres, tel que tapé pour un symbole.
    std::function<bool(const std::string&, uint32_t&)> reg;
    std::function<bool(const std::string&, uint32_t&)> symbol;
    // Long à une adresse, sans effet de bord ; absent : « [..] » est refusé.
    std::function<bool(uint32_t, uint32_t&)> readLong;
    // Convention Motorola (assembleur) : chiffres nus en DÉCIMAL et un mot qui n'est ni
    // registre ni symbole est une erreur. Faux (débogueur) : hexadécimal nu.
    bool decimal = false;
};

// Faux, avec la raison en anglais (interface), si la saisie est mal formée.
bool eval(const std::string& text, const Context& ctx, uint32_t& out, std::string* err = nullptr);

// Index d'un nom de registre du 68000 : 0-7 D0-D7, 8-15 A0-A7 (sp = 15), 16 PC, 17 SR,
// 18 USP, 19 SSP ; -1 sinon. Insensible à la casse.
int registerIndex(const std::string& name);

}  // namespace neost::dbgexpr
