#pragma once

#include <array>
#include <cstdint>
#include <vector>

class StateArchive;

// Adaptateur VME Nova avec ET4000AX, 1 Mio et RAMDAC HiColor.
class Nova {
public:
    bool enabled() const { return !vram_.empty(); }
    void setEnabled(bool enabled);
    void reset(bool cold);
    void serialize(StateArchive& ar, bool withLatches);

    static constexpr uint32_t kVramSize = 1u << 20;
    uint8_t readMemory(uint32_t offset);
    uint8_t peekMemory(uint32_t offset) const;
    void writeMemory(uint32_t offset, uint8_t value);
    uint8_t readPort(uint32_t port, int64_t busClock);
    void writePort(uint32_t port, uint8_t value);
    bool wideIo() const { return (regs_.crtc[0x36] & 0x80) != 0; }
    bool render(std::vector<uint32_t>& pixels, int& width, int& height) const;

private:
    uint32_t memoryOffset(uint32_t offset, bool write) const;
    bool packed() const;
    bool planarAccess() const;
    uint8_t readPlanes(const std::array<uint8_t, 4>& planes) const;
    // [B] Tseng ET4000 Data Book (1990), § 4, « KEY », p. 102 (PDF 103) : 03h dans 3BF, puis A0h
    // dans 3D8 (ou 3B8).
    bool unlocked() const { return regs_.key == 3 && regs_.modeControl == 0xA0; }
    uint8_t attributeColor(uint8_t index) const;
    struct Geometry { unsigned width = 0, height = 0, stride = 0, start = 0; bool hiColor = false, planar = false; };
    bool geometry(Geometry& g) const;              // faux : aucune image affichable
    uint8_t planarColor(unsigned line, unsigned x) const;
    uint8_t outputColor(unsigned point, unsigned row) const;

    struct Registers {
        std::array<uint8_t, 0x40> crtc{};
        std::array<uint8_t, 8> seq{};
        std::array<uint8_t, 16> gdc{};
        std::array<uint8_t, 0x20> attr{};
        std::array<uint8_t, 768> palette{};
        std::array<uint8_t, 4> latches{};
        uint8_t crtcIndex = 0, seqIndex = 0, gdcIndex = 0, attrIndex = 0;
        uint8_t misc = 0, subsystem = 0, feature = 0;
        uint8_t key = 0, modeControl = 0, segment = 0;
        uint8_t pelMask = 0xFF, dacCommand = 0, dacMaskReads = 0;
        uint16_t dacRead = 0, dacWrite = 0;
        bool attrData = false, dacReading = false;
    } regs_;
    std::vector<uint8_t> vram_;
};
