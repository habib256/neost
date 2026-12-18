// DebugLaunch — voir DebugLaunch.hpp.
#include "core/DebugLaunch.hpp"

#include <cctype>

#include "core/PaintModel.hpp"

namespace neost::debuglaunch {

bool parseHex(const std::string& text, uint32_t& out) {
    std::size_t i = 0;
    if (!text.empty() && text[0] == '$') i = 1;
    else if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) i = 2;
    if (i >= text.size() || text.size() - i > 8) return false;
    uint32_t v = 0;
    for (; i < text.size(); ++i) {
        const char c = text[i];
        if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
        v = (v << 4) | uint32_t(std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (std::tolower(c) - 'a' + 10));
    }
    out = v;
    return true;
}

bool parseLoadSpec(const std::string& text, LoadSpec& out, std::string& err) {
    const std::size_t colon = text.find(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 >= text.size()) {
        err = "--load expects ADDR:FILE (e.g. 30000:routine.bin)";
        return false;
    }
    out.where = text.substr(0, colon);
    out.path = text.substr(colon + 1);
    return true;
}

bool resolveAddress(const std::string& text, const SymbolLookup& lookup, uint32_t& out) {
    if (text.empty()) return false;
    const bool marked = text[0] == '$' || (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'));
    if (marked) return parseHex(text, out);
    if (lookup && lookup(text, out)) return true;
    return parseHex(text, out);
}

std::size_t inject(neost::paint::Memory& mem, uint32_t addr, const std::vector<uint8_t>& bytes) {
    std::size_t n = 0;
    for (; n < bytes.size(); ++n)
        if (!mem.write(addr + uint32_t(n), bytes[n])) break;
    return n;
}

}  // namespace neost::debuglaunch
