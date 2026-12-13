// =============================================================================
//  ChipWindows.cpp — fenêtre « Chips » : une vue par puce de la machine.
//
//  Le texte de chaque onglet est celui de `--inspect-at` du headless (core/DebugReport),
//  lu sans effet de bord ; la fenêtre n'y ajoute que ce qui demande une interaction :
//    - DSP56001 (Falcon) : désassemblage de P:, mémoires X/Y/P, points d'arrêt (un clic
//      sur une ligne de code), pas à pas du DSP pendant la pause du débogueur ;
//    - PMMU : traduction d'une adresse logique ;
//    - horloge/NVRAM (TT, Falcon) : éditeur des réglages que TOS lit au démarrage
//      (langue, clavier, format de date, mode vidéo du Falcon), somme de contrôle refaite.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/DebugWindows.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"

#include "core/DebugReport.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

namespace {

namespace dr = neost::debugreport;

const char* viewLabel(const std::string& v) {
    if (v == "cpu") return "CPU###cpu";
    if (v == "mmu") return "PMMU###mmu";
    if (v == "fpu") return "FPU###fpu";
    if (v == "dsp") return "DSP56001###dsp";
    if (v == "videl") return "VIDEL###videl";
    if (v == "crossbar") return "Crossbar###crossbar";
    if (v == "ide") return "IDE###ide";
    if (v == "mfp") return "MFP###mfp";
    if (v == "mfp2") return "MFP 2 (TT)###mfp2";
    if (v == "scu") return "SCU###scu";
    if (v == "scc") return "SCC###scc";
    if (v == "scsi") return "SCSI###scsi";
    if (v == "rtc") return "RTC & NVRAM###rtc";
    return v.c_str();
}

void reportText(Machine& m, const std::string& v, const std::vector<uint32_t>& tr = {}) {
    ImGui::BeginChild("##report", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::TextUnformatted(dr::report(m, v, tr).c_str());
    ImGui::EndChild();
}

// Saisie hexadécimale qui rend le clavier au ST dès qu'elle perd l'édition (cf. la
// fenêtre mémoire : sinon le clavier du ST reste « débranché »).
bool hexField(const char* label, uint32_t& v, const char* fmt, float width) {
    ImGui::SetNextItemWidth(width);
    const bool changed = ImGui::InputScalar(label, ImGuiDataType_U32, &v, nullptr, nullptr, fmt,
                                            ImGuiInputTextFlags_CharsHexadecimal);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    return changed;
}

// ---------------------------------------------------------------------------------------
//  DSP56001
// ---------------------------------------------------------------------------------------
void dspTab(App& A, Machine& m) {
    Dsp56001& d = m.dsp;
    static bool followPc = true;
    static uint32_t viewPc = 0, memAddr = 0, bpAddr = 0;
    static int memSpace = 0;
    // Transport : le pas du DSP n'a de sens que machine arrêtée (pause du débogueur).
    if (A.dbgPaused) {
        if (ImGui::Button(ICON_FA_STEP_FORWARD " Step DSP")) d.step();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Execute one DSP instruction now. The DSP runs ahead of the\n"
                              "machine clock: it then waits until the 68030 catches up.");
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_PLAY " Continue")) {
            m.cpu.clearBreakpointHit();
            d.resumeFromBreak();
            A.dbgPaused = false;
        }
    } else if (ImGui::Button(ICON_FA_PAUSE " Pause")) {
        A.dbgPaused = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled(d.breakHit() ? "stopped on P:%04X" : "PC P:%04X", d.breakHit() ? d.breakHitPc() : d.pc());

    // Points d'arrêt sur P:.
    hexField("##dspbp", bpAddr, "%04X", 70.0f);
    ImGui::SameLine();
    if (ImGui::Button("Add breakpoint")) d.setBreakpoint(uint16_t(bpAddr), true);
    ImGui::SameLine();
    if (ImGui::Button("Clear all##dspbp")) d.clearBreakpoints();
    const auto bps = d.breakpoints();
    for (size_t i = 0; i < bps.size(); ++i) {
        ImGui::PushID(int(i));
        if (ImGui::SmallButton(ICON_FA_TIMES)) d.setBreakpoint(bps[i], false);
        ImGui::SameLine();
        ImGui::Text("P:%04X", bps[i]);
        if (i + 1 < bps.size() && (i % 6) != 5) ImGui::SameLine();
        ImGui::PopID();
    }

    // Désassemblage (clic = point d'arrêt).
    ImGui::Checkbox("Follow PC", &followPc);
    ImGui::SameLine();
    ImGui::BeginDisabled(followPc);
    hexField("Code at P:", viewPc, "%04X", 70.0f);
    ImGui::EndDisabled();
    if (ImGui::BeginChild("##dspdasm", ImVec2(0, 16 * ImGui::GetTextLineHeightWithSpacing() + 8), true)) {
        uint16_t p = uint16_t(followPc ? d.pc() : viewPc);
        for (int i = 0; i < 16; ++i) {
            unsigned w = 1;
            const std::string s = d.disassemble(p, &w);
            const bool bp = d.hasBreakpoint(p), pc = p == d.pc();
            char line[160];
            std::snprintf(line, sizeof line, "%s %s P:%04X  %06X  %s", bp ? ICON_FA_TIMES : "  ", pc ? ">" : " ", p,
                          d.peek(Dsp56001::P, p), s.c_str());
            if (bp) ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().danger);
            else if (pc) ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().ok);
            ImGui::PushID(i);
            if (ImGui::Selectable(line, pc)) d.setBreakpoint(p, !bp);
            ImGui::PopID();
            if (bp || pc) ImGui::PopStyleColor();
            p = uint16_t(p + (w ? w : 1));
        }
    }
    ImGui::EndChild();

    // Mémoires X, Y, P (24 bits par mot).
    ImGui::SetNextItemWidth(60.0f);
    ImGui::Combo("##dspspace", &memSpace, "X:\0Y:\0P:\0");
    ImGui::SameLine();
    hexField("Memory at", memAddr, "%04X", 70.0f);
    memAddr &= 0xFFF8u;
    if (ImGui::BeginChild("##dspmem", ImVec2(0, 8 * ImGui::GetTextLineHeightWithSpacing() + 8), true)) {
        static const char kSp[] = "XYP";
        for (uint32_t row = 0; row < 8; ++row) {
            const uint32_t a = (memAddr + row * 8) & 0xFFFF;
            char line[128];
            int n = std::snprintf(line, sizeof line, "%c:%04X", kSp[memSpace], a);
            for (uint32_t k = 0; k < 8; ++k)
                n += std::snprintf(line + n, sizeof line - size_t(n), " %06X",
                                   d.peek(Dsp56001::Space(memSpace), uint16_t(a + k)));
            ImGui::TextUnformatted(line);
        }
    }
    ImGui::EndChild();
    reportText(m, "dsp");
}

