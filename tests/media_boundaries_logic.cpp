// Cent scénarios synthétiques reproductibles, sans ROM, lecteur physique ni fenêtre.
#include "StoredZip.hpp"
#include "TestTemp.hpp"
#include "gui/CodeWheelTable.hpp"
#include "io/KryoFlux.hpp"
#include "io/ScpImage.hpp"
#include "util/ArchiveDisks.hpp"
#include "util/RomProbe.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
struct Cases {
    int count = 0, failures = 0;
    void check(const char* label, bool ok) {
        ++count;
        if (!ok) {
            ++failures;
            std::fprintf(stderr, "[media] FAIL %03d %s\n", count, label);
        }
    }
};

void put(Bytes& v, std::size_t offset, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) v.at(offset + i) = uint8_t(value >> (8 * i));
}
bool writeBytes(const fs::path& path, const Bytes& v) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
    out.close();
    return bool(out);
}

// 01–25. Deux tours courts en nombre de transitions, index et table compacts ou complets.
void scpCases(Cases& t) {
    constexpr unsigned at = 688;
    Bytes base(at + 36);
    base[0] = 'S'; base[1] = 'C'; base[2] = 'P'; base[5] = 2; base[8] = 1;
    put(base, 16, at);
    base[at] = 'T'; base[at+1] = 'R'; base[at+2] = 'K';
    for (unsigned r : {0u, 1u}) {
        put(base, at+4+12*r, 8000000);
        put(base, at+8+12*r, 2);
        put(base, at+12+12*r, 28+4*r);
        base[at+29+4*r] = 160;
        base[at+31+4*r] = 240;
    }
    std::vector<scp::Turn> turns;
    auto run = [&](const char* label, Bytes v, unsigned expected) {
        std::string err;
        ipf::StxStats stats;
        const bool ok = scp::toTurns(v, turns, &stats, &err);
        t.check(label, ok == bool(expected) && turns.size() == expected && err.empty() == ok &&
                       stats.tracks == int(ok));
    };
    auto field = [&](const char* label, unsigned pos, uint32_t value, unsigned expected = 0) {
        auto v = base;
        put(v, pos, value);
        run(label, std::move(v), expected);
    };
    run("two adjacent revolutions", base, 2);
    auto compact = base;
    compact.erase(compact.begin()+20, compact.begin()+at);
    put(compact, 16, 20);
    run("one-entry offset table", compact, 2);
    field("missing only track", 16, 0);
    field("track pointer beyond EOF", 16, UINT32_MAX);
    field("flux inside signature", at+12, 0);
    field("flux inside second descriptor", at+12, 26);
    field("second turn starts in first", at+24, 30);
    field("two turns share last byte", at+24, 31);
    field("flux offset wraps", at+12, UINT32_MAX);
    field("last word truncated", at+20, 3);
    field("zero duration with data", at+4, 0);
    field("duration below limit", at+4, 3999999);
    field("duration at lower limit", at+4, 4000000, 2);
    field("duration at upper limit", at+4, 16000000, 2);
    field("duration above limit", at+4, 16000001);
    field("track number mismatch", at, 0x014b5254);
    auto v = base; v[7] = 168;
    run("track range beyond table", v, 0);
    v = base; v[6] = 1;
    run("descending range", v, 0);
    v = base; v[8] |= 0x40;
    run("extended container", v, 0);
    v = base; v[9] = 16;
    run("explicit word size", v, 2);
    v = base; v[5] = 255;
    run("incomplete descriptor array", v, 0);
    v = base; v.resize(at+28); put(v, at+8, 0); put(v, at+20, 0); put(v, at+24, 28);
    run("index pulses without flux", v, 2);
    std::string err, warning;
    put(v, 12, 123);
    t.check("checksum mismatch reported", scp::toTurns(v, turns, nullptr, &err, &warning) && !warning.empty());
    t.check("warning cleared on reuse", scp::toTurns(base, turns, nullptr, &err, &warning) && warning.empty());
    t.check("error cleared on recovery", !scp::toTurns({}, turns, nullptr, &err) && !err.empty()
            && scp::toTurns(base, turns, nullptr, &err) && err.empty());
}

