// =============================================================================
//  AndroidMenu.cpp — cf. AndroidMenu.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "android/AndroidMenu.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>

#include "android/AndroidRoms.hpp"
#include "imgui.h"
#include "imgui_internal.h"   // ClearActiveID : un glissé ne choisit pas la rangée pressée
#include "io/DongleTable.hpp"
#include "io/MediaScan.hpp"
#include "io/PortDevices.hpp"

namespace fs = std::filesystem;

namespace neost {

static_assert(sizeof(AndroidMenu::portDev) / sizeof(AndroidMenu::portDev[0])
                  == std::size_t(PortDevices::Port::Count),
              "AndroidMenu::portDev must have one slot per PortDevices::Port");

// Même table que le menu borne (main.cpp, KIOSK_KEYS) : F1-F8, chiffres, puis
// les touches dont les jeux ST ont réellement besoin + les deux clics souris.
const MenuKey kKeys[] = {
    {"F1", 0x3B, 0}, {"F2", 0x3C, 0}, {"F3", 0x3D, 0}, {"F4", 0x3E, 0},
    {"F5", 0x3F, 0}, {"F6", 0x40, 0}, {"F7", 0x41, 0}, {"F8", 0x42, 0},
    {"1", 0x02, 0}, {"2", 0x03, 0}, {"3", 0x04, 0}, {"4", 0x05, 0}, {"5", 0x06, 0},
    {"6", 0x07, 0}, {"7", 0x08, 0}, {"8", 0x09, 0}, {"9", 0x0A, 0}, {"0", 0x0B, 0},
    {"SPACE", 0x39, 0}, {"RETURN", 0x1C, 0}, {"ESC", 0x01, 0},
    {"T", 0x14, 0}, {"Y", 0x15, 0}, {"N", 0x31, 0},
    {"CLICK L", 0, 1}, {"CLICK R", 0, 2},
};
const int  kKeyCount   = int(sizeof(kKeys) / sizeof(kKeys[0]));
const int  kKeyRows[][2] = { {0, 8}, {8, 18}, {18, 26} };
const int  kKeyRowCount  = 3;

namespace {

const ImVec4 kGreen (0.30f, 1.00f, 0.40f, 1.0f);
const ImVec4 kYellow(1.00f, 0.85f, 0.25f, 1.0f);
const ImVec4 kOrange(1.00f, 0.65f, 0.25f, 1.0f);
const ImVec4 kDim   (0.55f, 0.55f, 0.58f, 1.0f);

std::string lowerOf(std::string s) {
    for (auto& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}

// Bouton d'action : sa couleur porte le sens (rouge = on quitte, orange = on
// relance), comme les rangées du menu borne.
bool actionRow(const char* label, const ImVec4& col, const ImVec2& size) {
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    const bool hit = ImGui::Button(label, size);
    ImGui::PopStyleColor();
    return hit;
}

// Défilement AU DOIGT d'une liste (fenêtre enfant courante). ImGui ne fait défiler
// qu'à la molette ou par la barre : sur l'émulateur Android (2026-12-04), un glissé
// dans la page ROM ne bougeait rien, et les réglages du TT et du Falcon, sous les huit
// ROM, n'étaient atteignables qu'en visant la barre de 8 px. Seuil d'une demi-ligne :
// un tap qui tremble reste un tap. Une fois le glissé commencé, la rangée pressée est
// relâchée (ClearActiveID) : le contenu suivant le doigt, elle resterait sous lui, et
// son relâchement la choisirait.
void dragScroll() {
    if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)) return;
    if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left, ImGui::GetTextLineHeight() * 0.5f)) return;
    // Un glissé parti de la barre de défilement reste à la barre.
    const ImGuiWindow* w = ImGui::GetCurrentWindow();
    if (ImGui::GetIO().MouseClickedPos[0].x >= w->Pos.x + w->Size.x - w->ScrollbarSizes.x) return;
    if (ImGui::IsAnyItemActive()) ImGui::ClearActiveID();
    ImGui::SetScrollY(ImGui::GetScrollY() - ImGui::GetIO().MouseDelta.y);
}

}  // namespace

