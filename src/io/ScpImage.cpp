// ScpImage.cpp — lecture du conteneur SCP et séparateur de données du WD1772.
//
// Conteneur : « SuperCard Pro Image File Specification v2.5 », Jim Drew, 11 février 2024
// (https://www.cbmstuff.com/downloads/scp/scp_image_specs.txt, sha256 2381f92b…).
//
// Séparateur : adapté de MAME, wd_fdc.cpp @ ce391499d37d, digital_pll_t::get_next_bit,
// license:BSD-3-Clause, copyright-holders:Olivier Galibert (packaging/licenses/THIRD-PARTY.txt).
//
// (c) 2026 VERHILLE Arnaud — projet NeoST (GPL 3).
#include "io/ScpImage.hpp"

#include "util/Crc32.hpp"

#include <algorithm>
#ifndef __EMSCRIPTEN__
#include <atomic>
#include <future>
#include <thread>
#endif
#include <cstring>

namespace scp {
namespace {

constexpr std::size_t kTableOffset = 0x10, kTableEntries = 168;
constexpr unsigned kMaxTurns = 5;                  // « typically, a maximum of five » ; au-delà, ignorés
constexpr uint64_t kTurnPs = 200'000'000'000;      // un tour à 300 tr/min, en picosecondes
constexpr uint64_t kSlotPs = 125'000;              // horloge du WD1772 : 8 MHz
constexpr std::size_t kTailCells = 18'000;         // ID, 43 octets, DAM, 1 024 octets et CRC après l'index

uint32_t le32(const uint8_t* p) { return p[0] | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

struct Revolution {
    uint32_t duration = 0, count = 0;              // unités de 25 ns ; nombre de mots de flux
    const uint8_t* flux = nullptr;
};

// [D] MAME wd_fdc.cpp @ ce391499d37d, digital_pll_t. Une cellule nominale vaut 16 pas d'horloge ; une transition
//     règle la phase et la fréquence sur les pas de la cellule suivante. Les pas sans correction se calculent d'un coup.
class Separator {
public:
    Separator(const std::vector<uint64_t>& edges, uint64_t start, uint64_t slot)
        : edges_(edges), slot_(slot), time_(start) {
        next_ = std::size_t(std::upper_bound(edges.begin(), edges.end(), start) - edges.begin());
    }
    uint64_t time() const { return time_; }

    bool next() {
        const bool any = next_ < edges_.size();
        const uint64_t when = any ? edges_[next_] : 0;
        constexpr uint32_t kNone = 0xFFFF;
        uint32_t seen = kNone;
        unsigned step = 0;
        uint64_t now = time_;
        if (phaseAdd_ | phaseSub_ | freqAdd_ | freqSub_) {
            while (step < 8 && !(counter_ & 0x800)) {
                now += slot_;
                if (seen == kNone && any && now >= when) seen = counter_;
                const unsigned mask = 1u << step++;
                counter_ += (phaseAdd_ & mask) ? 226 : (phaseSub_ & mask) ? 30 : increment_;
                if ((freqAdd_ & mask) && increment_ < 140) ++increment_;
                else if ((freqSub_ & mask) && increment_ > 117) --increment_;
            }
        }
        if (!(counter_ & 0x800)) {
            const uint32_t steps = (0x800 - counter_ + increment_ - 1) / increment_;
            if (seen == kNone && any && when <= now + steps * slot_) {
                const uint64_t at = when <= now + slot_ ? 0 : (when - now + slot_ - 1) / slot_ - 1;
                seen = counter_ + uint32_t(at) * increment_;
            }
            counter_ += steps * increment_;
            now += steps * slot_;
        }
        const bool bit = seen != kNone;
        if (bit) correct(seen);
        else phaseAdd_ = phaseSub_ = freqAdd_ = freqSub_ = 0;
        counter_ &= 0x7FF;
        time_ = now;
        while (next_ < edges_.size() && edges_[next_] <= time_) ++next_;
        return bit;
    }

private:
    void correct(uint32_t seen) {
        static constexpr uint8_t phaseAdd[8] = {0xF, 7, 3, 1, 0, 0, 0, 0}, phaseSub[8] = {0, 0, 0, 0, 1, 3, 7, 0xF};
        static constexpr uint8_t freqAdd[4][8] = {
            {0xF, 7, 3, 1, 0, 0, 0, 0}, {7, 3, 1, 0, 0, 0, 0, 0}, {7, 3, 1, 0, 0, 0, 0, 0}, {}};
        static constexpr uint8_t freqSub[4][8] = {
            {}, {0, 0, 0, 0, 0, 1, 3, 7}, {0, 0, 0, 0, 0, 1, 3, 7}, {0, 0, 0, 0, 1, 3, 7, 0xF}};
        const unsigned slot = (seen >> 8) & 7;
        const bool late = seen & 0x400;
        phaseAdd_ = phaseAdd[slot];
        phaseSub_ = phaseSub[slot];
        if (history_ & 0x80) history_ = late ? 0x80 : 0x83;
        else if (history_ & 0x40) history_ = late ? history_ & 2 : (history_ & 2) | 1;
        freqAdd_ = freqAdd[history_ & 3][slot];
        freqSub_ = freqSub[history_ & 3][slot];
        history_ = uint8_t(late ? (history_ >> 1) | 2 : history_ >> 1);
    }

    const std::vector<uint64_t>& edges_;
    std::size_t next_ = 0;
    uint64_t slot_, time_;
    uint32_t counter_ = 0, increment_ = 128;
    uint8_t history_ = 0x80, phaseAdd_ = 0, phaseSub_ = 0, freqAdd_ = 0, freqSub_ = 0;
};

// Instants des transitions d'un tour, en ps depuis son index, ramenés à 300 tr/min : la vitesse du lecteur de capture,
// 360 tr/min compris, n'est pas une propriété du disque. Un mot nul ajoute 65 536 unités à l'intervalle suivant.
std::vector<uint64_t> edgesOf(const Revolution& rev, unsigned resolution) {
    std::vector<uint64_t> out;
    out.reserve(rev.count);
    uint64_t ticks = 0;
    for (uint32_t i = 0; i < rev.count; ++i) {
        const uint32_t word = uint32_t(rev.flux[2 * i]) << 8 | rev.flux[2 * i + 1];
        ticks += word ? word : 0x10000;
        if (!word) continue;
        const uint64_t units = ticks * resolution;
        if (units > rev.duration) break;           // au-delà de l'index : déjà dans le tour suivant
        out.push_back(units * (kTurnPs / 1000) / rev.duration * 1000);
    }
    return out;
}

// Intervalles MFM : 4, 6 et 8 µs en double densité, 2, 3 et 4 µs en haute densité.
bool looksHighDensity(const std::vector<Revolution>& revs, unsigned resolution) {
    uint32_t fast = 0, slow = 0;
    for (uint32_t i = 0; i < revs[0].count; ++i) {
        const uint32_t ns = (uint32_t(revs[0].flux[2 * i]) << 8 | revs[0].flux[2 * i + 1]) * resolution * 25;
        if (ns >= 1500 && ns < 3400) ++fast;
        else if (ns >= 3400 && ns < 9000) ++slow;
    }
    return fast > slow;
}

void convertTrack(const std::vector<Revolution>& revs, unsigned resolution, unsigned density, int cylinder, int head,
                  std::vector<ipf::CellTrack>& turns) {
    const std::size_t count = revs.size();
    std::vector<std::vector<uint64_t>> perTurn;
    std::size_t total = 0;
    for (const auto& rev : revs) { perTurn.push_back(edgesOf(rev, resolution)); total += perTurn.back().size(); }

    // Le disque continue de tourner : le dernier tour précède le premier et le premier suit le dernier. Le séparateur
    // arrive ainsi calé à l'index, et un secteur à cheval sur l'index garde sa suite.
    std::vector<uint64_t> edges;
    edges.reserve(total + perTurn.front().size() + perTurn.back().size());
    auto append = [&](const std::vector<uint64_t>& from, uint64_t base) { for (uint64_t t : from) edges.push_back(base + t); };
    append(perTurn.back(), 0);
    for (std::size_t i = 0; i < count; ++i) append(perTurn[i], (i + 1) * kTurnPs);
    append(perTurn.front(), (count + 1) * kTurnPs);

    std::vector<uint8_t> cells;
    std::vector<uint64_t> starts;
    std::vector<std::size_t> first;                // première cellule de chaque tour
    const std::size_t expected = std::size_t(kTurnPs / (kSlotPs * 16)) * density;
    cells.reserve(expected * (count + 1));
    starts.reserve(expected * (count + 1));
    Separator separator(edges, kTurnPs - kTurnPs / 16, kSlotPs / density);
    for (;;) {
        const uint64_t at = separator.time();
        if (first.size() <= count && at >= (first.size() + 1) * kTurnPs) first.push_back(cells.size());
        if (first.size() > count && cells.size() >= first[count] + kTailCells + 1) break;
        starts.push_back(at);
        cells.push_back(separator.next() ? ipf::CELL_1 : ipf::CELL_0);
    }

    for (std::size_t turn = 0; turn < count; ++turn) {
        ipf::CellTrack track;
        track.cylinder = cylinder;
        track.head = head;
        track.capturedDensity = density;
        track.singleFluxTurn = count == 1;
        track.noise = perTurn[turn].empty();
        const std::size_t from = first[turn], to = first[turn + 1], end = to + kTailCells;
        track.cells.assign(cells.begin() + std::ptrdiff_t(from), cells.begin() + std::ptrdiff_t(to));
        track.tail.assign(cells.begin() + std::ptrdiff_t(to), cells.begin() + std::ptrdiff_t(end));
        auto ns = [&](std::size_t i) { return (starts[i] - starts[from] + 500) / 1000; };
        track.timeNs.reserve(to - from);
        track.tailNs.reserve(kTailCells);
        for (std::size_t i = from; i < end; ++i) (i < to ? track.timeNs : track.tailNs).push_back(uint16_t(ns(i + 1) - ns(i)));
        turns.push_back(std::move(track));
    }
}

}  // namespace

bool hasHeader(const uint8_t* p, std::size_t n) {
    return n >= kTableOffset && std::memcmp(p, "SCP", 3) == 0;
}

std::vector<uint8_t> fingerprint(const std::vector<uint8_t>& raw) {
    uint64_t hash = 0xCBF29CE484222325u;           // FNV-1a
    for (uint8_t b : raw) hash = (hash ^ b) * 0x100000001B3u;
    std::vector<uint8_t> out = {'S', 'C', 'P'};
    for (uint64_t v : {hash, uint64_t(raw.size()), uint64_t(neost::crc32(raw.data(), raw.size()))})
        for (int shift = 0; shift < 64; shift += 8) out.push_back(uint8_t(v >> shift));
    return out;
}

bool toTurns(const std::vector<uint8_t>& raw, std::vector<Turn>& out, ipf::StxStats* stats, std::string* err,
             std::string* warning) {
    out.clear();
    if (err) err->clear();
    if (warning) warning->clear();
    if (stats) *stats = ipf::StxStats{};
    auto fail = [&](const char* what) { out.clear(); if (err) *err = what; return false; };
    if (!hasHeader(raw.data(), raw.size())) return fail("truncated SCP header");
    if (raw[6] > raw[7] || raw[7] >= kTableEntries) return fail("invalid track range");
    // HxC arrête sa table à la dernière piste annoncée (166 entrées sur les captures locales).
    const std::size_t tableEnd = kTableOffset + 4 * (raw[7] + 1u);
    if (raw.size() < tableEnd) return fail("truncated track table");
    const unsigned stored = raw[5], flags = raw[8], width = raw[9], resolution = raw[11] + 1u;
    if (!stored) return fail("no revolution");
    if (width && width != 16) return fail("unsupported flux width");
    if (flags & 0x40) return fail("extended mode is for hard drives and tapes");
    // Bit 4 : image modifiable, sans somme de contrôle.
    if (const uint32_t expected = le32(&raw[12]); warning && expected && !(flags & 0x10)) {
        uint32_t sum = 0;
        for (std::size_t i = kTableOffset; i < raw.size(); ++i) sum += raw[i];
        if (sum != expected) *warning = "checksum mismatch";
    }

    struct Track { unsigned index; std::vector<Revolution> revs; };
    std::vector<Track> tracks;
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    const std::size_t headerBytes = 4 + 12 * stored;
    // Les entrées après la dernière piste annoncée ne valent rien : HxC y laisse d'autres octets.
    for (unsigned index = raw[6]; index <= raw[7]; ++index) {
        const std::size_t at = le32(&raw[kTableOffset + 4 * index]);
        if (!at) continue;                         // piste absente, ou face non capturée
        if (at < tableEnd || at > raw.size() || raw.size() - at < headerBytes) return fail("invalid track header offset");
        if (std::memcmp(&raw[at], "TRK", 3) != 0 || raw[at + 3] != index) return fail("bad track header");
        ranges.emplace_back(at, at + headerBytes);
        Track track{index, {}};
        for (unsigned i = 0; i < std::min(stored, kMaxTurns); ++i) {
            const uint8_t* entry = &raw[at + 4 + 12 * i];
            Revolution rev{le32(entry), le32(entry + 4), nullptr};
            const std::size_t offset = le32(entry + 8);
            if (!rev.duration && !rev.count) continue;          // tour non capturé
            // 300 et 360 tr/min valent 8 000 000 et 6 666 667 unités.
            if (rev.duration < 4'000'000 || rev.duration > 16'000'000) return fail("revolution time out of range");
            if (offset > raw.size() - at || rev.count > (raw.size() - at - offset) / 2) return fail("flux data outside the file");
            if (rev.count > rev.duration / 20) return fail("too many flux transitions");
            if (rev.count) ranges.emplace_back(at + offset, at + offset + 2 * rev.count);
            rev.flux = raw.data() + at + offset;
            track.revs.push_back(rev);
        }
        if (!track.revs.empty()) tracks.push_back(std::move(track));
    }
    if (tracks.empty()) return fail("no track");
    // Comparer les intervalles en octets, même si les pistes ne sont pas rangées
    // par numéro. Les tours sans transition n'occupent aucun octet.
    std::sort(ranges.begin(), ranges.end());
    for (std::size_t i = 1; i < ranges.size(); ++i)
        if (ranges[i].first < ranges[i - 1].second) return fail("overlapping SCP headers or flux data");

    std::size_t high = 0;
    for (const auto& track : tracks) high += looksHighDensity(track.revs, resolution);
    const unsigned density = 2 * high > tracks.size() ? 2 : 1;

    // Chaque piste garde sa place, même quand les décodages finissent dans le désordre.
    // Ne garder que le résultat compact, jamais les cellules des 168 pistes.
    struct Result { std::vector<Turn> turns; ipf::StxStats stats{}; };
    std::vector<Result> results(tracks.size());
    auto decode = [&](std::size_t i) {
        const auto& track = tracks[i];
        auto& result = results[i];
        std::vector<ipf::CellTrack> turns;
        convertTrack(track.revs, resolution, density, int(track.index / 2), int(track.index & 1), turns);
        std::vector<ipf::CellTrack> single(1);
        for (auto& cells : turns) {
            single.front() = std::move(cells);
            auto& turn = result.turns.emplace_back();
            if (!ipf::toStx(single, turn.stx, &turn.revs, result.turns.size() == 1 ? &result.stats : nullptr))
                return false;
        }
        return true;
    };
#ifndef __EMSCRIPTEN__
    // Borner les tampons simultanés sur téléphone. Le fil appelant participe aussi.
    std::atomic<std::size_t> next{0};
    auto worker = [&] {
        for (;;) {
            const auto i = next.fetch_add(1, std::memory_order_relaxed);
            if (i >= tracks.size()) return true;
            if (!decode(i)) return false;
        }
    };
    const auto workers = std::min({4u, std::thread::hardware_concurrency(), unsigned(tracks.size() / 4)});
    std::vector<std::future<bool>> jobs;
    for (unsigned i = 1; i < workers; ++i) jobs.push_back(std::async(worker));
    bool ok = worker();
    for (auto& job : jobs) if (!job.get()) ok = false;
    if (!ok) return fail("unreadable track");
#else
    for (std::size_t i = 0; i < tracks.size(); ++i)
        if (!decode(i)) return fail("unreadable track");
#endif
    for (auto& result : results) {
        const auto& st = result.stats;
        for (std::size_t turn = 0; turn < result.turns.size(); ++turn) {
            auto& one = result.turns[turn].stx;
            auto& revs = result.turns[turn].revs;
            if (turn == out.size()) out.push_back({std::vector<uint8_t>(one.begin(), one.begin() + 16), {}});
            else ++out[turn].stx[10];
            out[turn].stx.insert(out[turn].stx.end(), one.begin() + 16, one.end());
            for (auto& rev : revs) out[turn].revs.push_back(std::move(rev));
            if (stats && turn == 0) {
                stats->tracks += st.tracks; stats->sectors += st.sectors;
                stats->idCrcErrors += st.idCrcErrors; stats->dataCrcErrors += st.dataCrcErrors;
                stats->noData += st.noData; stats->deleted += st.deleted;
                stats->fuzzySectors += st.fuzzySectors; stats->timedSectors += st.timedSectors;
            }
        }
    }
    return true;
}

}  // namespace scp
