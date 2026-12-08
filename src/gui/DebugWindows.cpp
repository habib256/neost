// =============================================================================
//  DebugWindows.cpp — cf. DebugWindows.hpp.
//
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/DebugWindows.hpp"

#include <algorithm>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"

#include "core/HeatMapView.hpp"
#include "core/WatchSpec.hpp"
#include "core/BitmapView.hpp"
#include "core/DebugReport.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/JoyMap.hpp"
#include "gui/StScreenView.hpp"
#include "gui/UiCommon.hpp"
#include "io/JoystickInput.hpp"

void requestMemoryView(App& A, uint32_t addr) {
    A.gotoMemReq = true;
    A.gotoMemAddr = addr;
    A.showHex = true;
}

void requestDisassembly(App& A, uint32_t addr) {
    A.gotoDisasmReq = true;
    A.gotoDisasmAddr = addr;
    A.showDbg = true;
}

void drawHexViewer(App& A, Bus& bus) {
    constexpr uint32_t kRows = 16, kRowBytes = 16;
    const uint32_t mask = bus.addressMask();
    const int digits = mask > 0xFFFFFFu ? 8 : 6;
    // Saut demandé (carte de chaleur) : la fenêtre passe devant, même ancrée en onglet.
    const bool jump = A.gotoMemReq;
    if (jump) ImGui::SetNextWindowFocus();
    // `p_open` : c'est lui qui donne la CROIX de fermeture. Ces deux fenêtres
    // d'inspection étaient les seules du projet à l'omettre — Joystick, CRT,
    // Debugger, Floppies, Configuration et Keyboard le passent toutes —, donc les
    // seules qu'on ne pouvait fermer que par le menu Tools. L'état est déjà
    // persisté (cfg.showHex), la croix se comporte donc comme l'entrée de menu.
    ImGui::Begin("Memory (hex)", &A.showHex);
    if (jump) {
        A.gotoMemReq = false;
        A.hexMark = A.gotoMemAddr & mask;
        A.hexMarkLen = 2;                                  // une cellule de la carte : un mot
        const uint32_t row = A.hexMark & ~(kRowBytes - 1);
        A.hexBase = row - std::min(row, 4 * kRowBytes);    // la ligne visée en cinquième position
    }
    // Adresse CPU quelconque (32 bits sur TT) : saisie non signée, jamais de
    // débordement — l'ancien InputInt bornait la vue à la ST-RAM (bus.ram).
    uint32_t base = A.hexBase;
    const uint32_t step = kRowBytes, page = kRows * kRowBytes;
    ImGui::SetNextItemWidth(ImGui::CalcTextSize("00000000").x + ImGui::GetFrameHeight() * 2 + 24.0f);
    if (ImGui::InputScalar("Base address", ImGuiDataType_U32, &base, &step, &page, digits == 8 ? "%08X" : "%06X",
                           ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue))
        A.hexMarkLen = 0;
    // Le champ ne doit pas confisquer durablement le clavier du ST : dès qu'il
    // perd l'édition (Entrée/Échap/clic ailleurs), on relâche le focus fenêtre
    // pour que WantCaptureKeyboard retombe et que les touches (espace inclus)
    // repartent vers le ST. Sinon le clavier ST « se déconnecte » tant que ce
    // champ garde le focus.
    if (ImGui::IsItemDeactivated())
        ImGui::SetWindowFocus(nullptr);
    if (A.hexMarkLen) {
        ImGui::SameLine();
        ImGui::TextDisabled("marked $%0*X", digits, A.hexMark);
    }
    // Molette sur la fenêtre : trois lignes par cran.
    // Les petits deltas d'un trackpad s'accumulent : tronqués un à un, ils ne
    // faisaient jamais bouger la vue (hv::wheelRows).
    static float wheelRest = 0.0f;
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::GetIO().MouseWheel != 0.0f) {
        const int64_t d = -neost::heatview::wheelRows(ImGui::GetIO().MouseWheel * 3.0f, wheelRest) * int64_t(kRowBytes);
        base = uint32_t(std::clamp<int64_t>(int64_t(base) + d, 0, int64_t(mask)));
    }
    // Borne haute : la dernière ligne ne déborde pas de l'espace d'adresses.
    base &= ~(kRowBytes - 1);
    base = std::min(base & mask, (mask - (page - 1)) & ~(kRowBytes - 1));
    A.hexBase = base;
    // Lecture sans effet de bord : la RAM vue par la MMU, la ROM, la cartouche, la
    // TT-RAM ; les registres d'E/S et les trous restent « -- », jamais dispatchés.
    // $0-$7 : le CPU y lit les vecteurs reset de la ROM (Bus::peek8, cf. read8Slow).
    auto peekCpu = [&](uint32_t a, uint8_t& v) {
        if (!bus.peekMapped8(a, v)) return false;
        if (a < 8) v = bus.peek8(a);
        return true;
    };
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (uint32_t row = 0; row < kRows; ++row) {
        const uint32_t addr = base + row * kRowBytes;
        char line[160];
        char ascii[kRowBytes + 1];
        int n = std::snprintf(line, sizeof line, "%0*X:", digits, addr);
        int markFrom = -1, markTo = -1;               // octets marqués de la ligne
        for (uint32_t col = 0; col < kRowBytes; ++col) {
            const uint32_t a = addr + col;
            uint8_t v = 0;
            const bool ok = peekCpu(a, v);
            if (A.hexMarkLen && a - A.hexMark < A.hexMarkLen) {
                if (markFrom < 0) markFrom = n;
                markTo = n + 3;
            }
            n += ok ? std::snprintf(line + n, sizeof line - std::size_t(n), " %02X", v)
                    : std::snprintf(line + n, sizeof line - std::size_t(n), " --");
            ascii[col] = ok && v >= 0x20 && v < 0x7F ? char(v) : '.';
        }
        ascii[kRowBytes] = '\0';
        std::snprintf(line + n, sizeof line - std::size_t(n), "  %s", ascii);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        if (markFrom >= 0) {
            // Fond sous les octets marqués : la largeur réelle du texte qui les précède.
            const float x0 = ImGui::CalcTextSize(line, line + markFrom).x;
            const float x1 = ImGui::CalcTextSize(line, line + markTo).x;
            dl->AddRectFilled(ImVec2(at.x + x0 + 2.0f, at.y), ImVec2(at.x + x1 + 2.0f, at.y + ImGui::GetTextLineHeight()),
                              IM_COL32(150, 120, 20, 200), 2.0f);
        }
        ImGui::TextUnformatted(line);
    }
    ImGui::End();
}

