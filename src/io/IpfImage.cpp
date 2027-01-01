// =============================================================================
//  IpfImage.cpp — décodeur IPF (SPS/CAPS) et conversion vers le modèle STX.
//  Voir IpfImage.hpp pour l'architecture et les limites.
//
//  ATTRIBUTION. L'étage 1 (blocs → flux de cellules : descriptions de blocs,
//  gaps de types 0 à 3, pistes à densité variable de types 3 à 9, rotation sur
//  l'index) est une ADAPTATION du décodeur IPF de MAME :
//      src/lib/formats/ipf_dsk.cpp — copyright-holders: Olivier Galibert
//      licence BSD-3-Clause (compatible GPL 3), github.com/mamedev/mame
//      Relu @ ce391499d37d (révision de vérification, extern/mame) : le fichier n'a pas
//      changé depuis 0e882c0f2b43 (2026-10-17), antérieur à l'adaptation (2026-10-22).
//  Le texte de la licence BSD-3-Clause figure dans packaging/licenses/THIRD-PARTY.txt.
//  Écarts volontaires avec l'original : bornes vérifiées sur TOUS les accès au
//  conteneur (MAME lit les descriptions de gap sans borne au second passage,
//  ipf_dsk.cpp:652-654), modulo signé pour les motifs de gap « à rebours » (MAME
//  s'appuie sur l'enroulement uint32, ipf_dsk.cpp:520-524, 690 : juste seulement pour
//  les motifs de 2^k bits), pas de marquage du raccord d'écriture (MAME
//  mark_track_splice, ipf_dsk.cpp:359-370, 498 ; sans effet sur la lecture : il tombe
//  dans un gap), sortie en tableaux niveau/durée au lieu de floppy_image.
//
//  L'étage 2 (lecteur WD1772 → STX) est propre à NeoST ; ses règles de synchro
//  suivent MAME src/devices/machine/wd_fdc.cpp @ ce391499d37d (live_run :
//  SEARCH_ADDRESS_MARK_* l. 1828-1953, READ_TRACK_DATA l. 2057-2105), lui-même calé
//  sur les fiches WD177x.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST (GPL 3).
// =============================================================================
#include "io/IpfImage.hpp"
#include "io/StxImage.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>

namespace ipf {

// --- CRC ------------------------------------------------------------------
uint32_t crc32(const uint8_t* p, std::size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int j = 0; j < 8; ++j) crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
    }
    return ~crc;
}

uint16_t crc16Ccitt(const uint8_t* p, std::size_t n, uint16_t crc) {
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= uint16_t(p[i]) << 8;
        for (int k = 0; k < 8; ++k)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
    return crc;
}

uint64_t CellTrack::totalNs() const {
    uint64_t s = 0;
    for (uint16_t t : timeNs) s += t;
    return s;
}

bool hasCapsHeader(const uint8_t* p, std::size_t n) {
    static const uint8_t refh[12] = { 0x43, 0x41, 0x50, 0x53, 0x00, 0x00, 0x00, 0x0c,
                                      0x1c, 0xd5, 0x73, 0xba };
    return n >= 12 && std::memcmp(p, refh, 12) == 0;
}

namespace {

// Bornes mémoire (un fichier de 8 Mo pourrait sinon réclamer des Go de cellules) :
// une piste ED fait ~400 000 cellules ; 84 cylindres × 2 faces en HD ≈ 34 M.
constexpr uint32_t kMaxTrackCells = 600000;
constexpr uint64_t kMaxTotalCells = 34000000;

inline uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

//  Étage 1 — conteneur IPF → flux de cellules (adapté de MAME ipf_dsk.cpp @ ce391499d37d).
struct TrackInfo {
    uint32_t cylinder = 0, head = 0, type = 0, sigtype = 0, process = 0;
    uint32_t sizeCells = 0, indexCells = 0, blockCount = 0;
    bool infoSet = false;
    const uint8_t* data = nullptr;   // descripteurs de blocs + flux (après l'en-tête DATA)
    uint32_t dataSize = 0;
    uint32_t dataCrc = 0;
    bool hasData = false;
};

struct Decoder {
    std::map<uint32_t, TrackInfo> tinfos;      // clé = dataKey (IMGE +64 / DATA +24)
    Info info;
    std::string err;

    bool fail(const char* m) { if (err.empty()) err = m; return false; }

    // ----- conteneur ------------------------------------------------------
    bool scanAll(const std::vector<uint8_t>& raw) {
        const uint8_t* base = raw.data();
        const std::size_t size = raw.size();
        std::size_t pos = 0;
        bool sawCaps = false, sawImge = false;
        const uint8_t* infoRecord = nullptr;
        while (pos != size) {
            if (size - pos < 12) return fail("truncated record header");
            const uint8_t* tag = base + pos;
            const uint32_t tsize = be32(tag + 4);
            if (tsize < 12) return fail("record smaller than its header");
            if (size - pos < tsize) return fail("truncated record");
            // CRC32 du bloc avec son propre champ CRC lu comme zéro.
            uint8_t hdr[12];
            std::memcpy(hdr, tag, 12);
            hdr[8] = hdr[9] = hdr[10] = hdr[11] = 0;
            uint32_t c = 0xFFFFFFFFu;
            auto feed = [&c](const uint8_t* p, std::size_t n) {
                for (std::size_t i = 0; i < n; ++i) {
                    c ^= p[i];
                    for (int j = 0; j < 8; ++j) c = (c & 1) ? (c >> 1) ^ 0xEDB88320u : c >> 1;
                }
            };
            feed(hdr, 12);
            feed(tag + 12, tsize - 12);
            if (~c != be32(tag + 8)) return fail("record CRC mismatch");
            pos += tsize;

            const uint32_t id = be32(tag);
            if (!sawCaps && id != 0x43415053) return fail("missing CAPS header");
            switch (id) {
            case 0x43415053:                                   // CAPS
                if (tsize != 12) return fail("bad CAPS record");
                sawCaps = true;
                break;
            case 0x494e464f:                                   // INFO
                if (tsize != 96) return fail("bad INFO record");
                infoRecord = tag;
                break;
            case 0x494d4745:                                   // IMGE
                if (info.ctRaw) return fail("mixed IMGE/TRCK records");
                if (!infoRecord) return fail("IMGE before INFO");
                if (!sawImge && !parseInfo(infoRecord)) return false;
                if (tsize != 80 || !parseImge(tag)) return fail(err.empty() ? "bad IMGE record" : err.c_str());
                sawImge = true;
                break;
            case 0x5452434b: {                                 // TRCK
                if (sawImge) return fail("mixed IMGE/TRCK records");
                if (tsize != 28) return fail("bad TRCK record");
                auto& t = tinfos[be32(tag + 24)];
                t.cylinder = be32(tag + 16);
                t.head = be32(tag + 20);
                if (t.infoSet || t.cylinder > 127 || t.head > 1) return fail("invalid or duplicate TRCK record");
                t.infoSet = true;
                info.ctRaw = true;
                break;
            }
            case 0x44415441: {                                 // DATA (+ zone de données)
                if (tsize != 28) return fail("bad DATA record");
                TrackInfo& t = tinfos[be32(tag + 24)];
                if (t.hasData) return fail("duplicate DATA record");
                const uint32_t dsz = be32(tag + 12);
                if (dsz > size - pos) return fail("DATA area overruns the file");
                t.data = base + pos;
                t.dataSize = dsz;
                t.dataCrc = be32(tag + 20);
                t.hasData = true;
                pos += dsz;
                break;
            }
            default:                                           // CTEI, CTEX…
                break;
            }
        }
        if (!info.ctRaw && !sawImge) {
            if (!infoRecord) return fail("missing INFO record");
            return parseInfo(infoRecord);
        }
        return true;
    }

