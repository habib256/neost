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
#include "gui/HeatMapWindow.hpp"
#include "gui/StKeys.hpp"
#include "io/JoystickInput.hpp"

namespace {
App& A = app();          // les callbacks GLFW n'ont pas d'argument de contexte
neost::stkeys::DesktopKeyboard<GLFW_KEY_LAST + 1> keyboard;
neost::stkeys::KeyGate keyGate;

void sendKey(uint8_t sc, bool down) {
    if (!keyGate.keep(sc, down)) A.machine->keyEvent(sc, down);
}
}

void holdKeys() { keyGate.hold(); }
void releaseHeldKeys() {
    keyGate.release([](uint8_t sc, bool down) { A.machine->keyEvent(sc, down); });
}

void onScreenKey(Machine& machine, uint8_t scancode, bool down) {
    if (const uint8_t sc = keyboard.onScreen(scancode, down)) machine.keyEvent(sc, down);
}

bool mouseReachesSt() { return !A.port0Joystick && !A.kioskDiskMenu; }

void hostCursorPos(GLFWwindow* w, double* x, double* y) {
    if (A.heatHarness) { *x = A.harnessCursorX; *y = A.harnessCursorY; return; }
    glfwGetCursorPos(w, x, y);
}

bool hostButtonDown(GLFWwindow* w, int button) {
    if (A.heatHarness) return button >= 0 && button < 8 && (A.harnessButtons >> button) & 1;
    return glfwGetMouseButton(w, button) == GLFW_PRESS;
}

bool hostKeyDown(GLFWwindow* w, int key) {
    // Run piloté : clavier physique coupé ; les touches injectées passent par onKey.
    if (A.heatHarness) return false;
    return glfwGetKey(w, key) == GLFW_PRESS;
}

bool hostWindowFocused(GLFWwindow* w) {
    return A.heatHarness || glfwGetWindowAttrib(w, GLFW_FOCUSED) != 0;
}

void hostSetCursorMode(GLFWwindow* w, bool captured) {
    if (A.heatHarness) return;
    glfwSetInputMode(w, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(w, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
}

void onGlfwError(int code, const char* desc) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, desc);
}

// Callback bouton souris : ÉVÉNEMENTIEL (capte chaque transition, même un
// double-clic rapide qu'une scrutation par trame manquerait). Envoie un paquet
// IKBD sans mouvement portant l'état courant des boutons.
void onMouseButton(GLFWwindow* w, int button, int action, int /*mods*/) {
    // Le bouton central est un interrupteur hôte : il accroche/décroche la souris
    // sans envoyer de clic à l'Atari. La borne conserve son invariant de capture.
    // Hors capture, seulement au-dessus de l'écran ST ou hors de toute fenêtre
    // d'interface : le bouton central sert aussi à faire glisser la carte de chaleur,
    // et un glisser au milieu d'une fenêtre du débogueur capturait la souris dans le
    // ST (trouvé par le harnais --heat-at, 2026-11-29). « Au-dessus de l'écran ST » =
    // toute la fenêtre de l'écran, marges et ligne d'aide comprises (stWindowHovered),
    // pas seulement l'image : les bandes autour de l'image ne capturaient plus.
    if (action == GLFW_PRESS) A.ws.userInput = true;   // démarrage accéléré : la main revient au rythme réel
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        const bool overUi = ImGui::GetIO().WantCaptureMouse && !A.desktopPointer.hovered && !A.stWindowHovered;
        if (action == GLFW_PRESS && !A.kiosk && (A.mouseCaptured || !overUi)) A.mouseCaptureToggleReq = true;
        return;
    }
    if (!A.ikbd || !mouseReachesSt()) return;
    // Un clic sur l'image donne la souris à l'Atari. Ce clic-là ne lui est pas transmis.
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && A.cfg.clickCapture && !A.mouseCaptured && !A.desktopMouse
        && !A.kiosk && !A.fullscreen && !A.dbgPaused && A.hadFocus && A.desktopPointer.hovered) {
        A.mouseCaptureToggleReq = true;
        A.stateMsg = "The Atari has the mouse. Middle click or Ctrl+Alt+G takes it back.";
        A.stateMsgFrames = 240;
        return;
    }
    if (A.desktopMouse && !A.mouseCaptured && !A.kiosk) {
        if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) {
            double mx, my; hostCursorPos(w, &mx, &my);
            A.desktopPointer.button(button == GLFW_MOUSE_BUTTON_RIGHT, action == GLFW_PRESS, mx, my);
        }
        return;
    }
    if (!A.mouseCaptured) return;
    const bool l = hostButtonDown(w, GLFW_MOUSE_BUTTON_LEFT);
    const bool r = hostButtonDown(w, GLFW_MOUSE_BUTTON_RIGHT);
    if (A.dbgMouse) std::fprintf(stderr, "[mouse] button  L=%d R=%d\n", l, r);
    A.machine->mouseEvent(0, 0, l, r);
}

