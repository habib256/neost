// Débogueur, lot 3 : la liste unique des points d'arrêt (core/BreakList) sur un 68000
// réel, la fenêtre Watch (core/WatchList) et la lecture des opérandes du texte de Moira
// (core/M68kOperand).
#include "core/BeamInspect.hpp"
#include "core/BreakList.hpp"
#include "core/M68kOperand.hpp"
#include "core/Machine.hpp"
#include "core/WatchList.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace bl = neost::breaklist;
namespace wl = neost::watchlist;
namespace mo = neost::m68kop;

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[breaklist] FAIL: %s\n", what); }
}

// ROM : SR $2700, pile, MMU 4 Mo, saut à $10000. Programme : boucle d'écritures et de lectures.
//   $10000 lea $20000,a0 ; $10006 move.w d1,(a0) ; $10008 addq.w #1,d1 ;
//   $1000A move.w (a0),d2 ; $1000C bra.s $10006
std::unique_ptr<Machine> boot() {
    std::vector<uint8_t> rom(256 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    auto lng = [&](uint32_t v) { word(uint16_t(v >> 16)); word(uint16_t(v)); };
    word(0x602E); word(0x0206); lng(0xE00030);
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);
    word(0x4FF9); lng(0x8000);
    word(0x13FC); word(0x000A); lng(0xFF8001);
    word(0x4EF9); lng(0x10000);
    auto m = std::make_unique<Machine>(4 * 1024 * 1024, CpuCore::Moira, MachineType::Ste);
    m->bus.rom = rom; m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    const uint16_t prog[] = {0x41F9, 0x0002, 0x0000, 0x3081, 0x5241, 0x3410, 0x60F8};
    for (std::size_t i = 0; i < std::size(prog); ++i) {
        m->bus.ram[0x10000 + 2 * i] = uint8_t(prog[i] >> 8);
        m->bus.ram[0x10001 + 2 * i] = uint8_t(prog[i]);
    }
    m->reset();
    return m;
}

// Comme la boucle du bureau (AppLoop passBreak) : un arrêt à laisser passer repart aussitôt.
// Rend l'arrêt retenu, ou rien après `frames` trames.
bl::Stop runUntilStop(Machine& m, bl::List& list, int frames = 4) {
    for (int f = 0; f < frames * 50; ++f) {
        m.runFrame();
        if (!m.cpu.breakpointHit()) { if (f >= frames) break; continue; }
        const bl::Stop s = list.onStop(m.cpu, 6);
        if (!s.resume) return s;
        m.cpu.clearBreakpointHit();
    }
    return {};
}

