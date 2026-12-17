// Voir AviWriter.hpp.
#include "util/AviWriter.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cstring>

namespace neost {
namespace {
constexpr uint32_t kHasIndex = 0x10, kInterleaved = 0x100, kKeyFrame = 0x10;
constexpr uint32_t kAvihSize = 56, kStrhSize = 56, kVideoFormat = 40, kAudioFormat = 16;
constexpr uint32_t kVideoList = 4 + 8 + kStrhSize + 8 + kVideoFormat, kAudioList = 4 + 8 + kStrhSize + 8 + kAudioFormat;
constexpr uint32_t kHdrl = 4 + 8 + kAvihSize + 8 + kVideoList + 8 + kAudioList;
}  // namespace

void AviWriter::put(const void* p, std::size_t n) {
    if (n && std::fwrite(p, 1, n, f_) != n) ok_ = false;
    bytes_ += n;
}
void AviWriter::u32(uint32_t v) {
    const uint8_t b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)};
    put(b, 4);
}
void AviWriter::u16(uint16_t v) {
    const uint8_t b[2] = {uint8_t(v), uint8_t(v >> 8)};
    put(b, 2);
}

void AviWriter::header() {
    const uint32_t idx = uint32_t(index_.size()) * 16;
    put("RIFF", 4); u32(4 + 8 + kHdrl + 8 + 4 + moviBytes_ + 8 + idx); put("AVI ", 4);
    put("LIST", 4); u32(kHdrl); put("hdrl", 4);
    put("avih", 4); u32(kAvihSize);
    u32(uint32_t(1000000.0 * den_ / num_ + 0.5));                 // µs par image
    u32(uint32_t(double(largest_) * num_ / den_) + rate_ * 4);    // débit maximal
    u32(0); u32(kHasIndex | kInterleaved);
    u32(frames_); u32(0); u32(2); u32(largest_); u32(uint32_t(w_)); u32(uint32_t(h_));
    for (int i = 0; i < 4; ++i) u32(0);
    // Image
    put("LIST", 4); u32(kVideoList); put("strl", 4);
    put("strh", 4); u32(kStrhSize);
    put("vids", 4); put("MJPG", 4);
    u32(0); u32(0); u32(0); u32(den_); u32(num_); u32(0); u32(frames_); u32(largest_); u32(0xFFFFFFFFu); u32(0);
    u16(0); u16(0); u16(uint16_t(w_)); u16(uint16_t(h_));
    put("strf", 4); u32(kVideoFormat);
    u32(kVideoFormat); u32(uint32_t(w_)); u32(uint32_t(h_)); u16(1); u16(24); put("MJPG", 4);
    u32(uint32_t(w_) * uint32_t(h_) * 3); u32(0); u32(0); u32(0); u32(0);
    // Son
    put("LIST", 4); u32(kAudioList); put("strl", 4);
    put("strh", 4); u32(kStrhSize);
    put("auds", 4); u32(0);
    u32(0); u32(0); u32(0); u32(4); u32(rate_ * 4); u32(0); u32(samples_); u32(rate_ * 4 / 10); u32(0xFFFFFFFFu); u32(4);
    u16(0); u16(0); u16(0); u16(0);
    put("strf", 4); u32(kAudioFormat);
    u16(1); u16(2); u32(rate_); u32(rate_ * 4); u16(4); u16(16);
    put("LIST", 4); u32(4 + moviBytes_); put("movi", 4);
}

bool AviWriter::open(const std::string& path, int w, int h, uint32_t num, uint32_t den, uint32_t sampleRate) {
    close();
    if (w <= 0 || h <= 0 || w > 65535 || h > 65535 || !num || !den || !sampleRate) return false;
    f_ = neost::u8::fopen(path.c_str(), "wb");
    if (!f_) return false;
    ok_ = true;
    w_ = w; h_ = h; num_ = num; den_ = den; rate_ = sampleRate;
    frames_ = samples_ = largest_ = moviBytes_ = 0;
    bytes_ = 0;
    index_.clear();
    header();
    return ok_;
}

bool AviWriter::chunk(const char* id, const void* p, std::size_t n, bool key) {
    if (!f_ || n > 0x10000000u) return false;
    Entry e{};
    std::memcpy(e.id, id, 4);
    e.flags = key ? kKeyFrame : 0;
    e.offset = 4 + moviBytes_;                                    // compté depuis « movi »
    e.size = uint32_t(n);
    index_.push_back(e);
    put(id, 4);
    u32(uint32_t(n));
    put(p, n);
    if (n & 1) put("", 1);
    moviBytes_ += 8 + uint32_t(n) + uint32_t(n & 1);
    return ok_;
}

bool AviWriter::video(const uint8_t* jpeg, std::size_t n) {
    if (!chunk("00dc", jpeg, n, n != 0)) return false;
    ++frames_;
    largest_ = std::max(largest_, uint32_t(n));
    return true;
}

bool AviWriter::audio(const int16_t* stereo, std::size_t frames) {
    if (!frames) return isOpen();
    std::vector<uint8_t> le(frames * 4);
    for (std::size_t i = 0; i < frames * 2; ++i) {
        le[i * 2] = uint8_t(uint16_t(stereo[i]));
        le[i * 2 + 1] = uint8_t(uint16_t(stereo[i]) >> 8);
    }
    if (!chunk("01wb", le.data(), le.size(), true)) return false;
    samples_ += uint32_t(frames);
    return true;
}

bool AviWriter::close() {
    if (!f_) return false;
    put("idx1", 4);
    u32(uint32_t(index_.size()) * 16);
    for (const Entry& e : index_) { put(e.id, 4); u32(e.flags); u32(e.offset); u32(e.size); }
    const uint64_t total = bytes_;
    if (std::fseek(f_, 0, SEEK_SET) != 0) ok_ = false;
    else header();
    bytes_ = total;
    if (std::fclose(f_) != 0) ok_ = false;                        // disque plein : vu au vidage du tampon
    f_ = nullptr;
    index_.clear();
    return ok_;
}

}  // namespace neost
