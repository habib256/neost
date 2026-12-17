// =============================================================================
//  LogLevel.hpp — Niveau libretro d'une ligne des journaux du cœur.
//
//  Le cœur écrit ses journaux par neost::log::err, sans niveau : des diagnostics (TOS
//  chargé, réglages de l'USART du MFP, lecteur monté, programme lancé…) et, plus
//  rarement, un échec. Le module les rend à retro_log_printf : DEBUG par défaut, WARN
//  quand la ligne signale un échec. Un démarrage normal n'écrit ainsi en INFO que le
//  résumé du contenu (docs/LIBRETRO.md, « Règles de l'adaptateur »).
//
//  Fonction pure, testée par neost-selftest (tests/libretro_frontier_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <string>

namespace neost::lr {

// Valeurs de retro_log_level (libretro.h) : DEBUG 0, INFO 1, WARN 2, ERROR 3.
enum class CoreLogLevel : int { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// `previous` : niveau de la ligne précédente. Une ligne qui commence par une espace ou une
// tabulation continue la précédente (message sur plusieurs appels) et garde son niveau.
inline CoreLogLevel coreLogLevel(const char* text, CoreLogLevel previous) {
    if (!text || !*text) return previous;
    if (text[0] == ' ' || text[0] == '\t') return previous;
    std::string t(text);
    for (char& c : t)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');   // ASCII, sans la locale
    static constexpr const char* kWarn[] = {
        "error", "cannot", "can't", "could not", "failed", "rejected", "refused", "unable", "missing", "corrupt",
        "invalid", "not found", "halted", "warning", "ignored", "unknown", "truncated", "too large", "too many"};
    for (const char* w : kWarn)
        if (t.find(w) != std::string::npos) return CoreLogLevel::Warn;
    return CoreLogLevel::Debug;
}

}  // namespace neost::lr
