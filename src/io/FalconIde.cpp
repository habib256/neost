// =============================================================================
//  FalconIde.cpp — Unités ATA du port IDE du Falcon030 (cf. FalconIde.hpp).
//
//  Écrit d'après la norme, sans code repris d'un autre émulateur.
//  [B] ANSI X3.221-1994, AT Attachment Interface for Disk Drives (ATA-1), lu dans son
//      brouillon X3T10/791D rév. 4c (t13.org d0791r4c-ATA-1.pdf, sha256 29a1568e…e6a5 ; le
//      PDF n'imprime pas de numéros de page : « p. » = page du PDF). Seconde lecture, pour ce
//      qu'ATA-1 laisse ouvert : ATA-2 X3T10/0948D rév. 4c (sha256 dadf5ed0…f141) et ATA-3
//      X3T13/2008D rév. 7b (sha256 fc9d1c42…0237), pages imprimées.
//  [D] Hatari src/ide.c @ a03cd7c3 (partie QEMU MIT, Fabrice Bellard) lu en seconde
//      opinion ; ses écarts avec la norme sont relevés en commentaire.
//  Unités ATAPI (lecteur de CD-ROM) : [B] ATA/ATAPI-4, T13/1153D rév. 18 (t13.org
//      d1153r18-ATA-ATAPI-4.pdf, sha256 7511f308…3e6b, pages imprimées), § 6.5 (jeu PACKET),
//      § 7.15 (DRDY, CHK), § 8.7, 8.13, 8.21 (DEVICE RESET, IDENTIFY PACKET DEVICE, PACKET),
//      § 9.1-9.4 et 9.11 (signature, resets, protocole du paquet) ; [B] SFF-8020i rév. 2.6
//      (sha256 2f313357…48e4) § 6 (resets d'un lecteur ATAPI).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/FalconIde.hpp"

#include "core/Pacing.hpp"
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "util/Log.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <utility>
#include <vector>

namespace {
// [B] ATA-1 § 7.2.13 p. 33-35 (Status) et § 7.2.9 p. 32-33 (Error).
constexpr uint8_t ST_ERR = 0x01, ST_DRQ = 0x08, ST_DSC = 0x10, ST_DRDY = 0x40, ST_BSY = 0x80;
constexpr uint8_t ER_ABRT = 0x04, ER_IDNF = 0x10, ER_UNC = 0x40;
// [B] ATA-1 § 7.2.6 p. 31 (Device Control) : bit 1 nIEN, bit 2 SRST.
constexpr uint8_t CTL_NIEN = 0x02, CTL_SRST = 0x04;
// [B] ATA-1 § 7.2.8 p. 32 (Drive/Head) : 1 L 1 DRV HS3-0 ; L = adressage LBA.
constexpr uint8_t HEAD_LBA = 0x40;
// [B] ATA/ATAPI-4 § 8.21.5 p. 120-122 : raison d'interruption (Sector Count) d'une unité
// ATAPI, bit 0 C/D (paquet ou statut), bit 1 I/O (vers l'hôte), bit 2 REL.
constexpr uint8_t IR_COD = 0x01, IR_IO = 0x02;

// [F] Durées BSY à mesurer sur P6 entre la commande, la première lecture sans BSY
// et INTRQ. Une unité réelle met des millisecondes à se positionner et
// jusqu'à des secondes à sortir d'un reset ; on garde des délais courts, suffisants pour
// que BSY et l'interruption soient VISIBLES et datés (les pilotes attendent l'un ou
// l'autre), sans ralentir le démarrage. [B] ATA-1 § 7.2.13 p. 34 et § 9 p. 39 ne donnent que
// des bornes : BSY en 400 ns, reset en 31 s au plus (recommandé), DRQ d'une écriture en 700 µs
// (classe 2) ou 20 ms (classe 3). Tranché par : une capture DIOR-/INTRQ d'un disque d'époque
// sur le connecteur P6 d'un Falcon.
constexpr int64_t kCommandUs = 20;     // commande sans données, IDENTIFY, erreurs
constexpr int64_t kBlockUs   = 50;     // bloc lu ou écrit
constexpr int64_t kResetUs   = 2000;   // reset logiciel, diagnostic, DEVICE RESET → signature
// [B] ATA-1 § 6.3.4 p. 23 : à la mise sous tension ou après RESET-, « Drive 0 shall allow up
// to 450 msec for Drive 1 to assert DASP- » ; § 8.1 p. 36 (e, j) : au reset matériel, le
// maître attend DASP- avant de lever BSY. Seul, il reste donc occupé au moins 450 ms ([B]
// ATA-2 § 8.1.1 d p. 60 : « samples for at least 450 ms »). [F] Le reste d'un vrai reset
// (rotation, diagnostic interne, attente de PDIAG- d'un esclave présent) : non modélisé, la
// durée courte s'applique alors. Tranché par : une capture de BSY après IOA7 sur un Falcon.
constexpr int64_t kLoneMasterResetUs = 450000;
// [B] ATA/ATAPI-4 § 8.13.9 p. 99 : avec le mot 0 bits 6-5 = 10b, DRQ du paquet au plus 50 µs
// après l'écriture de PACKET, sans INTRQ. [F] 20 µs choisis sous cette borne,
// à mesurer sur un CD PIO entre DIOW- de A0h et le premier DRQ lu dans Alt Status.
constexpr int64_t kPacketUs  = 20;
int64_t cycles(int64_t us) { return us * neost::pacing::cpuHzInt() / 1000000; }

// [B] ATA/ATAPI-4 rév. 18 § 8.14.4 table 14. FDh autorise de 8 à
// 12 heures, le disque virtuel choisit 8 h. FEh est réservé.
int standbySeconds(uint8_t code) {
    if (code <= 240) return 5 * code;
    if (code <= 251) return 1800 * (code - 240);
    if (code == 252) return 1260;
    if (code == 253) return 28800;
    return code == 255 ? 1275 : 0;
}

bool standbyExpired(uint8_t timer, int64_t activity, int64_t t) {
    return timer && t >= activity && t - activity >= cycles(1000000LL * standbySeconds(timer));
}

void putWord(std::vector<uint8_t>& b, int w, uint16_t v) {
    // [B] ATA-1 § 6.3.5 p. 23 : les mots passent sur DD15-0 ; dans le tampon
    // (ordre du support, octet 2w sur DD7-0) le mot w est donc petit-boutiste.
    b[std::size_t(2 * w)] = uint8_t(v);
    b[std::size_t(2 * w + 1)] = uint8_t(v >> 8);
}
void putString(std::vector<uint8_t>& b, int w, int words, const char* text) {
    // [B] ATA-1 § 9.9.6-9.9.10 p. 45-46 : chaînes ASCII cadrées à gauche, complétées
    // d'espaces. L'ordre dans le mot n'y est pas dit : [B] ATA-2 § 7.15 p. 36 et ATA-3
    // § 7.7 p. 48-49 mettent le PREMIER caractère d'une paire sur DD15-8.
    const std::size_t n = std::strlen(text);
    for (int i = 0; i < words; ++i) {
        const char a = std::size_t(2 * i) < n ? text[2 * i] : ' ';
        const char c = std::size_t(2 * i + 1) < n ? text[2 * i + 1] : ' ';
        putWord(b, w + i, uint16_t(uint8_t(a) << 8 | uint8_t(c)));
    }
}
}  // namespace

FalconIde::FalconIde() {
    for (Unit& u : dev_) u.buf.assign(512, 0);
    powerOn();
}

void FalconIde::connect(Scheduler* sched, std::function<void(bool)> intrq, std::function<uint8_t()> width) {
    sched_ = sched;
    intrqSink_ = std::move(intrq);
    width_ = std::move(width);
}

int64_t FalconIde::now() const { return sched_ ? sched_->liveNow() : 0; }

// Image au format du 68030 : chaque mot y est dans l'ordre où le 68030 le voit, et non dans
// l'ordre ATA du disque (cf. FalconIde.hpp, câblage). Reconnue à la table de partitions AHDI
// du secteur racine : identifiant (GEM, BGM, XGM, LNX, RAW, F32, UNX, MIX, SWP) lisible tel
// quel en $1C7-$1C9, là où TOS le lit en mémoire. Un disque écrit par un Falcon et copié
// dans l'ordre du disque le montre croisé ('G' en $1C6, 'M' en $1C8, 'E' en $1C9) : c'est la
// condition de [D] Hatari hdc.c:806-816 @ a03cd7c3 (HDC_PartitionCount, `pIsByteSwapped`),
// dont NeoST prend le contraire, son ordre natif étant celui du disque. La signature MBR
// ne tranche pas : 55 AA est l'ordre d'un disque PC comme l'ordre 68030 d'un disque Falcon.
bool FalconIde::cpuOrderImage(const uint8_t* b) {
    static const char* const ids[] = {"GEM", "BGM", "XGM", "LNX", "RAW", "F32", "UNX", "MIX", "SWP"};
    for (const char* id : ids)
        if (b[0x1C7] == uint8_t(id[0]) && b[0x1C8] == uint8_t(id[1]) && b[0x1C9] == uint8_t(id[2]))
            return true;
    return false;
}

void FalconIde::swapWords(uint8_t* p, std::size_t n) {
    for (std::size_t i = 0; i + 1 < n; i += 2) std::swap(p[i], p[i + 1]);
}

bool FalconIde::mount(int unit, const std::string& path) {
    if (unit < 0 || unit >= kUnits || !disks_.replaceImage(unit, path)) return false;
    atapi_[size_t(unit)] = false;                  // le disque prend la place d'un lecteur de CD
    cd_[unit].eject(true);
    std::array<uint8_t, 512> root{};
    const ByteOrder order = order_[size_t(unit)];
    cpuOrder_[size_t(unit)] = order == ByteOrder::Auto
        ? disks_.readSectors(unit, 0, 1, root.data()) && cpuOrderImage(root.data())
        : order == ByteOrder::Cpu;
    if (cpuOrder_[size_t(unit)])
        neost::log::err("[ide] unit %d: image in 68030 byte order%s, words swapped on access\n", unit,
                        order == ByteOrder::Auto ? "" : " (forced)");
    powerOnUnit(unit);
    if (!hardReset_) schedule(unit, Action::ResetDone, cycles(powerOnResetUs(unit)));
    updateIntrq();
    return true;
}

