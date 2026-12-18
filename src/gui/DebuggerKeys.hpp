// =============================================================================
//  DebuggerKeys.hpp — les touches du débogueur, quand SA fenêtre a le focus.
//
//  Une seule table : la fenêtre (DebugWindows.cpp) y lit l'action d'une touche, les
//  infobulles et l'aide des raccourcis (HelpWindows.cpp) y lisent leur texte. Hors du
//  débogueur, ces touches vont à l'Atari comme avant (InputCallbacks.cpp : la fenêtre
//  focalisée demande le clavier par SetNextFrameWantCaptureKeyboard, rien d'autre).
//  Logique pure, sans ImGui : testée par neost-selftest (tests/debugger_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>

namespace neost::dbgkeys {

enum class Key { Space, F5, F7, F8, Tab, Up, Down, PageUp, PageDown, G, Left, Right, A };
enum class Action {
    None, StepInto, StepOver, StepOut, RunToCursor, BackToPc,
    CursorUp, CursorDown, PageUp, PageDown, GoTo,
    Follow, FollowBack, Caller, Assemble, StepBack,
};

// `ctrl` : Ctrl, ou Cmd sur un Mac (ImGui échange les deux, io.ConfigMacOSXBehaviors).
struct Mods {
    bool ctrl = false, shift = false, alt = false;
};

inline Action actionFor(Key k, Mods m) {
    if (m.alt) return Action::None;                 // Ctrl+Alt+F5/F7 : états de la machine
    const bool plain = !m.ctrl && !m.shift;
    switch (k) {
        case Key::Space:
            if (m.ctrl && m.shift) return Action::StepBack;
            return m.shift ? Action::StepOut : m.ctrl ? Action::StepOver : Action::StepInto;
        case Key::F7:       return plain ? Action::StepInto : m.shift && !m.ctrl ? Action::StepBack : Action::None;
        case Key::F8:       return plain ? Action::StepOver : Action::None;
        case Key::F5:       return plain ? Action::RunToCursor : Action::None;
        case Key::Down:     return m.ctrl && !m.shift ? Action::RunToCursor : plain ? Action::CursorDown : Action::None;
        case Key::Up:       return plain ? Action::CursorUp : Action::None;
        case Key::Tab:      return plain ? Action::BackToPc : Action::None;
        case Key::PageUp:   return plain ? Action::PageUp : Action::None;
        case Key::PageDown: return plain ? Action::PageDown : Action::None;
        case Key::G:        return m.ctrl && !m.shift ? Action::GoTo : Action::None;
        case Key::Right:    return plain ? Action::Follow : Action::None;
        case Key::Left:     return plain ? Action::FollowBack : m.shift && !m.ctrl ? Action::Caller : Action::None;
        case Key::A:        return plain ? Action::Assemble : Action::None;
    }
    return Action::None;
}

// Ce qu'on affiche : infobulles des boutons et aide des raccourcis.
inline const char* keysFor(Action a) {
    switch (a) {
        case Action::StepInto:    return "Space or F7";
        case Action::StepOver:    return "Ctrl+Space or F8";
        case Action::StepOut:     return "Shift+Space";
        case Action::RunToCursor: return "F5 or Ctrl+Down";
        case Action::BackToPc:    return "Tab";
        case Action::CursorUp:    return "Up";
        case Action::CursorDown:  return "Down";
        case Action::PageUp:      return "Page Up";
        case Action::PageDown:    return "Page Down";
        case Action::GoTo:        return "Ctrl+G";
        case Action::Follow:      return "Right";
        case Action::FollowBack:  return "Left";
        case Action::Caller:      return "Shift+Left";
        case Action::Assemble:    return "A";
        case Action::StepBack:    return "Shift+F7 or Ctrl+Shift+Space";
        default:                  return "";
    }
}

struct Binding {
    const char* keys;
    const char* what;
};
// Aide des raccourcis, dans l'ordre d'usage.
inline const Binding* bindings(std::size_t& n) {
    static constexpr Binding k[] = {
        {"Space, F7", "step one instruction"},
        {"Ctrl+Space, F8", "step over a BSR or JSR"},
        {"Shift+Space", "step out of the subroutine"},
        {"Shift+F7, Ctrl+Shift+Space", "step back one instruction"},
        {"F5, Ctrl+Down", "run to the selected line"},
        {"Tab", "back to the program counter"},
        {"Up, Down", "select the line above or below"},
        {"Page Up, Down", "a screenful; the wheel scrolls line by line"},
        {"Ctrl+G", "go to an address or a symbol"},
        {"Right", "follow the jump, call or operand of the selected line"},
        {"Left", "back to where Right came from"},
        {"Shift+Left", "the caller: return address on top of the stack"},
        {"A", "assemble a 68000 line at the selected line (paused)"},
    };
    n = sizeof k / sizeof k[0];
    return k;
}

}  // namespace neost::dbgkeys
