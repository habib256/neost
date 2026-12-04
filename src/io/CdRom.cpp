// =============================================================================
//  CdRom.cpp — Lecteur de CD-ROM MMC commun à l'ATAPI et au SCSI (cf. CdRom.hpp).
//
//  Écrit d'après les normes citées dans l'en-tête, sans code repris d'un autre émulateur.
//  « SCSI-2 » = X3T9.2/375D rév. 10L ; « SFF » = SFF-8020i rév. 2.6 ; « MMC » = X3T10/1048D
//  rév. 10A. Les pages sont celles imprimées dans chaque document.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/CdRom.hpp"

#include "core/StateArchive.hpp"
#include "util/Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>

namespace {
// [B] SCSI-2 § 8.2.14.3, table 71 (codes de sense additionnels).
constexpr uint8_t ASC_INVALID_OPCODE = 0x20, ASC_LBA_OUT_OF_RANGE = 0x21,
                  ASC_INVALID_FIELD_CDB = 0x24, ASC_LUN_NOT_SUPPORTED = 0x25,
                  ASC_INVALID_FIELD_PARAM = 0x26, ASC_PARAM_LENGTH = 0x1A,
                  ASC_MEDIUM_CHANGED = 0x28, ASC_POWER_ON_RESET = 0x29,
                  ASC_SAVING_NOT_SUPPORTED = 0x39, ASC_MEDIUM_NOT_PRESENT = 0x3A,
                  ASC_REMOVAL_PREVENTED = 0x53;
// [B] SCSI-2 § 14.2.10.1, tables 255-256 : ADR 1 (position courante), contrôle 4 (piste de
// données, copie interdite). Toute l'image est la piste de données 1 d'un disque d'une session.
constexpr uint8_t kAdrControl = 0x14;

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint16_t be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
void put32(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); }
void put16(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 8); p[1] = uint8_t(v); }
void putText(uint8_t* p, std::size_t n, const char* s) {
    // [B] SFF § 10.8.1.2 p. 94 : ASCII cadré à gauche, complété d'espaces.
    const std::size_t len = std::strlen(s);
    for (std::size_t i = 0; i < n; ++i) p[i] = i < len ? uint8_t(s[i]) : uint8_t(' ');
}
}  // namespace

CdRom::~CdRom() { closeImage(); }

void CdRom::closeImage() {
    if (fp_) std::fclose(fp_);
    fp_ = nullptr;
    path_.clear();
    blocks_ = 0;
    cacheLba_ = -1;
}

bool CdRom::insert(const std::string& path) {
    std::error_code ec;
    const std::uintmax_t size = std::filesystem::file_size(path, ec);
    // Une lecture entière tient dans un compte d'octets de 32 bits (dataLen_) : moins de
    // 4 Gio, soit bien plus que les 870 Mo d'un CD de 99 minutes.
    if (ec || size == 0 || size % kBlock || size > 0xFFFFF800u) {
        neost::log::err("[cdrom] invalid ISO image (empty, not a multiple of 2048 bytes, or 4 GB and over): %s\n",
                        path.c_str());
        return false;
    }
    FILE* fp = std::fopen(path.c_str(), "rb");
    if (!fp) {
        neost::log::err("[cdrom] cannot open: %s\n", path.c_str());
        return false;
    }
    closeImage();
    fp_ = fp;
    path_ = path;
    blocks_ = uint32_t(size / kBlock);
    trayOpen_ = false;
    // [B] SCSI-2 § 7.9 a ; SFF § 10.6 (1). Une unit attention de mise sous tension en
    // attente reste la première rapportée (SCSI-2 § 7.9 note 56 : file d'attente facultative).
    if (ua_ != ASC_POWER_ON_RESET) ua_ = ASC_MEDIUM_CHANGED;
    neost::log::err("[cdrom] %s (%u blocks of 2048 bytes, %.1f MB)\n", path_.c_str(), blocks_,
                    double(size) / (1024.0 * 1024.0));
    return true;
}

