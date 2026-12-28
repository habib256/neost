// [B] Zilog UM010902-0609 pp.114-130 : émetteur/récepteur SDLC,
// CRC-CCITT, bourrage, adresse, fin/abort, FIFO de statuts et horloge DPLL.
#include "io/Scc.hpp"

#include <algorithm>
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
    // SDLC par /SYNC (WR4 = 1111 00xx) : [B] UM0109 WR4 D7-D6 p.151, AMD Am85C30 § 4.10.2.5.1 p. 4-41.
    {
        SdlcRig ext;
        ext.wr(15, 0); ext.wr(4, 0xf0); ext.wr(3, 0xd1);
        check(ext.rr(0) & 0x10, "SDLC external sync starts in Hunt");
        check(!ext.scc.receiveSdlcFrame(tx.wire), "SDLC external sync ignores a frame before /SYNC");
        ext.scc.setSyncInput(0, true);
        check(!(ext.rr(0) & 0x10) && ext.scc.receiveSdlcFrame(tx.wire) && ext.drain().size() == checkString.size() + 2,
              "SDLC external sync receives after /SYNC falls");
        // Un second front arrête la trame sur le caractère en cours, avec EOF et CRC faux ; la trame suivante passe.
        check(ext.scc.receiveSdlcFrame(tx.wire), "SDLC external sync accepts a second frame");
        for (int i = 0; i < 3; ++i) { ext.event(Scheduler::SCC_RX_A); ext.pop(); }
        ext.scc.setSyncInput(0, false); ext.scc.setSyncInput(0, true);
        ext.event(Scheduler::SCC_RX_A);
        check((ext.rr(1) & 0xc0) == 0xc0 && ext.pop() == '4' && ext.drain().empty(), "/SYNC edge ends the SDLC frame");
        ext.cmd(0x30);
        check(ext.scc.receiveSdlcFrame(tx.wire) && ext.drain().size() == checkString.size() + 2,
              "SDLC external sync keeps receiving after a frame ended by /SYNC");
        ext.send(checkString);
        check(ext.wire == tx.wire, "SDLC external sync transmits like SDLC");
    }
    check(rx.scc.receiveSdlcFrame(tx.wire), "receiver accepts an HDLC wire frame");
    check((rx.rr(0) & 0x10) == 0, "opening flag clears Hunt");
    auto expected = checkString;
    expected.push_back(0x6e); expected.push_back(0x10); // CRC-16/X-25 $906e, SCC perd les deux derniers bits
    check(rx.drain() == expected, "eight-bit RX and independent CRC check vector");
    check(rx.rr(7) == 0x40 && rx.rr(6) == expected.size() &&
          (rx.rr(1) & 0xe0) == 0x80 && rx.rr(7) == 0, "status FIFO count, EOF and dequeue");

    // [B] UM010902-0609 pp.123-124,179-180. Adresse FF, commande 03, puis
    // n bits de 55. Vecteurs calculés séparément par division MSB (0x1021),
    // FCS inclus, avant bourrage. Le FF impose au moins un zéro de bourrage.
    constexpr uint64_t frames[] = {0xc21c03ff, 0x1c21d03ff, 0x1d23d03ff, 0x1f27d03ff,
                                   0x9f27503ff, 0x9737503ff, 0x29735503ff, 0x2b775503ff};
    constexpr uint8_t rr1[] = {0x86, 0x8e, 0x80, 0x88, 0x84, 0x8c, 0x82, 0x8a};
    for (unsigned n = 0; n < 8; ++n) {
        const std::vector<uint8_t> flag{0,1,1,1,1,1,1,0};
        auto bits = flag;
        unsigned ones = 0;
        for (unsigned i = 0; i < 32 + n; ++i) {
            const bool bit = (frames[n] >> i) & 1;
            bits.push_back(bit);
            ones = bit ? ones + 1 : 0;
            if (ones == 5) { bits.push_back(0); ones = 0; }
        }
        bits.insert(bits.end(), flag.begin(), flag.end());
        std::vector<uint8_t> want;
        const uint64_t visible = frames[n] & ((uint64_t(1) << (30 + n)) - 1);
        for (unsigned i = 0; i < 30 + n; i += 8) want.push_back(uint8_t(visible >> i));
        SdlcRig partial;
        check(partial.scc.receiveSdlcFrame(bits) && partial.drain() == want, "SDLC bit count and FCS tail");
        check(partial.rr(7) == 0x40 && partial.rr(6) == want.size() && (partial.rr(1) & 0xee) == rr1[n],
              "SDLC status FIFO residue, byte count and CRC");
        check((partial.rr(1) & 0x0e) == (rr1[n] & 0x0e), "SDLC residue survives status dequeue");
        if (n == 2) {
            // Le dernier bit est absent de la FIFO mais reste couvert par le CRC.
            bits[bits.size() - 9] ^= 1;
            check(partial.scc.receiveSdlcFrame(bits), "queue partial frame with damaged FCS");
            std::vector<uint8_t> saved;
            auto out = StateArchive::saver(saved);
            partial.scc.serialize(out);
            partial.sched.serialize(out);
            SdlcRig copy;
            auto in = StateArchive::loader(saved.data(), saved.size());
            copy.scc.serialize(in);
            copy.sched.serialize(in);
            check(in.ok() && copy.drain() == want && (copy.rr(1) & 0xce) == 0xc0,
                  "restore pending SDLC residue and report damage outside visible FCS");
        }
        partial.wr(4, 0x44);
        check((partial.rr(1) & 0x0e) == 6, "async restores default residue");
    }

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
    rx.wr(3, 0xd7);  // adresse programmée $31, comparaison sur quatre bits
    tx.send({0x3e, 0x11});
    check(rx.scc.receiveSdlcFrame(tx.wire) && rx.drain().size() == 4,
          "four-bit SDLC address search accepts a matching high nibble");
    rx.rr(7); rx.rr(1);
    tx.send({0x41, 0x11});
    check(rx.scc.receiveSdlcFrame(tx.wire) && rx.drain().empty(),
          "four-bit SDLC address search rejects a different high nibble");
    rx.wr(3, 0xd5);
    tx.send({0xff, 0x7e, 0xff});
    check(tx.wire.size() > (3 + 2 + 2) * 8, "bit stuffing escapes all-ones and payload flag");
    check(rx.scc.receiveSdlcFrame(tx.wire), "broadcast bypasses address filter");
    const auto broadcast = rx.drain();
    check(broadcast.size() == 5 && broadcast[0] == 0xff && broadcast[1] == 0x7e && broadcast[2] == 0xff,
          "receiver removes stuffed bits");
    rx.rr(7); rx.rr(1);

    tx.wr(10, 0x84); // aborte sur underrun, même si CRC activé
    const std::vector<uint8_t> interrupted = {0x31, 0x11, 0x22, 0x33, 0x44, 0x00};
    tx.send(interrupted);
    const auto flaggedAbort = tx.wire;
    auto openAbort = flaggedAbort;
    openAbort.resize(openAbort.size() - 8); // le réseau reste à un, sans drapeau
    check(rx.scc.receiveSdlcFrame(openAbort), "receive an unterminated abort");
    const auto prefix = rx.drain();
    {
        SdlcRig ext;
        ext.wr(15, 0);
        // Même WR4 D5-D2 : seuls D7-D6 font passer de la synchro à caractères au SDLC.
        ext.wr(4, 0x30);
        ext.scc.setSyncInput(0, true);
        ext.wr(4, 0xf0);
        check((ext.rr(0) & 0x10) && !ext.scc.receiveSdlcFrame(tx.wire),
              "switching to external SDLC requires a fresh /SYNC edge");
        ext.scc.setSyncInput(0, false); ext.scc.setSyncInput(0, true);
        check(ext.scc.receiveSdlcFrame(flaggedAbort) && ext.scc.receiveSdlcFrame(flaggedAbort),
              "queue two SDLC frames before an abort");
        check(ext.drain() == prefix && (ext.rr(0) & 0x10) && !ext.scc.receiveSdlcFrame(flaggedAbort),
              "after abort, queued flags cannot substitute for /SYNC");
        ext.scc.setSyncInput(0, false); ext.scc.setSyncInput(0, true);
        check(ext.scc.receiveSdlcFrame(flaggedAbort) && ext.drain() == prefix,
              "a fresh /SYNC edge restarts reception after abort");
    }
    check(prefix.size() >= 4 && prefix.size() <= interrupted.size() &&
          std::equal(prefix.begin(), prefix.end(), interrupted.begin()),
          "an abort preserves previously assembled data");
    check((rx.rr(0) & 0x90) == 0x90 && rx.rr(7) == 0x40 && rx.rr(6) == prefix.size(),
          "an unterminated abort sets Abort/Hunt and records the delivered count");
    rx.rr(1);
    rx.scc.setLoopback(true);
    rx.wr(5, 0x69);
    check(rx.rr(0) & 0x80, "rewriting WR5 cannot terminate a received Abort");
    rx.scc.setLoopback(false);
    auto zeroAfterAbort = openAbort;
    zeroAfterAbort.push_back(0);
    check(rx.scc.receiveSdlcFrame(zeroAfterAbort) && rx.drain() == prefix &&
          (rx.rr(0) & 0x90) == 0x10, "zero ends Abort while RX remains in Hunt");
    rx.rr(7); rx.rr(1);
    check(rx.scc.receiveSdlcFrame(flaggedAbort) && rx.drain() == prefix &&
          (rx.rr(0) & 0x90) == 0, "flag after abort resynchronizes RX");
    rx.rr(7); rx.rr(1);
    tx.send({0x42, 0x11, 0x22, 0x33, 0});
    check(rx.scc.receiveSdlcFrame(tx.wire) && rx.drain().empty() && rx.rr(7) == 0,
          "aborted frame for another station does not enter either FIFO");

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
    check(rx.scc.receiveSdlcFrame(openAbort) && rx.scc.receiveSdlcFrame(tx.wire),
          "queue a frame after an unterminated abort");
    auto sequence = expected;
    sequence.insert(sequence.end(), prefix.begin(), prefix.end());
    sequence.insert(sequence.end(), expected.begin(), expected.end());
    check(rx.drain() == sequence && !(rx.rr(0) & 0x90),
          "back-to-back frames preserve receive order and leave Hunt at the next flag");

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
