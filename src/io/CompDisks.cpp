// =============================================================================
//  CompDisks.cpp — Lecture du catalogue CompDisks et correspondance des images.
//  Voir CompDisks.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/CompDisks.hpp"
#include "util/Utf8Io.hpp"
#include "util/Crc32.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace neost {
namespace {

std::string lowerAscii(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Nom de fichier sans dossier ni extension, en minuscules.
std::string stemOf(const std::string& path) {
    std::size_t a = path.find_last_of("/\\");
    std::string base = (a == std::string::npos) ? path : path.substr(a + 1);
    const std::size_t dot = base.find_last_of('.');
    if (dot != std::string::npos && dot > 0) base.resize(dot);
    return lowerAscii(base);
}

// FOF_025 et fof025 ont les mêmes groupes ; pp_13_4 et pp_134 en ont des
// différents. Garder les groupes séparés évite de confondre deux éditions.
std::string normalizedStem(const std::string& stem) {
    std::string key;
    for (std::size_t i = 0; i < stem.size();) {
        const unsigned char c = stem[i];
        if (c == '_' || c == '-' || c == ' ') { ++i; continue; }
        const bool digit = std::isdigit(c);
        if (!digit && !std::isalpha(c)) return {};
        std::size_t end = i + 1;
        while (end < stem.size()) {
            const unsigned char next = stem[end];
            if (!(digit ? std::isdigit(next) : std::isalpha(next))) break;
            ++end;
        }
        if (digit) while (i + 1 < end && stem[i] == '0') ++i;
        key.append(stem, i, end - i);
        key += '-';
        i = end;
    }
    return key;
}

// Les catalogues SuperGAU utilisent GAU_001 ou le nom long, éventuellement
// suivi des marques TOSEC. Les autres séries SuperGAU ont leurs propres numéros.
std::string normalizedSuperGauStem(const std::string& stem) {
    if (stem.compare(0, 8, "supergau") != 0) return {};
    const std::string decoration = " (19xx)(supergau)";
    const auto tag = stem.find(decoration, 8);
    if (tag != std::string::npos) {
        const auto suffix = tag + decoration.size();
        if (suffix != stem.size() && (stem[suffix] != '[' || stem.back() != ']')) return {};
    }
    const auto key = normalizedStem(stem.substr(0, tag));
    const std::string prefix = "supergau-compilation-";
    if (key.compare(0, prefix.size(), prefix) != 0) return {};
    const auto number = key.substr(prefix.size());
    if (number.size() < 2 || number.size() > 4 || number.back() != '-'
        || number.find_first_not_of("0123456789") != number.size() - 1) return {};
    return "gau-" + number;
}

bool readText(const std::string& path, std::string& text) {
    std::ifstream input(neost::u8::path(path), std::ios::binary);
    if (!input) return false;
    std::ostringstream stream;
    stream << input.rdbuf();
    text = stream.str();
    return !input.bad();
}

// Lecteur JSON limité : objet { nom: { clé: "chaîne", … }, … }. Les échappements
// \" \\ \/ \b \f \n \r \t \uXXXX sont rendus en UTF-8 (paires de substitution comprises).
class Reader {
public:
    explicit Reader(const std::string& s) : s_(s) {
        if (s_.compare(0, 3, "\xEF\xBB\xBF") == 0) i_ = 3;
    }
    bool fail() const { return fail_; }

    void ws() { while (i_ < s_.size() && isSpace(s_[i_])) ++i_; }
    bool eat(char c) { ws(); return take(c); }
    bool peek(char c) { ws(); return i_ < s_.size() && s_[i_] == c; }
    bool atEnd() { ws(); return i_ == s_.size(); }

    std::string str() {
        std::string out;
        if (!eat('"')) { fail_ = true; return out; }
        while (i_ < s_.size() && !fail_) {
            char c = s_[i_++];
            if (c == '"') return out;
            if (static_cast<unsigned char>(c) < 0x20) break;
            if (c != '\\') { out += c; continue; }
            if (i_ == s_.size()) break;
            switch (c = s_[i_++]) {
                case '"': case '\\': case '/': out += c; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned cp = hex4();
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        if (!take('\\') || !take('u')) { fail_ = true; break; }
                        const unsigned lo = hex4();
                        if (lo < 0xDC00 || lo > 0xDFFF) { fail_ = true; break; }
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        fail_ = true;
                        break;
                    }
                    if (!fail_) utf8(out, cp);
                    break;
                }
                default: fail_ = true; break;
            }
        }
        fail_ = true;
        return {};
    }

