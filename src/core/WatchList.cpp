// =============================================================================
//  WatchList.cpp — cf. WatchList.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/WatchList.hpp"

#include <cstdio>

namespace neost::watchlist {

const char* formatKey(Format f) {
    switch (f) {
        case Format::Byte: return "b";
        case Format::Word: return "w";
        case Format::Long: return "l";
        case Format::Binary: return "bin";
    }
    return "w";
}

const char* formatName(Format f) {
    switch (f) {
        case Format::Byte: return "byte";
        case Format::Word: return "word";
        case Format::Long: return "long";
        case Format::Binary: return "binary";
    }
    return "word";
}

int formatBytes(Format f) { return f == Format::Word ? 2 : f == Format::Long ? 4 : 1; }

std::optional<uint32_t> read(const Item& item, const Resolve& resolve, const Peek& peek, uint32_t mask, uint32_t* addr) {
    uint32_t a = 0;
    if (!resolve || !peek || !resolve(item.expr, a)) return std::nullopt;
    a &= mask;
    if (addr) *addr = a;
    uint32_t v = 0;
    for (int i = 0; i < formatBytes(item.format); ++i) {
        uint8_t b = 0;
        if (!peek((a + uint32_t(i)) & mask, b)) return std::nullopt;
        v = (v << 8) | b;
    }
    return v;
}

std::string text(Format f, std::optional<uint32_t> v) {
    if (!v) return "--";
    char b[40];
    switch (f) {
        case Format::Byte: std::snprintf(b, sizeof b, "$%02X", *v & 0xFF); break;
        case Format::Word: std::snprintf(b, sizeof b, "$%04X", *v & 0xFFFF); break;
        case Format::Long: std::snprintf(b, sizeof b, "$%08X", *v); break;
        case Format::Binary: {
            std::string s = "%";
            for (int i = 7; i >= 0; --i) { s += char('0' + ((*v >> i) & 1)); if (i == 4) s += '.'; }
            return s;
        }
    }
    return b;
}

void List::add(const std::string& expr, Format f) {
    if (expr.empty()) return;
    for (Item& i : items_) if (i.expr == expr && i.format == f) return;
    Item i;
    i.expr = expr;
    i.format = f;
    items_.push_back(i);
}

void List::remove(std::size_t i) {
    if (i < items_.size()) items_.erase(items_.begin() + std::ptrdiff_t(i));
}

void List::onStop(const Resolve& resolve, const Peek& peek, uint32_t mask) {
    for (Item& i : items_) {
        i.beforeStop = i.atStop;
        i.atStop = read(i, resolve, peek, mask);
    }
}

bool List::changed(std::size_t i) const {
    if (i >= items_.size()) return false;
    const Item& it = items_[i];
    return it.beforeStop.has_value() && it.atStop != it.beforeStop;
}

bool parseConfig(const std::string& line, Item& out) {
    const std::size_t comma = line.rfind(',');
    const std::string expr = comma == std::string::npos ? line : line.substr(0, comma);
    const std::string fmt = comma == std::string::npos ? "w" : line.substr(comma + 1);
    if (expr.empty() || expr.find_first_of("\r\n") != std::string::npos) return false;
    Format f;
    if (fmt == "b") f = Format::Byte;
    else if (fmt == "w") f = Format::Word;
    else if (fmt == "l") f = Format::Long;
    else if (fmt == "bin") f = Format::Binary;
    else return false;
    out = Item{};
    out.expr = expr;
    out.format = f;
    return true;
}

std::string toConfig(const Item& item) { return item.expr + "," + formatKey(item.format); }

std::vector<std::string> List::toConfig() const {
    std::vector<std::string> out;
    for (const Item& i : items_) out.push_back(watchlist::toConfig(i));
    return out;
}

void List::fromConfig(const std::vector<std::string>& lines) {
    items_.clear();
    for (const std::string& l : lines) {
        Item i;
        if (parseConfig(l, i)) add(i.expr, i.format);
    }
}

}  // namespace neost::watchlist