bool CdRom::eject(bool force) {
    if (prevent_ && !force) return false;
    closeImage();
    trayOpen_ = false;
    abortCommand();
    return true;
}

uint32_t CdRom::imageFingerprint() const {
    if (!fp_) return 0;
    uint32_t h = 2166136261u;                                   // FNV-1a 32 bits
    auto mix = [&h](uint8_t b) { h ^= b; h *= 16777619u; };
    for (char c : path_) mix(uint8_t(c));
    const uint64_t bytes = uint64_t(blocks_) * kBlock;
    for (int i = 0; i < 8; ++i) mix(uint8_t(bytes >> (8 * i)));
    return h ? h : 1u;
}

void CdRom::powerOn() {
    abortCommand();
    prevent_ = false;
    key_ = kNoSense; asc_ = ascq_ = 0; infoValid_ = false; info_ = 0;
    lastLba_ = 0;
    ua_ = ASC_POWER_ON_RESET;
}

void CdRom::abortCommand() {
    status_ = kGood;
    dataLen_ = 0;
    dataOut_ = false;
    streaming_ = false;
    readLba_ = 0;
    resp_.clear();
}

void CdRom::lbaToMsf(uint32_t lba, uint8_t* msf) {
    // [B] MMC table 173 p. 132 : M = (LBA + 150) / (60 × 75), S et F suivent.
    const uint32_t v = lba + 150;
    msf[0] = uint8_t(std::min<uint32_t>(255, v / (60 * 75)));
    msf[1] = uint8_t(v / 75 % 60);
    msf[2] = uint8_t(v % 75);
}

void CdRom::putAddress(uint8_t* p, uint32_t lba, bool msf) const {
    // [B] SCSI-2 § 14.1.5, table 237 : en MSF, octet réservé puis M, S, F.
    if (msf) { p[0] = 0; lbaToMsf(lba, p + 1); }
    else put32(p, lba);
}

void CdRom::fail(uint8_t key, uint8_t asc, uint8_t ascq, bool info, uint32_t lba) {
    status_ = kCheckCondition;
    key_ = key; asc_ = asc; ascq_ = ascq;
    infoValid_ = info; info_ = info ? lba : 0;
    dataLen_ = 0;
    dataOut_ = false;
    streaming_ = false;
    resp_.clear();
}

bool CdRom::ready() {
    // [B] MMC § 4.1.6 : « not ready » seulement sans disque (tiroir ouvert compris).
    if (fp_ && !trayOpen_) return true;
    fail(kNotReady, ASC_MEDIUM_NOT_PRESENT);
    return false;
}

void CdRom::reply(const uint8_t* data, uint32_t len, uint32_t alloc) {
    // [B] SCSI-2 § 8.2.14 : jamais plus que la longueur d'allocation, sans retoucher les champs
    // de longueur ; MMC § 5.1.2 p. 27 : une allocation nulle ne transfère rien, sans erreur.
    dataLen_ = std::min(len, alloc);
    resp_.assign(data, data + dataLen_);
}

void CdRom::execute(const uint8_t* cdb, unsigned len) {
    executeCommand(cdb, len);
    static const bool trace = std::getenv("NEOST_CDROM_TRACE") != nullptr;
    if (trace) {
        neost::log::err("[cdrom] %s", transport_ == Transport::Scsi ? "scsi" : "atapi");
        for (unsigned i = 0; i < std::min<unsigned>(len, 12); ++i) neost::log::err(" %02X", cdb[i]);
        neost::log::err(" -> status %02X sense %X/%02X/%02X data %u%s\n", status_, key_, asc_, ascq_,
                        dataLen_, dataOut_ ? " (out)" : "");
    }
}

