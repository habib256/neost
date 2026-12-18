// Débogueur du bureau, logique pure : touches (gui/DebuggerKeys.hpp).
#include "gui/DebuggerKeys.hpp"

#include <cstdio>
#include <cstring>

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[debugger] FAIL: %s\n", what); }
}

void testKeys() {
    using neost::dbgkeys::Action;
    using neost::dbgkeys::Key;
    using neost::dbgkeys::Mods;
    using neost::dbgkeys::actionFor;
    const Mods none{}, ctrl{true, false, false}, shift{false, true, false}, alt{false, false, true};
    const Mods ctrlAlt{true, false, true};
    check(actionFor(Key::Space, none) == Action::StepInto, "Espace = pas");
    check(actionFor(Key::F7, none) == Action::StepInto, "F7 = pas");
    check(actionFor(Key::Space, ctrl) == Action::StepOver, "Ctrl+Espace = par-dessus");
    check(actionFor(Key::F8, none) == Action::StepOver, "F8 = par-dessus");
    check(actionFor(Key::Space, shift) == Action::StepOut, "Maj+Espace = sortie");
    check(actionFor(Key::F5, none) == Action::RunToCursor, "F5 = jusqu'au curseur");
    check(actionFor(Key::Down, ctrl) == Action::RunToCursor, "Ctrl+Bas = jusqu'au curseur");
    check(actionFor(Key::Down, none) == Action::CursorDown && actionFor(Key::Up, none) == Action::CursorUp, "fleches = curseur");
    check(actionFor(Key::Tab, none) == Action::BackToPc, "Tab = retour au PC");
    check(actionFor(Key::PageUp, none) == Action::PageUp && actionFor(Key::PageDown, none) == Action::PageDown, "pages");
    check(actionFor(Key::G, ctrl) == Action::GoTo && actionFor(Key::G, none) == Action::None, "Ctrl+G seul = Go to");
    // Ctrl+Alt+F5 / F7 : états de la machine, jamais le débogueur.
    check(actionFor(Key::F5, ctrlAlt) == Action::None && actionFor(Key::F7, ctrlAlt) == Action::None,
          "Ctrl+Alt+F5/F7 restent aux etats");
    check(actionFor(Key::Space, alt) == Action::None, "Alt+Espace : rien");
    std::size_t n = 0;
    const auto* b = neost::dbgkeys::bindings(n);
    check(n == 8 && b[0].keys && std::strstr(b[0].keys, "Space"), "aide des raccourcis");
    for (int a = int(Action::StepInto); a <= int(Action::GoTo); ++a)
        check(neost::dbgkeys::keysFor(Action(a))[0] != '\0', "chaque action a son texte de touche");
}

}  // namespace

int testDebuggerLogic() {
    testKeys();
    std::printf("[debugger] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
