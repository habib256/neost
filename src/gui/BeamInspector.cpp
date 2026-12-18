// =============================================================================
//  BeamInspector.cpp — fenêtre « Beam inspector » : l'image de la trame telle que
//  NeoST l'affiche, le faisceau en croix, ce qu'il y a sous le pointeur, et ligne par
//  ligne ce que la GLUE et le Shifter en ont fait (bordures, palette, défilement fin,
//  écritures datées avec leur PC).
//
//  La fenêtre OBSERVE. Le journal des écritures (core/VideoWriteLog.hpp) n'est attaché au
//  Shifter que fenêtre ouverte (AppLoop.cpp, runDueFrames) ; « Run to this beam
//  position », « Next line/frame/VBL » avancent la machine à l'arrêt par pas
//  d'instruction (Machine::stepInstruction, le chemin du pas à pas du débogueur).
//  Logique pure : core/BeamInspect.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/BeamInspector.hpp"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <string>
#include <vector>

#include "imgui.h"

#include "core/BeamInspect.hpp"
#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::OVERSCAN_MED_RES
#include "gui/App.hpp"
#include "gui/DebugWindows.hpp"
#include "gui/StScreenView.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "util/Log.hpp"

namespace bi = neost::beaminspect;

namespace {

ImVec4 stColour(uint16_t c) {
    const uint32_t argb = Shifter::stColorToArgb(c);
    return ImVec4(float((argb >> 16) & 0xFF) / 255.f, float((argb >> 8) & 0xFF) / 255.f, float(argb & 0xFF) / 255.f, 1.f);
}

const char* resName(int ppc) { return ppc == 4 ? "high" : ppc == 2 ? "med" : "low"; }

// Croix en deux tons : un trait sombre large sous un trait clair fin, lisible sur toute palette.
void crosshair(ImDrawList* dl, ImVec2 o, ImVec2 size, ImVec2 p) {
    const ImU32 dark = IM_COL32(0, 0, 0, 230), light = IM_COL32(255, 255, 255, 255);
    dl->AddLine(ImVec2(o.x, p.y), ImVec2(o.x + size.x, p.y), dark, 3.f);
    dl->AddLine(ImVec2(p.x, o.y), ImVec2(p.x, o.y + size.y), dark, 3.f);
    dl->AddLine(ImVec2(o.x, p.y), ImVec2(o.x + size.x, p.y), light, 1.f);
    dl->AddLine(ImVec2(p.x, o.y), ImVec2(p.x, o.y + size.y), light, 1.f);
    dl->AddCircle(p, 6.f, dark, 0, 3.f);
    dl->AddCircle(p, 6.f, IM_COL32(255, 60, 60, 255), 0, 1.5f);
}

void startRun(App& A, const bi::Target& t, const char* what) {
    A.dbgPaused = true;            // à l'arrêt d'abord : on avance par pas d'instruction
    A.beamRun = t;
    // Comme « Continue » : le point d'arrêt où la machine est arrêtée passe une fois.
    if (A.machine) {
        A.machine->cpu.clearBreakpointHit();
        if (A.machine->bus.dsp) A.machine->dsp.resumeFromBreak();
    }
    if (neost::log::verbose())
        std::fprintf(stderr, "[beam] %s -> frame %" PRIu64 " line %d cycle %d\n", what, t.frame, t.line, t.cycle);
}

}  // namespace

void beamRunStep(App& A, Machine& m) {
    if (!A.beamRun || !A.dbgPaused) { A.beamRun.reset(); return; }
    // Une trame dure au plus ~40 000 instructions à 4 cycles ; la course reprend à la trame
    // suivante de l'interface si le budget est épuisé. Les points d'arrêt de la liste
    // unique sont traités comme en exécution continue (bi::runToward).
    const int aw = m.bus.addressMask() > 0xFFFFFFu ? 8 : 6;
    const bi::RunStop r = bi::runToward(m, A.breaks, *A.beamRun, 250000, aw);
    // Comme le pas à pas : les écritures PSG/DMA datées du pas sont jetées (AppLoop.cpp).
    m.psg.clearEvents();
    m.dmasnd.clearEvents();
    if (r.why == bi::RunStop::Why::None) return;
    A.beamRun.reset();
    const neost::BeamPosition b = m.beamPosition();
    const char* why = bi::runStopName(r.why);
    if (neost::log::verbose())
        std::fprintf(stderr, "[beam] stop (%s) at frame %" PRIu64 " line %d cycle %d pc=$%06X%s%s\n", why, b.frames, b.line,
                     b.cycle, unsigned(m.cpu.pc()), r.reason.empty() ? "" : " - ", r.reason.c_str());
    if (r.why == bi::RunStop::Why::Reached) return;
    A.stateMsg = std::string("Beam run stopped: ") + (r.reason.empty() ? why : r.reason);
    A.stateMsgFrames = 240;
    if (r.why == bi::RunStop::Why::Breakpoint || r.why == bi::RunStop::Why::DspBreakpoint) {
        // Comme un arrêt en exécution continue : le débogueur au premier plan, sa raison
        // dans le bandeau (A.breaks.lastReason), l'onglet DSP56001 pour le DSP.
        A.showDbg = true;
        A.dbg.machineStop = true;
        if (r.why == bi::RunStop::Why::DspBreakpoint) A.showChips = true;
    }
}