    bool parseInfo(const uint8_t* p) {
        if (be32(p + 12) != 1) return fail("not a floppy disk image (INFO media type)");
        info.encoder = be32(p + 16);
        if (info.encoder != 1 && info.encoder != 2) return fail("unknown IPF encoder");
        if (be32(p + 20) != 1) return fail("unsupported IPF encoder revision");
        info.release     = be32(p + 24);
        info.revision    = be32(p + 28);
        info.minCylinder = be32(p + 36);
        info.maxCylinder = be32(p + 40);
        info.minHead     = be32(p + 44);
        info.maxHead     = be32(p + 48);
        return true;
    }

    bool parseImge(const uint8_t* p) {
        TrackInfo& t = tinfos[be32(p + 64)];
        if (t.infoSet) return fail("duplicate IMGE record");
        t.infoSet    = true;
        t.cylinder   = be32(p + 12);
        t.head       = be32(p + 16);
        if (t.cylinder < info.minCylinder || t.cylinder > info.maxCylinder
            || t.head < info.minHead || t.head > info.maxHead || t.cylinder > 127 || t.head > 1)
            return fail("IMGE track outside the INFO geometry");
        t.type       = be32(p + 20);
        t.sigtype    = be32(p + 24);
        if (t.sigtype != 1) return fail("unsupported signal type (only 2 us cells)");
        t.indexCells = be32(p + 36);
        t.sizeCells  = be32(p + 48);
        t.blockCount = be32(p + 52);
        t.process    = be32(p + 56);
        if (t.process != 0) return fail("unsupported encoder process");
        return true;
    }

    // ----- génération d'une piste ----------------------------------------
    // Curseur d'écriture dans la piste en cours.
    struct Out {
        std::vector<uint8_t>& cells;
        std::size_t pos;
    };

    static void writeRaw(Out& o, const uint8_t* data, uint32_t n, bool& ctx) {
        for (uint32_t i = 0; i != n; ++i)
            o.cells[o.pos++] = (data[i >> 3] & (0x80 >> (i & 7))) ? CELL_1 : CELL_0;
        if (n) ctx = o.cells[o.pos - 1] == CELL_1;
    }
    // Motif MFM répété (données de `patBits` bits), démarré au demi-bit `start`
    // (modulo signé : un départ négatif aligne la FIN du motif sur la fin du gap).
    static void writeMfm(Out& o, const uint8_t* data, int64_t start, uint32_t patBits,
                         uint32_t n, bool& ctx) {
        const int64_t patlen = int64_t(patBits) * 2;
        for (uint32_t i = 0; i != n; ++i) {
            int64_t p = (int64_t(i) + start) % patlen;
            if (p < 0) p += patlen;
            const bool bit = data[p >> 4] & (0x80 >> ((p >> 1) & 7));
            if (p & 1) { o.cells[o.pos++] = bit ? CELL_1 : CELL_0; ctx = bit; }
            else         o.cells[o.pos++] = (ctx || bit) ? CELL_0 : CELL_1;
        }
    }
    static void writeWeak(Out& o, uint32_t n) {
        for (uint32_t i = 0; i != n; ++i) o.cells[o.pos++] = CELL_WEAK;
    }

    // Lit un paramètre de `count` octets (0..7) big-endian, borné.
    static bool rb(const uint8_t*& p, const uint8_t* lim, int count, uint32_t& v) {
        if (count > lim - p) return false;
        v = 0;
        for (int i = 0; i < count; ++i) v = (v << 8) | *p++;
        return true;
    }

    bool blockData(const uint8_t* data, const uint8_t* lim, Out o, std::size_t tlimit,
                   bool dmb, bool raw, bool& ctx) {
        for (;;) {
            if (data >= lim) return false;
            const uint8_t val = *data++;
            uint32_t param;
            if (!rb(data, lim, val >> 5, param)) return false;
            const uint64_t tleft = tlimit - o.pos;
            uint64_t bitcount = dmb ? uint64_t(param) : uint64_t(param) * 8;
            uint64_t bytecount = (bitcount + 7) / 8;
            const uint64_t avail = uint64_t(lim - data);
            switch (val & 0x1f) {
            case 0: return tleft == 0;                         // fin de description
            case 1:                                            // synchro : cellules brutes
                if (raw || bitcount > tleft || bytecount > avail) return false;
                writeRaw(o, data, uint32_t(bitcount), ctx);
                data += bytecount;
                break;
            case 2:                                            // octets de données
            case 3:                                            // octets de gap
                if (raw || 2 * bitcount > tleft || bytecount > avail) return false;
                writeMfm(o, data, 0, uint32_t(bitcount), uint32_t(2 * bitcount), ctx);
                data += bytecount;
                break;
            case 4:                                            // cellules brutes (encodeur raw)
                if (!raw) return false;
                bitcount = uint64_t(param) * 8;
                bytecount = param;
                if (bitcount > tleft || bytecount > avail) return false;
                writeRaw(o, data, uint32_t(bitcount), ctx);
                data += bytecount;
                break;
            case 5:                                            // octets faibles (weak bits)
                if (raw || 2 * bitcount > tleft) return false;
                writeWeak(o, uint32_t(2 * bitcount));
                ctx = false;
                break;
            default:
                return false;
            }
        }
    }

    bool gapReservedSize(const uint8_t*& data, const uint8_t* lim, uint32_t& res) {
        res = 0;
        for (;;) {
            if (data >= lim) return false;
            const uint8_t val = *data++;
            uint32_t param;
            if (!rb(data, lim, val >> 5, param)) return false;
            switch (val & 0x1f) {
            case 0: return true;
            case 1: res += param * 2; break;
            case 2:
                if ((uint64_t(param) + 7) / 8 > uint64_t(lim - data)) return false;
                data += (param + 7) / 8;
                break;
            default: return false;
            }
        }
    }

