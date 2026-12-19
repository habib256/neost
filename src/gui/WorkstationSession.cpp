// =============================================================================
//  WorkstationSession.cpp — la NeoST Workstation vue du bureau :
//    · démarrage accéléré jusqu'au bureau, et son bandeau de progression ;
//    · message d'aide à l'arrivée du bureau (une fois) ;
//    · arrêt propre de FreeMiNT : menu Machine, palette, fermeture de la fenêtre,
//      changement de modèle, reprise d'un état, réglages appliqués et autre TOS (dont une
//      ROM déposée), avec le choix « Shut down cleanly / Power off now / Cancel ».
//
//  Le suivi et la séquence d'arrêt sont dans src/WorkstationBoot.hpp (sources et grades).
//  Seul le RYTHME change pendant le démarrage accéléré : les mêmes trames s'exécutent,
//  dans le même ordre, avec les mêmes entrées (aucune) ; le son est produit muet.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/App.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <utility>

#include "core/Machine.hpp"
#include "core/MachinePresets.hpp"
#include "gui/GlHeaders.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "imgui.h"

using Run = App::WorkstationRun;
using Stage = neost::WorkstationBoot::Stage;
using Phase = neost::WorkstationShutdown::Phase;
using Clock = std::chrono::steady_clock;

namespace {

double since(Clock::time_point t0) { return std::chrono::duration<double>(Clock::now() - t0).count(); }

// XaAES tourne : l'arrêt propre peut lui être demandé.
bool xaaesUp(const App& A) {
    const Stage s = A.ws.boot.stage();
    return A.workstationGuestUp() && s != Stage::FreeMint;
}

// Fermer NeoST, ou appliquer le modèle demandé, sans reposer la question.
void carryOn(App& A, Run::Then then, int preset) {
    if (then == Run::Then::Quit) {
        A.ws.closeConfirmed = true;
        glfwSetWindowShouldClose(A.window, GLFW_TRUE);
    } else if (then == Run::Then::Model) {
        A.ws.resumePreset = preset;
    } else if (then == Run::Then::State || then == Run::Then::Apply || then == Run::Then::Rom) {
        std::function<void()> resume = std::move(A.ws.resume);
        A.ws.resume = nullptr;
        if (resume) {
            A.ws.passOnce = true;                      // consommé par workstationHold
            resume();
        }
    }
}

const char* questionText(Run::Then t) {
    switch (t) {
    case Run::Then::Quit: return "Close NeoST?";
    case Run::Then::Model: return "Change the model?";
    case Run::Then::State: return "Load the saved state?";
    case Run::Then::Apply: return "Apply the settings and restart?";
    case Run::Then::Rom: return "Restart with another TOS?";
    default: return "";
    }
}

const char* logText(Run::Then t) {
    switch (t) {
    case Run::Then::State: return "state load";
    case Run::Then::Apply: return "settings applied";
    case Run::Then::Rom: return "TOS change";
    default: return "request";
    }
}

// Coin bas de l'écran Atari (ou de la fenêtre tant qu'aucune trame ne l'a dessiné).
ImVec2 screenAnchor(const App& A, float fy) {
    const ImGuiIO& io = ImGui::GetIO();
    if (!A.stRectValid) return ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * fy);
    return ImVec2((A.stRectX0 + A.stRectX1) * 0.5f, A.stRectY0 + (A.stRectY1 - A.stRectY0) * fy);
}

constexpr ImGuiWindowFlags kBanner = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav
    | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing;
constexpr ImGuiWindowFlags kDialog = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings
    | ImGuiWindowFlags_NoCollapse;

const char* stepLabel(Stage s) {
    switch (s) {
    case Stage::EmuTos: return "Starting EmuTOS";
    case Stage::FreeMint: return "Loading FreeMiNT";
    case Stage::Xaaes: return "Starting XaAES";
    case Stage::Desktop: return "Opening the desktop";
    default: return "";
    }
}

void drawBootBanner(App& A) {
    Run& ws = A.ws;
    const bool show = ws.boot.booting() && !ws.poweredOff && A.workstationLock;
    if (show != ws.banner) {
        ws.banner = show;
        std::fprintf(stderr, "[workstation] boot banner %s\n", show ? "shown" : "hidden");
    }
    if (!show) return;
    ImGui::SetNextWindowPos(screenAnchor(A, 0.96f), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.88f);
    ImGui::Begin("##wsboot", nullptr, kBanner);
    ImGui::TextUnformatted(ICON_FA_DESKTOP "  Starting NeoST Workstation...");
    const int step = ws.boot.step();
    char overlay[64];
    std::snprintf(overlay, sizeof overlay, "%s  (%d/%d)", stepLabel(ws.boot.stage()), step,
                  neost::WorkstationBoot::kSteps);
    ImGui::ProgressBar(float(step) / float(neost::WorkstationBoot::kSteps), ImVec2(ImGui::GetFontSize() * 24.0f, 0.0f),
                       overlay);
    if (ws.fast)
        ImGui::TextDisabled("Fast start, sound off. A key or a click returns to real speed.");
    else
        ImGui::TextDisabled("The desktop appears in about half a minute.");
    ImGui::End();
}

