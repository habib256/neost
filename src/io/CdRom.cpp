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
#include "util/Env.hpp"

#include "core/StateArchive.hpp"
#include "util/Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <limits>

namespace {
// [B] SCSI-2 § 8.2.14.3, table 71 (codes de sense additionnels).
constexpr uint8_t ASC_INVALID_OPCODE = 0x20, ASC_LBA_OUT_OF_RANGE = 0x21,
                  ASC_INVALID_FIELD_CDB = 0x24, ASC_LUN_NOT_SUPPORTED = 0x25,
                  ASC_INVALID_FIELD_PARAM = 0x26, ASC_PARAM_LENGTH = 0x1A,
                  ASC_MEDIUM_CHANGED = 0x28, ASC_POWER_ON_RESET = 0x29,
                  ASC_COMMAND_SEQUENCE = 0x2C, ASC_SAVING_NOT_SUPPORTED = 0x39,
                  ASC_MEDIUM_NOT_PRESENT = 0x3A, ASC_REMOVAL_PREVENTED = 0x53,
                  ASC_ILLEGAL_MODE = 0x64;
// [B] SCSI-2 § 14.2.10.1, table 255 : ADR 1, la position courante.
constexpr uint8_t kAdrPosition = 0x10;
// [B] MMC table 105, p. 82 (PDF 95), en milliers d'octets par seconde.
constexpr uint32_t kSpeed1x = 176, kSpeed2x = 353;
constexpr uint32_t kNone = std::numeric_limits<uint32_t>::max();

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint16_t be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
void put32(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); }
void put16(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 8); p[1] = uint8_t(v); }
void putText(uint8_t* p, std::size_t n, const char* s) {
    // [B] SFF § 10.8.1.2 p. 94 : ASCII cadré à gauche, complété d'espaces.
    const std::size_t len = std::strlen(s);
    for (std::size_t i = 0; i < n; ++i) p[i] = i < len ? uint8_t(s[i]) : uint8_t(' ');
}
uint32_t msfToFrames(const uint8_t* p) { return (uint32_t(p[0]) * 60 + p[1]) * 75 + p[2]; }
// [B] SFF § 10.8.6.1, table 62 : atténuation 20 log(niveau / 256), FFh = 0 dB, 00h muet.
float volumeGain(uint8_t v) { return v == 0xFF ? 1.0f : float(v) / 256.0f; }
// Octets ajoutés à chaque bloc de READ CD selon CdRom::streamTail_ : [B] MMC tables 36-37,
// pointeurs C2 (294), C2 et octet d'erreur de bloc avec son octet de bourrage (296), puis le
// sous-canal Q formaté (16).
uint32_t tailBytes(uint8_t t) {
    static constexpr uint16_t n[6] = {0, 16, 294, 296, 294 + 16, 296 + 16};
    return t < 6 ? n[t] : 0;
}
}  // namespace

void CdRom::resetAudioPage() {
    // [B] SFF table 60 p. 111 : SOTC 0, port 0 sur la voie 0 et port 1 sur la voie 1 au
    // volume FFh ; ports 2 et 3 muets. [B] Pioneer, CD-ROM SCSI-2
    // Command Reference V3.1 (1997), page 0Eh, p. 52 : port 0 = voie 1 (gauche), port 1 = voie 2 (droite), volumes FFh.
    sotc_ = false;
    portSel_ = {{1, 2, 0, 0}};
    portVol_ = {{0xFF, 0xFF, 0, 0}};
}

bool CdRom::insert(const std::string& path, const std::function<bool()>& retirePrevious) {
    CdImage next;
    if (!next.open(path)) {
        neost::log::err("[cdrom] %s: %s\n", path.c_str(), next.error().c_str());
        return false;
    }
    if (retirePrevious && !retirePrevious()) return false;
    disc_.swap(next);
    clearTransfer();
    cacheLba_ = audioCacheLba_ = -1;
    trayOpen_ = false;
    stopAudio();
    // [B] SCSI-2 § 7.9 a ; SFF § 10.6 (1). Une unit attention de mise sous tension en
    // attente reste la première rapportée (SCSI-2 § 7.9 note 56 : file d'attente facultative).
    if (ua_ != ASC_POWER_ON_RESET) ua_ = ASC_MEDIUM_CHANGED;
    unsigned audio = 0;
    for (const CdImage::Track& t : disc_.tracks()) audio += t.mode == CdImage::Mode::Audio;
    neost::log::err("[cdrom] %s (%u blocks, %zu tracks of which %u audio, %zu session%s)\n", disc_.path().c_str(),
                    blocks(), disc_.tracks().size(), audio, disc_.sessions().size(),
                    disc_.sessions().size() > 1 ? "s" : "");
    return true;
}

bool CdRom::eject(bool force) {
    if (prevent_ && !force) return false;
    disc_.close();
    cacheLba_ = audioCacheLba_ = -1;
    trayOpen_ = false;
    clearTransfer();
    stopAudio();
    return true;
}

uint32_t CdRom::imageFingerprint() const {
    if (!disc_.isOpen()) return 0;
    uint32_t h = 2166136261u;                                   // FNV-1a 32 bits
    auto mix = [&h](uint8_t b) { h ^= b; h *= 16777619u; };
    for (char c : disc_.path()) mix(uint8_t(c));
    const uint64_t bytes = disc_.totalBytes();
    for (int i = 0; i < 8; ++i) mix(uint8_t(bytes >> (8 * i)));
    return h ? h : 1u;
}

void CdRom::powerOn() {
    abortCommand();
    singleSpeed_ = false;
    prevent_ = false;
    key_ = kNoSense; asc_ = ascq_ = 0; infoValid_ = false; info_ = 0;
    lastLba_ = 0;
    stopAudio();
    resetAudioPage();
    ua_ = ASC_POWER_ON_RESET;
}

void CdRom::abortCommand() {
    status_ = kGood;
    clearTransfer();
}

void CdRom::interruptMediaTransfer() {
    // Changement de fichier côté hôte. La commande interrompue signale le changement
    // elle-même, avec le code de l'unit attention d'une insertion (cf. insert).
    const uint8_t asc = ua_ ? ua_ : ASC_MEDIUM_CHANGED;
    ua_ = 0;
    fail(kUnitAttention, asc);
}

void CdRom::clearTransfer() {
    dataLen_ = 0;
    dataOut_ = false;
    streaming_ = false;
    rawStream_ = false;
    streamBlock_ = kBlock;
    rawFrom_ = 16; rawTo_ = 16 + kBlock;
    streamTail_ = 0;
    readLba_ = 0;
    cut_ = false;
    resp_.clear();
}

void CdRom::stopAudio() {
    // [B] MMC § 5.1.12.1 : sans lecture, 15h « no current audio status ».
    audio_ = kAudioNone;
    playLba_ = playEnd_ = 0;
    playEndError_ = false;
    anchor_ = 0;
}

void CdRom::endAudio() {
    // [B] SFF table 74, p. 127 (PDF 141), et MMC table C.1, p. 150 (PDF 163) : commandes qui
    // arrêtent une lecture ; une commande refusée pour un champ invalide la laisse continuer.
    advanceAudio();
    if (audio_ == kAudioPlaying || audio_ == kAudioPaused) stopAudio();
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
    rawStream_ = false;
    cut_ = false;
    resp_.clear();
}