    bool gapFromDescription(const uint8_t*& data, const uint8_t* lim, Out o, uint32_t size,
                            bool pre, bool& ctx) {
        const uint8_t* d1 = data;
        uint32_t resSize;
        if (!gapReservedSize(d1, lim, resSize) || resSize > size) return false;
        uint8_t pattern[16] = {};
        uint32_t patternSize = 0, pos = 0, blockSize = 0;
        for (;;) {
            if (data >= lim) return false;
            const uint8_t val = *data++;
            uint32_t param;
            if (!rb(data, lim, val >> 5, param)) return false;
            switch (val & 0x1f) {
            case 0:
                return size == pos;
            case 1:
                if (blockSize) return false;
                blockSize = param * 2;
                patternSize = 0;
                break;
            case 2: {
                patternSize = param;
                if (patternSize == 0 || patternSize > sizeof(pattern) * 8) return false;
                const uint32_t nb = (patternSize + 7) / 8;
                if (nb > uint32_t(lim - data)) return false;
                std::memcpy(pattern, data, nb);
                data += nb;
                if (pre) {
                    // Le dernier échantillon d'un gap « en avant » boucle jusqu'au bout.
                    if (data < lim && !(*data & 0x1f)) blockSize = size - pos;
                    else if (!blockSize) blockSize = patternSize;
                    if (uint64_t(pos) + blockSize > size) return false;
                    writeMfm(o, pattern, 0, patternSize, blockSize, ctx);
                } else {
                    if (pos == 0 && blockSize && resSize != size) blockSize = size - (resSize - blockSize);
                    if (!blockSize) blockSize = size - resSize;
                    if (uint64_t(pos) + blockSize > size) return false;
                    writeMfm(o, pattern, -int64_t(blockSize), patternSize, blockSize, ctx);
                }
                pos += blockSize;
                blockSize = 0;
                break;
            }
            default:
                return false;
            }
        }
    }

    bool gap0(uint32_t gapCells, uint8_t pattern, int64_t ipos, Out& o, bool& ctx) {
        const uint32_t spos = (ipos >= 16 && ipos + 16 <= int64_t(gapCells)) ? uint32_t(ipos) : gapCells >> 1;
        writeMfm(o, &pattern, 0, 8, spos, ctx);
        uint32_t delta = 0;
        if (gapCells & 1) { o.cells[o.pos++] = CELL_0; delta = 1; }
        writeMfm(o, &pattern, int64_t(spos) + delta - gapCells, 8, gapCells - spos - delta, ctx);
        return true;
    }

    bool gap3(uint32_t gapCells, int64_t ipos, const uint8_t* data, const uint8_t* lim,
              Out o, bool& ctx) {
        uint32_t presize, postsize;
        const uint8_t* d1 = data;
        if (!gapReservedSize(d1, lim, presize) || !gapReservedSize(d1, lim, postsize)) return false;
        const uint32_t delta = gapCells & 1;
        const uint32_t usable = gapCells - delta;
        // Les deux tailles viennent du fichier. Chacune ne peut dépasser le gap : au-delà,
        // la somme reboucle en 32 bits (presize + postsize = usable + 2^32 donnait un
        // reste nul et un spos de ~2^31 cellules écrites hors du tampon de piste).
        if (presize > usable || postsize > usable) return false;
        if (presize + postsize > usable) {
            // Rognage symétrique des deux flux, comme le décodeur de référence.
            const uint32_t rem = presize + postsize - usable;
            uint32_t rem0 = rem >> 1, rem1 = rem - rem0;
            if (presize < rem0) { rem1 += rem0 - presize; rem0 = presize; }
            if (postsize < rem1) { rem0 += rem1 - postsize; rem1 = postsize; }
            presize -= rem0;
            postsize -= rem1;
        }
        uint32_t spos;
        if (ipos >= 16 && ipos < int64_t(gapCells) - 16) {
            spos = uint32_t(ipos);
            if (spos < presize) spos = presize;
            if (spos > usable - postsize) spos = usable - postsize;
        } else {
            spos = presize + (usable - presize - postsize) / 2;
        }
        if (spos > usable) return false;
        const std::size_t at = o.pos;
        if (!gapFromDescription(data, lim, o, spos, true, ctx)) return false;
        if (delta) o.cells[at + spos] = CELL_0;
        Out o2{o.cells, at + spos + delta};
        return gapFromDescription(data, lim, o2, gapCells - spos - delta, false, ctx);
    }

    bool block(const TrackInfo& t, uint32_t idx, int64_t ipos, std::vector<uint8_t>& cells,
               uint32_t& pos, uint32_t& dpos, uint32_t& gpos, bool& ctx) {
        const uint8_t* data = t.data;
        const uint8_t* end = t.data + t.dataSize;
        const uint8_t* th = data + 32 * std::size_t(idx);
        const uint32_t dataCells = be32(th);
        uint32_t gapCells = be32(th + 4);
        if (gapCells < 8) gapCells = 0;
        // +8 : offset de la description du gap ; +16 : encodeur (1 MFM, 2 brut) ;
        // +20 : drapeaux (bits 0-1 type de gap, bit 2 taille en bits) ; +24 : motif
        // du gap de type 0 ; +28 : offset de la description des données.
        const uint32_t encoder = be32(th + 16);
        if (encoder != 1 && encoder != 2) return false;
        const bool raw = encoder == 2;
        const uint32_t flags = info.encoder == 1 ? 0 : be32(th + 20);
        const uint32_t gapType = flags & 3;
        const bool dmb = (flags & 4) != 0;

        dpos = pos;
        if (uint64_t(dpos) + dataCells + gapCells > t.sizeCells) return false;
        gpos = dpos + dataCells;
        pos = gpos + gapCells;

        const uint32_t dOff = be32(th + 28), gOff = be32(th + 8);
        if (dOff >= t.dataSize) return false;
        if (!blockData(data + dOff, end, Out{cells, dpos}, gpos, dmb, raw, ctx)) return false;

        const int64_t ip = ipos > int64_t(gpos) ? ipos - int64_t(gpos) : 0;
        Out g{cells, gpos};
        switch (gapType) {
        case 0:
            return gap0(gapCells, uint8_t(be32(th + 24)), ip, g, ctx);
        case 1:
        case 2: {
            if (gOff >= t.dataSize) return false;
            const uint8_t* gd = data + gOff;
            return gapFromDescription(gd, end, g, gapCells, gapType == 1, ctx);
        }
        case 3:
            if (gOff >= t.dataSize) return false;
            return gap3(gapCells, ip, data + gOff, end, g, ctx);
        default:
            return false;
        }
    }

    static void timingSet(std::vector<uint16_t>& tm, uint32_t a, uint32_t b, uint16_t v) {
        for (uint32_t i = a; i < b && i < tm.size(); ++i) tm[i] = v;
    }

