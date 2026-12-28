// =============================================================================
//  DisasmNav.cpp — cf. DisasmNav.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/DisasmNav.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace neost::dasmnav {

namespace {
void insertSorted(std::vector<uint32_t>& v, uint32_t a) {
    const auto it = std::lower_bound(v.begin(), v.end(), a);
    if (it != v.end() && *it == a) return;
    if (v.size() >= Memo::kCap) v.clear();
    v.insert(std::lower_bound(v.begin(), v.end(), a), a);
}
bool containsSorted(const std::vector<uint32_t>& v, uint32_t a) {
    return std::binary_search(v.begin(), v.end(), a);
}
}  // namespace

bool plausible68k(uint16_t op, uint16_t ext) {
    // Octet haut d'un immédiat d'un octet : nul, ou $FF quand l'assembleur étend le signe
    // (gas : `move.b #$80,$13(a2)` = 157C FF80 0013 dans EmuTOS 512 Ko, $E1540A, exécuté).
    const bool highOk = (ext & 0xFF00) == 0 || (ext & 0xFF00) == 0xFF00;
    // Groupe 0, taille octet (bits 7-6 = 00), donnée immédiate dans un mot d'extension :
    // ORI, ANDI, SUBI, ADDI, EORI, CMPI (.B, vers CCR compris) ; BTST/BCHG/BCLR/BSET
    // statiques (numéro de bit dans l'octet bas). MOVEP et les opérations de bits
    // dynamiques (bit 8 = 1) n'ont pas d'immédiat ; MOVES (0x0Exx, 68010+) a un autre mot.
    if ((op & 0xF000) == 0x0000 && !(op & 0x0100)) {
        const unsigned kind = (op >> 9) & 7u;
        const bool byteImm = (kind != 4 && kind != 7 && (op & 0x00C0) == 0) || kind == 4;
        if (byteImm && !highOk) return false;
        // Numéro de bit statique : 0-31 sur un registre, 0-7 en mémoire ([B] M68000PM/AD
        // rev. 1, BTST/BCHG/BCLR/BSET : « modulo 32 » et « modulo 8 ») ; plus grand, il
        // ne sort pas d'un assembleur (convention retenue ici).
        if (kind == 4 && (ext & 0xFF) > ((op & 0x0038) ? 7u : 31u)) return false;
    }
    // MOVE.B #imm,<ea>
    if ((op & 0xF03F) == 0x103C && !highOk) return false;
    return true;
}

Insn fromDisassembly(const char* text, int len, uint16_t op, uint16_t ext) {
    Insn i;
    const bool sane = len >= 2 && len <= 32 && !(len & 1);
    i.len = sane ? len : 2;
    i.valid = sane && text && std::strncmp(text, "dc.w", 4) != 0;
    i.likely = i.valid && plausible68k(op, ext);
    return i;
}

Limits limitsFor68000(uint32_t addressMask) {
    Limits l;
    l.hi = addressMask;
    l.maxLen = 10;      // MOVE.L abs.L,abs.L : opcode + 2 × 4 octets
    l.window = 64;
    return l;
}

Limits limitsFor68030(uint32_t addressMask) {
    Limits l;
    l.hi = addressMask;
    l.maxLen = 22;      // garde-fou de Cpu68k (heatInstrLength) : 2 à 22 octets
    l.window = 96;
    return l;
}

Listing::Listing(Decoder decode, Limits limits, Memo* memo)
    : decode_(std::move(decode)), lim_(limits), memo_(memo ? memo : &own_) {}

void Listing::addKnown(uint32_t addr) {
    if (addr < lim_.lo || addr > lim_.hi) return;
    insertSorted(memo_->known, addr);
}

void Listing::forceData(uint32_t addr) {
    insertSorted(memo_->dataWords, addr);
    cache_.erase(addr);
}

Insn Listing::at(uint32_t addr) {
    if (addr < lim_.lo || addr > lim_.hi) return {};
    const auto hit = cache_.find(addr);
    if (hit != cache_.end()) return hit->second;
    Insn i;
    if (containsSorted(memo_->dataWords, addr)) {
        i.data = true;                                       // len 2, invalide
    } else {
        i = decode_ ? decode_(addr) : Insn{};
        if (i.len < 2 || (i.len & 1)) i = Insn{};
        if (i.len > lim_.maxLen) i.valid = false;
        // Une instruction qui déborderait de l'espace d'adresses n'en est pas une.
        if (uint64_t(addr) + uint64_t(i.len) - 1 > lim_.hi) { i.valid = false; i.len = 2; }
        if (!i.valid) i.likely = false;
    }
    cache_.emplace(addr, i);
    return i;
}

uint32_t Listing::next(uint32_t addr) {
    const uint64_t n = uint64_t(addr) + uint64_t(at(addr).len);
    return n > lim_.hi ? addr : uint32_t(n);
}

bool Listing::chainTo(uint32_t from, uint32_t target, uint32_t& last, bool strict) {
    uint32_t a = from;
    while (a < target) {
        const Insn i = at(a);
        if (strict && !i.likely) return false;
        const uint64_t n = uint64_t(a) + uint64_t(i.len);
        if (n == target) { last = a; return true; }
        if (n > target) return false;
        a = uint32_t(n);
    }
    return false;
}

