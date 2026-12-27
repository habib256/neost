// =============================================================================
//  CdImage.cpp — cf. CdImage.hpp.
//
//  Feuille CDRWIN (`.cue`) : pas de norme, mais la documentation de l'auteur du format.
//  [B] Golden Hawk Technology, « CDRWIN User's Guide », version 3.8, 1er novembre 2000 (sha256
//  37155b02…, extern/datasheets), annexe A « Cuesheet Commands », p. PDF 231-247 (B-1 à B-17) :
//  CATALOG (B-3), FILE (B-5), FLAGS (B-6), INDEX (B-8), ISRC (B-9), POSTGAP (B-11), PREGAP
//  (B-12), REM (B-13), TRACK (B-16). « REM SESSION nn » n'y est pas : REM n'y est qu'un
//  commentaire. C'est une extension d'IsoBuster, reprise par ImgBurn (forum.imgburn.com,
//  sujet 3433) : une convention de fichier, pas un fait du disque. Les règles d'adressage qui en
//  découlent sont celles du disque : [B] SCSI-2 X3T9.2/375D rév. 10L § 14.1.1 (pistes,
//  index 0 du pré-gap, LBA 0 = 00:02:00), [B] MMC X3T10/1048D rév. 10A § 5.1.13.4 (sessions).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/CdImage.hpp"
#include "util/Utf8Io.hpp"

#include "util/Log.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string upper(std::string s) {
    for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
// Découpe une ligne en mots ; un mot entre guillemets garde ses espaces.
std::vector<std::string> words(const std::string& line) {
    std::vector<std::string> w;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= line.size()) break;
        std::string cur;
        if (line[i] == '"') {
            ++i;
            while (i < line.size() && line[i] != '"') cur += line[i++];
            if (i < line.size()) ++i;
        } else {
            while (i < line.size() && !std::isspace(static_cast<unsigned char>(line[i]))) cur += line[i++];
        }
        w.push_back(cur);
    }
    return w;
}
// Entier décimal de un à trois chiffres, sans signe ni suite. atoi et sscanf(%u) lisaient
// « 1x » comme 1, « -0 » comme 0 et 4294967297 comme 1 : une feuille abîmée montait un
// disque faux au lieu d'être refusée.
bool parseNum(const std::string& s, unsigned& out) {
    if (s.empty() || s.size() > 3) return false;
    unsigned v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10 + unsigned(c - '0');
    }
    out = v;
    return true;
}
// « mm:ss:ff » en secteurs (75 par seconde). Faux si mal formé.
bool parseMsf(const std::string& s, uint32_t& out) {
    const std::size_t a = s.find(':'), b = a == std::string::npos ? a : s.find(':', a + 1);
    unsigned m = 0, sec = 0, f = 0;
    if (b == std::string::npos || !parseNum(s.substr(0, a), m) || !parseNum(s.substr(a + 1, b - a - 1), sec)
        || !parseNum(s.substr(b + 1), f) || sec >= 60 || f >= 75 || m > 99)
        return false;
    out = (m * 60 + sec) * 75 + f;
    return true;
}
uint8_t bcd(unsigned v) { return uint8_t((v / 10) << 4 | (v % 10)); }
uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }

// Intervalle entre deux sessions, en blocs de 1/75 s :
// - sortie de la session précédente : [B] ECMA-394 (CD-R, 1re éd., déc. 2010, sha256 a17af091…)
//   § 5.7.1 : 1 min 30 s après la première (6 750), 30 s après les suivantes (2 250) ;
// - pré-gap de la première piste : [B] même norme § 5.6.5.1, 2 s (150) ;
// - entrée de la session suivante : [F] 1 min (4 500). ECMA-394 § 11.3 renvoie à la « Multisession
//   Compact Disc Specification », non publique. Tranché par : ce document, ou une image
//   multisession dont le système de fichiers de la 2e session référence ses propres LBA.
constexpr uint32_t kFirstSessionGap = 6750 + 4500 + 150;
constexpr uint32_t kNextSessionGap = 2250 + 4500 + 150;
// Fin de l'adressage MSF : 99:59:74, moins les 150 blocs du LBA 0.
constexpr uint32_t kMaxLba = (99 * 60 + 59) * 75 + 74 - 150;
}  // namespace

