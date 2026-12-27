#include "io/Ncr5380.hpp"

#include "core/StateArchive.hpp"

#include <algorithm>
#include <filesystem>

namespace {
constexpr uint8_t kIcrData = 0x01, kIcrAtn = 0x02, kIcrSel = 0x04, kIcrBsy = 0x08,
                  kIcrAck = 0x10, kIcrRst = 0x80;
constexpr uint8_t kModeArb = 0x01, kModeDma = 0x02, kModeBusy = 0x04,
                  kModeEop = 0x08, kModeTarget = 0x40;
constexpr unsigned kMaxTransfer = 65535 * 512; // READ/WRITE(10)
unsigned commandLength(uint8_t opcode) {
    constexpr unsigned lengths[] = {6, 10, 10, 6, 16, 12, 6, 6};
    return lengths[opcode >> 5];
}
}

const Ncr5380::Labels Ncr5380::kTtLabels = {
    "TT SCSI write mode mismatch", "TT SCSI media mismatch", "TT SCSI media access",
    "TT SCSI media size", "TT SCSI media changed since save", "TT SCSI protocol state",
    "TT SCSI transfer bounds"};
const Ncr5380::Labels Ncr5380::kFalconLabels = {
    "Falcon SCSI write mode mismatch", "Falcon SCSI media mismatch", "Falcon SCSI media access",
    "Falcon SCSI media size", "Falcon SCSI media changed since save", "Falcon SCSI protocol state",
    "Falcon SCSI transfer bounds"};

bool Ncr5380::mount(const std::string& path, int target) {
    if (target < 0 || target >= kInitiatorId || !disks_.replaceImage(target, path)) return false;
    if (target == cdId_) unmountCdRom();
    resetChip();
    return true;
}

bool Ncr5380::mountCdRom(int id, const std::string& iso) {
    if (id < 0 || id >= kInitiatorId) return false;
    const auto retire = [&] { return disks_.unmountTarget(id); };
    if (iso.empty() ? !retire() : !cd_.insert(iso, retire)) return false;
    if (iso.empty()) cd_.eject(true);
    cdId_ = int8_t(id);
    cd_.powerOn();
    resetChip();
    return true;
}

bool Ncr5380::unmountCdRom() {
    if (cdId_ < 0) return false;
    cd_.eject(true);
    cdId_ = -1;
    resetChip();
    return true;
}

bool Ncr5380::changeCdRom(const std::string& iso, bool force) {
    if (cdId_ < 0) return false;
    if (cd_.hasImage() && cd_.removalPrevented() && !force) return false;
    if (iso.empty() && !cd_.hasImage()) return force || !cd_.removalPrevented();
    if (iso.empty() ? !cd_.eject(force) : !cd_.insert(iso)) return false;
    if (isCd() && inDataPhase()) {
        cd_.interruptMediaTransfer();
        // Un ACK tenu appartenait à la phase de données. Sa retombée ne doit
        // pas acquitter le statut que la cible vient de poser.
        acknowledged_ = false;
        changePhase(Phase::Status);
    }
    return true;
}

bool Ncr5380::unmount(int target) {
    if (!disks_.unmountTarget(target)) return false;
    resetChip();
    return true;
}

bool Ncr5380::unmount() {
    if (!disks_.unmountAll()) return false;
    resetChip();
    return true;
}

void Ncr5380::resetChip() {
    disks_.reset();
    // [B] Schéma TT030/32 C301762-001 (sha256 e9c28f0e…) f. 10 : RESET du 5380 (UA02, br. 31) = XRES,
    //     donc aussi l'instruction RESET ; il n'atteint pas le bus SCSI.
    cd_.abortCommand();     // [F] comme les disques : la cible reprend au repos, sans RST du bus
    phase_ = Phase::Free;
    direction_ = Direction::None;
    output_ = input_ = icr_ = mode_ = tcr_ = selectEnable_ = 0;
    opcode_ = commandBytes_ = target_ = initiatorMask_ = 0;
    arbitration_ = selecting_ = acknowledged_ = irq_ = busyError_ = endOfDma_ = false;
    offset_ = 0;
}