const char* cpuWindowTitle(const Machine& m) {
    return machineHas68030(m.machineType()) ? "CPU 68030###CPU 68000" : "CPU 68000";
}

// reqReset passe à true si le bouton RESET est cliqué.
void drawCpuState(App& A, Cpu68k& cpu, bool& reqReset) {
    ImGui::Begin(cpuWindowTitle(*A.machine), &A.showCpu);   // croix de fermeture, cf. drawHexViewer
    if (IconButton(ICON_FA_POWER_OFF, "Reset (hardware RESET)")) reqReset = true;
    ImGui::Separator();
    // A42 (2026-08-30) — un CPU HALTÉ se dit. Le 68000 assère /HALT sur une double
    // faute de bus/adresse et ne redémarre QUE sur un reset : plus une instruction,
    // écran figé, son coupé. Le headless l'écrivait déjà ; l'interface, elle, ne
    // montrait qu'un gel — d'où des rapports « ça plante » sans diagnostic, alors que
    // la cause est souvent une config (No Cooper en Mega ST : double faute FIDÈLE,
    // cf. docs/CASE_STUDIES.md). Les registres qui suivent sont ceux du GEL, figés.
    if (cpu.halted()) {
        const Cpu68k::Fault f = cpu.lastFault();
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.30f, 1.0f),
                           ICON_FA_WARNING " CPU HALTED - double bus/address error");
        if (f.valid)
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f),
                               "last fault: %s at $%08X, PC=$%06X (vector %d)",
                               f.write ? "writing" : "reading", f.addr, f.pc, f.vector);
        ImGui::TextDisabled("Frozen until reset. Check the machine profile first"
                            " (some demos halt on Mega ST/STE - faithfully).");
        ImGui::Separator();
    }
    ImGui::Text("PC = %08X    SR = %04X", cpu.pc(), cpu.sr());
    ImGui::Separator();
    for (int i = 0; i < 8; ++i)
        ImGui::Text("D%d=%08X   A%d=%08X", i, cpu.reg(i), i, cpu.reg(i + 8));
    // 68030 (TT, Falcon) : piles, registres de contrôle (MOVEC), PMMU et coprocesseur. Le
    // texte est celui de --inspect-at du headless (core/DebugReport), lu sans effet de bord.
    const Cpu68k::Regs030 r = cpu.regs030();
    if (r.cpu030) {
        ImGui::Separator();
        ImGui::Text("USP=%08X  ISP=%08X  MSP=%08X", r.usp, r.isp, r.msp);
        ImGui::Text("VBR=%08X  SFC=%u  DFC=%u", r.vbr, r.sfc, r.dfc);
        ImGui::Text("CACR=%08X  CAAR=%08X", r.cacr, r.caar);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("CACR: I-cache %s, D-cache %s", (r.cacr & 1) ? "on" : "off", (r.cacr & 0x100) ? "on" : "off");
        if (ImGui::CollapsingHeader("PMMU")) {
            static uint32_t logical = 0;
            ImGui::SetNextItemWidth(ImGui::CalcTextSize("00000000").x + 24.0f);
            ImGui::InputScalar("Translate", ImGuiDataType_U32, &logical, nullptr, nullptr, "%08X",
                               ImGuiInputTextFlags_CharsHexadecimal);
            if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);   // rend le clavier au ST
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Logical address translated by the PMMU without side effect\n"
                                  "(TT0/TT1, ATC, then a PTEST-like table walk) for user/supervisor\n"
                                  "data (UD/SD) and program (UP/SP) function codes.");
            ImGui::TextUnformatted(neost::debugreport::report(*A.machine, "mmu", {logical}).c_str());
        }
        if (r.fpu && ImGui::CollapsingHeader("FPU"))
            ImGui::TextUnformatted(neost::debugreport::report(*A.machine, "fpu").c_str());
    }
    ImGui::End();
}

// Fenêtre Joystick : visualisation LIVE de ce que voit l'hôte et de ce qui est
// réellement envoyé au ST. Affiche, pour chaque manette présente, le nom, si elle
// est reconnue « gamepad » (mapping SDL), ses axes (bruts + gamepad) sous forme de
// barres avec la zone morte, ses boutons et son hat ; puis l'octet ST composé pour
// chaque port avec les 5 bits décodés. Inclut les réglages (émulation clavier,
// port, zone morte) modifiables ici. lastJoy0/1 = ce qui a été posé sur l'IKBD.
void drawJoystickAxisBar(const char* label, float v, float dz) {
    // v ∈ [-1,1] → barre [0,1] ; coloration si |v| dépasse la zone morte.
    const float frac = (v + 1.0f) * 0.5f;
    const bool active = (v < -dz) || (v > dz);
    if (active) ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.20f, 0.80f, 0.30f, 1.0f));
    char buf[32]; std::snprintf(buf, sizeof buf, "%+.2f", v);
    ImGui::ProgressBar(frac, ImVec2(140.0f, 0.0f), buf);
    if (active) ImGui::PopStyleColor();
    ImGui::SameLine(); ImGui::TextUnformatted(label);
}