void CdRom::finishCut() {
    // Dernier octet valide remis à l'hôte : la commande finit en erreur, le champ d'information
    // porte le premier bloc non transféré. Le transfert annoncé (dataLen_) reste entier.
    const uint32_t len = dataLen_;
    const bool raw = rawStream_;
    failIllegalMode(readLba_ + len / streamBlock_);
    dataLen_ = len;
    streaming_ = true;
    rawStream_ = raw;
}

void CdRom::failIllegalMode(uint32_t lba) {
    // Bloc qui n'est pas du type demandé (données lues dans une piste audio, son joué dans une
    // piste de données). [B] SCSI-2 § 14.1.7 et § 14.2.2 : BLANK CHECK. [B] MMC § 4.1.8
    // (mmc.txt « When the command is other than an audio playback operation ») et § 5.1.3 :
    // ILLEGAL REQUEST. Même sur le port SCSI, READ CD et READ CD MSF
    // relèvent de MMC (§ 5.1.8-9 et table A.3 p. 144), absents de SCSI-2.
    const bool scsi2 = transport_ == Transport::Scsi && opcode_ != 0xBE && opcode_ != 0xB9;
    fail(scsi2 ? kBlankCheck : kIllegalRequest, ASC_ILLEGAL_MODE, 0, true, lba);
}

bool CdRom::ready() {
    // [B] MMC § 4.1.6 : « not ready » seulement sans disque (tiroir ouvert compris).
    if (mediumPresent()) return true;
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
    static const bool trace = neost::env::get("NEOST_CDROM_TRACE") != nullptr;
    if (trace) {
        neost::log::err("[cdrom] %s", transport_ == Transport::Scsi ? "scsi" : "atapi");
        for (unsigned i = 0; i < std::min<unsigned>(len, 12); ++i) neost::log::err(" %02X", cdb[i]);
        neost::log::err(" -> status %02X sense %X/%02X/%02X data %u%s audio %02X\n", status_, key_, asc_, ascq_,
                        dataLen_, dataOut_ ? " (out)" : "", audio_);
    }
}

// ---- Lecture audio --------------------------------------------------------------------
// Horloge : la position avance de 75 secteurs par seconde de temps de la machine ([B] SCSI-2
// § 14.1.1 note 170 : « each frame (F field unit) is played in 1/75th of a second »), 588
// paires G/D de 16 bits par secteur (2 352 octets, 44 100 Hz). [F] Pas de temps d'accès : la
// lecture part à la date de la commande.

uint8_t CdRom::audioStatusAt(int64_t t) const {
    if (audio_ != kAudioPlaying) return audio_;
    const int64_t played = t > anchor_ ? (t - anchor_) * 75 / ups_ : 0;
    if (int64_t(playLba_) + played >= int64_t(playEnd_)) return playEndError_ ? kAudioError : kAudioCompleted;
    return kAudioPlaying;
}

uint32_t CdRom::audioLbaAt(int64_t t) const {
    if (audio_ == kAudioPlaying) {
        const int64_t played = t > anchor_ ? (t - anchor_) * 75 / ups_ : 0;
        return uint32_t(std::min<int64_t>(int64_t(playLba_) + played, int64_t(playEnd_) - 1));
    }
    if (audio_ == kAudioPaused) return playLba_;
    return lastLba_;
}

void CdRom::advanceAudio() {
    if (audio_ != kAudioPlaying) return;
    const int64_t t = now();
    const uint8_t s = audioStatusAt(t);
    lastLba_ = audioLbaAt(t);
    if (s == kAudioPlaying) return;
    // [B] SCSI-2 § 14.2.10.1 : fin normale 13h, arrêt sur erreur 14h (type changé, § 14.2.2).
    audio_ = s;
    playLba_ = playEnd_;
}

void CdRom::audioFrame(int64_t date, float& left, float& right) {
    left = right = 0.0f;
    if (audio_ != kAudioPlaying || !mediumPresent() || date < anchor_) return;
    // Position en paires depuis playLba_, avec sa fraction : interpolation linéaire entre deux
    // paires (rééchantillonnage de 44 100 Hz vers la cadence de l'appelant).
    const int64_t num = (date - anchor_) * 44100;
    const int64_t pair = num / ups_;
    const float frac = float(num % ups_) / float(ups_);
    const int64_t total = (int64_t(playEnd_) - playLba_) * CdImage::kFramesPerSector;
    if (pair >= total) return;
    float v[2][2] = {};
    for (int k = 0; k < 2; ++k) {
        const int64_t p = std::min<int64_t>(pair + k, total - 1);
        const int64_t lba = int64_t(playLba_) + p / CdImage::kFramesPerSector;
        if (lba != audioCacheLba_) {
            audioCacheLba_ = lba;
            disc_.readRaw(uint32_t(lba), audioCache_.data());
        }
        // [B] MMC table 41 : G puis D, 16 bits signés petit-boutistes.
        const uint8_t* s = audioCache_.data() + (p % CdImage::kFramesPerSector) * 4;
        v[k][0] = int16_t(uint16_t(s[0] | s[1] << 8)) / 32768.0f;
        v[k][1] = int16_t(uint16_t(s[2] | s[3] << 8)) / 32768.0f;
    }
    const float ch[2] = {v[0][0] + (v[1][0] - v[0][0]) * frac, v[0][1] + (v[1][1] - v[0][1]) * frac};
    // [B] SCSI-2 § 14.3.3.1, table 270 ; SFF table 61 : sélection des voies (0011b : les deux)
    // et volume par port. Ports 0 et 1 = sortie gauche et droite ; ports 2-3 non câblés [F].
    float out[2];
    for (int port = 0; port < 2; ++port) {
        const uint8_t sel = portSel_[size_t(port)] & 0x0F;
        float s = 0.0f;
        int n = 0;
        if (sel & 1) { s += ch[0]; ++n; }
        if (sel & 2) { s += ch[1]; ++n; }
        // [F] Deux voies sur un port : moyenne (aucun document ne dit somme ou moyenne).
        out[port] = n ? s / float(n) * volumeGain(portVol_[size_t(port)]) : 0.0f;
    }
    left = out[0];
    right = out[1];
}

void CdRom::cmdPlay(uint32_t lba, uint32_t count) {
    if (!ready()) return;
    advanceAudio();
    // [B] MMC § 5.1.3 : départ FFFF FFFFh = position courante de la tête.
    if (lba == kNone) lba = audioLbaAt(now());
    // [B] SCSI-2 § 14.2.2 : longueur nulle, aucune lecture, pas d'erreur.
    if (!count) return;
    if (lba >= blocks()) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba); return; }
    const CdImage::Track* t = disc_.trackAt(lba);
    if (!t || t->mode != CdImage::Mode::Audio) { failIllegalMode(lba); return; }
    const uint64_t want = uint64_t(lba) + count;
    // Fin effective : premier bloc hors d'une piste audio ([B] SCSI-2 § 14.2.2 : « If the CD-ROM
    // information type changes … END OF USER AREA ENCOUNTERED » ; en Immed, MMC § 5.1.12.1 : 14h
    // sans erreur différée), ou fin de la piste de départ avec SOTC ([B] SCSI-2 § 14.3.3.1).
    uint32_t end = lba;
    while (end < want) {
        const CdImage::Track* u = disc_.trackAt(end);
        if (!u || u->mode != CdImage::Mode::Audio) break;
        end = uint32_t(std::min<uint64_t>(u->end, want));
        if (sotc_) break;
    }
    playEndError_ = end < want && !(sotc_ && end == t->end);
    audio_ = kAudioPlaying;
    playLba_ = lba;
    playEnd_ = end;
    anchor_ = now();
    lastLba_ = lba;
    audioCacheLba_ = -1;
}

