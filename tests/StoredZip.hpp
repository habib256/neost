#pragma once
#include "util/Crc32.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace neost::testzip {
using Bytes = std::vector<uint8_t>;
inline void le16(Bytes& v, unsigned x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
inline void le32(Bytes& v, uint32_t x) { le16(v, x & 0xFFFF); le16(v, x >> 16); }

// Zip « stocké » (méthode 0) de `names`, tous sur le MÊME flux de `size` octets nuls
// ([B] PKWARE APPNOTE.TXT 6.3 § 4.3.7, 4.3.12, 4.3.16). `declared` : taille annoncée au
// répertoire, quand elle doit mentir.
inline Bytes sharedZip(const std::vector<std::string>& names, std::size_t size, uint32_t declared,
                       uint32_t lastDeclared = 0) {
    const Bytes data(size, 0);
    const uint32_t crc = neost::crc32(data.data(), data.size());
    Bytes out;
    le32(out, 0x04034B50); le16(out, 20); le16(out, 0); le16(out, 0); le32(out, 0); le32(out, crc);
    le32(out, uint32_t(size)); le32(out, uint32_t(size)); le16(out, 1); le16(out, 0);
    out.push_back('x');
    out.insert(out.end(), data.begin(), data.end());
    const std::size_t directory = out.size();
    for (const std::string& n : names) {
        le32(out, 0x02014B50); le16(out, 20); le16(out, 20); le16(out, 0); le16(out, 0); le32(out, 0);
        le32(out, crc); le32(out, uint32_t(size)); le32(out, lastDeclared && &n == &names.back() ? lastDeclared : declared);
        le16(out, unsigned(n.size())); le16(out, 0); le16(out, 0); le16(out, 0); le16(out, 0);
        le32(out, 0); le32(out, 0);
        out.insert(out.end(), n.begin(), n.end());
    }
    const std::size_t end = out.size();
    le32(out, 0x06054B50); le16(out, 0); le16(out, 0); le16(out, unsigned(names.size()));
    le16(out, unsigned(names.size())); le32(out, uint32_t(end - directory)); le32(out, uint32_t(directory)); le16(out, 0);
    return out;
}
} // namespace neost::testzip
