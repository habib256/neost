// PaintModel — voir PaintModel.hpp.
#include "core/PaintModel.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/MachineType.hpp"

namespace neost::paint {

Surface makeSurface(uint32_t base, int planes, int strideBytes, int height, uint32_t addrMask) {
    Surface s;
    s.planes = planes == 1 || planes == 2 || planes == 8 || planes == 16 ? planes : 4;
    s.base = base & addrMask & ~1u;
    s.strideBytes = std::max(0, strideBytes);
    s.width = s.planes == 16 ? s.strideBytes / 2 : s.strideBytes / (2 * s.planes) * 16;
    s.height = std::max(0, height);
    s.addrMask = addrMask;
    return s;
}

unsigned colorCount(int planes) { return planes >= 16 ? 65536u : 1u << planes; }

uint32_t wordAddress(const Surface& s, int x, int y) {
    const uint32_t row = s.base + uint32_t(y) * uint32_t(s.strideBytes);
    const uint32_t col = s.planes == 16 ? uint32_t(2 * x) : uint32_t(x >> 4) * uint32_t(2 * s.planes);
    return (row + col) & s.addrMask;
}

void Stroke::note(uint32_t addr, uint8_t before, uint8_t after) {
    const auto [it, fresh] = slot_.try_emplace(addr, edits.size());
    if (fresh) edits.push_back({addr, before, after});
    else edits[it->second].after = after;
}

void Stroke::finish() {
    edits.erase(std::remove_if(edits.begin(), edits.end(), [](const ByteEdit& e) { return e.before == e.after; }),
                edits.end());
    slot_.clear();
}

std::vector<Point> linePoints(int x0, int y0, int x1, int y1) {
    std::vector<Point> out;
    const int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    out.reserve(std::size_t(std::max(dx, -dy)) + 1);
    int err = dx + dy;
    for (;;) {
        out.push_back({x0, y0});
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    return out;
}

std::vector<Span> ellipseSpans(Point a, Point b, bool filled, int top, int bottom) {
    const int left = std::min(a.x, b.x), right = std::max(a.x, b.x);
    const int y0 = std::min(a.y, b.y), y1 = std::max(a.y, b.y);
    const double rx = (double(right) - left) / 2, ry = (double(y1) - y0) / 2;
    auto inset = [&](int y) {
        if (ry == 0) return 0;
        const double dy = (y - (y0 + ry)) / ry;
        // Arrondi symétrique, en gardant au moins les pixels du centre.
        const double edge = rx * (1 - std::sqrt(std::max(0.0, 1 - dy * dy)));
        return int(std::min(std::floor(rx), edge + 0.5));
    };
    std::vector<Span> spans;
    for (int y = std::max(y0, top); y <= std::min(y1, bottom); ++y) {
        const int edge = inset(y);
        if (filled || y == y0 || y == y1) {
            spans.push_back({left + edge, right - edge, y});
            continue;
        }
        // La bordure comprend tout pixel qui a un voisin extérieur à l'ellipse.
        const int inner = std::max({edge + 1, inset(y - 1), inset(y + 1)});
        if (inner > rx) spans.push_back({left + edge, right - edge, y});
        else {
            spans.push_back({left + edge, left + inner - 1, y});
            spans.push_back({right - inner + 1, right - edge, y});
        }
    }
    return spans;
}

// ---- Canvas ------------------------------------------------------------------------------

void Canvas::writeBits(uint32_t addr, uint8_t mask, uint8_t bits) {
    uint8_t b = 0;
    if (!mem_.read(addr, b)) { stroke_.refuse(addr); return; }
    const uint8_t nb = uint8_t((b & ~mask) | (bits & mask));
    if (nb == b) return;
    if (!mem_.write(addr, nb)) { stroke_.refuse(addr); return; }
    stroke_.note(addr, b, nb);
}

int Canvas::pixel(int x, int y) const {
    if (x < 0 || y < 0 || x >= s_.width || y >= s_.height) return -1;
    const uint32_t a = wordAddress(s_, x, y);
    uint8_t hi = 0, lo = 0;
    if (s_.planes == 16) {
        if (!mem_.read(a, hi) || !mem_.read((a + 1) & s_.addrMask, lo)) return -1;
        return int(hi) << 8 | lo;
    }
    const int bit = 15 - (x & 15);
    const uint32_t off = bit >= 8 ? 0 : 1;
    const uint8_t mask = uint8_t(1u << (bit & 7));
    int idx = 0;
    for (int k = 0; k < s_.planes; ++k) {
        uint8_t b = 0;
        if (!mem_.read((a + uint32_t(2 * k) + off) & s_.addrMask, b)) return -1;
        if (b & mask) idx |= 1 << k;
    }
    return idx;
}

void Canvas::setPixel(int x, int y, unsigned color) {
    if (x < 0 || y < 0 || x >= s_.width || y >= s_.height) return;
    const uint32_t a = wordAddress(s_, x, y);
    if (s_.planes == 16) {
        writeBits(a, 0xFF, uint8_t(color >> 8));
        writeBits((a + 1) & s_.addrMask, 0xFF, uint8_t(color));
        return;
    }
    const int bit = 15 - (x & 15);
    const uint32_t off = bit >= 8 ? 0 : 1;
    const uint8_t mask = uint8_t(1u << (bit & 7));
    for (int k = 0; k < s_.planes; ++k)
        writeBits((a + uint32_t(2 * k) + off) & s_.addrMask, mask, (color >> k) & 1 ? mask : 0);
}

void Canvas::brush(int x, int y, int size, unsigned color) {
    size = std::clamp(size, 1, 64);
    const int x0 = x - (size - 1) / 2, y0 = y - (size - 1) / 2;
    for (int j = 0; j < size; ++j)
        for (int i = 0; i < size; ++i) setPixel(x0 + i, y0 + j, color);
}

void Canvas::line(int x0, int y0, int x1, int y1, int size, unsigned color) {
    for (const Point& p : linePoints(x0, y0, x1, y1)) brush(p.x, p.y, size, color);
}

void Canvas::paintSpan(int left, int right, int y, unsigned color, const Pattern& pattern) {
    if (y < 0 || y >= s_.height) return;
    for (int x = std::max(left, 0); x <= std::min(right, s_.width - 1); ++x)
        if (pattern.covers(x, y)) setPixel(x, y, color);
}

void Canvas::rect(int x0, int y0, int x1, int y1, bool filled, int size, unsigned color, const Pattern& pattern) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    if (filled) {
        // Découpé d'abord : un rectangle tiré loin hors de l'image ne coûte que l'image.
        for (int y = std::max(y0, 0); y <= std::min(y1, s_.height - 1); ++y)
            paintSpan(x0, x1, y, color, pattern);
        return;
    }
    line(x0, y0, x1, y0, size, color);
    line(x0, y1, x1, y1, size, color);
    line(x0, y0, x0, y1, size, color);
    line(x1, y0, x1, y1, size, color);
}

void Canvas::ellipse(Point a, Point b, bool filled, int size, unsigned color, const Pattern& pattern) {
    size = std::clamp(size, 1, 64);
    const int before = filled ? 0 : (size - 1) / 2;
    const int after = filled ? 0 : size - 1 - before;
    for (const Span& row : ellipseSpans(a, b, filled, -after, s_.height - 1 + before))
        for (int y = row.y - before; y <= row.y + after; ++y)
            paintSpan(row.left - before, row.right + after, y, color, filled ? pattern : kSolidPattern);
}

PixelBlock Canvas::copy(Point a, Point b) const {
    const int left = std::max(0, std::min(a.x, b.x)), right = std::min(s_.width - 1, std::max(a.x, b.x));
    const int top = std::max(0, std::min(a.y, b.y)), bottom = std::min(s_.height - 1, std::max(a.y, b.y));
    if (left > right || top > bottom) return {};
    PixelBlock block{right - left + 1, bottom - top + 1, {}};
    block.pixels.reserve(std::size_t(block.width) * block.height);
    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x) block.pixels.push_back(pixel(x, y));
    return block;
}

