// Logique pure derrière l'interface : titres de la bibliothèque, fichier AVI. (c) 2026 VERHILLE Arnaud — projet NeoST.
#include <cstdint>
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <regex>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <vector>

#include "gui/SettingsIndex.hpp"
#include "io/MediaScan.hpp"
#include "util/AviWriter.hpp"
#include "util/MediaTitle.hpp"

namespace {
int g_checks = 0, g_fail = 0;
void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fail; std::printf("  FAIL %s\n", what); }
}
uint32_t le32(const std::vector<uint8_t>& b, std::size_t i) {
    return i + 4 <= b.size() ? uint32_t(b[i]) | uint32_t(b[i + 1]) << 8 | uint32_t(b[i + 2]) << 16 | uint32_t(b[i + 3]) << 24 : 0;
}
bool tag(const std::vector<uint8_t>& b, std::size_t i, const char* t) { return i + 4 <= b.size() && !std::memcmp(&b[i], t, 4); }

void testTitles() {
    using neost::mediaTitle;
    auto is = [](const char* file, const char* title, const char* rest) {
        const auto t = mediaTitle(file);
        return t.title == title && t.rest == rest;
    };
    check(is("Blood Money (1989)(Psygnosis)[cr Delight].st", "Blood Money", "(1989)(Psygnosis)[cr Delight] st"), "TOSEC name");
    check(is("cuddly_demos.msa", "cuddly demos", "msa"), "underscores");
    check(is("Lethal Xcess (Disk 2 of 2).stx", "Lethal Xcess", "(Disk 2 of 2) stx"), "disk number is kept");
    check(is("(unnamed).st", "(unnamed)", "st"), "a name made of brackets stays whole");
    check(is("gemdos", "gemdos", ""), "folder without extension");
    check(is("cumana OS-9.stc", "cumana OS-9", "stc"), "short extension");
    check(is("Mr. Do", "Mr. Do", ""), "a full stop inside a name is not always an extension");
    check(is("", "", ""), "empty name");
}

