// =============================================================================
//  Acsi.cpp — Contrôleur de disque dur ACSI (port de Hatari hdc.c).
//
//  Port fidèle de la logique « disque » de hdc.c : réception des paquets de
//  commande ACSI/SCSI, dispatch des commandes, accès à l'image hôte, tampon de
//  réponse. Le transfert DMA RAM↔image est orchestré par Fdc (qui possède
//  l'adresse/le mode DMA et le plan mémoire).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/Acsi.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "util/ImageKey.hpp"
#include "util/Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <cstdint>

#include "io/UltraSatan.hpp"

namespace {
// Opcodes (noms de hdc.h). [B] $00, $08, $0A, $0B, $1A : « ACSI » (Atari, notes préliminaires, 27 sept.
// 1985), p. PDF 13 (p. 9) ; HW Spec du ST, 7 janv. 1986, p. PDF 22, ajoute $15 ; « ACSI/DMA
// Integration Guide » (Atari, 28 juin 1991), p. 32, ajoute $03, $04 et $12.
constexpr uint8_t HD_TEST_UNIT_RDY = 0x00, HD_REQ_SENSE = 0x03, HD_FORMAT_DRIVE = 0x04,
    HD_READ_SECTOR = 0x08, HD_WRITE_SECTOR = 0x0A, HD_SEEK = 0x0B, HD_INQUIRY = 0x12,
    HD_MODESELECT = 0x15, HD_MODESENSE = 0x1A, HD_SHIP = 0x1B, HD_READ_CAPACITY1 = 0x25,
    HD_READ_SECTOR1 = 0x28, HD_WRITE_SECTOR1 = 0x2A, HD_VERIFY = 0x2F, HD_REPORT_LUNS = 0xa0;
// Statuts. [B] Integration Guide, p. 34 : bit 1 = Check Condition.
constexpr int HD_STATUS_OK = 0x00, HD_STATUS_ERROR = 0x02;
// Codes REQUEST SENSE. [B] $03, $20, $21, $24, $25 : Integration Guide, p. 38. ⚠ $01 y est « No Index » ;
// un secteur introuvable y est $14.
constexpr uint8_t HD_REQSENS_OK = 0x00, HD_REQSENS_NOSECTOR = 0x01, HD_REQSENS_WRITEERR = 0x03,
    HD_REQSENS_OPCODE = 0x20, HD_REQSENS_INVADDR = 0x21, HD_REQSENS_INVARG = 0x24,
    HD_REQSENS_INVLUN = 0x25;
// [B] SCSI-2, brouillon X3T9.2/375D rév. 10L (7 sept. 1993), § 8.2.14, table 71 : ASC 1Dh
//     « MISCOMPARE DURING VERIFY OPERATION », clé de sense Eh (MISCOMPARE).
constexpr uint8_t HD_REQSENS_MISCOMPARE = 0x1D;
// [B] Seagate SCSI Commands Reference Manual 100293068 rév. K, p. 62 :
// WRITE PROTECTED (27h/00h) se rapporte avec la clé DATA PROTECT (7).
constexpr uint8_t HD_REQSENS_PROTECTED = 0x27;
// Hors Hatari : slot UltraSatan SANS carte — ASC $3A « medium not present »
// (firmware ReturnStatusAccordingToIsInit), rendu avec la clé NOT READY (2).
constexpr uint8_t HD_REQSENS_NOMEDIA = 0x3A;

const uint8_t inquiry_bytes[] = {
    0, 0, 1, 0, 31, 0, 0, 0,
    'N','e','o','S','T',' ',' ',' ',          // Vendor ID
    'E','m','u','l','a','t','e','d',          // Product ID 1
    'H','a','r','d','d','i','s','k',          // Product ID 2
    '0','1','8','0',                          // Revision
};

inline uint32_t rdInt24(const uint8_t* a, int i) {
    return (uint32_t(a[i]) << 16) | (uint32_t(a[i + 1]) << 8) | a[i + 2];
}
inline uint32_t rdInt32(const uint8_t* a, int i) {
    return (uint32_t(a[i]) << 24) | (uint32_t(a[i + 1]) << 16) | (uint32_t(a[i + 2]) << 8) | a[i + 3];
}
} // namespace

Acsi::~Acsi() {
    for (int i = 0; i < MAX_DEVS; ++i) {
        flushOverlay(devs_[i]);
        closeTarget(i);
    }
}

// -----------------------------------------------------------------------------
//  Montage / cycle de vie
// -----------------------------------------------------------------------------
bool Acsi::mount(int target, const std::string& path) {
    if (target < 0 || target >= MAX_DEVS) return false;
    // path peut référencer mountedPath(target). Le montage classique retire le
    // support précédent même si le candidat est invalide, après sauvegarde.
    std::string candidate(path);
    return unmountTarget(target) && replaceImage(target, std::move(candidate));
}

bool Acsi::replaceImage(int target, std::string path) {
    if (target < 0 || target >= MAX_DEVS) return false;
    // std::filesystem et non stat() : <sys/stat.h> manque hors POSIX, et la
    // surcharge à error_code ne LANCE pas sur un chemin illisible.
    std::error_code ec;
    const std::uintmax_t sz = std::filesystem::file_size(path, ec);
    // hdSize compte les blocs en uint32 : 2^32 blocs deviendraient zéro,
    // puis READ CAPACITY annoncerait une capacité sans rapport avec les accès.
    // Refuser avant fopen/conversion plutôt que monter une image tronquée.
    if (ec || sz == 0 || (sz & 511) || sz / 512 > UINT32_MAX) {
        neost::log::err("[acsi] invalid image (zero size, not a multiple of 512, or exceeds 32-bit block count): %s\n",
                        path.c_str());
        return false;
    }
    bool ro = false;
    FILE* fp = neost::u8::fopen(path.c_str(), "rb+");
    if (!fp) { fp = neost::u8::fopen(path.c_str(), "rb"); ro = true; }
    if (!fp) {
        neost::log::err("[acsi] cannot open: %s\n", path.c_str());
        return false;
    }
    if (!unmountTarget(target)) {
        fclose(fp);
        return false;
    }
    Dev& d = devs_[target];
    d.fp = fp;
    d.readOnly = ro;
    d.blockSize = 512;
    d.hdSize = uint32_t(sz / 512);
    d.scsiVersion = 1;
    d.lastError = HD_REQSENS_OK;
    d.enabled = true;
    d.path = std::move(path);
    neost::log::err("[disk] target %d <-> %s (%u sectors, %.1f MB%s)\n",
                    target, d.path.c_str(), d.hdSize, d.hdSize / 2048.0, ro ? ", read-only" : "");
    return true;
}