    bool timings(const TrackInfo& t, std::vector<uint16_t>& tm, const std::vector<uint32_t>& dp,
                 const std::vector<uint32_t>& gp) {
        const uint32_t bc = t.blockCount;
        switch (t.type) {
        case 2: break;                                   // densité nominale
        case 3:                                          // Copylock (ancien)
            if (bc >= 5) { timingSet(tm, gp[3], dp[4], 1890); timingSet(tm, dp[4], gp[4], 1890); }
            if (bc >= 6) { timingSet(tm, gp[4], dp[5], 1990); timingSet(tm, dp[5], gp[5], 1990); }
            if (bc >= 7) { timingSet(tm, gp[5], dp[6], 2090); timingSet(tm, dp[6], gp[6], 2090); }
            break;
        case 4:                                          // Copylock
            timingSet(tm, gp[bc - 1], t.sizeCells, 1890);
            timingSet(tm, dp[0], gp[0], 1890);
            if (bc >= 2) { timingSet(tm, gp[0], dp[1], 1990); timingSet(tm, dp[1], gp[1], 1990); }
            if (bc >= 3) { timingSet(tm, gp[1], dp[2], 2090); timingSet(tm, dp[2], gp[2], 2090); }
            break;
        case 5: if (bc >= 6) timingSet(tm, dp[5], gp[5], 2100); break;
        case 6:
            if (bc >= 2) timingSet(tm, dp[1], gp[1], 2200);
            if (bc >= 3) timingSet(tm, dp[2], gp[2], 1800);
            break;
        case 7: if (bc >= 2) timingSet(tm, dp[1], gp[1], 2100); break;
        case 8:
            if (bc >= 2) timingSet(tm, dp[1], gp[1], 2200);
            if (bc >= 3) timingSet(tm, dp[2], gp[2], 2100);
            if (bc >= 5) timingSet(tm, dp[4], gp[4], 1900);
            if (bc >= 6) timingSet(tm, dp[5], gp[5], 1800);
            if (bc >= 7) timingSet(tm, dp[6], gp[6], 1700);
            break;
        case 9: {                                        // clé de vitesse (motif du bloc 0)
            const uint32_t mask = be32(t.data + 24);
            for (uint32_t i = 1; i < bc; ++i)
                timingSet(tm, dp[i], gp[i], (i - 1 < 32 && (mask & (1u << (i - 1)))) ? 1900 : 2100);
            break;
        }
        default:
            return false;
        }
        return true;
    }

    bool track(TrackInfo& t, CellTrack& out) {
        out.cylinder = int(t.cylinder);
        out.head = int(t.head);
        if (t.type == 1) {                               // bruit / non formatée
            // Taille lue telle quelle dans l'IMGE : bornée comme une piste formatée
            // (sinon un champ forgé réclamerait 4 G cellules).
            if (t.sizeCells > kMaxTrackCells) return fail("implausible track size");
            out.noise = true;
            out.cells.assign(t.sizeCells, CELL_WEAK);
            out.timeNs.assign(t.sizeCells, 2000);
            return true;
        }
        if (t.blockCount == 0 || t.blockCount > 4096) return fail("bad block count");
        if (t.dataSize < 32ull * t.blockCount) return fail("block descriptors truncated");
        // Les gaps trop petits sont ignorés et changent la taille réelle
        // ([D] MAME ipf_dsk.cpp:788-789, 829-830 @ ce391499d37d).
        uint64_t real = 0;
        for (uint32_t i = 0; i != t.blockCount; ++i) {
            const uint8_t* th = t.data + 32 * std::size_t(i);
            const uint32_t g = be32(th + 4);
            real += uint64_t(be32(th)) + (g < 8 ? 0 : g);
        }
        // Une piste DD fait ~100 000 cellules, une ED ~400 000.
        if (real == 0 || real > kMaxTrackCells) return fail("implausible track size");
        t.sizeCells = uint32_t(real);
        if (t.indexCells >= t.sizeCells) return fail("index offset beyond track end");

        std::vector<uint8_t> cells(t.sizeCells, CELL_0);
        std::vector<uint32_t> dp(t.blockCount + 1), gp(t.blockCount);
        bool ctx = false;
        uint32_t pos = 0;
        for (uint32_t i = 0; i != t.blockCount; ++i) {
            const int64_t ipos = (i == t.blockCount - 1) ? int64_t(t.sizeCells) - t.indexCells
                                                         : int64_t(0xFFFFFFFFll);
            if (!block(t, i, ipos, cells, pos, dp[i], gp[i], ctx))
                return fail("malformed block description");
        }
        if (pos != t.sizeCells) return fail("blocks do not fill the track");
        dp[t.blockCount] = pos;

        std::vector<uint16_t> tm(t.sizeCells, 2000);
        if (!timings(t, tm, dp, gp)) return fail("unknown track density type");

        // Rotation : la cellule 0 devient l'impulsion d'index (bloc 0 à indexCells).
        out.cells.resize(t.sizeCells);
        out.timeNs.resize(t.sizeCells);
        const uint32_t off = t.sizeCells - t.indexCells;
        for (uint32_t i = 0; i < t.sizeCells; ++i) {
            const uint32_t src = (i + off) % t.sizeCells;
            out.cells[i] = cells[src];
            out.timeNs[i] = tm[src];
        }
        return true;
    }
};

// CT Raw de KryoFlux, grammaire TRCK/DATA et PACK relevée dans CapsDefinitions.h
// et CTRawCodecDecompressor.cpp (SPS Decoder Library 5.1). Le lecteur ci-dessous
// vérifie les bornes, les références de copie et les trois CRC de chaque PACK.
constexpr std::size_t kMaxRawBytes = 65535;
constexpr unsigned kMaxCaptureTurns = StxImage::kMaxCaptureTurns;

struct Pack {
    uint32_t size = 0, crc = 0;
    const uint8_t* begin = nullptr;
    const uint8_t* end = nullptr;

