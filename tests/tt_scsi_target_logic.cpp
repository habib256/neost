// Cible SCSI du TT : commandes et messages selon le brouillon SCSI-2.
// [B] SCSI-2, X3T9.2/375D rév. 10L (7 sept. 1993) : § 6.5 et 6.6.14 (messages étendus,
//     MESSAGE REJECT), § 8.2.10 (MODE SENSE, page 3Fh), § 9.2 table 108 (codes des disques :
//     READ(12) n'en fait pas partie), § 9.2.17 (START STOP UNIT), § 9.2.19 (VERIFY),
//     § 9.3.3.3 (page de format 03h).
// Pilotée par les registres du NCR 5380 en entrées-sorties programmées, sans ROM.
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

// Dossier de travail propre au processus : deux arbres de travail qui lancent le selftest
// en même temps ne se marchent plus dessus (relecture du 2026-12-04).
static std::string uniqueTag() {
    return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
}

namespace fs = std::filesystem;

int testTtScsiTarget() {
    int failures = 0;
    auto check = [&](bool ok, const char* what, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-scsi-target] FAIL %s (got $%02X)\n", what, got); }
    };
    std::error_code ec;
    const fs::path root = neost::testtmp::root(ec) / ("neost-tt-scsi-target-" + uniqueTag());
    fs::create_directories(root, ec);
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code e; fs::remove_all(p, e); } } cleanup{root};
    const fs::path image = root / "disk.scsi";
    {
        std::vector<uint8_t> bytes(8 * 512);
        for (std::size_t i = 0; i < bytes.size(); ++i) bytes[i] = uint8_t(i * 7 + (i >> 9));
        std::ofstream f(image, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
    auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
    m->bus.rom.assign(512u << 10, 0);
    m->bus.romBase = 0xE00000;
    const uint8_t vectors[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};
    std::copy(std::begin(vectors), std::end(vectors), m->bus.rom.begin());
    m->bus.ttScsi.setWriteOverlay(true);                   // le fichier hôte reste intact
    check(m->bus.ttScsi.mount(image.string()), "mount scratch image", 0);
    m->reset();
    auto& scsi = m->bus.ttScsi;
    uint8_t atn = 0;
    auto reg = [&](unsigned n, uint8_t v) { scsi.write(m->bus, 0xFF8781u + 2 * n, v); };
    auto rd = [&](unsigned n) { return scsi.read(m->bus, 0xFF8781u + 2 * n); };
    auto phase = [&] { return unsigned(rd(4) >> 2) & 7u; };
    auto out = [&](uint8_t v) { reg(0, v); reg(1, uint8_t(0x11 | atn)); reg(1, uint8_t(0x01 | atn)); };
    auto in = [&] { const uint8_t v = rd(0); reg(1, uint8_t(0x10 | atn)); reg(1, atn); return v; };
    auto select = [&](bool withAtn) {
        atn = withAtn ? 0x02 : 0;
        reg(0, 0x81); reg(1, uint8_t(0x05 | atn)); reg(1, uint8_t(0x01 | atn));
    };
    auto command = [&](std::initializer_list<uint8_t> cdb) { select(false); for (uint8_t b : cdb) out(b); };
    auto finish = [&] { reg(1, 0); atn = 0; const uint8_t st = in(); const uint8_t msg = in(); return unsigned(st | (msg << 8)); };
    auto sense = [&](unsigned& key, unsigned& asc) {
        command({0x03, 0, 0, 0, 18, 0});
        std::vector<uint8_t> s;
        while (phase() == 1) s.push_back(in());
        finish();
        key = s.size() > 2 ? s[2] & 0x0F : 0xFF;
        asc = s.size() > 12 ? s[12] : 0xFF;
    };
    unsigned key = 0, asc = 0;

    // READ(12) n'est pas une commande des disques SCSI-2 : CHECK CONDITION, opcode invalide.
    command({0xA8, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0});
    check(phase() == 3, "READ(12) goes straight to STATUS", phase());
    check(finish() == 0x02, "READ(12) ends with CHECK CONDITION", 0);
    sense(key, asc);
    check(key == 5 && asc == 0x20, "READ(12): ILLEGAL REQUEST, INVALID COMMAND OPERATION CODE", asc);

    // START STOP UNIT : GOOD sur SCSI (SHIP et $FF sur ACSI).
    command({0x1B, 0, 0, 0, 1, 0});
    check(finish() == 0x00, "START STOP UNIT is GOOD on SCSI", 0);

    // VERIFY sans comparaison, puis hors du disque.
    command({0x2F, 0, 0, 0, 0, 2, 0, 0, 4, 0});
    check(finish() == 0x00, "VERIFY BytChk=0 in range is GOOD", 0);
    command({0x2F, 0, 0, 0, 0, 6, 0, 0, 4, 0});
    check(finish() == 0x02, "VERIFY past the end is CHECK CONDITION", 0);
    // VERIFY avec comparaison : le bloc 1 tel quel, puis un octet changé.
    for (int pass = 0; pass < 2; ++pass) {
        command({0x2F, 0x02, 0, 0, 0, 1, 0, 0, 1, 0});
        check(phase() == 0, "VERIFY BytChk=1 asks for DATA OUT", phase());
        for (unsigned i = 0; i < 512; ++i) {
            const unsigned off = 512 + i;
            uint8_t v = uint8_t(off * 7 + (off >> 9));
            if (pass == 1 && i == 300) v ^= 0xFF;
            out(v);
        }
        const unsigned st = finish();
        check(st == (pass ? 0x02u : 0x00u), pass ? "VERIFY mismatch is CHECK CONDITION" : "VERIFY match is GOOD", st);
    }
    sense(key, asc);
    check(key == 0x0E && asc == 0x1D, "VERIFY mismatch: MISCOMPARE DURING VERIFY OPERATION", asc);

    // MODE SENSE page 3 puis toutes les pages.
    command({0x1A, 0, 0x03, 0, 255, 0});
    std::vector<uint8_t> p3;
    while (phase() == 1) p3.push_back(in());
    finish();
    check(p3.size() == 28 && p3[0] == 27 && p3[4] == 3 && p3[5] == 0x16 && p3[15] == 32 && p3[16] == 2,
          "MODE SENSE page 3: format device page", unsigned(p3.size()));
    command({0x1A, 0, 0x3F, 0, 255, 0});
    std::vector<uint8_t> all;
    while (phase() == 1) all.push_back(in());
    finish();
    check(all.size() == 68 && all[0] == 67 && all[4] == 3 && all[28] == 4 && all[52] == 0,
          "MODE SENSE 3Fh: pages 3, 4 then 0", unsigned(all.size()));

    // SDTR après IDENTIFY, ATN tenu : la cible asynchrone le rejette, puis prend la commande.
    select(true);
    check(phase() == 6, "selection with ATN enters MESSAGE OUT", phase());
    out(0xC0);                                             // IDENTIFY, ATN encore tenu
    check(phase() == 6, "ATN held keeps MESSAGE OUT after IDENTIFY", phase());
    out(0x01); out(0x03); out(0x01); out(0x19);
    atn = 0;                                               // ATN relâché avant le dernier ACK
    out(0x0C);
    check(phase() == 7, "unsupported SDTR switches to MESSAGE IN", phase());
    const uint8_t reject = in();
    check(reject == 0x07, "target answers MESSAGE REJECT", reject);
    check(phase() == 2, "COMMAND phase follows the rejection", phase());
    for (uint8_t b : {0x00, 0, 0, 0, 0, 0}) out(b);       // TEST UNIT READY
    check(finish() == 0x00, "command after rejected SDTR completes", 0);
    return failures;
}
