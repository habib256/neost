// =============================================================================
//  BreakList.cpp — cf. BreakList.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/BreakList.hpp"

#include <algorithm>
#include <cstdio>

#include "core/Cpu68k.hpp"

namespace neost::breaklist {

const char* kindName(Kind k) {
    switch (k) {
        case Kind::Exec:      return "execute";
        case Kind::Read:      return "read";
        case Kind::Write:     return "write";
        case Kind::ReadWrite: return "read/write";
        case Kind::Access:    return "any access";
    }
    return "";
}

bool evalCondition(const Condition& c, uint32_t v) {
    if (!c.on) return true;
    switch (Cpu68k::BreakCompare(c.op)) {
        case Cpu68k::BreakCompare::Equal:        return v == c.value;
        case Cpu68k::BreakCompare::NotEqual:     return v != c.value;
        case Cpu68k::BreakCompare::Less:         return v < c.value;
        case Cpu68k::BreakCompare::LessEqual:    return v <= c.value;
        case Cpu68k::BreakCompare::Greater:      return v > c.value;
        case Cpu68k::BreakCompare::GreaterEqual: return v >= c.value;
    }
    return true;
}

namespace {
uint8_t rangeKind(Kind k) {
    return k == Kind::Read ? Cpu68k::WatchRead : k == Kind::Write ? Cpu68k::WatchWrite : Cpu68k::WatchReadWrite;
}
Kind kindOfRange(uint8_t k) {
    return k == Cpu68k::WatchRead ? Kind::Read : k == Cpu68k::WatchWrite ? Kind::Write : Kind::ReadWrite;
}
bool isRange(Kind k) { return k == Kind::Read || k == Kind::Write || k == Kind::ReadWrite; }
}  // namespace

int List::find(Kind k, uint32_t lo, uint32_t hi) const {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const Entry& e = entries_[i];
        if (e.lo != lo || e.hi != hi) continue;
        // Une plage est unique quel que soit son type (le moteur n'en garde qu'un).
        if (e.kind == k || (isRange(e.kind) && isRange(k))) return int(i);
    }
    return -1;
}

void List::arm(Cpu68k& cpu, const Entry& e) const {
    switch (e.kind) {
        case Kind::Exec:
            if (e.cond.on) cpu.setBreakpointCondition(e.lo, {e.cond.reg, Cpu68k::BreakCompare(e.cond.op), e.cond.value});
            else cpu.setBreakpoint(e.lo);
            break;
        case Kind::Access: cpu.setWatchpoint(e.lo); break;
        default: cpu.setWatchRange(e.lo, e.hi, rangeKind(e.kind)); break;
    }
}

void List::disarm(Cpu68k& cpu, const Entry& e) const {
    switch (e.kind) {
        case Kind::Exec:   cpu.clearBreakpoint(e.lo); break;
        case Kind::Access: cpu.clearWatchpoint(e.lo); break;
        default:           cpu.clearWatchRange(e.lo, e.hi); break;
    }
}

bool List::add(Cpu68k& cpu, Kind k, uint32_t lo, uint32_t hi) {
    if (k == Kind::Exec || k == Kind::Access) hi = lo;
    if (isRange(k) && !cpu.normalizeWatchRange(lo, hi)) return false;
    int i = find(k, lo, hi);
    if (i < 0) {
        Entry e;
        e.kind = k; e.lo = lo; e.hi = hi;
        entries_.push_back(e);
        i = int(entries_.size()) - 1;
    }
    Entry& e = entries_[std::size_t(i)];
    e.kind = k;
    e.enabled = true;
    arm(cpu, e);
    return true;
}

void List::remove(Cpu68k& cpu, int i) {
    if (i < 0 || i >= int(entries_.size())) return;
    if (entries_[std::size_t(i)].enabled) disarm(cpu, entries_[std::size_t(i)]);
    entries_.erase(entries_.begin() + i);
    if (lastIndex_ == i) lastIndex_ = -1;
    else if (lastIndex_ > i) --lastIndex_;
}

void List::clear(Cpu68k& cpu) {
    for (const Entry& e : entries_) if (e.enabled) disarm(cpu, e);
    entries_.clear();
    lastIndex_ = -1;
}

void List::setEnabled(Cpu68k& cpu, int i, bool on) {
    if (i < 0 || i >= int(entries_.size())) return;
    Entry& e = entries_[std::size_t(i)];
    if (e.enabled == on) return;
    if (!on && e.kind == Kind::Exec) {            // la condition vit dans le moteur : la garder ici
        Cpu68k::BreakCondition c{};
        if (cpu.breakpointCondition(e.lo, c)) e.cond = {true, c.reg, uint8_t(c.op), c.value};
    }
    e.enabled = on;
    if (on) arm(cpu, e); else disarm(cpu, e);
}

void List::setPass(int i, uint32_t n) {
    if (i >= 0 && i < int(entries_.size())) entries_[std::size_t(i)].pass = n;
}

void List::resetHits(int i) {
    if (i >= 0 && i < int(entries_.size())) entries_[std::size_t(i)].hits = 0;
}

void List::setCondition(Cpu68k& cpu, int i, const Condition& c) {
    if (i < 0 || i >= int(entries_.size())) return;
    Entry& e = entries_[std::size_t(i)];
    e.cond = c;
    if (e.kind == Kind::Exec && e.enabled) {
        if (c.on) cpu.setBreakpointCondition(e.lo, {c.reg, Cpu68k::BreakCompare(c.op), c.value});
        else cpu.clearBreakpointCondition(e.lo);
    }
}

