// =============================================================================
//  Rewind.cpp — Anneau d'états du retour arrière. Voir Rewind.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Rewind.hpp"

#include <algorithm>
#include <set>

#include "core/Machine.hpp"

void Rewind::setEnabled(bool on) {
    enabled_ = on;
    if (!on) clear();
}

void Rewind::clear() {
    ring_.clear();
    since_ = 0;
    justRestored_ = false;
}

const char* Rewind::blocker(const Machine& m) {
    if (m.gemdos.active())   return "GEMDOS hard disk mounted";
    if (m.fdc.acsiActive())  return "ACSI hard disk mounted";
    // TT et Falcon : même règle pour le 5380 et l'IDE (le retour arrière ne revient pas sur
    // les secteurs écrits dans l'image, que le TOS repris croirait encore dans leur état
    // d'avant). Le 5380 du TT et celui du Falcon partagent le même objet `bus.ttScsi`.
    const MachineType type = m.machineType();
    if (type == MachineType::Tt || type == MachineType::Falcon)
        if (m.bus.ttScsi.disks().anyEnabled()) return "SCSI hard disk mounted";
    if (type == MachineType::Falcon && m.ide.disks().anyEnabled()) return "IDE hard disk mounted";
    if (m.ultraSatanEnabled()) return "UltraSatan enabled";
    if (m.isp1160.enabled())
        for (unsigned port = 0; port < 2; ++port)
            if (m.isp1160.device(port).kind() == UsbDevice::Kind::Storage)
                return "USB storage attached";
    return nullptr;
}

std::size_t Rewind::bytes() const {
    std::size_t total = 0;
    std::set<const Fdc::MediaCopy*> seen;      // une copie partagée ne compte qu'une fois
    for (const Snap& s : ring_) {
        total += s.state.size();
        for (const auto& disk : s.disk)
            if (disk && seen.insert(disk.get()).second) total += Fdc::mediaCopyBytes(*disk);
    }
    return total;
}

void Rewind::trim() {
    while (ring_.size() > 1 && bytes() > budget_) ring_.pop_front();
}

void Rewind::onFrame(Machine& m) {
    if (!enabled_) return;
    justRestored_ = false;
    if (blocker(m)) { clear(); return; }
    if (since_ < interval_) ++since_;
    if (since_ < interval_) return;
    if (m.fdc.stxCommandActive()) return;      // réessai à la trame suivante
    if (m.parkedInInstruction()) return;       // instruction garée (blit HOG) : idem

    Snap snap;
    if (!m.saveState(snap.state)) return;
    snap.stxWrites = m.fdc.stxWrites();
    for (int drive = 0; drive < 2; ++drive) {
        const auto* previous = ring_.empty() ? nullptr : &ring_.back().disk[drive];
        if (previous && *previous
            && Fdc::mediaCopyGeneration(**previous) == m.fdc.mediaGeneration(drive))
            snap.disk[drive] = *previous;
        else
            snap.disk[drive] = m.fdc.copyMedia(drive);
    }
    ring_.push_back(std::move(snap));
    ++taken_;
    since_ = 0;
    trim();
}

bool Rewind::stepBack(Machine& m, std::string* why) {
    auto fail = [&](const char* reason) {
        if (why) *why = reason;
        return false;
    };
    if (!enabled_) return fail("Rewind is off");
    if (const char* reason = blocker(m)) return fail(reason);
    // Instruction garée : charger un état par-dessus couperait le blit sans reset, et
    // la reprise viendrait ensuite. Refusé tant qu'elle dure (avant toute remontée de média).
    if (m.parkedInInstruction()) return fail("Not during a long blitter transfer");

    // Une écriture STX n'est pas réversible : ce qui la précède n'est plus accessible.
    const uint64_t stx = m.fdc.stxWrites();
    ring_.erase(std::remove_if(ring_.begin(), ring_.end(),
                               [&](const Snap& s) { return s.stxWrites != stx; }),
                ring_.end());
    if (ring_.empty()) return fail("Nothing to rewind");

    // L'instantané tout juste pris (ou tout juste restauré) ne ramènerait nulle part :
    // on recule au précédent. Sans cela, un second appui resterait sur place.
    // Le retrait n'a lieu qu'UNE FOIS la cible acceptée (plus bas) : retiré d'emblée,
    // chaque appui sur un état refusé rognait l'anneau d'un instantané.
    if (justRestored_ && ring_.size() == 1) return fail("Nothing to rewind");
    const bool skipLast = ring_.size() > 1 && (since_ == 0 || since_ < interval_ / 2);
    const Snap& target = skipLast ? ring_[ring_.size() - 2] : ring_.back();
    // L'en-tête AVANT le média : restoreMedia réécrit l'image et son fichier hôte, et un
    // état refusé ensuite (clé, carte réseau ou cartouche changée depuis la capture)
    // laissait une disquette du passé sous un TOS au présent — FAT en cache périmée.
    // L'anneau est GARDÉ : rebrancher la clé ou la cartouche rend ces instantanés
    // de nouveau valides.
    if (!m.stateHeaderOk(target.state.data(), target.state.size()))
        return fail("State refused");
    if (!m.fdc.restoreMediaPair(target.disk[0].get(), target.disk[1].get(), [&] {
            return m.loadState(target.state.data(), target.state.size());
        }))
        return fail(m.lastStateError().empty() ? "Floppy image is unavailable or incompatible"
                    : m.lastLoadReset() ? "State refused; the machine was reset" : "State refused");
    if (skipLast) ring_.pop_back();
    since_ = 0;
    justRestored_ = true;
    return true;
}
