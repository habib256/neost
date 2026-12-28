// =============================================================================
//  ConfigWindow.cpp — cf. ConfigWindow.hpp.
//
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/ConfigWindow.hpp"
#include "gui/StScreenView.hpp"
#include "gui/SettingsIndex.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <utility>

#include "imgui.h"

#include "audio/Audio.hpp"
#include "audio/MidiDeviceProfiles.hpp"
#include "audio/MidiInHost.hpp"
#include "audio/Mt32Synth.hpp"
#include "audio/GmSynth.hpp"
#include "core/Machine.hpp"
#include "core/VideoGlue.hpp"   // glue::envWakeState (NEOST_WS)
#include "core/MachinePresets.hpp"
#include "core/TosChoice.hpp"
#include "gui/App.hpp"
#include "gui/CrtUi.hpp"
#include "gui/JoyMap.hpp"
#include "gui/MediaPages.hpp"
#include "gui/Panels.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "util/Log.hpp"
#include "io/JoystickInput.hpp"
#include "io/MediaScan.hpp"
#include "net/NatBackend.hpp"

namespace fs = std::filesystem;
using namespace neost::appconfig;   // profileFileName / listProfiles, comme dans main.cpp



// Fenêtre autonome : les disquettes sont des supports manipulés en jouant, pas un
// réglage matériel. Les requêtes restent consommées par la boucle principale.
void drawDiskLibraryWindow(App& A, ConfigUi& ui) {
    ImGui::SetNextWindowSize(ImVec2(680, 520), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(kDiskLibraryWindowTitle, &A.showFloppy)) {
        ImGui::End();
        return;
    }
    const std::string_view status = A.stateMsgFrames > 0 ? std::string_view(A.stateMsg) : std::string_view();
    drawDiskLibraryPage(A, ui, archiveCacheRoot(A.exeDir), status);
    ImGui::End();
}

// Les profils gardent des chemins relatifs au paquet, le sélecteur peut
// aussi recevoir une ROM externe homonyme ou un lien vers la même image.
bool sameRom(const std::string& a, const std::string& b, const std::string& exeDir) {
    if (a == b) return true;
    std::error_code ec;
    return fs::equivalent(resolveData(a, exeDir), resolveData(b, exeDir), ec);
}

const char* machineLabel(MachineType t) {
    switch (t) {
        case MachineType::Falcon:  return "Falcon030";
        case MachineType::Tt:      return "TT030";
        case MachineType::St:      return "ST";
        case MachineType::MegaSt:  return "Mega ST";
        case MachineType::Ste:     return "STE";
        case MachineType::MegaSte: return "Mega STE";
    }
    return "STE";
}

bool machineForcedByTos(const std::string& requested, MachineType real,
                        std::string& why, std::string& advice) {
    // Lecture SILENCIEUSE de cfg.machine : parseMachine journalise une valeur inconnue,
    // et ceci est appelé à chaque trame par la barre d'état. Même défaut (STE).
    const MachineType req = requested == "falcon" ? MachineType::Falcon
                          : requested == "tt" ? MachineType::Tt
                          : requested == "st"      ? MachineType::St
                          : requested == "megast"  ? MachineType::MegaSt
                          : requested == "megaste" ? MachineType::MegaSte : MachineType::Ste;
    if (req == real) return false;
    // Les deux bascules de Machine::adjustMachineForTos (comme Hatari) : TOS ≤ 1.04
    // ne connaît pas le STE → ST ; TOS 1.06/1.62 n'existent que pour le STE → STE.
    if (real == MachineType::St && machineIsSte(req)) {
        why = req == MachineType::MegaSte ? "this TOS cannot run a Mega STE"
                                          : "this TOS cannot run an STE";
        advice = "Pick an STE ROM (EmuTOS 256 KB, TOS 1.62 or 2.06) on the ROM / TOS page.";
    } else if (real == MachineType::Ste && req == MachineType::MegaSte) {
        // Mega STE ramené en STE : TOS < 2.00 (1.06, 1.62), qui ignore cache/SCU/16 MHz.
        // « Pick an ST ROM » était faux ici : il faut une ROM Mega STE.
        why = "this TOS cannot run a Mega STE";
        advice = "Pick a Mega STE ROM (TOS 2.06 or EmuTOS 256 KB) on the ROM / TOS page.";
    } else if (real == MachineType::Ste) {
        why = "this TOS is STE-only";
        advice = "Pick an ST ROM (TOS 1.00-1.04, EmuTOS 192 KB) on the ROM / TOS page.";
    } else {
        why = "set by the TOS";
        advice = "The TOS in ROM decides the model: change it on the ROM / TOS page.";
    }
    return true;
}

// Choisir une machine choisit aussi un TOS qui la fait tourner (demande de l'auteur,
// 2026-11-13). Sans cela, « STE » avec tos102uk démarrait en ST sans qu'on le voie
// vraiment (adjustMachineForTos) : Systematic Error plantait en deux bombes sur le
// blitter absent. Si le TOS en attente convient, on n'y touche pas ; sinon on prend
// dans roms/ le meilleur candidat (core/TosChoice.hpp : même famille, même pays, TOS
// d'origine de la machine). Aucun candidat : on laisse la ROM, et l'avertissement
// « Running as … » de la page le dira après Apply.
// Même liste pour le choix automatique et la page de configuration.
static std::vector<fs::path> tosPaths(const std::string& romsDir) {
    std::error_code ec;
    std::vector<fs::path> paths;
    fs::directory_iterator it(romsDir, fs::directory_options::skip_permission_denied, ec), end;
    while (!ec && it != end) {
        std::error_code ec2;
        if (it->is_regular_file(ec2)) {
            std::string ext = it->path().extension().string();
            for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
            if (ext == ".img" || ext == ".rom") {
                std::string name = it->path().filename().string();
                for (auto& ch : name) ch = (char)std::tolower((unsigned char)ch);
                if (name != "ikbd.rom") paths.push_back(it->path());
            }
        }
        it.increment(ec);
    }
    std::sort(paths.begin(), paths.end(), [](const fs::path& a, const fs::path& b) {
        std::string x = a.filename().string(), y = b.filename().string();
        for (auto& ch : x) ch = (char)std::tolower((unsigned char)ch);
        for (auto& ch : y) ch = (char)std::tolower((unsigned char)ch);
        return x < y;
    });
    return paths;
}

// Les deux dossiers de TOS : roms/ (paquet ou dépôt) d'abord, puis celui de l'utilisateur, où
// « Install a TOS » range les images déposées. À égalité, pickTosForMachine garde le premier.
static bool distinctRomsDir(const std::string& romsDir, const std::string& userDir) {
    std::error_code ec;
    if (userDir.empty() || !fs::is_directory(userDir, ec)) return false;
    return !fs::equivalent(romsDir, userDir, ec);
}
static std::vector<fs::path> tosPaths(const std::string& romsDir, const std::string& userDir) {
    std::vector<fs::path> paths = tosPaths(romsDir);
    if (distinctRomsDir(romsDir, userDir))
        for (fs::path& p : tosPaths(userDir)) paths.push_back(std::move(p));
    return paths;
}

static void scanRoms(const std::string& romsDir, const std::string& userDir, std::vector<fs::path>& ok,
                     std::vector<neost::TosInfo>& infos) {
    for (const auto& p : tosPaths(romsDir, userDir)) {
        neost::TosInfo t;
        if (neost::readTosInfo(p.string(), t)) { infos.push_back(t); ok.push_back(p); }
    }
}

void scanTosImages(const std::string& romsDir, const std::string& userDir, std::vector<std::string>& paths,
                   std::vector<neost::TosInfo>& infos) {
    std::vector<fs::path> ok;
    scanRoms(romsDir, userDir, ok, infos);
    for (const fs::path& p : ok) paths.push_back(p.string());
}

// TOS d'un modèle de la barre d'outils : la règle est dans le cœur (pickTosForPreset :
// TOS d'Atari d'origine, à défaut l'EmuTOS de sa taille, pays de la ROM courante).
std::string pickRomForPreset(const std::string& romsDir, const std::string& curRom,
                             const neost::MachinePreset& p, const std::string& userRomsDir, int country) {
    neost::TosInfo cur;
    const bool haveCur = neost::readTosInfo(curRom, cur);
    if (country >= 0) { cur.country = country; cur.ntsc = country == 0; }
    std::vector<fs::path> ok;
    std::vector<neost::TosInfo> infos;
    scanRoms(romsDir, userRomsDir, ok, infos);
    const int i = neost::pickTosForPreset(p, haveCur ? &cur : nullptr, infos);
    return i < 0 ? std::string() : ok[static_cast<std::size_t>(i)].string();
}

static void pickRomForMachine(ConfigUi& ui, const std::string& machineId, const std::string& exeDir) {
    ui.romAutoNote.clear();
    const MachineType m = parseMachine(machineId);
    neost::TosInfo cur;
    const bool haveCur = neost::readTosInfo(resolveData(ui.pendRom, exeDir), cur);
    if (haveCur && neost::tosRunsMachine(cur, m)) return;
    std::vector<fs::path> ok;
    std::vector<neost::TosInfo> infos;
    scanRoms(ui.romsDir, ui.userRomsDir, ok, infos);
    const int i = neost::pickTosForMachine(m, haveCur ? &cur : nullptr, infos);
    if (i < 0) {
        ui.romAutoNote = "No TOS for this model in " + ui.romsDir + "/"
                       + (distinctRomsDir(ui.romsDir, ui.userRomsDir) ? " or " + ui.userRomsDir + "/" : std::string())
                       + " - ROM left unchanged.";
        return;
    }
    ui.pendRom = ok[static_cast<std::size_t>(i)].string();
    ui.romAutoNote = "ROM switched to " + ok[static_cast<std::size_t>(i)].filename().string()
                   + " to match this model.";
}

// L'inverse de pickRomForMachine (page ROM) : choisir une ROM qui ne fait pas tourner
// le modèle coché recale le modèle (core/TosChoice.hpp, pickMachineForTos). Sans cela,
// tos102uk choisi sous « STE » faisait rétrograder la machine à l'Apply, et seul un
// message du terminal le disait (relevé par l'auteur, 2026-11-13).
static void pickMachineForRom(ConfigUi& ui) {
    ui.romAutoNote.clear();
    neost::TosInfo t;
    if (!neost::readTosInfo(ui.pendRom, t)) return;
    const MachineType cur = parseMachine(ui.pendMachine);
    const MachineType m = neost::pickMachineForTos(cur, t);
    if (m == cur) return;
    ui.pendMachine = machineName(m);
    ui.pendMem = ramLabel(machineRamBytes(m, parseRamBytes(ui.pendMem)));
    ui.romAutoNote = std::string("Model switched to ") + machineLabel(m) + " to match this TOS.";
}