void CdRom::executeCommand(const uint8_t* cdb, unsigned len) {
    std::array<uint8_t, 16> c{};
    std::memcpy(c.data(), cdb, std::min<unsigned>(len, 16));
    opcode_ = c[0];
    status_ = kGood;
    dataLen_ = 0;
    dataOut_ = false;
    streaming_ = false;
    resp_.clear();
    const bool scsi = transport_ == Transport::Scsi;
    if (opcode_ == 0x03) { cmdRequestSense(c.data()); return; }
    // [B] SCSI-2 § 8.2.14 : le sense est effacé à la réception de toute autre commande.
    key_ = kNoSense; asc_ = ascq_ = 0; infoValid_ = false; info_ = 0;
    // [B] SCSI-2 § 7.5.3 : unité logique invalide. Un seul LUN (0). L'ATAPI n'a pas de champ
    // LUN (SFF : octet 1 bits 7-5 réservés).
    if (scsi && (c[1] >> 5) && opcode_ != 0x12) { fail(kIllegalRequest, ASC_LUN_NOT_SUPPORTED); return; }
    // [B] SCSI-2 § 7.9 : INQUIRY s'exécute sans effacer l'unit attention ; toute autre commande
    // (hors REQUEST SENSE) finit en CHECK CONDITION et l'efface.
    if (opcode_ == 0x12) { cmdInquiry(c.data()); return; }
    if (ua_) {
        const uint8_t asc = ua_;
        ua_ = 0;
        fail(kUnitAttention, asc);
        return;
    }
    switch (opcode_) {
    case 0x00:                                            // TEST UNIT READY
        ready();
        break;
    case 0x08:                                            // READ(6), SCSI seulement
        if (!scsi) goto invalid;
        cmdRead(uint32_t(c[1] & 0x1F) << 16 | uint32_t(c[2]) << 8 | c[3], c[4] ? c[4] : 256u);
        break;
    case 0x28:                                            // READ(10)
        cmdRead(be32(&c[2]), be16(&c[7]));
        break;
    case 0xA8:                                            // READ(12)
        cmdRead(be32(&c[2]), be32(&c[6]));
        break;
    case 0x0B: case 0x2B: {                               // SEEK(6) (SCSI), SEEK(10)
        if (opcode_ == 0x0B && !scsi) goto invalid;
        if (!ready()) break;
        const uint32_t lba = opcode_ == 0x0B ? (uint32_t(c[1] & 0x1F) << 16 | uint32_t(c[2]) << 8 | c[3]) : be32(&c[2]);
        if (lba >= blocks_) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba); break; }
        lastLba_ = lba;
        break;
    }
    case 0x1B: cmdStartStop(c.data()); break;              // START STOP UNIT
    case 0x1E:                                            // PREVENT ALLOW MEDIUM REMOVAL
        // [B] SCSI-2 § 9.2.4 ; MMC table 4 : pas de NOT READY pour cette commande.
        prevent_ = c[4] & 1;
        break;
    case 0x25: {                                          // READ CD-ROM CAPACITY
        // [B] SCSI-2 § 14.2.8 : dernier LBA et longueur de bloc. [F] PMI et RelAdr ignorés.
        if (!ready()) break;
        uint8_t b[8];
        put32(b, blocks_ - 1);
        put32(b + 4, kBlock);
        reply(b, 8, 8);
        break;
    }
    case 0x15: case 0x55:                                 // MODE SELECT(6) (SCSI), (10)
        if (opcode_ == 0x15 && !scsi) goto invalid;
        cmdModeSelect(c.data(), opcode_ == 0x55);
        break;
    case 0x1A: case 0x5A:                                 // MODE SENSE(6) (SCSI), (10)
        if (opcode_ == 0x1A && !scsi) goto invalid;
        cmdModeSense(c.data(), opcode_ == 0x5A);
        break;
    case 0x42: cmdReadSubChannel(c.data()); break;
    case 0x43: cmdReadToc(c.data()); break;
    case 0x44: cmdReadHeader(c.data()); break;
    case 0x4E:                                            // STOP PLAY/SCAN : rien ne joue
        ready();
        break;
    case 0xBB:                                            // SET CD SPEED : [F] sans effet
        break;
    case 0xBD: cmdMechanismStatus(c.data()); break;
    case 0xBE: cmdReadCd(c.data(), false); break;
    case 0xB9: cmdReadCd(c.data(), true); break;
    default:
    invalid:
        // [B] SCSI-2 § 14.1.6 : un lecteur sans lecture audio répond aux PLAY AUDIO par
        // ILLEGAL REQUEST ; SFF table 37 p. 92 : pas de commande de 6 octets en ATAPI.
        fail(kIllegalRequest, ASC_INVALID_OPCODE);
        break;
    }
}

