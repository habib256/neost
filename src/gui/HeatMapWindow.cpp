// =============================================================================
//  HeatMapWindow.cpp — la fenêtre « Memory Heatmap » : cycle de vie de la carte,
//  barre d'outils, ligne d'état, raccourcis clavier, gel et script de harnais.
//  La carte elle-même est dessinée par HeatMapCanvas.cpp. Cf. HeatMapWindow.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/HeatMapWindow.hpp"
#include "gui/HeatMapWindowState.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <string>

#include "core/Machine.hpp"
#include "core/Pacing.hpp"
#include "gui/App.hpp"
#include "gui/DebugWindows.hpp"
#include "gui/StKeys.hpp"
#include "gui/UiCommon.hpp"
#include "headless/HeatReport.hpp"   // writeHeatImage : le même dessin que --heatmap
#include "util/Log.hpp"

namespace {

using Region = hv::Region;

// Copie figée : au plus 128 Mo de pages (dates, couche détail) — au-delà, les
// pages visibles restantes ne sont pas gardées et la fenêtre le dit. Les octets
// d'une région (le fond) ne sont copiés que jusqu'à 16 Mo.
constexpr std::size_t kFreezeBudget = std::size_t(128) << 20;
constexpr uint32_t    kFreezeValuesMax = 16u << 20;

HeatWindow& state(App& A) {
    if (!A.heatWin) A.heatWin.reset(new HeatWindow);
    return *A.heatWin;
}

uint64_t mix(uint64_t h, uint64_t v) { return (h ^ v) * 0x100000001B3ull + 0x9E3779B97F4A7C15ull; }

// Deux dispositions identiques (même rangement des tuiles) : rien à recadrer.
bool sameLayout(const hv::Layout& a, const hv::Layout& b) {
    if (a.columns.size() != b.columns.size() || a.width != b.width || a.height != b.height) return false;
    for (std::size_t i = 0; i < a.columns.size(); ++i)
        if (a.columns[i].x != b.columns[i].x || a.columns[i].y != b.columns[i].y
            || a.columns[i].rowCells != b.columns[i].rowCells)
            return false;
    return true;
}

void syncOptionsFromApp(App& A, HeatWindow& S) {
    if (S.optParsed && A.heatOpts == S.optText) return;
    S.opt = hv::parseOptions(A.heatOpts);
    S.optText = hv::optionsText(S.opt);
    A.heatOpts = S.optText;
    S.optParsed = true;
}
void syncOptionsToApp(App& A, HeatWindow& S) {
    const std::string t = hv::optionsText(S.opt);
    if (t == S.optText) return;
    S.optText = t;
    A.heatOpts = t;
}

void unfreeze(HeatWindow& S) {
    S.frozen = false;
    S.frozenMap.reset();
    for (auto& d : S.frozenData) { d.clear(); d.shrink_to_fit(); }
    S.frozenMem = hv::MemoryMap{};
    S.frozenBytes = S.frozenPagesLeft = 0;
}

// Fige ce qui est affiché : les pages de la carte que la vue montre (bornées par
// kFreezeBudget) et les octets des régions. L'enregistrement continue derrière.
void freezeNow(HeatWindow& S, const HeatMap& live) {
    unfreeze(S);
    S.frozenMap = std::make_unique<HeatMap>();
    S.frozenMap->freezeClockFrom(live);
    std::size_t used = 0, left = 0;
    for (const hv::PageSpan& p : hv::visiblePages(S.layout, S.t, S.viewW, S.viewH)) {
        used += S.frozenMap->copyPages(live, p.region, p.first, p.end, kFreezeBudget - std::min(used, kFreezeBudget));
        for (uint32_t i = p.first; i < p.end; ++i)
            if (live.page(p.region, i) && !S.frozenMap->page(p.region, i)) ++left;
    }
    S.frozenMem = S.map;
    for (int r = 0; r < HeatMap::kRegions; ++r) {
        hv::RegionSpan& rs = S.frozenMem.region[r];
        if (!rs.data || !rs.dataBytes) continue;
        if (rs.dataBytes > kFreezeValuesMax) { rs.data = nullptr; rs.dataBytes = 0; continue; }
        S.frozenData[r].assign(rs.data, rs.data + rs.dataBytes);
        rs.data = S.frozenData[r].data();
        used += rs.dataBytes;
    }
    S.frozenBytes = used;
    S.frozenPagesLeft = left;
    S.frozen = true;
}

void clearMap(HeatWindow& S) {
    unfreeze(S);
    if (HeatMap* h = S.session.map()) h->clear();
}

// Saisie « Go to » : adresse hexadécimale ou symbole ; zoom lisible, centrage, sélection.
void gotoText(App& A, HeatWindow& S, Machine& m, const std::string& text) {
    uint32_t addr = 0;
    std::string t = text;
    while (!t.empty() && t.back() == ' ') t.pop_back();
    while (!t.empty() && t.front() == ' ') t.erase(t.begin());
    if (t.empty()) return;
    if (!hv::parseHexAddress(t, addr) && !A.symbols.lookup(t, addr)) {
        S.gotoMsg = "Unknown address or symbol: " + t;
        S.gotoMsgFrames = 240;
        return;
    }
    const hv::CellRef c = hv::locateAddress(S.layout, S.frozen ? S.frozenMem : S.map, m.bus.normalizeAddress(addr));
    if (!c.valid()) {
        char b[96];
        std::snprintf(b, sizeof b, "$%0*X is not shown on the map", S.map.addressDigits, addr);
        S.gotoMsg = b;
        S.gotoMsgFrames = 240;
        return;
    }
    const double readable = hv::readableZoom(ImGui::CalcTextSize("0").x, ImGui::GetTextLineHeight(), 4);
    heatJump(S, c, readable);
    S.gotoMsg.clear();
}

// Recule (-1) ou avance (+1) dans l'historique des sauts.
void navigate(HeatWindow& S, int dir) {
    hv::NavSpot to;
    const hv::NavSpot here = heatHere(S);
    if (dir < 0 ? S.nav.back(here, to) : S.nav.forward(here, to)) heatGoSpot(S, to);
}

// Export de la carte ENTIÈRE, PNG par défaut (PPM si le nom finit autrement), par le
// chemin de --heatmap (heatreport::writeHeatImage) : même dessin, mêmes options.
std::string defaultExportPath() {
    char name[64];
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::strftime(name, sizeof name, "heatmap-%Y%m%d-%H%M%S.png", &tm);
    std::error_code ec;
    const std::filesystem::path dir = std::filesystem::current_path(ec);
    return ec ? std::string(name) : (dir / name).string();
}
// `overwrite` : écraser un fichier existant (le popup le demande d'abord ; la commande
// `export` du harnais l'accepte et le dit). Extension inconnue : refus (hv::exportType).
bool exportMap(HeatWindow& S, Machine& m, const HeatMap* heat, std::string path, bool overwrite) {
    if (!heat || path.empty()) return false;
    if (hv::exportType(path) == hv::ExportType::Unknown) {
        heatNote(S, "Not written: use a .png or .ppm name (" + path + ")", true);
        return false;
    }
    std::error_code ec;
    const bool existed = std::filesystem::exists(path, ec);
    if (existed && !overwrite) {
        heatNote(S, "Not written: " + path + " already exists", true);
        return false;
    }
    const bool ok = neost::heatreport::writeHeatImage(*heat, m, path.c_str(), S.opt, m.frameCycles(), 1024);
    heatNote(S, ok ? std::string(existed ? "Map overwritten: " : "Map written to ") + path : "Could not write " + path,
             !ok);
    return ok;
}

// ---- Barre d'outils -----------------------------------------------------------------------
// Retour à la ligne propre : l'élément suivant reste sur la ligne s'il y tient.
// Les rectangles posés sont gardés (harnais : recouvrement, débordement à droite).
struct Flow {
    float right = 0;
    bool  first = true;
    std::vector<ImVec4>* rects = nullptr;
    void mark() {
        if (!rects) return;
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        rects->emplace_back(a.x, a.y, b.x, b.y);
    }
    void next(float w) {
        if (first) { first = false; return; }
        mark();
        const ImGuiStyle& st = ImGui::GetStyle();
        const float x = ImGui::GetItemRectMax().x + st.ItemSpacing.x;
        if (x + w <= right) ImGui::SameLine();
    }
};
float buttonWidth(const char* label) {
    return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}

const char* kKindLetter[HeatMap::kKinds] = {"R", "W", "X", "M"};
const char* kKindTip[HeatMap::kKinds] = {
    "Read: data read by the CPU (blue)",
    "Write: data written by the CPU (red)",
    "Execute: instructions run by the CPU (green)",
    "Bus master: blitter, floppy/hard disk DMA, DMA sound, host transfers (amber)"};

ImU32 kindU32(int k, int alpha = 255) {
    const hv::Rgb c = hv::kindColor(k);
    return IM_COL32(c.r, c.g, c.b, alpha);
}

// Une puce colorée R / W / X / M : légende ET filtre.
bool kindChip(int k, bool on) {
    const float side = ImGui::GetFrameHeight();
    ImGui::PushID(k);
    char id[24];
    std::snprintf(id, sizeof id, "%s##kindchip", kKindLetter[k]);   // libellé : harnais (item R##kindchip)
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(side, side));
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool hov = ImGui::IsItemHovered();
    dl->AddRectFilled(a, b, on ? kindU32(k, hov ? 255 : 225) : IM_COL32(48, 50, 56, 255), 3.0f);
    if (!on) dl->AddRect(a, b, kindU32(k, 160), 3.0f, 0, 1.5f);
    const ImVec2 ts = ImGui::CalcTextSize(kKindLetter[k]);
    const hv::Rgb c = hv::kindColor(k);
    const bool dark = on && hv::darkInkOn(0xFF000000u | (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | c.b);
    dl->AddText(ImVec2((a.x + b.x - ts.x) * 0.5f, (a.y + b.y - ts.y) * 0.5f),
                on ? (dark ? IM_COL32(0, 0, 0, 255) : IM_COL32(255, 255, 255, 255)) : kindU32(k, 200),
                kKindLetter[k]);
    if (hov) heatTip("%s\nClick to %s.", kKindTip[k], on ? "hide" : "show");
    ImGui::PopID();
    return clicked;
}

bool toggleButton(const char* label, bool on, const char* tip) {
    if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    const bool clicked = ImGui::Button(label);
    if (on) ImGui::PopStyleColor();
    if (tip && ImGui::IsItemHovered()) heatTip("%s", tip);
    return clicked;
}

void toolbar(App& A, HeatWindow& S, Machine& m) {
    hv::Options& o = S.opt;
    Flow f;
    f.right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    S.tbRects.clear();
    S.tbRight = f.right;
    f.rects = &S.tbRects;
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    // Mode.
    f.next(buttonWidth("Recent") + buttonWidth("Cumulative") + 2);
    ImGui::BeginGroup();
    if (toggleButton("Recent", !o.cumulative, "Brightness = how recently a cell was accessed (fades over the fade time)."))
        o.cumulative = false;
    ImGui::SameLine(0, 2);
    if (toggleButton("Cumulative", o.cumulative,
                     "Brightness = number of accesses since Clear (logarithmic).\n"
                     "Counts are recorded only in this mode."))
        o.cumulative = true;
    ImGui::EndGroup();

    // Types : légende et filtre.
    const float chip = ImGui::GetFrameHeight();
    f.next(4 * chip + 3 * 3);
    ImGui::BeginGroup();
    for (int k = 0; k < HeatMap::kKinds; ++k) {
        if (k) ImGui::SameLine(0, 3);
        if (kindChip(k, hv::shows(o.show, k))) o.show = uint8_t(o.show ^ (1u << k));
    }
    ImGui::EndGroup();

    // Filtre d'affichage : ne touche ni aux compteurs ni aux adresses physiques.
    const uint32_t ramBytes = S.map[Region::StRam].bytes;
    const unsigned banks = (ramBytes + hv::kStRamBlockBytes - 1) / hv::kStRamBlockBytes;
    if (banks) {
        const unsigned installed = (1u << banks) - 1;
        const bool allShown = (o.stRamBanks & installed) == installed;
        const char* label = allShown ? "ST-RAM" : "ST-RAM *";
        f.next(buttonWidth(label));
        if (toggleButton(allShown ? "ST-RAM###stram" : "ST-RAM *###stram", allShown,
                         "Choose which 1 MiB blocks of ST-RAM to display"))
            ImGui::OpenPopup("##stram-banks");
        if (ImGui::BeginPopup("##stram-banks")) {
            if (ImGui::MenuItem("Show all", nullptr, false, !allShown)) o.stRamBanks |= uint16_t(installed);
            if (ImGui::MenuItem("Hide all", nullptr, false, (o.stRamBanks & installed) != 0))
                o.stRamBanks &= uint16_t(~installed);
            ImGui::Separator();
            for (unsigned bank = 0; bank < banks; ++bank) {
                const uint32_t first = bank * hv::kStRamBlockBytes;
                const uint32_t end = std::min(first + hv::kStRamBlockBytes, ramBytes);
                char name[48];
                if (end - first == hv::kStRamBlockBytes)
                    std::snprintf(name, sizeof name, "$%06X–$%06X  (1 MiB)", first, end - 1);
                else
                    std::snprintf(name, sizeof name, "$%06X–$%06X  (%u KiB)", first, end - 1, (end - first) >> 10);
                const uint16_t bit = uint16_t(1u << bank);
                ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
                if (ImGui::MenuItem(name, nullptr, (o.stRamBanks & bit) != 0)) o.stRamBanks ^= bit;
                ImGui::PopItemFlag();
            }
            ImGui::EndPopup();
        }
    }

    // Autres régions affichées.
    const bool hasTt = S.map[Region::TtRam].bytes != 0;
    const char* fastRam = heatRegionName(Region::TtRam, S.map);
    f.next((hasTt ? buttonWidth(fastRam) + 2 : 0) + buttonWidth("ROM") + 2 + buttonWidth("Cart/IO"));
    ImGui::BeginGroup();
    if (hasTt) {
        if (toggleButton(fastRam, o.showTtRam, "Show the fast memory column")) o.showTtRam = !o.showTtRam;
        ImGui::SameLine(0, 2);
    }
    if (toggleButton("ROM", o.showRom, "Show the TOS ROM region")) o.showRom = !o.showRom;
    ImGui::SameLine(0, 2);
    if (toggleButton("Cart/IO", o.showCartIo, "Show the cartridge port and I/O registers below the ROM"))
        o.showCartIo = !o.showCartIo;
    ImGui::EndGroup();

    // Fondu (Recent).
    const float fadeW = 130.0f;
    f.next(fadeW + ImGui::CalcTextSize("Fade").x + sp);
    ImGui::BeginDisabled(o.cumulative);
    ImGui::SetNextItemWidth(fadeW);
    ImGui::SliderInt("Fade", &o.fadeFrames, 1, 1500, "%d fr", ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        heatTip("Recent mode: frames for an access to fade to its floor level.");
    ImGui::EndDisabled();

    // Effacer, figer.
    f.next(buttonWidth("Clear") + 2 + buttonWidth("Freeze"));
    ImGui::BeginGroup();
    if (ImGui::Button("Clear")) clearMap(S);
    if (ImGui::IsItemHovered()) heatTip("Forget every recorded access (key C).");
    ImGui::SameLine(0, 2);
    if (toggleButton("Freeze", S.frozen, nullptr)) {
        if (S.frozen) unfreeze(S);
        else if (const HeatMap* live = S.session.map()) freezeNow(S, *live);
    }
    if (ImGui::IsItemHovered()) {
        if (S.frozen)
            heatTip("Frozen copy: %.1f MB (pages visible when frozen%s).\n"
                              "Recording goes on behind it. Click to go live again.",
                              double(S.frozenBytes) / 1048576.0,
                              S.frozenPagesLeft ? ", some left out: 128 MB cap" : "");
        else
            heatTip("Keep a copy of what is shown while recording goes on.\n"
                              "Only the pages visible now are kept (128 MB at most).");
    }
    ImGui::EndGroup();

    // Historique des sauts, inspecteur, export.
    f.next(buttonWidth("<") + 2 + buttonWidth(">"));
    ImGui::BeginGroup();
    ImGui::BeginDisabled(!S.nav.canBack());
    if (ImGui::Button("<")) navigate(S, -1);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) heatTip("Back to the place before the last jump (Alt+Left).");
    ImGui::SameLine(0, 2);
    ImGui::BeginDisabled(!S.nav.canForward());
    if (ImGui::Button(">")) navigate(S, +1);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) heatTip("Forward again (Alt+Right).");
    ImGui::EndGroup();
    f.next(buttonWidth("Inspector") + 2 + buttonWidth("Export"));
    ImGui::BeginGroup();
    if (toggleButton("Inspector", o.inspector,
                     "Side panel: ages, counts and the last reader/writer of the selected cell,\n"
                     "the selected range, and the most accessed cells.\n"
                     "Counts accesses while open (recording costs a bit more)."))
        o.inspector = !o.inspector;
    ImGui::SameLine(0, 2);
    if (ImGui::Button("Export")) {
        S.exportOpen = true;
        std::snprintf(S.exportBuf, sizeof S.exportBuf, "%s", defaultExportPath().c_str());
        S.exportConfirm.clear();
        ImGui::OpenPopup("##heatexport");
    }
    if (ImGui::IsItemHovered())
        heatTip("Write the whole map as a PNG image (PPM if the name ends in .ppm),\n"
                          "as neost-headless --heatmap does.");
    if (ImGui::BeginPopup("##heatexport")) {
        S.popupOpen = true;
        heatCloseMenus(S);
        ImGui::TextUnformatted("Export the whole map (1024 pixels wide; .png, or .ppm)");
        ImGui::SetNextItemWidth(420.0f);
        const bool enter = ImGui::InputText("##heatexportpath", S.exportBuf, sizeof S.exportBuf,
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        // Nom vérifié avant d'écrire : extension inconnue refusée, fichier existant
        // écrasé seulement après un second « Save » sur le même nom.
        std::string path = S.exportBuf;
        const hv::ExportType type = path.empty() ? hv::ExportType::Unknown : hv::exportType(path);
        std::error_code ec;
        const bool exists = type != hv::ExportType::Unknown && std::filesystem::exists(path, ec);
        const bool confirming = exists && S.exportConfirm == path;
        if (ImGui::Button(confirming ? "Overwrite" : "Save") || enter) {
            if (type == hv::ExportType::Unknown) {
                S.exportConfirm.clear();
                S.exportProblem = "Use a .png or .ppm name.";
            } else if (exists && !confirming) {
                S.exportConfirm = path;
                S.exportProblem = "This file exists: press Overwrite to replace it.";
            } else {
                const HeatMap* shown = S.frozen ? S.frozenMap.get() : S.session.map();
                exportMap(S, m, shown, path, true);
                S.exportConfirm.clear();
                S.exportProblem.clear();
                ImGui::CloseCurrentPopup();
            }
        }
        if (S.exportConfirm != path && !S.exportConfirm.empty()) S.exportConfirm.clear();   // nom changé
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) { S.exportConfirm.clear(); S.exportProblem.clear(); ImGui::CloseCurrentPopup(); }
        if (!S.exportProblem.empty()) ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s", S.exportProblem.c_str());
        if (S.frozen)
            ImGui::TextDisabled("Frozen view: only the pages kept by Freeze are in the image.");
        ImGui::EndPopup();
    }
    ImGui::EndGroup();