void Canvas::paste(Point at, const PixelBlock& source) {
    if (source.empty()) return;
    const int left = std::max(0, at.x), top = std::max(0, at.y);
    const int64_t right = std::min<int64_t>(s_.width, int64_t(at.x) + source.width);
    const int64_t bottom = std::min<int64_t>(s_.height, int64_t(at.y) + source.height);
    const unsigned colorMask = colorCount(s_.planes) - 1;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            const int color = source.pixels[std::size_t(y - at.y) * source.width + (x - at.x)];
            if (color >= 0) setPixel(x, y, unsigned(color) & colorMask);
        }
    }
}

int Canvas::fill(int x, int y, unsigned color, const Pattern& pattern) {
    const int target = pixel(x, y);
    if (target < 0 || unsigned(target) == color) return 0;
    const int w = s_.width, h = s_.height;
    // Une visite par pixel : une écriture refusée (ROM, trou) laisse la couleur visée
    // en place, et sans cette marque la diffusion repasserait sans fin.
    std::vector<uint8_t> seen(std::size_t(w) * std::size_t(h), 0);
    auto open = [&](int px, int py) { return !seen[std::size_t(py) * w + px] && pixel(px, py) == target; };
    std::vector<Point> stack{{x, y}};
    int painted = 0;
    while (!stack.empty()) {
        const Point p = stack.back();
        stack.pop_back();
        if (!open(p.x, p.y)) continue;
        int l = p.x, r = p.x;
        while (l > 0 && open(l - 1, p.y)) --l;
        while (r + 1 < w && open(r + 1, p.y)) ++r;
        for (int i = l; i <= r; ++i) {
            seen[std::size_t(p.y) * w + i] = 1;
            if (pattern.covers(i, p.y)) {
                setPixel(i, p.y, color);
                ++painted;
            }
        }
        // Lignes voisines : un départ par segment encore ouvert.
        for (const int ny : {p.y - 1, p.y + 1}) {
            if (ny < 0 || ny >= h) continue;
            bool run = false;
            for (int i = l; i <= r; ++i) {
                const bool o = open(i, ny);
                if (o && !run) stack.push_back({i, ny});
                run = o;
            }
        }
    }
    return painted;
}

