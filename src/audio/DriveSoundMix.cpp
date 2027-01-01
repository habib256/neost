// =============================================================================
//  DriveSoundMix.cpp — cf. DriveSoundMix.hpp.
//
//  Format : [B] IBM/Microsoft « Multimedia Programming Interface and Data Specifications
//  1.0 » (1991), « Chunks » et « Waveform Audio File Format » : RIFF WAVE,
//  bloc « fmt » (PCM = 1) et bloc « data » ; 8 bits non signé,
//  16 bits signé petit-boutiste.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "audio/DriveSoundMix.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <fstream>
#include <iterator>

namespace neost {
namespace {

uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }

constexpr std::size_t kMaxVoices = 8;
// Gain du tic d'index, plus discret que le bruit d'un pas.
constexpr float kIndexGain = 0.18f;

void shapeClip(std::vector<float>& pcm, uint32_t rate) {
    // Filtre léger à 6 kHz pour atténuer les impulsions les plus courtes
    // de l'enregistrement. Le pas de la tête reste audible.
    if (pcm.empty()) return;
    const float alpha = 1.0f - std::exp(-37699.11f / float(rate));
    float level = pcm.front();
    for (float& sample : pcm) {
        level += alpha * (sample - level);
        sample = level;
    }
    const auto fade = std::min(pcm.size() / 2, std::size_t(rate * 3 / 1000));
    for (std::size_t i = 0; i < fade; ++i) {
        const float gain = float(i) / float(fade);
        pcm[i] *= gain;
        pcm[pcm.size() - 1 - i] *= gain;
    }
}

void joinLoop(std::vector<float>& pcm, uint32_t rate) {
    const auto overlap = std::min(pcm.size() / 2, std::size_t(rate / 100));
    if (overlap < 2) return;
    const auto tail = pcm.size() - overlap;
    for (std::size_t i = 0; i < overlap; ++i) {
        const float t = float(i) / float(overlap - 1);
        pcm[tail + i] += t * (pcm[i] - pcm[tail + i]);
    }
    pcm.erase(pcm.begin(), pcm.begin() + std::ptrdiff_t(overlap));
}

}  // namespace

bool DriveSoundMix::readWav(const std::string& path, uint32_t rate, std::vector<float>& out) {
    out.clear();
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    if (!f) return false;
    const std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (d.size() < 12 || std::string(d.begin(), d.begin() + 4) != "RIFF" ||
        std::string(d.begin() + 8, d.begin() + 12) != "WAVE")
        return false;
    const uint32_t riffSize = le32(d.data() + 4);
    if (riffSize < 4 || riffSize > d.size() - 8) return false;
    const std::size_t riffEnd = 8 + std::size_t(riffSize);
    uint16_t fmt = 0, channels = 0, bits = 0, blockAlign = 0;
    uint32_t srcRate = 0;
    const uint8_t* data = nullptr;
    std::size_t dataLen = 0;
    for (std::size_t p = 12; p < riffEnd;) {
        if (riffEnd - p < 8) return false;
        const std::string id(d.begin() + std::ptrdiff_t(p), d.begin() + std::ptrdiff_t(p + 4));
        const uint32_t len = le32(d.data() + p + 4);
        const std::size_t body = p + 8;
        if (len > riffEnd - body || (len & 1u) > riffEnd - body - len) return false;
        if (id == "fmt " && len >= 16) {
            fmt = le16(d.data() + body);
            channels = le16(d.data() + body + 2);
            srcRate = le32(d.data() + body + 4);
            blockAlign = le16(d.data() + body + 12);
            bits = le16(d.data() + body + 14);
        } else if (id == "data") {
            data = d.data() + body;
            dataLen = len;
        }
        p = body + len + (len & 1);
    }
    if (fmt != 1 || !data || channels < 1 || channels > 2 || (bits != 8 && bits != 16) || !srcRate || !rate)
        return false;
    const std::size_t bytes = bits / 8u * channels;
    if (blockAlign != bytes || dataLen == 0 || dataLen % bytes != 0) return false;
    const std::size_t n = dataLen / bytes;
    const uint64_t resampledFrames = std::max<uint64_t>(1, uint64_t(n) * rate / srcRate);
    if (resampledFrames > out.max_size()) return false;
    std::vector<float> mono(n);
    for (std::size_t i = 0; i < n; ++i) {
        float acc = 0.0f;
        for (uint16_t c = 0; c < channels; ++c) {
            const uint8_t* s = data + i * bytes + c * (bits / 8u);
            acc += bits == 8 ? (float(s[0]) - 128.0f) / 128.0f : float(int16_t(le16(s))) / 32768.0f;
        }
        mono[i] = acc / float(channels);
    }
    // Rééchantillonnage linéaire au débit de sortie (bruits mécaniques : suffisant).
    const double step = double(srcRate) / double(rate);
    const std::size_t m = std::size_t(resampledFrames);
    out.resize(m);
    for (std::size_t i = 0; i < m; ++i) {
        const double x = double(i) * step;
        const std::size_t k = std::size_t(x);
        const float t = float(x - double(k));
        const float a = mono[std::min(k, n - 1)], b = mono[std::min(k + 1, n - 1)];
        out[i] = a + (b - a) * t;
    }
    return !out.empty();
}

