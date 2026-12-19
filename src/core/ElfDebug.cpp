// ElfDebug — voir ElfDebug.hpp.
#include "core/ElfDebug.hpp"

#include <algorithm>
#include <cstring>

namespace neost::elfdebug {

namespace {

struct Reader {
    const uint8_t* p;
    std::size_t n;
    std::size_t i = 0;
    bool bad = false;
    bool little = false;          // DWARF suit l'ordre de l'ELF (gros-boutiste sur 68000)

    bool has(std::size_t k) { if (i + k > n || i + k < i) { bad = true; return false; } return true; }
    uint64_t un(int k) {
        if (!has(std::size_t(k))) return 0;
        uint64_t v = 0;
        for (int b = 0; b < k; ++b) {
            const uint64_t byte = p[i + std::size_t(b)];
            v |= little ? byte << (8 * b) : byte << (8 * (k - 1 - b));
        }
        i += std::size_t(k);
        return v;
    }
    uint8_t u8() { return uint8_t(un(1)); }
    uint16_t u16() { return uint16_t(un(2)); }
    uint32_t u32() { return uint32_t(un(4)); }
    uint64_t uleb() {
        uint64_t v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            if (!has(1)) return 0;
            const uint8_t b = p[i++];
            v |= uint64_t(b & 0x7F) << shift;
            if (!(b & 0x80)) return v;
        }
        bad = true;
        return v;
    }
    int64_t sleb() {
        int64_t v = 0;
        int shift = 0;
        uint8_t b = 0;
        do {
            if (!has(1) || shift >= 64) { bad = true; return 0; }
            b = p[i++];
            v |= int64_t(b & 0x7F) << shift;
            shift += 7;
        } while (b & 0x80);
        if (shift < 64 && (b & 0x40)) v |= -(int64_t(1) << shift);
        return v;
    }
    std::string cstr() {
        std::string s;
        while (has(1) && p[i]) s += char(p[i++]);
        if (has(1)) ++i;
        return s;
    }
};

struct Section {
    std::string name;
    uint32_t type = 0, flags = 0, addr = 0, offset = 0, size = 0, link = 0, info = 0, align = 0;
};

std::string strAt(const std::vector<uint8_t>& d, const Section* s, uint64_t off) {
    if (!s || off >= s->size) return {};
    std::string out;
    for (uint64_t k = s->offset + off; k < uint64_t(s->offset) + s->size && k < d.size() && d[k]; ++k) out += char(d[k]);
    return out;
}

// Un en-tête d'unité de .debug_line, puis son programme.
bool lineUnit(const std::vector<uint8_t>& d, const std::vector<uint8_t>& sec, std::size_t& pos, uint32_t base,
              const Section* lineStr, const Section* str, Info& out, std::string& err) {
    Reader r{sec.data(), sec.size(), pos};
    const uint32_t len = r.u32();
    if (len == 0xFFFFFFFFu) { err = "64-bit DWARF line tables are not supported"; return false; }
    const std::size_t end = r.i + len;
    if (r.bad || end > sec.size()) { err = "Truncated .debug_line"; return false; }
    const uint16_t version = r.u16();
    if (version < 2 || version > 5) { err = "Unsupported DWARF line table version " + std::to_string(version); return false; }
    if (version >= 5) { r.u8(); r.u8(); }          // taille d'adresse, sélecteur de segment
    const uint32_t headerLen = r.u32();
    const std::size_t program = r.i + headerLen;
    const uint8_t minInst = r.u8();
    if (version >= 4) r.u8();                      // opérations par instruction (VLIW)
    const bool defaultStmt = r.u8() != 0;
    const int8_t lineBase = int8_t(r.u8());
    const uint8_t lineRange = r.u8();
    const uint8_t opcodeBase = r.u8();
    std::vector<uint8_t> argc(opcodeBase ? opcodeBase - 1 : 0);
    for (auto& a : argc) a = r.u8();
    if (r.bad || lineRange == 0) { err = "Bad .debug_line header"; return false; }
    std::vector<std::string> dirs, files;
    if (version < 5) {
        dirs.emplace_back("");
        for (std::string s = r.cstr(); !s.empty() && !r.bad; s = r.cstr()) dirs.push_back(s);
        files.emplace_back("");                    // index 1 = premier fichier
        for (std::string s = r.cstr(); !s.empty() && !r.bad; s = r.cstr()) {
            const uint64_t dir = r.uleb();
            r.uleb(); r.uleb();                    // date, taille
            files.push_back(dir && dir < dirs.size() ? dirs[dir] + "/" + s : s);
        }
    } else {
        // DWARF 5 : formats d'entrée, puis entrées (DW_LNCT_path = 1, DW_LNCT_directory_index = 2).
        auto table = [&](std::vector<std::pair<uint64_t, uint64_t>>& fmt, std::vector<std::pair<std::string, uint64_t>>& rows) {
            const uint8_t count = r.u8();
            for (uint8_t k = 0; k < count; ++k) { const uint64_t c = r.uleb(); fmt.emplace_back(c, r.uleb()); }
            const uint64_t entries = r.uleb();
            for (uint64_t e = 0; e < entries && !r.bad; ++e) {
                std::string path;
                uint64_t dir = 0;
                for (const auto& [content, form] : fmt) {
                    std::string s;
                    uint64_t v = 0;
                    switch (form) {
                        case 0x08: s = r.cstr(); break;                         // DW_FORM_string
                        case 0x1f: s = strAt(d, lineStr, r.u32()); break;       // DW_FORM_line_strp
                        case 0x0e: s = strAt(d, str, r.u32()); break;           // DW_FORM_strp
                        case 0x0f: v = r.uleb(); break;                         // DW_FORM_udata
                        case 0x0b: v = r.u8(); break;                           // DW_FORM_data1
                        case 0x05: v = r.u16(); break;                          // DW_FORM_data2
                        case 0x06: v = r.u32(); break;                          // DW_FORM_data4
                        case 0x07: v = r.un(8); break;                          // DW_FORM_data8
                        case 0x1e: r.i += 16; break;                            // DW_FORM_data16 (MD5)
                        case 0x09: r.i += std::size_t(r.uleb()); break;         // DW_FORM_block
                        default: r.bad = true; break;
                    }
                    if (content == 1) path = s;
                    if (content == 2) dir = v;
                }
                rows.emplace_back(path, dir);
            }
        };
        std::vector<std::pair<uint64_t, uint64_t>> dfmt, ffmt;
        std::vector<std::pair<std::string, uint64_t>> drows, frows;
        table(dfmt, drows);
        table(ffmt, frows);
        for (const auto& [path, unused] : drows) dirs.push_back(path);
        for (const auto& [path, dir] : frows)
            files.push_back(!path.empty() && path[0] != '/' && dir && dir < dirs.size() ? dirs[dir] + "/" + path : path);
        if (r.bad) { err = "Unsupported DWARF 5 line table form"; return false; }
    }
    if (r.bad || program > end) { err = "Bad .debug_line header"; return false; }
    // Fichiers de l'unité ajoutés à la table commune.
    const uint32_t firstFile = uint32_t(out.files.size());
    out.files.insert(out.files.end(), files.begin(), files.end());
    // Le programme : machine à états de DWARF § 6.2.2.
    r.i = program;
    uint64_t addr = 0;
    uint32_t file = 1, line = 1;
    bool stmt = defaultStmt;
    auto emit = [&](bool endSeq) {
        if (file < files.size() || endSeq)
            out.lines.push_back({uint32_t(addr) + base, firstFile + std::min<uint32_t>(file, uint32_t(files.size() - 1)),
                                 line, endSeq, stmt});
    };
    while (r.i < end && !r.bad) {
        const uint8_t op = r.u8();
        if (op >= opcodeBase) {                    // opcode spécial
            const int adj = op - opcodeBase;
            addr += uint64_t(adj / lineRange) * minInst;
            line = uint32_t(int64_t(line) + lineBase + adj % lineRange);
            emit(false);
            continue;
        }
        switch (op) {
            case 0: {                              // opcode étendu
                const uint64_t elen = r.uleb();
                const std::size_t next = r.i + std::size_t(elen);
                const uint8_t sub = elen ? r.u8() : 0;
                if (sub == 1) {                    // DW_LNE_end_sequence
                    emit(true);
                    addr = 0; file = 1; line = 1; stmt = defaultStmt;
                } else if (sub == 2) {             // DW_LNE_set_address
                    addr = r.un(int(elen - 1 > 8 ? 8 : elen - 1));
                }
                r.i = next;
                break;
            }
            case 1: emit(false); break;                                         // DW_LNS_copy
            case 2: addr += r.uleb() * minInst; break;                          // advance_pc
            case 3: line = uint32_t(int64_t(line) + r.sleb()); break;           // advance_line
            case 4: file = uint32_t(r.uleb()); break;                           // set_file
            case 5: r.uleb(); break;                                            // set_column
            case 6: stmt = !stmt; break;                                        // negate_stmt
            case 7: break;                                                      // basic_block
            case 8: addr += uint64_t((255 - opcodeBase) / lineRange) * minInst; break;   // const_add_pc
            case 9: addr += r.u16(); break;                                     // fixed_advance_pc
            default:                                                            // inconnu : ses arguments
                for (uint8_t k = 0; k < argc[op - 1u]; ++k) r.uleb();
                break;
        }
    }
    if (r.bad) { err = "Truncated .debug_line program"; return false; }
    pos = end;
    return true;
}

}  // namespace

