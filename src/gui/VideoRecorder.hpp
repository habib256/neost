// =============================================================================
//  VideoRecorder — enregistre l'écran et le son de l'Atari dans un AVI (MJPEG, PCM).
//
//  L'horloge est le SON : chaque trame émulée apporte ses échantillons, et l'image due à cet instant. Une cadence qui
//  change en route (50, 60, 71 Hz) répète ou saute des images, le son ne glisse jamais. La compression vit dans son
//  propre fil ; s'il prend du retard, une image est répétée plutôt que l'émulation ralentie.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace neost {

class VideoRecorder {
public:
    ~VideoRecorder() { stop(); }
    // `path` sans extension : « .avi », puis « -2.avi » quand un fichier approche 2 Go.
    bool start(const std::string& path, int w, int h, double framesPerSecond, uint32_t sampleRate);
    // Une trame émulée : pixels 0xAARRGGBB, grossissement de l'affichage, son stéréo (nul = silence).
    void frame(const uint32_t* px, int w, int h, int sx, int sy, const float* stereo, int samples);
    bool        stop();                                      // vide la file ; faux si une écriture a échoué
    bool        recording() const { return thread_.joinable(); }
    bool        failed() const { return failed_.load(std::memory_order_relaxed); }
    double      seconds() const { return rate_ ? double(samples_) / rate_ : 0.0; }
    uint64_t    bytes() const { return bytes_.load(std::memory_order_relaxed); }
    long        repeated() const { return repeated_; }       // images remplacées faute de temps
    const std::string& file() const { return file_; }

private:
    struct Item { std::vector<uint32_t> px; int w = 0, h = 0, sx = 1, sy = 1, frames = 0; std::vector<int16_t> pcm; };
    void run();

    std::string base_, file_;
    int w_ = 0, h_ = 0;
    uint32_t num_ = 50000, den_ = 1000, rate_ = 48000;
    uint64_t samples_ = 0, framesDue_ = 0;
    long repeated_ = 0;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Item> queue_;
    bool quit_ = false;
    std::atomic<bool> failed_{false};
    std::atomic<uint64_t> bytes_{0};
};

}  // namespace neost
