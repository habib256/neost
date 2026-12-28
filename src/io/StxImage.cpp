// =============================================================================
//  StxImage.cpp — parseur du conteneur STX (Pasti). Port de STX_BuildStruct
//  (extern/hatari/src/floppies/stx.c). Voir StxImage.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include <filesystem>
#include "io/StxImage.hpp"
#include "util/Utf8Io.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/HostFile.hpp"
#include "util/Log.hpp"
#include "io/WrittenTrack.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

// --- Lectures little-endian (le conteneur STX est LE ; seul l'ID_CRC est BE) ----
static inline uint16_t rd16le(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }
static inline uint32_t rd32le(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
static void put16le(uint8_t* p, uint16_t v) { p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); }
static void put32le(uint8_t* p, uint32_t v) { put16le(p, uint16_t(v)); put16le(p + 2, uint16_t(v >> 16)); }

// --- Constantes de disposition de piste (cf. Hatari fdc.h) ---------------------
static constexpr int GAP1 = 60, GAP2 = 12, GAP3a = 22, GAP3b = 12, GAP4 = 40;
static constexpr int RAW_SECTOR_512 = GAP2 + 3 + 1 + 6 + GAP3a + GAP3b + 3 + 1 + 512 + 2 + GAP4; // 614
static constexpr uint8_t SECTOR_SIZE_512 = 2;
static constexpr uint8_t SECTOR_SIZE_MASK = 0x03;
static constexpr std::size_t kSttHeader = 14, kSttTrackEntry = 6, kSttSectorEntry = 10;
static constexpr int kSttMaxTracks = 86, kSttTrackBytes = 6268;

// Table de timing fixe pour les secteurs « variable » des STX révision 0 (64 o, soit
// 2 o par bloc de 16 o sur un secteur de 512 o). Cf. stx.c:TimingDataDefault.
static const uint8_t TimingDataDefault[] = {
    0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,
    0x00,0x85,0x00,0x85,0x00,0x85,0x00,0x85,0x00,0x85,0x00,0x85,0x00,0x85,0x00,0x85,
    0x00,0x79,0x00,0x79,0x00,0x79,0x00,0x79,0x00,0x79,0x00,0x79,0x00,0x79,0x00,0x79,
    0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f,0x00,0x7f
};

