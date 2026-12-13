// Titre lisible d'une image : « Blood Money (1989)(Psygnosis)[a].st » → « Blood Money » et « (1989)(Psygnosis)[a] st ».
// Rien n'est perdu : ce qui sort du titre va dans `rest`, qui distingue deux versions ou deux disquettes.
// (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once
#include <string>

namespace neost {

struct MediaTitle { std::string title, rest; };

inline MediaTitle mediaTitle(const std::string& file) {
    auto trim = [](std::string s) {
        const auto a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
        return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    MediaTitle t;
    const auto dot = file.rfind('.');
    const bool hasExt = dot != std::string::npos && dot > 0 && file.size() - dot <= 5 && file.find(' ', dot) == std::string::npos;
    const std::string stem = hasExt ? file.substr(0, dot) : file;
    const auto cut = stem.find_first_of("([");
    t.title = trim(stem.substr(0, cut));
    for (char& c : t.title) if (c == '_') c = ' ';
    t.title = trim(t.title);
    if (cut != std::string::npos) t.rest = stem.substr(cut);
    if (t.title.empty()) { t.title = stem; t.rest.clear(); }
    if (hasExt) t.rest += (t.rest.empty() ? "" : " ") + file.substr(dot + 1);
    return t;
}

}  // namespace neost
