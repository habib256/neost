// UM0109 p.41–42 : la chaîne des IUS qualifie aussi les acquittements.
#include "io/Scc.hpp"
#include <cstdio>
#include <vector>

namespace {
struct PriorityRig {
    Scc scc;
    void command(int channel, uint8_t value) { scc.write8(0x81 + 4*channel, value); }
    // [B] AMD Am85C30 (07513D, 1992), WR9 D5, p. 6-19 : D5=1 fait ignorer INTACK. Levé le temps du cycle matériel.
    uint8_t wr9 = 0;
    int hardwareAck() {
        const uint8_t old = wr9;
        write(0, 9, uint8_t(old & ~0x20));
        const int vector = scc.processIack();
        write(0, 9, old);
        return vector;
    }
    void write(int channel, int reg, uint8_t value) {
        if (reg == 9) wr9 = value;
        command(channel, uint8_t(reg)); command(channel, value);
    }
    uint8_t read(int channel, int reg) {
        command(channel, uint8_t(reg));
        return scc.read8(0x81 + 4*channel);
    }
    uint8_t pop(int channel) { return scc.read8(0x83 + 4*channel); }
    void acknowledge(int path) {
        if (path == 2) hardwareAck();
        else read(path, 2);
    }
    PriorityRig() {
        for (int channel = 0; channel < 2; ++channel) {
            write(channel, 15, 0);
            write(channel, 14, 0);
            write(channel, 3, 0xc1);
            write(channel, 1, 0x12);
        }
        write(0, 2, 0xa0);
        write(0, 9, 0x28); // MIE et software INTACK.
    }
};
}

bool testSccAckPriority() {
    int checks = 0, failures = 0;
    auto check = [&](bool condition, const char* label) {
        ++checks;
        if (!condition) {
            ++failures;
            std::fprintf(stderr, "SCC ACK PRIORITY FAIL: %s\n", label);
        }
    };

    for (int path = 0; path < 3; ++path) {
        for (int servicedChannel = 0; servicedChannel < 2; ++servicedChannel) {
            PriorityRig rig;
            rig.scc.receiveByte(servicedChannel, 0x41);
            rig.hardwareAck();
            rig.pop(servicedChannel);
            if (servicedChannel == 0) rig.scc.receiveByte(1, 0x42);
            else rig.scc.write8(0x87, 0x55);
            const uint8_t pending = servicedChannel == 0 ? 4 : 2;
            check(!rig.scc.irqActive() && rig.read(0, 3) == pending,
                  "existing IUS blocks a lower priority pending source");
            rig.acknowledge(path);
            rig.acknowledge(path);
            check(!rig.scc.irqActive() && rig.read(0, 3) == pending,
                  "blocked acknowledge preserves pending source");
            rig.write(0, 9, 0x20);
            rig.acknowledge(path);
            rig.write(0, 9, 0x28);
            check(!rig.scc.irqActive(), "MIE mask and reenable retain earlier IUS");

            std::vector<uint8_t> state;
            auto save = StateArchive::saver(state);
            rig.scc.serialize(save);
            PriorityRig restored;
            auto load = StateArchive::loader(state.data(), state.size());
            restored.scc.serialize(load);
            check(load.ok(), "blocked acknowledge snapshot is accepted");
            for (PriorityRig* candidate : {&rig, &restored}) {
                candidate->command(0, 0x38);
                check(candidate->scc.irqActive(),
                      "one reset highest IUS releases lower source without phantom IUS");
            }
        }

        // Un IUS B n'empêche pas un RX A de priorité supérieure d'être acquitté.
        PriorityRig rig;
        rig.scc.receiveByte(1, 0x42);
        rig.hardwareAck();
        rig.pop(1);
        rig.scc.receiveByte(0, 0x41);
        check(rig.scc.irqActive(), "higher priority receive preempts existing IUS");
        rig.acknowledge(path);
        rig.pop(0);
        rig.scc.write8(0x87, 0x55);
        check(!rig.scc.irqActive(), "nested IUS blocks lower B transmitter");
        rig.command(0, 0x38);
        check(!rig.scc.irqActive(), "first reset clears nested A IUS but retains B IUS");
        rig.command(0, 0x38);
        check(rig.scc.irqActive(), "second reset releases remaining B IUS");
    }
    {   // [B] UM0109 p.44 : en No Vector, le vecteur ne change plus avant Reset IUS.
        PriorityRig r;
        r.write(1, 1, 0x02);                           // IRQ d'émission, canal B
        r.write(0, 9, 0x0a);                           // MIE et No Vector
        r.write(1, 5, 0x08);
        r.scc.write8(0x87, 0x51);                      // la donnée part : TX empty suit
        r.hardwareAck();
        const uint8_t held = r.read(1, 2) & 0x0e;
        check(held == 0x00, "No Vector: IUS d'émission du canal B visible dans RR2B");
        r.command(1, 0x28);                            // Reset Tx IP
        check((r.read(1, 2) & 0x0e) == held, "No Vector: vecteur figé jusqu'à Reset IUS");
        r.command(1, 0x38);                            // Reset Highest IUS
        check((r.read(1, 2) & 0x0e) == 0x06, "No Vector: vecteur libéré par Reset IUS");
    }
    std::fprintf(stderr, "[scc-ack-priority] %d checks, %d FAIL\n", checks, failures);
    return failures == 0;
}

#ifdef SCC_ACK_PRIORITY_STANDALONE
int main() { return testSccAckPriority() ? 0 : 1; }
#endif
