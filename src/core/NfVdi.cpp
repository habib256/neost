#include "NfVdi.hpp"
#include "NfArgs.hpp"
#include "StateArchive.hpp"

#include <algorithm>
#include <cstdlib>
#include <new>
#include <utility>

namespace {

// [D] ARAnyM src/natfeat/fvdidrv_nfapi.h:15-37 @ 657080f.
enum Function : uint32_t {
    GetVersion, GetPixel, PutPixel, Mouse, ExpandArea, FillArea, BlitArea, Line,
    FillPolygon, GetHwColor, SetColor, GetFbAddr, SetResolution, GetWidth,
    GetHeight, OpenWk, CloseWk, GetBpp, Event, TextArea
};
constexpr int kMaxDimension = 4096;
constexpr size_t kMaxPixels = 8 * 1024 * 1024;
constexpr unsigned kMaxPoints = 8192;
constexpr int kInvalidFunction = -32;
constexpr int kNoMemory = -39;

uint32_t decode(const uint8_t* bytes, unsigned count) {
    uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i) result = (result << 8) | bytes[i];
    return result;
}

bool read(NfArgs& a, uint64_t address, void* bytes, size_t count) {
    if (address + count <= uint64_t(UINT32_MAX) + 1 &&
        a.read(static_cast<uint32_t>(address), bytes, count)) return true;
    a.fault = true;
    return false;
}

uint32_t readValue(NfArgs& a, uint64_t address, unsigned count) {
    uint8_t bytes[4]{};
    return read(a, address, bytes, count) ? decode(bytes, count) : 0;
}

bool writeValue(NfArgs& a, uint64_t address, unsigned count, uint32_t value) {
    uint8_t bytes[4];
    for (unsigned i = 0; i < count; ++i) bytes[count - i - 1] = static_cast<uint8_t>(value >> (i * 8));
    if (address + count <= uint64_t(UINT32_MAX) + 1 &&
        a.write(static_cast<uint32_t>(address), bytes, count)) return true;
    a.fault = true;
    return false;
}

using Pattern = std::array<uint16_t, 16>;

bool getPattern(NfArgs& a, uint32_t address, Pattern& pattern) {
    uint8_t bytes[32];
    if (!address || !read(a, address, bytes, sizeof(bytes))) return false;
    for (unsigned i = 0; i < pattern.size(); ++i)
        pattern[i] = static_cast<uint16_t>(decode(bytes + i * 2, 2));
    return true;
}

uint32_t maskFor(int depth) {
    return depth == 32 ? UINT32_MAX : (1u << depth) - 1;
}

// [D] Formats MFDB et bit de pas Linux, nfvdi.h:35-53, nfvdi_soft.cpp:616-625
// @ 657080f. Le descripteur nul désigne la surface virtuelle.
struct Surface {
    std::vector<uint32_t>* pixels = nullptr;
    uint32_t address = 0;
    int width = 0, height = 0, depth = 0, pitch = 0;
    bool planar = false, standard = false;

    bool contains(int x, int y) const { return x >= 0 && x < width && y >= 0 && y < height; }

    unsigned bytesPerPixel() const { return (depth + 7) / 8; }

    uint64_t row(int y) const { return address + uint64_t(y) * pitch; }
    uint64_t planeWord(int x, int y, int plane) const {
        if (standard) return row(y) + uint64_t(plane) * pitch * height + (x / 16) * 2;
        return row(y) + ((x / 16) * depth + plane) * 2;
    }

    uint32_t get(NfArgs& a, int x, int y) const {
        if (!contains(x, y)) return 0;
        if (pixels) return (*pixels)[size_t(y) * width + x];
        if (!planar) return readValue(a, row(y) + x * bytesPerPixel(), bytesPerPixel());
        if (depth == 1) return (readValue(a, row(y) + x / 8, 1) >> (7 - (x & 7))) & 1;
        const uint32_t bit = 0x8000u >> (x & 15);
        uint32_t value = 0;
        for (int plane = 0; plane < depth; ++plane) {
            if (readValue(a, planeWord(x, y, plane), 2) & bit) value |= 1u << plane;
        }
        return value;
    }