int64_t FalconIde::powerOnResetUs(int unit) const {
    return unit == 0 && !present(1) ? kLoneMasterResetUs : kResetUs;
}

void FalconIde::setByteOrder(int unit, ByteOrder order) {
    if (unit < 0 || unit >= kUnits) return;
    order_[size_t(unit)] = order;
    if (!present(unit)) return;
    std::array<uint8_t, 512> root{};
    cpuOrder_[size_t(unit)] = order == ByteOrder::Auto
        ? disks_.readSectors(unit, 0, 1, root.data()) && cpuOrderImage(root.data())
        : order == ByteOrder::Cpu;
}

// Décompte des partitions, comme [D] Hatari HDC_PartitionCount (hdc.c:786-899 @ a03cd7c3) :
// table DOS si le secteur finit par 55 AA, sinon table AHDI (drapeau bit 0 de chacune des
// quatre entrées à $1C6). Hatari devine l'ordre des octets d'après le contenu ; ici le
// secteur est lu tel que le 68030 le reçoit, l'ordre de l'unité appliqué (cpuOrder_).
// Pour un MBR, essayer les deux ordres. Le banc run_falcon_ide.py vérifie avec
// EmuTOS 512k US que la partition FAT16 de type 04h est comptée une seule fois
// et que son AUTO démarre dans les deux cas. Ce test ne couvre pas les EBR.
int FalconIde::partitionCount() const {
    // Lecture seule : Acsi::readBlocks repositionne le fichier à chaque accès.
    Acsi& disks = const_cast<Acsi&>(disks_);
    int parts = 0;
    for (int unit = 0; unit < kUnits; ++unit) {
        std::array<uint8_t, 512> b{};
        if (!present(unit) || !disks.readSectors(unit, 0, 1, b.data())) continue;
        if (!cpuOrder_[size_t(unit)]) swapWords(b.data(), b.size());   // vu du 68030
        if (b[0x1FF] == 0x55 && b[0x1FE] == 0xAA) swapWords(b.data(), b.size());
        if (b[0x1FE] == 0x55 && b[0x1FF] == 0xAA) {
            for (int i = 0; i < 4; ++i) parts += b[0x1BE + 16 * i + 4] != 0;
        } else {
            for (int i = 0; i < 4; ++i) parts += b[0x1C6 + 12 * i] & 1;
        }
    }
    return parts;
}

bool FalconIde::mountCdRom(int unit, const std::string& iso) {
    if (unit < 0 || unit >= kUnits) return false;
    const auto retire = [&] { return disks_.unmountTarget(unit); };
    if (iso.empty() ? !retire() : !cd_[unit].insert(iso, retire)) return false;
    if (iso.empty()) cd_[unit].eject(true);
    cpuOrder_[size_t(unit)] = false;
    atapi_[size_t(unit)] = true;
    powerOnUnit(unit);
    if (!hardReset_) schedule(unit, Action::ResetDone, cycles(powerOnResetUs(unit)));
    updateIntrq();
    return true;
}

bool FalconIde::changeCdRom(int unit, const std::string& iso, bool force) {
    if (!isCdRom(unit)) return false;
    CdRom& cd = cd_[unit];
    if (cd.hasImage() && cd.removalPrevented() && !force) return false;
    if (iso.empty() && !cd.hasImage()) return force || !cd.removalPrevented();
    if (iso.empty() ? !cd.eject(force) : !cd.insert(iso)) return false;
    Unit& u = dev_[unit];
    if (u.command == 0xA0 && (u.phase == Phase::DataIn || u.phase == Phase::DataOut
                            || u.action == Action::PacketChunk || u.action == Action::PacketDone)) {
        u.action = Action::None;
        u.due = -1;
        cd.interruptMediaTransfer();
        packetComplete(unit);
        reschedule();
        updateIntrq();
    }
    return true;
}

bool FalconIde::unmount(int unit) {
    if (unit < 0 || unit >= kUnits || !disks_.unmountTarget(unit)) return false;
    cpuOrder_[size_t(unit)] = false;
    atapi_[size_t(unit)] = false;
    cd_[unit].eject(true);
    powerOnUnit(unit);
    updateIntrq();
    return true;
}

bool FalconIde::unmountAll() {
    if (!disks_.unmountAll()) return false;
    cpuOrder_.fill(false);
    atapi_.fill(false);
    for (CdRom& cd : cd_) cd.eject(true);
    for (int i = 0; i < kUnits; ++i) powerOnUnit(i);
    updateIntrq();
    return true;
}

// --- Reset --------------------------------------------------------------------------

void FalconIde::powerOnUnit(int unit) {
    Unit& u = dev_[unit];
    std::vector<uint8_t> buf = std::move(u.buf);
    u = Unit{};
    u.buf = std::move(buf);
    u.buf.assign(512, 0);
    // [B] ATA-1 § 9.23 p. 52 : READ/WRITE MULTIPLE désactivés à la mise sous tension et
    // au reset matériel ; [B] ATA-3 § 6.2 p. 29 : traduction par défaut après la mise sous
    // tension. RESET- tenue : l'unité reste occupée jusqu'au relâchement (§ 8.1 p. 36).
    u.status = ST_BSY;
    signature(unit);
    // [B] SFF-8020i § 10.6 : mise sous tension et reset matériel lèvent l'unit attention ;
    // § 6.1.1 : le lecteur revient à sa configuration par défaut.
    if (atapi_[size_t(unit)]) cd_[unit].powerOn();
    reschedule();
}

void FalconIde::powerOn() {
    // Lignes du PSG au reset : port A en entrée, IOA7 tiré haut par le YM ([B] YM2149
    // § 8 p. 4) → IDERST haut → RESET- basse. Le TOS la relâche en écrivant IOA7 à 0
    // ([C] EmuTOS bios/sound.c:72-83 @ 05285e51 : $07 sur Falcon).
    for (int i = 0; i < kUnits; ++i) powerOnUnit(i);
    control_ = 0;
    drv_ = 0;
    hardReset_ = true;
    pairOpen_ = false;
    if (sched_) sched_->cancel(Scheduler::IDE);
    updateIntrq();
}

void FalconIde::setResetLine(bool asserted) {
    if (asserted == hardReset_) return;
    hardReset_ = asserted;
    if (asserted) {
        // [B] ATA-1 § 8.1 p. 36 : RESET- assertée, l'unité abandonne tout et pose BSY.
        for (int i = 0; i < kUnits; ++i) {
            // [B] ATA/ATAPI-4 § 6.8.2 : après RESET-, retour au
            // mode précédent, sauf Sleep qui revient en Standby.
            const Unit& u = dev_[i];
            const bool standby = u.power == Power::Standby || u.power == Power::Sleep
                || (u.power == Power::Awake && standbyExpired(u.timer, u.activity, now()));
            powerOnUnit(i);
            if (standby) dev_[i].power = Power::Standby;
        }
        control_ = 0;
        drv_ = 0;
        if (sched_) sched_->cancel(Scheduler::IDE);
    } else {
        for (int i = 0; i < kUnits; ++i)
            if (present(i)) schedule(i, Action::ResetDone, cycles(powerOnResetUs(i)));
    }
    updateIntrq();
}

void FalconIde::signature(int unit, bool keepDev) {
    // [B] ATA-1 § 8.1 p. 36-37 et § 9.7 p. 41-42 : après un reset ou un diagnostic,
    // Error = 01h, Sector Count = Sector Number = 01h, Cylinder = 0000h, Drive/Head = 00h.
    // [D] Hatari ide.c:1120-1141 @ a03cd7c3 (ide_set_signature) n'efface que la tête : il
    // relit A0h, posé par ide_reset. Écart, la norme prime.
    // [B] ATA/ATAPI-4 § 9.1 p. 210 : une unité ATAPI pose Cylinder Low/High = 14h/EBh ;
    // DEVICE RESET garde le bit DEV de Drive/Head (`keepDev`).
    Unit& u = dev_[unit];
    const bool packet = atapi_[size_t(unit)];
    u.count = 0x01; u.sector = 0x01;
    u.cylLo = packet ? 0x14 : 0;
    u.cylHi = packet ? 0xEB : 0;
    u.head = keepDev ? uint8_t(u.head & 0x10) : 0x00;
    u.error = 0x01;
}

uint8_t FalconIde::readyStatus(int unit) const {
    // [B] ATA/ATAPI-4 § 7.15.6.3 p. 50 : le bit 4 (DSC des ATA-1 à 3) dépend de la commande ;
    // pour PACKET c'est SERV (§ 8.21.5), sans objet ici (pas de recouvrement).
    return atapi_[size_t(unit)] ? ST_DRDY : uint8_t(ST_DRDY | ST_DSC);
}

