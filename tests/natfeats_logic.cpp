#include "core/Machine.hpp"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

// TT sous PMMU, TT-RAM logée ailleurs qu'à son adresse physique, comme sous Linux/m68k
// quand le noyau tourne en TT-RAM : logique $02000000 → physique $01000000, et l'adresse
// logique $01000000 n'existe pas. Sans la distinction, tout pointeur du noyau est refusé.
// [C] Linux arch/m68k/emu/natfeat.c et nfeth.c : virt_to_phys() sur chaque pointeur.
// [D] ARAnyM src/include/natfeats.h:38 @ e71f71f0 (NATFEAT_PHYS_ADDR).
static int testNatFeatsMmu() {
    int failed = 0;
    auto check = [&](bool ok, const char* text) {
        if (!ok) { ++failed; std::fprintf(stderr, "[natfeats] FAIL MMU: %s\n", text); }
    };
    auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    auto put = [&](size_t o, std::initializer_list<uint16_t> ws) {
        for (uint16_t w : ws) { rom[o++] = uint8_t(w >> 8); rom[o++] = uint8_t(w); }
    };
    put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
    put(0x30, {0xF039, 0x4C00, 0x00E0, 0x0300,      // PMOVE $E00300,CRP
               0xF039, 0x4000, 0x00E0, 0x0308,      // PMOVE $E00308,TC
               0x60FE});                            // BRA.S *
    // CRP : descripteurs de 4 octets en $4000. TC : E, pages de 32 Kio, TIA = 8, TIB = 9,
    // soit 256 entrées de 16 Mio en terminaison anticipée.
    put(0x300, {0x8000, 0x0002, 0x0000, 0x4000, 0x80F0, 0x8900});
    m->bus.rom = rom;
    m->bus.romBase = 0xE00000;
    check(m->setTtRamSize(4u << 20), "TT-RAM fitted");
    m->freezeHostClocks();
    m->reset();
    auto& b = m->bus;
    for (uint32_t i = 0; i < 256; ++i) b.write32(0x4000 + 4 * i, i << 24 | 1);
    b.write32(0x4004, 0);
    b.write32(0x4008, 0x01000001);
    m->cpu.run(2000);
    constexpr uint32_t phys = 0x01000000, logical = 0x02000000, stack = 0x3000, text = 0x5000;
    uint32_t p = 0;
    check(m->cpu.regs030().mmuEnabled && m->cpu.translate(logical, 5, false, p) && p == phys &&
          !m->cpu.translate(phys, 5, false, p), "translation tables");

    auto& nf = m->nf;
    nf.enabled = true;
    nf.network = std::make_unique<NetBackendLoop>();
    // Les arguments sont posés en physique et lus par leur adresse logique.
    auto invoke = [&](bool lookup, bool super, std::initializer_list<uint32_t> args) {
        uint32_t at = phys + stack + 4;
        for (auto v : args) { b.write32(at, v); at += 4; }
        return nf.invoke(lookup, logical + stack, super, 0);
    };
    auto name = [&](const char* s) {
        for (size_t i = 0; i <= std::strlen(s); ++i) b.write8(phys + text + uint32_t(i), uint8_t(s[i]));
    };
    name("ETHERNET");
    const uint32_t eth = uint32_t(invoke(true, true, {phys + text}));
    check(eth, "supervisor name is physical");
    // Début de Linux : virt_to_phys() rend encore l'adresse logique (page_mm.h, avant
    // paging_init). Le nom trouvé en logique entraîne les appels, le suivant les ramène.
    b.write32(phys + text + 0x20, 0);
    check(uint32_t(invoke(true, true, {logical + text})) == eth &&
          invoke(false, true, {eth + 8, 0, logical + text + 0x20, 6}) == 1 &&
          b.read16(phys + text + 0x20) == 0x024E, "early kernel pointers are logical");
    b.write32(phys + text + 0x20, 0);
    check(uint32_t(invoke(true, true, {phys + text})) == eth &&
          invoke(false, true, {eth + 8, 0, logical + text + 0x20, 6}) <= 0 &&
          b.read32(phys + text + 0x20) == 0, "a physical name restores physical pointers");
    check(uint32_t(invoke(true, false, {logical + text})) == eth && invoke(true, false, {phys + text}) <= 0,
          "user name stays behind the MMU");
    check(invoke(false, true, {eth + 3, 0}) == 0, "ifup");
    check(invoke(false, true, {eth + 8, 0, phys + text, 6}) == 1 && b.read16(phys + text) == 0x024E,
          "MAC written to a physical buffer");
    for (uint32_t i = 0; i < 60; ++i) b.write8(phys + text + i, uint8_t(i + 1));
    check(invoke(false, true, {eth + 7, 0, phys + text, 60}) == 0, "send from a physical buffer");
    nf.poll();
    check(nf.irq() && invoke(false, true, {eth + 6, 0, phys + text + 0x100, 60}) == 0 &&
          b.read8(phys + text + 0x100) == 1 && b.read8(phys + text + 0x100 + 59) == 60,
          "receive into a physical buffer");
    check(invoke(false, true, {eth + 2, 1}) == 0 && !nf.irq(), "IRQ acknowledged");
    name("NF_NAME");
    const uint32_t id = uint32_t(invoke(true, true, {phys + text}));
    b.write32(phys + text, 0);
    check(invoke(false, false, {id, phys + text, 16}) < 0 && b.read32(phys + text) == 0,
          "user cannot reach an unmapped page");
    check(invoke(false, false, {id, logical + text, 16}) == 5 && b.read16(phys + text) == 0x4E65,
          "user buffer is logical");
    // fVDI garde des pointeurs logiques : NF_FVDI 9 rend la couleur dans un tampon invité.
    nf.enableVdi();
    name("fVDI");
    const uint32_t vdi = uint32_t(invoke(true, true, {phys + text}));
    invoke(false, true, {vdi + 15});
    invoke(false, true, {vdi + 12, 640, 480, 32});
    b.write32(phys + text, 0x55AA55AA);
    invoke(false, true, {vdi + 9, 1, 1000, 1000, 1000, logical + text});
    check(b.read32(phys + text) != 0x55AA55AA, "fVDI pointers stay logical");
    return failed;
}