    void put(NfArgs& a, int x, int y, uint32_t value) const {
        if (a.fault || !contains(x, y)) return;
        if (pixels) {
            (*pixels)[size_t(y) * width + x] = value & maskFor(depth);
        } else if (depth == 1) {
            const uint64_t addr = row(y) + x / 8;
            const uint32_t bit = 0x80u >> (x & 7);
            const uint32_t byte = readValue(a, addr, 1);
            if (!a.fault) writeValue(a, addr, 1, (byte & ~bit) | ((value & 1) ? bit : 0));
        } else if (planar) {
            const uint32_t bit = 0x8000u >> (x & 15);
            for (int plane = 0; plane < depth && !a.fault; ++plane) {
                const uint64_t addr = planeWord(x, y, plane);
                const uint32_t word = readValue(a, addr, 2);
                if (!a.fault) writeValue(a, addr, 2, (word & ~bit) | ((value & (1u << plane)) ? bit : 0));
            }
        } else {
            writeValue(a, row(y) + x * bytesPerPixel(), bytesPerPixel(), value);
        }
    }
};

Surface getSurface(NfArgs& a, uint64_t mfdb, const Surface& screen, bool expansionSource = false) {
    if (!mfdb) return screen;
    uint8_t bytes[14];
    if (!read(a, mfdb, bytes, sizeof(bytes))) return {};
    Surface s;
    s.address = decode(bytes, 4);
    if (!s.address) return screen;
    s.width = static_cast<int16_t>(decode(bytes + 4, 2));
    s.height = static_cast<int16_t>(decode(bytes + 6, 2));
    const int words = static_cast<int16_t>(decode(bytes + 8, 2));
    const auto flags = decode(bytes + 10, 2);
    s.depth = static_cast<int16_t>(decode(bytes + 12, 2));
    if (s.width <= 0 || s.height <= 0 || words <= 0 ||
        s.width > kMaxDimension || s.height > kMaxDimension ||
        size_t(s.width) * s.height > kMaxPixels) return {};
    if (s.depth != 1 && s.depth != 2 && s.depth != 4 && s.depth != 8 &&
        s.depth != 15 && s.depth != 16 && s.depth != 24 && s.depth != 32) return {};

    s.planar = s.depth < 15 && !(s.depth == 8 && (flags & 0x100));
    s.standard = s.planar && (flags & 1);
    const int storageBits = s.depth == 15 ? 16 : s.depth;
    // L'expansion alpha décrit son pas directement en mots, comme
    // l'expansion monochrome. Un MFDB chunky ordinaire le donne en groupes.
    const int pitchBits = s.standard || (expansionSource && s.depth == 8 && !s.planar) ? 1 : storageBits;
    s.pitch = words * pitchBits * 2;
    if (flags & 0x1000) s.pitch /= 2;
    if (s.planar) {
        const int rightWord = (s.width + 15) / 16;
        // La variante Linux aligne l'expansion monochrome à l'octet.
        const int rightByte = (flags & 0x1000) && s.depth == 1 ? (s.width + 7) / 8 :
            rightWord * 2 * (s.standard ? 1 : s.depth);
        if (rightByte > s.pitch) return {};
    } else if (s.width * static_cast<int>(s.bytesPerPixel()) > s.pitch) {
        return {};
    }
    return s;
}

Surface workstation(NfArgs& a, uint32_t vwk, const Surface& screen) {
    if ((vwk & ~1u) == 0) return screen;
    const auto wk = readValue(a, vwk & ~1u, 4);
    if (a.fault || wk == 0) return {};
    // [D] fVDI fvdi/include/types.inc:24,95,104-111 @ 5745449.
    // screen.type vaut zéro pour une station mémoire.
    const bool screenType = readValue(a, uint64_t(wk) + 4, 2) != 0;
    if (a.fault) return {};
    return getSurface(a, uint64_t(wk) + 24, screenType ? screen : Surface{});
}

struct Rect {
    int left, top, right, bottom; // Bornes droite et basse exclues.
    bool contains(int x, int y) const { return x >= left && x < right && y >= top && y < bottom; }
};

Rect clipRect(NfArgs& a, const Surface& dest, uint32_t address) {
    if (!address) return {0, 0, dest.width, dest.height};
    uint8_t bytes[16];
    if (!read(a, address, bytes, sizeof(bytes))) return {};
    const int left = static_cast<int16_t>(decode(bytes, 4));
    const int top = static_cast<int16_t>(decode(bytes + 4, 4));
    const int right = static_cast<int16_t>(decode(bytes + 8, 4));
    const int bottom = static_cast<int16_t>(decode(bytes + 12, 4));
    return {std::max(0, std::min(left, right)), std::max(0, std::min(top, bottom)),
            std::min(dest.width, std::max(left, right) + 1),
            std::min(dest.height, std::max(top, bottom) + 1)};
}