bool Ncr5380::phaseMatch() const {
    return phase_ != Phase::Free && (tcr_ & 7) == uint8_t(phase_);
}

// [B] NCR 5380 Design Manual (mars 1986), p. PDF 24 (22), § 8.5 : IRQ si la phase diffère du TCR
// en mode DMA « when REQ (pin 20) transitions from false to true ».
// [B] La puce d'Atari est la Logic Devices L5380/53C80, seule fiche SCSI citée par le TT030 Hardware Reference Manual
// (p. PDF 2) et par la spécification du Falcon du 3 déc. 1991 (p. PDF 101). Fiche LDS.5380-I (11 mars 1997), p. 14,
// point 8 : son IRQ se lève « when the later of REQ or DMAMODE become active », là où NCR et AMD la ratent.
// ⚠ Le schéma TT C301762-001 f. 10 étiquette pourtant UA02 « 5380 PLCC NMOS », et la Logic est CMOS.
// [F] Même effet à l'écriture du TCR, REQ déjà haut : non dit. Tranché par : ce cas sur un TT ou un Falcon.
void Ncr5380::checkPhaseInterrupt() {
    if ((mode_ & (kModeDma | kModeTarget)) == kModeDma && phase_ != Phase::Free &&
        !(icr_ & kIcrAck) && !phaseMatch())
        irq_ = true;
}

void Ncr5380::changePhase(Phase phase) {
    phase_ = phase;
    // [B] L5380, LDS.5380-I (1997), p. 5 : BSY perdu, le mode DMA retombe « regardless of the state of the Monitor Busy
    // bit » ; p. 7 : END OF DMA et LAST BYTE SENT retombent avec lui.
    if (phase == Phase::Free) {
        mode_ &= uint8_t(~kModeDma);
        direction_ = Direction::None;
        endOfDma_ = false;
    }
    checkPhaseInterrupt();
    checkBusyMonitor();
    startArbitration();               // ARBITRATE posé pendant que le bus était pris
}

bool Ncr5380::busBusy() const {
    return phase_ != Phase::Free || selecting_ || arbitration_ || (icr_ & kIcrBsy);
}

// [B] NCR 5380 Design Manual (mars 1986), p. PDF 18 (16), BUSY ERROR : verrou sensible au niveau,
//     posé dès que MONITOR BUSY est vrai et BSY faux ; il coupe le mode DMA. P. PDF 15 (13),
//     MONITOR BUSY : « the lower 6 bits of the Initiator Command Register are reset ».
// Écart : le délai du § 8.6 (p. PDF 24), 400 ns, 1200 au plus ([B] L5380, LDS.5380-I, p. 5), n'est pas
//     compté : appelé après chaque accès.
void Ncr5380::checkBusyMonitor() {
    if (!(mode_ & kModeBusy) || busBusy()) return;
    irq_ = busyError_ = true;
    mode_ &= uint8_t(~kModeDma);
    direction_ = Direction::None;
    endOfDma_ = false;                // p. PDF 17 (15) : effacé avec le mode DMA
    icr_ &= 0xC0;
}

// [B] Même manuel, p. PDF 16 (14), ARBITRATE : la puce « will wait for a bus free condition before
//     entering the arbitration phase » ; § 7, p. PDF 20 (18) : il faut aussi SEL inactif.
void Ncr5380::startArbitration() {
    if (!(mode_ & kModeArb) || arbitration_ || busBusy() || (icr_ & kIcrSel)) return;
    initiatorMask_ = output_;
    arbitration_ = true;
}

// [B] Même manuel, p. PDF 10 (8) : « Data parity is odd », toujours produite par qui tient le bus de
//     données. Personne ne le tient : ligne au repos, 0.
// [F] Pendant l'arbitrage la parité n'est pas garantie (même page) : elle suit ici l'octet.
bool Ncr5380::dataParity() {
    const bool target = phase_ == Phase::DataIn || phase_ == Phase::Status || phase_ == Phase::MessageIn;
    if (!target && !(icr_ & kIcrData) && !arbitration_) return false;
    unsigned v = acknowledged_ ? input_ : data();
    v ^= v >> 4; v ^= v >> 2; v ^= v >> 1;
    return !(v & 1);
}