// CRC16-CCITT (poly 0x1021, init 0xFFFF) du WD1772, pour les champs ID synthétisés.
static uint16_t crc16(std::initializer_list<uint8_t> bytes) {
    uint16_t crc = 0xFFFF;
    for (uint8_t b : bytes) {
        crc ^= uint16_t(b) << 8;
        for (int i = 0; i < 8; ++i)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
    return crc;
}

// Piste « simple » : SectorsCount secteurs de 512 o sans bloc d'info (drapeau
// SECTOR_BLOCK absent) → on synthétise des champs ID standard et des positions.
// Cf. STX_BuildSectorsSimple. `p` pointe le début des données (N×512 o).
void StxImage::buildSectorsSimple(Track& trk, const uint8_t* p) {
    int bytePos = GAP1 + GAP2 + 4;   // Pasti pointe juste après 3×$A1 + IDAM $FE
    trk.sectors.resize(trk.sectorsCount);
    for (int s = 0; s < trk.sectorsCount; ++s) {
        Sector& sec = trk.sectors[s];
        sec.saveIndex   = -1;
        sec.dataOffset  = 0;
        // Position calculée en mémoire, sans la limite du champ Pasti sur 16 bits.
        sec.bitPosition = uint32_t(bytePos) * 8;
        sec.readTime    = 0;
        sec.idTrack  = uint8_t(trk.trackNumber & 0x7f);
        sec.idHead   = uint8_t((trk.trackNumber >> 7) & 0x01);
        sec.idSector = uint8_t(s + 1);
        sec.idSize   = SECTOR_SIZE_512;
        sec.idCrc    = crc16({ 0xa1, 0xa1, 0xa1, 0xfe, sec.idTrack, sec.idHead, sec.idSector, sec.idSize });
        sec.fdcStatus  = 0;
        sec.sectorSize = uint16_t(128 << sec.idSize);
        sec.pData      = p + s * 512;
        bytePos += RAW_SECTOR_512;
    }
}

bool StxImage::copyBaseTo(StxImage& out) const {
    if (!out.parse(buf_)) return false;
    // Durées et densités IPF/CTR : posées au montage, absentes des octets STX.
    for (const Track& t : tracks_)
        if (!t.added && t.revolutionBytes)
            if (Track* dest = out.findTrack(t.trackNumber & 0x7F, t.trackNumber >> 7)) {
                dest->revolutionBytes = t.revolutionBytes;
                dest->capturedDensity = t.capturedDensity;
                dest->capturedTrackCycles = t.capturedTrackCycles;
                dest->capturedTrackStable = t.capturedTrackStable;
                for (std::size_t i = 0; i < t.sectors.size(); ++i) {
                    const auto& from = t.sectors[i];
                    auto& to = dest->sectors[i];
                    to.checkWeakCrc = from.checkWeakCrc;
                    to.weakCrcSeed = from.weakCrcSeed;
                    to.weakCrcSuffix = from.weakCrcSuffix;
                    to.weakCrcStable = from.weakCrcStable;
                }
            }
    for (const auto& capture : captures_) {
        auto copy = std::make_unique<StxImage>();
        if (!capture->copyBaseTo(*copy)) return false;
        out.appendCapture(std::move(copy));
    }
    return true;
}

bool StxImage::parse(std::vector<uint8_t> raw) {
    buf_ = std::move(raw);
    valid_ = false;
    tracks_.clear();
    captures_.clear();
    companionPath_.clear();
    hostCompanion_.reset();
    if (hasSttSignature(buf_.data(), buf_.size())) return parseStt();
    if (buf_.size() < 16) return false;

    const uint8_t* const base = buf_.data();
    const uint8_t* const end  = base + buf_.size();
    // Plafonne une taille d'image de piste annoncée par le fichier sur ce qui reste
    // du tampon à partir de `img` (cf. les deux branches TRACK_FLAG_IMAGE plus bas).
    auto clampImage = [](uint16_t sz, const uint8_t* img, const uint8_t* e) -> uint16_t {
        const std::size_t avail = (img <= e) ? std::size_t(e - img) : 0u;
        return uint16_t(avail < std::size_t(sz) ? avail : std::size_t(sz));
    };

    // En-tête (16 o).
    if (std::memcmp(base, "RSY\0", 4) != 0) return false;
    version_         = rd16le(base + 4);
    imagingTool_     = rd16le(base + 6);
    tracksCountHdr_  = base[10];
    revision_        = base[11];

    const uint8_t* p = base + 16;

    for (int t = 0; t < tracksCountHdr_; ++t) {
        if (16u > std::size_t(end - p)) return false;
        const uint8_t* p_cur = p;

        tracks_.emplace_back();
        Track& trk = tracks_.back();
        trk.blockSize    = rd32le(p);      p += 4;
        trk.fuzzySize    = rd32le(p);      p += 4;
        trk.sectorsCount = rd16le(p);      p += 2;
        trk.flags        = rd16le(p);      p += 2;
        trk.mfmSize      = rd16le(p);      p += 2;
        trk.trackNumber  = *p++;
        trk.recordType   = *p++;

        // Valider la taille par soustraction AVANT de former le pointeur de fin :
        // un BlockSize hostile ne doit jamais produire un pointeur hors tableau.
        if (trk.blockSize < 16 || trk.blockSize > std::size_t(end - p_cur)) return false;
        const uint8_t* next = p_cur + trk.blockSize;

        bool simple = false;
        if (trk.sectorsCount > 0 && (trk.flags & TRACK_FLAG_SECTOR_BLOCK) == 0) {
            // Piste = SectorsCount secteurs de 512 o, données juste après l'en-tête.
            // Invariant : « sectorsCount == sectors.size() toujours » — le FDC
            // (nextSectorIDStx/readSectorStx) borne ses parcours sur sectorsCount
            // mais indexe sectors[] : toute désynchronisation = accès hors borne.
            const std::size_t dataBytes = std::size_t(trk.sectorsCount) * 512u;
            if (dataBytes <= std::size_t(next - p))
                buildSectorsSimple(trk, p);       // resize(sectorsCount) → invariant tenu
            else
                trk.sectorsCount = 0;             // image tronquée → piste vide cohérente
            simple = true;
        }

        if (!simple) {
            // Zones optionnelles fuzzy / image de piste.
            const std::size_t sectorInfoBytes = std::size_t(trk.sectorsCount) * 16u;
            if (sectorInfoBytes > std::size_t(next - p)) return false;
            trk.pFuzzy = p + sectorInfoBytes;             // après les blocs secteur
            if (trk.fuzzySize > std::size_t(next - trk.pFuzzy)) return false;
            trk.pTrackData = trk.pFuzzy + trk.fuzzySize;

            if ((trk.flags & TRACK_FLAG_IMAGE) == 0) {
                trk.pTrackImage   = nullptr;
                trk.pSectorsImage = trk.pTrackData;
            // TrackImageSize vient du FICHIER (0..65535) : le plafonner sur ce qui
            // reste réellement du tampon. Sans ça, une .stx tronquée fait lire
            // Fdc::readTrackStx jusqu'à 64 Ko au-delà du tas (la boucle n'est bornée
            // que par trackImageSize). Hatari ne borne pas non plus ([D] stx.c:1095 @ f0736b24) mais
            // NeoST borne tous les autres champs — c'était le dernier trou. On
            // TRONQUE plutôt qu'on ne rejette (esprit du clamp de [D] msa.c:205 @ f0736b24) : une
            // image partiellement valide reste exploitable.
            } else if ((trk.flags & TRACK_FLAG_IMAGE_SYNC) == 0) {
                if (2u <= std::size_t(next - trk.pTrackData)) {
                    trk.trackImageSize = clampImage(rd16le(trk.pTrackData), trk.pTrackData + 2, next);
                    trk.pTrackImage    = trk.trackImageSize ? trk.pTrackData + 2 : nullptr;
                    trk.pSectorsImage  = trk.pTrackData + 2 + trk.trackImageSize;
                } else return false;
            } else {
                if (4u <= std::size_t(next - trk.pTrackData)) {
                    trk.trackImageSyncPos = rd16le(trk.pTrackData);
                    trk.trackImageSize    = clampImage(rd16le(trk.pTrackData + 2), trk.pTrackData + 4, next);
                    trk.pTrackImage       = trk.trackImageSize ? trk.pTrackData + 4 : nullptr;
                    trk.pSectorsImage     = trk.pTrackData + 4 + trk.trackImageSize;
                } else return false;
            }

            if (trk.sectorsCount > 0) {
                trk.sectors.resize(trk.sectorsCount);
                const uint8_t* pFuzzy = trk.pFuzzy;
                bool variableTimings = false;
                uint32_t maxOffsetEnd = 0;

                for (int s = 0; s < trk.sectorsCount; ++s) {
                    if (16u > std::size_t(next - p)) return false;
                    Sector& sec = trk.sectors[s];
                    sec.dataOffset  = rd32le(p);            p += 4;
                    sec.bitPosition = rd16le(p);            p += 2;
                    sec.readTime    = rd16le(p);            p += 2;
                    sec.idTrack     = *p++;
                    sec.idHead      = *p++;
                    sec.idSector    = *p++;
                    sec.idSize      = *p++;
                    sec.idCrc       = uint16_t((p[0] << 8) | p[1]); p += 2;   // ID_CRC en BIG-endian
                    sec.fdcStatus   = *p++;
                    /* reserved */    p++;
                    sec.saveIndex   = -1;

                    if ((sec.fdcStatus & FLAG_RNF) == 0) {
                        sec.sectorSize = uint16_t(128 << (sec.idSize & SECTOR_SIZE_MASK));
                        if (sec.dataOffset <= std::size_t(next - trk.pTrackData)
                            && sec.sectorSize <= std::size_t(next - trk.pTrackData) - sec.dataOffset)
                            sec.pData = trk.pTrackData + sec.dataOffset;
                        if (sec.fdcStatus & FLAG_FUZZY) {
                            if (sec.sectorSize > std::size_t(next - pFuzzy)) return false;
                            sec.pFuzzy = pFuzzy;
                            pFuzzy += sec.sectorSize;
                        }
                        if (sec.pData && sec.dataOffset + sec.sectorSize > maxOffsetEnd)
                            maxOffsetEnd = sec.dataOffset + sec.sectorSize;
                        if (sec.fdcStatus & FLAG_VARIABLE_TIME) variableTimings = true;
                    }
                }

                // Table de timing (après l'image des secteurs).
                trk.pTiming = trk.pTrackData + maxOffsetEnd;
                if (trk.pTiming < trk.pSectorsImage) trk.pTiming = trk.pSectorsImage;

                if (variableTimings) {
                    if (revision_ == 2 && 4u <= std::size_t(next - trk.pTiming)) {
                        trk.timingFlags = rd16le(trk.pTiming);
                        trk.timingSize  = rd16le(trk.pTiming + 2);
                        trk.pTimingData = trk.pTiming + 4;
                    }
                    const uint8_t* pTim = trk.pTimingData;
                    for (int s = 0; s < trk.sectorsCount; ++s) {
                        Sector& sec = trk.sectors[s];
                        sec.pTiming = nullptr;
                        if ((sec.fdcStatus & FLAG_RNF) == 0 && (sec.fdcStatus & FLAG_VARIABLE_TIME)) {
                            if (revision_ == 2) {
                                const std::size_t timingBytes = (sec.sectorSize / 16) * 2u;
                                if (pTim && timingBytes <= std::size_t(next - pTim)) {
                                    sec.pTiming = pTim;
                                    pTim += timingBytes;
                                } else {
                                    pTim = nullptr;
                                }
                            } else if (sec.sectorSize <= 512) {
                                // Table fixe révision 0 : 64 octets = 32 blocs de 16 o,
                                // soit un secteur de 512 o max. Un .stx forgé rév. 0 avec
                                // un secteur de 1024 o à timing variable la ferait déborder
                                // (lecture statique hors bornes) → timing uniforme à la place.
                                sec.pTiming = TimingDataDefault;
                            }
                        }
                    }
                }
            }
        }

        p = next;   // bloc de piste suivant
    }

    valid_ = !tracks_.empty();
    return valid_;
}

bool StxImage::hasSttSignature(const uint8_t* bytes, std::size_t size) {
    return size >= 4 && std::memcmp(bytes, "STEM", 4) == 0;
}

static bool sttMatches(const StxImage::Sector& sector, const wdtrack::Sector& field) {
    return sector.idTrack == field.tr && sector.idHead == field.hd
        && sector.idSector == field.sr && sector.idSize == field.sz && sector.idCrc == field.idCrc
        && sector.pData && field.hasData && sector.sectorSize == field.data.size()
        && std::equal(field.data.begin(), field.data.end(), sector.pData);
}

bool StxImage::parseStt() {
    // [D] Steem SSE @ 4.2.0 R10, diskman.cpp (STEM) et floppy_disk.cpp
    // (GetIDFields, GetRawTrackData, SeekSector). Le répertoire est ordonné
    // par face, les offsets de section sont relatifs au début de TRCK.
    // GetIDFields lit six octets d'ID/CRC puis quatre octets d'offset/taille.
    if (buf_.size() < kSttHeader || rd16le(&buf_[4]) != 1 || !(rd16le(&buf_[8]) & 1)) return false;
    const unsigned cylinders = rd16le(&buf_[10]), heads = rd16le(&buf_[12]);
    if (!cylinders || cylinders > kSttMaxTracks || !heads || heads > 2) return false;
    const std::size_t dataStart = kSttHeader + kSttTrackEntry * cylinders * heads;
    if (dataStart > buf_.size()) return false;
    version_ = 1;
    imagingTool_ = tracksCountHdr_ = revision_ = 0;

    for (unsigned head = 0; head < heads; ++head) {
        for (unsigned cyl = 0; cyl < cylinders; ++cyl) {
            const auto* entry = &buf_[kSttHeader + kSttTrackEntry * (head * cylinders + cyl)];
            const std::size_t offset = rd32le(entry), length = rd16le(entry + 4);
            if (!offset) continue;  // piste non capturée
            if (offset < dataStart || offset > buf_.size() || length < 6
                || length > buf_.size() - offset) return false;
            const auto* p = &buf_[offset];
            if (std::memcmp(p, "TRCK", 4) != 0) return false;
            const unsigned flags = rd16le(p + 4);
            if (!(flags & 3)) return false;

            tracks_.emplace_back();
            Track& t = tracks_.back();
            t.trackNumber = uint8_t(cyl | (head << 7));
            t.flags = TRACK_FLAG_SECTOR_BLOCK;
            t.mfmSize = kSttTrackBytes;
            std::size_t rawSection = 6;
            if (flags & 1) {
                if (length < 12) return false;
                rawSection = rd16le(p + 6);
                const unsigned count = rd16le(p + 10);
                const std::size_t tableEnd = 12 + count * kSttSectorEntry;
                if (tableEnd > length || ((flags & 2) && rawSection < tableEnd)) return false;
                int bytePos = GAP1 + GAP2 + 4;
                for (unsigned index = 0; index < count; ++index) {
                    const auto* id = p + 12 + index * kSttSectorEntry;
                    const std::size_t data = rd16le(id + 6);
                    const unsigned bytes = rd16le(id + 8);
                    if (bytes && (data < tableEnd || data > length || bytes > length - data)) return false;
                    Sector& sector = t.sectors.emplace_back();
                    sector.idTrack = id[0]; sector.idHead = id[1];
                    sector.idSector = id[2]; sector.idSize = id[3];
                    sector.idCrc = uint16_t((id[4] << 8) | id[5]);
                    sector.sectorSize = uint16_t(128 << (sector.idSize & SECTOR_SIZE_MASK));
                    sector.sttDataLength = uint16_t(bytes);
                    sector.dataOffset = uint32_t(offset + data);
                    sector.bitPosition = uint16_t(std::min(bytePos * 8, 0xFFFF));
                    bytePos += RAW_SECTOR_512 - 512 + sector.sectorSize;
                    const uint8_t idField[] = {0xA1, 0xA1, 0xA1, 0xFE, id[0], id[1], id[2], id[3]};
                    if (wdtrack::crc16(idField, sizeof idField) != sector.idCrc)
                        sector.fdcStatus = FLAG_RNF | FLAG_CRC;
                    else if (bytes < sector.sectorSize) sector.fdcStatus = FLAG_RNF;
                    else sector.pData = p + data;
                }
            }
            if (flags & 2) {
                if (rawSection > length || length - rawSection < 8) return false;
                const std::size_t data = rd16le(p + rawSection + 4);
                const unsigned bytes = rd16le(p + rawSection + 6);
                if (!bytes || data < rawSection + 8 || data > length || bytes > length - data) return false;
                t.trackImageSize = t.mfmSize = uint16_t(bytes);
                t.flags |= TRACK_FLAG_IMAGE;
                t.pTrackImage = p + data;
                // Steem lit la table pour les secteurs quand elle existe et
                // garde le flux brut pour READ TRACK. En son absence, seuls
                // les champs identifiables dans le dump sont exposés au FDC.
                auto decoded = wdtrack::parseReadback(t.pTrackImage, t.trackImageSize);
                if (t.sectors.empty()) {
                    t.sttSectorData.reserve(decoded.size());
                    for (auto& field : decoded) {
                        Sector& sector = t.sectors.emplace_back();
                        sector.idTrack = field.tr; sector.idHead = field.hd;
                        sector.idSector = field.sr; sector.idSize = field.sz;
                        sector.idCrc = field.idCrc;
                        sector.sectorSize = uint16_t(field.data.size());
                        sector.bitPosition = uint16_t(std::min((field.idPos + 1) * 8, 0xFFFF));
                        if (!field.idCrcOk) sector.fdcStatus = FLAG_RNF | FLAG_CRC;
                        else if (!field.hasData) sector.fdcStatus = FLAG_RNF;
                        else {
                            sector.pData = t.sttSectorData.emplace_back(std::move(field.data)).data();
                            if (!field.dataCrcOk) sector.fdcStatus |= FLAG_CRC;
                            if (field.deleted) sector.fdcStatus |= FLAG_RECORD_TYPE;
                        }
                    }
                } else {
                    // La table fournit les données à Steem. Une concordance unique
                    // avec le dump donne aussi la position, la DAM et le CRC données.
                    for (auto& sector : t.sectors) {
                        const wdtrack::Sector* match = nullptr;
                        for (const auto& field : decoded) {
                            if (!sttMatches(sector, field)) continue;
                            if (match) { match = nullptr; break; }
                            match = &field;
                        }
                        if (!match) continue;
                        sector.bitPosition = uint16_t(std::min((match->idPos + 1) * 8, 0xFFFF));
                        if (match->deleted) sector.fdcStatus |= FLAG_RECORD_TYPE;
                        if (!match->dataCrcOk) sector.fdcStatus |= FLAG_CRC;
                    }
                    std::stable_sort(t.sectors.begin(), t.sectors.end(), [](const Sector& a, const Sector& b) {
                        return a.bitPosition < b.bitPosition;
                    });
                }
            }
            t.sectorsCount = uint16_t(t.sectors.size());
        }
    }
    return valid_ = !tracks_.empty();
}

int StxImage::sides() const {
    if (valid_ && hasSttSignature(buf_.data(), buf_.size())) return rd16le(&buf_[12]);
    int s = 1;
    for (const Track& t : tracks_)
        if ((t.trackNumber >> 7) & 0x01) { s = 2; break; }
    return s;
}

namespace {
struct SttField {
    std::array<uint8_t, 6> id;
    std::vector<uint8_t> data;
};

std::vector<uint8_t> sttRecord(const std::vector<SttField>& fields, const std::vector<uint8_t>& raw) {
    const std::size_t directoryEnd = 12 + kSttSectorEntry * fields.size();
    const std::size_t dataStart = directoryEnd + (raw.empty() ? 0 : 8 + raw.size());
    std::size_t size = dataStart;
    for (const auto& field : fields) size += field.data.size();
    if (size > UINT16_MAX) return {};
    std::vector<uint8_t> record(dataStart, 0);
    std::memcpy(record.data(), "TRCK", 4);
    put16le(&record[4], raw.empty() ? 1 : 3);
    put16le(&record[6], uint16_t(directoryEnd));
    put16le(&record[10], uint16_t(fields.size()));
    if (!raw.empty()) {
        put16le(&record[directoryEnd], uint16_t(dataStart));
        put16le(&record[directoryEnd + 4], uint16_t(directoryEnd + 8));
        put16le(&record[directoryEnd + 6], uint16_t(raw.size()));
        std::copy(raw.begin(), raw.end(), record.begin() + directoryEnd + 8);
    }
    record.reserve(size);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto& field = fields[i];
        auto* entry = &record[12 + i * kSttSectorEntry];
        std::copy(field.id.begin(), field.id.end(), entry);
        if (field.data.empty()) continue;
        put16le(entry + 6, uint16_t(record.size()));
        put16le(entry + 8, uint16_t(field.data.size()));
        record.insert(record.end(), field.data.begin(), field.data.end());
    }
    return record;
}

std::vector<uint8_t> sttDataField(uint8_t mark, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> field = {0xA1, 0xA1, 0xA1, mark};
    field.insert(field.end(), data.begin(), data.end());
    const uint16_t crc = wdtrack::crc16(field.data(), int(field.size()));
    field.push_back(uint8_t(crc >> 8));
    field.push_back(uint8_t(crc));
    return field;
}

// Une table STT seule ne décrit pas la DAM. Pour WRITE DELETED DATA on ajoute
// un tour de disposition nominale, à partir des champs présents dans la table.
std::vector<uint8_t> sttTrackFromTable(const std::vector<SttField>& fields, unsigned deleted) {
    std::vector<uint8_t> raw(GAP1, 0x4E);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto& field = fields[i];
        raw.insert(raw.end(), GAP2, 0);
        raw.insert(raw.end(), {0xA1, 0xA1, 0xA1, 0xFE});
        raw.insert(raw.end(), field.id.begin(), field.id.end());
        raw.insert(raw.end(), GAP3a, 0x4E);
        raw.insert(raw.end(), GAP3b, 0);
        const std::size_t bytes = 128u << (field.id[3] & SECTOR_SIZE_MASK);
        if (field.data.size() >= bytes) {
            const auto body = sttDataField(i == deleted ? 0xF8 : 0xFB,
                                           {field.data.begin(), field.data.begin() + bytes});
            raw.insert(raw.end(), body.begin(), body.end());
        }
        raw.insert(raw.end(), GAP4, 0x4E);
        if (raw.size() > kSttTrackBytes) return {};
    }
    raw.resize(kSttTrackBytes, 0x4E);
    return raw;
}
}  // namespace