    // Largeur de ligne.
    char rowLabel[24];
    if (o.rowCells == hv::kScreenRowCells) std::snprintf(rowLabel, sizeof rowLabel, "screen");
    else std::snprintf(rowLabel, sizeof rowLabel, "%d", o.rowCells);
    const float rowW = ImGui::CalcTextSize("screen").x + ImGui::GetFrameHeight() + 16.0f;
    f.next(rowW + ImGui::CalcTextSize("Row").x + sp);
    ImGui::SetNextItemWidth(rowW);
    if (ImGui::BeginCombo("Row", rowLabel)) {
        S.popupOpen = true;
        heatCloseMenus(S);
        for (int c = hv::kMinRowCells; c <= hv::kMaxRowCells; c *= 2) {
            char b[16];
            std::snprintf(b, sizeof b, "%d", c);
            if (ImGui::Selectable(b, o.rowCells == c)) o.rowCells = c;
        }
        if (ImGui::Selectable("screen (80 words, 160 bytes)", o.rowCells == hv::kScreenRowCells))
            o.rowCells = hv::kScreenRowCells;
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) heatTip("Words per row of the map.");

    // Menu View.
    f.next(buttonWidth("View"));
    if (ImGui::Button("View")) ImGui::OpenPopup("##heatviewmenu");
    if (ImGui::BeginPopup("##heatviewmenu")) {
        S.popupOpen = true;
        heatCloseMenus(S);
        ImGui::MenuItem("Region names", nullptr, &o.regions);
        ImGui::MenuItem("Symbols", nullptr, &o.symbols, A.symbols.count() > 0);
        ImGui::MenuItem("Video memory marker", nullptr, &o.video);
        ImGui::MenuItem("Address 0 at the bottom", nullptr, &o.bottomUp);
        ImGui::MenuItem("Fill the window", nullptr, &o.fill);
        ImGui::Separator();
        ImGui::MenuItem("Trail of old accesses", nullptr, &o.trail, !o.cumulative);
        ImGui::MenuItem("Glow of fresh accesses", nullptr, &o.glow, !o.cumulative);
        ImGui::Separator();
        if (ImGui::MenuItem("Whole memory", "Home")) { S.atFit = true; S.haveView = false; }
        ImGui::EndPopup();
    }

