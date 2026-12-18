// Débogueur, lot 4 : adresse effective, branchement pris ou non et cible à suivre
// (core/M68kOperand), sur le texte réel du désassembleur de Moira (68000 et 68030).
#include "core/M68kOperand.hpp"
#include "core/Machine.hpp"

#include <cstdio>
#include <memory>
#include <vector>

namespace mo = neost::m68kop;

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[operand-flow] FAIL: %s\n", what); }
}

// Instruction posée en RAM, désassemblée par Moira : texte et mots.
struct Insn {
    std::string text;
    std::vector<uint16_t> words;
    uint32_t addr = 0;
    mo::Words view() const { return {addr, words.data(), int(words.size())}; }
};
Insn place(Machine& m, uint32_t addr, std::initializer_list<uint16_t> w) {
    Insn i;
    i.addr = addr;
    uint32_t a = addr;
    for (uint16_t v : w) { m.bus.write16(a, v); a += 2; i.words.push_back(v); }
    char t[256];
    m.cpu.disassemble(t, addr);
    i.text = t;
    return i;
}

std::optional<uint32_t> eaOf(const Insn& i, int op, const mo::Regs& r, uint32_t mask = 0xFFFFFF) {
    const mo::Line l = mo::parse(i.text.c_str());
    if (op >= int(l.ops.size())) return std::nullopt;
    return mo::effectiveAddress(l, l.ops[std::size_t(op)], r, i.view(), mask);
}

bool readStack(void* ctx, uint32_t a, uint32_t& v) {
    const auto* mem = static_cast<const std::vector<uint8_t>*>(ctx);
    if (a + 3 >= mem->size()) return false;
    v = uint32_t((*mem)[a]) << 24 | uint32_t((*mem)[a + 1]) << 16 | uint32_t((*mem)[a + 2]) << 8 | (*mem)[a + 3];
    return true;
}