void CdRom::cmdPlayTrackIndex(const uint8_t* c) {
    // [B] SCSI-2 § 14.2.5 et note 174 : index 1 = premier bloc après le pré-gap ; piste ou index
    // de fin au-delà du disque : jusqu'à la fin de la dernière piste. [B] Pioneer, CD-ROM SCSI-2
    // Command Reference V3.1 (1997), § 2.14, p. 73 : un index de départ au-delà du dernier de la piste démarre à la
    // piste suivante si SOTC vaut 0 ; sinon ILLEGAL REQUEST, sans lecture.
    if (!ready()) return;
    const unsigned t1 = c[4], i1 = c[5], t2 = c[7], i2 = c[8];
    const CdImage::Track* a = disc_.trackByNumber(t1);
    if (!a || t1 > t2 || (t1 == t2 && i1 > i2)) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
    uint32_t start;
    if (i1 == 0) start = a->region;
    else if (i1 == 1) start = a->start;
    else if (i1 - 2 < a->indexes.size()) start = a->indexes[i1 - 2];
    else if (sotc_) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
    else start = a->end;
    const CdImage::Track* last = &disc_.tracks().back();
    const CdImage::Track* b = t2 > last->number ? last : disc_.trackByNumber(t2);
    if (!b) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
    uint32_t end = b->end;                               // jusqu'au dernier bloc de l'index i2
    if (t2 <= last->number && i2 == 0) end = b->start;   // index 0 : fin du pré-gap
    else if (t2 <= last->number && i2 - 1 < b->indexes.size()) end = b->indexes[i2 - 1];
    if (end <= start) return;
    cmdPlay(start, end - start);
}

void CdRom::cmdPauseResume(const uint8_t* c) {
    if (!ready()) return;
    advanceAudio();
    const bool resume = c[8] & 1;
    // [B] SCSI-2 § 14.2.1 : pause sur pause et reprise en lecture ne sont pas des erreurs ;
    // [B] MMC § 5.1.2 (mmc.txt 1944-1947) : sinon COMMAND SEQUENCE ERROR.
    if (resume) {
        if (audio_ == kAudioPlaying) return;
        if (audio_ != kAudioPaused) { fail(kIllegalRequest, ASC_COMMAND_SEQUENCE); return; }
        audio_ = kAudioPlaying;
        anchor_ = now();
        audioCacheLba_ = -1;
        return;
    }
    if (audio_ == kAudioPaused) return;
    if (audio_ != kAudioPlaying) { fail(kIllegalRequest, ASC_COMMAND_SEQUENCE); return; }
    // [B] SCSI-2 § 14.2.1 : « hold track state … after the current block is played », reprise
    // « at the block following the last block played ». [F] Le son est coupé à la date de la
    // commande, pas à la fin du bloc (moins de 13,3 ms).
    const int64_t t = now();
    const int64_t elapsed = t > anchor_ ? t - anchor_ : 0;
    const int64_t blocksDone = (elapsed * 75 + ups_ - 1) / ups_;       // bloc entamé compris
    const uint32_t at = uint32_t(std::min<int64_t>(int64_t(playLba_) + blocksDone, playEnd_));
    if (at >= playEnd_) { audio_ = playEndError_ ? kAudioError : kAudioCompleted; playLba_ = playEnd_; return; }
    audio_ = kAudioPaused;
    playLba_ = at;
    lastLba_ = at ? at - 1 : 0;
}

// ---- Commandes -----------------------------------------------------------------------

void CdRom::executeCommand(const uint8_t* cdb, unsigned len) {
    std::array<uint8_t, 16> c{};
    std::memcpy(c.data(), cdb, std::min<unsigned>(len, 16));
    // Le cache contient le bloc formaté selon la commande, pas les octets
    // bruts du disque. À LBA et longueur identiques, Q et en-tête diffèrent.
    cacheLba_ = -1;
    opcode_ = c[0];
    status_ = kGood;
    dataLen_ = 0;
    dataOut_ = false;
    streaming_ = false;
    rawStream_ = false;
    // Tranche de READ CD remise au bloc de 2 048 octets : l'état d'un lecteur hors READ CD
    // ne dépend pas de la commande précédente (l'invariant de serialize l'exige).
    streamBlock_ = kBlock;
    rawFrom_ = 16; rawTo_ = 16 + kBlock;
    streamTail_ = 0;
    cut_ = false;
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
        if (lba >= blocks()) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba); break; }
        endAudio();
        lastLba_ = lba;
        break;
    }
    case 0x1B: cmdStartStop(c.data()); break;              // START STOP UNIT
    case 0x1E:                                            // PREVENT ALLOW MEDIUM REMOVAL
        // [B] SCSI-2 § 9.2.4 ; MMC table 4 : pas de NOT READY pour cette commande.
        prevent_ = c[4] & 1;
        break;
    case 0x25: {                                          // READ CD-ROM CAPACITY
        // [B] SCSI-2 § 14.2.8 et MMC § 5.1.10 p. 45, table 47 : RelAdr,
        // LBA et PMI à zéro. Options non gérées (Pioneer v3.1 p. 87) :
        // ILLEGAL REQUEST, champ du CDB invalide (MMC tables 6 et A.1,
        // p. 18 et 136). En ATAPI ces octets sont réservés et donc ignorés
        // (SFF § 10.1.1 p. 87, table 90 p. 141).
        if (scsi && ((c[1] & 1) || be32(&c[2]) || (c[8] & 1))) {
            fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
            break;
        }
        if (!ready()) break;
        uint8_t b[8];
        put32(b, blocks() - 1);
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
    case 0x45:                                            // PLAY AUDIO(10)
        cmdPlay(be32(&c[2]), be16(&c[7]));
        break;
    case 0xA5:                                            // PLAY AUDIO(12) : SCSI-2, MMC
        cmdPlay(be32(&c[2]), be32(&c[6]));
        break;
    case 0x47: {                                          // PLAY AUDIO MSF
        if (!ready()) break;
        // [B] SCSI-2 § 14.2.4 : départ = fin, rien à jouer ; départ après la fin, ILLEGAL
        // REQUEST. [B] MMC § 5.1.4 : départ FF:FF:FF = position courante.
        const bool here = c[3] == 0xFF && c[4] == 0xFF && c[5] == 0xFF;
        advanceAudio();
        const uint32_t from = here ? audioLbaAt(now()) + 150 : msfToFrames(&c[3]);
        const uint32_t to = msfToFrames(&c[6]);
        if (from == to) break;
        if (from > to) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); break; }
        if (from < 150) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, 0); break; }
        cmdPlay(from - 150, to - from);
        break;
    }
    case 0x48:                                            // PLAY AUDIO TRACK INDEX (SCSI-2)
        if (!scsi) goto invalid;
        cmdPlayTrackIndex(c.data());
        break;
    case 0x4B: cmdPauseResume(c.data()); break;           // PAUSE/RESUME
    case 0x4E:                                            // STOP PLAY/SCAN
        // [B] MMC § 5.1.16 : arrête la lecture ou la pause ; sans lecture, pas une erreur.
        if (!ready()) break;
        advanceAudio();
        if (audio_ == kAudioPlaying || audio_ == kAudioPaused) {
            lastLba_ = audioLbaAt(now());
            stopAudio();
        }
        break;
    case 0xBB: {                                          // SET CD SPEED
        // [B] SFF § 10.8.23, p. 193 (PDF 207) : la vitesse demandée ou une plus lente, FFFFh =
        // maximum, plus vite que le lecteur n'est pas une erreur ; sous 1X, commande refusée et
        // vitesse gardée. 1X = 176 ([B] MMC table 105, p. 82, PDF 95). La vitesse retenue se relit
        // en page 2Ah. [F] Elle ne change pas le débit des lectures.
        const uint32_t speed = be16(&c[2]);
        if (speed < kSpeed1x) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); break; }
        singleSpeed_ = speed < kSpeed2x;
        endAudio();
        break;
    }
    case 0xBD: cmdMechanismStatus(c.data()); break;
    case 0xBE: cmdReadCd(c.data(), false); break;
    case 0xB9: cmdReadCd(c.data(), true); break;
    default:
    invalid:
        // [B] SFF table 37 p. 92 : pas de commande de 6 octets en ATAPI, ni PLAY AUDIO TRACK
        // INDEX ; SCAN (BAh) et PLAY CD (BCh), facultatifs, ne sont pas servis.
        fail(kIllegalRequest, ASC_INVALID_OPCODE);
        break;
    }
}

