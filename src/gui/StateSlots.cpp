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
#include "util/Crc32.hpp"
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

std::string safeName(std::string name) {                  // un nom de fichier sûr partout
    for (char& c : name) if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
    return name.substr(0, 60);
}
std::string subject(const App& A) {                       // ce qu'on joue
    const std::string disk = A.machine->fdc.mountedPath(0);
    return disk.empty() ? std::string("atari") : safeName(fs::path(disk).stem().string());
}

GLuint pngTexture(const std::string& path, int& w, int& h) {
    w = h = 0;
    std::ifstream png(path, std::ios::binary);
    if (!png) return 0;
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(png)), std::istreambuf_iterator<char>());
    std::vector<uint8_t> rgba;
    if (!neost::archive::decodePng(bytes.data(), bytes.size(), 1024, rgba, w, h)) return 0;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    return tex;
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
    c.tex = pngTexture(sidecar(path, ".png").string(), c.w, c.h);
}
}  // namespace

std::string userFolder(const App& A, const char* name) { return userDir(A, name).string(); }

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

std::string userFileBase(const App& A, const char* dir) {
    return (userDir(A, dir) / (subject(A) + "-" + timeText(std::time(nullptr), "%Y%m%d-%H%M%S"))).string();
}

std::string takeScreenshot(App& A) {
    const std::string base = userFileBase(A, "screenshots");
    std::error_code ec;
    std::string path = base + ".png";
    for (int i = 2; fs::exists(path, ec) && i < 100; ++i) path = base + "-" + std::to_string(i) + ".png";
    return writeScreenPng(A, path) ? path : std::string();
}

// --- vignettes de la bibliothèque ----------------------------------------------
std::string mediaPicturePath(const App& A, const std::string& media) {
    std::error_code ec;
    const fs::path full = fs::absolute(media, ec).lexically_normal();
    const std::string key = full.generic_string();
    char hex[16];
    std::snprintf(hex, sizeof hex, "-%08x", unsigned(neost::crc32(reinterpret_cast<const uint8_t*>(key.data()), key.size())));
    return (userDir(A, "pictures") / (safeName(full.stem().string()) + hex + ".png")).string();
}

namespace { struct Picture { std::string media; GLuint tex = 0; int w = 0, h = 0; } g_picture; }

void forgetMediaPicture() { g_picture.media.clear(); }

bool mediaPicture(const App& A, const std::string& media, ImTextureID& tex, int& w, int& h) {
    if (g_picture.media != media) {
        if (g_picture.tex) glDeleteTextures(1, &g_picture.tex);
        g_picture = Picture{};
        g_picture.media = media;
        g_picture.tex = pngTexture(mediaPicturePath(A, media), g_picture.w, g_picture.h);
    }
    tex = ImTextureID(g_picture.tex);
    w = g_picture.w; h = g_picture.h;
    return g_picture.tex != 0;
}

void autoMediaPicture(App& A) {
    // Une minute après l'insertion, l'écran montre presque toujours le programme. Une image unie attend encore. Jamais
    // une seconde fois : l'utilisateur peut la remplacer depuis la bibliothèque.
    static std::string disk;
    static long since = 0;
    static bool done = false;
    const std::string now = A.machine->fdc.mountedPath(0);
    if (now != disk) { disk = now; since = A.emuFrame; done = now.empty(); }
    if (done || A.harnessRun || A.kiosk || A.kioskLaunched || A.emuFrame - since < 3000) return;
    since = A.emuFrame - 2500;
    std::error_code ec;
    const std::string path = mediaPicturePath(A, disk);
    if (fs::exists(path, ec)) { done = true; return; }
    const Shifter& sh = A.machine->shifter;
    const uint32_t* px = sh.pixels();
    const std::size_t n = std::size_t(sh.width()) * std::size_t(sh.height());
    if (!px || n == 0) return;
    std::size_t other = 0;
    for (std::size_t i = 0; i < n; i += 7) other += px[i] != px[n / 2];
    if (other * 7 < n / 20) return;                       // moins d'un vingtième de l'écran dessiné
    done = writeScreenPng(A, path, 400);
    if (done) forgetMediaPicture();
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
    note.close();
    std::ofstream setup(stateSetupPath(A, slot), std::ios::trunc);
    Config running = A.cfg;                               // ce qui tourne, pas ce que la page Machine prépare
    running.disk = disk;
    running.diskb = m.fdc.mountedPath(1);
    running.mono = !m.mfp.colorMonitor();
    setup << neost::appconfig::stateSetupText(running);
    g_stale = true;
}

std::string stateSetupPath(const App& A, int slot) { return sidecar(stateSlotPath(A, slot), ".cfg").string(); }

std::string stateSlotSummary(const App& A, int slot) {
    std::ifstream note(sidecar(stateSlotPath(A, slot), ".txt"));
    std::string line;
    std::getline(note, line);
    return line;
}

bool stateNeedsOtherSetup(const App& A, int slot) {
    Config saved = A.cfg, now = A.cfg;
    now.mono = !A.machine->mfp.colorMonitor();
    if (!neost::appconfig::loadStateSetup(stateSetupPath(A, slot), saved)) return false;
    saved.disk = now.disk;                                // l'état porte ses disquettes : elles ne le font jamais refuser
    saved.diskb = now.diskb;
    // Le wakestate non plus : la reprise adopte celui de l'état (loadAdoptingWakeState). Un
    // état refusé pour une autre raison (fichier abîmé) proposait sinon « Switch and load »,
    // qui récrivait neost.cfg et refaisait la machine pour échouer de nouveau.
    saved.wakeState = now.wakeState;
    return neost::appconfig::stateSetupText(saved) != neost::appconfig::stateSetupText(now);
}

void drawStateSwitch(App& A, ConfigUi& ui) {
    if (A.stateSwitchSlot >= 0 && !ImGui::IsPopupOpen("Another machine")) ImGui::OpenPopup("Another machine");
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Another machine", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) return;
    const std::string what = stateSlotSummary(A, A.stateSwitchSlot);
    ImGui::Text("This state comes from another setup%s%s.", what.empty() ? "" : ": ", what.c_str());
    theme::dimWrapped("NeoST can switch to that model, memory, ROM and disks, then load it. What is running now will be lost.");
    ImGui::Spacing();
    if (ImGui::Button("Switch and load")) {
        ui.reqStateSetup = A.stateSwitchSlot;
        A.stateSwitchSlot = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        A.stateSwitchSlot = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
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
    theme::dimWrapped("A state is the whole machine, frozen: go back to it whenever you like, even from another "
                      "Atari model.");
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
                for (const fs::path& f : {fs::path(path), sidecar(path, ".png"), sidecar(path, ".txt"), sidecar(path, ".cfg")}) fs::remove(f, ec);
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
