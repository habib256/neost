// =============================================================================
//  ImGuiProbe.cpp — cf. ImGuiProbe.hpp. Définit aussi les quatre crochets que
//  IMGUI_ENABLE_TEST_ENGINE demande à l'éditeur de liens.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/ImGuiProbe.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "imgui_internal.h"

namespace imguiprobe {
namespace {
std::vector<Item> g_items;
bool g_installed = false;

void onNewFrame(ImGuiContext*, ImGuiContextHook*) { g_items.clear(); }
}  // namespace

void install() {
    if (g_installed) return;
    ImGuiContext& g = *ImGui::GetCurrentContext();
    g.TestEngineHookItems = true;
    ImGuiContextHook hook;
    hook.Type = ImGuiContextHookType_NewFramePre;
    hook.Callback = onNewFrame;
    ImGui::AddContextHook(&g, &hook);
    g_installed = true;
}

bool installed() { return g_installed; }

const std::vector<Item>& items() { return g_items; }

std::string visibleLabel(const std::string& label) {
    const std::size_t p = label.find("##");
    return p == std::string::npos ? label : label.substr(0, p);
}

const Item* find(const std::string& spec, const char* prefer) {
    std::string win, lab = spec;
    if (const std::size_t p = spec.find('>'); p != std::string::npos && p > 0) {
        win = spec.substr(0, p);
        lab = spec.substr(p + 1);
    }
    // Libellé vide (ou « * » seul) : il désignait n'importe quel élément sans libellé.
    if (lab.empty() || lab == "*" || lab == "@") return nullptr;
    // « @a/b/c » : chemin d'identifiants depuis la base de la fenêtre (onglets d'une
    // barre, éléments sous un PushID(chaîne)) — pour un élément sans libellé déclaré.
    if (!lab.empty() && lab[0] == '@') {
        ImGuiContext& g = *ImGui::GetCurrentContext();
        const std::string wpart = !win.empty() ? win : (prefer ? std::string(prefer) : std::string());
        for (ImGuiWindow* wnd : g.Windows) {
            if (!wnd || (!wpart.empty() && !std::strstr(wnd->Name, wpart.c_str()))) continue;
            ImGuiID id = wnd->ID;
            std::size_t p = 1;
            while (p <= lab.size()) {
                std::size_t q = lab.find('/', p);
                if (q == std::string::npos) q = lab.size();
                id = ImHashStr(lab.substr(p, q - p).c_str(), 0, id);
                p = q + 1;
            }
            for (auto it = g_items.rbegin(); it != g_items.rend(); ++it)
                if (it->id == id && it->visible) return &*it;
        }
        return nullptr;
    }
    const bool part = !lab.empty() && lab[0] == '*';
    if (part) lab = lab.substr(1);
    const bool full = lab.find("##") != std::string::npos;
    auto match = [&](const Item& it, const std::string& w) {
        if (!it.visible) return false;
        if (!w.empty() && it.window.find(w) == std::string::npos) return false;
        if (part) return it.label.find(lab) != std::string::npos;
        return full ? it.label == lab : visibleLabel(it.label) == lab;
    };
    const std::string first = !win.empty() ? win : (prefer ? std::string(prefer) : std::string());
    for (int pass = 0; pass < 2; ++pass) {
        const std::string w = pass == 0 ? first : std::string();
        if (pass == 1 && (!win.empty() || first.empty())) break;
        for (auto it = g_items.rbegin(); it != g_items.rend(); ++it)
            if (match(*it, w)) return &*it;
    }
    // Repli par IDENTIFIANT : un élément qui ne déclare pas son libellé (BeginCombo…)
    // a l'ID que sa fenêtre tire du libellé (ImGuiWindow::GetID, pile d'ID à sa base).
    if (!part) {
        ImGuiContext& g = *ImGui::GetCurrentContext();
        for (ImGuiWindow* wnd : g.Windows) {
            if (!wnd || first.empty() || !std::strstr(wnd->Name, first.c_str())) continue;
            const ImGuiID id = ImHashStr(lab.c_str(), 0, wnd->ID);
            for (auto it = g_items.rbegin(); it != g_items.rend(); ++it)
                if (it->id == id && it->visible) return &*it;
        }
    }
    return nullptr;
}

}  // namespace imguiprobe

// ---- Crochets « test engine » d'ImGui (imgui_internal.h, IMGUI_ENABLE_TEST_ENGINE) -----
void ImGuiTestEngineHook_ItemAdd(ImGuiContext* ctx, ImGuiID id, const ImRect& bb, const ImGuiLastItemData* item) {
    ImGuiWindow* w = ctx->CurrentWindow;
    imguiprobe::Item it;
    it.id = id;
    const ImRect r = item ? item->Rect : bb;
    it.min = r.Min;
    it.max = r.Max;
    it.window = w ? w->Name : "";
    it.visible = w ? w->ClipRect.Overlaps(r) : true;
    imguiprobe::g_items.push_back(std::move(it));
}

void ImGuiTestEngineHook_ItemInfo(ImGuiContext*, ImGuiID id, const char* label, ImGuiItemStatusFlags) {
    // Le libellé suit l'ajout du même élément (le plus récent d'abord).
    for (auto it = imguiprobe::g_items.rbegin(); it != imguiprobe::g_items.rend(); ++it)
        if (it->id == id) {
            if (it->label.empty() && label) it->label = label;
            return;
        }
}

void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}

const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID id) {
    for (auto it = imguiprobe::g_items.rbegin(); it != imguiprobe::g_items.rend(); ++it)
        if (it->id == id && !it->label.empty()) return it->label.c_str();
    return nullptr;
}
