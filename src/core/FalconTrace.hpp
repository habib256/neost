#pragma once

#include <array>
#include <cstdint>
#include <cstdio>

namespace neost {

// Diagnostic facultatif, hors état et sans horloge hôte. Une empreinte par
// puce et par trame, dans l'ordre des événements observés, indépendamment du
// nombre de trames que le frontal exécute entre deux présentations.
class FalconTrace {
public:
    enum Channel { Videl, Dma, Dsp, Pixels, Channels };
    enum Kind { RegisterWrite = 0, DspHostRead = 0, DspHostWrite = 1,
                DmaRead = 1, DmaRecord = 2, DspReceive = 2, DspTransmit = 3, Framebuffer = 0 };
    void configure(unsigned frames, unsigned detail = 0) {
        limit_ = frames;
        detail_ = detail;
        restart();
    }
    void restart() { frame_ = 0; active_ = false; }
    void begin(int64_t start) {
        active_ = frame_ < limit_;
        if (!active_) return;
        start_ = start;
        lanes_ = {};
    }
    bool active() const { return active_; }
    void event(Channel channel, unsigned kind, int64_t date, uint32_t a, uint32_t b) {
        if (!active_) return;
        auto& lane = lanes_[channel];
        const int64_t cycle = date - start_;
        auto add = [&](uint32_t value) {
            lane.hash = (lane.hash ^ value) * 1099511628211ull;
        };
        add(kind);
        add(uint32_t(cycle));
        add(uint32_t(uint64_t(cycle) >> 32));
        add(a);
        add(b);
        ++lane.count;
        if (frame_ + 1 == detail_)
            std::printf("falcon-event %u %s %u %lld %u %08x %08x\n", frame_ + 1,
                        names_[channel], lane.count, static_cast<long long>(cycle), kind, a, b);
    }
    void finish(int64_t end) {
        if (!active_) return;
        active_ = false;
        ++frame_;
        std::printf("falcon-trace %u %lld videl=%u:%016llx dma=%u:%016llx dsp=%u:%016llx pixels=%u:%016llx\n",
                    frame_, static_cast<long long>(end - start_),
                    lanes_[Videl].count, static_cast<unsigned long long>(lanes_[Videl].hash),
                    lanes_[Dma].count, static_cast<unsigned long long>(lanes_[Dma].hash),
                    lanes_[Dsp].count, static_cast<unsigned long long>(lanes_[Dsp].hash),
                    lanes_[Pixels].count, static_cast<unsigned long long>(lanes_[Pixels].hash));
    }

private:
    struct Lane { uint64_t hash = 14695981039346656037ull; unsigned count = 0; };
    static constexpr const char* names_[] = {"videl", "dma", "dsp", "pixels"};
    std::array<Lane, Channels> lanes_{};
    int64_t start_ = 0;
    unsigned limit_ = 0, detail_ = 0, frame_ = 0;
    bool active_ = false;
};

} // namespace neost