Step Listing::previous(uint32_t target) {
    if (target <= lim_.lo || target > lim_.hi) return {target, false};
    // 1. Le début connu le plus proche dont la suite retombe sur l'ancre. Toute ligne
    //    compte, donnée forcée comprise : c'est la suite qu'on a affichée en descendant.
    const auto& known = memo_->known;
    auto it = std::lower_bound(known.begin(), known.end(), target);
    while (it != known.begin()) {
        --it;
        if (target - *it > uint32_t(lim_.knownReach)) break;
        uint32_t last = 0;
        if (((*it ^ target) & 1u) == 0 && chainTo(*it, target, last, false)) return {last, true};
    }
    // 2. Vote des départs de la fenêtre : chaque suite vraisemblable qui retombe sur
    //    l'ancre compte pour sa dernière instruction.
    std::map<uint32_t, int> votes;
    const int64_t floor = std::max<int64_t>(int64_t(lim_.lo), int64_t(target) - lim_.window);
    for (int64_t c = int64_t(target) - 2; c >= floor; c -= 2) {
        uint32_t last = 0;
        if (chainTo(uint32_t(c), target, last, true)) ++votes[last];
    }
    if (!votes.empty()) {
        // Égalité : l'adresse la plus haute (map triée, parcours croissant, >=).
        auto best = votes.begin();
        for (auto v = votes.begin(); v != votes.end(); ++v)
            if (v->second >= best->second) best = v;
        const int need = containsSorted(memo_->uncertain, target) ? lim_.minVotesInData : 1;
        if (best->second >= need) return {best->first, true};
    }
    // 3. Repli d'un mot : tel quel s'il fait deux octets (instruction courte ou mot
    //    invalide), sinon forcé en donnée pour que la ligne s'enchaîne sur l'ancre.
    if (target < lim_.lo + 2) return {target, false};
    if (at(target - 2).len != 2) forceData(target - 2);
    insertSorted(memo_->uncertain, target - 2);
    return {target - 2, false};
}

uint32_t Listing::back(uint32_t addr, int count) {
    for (int i = 0; i < count; ++i) {
        const Step s = previous(addr);
        if (s.addr == addr) break;
        addr = s.addr;
    }
    return addr;
}

uint32_t Listing::forward(uint32_t addr, int count) {
    // Les lignes franchies s'enchaînent par construction : elles deviennent des débuts
    // connus, et remonter d'autant de lignes retombe exactement sur le point de départ.
    for (int i = 0; i < count; ++i) {
        const uint32_t n = next(addr);
        if (n == addr) break;
        addKnown(addr);
        addr = n;
    }
    return addr;
}

std::vector<uint32_t> Listing::lines(uint32_t top, int count) {
    std::vector<uint32_t> out;
    out.reserve(std::size_t(std::max(count, 0)));
    uint32_t a = top;
    for (int i = 0; i < count; ++i) {
        out.push_back(a);
        const uint32_t n = next(a);
        if (n == a) break;
        a = n;
    }
    return out;
}

void center(View& v, Listing& l, uint32_t addr) {
    v.cursor = addr;
    v.top = l.back(addr, std::max(0, (v.rows - 1) / 2));
}

void scroll(View& v, Listing& l, int count) {
    v.top = count >= 0 ? l.forward(v.top, count) : l.back(v.top, -count);
}

int rowOf(const View& v, Listing& l, uint32_t addr) {
    const auto shown = l.lines(v.top, v.rows);
    const auto it = std::find(shown.begin(), shown.end(), addr);
    return it == shown.end() ? -1 : int(it - shown.begin());
}

void remember(const View& v, Listing& l) {
    // Seulement la ligne du haut : les suivantes s'en déduisent (next), et une ligne
    // fausse au milieu ne s'imposerait pas aux remontées suivantes.
    l.addKnown(v.top);
}

void moveCursor(View& v, Listing& l, int count) {
    if (rowOf(v, l, v.cursor) < 0) center(v, l, v.cursor);
    for (int i = 0; i < std::abs(count); ++i) {
        const uint32_t to = count > 0 ? l.next(v.cursor) : l.previous(v.cursor).addr;
        if (to == v.cursor) break;
        v.cursor = to;
        if (count < 0 && rowOf(v, l, v.cursor) < 0) v.top = v.cursor;      // au-dessus : il devient la première ligne
        if (count > 0 && rowOf(v, l, v.cursor) < 0) v.top = l.next(v.top); // au-dessous : la vue descend d'une ligne
    }
    if (rowOf(v, l, v.cursor) < 0) center(v, l, v.cursor);
}

void page(View& v, Listing& l, int dir) {
    const int n = std::max(1, v.rows - 1);
    if (dir >= 0) {
        l.addKnown(v.top);
        v.top = l.forward(v.top, n);
        v.cursor = l.forward(v.cursor, n);
    } else {
        v.top = l.back(v.top, n);
        v.cursor = l.back(v.cursor, n);
    }
    if (rowOf(v, l, v.cursor) < 0) v.cursor = v.top;
}

int wheelLines(float wheel, float& rest) {
    if (!std::isfinite(wheel) || !std::isfinite(rest)) { rest = 0.0f; return 0; }
    if ((wheel > 0.0f && rest < 0.0f) || (wheel < 0.0f && rest > 0.0f)) rest = 0.0f;
    const double total = std::clamp(double(rest) + double(wheel), -1.0e6, 1.0e6);
    const int lines = int(total);   // vers zéro
    rest = float(total - double(lines));
    return lines;
}

}  // namespace neost::dasmnav