// ---------------------------------------------------------------------------------------
//  Résolution de démarrage du Falcon (page Screen)
// ---------------------------------------------------------------------------------------
// Le mot Vsetmode des octets 28-29 de la NVRAM est le mode que TOS 4 et EmuTOS posent au
// démarrage : c'est ce qu'écrit « Set Video » sur un vrai Falcon, et ce que reprennent les
// programmes du dossier AUTO (FreeMiNT, XaAES sans screendev).
// [C] EmuTOS desk/deskrez.c:60-81 @ 05285e51 : les 21 modes du dialogue de résolution, en
//     codage VGA ; VERTICAL a le sens inverse sur RGB/TV (doublage ↔ entrelacé).
// [C] EmuTOS bios/videl.c:917-950 @ 05285e51 (vfixmode) : passage VGA ↔ RGB/TV, bit
//     VERTICAL des modes ST, moniteur mono ramené à ST haute.
// [C] EmuTOS desk/deskrez.c:193-197 : pas de true color en 80 colonnes sur VGA.
// [C] EmuTOS bios/videl.c:417-427 et tables vga/pal/other_init_table : overscan ×1,2 en
//     largeur, et 240/480 lignes au lieu de 200/400 (vdb/vde), en PAL comme en NTSC ;
//     ignoré sur VGA.
namespace {
constexpr uint16_t kVidVertical = 0x100, kVidCompat = 0x80, kVidOverscan = 0x40,
                   kVidPal = 0x20, kVidVga = 0x10, kVid80Col = 0x08;
constexpr uint16_t kFalconRezBases[] = {
    0x08, 0x09, 0x0A, 0x0B, 0x0C,             // 80 col. : 640 × 480 (VGA) ou 640 × 400 (RGB)
    0x108, 0x109, 0x10A, 0x10B, 0x10C,        // 80 col. : 640 × 240 ou 640 × 200
    0x01, 0x02, 0x03, 0x04,                   // 40 col. : 320 × 480 ou 320 × 400
    0x101, 0x102, 0x103, 0x104,               // 40 col. : 320 × 240 ou 320 × 200
    0x88, 0x189, 0x182 };                     // ST haute, ST moyenne, ST basse

// Mode réel d'une entrée du dialogue pour un moniteur couleur (vfixmode d'EmuTOS).
uint16_t falconRezMode(uint16_t base, bool vga, uint16_t options) {
    uint16_t m = vga ? uint16_t(base | kVidVga) : uint16_t(base ^ kVidVertical);
    if (m & kVidCompat) {
        const bool stHigh = (m & 7) == 0;
        // VGA : VERTICAL levé pour ST moyenne et basse ; RGB/TV : levé pour ST haute.
        m = (stHigh != vga) ? uint16_t(m | kVidVertical) : uint16_t(m & ~kVidVertical);
    }
    return uint16_t(m | options);
}

std::string falconRezLabel(uint16_t m) {
    static const char* const kColours[] = { "2 colours", "4 colours", "16 colours", "256 colours",
                                             "true colour (65536)" };
    const unsigned bpp = m & 7u;
    int w, h;
    const char* st = nullptr;
    if (m & kVidCompat) {
        st = bpp == 0 ? "ST high" : bpp == 1 ? "ST medium" : "ST low";
        w = bpp == 2 ? 320 : 640;
        h = bpp == 0 ? 400 : 200;
    } else {
        w = (m & kVid80Col) ? 640 : 320;
        if (m & kVidVga) {
            h = (m & kVidVertical) ? 240 : 480;
        } else {
            h = (m & kVidVertical) ? 400 : 200;
            if (m & kVidOverscan) { w = w * 12 / 10; h = h * 12 / 10; }
        }
    }
    char buf[96];
    std::snprintf(buf, sizeof buf, "%d x %d, %s%s%s%s", w, h, kColours[bpp < 5 ? bpp : 4],
                  st ? " (" : "", st ? st : "", st ? ")" : "");
    return buf;
}

void falconBootRezUi(ConfigUi& ui, const std::string& monitor) {
    ImGui::Separator();
    ImGui::TextDisabled("Boot resolution");
    if (monitor == "mono") {
        ImGui::TextWrapped("640 x 400, 2 colours (ST high): the only mode of an SM124.");
        return;
    }
    const auto& nv = ui.machine->bus.falconNvram();
    const uint16_t cur = uint16_t(nv.byte(28) << 8 | nv.byte(29));
    const bool vga = monitor == "vga";
    // PAL et overscan sont des options du moniteur RGB/TV ; sur VGA, le bit PAL (VGA 50 Hz)
    // est gardé tel quel et l'overscan n'a pas d'effet.
    uint16_t options = uint16_t(cur & (vga ? kVidPal : (kVidPal | kVidOverscan)));
    constexpr uint16_t optMask = kVidPal | kVidOverscan;
    // Le mot de la NVRAM ramené au moniteur branché, comme le fait vfixmode au démarrage
    // (le mot d'usine $0082 n'a pas le bit VGA : sur VGA, c'est ST basse).
    uint16_t norm = uint16_t(cur & 0x1FF);
    if (vga != ((norm & kVidVga) != 0)) norm ^= uint16_t(kVidVertical | kVidVga);
    if (norm & kVidCompat) {
        const bool stHigh = (norm & 7) == 0;
        norm = (stHigh != vga) ? uint16_t(norm | kVidVertical) : uint16_t(norm & ~kVidVertical);
    }
    int selected = -1;
    for (int i = 0; i < int(std::size(kFalconRezBases)); ++i)
        if ((falconRezMode(kFalconRezBases[i], vga, 0) & ~optMask) == (norm & ~optMask)) selected = i;
    const std::string preview = selected >= 0 ? falconRezLabel(falconRezMode(kFalconRezBases[selected], vga, options))
                                              : "(not a mode of this monitor)";
    int pick = -1;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##falconrez", preview.c_str())) {
        for (int i = 0; i < int(std::size(kFalconRezBases)); ++i) {
            const uint16_t base = kFalconRezBases[i];
            if (vga && (base & kVid80Col) && (base & 7) == 4 && !(base & kVidCompat)) continue;
            const std::string label = falconRezLabel(falconRezMode(base, vga, options));
            if (ImGui::Selectable(label.c_str(), i == selected)) pick = i;
            if (i == selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (!vga) {
        bool pal = options & kVidPal, over = options & kVidOverscan;
        bool optCh = ImGui::Checkbox("PAL (50 Hz)##falconrez", &pal);
        ImGui::SameLine();
        optCh |= ImGui::Checkbox("Overscan##falconrez", &over);
        if (optCh) {
            options = uint16_t((pal ? kVidPal : 0) | (over ? kVidOverscan : 0));
            if (pick < 0) pick = selected >= 0 ? selected : 0;
        }
    }
    if (pick >= 0) {
        const uint16_t m = falconRezMode(kFalconRezBases[pick], vga, options);
        if (m != cur) ui.reqFalconBootMode = m;
    }
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Written to the NVRAM (Vsetmode word %04X, bytes 28-29), as Set Video does on a "
                       "real Falcon; changing it restarts the machine. A desktop INF that saved another "
                       "mode takes over once GEM starts.", cur);
    ImGui::PopStyleColor();
}
}  // namespace

void seedPendingHardware(ConfigUi& ui) {
    if (ui.pendInit || !ui.cfg) return;
    const Config& cfg = *ui.cfg;
    ui.pendMachine = cfg.machine; ui.pendMem = cfg.mem;
    ui.pendRom = cfg.rom;         ui.pendFpu = cfg.fpu;
    ui.pendFpuModel = cfg.fpuModel;
    ui.pendTtRamMiB = cfg.ttRamMiB;
    ui.pendTtFloppyDd = cfg.ttFloppyDd;
    ui.pendQuartz = cfg.quartz;
    ui.pendWakeState = cfg.wakeState;
    ui.pendInit = true;
}

// Réglage choisi dans la recherche : sa page l'amène dans la vue à la trame suivante.
static bool g_scrollToFind = false;

void drawConfigWindow(App& A, ConfigUi& ui) {
    ImGui::SetNextWindowSize(ImVec2(560, 520), ImGuiCond_FirstUseEver);
    // Une entrée « Page... » des menus doit MONTRER la page : ancrée en onglet derrière
    // une autre fenêtre (Floppies par défaut), la fenêtre restait cachée et le clic
    // semblait sans effet. Le focus sélectionne l'onglet dans son groupe.
    if (A.cfgFocusReq) { ImGui::SetNextWindowFocus(); A.cfgFocusReq = false; }
    if (!ImGui::Begin(ICON_FA_COG " Configuration", &A.showCfg)) { ImGui::End(); return; }

    const Config& cfg = *ui.cfg;
    // Semis des champs « en attente » : à la première ouverture, et après chaque
    // application (l'appelant remet pendInit à false).
    seedPendingHardware(ui);

    // Les préréglages d'ici (520 ST, 1040 STE, Mega STE) ont cédé la place au menu des
    // modèles de la barre d'outils (core/MachinePresets.hpp), le 2026-12-09.

    // ── Colonne de navigation + page ──────────────────────────────────────
    struct Page { ConfigPage id; const char* icon; const char* name; const char* group; };
    static constexpr Page kPages[] = {
        {kCfgMachine, ICON_FA_DESKTOP, "Machine", "Computer"},      {kCfgMem, ICON_FA_MEMORY, "Memory", "Computer"},
        {kCfgRom, ICON_FA_MICROCHIP, "ROM and TOS", "Computer"},    {kCfgEmul, ICON_FA_BOLT, "Emulation", "Computer"},
        {kCfgWorkstation, ICON_FA_DESKTOP, "Workstation", "Computer"},
        {kCfgHd, ICON_FA_HDD, "Hard disks", "Storage"},             {kCfgCart, ICON_FA_COMPACT_DISC, "Cartridge", "Storage"},
        {kCfgScreen, ICON_FA_PALETTE, "Screen", "Screen and sound"}, {kCfgSound, ICON_FA_VOLUME_UP, "Sound", "Screen and sound"},
        {kCfgMidi, ICON_FA_MUSIC, "MIDI", "Screen and sound"},
        {kCfgInput, ICON_FA_GAMEPAD, "Mouse, joysticks", "Ports"},  {kCfgNet, ICON_FA_WIFI, "Network", "Ports"},
        {kCfgDongle, ICON_FA_KEY, "Dongles", "Ports"},
        {kCfgInterface, ICON_FA_BRUSH, "Interface", "NeoST"},       {kCfgProfiles, ICON_FA_STAR, "Profiles", "NeoST"},
        {kCfgKiosk, ICON_FA_EXPAND, "Kiosk", "NeoST"},
    };
    static_assert(sizeof kPages / sizeof *kPages == kCfgCount);
    // Hauteur réservée au pied de page : le message « à jour » tient sur deux lignes
    // dans une fenêtre étroite — sans la deuxième, il déborde sous le bord.
    const float footH = ImGui::GetFrameHeightWithSpacing() + 2.0f * ImGui::GetTextLineHeightWithSpacing();
    static char query[64] = "";
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##cfgsearch", ICON_FA_SEARCH " Find a setting", query, sizeof query, ImGuiInputTextFlags_EscapeClearsAll);
    // Ancrée sur le côté, la fenêtre est étroite : la navigation se réduit aux icônes et laisse la place à la page.
    const bool narrow = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 42.0f;
    ImGui::BeginChild("##cfgNav", ImVec2(ImGui::GetFontSize() * (narrow ? 2.2f : 10.5f), -footH), ImGuiChildFlags_None,
                      narrow ? ImGuiWindowFlags_NoScrollbar : ImGuiWindowFlags_None);   // la molette fait défiler les icônes
    const char* group = "";
    const Page* shown = &kPages[0];
    for (const Page& page : kPages) {
        if (std::strcmp(group, page.group)) {
            if (!narrow) theme::heading(page.group); else if (*group) ImGui::Separator();
            group = page.group;
        }
        ImGui::PushID(int(page.id));
        if (ImGui::Selectable("##page", A.cfgPage == page.id)) { A.cfgPage = page.id; A.cfgFind.clear(); query[0] = 0; }
        ImGui::SameLine(ImGui::GetStyle().ItemSpacing.x);
        ImGui::TextColored(A.cfgPage == page.id ? theme::palette().accent : theme::palette().dim, "%s", page.icon);
        if (narrow) theme::tooltip(page.name);
        else { ImGui::SameLine(ImGui::GetFontSize() * 2.2f); ImGui::TextUnformatted(page.name); }
        ImGui::PopID();
        if (A.cfgPage == page.id) shown = &page;
    }
    ImGui::EndChild();
    ImGui::SameLine();
    // Barre de défilement HORIZONTALE : les noms de dumps sont longs par nature
    // (« st/Blood Money (1989)(Psygnosis)[cr Delight][m Superior][t].st ») et la
    // fenêtre est étroite quand elle est ancrée sur le côté — sans elle, la moitié
    // du nom est simplement invisible, sans aucun moyen d'aller la voir.
    bool workstationChanged = false, workstationCanApply = false;
    ImGui::BeginChild("##cfgPage", ImVec2(0, -footH), true, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.3f);
    ImGui::TextUnformatted(query[0] ? "Settings found" : shown->name);
    ImGui::PopFont();
    ImGui::Separator();
    // Les textes se plient à la largeur VISIBLE ; la barre horizontale ne reste que pour les libellés qu'on ne plie pas.
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);

