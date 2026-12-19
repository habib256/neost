// Débogueur du bureau, outils : expressions (core/DebugExpr), assembleur d'une ligne 68000
// (core/M68kAsm, aller-retour avec le désassembleur de la machine).
#include "core/DebugExpr.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/M68kAsm.hpp"
#include "core/Machine.hpp"
#include "core/Profiler.hpp"
#include "core/StepBack.hpp"
#include "core/ElfDebug.hpp"
#include "core/Symbols.hpp"
#include "io/ImageUndo.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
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

// Formes saisies à la main (syntaxe Motorola usuelle), octets attendus.
void testHandWritten() {
    namespace ma = neost::m68kasm;
    const auto sym = [](const std::string& n, uint32_t& v) {
        if (n == "table") { v = 0x10040; return true; }
        if (n == "loop") { v = 0x0FFF0; return true; }
        return false;
    };
    const struct { const char* text; uint32_t pc; std::vector<uint8_t> bytes; } cases[] = {
        {"nop", 0x10000, {0x4E, 0x71}},
        {"moveq #-1,d0", 0x10000, {0x70, 0xFF}},
        {"move.l #$12345678,d1", 0x10000, {0x22, 0x3C, 0x12, 0x34, 0x56, 0x78}},
        {"move.w 8(a0),d2", 0x10000, {0x34, 0x28, 0x00, 0x08}},
        {"move.w (8,a0),d2", 0x10000, {0x34, 0x28, 0x00, 0x08}},
        {"lea table(pc),a0", 0x10000, {0x41, 0xFA, 0x00, 0x3E}},
        {"lea ($3e,pc),a0", 0x10000, {0x41, 0xFA, 0x00, 0x3E}},
        {"move.b 2(a1,d0.w),d3", 0x10000, {0x16, 0x31, 0x00, 0x02}},
        {"move.w #$2700,sr", 0x10000, {0x46, 0xFC, 0x27, 0x00}},
        {"bra.s loop", 0x10000, {0x60, 0xEE}},
        {"bra.w loop", 0x10000, {0x60, 0x00, 0xFF, 0xEE}},
        {"bne table", 0x10000, {0x66, 0x3E}},
        {"dbf d7,loop", 0x10000, {0x51, 0xCF, 0xFF, 0xEE}},
        {"movem.l d0-d7/a0-a6,-(sp)", 0x10000, {0x48, 0xE7, 0xFF, 0xFE}},
        {"movem.l (sp)+,d0-d7/a0-a6", 0x10000, {0x4C, 0xDF, 0x7F, 0xFF}},
        {"jsr table", 0x10000, {0x4E, 0xB9, 0x00, 0x01, 0x00, 0x40}},
        {"move.w $ffff8240.w,d0", 0x10000, {0x30, 0x38, 0x82, 0x40}},
        {"clr.l $ff8240", 0x10000, {0x42, 0xB9, 0x00, 0xFF, 0x82, 0x40}},
        {"add.w #1,(a0)+", 0x10000, {0x06, 0x58, 0x00, 0x01}},
        {"or.w #$700,sr", 0x10000, {0x00, 0x7C, 0x07, 0x00}},
        {"asl d0", 0x10000, {0xE3, 0x40}},
        {"lsr.l d1,d2", 0x10000, {0xE2, 0xAA}},
        {"dc.w $4afc,1", 0x10000, {0x4A, 0xFC, 0x00, 0x01}},
        {"dc.b 1,2,3", 0x10000, {0x01, 0x02, 0x03, 0x00}},
        {"rts ; back", 0x10000, {0x4E, 0x75}},
        {"exg a0,d1", 0x10000, {0xC3, 0x88}},
        {"trap #14", 0x10000, {0x4E, 0x4E}},
    };
    for (const auto& c : cases) {
        const ma::Result r = ma::assemble(c.text, c.pc, sym);
        check(r.ok && r.bytes == c.bytes, std::string("assemble '") + c.text + "'" + (r.ok ? "" : " : " + r.error));
    }
    const char* refused[] = {"move.b a0,d0", "lea d0,a0", "addq #9,d0", "moveq #300,d0", "bra.s *",
                             "move.w d0,#1", "frobnicate d0", "extb.l d0", "muls.l d0,d1",
                             "move.w d0", "jmp d0", "movem.l d0,(a0)+", "cmpi.w #1,($10,pc)"};
    for (const char* t : refused) check(!ma::assemble(t, 0x10000, sym).ok, std::string("refuse '") + t + "'");
}

