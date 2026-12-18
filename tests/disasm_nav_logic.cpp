// Remontée du listing 68000/68030 (core/DisasmNav) : la ligne au-dessus d'une ancre.
//
//  · programmes synthétiques : début connu, vote, repli, bornes de l'espace d'adresses ;
//  · vue du débogueur : PC centré, aller-retour molette et page, curseur ;
//  · EmuTOS EXÉCUTÉ, sur ST (68000, ROM EmuTOS 192 Ko) et Falcon (68030, 512 Ko) : chaque
//    instruction exécutée est un début sûr. Depuis un PC pris dans la trace, sans autre
//    ancre que lui, on remonte de 24 lignes : aucune ne doit tomber au milieu d'une
//    instruction exécutée, et la ligne juste au-dessus doit être l'instruction exécutée
//    qui finit sur le PC quand elle existe.
#include "core/DisasmNav.hpp"
#include "core/Machine.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>

namespace dn = neost::dasmnav;

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::fprintf(stderr, "[disasm-nav] FAIL: %s\n", what); }
}

// Programme synthétique : une instruction par entrée (adresse → longueur). Hors des débuts,
// le décodeur répond « valide, 2 octets » (le pire cas : tout mot passe pour du code).
struct Synth {
    std::map<uint32_t, int> starts;
    dn::Insn operator()(uint32_t a) const {
        const auto it = starts.find(a);
        if (it != starts.end()) return {it->second, true, true};
        return {2, true, true};
    }
};