void FalconIde::beginSrst() {
    // [B] ATA-1 § 7.2.6 p. 31 et § 8.1 p. 36 : SRST à 1 → les deux unités posent BSY,
    // tenues en reset ; [B] ATA-3 § 8.2.1 p. 108 : la fin du reset part de la retombée de
    // SRST. Pas d'interruption au terme d'un reset. Drive/Head repart à 00h : maître choisi.
    // [B] ATA-1 § 8.1 p. 36 (b) : « Both drives clear any previously programmed drive
    // parameters » (traduction d'INITIALIZE DRIVE PARAMETERS ; le même § demande à l'hôte de
    // la reposer après tout reset). [B] ATA-1 § 9.23 p. 52 : après un reset logiciel, le mode
    // MULTIPLE revient à « désactivé », sauf si SET FEATURES 66h l'a fait garder. ATA-2 § 7.30
    // p. 53 et ATA-3 § 7.28.8 p. 82 laissent ensuite ce choix au disque ; ATA-1 tranche.
    // [B] SFF-8020i § 6.1 p. 49 : une unité ATAPI pose sa signature sans reset réel. [F] Sa
    // commande en cours est abandonnée. À vérifier sur un lecteur PIO : envoyer SRST
    // entre deux blocs de READ(10), puis relever signature, DRQ et INTRQ au retour.
    drv_ = 0;
    for (int i = 0; i < kUnits; ++i) {
        Unit& u = dev_[i];
        if (!present(i)) continue;
        if (atapi_[size_t(i)]) {
            cd_[i].abortCommand();
        } else {
            if (u.power == Power::Sleep) u.power = Power::Standby;
            if (u.power == Power::WaitStatus) u.power = Power::Awake;
            u.curHeads = u.curSectors = 0;
            if (!u.keepSettings) u.multiple = 0;
        }
        u.status = ST_BSY;
        u.phase = Phase::Idle;
        u.action = Action::None;
        u.due = -1;
        u.irq = false;
    }
    reschedule();
}

void FalconIde::finishReset(int unit) {
    Unit& u = dev_[unit];
    signature(unit, u.command == 0x08);
    // [B] ATA-1 § 9.7 p. 41-42 et table 10, code 01h : « no error detected ». Le maître
    // ajoute 80h si l'esclave présent a échoué : jamais ici.
    // [B] ATA/ATAPI-4 § 9.2.1 o-q p. 211-212, § 9.3.1 k-m p. 216-217, § 9.4 h-k p. 219 : une
    // unité ATAPI efface Status (DRDY reste à 0 jusqu'à PACKET ou IDENTIFY PACKET DEVICE) ;
    // [B] SFF-8020i § 6.1.1 p. 49 : « Status = 00h ».
    u.status = atapi_[size_t(unit)] ? 0x00 : uint8_t(ST_DRDY | ST_DSC);
    u.phase = Phase::Idle;
}

// --- Ordonnancement ------------------------------------------------------------------

void FalconIde::schedule(int unit, Action action, int64_t delay) {
    Unit& u = dev_[unit];
    u.action = action;
    u.due = now() + std::max<int64_t>(1, delay);
    reschedule();
}

void FalconIde::reschedule() {
    if (!sched_) return;
    int64_t next = -1;
    for (const Unit& u : dev_)
        if (u.action != Action::None && (next < 0 || u.due < next)) next = u.due;
    if (next < 0) sched_->cancel(Scheduler::IDE);
    else sched_->schedule(Scheduler::IDE, next);
}

void FalconIde::onEvent() {
    const int64_t due = sched_ ? sched_->firingDue() : now();
    for (int i = 0; i < kUnits; ++i) {
        Unit& u = dev_[i];
        if (u.action == Action::None || u.due > due) continue;
        const Action a = u.action;
        u.action = Action::None;
        u.due = -1;
        switch (a) {
        case Action::ResetDone:
            finishReset(i);
            // [B] ATA-1 § 9.7 p. 41-42 : au terme du diagnostic, le maître « clears BSY, and
            // generates an interrupt ».
            if (u.command == 0x90 && i == 0) u.irq = true;
            // [B] ATA-1 § 9.7 p. 41-42 : « Drive 1 status is obtained by setting the DRV
            // bit » ; § 8.1 p. 36 : Drive/Head = 00h après le diagnostic. Le maître est donc
            // choisi, même si la commande a été écrite avec DRV = 1 (sinon son INTRQ restait
            // masquée et Status lisait l'esclave).
            if (u.command == 0x90) drv_ = 0;
            u.command = 0;
            break;
        case Action::Complete:
            complete(i, u.pendingError);
            break;
        case Action::BlockIn:
            loadBlock(i);
            break;
        case Action::BlockOut:
            // Données attendues : DRQ. [B] ATA-1 § 10.2 p. 57 et § 6.3.10 p. 24 : pas
            // d'interruption avant le premier bloc (WRITE, FORMAT, WRITE BUFFER), une après
            // chaque bloc écrit, dernier compris. [B] ATA-3 § 8.4 fig. 11 p. 113-114 : de
            // même pour WRITE MULTIPLE, que § 4.2.10 n'énumère pas.
            u.status = ST_DRDY | ST_DSC | ST_DRQ;
            u.phase = Phase::DataOut;
            u.pos = 0;
            u.len = uint16_t(u.block * 512u);
            // Le tampon suit len dès que DRQ monte. Agrandi seulement au premier mot reçu,
            // il laissait len > buf.size() entre les deux : un état pris là (WRITE MULTIPLE
            // de plus d'un secteur) était refusé par l'invariant de serialize.
            if (u.buf.size() < u.len) u.buf.resize(u.len);
            break;
        case Action::BlockWritten: {
            bool ok = true;
            if (u.command == 0xE8) {
                std::memcpy(u.sectorBuffer.data(), u.buf.data(), 512);
            } else if (u.command != 0x50) {   // FORMAT TRACK : données jetées
                if (cpuOrder_[size_t(i)]) {
                    std::vector<uint8_t> tmp(u.buf.begin(), u.buf.begin() + std::ptrdiff_t(u.block) * 512);
                    swapWords(tmp.data(), tmp.size());
                    ok = disks_.writeSectors(i, u.lba, u.block, tmp.data());
                } else {
                    ok = disks_.writeSectors(i, u.lba, u.block, u.buf.data());
                }
            }
            if (!ok) {
                // Choix de NeoST : image refusée par l'hôte (lecture seule, disque plein) = erreur
                // non corrigible sur le secteur fautif ; un vrai disque n'a pas ce cas.
                setAddress(i, u.lba);
                u.status = ST_DRDY | ST_ERR;
                u.error = ER_UNC;
                u.phase = Phase::Idle;
                u.irq = true;
                break;
            }
            u.remaining -= u.block;
            u.lba += u.block;
            if (u.command != 0xE8 && u.command != 0x50) {
                setAddress(i, u.lba - 1);
                u.count = uint8_t(u.remaining);
            }
            if (u.remaining) {
                u.block = uint16_t(std::min<uint32_t>(u.remaining, u.command == 0xC5 ? u.multiple : 1));
                u.status = ST_DRDY | ST_DSC | ST_DRQ;
                u.phase = Phase::DataOut;
                u.pos = 0;
                u.len = uint16_t(u.block * 512u);
            } else {
                u.status = ST_DRDY | ST_DSC;
                u.phase = Phase::Idle;
            }
            u.irq = true;
            break;
        }
        case Action::PacketReady:
            // [B] ATA/ATAPI-4 § 8.21.5.1 p. 120 : prêt pour le paquet, C/D = 1, I/O = 0, REL = 0,
            // DRQ = 1, BSY = 0, pas d'INTRQ (mot 0 bits 6-5 = 10b, cf. buildIdentifyPacket). DRDY
            // y est « na » : laissé à 0, § 9.11 fig. 16 p. 235 notant que seuls des lecteurs
            // antérieurs à ATA/ATAPI-4 le posent à ce point. Le champ Tag (bits 7-3) est sans
            // objet : gardé.
            u.count = uint8_t((u.count & 0xF8) | IR_COD);
            u.status = ST_DRQ;
            u.phase = Phase::Packet;
            u.pos = 0;
            u.len = 12;
            break;
        case Action::PacketExec: {
            // [B] ATA/ATAPI-4 § 8.21.6 p. 122 : seulement après
            // le dernier octet, sans exécuter le paquet refusé.
            if (u.pendingError) {
                complete(i, u.pendingError);
                break;
            }
            CdRom& cd = cd_[i];
            cd.execute(u.packet.data(), uint32_t(u.packet.size()));
            u.xfer = 0;
            if (cd.status() == CdRom::kGood && cd.dataLength()) {
                packetChunk(i);
            } else {
                packetComplete(i);
            }
            break;
        }
        case Action::PacketChunk:
            packetChunk(i);
            break;
        case Action::PacketDone:
            if (cd_[i].dataOut()) cd_[i].endDataOut();
            packetComplete(i);
            break;
        case Action::None: break;
        }
    }
    reschedule();
    updateIntrq();
}

void FalconIde::packetChunk(int unit) {
    // [B] ATA/ATAPI-4 § 8.21.4 p. 119 et § 8.21.5.2 p. 120-121 : un bloc DRQ porte au plus la
    // limite de compte (FFFFh vaut FFFEh), pair sauf le dernier ; le compte du bloc est rendu
    // dans Cylinder Low/High, I/O = 1 vers l'hôte, C/D = 0 ; INTRQ à chaque bloc (§ 9.11,
    // fig. 16 p. 237).
    Unit& u = dev_[unit];
    CdRom& cd = cd_[unit];
    const uint32_t left = cd.dataLength() - u.xfer;
    uint32_t limit = u.limit == 0xFFFF ? 0xFFFE : u.limit;
    if (left > limit && (limit & 1)) --limit;
    const uint32_t chunk = std::min(left, limit);
    // [B] SFF-8020i § 5.4 p. 22-23 : arrondir la limite impaire vers le
    // bas pour un bloc intermédiaire. Avec 1 et plusieurs octets restants,
    // aucun mot ne tient. [F] Appliquer alors le refus de la limite nulle
    // (§ 8.21.4) sans lever un DRQ vide. À vérifier sur un lecteur PIO en
    // relevant DRQ, INTRQ et Error pour INQUIRY de deux octets, limite de un.
    if (!chunk) {
        cd.abortCommand();
        complete(unit, ER_ABRT);
        return;
    }
    u.pos = 0;
    u.len = uint16_t(chunk);
    u.cylLo = uint8_t(chunk);
    u.cylHi = uint8_t(chunk >> 8);
    u.count = uint8_t((u.count & 0xF8) | (cd.dataOut() ? 0 : IR_IO));
    u.status = uint8_t(ST_DRDY | ST_DRQ);
    u.phase = cd.dataOut() ? Phase::DataOut : Phase::DataIn;
    u.irq = true;
}