    // Les champs inconnus peuvent contenir des valeurs JSON de toute forme.
    void skipValue() {
        ws();
        if (i_ == s_.size()) { fail_ = true; return; }
        const char c = s_[i_];
        if (c == '"') { str(); return; }
        if (c == '{' || c == '[') {
            const char close = (c == '{') ? '}' : ']';
            ++i_;
            if (eat(close)) return;
            do {
                if (c == '{') { str(); if (fail_ || !eat(':')) { fail_ = true; return; } }
                skipValue();
            } while (!fail_ && eat(','));
            if (!eat(close)) fail_ = true;
            return;
        }
        for (const char* literal : {"true", "false", "null"}) {
            const auto len = std::char_traits<char>::length(literal);
            if (s_.compare(i_, len, literal) == 0) { i_ += len; return; }
        }
        take('-');
        if (!take('0') && !digits()) { fail_ = true; return; }
        if (take('.') && !digits()) { fail_ = true; return; }
        if (take('e') || take('E')) {
            if (!take('+')) take('-');
            if (!digits()) fail_ = true;
        }
    }

private:
    static bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
    bool take(char c) {
        if (i_ == s_.size() || s_[i_] != c) return false;
        ++i_;
        return true;
    }
    bool digits() {
        const auto start = i_;
        while (i_ < s_.size() && s_[i_] >= '0' && s_[i_] <= '9') ++i_;
        return i_ != start;
    }
    unsigned hex4() {
        unsigned v = 0;
        for (int k = 0; k < 4; ++k) {
            if (i_ >= s_.size()) { fail_ = true; return 0; }
            const char h = s_[i_++];
            v <<= 4;
            if (h >= '0' && h <= '9') v |= unsigned(h - '0');
            else if (h >= 'a' && h <= 'f') v |= unsigned(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') v |= unsigned(h - 'A' + 10);
            else { fail_ = true; return 0; }
        }
        return v;
    }
    static void utf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += char(cp);
        else if (cp < 0x800) { o += char(0xC0 | (cp >> 6)); o += char(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { o += char(0xE0 | (cp >> 12)); o += char(0x80 | ((cp >> 6) & 0x3F)); o += char(0x80 | (cp & 0x3F)); }
        else { o += char(0xF0 | (cp >> 18)); o += char(0x80 | ((cp >> 12) & 0x3F));
               o += char(0x80 | ((cp >> 6) & 0x3F)); o += char(0x80 | (cp & 0x3F)); }
    }
    const std::string& s_;
    std::size_t i_ = 0;
    bool fail_ = false;
};

// Préfixe alphabétique commun aux noms d'équipe et de fichier.
std::string diskLetters(const std::string& text) {
    std::string raw;
    for (unsigned char c : text) {
        if (std::isalpha(c)) raw += static_cast<char>(std::tolower(c));
    }
    for (const char* w : {"disk", "menu"}) {
        const std::size_t p = raw.size() >= 4 ? raw.rfind(w) : std::string::npos;
        if (p != std::string::npos && p + 4 == raw.size() && p > 0) raw.resize(p);
    }
    return raw;
}

}  // namespace

void splitDiskName(const std::string& stem, std::string& letters, int& number) {
    number = -1;
    // Dernier groupe de chiffres : « pp_001 » → 1, « fuzcd077 » → 77, « disk 12b » → 12.
    std::size_t end = stem.size();
    while (end > 0 && !std::isdigit(static_cast<unsigned char>(stem[end - 1]))) --end;
    std::size_t beg = end;
    while (beg > 0 && std::isdigit(static_cast<unsigned char>(stem[beg - 1]))) --beg;
    if (beg < end && end - beg <= 6) number = std::stoi(stem.substr(beg, end - beg));
    letters = diskLetters(end ? stem.substr(0, beg) : stem);
}

bool CompDiskCatalog::load(const std::string& path) {
    std::string json;
    return readText(path, json) && loadFromText(json);
}

bool CompDiskCatalog::loadSupplement(const std::string& path) {
    std::string json;
    return readText(path, json) && readCatalogue(json, true);
}

bool CompDiskCatalog::loadFromText(const std::string& json) {
    return readCatalogue(json, false);
}

bool CompDiskCatalog::readCatalogue(const std::string& json, bool supplement) {
    struct Row {
        CompDiskInfo info;
        std::string file;
        std::string alias;
    };
    std::vector<Row> parsed;
    Reader r(json);
    if (!r.eat('{')) return false;
    while (!r.peek('}')) {
        const std::string name = r.str();
        if (r.fail() || !r.eat(':')) return false;
        if (!r.peek('{')) {
            r.skipValue();
            if (r.fail()) return false;
            if (!r.eat(',')) break;
            if (r.peek('}')) return false;
            continue;
        }
        r.eat('{');
        Row row;
        row.info.name = name;
        if (!r.eat('}')) {
            do {
                const std::string key = r.str();
                if (r.fail() || !r.eat(':')) return false;
                if (!r.peek('"')) { r.skipValue(); continue; }
                const std::string val = r.str();
                if (key == "Games") row.info.games = val;
                else if (key == "Team") row.info.team = val;
                else if (key == "File") row.file = val;
                else if (key == "Alias") row.alias = val;
            } while (!r.fail() && r.eat(','));
            if (r.fail() || !r.eat('}')) return false;
        }
        parsed.push_back(std::move(row));
        if (!r.eat(',')) break;
        if (r.peek('}')) return false;
    }
    if (!r.eat('}') || !r.atEnd()) return false;
    if (!supplement) {
        entries_.clear();
        byStem_.clear();
        byNormalizedStem_.clear();
        fileKeys_.clear();
        teamKeys_.clear();
        byNumber_.clear();
    }
    for (auto& [info, file, alias] : parsed) {
        const auto idx = entries_.size();
        const auto st = stemOf(file);
        auto indexStem = [&](const std::string& stem) {
            if (stem.empty()) return;
            byStem_.emplace(stem, idx);                     // premier gardé en cas de doublon exact
            const auto key = normalizedStem(stem);
            if (key.empty()) return;
            auto& matches = byNormalizedStem_[key];
            if (matches.empty() || matches.back() != idx) matches.push_back(idx);
        };
        indexStem(st);
        indexStem(stemOf(alias));
        if (supplement) {
            fileKeys_.push_back({{}, -1});
            teamKeys_.push_back({{}, -1});
            entries_.push_back(std::move(info));
            continue;
        }
        Key fk, tk;
        splitDiskName(st, fk.letters, fk.number);
        // Équipe + numéro du NOM (« Fuzion Disk 77 ») : rattrape les fichiers nommés
        // d'après l'équipe plutôt que d'après le fichier d'origine.
        std::string nm;
        splitDiskName(info.name, nm, tk.number);
        if (lowerAscii(info.name) == lowerAscii(info.team)) tk.number = -1;
        tk.letters = diskLetters(info.team);
        fileKeys_.push_back(fk);
        teamKeys_.push_back(tk);
        if (fk.number >= 0) byNumber_[fk.number].push_back(idx);
        if (tk.number >= 0 && tk.number != fk.number) byNumber_[tk.number].push_back(idx);
        entries_.push_back(std::move(info));
    }
    return true;
}

bool CompDiskCatalog::loadLgdIndex(const std::string& path) {
    return loadLocalIndex(path, lgdByPath_);
}

bool CompDiskCatalog::loadLegendIndex(const std::string& path) {
    return loadLocalIndex(path, legendByPath_);
}

bool CompDiskCatalog::loadLocalIndex(const std::string& path, LocalIndex& index) {
    namespace fs = std::filesystem;
    LocalIndex parsed;
    std::ifstream input(neost::u8::path(path));
    std::string line;
    if (!std::getline(input, line)) return false;
    const std::string header = "disque\tgroupe\tnom (CompDisks)\tlogiciels\tsource\tremarque";
    if (line != header && line != header + '\r') return false;

    const fs::path directory = fs::path(path).parent_path();
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string image;
        CompDiskInfo info;
        if (!std::getline(row, image, '\t') || !std::getline(row, info.team, '\t')
            || !std::getline(row, info.name, '\t') || !std::getline(row, info.games, '\t')
            || info.games.empty()) continue;
        const auto relative = fs::path(image).lexically_normal();
        if (relative.empty() || relative.has_root_path() || *relative.begin() == "..") continue;
        if (info.name.empty()) info.name = relative.stem().string();
        std::replace(info.team.begin(), info.team.end(), '_', ' ');
        for (std::size_t pos = 0; (pos = info.games.find(" ; ", pos)) != std::string::npos; ++pos) {
            info.games.replace(pos, 3, ", ");
        }
        parsed.try_emplace((directory / relative).lexically_normal().generic_string(), std::move(info));
    }
    if (input.bad()) return false;
    index.swap(parsed);
    return true;
}

