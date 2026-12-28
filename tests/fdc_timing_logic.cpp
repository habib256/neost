// FDC : wait states asymétriques (CPU réel) et ancrage local anti-dérive.
// Hatari fdc.c DiskController*_Word / DmaModeControl / InterruptHandler_Update.
#include "core/Bus.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Cpu68k.hpp"
#include "core/Scheduler.hpp"
#include "core/YM2149.hpp"
#include "io/Fdc.hpp"
#include "io/Mfp.hpp"
#include "core/Pacing.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <vector>

namespace {
struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, int64_t got, int64_t expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[fdc-timing] FAIL %s: got %lld, expected %lld\n",
                     label, static_cast<long long>(got), static_cast<long long>(expected));
    }
};
struct CpuRig {
    Bus bus{512 * 1024};
    Cpu68k cpu{bus};
    YM2149 psg;
    Mfp mfp;
    Fdc fdc{bus, psg, mfp};
    CpuRig(MachineType machine, bool fast) {
        bus.machine = machine; bus.cpu = &cpu; bus.fdc = &fdc;
        fdc.reset(true);
        cpu.setMegaSteSpeed(fast);
    }
    int execute(uint16_t opcode, uint16_t address, uint16_t mode) {
        // Préparation hors run : ne doit facturer aucun wait state d'observation.
        bus.write16(0xFF8606, mode);
        // Code en ROM (FAST à 16 MHz) : un préfetch RAM absorberait parfois
        // l'attente dans son alignement au prochain créneau de bus ST.
        bus.romBase = 0xFC0000; bus.rom.resize(8192);
        auto word = [&](unsigned at, uint16_t value) {
            bus.rom[at] = uint8_t(value >> 8); bus.rom[at + 1] = uint8_t(value);
        };
        word(0, 4); word(2, 0); word(4, 0xFC); word(6, 0x1000);
        word(0x1000, opcode); word(0x1002, address);
        word(0x1004, 0x4E71); word(0x1006, 0x4E71);
        cpu.reset(); cpu.setReg(0, 0);
        return cpu.run(1); // une instruction entière, même si elle dépasse 1 cycle
    }
};
struct EventRig {
    Bus bus{512 * 1024};
    YM2149 psg;
    Mfp mfp;
    Scheduler sched;
    Fdc fdc{bus, psg, mfp};
    int64_t live = 0;
    EventRig(bool fast, MachineType machine) {
        bus.machine = machine;
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::FDC, [this] { fdc.onFdcEvent(); });
        fdc.setScheduler(&sched); fdc.setFastFdc(fast);
        psg.reset(); fdc.reset(true);
        fdc.write8(0xFF8606, 0); fdc.write8(0xFF8607, 0x80);
        fdc.write8(0xFF8604, 0); fdc.write8(0xFF8605, 0xD0);
    }
};
}