void testSynthetic() {
    Synth s;
    uint32_t a = 0x1000;
    const int lens[] = {2, 4, 6, 2, 10, 2, 4, 4, 8, 2, 6, 2, 2, 10, 4};
    std::vector<uint32_t> order;
    for (int round = 0; round < 4; ++round)
        for (int len : lens) { s.starts[a] = len; order.push_back(a); a += uint32_t(len); }
    const uint32_t end = a;
    dn::Limits lim = dn::limitsFor68000(0xFFFFFF);
    {
        // Début connu : la remontée reproduit exactement la suite.
        dn::Listing l([&](uint32_t x) { return s(x); }, lim);
        l.addKnown(order.front());
        bool exact = true;
        for (std::size_t i = order.size() - 1; i > 0; --i) {
            const dn::Step st = l.previous(order[i]);
            exact = exact && st.sure && st.addr == order[i - 1];
        }
        check(exact, "depuis un debut connu, chaque ligne precedente est l'instruction reelle");
        check(l.back(end, int(order.size())) == order.front(), "back(fin, n) revient au debut connu");
    }
    {
        // Tout invalide : repli d'un mot, incertain.
        dn::Listing l([](uint32_t) { return dn::Insn{2, false, false}; }, lim);
        const dn::Step st = l.previous(0x2000);
        check(st.addr == 0x1FFE && !st.sure, "rien de decodable : repli d'un mot, marque incertain");
        // Que des instructions valides de 4 octets qui débordent : le mot au-dessus devient
        // une donnée, et la ligne s'enchaîne quand même sur l'ancre.
        dn::Memo memo;
        dn::Listing f([](uint32_t a) { return (a & 2) ? dn::Insn{2, false, false} : dn::Insn{4, true, false}; }, lim, &memo);
        const dn::Step fs = f.previous(0x2002);
        check(fs.addr == 0x2000 && !fs.sure && f.at(0x2000).data && f.next(0x2000) == 0x2002,
              "repli force en donnee : la ligne s'enchaine sur l'ancre");
        dn::Listing again([](uint32_t a) { return (a & 2) ? dn::Insn{2, false, false} : dn::Insn{4, true, false}; }, lim, &memo);
        check(again.at(0x2000).data, "le mot force en donnee est retenu d'une trame a l'autre");
    }
    {
        // Bornes : rien au-dessus de lo ; next ne depasse pas hi.
        dn::Limits small = lim;
        small.lo = 0;
        small.hi = 0xFFFF;
        dn::Listing l([](uint32_t) { return dn::Insn{2, true, true}; }, small);
        check(l.previous(0).addr == 0, "previous(0) reste a 0");
        check(l.back(4, 10) == 0, "back s'arrete a lo");
        check(l.next(0xFFFE) == 0xFFFE, "next ne deborde pas de hi");
        check(l.forward(0xFFF0, 100) == 0xFFFE, "forward s'arrete a la derniere instruction");
        dn::Listing wide([](uint32_t) { return dn::Insn{10, true, true}; }, small);
        check(!wide.at(0xFFFA).valid, "une instruction qui deborde de hi est invalide");
    }
    {
        // Le vote : instruction de 6 octets finissant sur l'ancre, départs faux qui convergent.
        // 0x100: 6 octets (0x100..0x105), 0x106 : ancre. Les mots 0x102 et 0x104 « décodent »
        // en instructions de 6 et 2 octets qui retombent mal ou bien.
        Synth v;
        v.starts = {{0xF0, 4}, {0xF4, 4}, {0xF8, 8}, {0x100, 6}, {0x106, 2}, {0x102, 8}, {0x104, 4}};
        dn::Listing l([&](uint32_t x) { return v(x); }, lim);
        const dn::Step st = l.previous(0x106);
        check(st.sure && st.addr == 0x100, "vote : la suite majoritaire l'emporte");
    }
    {
        // Lecture du texte de Moira.
        check(!dn::fromDisassembly("dc.w $4AFC; ILLEGAL", 2, 0x4AFC, 0).valid, "dc.w = invalide");
        check(!dn::fromDisassembly("dc.w    $A000; opcode 1010", 2, 0xA000, 0).valid, "ligne A ecrite dc.w : invalide pour le decodeur");
        const dn::Insn mv = dn::fromDisassembly("move.l  (a0)+,d0", 2, 0x2018, 0);
        check(mv.valid && mv.likely, "instruction ordinaire valide et vraisemblable");
        check(dn::fromDisassembly("nop", 3, 0x4E71, 0).len == 2 && !dn::fromDisassembly("nop", 3, 0x4E71, 0).valid,
              "longueur impaire refusee");
        // Immédiat d'un octet : octet haut du mot d'extension nul dans le code assemblé.
        check(dn::plausible68k(0x0004, 0x0081), "ori.b #$81,d4 assemble (octet haut nul)");
        check(!dn::plausible68k(0x0004, 0x5681), "ori.b dont l'octet haut vaut $56 : une chaine lue comme du code");
        check(!dn::plausible68k(0x0A00, 0x222F), "eori.b #$2F,d0 a octet haut non nul");
        check(!dn::plausible68k(0x103C, 0x4142), "move.b #imm a octet haut non nul");
        check(!dn::plausible68k(0x0800, 0x0100), "btst #imm a octet haut non nul");
        check(dn::plausible68k(0x157C, 0xFF80), "move.b #-128 etendu par gas (octet haut $FF)");
        check(!dn::plausible68k(0x086A, 0x00FC), "bchg #252 en memoire : une table lue comme du code");
        check(dn::plausible68k(0x0801, 0x001F), "btst #31,d1");
        check(dn::plausible68k(0x0044, 0x5681), "ori.w : le mot entier est la donnee");
        check(dn::plausible68k(0x0108, 0x0010), "movep : pas d'immediat");
        check(dn::plausible68k(0x4E75, 0xFFFF), "rts");
    }
    {
        // La vue : PC centré, aller-retour molette et page, curseur.
        dn::Listing l([&](uint32_t x) { return s(x); }, lim);
        l.addKnown(order.front());
        dn::View v;
        v.rows = 11;
        const uint32_t pc = order[30];
        dn::center(v, l, pc);
        check(v.cursor == pc && dn::rowOf(v, l, pc) == 5, "le PC est au milieu de la vue (rang 5 sur 11)");
        const uint32_t top = v.top;
        dn::scroll(v, l, 3);
        dn::scroll(v, l, -3);
        check(v.top == top, "molette : trois lignes en bas puis en haut reviennent au meme endroit");
        dn::page(v, l, 1);
        dn::page(v, l, -1);
        check(v.top == top, "page bas puis page haut reviennent au meme endroit");
        dn::moveCursor(v, l, 6);
        check(v.cursor == order[36] && dn::rowOf(v, l, v.cursor) == 10, "curseur : six lignes plus bas, derniere ligne visible");
        dn::moveCursor(v, l, 1);
        check(v.cursor == order[37] && dn::rowOf(v, l, v.cursor) == 10, "curseur sous la vue : la vue descend d'une ligne");
        dn::moveCursor(v, l, -12);
        check(v.cursor == order[25] && dn::rowOf(v, l, v.cursor) == 0, "curseur au-dessus : il devient la premiere ligne");
    }
    {
        float rest = 0.0f;
        int sum = 0;
        for (int i = 0; i < 10; ++i) sum += dn::wheelLines(0.25f, rest);
        check(sum == 2, "trackpad : dix quarts de cran font deux lignes");
        check(dn::wheelLines(-1.0f, rest) == -1, "changement de sens : le reste est oublie");
    }
}