void CdRom::cmdInquiry(const uint8_t* c) {
    // [B] SCSI-2 § 8.2.5 : EVPD et page de code non gérés → INVALID FIELD IN CDB.
    if ((c[1] & 1) || c[2]) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
    const bool scsi = transport_ == Transport::Scsi;
    uint8_t b[36] = {};
    // [B] SCSI-2 § 7.5.3 : LUN absent → qualificateur 011b, type 1Fh.
    b[0] = scsi && (c[1] >> 5) ? 0x7F : 0x05;              // CD-ROM
    b[1] = 0x80;                                          // RMB : support amovible
    // [B] SCSI-2 § 8.2.5, table 45 : version ANSI 2 et format de réponse 2 (SCSI-2).
    // [B] SFF § 10.8.1.2 p. 95 : ANSI 0, version ATAPI 2, format de réponse 1.
    b[2] = scsi ? 0x02 : 0x00;
    b[3] = scsi ? 0x02 : 0x21;
    b[4] = 31;                                            // longueur additionnelle
    putText(b + 8, 8, "NeoST");
    putText(b + 16, 16, "CD-ROM");
    putText(b + 32, 4, "1.0");
    reply(b, sizeof b, c[4]);
}

void CdRom::cmdRequestSense(const uint8_t* c) {
    // [B] SCSI-2 § 7.9 (b) : une unit attention en attente est rapportée et effacée.
    if (ua_) {
        key_ = kUnitAttention; asc_ = ua_; ascq_ = 0; infoValid_ = false; info_ = 0;
        ua_ = 0;
    }
    if (transport_ == Transport::Scsi && (c[1] >> 5)) {
        key_ = kIllegalRequest; asc_ = ASC_LUN_NOT_SUPPORTED; ascq_ = 0; infoValid_ = false;
    }
    // [B] SCSI-2 § 8.2.14, table 65 : format 70h, 18 octets, longueur additionnelle 10.
    uint8_t b[18] = {};
    b[0] = uint8_t(0x70 | (infoValid_ ? 0x80 : 0));
    b[2] = key_;
    put32(b + 3, info_);
    b[7] = 10;
    b[12] = asc_;
    b[13] = ascq_;
    reply(b, sizeof b, c[4]);
    status_ = kGood;
    // Sense rendu : effacé pour la commande suivante (§ 8.2.14).
    key_ = kNoSense; asc_ = ascq_ = 0; infoValid_ = false; info_ = 0;
}

void CdRom::cmdRead(uint32_t lba, uint32_t count) {
    if (!ready()) return;
    // [B] SCSI-2 § 9.2.6 (READ(10)) : longueur nulle, aucune donnée, pas d'erreur ; § 9.2.5 :
    // READ(6) code 256 blocs par un compte nul. § 14.1.7 : LBA invalide
    // → ILLEGAL REQUEST, le champ d'information porte le premier LBA invalide.
    if (lba >= blocks_ || count > blocks_ - lba) {
        fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, std::max(lba, blocks_));
        return;
    }
    if (!count) return;
    streaming_ = true;
    readLba_ = lba;
    dataLen_ = count * kBlock;
    lastLba_ = lba + count - 1;
}

void CdRom::cmdStartStop(const uint8_t* c) {
    // [B] SCSI-2 § 9.2.17, table 141 : LoEj à 1 décharge (Start 0) ou charge (Start 1) ;
    // § 9.2.4 : l'éjection est refusée sous PREVENT (ASC 53h/02h, table 71).
    const bool start = c[4] & 1, loej = c[4] & 2;
    if (!loej) return;                                    // [F] arrêt du moteur sans effet
    if (!start) {
        if (prevent_) { fail(kIllegalRequest, ASC_REMOVAL_PREVENTED, 0x02); return; }
        if (fp_) trayOpen_ = true;
        cacheLba_ = -1;
    } else {
        // [F] Le disque rechargé par l'invité ne lève pas d'unit attention : c'est l'invité
        // lui-même qui l'a demandé (SCSI-2 § 7.9 a ne parle que d'un changement possible).
        trayOpen_ = false;
    }
}