    // Aller à.
    const float gotoW = 170.0f;
    f.next(gotoW);
    if (S.focusGoto) { ImGui::SetKeyboardFocusHere(); S.focusGoto = false; }
    ImGui::SetNextItemWidth(gotoW);
    if (ImGui::InputTextWithHint("##heatgoto", "Go to $addr / symbol", S.gotoBuf, sizeof S.gotoBuf,
                                 ImGuiInputTextFlags_EnterReturnsTrue)) {
        gotoText(A, S, m, S.gotoBuf);
    }
    if (ImGui::IsItemHovered()) heatTip("Hex address or symbol name (Ctrl+G). Zooms until values are readable.");

    // Rappel discret : la carte attachée ralentit l'émulation.
    const char* slow = S.frozen ? "frozen view - still recording" : "recording - emulation slower";
    f.next(ImGui::CalcTextSize(slow).x);
    ImGui::TextDisabled("%s", slow);
    f.mark();
    if (ImGui::IsItemHovered())
        heatTip("While this window is shown, every memory access is recorded:\n"
                          "emulation costs about 1.55x to 1.7x more host time. Close, collapse\n"
                          "or hide the window to detach the recorder (no cost at all).");
}

// ---- Ligne d'état ---------------------------------------------------------------------------
// Texte coulé : chaque morceau reste sur la ligne s'il y tient.
struct Line {
    float right = 0;
    bool first = true;
    void put(const char* text, ImU32 col = 0) {
        const float w = ImGui::CalcTextSize(text).x;
        if (!first) {
            const float x = ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x;
            if (x + w <= right) ImGui::SameLine();
        }
        first = false;
        if (col) {
            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::TextUnformatted(text);
            ImGui::PopStyleColor();
        } else {
            ImGui::TextUnformatted(text);
        }
    }
    void put(const std::string& s, ImU32 col = 0) { put(s.c_str(), col); }
};

std::string symbolText(const App& A, uint32_t addr) {
    uint32_t off = 0;
    const std::string n = A.symbols.nameFor(addr, &off);
    if (n.empty() || off >= 0x10000) return {};
    char b[32];
    if (!off) return "<" + n + ">";
    std::snprintf(b, sizeof b, "+$%X", unsigned(off));
    return "<" + n + b + ">";
}

const char* sourceName(HeatMap::Source s) {
    switch (s) {
        case HeatMap::Source::Blitter: return "blitter";
        case HeatMap::Source::Disk:    return "disk DMA";
        case HeatMap::Source::Sound:   return "DMA sound";
        case HeatMap::Source::Host:    return "host transfer";
        case HeatMap::Source::None:    break;
    }
    return "-";
}

void statusLine(App& A, HeatWindow& S, Machine& m, const HeatMap* heat, uint32_t now) {
    const ImU32 dim = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 bright = IM_COL32(255, 230, 140, 255);
    const ImU32 symCol = IM_COL32(255, 140, 225, 255);
    Line ln;
    ln.right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    const hv::CellRef c = S.hover.valid() ? S.hover : S.sel;
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    char b[160];
    if (!c.valid()) {
        for (const char* hint : {"Wheel: zoom", "Drag: pan", "Click: select", "Shift+drag: range",
                                 "Double-click: open", "Right-click: menu", "Home: whole memory", "Ctrl+G: go to",
                                 "Alt+Left/Right: back/forward"})
            ln.put(hint, dim);
        ln.first = true;
        std::snprintf(b, sizeof b, "%zu pages of 4 KB recorded%s", heat ? heat->allocatedPages() : std::size_t(0),
                      heat && heat->detail() ? ", counting accesses" : "");
        ln.put(b, dim);
    } else {
        const uint32_t off = c.cell << HeatMap::kCellShift;
        const uint32_t addr = hv::cellAddress(mem, c.region, c.cell);
        if (!S.hover.valid()) ln.put("Selected", IM_COL32(255, 214, 64, 255));
        std::string path = heatRegionName(c.region, S.map);
        if (const hv::NamedRange* n = hv::rangeAt(S.ranges, c.region, off))
            path += std::string(" > ") + n->name;
        const hv::SystemVariable* sv = c.region == Region::StRam ? hv::systemVariableAt(off) : nullptr;
        if (sv) {
            path += std::string(" > ") + sv->name;
            if (off > sv->addr) {
                std::snprintf(b, sizeof b, "+%u", unsigned(off - sv->addr));
                path += b;
            }
        }
        ln.put(path + " >", dim);
        std::snprintf(b, sizeof b, "$%0*X", mem.addressDigits, addr);
        ln.put(b, bright);
        const std::string sym = symbolText(A, addr);
        if (!sym.empty()) ln.put(sym, symCol);
        if (sv) ln.put(std::string("(") + sv->what + ")", dim);
        const hv::RegionSpan& rs = mem[c.region];
        if (rs.data && off + 1 < rs.dataBytes) {
            const uint8_t hi = rs.data[off], lo = rs.data[off + 1];
            auto pr = [](uint8_t v) { return (v >= 0x20 && v < 0x7F) ? char(v) : '.'; };
            std::snprintf(b, sizeof b, "= $%04X '%c%c'", unsigned((hi << 8) | lo), pr(hi), pr(lo));
            ln.put(b);
        } else if (hv::registerRegion(c.region)) {
            ln.put("(register not read: side effects)", dim);
        }
        // Position à l'écran (ST et STE : mémoire écran en plans entrelacés).
        if (c.region == Region::StRam && m.machineType() != MachineType::Tt && m.machineType() != MachineType::Falcon) {
            const Shifter& sh = m.shifter;
            const int mode = sh.mode == Shifter::Mode::High ? 2 : sh.mode == Shifter::Mode::Medium ? 1 : 0;
            const hv::ScreenGeometry g = hv::stScreenGeometry(sh.videoBase, mode, sh.lineWidth, sh.hwScrollCount,
                                                              sh.hwScrollPrefetch);
            const hv::ScreenSpot sp = hv::screenSpot(g, c.cell);
            if (sp.shown) {
                std::snprintf(b, sizeof b, "on screen: line %d, x %d-%d (block %d), plane %d", sp.line, sp.x0,
                              sp.x0 + 15, sp.block, sp.plane);
                ln.put(b, IM_COL32(230, 230, 230, 255));
            } else if (sp.skipped) {
                std::snprintf(b, sizeof b, "screen line %d: skipped word (line width)", sp.line);
                ln.put(b, dim);
            }
        }
        // Âges par type, puis la couche détail.
        ln.first = true;
        const int64_t fc = m.frameCycles();
        for (int k = 0; k < HeatMap::kKinds; ++k) {
            const uint32_t st = heat ? heat->stamp(HeatMap::Kind(k), c.region, off) : 0;
            std::snprintf(b, sizeof b, "%s %s", kKindLetter[k],
                          hv::ageText(st, now, fc, neost::pacing::cpuHzInt()).c_str());
            ln.put(b, st ? kindU32(k) : dim);
        }
        if (heat && heat->detail()) {
            std::string counts = "count";
            for (int k = 0; k < HeatMap::kKinds; ++k) {
                std::snprintf(b, sizeof b, " %s %u", kKindLetter[k], heat->count(HeatMap::Kind(k), c.region, off));
                counts += b;
            }
            ln.put(counts);
            for (HeatMap::Kind k : {HeatMap::Read, HeatMap::Write}) {
                if (!heat->stamp(k, c.region, off) || !heat->count(k, c.region, off)) continue;   // PC inconnu
                const uint32_t pc = heat->lastPc(k, c.region, off);
                std::snprintf(b, sizeof b, "%s by $%0*X", k == HeatMap::Read ? "read" : "written",
                              mem.addressDigits, pc);
                ln.put(std::string(b) + (symbolText(A, pc).empty() ? "" : " " + symbolText(A, pc)));
            }
            if (heat->stamp(HeatMap::Master, c.region, off))
                ln.put(std::string("master: ") + sourceName(heat->masterSource(c.region, off)));
        } else {
            ln.put("(counts and PCs: Cumulative mode)", dim);
        }
    }
    // Plage (Maj + glisser) : son étendue et ce qu'elle a vu, sur sa propre ligne.
    if (S.range.valid) {
        ln.first = true;
        const hv::RangeSummary& rs = S.rangeSum;
        std::snprintf(b, sizeof b, "Range $%0*X-$%0*X: %u cells, %u touched", mem.addressDigits,
                      hv::cellAddress(mem, S.range.region, S.range.lo), mem.addressDigits,
                      hv::cellAddress(mem, S.range.region, S.range.hi) + HeatMap::kCellMask, rs.cells, rs.anyTouched);
        ln.put(b, IM_COL32(110, 255, 200, 255));
        for (int k = 0; k < HeatMap::kKinds; ++k) {
            std::snprintf(b, sizeof b, "%s %u", kKindLetter[k], rs.touched[k]);
            ln.put(b, rs.touched[k] ? kindU32(k) : dim);
        }
    }
    if (S.gotoMsgFrames > 0) {
        --S.gotoMsgFrames;
        ln.first = true;
        ln.put(S.gotoMsg, IM_COL32(255, 120, 100, 255));
    }
    if (S.noteFrames > 0) {
        --S.noteFrames;
        ln.first = true;
        ln.put(S.note, S.noteError ? IM_COL32(255, 120, 100, 255) : IM_COL32(150, 230, 160, 255));
    }
}

