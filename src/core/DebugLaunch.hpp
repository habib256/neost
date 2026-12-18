// =============================================================================
//  DebugLaunch.hpp — démarrer le bureau sur une session de débogage : les règles
//  des options --break ADDR|SYMBOLE et --load ADDR:fichier.bin, sans fenêtre.
//
//  Cas d'usage : un codeur réassemble sa routine, relance NeoST sur son état
//  sauvegardé avec le binaire frais injecté en RAM, et s'arrête dessus :
//    neost --load-state scene.state --load 30000:routine.bin --break 30000 --stop
//
//  L'injection écrit en RAM seulement, par paint::Memory (Bus::pokeRam8 : ST-RAM telle
//  que la MMU la décode, TT-RAM, RAM rapide ; jamais ROM, cartouche ni registre), caches
//  du 68030 et du Mega STE vidés avant la première écriture (core/PaintModel, BusMemory).
//  Testé par neost-selftest (tests/debug_launch_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace neost::paint { class Memory; }

namespace neost::debuglaunch {

// Adresse hexadécimale : « $30000 », « 0x30000 » ou « 30000 ». Faux sur tout autre texte.
bool parseHex(const std::string& text, uint32_t& out);

// --load ADDR:fichier : ADDR avant le PREMIER « : » (un chemin Windows « C:\… » garde
// le sien), adresse hexadécimale ou symbole, résolue plus tard.
struct LoadSpec { std::string where; std::string path; };
bool parseLoadSpec(const std::string& text, LoadSpec& out, std::string& err);

// Adresse d'un --break ou d'un --load : « $… » ou « 0x… » est toujours une adresse ;
// sinon un symbole connu l'emporte sur une lecture hexadécimale (« add », « beef » sont
// aussi de l'hexadécimal) ; sinon l'hexadécimal. Faux : ni l'un ni l'autre.
using SymbolLookup = std::function<bool(const std::string&, uint32_t&)>;
bool resolveAddress(const std::string& text, const SymbolLookup& lookup, uint32_t& out);

// Écrit `bytes` à partir de `addr` ; s'arrête au premier octet refusé (hors RAM).
// Rend le nombre d'octets écrits.
std::size_t inject(neost::paint::Memory& mem, uint32_t addr, const std::vector<uint8_t>& bytes);

}  // namespace neost::debuglaunch
