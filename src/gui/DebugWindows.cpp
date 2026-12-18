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
#include <functional>
#include <utility>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"

#include "core/HeatMapView.hpp"
#include "core/WatchSpec.hpp"
#include "core/MemorySearch.hpp"
#include "core/BitmapView.hpp"
#include "core/DebugReport.hpp"
#include "core/DisasmNav.hpp"
#include "core/DebugExpr.hpp"
#include "core/M68kAsm.hpp"
#include "core/PaintModel.hpp"
#include "core/M68kOperand.hpp"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/DebuggerKeys.hpp"
#include "gui/JoyMap.hpp"
#include "gui/PaintEditor.hpp"
#include "gui/StScreenView.hpp"
#include "gui/Theme.hpp"
#include "gui/UiCommon.hpp"
#include "io/JoystickInput.hpp"
#include "util/Log.hpp"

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

bool writeDebugBytes(App& A, Machine& m, uint32_t addr, const std::vector<uint8_t>& bytes, std::string& why) {
    const uint32_t mask = m.bus.addressMask();
    const int digits = mask > 0xFFFFFFu ? 8 : 6;
    // Tout ou rien : un seul octet hors RAM et rien n'est écrit.
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const uint32_t a = (addr + uint32_t(i)) & mask;
        if (!m.bus.ramAt(a)) {
            char msg[128];
            std::snprintf(msg, sizeof msg, "$%0*X is not RAM (ROM, cartridge, I/O or unmapped): nothing written",
                          digits, a);
            why = msg;
            if (neost::log::verbose()) std::fprintf(stderr, "[debugger] write refused: %s\n", msg);
            return false;
        }
    }
    neost::paint::BusMemory mem(m.bus, &m.cpu);         // Bus::pokeRam8, caches vidés une fois
    for (std::size_t i = 0; i < bytes.size(); ++i) mem.write((addr + uint32_t(i)) & mask, bytes[i]);
    // Le CPU a déjà prélu l'instruction du PC (IRD, IRC) : relue si elle vient de changer.
    const uint32_t pc = m.cpu.pc();
    if (addr < pc + 4 && addr + uint32_t(bytes.size()) > pc) m.cpu.debugSetPc(pc);
    A.dbg.memo.clear();                                  // le listing redécode ce qui a changé
    if (neost::log::verbose())
        std::fprintf(stderr, "[debugger] wrote %zu byte(s) at $%0*X\n", bytes.size(), digits, addr & mask);
    return true;
}

neost::dbgexpr::Context debugExprContext(App& A, Machine& m) {
    neost::dbgexpr::Context c;
    Cpu68k& cpu = m.cpu;
    c.reg = [&cpu](const std::string& n, uint32_t& v) {
        const int i = neost::dbgexpr::registerIndex(n);
        if (i < 0) return false;
        v = i < 16 ? cpu.reg(i) : i == 16 ? cpu.pc() : i == 17 ? cpu.sr() : i == 18 ? cpu.usp() : cpu.ssp();
        return true;
    };
    c.symbol = [&A](const std::string& n, uint32_t& v) { return A.symbols.lookup(n, v); };
    Bus& bus = m.bus;
    c.readLong = [&bus](uint32_t a, uint32_t& v) {
        v = 0;
        for (uint32_t i = 0; i < 4; ++i) {
            uint8_t b = 0;
            if (!bus.peekMapped8(a + i, b)) return false;
            v = (v << 8) | b;
        }
        return true;
    };
    return c;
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
    // Lecture sans effet de bord : la RAM vue par la MMU, la ROM, la cartouche, la
    // TT-RAM et registres DFB lisibles par peek. Les trous interrompent la recherche.
    // $0-$7 : le CPU y lit les vecteurs reset de la ROM (Bus::peek8, cf. read8Slow).
    auto peekCpu = [&](uint32_t a, uint8_t& v) {
        if (!bus.peekMapped8(a, v)) return false;
        if (a < 8) v = bus.peek8(a);
        return true;
    };
    // Recherche bornée à un Mio de positions par clic, même sur le TT.
    static char query[192] = "";
    static bool hex = true;
    static uint64_t next = 0;
    static std::string status;
    const bool reset = jump || ImGui::IsItemEdited() || base != A.hexBase;
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14);
    const bool enter = ImGui::InputTextWithHint("##memfind", hex ? "4E 75 or 6? ??" : "Text (exact bytes)",
                                               query, sizeof query, ImGuiInputTextFlags_EnterReturnsTrue);
    const bool edited = ImGui::IsItemEdited();
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    ImGui::SameLine();
    if (ImGui::Checkbox("Hex", &hex) || reset || edited) {
        if (!jump && !status.empty()) A.hexMarkLen = 0;
        status.clear();
    }
    ImGui::SameLine();
    const uint64_t limit = uint64_t(mask) + 1;
    const bool atEnd = !status.empty() && next >= limit;
    if (ImGui::Button(status.empty() ? "Find" : atEnd ? "From start" : "Find next") || enter) {
        const auto pattern = neost::MemoryPattern::parse(query, hex);
        if (!pattern) {
            status.clear();
            ImGui::OpenPopup("Invalid pattern");
        } else {
            const uint64_t start = status.empty() ? (base & mask) : atEnd ? 0 : next;
            const uint64_t stop = std::min(limit, start + (1u << 20));
            const auto hit = pattern->find(start, std::min(limit, stop + pattern->size - 1), peekCpu);
            char message[80];
            if (hit) {
                A.hexMark = *hit;
                A.hexMarkLen = pattern->size;
                base = *hit - std::min(*hit, 4 * kRowBytes);
                next = uint64_t(*hit) + 1;
                std::snprintf(message, sizeof message, "Found at $%0*X", digits, *hit);
            } else {
                A.hexMarkLen = 0;
                next = stop;
                std::snprintf(message, sizeof message, "No match from $%0*X through $%0*X",
                              digits, uint32_t(start), digits, uint32_t(stop - 1));
            }
            status = message;
        }
    }
    theme::tooltip("Search up to 1 MiB from the base address. Use ? for any hex digit. Up to 64 bytes.");
    if (ImGui::BeginPopup("Invalid pattern")) {
        ImGui::TextUnformatted(hex ? "Enter 1-64 hex pairs, e.g. 4E ?? 60." : "Enter 1-64 bytes of text.");
        ImGui::EndPopup();
    }
    if (!status.empty()) ImGui::TextUnformatted(status.c_str());
    else if (A.hexMarkLen) ImGui::TextDisabled("Marked $%0*X", digits, A.hexMark);
    // Molette sur la fenêtre : trois lignes par cran.
    // Les petits deltas d'un trackpad s'accumulent : tronqués un à un, ils ne
    // faisaient jamais bouger la vue (hv::wheelRows).
    static float wheelRest = 0.0f;
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::GetIO().MouseWheel != 0.0f) {
        const int64_t d = -neost::heatview::wheelRows(ImGui::GetIO().MouseWheel * 3.0f, wheelRest) * int64_t(kRowBytes);
        if (d && !status.empty()) {
            status.clear();
            A.hexMarkLen = 0;
        }
        base = uint32_t(std::clamp<int64_t>(int64_t(base) + d, 0, int64_t(mask)));
    }
    // Borne haute : la dernière ligne ne déborde pas de l'espace d'adresses.
    base &= ~(kRowBytes - 1);
    base = std::min(base & mask, (mask - (page - 1)) & ~(kRowBytes - 1));
    A.hexBase = base;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    static uint32_t byteMenuAddr = 0;
    static bool editByteReq = false;
    // Édition sur place : machine à l'arrêt seulement ; un clic sur un octet (colonne
    // hexadécimale ou ASCII) ouvre la saisie, Entrée sur l'octet choisi aussi. Entrée valide
    // et passe à l'octet suivant, Échap annule. Écriture en RAM seule (writeDebugBytes).
    App::MemEditUi& E = A.hexEdit;
    const bool canEdit = A.dbgPaused && A.machine;
    if (!canEdit) E.active = false;
    const bool winFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    if (canEdit && winFocused && E.hasCursor) ImGui::SetNextFrameWantCaptureKeyboard(true);
    auto beginEdit = [&](uint32_t a, bool ascii) {
        uint8_t v = 0;
        E.active = true;
        E.ascii = ascii;
        E.addr = a & mask;
        E.hasCursor = true;
        E.cursor = E.addr;
        E.focusReq = true;
        if (neost::log::verbose()) std::fprintf(stderr, "[debugger] edit byte $%0*X%s\n", digits, E.addr, ascii ? " (ASCII)" : "");
        const bool ok = peekCpu(E.addr, v);
        if (ascii) std::snprintf(E.buf, sizeof E.buf, "%c", ok && v >= 0x20 && v < 0x7F ? char(v) : '\0');
        else if (ok) std::snprintf(E.buf, sizeof E.buf, "%02X", v);
        else E.buf[0] = '\0';
    };
    if (canEdit && !E.active && winFocused && E.hasCursor && !ImGui::GetIO().WantTextInput
        && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)))
        beginEdit(E.cursor, false);
    // L'octet en saisie reste visible : la vue suit quand Entrée passe à la ligne suivante.
    if (E.active && (E.addr < base || E.addr >= base + page)) {
        base = std::min(E.addr & ~(kRowBytes - 1), (mask - (page - 1)) & ~(kRowBytes - 1));
        A.hexBase = base;
    }
    ImGui::PushFont(A.monoFont, 0.0f);
    const float cw = ImGui::CalcTextSize("0").x, lineH = ImGui::GetTextLineHeight();
    const float rowStep = ImGui::GetTextLineHeightWithSpacing();
    const int hexFrom = digits + 1, asciiFrom = hexFrom + int(kRowBytes) * 3 + 2;
    bool committed = false;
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
            dl->AddRectFilled(ImVec2(at.x + x0 + 2.0f, at.y), ImVec2(at.x + x1 + 2.0f, at.y + lineH),
                              IM_COL32(150, 120, 20, 200), 2.0f);
        }
        if (E.hasCursor && E.cursor - addr < kRowBytes && !E.active) {
            // Octet choisi : un cadre sous ses deux chiffres et son caractère.
            const int c = int(E.cursor - addr);
            const ImU32 col = ImGui::GetColorU32(theme::palette().accent);
            const float hx = at.x + cw * float(hexFrom + 3 * c + 1), ax = at.x + cw * float(asciiFrom + c);
            dl->AddRect(ImVec2(hx - 1, at.y), ImVec2(hx + 2 * cw + 1, at.y + lineH), col, 2.0f);
            dl->AddRect(ImVec2(ax - 1, at.y), ImVec2(ax + cw + 1, at.y + lineH), col, 2.0f);
        }
        ImGui::TextUnformatted(line);
        const ImVec2 next = ImGui::GetCursorScreenPos();
        // Une cellule cliquable par octet (hexadécimal puis ASCII) : clic gauche = saisie,
        // clic droit = menu commun du débogueur. Libellés « ##hxL_C » et « ##asL_C » (harnais).
        for (uint32_t col = 0; col < kRowBytes; ++col) {
            for (int part = 0; part < 2; ++part) {
                const float x = part ? at.x + cw * float(asciiFrom + int(col)) : at.x + cw * float(hexFrom + 3 * int(col) + 1);
                const float w = part ? cw : cw * 2;
                char id[24];
                std::snprintf(id, sizeof id, part ? "##as%u_%u" : "##hx%u_%u", row, col);
                ImGui::SetCursorScreenPos(ImVec2(x, at.y));
                ImGui::InvisibleButton(id, ImVec2(w, lineH));
                const uint32_t a = (addr + col) & mask;
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    E.hasCursor = true;
                    E.cursor = a;
                    if (canEdit) beginEdit(a, part == 1);
                    else E.active = false;
                }
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && A.machine) {
                    byteMenuAddr = a;
                    ImGui::OpenPopup("hexbyte");
                }
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_DelayNormal))
                    ImGui::SetTooltip(canEdit ? "$%0*X: click to edit (Enter writes, Esc cancels)"
                                              : "$%0*X: pause the machine to edit", digits, a);
            }
        }
        // Saisie ouverte sur un octet de cette ligne : un champ posé sur la cellule.
        if (E.active && E.addr - addr < kRowBytes) {
            const int c = int(E.addr - addr);
            const float x = E.ascii ? at.x + cw * float(asciiFrom + c) : at.x + cw * float(hexFrom + 3 * c + 1);
            const float w = E.ascii ? cw + 4 : cw * 2 + 4;
            dl->AddRectFilled(ImVec2(x - 2, at.y), ImVec2(x + w, at.y + lineH), ImGui::GetColorU32(ImGuiCol_WindowBg));
            ImGui::SetCursorScreenPos(ImVec2(x - 2, at.y));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 0));
            ImGui::SetNextItemWidth(w);
            if (std::exchange(E.focusReq, false)) ImGui::SetKeyboardFocusHere();
            const ImGuiInputTextFlags f = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll
                                        | (E.ascii ? 0 : ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_CharsUppercase);
            const bool enter = ImGui::InputText("##hexedit", E.buf, E.ascii ? 2 : 3, f);
            ImGui::PopStyleVar();
            if (enter) {
                committed = true;
                if (neost::log::verbose()) std::fprintf(stderr, "[debugger] edit enter '%s'\n", E.buf);
                uint32_t v = 0;
                const bool parsed = E.ascii ? (E.buf[0] != '\0' && (v = uint8_t(E.buf[0]), true))
                                            : neost::watchspec::parseHex(E.buf, v);
                std::string why;
                if (!parsed) {
                    E.status = E.ascii ? "Type one character" : "Type one or two hex digits";
                    E.statusError = true;
                    E.focusReq = true;
                } else if (writeDebugBytes(A, *A.machine, E.addr, {uint8_t(v)}, why)) {
                    char msg[64];
                    std::snprintf(msg, sizeof msg, "Wrote $%02X at $%0*X", v, digits, E.addr);
                    E.status = msg;
                    E.statusError = false;
                    beginEdit(E.addr + 1, E.ascii);            // et l'octet suivant
                } else {
                    E.status = why;
                    E.statusError = true;
                    E.active = false;
                }
            } else if (ImGui::IsItemDeactivated() && !E.focusReq) {
                E.active = false;                              // Échap, ou clic ailleurs
                ImGui::SetWindowFocus(nullptr);
            }
        }
        ImGui::SetCursorScreenPos(ImVec2(at.x, std::max(next.y, at.y + rowStep)));
    }
    ImGui::Dummy(ImVec2(0, 0));
    (void)committed;
    ImGui::PopFont();
    if (ImGui::BeginPopup("hexbyte")) {
        ImGui::TextDisabled("$%0*X", digits, byteMenuAddr);
        ImGui::Separator();
        breakMenu(A, *A.machine, byteMenuAddr, 1, false);
        if (ImGui::BeginMenu("Word, long")) {
            if (ImGui::MenuItem("Add the word to Watch"))
                { char e[16]; std::snprintf(e, sizeof e, "$%0*X", digits, byteMenuAddr & ~1u);
                  A.watches.add(e, neost::watchlist::Format::Word); A.showWatch = true; }
            if (ImGui::MenuItem("Add the long to Watch"))
                { char e[16]; std::snprintf(e, sizeof e, "$%0*X", digits, byteMenuAddr & ~1u);
                  A.watches.add(e, neost::watchlist::Format::Long); A.showWatch = true; }
            if (ImGui::MenuItem("Break on write of the word"))
                A.breaks.add(A.machine->cpu, neost::breaklist::Kind::Write, byteMenuAddr & ~1u, (byteMenuAddr & ~1u) + 1);
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Show in the listing")) requestDisassembly(A, byteMenuAddr);
        if (ImGui::MenuItem("Edit this byte", "Enter", false, A.dbgPaused)) {
            A.hexEdit.hasCursor = true;
            A.hexEdit.cursor = byteMenuAddr;
            A.hexEdit.active = false;
            editByteReq = true;
        }
        ImGui::EndPopup();
    }
    if (editByteReq) {
        editByteReq = false;
        beginEdit(byteMenuAddr, false);
    }
    if (!E.status.empty())
        ImGui::TextColored(E.statusError ? theme::palette().danger : theme::palette().dim, "%s", E.status.c_str());
    else if (!canEdit)
        ImGui::TextDisabled("Pause the machine to edit memory.");
    ImGui::End();
}