struct Ink {
    uint32_t foreground, background, mode;

    void draw(NfArgs& a, const Surface& dest, int x, int y, bool ink) const {
        switch (mode) {
        case 1: dest.put(a, x, y, ink ? foreground : background); break;
        case 2: if (ink) dest.put(a, x, y, foreground); break;
        case 3: if (ink) dest.put(a, x, y, ~dest.get(a, x, y)); break;
        case 4: if (!ink) dest.put(a, x, y, background); break;
        }
    }
};

int endAt(int start, int count, int limit) {
    return static_cast<int>(std::min<int64_t>(int64_t(start) + count, limit));
}

void fill(NfArgs& a, const Surface& dest, int x, int y, int w, int h,
          const Pattern& pattern, const Ink& ink) {
    if (w <= 0 || h <= 0) return;
    const int right = endAt(x, w, dest.width);
    const int bottom = endAt(y, h, dest.height);
    for (int row = std::max(y, 0); row < bottom && !a.fault; ++row) {
        const uint16_t bits = pattern[row & 15];
        for (int col = std::max(x, 0); col < right && !a.fault; ++col)
            ink.draw(a, dest, col, row, (bits & (1u << (col & 15))) != 0);
    }
}

struct Point { int x, y; };

bool readPoints(NfArgs& a, uint32_t address, unsigned count, std::vector<Point>& points) {
    if (!address || count > kMaxPoints) return false;
    std::vector<uint8_t> bytes(count * 4);
    if (count && !read(a, address, bytes.data(), bytes.size())) return false;
    points.reserve(count);
    for (unsigned i = 0; i < count; ++i)
        points.push_back({static_cast<int16_t>(decode(bytes.data() + i * 4, 2)),
                          static_cast<int16_t>(decode(bytes.data() + i * 4 + 2, 2))});
    return true;
}

bool readMoves(NfArgs& a, uint32_t address, unsigned count, std::vector<bool>& moves) {
    if (!count) return true;
    if (!address || count > kMaxPoints) return false;
    std::vector<uint8_t> bytes(count * 2);
    if (!read(a, address, bytes.data(), bytes.size())) return false;
    for (unsigned i = 0; i < count; ++i) {
        const int value = static_cast<int16_t>(decode(bytes.data() + i * 2, 2));
        if (value == -4 || value == -2) continue;
        const int point = (value + 4) / 2;
        if ((value & 1) || point < 1 || static_cast<size_t>(point) >= moves.size()) return false;
        moves[point] = true;
    }
    return true;
}

void line(NfArgs& a, const Surface& dest, Point from, Point to, const Rect& clip,
          uint16_t pattern, const Ink& ink, bool includeEnd) {
    if (std::max(from.x, to.x) < clip.left || std::min(from.x, to.x) >= clip.right ||
        std::max(from.y, to.y) < clip.top || std::min(from.y, to.y) >= clip.bottom) return;
    const int dx = std::abs(to.x - from.x), dy = -std::abs(to.y - from.y);
    const int sx = from.x < to.x ? 1 : -1, sy = from.y < to.y ? 1 : -1;
    int error = dx + dy;
    for (unsigned phase = 0; !a.fault; ++phase) {
        const bool atEnd = from.x == to.x && from.y == to.y;
        if ((!atEnd || includeEnd) && clip.contains(from.x, from.y))
            ink.draw(a, dest, from.x, from.y, (pattern & (1u << (phase & 15))) != 0);
        if (atEnd) break;
        const int twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            from.x += sx;
        }
        if (twice <= dx) {
            error += dx;
            from.y += sy;
        }
    }
}

uint32_t rasterOp(uint32_t mode, uint32_t src, uint32_t dst) {
    // Les quatre bits sélectionnent les mintermes (S,D) du VDI.
    return ((mode & 1) ? src & dst : 0) |
           ((mode & 2) ? src & ~dst : 0) |
           ((mode & 4) ? ~src & dst : 0) |
           ((mode & 8) ? ~src & ~dst : 0);
}

struct Transfer {
    int sx, sy, dx, dy, width, height;