void FalconIde::packetComplete(int unit) {
    // [B] ATA/ATAPI-4 § 8.21.5.5 p. 122 et § 8.21.6 p. 123 : statut final, I/O = C/D = 1,
    // DRDY = 1, INTRQ. En erreur, CHK (bit 0) et Error = clé de sense en bits 7-4, ABRT si
    // « the command code or a command parameter is invalid » (clé ILLEGAL REQUEST).
    // [D] Hatari ide.c:1319-1329 @ a03cd7c3 (ide_atapi_cmd_error) ne pose jamais ABRT.
    Unit& u = dev_[unit];
    const CdRom& cd = cd_[unit];
    const bool check = cd.status() != CdRom::kGood;
    u.error = check ? uint8_t(cd.senseKey() << 4 | (cd.senseKey() == CdRom::kIllegalRequest ? ER_ABRT : 0)) : 0;
    u.status = uint8_t(ST_DRDY | (check ? ST_ERR : 0));
    u.count = uint8_t((u.count & 0xF8) | IR_IO | IR_COD);
    u.phase = Phase::Idle;
    u.pos = u.len = 0;
    u.xfer = 0;
    u.irq = true;
}

// --- Commandes -----------------------------------------------------------------------

void FalconIde::complete(int unit, uint8_t error) {
    Unit& u = dev_[unit];
    u.error = error;
    // [B] ATA/ATAPI-4 § 7.15.6.2 p. 49-50 : une unité ATAPI pose DRDY avant la fin de toute
    // commande autre que DEVICE RESET et EXECUTE DEVICE DIAGNOSTIC, refusées comprises.
    u.status = uint8_t(readyStatus(unit) | (error ? ST_ERR : 0));
    // [B] ATA-1 § 10.1.2 p. 57 : une commande PIO data-in avortée lève DRQ avec INTRQ,
    // « Although DRQ=1, there is no data to be transferred » ; DRQ retombe à la lecture de
    // Status. [D] Hatari ide.c:1143-1147 @ 36a8acf0 (ide_abort_command) ne pose pas DRQ : écart, la norme prime.
    // [F] Pas pour le refus à signature d'une unité ATAPI (IDENTIFY DEVICE, READ SECTOR(S),
    // ATA/ATAPI-4 § 8.12.5.2 et § 8.27.5.2). À mesurer sur un CD PIO : lire le bit DRQ
    // dans Alt Status après INTRQ, avant l'acquittement par Status pour ECh et 20h.
    const uint8_t c = u.command;
    // [B] ATA/ATAPI-4 § 8.21.6 p. 122-123. En cas de refus du mode
    // de transfert, REL tombe et I/O et C/D montent comme dans packetComplete.
    if (error && c == 0xA0 && atapi_[size_t(unit)])
        u.count = uint8_t((u.count & 0xF8) | IR_IO | IR_COD);
    u.drqUntilStatus = error && !atapi_[size_t(unit)]
                       && (c == 0x20 || c == 0x21 || c == 0xC4 || c == 0xEC || c == 0xE4);
    if (u.drqUntilStatus) u.status |= ST_DRQ;
    u.phase = Phase::Idle;
    u.irq = true;
    // [B] ATA/ATAPI-4 § 8.40.8 : SLEEP attend encore la lecture de Status.
    if (!error && (c == 0xE6 || c == 0x99)) u.power = Power::WaitStatus;
    u.pendingError = 0;
}

void FalconIde::abort(int unit, uint8_t error) {
    // [B] ATA-1 § 7.2.9 p. 32-33 : ABRT « aborted due to a drive status error … or because
    // the command code is invalid » ; § 9.13 p. 48 : ERR posé, BSY effacé, INTRQ.
    Unit& u = dev_[unit];
    u.pendingError = error;
    u.phase = Phase::Busy;
    schedule(unit, Action::Complete, cycles(kCommandUs));
}

void FalconIde::defaultGeometry(int unit, uint16_t& cyls, uint8_t& heads, uint8_t& sectors) const {
    // Choix de NeoST, traduction par défaut d'une image brute : 16 têtes et 63 secteurs (plafond des
    // champs CHS d'ATA-1, § 7.2.8 et § 7.2.12), cylindres tronqués ; le reste n'est
    // atteint qu'en LBA. Les petites images descendent jusqu'à 1 tête. [B] ATA/ATAPI-4 § 6.2.1
    // p. 20 : mots 3 et 6 entre 1 et 16 têtes, 1 et 63 secteurs ; en deçà du plafond, le choix
    // du disque est libre.
    const uint32_t total = disks_.sectorCount(unit);
    sectors = uint8_t(std::min<uint32_t>(63, std::max<uint32_t>(1, total)));
    heads = uint8_t(std::min<uint32_t>(16, std::max<uint32_t>(1, total / sectors)));
    cyls = uint16_t(std::min<uint32_t>(16383, total / (uint32_t(heads) * sectors)));
}

void FalconIde::currentGeometry(int unit, uint16_t& cyls, uint8_t& heads, uint8_t& sectors) const {
    const Unit& u = dev_[unit];
    if (!u.curHeads || !u.curSectors) { defaultGeometry(unit, cyls, heads, sectors); return; }
    heads = u.curHeads;
    sectors = u.curSectors;
    cyls = uint16_t(std::min<uint32_t>(65535, disks_.sectorCount(unit) / (uint32_t(heads) * sectors)));
}

bool FalconIde::target(int unit, uint32_t& lba, uint32_t& count, bool wholeRange) {
    const Unit& u = dev_[unit];
    // [B] ATA-1 § 7.2.11 p. 33 : Sector Count à 0 demande 256 secteurs.
    count = u.count ? u.count : 256;
    if (u.head & HEAD_LBA) {
        // [B] ATA-1 § 7.2.8 p. 32, § 7.2.3-7.2.4 p. 30, § 7.2.12 p. 33 : en LBA, Drive/Head
        // bits 3-0 = LBA 27-24, Cylinder High = 23-16, Cylinder Low = 15-8, Sector = 7-0.
        // § 7.1.2 p. 28 : LBA = (cylindre × têtes + tête) × secteurs + secteur − 1.
        lba = uint32_t(u.head & 0x0F) << 24 | uint32_t(u.cylHi) << 16 | uint32_t(u.cylLo) << 8 | u.sector;
    } else {
        uint16_t cyls; uint8_t heads, sectors;
        currentGeometry(unit, cyls, heads, sectors);
        const uint32_t cyl = uint32_t(u.cylHi) << 8 | u.cylLo, head = u.head & 0x0F;
        if (u.sector == 0 || u.sector > sectors || head >= heads || cyl >= cyls) return false;
        lba = (cyl * heads + head) * sectors + u.sector - 1u;
    }
    const uint32_t total = disks_.sectorCount(unit);
    return lba < total && (!wholeRange || count <= total - lba);
}

void FalconIde::setAddress(int unit, uint32_t lba) {
    // Registres d'adresse après un transfert : le dernier secteur traité.
    Unit& u = dev_[unit];
    if (u.head & HEAD_LBA) {
        u.sector = uint8_t(lba);
        u.cylLo = uint8_t(lba >> 8);
        u.cylHi = uint8_t(lba >> 16);
        u.head = uint8_t((u.head & 0xF0) | ((lba >> 24) & 0x0F));
        return;
    }
    uint16_t cyls; uint8_t heads, sectors;
    currentGeometry(unit, cyls, heads, sectors);
    const uint32_t cyl = lba / (uint32_t(heads) * sectors), rest = lba % (uint32_t(heads) * sectors);
    u.sector = uint8_t(rest % sectors + 1);
    u.head = uint8_t((u.head & 0xF0) | (rest / sectors));
    u.cylLo = uint8_t(cyl);
    u.cylHi = uint8_t(cyl >> 8);
}

void FalconIde::buildIdentify(int unit) {
    // [B] ATA-1 § 9.9 table 11 p. 44-45 et § 9.9.1-9.9.20 p. 45-47. Les valeurs sont
    // celles d'un disque virtuel [F]. À vérifier sur un disque de Falcon : comparer
    // les mots 20-22 d'IDENTIFY (tampon et ECC). Les chaînes sont inventées. Mots
    // 57-58 = 54 × 55 × 56 (§ 9.9.16) ; 60-61 = capacité LBA, indépendante de la traduction.
    Unit& u = dev_[unit];
    std::vector<uint8_t>& b = u.buf;
    b.assign(512, 0);
    uint16_t cyls; uint8_t heads, sectors;
    defaultGeometry(unit, cyls, heads, sectors);
    const uint32_t total = disks_.sectorCount(unit);
    putWord(b, 0, 0x0040);                       // disque fixe
    putWord(b, 1, cyls);                         // traduction par défaut
    putWord(b, 3, heads);
    putWord(b, 4, uint16_t(512u * sectors));     // octets non formatés par piste (obsolète)
    putWord(b, 5, 512);                          // octets non formatés par secteur
    putWord(b, 6, sectors);
    putString(b, 10, 10, unit ? "NEOST-IDE-1" : "NEOST-IDE-0");   // numéro de série
    putWord(b, 20, 0x0003);                      // tampon double accès, cache
    putWord(b, 21, 16);                          // taille du tampon, en secteurs
    putWord(b, 22, 4);                           // octets d'ECC des READ/WRITE LONG
    putString(b, 23, 4, "1.0");                  // révision du micrologiciel
    putString(b, 27, 20, "NeoST IDE disk");      // modèle
    putWord(b, 47, uint16_t(0x8000 | kMaxMultiple));   // READ/WRITE MULTIPLE
    putWord(b, 48, 0);                           // pas de transfert 32 bits
    // [B] ATA/ATAPI-4 § 8.12.23 : délais normalisés et LBA, sans DMA.
    putWord(b, 49, 0x2200);
    putWord(b, 51, 0x0200);                      // mode PIO 2
    putWord(b, 53, 0x0001);                      // mots 54-58 valides
    uint16_t ccyl; uint8_t chead, csect;
    currentGeometry(unit, ccyl, chead, csect);
    const uint32_t chs = uint32_t(ccyl) * chead * csect;
    putWord(b, 54, ccyl);
    putWord(b, 55, chead);
    putWord(b, 56, csect);
    putWord(b, 57, uint16_t(chs));
    putWord(b, 58, uint16_t(chs >> 16));
    putWord(b, 59, uint16_t(u.multiple ? 0x0100 | u.multiple : 0));
    // [B] ATA-1 § 7.2.8 p. 32 et § 7.2.3-7.2.4 : l'adresse LBA tient sur 28 bits ; une image
    // plus grande n'annonce que ce qu'elle peut adresser.
    const uint32_t lbaTotal = std::min<uint32_t>(total, 0x0FFFFFFFu);
    putWord(b, 60, uint16_t(lbaTotal));          // secteurs adressables en LBA
    putWord(b, 61, uint16_t(lbaTotal >> 16));
}

