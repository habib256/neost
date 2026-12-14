// Fenêtre Emulation levels : ce qui tourne comme une vraie puce, ce que NeoST imite. Voir InfoWindows.hpp.
#include <cstdio>
#include <cstring>

#include "core/EmulationLevels.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Panels.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

using namespace neost;

namespace {
// Pas d'échelle bon/mauvais : H1 est la bonne réponse quand la ROM d'une puce manque.
ImVec4 levelColor(Level l) {
    const theme::Palette& p = theme::palette();
    switch (l) {
    case Level::L0: return p.ok;
    case Level::L1: return p.info;
    case Level::L2: return ImVec4(0.74f, 0.62f, 1.0f, 1.0f);   // ni un état ni l'accent
    case Level::H1: return p.warn;
    default:        return p.dim;
    }
}

bool present(Presence w, const ConfigUi& ui) {
    Machine& m = *ui.machine;
    const Config& cfg = *ui.cfg;
    const MachineType t = m.machineType();
    const bool falcon = t == MachineType::Falcon, tt = t == MachineType::Tt;
    switch (w) {
    case Presence::Always:         return true;
    case Presence::StFamily:       return !machineHas68030(t);
    case Presence::Ste:            return machineIsSte(t) || tt || falcon;
    case Presence::MegaSte:        return t == MachineType::MegaSte || tt || falcon;
    case Presence::Has68030:       return machineHas68030(t);
    case Presence::Tt:             return tt;
    case Presence::Falcon:         return falcon;
    case Presence::KeyboardRom:    return m.ikbd.hasMcu();
    case Presence::NoKeyboardRom:  return !m.ikbd.hasMcu();
    case Presence::Fpu:            return m.bus.fpu.present || tt;
    case Presence::Blitter:        return machineHasBlitter(t);
    case Presence::Nova:           return m.bus.novaEnabled();
    case Presence::NatFeats:       return m.nf.enabled;
    case Presence::GemdosDrive:    return m.gemdos.active();
    case Presence::AcsiDisk:       return m.fdc.acsiActive();
    case Presence::FalconIde:      return falcon && !m.ide.mountedPath(0).empty();
    case Presence::ScsiDisk:       return (tt || falcon) && !m.bus.ttScsi.mountedPath().empty();
    case Presence::NetworkCard:    return m.ne2000.enabled();
    case Presence::UsbHost:        return m.netUsbeeEnabled();
    case Presence::Mt32:           return ui.mt32Status.find("running") != std::string::npos;
    case Presence::GmSynth:        return cfg.midiOutGm;
    case Presence::Printer:        return cfg.printerFx80;
    case Presence::FastFloppy:     return cfg.fastfdc;
    case Presence::AccurateFloppy: return !cfg.fastfdc;
    case Presence::SerialModem:    return cfg.modem;
    }
    return false;
}

void details(const LevelEntry& e) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextColored(levelColor(e.level), "%s  %s", levelName(e.level), levelTitle(e.level));
    ImGui::Separator();
    ImGui::TextUnformatted(e.modelled);
    ImGui::Spacing();
    theme::dimWrapped("%s", e.note);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}
}  // namespace

void drawLevelsWindow(App& A, ConfigUi& ui) {
    ImGui::SetNextWindowSize(ImVec2(760, 600), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kLevelsWindowTitle, &A.showLevels)) { ImGui::End(); return; }
    const theme::Palette& p = theme::palette();
    const Config& cfg = *ui.cfg;

    theme::dimWrapped("How close each part of the machine is to the real one. L0 to L2: the Atari's software talks to a "
                      "chip (low-level emulation). H1 and H2: NeoST or your computer answers for it (high-level emulation).");
    for (int i = 0; i < 5; ++i) {
        const Level l = Level(i);
        const float need = ImGui::CalcTextSize(levelTitle(l)).x + ImGui::GetFontSize() * 4.5f;
        if (i && ImGui::GetItemRectMax().x + need < ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x)
            ImGui::SameLine(0.0f, 14.0f);
        theme::chip(levelName(l), levelColor(l));
        theme::tooltip(levelHelp(l));
        ImGui::SameLine(0.0f, 5.0f);
        ImGui::TextDisabled("%s", levelTitle(l));
        theme::tooltip(levelHelp(l));
    }

    static bool onlyPresent = true;
    static char filter[64] = "";
    ImGui::Checkbox("Only what this machine has", &onlyPresent);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##levelfilter", ICON_FA_SEARCH " Filter", filter, sizeof filter);
    const ImGuiTextFilter match(filter);

    if (ImGui::BeginTable("##levels", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersOuter
                                             | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Level  ").x);
        ImGui::TableSetupColumn("Part", ImGuiTableColumnFlags_WidthStretch, 0.34f);
        ImGui::TableSetupColumn("What is modelled", ImGuiTableColumnFlags_WidthStretch, 0.66f);
        ImGui::TableSetupColumn("##now", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Switch to L0   ").x);
        ImGui::TableHeadersRow();
        std::size_t n = 0;
        const LevelEntry* list = levelEntries(n);
        const char* group = "";
        for (std::size_t i = 0; i < n; ++i) {
            const LevelEntry& e = list[i];
            const bool here = present(e.presence, ui);
            const bool keyboard = !std::strncmp(e.id, "keyboard", 8), floppy = !std::strncmp(e.id, "fdc", 3);
            // Une paire commutable se montre entière : son autre moitié est le choix offert.
            if (onlyPresent && !here && !keyboard && !floppy) continue;
            if (!match.PassFilter((std::string(e.group) + " " + e.name + " " + e.modelled).c_str())) continue;
            if (std::strcmp(group, e.group)) {
                group = e.group;
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(1);
                ImGui::TextColored(p.accent, "%s", group);
            }
            ImGui::PushID(e.id);
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); theme::chip(levelName(e.level), here ? levelColor(e.level) : p.dim);
            theme::tooltip(levelHelp(e.level));
            ImGui::TableNextColumn();
            if (here) ImGui::TextUnformatted(e.name); else ImGui::TextDisabled("%s", e.name);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) details(e);
            ImGui::TableNextColumn(); theme::dimWrapped("%s", e.modelled);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) details(e);
            ImGui::TableNextColumn();
            if (here) { theme::led(true, p.ok); ImGui::TextDisabled("in use"); }
            else if (keyboard || floppy) {
                char label[32];
                std::snprintf(label, sizeof label, "Switch to %s", levelName(e.level));
                if (ImGui::SmallButton(label)) {
                    if (keyboard) ui.reqRealKeyboard = cfg.realKeyboard ? 0 : 1;
                    else          ui.reqFastFdc = cfg.fastfdc ? 0 : 1;
                }
                theme::tooltip(keyboard ? "The keyboard restarts; the machine keeps running." : "Takes effect at once.");
            } else ImGui::TextDisabled("not fitted");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}
