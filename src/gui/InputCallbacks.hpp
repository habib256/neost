// =============================================================================
//  InputCallbacks.hpp — les callbacks GLFW : clavier, souris, erreurs.
//
//  Signature IMPOSÉE par GLFW, donc sans paramètre où passer un contexte : ces
//  fonctions-là sont les seules du frontend à prendre l'état par app() plutôt
//  qu'en argument. C'est la raison d'être de l'instance unique (cf. App.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <cstdint>
#include <GLFW/glfw3.h>

class Machine;

// Signe des deltas souris → IKBD. Vérifié en headless (injection contrôlée) :
// paquet +dx = curseur à droite, paquet +dy = curseur vers le bas. GLFW donne
// les mêmes signes (origine en haut-gauche), donc identité sur les deux axes.
constexpr int MOUSE_X_SIGN = +1;
constexpr int MOUSE_Y_SIGN = +1;

// La souris hôte atteint-elle le ST ? Question posée par les DEUX chemins d'entrée
// souris — le mouvement (scruté par trame, dans la boucle) et les boutons (callback
// événementiel) — justement parce que leur divergence est ce qui a laissé les clics
// traverser un port 0 occupé par un joystick.
bool mouseReachesSt();

// État hôte lu directement (hors rappels) : la vraie souris, ou, pendant un run piloté
// par --heat-at (App::heatHarness), l'état injecté — un mouvement de la vraie souris
// ne doit rien changer au run. hostSetCursorMode ne capture pas le vrai pointeur
// pendant un run piloté (l'émulation de la capture reste, l'OS n'en voit rien).
void hostCursorPos(GLFWwindow* w, double* x, double* y);
bool hostButtonDown(GLFWwindow* w, int button);
// Touche tenue sur le clavier hôte (lecture directe, hors de onKey) ; toujours faux
// pendant un run piloté (--heat-at), dont les entrées physiques sont coupées.
bool hostKeyDown(GLFWwindow* w, int key);
bool hostWindowFocused(GLFWwindow* w);
void hostSetCursorMode(GLFWwindow* w, bool captured);

void onScreenKey(Machine& machine, uint8_t scancode, bool down);
// Retient les touches pendant qu'un instantané est en attente de reprise, puis les
// rend à la machine (bascule bureau ⇄ borne, cf. stkeys::KeyGate).
void holdKeys();
void releaseHeldKeys();
void onGlfwError(int code, const char* desc);
void onKey(GLFWwindow*, int key, int scancode, int action, int mods);
void onMouseButton(GLFWwindow* w, int button, int action, int mods);
