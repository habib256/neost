// Parité du rendu mono et du repli stéréo, mêmes octets capturés au faisceau.
// Référence : dmaSnd.c:538-676, routage et FIR par canal AVANT mélange mono.
#include "core/Bus.hpp"
#include "core/DmaSound.hpp"
#include "core/Scheduler.hpp"
#include "io/Mfp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
struct Rig {
    Bus bus;
    Scheduler sched;
    DmaSound snd{bus};
    Rig(uint8_t mode, bool addYm, bool oddPair = false) {
        bus.machine = MachineType::Ste; bus.dmasnd = &snd;
        snd.setScheduler(&sched);
        sched.setCallback(Scheduler::MICROWIRE, [this] { snd.onMicrowireShift(); });
        bus.write16(0xFF8924, 0x07FF);
        bus.write16(0xFF8922, 0x0400 | unsigned(addYm));
        sched.runTo(128);
        for (unsigned i = 0; i < 4096; ++i)
            bus.ram[0x20000 + i] = oddPair ? uint8_t(12 + (i & 1)) : uint8_t(i * 37 + 11);
        snd.write8(0xFF8903, 2); snd.write8(0xFF8905, 0); snd.write8(0xFF8907, 0);
        snd.write8(0xFF890F, 2); snd.write8(0xFF8911, 0x10); snd.write8(0xFF8913, 0);
        snd.write8(0xFF8921, mode);
        snd.write8(0xFF8901, 3);
        sched.runTo(200000); snd.onHbl();
    }
    void stop() {
        snd.write8(0xFF8901, 0);
        sched.runTo(sched.now() + 20000); snd.onHbl(); // FIFO résiduelle → capture
    }
    std::vector<uint8_t> save() {
        std::vector<uint8_t> bytes;
        auto ar = StateArchive::saver(bytes); snd.serialize(ar);
        return bytes;
    }
    bool load(const std::vector<uint8_t>& bytes) {
        auto ar = StateArchive::loader(bytes.data(), bytes.size()); snd.serialize(ar);
        return ar.ok();
    }
};
}

