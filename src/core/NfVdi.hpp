#pragma once

#include <array>
#include <cstdint>
#include <vector>

struct NfArgs;
class StateArchive;

// Surface virtuelle du pilote NatFeat fVDI, indépendante du Shifter et du VIDEL.
class NfVdi {
public:
    int32_t call(uint32_t sub, NfArgs& a);
    void reset();
    void serialize(StateArchive& ar);
    bool active() const { return open_ && !native_.empty(); }
    int width() const { return width_; }
    int height() const { return height_; }
    const std::vector<uint32_t>& pixels() const;

private:
    int32_t setResolution(int width, int height, int depth);
    int32_t mouse(NfArgs& a);
    uint32_t argb(uint32_t native) const;

    int width_ = 0;
    int height_ = 0;
    int depth_ = 0;
    bool open_ = false;
    std::array<uint32_t, 256> palette_{};
    std::vector<uint32_t> native_;
    mutable std::vector<uint32_t> rendered_;
    mutable bool dirty_ = true;

    struct Cursor {
        int x = 0, y = 0, hotX = 0, hotY = 0;
        uint32_t fg = 0, bg = 0;
        bool shown = false;
        std::array<uint16_t, 16> mask{}, shape{};
    } cursor_;
};