void testList() {
    auto m = boot();
    Cpu68k& cpu = m->cpu;
    bl::List list;
    check(list.add(cpu, bl::Kind::Exec, 0x10008, 0x10008), "pose d'une execution");
    bl::Stop s = runUntilStop(*m, list);
    check(s.known && s.index == 0 && cpu.pc() == 0x10008, "arret a l'execution de $10008");
    check(list.entries()[0].hits == 1 && s.reason.find("execute $010008") != std::string::npos, "un passage, raison dite");
    // Laisser passer 3 fois : le 4e passage arrête (D1 a avancé de 4).
    const uint32_t d1 = cpu.reg(1);
    cpu.clearBreakpointHit();
    list.setPass(0, 4);                       // les 4 premiers passages comptés (1 déjà fait)
    s = runUntilStop(*m, list);
    check(s.known && list.entries()[0].hits == 5 && uint16_t(cpu.reg(1) - d1) == 4,
          "laisser passer : 3 passages de plus, arret au 5e (D1 +4)");
    // Désactivée : plus d'arrêt, mais gardée ; réactivée avec sa condition.
    cpu.clearBreakpointHit();
    list.setCondition(cpu, 0, {true, 1, uint8_t(Cpu68k::BreakCompare::Equal), uint32_t((cpu.reg(1) + 10) & 0xFFFF)});
    list.setEnabled(cpu, 0, false);
    check(!cpu.hasBreakpoint(0x10008) && list.entries().size() == 1, "desactivee : retiree du moteur, gardee dans la liste");
    s = runUntilStop(*m, list, 2);
    check(!s.known, "desactivee : aucun arret");
    list.setEnabled(cpu, 0, true);
    Cpu68k::BreakCondition c{};
    check(cpu.hasBreakpoint(0x10008) && cpu.breakpointCondition(0x10008, c) && c.reg == 1, "reactivee avec sa condition");
    list.remove(cpu, 0);
    // Écriture d'un mot : arrêt après l'écriture, raison « write to ».
    check(list.add(cpu, bl::Kind::Write, 0x20000, 0x20001), "pose d'une ecriture");
    s = runUntilStop(*m, list);
    check(s.known && s.reason.find("write to $020000") != std::string::npos, "arret a l'ecriture, raison dite");
    // Condition d'une écriture : fausse, on repart sans compter.
    cpu.clearBreakpointHit();
    const uint64_t before = list.entries()[0].hits;
    list.setCondition(cpu, 0, {true, 1, uint8_t(Cpu68k::BreakCompare::Equal), 0xFFFFFFFFu});
    s = runUntilStop(*m, list, 2);
    check(!s.known && list.entries()[0].hits == before, "condition fausse d'une ecriture : ni arret ni passage");
    list.setCondition(cpu, 0, {});
    // Lecture seule : l'écriture ne déclenche plus, la lecture oui.
    list.clear(cpu);
    list.add(cpu, bl::Kind::Read, 0x20000, 0x20001);
    s = runUntilStop(*m, list);
    check(s.known && s.reason.find("read of $020000") != std::string::npos && cpu.pc() == 0x1000C,
          "arret apres la lecture (PC $1000C)");
    cpu.clearBreakpointHit();
    // Ce que d'autres posent ou retirent dans le moteur : repris.
    list.clear(cpu);
    cpu.setBreakpoint(0x1000A);
    cpu.setWatchRange(0x30000, 0x300FF, Cpu68k::WatchWrite);
    cpu.setWatchpoint(0x40000);
    list.reconcile(cpu);
    check(list.entries().size() == 3 && list.find(bl::Kind::Exec, 0x1000A, 0x1000A) >= 0
              && list.find(bl::Kind::Write, 0x30000, 0x300FF) >= 0 && list.find(bl::Kind::Access, 0x40000, 0x40000) >= 0,
          "reconcile : marge, carte et ligne de commande reprises");
    cpu.clearAllBreakpoints();
    list.reconcile(cpu);
    check(list.find(bl::Kind::Exec, 0x1000A, 0x1000A) < 0 && list.entries().size() == 2, "reconcile : Clear all retire l'execution");
    list.setEnabled(cpu, list.find(bl::Kind::Write, 0x30000, 0x300FF), false);
    cpu.clearAllWatchpoints();
    list.reconcile(cpu);
    check(list.entries().size() == 1 && !list.entries()[0].enabled, "une entree desactivee survit au Clear all du moteur");
    list.toggleExec(cpu, 0x10006);
    list.toggleExec(cpu, 0x10006);
    check(!cpu.hasBreakpoint(0x10006) && list.find(bl::Kind::Exec, 0x10006, 0x10006) < 0, "marge : poser puis retirer");
    check(!list.add(cpu, bl::Kind::Write, 0xFFFFF0, 0x100000F), "plage qui deborde de 24 bits : refusee");
}

void testWatchList() {
    std::vector<uint8_t> mem(64, 0);
    mem[0x10] = 0x12; mem[0x11] = 0x34; mem[0x12] = 0x56; mem[0x13] = 0x78;
    const wl::Peek peek = [&](uint32_t a, uint8_t& v) { if (a >= mem.size()) return false; v = mem[a]; return true; };
    const wl::Resolve resolve = [](const std::string& e, uint32_t& a) {
        if (e == "sym") { a = 0x12; return true; }
        if (e.size() > 1 && e[0] == '$') { a = uint32_t(std::stoul(e.substr(1), nullptr, 16)); return true; }
        return false;
    };
    wl::Item it;
    it.expr = "$10";
    it.format = wl::Format::Long;
    check(wl::text(it.format, wl::read(it, resolve, peek, 0xFFFFFF)) == "$12345678", "long big-endian");
    it.format = wl::Format::Word;
    check(wl::text(it.format, wl::read(it, resolve, peek, 0xFFFFFF)) == "$1234", "mot");
    it.expr = "sym";
    it.format = wl::Format::Binary;
    check(wl::text(it.format, wl::read(it, resolve, peek, 0xFFFFFF)) == "%0101.0110", "binaire d'un symbole");
    it.expr = "$3F";
    it.format = wl::Format::Word;
    check(wl::text(it.format, wl::read(it, resolve, peek, 0xFFFFFF)) == "--", "illisible : --");
    wl::List list;
    list.add("$10", wl::Format::Word);
    list.add("sym", wl::Format::Byte);
    list.add("$10", wl::Format::Word);
    check(list.items().size() == 2, "pas de doublon");
    list.onStop(resolve, peek, 0xFFFFFF);
    check(!list.changed(0), "premier arret : rien de change");
    mem[0x11] = 0x35;
    list.onStop(resolve, peek, 0xFFFFFF);
    check(list.changed(0) && !list.changed(1), "change depuis l'arret precedent : le mot, pas l'octet");
    list.onStop(resolve, peek, 0xFFFFFF);
    check(!list.changed(0), "arret suivant sans ecriture : plus en couleur");
    // neost.cfg
    const auto lines = list.toConfig();
    check(lines.size() == 2 && lines[0] == "$10,w" && lines[1] == "sym,b", "lignes watch=");
    wl::List back;
    back.fromConfig({"$FF8240,w", "_vbl,l", "$FF8260,bin", "bad,zz", "", "plain"});
    check(back.items().size() == 4 && back.items()[2].format == wl::Format::Binary
              && back.items()[3].expr == "plain" && back.items()[3].format == wl::Format::Word,
          "relecture : formats, ligne sans format (mot), lignes fautives ignorees");
}