// Trace d'EmuTOS : PC exécutés et longueurs, puis remontées depuis des PC de la trace.
struct Exec { int len; };
void testRealCode(const char* label, MachineType type, std::size_t ram, const char* rom,
                  std::initializer_list<int> startFrames, int steps, bool cpu030) {
    if (!std::filesystem::exists(rom)) {
        std::fprintf(stderr, "[disasm-nav] %s: missing %s\n", label, rom);
        ++g_fail;
        return;
    }
    // Une machine par point de départ : trames à pleine vitesse, puis instructions une à une.
    std::vector<std::unique_ptr<Machine>> machines;
    std::map<uint32_t, Exec> executed;
    std::vector<uint32_t> trace;
    for (const int frames : startFrames) {
        auto m = std::make_unique<Machine>(ram, CpuCore::Moira, type);
        m->bus.loadTos(rom);
        m->reset();
        for (int i = 0; i < frames; ++i) m->runFrame();
        for (int i = 0; i < steps; ++i) {
            const uint32_t pc = m->cpu.pc();
            if (!executed.count(pc)) {
                char text[256];
                executed[pc] = {m->cpu.disassemble(text, pc)};
                trace.push_back(pc);
            }
            m->stepInstruction();
        }
        machines.push_back(std::move(m));
    }
    Machine* const m = machines.back().get();     // ROM et RAM basse : mêmes octets d'une machine à l'autre
    const uint32_t mask = m->bus.addressMask();
    auto decode = [&](uint32_t a) {
        uint8_t b = 0;
        if (!m->bus.peekMapped8(a, b) || !m->bus.peekMapped8(a + 1, b)) return dn::Insn{2, false};
        char text[256];
        const int len = m->cpu.disassemble(text, a);
        return dn::fromDisassembly(text, len, m->bus.peek16(a), m->bus.peek16(a + 2));
    };
    // Instruction exécutée qui contient strictement `a` (a au milieu) ?
    auto inside = [&](uint32_t a) {
        auto it = executed.upper_bound(a);
        if (it == executed.begin()) return false;
        --it;
        return it->first < a && a < it->first + uint32_t(it->second.len);
    };
    const dn::Limits lim = cpu030 ? dn::limitsFor68030(mask) : dn::limitsFor68000(mask);
    int samples = 0, middles = 0, withPrev = 0, prevOk = 0, unsure = 0;
    const std::size_t stride = std::max<std::size_t>(1, trace.size() / 600);
    for (std::size_t i = 0; i < trace.size(); i += stride) {
        const uint32_t pc = trace[i];
        dn::Listing l(decode, lim);
        l.addKnown(pc);
        ++samples;
        uint32_t a = pc;
        for (int k = 0; k < 24; ++k) {
            const dn::Step st = l.previous(a);
            if (st.addr == a) break;
            if (!st.sure) ++unsure;
            if (inside(st.addr)) {
                ++middles;
                if (middles <= 5)
                    std::fprintf(stderr, "[disasm-nav] %s: line $%06X inside an executed instruction (from PC $%06X, %d up)\n",
                                 label, st.addr, pc, k + 1);
            }
            a = st.addr;
        }
        // Instruction exécutée qui finit pile sur le PC.
        for (const auto& [e, x] : executed) {
            if (e < pc && e + uint32_t(x.len) == pc) {
                ++withPrev;
                dn::Listing fresh(decode, lim);
                if (fresh.previous(pc).addr == e) ++prevOk;
                break;
            }
            if (e >= pc) break;
        }
        // Aller-retour de la vue autour du PC.
        dn::Listing view(decode, lim);
        view.addKnown(pc);
        dn::View v;
        v.rows = 31;
        dn::center(v, view, pc);
        const uint32_t top = v.top;
        dn::scroll(v, view, 7);
        dn::scroll(v, view, -7);
        const bool wheel = v.top == top;
        dn::page(v, view, 1);
        dn::page(v, view, -1);
        if (!wheel || v.top != top) {
            ++g_fail;
            std::fprintf(stderr, "[disasm-nav] %s: round trip from PC $%06X moved the view ($%06X -> $%06X)\n",
                         label, pc, top, v.top);
        }
    }
    ++g_checks;
    std::printf("[disasm-nav] %s: %zu executed instructions, %d PCs, %d lines in the middle, previous %d/%d, %d unsure\n",
                label, executed.size(), samples, middles, prevOk, withPrev, unsure);
    check(samples >= 100, "assez de PC dans la trace");
    check(middles == 0, "remontee depuis le PC : jamais au milieu d'une instruction executee");
    check(withPrev > 0 && prevOk * 100 >= withPrev * 98, "la ligne au-dessus du PC est l'instruction executee (>= 98 %)");
}
}  // namespace

int testDisasmNav() {
    testSynthetic();
    testRealCode("ST EmuTOS", MachineType::St, 1u << 20, "roms/etos192uk.img", {60, 300, 900}, 200000, false);
    testRealCode("Falcon EmuTOS", MachineType::Falcon, 4u << 20, "roms/etos512uk.img", {60, 300}, 200000, true);
    std::printf("[disasm-nav] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
