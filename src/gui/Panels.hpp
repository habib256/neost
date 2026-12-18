// =============================================================================
//  Panels — la liste unique des fenêtres de l'interface.
//
//  Le menu Window, la palette de commandes et les dispositions la lisent : une fenêtre ajoutée ici est partout.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <string>
#include <vector>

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
// « New memory view » / « New disassembly view » : ouvre la première vue supplémentaire
// fermée (gui/DebugWindows.cpp), partie de l'adresse de la vue principale. Faux si toutes le sont.
bool openExtraView(App& A, bool disasm);
void         showPanel(App& A, const char* id);       // ouvre et met au premier plan
void         applyPanelFocus(App& A);                 // après la soumission des fenêtres

// Dispositions prêtes : quelles fenêtres, et où.
struct Layout { const char* id; const char* icon; const char* label; const char* tip; };
const Layout* layouts(std::size_t& count);
void          applyLayout(App& A, const char* id);

// Dispositions personnelles (gui/UserLayouts) : la disposition de l'écran est gardée avant
// chaque disposition choisie (prête ou personnelle), « Previous layout » la remet. La pose
// est différée : applyPendingLayout, entre deux trames, AVANT NewFrame.
void startUserLayouts(App& A);                               // dossier et liste, une fois
const std::vector<std::string>& userLayoutNames(App& A);
void applyUserLayout(App& A, const std::string& name);
bool saveUserLayout(App& A, const std::string& name, std::string& err);
void deleteUserLayout(App& A, const std::string& name);
void previousLayout(App& A);
void applyPendingLayout(App& A);
void layoutMenuItems(App& A);                                // menu Window, sous les dispositions prêtes
void drawLayoutDialogs(App& A);                              // « Save layout as... »