namespace {
constexpr std::size_t kSector = 512, kBaseStride = 4 + kSector;   // cf. Acsi::DiskBase
uint32_t baseLba(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
uint64_t baseId(const std::vector<uint8_t>& blob) {
    return neost::hashImageBytes(neost::kImageHashSeed, blob.data(), blob.size());
}
}  // namespace

const uint8_t* Acsi::findSector(const DiskBase& base, uint32_t lba) {
    std::size_t lo = 0, hi = base.blob.size() / kBaseStride;
    while (lo < hi) {
        const std::size_t mid = (lo + hi) / 2;
        const uint8_t* p = base.blob.data() + mid * kBaseStride;
        const uint32_t at = baseLba(p);
        if (at == lba) return p + 4;
        if (at < lba) lo = mid + 1; else hi = mid;
    }
    return nullptr;
}

bool Acsi::setOverlayOrigin(int target, const std::string& origin) {
    if (!overlayMode_ || target < 0 || target >= MAX_DEVS) return false;
    Dev& d = devs_[target];
    if (!d.fp || !d.overlay.empty() || d.blockSize != kSector) return false;
    DiskBase base;
    std::vector<uint8_t> original;
    if (origin != d.path) {
        std::error_code ec;
        if (std::filesystem::file_size(origin, ec) != uint64_t(d.hdSize) * kSector || ec) return false;
        FILE* f = neost::u8::fopen(origin.c_str(), "rb");
        if (!f) return false;
        constexpr uint32_t kChunk = 2048;                        // secteurs : 1 Mo
        std::vector<uint8_t> a(std::size_t(kChunk) * kSector), b(a.size());
        bool ok = fseeko(d.fp, 0, SEEK_SET) == 0;
        for (uint64_t lba = 0; ok && lba < d.hdSize; lba += kChunk) {
            const std::size_t n = std::size_t(std::min<uint64_t>(kChunk, d.hdSize - lba));
            ok = fread(a.data(), kSector, n, d.fp) == n && fread(b.data(), kSector, n, f) == n;
            if (!ok || std::memcmp(a.data(), b.data(), n * kSector) == 0) continue;
            for (std::size_t i = 0; i < n; ++i) {
                const uint8_t *pa = a.data() + i * kSector, *pb = b.data() + i * kSector;
                if (std::memcmp(pa, pb, kSector) == 0) continue;
                const uint32_t at = uint32_t(lba + i);
                for (int k = 0; k < 4; ++k) base.blob.push_back(uint8_t(at >> (8 * k)));
                base.blob.insert(base.blob.end(), pa, pa + kSector);
                original.insert(original.end(), pb, pb + kSector);
            }
        }
        fclose(f);
        if (!ok) { clearerr(d.fp); return false; }
    }
    base.id = baseId(base.blob);
    d.base = d.mountBase = std::make_shared<const DiskBase>(std::move(base));
    d.origin = std::move(original);
    d.fix.clear();
    d.standalone = false;
    return true;
}

bool Acsi::setOverlayStandalone(int target) {
    if (!overlayMode_ || target < 0 || target >= MAX_DEVS) return false;
    Dev& d = devs_[target];
    if (!d.fp || !d.overlay.empty() || fseeko(d.fp, 0, SEEK_SET) != 0) return false;
    DiskBase base;
    std::vector<uint8_t> a(1u << 20);
    base.id = ~neost::kImageHashSeed;              // graine à part : jamais l'empreinte d'un bloc
    for (std::size_t n; (n = fread(a.data(), 1, a.size(), d.fp)) > 0;)
        base.id = neost::hashImageBytes(base.id, a.data(), n);
    clearerr(d.fp);
    d.base = d.mountBase = std::make_shared<const DiskBase>(std::move(base));
    d.origin.clear();
    d.fix.clear();
    d.standalone = true;
    return true;
}

// Le disque de base devient `base` (un état d'une autre session, d'un autre joueur) : `fix`
// porte ce en quoi il diffère du fichier monté, qui reste tel quel jusqu'au démontage.
void Acsi::rebase(Dev& d, BasePtr base) {
    d.fix.clear();
    const DiskBase& mount = *d.mountBase;
    for (std::size_t i = 0; i < mount.blob.size() / kBaseStride; ++i) {
        const uint32_t lba = baseLba(mount.blob.data() + i * kBaseStride);
        if (findSector(*base, lba)) continue;      // sinon : le secteur de l'original
        const uint8_t* p = d.origin.data() + i * kSector;
        d.fix[lba].assign(p, p + kSector);
    }
    for (std::size_t i = 0; i < base->blob.size() / kBaseStride; ++i) {
        const uint8_t* p = base->blob.data() + i * kBaseStride;
        const uint8_t* now = findSector(mount, baseLba(p));
        if (now && std::memcmp(now, p + 4, kSector) == 0) continue;
        d.fix[baseLba(p)].assign(p + 4, p + kBaseStride);
    }
    d.base = std::move(base);
}

// Base reprise d'un état (fix) et calque rejoignent le fichier hôte : seulement au démontage
// (cf. Acsi.hpp). Seuls les secteurs qui changent sont écrits.
bool Acsi::flushOverlay(Dev& d) {
    if (!overlayWriteBack_ || !d.overlayWriteBack || (d.overlay.empty() && d.fix.empty())) return true;
    bool ok = d.fp != nullptr;
    if (ok) clearerr(d.fp); // permet de réessayer après une erreur du système hôte
    std::vector<uint8_t> now(d.blockSize);
    const auto put = [&](uint32_t lba, const std::vector<uint8_t>& data) {
        if (!ok) return;
        const off_t at = (off_t)lba * d.blockSize;
        ok = fseeko(d.fp, at, SEEK_SET) == 0;
        if (ok && fread(now.data(), 1, now.size(), d.fp) == now.size() && now == data) return;
        ok = ok && !d.readOnly;
        if (ok) clearerr(d.fp);
        ok = ok && fseeko(d.fp, at, SEEK_SET) == 0 && fwrite(data.data(), 1, data.size(), d.fp) == data.size();
    };
    for (const auto& [lba, data] : d.overlay) put(lba, data);
    for (const auto& [lba, data] : d.fix)
        if (!d.overlay.count(lba)) put(lba, data);
    if (ok) ok = fflush(d.fp) == 0;
    if (!ok) neost::log::err("[acsi] could not save changed sectors to %s\n", d.path.c_str());
    return ok;
}

std::size_t Acsi::overlayBytes() const {
    std::size_t n = 0;
    for (const Dev& d : devs_) n += d.overlay.size() * (4 + d.blockSize);
    return n;
}

void Acsi::writeOverlays(StateArchive& ar) const {
    for (const Dev& d : devs_) {
        uint8_t based = d.base ? 1 : 0;
        ar(based);
        if (d.base) {
            uint64_t id = d.base->id;
            uint32_t n = uint32_t(d.base->blob.size() / kBaseStride);
            ar(id);
            ar(n);
        }
        uint32_t count = uint32_t(d.overlay.size());
        ar(count);
        for (const auto& [lba, data] : d.overlay) {
            uint32_t l = lba;
            std::vector<uint8_t> v = data;
            ar(l);
            ar.vec(v);
        }
    }
}

bool Acsi::readOverlays(StateArchive& ar, std::vector<OverlayState>& got) const {
    got.assign(MAX_DEVS, OverlayState{});
    for (int t = 0; t < MAX_DEVS; ++t) {
        OverlayState& s = got[std::size_t(t)];
        const Dev& d = devs_[t];
        uint8_t based = 0;
        ar(based);
        if (!ar.ok() || based > 1 || (based != 0) != (d.base != nullptr)) return false;
        s.based = based != 0;
        if (s.based) {
            ar(s.baseId);
            ar(s.baseCount);
            if (!ar.ok() || s.baseCount > d.hdSize) return false;
        }
        uint32_t count = 0;
        ar(count);
        if (!ar.ok() || (count && (!d.fp || count > d.hdSize))) return false;
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t lba = 0;
            std::vector<uint8_t> v;
            ar(lba);
            ar.vec(v);
            if (!ar.ok() || lba >= d.hdSize || v.size() != d.blockSize) return false;
            s.overlay[lba] = std::move(v);
        }
    }
    return true;
}