void testAvi() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::string path = (neost::testtmp::root(ec) / "neost-selftest.avi").string();
    neost::AviWriter avi;
    check(!avi.video(nullptr, 0) && !avi.close(), "closed writer refuses everything");
    check(!avi.open(path, 0, 10, 50, 1, 48000) && !avi.open(path, 10, 10, 0, 1, 48000), "absurd sizes are refused");
    check(avi.open(path, 832, 570, 50053, 1000, 48000), "open");
    const uint8_t odd[5] = {0xFF, 0xD8, 1, 0xFF, 0xD9};
    const int16_t pcm[6] = {1, -2, 300, -400, 32767, -32768};
    check(avi.audio(pcm, 3) && avi.video(odd, 5) && avi.video(nullptr, 0) && avi.frames() == 2, "chunks");
    check(avi.close(), "close");
    std::ifstream f(path, std::ios::binary);
    const std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    f.close();
    fs::remove(path, ec);
    check(tag(b, 0, "RIFF") && le32(b, 4) == b.size() - 8 && tag(b, 8, "AVI "), "RIFF size covers the file");
    const std::size_t hdrl = le32(b, 16), movi = 12 + 8 + hdrl;
    check(tag(b, 12, "LIST") && tag(b, 20, "hdrl") && tag(b, 24, "avih") && le32(b, 24 + 8 + 16) == 2, "header: two frames");
    check(tag(b, movi, "LIST") && tag(b, movi + 8, "movi"), "movi where hdrl ends");
    const std::size_t idx = movi + 8 + le32(b, movi + 4);
    check(tag(b, idx, "idx1") && le32(b, idx + 4) == 48 && idx + 8 + 48 == b.size(), "index closes the file");
    bool entries = true;
    for (int i = 0; i < 3; ++i) {
        const std::size_t e = idx + 8 + std::size_t(i) * 16, at = movi + 8 + le32(b, e + 8);
        entries = entries && at + 8 <= b.size() && !std::memcmp(&b[e], &b[at], 4) && le32(b, e + 12) == le32(b, at + 4);
    }
    check(entries, "every index entry points to its chunk");
    const std::size_t first = movi + 12;
    check(tag(b, first, "01wb") && le32(b, first + 4) == 12 && b[first + 8 + 2] == 0xFE && b[first + 8 + 3] == 0xFF
              && b[first + 8 + 11] == 0x80, "little-endian samples");
}
void testGameDisks() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path dir = neost::testtmp::root(ec) / "neost-selftest-disks";
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto put = [&](const char* name) { std::ofstream(dir / name) << "x"; return (dir / name).string(); };
    const std::string two = put("Gods (1991)(Renegade)(Disk 2 of 2)[cr Elite].st"), one = put("Gods (1991)(Renegade)(Disk 1 of 2)[cr Elite].st");
    const std::string zip = put("Epic (Disk 1 of 2).zip");
    put("Epic (Disk 2 of 2).zip");
    put("Gods (1991)(Renegade)(Disk 2 of 2)[cr Elite].txt");
    const std::string menu = put("fuzcd077.msa"), alone = put("Vroom (1991).st"), b = put("Maupiti_b.st");
    put("fuzcd078.msa");
    put("Vroom (1991)[cr Elite].st");
    const std::string a = put("maupiti_a.st"), c = put("Maupiti_c.st");
    const auto groups = neost::groupLibraryDisks({two, b, one, c, a, menu, "fuzcd078.msa", "Game 1.st",
        "Game 2.st", "other/Maupiti_a.st", "Maupiti_b.zip", "", "Hero-D1.st", "Hero-D3.st",
        "Epic (Disk 1 of 2)[a].st", "Epic (Disk 2 of 2)[b].st", "X-D2.st", "X-D1.st"});
    check(groups.size() == 14 && groups[0] == std::vector<std::size_t>{2, 0} &&
          groups[1] == std::vector<std::size_t>{4, 1, 3} && groups.back() == std::vector<std::size_t>{17, 16},
          "library groups only explicit, contiguous disk sets of the same edition");
    std::size_t at = 9;
    auto set = neost::gameDisks(two, at);
    check(set.size() == 2 && at == 1 && set[0] == one && set[1] == two, "two disks of a game, in order, from the second");
    set = neost::gameDisks(b, at);
    check(set.size() == 3 && at == 1 && set[0] == a && set[2] == c, "three disks lettered a to c, whatever the case");
    check(neost::gameDisks(zip, at).size() == 2 && at == 0, "zipped disks group with zipped disks");
    check(neost::gameDisks(menu, at).size() == 1 && neost::gameDisks(alone, at).size() == 1,
          "two compilations, or a game and its crack, are not a set");
    check(neost::gameDisks((dir / "gone.st").string(), at).size() == 1 && at == 0, "a missing file is alone");
    fs::remove_all(dir, ec);
}

// L'expression de la 0.7.7+ (d6934d22c), gardée ici comme oracle du lecteur écrit à la main.
std::vector<std::vector<std::size_t>> groupByRegex(const std::vector<std::string>& paths) {
    namespace fs = std::filesystem;
    static const std::regex marker(R"((?:[^a-z0-9](?:disk|disc|side|face|d)[ _-]*)(0?[1-9]|[a-h])(?=$|[^a-z0-9])|_([a-h])$)");
    std::unordered_map<std::string, std::size_t> first;
    std::vector<std::vector<std::size_t>> groups;
    std::vector<int> rank(paths.size());
    for (std::size_t i = 0; i < paths.size(); ++i) {
        const fs::path file(paths[i]);
        std::string stem = file.stem().string(), ext = file.extension().string();
        for (auto& ch : stem) ch = char(std::tolower((unsigned char)ch));
        for (auto& ch : ext) ch = char(std::tolower((unsigned char)ch));
        std::smatch m;
        if (!stem.empty() && std::regex_search(stem, m, marker) && m.position() > 0) {
            const int part = m[1].matched ? 1 : 2;
            const char c = m.str(part).back();
            const bool letter = c >= 'a';
            rank[i] = letter ? c - 'a' + 1 : c - '0';
            stem.replace(m.position(part), m.length(part), letter ? "@letter" : "@number");
            const auto slot = first.emplace(file.parent_path().string() + "/" + stem + ext, groups.size());
            if (!slot.second) { groups[slot.first->second].push_back(i); continue; }
        }
        groups.push_back({i});
    }
    std::vector<std::vector<std::size_t>> out;
    for (auto& g : groups) {
        if (g.size() > 1) {
            std::stable_sort(g.begin(), g.end(), [&](auto a, auto b) { return rank[a] < rank[b]; });
            bool complete = true;
            for (std::size_t i = 0; i < g.size(); ++i) if (rank[g[i]] != int(i + 1)) complete = false;
            if (!complete) { for (auto i : g) out.push_back({i}); continue; }
        }
        out.push_back(std::move(g));
    }
    return out;
}

