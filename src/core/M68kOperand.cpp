// =============================================================================
//  M68kOperand.cpp — cf. M68kOperand.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/M68kOperand.hpp"

#include <cctype>
#include <cstring>

namespace neost::m68kop {

namespace {
std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// « $1f », « -$4 », « 12 » → valeur ; tout le texte doit y passer.
bool number(const std::string& t, int64_t& out) {
    std::size_t i = 0;
    bool neg = false;
    if (i < t.size() && (t[i] == '-' || t[i] == '+')) { neg = t[i] == '-'; ++i; }
    int base = 10;
    if (i < t.size() && t[i] == '$') { base = 16; ++i; }
    if (i >= t.size()) return false;
    uint64_t v = 0;
    for (; i < t.size(); ++i) {
        const char c = char(std::tolower(static_cast<unsigned char>(t[i])));
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (base == 16 && c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else return false;
        v = v * uint64_t(base) + uint64_t(d);
        if (v > 0xFFFFFFFFull) return false;
    }
    out = neg ? -int64_t(v) : int64_t(v);
    return true;
}

// « D3 » → 3, « A5 » → 13 (index), « SP » → A7 ; -1 sinon.
int regIndex(const std::string& t) {
    const std::string s = lower(t);
    if (s == "sp") return 15;
    if (s.size() == 2 && (s[0] == 'd' || s[0] == 'a') && s[1] >= '0' && s[1] <= '7')
        return (s[0] == 'a' ? 8 : 0) + (s[1] - '0');
    return -1;
}

// « D1.w », « A2.l*4 » → index.
bool indexReg(const std::string& t, Operand& op) {
    std::string s = t;
    op.scale = 1;
    const std::size_t star = s.find('*');
    if (star != std::string::npos) {
        int64_t k = 0;
        if (!number(s.substr(star + 1), k) || (k != 1 && k != 2 && k != 4 && k != 8)) return false;
        op.scale = int(k);
        s = s.substr(0, star);
    }
    op.xlong = false;
    const std::size_t dot = s.find('.');
    if (dot != std::string::npos) {
        const std::string sz = lower(s.substr(dot + 1));
        if (sz == "l") op.xlong = true;
        else if (sz != "w") return false;
        s = s.substr(0, dot);
    }
    op.xreg = regIndex(s);
    return op.xreg >= 0;
}

Operand operand(const std::string& raw) {
    Operand op;
    op.text = raw;
    const std::string t = trim(raw);
    if (t.empty() || t.find('[') != std::string::npos || t.find('{') != std::string::npos) return op;
    int64_t v = 0;
    if (t[0] == '#') {
        if (number(t.substr(1), v)) { op.mode = Operand::Mode::Imm; op.value = uint32_t(v); }
        return op;
    }
    if (const int r = regIndex(t); r >= 0) {
        op.mode = r < 8 ? Operand::Mode::DataReg : Operand::Mode::AddrReg;
        op.reg = r & 7;
        return op;
    }
    if (t.size() > 4 && t[0] == '-' && t[1] == '(' && t.back() == ')') {          // -(An)
        const int r = regIndex(t.substr(2, t.size() - 3));
        if (r >= 8) { op.mode = Operand::Mode::PreDec; op.reg = r - 8; }
        return op;
    }
    if (t.size() > 3 && t.compare(t.size() - 2, 2, ")+") == 0 && t[0] == '(') {     // (An)+
        const int r = regIndex(t.substr(1, t.size() - 3));
        if (r >= 8) { op.mode = Operand::Mode::PostInc; op.reg = r - 8; }
        return op;
    }
    if (t[0] == '(' && t.back() == ')') {
        // Parties séparées par des virgules : [d,] base [, index]
        std::vector<std::string> parts;
        std::string cur;
        for (std::size_t i = 1; i + 1 < t.size(); ++i) {
            if (t[i] == ',') { parts.push_back(trim(cur)); cur.clear(); }
            else cur += t[i];
        }
        parts.push_back(trim(cur));
        std::size_t k = 0;
        int64_t d = 0;
        if (k < parts.size() && number(parts[k], d)) ++k;
        if (k >= parts.size()) return op;
        const std::string base = lower(parts[k]);
        const bool pc = base == "pc";
        const int r = pc ? -1 : regIndex(parts[k]);
        if (!pc && r < 8) return op;
        ++k;
        if (k == parts.size()) {
            if (pc) { op.mode = Operand::Mode::PcDisp; op.disp = int32_t(d); }
            else if (k == 2) { op.mode = Operand::Mode::Disp; op.reg = r - 8; op.disp = int32_t(d); }
            else { op.mode = Operand::Mode::Ind; op.reg = r - 8; }
            return op;
        }
        if (k + 1 == parts.size() && indexReg(parts[k], op)) {
            op.mode = pc ? Operand::Mode::PcIndex : Operand::Mode::Index;
            op.reg = pc ? 0 : r - 8;
            op.disp = int32_t(d);
        }
        return op;
    }
    // Absolu : $xxxx.w / $xxxxxx.l ; sans suffixe, cible de branchement.
    const std::size_t dot = t.rfind('.');
    if (dot != std::string::npos && dot + 2 == t.size() && number(t.substr(0, dot), v)) {
        const char sz = char(std::tolower(static_cast<unsigned char>(t[dot + 1])));
        if (sz == 'w') { op.mode = Operand::Mode::AbsW; op.value = uint32_t(int32_t(int16_t(uint16_t(v)))); }
        else if (sz == 'l') { op.mode = Operand::Mode::AbsL; op.value = uint32_t(v); }
        return op;
    }
    if (number(t, v)) { op.mode = Operand::Mode::Target; op.value = uint32_t(v); }
    return op;
}
}  // namespace

Line parse(const char* text) {
    Line line;
    if (!text) return line;
    std::string s = text;
    if (s.compare(0, 4, "dc.w") == 0 || s.compare(0, 6, ".short") == 0) return line;
    // Commentaires « ; (…) » : le dernier « ($hex) » est l'adresse résolue d'un (d16,PC).
    const std::size_t semi = s.find(';');
    if (semi != std::string::npos) {
        std::string rest = s.substr(semi);
        s = s.substr(0, semi);
        std::size_t p = 0;
        while ((p = rest.find("($", p)) != std::string::npos) {
            const std::size_t e = rest.find(')', p);
            if (e == std::string::npos) break;
            int64_t v = 0;
            if (number(rest.substr(p + 1, e - p - 1), v)) line.pcResolved = uint32_t(v);
            p = e;
        }
    }
    s = trim(s);
    std::size_t sp = 0;
    while (sp < s.size() && !std::isspace(static_cast<unsigned char>(s[sp]))) ++sp;
    std::string mn = lower(s.substr(0, sp));
    const std::size_t dot = mn.rfind('.');
    if (dot != std::string::npos && dot + 2 == mn.size()) {
        const char c = mn[dot + 1];
        line.size = c == 'b' ? 1 : c == 'w' ? 2 : c == 'l' ? 4 : 0;
        mn = mn.substr(0, dot);
    }
    line.mnemonic = mn;
    const std::string ops = trim(s.substr(sp));
    int depth = 0;
    std::string cur;
    for (char c : ops) {
        if (c == '(' || c == '[') ++depth;
        if (c == ')' || c == ']') --depth;
        if (c == ',' && depth == 0) { line.ops.push_back(operand(cur)); cur.clear(); }
        else cur += c;
    }
    if (!trim(cur).empty()) line.ops.push_back(operand(cur));
    line.ok = !line.mnemonic.empty();
    return line;
}

std::optional<uint32_t> staticAddress(const Line& line, const Operand& op, uint32_t mask) {
    switch (op.mode) {
        case Operand::Mode::AbsW:
        case Operand::Mode::AbsL:
        case Operand::Mode::Target:
            return op.value & mask;
        case Operand::Mode::PcDisp:
            if (line.pcResolved) return *line.pcResolved & mask;
            return std::nullopt;
        default:
            return std::nullopt;
    }
}

std::vector<uint32_t> staticAddresses(const Line& line, uint32_t mask) {
    std::vector<uint32_t> out;
    for (const Operand& op : line.ops)
        if (const auto a = staticAddress(line, op, mask)) out.push_back(*a);
    return out;
}

namespace {
uint32_t indexValue(const Operand& op, const Regs& r) {
    const uint32_t raw = op.xreg < 8 ? r.d[op.xreg & 7] : r.a[op.xreg & 7];
    const uint32_t x = op.xlong ? raw : uint32_t(int32_t(int16_t(uint16_t(raw))));
    return r.cpu030 ? x * uint32_t(op.scale) : x;
}
// Mot d'extension bref d'un (d8,PC,Xn) : registre, taille, déplacement, bit 8 nul.
std::optional<uint32_t> briefExtAddress(const Operand& op, const Words& w) {
    for (int k = 1; k < w.n; ++k) {
        const uint16_t e = w.w[k];
        if ((e & 0x0100) || (e >> 12) != uint16_t(op.xreg) || bool(e & 0x0800) != op.xlong) continue;
        if (int8_t(e & 0xFF) != int8_t(op.disp)) continue;
        return w.addr + uint32_t(2 * k);
    }
    return std::nullopt;
}
}  // namespace

std::optional<uint32_t> effectiveAddress(const Line& line, const Operand& op, const Regs& r, const Words& words,
                                         uint32_t mask) {
    using M = Operand::Mode;
    switch (op.mode) {
        case M::Ind:
        case M::PostInc: return r.a[op.reg & 7] & mask;
        case M::PreDec: {
            const int sz = line.size ? line.size : 2;
            const uint32_t dec = (sz == 1 && op.reg == 7) ? 2u : uint32_t(sz);
            return (r.a[op.reg & 7] - dec) & mask;
        }
        case M::Disp:  return (r.a[op.reg & 7] + uint32_t(op.disp)) & mask;
        case M::Index: {
            // Déplacement hors de -128..127 : format complet du 68020+ (déplacement de base
            // sur 16 ou 32 bits, sans indirection — l'indirection s'écrit « [...] » et n'est
            // pas lue). Impossible sur 68000.
            const bool brief = op.disp >= -128 && op.disp <= 127;
            if (!brief && !r.cpu030) return std::nullopt;
            return (r.a[op.reg & 7] + uint32_t(op.disp) + indexValue(op, r)) & mask;
        }
        case M::AbsW:
        case M::AbsL:  return op.value & mask;
        case M::PcDisp: return line.pcResolved ? std::optional<uint32_t>(*line.pcResolved & mask) : std::nullopt;
        case M::PcIndex: {
            if (op.disp < -128 || op.disp > 127) return std::nullopt;   // index complet du 68020 : non lu
            const auto base = briefExtAddress(op, words);
            if (!base) return std::nullopt;
            return (*base + uint32_t(int32_t(int8_t(op.disp))) + indexValue(op, r)) & mask;
        }
        default: return std::nullopt;
    }
}

bool accessesOperand(const Line& line) {
    static const char* const kAddressOnly[] = {"lea", "pea", "jmp", "jsr", "movem", "chk2", "cmp2", "moves",
                                               "bfchg", "bfclr", "bfexts", "bfextu", "bfffo", "bfins", "bfset", "bftst",
                                               "cas", "cas2", "pflush", "pload", "ptest", "pmove"};
    for (const char* m : kAddressOnly) if (line.mnemonic == m) return false;
    return line.size != 0;
}

std::optional<bool> conditionTrue(const std::string& cc, uint16_t sr) {
    const bool c = sr & 1, v = sr & 2, z = sr & 4, n = sr & 8;
    if (cc == "t" || cc == "ra") return true;
    if (cc == "f") return false;
    if (cc == "hi") return !c && !z;
    if (cc == "ls") return c || z;
    if (cc == "cc" || cc == "hs") return !c;
    if (cc == "cs" || cc == "lo") return c;
    if (cc == "ne") return !z;
    if (cc == "eq") return z;
    if (cc == "vc") return !v;
    if (cc == "vs") return v;
    if (cc == "pl") return !n;
    if (cc == "mi") return n;
    if (cc == "ge") return n == v;
    if (cc == "lt") return n != v;
    if (cc == "gt") return !z && n == v;
    if (cc == "le") return z || n != v;
    return std::nullopt;
}

Branch branch(const Line& line, const Regs& r, const Words& words, bool atPc, uint32_t mask, ReadLong readLong,
              void* ctx) {
    Branch b;
    if (!line.ok) return b;
    const std::string& m = line.mnemonic;
    auto targetOp = [&]() -> std::optional<uint32_t> {
        for (const Operand& op : line.ops)
            if (op.mode == Operand::Mode::Target) return op.value & mask;
        return std::nullopt;
    };
    if (m == "bsr" || m == "bra") {
        b.is = true; b.taken = true; b.target = targetOp();
        return b;
    }
    if (m.size() >= 3 && m[0] == 'b' && conditionTrue(m.substr(1), 0).has_value() && line.ops.size() == 1) {
        b.is = true; b.target = targetOp();
        if (atPc) b.taken = conditionTrue(m.substr(1), r.sr);
        return b;
    }
    if (m.size() >= 3 && m[0] == 'd' && m[1] == 'b' && conditionTrue(m.substr(2), 0).has_value() && line.ops.size() == 2
        && line.ops[0].mode == Operand::Mode::DataReg) {
        b.is = true; b.target = targetOp();
        if (atPc) {
            // [B] M68000PM/AD, DBcc : condition vraie → fin de boucle ; sinon Dn.w − 1, et
            // saut tant qu'il ne vaut pas −1.
            // DBRA s'écrit pour DBF : la condition n'est jamais vraie.
            const std::string cc = m.substr(2) == "ra" ? "f" : m.substr(2);
            const bool cond = *conditionTrue(cc, r.sr);
            const uint16_t next = uint16_t(uint16_t(r.d[line.ops[0].reg & 7]) - 1);
            b.taken = !cond && next != 0xFFFF;
        }
        return b;
    }
    if ((m == "jmp" || m == "jsr") && line.ops.size() == 1) {
        b.is = true; b.taken = true;
        const Operand& op = line.ops[0];
        b.target = atPc ? effectiveAddress(line, op, r, words, mask) : staticAddress(line, op, mask);
        return b;
    }
    if (m == "rts" || m == "rte" || m == "rtr" || m == "rtd") {
        b.is = true; b.taken = true;
        if (atPc && readLong) {
            uint32_t ret = 0;
            // RTS, RTD : le long au sommet de la pile ; RTE, RTR : après le mot SR/CCR.
            const uint32_t at = (m == "rte" || m == "rtr") ? r.a[7] + 2 : r.a[7];
            if (readLong(ctx, at & mask, ret)) b.target = ret & mask;
        }
        return b;
    }
    return b;
}

std::optional<uint32_t> followTarget(const Line& line, const Regs& r, const Words& words, bool atPc, uint32_t mask,
                                     ReadLong readLong, void* ctx) {
    const Branch b = branch(line, r, words, atPc, mask, readLong, ctx);
    if (b.is) return b.target;
    for (const Operand& op : line.ops) {
        const auto a = atPc ? effectiveAddress(line, op, r, words, mask) : staticAddress(line, op, mask);
        if (a) return a;
    }
    return std::nullopt;
}

}  // namespace neost::m68kop
