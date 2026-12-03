// Reprise d'état REFUSÉE ou acceptée pendant une instruction garée (blit HOG à cheval
// sur la fin de trame), et sauvegarde d'un état que la machine refuserait de relire.
// Contrat (Machine.hpp) : une reprise refusée ne touche pas la session, garée ou non ;
// acceptée, elle rend exactement la machine de l'état.
#include "core/Machine.hpp"
#include "util/Crc32.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>

namespace {
// Programme : blits HOG de 256 Ko en boucle, D7 compte les blits achevés.
std::vector<uint8_t> blitLoop() {
    std::vector<uint8_t> b;
    auto w = [&](std::initializer_list<int> v) {
        for (int x : v) { b.push_back(uint8_t(x >> 8)); b.push_back(uint8_t(x)); }
    };
    w({0x46FC, 0x2700, 0x13FC, 0x000A, 0x00FF, 0x8001, 0x7E00});
    const int loop = int(b.size());
    w({0x33FC, 2, 0xFF, 0x8A20, 0x33FC, 2, 0xFF, 0x8A22, 0x23FC, 0x0010, 0, 0xFF, 0x8A24});
    w({0x33FC, 0xFFFF, 0xFF, 0x8A28, 0x33FC, 0xFFFF, 0xFF, 0x8A2A, 0x33FC, 0xFFFF, 0xFF, 0x8A2C});
    w({0x33FC, 2, 0xFF, 0x8A2E, 0x33FC, 2, 0xFF, 0x8A30, 0x23FC, 0x0020, 0, 0xFF, 0x8A32});
    w({0x33FC, 0, 0xFF, 0x8A36, 0x33FC, 1, 0xFF, 0x8A38, 0x33FC, 0x0203, 0xFF, 0x8A3A});
    w({0x33FC, 0xC000, 0xFF, 0x8A3C, 0x0839, 7, 0xFF, 0x8A3C, 0x66F6, 0x5287});
    w({0x303C, 0x3FFF, 0x51C8, 0xFFFE});           // un peu plus d'une trame sans blit
    w({0x6000, uint16_t(loop - int(b.size()) - 2)});
    return b;
}

std::unique_ptr<Machine> boot() {
    auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Ste);
    m->bus.rom.assign(256 * 1024, 0);
    const uint8_t vec[8] = {0, 8, 0, 0, 0, 1, 0, 0};
    std::memcpy(m->bus.rom.data(), vec, 8);
    m->bus.romBase = 0xE00000;
    m->freezeHostClocks();
    const auto p = blitLoop();
    std::copy(p.begin(), p.end(), m->bus.ram.begin() + 0x10000);
    m->reset();
    return m;
}

bool unpark(Machine& m) {
    for (int i = 0; i < 64 && m.parkedInInstruction(); ++i) m.runFrame();
    return !m.parkedInInstruction();
}
bool park(Machine& m) {
    for (int i = 0; i < 64 && !m.parkedInInstruction(); ++i) m.runFrame();
    return m.parkedInInstruction();
}

// Suite de la machine : `frames` trames puis l'état, une fois l'instruction finie.
std::vector<uint8_t> follow(Machine& m, int frames) {
    for (int i = 0; i < frames; ++i) m.runFrame();
    std::vector<uint8_t> s;
    if (!unpark(m) || !m.saveState(s)) s.clear();
    return s;
}

void resign(std::vector<uint8_t>& st) {
    const uint32_t crc = neost::crc32(st.data() + Machine::kStateHeaderSize, st.size() - Machine::kStateHeaderSize);
    std::memcpy(st.data() + Machine::kStateHeaderSize - 4, &crc, 4);
}
}   // namespace

