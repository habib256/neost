// StepBack — voir StepBack.hpp.
#include "core/StepBack.hpp"

#include <cstring>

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

// Entrées posées par le frontend hors de l'état sauvegardé (cf. StepBack::Anchor).
struct Latch {
    uint8_t parJoy[2] = {0, 0};
    bool parAttached = false;
    uint32_t padButtons[2] = {0, 0};
    static Latch of(const Machine& m) {
        Latch l;
        l.parJoy[0] = m.parJoy_[0];
        l.parJoy[1] = m.parJoy_[1];
        l.parAttached = m.parJoyAttached_;
        l.padButtons[0] = m.bus.stePadButtons_[0];
        l.padButtons[1] = m.bus.stePadButtons_[1];
        return l;
    }
    void apply(Machine& m) const {
        Machine::HostInput in;
        in.kind = Machine::HostInput::Kind::ParallelJoysticks;
        in.on = parAttached;
        in.a = parJoy[0];
        in.b = parJoy[1];
        m.applyHostInput(in);
        m.bus.stePadButtons_[0] = padButtons[0];
        m.bus.stePadButtons_[1] = padButtons[1];
    }
};

// Un état tenu (joysticks, pads, adaptateur) reposé à l'identique au même point : un seul relevé.
bool sameHeld(const Machine::HostInput& a, const Machine::HostInput& b) {
    using K = Machine::HostInput::Kind;
    if (a.kind != b.kind || a.kind == K::Key || a.kind == K::Mouse) return false;
    return a.on == b.on && a.a == b.a && a.b == b.b && a.btnA == b.btnA && a.btnB == b.btnB
        && a.dx == b.dx && std::memcmp(&a.x, &b.x, sizeof a.x) == 0 && std::memcmp(&a.y, &b.y, sizeof a.y) == 0;
}
}  // namespace

void StepBack::record(Machine& m, const Machine::HostInput& in) {
    if (replaying_ || anchors_.empty()) return;
    Anchor& a = anchors_.back();
    const int64_t clock = m.cpu.busClockNow();
    if (!a.inputs.empty() && a.inputs.back().clock == clock && sameHeld(a.inputs.back().in, in)) return;
    a.inputs.push_back({clock, in});
    bytes_ += sizeof(Input);
    while (bytes_ > kBudget && anchors_.size() > 1) {
        bytes_ -= anchorBytes(anchors_.front());
        anchors_.pop_front();
    }
}

void StepBack::detach(Machine& m) {
    m.setInputTap({});
    m.setDiskUndo(false);
    clear();
}

bool StepBack::anchor(Machine& m) {
    // Relevé et journal branchés à chaque ancrage : la machine a pu être reconstruite.
    m.setInputTap([this, &m](const Machine::HostInput& in) { record(m, in); });
    m.setDiskUndo(true);
    Anchor a;
    const Position p = where(m);
    // Même point qu'au sommet (pause reprise sans avancer) : inutile de le garder deux fois.
    if (!anchors_.empty() && anchors_.back().clock == p.clock && anchors_.back().pc == p.pc) return true;
    if (!m.saveState(a.state)) return false;
    a.clock = p.clock;
    a.pc = p.pc;
    a.disk = m.diskUndoMark();
    const Latch l = Latch::of(m);
    std::memcpy(a.parJoy, l.parJoy, sizeof a.parJoy);
    a.parAttached = l.parAttached;
    std::memcpy(a.padButtons, l.padButtons, sizeof a.padButtons);
    bytes_ += anchorBytes(a);
    anchors_.push_back(std::move(a));
    while (bytes_ > kBudget && anchors_.size() > 1) {
        bytes_ -= anchorBytes(anchors_.front());
        anchors_.pop_front();
    }
    return true;
}

bool StepBack::loadAnchor(Machine& m, const Anchor& a, std::string* error) {
    if (!m.loadState(a.state.data(), a.state.size())) {
        if (error) *error = m.lastStateError();
        return false;
    }
    Latch l;
    std::memcpy(l.parJoy, a.parJoy, sizeof l.parJoy);
    l.parAttached = a.parAttached;
    std::memcpy(l.padButtons, a.padButtons, sizeof l.padButtons);
    l.apply(m);
    return true;
}

void StepBack::feed(Machine& m, const Anchor& a, std::size_t& next, int64_t upTo) {
    bool any = false;
    for (; next < a.inputs.size() && a.inputs[next].clock <= upTo; ++next) {
        m.applyHostInput(a.inputs[next].in);
        any = true;
    }
    if (any) m.cpu.updateIpl();   // comme le bureau une fois ses entrées posées (finishInputs)
}