bool Acsi::resolveBases(std::vector<OverlayState>& states, const uint8_t*& tail) const {
    for (std::size_t t = 0; t < states.size() && t < MAX_DEVS; ++t) {
        OverlayState& s = states[t];
        const Dev& d = devs_[t];
        if (!s.based) continue;
        const std::size_t n = std::size_t(s.baseCount) * kBaseStride;
        const uint8_t* blob = tail;
        if (tail) tail += n;
        const auto is = [&s, n](const BasePtr& b) { return b && b->id == s.baseId && b->blob.size() == n; };
        if (is(d.base)) continue;
        if (d.standalone) return false;
        if (is(d.mountBase)) { s.base = d.mountBase; continue; }
        const auto known = std::find_if(known_.begin(), known_.end(), is);
        if (known != known_.end()) { s.base = *known; continue; }
        DiskBase base;
        if (n && !blob) return false;
        if (n) base.blob.assign(blob, blob + n);
        base.id = baseId(base.blob);
        if (base.id != s.baseId) return false;
        // L'empreinte ne protège pas d'un état forgé : les LBA servent à chercher et à écrire.
        for (std::size_t i = 0; i < s.baseCount; ++i) {
            const uint32_t lba = baseLba(base.blob.data() + i * kBaseStride);
            if (lba >= d.hdSize || (i && lba <= baseLba(base.blob.data() + (i - 1) * kBaseStride))) return false;
        }
        s.base = std::make_shared<const DiskBase>(std::move(base));
    }
    return true;
}

void Acsi::setOverlays(std::vector<OverlayState>&& in) {
    for (std::size_t t = 0; t < MAX_DEVS && t < in.size(); ++t) {
        Dev& d = devs_[t];
        if (in[t].base) {
            // Les bases quittées restent à portée d'un état par référence (StateBases).
            known_.push_back(d.base);
            if (known_.size() > 4) known_.erase(known_.begin());
            rebase(d, std::move(in[t].base));
        }
        d.overlay = std::move(in[t].overlay);
    }
}

std::size_t Acsi::baseBytes() const {
    std::size_t n = 0;
    for (const Dev& d : devs_) if (d.base) n += d.base->blob.size();
    return n;
}

std::size_t Acsi::baseBytes(const std::vector<OverlayState>& states) {
    std::size_t n = 0;
    for (const OverlayState& s : states) n += std::size_t(s.baseCount) * kBaseStride;
    return n;
}

uint8_t* Acsi::writeBases(uint8_t* out) const {
    for (const Dev& d : devs_) {
        if (!d.base || d.base->blob.empty()) continue;
        std::memcpy(out, d.base->blob.data(), d.base->blob.size());
        out += d.base->blob.size();
    }
    return out;
}

std::vector<Acsi::BasePtr> Acsi::bases() const {
    std::vector<BasePtr> out = known_;
    for (const Dev& d : devs_)
        for (const BasePtr& b : {d.mountBase, d.base})
            if (b && std::find(out.begin(), out.end(), b) == out.end()) out.push_back(b);
    if (out.size() > 4) out.erase(out.begin(), out.end() - 4);
    return out;
}

// Secteurs [lba, lba+count) : le fichier, la base reprise d'un état, puis le calque.
void Acsi::readBlocks(Dev& d, uint32_t lba, int count, uint8_t* out, bool& ok) {
    ok = fseeko(d.fp, (off_t)lba * d.blockSize, SEEK_SET) == 0
         && int(fread(out, d.blockSize, std::size_t(count), d.fp)) == count;
    if (!ok) return;
    for (const auto* layer : {&d.fix, &d.overlay})
        for (auto it = layer->lower_bound(lba); it != layer->end() && it->first < lba + uint32_t(count); ++it)
            std::memcpy(out + std::size_t(it->first - lba) * d.blockSize, it->second.data(), d.blockSize);
}

bool Acsi::readSectors(int target, uint32_t lba, uint32_t count, uint8_t* out) {
    if (target < 0 || target >= MAX_DEVS) return false;
    Dev& d = devs_[target];
    if (!d.fp || lba >= d.hdSize || count > d.hdSize - lba) return false;
    bool ok = count == 0;
    if (count) readBlocks(d, lba, int(count), out, ok);
    return ok;
}

// Même chemin que la fin de writeToDisk : calque secteur par secteur, ou fichier hôte.
bool Acsi::writeSectors(int target, uint32_t lba, uint32_t count, const uint8_t* src) {
    if (target < 0 || target >= MAX_DEVS) return false;
    Dev& d = devs_[target];
    if (!d.fp || readOnlyImage(target) || lba >= d.hdSize || count > d.hdSize - lba) return false;
    if (overlayMode_) {
        for (uint32_t i = 0; i < count; ++i)
            d.overlay[lba + i].assign(src + std::size_t(i) * d.blockSize,
                                      src + std::size_t(i + 1) * d.blockSize);
        return true;
    }
    d.undo.touch(d.fp, uint64_t(lba) * d.blockSize, uint64_t(count) * d.blockSize);
    if (fseeko(d.fp, (off_t)lba * d.blockSize, SEEK_SET) != 0) return false;
    const std::size_t n = fwrite(src, d.blockSize, count, d.fp);
    return fflush(d.fp) == 0 && n == count;
}

void Acsi::closeTarget(int target) {
    Dev& d = devs_[target];
    if (d.fp) fclose(d.fp);
    d.fp = nullptr;
    d.overlayWriteBack = true;
    d.writeProtect = false;
    d.overlay.clear();
    d.undo.clear();
    d.fix.clear();
    d.base = d.mountBase = nullptr;
    d.origin.clear();
    d.standalone = false;
    d.path.clear();
    // Le slot UltraSatan répond encore lorsque la carte est absente.
    d.enabled = usatanSlot(target) >= 0;
}