bool StxImage::replaceSttTrack(int track, int head, const std::vector<uint8_t>& record, StxImage& out) const {
    if (!isStt() || !valid_ || track < 0 || track >= kSttMaxTracks || head < 0 || head > 1 || record.empty())
        return false;
    const int oldTracks = rd16le(&buf_[10]), oldHeads = rd16le(&buf_[12]);
    const int tracks = std::max(oldTracks, track + 1), heads = std::max(oldHeads, head + 1);
    std::vector<uint8_t> image(buf_.begin(), buf_.begin() + kSttHeader);
    image.resize(kSttHeader + kSttTrackEntry * tracks * heads);
    put16le(&image[10], uint16_t(tracks));
    put16le(&image[12], uint16_t(heads));
    for (int h = 0; h < heads; ++h) {
        for (int t = 0; t < tracks; ++t) {
            const uint8_t* bytes = record.data();
            std::size_t size = record.size();
            if (t != track || h != head) {
                if (t >= oldTracks || h >= oldHeads) continue;
                const auto* old = &buf_[kSttHeader + kSttTrackEntry * (h * oldTracks + t)];
                const auto offset = rd32le(old);
                if (!offset) continue;
                bytes = &buf_[offset];
                size = rd16le(old + 4);
            }
            auto* entry = &image[kSttHeader + kSttTrackEntry * (h * tracks + t)];
            put32le(entry, uint32_t(image.size()));
            put16le(entry + 4, uint16_t(size));
            image.insert(image.end(), bytes, bytes + size);
        }
    }
    return image.size() <= 8u * 1024 * 1024 && out.parse(std::move(image));
}

