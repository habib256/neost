// Fenêtre ROMs : ce qu'on a, ce que chaque image fait tourner, ce qui manque. Voir InfoWindows.hpp.
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "core/FirmwareCatalog.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Theme.hpp"
#include "gui/TosInstall.hpp"
#include "gui/UiCommon.hpp"
#include "util/RomProbe.hpp"

namespace fs = std::filesystem;
using namespace neost;

namespace {
struct Scan { bool done = false; std::string dir; std::vector<RomImage> roms; bool keyboard = false; };
Scan g_scan;

// Le dossier roms/ livré (ou celui du dépôt) et celui de l'utilisateur, où vont les TOS déposés
// sur la fenêtre (TosInstall).
void rescan(const std::string& dir, const std::string& user) {
    g_scan = {true, dir, scanRoms(dir), false};
    if (!user.empty() && user != dir) {
        std::error_code ec;
        const bool same = fs::equivalent(dir, user, ec);
        if (!same)
            for (RomImage& r : scanRoms(user)) g_scan.roms.push_back(std::move(r));
    }
    for (const char* name : {"ikbd.rom", "IKBD.ROM"}) {
        std::error_code ec;
        if (fs::exists(fs::path(dir) / name, ec)) g_scan.keyboard = true;
    }
}

// Le TOS que NeoST prend pour ce modèle (pickTosForMachine), parmi les images saines d'une famille.
const RomImage* chosen(MachineType type, bool emuTos, const TosInfo* current, int& count) {
    std::vector<TosInfo> infos;
    std::vector<const RomImage*> from;
    count = 0;
    for (const RomImage& r : g_scan.roms) {
        if (r.tos.emuTos != emuTos || r.verdict > RomVerdict::Unlisted) continue;
        count += tosRunsMachine(r.tos, type);
        infos.push_back(r.tos);
        from.push_back(&r);
    }
    const int i = pickTosForMachine(type, current, infos);
    return i < 0 ? nullptr : from[std::size_t(i)];
}

void verdictChip(const RomImage& r) {
    const theme::Palette& p = theme::palette();
    switch (r.verdict) {
    case RomVerdict::Known:
        theme::chip("known", p.ok);
        theme::tooltip("The checksum matches a TOS listed by MAME: the image is intact.");
        break;
    case RomVerdict::Unlisted:
        if (r.tos.emuTos) { theme::chip("free", p.info); theme::tooltip("EmuTOS, the free TOS shipped with NeoST."); }
        else { theme::chip("unlisted", p.dim);
               theme::tooltip("The right size, with a checksum MAME does not list. It may be fine: MAME lacks several countries."); }
        break;
    case RomVerdict::WrongSize: {
        theme::chip("damaged", p.danger);
        char text[160];
        std::snprintf(text, sizeof text, "This TOS should be %d bytes long; the file has %d. Bytes are missing or were added.",
                      int(expectedTosSize(r.tos.ver)), int(r.tos.size));
        theme::tooltip(text);
        break;
    }
    case RomVerdict::Unreadable: theme::chip("not a TOS", p.warn); break;
    }
}

void firmwareRow(const char* name, bool ok, const char* okText, const char* missText, const char* tip) {
    const theme::Palette& p = theme::palette();
    ImGui::TableNextRow();
    ImGui::TableNextColumn(); ImGui::TextUnformatted(name); theme::tooltip(tip);
    ImGui::TableNextColumn(); theme::chip(ok ? "ready" : "missing", ok ? p.ok : p.dim);
    ImGui::TableNextColumn(); theme::dimWrapped("%s", ok ? okText : missText);
}
}  // namespace