void FalconIde::loadBlock(int unit) {
    Unit& u = dev_[unit];
    u.pos = 0;
    if (u.command == 0xEC) {
        buildIdentify(unit);
        u.len = 512;
    } else if (u.command == 0xA1) {
        buildIdentifyPacket(unit);
        u.len = 512;
    } else if (u.command == 0xE4) {
        u.buf.assign(u.sectorBuffer.begin(), u.sectorBuffer.end());
        u.len = 512;
    } else {
        u.buf.resize(std::size_t(u.block) * 512u);
        const bool read = disks_.readSectors(unit, u.lba, u.block, u.buf.data());
        if (read && cpuOrder_[size_t(unit)]) swapWords(u.buf.data(), std::size_t(u.block) * 512u);
        if (!read) {
            setAddress(unit, u.lba);
            complete(unit, ER_UNC);
            return;
        }
        u.len = uint16_t(u.block * 512u);
        setAddress(unit, u.lba + u.block - 1);
        u.count = uint8_t(u.remaining - u.block);
    }
    // [B] ATA-1 § 10.1 p. 56 et § 9.17 p. 49 : DRQ puis INTRQ pour chaque secteur (bloc en
    // MULTIPLE) prêt, le premier compris. [B] ATA/ATAPI-4 § 8.13.8 p. 94 : de même pour
    // IDENTIFY PACKET DEVICE, qui pose DRDY (§ 7.15.6.2).
    u.status = uint8_t(readyStatus(unit) | ST_DRQ);
    u.phase = Phase::DataIn;
    u.irq = true;
}

void FalconIde::buildIdentifyPacket(int unit) {
    // [B] ATA/ATAPI-4 § 8.13, table 13 p. 95-98 et § 8.13.9-8.13.43 p. 99-102. Mot 0 : ATAPI
    // (10b), jeu de commandes 05h (CD-ROM, § 8.13.9), support amovible, DRQ du paquet en 50 µs
    // au plus (10b), paquets de 12 octets : 85C0h. Pas de DMA ni d'IORDY (DMARQ, DMACK- et
    // IORDY non câblés, schéma rév. A feuille 4). [F] Mode PIO 2 à vérifier sur un
    // lecteur d'époque par le mot 51 d'IDENTIFY PACKET DEVICE. Identité fictive.
    std::vector<uint8_t>& b = dev_[unit].buf;
    b.assign(512, 0);
    putWord(b, 0, 0x85C0);
    putString(b, 10, 10, unit ? "NEOST-CD-1" : "NEOST-CD-0");   // numéro de série
    putString(b, 23, 4, "1.0");                  // révision du micrologiciel
    putString(b, 27, 20, "NeoST CD-ROM");        // modèle
    putWord(b, 49, 0x0200);                      // LBA ; ni DMA ni IORDY
    putWord(b, 51, 0x0200);                      // mode PIO 2
    // Mot 80 : ATA/ATAPI-4 (bit 4), la norme suivie ; mots 82-87 (§ 8.13.36-37 et 8.12.45-46) : NOP
    // (bit 14), DEVICE RESET (bit 9), jeu PACKET (bit 4) ; bits 14 des mots 83, 84 et 87 à 1.
    putWord(b, 80, 0x0010);
    putWord(b, 82, 0x4210);
    putWord(b, 83, 0x4000);
    putWord(b, 84, 0x4000);
    putWord(b, 85, 0x4210);
    putWord(b, 87, 0x4000);
}

void FalconIde::startPacketCommand(int unit, uint8_t cmd) {
    // [B] ATA/ATAPI-4 § 6.3.2 p. 24 : commandes d'une unité PACKET ; les autres (READ
    // MULTIPLE, SEEK, INITIALIZE DEVICE PARAMETERS, WRITE…) y sont interdites → ABRT.
    Unit& u = dev_[unit];
    switch (cmd) {
    case 0xA0:                                     // PACKET
        // [B] § 8.21.4 p. 119 et § 8.13.16 : le mot 49 n'annonce
        // ni DMA ni recouvrement. Mémoriser le refus jusqu'à PacketExec.
        if (u.feature & 0x03) u.pendingError = ER_ABRT;
        u.limit = uint16_t(u.cylHi << 8 | u.cylLo);
        u.xfer = 0;
        schedule(unit, Action::PacketReady, cycles(kPacketUs));
        break;
    case 0xA1:                                     // IDENTIFY PACKET DEVICE
        u.remaining = 1; u.block = 1;
        schedule(unit, Action::BlockIn, cycles(kCommandUs));
        break;
    case 0x08:                                     // DEVICE RESET
        // [B] § 8.7 p. 67-68 et § 9.4 p. 219 : commande abandonnée, BSY, signature (bit DEV
        // gardé), DRDY à 0, sans INTRQ ni retour aux réglages par défaut (pas d'unit
        // attention). [F] Durée d'un reset logiciel, à mesurer sur P6 entre DIOW-
        // de 08h et la première lecture sans BSY avec la signature 14h/EBh.
        cd_[unit].abortCommand();
        schedule(unit, Action::ResetDone, cycles(kResetUs));
        break;
    case 0xEC:                                     // IDENTIFY DEVICE
    case 0x20: case 0x21:                          // READ SECTOR(S)
        // [B] § 6.5.1 p. 25, § 8.12.5.2 p. 78, § 8.27.5.2 p. 139 : refusées (ABRT) avec la
        // signature ATAPI dans les registres, ce qui fait reconnaître le lecteur.
        u.count = 0x01; u.sector = 0x01; u.cylLo = 0x14; u.cylHi = 0xEB;
        abort(unit, ER_ABRT);
        break;
    case 0xEF:                                     // SET FEATURES (obligatoire, § 6.3.2)
        // [B] ATA/ATAPI-4 § 8.37.2, .6 et .8, p. 161-163, table 19.
        // Le mot 82 d’IDENTIFY PACKET (table 13) n’annonce ni cache d’écriture
        // ni lecture anticipée. Refuser aussi leur désactivation (82h et 55h).
        switch (u.feature) {
        case 0x03: case 0x66: case 0xCC:
            schedule(unit, Action::Complete, cycles(kCommandUs));
            break;
        default: abort(unit, ER_ABRT); break;
        }
        break;
    // [B] ATA/ATAPI-4 § 6.8 p. 27 et table 13, mot 82 bit 3 à zéro.
    // Le lecteur gère le moteur par le paquet START STOP UNIT. Les commandes
    // d’énergie ATA tombent dans le refus commun (§ 8.6.6, 8.14.6, 8.15.6,
    // 8.40.6, 8.42.6 et 8.43.6, p. 66, 104, 107, 172, 192 et 194).
    default:
        // NOP (00h) compris : [B] § 8.20.5-8.20.6 p. 117, toujours refusée.
        abort(unit, ER_ABRT);
        break;
    }
}