void CdRom::cmdInquiry(const uint8_t* c) {
    // [B] SCSI-2 § 8.2.5 : EVPD et page de code non gérés → INVALID FIELD IN CDB.
    // [B] SFF table 38 p. 93 et § 10.1.1 p. 87 : octets 1 et 2 réservés.
    const bool scsi = transport_ == Transport::Scsi;
    if (scsi && ((c[1] & 1) || c[2])) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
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
    putText(b + 32, 4, "1.1");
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

uint32_t CdRom::firstNonData(uint32_t lba, uint32_t count) const {
    const uint64_t end = uint64_t(lba) + count;
    uint64_t at = lba;
    while (at < end) {
        const CdImage::Track* t = disc_.trackAt(uint32_t(at));
        if (!t || t->mode == CdImage::Mode::Audio) return uint32_t(at);
        at = t->end;
    }
    return kNone;
}

void CdRom::cmdRead(uint32_t lba, uint32_t count) {
    if (!ready()) return;
    // [B] SCSI-2 § 9.2.6 (READ(10)) : longueur nulle, aucune donnée, pas d'erreur ; § 9.2.5 :
    // READ(6) code 256 blocs par un compte nul. § 14.1.7 : LBA invalide
    // → ILLEGAL REQUEST, le champ d'information porte le premier LBA invalide.
    if (lba >= blocks() || count > blocks() - lba) {
        fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, std::max(lba, blocks()));
        return;
    }
    if (!count) return;
    // [B] SCSI-2 § 14.1.7 : un bloc hors d'une piste de données (audio, intervalle entre
    // sessions) → ILLEGAL MODE FOR THIS TRACK. Les blocs qui le précèdent sont transférés :
    // déduit de READ CD, [B] MMC § 5.1.8, p. 36 (PDF 49).
    if (const uint32_t bad = firstNonData(lba, count); bad != kNone) {
        if (bad == lba) { failIllegalMode(bad); return; }
        count = bad - lba;
        cut_ = true;
    }
    endAudio();                                           // déduit pour READ(6), absente de l'ATAPI
    streaming_ = true;
    rawStream_ = false;
    streamBlock_ = kBlock;
    streamTail_ = 0;
    readLba_ = lba;
    dataLen_ = count * kBlock;
    lastLba_ = lba + count - 1;
}

void CdRom::cmdStartStop(const uint8_t* c) {
    // [B] SCSI-2 § 9.2.17, table 141 : LoEj à 1 décharge (Start 0) ou charge (Start 1) ;
    // § 9.2.4 : l'éjection est refusée sous PREVENT (ASC 53h/02h, table 71).
    const bool start = c[4] & 1, loej = c[4] & 2;
    // START STOP UNIT arrête la lecture audio (cf. endAudio), Start 1 compris : les tables ne
    // distinguent pas. [F] Une éjection refusée la laisse continuer.
    if (start) endAudio();
    else if (!(loej && prevent_)) stopAudio();
    // [B] SFF § 8.5, p. 77 (PDF 91) : un accès au support relance le moteur, sans erreur.
    if (!loej) return;                                    // arrêt du moteur sans autre effet
    if (!start) {
        // [B] SFF tables 84 et 85 p. 136, table 156 p. 198 : clé 02h
        // même à vide en ATAPI. MMC rév. 10A, annexe normative A, table
        // A.1 p. 139 : clé 05h pour 53h/02h sur le lecteur SCSI.
        if (prevent_) {
            fail(transport_ == Transport::Atapi ? kNotReady : kIllegalRequest, ASC_REMOVAL_PREVENTED, 0x02);
            return;
        }
        trayOpen_ = true;  // Le tiroir peut aussi s’ouvrir à vide (SFF table 59).
        cacheLba_ = -1;
    } else {
        // [B] SFF § 10.6 p. 90-91, 28h/00h p. 185 et MMC table A.1
        // p. 137 : un passage de non prêt à prêt signale un changement
        // possible. Le tiroir était ouvert, même si l’image reste la même.
        if (trayOpen_ && disc_.isOpen()) ua_ = ASC_MEDIUM_CHANGED;
        trayOpen_ = false;
    }
}

namespace {
// Données fixes communes à la réponse MODE SENSE et au contrôle MODE SELECT.
// [B] SCSI-2 § 14.3.3.3, table 273 : reprise d'erreur de lecture, paramètre 00h.
// [F] Nombre de relectures (5) à vérifier sur un lecteur d’époque par
// MODE SENSE, page 01h par défaut, octet 3.
constexpr uint8_t kRecoveryPage[8] = {0x01, 0x06, 0x00, 0x05, 0, 0, 0, 0};
// [B] SCSI-2 § 14.3.3.2, table 271 : 60 unités S par M, 75 unités F par S.
constexpr uint8_t kDevicePage[8] = {0x0D, 0x06, 0x00, 0x00, 0x00, 60, 0x00, 75};
constexpr uint8_t kAudioImmediate = 0x04;
constexpr uint16_t kAudioRate = 75;
}  // namespace

