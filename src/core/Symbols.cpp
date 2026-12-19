// Symbols.cpp — cf. Symbols.hpp. Parseurs nm-style + DRI/GST (exécutable TOS).
#include "core/Symbols.hpp"
#include "util/Utf8Io.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {
std::string lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}
uint16_t be16(const uint8_t* p) { return (uint16_t(p[0]) << 8) | p[1]; }
uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}
} // namespace

void SymbolTable::clear() { syms_.clear(); byName_.clear(); files_.clear(); lines_.clear(); }

void SymbolTable::finalize() {
    std::stable_sort(syms_.begin(), syms_.end(),
                     [](const Sym& a, const Sym& b) { return a.addr < b.addr; });
    byName_.clear();
    for (const auto& s : syms_) byName_.emplace(lower(s.name), s.addr);   // 1er gagne
}

bool SymbolTable::load(const std::string& path, uint32_t baseOffset, uint32_t addressMask) {
    std::ifstream f(neost::u8::path(path), std::ios::binary);
    if (!f) return false;
    // ⚠ On ne vide PAS ici : un parsing qui échoue détruirait une table valide sans que
    // l'appelant (la GUI ignore le retour) puisse le dire. On charge dans une table
    // TEMPORAIRE et on n'échange qu'en cas de succès — cf. plus bas.

    uint8_t magic[4] = {0, 0, 0, 0};
    f.read(reinterpret_cast<char*>(magic), 4);
    f.close();
    // $601A = branche courte de tête d'un exécutable TOS → symboles DRI/GST embarqués.
    SymbolTable tmp;
    tmp.addressMask_ = addressMask;
    const bool ok = neost::elfdebug::isElf(magic, 4) ? tmp.loadElf(path, baseOffset)
                  : (magic[0] == 0x60 && magic[1] == 0x1A)
                  ? tmp.loadTosProgram(path, baseOffset)
                  : tmp.loadSymText(path);
    if (!ok) { lastError_ = tmp.lastError_; return false; }   // table courante intacte
    *this = std::move(tmp);             // remplace (ne CUMULE pas : recharger doublait le compte)
    return true;
}