bool StxImage::writeSttSector(int track, int head, unsigned index, const std::vector<uint8_t>& data,
                             uint8_t mark, StxImage& out) const {
    const auto* t = findTrack(track, head);
    if (!isStt() || !t || index >= t->sectors.size()) return false;
    const auto& target = t->sectors[index];
    if (data.size() != target.sectorSize) return false;
    std::vector<SttField> fields;
    fields.reserve(t->sectors.size());
    for (const auto& s : t->sectors) {
        SttField field{{s.idTrack, s.idHead, s.idSector, s.idSize, uint8_t(s.idCrc >> 8), uint8_t(s.idCrc)}, {}};
        if (&s == &target) field.data = data;
        else if (s.sttDataLength) field.data.assign(&buf_[s.dataOffset], &buf_[s.dataOffset] + s.sttDataLength);
        else if (s.pData) field.data.assign(s.pData, s.pData + s.sectorSize);
        fields.push_back(std::move(field));
    }
    std::vector<uint8_t> raw;
    if (t->pTrackImage) {
        raw.assign(t->pTrackImage, t->pTrackImage + t->trackImageSize);
        int pos = -1;
        for (const auto& field : wdtrack::parseReadback(raw.data(), int(raw.size()))) {
            if (!sttMatches(target, field)) continue;
            if (pos >= 0) return false;  // ancre ambiguë : ne pas écraser le mauvais champ
            pos = field.dataPos;
        }
        if (pos < 0 || data.size() + 3 >= raw.size()) return false;
        const auto replacement = sttDataField(mark, data);
        for (std::size_t i = 3; i < replacement.size(); ++i)
            raw[(std::size_t(pos) + i - 3) % raw.size()] = replacement[i];
    } else if (mark == 0xF8) {
        raw = sttTrackFromTable(fields, index);
        if (raw.empty()) return false;
    }
    return replaceSttTrack(track, head, sttRecord(fields, raw), out);
}

bool StxImage::writeSttTrack(int track, int head, const std::vector<uint8_t>& flux, StxImage& out) const {
    if (!isStt() || flux.empty()) return false;
    const auto* old = findTrack(track, head);
    std::vector<wdtrack::Sector> found;
    const auto raw = wdtrack::readback(flux.data(), int(flux.size()),
                                      std::max(int(flux.size()), old ? int(old->mfmSize) : kSttTrackBytes), &found);
    std::vector<SttField> fields;
    for (auto& f : found) {
        if (!f.hasData) f.data.clear();
        fields.push_back({{f.tr, f.hd, f.sr, f.sz, uint8_t(f.idCrc >> 8), uint8_t(f.idCrc)}, std::move(f.data)});
    }
    return replaceSttTrack(track, head, sttRecord(fields, raw), out);
}

int StxImage::tracksPerSide() const {
    if (valid_ && hasSttSignature(buf_.data(), buf_.size())) return rd16le(&buf_[10]);
    int maxTrack = 0;
    for (const Track& t : tracks_) {
        const int tr = t.trackNumber & 0x7f;
        if (tr > maxTrack) maxTrack = tr;
    }
    return maxTrack + 1;
}

StxImage::Track* StxImage::findTrack(int track, int side) {
    return const_cast<Track*>(static_cast<const StxImage*>(this)->findTrack(track, side));
}

const StxImage::Track* StxImage::findTrack(int track, int side) const {
    // Hors format, rien : le masque ci-dessous replierait la piste 200 sur la 72 ou
    // la face 2 sur la face 0 (blocs .wd1772 forgés). Le FDC ne demande que 0..90 / 0..1.
    if (track < 0 || track > 0x7f || side < 0 || side > 1) return nullptr;
    const uint8_t want = uint8_t((track & 0x7f) | (side << 7));
    for (const Track& t : tracks_)
        if (t.trackNumber == want) return &t;
    return nullptr;
}

void StxImage::appendCapture(std::unique_ptr<StxImage> capture) {
    captures_.push_back(std::move(capture));
    for (const auto& t : captures_.back()->tracks_)
        if (auto* base = findTrack(t.trackNumber & 0x7f, t.trackNumber >> 7))
            base->captureTurns = unsigned(captures_.size()) + 1;
}

StxImage::Track* StxImage::capturedTrack(Track& base, unsigned turn) {
    if (turn == 0 || base.writeReinterpreted) return &base;
    if (turn >= base.captureTurns || turn > captures_.size()) return nullptr;
    return captures_[turn - 1]->findTrack(base.trackNumber & 0x7f, base.trackNumber >> 7);
}

