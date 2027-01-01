// ShifterInternal.hpp — outillage partagé par les unités du Shifter (Shifter.cpp, VideoGlue.cpp, VideoCounter.cpp,
// ShifterMixed.cpp). ⚠ Pas une API. Helpers `inline` : UNE définition, un verrou d'environnement se lit une seule fois.
// (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "util/Env.hpp"

// Verrou d'environnement booléen, MÊME règle partout : variable absente → défaut, sinon « 0 » (ou toute valeur nulle)
// = OFF. ⚠ Ne jamais tester la seule présence : NEOST_x=0 activerait ici ce que Machine.cpp désactive.
inline bool envFlag(const char* name, bool dflt) {
    const char* s = neost::env::get(name);
    return s ? (std::atoi(s) != 0) : dflt;
}

inline bool lineLenAttrEnv() {
    static const bool on = envFlag("NEOST_LINELEN_ATTR", true);   // défaut ON
    return on;
}

// Décalage de la lecture du compteur vidéo ($FF8205/07/09), calibré dans VideoCounter.cpp. NEOST_VC_OFF : A/B.
inline const int kVideoCounterReadOffsetCyc =
    -6 + [] { const char* s = neost::env::get("NEOST_VC_OFF"); return s ? std::atoi(s) : 0; }();

// Décalage de datation des écritures freq/res, cf. VideoGlue.cpp.
inline constexpr int kSyncWriteOffsetCyc = +2;

// Éclatement d'un octet de bitplane en 8 octets « 0 ou 1 », dans l'ordre d'affichage (bit 7 = pixel le plus à gauche
// = premier octet en mémoire). Construite par memcpy : même disposition mémoire quel que soit le boutisme de l'hôte,
// celle que decodeLineIndices recopie dans `idx`. 2 Ko.
namespace {
    struct SpreadTable {
        uint64_t v[256];
        SpreadTable() {
            for (int b = 0; b < 256; ++b) {
                uint8_t bytes[8];
                for (int k = 0; k < 8; ++k) bytes[k] = uint8_t((b >> (7 - k)) & 1);
                std::memcpy(&v[b], bytes, 8);
            }
        }
    };
    const SpreadTable g_spread;
    // Initialisé APRÈS g_spread (ordre garanti au sein d'une unité de compilation).
    const uint64_t* const kSpread = g_spread.v;
}
