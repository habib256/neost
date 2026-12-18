// StepBack — voir StepBack.hpp.
#include "core/StepBack.hpp"


#include "core/Machine.hpp"
#include "core/Rewind.hpp"

namespace {
struct Position {
    int64_t clock = 0;
    uint32_t pc = 0;
    bool operator==(const Position& o) const { return clock == o.clock && pc == o.pc; }
};
// Ce que le programme voit : état architectural du CPU (registres, PC, file, horloge du
// bus) et toute la RAM (ST-RAM, TT-RAM ou RAM rapide). Le reste de l'état sauvegardé
// n'est pas comparé : sur le bureau, la synthèse du son avance au rythme de l'anneau de
// l'hôte (Audio::produceFrame), que le rejeu ne refait pas.
uint64_t programHash(Machine& m) {
    uint64_t hm = 0, hc = 0;
    if (!m.archHash(hm, hc)) return 0;
    uint64_t h = hc ^ 14695981039346656037ull;
    for (const std::vector<uint8_t>* v : {&m.bus.ram, &m.bus.ttRam})
        for (uint8_t b : *v) { h ^= b; h *= 1099511628211ull; }
    return h;
}

Position where(const Machine& m) {
    const Cpu68k::ArchState s = m.cpu.archState();
    return {s.busClock, s.pc0};
}
}  // namespace

bool StepBack::anchor(Machine& m) {
    Anchor a;
    if (!m.saveState(a.state)) return false;
    const Position p = where(m);
    a.clock = p.clock;
    a.pc = p.pc;
    // Même point qu'au sommet (pause reprise sans avancer) : inutile de le garder deux fois.
    if (!anchors_.empty() && anchors_.back().clock == a.clock && anchors_.back().pc == a.pc) return true;
    bytes_ += a.state.size();
    anchors_.push_back(std::move(a));
    while (bytes_ > kBudget && anchors_.size() > 1) {
        bytes_ -= anchors_.front().state.size();
        anchors_.pop_front();
    }
    return true;
}

bool StepBack::stepBack(Machine& m, std::string* why, uint64_t* replayed,
                        const std::function<void(Machine&)>& settle) {
    auto fail = [&](const std::string& reason) {
        if (why) *why = reason;
        return false;
    };
    if (replayed) *replayed = 0;
    if (const char* reason = Rewind::blocker(m)) return fail(std::string("Step Back is off: ") + reason);
    if (m.parkedInInstruction()) return fail("Not during a long blitter transfer (use Step Frame)");
    if (m.cpu.halted()) return fail("The CPU is halted");
    const Position now = where(m);
    // Les ancrages au même point que le présent (repris puis arrêtés sans avancer) ne servent pas.
    while (!anchors_.empty() && anchors_.back().clock == now.clock && anchors_.back().pc == now.pc) {
        bytes_ -= anchors_.back().state.size();
        anchors_.pop_back();
    }
    if (anchors_.empty())
        return fail("Nothing to step back to: the machine has not been paused or stepped before this point");
    std::vector<uint8_t> present;
    uint64_t hm = 0;
    if (!m.saveState(present)) return fail("Cannot save the present state");
    if (settle) settle(m);
    hm = programHash(m);
    if (!hm) { m.loadState(present.data(), present.size()); return fail("Cannot save the present state"); }
    auto restorePresent = [&] { m.loadState(present.data(), present.size()); };
    const Anchor& a = anchors_.back();
    if (a.clock > now.clock) return fail("The last pause is later than this point");
    // 1. Rejeu depuis l'ancrage jusqu'au présent, compté.
    if (!m.loadState(a.state.data(), a.state.size())) {
        restorePresent();
        return fail("The saved point was refused: " + m.lastStateError());
    }
    uint64_t k = 0;
    while (!(where(m) == now)) {
        if (where(m).clock > now.clock || k >= kMaxReplay) {
            restorePresent();
            return fail(k >= kMaxReplay ? "Too far from the last pause to replay (over 4 million instructions)"
                                        : "Replay diverged (host input or a real-time device acted since the last "
                                          "pause): the stop was never reached again");
        }
        m.stepInstruction();
        ++k;
    }
    if (settle) settle(m);
    if (programHash(m) != hm) {
        restorePresent();
        return fail("Replay diverged (host input or a real-time device acted since the last pause): "
                    "same place, different registers or memory");
    }
    // 2. Le point d'une instruction avant.
    if (!m.loadState(a.state.data(), a.state.size())) {
        restorePresent();
        return fail("The saved point was refused: " + m.lastStateError());
    }
    for (uint64_t i = 0; i + 1 < k; ++i) m.stepInstruction();
    if (settle && k > 1) settle(m);
    if (k == 1) {                                  // l'ancrage était le point voulu
        bytes_ -= anchors_.back().state.size();
        anchors_.pop_back();
    }
    if (replayed) *replayed = 2 * k - 1;
    return true;
}