int testFdcTiming() {
    Checks c;
    const struct { MachineType machine; bool fast; } profiles[] = {
        {MachineType::St, false}, {MachineType::Ste, false},
        {MachineType::MegaSte, false}, {MachineType::MegaSte, true}
    };
    // Même instruction vers adresse DMA ou registre FDC : seule la cible MMIO
    // change (la RAM aurait sa propre contention à 16 MHz). Les cycles retournés
    // sont BUS ; à 16 MHz les quatre cycles CPU de WaitState valent 2.
    const struct { uint16_t opcode, address, mode; int waits; } cases[] = {
        {0x3038, 0x8604, 0x80, 1}, // MOVE.W abs.w,D0 : WD
        {0x3038, 0x8604, 0x88, 1}, // HDC
        {0x3038, 0x8604, 0x90, 0}, // SCREG : lecture sans wait
        {0x3038, 0x8604, 0x98, 0}, // SCREG prioritaire sur HDC
        {0x3038, 0x8606, 0x80, 0}, // statut DMA
        {0x31C0, 0x8604, 0x86, 1}, // MOVE.W D0,abs.w : DR
        {0x31C0, 0x8604, 0x88, 1}, // commande HDC
        {0x31C0, 0x8604, 0x90, 1}, // écriture SCREG
        {0x31C0, 0x8606, 0x80, 1}, // contrôle DMA
        {0x2038, 0x8604, 0x80, 1}, // MOVE.L : WD puis statut DMA
        {0x2038, 0x8604, 0x90, 0}, // SCREG puis statut DMA
        {0x21C0, 0x8604, 0x86, 2}, // MOVE.L : donnée puis contrôle, deux handlers
        {0x4278, 0x8604, 0x86, 2}, // CLR.W : lecture ET écriture, pas dédup instruction
        {0x4278, 0x8606, 0x80, 1}, // CLR.W contrôle : seule écriture facture
        {0x1038, 0x8609, 0x80, 0}, // MOVE.B abs.w,D0 : adresse DMA
        {0x11C0, 0x860B, 0x80, 0}, // MOVE.B D0,abs.w : adresse DMA
        {0x1038, 0x860E, 0x80, 1}, // densité : octet haut, Mega STE seulement
        {0x1038, 0x860F, 0x80, 1}, // octet bas accepté sans bus error sur Mega STE
        {0x11C0, 0x860E, 0x80, 1},
        {0x11C0, 0x860F, 0x80, 1},
        {0x3038, 0x860E, 0x80, 1}, // mot entier : une seule attente
        {0x31C0, 0x860E, 0x80, 1},
        {0x2038, 0x860C, 0x80, 1}, // long : adresse DMA puis mot densité
        {0x21C0, 0x860C, 0x80, 1},
        {0x4278, 0x860E, 0x80, 2}, // CLR.W : lecture et écriture densité
    };
    for (const auto& profile : profiles) {
        for (const auto& tc : cases) {
            // STF : $860E seul faute, $860F est void Ricoh ; STE : les deux
            // octets sont void. Le mot $860E est donc lisible dans ces profils.
            const bool byte = tc.opcode == 0x1038 || tc.opcode == 0x11C0;
            if (byte && tc.address == 0x860E && profile.machine == MachineType::St) continue;
            CpuRig r(profile.machine, profile.fast);
            const int baseline = r.execute(tc.opcode, byte ? 0x8609 : 0x8608, tc.mode);
            const int actual = r.execute(tc.opcode, tc.address, tc.mode);
            const bool density = tc.address >= 0x860C;
            const int waits = density && profile.machine != MachineType::MegaSte ? 0 : tc.waits;
            c.equal("wait asymétrique par accès matériel", actual - baseline,
                    waits * (profile.fast ? 2 : 4));
            c.equal("instruction n'a pas fauté", r.cpu.lastFault().valid, false);
        }
        for (uint16_t opcode : {0x1038, 0x11C0}) {
            for (uint16_t address : {0x8604, 0x8605, 0x8606, 0x8607}) {
                CpuRig r(profile.machine, profile.fast);
                CpuRig reference(profile.machine, profile.fast);
                const int baseline = reference.execute(opcode, 0x8600, 0x80); // MMIO sans handler
                const int actual = r.execute(opcode, address, 0x80);
                c.equal("octet fautif sans wait périphérique", actual, baseline);
                c.equal("octet FDC produit bus error", r.cpu.lastFault().valid, true);
                c.equal("adresse fautive exacte", r.cpu.lastFault().addr, 0xFF0000u | address);
            }
        }
        CpuRig r(profile.machine, profile.fast);
        const int64_t before = r.cpu.busClockNow();
        r.bus.write16(0xFF8606, 0x86); r.bus.write16(0xFF8604, 0x35);
        (void)r.bus.read16(0xFF8604); (void)r.bus.read16(0xFF8606);
        r.bus.write8(0xFF860E, 3); (void)r.bus.read16(0xFF860E);
        c.equal("observation hors run ne change pas horloge", r.cpu.busClockNow(), before);
    }
    for (const auto& profile : profiles) for (bool fast : {false, true}) {
        EventRig r(fast, profile.machine);
        const bool ste = profile.machine == MachineType::Ste || profile.machine == MachineType::MegaSte;
        // [D] clocks_timings.c @ f0736b24 : SCLK STE=8010613, bus PAL=8021247.
        // 500 cycles FDC -> 500,66 cycles bus, reste porté ; le mode 16 MHz ne change pas le bus.
        const int64_t step = fast ? 50 : 500;
        int64_t rem = ((fast ? 80 : 800) * int64_t(8021247) + 8010613 / 2) % 8010613;
        c.equal("préparation type IV convertie vers bus", r.sched.nextDue(),
                fast ? 80 : (ste ? 801 : 800));
        for (int i = 0; i < 5; ++i) {
            const int64_t due = r.sched.nextDue();
            r.live = due + 37; // retard de dispatch inférieur à une période
            r.sched.runTo(r.live);
            const int64_t num = step * 8021247 + rem;
            rem = num % 8010613;
            c.equal("réarmement depuis échéance, sans dérive", r.sched.nextDue(), due + (ste ? num / 8010613 : step));
        }
        // Appel direct sans firingDue : le repli doit rester l'horloge live.
        r.sched.cancel(Scheduler::FDC); r.live += 1000;
        r.fdc.onFdcEvent();
        c.equal("appel direct réarme depuis live", r.sched.nextDue(), r.live + (fast ? 50 : ste ? 501 : 500));
        r.fdc.reset(false);
        c.equal("reset annule l'échéance FDC", r.sched.nextDue(), -1);
    }
    {   // Falcon : FCCLK = U37 32 MHz / 4 = 8 000 000 Hz, pas le bus (8 021 247 Hz en PAL).
        // [B] SG C303062-001 schéma rév. L f. 7, 8, 14 et § 2.1.6 (p. PDF 30).
        // 800 cycles FDC → 802,1 cycles bus ; 500 → 501,3.
        EventRig r(false, MachineType::Falcon);
        c.equal("Falcon : préparation type IV à 8 MHz (U37)", r.sched.nextDue(), 802);
        const int64_t due = r.sched.nextDue();
        r.live = due; r.sched.runTo(r.live);
        c.equal("Falcon : période à 8 MHz (U37)", r.sched.nextDue(), due + 501);
    }
    {   // Falcon : reste de la conversion porté d'un événement enchaîné au suivant. Sur 10 tours
        // (16 000 000 cycles FCCLK d'attente de 500, après la préparation de 800), l'échéance
        // reste celle de la durée cumulée, arrondie une seule fois. Arrondi par événement :
        // 802 + 32 000 × 501, soit 17 722 cycles bus de retard.
        EventRig r(false, MachineType::Falcon);
        const int64_t bus = neost::pacing::busHzExact(), fdc = 8000000;
        bool steps = true;
        int64_t last = r.sched.nextDue();
        for (int k = 1; k <= 32000; ++k) {
            r.live = r.sched.nextDue(); r.sched.runTo(r.live);
            const int64_t due = r.sched.nextDue(), step = due - last;
            steps = steps && (step == 501 || step == 502);
            last = due;
        }
        c.equal("Falcon : pas de 500 FCCLK = 501 ou 502 cycles bus", steps, true);
        c.equal("Falcon : aucune dérive sur 10 tours", last,
                ((800 + 32000 * 500) * bus + fdc / 2) / fdc);
    }
    // READ TRACK sur une .st vierge. Un octet MFM (256 cycles FDC) dure 256 ou 257 cycles bus. Falcon (256,68 en PAL) :
    // 6 250 octets font un tour, busHzExact / 5 à un cycle près. STE et TT (256,34) : SCLK, 8 010 613 Hz.
    for (const auto& [machine, clock] : {std::pair{MachineType::Falcon, int64_t(8000000)},
                                         std::pair{MachineType::Ste, int64_t(8010613)}, std::pair{MachineType::Tt, int64_t(8010613)}}) {
        // [B] WD177X-00 p. 1-1 (250 kbit/s à 8 MHz) et p. 1-13 (READ TRACK d'index à index).
        const auto path = neost::testtmp::root() / "neost_fdc_falcon_readtrack.st";
        std::vector<uint8_t> image(737280, 0);
        image[0x0B] = 0x00; image[0x0C] = 0x02; image[0x0D] = 2;
        image[0x13] = 0xA0; image[0x14] = 0x05; image[0x18] = 9; image[0x1A] = 2;
        if (FILE* f = std::fopen(path.string().c_str(), "wb")) {
            std::fwrite(image.data(), 1, image.size(), f);
            std::fclose(f);
        }
        Bus bus{512 * 1024};
        YM2149 psg;
        Mfp mfp;
        Scheduler sched;
        Fdc fdc{bus, psg, mfp};
        int64_t live = 0;
        bus.machine = machine;
        sched.setLiveClock([&] { return live; });
        sched.setCallback(Scheduler::FDC, [&] { fdc.onFdcEvent(); });
        fdc.setScheduler(&sched);
        fdc.setHostWriteBack(false);
        psg.setPortASink([&](uint8_t) { fdc.refreshDriveSide(); });
        psg.reset(); fdc.reset(true); mfp.reset();
        c.equal("Falcon : montage .st", fdc.loadImage(path.string()), true);
        psg.write8(0xFF8800, 7); psg.write8(0xFF8802, 0xC0); psg.write8(0xFF8800, 14); psg.write8(0xFF8802, 5);              // lecteur A, face 0
        auto mode = [&](uint16_t v) { fdc.write8(0xFF8606, uint8_t(v >> 8)); fdc.write8(0xFF8607, uint8_t(v)); };
        auto data = [&](uint8_t v) { fdc.write8(0xFF8604, 0); fdc.write8(0xFF8605, v); };
        mode(0x90); data(13);
        fdc.write8(0xFF860D, 0); fdc.write8(0xFF860B, 0x20); fdc.write8(0xFF8609, 0);
        mode(0x80); data(0xE0);                                         // READ TRACK, spin-up
        std::vector<int64_t> steps;
        int64_t prev = -1;
        for (int n = 0; n < 200000; ++n) {
            const int64_t due = sched.nextDue();
            if (due < 0) break;
            live = due; sched.runTo(due);
            if (prev >= 0 && due - prev >= 250 && due - prev <= 262) steps.push_back(due - prev);
            prev = due;
            if (!(mfp.read8(0xFFFA01) & 0x20)) break;                  // INTRQ : fin de commande
        }
        bool byteOk = steps.size() >= 6250;
        int64_t turn = 0;
        for (size_t i = 0; i < steps.size(); ++i) {
            byteOk = byteOk && (steps[i] == 256 || steps[i] == 257);
            if (i < 6250) turn += steps[i];
        }
        c.equal("Falcon : un octet MFM = 256 ou 257 cycles bus", byteOk, true);
        const int64_t exactTurn = (6250LL * 256 * neost::pacing::busHzExact() + clock / 2) / clock;
        c.equal("6 250 octets à l'horloge du FDC, à un cycle près",
                std::llabs(turn - exactTurn) <= 1, true);
        if (machine == MachineType::Falcon) c.equal("Falcon : le tour mesuré est celui de cyclesPerRev",
                std::llabs(turn - neost::pacing::busHzExact() / 5) <= 1, true);
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
    std::fprintf(stderr, "[fdc-timing] %d checks, %d FAIL\n", c.count, c.failures);
    return c.failures;
}

#ifdef NEOST_FDC_TIMING_TEST_MAIN
int main() { return testFdcTiming() ? 1 : 0; }
#endif
