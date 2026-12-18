// Raccourci de la RAM rapide ($01000000+) : Bus::fastRamSpan et le chemin direct de
// NeostMoira (Cpu68k.cpp, fastRamCpu). Le raccourci ne doit rien changer à ce que voit le
// logiciel : on compare chaque fois le chemin court (carte de chaleur détachée) au chemin
// complet (carte attachée : fastMask_ nul, le raccourci est fermé, tout passe par
// read8Slow et write8Slow comme avant).
//  1. Bus seul (TT, Falcon 68040, Falcon DFB1) : valeurs des lectures 8/16/32 bits et
//     verdicts de busFaultN, alignées ou non, aux bornes de la RAM, à cheval sur sa fin,
//     hors d'elle, et sur un miroir du DFB1 ; écritures 8/16/32 bits comparées octet à
//     octet ; crochet NEOST_WATCH armé (le raccourci se ferme, le crochet voit tout).
//  2. Processeur réel (TT 68030, Falcon 68040) : un programme qui lit, écrit, déborde
//     et faute en RAM rapide, exécuté deux fois. Même durée par instruction, même état
//     architectural (registres, horloge du bus), même latch du bus de données, même
//     nombre d'erreurs de bus et même contenu de la RAM rapide.
#include "core/Machine.hpp"
#include "core/HeatMap.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace {
int g_fail = 0;
void expect(bool ok, const char* what, long long a = 0, long long b = 0) {
    if (!ok) { ++g_fail; std::fprintf(stderr, "[fastram] FAIL: %s (%llx / %llx)\n", what, a, b); }
}
constexpr uint32_t kBase = Bus::kTtRamBase;

// Adresses de test autour des bornes de la RAM rapide de `size` octets.
std::vector<uint32_t> probeAddrs(uint32_t size) {
    std::vector<uint32_t> v;
    for (uint32_t d = 0; d < 8; ++d) v.push_back(kBase + d);
    for (uint32_t d = 1; d <= 8; ++d) v.push_back(kBase + size - d);
    for (uint32_t d = 0; d < 4; ++d) v.push_back(kBase + size + d);
    v.push_back(kBase - 1); v.push_back(kBase - 2); v.push_back(kBase - 3);
    v.push_back(kBase + size / 2 + 1); v.push_back(kBase + size / 2 + 3);
    return v;
}

void fillPattern(std::vector<uint8_t>& r) {
    for (std::size_t i = 0; i < r.size(); ++i) r[i] = uint8_t(i * 37u + (i >> 8) * 11u + 5u);
}