int testDmaSoundMono() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[dmasound-mono] FAIL: %s\n", label); }
    };
    auto same = [](const std::vector<float>& mono, const std::vector<float>& st) {
        for (std::size_t i = 0; i < mono.size(); ++i)
            if (std::abs(mono[i] - (st[2*i] + st[2*i+1]) * 0.5f) > 1e-7f) return false;
        return true;
    };
    {
        Rig r(0, false, true);
        float out[4] = {};
        r.snd.mix(out, 4, 6258);
        check(out[0] == 0, "disabled FIR preserves one-sample latency");
        check(out[1] == -0.1875f * 12.5f / 128.0f,
              "odd stereo pair retains half-sample in mono downmix");
    }
    for (uint8_t mode : {0u, 1u, 2u, 3u, 0x80u, 0x81u, 0x82u, 0x83u}) {
        for (bool addYm : {false, true}) {
            for (uint32_t rate : {48000u, 6258u}) {
                Rig mono(mode, addYm), stereo(mode, addYm);
                std::vector<float> a(37, 0.125f), ym(37, 0.125f), st(74);
                mono.snd.mix(a.data(), uint32_t(a.size()), rate);
                stereo.snd.mixStereo(st.data(), ym.data(), uint32_t(a.size()), rate, 1);
                check(same(a, st), "running mono equals average of stereo channels");
                mono.stop(); stereo.stop();
                check(mono.snd.read8(0xFF8901) == 0 && stereo.snd.read8(0xFF8901) == 0,
                      "PLAY is clear while residual captured data remains");
                a.assign(2048, 0.125f); ym.assign(2048, 0.125f); st.resize(4096);
                mono.snd.mix(a.data(), uint32_t(a.size()), rate);
                stereo.snd.mixStereo(st.data(), ym.data(), uint32_t(a.size()), rate, 1);
                check(same(a, st), "stopped mono drains same residual data as stereo");
                check(std::any_of(a.begin(), a.end(), [](float x) { return x != 0.125f; }),
                      "PLAY off still renders residual samples");
                // [B] STE Developer Information Addendum 1989, « Set Mix » : 00 = −12 dB, 01 = YM mixé ;
                // le LMC1992 suit le DAC, la commande vaut DMA à l'arrêt aussi.
                const float k = addYm ? 1.0f : 0.25118864f;
                check(a.back() == 0.125f * k, "drained stopped output returns to YM through the LMC mix");
                const auto state = mono.save();
                float quiet[] = {0.25f, -0.5f};
                mono.snd.mix(quiet, 2, rate);
                check(quiet[0] == 0.25f * k && quiet[1] == -0.5f * k, "quiescent mono passes YM through the LMC mix");
                check(mono.save() == state, "quiescent mono does not advance state");
            }
        }
    }
    {
        // [B] Addendum STE 1989, « Set Mix » : YM à −12 dB (00), mixé (01), coupé (10), DMA au repos.
        // Codes 3 et 4 : entrées 3 et 4 du LMC1992, non câblées sur STE ([B] TL/H/10789 p. 10, trois bits).
        for (unsigned code : {0u, 1u, 2u, 3u, 4u}) {
            Bus bus; Scheduler sched; DmaSound snd{bus};
            bus.machine = MachineType::Ste; bus.dmasnd = &snd;
            snd.setScheduler(&sched);
            sched.setCallback(Scheduler::MICROWIRE, [&snd] { snd.onMicrowireShift(); });
            bus.write16(0xFF8924, 0x07FF);
            bus.write16(0xFF8922, 0x0400 | code);
            sched.runTo(128);
            const float want = code == 0 ? 0.25118864f : code == 1 ? 1.0f : 0.0f;
            float m[2] = {0.5f, -0.5f};
            snd.mix(m, 2, 48000);
            std::vector<float> ym(3, 0.5f), st(6, 9.0f);
            snd.mixStereo(st.data(), ym.data(), 3, 48000, 1);
            check(m[0] == 0.5f * want && m[1] == -0.5f * want, "idle DMA: LMC mix code scales YM (mono)");
            check(st[0] == 0.5f * want && st[5] == 0.5f * want, "idle DMA: LMC mix code scales YM (stereo)");
        }
    }
    {
        // [B] LMC1992 TL/H/10789 p. 10, note 2 : 2 dB par pas à 100 Hz (graves) et 10 kHz (aigus), C = 8,2 nF.
        // [B] Mega STE rév. 2 f. 6 : C = 4,7 nF, donc un grave plus relevé à 100 Hz, un aigu moins à 10 kHz.
        auto toneDb = [](MachineType machine, unsigned reg, unsigned code, double hz) {
            Bus bus; Scheduler sched; DmaSound snd{bus};
            bus.machine = machine; bus.dmasnd = &snd;
            snd.setScheduler(&sched);
            sched.setCallback(Scheduler::MICROWIRE, [&snd] { snd.onMicrowireShift(); });
            bus.write16(0xFF8924, 0x07FF);
            bus.write16(0xFF8922, uint16_t(0x0400 | reg << 6 | code));
            sched.runTo(128);
            constexpr uint32_t kRate = 192000, kFrames = kRate;
            std::vector<float> st(2 * kFrames);
            for (uint32_t i = 0; i < kFrames; ++i)
                st[2 * i] = st[2 * i + 1] = float(0.1 * std::sin(6.283185307179586 * hz * i / kRate));
            snd.applyToneStereo(st.data(), kFrames, kRate);
            double e = 0;
            for (uint32_t i = kFrames / 2; i < kFrames; ++i) e += double(st[2 * i]) * st[2 * i];
            return 10.0 * std::log10(e / (kFrames / 2) / 0.005);
        };
        for (unsigned code = 0; code <= 12; ++code) {
            const double want = (int(code) - 6) * 2.0;
            check(std::fabs(toneDb(MachineType::Ste, 1, code, 100.0) - want) < 0.05, "LMC bass: 2 dB per step at 100 Hz");
            check(std::fabs(toneDb(MachineType::Ste, 2, code, 10000.0) - want) < 0.15, "LMC treble: 2 dB per step at 10 kHz");
        }
        check(toneDb(MachineType::MegaSte, 1, 12, 100.0) > 12.5, "Mega STE: bass turnover moved up (4.7 nF)");
        check(toneDb(MachineType::MegaSte, 2, 12, 10000.0) < 11.0, "Mega STE: treble turnover moved up (4.7 nF)");
    }
    {
        Rig whole(3, true), split(3, true);
        std::vector<float> a(97, 0.1f), b = a;
        whole.snd.mix(a.data(), 97, 48000);
        split.snd.mix(b.data(), 13, 48000);
        const auto state = split.save();
        split.snd.mix(b.data() + 13, 84, 48000);
        check(a == b, "render block boundary preserves fractional phase and FIR");
        check(split.load(state), "mono resampling state restores");
        std::vector<float> replay(84, 0.1f);
        split.snd.mix(replay.data(), 84, 48000);
        check(std::equal(replay.begin(), replay.end(), a.begin() + 13),
              "save/load resumes exact sample and fractional phase");
        const auto unchanged = split.save();
        split.snd.mix(replay.data(), 0, 48000);
        split.snd.mix(replay.data(), 84, 0);
        check(split.save() == unchanged, "zero frames or sample rate do not advance state");
    }
    // PLAY écrit en MILIEU de trame, DMA au repos : le rendu push ne doit pas
    // consommer avant l'écriture les octets que le DAC tire APRÈS elle. Avant le
    // repère capW des événements, l'attaque tombait à l'échantillon 0 quelle que
    // soit la position du PLAY (bruitage avancé jusqu'à une trame, ancien mode).
    for (int64_t playAt : {0, 40000, 80000, 120000}) {
        constexpr int64_t kFrame = 160256;                    // trame PAL STE
        constexpr uint32_t kOut = 960;                        // 48 kHz × 20 ms
        Bus bus; Scheduler sched; DmaSound snd{bus};
        bus.machine = MachineType::Ste; bus.dmasnd = &snd;
        snd.setScheduler(&sched);
        int64_t frameStart = 0;
        snd.setCycleClock([&] { return sched.now() - frameStart; });
        for (unsigned i = 0; i < 8192; ++i) bus.ram[0x20000 + i] = 100;
        snd.write8(0xFF8903, 2); snd.write8(0xFF8905, 0); snd.write8(0xFF8907, 0);
        snd.write8(0xFF890F, 2); snd.write8(0xFF8911, 0x20); snd.write8(0xFF8913, 0);
        snd.write8(0xFF8921, 0x83);                           // mono 50 kHz (défaut reset : 6 kHz stéréo)
        std::vector<float> ym(kOut, 0.0f), st(2 * kOut);
        snd.mixStereo(st.data(), ym.data(), kOut, 48000, kFrame);   // purge l'événement MODE
        frameStart = sched.now();
        for (int64_t c = 512; c <= kFrame; c += 512) {
            if (playAt >= c - 512 && playAt < c) {
                sched.runTo(frameStart + playAt); snd.write8(0xFF8901, 1);
            }
            sched.runTo(frameStart + c); snd.onHbl();
        }
        snd.mixStereo(st.data(), ym.data(), kOut, 48000, kFrame);
        uint32_t onset = kOut;
        for (uint32_t i = 0; i < kOut; ++i) if (st[2 * i] != 0.0f) { onset = i; break; }
        const int64_t expect = playAt * kOut / kFrame;
        char label[96];
        std::snprintf(label, sizeof label, "mid-frame PLAY at cycle %lld starts at its sample (got %u, want %lld)",
                      static_cast<long long>(playAt), onset, static_cast<long long>(expect));
        check(int64_t(onset) >= expect && int64_t(onset) <= expect + 2, label);
    }
    for (const auto model : {MachineType::Ste, MachineType::Tt, MachineType::MegaSte}) {
        for (const bool rising : {true, false}) {
            Bus bus; Scheduler sched; Mfp mfp; DmaSound snd{bus};
            bus.machine = model; bus.dmasnd = &snd;
            snd.setScheduler(&sched); mfp.setScheduler(&sched);
            snd.setMfp(&mfp);
            sched.setCallback(Scheduler::DMA_TAI, [&snd] { snd.onTaiRise(); });
            mfp.write8(0xFFFA03, rising ? 0x10 : 0); // AER : front actif de TAI
            mfp.write8(0xFFFA1F, 1); mfp.write8(0xFFFA19, 8);
            mfp.write8(0xFFFA07, 0x20);
            const auto pending = [&] { return (mfp.ipra & 0x20) != 0; };
            sched.runTo(1001);
            bus.write8(0xFF8903, 0x00); bus.write8(0xFF8905, 0x10); bus.write8(0xFF8907, 0x00);
            bus.write8(0xFF890F, 0x00); bus.write8(0xFF8911, 0x10); bus.write8(0xFF8913, 0x02);
            const auto gpipBefore = mfp.read8(0xFFFA01);
            bus.write8(0xFF8901, 0x01); // PLAY : le signal de trame monte
            check(((mfp.read8(0xFFFA01) ^ gpipBefore) & 0x80) != 0,
                  "DMA sound: GPIP7 follows PLAY immediately");
            check(!pending(), "DMA sound: TAI at PLAY");
            std::vector<uint8_t> inFlight;
            auto archive = [&](StateArchive& ar) {
                sched.serialize(ar, false);
                mfp.serialize(ar);
                snd.serialize(ar);
            };
            if (rising) {
                auto ar = StateArchive::saver(inFlight);
                archive(ar);
            }
            sched.runTo(1031);
            check(!pending(), "DMA sound: TAI before the eighth CLK2 edge");
            sched.runTo(1032);
            check(pending() == rising, "DMA sound: TAI at the eighth CLK2 edge");
            if (!inFlight.empty()) {
                auto ar = StateArchive::loader(inFlight.data(), inFlight.size());
                archive(ar);
                check(ar.ok() && !pending(), "DMA sound: restore before the delayed TAI edge");
                sched.runTo(1031);
                check(!pending(), "DMA sound: restored TAI remains low until CLK2");
                sched.runTo(1032);
                check(pending(), "DMA sound: restored TAI edge arrives at the saved cycle");
            }
            mfp.write8(0xFFFA0B, 0xDF);
            snd.onHbl(); // la FIFO précharge le seul mot du tampon et termine la trame
            check(pending() == !rising, "DMA sound: TAI falls immediately at the final fetch");
            mfp.write8(0xFFFA0B, 0xDF);
            bus.write8(0xFF8901, 0x01);
            bus.write8(0xFF8901, 0x00);
            sched.runTo(1065);
            check(!pending(), "DMA sound: short PLAY pulse is suppressed by the shift register");
        }
    }
    std::printf("[dmasound-mono] %d checks, %d FAIL\n", checks, failures);
    return failures;
}

#ifdef NEOST_DMASOUND_MONO_TEST_MAIN
int main() { return testDmaSoundMono() ? 1 : 0; }
#endif
