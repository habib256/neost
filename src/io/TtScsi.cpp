#include "io/TtScsi.hpp"

#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/StateArchive.hpp"
#include "io/Mfp.hpp"

#include <algorithm>

namespace {
constexpr uint8_t kDmaWrite = 0x01, kDmaEnable = 0x02, kDmaComplete = 0x40, kDmaBusError = 0x80;
}

void TtScsi::resetDmac() {
    pointer_ = count_ = 0;
    dmaControl_ = 0;
    residue_.fill(0);
}

void TtScsi::syncIrq(Bus& bus) const {
    if (!bus.mfpTt) return;
    // [B] Atari TT030 Computer Field Service Manual, C302483-001 rev. B, §3 « SCSI TEST » : deux IRQ distinctes au MFP2.
    // [C] Linux v6.1, drivers/scsi/atari_scsi.c: IRQ NCR sur front montant.
    const bool ncrChanged = bus.mfpTt->setTtGpipLine(7, irq());
    const bool dmaChanged = bus.mfpTt->setTtGpipLine(5, !(dmaControl_ & (kDmaComplete | kDmaBusError)));
    if ((ncrChanged || dmaChanged) && bus.cpu) bus.cpu->updateIpl();
}

void TtScsi::runDma(Bus& bus) {
    bool send = false;
    // [F] Un b ou un z resté posé ne bloque pas un nouveau DMA : aucune pièce ne le dit. Tranché par un transfert
    //     lancé sur un TT sans relire $FF8715 après le précédent.
    if (!(dmaControl_ & kDmaEnable) || !count_ ||
        !dmaRequest(send) || send != bool(dmaControl_ & kDmaWrite)) return;
    const bool receive = !send;

    const uint32_t length = std::min(count_, dmaBytesLeft());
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
    // [B] Atari, « Design Specification for the TT DMAC », texte non daté (techpubs,
    //     PGSTREAM/TEXT/TTDMA.TXT, sha256 ca6389ff…) : en entrée, le DMAC demande le bus dès
    //     qu'un mot long est assemblé et en transfère un, ou deux si le suivant est prêt ; en
    //     sortie, il en lit deux d'emblée, puis recharge dès qu'une place se libère. Un à trois
    //     octets de fin restent dans le registre de résidu.
    // [F] Transfert bloc synchrone : cette suite de demandes n'est pas datée ici.
    // [B] Atari Microsystems, reprises TT030, dessin CA400961 rév. K, f. 1 « REWORK PROCEDURE »
    //     (TT030_Board_Rework_Schematic_undated.pdf p. 3, SHA-256 01cec25e…) : ECO 1322 (fab
    //     B.1), l'octroi du MCU (U206-43) passe par U110 (74F04) et la bascule U712 (74LS74,
    //     br. 12/13 → Q̄ br. 8) avant le BGI du DMAC SCC (U900-83), horloge = RP204-6 (copie de
    //     CLK16) inversée par U907 (74LS86, br. 2 au VCC) ; ECO 1323 (fab D), même montage entre le
    //     BGO du DMAC SCC (U900-81) et le BGI du DMAC SCSI (UA00-83), horloge = U309-8 (CLK2,
    //     schéma C301762-001 f. 3) inversée par U907.
    // [F] Non modélisé : NeoST n'arbitre pas le bus au cycle, l'octroi rééchantillonné (un demi à
    //     un cycle de CLK16 ou de CLK2 de plus) n'a pas de date ici. Tranché par : le délai BG → BGACK
    //     du DMAC relevé sur une carte reprise.
    const uint32_t end = pointer_ + length;
    const uint32_t trailing = std::min(length, end & 3u);
    for (uint32_t i = 0; i < length; ++i) {
        if (send) {
            dmaOut(ram[i]);
        } else {
            const uint8_t value = dmaIn();
            const unsigned lane = (pointer_ + i) & 3;
            residue_[lane] = value;
            if (i < length - trailing) ram[i] = value;
        }
    }
    pointer_ = end;
    count_ -= length;
    if (!count_) {
        // [B] Même manuel, § II.6.1, p. 11 : « The DMA is automatically disabled by
        //     reaching the terminal count. »
        // [B] TTDMA.TXT, « abc0 00de » : le bit 5 signale une demande reçue après le compte nul. Il
        //     reste à 0 ici : le DMAC tire EOP sur le dernier octet, et le 5380 ne lève plus DRQ.
        dmaControl_ = uint8_t((dmaControl_ | kDmaComplete) & ~kDmaEnable);
        endOfProcess();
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
    const unsigned reg = (addr >> 1) & 7;
    const uint8_t value = readReg(reg);
    if (reg == 7) syncIrq(bus);   // lecture RPI : IRQ acquittée
    return value;
}

void TtScsi::write(Bus& bus, uint32_t addr, uint8_t value) {
    if (addr < 0xFF8780u) {
        const unsigned reg = addr - 0xFF8700u;
        if (reg < 16 && (reg & 1)) {
            uint32_t& dst = reg < 8 ? pointer_ : count_;
            const unsigned shift = 24 - ((reg & 7) / 2) * 8;
            const uint32_t before = dst;
            dst = (dst & ~(0xFFu << shift)) | (uint32_t(value) << shift);
            // [A] rapporté : essais de N. Pomarède et C. Zietz sur un TT, Hatari ad468db6 (21 décembre 2026) : DMA
            //     armé, un compte mis à zéro par le CPU pose z, même entre deux octets d'une nouvelle valeur.
            if (reg >= 8 && (dmaControl_ & kDmaEnable) && before && !count_) {
                dmaControl_ |= kDmaComplete;
                syncIrq(bus);
            }
        } else if (reg == 21) {
            // [B] TTDMA.TXT (sha256 ca6389ff…), carte des registres : b et z « cleared by read », le dépassement seul
            //     « cleared by read or write ». [A] rapporté : même essai sur TT, l'écriture garde les bits 6 et 7.
            dmaControl_ = uint8_t((dmaControl_ & (kDmaComplete | kDmaBusError)) | (value & (kDmaWrite | kDmaEnable)));
            if (dmaControl_ & kDmaEnable) runDma(bus);
            syncIrq(bus);
        }
        return;
    }

    if (!(addr & 1)) return;
    writeReg((addr >> 1) & 7, value);
    runDma(bus);
    syncIrq(bus);
}

void TtScsi::serialize(StateArchive& ar) {
    serializeChip(ar);
    ar(pointer_); ar(count_);
    serializeOffset(ar);
    ar(dmaControl_); ar(residue_);
    checkState(ar, kTtLabels);
}
