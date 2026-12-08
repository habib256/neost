// =============================================================================
//  HeatMap.cpp — Enregistreur de la carte de chaleur (cf. HeatMap.hpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/HeatMap.hpp"
#include "core/Scheduler.hpp"
#include <algorithm>
#include <cstring>

HeatMap::HeatMap() = default;
HeatMap::~HeatMap() = default;

// Bornes de chaque région, en octets d'adresse. Une adresse au-delà est ignorée :
// la table de pages ne grandit jamais sur une valeur aberrante.
uint32_t HeatMap::regionLimit(Region r) {
    switch (r) {
        case Region::StRam: return 1u << 24;   // 14 Mo de ST-RAM au plus (Falcon)
        case Region::TtRam: return 1u << 30;   // 1 Gio, limite de configuration de la TT-RAM
        case Region::Rom:   return 1u << 20;   // fenêtre TOS d'1 Mo
        case Region::Cart:  return 1u << 17;   // 128 Ko
        case Region::Io:    return 1u << 15;   // $FF8000-$FFFFFF
        case Region::Ide:   return 0x40;       // port IDE du Falcon, $F00000-$F0003F
    }
    return 0;
}

uint32_t HeatMap::syncClock() {
    const int64_t c = sched_ ? sched_->liveNow() : manualClock_;
    // L'horloge du faisceau ne recule que sur un chargement d'état, un rewind ou un
    // reset : les dates enregistrées n'ont alors plus de sens, on efface.
    if (c < lastClock_) clear();
    lastClock_ = c;
    const uint64_t s = (static_cast<uint64_t>(c < 0 ? 0 : c) >> kClockShift) + 1u;
    // Saturée plutôt que repliée : 2³² lignes ≈ 76 heures émulées.
    lastStamp_ = s > 0xFFFFFFFFu ? 0xFFFFFFFFu : static_cast<uint32_t>(s);
    return lastStamp_;
}

void HeatMap::setDetail(bool on) {
    if (detail_ == on) return;
    detail_ = on;
    if (on) return;
    ++countEpoch_;
    for (auto& region : pages_)
        for (auto& p : region)
            if (p) p->detail.reset();
}

void HeatMap::clear() {
    for (auto& region : pages_) {
        region.clear();
        region.shrink_to_fit();
    }
    lastClock_ = 0;
    lastStamp_ = 0;
    ++epoch_;
    ++countEpoch_;
}

HeatMap::Page* HeatMap::pageFor(Region r, uint32_t off) {
    auto& v = pages_[int(r)];
    const std::size_t index = off >> kPageShift;
    if (index >= v.size()) v.resize(index + 1);
    auto& p = v[index];
    if (!p) {
        p = std::make_unique<Page>();
        std::memset(p->last, 0, sizeof p->last);
        std::memset(p->stamp, 0, sizeof p->stamp);
    }
    if (detail_ && !p->detail) {
        p->detail = std::make_unique<Detail>();
        std::memset(p->detail.get(), 0, sizeof(Detail));
    }
    return p.get();
}

const HeatMap::Page* HeatMap::findPage(Region r, uint32_t off) const {
    return page(r, off >> kPageShift);
}

void HeatMap::note(Kind k, Region r, uint32_t off, uint32_t len,
                   uint32_t pc, Source src, bool count) {
    if (len == 0) return;
    const uint32_t limit = regionLimit(r);
    if (off >= limit) return;
    if (len > limit - off) len = limit - off;
    const uint32_t now = syncClock();
    uint32_t cell = off >> kCellShift;
    const uint32_t lastCell = (off + len - 1) >> kCellShift;
    while (cell <= lastCell) {
        Page* p = pageFor(r, cell << kCellShift);
        const uint32_t first = cell & (kCellsPerPage - 1);
        const uint32_t n = std::min<uint32_t>(kCellsPerPage - first, lastCell - cell + 1);
        uint32_t* st = p->stamp[k] + first;
        for (uint32_t i = 0; i < n; ++i) st[i] = now;
        p->last[k] = now;
        if (Detail* d = p->detail.get()) {
            for (uint32_t i = first; i < first + n; ++i) {
                if (count && d->count[k][i] != 0xFFFFFFFFu) ++d->count[k][i];
                if (k == Read)        d->readPc[i] = pc;
                else if (k == Write)  d->writePc[i] = pc;
                else if (k == Master) d->masterSrc[i] = static_cast<uint8_t>(src);
            }
        }
        cell += n;
    }
}

std::size_t HeatMap::allocatedPages() const {
    std::size_t n = 0;
    for (const auto& region : pages_)
        for (const auto& p : region) n += p ? 1 : 0;
    return n;
}

uint32_t HeatMap::stamp(Kind k, Region r, uint32_t off) const {
    const Page* p = findPage(r, off);
    return p ? p->stamp[k][(off >> kCellShift) & (kCellsPerPage - 1)] : 0;
}

uint32_t HeatMap::count(Kind k, Region r, uint32_t off) const {
    const Page* p = findPage(r, off);
    return p && p->detail ? p->detail->count[k][(off >> kCellShift) & (kCellsPerPage - 1)] : 0;
}

uint32_t HeatMap::lastPc(Kind k, Region r, uint32_t off) const {
    const Page* p = findPage(r, off);
    if (!p || !p->detail) return 0;
    const uint32_t i = (off >> kCellShift) & (kCellsPerPage - 1);
    return k == Write ? p->detail->writePc[i] : p->detail->readPc[i];
}

HeatMap::Source HeatMap::masterSource(Region r, uint32_t off) const {
    const Page* p = findPage(r, off);
    if (!p || !p->detail) return Source::None;
    return static_cast<Source>(p->detail->masterSrc[(off >> kCellShift) & (kCellsPerPage - 1)]);
}

void HeatMap::freezeClockFrom(const HeatMap& src) {
    for (auto& region : pages_) region.clear();
    sched_ = nullptr;
    manualClock_ = src.lastClock_;
    lastClock_ = src.lastClock_;
    lastStamp_ = src.lastStamp_;
    epoch_ = src.epoch_;
    countEpoch_ = src.countEpoch_;
    detail_ = src.detail_;
}

std::size_t HeatMap::copyPages(const HeatMap& src, Region r, std::size_t first, std::size_t end,
                               std::size_t budget) {
    const auto& from = src.pages_[int(r)];
    auto& to = pages_[int(r)];
    end = std::min(end, from.size());
    std::size_t used = 0;
    for (std::size_t i = first; i < end; ++i) {
        const Page* sp = from[i].get();
        if (!sp) continue;
        const std::size_t cost = kPageMemory + (sp->detail ? kDetailMemory : 0);
        if (used + cost > budget) break;
        if (i >= to.size()) to.resize(i + 1);
        auto p = std::make_unique<Page>();
        std::memcpy(p->last, sp->last, sizeof p->last);
        std::memcpy(p->stamp, sp->stamp, sizeof p->stamp);
        if (sp->detail) {
            p->detail = std::make_unique<Detail>();
            std::memcpy(p->detail.get(), sp->detail.get(), sizeof(Detail));
        }
        to[i] = std::move(p);
        used += cost;
    }
    return used;
}