bool Acsi::undoCan(uint64_t id) const {
    for (int t = 0; t < MAX_DEVS; ++t)
        if (devs_[t].fp && !readOnlyImage(t) && !devs_[t].undo.can(id)) return false;
    return true;
}

bool Acsi::undoRollback(uint64_t id, UndoKeep* keep) {
    bool ok = true;
    for (int t = 0; t < MAX_DEVS; ++t)
        if (devs_[t].fp && !readOnlyImage(t))
            ok = devs_[t].undo.rollback(devs_[t].fp, id, keep ? &(*keep)[std::size_t(t)] : nullptr) && ok;
    return ok;
}

void Acsi::undoRestore(UndoKeep& keep) {
    for (int t = 0; t < MAX_DEVS; ++t) devs_[t].undo.restore(devs_[t].fp, keep[std::size_t(t)]);
}

bool Acsi::unmountTarget(int target) {
    if (target < 0 || target >= MAX_DEVS || !flushOverlay(devs_[target])) return false;
    closeTarget(target);
    return true;
}

bool Acsi::unmountAll() {
    for (Dev& d : devs_) if (!flushOverlay(d)) return false;
    for (int i = 0; i < MAX_DEVS; ++i) closeTarget(i);
    return true;
}

void Acsi::reset() {
    target_ = 0;
    dmaTarget_ = 0;
    dmaBlockAddr_ = 0;
    byteCount_ = 0;
    std::memset(command_, 0, sizeof command_);
    opcode_ = 0;
    status_ = 0;
    dmaError_ = false;
    dataLen_ = 0;
    dmaWrite_ = false;
    usatanPending_ = false;
}

// -----------------------------------------------------------------------------
//  UltraSatan (extension NeoST — cf. io/UltraSatan.hpp)
// -----------------------------------------------------------------------------
void Acsi::attachUltraSatan(int firstTarget, UltraSatan* dev) {
    if (firstTarget < 0 || firstTarget >= MAX_DEVS || !dev) return;
    usatan_ = dev;
    usatanTarget_ = firstTarget;
    for (int s = 0; s < UltraSatan::kSlots && firstTarget + s < MAX_DEVS; ++s) {
        devs_[firstTarget + s].enabled = true;      // slot peuplé → IRQ ACSI, INQUIRY répond
        devs_[firstTarget + s].lastError = HD_REQSENS_OK;
    }
    neost::log::err("[usatan] UltraSatan attached on ACSI targets %d-%d\n",
                    firstTarget, std::min(firstTarget + 1, MAX_DEVS - 1));
}

void Acsi::detachUltraSatan() {
    if (usatanTarget_ >= 0)
        for (int s = 0; s < UltraSatan::kSlots && usatanTarget_ + s < MAX_DEVS; ++s)
            devs_[usatanTarget_ + s].enabled = (devs_[usatanTarget_ + s].fp != nullptr);
    usatan_ = nullptr;
    usatanTarget_ = -1;
    usatanPending_ = false;
}

// Paquet ICD $20 'US…' complet (10 octets après le marqueur) : délègue à
// l'appareil et rapatrie le résultat dans le contrat Acsi↔Fdc (status_/buf_/
// dataLen_/dmaWrite_) que le DMA consomme tel quel.
void Acsi::executeUltraSatan() {
    Dev& dev = devs_[target_];
    dataLen_ = 0;
    dmaWrite_ = false;
    usatanPending_ = false;
    const int st = usatan_->execute(command_);
    if (st != 0) {
        status_ = HD_STATUS_ERROR;
        dev.lastError = HD_REQSENS_INVARG;
        return;
    }
    if (usatan_->isWrite()) {                   // 'Wr…' : le secteur ST→appareil suit (DMA write)
        dmaTarget_ = target_;
        dataLen_ = usatan_->dataLen();
        prepRespBuf(dataLen_);
        dmaWrite_ = true;
        usatanPending_ = true;
    } else if (usatan_->dataLen() > 0) {        // 'Rd…' : un secteur appareil→ST (DMA read)
        uint8_t* b = prepRespBuf(usatan_->dataLen());
        memcpy(b, usatan_->readBuffer(), std::size_t(usatan_->dataLen()));
    }
    status_ = HD_STATUS_OK;
    dev.lastError = HD_REQSENS_OK;
}

bool Acsi::anyEnabled() const {
    for (const auto& d : devs_) if (d.enabled) return true;
    return false;
}
bool Acsi::anyImage() const {
    for (const auto& d : devs_) if (d.enabled && d.fp) return true;
    return false;
}
uint32_t Acsi::imageFingerprint(int target) const {
    if (target < 0 || target >= MAX_DEVS) return 0;
    const Dev& d = devs_[target];
    if (!d.enabled || !d.fp) return 0;
    uint32_t h = 2166136261u;                                   // FNV-1a 32 bits
    auto mix = [&h](uint8_t b) { h ^= b; h *= 16777619u; };
    // Calque : le nom seul (chaque joueur du netplay monte sa copie, ailleurs).
    const std::string key = overlayMode_ ? std::filesystem::path(d.path).filename().string() : d.path;
    for (char c : key) mix(uint8_t(c));
    const uint64_t bytes = uint64_t(d.hdSize) * d.blockSize;
    for (int i = 0; i < 8; ++i) mix(uint8_t(bytes >> (8 * i)));
    return h ? h : 1u;                                          // 0 = « pas d'image »
}
bool Acsi::targetEnabled() const {
    return target_ >= 0 && target_ < MAX_DEVS && devs_[target_].enabled;
}

// -----------------------------------------------------------------------------
//  Helpers de commande
// -----------------------------------------------------------------------------
uint32_t Acsi::lba() const {
    if (opcode_ < 0x20) return rdInt24(command_, 1) & 0x1FFFFF;   // classe 0
    return rdInt32(command_, 2);                                  // classe 1
}
int Acsi::count() const {
    if (opcode_ < 0x20) {
        // READ/WRITE(6) codent 256 secteurs par un champ Transfer Length nul.
        // Les autres commandes de classe 0 (INQUIRY, REQUEST SENSE...) gardent
        // bien leur longueur d'allocation 0 telle quelle.
        if ((opcode_ == HD_READ_SECTOR || opcode_ == HD_WRITE_SECTOR) && command_[4] == 0)
            return 256;
        return command_[4];
    }
    return (command_[7] << 8) | command_[8];                     // classe 1
}
uint8_t* Acsi::prepRespBuf(int size) {
    dataLen_ = size;
    if ((int)buf_.size() < size) buf_.resize(size);
    return buf_.data();
}

// -----------------------------------------------------------------------------
//  Commandes (port des HDC_Cmd_*)
// -----------------------------------------------------------------------------
void Acsi::cmdTestUnitReady() {
    Dev& dev = devs_[target_];
    // Slot UltraSatan sans carte : « not ready, medium not present » (firmware
    // ReturnStatusAccordingToIsInit) — le TOS passe alors au disque suivant.
    if (!dev.fp && usatanSlot(target_) >= 0) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_NOMEDIA; dev.setLastBlockAddr = false;
        return;
    }
    status_ = HD_STATUS_OK;
}