    bool clip(const Surface& src, const Surface& dst) {
        if (width <= 0 || height <= 0) return false;
        const int64_t x0 = std::max({int64_t(0), -int64_t(sx), -int64_t(dx)});
        const int64_t y0 = std::max({int64_t(0), -int64_t(sy), -int64_t(dy)});
        const int64_t x1 = std::min({int64_t(width), int64_t(src.width) - sx, int64_t(dst.width) - dx});
        const int64_t y1 = std::min({int64_t(height), int64_t(src.height) - sy, int64_t(dst.height) - dy});
        if (x1 <= x0 || y1 <= y0) return false;
        sx = static_cast<int>(sx + x0);
        dx = static_cast<int>(dx + x0);
        sy = static_cast<int>(sy + y0);
        dy = static_cast<int>(dy + y0);
        width = static_cast<int>(x1 - x0);
        height = static_cast<int>(y1 - y0);
        return true;
    }
};

uint32_t mixRgb(uint32_t fg, uint32_t bg, uint32_t opacity) {
    uint32_t result = 0;
    for (unsigned shift = 0; shift < 24; shift += 8) {
        const auto f = (fg >> shift) & 255, b = (bg >> shift) & 255;
        result |= ((f * opacity + b * (255 - opacity) + 127) / 255) << shift;
    }
    return result;
}

int32_t transfer(NfArgs& a, uint32_t sub, const Surface& screen) {
    const uint32_t srcId = a[1], dstId = a[4];
    Transfer rect{static_cast<int32_t>(a[2]), static_cast<int32_t>(a[3]),
                  static_cast<int32_t>(a[5]), static_cast<int32_t>(a[6]),
                  static_cast<int32_t>(a[7]), static_cast<int32_t>(a[8])};
    const uint32_t mode = a[9];
    const bool expand = sub == ExpandArea;
    const Ink ink{expand ? a[10] : 0, expand ? a[11] : 0, mode};
    if (a.fault || (expand ? mode < 1 || mode > 4 : mode > 15)) return 0;
    const Surface src = getSurface(a, srcId, screen, expand);
    const Surface dst = getSurface(a, dstId, screen);
    if (!src.depth || !dst.depth) return 0;
    const bool alpha = expand && src.depth == 8 && !src.planar && dst.depth == 32;
    if (expand ? (src.depth != 1 && !alpha) : (src.depth != dst.depth)) return 0;
    if ((!expand && mode == 5) || !rect.clip(src, dst)) return 1;
    const size_t count = size_t(rect.width) * rect.height;
    if (count > kMaxPixels) return 0;

    // Un instantané couvre également les MFDB distincts qui se chevauchent.
    std::vector<uint32_t> source(count);
    for (int y = 0; y < rect.height && !a.fault; ++y) {
        for (int x = 0; x < rect.width && !a.fault; ++x)
            source[size_t(y) * rect.width + x] = src.get(a, rect.sx + x, rect.sy + y);
    }
    for (int y = 0; y < rect.height && !a.fault; ++y) {
        for (int x = 0; x < rect.width && !a.fault; ++x) {
            const uint32_t pixel = source[size_t(y) * rect.width + x];
            const int dx = rect.dx + x, dy = rect.dy + y;
            if (alpha) {
                const uint32_t bg = mode == 1 ? ink.background : dst.get(a, dx, dy);
                const uint32_t fg = mode == 3 ? ~bg : mode == 4 ? ink.background : ink.foreground;
                const uint32_t opacity = mode == 4 ? 255 - pixel : pixel;
                dst.put(a, dx, dy, mixRgb(fg, bg, opacity));
            } else if (expand) {
                ink.draw(a, dst, dx, dy, pixel != 0);
            } else {
                const uint32_t previous = mode == 3 ? 0 : dst.get(a, dx, dy);
                dst.put(a, dx, dy, rasterOp(mode, pixel, previous));
            }
        }
    }
    return a.fault ? 0 : 1;
}

uint32_t component(uint32_t value) {
    return (std::min(value, 1000u) * 255 + 500) / 1000;
}

uint32_t rgb(uint32_t r, uint32_t g, uint32_t b) {
    return component(r) << 16 | component(g) << 8 | component(b);
}

} // namespace