void AndroidMenu::refresh() {
    // Les DEUX dossiers : l'interne porte la disquette embarquée, l'externe ce que
    // l'utilisateur a copié depuis un ordinateur.
    std::vector<std::string> dirs{dataDir};
    if (!importDir.empty()) dirs.push_back(importDir);
    disks = scanDiskImages(dirs, mounted);
    diskSel = 0;
    for (int i = 0; i < int(disks.size()); ++i)
        if (disks[i] == mounted) { diskSel = i; break; }
}

void AndroidMenu::refreshDrives() {
    // Parcours borné (deux niveaux, 2 000 entrées) des deux dossiers, comme la ludothèque.
    hdImages.clear();
    cdImages.clear();
    std::vector<std::string> dirs{dataDir};
    if (!importDir.empty()) dirs.push_back(importDir);
    for (const std::string& d : dirs) {
        std::error_code ec;
        fs::recursive_directory_iterator it(d, fs::directory_options::skip_permission_denied, ec), end;
        int seen = 0;
        for (; !ec && it != end && seen < 2000; it.increment(ec), ++seen) {
            if (it.depth() > 1) { it.disable_recursion_pending(); continue; }
            std::error_code e2;
            if (!it->is_regular_file(e2)) continue;
            const std::string ext = lowerOf(it->path().extension().string());
            if (androidHardDiskExt(ext)) hdImages.push_back(it->path().string());
            else if (androidCdExt(ext)) cdImages.push_back(it->path().string());
        }
    }
    auto byName = [](const std::string& a, const std::string& b) {
        return lowerOf(fs::path(a).filename().string()) < lowerOf(fs::path(b).filename().string());
    };
    std::sort(hdImages.begin(), hdImages.end(), byName);
    std::sort(cdImages.begin(), cdImages.end(), byName);
}

