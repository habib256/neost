// =============================================================================
//  InfoWindows — accueil, messages, ROMs, niveaux d'émulation, raccourcis, à propos, remerciements, palette de commandes.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <functional>
#include <string>
#include <vector>

struct App;
struct ConfigUi;

void drawRomsWindow(App& A, ConfigUi& ui);
void drawLevelsWindow(App& A, ConfigUi& ui);
void drawShortcutsWindow(App& A);
void drawAboutWindow(App& A);
void drawThanksWindow(App& A);
void drawWelcomeWindow(App& A, ConfigUi& ui);
void drawMessagesWindow(App& A);
void drawRewindWindow(App& A, ConfigUi& ui);      // frise : pose A.rewindTo
void collectMessages(App& A);                    // une fois par trame : A.stateMsg → journal
void drawMessageToasts(App& A, float bottom);    // empilés vers le haut depuis `bottom`

// Une action de la palette. `keys` : raccourci affiché ; `checked` : réglage actif.
struct UiCommand {
    std::string group, label, keys;
    std::function<void()> run;
    bool enabled = true, checked = false;
};
void drawCommandPalette(App& A, const std::vector<UiCommand>& commands);
