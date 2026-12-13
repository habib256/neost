// Messages de l'émulateur : affichage passager et journal. Voir InfoWindows.hpp.
#include <algorithm>
#include <ctime>
#include <string>

#include "gui/App.hpp"
#include "gui/InfoWindows.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"

namespace {
constexpr std::size_t kHistory = 200;
constexpr int kShown = 4;

// Les appelants ne posent qu'un texte et une durée : 300 trames et plus annoncent un refus, sinon ces mots le disent.
bool isWarning(const std::string& text, int frames) {
    if (frames >= 300) return true;
    for (const char* word : {"Unreadable", "nreadable", "refused", "failed", "Failed", "cannot", "Cannot", "unknown", "No ", "Not "})
        if (text.find(word) != std::string::npos) return true;
    return false;
}
}  // namespace

void collectMessages(App& A) {
    // A.stateMsg est une boîte à un seul texte : un texte neuf ou une durée qui remonte = un nouveau message.
    static std::string last;
    static int lastFrames = 0;
    if (A.stateMsgFrames > 0 && !A.stateMsg.empty() && (A.stateMsg != last || A.stateMsgFrames > lastFrames)) {
        last = A.stateMsg;
        if (!A.messages.empty() && A.messages.back().text == A.stateMsg && A.messages.back().frames > 0) {
            ++A.messages.back().count;                  // le même, encore affiché : le retour arrière tenu, par exemple
            A.messages.back().frames = A.stateMsgFrames;
        } else {
            A.messages.push_back({A.stateMsg, std::time(nullptr), A.stateMsgFrames, 1, isWarning(A.stateMsg, A.stateMsgFrames)});
            if (A.messages.size() > kHistory) A.messages.pop_front();
        }
    }
    if (A.stateMsgFrames > 0) --A.stateMsgFrames;
    lastFrames = A.stateMsgFrames;
}

void drawMessageToasts(App& A, float bottom) {
    int shown = 0;
    float y = bottom;
    for (auto it = A.messages.rbegin(); it != A.messages.rend(); ++it) {
        if (it->frames <= 0) continue;
        --it->frames;
        if (shown == kShown) continue;
        const std::string id = "##statemsg" + std::to_string(shown++);
        const float alpha = std::min(1.0f, float(it->frames + 1) / 20.0f);
        ImGui::SetNextWindowPos(ImVec2(12, y), ImGuiCond_Always, ImVec2(0, 1));
        ImGui::SetNextWindowBgAlpha(0.85f * alpha);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
        ImGui::Begin(id.c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav
                                              | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize
                                              | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::PushStyleColor(ImGuiCol_Text, it->warning ? theme::palette().warn : theme::palette().ok);
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 45);
        ImGui::TextUnformatted(it->text.c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        y -= ImGui::GetWindowSize().y + 6.0f;
        ImGui::End();
        ImGui::PopStyleVar();
    }
}

void drawMessagesWindow(App& A) {
    if (!A.showMessages) return;
    const float em = ImGui::GetFontSize();
    ImGui::SetNextWindowSize(ImVec2(em * 42, em * 24), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kMessagesWindowTitle, &A.showMessages)) { ImGui::End(); return; }
    ImGui::BeginDisabled(A.messages.empty());
    if (ImGui::Button(ICON_FA_CLONE " Copy all")) {
        std::string all;
        for (const UiMessage& m : A.messages) all += m.text + "\n";
        ImGui::SetClipboardText(all.c_str());
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear")) A.messages.clear();
    ImGui::EndDisabled();
    ImGui::Separator();
    if (ImGui::BeginChild("##messagelist")) {
        if (A.messages.empty()) ImGui::TextDisabled("Nothing to report.");
        for (auto it = A.messages.rbegin(); it != A.messages.rend(); ++it) {
            char when[16] = "";
            if (const std::tm* tm = std::localtime(&it->when)) std::strftime(when, sizeof when, "%H:%M:%S", tm);
            ImGui::TextDisabled("%s", when);
            ImGui::SameLine(em * 5.5f);
            theme::led(true, it->warning ? theme::palette().warn : theme::palette().ok);
            ImGui::SameLine(em * 7);
            ImGui::PushTextWrapPos(0.0f);
            if (it->count > 1) ImGui::Text("%s (%d times)", it->text.c_str(), it->count);
            else               ImGui::TextUnformatted(it->text.c_str());
            ImGui::PopTextWrapPos();
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