void AndroidMenu::draw(float uiScale) {
    ImGuiIO& io = ImGui::GetIO();

    // --- Menu FERMÉ : un seul bouton, petit, en haut à gauche ----------------
    // Discret mais toujours atteignable : sur un téléphone il n'y a ni touche F9
    // ni bouton START garanti, et un menu qu'on ne sait pas ouvrir n'existe pas.
    if (!open && !keysPage) {
        // Menu refermé par RETOUR, START ou RESUME depuis la page ROM : il se
        // rouvrira sur la page principale, pas sur la liste des ROM.
        romPage = false;
        donglePage = false; dongleSlot = -1;
        drivesPage = false; drivesSlot = -1;
        ImGui::SetNextWindowPos(ImVec2(6.0f * uiScale, 6.0f * uiScale));
        ImGui::SetNextWindowBgAlpha(0.35f);
        ImGui::Begin("##openbtn", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing);
        const float mh = ImGui::GetTextLineHeight() * 1.7f;
        if (ImGui::Button("MENU", ImVec2(mh * 2.6f, mh))) { open = true; reqRescan = true; }
        ImGui::End();
        return;
    }

    // --- PAGE CLAVIER : bandeau BAS, jeu NON mis en pause --------------------
    // Modèle borne : la frappe part au programme qui tourne dessous, on ne fige
    // donc rien — c'est ce qui permet de répondre à un « PRESS SPACE ».
    if (keysPage) {
        const ImVec2 sz(io.DisplaySize.x * 0.98f, io.DisplaySize.y * 0.42f);
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.99f),
                                ImGuiCond_Always, ImVec2(0.5f, 1.0f));
        ImGui::SetNextWindowSize(sz, ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.80f);
        ImGui::Begin("##keys", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings);
        ImGui::TextColored(kYellow, "KEYBOARD & MOUSE");
        ImGui::SameLine();
        if (ImGui::Button("CLOSE", ImVec2(ImGui::GetTextLineHeight() * 4.0f, 0))) keysPage = false;
        ImGui::Separator();

        const float kh = ImGui::GetTextLineHeight() * 1.9f;
        for (int r = 0; r < kKeyRowCount; ++r) {
            const int lo = kKeyRows[r][0], hi = kKeyRows[r][1];
            const float avail = ImGui::GetContentRegionAvail().x;
            const float kw = (avail - ImGui::GetStyle().ItemSpacing.x * (hi - lo - 1)) / float(hi - lo);
            for (int i = lo; i < hi; ++i) {
                if (i > lo) ImGui::SameLine();
                ImGui::PushID(i);
                if (ImGui::Button(kKeys[i].label, ImVec2(kw, kh))) {
                    if (kKeys[i].click) reqClick = kKeys[i].click;
                    else                reqKeyPress = i;
                }
                ImGui::PopID();
            }
        }
        ImGui::End();
        return;
    }

    // --- MENU PRINCIPAL : voile + panneau centré -----------------------------
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("##veil", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x * 0.94f, io.DisplaySize.y * 0.92f),
                             ImGuiCond_Always);
    ImGui::Begin("##menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings);

    // ⚠ Les tailles se dérivent de la HAUTEUR DE LIGNE, jamais d'un nombre de
    // pixels multiplié par uiScale : la police est DÉJÀ mise à l'échelle
    // (FontGlobalScale), et multiplier une seconde fois donnait des rangées deux
    // fois trop hautes — deux jeux visibles, actions hors cadre. Vu du premier
    // coup d'œil dans neost-menu-preview, jamais sur l'appareil.
    const float line = ImGui::GetTextLineHeight();
    const float rowH = line * 1.9f;           // cible tactile : ~9 mm sur un téléphone

    // --- PAGE ROM : même panneau, la liste des EmuTOS embarquées --------------
    // Grammaire de la ludothèque : rangées énormes et tapables, la ROM chargée en
    // vert. Choisir redémarre À FROID (une autre ROM, c'est un autre OS : rien de
    // la session ne lui survit) — le libellé le dit avant qu'on tape.
    // Réglages du TT et du Falcon : six emplacements, chacun sa liste de valeurs.
    struct HwSlot {
        const char* name;
        MachineType machine;
        const char* const* labels;
        int count;
        uint8_t AndroidHw::*field;
        bool cold;            // changer la valeur redémarre la machine (si c'est ce profil)
    };
    static const HwSlot kHwSlots[] = {
        {"TT030 RAM",           MachineType::Tt,     kTtMemLabels,         3, &AndroidHw::ttMem,         true},
        {"TT030 MONITOR",       MachineType::Tt,     kTtMonitorLabels,     2, &AndroidHw::ttMonitor,     true},
        {"TT030 SOUND",         MachineType::Tt,     kTtOutputLabels,      2, &AndroidHw::ttOutput,      false},
        {"FALCON030 RAM",       MachineType::Falcon, kFalconMemLabels,     3, &AndroidHw::falconMem,     true},
        {"FALCON030 MONITOR",   MachineType::Falcon, kFalconMonitorLabels, 4, &AndroidHw::falconMonitor, true},
        {"FALCON030 SOUND",     MachineType::Falcon, kFalconOutputLabels,  3, &AndroidHw::falconOutput,  false},
        {"TT030 FAST RAM",      MachineType::Tt,     kTtFastRamLabels,     kTtFastRamCount, &AndroidHw::ttFastRam, true},
    };
    constexpr int kHwSlotCount = int(sizeof kHwSlots / sizeof kHwSlots[0]);
    if (!romPage) hwSlot = -1;

    if (romPage) {
        const MachineType curMachine = kAndroidRoms[romCur].machine;
        ImGui::TextColored(kYellow, "SYSTEM ROM");
        ImGui::SameLine();
        if (hwSlot < 0)
            ImGui::TextDisabled("  tap to switch  ·  cold restart");
        else
            ImGui::TextDisabled("  %s  ·  %s", kHwSlots[hwSlot].name,
                                kHwSlots[hwSlot].cold && kHwSlots[hwSlot].machine == curMachine
                                    ? "cold restart" : "kept for next start");
        {
            const float bw = line * 6.0f;
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - bw + ImGui::GetCursorPosX());
            if (ImGui::Button("BACK", ImVec2(bw, rowH * 0.8f))) {
                if (hwSlot >= 0) hwSlot = -1; else romPage = false;
            }
        }
        ImGui::Separator();
        ImGui::BeginChild("##roms", ImVec2(0, 0), true);
        dragScroll();
        if (hwSlot >= 0) {
            // Liste des valeurs d'un réglage, grammaire de la page DONGLES.
            const HwSlot& s = kHwSlots[hwSlot];
            const int cur = int(hw.*(s.field));
            for (int v = 0; v < s.count; ++v) {
                const bool on = v == cur;
                if (on) ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
                ImGui::PushID(v);
                char lab[96];
                std::snprintf(lab, sizeof lab, "%s%s", on ? "> " : "  ", s.labels[v]);
                if (ImGui::Selectable(lab, on, 0, ImVec2(0, rowH))) {
                    if (!on) {
                        hw.*(s.field) = uint8_t(v);
                        reqHw = true;
                        // Redémarrage de la machine courante : on referme le menu pour le voir.
                        if (s.cold && s.machine == curMachine) { open = false; romPage = false; }
                    }
                    hwSlot = -1;
                }
                ImGui::PopID();
                if (on) ImGui::PopStyleColor();
            }
            ImGui::EndChild();
            ImGui::End();
            return;
        }
        for (int i = 0; i < kAndroidRomCount; ++i) {
            const bool cur = (i == romCur);
            if (cur) ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
            ImGui::PushID(i);
            char label[128];
            std::snprintf(label, sizeof label, "%s%s", cur ? "> " : "  ", kAndroidRoms[i].label);
            if (ImGui::Selectable(label, cur, 0, ImVec2(0, rowH))) {
                // La ROM déjà chargée ne redémarre rien : on referme la page.
                if (!cur) { reqRom = i; open = false; }
                romPage = false;
            }
            ImGui::PopID();
            if (cur) ImGui::PopStyleColor();
        }
        ImGui::Spacing();
        ImGui::TextDisabled("192K = Atari ST, 256K = STE, 512K = TT030 or Falcon030.");
        ImGui::TextDisabled("US = US keyboard, FR = French keyboard. On ST and STE, US = 60 Hz and FR = 50 Hz.");
        ImGui::TextDisabled("The choice is kept for the next launch.");
        // Réglages des profils 68030 : une rangée « nom ... valeur », tapable.
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(kYellow, "TT030 AND FALCON030 SETTINGS");
        for (int k = 0; k < kHwSlotCount; ++k) {
            const HwSlot& s = kHwSlots[k];
            ImGui::PushID(100 + k);
            const ImVec2 p0 = ImGui::GetCursorPos();
            if (ImGui::Selectable("##hw", false, 0, ImVec2(0, rowH))) hwSlot = k;
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + (rowH - line) * 0.5f));
            ImGui::TextUnformatted(s.name);
            ImGui::SameLine(p0.x + line * 14.0f);
            ImGui::TextColored(s.machine == kAndroidRoms[romCur].machine ? kGreen : kDim, "%s",
                               s.labels[int(hw.*(s.field)) % s.count]);
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + rowH + ImGui::GetStyle().ItemSpacing.y));
            ImGui::PopID();
        }
        ImGui::TextDisabled("RAM, fast RAM and monitor restart the machine they belong to. Sound changes at once.");
        // Processeur du clavier : simulé, ou la ROM du HD6301 de l'utilisateur. Taper la
        // rangée bascule ; sans ROM, « réel » ouvre d'abord le sélecteur de fichiers.
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(kYellow, "KEYBOARD");
        {
            ImGui::PushID(200);
            const ImVec2 p0 = ImGui::GetCursorPos();
            if (ImGui::Selectable("##kbd", false, 0, ImVec2(0, rowH))) {
                if (kbdReal) reqKeyboard = 0;
                else if (kbdRom) reqKeyboard = 1;
                else reqPickKbdRom = true;
            }
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + (rowH - line) * 0.5f));
            ImGui::TextUnformatted("KEYBOARD PROCESSOR");
            ImGui::SameLine(p0.x + line * 14.0f);
            ImGui::TextColored(kGreen, "%s", kbdReal ? "REAL (HD6301)" : "SIMULATED");
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + rowH + ImGui::GetStyle().ItemSpacing.y));
            ImGui::PopID();
            ImGui::PushID(201);
            if (ImGui::Selectable(kbdRom ? "  REPLACE KEYBOARD ROM..." : "  LOAD KEYBOARD ROM...", false, 0,
                                  ImVec2(0, rowH)))
                reqPickKbdRom = true;
            ImGui::PopID();
        }
        ImGui::TextDisabled("Real runs the 4 KB ROM of the keyboard's HD6301 (ikbd.rom, not included).");
        ImGui::TextDisabled(kbdRom ? "Your ROM is kept in the app's private storage. Changing restarts the keyboard."
                                   : "Pick your own file: it is copied into the app's private storage.");
        // Résultat du dernier choix (ROM refusée, mode changé) : la boucle le pose dans `status`,
        // que le pied du menu principal montre aussi.
        if (!status.empty()) ImGui::TextColored(kYellow, "%s", status.c_str());
        ImGui::EndChild();
        ImGui::End();
        return;
    }

    // --- PAGE DONGLES : même panneau, deux niveaux ----------------------------
    // Vue d'ensemble = une rangée par emplacement (clé cartouche, puis les cinq
    // ports) avec ce qui y est branché ; taper une rangée ouvre la liste de ses
    // choix, grammaire de la page ROM. Brancher ne redémarre rien : le logiciel
    // sonde sa clé quand il le veut, comme sur le fer (la page Dongles du bureau
    // fait de même).
    if (donglePage) {
        using Port = PortDevices::Port;
        using Dev  = PortDevices::Device;
        static const char* const kPortNames[] = {
            "JOYSTICK 0 (MOUSE)", "JOYSTICK 1", "RS-232", "PRINTER", "CARTRIDGE BUTTON" };
        static_assert(sizeof(kPortNames) / sizeof(kPortNames[0]) == std::size_t(Port::Count),
                      "kPortNames must follow PortDevices::Port");
        ImGui::TextColored(kYellow, "DONGLES");
        ImGui::SameLine();
        if (dongleSlot < 0)
            ImGui::TextDisabled("  tap a slot to change it  ·  no reboot");
        else
            ImGui::TextDisabled("  %s  ·  tap to plug  ·  no reboot",
                                dongleSlot == 0 ? "CARTRIDGE KEY" : kPortNames[dongleSlot - 1]);
        {
            const float bw = line * 6.0f;
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - bw + ImGui::GetCursorPosX());
            if (ImGui::Button("BACK", ImVec2(bw, rowH * 0.8f))) {
                if (dongleSlot >= 0) dongleSlot = -1; else donglePage = false;
            }
        }
        ImGui::Separator();
        ImGui::BeginChild("##dongles", ImVec2(0, 0), true);
        dragScroll();
        // Une rangée tapable « libellé ... valeur », la valeur en vert si branchée.
        auto slotRow = [&](int id, const char* name, const char* value, bool plugged) {
            ImGui::PushID(id);
            const ImVec2 p0 = ImGui::GetCursorPos();
            const bool hit = ImGui::Selectable("##slot", false, 0, ImVec2(0, rowH));
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + (rowH - line) * 0.5f));
            ImGui::TextUnformatted(name);
            ImGui::SameLine(p0.x + line * 14.0f);
            ImGui::TextColored(plugged ? kGreen : kDim, "%s", value);
            ImGui::SetCursorPos(ImVec2(p0.x, p0.y + rowH + ImGui::GetStyle().ItemSpacing.y));
            ImGui::PopID();
            return hit;
        };
        // Une rangée de choix, grammaire de la page ROM (« > » + vert = branché).
        auto choiceRow = [&](int id, const char* label, bool cur) {
            if (cur) ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
            ImGui::PushID(id);
            char lab[160];
            std::snprintf(lab, sizeof lab, "%s%s", cur ? "> " : "  ", label);
            const bool hit = ImGui::Selectable(lab, cur, 0, ImVec2(0, rowH));
            ImGui::PopID();
            if (cur) ImGui::PopStyleColor();
            return hit;
        };

        if (dongleSlot < 0) {
            const auto key = CartridgeKey::Model(cartKey);
            if (slotRow(0, "CARTRIDGE KEY", cartKeyLabel(key), key != CartridgeKey::Model::None))
                dongleSlot = 0;
            for (int p = 0; p < int(Port::Count); ++p) {
                const Dev d = Dev(portDev[p]);
                if (slotRow(1 + p, kPortNames[p], PortDevices::label(d), d != Dev::None))
                    dongleSlot = 1 + p;
            }
            // Bouton de cartouche branché : le presser referme le menu, la machine
            // reprend et voit l'appui (Multiface : GPIP7, Ripper : RI, jusqu'au VBL).
            const Dev btn = Dev(portDev[int(Port::CartButton)]);
            if (btn != Dev::None) {
                ImGui::Spacing();
                const bool mf = btn == Dev::Multiface;
                ImGui::PushStyleColor(ImGuiCol_Text, kOrange);
                if (ImGui::Selectable(mf ? "  PRESS FREEZE BUTTON" : "  PRESS RIPPER BUTTON",
                                      false, 0, ImVec2(0, rowH))) {
                    reqPortButton = true;
                    open = false;
                }
                ImGui::PopStyleColor();
            }
            ImGui::Spacing();
            ImGui::TextDisabled("A game only probes the port it expects: plug the key there.");
            ImGui::TextDisabled("Pro Sound Designer is an 8-bit DAC, not a key. Kept for the next launch.");
        } else if (dongleSlot == 0) {
            for (int m = 0; m < kCartKeyModelCount; ++m)
                if (choiceRow(m, cartKeyLabel(CartridgeKey::Model(m)), m == cartKey)) {
                    if (m != cartKey) reqCartKey = m;
                    dongleSlot = -1;
                }
            ImGui::Spacing();
            ImGui::TextDisabled("On /ROM3 ($FB0000), invisible to TOS. Cubase Lite needs none.");
        } else {
            const int p = dongleSlot - 1;
            for (int di = 0; di < int(Dev::Count); ++di) {
                const Dev d = Dev(di);
                if (!PortDevices::fits(Port(p), d)) continue;   // seulement le port de son jeu
                if (choiceRow(di, PortDevices::label(d), di == portDev[p])) {
                    if (di != portDev[p]) { reqPlugPort = p; reqPlugDev = di; }
                    dongleSlot = -1;
                }
            }
        }
        ImGui::EndChild();
        ImGui::End();
        return;
    }

    // --- PAGE DRIVES : disque dur et disque compact du TT et du Falcon --------
    // Grammaire de la page DONGLES : une rangée par lecteur, taper ouvre la liste des images.
    if (drivesPage) {
        const MachineType mt = kAndroidRoms[romCur].machine;
        const bool tt = mt == MachineType::Tt, falcon = mt == MachineType::Falcon;
        std::string& hd = tt ? hw.ttHd : hw.falconHd;
        ImGui::TextColored(kYellow, "DRIVES");
        ImGui::SameLine();
        ImGui::TextDisabled(drivesSlot < 0 ? "  tap a drive to change it"
                            : drivesSlot == 0 ? "  hard disk  ·  restarts the machine"
                                              : "  CD-ROM disc  ·  inserted at once");
        {
            const float bw = line * 6.0f;
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - bw + ImGui::GetCursorPosX());
            if (ImGui::Button("BACK", ImVec2(bw, rowH * 0.8f))) {
                if (drivesSlot >= 0) drivesSlot = -1; else drivesPage = false;
            }
        }
        ImGui::Separator();
        ImGui::BeginChild("##drives", ImVec2(0, 0), true);
        dragScroll();
        auto name = [](const std::string& p) { return p.empty() ? std::string("None") : fs::path(p).filename().string(); };
        auto choiceRow = [&](int id, const std::string& label, bool cur) {
            if (cur) ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
            ImGui::PushID(id);
            const bool hit = ImGui::Selectable(((cur ? "> " : "  ") + label).c_str(), cur, 0, ImVec2(0, rowH));
            ImGui::PopID();
            if (cur) ImGui::PopStyleColor();
            return hit;
        };
        if (!tt && !falcon) {
            ImGui::TextDisabled("Hard disks and CD-ROM drives: TT030 and Falcon030 only.");
            ImGui::TextDisabled("Choose an EmuTOS 512K entry on the ROM page.");
        } else if (drivesSlot < 0) {
            auto slotRow = [&](int id, const char* label, const std::string& value) {
                ImGui::PushID(id);
                const ImVec2 p0 = ImGui::GetCursorPos();
                const bool hit = ImGui::Selectable("##slot", false, 0, ImVec2(0, rowH));
                ImGui::SetCursorPos(ImVec2(p0.x, p0.y + (rowH - line) * 0.5f));
                ImGui::TextUnformatted(label);
                ImGui::SameLine(p0.x + line * 16.0f);
                ImGui::TextColored(value.empty() ? kDim : kGreen, "%s", name(value).c_str());
                ImGui::SetCursorPos(ImVec2(p0.x, p0.y + rowH + ImGui::GetStyle().ItemSpacing.y));
                ImGui::PopID();
                return hit;
            };
            if (slotRow(0, tt ? "HARD DISK (SCSI 0)" : "HARD DISK (IDE MASTER)", hd)) drivesSlot = 0;
            if (slotRow(1, "CD-ROM (SCSI 6)", hw.cd)) drivesSlot = 1;
            ImGui::Spacing();
            if (!importDir.empty()) {
                ImGui::TextDisabled("Copy .scsi/.ide/.hd/.raw/.vhd disks and .iso/.cue discs (with their .bin) to");
                ImGui::TextDisabled("  %s", importDir.c_str());
            }
            ImGui::TextDisabled("The Atari writes to the hard disk image. A CD-ROM needs a driver (MetaDOS).");
            ImGui::TextDisabled("TT fast RAM: ROM page. Kept for the next launch.");
        } else {
            const std::vector<std::string>& list = drivesSlot == 0 ? hdImages : cdImages;
            std::string& cur = drivesSlot == 0 ? hd : hw.cd;
            if (choiceRow(-1, drivesSlot == 0 ? "None (no hard disk)" : "None (eject)", cur.empty())) {
                if (!cur.empty()) { cur.clear(); reqHw = true; }
                drivesSlot = -1;
            }
            for (int i = 0; i < int(list.size()); ++i)
                if (choiceRow(i, fs::path(list[i]).filename().string(), list[i] == cur)) {
                    if (list[i] != cur) { cur = list[i]; reqHw = true; }
                    drivesSlot = -1;
                    // Un disque dur redémarre la machine : on referme le menu pour le voir.
                    if (reqHw && &cur == &hd) { open = false; drivesPage = false; }
                }
            if (list.empty()) ImGui::TextDisabled(drivesSlot == 0 ? "(no hard disk image found)" : "(no disc image found)");
        }
        ImGui::EndChild();
        ImGui::End();
        return;
    }

    ImGui::TextColored(kYellow, "MENU");
    ImGui::SameLine();
    ImGui::TextDisabled("  tap a game to insert it  ·  no reboot");
    {
        // Largeur au moins celle du libellé le plus long : à 6 hauteurs de ligne,
        // « REWIND: OFF » sortait de son bouton (« OF » visible) sur l'émulateur
        // Android 1080×2400 (capture du 2026-11-12) — la police à chasse fixe de
        // ce menu est plus large que la hauteur de ligne ne le laisse supposer.
        const float bw = std::max(line * 6.0f, ImGui::CalcTextSize("REWIND: OFF").x
                                               + 2.0f * ImGui::GetStyle().FramePadding.x);
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 2.0f * bw - sp + ImGui::GetCursorPosX());
        // Bascule du retour arrière : éteint par défaut, comme l'option du bureau.
        if (ImGui::Button(rewindOn ? "REWIND: ON" : "REWIND: OFF", ImVec2(bw, rowH * 0.8f)))
            rewindOn = !rewindOn;
        ImGui::SameLine();
        if (ImGui::Button("RESUME", ImVec2(bw, rowH * 0.8f))) open = false;
    }
    ImGui::Separator();

    // Les actions sont sur UNE rangée horizontale, contre le bas. La borne les
    // empile verticalement — c'est bon sur un téléviseur piloté à la manette,
    // mais un téléphone tenu en paysage est large et BAS : empilées, elles ne
    // laissaient que deux jeux visibles.
    const float footer = rowH + ImGui::GetTextLineHeightWithSpacing()
                       + ImGui::GetStyle().ItemSpacing.y * 2.0f;

    ImGui::TextColored(kGreen, "GAMES");
    ImGui::BeginChild("##list", ImVec2(0, ImGui::GetContentRegionAvail().y - footer), true);
    dragScroll();
    if (disks.empty()) ImGui::TextDisabled("(no floppy image found)");
    const std::string mrefL = lowerOf(fs::path(mounted).filename().string());
    for (int i = 0; i < int(disks.size()); ++i) {
        const std::string fn = fs::path(disks[i]).filename().string();
        const bool cur     = (disks[i] == mounted);
        const bool sel     = (i == diskSel);
        // Les SUITES du jeu monté (face B, disk 2…) sont teintées : c'est ce
        // qu'on cherche neuf fois sur dix en ouvrant ce menu.
        const bool sibling = !mrefL.empty() && !cur && areSiblingImages(lowerOf(fn), mrefL);
        if (cur)          ImGui::PushStyleColor(ImGuiCol_Text, kGreen);
        else if (sibling) ImGui::PushStyleColor(ImGuiCol_Text, kYellow);
        ImGui::PushID(i);
        char label[512];
        std::snprintf(label, sizeof label, "%s%s", cur ? "> " : "  ", fn.c_str());
        if (ImGui::Selectable(label, sel, 0, ImVec2(0, rowH))) {
            diskSel  = i;
            reqMount = disks[i];      // INSÉRER à chaud, sans redémarrer
            open     = false;
        }
        ImGui::PopID();
        if (cur || sibling) ImGui::PopStyleColor();
    }
    // Où déposer ses images : le dossier EXTERNE, le seul qu'un utilisateur atteigne
    // (USB/MTP depuis un ordinateur). Afficher le dossier interne invitait à copier
    // là où rien ne peut écrire sans root. Toujours affiché, en fin de liste.
    ImGui::Spacing();
    if (!importDir.empty()) {
        ImGui::TextDisabled("Add games: copy .st/.msa/.dim/.stt/.stx/.ipf files over USB to");
        ImGui::TextDisabled("  %s", importDir.c_str());
        ImGui::TextDisabled("then tap RESCAN.");
    } else {
        ImGui::TextDisabled("Shared storage unavailable: games cannot be imported right now.");
    }
    ImGui::EndChild();

    // Huit actions côte à côte, largeur égale (cf. la réserve `footer`).
    {
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const float bw = (ImGui::GetContentRegionAvail().x - 7.0f * sp) / 8.0f;
        if (actionRow("RESTART", kOrange, ImVec2(bw, rowH))) { reqRestart = true; open = false; }
        ImGui::SameLine();
        // Le menu se referme : le recul se voit aussitôt, la partie reprend de là.
        if (actionRow("REWIND", kYellow, ImVec2(bw, rowH))) { reqRewind = true; open = false; }
        ImGui::SameLine();
        if (actionRow("KEYBOARD", ImVec4(0.55f, 0.80f, 1.00f, 1.0f), ImVec2(bw, rowH))) {
            keysPage = true; open = false;
        }
        ImGui::SameLine();
        if (actionRow("RESCAN", ImVec4(0.60f, 0.95f, 0.60f, 1.0f), ImVec2(bw, rowH))) reqRescan = true;
        ImGui::SameLine();
        if (actionRow("ROM", ImVec4(0.85f, 0.70f, 1.00f, 1.0f), ImVec2(bw, rowH))) romPage = true;
        ImGui::SameLine();
        if (actionRow("DONGLES", ImVec4(0.95f, 0.85f, 0.55f, 1.0f), ImVec2(bw, rowH))) {
            donglePage = true; dongleSlot = -1;
        }
        ImGui::SameLine();
        if (actionRow("DRIVES", ImVec4(0.70f, 0.90f, 1.00f, 1.0f), ImVec2(bw, rowH))) {
            drivesPage = true; drivesSlot = -1; refreshDrives();
        }
        ImGui::SameLine();
        if (actionRow("QUIT", ImVec4(1.00f, 0.50f, 0.40f, 1.0f), ImVec2(bw, rowH)))   reqQuit = true;
    }

    // Les dumps ont des noms à rallonge (« Blood Money (1989)(Psygnosis)[cr
    // Replicants][t].st ») : on tronque, sinon le pied de page sort du cadre.
    std::string inA = mounted.empty() ? std::string("(none)")
                                      : fs::path(mounted).filename().string();
    if (inA.size() > 38) {
        // Couper au BORD d'un point de code : les noms de dumps sont pleins
        // d'accents, et trancher un octet de continuation UTF-8 (10xxxxxx)
        // laisse une séquence invalide en fin de chaîne.
        std::size_t cut = 37;
        while (cut > 0 && (static_cast<unsigned char>(inA[cut]) & 0xC0) == 0x80) --cut;
        inA = inA.substr(0, cut) + "\u2026";
    }
    ImGui::PushStyleColor(ImGuiCol_Text, kDim);
    ImGui::Text("Games found: %d   ·   in A: %s%s%s", int(disks.size()), inA.c_str(),
                status.empty() ? "" : "   ·   ", status.c_str());
    ImGui::PopStyleColor();
    ImGui::End();
}

}  // namespace neost
