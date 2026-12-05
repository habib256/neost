// Impulsion Zero Count sauvée pour chaque source du BRG, TT compris.
// [B] UM0109 figure p. 72 (Zilog_SCC_ESCC_UM.pdf, sha256 2a13683e) : ZC dure une période de la
//     source, soit ceil(cpuHz / source) cycles CPU au plus : sur /RTxC B du TT, TCCLK, une
//     période de sortie du Timer C du MFP-TT (ici /4, donnée 1 : 8 coups de BCLK).
#include "io/Scc.hpp"
#include <cstdio>
#include <vector>

int testSccStatePulse() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[scc-state-pulse] FAIL %s\n", name); }
    };
    struct Rig {
        Scheduler sched; Scc scc; int c;
        explicit Rig(int channel, bool tt, uint8_t wr14) : c(channel) {
            scc.setScheduler(&sched);
            if (tt) scc.setTtClock([] { return 8; });
            sched.setCallback(c ? Scheduler::SCC_BRG_B : Scheduler::SCC_BRG_A, [this] { scc.onBrgEvent(c); });
            wr(12, 7); wr(13, 0); wr(14, wr14);
        }
        void wr(int r, int v) { scc.write8(0x81 + 4 * c, uint8_t(r)); scc.write8(0x81 + 4 * c, uint8_t(v)); }
    };
    for (bool tt : {false, true}) for (int c : {0, 1}) for (uint8_t wr14 : {1, 3}) {
        Rig r(c, tt, wr14);
        int refused = 0;
        for (int n = 0; n < 200; ++n) {
            r.sched.runTo(r.sched.nextDue());
            std::vector<uint8_t> state;
            auto save = StateArchive::saver(state); r.scc.serialize(save);
            Rig other(c, tt, wr14);
            auto load = StateArchive::loader(state.data(), state.size()); other.scc.serialize(load);
            if (!load.ok()) ++refused;
        }
        check(refused == 0, tt ? "TT pulse state is reloadable" : "Mega STE pulse state is reloadable");
    }
    std::fprintf(stderr, "[scc-state-pulse] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