CdImage::~CdImage() { close(); }

void CdImage::close() {
    for (File& f : files_)
        if (f.fp) std::fclose(f.fp);
    files_.clear();
    tracks_.clear();
    sessions_.clear();
    path_.clear();
    catalog_.clear();
    totalBytes_ = 0;
}

bool CdImage::fail(const std::string& why) {
    close();
    error_ = why;
    return false;
}

bool CdImage::open(const std::string& path) {
    close();
    error_.clear();
    const std::string ext = lower(std::filesystem::path(path).extension().string());
    const bool ok = ext == ".cue" ? openCue(path) : openIso(path);
    if (ok) path_ = path;
    return ok;
}

bool CdImage::openIso(const std::string& path) {
    std::error_code ec;
    const std::uintmax_t size = std::filesystem::file_size(path, ec);
    // Une lecture entière tient dans un compte d'octets de 32 bits : moins de 4 Gio, bien
    // plus que les 870 Mo d'un CD de 99 minutes.
    if (ec || size == 0 || size % kUser || size > 0xFFFFF800u)
        return fail("invalid ISO image (empty, not a multiple of 2048 bytes, or 4 GB and over)");
    if (size / kUser > kMaxLba) return fail("ISO image longer than 99 minutes");
    File f;
    f.fp = neost::u8::fopen(path.c_str(), "rb");
    if (!f.fp) return fail("cannot open " + path);
    f.path = path;
    f.size = size;
    files_.push_back(f);
    Track t;
    t.fileSectors = uint32_t(size / kUser);
    t.end = t.fileSectors;
    t.file = 0;
    tracks_.push_back(t);
    Session s;
    s.leadOut = t.end;
    sessions_.push_back(s);
    totalBytes_ = size;
    return true;
}

