// Lecteur de roues de codes définies par l'utilisateur.
#include "gui/CodeWheel.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <tuple>
#include <utility>
#include <vector>

#include "imgui.h"

#include "gui/App.hpp"
#include "gui/AppConfig.hpp"
#include "gui/FileDialog.hpp"
#include "gui/GlHeaders.hpp"
#include "gui/UiCommon.hpp"
#include "util/Archive.hpp"

namespace {
namespace fs = std::filesystem;
constexpr float kPi = 3.14159265358979323846f;
constexpr std::size_t kMaxPositions = 64;

struct Ring {
    std::vector<std::string> labels;
    int position = 0;
    GLuint texture = 0;
};

struct Wheel {
    std::string name;
    std::array<Ring, 2> rings;
    std::vector<std::string> windows;
    int window = 0;
    GLuint background = 0;
    bool scan = false;
    fs::path document;
    int page = 1, pages = 0;
    float aspect = 1.0f;
    std::map<std::tuple<int, int, int>, std::string> answers;
};

Wheel exampleWheel() {
    Wheel wheel;
    wheel.name = "Laboratory dial";
    wheel.rings[0].labels = {"North", "East", "South", "West"};
    wheel.rings[1].labels = {"Copper", "Tin", "Iron"};
    const char* answers[4][3] = {{"14", "26", "38"}, {"51", "63", "75"},
                                  {"82", "94", "17"}, {"29", "40", "52"}};
    for (int outer = 0; outer < 4; ++outer)
        for (int inner = 0; inner < 3; ++inner)
            wheel.answers.emplace(std::make_tuple(outer, inner, 0), answers[outer][inner]);
    return wheel;
}

Wheel wheel = exampleWheel();
std::string lastDirectory, error;
bool openRequested = false;

void releaseArtwork(Wheel& target) {
    if (target.background) glDeleteTextures(1, &target.background);
    target.background = 0;
    for (Ring& ring : target.rings) {
        if (ring.texture) glDeleteTextures(1, &ring.texture);
        ring.texture = 0;
    }
}

bool readLocalFile(const fs::path& path, std::size_t limit, std::string& bytes) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return false;
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto size = input.tellg();
    if (size <= 0 || size > std::streamoff(limit)) return false;
    bytes.resize(std::size_t(size));
    input.seekg(0);
    return bool(input.read(bytes.data(), std::streamsize(size)));
}

int positionFor(std::vector<std::string>& labels, const std::string& label) {
    const auto found = std::find(labels.begin(), labels.end(), label);
    if (found != labels.end()) return int(found - labels.begin());
    if (labels.size() == kMaxPositions) return -1;
    labels.push_back(label);
    return int(labels.size() - 1);
}

bool readWheel(const fs::path& path, Wheel& result) {
    std::string bytes;
    if (!readLocalFile(path, 256 * 1024, bytes) || bytes.find('\0') != std::string::npos) {
        error = "Cannot read the wheel. Choose a local TSV file under 256 KiB.";
        return false;
    }
    if (bytes.compare(0, 3, "\xef\xbb\xbf") == 0) bytes.erase(0, 3);
    std::istringstream input(std::move(bytes));
    std::string line;
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    result.scan = path.stem().extension() == ".scan";
    const bool visual = result.scan && line == "outer\tinner";
    const bool hasWindows = line == "outer\tinner\twindow\tanswer";
    if (!visual && !hasWindows && line != "outer\tinner\tanswer") {
        error = "Expected tab-separated columns: outer, inner, optional window, answer.";
        return false;
    }
    const std::size_t columns = visual ? 2 : hasWindows ? 4 : 3;
    for (int lineNumber = 2; std::getline(input, line); ++lineNumber) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto at = "Line " + std::to_string(lineNumber) + ": ";
        std::array<std::string, 4> fields;
        std::istringstream row(line);
        for (std::size_t i = 0; i < columns; ++i) std::getline(row, fields[i], '\t');
        if (!row.eof() || std::any_of(fields.begin(), fields.begin() + columns,
                                      [](const auto& field) { return field.empty(); })) {
            error = at + "expected " + std::to_string(columns) + " non-empty fields.";
            return false;
        }
        const int outer = positionFor(result.rings[0].labels, fields[0]);
        const int inner = positionFor(result.rings[1].labels, fields[1]);
        const int window = hasWindows ? positionFor(result.windows, fields[2]) : 0;
        if (outer < 0 || inner < 0 || window < 0) {
            error = at + "each selector can contain up to 64 positions.";
            return false;
        }
        if (visual) continue;
        if (!result.answers.emplace(std::make_tuple(outer, inner, window), std::move(fields[columns - 1])).second) {
            error = at + "this combination already has an answer.";
            return false;
        }
    }
    if (result.rings[0].labels.empty()) {
        error = "Add at least one pair and answer to the wheel.";
        return false;
    }
    result.name = (result.scan ? path.stem().stem() : path.stem()).u8string();
    return true;
}

