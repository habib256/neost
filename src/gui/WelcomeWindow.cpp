// Accueil : de quoi lancer quelque chose en un clic. Voir InfoWindows.hpp.
#include <filesystem>
#include <string>

#include "core/MachinePresets.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Panels.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

namespace fs = std::filesystem;

namespace {
// Démos livrées. Modèle et ROM : ceux des étalons de tools/etalons.json ; EmuTOS FR ou UK donne le 50 Hz qu'elles attendent.
// Un paquet les pose à plat dans disks/ (packaging/stage_free_data.sh, nom « packaged ») ;
// l'arbre des sources les garde sous disks/etalons/ (nom « source »). Le 1040 ST lancé a 1 Mo,
// ce que demandent Closure et la Megademo (constats de MediaPages.cpp).
struct Demo { const char* packaged; const char* source; const char* title; const char* by; const char* what; };
constexpr Demo kDemos[] = {
    {"neost_megademo.st", "etalons/demos/NeoST Megademo - NeoST (ST 1MB).st", "NeoST Megademo", "NeoST",
     "Ten minutes, written for NeoST"},
    {"cuddly_demos.msa", "etalons/cuddly_demos.msa", "The Cuddly Demos", "The Carebears", "A collection, behind a robot menu"},
    {"closure.msa", "etalons/closure.msa", "Closure", "Sync", "Up to 153 colours on screen at once"},
    {"nocooper.msa", "etalons/nocooper.msa", "No Cooper", "1984", "Graphics out to the screen's borders"},
};

fs::path demoFile(const std::string& disksDir, const Demo& d) {
    std::error_code ec;
    for (const char* name : {d.packaged, d.source}) {
        fs::path file = fs::path(disksDir) / name;
        if (fs::is_regular_file(file, ec)) return file;
    }
    return {};
}
}  // namespace

void drawWelcomeWindow(App& A, ConfigUi& ui) {
    if (!A.showWelcome) return;
    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize(ImVec2(em * 46, 0), ImGuiCond_Appearing);
    centerOnce();
    if (!ImGui::Begin(kWelcomeWindowTitle, &A.showWelcome, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.7f);
    ImGui::TextUnformatted("Welcome to NeoST");
    ImGui::PopFont();
    theme::dimWrapped("An Atari ST on your desk, and its whole family. It is already running, behind this window.");

    theme::heading("Watch a demo");
    for (const Demo& d : kDemos) {
        const fs::path file = demoFile(ui.disksDir, d);
        if (file.empty()) continue;
        if (ImGui::Button((std::string(ICON_FA_PLAY " ") + d.title).c_str(), ImVec2(em * 14, 0))) {
            ui.reqStartFloppy = file.string();
            ui.reqStartPreset = "1040st";
            // 50 Hz : la version française si c'est celle qu'on a déjà, la britannique sinon.
            const bool french = ui.cfg && ui.cfg->rom.find("192fr") != std::string::npos;
            ui.reqStartRom = (fs::path(ui.romsDir) / (french ? "etos192fr.img" : "etos192uk.img")).string();
            A.showWelcome = false;
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(d.by);
        ImGui::SameLine(em * 21.5f);
        ImGui::TextDisabled("%s", d.what);
    }

    theme::heading("Or start something of yours");
    if (ImGui::Button(ICON_FA_FOLDER_OPEN " Open a file...", ImVec2(em * 14, 0))) { A.openFileReq = 1; A.showWelcome = false; }
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_COMPACT_DISC " Disk library", ImVec2(em * 14, 0))) { showPanel(A, "library"); A.showWelcome = false; }
    theme::dimWrapped("Floppies (.st .msa .stx .dim .ipf .scp), archives, hard disks, cartridges and TOS images. Dropping a file on the window "
                      "works too.");

    theme::heading("Which Atari?");
    std::size_t n = 0;
    const neost::MachinePreset* all = neost::machinePresets(n);
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    for (std::size_t i = 0; i < n; ++i) {
        const float width = ImGui::CalcTextSize(all[i].label).x + ImGui::GetStyle().FramePadding.x * 2;
        if (i && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width < right) ImGui::SameLine();
        if (ImGui::Button(all[i].label)) ui.reqStartPreset = all[i].id;
        theme::tooltip(all[i].note);
    }
    theme::dimWrapped("Selecting a model restarts the machine.");

    theme::heading("Good to know");
    ImGui::BulletText("Click the screen to give the mouse to the Atari; middle click takes it back.");
    ImGui::BulletText("F11 turns the arrows and the right Alt key into a joystick.");
    ImGui::BulletText("Ctrl+Alt+D inserts the next disk of the game.");
    ImGui::BulletText("Ctrl+Alt+K finds any command, setting or window.");
    ImGui::BulletText("NeoST starts on EmuTOS, a free system. A few programs want Atari's own TOS:");
    ImGui::SameLine();
    if (ImGui::SmallButton("ROMs...")) { showPanel(A, "roms"); A.showWelcome = false; }
    ImGui::Separator();
    if (ImGui::Checkbox("Show this at every start", &A.cfg.uiWelcomeAlways)) ui.cfgDirty = true;
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - em * 5);
    if (ImGui::Button("Close", ImVec2(em * 6, 0))) A.showWelcome = false;
    ImGui::End();
}