int testNatFeats() {
    auto m = std::make_unique<Machine>();
    auto& nf = m->nf;
    auto& b = m->bus;
    int failed = 0;
    auto check = [&](bool ok, const char* text) {
        if (!ok) { ++failed; std::fprintf(stderr, "[natfeats] FAIL %s\n", text); }
    };
    constexpr uint32_t stack = 0x3000, text = 0x4000;
    auto id = [&](const char* name) {
        std::strcpy(reinterpret_cast<char*>(b.ram.data()) + text, name);
        b.write32(stack + 4, text);
        return nf.invoke(true, stack, false, 0);
    };
    auto call = [&](uint32_t code, std::initializer_list<uint32_t> args, bool super = true) {
        uint32_t p = stack + 4;
        b.write32(p, code);
        for (auto v : args) { p += 4; b.write32(p, v); }
        return nf.invoke(false, stack, super, 123);
    };
    check(!nf.enabled, "opt-in");
    nf.enabled = true;
    check(!id("CLIPBRD") && !id("ETHERNET") && !id("HOSTFS") && !id("fVDI") &&
          !id("NF_COMMAND"), "no implicit grants");
    check(call(id("nf_version"), {}) == 65536 && call(id("NF_CYCLES"), {}) == 123, "version/cycles");
    const auto name = id("NF_NAME");
    check(call(name, {text, 3}) == 5 && b.read16(text) == 0x4e65 && !b.read8(text + 2), "short buffer");
    auto end = uint32_t(b.ram.size()) - 1;
    b.write8(end, 0x42);
    check(call(name, {end, 5}) < 0 && b.read8(end) == 0x42, "no partial write");
    check(nf.invoke(false, 0xfffffffe, false, 0) < 0, "stack wrap");
    check(call(id("NF_SHUTDOWN"), {}, false) < 0 && !nf.exiting, "privilege");
    std::string host = "été\n";
    nf.getText = [&] { return host; };
    nf.putText = [&](const auto& s) { host = s; };
    const auto clip = id("CLIPBRD");
    check(clip && call(clip, {}) == 1, "clipboard version");
    call(clip + 1, {0, 1});
    check(call(clip + 3, {0, text, 30, 0}) == 5 && b.read32(text) == 0x8274820d &&
          b.read8(text + 4) == 10, "UTF-8 to Atari ST");
    call(clip + 2, {0});
    host.clear();
    call(clip + 1, {0, 2});
    check(call(clip + 4, {0, text, 5, 0}) == 5, "clipboard write");
    call(clip + 2, {0});
    check(host == "été\n", "Atari ST to UTF-8");
    call(clip + 1, {1, 0});
    check(call(clip + 4, {1, text, 7, UINT32_MAX}) < 0, "clipboard bounds");
    call(clip + 2, {1});
    check(host == "été\n", "failed write leaves clipboard unchanged");
    call(clip + 1, {1, 0});
    call(clip + 2, {1});
    check(host.empty(), "empty write truncates scrap.txt");
    nf.network = std::make_unique<NetBackendLoop>();
    const auto eth = id("ETHERNET");
    check(eth && call(eth, {}) == 5 && call(eth + 1, {}) == 5, "Ethernet ABI");
    check(call(eth + 3, {0}, false) < 0 && call(eth + 3, {0}) == 0, "ifup");
    check(call(eth + 8, {0, text, 6}) == 1 && b.read8(text) == 2, "MAC");
    check(call(eth + 7, {0, text, 60}) == 0, "send");
    nf.poll();
    check(nf.irq() && call(eth + 2, {0}) == 1 && call(eth + 5, {0}) == 60, "IRQ pending");
    check(!call(eth + 6, {0, text+128, 60}) &&
          !std::memcmp(&b.ram[text], &b.ram[text+128], 60), "receive");
    call(eth + 2, {1});
    check(!nf.irq(), "IRQ acknowledged");
    nf.enableVdi();
    auto vdi = id("fVDI");
    call(vdi + 15, {});
    call(vdi + 12, {1024, 768, 32});
    int w = 0, h = 0;
    check(vdi && nf.display(w, h) && w == 1024 && h == 768, "VDI display");
    call(id("NF_EXIT"), {42}, false);
    check(nf.exiting && nf.exitCode == 42, "guest status");
    nf.reset();
    check(!nf.exiting && !nf.display(w, h), "reset");
    return failed + testNatFeatsMmu();
}
