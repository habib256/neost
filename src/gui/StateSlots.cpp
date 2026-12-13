// Emplacements d'états et captures d'écran. Voir StateSlots.hpp.
#include "gui/StateSlots.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>

#include "core/Framing.hpp"
#include "core/Machine.hpp"
#include "core/MachinePresets.hpp"
#include "gui/App.hpp"
#include "gui/AppConfig.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/GlHeaders.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "util/Archive.hpp"
#include "util/Png.hpp"

namespace fs = std::filesystem;

namespace {
fs::path sidecar(const std::string& state, const char* ext) { return fs::path(state + ext); }

std::string timeText(std::time_t t, const char* format) {
    char buf[64] = "";
    if (const std::tm* tm = std::localtime(&t)) std::strftime(buf, sizeof buf, format, tm);
    return buf;
}

// Dossier des emplacements et des captures. Sous harnais, rien ne s'écrit chez l'utilisateur.
fs::path userDir(const App& A, const char* name) {
    std::error_code ec;
    fs::path base = fs::path(neost::appconfig::cfgPath(A.exeDir)).parent_path();
    if (A.harnessRun) base = fs::temp_directory_path(ec) / "neost-harness";
    const fs::path dir = fs::absolute(base, ec).lexically_normal() / name;
    fs::create_directories(dir, ec);
    return dir;
}

// Ce qu'on joue, en un nom de fichier sûr partout.
std::string subject(const App& A) {
    const std::string disk = A.machine->fdc.mountedPath(0);
    std::string name = disk.empty() ? std::string("atari") : fs::path(disk).stem().string();
    for (char& c : name) if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
    return name.substr(0, 60);
}

struct Card { bool used = false; std::string when, what; GLuint tex = 0; int w = 0, h = 0; };
std::array<Card, kStateSlots> g_cards;
bool g_stale = true;

void loadCard(const App& A, int slot) {
    Card& c = g_cards[std::size_t(slot)];
    if (c.tex) glDeleteTextures(1, &c.tex);
    c = Card{};
    const std::string path = stateSlotPath(A, slot);
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return;
    c.used = true;
    const auto written = fs::last_write_time(path, ec);
    if (!ec) {
        // C++17 : l'horloge des fichiers n'a pas de conversion, on passe par l'écart à maintenant.
        const auto ago = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - written).count();
        c.when = timeText(std::time(nullptr) - std::time_t(ago), "%d %b %Y, %H:%M");
    }
    std::ifstream note(sidecar(path, ".txt"));
    std::getline(note, c.what);
    std::ifstream png(sidecar(path, ".png"), std::ios::binary);
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(png)), std::istreambuf_iterator<char>());
    std::vector<uint8_t> rgba;
    if (!neost::archive::decodePng(bytes.data(), bytes.size(), 1024, rgba, c.w, c.h)) return;
    glGenTextures(1, &c.tex);
    glBindTexture(GL_TEXTURE_2D, c.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c.w, c.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
}
}  // namespace

std::string stateSlotPath(const App& A, int slot) {
    if (slot <= 0) return neost::appconfig::stateFilePath(A.exeDir);
    return (userDir(A, "states") / ("slot" + std::to_string(slot) + ".state")).string();
}

