// M68kAsm — voir M68kAsm.hpp. Codages : MC68000 User's Manual (M68000PM/AD rév. 1),
// chapitre 4 et § 8 (tableaux de codage des instructions) [B].
#include "core/M68kAsm.hpp"

#include <cctype>
#include <cstring>

#include "core/DebugExpr.hpp"

namespace neost::m68kasm {

namespace {

// ---- Modes d'adressage --------------------------------------------------------
enum Mode : uint32_t {
    DN = 1, AN = 2, IND = 4, POST = 8, PRE = 16, DISP = 32, IDX = 64,
    ABSW = 128, ABSL = 256, PCD = 512, PCX = 1024, IMM = 2048,
};
constexpr uint32_t ALL = DN | AN | IND | POST | PRE | DISP | IDX | ABSW | ABSL | PCD | PCX | IMM;
constexpr uint32_t DATA = ALL & ~AN;
constexpr uint32_t CTRL = IND | DISP | IDX | ABSW | ABSL | PCD | PCX;
constexpr uint32_t ALTER = DN | AN | IND | POST | PRE | DISP | IDX | ABSW | ABSL;
constexpr uint32_t DALT = ALTER & ~AN;
constexpr uint32_t MALT = ALTER & ~(DN | AN);
constexpr uint32_t CALT = CTRL & ~(PCD | PCX);

enum class Special { None, Sr, Ccr, Usp, RegList };

struct Operand {
    Mode mode = DN;
    Special special = Special::None;
    int reg = 0;                 // Dn/An (0-7)
    uint32_t value = 0;          // déplacement, absolu, immédiat
    bool pcTarget = false;       // cible(PC) : value est l'adresse visée
    int xreg = 0;                // registre d'index : 0-7 Dn, 8-15 An
    bool xlong = false;
    int xscale = 0;              // 0..3 (×1, ×2, ×4, ×8)
    uint16_t list = 0;           // liste de MOVEM, bit 0 = D0 ... bit 15 = A7
};

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

// Registre de données ou d'adresse : 0-7 Dn, 8-15 An ; -1 sinon.
int parseReg(const std::string& t) {
    const std::string s = lower(trim(t));
    if (s == "sp") return 15;
    if (s.size() == 2 && (s[0] == 'd' || s[0] == 'a') && s[1] >= '0' && s[1] <= '7')
        return (s[0] == 'a' ? 8 : 0) + (s[1] - '0');
    return -1;
}

struct Asm {
    uint32_t pc;
    const SymbolLookup& symbols;
    std::string error;
    std::vector<uint16_t> words;

    bool fail(const std::string& e) { if (error.empty()) error = e; return false; }

    bool expr(const std::string& t, uint32_t& out) {
        dbgexpr::Context ctx;
        ctx.decimal = true;
        ctx.symbol = symbols;
        std::string err;
        if (!dbgexpr::eval(trim(t), ctx, out, &err)) return fail(err.empty() ? "Bad value: " + trim(t) : err);
        return true;
    }

    // Liste de registres de MOVEM : « D0-D3/A1/A6-A7 ».
    bool regList(const std::string& t, uint16_t& mask) {
        mask = 0;
        std::size_t i = 0;
        const std::string s = trim(t);
        while (i <= s.size()) {
            std::size_t j = s.find('/', i);
            if (j == std::string::npos) j = s.size();
            const std::string part = trim(s.substr(i, j - i));
            const std::size_t dash = part.find('-');
            int a = parseReg(dash == std::string::npos ? part : part.substr(0, dash));
            int b = dash == std::string::npos ? a : parseReg(part.substr(dash + 1));
            if (a < 0 || b < 0 || b < a) return false;
            for (int r = a; r <= b; ++r) mask = uint16_t(mask | (1u << r));
            i = j + 1;
        }
        return mask != 0;
    }

    // Index « Xn[.w|.l][*s] ».
    bool index(const std::string& t, Operand& op) {
        std::string s = lower(trim(t));
        op.xscale = 0;
        const std::size_t star = s.find('*');
        if (star != std::string::npos) {
            const std::string sc = trim(s.substr(star + 1));
            s = trim(s.substr(0, star));
            if (sc == "1") op.xscale = 0;
            else if (sc == "2") op.xscale = 1;
            else if (sc == "4") op.xscale = 2;
            else if (sc == "8") op.xscale = 3;
            else return fail("Index scale must be 1, 2, 4 or 8");
        }
        op.xlong = false;
        if (s.size() > 2 && s[s.size() - 2] == '.') {
            if (s.back() == 'l') op.xlong = true;
            else if (s.back() != 'w') return fail("Index size must be .w or .l");
            s.resize(s.size() - 2);
        }
        op.xreg = parseReg(s);
        if (op.xreg < 0) return fail("Bad index register: " + t);
        return true;
    }