    bool read(const uint8_t* data, std::size_t length) {
        if (length < 24 || std::memcmp(data, "PACK", 4) != 0 || be32(data + 12) != length - 24)
            return false;
        std::array<uint8_t, 24> header{};
        std::copy_n(data, 20, header.begin());
        if (crc32(header.data(), header.size()) != be32(data + 20)
            || crc32(data + 24, length - 24) != be32(data + 16)) return false;
        size = be32(data + 4);
        crc = be32(data + 8);
        begin = data + 24;
        end = data + length;
        return true;
    }
};

bool decodeDensity(const Pack& pack, std::vector<uint32_t>& density) {
    if (pack.size % 4 || pack.size / 4 > kMaxRawBytes) return false;
    density.resize(pack.size / 4);
    // Les jetons et les références avancent de la fin vers le début.
    const uint8_t* src = pack.end;
    auto read = [&](unsigned count, uint32_t& value) {
        if (src - pack.begin < count) return false;
        value = 0;
        for (unsigned i = 0; i < count; ++i) value = (value << 8) | *--src;
        return true;
    };
    std::size_t dst = density.size();
    while (dst) {
        uint32_t tag, low, distance;
        if (!read(1, tag)) return false;
        unsigned count;
        const unsigned mode = tag & 3;
        if (mode == 0) {
            count = (tag >> 4) + 1;
            if (tag & 8) {
                if (!read(1, low)) return false;
                count = ((tag & 0xf0) << 4) | low;
            }
            if (!count || count > dst) return false;
            const unsigned width = (tag & 4) ? 4 : 1;
            for (unsigned i = 0; i < count; ++i)
                if (!read(width, density[--dst])) return false;
        } else {
            count = (tag >> 2) + 1;
            if (mode == 3) {
                if (!read(1, low)) return false;
                count = ((tag & 0xfc) << 6) | low;
            }
            if (!read(mode == 1 ? 1 : 2, distance)) return false;
            if (mode == 1) ++distance;
            if (!count || count > dst || !distance || distance > density.size() - dst) return false;
            for (unsigned i = 0; i < count; ++i) {
                --dst;
                density[dst] = density[dst + distance];
            }
        }
    }
    std::vector<uint8_t> bytes;
    bytes.reserve(pack.size);
    for (uint32_t t : density)
        for (int shift = 24; shift >= 0; shift -= 8) bytes.push_back(uint8_t(t >> shift));
    return src == pack.begin && crc32(bytes.data(), bytes.size()) == pack.crc;
}

bool decodeRevolutions(const Pack& pack, std::vector<uint8_t>& data, std::vector<std::size_t>& sizes) {
    if (pack.begin == pack.end || pack.size > kMaxRawBytes * kMaxCaptureTurns) return false;
    const uint8_t* src = pack.begin;
    const unsigned turns = *src++;
    if (turns == 0 || turns > kMaxCaptureTurns || pack.end - src < 2 * turns) return false;
    sizes.resize(turns);
    std::size_t total = 0;
    for (unsigned i = 0; i < turns; ++i) {
        sizes[i] = (unsigned(src[0]) << 8) | src[1];
        src += 2;
        total += sizes[i];
    }
    const std::size_t firstSize = sizes[0];
    if (total != pack.size || !firstSize || std::size_t(pack.end - src) < firstSize) return false;
    data.reserve(total);
    data.insert(data.end(), src, src + firstSize);
    src += firstSize;

    for (unsigned rev = 1; rev < turns; ++rev) {
        const std::size_t limit = data.size() + sizes[rev];
        while (data.size() < limit) {
            if (pack.end - src < 2) return false;
            const unsigned word = (unsigned(src[0]) << 8) | src[1];
            src += 2;
            const bool copy = (word & 0x8000) != 0;
            const unsigned length = word & (copy ? 0x0fff : 0x7fff);
            if (!length || length > limit - data.size()) return false;
            if (!copy) {
                if (pack.end - src < length) return false;
                data.insert(data.end(), src, src + length);
                src += length;
                continue;
            }
            if (pack.end - src < 2) return false;
            const unsigned offset = (unsigned(src[0]) << 8) | src[1];
            src += 2;
            const unsigned shift = (word >> 12) & 7;
            if (offset + length + (shift != 0) > firstSize) return false;
            for (unsigned i = 0; i < length; ++i) {
                unsigned value = data[offset + i];
                if (shift) value = ((value << 8) | data[offset + i + 1]) >> shift;
                data.push_back(uint8_t(value));
            }
        }
    }
    return src == pack.end && crc32(data.data(), data.size()) == pack.crc;
}

bool expandCapture(const uint8_t* data, std::size_t size, const std::vector<uint32_t>& density,
                   CellTrack& out) {
    if (size == 0) { out.noise = true; return true; }
    // Un échantillon de densité couvre huit cellules.
    const auto sampleCount = std::min(size, density.size());
    uint64_t sum = 0;
    for (std::size_t i = 0; i < sampleCount; ++i) sum += density[i];
    if (sampleCount && !sum) return false;
    const auto mean = sampleCount ? (sum + sampleCount / 2) / sampleCount : 1;
    sum += mean * (size - sampleCount);

    // Le moteur ST tourne nominalement à 300 tr/min. Répartir les 200 ms
    // entre les échantillons, en reportant le reste pour garder l'index exact.
    constexpr uint64_t revNs = 200000000;
    uint64_t remainder = 0;
    out.cells.reserve(size * 8);
    out.timeNs.reserve(size * 8);
    for (std::size_t i = 0; i < size; ++i) {
        const uint64_t duration = (i < sampleCount ? density[i] : mean) * revNs + remainder;
        const uint64_t ns = duration / sum;
        remainder = duration % sum;
        if (ns < 8 || ns > uint64_t(UINT16_MAX) * 8) return false;
        for (unsigned cell = 0; cell < 8; ++cell) {
            out.cells.push_back((data[i] >> (7 - cell)) & 1);
            out.timeNs.push_back(uint16_t(ns / 8 + (cell < ns % 8)));
        }
    }
    return true;
}

const char* decodeCtRawTrack(const TrackInfo& track, CellTrack& out) {
    if (track.dataSize < 8) return "truncated CT Raw track header";
    const uint32_t densitySize = be32(track.data);
    const uint32_t rawSize = be32(track.data + 4);
    if (uint64_t(densitySize) + rawSize != track.dataSize - 8) return "bad CT Raw track size";
    Pack timing, flux;
    if (!timing.read(track.data + 8, densitySize)) return "invalid CT Raw density PACK";
    if (!flux.read(track.data + 8 + densitySize, rawSize)) return "invalid CT Raw revolution PACK";
    std::vector<uint8_t> data;
    std::vector<std::size_t> sizes;
    if (!decodeDensity(timing, out.sampleDensity)) return "invalid CT Raw density stream";
    if (!decodeRevolutions(flux, data, sizes)) return "invalid CT Raw revolution stream";
    const auto firstSize = sizes.front();
    out.cylinder = int(track.cylinder);
    out.head = int(track.head);
    out.ctRaw = true;
    // Un tour DD de 200 ms contient environ 100 000 cellules, soit 12 500 octets.
    out.capturedDensity = firstSize > 37500 ? 4 : firstSize > 18750 ? 2 : 1;
    if (!expandCapture(data.data(), firstSize, out.sampleDensity, out))
        return "CT Raw sample duration out of range";
    auto offset = firstSize;
    for (std::size_t i = 1; i < sizes.size(); ++i) {
        out.otherTurns.emplace_back(data.begin() + offset, data.begin() + offset + sizes[i]);
        offset += sizes[i];
    }
    return nullptr;
}

//  Étage 2 — lecteur WD1772 sur le flux de cellules → piste STX.
struct Stream {
    const CellTrack& t;
    const CellTrack& base;
    int64_t n;
    std::vector<uint8_t> inferredWeak;           // cellules de données, pour READ TRACK
    std::vector<uint64_t> start;                    // start[i] = ns cumulés avant la cellule i