namespace {
constexpr int kSeekMs[4] = {2, 6, 12, 20};
bool exists(const std::string& path) {
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    return bool(f);
}
}  // namespace

DriveSoundMix::Set DriveSoundMix::detect(const std::string& dir) {
    if (exists(dir + "/35_spin_loaded.wav") || exists(dir + "/35_step_1_1.wav")) return Set::Mame;
    if (exists(dir + "/drive_spin.wav") || exists(dir + "/drive_click.wav")) return Set::Steem;
    return Set::None;
}
const char* DriveSoundMix::folder(Set s) { return s == Set::Mame ? "mame_35" : "epson_smd480l"; }
const char* DriveSoundMix::name(Set s) { return s == Set::Mame ? "mame" : "steem"; }
DriveSoundMix::Set DriveSoundMix::fromName(const std::string& n) { return n == "mame" ? Set::Mame : Set::Steem; }

void DriveSoundMix::setSeekStepMs(int ms) {
    seekMs_ = ms;
    seekIdx_ = 0;
    for (int i = 1; i < 4; ++i)
        if (std::abs(kSeekMs[i] - ms) < std::abs(kSeekMs[seekIdx_] - ms)) seekIdx_ = i;
}

bool DriveSoundMix::load(const std::string& dir, uint32_t rate) {
    reset();
    spin_.clear(); startup_.clear(); seek_.clear(); click_.clear(); stop_.clear();
    for (auto& s : seekBy_) s.clear();
    voices_.reserve(kMaxVoices);
    revolution_ = rate / 5;
    motorRamp_ = rate ? 100.0f / float(rate) : 1.0f;  // 10 ms
    set_ = detect(dir);
    if (set_ == Set::Mame) {
        readWav(dir + "/35_spin_loaded.wav", rate, spin_);
        readWav(dir + "/35_spin_start_loaded.wav", rate, startup_);
        readWav(dir + "/35_spin_end.wav", rate, stop_);
        readWav(dir + "/35_step_1_1.wav", rate, click_);
        for (int i = 0; i < 4; ++i) {
            readWav(dir + "/35_seek_" + std::to_string(kSeekMs[i]) + "ms.wav", rate, seekBy_[i]);
            shapeClip(seekBy_[i], rate);
        }
        shapeClip(stop_, rate);
    } else {
        readWav(dir + "/drive_spin.wav", rate, spin_);
        readWav(dir + "/drive_startup.wav", rate, startup_);
        readWav(dir + "/drive_seek.wav", rate, seek_);
        readWav(dir + "/drive_click.wav", rate, click_);
        shapeClip(seek_, rate);
    }
    joinLoop(spin_, rate);
    shapeClip(startup_, rate);
    shapeClip(click_, rate);
    setSeekStepMs(seekMs_);
    if (!loaded()) set_ = Set::None;
    return loaded();
}

