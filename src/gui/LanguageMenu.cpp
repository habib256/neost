// =============================================================================
//  LanguageMenu.cpp — cf. LanguageMenu.hpp.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/LanguageMenu.hpp"

#include <algorithm>
#include <cfloat>
#include <cstdio>

#include "core/DebugReport.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/TosInstall.hpp"
#include "gui/UiCommon.hpp"
#include "imgui.h"

const LanguageMenu& languageMenu(App& A, bool rescan) {
    static LanguageMenu menu;
    static std::string key;
    const Machine& m = *A.machine;
    neost::TosInfo cur;
    const bool haveCur = neost::readTosInfo(m.bus.rom.data(), m.bus.rom.size(), cur);
    const std::string now = std::string(machineName(m.machineType())) + '|' + A.cfg.rom + '|' + std::to_string(cur.ver)
                          + '|' + std::to_string(cur.country);
    if (!rescan && now == key) return menu;
    key = now;
    menu = {};
    std::vector<std::string> paths;
    std::vector<neost::TosInfo> infos;
    // L'image en marche d'abord : à égalité, le menu la garde.
    const std::string running = resolveData(A.cfg.rom, A.exeDir);
    if (neost::TosInfo t; neost::readTosInfo(running, t)) { paths.push_back(running); infos.push_back(t); }
    scanTosImages(A.romsDir, userRomsDir(A), paths, infos);
    menu.choices = neost::languageChoices(m.machineType(), haveCur ? &cur : nullptr, infos);
    for (const neost::LanguageChoice& c : menu.choices) {
        menu.paths.push_back(paths[std::size_t(c.image)]);
        menu.infos.push_back(infos[std::size_t(c.image)]);
    }
    return menu;
}

int currentLanguage(Machine& m) {
    const int c = neost::tosTextCountry(m.bus);
    if (c >= 0) return c;
    neost::debugreport::NvramImage img{};
    return neost::debugreport::nvramLoad(m, img) ? img[6] : -1;
}

bool storeNvramLanguage(Machine& m, int country) {
    neost::debugreport::NvramImage img{};
    if (!neost::debugreport::nvramLoad(m, img)) return false;
    // [C] TOS 4.04 : octet 20 de l'horloge, langue ; octet 21, clavier (indices 6 et 7 de l'image).
    img[6] = img[7] = uint8_t(country);
    return neost::debugreport::nvramStore(m, img);
}

float languageComboWidth() {
    return ImGui::CalcTextSize(ICON_FA_GLOBE "  CH-D").x + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2;
}

int drawLanguageCombo(App& A, float width, bool preview, bool& openRoms) {
    Machine& m = *A.machine;
    const int cur = currentLanguage(m);
    neost::TosInfo running;
    neost::readTosInfo(m.bus.rom.data(), m.bus.rom.size(), running);
    const bool locked = !A.workstationPreset.empty();      // la Workstation vient avec son EmuTOS américain
    const std::string label = std::string(ICON_FA_GLOBE "  ") + neost::languageCode(cur);
    int picked = -1;
    ImGui::BeginDisabled(locked);
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo("##language", label.c_str(), ImGuiComboFlags_HeightLargest | (preview ? 0 : ImGuiComboFlags_NoPreview))) {
        const LanguageMenu& menu = languageMenu(A, ImGui::IsWindowAppearing());
        ImGui::TextDisabled("Language of TOS and its keyboard. Selecting one restarts the machine.");
        float nameW = 0.0f, keyW = 0.0f;
        for (const auto& c : menu.choices) nameW = std::max(nameW, ImGui::CalcTextSize(neost::languageName(c.country)).x);
        keyW = ImGui::CalcTextSize("QWERTY").x;
        const float gap = ImGui::GetStyle().ItemSpacing.x * 4;
        for (std::size_t i = 0; i < menu.choices.size(); ++i) {
            const neost::LanguageChoice& c = menu.choices[i];
            const neost::TosInfo& t = menu.infos[i];
            if (i == 0 || menu.choices[i - 1].emuTos != c.emuTos) ImGui::SeparatorText(c.emuTos ? "EmuTOS" : "Atari TOS");
            ImGui::PushID(int(i));
            if (ImGui::Selectable(neost::languageName(c.country), c.country == cur && c.emuTos == running.emuTos)) picked = int(i);
            const float x = ImGui::GetStyle().WindowPadding.x + nameW + gap;
            ImGui::SameLine(x);
            ImGui::TextDisabled("%s", neost::keyboardName(c.keyboard));
            ImGui::SameLine(x + keyW + gap);
            // La fréquence d'un TOS d'une seule langue vient de son en-tête ; TOS 4 la prend dans son mode vidéo.
            char note[64];
            if (c.emuTos) std::snprintf(note, sizeof note, "%d KB", int(t.size >> 10));
            else std::snprintf(note, sizeof note, "%x.%02x", t.ver >> 8, t.ver & 0xFF);
            ImGui::TextDisabled("%s%s", note, c.keyboardOnly ? ", menus in English" : c.nvram ? "" : t.ntsc ? ", 60 Hz" : ", 50 Hz");
            ImGui::PopID();
        }
        if (menu.choices.empty()) ImGui::TextDisabled("No other TOS image for this model.");
        ImGui::Separator();
        if (ImGui::Selectable(ICON_FA_COG "  TOS images...")) openRoms = true;
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) {
        if (locked) ImGui::SetTooltip("The Workstation comes with its own EmuTOS, in English.");
        else {
            const int keys = neost::tosKeyboardCountry(m.bus);
            ImGui::SetTooltip("%s: %s keyboard", neost::languageName(cur), neost::keyboardName(keys < 0 ? cur : keys));
        }
    }
    return picked;
}
