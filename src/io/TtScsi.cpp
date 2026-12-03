#include "io/TtScsi.hpp"

#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/StateArchive.hpp"
#include "io/Mfp.hpp"

#include <algorithm>
#include <filesystem>

namespace {
constexpr uint8_t kIcrData = 0x01, kIcrAtn = 0x02, kIcrSel = 0x04, kIcrBsy = 0x08,
                  kIcrAck = 0x10, kIcrRst = 0x80;
constexpr uint8_t kModeArb = 0x01, kModeDma = 0x02, kModeBusy = 0x04,
                  kModeEop = 0x08, kModeTarget = 0x40;
constexpr uint8_t kDmaWrite = 0x01, kDmaEnable = 0x02, kDmaComplete = 0x40, kDmaBusError = 0x80;
constexpr unsigned kMaxTransfer = 65535 * 512; // READ/WRITE(10)
unsigned commandLength(uint8_t opcode) {
    constexpr unsigned lengths[] = {6, 10, 10, 6, 16, 12, 6, 6};
    return lengths[opcode >> 5];
}
}

bool TtScsi::mount(const std::string& path, int target) {
    if (target < 0 || target >= kInitiatorId || !disks_.replaceImage(target, path)) return false;
    reset();
    return true;
}

bool TtScsi::unmount(int target) {
    if (!disks_.unmountTarget(target)) return false;
    reset();
    return true;
}

bool TtScsi::unmount() {
    if (!disks_.unmountAll()) return false;
    reset();
    return true;
}

void TtScsi::reset() {
    disks_.reset();
    phase_ = Phase::Free;
    direction_ = Direction::None;
    output_ = input_ = icr_ = mode_ = tcr_ = selectEnable_ = 0;
    opcode_ = commandBytes_ = target_ = initiatorMask_ = 0;
    arbitration_ = selecting_ = acknowledged_ = irq_ = busyError_ = endOfDma_ = false;
    pointer_ = count_ = offset_ = 0;
    dmaControl_ = 0;
    residue_.fill(0);
}

bool TtScsi::phaseMatch() const {
    return phase_ != Phase::Free && (tcr_ & 7) == uint8_t(phase_);
}

// [B] NCR5380 Design Manual (mars 1986) §10.5.2 : phase inadéquate avec REQ
// en mode DMA initiateur, y compris quand le mode est activé après le CDB.
void TtScsi::checkPhaseInterrupt() {
    if ((mode_ & (kModeDma | kModeTarget)) == kModeDma && phase_ != Phase::Free &&
        !acknowledged_ && !phaseMatch())
        irq_ = true;
}

void TtScsi::changePhase(Phase phase) {
    phase_ = phase;
    checkPhaseInterrupt();
    if (phase == Phase::Free && (mode_ & kModeBusy)) {
        irq_ = busyError_ = true;
        mode_ &= uint8_t(~kModeDma);
        direction_ = Direction::None;
    }
}