// [B] WD177X-00 p. 1-13 (SHA-256 a2b26709…fe8388), Write Track : « Formatting the
// disk is accomplished by positioning the R/W head over the desired track number and
// issuing the Write Track Command » ; l'écriture va d'un index au suivant, et LOST
// DATA ne signale qu'un registre de données non chargé à temps. Rien n'y dépend de
// ce que la piste portait : une piste que l'image ne décrit pas (jamais formatée, ou
// non capturée par l'outil d'imagerie) se formate comme une autre.
// [D] Hatari stx.c:2036-2042 @ f0736b24 (FDC_WriteTrack_STX) rend LOST DATA et
// perd l'écriture quand STX_FindTrack échoue : NeoST s'en écarte (grade B > D).
StxImage::Track* StxImage::addTrack(int track, int side) {
    // trackNumber = bits 0-6 piste, bit 7 face : rien d'autre n'est représentable.
    if (track < 0 || track > 0x7f || side < 0 || side > 1) return nullptr;
    if (Track* t = findTrack(track, side)) return t;
    NEOST_F("stx.new_track_len");
    tracks_.emplace_back();
    Track& t = tracks_.back();
    t.trackNumber = uint8_t(track | (side << 7));
    // Piste vide « à bloc secteur » : mfmSize se lit alors en octets (cf.
    // Fdc::bytesPerTrackStx). [F] Un tour DD standard (6 268 octets, BYTES_PER_TRACK
    // de Fdc.cpp, [D] fdc.c:410 @ f0736b24) tant qu'aucun flux n'a été écrit ; ensuite
    // la longueur du flux fait foi (writeMfmSize), comme sur une piste existante.
    // Tranché par : la durée d'un tour mesurée sur un disque formaté par un vrai ST
    // (la vitesse du lecteur fixe la longueur, pas l'image).
    t.flags   = TRACK_FLAG_SECTOR_BLOCK;
    t.mfmSize = 6268;
    t.added   = true;
    return &t;
}

// Retrouve un secteur par sa position angulaire — c'est la clé d'association des
// blocs SECT d'un fichier .wd1772 (cf. Hatari STX_FindSector_By_Position).
StxImage::Sector* StxImage::findSectorByPosition(int track, int side, uint32_t bitPos) {
    Track* t = findTrack(track, side);
    if (!t) return nullptr;
    // sectorsView() et non t->sectors : sur une piste déjà réinterprétée par un
    // WRITE TRACK, les positions angulaires courantes sont celles de writeSectors —
    // chercher dans les secteurs d'origine ne trouvait rien et l'overlay était jeté.
    for (Sector& sec : t->sectorsView())
        if (sec.bitPosition == bitPos) return &sec;
    return nullptr;
}

static StxImage::Sector* matchCaptureSector(StxImage::Track& track, const StxImage::SaveSector& write,
                                           unsigned tolerance) {
    StxImage::Sector* best = nullptr;
    unsigned nearest = tolerance + 1;
    for (auto& sec : track.sectorsView()) {
        if (sec.idTrack != write.idTrack || sec.idHead != write.idHead || sec.idSector != write.idSector
            || sec.idSize != write.idSize || sec.idCrc != write.idCrc) continue;
        if ((sec.fdcStatus & StxImage::FLAG_RNF) && (sec.fdcStatus & StxImage::FLAG_CRC)) continue;
        if (write.data.size() != (128u << (sec.idSize & 3))
            || (sec.sectorSize && write.data.size() != sec.sectorSize)) continue;
        const unsigned delta = unsigned(std::abs(int(sec.bitPosition) - int(write.bitPos)));
        // 50 000 bits DD par tour CTR. Un champ proche de l'index peut changer de côté.
        const unsigned distance = delta <= 50000 ? std::min(delta, 50000 - delta) : delta;
        if (distance < nearest) { best = &sec; nearest = distance; }
        else if (distance == nearest) best = nullptr;
    }
    return best;
}

StxImage::Sector* StxImage::findOverlaySector(const SaveSector& write) {
    auto* base = findTrack(write.track, write.side);
    if (!base) return nullptr;
    auto sameId = [&](const Sector& sec) {
        return sec.idTrack == write.idTrack && sec.idHead == write.idHead
            && sec.idSector == write.idSector && sec.idSize == write.idSize && sec.idCrc == write.idCrc;
    };
    if (base->captureTurns == 1 || base->writeReinterpreted) {
        auto* exact = findSectorByPosition(write.track, write.side, write.bitPos);
        if (write.bitPos > 0xFFFF) return exact && sameId(*exact) ? exact : nullptr;
        if (exact || write.bitPos != 0xFFFF) return exact;
        // Les anciens compagnons écrêtaient les positions longues à FFFF.
        // N'appliquer le bloc que si son ID complet lève toute ambiguïté.
        Sector* match = nullptr;
        for (auto& sec : base->sectorsView()) {
            if (sec.bitPosition <= 0xFFFF || !sameId(sec)) continue;
            if (match) return nullptr;
            match = &sec;
        }
        return match;
    }
    if (write.bitPos > 0xFFFF) return nullptr;   // les tours CTR capturés ont des positions Pasti
    for (unsigned turn = 0; turn < base->captureTurns; ++turn)
        if (auto* capture = capturedTrack(*base, turn))
            if (auto* sector = matchCaptureSector(*capture, write, 0)) return sector;
    return nullptr;
}

void StxImage::bindCapturedWrite(int index) {
    const auto& write = saveSectors[index];
    auto* base = findTrack(write.track, write.side);
    if (!base || base->captureTurns == 1 || base->writeReinterpreted) return;
    // Le même ID doit garder sa position à quatre octets DD près. Départager
    // les ID dupliqués par la distance, en laissant les égalités sans calque.
    for (unsigned turn = 0; turn < base->captureTurns; ++turn)
        if (auto* capture = capturedTrack(*base, turn))
            if (auto* sector = matchCaptureSector(*capture, write, 32)) {
                sector->sectorSize = uint16_t(write.data.size());
                sector->saveIndex = index;
            }
}

void StxImage::clearTrackWrites(Track& track) {
    for (auto& write : saveSectors)
        if (write.track == (track.trackNumber & 0x7f) && write.side == (track.trackNumber >> 7))
            write.used = false;
    for (auto& sector : track.sectorsView()) sector.saveIndex = -1;
}

// =============================================================================
//  Ré-interprétation d'une piste réécrite par WRITE TRACK (au-delà de Hatari, qui
//  laisse « convert pDataWrite into pDataRead » en TODO). Le flux brut écrit par le
//  programme est relu comme le WD1772 relira la piste, par la MÊME analyse que les
//  images .ST (wdtrack::parse, io/WrittenTrack.cpp) : une marque n'en est une que
//  derrière trois A1 de synchro ($F5 écrits), les CRC d'ID et de données sont ceux
//  réellement écrits ($F7 ou octets en clair), la marque de données doit tomber dans
//  les 43 octets après l'ID. [B] WD177X-00 p. 1-9, 1-13, 1-18.
//  L'ancienne règle de NeoST (tout $FE puis le premier $FB/$F8, CRC régénéré)
//  acceptait des marques sans synchro, comme l'extracteur .ST d'avant le 2026-11-11.
//
//  Les secteurs reconstruits remplacent ceux d'origine pour la LECTURE
//  (Track::sectorsView), avec les drapeaux Pasti de leurs défauts : CRC d'ID faux →
//  RNF + CRC ; ID sans champ données → RNF (relancé jusqu'au 5e index par le FDC) ;
//  CRC de données faux → CRC ; marque $F8 → RECORD TYPE. La position angulaire
//  (BitPosition, en bits DD) est l'offset de l'octet qui suit l'IDAM sur la piste
//  relue.
// =============================================================================
namespace {
// Longueur d'un tour de la piste D'ORIGINE (octets MFM) — même dispatch que
// Fdc::bytesPerTrackStx, hors piste réécrite : le flux relu ne dépasse pas l'index.
int originalTrackBytes(const StxImage::Track& t) {
    int sz;
    if (t.revolutionBytes) sz = t.revolutionBytes;
    else if (t.pTrackImage) sz = t.trackImageSize;
    else if ((t.flags & StxImage::TRACK_FLAG_SECTOR_BLOCK) == 0) sz = t.mfmSize / 8;
    else sz = t.mfmSize;
    return sz > 0 ? sz : 6268;   // BYTES_PER_TRACK de Fdc.cpp
}
} // namespace