void drawShutdownBanner(App& A) {
    const auto phase = A.ws.shutdown.phase();
    if (!A.ws.shutdown.active()) return;
    ImGui::SetNextWindowPos(screenAnchor(A, 0.96f), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.88f);
    ImGui::Begin("##wsshutdown", nullptr, kBanner);
    ImGui::TextUnformatted(ICON_FA_POWER_OFF "  Shutting down NeoST Workstation...");
    ImGui::TextDisabled(phase == Phase::Waiting ? "FreeMiNT is closing its programs and writing its disk."
                                                : "Asking XaAES to halt the system.");
    ImGui::TextDisabled("A program may ask you to save your work first.");
    ImGui::End();
}

void drawStuck(App& A) {
    Run& ws = A.ws;
    if (!ws.shutdown.stuck()) return;
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::Begin("Workstation did not shut down", nullptr, kDialog)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        if (ws.shutdown.phase() == Phase::NoAlert)
            ImGui::TextWrapped("XaAES did not show its Halt System question. The Atari desktop may be busy, "
                               "or another dialog is open: look at the Atari screen.");
        else
            ImGui::TextWrapped("FreeMiNT has not finished after %.0f seconds. A program may be waiting for an answer "
                               "on the Atari screen.", neost::WorkstationShutdown::kAnswerSeconds);
        ImGui::PopTextWrapPos();
        if (ws.shutdown.phase() == Phase::NoAnswer) {
            if (ImGui::Button("Keep waiting")) ws.shutdown.keepWaiting();
        } else if (ImGui::Button("Try again")) {
            ws.shutdown.start();
        }
        ImGui::SameLine();
        if (ImGui::Button("Power off now")) {
            std::fprintf(stderr, "[workstation] powered off without a clean shutdown\n");
            const Run::Then then = ws.then;
            ws.shutdown.cancel();
            ws.then = Run::Then::None;
            if (then == Run::Then::Stay) ws.poweredOff = true;
            carryOn(A, then, ws.thenPreset);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ws.shutdown.cancel();
            ws.then = Run::Then::None;
            ws.resume = nullptr;
        }
    }
    ImGui::End();
}