// ---- Clavier ------------------------------------------------------------------------------
// Partage du clavier avec le ST. Convention des autres fenêtres du débogueur (vue
// mémoire, explorateur de bitmaps, débogueur) : elles ne retiennent une touche que
// pendant une saisie (ImGui WantCaptureKeyboard, consulté par InputCallbacks onKey),
// et un champ relâche le focus dès qu'il perd l'édition. La carte n'a pas de champ
// pour ses raccourcis : la règle est donc décidée PAR TOUCHE, dans onKey, au moment
// où la touche arrive (heatMapClaimsKey ci-dessous) :
//   · pointeur SUR LA CARTE (zone de dessin, axe compris) : C, flèches (avec ou sans
//     Alt), + / =, −, Home, Échap, Entrée sont à la carte ;
//   · Ctrl+G : à la carte si la fenêtre est survolée OU focalisée ;
//   · Échap pendant qu'un menu de la fenêtre est ouvert : ferme le menu, rien d'autre ;
//   · toute autre touche, ou pointeur ailleurs : au ST, comme si la fenêtre n'existait
//     pas — sans clic pour « rendre » le clavier ;
//   · saisie dans un champ (Go to, export) : au champ (WantCaptureKeyboard) ;
//   · souris capturée par le ST : tout au ST.
// Une touche prise par la carte ne part pas au ST (onKey s'arrête) et la fenêtre ne
// réagit QU'AUX touches prises (la file App::heatKeyQueue, pas ImGui::IsKeyPressed) :
// jamais de double effet. L'état « survolé » est celui de la dernière trame dessinée.
}  // namespace

bool heatMapClaimsKey(App& A, int glfwKey, int scancode, int action, int mods) {
    const App::HeatKeyOwner& h = A.heatKeys;
    if (!A.showHeat || (action != GLFW_PRESS && action != GLFW_REPEAT)) return false;
    const bool ctrl = (mods & GLFW_MOD_CONTROL) != 0, alt = (mods & GLFW_MOD_ALT) != 0;
    const bool super = (mods & GLFW_MOD_SUPER) != 0;
    // Touche imprimable : le caractère de la disposition hôte décide (hv::mapKeyForChar),
    // ramené à une touche canonique (= − C G) ; toute autre touche imprimable n'est pas
    // un raccourci. Sans nom (hôte muet), la position QWERTY sert de repli.
    int key = glfwKey;
    if (glfwKey >= GLFW_KEY_SPACE && glfwKey < GLFW_KEY_ESCAPE) {
        if (const char* name = neost::stkeys::hostKeyName(glfwKey, scancode); name && name[0]) {
            switch (hv::mapKeyForChar(neost::stkeys::utf8First(name))) {
                case hv::MapKey::ZoomIn:  key = GLFW_KEY_EQUAL; break;
                case hv::MapKey::ZoomOut: key = GLFW_KEY_MINUS; break;
                case hv::MapKey::Clear:   key = GLFW_KEY_C; break;
                case hv::MapKey::GoTo:    key = GLFW_KEY_G; break;
                case hv::MapKey::None:    key = GLFW_KEY_UNKNOWN; break;
            }
        }
    }
    bool claim = false, repeatable = false;
    if (key == GLFW_KEY_G && ctrl && !alt && !super) {
        claim = h.mapHovered || h.windowHovered || h.windowFocused;
    } else if (key == GLFW_KEY_ESCAPE && h.popupOpen) {
        claim = !ctrl && !alt && !super;
        // Ferme le menu (heatCloseMenus), rien d'autre : marqué mods = -1.
        if (claim && action == GLFW_PRESS) A.heatKeyQueue.emplace_back(GLFW_KEY_ESCAPE, -1);
        if (claim) return true;
    } else if (h.mapHovered && !ctrl && !super) {
        switch (key) {
            case GLFW_KEY_LEFT: case GLFW_KEY_RIGHT:
                claim = repeatable = true;
                break;
            case GLFW_KEY_UP: case GLFW_KEY_DOWN:
            case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD: case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT:
                claim = repeatable = !alt;
                break;
            case GLFW_KEY_C: case GLFW_KEY_HOME: case GLFW_KEY_ESCAPE: case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER:
                claim = !alt;                  // Alt+Entrée reste le plein écran
                break;
            default:
                break;
        }
    }
    // Une répétition appartient à qui a pris l'appui : une flèche tenue pour le ST ne
    // fait pas défiler la carte quand le pointeur y entre ; tenue pour la carte, elle
    // reste à la carte (avalée hors de la carte, jamais transmise au ST — dont le TOS
    // répète lui-même ses touches).
    const bool tracked = glfwKey >= 0 && glfwKey < int(sizeof A.heatKeyPressOwned);
    if (action == GLFW_PRESS) {
        if (tracked) A.heatKeyPressOwned[glfwKey] = claim ? 1 : 0;
    } else if (!tracked || !A.heatKeyPressOwned[glfwKey]) {
        return false;                          // répétition d'un appui parti au ST
    } else if (!claim) {
        return true;                           // appui pris, pointeur sorti : avalée
    }
    if (claim && (action == GLFW_PRESS || repeatable)) A.heatKeyQueue.emplace_back(key, mods);
    return claim;
}