// ---- History -----------------------------------------------------------------------------

void History::push(Stroke&& s) {
    s.finish();
    if (s.empty()) return;
    for (const Stroke& u : undone_) edits_ -= u.edits.size();
    undone_.clear();
    edits_ += s.edits.size();
    done_.push_back(std::move(s));
    trim();
}

void History::trim() {
    while (!done_.empty() && (done_.size() > maxStrokes_ || edits_ > maxEdits_)) {
        edits_ -= done_.front().edits.size();
        done_.pop_front();
    }
}

History::Result History::revert(Memory& mem, const Stroke& s) {
    Result r;
    for (auto it = s.edits.rbegin(); it != s.edits.rend(); ++it) {
        uint8_t cur = 0;
        if (!mem.read(it->addr, cur)) { ++r.kept; continue; }
        if (cur == it->after) {
            if (mem.write(it->addr, it->before)) ++r.restored; else ++r.kept;
        } else if (cur != it->before) {
            ++r.kept;                       // la machine l'a changé depuis : il reste tel quel
        }
    }
    r.palette = s.palette;
    r.done = true;
    return r;
}

History::Result History::undo(Memory& mem) {
    if (done_.empty()) return {};
    Stroke s = std::move(done_.back());
    done_.pop_back();
    const Result r = revert(mem, s);
    undone_.push_back(std::move(s));
    return r;
}

History::Result History::redo(Memory& mem) {
    if (undone_.empty()) return {};
    Stroke s = std::move(undone_.back());
    undone_.pop_back();
    Result r;
    for (const ByteEdit& e : s.edits) {
        uint8_t cur = 0;
        if (!mem.read(e.addr, cur)) { ++r.kept; continue; }
        if (cur == e.before) {
            if (mem.write(e.addr, e.after)) ++r.restored; else ++r.kept;
        } else if (cur != e.after) {
            ++r.kept;
        }
    }
    r.palette = s.palette;
    r.done = true;
    done_.push_back(std::move(s));
    return r;
}

// ---- BusMemory ---------------------------------------------------------------------------

bool BusMemory::read(uint32_t addr, uint8_t& v) const { return bus_.peekMapped8(addr, v); }

bool BusMemory::write(uint32_t addr, uint8_t v) {
    if (!bus_.pokeRam8(addr, v)) return false;
    if (!flushed_) {
        flushed_ = true;
        if (machineHas68030(bus_.machine)) { if (cpu_) cpu_->flush030Caches(); }
        else bus_.megaSteCacheFlushIfEnabled();
    }
    return true;
}

}  // namespace neost::paint
