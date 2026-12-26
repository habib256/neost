// Le câblage BRG doit survivre à un changement de profil sans recréer Machine.
// [B] Zilog UM0109 (UM010902-0609) p. 72-73 (Zilog_SCC_ESCC_UM.pdf, sha256 2a13683e) :
//     le compteur du BRG repasse à zéro toutes les TC+2 horloges.
// [interne] Le reste vérifie le câblage des rappels série après reset et reconfiguration.
#include "core/Machine.hpp"
#include <cstdio>
#include <memory>
#include <vector>

int testMachineScc() {
    int failures = 0, checks = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[machine-scc] FAIL: %s\n", label); }
    };
    auto m = std::make_unique<Machine>(512u * 1024u, CpuCore::Moira, MachineType::St);
    auto wr = [&](uint8_t reg, uint8_t value) {
        m->bus.write8(0xFF8C81, reg); m->bus.write8(0xFF8C81, value);
    };
    auto arm = [&] {
        wr(9, 9); wr(15, 2); wr(1, 1); wr(4, 4);
        wr(12, 0); wr(13, 0); wr(14, 3);
    };
    for (int pass = 0; pass < 2; ++pass) {
        m->reconfigure(512u * 1024u, CpuCore::Moira, MachineType::MegaSte);
        m->reset();
        check(m->bus.scc == &m->scc, "SCC mapped after switching to Mega STE");
        arm();
        const int64_t due = m->sched.liveNow() + 4; // TC=0 : premier ZC après TC+2 clocks PCLK, plus deux au départ
        check(m->sched.rawCyclesUntil(Scheduler::SCC_BRG_A) > 0, "BRG scheduled after model switch");
        m->sched.runTo(due - 1);
        check(!m->scc.irqActive(), "Zero Count waits for counter expiry");
        m->sched.runTo(due);
        check(m->scc.irqActive(), "BRG callback raises IRQ after model switch");
        // Réarmer chaque canal et observer les quatre callbacks série, après
        // reset/reconfigure : les échéances seules ne prouvent pas le câblage.
        m->reset();
        int sent[2] = {};
        m->scc.setSerialSink([&](int channel, uint8_t) { ++sent[channel]; });
        const int64_t serialStart = m->sched.liveNow();
        for (int channel = 0; channel < 2; ++channel) {
            auto serialWr = [&](uint8_t reg, uint8_t value) {
                const uint32_t address = 0xFF8C81 + 4 * channel;
                m->bus.write8(address, reg); m->bus.write8(address, value);
            };
            serialWr(4, 4); serialWr(3, 0xc1); serialWr(5, 0x68);
            serialWr(11, 0x50); serialWr(12, 0); serialWr(13, 0); serialWr(14, 3);
            m->bus.write8(0xFF8C83 + 4 * channel, uint8_t(0x41 + channel));
            m->scc.receiveByte(channel, uint8_t(0x51 + channel));
        }
        m->sched.runTo(serialStart + 39);
        check(sent[0] == 0 && sent[1] == 0, "serial callbacks wait character time");
        m->sched.runTo(serialStart + 40);
        check(sent[0] == 1 && sent[1] == 1, "both TX callbacks survive model switch");
        check(m->bus.read8(0xFF8C83) == 0x51 && m->bus.read8(0xFF8C87) == 0x52,
              "both RX callbacks survive model switch");
        // Laisser quatre transferts en vol avant de quitter le profil SCC.
        for (int channel = 0; channel < 2; ++channel) {
            m->bus.write8(0xFF8C83 + 4 * channel, 0x71);
            m->scc.receiveByte(channel, 0x72);
        }
        m->scc.setSerialSink({});
        m->reconfigure(512u * 1024u, CpuCore::Moira, MachineType::St);
        m->reset();
        check(m->bus.scc == nullptr, "SCC unmapped on ST");
        check(m->sched.rawCyclesUntil(Scheduler::SCC_BRG_A) < 0, "reset cancels previous BRG");
        for (auto source : {Scheduler::SCC_TX_A, Scheduler::SCC_TX_B, Scheduler::SCC_RX_A, Scheduler::SCC_RX_B})
            check(m->sched.rawCyclesUntil(source) < 0, "reset cancels previous serial event");
        check(!m->scc.irqActive(), "reset clears previous SCC IRQ");
    }

    m->reconfigure(2u * 1024u * 1024u, CpuCore::Moira, MachineType::Tt);
    m->reset();
    auto writeDmaWord = [&](uint32_t reg, uint32_t value) {
        for (unsigned byte = 0; byte < 4; ++byte)
            m->bus.write8(reg + byte * 2, uint8_t(value >> (24 - byte * 8)));
    };
    auto dmaStart = [&](uint32_t addr, uint32_t count, bool tx) {
        m->bus.write8(0xFF8C15, tx ? 1 : 0);
        writeDmaWord(0xFF8C01, addr);
        writeDmaWord(0xFF8C09, count);
        m->bus.write8(0xFF8C15, tx ? 3 : 2);
    };
    auto advance = [&](int cycles) {
        // Scheduler::runTo sert chaque source une fois par appel.
        for (int elapsed = 0; elapsed < cycles; elapsed += 20)
            m->sched.runTo(m->sched.liveNow() + 20);
    };
    constexpr uint32_t base = 0x1000;
    m->bus.write8(0xFFFA89, 4); // MFP TT IERB, GPIP2
    m->bus.write8(0xFFFA95, 4); // MFP TT IMRB
    wr(4, 4); wr(3, 0xC1); wr(5, 0x68);
    wr(11, 0x50); wr(12, 0); wr(13, 0); wr(14, 3);
    wr(1, 0xE0);
    dmaStart(base, 5, false);
    for (uint8_t b : {0x11, 0x22, 0x33}) m->scc.receiveByte(0, b);
    advance(140);
    check(m->bus.read8(0xFF8C0F) == 2 && m->bus.read8(0xFF8C07) == 3 &&
          m->bus.ram[base] == 0, "TT SCC DMA accumulates partial long words");
    std::vector<uint8_t> state;
    { auto ar = StateArchive::saver(state); m->bus.serialize(ar); }
    writeDmaWord(0xFF8C01, base + 64);
    { auto ar = StateArchive::loader(state.data(), state.size()); m->bus.serialize(ar);
      check(ar.ok(), "TT SCC DMA restores an in-progress transfer"); }
    m->scc.receiveByte(0, 0x44);
    m->scc.receiveByte(0, 0x55);
    advance(100);
    check(m->bus.ram[base] == 0x11 && m->bus.ram[base + 3] == 0x44 &&
          m->bus.ram[base + 4] == 0 && m->bus.read8(0xFF8C10) == 0x55 &&
          m->bus.read8(0xFF8C0F) == 0 && m->bus.read8(0xFF8C07) == 5,
          "TT SCC DMA commits a long word and preserves trailing residue");
    check(!(m->bus.read8(0xFFFA81) & 4) && (m->bus.read8(0xFFFA8D) & 4),
          "TT SCC DMA completion asserts GPIP2 and requests its interrupt");
    check(m->bus.read8(0xFF8C15) == 0x40 && (m->bus.read8(0xFFFA81) & 4) &&
          m->bus.read8(0xFF8C15) == 0, "TT SCC DMA status read clears the request");

    std::vector<uint8_t> sent;
    m->scc.setSerialSink([&](int channel, uint8_t value) { if (channel == 0) sent.push_back(value); });
    wr(1, 0xC0);
    dmaStart(base, 4, true);
    check(m->bus.read8(0xFF8C0F) == 2 && sent.empty(),
          "TT SCC transmit DMA obeys the SCC buffer ready signal");
    advance(200);
    check(sent == std::vector<uint8_t>({0x11, 0x22, 0x33, 0x44}) &&
          m->bus.read8(0xFF8C15) == 0x41, "TT SCC DMA transmits in RAM byte order");
    m->scc.setSerialSink({});

    wr(1, 0);
    m->bus.write8(0xFF8C85, 1);
    m->bus.write8(0xFF8C85, 0xC0);
    dmaStart(base, 1, true);
    check(m->bus.read8(0xFF8C0F) == 1 && m->bus.read8(0xFF8C15) == 3,
          "TT SCC channel B request is not wired to the DMA controller");
    m->bus.write8(0xFF8C15, 1);
    wr(1, 0xC0);
    dmaStart(0x90000000u, 1, true);
    check(m->bus.read8(0xFF8C0F) == 1 && m->bus.read8(0xFF8C15) == 0x81,
          "TT SCC DMA aborts with a status flag on an unmapped address");

    std::printf("[machine-scc] %d checks, %d FAIL\n", checks, failures);
    return failures;
}

#ifdef NEOST_MACHINE_SCC_TEST_MAIN
int main() { return testMachineScc() ? 1 : 0; }
#endif