void busLevel(Machine& m, const char* label, const std::vector<uint32_t>& extra = {}) {
    Bus& bus = m.bus;
    fillPattern(bus.ttRam);
    const uint32_t size = uint32_t(bus.ttRam.size());
    std::vector<uint32_t> addrs = probeAddrs(size);
    addrs.insert(addrs.end(), extra.begin(), extra.end());
    if (m.cpu.sr() < 0x2000) m.cpu.setSr(0x2700);
    HeatMap heat;
    expect(bus.fastRamSpan(kBase, 4), label);
    for (uint32_t a : addrs) {
        // Lectures et verdicts : raccourci ouvert, puis fermé.
        const uint32_t r8 = bus.read8(a), r16 = bus.read16(a), r32 = bus.read32(a);
        bool f[3][2];
        for (int w = 0; w < 2; ++w) {
            f[0][w] = bus.busFaultN(a, 1, w); f[1][w] = bus.busFaultN(a, 2, w); f[2][w] = bus.busFaultN(a, 4, w);
        }
        bus.setHeatSink(&heat);
        expect(!bus.fastRamSpan(kBase, 1), "carte attachée : raccourci fermé");
        expect(bus.read8(a) == r8, label, a, r8);
        expect(bus.read16(a) == r16, label, a, r16);
        expect(bus.read32(a) == r32, label, a, r32);
        for (int w = 0; w < 2; ++w) {
            expect(bus.busFaultN(a, 1, w) == f[0][w], "busFaultN.b", a, w);
            expect(bus.busFaultN(a, 2, w) == f[1][w], "busFaultN.w", a, w);
            expect(bus.busFaultN(a, 4, w) == f[2][w], "busFaultN.l", a, w);
        }
        bus.setHeatSink(nullptr);
        // Le raccourci ne doit jamais s'ouvrir sur un accès dont busFaultN dirait vrai.
        for (unsigned n : {1u, 2u, 4u})
            if (bus.fastRamSpan(a, n)) {
                expect(!bus.busFaultN(a, n, false) && !bus.busFaultN(a, n, true), "raccourci sur une faute", a, n);
                expect(n <= size && a - kBase <= size - n, "raccourci hors RAM", a, n);
            }
    }
    // Écritures : même suite, raccourci ouvert puis fermé, depuis le même contenu.
    auto writes = [&](bool closed) {
        fillPattern(bus.ttRam);
        if (closed) bus.setHeatSink(&heat);
        uint32_t v = 0x8BADF00Du;
        for (uint32_t a : addrs) {
            if (a < kBase) continue;             // sous la RAM rapide : registres d'E/S
            bus.write8(a, uint8_t(v)); v = v * 1103515245u + 12345u;
            bus.write16(a + 1, uint16_t(v)); v = v * 1103515245u + 12345u;
            bus.write32(a + 2, v); v = v * 1103515245u + 12345u;
            bus.write32(a, v); v = v * 1103515245u + 12345u;
        }
        if (closed) bus.setHeatSink(nullptr);
        return bus.ttRam;
    };
    const std::vector<uint8_t> fast = writes(false), slow = writes(true);
    expect(fast == slow, label, 0, 0);

    // Crochet NEOST_WATCH armé sur la RAM rapide : il voit chaque octet écrit, quel que
    // soit l'accès (le raccourci 16/32 bits se ferme, write8 l'appelle avant le sien).
    std::vector<std::pair<uint32_t, uint8_t>> seen;
    bus.watchBase_ = kBase + 0x100;
    bus.watchHook = [&](uint32_t addr, uint8_t val) { seen.emplace_back(addr, val); };
    bus.write8(kBase + 0x100, 0x12);
    bus.write16(kBase + 0x102, 0x3456);
    bus.write32(kBase + 0x105, 0x789ABCDEu);
    bus.watchHook = nullptr;
    bus.watchBase_ = 0xFF000000u;
    const std::vector<std::pair<uint32_t, uint8_t>> want = {
        {kBase + 0x100, 0x12}, {kBase + 0x102, 0x34}, {kBase + 0x103, 0x56},
        {kBase + 0x105, 0x78}, {kBase + 0x106, 0x9A}, {kBase + 0x107, 0xBC}, {kBase + 0x108, 0xDE}};
    expect(seen == want, "NEOST_WATCH : chaque octet vu", long(seen.size()), long(want.size()));
}

std::vector<uint8_t> romFrom(const std::vector<uint16_t>& prog) {
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x0000); word(0x8000); word(0x00E0); word(0x0030);   // SSP = $8000, PC = $E00030
    while (at < 0x30) word(0);
    for (uint16_t v : prog) word(v);
    return rom;
}

