#pragma once

#include "io/Acsi.hpp"

#include <array>
#include <cstdint>

class Bus;
class StateArchive;

// Initiateur NCR5380, bus SCSI asynchrone et DMAC indépendant de l'ACSI.
class TtScsi {
public:
    TtScsi() { disks_.setScsiBus(true); }
    // [B] Atari TT030 Hardware Reference Manual, juin 1990, § III.1 (p. 13 du PDF) : sept
    // périphériques au plus « in addition to the TT itself ». L'ID 7 est celui de
    // l'initiateur (octet de sélection $8x du banc et des pilotes) : mount le refuse.
    static constexpr int kInitiatorId = 7;
    bool mount(const std::string& path, int target = 0);
    bool unmount();                  // toutes les cibles
    bool unmount(int target);
    const std::string& mountedPath(int target = 0) const { return disks_.mountedPath(target); }
    uint32_t imageFingerprint(int target = 0) const { return disks_.imageFingerprint(target); }
    int partitionCount() const { return disks_.partitionCount(); }
    void setWriteOverlay(bool enabled, bool writeBack = true) { disks_.setWriteOverlay(enabled, writeBack); }
    bool setOverlayOrigin(const std::string& origin, int target = 0) { return disks_.setOverlayOrigin(target, origin); }
    bool setOverlayStandalone(int target = 0) { return disks_.setOverlayStandalone(target); }
    // Les disques, pour la partie disques durs d'un état autonome (Machine).
    Acsi& disks() { return disks_; }
    const Acsi& disks() const { return disks_; }
    std::size_t overlayBytes() const { return disks_.overlayBytes(); }
    void reset();
    uint8_t read(Bus& bus, uint32_t addr);
    void write(Bus& bus, uint32_t addr, uint8_t value);
    void syncIrq(Bus& bus) const;
    void serializeIdentity(StateArchive& ar) const;
    void serialize(StateArchive& ar);

private:
    enum class Phase : uint8_t {
        DataOut = 0, DataIn = 1, Command = 2, Status = 3, MessageOut = 6, MessageIn = 7, Free
    };
    enum class Direction : uint8_t { None, Send, Receive };

    void select();
    void transferByte(uint8_t value);
    void checkPhaseInterrupt();
    void changePhase(Phase phase);
    void runDma(Bus& bus);
    bool phaseMatch() const;
    uint8_t data() const;

    Acsi disks_;
    Phase phase_ = Phase::Free;
    Direction direction_ = Direction::None;
    uint8_t output_ = 0, input_ = 0, icr_ = 0, mode_ = 0, tcr_ = 0, selectEnable_ = 0;
    uint8_t opcode_ = 0, commandBytes_ = 0, target_ = 0, initiatorMask_ = 0;
    bool arbitration_ = false, selecting_ = false, acknowledged_ = false;
    bool irq_ = false, busyError_ = false, endOfDma_ = false;
    uint32_t pointer_ = 0, count_ = 0, offset_ = 0;
    uint8_t dmaControl_ = 0;
    std::array<uint8_t, 4> residue_{};
};