    // Partage « a,b,c » au niveau zéro des parenthèses.
    static std::vector<std::string> splitTop(const std::string& s) {
        std::vector<std::string> out;
        int depth = 0;
        std::string cur;
        for (char c : s) {
            if (c == '(' || c == '[') ++depth;
            if (c == ')' || c == ']') --depth;
            if (c == ',' && depth == 0) { out.push_back(trim(cur)); cur.clear(); continue; }
            cur += c;
        }
        if (!trim(cur).empty() || !out.empty()) out.push_back(trim(cur));
        return out;
    }

    bool operand(const std::string& text, Operand& op) {
        const std::string t = trim(text);
        const std::string l = lower(t);
        if (t.empty()) return fail("Missing operand");
        if (l == "sr") { op.special = Special::Sr; return true; }
        if (l == "ccr") { op.special = Special::Ccr; return true; }
        if (l == "usp") { op.special = Special::Usp; return true; }
        if (const int r = parseReg(t); r >= 0) { op.mode = r < 8 ? DN : AN; op.reg = r & 7; return true; }
        if (t[0] == '#') { op.mode = IMM; return expr(t.substr(1), op.value); }
        if (l.size() >= 4 && l[0] == '-' && l[1] == '(' && l.back() == ')') {
            const int r = parseReg(t.substr(2, t.size() - 3));
            if (r < 8) return fail("Expected -(An)");
            op.mode = PRE; op.reg = r & 7; return true;
        }
        if (l.size() >= 4 && l[0] == '(' && l.substr(l.size() - 2) == ")+") {
            const int r = parseReg(t.substr(1, t.size() - 3));
            if (r < 8) return fail("Expected (An)+");
            op.mode = POST; op.reg = r & 7; return true;
        }
        // Forme parenthésée, éventuellement précédée d'un déplacement : « d(...) » ou « (...) ».
        if (t.back() == ')') {
            int depth = 0;
            std::size_t open = std::string::npos;
            for (std::size_t i = t.size(); i-- > 0;) {
                if (t[i] == ')') ++depth;
                else if (t[i] == '(' && --depth == 0) { open = i; break; }
            }
            if (open == std::string::npos) return fail("Unbalanced parentheses");
            const std::string outer = trim(t.substr(0, open));
            std::vector<std::string> in = splitTop(t.substr(open + 1, t.size() - open - 2));
            if (in.empty() || in.size() > 3) return fail("Bad addressing mode: " + t);
            // Registre de base : le premier élément qui est An ou PC.
            std::size_t base = 0;
            uint32_t disp = 0;
            bool hasDisp = false;
            if (in.size() >= 2 && parseReg(in[0]) < 0 && lower(in[0]) != "pc") {
                if (!expr(in[0], disp)) return false;
                hasDisp = true;
                base = 1;
            }
            if (!outer.empty()) {
                if (hasDisp) return fail("Two displacements: " + t);
                if (!expr(outer, disp)) return false;
                hasDisp = true;
            }
            const std::string b = lower(in[base]);
            const bool pc = b == "pc";
            const int r = parseReg(in[base]);
            if (!pc && r < 8) {
                if (in.size() == 1 && r < 0 && !hasDisp) {
                    // « (expr) » : absolu ; « (expr).w » n'existe pas ici.
                    op.mode = ABSL;
                    return expr(in[0], op.value);
                }
                return fail("Expected An or PC in " + t);
            }
            op.reg = r & 7;
            op.value = disp;
            op.pcTarget = pc && !outer.empty();
            const std::size_t rest = in.size() - base - 1;
            if (rest == 0) {
                op.mode = pc ? PCD : (hasDisp ? DISP : IND);
                if (pc && !hasDisp) op.value = 0;
                return true;
            }
            if (rest != 1) return fail("Bad addressing mode: " + t);
            op.mode = pc ? PCX : IDX;
            return index(in[base + 1], op);
        }
        // Absolu, taille imposée par .w ou .l.
        op.mode = ABSL;
        std::string v = t;
        if (l.size() > 2 && l[l.size() - 2] == '.' && (l.back() == 'w' || l.back() == 'l')) {
            op.mode = l.back() == 'w' ? ABSW : ABSL;
            v = t.substr(0, t.size() - 2);
        }
        if (!expr(v, op.value)) return false;
        if (op.mode == ABSW && !fitsWord(op.value))
            return fail("Address does not fit a sign-extended word: use .l");
        return true;
    }

    static bool fitsWord(uint32_t v) { return v <= 0xFFFFu || v >= 0xFFFF8000u; }
    static bool fitsSWord(uint32_t v) { return v <= 0x7FFFu || v >= 0xFFFF8000u; }
    static bool fitsByte(uint32_t v) { return v <= 0xFFu || v >= 0xFFFFFF80u; }
    static bool fitsSByte(uint32_t v) { return v <= 0x7Fu || v >= 0xFFFFFF80u; }