// ---------------------------------------------------------------------------------------
//  Horloge et NVRAM : éditeur des réglages
// ---------------------------------------------------------------------------------------
void nvramTab(Machine& m) {
    static dr::NvramImage img{};
    static dr::NvramImage shadow{};          // la NVRAM telle que lue pour `img`
    static bool loaded = false;
    static MachineType loadedFor = MachineType::St;
    static std::string msg;
    const bool reload = ImGui::Button("Reload");
    // Relu aussi quand la machine change (TT ↔ Falcon) : sinon « Write » posait dans la
    // NVRAM du Falcon l'image lue sur le TT (relecture du 2026-12-04).
    if (!loaded || reload || loadedFor != m.machineType()) {
        loaded = dr::nvramLoad(m, img);
        shadow = img;
        loadedFor = m.machineType();
        msg.clear();
    }
    // Tant que rien n'est modifié ici, les champs suivent la NVRAM vivante : lue une seule
    // fois, l'image datait de la première ouverture de l'onglet alors que l'invité, un état
    // rechargé ou un retour arrière l'avaient changée depuis.
    dr::NvramImage live{};
    const bool haveLive = dr::nvramLoad(m, live);
    if (haveLive && img == shadow) img = shadow = live;
    ImGui::SameLine();
    if (ImGui::Button("Write to NVRAM")) {
        // Seuls les octets modifiés ici sont reportés sur la NVRAM vivante : réécrire les
        // 50 octets effaçait ce qu'elle avait reçu depuis la lecture.
        dr::NvramImage out = haveLive ? live : img;
        for (std::size_t i = 0; i < out.size(); ++i)
            if (img[i] != shadow[i]) out[i] = img[i];
        msg = dr::nvramStore(m, out) ? "Written (checksum updated). TOS reads it at the next reset."
                                     : "This machine has no NVRAM.";
        dr::nvramLoad(m, img);
        shadow = img;
    }
    if (!msg.empty()) { ImGui::SameLine(); ImGui::TextDisabled("%s", msg.c_str()); }
    // Indices = adresse de l'horloge − 14. [D] Hatari src/falcon/nvram.h @ 36a8acf0.
    auto langCombo = [&](const char* label, uint8_t& v) {
        char preview[48];
        std::snprintf(preview, sizeof preview, "%u - %s", v, dr::tosLanguageName(v));
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::BeginCombo(label, preview)) {
            for (unsigned c = 0; c < 32; ++c) {
                if (std::strcmp(dr::tosLanguageName(c), "?") == 0) continue;
                char item[48];
                std::snprintf(item, sizeof item, "%u - %s", c, dr::tosLanguageName(c));
                if (ImGui::Selectable(item, v == c)) v = uint8_t(c);
            }
            ImGui::EndCombo();
        }
    };
    langCombo("Language (byte 20)", img[6]);
    langCombo("Keyboard (byte 21)", img[7]);
    uint32_t fmt = img[8], sep = img[9], delay = img[10], boot = uint32_t(img[0] << 8 | img[1]);
    if (hexField("Date/time format (byte 22)", fmt, "%02X", 60.0f)) img[8] = uint8_t(fmt);
    if (hexField("Date separator (byte 23)", sep, "%02X", 60.0f)) img[9] = uint8_t(sep);
    ImGui::SameLine();
    ImGui::TextDisabled("'%c'", img[9] >= 0x20 && img[9] < 0x7F ? img[9] : '?');
    ImGui::SetNextItemWidth(100.0f);
    int d = int(delay);
    if (ImGui::InputInt("Boot delay, s (byte 24)", &d)) img[10] = uint8_t(d < 0 ? 0 : d > 255 ? 255 : d);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    if (hexField("Boot OS preference (bytes 14-15)", boot, "%04X", 80.0f)) {
        img[0] = uint8_t(boot >> 8);
        img[1] = uint8_t(boot);
    }
    if (m.machineType() == MachineType::Falcon) {
        // [C] EmuTOS bios/videl.h @ 05285e5 : bits du mot Vsetmode.
        uint16_t mode = uint16_t(img[14] << 8 | img[15]);
        int depth = mode & 7;
        ImGui::SeparatorText("Boot video mode (bytes 28-29)");
        ImGui::SetNextItemWidth(160.0f);
        bool ch = ImGui::Combo("Colours", &depth, "2\0" "4\0" "16\0" "256\0" "True colour\0");
        auto bit = [&](const char* label, uint16_t mask) {
            bool on = (mode & mask) != 0;
            if (ImGui::Checkbox(label, &on)) { mode = uint16_t(on ? mode | mask : mode & ~mask); ch = true; }
        };
        bit("80 columns", 0x08); ImGui::SameLine();
        bit("VGA", 0x10); ImGui::SameLine();
        bit("PAL", 0x20); ImGui::SameLine();
        bit("Overscan", 0x40);
        bit("ST compatible", 0x80); ImGui::SameLine();
        bit("Interlace / line doubling", 0x100);
        if (ch) {
            mode = uint16_t((mode & ~7u) | unsigned(depth));
            img[14] = uint8_t(mode >> 8);
            img[15] = uint8_t(mode);
        }
        ImGui::TextDisabled("%04X: %s", mode, dr::falconModeText(mode).c_str());
        uint32_t scsi = img[16];
        if (hexField("SCSI ID + arbitration (byte 30)", scsi, "%02X", 60.0f)) img[16] = uint8_t(scsi);
    }
    ImGui::TextDisabled("Checksum %s (rewritten on write)", dr::nvramChecksumOk(img) ? "valid" : "to update");
    reportText(m, "rtc");
}

}  // namespace

void drawChipsWindow(App& A, Machine& m) {
    ImGui::SetNextWindowSize(ImVec2(640, 620), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_FA_MICROCHIP " Chips", &A.showChips)) { ImGui::End(); return; }
    const std::vector<std::string> views = dr::views(m);
    if (ImGui::BeginTabBar("##chips", ImGuiTabBarFlags_FittingPolicyScroll)) {
        for (const std::string& v : views) {
            if (!ImGui::BeginTabItem(viewLabel(v))) continue;
            if (v == "dsp") dspTab(A, m);
            else if (v == "rtc") nvramTab(m);
            else if (v == "mmu") {
                static uint32_t logical = 0;
                hexField("Translate logical address", logical, "%08X", 100.0f);
                reportText(m, v, {logical});
            } else {
                reportText(m, v);
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