void test68000() {
    auto m = std::make_unique<Machine>(1u << 20, CpuCore::Moira, MachineType::St);
    mo::Regs r;
    r.a[0] = 0x20000; r.a[1] = 0x30000; r.a[7] = 0x8000;
    r.d[1] = 0x0000FFFE;            // .w = -2
    check(eaOf(place(*m, 0x10000, {0x2010}), 0, r) == 0x20000u, "(A0)");
    check(eaOf(place(*m, 0x10000, {0x2018}), 0, r) == 0x20000u, "(A0)+ : avant l'increment");
    check(eaOf(place(*m, 0x10000, {0x2020}), 0, r) == 0x1FFFCu, "-(A0).l : A0 - 4");
    check(eaOf(place(*m, 0x10000, {0x1F00}), 1, r) == 0x7FFEu, "move.b D0,-(A7) : A7 - 2");
    check(eaOf(place(*m, 0x10000, {0x3029, 0x000C}), 0, r) == 0x3000Cu, "($c,A1)");
    check(eaOf(place(*m, 0x10000, {0x2030, 0x10FC}), 0, r) == 0x1FFFAu, "(-4,A0,D1.w) : index etendu en signe");
    check(eaOf(place(*m, 0x10000, {0x2030, 0x1A04}), 0, r) == 0x30002u, "(4,A0,D1.l*2) sur 68000 : echelle ignoree");
    check(eaOf(place(*m, 0x10000, {0x3038, 0x8007}), 0, r) == 0xFF8007u, "abs.W etendu");
    check(eaOf(place(*m, 0x10000, {0x2039, 0x00FF, 0x8240}), 0, r) == 0xFF8240u, "abs.L");
    check(eaOf(place(*m, 0x10000, {0x41FA, 0x0010}), 0, r) == 0x10012u, "(d16,PC) : base = mot d'extension");
    // (d8,PC,Xn) apres un immediat : la base est le mot d'extension bref, pas l'opcode + 2.
    r.d[1] = 4;
    check(eaOf(place(*m, 0x10000, {0x4EFB, 0x1006}), 0, r) == 0x1000Cu, "jmp (6,PC,D1.w)");
    check(!eaOf(place(*m, 0x10000, {0x7001}), 0, r), "moveq : pas d'adresse");
    check(!mo::accessesOperand(mo::parse(place(*m, 0x10000, {0x41FA, 0x0010}).text.c_str())), "lea : adresse seule");
    check(mo::accessesOperand(mo::parse(place(*m, 0x10000, {0x3029, 0x000C}).text.c_str())), "move.w : valeur lue");

    // Conditions (table 3-19) : N=8 Z=4 V=2 C=1.
    check(*mo::conditionTrue("eq", 0x04) && !*mo::conditionTrue("ne", 0x04), "eq / ne");
    check(*mo::conditionTrue("lt", 0x08) && !*mo::conditionTrue("lt", 0x0A), "lt : N xor V");
    check(*mo::conditionTrue("gt", 0x0A) && !*mo::conditionTrue("gt", 0x0E), "gt : Z nul et N == V");
    check(*mo::conditionTrue("hi", 0x00) && !*mo::conditionTrue("hi", 0x01) && !*mo::conditionTrue("hi", 0x04), "hi");
    check(*mo::conditionTrue("le", 0x04) && *mo::conditionTrue("le", 0x02), "le");
    check(!mo::conditionTrue("et", 0).has_value(), "condition inconnue : rien");

    // Branchements, à la ligne du PC et ailleurs.
    Insn beq = place(*m, 0x10000, {0x6700, 0x0010});
    mo::Regs z = r; z.sr = 0x2704;
    mo::Branch b = mo::branch(mo::parse(beq.text.c_str()), z, beq.view(), true, 0xFFFFFF);
    check(b.is && b.taken == true && b.target == 0x10012u, "beq pris, cible");
    z.sr = 0x2700;
    b = mo::branch(mo::parse(beq.text.c_str()), z, beq.view(), true, 0xFFFFFF);
    check(b.taken == false, "beq non pris");
    b = mo::branch(mo::parse(beq.text.c_str()), z, beq.view(), false, 0xFFFFFF);
    check(b.is && !b.taken.has_value() && b.target == 0x10012u, "hors de la ligne du PC : cible sans verdict");
    Insn dbra = place(*m, 0x10000, {0x51C8, 0xFFFC});
    mo::Regs d = r; d.d[0] = 3;
    check(mo::branch(mo::parse(dbra.text.c_str()), d, dbra.view(), true, 0xFFFFFF).taken == true, "dbra D0=3 : boucle");
    d.d[0] = 0x12340000;
    check(mo::branch(mo::parse(dbra.text.c_str()), d, dbra.view(), true, 0xFFFFFF).taken == false, "dbra D0.w=0 : sortie");
    Insn dbeq = place(*m, 0x10000, {0x57C8, 0xFFFE});
    d.d[0] = 5; d.sr = 0x04;
    check(mo::branch(mo::parse(dbeq.text.c_str()), d, dbeq.view(), true, 0xFFFFFF).taken == false, "dbeq Z=1 : sortie");
    // RTS, RTE : la pile.
    std::vector<uint8_t> mem(0x9000, 0);
    mem[0x8000] = 0x00; mem[0x8001] = 0xFC; mem[0x8002] = 0x12; mem[0x8003] = 0x34;
    mem[0x8004] = 0x00; mem[0x8005] = 0xFC; mem[0x8006] = 0x56; mem[0x8007] = 0x78;
    Insn rts = place(*m, 0x10000, {0x4E75});
    check(mo::followTarget(mo::parse(rts.text.c_str()), r, rts.view(), true, 0xFFFFFF, readStack, &mem) == 0xFC1234u,
          "rts : adresse de retour au sommet de la pile");
    Insn rte = place(*m, 0x10000, {0x4E73});
    r.a[7] = 0x8002;   // SR puis PC
    check(mo::followTarget(mo::parse(rte.text.c_str()), r, rte.view(), true, 0xFFFFFF, readStack, &mem) == 0xFC5678u,
          "rte : le long apres le mot SR");
    check(!mo::followTarget(mo::parse(rts.text.c_str()), r, rts.view(), false, 0xFFFFFF, readStack, &mem),
          "rts hors de la ligne du PC : rien");
    Insn jsr = place(*m, 0x10000, {0x4EB9, 0x00FC, 0x1234});
    check(mo::followTarget(mo::parse(jsr.text.c_str()), r, jsr.view(), false, 0xFFFFFF) == 0xFC1234u, "jsr abs.L");
    Insn jsrA0 = place(*m, 0x10000, {0x4E90});
    check(!mo::followTarget(mo::parse(jsrA0.text.c_str()), r, jsrA0.view(), false, 0xFFFFFF)
              && mo::followTarget(mo::parse(jsrA0.text.c_str()), r, jsrA0.view(), true, 0xFFFFFF) == 0x20000u,
          "jsr (A0) : suivi seulement sur la ligne du PC");
    Insn mv = place(*m, 0x10000, {0x3029, 0x000C});
    check(mo::followTarget(mo::parse(mv.text.c_str()), r, mv.view(), true, 0xFFFFFF) == 0x3000Cu, "operande memoire suivi");
}

void test68030() {
    auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Falcon);
    mo::Regs r;
    r.cpu030 = true;
    r.a[0] = 0x20000; r.d[1] = 1;
    check(eaOf(place(*m, 0x10000, {0x2030, 0x1A04}), 0, r) == 0x20006u, "(4,A0,D1.l*2) sur 68030 : echelle appliquee");
    check(!eaOf(place(*m, 0x10000, {0x2030, 0x0171, 0x0010, 0x0004}), 0, r), "indirect memoire : rien plutot que faux");
    // Format complet sans indirection : ($100000,A0,D1.l*4) = A0 + $100000 + 4.
    check(eaOf(place(*m, 0x10000, {0x2030, 0x1D30, 0x0010, 0x0000}), 0, r, 0xFFFFFFFF) == 0x120004u,
          "index complet du 68030 : deplacement de base");
}
}  // namespace

int testOperandFlow() {
    test68000();
    test68030();
    std::printf("[operand-flow] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
