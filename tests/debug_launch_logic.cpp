// Débogueur, lot 5 : options de démarrage du bureau (core/DebugLaunch) et dispositions
// personnelles (gui/UserLayouts), sans fenêtre.
#include "core/DebugLaunch.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/PaintModel.hpp"
#include "gui/UserLayouts.hpp"

#include <cstdio>
#include <filesystem>
#include <map>
#include <string>

namespace dl = neost::debuglaunch;
namespace lay = neost::layouts;

namespace {
int g_fail = 0;
void check(bool ok, const char* what) {
    if (!ok) { ++g_fail; std::fprintf(stderr, "[debug-launch] FAIL: %s\n", what); }
}

// RAM de 64 Ko à partir de 0 ; au-delà, refus (comme Bus::pokeRam8 hors RAM).
class SmallRam : public neost::paint::Memory {
public:
    std::map<uint32_t, uint8_t> bytes;
    bool read(uint32_t a, uint8_t& v) const override {
        auto it = bytes.find(a);
        v = it == bytes.end() ? 0 : it->second;
        return a < 0x10000;
    }
    bool write(uint32_t a, uint8_t v) override {
        if (a >= 0x10000) return false;
        bytes[a] = v;
        return true;
    }
};
}  // namespace

int testDebugLaunch() {
    g_fail = 0;
    uint32_t v = 0;
    check(dl::parseHex("$30000", v) && v == 0x30000, "hex with $");
    check(dl::parseHex("0x1F", v) && v == 0x1F, "hex with 0x");
    check(dl::parseHex("fc0030", v) && v == 0xFC0030, "bare hex");
    check(!dl::parseHex("", v) && !dl::parseHex("$", v) && !dl::parseHex("12g", v) && !dl::parseHex("123456789", v),
          "bad hex refused");

    dl::LoadSpec ls;
    std::string err;
    check(dl::parseLoadSpec("30000:fx.bin", ls, err) && ls.where == "30000" && ls.path == "fx.bin", "load spec");
    check(dl::parseLoadSpec("main:C:\\src\\fx.bin", ls, err) && ls.where == "main" && ls.path == "C:\\src\\fx.bin",
          "load spec keeps a Windows drive colon in the path");
    check(!dl::parseLoadSpec("fx.bin", ls, err) && !dl::parseLoadSpec(":fx.bin", ls, err)
          && !dl::parseLoadSpec("30000:", ls, err), "load spec without address or file refused");

    // Un symbole connu passe avant l'hexadécimal, « $ » et « 0x » restent des adresses.
    const dl::SymbolLookup syms = [](const std::string& n, uint32_t& out) {
        if (n == "add") { out = 0x1234; return true; }
        if (n == "main") { out = 0x30000; return true; }
        return false;
    };
    check(dl::resolveAddress("main", syms, v) && v == 0x30000, "symbol");
    check(dl::resolveAddress("add", syms, v) && v == 0x1234, "symbol before hex");
    check(dl::resolveAddress("$add", syms, v) && v == 0xADD, "$ forces hex");
    check(dl::resolveAddress("beef", syms, v) && v == 0xBEEF, "hex when no symbol");
    check(!dl::resolveAddress("nosuch", syms, v), "unknown symbol refused");

    SmallRam ram;
    check(dl::inject(ram, 0x100, {0x4E, 0x71, 0x4E, 0x75}) == 4 && ram.bytes[0x100] == 0x4E && ram.bytes[0x103] == 0x75,
          "inject writes every byte");
    check(dl::inject(ram, 0xFFFE, {1, 2, 3, 4}) == 2, "inject stops at the first byte outside RAM");

    // --- Dispositions personnelles ---
    check(lay::validName("My debug") && !lay::validName("") && !lay::validName("   ") && !lay::validName("a/b")
          && !lay::validName("a##b") && !lay::validName(std::string(41, 'x')), "layout names");
    check(lay::fileNameFor(" My Debug! ") == "my_debug_.layout", "layout file name");
    lay::Snapshot s;
    s.openPanels = {"debugger", "cpu"};
    s.imguiIni = "[Window][Debug##Default]\nPos=60,60\n\n";
    std::string name;
    lay::Snapshot back;
    check(lay::parse(lay::serialize("My debug", s), name, back) && name == "My debug" && back.openPanels == s.openPanels
          && back.imguiIni == s.imguiIni, "layout round trip");
    check(!lay::parse("NeoST layout 1\nname=x\npanel=cpu\n", name, back), "truncated layout refused");
    check(!lay::parse("something else\n[imgui]\n", name, back), "foreign file refused");

    const std::string ini =
        "[Window][A]\nPos=0,0\nDockId=0x00000002,0\n\n"
        "[Window][B]\nPos=0,0\nDockId=0x0000BEEF,1\n\n"
        "[Docking][Data]\nDockSpace ID=0x00000001 Window=0x1 Pos=0,0 Size=800,600 Split=X\n"
        "  DockNode ID=0x00000002 Parent=0x00000001 SizeRef=400,600 Selected=0x0000BEEF\n";
    const std::string kept = lay::dropDanglingDockIds(ini);
    check(kept.find("DockId=0x00000002") != std::string::npos && kept.find("DockId=0x0000BEEF") == std::string::npos
          && kept.find("Selected=0x0000BEEF") != std::string::npos, "dangling DockId dropped, others kept");

    lay::Undo undo;
    check(!undo.available() && !undo.swap(s), "nothing to undo at first");
    lay::Snapshot before; before.openPanels = {"library"};
    undo.remember(before);
    std::optional<lay::Snapshot> prev = undo.swap(s);
    check(prev && prev->openPanels == before.openPanels, "previous layout returns the kept one");
    prev = undo.swap(before);
    check(prev && prev->openPanels == s.openPanels, "previous layout twice comes back");

    // Rangement sur disque, dans un dossier jetable.
    std::error_code ec;
    const std::filesystem::path dir = neost::testtmp::root(ec) / "neost-selftest-layouts";
    std::filesystem::remove_all(dir, ec);
    lay::Store store;
    check(!store.save("x", s, err), "no folder, no save");
    store.setDirectory(dir.string());
    check(store.save("Zeta", s, err) && store.save("alpha", before, err), "save two layouts");
    const std::vector<std::string> names = store.list();
    check(names.size() == 2 && names[0] == "alpha" && names[1] == "Zeta", "list sorted without case");
    lay::Snapshot loaded;
    check(store.load("Zeta", loaded) && loaded.openPanels == s.openPanels, "load a layout");
    check(store.remove("alpha") && store.list().size() == 1, "delete a layout");
    std::filesystem::remove_all(dir, ec);

    std::fprintf(stderr, "[debug-launch] %s\n", g_fail ? "FAIL" : "OK");
    return g_fail;
}