void testOperands() {
    mo::Line l = mo::parse("move.w  ($c,A1), D3");
    check(l.ok && l.mnemonic == "move" && l.size == 2 && l.ops.size() == 2, "move.w : mnemonique, taille, deux operandes");
    check(l.ops[0].mode == mo::Operand::Mode::Disp && l.ops[0].reg == 1 && l.ops[0].disp == 12, "($c,A1)");
    check(l.ops[1].mode == mo::Operand::Mode::DataReg && l.ops[1].reg == 3, "D3");
    l = mo::parse("move.l  $ff8240.l, D0");
    check(l.ops[0].mode == mo::Operand::Mode::AbsL && mo::staticAddress(l, l.ops[0], 0xFFFFFF) == 0xFF8240u, "abs.L");
    l = mo::parse("move.w  $8007.w, D0");
    check(mo::staticAddress(l, l.ops[0], 0xFFFFFF) == 0xFF8007u, "abs.W etendu en signe puis masque");
    check(mo::staticAddress(l, l.ops[0], 0xFFFFFFFF) == 0xFFFF8007u, "abs.W sur 32 bits");
    l = mo::parse("lea     ($10,PC), A0; ($10012)");
    check(l.ops[0].mode == mo::Operand::Mode::PcDisp && mo::staticAddress(l, l.ops[0], 0xFFFFFF) == 0x10012u, "(d16,PC) resolu");
    l = mo::parse("cmpi.w  #$2, ($4,PC); (1+); ($102a8)");
    check(l.ops.size() == 2 && l.ops[0].mode == mo::Operand::Mode::Imm && l.ops[0].value == 2
              && mo::staticAddress(l, l.ops[1], 0xFFFFFF) == 0x102A8u, "commentaires multiples : la derniere adresse");
    l = mo::parse("move.l  ($4,A0,D1.l*2), D0");
    check(l.ops[0].mode == mo::Operand::Mode::Index && l.ops[0].xreg == 1 && l.ops[0].xlong && l.ops[0].scale == 2,
          "(d8,An,Xn.l*2)");
    l = mo::parse("jmp     ($2,PC,D1.w)");
    check(l.ops[0].mode == mo::Operand::Mode::PcIndex && !mo::staticAddress(l, l.ops[0], 0xFFFFFF), "(d8,PC,Xn) : pas statique");
    l = mo::parse("move.l  ([$100004,A0]), D0");
    check(l.ops[0].mode == mo::Operand::Mode::Other, "indirect memoire du 68020 : non lu");
    l = mo::parse("movem.l (A7)+, D1-D7/A0-A6");
    check(l.ops[0].mode == mo::Operand::Mode::PostInc && l.ops[1].mode == mo::Operand::Mode::Other, "movem : liste non lue");
    l = mo::parse("dbra    D0, $101de");
    check(l.mnemonic == "dbra" && l.ops[1].mode == mo::Operand::Mode::Target && l.ops[1].value == 0x101DE, "dbra : cible");
    l = mo::parse("move.l  A0, -(A7)");
    check(l.ops[1].mode == mo::Operand::Mode::PreDec && l.ops[1].reg == 7, "-(A7)");
    check(!mo::parse("dc.w $4afc; ILLEGAL").ok, "dc.w : pas d'instruction");
    l = mo::parse("rts");
    check(l.ok && l.mnemonic == "rts" && l.ops.empty(), "rts sans operande");
    l = mo::parse("move.b  #$41, $ff8800.l");
    check(mo::staticAddresses(l, 0xFFFFFF) == std::vector<uint32_t>{0xFF8800}, "seule la destination est une adresse");
}

