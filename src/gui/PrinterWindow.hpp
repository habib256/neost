// =============================================================================
//  PrinterWindow.hpp — fenêtre « Printer » : l'imprimante FX-80 et sa feuille.
//
//  Branche ou débranche l'imprimante (io/EscpPrinter, par Machine::setPrinterPages),
//  montre la feuille en cours d'impression et l'éjecte sur demande. Les feuilles
//  éjectées sont des PNG dans le dossier « printouts » voisin de neost.cfg.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>

struct App;
class Machine;

// Dossier des feuilles : « printouts » à côté de neost.cfg.
std::string printerPagesDefaultDir(const App& A);
// Applique A.printerOn à la machine (au démarrage, et quand la case change). Rend faux si
// le dossier des feuilles n'a pas pu être préparé ; l'imprimante reste alors débranchée.
bool printerApply(App& A, Machine& machine);
void drawPrinterWindow(App& A, Machine& machine);