void NfVdi::serialize(StateArchive& ar) {
    int w = width_, h = height_, d = depth_;
    ar(w); ar(h); ar(d);
    if (ar.loading()) {
        if (!w && !h && !d) reset();
        else {
            const bool valid = w >= 64 && h >= 64 && w <= kMaxDimension && h <= kMaxDimension &&
                               size_t(w) * h <= kMaxPixels &&
                               (d == 8 || d == 15 || d == 16 || d == 24 || d == 32);
            ar.check(valid, "Invalid virtual screen dimensions");
            if (!valid) return;
            setResolution(w, h, d);
        }
        dirty_ = true;
    }
    ar(open_); ar(palette_);
    ar(cursor_.x); ar(cursor_.y); ar(cursor_.hotX); ar(cursor_.hotY);
    ar(cursor_.fg); ar(cursor_.bg); ar(cursor_.shown);
    ar(cursor_.mask); ar(cursor_.shape);
    if (!native_.empty()) ar.raw(native_.data(), native_.size() * sizeof(uint32_t));
}

void NfVdi::reset() {
    *this = NfVdi{};
}

int32_t NfVdi::setResolution(int width, int height, int depth) {
    // [D] Minima ARAnyM, nfvdi.cpp:369-415 @ 657080f.
    width = std::max(width, 64);
    height = std::max(height, 64);
    depth = std::max(depth, 8);
    if (depth != 8 && depth != 15 && depth != 16 && depth != 24 && depth != 32)
        return kInvalidFunction;
    if (width > kMaxDimension || height > kMaxDimension) return kNoMemory;
    const size_t count = size_t(width) * height;
    if (count > kMaxPixels) return kNoMemory;
    if (width == width_ && height == height_ && depth == depth_) return 0;

    std::vector<uint32_t> native(count), rendered(count);
    native_.swap(native);
    rendered_.swap(rendered);
    width_ = width;
    height_ = height;
    depth_ = depth;
    cursor_.shown = false;
    dirty_ = true;
    return 0;
}

uint32_t NfVdi::argb(uint32_t color) const {
    if (depth_ == 8) color = palette_[color & 255];
    if (depth_ == 15 || depth_ == 16) {
        const unsigned greenBits = depth_ == 15 ? 5 : 6;
        const unsigned greenMask = (1u << greenBits) - 1;
        const uint32_t r = ((color >> (greenBits + 5)) & 31) * 255 / 31;
        const uint32_t g = ((color >> 5) & greenMask) * 255 / greenMask;
        const uint32_t b = (color & 31) * 255 / 31;
        color = r << 16 | g << 8 | b;
    }
    return 0xff000000u | color;
}

const std::vector<uint32_t>& NfVdi::pixels() const {
    if (!dirty_) return rendered_;
    std::transform(native_.begin(), native_.end(), rendered_.begin(),
                   [this](uint32_t pixel) { return argb(pixel); });

    // Le curseur fait partie de l'image présentée, les lectures et blits
    // voient les pixels de la station de travail sous le pointeur.
    if (cursor_.shown) {
        for (int row = 0; row < 16; ++row) {
            const int64_t y = int64_t(cursor_.y) - cursor_.hotY + row;
            if (y < 0 || y >= height_) continue;
            for (int col = 0; col < 16; ++col) {
                const int64_t x = int64_t(cursor_.x) - cursor_.hotX + col;
                if (x < 0 || x >= width_) continue;
                const uint32_t bit = 0x8000u >> col;
                if (cursor_.shape[row] & bit)
                    rendered_[size_t(y) * width_ + x] = argb(cursor_.fg);
                else if (cursor_.mask[row] & bit)
                    rendered_[size_t(y) * width_ + x] = argb(cursor_.bg);
            }
        }
    }
    dirty_ = false;
    return rendered_;
}

int32_t NfVdi::mouse(NfArgs& a) {
    const int32_t x = static_cast<int32_t>(a[1]), y = static_cast<int32_t>(a[2]);
    const uint32_t mode = a[3];
    if (a.fault) return 0;
    if (mode > 7) {
        Cursor next = cursor_;
        const uint32_t shape = a[4];
        next.hotX = a[5] & 15;
        next.hotY = a[6] & 15;
        next.fg = a[7];
        next.bg = a[8];
        if (a.fault || !getPattern(a, mode, next.mask) || !getPattern(a, shape, next.shape))
            return 0;
        cursor_ = next;
    } else if (mode < 6) {
        cursor_.x = x;
        cursor_.y = y;
        cursor_.shown = mode == 0 || mode == 3 || mode == 4;
    }
    dirty_ = true;
    return 1;
}

