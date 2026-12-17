// =============================================================================
//  EnvGate.cpp — porte des variables d'environnement du module libretro (cf.
//  util/Env.hpp) : les verrous NEOST_* du cœur sont ignorés, pour que le netplay, le
//  retour arrière et les états ne dépendent pas de l'environnement du frontend.
//  NEOST_LIBRETRO_ENV=1 les rend (bancs, débogage du module).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "util/Env.hpp"

#include <cstdlib>
#include <cstring>

const char* neost::env::get(const char* name) {
    static const bool allowed = [] {
        const char* v = std::getenv("NEOST_LIBRETRO_ENV");
        return v && v[0] == '1' && v[1] == '\0';
    }();
    if (!allowed && std::strncmp(name, "NEOST_", 6) == 0) return nullptr;
    return std::getenv(name);
}