void FalconIde::startCommand(int unit, uint8_t cmd) {
    Unit& u = dev_[unit];
    // [B] ATA-1 § 6.3.10 p. 24 : l'écriture du registre Command efface l'interruption en
    // attente ; § 7.2.13 p. 33 : BSY posé dans les 400 ns.
    if (u.power == Power::Sleep || u.power == Power::WaitStatus) return;
    ++commands_;
    u.irq = false;
    u.command = cmd;
    u.pendingError = 0;
    u.drqUntilStatus = false;
    u.phase = Phase::Busy;
    u.status = ST_BSY;
    // SET FEATURES, choix du mode commun au disque et au CD. [B] ATA-2
    // § 7.29 p. 52-53 et ATA/ATAPI-4 § 8.37.6, .10 p. 161, 163-164, table 20.
    // Les deux IDENTIFY annoncent PIO 2, sans DMA ni désactivation d’IORDY
    // (mot 49, bits 8 et 10). Le mode 01h exige cette dernière capacité.
    // Accepter le défaut et PIO 0 à 2. À partir de PIO 3, IORDY est requis.
    if (cmd == 0xEF && u.feature == 0x03 && u.count != 0 &&
        (u.count < 0x08 || u.count > 0x0A)) {
        abort(unit, ER_ABRT);
        updateIntrq();
        return;
    }
    if (atapi_[size_t(unit)] && cmd != 0x90) {
        startPacketCommand(unit, cmd);
        updateIntrq();
        return;
    }
    // [B] ATA/ATAPI-4 § 6.8.2-6 et § 8.6.8 : aucune IRQ à
    // l'expiration. Évaluer le délai au prochain accès suffit. CHECK
    // POWER MODE ne relance pas le compteur. Les accès au support
    // réveillent le disque, contrairement aux lectures de son tampon.
    const int64_t t = now();
    if (u.power == Power::Awake && standbyExpired(u.timer, u.activity, t))
        u.power = Power::Standby;
    if (cmd != 0xE5 && cmd != 0x98 && u.timer) u.activity = t;
    uint32_t lba = 0, count = 0;
    switch (cmd) {
    case 0x20: case 0x21:                          // READ SECTOR(S)
    case 0xC4:                                     // READ MULTIPLE
        if (cmd == 0xC4 && !u.multiple) { abort(unit, ER_ABRT); break; }
        if (!target(unit, lba, count)) { abort(unit, ER_IDNF); break; }
        u.power = Power::Awake;
        u.lba = lba; u.remaining = count;
        u.block = uint16_t(std::min<uint32_t>(count, cmd == 0xC4 ? u.multiple : 1));
        schedule(unit, Action::BlockIn, cycles(kBlockUs));
        break;
    case 0x30: case 0x31:                          // WRITE SECTOR(S)
    case 0x3C:                                     // WRITE VERIFY (optionnelle)
    case 0xC5:                                     // WRITE MULTIPLE
        if (cmd == 0xC5 && !u.multiple) { abort(unit, ER_ABRT); break; }
        if (!target(unit, lba, count)) { abort(unit, ER_IDNF); break; }
        u.power = Power::Awake;
        u.lba = lba; u.remaining = count;
        u.block = uint16_t(std::min<uint32_t>(count, cmd == 0xC5 ? u.multiple : 1));
        schedule(unit, Action::BlockOut, cycles(kCommandUs));
        break;
    case 0x40: case 0x41:                          // READ VERIFY SECTOR(S)
        if (!target(unit, lba, count)) { abort(unit, ER_IDNF); break; }
        u.power = Power::Awake;
        setAddress(unit, lba + count - 1);
        u.count = 0;
        schedule(unit, Action::Complete, cycles(kBlockUs));
        break;
    case 0x50:                                     // FORMAT TRACK : un secteur de données
        u.lba = 0; u.remaining = 1; u.block = 1;
        schedule(unit, Action::BlockOut, cycles(kCommandUs));
        break;
    case 0x90:                                     // EXECUTE DRIVE DIAGNOSTIC
        // [B] ATA-1 § 7.1.2 p. 28 et § 9.7 : exécutée par les deux unités quel que soit DRV.
        for (int i = 0; i < kUnits; ++i) {
            if (!present(i)) continue;
            Unit& d = dev_[i];
            if (d.power == Power::Sleep || d.power == Power::WaitStatus) continue;
            d.irq = false;
            d.command = 0x90;
            d.phase = Phase::Busy;
            d.status = ST_BSY;
            schedule(i, Action::ResetDone, cycles(kCommandUs));
        }
        break;
    case 0x91: {                                   // INITIALIZE DRIVE PARAMETERS
        // [B] ATA-1 § 9.12 p. 48 : Sector Count = secteurs par piste, Drive/Head bits 3-0 =
        // têtes − 1 ; [B] ATA-3 § 6.2 p. 29 : l'unité en déduit les cylindres. [B]
        // ATA/ATAPI-4 § 6.2.1 p. 20 : 1 à 255 secteurs par piste, 0 est donc invalide ; § 8.16.6
        // p. 109 : ABRT si la traduction n'est pas prise en charge. ≠ ATA-1 tableau 8 p. 38,
        // qui n'attribue pas d'ABRT à cette commande.
        if (!u.count) { abort(unit, ER_ABRT); break; }
        u.curSectors = u.count;
        u.curHeads = uint8_t((u.head & 0x0F) + 1);
        schedule(unit, Action::Complete, cycles(kCommandUs));
        break;
    }
    case 0xC6:                                     // SET MULTIPLE MODE
        // [B] ATA-1 § 9.23 p. 52 : taille non prise en charge → ABRT et MULTIPLE désactivé ;
        // 0 le désactive. [B] ATA-3 § 7.29 p. 84 : 2, 4, … 128 ; ici les puissances de deux
        // jusqu'au mot 47. ATA-1, même § : 2, 4, 8 et 16 dus avec un tampon de 8 Kio, « may also
        // support other block sizes » : 1 est donc permis, sans être exigé.
        if (u.count && (u.count > kMaxMultiple || (u.count & (u.count - 1)))) { u.multiple = 0; abort(unit, ER_ABRT); break; }
        u.multiple = u.count;
        schedule(unit, Action::Complete, cycles(kCommandUs));
        break;
    case 0xEC:                                     // IDENTIFY DRIVE
    case 0xE4:                                     // READ BUFFER
        u.remaining = 1; u.block = 1;
        schedule(unit, Action::BlockIn, cycles(kCommandUs));
        break;
    case 0xE8:                                     // WRITE BUFFER
        u.remaining = 1; u.block = 1;
        schedule(unit, Action::BlockOut, cycles(kCommandUs));
        break;
    // [B] ATA-1 § 9.10-11 et 9.24-26 : seules les variantes
    // non immédiates programment le délai. Pas de délai de rotation simulé.
    case 0xE2: case 0x96:                          // STANDBY
    case 0xE3: case 0x97:                          // IDLE
        if (u.count == 0xFE) { abort(unit, ER_ABRT); break; }
        u.timer = u.count;
        u.activity = u.timer ? t : 0;
        [[fallthrough]];
    case 0xE0: case 0x94:                          // STANDBY IMMEDIATE
    case 0xE1: case 0x95:                          // IDLE IMMEDIATE
        u.power = (cmd & 1) ? Power::Awake : Power::Standby;
        schedule(unit, Action::Complete, cycles(kCommandUs));
        break;
    case 0xE6: case 0x99:                          // SLEEP
        schedule(unit, Action::Complete, cycles(kCommandUs));
        break;
    case 0xE5: case 0x98:                          // CHECK POWER MODE
        u.count = u.power == Power::Standby ? 0 : 0xFF;
        schedule(unit, Action::Complete, cycles(kCommandUs));
        break;
    case 0xEF:                                     // SET FEATURES
        // [B] ATA-1 § 9.22 table 12 p. 51-52 : sous-commandes définies acceptées
        // après validation de 03h (ci-dessus). [F] Pas de différence de débit entre
        // PIO 0, 1 et 2, à mesurer sur Falcon au connecteur P6 entre deux DIOR-.
        // [B] ATA/ATAPI-4 § 8.37.6 p. 161 : sous-commande inconnue → ABRT.
        switch (u.feature) {
        case 0x01: case 0x02: case 0x03: case 0x33: case 0x44: case 0x54: case 0x55: case 0x66:
        case 0x77: case 0x81: case 0x82: case 0x88: case 0x99: case 0xAA: case 0xAB: case 0xBB:
        case 0xCC:
            // [B] ATA-1 § 9.22 p. 51 : 66h garde au reset logiciel les réglages modifiés
            // depuis la mise sous tension, CCh rétablit le retour aux valeurs d'usine ; § 9.23
            // p. 52 l'applique au mode MULTIPLE (cf. beginSrst).
            if (u.feature == 0x66) u.keepSettings = true;
            if (u.feature == 0xCC) u.keepSettings = false;
            schedule(unit, Action::Complete, cycles(kCommandUs));
            break;
        default: abort(unit, ER_ABRT); break;
        }
        break;
    default:
        if ((cmd & 0xF0) == 0x10 || (cmd & 0xF0) == 0x70) {   // RECALIBRATE, SEEK
            // [B] ATA-1 § 9.21 p. 51 : SEEK ne vise qu'une adresse ; le Sector Count résiduel
            // (0 = 256) n'y entre pas. Seule l'adresse doit exister.
            if ((cmd & 0xF0) == 0x70 && !target(unit, lba, count, /*wholeRange=*/false)) {
                abort(unit, ER_IDNF);
                break;
            }
            u.power = Power::Awake;
            schedule(unit, Action::Complete, cycles(kCommandUs));
            break;
        }
        // Tout le reste (READ/WRITE LONG, commandes ATAPI, LBA48, FLUSH CACHE, NOP…) :
        // [B] ATA-1 § 9.13 p. 48 : commande non reconnue → ABRT. [D] Hatari accepte LBA48,
        // FLUSH CACHE et ATAPI (ide.c:2140-2340 @ a03cd7c3), postérieurs à l'ATA-1.
        abort(unit, ER_ABRT);
        break;
    }
    updateIntrq();
}

// --- Données -------------------------------------------------------------------------