void Acsi::cmdInquiry() {
    Dev& dev = devs_[target_];
    int n = count();
    // Longueur d'allocation 0 possible (count() == 0) : Hatari écrit buf[0] sans
    // condition dans un tampon persistant jamais rétréci. On garantit ici au moins
    // 1 octet de stockage, puis on retronque dataLen_ (octets renvoyés au DMA) à
    // la longueur demandée par l'invité.
    uint8_t* buf = prepRespBuf(std::max(n, 1));
    dataLen_ = n;
    // Slot UltraSatan : réponse « JOOKIE  UltraSatan » du firmware (RMB, slot, version,
    // date aux octets 36-43) — AVANT le rognage à 36 octets propre au disque Hatari,
    // sinon une allocation de 44 (TOS) perdait la date.
    if (const int slot = usatanSlot(target_); slot >= 0 && usatan_) {
        usatan_->buildInquiry(slot, buf, std::max(n, 1), lun() == 0);
        status_ = HD_STATUS_OK;
        dev.lastError = HD_REQSENS_OK;
        dev.setLastBlockAddr = false;
        return;
    }
    if (n > (int)sizeof(inquiry_bytes)) {
        memset(buf + sizeof(inquiry_bytes), 0, n - sizeof(inquiry_bytes));
        n = sizeof(inquiry_bytes);
    }
    memcpy(buf, inquiry_bytes, n);
    buf[0] = lun() == 0 ? 0 : 0x7F;        // LUN non géré → Peripheral Qualifier 0x7F
    if (n > 2) buf[2] = dev.scsiVersion;
    // buf[4] (« Additional Length ») reste la valeur fixe 31 d'inquiry_bytes[4] (copiée
    // par memcpy), comme Hatari (HDC_Cmd_Inquiry n'écrit jamais cet octet).
    status_ = HD_STATUS_OK;
    dev.lastError = HD_REQSENS_OK;
    dev.setLastBlockAddr = false;
}

void Acsi::cmdRequestSense() {
    Dev& dev = devs_[target_];
    int n = count();
    if (n == 0 && dev.scsiVersion == 1) n = 4;
    else if (n > 22) n = 22;
    // Comme pour INQUIRY : la branche n <= 4 écrit b[0..3] sans condition (fidèle
    // à HDC_Cmd_RequestSense) → garantir 4 octets de stockage minimum, dataLen_
    // restant la longueur demandée (n peut valoir 1..3 sur commande farfelue).
    // ⚠ 22 octets de stockage TOUJOURS : la branche étendue (n > 4) écrit b[21]
    // sans condition — Hatari travaille dans un tampon local de 22 octets ; avec
    // n = 5..21 on écrivait hors du tampon (corruption de tas).
    uint8_t* b = prepRespBuf(22);
    dataLen_ = n;
    memset(b, 0, 22);
    if (n <= 4) {
        b[0] = dev.lastError;
        if (dev.setLastBlockAddr) {
            b[0] |= 0x80;
            b[1] = dev.lastBlockAddr >> 16;
            b[2] = dev.lastBlockAddr >> 8;
            b[3] = dev.lastBlockAddr;
        }
    } else {
        b[0] = 0x70;
        if (dev.setLastBlockAddr) {
            b[0] |= 0x80;
            b[4] = dev.lastBlockAddr >> 16;
            b[5] = dev.lastBlockAddr >> 8;
            b[6] = dev.lastBlockAddr;
        }
        switch (dev.lastError) {
        case HD_REQSENS_OK:     b[2] = 0; break;
        case HD_REQSENS_OPCODE:
        case HD_REQSENS_INVADDR:
        case HD_REQSENS_INVARG:
        case HD_REQSENS_INVLUN: b[2] = 5; break;
        case HD_REQSENS_NOMEDIA: b[2] = 2; break;      // NOT READY (slot SD vide)
        case HD_REQSENS_MISCOMPARE: b[2] = 0x0E; break; // [B] SCSI-2 § 8.2.14 : MISCOMPARE
        case HD_REQSENS_PROTECTED: b[2] = 7; break;
        default:                b[2] = 4; break;
        }
        b[7] = 14;
        b[12] = dev.lastError;
        b[19] = dev.lastBlockAddr >> 16;
        b[20] = dev.lastBlockAddr >> 8;
        b[21] = dev.lastBlockAddr;
    }
    status_ = HD_STATUS_OK;
}

