// Profiler — voir Profiler.hpp.
#include "core/Profiler.hpp"

#include <algorithm>
#include <cstdio>
#include <map>

#include "core/Symbols.hpp"

namespace {
void sortRows(std::vector<Profiler::Row>& rows, Profiler::Sort sort) {
    std::sort(rows.begin(), rows.end(), [sort](const Profiler::Row& a, const Profiler::Row& b) {
        if (sort == Profiler::Sort::Cycles && a.cycles != b.cycles) return a.cycles > b.cycles;
        if (sort == Profiler::Sort::Count && a.count != b.count) return a.count > b.count;
        return a.addr < b.addr;
    });
}
}  // namespace

std::vector<Profiler::Row> Profiler::byAddress(Sort sort) const {
    std::vector<Row> rows;
    rows.reserve(map_.size());
    for (const auto& [pc, e] : map_) rows.push_back({pc, {}, e.count, e.cycles, 1});
    sortRows(rows, sort);
    return rows;
}

std::vector<Profiler::Row> Profiler::byRoutine(const SymbolTable& symbols, Sort sort) const {
    // Clé : début de la routine (symbole ≤ pc) ou du bloc de 256 octets sans symbole.
    std::map<std::pair<uint32_t, std::string>, Row> groups;
    for (const auto& [pc, e] : map_) {
        uint32_t off = 0;
        std::string name = symbols.nameFor(pc, &off);
        uint32_t start = pc - off;
        if (name.empty()) {
            start = pc & ~0xFFu;
            char b[32];
            std::snprintf(b, sizeof b, "$%06X-$%06X", start, start + 0xFFu);
            name = b;
        }
        Row& r = groups[{start, name}];
        if (r.name.empty()) { r.addr = start; r.name = name; r.lines = 0; }
        r.count += e.count;
        r.cycles += e.cycles;
        ++r.lines;
    }
    std::vector<Row> rows;
    rows.reserve(groups.size());
    for (auto& [k, r] : groups) rows.push_back(std::move(r));
    sortRows(rows, sort);
    return rows;
}