// Registres en chasse fixe ; à l'arrêt, ceux que le dernier pas a changés sont en couleur.
// À l'arrêt, double-clic (ou Entrée sur la valeur choisie) : saisie d'une valeur ou d'une
// expression (core/DebugExpr : « a0+$10 », un symbole, « [sp] »), Entrée écrit, Échap annule.
// Index : 0-15 D0-A7, 16 PC, 17 SR, 18 USP, 19 SSP.
static void drawRegisters(App& A, Cpu68k& cpu) {
    static uint32_t before[20] = {}, now[20] = {};
    static int editing = -1;                       // registre en saisie, -1 aucun
    static char editBuf[64] = "";
    static std::string editError;
    static bool editFocus = false;
    static ImGuiID editWin = 0;                    // fenêtre de la saisie (CPU ou débogueur)
    const ImGuiID thisWin = ImGui::GetCurrentWindow()->ID;
    uint32_t v[20];
    for (int i = 0; i < 16; ++i) v[i] = cpu.reg(i);
    v[16] = cpu.pc();
    v[17] = cpu.sr();
    v[18] = cpu.usp();
    v[19] = cpu.ssp();
    if (std::memcmp(v, now, sizeof v)) { std::memcpy(before, now, sizeof now); std::memcpy(now, v, sizeof v); }
    static constexpr const char* kNames[20] = {"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7",
                                               "A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7",
                                               "PC", "SR", "USP", "SSP"};
    const bool canEdit = A.dbgPaused && A.machine && !cpu.halted();
    if (!canEdit) editing = -1;
    auto commit = [&](int i) {
        uint32_t value = 0;
        if (!neost::dbgexpr::eval(editBuf, debugExprContext(A, *A.machine), value, &editError)) return false;
        if (i < 16) cpu.setReg(i, value);
        else if (i == 16) cpu.debugSetPc(value);
        else if (i == 17) cpu.setSr(uint16_t(value));
        else if (i == 18) cpu.setUsp(value);
        else cpu.setSsp(value);
        if (i == 16) {                                 // le listing suit le nouveau PC
            A.dbgFollowPc = true;
            A.dbg.centerReq = true;
        }
        if (neost::log::verbose())
            std::fprintf(stderr, "[debugger] set %s=$%08X\n", kNames[i], value);
        return true;
    };
    auto show = [&](const char* name, int i, int digits) {
        ImGui::TextDisabled("%s", name);
        ImGui::SameLine();
        ImGui::PushID(i);
        if (editing == i && editWin == thisWin) {
            ImGui::SetNextItemWidth(ImGui::CalcTextSize("00000000").x + 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 0));
            if (std::exchange(editFocus, false)) ImGui::SetKeyboardFocusHere();
            const bool enter = ImGui::InputText("##regedit", editBuf, sizeof editBuf,
                                                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            ImGui::PopStyleVar();
            if (enter) {
                if (commit(i)) { editing = -1; editError.clear(); ImGui::SetWindowFocus(nullptr); }
                else editFocus = true;
            } else if (ImGui::IsItemDeactivated() && !editFocus) {
                editing = -1;
                editError.clear();
                ImGui::SetWindowFocus(nullptr);
            }
            if (!editError.empty() && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", editError.c_str());
        } else {
            char text[24];
            std::snprintf(text, sizeof text, "%0*X##r%s", digits, now[i], name);
            const bool changed = A.dbgPaused && now[i] != before[i];
            if (changed) ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().warn);
            const ImVec2 sz(ImGui::CalcTextSize("0").x * float(digits), 0.0f);
            if (ImGui::Selectable(text, false, ImGuiSelectableFlags_AllowDoubleClick, sz)
                && (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) || !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                && canEdit) {
                // Double-clic, ou Entrée (navigation clavier) sur la valeur.
                editing = i;
                editWin = thisWin;
                editFocus = true;
                editError.clear();
                std::snprintf(editBuf, sizeof editBuf, "%0*X", digits, now[i]);
            }
            if (changed) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip(canEdit ? "%s: double-click to edit (a value, a symbol or an expression such as a0+$10)"
                                          : "%s: pause the machine to edit", name);
        }
        ImGui::PopID();
    };
    ImGui::PushFont(A.monoFont, 0.0f);
    show("PC", 16, 8);
    ImGui::SameLine();
    show("  SR", 17, 4);
    // SR décodé : mode, masque d'interruption, drapeaux.
    const uint32_t sr = v[17];
    ImGui::Text("%s  IPL %u ", sr & 0x2000 ? "supervisor" : "user", (sr >> 8) & 7u);
    static constexpr char kFlags[] = "XNZVC";
    for (int i = 0; i < 5; ++i) {
        ImGui::SameLine();
        ImGui::TextColored(sr >> (4 - i) & 1 ? theme::palette().accent : theme::palette().dim, "%c", kFlags[i]);
    }
    for (int i = 0; i < 8; ++i) {
        char name[4];
        std::snprintf(name, sizeof name, "D%d", i);
        show(name, i, 8);
        ImGui::SameLine();
        std::snprintf(name, sizeof name, "A%d", i);
        ImGui::TextUnformatted(" ");
        ImGui::SameLine();
        show(name, i + 8, 8);
    }
    show("USP", 18, 8);
    ImGui::SameLine();
    show("SSP", 19, 8);
    if (editing >= 0 && editWin == thisWin && !editError.empty()) ImGui::TextColored(theme::palette().danger, "%s", editError.c_str());
    ImGui::PopFont();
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
        ImGui::TextColored(theme::palette().danger,
                           ICON_FA_WARNING " CPU HALTED - double bus/address error");
        if (f.valid)
            ImGui::TextColored(theme::palette().warn,
                               "last fault: %s at $%08X, PC=$%06X (vector %d)",
                               f.write ? "writing" : "reading", f.addr, f.pc, f.vector);
        ImGui::TextDisabled("Frozen until reset. Check the machine profile first"
                            " (some demos halt on Mega ST/STE - faithfully).");
        ImGui::Separator();
    }
    drawRegisters(A, cpu);
    // 68030 (TT, Falcon) : piles, registres de contrôle (MOVEC), PMMU et coprocesseur. Le
    // texte est celui de --inspect-at du headless (core/DebugReport), lu sans effet de bord.
    const Cpu68k::Regs030 r = cpu.regs030();
    if (r.cpu030) {
        ImGui::Separator();
        ImGui::PushFont(A.monoFont, 0.0f);
        ImGui::Text("USP=%08X  ISP=%08X  MSP=%08X", r.usp, r.isp, r.msp);
        ImGui::Text("VBR=%08X  SFC=%u  DFC=%u", r.vbr, r.sfc, r.dfc);
        ImGui::Text("CACR=%08X  CAAR=%08X", r.cacr, r.caar);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("CACR: I-cache %s, D-cache %s", (r.cacr & 1) ? "on" : "off", (r.cacr & 0x100) ? "on" : "off");
        ImGui::PopFont();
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
    if (active) ImGui::PushStyleColor(ImGuiCol_PlotHistogram, theme::palette().ok);
    char buf[32]; std::snprintf(buf, sizeof buf, "%+.2f", v);
    ImGui::ProgressBar(frac, ImVec2(140.0f, 0.0f), buf);
    if (active) ImGui::PopStyleColor();
    ImGui::SameLine(); ImGui::TextUnformatted(label);
}

void drawJoyDirLed(const char* label, bool on) {
    const ImVec4 col = on ? theme::palette().ok : theme::palette().ledOff;
    ImGui::TextColored(col, "%s", label);
    ImGui::SameLine();
}

// Un joystick d'Atari vu de dessus : le manche penche, le bouton s'allume.
static void drawStick(uint8_t v, float size) {
    const theme::Palette& p = theme::palette();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* d = ImGui::GetWindowDrawList();
    const ImVec2 end(at.x + size, at.y + size), mid(at.x + size * 0.5f, at.y + size * 0.56f);
    d->AddRectFilled(at, end, ImGui::GetColorU32(ImGuiCol_FrameBg), size * 0.12f);
    d->AddRect(at, end, ImGui::GetColorU32(p.line), size * 0.12f);
    const float lean = size * 0.17f;
    const float dx = float(bool(v & stjoy::RIGHT)) - float(bool(v & stjoy::LEFT)), dy = float(bool(v & stjoy::DOWN)) - float(bool(v & stjoy::UP));
    const float k = dx != 0.0f && dy != 0.0f ? 0.72f : 1.0f;
    const ImVec2 tip(mid.x + dx * lean * k, mid.y + dy * lean * k);
    d->AddCircleFilled(mid, size * 0.27f, ImGui::GetColorU32(ImGuiCol_WindowBg));
    d->AddLine(mid, tip, ImGui::GetColorU32(p.dim), size * 0.11f);
    d->AddCircleFilled(tip, size * 0.13f, ImGui::GetColorU32(v & 0x0F ? p.accent : p.text));
    d->AddCircleFilled(ImVec2(at.x + size * 0.17f, at.y + size * 0.17f), size * 0.085f, ImGui::GetColorU32(v & stjoy::FIRE ? p.danger : p.ledOff));
    ImGui::Dummy(ImVec2(size, size));
}