// MODE SENSE(6) — pages 0x00 (vendeur), 0x03 (format), 0x04 (géométrie) et 0x3F (toutes).
// [B] SCSI-2, brouillon X3T9.2/375D rév. 10L (7 sept. 1993) : § 8.2.10, table 56 (page 3Fh =
//     toutes les pages, page 00h rendue en dernier, ordre croissant sinon) ; § 9.3.3.3, table
//     163 (page 03h, longueur 16h) ; § 9.3.3.7 (page 04h, longueur 16h). En-tête de quatre
//     octets, sans descripteur de bloc.
// [D] Hatari hdc.c:341-481 @ a03cd7c3 : géométrie fictive de 128 têtes × 32 secteurs (cylindre
//     de 4 096 blocs) partagée par les pages 3 et 4, contenu de la page 00h, page 3Fh de
//     68 octets. [F] Aucun disque réel n'est imité : ces valeurs ne servent qu'aux outils
//     de partitionnement (HDX, ASV) qui les relisent.
void Acsi::cmdModeSense() {
    Dev& dev = devs_[target_];
    dev.setLastBlockAddr = false;
    if (command_[3]) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVARG; return; }

    constexpr uint32_t kHeads = 128, kSectors = 32, kCylinder = kHeads * kSectors;
    auto page00 = [&](uint8_t* buf) {
        buf[0] = 0; buf[1] = 14; buf[2] = 0; buf[3] = 8; buf[4] = 0;
        buf[5] = dev.hdSize >> 16; buf[6] = dev.hdSize >> 8; buf[7] = dev.hdSize;
        buf[8] = 0; buf[9] = 0; buf[10] = 2; buf[11] = 0;
        buf[12] = buf[13] = buf[14] = buf[15] = 0;
    };
    auto page03 = [&](uint8_t* buf) {
        std::memset(buf, 0, 24);
        buf[0] = 3; buf[1] = 22;
        buf[2] = uint8_t(kHeads >> 8); buf[3] = uint8_t(kHeads);         // pistes par zone
        buf[10] = uint8_t(kSectors >> 8); buf[11] = uint8_t(kSectors);   // secteurs par piste
        buf[12] = uint8_t(dev.blockSize >> 8); buf[13] = uint8_t(dev.blockSize);
        buf[15] = 1;                                                     // entrelacement
        buf[20] = 0x40;                                                  // HSEC
    };
    // ACSI (ST, STE, Mega STE, TT) : comportement d'avant la branche TT/Falcon, sans page
    // 03h, page 04h en cylindres de 128 blocs (hdSize >> 7) et page 3Fh de 44 octets. Le
    // bus SCSI du TT et du Falcon prend les pages ci-dessus ; aucune source primaire ne
    // décrit le MODE SENSE d'un disque ACSI, et les étalons ST ne doivent pas bouger.
    if (!scsiBus_) {
        uint8_t* b;
        int len = 0;
        auto acsiPage04 = [&](uint8_t* p4) {
            p4[0] = 4; p4[1] = 22;
            p4[2] = uint8_t(dev.hdSize >> 23); p4[3] = uint8_t(dev.hdSize >> 15); p4[4] = uint8_t(dev.hdSize >> 7);
            p4[5] = 128;
            for (int i = 6; i <= 19; i++) p4[i] = 0;
            p4[20] = 0x1c; p4[21] = 0x20;        // 7200 tr/min
            p4[22] = p4[23] = 0;
        };
        switch (command_[2]) {
        case 0x00: len = 16; b = prepRespBuf(len); page00(b); break;
        case 0x04:
            len = 28; b = prepRespBuf(len);
            // [B] Seagate SCSI Commands Reference Manual, rév. H, §4.3.3, table 292.
            b[0] = uint8_t(len - 1); b[1] = b[2] = b[3] = 0;
            acsiPage04(b + 4);
            break;
        case 0x3f: len = 44; b = prepRespBuf(len); acsiPage04(b + 4); page00(b + 28);
                   b[0] = 43; b[1] = b[2] = b[3] = 0; break;
        default:   status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVARG; return;
        }
        dataLen_ = std::min(len, int(command_[4]));    // Allocation Length (cf. plus bas)
        status_ = HD_STATUS_OK;
        dev.lastError = HD_REQSENS_OK;
        return;
    }
    auto page04 = [&](uint8_t* buf) {
        const uint32_t cyls = uint32_t((uint64_t(dev.hdSize) + kCylinder - 1) / kCylinder);
        std::memset(buf, 0, 24);
        buf[0] = 4; buf[1] = 22;
        buf[2] = uint8_t(cyls >> 16); buf[3] = uint8_t(cyls >> 8); buf[4] = uint8_t(cyls);
        buf[5] = uint8_t(kHeads);
        buf[20] = 0x1c; buf[21] = 0x20;          // 7200 tr/min
    };
    auto header = [](uint8_t* buf, int len) {
        // [B] Seagate SCSI Commands Reference Manual, rév. H, §4.3.3, table 292.
        // Mode Data Length exclut le premier octet, même si l'allocation tronque la réponse.
        buf[0] = uint8_t(len - 1); buf[1] = buf[2] = buf[3] = 0;
    };
    uint8_t* buf;
    int responseLen = 0;
    switch (command_[2]) {
    case 0x00: responseLen = 16; buf = prepRespBuf(responseLen); page00(buf); break;
    case 0x03: responseLen = 28; buf = prepRespBuf(responseLen); header(buf, responseLen); page03(buf + 4); break;
    case 0x04: responseLen = 28; buf = prepRespBuf(responseLen); header(buf, responseLen); page04(buf + 4); break;
    case 0x3f:
        responseLen = 68; buf = prepRespBuf(responseLen); header(buf, responseLen);
        page03(buf + 4); page04(buf + 28); page00(buf + 52);
        break;
    default:   status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVARG; return;
    }
    // [B] SCSI-2 § 9.3.3, table 154 : WP dans l'octet spécifique au périphérique.
    if (dev.writeProtect) buf[2] |= 0x80;
    // MODE SENSE(6), octet 4 : le périphérique ne doit jamais transférer plus
    // que l'Allocation Length annoncée par l'initiateur.
    dataLen_ = std::min(responseLen, int(command_[4]));
    status_ = HD_STATUS_OK;
    dev.lastError = HD_REQSENS_OK;
}

void Acsi::cmdReadCapacity() {
    Dev& dev = devs_[target_];
    if (!dev.fp && usatanSlot(target_) >= 0) {      // slot SD vide : pas de capacité
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_NOMEDIA; dev.setLastBlockAddr = false;
        return;
    }
    uint32_t nSectors = dev.hdSize - 1;
    uint8_t* b = prepRespBuf(8);
    b[0] = nSectors >> 24; b[1] = nSectors >> 16; b[2] = nSectors >> 8; b[3] = nSectors;
    b[4] = dev.blockSize >> 24; b[5] = dev.blockSize >> 16; b[6] = dev.blockSize >> 8; b[7] = dev.blockSize;
    status_ = HD_STATUS_OK;
    dev.lastError = HD_REQSENS_OK;
    dev.setLastBlockAddr = false;
}

void Acsi::cmdReadSector() {
    Dev& dev = devs_[target_];
    dev.lastBlockAddr = lba();
    // Slot d'appareil sans image montée : dev.fp est nul → secteur introuvable,
    // sans toucher au fichier.
    if (!dev.fp) { status_ = HD_STATUS_ERROR;
                   dev.lastError = usatanSlot(target_) >= 0 ? HD_REQSENS_NOMEDIA : HD_REQSENS_NOSECTOR;
                   dev.setLastBlockAddr = true; return; }
    // Borne sur lba ET lba+count (cf. écriture) : le dernier secteur lu doit
    // exister aussi, sinon INVADDR — pas une lecture courte requalifiée.
    // Le compte CDB est non négatif ; garder le reste en uint32 évite de
    // transformer >=2^31 secteurs disponibles en une borne signée négative.
    if (dev.lastBlockAddr >= dev.hdSize ||
        uint32_t(count()) > dev.hdSize - dev.lastBlockAddr ||
        fseeko(dev.fp, (off_t)dev.lastBlockAddr * dev.blockSize, SEEK_SET) != 0) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVADDR;
    } else {
        int c = count();
        uint8_t* buf = prepRespBuf(dev.blockSize * c);
        bool ok = false;
        readBlocks(dev, dev.lastBlockAddr, c, buf, ok);
        if (ok) { status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK; }
        else { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_NOSECTOR; }
    }
    dev.setLastBlockAddr = true;
}