bool StepBack::stepBack(Machine& m, std::string* why, uint64_t* replayed,
                        const std::function<void(Machine&)>& settle) {
    auto fail = [&](const std::string& reason) {
        if (why) *why = reason;
        return false;
    };
    if (replayed) *replayed = 0;
    if (m.parkedInInstruction()) return fail("Not during a long blitter transfer (use Step Frame)");
    if (m.cpu.halted()) return fail("The CPU is halted");
    const Position now = where(m);
    // Les ancrages au même point que le présent (repris puis arrêtés sans avancer) ne servent
    // pas ; leurs entrées, posées à ce point, reviennent à l'ancrage d'avant.
    while (!anchors_.empty() && anchors_.back().clock == now.clock && anchors_.back().pc == now.pc) {
        Anchor top = std::move(anchors_.back());
        bytes_ -= anchorBytes(top);
        anchors_.pop_back();
        if (!anchors_.empty() && !top.inputs.empty()) {
            auto& into = anchors_.back().inputs;
            into.insert(into.end(), top.inputs.begin(), top.inputs.end());
            bytes_ += top.inputs.size() * sizeof(Input);
        }
    }
    if (anchors_.empty())
        return fail("Nothing to step back to: the machine has not been paused or stepped before this point");
    std::vector<uint8_t> present;
    if (!m.saveState(present)) return fail("Cannot save the present state");
    const Latch presentLatch = Latch::of(m);
    auto restorePresent = [&] {
        m.loadState(present.data(), present.size());
        presentLatch.apply(m);
    };
    if (settle) settle(m);
    const uint64_t hm = programHash(m);
    if (!hm) { restorePresent(); return fail("Cannot save the present state"); }
    Anchor& a = anchors_.back();
    if (a.clock > now.clock) return fail("The last pause is later than this point");
    // 1. Rejeu depuis l'ancrage jusqu'au présent, compté, disques remis à l'ancrage.
    Machine::DiskKeep keep;
    std::string error;
    if (!m.diskRollback(a.disk, &keep, &error)) return fail("Not with this hard disk: " + error);
    if (!loadAnchor(m, a, &error)) {
        m.diskRestore(keep);
        restorePresent();
        return fail("The saved point was refused: " + error);
    }
    replaying_ = true;
    std::size_t next = 0;
    feed(m, a, next, where(m).clock);
    uint64_t k = 0;
    while (!(where(m) == now)) {
        if (where(m).clock > now.clock || k >= kMaxReplay) {
            replaying_ = false;
            m.diskRestore(keep);
            restorePresent();
            return fail(k >= kMaxReplay ? "Too far from the last pause to replay (over 4 million instructions)"
                                        : "Replay diverged (a real-time device acted since the last pause): "
                                          "the stop was never reached again");
        }
        m.stepInstruction();
        ++k;
        feed(m, a, next, where(m).clock);
    }
    replaying_ = false;
    if (settle) settle(m);
    const bool same = programHash(m) == hm;
    m.diskRestore(keep);
    if (!same) {
        restorePresent();
        return fail("Replay diverged (a real-time device acted since the last pause): "
                    "same place, different registers or memory");
    }
    // 2. Le point d'une instruction avant, disques compris.
    if (!m.diskRollback(a.disk, nullptr, &error)) {
        restorePresent();
        return fail("Not with this hard disk: " + error);
    }
    if (!loadAnchor(m, a, &error)) {
        m.diskSettle();
        restorePresent();
        return fail("The saved point was refused: " + error);
    }
    m.diskSettle();
    replaying_ = true;
    next = 0;
    feed(m, a, next, where(m).clock);
    for (uint64_t i = 0; i + 1 < k; ++i) {
        m.stepInstruction();
        feed(m, a, next, where(m).clock);
    }
    replaying_ = false;
    if (settle && k > 1) settle(m);
    // Les entrées d'après ce point n'ont pas encore eu lieu.
    bytes_ -= (a.inputs.size() - next) * sizeof(Input);
    a.inputs.resize(next);
    if (k == 1) {                                  // l'ancrage était le point voulu
        Anchor top = std::move(anchors_.back());
        bytes_ -= anchorBytes(top);
        anchors_.pop_back();
        if (!anchors_.empty() && !top.inputs.empty()) {
            auto& into = anchors_.back().inputs;
            into.insert(into.end(), top.inputs.begin(), top.inputs.end());
            bytes_ += top.inputs.size() * sizeof(Input);
        }
    }
    if (replayed) *replayed = 2 * k - 1;
    return true;
}