// Aller-retour : chaque opcode 68000 valide, désassemblé, réassemblé à la même adresse, doit
// se redésassembler en le MÊME texte (le branchement .w sans suffixe repasse en court
// quand il tient : le texte est le même, pas la longueur). Trois jeux de mots d'extension
// (le bit 8 du mot d'index reste à zéro : format court du 68000).
void testRoundTrip() {
    namespace ma = neost::m68kasm;
    const char* rom = "roms/etos192uk.img";
    if (!std::filesystem::exists(rom)) { check(false, "ROM EmuTOS absente"); return; }
    auto m = std::make_unique<Machine>(1u << 20, CpuCore::Moira, MachineType::St);
    m->bus.loadTos(rom);
    m->reset();
    static const uint8_t pats[][8] = {{0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0},
                                      {0xfe, 0xfc, 0x80, 0x00, 0x00, 0x02, 0x7f, 0xfe},
                                      {0x00, 0x08, 0x00, 0x10, 0x12, 0x34, 0x00, 0x00}};
    const uint32_t at = 0x10000;
    int total = 0, failed = 0, exact = 0, shorter = 0;
    std::map<std::string, int> mnemonics;
    for (const auto& p : pats)
        for (uint32_t op = 0; op < 0x10000; ++op) {
            m->bus.pokeRam8(at, uint8_t(op >> 8));
            m->bus.pokeRam8(at + 1, uint8_t(op));
            for (int i = 0; i < 8; ++i) m->bus.pokeRam8(at + 2 + uint32_t(i), p[i]);
            char t1[256];
            const int n1 = m->cpu.disassemble(t1, at);
            if (!std::strncmp(t1, "dc.w", 4)) continue;               // illégal sur 68000
            ++total;
            mnemonics[std::string(t1, std::strcspn(t1, " ."))]++;
            const ma::Result r = ma::assemble(t1, at);
            if (!r.ok) {
                if (++failed <= 5) std::fprintf(stderr, "[debugger-tools] $%04X '%s' : %s\n", op, t1, r.error.c_str());
                continue;
            }
            uint8_t orig[10];
            for (int i = 0; i < 10; ++i) m->bus.peekMapped8(at + uint32_t(i), orig[i]);
            for (std::size_t i = 0; i < r.bytes.size(); ++i) m->bus.pokeRam8(at + uint32_t(i), r.bytes[i]);
            char t2[256];
            const int n2 = m->cpu.disassemble(t2, at);
            if (std::strcmp(t1, t2)) {
                if (++failed <= 5) std::fprintf(stderr, "[debugger-tools] $%04X '%s' -> '%s'\n", op, t1, t2);
                continue;
            }
            if (n2 < n1) ++shorter;
            else if (int(r.bytes.size()) == n1 && !std::memcmp(orig, r.bytes.data(), std::size_t(n1))) ++exact;
        }
    std::fprintf(stderr, "[debugger-tools] round trip: %d instructions, %d mnemonics, %d identical bytes, "
                         "%d shorter branches, %d failed\n", total, int(mnemonics.size()), exact, shorter, failed);
    check(failed == 0, "aller-retour assembleur/desassembleur sans echec");
    check(total > 130000 && mnemonics.size() >= 80, "couverture du jeu 68000");
    check(exact > total * 99 / 100, "octets identiques pour plus de 99 % des instructions");
}
// Profileur : regroupements, puis l'OBSERVATION — même machine avec et sans profileur,
// mêmes empreintes et même état sauvegardé, sur chaque famille.
void testProfilerPure() {
    Profiler p;
    p.onInstruction(0x1000, 100);
    p.onInstruction(0x1004, 108);      // $1000 : 8 cycles
    p.onInstruction(0x1000, 120);      // $1004 : 12
    p.onInstruction(0x2010, 124);      // $1000 : 4
    p.flush(140);                      // $2010 : 16
    check(p.instructions() == 4 && p.cycles() == 40, "profileur : totaux");
    const auto rows = p.byAddress(Profiler::Sort::Cycles);
    check(rows.size() == 3 && rows[0].addr == 0x2010 && rows[0].cycles == 16, "profileur : tri par cycles");
    check(rows[1].addr == 0x1000 && rows[1].count == 2 && rows[1].cycles == 12 && rows[2].addr == 0x1004,
          "profileur : comptes par adresse (egalite : par adresse)");
    const auto byCount = p.byAddress(Profiler::Sort::Count);
    check(byCount[0].addr == 0x1000, "profileur : tri par executions");
    SymbolTable none;
    const auto blocks = p.byRoutine(none, Profiler::Sort::Cycles);
    check(blocks.size() == 2 && blocks[0].addr == 0x1000 && blocks[0].cycles == 24 && blocks[0].lines == 2
              && blocks[0].name == "$001000-$0010FF", "profileur : blocs de 256 octets sans symbole");
    p.onInstruction(0x3000, 200);
    p.forgetPending();
    p.onInstruction(0x3000, 900);
    p.flush(904);
    check(p.entries().at(0x3000).cycles == 4, "profileur : instruction oubliee a un changement de chronologie");
}

