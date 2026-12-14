#include "core/Machine.hpp"
#include <cstdio>
#include <cstring>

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
    return failed;
}