const CompDiskInfo* CompDiskCatalog::find(const std::string& imagePath) const {
    if (!legendByPath_.empty()) {
        const auto path = std::filesystem::path(imagePath).lexically_normal().generic_string();
        if (const auto it = legendByPath_.find(path); it != legendByPath_.end()) return &it->second;
    }
    if (const auto* info = findCatalogue(imagePath)) return info;
    if (!lgdByPath_.empty()) {
        const auto path = std::filesystem::path(imagePath).lexically_normal().generic_string();
        if (const auto it = lgdByPath_.find(path); it != lgdByPath_.end()) return &it->second;
    }
    return findFingerprint(imagePath);
}

bool CompDiskCatalog::loadFingerprints(const std::string& path) {
    std::ifstream input(neost::u8::path(path));
    std::string line;
    if (!std::getline(input, line)) return false;
    const std::string header = "extension\ttaille\tcrc32\tsource\tnom\tlogiciels";
    if (line != header && line != header + '\r') return false;
    decltype(fingerprints_) parsed;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream row(line);
        std::string extension, size, crc;
        CompDiskInfo info;
        if (!std::getline(row, extension, '\t') || !std::getline(row, size, '\t')
            || !std::getline(row, crc, '\t') || !std::getline(row, info.team, '\t')
            || !std::getline(row, info.name, '\t') || info.name.empty()) return false;
        std::getline(row, info.games);
        uint32_t checksum;
        const auto result = std::from_chars(crc.data(), crc.data() + crc.size(), checksum, 16);
        if (crc.size() != 8 || result.ec != std::errc{} || result.ptr != crc.data() + crc.size())
            return false;
        if (!parsed[extension + ":" + size].emplace(checksum, std::move(info)).second) return false;
    }
    if (input.bad()) return false;
    fingerprintCache_.clear();
    fingerprints_.swap(parsed);
    return true;
}