void CdRom::cmdModeSense(const uint8_t* c, bool ten) {
    const bool dbd = c[1] & 0x08;
    const uint8_t pc = c[2] >> 6, page = c[2] & 0x3F;
    const uint32_t alloc = ten ? be16(c + 7) : c[4];
    // [B] SCSI-2 § 8.2.10.4 : valeurs sauvées non gérées → SAVING PARAMETERS NOT
    // SUPPORTED.
    if (pc == 3) { fail(kIllegalRequest, ASC_SAVING_NOT_SUPPORTED); return; }
    const bool changeable = pc == 1, defaults = pc == 2;
    std::vector<uint8_t> pages;
    auto add = [&](const uint8_t* p, std::size_t n, const uint8_t* mask = nullptr) {
        const std::size_t at = pages.size();
        pages.insert(pages.end(), p, p + n);
        if (changeable)
            for (std::size_t i = 2; i < n; ++i) pages[at + i] = mask ? mask[i] : 0;
    };
    // [B] SCSI-2 § 14.3.3.1, table 268 ; SFF table 60 : Immed toujours 1 (l'ATAPI rend son
    // statut dès le départ de la lecture), SOTC, 75 blocs par seconde, ports et volumes.
    // Écart au lecteur SCSI, voulu : Immed y est modifiable et 0 retient le statut jusqu'à la fin ([B] Pioneer V3.1, p. 53) ; un lecteur qui tient
    // le bus jusqu'à la fin du morceau n'est pas modélisé.
    uint8_t p0e[16] = {0x0E, 0x0E};
    const bool dflt = defaults;
    p0e[2] = uint8_t(kAudioImmediate | ((dflt ? false : sotc_) ? 0x02 : 0));
    put16(p0e + 6, kAudioRate);
    for (int i = 0; i < 4; ++i) {
        p0e[8 + 2 * i] = dflt ? (i == 0 ? 1 : i == 1 ? 2 : 0) : portSel_[size_t(i)];
        p0e[9 + 2 * i] = dflt ? (i < 2 ? 0xFF : 0) : portVol_[size_t(i)];
    }
    const uint8_t m0e[16] = {0, 0, 0x02, 0, 0, 0, 0, 0, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0xFF};
    // [B] MMC § 5.2.3.4, table 103 : lecture audio et sous-canal (octet 4 : Audio Play, multi
    // session ; octet 5 : commandes CD-DA, flux exact, ISRC, UPC), tiroir (001b), éjection par
    // START STOP, verrouillage par PREVENT et son état ; volume et coupure par voie (octet 7),
    // 256 niveaux. Choix de NeoST : lecteur double vitesse, tampon de 128 Kio ; [B] sa
    // valeur, 353, est celle de MMC table 105, p. 82 (PDF 95).
    uint8_t p2a[22] = {0x2A, 0x14};
    p2a[4] = 0x01 | 0x40;
    p2a[5] = 0x01 | 0x02 | 0x20 | 0x40;
    p2a[6] = uint8_t(0x20 | 0x08 | 0x01 | (prevent_ ? 0x02 : 0));
    p2a[7] = 0x03;
    put16(p2a + 8, kSpeed2x);
    put16(p2a + 10, 256);
    put16(p2a + 12, 128);
    put16(p2a + 14, singleSpeed_ && !defaults ? kSpeed1x : kSpeed2x);     // vitesse courante
    switch (page) {
    case 0x01: add(kRecoveryPage, sizeof kRecoveryPage); break;
    case 0x0D: add(kDevicePage, sizeof kDevicePage); break;
    case 0x0E: add(p0e, sizeof p0e, m0e); break;
    case 0x2A: add(p2a, sizeof p2a); break;
    case 0x3F:
        add(kRecoveryPage, sizeof kRecoveryPage); add(kDevicePage, sizeof kDevicePage); add(p0e, sizeof p0e, m0e); add(p2a, sizeof p2a);
        break;
    default: fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return;
    }
    // [B] SCSI-2 § 8.3.3, tables 91-93 : en-tête de 4 (MODE SENSE(6)) ou 8 octets, puis un
    // descripteur de bloc (densité 01h = 2 048 octets de données, § 14.3.3 table 266).
    // [B] MMC annexe B.4.1 p. 149 : pas de descripteur en ATAPI.
    const bool block = transport_ == Transport::Scsi && !dbd;
    const std::size_t head = ten ? 8 : 4, bd = block ? 8 : 0;
    std::vector<uint8_t> b(head + bd + pages.size(), 0);
    const std::size_t total = b.size();
    // [B] SCSI-2 § 14.3.3, table 264 : 01h données seules, 02h audio seul, 03h mixte (120 mm).
    // [B] SFF table 59 p. 109-110 : 70h fermé vide, 71h ouvert.
    uint8_t medium = transport_ == Transport::Atapi ? (trayOpen_ ? 0x71 : 0x70) : 0x00;
    if (mediumPresent()) {
        bool data = false, audio = false;
        for (const CdImage::Track& t : disc_.tracks()) (t.mode == CdImage::Mode::Audio ? audio : data) = true;
        medium = data && audio ? 0x03 : audio ? 0x02 : 0x01;
    }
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
        const uint32_t n = std::min<uint32_t>(blocks(), 0xFFFFFF);
        d[1] = uint8_t(n >> 16); d[2] = uint8_t(n >> 8); d[3] = uint8_t(n);
        d[5] = 0; d[6] = uint8_t(kBlock >> 8); d[7] = uint8_t(kBlock);
    }
    std::copy(pages.begin(), pages.end(), b.begin() + std::ptrdiff_t(head + bd));
    reply(b.data(), uint32_t(total), alloc);
}

