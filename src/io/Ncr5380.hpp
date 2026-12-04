#pragma once

#include "io/Acsi.hpp"

#include <cstdint>
#include <string>

class StateArchive;

// Initiateur NCR 5380 et bus SCSI asynchrone, avec ses cibles disque (couche image d'Acsi).
// Cœur commun aux deux machines qui portent la puce ; chaque machine l'entoure de son DMA :
//   - TT030 : DMAC propre en $FF8700, IRQ sur le MFP2 (io/TtScsi.hpp) ;
//   - Falcon030 : registres et DMA par le DMA ST en mode HDC ($FF8604/06, io/Fdc.cpp),
//     IRQ sur GPIP5 en ET câblé avec le FDC et l'IDE (Mfp::setScsiLine).
// Le cœur ne connaît ni le bus ni le MFP : l'enveloppe lit irq() après chaque accès et
// pompe les octets de DMA par dmaIn/dmaOut.
// [B] NCR, 5380-53C80 SCSI Interface Chip Design Manual (SP-1051), mars 1986
//     (extern/datasheets/NCR5380_53C80_Design_Manual_Mar86.pdf, sha256 8bf11ad5…).
class Ncr5380 {
public:
    Ncr5380() { disks_.setScsiBus(true); }
    // [B] Atari TT030 Hardware Reference Manual, juin 1990, § III.1 (p. 13 du PDF) : sept
    // périphériques au plus « in addition to the TT itself ». L'ID 7 est celui de
    // l'initiateur (octet de sélection $8x du banc et des pilotes) : mount le refuse.
    // Même règle sur Falcon : EmuTOS et TOS 4 prennent l'ID 7 par défaut (NVRAM).
    static constexpr int kInitiatorId = 7;
    bool mount(const std::string& path, int target = 0);
    bool unmount();                  // toutes les cibles
    bool unmount(int target);
    const std::string& mountedPath(int target = 0) const { return disks_.mountedPath(target); }
    uint32_t imageFingerprint(int target = 0) const { return disks_.imageFingerprint(target); }
    int partitionCount() const { return disks_.partitionCount(); }
    bool anyImage() const { return disks_.anyImage(); }
    void setWriteOverlay(bool enabled, bool writeBack = true) { disks_.setWriteOverlay(enabled, writeBack); }
    bool setOverlayOrigin(const std::string& origin, int target = 0) { return disks_.setOverlayOrigin(target, origin); }
    bool setOverlayStandalone(int target = 0) { return disks_.setOverlayStandalone(target); }
    // Les disques, pour la partie disques durs d'un état autonome (Machine).
    Acsi& disks() { return disks_; }
    const Acsi& disks() const { return disks_; }
    std::size_t overlayBytes() const { return disks_.overlayBytes(); }

    // RESET de la puce : registres effacés, sans RST sur le bus ([B] Design Manual § 5,
    // broche RESET). Les cibles reprennent aussi au repos (choix historique du TT, [F] :
    // sur le fer une cible en cours de commande ne voit pas ce reset).
    void resetChip();

    // Registres 0-7 (A2-A0). La lecture du registre 7 acquitte l'IRQ.
    uint8_t readReg(unsigned reg);
    void writeReg(unsigned reg, uint8_t value);
    bool irq() const { return irq_; }

    // --- Côté DMA (DRQ/DACK) --------------------------------------------------------
    // Vrai quand la puce demande un transfert DMA : mode DMA d'initiateur, départ DMA
    // écrit (registre 5 ou 7), phase de données conforme au TCR. `send` = DATA OUT.
    bool dmaRequest(bool& send) const;
    // Octets que la cible attend encore ou a encore à rendre dans cette phase de données.
    uint32_t dmaBytesLeft() const;
    uint8_t dmaIn();                 // un octet DATA IN (DACK + IOR)
    void dmaOut(uint8_t value);      // un octet DATA OUT (DACK + IOW)
    // Signal EOP au dernier octet ([B] Design Manual § 8.2) : END OF DMA, IRQ si
    // ENABLE EOP INTERRUPT. Le TT le produit en fin de compte ; le Falcon le tient inactif.
    void endOfProcess();
    bool inDataPhase() const { return phase_ == Phase::DataIn || phase_ == Phase::DataOut; }

    // --- États ------------------------------------------------------------------------
    // Libellés des contrôles (message d'erreur visible) : « TT SCSI » ou « Falcon SCSI ».
    struct Labels {
        const char *writeMode, *media, *access, *size, *changed, *protocol, *bounds;
    };
    static const Labels kTtLabels, kFalconLabels;
    void serializeIdentity(StateArchive& ar, const Labels& labels) const;
    // Disques, puis registres et protocole jusqu'à endOfDma_ : l'ordre est celui du format
    // d'état historique du TT (TtScsi::serialize y intercale son DMAC).
    void serializeChip(StateArchive& ar);
    void serializeOffset(StateArchive& ar);
    void checkState(StateArchive& ar, const Labels& labels) const;
    // Section « falcon-scsi » : la puce sans DMAC (le DMA du Falcon est dans « fdc »).
    void serializeFalcon(StateArchive& ar) { serializeChip(ar); serializeOffset(ar); checkState(ar, kFalconLabels); }

private:
    enum class Phase : uint8_t {
        DataOut = 0, DataIn = 1, Command = 2, Status = 3, MessageOut = 6, MessageIn = 7, Free
    };
    enum class Direction : uint8_t { None, Send, Receive };

    void select();
    void transferByte(uint8_t value);
    void checkPhaseInterrupt();
    void changePhase(Phase phase);
    bool phaseMatch() const;
    uint8_t data() const;

    Acsi disks_;
    Phase phase_ = Phase::Free;
    Direction direction_ = Direction::None;
    uint8_t output_ = 0, input_ = 0, icr_ = 0, mode_ = 0, tcr_ = 0, selectEnable_ = 0;
    uint8_t opcode_ = 0, commandBytes_ = 0, target_ = 0, initiatorMask_ = 0;
    bool arbitration_ = false, selecting_ = false, acknowledged_ = false;
    bool irq_ = false, busyError_ = false, endOfDma_ = false;
    uint32_t offset_ = 0;
};