// nm-style : « ADDR [TYPE] NAME ». On lit le 1er token comme adresse hex (accepte le
// préfixe 0x) et le DERNIER token comme nom (le type au milieu, s'il existe, est ignoré).
// Lignes vides ignorées. '#' ou ';' en début de token introduit un commentaire.
bool SymbolTable::loadSymText(const std::string& path) {
    std::ifstream f(neost::u8::path(path));
    if (!f) return false;
    std::string line;
    size_t added = 0;
    bool firstLine = true;
    while (std::getline(f, line)) {
        if (firstLine && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        firstLine = false;
        // Retire un éventuel '\r' final (fichiers CRLF).
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ss(line);
        std::vector<std::string> tok;
        std::string t;
        while (ss >> t) {
            if (t[0] == '#' || t[0] == ';') break;
            tok.push_back(t);
        }
        if (tok.size() < 2) continue;                 // besoin adresse + nom
        const char* as = tok[0].c_str();
        if (as[0] == '0' && (as[1] == 'x' || as[1] == 'X')) as += 2;
        const char* end = tok[0].data() + tok[0].size();
        uint32_t v;
        const auto parsed = std::from_chars(as, end, v, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != end) continue;
        syms_.push_back({ tok.back(), v & addressMask_ });
        ++added;
    }
    finalize();
    return added > 0;
}

// Exécutable TOS (GEMDOS) : en-tête 28 o (magic, tailles text/data/bss, taille symtab…),
// puis TEXT, DATA, table des SYMBOLES, table de relocation. Symbole DRI = 14 o :
// 8 o nom (complété d'espaces), 2 o type, 4 o valeur. Extension GST : quand
// (type & 0x0048) == 0x0048, l'entrée SUIVANTE (14 o) prolonge le nom.
bool SymbolTable::loadTosProgram(const std::string& path, uint32_t base) {
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) return false;
    const std::streamoff sz = f.tellg();
    if (sz < 28) return false;

    // On lit d'abord le SEUL en-tête, puis la seule table des symboles — jamais le fichier
    // entier. Auparavant un `vector<uint8_t> buf(sz)` avalait tout avant même de vérifier
    // le magic : un exécutable TOS de 3 Go (ou un fichier creux commençant par $601A)
    // faisait 3,1 Go de RSS et 9,5 s de gel du thread GUI, et sous quota mémoire le
    // std::bad_alloc n'était rattrapé par personne (SIGABRT).
    uint8_t hdr[28];
    f.seekg(0);
    f.read(reinterpret_cast<char*>(hdr), 28);
    if (f.gcount() != 28) return false;

    if (be16(&hdr[0]) != 0x601A) return false;
    const uint32_t textSize = be32(&hdr[2]);
    const uint32_t dataSize = be32(&hdr[6]);
    const uint32_t symSize  = be32(&hdr[14]);
    const uint64_t symStart = uint64_t(28) + textSize + dataSize;
    if (symStart + symSize > uint64_t(sz)) return false;   // en-tête incohérent
    if (symSize == 0) return true;                    // pas de symboles : succès « à vide »
    if (symSize % 14 != 0) return false;
    // Plafond de bon sens : 14 octets par symbole, donc 64 Mo ≈ 4,8 millions de symboles.
    // Au-delà, l'en-tête est fantaisiste — on refuse plutôt que d'allouer sur sa parole.
    static constexpr uint32_t kMaxSymTable = 64u * 1024u * 1024u;
    if (symSize > kMaxSymTable) return false;

    std::vector<uint8_t> sym_(static_cast<size_t>(symSize));
    f.seekg(static_cast<std::streamoff>(symStart));
    f.read(reinterpret_cast<char*>(sym_.data()), static_cast<std::streamsize>(symSize));
    if (static_cast<uint64_t>(f.gcount()) != symSize) return false;   // lecture courte
    const uint8_t* const symBase = sym_.data();

    // vlink écrit DATA/BSS relativement à leur section, Devpac et vlink
    // -tos-textbased les rapportent à TEXT. Le format ne distingue pas les deux.
    // Une valeur en amont de sa section révèle la première convention pour toute
    // la table. Pour une table ambiguë, conserver la convention historique TEXT.
    constexpr uint16_t sectionMask = 0x0F00, data = 0x0400, bss = 0x0100, text = 0x0200;
    const uint64_t bssStart = uint64_t(textSize) + dataSize;
    bool sectionRelative = false;
    for (uint32_t off = 0; off < symSize; off += 14) {
        const uint16_t type = be16(symBase + off + 8);
        const uint32_t val = be32(symBase + off + 10);
        const uint16_t section = type & sectionMask;
        if ((section == data && val < textSize) || (section == bss && val < bssStart))
            sectionRelative = true;
        if ((type & 0x0048) == 0x0048) {
            off += 14;
            if (off == symSize) return false;
        }
    }

    size_t added = 0;
    for (uint32_t off = 0; off + 14 <= symSize; off += 14) {
        const uint8_t* e = symBase + off;
        const uint16_t type = be16(e + 8);
        const uint32_t val  = be32(e + 10);
        // Nom : 8 caractères, complétés d'espaces/zéros.
        char name[9] = {0};
        std::memcpy(name, e, 8);
        for (int i = 7; i >= 0 && (name[i] == ' ' || name[i] == '\0'); --i) name[i] = '\0';
        std::string sym(name);
        // Nom étendu GST : l'entrée suivante (14 o) donne 14 caractères de plus.
        if ((type & 0x0048) == 0x0048) {
            const uint8_t* n2 = symBase + off + 14;
            char ext[15] = {0};
            std::memcpy(ext, n2, 14);
            for (int i = 13; i >= 0 && (ext[i] == ' ' || ext[i] == '\0'); --i) ext[i] = '\0';
            sym += ext;
            off += 14;                                // consomme l'entrée de continuation
        }
        if (sym.empty()) continue;
        uint32_t addr = val;
        switch (type & sectionMask) {
        case text: addr += base; break;
        case data: addr += base + (sectionRelative ? textSize : 0); break;
        case bss:  addr += base + (sectionRelative ? uint32_t(bssStart) : 0); break;
        case 0:
            if (!(type & 0x4000)) continue;            // registre ou entrée sans adresse
            break;                                     // valeur absolue (EQU)
        default: continue;                             // externe ou type inconnu
        }
        syms_.push_back({ std::move(sym), addr & addressMask_ });
        ++added;
    }
    finalize();
    return added > 0;
}

