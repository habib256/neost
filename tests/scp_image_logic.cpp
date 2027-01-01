// scp_image_logic.cpp — autotest du décodeur SCP (io/ScpImage) sur des images forgées : aucune image commerciale.
// Une piste MFM est encodée en cellules, puis en intervalles de flux, rangés selon la spécification v2.5 de Jim Drew.
#include "TestTemp.hpp"
#include "core/Bus.hpp"
#include "core/YM2149.hpp"
#include "io/Fdc.hpp"
#include "io/Mfp.hpp"
#include "io/ScpImage.hpp"
#include "io/KryoFlux.hpp"
#include "io/StxImage.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

namespace {
struct Checks {
    int count = 0, failures = 0;
    void equal(const char* label, long long got, long long expected) {
        ++count;
        if (got == expected) return;
        ++failures;
        std::fprintf(stderr, "[scp] FAIL %s: got %lld, expected %lld\n", label, got, expected);
    }
};

using Cells = std::vector<uint8_t>;

struct Mfm {
    Cells cells;
    void byte(uint8_t v) {
        for (int k = 7; k >= 0; --k) {
            const uint8_t d = (v >> k) & 1, previous = cells.empty() ? 0 : cells.back();
            cells.push_back(!d && !previous);
            cells.push_back(d);
        }
    }
    void raw(uint16_t v) { for (int k = 15; k >= 0; --k) cells.push_back((v >> k) & 1); }
    void fill(int n, uint8_t v) { while (n-- > 0) byte(v); }
    void field(const std::vector<uint8_t>& body) {
        fill(12, 0);
        for (int i = 0; i < 3; ++i) raw(0x4489);
        std::vector<uint8_t> all = {0xA1, 0xA1, 0xA1};
        all.insert(all.end(), body.begin(), body.end());
        const uint16_t crc = ipf::crc16Ccitt(all.data(), all.size());
        for (uint8_t b : body) byte(b);
        byte(uint8_t(crc >> 8));
        byte(uint8_t(crc));
    }
};

uint8_t payload(int cylinder, int sector, int i) { return uint8_t(cylinder * 31 + sector * 7 + i); }

// Piste de `bytes` octets MFM. `shift` la fait tourner : un secteur passe alors à cheval sur l'index.
Cells makeTrack(int cylinder, int head, int sectors, std::size_t bytes, std::size_t shift = 0) {
    Mfm m;
    m.fill(60, 0x4E);
    for (int s = 1; s <= sectors; ++s) {
        m.field({0xFE, uint8_t(cylinder), uint8_t(head), uint8_t(s), 2});
        m.fill(22, 0x4E);
        std::vector<uint8_t> data = {0xFB};
        for (int i = 0; i < 512; ++i) data.push_back(payload(cylinder, s, i));
        m.field(data);
        m.fill(40, 0x4E);
    }
    while (m.cells.size() < bytes * 16) m.byte(0x4E);
    m.cells.resize(bytes * 16);
    std::rotate(m.cells.begin(), m.cells.begin() + std::ptrdiff_t(shift * 16), m.cells.end());
    return m.cells;
}

struct Shape {
    uint32_t duration = 8'000'000;                 // tour, en unités de 25 ns
    unsigned resolution = 1;                       // multiple de 25 ns
    uint8_t flags = 0x01, width = 0, heads = 0, revolutions = 0;
    bool checksum = true;
};

void put(std::vector<uint8_t>& v, std::size_t at, uint32_t x) { for (int k = 0; k < 4; ++k) v[at + std::size_t(k)] = uint8_t(x >> (8 * k)); }

// tracks[i].first = numéro de piste SCP ; second = cellules de chaque tour.
std::vector<uint8_t> buildScp(const std::vector<std::pair<unsigned, std::vector<Cells>>>& tracks, const Shape& shape = {}) {
    std::vector<uint8_t> out(16 + 4 * 168, 0);
    std::memcpy(out.data(), "SCP", 3);
    const std::size_t turns = tracks.front().second.size();
    out[3] = 0x25; out[4] = 0x15;
    out[5] = shape.revolutions ? shape.revolutions : uint8_t(turns);
    out[6] = uint8_t(tracks.front().first); out[7] = uint8_t(tracks.back().first);
    out[8] = shape.flags; out[9] = shape.width; out[10] = shape.heads; out[11] = uint8_t(shape.resolution - 1);
    for (const auto& [index, revs] : tracks) {
        const std::size_t at = out.size();
        put(out, 16 + 4 * index, uint32_t(at));
        out.insert(out.end(), {'T', 'R', 'K', uint8_t(index)});
        out.resize(out.size() + 12 * turns);
        for (std::size_t turn = 0; turn < turns; ++turn) {
            const auto& cells = revs[turn];
            const std::size_t from = out.size();
            uint64_t last = 0;
            for (std::size_t i = 0; i < cells.size(); ++i) {
                if (!cells[i]) continue;
                // Transition au milieu de sa cellule.
                const uint64_t now = (2 * i + 1) * shape.duration / (2 * cells.size()) / shape.resolution;
                uint64_t gap = now - last;
                last = now;
                for (; gap > 0xFFFF; gap -= 0x10000) out.insert(out.end(), {0, 0});
                out.push_back(uint8_t(gap >> 8));
                out.push_back(uint8_t(gap));
            }
            put(out, at + 4 + 12 * turn, shape.duration);
            put(out, at + 8 + 12 * turn, uint32_t((out.size() - from) / 2));
            put(out, at + 12 + 12 * turn, uint32_t(from - at));
        }
    }
    if (shape.checksum) {
        uint32_t sum = 0;
        for (std::size_t i = 16; i < out.size(); ++i) sum += out[i];
        put(out, 12, sum);
    }
    return out;
}

// Secteurs dont l'ID, le CRC et les données sont justes, sur le tour demandé.
int goodSectors(std::vector<scp::Turn> turns, std::size_t turn, int cylinder, int head) {
    StxImage image;
    if (turn >= turns.size() || !image.parse(std::move(turns[turn].stx))) return -1;
    const auto* track = image.findTrack(cylinder, head);
    if (!track) return -2;
    int good = 0;
    for (const auto& s : track->sectors) {
        bool ok = s.pData && !(s.fdcStatus & (StxImage::FLAG_CRC | StxImage::FLAG_RNF)) && s.idTrack == cylinder && s.idHead == head;
        for (int i = 0; ok && i < 512; ++i) ok = s.pData[i] == payload(cylinder, s.idSector, i);
        good += ok;
    }
    return good;
}
}  // namespace

