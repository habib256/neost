// =============================================================================
//  KioskMenu.hpp — le menu plein écran de la borne (START manette ou F9).
//
//  Modèle « comme une vraie machine » : insérer une disquette n'est PAS un reboot,
//  REDÉMARRER est un bouton explicite. Le menu ne monte ni ne démonte rien lui-même
//  — il pose des requêtes dans App, la boucle les consomme (cf. App.hpp).
//
//  La table de touches est exportée parce que la NAVIGATION (flèches/manette) vit
//  dans la boucle, pas dans le dessin : c'est elle qui déplace la sélection d'une
//  ligne à l'autre du clavier virtuel.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>

struct App;

struct KioskKey { const char* label; uint8_t scancode; int kind; };
extern const KioskKey KIOSK_KEYS[];
inline constexpr int KIOSK_KEY_ROWS[][2] = { {0, 8}, {8, 18}, {18, 26} };
inline constexpr int KIOSK_KEY_ROWN = std::size(KIOSK_KEY_ROWS);

inline int kioskMoveKey(int index, bool up, bool down, bool left, bool right) {
    for (int r = 0; r < KIOSK_KEY_ROWN; ++r) {
        const auto& row = KIOSK_KEY_ROWS[r];
        if (index < row[0] || index >= row[1]) continue;
        if (up || down) {
            const auto& next = KIOSK_KEY_ROWS[(r + (down ? 1 : -1) + KIOSK_KEY_ROWN) % KIOSK_KEY_ROWN];
            return std::min(next[0] + index - row[0], next[1] - 1);
        }
        if (left || right) return std::clamp(index + (right ? 1 : -1), row[0], row[1] - 1);
        break;   // L1/R1 ne déplacent que la liste de jeux
    }
    return index;
}

// Scrutations : la liste des jeux, le navigateur de dossiers, ses raccourcis, et
// la purge des dossiers ROM disparus (true = la liste a changé → à persister).
void kioskScanDisks(App& A, const std::string& disksDir, const std::string& mounted);
void kioskScanBrowse(App& A, const std::string& dir);
bool kioskPruneRomDirs(App& A);
void kioskComputeShortcuts(App& A);

void drawKioskDiskMenu(App& A, const std::string& disksDir, const std::string& mounted);