void CdRom::cmdModeSelect(const uint8_t* c, bool ten) {
    // [B] SFF § 10.8.4 p. 103 : aucune page sauvegardable. SP est
    // un champ du paquet, donc 24h, distinct du 39h de MODE SENSE.
    if (transport_ == Transport::Atapi && (c[1] & 1)) {
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    const uint32_t len = ten ? be16(c + 7) : c[4];
    if (!len) return;                                     // [B] SCSI-2 § 8.2.8 : rien à recevoir
    dataOut_ = true;
    dataLen_ = len;
    resp_.assign(len, 0);
}

void CdRom::applyAudioPage(const uint8_t* p, std::size_t n) {
    // [B] SCSI-2 § 14.3.3.1 : la page s'applique aussi à la lecture en cours (volume, voies).
    if (n < 16) return;
    sotc_ = (p[2] & 0x02) != 0;
    for (int i = 0; i < 4; ++i) {
        portSel_[size_t(i)] = p[8 + 2 * i] & 0x0F;
        portVol_[size_t(i)] = p[9 + 2 * i];
    }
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
    const bool atapi = transport_ == Transport::Atapi;
    const uint32_t bd = atapi ? 0 : (ten ? be16(p.data() + 6) : p[3]);
    // [B] Pioneer SCSI-2 V3.1 § 2.5–6 p. 25, 27 et 29 : zéro ou un
    // descripteur de huit octets. Distinguer liste tronquée et champ invalide.
    if (bd > p.size() - head) { fail(kIllegalRequest, ASC_PARAM_LENGTH); return; }
    if (bd && bd != 8) { fail(kIllegalRequest, ASC_INVALID_FIELD_PARAM); return; }
    // [B] MMC annexe B.2.2 : l'ATAPI ignore la longueur de bloc du descripteur. En SCSI, seule
    // la longueur de 2 048 octets (ou 0, inchangée) est servie ; une autre → INVALID FIELD IN
    // PARAMETER LIST ([B] SCSI-2 § 8.2.8).
    if (bd) {
        const uint8_t* d = p.data() + head;
        const uint32_t length = uint32_t(d[5]) << 16 | uint32_t(d[6]) << 8 | d[7];
        if (length && length != kBlock) { fail(kIllegalRequest, ASC_INVALID_FIELD_PARAM); return; }
    }
    // [B] SFF § 10.8.4 p. 103-104 : valider toute la liste contre les
    // valeurs antérieures. Une erreur sur la dernière page ne doit pas
    // modifier le volume. Seule la page audio a des champs modifiables.
    std::size_t at = head + bd;
    const uint8_t* audio = nullptr;
    while (at < p.size()) {
        if (p.size() - at < 2) { fail(kIllegalRequest, ASC_PARAM_LENGTH); return; }
        const uint8_t* page = p.data() + at;
        const std::size_t n = std::size_t(page[1]) + 2;
        if (n > p.size() - at) { fail(kIllegalRequest, ASC_PARAM_LENGTH); return; }
        // [B] SFF § 10.1.1 et tables 56, 60, 63, 65 : ne pas tester les
        // bits réservés. Comparer les champs fixes annoncés par MODE SENSE.
        bool valid;
        switch (page[0] & 0x3F) {
        case 0x01:
            valid = !atapi || (n == sizeof kRecoveryPage && (page[2] & 0x37) == kRecoveryPage[2]
                               && page[3] == kRecoveryPage[3]);
            break;
        case 0x0D:
            valid = !atapi || (n == sizeof kDevicePage && (page[3] & 0x0F) == kDevicePage[3]
                               && std::equal(page + 4, page + 8, kDevicePage + 4));
            break;
        case 0x0E:
            valid = n == 16 && (!atapi || ((page[2] & kAudioImmediate) && be16(page + 6) == kAudioRate));
            audio = page;
            break;
        case 0x2A: case 0x3F:
            // [B] SFF § 10.8.6.4 p. 118 et MMC § 5.2.3.4 : 2Ah en lecture
            // seule. 3Fh ne vaut que pour MODE SENSE (SFF table 56).
            valid = false;
            break;
        default:
            // [F] Tolérance SCSI des pages inconnues à vérifier sur un lecteur
            // SCSI-2 en envoyant une page constructeur absente de MODE SENSE.
            valid = !atapi;
            break;
        }
        if (!valid) {
            fail(kIllegalRequest, ASC_INVALID_FIELD_PARAM);
            return;
        }
        at += n;
    }
    if (audio) applyAudioPage(audio, 16);
}

void CdRom::cmdReadToc(const uint8_t* c) {
    if (!ready()) return;
    const bool msf = c[1] & 0x02;
    uint8_t format = c[2] & 0x0F;
    // [B] SFF § 10.8.19 p. 169 : si le Format de l'octet 2 est nul, l'octet 9 (bits 7-6) le
    // porte. En SCSI, l'octet 9 est l'octet de contrôle (SCSI-2 table 260).
    if (!format && transport_ == Transport::Atapi) format = c[9] >> 6;
    const uint32_t alloc = be16(c + 7);
    const auto& tracks = disc_.tracks();
    const auto& sessions = disc_.sessions();
    std::vector<uint8_t> b(4, 0);
    switch (format) {
    case 0: {
        // [B] SCSI-2 § 14.2.11, table 261 ; MMC table 70 : en-tête puis un descripteur par
        // piste à partir de la piste demandée, puis la sortie (AAh) de la dernière session.
        // Piste 0 : depuis la première ; au-delà de la dernière, hors AAh : INVALID FIELD.
        const uint8_t track = c[6];
        const uint8_t first = tracks.front().number, last = tracks.back().number;
        if (track > last && track != 0xAA) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
        b[2] = first; b[3] = last;
        auto desc = [&](uint8_t control, uint8_t number, uint32_t lba) {
            uint8_t d[8] = {0, uint8_t(kAdrPosition | control), number, 0};
            putAddress(d + 4, lba, msf);
            b.insert(b.end(), d, d + 8);
        };
        if (track != 0xAA)
            for (const CdImage::Track& t : tracks)
                if (t.number >= track) desc(t.control, t.number, t.start);
        desc(tracks.back().control & 0x04, 0xAA, disc_.leadOut());
        break;
    }
    case 1: {
        // [B] MMC § 5.1.13.3, table 71 : première et dernière session, première piste de la
        // dernière session.
        const CdImage::Track& t = tracks[sessions.back().firstTrack];
        b[2] = 1; b[3] = sessions.back().number;
        uint8_t d[8] = {0, uint8_t(kAdrPosition | t.control), t.number, 0};
        putAddress(d + 4, t.start, msf);
        b.insert(b.end(), d, d + 8);
        break;
    }
    case 2: {
        // [B] MMC § 5.1.13.4, tables 72-75 : TOC brute de chaque zone d'entrée, dans l'ordre
        // A0h (première piste, type de disque : 00h, ou 20h si la première piste est en mode
        // 2), A1h (dernière piste), A2h (début de la sortie), pistes ; adresses toujours en
        // MSF. Entre deux sessions, B0h (ADR 5) : début de la zone de programme suivante.
        // [F] ATIME à zéro (non lu d'un disque réel) ; B0h : zéro pointeur de mode 5, fin
        // maximale de la sortie extérieure à 79:59:74 ; ni C0h ni C1h.
        b[2] = 1; b[3] = sessions.back().number;
        for (std::size_t s = 0; s < sessions.size(); ++s) {
            const CdImage::Session& se = sessions[s];
            const CdImage::Track& ft = tracks[se.firstTrack];
            const CdImage::Track& lt = tracks[se.lastTrack];
            auto desc = [&](uint8_t adr, uint8_t control, uint8_t point, const uint8_t* ms, uint8_t zero,
                            uint8_t pm, uint8_t ps, uint8_t pf) {
                uint8_t d[11] = {se.number, uint8_t(adr << 4 | control), 0, point,
                                 ms ? ms[0] : uint8_t(0), ms ? ms[1] : uint8_t(0), ms ? ms[2] : uint8_t(0),
                                 zero, pm, ps, pf};
                b.insert(b.end(), d, d + 11);
            };
            const uint8_t type = ft.mode == CdImage::Mode::Mode2 ? 0x20 : 0x00;
            desc(1, ft.control, 0xA0, nullptr, 0, ft.number, type, 0);
            desc(1, lt.control, 0xA1, nullptr, 0, lt.number, 0, 0);
            uint8_t out[3];
            CdImage::lbaToMsf(se.leadOut, out);
            desc(1, lt.control & 0x04, 0xA2, nullptr, 0, out[0], out[1], out[2]);
            for (std::size_t i = se.firstTrack; i <= se.lastTrack; ++i) {
                uint8_t at[3];
                CdImage::lbaToMsf(tracks[i].start, at);
                desc(1, tracks[i].control, tracks[i].number, nullptr, 0, at[0], at[1], at[2]);
            }
            if (s + 1 < sessions.size()) {
                uint8_t next[3];
                CdImage::lbaToMsf(tracks[sessions[s + 1].firstTrack].region, next);
                desc(5, lt.control, 0xB0, next, 0, 79, 59, 74);
            }
        }
        break;
    }
    default:
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    // [B] MMC § 5.1.13.2 : la longueur ne compte pas son propre champ et n'est pas réduite par
    // une allocation trop courte.
    put16(b.data(), uint32_t(b.size() - 2));
    reply(b.data(), uint32_t(b.size()), alloc);
}

void CdRom::cmdReadSubChannel(const uint8_t* c) {
    if (!ready()) return;
    advanceAudio();
    const bool msf = c[1] & 0x02, subq = c[2] & 0x40;
    const uint8_t format = c[3];
    const uint32_t alloc = be16(c + 7);
    // [B] SCSI-2 § 14.2.10, tables 252-259. Position : en lecture audio, le dernier secteur
    // joué (§ 14.2.10.1 a) ; sinon le dernier bloc visé (b).
    uint8_t b[48] = {};
    uint32_t len = 4;
    b[1] = audio_;
    const uint32_t pos = audioLbaAt(now());
    const CdImage::Track* t = disc_.trackAt(pos);
    if (!t) t = &disc_.tracks().back();
    if (subq) {
        switch (format) {
        case 0x00: case 0x01: {
            b[4] = format; b[5] = uint8_t(kAdrPosition | t->control);
            b[6] = t->number; b[7] = CdImage::indexAt(*t, pos);
            putAddress(b + 8, pos, msf);
            // Adresse relative à l'index 1 de la piste : négative dans le pré-gap (LBA en
            // complément à deux) ; en MSF, la distance décroissante jusqu'à l'index 1
            // ([B] SCSI-2 § 14.1.1 et table 236 note 8).
            const int64_t rel = int64_t(pos) - int64_t(t->start);
            if (msf) {
                b[12] = 0;
                CdImage::lengthToMsf(uint32_t(rel < 0 ? -rel : rel), b + 13);
            } else {
                put32(b + 12, uint32_t(int32_t(rel)));
            }
            if (format == 0x00) {
                // MCN et ISRC de la piste courante, si la feuille les porte.
                if (!disc_.catalog().empty()) {
                    b[16] = 0x80;
                    std::memcpy(b + 17, disc_.catalog().data(), std::min<std::size_t>(13, disc_.catalog().size()));
                }
                if (!t->isrc.empty()) {
                    b[32] = 0x80;
                    std::memcpy(b + 33, t->isrc.data(), std::min<std::size_t>(12, t->isrc.size()));
                }
            }
            len = format == 0x00 ? 48 : 16;
            break;
        }
        case 0x02:
            b[4] = 0x02;
            if (!disc_.catalog().empty()) {
                b[8] = 0x80;
                std::memcpy(b + 9, disc_.catalog().data(), std::min<std::size_t>(13, disc_.catalog().size()));
            }
            len = 24;
            break;
        case 0x03: {
            const CdImage::Track* it = disc_.trackByNumber(c[6]);
            if (!it) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
            b[4] = 0x03; b[5] = uint8_t(kAdrPosition | it->control); b[6] = it->number;
            if (!it->isrc.empty()) {
                b[8] = 0x80;
                std::memcpy(b + 9, it->isrc.data(), std::min<std::size_t>(12, it->isrc.size()));
            }
            len = 24;
            break;
        }
        default:
            fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
            return;
        }
    }
    put16(b + 2, len - 4);
    reply(b, len, alloc);
    // [B] SCSI-2 § 14.2.10.1 : 13h et 14h ne sont rendus qu'une fois, puis 15h.
    if (audio_ == kAudioCompleted || audio_ == kAudioError) audio_ = kAudioNone;
}

void CdRom::cmdReadHeader(const uint8_t* c) {
    if (!ready()) return;
    // [B] SCSI-2 § 14.2.9, tables 249-250 : mode de données du bloc (01h, 2 048 octets ;
    // 02h, 2 336 octets) et son adresse. Bloc audio : ILLEGAL MODE FOR THIS TRACK (§ 14.1.7).
    const bool msf = c[1] & 0x02;
    const uint32_t lba = be32(c + 2);
    if (lba >= blocks()) { fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, lba); return; }
    const CdImage::Track* t = disc_.trackAt(lba);
    if (!t || t->mode == CdImage::Mode::Audio) { failIllegalMode(lba); return; }
    endAudio();
    uint8_t b[8] = {uint8_t(t->mode == CdImage::Mode::Mode2 ? 0x02 : 0x01)};
    putAddress(b + 4, lba, msf);
    reply(b, 8, be16(c + 7));
}

void CdRom::putQ(uint8_t* q, uint32_t lba) const {
    // [B] MMC § 5.1.8, table 38 : sous-canal Q formaté, en binaire. CRC facultatif : 0.
    std::memset(q, 0, 16);
    const CdImage::Track* t = disc_.trackAt(lba);
    if (!t) return;
    q[0] = uint8_t(t->control << 4 | 1);
    q[1] = t->number;
    q[2] = CdImage::indexAt(*t, lba);
    const int64_t rel = int64_t(lba) - int64_t(t->start);
    CdImage::lengthToMsf(uint32_t(rel < 0 ? -rel : rel), q + 3);
    CdImage::lbaToMsf(lba, q + 7);
}

void CdRom::cmdReadCd(const uint8_t* c, bool msf) {
    if (!ready()) return;
    // [B] MMC table 34 p. 36 : RelAdr imposé à zéro. Bit réservé
    // en MSF (table 45 p. 44) et en ATAPI (SFF table 93 p. 143).
    if (!msf && transport_ == Transport::Scsi && (c[1] & 1)) {
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    // [B] MMC § 5.1.8-5.1.9, tables 34-39. Type attendu (octet 1 bits 4-2) : 0 tous, 1 CD-DA,
    // 2 mode 1, 3 mode 2 sans forme, 4-5 mode 2 formes 1 et 2. Octet 9 : synchro, en-têtes,
    // données, EDC/ECC, champ d'erreur ; octet 10 : sous-canal (Q formaté seul servi).
    const uint8_t type = (c[1] >> 2) & 7;
    const uint8_t f = c[9] & 0xF8, err = (c[9] >> 1) & 3, sub = c[10] & 7;
    // [B] MMC § 5.1.8 p. 38-39 : seules les sélections de la table 39
    // sont admises. Ni ECC seul, ni synchro seule ou avec ECC, même en
    // audio. La sélection vide permet de demander uniquement le sous-canal.
    if (type > 5 || err == 3 || (sub && sub != 2) || f == 0x08 || f == 0x80 || f == 0x88) {
        fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
        return;
    }
    uint32_t lba, count;
    if (msf) {
        const uint32_t from = msfToFrames(c + 3), to = msfToFrames(c + 6);
        if (from < 150 || to < from) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
        lba = from - 150;
        count = to - from;
    } else {
        lba = be32(c + 2);
        count = uint32_t(c[6]) << 16 | uint32_t(c[7]) << 8 | c[8];
    }
    // [B] MMC § 5.1.8 p. 38 et SFF § 10.8.18.4 p. 168 : pendant
    // PLAY AUDIO, FFFFFFFFh et Q seul interrogent la position courante
    // comme READ SUB-CHANNEL, sans déplacer la tête ni couper la lecture.
    const bool currentQ = !msf && lba == kNone && sub == 2 && !f && !err
                          && audioStatusAt(now()) == kAudioPlaying;
    if (currentQ) lba = audioLbaAt(now());
    if (lba >= blocks() || count > blocks() - lba) {
        fail(kIllegalRequest, ASC_LBA_OUT_OF_RANGE, 0, true, std::max(lba, blocks()));
        return;
    }
    if (!count) return;
    // [B] MMC § 5.1.8, p. 36 (PDF 49) : un changement de mode dans l'intervalle finit en ILLEGAL
    // MODE FOR THIS TRACK au premier bloc différent, qui seul n'est pas transféré.
    const CdImage::Track* t = disc_.trackAt(lba);
    if (!t) { failIllegalMode(lba); return; }
    bool cut = false;
    for (uint64_t at = t->end; at < uint64_t(lba) + count;) {
        const CdImage::Track* u = disc_.trackAt(uint32_t(at));
        if (!u || u->mode != t->mode) { count = uint32_t(at) - lba; cut = true; break; }
        at = u->end;
    }
    const CdImage::Mode m = t->mode;
    const bool typeOk = type == 0 || (type == 1 && m == CdImage::Mode::Audio)
                        || (type == 2 && m == CdImage::Mode::Mode1)
                        || (type == 3 && m == CdImage::Mode::Mode2);
    if (!typeOk) { failIllegalMode(lba); return; }
    // Tranche du secteur de 2 352 octets ([B] MMC table 39) : tout le secteur pour l'audio dès
    // qu'un champ est demandé ; pour les données, des champs contigus — la synchro suppose
    // l'en-tête, l'EDC/ECC suppose les données. [F] Les secteurs de mode 2 sont lus sans
    // forme (données = 2 336 octets après l'en-tête), le sous-en-tête n'est pas séparé.
    uint16_t from = 0, to = 0;
    if (m == CdImage::Mode::Audio) {
        if (f) to = CdImage::kRaw;
    } else {
        const bool S = f & 0x80, H = f & 0x20, U = f & 0x10, E = f & 0x08;
        if ((E && !U) || (S && !H)) { fail(kIllegalRequest, ASC_INVALID_FIELD_CDB); return; }
        // L'image « cooked » ne porte pas l'EDC/ECC : non servi plutôt que faux.
        if (E && m == CdImage::Mode::Mode1 && !disc_.rawStored(*t)) {
            fail(kIllegalRequest, ASC_INVALID_FIELD_CDB);
            return;
        }
        if (S || H || U) {
            from = S ? 0 : H ? 12 : 16;
            to = (E || (U && m == CdImage::Mode::Mode2)) ? CdImage::kRaw : U ? 16 + kBlock : 16;
        }
    }
    const bool q = sub == 2;
    const uint8_t tail = err == 0 ? (q ? 1 : 0) : uint8_t(err + 1 + (q ? 2 : 0));
    const uint32_t block = uint32_t(to - from) + tailBytes(tail);
    if (!block) {                                          // [B] MMC § 5.1.8 : rien de demandé
        if (cut) failIllegalMode(lba + count);
        return;
    }
    if (!currentQ) endAudio();
    cut_ = cut;
    streaming_ = true;
    rawStream_ = true;
    rawFrom_ = from; rawTo_ = to;
    streamTail_ = tail;
    streamBlock_ = uint16_t(block);
    readLba_ = lba;
    dataLen_ = count * block;
    if (!currentQ) lastLba_ = lba + count - 1;
}

void CdRom::cmdMechanismStatus(const uint8_t* c) {
    // [B] MMC § 5.1.2, table 17 : changeur au repos ; mécanisme « playing » (001b, bits 7-5
    // de l'octet 1) pendant la lecture audio ; « Door open » selon le tiroir (p. 29) ; LBA courant sur
    // 3 octets ; pas de changeur, donc aucune table d'emplacements.
    advanceAudio();
    uint8_t b[8] = {};
    b[1] = uint8_t((trayOpen_ ? 0x10 : 0) | (audio_ == kAudioPlaying ? 0x20 : 0));
    const uint32_t pos = audioLbaAt(now());
    b[2] = uint8_t(pos >> 16); b[3] = uint8_t(pos >> 8); b[4] = uint8_t(pos);
    reply(b, 8, be16(c + 8));
}

void CdRom::buildStreamBlock(uint32_t lba) {
    if (!rawStream_) {
        disc_.readUser(lba, cache_.data());
        return;
    }
    const uint32_t n = uint32_t(rawTo_ - rawFrom_);
    if (n) {
        uint8_t raw[CdImage::kRaw];
        disc_.readRaw(lba, raw);
        std::memcpy(cache_.data(), raw + rawFrom_, n);
    }
    uint8_t* tail = cache_.data() + n;
    if (streamTail_ == 1) { putQ(tail, lba); return; }
    if (streamTail_ < 2) return;
    // [B] MMC table 36 : sans pointeurs C2 (page 2Ah octet 5 bit 4 à 0), zéros ; le sous-canal
    // Q suit le champ d'erreur.
    const uint32_t c2 = (streamTail_ == 2 || streamTail_ == 4) ? 294 : 296;
    std::memset(tail, 0, c2);
    if (streamTail_ >= 4) putQ(tail + c2, lba);
}

uint8_t CdRom::dataIn(uint32_t offset) {
    if (offset >= dataLen_ || dataOut_) return 0;
    if (!streaming_) return offset < resp_.size() ? resp_[offset] : 0;
    const int64_t lba = int64_t(readLba_) + offset / streamBlock_;
    if (lba != cacheLba_) {
        cacheLba_ = lba;
        // Choix de NeoST, erreur de l'hôte en pleine lecture : zéros. Un vrai lecteur finirait en MEDIUM
        // ERROR, mais le statut n'est plus modifiable une fois la phase de données ouverte.
        buildStreamBlock(uint32_t(lba));
    }
    if (cut_ && offset == dataLen_ - 1) finishCut();
    return cache_[offset % streamBlock_];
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
    if (path().empty()) return;
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(path(), ec);
    ar.check(!ec, access);
    const uint64_t size = disc_.totalBytes();
    auto savedTime = int64_t(time.time_since_epoch().count());
    auto savedSize = size;
    ar(savedTime); ar(savedSize);
    ar.check(savedTime == time.time_since_epoch().count() && savedSize == size, changed);
}

void CdRom::serialize(StateArchive& ar) {
    ar(opcode_); ar(status_); ar(key_); ar(asc_); ar(ascq_); ar(infoValid_); ar(info_);
    ar(ua_); ar(prevent_); ar(trayOpen_); ar(lastLba_);
    ar(dataLen_); ar(dataOut_); ar(streaming_); ar(readLba_);
    ar(streamBlock_); ar(rawFrom_); ar(rawTo_);
    // Bits 7 et 6 de l'octet de streamTail_ (0 à 5) : cut_ et singleSpeed_ (v101). Ils étaient
    // nuls dans les états 91 à 100, qui se relisent donc sans connaître leur version.
    uint8_t tail = uint8_t(streamTail_ | (cut_ ? 0x80 : 0) | (singleSpeed_ ? 0x40 : 0));
    ar(tail);
    if (ar.loading()) { streamTail_ = tail & 0x3F; cut_ = tail & 0x80; singleSpeed_ = tail & 0x40; }
    ar(rawStream_);
    ar.vec(resp_);
    // Lecture audio (v79).
    ar(audio_); ar(playLba_); ar(playEnd_); ar(playEndError_); ar(anchor_);
    ar(sotc_);
    ar.arr(*reinterpret_cast<uint8_t(*)[4]>(portSel_.data()));
    ar.arr(*reinterpret_cast<uint8_t(*)[4]>(portVol_.data()));
    // Une lecture en cours ne déborde pas de l'image (l'identité du support a été vérifiée
    // par l'en-tête) ; une réponse ou des paramètres reçus tiennent dans resp_.
    const bool rawOk = !rawStream_ || (rawFrom_ <= rawTo_ && rawTo_ <= CdImage::kRaw && streamTail_ <= 5
                                       && streamBlock_ == rawTo_ - rawFrom_ + tailBytes(streamTail_));
    const bool audioOk = (audio_ >= kAudioPlaying && audio_ <= kAudioNone)
                         && (audio_ != kAudioPlaying && audio_ != kAudioPaused
                             ? true
                             : (disc_.isOpen() && playLba_ < playEnd_ && playEnd_ <= blocks()));
    ar.check((ua_ == 0 || ua_ == ASC_MEDIUM_CHANGED || ua_ == ASC_POWER_ON_RESET)
                 && (status_ == kGood || status_ == kCheckCondition) && key_ <= 0x0F
                 && !(streaming_ && dataOut_) && streamBlock_ > 0 && rawOk && audioOk
                 && (rawStream_ || streamBlock_ == kBlock) && (!cut_ || streaming_)
                 && (streaming_ ? (disc_.isOpen() && resp_.empty() && dataLen_ % streamBlock_ == 0
                                   && readLba_ <= blocks() && dataLen_ / streamBlock_ <= blocks() - readLba_)
                                : dataLen_ == resp_.size() && resp_.size() <= 0x10000u),
             "CD-ROM: invalid drive state");
    if (ar.loading()) cacheLba_ = audioCacheLba_ = -1;
}
