// =============================================================================
//  DockLayout.hpp — ancrage des fenêtres + taille de la fenêtre hôte.
//
//  Les fenêtres de debug deviennent des ONGLETS d'une disposition persistante au
//  lieu d'une pile qui se recouvre. Exige la branche `docking` de Dear ImGui
//  (IMGUI_HAS_DOCK) ; le code compile tel quel avec la branche master.
//
//  La taille de la fenêtre HÔTE (qui n'est pas une fenêtre ImGui) voyage dans le
//  même imgui.ini, via un gestionnaire de réglages personnalisé.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

struct App;

// À poser AVANT le premier NewFrame (qui charge imgui.ini et applique la taille relue).
void registerWindowSettings(App& A);
// Sème la disposition d'ancrage (une fois, ou sur demande de réinitialisation).
void applyDockLayout(App& A);
// Pose le dockspace sur la zone de travail du viewport. visible=false → nœud vide.
void renderDockSpace(App& A, bool visible);

// Onglets au premier plan, à travers le plein écran. En plein écran aucune fenêtre n'est
// soumise à ImGui ; au retour elles réapparaissent toutes à la même trame, et dans chaque
// groupe d'onglets la dernière soumise prend le premier plan (la carte de chaleur passait
// devant l'écran du ST). rememberFrontTabs note, à l'entrée, l'onglet visible de chaque
// groupe et la fenêtre qui avait le clavier ; restoreFrontTabs les remet une fois les
// fenêtres revenues (appelé à chaque trame du bureau, après leur soumission).
void rememberFrontTabs(App& A);
void restoreFrontTabs(App& A);