void StxImage::reinterpretSaveTrack(Track& t) {
    t.writeReinterpreted = false;
    t.writeSectors.clear();
    t.writeData.clear();
    t.writeMfmSize = 0;
    if (t.saveTrackIndex < 0 || t.saveTrackIndex >= int(saveTracks.size())) return;

    const std::vector<uint8_t>& flux = saveTracks[t.saveTrackIndex].data;
    const int n = int(flux.size());
    t.writeMfmSize = uint16_t(n);

    // La piste relue ne déborde pas d'un tour, et au moins du flux lui-même : un
    // flux plus long que la piste d'origine vient d'un tour plus lent.
    const std::vector<wdtrack::Sector> found =
        wdtrack::parse(flux.data(), n, std::max(originalTrackBytes(t), n));
    // Un WRITE TRACK sans ID exploitable a effacé les anciens secteurs.
    // La vue vide doit faire foi aussi au rechargement du bloc TRCK .wd1772,
    // sinon les lectures ressuscitent silencieusement le contenu d'origine.
    t.writeReinterpreted = true;
    if (found.empty()) return;          // piste non formatée, vue active vide

    t.writeData.resize(found.size());
    t.writeSectors.resize(found.size());
    for (std::size_t s = 0; s < found.size(); ++s) {
        const wdtrack::Sector& f = found[s];
        Sector& sec   = t.writeSectors[s];
        sec.idTrack   = f.tr; sec.idHead = f.hd; sec.idSector = f.sr; sec.idSize = f.sz;
        sec.idCrc     = f.idCrc;            // tel qu'écrit, juste ou non
        uint8_t st = 0;
        if (!f.idCrcOk)       st = FLAG_RNF | FLAG_CRC;
        else if (!f.hasData)  st = FLAG_RNF;
        else {
            if (!f.dataCrcOk) st |= FLAG_CRC;
            if (f.deleted)    st |= FLAG_RECORD_TYPE;
        }
        sec.fdcStatus  = st;
        sec.sectorSize = uint16_t(f.data.size());
        if (f.idCrcOk && f.hasData) t.writeData[s] = f.data;
        // Juste après l'IDAM, y compris au-delà du 8192e octet en HD/ED.
        sec.bitPosition = uint32_t(f.idPos + 1) * 8;
        sec.readTime    = 0;
        sec.dataOffset  = 0;
        sec.pFuzzy = nullptr; sec.pTiming = nullptr;
        sec.saveIndex = -1;
    }
    // 2e passe : pointeurs de données (writeData n'est plus redimensionné ensuite).
    // Un secteur RNF n'a pas de données (pData nul, comme une STX Pasti).
    for (std::size_t s = 0; s < found.size(); ++s)
        t.writeSectors[s].pData = t.writeData[s].empty() ? nullptr : t.writeData[s].data();
}