// [B] NCR5380 Design Manual, §9. Sélection avec ou sans arbitrage.
// [F] Cibles disque locales sans reconnexion : réponse BSY immédiate, sans délai filaire.
void TtScsi::select() {
    if (!(icr_ & kIcrData) || (icr_ & kIcrBsy) || selecting_ || phase_ != Phase::Free) return;
    unsigned candidates = output_;
    const unsigned withoutLowBit = candidates & (candidates - 1);
    if (withoutLowBit & (withoutLowBit - 1)) return; // un initiateur, une cible
    if (withoutLowBit && initiatorMask_) candidates &= ~initiatorMask_;

    // Sans arbitrage, l'ID d'initiateur n'est pas échantillonné séparément.
    // Un seul disque doit reconnaître son ID dans le masque de sélection.
    int selected = -1;
    for (int id = 0; id < Acsi::MAX_DEVS; ++id) {
        if (!(candidates & (1u << id)) || disks_.mountedPath(id).empty()) continue;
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

uint8_t TtScsi::data() const {
    switch (phase_) {
    case Phase::DataIn: return disks_.readBuffer()[offset_];
    case Phase::Status: return disks_.status();
    // COMMAND COMPLETE (00h) après la commande ; MESSAGE REJECT (07h) quand la phase suit un
    // message refusé, avant tout octet de commande (cf. transferByte).
    case Phase::MessageIn: return commandBytes_ ? 0x00 : 0x07;
    default: return (icr_ & kIcrData) || arbitration_ ? output_ : 0;
    }
}

void TtScsi::transferByte(uint8_t value) {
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
        disks_.writeBuffer()[offset_++] = value;
        if (offset_ == unsigned(disks_.dataLen())) {
            disks_.writeToDisk(disks_.writeBuffer(), disks_.dataLen());
            disks_.clearData();
            changePhase(Phase::Status);
        }
        break;
    case Phase::DataIn:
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

void TtScsi::syncIrq(Bus& bus) const {
    if (!bus.mfpTt) return;
    // [B] Atari TT030 Computer Field Service Manual, C302483-001 rev. B, §3 « SCSI TEST » : deux IRQ distinctes au MFP2.
    // [C] Linux v6.1, drivers/scsi/atari_scsi.c: IRQ NCR sur front montant.
    const bool ncrChanged = bus.mfpTt->setTtGpipLine(7, irq_);
    const bool dmaChanged = bus.mfpTt->setTtGpipLine(5, !(dmaControl_ & (kDmaComplete | kDmaBusError)));
    if ((ncrChanged || dmaChanged) && bus.cpu) bus.cpu->updateIpl();
}

void TtScsi::runDma(Bus& bus) {
    if (!(mode_ & kModeDma) || !(dmaControl_ & kDmaEnable) ||
        (dmaControl_ & (kDmaComplete | kDmaBusError)) || !count_ || !phaseMatch()) return;
    const bool send = phase_ == Phase::DataOut && direction_ == Direction::Send && (dmaControl_ & kDmaWrite);
    const bool receive = phase_ == Phase::DataIn && direction_ == Direction::Receive && !(dmaControl_ & kDmaWrite);
    if (!send && !receive) return;

    const uint32_t length = std::min(count_, uint32_t(disks_.dataLen()) - offset_);
    auto* ram = bus.hostRamPtr(pointer_, length);
    if (!ram) {
        // [B] Atari, TT030 Hardware Reference Manual, juin 1990, § II.6.1, p. 11 du PDF :
        //     « the DMA operation is immediately disabled and the bus error bit set ».
        dmaControl_ = uint8_t((dmaControl_ | kDmaBusError) & ~kDmaEnable);
        return;
    }
    // Carte de chaleur : transfert par pointeur du DMA SCSI → Master/disque.
    if (bus.heatSink()) bus.heatNoteHostRange(pointer_, length, receive, HeatMap::Source::Disk);

    // [B] Atari TT030 Computer Field Service Manual, C302483-001 rev. B, §2.2.7.1 : assemble des longs, avec voie byte.
    // [C] Linux v6.1, atari_scsi_fetch_restbytes : octets partiels repris par le pilote.
    // [F] Transfert bloc synchrone. Les arbitrages du double tampon ne sont pas datés.
    const uint32_t end = pointer_ + length;
    const uint32_t trailing = std::min(length, end & 3u);
    for (uint32_t i = 0; i < length; ++i) {
        if (send) {
            output_ = ram[i];
        } else {
            input_ = data();
            const unsigned lane = (pointer_ + i) & 3;
            residue_[lane] = input_;
            if (i < length - trailing) ram[i] = input_;
        }
        transferByte(output_);
    }
    pointer_ = end;
    count_ -= length;
    if (!count_) {
        // [B] Même manuel, § II.6.1, p. 11 : « The DMA is automatically disabled by
        //     reaching the terminal count. »
        dmaControl_ = uint8_t((dmaControl_ | kDmaComplete) & ~kDmaEnable);
        endOfDma_ = true;
        if (mode_ & kModeEop) irq_ = true;
    }
}

uint8_t TtScsi::read(Bus& bus, uint32_t addr) {
    if (addr < 0xFF8780u) {
        unsigned reg = addr - 0xFF8700u;
        if (reg < 16) {
            if (!(reg & 1)) return 0;
            const uint32_t value = reg < 8 ? pointer_ : count_;
            return uint8_t(value >> (24 - ((reg & 7) / 2) * 8));
        }
        if (reg < 20) return residue_[reg - 16];
        if (reg != 21) return 0;
        // [B] Même manuel, § V, p. 25 du PDF, « 8714 RW ---- ---- bz00 00ed » : b (erreur de
        //     bus) et z (compte nul) sont « read only, cleared by read » ; § II.6.1, p. 11 :
        //     la lecture du registre de contrôle efface l'état d'erreur. GPIP5 du MFP2,
        //     actif bas, remonte avec eux.
        const uint8_t value = dmaControl_;
        dmaControl_ &= uint8_t(~(kDmaComplete | kDmaBusError));
        syncIrq(bus);
        return value;
    }
    if (!(addr & 1)) return 0;

    // [B] NCR5380 Design Manual §6 (sha256 8bf11ad5…).
    switch ((addr >> 1) & 7) {
    case 0: return acknowledged_ ? input_ : data();
    case 1: return uint8_t(icr_ | (arbitration_ ? 0x40 : 0));
    case 2: return mode_;
    case 3: return tcr_;
    case 4: {
        uint8_t status = (icr_ & kIcrRst) | ((icr_ & kIcrSel) ? 0x02 : 0) |
                         ((icr_ & kIcrBsy) || arbitration_ || selecting_ ? 0x40 : 0);
        if (phase_ != Phase::Free) status |= uint8_t(0x40 | (!acknowledged_ ? 0x20 : 0) | (uint8_t(phase_) << 2));
        return status;
    }
    case 5:
        return uint8_t((endOfDma_ ? 0x80 : 0) |
                       ((mode_ & kModeDma) && direction_ != Direction::None && phaseMatch() && !acknowledged_ && !endOfDma_ ? 0x40 : 0) |
                       (irq_ ? 0x10 : 0) | (phaseMatch() ? 0x08 : 0) | (busyError_ ? 0x04 : 0) |
                       ((icr_ & kIcrAtn) ? 0x02 : 0) | ((icr_ & kIcrAck) ? 0x01 : 0));
    case 6: return acknowledged_ ? input_ : data();
    default:
        irq_ = busyError_ = false;
        syncIrq(bus);
        return 0;
    }
}

void TtScsi::write(Bus& bus, uint32_t addr, uint8_t value) {
    if (addr < 0xFF8780u) {
        const unsigned reg = addr - 0xFF8700u;
        if (reg < 16 && (reg & 1)) {
            uint32_t& dst = reg < 8 ? pointer_ : count_;
            const unsigned shift = 24 - ((reg & 7) / 2) * 8;
            dst = (dst & ~(0xFFu << shift)) | (uint32_t(value) << shift);
        } else if (reg == 21) {
            dmaControl_ = value & (kDmaWrite | kDmaEnable);
            if (dmaControl_ & kDmaEnable) runDma(bus);
            syncIrq(bus);
        }
        return;
    }

    if (!(addr & 1)) return;
    switch ((addr >> 1) & 7) {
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
                phase_ = Phase::Free;
                mode_ = tcr_ = selectEnable_ = initiatorMask_ = 0;
                arbitration_ = selecting_ = acknowledged_ = endOfDma_ = busyError_ = false;
                direction_ = Direction::None;
                irq_ = true; // [B] NCR5380 Design Manual §8.4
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
        } else if ((previous & kIcrAck) && !(icr_ & kIcrAck) && acknowledged_) {
            acknowledged_ = false;
            transferByte(input_);
        }
        break;
    }
    case 2: {
        const bool enableDma = (value & kModeDma) && !(mode_ & kModeDma);
        if ((value & kModeArb) && !(mode_ & kModeArb) && phase_ == Phase::Free) {
            initiatorMask_ = output_;
            arbitration_ = true;
        }
        if (!(value & kModeArb)) arbitration_ = false;
        mode_ = value;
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
    runDma(bus);
    syncIrq(bus);
}

void TtScsi::serializeIdentity(StateArchive& ar) const {
    bool overlay = disks_.writeOverlay();
    ar(overlay);
    ar.check(overlay == disks_.writeOverlay(), "TT SCSI write mode mismatch");
    for (int target = 0; target < Acsi::MAX_DEVS; ++target) {
        const uint32_t local = disks_.imageFingerprint(target);
        uint32_t fingerprint = local;
        ar(fingerprint);
        ar.check(fingerprint == local, "TT SCSI media mismatch");
        const auto& path = disks_.mountedPath(target);
        if (overlay || path.empty()) continue;
        std::error_code ec;
        const auto time = std::filesystem::last_write_time(path, ec);
        ar.check(!ec, "TT SCSI media access");
        const auto size = std::filesystem::file_size(path, ec);
        ar.check(!ec, "TT SCSI media size");
        auto savedTime = int64_t(time.time_since_epoch().count());
        auto savedSize = uint64_t(size);
        ar(savedTime); ar(savedSize);
        ar.check(savedTime == time.time_since_epoch().count() && savedSize == size,
                 "TT SCSI media changed since save");
    }
}

void TtScsi::serialize(StateArchive& ar) {
    // Le calque d'écriture est dans l'état autonome (Machine::saveStateWithMedia).
    disks_.serialize(ar);
    ar(phase_); ar(direction_); ar(output_); ar(input_); ar(icr_); ar(mode_); ar(tcr_); ar(selectEnable_);
    ar(opcode_); ar(commandBytes_); ar(target_); ar(initiatorMask_); ar(arbitration_); ar(selecting_); ar(acknowledged_);
    ar(irq_); ar(busyError_); ar(endOfDma_);
    ar(pointer_); ar(count_); ar(offset_); ar(dmaControl_); ar(residue_);
    const bool phaseValid = phase_ == Phase::Free || phase_ == Phase::DataOut ||
        phase_ == Phase::DataIn || phase_ == Phase::Command || phase_ == Phase::Status ||
        phase_ == Phase::MessageOut || phase_ == Phase::MessageIn;
    ar.check(phaseValid && direction_ <= Direction::Receive && target_ < Acsi::MAX_DEVS &&
             commandBytes_ <= 16 && (!selecting_ || phase_ == Phase::Free) &&
             (phase_ != Phase::Command || commandBytes_ < commandLength(opcode_)) &&
             ((phase_ == Phase::Free && !selecting_) || !disks_.mountedPath(target_).empty()),
             "TT SCSI protocol state");
    const bool transferring = phase_ == Phase::DataOut || phase_ == Phase::DataIn;
    ar.check(!transferring || (offset_ < unsigned(disks_.dataLen()) &&
             disks_.dataLen() <= int(kMaxTransfer) && disks_.isWrite() == (phase_ == Phase::DataOut)),
             "TT SCSI transfer bounds");
}