void testProfilerObservation(MachineType type, uint32_t ram, const char* rom, int frames, const char* name) {
    if (!std::filesystem::exists(rom)) { check(false, "ROM EmuTOS absente"); return; }
    auto a = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    auto b = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    // Horloges de date figées : sinon la RTC et l'UltraSatan de chaque machine partent de l'heure
    // de l'hôte lue à sa construction (Rtc::initFromHostTime), et une seconde qui tombe entre les
    // deux constructions donnait des états différents (2 FAIL intermittents, 2026-12-19).
    for (Machine* m : {a.get(), b.get()}) { m->freezeHostClocks(); m->bus.loadTos(rom); m->reset(); }
    Profiler prof;
    b->cpu.setProfiler(&prof);
    for (int i = 0; i < frames; ++i) { a->runFrame(); b->runFrame(); }
    for (int i = 0; i < 2000; ++i) { a->stepInstruction(); b->stepInstruction(); }
    b->cpu.setProfiler(nullptr);
    uint64_t ma = 0, ca = 0, mb = 0, cb = 0;
    const bool ha = a->archHash(ma, ca), hb = b->archHash(mb, cb);
    std::vector<uint8_t> sa, sb;
    const bool oka = a->saveState(sa), okb = b->saveState(sb);
    check(ha && hb && ma == mb && ca == cb, std::string(name) + " : empreintes identiques avec et sans profileur");
    check(oka && okb && sa == sb, std::string(name) + " : etats sauvegardes identiques avec et sans profileur");
    check(prof.instructions() > 10000 && prof.cycles() > prof.instructions() * 3,
          std::string(name) + " : instructions et cycles comptes");
    std::fprintf(stderr, "[debugger-tools] profiler %s: %llu instructions, %llu cycles, %zu addresses\n", name,
                 static_cast<unsigned long long>(prof.instructions()), static_cast<unsigned long long>(prof.cycles()),
                 prof.entries().size());
}
// Step Back : de pas en pas, puis depuis une course de trames ; la machine qui prend ses
// ancrages suit la même trajectoire que celle qui n'en prend pas.
uint64_t hashOf(Machine& m) {
    uint64_t hm = 0, hc = 0;
    if (!m.archHash(hm, hc)) return 0;
    return hm ^ (hc * 31);
}

