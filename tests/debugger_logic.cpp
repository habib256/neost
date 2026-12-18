// Débogueur du bureau, logique pure : touches (gui/DebuggerKeys.hpp) et position du
// faisceau (core/BeamPos.hpp, Machine::beamPosition), lue sans toucher au timing.
#include "core/BeamPos.hpp"
#include "core/Machine.hpp"
#include "gui/DebuggerKeys.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>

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
    check(actionFor(Key::Right, none) == Action::Follow && actionFor(Key::Left, none) == Action::FollowBack
              && actionFor(Key::Left, shift) == Action::Caller && actionFor(Key::Right, shift) == Action::None,
          "Droite suit, Gauche revient, Maj+Gauche l'appelant");
    check(actionFor(Key::A, none) == Action::Assemble && actionFor(Key::A, ctrl) == Action::None, "A = assembler");
    check(actionFor(Key::F7, shift) == Action::StepBack && actionFor(Key::Space, Mods{true, true, false}) == Action::StepBack,
          "Maj+F7 et Ctrl+Maj+Espace = pas en arriere");
    check(n == 13 && b[0].keys && std::strstr(b[0].keys, "Space"), "aide des raccourcis");
    for (int a = int(Action::StepInto); a <= int(Action::StepBack); ++a)
        check(neost::dbgkeys::keysFor(Action(a))[0] != '\0', "chaque action a son texte de touche");
}

void testZones() {
    neost::BeamPosition b;
    b.valid = b.hasCycle = true;
    b.cyclesPerLine = 512; b.linesPerFrame = 313;
    b.firstDisplayLine = 63; b.displayLines = 200; b.deStart = 56; b.deEnd = 376;
    b.line = 100; b.cycle = 200;
    check(neost::beamZone(b) == neost::BeamZone::Display, "ligne 100 cycle 200 : affichee");
    b.cycle = 400;
    check(neost::beamZone(b) == neost::BeamZone::Horizontal, "cycle 400 : bordure droite");
    b.cycle = 20;
    check(neost::beamZone(b) == neost::BeamZone::Horizontal, "cycle 20 : bordure gauche");
    b.line = 10;
    check(neost::beamZone(b) == neost::BeamZone::Vertical, "ligne 10 : bordure haute");
    b.line = 263;
    check(neost::beamZone(b) == neost::BeamZone::Vertical, "ligne 263 : bordure basse");
    b.valid = false;
    check(neost::beamZone(b) == neost::BeamZone::Unknown, "pas de trame : rien");
}

void testMachineBeam() {
    if (!std::filesystem::exists("roms/etos192uk.img") || !std::filesystem::exists("roms/etos512uk.img")) {
        check(false, "ROM EmuTOS absentes");
        return;
    }
    {
        auto m = std::make_unique<Machine>(1u << 20, CpuCore::Moira, MachineType::St);
        m->bus.loadTos("roms/etos192uk.img");
        m->reset();
        check(!m->beamPosition().valid, "avant la premiere trame : pas de faisceau");
        for (int i = 0; i < 30; ++i) m->runFrame();
        neost::BeamPosition b = m->beamPosition();
        check(b.valid && b.hasCycle && b.frames == 30, "ST : 30 trames finies");
        check(b.cyclesPerLine == 512 && b.linesPerFrame == 313, "ST 50 Hz : 313 lignes de 512 cycles");
        // Entre deux trames : début de la suivante. Puis le faisceau suit l'horloge, au cycle près.
        const int64_t t0 = m->sched.now() - (int64_t(b.line) * b.cyclesPerLine + b.cycle);
        check(b.line == 0, "entre deux trames : ligne 0");
        bool exact = true;
        for (int i = 0; i < 4000 && m->beamPosition().frames == 30; ++i) {
            m->stepInstruction();
            const neost::BeamPosition s = m->beamPosition();
            if (s.frames != 30) break;
            exact = exact && int64_t(s.line) * s.cyclesPerLine + s.cycle == m->sched.now() - t0;
        }
        const neost::BeamPosition after = m->beamPosition();
        check(exact, "pas a pas : ligne x 512 + cycle = horloge - debut de trame");
        check(after.line > 0, "le faisceau a avance de quelques lignes");
        check(b.drawnRows == -1, "trame finie : tout le tampon est a jour");
        // Lignes actives décodées à la fin de leur Display-Enable : au plus celles que le
        // faisceau a dépassées depuis la première ligne affichée.
        const int passed = std::max(0, after.line - after.firstDisplayLine + (after.cycle >= after.deEnd ? 1 : 0));
        if (after.drawnRows != m->shifter.activeTop() + passed)
            std::fprintf(stderr, "[debugger] drawnRows=%d activeTop=%d line=%d cycle=%d\n", after.drawnRows,
                         m->shifter.activeTop(), after.line, after.cycle);
        check(after.drawnRows == m->shifter.activeTop() + passed,
              "lignes tracees = bordure haute + lignes affichees que le faisceau a passees");
        // Composition : lignes tracées de la trame en cours, le reste de la précédente.
        const uint32_t cur[6] = {1, 1, 2, 2, 3, 3}, last[6] = {7, 7, 8, 8, 9, 9};
        uint32_t out[6] = {};
        check(neost::composeInProgress(cur, last, 2, 3, 1, out) && out[0] == 1 && out[1] == 1 && out[2] == 8 && out[5] == 9,
              "composition : une ligne de la trame en cours, deux de la precedente");
        check(!neost::composeInProgress(cur, last, 2, 3, -1, out), "trame finie : pas de composition");
    }
    {
        auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Falcon);
        m->bus.loadTos("roms/etos512uk.img");
        m->reset();
        for (int i = 0; i < 20; ++i) m->runFrame();
        for (int i = 0; i < 3000; ++i) m->stepInstruction();
        const neost::BeamPosition b = m->beamPosition();
        check(b.valid && !b.hasCycle, "Falcon : la ligne seulement, pas de cycle");
        check(b.line >= 0 && b.line < b.linesPerFrame, "Falcon : ligne dans la trame");
        check(b.frames >= 20, "Falcon : trames comptees");
    }
}
}  // namespace

int testDebuggerLogic() {
    testKeys();
    testZones();
    testMachineBeam();
    std::printf("[debugger] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