namespace {
void keyboard(App& A, HeatWindow& S, const HeatMap* heat) {
    std::vector<std::pair<int, int>> keys;
    keys.swap(A.heatKeyQueue);
    for (const auto& [key, mods] : keys) {
        const bool alt = (mods & GLFW_MOD_ALT) != 0;
        switch (key) {
            case GLFW_KEY_G: S.focusGoto = true; break;
            case GLFW_KEY_C: clearMap(S); break;
            case GLFW_KEY_HOME: S.atFit = true; S.haveView = false; break;
            case GLFW_KEY_ESCAPE:
                if (mods == -1) { S.closeMenusUntil = ImGui::GetFrameCount() + 1; break; }   // menu ouvert
                // Échap : la plage d'abord, puis la sélection.
                if (S.range.valid) S.range = hv::CellRange{};
                else S.sel = hv::CellRef{};
                break;
            case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER:
                if (S.sel.valid()) heatOpenCell(A, S, heat, S.sel, 0);
                break;
            case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD: case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT: {
                if (!S.haveView) break;
                const double factor = (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) ? 1.5 : 1.0 / 1.5;
                // Autour de la sélection si elle est à l'écran, sinon du centre.
                double px = S.viewW * 0.5, py = S.viewH * 0.5, cx = 0, cy = 0;
                if (S.sel.valid() && hv::cellOrigin(S.layout, S.sel.region, S.sel.cell, cx, cy)) {
                    const double sx = S.t.toScreenX(cx + 0.5), sy = S.t.toScreenY(cy + 0.5);
                    if (sx >= 0 && sx < S.viewW && sy >= 0 && sy < S.viewH) { px = sx; py = sy; }
                }
                hv::zoomAt(S.t, S.layout, S.viewW, S.viewH, px, py, factor);
                S.atFit = S.t.zoom <= hv::fitZoom(S.layout, S.viewW, S.viewH) * (1.0 + 1e-9);
                break;
            }
            case GLFW_KEY_LEFT: case GLFW_KEY_RIGHT: case GLFW_KEY_UP: case GLFW_KEY_DOWN: {
                if (alt) {                     // Alt + flèches : l'historique des sauts
                    if (key == GLFW_KEY_LEFT) navigate(S, -1);
                    if (key == GLFW_KEY_RIGHT) navigate(S, +1);
                    break;
                }
                if (!S.sel.valid() || !S.haveView) break;
                const int dx = key == GLFW_KEY_LEFT ? -1 : key == GLFW_KEY_RIGHT ? 1 : 0;
                const int dy = key == GLFW_KEY_UP ? -1 : key == GLFW_KEY_DOWN ? 1 : 0;
                S.sel = hv::stepCell(S.layout, S.sel, dx, dy);
                double cx = 0, cy = 0;
                if (hv::cellOrigin(S.layout, S.sel.region, S.sel.cell, cx, cy)) {
                    const double sx = S.t.toScreenX(cx + 0.5), sy = S.t.toScreenY(cy + 0.5);
                    if (sx < 0 || sx >= S.viewW || sy < 0 || sy >= S.viewH) {
                        hv::centreOn(S.t, S.layout, S.viewW, S.viewH, cx + 0.5, cy + 0.5, S.t.zoom);
                        S.atFit = false;
                    }
                }
                break;
            }
            default:
                break;
        }
    }
}

// ---- Inspecteur (panneau latéral, lot 4) --------------------------------------------------
// La cellule sélectionnée type par type (âge, compte, instruction du dernier lecteur
// et du dernier écrivain, source du dernier maître), la plage, et les cellules les
// plus sollicitées depuis Clear. Tant qu'il est ouvert, la couche détail compte.
// 32 pages par trame : ≈ 0,26 M cellules × 4 types. Banc (NEOST_HEATVIEW_BENCH, Apple
// M1, 2026-11-29) : ≈ 0,2 ms par pas en répartition aléatoire, ≈ 3 ms au pire (comptes
// croissants avec l'adresse : chaque cellule entre dans le tas) ; 14 Mo en 112 pas.
constexpr std::size_t kHotPagesPerFrame = 32;
constexpr int kHotPause = 15;                    // trames entre deux parcours complets

void kindSwatch(int k) {
    const float side = ImGui::GetTextLineHeight();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + side, p.y + side), kindU32(k), 2.0f);
    const ImVec2 ts = ImGui::CalcTextSize(kKindLetter[k]);
    const hv::Rgb c = hv::kindColor(k);
    const bool dark = hv::darkInkOn(0xFF000000u | (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | c.b);
    ImGui::GetWindowDrawList()->AddText(ImVec2(p.x + (side - ts.x) * 0.5f, p.y), dark ? IM_COL32(0, 0, 0, 255)
                                        : IM_COL32(255, 255, 255, 255), kKindLetter[k]);
    ImGui::Dummy(ImVec2(side, side));
}

// L'instruction à `pc`, lue par le désassembleur (peek, sans effet de bord).
std::string instructionAt(Machine& m, uint32_t pc) {
    char dis[256];
    if (m.cpu.disassemble(dis, pc) <= 0) return "?";
    return dis;
}

