// =============================================================================
//  PrinterWindow.cpp — cf. PrinterWindow.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/PrinterWindow.hpp"

#include <GLFW/glfw3.h>   // OpenGL de la plateforme, comme gui/App.cpp

#include "imgui.h"
#include "gui/App.hpp"
#include "gui/AppConfig.hpp"
#include "gui/UiCommon.hpp"
#include "core/Machine.hpp"
#include "io/EscpPrinter.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <vector>

// L'en-tête GL 1.1 de
// MinGW ne connaît pas GL_CLAMP_TO_EDGE (OpenGL 1.2) : le build Windows échouait dessus.
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace {
// Aperçu : la feuille réduite d'un facteur 3 (2040 × 2376 → 680 × 792), une case de
// l'aperçu = la moyenne de neuf cases de la trame.
constexpr int kShrink = 3;
constexpr int kPreviewW = EscpPrinter::kPageW / kShrink, kPreviewH = EscpPrinter::kPageH / kShrink;

struct Preview {
    GLuint tex = 0;
    uint64_t revision = ~uint64_t(0);
    int wait = 0;                          // trames avant le prochain téléversement
    std::vector<uint32_t> px;
};

void refresh(Preview& v, const EscpPrinter& printer) {
    // La feuille change à chaque point pendant une impression : la réduire à chaque trame
    // coûterait 4,8 millions de cases par trame. Un rafraîchissement toutes les dix trames
    // suffit à voir la page se remplir.
    if (v.revision == printer.revision()) return;
    if (v.tex && v.wait-- > 0) return;
    v.wait = 10;
    v.revision = printer.revision();
    v.px.assign(std::size_t(kPreviewW) * kPreviewH, 0);
    const auto& page = printer.page();
    const auto& ink = page.ink;
    for (int y = 0; y < kPreviewH; ++y)
        for (int x = 0; x < kPreviewW; ++x) {
            unsigned sum = 0;
            for (int dy = 0; dy < kShrink; ++dy)
                for (int dx = 0; dx < kShrink; ++dx)
                    sum += ink[std::size_t(y * kShrink + dy) * EscpPrinter::kPageW + std::size_t(x * kShrink + dx)];
            // Papier légèrement crème, encre noire ; l'encre moyenne est renforcée pour
            // que les points isolés restent lisibles une fois réduits.
            const unsigned k = std::min(255u, sum * 2 / (kShrink * kShrink));
            uint32_t r = 250 - 250 * k / 255, g = 248 - 248 * k / 255, b = 240 - 240 * k / 255;
            if (!page.bands.empty()) {
                // Ruban de couleur : la teinte des bandes frappées sur les neuf cases.
                uint8_t band = 0;
                for (int dy = 0; dy < kShrink; ++dy)
                    for (int dx = 0; dx < kShrink; ++dx)
                        band |= page.bands[std::size_t(y * kShrink + dy) * EscpPrinter::kPageW + std::size_t(x * kShrink + dx)];
                if (band && !(band & EscpPrinter::kBlack)) {
                    const uint32_t tr = (band & EscpPrinter::kCyan) ? 0 : 250, tg = (band & EscpPrinter::kMagenta) ? 0 : 248,
                                   tb = (band & EscpPrinter::kYellow) ? 0 : 240;
                    r = 250 - (250 - tr) * k / 255; g = 248 - (248 - tg) * k / 255; b = 240 - (240 - tb) * k / 255;
                }
            }
            v.px[std::size_t(y) * kPreviewW + x] = 0xFF000000u | b << 16 | g << 8 | r;   // RGBA en mémoire
        }
    if (!v.tex) {
        glGenTextures(1, &v.tex);
        glBindTexture(GL_TEXTURE_2D, v.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glBindTexture(GL_TEXTURE_2D, v.tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kPreviewW, kPreviewH, 0, GL_RGBA, GL_UNSIGNED_BYTE, v.px.data());
}
}  // namespace

std::string printerPagesDefaultDir(const App& A) {
    namespace fs = std::filesystem;
    // Sous harnais (--run-frames, --no-config), rien ne s'écrit chez l'utilisateur.
    if (A.harnessRun) {
        std::error_code ec;
        const fs::path tmp = fs::temp_directory_path(ec);
        if (!ec) return (tmp / "neost-printouts").string();
    }
    return (fs::path(neost::appconfig::cfgPath(A.exeDir)).parent_path() / "printouts").string();
}

bool printerApply(App& A, Machine& machine) {
    if (!A.printerOn) {
        const bool ok = machine.setPrinterPages(std::string());
        if (!ok) { A.stateMsg = "A printed page could not be written"; A.stateMsgFrames = 240; }
        return ok;
    }
    if (machine.pagePrinter()) return true;
    if (machine.setPrinterPages(printerPagesDefaultDir(A))) return true;
    A.printerOn = false;
    A.stateMsg = "Cannot create the printouts folder"; A.stateMsgFrames = 240;
    return false;
}

void drawPrinterWindow(App& A, Machine& machine) {
    static Preview preview;
    ImGui::SetNextWindowSize(ImVec2(420, 620), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_FA_PRINT " Printer", &A.showPrinter)) { ImGui::End(); return; }

    bool on = A.printerOn;
    if (ImGui::Checkbox("Printer on the parallel port", &on)) {
        A.printerOn = on;
        printerApply(A, machine);
    }
    // Modèle : chacun n'accepte que les commandes qu'il avait (io/EscpModels.hpp).
    const EscpModel* current = EscpPrinter::findModel(machine.printerModel().c_str());
    ImGui::SetNextItemWidth(230);
    if (ImGui::BeginCombo("Model", current ? current->name : "?")) {
        for (const EscpModel& m : kEscpModels) {
            char label[96];
            std::snprintf(label, sizeof label, "%s (%u)%s%s", m.name, unsigned(m.year), m.nlq ? ", NLQ" : "",
                          m.color ? ", color" : "");
            if (ImGui::Selectable(label, &m == current) && &m != current) {
                machine.setPrinterModel(m.key);          // la feuille en cours est éjectée
                A.printerModel = m.key;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("9-pin ESC/P printer. Select the matching Epson (or \"Epson compatible\")\n"
                          "driver in the Atari program. Each ejected sheet is saved as a PNG.\n"
                          "A model ignores the commands it did not have: the EX-800 knows the most.\n"
                          "The characters are a generic 5x7 matrix, not the FX-80 ROM font.");

    EscpPrinter* printer = machine.pagePrinter();
    if (!printer) {
        ImGui::TextDisabled("Printer unplugged. Nothing is captured.");
        ImGui::End();
        return;
    }
    ImGui::Text("%llu bytes received, %u page%s saved", static_cast<unsigned long long>(printer->bytesReceived()),
                printer->pagesEjected(), printer->pagesEjected() == 1 ? "" : "s");
    ImGui::TextDisabled("%s", machine.printerPagesDir().c_str());
    ImGui::BeginDisabled(!printer->pageDirty());
    if (ImGui::Button(ICON_FA_EJECT " Eject page")) printer->eject();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Save the sheet being printed and load a blank one (the printer's form feed button).");

    refresh(preview, *printer);
    if (preview.tex) {
        // La feuille occupe la largeur de la fenêtre, à ses proportions (8,5 × 11 pouces).
        const float w = std::max(120.0f, ImGui::GetContentRegionAvail().x);
        const float h = w * float(EscpPrinter::kPageH) / float(EscpPrinter::kPageW)
                          * float(EscpPrinter::kDpiX) / float(EscpPrinter::kDpiY);
        ImGui::BeginChild("##sheet", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::Image(static_cast<ImTextureID>(static_cast<intptr_t>(preview.tex)), ImVec2(w, h));
        ImGui::EndChild();
    }
    ImGui::End();
}