// =============================================================================
//  Persistance .wd1772 — conteneur compatible Hatari (STX_WriteDisk /
//  STX_LoadSaveFile). Extension NDAM optionnelle : les anciens lecteurs gardent
//  les données mais ignorent la DAM, qui peut être perdue lors d'une réécriture.
//
//  En-tête (16 o) : "WD1772" + version(1) + révision(0) + u32BE nbSECT + u32BE nbTRCK.
//  Bloc SECT (20 o + données) : "SECT", u32BE longueur (16+taille), piste, face,
//    u16BE bitPosition, ID piste/face/secteur/taille, u16BE ID_CRC, u16BE taille, données.
//    Extension après les données : "NDAM" + DAM (FB/F8), incluse dans longueur.
//    Absente pour FB à l'écriture ; les anciens SECT sans trailer signifient FB.
//  Bloc TRCK (12 o + données) : "TRCK", u32BE longueur (8+taille), piste, face,
//    u16BE taille du flux écrit, données (flux WRITE TRACK brut).
//
//  Extensions NeoST, blocs qu'Hatari ne saurait pas rattacher :
//   - NTRK (même disposition que TRCK) : piste ABSENTE de l'image d'origine
//     (Track::added, créée par un WRITE TRACK) ;
//   - NSCT (même disposition que SECT, NDAM compris) : tout WRITE SECTOR dont la
//     position n'est pas celle d'un secteur D'ORIGINE de sa piste — piste ajoutée,
//     ou piste existante réécrite par WRITE TRACK, dont les secteurs sont ceux de la
//     piste RÉINTERPRÉTÉE (Track::writeSectors) et n'ont pas leurs positions dans
//     l'image Pasti. Au-delà de 65535 bits, le champ position vaut FFFE et
//     le supplément NPOS + u32BE suit les données et le NDAM éventuel.
//  Ni l'un ni l'autre ne compte dans les nombres de l'en-tête. Raison : [D] Hatari
//  stx.c:677-685 et 648-657 @ f0736b24 (STX_LoadSaveFile) rejette le fichier ENTIER
//  — SECT/TRCK des autres pistes compris, avec une alerte — dès qu'un TRCK ne trouve
//  pas sa piste (STX_FindTrack) ou qu'un SECT ne trouve pas son secteur
//  (STX_FindSector_By_Position, stx.c:1377-1396 : égalité de BitPosition parmi les
//  secteurs de l'image, jamais parmi une piste écrite, qu'Hatari ne réinterprète
//  pas — « TODO : compute interpreted track », stx.c:771) ; il saute en revanche un
//  bloc inconnu (stx.c:692-699, « unknown block, skipping ») et n'indexe ses
//  tableaux, alloués d'après l'en-tête, que sur les SECT/TRCK. Un .wd1772 de NeoST
//  reste ainsi lisible par Hatari, qui garde les écritures qu'il sait placer et
//  ignore les autres (il relit de toute façon les secteurs d'origine d'une piste
//  réécrite). Un SECT dont la position tomberait par hasard sur celle d'un secteur
//  d'origine serait pire qu'un rejet — Hatari le poserait sur le mauvais secteur :
//  le test porte donc sur la piste réécrite, pas seulement sur la position.
//  NeoST relit TRCK et NTRK, SECT et NSCT, à l'identique : un TRCK visant une piste
//  absente crée la piste lui aussi, et les SECT sont relus APRÈS les TRCK (positions
//  de la piste réinterprétée). Un ancien .wd1772 de NeoST (SECT sur piste réécrite)
//  se relit donc tel quel et repart en NSCT à la sauvegarde suivante.
// =============================================================================
static inline void wr16be(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(uint8_t(x >> 8)); v.push_back(uint8_t(x));
}
static inline void wr32be(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(uint8_t(x >> 24)); v.push_back(uint8_t(x >> 16));
    v.push_back(uint8_t(x >> 8));  v.push_back(uint8_t(x));
}
static inline uint16_t rd16be(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
static inline uint32_t rd32be(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

std::vector<uint8_t> StxImage::overlayBytes() const {
    // Piste ajoutée (absente de l'image d'origine) → blocs NSCT/NTRK, hors compteurs
    // de l'en-tête (cf. l'en-tête de section : Hatari indexe ses tableaux sur eux).
    auto added = [this](uint8_t track, uint8_t side) {
        const Track* t = findTrack(track, side);
        return t && t->added;
    };
    // SECT seulement si Hatari retrouve le secteur : piste d'origine NON réécrite
    // (sinon la position est celle de la piste réinterprétée) et position égale à
    // celle d'un secteur de l'image ([D] STX_FindSector_By_Position @ f0736b24).
    auto hatariSect = [this](const SaveSector& ss) {
        const Track* t = findTrack(ss.track, ss.side);
        if (ss.bitPos > 0xFFFF || !t || t->added || t->saveTrackIndex >= 0 || t->writeReinterpreted) return false;
        for (const Sector& sec : t->sectors)
            if (sec.bitPosition == ss.bitPos) return true;
        return false;
    };
    uint32_t nbSect = 0, nbUsed = 0, nbTrck = 0;
    for (const SaveSector& ss : saveSectors)
        if (ss.used) { nbUsed++; if (hatariSect(ss)) nbSect++; }
    for (const SaveTrack& st : saveTracks)
        if (!added(st.track, st.side)) nbTrck++;
    if (nbUsed == 0 && saveTracks.empty()) return {};     // rien à sauver

    std::vector<uint8_t> out;
    out.insert(out.end(), {'W','D','1','7','7','2'});
    out.push_back(1);                                     // version
    out.push_back(0);                                     // révision
    wr32be(out, nbSect);
    wr32be(out, nbTrck);

    for (const SaveSector& ss : saveSectors) {
        if (!ss.used) continue;                           // invalidé par un WRITE TRACK
        if (hatariSect(ss)) out.insert(out.end(), {'S','E','C','T'});
        else                out.insert(out.end(), {'N','S','C','T'});
        const bool deleted = ss.dataMark == 0xF8;
        const bool wide = ss.bitPos > 0xFFFF;
        wr32be(out, uint32_t(16 + ss.data.size() + (deleted ? 5 : 0) + (wide ? 8 : 0)));
        out.push_back(ss.track);
        out.push_back(ss.side);
        // FFFE ne peut pas désigner un ID aligné sur un octet. Un ancien
        // lecteur ne confondra pas cette position avec le premier ID écrêté.
        wr16be(out, wide ? 0xFFFE : uint16_t(ss.bitPos));
        out.push_back(ss.idTrack);
        out.push_back(ss.idHead);
        out.push_back(ss.idSector);
        out.push_back(ss.idSize);
        wr16be(out, ss.idCrc);
        wr16be(out, uint16_t(ss.data.size()));
        out.insert(out.end(), ss.data.begin(), ss.data.end());
        // Extension NeoST v1.0 : Hatari lit SectorSize octets puis saute à
        // BlockLen, donc conserve les données et ignore ce trailer optionnel.
        // Un ancien lecteur qui réécrit le fichier peut perdre cette DAM.
        if (deleted) out.insert(out.end(), {'N','D','A','M', ss.dataMark});
        if (wide) {
            out.insert(out.end(), {'N','P','O','S'});
            wr32be(out, ss.bitPos);
        }
    }
    for (const SaveTrack& st : saveTracks) {
        if (added(st.track, st.side)) out.insert(out.end(), {'N','T','R','K'});
        else                          out.insert(out.end(), {'T','R','C','K'});
        wr32be(out, uint32_t(8 + st.data.size()));
        out.push_back(st.track);
        out.push_back(st.side);
        wr16be(out, uint16_t(st.data.size()));
        out.insert(out.end(), st.data.begin(), st.data.end());
    }

    return out;
}

// Copie de sauvegarde d'un compagnon que ce montage n'a pas su relire en entier : ce qu'il
// n'a pas lu, la réécriture le perdrait. Jamais par-dessus une copie précédente.
bool StxImage::setCompanionAside(const std::string& path, std::string* err) {
    if (!companionUnread_) return true;
    namespace fs = std::filesystem;
    std::error_code ec;
    if (fs::exists(path, ec)) {
        for (int n = 0;; ++n) {
            const std::string bak = path + ".bak" + (n ? std::to_string(n) : std::string());
            if (fs::exists(bak, ec)) continue;
            fs::copy_file(path, bak, ec);
            if (ec) { if (err) *err = "cannot back up the unreadable companion (" + ec.message() + ")"; return false; }
            neost::log::err("[STX] %s could not be read completely, kept as %s\n", path.c_str(), bak.c_str());
            break;
        }
    }
    companionUnread_ = false;
    return true;
}

bool StxImage::saveWd1772(const std::string& path, std::string* err) {
    std::vector<uint8_t> out = overlayBytes();
    if (out.empty() && keptBlocks_.empty()) return true;  // rien à sauver → pas de fichier
    if (!companionUnchanged(path, err)) return false;
    if (out.empty()) {                                    // en-tête seul : aucun SECT ni TRCK
        out = {'W','D','1','7','7','2', 1, 0};
        wr32be(out, 0); wr32be(out, 0);
    }
    // AVANT les nôtres : au rechargement, un bloc de cette image l'emporte.
    out.insert(out.begin() + 16, keptBlocks_.begin(), keptBlocks_.end());
    if (!setCompanionAside(path, err)) return false;
    // Atomique (tmp + rename), comme le .msa : le fichier porte TOUTES les écritures
    // faites sur la STX, et une erreur au milieu d'une réécriture en place (disque
    // plein, support retiré) les perdait d'un coup.
    std::string why;
    if (!neost::hostfile::replaceContents(path, out.data(), out.size(), why)) {
        if (err) *err = why;
        return false;
    }
    companionPath_ = path;
    hostCompanion_ = std::make_shared<CompanionContents>(CompanionContents{std::move(out), true});
    return true;
}

void StxImage::adoptCompanion(const StxImage& current) {
    keptBlocks_ = current.keptBlocks_;
    companionUnread_ = current.companionUnread_;
    companionPath_ = current.companionPath_;
    hostCompanion_ = current.hostCompanion_;
}

bool StxImage::matchesHostOverlay(const std::vector<uint8_t>& overlay) const {
    if (!hostCompanion_) return false;
    if (hostCompanion_->bytes == overlay) return true;
    if (!hostCompanion_->present || hostCompanion_->bytes.empty()) return false;
    // Un ancien compagnon peut contenir des blocs étrangers ou un autre ordre.
    // Comparer alors ce que le montage a réellement pu appliquer à cette image.
    StxImage mounted;
    if (!copyBaseTo(mounted)) return false;
    mounted.loadOverlayBytes(hostCompanion_->bytes, companionPath_);
    return mounted.overlayBytes() == overlay;
}

bool StxImage::replaceWd1772(const std::string& path, std::string* err) {
    // Ne pas sérialiser deux fois le compagnon à chaque écriture de secteur.
    if (!keptBlocks_.empty() || !saveTracks.empty() ||
        std::any_of(saveSectors.begin(), saveSectors.end(), [](const SaveSector& s) { return s.used; }))
        return saveWd1772(path, err);
    if (!companionUnchanged(path, err)) return false;
    namespace fs = std::filesystem;
    std::error_code ec;
    auto status = fs::symlink_status(path, ec);
    if (status.type() != fs::file_type::not_found) {
        if (!ec && fs::is_symlink(status)) status = fs::status(path, ec);
        // Supprimer dépend des droits du dossier, pas de ceux du fichier.
        if (ec || !fs::is_regular_file(status)) {
            if (err) *err = ec ? ec.message() : "not a regular file";
            return false;
        }
        if ((status.permissions() & fs::perms::owner_write) == fs::perms::none) {
            if (err) *err = "read-only file";
            return false;
        }
        if (!setCompanionAside(path, err)) return false;
        fs::remove(path, ec);
        if (ec) {
            if (err) *err = ec.message();
            return false;
        }
    }
    companionUnread_ = false;
    companionPath_ = path;
    hostCompanion_ = std::make_shared<CompanionContents>();
    return true;
}

bool StxImage::readCompanion(const std::string& path, CompanionContents& contents) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto entry = fs::symlink_status(path, ec);
    if (entry.type() == fs::file_type::not_found) return true;
    // Stat avant ouverture : un répertoire ou un tube ne se lit pas comme un fichier.
    if (ec || !fs::is_regular_file(path, ec)) return false;
    contents.present = true;
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) return false;
    const std::streamsize n = f.tellg();
    constexpr std::streamsize kMaxWd1772 = 8 * 1024 * 1024;
    if (n < 0 || n > kMaxWd1772) return false;
    if (n == 0) return true;
    f.seekg(0);
    contents.bytes.resize(static_cast<std::size_t>(n));
    f.read(reinterpret_cast<char*>(contents.bytes.data()), n);
    return f && f.gcount() == n;
}

bool StxImage::companionUnchanged(const std::string& path, std::string* err) const {
    if (companionPath_ != path) return true;
    CompanionContents live;
    if (hostCompanion_ && readCompanion(path, live) && live.present == hostCompanion_->present &&
        live.bytes == hostCompanion_->bytes) return true;
    if (err) *err = "companion changed or could not be read; remount the image";
    return false;
}

bool StxImage::loadWd1772(const std::string& path) {
    keptBlocks_.clear();
    companionUnread_ = false;
    companionPath_ = path;
    auto contents = std::make_shared<CompanionContents>();
    if (!readCompanion(path, *contents)) {
        hostCompanion_.reset();
        return false;
    }
    hostCompanion_ = std::move(contents);
    if (hostCompanion_->bytes.empty()) return false;
    bool whole = false;
    const bool loaded = loadOverlayBytes(hostCompanion_->bytes, path, &keptBlocks_, &whole);
    companionUnread_ = !whole;
    return loaded;
}