void CdRom::cmdModeSense(const uint8_t* c, bool ten) {
    const bool dbd = c[1] & 0x08;
    const uint8_t pc = c[2] >> 6, page = c[2] & 0x3F;
    const uint32_t alloc = ten ? be16(c + 7) : c[4];
    // [B] SCSI-2 § 8.2.10.4 : valeurs sauvées non gérées → SAVING PARAMETERS NOT
    // SUPPORTED.
    if (pc == 3) { fail(kIllegalRequest, ASC_SAVING_NOT_SUPPORTED); return; }
    const bool changeable = pc == 1;                      // masques : rien n'est modifiable
    std::vector<uint8_t> pages;
    auto add = [&](const uint8_t* p, std::size_t n) {
        const std::size_t at = pages.size();
        pages.insert(pages.end(), p, p + n);
        if (changeable) std::fill(pages.begin() + std::ptrdiff_t(at) + 2, pages.end(), 0);
    };
    // [B] SCSI-2 § 14.3.3.3, table 273 : reprise d'erreur de lecture, paramètre 00h.
    // [F] Nombre de relectures (5) d'un lecteur d'époque.
    const uint8_t p01[8] = {0x01, 0x06, 0x00, 0x05, 0, 0, 0, 0};
    // [B] SCSI-2 § 14.3.3.2, table 271 : 60 unités S par M, 75 unités F par S.
    const uint8_t p0d[8] = {0x0D, 0x06, 0x00, 0x00, 0x00, 60, 0x00, 75};
    // [B] MMC § 5.2.3.4, table 103 : ni audio, ni CD-R/RW ; tiroir (001b), éjection par
    // START STOP, verrouillage par PREVENT et son état. [F] Débits d'un lecteur double
    // vitesse (353 Kio/s), tampon de 128 Kio.
    uint8_t p2a[22] = {0x2A, 0x14};
    p2a[6] = uint8_t(0x20 | 0x08 | 0x01 | (prevent_ ? 0x02 : 0));
    put16(p2a + 8, 353);
    put16(p2a + 12, 128);
    put16(p2a + 14, 353);
    switch (page) {
    case 0x01: add(p01, sizeof p01); break;
    case 0x0D: add(p0d, sizeof p0d); break;
    case 0x2A: add(p2a, sizeof p2a); break;
    case 0x3F: add(p01, sizeof p01); add(p0d, sizeof p0d); add(p2a, sizeof p2a); break;
    default: fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return;
    }
    // [B] SCSI-2 § 8.3.3, tables 91-93 : en-tête de 4 (MODE SENSE(6)) ou 8 octets, puis un
    // descripteur de bloc (densité 01h = 2 048 octets de données, § 14.3.3 table 266).
    // [B] MMC annexe B.4.1 p. 149 : pas de descripteur en ATAPI.
    const bool block = transport_ == Transport::Scsi && !dbd;
    const std::size_t head = ten ? 8 : 4, bd = block ? 8 : 0;
    std::vector<uint8_t> b(head + bd + pages.size(), 0);
    const std::size_t total = b.size();
    // [B] SCSI-2 § 14.3.3, table 264 : 01h = CD-ROM de 120 mm, données seules.
    const uint8_t medium = mediumPresent() ? 0x01 : 0x00;
    if (ten) {
        put16(b.data(), uint32_t(total - 2));
        b[2] = medium;
        put16(b.data() + 6, uint32_t(bd));
    } else {
        b[0] = uint8_t(total - 1);
        b[1] = medium;
        b[3] = uint8_t(bd);
    }
    if (block) {
        uint8_t* d = b.data() + head;
        d[0] = 0x01;
        const uint32_t n = std::min<uint32_t>(blocks_, 0xFFFFFF);
        d[1] = uint8_t(n >> 16); d[2] = uint8_t(n >> 8); d[3] = uint8_t(n);
        d[5] = 0; d[6] = uint8_t(kBlock >> 8); d[7] = uint8_t(kBlock);
    }
    std::copy(pages.begin(), pages.end(), b.begin() + std::ptrdiff_t(head + bd));
    reply(b.data(), uint32_t(total), alloc);
}