void inspector(App& A, HeatWindow& S, Machine& m, const HeatMap* heat, uint32_t now) {
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    const ImU32 dim = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    char b[200];
    ImGui::TextUnformatted("Inspector");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX() - ImGui::GetFrameHeight());
    if (ImGui::SmallButton(ICON_FA_TIMES "##closeinsp")) S.opt.inspector = false;
    if (ImGui::IsItemHovered()) heatTip("Close the inspector (counting stops in Recent mode).");
    ImGui::Separator();

    // ---- La cellule sélectionnée -----------------------------------------------------
    const hv::CellRef c = S.sel;
    if (!c.valid()) {
        ImGui::TextDisabled("Click a cell to inspect it.");
    } else {
        const uint32_t off = c.cell << HeatMap::kCellShift;
        const uint32_t addr = hv::cellAddress(mem, c.region, c.cell);
        std::snprintf(b, sizeof b, "$%0*X", mem.addressDigits, addr);
        ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.55f, 1.0f), "%s", b);
        const std::string sym = symbolText(A, addr);
        if (!sym.empty()) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.88f, 1.0f), "%s", sym.c_str()); }
        std::string path = heatRegionName(c.region, S.map);
        if (const hv::NamedRange* n = hv::rangeAt(S.ranges, c.region, off)) path += std::string(" > ") + n->name;
        if (c.region == Region::StRam)
            if (const hv::SystemVariable* sv = hv::systemVariableAt(off)) path += std::string(" > ") + sv->name;
        ImGui::PushStyleColor(ImGuiCol_Text, dim);
        ImGui::TextWrapped("%s", path.c_str());
        ImGui::PopStyleColor();
        const hv::RegionSpan& rs = mem[c.region];
        if (rs.data && off + 1 < rs.dataBytes) ImGui::Text("value $%04X", unsigned((rs.data[off] << 8) | rs.data[off + 1]));
        else if (hv::registerRegion(c.region)) ImGui::TextDisabled("register: not read (side effects)");
        if (ImGui::SmallButton("Memory view")) heatOpenCell(A, S, heat, c, 1);
        ImGui::SameLine();
        ImGui::BeginDisabled(hv::registerRegion(c.region));
        if (ImGui::SmallButton("Disassembly")) heatOpenCell(A, S, heat, c, 2);
        ImGui::EndDisabled();

        const bool counts = heat && heat->detail();
        const int64_t fc = m.frameCycles();
        if (ImGui::BeginTable("##inspkinds", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("last access", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("count", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableHeadersRow();
            for (int k = 0; k < HeatMap::kKinds; ++k) {
                const uint32_t st = heat ? heat->stamp(HeatMap::Kind(k), c.region, off) : 0;
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                kindSwatch(k);
                if (ImGui::IsItemHovered()) heatTip("%s", kKindTip[k]);
                ImGui::TableSetColumnIndex(1);
                const std::string age = hv::ageText(st, now, fc, neost::pacing::cpuHzInt());
                if (st) ImGui::TextUnformatted(age.c_str()); else ImGui::TextDisabled("%s", age.c_str());
                ImGui::TableSetColumnIndex(2);
                if (counts) ImGui::Text("%u", heat->count(HeatMap::Kind(k), c.region, off));
                else ImGui::TextDisabled("-");
            }
            ImGui::EndTable();
        }
        // Le dernier lecteur et le dernier écrivain CPU : l'instruction, et un saut vers
        // elle dans le désassembleur.
        if (counts) {
            for (HeatMap::Kind k : {HeatMap::Read, HeatMap::Write}) {
                if (!heat->stamp(k, c.region, off)) continue;
                const uint32_t pc = heat->lastPc(k, c.region, off);
                if (!heat->count(k, c.region, off)) {
                    // Dernier accès antérieur aux comptes (inspecteur ouvert après) : la
                    // couche détail n'a pas vu l'instruction.
                    ImGui::TextDisabled("last %s: before counting began", k == HeatMap::Read ? "read" : "write");
                    continue;
                }
                ImGui::PushID(int(k));
                std::snprintf(b, sizeof b, "last %s by $%0*X", k == HeatMap::Read ? "read" : "write",
                              mem.addressDigits, pc);
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kindU32(k)), "%s", b);
                ImGui::SameLine();
                if (ImGui::SmallButton("code")) requestDisassembly(A, pc);
                if (ImGui::IsItemHovered()) heatTip("Show this instruction in the disassembly.");
                const std::string sp = symbolText(A, pc);
                ImGui::PushStyleColor(ImGuiCol_Text, dim);
                ImGui::TextWrapped("  %s%s%s", instructionAt(m, pc).c_str(), sp.empty() ? "" : "  ", sp.c_str());
                ImGui::PopStyleColor();
                ImGui::PopID();
            }
            if (heat->stamp(HeatMap::Master, c.region, off))
                ImGui::Text("last bus master: %s", sourceName(heat->masterSource(c.region, off)));
        } else {
            ImGui::TextDisabled("Counts start with the next access.");
        }
    }

    // ---- La plage (Maj + glisser) ------------------------------------------------------
    if (S.range.valid) {
        ImGui::Separator();
        const hv::RangeSummary& rs = S.rangeSum;
        const uint32_t lo = hv::cellAddress(mem, S.range.region, S.range.lo);
        const uint32_t hi = hv::cellAddress(mem, S.range.region, S.range.hi) + HeatMap::kCellMask;
        ImGui::TextColored(ImVec4(0.43f, 1.0f, 0.78f, 1.0f), "Range $%0*X-$%0*X", mem.addressDigits, lo,
                           mem.addressDigits, hi);
        ImGui::Text("%u cells (%u bytes), %u touched", rs.cells, rs.cells << HeatMap::kCellShift, rs.anyTouched);
        for (int k = 0; k < HeatMap::kKinds; ++k) {
            const double pct = rs.cells ? 100.0 * double(rs.touched[k]) / double(rs.cells) : 0.0;
            if (heat && heat->detail())
                std::snprintf(b, sizeof b, "%s %u cells (%.1f%%), %llu accesses", kKindLetter[k], rs.touched[k], pct,
                              static_cast<unsigned long long>(rs.counts[k]));
            else
                std::snprintf(b, sizeof b, "%s %u cells (%.1f%%)", kKindLetter[k], rs.touched[k], pct);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(rs.touched[k] ? kindU32(k) : dim), "%s", b);
        }
        // Surveillance : lecture, écriture ou les deux (watchpoint de plage du
        // débogueur, quelle que soit la taille), le type posé en surbrillance.
        const uint8_t watched = heatWatchKind(A, m, mem, S.range);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Watch");
        static const struct { const char* label; uint8_t kind; const char* tip; } kWatch[] = {
            {"R##inspwatch", Cpu68k::WatchRead, "Break after a CPU read of any byte of the range."},
            {"W##inspwatch", Cpu68k::WatchWrite, "Break after a CPU write to any byte of the range."},
            {"RW##inspwatch", Cpu68k::WatchReadWrite, "Break after a CPU read or write of the range."},
            {"Off##inspwatch", 0, "Remove the range watchpoint."}};
        for (const auto& w : kWatch) {
            ImGui::SameLine(0, 3);
            ImGui::BeginDisabled(w.kind == 0 && !watched);
            const bool on = w.kind && watched == w.kind;
            if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            if (ImGui::SmallButton(w.label)) heatSetWatch(A, m, mem, S.range, w.kind);
            if (on) ImGui::PopStyleColor();
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                heatTip("%s\nShown in the Debugger's watchpoint list.", w.tip);
        }
        if (ImGui::SmallButton("Clear range")) S.range = hv::CellRange{};
    }

    // ---- Les plus sollicitées ---------------------------------------------------------------
    ImGui::Separator();
    ImGui::TextUnformatted("Most accessed");
    ImGui::SameLine();
    ImGui::TextDisabled("(counts since Clear)");
    if (ImGui::IsItemHovered())
        heatTip("Counts exist while the inspector is open or in Cumulative mode;\n"
                          "a cell counts from its first access after counting started.\n"
                          "The list is rebuilt a few pages per frame.");
    if (!heat || !heat->detail()) {
        ImGui::TextDisabled("No counts yet.");
        return;
    }
    if (!S.hot.ready()) {
        ImGui::TextDisabled("Scanning...");
        return;
    }
    if (ImGui::BeginTabBar("##hottabs")) {
        static const char* const kTabName[HeatMap::kKinds] = {"Read", "Write", "Exec", "Master"};
        for (int k = 0; k < HeatMap::kKinds; ++k) {
            std::snprintf(b, sizeof b, "%s##hot%d", kTabName[k], k);
            const bool open = ImGui::BeginTabItem(b);
            // Liseré de la couleur du type sous l'onglet : la légende sans gêner la lecture.
            const ImVec2 t0 = ImGui::GetItemRectMin(), t1 = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(t0.x + 3, t1.y - 3), ImVec2(t1.x - 3, t1.y - 1), kindU32(k));
            if (ImGui::IsItemHovered()) heatTip("%s", kKindTip[k]);
            if (!open) continue;
            S.hotTab = k;
            const auto& list = S.hot.top(k);
            if (list.empty()) ImGui::TextDisabled("Nothing counted.");
            for (std::size_t i = 0; i < list.size(); ++i) {
                const hv::HotCell& h = list[i];
                const uint32_t addr = hv::cellAddress(mem, h.region, h.cell);
                const std::string sym = symbolText(A, addr);
                std::snprintf(b, sizeof b, "$%0*X %10u %s##hot%d_%zu", mem.addressDigits, addr, h.count, sym.c_str(), k, i);
                hv::CellRef cr;
                cr.region = h.region;
                cr.cell = h.cell;
                cr = hv::relocateCell(S.layout, cr);
                const bool selected = S.sel.valid() && S.sel.region == h.region && S.sel.cell == h.cell;
                if (ImGui::Selectable(b, selected) && cr.valid())
                    heatJump(S, cr, S.t.zoom);
                if (ImGui::IsItemHovered()) {
                    std::string tip = heatRegionName(h.region, S.map);
                    if (const hv::NamedRange* n = hv::rangeAt(S.ranges, h.region, h.cell << HeatMap::kCellShift))
                        tip += std::string(" > ") + n->name;
                    heatTip("%s\nClick: centre the map here and select the cell.%s", tip.c_str(),
                                      cr.valid() ? "" : "\n(column hidden)");
                }
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

}  // namespace

// ---- Script de harnais (--heat-at N CMD) : les commandes d'état ; les gestes
// (souris, clavier) et la file sont dans HeatMapHarness.cpp. -----------------------------------
void heatRunCommand(App& A, HeatWindow& S, const std::string& cmd) {
    std::string word = cmd.substr(0, cmd.find(' '));
    const std::string arg = cmd.size() > word.size() ? cmd.substr(word.size() + 1) : std::string();
    std::fprintf(stderr, "[heatmap] script: %s\n", cmd.c_str());
    // Argument invalide : échec explicite (même ligne que les gestes, que
    // run_heatmap_gestures.py relève), jamais une commande ignorée en silence.
    auto fail = [&](const char* why) {
        std::fprintf(stderr, "[heatmap] script FAILED: %s: %s\n", why, cmd.c_str());
    };
    auto number = [](const std::string& t, double& out) {
        char* end = nullptr;
        out = std::strtod(t.c_str(), &end);
        return !t.empty() && end && *end == '\0' && std::isfinite(out);
    };
    static const char* const kBare[] = {"open", "close", "collapse", "expand", "fit", "freeze", "unfreeze", "clear",
                                        "jump", "memview", "disasm", "back", "forward", "hot", "stats"};
    for (const char* b : kBare)
        if (word == b && !arg.empty()) return fail("takes no argument");
    if (word == "open") A.showHeat = true;
    else if (word == "close") A.showHeat = false;
    else if (word == "collapse") S.pend.collapse = 1;
    else if (word == "expand") S.pend.collapse = 0;
    else if (word == "float") {
        float x = 0, y = 0, w = 0, h = 0;
        char extra = 0;
        if (std::sscanf(arg.c_str(), "%f %f %f %f %c", &x, &y, &w, &h, &extra) != 4 || !std::isfinite(x) ||
            !std::isfinite(y) || !(w > 0) || !(h > 0) || !std::isfinite(w) || !std::isfinite(h))
            return fail("float expects X Y W H (W, H > 0)");
        S.pend.floatWin = true;
        S.pend.fx = x; S.pend.fy = y; S.pend.fw = w; S.pend.fh = h;
    }
    else if (word == "fit") S.pend.fit = true;
    else if (word == "zoom") {
        double z = 0;
        if (!number(arg, z) || !(z > 0)) return fail("zoom expects a positive number");
        S.pend.zoom = z;
    }
    else if (word == "select") {
        uint32_t a = 0;
        if (!hv::parseHexAddress(arg, a)) return fail("select expects a hex address");
        S.pend.haveSelect = true; S.pend.selectAddr = a;
    }
    else if (word == "goto") {
        if (arg.empty()) return fail("goto expects an address or a symbol");
        S.pend.haveGoto = true; S.pend.gotoText = arg;
    }
    else if (word == "mode") {
        if (arg != "recent" && arg != "cumulative") return fail("mode expects recent or cumulative");
        A.heatOpts = hv::optionsText(hv::parseOptions(S.optText + " mode=" + arg));
    }
    else if (word == "opts") {
        if (!hv::optionsWordsValid(arg)) return fail("opts expects KEY=VALUE words of known options");
        A.heatOpts = hv::optionsText(hv::parseOptions(S.optText + " " + arg));
    }
    else if (word == "freeze") S.pend.freeze = true;
    else if (word == "unfreeze") unfreeze(S);
    else if (word == "clear") S.pend.clear = true;
    else if (word == "range") {
        uint32_t a = 0, b = 0;
        const std::string a1 = arg.substr(0, arg.find(' '));
        const std::string a2 = arg.size() > a1.size() ? arg.substr(a1.size() + 1) : a1;
        if (!hv::parseHexAddress(a1, a) || !hv::parseHexAddress(a2, b)) return fail("range expects LO [HI] in hex");
        S.pend.haveRange = true;
        S.pend.rangeA = a;
        S.pend.rangeB = b;
    }
    else if (word == "jump") S.pend.open = 0;
    else if (word == "memview") S.pend.open = 1;
    else if (word == "disasm") S.pend.open = 2;
    else if (word == "back") S.pend.nav = -1;
    else if (word == "forward") S.pend.nav = 1;
    else if (word == "export") {
        if (arg.empty()) return fail("export expects a file name");
        S.pend.haveExport = true; S.pend.exportPath = arg;
    }
    else if (word == "watchrange") {  // watchrange [r|w|rw|off] (défaut rw)
        if (!arg.empty() && arg != "r" && arg != "w" && arg != "rw" && arg != "off")
            return fail("watchrange expects r, w, rw or off");
        S.pend.watchRange = arg == "r" ? Cpu68k::WatchRead : arg == "w" ? Cpu68k::WatchWrite
                          : arg == "off" ? 0 : Cpu68k::WatchReadWrite;
    }
    else if (word == "hidpi") {
        if (arg != "0" && arg != "1" && arg != "auto") return fail("hidpi expects 0, 1 or auto");
        S.hidpi = arg == "0" ? 0 : arg == "1" ? 1 : -1;
    }
    else if (word == "hot") {
        // Les trois premières de chaque type, telles que l'inspecteur les publie.
        for (int k = 0; k < HeatMap::kKinds; ++k) {
            std::fprintf(stderr, "[heatmap] hot %s (%llu pass(es)):", kKindLetter[k],
                         static_cast<unsigned long long>(S.hot.passes()));
            const auto& l = S.hot.top(k);
            for (std::size_t i = 0; i < l.size() && i < 3; ++i)
                std::fprintf(stderr, " $%06X=%u", hv::cellAddress(S.map, l[i].region, l[i].cell), l[i].count);
            std::fprintf(stderr, "\n");
        }
    }
    else if (word == "stats")
    {
        std::size_t texels = 0;
        for (const HeatColumnCache& c : S.cols) texels += std::size_t(std::max(0, c.img.w)) * std::size_t(std::max(0, c.img.h));
        std::fprintf(stderr, "[heatmap] compose %.3f ms average, %.3f ms last frame, %llu rows, %zu texels at x%.1f; "
                     "%zu pages recorded%s\n",
                     S.composeMs, S.composeMsLast, static_cast<unsigned long long>(S.rowsLast), texels, S.fbScale,
                     S.session.map() ? S.session.map()->allocatedPages() : std::size_t(0),
                     S.session.attached() ? ", attached" : ", detached");
    }
}


namespace {
std::string g_tipText;
int g_tipFrame = -1;
}

void heatTip(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_tipText = buf;
    g_tipFrame = ImGui::GetFrameCount();
    ImGui::SetTooltip("%s", buf);
}

void heatCloseMenus(HeatWindow& S) {
    if (S.closeMenusUntil >= ImGui::GetFrameCount()) ImGui::CloseCurrentPopup();
}

const std::string& heatLastTip(int& frame) {
    frame = g_tipFrame;
    return g_tipText;
}

void heatNote(HeatWindow& S, const std::string& text, bool error) {
    S.note = text;
    S.noteFrames = 360;
    S.noteError = error;
    std::fprintf(stderr, "[heatmap] %s\n", text.c_str());
}

void heatOpenCell(App& A, HeatWindow& S, const HeatMap* heat, hv::CellRef c, int how) {
    if (!c.valid()) return;
    const hv::MemoryMap& mem = S.frozen ? S.frozenMem : S.map;
    const uint32_t addr = hv::cellAddress(mem, c.region, c.cell);
    S.sel = c;
    // Selon son type : une cellule exécutée est du code. Une cellule d'E/S n'en
    // contient jamais (la vue mémoire la montre sans la lire).
    if (how == 0)
        how = (!hv::registerRegion(c.region) && heat && heat->stamp(HeatMap::Exec, c.region, c.cell << HeatMap::kCellShift))
                  ? 2 : 1;
    if (how == 2 && hv::registerRegion(c.region)) how = 1;
    if (how == 2) requestDisassembly(A, addr);
    else requestMemoryView(A, addr);
}

namespace {
neost::breaklist::Kind heatListKind(uint8_t k) {
    namespace bl = neost::breaklist;
    return k == Cpu68k::WatchRead ? bl::Kind::Read : k == Cpu68k::WatchWrite ? bl::Kind::Write : bl::Kind::ReadWrite;
}
}  // namespace

bool heatSetWatch(App& A, Machine& m, const hv::MemoryMap& mem, const hv::CellRange& r, uint8_t kind) {
    // Par la liste unique du débogueur (désactivation, compteur, condition, raison de
    // l'arrêt) : une plage n'y a qu'un type, poser un autre type le remplace.
    A.breaks.reconcile(m.cpu);
    const std::vector<hv::WatchSpan> spans = hv::watchSpans(mem, r);
    bool ok = !spans.empty();
    for (const hv::WatchSpan& s : spans) {
        if (kind) {
            ok = A.breaks.add(m.cpu, heatListKind(kind), s.lo, s.hi) && ok;   // plage d'un seul tenant
        } else {
            uint32_t lo = s.lo, hi = s.hi;
            if (m.cpu.normalizeWatchRange(lo, hi)) A.breaks.remove(m.cpu, A.breaks.find(neost::breaklist::Kind::Read, lo, hi));
        }
    }
    return ok;
}

uint8_t heatWatchKind(App& A, Machine& m, const hv::MemoryMap& mem, const hv::CellRange& r) {
    namespace bl = neost::breaklist;
    A.breaks.reconcile(m.cpu);
    const std::vector<hv::WatchSpan> spans = hv::watchSpans(mem, r);
    uint8_t kind = 0;
    for (std::size_t i = 0; i < spans.size(); ++i) {
        uint32_t lo = spans[i].lo, hi = spans[i].hi;
        if (!m.cpu.normalizeWatchRange(lo, hi)) return 0;
        const int at = A.breaks.find(bl::Kind::Read, lo, hi);
        if (at < 0 || !A.breaks.entries()[std::size_t(at)].enabled) return 0;
        const bl::Kind lk = A.breaks.entries()[std::size_t(at)].kind;
        const uint8_t k = lk == bl::Kind::Read ? Cpu68k::WatchRead : lk == bl::Kind::Write ? Cpu68k::WatchWrite
                                                                                           : Cpu68k::WatchReadWrite;
        if (i && k != kind) return 0;
        kind = k;
    }
    return kind;
}

void HeatWindowDeleter::operator()(HeatWindow* w) const {
    delete w;   // ~Session : détache la machine (encore vivante, cf. App::heatWin)
}

void drawHeatMapWindow(App& A, Machine& m) {
    if (!A.showHeat) return;
    HeatWindow& S = state(A);
    syncOptionsFromApp(A, S);
    ImGui::SetNextWindowSize(ImVec2(820, 600), ImGuiCond_FirstUseEver);
    if (S.pend.floatWin) {
        ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(S.pend.fx, S.pend.fy), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(S.pend.fw, S.pend.fh), ImGuiCond_Always);
        S.pend.floatWin = false;
    }
    if (S.pend.collapse >= 0) {
        ImGui::SetNextWindowCollapsed(S.pend.collapse == 1, ImGuiCond_Always);
        S.pend.collapse = -1;
    }
    if (S.pend.dockTo) {
        ImGui::SetNextWindowDockID(S.pend.dockTo, ImGuiCond_Always);
        S.pend.dockTo = 0;
    }
    if (S.pend.resize) {
        ImGui::SetNextWindowSize(ImVec2(S.pend.rw, S.pend.rh), ImGuiCond_Always);
        S.pend.resize = false;
    }
    // Fond opaque : flottante par-dessus les autres fenêtres, un fond translucide
    // laisserait leur texte traverser l'inspecteur et la ligne d'état.
    ImGui::SetNextWindowBgAlpha(1.0f);
    const bool open = ImGui::Begin(ICON_FA_FIRE " Memory Heatmap", &A.showHeat,
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    // Repliée, onglet caché, ou fermée à l'instant par sa croix : pas dessinée cette
    // trame — heatMapWindowSync détachera (ou libérera).
    if (!open || !A.showHeat) { ImGui::End(); return; }
    S.drawnFrame = ImGui::GetFrameCount();
    S.popupOpen = false;
    S.dock.docked = ImGui::IsWindowDocked();
    S.dock.node = ImGui::GetWindowDockID();
    S.dock.x = ImGui::GetWindowPos().x;
    S.dock.y = ImGui::GetWindowPos().y;
    S.dock.w = ImGui::GetWindowSize().x;
    S.dock.h = ImGui::GetWindowSize().y;

    // ---- L'enregistreur : attaché tant que la fenêtre est dessinée ----------------------
    // Couche détail (comptes, PC) : mode Cumulative, ou inspecteur ouvert.
    const unsigned attaches = S.session.attaches();
    S.session.frame(m, hv::Presence::Shown, S.opt.cumulative || S.opt.inspector);
    if (S.session.attaches() != attaches && neost::log::verbose())
        std::fprintf(stderr, "[heatmap] recorder attached\n");
    HeatMap* live = S.session.map();
    const uint32_t liveNow = live->syncClock();   // recul d'horloge (état, rewind) → effacée

    // ---- Mémoire décrite et disposition ------------------------------------------------
    S.map = hv::describeBus(m.bus);
    uint64_t rsig = mix(0, uint64_t(m.machineType()));
    // La base de la cartouche n'en fait pas partie : le bit « gamecart » du STE la
    // déplace sans rien changer à ce que la carte a enregistré (mêmes décalages).
    for (int r = 0; r < HeatMap::kRegions; ++r)
        rsig = mix(mix(rsig, S.map.region[r].bytes), Region(r) == Region::Cart ? 0u : S.map.region[r].base);
    if (rsig != S.regionsSig) {
        // Autre machine, autre RAM ou autre TOS : ce que la carte montrait n'a plus
        // de sens à ces adresses.
        if (S.regionsSig) live->clear();
        unfreeze(S);
        S.regionsSig = rsig;
        S.ranges = hv::namedRanges(m.bus);
        S.sel = S.hover = S.ctx = hv::CellRef{};
        S.range = hv::CellRange{};
        S.nav.clear();
        S.atFit = true;
    }
    uint64_t lsig = mix(rsig, uint64_t(S.opt.rowCells));
    lsig = mix(lsig, uint64_t(S.opt.bottomUp) | uint64_t(S.opt.showTtRam) << 1 | uint64_t(S.opt.showRom) << 2
                     | uint64_t(S.opt.showCartIo) << 3 | uint64_t(S.opt.stRamBanks) << 4
                     | uint64_t(S.opt.fill) << 20);   // fill choisit aussi le rangement des tuiles
    // La grille de tuiles suit la forme de la vue (trame précédente) : rangée à nouveau
    // quand cette forme change, mais seulement au cadrage complet — une vue zoomée
    // garde sa disposition jusqu'au prochain cadrage.
    const double lineH = double(ImGui::GetTextLineHeight());
    const double aspect = S.viewW > 0 && S.viewH > 0 ? S.viewW / S.viewH : hv::kDefaultAspect;
    const bool reshape = S.atFit && S.layoutSig == lsig
                      && (std::fabs(aspect / std::max(1e-9, S.layoutAspect) - 1.0) > 0.01
                          || std::fabs(S.viewH - S.layoutViewH) > 2.0 || lineH != S.layoutLineH);
    hv::Layout shaped;
    if (lsig != S.layoutSig || reshape) {
        // En-tête de chaque étagère : une ligne de texte et sa marge au cadrage.
        auto build = [&](int shelves) {
            const double frac = S.viewH > 0 ? (lineH + 8.0) * double(std::max(1, shelves)) / S.viewH : 0.0;
            return hv::makeLayout(S.map, S.opt, aspect, frac);
        };
        shaped = build(1);
        for (int pass = 0; pass < 3; ++pass) {
            const hv::Layout next = build(shaped.shelves);
            const bool same = next.shelves == shaped.shelves;
            shaped = next;
            if (same) break;
        }
        S.layoutAspect = aspect;
        S.layoutViewH = S.viewH;
        S.layoutLineH = lineH;
    }
    if (reshape && !sameLayout(shaped, S.layout)) {
        S.layout = shaped;
        ++S.layoutGen;
        S.hover = S.ctx = hv::CellRef{};
        if (S.sel.valid()) S.sel = hv::relocateCell(S.layout, S.sel);
    }
    if (lsig != S.layoutSig) {
        const bool rowChange = S.layoutSig && S.layout.rowCells != hv::normalizeRowCells(S.opt.rowCells);
        S.layout = shaped;
        ++S.layoutGen;
        S.layoutSig = lsig;
        S.atFit = true;
        // La sélection change de colonne quand des colonnes apparaissent ou disparaissent.
        if (S.sel.valid()) {
            const uint32_t a = hv::cellAddress(S.map, S.sel.region, S.sel.cell);
            S.sel = hv::locateAddress(S.layout, S.map, a);
        }
        (void)rowChange;
        S.hover = S.ctx = hv::CellRef{};
        if (S.range.valid) {
            hv::CellRef probe;
            probe.column = 0;
            probe.region = S.range.region;
            probe.cell = S.range.lo;
            if (!hv::relocateCell(S.layout, probe).valid()) S.range = hv::CellRange{};   // colonne masquée
        }
    }
    S.levels.configure(S.opt.fadeFrames, m.frameCycles(), S.opt.trail);
    // Copie figée : ses octets restent ceux du gel, ses adresses suivent la fenêtre
    // décodée maintenant (cartouche relogée).
    if (S.frozen)
        for (int r = 0; r < HeatMap::kRegions; ++r) {
            hv::RegionSpan& f = S.frozenMem.region[r];
            const hv::RegionSpan& l = S.map.region[r];
            f.base = l.base; f.half = l.half; f.base2 = l.base2; f.window = l.window;
        }

    // Commandes de harnais qui n'ont pas besoin de la vue.
    if (S.pend.clear) { S.pend.clear = false; clearMap(S); }

    toolbar(A, S, m);
    const HeatMap* shown = S.frozen ? S.frozenMap.get() : live;
    keyboard(A, S, shown);
    if (S.pend.freeze && S.haveView) { S.pend.freeze = false; freezeNow(S, *live); }
    shown = S.frozen ? S.frozenMap.get() : live;
    const uint32_t now = S.frozen ? S.frozenMap->lastStamp() : liveNow;

    // ---- Inspecteur : les plus sollicitées, quelques pages par trame -----------------------
    if (S.opt.inspector && shown) {
        if (S.hotSrc != shown || S.hotFrozen != S.frozen || S.hotEpoch != shown->countEpoch()) {
            if (S.hotSrc != shown || S.hotFrozen != S.frozen) S.hot = hv::HotList();
            S.hotSrc = shown;
            S.hotFrozen = S.frozen;
            S.hotEpoch = shown->countEpoch();
            S.hotWait = 0;
        }
        if (S.hotWait > 0) --S.hotWait;
        else if (!(S.frozen && S.hot.ready()) && S.hot.step(*shown, kHotPagesPerFrame)) S.hotWait = kHotPause;
    }
    // Résumé de la plage : à son changement, puis deux fois par seconde.
    if (S.range.valid && shown) {
        const bool moved = !S.rangeSumOf.valid || S.rangeSumOf.region != S.range.region || S.rangeSumOf.lo != S.range.lo
                        || S.rangeSumOf.hi != S.range.hi;
        if (moved || ++S.rangeSumAge >= 30) {
            S.rangeSum = hv::summarizeRange(*shown, S.range);
            S.rangeSumOf = S.range;
            S.rangeSumAge = 0;
        }
    }

    // ---- Carte et ligne d'état à gauche, inspecteur à droite ----------------------------
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const float inspW = S.opt.inspector ? std::clamp(avail.x * 0.34f, 250.0f, 360.0f) : 0.0f;
    const float leftW = S.opt.inspector ? std::max(160.0f, avail.x - inspW - sp) : avail.x;
    const int statusLines = (leftW < 560.0f ? 4 : leftW < 900.0f ? 3 : 2) + (S.range.valid ? 1 : 0)
                          + (S.gotoMsgFrames > 0 || S.noteFrames > 0 ? 1 : 0);
    const float statusH = ImGui::GetTextLineHeightWithSpacing() * float(statusLines) + ImGui::GetStyle().ItemSpacing.y;
    ImGui::BeginGroup();
    heatCanvas(A, S, m, shown, now, ImVec2(leftW, std::max(32.0f, avail.y - statusH)));
    if (S.pend.haveGoto) { S.pend.haveGoto = false; gotoText(A, S, m, S.pend.gotoText); }
    if (S.pend.nav) { navigate(S, S.pend.nav); S.pend.nav = 0; }
    if (S.pend.open >= 0) { heatOpenCell(A, S, shown, S.sel, S.pend.open); S.pend.open = -1; }
    if (S.pend.watchRange >= 0) {
        const bool ok = heatSetWatch(A, m, S.frozen ? S.frozenMem : S.map, S.range, uint8_t(S.pend.watchRange));
        S.pend.watchRange = -1;
        std::fprintf(stderr, "[heatmap] watch range: %s, %d range watchpoint(s) set\n", ok ? "done" : "refused (no range)",
                     m.cpu.watchRangeCount());
    }
    if (S.pend.haveExport) {
        S.pend.haveExport = false;
        exportMap(S, m, shown, S.pend.exportPath, true);   // commande explicite : écrase, et le dit
    }
    ImGui::BeginChild("##heatstatus", ImVec2(leftW, 0), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    statusLine(A, S, m, shown, now);
    ImGui::EndChild();
    ImGui::EndGroup();
    if (S.opt.inspector) {
        ImGui::SameLine();
        ImGui::BeginChild("##heatinspector", ImVec2(0, 0), ImGuiChildFlags_Borders);
        inspector(A, S, m, shown, now);
        ImGui::EndChild();
    }

    // Temps de composition, discret, en bas à droite de la carte (au-dessus de la
    // minicarte quand elle occupe ce coin).
    {
        char t[64];
        std::snprintf(t, sizeof t, "%.2f ms", S.composeMs);
        const ImVec2 ts = ImGui::CalcTextSize(t);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float bottom = S.origin.y + float(S.viewH);
        if (S.mini.shown && S.mini.corner == 0) bottom = S.origin.y + float(S.mini.y0) - 6.0f;
        const ImVec2 at(S.origin.x + float(S.viewW) - ts.x - 6.0f, bottom - ts.y - 4.0f);
        dl->AddRectFilled(ImVec2(at.x - 3, at.y - 1), ImVec2(at.x + ts.x + 3, at.y + ts.y + 1), IM_COL32(0, 0, 0, 140), 2.0f);
        dl->AddText(at, IM_COL32(150, 154, 166, 200), t);
    }
    // Qui possède les raccourcis à la prochaine touche (cf. heatMapClaimsKey).
    A.heatKeys.mapHovered = S.mapHovered;
    A.heatKeys.windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    A.heatKeys.windowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    A.heatKeys.popupOpen = S.popupOpen;
    S.winMin = ImGui::GetWindowPos();
    S.winMax = ImVec2(S.winMin.x + ImGui::GetWindowSize().x, S.winMin.y + ImGui::GetWindowSize().y);
    syncOptionsToApp(A, S);
    ImGui::End();
}

void heatMapWindowSync(App& A) {
    // Script de harnais : commandes dues à la trame émulée courante, puis les gestes
    // en cours (une étape par tour de boucle, cf. HeatMapHarness.cpp).
    if (!A.heatAt.empty()) heatHarnessFrame(A, state(A));
    if (!A.heatWin || !A.machine) return;
    HeatWindow& S = *A.heatWin;
    if (A.showHeat && S.drawnFrame == ImGui::GetFrameCount()) return;   // dessinée : attachée
    // Pas dessinée : plus aucun raccourci à elle, le clavier entier va au ST.
    A.heatKeys = App::HeatKeyOwner{};
    A.heatKeyQueue.clear();
    const bool wasAttached = S.session.attached();
    S.session.frame(*A.machine, A.showHeat ? hv::Presence::Hidden : hv::Presence::Closed, false);
    if (!A.showHeat && (wasAttached || S.session.map() || !S.cols.empty())) {
        // Fermée : carte, copie figée et textures libérées.
        unfreeze(S);
        heatFreeTextures(S);
        S.cols.clear();
        S.composedNow = 0;
        S.maxEpoch = ~uint64_t(0);
    }
    if (wasAttached && neost::log::verbose())
        std::fprintf(stderr, "[heatmap] recorder detached (window %s)\n", A.showHeat ? "hidden" : "closed");
}

void heatMapWindowShutdown(App& A) {
    if (!A.heatWin) return;
    HeatWindow& S = *A.heatWin;
    S.session.release();
    unfreeze(S);
    heatFreeTextures(S);
    A.heatWin.reset();
}
