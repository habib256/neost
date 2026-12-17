// =============================================================================
//  Env.cpp — porte des variables d'environnement, définition des exécutables
//  (cf. Env.hpp). ⚠ Rien d'autre dans ce fichier : le module libretro la remplace.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Env.hpp"

#include <cstdlib>

const char* neost::env::get(const char* name) { return std::getenv(name); }