bool CdImage::openCue(const std::string& path) {
    std::ifstream in(neost::u8::path(path));
    if (!in) return fail("cannot open " + path);
    const std::filesystem::path dir = std::filesystem::path(path).parent_path();

    struct PFile { std::string path; bool motorola = false, wave = false; };
    struct PTrack {
        int number = 0, file = -1, session = 1;
        Mode mode = Mode::Mode1;
        uint16_t size = kUser;
        uint8_t flags = 0;
        std::string isrc;
        uint32_t pregap = 0, postgap = 0;
        std::vector<std::pair<int, uint32_t>> idx;    // (numéro d'index, position dans le fichier)
    };
    std::vector<PFile> pfiles;
    std::vector<PTrack> ptracks;
    int session = 1;
    std::string line;
    unsigned lineNo = 0;
    auto bad = [&](const std::string& why) {
        return fail("cue sheet line " + std::to_string(lineNo) + ": " + why);
    };
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (lineNo == 1 && line.size() >= 3 && uint8_t(line[0]) == 0xEF && uint8_t(line[1]) == 0xBB
            && uint8_t(line[2]) == 0xBF)
            line.erase(0, 3);                                      // marque d'ordre UTF-8
        const std::vector<std::string> w = words(line);
        if (w.empty()) continue;
        const std::string key = upper(w[0]);
        if (key == "REM") {
            if (w.size() >= 3 && upper(w[1]) == "SESSION") {
                unsigned s = 0;
                if (!parseNum(w[2], s) || int(s) < session || s > 99) return bad("sessions must ascend from 1");
                session = int(s);
            }
        } else if (key == "FILE") {
            if (w.size() < 3) return bad("FILE needs a name and a type");
            PFile f;
            std::filesystem::path p(w[1]);
            f.path = (p.is_absolute() ? p : dir / p).string();
            const std::string type = upper(w[2]);
            if (type == "MOTOROLA") f.motorola = true;
            else if (type == "WAVE") f.wave = true;
            else if (type != "BINARY") return bad("file type " + w[2] + " is not supported (BINARY, MOTOROLA, WAVE)");
            pfiles.push_back(f);
        } else if (key == "TRACK") {
            if (pfiles.empty()) return bad("TRACK before FILE");
            if (w.size() < 3) return bad("TRACK needs a number and a type");
            PTrack t;
            unsigned number = 0;
            if (!parseNum(w[1], number)) return bad("track number out of 1-99");
            t.number = int(number);
            t.file = int(pfiles.size() - 1);
            t.session = session;
            const std::string type = upper(w[2]);
            if (type == "AUDIO") { t.mode = Mode::Audio; t.size = kRaw; }
            else if (type == "MODE1/2048") { t.mode = Mode::Mode1; t.size = kUser; }
            else if (type == "MODE1/2352") { t.mode = Mode::Mode1; t.size = kRaw; }
            else if (type == "MODE2/2336") { t.mode = Mode::Mode2; t.size = 2336; }
            else if (type == "MODE2/2352") { t.mode = Mode::Mode2; t.size = kRaw; }
            else return bad("track type " + w[2] + " is not supported");
            if (pfiles.back().wave && t.mode != Mode::Audio) return bad("a WAVE file holds audio tracks only");
            if (t.number < 1 || t.number > 99) return bad("track number out of 1-99");
            if (!ptracks.empty() && t.number != ptracks.back().number + 1)
                return bad("track numbers must be consecutive");
            ptracks.push_back(t);
        } else if (key == "INDEX") {
            if (ptracks.empty() || w.size() < 3) return bad("INDEX outside a track");
            unsigned un = 0;
            uint32_t pos;
            if (!parseNum(w[1], un) || un > 99 || !parseMsf(w[2], pos)) return bad("bad INDEX");
            const int n = int(un);
            PTrack& t = ptracks.back();
            // FILE entre TRACK et son premier INDEX : la piste est dans le nouveau fichier.
            if (t.idx.empty() && t.file != int(pfiles.size()) - 1) {
                t.file = int(pfiles.size()) - 1;
                if (pfiles.back().wave && t.mode != Mode::Audio) return bad("a WAVE file holds audio tracks only");
            }
            if (!t.idx.empty() && (n != t.idx.back().first + 1 || pos < t.idx.back().second))
                return bad("indexes must ascend");
            if (t.idx.empty() && n > 1) return bad("a track starts with INDEX 00 or 01");
            if (t.file != int(pfiles.size()) - 1 && !t.idx.empty()) return bad("track split across files");
            t.idx.emplace_back(n, pos);
        } else if (key == "PREGAP" || key == "POSTGAP") {
            uint32_t len;
            if (ptracks.empty() || w.size() < 2 || !parseMsf(w[1], len)) return bad("bad " + key);
            (key == "PREGAP" ? ptracks.back().pregap : ptracks.back().postgap) = len;
        } else if (key == "FLAGS") {
            if (ptracks.empty()) return bad("FLAGS outside a track");
            for (std::size_t i = 1; i < w.size(); ++i) {
                const std::string f = upper(w[i]);
                // [B] SCSI-2 § 14.2.10.1, table 256.
                if (f == "PRE") ptracks.back().flags |= 0x01;
                else if (f == "DCP") ptracks.back().flags |= 0x02;
                else if (f == "4CH") ptracks.back().flags |= 0x08;
            }
        } else if (key == "CATALOG") {
            if (w.size() >= 2 && w[1].size() == 13) catalog_ = w[1];
        } else if (key == "ISRC") {
            if (!ptracks.empty() && w.size() >= 2 && w[1].size() == 12) ptracks.back().isrc = w[1];
        }
        // TITLE, PERFORMER, SONGWRITER, CDTEXTFILE : sans effet sur le lecteur.
    }
    if (ptracks.empty()) return bad("no track");
    for (const PTrack& t : ptracks) {
        bool one = false;
        for (const auto& i : t.idx) one |= i.first == 1;
        if (!one) { lineNo = 0; return bad("track " + std::to_string(t.number) + " has no INDEX 01"); }
    }

    // Fichiers : ouverture, taille utile (le bloc « data » d'un WAVE).
    for (const PFile& pf : pfiles) {
        File f;
        f.path = pf.path;
        f.fp = neost::u8::fopen(pf.path.c_str(), "rb");
        if (!f.fp) return fail("cannot open " + pf.path);
        files_.push_back(f);
        File& g = files_.back();
        std::error_code ec;
        g.size = std::filesystem::file_size(pf.path, ec);
        if (ec) return fail("cannot read the size of " + pf.path);
        totalBytes_ += g.size;
        if (pf.wave) {
            // RIFF/WAVE : PCM 16 bits, deux voies, 44 100 Hz, seul format d'un CD-DA.
            uint8_t h[12];
            if (std::fread(h, 1, 12, g.fp) != 12 || std::memcmp(h, "RIFF", 4) || std::memcmp(h + 8, "WAVE", 4))
                return fail(pf.path + " is not a RIFF/WAVE file");
            uint64_t at = 12;
            bool fmtOk = false, found = false;
            while (!found) {
                uint8_t c[8];
                if (std::fseek(g.fp, long(at), SEEK_SET) || std::fread(c, 1, 8, g.fp) != 8) break;
                const uint32_t len = le32(c + 4);
                if (!std::memcmp(c, "fmt ", 4)) {
                    uint8_t fm[16];
                    if (len < 16 || std::fread(fm, 1, 16, g.fp) != 16) break;
                    fmtOk = le16(fm) == 1 && le16(fm + 2) == 2 && le32(fm + 4) == 44100 && le16(fm + 14) == 16;
                } else if (!std::memcmp(c, "data", 4)) {
                    g.dataOffset = at + 8;
                    g.size = std::min<uint64_t>(len, g.size - g.dataOffset);
                    found = true;
                }
                at += 8 + len + (len & 1);
            }
            if (!found || !fmtOk) return fail(pf.path + ": WAVE must be PCM, 16-bit, stereo, 44100 Hz");
        }
    }

    // Disposition : positions dans chaque fichier, puis LBA du disque.
    struct Placed { uint32_t fstart = 0, flen = 0; uint64_t offset = 0; };
    std::vector<Placed> placed(ptracks.size());
    for (std::size_t i = 0; i < ptracks.size(); ++i) {
        const PTrack& t = ptracks[i];
        Placed& p = placed[i];
        p.fstart = t.idx.front().second;
        const bool firstInFile = i == 0 || ptracks[i - 1].file != t.file;
        if (firstInFile) {
            p.offset = files_[std::size_t(t.file)].dataOffset + uint64_t(p.fstart) * t.size;
        } else {
            const PTrack& pt = ptracks[i - 1];
            const Placed& pp = placed[i - 1];
            if (p.fstart < pp.fstart) return fail("cue sheet: tracks overlap in " + pfiles[std::size_t(t.file)].path);
            p.offset = pp.offset + uint64_t(placed[i - 1].flen) * pt.size;
        }
        const bool lastInFile = i + 1 == ptracks.size() || ptracks[i + 1].file != t.file;
        if (lastInFile) {
            const File& f = files_[std::size_t(t.file)];
            const uint64_t end = f.dataOffset + f.size;
            // Compté sur 64 bits avant d'être borné : tronqué à 32 bits, un fichier de plus
            // de 2^32 secteurs donnait un disque de quelques blocs, et la somme des pistes
            // pouvait repasser sous kMaxLba.
            // [B] CDRWIN User's Guide, p. PDF 236 (B-6) : le dernier secteur d'une piste AUDIO
            // incomplète est complété de zéros. Une piste de données garde ses secteurs entiers.
            const uint64_t bytes = end > p.offset ? end - p.offset : 0;
            const uint64_t sectors = (bytes + (t.mode == Mode::Audio ? kRaw - 1 : 0)) / t.size;
            if (sectors > kMaxLba) return fail("cue sheet: disc longer than 99 minutes");
            p.flen = uint32_t(sectors);
        } else {
            p.flen = ptracks[i + 1].idx.front().second - p.fstart;
        }
        // Le premier bloc de l'index 1 doit être dans la piste : ses blocs du fichier, puis son
        // post-gap. Un POSTGAP non nul levait tout le contrôle ; l'index 1 pouvait alors
        // tomber après la fin de la piste (début rendu par READ TOC au-delà de sa fin).
        uint32_t one = 0;
        for (const auto& x : t.idx) if (x.first == 1) one = x.second;
        if (one - p.fstart >= uint64_t(p.flen) + t.postgap)
            return fail("cue sheet: track " + std::to_string(t.number) + " lies past the end of its file");
    }

    uint32_t cursor = 0;
    for (std::size_t i = 0; i < ptracks.size(); ++i) {
        const PTrack& pt = ptracks[i];
        const Placed& p = placed[i];
        if (i && pt.session != ptracks[i - 1].session) {
            sessions_.back().leadOut = cursor;
            cursor += sessions_.size() == 1 ? kFirstSessionGap : kNextSessionGap;
        }
        if (sessions_.empty() || pt.session != ptracks[i - 1].session) {
            Session s;
            s.number = uint8_t(sessions_.empty() ? 1 : sessions_.back().number + 1);
            s.firstTrack = s.lastTrack = uint8_t(i);
            sessions_.push_back(s);
        }
        sessions_.back().lastTrack = uint8_t(i);
        Track t;
        t.number = uint8_t(pt.number);
        t.session = sessions_.back().number;
        t.mode = pt.mode;
        t.control = uint8_t((pt.mode == Mode::Audio ? 0x00 : 0x04) | pt.flags);
        t.region = cursor;
        cursor += pt.pregap;
        t.fileLba = cursor;
        t.fileSectors = p.flen;
        t.file = pt.file;
        t.fileOffset = p.offset;
        t.sectorSize = pt.size;
        t.bigEndianAudio = pfiles[std::size_t(pt.file)].motorola;
        t.isrc = pt.isrc;
        for (const auto& x : pt.idx) {
            const uint32_t lba = t.fileLba + (x.second - p.fstart);
            if (x.first == 1) t.start = lba;
            else if (x.first >= 2) t.indexes.push_back(lba);
        }
        cursor += p.flen + pt.postgap;
        t.end = cursor;
        if (cursor > kMaxLba) return fail("cue sheet: disc longer than 99 minutes");
        tracks_.push_back(t);
    }
    // Sessions renumérotées depuis 1 dans l'ordre (« REM SESSION » peut sauter un numéro).
    sessions_.back().leadOut = cursor;
    return true;
}

