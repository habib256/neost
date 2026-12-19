// Dernier recours d'une reprise d'état : l'état est refusé ET la copie de secours de la
// session ne s'applique pas. La machine doit alors être celle d'une mise sous tension
// (machine neuve de même configuration), garée ou non, et le dire. Reprises refusées
// avec un dossier GEMDOS ouvert, et instruction garée reprise ou abandonnée pendant
// qu'une autre machine est active. Les échecs se provoquent par Machine::stateProbe.
#include "hog_rig.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "util/Log.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <new>
#include <string>

using namespace hogrig;
namespace fs = std::filesystem;

namespace {
std::string g_log;
void capture(const char* text, void*) { g_log += text; }
struct LogCapture {
    LogCapture() { g_log.clear(); neost::log::setSink(capture); }
    ~LogCapture() { neost::log::setSink(nullptr); }
};
bool logged(const char* what) { return g_log.find(what) != std::string::npos; }

enum class How { Fail, Throw, Eat };
void provoke(StateArchive& ar, How how) {
    if (how == How::Throw) throw std::bad_alloc();
    if (how == How::Fail) { ar.fail("selftest: provoked"); return; }
    uint8_t x[7]; ar.raw(x, sizeof x);          // flux décalé : la suite lit n'importe quoi
}
bool isRollback(const StateArchive& ar) { return ar.loading() && ar.backup() && !ar.blank(); }
bool isLoad(const StateArchive& ar)     { return ar.loading() && !ar.backup() && !ar.trial(); }

struct Scratch {
    fs::path dir;
    explicit Scratch(const char* name) : dir(neost::testtmp::root() / name) {
        std::error_code ec; fs::remove_all(dir, ec); fs::create_directories(dir, ec);
    }
    ~Scratch() { std::error_code ec; fs::remove_all(dir, ec); }
    std::string floppy(const char* name, char fill) const {
        const std::string p = (dir / name).string();
        std::ofstream f(p, std::ios::binary);
        const std::vector<char> z(737280, fill);
        f.write(z.data(), std::streamsize(z.size()));
        return p;
    }
};
std::vector<char> bytesOf(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
}   // namespace

int testStateLost() {
    int checks = 0, failures = 0;
    std::string ctx;
    auto ok = [&](const char* name, bool cond) {
        ++checks;
        if (!cond) { ++failures; std::printf("  FAIL state lost [%s]: %s\n", ctx.c_str(), name); std::fflush(stdout); }
    };
    // La machine après l'échec : neuve, qui tourne, sauve, recharge.
    auto expectReset = [&](Machine& m, bool loaded, const std::function<std::unique_ptr<Machine>()>& twin) {
        ok("load refused", !loaded);
        ok("reset reported", m.lastLoadReset() && m.lastStateError().find("reset") != std::string::npos);
        ok("reset logged, no \"restored\"", logged("machine reset") && !logged("session state restored"));
        ok("not parked", !m.parkedInInstruction());
        auto ref = twin();                          // configurée, pas encore sous tension
        ref->hardReset();
        std::vector<uint8_t> a, b;
        ok("saves", m.saveState(a) && ref->saveState(b));
        if (a != b) {
            std::size_t d = Machine::kStateHeaderSize;
            while (d < a.size() && d < b.size() && a[d] == b[d]) ++d;
            std::printf("  first difference at %zu (%zu and %zu bytes)\n", d, a.size(), b.size());
        }
        ok("state of a fresh machine", !a.empty() && a == b);
        for (int i = 0; i < 12; ++i) { m.runFrame(); ref->runFrame(); }
        ok("runs like a fresh machine", m.saveState(a) && ref->saveState(b) && a == b);
        ok("reloads its own state", m.loadState(a.data(), a.size()) && !m.lastLoadReset());
    };

    // 1. Retour impossible, machine garée ou non, à chaque étage du flux et de trois façons.
    for (bool parked : {false, true})
        for (const char* at : {"cpu", "sched", "shifter", "mfp", "fdc", "fin"})
            for (How how : {How::Fail, How::Throw, How::Eat}) {
                ctx = std::string(parked ? "parked " : "idle ") + at + (how == How::Fail ? " fail" : how == How::Throw ? " throw" : " eat");
                auto m = boot();
                std::vector<uint8_t> st;
                for (int i = 0; i < 3; ++i) m->runFrame();
                ok("state taken", unpark(*m) && m->saveState(st));
                ok("phase", parked ? park(*m) : unpark(*m));
                LogCapture log;
                m->stateProbe = [&](StateArchive& ar, const char* who) {
                    if (ar.loading() && !ar.backup() && !std::strcmp(who, "fin")) ar.fail("selftest: body");
                    if (isRollback(ar) && !std::strcmp(who, at)) provoke(ar, how);
                };
                const bool loaded = m->loadState(st.data(), st.size());
                m->stateProbe = nullptr;
                expectReset(*m, loaded, [] { return bare(); });
                ok("a good state loads afterwards", m->loadState(st.data(), st.size()));
                auto fresh = boot();
                ok("same on a fresh machine", fresh->loadState(st.data(), st.size()));
                ok("same future", follow(*m, 8) == follow(*fresh, 8));
            }

    // 2. Exception (mémoire épuisée) dans l'essai à blanc, puis dans le chargement réel
    //    après l'abandon, puis dans la mise de côté de la session.
    {
        ctx = "throw in the trial";
        auto m = boot(), control = boot();
        std::vector<uint8_t> st;
        for (Machine* x : {m.get(), control.get()}) {
            for (int i = 0; i < 3; ++i) x->runFrame();
            ok("state taken", unpark(*x) && x->saveState(st) && park(*x));
        }
        {
            LogCapture log;
            m->stateProbe = [](StateArchive& ar, const char* who) {
                if (ar.trial() && !std::strcmp(who, "mfp")) throw std::bad_alloc();
            };
            ok("refused", !m->loadState(st.data(), st.size()));
            m->stateProbe = nullptr;
            ok("session restored, not reset", !m->lastLoadReset() && logged("session state restored") && m->parkedInInstruction());
        }
        ctx = "throw while setting the session aside";
        {
            m->stateProbe = [](StateArchive& ar, const char* who) {
                if (!ar.loading() && ar.backup() && !std::strcmp(who, "mfp")) throw std::bad_alloc();
            };
            ok("refused", !m->loadState(st.data(), st.size()) && !m->lastLoadReset() && !m->lastStateError().empty());
            m->stateProbe = nullptr;
        }
        ok("still parked", m->parkedInInstruction());
        const auto a = follow(*m, 30), b = follow(*control, 30);
        ok("same future as the control", !a.empty() && a == b);
    }
    for (const char* at : {"cpu", "sched", "mfp", "fin"}) {
        ctx = std::string("throw in the real load, ") + at;
        auto m = boot();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", unpark(*m) && m->saveState(st) && park(*m));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, at)) throw std::bad_alloc();
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        expectReset(*m, loaded, [] { return bare(); });
    }
    // Même la machine neuve ne se verse pas : refus, remise à zéro ordinaire, rien de muet.
    {
        ctx = "blank image refused too";
        auto m = boot();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", unpark(*m) && m->saveState(st) && park(*m));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char*) {
            if (ar.loading() && !ar.trial()) throw std::bad_alloc();
            if (ar.trial()) ar.fail("selftest: body");
        };
        ok("refused", !m->loadState(st.data(), st.size()));
        m->stateProbe = nullptr;
        ok("reported", m->lastLoadReset() && logged("machine reset") && !logged("session state restored"));
        ok("unparked", !m->parkedInInstruction());
        ok("a good state loads", m->loadState(st.data(), st.size()));
        auto fresh = boot();
        ok("same future", fresh->loadState(st.data(), st.size()) && follow(*m, 8) == follow(*fresh, 8));
    }