    // Ne commencer une ligne partagée que si le prochain contrôle tient en entier.
    const auto sameLineIfRoom = [](float width) {
        const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width <= right)
            ImGui::SameLine();
    };
    const auto buttonWidth = [](const char* label) {
        return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    };
    const auto itemWidth = [](float maxWidth) {
        ImGui::SetNextItemWidth(std::min(maxWidth, ImGui::GetContentRegionAvail().x));
    };

    if (!A.cfgFind.empty()) {
        static int foundOn = -1;
        static std::string found;
        if (found != A.cfgFind) { found = A.cfgFind; foundOn = A.cfgPage; }
        if (foundOn != A.cfgPage) { A.cfgFind.clear(); found.clear(); }       // on a changé de page
        else theme::chip((ICON_FA_SEARCH "  " + A.cfgFind).c_str(), theme::palette().accent);
    }
    if (query[0]) {
        int hits = 0;
        for (const SettingEntry& s : kSettings) {
            if (!settingMatches(s, query)) continue;
            const char* where = "";
            for (const Page& page : kPages) if (page.id == s.page) where = page.name;
            ImGui::PushID(hits++);
            const float width = std::min(ImGui::CalcTextSize(s.label).x, ImGui::GetContentRegionAvail().x);
            if (ImGui::Selectable(s.label, false, 0, ImVec2(width, 0))) {
                A.cfgPage = s.page; A.cfgFind = s.label; query[0] = 0; g_scrollToFind = true;
            }
            ImGui::PopID();
            sameLineIfRoom(ImGui::CalcTextSize(where).x);
            theme::dimWrapped("%s", where);
        }
        if (!hits) ImGui::TextDisabled("No setting matches.");
    } else switch (A.cfgPage) {
    case kCfgMachine: {
        // Le modèle qui TOURNE, pas celui qui est demandé : c'est la ROM qui a le dernier
        // mot (adjustMachineForTos), et le dire ici évite de rechoisir STE en boucle.
        {
            const MachineType real = ui.machine->machineType();
            std::string why, advice;
            if (machineForcedByTos(cfg.machine, real, why, advice)) {
                ImGui::TextColored(theme::palette().warn, ICON_FA_WARNING " Running as %s (%s)",
                                   machineLabel(real), why.c_str());
                ImGui::TextDisabled("%s", advice.c_str());
            } else {
                ImGui::Text("Running as %s", machineLabel(real));
            }
            ImGui::Separator();
        }
        ImGui::TextDisabled("Machine model");
        static const char* labels[] = { "ST", "Mega ST", "STE", "Mega STE", "TT030", "Falcon030" };
        static const char* ids[]    = { "st", "megast", "ste", "megaste", "tt", "falcon" };
        for (size_t i = 0; i < IM_ARRAYSIZE(ids); ++i)
            if (ImGui::RadioButton(labels[i], ui.pendMachine == ids[i])) {
                // Re-cliquer le modèle déjà coché le recale aussi : une config enregistrée
                // « ste » + tos102uk (qui tourne en ST) se répare d'un clic.
                ui.pendMachine = ids[i];
                ui.pendMem = ramLabel(machineRamBytes(parseMachine(ui.pendMachine), parseRamBytes(ui.pendMem)));
                pickRomForMachine(ui, ui.pendMachine, A.exeDir);
            }
        if (!ui.romAutoNote.empty())
            ImGui::TextColored(theme::palette().info, ICON_FA_INFO_CIRCLE " %s", ui.romAutoNote.c_str());
        ImGui::Separator();
        // Carte SFP004 du Mega ST, socket MC68881 du Mega STE (cf. Fpu.hpp), coprocesseur facultatif du Falcon
        // (--fpu du headless) ; le TT a toujours le sien. Ailleurs il n'y a rien à
        // peupler et « not found » est le comportement fidèle.
        const bool fpuSocket = ui.pendMachine == "megast" || ui.pendMachine == "megaste" || ui.pendMachine == "falcon";
        ImGui::BeginDisabled(!fpuSocket);
        ImGui::Checkbox(ui.pendMachine == "falcon" ? "Populate the FPU socket (Falcon030)"
                          : ui.pendMachine == "megast" ? "Fit the SFP004 card (MC68881, 16 MHz)"
                                                       : "Populate the MC68881 FPU socket", &ui.pendFpu);
        ImGui::EndDisabled();
        if (!fpuSocket && ui.pendMachine != "tt")
            ImGui::TextDisabled("(FPU: Mega ST, Mega STE and Falcon030 only)");
        // Modèle du coprocesseur du 68030 : MC68882 par défaut, MC68881 au choix.
        if (ui.pendMachine == "tt" || ui.pendMachine == "falcon") {
            ImGui::BeginDisabled(ui.pendMachine == "falcon" && !ui.pendFpu);
            if (ImGui::RadioButton("MC68882##fpu", ui.pendFpuModel != "68881")) ui.pendFpuModel = "68882";
            ImGui::SameLine();
            if (ImGui::RadioButton("MC68881##fpu", ui.pendFpuModel == "68881")) ui.pendFpuModel = "68881";
            ImGui::EndDisabled();
        }
        ImGui::Separator();
        // Quartz maître (core/Pacing.hpp) : change le rapport CPU/MFP, la cadence réelle et
        // l'audio, pas le compte des cycles. Défaut PAL : toutes les références y sont prises.
        ImGui::TextDisabled("Master quartz");
        // Le TT n'a qu'un oscillateur de 32,215905 MHz (Machine::resolveQuartz) : le
        // choix ne s'applique pas à ce profil.
        if (ui.pendMachine == "tt") {
            ImGui::TextWrapped("TT030: single 32.215905 MHz oscillator, whatever the "
                               "ROM region. The choice below applies to ST models.");
        }
        {
            static const char* qids[] = { "pal", "32042", "32216", "auto" };
            static const char* qlabels[] = { "32.084988 MHz (PAL, default)",
                                             "32.0424 MHz (STF / Mega ST)",
                                             "32.215905 MHz (NTSC STE/Mega STE)",
                                             "Auto (machine + ROM region)" };
            for (int i = 0; i < 4; ++i) {
                if (ImGui::RadioButton(qlabels[i], ui.pendQuartz == qids[i])) ui.pendQuartz = qids[i];
                if (i == 1) theme::tooltip("NTSC STF and some PAL STF or Mega ST machines.");
            }
            ImGui::TextWrapped("Measured on real machines (HWTST): 8.021 MHz on PAL STE and "
                               "most STFM, 8.010 MHz on some STF and Mega ST, 8.054 MHz on "
                               "an NTSC Mega STE. Changes the CPU/MFP timer ratio.");
        }
        ImGui::Separator();
        // Wakestate vidéo (Shifter::setWakeState) : ST et Mega ST seulement ; la valeur reste
        // gardée sur les autres modèles. Appliqué au redémarrage à froid, comme sur le fer.
        {
            // Le modèle qui TOURNERA : sans changement en attente, celui qui tourne (un TOS
            // ≤ 1.04 fait d'un STE demandé un ST, adjustMachineForTos) ; sinon le modèle
            // choisi, dont le choix a aussi pris un TOS qui le fait tourner.
            const bool pendIsCurrent = ui.pendMachine == cfg.machine && sameRom(ui.pendRom, cfg.rom, A.exeDir);
            const bool hasWs = machineHasWakeState(pendIsCurrent && ui.machine ? ui.machine->machineType()
                                                                                : parseMachine(ui.pendMachine));
            // Trouvé par la recherche : amené dans la vue une fois (la page Machine est longue).
            if (std::exchange(g_scrollToFind, false) && A.cfgFind == "Video wake state") ImGui::SetScrollHereY(0.2f);
            ImGui::TextDisabled("Video wake state (ST, Mega ST)");
            ImGui::BeginDisabled(!hasWs);
            static const char* wlabels[] = { "WS1", "WS2", "WS3 (default)", "WS4" };
            for (int i = 1; i <= 4; ++i) {
                if (i > 1) ImGui::SameLine();
                if (ImGui::RadioButton(wlabels[i - 1], ui.pendWakeState == i)) ui.pendWakeState = i;
            }
            ImGui::EndDisabled();
            if (!hasWs) ImGui::TextDisabled("(STE, Mega STE, TT and Falcon have no wake state)");
            ImGui::TextWrapped("Fixed at power-on on a real ST: the MMU and GLUE clocks start in one "
                               "of four alignments. It changes what a few overscan and sync-switch "
                               "screens show. Keep WS3 unless a demo needs another.");
            if (glue::envWakeState())
                ImGui::TextColored(theme::palette().warn, "NEOST_WS=%d is set: it wins for this session "
                                   "and is not saved.", glue::envWakeState());
            else if (A.machine && machineHasWakeState(A.machine->machineType())
                     && A.machine->shifter.wakestate() != cfg.wakeState)
                ImGui::TextColored(theme::palette().warn, "Running WS%d, taken from a restored state.",
                                   A.machine->shifter.wakestate());
        }
        ImGui::Separator();
        ImGui::TextWrapped("Picking a model also picks a TOS that runs it from roms/ "
                           "(same family and country when possible). A TOS ≤ 1.04 booted "
                           "on an STE/Mega STE switches NeoST to ST mode (like Hatari): "
                           "those TOS versions know nothing of the extra hardware.");
        break;
    }
    case kCfgMem: {
        ImGui::TextDisabled("ST-RAM");
        // 2176/2560 KB : banque 0 de 2 Mo + banque 1 de 128/512 Ko (combinaisons MMU réelles).
        static const char* mlabels[] = { "256 KB", "512 KB", "1 MB", "2 MB",
                                         "2176 KB (2 MB + 128 KB)", "2.5 MB (2 MB + 512 KB)", "4 MB", "10 MB", "14 MB" };
        static const char* mids[]    = { "256k", "512k", "1m", "2m", "2176k", "2560k", "4m", "10m", "14m" };
        const MachineType model = parseMachine(ui.pendMachine);
        for (unsigned i = 0; i < sizeof(mids) / sizeof(*mids); ++i) {
            const auto bytes = parseRamBytes(mids[i]);
            if (machineRamBytes(model, bytes) == bytes && ImGui::RadioButton(mlabels[i], ui.pendMem == mids[i]))
                ui.pendMem = mids[i];
        }
        if (model == MachineType::Tt) {
            ImGui::Separator();
            ImGui::TextDisabled("TT-RAM");
            ImGui::RadioButton("None", &ui.pendTtRamMiB, 0);
            ImGui::RadioButton("4 MB##tt", &ui.pendTtRamMiB, 4);
            ImGui::RadioButton("16 MB##tt", &ui.pendTtRamMiB, 16);
            // Au-delà de 16 Mio : cartes de tiers (Machine::setTtRamSize, notice Storm).
            // Elegant Machinery (Evolution) en exige plus de 16 (CASE_STUDIES.md). Jusqu'à
            // 1 024 Mio comme --tt-ram ; une autre taille de neost.cfg (tout multiple de 4 Mio)
            // garde son bouton, pour ne pas être remplacée en silence.
            static const int kTtSizes[] = {32, 64, 128, 256, 512, 1024};
            bool listed = ui.pendTtRamMiB == 0 || ui.pendTtRamMiB == 4 || ui.pendTtRamMiB == 16;
            for (int mib : kTtSizes) {
                char label[32];
                std::snprintf(label, sizeof label, "%d MB##tt", mib);
                ImGui::RadioButton(label, &ui.pendTtRamMiB, mib);
                listed = listed || ui.pendTtRamMiB == mib;
            }
            if (!listed) {
                char label[48];
                std::snprintf(label, sizeof label, "%d MB (neost.cfg)##tt", ui.pendTtRamMiB);
                ImGui::RadioButton(label, true);
            }
            ImGui::TextDisabled("Atari boards: 4 or 16 MB. 32 to 1024 MB: third-party boards.");
            if (ui.pendTtRamMiB > 256)
                ImGui::TextDisabled("Host memory and save states carry the whole TT-RAM.");
            // Lecteur de disquette : HD 1,44 Mo avec l'AJAX (défaut) ou DD 720 Ko des
            // premiers TT (docs/TT_BRINGUP.md, « Lecteur de disquette DD ou HD »).
            ImGui::Separator();
            ImGui::TextDisabled("Floppy drive");
            if (ImGui::RadioButton("1.44 MB HD (AJAX)", !ui.pendTtFloppyDd)) ui.pendTtFloppyDd = false;
            if (ImGui::RadioButton("720 KB DD (early TT)", ui.pendTtFloppyDd)) ui.pendTtFloppyDd = true;
            break;
        }
        ImGui::Separator();
        if (model == MachineType::Falcon) {
            // [B] Atari Falcon030 Service Guide C303062-001, § 1.0-1.1 : 1, 4 ou 14 Mo
            // (machineRamBytes) ; pas de TT-RAM. L'aide « 512 KB = the 1985 machine » ne le
            // concernait pas. 640 × 480 × 2 octets = 600 Kio : calcul, pas une mesure.
            if (cfg.falconCpu == "dfb1") {
                ImGui::TextDisabled("DFB1 local SDRAM");
                ImGui::RadioButton("64 MB##dfb1", &ui.pendTtRamMiB, 64);
                ImGui::RadioButton("128 MB##dfb1", &ui.pendTtRamMiB, 128);
                break;
            }
            ImGui::TextWrapped("Falcon030: 1, 4 or 14 MB of ST-RAM on the motherboard, "
                               "no TT-RAM. A 640x480 true colour screen alone takes 600 KB "
                               "of it.");
            break;
        }
        ImGui::TextWrapped("512 KB = the 1985 machine. Many games from 1989 on, and most "
                           "cracks/depackers, require 1 MB: with 512 KB they give no "
                           "warning, they just go haywire (black screen frozen after "
                           "the intro).");
        break;
    }
    case kCfgRom: {
        if (!ui.romAutoNote.empty())
            ImGui::TextColored(theme::palette().info, ICON_FA_INFO_CIRCLE " %s", ui.romAutoNote.c_str());
        // Une ligne par image : roms/ (paquet ou dépôt), puis le roms/ de l'utilisateur, où
        // « Install a TOS » range les images déposées.
        auto romRow = [&](const fs::path& p) {
            const std::string name = p.filename().string();
            const bool selected = sameRom(ui.pendRom, p.string(), A.exeDir);
            // RadioButton ne replie pas son libellé. Séparer le nom cliquable
            // pour que les noms longs restent lisibles dans le panneau ancré.
            ImGui::PushID(name.c_str());
            const bool clicked = ImGui::RadioButton(("##" + name).c_str(), selected);   // libellé : harnais
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            const float available = ImGui::GetContentRegionAvail().x;
            ImGui::TextUnformatted(name.c_str());
            if ((clicked || ImGui::IsItemClicked()) && !selected) {
                ui.pendRom = p.string();
                pickMachineForRom(ui);
            }
            ImGui::PopID();

            neost::TosInfo info;
            const auto model = parseMachine(ui.pendMachine);
            std::string note;
            ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            if (!neost::readTosInfo(p.string(), info)) note = "Unreadable TOS header";
            else if (const char* tgt = tosUnsupportedMachine(info.ver, info.emuTos, info.size, model)) {
                note = std::string("Requires ") + tgt + " hardware";
                color = theme::palette().danger;
            } else if (!machineHas68030(model)) {
                note = info.ntsc ? "60 Hz NTSC" : "50 Hz PAL";
                if (info.ntsc) color = theme::palette().warn;
            }
            if (!note.empty()) {
                // SameLine au-delà de la limite de repli mettait un caractère par ligne.
                if (ImGui::CalcTextSize(name.c_str()).x + ImGui::GetStyle().ItemSpacing.x
                    + ImGui::CalcTextSize(note.c_str()).x <= available)
                    ImGui::SameLine();
                ImGui::TextColored(color, "%s", note.c_str());
            }
        };
        std::error_code ec;
        ImGui::TextDisabled("TOS images in %s/", fs::path(ui.romsDir).lexically_normal().string().c_str());
        if (fs::is_directory(ui.romsDir, ec)) {
            for (const auto& p : tosPaths(ui.romsDir)) romRow(p);
        } else {
            ImGui::TextDisabled("(roms/ folder not found)");
        }
        if (distinctRomsDir(ui.romsDir, ui.userRomsDir)) {
            const std::vector<fs::path> mine = tosPaths(ui.userRomsDir);
            if (!mine.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("Your TOS images in %s/", ui.userRomsDir.c_str());
                for (const auto& p : mine) {
                    ImGui::PushID("user");
                    romRow(p);
                    ImGui::PopID();
                }
            }
        }
        ImGui::Separator();
        if (machineHas68030(parseMachine(ui.pendMachine)))
            ImGui::TextWrapped("The video mode and monitor determine the scan rate.");
        else ImGui::TextWrapped("The TOS header gives the default colour scan rate. "
                                "European demos designed for 50 Hz may look torn at 60 Hz.");
        break;
    }
    case kCfgHd:
        drawHardDiskPage(ui);
        break;
    case kCfgCart:
        drawCartPage(ui.cartsDir, ui.machine->bus.mountedCartPath(),
                     ui.reqMountCart, ui.reqEjectCart);
        break;
    case kCfgNet:
        drawNetworkPage(ui.cfg && ui.cfg->modem, ui.machine->ne2000.enabled(),
                        ui.machine->netUsbeeEnabled(),
                        !ui.machine->bus.mountedCartPath().empty(),
                        ui.cfg && ui.cfg->slirp, NatBackend::available(),
                        ui.reqModem, ui.reqEther, ui.reqNetUsbee, ui.reqNat, ui);
        break;
    // ── Dongles ───────────────────────────────────────────────────────────────
    // Tout ce qui se branchait sur un port pour qu'un logiciel le sonde : les clés du
    // port cartouche (io/CartridgeKey.hpp) et un périphérique par autre port
    // (io/PortDevices.hpp) — modèle physique : ils coexistent.
    case kCfgDongle: {
        ImGui::TextDisabled("CARTRIDGE PORT KEY (/ROM3 $FB0000, invisible to TOS)");
        int dk = cfg.dongle == "cubase2" ? 1 : cfg.dongle == "cubase3" ? 2 : cfg.dongle == "auto" ? 3
               : cfg.dongle == "notator" ? 4 : 0;
        bool dkCh = false;
        auto keyRadio = [&](const char* label, int value, bool inlineChoice) {
            if (inlineChoice) sameLineIfRoom(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x
                                            + ImGui::CalcTextSize(label).x);
            dkCh |= ImGui::RadioButton(label, &dk, value);
        };
        keyRadio("None##key", 0, false);
        keyRadio("Red key (Cubase 3.1)", 2, true);
        theme::tooltip("Cubase 3.1, Score and Audio.");
        keyRadio("Black key (Cubase 2.01)", 1, false);
        keyRadio("Auto (red/black)", 3, true);
        keyRadio("C-Lab key (Notator / Creator)", 4, false);
        theme::tooltip("C-Lab Unitor-N.");
        if (dkCh) ui.reqDongle = dk;
        ImGui::TextDisabled("  PAL16R8 / 5C060 / EP600 state machines (MiSTery + TPH equations).");
        ImGui::TextDisabled("  Cubase Lite needs none. Black key: clocked by every CPU bus cycle - best effort.");
        // Observabilité : ce que la clé a vu. Le jour où un logiciel dit « dongle not
        // found », c'est ici qu'on regarde d'abord (puis --key-log / --key-replay).
        if (ui.machine->dongle.attached()) {
            const auto& k = ui.machine->dongle;
            ImGui::Text("  Probes: %u   last byte: $%02X   state: $%04X%s",
                        unsigned(k.probes()), unsigned(k.lastByte()), unsigned(k.state()),
                        k.model() == CartridgeKey::Model::Notator ? (k.armed() ? "   armed" : "   not armed") : "");
        }
        ImGui::Separator();

        ImGui::TextDisabled("ONE DEVICE PER PORT (they coexist, like real hardware)");
        static const char* const portNames[] = { "Joystick 0 (mouse port)", "Joystick 1", "RS-232", "Printer", "Cartridge button" };
        for (int pi = 0; pi < int(PortDevices::Port::Count); ++pi) {
            const auto port = PortDevices::Port(pi);
            const PortDevices::Device cur = ui.machine->ports.at(port);
            ImGui::PushID(pi);
            theme::dimWrapped("%s", portNames[pi]);
            itemWidth(260.0f);
            if (ImGui::BeginCombo("##port", PortDevices::label(cur))) {
                for (int di = 0; di < int(PortDevices::Device::Count); ++di) {
                    const auto d = PortDevices::Device(di);
                    if (!PortDevices::fits(port, d)) continue;   // seulement le port de son jeu
                    if (ImGui::Selectable(PortDevices::label(d), cur == d)) { ui.reqPlugPort = pi; ui.reqPlugDev = di; }
                }
                ImGui::EndCombo();
            }
            ImGui::PopID();
        }
        ImGui::Spacing();
        if (ui.machine->ports.hasButton()) {
            const bool mf = ui.machine->ports.at(PortDevices::Port::CartButton) == PortDevices::Device::Multiface;
            if (ImGui::Button(mf ? "Press FREEZE button" : "Press RIPPER button")) ui.reqPortButton = true;
            theme::dimWrapped(mf ? "Pulls GPIP7 (monitor) low until the next VBL. Load the ROM as a cartridge."
                                 : "Pulls RI (GPIP6) until the next VBL. Load the ROM as a cartridge.");
        }
        ImGui::TextWrapped("Joystick keys override the directions the IKBD reports (Leader Board: up+down "
                           "at once; Cricket & co: an oscillator) - a game only looks at one port, plug the "
                           "key where it expects it. Serial keys drive CTS/DCD from RTS/DTR. Pro Sound "
                           "Designer is not a key: an 8-bit DAC on the printer port (Wings of Death / "
                           "Lethal Xcess on an STF), with its own fader on the Sound page. disks/dongles.txt "
                           "plugs keys automatically when a matching disk is mounted. Protocols from Steem "
                           "SSE and WinUAE; not emulated (no public dump): Log 3, Pro-24, Avalon, Zodiac.");
        break;
    }

    case kCfgScreen: {
        ImGui::TextDisabled("Atari monitor");
        // Falcon : quatre moniteurs, lus par TOS sur les straps M1:M0 de $FF8006.
        if (ui.machine && ui.machine->machineType() == MachineType::Falcon) {
            const std::string cur = !ui.color ? "mono" : ui.cfg->falconMonitor;
            static const char* const fids[] = { "vga", "rgb", "tv", "mono" };
            static const char* const flabels[] = { "VGA", "RGB (SC1224-type)", "TV (RF/composite)",
                                                   "Mono (SM124-type)" };
            for (int i = 0; i < 4; ++i)
                if (ImGui::RadioButton(flabels[i], cur == fids[i]) && cur != fids[i])
                    ui.reqFalconMonitor = fids[i];
            ImGui::TextDisabled("(changing the monitor restarts the machine)");
            falconBootRezUi(ui, cur);
            ImGui::Separator();
            if (ImGui::Checkbox("Auto zoom (adaptive framing)", &A.autoZoom)) ui.cfgDirty = true;
            ImGui::Separator();
            ImGui::TextDisabled("CRT look");
            bool crtChanged = false;
            drawCrtControls(A, crtChanged);
            if (crtChanged) ui.cfgDirty = true;
            break;
        }
        const bool tt = ui.machine && ui.machine->machineType() == MachineType::Tt;
        if (ImGui::RadioButton(tt ? "VGA (color)" : "Color (low/medium res)", ui.color))
            ui.reqMonitor = 1;
        if (ImGui::RadioButton(tt ? "ECL (TT high)" : "Mono (high res)", !ui.color))
            ui.reqMonitor = 0;
        ImGui::Separator();
        // Même cadrage adaptatif que la borne : l'écran cale sa zone de contenu sur la
        // hauteur disponible, les bordures inutilisées sortent du cadre, et une
        // ouverture de bordure (démo overscan) rend le cadre entier.
        if (ImGui::Checkbox("Auto zoom (adaptive framing)", &A.autoZoom)) ui.cfgDirty = true;
        ImGui::TextDisabled("Picture shape");
        if (drawPictureShape(A)) ui.cfgDirty = true;
        ImGui::Separator();
        ImGui::TextDisabled("CRT look");
        bool crtChanged = false;
        drawCrtControls(A, crtChanged);
        if (crtChanged) ui.cfgDirty = true;
        break;
    }
    case kCfgSound: {
        ImGui::TextDisabled("Master volume (host output, independent of the emulated LMC1992)");
        int pct = int(ui.volume * 100.0f + 0.5f);
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::SliderInt("##vol", &pct, 0, 100, "%d %%")) ui.reqVolume = float(pct) / 100.0f;
        if (ImGui::IsItemDeactivatedAfterEdit()) ui.volumeDone = true;
        ImGui::SameLine();
        if (ImGui::SmallButton(ui.volume <= 0.0f ? "Unmute" : "Mute")) {
            ui.reqVolume = (ui.volume <= 0.0f) ? 1.0f : 0.0f;
            ui.volumeDone = true;
        }
        // Sortie écoutée du Falcon et du TT : la prise que l'on écoute sur la vraie machine.
        // Le haut-parleur interne est mono et coupé par le bit 6 du port A du PSG
        // (neost::mixEmulatedFrame) ; les autres profils n'ont qu'une sortie.
        if (ui.machine && ui.cfg && (ui.machine->machineType() == MachineType::Falcon
                                     || ui.machine->machineType() == MachineType::Tt)) {
            ImGui::Separator();
            if (ui.machine->machineType() == MachineType::Falcon) {
                ImGui::TextDisabled("Falcon030 sound heard");
                static const char* const ids[] = { "headphone", "monitor", "speaker" };
                static const char* const labels[] = { "Headphone jack (stereo)", "Monitor speaker",
                                                      "Internal speaker (mono)" };
                for (int i = 0; i < 3; ++i)
                    if (ImGui::RadioButton(labels[i], ui.cfg->falconOutput == ids[i]) && ui.cfg->falconOutput != ids[i])
                        ui.reqFalconOutput = ids[i];
            } else {
                ImGui::TextDisabled("TT030 sound heard");
                static const char* const ids[] = { "line", "speaker" };
                static const char* const labels[] = { "Line out (RCA jacks, stereo)",
                                                      "Internal speaker (mono)" };
                for (int i = 0; i < 2; ++i)
                    if (ImGui::RadioButton(labels[i], ui.cfg->ttOutput == ids[i]) && ui.cfg->ttOutput != ids[i])
                        ui.reqTtOutput = ids[i];
            }
            ImGui::TextDisabled("(the internal speaker is muted while PSG port A bit 6 is high)");
        }
        ImGui::Separator();
        // Réglage MÉMORISÉ (drivesound=) — il ne l'était pas : la case se cochait, se
        // décochait, et repartait à « on » au lancement suivant.
        const bool falcon = ui.machine && ui.machine->machineType() == MachineType::Falcon;
        ImGui::BeginDisabled(!ui.driveSoundAvail);
        if (ImGui::Checkbox("Floppy drive sound", &ui.driveSound)) ui.cfgDirty = true;
        ImGui::EndDisabled();
        if (!ui.driveSoundAvail)
            ImGui::TextDisabled("Floppy drive effects unavailable.");
        // Deux jeux d'échantillons (roms/drivesound/) : Steem SSE par défaut, MAME au choix.
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Drive sounds:");
        ImGui::SameLine();
        if (ImGui::RadioButton("Steem SSE##drivesoundset", !ui.driveSoundMame) && ui.driveSoundMame) ui.reqDriveSoundSet = 0;
        theme::tooltip("Samples of a real Epson SMD-480L drive, by Stefan jL, from Steem SSE");
        ImGui::SameLine();
        if (ImGui::RadioButton("MAME##drivesoundset", ui.driveSoundMame) && !ui.driveSoundMame) ui.reqDriveSoundSet = 1;
        theme::tooltip("The 3.5-inch drive samples of MAME (CC0): motor start and stop, steps, four seek speeds");
        ImGui::Separator();
        theme::dimWrapped("Audio latency is set at launch with --audio-latency MS. Changing it "
                          "during playback would rebuild the audio buffer.");
        ImGui::Text("Target cushion: %u ms", Audio::effectiveLatencyMs(uint32_t(cfg.audioLatencyMs), falcon));
        // --- Mixeur : un fader par source de NeoST ---------------------------------
        ImGui::Separator();
        ImGui::TextDisabled("Mixer (per-source gains, 100 %% = as on the hardware)");
        {
            auto fader = [&](const char* label, float& v, bool enabled, const char* why) {
                int pct = int(v * 100.0f + 0.5f);
                ImGui::BeginDisabled(!enabled);
                ImGui::PushID(label);
                theme::dimWrapped("%s", label);
                itemWidth(220.0f);
                if (ImGui::SliderInt("##gain", &pct, 0, 200, "%d %%")) { v = float(pct) / 100.0f; ui.mixDirty = true; }
                if (ImGui::IsItemDeactivatedAfterEdit()) ui.mixDone = true;
                ImGui::PopID();
                ImGui::EndDisabled();
                if (!enabled && why) theme::dimWrapped("%s", why);
            };
            const bool isSte = ui.machine && (ui.machine->machineType() == MachineType::Ste
                                               || ui.machine->machineType() == MachineType::MegaSte);
            fader("YM2149 (PSG)", ui.mixYm, true, nullptr);
            fader("DMA sound (STE)", ui.mixDma, isSte, "(ST: no DMA sound)");
            fader("Floppy drive", ui.mixDrive, ui.driveSoundAvail, "(unavailable)");
            fader("Roland MT-32 / CM-32L", ui.mixMt32, Mt32Synth::available(), "(no libmt32emu)");
            // Le DLSMusicDevice macOS sort HORS mixeur (AUGraph → sortie système) :
            // le fader ne vaut que pour le chemin TinySoundFont, mixé ici.
            if (!MidiOutHost::synthAvailable())
                fader("Built-in GM synth", ui.mixGm, GmSynth::available(), "(no SoundFont)");
            fader("Pro Sound DAC (printer port)", ui.mixDac, ui.machine && ui.machine->ports.usesPortBDac(), "(none plugged - Dongles page)");
            if (ImGui::SmallButton("Reset mixer")) {
                ui.mixYm = ui.mixDma = ui.mixDrive = ui.mixMt32 = ui.mixDac = ui.mixGm = 1.0f; ui.mixDirty = ui.mixDone = true;
            }
        }
        ImGui::Separator();
        ImGui::TextDisabled("MIDI OUT has its own page (MIDI).");
        break;
    }

    // ── MIDI ──────────────────────────────────────────────────────────────────
    // Page à part : la sortie MIDI n'est pas un réglage de volume, c'est un CÂBLAGE
    // vers l'extérieur — et elle est le meilleur moyen d'entendre correctement du
    // General MIDI, que le MT-32 ne sait pas jouer (cf. la note sur les cartes).
    case kCfgMidi: {
        ImGui::TextDisabled("MIDI OUT of the ST (ACIA 6850)");
        ImGui::Separator();

        // Liste des appareils À AFFICHER : ce qui est branché MAINTENANT, PLUS ce que
        // la config mémorise mais qui est absent. Un appareil débranché ne doit pas
        // disparaître de l'écran — sinon son réglage semble s'être évaporé.
        //
        // `cfgIdx` relie chaque ligne à SON entrée de configuration via l'appariement
        // (identifiant d'abord, nom ensuite, jamais deux fois le même point) : c'est ce
        // qui permet à deux appareils du même modèle — donc de même NOM — d'avoir
        // chacun sa ligne et son réglage.
        struct DevRow { std::string name, uid, label; bool plugged; int cfgIdx; };
        auto buildRows = [](const std::vector<neost::midi::Endpoint>& have,
                            const std::vector<neost::midi::Wanted>& conf) {
            const std::vector<int> pick = neost::midi::matchEndpoints(conf, have);
            std::vector<DevRow> rows;
            for (std::size_t e = 0; e < have.size(); ++e) {
                int owner = -1;
                for (std::size_t w = 0; w < conf.size(); ++w)
                    if (pick[w] == int(e)) { owner = int(w); break; }
                rows.push_back({have[e].name, have[e].uid,
                                neost::midi::displayLabel(have, e), true, owner});
            }
            // Mémorisés mais introuvables : ils gardent leur ligne, marquée.
            for (std::size_t w = 0; w < conf.size(); ++w)
                if (pick[w] < 0) rows.push_back({conf[w].name, conf[w].uid, conf[w].name, false, int(w)});
            return rows;
        };
        const auto isLive = [](const DevRow& row, const std::vector<neost::midi::OpenEndpoint>& open) {
            return row.cfgIdx >= 0 && std::any_of(open.begin(), open.end(), [&](const auto& ep) {
                return ep.configIndex == std::size_t(row.cfgIdx) && ep.name == row.name && ep.uid == row.uid;
            });
        };

        // ⚠ L'identifiant ImGui d'une ligne est son INDEX, jamais son nom : deux lignes
        // homonymes partageraient sinon le même ID et leurs cases se piloteraient l'une
        // l'autre. Deux appareils du même MODÈLE donnent exactement ce cas.
        int rowId = 0;

        // Rangée de 16 canaux. Boutons plutôt que cases à cocher : à cette densité
        // c'est le NUMÉRO qu'on cherche des yeux, pas la case.
        auto channelRow = [&](uint16_t& mask) {
            bool changed = false;
            for (int ch = 0; ch < 16; ++ch) {
                ImGui::PushID(ch);
                const bool on = ((mask >> ch) & 1) != 0;
                if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.50f, 0.28f, 1.f));
                char lbl[8]; std::snprintf(lbl, sizeof lbl, "%d", ch + 1);
                const float width = std::max(26.0f, buttonWidth("16"));
                if (ch > 0) sameLineIfRoom(width);
                if (ImGui::Button(lbl, ImVec2(width, 0))) {
                    mask = uint16_t(mask ^ (1u << ch)); changed = true;
                }
                if (on) ImGui::PopStyleColor();
                ImGui::PopID();
            }
            sameLineIfRoom(buttonWidth("all"));
            if (ImGui::SmallButton("all"))  { mask = 0xFFFF; changed = true; }
            sameLineIfRoom(buttonWidth("none"));
            if (ImGui::SmallButton("none")) { mask = 0;      changed = true; }
            return changed;
        };

        // (a bis) DESTINATIONS MATÉRIELLES — un AIGUILLAGE. Le port virtuel ci-dessus
        // est PASSIF : il attend qu'un logiciel s'y abonne, et un expandeur ne
        // s'abonne à rien. Ici, chaque appareil reçoit les canaux qu'on lui donne :
        // « instrument 1 de Cubase vers le piano logiciel, instrument 2 vers la
        // groovebox », sans toucher au réglage des appareils eux-mêmes.
        // ⚠ Gardé par destinationsAvailable(), PAS par portAvailable() : Windows n'a
        // pas de port virtuel (il y faut un pilote tiers) mais pilote parfaitement
        // les appareils branchés. L'ancienne garde cachait, sous Windows, la seule
        // moitié qui marche — la page MIDI y était vide de bout en bout.
        if (MidiOutHost::destinationsAvailable()) {
            ImGui::TextDisabled("Hardware devices - which channels go where");
            std::vector<neost::midi::Wanted> conf;
            for (const auto& d : cfg.midiOutDevices) conf.push_back({d.name, d.uid});
            std::vector<Config::MidiOutDev> next;      // l'état voulu, reconstruit
            bool changed = false;
            for (const auto& r : buildRows(ui.midiOutDevs, conf)) {
                const bool on = r.cfgIdx >= 0;
                uint16_t mask = on ? cfg.midiOutDevices[std::size_t(r.cfgIdx)].channels : uint16_t(0xFFFF);
                const bool live = isLive(r, ui.midiOutOpen);

                ImGui::PushID(rowId++);
                bool want = on;
                if (ImGui::Checkbox("##on", &want)) changed = true;
                ImGui::SameLine();
                if (on && !live && r.plugged)  ImGui::TextDisabled("%s  (opening)", r.label.c_str());
                else if (on && !r.plugged)     ImGui::TextDisabled("%s  (not connected)", r.label.c_str());
                else                           ImGui::TextUnformatted(r.label.c_str());
                if (want) {
                    ImGui::Indent(24.f);
                    if (channelRow(mask)) changed = true;
                    // Profil d'appareil CONNU : pose le masque d'un clic au lieu de
                    // seize. L'infobulle donne le plan complet — pour un Circuit
                    // Tracks, savoir que les 4 drums partagent le canal 10 et se
                    // distinguent par la NOTE est ce qui manque au moment de
                    // séquencer, pas au moment de câbler.
                    if (const auto* prof = neost::midi::profileFor(r.name)) {
                        if (ImGui::SmallButton(prof->label)) { mask = prof->channels; changed = true; }
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", prof->detail);
                    }
                    ImGui::Unindent(24.f);
                    next.push_back({r.name, mask, r.uid});
                }
                ImGui::PopID();
            }
            if (changed) { ui.reqMidiOut = next; ui.reqMidiIn = cfg.midiInDevices; ui.midiDevsDirty = true; }
            if (ui.midiOutDevs.empty() && cfg.midiOutDevices.empty())
                ImGui::TextDisabled("  Nothing plugged in right now.");
            else
                ImGui::TextDisabled("  System messages (clock, SysEx) always go to all.");
            // Windows n'a AUCUNE API pour créer un port MIDI que les autres
            // applications voient : ni winmm, ni WinRT MIDI 1.0. Le dire, et dire
            // quoi installer, vaut mieux qu'une case grisée sans explication — le
            // port d'un pilote loopMIDI apparaît ensuite dans la liste ci-dessus
            // comme n'importe quel appareil, et en source côté MIDI IN.
            if (!MidiOutHost::portAvailable())
                ImGui::TextDisabled("  No virtual port on Windows: install loopMIDI,\n"
                                    "  its port then shows up in this list (and in MIDI IN).");
        }
        ImGui::Separator();

        // (b) Synthé GM intégré : DLSMusicDevice sous macOS, TinySoundFont ailleurs
        // (banque .sf2 — TimGM6mb livrée dans roms/gm/, ou une banque système).
        {
            bool gm = cfg.midiOutGm;
            if (ImGui::Checkbox("Built-in General MIDI synth", &gm)) ui.reqMidiOutGm = gm ? 1 : 0;
            if (MidiOutHost::synthAvailable())
                ImGui::TextDisabled("  Apple DLSMusicDevice, nothing to install.");
            else
                ImGui::TextDisabled("  SoundFont: %s  -  %s", cfg.gmSoundFont.c_str(),
                                    ui.gmStatus.empty() ? "(off)" : ui.gmStatus.c_str());
        }
        ImGui::Separator();

        // (c) MT-32 / CM-32L.
        if (Mt32Synth::available()) {
            bool mt = cfg.midiOutMt32;
            if (ImGui::Checkbox("Roland MT-32 / CM-32L (Munt, emulated)", &mt))
                ui.reqMidiOutMt32 = mt ? 1 : 0;
            const int cur = cfg.mt32Model == "mt32" ? 1 : cfg.mt32Model == "cm32l" ? 2 : 0;
            ImGui::TextDisabled("  Model:"); ImGui::SameLine();
            if (ImGui::RadioButton("Auto", cur == 0))   ui.reqMt32Model = 0; ImGui::SameLine();
            if (ImGui::RadioButton("MT-32", cur == 1))  ui.reqMt32Model = 1; ImGui::SameLine();
            if (ImGui::RadioButton("CM-32L", cur == 2)) ui.reqMt32Model = 2;
            ImGui::TextDisabled("  ROMs: %s  -  %s", cfg.mt32Roms.c_str(),
                                ui.mt32Status.empty() ? "(off)" : ui.mt32Status.c_str());
            ImGui::TextDisabled("  Auto = CM-32L if its ROMs are there.");
            ImGui::TextDisabled("  For era patches (Cubase .ALL, 1991).");
            ImGui::TextColored(ImVec4(1.f, .7f, .35f, 1.f),
                               "  GM files play WRONG here: LA map != GM map.");
        } else {
            ImGui::TextDisabled("Roland MT-32 / CM-32L: built without libmt32emu.");
        }
        ImGui::Separator();

        // MIDI IN : la source matérielle, puis la fiche de bouclage (jusqu'ici cachée
        // dans le menu Machine).
        // Avance de livraison : l'arbitrage gigue/latence, rendu à l'utilisateur.
        // Le témoin d'octets en retard est ce qui rend le réglage utilisable — sans
        // lui, on baisse à l'aveugle jusqu'à ce que « ça sonne bizarre ».
        {
            int lead = cfg.midiLeadMs;
            theme::dimWrapped("Output lead (ms)");
            itemWidth(220.0f);
            if (ImGui::SliderInt("##midi-lead", &lead, 0, 100)) ui.reqMidiLead = lead;
            if (ui.midiLateBytes)
                ImGui::TextColored(ImVec4(1.f, .7f, .35f, 1.f),
                                   "  %llu bytes sent late - raise the lead.",
                                   (unsigned long long)ui.midiLateBytes);
            else
                ImGui::TextDisabled("  Lower = more direct to play, less slack for a"
                                    " GUI hiccup.");
        }
        // MTC : un code temporel tiré du transport du ST (Start/Stop/Continue, SPP,
        // horloge), pour un logiciel hôte qui ne suit pas l'horloge MIDI en esclave.
        {
            static const int   rates[]  = {0, 24, 25, 29, 30};
            static const char* labels[] = {"off", "24 fps", "25 fps", "29.97 drop", "30 fps"};
            int cur = 0;
            for (int i = 0; i < 5; ++i) if (rates[i] == cfg.midiMtc) cur = i;
            theme::dimWrapped("MIDI Time Code out");
            itemWidth(140.0f);
            if (ImGui::BeginCombo("##midi-time-code", labels[cur])) {
                for (int i = 0; i < 5; ++i)
                    if (ImGui::Selectable(labels[i], i == cur)) ui.reqMidiMtc = rates[i];
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Generated from the ST's MIDI clock, Start/Stop/Continue\n"
                                  "and Song Position, sent to every host output (virtual\n"
                                  "port included). For a host app that chases timecode\n"
                                  "only. The ST program must send MIDI clock.");
        }
        ImGui::Separator();

        ImGui::TextDisabled("MIDI IN of the ST (ACIA 6850)");
        // FUSION. Le ST n'a qu'UNE prise MIDI IN : réunir plusieurs claviers dessus
        // est le rôle d'un boîtier de fusion, et NeoST en tient lieu (entrelacement
        // aux frontières de MESSAGES, cf. MidiInHost). Le canal forcé est ce qui rend
        // l'enregistrement multipiste possible : deux claviers émettant tous deux sur
        // le canal 1 seraient inséparables pour le séquenceur.
        if (MidiInHost::available()) {
            ImGui::TextDisabled("Hardware devices - merged into the one MIDI IN");
            std::vector<neost::midi::Wanted> conf;
            for (const auto& d : cfg.midiInDevices) conf.push_back({d.name, d.uid});
            std::vector<Config::MidiInDev> next;
            bool changed = false;
            for (const auto& r : buildRows(ui.midiInDevs, conf)) {
                const bool on = r.cfgIdx >= 0;
                int chan = on ? cfg.midiInDevices[std::size_t(r.cfgIdx)].channel : 0;
                const bool live = isLive(r, ui.midiInOpen);

                ImGui::PushID(rowId++);
                bool want = on;
                if (ImGui::Checkbox("##on", &want)) changed = true;
                ImGui::SameLine();
                if (on && !live && r.plugged)  ImGui::TextDisabled("%s  (opening)", r.label.c_str());
                else if (on && !r.plugged)     ImGui::TextDisabled("%s  (not connected)", r.label.c_str());
                else                           ImGui::TextUnformatted(r.label.c_str());
                if (want) {
                    sameLineIfRoom(130.0f);
                    char cur[24];
                    if (chan) std::snprintf(cur, sizeof cur, "channel %d", chan);
                    else      std::snprintf(cur, sizeof cur, "as-is");
                    itemWidth(130.0f);
                    if (ImGui::BeginCombo("##ch", cur)) {
                        if (ImGui::Selectable("as-is", chan == 0)) { chan = 0; changed = true; }
                        for (int c = 1; c <= 16; ++c) {
                            char lbl[24]; std::snprintf(lbl, sizeof lbl, "channel %d", c);
                            if (ImGui::Selectable(lbl, chan == c)) { chan = c; changed = true; }
                        }
                        ImGui::EndCombo();
                    }
                    // SPLITTER : plages de notes → canal (+ transposition), cf.
                    // audio/MidiZones.hpp. Appliqué à la touche Entrée seulement —
                    // chaque application rouvre les appareils, pas à chaque frappe.
                    std::vector<neost::midi::KeyZone> zones =
                        on ? cfg.midiInDevices[std::size_t(r.cfgIdx)].zones
                           : std::vector<neost::midi::KeyZone>{};
                    sameLineIfRoom(200.0f);
                    char zbuf[160];
                    std::snprintf(zbuf, sizeof zbuf, "%s", neost::midi::formatZones(zones).c_str());
                    itemWidth(200.0f);
                    // Dernier refus, affiché sous la SEULE ligne qui l'a provoqué.
                    static std::string zonesError, zonesErrorRow;
                    if (ImGui::InputTextWithHint("##zones", "zones: 0-59:2,60-127:1+12", zbuf,
                                                 sizeof zbuf, ImGuiInputTextFlags_EnterReturnsTrue)) {
                        std::vector<neost::midi::KeyZone> parsed;
                        if (neost::midi::parseZones(zbuf, parsed)) {
                            zones = parsed; changed = true; zonesError.clear(); zonesErrorRow.clear();
                        } else {
                            zonesError = std::string("Zones not understood: \"") + zbuf + "\"";
                            zonesErrorRow = r.name + '\n' + r.uid;
                        }
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("Keyboard split: low-high:channel[+/-semitones],...\n"
                                          "60 = middle C. Channel 0 = the device's channel.\n"
                                          "Notes outside every zone are dropped; pedal,\n"
                                          "bend and controllers go to every zone's channel.\n"
                                          "Empty = no split. Press Enter to apply.");
                    if (!zonesError.empty() && zonesErrorRow == r.name + '\n' + r.uid)
                        ImGui::TextColored(ImVec4(1.f, .5f, .4f, 1.f), "  %s", zonesError.c_str());
                    next.push_back({r.name, chan, r.uid, zones});
                }
                ImGui::PopID();
            }
            if (changed) { ui.reqMidiIn = next; ui.reqMidiOut = cfg.midiOutDevices; ui.midiDevsDirty = true; }
            if (ui.midiInDevs.empty() && cfg.midiInDevices.empty())
                ImGui::TextDisabled("  Nothing plugged in right now.");
            else if (!ui.midiInOpen.empty())
                // Preuve de vie : sans ce compteur, « rien ne se passe » ne dit pas si
                // le câble est muet ou si c'est le programme ST qui n'écoute pas.
                ImGui::TextDisabled("  %llu bytes into the ST so far. Force a channel per"
                                    " device to record them on separate tracks.",
                                    (unsigned long long)ui.midiInBytes);
            else
                ImGui::TextDisabled("  Play them: the ST sees one merged MIDI cable.");
        }
        ImGui::Spacing();
        bool loop = cfg.midiLoopback;   // cfg est CONST ici : on passe par une requête
        if (ImGui::Checkbox("Loopback cable OUT->IN", &loop)) ui.reqMidiLoopback = loop ? 1 : 0;
        ImGui::TextDisabled("  A real ST has none. Cubase MIDI Thru = feedback.");
        ImGui::Separator();

        // Anneau MIDI sur UDP (MIDI Maze en ligne) : le --midi-net du headless. Le
        // MIDI OUT part vers le pair AVAL, le MIDI IN vient de l'amont sur le port
        // d'écoute local ; un anneau ouvert remplace les appareils MIDI IN hôtes.
        ImGui::TextDisabled("MIDI RING OVER UDP (MIDI Maze online)");
        itemWidth(220.0f);
        const bool netEnter = ImGui::InputTextWithHint("##midinet", "next ST: host:port[:listen]",
                                                       ui.midiNetEdit, sizeof ui.midiNetEdit,
                                                       ImGuiInputTextFlags_EnterReturnsTrue);
        // Le champ ne garde pas le clavier du ST (cf. drawHexViewer).
        if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
        const char* connect = ui.midiNetOpen ? "Reconnect" : "Connect";
        sameLineIfRoom(buttonWidth(connect));
        if ((ImGui::Button(connect) || netEnter) && ui.midiNetEdit[0]) {
            ui.reqMidiNet = true;
            ui.reqMidiNetSpec = ui.midiNetEdit;
        }
        sameLineIfRoom(buttonWidth("Off"));
        ImGui::BeginDisabled(!ui.midiNetOpen && cfg.midiNet.empty());
        if (ImGui::Button("Off##midinet")) {
            ui.reqMidiNet = true;
            ui.reqMidiNetSpec.clear();
        }
        ImGui::EndDisabled();
        if (ui.midiNetOpen)
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f), "  %s  (%llu datagrams in, %llu lost)",
                               ui.midiNetStatus.c_str(), (unsigned long long)ui.midiNetRx,
                               (unsigned long long)ui.midiNetLost);
        else if (!ui.midiNetStatus.empty())
            ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "  %s", ui.midiNetStatus.c_str());
        else
            ImGui::TextDisabled("  Off. Listen port defaults to 6820; each ST sends to the next one.");
        ImGui::TextDisabled("  When on, it replaces the host MIDI IN devices (one DIN IN).");
        ImGui::Separator();

        ImGui::TextDisabled("Steinberg key (Cubase 2/3): see the Dongles page.");
        ImGui::Separator();

        // Panique : indispensable dès qu'on coupe une sortie en plein accord.
        if (ImGui::Button("Panic - all notes off")) ui.reqMidiPanic = true;
        theme::dimWrapped("Sends CC 120, 121 and 123 on all 16 channels.");
        ImGui::TextWrapped("A synth never releases a note by itself: stop a program "
                           "mid-chord and the notes hang until told otherwise.");
        break;
    }
    case kCfgInput: {
        // Modèle PHYSIQUE des deux ports DE-9 : on choisit ce qu'on y BRANCHE. Port 0 =
        // port souris (la souris par défaut ; un joystick l'y remplace, comme sur un vrai
        // ST) ; port 1 = port jeux (la 1re manette par défaut). Les choix s'expriment
        // sur le mécanisme existant (rôles par GUID — joymap —, émulation clavier,
        // port0=) : la page Joystick et le menu borne voient la même chose.
        ImGui::TextDisabled("WHAT IS PLUGGED INTO THE TWO JOYSTICK PORTS");
        int8_t roles[GLFW_JOYSTICK_LAST + 1]; joyResolveRoles(A, roles);
        int8_t assign[GLFW_JOYSTICK_LAST + 1]; stjoy::resolveAssign(roles, assign, A.port0Auto);
        auto padName = [](int jid) { const char* n = glfwGetGamepadName(jid); if (!n) n = glfwGetJoystickName(jid); return n ? n : "?"; };
        auto unpin = [&](int port) {   // toute manette épinglée sur `port` repasse en AUTO
            for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid)
                if (glfwJoystickPresent(jid) && roles[jid] == port) A.joyRoleByGuid.erase(joyGuid(jid));
        };
        for (int port = 0; port < 2; ++port) {
            // Valeur courante : manette ÉPINGLÉE > clavier > auto/souris.
            int pinnedJid = -1, autoJid = -1;
            for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
                if (!glfwJoystickPresent(jid)) continue;
                if (roles[jid] == port) pinnedJid = jid;
                else if (assign[jid] == port && roles[jid] == stjoy::ROLE_AUTO) autoJid = jid;
            }
            const bool kbdHere = A.kbdJoy && A.kbdJoyPort == port;
            char cur[160];
            if (pinnedJid >= 0)      std::snprintf(cur, sizeof cur, "Pad: %s", padName(pinnedJid));
            else if (kbdHere)        std::snprintf(cur, sizeof cur, "Keyboard joystick (arrows + right Alt)");
            else if (port == 0)      std::snprintf(cur, sizeof cur, A.port0Auto ? (autoJid >= 0 ? "Auto: 2nd pad (%s)" : "Auto: 2nd pad (none yet)") : "Mouse", autoJid >= 0 ? padName(autoJid) : "");
            else                     std::snprintf(cur, sizeof cur, autoJid >= 0 ? "Auto: first pad (%s)" : "Auto: first pad (none detected)", autoJid >= 0 ? padName(autoJid) : "");
            theme::dimWrapped("%s", port == 0 ? "Port 0 (mouse port)" : "Port 1 (joystick port)");
            itemWidth(320.0f);
            if (ImGui::BeginCombo(port == 0 ? "##mouse-port" : "##joystick-port", cur)) {
                if (port == 0) {
                    if (ImGui::Selectable("Mouse", pinnedJid < 0 && !kbdHere && !A.port0Auto)) {
                        unpin(0); A.port0Auto = false; if (kbdHere) A.kbdJoyPort = 1; A.joyCfgDirty = true;
                    }
                    if (ImGui::Selectable("Auto: 2nd pad takes the mouse port", pinnedJid < 0 && !kbdHere && A.port0Auto)) {
                        unpin(0); A.port0Auto = true; if (kbdHere) A.kbdJoyPort = 1; A.joyCfgDirty = true;
                    }
                } else {
                    if (ImGui::Selectable("Auto: first free pad", pinnedJid < 0 && !kbdHere)) {
                        unpin(1); if (kbdHere) A.kbdJoyPort = 0; A.joyCfgDirty = true;
                    }
                }
                if (ImGui::Selectable("Keyboard joystick (arrows + right Alt)", kbdHere && pinnedJid < 0)) {
                    unpin(port); A.kbdJoy = true; A.kbdJoyPort = port; A.joyCfgDirty = true;
                }
                for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
                    if (!glfwJoystickPresent(jid)) continue;
                    char lab[200]; std::snprintf(lab, sizeof lab, "Pad: %s##%d", padName(jid), jid);
                    if (ImGui::Selectable(lab, pinnedJid == jid)) {
                        unpin(port);                                  // un seul épinglé par port
                        A.joyRoleByGuid[joyGuid(jid)] = int8_t(port); // cette manette, ici
                        if (kbdHere) A.kbdJoyPort = 1 - port;         // le clavier cède la place
                        A.joyCfgDirty = true;
                    }
                }
                ImGui::EndCombo();
            }
            // Clé de protection branchée sur ce port (page Dongles) : elle s'ajoute.
            const auto key = ui.machine->ports.at(port == 0 ? PortDevices::Port::Joy0 : PortDevices::Port::Joy1);
            if (key != PortDevices::Device::None) theme::dimWrapped("+ %s (Dongles page)", PortDevices::label(key));
        }
        if (A.port0Joystick) ImGui::TextDisabled("  A joystick occupies port 0: the host mouse is unplugged from the ST.");
        ImGui::TextDisabled("  Two players: put a pad on port 0 (games disable the mouse themselves).");
        ImGui::Separator();
        if (ImGui::Checkbox("Keyboard joystick emulation active", &A.kbdJoy)) A.joyCfgDirty = true;
        theme::dimWrapped("F11 toggles this for the current session. Arrow keys control the joystick while enabled.");
        ImGui::Separator();
        // Zone morte centrale des sticks analogiques (anti-drift). Le D-pad numérique
        // n'est pas concerné. Mémorisée à la validation du slider.
        ImGui::TextDisabled("Analog stick dead zone");
        itemWidth(220.0f);
        ImGui::SliderFloat("##deadzone", &A.joyDeadzone, 0.0f, 0.95f, "%.2f");
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            A.joyDeadzone = A.joyDeadzone < 0.0f ? 0.0f : (A.joyDeadzone > 0.95f ? 0.95f : A.joyDeadzone);
            A.joyCfgDirty = true;
        }
        ImGui::Separator();
        // Sensibilité de la souris ÉMULÉE. La souris du ST est mécanique (~200 points
        // par pouce) et le TOS n'offre aucun réglage d'accélération utilisable : une
        // souris moderne à 1600, 3200 ou 8000 dpi envoie jusqu'à 40 fois plus de pas
        // pour le même geste, et le pointeur GEM traverse l'écran au moindre mouvement.
        // Ce curseur divise le delta hôte AVANT l'IKBD (cf. App::mouseSpeed).
        if (ImGui::Checkbox("A click on the screen captures the mouse", &A.cfg.clickCapture)) ui.cfgDirty = true;
        if (ImGui::Checkbox("Desktop mouse (GEM, no capture)", &A.desktopMouse)) {
            A.desktopPointer.reset();
            A.machine->mouseEvent(0, 0, false, false);
            ui.cfgDirty = true;
        }
        ImGui::TextDisabled("Point inside the ST image. Middle-click still toggles relative capture.");
        ImGui::TextDisabled("Desktop mode needs an initialized GEM mouse driver; games use capture.");
        ImGui::TextDisabled("Emulated mouse speed (relative capture)");
        itemWidth(220.0f);
        ImGui::SliderFloat("##mousespeed", &A.mouseSpeed, 0.05f, 4.0f, "%.2f x",
                           ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            A.mouseSpeed = A.mouseSpeed < 0.05f ? 0.05f : (A.mouseSpeed > 4.0f ? 4.0f : A.mouseSpeed);
            ui.cfgDirty = true;
        }
        sameLineIfRoom(buttonWidth("Reset"));
        if (ImGui::SmallButton("Reset##mousespeed")) { A.mouseSpeed = 1.0f; ui.cfgDirty = true; }
        ImGui::TextDisabled("1.00 x = one host step per ST step. Lower it for a high-dpi mouse.");
        ImGui::Separator();
        ImGui::TextDisabled("USB pads detected (effective assignment):");
        int nPad = 0;
        for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
            if (!glfwJoystickPresent(jid)) continue;
            const char* how = roles[jid] == stjoy::ROLE_OFF ? " (off)" : roles[jid] == stjoy::ROLE_AUTO ? " (auto)" : " (pinned)";
            if (assign[jid] >= 0) ImGui::BulletText("Port %d: %s%s", assign[jid], padName(jid), how);
            else                  ImGui::BulletText("Unused: %s%s", padName(jid), how);
            ++nPad;
        }
        if (nPad == 0) ImGui::BulletText("(none)");
        ImGui::Separator();
        bool pads = ui.cfg && ui.cfg->stePads;
        if (ImGui::Checkbox("STE joypad ports follow the ST joysticks", &pads)) ui.reqStePads = pads ? 1 : 0;
        ImGui::TextDisabled("Off: the DB15 ports stay idle, as on an STE with no joypad plugged in.");
        ImGui::TextDisabled("On: port 1 drives joypad A, port 0 joypad B (same as --ste-pads).");
        break;
    }
    case kCfgEmul: {
        bool kbd = cfg.realKeyboard;
        if (ImGui::Checkbox("Real keyboard processor (HD6301)", &kbd)) ui.reqRealKeyboard = kbd ? 1 : 0;
        ImGui::TextDisabled("Runs the keyboard's own 4 KB ROM, and the programs some demos send to it.");
        ImGui::TextDisabled("Needs %s/ikbd.rom (Atari's ROM, not supplied). The keyboard restarts.", ui.romsDir.c_str());
        ImGui::Separator();
        ImGui::TextDisabled("Floppy access speed");
        bool fast = cfg.fastfdc;
        if (ImGui::Checkbox("Fast FDC (delays ÷10)", &fast)) ui.reqFastFdc = fast ? 1 : 0;
        ImGui::TextDisabled("Same as --fastfdc: loading runs at accelerated speed.");
        ImGui::TextDisabled("TURN IT OFF to compare a trace with the Hatari oracle: the");
        ImGui::TextDisabled("frame numbers no longer match between the two.");
        ImGui::Separator();
        ImGui::TextDisabled("Machine state (save-state)");
        if (ImGui::Button(ICON_FA_SAVE " Save state (Ctrl+Alt+F5)"))   ui.reqSaveState = true;
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_FOLDER_OPEN " Load (Ctrl+Alt+F7)"))  ui.reqLoadState = true;
        ImGui::TextDisabled("A state carries a fingerprint of the config: one taken on");
        ImGui::TextDisabled("another machine/ROM is refused rather than applied.");
        ImGui::Separator();
        if (ImGui::Checkbox("Rewind (Ctrl+Alt+R)", &ui.rewind)) ui.cfgDirty = true;
        ImGui::TextDisabled("One state per second kept in memory (up to 128 MB). Rewinding");
        ImGui::TextDisabled("also restores the floppy files. Off with a hard disk.");
        if (ui.machine && ui.machine->gemdos.active()) {
            ImGui::TextDisabled("Open host files must stay unchanged until restore.");
            ImGui::TextDisabled("Their contents are not rolled back by a state.");
        }
        break;
    }
    case kCfgProfiles: {
        // Un profil = une PHOTO NOMMÉE des réglages en vigueur. neost.cfg reste la
        // configuration courante (écrite toute seule à chaque changement) ; les profils
        // servent à revenir en un clic sur un attelage machine + ROM + support connu.
        // Lignes COURTES pré-découpées et boutons sur leur propre ligne, comme les
        // autres pages : ancrée sur le côté, la fenêtre est étroite — un TextWrapped y
        // débordait (le défilement horizontal de la page repousse le point de coupure)
        // et un bouton mis en SameLine sortait tout simplement du cadre.
        ImGui::TextDisabled("A named snapshot of the settings in effect:");
        ImGui::TextDisabled("machine, RAM, FPU, ROM, media, monitor, CRT,");
        ImGui::TextDisabled("sound, input. Loading one restarts the machine");
        ImGui::TextDisabled("(same single restart as \"Apply and restart\").");
        ImGui::Separator();
        // Le mode borne n'écrit RIEN sur le disque (« la borne repart identique ») :
        // les profils y sont consultables mais ni créés ni supprimés.
        const bool frozen = A.kiosk || A.kioskLaunched;
        static char nameBuf[80] = "";
        ImGui::SetNextItemWidth(220.0f);
        ImGui::InputTextWithHint("##profname", "profile name", nameBuf, sizeof nameBuf);
        const std::string clean = profileFileName(nameBuf);
        // Écraser un profil existant demande CONFIRMATION. Le test porte sur le chemin
        // RÉEL, pas sur la liste : sous macOS (et Windows) le système de fichiers ignore
        // la casse, « Demo » et « demo » sont le même fichier, et le profil patiemment
        // réglé partait sans un mot sous un nom qui semblait neuf.
        static std::string confirmSave, confirmSaveShown;
        ImGui::BeginDisabled(clean.empty() || frozen);
        if (ImGui::Button(ICON_FA_SAVE " Save current settings")) {
            std::error_code pec;
            if (fs::exists(fs::path(ui.profDir) / (clean + ".cfg"), pec)) {
                confirmSave = clean;
                confirmSaveShown = clean;   // nom tel qu'il existe sur le disque, si on le trouve
                for (const std::string& n : listProfiles(ui.profDir)) {
                    if (n.size() != clean.size()) continue;
                    bool same = true;
                    for (std::size_t i = 0; i < n.size() && same; ++i)
                        same = std::tolower((unsigned char)n[i]) == std::tolower((unsigned char)clean[i]);
                    if (same) { confirmSaveShown = n; break; }
                }
                ImGui::OpenPopup("##overwriteProfile");
            } else {
                ui.reqSaveProfile = clean;
                nameBuf[0] = '\0';
            }
        }
        ImGui::EndDisabled();
        if (ImGui::BeginPopupModal("##overwriteProfile", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("A profile named \"%s\" already exists.", confirmSaveShown.c_str());
            ImGui::TextDisabled("Overwrite it with the current settings?");
            if (ImGui::Button("Overwrite")) {
                // Le nom DÉJÀ sur le disque : un seul fichier, une seule casse.
                ui.reqSaveProfile = confirmSaveShown;
                nameBuf[0] = '\0';
                confirmSave.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                confirmSave.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (frozen) ImGui::TextDisabled("(kiosk: frozen configuration, nothing is written)");
        ImGui::Separator();

        // Scan du dossier MIS EN CACHE : la fenêtre est redessinée à chaque trame, et
        // la page Disquettes a déjà payé le prix d'un parcours de dossier par trame
        // (21 ms, le budget PAL entier). Rafraîchi toutes les 2 s, et immédiatement
        // après une écriture ou une suppression (A.profilesDirty).
        struct ProfCache { std::vector<std::string> names; std::string dir; double t = -1.0; };
        static ProfCache pc;
        const double nowP = ImGui::GetTime();
        if (A.profilesDirty || pc.dir != ui.profDir || pc.t < 0.0 || (nowP - pc.t) > 2.0) {
            pc.names = listProfiles(ui.profDir);
            pc.dir   = ui.profDir;
            pc.t     = nowP;
            A.profilesDirty = false;
        }
        if (pc.names.empty()) ImGui::TextDisabled("(no profile saved yet)");
        // Suppression en DEUX temps : un profil est le fruit d'un réglage patient, et
        // les boutons sont côte à côte dans une fenêtre étroite.
        static std::string confirmDel;
        for (const std::string& n : pc.names) {
            ImGui::PushID(n.c_str());
            if (ImGui::SmallButton("Load")) ui.reqLoadProfile = n;
            ImGui::SameLine(0.0f, 4.0f);
            ImGui::BeginDisabled(frozen);
            if (confirmDel == n) {
                if (ImGui::SmallButton("Delete?")) { ui.reqDeleteProfile = n; confirmDel.clear(); }
                ImGui::SameLine(0.0f, 4.0f);
                if (ImGui::SmallButton("Cancel")) confirmDel.clear();
            } else {
                if (ImGui::SmallButton("Overwrite")) ui.reqSaveProfile = n;
                ImGui::SameLine(0.0f, 4.0f);
                if (ImGui::SmallButton("Delete")) confirmDel = n;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::TextUnformatted(n.c_str());
            ImGui::PopID();
        }
        ImGui::Separator();
        ImGui::TextDisabled("Files: profiles/*.cfg, next to neost.cfg.");
        ImGui::TextDisabled("Debug windows / docking layout are NOT saved.");
        ImGui::TextDisabled("Audio latency only applies at the next launch.");
        break;
    }
    case kCfgInterface: {
        theme::heading("Accent");
        std::size_t n = 0;
        for (const theme::Accent* a = theme::accents(n); n--; ++a)
            if (ImGui::RadioButton(a->label, cfg.uiAccent == a->id)) ui.reqUiAccent = a->id;
        theme::heading("Size of texts and buttons");
        ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, ImGui::GetFontSize() * 16.0f));
        if (const float scale = theme::zoomSlider(cfg.uiScale); scale > 0.0f) ui.reqUiScale = scale;
        sameLineIfRoom(buttonWidth("100 %"));
        if (ImGui::SmallButton("100 %")) ui.reqUiScale = 1.0f;
        theme::heading("Layout");
        std::size_t k = 0;
        const Layout* first = layouts(k);
        for (const Layout* l = first; k--; ++l) {
            const std::string label = std::string(l->icon) + " " + l->label;
            if (l != first) sameLineIfRoom(buttonWidth(label.c_str()));
            if (ImGui::Button(label.c_str())) ui.reqLayout = l->id;
            theme::tooltip(l->tip);
        }
        theme::dimWrapped("A layout chooses the windows and puts them in place. Move them afterwards as you like: NeoST "
                          "remembers.");
        break;
    }
    case kCfgWorkstation: {
        const auto& active = *A.workstation;
        auto& pending = ui.pendWorkstation;
        if (!ui.workstationInit) {
            pending = active;
            const auto& folder = active.hostfs.empty() ? cfg.workstationHostFs : active.hostfs;
            std::snprintf(ui.workstationFolder.data(), ui.workstationFolder.size(), "%s", folder.c_str());
            ui.mountWorkstationFolder = !active.hostfs.empty();
            ui.workstationInit = true;
        }

        if (!ui.workstationError.empty())
            ImGui::TextColored(theme::palette().warn, "%s", ui.workstationError.c_str());
        theme::heading("NeoST Workstation");
        bool fastBoot = cfg.workstationFastBoot;
        if (ImGui::Checkbox("Fast boot to the desktop", &fastBoot))
            A.workstationPersist(fastBoot ? +[](neost::appconfig::Config& c) { c.workstationFastBoot = true; }
                                          : +[](neost::appconfig::Config& c) { c.workstationFastBoot = false; });
        theme::dimWrapped("A Workstation model starts as fast as this computer allows, sound off, until its desktop "
                          "is ready. A key or a click returns to real speed.");
        if (A.workstationLock) {
            ImGui::BeginDisabled(!A.workstationGuestUp() || A.ws.shutdown.active());
            if (ImGui::Button(ICON_FA_POWER_OFF " Shut down Workstation"))
                A.workstationShutDown(App::WorkstationRun::Then::Stay);
            ImGui::EndDisabled();
            theme::tooltip("FreeMiNT closes its programs and writes its disk, then the machine turns off.");
        }
        theme::heading("Guest extensions");
        ImGui::Checkbox("NatFeats", &pending.natfeats);
        theme::dimWrapped("Native calls for guest logging, timing, exit and debugging. Native devices also use NatFeats.");
        if (ImGui::Checkbox("fVDI virtual display", &pending.vdi) && pending.vdi) pending.nova = false;
        theme::tooltip("Requires the ARAnyM driver for fVDI inside the guest.");
        const auto model = ui.machine->machineType();
        const bool novaAvailable = model == MachineType::Tt || model == MachineType::MegaSte;
        ImGui::BeginDisabled(!novaAvailable && !pending.nova);
        if (ImGui::Checkbox("NOVA ET4000", &pending.nova) && pending.nova) pending.vdi = false;
        ImGui::EndDisabled();
        if (!novaAvailable) theme::dimWrapped("NOVA is available on TT and Mega STE.");
        else theme::tooltip("Requires a NOVA driver for this Atari model.");

        theme::heading("Host access for this session");
        ImGui::Checkbox("Share text clipboard", &pending.clipboard);
        theme::tooltip("The guest can read and replace desktop clipboard text.");
        ImGui::Checkbox("NatFeat Ethernet", &pending.ethernet);
        theme::tooltip("Connect the guest nfeth driver through built-in NAT.");
        if (ImGui::Checkbox("Mount HostFS at P:", &ui.mountWorkstationFolder) && !ui.mountWorkstationFolder)
            pending.hostfsWrite = false;
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputTextWithHint("##hostfs-directory", "Host directory path",
                                     ui.workstationFolder.data(), ui.workstationFolder.size()))
            pending.hostfsWrite = false;
        const std::string folder = ui.workstationFolder.data();
        pending.hostfs = ui.mountWorkstationFolder ? folder : std::string{};
        ImGui::BeginDisabled(pending.hostfs.empty());
        ImGui::Checkbox("Allow HostFS writes", &pending.hostfsWrite);
        ImGui::EndDisabled();
        theme::dimWrapped("HostFS uses a MiNT driver. With writes enabled, the guest can change files in the mounted directory.");
        if (!active.hostfs.empty()) ImGui::TextDisabled("Active on P: (%s)", active.hostfsWrite ? "read/write" : "read-only");

        const std::string& previousFolder = active.hostfs.empty() ? cfg.workstationHostFs : active.hostfs;
        workstationChanged = pending.natfeats != active.natfeats || pending.vdi != active.vdi ||
                             pending.nova != active.nova || pending.clipboard != active.clipboard ||
                             pending.ethernet != active.ethernet || pending.hostfs != active.hostfs ||
                             pending.hostfsWrite != active.hostfsWrite || folder != previousFolder;
        workstationCanApply = workstationChanged && (!ui.mountWorkstationFolder || !folder.empty());
        break;
    }
    case kCfgKiosk: {
        ImGui::TextWrapped("Kiosk mode goes full screen with no chrome, freezes the "
                           "configuration (nothing more is written to neost.cfg) and "
                           "enables keyboard joystick emulation. Leave it with Alt+Enter.");
        ImGui::Separator();
        if (ImGui::Button(ICON_FA_DESKTOP " Switch to kiosk mode (Ctrl+Alt+F)")) ui.reqKiosk = true;
        break;
    }
    default: break;
    }
    ImGui::PopTextWrapPos();
    ImGui::EndChild();

    // ── Pied de page : réglages matériels en attente ──────────────────────
    int pending = 0;
    if (ui.pendMachine != cfg.machine) ++pending;
    if (ui.pendMem     != cfg.mem)     ++pending;
    if (ui.pendTtRamMiB != cfg.ttRamMiB) ++pending;
    if (ui.pendTtFloppyDd != cfg.ttFloppyDd) ++pending;
    if (ui.pendFpu     != cfg.fpu)     ++pending;
    if (ui.pendFpuModel != cfg.fpuModel) ++pending;
    if (ui.pendQuartz  != cfg.quartz)  ++pending;
    if (ui.pendWakeState != cfg.wakeState) ++pending;
    if (!sameRom(ui.pendRom, cfg.rom, A.exeDir)) ++pending;
    {   // Journal (--verbose) : le harnais y lit qu'un réglage grisé ne met rien en attente.
        static int shownPending = 0;
        if (pending != shownPending && neost::log::verbose())
            std::fprintf(stderr, "[cfg] pending hardware settings: %d\n", pending);
        shownPending = pending;
    }
    if (A.cfgPage == kCfgWorkstation && !query[0]) {
        if (workstationChanged)
            ImGui::TextColored(theme::palette().warn, ICON_FA_REDO " Pending workstation settings");
        else
            theme::dimWrapped("Workstation settings apply after a restart.");
        ImGui::BeginDisabled(!workstationChanged);
        if (ImGui::Button("Revert changes")) {
            ui.workstationInit = false;
            ui.workstationError.clear();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!workstationCanApply);
        if (ImGui::Button(ICON_FA_POWER_OFF " Apply and restart")) ui.reqWorkstation = true;
        ImGui::EndDisabled();
    } else if (pending > 0) {
        // Texte PUIS boutons sur leur propre ligne : ancrée sur le côté, la fenêtre
        // est étroite et « Appliquer et redémarrer » sortait du cadre.
        ImGui::TextColored(theme::palette().warn, ICON_FA_REDO " %d pending hardware setting%s",
                           pending, pending > 1 ? "s" : "");
        if (ImGui::Button("Cancel")) ui.pendInit = false;       // resème depuis cfg
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_POWER_OFF " Apply and restart")) ui.reqApply = true;
    } else {
        // « À jour » vis-à-vis de la config, mais la ROM a pu imposer un autre modèle :
        // on le dit ici aussi, sinon ce pied de page affirme le contraire de la barre.
        std::string why, advice;
        const MachineType real = ui.machine->machineType();
        if (machineForcedByTos(cfg.machine, real, why, advice)) {
            ImGui::TextColored(theme::palette().warn, "Running as %s: %s.",
                               machineLabel(real), why.c_str());
            ImGui::TextDisabled("%s", advice.c_str());
        } else {
            theme::dimWrapped("Machine up to date. Model, RAM, FPU and ROM are applied together, by a single restart.");
        }
    }
    ImGui::End();
}