void Acsi::cmdWriteSector() {
    Dev& dev = devs_[target_];
    dev.lastBlockAddr = lba();
    if (!dev.fp) { status_ = HD_STATUS_ERROR;
                   dev.lastError = usatanSlot(target_) >= 0 ? HD_REQSENS_NOMEDIA : HD_REQSENS_WRITEERR;
                   dev.setLastBlockAddr = true; return; }
    if (dev.writeProtect && count()) {
        status_ = HD_STATUS_ERROR;
        dev.lastError = scsiBus_ ? HD_REQSENS_PROTECTED : HD_REQSENS_WRITEERR;
        dev.setLastBlockAddr = true;
        return;
    }
    // Borne sur lba ET lba+count : un WRITE à lba = hdSize-1 avec count = 128
    // passait le test du seul secteur de départ puis faisait GRANDIR le fichier
    // image hôte au-delà de hdSize×blockSize (secteurs ensuite illisibles).
    if (dev.lastBlockAddr >= dev.hdSize ||
        uint32_t(count()) > dev.hdSize - dev.lastBlockAddr ||
        fseeko(dev.fp, (off_t)dev.lastBlockAddr * dev.blockSize, SEEK_SET) != 0) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVADDR;
    } else {
        dataLen_ = count() * dev.blockSize;
        // [B] Seagate SCSI Interface Product Manual Rev. B, §8.56 note 6 :
        // WRITE(10) de longueur nulle termine sans phase de données.
        if (dataLen_) {
            prepRespBuf(dataLen_);
            dmaWrite_ = true;                  // l'écriture se fait au transfert DMA
            dmaTarget_ = target_;
            dmaBlockAddr_ = dev.lastBlockAddr;
        }
        status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK;
    }
    dev.setLastBlockAddr = true;
}

void Acsi::writeToDisk(const uint8_t* src, int len) {
    // Hatari conserve dmawrite_to_fh et sa position après le CDB WRITE.
    // Une nouvelle sélection avant ouverture du DMA ne change pas sa destination.
    if (dmaTarget_ < 0 || dmaTarget_ >= MAX_DEVS) return;   // invariant (serialize le vérifie) ; -Warray-bounds de GCC 16
    Dev& dev = devs_[dmaTarget_];
    if (usatanPending_ && usatan_ && usatanSlot(dmaTarget_) >= 0) {   // secteur d'un 'USWr…'
        usatanPending_ = false;
        const int st = usatan_->writeData(src, len);
        status_ = st ? HD_STATUS_ERROR : HD_STATUS_OK;
        dev.lastError = st ? HD_REQSENS_INVARG : HD_REQSENS_OK;
        return;
    }
    // VERIFY BytChk : comparer, ne rien écrire. Bus SCSI seulement (refusé sur ACSI) : sur
    // le bus, aucune autre commande n'arrive pendant la phase DATA OUT qui l'a armé.
    if (scsiBus_ && opcode_ == HD_VERIFY) {
        const uint64_t bs = dev.blockSize ? dev.blockSize : 512;
        const int blocks = int((uint64_t(len > 0 ? len : 0) + bs - 1) / bs);
        std::vector<uint8_t> medium(std::size_t(blocks) * bs);
        bool ok = false;
        readBlocks(dev, dmaBlockAddr_, blocks, medium.data(), ok);
        const bool same = ok && len >= 0 && std::memcmp(medium.data(), src, std::size_t(len)) == 0;
        status_ = same ? HD_STATUS_OK : HD_STATUS_ERROR;
        dev.lastError = same ? HD_REQSENS_OK : ok ? HD_REQSENS_MISCOMPARE : HD_REQSENS_NOSECTOR;
        return;
    }
    if (!dev.fp || readOnlyImage(dmaTarget_)) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_WRITEERR; return; }
    // La borne LBA + count a été vérifiée à la réception du CDB, mais l'image de la cible
    // a pu être remontée (SD UltraSatan à chaud) avant l'ouverture du DMA : sans ce
    // contrôle, fseeko + fwrite agrandissaient le fichier hôte au-delà de hdSize.
    const uint64_t bs     = dev.blockSize ? dev.blockSize : 512;
    const uint64_t blocks = (uint64_t(len > 0 ? len : 0) + bs - 1) / bs;
    if (len < 0 || uint64_t(dmaBlockAddr_) + blocks > dev.hdSize) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_WRITEERR; return;
    }
    if (overlayMode_) {
        // Calque : secteur par secteur ; un dernier secteur partiel garde la fin de
        // l'ancien contenu, comme l'écriture courte dans le fichier.
        for (uint64_t i = 0; i < blocks; ++i) {
            const uint32_t lba = dmaBlockAddr_ + uint32_t(i);
            const std::size_t at = std::size_t(i * bs), n = std::min<std::size_t>(bs, std::size_t(len) - at);
            std::vector<uint8_t> sector(bs);
            if (n < bs) {
                bool ok = false;
                readBlocks(dev, lba, 1, sector.data(), ok);
                if (!ok) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_WRITEERR; return; }
            }
            std::memcpy(sector.data(), src + at, n);
            dev.overlay[lba] = std::move(sector);
        }
        return;
    }
    dev.undo.touch(dev.fp, uint64_t(dmaBlockAddr_) * dev.blockSize, uint64_t(len));
    if (fseeko(dev.fp, (off_t)dmaBlockAddr_ * dev.blockSize, SEEK_SET) != 0) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_WRITEERR;
        return; // ne jamais écrire au curseur résiduel après un seek échoué
    }
    int n = (int)fwrite(src, 1, len, dev.fp);
    const int flush = fflush(dev.fp);
    if (n != len || flush != 0) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_WRITEERR; }
}

// VERIFY(10). [B] SCSI-2, brouillon X3T9.2/375D rév. 10L, § 9.2.19, table 143 : BytChk à 0,
// vérification du support sans données ; BytChk à 1, comparaison octet à octet avec les
// données envoyées par l'initiateur, MISCOMPARE en cas d'écart ; longueur nulle sans
// erreur. RelAdr n'est pas géré (commandes liées absentes) : INVALID FIELD IN CDB.
// Le contrôle de bornes est celui de READ(10). La comparaison passe par writeToDisk,
// qui reconnaît l'opcode VERIFY encore en cours (opcode_ est dans l'état).
void Acsi::cmdVerify() {
    Dev& dev = devs_[target_];
    dev.lastBlockAddr = lba();
    dev.setLastBlockAddr = true;
    if (command_[1] & 0x01) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVARG; return; }
    if (!dev.fp) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_NOSECTOR; return; }
    const uint32_t n = uint32_t(count());
    if (n && (dev.lastBlockAddr >= dev.hdSize || n > dev.hdSize - dev.lastBlockAddr)) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVADDR; return;
    }
    status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK;
    if (!(command_[1] & 0x02) || !n) return;            // BytChk = 0 ou longueur nulle
    dataLen_ = int(n * dev.blockSize);
    prepRespBuf(dataLen_);
    dmaWrite_ = true;                                   // données de l'initiateur à comparer
    dmaTarget_ = target_;
    dmaBlockAddr_ = dev.lastBlockAddr;
}

void Acsi::cmdSeek() {
    Dev& dev = devs_[target_];
    dev.lastBlockAddr = lba();
    if (!dev.fp) { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVADDR;
                   dev.setLastBlockAddr = true; return; }
    if (dev.lastBlockAddr < dev.hdSize &&
        fseeko(dev.fp, (off_t)dev.lastBlockAddr * dev.blockSize, SEEK_SET) == 0) {
        status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK;
    } else {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_INVADDR;
    }
    dev.setLastBlockAddr = true;
}