void CdRom::cmdModeSelect(const uint8_t* c, bool ten) {
    const uint32_t len = ten ? be16(c + 7) : c[4];
    if (!len) return;                                     // [B] SCSI-2 § 8.2.8 : rien à recevoir
    dataOut_ = true;
    dataLen_ = len;
    resp_.assign(len, 0);
}

void CdRom::endDataOut() {
    if (!dataOut_) return;
    dataOut_ = false;
    const bool ten = opcode_ == 0x55;
    const std::size_t head = ten ? 8 : 4;
    const std::vector<uint8_t> p = std::move(resp_);
    resp_.clear();
    dataLen_ = 0;
    if (p.size() < head) { fail(kIllegalRequest, ASC_PARAM_LENGTH); return; }
    const uint32_t bd = ten ? be16(p.data() + 6) : p[3];
    // [B] MMC annexe B.2.2 : l'ATAPI ignore la longueur de bloc du descripteur. En SCSI, seule
    // la longueur de 2 048 octets (ou 0, inchangée) est servie ; une autre → INVALID FIELD IN
    // PARAMETER LIST ([B] SCSI-2 § 8.2.8). [F] Les pages reçues sont ignorées.
    if (transport_ == Transport::Scsi && bd >= 8 && p.size() >= head + 8) {
        const uint8_t* d = p.data() + head;
        const uint32_t length = uint32_t(d[5]) << 16 | uint32_t(d[6]) << 8 | d[7];
        if (length && length != kBlock) fail(kIllegalRequest, ASC_INVALID_FIELD_PARAM);
    }
}