void drawBeamInspector(App& A, Machine& m) {
    ImGui::SetNextWindowSize(ImVec2(900, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_FA_CROSSHAIRS " Beam inspector", &A.showBeam)) { ImGui::End(); return; }
    const neost::BeamPosition beam = m.beamPosition();
    const bi::PixelMap pm = m.shifter.pixelMap();
    const GlScreen& screen = *A.screen;
    int nfw = 0, nfh = 0;
    const bool nfShown = m.nf.display(nfw, nfh) != nullptr;
    const bool mapped = pm.valid && !nfShown && screen.w == pm.width && screen.h == pm.height;
    const neost::VideoWriteLog& log = A.beamLog;

    // --- Commandes ---------------------------------------------------------------------
    if (ImGui::Button(A.dbgPaused ? ICON_FA_PLAY " Continue" : ICON_FA_PAUSE " Pause")) {
        A.beamRun.reset();
        if (A.dbgPaused) { m.cpu.clearBreakpointHit(); if (m.bus.dsp) m.dsp.resumeFromBreak(); }
        A.dbgPaused = !A.dbgPaused;
    }
    ImGui::SameLine();
    if (ImGui::Button("Next line")) startRun(A, bi::nextLine(beam), "next line");
    theme::tooltip("Run to the start of the next line");
    ImGui::SameLine();
    if (ImGui::Button("Next frame")) startRun(A, bi::nextFrame(beam), "next frame");
    theme::tooltip("Run to the same beam position, one frame later");
    ImGui::SameLine();
    if (ImGui::Button("Next VBL")) startRun(A, bi::nextVbl(beam), "next vbl");
    theme::tooltip("Run to the start of the next frame");
    ImGui::SameLine();
    static int zoom = 0;   // 0 = ajusté à la place
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5.f);
    ImGui::Combo("##beamzoom", &zoom, "Fit\0" "1x\0" "2x\0" "3x\0" "4x\0");
    ImGui::SameLine();
    static bool followBeam = true;
    ImGui::Checkbox("Follow beam", &followBeam);
    theme::tooltip("The line list follows the beam; click a line or the picture to choose one");

    // Faisceau, en clair.
    if (beam.valid) {
        if (beam.hasCycle)
            ImGui::Text("Beam: line %d, cycle %d of %d  -  %s  -  frame %" PRIu64 "%s", beam.line, beam.cycle,
                        beam.cyclesPerLine, neost::beamZoneName(neost::beamZone(beam)), beam.frames,
                        A.beamRun ? "  -  running..." : "");
        else
            ImGui::Text("Beam: line %d of %d  -  frame %" PRIu64 "%s", beam.line, beam.linesPerFrame, beam.frames,
                        A.beamRun ? "  -  running..." : "");
    }
    if (!pm.valid)
        theme::dimWrapped("TT and Falcon: the picture and the beam line only. Cycle in the line, pixel position "
                          "of the beam and register writes are not shown for these video chips.");
    else if (nfShown)
        theme::dimWrapped("The screen shows a NatFeats display, not the Shifter's picture: no beam mapping.");

    if (pm.valid && A.dbgPaused && m.frameInProgress() && m.shifter.snapBordersOpen())
        theme::dimWrapped("Open borders: the picture is the last complete frame; this one is drawn when it ends.");
    else if (pm.valid && A.dbgPaused && m.frameInProgress() && m.shifter.paletteChangedMidLine())
        theme::dimWrapped("Palette changed within the lines (Spectrum 512): the picture is the last complete frame; "
                          "this one is drawn when it ends.");
    static int selLine = -1;
    if (followBeam && beam.valid && (A.dbgPaused || selLine < 0)) selLine = beam.line;
    if (!A.dbgPaused && followBeam && beam.valid) selLine = beam.line;

    // --- Image -------------------------------------------------------------------------
    const float listW = pm.valid ? std::max(ImGui::GetFontSize() * 24.f, ImGui::GetContentRegionAvail().x * 0.36f) : 0.f;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    ImGui::BeginChild("##beamimage", ImVec2(pm.valid ? avail.x - listW - 8.f : 0.f, 0.f), ImGuiChildFlags_None,
                      ImGuiWindowFlags_HorizontalScrollbar);
    const float sx = float(std::max(screen.sx, 1)), sy = float(std::max(screen.sy, 1));
    float z = float(zoom);
    if (zoom == 0 && screen.w > 0 && screen.h > 0) {
        const ImVec2 room = ImGui::GetContentRegionAvail();
        z = std::max(0.25f, std::min(room.x / (screen.w * sx), (room.y - ImGui::GetTextLineHeightWithSpacing() * 3.f) / (screen.h * sy)));
    }
    const ImVec2 size(screen.w * sx * z, screen.h * sy * z);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    if (screen.tex && screen.w > 0) {
        ImGui::Image((ImTextureID)(intptr_t)screen.tex, size);
        ImGui::SetCursorScreenPos(o);
        ImGui::InvisibleButton("##beampick", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    }
    const bool hovered = screen.tex && screen.w > 0 && ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const auto toScreen = [&](float bx, float by) { return ImVec2(o.x + bx * sx * z, o.y + by * sy * z); };
    // Ligne choisie : un cadre ; faisceau : la croix.
    if (mapped && selLine >= 0) {
        float x0 = 0, y0 = 0;
        bi::beamToPixel(pm, selLine, pm.visFirstCycle, x0, y0);
        if (y0 >= 0 && y0 < pm.height)
            dl->AddRect(toScreen(0, y0), toScreen(float(pm.width), y0 + 1), IM_COL32(255, 200, 0, 200), 0.f, 0, 1.f);
    }
    if (mapped && beam.valid && beam.hasCycle) {
        float bx = 0, by = 0;
        const bool inside = bi::beamToPixel(pm, beam.line, beam.cycle, bx, by);
        bx = std::clamp(bx, 0.f, float(pm.width - 1));
        by = std::clamp(by, 0.f, float(pm.height - 1));
        crosshair(dl, o, size, toScreen(bx + 0.5f, by + 0.5f));
        if (!inside) ImGui::TextDisabled("The beam is outside the picture (blanking); the cross sits on its edge.");
    }
    // Sous le pointeur.
    static int ctxLine = -1, ctxCycle = -1;
    int hx = -1, hy = -1, hl = -1, hc = -1;
    if (hovered && screen.w > 0) {
        const ImVec2 mp = ImGui::GetIO().MousePos;
        hx = int((mp.x - o.x) / (sx * z));
        hy = int((mp.y - o.y) / (sy * z));
    }
    std::string under = "Point at the picture: coordinates, line, cycle and the video address read there.";
    if (hx >= 0 && hy >= 0 && hx < screen.w && hy < screen.h) {
        char t[256];
        if (mapped && bi::pixelToBeam(pm, hx, hy, hl, hc)) {
            std::snprintf(t, sizeof t, "x %d  y %d  -  line %d  cycle %d", hx, hy, hl, hc);
            under = t;
            bi::LineState ls;
            m.shifter.inspectLine(hl, ls);
            const neost::VideoLineFetch f = hl < int(log.lines.size()) ? log.lines[std::size_t(hl)] : neost::VideoLineFetch{};
            uint32_t addr = 0;
            if (bi::addressAt(pm, ls, f, hc, addr)) {
                const int words = pm.bytesPer16Pixels / 2;
                std::snprintf(t, sizeof t, "  -  video $%06X:", unsigned(addr));
                under += t;
                for (int w = 0; w < words; ++w) {
                    uint8_t hi = 0, lo = 0;
                    if (m.bus.peekMapped8(addr + uint32_t(2 * w), hi) && m.bus.peekMapped8(addr + uint32_t(2 * w + 1), lo)) {
                        std::snprintf(t, sizeof t, " %04X", unsigned(hi << 8 | lo));
                        under += t;
                    }
                }
                under += " (RAM now)";
            } else if (f.bytes > 0) {
                std::snprintf(t, sizeof t, "  -  line read from $%06X (%d bytes)", unsigned(f.base), f.bytes);
                under += t;
            }
        } else {
            std::snprintf(t, sizeof t, "x %d  y %d", hx, hy);
            under = t;
        }
        if (hl >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) { selLine = hl; followBeam = false; }
        if (hl >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) { ctxLine = hl; ctxCycle = hc; ImGui::OpenPopup("##beamctx"); }
    }
    if (ImGui::BeginPopup("##beamctx")) {
        ImGui::TextDisabled("Line %d, cycle %d", ctxLine, ctxCycle);
        if (ImGui::MenuItem("Run to this beam position")) startRun(A, bi::targetAhead(beam, ctxLine, ctxCycle), "run to");
        if (ImGui::MenuItem("Show this line")) { selLine = ctxLine; followBeam = false; }
        ImGui::EndPopup();
    }
    ImGui::TextWrapped("%s", under.c_str());
    ImGui::EndChild();
    if (!pm.valid) { ImGui::End(); return; }

    // --- Lignes ------------------------------------------------------------------------
    ImGui::SameLine();
    ImGui::BeginChild("##beamlines", ImVec2(0, 0));
    const std::vector<neost::VideoWrite> sorted = bi::sortedByCycle(log.writes);
    const int cpl = std::max(1, pm.cyclesPerLine), lpf = std::max(1, pm.linesPerFrame);
    std::vector<int> perLine(std::size_t(lpf), 0);
    for (const neost::VideoWrite& w : sorted)
        if (w.frameCycle >= 0 && w.frameCycle / cpl < lpf) ++perLine[std::size_t(w.frameCycle / cpl)];
    const int beamLine = beam.valid && m.frameInProgress() ? beam.line : lpf;   // au-delà : trame précédente
    const float listH = ImGui::GetContentRegionAvail().y * 0.45f;
    if (ImGui::BeginTable("##beamtable", 6, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV,
                          ImVec2(0, listH))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Line");
        ImGui::TableSetupColumn("Res");
        ImGui::TableSetupColumn("Open");
        ImGui::TableSetupColumn("Scroll");
        ImGui::TableSetupColumn("Read");
        ImGui::TableSetupColumn("Writes");
        ImGui::TableHeadersRow();
        static int lastScrolled = -1;
        ImGuiListClipper clip;
        clip.Begin(lpf);
        if (selLine >= 0 && selLine != lastScrolled) clip.IncludeItemByIndex(selLine);
        while (clip.Step()) {
            for (int l = clip.DisplayStart; l < clip.DisplayEnd; ++l) {
                bi::LineState ls;
                m.shifter.inspectLine(l, ls);
                const bi::Borders b = bi::bordersOf(ls, l, pm);
                const neost::VideoLineFetch f = l < int(log.lines.size()) ? log.lines[std::size_t(l)] : neost::VideoLineFetch{};
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                char id[24];
                std::snprintf(id, sizeof id, "%3d##bl%d", l, l);
                if (l == beam.line) ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().accent);
                else if (l > beamLine) ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().dim);
                if (ImGui::Selectable(id, l == selLine, ImGuiSelectableFlags_SpanAllColumns)) { selLine = l; followBeam = false; }
                if (l == beam.line || l > beamLine) ImGui::PopStyleColor();
                if (l == selLine && selLine != lastScrolled) { ImGui::SetScrollHereY(0.5f); lastScrolled = selLine; }
                ImGui::TableNextColumn();
                ImGui::TextUnformatted((ls.borderMask & glue::OVERSCAN_MED_RES) ? "med" : resName(pm.pixelsPerCycle));
                ImGui::TableNextColumn();
                char open[8] = "";
                std::snprintf(open, sizeof open, "%s%s%s%s", b.left ? "L" : "", b.right ? "R" : "", b.top ? "T" : "",
                              b.bottom ? "B" : "");
                ImGui::TextUnformatted(open);
                ImGui::TableNextColumn();
                const int sc = bi::fineScroll(ls);
                if (sc > 0) ImGui::Text("%d", sc);
                ImGui::TableNextColumn();
                if (f.bytes > 0) ImGui::Text("%d", f.bytes);
                ImGui::TableNextColumn();
                if (perLine[std::size_t(l)]) ImGui::Text("%d", perLine[std::size_t(l)]);
            }
        }
        ImGui::EndTable();
    }
    if (!log.fromFrameStart)
        theme::dimWrapped("Opened during this frame: its earlier writes are missing until the next frame.");
    if (log.dropped) ImGui::TextDisabled("%zu writes not kept (more than %zu in the frame)", log.dropped,
                                         neost::VideoWriteLog::kMaxWrites);

    // --- Ligne choisie ---------------------------------------------------------------
    if (selLine >= 0 && selLine < lpf) {
        bi::LineState ls;
        const bool known = m.shifter.inspectLine(selLine, ls);
        const bi::Borders b = bi::bordersOf(ls, selLine, pm);
        ImGui::SeparatorText(("Line " + std::to_string(selLine)).c_str());
        if (selLine > beamLine) theme::dimWrapped("Not reached yet in this frame: state left by the previous frame.");
        else if (selLine == beamLine) theme::dimWrapped("The beam is on this line: what follows is incomplete.");
        if (known) {
            ImGui::Text("%s resolution%s  -  borders open: %s%s%s%s%s", resName(pm.pixelsPerCycle),
                        (ls.borderMask & glue::OVERSCAN_MED_RES) ? " (line in medium)" : "",
                        b.left ? "left " : "", b.right ? "right " : "", b.top ? "top " : "", b.bottom ? "bottom " : "",
                        (b.left || b.right || b.top || b.bottom) ? "" : "none");
            if (ls.deStart >= 0)
                ImGui::TextDisabled("Display enable from cycle %d to %d (GLUE model, wake state offset included)",
                                    ls.deStart, ls.deEnd);
            const int sc = bi::fineScroll(ls);
            if (sc >= 0) ImGui::Text("STE fine scroll %d px%s", sc, (ls.scrollSnap & 0x20) ? ", 336-pixel latch" : "");
            if (!ls.displayed) ImGui::TextDisabled("Not displayed (vertical blank or border)");
        }
        const neost::VideoLineFetch f = selLine < int(log.lines.size()) ? log.lines[std::size_t(selLine)] : neost::VideoLineFetch{};
        if (f.bytes > 0) ImGui::Text("Video counter: $%06X, %d bytes read", unsigned(f.base), f.bytes);
        // Palette au début de la ligne.
        const auto pal = bi::paletteAtLineStart(m.shifter.frameStartPaletteView(), sorted, cpl, selLine);
        ImGui::TextUnformatted("Palette at line start:");
        for (int i = 0; i < 16; ++i) {
            char cid[16];
            std::snprintf(cid, sizeof cid, "##pal%d", i);
            ImGui::ColorButton(cid, stColour(pal[std::size_t(i)]), ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoAlpha,
                               ImVec2(ImGui::GetFontSize() * 1.1f, ImGui::GetFontSize() * 1.1f));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Colour %d: $%03X", i, unsigned(pal[std::size_t(i)]));
            if (i != 15 && i != 7) ImGui::SameLine(0, 2.f);
        }
        // Écritures de la ligne.
        const auto [first, last] = bi::writesInLine(sorted, cpl, selLine);
        ImGui::Text("Writes to Shifter and GLUE in this line: %zu", last - first);
        if (first < last && ImGui::BeginTable("##beamwrites", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                                              ImVec2(0, std::max(ImGui::GetContentRegionAvail().y, ImGui::GetFontSize() * 4.f)))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Cycle");
            ImGui::TableSetupColumn("Register");
            ImGui::TableSetupColumn("Value");
            ImGui::TableSetupColumn("PC");
            ImGui::TableHeadersRow();
            for (std::size_t i = first; i < last; ++i) {
                const neost::VideoWrite& w = sorted[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                char id[32];
                std::snprintf(id, sizeof id, "%3d##bw%zu", int(w.frameCycle % cpl), i);
                if (ImGui::Selectable(id, false, ImGuiSelectableFlags_SpanAllColumns)) requestDisassembly(A, w.pc);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Show $%06X in the Debugger", unsigned(w.pc));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(bi::registerName(w.addr).c_str());
                ImGui::TableNextColumn();
                if (w.addr >= 0xFF8240 && w.addr < 0xFF8260) {
                    ImGui::ColorButton("##wc", stColour(w.value), ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoAlpha,
                                       ImVec2(ImGui::GetFontSize() * 0.9f, ImGui::GetFontSize() * 0.9f));
                    ImGui::SameLine();
                    ImGui::Text("$%03X", unsigned(w.value));
                } else {
                    ImGui::Text("$%02X", unsigned(w.value));
                }
                ImGui::TableNextColumn();
                uint32_t off = 0;
                const std::string sym = A.symbols.nameFor(w.pc, &off);
                if (sym.empty()) ImGui::Text("$%06X", unsigned(w.pc));
                else ImGui::Text("$%06X <%s+%u>", unsigned(w.pc), sym.c_str(), off);
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