void List::toggleExec(Cpu68k& cpu, uint32_t addr) {
    reconcile(cpu);
    const int i = find(Kind::Exec, addr, addr);
    if (i >= 0 && entries_[std::size_t(i)].enabled) remove(cpu, i);
    else add(cpu, Kind::Exec, addr, addr);
}

void List::reconcile(Cpu68k& cpu) {
    // 1. Entrées armées que le moteur n'a plus (« Clear all », marge, carte) : retirées.
    for (int i = int(entries_.size()) - 1; i >= 0; --i) {
        Entry& e = entries_[std::size_t(i)];
        if (!e.enabled) continue;
        bool present = false;
        switch (e.kind) {
            case Kind::Exec:   present = cpu.hasBreakpoint(e.lo); break;
            case Kind::Access: present = cpu.hasWatchpoint(e.lo); break;
            default: {
                const uint8_t k = cpu.watchRangeKind(e.lo, e.hi);
                present = k != 0;
                if (present) e.kind = kindOfRange(k);   // type changé ailleurs
            }
        }
        if (!present) {
            entries_.erase(entries_.begin() + i);
            if (lastIndex_ == i) lastIndex_ = -1;
            else if (lastIndex_ > i) --lastIndex_;
        }
    }
    // 2. Ce que le moteur a et que la liste ignore : repris, actif.
    auto adopt = [&](Kind k, uint32_t lo, uint32_t hi) {
        const int i = find(k, lo, hi);
        if (i >= 0) {
            Entry& e = entries_[std::size_t(i)];
            if (!e.enabled) e.enabled = true;   // réarmé ailleurs (clic dans la marge)
            return;
        }
        Entry e;
        e.kind = k; e.lo = lo; e.hi = hi;
        entries_.push_back(e);
    };
    for (int n = 0; n < cpu.breakpointCount(); ++n) {
        uint32_t a = 0;
        if (cpu.breakpointByIndex(n, a)) adopt(Kind::Exec, a, a);
    }
    for (int n = 0; n < cpu.watchpointCount(); ++n) {
        uint32_t a = 0;
        if (cpu.watchpointByIndex(n, a)) adopt(Kind::Access, a, a);
    }
    for (int n = 0; n < cpu.watchRangeCount(); ++n) {
        uint32_t lo = 0, hi = 0;
        uint8_t k = 0;
        if (cpu.watchRangeByIndex(n, lo, hi, k)) adopt(kindOfRange(k), lo, hi);
    }
    // 3. Condition des exécutions : celle du moteur fait foi.
    for (Entry& e : entries_) {
        if (e.kind != Kind::Exec || !e.enabled) continue;
        Cpu68k::BreakCondition c{};
        if (cpu.breakpointCondition(e.lo, c)) e.cond = {true, c.reg, uint8_t(c.op), c.value};
        else e.cond.on = false;
    }
}

Stop List::onStop(Cpu68k& cpu, int aw) {
    reconcile(cpu);
    forgetStop();
    Stop s;
    if (!cpu.breakpointHit()) return s;
    const uint32_t at = cpu.breakpointHitAddr();
    char buf[200];
    int i = -1;
    uint8_t access = 0;
    if (!cpu.breakpointHitIsWatch()) {
        i = find(Kind::Exec, at, at);
    } else {
        uint32_t lo = 0, hi = 0;
        uint8_t kind = 0;
        if (cpu.watchRangeHit(lo, hi, kind, &access)) i = find(kindOfRange(kind), lo, hi);
        else i = find(Kind::Access, at, at);
    }
    if (i < 0) return s;                          // arrêt provisoire (pas par-dessus, jusqu'au curseur)
    Entry& e = entries_[std::size_t(i)];
    s.known = true;
    s.index = i;
    // Condition des lectures et écritures (celle de l'exécution est déjà passée).
    if (e.kind != Kind::Exec && !evalCondition(e.cond, cpu.reg(int(e.cond.reg)))) {
        s.resume = true;
        return s;
    }
    ++e.hits;
    if (e.hits <= e.pass) { s.resume = true; return s; }
    if (e.kind == Kind::Exec)
        std::snprintf(buf, sizeof buf, "Breakpoint %d: execute $%0*X (hit %llu)", i + 1, aw, at,
                      static_cast<unsigned long long>(e.hits));
    else if (e.lo == e.hi)
        std::snprintf(buf, sizeof buf, "Breakpoint %d: %s $%0*X (hit %llu)", i + 1,
                      access == Cpu68k::WatchWrite ? "write to" : access == Cpu68k::WatchRead ? "read of" : "access to",
                      aw, at, static_cast<unsigned long long>(e.hits));
    else
        std::snprintf(buf, sizeof buf, "Breakpoint %d: %s $%0*X in $%0*X-$%0*X (hit %llu)", i + 1,
                      access == Cpu68k::WatchWrite ? "write to" : "read of", aw, at, aw, e.lo, aw, e.hi,
                      static_cast<unsigned long long>(e.hits));
    s.reason = buf;
    lastReason_ = buf;
    lastIndex_ = i;
    return s;
}

}  // namespace neost::breaklist
