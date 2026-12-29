// [D] Hatari sound.c:439-440, 1046 @ f0736b24 : filtre C10 du STF à 7,7 et 2,1 kHz, bruit R6=0 mesuré égal à R6=1.
#include "core/YM2149.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
void setReg(YM2149& psg, int reg, int value) {
    psg.write8(0xff8800, uint8_t(reg));
    psg.write8(0xff8802, uint8_t(value));
}

std::vector<float> render(int r6, bool noise, bool stfLowPass, int tonePeriod) {
    YM2149 psg;
    psg.reset();
    psg.setHpfBypass(true);
    psg.setStfLowPass(stfLowPass);
    setReg(psg, 0, tonePeriod);
    setReg(psg, 1, 0);
    setReg(psg, 6, r6);
    setReg(psg, 7, noise ? 0x37 : 0x3E);   // voie A : bruit seul, ou ton seul
    setReg(psg, 8, 15);
    std::vector<float> out(8192);
    psg.synthesize(out.data(), 8192, 44100);
    return out;
}

std::vector<float> parallelPulse(bool pulse) {
    YM2149 psg;
    int64_t cycle = 0;
    psg.setCycleClock([&] { return cycle; });
    setReg(psg, 15, 128); // niveau de repos avant branchement
    psg.setPortBDac(true);
    if (pulse) {
        cycle = 40200;
        setReg(psg, 15, 192);
        cycle = 80200;
        setReg(psg, 15, 128);
    }
    std::vector<float> out(400);
    psg.synthesizeFrame(out.data(), 400, 48000, 160000);
    return out;
}

// Palier de 64 pas suivi de 64 pas au repos. Vérifier les deux fronts
// par intégration analytique de la réponse RC sur chaque intervalle.
bool steStepResponse() {
    YM2149 psg;
    psg.reset();
    psg.setHpfBypass(true);
    psg.setSteLowPass(true);
    psg.setClk2Hz(YM2149::kSteClk2Hz);
    int64_t cycle = 0;
    psg.setCycleClock([&] { return cycle; });
    setReg(psg, 7, 0x3f);
    setReg(psg, 8, 15);
    cycle = 64 * 32;
    setReg(psg, 8, 0);
    float samples[128];
    psg.synthesizeFrame(samples, 128, psg.ym250Hz(), 128 * 32);
    const double high = samples[63];
    if (high <= 0) return false;
    const double dt = 32.0 / YM2149::kSteSclkHz;
    const double tau = 10000.0 * 1e-9;
    for (int i = 0; i < 64; ++i) {
        const double decay = tau / dt * (std::exp(-i * dt / tau) - std::exp(-(i + 1) * dt / tau));
        if (std::abs(samples[i] - high * (1 - decay)) > 2.0 / 32768 ||
            std::abs(samples[i + 64] - high * decay) > 2.0 / 32768) return false;
    }
    return true;
}

float swing(const std::vector<float>& s) {
    const auto first = s.begin() + 4096;   // le filtre et le rééchantillonneur sont établis
    const auto [lo, hi] = std::minmax_element(first, s.end());
    return *hi - *lo;
}
}

bool testYmC10Noise() {
    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        if (!ok) { ++failures; std::fprintf(stderr, "[ym-c10-noise] FAIL %s\n", name); }
    };
    check(steStepResponse(), "STE YM: U507 rise and fall, 10 us time constant");
    check(render(0, true, false, 1) == render(1, true, false, 1), "noise: R6=0 renders like R6=1");
    check(render(0, true, false, 1) != render(2, true, false, 1), "noise: R6=2 differs from R6=1");
    // Ton à 10,4 kHz, au-dessus des deux coupures : C10 l'écrase. Avec les coefficients 44,1 kHz appliqués
    // à 250 kHz (43 et 11 kHz), il passait presque entier.
    const float stf = swing(render(0, false, true, 12));
    const float ste = swing(render(0, false, false, 12));
    std::fprintf(stderr, "[ym-c10-noise] swing STF %.4f, sans C10 %.4f\n", stf, ste);
    check(stf < 0.6f * ste, "C10: a 10.4 kHz tone is attenuated");
    const auto idle = parallelPulse(false);
    const auto pulse = parallelPulse(true);
    check(std::equal(pulse.begin(), pulse.begin() + 100, idle.begin()),
          "parallel DAC: no output before the write");
    check(pulse[100] - idle[100] == 0.125f && pulse[101] - idle[101] > 0.24f,
          "parallel DAC: retain a pulse and average its first half sample");
    check(pulse[201] < idle[201], "parallel DAC: pulse falls in the same frame");
    return failures == 0;
}