void drawJoyDirLed(const char* label, bool on) {
    const ImVec4 col = on ? ImVec4(0.20f, 0.85f, 0.30f, 1.0f) : ImVec4(0.30f, 0.30f, 0.30f, 1.0f);
    ImGui::TextColored(col, "%s", label);
    ImGui::SameLine();
}

void drawJoystickWindow(App& A, GLFWwindow* win, uint8_t lastJoy0, uint8_t lastJoy1) {
    ImGui::Begin("Joystick", &A.showJoy);

    // --- Réglages (modifient les globals ; resauve via A.joyCfgDirty) -----------
    if (ImGui::Checkbox("Keyboard emulation (arrows + right Alt)", &A.kbdJoy)) A.joyCfgDirty = true;
    ImGui::SameLine(); ImGui::TextDisabled("(F11)");
    ImGui::Text("Emulated port:"); ImGui::SameLine();
    if (ImGui::RadioButton("1 (games)", A.kbdJoyPort == 1)) { A.kbdJoyPort = 1; A.joyCfgDirty = true; }
    ImGui::SameLine();
    if (ImGui::RadioButton("0 (mouse)", A.kbdJoyPort == 0)) { A.kbdJoyPort = 0; A.joyCfgDirty = true; }
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::SliderFloat("Dead zone", &A.joyDeadzone, 0.0f, 0.95f, "%.2f")) {
        if (A.joyDeadzone < 0.0f) A.joyDeadzone = 0.0f;
        if (A.joyDeadzone > 0.95f) A.joyDeadzone = 0.95f;
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) A.joyCfgDirty = true;

    ImGui::Separator();

    // --- Sortie réellement envoyée au ST (le plus important) --------------------
    auto decodeRow = [](const char* who, uint8_t v) {
        ImGui::Text("%s  $%02X :", who, v); ImGui::SameLine();
        drawJoyDirLed("UP",    v & stjoy::UP);
        drawJoyDirLed("DOWN",  v & stjoy::DOWN);
        drawJoyDirLed("LEFT",  v & stjoy::LEFT);
        drawJoyDirLed("RIGHT", v & stjoy::RIGHT);
        drawJoyDirLed("FIRE",  v & stjoy::FIRE);
        ImGui::NewLine();
    };
    ImGui::TextDisabled("→ Sent to the IKBD (ST):");
    decodeRow("Port 0", lastJoy0);
    decodeRow("Port 1", lastJoy1);

    ImGui::Separator();

    // --- État brut de chaque manette présente -----------------------------------
    // Port affiché = affectation EFFECTIVE (joymap + AUTO), comme la page kiosque —
    // l'ordre d'énumération mentait dès qu'un rôle était épinglé (PORT 0/OFF).
    int8_t joyRoles[GLFW_JOYSTICK_LAST + 1];
    joyResolveRoles(A, joyRoles);
    int8_t joyAssign[GLFW_JOYSTICK_LAST + 1];
    stjoy::resolveAssign(joyRoles, joyAssign, A.port0Auto);
    int nPresent = 0;
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        if (!glfwJoystickPresent(jid)) continue;
        ++nPresent;
        const char* nm = glfwGetJoystickName(jid);
        const int stPort = joyAssign[jid];
        ImGui::Text("Pad %d: %s", jid, nm ? nm : "?");
        if (stPort >= 0) { ImGui::SameLine(); ImGui::TextDisabled("→ ST port %d", stPort); }
        else             { ImGui::SameLine(); ImGui::TextDisabled("(off)"); }

        GLFWgamepadstate gs;
        if (glfwGetGamepadState(jid, &gs)) {
            ImGui::TextColored(ImVec4(0.4f,0.8f,1.0f,1.0f), "  recognized as a gamepad (SDL mapping)");
            ImGui::Indent(8.0f);
            drawJoystickAxisBar("LX", gs.axes[GLFW_GAMEPAD_AXIS_LEFT_X],  A.joyDeadzone);
            drawJoystickAxisBar("LY", gs.axes[GLFW_GAMEPAD_AXIS_LEFT_Y],  A.joyDeadzone);
            drawJoystickAxisBar("RX", gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_X], A.joyDeadzone);
            drawJoystickAxisBar("RY", gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y], A.joyDeadzone);
            ImGui::Unindent(8.0f);
        } else {
            ImGui::TextColored(ImVec4(1.0f,0.7f,0.3f,1.0f), "  NOT recognized as a gamepad → raw read");
        }

        // Axes bruts (toujours affichés : révèlent un axe non centré au repos).
        int axN = 0, btN = 0, hatN = 0;
        const float*         ax  = glfwGetJoystickAxes(jid, &axN);
        const unsigned char* bt  = glfwGetJoystickButtons(jid, &btN);
        const unsigned char* hat = glfwGetJoystickHats(jid, &hatN);
        ImGui::Text("  Raw axes (%d):", axN);
        for (int i = 0; i < axN && ax; ++i) {
            char lbl[24]; std::snprintf(lbl, sizeof lbl, "a%d%s", i,
                                        (i == 0 ? " (X?)" : i == 1 ? " (Y?)" : ""));
            ImGui::Indent(8.0f); drawJoystickAxisBar(lbl, ax[i], A.joyDeadzone); ImGui::Unindent(8.0f);
        }
        ImGui::Text("  Buttons (%d):", btN); ImGui::SameLine();
        for (int i = 0; i < btN && bt; ++i)
            if (bt[i]) { ImGui::SameLine(); ImGui::Text("%d", i); }
        if (hat && hatN >= 1)
            ImGui::Text("  Hat0 : %s%s%s%s", (hat[0]&GLFW_HAT_UP)?"U":"", (hat[0]&GLFW_HAT_DOWN)?"D":"",
                        (hat[0]&GLFW_HAT_LEFT)?"L":"", (hat[0]&GLFW_HAT_RIGHT)?"R":"");
        // Décomposition analogique / numérique + effet du filtre anti-bloqué.
        const float thr = (A.joyDeadzone < 0.0f) ? 0.0f : (A.joyDeadzone > 0.95f ? 0.95f : A.joyDeadzone);
        uint8_t an = 0, dg = 0; stjoy::readStickRaw(jid, thr, an, dg);
        const uint8_t fin = stjoy::readStick(jid, A.joyDeadzone);
        ImGui::Text("  analog $%02X | raw digital $%02X", an, dg);
        if ((dg & ~fin) & ~an)
            ImGui::TextColored(ImVec4(1.0f,0.7f,0.3f,1.0f),
                               "  stuck-input filter: jammed digital bits ignored ($%02X)",
                               uint8_t((dg & ~fin) & ~an));
        ImGui::Text("  → ST byte sent: $%02X", fin);
        ImGui::Separator();
    }
    if (nPresent == 0) ImGui::TextDisabled("No pad detected. (Keyboard: enable the emulation above.)");
    (void)win;
    ImGui::End();
}