// [B] NCR5380 Design Manual, § 7 (la section 9 est celle des resets). Sélection avec ou
//     sans arbitrage.
// [F] Cibles disque locales sans reconnexion : réponse BSY immédiate, sans délai filaire.
// Cible absente : rien ne répond, BSY reste au repos ; c'est le pilote qui abandonne
// après son délai de sélection ([B] SCSI-2, X3T9.2/375D rév. 10L, § 5.7.17 : « selection
// time-out delay », 250 ms recommandés à qui sélectionne ; § 6.1.3.1 : procédure
// d'abandon ; [C] EmuTOS bios/scsi.c, SELECTION_TIMEOUT = CLOCKS_PER_SEC/4). Le manuel de la
// puce n'en décrit aucun. [B] Design Manual, p. PDF 20 (18), § 7 : « clockless device », les délais
// de bus libre et de stabilisation viennent de portes internes ; seul le délai d'arbitrage de
// 2,2 µs est laissé au pilote. § 11.10, p. PDF 35 (33) : arbitrage 1,2 à 2,2 µs après BSY relâché,
// ici immédiat.
void Ncr5380::select() {
    if (!(icr_ & kIcrData) || (icr_ & kIcrBsy) || selecting_ || phase_ != Phase::Free) return;
    unsigned candidates = output_;
    const unsigned withoutLowBit = candidates & (candidates - 1);
    if (withoutLowBit & (withoutLowBit - 1)) return; // un initiateur, une cible
    if (withoutLowBit && initiatorMask_) candidates &= ~initiatorMask_;

    // Sans arbitrage, l'ID d'initiateur n'est pas échantillonné séparément.
    // Un seul disque doit reconnaître son ID dans le masque de sélection.
    int selected = -1;
    for (int id = 0; id < Acsi::MAX_DEVS; ++id) {
        if (!(candidates & (1u << id)) || !targetPresent(id)) continue;
        if (selected >= 0) return;
        selected = id;
    }
    if (selected < 0) return;
    target_ = uint8_t(selected);
    commandBytes_ = 0;
    offset_ = 0;
    acknowledged_ = false;
    disks_.clearData();
    disks_.selectTarget(target_);
    selecting_ = true;
    initiatorMask_ = 0;
}

uint8_t Ncr5380::data() {
    switch (phase_) {
    case Phase::DataIn: return isCd() ? cd_.dataIn(offset_) : disks_.readBuffer()[offset_];
    case Phase::Status: return isCd() ? cd_.status() : disks_.status();
    // COMMAND COMPLETE (00h) après la commande ; MESSAGE REJECT (07h) quand la phase suit un
    // message refusé, avant tout octet de commande (cf. transferByte).
    case Phase::MessageIn: return commandBytes_ ? 0x00 : 0x07;
    default: return (icr_ & kIcrData) || arbitration_ ? output_ : 0;
    }
}