void DriveSoundMix::reset() {
    voices_.clear();
    motor_ = false;
    spinPos_ = 0;
    motorLevel_ = 0.0f;
    mixGain_ = 1.0f;
    clock_ = indexFree_ = headFree_ = 0;
    hurriedUntil_ = -1;
}

void DriveSoundMix::onEvent(FdcSound e) {
    const std::vector<float>* pcm = nullptr;
    float gain = 1.0f;
    switch (e) {
    case FdcSound::Step: pcm = &click_; break;
    case FdcSound::Seek: pcm = set_ == Set::Mame ? &seekBy_[seekIdx_] : &seek_; break;
    case FdcSound::Index: pcm = &click_; gain = kIndexGain; break;
    case FdcSound::MotorOn: case FdcSound::MotorOff: return;   // le moteur suit setMotor
    }
    if (!pcm || pcm->empty()) return;
    // Chargement accéléré (hurry) : la cadence du lecteur réel, et jamais deux bruits de tête à la fois.
    int64_t& free = e == FdcSound::Index ? indexFree_ : headFree_;
    if (clock_ <= hurriedUntil_ && clock_ < free) return;
    free = clock_ + (e == FdcSound::Index ? revolution_ : std::max(revolution_, int64_t(pcm->size())));
    if (voices_.size() >= kMaxVoices) return;   // les voix en cours vont jusqu'à leur fondu
    voices_.push_back({pcm, 0, gain});
}

void DriveSoundMix::setMotor(bool on) {
    if (on && !motor_ && !startup_.empty() && voices_.size() < kMaxVoices) {
        voices_.push_back({&startup_, 0, 1.0f});
    }
    // MAME : le bruit de l'arrêt du moteur, par-dessus la rampe de sortie du ronron.
    if (!on && motor_ && !stop_.empty() && voices_.size() < kMaxVoices) {
        voices_.push_back({&stop_, 0, 1.0f});
    }
    motor_ = on;
}

void DriveSoundMix::mix(float* stereo, int frames, float gain, double speed) {
    if (frames <= 0) return;
    auto sample = [](const std::vector<float>& pcm, double pos, std::size_t afterEnd) {
        const auto i = std::size_t(pos);
        const float frac = float(pos - double(i));
        const float a = pcm[i], b = pcm[i + 1 < pcm.size() ? i + 1 : afterEnd];
        return a + (b - a) * frac;
    };
    // Même durée de rampe à l'entrée et à la sortie du ronron.
    for (int i = 0; i < frames; ++i) {
        float s = 0.0f;
        const float target = motor_ ? 1.0f : 0.0f;
        motorLevel_ += std::clamp(target - motorLevel_, -motorRamp_, motorRamp_);
        if (motorLevel_ > 0.0f && !spin_.empty()) {
            s += sample(spin_, spinPos_, 0) * motorLevel_;
            spinPos_ += speed;
            if (spinPos_ >= spin_.size()) spinPos_ = std::fmod(spinPos_, double(spin_.size()));
        }
        for (Voice& v : voices_) {
            if (v.pos >= v.pcm->size()) continue;
            s += sample(*v.pcm, v.pos, v.pcm->size() - 1) * v.gain;
            v.pos += speed;
        }
        mixGain_ += std::clamp(gain - mixGain_, -motorRamp_, motorRamp_);
        s *= mixGain_;
        // Compression douce des superpositions de bruits de tête et de moteur.
        // La pente reste continue au seuil, même lors d'une rafale du FDC.
        constexpr float knee = 0.75f;
        const float excess = std::abs(s) - knee;
        if (excess > 0.0f) {
            constexpr float room = 1.0f - knee;
            s = std::copysign(knee + room * excess / (room + excess), s);
        }
        stereo[2 * i] += s;
        stereo[2 * i + 1] += s;
    }
    clock_ += frames;
    voices_.erase(std::remove_if(voices_.begin(), voices_.end(),
                                 [](const Voice& v) { return v.pos >= v.pcm->size(); }),
                  voices_.end());
}

}  // namespace neost
