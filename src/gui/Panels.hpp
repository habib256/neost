// =============================================================================
//  Panels — la liste unique des fenêtres de l'interface.
//
//  Le menu Window, la palette de commandes et les dispositions la lisent : une fenêtre ajoutée ici est partout.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>

#include "imgui.h"

struct App;

struct Panel {
    const char* id;
    const char* icon;
    const char* label;
    const char* group;         // titre dans le menu Window ; groupes contigus
    const char* window;        // titre ImGui, pour amener la fenêtre au premier plan
    const char* tip;
    bool App::* open;
};
const Panel* panels(std::size_t& count);
const Panel* findPanel(const char* id);
void         showPanel(App& A, const char* id);       // ouvre et met au premier plan
void         applyPanelFocus(App& A);                 // après la soumission des fenêtres

// Dispositions prêtes : quelles fenêtres, et où.
struct Layout { const char* id; const char* icon; const char* label; const char* tip; };
const Layout* layouts(std::size_t& count);
void          applyLayout(App& A, const char* id);