// Noms tirés au hasard autour des marqueurs : le lecteur rend les mêmes lots que
// l'expression.
void testLibraryGroupingOracle() {
    std::mt19937 rng(0x0778);
    const char* bits[] = {"disk", "Disc", "SIDE", "face", "d", "D", "_", "-", " ", "(", ")", "0", "1", "2", "9",
                          "a", "b", "h", "i", "x", "of", "é", "[a]"};
    std::vector<std::string> names;
    for (int i = 0; i < 6000; ++i) {
        std::string stem;
        const int parts = 1 + int(rng() % 7);
        for (int k = 0; k < parts; ++k) stem += bits[rng() % (sizeof bits / sizeof *bits)];
        names.push_back(std::string(rng() % 4 ? "lib/" : "lib/b/") + stem + (rng() % 3 ? ".st" : ".MSA"));
    }
    bool same = neost::groupLibraryDisks(names) == groupByRegex(names);
    for (std::size_t lo = 0; same && lo + 3 <= names.size(); lo += 3)
        same = neost::groupLibraryDisks({names.begin() + long(lo), names.begin() + long(lo + 3)})
            == groupByRegex({names.begin() + long(lo), names.begin() + long(lo + 3)});
    check(same, "library grouping agrees with its regular expression");

    std::vector<std::string> tosec;
    for (int i = 0; i < 600; ++i)
        tosec.push_back("Atari/TOSEC/Game " + std::to_string(i / 3) + " (1990)(Publisher)(Disk " +
                        std::to_string(i % 3 + 1) + " of 3)[cr Replicants][a].st");
    // Pas de chronomètre : un rapport de durées mesuré une fois échoue au hasard sur
    // une CI chargée, en Debug ou sous sanitizers. Le coût (pas de std::regex sur le
    // fil de l'interface) est garanti par le code ; ici, seul le résultat compte.
    check(neost::groupLibraryDisks(tosec).size() == 200 && groupByRegex(tosec).size() == 200,
          "a TOSEC set of three disks is one entry");
}

void testSettings() {
    auto first = [](const char* q) { for (const SettingEntry& s : kSettings) if (settingMatches(s, q)) return std::string(s.label); return std::string(); };
    check(first("colour theme") == "Accent" && first("cubase dongle") == "CARTRIDGE PORT KEY", "every typed word counts");
    check(first("MEMORY") == "ST-RAM" && first("zzz").empty(), "case is ignored, nonsense finds nothing");
    bool mono = false;
    for (const SettingEntry& s : kSettings) mono = mono || (settingMatches(s, "rom") && !std::strcmp(s.label, "Atari monitor"));
    check(!mono, "words match from their first letter");
}
}  // namespace

int testMediaUi() {
    g_checks = g_fail = 0;
    testTitles();
    testAvi();
    testGameDisks();
    testLibraryGroupingOracle();
    testSettings();
    std::printf("[media-ui] %d checks, %d FAIL\n", g_checks, g_fail);
    return g_fail;
}