void drawQuestion(App& A) {
    Run& ws = A.ws;
    if (ws.ask == Run::Then::None) return;
    if (!A.workstationGuestUp() || ws.shutdown.active()) {
        ws.ask = Run::Then::None;
        ws.resume = nullptr;
        return;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowFocus();
    bool open = true;
    if (ImGui::Begin("NeoST Workstation is running", &open, kDialog)) {
        ImGui::TextUnformatted(questionText(ws.ask));
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextWrapped("FreeMiNT is still running. Shut it down cleanly so that it writes its disk. "
                           "Powering off now may lose recent changes and leaves the disk marked as unchecked.");
        ImGui::PopTextWrapPos();
        const bool clean = xaaesUp(A);
        ImGui::BeginDisabled(!clean);
        if (ImGui::Button("Shut down cleanly")) A.workstationShutDown(ws.ask, ws.thenPreset);
        ImGui::EndDisabled();
        if (!clean) theme::tooltip("Available once XaAES has started.");
        ImGui::SameLine();
        if (ImGui::Button("Power off now")) {
            std::fprintf(stderr, "[workstation] powered off without a clean shutdown\n");
            const Run::Then then = ws.ask;
            ws.ask = Run::Then::None;
            carryOn(A, then, ws.thenPreset);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) open = false;
    }
    ImGui::End();
    if (!open) {
        ws.ask = Run::Then::None;
        ws.resume = nullptr;
    }
}

void drawPoweredOff(App& A) {
    Run& ws = A.ws;
    if (!ws.poweredOff || !A.workstationLock) return;
    ImGui::SetNextWindowPos(screenAnchor(A, 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.92f);
    ImGui::Begin("##wsoff", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings
                                         | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextUnformatted(ICON_FA_POWER_OFF "  NeoST Workstation is shut down");
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextDisabled("FreeMiNT has finished and its disk is written. You can close NeoST, back up the "
                        "profile folder, or choose another model.");
    ImGui::PopTextWrapPos();
    if (ImGui::Button("Start again")) ws.restartReq = true;
    ImGui::SameLine();
    if (ImGui::Button("Close NeoST")) carryOn(A, Run::Then::Quit, -1);
    ImGui::End();
}

void drawHelp(App& A) {
    Run& ws = A.ws;
    if (!ws.help) return;
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool open = true;
    if (ImGui::Begin("NeoST Workstation is ready", &open, kDialog)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        int w = 0, h = 0;
        A.machine->nf.display(w, h);
        theme::heading("Bigger text");
        if (w > 0)
            theme::dimWrapped("The Atari desktop is %d x %d pixels. Full screen or a larger window shows its text "
                              "closer to its real size.", w, h);
        else
            theme::dimWrapped("Full screen or a larger window shows the text of the desktop closer to its real size.");
        if (ImGui::Button(ICON_FA_EXPAND " Full screen (Alt+Enter)")) A.fullscreenToggleReq = true;
        if (!A.fullscreen) {
            ImGui::SameLine();
            if (ImGui::Button("Maximize window")) glfwMaximizeWindow(A.window);
        }
        theme::heading("Mouse");
        if (A.desktopMouse)
            theme::dimWrapped("The pointer goes straight into the Atari desktop.");
        else if (A.cfg.clickCapture)
            theme::dimWrapped("Click the Atari screen to give it the mouse. A middle click or Ctrl+Alt+G takes it back.");
        else
            theme::dimWrapped("A middle click or Ctrl+Alt+G gives the mouse to the Atari, and takes it back.");
        theme::heading("Shutting down");
        theme::dimWrapped("Before you close NeoST, choose Machine > Shut down Workstation: FreeMiNT then writes its "
                          "disk. NeoST also offers it when you close the window, change the model, the TOS or the "
                          "settings, or load a saved state.");
        ImGui::PopTextWrapPos();
        if (ImGui::Button("OK")) open = false;
    }
    ImGui::End();
    if (!open) {
        ws.help = false;
        ws.helpShown = true;
        A.workstationPersist([](neost::appconfig::Config& c) { c.workstationHelpShown = true; });
    }
}

}  // namespace

void App::workstationBootBegin() {
    if (!workstationLock || !machine) return;
    ws.boot.start(*machine);
    ws.shutdown.cancel();
    ws.then = ws.ask = Run::Then::None;
    ws.resume = nullptr;
    ws.fast = fastBootOverride >= 0 ? fastBootOverride == 1 : cfg.workstationFastBoot;
    ws.userInput = false;
    ws.poweredOff = false;
    ws.offTicks = 0;
    ws.t0 = Clock::now();
    emuNext = ws.t0;
    std::fprintf(stderr, "[workstation] boot: %s\n",
                 ws.fast ? "fast boot to the desktop, sound off until it is ready" : "real speed (fast boot off)");
}

bool App::workstationGuestUp() const {
    if (!workstationLock || ws.poweredOff) return false;
    return ws.boot.stage() != Stage::EmuTos;
}

void App::workstationShutDown(WorkstationRun::Then then, int preset) {
    ws.ask = Run::Then::None;
    if (!workstationGuestUp() || ws.shutdown.active()) return;
    if (!xaaesUp(*this)) {
        stateMsg = "The Workstation is still starting. Shut it down once its desktop is up.";
        stateMsgFrames = 300;
        return;
    }
    ws.then = then;
    ws.thenPreset = preset;
    ws.fast = false;                                   // l'invité peut poser une question : rythme réel
    if (dbgPaused) {                                   // une machine en pause ne s'arrête pas
        machine->cpu.clearBreakpointHit();
        dbgPaused = false;
    }
    ws.shutdown.start();
    ws.shutT0 = Clock::now();
    std::fprintf(stderr, "[workstation] shutdown requested: Ctrl+Alt+H to XaAES, then OK\n");
}

void App::workstationPersist(void (*change)(neost::appconfig::Config&)) {
    change(cfg);
    if (beforeWorkstation) {
        // Pendant la session, neost.cfg reçoit la configuration d'avant (cf. chooseExistingWorkstation).
        change(*beforeWorkstation);
        auto lock = std::move(workstationLock);
        saveConfig(*this, exeDir, *beforeWorkstation);
        workstationLock = std::move(lock);
    } else if (!workstationLock) {
        saveConfig(*this, exeDir, cfg);
    }
}

void App::requestQuit() {
    if (!ws.closeConfirmed && !kiosk && workstationGuestUp()) {
        ws.ask = Run::Then::Quit;
        return;
    }
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void onWindowClose(GLFWwindow* w) {
    App& A = app();
    if (A.ws.closeConfirmed || A.kiosk || !A.workstationGuestUp()) return;
    glfwSetWindowShouldClose(w, GLFW_FALSE);
    A.ws.ask = Run::Then::Quit;
    std::fprintf(stderr, "[workstation] close requested while FreeMiNT runs: asking\n");
}

bool workstationHoldModelChange(App& A, int preset) {
    if (A.kiosk || !A.workstationGuestUp()) return false;
    std::size_t n = 0;
    const neost::MachinePreset* all = neost::machinePresets(n);
    if (preset < 0 || std::size_t(preset) >= n || A.workstationPreset == all[preset].id) return false;
    A.ws.ask = Run::Then::Model;
    A.ws.thenPreset = preset;
    std::fprintf(stderr, "[workstation] model change requested while FreeMiNT runs: asking\n");
    return true;
}

bool workstationHold(App& A, Run::Then kind, std::function<void()> resume) {
    if (std::exchange(A.ws.passOnce, false)) return false;   // demande rejouée : elle passe
    if (A.kiosk || !A.workstationGuestUp() || A.ws.closeConfirmed) return false;
    if (A.ws.shutdown.active()) {                      // arrêt déjà en cours : rien ne s'intercale
        A.stateMsg = "The Workstation is shutting down. Try again once it is off.";
        A.stateMsgFrames = 300;
        return true;
    }
    A.ws.ask = kind;
    A.ws.resume = std::move(resume);
    std::fprintf(stderr, "[workstation] %s requested while FreeMiNT runs: asking\n", logText(kind));
    return true;
}

bool workstationFastPacing(App& A) {
    Run& ws = A.ws;
    if (!ws.fast) return false;
    if (ws.userInput || !ws.boot.booting() || A.dbgPaused) {
        ws.fast = false;
        A.emuNext = Clock::now();
        if (ws.userInput)
            std::fprintf(stderr, "[workstation] key or click: real speed from %.1f s\n", since(ws.t0));
        return false;
    }
    return true;
}

void workstationBeforeFrame(App& A) {
    if (A.ws.shutdown.active()) A.ws.shutdown.beforeFrame(*A.machine);
}

void workstationAfterFrame(App& A) {
    Run& ws = A.ws;
    const Machine& m = *A.machine;
    if (ws.boot.onFrame(m)) {
        const Stage s = ws.boot.stage();
        if (s == Stage::Ready) {
            std::fprintf(stderr, "[workstation] desktop ready at frame %ld: %.1f s emulated, %.1f s real%s\n",
                         ws.boot.frames(), ws.boot.seconds(), since(ws.t0), ws.fast ? " (fast boot)" : "");
            ws.fast = false;
            A.emuNext = Clock::now();
            if (!ws.helpShown && !A.cfg.workstationHelpShown) ws.help = true;
        } else if (s == Stage::GaveUp) {
            std::fprintf(stderr, "[workstation] no desktop seen after %.0f s emulated: real speed\n", ws.boot.seconds());
            ws.fast = false;
            A.emuNext = Clock::now();
        } else {
            std::fprintf(stderr, "[workstation] boot stage: %s (frame %ld, %.1f s real)\n",
                         neost::WorkstationBoot::label(s), ws.boot.frames(), since(ws.t0));
        }
    }
    if (ws.shutdown.active()) {
        const Phase before = ws.shutdown.phase();
        ws.shutdown.afterFrame(m);
        const Phase now = ws.shutdown.phase();
        if (now != before) {
            if (now == Phase::Confirm)
                std::fprintf(stderr, "[workstation] shutdown: XaAES asks to halt, answering OK\n");
            else if (now == Phase::NoAlert)
                std::fprintf(stderr, "[workstation] shutdown: no Halt System alert from XaAES\n");
            else if (now == Phase::NoAnswer)
                std::fprintf(stderr, "[workstation] shutdown: FreeMiNT did not finish in %.0f s\n",
                             neost::WorkstationShutdown::kAnswerSeconds);
        }
    }
}

bool workstationGuestExited(App& A) {
    if (!A.workstationLock) return false;
    Run& ws = A.ws;
    const bool asked = ws.shutdown.active() || ws.shutdown.stuck();
    A.machine->nf.exiting = false;                     // la machine reste là, éteinte
    ws.poweredOff = true;
    ws.fast = false;
    ws.boot.stop();
    ws.shutdown.cancel();
    if (asked)
        std::fprintf(stderr, "[workstation] FreeMiNT shut down cleanly in %.1f s; machine powered off\n",
                     since(ws.shutT0));
    else
        std::fprintf(stderr, "[workstation] FreeMiNT powered the machine off\n");
    const Run::Then then = asked ? ws.then : Run::Then::Stay;
    ws.then = Run::Then::None;
    carryOn(A, then, ws.thenPreset);
    return true;
}

void drawWorkstationSession(App& A) {
    drawBootBanner(A);
    drawShutdownBanner(A);
    drawStuck(A);
    drawQuestion(A);
    drawPoweredOff(A);
    drawHelp(A);
}