// Une manette vient-elle d'être pressée ? Son numéro, ou -1. Les boutons déjà tenus à l'ouverture ne comptent pas.
static int padJustPressed(bool restart) {
    static uint32_t held[GLFW_JOYSTICK_LAST + 1] = {};
    int found = -1;
    for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
        int n = 0;
        const unsigned char* b = glfwJoystickPresent(jid) ? glfwGetJoystickButtons(jid, &n) : nullptr;
        uint32_t now = 0;
        for (int i = 0; b && i < n && i < 32; ++i) if (b[i]) now |= 1u << i;
        if (!restart && found < 0 && (now & ~held[jid])) found = jid;
        held[jid] = now;
    }
    return found;
}

void drawJoystickWindow(App& A, GLFWwindow* win, uint8_t lastJoy0, uint8_t lastJoy1) {
    if (!ImGui::Begin("Joystick", &A.showJoy)) { A.joyListen = -1; ImGui::End(); return; }

    // Les deux ports, tels que le ST les reçoit, et qui les tient.
    int8_t roles[GLFW_JOYSTICK_LAST + 1], assigned[GLFW_JOYSTICK_LAST + 1];
    joyResolveRoles(A, roles);
    stjoy::resolveAssign(roles, assigned, A.port0Auto);
    if (A.joyListen >= 0) {
        const int jid = padJustPressed(false);
        if (jid >= 0) {
            const int8_t role = A.joyListen ? stjoy::ROLE_PORT1 : stjoy::ROLE_PORT0;
            for (auto it = A.joyRoleByGuid.begin(); it != A.joyRoleByGuid.end();)      // une seule manette par port
                it = it->second == role ? A.joyRoleByGuid.erase(it) : std::next(it);
            A.joyRoleByGuid[joyGuid(jid)] = role;
            A.joyCfgDirty = true;
            A.joyListen = -1;
        } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) A.joyListen = -1;
    }
    const float em = ImGui::GetFontSize(), size = em * 6.0f;
    for (const int port : {1, 0}) {
        ImGui::PushID(port);
        drawStick(port ? lastJoy1 : lastJoy0, size);
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextUnformatted(port ? "Port 1, where games expect the joystick" : "Port 0, shared with the mouse");
        std::string who;
        for (int jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid)
            if (glfwJoystickPresent(jid) && assigned[jid] == port) {
                const char* name = glfwGetGamepadName(jid);
                if (!name) name = glfwGetJoystickName(jid);
                who += (who.empty() ? "" : ", ") + std::string(name ? name : "unnamed pad");
            }
        if (A.kbdJoy && A.kbdJoyPort == port) who += (who.empty() ? "" : ", ") + std::string("keyboard: arrows and right Alt");
        if (who.empty()) ImGui::TextDisabled("Nothing plugged in");
        else             ImGui::TextUnformatted(who.c_str());
        if (A.joyListen == port) {
            ImGui::TextColored(theme::palette().accent, "Press any button on the pad...");
            ImGui::SameLine();
            if (ImGui::SmallButton("Cancel")) A.joyListen = -1;
        } else if (ImGui::SmallButton(port ? "Choose a pad for port 1" : "Choose a pad for port 0")) {
            A.joyListen = port;
            padJustPressed(true);
        }
        ImGui::EndGroup();
        ImGui::PopID();
    }
    if (!A.joyRoleByGuid.empty()) {
        if (ImGui::SmallButton("Forget these choices")) { A.joyRoleByGuid.clear(); A.joyCfgDirty = true; }
        theme::tooltip("Back to automatic: the first pad takes port 1");
    }
    ImGui::Separator();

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

    if (!ImGui::CollapsingHeader("Details of each pad")) { ImGui::End(); return; }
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
    const int8_t* joyAssign = assigned;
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
            ImGui::TextColored(theme::palette().info, "  recognized as a gamepad (SDL mapping)");
            ImGui::Indent(8.0f);
            drawJoystickAxisBar("LX", gs.axes[GLFW_GAMEPAD_AXIS_LEFT_X],  A.joyDeadzone);
            drawJoystickAxisBar("LY", gs.axes[GLFW_GAMEPAD_AXIS_LEFT_Y],  A.joyDeadzone);
            drawJoystickAxisBar("RX", gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_X], A.joyDeadzone);
            drawJoystickAxisBar("RY", gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y], A.joyDeadzone);
            ImGui::Unindent(8.0f);
        } else {
            ImGui::TextColored(theme::palette().warn, "  NOT recognized as a gamepad → raw read");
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
            ImGui::TextColored(theme::palette().warn,
                               "  stuck-input filter: jammed digital bits ignored ($%02X)",
                               uint8_t((dg & ~fin) & ~an));
        ImGui::Text("  → ST byte sent: $%02X", fin);
        ImGui::Separator();
    }
    if (nPresent == 0) ImGui::TextDisabled("No pad detected. (Keyboard: enable the emulation above.)");
    (void)win;
    ImGui::End();
}

// =============================================================================
//  Fenêtre « Débogueur » : transport, listing, registres, faisceau, cycles, et sous le
//  listing un outil à la fois (points d'arrêt, surveillances, symboles). Le moteur des
//  points d'arrêt vit dans Cpu68k ; le gel (A.dbgPaused) et les pas (dbgStep*) sont
//  traités par la boucle principale (AppLoop.cpp) ; ici on affiche et on pilote.
//
//  Listing (core/DisasmNav) : `A.dbg.view` garde la première ligne, la ligne choisie
//  (curseur) et le nombre de lignes visibles. À chaque arrêt — point d'arrêt,
//  surveillance, pause, fin de pas — la ligne du PC est choisie et CENTRÉE : on la
//  cherche toujours au même endroit, du code au-dessus. La molette, les flèches, Page
//  Haut/Bas et « Go to » regardent ailleurs (A.dbgFollowPc faux) jusqu'au prochain
//  arrêt ou à Tab. Remonter ne tombe jamais au milieu de l'instruction affichée
//  dessous (cf. DisasmNav.hpp).
//
//  Clavier : seulement quand la fenêtre a le focus (gui/DebuggerKeys.hpp). Elle demande
//  alors tout le clavier (SetNextFrameWantCaptureKeyboard, lu par InputCallbacks onKey) :
//  aucune touche ne part à l'Atari. À un arrêt elle prend le focus si l'utilisateur
//  n'est pas dans une autre fenêtre (l'éditeur de dessin met lui aussi en pause), et
//  toujours sur un point d'arrêt ; quand la machine repart, elle le rend à l'écran.
// =============================================================================
// Adresse hexadécimale saisie → valeur 32 bits. Analyse STRICTE (watchspec::parseHex) :
// toute la saisie doit être hexadécimale, 8 chiffres au plus. strtoul lisait le préfixe
// hexadécimal d'un mot (`fade1` → $FADE1, `start` → $0) et plus de 8 chiffres sur 64
// bits, tronqués en silence : le point d'arrêt tombait ailleurs que là où on l'avait tapé.
static bool parseBpAddr(const char* txt, uint32_t& out) {
    return neost::watchspec::parseHex(txt, out);
}

namespace {
namespace dn = neost::dasmnav;
namespace dk = neost::dbgkeys;

// Décodeur du listing : Cpu68k::disassemble (adresse logique, lecture sans effet de bord)
// et les deux premiers mots lus en mémoire pour la vraisemblance (DisasmNav). Sous la
// PMMU du 68030, l'adresse est traduite pour ces deux mots ; non traduite, la ligne est
// une ligne sans mémoire.
struct ListingSource {
    Machine& m;
    bool mmu = false;
    uint8_t fc = 6;
    explicit ListingSource(Machine& machine) : m(machine) {
        const Cpu68k::Regs030 r = m.cpu.regs030();
        mmu = r.cpu030 && r.mmuEnabled;
        fc = (m.cpu.sr() & 0x2000) ? 6 : 2;              // programme superviseur ou utilisateur
    }
    bool physical(uint32_t a, uint32_t& p) const {
        p = a;
        if (mmu && !m.cpu.translate(a, fc, false, p)) return false;
        uint8_t b = 0;
        return m.bus.peekMapped8(p, b) && m.bus.peekMapped8(p + 1, b);
    }
    dn::Insn operator()(uint32_t a) const {
        uint32_t p = 0;
        if (!physical(a, p)) return {};
        char text[256];
        const int len = m.cpu.disassemble(text, a);
        return dn::fromDisassembly(text, len, m.bus.peek16(p), m.bus.peek16(p + 2));
    }
    // Mots de l'instruction à `a` (11 au plus : 22 octets sur 68030), lus sans effet de bord.
    int words(uint32_t a, uint16_t* out, int max) const {
        int n = 0;
        for (; n < max; ++n) {
            uint32_t p = 0;
            if (!physical(a + uint32_t(2 * n), p)) break;
            out[n] = m.bus.peek16(p);
        }
        return n;
    }
    // Lecture d'un long sans effet de bord (pile des RTS, RTE ; valeur d'un opérande).
    bool readBytes(uint32_t a, int n, uint32_t& v) const {
        v = 0;
        for (int i = 0; i < n; ++i) {
            uint32_t p = a + uint32_t(i);
            if (mmu && !m.cpu.translate(a + uint32_t(i), fc == 6 ? 5 : 1, false, p)) return false;   // données
            uint8_t b = 0;
            if (!m.bus.peekMapped8(p, b)) return false;
            v = (v << 8) | b;
        }
        return true;
    }
    static bool readLong(void* ctx, uint32_t a, uint32_t& v) {
        return static_cast<const ListingSource*>(ctx)->readBytes(a, 4, v);
    }
};

// Registres du CPU pour la ligne du PC (core/M68kOperand).
neost::m68kop::Regs regsOf(Machine& m) {
    neost::m68kop::Regs r;
    for (int i = 0; i < 8; ++i) { r.d[i] = m.cpu.reg(i); r.a[i] = m.cpu.reg(8 + i); }
    r.sr = m.cpu.sr();
    r.cpu030 = machineHas68030(m.machineType());
    return r;
}

// Zone d'E/S : l'adresse se montre, jamais la valeur (une lecture y peut effacer un
// drapeau, même si peek ne le fait pas). $FF8000-$FFFFFF des 24 bits bas, comme le décodage
// du Bus (Bus.hpp, MMIO_BASE) ; port IDE du Falcon en $F00000.
bool ioArea(uint32_t a) {
    const uint32_t lo = a & 0xFFFFFFu;
    return lo >= 0xFF8000u || (lo >= 0xF00000u && lo < 0xF10000u);
}

// Note de la ligne du PC : adresse effective et valeur de chaque opérande mémoire,
// « taken » ou « not taken » d'un branchement conditionnel.
std::string pcNote(const char* dis, uint32_t pc, Machine& m, const ListingSource& src) {
    namespace mo = neost::m68kop;
    const mo::Line line = mo::parse(dis);
    if (!line.ok) return {};
    uint16_t w[11];
    const mo::Words words{pc, w, src.words(pc, w, 11)};
    const mo::Regs r = regsOf(m);
    const uint32_t mask = m.bus.addressMask();
    std::string note;
    char b[96];
    const mo::Branch br = mo::branch(line, r, words, true, mask, &ListingSource::readLong, const_cast<ListingSource*>(&src));
    if (br.is) {
        if (br.taken) note += *br.taken ? "taken" : "not taken";
        if (br.target && (line.mnemonic == "rts" || line.mnemonic == "rte" || line.mnemonic == "rtr"
                          || line.mnemonic == "rtd" || line.mnemonic == "jmp" || line.mnemonic == "jsr")) {
            std::snprintf(b, sizeof b, "%sto $%X", note.empty() ? "" : " ", *br.target);
            note += b;
        }
        return note;
    }
    for (const mo::Operand& op : line.ops) {
        const auto ea = mo::effectiveAddress(line, op, r, words, mask);
        if (!ea) continue;
        if (!note.empty()) note += ", ";
        std::snprintf(b, sizeof b, "$%X", *ea);         // court : la ligne doit tenir
        note += b;
        uint32_t v = 0;
        if (!mo::accessesOperand(line) || line.size == 0) continue;
        if (ioArea(*ea)) { note += " (I/O)"; continue; }
        if (src.readBytes(*ea, line.size, v)) {
            std::snprintf(b, sizeof b, "=$%0*X", line.size * 2, v);
            note += b;
        }
    }
    return note;
}

// Où est le focus clavier de l'interface ? Libre = aucune fenêtre, l'écran de l'Atari ou
// le débogueur lui-même : un arrêt peut alors amener le débogueur devant.
bool focusIsFree() {
    const ImGuiWindow* nav = GImGui->NavWindow;
    if (!nav) return true;
    const char* name = nav->RootWindow ? nav->RootWindow->Name : nav->Name;
    return !name || std::strncmp(name, "Atari ST Screen", 15) == 0 || std::strstr(name, "Debugger");
}

// 1234567 → « 1 234 567 » : un compte de cycles se lit d'un coup d'œil.
std::string grouped(int64_t v) {
    char raw[32];
    std::snprintf(raw, sizeof raw, "%lld", static_cast<long long>(v < 0 ? -v : v));
    std::string out;
    const std::size_t n = std::strlen(raw);
    for (std::size_t i = 0; i < n; ++i) {
        if (i && (n - i) % 3 == 0) out += ' ';
        out += raw[i];
    }
    return (v < 0 ? "-" : "") + out;
}

const char* tipWithKeys(const char* what, dk::Action a, char* buf, std::size_t n) {
    std::snprintf(buf, n, "%s (%s)", what, dk::keysFor(a));
    return buf;
}

void recordStop(App::DebuggerUi& D, uint32_t pc) {
    D.history[std::size_t(D.historyN) % D.history.size()] = pc;
    ++D.historyN;
}
}  // namespace