    // Champ mode/registre (6 bits) d'un opérande.
    static uint16_t eaField(const Operand& op) {
        switch (op.mode) {
            case DN:   return uint16_t(0 << 3 | op.reg);
            case AN:   return uint16_t(1 << 3 | op.reg);
            case IND:  return uint16_t(2 << 3 | op.reg);
            case POST: return uint16_t(3 << 3 | op.reg);
            case PRE:  return uint16_t(4 << 3 | op.reg);
            case DISP: return uint16_t(5 << 3 | op.reg);
            case IDX:  return uint16_t(6 << 3 | op.reg);
            case ABSW: return 070;
            case ABSL: return 071;
            case PCD:  return 072;
            case PCX:  return 073;
            case IMM:  return 074;
        }
        return 0;
    }

    // Mots d'extension d'un opérande, ajoutés à `words` (leur adresse en découle).
    // size : 1, 2 ou 4 octets pour un immédiat.
    bool ext(const Operand& op, int size) {
        const uint32_t at = pc + 2u * uint32_t(words.size());   // adresse du mot d'extension
        switch (op.mode) {
            case DISP:
                if (!fitsSWord(op.value) && !(op.value <= 0xFFFFu)) return fail("Displacement does not fit 16 bits");
                words.push_back(uint16_t(op.value));
                return true;
            case PCD: {
                const uint32_t d = op.pcTarget ? op.value - at : op.value;
                if (!fitsSWord(d) && !(!op.pcTarget && d <= 0xFFFFu)) return fail("PC displacement does not fit 16 bits");
                words.push_back(uint16_t(d));
                return true;
            }
            case IDX:
            case PCX: {
                const uint32_t d = op.mode == PCX && op.pcTarget ? op.value - at : op.value;
                if (!fitsSByte(d) && !(!op.pcTarget && d <= 0xFFu)) return fail("Index displacement does not fit 8 bits");
                words.push_back(uint16_t((op.xreg >= 8 ? 0x8000 : 0) | (op.xreg & 7) << 12 | (op.xlong ? 0x800 : 0)
                                         | op.xscale << 9 | (d & 0xFF)));
                return true;
            }
            case ABSW:
                words.push_back(uint16_t(op.value));
                return true;
            case ABSL:
                words.push_back(uint16_t(op.value >> 16));
                words.push_back(uint16_t(op.value));
                return true;
            case IMM:
                if (size == 4) { words.push_back(uint16_t(op.value >> 16)); words.push_back(uint16_t(op.value)); return true; }
                if (size == 2) {
                    if (!fitsWord(op.value)) return fail("Immediate does not fit a word");
                    words.push_back(uint16_t(op.value));
                    return true;
                }
                if (!fitsByte(op.value)) return fail("Immediate does not fit a byte");
                words.push_back(uint16_t(op.value & 0xFF));
                return true;
            default:
                return true;
        }
    }

    bool allowed(const Operand& op, uint32_t modes, const char* what) {
        if (op.special != Special::None || !(op.mode & modes)) return fail(std::string("Addressing mode not allowed for ") + what);
        return true;
    }

    // Opcode puis les extensions de un ou deux opérandes.
    bool emit(uint16_t opcode, const Operand* a, int sizeA, const Operand* b = nullptr, int sizeB = 0) {
        words.push_back(opcode);
        if (a && !ext(*a, sizeA)) return false;
        if (b && !ext(*b, sizeB)) return false;
        return true;
    }

    static int ccOf(const std::string& c) {
        static const char* const k[] = {"t", "f", "hi", "ls", "cc", "cs", "ne", "eq",
                                        "vc", "vs", "pl", "mi", "ge", "lt", "gt", "le"};
        for (int i = 0; i < 16; ++i) if (c == k[i]) return i;
        if (c == "hs") return 4;
        if (c == "lo") return 5;
        return -1;
    }