    Stream(const CellTrack& tr, const CellTrack& captureBase) : t(tr), base(captureBase), n(int64_t(tr.cells.size())) {
        start.reserve(tr.cells.size() + tr.tail.size() + 1);
        uint64_t s = 0;
        for (const auto* times : {&tr.timeNs, &tr.tailNs})
            for (uint16_t ns : *times) { start.push_back(s); s += ns; }
        start.push_back(s);
    }
    int64_t wrap(int64_t i) const {
        if (i >= 0 && i < n) return i;
        i %= n;
        return i < 0 ? i + n : i;
    }
    // Une cellule faible ne porte pas de transition fiable : 0 pour la recherche
    // de synchro ; signalée à part pour les octets de données (masque fuzzy).
    bool inTail(int64_t i) const { return i >= n && std::size_t(i - n) < t.tail.size(); }
    uint8_t level(int64_t i) const { return inTail(i) ? t.tail[std::size_t(i - n)] : t.cells[std::size_t(wrap(i))]; }
    uint64_t turnNs() const { return start[std::size_t(n)]; }
    int cell(int64_t i) const { return level(i) == CELL_1; }
    bool weak(int64_t i) const { return level(i) == CELL_WEAK; }
    uint16_t raw16(int64_t first) const {
        uint16_t v = 0;
        for (int k = 0; k < 16; ++k) v = uint16_t((v << 1) | cell(first + k));
        return v;
    }
    // Octet MFM dont la 1re cellule (horloge) est `first` ; `stable` reçoit les
    // bits dont ni la cellule de donnée ni l'horloge qui la précède n'est faible.
    uint8_t byte(int64_t first, uint8_t* stable = nullptr) const {
        uint8_t v = 0, s = 0;
        for (int k = 0; k < 8; ++k) {
            const int64_t c = first + 2 * k;
            v = uint8_t((v << 1) | cell(c + 1));
            s = uint8_t((s << 1) | ((weak(c) || weak(c + 1)) ? 0 : 1));
        }
        if (stable) *stable = s;
        return v;
    }
    // Instant (ns depuis l'index) du DÉBUT de la cellule i (i peut dépasser n).
    uint64_t timeAt(int64_t i) const {
        if (inTail(i) || i == n) return start[std::size_t(i)];
        const int64_t w = wrap(i);
        const int64_t turns = (i - w) / n;
        return start[std::size_t(w)] + uint64_t(turns) * start[std::size_t(n)];
    }
};

struct FoundSector {
    uint16_t bitPos = 0;
    uint8_t  id[4] = {};
    uint16_t idCrc = 0;
    uint8_t  status = 0;
    std::vector<uint8_t> data, fuzzy, timing;     // timing : 2 o BE par bloc de 16 o
    bool     hasFuzzy = false, hasTiming = false;
    uint16_t readTimeUs = 0;
    uint16_t crcSeed = 0, crcSuffix = 0, crcStable = 0xffff;
};

constexpr int kSyncA1 = 0x4489, kSyncC2 = 0x5224;

// Convention de compatibilité CT Raw de CAPSImg 5.1 (CapsImage.h), pas un
// seuil matériel du WD1772. Une zone sans flux longue peut être volontaire
// (Guérin, Atari Floppy Disk Copy Protection §4.9) et conserve ses zéros.
// Restreint aux données d'un secteur dont le CRC est déjà faux.
static bool maskShortCaptureGaps(Stream& s, int64_t first, std::vector<uint8_t>& stable) {
    if ((!s.base.ctRaw && !s.base.singleFluxTurn) || std::size_t(s.n) != s.base.cells.size()
        || std::any_of(s.base.otherTurns.begin(), s.base.otherTurns.end(),
                       [&](const auto& turn) { return turn.size() * 8 != std::size_t(s.n); })) return false;
    auto repeats = [&](int64_t left, int64_t right) {
        // [F] Sur un seul tour de flux, estimer les trous courts comme en CTR.
        // Une relecture physique de la même zone permettrait de vérifier le masque.
        if (s.base.singleFluxTurn) return true;
        for (auto i = left; i <= right; ++i) {
            const auto cell = std::size_t(s.wrap(i));
            const bool expected = i == left || i == right;
            if ((s.base.cells[cell] == CELL_1) != expected) return false;
            for (const auto& turn : s.base.otherTurns)
                if (((turn[cell / 8] >> (7 - cell % 8)) & 1) != unsigned(expected)) return false;
        }
        return true;
    };
    const int64_t end = first + 16 * int64_t(stable.size());
    int64_t last = first - 1;
    bool changed = false;
    for (int64_t cell = first; cell < end; ++cell) {
        if (!s.cell(cell)) continue;
        const auto zeros = cell - last - 1;
        if (last >= first && zeros >= 5 && zeros <= 16 && repeats(last, cell)) {
            for (int64_t i = ((last + 1 - first) | 1); first + i < cell; i += 2) {
                if (s.base.singleFluxTurn) {
                    if (s.inferredWeak.empty()) s.inferredWeak.resize(std::size_t(s.n));
                    s.inferredWeak[std::size_t(s.wrap(first + i))] = 1;
                }
                stable[std::size_t(i / 16)] &= uint8_t(~(0x80u >> ((i % 16) / 2)));
            }
            changed = true;
        }
        last = cell;
    }
    return changed;
}

// Champ données associé à l'ID dont le dernier octet de CRC finit à la cellule
// `idEnd` : fenêtre de synchro 28..43 octets. [B] Borne haute : DAM dans les 43 octets MFM qui suivent
// le CRC de l'ID (WD177X-00 p. 1-9 ; WD1772-02, WD 1986, p. 1-35). [D] Borne basse, 28 :
// MAME wd_fdc.cpp:1943-1953 @ ce391499d37d, SEARCH_ADDRESS_MARK_DATA.
void readDataField(Stream& s, int64_t idEnd, FoundSector& fs, StxStats* st) {
    uint16_t sr = 0;
    int64_t sync = -1;
    for (int64_t k = 1; ; ++k) {
        sr = uint16_t((sr << 1) | s.cell(idEnd + k));
        if (k > 43 * 16) break;
        if (k >= 28 * 16 && sr == kSyncA1) { sync = idEnd + k; break; }
    }
    if (sync < 0 || s.raw16(sync + 1) != kSyncA1 || s.raw16(sync + 17) != kSyncA1) {
        fs.status |= StxImage::FLAG_RNF;
        if (st) ++st->noData;
        return;
    }
    const uint8_t mark = s.byte(sync + 33);
    if ((mark & 0xfe) != 0xfa && (mark & 0xfe) != 0xf8) {
        fs.status |= StxImage::FLAG_RNF;
        if (st) ++st->noData;
        return;
    }
    if ((mark & 0xfe) == 0xf8) { fs.status |= StxImage::FLAG_RECORD_TYPE; if (st) ++st->deleted; }

    const int size = 128 << (fs.id[3] & 3);
    const int64_t d0 = sync + 49;
    fs.data.resize(std::size_t(size));
    fs.fuzzy.resize(std::size_t(size));
    uint8_t hdr[4] = { 0xA1, 0xA1, 0xA1, mark };
    uint16_t crc = crc16Ccitt(hdr, 4);
    fs.crcSeed = crc;
    for (int i = 0; i < size; ++i) {
        uint8_t stable;
        fs.data[std::size_t(i)] = s.byte(d0 + 16 * i, &stable);
        fs.fuzzy[std::size_t(i)] = stable;
        if (stable != 0xFF) fs.hasFuzzy = true;
    }
    crc = crc16Ccitt(fs.data.data(), fs.data.size(), crc);
    uint8_t masks[2];
    uint8_t cb[2] = { s.byte(d0 + 16 * size, &masks[0]), s.byte(d0 + 16 * (size + 1), &masks[1]) };
    fs.crcSuffix = uint16_t(cb[0] << 8 | cb[1]);
    fs.crcStable = uint16_t(masks[0] << 8 | masks[1]);
    crc = crc16Ccitt(cb, 2, crc);
    if (crc && s.t.capturedDensity && maskShortCaptureGaps(s, d0, fs.fuzzy)) fs.hasFuzzy = true;
    if (crc != 0) { fs.status |= StxImage::FLAG_CRC; if (st) ++st->dataCrcErrors; }
    if (fs.hasFuzzy) { fs.status |= StxImage::FLAG_FUZZY; if (st) ++st->fuzzySectors; }

    // Durée réelle des octets lus. Nominale (2 µs/cellule) → timing standard.
    bool nominal = true;
    for (int64_t c = d0; c < d0 + 16 * int64_t(size) && nominal; ++c)
        nominal = s.t.timeNs[std::size_t(s.wrap(c))] == 2000;
    if (!nominal) {
        fs.hasTiming = true;
        fs.status |= StxImage::FLAG_VARIABLE_TIME;
        if (st) ++st->timedSectors;
        const uint64_t total = s.timeAt(d0 + 16 * int64_t(size)) - s.timeAt(d0);
        fs.readTimeUs = uint16_t(std::min<uint64_t>((total + 500) / 1000, 65535));
        // Convention Pasti : bloc de 16 o = tv × 32 + 28 cycles FDC (8 MHz).
        for (int b = 0; b < size / 16; ++b) {
            const uint64_t ns = s.timeAt(d0 + 256 * int64_t(b + 1)) - s.timeAt(d0 + 256 * int64_t(b));
            const double cycles = double(ns) * 8.0 / 1000.0;
            const long tv = std::max(0L, std::lround((cycles - 28.0) / 32.0));
            fs.timing.push_back(uint8_t(tv >> 8));
            fs.timing.push_back(uint8_t(tv));
        }
    }
}

// Dump READ TRACK : [D] MAME wd_fdc.cpp:2057-2105 @ ce391499d37d (READ_TRACK_DATA) — un octet toutes les 16
// cellules, resynchro sur $4489/$5224 (octet émis seulement si > 8 cellules
// s'étaient accumulées). Le masque IPF signale les bits de données faibles au
// FDC, qui les tire à chaque READ TRACK.
std::vector<uint8_t> readTrackDump(const Stream& s, std::vector<uint16_t>* timing,
                                   std::vector<uint8_t>* stable) {
    std::vector<uint8_t> out;
    out.reserve(std::size_t(s.n / 16 + 1));
    uint16_t sr = 0;
    uint64_t previousCycles = 0;
    int counter = 0;
    uint16_t stableCells = 0xffff;
    for (int64_t i = 0; i < s.n; ++i) {
        sr = uint16_t((sr << 1) | s.cell(i));
        const bool weak = s.weak(i) || (!s.inferredWeak.empty() && s.inferredWeak[std::size_t(i)]);
        stableCells = uint16_t((stableCells << 1) | !weak);
        ++counter;
        if (counter != 16 && sr != kSyncA1 && sr != kSyncC2) continue;
        const bool emit = counter > 8;
        counter = 0;
        // shift_reg_data() : bits de donnée des 16 dernières cellules.
        uint8_t d = 0;
        for (int k = 7; k >= 0; --k) d = uint8_t((d << 1) | ((sr >> (2 * k)) & 1));
        if (emit) {
            out.push_back(d);
            if (stable) {
                uint8_t mask = 0;
                for (int k = 7; k >= 0; --k) mask = uint8_t((mask << 1) | ((stableCells >> (2 * k)) & 1));
                stable->push_back(mask);
            }
            if (timing) {
                const auto cycles = (s.start[std::size_t(i + 1)] + 62) / 125;
                const auto delta = cycles - previousCycles;
                if (delta <= UINT16_MAX) timing->push_back(uint16_t(delta));
                else { timing->clear(); timing = nullptr; }
                previousCycles = cycles;
            }
        }
    }
    if (timing && !timing->empty()) {
        const auto last = timing->back() + (s.turnNs() + 62) / 125 - previousCycles;
        if (last <= UINT16_MAX) timing->back() = uint16_t(last);
        else timing->clear();
    }
    if (out.size() > 0xFFFF) out.resize(0xFFFF);
    if (stable) {
        stable->resize(out.size());
        if (std::all_of(stable->begin(), stable->end(), [](uint8_t v) { return v == 0xff; })) stable->clear();
    }
    return out;
}

std::vector<FoundSector> findSectors(Stream& s, StxStats* st) {
    std::vector<FoundSector> res;
    if (s.n < 64) return res;
    // Le registre à décalage démarre plein des cellules de fin de piste (le
    // disque tourne : un IDAM à cheval sur l'index reste visible).
    uint16_t sr = s.raw16(-16);
    for (int64_t i = 0; i < s.n; ++i) {
        sr = uint16_t((sr << 1) | s.cell(i));
        if (sr != kSyncA1) continue;
        // 3 × $A1 consécutifs (le 1er vient d'être vu), puis l'IDAM : $FC à $FF (cf. wdtrack::isIdMark).
        if (s.raw16(i + 1) != kSyncA1) { i += 16; sr = s.raw16(i - 15); continue; }
        if (s.raw16(i + 17) != kSyncA1) { i += 32; sr = s.raw16(i - 15); continue; }
        const uint8_t mark = s.byte(i + 33);
        if ((mark & 0xFC) != 0xFC) { i += 48; sr = s.raw16(i - 15); continue; }

        FoundSector fs;
        uint8_t f[10] = { 0xA1, 0xA1, 0xA1, mark };
        for (int k = 0; k < 6; ++k) f[4 + k] = s.byte(i + 49 + 16 * k);
        std::memcpy(fs.id, f + 4, 4);
        fs.idCrc = uint16_t((f[8] << 8) | f[9]);
        // BitPosition (convention Pasti) : 1er octet du champ ID, en bits DD de 4 µs.
        const int64_t idStart = i + 49;
        const uint64_t ns = s.timeAt(s.wrap(idStart));
        fs.bitPos = uint16_t(std::min<uint64_t>((ns + 2000) / 4000, 0xFFFF));
        if (crc16Ccitt(f, 10) != 0) {
            fs.status = StxImage::FLAG_RNF | StxImage::FLAG_CRC;    // CRC d'ID faux (Pasti)
            if (st) ++st->idCrcErrors;
        } else {
            readDataField(s, i + 48 + 96, fs, st);
        }
        res.push_back(std::move(fs));
        i += 48 + 96;                                    // reprise après le CRC de l'ID
        sr = s.raw16(i - 15);
    }
    std::stable_sort(res.begin(), res.end(),
                     [](const FoundSector& a, const FoundSector& b) { return a.bitPos < b.bitPos; });
    return res;
}

void put16le(std::vector<uint8_t>& v, uint32_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
void put32le(std::vector<uint8_t>& v, uint32_t x) { put16le(v, x & 0xFFFF); put16le(v, x >> 16); }
void set32le(std::vector<uint8_t>& v, std::size_t at, uint32_t x) {
    for (int k = 0; k < 4; ++k) v[at + std::size_t(k)] = uint8_t(x >> (8 * k));
}

}  // namespace

bool decode(const std::vector<uint8_t>& raw, std::vector<CellTrack>& out, Info* info,
            std::string* err) {
    out.clear();
    Decoder d;
    if (!hasCapsHeader(raw.data(), raw.size())) { if (err) *err = "not a CAPS image"; return false; }
    bool ok = d.scanAll(raw);
    if (ok) {
        uint64_t total = 0;
        for (auto& kv : d.tinfos) {
            TrackInfo& t = kv.second;
            if (!t.infoSet || !t.hasData) { ok = d.fail("track and DATA records do not pair up"); break; }
            // Certaines captures CTR (DTC) laissent le CRC DATA à zéro. Les
            // deux PACK vérifient alors leurs données, compressées et déployées.
            if ((!d.info.ctRaw || t.dataCrc) && crc32(t.data, t.dataSize) != t.dataCrc) {
                ok = d.fail("DATA area CRC mismatch");
                break;
            }
            if (d.info.ctRaw ? t.dataSize == 0 : t.sizeCells == 0) continue;
            CellTrack ct;
            if (d.info.ctRaw) {
                if (const char* error = decodeCtRawTrack(t, ct)) { ok = d.fail(error); break; }
            } else if (!d.track(t, ct)) {
                ok = false;
                break;
            }
            total += ct.cells.size();
            if (total > kMaxTotalCells) { ok = d.fail("image too large"); break; }
            out.push_back(std::move(ct));
        }
    }
    if (!ok) { out.clear(); if (err) *err = d.err; return false; }
    std::sort(out.begin(), out.end(), [](const CellTrack& a, const CellTrack& b) {
        return a.cylinder != b.cylinder ? a.cylinder < b.cylinder : a.head < b.head; });
    for (std::size_t i = 1; i < out.size(); ++i)
        if (out[i].cylinder == out[i - 1].cylinder && out[i].head == out[i - 1].head) {
            out.clear(); if (err) *err = "duplicate track"; return false;
        }
    if (info) *info = d.info;
    return true;
}

bool toStx(const std::vector<CellTrack>& tracks, std::vector<uint8_t>& stx,
           std::vector<TrackRev>* revs, StxStats* stats, unsigned turn) {
    stx.clear();
    if (revs) revs->clear();
    if (stats) *stats = StxStats{};
    if (tracks.empty() || tracks.size() > 255) return false;

    // En-tête STX (16 o) : « RSY\0 », version 3, outil, piste count, révision 2.
    stx = { 'R', 'S', 'Y', 0 };
    put16le(stx, 3);            // version
    put16le(stx, 0x00CC);       // outil d'imagerie : arbitraire (non lu)
    put16le(stx, 0);
    stx.push_back(0);            // nombre de pistes présentes pour ce tour
    stx.push_back(2);           // révision 2 : tables de timing par secteur
    put32le(stx, 0);

    for (const CellTrack& base : tracks) {
        CellTrack alternate;
        if (turn) {
            if (turn > base.otherTurns.size()) continue;
            const auto& bytes = base.otherTurns[turn - 1];
            alternate.cylinder = base.cylinder;
            alternate.head = base.head;
            alternate.capturedDensity = base.capturedDensity;
            if (!expandCapture(bytes.data(), bytes.size(), base.sampleDensity, alternate)) return false;
        }
        const CellTrack& ct = turn ? alternate : base;
        ++stx[10];
        if (ct.cells.size() != ct.timeNs.size() || ct.cylinder < 0 || ct.cylinder > 127
            || ct.head < 0 || ct.head > 1) return false;
        Stream s(ct, base);
        const uint64_t revNs = ct.noise && ct.capturedDensity ? 200000000 : s.turnNs();
        const unsigned density = ct.capturedDensity ? ct.capturedDensity : 1;
        const uint32_t revBytes = uint32_t(std::min<uint64_t>((revNs * density + 16000) / 32000, 0xFFFF));
        if (revs) revs->push_back({ ct.cylinder, ct.head, revBytes, ct.capturedDensity, {}, {}, {} });
        if (stats) ++stats->tracks;

        std::vector<FoundSector> secs;
        std::vector<uint8_t> image;
        if (!ct.noise && s.n >= 64) {
            secs = findSectors(s, stats);
            image = readTrackDump(s, revs && ct.capturedDensity ? &revs->back().readTrackCycles : nullptr,
                                  revs && (!ct.capturedDensity || !s.inferredWeak.empty()) ? &revs->back().readTrackStable : nullptr);
        }
        if (secs.size() > 255) secs.resize(255);
        if (revs)
            for (std::size_t i = 0; i < secs.size(); ++i) {
                const auto& sec = secs[i];
                if (sec.hasFuzzy || sec.crcStable != 0xffff)
                    revs->back().weakFields.push_back({i, sec.crcSeed, sec.crcSuffix, sec.crcStable});
            }
        if (stats) stats->sectors += int(secs.size());

        const std::size_t trkStart = stx.size();
        const bool withImage = !image.empty();
        uint32_t fuzzyBytes = 0;
        for (const auto& f : secs)
            if (!(f.status & StxImage::FLAG_RNF) && f.hasFuzzy) fuzzyBytes += uint32_t(f.data.size());

        put32le(stx, 0);                                         // blockSize (complété plus bas)
        put32le(stx, fuzzyBytes);
        put16le(stx, uint32_t(secs.size()));
        put16le(stx, StxImage::TRACK_FLAG_SECTOR_BLOCK | (withImage ? StxImage::TRACK_FLAG_IMAGE : 0));
        put16le(stx, std::min<uint32_t>(withImage ? uint32_t(image.size()) : revBytes, 0xFFFF));
        stx.push_back(uint8_t((ct.cylinder & 0x7f) | (ct.head << 7)));
        stx.push_back(0);

        // Descripteurs de secteur (offsets de données relatifs à pTrackData).
        uint32_t dataOff = withImage ? 2u + uint32_t(image.size()) : 0u;
        for (const auto& f : secs) {
            const bool hasData = !(f.status & StxImage::FLAG_RNF);
            put32le(stx, hasData ? dataOff : 0);
            put16le(stx, f.bitPos);
            put16le(stx, f.hasTiming ? f.readTimeUs : 0);
            stx.insert(stx.end(), f.id, f.id + 4);
            stx.push_back(uint8_t(f.idCrc >> 8));                // ID_CRC en big-endian
            stx.push_back(uint8_t(f.idCrc));
            stx.push_back(f.status);
            stx.push_back(0);
            if (hasData) dataOff += uint32_t(f.data.size());
        }
        for (const auto& f : secs)                               // masques fuzzy
            if (!(f.status & StxImage::FLAG_RNF) && f.hasFuzzy)
                stx.insert(stx.end(), f.fuzzy.begin(), f.fuzzy.end());
        if (withImage) {                                         // pTrackData : dump READ TRACK
            put16le(stx, uint32_t(image.size()));
            stx.insert(stx.end(), image.begin(), image.end());
        }
        bool anyTiming = false;
        for (const auto& f : secs)
            if (!(f.status & StxImage::FLAG_RNF)) {
                stx.insert(stx.end(), f.data.begin(), f.data.end());
                anyTiming |= f.hasTiming;
            }
        if (anyTiming) {                                         // tables de timing (rév. 2)
            std::size_t sz = 0;
            for (const auto& f : secs) if (!(f.status & StxImage::FLAG_RNF)) sz += f.timing.size();
            put16le(stx, 0x0005);
            put16le(stx, uint32_t(sz + 4));
            for (const auto& f : secs)
                if (!(f.status & StxImage::FLAG_RNF) && f.hasTiming)
                    stx.insert(stx.end(), f.timing.begin(), f.timing.end());
        }
        set32le(stx, trkStart, uint32_t(stx.size() - trkStart));
    }
    return stx[10] != 0;
}

}  // namespace ipf
