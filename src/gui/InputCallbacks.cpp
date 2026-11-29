// =============================================================================
//  InputCallbacks.cpp — cf. InputCallbacks.hpp.
//
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/InputCallbacks.hpp"

#include <cstdio>

#include "imgui.h"

#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/StKeys.hpp"
#include "io/JoystickInput.hpp"

namespace {
App& A = app();          // les callbacks GLFW n'ont pas d'argument de contexte
neost::stkeys::DesktopKeyboard<GLFW_KEY_LAST + 1> keyboard;
}

void onScreenKey(Machine& machine, uint8_t scancode, bool down) {
    if (const uint8_t sc = keyboard.onScreen(scancode, down)) machine.keyEvent(sc, down);
}

bool mouseReachesSt() { return !A.port0Joystick && !A.kioskDiskMenu; }

void onGlfwError(int code, const char* desc) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, desc);
}

// Callback bouton souris : ÉVÉNEMENTIEL (capte chaque transition, même un
// double-clic rapide qu'une scrutation par trame manquerait). Envoie un paquet
// IKBD sans mouvement portant l'état courant des boutons.
void onMouseButton(GLFWwindow* w, int button, int action, int /*mods*/) {
    // Le bouton central est un interrupteur hôte : il accroche/décroche la souris
    // sans envoyer de clic à l'Atari. La borne conserve son invariant de capture.
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS && !A.kiosk) A.mouseCaptureToggleReq = true;
        return;
    }
    if (!A.ikbd || !mouseReachesSt()) return;
    if (A.desktopMouse && !A.mouseCaptured && !A.kiosk) {
        if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) {
            double mx, my; glfwGetCursorPos(w, &mx, &my);
            A.desktopPointer.button(button == GLFW_MOUSE_BUTTON_RIGHT, action == GLFW_PRESS, mx, my);
        }
        return;
    }
    if (!A.mouseCaptured) return;
    const bool l = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT)  == GLFW_PRESS;
    const bool r = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (A.dbgMouse) std::fprintf(stderr, "[mouse] button  L=%d R=%d\n", l, r);
    A.machine->mouseEvent(0, 0, l, r);
}

// Clavier : touche GLFW → scancode ST. Tables et keymap international extraits
// vers gui/StKeys (A21, 2026-08-27) — module PARTAGÉ avec le frontend web, qui
// vivait sur une copie amputée (pavé numérique, Undo, Help et pays TOS absents).

// Callback clavier GLFW → IKBD. Les touches Atari, dont Suppr et Échap, sont
// transmises au ST (beaucoup de jeux/applications s'en servent).
void onKey(GLFWwindow*, int key, int scancode, int action, int mods) {
    if (!A.ikbd) return;
    static bool rewindChordHeld = false;
    // Le BREAK suit le MAKE de cette touche physique, même si le mode joystick,
    // le menu, le focus ou la disposition du clavier ont changé depuis l'appui.
    if (action == GLFW_RELEASE) {
        if (key == GLFW_KEY_R) rewindChordHeld = false;
        if (const uint8_t sc = keyboard.physical(key, 0, false)) A.machine->keyEvent(sc, false);
        return;
    }
    const bool ctrlAlt = (mods & GLFW_MOD_CONTROL) && (mods & GLFW_MOD_ALT);
    if (key == GLFW_KEY_R && ctrlAlt && (action == GLFW_PRESS || rewindChordHeld)) {
        rewindChordHeld = true;
        A.rewindReq = true;
        return;
    }
    if (action != GLFW_PRESS) return;   // TOS gère la répétition des touches invitées.
    if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) && (mods & GLFW_MOD_ALT)) {
        if (A.kiosk && A.kioskDiskMenu) A.resumeAtariReq = true;
        else A.fullscreenToggleReq = !A.fullscreenToggleReq;
        return;
    }
    if (key == GLFW_KEY_G && ctrlAlt) {
        if (!A.kiosk) A.mouseCaptureToggleReq = true;
        return;
    }
    if (key == GLFW_KEY_F && ctrlAlt) {
        A.kioskSwitchReq = A.kiosk ? 2 : 1;
        return;
    }
    // F5/F7 sont mémorisées dès le callback pour capter aussi un appui bref
    // entre deux trames. F11 est réservé à la bascule du joystick clavier.
    if (key == GLFW_KEY_F5) { A.saveStateReq = true; return; }
    if (key == GLFW_KEY_F7) { A.loadStateReq = true; return; }
    if (key == GLFW_KEY_F11) return;
    // On ne cède le clavier à ImGui (saisie d'un champ) QUE hors capture souris :
    // souris capturée = l'utilisateur « est dans » le ST, les touches (espace
    // inclus) doivent toujours l'atteindre, jamais être avalées par un widget
    // resté focalisé (sinon le clavier ST « se déconnecte »).
    if (!A.mouseCaptured && ImGui::GetIO().WantCaptureKeyboard) return;
    // F9/F10 ouvrent le menu ou règlent le zoom en mode borne.
    if (A.kiosk && (key == GLFW_KEY_F9 || key == GLFW_KEY_F10)) return;
    // Émulation joystick clavier active : les touches du joystick (flèches + Alt droit,
    // cf. stjoy::kbdBit) pilotent la manette et NE sont PAS transmises au clavier ST (sinon
    // double effet) ; elles sont scrutées par trame dans la boucle (cf. stjoy::compose).
    if (A.kbdJoy && stjoy::kbdBit(key)) return;
    // Overlay kiosk de choix de disquette ouvert : le clavier pilote l'overlay
    // (flèches/Entrée/Échap), on ne transmet PAS le MAKE au ST. Les BREAK des
    // touches déjà tenues sont gérés plus haut → pas de touche « collée ».
    if (A.kioskDiskMenu) return;
    const uint8_t sc = neost::stkeys::scancodeFor(key, scancode);
    if (keyboard.physical(key, sc, true)) A.machine->keyEvent(sc, true);
}