bool CdImage::hasAudio() const {
    for (const Track& t : tracks_)
        if (t.mode == Mode::Audio) return true;
    return false;
}

const CdImage::Track* CdImage::trackAt(uint32_t lba) const {
    for (const Track& t : tracks_)
        if (lba >= t.region && lba < t.end) return &t;
    return nullptr;
}

const CdImage::Track* CdImage::trackByNumber(unsigned number) const {
    for (const Track& t : tracks_)
        if (t.number == number) return &t;
    return nullptr;
}

uint8_t CdImage::indexAt(const Track& t, uint32_t lba) {
    if (lba < t.start) return 0;
    uint8_t n = 1;
    for (uint32_t x : t.indexes)
        if (lba >= x) ++n;
    return n;
}

void CdImage::lbaToMsf(uint32_t lba, uint8_t* msf) { lengthToMsf(lba + 150, msf); }

void CdImage::lengthToMsf(uint32_t v, uint8_t* msf) {
    // [B] MMC table 173 p. 132 : M = v / (60 × 75), S et F suivent.
    msf[0] = uint8_t(std::min<uint32_t>(255, v / (60 * 75)));
    msf[1] = uint8_t(v / 75 % 60);
    msf[2] = uint8_t(v % 75);
}

bool CdImage::readFile(int file, uint64_t offset, uint8_t* out, uint32_t n) {
    if (file < 0 || std::size_t(file) >= files_.size()) { std::memset(out, 0, n); return false; }
    FILE* fp = files_[std::size_t(file)].fp;
    const bool ok = fseeko(fp, off_t(offset), SEEK_SET) == 0 && std::fread(out, 1, n, fp) == n;
    if (!ok) { std::memset(out, 0, n); clearerr(fp); }
    return ok;
}