    bool run(const std::string& line);
};

bool Asm::run(const std::string& raw) {
    // Commentaire : « ; » (le désassembleur y met la cible d'un mode relatif au PC).
    std::string line = raw;
    if (const std::size_t semi = line.find(';'); semi != std::string::npos) line.resize(semi);
    line = trim(line);
    if (line.empty()) return fail("Nothing to assemble");
    std::size_t sp = 0;
    while (sp < line.size() && !std::isspace(static_cast<unsigned char>(line[sp]))) ++sp;
    std::string mn = lower(line.substr(0, sp));
    const std::vector<std::string> args = splitTop(trim(line.substr(sp)));
    char sz = 0;                                     // 'b', 'w', 'l', 's' ou 0
    if (const std::size_t dot = mn.find('.'); dot != std::string::npos) {
        const std::string s = mn.substr(dot + 1);
        mn.resize(dot);
        if (s.size() != 1 || !std::strchr("bwls", s[0])) return fail("Unknown size ." + s);
        sz = s[0];
    }
    const int nargs = int(args.size());
    std::vector<Operand> ops(static_cast<std::size_t>(nargs));
    // dc.* : des valeurs, pas des opérandes.
    if (mn == "dc") {
        if (nargs == 0) return fail("dc expects values");
        std::vector<uint8_t> bytes;
        for (const std::string& a : args) {
            uint32_t v = 0;
            if (!expr(a, v)) return false;
            if (sz == 'b') { if (!fitsByte(v)) return fail("Value does not fit a byte"); bytes.push_back(uint8_t(v)); }
            else if (sz == 'l') { for (int s = 24; s >= 0; s -= 8) bytes.push_back(uint8_t(v >> s)); }
            else { if (!fitsWord(v)) return fail("Value does not fit a word"); bytes.push_back(uint8_t(v >> 8)); bytes.push_back(uint8_t(v)); }
        }
        if (bytes.size() & 1) bytes.push_back(0);   // le flux d'instructions reste pair
        for (std::size_t i = 0; i < bytes.size(); i += 2) words.push_back(uint16_t(bytes[i] << 8 | bytes[i + 1]));
        return true;
    }
    // Opérandes de branchement et listes de MOVEM : lus à part.
    const bool branchLike = (mn.size() >= 2 && mn[0] == 'b' && (ccOf(mn.substr(1)) >= 2 || mn == "bra" || mn == "bsr"))
                            || (mn.size() >= 3 && mn[0] == 'd' && mn[1] == 'b');
    if (!branchLike) {
        for (int i = 0; i < nargs; ++i) {
            if (mn == "movem") {
                uint16_t m = 0;
                if (parseReg(args[std::size_t(i)]) >= 0 || args[std::size_t(i)].find('/') != std::string::npos
                    || (args[std::size_t(i)].find('-') != std::string::npos && args[std::size_t(i)].find('(') == std::string::npos)) {
                    if (!regList(args[std::size_t(i)], m)) return fail("Bad register list: " + args[std::size_t(i)]);
                    ops[std::size_t(i)].special = Special::RegList;
                    ops[std::size_t(i)].list = m;
                    continue;
                }
            }
            if (!operand(args[std::size_t(i)], ops[std::size_t(i)])) return false;
        }
    }
    auto need = [&](int n) { return nargs == n ? true : fail(mn + " expects " + std::to_string(n) + " operand(s)"); };
    const int size = sz == 'b' ? 1 : sz == 'l' ? 4 : 2;        // .w par défaut
    const uint16_t sbits = uint16_t(size == 1 ? 0 : size == 2 ? 1 : 2);   // champ taille standard (bits 6-7)
    auto noSize = [&] { return sz == 0 || sz == 'w' ? true : fail(mn + " has no ." + std::string(1, sz) + " form"); };
    auto byteNoAn = [&](const Operand& o) { return !(size == 1 && o.mode == AN && o.special == Special::None)
                                                ? true : fail("Byte operations cannot use an address register"); };

    // ---- Sans opérande ---------------------------------------------------------
    static const struct { const char* name; uint16_t op; } kBare[] = {
        {"nop", 0x4E71}, {"rts", 0x4E75}, {"rte", 0x4E73}, {"rtr", 0x4E77}, {"reset", 0x4E70},
        {"trapv", 0x4E76}, {"illegal", 0x4AFC},
    };
    for (const auto& b : kBare)
        if (mn == b.name) { if (!need(0)) return false; words.push_back(b.op); return true; }

    // ---- Branchements ------------------------------------------------------------
    if (branchLike && mn[0] == 'b') {
        if (!need(1)) return false;
        const int cc = mn == "bra" ? 0 : mn == "bsr" ? 1 : ccOf(mn.substr(1));
        uint32_t target = 0;
        if (!expr(args[0], target)) return false;
        const uint32_t d = target - (pc + 2);
        const bool shortOk = fitsSByte(d) && d != 0 && (d & 0xFF) != 0xFF;
        if (sz == 's' || sz == 'b') {
            if (!shortOk) return fail("Short branch out of range (or zero): use .w");
            words.push_back(uint16_t(0x6000 | cc << 8 | (d & 0xFF)));
            return true;
        }
        if (sz == 'l') return fail("Long branches need a 68020");
        if (shortOk && sz != 'w') { words.push_back(uint16_t(0x6000 | cc << 8 | (d & 0xFF))); return true; }
        if (!fitsSWord(d)) return fail("Branch out of range");
        words.push_back(uint16_t(0x6000 | cc << 8));
        words.push_back(uint16_t(d));
        return true;
    }
    if (branchLike) {   // DBcc Dn, cible
        const int cc = mn == "dbra" ? 1 : ccOf(mn.substr(2));
        if (cc < 0) return fail("Unknown instruction: " + mn);
        if (!need(2)) return false;
        const int r = parseReg(args[0]);
        if (r < 0 || r >= 8) return fail("DBcc counts in a data register");
        uint32_t target = 0;
        if (!expr(args[1], target)) return false;
        const uint32_t d = target - (pc + 2);
        if (!fitsSWord(d)) return fail("Branch out of range");
        words.push_back(uint16_t(0x50C8 | cc << 8 | r));
        words.push_back(uint16_t(d));
        return true;
    }
    // Scc <ea>
    if (mn.size() >= 2 && mn[0] == 's' && ccOf(mn.substr(1)) >= 0 && mn != "sub" && mn != "subq" && mn != "suba"
        && mn != "subi" && mn != "subx" && mn != "swap" && mn != "stop" && mn != "sbcd") {
        if (!need(1) || !allowed(ops[0], DALT, "Scc")) return false;
        return emit(uint16_t(0x50C0 | ccOf(mn.substr(1)) << 8 | eaField(ops[0])), &ops[0], 0);
    }

    // ---- Un opérande ---------------------------------------------------------------
    if (mn == "trap") {
        if (!need(1) || ops[0].mode != IMM || ops[0].value > 15) return fail("trap expects #0 to #15");
        words.push_back(uint16_t(0x4E40 | ops[0].value));
        return true;
    }
    if (mn == "stop") {
        if (!need(1) || ops[0].mode != IMM) return fail("stop expects #immediate");
        return emit(0x4E72, &ops[0], 2);
    }
    if (mn == "swap" || mn == "ext" || mn == "unlk") {
        if (!need(1)) return false;
        const bool an = mn == "unlk";
        if (ops[0].special != Special::None || ops[0].mode != (an ? AN : DN)) return fail(mn + (an ? " expects An" : " expects Dn"));
        if (mn == "swap") { if (!noSize()) return false; words.push_back(uint16_t(0x4840 | ops[0].reg)); }
        else if (mn == "unlk") words.push_back(uint16_t(0x4E58 | ops[0].reg));
        else {
            if (sz == 'b') return fail("ext.b needs a 68020 (extb)");
            words.push_back(uint16_t((size == 4 ? 0x48C0 : 0x4880) | ops[0].reg));
        }
        return true;
    }
    if (mn == "link") {
        if (!need(2) || ops[0].special != Special::None || ops[0].mode != AN || ops[1].mode != IMM)
            return fail("link expects An, #displacement");
        if (sz == 'l') return fail("link.l needs a 68020");
        if (!fitsSWord(ops[1].value) && ops[1].value > 0xFFFFu) return fail("Displacement does not fit 16 bits");
        return emit(uint16_t(0x4E50 | ops[0].reg), &ops[1], 2);
    }
    if (mn == "jmp" || mn == "jsr" || mn == "pea" || mn == "nbcd" || mn == "tas") {
        if (!need(1)) return false;
        const uint32_t modes = (mn == "nbcd" || mn == "tas") ? DALT : CTRL;
        if (!allowed(ops[0], modes, mn.c_str())) return false;
        const uint16_t base = mn == "jmp" ? 0x4EC0 : mn == "jsr" ? 0x4E80 : mn == "pea" ? 0x4840 : mn == "nbcd" ? 0x4800 : 0x4AC0;
        return emit(uint16_t(base | eaField(ops[0])), &ops[0], 0);
    }
    if (mn == "clr" || mn == "neg" || mn == "negx" || mn == "not" || mn == "tst") {
        if (!need(1) || !allowed(ops[0], DALT, mn.c_str())) return false;
        const uint16_t base = mn == "negx" ? 0x4000 : mn == "clr" ? 0x4200 : mn == "neg" ? 0x4400 : mn == "not" ? 0x4600 : 0x4A00;
        return emit(uint16_t(base | sbits << 6 | eaField(ops[0])), &ops[0], 0);
    }

    // ---- Décalages et rotations ---------------------------------------------------
    static const char* const kShift[] = {"as", "ls", "rox", "ro"};
    for (int type = 0; type < 4; ++type) {
        const std::string t = kShift[type];
        if (mn != t + "l" && mn != t + "r") continue;
        const int left = mn.back() == 'l' ? 1 : 0;
        if (nargs == 1 && ops[0].special == Special::None && ops[0].mode == DN) {   // « asl Dn » = #1
            Operand one; one.mode = IMM; one.value = 1;
            ops.insert(ops.begin(), one);
        } else if (nargs == 1) {
            if (sz && sz != 'w') return fail("Memory shifts are word-sized");
            if (!allowed(ops[0], MALT, "a memory shift")) return false;
            return emit(uint16_t(0xE0C0 | type << 9 | left << 8 | eaField(ops[0])), &ops[0], 0);
        } else if (!need(2)) {
            return false;
        }
        if (ops[1].special != Special::None || ops[1].mode != DN) return fail("Register shifts work on Dn");
        if (ops[0].mode == IMM) {
            if (ops[0].value < 1 || ops[0].value > 8) return fail("Shift count must be #1 to #8");
            words.push_back(uint16_t(0xE000 | (ops[0].value & 7) << 9 | left << 8 | sbits << 6 | type << 3 | ops[1].reg));
            return true;
        }
        if (ops[0].special != Special::None || ops[0].mode != DN) return fail("Shift count is #n or Dn");
        words.push_back(uint16_t(0xE020 | ops[0].reg << 9 | left << 8 | sbits << 6 | type << 3 | ops[1].reg));
        return true;
    }

    // ---- Deux opérandes ------------------------------------------------------------
    if (mn == "moveq") {
        if (!need(2) || ops[0].mode != IMM || ops[1].special != Special::None || ops[1].mode != DN)
            return fail("moveq expects #immediate, Dn");
        if (!fitsSByte(ops[0].value) && ops[0].value > 0xFFu) return fail("moveq takes -128 to 255");
        words.push_back(uint16_t(0x7000 | ops[1].reg << 9 | (ops[0].value & 0xFF)));
        return true;
    }
    if (mn == "move" || mn == "movea") {
        if (!need(2)) return false;
        const Operand& s = ops[0];
        const Operand& d = ops[1];
        if (s.special == Special::Sr) {                               // move SR, <ea>
            if (!noSize() || !allowed(d, DALT, "move from SR")) return false;
            return emit(uint16_t(0x40C0 | eaField(d)), &d, 0);
        }
        if (s.special == Special::Ccr) return fail("move from CCR needs a 68010");
        if (d.special == Special::Ccr || d.special == Special::Sr) {   // move <ea>, CCR/SR
            if (!noSize() || !allowed(s, DATA, "move to CCR or SR")) return false;
            return emit(uint16_t((d.special == Special::Ccr ? 0x44C0 : 0x46C0) | eaField(s)), &s, 2);
        }
        if (d.special == Special::Usp) {
            if (s.special != Special::None || s.mode != AN) return fail("move to USP takes An");
            words.push_back(uint16_t(0x4E60 | s.reg));
            return true;
        }
        if (s.special == Special::Usp) {
            if (d.special != Special::None || d.mode != AN) return fail("move from USP takes An");
            words.push_back(uint16_t(0x4E68 | d.reg));
            return true;
        }
        if (!allowed(s, ALL, "move") || !byteNoAn(s)) return false;
        if (d.special != Special::None) return fail("Bad destination");
        if (d.mode == AN) {
            if (size == 1) return fail("movea has no byte form");
        } else if (mn == "movea") {
            return fail("movea expects An");
        } else if (!allowed(d, DALT, "a move destination")) {
            return false;
        }
        const uint16_t msz = uint16_t(size == 1 ? 1 : size == 4 ? 2 : 3);
        const uint16_t dst = uint16_t((eaField(d) & 7) << 9 | (eaField(d) >> 3) << 6);
        return emit(uint16_t(msz << 12 | dst | eaField(s)), &s, size, &d, 0);
    }
    if (mn == "movem") {
        if (!need(2)) return false;
        const uint16_t szb = size == 4 ? 0x40 : 0;
        if (sz == 'b') return fail("movem has no byte form");
        if (ops[0].special == Special::RegList) {                     // registres → mémoire
            const Operand& d = ops[1];
            if (!allowed(d, CALT | PRE, "movem to memory")) return false;
            uint16_t m = ops[0].list;
            if (d.mode == PRE) {                                      // ordre inversé : bit 0 = A7
                uint16_t r = 0;
                for (int i = 0; i < 16; ++i) if (m & (1u << i)) r = uint16_t(r | (1u << (15 - i)));
                m = r;
            }
            words.push_back(uint16_t(0x4880 | szb | eaField(d)));
            words.push_back(m);
            return ext(d, 0);
        }
        if (ops[1].special != Special::RegList) return fail("movem expects a register list");
        const Operand& s = ops[0];
        if (!allowed(s, CTRL | POST, "movem from memory")) return false;
        words.push_back(uint16_t(0x4C80 | szb | eaField(s)));
        words.push_back(ops[1].list);
        return ext(s, 0);
    }
    if (mn == "movep") {
        if (!need(2)) return false;
        if (sz == 'b') return fail("movep is .w or .l");
        const bool toMem = ops[0].mode == DN && ops[0].special == Special::None;
        const Operand& r = toMem ? ops[0] : ops[1];
        Operand m = toMem ? ops[1] : ops[0];
        if (r.special != Special::None || r.mode != DN) return fail("movep moves to or from Dn");
        if (m.special != Special::None || (m.mode != DISP && m.mode != IND)) return fail("movep expects (d,An)");
        if (m.mode == IND) { m.mode = DISP; m.value = 0; }
        const uint16_t opm = uint16_t((toMem ? 6 : 4) + (size == 4 ? 1 : 0));
        return emit(uint16_t(r.reg << 9 | opm << 6 | 1 << 3 | m.reg), &m, 0);
    }
    if (mn == "lea" || mn == "chk") {
        if (!need(2)) return false;
        const bool lea = mn == "lea";
        if (lea && sz && sz != 'l') return fail("lea is .l");
        if (!lea && sz == 'l') return fail("chk.l needs a 68020");
        if (ops[1].special != Special::None || ops[1].mode != (lea ? AN : DN)) return fail(lea ? "lea loads An" : "chk checks Dn");
        if (!allowed(ops[0], lea ? CTRL : DATA, mn.c_str())) return false;
        return emit(uint16_t((lea ? 0x41C0 : 0x4180) | ops[1].reg << 9 | eaField(ops[0])), &ops[0], 2);
    }
    if (mn == "exg") {
        if (!need(2) || ops[0].special != Special::None || ops[1].special != Special::None
            || !(ops[0].mode & (DN | AN)) || !(ops[1].mode & (DN | AN)))
            return fail("exg swaps two registers");
        const Operand* x = &ops[0];
        const Operand* y = &ops[1];
        if (x->mode == AN && y->mode == DN) std::swap(x, y);
        const uint16_t opm = x->mode == DN && y->mode == DN ? 0x40 : x->mode == AN ? 0x48 : 0x88;
        words.push_back(uint16_t(0xC100 | x->reg << 9 | opm | y->reg));
        return true;
    }
    if (mn == "mulu" || mn == "muls" || mn == "divu" || mn == "divs") {
        if (!need(2)) return false;
        if (sz == 'l') return fail(mn + ".l needs a 68020");
        if (ops[1].special != Special::None || ops[1].mode != DN) return fail(mn + " works into Dn");
        if (!allowed(ops[0], DATA, mn.c_str())) return false;
        const uint16_t base = mn == "mulu" ? 0xC0C0 : mn == "muls" ? 0xC1C0 : mn == "divu" ? 0x80C0 : 0x81C0;
        return emit(uint16_t(base | ops[1].reg << 9 | eaField(ops[0])), &ops[0], 2);
    }
    if (mn == "abcd" || mn == "sbcd" || mn == "addx" || mn == "subx") {
        if (!need(2)) return false;
        const bool bcd = mn == "abcd" || mn == "sbcd";
        if (bcd && sz && sz != 'b') return fail(mn + " is byte-sized");
        const uint16_t base = mn == "abcd" ? 0xC100 : mn == "sbcd" ? 0x8100 : mn == "addx" ? 0xD100 : 0x9100;
        const uint16_t s6 = bcd ? 0 : uint16_t(sbits << 6);
        const Operand& s = ops[0];
        const Operand& d = ops[1];
        if (s.special != Special::None || d.special != Special::None) return fail(mn + ": Dy, Dx or -(Ay), -(Ax)");
        if (s.mode == DN && d.mode == DN) { words.push_back(uint16_t(base | s6 | d.reg << 9 | s.reg)); return true; }
        if (s.mode == PRE && d.mode == PRE) { words.push_back(uint16_t(base | s6 | 8 | d.reg << 9 | s.reg)); return true; }
        return fail(mn + ": Dy, Dx or -(Ay), -(Ax)");
    }
    if (mn == "cmpm") {
        if (!need(2) || ops[0].mode != POST || ops[1].mode != POST || ops[0].special != Special::None
            || ops[1].special != Special::None)
            return fail("cmpm expects (Ay)+, (Ax)+");
        words.push_back(uint16_t(0xB108 | ops[1].reg << 9 | sbits << 6 | ops[0].reg));
        return true;
    }
    if (mn == "addq" || mn == "subq") {
        if (!need(2) || ops[0].mode != IMM) return fail(mn + " expects #1 to #8, <ea>");
        if (ops[0].value < 1 || ops[0].value > 8) return fail(mn + " takes #1 to #8");
        if (!allowed(ops[1], ALTER, mn.c_str()) || !byteNoAn(ops[1])) return false;
        return emit(uint16_t(0x5000 | (ops[0].value & 7) << 9 | (mn == "subq" ? 0x100 : 0) | sbits << 6 | eaField(ops[1])),
                    &ops[1], 0);
    }
    // Immédiats : ORI, ANDI, SUBI, ADDI, EORI, CMPI (et vers CCR, SR).
    static const struct { const char* name; uint16_t base; } kImm[] = {
        {"ori", 0x0000}, {"andi", 0x0200}, {"subi", 0x0400}, {"addi", 0x0600}, {"eori", 0x0A00}, {"cmpi", 0x0C00},
    };
    auto immediate = [&](uint16_t base, const char* name) {
        const Operand& d = ops[1];
        if (d.special == Special::Ccr || d.special == Special::Sr) {
            if (base != 0x0000 && base != 0x0200 && base != 0x0A00) return fail(std::string(name) + " cannot target CCR or SR");
            const bool ccr = d.special == Special::Ccr;
            if (ccr && sz && sz != 'b') return fail("CCR is byte-sized");
            if (!ccr && sz && sz != 'w') return fail("SR is word-sized");
            return emit(uint16_t(base | (ccr ? 0x3C : 0x7C)), &ops[0], ccr ? 1 : 2);
        }
        if (!allowed(d, DALT, name)) return false;
        return emit(uint16_t(base | sbits << 6 | eaField(d)), &ops[0], size, &d, 0);
    };
    for (const auto& k : kImm)
        if (mn == k.name) {
            if (!need(2) || ops[0].mode != IMM) return fail(mn + " expects #immediate, <ea>");
            return immediate(k.base, k.name);
        }
    // Familles ADD, SUB, AND, OR, CMP, EOR (et A : ADDA, SUBA, CMPA).
    if (mn == "adda" || mn == "suba" || mn == "cmpa") {
        if (!need(2)) return false;
        if (sz == 'b') return fail(mn + " has no byte form");
        if (ops[1].special != Special::None || ops[1].mode != AN) return fail(mn + " works into An");
        if (!allowed(ops[0], ALL, mn.c_str())) return false;
        const uint16_t base = mn == "adda" ? 0xD0C0 : mn == "suba" ? 0x90C0 : 0xB0C0;
        return emit(uint16_t(base | (size == 4 ? 0x100 : 0) | ops[1].reg << 9 | eaField(ops[0])), &ops[0], size);
    }
    if (mn == "add" || mn == "sub" || mn == "and" || mn == "or" || mn == "cmp" || mn == "eor") {
        if (!need(2)) return false;
        const Operand& s = ops[0];
        const Operand& d = ops[1];
        if (d.special == Special::Ccr || d.special == Special::Sr) {
            if (s.mode != IMM) return fail("Only an immediate goes to CCR or SR");
            return immediate(mn == "and" ? 0x0200 : mn == "or" ? 0x0000 : mn == "eor" ? 0x0A00 : 0xFFFF,
                             mn.c_str());
        }
        const uint16_t base = mn == "add" ? 0xD000 : mn == "sub" ? 0x9000 : mn == "and" ? 0xC000
                            : mn == "or" ? 0x8000 : 0xB000;
        if (d.special == Special::None && d.mode == AN && (mn == "add" || mn == "sub" || mn == "cmp")) {
            if (size == 1) return fail("Byte operations cannot use an address register");
            if (!allowed(s, ALL, mn.c_str())) return false;
            return emit(uint16_t((base | 0xC0) | (size == 4 ? 0x100 : 0) | d.reg << 9 | eaField(s)), &s, size);
        }
        if (mn == "eor") {
            if (s.special != Special::None || s.mode != DN) {
                if (s.mode == IMM) return immediate(0x0A00, "eori");
                return fail("eor takes Dn, <ea>");
            }
            if (!allowed(d, DALT, "eor")) return false;
            return emit(uint16_t(0xB100 | s.reg << 9 | sbits << 6 | eaField(d)), &d, 0);
        }
        if (d.special == Special::None && d.mode == DN) {             // <ea>, Dn
            const uint32_t src = (mn == "and" || mn == "or") ? DATA : ALL;
            if (!allowed(s, src, mn.c_str()) || !byteNoAn(s)) return false;
            return emit(uint16_t(base | d.reg << 9 | sbits << 6 | eaField(s)), &s, size);
        }
        if (mn == "cmp") {
            if (s.mode == IMM) return immediate(0x0C00, "cmpi");
            return fail("cmp compares into Dn or An");
        }
        if (s.mode == IMM) return immediate(mn == "add" ? 0x0600 : mn == "sub" ? 0x0400 : mn == "and" ? 0x0200 : 0x0000,
                                            mn.c_str());
        if (s.special != Special::None || s.mode != DN) return fail(mn + ": <ea>, Dn or Dn, <ea>");
        if (!allowed(d, MALT, mn.c_str())) return false;
        return emit(uint16_t(base | s.reg << 9 | (4 + sbits) << 6 | eaField(d)), &d, 0);
    }
    // Bits : BTST, BCHG, BCLR, BSET.
    if (mn == "btst" || mn == "bchg" || mn == "bclr" || mn == "bset") {
        if (!need(2)) return false;
        const int k = mn == "btst" ? 0 : mn == "bchg" ? 1 : mn == "bclr" ? 2 : 3;
        const Operand& d = ops[1];
        if (ops[0].mode == IMM && ops[0].special == Special::None) {
            if (!allowed(d, k == 0 ? (DATA & ~IMM) : DALT, mn.c_str())) return false;
            if (ops[0].value > 0xFF) return fail("Bit number too large");
            return emit(uint16_t(0x0800 | k << 6 | eaField(d)), &ops[0], 1, &d, 0);
        }
        if (ops[0].special != Special::None || ops[0].mode != DN) return fail(mn + " takes #n or Dn");
        if (!allowed(d, k == 0 ? DATA : DALT, mn.c_str())) return false;
        return emit(uint16_t(0x0100 | ops[0].reg << 9 | k << 6 | eaField(d)), &d, 1);
    }
    return fail("Unknown or unsupported instruction: " + mn);
}

}  // namespace

Result assemble(const std::string& line, uint32_t pc, const SymbolLookup& symbols) {
    Asm a{pc, symbols, {}, {}};
    Result r;
    r.ok = a.run(line);
    if (!r.ok) {
        r.error = a.error.empty() ? "Cannot assemble this line" : a.error;
        return r;
    }
    for (uint16_t w : a.words) {
        r.bytes.push_back(uint8_t(w >> 8));
        r.bytes.push_back(uint8_t(w));
    }
    return r;
}

}  // namespace neost::m68kasm