bool loadArtwork(const fs::path& path, GLuint& texture, float* aspect = nullptr, bool scan = false) {
    std::error_code ec;
    if (!aspect && !fs::exists(path, ec) && !ec) return true;
    std::string bytes;
    std::vector<uint8_t> rgba;
    int width = 0, height = 0;
    if (!readLocalFile(path, 8 * 1024 * 1024, bytes) ||
        !neost::archive::decodePng(reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size(),
                                   aspect ? 2048 : 1024, rgba, width, height) ||
        (!aspect && std::abs(width - height) > (scan ? 8 : 0))) {
        error = (aspect ? "Expected a PNG up to 2048 × 2048: " : "Expected a square PNG up to 1024 × 1024: ")
                + path.filename().u8string();
        return false;
    }
    if (aspect) *aspect = float(width) / float(height);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    return true;
}

ImVec2 radial(ImVec2 center, float radius, float angle) {
    return {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
}

void drawArtwork(ImDrawList& draw, ImVec2 center, float radius, GLuint texture, float turn) {
    const float corner = radius * std::sqrt(2.0f);
    draw.AddImageQuad(ImTextureRef(ImTextureID(texture)),
                      radial(center, corner, -0.75f * kPi + turn),
                      radial(center, corner, -0.25f * kPi + turn),
                      radial(center, corner,  0.25f * kPi + turn),
                      radial(center, corner,  0.75f * kPi + turn));
}

void drawRing(ImDrawList& draw, ImVec2 center, float radius, const Ring& ring, ImU32 fill) {
    const int count = int(ring.labels.size());
    const float step = 2.0f * kPi / count;
    const ImU32 border = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 accent = ImGui::GetColorU32(ImGuiCol_CheckMark);
    if (ring.texture) {
        // Le premier repère de l'image est midi, les autres se suivent dans le sens horaire.
        drawArtwork(draw, center, radius, ring.texture, -ring.position * step);
        return;
    }
    draw.AddCircleFilled(center, radius, fill);
    draw.AddCircle(center, radius, border);
    const float maxLabelWidth = std::min(radius * 0.44f, radius * step * 0.62f);
    for (int i = 0; i < count; ++i) {
        const float angle = -kPi / 2.0f + (i - ring.position) * step;
        if (count > 1)
            draw.AddLine(center, radial(center, radius, angle - step * 0.5f), border);
        if (count > 12 && i != ring.position) continue;
        std::string label = ring.labels[std::size_t(i)];
        ImVec2 size = ImGui::CalcTextSize(label.c_str());
        if (size.x > maxLabelWidth) {
            label = std::to_string(i + 1);
            size = ImGui::CalcTextSize(label.c_str());
        }
        const auto at = radial(center, radius * 0.82f, angle);
        draw.AddText({at.x - size.x * 0.5f, at.y - size.y * 0.5f},
                     i == ring.position ? accent : ImGui::GetColorU32(ImGuiCol_Text), label.c_str());
    }
}

void positionCombo(const char* label, const std::vector<std::string>& labels, int& selection) {
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11.0f);
    if (ImGui::BeginCombo(label, labels[std::size_t(selection)].c_str())) {
        for (int i = 0; i < int(labels.size()); ++i) {
            ImGui::PushID(i);
            if (ImGui::Selectable(labels[std::size_t(i)].c_str(), selection == i))
                selection = i;
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
}

void ringControls(const char* label, const char* previous, const char* next, Ring& ring) {
    ImGui::PushID(label);
    const int count = int(ring.labels.size());
    ImGui::BeginDisabled(count == 1);
    if (ImGui::ArrowButton(previous, ImGuiDir_Left)) ring.position = (ring.position + count - 1) % count;
    ImGui::SameLine();
    if (ImGui::ArrowButton(next, ImGuiDir_Right)) ring.position = (ring.position + 1) % count;
    ImGui::EndDisabled();
    ImGui::SameLine();
    positionCombo(label, ring.labels, ring.position);
    ImGui::PopID();
}

// Documents locaux : seule la page affichée occupe une texture.
fs::path pagePath(const fs::path& first, int page) {
    if (page == 1) return first;
    auto path = first;
    return path.replace_extension("." + std::to_string(page) + ".png");
}

bool loadPage(Wheel& target, int page) {
    GLuint texture = 0;
    if (!loadArtwork(pagePath(target.document, page), texture, &target.aspect)) return false;
    releaseArtwork(target);
    target.background = texture;
    target.page = page;
    error.clear();
    return true;
}

void openLocal(const fs::path& path) {
    Wheel imported;
    if (path.extension() == ".png") {
        imported.document = path;
        imported.name = path.stem().stem().u8string();
        if (!loadPage(imported, 1)) return;
        std::error_code ec;
        imported.pages = 1;
        while (imported.pages < 256 && fs::is_regular_file(pagePath(path, imported.pages + 1), ec))
            ++imported.pages;
    } else {
        if (!readWheel(path, imported)) return;
        auto outer = path, inner = path, background = path;
        outer.replace_extension(".outer.png");
        inner.replace_extension(".inner.png");
        background.replace_extension(".background.png");
        if (!loadArtwork(outer, imported.rings[0].texture, nullptr, imported.scan) ||
            !loadArtwork(inner, imported.rings[1].texture, nullptr, imported.scan) ||
            !loadArtwork(background, imported.background, nullptr, imported.scan)) {
            releaseArtwork(imported);
            return;
        }
        if (imported.scan && (!imported.rings[0].texture || !imported.rings[1].texture)) {
            releaseArtwork(imported);
            error = "Missing the outer or inner scan.";
            return;
        }
    }
    releaseArtwork(wheel);
    wheel = std::move(imported);
    error.clear();
}

std::vector<fs::path> library(const fs::path& dir) {
    std::vector<fs::path> entries;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const auto& path = it->path();
        if (path.extension() != ".tsv" && !(path.extension() == ".png" && path.stem().extension() == ".card")) continue;
        if (it->is_regular_file(ec)) entries.push_back(path);
    }
    std::sort(entries.begin(), entries.end());
    return entries;
}

void drawLibrary(const App& app) {
    static std::vector<fs::path> entries;
    if (ImGui::Button("Library")) {
        const auto dir = fs::u8path(neost::appconfig::cfgPath(app.exeDir)).parent_path() / "wheels";
        entries = library(dir);
        lastDirectory = dir.u8string();
        ImGui::OpenPopup("##wheels");
    }
    if (!ImGui::BeginPopup("##wheels")) return;
    if (entries.empty()) ImGui::TextDisabled("No wheels in %s", lastDirectory.c_str());
    for (const auto& path : entries) {
        auto label = path.stem();
        if (label.extension() == ".scan" || label.extension() == ".card") label = label.stem();
        if (ImGui::Selectable(label.u8string().c_str())) openLocal(path);
    }
    ImGui::EndPopup();
}

void drawDocument() {
    if (wheel.pages > 1) {
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        int page = wheel.page;
        if (ImGui::SliderInt("##page", &page, 1, wheel.pages, "Page %d")) loadPage(wheel, page);
    }
    const float width = ImGui::GetContentRegionAvail().x;
    if (width <= 0) return;
    const ImVec2 size(width, width / wheel.aspect);
    ImGui::Image(ImTextureID(wheel.background), size);
    if (ImGui::IsItemHovered()) {
        const auto mouse = ImGui::GetMousePos(), origin = ImGui::GetItemRectMin();
        const float u = std::clamp((mouse.x - origin.x) / size.x - 0.125f, 0.0f, 0.75f);
        const float v = std::clamp((mouse.y - origin.y) / size.y - 0.125f, 0.0f, 0.75f);
        ImGui::BeginTooltip();
        ImGui::Image(ImTextureID(wheel.background), {480, 480 / wheel.aspect}, {u, v}, {u + 0.25f, v + 0.25f});
        ImGui::EndTooltip();
    }
}
}  // namespace