// Programme en ROM à $E00030. `end` = fin de la RAM rapide. Les erreurs de bus passent
// par un gestionnaire qui compte dans D7, remet la pile et repart en (A5).
std::vector<uint16_t> program(uint32_t end, uint32_t& stopPc) {
    std::vector<uint16_t> p;
    auto pc = [&] { return uint32_t(0xE00030u + 2 * p.size()); };
    auto hi = [](uint32_t v) { return uint16_t(v >> 16); };
    auto lo = [](uint32_t v) { return uint16_t(v); };
    p.insert(p.end(), {0x46FC, 0x2700});                         // move #$2700,sr
    const std::size_t vecAt = p.size() + 1;
    p.insert(p.end(), {0x21FC, 0, 0, 0x0008});                   // move.l #handler,$8.w
    p.insert(p.end(), {0x41F9, hi(kBase), lo(kBase)});           // lea base,a0
    const uint32_t a1 = end - 4;
    p.insert(p.end(), {0x43F9, hi(a1), lo(a1)});                 // lea end-4,a1
    p.insert(p.end(), {0x7E00});                                 // moveq #0,d7
    // Instruction qui peut fauter (à cheval sur la fin ou hors de la RAM) : A5 pointe
    // l'instruction suivante, où le gestionnaire reprend.
    auto risky = [&](std::initializer_list<uint16_t> ins) {
        const std::size_t at = p.size() + 1;
        p.insert(p.end(), {0x4BF9, 0, 0});                       // lea cont,a5
        p.insert(p.end(), ins);
        const uint32_t cont = pc();
        p[at] = hi(cont); p[at + 1] = lo(cont);
    };
    p.insert(p.end(), {0x1010, 0x3210, 0x2410});                 // move.b/w/l (a0)
    p.insert(p.end(), {0x3628, 0x0001, 0x2828, 0x0003});         // move.w 1(a0),d3 ; move.l 3(a0),d4
    risky({0x2A29, 0x0002});                                     // move.l 2(a1),d5 : à cheval sur la fin
    risky({0x3C29, 0x0003});                                     // move.w 3(a1),d6 : à cheval
    p.insert(p.end(), {0x217C, 0x1122, 0x3344, 0x0005});         // move.l #$11223344,5(a0)
    p.insert(p.end(), {0x317C, 0x5566, 0x0009});                 // move.w #$5566,9(a0)
    p.insert(p.end(), {0x12BC, 0x0077, 0x2282});                 // move.b #$77,(a1) ; move.l d2,(a1)
    risky({0x2342, 0x0002});                                     // move.l d2,2(a1) : à cheval
    p.insert(p.end(), {0x5290, 0xD368, 0x0001});                 // addq.l #1,(a0) ; add.w d1,1(a0)
    p.insert(p.end(), {0x4CD0, 0x000F, 0x48E8, 0x000F, 0x0010}); // movem.l (a0),d0-d3 ; movem.l d0-d3,16(a0)
    p.insert(p.end(), {0x4CA8, 0x00F0, 0x0007});                 // movem.w 7(a0),d4-d7 (impair)
    p.insert(p.end(), {0x7E00});                                 // moveq #0,d7
    risky({0x2029, 0x0004});                                     // move.l 4(a1),d0 : hors de la RAM
    risky({0x3341, 0x0008});                                     // move.w d1,8(a1) : hors de la RAM
    risky({0x1029, 0x0004});                                     // move.b 4(a1),d0 : hors de la RAM
    p.insert(p.end(), {0x2010, 0x2029, 0x0000});                 // move.l (a0),d0 ; move.l 0(a1),d0
    stopPc = pc();
    p.insert(p.end(), {0x60FE});                                 // bra *
    const uint32_t handler = pc();
    p[vecAt] = hi(handler); p[vecAt + 1] = lo(handler);
    p.insert(p.end(), {0x5287, 0x2E7C, 0x0000, 0x8000, 0x4ED5}); // addq.l #1,d7 ; movea.l #$8000,a7 ; jmp (a5)
    return p;
}

struct Trace {
    std::vector<int64_t> dt;
    std::vector<uint16_t> db;
    std::vector<Cpu68k::ArchState> arch;
    std::vector<uint8_t> ram;
    std::vector<std::pair<uint32_t, uint8_t>> watched;   // octets vus par NEOST_WATCH
};

Trace runCpu(MachineType type, bool fortyCard, bool closed, bool watch = false) {
    auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, type);
    if (fortyCard) expect(m->setFalconCpu(FalconCpu::Mc68040, 32), "Falcon 68040");
    expect(m->setTtRamSize(4u << 20), "RAM rapide de 4 Mio");
    uint32_t stopPc = 0;
    m->bus.rom = romFrom(program(kBase + (4u << 20), stopPc));
    m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    m->reset();
    fillPattern(m->bus.ttRam);
    HeatMap heat;
    if (closed) m->bus.setHeatSink(&heat);
    Trace t;
    if (watch) {                                  // crochet sur les 768 premiers octets
        m->bus.watchBase_ = kBase;
        m->bus.watchHook = [&t](uint32_t addr, uint8_t v) { t.watched.emplace_back(addr, v); };
    }
    for (int i = 0; i < 200 && m->cpu.pc() != stopPc; ++i) {
        const int64_t t0 = m->sched.now();
        m->stepInstruction();
        t.dt.push_back(m->sched.now() - t0);
        t.db.push_back(m->bus.cpuDb);
        t.arch.push_back(m->cpu.archState());
    }
    expect(m->cpu.pc() == stopPc, "programme mené au bout", m->cpu.pc(), stopPc);
    expect(m->cpu.reg(7) >= 3, "erreurs de bus hors de la RAM", m->cpu.reg(7));
    if (closed) m->bus.setHeatSink(nullptr);
    m->bus.watchHook = nullptr;
    t.ram = m->bus.ttRam;
    return t;
}

