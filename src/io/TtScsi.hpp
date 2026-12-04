#pragma once

#include "io/Ncr5380.hpp"

#include <array>
#include <cstdint>

class Bus;
class StateArchive;

// Enveloppe TT du 5380 : DMAC indépendant de l'ACSI ($FF8700-$FF8715), registres de la puce
// en $FF8781-$FF878F, IRQ de la puce sur GPIP7 et du DMAC sur GPIP5 du MFP2. Le cœur (puce,
// bus, cibles) est io/Ncr5380.hpp ; le Falcon l'atteint par le DMA ST en mode HDC
// (io/Fdc.cpp) et n'utilise pas ce DMAC. L'enveloppe hérite du cœur : montage, calques et
// disques s'adressent à elle comme avant la séparation.
class TtScsi : public Ncr5380 {
public:
    // Montage et démontage remettent aussi le DMAC au repos (comportement d'avant).
    bool mount(const std::string& path, int target = 0) { return Ncr5380::mount(path, target) && (resetDmac(), true); }
    bool unmount() { return Ncr5380::unmount() && (resetDmac(), true); }
    bool unmount(int target) { return Ncr5380::unmount(target) && (resetDmac(), true); }
    void reset() { resetChip(); resetDmac(); }
    uint8_t read(Bus& bus, uint32_t addr);
    void write(Bus& bus, uint32_t addr, uint8_t value);
    void syncIrq(Bus& bus) const;
    // Débogueur : pointeur, compte et contrôle du DMAC ($FF8701-$FF8715), sans effet de bord.
    uint32_t dmaPointer() const { return pointer_; }
    uint32_t dmaCount() const { return count_; }
    uint8_t dmaControlReg() const { return dmaControl_; }
    using Ncr5380::serializeIdentity;   // variante à libellés, pour le Falcon
    void serializeIdentity(StateArchive& ar) const { Ncr5380::serializeIdentity(ar, kTtLabels); }
    // Format d'état historique du TT, inchangé par la séparation du cœur.
    void serialize(StateArchive& ar);

private:
    void resetDmac();
    void runDma(Bus& bus);

    uint32_t pointer_ = 0, count_ = 0;
    uint8_t dmaControl_ = 0;
    std::array<uint8_t, 4> residue_{};
};