int testStateRefusal() {
    int checks = 0, failures = 0;
    auto ok = [&](const char* name, bool cond) {
        ++checks;
        if (!cond) { ++failures; std::printf("  FAIL state refusal: %s\n", name); }
    };

    // 1. Corps refusé (souris USB là où l'état a un clavier), instruction garée : la
    //    session continue exactement comme une machine à qui on n'a rien demandé.
    {
        auto m = boot(), control = boot();
        std::vector<uint8_t> st;
        for (Machine* x : {m.get(), control.get()}) {
            x->enableNetUsbee();
            x->isp1160.attach(0, UsbDevice::Kind::Keyboard);
            for (int i = 0; i < 3; ++i) x->runFrame();
            ok("unpark", unpark(*x));
            ok("save", x->saveState(st));
            x->isp1160.attach(0, UsbDevice::Kind::Mouse);
            ok("park", park(*x));
            x->psg.regs_[2] = 0x77;
            x->ikbd.setClock(26, 7, 8, 9, 10, 11);
        }
        ok("body refused", !m->loadState(st.data(), st.size()));
        ok("a reason is given", !m->lastStateError().empty());
        ok("still parked", m->parkedInInstruction());
        ok("PSG untouched", m->psg.regs_[2] == 0x77);
        const auto a = follow(*m, 40), b = follow(*control, 40);
        ok("refused while parked: same future", !a.empty() && a == b);
        ok("the state taken afterwards reloads", !a.empty() && m->loadState(a.data(), a.size()));
    }

    // 2. État autonome dont la disquette n'existe plus.
    {
        namespace fs = std::filesystem;
        const fs::path dir = fs::temp_directory_path() / "neost-state-refusal";
        std::error_code ec;
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
        auto m = boot(), control = boot();
        std::vector<uint8_t> st;
        for (Machine* x : {m.get(), control.get()}) {
            const std::string disk = (dir / "d.st").string();
            { std::ofstream f(disk, std::ios::binary); const std::vector<char> z(737280, 0); f.write(z.data(), std::streamsize(z.size())); }
            ok("mount", x->loadDisk(disk));
            for (int i = 0; i < 3; ++i) x->runFrame();
            ok("unpark (media)", unpark(*x));
            ok("save (media)", x->saveStateWithMedia(st));
            x->fdc.eject(0);
            fs::remove(disk, ec);
            ok("park (media)", park(*x));
        }
        ok("missing floppy refused", !m->loadStateWithMedia(st.data(), st.size()));
        ok("still parked (media)", m->parkedInInstruction());
        const auto a = follow(*m, 40), b = follow(*control, 40);
        ok("missing floppy while parked: same future", !a.empty() && a == b);
        fs::remove_all(dir, ec);
    }

    // 3. Reprise ACCEPTÉE pendant l'instruction garée (anticipation, netplay) : la suite
    //    est celle de l'état chargé dans une machine neuve, à l'octet.
    {
        auto m = boot(), fresh = boot();
        std::vector<uint8_t> st;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("unpark (accepted)", unpark(*m) && m->saveState(st));
        ok("park (accepted)", park(*m));
        ok("accepted while parked", m->loadState(st.data(), st.size()) && !m->parkedInInstruction());
        ok("accepted on a fresh machine", fresh->loadState(st.data(), st.size()));
        std::vector<uint8_t> again;
        ok("the loaded state is the saved one", m->saveState(again) && again == st);
        const auto a = follow(*m, 40), b = follow(*fresh, 40);
        ok("accepted while parked: same future as a fresh machine", !a.empty() && a == b);
    }

    // 4. Un état que la machine refuserait de relire n'est pas écrit (MFP : source
    //    pendante sans date) ; la session, elle, reste ouverte à une bonne reprise.
    {
        auto m = boot();
        std::vector<uint8_t> good, bad;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("unpark (save checks)", unpark(*m) && m->saveState(good));
        if (good.empty()) return failures;
        m->mfp.iprb |= 0x80;
        ok("unloadable state not saved", !m->saveState(bad) && bad.empty());
        ok("the refusal names its cause", m->lastStateError().find("annot") != std::string::npos);
        ok("good state loads over the bad session", m->loadState(good.data(), good.size()));
        ok("and the machine saves again", m->saveState(bad) && bad == good);
        // Reprise refusée SUR une session que les contrôles refusent : rendue telle quelle.
        m->mfp.iprb |= 0x80;
        m->psg.regs_[2] = 0x55;
        auto forged = good;
        const std::size_t at = forged.size() - 10;   // bloc GEMDOS, dernier du flux : INF impossible
        std::memset(forged.data() + at, 0xFF, 10);
        resign(forged);
        ok("forged tail refused", !m->loadState(forged.data(), forged.size()));
        ok("bad session restored as it was", (m->mfp.iprb & 0x80) && m->psg.regs_[2] == 0x55);
    }

    // 5. Corps forgé : la configuration de session que l'en-tête a déjà confrontée ne se
    //    change pas par le corps (base et version du TOS, FDC rapide, carte réseau).
    {
        auto m = boot();
        std::vector<uint8_t> good;
        for (int i = 0; i < 3; ++i) m->runFrame();
        ok("unpark (forged)", unpark(*m) && m->saveState(good));
        auto tryFlip = [&](const char* what, auto change, auto undo) {
            std::vector<uint8_t> other;
            change();
            const bool saved = m->saveState(other);
            undo();
            ok("variant saved", saved && other.size() == good.size());
            if (!saved || other.size() != good.size()) return;
            // L'en-tête de la session, le corps de l'autre configuration.
            std::copy(good.begin(), good.begin() + Machine::kStateHeaderSize, other.begin());
            resign(other);
            ok(what, !m->loadState(other.data(), other.size()));
            ok("own state still loads", m->loadState(good.data(), good.size()));
        };
        tryFlip("forged TOS base refused", [&] { m->bus.romBase = 0xFC0000; }, [&] { m->bus.romBase = 0xE00000; });
        const uint16_t tos = m->bus.tosVersion;
        tryFlip("forged TOS version refused", [&] { m->bus.tosVersion = 0x1234; }, [&] { m->bus.tosVersion = tos; });
        tryFlip("forged fast FDC refused", [&] { m->fdc.setFastFdc(true); }, [&] { m->fdc.setFastFdc(false); });
        tryFlip("forged network card refused", [&] { m->ne2000.setEnabled(true); }, [&] { m->ne2000.setEnabled(false); });
        tryFlip("forged USB host refused", [&] { m->isp1160.setEnabled(true); }, [&] { m->isp1160.setEnabled(false); });
        // Taille de la RAM : le flux n'a plus la même longueur, la garde est dans Bus.
        const std::size_t installed = m->bus.ram.size();
        std::vector<uint8_t> other;
        m->bus.ram.resize(installed / 2);
        const bool saved = m->saveState(other) && other.size() > Machine::kStateHeaderSize;
        m->bus.ram.resize(installed);
        ok("state with half the RAM saved", saved);
        if (saved) {
            std::copy(good.begin(), good.begin() + Machine::kStateHeaderSize, other.begin());
            resign(other);
            ok("forged RAM size refused", !m->loadState(other.data(), other.size()));
        }
        ok("RAM size unchanged", m->bus.ram.size() == installed);
        ok("own state still loads after the RAM forgery", m->loadState(good.data(), good.size()));
    }
    std::printf("[selftest-state-refusal] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