bool CdImage::readUser(uint32_t lba, uint8_t* out) {
    const Track* t = trackAt(lba);
    if (!t || t->mode == Mode::Audio) { std::memset(out, 0, kUser); return false; }
    if (lba < t->fileLba || lba - t->fileLba >= t->fileSectors) { std::memset(out, 0, kUser); return true; }
    // Données utilisateur dans le secteur stocké : [B] SCSI-2 § 14.1.2.2 (12 octets de
    // synchro, 4 d'en-tête) ; mode 2 forme 1 : 8 octets de sous-en-tête en plus.
    uint32_t skip = 0;
    if (t->sectorSize == kRaw) skip = t->mode == Mode::Mode2 ? 24 : 16;
    else if (t->sectorSize == 2336) skip = 8;
    return readFile(t->file, t->fileOffset + uint64_t(lba - t->fileLba) * t->sectorSize + skip, out, kUser);
}

bool CdImage::readRaw(uint32_t lba, uint8_t* out) {
    std::memset(out, 0, kRaw);
    const Track* t = trackAt(lba);
    if (!t) return true;
    const bool stored = lba >= t->fileLba && lba - t->fileLba < t->fileSectors;
    const uint64_t at = t->fileOffset + uint64_t(lba - t->fileLba) * t->sectorSize;
    if (t->mode == Mode::Audio) {
        if (!stored) return true;                                 // pré-gap ajouté : silence
        // Dernier secteur incomplet : la suite reste à zéro (cf. openCue).
        const File& f = files_[std::size_t(t->file)];
        const uint64_t left = f.dataOffset + f.size - std::min(at, f.dataOffset + f.size);
        const bool ok = readFile(t->file, at, out, uint32_t(std::min<uint64_t>(left, kRaw)));
        if (t->bigEndianAudio)
            for (uint32_t i = 0; i + 1 < kRaw; i += 2) std::swap(out[i], out[i + 1]);
        return ok;
    }
    if (stored && t->sectorSize == kRaw) return readFile(t->file, at, out, kRaw);
    // Secteur reconstruit : [B] SCSI-2 § 14.1.2.2 — synchro (00h, dix FFh, 00h), en-tête
    // (M, S, F en BCD, mode). EDC/ECC non calculés : laissés à zéro.
    out[0] = 0x00;
    std::memset(out + 1, 0xFF, 10);
    out[11] = 0x00;
    uint8_t msf[3];
    lbaToMsf(lba, msf);
    out[12] = bcd(msf[0]); out[13] = bcd(msf[1]); out[14] = bcd(msf[2]);
    out[15] = t->mode == Mode::Mode2 ? 2 : 1;
    if (!stored) return true;
    if (t->sectorSize == 2336) return readFile(t->file, at, out + 16, 2336);
    return readFile(t->file, at, out + 16, kUser);
}