// « Run to this beam position » (core/BeamInspect runToward) : les points d'arrêt de la
// liste traités comme en exécution continue, et la machine identique à celle d'une
// exécution continue arrêtée au même point.
void testBeamRun() {
    namespace bi = neost::beaminspect;
    using Why = bi::RunStop::Why;
    auto hash = [](Machine& m) {
        uint64_t a = 0, b = 0;
        return m.archHash(a, b) ? a ^ (b * 0x9E3779B97F4A7C15ull) : 0ull;
    };
    auto warm = [](Machine& m) { for (int f = 0; f < 3; ++f) m.runFrame(); };
    // 1. Condition fausse : pas d'arrêt, le point visé est atteint.
    {
        auto m = boot(); warm(*m);
        bl::List list;
        list.add(m->cpu, bl::Kind::Exec, 0x10008, 0x10008);
        list.setCondition(m->cpu, 0, {true, 1, uint8_t(Cpu68k::BreakCompare::Equal), 0xFFFFFFFFu});
        m->cpu.clearBreakpointHit();
        const bi::Target t = bi::nextFrame(m->beamPosition());
        const bi::RunStop r = bi::runToward(*m, list, t, 1000000, 6);
        check(r.why == Why::Reached && list.entries()[0].hits == 0, "course du faisceau : condition fausse, pas d'arret");
    }
    // 2. Laisser passer 2 : arrêt au troisième passage, compteur 3, raison dite.
    {
        auto m = boot(); warm(*m);
        bl::List list;
        list.add(m->cpu, bl::Kind::Exec, 0x10008, 0x10008);
        list.setPass(0, 2);
        m->cpu.clearBreakpointHit();
        const uint32_t d1 = m->cpu.reg(1);
        const bi::RunStop r = bi::runToward(*m, list, bi::nextFrame(m->beamPosition()), 1000000, 6);
        check(r.why == Why::Breakpoint && m->cpu.pc() == 0x10008 && list.entries()[0].hits == 3
              && r.reason.find("execute $010008 (hit 3)") != std::string::npos && list.lastReason() == r.reason,
              "course du faisceau : laisser passer 2, arret au 3e passage, raison de la liste");
        // Les deux premiers passages sont vraiment passés : D1 incrémenté 2 fois au moins
        // (la boucle était peut-être déjà après $10008 au départ).
        check(uint16_t(m->cpu.reg(1) - d1) >= 2, "course du faisceau : les passages laisses ont execute la boucle");
    }
    // 3. Point d'arrêt en écriture : arrêt après l'écriture, sa raison.
    {
        auto m = boot(); warm(*m);
        bl::List list;
        list.add(m->cpu, bl::Kind::Write, 0x20000, 0x20001);
        m->cpu.clearBreakpointHit();
        const bi::RunStop r = bi::runToward(*m, list, bi::nextFrame(m->beamPosition()), 1000000, 6);
        check(r.why == Why::Breakpoint && r.reason.find("write to $020000") != std::string::npos,
              "course du faisceau : point d'arret en ecriture, raison « write to »");
    }
    // 4. Même machine qu'une exécution continue : arrêt au 3e passage (laisser passer 2).
    {
        auto a = boot(), b = boot(); warm(*a); warm(*b);
        bl::List la, lb;
        la.add(a->cpu, bl::Kind::Exec, 0x10008, 0x10008); la.setPass(0, 2);
        lb.add(b->cpu, bl::Kind::Exec, 0x10008, 0x10008); lb.setPass(0, 2);
        a->cpu.clearBreakpointHit(); b->cpu.clearBreakpointHit();
        const bi::RunStop r = bi::runToward(*a, la, bi::nextFrame(a->beamPosition()), 1000000, 6);
        const bl::Stop s = runUntilStop(*b, lb);
        const uint64_t ha = hash(*a), hb = hash(*b);
        check(r.why == Why::Breakpoint && s.known && la.entries()[0].hits == lb.entries()[0].hits && ha && ha == hb,
              "course du faisceau = execution continue : meme empreinte d'etat au meme arret");
        // Et l'on repart des deux côtés jusqu'à la fin de la trame : toujours identiques.
        la.clear(a->cpu); lb.clear(b->cpu);
        a->cpu.clearBreakpointHit(); b->cpu.clearBreakpointHit();
        a->runFrame(); b->runFrame();
        check(hash(*a) == hash(*b), "course du faisceau = execution continue : identiques a la fin de la trame");
    }
    // 5. Sans point d'arrêt, une course jusqu'au milieu d'une trame, puis la fin de la
    //    trame, donne la machine d'une trame exécutée d'un trait.
    {
        auto a = boot(), b = boot(); warm(*a); warm(*b);
        bl::List la;
        const neost::BeamPosition p = a->beamPosition();
        const bi::RunStop r = bi::runToward(*a, la, bi::targetAhead(p, p.linesPerFrame / 2, 200), 1000000, 6);
        const uint64_t frames = a->beamPosition().frames;
        a->runFrame();
        while (b->beamPosition().frames < a->beamPosition().frames) b->runFrame();
        check(r.why == Why::Reached && a->beamPosition().frames == frames + 1 && hash(*a) == hash(*b),
              "course du faisceau puis fin de trame = trame d'un trait (meme empreinte)");
    }
}
}  // namespace

int testBreakList() {
    testList();
    testWatchList();
    testOperands();
    testBeamRun();
    std::printf("[breaklist] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
