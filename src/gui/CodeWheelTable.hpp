// Table d’une roue locale. Le lecteur ne dépend ni d’ImGui ni d’OpenGL.
#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace neost::codewheel {
constexpr std::size_t kMaxPositions = 64;
struct Table {
    std::vector<std::string> outer, inner, windows;
    std::map<std::tuple<int, int, int>, std::string> answers;
};

inline int positionFor(std::vector<std::string>& labels, const std::string& label) {
    const auto found = std::find(labels.begin(), labels.end(), label);
    if (found != labels.end()) return int(found - labels.begin());
    if (labels.size() == kMaxPositions) return -1;
    labels.push_back(label);
    return int(labels.size() - 1);
}

// Les chaînes doivent être affichables dans ImGui et copiables telles quelles.
// Les séparateurs TSV et les fins de ligne ont déjà été retirés.
inline bool validField(const std::string& text) {
    if (text.empty()) return false;
    for (std::size_t i = 0; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i++]);
        if (first < 0x20 || first == 0x7f) return false;
        if (first < 0x80) continue;
        if (first < 0xc2 || first > 0xf4) return false;
        const unsigned extra = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
        if (text.size() - i < extra) return false;
        const auto second = static_cast<unsigned char>(text[i]);
        // Formes trop longues, substituts UTF-16 et valeurs au-delà de U+10FFFF.
        if ((first == 0xc2 && second < 0xa0) || // commandes C1
            (first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
            (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90)) return false;
        for (unsigned j = 0; j < extra; ++j)
            if ((static_cast<unsigned char>(text[i++]) & 0xc0) != 0x80) return false;
    }
    return true;
}

inline bool parse(std::string bytes, bool scan, Table& out, std::string& error) {
    Table result;
    if (bytes.empty() || bytes.size() > 256 * 1024 || bytes.find('\0') != std::string::npos) {
        error = "Expected a UTF-8 TSV file up to 256 KiB.";
        return false;
    }
    if (bytes.compare(0, 3, "\xef\xbb\xbf") == 0) bytes.erase(0, 3);
    std::istringstream input(std::move(bytes));
    std::string line;
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const bool visual = scan && line == "outer\tinner";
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
        if (!row.eof() || !std::all_of(fields.begin(), fields.begin() + columns, validField)) {
            error = at + "expected " + std::to_string(columns) + " non-empty UTF-8 fields without control characters.";
            return false;
        }
        const int outer = positionFor(result.outer, fields[0]);
        const int inner = positionFor(result.inner, fields[1]);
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
    if (result.outer.empty()) {
        error = visual ? "Add at least one pair to the scan." : "Add at least one pair and answer to the wheel.";
        return false;
    }
    out = std::move(result);
    error.clear();
    return true;
}
} // namespace neost::codewheel
