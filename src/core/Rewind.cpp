// =============================================================================
//  Rewind.cpp — Anneau d'états du retour arrière. Voir Rewind.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Rewind.hpp"

#include <algorithm>
#include <set>

#include "core/Machine.hpp"
#include "core/Pacing.hpp"

void Rewind::setEnabled(bool on) {
    enabled_ = on;
    if (!on) clear();
}

void Rewind::clear() {
    ring_.clear();
    now_ = 0.0;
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
    std::set<const void*> mounts;              // référence hôte commune aux générations
    std::set<const Fdc::MediaCopy*> seen;      // une copie partagée ne compte qu'une fois
    for (const Snap& s : ring_) {
        total += s.state.size() + s.picture.size() * sizeof(uint32_t);
        for (const auto& disk : s.disk)
            if (disk && seen.insert(disk.get()).second) total += Fdc::mediaCopyBytes(*disk, &mounts);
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
    now_ += double(neost::pacing::frameNanos(m.frameCycles())) * 1e-9;
    if (since_ < interval_) ++since_;
    if (since_ < interval_) return;
    if (m.fdc.stxCommandActive()) return;      // réessai à la trame suivante
    if (m.parkedInInstruction()) return;       // instruction garée (blit HOG) : idem

    Snap snap;
    if (!m.saveState(snap.state)) return;
    snap.stxWrites = m.fdc.stxWrites();
    snap.at = now_;
    const uint32_t* px = m.shifter.pixels();
    const int w = m.shifter.width(), h = m.shifter.height();
    if (pictures_ && px && w >= kPictureW && h >= kPictureH) {
        snap.picture.resize(std::size_t(kPictureW) * kPictureH);
        for (int y = 0; y < kPictureH; ++y)
            for (int x = 0; x < kPictureW; ++x)
                snap.picture[std::size_t(y) * kPictureW + std::size_t(x)] =
                    px[std::size_t((2 * y + 1) * h / (2 * kPictureH)) * std::size_t(w) + std::size_t((2 * x + 1) * w / (2 * kPictureW))];
    }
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

// Une écriture STX n'est pas réversible : ce qui la précède n'est plus accessible.
void Rewind::dropIrreversible(const Machine& m) {
    const uint64_t stx = m.fdc.stxWrites();
    ring_.erase(std::remove_if(ring_.begin(), ring_.end(),
                               [&](const Snap& s) { return s.stxWrites != stx; }),
                ring_.end());
}

bool Rewind::stepBack(Machine& m, std::string* why) {
    if (enabled_ && !blocker(m) && !m.parkedInInstruction()) dropIrreversible(m);
    // L'instantané tout juste pris (ou tout juste restauré) ne ramènerait nulle part :
    // on recule au précédent. Sans cela, un second appui resterait sur place.
    // Le retrait n'a lieu qu'UNE FOIS la cible acceptée (restore) : retiré d'emblée,
    // chaque appui sur un état refusé rognait l'anneau d'un instantané.
    if (enabled_ && (ring_.empty() || (justRestored_ && ring_.size() == 1)) && !blocker(m) && !m.parkedInInstruction()) {
        if (why) *why = "Nothing to rewind";
        return false;
    }
    const bool skipLast = ring_.size() > 1 && (since_ == 0 || since_ < interval_ / 2);
    return restore(m, ring_.size() - (skipLast ? 2 : ring_.empty() ? 0 : 1), why);
}

bool Rewind::stepTo(Machine& m, std::size_t index, std::string* why) {
    if (index < ring_.size() && ring_[index].stxWrites != m.fdc.stxWrites()) {
        if (why) *why = "The floppy has been written since";
        return false;
    }
    return restore(m, index, why);
}

bool Rewind::restore(Machine& m, std::size_t index, std::string* why) {
    auto fail = [&](const char* reason) {
        if (why) *why = reason;
        return false;
    };
    if (!enabled_) return fail("Rewind is off");
    if (const char* reason = blocker(m)) return fail(reason);
    // Instruction garée : charger un état par-dessus couperait le blit sans reset, et
    // la reprise viendrait ensuite. Refusé tant qu'elle dure (avant toute remontée de média).
    if (m.parkedInInstruction()) return fail("Not during a long blitter transfer");
    if (index >= ring_.size()) return fail("Nothing to rewind");
    const Snap& target = ring_[index];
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
    now_ = target.at;
    ring_.erase(ring_.begin() + std::ptrdiff_t(index) + 1, ring_.end());
    since_ = 0;
    justRestored_ = true;
    return true;
}