void testStepBack(MachineType type, uint32_t ram, const char* rom, int frames, const char* name) {
    if (!std::filesystem::exists(rom)) { check(false, "ROM EmuTOS absente"); return; }
    const std::string n = name;
    auto m = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    auto ref = std::make_unique<Machine>(ram, CpuCore::Moira, type);
    for (Machine* x : {m.get(), ref.get()}) { x->freezeHostClocks(); x->bus.loadTos(rom); x->reset(); }   // cf. plus haut
    for (int i = 0; i < frames; ++i) { m->runFrame(); ref->runFrame(); }
    StepBack sb;
    std::string why;
    check(!sb.stepBack(*m, &why) && why.find("Nothing to step back") != std::string::npos, n + " : rien avant le premier ancrage");
    // Pas à pas : un ancrage avant chaque pas, comme le débogueur.
    std::vector<uint64_t> h{hashOf(*m)};
    for (int i = 0; i < 6; ++i) {
        check(sb.anchor(*m), n + " : ancrage pris");
        m->stepInstruction();
        ref->stepInstruction();
        h.push_back(hashOf(*m));
    }
    check(h.back() == hashOf(*ref), n + " : les ancrages ne changent pas la trajectoire");
    bool back = true;
    for (int i = 5; i >= 0 && back; --i) {
        uint64_t replayed = 0;
        back = sb.stepBack(*m, &why, &replayed) && hashOf(*m) == h[std::size_t(i)];
        if (!back) std::fprintf(stderr, "[debugger-tools] %s step back to %d: %s\n", name, i, why.c_str());
    }
    check(back, n + " : six pas en arriere, chaque etat retrouve a l'identique");
    check(!sb.stepBack(*m, &why), n + " : plus rien avant la premiere pause");
    // Depuis une course : ancrage, deux trames et des pas, puis un pas en arrière ; un pas en
    // avant doit redonner exactement l'arrêt.
    sb.clear();
    check(sb.anchor(*m), n + " : ancrage avant la course");
    m->runFrame();
    m->runFrame();
    for (int i = 0; i < 37; ++i) m->stepInstruction();
    const uint64_t stop = hashOf(*m);
    const uint32_t stopPc = m->cpu.pc();
    uint64_t replayed = 0;
    const bool ok = sb.stepBack(*m, &why, &replayed);
    if (!ok) std::fprintf(stderr, "[debugger-tools] %s step back after a run: %s\n", name, why.c_str());
    check(ok && hashOf(*m) != stop, n + " : un pas en arriere apres deux trames");
    m->stepInstruction();
    check(ok && hashOf(*m) == stop && m->cpu.pc() == stopPc, n + " : un pas en avant redonne l'arret exact");
    std::fprintf(stderr, "[debugger-tools] step back %s: %llu instructions replayed after a run\n", name,
                 static_cast<unsigned long long>(replayed));
    // Arrêt au bord d'une trame (la pause du bureau tombe entre deux trames).
    sb.clear();
    check(sb.anchor(*m), n + " : ancrage au bord d'une trame");
    m->runFrame();
    m->runFrame();
    const uint64_t edge = hashOf(*m);
    const bool okEdge = sb.stepBack(*m, &why, &replayed);
    if (!okEdge) std::fprintf(stderr, "[debugger-tools] %s step back at a frame edge: %s\n", name, why.c_str());
    m->stepInstruction();
    check(okEdge && hashOf(*m) == edge, n + " : pas en arriere depuis le bord d'une trame");
    // Entrées de l'hôte entre l'ancrage et l'arrêt (clavier, souris, joysticks) : relevées
    // avec l'horloge du bus et rendues au rejeu ; un pas en avant redonne l'arrêt exact.
    auto withInputs = [&](bool tapped) {
        sb.clear();
        check(sb.anchor(*m), n + " : ancrage avant les entrees");
        if (!tapped) m->setInputTap({});            // relevé coupé : le rejeu doit diverger
        m->runFrame();
        m->keyEvent(0x39, true);                    // Espace, comme le bureau entre deux trames
        m->mouseEvent(5, -3, true, false);
        m->setJoysticks(0x01, 0x80);
        m->cpu.updateIpl();
        for (int i = 0; i < 3; ++i) m->runFrame();
        m->keyEvent(0x39, false);
        m->mouseEvent(0, 0, false, false);
        m->setJoysticks(0, 0);
        m->cpu.updateIpl();
        m->runFrame();
        for (int i = 0; i < 11; ++i) m->stepInstruction();
    };
    withInputs(true);
    check(sb.inputsSinceLastPause() == 6, n + " : six entrees relevees");
    const uint64_t present = hashOf(*m);
    const bool okIn = sb.stepBack(*m, &why, &replayed);
    if (!okIn) std::fprintf(stderr, "[debugger-tools] %s step back across host input: %s\n", name, why.c_str());
    m->stepInstruction();
    check(okIn && hashOf(*m) == present, n + " : pas en arriere a travers des entrees de l'hote");
    std::fprintf(stderr, "[debugger-tools] step back %s across host input: %llu instructions replayed\n", name,
                 static_cast<unsigned long long>(replayed));
    // Témoin : sans le relevé, les mêmes entrées font diverger le rejeu ; refus, présent rendu.
    withInputs(false);
    const uint64_t present2 = hashOf(*m);
    const bool refused = !sb.stepBack(*m, &why);
    check(refused && why.find("diverged") != std::string::npos && hashOf(*m) == present2,
          n + " : sans le releve, refus et present rendu (" + why + ")");
    sb.detach(*m);
}

// Step Back avec un disque dur : un programme écrit par le GEMDOS (ajout en fin de fichier) ;
// revenir avant l'instruction qui écrit rend le fichier d'avant, revenir après le garde tel
// quel (le rejeu de contrôle n'ajoute pas une seconde fois).
std::string fileText(const std::filesystem::path& p) {
    std::string s;
    if (std::FILE* f = std::fopen(p.string().c_str(), "rb")) {
        char buf[64];
        for (std::size_t k; (k = std::fread(buf, 1, sizeof buf, f)) > 0;) s.append(buf, k);
        std::fclose(f);
    }
    return s;
}