// 26–50. Les deux index arrivent après les données. Un tour fait 80 × 60 000 échantillons.
void streamCases(Cases& t, const fs::path& dir) {
    Bytes raw;
    for (int i = 0; i < 80; ++i) raw.insert(raw.end(), {12, 0xea, 0x60});
    const auto index = raw.size();
    for (unsigned pos : {0u, unsigned(index)}) {
        raw.insert(raw.end(), {13, 2, 12, 0});
        raw.resize(raw.size()+12);
        put(raw, raw.size()-12, pos);
    }
    const auto end = raw.size();
    raw.insert(raw.end(), {13, 3, 8, 0, 240, 0, 0, 0, 0, 0, 0, 0, 13, 13, 13, 13});
    const auto first = dir / "trace00.0.raw";
    Bytes converted;
    std::string error;
    auto run = [&](const char* label, const Bytes& bytes, bool expected) {
        const bool written = writeBytes(first, bytes);
        const bool ok = written && kryoflux::load(first.string(), converted, error);
        t.check(label, written && ok == expected && (ok ? error.empty() && converted.size() > 752
                : error == first.string()));
    };
    auto change = [&](const char* label, std::size_t offset, uint8_t value) {
        auto bytes = raw;
        bytes[offset] = value;
        run(label, bytes, false);
    };
    run("late index records", raw, true);
    change("index inside flux3 high byte", index+4, 1);
    change("index inside flux3 low byte", index+4, 2);
    change("index past stream", index+20, 241);
    change("duplicate pulse", index+20, 0);
    change("index after its following transition", index+9, 250);
    change("invalid index block size", index+2, 11);
    change("stream-end position", end+4, 239);
    change("transfer buffer failure", end+8, 1);
    change("no index status", end+8, 2);
    change("stream-end size", end+2, 7);
    auto extra = [&](const char* label, Bytes block, bool expected, bool beforeEnd = true) {
        auto v = raw;
        v.insert(v.begin()+std::ptrdiff_t(beforeEnd ? end : end+12), block.begin(), block.end());
        run(label, v, expected);
    };
    extra("invalid stream block", {13,0,0,0}, false);
    extra("duplicate stream end", {13,3,8,0,240,0,0,0,0,0,0,0}, false);
    extra("metadata after stream end", {13,4,2,0,'A',0}, true, false);
    extra("flux after stream end", {17}, false, false);
    extra("valid stream info", {13,1,8,0,240,0,0,0,1,0,0,0}, true);
    extra("inconsistent stream info", {13,1,8,0,241,0,0,0,1,0,0,0}, false);
    extra("unknown length-delimited metadata", {13,77,2,0,12,13}, true);
    auto v = raw; v.resize(end+14);
    run("short EOF header", v, false);
    v = raw; v.resize(index+16);
    run("only one index", v, false);
    v = raw; v.resize(index+25);
    run("partial index", v, false);
    v = raw; v.resize(end); v.push_back(12);
    run("short flux3 after index", v, false);
    v = raw; v.resize(end); v.push_back(0);
    run("short flux2 after index", v, false);
    v = raw; v.resize(end); v.insert(v.end(), {10,0});
    run("short NOP3 after index", v, false);
    const auto sibling = dir / "trace83.1.raw";
    converted = {42};
    t.check("last track failure names it and leaves output intact", writeBytes(first,raw) && writeBytes(sibling,{13})
            && !kryoflux::load(first.string(),converted,error) && error == sibling.string()
            && converted == Bytes{42});
}

// 51–75. Sélection des pistes et des médias d’une même archive, puis relecture du cache.
void archiveCases(Cases& t, const fs::path& dir) {
    using namespace neost::archive;
    using kryoflux::firstTrack;
    t.check("hard disk", firstTrack("hdd.raw").empty());
    t.check("track from another folder", firstTrack("a/b83.1.raw") == "a/b00.0.raw");
    t.check("unsupported cylinder", firstTrack("disk84.0.raw").empty());
    t.check("unsupported side", firstTrack("disk20.2.raw").empty());
    t.check("short stem", firstTrack("0.1.raw").empty());
    t.check("case preserved", firstTrack("disk02.1.RaW") == "disk00.0.RaW");
    t.check("no prefix", neost::romprobe::isFloppyImageName("00.0.raw"));
    t.check("only first track is a disk", !neost::romprobe::isFloppyImageName("disk01.0.raw"));
    t.check("archive of a single flux file", isFloppyArchiveName("track00.0.raw.gz"));
    t.check("gzip of a sibling", !isFloppyArchiveName("track00.1.raw.gz"));
    const auto zip = dir / "input.zip";
    const auto cache = dir / "cache";
    auto extract = [&](const char* label, std::vector<std::string> files, int count,
                       uint32_t size = 32, std::string side = {}, uint32_t lastDeclared = 0) {
        std::vector<std::string> disks{"stale"};
        std::string error;
        const bool written = writeBytes(zip, neost::testzip::sharedZip(files, size, size, lastDeclared));
        const bool ok = written && unpackFloppies(zip.string(), cache.string(), disks, &error);
        bool match = written && ok == (count > 0) && int(disks.size()) == count && error.empty() == ok;
        if (match && ok) {
            const auto root = cachedUnpackDir(zip.string(), cache.string());
            match = disks == unpackedFloppies(root) && (side.empty() || fs::is_regular_file(fs::path(root)/side));
        }
        t.check(label, match);
    };
    extract("orphaned second side", {"a00.1.raw"}, 0);
    extract("both sides in reverse order", {"a00.1.raw","a00.0.raw"}, 1, 32, "a00.1.raw");
    extract("mixed formats", {"disk.st","disk.scp","disk00.0.raw","disk83.1.raw"}, 3, 32, "disk83.1.raw");
    extract("subfolder per disk", {"b/t00.0.raw","a/t00.0.raw","a/t01.0.raw"}, 2, 32, "a/t01.0.raw");
    extract("unrelated raw", {"data.raw"}, 0);
    extract("Mac metadata", {"__MACOSX/track00.0.raw","._disk.scp"}, 0);
    extract("duplicate STREAM entry", {"a00.0.raw","a00.0.raw"}, 0);
    extract("duplicate STREAM sibling", {"b00.0.raw","b02.0.raw","b02.0.raw"}, 0);
    extract("duplicate ordinary floppy", {"same.st","same.st"}, 0);
    extract("first track too large", {"big00.0.raw"}, 0, (2u<<20)+1);
    extract("sibling too large", {"big00.0.raw","big00.1.raw"}, 0, 32, {}, (2u<<20)+1);
    extract("first track at limit", {"limit00.0.raw"}, 1, 2u<<20);
    extract("empty track", {"empty00.0.raw"}, 0, 0);
    extract("empty floppy", {"nothing.st"}, 0, 0);
    extract("empty archive", {}, 0);
}