void Acsi::cmdFormatDrive() {
    Dev& dev = devs_[target_];
    status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK; dev.setLastBlockAddr = false;
}

void Acsi::cmdReportLuns() {
    Dev& dev = devs_[target_];
    uint8_t* b = prepRespBuf(16);
    b[0] = 0; b[1] = 0; b[2] = 0; b[3] = 8;
    memset(b + 4, 0, 12);
    status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK; dev.setLastBlockAddr = false;
}

void Acsi::emulateCommand() {
    Dev& dev = devs_[target_];
    dataLen_ = 0;
    dmaWrite_ = false;
    // Le secteur d'un paquet 'USWr…' n'est attendu QUE juste après lui. Le drapeau
    // n'était effacé que par `writeToDisk()`, `executeUltraSatan()` et `reset()` :
    // si le transfert DMA du paquet n'avait pas lieu (sens DMA non concordant,
    // REQUEST SENSE intercalé, pilote qui abandonne), il survivait — et le PROCHAIN
    // WRITE(6) vers la même cible partait dans `usatan_->writeData()` au lieu de
    // l'image. Le secteur destiné à la carte SD écrasait alors les réglages de
    // l'appareil, et `writeData` rendant ST_OK, l'écriture perdue était annoncée
    // RÉUSSIE au pilote. Toute commande qui n'est pas ce paquet le désarme donc.
    usatanPending_ = false;
    switch (opcode_) {
    case HD_TEST_UNIT_RDY: cmdTestUnitReady(); break;
    case HD_READ_CAPACITY1: cmdReadCapacity(); break;
    case HD_READ_SECTOR:
    case HD_READ_SECTOR1:  cmdReadSector(); break;
    case HD_WRITE_SECTOR:
    case HD_WRITE_SECTOR1: cmdWriteSector(); break;
    case HD_INQUIRY:       cmdInquiry(); break;
    case HD_SEEK:          cmdSeek(); break;
    case HD_SHIP:
        // [B] SCSI-2, brouillon X3T9.2/375D rév. 10L, § 9.2.17, table 141 : sur le bus SCSI,
        //     1Bh est START STOP UNIT. Le disque virtuel est toujours prêt : démarrer,
        //     arrêter ou éjecter rend GOOD sans changer l'accès au support. [F] Un vrai
        //     disque arrêté refuserait ensuite les accès (NOT READY) jusqu'au démarrage.
        // [D] Sur ACSI, Hatari hdc.c @ a03cd7c3 traite 1Bh en SHIP et rend le statut $FF.
        if (scsiBus_) { status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK; dev.setLastBlockAddr = false; }
        else status_ = 0xFF;
        break;
    case HD_VERIFY:                                     // SCSI seulement : ACSI comme Hatari
        if (scsiBus_) cmdVerify();
        else { status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_OPCODE; dev.setLastBlockAddr = false; }
        break;
    case HD_REQ_SENSE:     cmdRequestSense(); break;
    case HD_MODESELECT:
        status_ = HD_STATUS_OK; dev.lastError = HD_REQSENS_OK; dev.setLastBlockAddr = false; break;
    case HD_MODESENSE:     cmdModeSense(); break;
    case HD_FORMAT_DRIVE:  cmdFormatDrive(); break;
    case HD_REPORT_LUNS:   cmdReportLuns(); break;
    default:
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_OPCODE; dev.setLastBlockAddr = false; break;
    }
    static const bool trace = neost::env::get("NEOST_ACSI_TRACE") != nullptr;
    if (trace)
        neost::log::err("[acsi] t=%d op=0x%02X lba=%u cnt=%d -> status=%d len=%d%s\n",
                        target_, opcode_, lba(), count(), status_, dataLen_, dmaWrite_ ? " (write)" : "");
}

// -----------------------------------------------------------------------------
//  Réception du paquet de commande (port de HDC_WriteCommandPacket)
// -----------------------------------------------------------------------------
void Acsi::selectTarget(uint8_t target) {
    target_ = target & 7;
    byteCount_ = 0;
}

bool Acsi::feedByte(uint8_t b) {
    Dev& dev = devs_[target_];
    if (!dev.enabled) { status_ = HD_STATUS_ERROR; return false; }

    if (byteCount_ == 0) { opcode_ = b; dmaError_ = false; }
    if (byteCount_ < (int)sizeof(command_)) command_[byteCount_] = b;
    if (byteCount_ < (1 << 30)) ++byteCount_;        // compteur saturé : pas de débordement signé

    bool didCmd = false;
    if ((opcode_ < 0x20 && byteCount_ == 6) ||
        (opcode_ >= 0x20 && opcode_ < 0x60 && byteCount_ == 10) ||
        (opcode_ == HD_REPORT_LUNS && byteCount_ == 12)) {
        // Cible UltraSatan : un paquet ICD $20 signé 'US' est une commande propre à
        // l'appareil (version, horloge, nom…) — jamais un opcode SCSI utile.
        if (usatan_ && usatanSlot(target_) >= 0 && opcode_ == UltraSatan::kIcdOpcode
            && command_[1] == 'U' && command_[2] == 'S') {
            executeUltraSatan();
            didCmd = true;
        } else if (lun() == 0 || opcode_ == HD_INQUIRY) {
            emulateCommand();
            didCmd = true;
        } else {
            dev.lastError = HD_REQSENS_INVLUN;
            if (opcode_ == HD_REQ_SENSE) { cmdRequestSense(); didCmd = true; }
            else status_ = HD_STATUS_ERROR;
        }
    } else if (opcode_ >= 0x60 && opcode_ != HD_REPORT_LUNS) {
        status_ = HD_STATUS_ERROR; dev.lastError = HD_REQSENS_OPCODE; dev.setLastBlockAddr = false;
    } else {
        status_ = HD_STATUS_OK;
    }
    return didCmd;
}

// -----------------------------------------------------------------------------
//  Comptage de partitions (port de HDC_PartitionCount, DOS + Atari)
// -----------------------------------------------------------------------------
static int partitionCountOne(FILE* fp) {
    if (!fp) return 0;
    off_t pos = ftello(fp);
    unsigned char bs[512];
    int parts = 0;
    if (fseeko(fp, 0, SEEK_SET) == 0 && fread(bs, sizeof(bs), 1, fp) == 1) {
        if (bs[0x1FE] == 0x55 && bs[0x1FF] == 0xAA) {           // DOS MBR
            const unsigned char* p = bs + 0x1BE;
            for (int i = 0; i < 4; i++, p += 16)
                if (p[4]) parts++;
        } else {                                                // Atari MBR
            const unsigned char* p = bs + 0x1C6;
            for (int i = 0; i < 4; i++, p += 12)
                if (p[0] & 0x1) parts++;
        }
    }
    fseeko(fp, pos, SEEK_SET);
    return parts;
}

int Acsi::partitionCount() const {
    int n = 0;
    for (const auto& d : devs_) if (d.enabled) n += partitionCountOne(d.fp);
    return n;
}