// Clavier : touche GLFW → scancode ST. Tables et keymap international extraits
// vers gui/StKeys (A21, 2026-08-27) — module PARTAGÉ avec le frontend web, qui
// vivait sur une copie amputée (pavé numérique, Undo, Help et pays TOS absents).

// Callback clavier GLFW → IKBD. Les touches Atari, dont Suppr et Échap, sont
// transmises au ST (beaucoup de jeux/applications s'en servent).
void onKey(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (!A.ikbd) return;
    if (action == GLFW_PRESS) A.ws.userInput = true;   // démarrage accéléré : la main revient au rythme réel
    static bool rewindChordHeld = false;
    // Le BREAK suit le MAKE de cette touche physique, même si le mode joystick,
    // le menu, le focus ou la disposition du clavier ont changé depuis l'appui.
    if (action == GLFW_RELEASE) {
        if (key == GLFW_KEY_R) rewindChordHeld = false;
        if (key >= 0 && key < int(sizeof A.heatKeyPressOwned)) A.heatKeyPressOwned[key] = 0;   // cf. heatMapClaimsKey
        if (const uint8_t sc = keyboard.physical(key, 0, false)) sendKey(sc, false);
        return;
    }
    const bool ctrlAlt = (mods & GLFW_MOD_CONTROL) && (mods & GLFW_MOD_ALT);
    if (key == GLFW_KEY_R && ctrlAlt && (action == GLFW_PRESS || rewindChordHeld)) {
        rewindChordHeld = true;
        A.rewindReq = true;
        return;
    }
    // Alt+Entrée : le plein écran de CETTE fenêtre, avant toute autre lecture de la touche
    // (carte de chaleur, fenêtres de l'interface, Atari). Une demande, jamais une bascule de
    // la demande : deux appuis entre deux trames ne s'annulent plus.
    // Accepter aussi l’état physique des deux touches Alt (Option sur Mac)
    // si le rappel Entrée ne porte pas le masque des modificateurs.
    if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) &&
        ((mods & GLFW_MOD_ALT) || (window && (hostKeyDown(window, GLFW_KEY_LEFT_ALT) ||
                                             hostKeyDown(window, GLFW_KEY_RIGHT_ALT))))) {
        if (action != GLFW_PRESS) return;
        if (neost::log::verbose()) std::fprintf(stderr, "[display] Alt+Enter received\n");
        if (A.kiosk && A.kioskDiskMenu) A.resumeAtariReq = true;
        else A.fullscreenToggleReq = true;
        return;
    }
    // Raccourcis de la carte de chaleur (pointeur sur la carte, ou Ctrl+G fenêtre
    // focalisée) : la touche est à elle SEULE, jamais aussi au ST. Pas pendant une
    // saisie ImGui (le champ la reçoit), ni souris capturée (on « est dans » le ST).
    if (!A.mouseCaptured && !ImGui::GetIO().WantCaptureKeyboard && heatMapClaimsKey(A, key, scancode, action, mods)) return;
    if (action != GLFW_PRESS) return;   // TOS gère la répétition des touches invitées.
    // Les touches de fonction seules passent au ST. Retenir les raccourcis
    // dès le callback pour recevoir aussi un appui bref entre deux trames.
    if (ctrlAlt) {
        switch (key) {
            case GLFW_KEY_0:
                if (A.kiosk || A.fullscreen) break;
                A.uiZoomResetReq = true;
                return;
            case GLFW_KEY_P: A.pauseToggleReq = true; return;
            case GLFW_KEY_K:
                if (A.kiosk || A.fullscreen) break;
                if (A.mouseCaptured) A.mouseCaptureToggleReq = true;   // il faut la souris et le clavier
                A.showPalette = !A.showPalette;
                return;
            case GLFW_KEY_S: A.screenshotReq = true; return;
            case GLFW_KEY_D: A.nextDiskReq = true; return;
            case GLFW_KEY_V:
                if (A.kiosk) break;
                A.recordReq = true;
                return;
            case GLFW_KEY_O:
                if (A.kiosk || A.fullscreen) break;
                A.openFileReq = 1;
                return;
            case GLFW_KEY_N:
                if (A.dbgPaused) A.dbgStepInstr = true;
                return;
            case GLFW_KEY_L: A.speedToggleReq = true; return;
            case GLFW_KEY_G:
                if (!A.kiosk) A.mouseCaptureToggleReq = true;
                return;
            case GLFW_KEY_F: A.kioskSwitchReq = A.kiosk ? 2 : 1; return;
            case GLFW_KEY_F5: A.saveStateReq = true; return;
            case GLFW_KEY_F7: A.loadStateReq = true; return;
            case GLFW_KEY_F9:
                if (A.kiosk) { A.kioskMenuToggleReq = true; return; }
                break;
            case GLFW_KEY_F10:
                if (A.kiosk) { A.kioskZoomToggleReq = true; return; }
                break;
        }
    }
    if (key == GLFW_KEY_F11) return;
    // On ne cède le clavier à ImGui (saisie d'un champ) QUE hors capture souris :
    // souris capturée = l'utilisateur « est dans » le ST, les touches (espace
    // inclus) doivent toujours l'atteindre, jamais être avalées par un widget
    // resté focalisé (sinon le clavier ST « se déconnecte »).
    if (!A.mouseCaptured && ImGui::GetIO().WantCaptureKeyboard) return;
    // Émulation joystick clavier active : les touches du joystick (flèches + Alt droit,
    // cf. stjoy::kbdBit) pilotent la manette et NE sont PAS transmises au clavier ST (sinon
    // double effet) ; elles sont scrutées par trame dans la boucle (cf. stjoy::compose).
    // L'appui est aussi latché : enfoncée et lâchée entre deux tours, la touche compte.
    if (A.kbdJoy && stjoy::kbdBit(key)) {
        if (action == GLFW_PRESS) A.kbdJoyPulse |= stjoy::kbdBit(key);
        return;
    }
    // Overlay kiosk de choix de disquette ouvert : le clavier pilote l'overlay
    // (flèches/Entrée/Échap), on ne transmet PAS le MAKE au ST. Les BREAK des
    // touches déjà tenues sont gérés plus haut → pas de touche « collée ».
    if (A.kioskDiskMenu) return;
    const uint8_t sc = neost::stkeys::scancodeFor(key, scancode);
    if (keyboard.physical(key, sc, true)) {
        sendKey(sc, true);
        ++A.stKeyMakes;
        if (key >= GLFW_KEY_RIGHT && key <= GLFW_KEY_UP) ++A.arrowPresses;
        A.stLastScancode = sc;
    }
}