// Position du faisceau et compteurs de cycles, sous les registres. Lecture seule
// (Machine::beamPosition, Scheduler::now) : rien n'y touche au timing.
static void drawBeamAndCycles(App& A, Machine& machine) {
    App::DebuggerUi& D = A.dbg;
    const neost::BeamPosition b = machine.beamPosition();
    const theme::Palette& p = theme::palette();
    ImGui::PushFont(A.monoFont, 0.0f);
    if (!b.valid) {
        ImGui::TextDisabled("Beam   no frame yet");
    } else {
        const neost::BeamZone z = neost::beamZone(b);
        const ImVec4 col = z == neost::BeamZone::Display ? p.ok
                         : z == neost::BeamZone::Horizontal ? p.info
                         : z == neost::BeamZone::Vertical ? p.warn : p.dim;
        if (b.hasCycle) ImGui::Text("Beam   line %3d  cycle %3d", b.line, b.cycle);
        else            ImGui::Text("Beam   line %3d", b.line);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
            if (b.hasCycle)
                ImGui::SetTooltip("Where the video beam is in the frame: %d lines of %d CPU cycles\n"
                                  "(512 at 50 Hz, 508 at 60 Hz, 224 in high resolution).\n"
                                  "Display window: lines %d-%d, cycles %d-%d - nominal, without\n"
                                  "border tricks. Line 0 is the vertical blank interrupt.",
                                  b.linesPerFrame, b.cyclesPerLine, b.firstDisplayLine,
                                  b.firstDisplayLine + b.displayLines - 1, b.deStart, b.deEnd - 1);
            else
                ImGui::SetTooltip("The line the machine has started (%d lines in this frame).\n"
                                  "The cycle within the line is not shown on TT and Falcon:\n"
                                  "part of their video timing is not measured yet.", b.linesPerFrame);
        }
        ImGui::TextColored(col, "       %s", neost::beamZoneName(z));
        ImGui::Text("Frame  %s", grouped(int64_t(b.frames)).c_str());
        theme::tooltip("Frames completed since the machine was started.");
    }
    const int64_t now = machine.sched.now();
    ImGui::Text("Cycles %s", grouped(now).c_str());
    theme::tooltip("Machine clock cycles at 8 MHz since the start. A CPU at 16 or 32 MHz runs\n"
                   "2 or 4 of its own cycles in each.");
    if (D.lastRun >= 0) ImGui::Text("Last   +%s", grouped(D.lastRun).c_str());
    else                ImGui::TextDisabled("Last   -");
    theme::tooltip("Cycles between the last two stops: one step, or the last run.");
    ImGui::Text("Mark   +%s", grouped(now - D.mark).c_str());
    theme::tooltip("Cycles since the mark. Reset it, run some code, read the cost here.");
    ImGui::PopFont();
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset##mark")) D.mark = now;
    theme::tooltip("Set the mark at this cycle.");
}

// Sous le listing : LA liste des points d'arrêt (core/BreakList) — exécution, lecture,
// écriture, lecture+écriture, garde d'un octet. Case d'activation (désactiver sans
// effacer), passages, « laisser passer N fois », condition.
static void drawBreakpointTool(App& A, Machine& machine, int aw, int& addrTooLong,
                               const std::function<std::string(uint32_t)>& symLabel,
                               const std::function<void(int)>& editCondition) {
    namespace bl = neost::breaklist;
    Cpu68k& cpu = machine.cpu;
    A.breaks.reconcile(cpu);
    static constexpr const char* registers[] = {"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7",
                                                "A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7"};
    static constexpr const char* comparisons[] = {"==", "!=", "<", "<=", ">", ">="};
    static constexpr const char* kinds[] = {"Execute", "Read", "Write", "Read or write", "Any access"};
    static char bpBuf[40] = "";
    static int kind = 0;
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
    const bool entered = ImGui::InputTextWithHint("##bpaddr", "address, file.c:line or lo-hi", bpBuf, sizeof bpBuf,
                                                  ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ImGui::SetTooltip("Hex address, symbol, or file.c:line (ELF with DWARF lines). Read and write\n"
                          "also take a range lo-hi (bounds included); a suffix :r, :w or :rw sets the kind.");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7);
    ImGui::Combo("##bpkind", &kind, kinds, IM_ARRAYSIZE(kinds));
    ImGui::SameLine();
    if ((ImGui::Button("Add") || entered) && bpBuf[0]) {
        uint32_t a = 0;
        neost::watchspec::Spec s;
        addrTooLong = 0;
        if (neost::watchspec::parseAddressOrSymbol(
                bpBuf, [&](const std::string& n, uint32_t& o) { return A.symbols.lookup(n, o); }, a)) {
            const bl::Kind k = bl::Kind(kind);
            if (!A.breaks.add(cpu, k, a, a)) addrTooLong = 3;
        } else if (neost::watchspec::parse(bpBuf, s) && s.range) {
            const bool suffix = std::strchr(bpBuf, ':') != nullptr;
            const bl::Kind k = suffix ? (s.kind == 1 ? bl::Kind::Read : s.kind == 2 ? bl::Kind::Write : bl::Kind::ReadWrite)
                             : kind == 1 ? bl::Kind::Read : kind == 2 ? bl::Kind::Write : bl::Kind::ReadWrite;
            if (!A.breaks.add(cpu, k, s.lo, s.hi)) addrTooLong = 3;
        } else {
            addrTooLong = 1;
        }
        if (!addrTooLong) bpBuf[0] = '\0';
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear all")) A.breaks.clear(cpu);
    if (addrTooLong == 1)
        ImGui::TextColored(theme::palette().danger, "Expected a hex address, a symbol, file.c:line or lo-hi[:r|w|rw].");
    if (addrTooLong == 3)
        ImGui::TextColored(theme::palette().danger, "This range wraps around the machine's address space: split it.");
    if (ImGui::BeginChild("##bplist", ImVec2(0, 0), true)) {
        const auto& entries = A.breaks.entries();
        for (int i = 0; i < int(entries.size()); ++i) {
            const bl::Entry e = entries[std::size_t(i)];
            ImGui::PushID(i);
            if (ImGui::SmallButton(ICON_FA_TIMES "##bkdel")) {   // retirer (les indices bougent → on sort)
                A.breaks.remove(cpu, i);
                ImGui::PopID();
                break;
            }
            theme::tooltip("Remove");
            ImGui::SameLine();
            bool on = e.enabled;
            if (ImGui::Checkbox("##on", &on)) A.breaks.setEnabled(cpu, i, on);
            theme::tooltip(on ? "Enabled: untick to keep it without stopping" : "Disabled: tick to stop here again");
            ImGui::SameLine();
            if (ImGui::SmallButton(e.cond.on ? "if...##c" : "Condition")) editCondition(i);
            ImGui::SameLine();
            int pass = int(std::min<uint32_t>(e.pass, 999999));
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 3.2f);
            if (ImGui::DragInt("##pass", &pass, 0.2f, 0, 999999, pass ? "skip %d" : "skip 0"))
                A.breaks.setPass(i, uint32_t(std::max(pass, 0)));
            theme::tooltip("Let it pass this many times before stopping (drag or double-click to type).");
            ImGui::SameLine();
            char where[96];
            if (e.lo == e.hi) std::snprintf(where, sizeof where, "$%0*X", aw, e.lo);
            else std::snprintf(where, sizeof where, "$%0*X-$%0*X", aw, e.lo, aw, e.hi);
            char cond[48] = "";
            if (e.cond.on)
                std::snprintf(cond, sizeof cond, "  if %s %s $%X", registers[e.cond.reg & 15],
                              comparisons[std::min<int>(e.cond.op, 5)], e.cond.value);
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(e.enabled ? ImGuiCol_Text : ImGuiCol_TextDisabled));
            ImGui::Text("%d  %-10s %s%s%s  hits %llu", i + 1, bl::kindName(e.kind), where, symLabel(e.lo).c_str(), cond,
                        static_cast<unsigned long long>(e.hits));
            ImGui::PopStyleColor();
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && e.kind == bl::Kind::Exec) requestDisassembly(A, e.lo);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("entry");
            if (ImGui::BeginPopup("entry")) {
                if (ImGui::MenuItem("Show in the listing")) requestDisassembly(A, e.lo);
                if (ImGui::MenuItem("Show in memory")) requestMemoryView(A, e.lo);
                if (ImGui::MenuItem("Reset the hit count")) A.breaks.resetHits(i);
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
        if (entries.empty())
            ImGui::TextDisabled("Click the margin of a line, right-click a line, an operand or a byte, or type above.");
    }
    ImGui::EndChild();
}