int testScpImage() {
    Checks t;
    std::vector<scp::Turn> turns;
    std::string err, warning;
    ipf::StxStats stats;
    auto read = [&](const std::vector<uint8_t>& raw) {
        err.clear(); warning.clear();
        return scp::toTurns(raw, turns, &stats, &err, &warning);
    };

    const Cells plain = makeTrack(3, 1, 9, 6250);
    const auto base = buildScp({{7, {plain, plain, plain}}});
    t.equal("three turns accepted", read(base), 1);
    t.equal("turn count", long(turns.size()), 3);
    t.equal("no warning", long(warning.size()), 0);
    for (std::size_t i = 0; i < 3; ++i) t.equal("nine sectors on track 3 side 1", goodSectors(turns, i, 3, 1), 9);
    t.equal("stats count the first turn", stats.sectors, 9);

    // Retirer quelques transitions dans les données du premier secteur.
    auto weak = plain;
    std::fill_n(weak.begin() + 140 * 16, 9, 0);
    t.equal("short gap", read(buildScp({{7, {weak}}})), 1);
    t.equal("one weak sector", stats.fuzzySectors, 1);
    t.equal("eight intact sectors", goodSectors(turns, 0, 3, 1), 8);
    if (!turns.empty() && !turns.front().revs.empty()) {
        const auto& rev = turns.front().revs.front();
        t.equal("sector mask", long(rev.weakFields.size()), 1);
        t.equal("track mask", std::any_of(rev.readTrackStable.begin(), rev.readTrackStable.end(),
                                           [](uint8_t b) { return b != 255; }), 1);
    }
    t.equal("captured variation", read(buildScp({{7, {weak, plain}}})), 1);
    t.equal("no inferred mask on multiple turns", stats.fuzzySectors, 0);
    t.equal("intact second turn", goodSectors(turns, 1, 3, 1), 9);

    // La vitesse et la résolution de la capture ne changent pas le disque.
    for (const Shape& shape : {Shape{6'666'667, 1, 0x05}, Shape{8'000'000, 2}, Shape{7'760'000, 1}, Shape{8'240'000, 1}}) {
        t.equal("capture speed or resolution", read(buildScp({{0, {makeTrack(0, 0, 9, 6250)}}}, shape)), 1);
        t.equal("sectors at another speed", goodSectors(turns, 0, 0, 0), 9);
        t.equal("one turn is enough", long(turns.size()), 1);
        t.equal("turn normalised to 300 rpm", turns[0].revs[0].bytes, 6250);
    }
    // Piste longue et piste courte : le séparateur suit la cadence écrite.
    for (std::size_t bytes : {6080u, 6420u}) {
        t.equal("written speed", read(buildScp({{0, {makeTrack(0, 0, 9, bytes)}}})), 1);
        t.equal("sectors at another written speed", goodSectors(turns, 0, 0, 0), 9);
    }
    t.equal("high density", read(buildScp({{0, {makeTrack(0, 0, 18, 12500), makeTrack(0, 0, 18, 12500)}}})), 1);
    t.equal("eighteen sectors", goodSectors(turns, 1, 0, 0), 18);
    t.equal("captured density", turns[0].revs[0].capturedDensity, 2);

    // Secteur à cheval sur l'index : sa suite vient du tour suivant, ou du premier après le dernier.
    for (std::size_t shift : {400u, 130u, 61u, 75u}) {
        const Cells across = makeTrack(0, 0, 9, 6250, shift);
        t.equal("rotated track", read(buildScp({{0, {across, across}}})), 1);
        t.equal("sector across the index, first turn", goodSectors(turns, 0, 0, 0), 9);
        t.equal("sector across the index, last turn", goodSectors(turns, 1, 0, 0), 9);
    }

    // Un octet qui change d'un tour à l'autre reste changeant : le CRC n'est juste que sur un tour.
    Cells changed = plain;
    for (std::size_t i = 16 * 400; i < 16 * 402; ++i) changed[i] = i % 4 == 1;
    t.equal("changing turns", read(buildScp({{7, {plain, changed}}})), 1);
    t.equal("first turn intact", goodSectors(turns, 0, 3, 1), 9);
    t.equal("second turn has one bad sector", goodSectors(turns, 1, 3, 1), 8);

    // Longue plage sans transition : mots nuls de 65 536 unités.
    Cells gap = plain;
    std::fill(gap.end() - 1600, gap.end() - 100, uint8_t(0));
    t.equal("long area without flux", read(buildScp({{7, {gap}}})), 1);
    t.equal("sectors around the empty area", goodSectors(turns, 0, 3, 1) >= 8, 1);

    // Une face, pistes absentes, et octets étrangers après la dernière piste annoncée.
    auto odd = buildScp({{1, {makeTrack(0, 1, 9, 6250)}}, {5, {makeTrack(2, 1, 9, 6250)}}}, Shape{8'000'000, 1, 1, 0, 2});
    put(odd, 16 + 4 * 166, 0x1234);
    t.equal("single side", read(odd), 1);
    t.equal("stray table entry only breaks the checksum", warning == "checksum mismatch", 1);
    t.equal("cylinder 2 side 1", goodSectors(turns, 0, 2, 1), 9);
    t.equal("side 0 absent", goodSectors(turns, 0, 2, 0), -2);

    // Refus.
    auto refused = [&](const char* label, const std::function<void(std::vector<uint8_t>&)>& damage) {
        auto raw = base;
        damage(raw);
        t.equal(label, read(raw), 0);
        t.equal("refusal says why", err.empty(), 0);
        t.equal("refusal leaves nothing", long(turns.size()), 0);
    };
    const std::size_t at = 16 + 4 * 168;
    refused("no revolution", [](auto& v) { v[5] = 0; });
    refused("eight-bit flux", [](auto& v) { v[9] = 8; });
    refused("extended mode", [](auto& v) { v[8] |= 0x40; });
    refused("no track", [](auto& v) { put(v, 16 + 28, 0); });
    refused("track header outside", [](auto& v) { put(v, 16 + 28, uint32_t(v.size() - 3)); });
    refused("bad track signature", [&](auto& v) { v[at] = 'X'; });
    refused("bad track number", [&](auto& v) { v[at + 3] = 8; });
    refused("flux offset outside", [&](auto& v) { put(v, at + 12, 0xFFFFFFF0u); });
    refused("flux length outside", [&](auto& v) { put(v, at + 8, 0x7FFFFFFFu); });
    refused("revolution too short", [&](auto& v) { put(v, at + 4, 1000); });
    refused("truncated file", [](auto& v) { v.resize(v.size() - 4); });
    refused("truncated header", [](auto& v) { v.resize(200); });
    auto bad = base;
    bad.back() ^= 1;
    t.equal("bad checksum is readable", read(bad), 1);
    t.equal("bad checksum is reported", warning == "checksum mismatch", 1);
    t.equal("fingerprint follows the content", scp::fingerprint(bad) == scp::fingerprint(base), 0);
    t.equal("fingerprint is stable", scp::fingerprint(base) == scp::fingerprint(std::vector<uint8_t>(base)), 1);

    // Montage par le contrôleur : compagnon d'écriture, fichier intact, refus d'un faux .scp.
    std::error_code ec;
    const auto dir = neost::testtmp::root(ec) / "neost-selftest-scp";
    std::filesystem::create_directories(dir, ec);
    auto write = [&](const char* name, const std::vector<uint8_t>& v) {
        const auto path = (dir / name).string();
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
        return path;
    };
    Bus bus{512 * 1024};
    YM2149 psg;
    Mfp mfp;
    Fdc fdc{bus, psg, mfp};
    const auto path = write("Disk.scp", buildScp({{0, {makeTrack(0, 0, 9, 6250)}}, {1, {makeTrack(0, 1, 9, 6250)}}}));
    t.equal("mounted", fdc.loadImage(path, 0), 1);
    t.equal("companion file", Fdc::imageCompanionPath(path) == (dir / "Disk.wd1772").string(), 1);
    t.equal("plain file named .scp", fdc.loadImage(write("Fake.scp", std::vector<uint8_t>(737280, 0)), 1), 0);
    // Deux impulsions hors bande après les données. Le deuxième index tombe
    // entre la dernière transition et la fin du tour. Inclure les trois NOP.
    auto stream = [](const Cells& cells) {
        Cells data{8, 9, 0, 10, 0, 0};
        unsigned last = 0;
        for (unsigned i = 0; i < cells.size(); ++i) {
            if (!cells[i]) continue;
            const unsigned now = i * 48 + 24, gap = now - last;
            if (gap > 255) data.push_back(uint8_t(gap >> 8));
            data.push_back(uint8_t(gap));
            last = now;
        }
        const unsigned pos = unsigned(data.size());
        for (unsigned i : {0u, 1u}) {
            data.insert(data.end(), {13, 2, 12, 0});
            const auto off = data.size();
            data.resize(off + 12);
            put(data, off, i ? pos : 6);
            put(data, off + 4, i ? 4800000 - last : 0);
        }
        data.insert(data.end(), {13, 3, 8, 0});
        data.resize(data.size() + 8);
        put(data, data.size() - 8, pos);
        data.insert(data.end(), {13, 13, 13, 13});
        return data;
    };
    auto bytes = stream(makeTrack(0, 0, 9, 6250));
    const auto first = write("track00.0.raw", bytes);
    write("track00.1.raw", stream(makeTrack(0, 1, 9, 6250)));
    Cells converted;
    t.equal("raw hard disk is distinct", kryoflux::isFirstTrack("disk.raw"), 0);
    t.equal("one entry per set", kryoflux::isFirstTrack("track00.1.raw"), 0);
    t.equal("STREAM conversion", kryoflux::load(first, converted, err) && read(converted), 1);
    for (int side : {0, 1}) t.equal("STREAM sectors", goodSectors(turns, 0, 0, side), 9);
    t.equal("STREAM side alone refused", fdc.loadImage((dir / "track00.1.raw").string(), 1), 0);
    t.equal("STREAM mount", fdc.loadImage(first, 1), 1);
    t.equal("STREAM companion", Fdc::imageCompanionPath(first) == first + ".wd1772", 1);
    bytes[bytes.size() - 8] = 1;
    write("track00.1.raw", bytes);
    t.equal("transfer failure", kryoflux::load(first, converted, err), 0);
    write("track00.1.raw", {13, 2, 12, 0, 0});
    t.equal("short index block", kryoflux::load(first, converted, err), 0);
    std::filesystem::remove_all(dir, ec);

    std::printf("[scp] %d checks, %d FAIL\n", t.count, t.failures);
    return t.failures;
}
