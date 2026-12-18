// Débogueur du bureau, outils : expressions (core/DebugExpr).
#include "core/DebugExpr.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[debugger-tools] FAIL: %s\n", what.c_str()); }
}

void testExpr() {
    namespace de = neost::dbgexpr;
    de::Context c;
    c.reg = [](const std::string& n, uint32_t& v) {
        if (n == "a0") { v = 0x1000; return true; }
        if (n == "a7" || n == "sp") { v = 0x2000; return true; }
        if (n == "pc") { v = 0xFC0030; return true; }
        if (n == "d1") { v = 4; return true; }
        return false;
    };
    c.symbol = [](const std::string& n, uint32_t& v) {
        if (n == "start") { v = 0x30000; return true; }
        if (n == "add") { v = 0x40000; return true; }
        return false;
    };
    c.readLong = [](uint32_t a, uint32_t& v) { if (a != 0x2000) return false; v = 0x00FC1234; return true; };
    uint32_t v = 0;
    std::string err;
    check(de::eval("a0+$10", c, v) && v == 0x1010, "a0+$10");
    check(de::eval("$a0", c, v) && v == 0xA0, "$a0 : adresse, pas le registre");
    check(de::eval("start+#16", c, v) && v == 0x30010, "symbole + decimal");
    check(de::eval("add", c, v) && v == 0x40000, "symbole avant l'hexadecimal");
    check(de::eval("beef", c, v) && v == 0xBEEF, "hexadecimal nu");
    check(de::eval("[sp]", c, v) && v == 0x00FC1234, "[sp] : long lu a l'adresse");
    check(de::eval("[sp]+2", c, v) && v == 0x00FC1236, "[sp]+2");
    check(de::eval("-1", c, v) && v == 0xFFFFFFFFu, "-1");
    check(de::eval("(a0+d1)-2", c, v) && v == 0x1002, "parentheses");
    check(de::eval("%101", c, v) && v == 5, "binaire");
    check(!de::eval("nosuchname", c, v, &err) && err.find("Unknown symbol") != std::string::npos, "symbole inconnu");
    check(!de::eval("[a0]", c, v, &err), "lecture refusee");
    check(!de::eval("1 2", c, v, &err), "texte en trop");
    check(!de::eval("123456789", c, v, &err), "plus de 32 bits");
    de::Context d;
    d.decimal = true;
    check(de::eval("16", d, v) && v == 16, "mode decimal");
    check(!de::eval("beef", d, v), "mode decimal : pas d'hexadecimal nu");
    check(de::registerIndex("SP") == 15 && de::registerIndex("usp") == 18 && de::registerIndex("d8") == -1, "noms de registres");
}

}  // namespace

int testDebuggerTools() {
    testExpr();
    std::printf("[debugger-tools] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
