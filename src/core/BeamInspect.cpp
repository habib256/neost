// BeamInspect — voir BeamInspect.hpp.
#include "core/BeamInspect.hpp"

#include <algorithm>
#include <cstdio>

#include "core/BreakList.hpp"
#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"

namespace neost::beaminspect {

bool pixelToBeam(const PixelMap& m, int x, int y, int& line, int& cycle) {
    if (!m.valid || x < 0 || y < 0 || x >= m.width || y >= m.height || m.pixelsPerCycle <= 0) return false;
    line = m.firstLine + (y - m.topRow);
    cycle = m.visFirstCycle + x / m.pixelsPerCycle;
    return line >= 0 && line < m.linesPerFrame && cycle >= 0 && cycle < m.cyclesPerLine;
}

bool beamToPixel(const PixelMap& m, int line, int cycle, float& x, float& y) {
    if (!m.valid) return false;
    x = float((cycle - m.visFirstCycle) * m.pixelsPerCycle);
    y = float(line - m.firstLine + m.topRow);
    return x >= 0.f && y >= 0.f && x < float(m.width) && y < float(m.height);
}

Borders bordersOf(const LineState& s, int line, const PixelMap& m) {
    Borders b;
    if (!s.known) return b;
    b.left = (s.borderMask & (glue::LEFT_OFF | glue::LEFT_OFF_MED | glue::LEFT_OFF_2_STE | glue::LEFT_OFF_2_STE_MED)) != 0;
    b.right = (s.borderMask & (glue::RIGHT_OFF | glue::RIGHT_OFF_FULL)) != 0;
    b.top = s.displayed && line < m.firstLine;
    b.bottom = s.displayed && line >= m.firstLine + m.displayLines;
    return b;
}

int fineScroll(const LineState& s) { return (s.known && (s.scrollSnap & 0x40)) ? int(s.scrollSnap & 0x0F) : -1; }

bool addressAt(const PixelMap& m, const LineState& s, const VideoLineFetch& f, int cycle, uint32_t& addr) {
    if (!m.valid || !s.known || f.bytes <= 0 || s.borderMask != 0 || fineScroll(s) > 0) return false;
    const int p = (cycle - m.deStartCycle) * m.pixelsPerCycle;
    if (p < 0 || cycle >= m.deEndCycle) return false;
    const int off = (p / 16) * m.bytesPer16Pixels;
    if (off >= f.bytes) return false;
    addr = f.base + uint32_t(off);
    return true;
}

std::vector<VideoWrite> sortedByCycle(const std::vector<VideoWrite>& w) {
    std::vector<VideoWrite> s(w);
    std::stable_sort(s.begin(), s.end(), [](const VideoWrite& a, const VideoWrite& b) { return a.frameCycle < b.frameCycle; });
    return s;
}

std::pair<std::size_t, std::size_t> writesInLine(const std::vector<VideoWrite>& sorted, int cyclesPerLine, int line) {
    if (cyclesPerLine <= 0 || line < 0) return {0, 0};
    const int64_t lo = int64_t(line) * cyclesPerLine, hi = lo + cyclesPerLine;
    auto a = std::lower_bound(sorted.begin(), sorted.end(), lo,
                              [](const VideoWrite& w, int64_t c) { return w.frameCycle < c; });
    auto b = std::lower_bound(a, sorted.end(), hi, [](const VideoWrite& w, int64_t c) { return w.frameCycle < c; });
    return {std::size_t(a - sorted.begin()), std::size_t(b - sorted.begin())};
}

std::array<uint16_t, 16> paletteAtLineStart(const std::array<uint16_t, 16>& frameStart,
                                            const std::vector<VideoWrite>& sorted, int cyclesPerLine, int line) {
    std::array<uint16_t, 16> p = frameStart;
    const int64_t until = int64_t(line) * cyclesPerLine;
    for (const VideoWrite& w : sorted) {
        if (w.frameCycle >= until) break;
        if (w.addr >= 0xFF8240 && w.addr < 0xFF8260) p[(w.addr - 0xFF8240) / 2] = w.value;
    }
    return p;
}

std::string registerName(uint32_t addr) {
    if (addr >= 0xFF8240 && addr < 0xFF8260) return "palette " + std::to_string((addr - 0xFF8240) / 2);
    switch (addr) {
        case 0xFF8201: return "video base hi";
        case 0xFF8203: return "video base mid";
        case 0xFF820D: return "video base lo";
        case 0xFF8205: case 0xFF8207: case 0xFF8209: return "video counter";
        case 0xFF820A: return "sync";
        case 0xFF820F: return "line width";
        case 0xFF8260: return "resolution";
        case 0xFF8261: return "shifter res";
        case 0xFF8264: case 0xFF8265: return "fine scroll";
        default: break;
    }
    char t[16];
    std::snprintf(t, sizeof t, "$%06X", unsigned(addr & 0xFFFFFF));
    return t;
}

Target targetAhead(const BeamPosition& now, int line, int cycle) {
    Target t;
    t.line = line;
    t.cycle = now.hasCycle ? cycle : 0;
    t.useCycle = now.hasCycle;
    t.frame = now.frames;
    const bool ahead = line > now.line || (line == now.line && now.hasCycle && cycle > now.cycle);
    if (!ahead) ++t.frame;
    return t;
}

Target nextLine(const BeamPosition& now) {
    if (now.line + 1 >= now.linesPerFrame) return nextVbl(now);
    Target t;
    t.frame = now.frames;
    t.line = now.line + 1;
    t.useCycle = now.hasCycle;
    return t;
}

Target nextFrame(const BeamPosition& now) {
    Target t;
    t.frame = now.frames + 1;
    t.line = now.line;
    t.cycle = now.hasCycle ? now.cycle : 0;
    t.useCycle = now.hasCycle;
    return t;
}

Target nextVbl(const BeamPosition& now) {
    Target t;
    t.frame = now.frames + 1;
    t.useCycle = now.hasCycle;
    return t;
}

bool reached(const BeamPosition& now, const Target& t) {
    if (now.frames != t.frame) return now.frames > t.frame;
    if (now.line != t.line) return now.line > t.line;
    return !t.useCycle || now.cycle >= t.cycle;
}

RunStop runToward(Machine& m, breaklist::List& list, const Target& t, int budget, int aw) {
    RunStop r;
    for (; budget > 0; --budget) {
        if (reached(m.beamPosition(), t)) { r.why = RunStop::Why::Reached; break; }
        if (m.parkedInInstruction()) { r.why = RunStop::Why::Parked; break; }
        m.stepInstruction(true);
        if (m.bus.dsp && m.dsp.breakHit()) { r.why = RunStop::Why::DspBreakpoint; break; }
        if (!m.cpu.breakpointHit()) continue;
        // Même décision que la boucle du bureau (AppLoop passBreak) : la liste compte,
        // évalue la condition d'une lecture ou d'une écriture, laisse passer N fois.
        const breaklist::Stop s = list.onStop(m.cpu, aw);
        if (s.resume) { m.cpu.clearBreakpointHit(); continue; }
        r.why = RunStop::Why::Breakpoint;
        r.reason = s.reason;
        break;
    }
    return r;
}

const char* runStopName(RunStop::Why w) {
    switch (w) {
        case RunStop::Why::None:          return "running";
        case RunStop::Why::Reached:       return "reached";
        case RunStop::Why::Parked:        return "the CPU is held by a blitter transfer (use Step frame)";
        case RunStop::Why::Breakpoint:    return "breakpoint";
        case RunStop::Why::DspBreakpoint: return "DSP breakpoint";
    }
    return "";
}

}  // namespace neost::beaminspect