void Ncr5380::transferByte(uint8_t value) {
    switch (phase_) {
    case Phase::MessageOut: {
        // [B] SCSI-2, brouillon X3T9.2/375D rév. 10L (7 sept. 1993), § 6.5, table 9 : 01h
        //     ouvre un message étendu (octet 1 = longueur, 00h vaut 256) ; § 6.1.9.2 : la cible
        //     reçoit les octets tant qu'ATN est tenu, sauf pour rejeter un message ; § 6.6.14
        //     et 6.6.21 : une cible asynchrone répond MESSAGE REJECT (07h) à un SDTR, et
        //     revient en MESSAGE OUT si ATN est encore tenu.
        // Pendant cette phase, offset_ compte les octets du message et opcode_ garde son
        // premier octet, puis la longueur totale d'un message étendu (bornée à 255).
        const uint32_t index = offset_++;
        bool done = true, reject = false;
        if (index == 0) {
            opcode_ = value;
            done = value != 0x01;                  // IDENTIFY et messages d'un octet : acceptés
        } else if (index == 1) {
            opcode_ = uint8_t(std::min(255u, (value ? value : 256u) + 2u));
            done = false;
        } else {
            done = index + 1 >= opcode_;
            reject = done;                         // aucun message étendu n'est géré
        }
        if (!done) break;
        offset_ = 0;
        if (reject) changePhase(Phase::MessageIn);
        else if (!(icr_ & kIcrAtn)) changePhase(Phase::Command);
        break;
    }
    case Phase::Command: {
        if (commandBytes_ == 0) opcode_ = value;
        if (isCd()) {
            // Lecteur de CD-ROM : le CDB entier, puis la commande MMC (io/CdRom).
            cdb_[commandBytes_ & 15] = value;
            ++commandBytes_;
            if (commandBytes_ != commandLength(opcode_)) break;
            cd_.execute(cdb_.data(), commandBytes_);
            if (cd_.status() != CdRom::kGood || !cd_.dataLength()) changePhase(Phase::Status);
            else changePhase(cd_.dataOut() ? Phase::DataOut : Phase::DataIn);
            break;
        }
        ++commandBytes_;
        disks_.feedByte(value);
        if (commandBytes_ != commandLength(opcode_)) break;
        if (disks_.status() || !disks_.dataLen()) {
            changePhase(Phase::Status);
        } else {
            changePhase(disks_.isWrite() ? Phase::DataOut : Phase::DataIn);
        }
        break;
    }
    case Phase::DataOut:
        if (isCd()) {
            cd_.dataOutByte(offset_++, value);
            if (offset_ == cd_.dataLength()) {
                cd_.endDataOut();
                changePhase(Phase::Status);
            }
            break;
        }
        disks_.writeBuffer()[offset_++] = value;
        if (offset_ == unsigned(disks_.dataLen())) {
            disks_.writeToDisk(disks_.writeBuffer(), disks_.dataLen());
            disks_.clearData();
            changePhase(Phase::Status);
        }
        break;
    case Phase::DataIn:
        if (isCd()) {
            if (++offset_ == cd_.dataLength()) changePhase(Phase::Status);
            break;
        }
        if (++offset_ == unsigned(disks_.dataLen())) {
            disks_.clearData();
            changePhase(Phase::Status);
        }
        break;
    case Phase::Status: changePhase(Phase::MessageIn); break;
    case Phase::MessageIn:
        if (commandBytes_) changePhase(Phase::Free);
        else changePhase(icr_ & kIcrAtn ? Phase::MessageOut : Phase::Command);   // après REJECT
        break;
    case Phase::Free: break;
    }
}

bool Ncr5380::dmaRequest(bool& send) const {
    if (!(mode_ & kModeDma) || !phaseMatch()) return false;
    send = phase_ == Phase::DataOut && direction_ == Direction::Send;
    const bool receive = phase_ == Phase::DataIn && direction_ == Direction::Receive;
    return send || receive;
}

uint32_t Ncr5380::dmaBytesLeft() const {
    if (!inDataPhase()) return 0;
    return dataLength() - offset_;
}

uint8_t Ncr5380::dmaIn() {
    input_ = data();
    const uint8_t value = input_;
    transferByte(output_);   // DATA IN : la valeur n'est pas lue, seul l'acquittement compte
    return value;
}

void Ncr5380::dmaOut(uint8_t value) {
    output_ = value;
    transferByte(output_);
}

void Ncr5380::endOfProcess() {
    endOfDma_ = true;
    if (mode_ & kModeEop) irq_ = true;
}