void testStepBackGemdos() {
    namespace fs = std::filesystem;
    const char* rom = "roms/etos192uk.img";
    if (!fs::exists(rom)) { check(false, "ROM EmuTOS absente"); return; }
    const fs::path dir = fs::temp_directory_path() / "neost_selftest_stepback_gemdos";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const fs::path file = dir / "T.TXT";
    if (std::FILE* f = std::fopen(file.string().c_str(), "wb")) { std::fputs("X", f); std::fclose(f); }
    auto m = std::make_unique<Machine>(1u << 20, CpuCore::Moira, MachineType::St);
    m->bus.loadTos(rom);
    check(m->gemdos.setDirectory(dir.string()), "GEMDOS : dossier monte");
    m->reset();
    for (int i = 0; i < 400; ++i) m->runFrame();
    // Fopen("C:\T.TXT", 2) ; Fseek(0, h, 2) ; Fwrite(h, 4, "ABCD") ; Fclose(h) ; bra.s * —
    // assemblé par vasmm68k_mot, indépendant de sa position.
    static const char* hex = "3f3c0002487a00403f3c003d4e41508f3e003f3c00023f0742a73f3c00424e414fef000a487a0029"
                             "2f3c000000043f073f3c00404e414fef000c3f073f3c003e4e41588f60fe433a5c542e545854004142434400";
    const uint32_t at = 0x60000;
    for (std::size_t k = 0; hex[2 * k]; ++k)
        m->bus.write8(at + uint32_t(k), uint8_t(std::stoul(std::string(hex + 2 * k, 2), nullptr, 16)));
    m->cpu.debugSetPc(at);
    StepBack sb;
    int steps = 0;
    while (fileText(file) == "X" && steps < 20000) {   // un ancrage par pas, comme le débogueur
        sb.anchor(*m);
        m->stepInstruction();
        ++steps;
    }
    check(fileText(file) == "XABCD", "GEMDOS : le programme a ajoute ABCD (" + std::to_string(steps) + " pas)");
    std::string why;
    const bool back = sb.stepBack(*m, &why);
    if (!back) std::fprintf(stderr, "[debugger-tools] step back before a GEMDOS write: %s\n", why.c_str());
    check(back && fileText(file) == "X", "GEMDOS : un pas en arriere rend le fichier d'avant l'ecriture");
    m->stepInstruction();
    check(fileText(file) == "XABCD", "GEMDOS : un pas en avant ecrit de nouveau, une fois");
    // Depuis une course : ancrage, l'écriture déjà faite, des trames ; le rejeu de contrôle
    // ne double pas l'ajout, et le présent garde le fichier.
    for (int i = 0; i < 400; ++i) { sb.anchor(*m); m->stepInstruction(); }
    sb.clear();
    check(sb.anchor(*m), "GEMDOS : ancrage avant la course");
    m->runFrame();
    m->runFrame();
    const bool run = sb.stepBack(*m, &why);
    if (!run) std::fprintf(stderr, "[debugger-tools] step back after a run with GEMDOS: %s\n", why.c_str());
    check(run && fileText(file) == "XABCD", "GEMDOS : pas en arriere apres une course, fichier intact");
    sb.detach(*m);
    m.reset();
    fs::remove_all(dir, ec);
}

// Journal des images de disque dur (io/ImageUndo) : retour au point, rejeu, présent rendu.
void testImageUndo() {
    namespace fs = std::filesystem;
    const fs::path img = fs::temp_directory_path() / "neost_selftest_image_undo.img";
    std::vector<uint8_t> zero(512 * 8, 0);
    if (std::FILE* f = std::fopen(img.string().c_str(), "wb")) { std::fwrite(zero.data(), 1, zero.size(), f); std::fclose(f); }
    std::FILE* fp = std::fopen(img.string().c_str(), "rb+");
    if (!fp) { check(false, "image temporaire"); return; }
    auto put = [&](uint64_t off, const char* s) {
        std::fseek(fp, long(off), SEEK_SET);
        std::fwrite(s, 1, std::strlen(s), fp);
        std::fflush(fp);
    };
    auto get = [&](uint64_t off, std::size_t n) {
        std::string s(n, '\0');
        std::fseek(fp, long(off), SEEK_SET);
        if (std::fread(&s[0], 1, n, fp) != n) s.clear();
        return s;
    };
    ImageUndo u;
    u.mark(1);
    check(u.intervals() == 0, "ImageUndo eteint : aucun intervalle");
    u.setOn(true);
    u.mark(1);
    u.touch(fp, 600, 4); put(600, "AAAA");            // bloc 1, intervalle 1
    u.mark(2);
    u.touch(fp, 1020, 8); put(1020, "BBBBBBBB");      // blocs 1 et 2, intervalle 2
    ImageUndo::Keep keep;
    check(u.can(1) && u.can(2) && !u.can(3), "points connus");
    check(u.rollback(fp, 2, &keep) && get(600, 4) == "AAAA" && get(1020, 8) == std::string(8, '\0'),
          "retour au point 2");
    u.touch(fp, 2048, 4); put(2048, "CCCC");          // écrit par le seul rejeu
    u.restore(fp, keep);
    check(get(1020, 8) == "BBBBBBBB" && get(2048, 4) == std::string(4, '\0') && u.can(1),
          "present rendu, ecriture du rejeu defaite, journal rendu");
    check(u.rollback(fp, 1, nullptr) && get(600, 4) == std::string(4, '\0') && get(1020, 8) == std::string(8, '\0')
              && u.can(1) && !u.can(2), "retour definitif au point 1");
    std::fclose(fp);
    std::remove(img.string().c_str());
}
// ELF 68000 fabriqué ici, octet par octet : sections nulle, .shstrtab, .strtab, .symtab,
// .debug_line (DWARF 3 : un fichier « src/main.c », lignes 10, 12, 13). Aucune chaîne
// d'outils m68k n'est nécessaire.
struct Bytes {
    std::vector<uint8_t> v;
    void u8(uint32_t x) { v.push_back(uint8_t(x)); }
    void u16(uint32_t x) { u8(x >> 8); u8(x); }
    void u32(uint32_t x) { u16(x >> 16); u16(x); }
    void str(const char* s) { while (*s) u8(uint8_t(*s++)); u8(0); }
    void put32(std::size_t at, uint32_t x) { for (int k = 0; k < 4; ++k) v[at + std::size_t(k)] = uint8_t(x >> (24 - 8 * k)); }
};

