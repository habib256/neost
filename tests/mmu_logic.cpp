// Régressions MMU : cpu/memory.c memory_map_Standard_RAM/VoidMem_* et
// stMemory.c STMemory_Reset, oracle Hatari f0736b24. Aucune ROM externe requise.
#include "core/Machine.hpp"
#include "core/CartDevice.hpp"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>

int testMmuMapping() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[mmu] FAIL: %s\n", label); }
    };

    // Le trou n'est PAS une absence de banque 1 : les deux côtés répondent.
    // Les différentes tailles exercent aussi le cache (préfixe 128K ou nul).
    struct RamCase { std::size_t kb; uint8_t normal; };
    for (MachineType profile : {MachineType::St, MachineType::MegaSt}) {
        for (RamCase ramCase : {RamCase{256, 0}, {640, 4}, {1024, 5}, {4096, 10}}) {
            Bus bus(ramCase.kb * 1024);
            MmuGlue glue;
            bus.glue = &glue;
            bus.machine = profile;
            bus.bootOverlay = false;
            std::fill(bus.ram.begin(), bus.ram.end(), 0x39);
            bus.cpuDb = 0xA65C;
            bus.write8(0xFF8001, ramCase.normal);
            check(bus.read16(0x10000) == 0x3939, "normal mapping warms identity cache");
            bus.write8(0xFF8001, 0x02); // MMU 128K + 2048K
            check(bus.read8(0xFF8001) == 0x02, "MMU config readback");
            check(bus.read8(0x3FFFF) == 0x39, "RAM immediately before hole");
            check(bus.read8(0x80000) == 0x39, "RAM immediately after hole");
            const auto before = bus.ram;
            for (uint32_t addr : {0x40000u, 0x40002u, 0x60000u, 0x7FFFCu}) {
                check(bus.read8(addr) == 0x5C && bus.read8(addr + 1) == 0x5C,
                      "void byte reads low data latch on both lanes");
                check(bus.read16(addr) == 0xA65C, "void word reads full data latch");
                check(bus.read32(addr) == 0xA65CA65Cu, "void long repeats data latch");
                check(!bus.busFaultN(addr, 4, false) && !bus.busFaultN(addr, 4, true),
                      "MMU hole is void, without bus error");
                check(bus.hostRamPtr(addr, 4) == nullptr, "void has no host RAM pointer");
                check(bus.dmaRead8(addr) == 0x5C, "DMA sees void data latch");
                bus.write8(addr, 0x11);
                bus.write16(addr, 0x2233);
                bus.write32(addr, 0x44556677);
                bus.dmaWrite8(addr, 0x88);
            }
            check(bus.read8(0x7FFFF) == 0x5C, "last byte in hole stays void");
            check(bus.ram == before, "CPU and DMA writes into hole leave RAM untouched");
            bus.write8(0xFF8001, 0x01); // 128K + 512K : aucun trou spécial
            check(bus.read16(0x40000) == 0x3939 && bus.read16(0x7FFFE) == 0x3939,
                  "same addresses map RAM with another MMU configuration");
            glue.memConfig_ = 0x02; // changement direct : reset / restauration d'état
            check(bus.read16(0x40000) == 0xA65C, "direct config change invalidates cache");
        }
    }

    // Sans changer RAM/config, ST utilise les bits de banque 1, STE les ignore.
    // Un cache validé seulement sur RAM/config masquerait ce changement de modèle.
    {
        Bus bus(1024 * 1024);
        MmuGlue glue;
        bus.glue = &glue;
        glue.memConfig_ = 4; // 512K + 128K ST, 512K + 512K STE
        std::fill(bus.ram.begin(), bus.ram.end(), 0x39);
        bus.cpuDb = 0xA65C;
        for (MachineType profile : {MachineType::Ste, MachineType::St,
                                    MachineType::MegaSte, MachineType::MegaSt}) {
            bus.machine = profile;
            check(bus.read16(0xC0000) == (machineIsSte(profile) ? 0x3939 : 0xA65C),
                  "bank 1 rule and cache follow machine profile");
        }
    }

    // « 11 » (RS3 et RS2 à 1) vaut 2 Mo sur le GSTMCU, STE et Mega STE ([B] ST-4081 feuille 18). Avec 4 Mo posés, la
    // banque 1 répond donc en $200000 ; une banque 1 de 512 Ko annoncée à 2 Mo s'y répète tous les 512 Ko (feuille 25).
    for (MachineType profile : {MachineType::Ste, MachineType::MegaSte}) {
        Bus bus(2560 * 1024, profile);
        MmuGlue glue;
        bus.glue = &glue;
        glue.memConfig_ = 0x0F;
        bus.ram[0x200010] = 0x77;
        check(bus.read8(0x200010) == 0x77, "MMU config 11 selects 2 MB banks");
        check(bus.read8(0x280010) == 0x77, "512K chips repeat inside a 2 MB bank");
    }

    // Le constructeur/reconfigure ont un défaut préprogrammé assumé. Le reset
    // chaud le préserve ; le reset froid doit imposer zéro AVANT le reset CPU.
    for (MachineType profile : {MachineType::St, MachineType::MegaSt,
                                MachineType::Ste, MachineType::MegaSte}) {
        auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, profile);
        m->bus.rom = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x4E, 0x71, 0x4E, 0x71};
        m->bus.romBase = 0xE00000;
        m->bus.write8(0xFF8001, 0x05);
        m->bus.ram[0x40000] = 0x39;
        check(m->bus.read8(0x40000) == 0x39, "RAM accessible before reset");
        m->reset();
        check(m->bus.read8(0xFF8001) == 0x05, "warm reset preserves MMU configuration");
        check(m->bus.ram[0x40000] == 0x39, "warm reset preserves RAM");
        m->hardReset();
        check(m->bus.read8(0xFF8001) == 0, "cold reset clears MMU configuration");
        check(m->bus.ram[0x40000] == 0, "cold reset clears physical RAM");
        m->bus.cpuDb = 0xA65C;
        check(m->bus.read16(0x40000) == 0xA65C, "cold reset replaces cached identity by void");
        check(std::equal(m->bus.rom.begin(), m->bus.rom.begin() + 8, m->bus.ram.begin()),
              "cold reset reseeds reset vectors after RAM clear");
        m->bus.write8(0xFF8001, 0x05);
        m->reset();
        check(m->bus.read8(0xFF8001) == 0x05, "warm reset still preserves reprogrammed configuration");
    }
    // [B] Atari ST Hardware Specification, 7 janvier 1986 § 8 p. 25,
    // manuel 520/1040ST C026118-002 rév. B p. PDF 13 et STE rév. A p. 7.
    // Les deux plans mémoire font commencer la RAM ordinaire à $800.
    for (MachineType profile : {MachineType::St, MachineType::Ste}) {
        auto m = std::make_unique<Machine>(1024 * 1024, CpuCore::Moira, profile);
        auto& bus = m->bus;
        bus.romBase = profile == MachineType::St ? 0xFC0000 : 0xE00000;
        bus.rom = {0, 1, 0, 0, 0, uint8_t(bus.romBase >> 16), 0x12, 0x34};
        bus.write8(0xFF8001, 0x05);
        std::fill_n(bus.ram.begin(), 10, 0xA5);
        m->cpu.setSr(0x2700);
        for (unsigned i = 0; i < 8; ++i) {
            check(!bus.busFaultN(i, 1, false) && bus.read8(i) == bus.rom[i],
                  "supervisor reset vector bytes in ROM");
            check(bus.busFaultN(i, 1, true), "supervisor write to reset vectors faults");
        }
        check(bus.read32(6) == 0x1234A5A5, "long read straddles last ROM word and first RAM word");
        check(!bus.busFaultN(8, 2, true) && !bus.busFaultN(0x7FE, 2, true),
              "supervisor RAM writable at both ends");
        check(!bus.busFaultN(0xFF8001, 1, false), "supervisor can read memory configuration");
        check(bus.busFaultN(bus.romBase, 2, true), "supervisor cannot write TOS");
        m->cpu.setSr(0);
        for (bool write : {false, true}) {
            for (unsigned addr : {0u, 7u, 8u, 0x7ffu, 0xff8001u, 0xff8800u})
                check(bus.busFaultN(addr, 1, write), "user access to protected memory faults");
            check(!bus.busFaultN(0x800, 2, write), "user RAM starts at $800");
        }
        check(!bus.busFaultN(bus.romBase, 2, false), "user can read TOS at its normal address");
        check(bus.busFaultN(bus.romBase, 2, true), "user cannot write TOS");
    }

    // Vecteurs reset $0-$7 : toute lecture CPU sert la ROM, même quand un alias MMU
    // (banque sur-déclarée) a réécrit la copie RAM. La vidéo et le son DMA, cycles
    // RAM, voient cette copie. [D] gstmcu.v:189-195 @ 4a6db7cc (rvec → /ROM2).
    for (uint8_t conf : {uint8_t(0x04), uint8_t(0x0A)}) {   // 512K identité, puis 2M+2M sur 512K
        Bus bus(512 * 1024);
        MmuGlue glue;
        bus.glue = &glue;
        bus.machine = MachineType::St;
        bus.rom = {0x00, 0x00, 0x08, 0x00, 0x00, 0xFC, 0x00, 0x30, 0x4E, 0x71};
        bus.romBase = 0xFC0000;
        bus.seedResetVectors();
        bus.write8(0xFF8001, conf);
        uint32_t alias = 0;
        for (uint32_t a = 8; a < 0x400000 && !alias; a += 2)
            if (bus.hostRamPtr(a, 1) == &bus.ram[0]) alias = a;
        if (conf == 0x0A) check(alias != 0, "over-declared bank aliases physical $0");
        if (alias) bus.write16(alias, 0xDEAD);
        else       bus.ram[0] = 0xDE, bus.ram[1] = 0xAD;     // config identité : copie touchée en direct
        check(bus.ram[0] == 0xDE, "RAM copy of reset vectors is rewritten");
        check(bus.read8(0) == 0x00 && bus.read8(5) == 0xFC, "CPU byte read of $0-$7 serves ROM");
        check(bus.read16(0) == 0x0000 && bus.read16(4) == 0x00FC, "CPU word read of $0-$7 serves ROM");
        check(bus.read32(4) == 0x00FC0030u, "CPU long read of $4 serves ROM PC");
        check(bus.peek8(0) == 0x00, "debugger peek of $0 follows CPU decode");
        check(bus.ramCycleRead16(0) == 0xDEAD, "video/sound RAM cycle sees the RAM copy");
        check(bus.ramCycleRead8(0x400001) == 0xAD, "RAM cycle wraps on 22 bits, never ROM");
        // DMA disque/ACSI : cycle RAM aussi ([D] gstmcu.v:226 @ 4a6db7cc, iram |= ~ixdmab).
        check(bus.dmaRead8(0) == 0xDE && bus.dmaRead8(1) == 0xAD, "DMA read of $0-$7 sees the RAM copy");
        bus.dmaWrite8(2, 0x5A);
        check(bus.ram[2] == 0x5A, "DMA write of $0-$7 lands in the RAM copy");
        check(bus.read8(2) == 0x08, "CPU still reads ROM after a DMA write to $0-$7");
    }
    // Le DMA ne lit jamais la ROM ni la cartouche, même hors de l'espace RAM.
    {
        Bus bus(512 * 1024);
        MmuGlue glue;
        bus.glue = &glue;
        bus.machine = MachineType::Ste;
        bus.rom.assign(256 * 1024, 0x77);
        bus.romBase = 0xE00000;
        bus.write8(0xFF8001, 0x04);
        check(bus.read8(0xE00010) == 0x77, "CPU reads ROM");
        check(bus.dmaRead8(0xE00010) == 0x00, "DMA beyond 22-bit RAM space never reads ROM");
        bus.dmaWrite8(0xE00010, 0x11);
        check(bus.read8(0xE00010) == 0x77, "DMA write beyond RAM space is lost");
    }

    // Busdisplay : le mot disponible à LOAD ne doit pas devenir celui de fin de ligne.
    {
        Bus bus(1024 * 1024); MmuGlue glue; bus.glue = &glue;
        bus.machine = MachineType::St; bus.write8(0xFF8001, 5);
        bus.latchCpuDb(0x1234, 100); bus.latchCpuDb(0xABCD, 104);
        check(bus.videoRead16At(0x2F0000, 100) == 0x1234, "video keeps old bus word");
        check(bus.videoRead16At(0x2F0000, 103) == 0x1234, "video between bus transitions");
        check(bus.videoRead16At(0x2F0000, 104) == 0xABCD, "video sees new bus word");
        bus.ram[0x1000]=0x56; bus.ram[0x1001]=0x78;
        check(bus.videoRead16At(0x1000, 100) == 0x5678, "installed RAM drives video bus");
        for (uint32_t i=0; i<2048; ++i) bus.latchCpuDb(uint16_t(i), 108+4*i);
        check(bus.videoRead16At(0x2F0000, 108+4*1500) == 1500, "video ring wrap preserves time");
        std::vector<uint8_t> state; auto save=StateArchive::saver(state); bus.serialize(save);
        bus.latchCpuDb(0, 0);
        auto load=StateArchive::loader(state.data(),state.size()); bus.serialize(load);
        check(load.ok() && bus.videoRead16At(0x2F0000,108+4*1500)==1500,
              "video bus history survives save-state");
        bus.latchCpuDb(0x4321, 0);
        check(bus.videoRead16At(0x2F0000,0)==0x4321 && bus.videoBusCount==1,
              "CPU clock reset discards stale history");
    }

    // Cartouche STE relogée par le bit « gamecart » ($FF9000) : un seul décodage
    // du port pour le CPU (busFault), les lectures de l'hôte (read8 hors CPU, peek8,
    // peekMapped8) et les périphériques du port, dans les deux états du bit.
    // [B] ST4081S page 2 (IROM3/IROM4 gardés par GCB / GAMECART), cf. Bus::cartPortSelect.
    {
        struct PortSpy : CartDevice {
            std::vector<uint32_t> rom3, rom4;
            bool rom3Read(uint32_t a, bool, uint8_t&) override { rom3.push_back(a); return false; }
            bool rom4Read(uint32_t a, bool, uint8_t&) override { rom4.push_back(a); return false; }
        };
        Bus bus(512u * 1024u, MachineType::Ste);
        bus.cart.resize(0x20000);
        for (std::size_t i = 0; i < bus.cart.size(); ++i) bus.cart[i] = uint8_t(i * 7 + (i >> 16));
        PortSpy spy;
        bus.addCartDevice(&spy);
        auto peeked = [&](uint32_t a) -> int { uint8_t v; return bus.peekMapped8(a, v) ? v : -1; };

        // Bit à 0 : port en $FA0000-$FBFFFF, rien en $D80000.
        check(bus.read8(0xFA0010) == bus.cart[0x10] && bus.peek8(0xFA0010) == bus.cart[0x10]
              && peeked(0xFA0010) == bus.cart[0x10], "gamecart off: cartridge at $FA0000");
        check(bus.read8(0xFB0010) == bus.cart[0x10010], "gamecart off: /ROM3 at $FB0000");
        check(!bus.busFaultN(0xFA0000, 2, false) && bus.busFaultN(0xFA0000, 2, true)
              && bus.busFaultN(0xD80000, 2, false), "gamecart off: $FA0000 readable, $D80000 faults");
        check(bus.read8(0xD80010) == 0xFF && bus.peek8(0xD80010) == 0xFF && peeked(0xD80010) < 0,
              "gamecart off: nothing at $D80000");
        check(spy.rom4 == std::vector<uint32_t>{0xFA0010u} && spy.rom3 == std::vector<uint32_t>{0xFB0010u},
              "gamecart off: port devices see the $FA/$FB cycles only");

        // Bit à 1 : port en $D80000-$DFFFFF, $FA0000-$FBFFFF faute et ne rend rien.
        spy.rom3.clear(); spy.rom4.clear();
        bus.gameCart = true;
        check(bus.busFaultN(0xFA0000, 2, false) && bus.busFaultN(0xFB0000, 1, false)
              && bus.busFaultN(0xFA0000, 2, true), "gamecart on: $FA0000-$FBFFFF faults (read and write)");
        check(bus.read8(0xFA0010) == 0xFF && bus.read16(0xFB0010) == 0xFFFF
              && bus.peek8(0xFA0010) == 0xFF && peeked(0xFA0010) < 0,
              "gamecart on: host reads at $FA0000 return no cartridge byte");
        check(spy.rom3.empty() && spy.rom4.empty(), "gamecart on: no port cycle at $FA0000 (no side effect)");
        check(!bus.busFaultN(0xD80000, 2, false) && !bus.busFaultN(0xDFFFFE, 2, false)
              && bus.busFaultN(0xD80000, 2, true),
              "gamecart on: $D80000-$DFFFFF readable, writes fault");
        check(bus.read8(0xD80010) == bus.cart[0x10] && bus.read8(0xDB0010) == bus.cart[0x10]
              && bus.read8(0xDC0010) == bus.cart[0x10010] && bus.read8(0xDFFFFF) == bus.cart[0x1FFFF],
              "gamecart on: /ROM4 at $D80000, /ROM3 at $DC0000, 64 KB repeated");
        check(bus.peek8(0xDC0010) == bus.cart[0x10010] && peeked(0xD90010) == bus.cart[0x10],
              "gamecart on: peek8 / peekMapped8 follow the relocated window");
        check(spy.rom4.size() == 2 && spy.rom4[0] == 0xFA0010u && spy.rom4[1] == 0xFA0010u
              && spy.rom3.size() == 2 && spy.rom3[0] == 0xFB0010u && spy.rom3[1] == 0xFBFFFFu,
              "gamecart on: port devices see /ROM4 and /ROM3 with A1-A15 only");

        // Le bit n'a aucun effet sur un ST.
        Bus st(512u * 1024u, MachineType::St);
        st.cart = bus.cart;
        st.gameCart = true;
        check(st.read8(0xFA0010) == st.cart[0x10] && !st.busFaultN(0xFA0000, 2, false)
              && st.busFaultN(0xD80000, 2, false), "gamecart bit ignored on ST");
        bus.removeCartDevice(&spy);
    }

    std::printf("[mmu] %d checks, %d FAIL\n", checks, failures);
    return failures;
}

#ifdef NEOST_MMU_TEST_MAIN
int main() { return testMmuMapping() ? 1 : 0; }
#endif