uint8_t Ncr5380::readReg(unsigned reg) {
    // [B] NCR5380 Design Manual §6 (sha256 8bf11ad5…).
    switch (reg & 7) {
    case 0: return acknowledged_ ? input_ : data();
    case 1: return uint8_t(icr_ | (arbitration_ ? 0x40 : 0));
    case 2: return mode_;
    // [B] L5380, LDS.5380-I (1997), p. 7 : bit 7, LAST BYTE SENT, absent de la NCR5380. L'envoi est synchrone ici :
    //     le dernier octet est parti dès EOP.
    case 3: return uint8_t(tcr_ | (endOfDma_ && direction_ == Direction::Send ? 0x80 : 0));
    case 4: {
        uint8_t status = (icr_ & kIcrRst) | ((icr_ & kIcrSel) ? 0x02 : 0) |
                         (busBusy() ? 0x40 : 0) | (dataParity() ? 0x01 : 0);
        if (phase_ != Phase::Free) status |= uint8_t(0x40 | (!(icr_ & kIcrAck) ? 0x20 : 0) | (uint8_t(phase_) << 2));
        return status;
    }
    case 5: {
        // [B] Design Manual, p. PDF 24 (22), § 8.5 : PHASE MATCH compare en permanence les lignes
        //     MSG, C/D et I/O au TCR. Bus libre, déduit : les trois sont inactives, donc 0.
        const bool match = phase_ == Phase::Free ? !(tcr_ & 7) : phaseMatch();
        return uint8_t((endOfDma_ ? 0x80 : 0) |
                       ((mode_ & kModeDma) && direction_ != Direction::None && phaseMatch() && !acknowledged_ && !endOfDma_ ? 0x40 : 0) |
                       (irq_ ? 0x10 : 0) | (match ? 0x08 : 0) | (busyError_ ? 0x04 : 0) |
                       ((icr_ & kIcrAtn) ? 0x02 : 0) | ((icr_ & kIcrAck) ? 0x01 : 0));
    }
    case 6: return acknowledged_ ? input_ : data();
    default:
        irq_ = busyError_ = false;
        checkBusyMonitor();           // verrou sensible au niveau : il se repose aussitôt
        return 0;
    }
}

void Ncr5380::writeReg(unsigned reg, uint8_t value) {
    switch (reg & 7) {
    case 0:
        output_ = value;
        if (icr_ & kIcrSel) select();
        break;
    case 1: {
        const uint8_t previous = icr_;
        icr_ = value & 0x9F;
        if (icr_ & kIcrRst) {
            if (!(previous & kIcrRst)) {
                disks_.reset();
                // [B] SCSI-2 § 7.9 : RST est une « hard reset condition » → unit attention ;
                // § 9.2.4 c : elle lève aussi PREVENT.
                cd_.powerOn();
                phase_ = Phase::Free;
                // [B] NCR 5380 Design Manual, p. PDF 14 (12) et 25 (23), § 9.3 : tout est effacé
                //     sauf le verrou d'IRQ et le bit ASSERT RST.
                icr_ = kIcrRst;
                output_ = 0;
                mode_ = tcr_ = selectEnable_ = initiatorMask_ = 0;
                arbitration_ = selecting_ = acknowledged_ = endOfDma_ = busyError_ = false;
                direction_ = Direction::None;
                irq_ = true; // [B] NCR 5380 Design Manual, p. PDF 23 (21), § 8.3 (et § 9.3)
            }
            break;
        }
        if (icr_ & kIcrSel) select();
        else if (selecting_) {
            selecting_ = false;
            changePhase(icr_ & kIcrAtn ? Phase::MessageOut : Phase::Command);
        }
        if (!(previous & kIcrAck) && (icr_ & kIcrAck) && phase_ != Phase::Free) {
            input_ = data();
            acknowledged_ = true;
        } else if ((previous & kIcrAck) && !(icr_ & kIcrAck)) {
            if (acknowledged_) {
                acknowledged_ = false;
                transferByte(input_);
            } else {
                // Une éjection hôte a pu terminer la phase pendant qu'ACK était haut.
                checkPhaseInterrupt();
            }
        }
        checkBusyMonitor();
        startArbitration();
        break;
    }
    case 2: {
        if (!(value & kModeArb)) arbitration_ = false;
        // [B] NCR 5380 Design Manual, p. PDF 16 (14), DMA MODE : « BSY must be active in order to
        //     set the DMA Mode bit ».
        if (!busBusy()) value &= uint8_t(~kModeDma);
        const bool enableDma = (value & kModeDma) && !(mode_ & kModeDma);
        mode_ = value;
        startArbitration();
        checkBusyMonitor();
        if (enableDma) checkPhaseInterrupt();
        if (!(mode_ & kModeDma)) {
            direction_ = Direction::None;
            endOfDma_ = false;
        }
        break;
    }
    case 3:
        tcr_ = value & 0x0F;
        checkPhaseInterrupt();
        break;
    case 4: selectEnable_ = value; break;
    case 5:
        if ((mode_ & (kModeDma | kModeTarget)) == kModeDma)
            direction_ = Direction::Send;
        break;
    case 6: break;
    case 7:
        if ((mode_ & (kModeDma | kModeTarget)) == kModeDma)
            direction_ = Direction::Receive;
        break;
    }
}

