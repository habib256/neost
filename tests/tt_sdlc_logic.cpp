// [B] Zilog UM010902-0609 pp.114-130 : émetteur/récepteur SDLC,
// CRC-CCITT, bourrage, adresse, fin/abort, FIFO de statuts et horloge DPLL.
#include "io/Scc.hpp"

#include <array>
#include <cstdio>
#include <vector>

namespace {
constexpr uint32_t kControl = 0xFF8C81, kData = 0xFF8C83;

struct SdlcRig {
    Scheduler sched;
    Scc scc;
    std::vector<uint8_t> wire;

    SdlcRig() {
        scc.setTtClock([] { return 0; });
        scc.setScheduler(&sched);
        sched.setCallback(Scheduler::SCC_TX_A, [&] { scc.onSerialEvent(0, true); });
        sched.setCallback(Scheduler::SCC_RX_A, [&] { scc.onSerialEvent(0, false); });
        scc.setSdlcSink([&](const std::vector<uint8_t>& bits) { wire = bits; });
        wr(15, 4);    // FIFO de statut du 85C30
        wr(4, 0x20);  // SDLC
        wr(6, '1'); wr(7, 0x7e);
        wr(3, 0xd1);  // huit bits, RX, Hunt
        wr(5, 0x69);  // huit bits, TX, CRC
        wr(10, 0x80); // CRC présélectionné à un
        wr(11, 0x78); // TX et RX depuis le DPLL
        wr(14, 0xc0); // FM, facteur 16
        wr(14, 0xa0); // source /RTxC
        wr(14, 0x20); // recherche DPLL
    }

    void wr(uint8_t reg, uint8_t value) { cmd(reg); cmd(value); }
    void cmd(uint8_t value) { scc.write8(kControl, value); }
    uint8_t rr(uint8_t reg) { cmd(reg); return scc.read8(kControl); }
    uint8_t pop() { return scc.read8(kData); }
    void tx(uint8_t value) { scc.write8(kData, value); }
    bool event(Scheduler::Source src) {
        const int64_t delta = sched.cyclesUntil(src);
        if (delta < 0) return false;
        sched.runTo(sched.liveNow() + delta);
        return true;
    }

    void send(const std::vector<uint8_t>& bytes) {
        cmd(0x80); cmd(0xc0); // reset CRC et EOM du TX
        for (size_t i = 0; i < bytes.size(); ++i) {
            if (i >= 2) event(Scheduler::SCC_TX_A);
            tx(bytes[i]);
        }
        while (event(Scheduler::SCC_TX_A)) {}
    }

    std::vector<uint8_t> drain() {
        std::vector<uint8_t> bytes;
        while (event(Scheduler::SCC_RX_A))
            if (rr(0) & 1) bytes.push_back(pop());
        return bytes;
    }
};
}

bool testTtSdlc() {
    unsigned failures = 0;
    auto check = [&](bool ok, const char* name) {
        if (!ok) { ++failures; std::fprintf(stderr, "TT SDLC FAIL: %s\n", name); }
    };
    SdlcRig tx, rx;
    check((rx.rr(0) & 0x10) != 0 && (rx.rr(15) & 4), "receiver starts in Hunt with status FIFO");
    const std::vector<uint8_t> checkString = {'1','2','3','4','5','6','7','8','9'};
    tx.send(checkString);
    check(!tx.wire.empty() && (tx.rr(0) & 0x40) != 0, "DPLL TX sends an SDLC frame and raises EOM");
    check(rx.scc.receiveSdlcFrame(tx.wire), "receiver accepts an HDLC wire frame");
    check((rx.rr(0) & 0x10) == 0, "opening flag clears Hunt");
    auto expected = checkString;
    expected.push_back(0x6e); expected.push_back(0x10); // CRC-16/X-25 $906e, SCC perd les deux derniers bits
    check(rx.drain() == expected, "eight-bit RX and independent CRC check vector");
    check(rx.rr(7) == 0x40 && rx.rr(6) == expected.size() &&
          (rx.rr(1) & 0xe0) == 0x80 && rx.rr(7) == 0, "status FIFO count, EOF and dequeue");

    // Bits de données modifiés sur le fil et FCS intact : erreur à la fin.
    auto corrupt = tx.wire;
    if (corrupt.size() > 17) corrupt[16] ^= 1;
    rx.wr(1, 0x18); rx.wr(9, 8); // Special Condition, MIE
    check(rx.scc.receiveSdlcFrame(corrupt), "damaged frame is delivered with status");
    rx.drain();
    check(rx.scc.irqActive() && rx.rr(7) == 0x40 && (rx.rr(1) & 0xc0) == 0xc0,
          "bad FCS generates EOF special IRQ and CRC error");
    rx.cmd(0x30); // Error Reset libère le caractère spécial
    check(!rx.scc.irqActive(), "Reset Error releases the special condition");

    rx.wr(1, 0); rx.wr(3, 0xd5); // Address Search, WR6 = '1'
    tx.send({0x42, 0xff});
    check(rx.scc.receiveSdlcFrame(tx.wire) && rx.drain().empty() && rx.rr(7) == 0,
          "address search drops nonmatching station");
    tx.send({0xff, 0x7e, 0xff});
    check(tx.wire.size() > (3 + 2 + 2) * 8, "bit stuffing escapes all-ones and payload flag");
    check(rx.scc.receiveSdlcFrame(tx.wire), "broadcast bypasses address filter");
    const auto broadcast = rx.drain();
    check(broadcast.size() == 5 && broadcast[0] == 0xff && broadcast[1] == 0x7e && broadcast[2] == 0xff,
          "receiver removes stuffed bits");

    tx.wr(10, 0x84); // aborte sur underrun, même si CRC activé
    tx.send({0x31, 0x11});
    check(rx.scc.receiveSdlcFrame(tx.wire) && (rx.rr(0) & 0x90) == 0x90 && rx.drain().empty(),
          "seven ones latch Abort and return RX to Hunt");

    rx.wr(3, 0xd1); tx.wr(10, 0x80); tx.send(checkString);
    check(rx.scc.receiveSdlcFrame(tx.wire), "queue frame before saving");
    std::vector<uint8_t> state;
    auto save = StateArchive::saver(state);
    rx.scc.serialize(save);
    rx.sched.serialize(save);
    SdlcRig restored;
    auto load = StateArchive::loader(state.data(), state.size());
    restored.scc.serialize(load);
    restored.sched.serialize(load);
    check(load.ok() && restored.drain() == expected, "restore a received frame in progress");

    SdlcRig loop;
    loop.wr(14, 0x10); // boucle locale sans changer la configuration du DPLL
    loop.send(checkString);
    check(loop.drain() == expected, "internal loopback uses the SDLC wire framing");
    loop.wr(14, 0x60); // DPLL désactivée
    loop.tx(0x42);
    check(!loop.event(Scheduler::SCC_TX_A), "disabled DPLL stops the selected TX clock");
    return failures == 0;
}

#ifdef TT_SDLC_STANDALONE
int main() { return testTtSdlc() ? 0 : 1; }
#endif
