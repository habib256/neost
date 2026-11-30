// =============================================================================
//  HeatMapWindow.hpp — la fenêtre « Memory Heatmap » du débogueur (lot 3).
//
//  Qui touche quelle cellule de la mémoire, comment et quand, dessiné par
//  core/HeatMapView par-dessus l'enregistreur core/HeatMap. Cette fenêtre est
//  MINCE : toute règle de dessin ou de géométrie vit dans HeatMapView, avec son
//  test ; ici on ne fait que la boucle ImGui, les textures et les requêtes.
//
//  Cycle de vie (core/HeatSession.hpp) : la carte n'est attachée à la machine que
//  tant que la fenêtre est RÉELLEMENT dessinée. heatMapWindowSync, appelée à
//  chaque tour de boucle quel que soit le mode (bureau, borne, plein écran),
//  constate qu'elle ne l'a pas été et la détache — c'est ce qui capte la
//  fermeture, le repli, l'onglet caché et le passage en borne.
//
//  Les autres frontaux (headless, libretro, Android, web, borne seule) ne
//  compilent rien de ce fichier.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

struct App;
class Machine;

// L'état de la fenêtre (carte, textures, vue). Possédé par App (cf. App::heatWin),
// déclaré APRÈS la machine : détruit avant elle, il la détache en mourant.
struct HeatWindow;
struct HeatWindowDeleter { void operator()(HeatWindow* w) const; };

// Dessine la fenêtre si A.showHeat (appelée à chaque trame du bureau).
void drawHeatMapWindow(App& A, Machine& machine);
// Une fois par tour de boucle, APRÈS tout le dessin ImGui : attache ou détache selon
// que la fenêtre a été dessinée, et rejoue le script de harnais (--heat-at).
void heatMapWindowSync(App& A);
// Arrêt du GUI (contexte GL encore vivant) : détache, libère carte et textures.
void heatMapWindowShutdown(App& A);
// Option --heat-at N CMD : valide la commande avant d'ouvrir la moindre fenêtre.
bool heatMapScriptCommandValid(const char* cmd);
// Run piloté (--heat-at présent), après l'installation des rappels GLFW d'ImGui :
// coupe les entrées physiques, presse-papiers en mémoire, disposition simulée,
// crochets de recherche des éléments ImGui (gui/HeatMapHarness.cpp).
void heatHarnessInstall(App& A);
// Appelée par onKey (InputCallbacks.cpp) pour une touche pressée ou répétée, hors
// saisie ImGui et hors capture de la souris : vrai si la touche est un raccourci de
// la carte de chaleur dans l'état courant (pointeur sur la carte ; Ctrl+G fenêtre
// survolée ou focalisée). Elle est alors mise dans App::heatKeyQueue et NE va PAS au
// ST. Faux : la touche suit son chemin habituel. Une touche imprimable est reconnue
// par le CARACTÈRE que lui donne la disposition hôte (stkeys::hostKeyName, d'où
// `scancode`), pas par sa position QWERTY : « + », « − », C et G marchent en AZERTY.
bool heatMapClaimsKey(App& A, int key, int scancode, int action, int mods);
