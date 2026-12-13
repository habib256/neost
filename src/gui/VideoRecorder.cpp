// Voir VideoRecorder.hpp.
#include "gui/VideoRecorder.hpp"

#include <algorithm>
#include <cmath>

#include "util/AviWriter.hpp"

// Codeur JPEG : stb_image_write v1.19 (extern/stb, domaine public), en statique.
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#include "stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace neost {
namespace {
constexpr std::size_t kQueue = 25;                  // une demi-seconde de retard, au plus
constexpr uint64_t    kPart = 1900000000u;          // AVI 1.0 : tailles sur 32 bits, lecteurs limités à 2 Go
constexpr int         kQuality = 92;                // au-delà de 90, stb garde la couleur à pleine résolution
}  // namespace

bool VideoRecorder::start(const std::string& path, int w, int h, double framesPerSecond, uint32_t sampleRate) {
    stop();
    if (w <= 0 || h <= 0 || framesPerSecond < 1.0 || framesPerSecond > 200.0 || !sampleRate) return false;
    base_ = path;
    file_ = path + ".avi";
    w_ = w; h_ = h;
    num_ = uint32_t(std::lround(framesPerSecond * 1000.0));
    rate_ = sampleRate;
    samples_ = framesDue_ = 0;
    repeated_ = 0;
    quit_ = false;
    failed_ = false;
    bytes_ = 0;
    queue_.clear();
    AviWriter probe;                                // le dossier accepte-t-il le fichier ? Réponse tout de suite
    if (!probe.open(file_, w_, h_, num_, den_, rate_) || !probe.close()) return false;
    thread_ = std::thread([this] { run(); });
    return true;
}

void VideoRecorder::frame(const uint32_t* px, int w, int h, int sx, int sy, const float* stereo, int samples) {
    if (!recording() || !px || w <= 0 || h <= 0 || samples <= 0) return;
    Item it;
    it.pcm.resize(std::size_t(samples) * 2);
    if (stereo)
        for (std::size_t i = 0; i < it.pcm.size(); ++i)
            it.pcm[i] = int16_t(std::lround(std::clamp(stereo[i], -1.0f, 1.0f) * 32767.0f));
    samples_ += uint64_t(samples);
    const uint64_t due = samples_ * num_ / (uint64_t(den_) * rate_);
    it.frames = int(due - framesDue_);
    framesDue_ = due;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (it.frames > 0) {
            if (queue_.size() < kQueue) {
                it.px.assign(px, px + std::size_t(w) * std::size_t(h));
                it.w = w; it.h = h; it.sx = std::max(1, sx); it.sy = std::max(1, sy);
            } else ++repeated_;                     // le son passe toujours, l'image est répétée
        }
        queue_.push_back(std::move(it));
    }
    wake_.notify_one();
}

bool VideoRecorder::stop() {
    if (!thread_.joinable()) return true;
    { std::lock_guard<std::mutex> lock(mutex_); quit_ = true; }
    wake_.notify_one();
    thread_.join();
    return !failed();
}

void VideoRecorder::run() {
    AviWriter avi;
    int part = 1;
    uint64_t done = 0;
    if (!avi.open(file_, w_, h_, num_, den_, rate_)) failed_ = true;
    std::vector<uint8_t> rgb(std::size_t(w_) * std::size_t(h_) * 3), jpeg;
    std::vector<int> mapX(std::size_t(w_), -1);
    for (;;) {
        Item it;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return quit_ || !queue_.empty(); });
            if (queue_.empty()) break;
            it = std::move(queue_.front());
            queue_.pop_front();
        }
        if (failed()) continue;
        bool ok = avi.audio(it.pcm.data(), it.pcm.size() / 2);
        if (!it.px.empty()) {
            // Une trame d'une autre taille (changement de mode) garde ses proportions dans le cadre du départ.
            const int fw = it.w * it.sx, fh = it.h * it.sy;
            const double k = std::min(double(w_) / fw, double(h_) / fh);
            const int dw = std::min(w_, int(std::lround(fw * k))), dh = std::min(h_, int(std::lround(fh * k)));
            const int ox = (w_ - dw) / 2, oy = (h_ - dh) / 2;
            std::fill(rgb.begin(), rgb.end(), uint8_t(0));
            for (int x = 0; x < dw; ++x) mapX[std::size_t(x)] = std::min(it.w - 1, int((x + 0.5) / k / it.sx));
            for (int y = 0; y < dh; ++y) {
                const uint32_t* line = it.px.data() + std::size_t(std::min(it.h - 1, int((y + 0.5) / k / it.sy))) * std::size_t(it.w);
                uint8_t* out = rgb.data() + (std::size_t(y + oy) * std::size_t(w_) + std::size_t(ox)) * 3;
                for (int x = 0; x < dw; ++x, out += 3) {
                    const uint32_t p = line[mapX[std::size_t(x)]];
                    out[0] = uint8_t(p >> 16); out[1] = uint8_t(p >> 8); out[2] = uint8_t(p);
                }
            }
            jpeg.clear();
            stbi_write_jpg_to_func([](void* to, void* data, int n) {
                auto& v = *static_cast<std::vector<uint8_t>*>(to);
                const auto* p = static_cast<const uint8_t*>(data);
                v.insert(v.end(), p, p + n);
            }, &jpeg, w_, h_, 3, rgb.data(), kQuality);
            ok = ok && !jpeg.empty() && avi.video(jpeg.data(), jpeg.size());
            --it.frames;
        }
        for (; ok && it.frames > 0; --it.frames) ok = avi.video(nullptr, 0);
        if (ok && avi.bytes() > kPart) {
            done += avi.bytes();
            ok = avi.close() && avi.open(base_ + "-" + std::to_string(++part) + ".avi", w_, h_, num_, den_, rate_);
            // Un fichier commence par une vraie image, pas par une répétition.
            if (ok && !jpeg.empty()) ok = avi.video(jpeg.data(), jpeg.size());
        }
        bytes_ = done + avi.bytes();
        if (!ok) failed_ = true;
    }
    if (avi.isOpen() && !avi.close()) failed_ = true;
}

}  // namespace neost