uint16_t FalconIde::readData() {
    const int r = responder();
    if (r < 0 || r != selectedIndex()) return 0xFFFF;
    Unit& u = dev_[r];
    if (atapi_[size_t(r)] && u.command == 0xA0) {
        // Données d'une commande PACKET, tirées du lecteur. [B] ATA/ATAPI-4 § 8.21.5.2 p. 121
        // (5) : un bloc impair finit par un octet utile sur DD7-0, DD15-8 indéfini.
        // [F] 00h à vérifier sur un CD PIO en capturant DD15-8 au dernier
        // DIOR- d'INQUIRY de 35 octets, en faisant varier le mot précédent.
        if (u.phase != Phase::DataIn || u.pos >= u.len) return 0xFFFF;
        CdRom& cd = cd_[r];
        const uint32_t at = u.xfer + u.pos;
        const uint16_t v = uint16_t(cd.dataIn(at) | (u.pos + 1u < u.len ? cd.dataIn(at + 1) << 8 : 0));
        u.pos = uint16_t(std::min<uint32_t>(u.pos + 2u, u.len));
        if (u.pos >= u.len) {
            // [B] § 9.11, fig. 16 (E) p. 238 : BSY, DRQ retombe, puis bloc suivant ou statut.
            u.xfer += u.len;
            u.pos = u.len = 0;
            u.status = ST_BSY;
            u.phase = Phase::Busy;
            if (u.xfer < cd.dataLength()) schedule(r, Action::PacketChunk, cycles(kBlockUs));
            else schedule(r, Action::PacketDone, cycles(kCommandUs));
        }
        return v;
    }
    if (u.phase != Phase::DataIn || u.pos >= u.len || std::size_t(u.pos) + 1 >= u.buf.size()) return 0xFFFF;
    const uint16_t v = uint16_t(u.buf[u.pos] | u.buf[u.pos + 1u] << 8);
    u.pos = uint16_t(u.pos + 2);
    if (u.pos >= u.len) {
        u.remaining -= u.block;
        u.lba += u.block;
        if (u.remaining && u.command != 0xEC && u.command != 0xE4) {
            u.block = uint16_t(std::min<uint32_t>(u.remaining, u.command == 0xC4 ? u.multiple : 1));
            u.status = ST_BSY | ST_DSC;
            u.phase = Phase::Busy;
            schedule(r, Action::BlockIn, cycles(kBlockUs));
        } else {
            // [B] ATA-1 § 10.1 p. 56 : pas d'interruption après le dernier secteur lu ; ATA-3
            // § 5.2.13 p. 27 : DRQ retombe sans que BSY soit posé.
            u.status = readyStatus(r);
            u.phase = Phase::Idle;
        }
    }
    return v;
}

void FalconIde::writeData(uint16_t v) {
    const int r = responder();
    if (r < 0 || r != selectedIndex()) return;
    Unit& u = dev_[r];
    if (atapi_[size_t(r)] && u.phase == Phase::Packet) {
        // [B] ATA/ATAPI-4 § 6.5.3 p. 25 : au dernier mot du paquet, BSY à 1 et DRQ à 0. Octet
        // 2k du paquet sur DD7-0 (ordre des données ATA, § 8.13.8 p. 94).
        if (u.pos >= u.len) return;
        u.packet[u.pos] = uint8_t(v);
        u.packet[u.pos + 1u] = uint8_t(v >> 8);
        u.pos = uint16_t(u.pos + 2);
        if (u.pos >= u.len) {
            u.status = ST_BSY;
            u.phase = Phase::Busy;
            schedule(r, Action::PacketExec, cycles(kCommandUs));
        }
        return;
    }
    if (atapi_[size_t(r)] && u.command == 0xA0) {
        if (u.phase != Phase::DataOut || u.pos >= u.len) return;
        CdRom& cd = cd_[r];
        const uint32_t at = u.xfer + u.pos;
        cd.dataOutByte(at, uint8_t(v));
        if (u.pos + 1u < u.len) cd.dataOutByte(at + 1, uint8_t(v >> 8));
        u.pos = uint16_t(std::min<uint32_t>(u.pos + 2u, u.len));
        if (u.pos >= u.len) {
            u.xfer += u.len;
            u.pos = u.len = 0;
            u.status = ST_BSY;
            u.phase = Phase::Busy;
            if (u.xfer < cd.dataLength()) schedule(r, Action::PacketChunk, cycles(kBlockUs));
            else schedule(r, Action::PacketDone, cycles(kCommandUs));
        }
        return;
    }
    if (u.phase != Phase::DataOut || u.pos >= u.len) return;
    if (u.buf.size() < u.len) u.buf.resize(u.len);
    // Même garde que readData : un état forgé à len impair écrivait un octet après le tampon.
    if (std::size_t(u.pos) + 1 >= u.buf.size()) return;
    u.buf[u.pos] = uint8_t(v);
    u.buf[u.pos + 1u] = uint8_t(v >> 8);
    u.pos = uint16_t(u.pos + 2);
    if (u.pos >= u.len) {
        u.status = ST_BSY | ST_DSC;
        u.phase = Phase::Busy;
        schedule(r, Action::BlockWritten, cycles(kBlockUs));
    }
}

// --- Registres -----------------------------------------------------------------------

int FalconIde::responder() const {
    const int sel = selectedIndex();
    if (present(sel)) return dev_[sel].power == Power::Sleep ? -1 : sel;
    // [B] ATA-1 § 6.3.13 p. 25 et § 7.2.13 note 6 p. 34 : sans esclave, le maître met le
    // Status de l'unité 1 à 00h ; ATA-1 n'en dit pas plus. [B] ATA-2 § 8.7 p. 70-71 et
    // ATA-3 § 8.7.1 p. 120-121, méthode 1 (recommandée) : écritures prises par le maître,
    // registre Command ignoré, lectures servies par le maître sauf Status/Alt Status = 00h.
    if (sel == 1 && present(0) && dev_[0].power != Power::Sleep) return 0;
    return -1;
}

bool FalconIde::intrq() const {
    // [B] ATA-1 § 6.3.10 p. 24 : INTRQ pilotée par l'unité choisie seulement, à haute
    // impédance quand nIEN = 1 ou l'unité non choisie (l'interruption reste en attente) ;
    // la résistance de rappel du connecteur (schéma feuille 4) la tient alors inactive.
    if (hardReset_ || (control_ & CTL_NIEN)) return false;
    const int sel = selectedIndex();
    return present(sel) && dev_[sel].irq;
}

void FalconIde::updateIntrq() {
    const bool line = intrq();
    if (line == lastIntrq_) return;
    lastIntrq_ = line;
    if (intrqSink_) intrqSink_(line);
}

uint16_t FalconIde::readCycle(bool cs1, int da) {
    const int r = responder();
    if (r < 0) {
        // [D] Hatari ide.c:2380-2440 @ a03cd7c3 : sans aucune unité, registres lus 00h.
        // [F] Bus flottant sur le vrai Falcon : 56 Ω en série ([B] schéma rév. A f. 4 et rév. L f. 5, SG
        // p. PDF 159) et, côté DATA0-15, des rappels de 10 kΩ au +5 V (rév. L f. 2, SG p. PDF 156). Avec une
        // centaine de pF, ils montent en 1 µs environ, plus que le cycle de 250 ns : la valeur dépend aussi du
        // cycle précédent. [D] Le COMBEL acquitte la lecture même sans disque (docs/COMBEL_NETLIST.md @ v0.1). [B] ATA-3 tableau 4, note 3, p. 8 :
        // rappel de DD7 à la masse seulement recommandé à l'hôte, pour que BSY se lise à 0.
        // [C] Diagnostic d'Atari (techpubs WP/SPARROW/DIAGS/RWH_AT.S, _slave) : DRDY à 0 = absent.
        // Tranché par : une lecture de $F0001D sur un Falcon sans disque.
        return da == 0 && !cs1 ? 0xFFFF : 0x0000;
    }
    Unit& u = dev_[r];
    const bool forAbsent = r != selectedIndex();
    if (cs1) {
        if (da == 6) return uint16_t(0xFF00 | (forAbsent ? 0 : u.status));   // Alternate Status
        if (da == 7) {
            // [B] ATA-1 § 7.2.7 p. 31 (Drive Address) : bit 7 haute impédance, nWTG (6),
            // nHS3-0 (5-2) tête choisie inversée, nDS1/nDS0 (1-0) unité choisie active basse.
            const int sel = selectedIndex();
            return uint16_t(0xFF00 | 0x80 | 0x40 | ((~u.head & 0x0F) << 2)
                            | (sel == 1 ? 0x01 : 0x02));
        }
        // [B] ATA-1 § 7.2, tableau 6, p. 29 : CS3FX- avec DA2-0 = 0xx ou 10x, « Data bus high
        // imped » : personne ne pilote. [F] $FFFF à mesurer sur Falcon
        // en lisant $F00020 après un mot $0000 puis $FFFF sur le port de données.
        return 0xFFFF;
    }
    if (da == 0) return readData();
    if (da == 7) {
        if (forAbsent) return 0xFF00;
        const uint8_t s = u.status;
        // [B] ATA-1 § 7.2.13 p. 33 et § 7.2.1 p. 30 : lire Status (et non Alternate Status)
        // acquitte INTRQ. § 10.1.2 p. 57 : une lecture avortée montre DRQ jusque-là.
        u.irq = false;
        if (u.power == Power::WaitStatus) u.power = Power::Sleep;
        if (u.drqUntilStatus) { u.drqUntilStatus = false; u.status &= uint8_t(~ST_DRQ); }
        updateIntrq();
        return uint16_t(0xFF00 | s);
    }
    // [B] ATA-1 § 7.2.13 p. 33 : BSY à 1, la lecture de tout registre de commande rend Status.
    if (u.status & ST_BSY) return uint16_t(0xFF00 | u.status);
    uint8_t v = 0;
    switch (da) {
    case 1: v = u.error; break;
    case 2: v = u.count; break;
    case 3: v = u.sector; break;
    case 4: v = u.cylLo; break;
    case 5: v = u.cylHi; break;
    case 6: v = u.head; break;
    default: break;
    }
    return uint16_t(0xFF00 | v);
}