bool writeScreenPng(App& A, const std::string& path, int maxWidth) {
    const Shifter& sh = A.machine->shifter;
    const uint32_t* px = sh.pixels();
    const int sw = sh.width(), shh = sh.height();
    neost::ContentRegion r{0, 0, sw, shh};
    if (A.autoZoom) { neost::FramingLatch latch = A.framing; r = neost::stContentRegion(sh, latch); }
    if (!px || r.w <= 0 || r.h <= 0 || r.x < 0 || r.y < 0 || r.x + r.w > sw || r.y + r.h > shh) return false;
    int sx = 1, sy = 1;
    neost::displayScale(sh, sx, sy);
    const int fullW = r.w * sx, fullH = r.h * sy;
    const int shrink = maxWidth > 0 ? (fullW + maxWidth - 1) / maxWidth : 1;
    const int w = fullW / shrink, h = fullH / shrink;
    if (w <= 0 || h <= 0) return false;
    std::vector<uint32_t> out(std::size_t(w) * std::size_t(h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint32_t sum[3] = {};                                 // moyenne : une trame tramée reste lisible en petit
            for (int dy = 0; dy < shrink; ++dy)
                for (int dx = 0; dx < shrink; ++dx) {
                    const uint32_t p = px[std::size_t(r.y + (y * shrink + dy) / sy) * std::size_t(sw)
                                          + std::size_t(r.x + (x * shrink + dx) / sx)];
                    sum[0] += (p >> 16) & 0xFF; sum[1] += (p >> 8) & 0xFF; sum[2] += p & 0xFF;
                }
            const uint32_t n = uint32_t(shrink * shrink);
            out[std::size_t(y) * std::size_t(w) + std::size_t(x)] = 0xFF000000u | (sum[0] / n) << 16 | (sum[1] / n) << 8 | (sum[2] / n);
        }
    return neost::png::write(path.c_str(), out.data(), w, h);
}

std::string takeScreenshot(App& A) {
    const fs::path dir = userDir(A, "screenshots");
    std::error_code ec;
    const std::string base = subject(A) + "-" + timeText(std::time(nullptr), "%Y%m%d-%H%M%S");
    fs::path path = dir / (base + ".png");
    for (int i = 2; fs::exists(path, ec) && i < 100; ++i) path = dir / (base + "-" + std::to_string(i) + ".png");
    return writeScreenPng(A, path.string()) ? path.string() : std::string();
}

void noteStateSaved(App& A, int slot) {
    const std::string path = stateSlotPath(A, slot);
    std::error_code ec;
    if (!writeScreenPng(A, sidecar(path, ".png").string(), 400)) fs::remove(sidecar(path, ".png"), ec);
    const Machine& m = *A.machine;
    const MachineType mt = m.machineType();
    const bool fast = mt == MachineType::Tt || m.bus.falconFastRam();
    const neost::MachinePreset* preset = neost::matchMachinePreset(mt, m.bus.ram.size(), fast ? int(m.bus.ttRam.size() >> 20) : 0,
                                                                   m.cpu.falconCpu(), m.cpu.falconCpuMhz(), m.bus.fpu.present);
    const std::string disk = m.fdc.mountedPath(0);
    std::ofstream note(sidecar(path, ".txt"), std::ios::trunc);
    note << (preset ? preset->label : machineLabel(mt)) << ", "
         << (disk.empty() ? std::string("no floppy") : fs::path(disk).filename().string()) << "\n";
    g_stale = true;
}

void drawStatesWindow(App& A) {
    static bool wasOpen = false;
    if (!A.showStates) { wasOpen = false; return; }
    if (!wasOpen) { wasOpen = true; g_stale = true; }
    if (g_stale) { g_stale = false; for (int i = 0; i < kStateSlots; ++i) loadCard(A, i); }

    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize(ImVec2(em * 52, em * 38), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kStatesWindowTitle, &A.showStates)) { ImGui::End(); return; }
    theme::dimWrapped("A state is the whole machine, frozen: go back to it whenever you like. Loading one needs the same model, "
                      "memory and ROM as when it was saved.");
    ImGui::Spacing();
    static int confirm = -1;
    static bool erase = false;
    bool ask = false;
    const float cardW = em * 15.5f, gap = ImGui::GetStyle().ItemSpacing.x, imageH = cardW * 0.625f;
    const int columns = std::max(1, int((ImGui::GetContentRegionAvail().x + gap) / (cardW + gap)));
    for (int i = 0; i < kStateSlots; ++i) {
        const Card& c = g_cards[std::size_t(i)];
        if (i % columns) ImGui::SameLine();
        ImGui::PushID(i);
        ImGui::BeginGroup();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("picture", ImVec2(cardW, imageH));
        const bool hovered = ImGui::IsItemHovered();
        ImDrawList* d = ImGui::GetWindowDrawList();
        const ImVec2 end(at.x + cardW, at.y + imageH);
        d->AddRectFilled(at, end, ImGui::GetColorU32(c.used ? ImVec4(0, 0, 0, 1) : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg)), 4.0f);
        if (c.tex && c.w > 0 && c.h > 0) {
            const float k = std::min(cardW / float(c.w), imageH / float(c.h)), w = float(c.w) * k, h = float(c.h) * k;
            const ImVec2 p(at.x + (cardW - w) * 0.5f, at.y + (imageH - h) * 0.5f);
            d->AddImage(ImTextureRef(ImTextureID(c.tex)), p, ImVec2(p.x + w, p.y + h));
        } else {
            const char* text = c.used ? "no picture" : "empty";
            const ImVec2 size = ImGui::CalcTextSize(text);
            d->AddText(ImVec2(at.x + (cardW - size.x) * 0.5f, at.y + (imageH - size.y) * 0.5f),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), text);
        }
        if (hovered && c.used) d->AddRect(at, end, ImGui::GetColorU32(theme::palette().accent), 4.0f, 0, 2.0f);
        if (clicked && c.used) A.loadSlotReq = i;
        if (c.used) theme::tooltip("Click to go back to this state");
        if (i == 0) ImGui::TextUnformatted("Quick state");
        else        ImGui::Text("Slot %d", i);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", c.when.c_str());
        ImGui::PushClipRect(ImGui::GetCursorScreenPos(), ImVec2(at.x + cardW, at.y + imageH + em * 6), true);
        ImGui::TextDisabled("%s", c.what.empty() ? " " : c.what.c_str());
        ImGui::PopClipRect();
        if (ImGui::SmallButton(i ? (ICON_FA_SAVE " Save in " + std::to_string(i)).c_str() : ICON_FA_SAVE " Save quick")) {
            // L'état rapide s'écrase sans question, comme au clavier.
            if (c.used && i) { confirm = i; erase = false; ask = true; } else A.saveSlotReq = i;
        }
        if (c.used) {
            ImGui::SameLine();
            if (ImGui::SmallButton(ICON_FA_FOLDER_OPEN " Load")) A.loadSlotReq = i;
            ImGui::SameLine();
            if (ImGui::SmallButton(ICON_FA_TIMES)) { confirm = i; erase = true; ask = true; }
            theme::tooltip("Delete this state");
        }
        ImGui::Dummy(ImVec2(cardW, em * 0.4f));
        ImGui::EndGroup();
        ImGui::PopID();
    }
    if (ask) ImGui::OpenPopup("Replace a state");
    if (ImGui::BeginPopupModal("Replace a state", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
        const std::string name = confirm > 0 ? "slot " + std::to_string(confirm) : std::string("the quick state");
        ImGui::Text("%s %s? What it holds will be lost.", erase ? "Delete" : "Save over", name.c_str());
        ImGui::Spacing();
        if (ImGui::Button(erase ? "Delete it" : "Save over it")) {
            if (erase) {
                const std::string path = stateSlotPath(A, confirm);
                std::error_code ec;
                for (const fs::path& f : {fs::path(path), sidecar(path, ".png"), sidecar(path, ".txt")}) fs::remove(f, ec);
                g_stale = true;
            } else A.saveSlotReq = confirm;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::End();
}
