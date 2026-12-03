// TxIP naît quand le tampon d'émission SE VIDE, interruption d'émission validée.
// [B] UM0109 p. 49-50 (NMOS/CMOS ; Zilog_SCC_ESCC_UM.pdf, sha256 2a13683e) : « While transmit
//     interrupts are enabled, the NMOS/CMOS version sets the TxIP bit whenever the transmit
//     buffer becomes empty » ; remis à zéro par une écriture de donnée ou Reset Tx Int.
#include "io/Scc.hpp"
#include <cstdio>
#include <vector>

int testSccTxIpEdge() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[scc-tx-ip-edge] FAIL %s\n", name); }
    };
    struct Rig {
        Scheduler sched; Scc scc; int c;
        explicit Rig(int channel) : c(channel) {
            scc.setScheduler(&sched);
            sched.setCallback(c ? Scheduler::SCC_TX_B : Scheduler::SCC_TX_A, [this] { scc.onSerialEvent(c, true); });
            wr(4, 4); wr(5, 0x68); wr(11, 0x50); wr(12, 0); wr(13, 0); wr(14, 3); wr(9, 8);
        }
        void wr(int r, int v) { scc.write8(0x81 + 4 * c, uint8_t(r)); scc.write8(0x81 + 4 * c, uint8_t(v)); }
        bool ip() { scc.write8(0x81, 3); return scc.read8(0x81) & (c ? 0x02 : 0x10); }
        void tx(uint8_t b) { scc.write8(0x83 + 4 * c, b); }
        void settle() { sched.runTo(sched.now() + 1000); }
    };
    for (int c : {0, 1}) {
        Rig r(c);
        r.tx(0x41); r.settle();                        // émission scrutée, TxIE à 0
        r.wr(1, 2);
        check(!r.ip() && !r.scc.irqActive(), "enabling TxIE on a long empty buffer raises nothing");
        r.tx(0x42);
        check(r.ip() && r.scc.irqActive(), "direct TDR to TSR transfer sets TxIP");
        r.tx(0x43);
        check(!r.ip(), "data write clears TxIP while the buffer is full");
        r.settle();
        check(r.ip(), "emptied buffer sets TxIP");
        r.wr(1, 2);
        check(r.ip(), "rewriting WR1 with TxIE keeps TxIP");
        r.wr(1, 0);
        check(!r.ip() && !r.scc.irqActive(), "TxIE off clears TxIP");
        r.wr(1, 2);
        check(!r.ip(), "TxIE off then on does not bring TxIP back");
        r.tx(0x44); r.settle(); r.scc.write8(0x81 + 4 * c, 0x28);   // Reset Tx IP
        check(!r.ip(), "Reset Tx Int clears TxIP");
        r.settle(); check(!r.ip(), "Reset Tx Int holds until the next character");
        // TxIE validé entre l'écriture et le vidage : le front, lui, est vu.
        Rig late(c); late.tx(0x51); late.tx(0x52); late.wr(1, 2);
        check(!late.ip(), "full buffer: no TxIP yet");
        late.settle(); check(late.ip(), "buffer emptying after TxIE sets TxIP");
        // Le bit survit à l'archive.
        std::vector<uint8_t> state;
        auto save = StateArchive::saver(state); late.scc.serialize(save);
        Rig restored(c);
        auto load = StateArchive::loader(state.data(), state.size()); restored.scc.serialize(load);
        check(load.ok() && restored.ip(), "snapshot keeps TxIP");
    }
    std::fprintf(stderr, "[scc-tx-ip-edge] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
