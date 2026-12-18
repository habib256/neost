// UserLayouts — voir UserLayouts.hpp.
#include "gui/UserLayouts.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "util/HostFile.hpp"
#include "util/Utf8Io.hpp"

namespace neost::layouts {
namespace fs = std::filesystem;

namespace {
constexpr const char* kMagic = "NeoST layout 1";
constexpr const char* kExt = ".layout";
constexpr std::size_t kMaxName = 40;

std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

fs::path pathOf(const std::string& dir, const std::string& name) {
    return neost::u8::path(dir) / fileNameFor(name);
}
}  // namespace

std::string cleanName(const std::string& name) { return trim(name); }

bool validName(const std::string& name) {
    const std::string n = trim(name);
    if (n.empty() || n.size() > kMaxName || n.find("##") != std::string::npos) return false;
    for (unsigned char c : n)
        if (c < 0x20 || c == 0x7F || c == '/' || c == '\\') return false;
    return true;
}

std::string fileNameFor(const std::string& name) {
    std::string f = trim(name);
    for (char& c : f)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
        else c = char(std::tolower(static_cast<unsigned char>(c)));
    if (f.empty()) f = "_";
    return f + kExt;
}

std::string serialize(const std::string& name, const Snapshot& s) {
    std::string out = std::string(kMagic) + "\nname=" + trim(name) + "\n";
    for (const std::string& p : s.openPanels) out += "panel=" + p + "\n";
    for (const std::string& v : s.views) out += "view=" + v + "\n";
    out += "[imgui]\n";
    out += s.imguiIni;
    return out;
}

bool parse(const std::string& text, std::string& name, Snapshot& s) {
    s = {};
    name.clear();
    std::size_t pos = 0;
    auto nextLine = [&](std::string& line) {
        if (pos >= text.size()) return false;
        std::size_t e = text.find('\n', pos);
        if (e == std::string::npos) e = text.size();
        line = text.substr(pos, e - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        pos = e + 1;
        return true;
    };
    std::string line;
    if (!nextLine(line) || line != kMagic) return false;
    while (nextLine(line)) {
        if (line == "[imgui]") {
            s.imguiIni = pos < text.size() ? text.substr(pos) : std::string();
            return validName(name);
        }
        if (line.rfind("name=", 0) == 0) name = trim(line.substr(5));
        else if (line.rfind("panel=", 0) == 0 && line.size() > 6) s.openPanels.push_back(line.substr(6));
        else if (line.rfind("view=", 0) == 0 && line.size() > 5) s.views.push_back(line.substr(5));
    }
    return false;   // pas de section [imgui] : fichier tronqué
}

std::string dropDanglingDockIds(const std::string& ini) {
    // Nœuds définis : « DockSpace ID=0x… » et « DockNode ID=0x… » de [Docking][Data].
    std::set<unsigned long> nodes;
    std::istringstream in(ini);
    std::string line;
    bool docking = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line[0] == '[') { docking = line.rfind("[Docking][Data]", 0) == 0; continue; }
        if (!docking) continue;
        const std::size_t k = line.find("ID=0x");
        if (k == std::string::npos) continue;
        // « ID=0x » précédé d'une espace (pas « Parent=0x… », ni « SelectedTab=0x… »).
        if (k > 0 && line[k - 1] != ' ') continue;
        nodes.insert(std::strtoul(line.c_str() + k + 5, nullptr, 16));
    }
    std::string out;
    out.reserve(ini.size());
    std::istringstream again(ini);
    bool window = false;
    while (std::getline(again, line)) {
        if (!line.empty() && line[0] == '[') window = line.rfind("[Window]", 0) == 0;
        if (window && line.rfind("DockId=0x", 0) == 0
            && !nodes.count(std::strtoul(line.c_str() + 9, nullptr, 16)))
            continue;
        out += line;
        out += '\n';
    }
    return out;
}

std::vector<std::string> Store::list() const {
    std::vector<std::string> names;
    if (dir_.empty()) return names;
    std::error_code ec;
    for (fs::directory_iterator it(neost::u8::path(dir_), ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->path().extension() != kExt) continue;
        std::ifstream f(it->path(), std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        std::string name;
        Snapshot s;
        if (parse(ss.str(), name, s)) names.push_back(name);
    }
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) {
            return std::tolower(static_cast<unsigned char>(x)) < std::tolower(static_cast<unsigned char>(y));
        });
    });
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return names;
}

bool Store::save(const std::string& name, const Snapshot& s, std::string& err) const {
    if (!validName(name)) { err = "A layout name has 1 to 40 characters, without / or \\"; return false; }
    if (dir_.empty()) { err = "No configuration folder: layouts cannot be saved"; return false; }
    std::error_code ec;
    fs::create_directories(neost::u8::path(dir_), ec);
    const std::string text = serialize(name, s);
    std::string why;
    const std::string path = neost::u8::string(pathOf(dir_, name));
    if (!neost::hostfile::replaceContents(path, reinterpret_cast<const uint8_t*>(text.data()), text.size(), why)) {
        err = "Could not write " + path + (why.empty() ? "" : ": " + why);
        return false;
    }
    return true;
}

bool Store::load(const std::string& name, Snapshot& s) const {
    if (dir_.empty() || !validName(name)) return false;
    std::ifstream f(pathOf(dir_, name), std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    std::string read;
    return parse(ss.str(), read, s);
}

bool Store::remove(const std::string& name) const {
    if (dir_.empty() || !validName(name)) return false;
    std::error_code ec;
    return fs::remove(pathOf(dir_, name), ec);
}

std::optional<Snapshot> Undo::swap(Snapshot current) {
    if (!kept_) return std::nullopt;
    std::optional<Snapshot> out = std::move(kept_);
    kept_ = std::move(current);
    return out;
}

}  // namespace neost::layouts