bool StxImage::loadOverlayBytes(const std::vector<uint8_t>& in, const std::string& path,
                                std::vector<uint8_t>* kept, bool* whole) {
    if (whole) *whole = false;
    if (hasSttSignature(buf_.data(), buf_.size())) return false;
    if (in.size() < 16) return false;
    if (std::memcmp(in.data(), "WD1772", 6) != 0) return false;
    if (in[6] != 1 || in[7] != 0) {                       // version/révision inconnues
        neost::log::err("[STX] %s: unsupported .wd1772 version %d.%d\n",
                        path.c_str(), in[6], in[7]);
        return false;
    }
    // Les compteurs de l'en-tête (+8/+12) ne servent qu'aux allocations chez
    // Hatari ; on parse les blocs jusqu'à la fin du fichier.
    saveSectors.clear();
    saveTracks.clear();

    // DEUX PASSES, les TRCK d'ABORD. Un WRITE SECTOR effectué APRÈS un WRITE TRACK
    // porte la position angulaire de la piste RÉINTERPRÉTÉE ; en lisant les SECT en
    // premier, on la cherchait parmi les secteurs d'ORIGINE, on ne la trouvait pas
    // (« bloc SECT sans secteur »), et l'overlay était jeté — puis le TRCK
    // reconstruisait writeSectors avec saveIndex = -1. Résultat : la sauvegarde
    // écrite par un jeu sur une piste qu'il venait de formater disparaissait au
    // lancement suivant, sans un mot.
    // Bloc que cette image ne sait pas rattacher : gardé pour la réécriture. Un SECT/TRCK
    // repart en NSCT/NTRK, hors compteurs de l'en-tête, faute de quoi Hatari rejetterait le
    // fichier entier (cf. l'en-tête de section) ; un bloc inconnu repart tel quel.
    auto keep = [&](std::size_t at, std::size_t end, const char* tag) {
        if (!kept) return;
        const std::size_t base = kept->size();
        kept->insert(kept->end(), in.begin() + std::ptrdiff_t(at), in.begin() + std::ptrdiff_t(end));
        if (tag) std::copy_n(tag, 4, kept->begin() + std::ptrdiff_t(base));
    };
    bool complete = true;
    for (int pass = 0; pass < 2; ++pass) {
    const bool wantTrack = (pass == 0);
    std::size_t p = 16;
    while (p + 8 <= in.size()) {
        const uint32_t blockLen = rd32be(&in[p + 4]);
        const std::size_t next = p + 4 + blockLen;        // cf. Hatari : ID(4) + longueur
        if (blockLen < 4 || next > in.size()) break;      // bloc tronqué → on s'arrête là (p ≠ fin)

        // NSCT/NTRK : mêmes dispositions que SECT/TRCK, pour une piste ajoutée.
        const bool isSect = std::memcmp(&in[p], "SECT", 4) == 0 || std::memcmp(&in[p], "NSCT", 4) == 0;
        const bool isTrck = std::memcmp(&in[p], "TRCK", 4) == 0 || std::memcmp(&in[p], "NTRK", 4) == 0;
        if (isSect && blockLen >= 16 && !wantTrack) {
            SaveSector ss;
            const uint8_t* q = &in[p + 8];
            ss.track    = q[0];
            ss.side     = q[1];
            ss.bitPos   = rd16be(q + 2);
            ss.idTrack  = q[4];
            ss.idHead   = q[5];
            ss.idSector = q[6];
            ss.idSize   = q[7];
            ss.idCrc    = rd16be(q + 8);
            const uint16_t size = rd16be(q + 10);
            if (std::size_t(16) + size > blockLen) { complete = false; break; } // données tronquées
            ss.data.assign(q + 12, q + 12 + size);
            // Sans extension (anciens SECT), le WRITE SECTOR était normal.
            // Ignorer tout trailer inconnu, incomplet ou non FB/F8, sans lire
            // au-delà de BlockLen ni transformer un octet en flags arbitraires.
            const uint8_t* extra = q + 12 + size;
            size_t remaining = size_t(blockLen) - 16 - size;
            if (remaining >= 5 && std::memcmp(extra, "NDAM", 4) == 0 &&
                    (extra[4] == 0xFB || extra[4] == 0xF8)) {
                ss.dataMark = extra[4];
                extra += 5;
                remaining -= 5;
            }
            if (ss.bitPos == 0xFFFE && in[p] == 'N' && remaining >= 4
                    && std::memcmp(extra, "NPOS", 4) == 0) {
                if (remaining < 8) { complete = false; break; }
                ss.bitPos = rd32be(extra + 4);
                if (ss.bitPos <= 0xFFFF || (ss.bitPos & 7)) { complete = false; break; }
            }
            Sector* sec = findOverlaySector(ss);
            // ID sans champ de données (RNF seul) réécrit par Write Sector : il a pris la
            // taille de son ID ([B] WD177X-00 p. 1-5, 1-12), comme Fdc::writeSectorStx.
            if (sec && sec->sectorSize == 0 && (sec->fdcStatus & FLAG_RNF)
                    && !(sec->fdcStatus & FLAG_CRC)
                    && ss.data.size() == std::size_t(128u << (sec->idSize & SECTOR_SIZE_MASK)))
                sec->sectorSize = uint16_t(ss.data.size());
            if (sec && ss.data.size() != sec->sectorSize) {
                // Overlay d'une autre taille que le secteur : les lecteurs bouclent
                // sur sec.sectorSize → un bloc plus court ferait lire hors du vector.
                neost::log::err("[STX] %s: SECT block of %zu B for a %u B sector "
                                "(track %d side %d) — not applied\n", path.c_str(),
                                ss.data.size(), sec->sectorSize, ss.track, ss.side);
                keep(p, next, "NSCT");
            } else if (sec) {                             // associe l'overlay à son secteur
                if (ss.bitPos == 0xFFFF && sec->bitPosition > 0xFFFF) ss.bitPos = sec->bitPosition;
                saveSectors.push_back(std::move(ss));
                sec->saveIndex = int(saveSectors.size()) - 1;
                bindCapturedWrite(sec->saveIndex);
            } else {
                neost::log::err("[STX] %s: SECT block with no sector (track %d side %d "
                                "bitpos %u) — not applied\n", path.c_str(), ss.track, ss.side, ss.bitPos);
                keep(p, next, "NSCT");
            }
        } else if (isTrck && blockLen >= 8 && wantTrack) {
            SaveTrack st;
            const uint8_t* q = &in[p + 8];
            st.track = q[0];
            st.side  = q[1];
            const uint16_t size = rd16be(q + 2);
            if (std::size_t(8) + size > blockLen) { complete = false; break; }
            st.data.assign(q + 4, q + 4 + size);
            // Piste absente de l'image : un WRITE TRACK l'avait créée (cf. addTrack),
            // on la recrée. Hors format (piste > 127, face > 1) : bloc ignoré.
            Track* t = addTrack(st.track, st.side);
            if (t) {
                saveTracks.push_back(std::move(st));
                t->saveTrackIndex = int(saveTracks.size()) - 1;
                reinterpretSaveTrack(*t);          // flux rechargé → secteurs lisibles
            } else {
                neost::log::err("[STX] %s: %.4s block outside the STX format (track %d "
                                "side %d) — not applied\n", path.c_str(),
                                reinterpret_cast<const char*>(&in[p]), st.track, st.side);
                keep(p, next, "NTRK");
            }
        } else if (wantTrack && !isSect && !isTrck) {
            neost::log::err("[STX] %s: unknown block \"%.4s\" — not applied\n",
                            path.c_str(), reinterpret_cast<const char*>(&in[p]));
            keep(p, next, nullptr);
        } else if ((isSect && blockLen < 16) || (isTrck && blockLen < 8)) {
            complete = false;                             // bloc plus court que son propre en-tête
        }
        p = next;
    }
    if (p != in.size()) complete = false;
    }
    if (whole) *whole = complete;
    return !saveSectors.empty() || !saveTracks.empty();
}