bool SymbolTable::lookup(const std::string& name, uint32_t& outAddr) const {
    const auto it = byName_.find(lower(name));
    if (it == byName_.end()) return addressOfLine(name, outAddr);   // « fichier.c:ligne »
    outAddr = it->second;
    return true;
}

bool SymbolTable::loadElf(const std::string& path, uint32_t base) {
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) { lastError_ = "Cannot open " + path; return false; }
    const std::streamoff sz = f.tellg();
    if (sz <= 0 || sz > (std::streamoff(256) << 20)) { lastError_ = "ELF file too large"; return false; }
    std::vector<uint8_t> data(static_cast<size_t>(sz));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(data.data()), sz);
    neost::elfdebug::Info info;
    if (!f || !neost::elfdebug::read(data, base, info, lastError_)) return false;
    for (auto& s : info.symbols) syms_.push_back({std::move(s.name), s.addr & addressMask_});
    files_ = std::move(info.files);
    lines_ = std::move(info.lines);
    for (auto& l : lines_) l.addr &= addressMask_;
    finalize();
    return true;
}

bool SymbolTable::lineFor(uint32_t addr, std::string& file, uint32_t& line, bool* exact) const {
    addr &= addressMask_;
    auto it = std::upper_bound(lines_.begin(), lines_.end(), addr,
                               [](uint32_t a, const neost::elfdebug::LineRow& r) { return a < r.addr; });
    if (it == lines_.begin()) return false;
    --it;
    // À adresse égale, la DERNIÈRE ligne qui commence là : les précédentes ne couvrent aucun
    // octet (gcc en pose plusieurs à la même adresse : en-tête de fonction, code en ligne),
    // comme addr2line ; elle passe avant la fin d'une séquence voisine.
    auto first = it;
    while (first != lines_.begin() && (first - 1)->addr == it->addr) --first;
    for (auto k = it + 1; k != first;) if (!(--k)->end) { it = k; break; }
    if (it->end || it->file >= files_.size()) return false;
    file = files_[it->file];
    line = it->line;
    if (exact) *exact = it->addr == addr;
    return true;
}

bool SymbolTable::addressOfLine(const std::string& spec, uint32_t& outAddr) const {
    const std::size_t colon = spec.rfind(':');
    if (lines_.empty() || colon == std::string::npos || colon == 0 || colon + 1 >= spec.size()) return false;
    uint32_t want = 0;
    for (std::size_t k = colon + 1; k < spec.size(); ++k) {
        if (spec[k] < '0' || spec[k] > '9' || want > 10000000) return false;
        want = want * 10 + uint32_t(spec[k] - '0');
    }
    const std::string name = lower(spec.substr(0, colon));
    std::vector<bool> match(files_.size());
    for (std::size_t k = 0; k < files_.size(); ++k) {
        const std::string f = lower(files_[k]);
        match[k] = f == name || (f.size() > name.size() && f.compare(f.size() - name.size(), name.size(), name) == 0
                                 && (f[f.size() - name.size() - 1] == '/' || f[f.size() - name.size() - 1] == '\\'));
    }
    // La première ligne ≥ `want` qui a du code ; à ligne égale, un début d'instruction de source
    // (is_stmt) puis la plus basse adresse.
    const neost::elfdebug::LineRow* best = nullptr;
    for (const auto& r : lines_) {
        if (r.end || r.file >= files_.size() || !match[r.file] || r.line < want) continue;
        if (!best || r.line < best->line
            || (r.line == best->line && (r.stmt != best->stmt ? r.stmt : r.addr < best->addr))) best = &r;
    }
    if (!best) return false;
    outAddr = best->addr;
    return true;
}

std::string SymbolTable::nameFor(uint32_t addr, uint32_t* outOffset) const {
    if (syms_.empty()) return {};
    addr &= addressMask_;
    // Dernier symbole d'adresse ≤ addr (syms_ trié par adresse).
    auto it = std::upper_bound(syms_.begin(), syms_.end(), addr,
                               [](uint32_t a, const Sym& s) { return a < s.addr; });
    if (it == syms_.begin()) return {};               // aucun symbole ≤ addr
    const uint32_t nearest = (it - 1)->addr;
    // À adresse égale, le nom déclaré en premier reste celui du désassemblage.
    it = std::lower_bound(syms_.begin(), it, nearest,
                          [](const Sym& sym, uint32_t a) { return sym.addr < a; });
    if (outOffset) *outOffset = addr - it->addr;
    return it->name;
}