void Ncr5380::serializeIdentity(StateArchive& ar, const Labels& labels) const {
    bool overlay = disks_.writeOverlay();
    ar(overlay);
    ar.check(overlay == disks_.writeOverlay(), labels.writeMode);
    for (int target = 0; target < Acsi::MAX_DEVS; ++target) {
        const uint32_t local = disks_.imageFingerprint(target);
        uint32_t fingerprint = local;
        ar(fingerprint);
        ar.check(fingerprint == local, labels.media);
        const auto& path = disks_.mountedPath(target);
        if (overlay || path.empty()) continue;
        std::error_code ec;
        const auto time = std::filesystem::last_write_time(path, ec);
        ar.check(!ec, labels.access);
        const auto size = std::filesystem::file_size(path, ec);
        ar.check(!ec, labels.size);
        auto savedTime = int64_t(time.time_since_epoch().count());
        auto savedSize = uint64_t(size);
        ar(savedTime); ar(savedSize);
        ar.check(savedTime == time.time_since_epoch().count() && savedSize == size, labels.changed);
    }
    // Lecteur de CD-ROM : ID de branchement, puis disque inséré.
    int8_t cdId = cdId_;
    ar(cdId);
    ar.check(cdId == cdId_, labels.media);
    if (cdId_ >= 0) cd_.serializeIdentity(ar, labels.media, labels.access, labels.changed);
}

void Ncr5380::serializeChip(StateArchive& ar) {
    // Le calque d'écriture est dans l'état autonome (Machine::saveStateWithMedia).
    disks_.serialize(ar);
    ar(phase_); ar(direction_); ar(output_); ar(input_); ar(icr_); ar(mode_); ar(tcr_); ar(selectEnable_);
    ar(opcode_); ar(commandBytes_); ar(target_); ar(initiatorMask_); ar(arbitration_); ar(selecting_); ar(acknowledged_);
    ar(irq_); ar(busyError_); ar(endOfDma_);
    ar.raw(cdb_.data(), cdb_.size());
    cd_.serialize(ar);
}

void Ncr5380::serializeOffset(StateArchive& ar) { ar(offset_); }

void Ncr5380::checkState(StateArchive& ar, const Labels& labels) const {
    const bool phaseValid = phase_ == Phase::Free || phase_ == Phase::DataOut ||
        phase_ == Phase::DataIn || phase_ == Phase::Command || phase_ == Phase::Status ||
        phase_ == Phase::MessageOut || phase_ == Phase::MessageIn;
    ar.check(phaseValid && direction_ <= Direction::Receive && target_ < Acsi::MAX_DEVS &&
             commandBytes_ <= 16 && (!selecting_ || phase_ == Phase::Free) &&
             (phase_ != Phase::Command || commandBytes_ < commandLength(opcode_)) &&
             ((phase_ == Phase::Free && !selecting_) || targetPresent(target_)),
             labels.protocol);
    const bool transferring = phase_ == Phase::DataOut || phase_ == Phase::DataIn;
    if (isCd()) {
        ar.check(!transferring || (offset_ < cd_.dataLength() && cd_.dataOut() == (phase_ == Phase::DataOut)),
                 labels.bounds);
        return;
    }
    ar.check(!transferring || (offset_ < unsigned(disks_.dataLen()) &&
             disks_.dataLen() <= int(kMaxTransfer) && disks_.isWrite() == (phase_ == Phase::DataOut)),
             labels.bounds);
}