void FalconIde::writeCycle(bool cs1, int da, uint16_t v) {
    const uint8_t b = uint8_t(v);
    if (cs1) {
        if (da != 6) return;
        // Device Control, reçu par les deux unités.
        const bool was = control_ & CTL_SRST;
        control_ = b;
        if (hardReset_) { control_ = 0; return; }
        if (!was && (b & CTL_SRST)) beginSrst();
        else if (was && !(b & CTL_SRST)) {
            for (int i = 0; i < kUnits; ++i)
                if (present(i)) { dev_[i].command = 0; schedule(i, Action::ResetDone, cycles(kResetUs)); }
        }
        updateIntrq();
        return;
    }
    if (da == 0) { writeData(v); return; }
    if (hardReset_ || (control_ & CTL_SRST)) return;
    if (da == 7) {
        const int sel = selectedIndex();
        if (present(sel)) {
            // [B] ATA/ATAPI-4 § 7.4.3 p. 41 et § 8.7.7 p. 68 : DEVICE RESET est acceptée même
            // BSY ou DRQ à 1 (lecteur ATAPI bloqué en pleine commande).
            if (!(dev_[sel].status & ST_BSY) || (atapi_[size_t(sel)] && b == 0x08)) startCommand(sel, b);
        } else if (b == 0x90 && present(0)) {
            // L'esclave absent ne reçoit rien ; seul le diagnostic s'adresse aux deux.
            if (!(dev_[0].status & ST_BSY)) startCommand(0, b);
        }
        return;
    }
    // [B] ATA-1 § 7.1.2 p. 28 : les registres sont écrits dans les deux unités. [B] ATA-3
    // § 5.2.13 p. 27 : une unité occupée (BSY) ignore ces écritures.
    for (Unit& u : dev_) {
        if ((u.status & ST_BSY) || u.power == Power::Sleep) continue;
        switch (da) {
        case 1: u.feature = b; break;
        case 2: u.count = b; break;
        case 3: u.sector = b; break;
        case 4: u.cylLo = b; break;
        case 5: u.cylHi = b; break;
        case 6: u.head = b; break;
        default: break;
        }
    }
    if (da == 6) {
        // DRV est vu par les deux unités ; la sélection change celle qui pilote INTRQ.
        drv_ = (b >> 4) & 1;
        updateIntrq();
    }
}

// [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 5 (p. PDF 159) : DA0/DA1/DA2 (br. 35/33/36) de P6 =
//     ADDR2/ADDR3/ADDR4, d'où le pas de 4 octets ; DD0-DD15 = DATA0-15 par 56 Ω ; RESET
//     (br. 1) ← IDERST par U25 ; broches 21, 27, 28, 29 (DMARQ, IORDY, CSEL, DMACK) « NOT
//     USED » : ni DMA ni allongement de cycle par IORDY.
uint8_t FalconIde::ideRead8(uint32_t addr) {
    const bool cs1 = addr & 0x20, low = addr & 1;
    const int da = int(addr >> 2) & 7;
    const uint8_t width = width_ ? width_() : 1;
    if (width >= 2) {
        // Mot ou long : l'octet pair arrive d'abord et ouvre le cycle 16 bits, l'octet
        // impair suivant en lit la moitié basse sans nouveau cycle.
        if (!low) {
            pairWord_ = readCycle(cs1, da);
            pairOpen_ = true;
            pairAddr_ = addr;
            return uint8_t(pairWord_ >> 8);
        }
        if (pairOpen_ && pairAddr_ + 1 == addr) {
            pairOpen_ = false;
            return uint8_t(pairWord_);
        }
    }
    pairOpen_ = false;
    const uint16_t v = readCycle(cs1, da);
    return low ? uint8_t(v) : uint8_t(v >> 8);
}

void FalconIde::ideWrite8(uint32_t addr, uint8_t v) {
    const bool cs1 = addr & 0x20, low = addr & 1;
    const int da = int(addr >> 2) & 7;
    const uint8_t width = width_ ? width_() : 1;
    if (width >= 2) {
        if (!low) {
            pairWord_ = uint16_t(v << 8);
            pairOpen_ = true;
            pairAddr_ = addr;
            return;
        }
        if (pairOpen_ && pairAddr_ + 1 == addr) {
            pairOpen_ = false;
            writeCycle(cs1, da, uint16_t(pairWord_ | v));
            return;
        }
    }
    pairOpen_ = false;
    // [B] MC68030 UM table 7-5 : octet recopié sur les deux voies du port 16 bits.
    writeCycle(cs1, da, uint16_t(v << 8 | v));
}

// --- États ---------------------------------------------------------------------------

void FalconIde::serializeIdentity(StateArchive& ar) const {
    bool overlay = disks_.writeOverlay();
    ar(overlay);
    ar.check(overlay == disks_.writeOverlay(), "Falcon IDE write mode mismatch");
    for (int unit = 0; unit < kUnits; ++unit) {
        const uint32_t local = disks_.imageFingerprint(unit);
        uint32_t fingerprint = local;
        ar(fingerprint);
        ar.check(fingerprint == local, "Falcon IDE media mismatch");
        const auto& path = disks_.mountedPath(unit);
        if (overlay || path.empty()) continue;
        std::error_code ec;
        const auto time = std::filesystem::last_write_time(path, ec);
        ar.check(!ec, "Falcon IDE media access");
        const auto size = std::filesystem::file_size(path, ec);
        ar.check(!ec, "Falcon IDE media size");
        auto savedTime = int64_t(time.time_since_epoch().count());
        auto savedSize = uint64_t(size);
        ar(savedTime); ar(savedSize);
        ar.check(savedTime == time.time_since_epoch().count() && savedSize == size,
                 "Falcon IDE media changed since save");
    }
    // Lecteurs de CD-ROM : branchement, puis disque inséré (une image en lecture seule).
    for (int unit = 0; unit < kUnits; ++unit) {
        uint8_t packet = atapi_[size_t(unit)];
        ar(packet);
        ar.check(packet == uint8_t(atapi_[size_t(unit)]), "Falcon IDE drive type mismatch");
        if (atapi_[size_t(unit)])
            cd_[unit].serializeIdentity(ar, "Falcon IDE CD-ROM mismatch", "Falcon IDE CD-ROM access",
                                        "Falcon IDE CD-ROM changed since save");
    }
}

void FalconIde::serialize(StateArchive& ar, bool hasPower) {
    ar(control_); ar(drv_); ar(hardReset_); ar(lastIntrq_); ar(pairOpen_); ar(pairAddr_); ar(pairWord_);
    for (int i = 0; i < kUnits; ++i) {
        Unit& u = dev_[i];
        ar(u.error); ar(u.feature); ar(u.count); ar(u.sector); ar(u.cylLo); ar(u.cylHi);
        ar(u.head); ar(u.status); ar(u.irq); ar(u.curHeads); ar(u.curSectors); ar(u.multiple);
        ar(u.keepSettings);
        ar(u.command); ar(u.phase); ar(u.action); ar(u.due); ar(u.pendingError); ar(u.drqUntilStatus);
        ar(u.lba); ar(u.remaining); ar(u.block); ar(u.pos); ar(u.len);
        ar.vec(u.buf);
        ar.raw(u.sectorBuffer.data(), u.sectorBuffer.size());
        ar.raw(u.packet.data(), u.packet.size());
        ar(u.limit); ar(u.xfer);
        cd_[i].serialize(ar);
        // Phases d'une commande PACKET (unité ATAPI) : le paquet tient en 12 octets ; un bloc
        // DRQ de données reste dans la phase de données annoncée par le lecteur.
        const bool packetIn = u.phase == Phase::Packet;
        const bool packetData = atapi_[size_t(i)] && u.command == 0xA0
                                && (u.phase == Phase::DataIn || u.phase == Phase::DataOut);
        const bool sizes = packetIn ? (u.len == 12 && u.pos <= u.len && (u.pos & 1) == 0)
            : packetData ? (u.len <= 0xFFFE && u.pos <= u.len && ((u.pos & 1) == 0 || u.pos == u.len)
                            && uint64_t(u.xfer) + u.len <= cd_[i].dataLength()
                            && cd_[i].dataOut() == (u.phase == Phase::DataOut))
            : (u.len <= u.buf.size() && u.pos <= u.len && (u.pos & 1) == 0 && (u.len & 1) == 0);
        ar.check(u.phase <= Phase::Packet && u.action <= Action::PacketDone
                     && (atapi_[size_t(i)] || (!packetIn && u.action < Action::PacketReady))
                     && (!packetIn || atapi_[size_t(i)])
                     && (u.action != Action::PacketChunk || u.xfer < cd_[i].dataLength())
                     && u.multiple <= kMaxMultiple && u.block <= kMaxMultiple && sizes
                     && (u.action == Action::None) == (u.due < 0),
                 "Falcon IDE: invalid unit state");
        // Le tampon sert de source à BlockWritten (memcpy de 512 octets pour WRITE BUFFER,
        // block × 512 pour l'image) et de cible au transfert : jamais plus petit qu'un
        // secteur ni que le bloc dont l'écriture est attendue, jamais plus grand que
        // kMaxMultiple secteurs. L'échéance d'une action ne dépasse pas le plus long délai
        // armé par schedule() (reset du maître seul, kLoneMasterResetUs) : au-delà, l'IDE resterait figé.
        ar.check(u.buf.size() >= 512 && u.buf.size() <= std::size_t(kMaxMultiple) * 512u
                     && (u.action != Action::BlockWritten
                         || (u.len == std::max<std::size_t>(512, std::size_t(u.block) * 512u)
                             && u.pos == u.len))
                     && (u.action == Action::None || u.due <= now() + cycles(kLoneMasterResetUs)),
                 "Falcon IDE: invalid transfer buffer or deadline");
    }
    for (int i = 0; i < kUnits; ++i) {
        Unit& u = dev_[i];
        if (hasPower) {
            ar(u.power); ar(u.timer); ar(u.activity);
        } else if (ar.loading()) {
            u.power = Power::Awake;
            u.timer = 0;
            u.activity = 0;
        }
        const bool asleep = u.power == Power::Sleep || u.power == Power::WaitStatus;
        ar.check(u.power <= Power::Sleep && u.timer != 0xFE && u.activity >= 0
                 && (u.timer ? u.activity <= now() : u.activity == 0)
                 && (!atapi_[size_t(i)] || (u.power == Power::Awake && !u.timer))
                 && (!asleep || (u.phase == Phase::Idle && u.action == Action::None
                                  && u.irq == (u.power == Power::WaitStatus))),
                 "Falcon IDE: invalid power state");
    }
    ar.check(drv_ <= 1, "Falcon IDE: invalid selection");
    if (ar.loading()) reschedule();
}
