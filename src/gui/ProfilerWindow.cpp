// =============================================================================
//  ProfilerWindow.cpp — Tools › Profiler : temps (cycles du CPU) et exécutions par
//  adresse, puis par routine (symbole chargé, sinon bloc de 256 octets).
//
//  Le compteur (core/Profiler) n'est attaché au CPU que fenêtre ouverte ET mesure en
//  cours (AppLoop.cpp, runDueFrames : Cpu68k::setProfiler) ; fermé, rien n'est compté.
//  Start/Stop mesure un intervalle quelconque, « Profile one frame » la trame suivante
//  entière. Un clic sur une ligne montre son code dans le débogueur.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include <algorithm>
#include <cstdio>
#include <string>

#include "imgui.h"

#include "core/Machine.hpp"
#include "core/Profiler.hpp"
#include "gui/App.hpp"
#include "gui/DebugWindows.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "util/Log.hpp"

void profilerStop(App& A, Machine& m) {
    if (!A.profRunning) return;
    m.cpu.setProfiler(nullptr);          // valide l'instruction en attente
    A.profRunning = false;
    A.profFramesLeft = -1;
    std::fprintf(stderr, "[profiler] stopped: %llu instructions, %llu cycles, %zu addresses\n",
                 static_cast<unsigned long long>(A.profiler.instructions()),
                 static_cast<unsigned long long>(A.profiler.cycles()), A.profiler.entries().size());
}

void profilerStart(App& A, int frames) {
    A.profiler.clear();
    A.profRunning = true;
    A.profFramesLeft = frames;           // -1 : jusqu'à Stop
    std::fprintf(stderr, "[profiler] started%s\n", frames > 0 ? " for one frame" : "");
}

void drawProfilerWindow(App& A, Machine& m) {
    ImGui::SetNextWindowSize(ImVec2(560, 460), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(kProfilerWindowTitle, &A.showProfiler)) { ImGui::End(); return; }
    if (!A.profRunning) {
        if (ImGui::Button(ICON_FA_PLAY " Start")) profilerStart(A, -1);
        theme::tooltip("Count every instruction from now until Stop (the machine must be running).");
        ImGui::SameLine();
        if (ImGui::Button("Profile one frame")) profilerStart(A, 1);
        theme::tooltip("Count the instructions of the next whole video frame.");
    } else {
        if (ImGui::Button(ICON_FA_STOP " Stop")) profilerStop(A, m);
        ImGui::SameLine();
        ImGui::TextColored(theme::palette().ok, A.profFramesLeft > 0 ? "measuring one frame..." : "measuring...");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(A.profRunning || A.profiler.entries().empty());
    if (ImGui::Button("Clear")) A.profiler.clear();
    ImGui::EndDisabled();
    const uint64_t total = A.profiler.cycles();
    ImGui::Text("%llu instructions, %llu CPU cycles, %zu addresses", static_cast<unsigned long long>(A.profiler.instructions()),
                static_cast<unsigned long long>(total), A.profiler.entries().size());
    theme::tooltip("CPU cycles of the machine's processor (8, 16 or 32 MHz). Each instruction is charged the time\n"
                   "until the next one starts: bus waits, interrupt entry and time spent in STOP included.\n"
                   "Counting never changes the emulation.");
    static int view = 1;                 // 0 par adresse, 1 par routine
    ImGui::RadioButton("By routine", &view, 1);
    theme::tooltip("Grouped by the loaded symbol at or below each address; without symbols, by 256-byte block.");
    ImGui::SameLine();
    ImGui::RadioButton("By address", &view, 0);
    if (A.dbgPaused && A.profRunning) ImGui::TextDisabled("Paused: steps are counted too.");
    const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY
                                | ImGuiTableFlags_Sortable | ImGuiTableFlags_Resizable;
    if (ImGui::BeginTable("##prof", 5, flags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(view ? "Routine" : "Address", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 14, 0);
        ImGui::TableSetupColumn("Cycles", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 0.0f, 1);
        ImGui::TableSetupColumn("%", ImGuiTableColumnFlags_NoSort, 0.0f, 2);
        ImGui::TableSetupColumn("Executed", ImGuiTableColumnFlags_PreferSortDescending, 0.0f, 3);
        ImGui::TableSetupColumn("Cycles each", ImGuiTableColumnFlags_NoSort, 0.0f, 4);
        ImGui::TableHeadersRow();
        Profiler::Sort sort = Profiler::Sort::Cycles;
        if (ImGuiTableSortSpecs* s = ImGui::TableGetSortSpecs(); s && s->SpecsCount > 0) {
            const ImGuiID col = s->Specs[0].ColumnUserID;
            sort = col == 0 ? Profiler::Sort::Address : col == 3 ? Profiler::Sort::Count : Profiler::Sort::Cycles;
        }
        // Le tableau se recalcule une fois par trame de l'interface au plus, mesure en cours.
        const std::vector<Profiler::Row> rows = view ? A.profiler.byRoutine(A.symbols, sort) : A.profiler.byAddress(sort);
        const int aw = m.bus.addressMask() > 0xFFFFFFu ? 8 : 6;
        ImGuiListClipper clip;
        clip.Begin(int(rows.size()));
        ImGui::PushFont(A.monoFont, 0.0f);
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i) {
                const Profiler::Row& r = rows[std::size_t(i)];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                char label[160];
                if (view) std::snprintf(label, sizeof label, "%s##p%d", r.name.c_str(), i);
                else {
                    uint32_t off = 0;
                    const std::string sym = A.symbols.nameFor(r.addr, &off);
                    if (sym.empty()) std::snprintf(label, sizeof label, "$%0*X##p%d", aw, r.addr, i);
                    else std::snprintf(label, sizeof label, "$%0*X <%s+%u>##p%d", aw, r.addr, sym.c_str(), off, i);
                }
                if (ImGui::Selectable(label, false, ImGuiSelectableFlags_SpanAllColumns)) {
                    requestDisassembly(A, r.addr);
                    if (neost::log::verbose()) std::fprintf(stderr, "[profiler] show $%0*X\n", aw, r.addr);
                }
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(r.cycles));
                ImGui::TableNextColumn();
                ImGui::Text("%5.1f", total ? 100.0 * double(r.cycles) / double(total) : 0.0);
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(r.count));
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", r.count ? double(r.cycles) / double(r.count) : 0.0);
            }
        ImGui::PopFont();
        ImGui::EndTable();
    }
    ImGui::End();
}