const CompDiskInfo* CompDiskCatalog::findFingerprint(const std::string& imagePath) const {
    namespace fs = std::filesystem;
    if (fingerprints_.empty()) return nullptr;
    const fs::path path(imagePath);
    const auto extension = lowerAscii(path.extension().string());
    if (extension != ".st" && extension != ".stx" && extension != ".ipf") return nullptr;
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (ec || size == 0 || size > (8u << 20)) return nullptr;
    const auto group = fingerprints_.find(extension + ":" + std::to_string(size));
    if (group == fingerprints_.end()) return nullptr;
    const auto modified = fs::last_write_time(path, ec);
    if (ec) return nullptr;
    uint32_t checksum;
    if (const auto cached = fingerprintCache_.find(imagePath); cached != fingerprintCache_.end()
        && cached->second.size == size && cached->second.modified == modified) {
        checksum = cached->second.checksum;
    } else {
        std::ifstream input(neost::u8::path(path), std::ios::binary);
        std::vector<uint8_t> bytes(static_cast<std::size_t>(size));
        if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size))
            || input.peek() != std::char_traits<char>::eof() || input.bad()) return nullptr;
        checksum = neost::crc32(bytes.data(), bytes.size());
        fingerprintCache_.insert_or_assign(imagePath, FingerprintCache{size, modified, checksum});
    }
    const auto it = group->second.find(checksum);
    return it == group->second.end() ? nullptr : &it->second;
}

const CompDiskInfo* CompDiskCatalog::findCatalogue(const std::string& imagePath) const {
    const std::string st = stemOf(imagePath);
    if (auto it = byStem_.find(st); it != byStem_.end()) return &entries_[it->second];
    auto key = normalizedSuperGauStem(st);
    if (key.empty()) key = normalizedStem(st);
    if (auto it = byNormalizedStem_.find(key); it != byNormalizedStem_.end()) {
        if (it->second.size() == 1) return &entries_[it->second.front()];
        return nullptr;
    }
    std::string letters; int number;
    splitDiskName(st, letters, number);
    if (number < 0 || letters.size() < 2) return nullptr;
    const auto it = byNumber_.find(number);
    if (it == byNumber_.end()) return nullptr;
    auto compatible = [&](const Key& k) {
        if (k.number != number || k.letters.size() < 2) return false;
        const std::string& a = k.letters;
        // Un préfixe de l'autre (« fuz » / « fuzcd », « automation » / « auto »), 3 lettres au moins
        // pour le plus court : « pp » seul resterait trop ambigu.
        const std::size_t n = std::min(a.size(), letters.size());
        return n >= 3 && a.compare(0, n, letters, 0, n) == 0;
    };
    const CompDiskInfo* found = nullptr;
    std::size_t foundIdx = 0;
    for (const std::size_t idx : it->second) {
        if (!compatible(fileKeys_[idx]) && !compatible(teamKeys_[idx])) continue;
        if (found && idx != foundIdx) return nullptr;      // ambigu : rien plutôt que faux
        found = &entries_[idx];
        foundIdx = idx;
    }
    return found;
}

}  // namespace neost