void drawCodeWheelWindow(App& app) {
    if (!app.showCodeWheel) return;
    ImGui::SetNextWindowSize(ImVec2(480, 650), ImGuiCond_FirstUseEver);
    centerOnce();
    if (!ImGui::Begin(kCodeWheelWindowTitle, &app.showCodeWheel)) {
        ImGui::End();
        return;
    }

    drawLibrary(app);
    ImGui::SameLine();
    if (ImGui::Button("Open wheel…")) openRequested = true;
    ImGui::SameLine();
    if (ImGui::Button("Example wheel")) {
        releaseArtwork(wheel);
        wheel = exampleWheel();
        error.clear();
    }
    ImGui::TextWrapped("%s", wheel.name.c_str());
    if (!error.empty()) ImGui::TextWrapped("%s", error.c_str());

    if (wheel.pages) {
        drawDocument();
        ImGui::End();
        return;
    }
    ringControls("Outer", "##OuterPrevious", "##OuterNext", wheel.rings[0]);
    ringControls("Inner", "##InnerPrevious", "##InnerNext", wheel.rings[1]);
    if (!wheel.windows.empty()) positionCombo("Window", wheel.windows, wheel.window);
    const auto answer = wheel.answers.find({wheel.rings[0].position, wheel.rings[1].position, wheel.window});
    if (answer != wheel.answers.end()) {
        if (ImGui::Button("Copy answer")) ImGui::SetClipboardText(answer->second.c_str());
        ImGui::SameLine();
        ImGui::TextWrapped("%s", answer->second.c_str());
    } else if (!wheel.answers.empty()) {
        ImGui::TextDisabled("No answer for this combination.");
    }

    const auto available = ImGui::GetContentRegionAvail();
    const float diameter = std::min(available.x, wheel.scan ? std::max(180.0f, available.y)
                                                           : ImGui::GetFontSize() * 21.0f);
    if (diameter > 0) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (available.x - diameter) * 0.5f);
        const auto at = ImGui::GetCursorScreenPos();
        const float radius = diameter * 0.46f;
        const ImVec2 center{at.x + diameter * 0.5f, at.y + diameter * 0.5f};
        auto& draw = *ImGui::GetWindowDrawList();
        auto dial = [&](ImDrawList& list, ImVec2 origin, float r) {
            // Les scans sont déjà cadrés ensemble, marges transparentes comprises.
            if (wheel.background)
                drawArtwork(list, origin, wheel.scan ? r : diameter * 0.5f, wheel.background, 0.0f);
            drawRing(list, origin, r, wheel.rings[0], ImGui::GetColorU32(ImGuiCol_FrameBg));
            drawRing(list, origin, wheel.scan ? r : r * 0.63f, wheel.rings[1], ImGui::GetColorU32(ImGuiCol_PopupBg));
        };
        dial(draw, center, radius);
        draw.AddTriangleFilled({center.x - 6, center.y - radius - 7},
                               {center.x + 6, center.y - radius - 7}, {center.x, center.y - radius + 1},
                               ImGui::GetColorU32(ImGuiCol_CheckMark));
        ImGui::Dummy({diameter, diameter});
        if (wheel.scan && ImGui::IsItemHovered()) {
            // Agrandir les calques ensemble pour lire les chiffres dans les découpes.
            const auto mouse = ImGui::GetMousePos();
            ImGui::BeginTooltip();
            const auto pos = ImGui::GetCursorScreenPos();
            constexpr float side = 240.0f;
            ImGui::Dummy({side, side});
            auto& zoom = *ImGui::GetWindowDrawList();
            zoom.PushClipRect(pos, {pos.x + side, pos.y + side}, true);
            dial(zoom, {pos.x + side / 2 + 3 * (center.x - mouse.x),
                        pos.y + side / 2 + 3 * (center.y - mouse.y)}, radius * 3);
            zoom.PopClipRect();
            ImGui::EndTooltip();
        }
    }
    ImGui::End();
}

void handleCodeWheelFile(App& app) {
    if (!std::exchange(openRequested, false)) return;
    std::string selected;
    const auto choice = neost::filedialog::open("Open code wheel", "tsv", lastDirectory, selected);
    app.emuNext = std::chrono::steady_clock::now();
    if (choice == neost::filedialog::Result::Unavailable) {
        error = "No file chooser is available.";
        return;
    }
    if (choice != neost::filedialog::Result::Selected) return;

    const fs::path path = fs::u8path(selected);
    lastDirectory = path.parent_path().u8string();
    openLocal(path);
}

void shutdownCodeWheel() { releaseArtwork(wheel); }