// Fenêtre « Débogueur » (fenêtré) : breakpoints PC + pause/continue/step-frame +
// désassemblage autour du PC. Le moteur de breakpoints vit dans Cpu68k (conteneur
// Guards de Moira) ; ici on ne fait qu'AFFICHER/piloter. Le gel effectif de
// l'émulation (A.dbgPaused) et le pas-à-pas trame (A.dbgStepFrame) sont traités
// dans la boucle principale. Les registres/mémoire ont déjà leurs propres fenêtres.
// Adresse hexadécimale saisie → valeur 32 bits. Analyse STRICTE (watchspec::parseHex) :
// toute la saisie doit être hexadécimale, 8 chiffres au plus. strtoul lisait le préfixe
// hexadécimal d'un mot (`fade1` → $FADE1, `start` → $0) et plus de 8 chiffres sur 64
// bits, tronqués en silence : le point d'arrêt tombait ailleurs que là où on l'avait tapé.
static bool parseBpAddr(const char* txt, uint32_t& out) {
    return neost::watchspec::parseHex(txt, out);
}

void drawDebugger(App& A, Machine& machine) {
    Cpu68k& cpu = machine.cpu;
    // TT : bus de 32 bits (TT-RAM en $01000000+) → adresses sur 8 chiffres.
    const int aw = machine.bus.addressMask() > 0xFFFFFFu ? 8 : 6;
    static int addrTooLong = 0;               // dernier ajout refusé (> 8 chiffres) : 1 = bp, 2 = wp
    // Étiquette symbolique « <nom+off> » d'une adresse (vide si aucun symbole).
    auto symLabel = [&A](uint32_t a) -> std::string {
        uint32_t off = 0;
        const std::string n = A.symbols.nameFor(a, &off);
        if (n.empty()) return {};
        char b[160]; std::snprintf(b, sizeof b, " <%s+%u>", n.c_str(), off);
        return b;
    };
    ImGui::SetNextWindowSize(ImVec2(480, 560), ImGuiCond_FirstUseEver);
    // Saut demandé (carte de chaleur) : la fenêtre passe devant et montre le code à
    // cette adresse au lieu de suivre le PC.
    const bool jump = A.gotoDisasmReq;
    if (jump) ImGui::SetNextWindowFocus();
    ImGui::Begin(ICON_FA_BUG " Debugger", &A.showDbg);
    if (jump) {
        A.gotoDisasmReq = false;
        A.dbgFollowPc = false;
        A.dbgViewAddr = A.gotoDisasmAddr & machine.bus.addressMask() & ~1u;   // instructions aux adresses paires
    }

    // --- État + transport -----------------------------------------------------
    if (A.dbgPaused) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f),
                           ICON_FA_PAUSE " PAUSED  \xe2\x80\x94  PC=$%0*X%s",
                           aw, cpu.pc(), symLabel(cpu.pc()).c_str());
        if (cpu.breakpointHit() && cpu.breakpointHitIsWatch()) {
            uint32_t lo = 0, hi = 0;
            uint8_t kind = 0, access = 0;
            if (cpu.watchRangeHit(lo, hi, kind, &access))
                ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), "  watchpoint: %s $%0*X%s in $%0*X-$%0*X",
                                   access == Cpu68k::WatchWrite ? "write" : "read", aw, cpu.breakpointHitAddr(),
                                   symLabel(cpu.breakpointHitAddr()).c_str(), aw, lo, aw, hi);
            else
                ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), "  watchpoint: access $%0*X%s",
                                   aw, cpu.breakpointHitAddr(), symLabel(cpu.breakpointHitAddr()).c_str());
        }
        // Falcon : arrêt sur un point d'arrêt du DSP56001 (fenêtre Chips, onglet dsp).
        if (machine.bus.dsp && machine.dsp.breakHit())
            ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), "  DSP breakpoint at P:%04X (see Chips > dsp)",
                               machine.dsp.breakHitPc());
        if (ImGui::Button(ICON_FA_PLAY " Continue")) {
            cpu.clearBreakpointHit();   // arme le skip-once de l'adresse courante
            if (machine.bus.dsp) machine.dsp.resumeFromBreak();
            A.dbgPaused = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_STEP_FORWARD " Step (1 instr)")) A.dbgStepInstr = true;
        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_STEP_FORWARD " Step (1 frame)")) A.dbgStepFrame = true;
    } else {
        ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f), ICON_FA_PLAY " Running");
        if (ImGui::Button(ICON_FA_PAUSE " Pause")) A.dbgPaused = true;
    }
    ImGui::Separator();

    // --- Symboles : chargement (.sym nm-style ou exécutable TOS) + bp par nom --
    ImGui::Text("Symbols (%zu)", A.symbols.count());
    static char symPath[512] = "";
    static char symBaseBuf[16] = "";
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##sympath", ".sym or .TOS path", symPath, sizeof symPath);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.0f);
    ImGui::InputTextWithHint("##symbase", "hex base", symBaseBuf, sizeof symBaseBuf,
                             ImGuiInputTextFlags_CharsHexadecimal);
    ImGui::SameLine();
    if (ImGui::Button("Load") && symPath[0]) {
        const uint32_t base = (uint32_t)std::strtoul(symBaseBuf, nullptr, 16);
        A.symbols.load(symPath, base, machine.bus.addressMask());
    }
    // Breakpoint par symbole (nom → adresse via la table).
    static char symBp[64] = "";
    ImGui::SetNextItemWidth(220.0f);
    const bool symEnter = ImGui::InputTextWithHint("##symbp", "symbol name", symBp, sizeof symBp,
                                                   ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if ((ImGui::Button("Symbol BP") || symEnter) && symBp[0]) {
        uint32_t a = 0;
        if (A.symbols.lookup(symBp, a)) { cpu.setBreakpoint(a); symBp[0] = '\0'; }
    }
    ImGui::Separator();

    // --- Breakpoints : ajout + liste ------------------------------------------
    ImGui::Text("Breakpoints (%d)", cpu.breakpointCount());
    static char bpBuf[16] = "";
    ImGui::SetNextItemWidth(120.0f);
    const bool entered = ImGui::InputText("##bpaddr", bpBuf, sizeof bpBuf,
                                          ImGuiInputTextFlags_CharsHexadecimal |
                                          ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if ((ImGui::Button("Add") || entered) && bpBuf[0]) {
        uint32_t a = 0;
        addrTooLong = parseBpAddr(bpBuf, a) ? 0 : 1;
        if (!addrTooLong) { cpu.setBreakpoint(a); bpBuf[0] = '\0'; }
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear all")) cpu.clearAllBreakpoints();
    if (addrTooLong == 1)
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "Expected a hex address (8 digits at most).");

    if (ImGui::BeginChild("##bplist", ImVec2(0, 120), true)) {
        for (int i = 0; i < cpu.breakpointCount(); ++i) {
            uint32_t a = 0;
            if (!cpu.breakpointByIndex(i, a)) continue;
            ImGui::PushID(i);
            if (ImGui::SmallButton(ICON_FA_TIMES)) {   // retirer (les indices bougent → on sort)
                cpu.clearBreakpoint(a);
                ImGui::PopID();
                break;
            }
            ImGui::SameLine();
            char dis[256]; cpu.disassemble(dis, a);
            ImGui::Text("$%0*X%s  %s", aw, a, symLabel(a).c_str(), dis);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::Separator();

    // --- Watchpoints mémoire : un octet (toute lecture ou écriture) ou une plage
    // typée « LO-HI[:r|w|rw] » (core/WatchSpec.hpp, même saisie que --watch).
    ImGui::Text("Watchpoints (%d)", cpu.watchpointCount() + cpu.watchRangeCount());
    static char wpBuf[40] = "";
    ImGui::SetNextItemWidth(170.0f);
    const bool wpEnter = ImGui::InputTextWithHint("##wpaddr", "addr or lo-hi[:r|w|rw]", wpBuf, sizeof wpBuf,
                                                  ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Hex address: break after any CPU access to that byte.\n"
                          "Range lo-hi (bounds included): break after a read (:r), a write (:w)\n"
                          "or either (:rw, default). Any size, same cost as one byte.");
    ImGui::SameLine();
    if ((ImGui::Button("Add##wp") || wpEnter) && wpBuf[0]) {
        neost::watchspec::Spec s;
        addrTooLong = neost::watchspec::parse(wpBuf, s) ? 0 : 2;
        if (!addrTooLong) {
            // Plage qui reboucle ou sort de l'espace d'adressage : refusée, comme --watch.
            if (s.range && !cpu.setWatchRange(s.lo, s.hi, s.kind)) addrTooLong = 3;
            else if (!s.range) cpu.setWatchpoint(s.lo);
            if (!addrTooLong) wpBuf[0] = '\0';
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear all##wp")) cpu.clearAllWatchpoints();
    if (addrTooLong == 2)
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "Expected addr, lo-hi or lo-hi:r|w|rw (8 hex digits at most).");
    if (addrTooLong == 3)
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "This range wraps around the machine's address space: split it.");
    if (ImGui::BeginChild("##wplist", ImVec2(0, 80), true)) {
        for (int i = 0; i < cpu.watchpointCount(); ++i) {
            uint32_t a = 0;
            if (!cpu.watchpointByIndex(i, a)) continue;
            ImGui::PushID(1000 + i);
            if (ImGui::SmallButton(ICON_FA_TIMES)) { cpu.clearWatchpoint(a); ImGui::PopID(); break; }
            ImGui::SameLine();
            ImGui::Text("$%0*X%s", aw, a, symLabel(a).c_str());
            ImGui::PopID();
        }
        for (int i = 0; i < cpu.watchRangeCount(); ++i) {
            uint32_t lo = 0, hi = 0;
            uint8_t kind = 0;
            if (!cpu.watchRangeByIndex(i, lo, hi, kind)) continue;
            ImGui::PushID(5000 + i);
            if (ImGui::SmallButton(ICON_FA_TIMES "##wrdel")) { cpu.clearWatchRange(lo, hi); ImGui::PopID(); break; }
            ImGui::SameLine();
            // Taille sur 64 bits : 0-FFFFFFFF ferait 2³² octets, « 0 » sur 32 bits.
            ImGui::Text("$%0*X-$%0*X %-2s (%llu bytes)%s", aw, lo, aw, hi, neost::watchspec::kindText(kind),
                        static_cast<unsigned long long>(uint64_t(hi) - lo + 1), symLabel(lo).c_str());
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::Separator();

    // --- Désassemblage (clic sur une ligne = toggle breakpoint) ----------------
    // Autour du PC, ou à partir d'une adresse choisie (saut depuis la carte de
    // chaleur, ou saisie) : « Follow PC » y revient. La lecture passe par
    // Cpu68k::disassemble (peek, sans effet de bord) quelle que soit l'adresse.
    const uint32_t pc = cpu.pc();
    if (A.dbgFollowPc) {
        ImGui::TextDisabled("Disassembly at PC (click = toggle a breakpoint)");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.35f, 1.0f), "Disassembly at $%0*X%s", aw, A.dbgViewAddr,
                           symLabel(A.dbgViewAddr).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Follow PC")) A.dbgFollowPc = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Show the code at the program counter again.");
    }
    static char viewBuf[24] = "";
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::InputTextWithHint("##dasmgoto", "show code at (hex/symbol)", viewBuf, sizeof viewBuf,
                                 ImGuiInputTextFlags_EnterReturnsTrue) && viewBuf[0]) {
        uint32_t a = 0;
        // Symbole chargé d'abord, puis hexadécimal strict (watchspec::parseAddressOrSymbol).
        if (neost::watchspec::parseAddressOrSymbol(
                viewBuf, [&](const std::string& n, uint32_t& o) { return A.symbols.lookup(n, o); }, a)) {
            A.dbgFollowPc = false;
            A.dbgViewAddr = a & machine.bus.addressMask() & ~1u;
            viewBuf[0] = '\0';
        }
    }
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);   // rend le clavier au ST
    if (ImGui::BeginChild("##disasm", ImVec2(0, 0), true)) {
        const uint32_t start = A.dbgFollowPc ? pc : A.dbgViewAddr;
        uint32_t addr = start;
        for (int i = 0; i < 24; ++i) {
            char dis[256];
            int len = cpu.disassemble(dis, addr);
            if (len <= 0) len = 2;
            const bool isPc  = (addr == pc);
            const bool isView = !A.dbgFollowPc && addr == A.dbgViewAddr;
            const bool hasBp = cpu.hasBreakpoint(addr);
            char line[300];
            std::snprintf(line, sizeof line, "%s %s $%0*X%s  %s",
                          hasBp ? ICON_FA_TIMES : "  ", isPc ? ">" : isView ? "*" : " ", aw, addr,
                          symLabel(addr).c_str(), dis);
            const bool colored = hasBp || isPc || isView;
            if (hasBp) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.5f, 0.4f, 1.0f));
            else if (isPc) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 1.0f, 0.5f, 1.0f));
            else if (isView) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.35f, 1.0f));
            ImGui::PushID(int(i));
            if (ImGui::Selectable(line, isPc || isView)) {
                if (hasBp) cpu.clearBreakpoint(addr); else cpu.setBreakpoint(addr);
            }
            ImGui::PopID();
            if (colored) ImGui::PopStyleColor();
            addr += (uint32_t)len;
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