void CdRom::cmdReadToc(const uint8_t* c) {
    if (!ready()) return;
    const bool msf = c[1] & 0x02;
    uint8_t format = c[2] & 0x0F;
    // [B] SFF § 10.8.19 p. 169 : si le Format de l'octet 2 est nul, l'octet 9 (bits 7-6) le
    // porte. En SCSI, l'octet 9 est l'octet de contrôle (SCSI-2 table 260).
    if (!format && transport_ == Transport::Atapi) format = c[9] >> 6;
    const uint32_t alloc = be16(c + 7);
    uint8_t b[4 + 4 * 11] = {};
    uint32_t len = 4;
    switch (format) {
    case 0: {
        // [B] SCSI-2 § 14.2.11, table 261 ; MMC table 70 : en-tête puis un descripteur par
        // piste à partir de la piste demandée, puis la sortie (AAh). Piste 0 : depuis la
        // première ; au-delà de la dernière, hors AAh : INVALID FIELD IN CDB.
        const uint8_t track = c[6];
        if (track > 1 && track != 0xAA) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
        b[2] = 1; b[3] = 1;
        if (track <= 1) {
            uint8_t* d = b + len;
            d[1] = kAdrControl; d[2] = 1;
            putAddress(d + 4, 0, msf);
            len += 8;
        }
        uint8_t* d = b + len;
        d[1] = kAdrControl; d[2] = 0xAA;
        putAddress(d + 4, blocks_, msf);
        len += 8;
        break;
    }
    case 1: {
        // [B] MMC § 5.1.13.3, table 71 : une session, première piste de la dernière session.
        b[2] = 1; b[3] = 1;
        b[5] = kAdrControl; b[6] = 1;
        putAddress(b + 8, 0, msf);
        len = 12;
        break;
    }
    case 2: {
        // [B] MMC § 5.1.13.4, tables 72-73 : TOC brute de la zone d'entrée, points A0h (première
        // piste, type de disque 00h), A1h (dernière piste), A2h (début de la sortie), puis la
        // piste 1 ; adresses toujours en MSF. ATIME ([F] non lu d'un disque réel) à zéro.
        b[2] = 1; b[3] = 1;
        auto desc = [&](uint8_t point, uint8_t pm, uint8_t ps, uint8_t pf) {
            uint8_t* d = b + len;
            d[0] = 1; d[1] = kAdrControl; d[2] = 0; d[3] = point;
            d[8] = pm; d[9] = ps; d[10] = pf;
            len += 11;
        };
        uint8_t out[3], first[3];
        lbaToMsf(blocks_, out);
        lbaToMsf(0, first);
        desc(0xA0, 1, 0x00, 0);
        desc(0xA1, 1, 0, 0);
        desc(0xA2, out[0], out[1], out[2]);
        desc(0x01, first[0], first[1], first[2]);
        break;
    }
    default:
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    // [B] MMC § 5.1.13.2 : la longueur ne compte pas son propre champ et n'est pas réduite par
    // une allocation trop courte.
    put16(b, len - 2);
    reply(b, len, alloc);
}

void CdRom::cmdReadSubChannel(const uint8_t* c) {
    if (!ready()) return;
    const bool msf = c[1] & 0x02, subq = c[2] & 0x40;
    const uint8_t format = c[3];
    const uint32_t alloc = be16(c + 7);
    // [B] SCSI-2 § 14.2.10, tables 252-258. Statut audio 00h : « not supported or not valid »
    // (table 254), le lecteur ne joue pas de son. Position : le dernier bloc visé.
    uint8_t b[48] = {};
    uint32_t len = 4;
    if (subq) {
        switch (format) {
        case 0x00: case 0x01:
            b[4] = format; b[5] = kAdrControl; b[6] = 1; b[7] = 1;
            putAddress(b + 8, lastLba_, msf);
            if (msf) {
                // Relatif à la piste 1, qui commence au LBA 0 : M, S, F sans les 150 blocs.
                b[12] = 0; b[13] = uint8_t(lastLba_ / 4500); b[14] = uint8_t(lastLba_ / 75 % 60); b[15] = uint8_t(lastLba_ % 75);
            } else {
                put32(b + 12, lastLba_);
            }
            len = format == 0x00 ? 48 : 16;               // MCVal, TCVal à 0 : non lus
            break;
        case 0x02:
            b[4] = 0x02;
            len = 24;
            break;
        case 0x03:
            if (c[6] != 1) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
            b[4] = 0x03; b[5] = kAdrControl; b[6] = 1;
            len = 24;
            break;
        default:
            fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
            return;
        }
    }
    put16(b + 2, len - 4);
    reply(b, len, alloc);
}

void CdRom::cmdReadHeader(const uint8_t* c) {
    if (!ready()) return;
    // [B] SCSI-2 § 14.2.9, tables 249-250 : mode de données du bloc (01h, 2 048 octets) et
    // son adresse.
    const bool msf = c[1] & 0x02;
    const uint32_t lba = be32(c + 2);
    if (lba >= blocks_) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba); return; }
    uint8_t b[8] = {0x01};
    putAddress(b + 4, lba, msf);
    reply(b, 8, be16(c + 7));
}

void CdRom::cmdReadCd(const uint8_t* c, bool msf) {
    if (!ready()) return;
    // [B] MMC § 5.1.8-5.1.9, tables 34-37 : type de secteur attendu (0 = tous, 2 = mode 1),
    // octet 9 : 00h rien, 10h données utilisateur seules ; autre sélection (synchro, en-têtes,
    // EDC, sous-canal) non servie par une image « cooked » → INVALID FIELD IN CDB.
    const uint8_t type = (c[1] >> 2) & 7;
    if ((type != 0 && type != 2) || (c[9] & 0xF8 && (c[9] & 0xF8) != 0x10) || (c[10] & 7)) {
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    uint32_t lba, count;
    if (msf) {
        const auto at = [](const uint8_t* p) { return (uint32_t(p[0]) * 60 + p[1]) * 75 + p[2]; };
        const uint32_t from = at(c + 3), to = at(c + 6);
        if (from < 150 || to < from) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
        lba = from - 150;
        count = to - from;
    } else {
        lba = be32(c + 2);
        count = uint32_t(c[6]) << 16 | uint32_t(c[7]) << 8 | c[8];
    }
    if (!(c[9] & 0xF8)) {                                 // aucune donnée demandée
        if (lba >= blocks_ || count > blocks_ - lba) fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba);
        return;
    }
    cmdRead(lba, count);
}