std::vector<uint8_t> makeElf() {
    Bytes shstr;                        // noms de sections
    shstr.u8(0);
    const uint32_t nShstr = uint32_t(shstr.v.size()); shstr.str(".shstrtab");
    const uint32_t nStr = uint32_t(shstr.v.size()); shstr.str(".strtab");
    const uint32_t nSym = uint32_t(shstr.v.size()); shstr.str(".symtab");
    const uint32_t nLine = uint32_t(shstr.v.size()); shstr.str(".debug_line");
    Bytes strtab;
    strtab.u8(0);
    const uint32_t sMain = uint32_t(strtab.v.size()); strtab.str("main");
    const uint32_t sLoop = uint32_t(strtab.v.size()); strtab.str("loop");
    Bytes symtab;                       // entrée nulle, puis deux fonctions de .text (section 1)
    for (int k = 0; k < 16; ++k) symtab.u8(0);
    symtab.u32(sMain); symtab.u32(0x10000); symtab.u32(10); symtab.u8(0x12); symtab.u8(0); symtab.u16(1);
    symtab.u32(sLoop); symtab.u32(0x10006); symtab.u32(4); symtab.u8(0x12); symtab.u8(0); symtab.u16(1);
    Bytes line;
    line.u32(0);                        // longueur de l'unité, posée à la fin
    line.u16(3);                        // version
    line.u32(0);                        // longueur de l'en-tête, posée plus bas
    const std::size_t headerStart = line.v.size();
    line.u8(2);                         // instruction minimale : 2 octets
    line.u8(1);                         // is_stmt par défaut
    line.u8(uint8_t(-5));               // line_base
    line.u8(14);                        // line_range
    line.u8(13);                        // opcode_base
    for (uint8_t a : {0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1}) line.u8(a);
    line.str("src");                    // dossier 1
    line.u8(0);
    line.str("main.c"); line.u8(1); line.u8(0); line.u8(0);   // fichier 1, dossier 1
    line.u8(0);
    line.put32(headerStart - 4, uint32_t(line.v.size() - headerStart));
    line.u8(0); line.u8(5); line.u8(2); line.u32(0x10000);    // DW_LNE_set_address $10000
    line.u8(3); line.u8(9);                                   // advance_line +9 → 10
    line.u8(1);                                               // copy : $10000 ligne 10
    line.u8(2); line.u8(2);                                   // advance_pc 2×2 → $10004
    line.u8(3); line.u8(2);                                   // advance_line +2 → 12
    line.u8(1);                                               // copy : $10004 ligne 12
    line.u8(33);                                              // spécial : +2 octets, +1 ligne → $10006 ligne 13
    line.u8(2); line.u8(2);                                   // advance_pc → $1000A
    line.u8(0); line.u8(1); line.u8(1);                       // DW_LNE_end_sequence
    line.put32(0, uint32_t(line.v.size() - 4));
    Bytes elf;
    static const uint8_t ident[] = {0x7F, 'E', 'L', 'F', 1, 2, 1, 0};
    for (uint8_t b : ident) elf.u8(b);
    while (elf.v.size() < 16) elf.u8(0);
    elf.u16(2); elf.u16(4); elf.u32(1);                       // ET_EXEC, EM_68K, version
    elf.u32(0x10000); elf.u32(0); elf.u32(0);                 // entrée, phoff, shoff (posé plus bas)
    elf.u32(0); elf.u16(52); elf.u16(0); elf.u16(0);          // drapeaux, ehsize, phentsize, phnum
    elf.u16(40); elf.u16(5); elf.u16(1);                      // shentsize, shnum, shstrndx
    const std::size_t offShstr = elf.v.size(); elf.v.insert(elf.v.end(), shstr.v.begin(), shstr.v.end());
    const std::size_t offStr = elf.v.size(); elf.v.insert(elf.v.end(), strtab.v.begin(), strtab.v.end());
    while (elf.v.size() & 3) elf.u8(0);
    const std::size_t offSym = elf.v.size(); elf.v.insert(elf.v.end(), symtab.v.begin(), symtab.v.end());
    const std::size_t offLine = elf.v.size(); elf.v.insert(elf.v.end(), line.v.begin(), line.v.end());
    while (elf.v.size() & 3) elf.u8(0);
    elf.put32(32, uint32_t(elf.v.size()));
    auto section = [&](uint32_t name, uint32_t type, std::size_t off, std::size_t size, uint32_t link, uint32_t entsize) {
        elf.u32(name); elf.u32(type); elf.u32(0); elf.u32(0); elf.u32(uint32_t(off)); elf.u32(uint32_t(size));
        elf.u32(link); elf.u32(0); elf.u32(1); elf.u32(entsize);
    };
    section(0, 0, 0, 0, 0, 0);
    section(nShstr, 3, offShstr, shstr.v.size(), 0, 0);
    section(nStr, 3, offStr, strtab.v.size(), 0, 0);
    section(nSym, 2, offSym, symtab.v.size(), 2, 16);
    section(nLine, 1, offLine, line.v.size(), 0, 0);
    return elf.v;
}