bool sameArch(const Cpu68k::ArchState& a, const Cpu68k::ArchState& b) {
    return std::memcmp(a.d, b.d, sizeof a.d) == 0 && std::memcmp(a.a, b.a, sizeof a.a) == 0 &&
           a.usp == b.usp && a.ssp == b.ssp && a.pc0 == b.pc0 && a.sr == b.sr && a.irc == b.irc &&
           a.ird == b.ird && a.busClock == b.busClock && a.halted == b.halted && a.stopped == b.stopped;
}

void cpuLevel(MachineType type, bool fortyCard, const char* label) {
    const Trace fast = runCpu(type, fortyCard, false), slow = runCpu(type, fortyCard, true);
    expect(fast.dt == slow.dt, label, long(fast.dt.size()), long(slow.dt.size()));
    expect(fast.db == slow.db, "latch du bus de données", 0, 0);
    bool arch = fast.arch.size() == slow.arch.size();
    for (std::size_t i = 0; arch && i < fast.arch.size(); ++i) arch = sameArch(fast.arch[i], slow.arch[i]);
    expect(arch, "état architectural instruction par instruction", long(fast.arch.size()), long(slow.arch.size()));
    expect(fast.ram == slow.ram, "contenu de la RAM rapide", 0, 0);
    // NEOST_WATCH armé : chaque octet écrit en RAM rapide lui est montré, chemin court
    // ou complet, dans le même ordre, et rien d'autre ne change.
    const Trace fw = runCpu(type, fortyCard, false, true), sw = runCpu(type, fortyCard, true, true);
    expect(!fw.watched.empty() && fw.watched == sw.watched, "NEOST_WATCH : mêmes octets vus",
           long(fw.watched.size()), long(sw.watched.size()));
    expect(fw.dt == fast.dt && fw.ram == fast.ram, "NEOST_WATCH : aucune autre différence", 0, 0);
}
} // namespace

int testFastRamFastPath() {
    g_fail = 0;
    {
        auto tt = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        expect(tt->setTtRamSize(4u << 20), "TT-RAM de 4 Mio");
        busLevel(*tt, "Bus TT");
    }
    {
        auto f = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Falcon);
        expect(f->setFalconCpu(FalconCpu::Mc68040, 32), "Falcon 68040");
        expect(f->setTtRamSize(4u << 20), "RAM rapide de 4 Mio");
        busLevel(*f, "Bus Falcon 68040");
    }
    {
        // DFB1 : 64 Mio ; $0EFFFFFF et $0F000000 sont des miroirs (banques 14 et 15) qu'un
        // mot à cheval normalise octet par octet sur deux zones différentes.
        auto d = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Falcon);
        expect(d->setFalconCpu(FalconCpu::Dfb1, 50), "Falcon DFB1");
        busLevel(*d, "Bus Falcon DFB1", {0x0EFFFFFEu, 0x0EFFFFFFu, 0x05000000u, 0x04FFFFFFu, 0x1FFFFFFFu});
    }
    {
        // Falcon 68030 nu et ST : pas de RAM rapide, raccourci toujours fermé.
        auto f = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Falcon);
        expect(!f->bus.fastRamSpan(kBase, 1), "Falcon 68030 : pas de raccourci");
        auto st = std::make_unique<Machine>(1u << 20, CpuCore::Moira, MachineType::St);
        expect(!st->bus.fastRamSpan(kBase, 1), "ST : pas de raccourci");
    }
    cpuLevel(MachineType::Tt, false, "TT 68030 : durées par instruction");
    cpuLevel(MachineType::Falcon, true, "Falcon 68040 : durées par instruction");
    return g_fail;
}