void CdRom::cmdMechanismStatus(const uint8_t* c) {
    // [B] MMC § 5.1.2, table 17 : changeur et mécanisme au repos ; « Door open » sans disque ;
    // LBA courant sur 3 octets ; pas de changeur, donc aucune table d'emplacements.
    uint8_t b[8] = {};
    b[1] = mediumPresent() ? 0 : 0x10;
    b[2] = uint8_t(lastLba_ >> 16); b[3] = uint8_t(lastLba_ >> 8); b[4] = uint8_t(lastLba_);
    reply(b, 8, be16(c + 8));
}

uint8_t CdRom::dataIn(uint32_t offset) {
    if (offset >= dataLen_ || dataOut_) return 0;
    if (!streaming_) return offset < resp_.size() ? resp_[offset] : 0;
    const int64_t lba = int64_t(readLba_) + offset / kBlock;
    if (lba != cacheLba_) {
        cacheLba_ = lba;
        const bool ok = fp_ && fseeko(fp_, off_t(lba) * kBlock, SEEK_SET) == 0
                        && std::fread(cache_.data(), 1, kBlock, fp_) == kBlock;
        // [F] Erreur de l'hôte en pleine lecture : zéros. Un vrai lecteur finirait en MEDIUM
        // ERROR, mais le statut n'est plus modifiable une fois la phase de données ouverte.
        if (!ok) { cache_.fill(0); if (fp_) clearerr(fp_); }
    }
    return cache_[offset % kBlock];
}

void CdRom::dataOutByte(uint32_t offset, uint8_t value) {
    if (dataOut_ && offset < resp_.size()) resp_[offset] = value;
}

void CdRom::serializeIdentity(StateArchive& ar, const char* mismatch, const char* access,
                              const char* changed) const {
    const uint32_t local = imageFingerprint();
    uint32_t fingerprint = local;
    ar(fingerprint);
    ar.check(fingerprint == local, mismatch);
    if (path_.empty()) return;
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(path_, ec);
    ar.check(!ec, access);
    const auto size = std::filesystem::file_size(path_, ec);
    ar.check(!ec, access);
    auto savedTime = int64_t(time.time_since_epoch().count());
    auto savedSize = uint64_t(size);
    ar(savedTime); ar(savedSize);
    ar.check(savedTime == time.time_since_epoch().count() && savedSize == size, changed);
}

void CdRom::serialize(StateArchive& ar) {
    ar(opcode_); ar(status_); ar(key_); ar(asc_); ar(ascq_); ar(infoValid_); ar(info_);
    ar(ua_); ar(prevent_); ar(trayOpen_); ar(lastLba_);
    ar(dataLen_); ar(dataOut_); ar(streaming_); ar(readLba_);
    ar.vec(resp_);
    // Une lecture en cours ne déborde pas de l'image (l'identité du support a été vérifiée
    // par l'en-tête) ; une réponse ou des paramètres reçus tiennent dans resp_.
    ar.check((ua_ == 0 || ua_ == ASC_MEDIUM_CHANGED || ua_ == ASC_POWER_ON_RESET)
                 && (status_ == kGood || status_ == kCheckCondition) && key_ <= 0x0F
                 && !(streaming_ && dataOut_)
                 && (streaming_ ? (fp_ && resp_.empty() && dataLen_ % kBlock == 0
                                   && readLba_ <= blocks_ && dataLen_ / kBlock <= blocks_ - readLba_)
                                : dataLen_ == resp_.size() && resp_.size() <= 0x10000u),
             "CD-ROM: invalid drive state");
    if (ar.loading()) cacheLba_ = -1;
}