void testElfDwarf() {
    namespace ed = neost::elfdebug;
    const std::vector<uint8_t> elf = makeElf();
    ed::Info info;
    std::string err;
    check(ed::read(elf, 0, info, err), "ELF lu : " + err);
    check(info.symbols.size() == 2 && info.symbols[0].name == "main" && info.symbols[1].addr == 0x10006, "ELF : .symtab");
    check(info.lines.size() == 4 && info.lines[0].addr == 0x10000 && info.lines[0].line == 10 && info.lines[2].line == 13
              && info.lines[3].end && info.lines[3].addr == 0x1000A, "DWARF : programme de lignes");
    // Par la table de symboles, comme --symbols prog.elf.
    const std::string path = (neost::testtmp::root() / "neost_selftest_dwarf.elf").string();
    if (std::FILE* f = std::fopen(path.c_str(), "wb")) { std::fwrite(elf.data(), 1, elf.size(), f); std::fclose(f); }
    SymbolTable t;
    check(t.load(path, 0, 0xFFFFFF) && t.count() == 2 && t.lineCount() == 4, "SymbolTable::load reconnait l'ELF");
    std::string file;
    uint32_t line = 0, a = 0;
    bool exact = false;
    check(t.lineFor(0x10000, file, line, &exact) && file == "src/main.c" && line == 10 && exact, "$10000 = src/main.c:10");
    check(t.lineFor(0x10002, file, line, &exact) && line == 10 && !exact, "$10002 : toujours la ligne 10");
    check(t.lineFor(0x10008, file, line) && line == 13, "$10008 = ligne 13");
    check(!t.lineFor(0x1000A, file, line) && !t.lineFor(0xFFFE, file, line), "hors des sequences : aucune ligne");
    check(t.lookup("main.c:12", a) && a == 0x10004, "main.c:12 -> $10004");
    check(t.lookup("src/main.c:13", a) && a == 0x10006, "src/main.c:13 -> $10006");
    check(t.lookup("main.c:11", a) && a == 0x10004, "ligne sans code : la suivante");
    check(t.lookup("MAIN.C:10", a) && a == 0x10000, "nom de fichier insensible a la casse");
    check(!t.lookup("main.c:14", a) && !t.lookup("other.c:10", a) && !t.lookup("ain.c:10", a), "lignes ou fichiers inconnus");
    check(t.lookup("loop", a) && a == 0x10006, "symbole de l'ELF");
    check(t.nameFor(0x10008) == "loop", "nom le plus proche");
    // Relogé : base ajoutée aux symboles et aux lignes.
    SymbolTable r;
    check(r.load(path, 0x20000, 0xFFFFFF) && r.lookup("main.c:12", a) && a == 0x30004, "ELF reloge par la base");
    std::remove(path.c_str());
    // Fichiers abîmés : refus, jamais de lecture hors du tampon.
    std::vector<uint8_t> cut(elf.begin(), elf.begin() + 60);
    check(!ed::read(cut, 0, info, err), "ELF tronque refuse");
    std::vector<uint8_t> le = elf;
    le[5] = 1;
    check(!ed::read(le, 0, info, err) && err.find("big-endian") != std::string::npos, "ELF petit-boutiste refuse");
    for (std::size_t k = 52; k < elf.size(); k += 7) {          // octets altérés un à un : pas de plantage
        std::vector<uint8_t> bad = elf;
        bad[k] ^= 0xFF;
        (void)ed::read(bad, 0, info, err);
    }
}
// ELF produits par de vrais outils (tests/elf, recette dans build.sh) : m68k-elf-gcc 16.2.0
// (exécutables liés à $30000, table des lignes de gas en DWARF 3 et DWARF 5 complet ; objet
// relogeable, une section par fonction) et vasmm68k_mot 1.9d (objet relogeable, DWARF 3).
void testRealElf() {
    struct Want { const char* spec; uint32_t addr; };
    auto run = [](const char* path, const std::vector<Want>& wants, const char* lineFile, uint32_t lineAddr,
                  uint32_t line) {
        const std::string n = std::string("ELF reel ") + path;
        if (!std::filesystem::exists(path)) { check(false, n + " : absent"); return; }
        SymbolTable t;
        check(t.load(path, 0, 0xFFFFFF), n + " : lu (" + t.lastError() + ")");
        for (const Want& w : wants) {
            uint32_t a = 0;
            const bool ok = t.lookup(w.spec, a);
            check(ok && a == w.addr, n + " : " + w.spec + " (" + std::to_string(a) + ")");
        }
        std::string file;
        uint32_t got = 0;
        bool exact = false;
        check(t.lineFor(lineAddr, file, got, &exact) && file == lineFile && got == line && exact,
              n + " : ligne a l'adresse (" + file + ":" + std::to_string(got) + ")");
    };
    // gcc lié : vbl (main.c), add et twice (util.c). Plusieurs lignes à la même adresse
    // ($30024 : la ligne 10, discriminateur) — la dernière vaut, comme addr2line.
    for (const char* elf : {"tests/elf/gcc_dwarf3.elf", "tests/elf/gcc_dwarf5.elf"})
        run(elf, {{"vbl", 0x30000}, {"add", 0x30044}, {"twice", 0x3005C}, {"counter", 0x30074},
                  {"main.c:9", 0x30008}, {"main.c:11", 0x3002A}, {"util.c:4", 0x30048}, {"util.c:10", 0x30060},
                  {"util.c:7", 0x3005C}},
            "util.c", 0x30054, 5);
    // Objet relogeable de gcc : .text.add puis .text.twice bout à bout ; noms de fichier de
    // .debug_line_str relogés (DWARF 5).
    run("tests/elf/gcc_dwarf5_rel.elf", {{"add", 0}, {"twice", 0x18}, {"util.c:4", 4}, {"util.c:10", 0x1C}},
        "util.c", 0x2C, 11);
    // vasm : TEXT puis DATA, l'étiquette de DATA après le code.
    run("tests/elf/vasm_dwarf3.elf", {{"start", 0}, {"loop", 0x0A}, {"value", 0x14}, {"demo.s:8", 0x0C}},
        "demo.s", 0x12, 9);
    SymbolTable based;
    uint32_t a = 0;
    check(based.load("tests/elf/vasm_dwarf3.elf", 0x30000, 0xFFFFFF) && based.lookup("demo.s:7", a) && a == 0x3000A,
          "ELF reel vasm : base de chargement");
}
}  // namespace

int testDebuggerTools() {
    testExpr();
    testHandWritten();
    testRoundTrip();
    testProfilerPure();
    testProfilerObservation(MachineType::St, 1u << 20, "roms/etos192uk.img", 120, "ST");
    testProfilerObservation(MachineType::Ste, 1u << 20, "roms/etos256uk.img", 120, "STE");
    testProfilerObservation(MachineType::Tt, 2u << 20, "roms/etos512uk.img", 30, "TT");
    testProfilerObservation(MachineType::Falcon, 4u << 20, "roms/etos512uk.img", 30, "Falcon");
    testElfDwarf();
    testRealElf();
    testStepBack(MachineType::St, 1u << 20, "roms/etos192uk.img", 100, "ST");
    testStepBack(MachineType::Falcon, 4u << 20, "roms/etos512uk.img", 40, "Falcon");
    testImageUndo();
    testStepBackGemdos();
    std::printf("[debugger-tools] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