    // 3. Corps forgé qui pose une horloge absurde avant d'être refusé, retour impossible :
    //    hardReset seul gardait cette horloge.
    {
        ctx = "absurd clock";
        auto m = boot();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", unpark(*m) && m->saveState(st));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, "shifter")) {
                m->sched.schedule(Scheduler::BLITTER, int64_t(1) << 59);
                m->sched.syncTo(int64_t(1) << 58);
                ar.fail("selftest: body");
            }
            if (isRollback(ar) && !std::strcmp(who, "cpu")) throw std::bad_alloc();
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        expectReset(*m, loaded, [] { return bare(); });
    }

    // 4. La configuration de session survit : FPU, moniteur, FDC rapide, clé, port (Mega
    //    STE) ; TT-RAM et octets sur pile (TT).
    {
        ctx = "Mega STE configuration";
        auto make = [] {
            auto m = bare(MachineType::MegaSte);
            m->bus.setFpuPresent(true);
            m->mfp.setColorMonitor(false);
            m->fdc.setFastFdc(true);
            m->setDongle(CartridgeKey::Model::Notator);
            m->plugPort(PortDevices::Port::Printer, PortDevices::Device::ProSound);
            return m;
        };
        auto m = make();
        m->hardReset();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", m->saveState(st));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, "shifter")) { m->bus.fpu.present = false; m->mfp.setColorMonitor(true); ar.fail("selftest"); }
            if (isRollback(ar)) throw std::bad_alloc();
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        expectReset(*m, loaded, make);
        ok("FPU, mono and fast FDC kept", m->bus.fpu.present && !m->mfp.colorMonitor() && m->fdc.fastFdc());
    }
    {
        ctx = "NetUSBee configuration";
        auto make = [] { auto m = bare(); m->enableNetUsbee(); m->isp1160.attach(0, UsbDevice::Kind::Keyboard); return m; };
        auto m = make();
        m->hardReset();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", m->saveState(st));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, "fin")) ar.fail("selftest");
            if (isRollback(ar) && !std::strcmp(who, "shifter")) provoke(ar, How::Eat);
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        expectReset(*m, loaded, make);
        ok("cards kept", m->ne2000.enabled() && m->isp1160.enabled()
           && m->isp1160.device(0).kind() == UsbDevice::Kind::Keyboard);
    }
    {
        ctx = "TT configuration";
        auto make = [] {
            auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
            m->bus.rom.assign(512 * 1024, 0);
            const uint8_t boot_[10] = {0x00, 0x1F, 0xF0, 0x00, 0x00, 0xE0, 0x00, 0x08, 0x60, 0xFE};
            std::memcpy(m->bus.rom.data(), boot_, sizeof boot_);
            m->bus.romBase = 0xE00000;
            m->freezeHostClocks();
            m->setTtRamSize(4u << 20);
            m->bus.ttRtc().select(0x20);
            m->bus.ttRtc().write(0x5A);               // octet sur pile
            return m;
        };
        auto m = make();
        m->hardReset();
        const std::string battery = m->bus.ttRtc().batteryImage();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", m->saveState(st));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, "fin")) ar.fail("selftest");
            if (isRollback(ar) && !std::strcmp(who, "sched")) provoke(ar, How::Eat);
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        expectReset(*m, loaded, make);
        ok("TT-RAM and battery kept", m->bus.ttRam.size() == (4u << 20)
           && m->bus.ttRtc().batteryImage().substr(0, battery.size()) == battery);
    }

    {
        ctx = "Falcon 68LC040 à 32 MHz";
        auto make = [] {
            auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Falcon);
            m->bus.rom.assign(512 * 1024, 0);
            const uint8_t boot[] = {0, 0x10, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};
            std::memcpy(m->bus.rom.data(), boot, sizeof boot);
            m->bus.romBase = 0xE00000;
            m->freezeHostClocks();
            m->setFalconCpu(FalconCpu::Mc68LC040, 32);
            m->setTtRamSize(4u << 20);
            return m;
        };
        auto m = make();
        m->hardReset();
        m->runFrame();
        m->bus.write32(0x01000010u, 0x12345678u);
        std::vector<uint8_t> st;
        ok("state taken", m->saveState(st));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (isLoad(ar) && !std::strcmp(who, "fin")) ar.fail("selftest");
            if (isRollback(ar) && !std::strcmp(who, "sched")) ar.fail("selftest: rollback");
        };
        const bool loaded = m->loadState(st.data(), st.size());
        m->stateProbe = nullptr;
        ok("68LC040, 32 MHz and fast RAM size kept",
           m->cpu.falconCpu() == FalconCpu::Mc68LC040 && m->cpu.falconCpuMhz() == 32
               && m->bus.ttRam.size() == (4u << 20));
        expectReset(*m, loaded, make);
    }

    // 5. État autonome : les lecteurs restent ceux de la session, fichiers hôtes compris, et
    //    la disquette recréée pour l'état refusé disparaît.
    for (int step = 0; step < 4; ++step) {
        ctx = "media, step " + std::to_string(step);
        Scratch dir("neost-state-lost");
        const std::string d1 = dir.floppy("one.st", 1), d2 = dir.floppy("two.st", 2);
        auto m = boot();
        m->fdc.setMediaRecreateFilter([](const std::string&) { return true; });
        ok("mount one", m->loadDisk(d1));
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("state taken", unpark(*m) && m->saveStateWithMedia(st));
        ok("mount two", m->loadDisk(d2));
        std::error_code ec;
        fs::remove(d1, ec);
        ok("phase", (step & 1) ? park(*m) : unpark(*m));
        LogCapture log;
        m->stateProbe = [&](StateArchive& ar, const char* who) {
            if (step == 3) { if (isLoad(ar) && !std::strcmp(who, "fin")) throw std::bad_alloc(); return; }
            if (ar.loading() && !ar.backup() && !std::strcmp(who, "fin")) { if (step == 2) throw std::bad_alloc(); ar.fail("selftest"); }
            if (isRollback(ar) && !std::strcmp(who, "fdc")) provoke(ar, step == 0 ? How::Eat : How::Throw);
        };
        const bool loaded = m->loadStateWithMedia(st.data(), st.size(), /*recreateMissing=*/true);
        m->stateProbe = nullptr;
        ok("drive A is still the session's", m->fdc.mountedPath() == d2);
        ok("recreated floppy removed", !fs::exists(d1));
        ok("session floppy untouched", bytesOf(d2) == std::vector<char>(737280, 2));
        ok("drive B empty", !m->fdc.inserted(1));
        // Une disquette déjà là à la mise sous tension n'a pas de phase d'insertion
        // (Mediach) : l'état est celui d'une machine neuve sans lecteur occupé.
        expectReset(*m, loaded, [] { return bare(); });
        ok("a floppy still mounts", m->loadDisk(dir.floppy("three.st", 3)));
        m->runFrame();
    }

    // 6. Reprise refusée, instruction garée, dossier GEMDOS monté et fichier ouvert
    //    modifié depuis la sauvegarde : même avenir qu'une machine à qui on n'a rien
    //    demandé, et les handles servent encore.
    {
        ctx = "GEMDOS";
        Scratch dir("neost-state-lost-gemdos");
        const fs::path file = dir.dir / "A.TXT";
        const auto t0 = fs::file_time_type::clock::now() - std::chrono::hours(2);
        struct Result { std::vector<uint8_t> state; int c1 = 0, c2 = 0, c3 = 0, closed = 1; bool refused = true, parked = false, named = false; };
        auto play = [&](bool tryLoad) {
            Result r;
            { std::ofstream(file, std::ios::trunc) << "abcdef"; }
            fs::last_write_time(file, t0);
            auto m = boot();
            Bus& bus = m->bus;
            m->gemdos.setDirectory(dir.dir.string());
            m->reset();
            const uint32_t a7 = m->cpu.reg(15); const uint16_t sr = m->cpu.sr();
            auto trap = [&](int op) {
                const uint32_t d0 = m->cpu.reg(0), sp = m->cpu.reg(15); const uint16_t s = m->cpu.sr();
                m->cpu.setReg(15, 0x1000); m->cpu.setSr(0x2700);
                bus.write16(0x1000, 0x2700); bus.write32(0x1002, 0x10000); bus.write16(0x1006, uint16_t(op));
                m->gemdos.handleOpcode(8);
                const int out = int32_t(m->cpu.reg(0));
                m->cpu.setReg(0, d0); m->cpu.setReg(15, sp); m->cpu.setSr(s);
                return out;
            };
            auto readByte = [&](int h) {
                bus.write16(0x1008, uint16_t(h)); bus.write32(0x100A, 1); bus.write32(0x100E, 0x4000);
                const int n = trap(0x3F);
                return n == 1 ? int(bus.read8(0x4000)) : n;
            };
            m->cpu.setSr(0x2700); m->cpu.setReg(15, 0x1000);
            bus.write32(0x4F2, 0x2000); bus.write32(0x2028, 0x2200);
            bus.write32(0x2200, 0x2400); bus.write32(0x2420, 0x2800);
            m->gemdos.handleOpcode(10);
            m->cpu.setReg(15, a7); m->cpu.setSr(sr);
            const std::string name = "C:\\A.TXT";
            for (std::size_t i = 0; i <= name.size(); ++i) bus.write8(0x3000 + uint32_t(i), i < name.size() ? uint8_t(name[i]) : 0);
            bus.write32(0x1008, 0x3000); bus.write16(0x100C, 0);
            const int h = trap(0x3D);
            r.c1 = readByte(h);
            for (int i = 0; i < 3; ++i) m->runFrame();
            std::vector<uint8_t> st;
            const bool taken = unpark(*m) && m->saveState(st);
            { std::ofstream(file, std::ios::app) << "ghi"; }           // modifié par l'hôte
            fs::last_write_time(file, t0 + std::chrono::hours(1));
            r.parked = taken && park(*m);
            if (tryLoad) {
                LogCapture log;
                r.refused = !m->loadState(st.data(), st.size());
                r.named = logged("file missing, changed");
                r.parked = r.parked && m->parkedInInstruction() && !m->lastLoadReset();
            }
            for (int i = 0; i < 20; ++i) m->runFrame();
            if (!unpark(*m)) return r;
            r.c2 = readByte(h);
            m->saveState(r.state);
            r.c3 = readByte(h);
            bus.write16(0x1008, uint16_t(h));
            r.closed = trap(0x3E);
            return r;
        };
        const Result control = play(false), got = play(true);
        ok("reads before", control.c1 == 'a' && got.c1 == 'a');
        ok("changed host file refused while parked, session kept", got.refused && got.parked && got.named);
        ok("same future as the control", !got.state.empty() && got.state == control.state);
        ok("the handle still reads where it was", got.c2 == 'b' && got.c3 == 'c' && control.c2 == 'b');
        ok("and closes", got.closed == 0);
    }

    // 7. Instruction garée d'une machine, une autre active entre-temps (ou détruite) :
    //    reprise, reset et destruction passent par l'état de la bonne machine.
    {
        ctx = "two machines";
        auto alone = boot();
        for (int i = 0; i < 3; ++i) alone->runFrame();
        ok("parked alone", park(*alone));
        const auto want = follow(*alone, 20);
        for (int mode = 0; mode < 4; ++mode) {
            auto a = boot();
            for (int i = 0; i < 3; ++i) a->runFrame();
            ok("parked", park(*a));
            auto b = boot(MachineType::MegaSte);
            b->cpu.run(500);
            b->bus.write8(0xFF8E21, 0x02);                 // l'autre à 16 MHz : autre conversion d'horloge
            for (int i = 0; i < 4; ++i) b->runFrame();
            if (mode == 1) b.reset();
            if (mode <= 1) ok("resumed like alone", !want.empty() && follow(*a, 20) == want);
            if (mode == 2) {
                a->reset();
                for (int i = 0; i < 3; ++i) { b->runFrame(); a->runFrame(); }
                std::vector<uint8_t> s;
                ok("reset while the other is active", unpark(*a) && a->saveState(s) && a->loadState(s.data(), s.size()));
            }
            if (mode == 3) {                               // détruite garée, l'autre intacte
                b->runFrame();
                a.reset();
                for (int i = 0; i < 3; ++i) b->runFrame();
                std::vector<uint8_t> s;
                ok("other machine alive", unpark(*b) && b->saveState(s) && b->loadState(s.data(), s.size()));
            }
        }
    }
    // 8. Même chose quand le blit finit tout de suite après la fin de trame : aucun
    //    événement de la trame suivante ne réactive la machine avant la suite de
    //    l'instruction. Le compte X le plus court qui gare est cherché par dichotomie.
    {
        ctx = "two machines, blit ending at the frame edge";
        auto once = [](int x) {
            auto m = boot();
            uint8_t* p = m->bus.ram.data() + 0x10000;
            std::size_t at = 0;                            // MOVE.W #X,$FF8A36
            for (std::size_t i = 0; i < 200; i += 2)
                if (p[i] == 0x33 && p[i + 1] == 0xFC && p[i + 6] == 0x8A && p[i + 7] == 0x36) at = i;
            p[at + 2] = uint8_t(x >> 8); p[at + 3] = uint8_t(x);
            m->reset();
            m->runFrame();
            return m;
        };
        int lo = 1, hi = 60000;                            // lo ne gare pas, hi gare
        ok("bounds", !once(lo)->parkedInInstruction() && once(hi)->parkedInInstruction());
        while (hi - lo > 1) { const int mid = (lo + hi) / 2; (once(mid)->parkedInInstruction() ? hi : lo) = mid; }
        for (int x = hi; x < hi + 10; ++x) {
            auto alone = once(x);
            const auto want = follow(*alone, 2);
            auto a = once(x);
            ok("parked at the edge", a->parkedInInstruction());
            auto b = boot(MachineType::MegaSte);
            b->cpu.run(500);
            b->bus.write8(0xFF8E21, 0x02);
            b->runFrame();
            if (x & 1) b.reset();
            ok("same future", !want.empty() && follow(*a, 2) == want);
        }
    }
    std::printf("[selftest-state-lost] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
