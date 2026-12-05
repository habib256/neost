// Niveau du YM2149 à la sortie du mélange : la marge ½ du YM et le ×2 du LMC1992 vont ensemble.
// [B] Atari TT030 Hardware Reference Manual, p. 25-26 du PDF (sha256 93c17bee) : le TT a le PSG,
//     le son DMA et le MICROWIRE du STE. [interne] Une machine qui passe par le LMC1992 doit donc
//     recevoir le YM à demi-amplitude ; le niveau réel du TT n'est pas mesuré ([F], Machine.cpp).
#include "core/AudioMix.hpp"
#include "core/Machine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

int testTtAudioLevel() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-audio-level] FAIL %s\n", name); }
    };
    auto peak = [](Machine& m) {
        m.psg.setCycleClock([] { return int64_t(0); });
        m.dmasnd.setCycleClock([] { return int64_t(0); });
        auto w = [&](uint8_t r, uint8_t v) { m.psg.write8(0xFF8800, r); m.psg.write8(0xFF8802, v); };
        w(7, 0x38);
        for (uint8_t ch = 0; ch < 3; ++ch) { w(uint8_t(2 * ch), 0x1C); w(uint8_t(2 * ch + 1), 1); w(uint8_t(8 + ch), 15); }
        neost::FrameMixBuffers buffers;
        float top = 0;
        for (int frame = 0; frame < 30; ++frame) {
            const float* out = neost::mixEmulatedFrame(m.psg, &m.dmasnd, machineHasDmaSound(m.machineType()),
                                                       960, 48000, 160256, buffers);
            for (int i = 0; frame > 10 && i < 1920; ++i) top = std::max(top, std::fabs(out[i]));
        }
        return top;
    };
    auto ste = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, MachineType::Ste);
    const float reference = peak(*ste);
    check(reference > 0.3f && reference < 1.0f, "STE reference does not clip");
    auto tt = std::make_unique<Machine>(4u * 1024u * 1024u, CpuCore::Moira, MachineType::Tt);
    const float built = peak(*tt);
    check(std::fabs(built - reference) < 0.01f, "TT built at power-up: same YM level as STE");
    // Un état sauvé avant la correction porte l'échelle du ST : le modèle fait foi au chargement.
    std::vector<uint8_t> old;
    tt->reset();
    tt->psg.setOutputScale(1.0f);
    check(tt->saveState(old) && tt->loadState(old.data(), old.size()), "old TT state loads");
    check(std::fabs(peak(*tt) - reference) < 0.01f, "old TT state does not bring the ST level back");
    // Même invariant après une bascule à chaud, dans les deux sens.
    ste->reconfigure(4u * 1024u * 1024u, CpuCore::Moira, MachineType::Tt); ste->reset();
    check(std::fabs(peak(*ste) - reference) < 0.01f, "TT after reconfigure: same YM level as STE");
    tt->reconfigure(1024u * 1024u, CpuCore::Moira, MachineType::St); tt->reset();
    const float st = peak(*tt);
    check(st > 0.3f && st < 1.0f, "ST after reconfigure keeps the direct YM path");
    // Haut-parleur interne du TT (Machine::setTtSpeaker) : mono, coupé quand PA6 du PSG vaut 1.
    // [B] Schéma TT030/32 C301762-001 f. 3 et 8 : XSPKON (IOA6) actif bas ; [C] TOS 3.06
    //     laisse PA6 à 0 ($E000BA). Cf. AudioMix.cpp.
    {
        auto m = std::make_unique<Machine>(4u * 1024u * 1024u, CpuCore::Moira, MachineType::Tt);
        auto w = [&](uint8_t r, uint8_t v) { m->psg.write8(0xFF8800, r); m->psg.write8(0xFF8802, v); };
        const float line = peak(*m);
        m->setTtSpeaker(true);
        w(7, 0x78); w(14, 0xBF);                  // port A en sortie, PA6 bas : haut-parleur actif
        neost::FrameMixBuffers buffers;
        float on = 0, asym = 0;
        for (int frame = 0; frame < 20; ++frame) {
            const float* out = neost::mixEmulatedFrame(m->psg, &m->dmasnd, true, 960, 48000, 160256,
                                                       buffers, 1.0f, 1.0f, m->falconAudio());
            for (int i = 0; frame > 10 && i < 960; ++i) {
                on = std::max(on, std::fabs(out[2 * i]));
                asym = std::max(asym, std::fabs(out[2 * i] - out[2 * i + 1]));
            }
        }
        check(on > 0.3f * line && asym == 0.0f, "TT speaker: mono output while PA6 is low");
        w(14, 0xFF);                              // PA6 haut : haut-parleur coupé
        float off = 0;
        for (int frame = 0; frame < 3; ++frame) {
            const float* out = neost::mixEmulatedFrame(m->psg, &m->dmasnd, true, 960, 48000, 160256,
                                                       buffers, 1.0f, 1.0f, m->falconAudio());
            for (int i = 0; i < 1920; ++i) off = std::max(off, std::fabs(out[i]));
        }
        check(off == 0.0f, "TT speaker: PA6 high mutes the internal speaker");
        m->setTtSpeaker(false);
        float lineAgain = 0;
        for (int frame = 0; frame < 3; ++frame) {
            const float* out = neost::mixEmulatedFrame(m->psg, &m->dmasnd, true, 960, 48000, 160256,
                                                       buffers, 1.0f, 1.0f, m->falconAudio());
            for (int i = 0; i < 1920; ++i) lineAgain = std::max(lineAgain, std::fabs(out[i]));
        }
        check(lineAgain > 0.3f * line, "TT line out ignores PA6");
    }
    std::fprintf(stderr, "[tt-audio-level] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