void drawRomsWindow(App& A, ConfigUi& ui) {
    ImGui::SetNextWindowSize(ImVec2(780, 700), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kRomsWindowTitle, &A.showRoms)) { ImGui::End(); return; }
    const std::string user = userRomsDir(A);
    if (!g_scan.done || g_scan.dir != ui.romsDir) rescan(ui.romsDir, user);
    const theme::Palette& p = theme::palette();
    const Config& cfg = *ui.cfg;

    int damaged = 0, atari = 0;
    for (const RomImage& r : g_scan.roms) {
        damaged += r.verdict == RomVerdict::WrongSize;
        atari += !r.tos.emuTos && r.verdict != RomVerdict::Unreadable;
    }
    theme::dimWrapped("NeoST starts with EmuTOS, a free TOS, and needs nothing else. To use Atari's own TOS, drop "
                      "your image on the NeoST window: it is recognised, kept in %s/ and offered to the models that "
                      "accept it. NeoST supplies none.", user.c_str());
    if (ImGui::Button(ICON_FA_REDO " Rescan")) rescan(ui.romsDir, user);
    ImGui::SameLine();
    ImGui::TextDisabled("%d images, %d from Atari", int(g_scan.roms.size()), atari);
    if (damaged) { ImGui::SameLine(); ImGui::TextColored(p.danger, ICON_FA_WARNING " %d damaged", damaged); }

    // --- par machine ---
    theme::heading("For each machine");
    const TosInfo* current = nullptr;
    for (const RomImage& r : g_scan.roms) if (sameRom(cfg.rom, r.path, A.exeDir)) current = &r.tos;
    static constexpr struct { MachineType type; const char* name; const char* id; } kModels[] = {
        {MachineType::St, "ST, Mega ST", "st"}, {MachineType::Ste, "STE", "ste"}, {MachineType::MegaSte, "Mega STE", "megaste"},
        {MachineType::Tt, "TT030", "tt"}, {MachineType::Falcon, "Falcon030", "falcon"}};
    if (ImGui::BeginTable("##models", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Machine", ImGuiTableColumnFlags_WidthStretch, 0.24f);
        ImGui::TableSetupColumn("Atari TOS", ImGuiTableColumnFlags_WidthStretch, 0.46f);
        ImGui::TableSetupColumn("EmuTOS", ImGuiTableColumnFlags_WidthStretch, 0.30f);
        ImGui::TableHeadersRow();
        for (const auto& m : kModels) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(m.name);
            ImGui::TableNextColumn();
            int n = 0, free = 0;
            const RomImage* r = chosen(m.type, false, current, n);
            theme::led(r != nullptr, p.ok);
            if (!r) ImGui::TextDisabled("none");
            else if (n > 1) ImGui::Text("%s, and %d more", romLabel(*r).c_str(), n - 1);
            else ImGui::TextUnformatted(romLabel(*r).c_str());
            ImGui::TableNextColumn();
            const RomImage* e = chosen(m.type, true, current, free);
            theme::led(e != nullptr, p.ok);
            if (e) ImGui::TextUnformatted(e->name.c_str()); else ImGui::TextColored(p.danger, "missing");
        }
        ImGui::EndTable();
    }

    // --- toutes les images ---
    theme::heading("Images");
    static char filter[64] = "";
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##romfilter", ICON_FA_SEARCH " Filter by version, country or machine", filter, sizeof filter);
    const ImGuiTextFilter match(filter);
    const float optional = ImGui::GetTextLineHeightWithSpacing() * 5.0f;
    if (ImGui::BeginTable("##roms", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersOuter
                                           | ImGuiTableFlags_SizingStretchProp,
                          ImVec2(0, std::max(ImGui::GetContentRegionAvail().y - optional, optional * 1.5f)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ROM", ImGuiTableColumnFlags_WidthStretch, 0.34f);
        ImGui::TableSetupColumn("Runs", ImGuiTableColumnFlags_WidthStretch, 0.28f);
        ImGui::TableSetupColumn("Scan", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("60 Hz ").x);
        ImGui::TableSetupColumn("Image", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("not a TOS   ").x);
        ImGui::TableSetupColumn("##use", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("in use   ").x);
        ImGui::TableHeadersRow();
        for (const RomImage& r : g_scan.roms) {
            const std::string label = romLabel(r), runs = romMachines(r.tos);
            if (!match.PassFilter((label + " " + runs + " " + r.name).c_str())) continue;
            ImGui::PushID(r.name.c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(label.c_str());
            char tip[256];
            std::snprintf(tip, sizeof tip, "%s\n%d bytes, CRC-32 %08X", r.name.c_str(), int(r.tos.size), unsigned(r.crc));
            theme::tooltip(tip);
            ImGui::TableNextColumn(); ImGui::TextDisabled("%s", runs.c_str());
            ImGui::TableNextColumn();
            if (r.tos.size >= 512u * 1024) ImGui::TextDisabled("-");
            else if (r.tos.ntsc) { ImGui::TextColored(p.warn, "60 Hz"); theme::tooltip("European demos made for 50 Hz may tear."); }
            else ImGui::TextUnformatted("50 Hz");
            ImGui::TableNextColumn(); verdictChip(r);
            ImGui::TableNextColumn();
            if (sameRom(cfg.rom, r.path, A.exeDir)) ImGui::TextColored(p.accent, ICON_FA_CHECK_CIRCLE " in use");
            else {
                ImGui::BeginDisabled(r.verdict == RomVerdict::Unreadable);
                if (ImGui::SmallButton("Use")) {
                    ui.pendRom = r.path;
                    // Le modèle reste s'il accepte cette ROM ; sinon le premier qui la fait tourner.
                    if (!tosRunsMachine(r.tos, parseMachine(ui.pendMachine)))
                        for (const auto& m : kModels)
                            if (tosRunsMachine(r.tos, m.type)) { ui.pendMachine = m.id; break; }
                    ui.reqApply = true;
                }
                ImGui::EndDisabled();
                theme::tooltip("Restarts the machine with this ROM, on a model that accepts it.");
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    // --- ROM facultatives ---
    theme::heading("Optional ROMs");
    if (ImGui::BeginTable("##optional", 3, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthStretch, 0.28f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("missing    ").x);
        ImGui::TableSetupColumn("c", ImGuiTableColumnFlags_WidthStretch, 0.72f);
        firmwareRow("Keyboard processor", g_scan.keyboard,
                    "ikbd.rom found. Turn it on in Emulation levels.",
                    "ikbd.rom: the 4 KB ROM of the HD6301. Without it, NeoST imitates the keyboard.",
                    "The program inside the Atari's keyboard");
        firmwareRow("Roland MT-32 / CM-32L", ui.mt32Status.find("running") != std::string::npos,
                    ui.mt32Status.c_str(), "Control and PCM ROMs in mt32/. Needed only to hear music written for the module.",
                    "Played by Munt from the module's own ROMs");
        ImGui::EndTable();
    }
    ImGui::End();
}