// 76–100. Tables classiques, scans sans réponses, libellés et fenêtres en UTF-8.
void wheelCases(Cases& t) {
    using namespace neost::codewheel;
    const std::string header = "outer\tinner\tanswer\n";
    const std::string four = "outer\tinner\twindow\tanswer\n";
    const std::string scan = "outer\tinner\n";
    const std::string one = "A\t1\t42";
    auto run = [&](const char* label, const std::string& data, bool expected, bool visual = false) {
        Table result;
        std::string error;
        const bool ok = parse(data, visual, result, error);
        t.check(label, ok == expected && error.empty() == ok);
    };
    run("UTF-8 BOM and CRLF", "\xef\xbb\xbf" + header + one + "\r\n", true);
    run("no final newline", header + one, true);
    run("empty wheel", header, false);
    run("empty answer", header + "a\tb\t", false);
    run("empty window", four + "a\tb\t\tvalue", false);
    run("four columns without header", header + "a\tb\tc\td", false);
    run("missing field", header + "a\tb", false);
    run("trailing separator", header + one + "\t", false);
    run("duplicate pair", header + one + "\nA\t1\t43", false);
    run("distinct windows", four + "a\tb\tx\t1\na\tb\ty\t2", true);
    run("duplicate window", four + "a\tb\tx\t1\na\tb\tx\t2", false);
    run("visual labels", scan + "a\tb\nc\tb", true, true);
    run("visual without scans", scan + "a\tb", false);
    run("embedded NUL", header + one + char(0), false);
    run("embedded carriage return", header + "a\rb\tx\t1", false);
    run("isolated continuation byte", header + one + "\x80", false);
    run("overlong UTF-8", header + one + "\xc0\xaf", false);
    run("incomplete UTF-8", header + one + "\xe2\x82", false);
    run("UTF-16 surrogate", header + one + "\xed\xa0\x80", false);
    run("outside Unicode", header + one + "\xf4\x90\x80\x80", false);
    run("four-byte scalar", header + one + "\xf0\x9f\x8e\xa9", true);
    auto limits = [&](unsigned column, unsigned count) {
        std::string data = four;
        for (unsigned i = 0; i < count; ++i) {
            for (unsigned j = 0; j < 3; ++j) data += (j == column ? std::to_string(i) : "x") + "\t";
            data += "ok\n";
        }
        return data;
    };
    run("64 windows", limits(2,64), true);
    run("65 outer labels", limits(0,65), false);
    run("65 inner labels", limits(1,65), false);
    run("65 windows", limits(2,65), false);
}
} // namespace

int testMediaBoundaries() {
    const auto dir = neost::testtmp::root() / "media-boundaries";
    fs::create_directories(dir);
    Cases t;
    scpCases(t);
    streamCases(t, dir);
    archiveCases(t, dir);
    wheelCases(t);
    if (t.count != 100) ++t.failures;
    std::printf("[media] %d cases, %d FAIL\n", t.count, t.failures);
    return t.failures;
}