bool isElf(const uint8_t* data, std::size_t size) {
    return size >= 4 && data[0] == 0x7F && data[1] == 'E' && data[2] == 'L' && data[3] == 'F';
}

bool read(const std::vector<uint8_t>& d, uint32_t base, Info& out, std::string& err) {
    out = {};
    if (!isElf(d.data(), d.size()) || d.size() < 52) { err = "Not an ELF file"; return false; }
    if (d[4] != 1) { err = "Only 32-bit ELF files are supported"; return false; }
    if (d[5] != 2) { err = "Expected a big-endian (68000) ELF file"; return false; }
    Reader h{d.data(), d.size(), 16};
    const uint16_t elfType = h.u16();
    if (h.u16() != 4) { err = "Not a 68000 ELF file (machine is not EM_68K)"; return false; }
    h.i = 32;
    const uint32_t shoff = h.u32();
    h.i = 46;
    const uint16_t shentsize = h.u16(), shnum = h.u16(), shstrndx = h.u16();
    if (h.bad || shentsize < 40 || uint64_t(shoff) + uint64_t(shnum) * shentsize > d.size() || shstrndx >= shnum) {
        err = "Bad ELF section table";
        return false;
    }
    std::vector<Section> sec(shnum);
    std::vector<uint32_t> nameOff(shnum);
    for (uint16_t k = 0; k < shnum; ++k) {
        Reader s{d.data(), d.size(), shoff + std::size_t(k) * shentsize};
        nameOff[k] = s.u32();
        sec[k].type = s.u32();
        sec[k].flags = s.u32();
        sec[k].addr = s.u32();
        sec[k].offset = s.u32();
        sec[k].size = s.u32();
        sec[k].link = s.u32();
        sec[k].info = s.u32();
        sec[k].align = s.u32();
        if (sec[k].type != 8 && uint64_t(sec[k].offset) + sec[k].size > d.size()) {   // SHT_NOBITS exclu
            err = "ELF section beyond the end of the file";
            return false;
        }
    }
    for (uint16_t k = 0; k < shnum; ++k) sec[k].name = strAt(d, &sec[shstrndx], nameOff[k]);
    auto named = [&](const char* n) -> int {
        for (std::size_t k = 0; k < sec.size(); ++k) if (sec[k].name == n) return int(k);
        return -1;
    };
    // Adresse de chaque section, sans `base`. Exécutable : celle de l'éditeur de liens. Objet
    // relogeable (ET_REL : vasm -Felf, gcc -c) : toutes ses sections commencent à 0 ; elles
    // sont posées bout à bout dans l'ordre du fichier, celles qui ont un contenu d'abord puis
    // les NOBITS, chacune à son alignement : l'ordre TEXT, DATA, BSS d'un programme TOS, que
    // l'éditeur de liens suit pour un objet seul. Une autre disposition se corrige par `base`
    // (une seule section) ou en liant le programme.
    std::vector<uint32_t> at(sec.size(), 0);
    const bool relocatable = elfType == 1;
    if (relocatable) {
        uint32_t next = 0;
        for (int pass = 0; pass < 2; ++pass)
            for (std::size_t k = 0; k < sec.size(); ++k) {
                if (!(sec[k].flags & 2) || (sec[k].type == 8) != (pass == 1)) continue;   // SHF_ALLOC
                const uint32_t a = sec[k].align > 1 ? sec[k].align : 1;
                next = (next + a - 1) / a * a;
                at[k] = next;
                next += sec[k].size;
            }
    } else {
        for (std::size_t k = 0; k < sec.size(); ++k) at[k] = sec[k].addr;
    }
    // .symtab : fonctions, objets et étiquettes nommés, définis (section ≠ 0).
    struct Sym { uint32_t value = 0; uint16_t shndx = 0; };
    std::vector<Sym> table;                        // tous, par index (relocations)
    int symtab = -1;
    for (std::size_t k = 0; k < sec.size(); ++k)
        if (sec[k].type == 2 && sec[k].link < sec.size()) { symtab = int(k); break; }   // SHT_SYMTAB
    if (symtab >= 0) {
        const Section& s = sec[std::size_t(symtab)];
        for (uint32_t off = 0; off + 16 <= s.size; off += 16) {
            Reader e{d.data(), d.size(), s.offset + off};
            const uint32_t name = e.u32(), value = e.u32();
            e.u32();
            const uint8_t info = e.u8();
            e.u8();
            const uint16_t shndx = e.u16();
            table.push_back({value, shndx});
            if (off == 0) continue;                // symbole nul
            const uint8_t type = info & 0xF;
            // Indéfini, commun (sans adresse dans un objet), section, fichier : pas de nom à montrer.
            if (shndx == 0 || shndx == 0xFFF2 || type == 3 || type == 4) continue;
            std::string n = strAt(d, &sec[s.link], name);
            if (n.empty()) continue;
            // Absolu (SHN_ABS : equ, constante de l'éditeur de liens) : ni section, ni `base`.
            if (shndx == 0xFFF1) out.symbols.push_back({n, value});
            else if (shndx < sec.size()) out.symbols.push_back({n, value + (relocatable ? at[shndx] : 0) + base});
        }
    }
    const int lineIdx = named(".debug_line");
    if (lineIdx >= 0) {
        const Section& line = sec[std::size_t(lineIdx)];
        std::vector<uint8_t> bytes(d.begin() + line.offset, d.begin() + line.offset + line.size);
        // Objet relogeable : les champs de .debug_line qui désignent une autre section (adresse
        // de DW_LNE_set_address, décalage DW_FORM_line_strp de DWARF 5) valent 0 dans le fichier
        // et leur valeur est dans .rela.debug_line (68000 : RELA, S + A) ; R_68K_32 seulement,
        // le seul type que gcc et vasm y mettent. [B] System V ABI, chap. 4 « Relocation » ;
        // R_68K_32 = 1 : binutils include/elf/m68k.h. Sans `base` : lineUnit l'ajoute aux
        // adresses, et une chaîne de .debug_line_str (section non chargée) est à 0.
        if (relocatable)
            for (const Section& rs : sec) {
                if ((rs.type != 4 && rs.type != 9) || rs.info != uint32_t(lineIdx)) continue;   // SHT_RELA, SHT_REL
                const bool rela = rs.type == 4;
                const uint32_t entry = rela ? 12 : 8;
                for (uint32_t off = 0; off + entry <= rs.size; off += entry) {
                    Reader e{d.data(), d.size(), rs.offset + off};
                    const uint32_t where = e.u32(), info = e.u32();
                    const uint32_t addend = rela ? e.u32() : 0;
                    const uint32_t symIdx = info >> 8;
                    if ((info & 0xFF) != 1 || symIdx >= table.size() || uint64_t(where) + 4 > bytes.size()) continue;
                    const Sym& sy = table[symIdx];
                    const uint32_t S = sy.value + (sy.shndx < sec.size() ? at[sy.shndx] : 0);
                    Reader old{bytes.data(), bytes.size(), where};
                    const uint32_t v = S + (rela ? addend : old.u32());
                    for (int b = 0; b < 4; ++b) bytes[where + uint32_t(b)] = uint8_t(v >> (24 - 8 * b));
                }
            }
        const int lineStr = named(".debug_line_str"), str = named(".debug_str");
        std::size_t pos = 0;
        while (pos + 4 <= bytes.size())
            if (!lineUnit(d, bytes, pos, base, lineStr >= 0 ? &sec[std::size_t(lineStr)] : nullptr,
                          str >= 0 ? &sec[std::size_t(str)] : nullptr, out, err)) return false;
    }
    std::stable_sort(out.lines.begin(), out.lines.end(), [](const LineRow& a, const LineRow& b) { return a.addr < b.addr; });
    if (out.symbols.empty() && out.lines.empty()) { err = "No symbols and no line table in this ELF file"; return false; }
    return true;
}

}  // namespace neost::elfdebug
