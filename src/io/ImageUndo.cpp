// ImageUndo — voir ImageUndo.hpp.
#include "io/ImageUndo.hpp"

#include <set>
#include <sys/types.h>


bool ImageUndo::readBlock(FILE* fp, uint64_t block, std::vector<uint8_t>& out) {
    out.assign(kBlock, 0);
    if (fseeko(fp, static_cast<off_t>(block * kBlock), SEEK_SET) != 0) return false;
    return std::fread(out.data(), 1, kBlock, fp) == kBlock;
}

bool ImageUndo::writeBlock(FILE* fp, uint64_t block, const std::vector<uint8_t>& data) {
    return fseeko(fp, static_cast<off_t>(block * kBlock), SEEK_SET) == 0
        && std::fwrite(data.data(), 1, data.size(), fp) == data.size();
}

void ImageUndo::mark(uint64_t id) {
    if (!on_) return;
    Interval next;
    next.id = id;
    intervals_.push_back(std::move(next));
    trim();
}

void ImageUndo::trim() {
    while (intervals_.size() > 1 && (intervals_.size() > kMaxIntervals || bytes_ > kMaxBytes)) {
        bytes_ -= intervals_.front().bytes;
        intervals_.pop_front();
    }
    Interval& cur = intervals_.back();
    if (bytes_ > kMaxBytes && !cur.broken) {      // l'intervalle courant seul dépasse la borne
        bytes_ -= cur.bytes;
        cur.bytes = 0;
        cur.before.clear();
        cur.broken = true;
    }
}

void ImageUndo::touch(FILE* fp, uint64_t offset, uint64_t len) {
    if (!on_ || !fp || intervals_.empty() || len == 0) return;
    Interval& cur = intervals_.back();
    if (cur.broken) return;
    for (uint64_t b = offset / kBlock, last = (offset + len - 1) / kBlock; b <= last; ++b) {
        if (cur.before.count(b)) continue;
        std::vector<uint8_t> data;
        if (!readBlock(fp, b, data)) {            // bloc court ou illisible : irréversible
            bytes_ -= cur.bytes;
            cur.bytes = 0;
            cur.before.clear();
            cur.broken = true;
            return;
        }
        cur.bytes += kBlock;
        bytes_ += kBlock;
        cur.before.emplace(b, std::move(data));
    }
    trim();
}

bool ImageUndo::can(uint64_t id) const {
    if (!on_) return false;
    std::size_t i = intervals_.size();
    while (i > 0 && intervals_[i - 1].id != id) --i;
    if (i == 0) return false;
    for (std::size_t k = i - 1; k < intervals_.size(); ++k)
        if (intervals_[k].broken) return false;
    return true;
}

bool ImageUndo::rollback(FILE* fp, uint64_t id, Keep* keep) {
    if (!fp || !can(id)) return false;
    std::size_t from = intervals_.size();
    while (intervals_[from - 1].id != id) --from;
    --from;
    std::set<uint64_t> blocks;
    for (std::size_t k = from; k < intervals_.size(); ++k)
        for (const auto& [b, unused] : intervals_[k].before) blocks.insert(b);
    if (keep) {
        keep->used = true;
        keep->present.clear();
        for (uint64_t b : blocks)
            if (!readBlock(fp, b, keep->present[b])) return false;
        keep->intervals = intervals_;
        keep->bytes = bytes_;
    }
    // Du plus récent au plus ancien : le contenu au point `id` est écrit en dernier.
    for (std::size_t k = intervals_.size(); k-- > from;)
        for (const auto& [b, data] : intervals_[k].before) writeBlock(fp, b, data);
    std::fflush(fp);
    while (intervals_.size() > from + 1) {
        bytes_ -= intervals_.back().bytes;
        intervals_.pop_back();
    }
    bytes_ -= intervals_.back().bytes;
    intervals_.back().bytes = 0;
    intervals_.back().before.clear();
    return true;
}

void ImageUndo::restore(FILE* fp, Keep& keep) {
    if (!keep.used) return;
    if (fp && !intervals_.empty()) {
        // Blocs écrits par le seul rejeu : inchangés entre le point et le présent, leur
        // contenu d'avant le rejeu EST le présent.
        for (const auto& [b, data] : intervals_.back().before)
            if (!keep.present.count(b)) writeBlock(fp, b, data);
    }
    if (fp) {
        for (const auto& [b, data] : keep.present) writeBlock(fp, b, data);
        std::fflush(fp);
    }
    intervals_ = std::move(keep.intervals);
    bytes_ = keep.bytes;
    keep = Keep{};
}
