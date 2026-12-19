// =============================================================================
//  TosInstall.cpp — cf. TosInstall.hpp.
//
//  La règle (refus, doublon, nom libre, modèles) vit dans core/FirmwareCatalog
//  (planRomInstall, machinesForTos), testée par neost-selftest ; ici, la copie et la
//  fenêtre. Le choix d'un modèle passe par les mêmes requêtes que le bouton « Use » de la
//  fenêtre ROMs (ConfigUi::pendRom, pendMachine, reqApply) : un redémarrage, au clic.
// =============================================================================
#include "gui/TosInstall.hpp"

#include <cstdio>
#include <filesystem>
#include <vector>

#include "imgui.h"
#include "core/FirmwareCatalog.hpp"
#include "core/MachineType.hpp"
#include "gui/App.hpp"
#include "gui/AppConfig.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/Theme.hpp"
#include "util/ConfigPath.hpp"
#include "util/Log.hpp"

namespace fs = std::filesystem;

namespace {
struct Pending {
    bool open = false;
    std::string from;                       // fichier déposé
    neost::RomImage rom;                    // ce qu'il est
    neost::RomInstall plan;                 // où il est rangé
    std::string error;                      // copie impossible
    std::vector<MachineType> machines;      // modèles qui l'acceptent
};
Pending T;

const char* modelLabel(MachineType m) {
    switch (m) {
    case MachineType::St: case MachineType::MegaSt: return "ST";
    case MachineType::Ste: return "STE";
    case MachineType::MegaSte: return "Mega STE";
    case MachineType::Tt: return "TT030";
    case MachineType::Falcon: return "Falcon030";
    }
    return "ST";
}
}  // namespace

std::string userRomsDir(const App& A) {
    const std::string dir = userRomsDirPath(A);
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

std::string userRomsDirPath(const App& A) {
    // Dossier de configuration de l'utilisateur ($XDG_CONFIG_HOME/neost, ~/.config/neost,
    // %APPDATA%\neost), jamais celui du binaire : une installation portable ou l'arbre de
    // développement y ont le roms/ du paquet ou du dépôt. Sous harnais, le dossier temporaire.
    std::error_code ec;
    fs::path base = neost::cfgpath::userConfigDir(neost::cfgpath::systemProbe());
    if (base.empty()) base = fs::path(neost::appconfig::cfgPath(A.exeDir)).parent_path();
    if (A.harnessRun) base = fs::temp_directory_path(ec) / "neost-harness";
    const fs::path dir = fs::absolute(base, ec).lexically_normal() / "roms";
    return dir.string();
}

void installDroppedTos(App& A, const std::string& path) {
    T = Pending{};
    T.open = true;
    T.from = path;
    T.rom = neost::inspectRom(path);
    const std::string dir = userRomsDir(A);
    std::vector<neost::RomImage> present = neost::scanRoms(A.romsDir);
    for (neost::RomImage& r : neost::scanRoms(dir)) present.push_back(std::move(r));
    T.plan = neost::planRomInstall(T.rom, present, dir);
    if (T.plan.ok && T.plan.copy) {
        std::error_code ec;
        fs::copy_file(path, T.plan.target, fs::copy_options::skip_existing, ec);
        if (ec) T.error = "Cannot copy the image into " + dir + ": " + ec.message();
    }
    if (T.plan.ok && T.error.empty()) T.machines = neost::machinesForTos(T.rom.tos);
    if (neost::log::verbose())
        std::fprintf(stderr, "[tos] dropped %s: %s, %s%s%s\n", fs::path(path).filename().string().c_str(),
                     T.plan.ok ? neost::romLabel(T.rom).c_str() : "refused",
                     T.rom.verdict == neost::RomVerdict::Known ? "known checksum" : "unlisted checksum",
                     T.plan.ok ? (T.plan.copy ? ", copied to " : ", already in ") : "",
                     T.plan.ok ? T.plan.target.c_str() : "");
}

void drawTosInstall(App& A, ConfigUi& ui) {
    if (!T.open) return;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f, vp->WorkPos.y + vp->WorkSize.y * 0.4f),
                            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 28.0f, 0.0f), ImGuiCond_Appearing);
    if (!ImGui::Begin("Install a TOS", &T.open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings
                                                    | ImGuiWindowFlags_NoDocking)) {
        ImGui::End();
        return;
    }
    const theme::Palette& p = theme::palette();
    const std::string name = fs::path(T.from).filename().string();
    if (!T.plan.ok || !T.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, p.warn);
        ImGui::TextWrapped("%s: %s", name.c_str(), T.error.empty() ? T.plan.why.c_str() : T.error.c_str());
        ImGui::PopStyleColor();
        if (ImGui::Button("Close")) T.open = false;
        ImGui::End();
        return;
    }
    ImGui::TextUnformatted(neost::romLabel(T.rom).c_str());
    ImGui::SameLine();
    if (T.rom.verdict == neost::RomVerdict::Known) {
        theme::chip("known", p.ok);
        theme::tooltip("The checksum matches a TOS listed by MAME: the image is intact.");
    } else if (T.rom.tos.emuTos) {
        theme::chip("free", p.info);
    } else {
        theme::chip("unlisted", p.dim);
        theme::tooltip("The right size, with a checksum MAME does not list. It may be fine: MAME lacks several countries.");
    }
    theme::dimWrapped(T.plan.copy ? "Copied to %s" : "Already in %s", T.plan.target.c_str());
    if (T.machines.empty()) {
        theme::dimWrapped("No model of NeoST runs this TOS.");
    } else {
        ImGui::TextUnformatted("Start it on:");
        for (MachineType m : T.machines) {
            ImGui::SameLine();
            ImGui::PushID(int(m));
            if (ImGui::Button(modelLabel(m))) {
                // Comme « Use » dans la fenêtre ROMs : ROM et modèle en attente, un redémarrage.
                ui.pendRom = T.plan.target;
                ui.pendMachine = machineName(m);
                ui.reqApply = true;
                T.open = false;
                if (neost::log::verbose())
                    std::fprintf(stderr, "[tos] start %s on %s\n", T.plan.target.c_str(), machineName(m));
            }
            theme::tooltip("Restarts the Atari as this model, with this TOS");
            ImGui::PopID();
        }
    }
    if (ImGui::Button("Not now")) T.open = false;
    theme::tooltip("The image stays in your roms folder: the ROMs window lists it");
    (void)A;
    ImGui::End();
}
