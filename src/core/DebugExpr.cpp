// DebugExpr — voir DebugExpr.hpp.
#include "core/DebugExpr.hpp"

#include <cctype>

namespace neost::dbgexpr {

namespace {

struct Parser {
    const std::string& s;
    const Context& ctx;
    std::size_t i = 0;
    std::string err;

    void blanks() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i; }
    bool fail(const std::string& e) { if (err.empty()) err = e; return false; }

    static int digit(char c, int base) {
        int d = -1;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        return d >= 0 && d < base ? d : -1;
    }
    bool number(int base, uint32_t& out) {
        const std::size_t from = i;
        uint64_t v = 0;
        while (i < s.size() && digit(s[i], base) >= 0) {
            v = v * uint64_t(base) + uint64_t(digit(s[i], base));
            if (v > 0xFFFFFFFFull) return fail("Number too large for 32 bits");
            ++i;
        }
        if (i == from) return fail("Expected a number");
        out = uint32_t(v);
        return true;
    }
    static bool wordChar(char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '@' || c == '?';
    }
    bool atom(uint32_t& out) {
        blanks();
        if (i >= s.size()) return fail("Expected a value");
        const char c = s[i];
        if (c == '$') { ++i; return number(16, out); }
        if (c == '#') { ++i; return number(10, out); }
        if (c == '%') { ++i; return number(2, out); }
        if (c == '0' && i + 1 < s.size() && (s[i + 1] == 'x' || s[i + 1] == 'X')) { i += 2; return number(16, out); }
        if (ctx.decimal && c >= '0' && c <= '9') return number(10, out);
        if (!wordChar(c)) return fail(std::string("Unexpected '") + c + "'");
        const std::size_t from = i;
        while (i < s.size() && wordChar(s[i])) ++i;
        const std::string word = s.substr(from, i - from);
        if (registerIndex(word) >= 0 && ctx.reg) {
            std::string low;
            for (char k : word) low += char(std::tolower(static_cast<unsigned char>(k)));
            if (ctx.reg(low, out)) return true;
        }
        if (ctx.symbol && ctx.symbol(word, out)) return true;
        uint32_t v = 0;
        bool hex = word.size() <= 8 && !ctx.decimal;
        for (char k : word) if (digit(k, 16) < 0) hex = false;
        if (hex) {
            for (char k : word) v = (v << 4) | uint32_t(digit(k, 16));
            out = v;
            return true;
        }
        return fail("Unknown symbol: " + word);
    }
    bool term(uint32_t& out) {
        blanks();
        if (i < s.size() && (s[i] == '(' || s[i] == '[')) {
            const char close = s[i] == '(' ? ')' : ']';
            const bool deref = s[i] == '[';
            ++i;
            if (!expr(out)) return false;
            blanks();
            if (i >= s.size() || s[i] != close) return fail(std::string("Expected '") + close + "'");
            ++i;
            if (deref) {
                if (!ctx.readLong) return fail("Memory reads are not available here");
                if (!ctx.readLong(out, out)) return fail("Cannot read memory there");
            }
            return true;
        }
        return atom(out);
    }
    bool expr(uint32_t& out) {
        blanks();
        bool neg = false;
        if (i < s.size() && s[i] == '-') { neg = true; ++i; }
        if (!term(out)) return false;
        if (neg) out = 0u - out;
        for (;;) {
            blanks();
            if (i >= s.size() || (s[i] != '+' && s[i] != '-')) return true;
            const bool plus = s[i++] == '+';
            uint32_t v = 0;
            if (!term(v)) return false;
            out = plus ? out + v : out - v;
        }
    }
};

}  // namespace

int registerIndex(const std::string& name) {
    std::string n;
    for (char c : name) n += char(std::tolower(static_cast<unsigned char>(c)));
    if (n.size() == 2 && (n[0] == 'd' || n[0] == 'a') && n[1] >= '0' && n[1] <= '7')
        return (n[0] == 'a' ? 8 : 0) + (n[1] - '0');
    if (n == "sp") return 15;
    if (n == "pc") return 16;
    if (n == "sr") return 17;
    if (n == "usp") return 18;
    if (n == "ssp") return 19;
    return -1;
}

bool eval(const std::string& text, const Context& ctx, uint32_t& out, std::string* err) {
    Parser p{text, ctx, 0, {}};
    uint32_t v = 0;
    bool ok = p.expr(v);
    if (ok) {
        p.blanks();
        if (p.i != text.size()) ok = p.fail("Unexpected text after the value");
    }
    if (!ok) {
        if (err) *err = p.err;
        return false;
    }
    out = v;
    return true;
}

}  // namespace neost::dbgexpr