// Sous le listing : symboles (.sym nm-style ou exécutable TOS) et point d'arrêt par nom.
static void drawSymbolTool(App& A, Machine& machine) {
    static char symPath[512] = "";
    static char symBaseBuf[16] = "";
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##sympath", ".sym, .TOS or .elf path", symPath, sizeof symPath);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.0f);
    ImGui::InputTextWithHint("##symbase", "hex base", symBaseBuf, sizeof symBaseBuf,
                             ImGuiInputTextFlags_CharsHexadecimal);
    ImGui::SameLine();
    static std::string symError;
    if (ImGui::Button("Load") && symPath[0]) {
        const uint32_t base = (uint32_t)std::strtoul(symBaseBuf, nullptr, 16);
        symError.clear();
        if (!A.symbols.load(symPath, base, machine.bus.addressMask()))
            symError = "Cannot load " + std::string(symPath) + (A.symbols.lastError().empty() ? "" : ": " + A.symbols.lastError());
    }
    theme::tooltip("An nm-style .sym file, a TOS executable (DRI/GST symbols), or an ELF with DWARF\n"
                   "line information: the listing then shows file:line, and breakpoints accept main.c:42.");
    if (!symError.empty()) ImGui::TextColored(theme::palette().danger, "%s", symError.c_str());
    else if (A.symbols.lineCount()) ImGui::TextDisabled("%zu source lines", A.symbols.lineCount());
    // Point d'arrêt par symbole (nom → adresse via la table).
    static char symBp[64] = "";
    ImGui::SetNextItemWidth(220.0f);
    const bool symEnter = ImGui::InputTextWithHint("##symbp", "symbol name", symBp, sizeof symBp,
                                                   ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if ((ImGui::Button("Symbol BP") || symEnter) && symBp[0]) {
        uint32_t a = 0;
        if (A.symbols.lookup(symBp, a)) { A.breaks.add(machine.cpu, neost::breaklist::Kind::Exec, a, a); symBp[0] = '\0'; }
    }
}

// Clic droit commun : sur une ligne du listing, sur son opérande, sur un octet de la vue
// mémoire. `size` : octets visés par une lecture ou une écriture (1, 2 ou 4).
void breakMenu(App& A, Machine& machine, uint32_t addr, int size, bool code,
               const std::function<void(const std::string&)>& rec) {
    namespace bl = neost::breaklist;
    Cpu68k& cpu = machine.cpu;
    A.breaks.reconcile(cpu);
    const uint32_t mask = machine.bus.addressMask();
    addr &= mask;
    const uint32_t hi = (addr + uint32_t(std::max(size, 1)) - 1) & mask;
    const int aw = mask > 0xFFFFFFu ? 8 : 6;
    auto has = [&](bl::Kind k) {
        const int i = A.breaks.find(k, addr, k == bl::Kind::Exec ? addr : hi);
        return i >= 0 && A.breaks.entries()[std::size_t(i)].enabled && A.breaks.entries()[std::size_t(i)].kind == k;
    };
    char label[64];
    auto note = [&rec](const char* l) { if (rec) rec(l); };
    if (code) {
        if (ImGui::MenuItem("Break on execute", nullptr, has(bl::Kind::Exec))) A.breaks.toggleExec(cpu, addr);
        note("Break on execute");
    }
    auto rangeItem = [&](const char* what, bl::Kind k) {
        if (hi == addr) std::snprintf(label, sizeof label, "Break on %s of $%0*X", what, aw, addr);
        else std::snprintf(label, sizeof label, "Break on %s of $%0*X-$%0*X", what, aw, addr, aw, hi);
        if (ImGui::MenuItem(label, nullptr, has(k))) {
            if (has(k)) A.breaks.remove(cpu, A.breaks.find(k, addr, hi));
            else A.breaks.add(cpu, k, addr, hi);
        }
        note(label);
    };
    rangeItem("read", bl::Kind::Read);
    rangeItem("write", bl::Kind::Write);
    rangeItem("read or write", bl::Kind::ReadWrite);
    if (ImGui::MenuItem("Add to Watch")) {
        char expr[16];
        std::snprintf(expr, sizeof expr, "$%0*X", aw, addr);
        A.watches.add(expr, size >= 4 ? neost::watchlist::Format::Long
                            : size == 2 ? neost::watchlist::Format::Word : neost::watchlist::Format::Byte);
        A.showWatch = true;
    }
    note("Add to Watch");
}

void drawDebugger(App& A, Machine& machine) {
    Cpu68k& cpu = machine.cpu;
    App::DebuggerUi& D = A.dbg;
    const uint32_t mask = machine.bus.addressMask();
    // TT : bus de 32 bits (TT-RAM en $01000000+) → adresses sur 8 chiffres.
    const int aw = mask > 0xFFFFFFu ? 8 : 6;
    const uint32_t pc = cpu.pc();
    const int64_t clock = machine.sched.now();
    const ImGuiIO& io = ImGui::GetIO();
    static int addrTooLong = 0;               // dernier ajout refusé (> 8 chiffres) : 1 = bp, 2 = wp
    // Étiquette symbolique « <nom+off> » d'une adresse (vide si aucun symbole).
    const std::function<std::string(uint32_t)> symLabel = [&A](uint32_t a) -> std::string {
        uint32_t off = 0;
        const std::string n = A.symbols.nameFor(a, &off);
        if (n.empty()) return {};
        char b[160]; std::snprintf(b, sizeof b, " <%s+%u>", n.c_str(), off);
        return b;
    };

    // --- Arrêts : point d'arrêt, surveillance, pause, fin d'un pas ---------------------
    const bool stop = A.dbgPaused && (!D.wasPaused || clock != D.stopClock || pc != D.stopPc);
    const bool resumed = !A.dbgPaused && D.wasPaused;
    D.wasPaused = A.dbgPaused;
    bool takeFocus = false;
    if (stop) {
        D.lastRun = D.stopClock >= 0 && clock >= D.stopClock ? clock - D.stopClock : -1;
        if (!cpu.breakpointHit()) A.breaks.forgetStop();   // pause ou pas : pas de raison de liste
        if (D.stopClock < 0) D.mark = clock;   // premier arrêt : le repère part d'ici
        D.stopClock = clock;
        D.stopPc = pc;
        // Le PC est du code : s'il avait été lu comme une donnée en remontant, plus maintenant.
        // Le reste du mémo est gardé : la vue ne bouge pas d'un arrêt à l'autre.
        if (D.memo.known.size() > dn::Memo::kCap / 2) D.memo.clear();
        for (auto* v : {&D.memo.dataWords, &D.memo.uncertain})
            v->erase(std::remove(v->begin(), v->end(), pc), v->end());
        recordStop(D, pc);
        A.dbgFollowPc = true;
        D.view.cursor = pc;
        D.centerReq = true;
        takeFocus = D.machineStop || focusIsFree();
        D.machineStop = false;
        // La souris capturée par l'Atari ne servirait à rien à l'arrêt : elle revient.
        if (takeFocus && A.mouseCaptured && !A.mouseCaptureToggleReq) A.mouseCaptureToggleReq = true;
    }
    // Saut demandé (carte de chaleur, liste des points d'arrêt) : la fenêtre passe devant
    // et montre le code à cette adresse au lieu de suivre le PC.
    const bool jump = A.gotoDisasmReq;
    if (takeFocus || jump) ImGui::SetNextWindowFocus();
    ImGui::SetNextWindowSize(ImVec2(560, 620), ImGuiCond_FirstUseEver);
    const bool visible = ImGui::Begin(ICON_FA_BUG " Debugger", &A.showDbg);
    const bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    if (takeFocus) D.focusFrames = 2;
    // Un champ de la fenêtre resté en saisie mangerait le premier Espace : relâché.
    if (D.focusFrames > 0) {
        --D.focusFrames;
        if (focused && ImGui::GetActiveID() && GImGui->ActiveIdWindow
            && GImGui->ActiveIdWindow->RootWindow == ImGui::GetCurrentWindow()->RootWindow)
            ImGui::ClearActiveID();
    }
    // La machine repart : le clavier retourne à l'Atari.
    if (resumed && focused) ImGui::SetWindowFocus(nullptr);
    if (jump) {
        A.gotoDisasmReq = false;
        A.dbgFollowPc = false;
        D.view.cursor = A.gotoDisasmAddr & mask & ~1u;   // instructions aux adresses paires
        D.centerReq = true;
    }
    if (stop && neost::log::verbose())
        std::fprintf(stderr, "[debugger] stop pc=$%0*X last=%lld focus=%d\n", aw, pc,
                     static_cast<long long>(D.lastRun), takeFocus ? 1 : 0);
    if (!visible) { ImGui::End(); return; }

    // --- Listing : remontée et vue (core/DisasmNav) ----------------------------------
    const dn::Limits lim = machineHas68030(machine.machineType()) ? dn::limitsFor68030(mask)
                                                                   : dn::limitsFor68000(mask);
    const ListingSource source(machine);
    dn::Listing L([&source](uint32_t a) { return source(a); }, lim, &D.memo);
    L.addKnown(pc);
    for (int i = 0; i < std::min<int>(D.historyN, int(D.history.size())); ++i) L.addKnown(D.history[std::size_t(i)]);
    {
        // Symboles voisins de la vue : des débuts d'instruction probables.
        const auto& syms = A.symbols.all();
        const uint32_t from = D.view.top > 2048 ? D.view.top - 2048 : 0;
        auto it = std::lower_bound(syms.begin(), syms.end(), from,
                                   [](const SymbolTable::Sym& s, uint32_t a) { return s.addr < a; });
        for (int n = 0; it != syms.end() && it->addr < D.view.top + 4096 && n < 256; ++it, ++n) L.addKnown(it->addr);
    }
    dn::remember(D.view, L);
    if (A.dbgFollowPc && (D.centerReq || !A.dbgPaused)) {
        D.view.cursor = pc;
        dn::center(D.view, L, pc);
        D.centerReq = false;
    } else if (D.centerReq) {
        dn::center(D.view, L, D.view.cursor);
        D.centerReq = false;
    }

    // --- « Assemble here... » : une ligne 68000 écrite en RAM (core/M68kAsm) ---------------
    static uint32_t asmAddr = 0;
    static char asmBuf[160] = "";
    static std::string asmError;
    static bool asmFocus = false;
    bool openAsm = false;
    auto prefillAssembler = [&](uint32_t a) {
        asmAddr = a & mask & ~1u;
        char text[256];
        uint32_t phys = 0;
        if (source.physical(asmAddr, phys)) cpu.disassemble(text, asmAddr);
        else text[0] = '\0';
        // Le commentaire du désassembleur (« ; ($cible) ») n'est pas à retaper.
        if (char* semi = std::strchr(text, ';')) *semi = '\0';
        std::snprintf(asmBuf, sizeof asmBuf, "%s", text);
        while (std::strlen(asmBuf) && asmBuf[std::strlen(asmBuf) - 1] == ' ') asmBuf[std::strlen(asmBuf) - 1] = '\0';
        asmFocus = true;
    };
    const std::function<void(uint32_t)> openAssembler = [&](uint32_t a) {
        prefillAssembler(a);
        asmError.clear();
        openAsm = true;
    };

    // --- Clavier : seulement fenêtre au premier plan (gui/DebuggerKeys.hpp) ---------------
    auto resumeAt = [&](uint32_t addr) {
        cpu.runToAddress(addr);
        if (machine.bus.dsp) machine.dsp.resumeFromBreak();
        A.dbgPaused = false;
    };
    if (focused) {
        ImGui::SetNextFrameWantCaptureKeyboard(true);   // aucune touche ne part à l'Atari
        // Ctrl : Ctrl ou Cmd sur un Mac (ImGui y échange les deux).
        const dk::Mods mods{io.KeyCtrl || (io.ConfigMacOSXBehaviors && io.KeySuper), io.KeyShift, io.KeyAlt};
        static constexpr struct { ImGuiKey imgui; dk::Key key; bool repeat; } kKeys[] = {
            {ImGuiKey_Space, dk::Key::Space, true},       {ImGuiKey_F7, dk::Key::F7, true},
            {ImGuiKey_F8, dk::Key::F8, true},             {ImGuiKey_F5, dk::Key::F5, false},
            {ImGuiKey_Tab, dk::Key::Tab, false},          {ImGuiKey_UpArrow, dk::Key::Up, true},
            {ImGuiKey_DownArrow, dk::Key::Down, true},    {ImGuiKey_PageUp, dk::Key::PageUp, true},
            {ImGuiKey_PageDown, dk::Key::PageDown, true}, {ImGuiKey_G, dk::Key::G, false},
            {ImGuiKey_LeftArrow, dk::Key::Left, false},   {ImGuiKey_RightArrow, dk::Key::Right, false},
            {ImGuiKey_A, dk::Key::A, false},
        };
        // Tab : ImGui a déjà demandé d'aller au premier champ ; sans cette annulation, le
        // premier Espace suivant s'y écrirait.
        if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Tab, false)) ImGui::NavMoveRequestCancel();
        for (const auto& k : kKeys) {
            if (io.WantTextInput || !ImGui::IsKeyPressed(k.imgui, k.repeat)) continue;
            const dk::Action action = dk::actionFor(k.key, mods);
            switch (action) {
                case dk::Action::StepInto:    if (A.dbgPaused) A.dbgStepInstr = true; break;
                case dk::Action::StepOver:    if (A.dbgPaused) A.dbgStepOver = true; break;
                case dk::Action::StepOut:     if (A.dbgPaused) A.dbgStepOut = true; break;
                case dk::Action::RunToCursor: if (A.dbgPaused && D.view.cursor != pc) resumeAt(D.view.cursor); break;
                case dk::Action::BackToPc:
                    A.dbgFollowPc = true;
                    D.view.cursor = pc;
                    dn::center(D.view, L, pc);
                    break;
                case dk::Action::CursorUp:   A.dbgFollowPc = false; dn::moveCursor(D.view, L, -1); break;
                case dk::Action::CursorDown: A.dbgFollowPc = false; dn::moveCursor(D.view, L, 1); break;
                case dk::Action::PageUp:     A.dbgFollowPc = false; dn::page(D.view, L, -1); break;
                case dk::Action::PageDown:   A.dbgFollowPc = false; dn::page(D.view, L, 1); break;
                case dk::Action::GoTo:       D.focusGoto = true; break;
                case dk::Action::Follow: {
                    // Cible de la ligne choisie : saut, appel, retour (pile), opérande mémoire.
                    namespace mo = neost::m68kop;
                    char text[256];
                    cpu.disassemble(text, D.view.cursor);
                    uint16_t w[11];
                    const mo::Words words{D.view.cursor, w, source.words(D.view.cursor, w, 11)};
                    const bool atPc = A.dbgPaused && D.view.cursor == pc;
                    if (const auto t = mo::followTarget(mo::parse(text), regsOf(machine), words, atPc, mask,
                                                        &ListingSource::readLong, const_cast<ListingSource*>(&source))) {
                        if (D.followStack.size() >= 256) D.followStack.erase(D.followStack.begin());
                        D.followStack.push_back(D.view.cursor);
                        A.dbgFollowPc = false;
                        D.view.cursor = *t & ~1u;
                        dn::center(D.view, L, D.view.cursor);
                    }
                    break;
                }
                case dk::Action::FollowBack:
                    if (!D.followStack.empty()) {
                        A.dbgFollowPc = false;
                        D.view.cursor = D.followStack.back();
                        D.followStack.pop_back();
                        dn::center(D.view, L, D.view.cursor);
                    }
                    break;
                case dk::Action::Caller: {
                    // Adresse de retour au sommet de la pile, si elle est plausible : paire, lisible,
                    // et l'instruction juste avant est un BSR ou un JSR (alors c'est elle qu'on montre).
                    uint32_t ret = 0, phys = 0;
                    if (!source.readBytes(cpu.reg(15), 4, ret) || (ret & 1) || !source.physical(ret & mask, phys)) break;
                    ret &= mask;
                    const uint32_t call = L.previous(ret).addr;
                    char text[256];
                    cpu.disassemble(text, call);
                    const std::string mn = neost::m68kop::parse(text).mnemonic;
                    D.followStack.push_back(D.view.cursor);
                    A.dbgFollowPc = false;
                    D.view.cursor = (mn == "bsr" || mn == "jsr") ? call : ret;
                    dn::center(D.view, L, D.view.cursor);
                    break;
                }
                case dk::Action::Assemble:   if (A.dbgPaused) openAssembler(D.view.cursor); break;
                case dk::Action::StepBack:   if (A.dbgPaused) A.dbgStepBack = true; break;
                case dk::Action::None:       break;
            }
            if (action != dk::Action::None && neost::log::verbose())
                std::fprintf(stderr, "[debugger] key %s -> cursor=$%0*X top=$%0*X follow=%d\n", dk::keysFor(action),
                             aw, D.view.cursor, aw, D.view.top, A.dbgFollowPc ? 1 : 0);
        }
    }

    static constexpr const char* registers[] = {"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7",
                                                "A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7"};
    static constexpr const char* comparisons[] = {"==", "!=", "<", "<=", ">", ">="};
    // Condition : d'une ligne (exécution, posée dans Cpu68k qui l'évalue avant l'arrêt)
    // ou d'une entrée de la liste (lecture, écriture : évaluée par BreakList::onStop).
    static uint32_t conditionAddr = 0;
    static int conditionEntry = -1;            // -1 : condition d'exécution à conditionAddr
    static int conditionReg = 0, conditionOp = 0;
    static char conditionValue[16];
    static bool invalidCondition = false;
    bool openCondition = false;
    const std::function<void(uint32_t)> editCondition = [&](uint32_t addr) {
        Cpu68k::BreakCondition cond{0, Cpu68k::BreakCompare::Equal, 0};
        cpu.breakpointCondition(addr, cond);
        conditionAddr = addr;
        conditionEntry = -1;
        conditionReg = int(cond.reg);
        conditionOp = int(cond.op);
        std::snprintf(conditionValue, sizeof conditionValue, "%X", cond.value);
        invalidCondition = false;
        openCondition = true;
    };
    const std::function<void(int)> editEntryCondition = [&](int i) {
        const auto& es = A.breaks.entries();
        if (i < 0 || i >= int(es.size())) return;
        const neost::breaklist::Entry& e = es[std::size_t(i)];
        if (e.kind == neost::breaklist::Kind::Exec && e.enabled) { editCondition(e.lo); return; }
        conditionAddr = e.lo;
        conditionEntry = i;
        conditionReg = int(e.cond.reg & 15);
        conditionOp = std::min<int>(e.cond.op, 5);
        std::snprintf(conditionValue, sizeof conditionValue, "%X", e.cond.value);
        invalidCondition = false;
        openCondition = true;
    };

    // --- Transport et état ---------------------------------------------------------
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    auto flow = [&](const char* label) {         // à la ligne quand le bouton ne tient plus
        const float w = ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2;
        if (ImGui::GetContentRegionAvail().x > w + spacing) ImGui::SameLine();
    };
    char tip[96];
    if (A.dbgPaused) {
        if (ImGui::Button(ICON_FA_PLAY " Continue")) {
            cpu.clearBreakpointHit();   // arme le skip-once de l'adresse courante
            if (machine.bus.dsp) machine.dsp.resumeFromBreak();
            A.dbgPaused = false;
        }
        theme::tooltip("Let the program run (Ctrl+Alt+P)");
        flow("Step Into");
        if (ImGui::Button("Step Into")) A.dbgStepInstr = true;
        theme::tooltip(tipWithKeys("Run one instruction", dk::Action::StepInto, tip, sizeof tip));
        flow("Step Back");
        ImGui::BeginDisabled(A.stepBack.depth() == 0);
        if (ImGui::Button("Step Back")) A.dbgStepBack = true;
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Go back one instruction (%s): reload the last pause and replay up to the\n"
                              "instruction before this one. Works back to where the machine was first paused or\n"
                              "stepped with this window open; refused if host input (keys, mouse, MIDI, network)\n"
                              "or a hard disk was involved since - Ctrl+Alt+P counts, as the Atari sees Ctrl\n"
                              "and Alt: resume and pause with the buttons to step back across a run.\n"
                              "%zu pause(s) kept.",
                              dk::keysFor(dk::Action::StepBack), A.stepBack.depth());
        flow("Step Over");
        if (ImGui::Button("Step Over")) A.dbgStepOver = true;
        theme::tooltip(tipWithKeys("Run through a BSR or JSR; other instructions step once", dk::Action::StepOver, tip, sizeof tip));
        flow("Step Out");
        if (ImGui::Button("Step Out")) A.dbgStepOut = true;
        theme::tooltip(tipWithKeys("Continue until the current subroutine returns", dk::Action::StepOut, tip, sizeof tip));
        flow("Run to cursor");
        ImGui::BeginDisabled(D.view.cursor == pc);
        if (ImGui::Button("Run to cursor")) resumeAt(D.view.cursor);
        ImGui::EndDisabled();
        theme::tooltip(tipWithKeys("Run until the selected line", dk::Action::RunToCursor, tip, sizeof tip));
        flow("Step Frame");
        if (ImGui::Button("Step Frame")) A.dbgStepFrame = true;
        theme::tooltip("Run to the end of the video frame");
        ImGui::TextColored(theme::palette().warn, ICON_FA_PAUSE " PAUSED  \xe2\x80\x94  PC=$%0*X%s",
                           aw, pc, symLabel(pc).c_str());
        // Raison de l'arrêt : l'entrée de la liste qui l'a déclenché (BreakList::onStop).
        if (!A.breaks.lastReason().empty() && cpu.breakpointHit())
            ImGui::TextColored(theme::palette().info, "  %s%s", A.breaks.lastReason().c_str(),
                               symLabel(cpu.breakpointHitAddr()).c_str());
        else if (cpu.breakpointHit() && cpu.breakpointHitIsWatch()) {
            uint32_t lo = 0, hi = 0;
            uint8_t kind = 0, access = 0;
            if (cpu.watchRangeHit(lo, hi, kind, &access))
                ImGui::TextColored(theme::palette().info, "  watchpoint: %s $%0*X%s in $%0*X-$%0*X",
                                   access == Cpu68k::WatchWrite ? "write" : "read", aw, cpu.breakpointHitAddr(),
                                   symLabel(cpu.breakpointHitAddr()).c_str(), aw, lo, aw, hi);
            else
                ImGui::TextColored(theme::palette().info, "  watchpoint: access $%0*X%s",
                                   aw, cpu.breakpointHitAddr(), symLabel(cpu.breakpointHitAddr()).c_str());
        }
        // Falcon : arrêt sur un point d'arrêt du DSP56001 (fenêtre Chips, onglet dsp).
        if (machine.bus.dsp && machine.dsp.breakHit())
            ImGui::TextColored(theme::palette().info, "  DSP breakpoint at P:%04X (see Chips > dsp)",
                               machine.dsp.breakHitPc());
    } else {
        if (ImGui::Button(ICON_FA_PAUSE " Pause")) A.dbgPaused = true;
        theme::tooltip("Stop the program here (Ctrl+Alt+P)");
        ImGui::SameLine();
        ImGui::TextColored(theme::palette().ok, ICON_FA_PLAY " Running");
    }

    // --- Aller à, suivre le PC, aide des touches ----------------------------------------
    static char viewBuf[24] = "";
    if (std::exchange(D.focusGoto, false)) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
    if (ImGui::InputTextWithHint("##dasmgoto", "go to (hex/symbol)", viewBuf, sizeof viewBuf,
                                 ImGuiInputTextFlags_EnterReturnsTrue) && viewBuf[0]) {
        uint32_t a = 0;
        // Symbole chargé d'abord, puis hexadécimal strict (watchspec::parseAddressOrSymbol).
        if (neost::watchspec::parseAddressOrSymbol(
                viewBuf, [&](const std::string& n, uint32_t& o) { return A.symbols.lookup(n, o); }, a)) {
            A.dbgFollowPc = false;
            D.view.cursor = a & mask & ~1u;
            dn::center(D.view, L, D.view.cursor);
            viewBuf[0] = '\0';
            if (neost::log::verbose()) std::fprintf(stderr, "[debugger] goto $%0*X\n", aw, D.view.cursor);
        }
    }
    theme::tooltip(tipWithKeys("Show the code at an address or a symbol", dk::Action::GoTo, tip, sizeof tip));
    ImGui::SameLine();
    if (A.dbgFollowPc) ImGui::TextDisabled("at the program counter");
    else {
        if (ImGui::Button("Follow PC")) {
            A.dbgFollowPc = true;
            D.view.cursor = pc;
            dn::center(D.view, L, pc);
        }
        theme::tooltip(tipWithKeys("Show the code at the program counter again", dk::Action::BackToPc, tip, sizeof tip));
    }
    ImGui::SameLine();
    ImGui::TextDisabled("Keys (?)");
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted("While this window has the focus (Ctrl is Cmd on a Mac too):");
        std::size_t n = 0;
        const dk::Binding* b = dk::bindings(n);
        ImGui::PushFont(A.monoFont, 0.0f);
        for (std::size_t i = 0; i < n; ++i) ImGui::Text("  %-16s %s", b[i].keys, b[i].what);
        ImGui::PopFont();
        ImGui::TextUnformatted("Click the Atari screen to type into the machine again.");
        ImGui::EndTooltip();
    }

    // --- Listing, registres à côté (ou au-dessus quand la fenêtre est étroite) ----------
    const float em = ImGui::GetFontSize(), charW = [&] {
        ImGui::PushFont(A.monoFont, 0.0f);
        const float w = ImGui::CalcTextSize("0").x;
        ImGui::PopFont();
        return w;
    }();
    // Sous le listing : une barre d'outils, et l'outil ouvert. Tout le reste au code.
    const float toolsH = ImGui::GetFrameHeightWithSpacing() + (D.tool ? em * 7.5f : 0.0f);
    const float regsW = charW * 28 + em * 2;
    const bool side = ImGui::GetContentRegionAvail().x > regsW + charW * 44;
    if (!side) {
        drawRegisters(A, cpu);
        drawBeamAndCycles(A, machine);
    }
    const float viewH = std::max(em * 6, ImGui::GetContentRegionAvail().y - toolsH);
    if (ImGui::BeginChild("##disasm", ImVec2(side ? -regsW : 0.0f, viewH), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::PushFont(A.monoFont, 0.0f);
        const float rowH = ImGui::GetTextLineHeightWithSpacing(), margin = em * 1.3f;
        D.view.rows = std::clamp(int(ImGui::GetContentRegionAvail().y / rowH), 4, 200);
        // Molette : une ligne par cran, jamais au milieu d'une instruction.
        if (ImGui::IsWindowHovered() && io.MouseWheel != 0.0f) {
            if (const int n = dn::wheelLines(io.MouseWheel, D.wheelRest)) {
                A.dbgFollowPc = false;
                dn::scroll(D.view, L, -n);
            }
        }
        ImDrawList* draw = ImGui::GetWindowDrawList();
        const auto shown = L.lines(D.view.top, D.view.rows);
        for (std::size_t i = 0; i < shown.size(); ++i) {
            const uint32_t addr = shown[i];
            const dn::Insn insn = L.at(addr);
            char dis[256];
            uint32_t phys = 0;
            if (insn.data) std::snprintf(dis, sizeof dis, "dc.w    $%04X", machine.bus.peek16(addr));
            else if (!source.physical(addr, phys)) std::snprintf(dis, sizeof dis, "--");
            else cpu.disassemble(dis, addr);
            const bool isPc = addr == pc, isCursor = addr == D.view.cursor, hasBp = cpu.hasBreakpoint(addr);
            const bool unsure = std::binary_search(D.memo.uncertain.begin(), D.memo.uncertain.end(), addr);
            ImGui::PushID(int(i));
            const ImVec2 at = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##margin", ImVec2(margin, ImGui::GetTextLineHeight())))
                A.breaks.toggleExec(cpu, addr);
            const bool over = ImGui::IsItemHovered();
            const bool openLineMenu = ImGui::IsItemClicked(ImGuiMouseButton_Right);
            if (hasBp || over)
                draw->AddCircleFilled(ImVec2(at.x + margin * 0.42f, at.y + ImGui::GetTextLineHeight() * 0.5f), em * 0.3f,
                                      ImGui::GetColorU32(hasBp ? theme::palette().danger : theme::palette().ledOff));
            ImGui::SameLine(0.0f, 0.0f);
            char line[460];
            // Adresse, étiquette en gris, instruction ; sur la ligne du PC à l'arrêt, la note
            // (adresse effective et valeur, branchement pris ou non). Texte tracé à part :
            // un symbole peut contenir « ## » (cf. theme::selectableText).
            std::string sym = symLabel(addr);
            // Ligne de source (ELF avec DWARF) : à l'instruction où elle commence.
            if (A.symbols.lineCount()) {
                std::string file;
                uint32_t srcLine = 0;
                bool exact = false;
                if (A.symbols.lineFor(addr, file, srcLine, &exact) && exact) {
                    const std::size_t slash = file.find_last_of("/\\");
                    sym += "  " + (slash == std::string::npos ? file : file.substr(slash + 1)) + ":" + std::to_string(srcLine);
                }
            }
            const std::string note = isPc && A.dbgPaused && !insn.data ? pcNote(dis, pc, machine, source) : std::string();
            std::snprintf(line, sizeof line, "%c %0*X", isPc ? '>' : ' ', aw, addr);
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##text", isCursor, ImGuiSelectableFlags_None, ImVec2(0.0f, ImGui::GetTextLineHeight())))
                D.view.cursor = addr;
            {
                const theme::Palette& tp = theme::palette();
                const ImU32 main = ImGui::GetColorU32(isPc ? tp.ok : unsure ? tp.dim : ImGui::GetStyleColorVec4(ImGuiCol_Text));
                float x = p0.x;
                auto put = [&](const char* t, ImU32 col) {
                    draw->AddText(ImVec2(x, p0.y), col, t);
                    x += ImGui::CalcTextSize(t).x;
                };
                put(line, main);
                if (!sym.empty()) put(sym.c_str(), ImGui::GetColorU32(ImGuiCol_TextDisabled));
                put("  ", main);
                put(dis, main);
                if (!note.empty()) put(("  ; " + note).c_str(), ImGui::GetColorU32(tp.info));
            }
            if (unsure && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
                ImGui::SetTooltip("Uncertain line: nothing above anchors the decoding here (data?).");
            ImGui::PopFont();
            if (openLineMenu || ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                D.view.cursor = addr;
                ImGui::OpenPopup("line");
            }
            if (ImGui::BeginPopup("line")) {
                if (ImGui::MenuItem("Run to this line", dk::keysFor(dk::Action::RunToCursor), false, A.dbgPaused && !isPc))
                    resumeAt(addr);
                if (ImGui::MenuItem(hasBp ? "Remove the breakpoint" : "Stop here every time")) A.breaks.toggleExec(cpu, addr);
                // Sur une ligne sans point d'arrêt, la condition en pose un : le libellé le dit.
                if (ImGui::MenuItem(hasBp ? "Breakpoint condition..." : "Stop here if..."))
                    editCondition(addr & mask);
                if (ImGui::MenuItem("Assemble here...", dk::keysFor(dk::Action::Assemble), false, A.dbgPaused))
                    openAssembler(addr);
                // Menu commun à la ligne, à son opérande et à un octet de la vue mémoire.
                ImGui::Separator();
                breakMenu(A, machine, addr, 2, true);
                if (ImGui::MenuItem("Show in memory")) requestMemoryView(A, addr);
                // Opérandes dont l'adresse ne dépend pas des registres (absolue, relative au PC).
                const neost::m68kop::Line parsed = neost::m68kop::parse(dis);
                const auto targets = neost::m68kop::staticAddresses(parsed, mask);
                for (std::size_t k = 0; k < targets.size(); ++k) {
                    char label[64];
                    std::snprintf(label, sizeof label, "Operand $%0*X%s", aw, targets[k], symLabel(targets[k]).c_str());
                    ImGui::PushID(int(100 + k));
                    if (ImGui::BeginMenu(label)) {
                        breakMenu(A, machine, targets[k], parsed.size ? parsed.size : 1, false);
                        if (ImGui::MenuItem("Show in the listing")) requestDisassembly(A, targets[k]);
                        if (ImGui::MenuItem("Show in memory")) requestMemoryView(A, targets[k]);
                        ImGui::EndMenu();
                    }
                    ImGui::PopID();
                }
                ImGui::EndPopup();
            }
            ImGui::PushFont(A.monoFont, 0.0f);
            ImGui::PopID();
        }
        ImGui::PopFont();
    }
    ImGui::EndChild();
    if (side) {
        ImGui::SameLine();
        if (ImGui::BeginChild("##regs", ImVec2(0, viewH))) {
            drawRegisters(A, cpu);
            ImGui::Separator();
            drawBeamAndCycles(A, machine);
        }
        ImGui::EndChild();
    }
    A.dbgViewAddr = D.view.cursor;            // harnais : la ligne choisie (centrée), celle qu'un saut demande

    // --- Sous le listing : un outil à la fois --------------------------------------------
    A.breaks.reconcile(cpu);
    const std::string bpTab = "Breakpoints (" + std::to_string(A.breaks.entries().size()) + ")###bptab";
    const std::string symTab = "Symbols (" + std::to_string(A.symbols.count()) + ")###symbols";
    const struct { const char* label; int tool; } tabs[] = {{bpTab.c_str(), 1}, {symTab.c_str(), 3}};
    for (std::size_t t = 0; t < std::size(tabs); ++t) {
        if (t) ImGui::SameLine();
        const bool open = D.tool == tabs[t].tool;
        if (open) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(tabs[t].label)) D.tool = open ? 0 : tabs[t].tool;
        if (open) ImGui::PopStyleColor();
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(ICON_FA_SEARCH " Watch")) A.showWatch = true;
    theme::tooltip("Values of chosen addresses, highlighted when they change; never stops the machine.");
    if (D.tool == 1) drawBreakpointTool(A, machine, aw, addrTooLong, symLabel, editEntryCondition);
    else if (D.tool == 3) drawSymbolTool(A, machine);

    if (openAsm) ImGui::OpenPopup("Assemble");
    if (ImGui::BeginPopupModal("Assemble", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!A.dbgPaused) ImGui::CloseCurrentPopup();
        ImGui::Text("Assemble one 68000 instruction at $%0*X%s", aw, asmAddr, symLabel(asmAddr).c_str());
        ImGui::TextDisabled("Motorola syntax as shown in the listing; $hex, decimal and symbols. Enter writes and\n"
                            "moves to the next line; Esc closes. 68000 instructions only (no 68020+, FPU or PMMU).");
        ImGui::PushFont(A.monoFont, 0.0f);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26);
        if (std::exchange(asmFocus, false)) ImGui::SetKeyboardFocusHere();
        const bool enter = ImGui::InputText("##asmline", asmBuf, sizeof asmBuf, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopFont();
        if (ImGui::Button("Assemble") || enter) {
            const neost::m68kasm::Result r = neost::m68kasm::assemble(
                asmBuf, asmAddr, [&A](const std::string& n, uint32_t& v) { return A.symbols.lookup(n, v); });
            asmError.clear();
            // Sous la PMMU du 68030, l'adresse du listing est logique : traduite pour l'écriture.
            uint32_t phys = asmAddr;
            const Cpu68k::Regs030 r030 = cpu.regs030();
            if (r030.cpu030 && r030.mmuEnabled && !cpu.translate(asmAddr, (cpu.sr() & 0x2000) ? 5 : 1, true, phys))
                asmError = "This address is not mapped for writing by the PMMU";
            else if (!r.ok) asmError = r.error;
            else if (!writeDebugBytes(A, machine, phys, r.bytes, asmError)) {}
            else {
                if (neost::log::verbose())
                    std::fprintf(stderr, "[debugger] assembled %zu byte(s) at $%0*X: %s\n", r.bytes.size(), aw, asmAddr, asmBuf);
                const uint32_t next = asmAddr + uint32_t(r.bytes.size());
                A.dbgFollowPc = false;
                D.view.cursor = next & mask;
                D.centerReq = true;
                prefillAssembler(next);
            }
            if (!asmError.empty()) {
                asmFocus = true;
                if (neost::log::verbose()) std::fprintf(stderr, "[debugger] assemble refused: %s\n", asmError.c_str());
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Close") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ImGui::CloseCurrentPopup();
            ImGui::SetWindowFocus(nullptr);
        }
        if (!asmError.empty()) ImGui::TextColored(theme::palette().danger, "%s", asmError.c_str());
        ImGui::EndPopup();
    }
    if (openCondition) ImGui::OpenPopup("Breakpoint condition");
    if (ImGui::BeginPopupModal("Breakpoint condition", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Stop at $%0*X when this comparison is true.", aw, conditionAddr);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5);
        ImGui::Combo("Register", &conditionReg, registers, IM_ARRAYSIZE(registers));
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5);
        ImGui::Combo("Comparison", &conditionOp, comparisons, IM_ARRAYSIZE(comparisons));
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10);
        const bool apply = ImGui::InputText("Hex value (unsigned)", conditionValue, sizeof conditionValue,
                                           ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::Button("Apply") || apply) {
            uint32_t value = 0;
            invalidCondition = !parseBpAddr(conditionValue, value);
            if (!invalidCondition) {
                if (conditionEntry >= 0)
                    A.breaks.setCondition(cpu, conditionEntry, {true, unsigned(conditionReg), uint8_t(conditionOp), value});
                else
                    cpu.setBreakpointCondition(conditionAddr, {unsigned(conditionReg),
                        Cpu68k::BreakCompare(conditionOp), value});
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        Cpu68k::BreakCondition cond{};
        const bool hasCond = conditionEntry >= 0
            ? conditionEntry < int(A.breaks.entries().size()) && A.breaks.entries()[std::size_t(conditionEntry)].cond.on
            : cpu.breakpointCondition(conditionAddr, cond);
        ImGui::BeginDisabled(!hasCond);
        if (ImGui::Button("Remove condition")) {
            if (conditionEntry >= 0) A.breaks.setCondition(cpu, conditionEntry, {});
            else cpu.clearBreakpointCondition(conditionAddr);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        theme::tooltip("The breakpoint stays and stops every time.");
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        if (invalidCondition) ImGui::TextColored(theme::palette().danger, "Expected 1 to 8 hex digits.");
        ImGui::EndPopup();
    }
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
    // La vue reste en lecture seule ; l'éditeur reprend la même adresse et le même format.
    if (ImGui::Button(ICON_FA_BRUSH " Open in Paint editor"))
        openPaintEditorAt(A, S.addr, S.planes, S.stride, S.height, S.follow);
    theme::tooltip("Draw in this picture (ST and STE)");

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

// =============================================================================
//  Fenêtre Watch — des adresses ou des symboles, leur valeur, et ce qui a changé depuis
//  l'arrêt précédent (core/WatchList). Elle lit sans effet de bord (Bus::peekMapped8 :
//  RAM, ROM, cartouche ; « -- » sur un trou ou un registre d'E/S) et n'arrête jamais la
//  machine : pour cela, le clic droit pose un point d'arrêt de la liste.
// =============================================================================
void drawWatchWindow(App& A, Machine& machine) {
    namespace wl = neost::watchlist;
    static constexpr const char* formats[] = {"byte", "word", "long", "binary"};
    const uint32_t mask = machine.bus.addressMask();
    const int aw = mask > 0xFFFFFFu ? 8 : 6;
    const wl::Resolve resolve = [&A](const std::string& e, uint32_t& out) {
        return neost::watchspec::parseAddressOrSymbol(
            e, [&](const std::string& n, uint32_t& o) { return A.symbols.lookup(n, o); }, out);
    };
    const wl::Peek peek = [&machine](uint32_t a, uint8_t& v) {
        if (!machine.bus.peekMapped8(a, v)) return false;
        if (a < 8) v = machine.bus.peek8(a);   // vecteurs de reset lus dans la ROM, comme la vue mémoire
        return true;
    };
    // Arrêts : même détection que le débogueur (pause, pas, point d'arrêt).
    static bool wasPaused = false;
    static int64_t stopClock = -1;
    const int64_t clock = machine.sched.now();
    if (A.dbgPaused && (!wasPaused || clock != stopClock)) {
        A.watches.onStop(resolve, peek, mask);
        stopClock = clock;
    }
    wasPaused = A.dbgPaused;

    ImGui::SetNextWindowSize(ImVec2(420, 300), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Watch", &A.showWatch)) { ImGui::End(); return; }
    static char expr[48] = "";
    static int format = 1;
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10);
    const bool enter = ImGui::InputTextWithHint("##watchexpr", "address or symbol", expr, sizeof expr,
                                                ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);   // rend le clavier à l'Atari
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5);
    ImGui::Combo("##watchfmt", &format, formats, IM_ARRAYSIZE(formats));
    ImGui::SameLine();
    static bool bad = false;
    if ((ImGui::Button("Add##watch") || enter) && expr[0]) {
        uint32_t a = 0;
        bad = !resolve(expr, a);
        if (!bad) { A.watches.add(expr, wl::Format(format)); expr[0] = '\0'; }
    }
    if (bad) ImGui::TextColored(theme::palette().danger, "Expected a hex address or a loaded symbol.");
    ImGui::TextDisabled(A.dbgPaused ? "Values at this stop; highlighted: changed since the stop before."
                                    : "Live values. Never stops the machine: right-click to add a breakpoint.");
    if (ImGui::BeginTable("##watchlist", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit
                                                | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV)) {
        ImGui::TableSetupColumn("##del");
        ImGui::TableSetupColumn("Watch");
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Format");
        ImGui::TableHeadersRow();
        auto& items = A.watches.items();
        for (std::size_t i = 0; i < items.size(); ++i) {
            wl::Item& it = items[i];
            ImGui::PushID(int(i));
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(ICON_FA_TIMES)) { A.watches.remove(i); ImGui::PopID(); break; }
            ImGui::TableNextColumn();
            uint32_t addr = 0;
            const auto live = wl::read(it, resolve, peek, mask, &addr);
            ImGui::PushFont(A.monoFont, 0.0f);
            ImGui::TextUnformatted(it.expr.c_str());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) ImGui::SetTooltip("$%0*X", aw, addr);
            ImGui::TableNextColumn();
            const auto shown = A.dbgPaused && it.atStop ? it.atStop : live;
            const bool changed = A.dbgPaused && A.watches.changed(i);
            const std::string v = wl::text(it.format, shown);
            if (changed) ImGui::TextColored(theme::palette().warn, "%s", v.c_str());
            else ImGui::TextUnformatted(v.c_str());
            if (changed && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
                ImGui::SetTooltip("Was %s at the stop before.", wl::text(it.format, it.beforeStop).c_str());
            ImGui::PopFont();
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("watchrow");
            if (ImGui::BeginPopup("watchrow")) {
                breakMenu(A, machine, addr, wl::formatBytes(it.format), false);
                if (ImGui::MenuItem("Show in memory")) requestMemoryView(A, addr);
                ImGui::EndPopup();
            }
            ImGui::TableNextColumn();
            int f = int(it.format);
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5);
            if (ImGui::Combo("##fmt", &f, formats, IM_ARRAYSIZE(formats))) {
                it.format = wl::Format(f);
                it.atStop.reset();
                it.beforeStop.reset();
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (A.watches.items().empty())
        ImGui::TextDisabled("Type an address above, or right-click a line, an operand or a byte: Add to Watch.");
    ImGui::End();
}

// =============================================================================
//  Vues supplémentaires : « Memory 2-4 » et « Disassembly 2-4 ». Chacune a son adresse
//  (champ Address : une expression, appliquée par Entrée) et peut suivre une expression
//  réévaluée à chaque trame (champ Follow : « a7 », « [sp] », « a0+$100 »). Lecture seule,
//  sans effet de bord (Bus::peekMapped8, Cpu68k::disassemble) ; l'édition et l'assemblage
//  restent dans la vue mémoire et le débogueur principaux.
// =============================================================================
namespace {

// En-tête commun : adresse et expression suivie. Rend vrai si l'adresse vient d'être posée.
bool extraViewHeader(App& A, Machine& m, App::ExtraView& V, bool disasm) {
    const neost::dbgexpr::Context ctx = debugExprContext(A, m);
    bool moved = false;
    // Expression suivie : le champ d'adresse montre où elle pointe (sauf pendant la saisie).
    if (V.follow[0] && ImGui::GetActiveID() != ImGui::GetID("##viewaddr"))
        std::snprintf(V.addrBuf, sizeof V.addrBuf, "%X", V.addr);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
    if (ImGui::InputTextWithHint("##viewaddr", "address", V.addrBuf, sizeof V.addrBuf,
                                 ImGuiInputTextFlags_EnterReturnsTrue) && V.addrBuf[0]) {
        uint32_t a = 0;
        if (neost::dbgexpr::eval(V.addrBuf, ctx, a, &V.error)) {
            V.addr = a & m.bus.addressMask();
            V.follow[0] = '\0';
            V.error.clear();
            moved = true;
            if (neost::log::verbose())
                std::fprintf(stderr, "[debugger] %s view at $%X\n", disasm ? "disassembly" : "memory", V.addr);
        }
    }
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    theme::tooltip("An address, a symbol or an expression (a0+$10, [sp]); Enter moves the view there.");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
    ImGui::InputTextWithHint("##viewfollow", "follow (e.g. a7)", V.follow, sizeof V.follow);
    if (ImGui::IsItemDeactivated()) ImGui::SetWindowFocus(nullptr);
    theme::tooltip("An expression evaluated at every frame: the view keeps showing where it points\n"
                   "(a7, [sp], a0+$100, a symbol). Empty: the address stays put.");
    if (V.follow[0]) {
        uint32_t a = 0;
        if (neost::dbgexpr::eval(V.follow, ctx, a, &V.error)) {
            V.error.clear();
            a &= m.bus.addressMask();
            if (a != V.lastFollow) { V.lastFollow = a; moved = true; }
            V.addr = a;
        }
    }
    if (!V.error.empty()) ImGui::TextColored(theme::palette().danger, "%s", V.error.c_str());
    return moved;
}

}  // namespace

void drawExtraMemoryView(App& A, Machine& m, int i) {
    App::ExtraView& V = A.memViews[std::size_t(i)];
    char title[32];
    std::snprintf(title, sizeof title, "Memory %d", i + 2);
    ImGui::SetNextWindowSize(ImVec2(620, 380), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title, &A.memViewOpen(i))) { ImGui::End(); return; }
    Bus& bus = m.bus;
    const uint32_t mask = bus.addressMask();
    const int digits = mask > 0xFFFFFFu ? 8 : 6;
    constexpr uint32_t kRowBytes = 16;
    extraViewHeader(A, m, V, false);
    if (!V.follow[0] && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::GetIO().MouseWheel != 0.0f) {
        const int64_t d = -neost::heatview::wheelRows(ImGui::GetIO().MouseWheel * 3.0f, V.wheelRest) * int64_t(kRowBytes);
        V.addr = uint32_t(std::clamp<int64_t>(int64_t(V.addr) + d, 0, int64_t(mask)));
    }
    const uint32_t base = V.addr & ~(kRowBytes - 1) & mask;
    const int rows = std::clamp(int(ImGui::GetContentRegionAvail().y / ImGui::GetTextLineHeightWithSpacing()), 1, 64);
    static uint32_t menuAddr = 0;
    ImGui::PushFont(A.monoFont, 0.0f);
    const float cw = ImGui::CalcTextSize("0").x;
    for (int row = 0; row < rows; ++row) {
        const uint32_t addr = base + uint32_t(row) * kRowBytes;
        char line[160], ascii[kRowBytes + 1];
        int n = std::snprintf(line, sizeof line, "%0*X:", digits, addr);
        for (uint32_t col = 0; col < kRowBytes; ++col) {
            uint8_t v = 0;
            const bool ok = bus.peekMapped8(addr + col, v);
            n += ok ? std::snprintf(line + n, sizeof line - std::size_t(n), " %02X", v)
                    : std::snprintf(line + n, sizeof line - std::size_t(n), " --");
            ascii[col] = ok && v >= 0x20 && v < 0x7F ? char(v) : '.';
        }
        ascii[kRowBytes] = '\0';
        std::snprintf(line + n, sizeof line - std::size_t(n), "  %s", ascii);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        if (V.follow[0] && V.addr - addr < kRowBytes) {    // l'octet suivi, encadré
            const float x = at.x + cw * float(digits + 2 + 3 * int(V.addr - addr));
            ImGui::GetWindowDrawList()->AddRect(ImVec2(x - 1, at.y), ImVec2(x + 2 * cw + 1, at.y + ImGui::GetTextLineHeight()),
                                                ImGui::GetColorU32(theme::palette().accent), 2.0f);
        }
        ImGui::TextUnformatted(line);
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            const int c = int((ImGui::GetMousePos().x - at.x) / cw) - (digits + 1);
            if (c >= 0 && c < int(kRowBytes) * 3) { menuAddr = addr + uint32_t(c / 3); ImGui::OpenPopup("viewbyte"); }
        }
    }
    ImGui::PopFont();
    if (ImGui::BeginPopup("viewbyte")) {
        ImGui::TextDisabled("$%0*X", digits, menuAddr);
        ImGui::Separator();
        breakMenu(A, m, menuAddr, 1, false);
        if (ImGui::MenuItem("Edit in the main memory view")) requestMemoryView(A, menuAddr);
        if (ImGui::MenuItem("Show in the listing")) requestDisassembly(A, menuAddr);
        ImGui::EndPopup();
    }
    ImGui::End();
}

void drawExtraDisasmView(App& A, Machine& machine, int i) {
    App::ExtraView& V = A.dasmViews[std::size_t(i)];
    char title[32];
    std::snprintf(title, sizeof title, "Disassembly %d", i + 2);
    ImGui::SetNextWindowSize(ImVec2(520, 420), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title, &A.dasmViewOpen(i))) { ImGui::End(); return; }
    Cpu68k& cpu = machine.cpu;
    const uint32_t mask = machine.bus.addressMask();
    const int aw = mask > 0xFFFFFFu ? 8 : 6;
    const uint32_t pc = cpu.pc();
    const bool moved = extraViewHeader(A, machine, V, true);
    const dn::Limits lim = machineHas68030(machine.machineType()) ? dn::limitsFor68030(mask) : dn::limitsFor68000(mask);
    const ListingSource source(machine);
    dn::Listing L([&source](uint32_t a) { return source(a); }, lim, &V.memo);
    L.addKnown(pc);
    L.addKnown(V.addr & ~1u);
    dn::remember(V.view, L);
    if (moved) {
        V.view.cursor = V.addr & ~1u;
        dn::center(V.view, L, V.view.cursor);
    }
    if (ImGui::BeginChild("##xdasm", ImVec2(0, 0), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::PushFont(A.monoFont, 0.0f);
        const float em = ImGui::GetFontSize(), margin = em * 1.3f;
        V.view.rows = std::clamp(int(ImGui::GetContentRegionAvail().y / ImGui::GetTextLineHeightWithSpacing()), 4, 200);
        if (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0.0f)
            if (const int n = dn::wheelLines(ImGui::GetIO().MouseWheel, V.wheelRest)) dn::scroll(V.view, L, -n);
        ImDrawList* draw = ImGui::GetWindowDrawList();
        static uint32_t menuAddr = 0;
        const auto shown = L.lines(V.view.top, V.view.rows);
        for (std::size_t k = 0; k < shown.size(); ++k) {
            const uint32_t addr = shown[k];
            const dn::Insn insn = L.at(addr);
            char dis[256];
            uint32_t phys = 0;
            if (insn.data) std::snprintf(dis, sizeof dis, "dc.w    $%04X", machine.bus.peek16(addr));
            else if (!source.physical(addr, phys)) std::snprintf(dis, sizeof dis, "--");
            else cpu.disassemble(dis, addr);
            const bool isPc = addr == pc, hasBp = cpu.hasBreakpoint(addr);
            ImGui::PushID(int(k));
            const ImVec2 at = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##margin", ImVec2(margin, ImGui::GetTextLineHeight()))) A.breaks.toggleExec(cpu, addr);
            if (hasBp || ImGui::IsItemHovered())
                draw->AddCircleFilled(ImVec2(at.x + margin * 0.42f, at.y + ImGui::GetTextLineHeight() * 0.5f), em * 0.3f,
                                      ImGui::GetColorU32(hasBp ? theme::palette().danger : theme::palette().ledOff));
            ImGui::SameLine(0.0f, 0.0f);
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##text", addr == V.view.cursor, ImGuiSelectableFlags_None,
                                  ImVec2(0.0f, ImGui::GetTextLineHeight())))
                V.view.cursor = addr;
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) { menuAddr = addr; ImGui::OpenPopup("xline"); }
            uint32_t off = 0;
            const std::string sym = A.symbols.nameFor(addr, &off);
            char line[460];
            std::snprintf(line, sizeof line, "%c %0*X%s%s%s  %s", isPc ? '>' : ' ', aw, addr, sym.empty() ? "" : " <",
                          sym.empty() ? "" : (sym + "+" + std::to_string(off) + ">").c_str(), "", dis);
            draw->AddText(p0, ImGui::GetColorU32(isPc ? theme::palette().ok : ImGui::GetStyleColorVec4(ImGuiCol_Text)), line);
            ImGui::PopID();
        }
        ImGui::PopFont();
        if (ImGui::BeginPopup("xline")) {
            breakMenu(A, machine, menuAddr, 2, true);
            if (ImGui::MenuItem("Show in the debugger")) requestDisassembly(A, menuAddr);
            if (ImGui::MenuItem("Show in memory")) requestMemoryView(A, menuAddr);
            ImGui::EndPopup();
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