// =============================================================================
//  Explorateur de bitmaps — la mémoire en plans ST, avec la palette courante.
//
//  Modèle : la DebugWindow de l'ASE (adresse de départ, nombre de plans, largeur
//  en octets, palette, zoom, défilement), absente de la machine de développement :
//  conçu ici sur ce cahier des charges. Le décodage vit dans le cœur
//  (core/BitmapView) ; la fenêtre lit la mémoire SANS effet de bord
//  (Bus::peekMapped8 : la RAM telle que la vidéo la voit, puis ROM et cartouche)
//  et pose le résultat dans une texture. Rien n'est écrit dans la machine.
//
//  « Follow screen » recopie à chaque trame la base vidéo, la résolution et la
//  largeur de ligne STE : la vue montre alors la RAM de l'écran, SANS bordure, scroll
//  fin ni changement de palette en cours de trame — la mémoire, pas l'image.
//  Décochée, l'adresse se déplace à la molette (8 lignes, une page avec Maj), aux
//  boutons, ou se saisit.
// =============================================================================
namespace {
struct BitmapExplorerState {
    uint32_t addr = 0;          // adresse de départ (24 bits, 32 sur TT : TT-RAM en $01000000)
    int  planes  = 4;           // 1, 2, 4, 8 ou 16 (true colour du Falcon)
    int  stride  = 160;         // largeur d'une ligne en octets
    int  height  = 200;         // lignes affichées
    int  zoom    = 2;
    int  palette = 0;           // 0 = palette courante, 1 = gris
    bool follow  = true;        // suit la base vidéo et la résolution
    GlScreen tex;
    std::vector<uint8_t>  bytes, valid;
    std::vector<uint32_t> argb;
};
}  // namespace

