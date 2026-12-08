// =============================================================================
//  KeyboardWindow.hpp — Fenêtre « Keyboard » : le clavier du ST dessiné depuis la
//  table de gui/StKeyboardLayout, une touche cliquable par scancode IKBD (appui
//  tant que le bouton de la souris est tenu ; Shift/Control/Alternate sont
//  COLLANTS : un clic les arme, ils retombent après la touche suivante ou sur un
//  second clic).
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
class Machine;

// Dessine la fenêtre (ImGui::Begin/End inclus). `open` = drapeau de visibilité.
void drawKeyboardWindow(bool* open, Machine& machine);
// Relâche tout ce que la fenêtre tient (touche enfoncée, modificateurs armés) —
// à appeler quand elle n'est plus dessinée (menu, fermeture, bascule kiosk), sinon
// le ST garde un « make » sans « break ». Sans effet si rien n'est tenu.
void keyboardWindowReleaseAll(Machine& machine);