int32_t NfVdi::call(uint32_t sub, NfArgs& a) {
    ++activity_.calls;
    if (sub == Mouse) ++activity_.mouse;
    if (sub == OpenWk) ++activity_.opens;
    if (sub == TextArea) ++activity_.texts;
    try {
        Surface screen;
        screen.pixels = &native_;
        screen.width = width_;
        screen.height = height_;
        screen.depth = depth_;

        switch (sub) {
        case GetVersion: return 0x14000960;
        case GetFbAddr: return 0;
        case GetWidth: return width_;
        case GetHeight: return height_;
        case GetBpp: return depth_;
        case OpenWk: open_ = true; return 1;
        case CloseWk: open_ = false; cursor_.shown = false; dirty_ = true; return 1;
        case SetResolution: {
            const auto width = static_cast<int32_t>(a[0]);
            const auto height = static_cast<int32_t>(a[1]);
            const auto depth = static_cast<int32_t>(a[2]);
            return a.fault ? 0 : setResolution(width, height, depth);
        }
        case GetHwColor: {
            const uint32_t index = a[0], red = a[1], green = a[2], blue = a[3], output = a[4];
            if (a.fault || !depth_) return kInvalidFunction;
            uint32_t color = rgb(red, green, blue);
            if (depth_ == 8) color = index & 0xffff;
            if (depth_ == 15)
                color = ((color >> 9) & 0x7c00u) | ((color >> 6) & 0x03e0u) | ((color >> 3) & 0x1fu);
            if (depth_ == 16)
                color = ((color >> 8) & 0xf800u) | ((color >> 5) & 0x07e0u) | ((color >> 3) & 0x1fu);
            writeValue(a, output, 4, color);
            return kInvalidFunction; // L'ABI renvoie la couleur par pointeur.
        }
        case SetColor: {
            const uint32_t index = a[0], red = a[1], green = a[2], blue = a[3];
            if (!a.fault && depth_ == 8 && index < palette_.size()) {
                // [D] Ordre VDI -> indices de pixels TOS, nfvdi_soft.cpp:38-40 @ 657080f.
                constexpr uint8_t indices[] = {0, 255, 1, 2, 4, 6, 3, 5, 7, 8, 9, 10, 12, 14, 11, 13};
                const unsigned pixel = index < 16 ? indices[index] : index == 255 ? 15 : index;
                palette_[pixel] = rgb(red, green, blue);
                dirty_ = true;
            }
            return kInvalidFunction;
        }
        case GetPixel:
        case PutPixel: {
            const uint32_t vwk = a[0], mfdb = a[1];
            const auto x = static_cast<int32_t>(a[2]), y = static_cast<int32_t>(a[3]);
            const uint32_t color = sub == PutPixel ? a[4] : 0;
            if (a.fault || (sub == PutPixel && (vwk & 1))) return 0;
            const auto surface = getSurface(a, mfdb, screen);
            if (sub == GetPixel) return static_cast<int32_t>(surface.get(a, x, y));
            if (surface.pixels) dirty_ = true;
            surface.put(a, x, y, color);
            return a.fault ? 0 : 1;
        }
        case Mouse: return mouse(a);
        case ExpandArea:
        case BlitArea:
            dirty_ = true;
            return transfer(a, sub, screen);
        case FillArea: {
            const uint32_t vwk = a[0], x = a[1], y = a[2];
            const auto width = static_cast<int32_t>(a[3]), height = static_cast<int32_t>(a[4]);
            const uint32_t patternId = a[5];
            const Ink ink{a[6], a[7], a[8]};
            if (a.fault) return 0;
            const auto dest = workstation(a, vwk, screen);
            Pattern pattern;
            if (!dest.depth || !getPattern(a, patternId, pattern)) return 0;
            if (dest.pixels) dirty_ = true;
            if (!(vwk & 1)) {
                fill(a, dest, static_cast<int32_t>(x), static_cast<int32_t>(y), width, height, pattern, ink);
            } else {
                const unsigned count = y >> 16;
                if ((y & 0xffff) != 0 || count > kMaxPoints || !x) return -1;
                std::vector<uint8_t> spans(count * 6);
                if (count && !read(a, x, spans.data(), spans.size())) return 0;
                for (unsigned i = 0; i < count && !a.fault; ++i) {
                    const uint8_t* span = spans.data() + i * 6;
                    const int row = static_cast<int16_t>(decode(span, 2));
                    const int left = static_cast<int16_t>(decode(span + 2, 2));
                    const int right = static_cast<int16_t>(decode(span + 4, 2));
                    fill(a, dest, left, row, right - left + 1, 1, pattern, ink);
                }
            }
            return a.fault ? 0 : 1;
        }
        case Line: {
            const uint32_t vwk = a[0], x1 = a[1], y1 = a[2], x2 = a[3], y2 = a[4];
            const auto pattern = static_cast<uint16_t>(a[5]);
            const Ink ink{a[6], a[7], a[8] & 0xffff};
            const uint32_t clipId = a[9];
            if (a.fault) return 0;
            const auto dest = workstation(a, vwk, screen);
            const auto clip = clipRect(a, dest, clipId);
            if (!dest.depth || a.fault) return 0;
            if (dest.pixels) dirty_ = true;
            if (!(vwk & 1)) {
                line(a, dest, {static_cast<int16_t>(x1), static_cast<int16_t>(y1)},
                     {static_cast<int16_t>(x2), static_cast<int16_t>(y2)}, clip, pattern, ink, true);
            } else {
                const unsigned type = y1 & 0xffff;
                const unsigned count = y1 >> 16;
                std::vector<Point> points;
                if (type > 1) return -1;
                if (!count) return 1;
                if (!readPoints(a, x1, std::max(2u, count), points)) return -1;
                std::vector<bool> moves(points.size());
                if (type == 1 && !readMoves(a, y2, x2 & 0xffff, moves)) return -1;
                for (unsigned i = 1; i < points.size() && !a.fault; ++i) {
                    if (moves[i]) continue;
                    const bool end = i + 1 == points.size() || moves[i + 1];
                    line(a, dest, points[i - 1], points[i], clip, pattern, ink, end);
                }
            }
            return a.fault ? 0 : 1;
        }
        case FillPolygon: {
            const uint32_t vwk = a[0], pointId = a[1], count = a[2], indexId = a[3], countMoves = a[4];
            const uint32_t patternId = a[5];
            const Ink ink{a[6], a[7], a[8]};
            const uint32_t clipId = a[10];
            if (a.fault) return 0;
            if (vwk & 1) return -1;
            const auto dest = workstation(a, vwk, screen);
            const auto clip = clipRect(a, dest, clipId);
            Pattern pattern;
            std::vector<Point> points;
            if (!dest.depth || a.fault || !getPattern(a, patternId, pattern) ||
                !readPoints(a, pointId, count, points)) return 0;
            if (points.size() < 3) return 1;
            std::vector<bool> moves(points.size());
            if (!readMoves(a, indexId, countMoves, moves)) return -1;
            if (dest.pixels) dirty_ = true;
            std::vector<int> crossing;
            crossing.reserve(points.size());
            for (int row = clip.top; row < clip.bottom && !a.fault; ++row) {
                crossing.clear();
                for (unsigned i = 0; i < points.size(); ++i) {
                    if (moves[i] || (i == 0 && countMoves)) continue;
                    Point p = points[i ? i - 1 : points.size() - 1], q = points[i];
                    if (p.y > q.y) std::swap(p, q);
                    if (row >= p.y && row < q.y)
                        crossing.push_back(p.x + int(int64_t(row - p.y) * (q.x - p.x) / (q.y - p.y)));
                }
                std::sort(crossing.begin(), crossing.end());
                for (unsigned i = 1; i < crossing.size() && !a.fault; i += 2) {
                    const int left = std::max(clip.left, crossing[i - 1]);
                    const int right = std::min(clip.right, crossing[i] + 1);
                    fill(a, dest, left, row, right - left, 1, pattern, ink);
                }
            }
            return a.fault ? 0 : 1;
        }
        case Event: {
            const uint32_t output = a[0];
            if (a.fault || !output) return 0; // Souris et VBL fournis par les puces Atari.
            if (output != 1 && !writeValue(a, output, 4, 0)) return 0;
            return 1;
        }
        case TextArea:
            return 0; // fVDI développe les glyphes puis appelle ExpandArea.
        default: return kInvalidFunction;
        }
    } catch (const std::bad_alloc&) {
        return kNoMemory;
    }
}