void drawBitmapExplorer(App& A, Machine& machine) {
    static BitmapExplorerState S;
    // Largeur : jusqu'au plus grand pas du VIDEL (LWD 1023 mots + LOF 511 mots).
    constexpr int kMaxStride = 4096, kMaxHeight = 1024;
    Shifter& sh = machine.shifter;

    ImGui::SetNextWindowSize(ImVec2(560, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(ICON_FA_PALETTE " Bitmap explorer", &A.showBitmap)) { ImGui::End(); return; }

    // --- Suivi de l'écran : base vidéo, plans selon la résolution, ligne STE ------
    // Falcon : la base, la profondeur, le pas et la palette viennent du VIDEL, lus par ses
    // accesseurs sans effet de bord (core/BitmapView, videlBitmapLayout/videlBitmapPalette).
    const bool falcon = machine.machineType() == MachineType::Falcon;
    Videl* videl = falcon ? &machine.bus.videl() : nullptr;
    ImGui::Checkbox("Follow screen", &S.follow);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(falcon ? "Track the VIDEL base address, depth and line width (LWD + LOF).\n"
                                   "Shows the screen RAM - no border, fine scroll or raster."
                                 : "Track the video base address, resolution and STE line width.\n"
                                   "Shows the screen RAM - no border, fine scroll or raster.");
    const bool tt = machine.machineType() == MachineType::Tt;
    if (!tt && !falcon && S.planes == 8) S.planes = 4;
    if (!falcon && S.planes == 16) S.planes = 4;
    if (S.follow && videl) {
        const auto layout = neost::videlBitmapLayout(*videl);
        S.addr   = videl->base() & 0xFFFFFEu;
        S.planes = layout.planes;
        S.stride = layout.strideBytes;
        S.height = std::max(1, layout.height);
    } else if (S.follow) {
        const auto layout = neost::screenBitmapLayout(machine.bus, sh);
        if (layout.planes == 0) {
            ImGui::TextDisabled("Reserved TT video mode");
            ImGui::End();
            return;
        }
        S.addr   = sh.videoBase & 0xFFFFFEu;
        S.planes = layout.planes;
        S.stride = layout.strideBytes;
        S.height = layout.height;
    }

    // --- Géométrie -----------------------------------------------------------
    // Espace d'adresses de la machine : 24 bits, 32 sur TT (la TT-RAM ne s'affiche pas
    // à l'écran — la vidéo ne lit que la ST-RAM — mais s'explore).
    const uint32_t amask = machine.bus.addressMask();
    const int aw = amask > 0xFFFFFFu ? 8 : 6;
    ImGui::BeginDisabled(S.follow);
    ImGui::SetNextItemWidth(140.0f);
    ImGui::InputScalar("Address", ImGuiDataType_U32, &S.addr, nullptr, nullptr, aw == 8 ? "%08X" : "%06X",
                       ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);   // rend le clavier au ST
    ImGui::TextUnformatted("Planes:"); ImGui::SameLine();
    if (ImGui::RadioButton("1 (high)", S.planes == 1))   S.planes = 1;
    ImGui::SameLine();
    if (ImGui::RadioButton("2 (medium)", S.planes == 2)) S.planes = 2;
    ImGui::SameLine();
    if (ImGui::RadioButton("4 (low)", S.planes == 4))    S.planes = 4;
    if (tt || falcon) {
        ImGui::SameLine();
        if (ImGui::RadioButton(tt ? "8 (TT low)" : "8", S.planes == 8)) S.planes = 8;
    }
    if (falcon) {
        ImGui::SameLine();
        if (ImGui::RadioButton("16 (true colour)", S.planes == 16)) S.planes = 16;
    }
    ImGui::SetNextItemWidth(140.0f);
    ImGui::InputInt("Width (bytes)", &S.stride, 2 * S.planes, 16 * S.planes);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    ImGui::SetNextItemWidth(140.0f);
    ImGui::InputInt("Lines", &S.height, 8, 64);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    ImGui::EndDisabled();

    S.planes = neost::bitmapPlanes(S.planes);
    // Bornée aussi en PIXELS : 4096 octets en 1 plan faisaient 32 768 px de large, soit
    // 128 Mio remplis et décodés à chaque trame de l'interface.
    constexpr int kMaxWidthPx = 4096;
    const int strideCap = S.planes == 16 ? kMaxWidthPx * 2 : kMaxWidthPx / 16 * 2 * S.planes;
    S.stride = std::clamp(S.stride, S.planes == 16 ? 2 : 2 * S.planes, std::min(kMaxStride, strideCap));
    S.height = std::clamp(S.height, 1, kMaxHeight);

    ImGui::SetNextItemWidth(140.0f);
    ImGui::BeginDisabled(S.planes == 16);                  // true colour : pas de palette
    ImGui::Combo("Palette", &S.palette, falcon ? "Current (VIDEL)\0Grayscale\0" : "Current (shifter)\0Grayscale\0");
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120.0f);
    ImGui::SliderInt("Zoom", &S.zoom, 1, 8, "x%d");

    // --- Défilement de l'adresse : boutons ; la molette agit sur l'image ------
    const int page = S.stride * S.height;
    ImGui::BeginDisabled(S.follow);
    ImGui::TextUnformatted("Scroll:");
    auto nudge = [&](const char* label, int delta) {
        ImGui::SameLine();
        if (ImGui::Button(label)) S.addr = uint32_t(std::clamp<int64_t>(int64_t(S.addr) + delta, 0, int64_t(amask)));
    };
    nudge("-page", -page); nudge("-line", -S.stride); nudge("-word", -2);
    nudge("+word", 2);     nudge("+line", S.stride);  nudge("+page", page);
    ImGui::EndDisabled();
    S.addr &= amask;

    // --- Lecture sans effet de bord, puis décodage dans le cœur ---------------
    neost::BitmapLayout lay;
    lay.planes = S.planes; lay.strideBytes = S.stride; lay.height = S.height;
    const int w = neost::bitmapWidthPx(lay);
    const std::size_t n = neost::bitmapBytes(lay);
    S.bytes.assign(n, 0);
    S.valid.assign(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        const uint32_t a = (S.addr + uint32_t(i)) & amask;
        uint8_t v = 0;
        if (machine.bus.peekMapped8(a, v)) { S.bytes[i] = v; S.valid[i] = 1; }
    }
    uint32_t pal[256];
    std::fill(std::begin(pal), std::end(pal), 0xFF000000u);
    const unsigned ttResolution = (machine.bus.ttVideoMode() >> 8) & 7u;
    if (S.planes == 16) { /* true colour : décodé sans palette */ }
    else if (S.palette == 1) neost::bitmapGrayPalette(S.planes, pal);
    else if (videl) neost::videlBitmapPalette(*videl, S.planes, pal);
    else if (tt) neost::ttBitmapPalette(machine.bus, ttResolution, S.planes, pal);
    else neost::bitmapPalette(sh.palette.data(), S.planes, sh.mode == Shifter::Mode::High,
                              false, pal);
    const bool hold = S.follow && tt && ttResolution != 6 && (machine.bus.ttVideoMode() & 0x8000);
    S.argb.assign(std::size_t(w) * std::size_t(S.height), 0xFF000000u);
    // Trou du plan mémoire (banque vide, MMIO) : une teinte sombre distincte du noir.
    neost::decodeBitmap(lay, S.bytes.data(), S.valid.data(), pal, 0xFF402040u, S.argb.data(), hold);

    const uint32_t endAddr = (S.addr + uint32_t(n) - 1u) & amask;
    ImGui::Text("$%0*X-$%0*X  %d x %d px", aw, unsigned(S.addr), aw, unsigned(endAddr), w, S.height);

    // --- Palette appliquée (pastilles) ----------------------------------------
    const int colors = S.planes == 16 ? 0 : 1 << S.planes;
    if (S.planes == 16) ImGui::TextDisabled("True colour: RRRRRGGGGGGBBBBB words, no palette");
    for (int i = 0; i < colors; ++i) {
        const uint32_t c = pal[i];
        const ImVec4 col(float((c >> 16) & 0xFF) / 255.0f, float((c >> 8) & 0xFF) / 255.0f,
                         float(c & 0xFF) / 255.0f, 1.0f);
        if (i % 16) ImGui::SameLine(0.0f, 2.0f);
        ImGui::PushID(i);
        ImGui::ColorButton("##pal", col, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder,
                           ImVec2(16.0f, 16.0f));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Color %d = #%06X", i, unsigned(c & 0xFFFFFFu));
        ImGui::PopID();
    }

    if (w <= 0) { ImGui::TextDisabled("Width too small for %d planes.", S.planes); ImGui::End(); return; }
    if (S.tex.tex == 0) S.tex.init();
    S.tex.update(S.argb.data(), w, S.height);

    // --- Image : enfant défilant (barres dès que le zoom dépasse la fenêtre) ----
    // Hors suivi, la molette déplace l'ADRESSE : l'enfant ne doit pas la consommer.
    ImGui::BeginChild("##bitmap", ImVec2(0, 0), true,
                      ImGuiWindowFlags_HorizontalScrollbar
                      | (S.follow ? 0 : ImGuiWindowFlags_NoScrollWithMouse));
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Image((ImTextureID)(intptr_t)S.tex.tex, ImVec2(float(w * S.zoom), float(S.height * S.zoom)));
    if (ImGui::IsItemHovered()) {
        const ImVec2 m = ImGui::GetMousePos();
        const int x = int((m.x - origin.x) / float(S.zoom));
        const int y = int((m.y - origin.y) / float(S.zoom));
        if (x >= 0 && x < w && y >= 0 && y < S.height) {
            const std::size_t off = std::size_t(y) * std::size_t(S.stride)
                                  + (S.planes == 16 ? std::size_t(2 * x) : std::size_t((x >> 4) * 2 * S.planes));
            const unsigned group = (S.addr + unsigned(off)) & amask;
            const unsigned value = neost::bitmapPixelIndex(S.bytes.data() + std::size_t(y) * std::size_t(S.stride),
                                                           S.planes, x);
            if (S.valid[off] && S.planes == 16)
                ImGui::SetTooltip("x %d  y %d\nword $%0*X\nRGB565 $%04X", x, y, aw, group, value);
            else if (S.valid[off])
                ImGui::SetTooltip("x %d  y %d\nword group $%0*X\ncolor %u", x, y, aw, group, value);
            else
                ImGui::SetTooltip("x %d  y %d\n$%0*X: unmapped", x, y, aw, group);
        }
        // Molette : 8 lignes, une page avec Maj. Seulement hors suivi de l'écran.
        const float wheel = ImGui::GetIO().MouseWheel;
        if (!S.follow && wheel != 0.0f) {
            const int step = ImGui::GetIO().KeyShift ? page : 8 * S.stride;
            S.addr = uint32_t(std::clamp<int64_t>(int64_t(S.addr) - int64_t(wheel) * step, 0, int64_t(amask)));
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
