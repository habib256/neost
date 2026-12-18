// =============================================================================
//  DebugWindows.hpp — les fenêtres d'inspection (hexa, CPU, joystick, débogueur).
//
//  Elles LISENT la machine ; la seule qui écrive est le débogueur, et seulement
//  par des drapeaux (pause, pas-à-pas) que la boucle consomme à sa frontière de
//  trame — même discipline de requêtes que les pages de configuration.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "core/DebugExpr.hpp"

struct App;
struct GLFWwindow;
class Bus;
class Cpu68k;
class Machine;

// Écrit `bytes` en RAM à partir de `addr` (Bus::pokeRam8 par paint::BusMemory : ni ROM, ni
// cartouche, ni registre ; caches vidés). Tout ou rien ; faux avec la raison en anglais.
// Machine à l'arrêt : la file de prélecture du PC est relue si elle a changé.
bool writeDebugBytes(App& A, Machine& m, uint32_t addr, const std::vector<uint8_t>& bytes, std::string& why);
// Contexte des expressions du débogueur (core/DebugExpr) : registres, symboles, lectures.
neost::dbgexpr::Context debugExprContext(App& A, Machine& m);

// Vue mémoire : 16 lignes de 16 octets à partir d'une adresse CPU quelconque, lues
// SANS effet de bord (Bus::peekMapped8 : RAM, ROM, cartouche, TT-RAM) ; un trou ou
// un registre d'E/S s'affiche « -- », jamais lu.
void drawHexViewer(App& A, Bus& bus);
// Sauts depuis une autre fenêtre (carte de chaleur) : ouvrent la vue mémoire ou le
// désassembleur s'ils sont fermés, et les placent sur l'adresse CPU donnée.
void requestMemoryView(App& A, uint32_t addr);
void requestDisassembly(App& A, uint32_t addr);
// Titre de la fenêtre du CPU, nommée d'après le cœur : « CPU 68000 » ou, sur TT et
// Falcon, « CPU 68030###CPU 68000 ». ImHashStr repart à zéro au « ### » et ne hache que
// la suite : l'identifiant reste celui de « CPU 68000 » (ancrage, imgui.ini, DockLayout).
const char* cpuWindowTitle(const Machine& m);
// reqReset passe à true si le bouton RESET est cliqué.
void drawCpuState(App& A, Cpu68k& cpu, bool& reqReset);
void drawJoystickWindow(App& A, GLFWwindow* win, uint8_t lastJoy0, uint8_t lastJoy1);
void drawDebugger(App& A, Machine& machine);
// Vues supplémentaires (« Memory 2-4 », « Disassembly 2-4 ») : `i` de 0 à App::kExtraViews-1.
void drawExtraMemoryView(App& A, Machine& m, int i);
void drawExtraDisasmView(App& A, Machine& machine, int i);
// Profileur (ProfilerWindow.cpp) : fenêtre, départ (frames > 0 : ce nombre de trames, -1 :
// jusqu'à Stop) et arrêt (détache le compteur, valide l'instruction en attente).
void drawProfilerWindow(App& A, Machine& m);
void profilerStart(App& A, int frames);
void profilerStop(App& A, Machine& m);
// Fenêtre Watch : valeurs d'adresses ou de symboles, jamais d'arrêt (core/WatchList).
void drawWatchWindow(App& A, Machine& machine);
// Clic droit commun (ligne, opérande, octet, cellule de la carte de chaleur) : Break on
// execute/read/write, Add to Watch, posés dans la liste unique (App::breaks) et la
// fenêtre Watch. `rec`, s'il est donné, reçoit le libellé de chaque entrée dessinée
// (rectangle de l'élément courant : harnais de la carte de chaleur).
void breakMenu(App& A, Machine& machine, uint32_t addr, int size, bool code,
               const std::function<void(const std::string&)>& rec = {});
// Explorateur de bitmaps : la mémoire lue en plans ST (1, 2 ou 4), avec la palette
// courante, depuis une adresse quelconque. Lecture seule, sans effet de bord.
void drawBitmapExplorer(App& A, Machine& machine);
// Fenêtre « Chips » (ChipWindows.cpp) : une vue par puce, texte de core/DebugReport.
void drawChipsWindow(App& A, Machine& machine);
