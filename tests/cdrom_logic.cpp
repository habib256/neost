// Lecteur de CD-ROM (io/CdRom) : tables de vérité du jeu MMC, puis ses deux transports —
// ATAPI sur le port IDE du Falcon (io/FalconIde, unités nues + Scheduler) et cible SCSI sur
// le 5380 du TT (Machine, registres en entrées-sorties programmées, sans ROM).
// Les attentes suivent SCSI-2 rév. 10L, SFF-8020i rév. 2.6, MMC rév. 10A et ATA/ATAPI-4
// rév. 18 (sections citées dans io/CdRom.cpp et io/FalconIde.cpp).
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "io/CdRom.hpp"
#include "io/FalconIde.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

uint8_t pat(uint32_t lba, uint32_t i) { return uint8_t(lba * 13 + i * 7 + (i >> 8)); }

struct IdeRig {
    Scheduler sched;
    FalconIde ide;
    int64_t live = 0;
    uint8_t width = 1;
    IdeRig() {
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::IDE, [this] { ide.onEvent(); });
        ide.connect(&sched, [](bool) {}, [this] { return width; });
    }
    void run(int64_t us) {
        live += us * neost::pacing::cpuHzInt() / 1000000 + 1;
        sched.runTo(live);
    }
    uint8_t rd(uint32_t a) { width = 1; return ide.ideRead8(a); }
    void wr(uint32_t a, uint8_t v) { width = 1; ide.ideWrite8(a, v); }
    uint16_t rdw() {
        width = 2;
        const uint16_t hi = ide.ideRead8(DATA);
        const uint16_t v = uint16_t(hi << 8 | ide.ideRead8(DATA + 1));
        width = 1;
        return v;
    }
    void wrw(uint16_t v) {
        width = 2;
        ide.ideWrite8(DATA, uint8_t(v >> 8));
        ide.ideWrite8(DATA + 1, uint8_t(v));
        width = 1;
    }
    static constexpr uint32_t DATA = 0xF00000, ERR = 0xF00005, CNT = 0xF00009, SEC = 0xF0000D,
                              CYL_LO = 0xF00011, CYL_HI = 0xF00015, HEAD = 0xF00019, CMD = 0xF0001D,
                              CTL = 0xF00039;
};
}  // namespace

int testCdRom() {
    int failures = 0;
    const auto check = [&](const char* label, long long got, long long expected) {
        if (got != expected) {
            ++failures;
            std::printf("  FAIL CD-ROM %s : %llx attendu %llx\n", label, got, expected);
        }
    };
    const fs::path dir = neost::testtmp::root()
                         / ("neost-cdrom-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code e; fs::remove_all(p, e); } } cleanup{dir};
    constexpr uint32_t kBlocks = 40;
    const fs::path iso = dir / "disc.iso";
    {
        std::vector<uint8_t> data(std::size_t(kBlocks) * 2048);
        for (uint32_t b = 0; b < kBlocks; ++b)
            for (uint32_t i = 0; i < 2048; ++i) data[std::size_t(b) * 2048 + i] = pat(b, i);
        std::ofstream(iso, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    }
    const fs::path odd = dir / "odd.iso";
    std::ofstream(odd, std::ios::binary).write("x", 1);
    const fs::path shortIso = dir / "short.iso";
    const std::string blankBlock(2048, '\0');
    std::ofstream(shortIso, std::ios::binary).write(blankBlock.data(), std::streamsize(blankBlock.size()));

    // --- Le jeu de commandes, sans transport ------------------------------------------------
    {
        CdRom scsi(CdRom::Transport::Scsi), atapi(CdRom::Transport::Atapi);
        check("ISO de taille impaire refusée", scsi.insert(odd.string()), 0);
        check("ISO acceptée", scsi.insert(iso.string()), 1);
        check("ISO (ATAPI)", atapi.insert(iso.string()), 1);
        check("blocs", scsi.blocks(), kBlocks);
        scsi.powerOn(); atapi.powerOn();
        const auto run = [](CdRom& cd, std::initializer_list<uint8_t> cdb) {
            const std::vector<uint8_t> c(cdb);
            cd.execute(c.data(), unsigned(c.size()));
            std::vector<uint8_t> out;
            if (!cd.dataOut())
                for (uint32_t i = 0; i < cd.dataLength(); ++i) out.push_back(cd.dataIn(i));
            return out;
        };
        const auto sense = [&](CdRom& cd) {
            const auto s = run(cd, {0x03, 0, 0, 0, 18, 0});
            return s.size() >= 14 ? (s[2] << 16 | s[12] << 8 | s[13]) : -1;
        };
        // Unit attention de mise sous tension : INQUIRY passe sans l'effacer, TEST UNIT READY la
        // rapporte (SCSI-2 § 7.9), REQUEST SENSE la rend.
        auto inq = run(scsi, {0x12, 0, 0, 0, 36, 0});
        check("INQUIRY SCSI : type 05h", inq.size() == 36 ? inq[0] : -1, 0x05);
        check("INQUIRY SCSI : amovible", inq[1], 0x80);
        check("INQUIRY SCSI : SCSI-2", inq[2] << 8 | inq[3], 0x0202);
        check("INQUIRY garde l'unit attention", scsi.unitAttentionPending(), 1);
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("TEST UNIT READY : CHECK CONDITION", scsi.status(), CdRom::kCheckCondition);
        check("sense : UNIT ATTENTION, POWER ON", sense(scsi), 0x062900);
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("TEST UNIT READY : GOOD", scsi.status(), CdRom::kGood);
        check("REQUEST SENSE avec UA : rendue et effacée", sense(atapi), 0x062900);
        run(atapi, {0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("ATAPI : prêt", atapi.status(), CdRom::kGood);
        inq = run(atapi, {0x12, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0});
        check("INQUIRY ATAPI : ANSI 0, ATAPI 2, format 1", inq[2] << 8 | inq[3], 0x0021);
        check("INQUIRY : allocation 5", run(atapi, {0x12, 0, 0, 0, 5, 0}).size(), 5);
        check("INQUIRY EVPD refusé", (run(scsi, {0x12, 1, 0, 0, 36, 0}), sense(scsi)), 0x052400);
        // Capacité, lectures.
        auto cap = run(scsi, {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("READ CAPACITY : dernier LBA", cap[3], kBlocks - 1);
        check("READ CAPACITY : 2048", cap[6] << 8 | cap[7], 2048);
        auto data = run(scsi, {0x28, 0, 0, 0, 0, 3, 0, 0, 2, 0});
        check("READ(10) : 2 blocs", data.size(), 4096);
        check("READ(10) : bloc 3", data[0] == pat(3, 0) && data[2047] == pat(3, 2047), 1);
        check("READ(10) : bloc 4", data[2048] == pat(4, 0) && data[4095] == pat(4, 2047), 1);
        data = run(atapi, {0xA8, 0, 0, 0, 0, 7, 0, 0, 0, 1, 0, 0});
        check("READ(12)", data.size() == 2048 && data[100] == pat(7, 100), 1);
        run(scsi, {0x28, 0, 0, 0, 0, uint8_t(kBlocks - 1), 0, 0, 2, 0});
        check("READ(10) au-delà : CHECK", scsi.status(), CdRom::kCheckCondition);
        {
            const auto s = run(scsi, {0x03, 0, 0, 0, 18, 0});
            check("LBA hors disque : ILLEGAL REQUEST 21h", s[2] << 8 | s[12], 0x0521);
            check("LBA hors disque : information = premier LBA invalide", (s[0] & 0x80) | s[6], 0x80 | kBlocks);
        }
        check("READ(10) de 0 bloc : GOOD sans données", (run(scsi, {0x28, 0, 0, 0, 0, 1, 0, 0, 0, 0}).size() << 8) | scsi.status(), 0);
        check("READ(6) en SCSI", run(scsi, {0x08, 0, 0, 5, 1, 0}).size(), 2048);
        run(atapi, {0x08, 0, 0, 5, 1, 0, 0, 0, 0, 0, 0, 0});
        check("READ(6) refusé en ATAPI", sense(atapi), 0x052000);
        run(atapi, {0x45, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("PLAY AUDIO de longueur nulle : GOOD (audio servi, SCSI-2 § 14.1.6)", atapi.status(), CdRom::kGood);
        run(atapi, {0x45, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0});
        check("PLAY AUDIO sur une piste de données : ILLEGAL MODE (MMC)", sense(atapi), 0x056400);
        run(scsi, {0x45, 0, 0, 0, 0, 0, 0, 0, 1, 0});
        check("PLAY AUDIO sur une piste de données : BLANK CHECK (SCSI-2)", sense(scsi), 0x086400);
        // TOC.
        auto toc = run(scsi, {0x43, 0, 0, 0, 0, 0, 0, 0x03, 0x24, 0});
        check("TOC : longueur", toc.size() == 20 ? (toc[0] << 8 | toc[1]) : -1, 18);
        check("TOC : pistes 1 à 1", toc[2] << 8 | toc[3], 0x0101);
        check("TOC : piste 1 de données au LBA 0", toc[5] << 16 | toc[6] << 8 | toc[11], 0x140100);
        check("TOC : sortie AAh", toc[14], 0xAA);
        check("TOC : sortie au LBA 40", toc[19], kBlocks);
        toc = run(scsi, {0x43, 0x02, 0, 0, 0, 0, 0, 0x03, 0x24, 0});
        check("TOC MSF : piste 1 à 00:02:00", toc[9] << 16 | toc[10] << 8 | toc[11], 0x000200);
        check("TOC MSF : sortie à 00:02:40", toc[17] << 16 | toc[18] << 8 | toc[19], 0x000228);
        toc = run(scsi, {0x43, 0, 0, 0, 0, 0, 0xAA, 0, 12, 0});
        check("TOC depuis AAh : sortie seule", toc.size() == 12 ? toc[6] : -1, 0xAA);
        run(scsi, {0x43, 0, 0, 0, 0, 0, 2, 0, 12, 0});
        check("TOC depuis la piste 2 : INVALID FIELD", sense(scsi), 0x052400);
        toc = run(scsi, {0x43, 0, 0, 0, 0, 0, 0, 0, 4, 0});
        check("TOC tronquée : longueur intacte", toc.size() == 4 ? (toc[0] << 8 | toc[1]) : -1, 18);
        toc = run(atapi, {0x43, 0, 0, 0, 0, 0, 0, 0, 12, 0x40, 0, 0});
        check("TOC ATAPI, format dans l'octet 9 : session", toc.size() == 12 ? (toc[1] << 8 | toc[6]) : -1, 0x0A01);
        toc = run(atapi, {0x43, 0, 2, 0, 0, 0, 1, 0, 255, 0, 0, 0});
        check("TOC brute : 4 descripteurs", toc.size(), 48);
        check("TOC brute : A0h, A1h, A2h, piste 1", (long long)toc[7] << 24 | toc[18] << 16 | toc[29] << 8 | toc[40], 0xA0A1A201);
        // Sous-canal, en-tête, mécanisme.
        auto sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("SOUS-CANAL position : longueur 12", sub.size() == 16 ? (sub[2] << 8 | sub[3]) : -1, 12);
        check("SOUS-CANAL position : dernier bloc lu (5)", sub[11], 5);
        check("SOUS-CANAL sans SubQ : en-tête seul", run(scsi, {0x42, 0, 0, 0x01, 0, 0, 0, 0, 16, 0}).size(), 4);
        auto hdr = run(scsi, {0x44, 0, 0, 0, 0, 9, 0, 0, 8, 0});
        check("READ HEADER : mode 1, LBA 9", hdr.size() == 8 ? (hdr[0] << 8 | hdr[7]) : -1, 0x0109);
        auto mech = run(atapi, {0xBD, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0});
        check("MECHANISM STATUS : tiroir fermé", mech.size() == 8 ? mech[1] : -1, 0);
        // Pages de mode.
        auto ms = run(atapi, {0x5A, 0, 0x2A, 0, 0, 0, 0, 0, 64, 0, 0, 0});
        check("MODE SENSE(10) ATAPI 2Ah : 8 + 22 octets", ms.size(), 30);
        check("MODE SENSE(10) ATAPI : sans descripteur de bloc", ms[6] << 8 | ms[7], 0);
        check("MODE SENSE(10) ATAPI : page 2Ah", ms[8] << 8 | ms[9], 0x2A14);
        run(atapi, {0x1A, 0, 0x2A, 0, 64, 0, 0, 0, 0, 0, 0, 0});
        check("MODE SENSE(6) refusé en ATAPI", sense(atapi), 0x052000);
        ms = run(scsi, {0x1A, 0, 0x3F, 0, 255, 0});
        check("MODE SENSE(6) SCSI 3Fh : 4 + 8 + 8 + 8 + 16 + 22", ms.size(), 66);
        check("MODE SENSE(6) SCSI : descripteur de 2048 octets", ms[3] << 16 | ms[10] << 8 | ms[11], 0x080800);
        check("MODE SENSE(6) SCSI : pages 01h, 0Dh, 0Eh, 2Ah",
              (long long)ms[12] << 24 | ms[20] << 16 | ms[28] << 8 | ms[44], 0x010D0E2A);
        check("page 0Eh : Immed 1, ports 0/1 voies 0/1 à FFh",
              (long long)ms[30] << 32 | (long long)ms[36] << 24 | ms[37] << 16 | ms[38] << 8 | ms[39], 0x0401FF02FF);
        run(scsi, {0x1A, 0, 0xC1, 0, 255, 0});
        check("MODE SENSE valeurs sauvées : refusé", sense(scsi), 0x053900);
        // MODE SELECT(6) en SCSI : longueur de bloc de 512 refusée, 2048 acceptée.
        for (uint32_t length : {512u, 2048u}) {
            const uint8_t c[6] = {0x15, 0x10, 0, 0, 12, 0};
            scsi.execute(c, 6);
            const uint8_t p[12] = {0, 0, 0, 8, 0, 0, 0, 0, 0, uint8_t(length >> 16), uint8_t(length >> 8), uint8_t(length)};
            for (uint32_t i = 0; i < 12; ++i) scsi.dataOutByte(i, p[i]);
            scsi.endDataOut();
            check(length == 512 ? "MODE SELECT 512 : refusé" : "MODE SELECT 2048 : accepté",
                  scsi.status(), length == 512 ? CdRom::kCheckCondition : CdRom::kGood);
            if (length == 512) check("MODE SELECT 512 : INVALID FIELD IN PARAMETER LIST", sense(scsi), 0x052600);
        }
        // PREVENT, éjection, rechargement.
        run(scsi, {0x1E, 0, 0, 0, 1, 0});
        run(scsi, {0x1B, 0, 0, 0, 2, 0});
        check("éjection sous PREVENT : refusée", sense(scsi), 0x055302);
        check("bouton du lecteur sous PREVENT : refusé", scsi.eject(), 0);
        ms = run(scsi, {0x1A, 0x08, 0x2A, 0, 255, 0});
        check("page 2Ah : état verrouillé", ms.size() == 26 ? ms[10] & 0x02 : -1, 0x02);
        run(scsi, {0x1E, 0, 0, 0, 0, 0});
        run(scsi, {0x1B, 0, 0, 0, 2, 0});
        check("éjection permise", scsi.status(), CdRom::kGood);
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("tiroir ouvert : NOT READY, MEDIUM NOT PRESENT", sense(scsi), 0x023A00);
        run(scsi, {0x1B, 0, 0, 0, 3, 0});
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("rechargé par l'invité : prêt", scsi.status(), CdRom::kGood);
        // LUN 1 : absent.
        inq = run(scsi, {0x12, 0x20, 0, 0, 36, 0});
        check("INQUIRY LUN 1 : qualificateur 011b", inq.size() ? inq[0] : -1, 0x7F);
        run(scsi, {0x00, 0x20, 0, 0, 0, 0});
        check("TEST UNIT READY LUN 1 : LUN non géré", sense(scsi), 0x052500);
        // Disque changé par l'hôte : unit attention 28h.
        check("éjection par l'hôte", scsi.eject(), 1);
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("sans disque : NOT READY", sense(scsi), 0x023A00);
        scsi.insert(iso.string());
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        check("disque inséré : UNIT ATTENTION 28h", sense(scsi), 0x062800);
        // État en pleine lecture : la suite des octets est la même après reprise.
        run(scsi, {0x00, 0, 0, 0, 0, 0});
        const uint8_t rd[10] = {0x28, 0, 0, 0, 0, 10, 0, 0, 2, 0};
        scsi.execute(rd, 10);
        for (uint32_t i = 0; i < 2100; ++i) scsi.dataIn(i);
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); scsi.serialize(ar); }
        CdRom copy(CdRom::Transport::Scsi);
        copy.insert(iso.string());
        {
            StateArchive ar = StateArchive::loader(blob.data(), blob.size());
            copy.serialize(ar);
            check("état : relu", ar.ok(), 1);
        }
        check("état : lecture reprise", copy.dataLength() == 4096 && copy.dataIn(2100) == pat(11, 52), 1);
        CdRom empty(CdRom::Transport::Scsi);
        {
            StateArchive ar = StateArchive::loader(blob.data(), blob.size());
            empty.serialize(ar);
            check("état en pleine lecture sans disque : refusé", ar.ok(), 0);
        }
    }

    // --- Disque mixte (.cue) et lecture audio ---------------------------------------------
    // Piste 1 : données MODE1/2048 (20 blocs, data.iso) ; piste 2 : AUDIO, sinus de 1 kHz
    // (150 blocs, a.bin) ; piste 3 : AUDIO avec INDEX 00 dans le fichier (10 blocs) puis 90
    // blocs, ISRC (b.bin, MOTOROLA) ; piste 4 : MODE1/2352 (20 blocs, c.bin). Horloge maîtrisée :
    // 441 000 unités par seconde (10 par paire G/D, 5 880 par secteur).
    {
        constexpr int64_t kUps = 441000;
        const auto sine = [](uint32_t n) { return int16_t(std::lround(16000.0 * std::sin(2.0 * 3.14159265358979 * 1000.0 * n / 44100.0))); };
        {
            std::vector<uint8_t> d(20 * 2048);
            for (uint32_t b = 0; b < 20; ++b)
                for (uint32_t i = 0; i < 2048; ++i) d[b * 2048 + i] = pat(b, i);
            std::ofstream(dir / "data.iso", std::ios::binary).write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size()));
            std::vector<uint8_t> a(150 * 2352);
            for (uint32_t n = 0; n < 150 * 588; ++n) {
                const int16_t l = sine(n), r = int16_t(-l);
                a[4 * n] = uint8_t(l); a[4 * n + 1] = uint8_t(uint16_t(l) >> 8);
                a[4 * n + 2] = uint8_t(r); a[4 * n + 3] = uint8_t(uint16_t(r) >> 8);
            }
            std::ofstream(dir / "a.bin", std::ios::binary).write(reinterpret_cast<const char*>(a.data()), std::streamsize(a.size()));
            std::vector<uint8_t> bb(100 * 2352);
            for (uint32_t n = 0; n < 100 * 588; ++n) {           // gros-boutiste : 0x1234 à gauche
                bb[4 * n] = 0x12; bb[4 * n + 1] = 0x34; bb[4 * n + 2] = 0x00; bb[4 * n + 3] = 0x10;
            }
            std::ofstream(dir / "b.bin", std::ios::binary).write(reinterpret_cast<const char*>(bb.data()), std::streamsize(bb.size()));
            std::vector<uint8_t> c(20 * 2352, 0);
            for (uint32_t b = 0; b < 20; ++b) {
                uint8_t* sct = &c[b * 2352];
                sct[0] = 0; std::memset(sct + 1, 0xFF, 10); sct[11] = 0; sct[15] = 1;
                for (uint32_t i = 0; i < 2048; ++i) sct[16 + i] = pat(b + 1000, i);
                sct[2351] = 0xEC;                                  // octet d'ECC témoin
            }
            std::ofstream(dir / "c.bin", std::ios::binary).write(reinterpret_cast<const char*>(c.data()), std::streamsize(c.size()));
            std::ofstream(dir / "mixed.cue")
                << "CATALOG 0123456789012\r\n"
                << "FILE \"data.iso\" BINARY\r\n  TRACK 01 MODE1/2048\r\n    INDEX 01 00:00:00\r\n"
                << "FILE \"a.bin\" BINARY\r\n  TRACK 02 AUDIO\r\n    INDEX 01 00:00:00\r\n"
                << "FILE \"b.bin\" MOTOROLA\r\n  TRACK 03 AUDIO\r\n    ISRC FRXXX2600001\r\n"
                << "    INDEX 00 00:00:00\r\n    INDEX 01 00:00:10\r\n"
                << "FILE \"c.bin\" BINARY\r\n  TRACK 04 MODE1/2352\r\n    INDEX 01 00:00:00\r\n";
        }
        int64_t now = 0;
        CdRom scsi(CdRom::Transport::Scsi), atapi(CdRom::Transport::Atapi);
        scsi.setClock([&now] { return now; }, kUps);
        atapi.setClock([&now] { return now; }, kUps);
        check(".cue accepté", scsi.insert((dir / "mixed.cue").string()), 1);
        check(".cue accepté (ATAPI)", atapi.insert((dir / "mixed.cue").string()), 1);
        check(".cue : 290 blocs", scsi.blocks(), 290);
        check(".cue : 4 pistes", scsi.disc().tracks().size(), 4);
        {
            std::ofstream(dir / "bad.cue") << "FILE \"nope.bin\" BINARY\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n";
            CdRom x(CdRom::Transport::Scsi);
            check(".cue sans son fichier : refusé", x.insert((dir / "bad.cue").string()), 0);
        }
        scsi.powerOn(); atapi.powerOn();
        const auto run = [](CdRom& cd, std::initializer_list<uint8_t> cdb) {
            const std::vector<uint8_t> c(cdb);
            cd.execute(c.data(), unsigned(c.size()));
            std::vector<uint8_t> out;
            if (!cd.dataOut())
                for (uint32_t i = 0; i < cd.dataLength(); ++i) out.push_back(cd.dataIn(i));
            return out;
        };
        const auto sense = [&](CdRom& cd) {
            const auto s = run(cd, {0x03, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0, 0});
            return s.size() >= 14 ? (s[2] << 16 | s[12] << 8 | s[13]) : -1;
        };
        sense(scsi); sense(atapi);                                   // unit attention rendue
        auto toc = run(scsi, {0x43, 0, 0, 0, 0, 0, 0, 0x03, 0x24, 0});
        check("TOC .cue : pistes 1 à 4", toc.size() == 44 ? (toc[2] << 8 | toc[3]) : -1, 0x0104);
        check("TOC .cue : piste 2 audio (14h → 10h) au LBA 20", toc[13] << 16 | toc[14] << 8 | toc[19], 0x100214);
        check("TOC .cue : piste 3 à l'index 1 (LBA 180)", toc[22] << 16 | toc[26] << 8 | toc[27], 0x0300B4);
        check("TOC .cue : piste 4 de données au LBA 270", toc[29] << 16 | toc[34] << 8 | toc[35], 0x14010E);
        check("TOC .cue : sortie au LBA 290", toc[42] << 8 | toc[43], 290);
        auto ms = run(scsi, {0x1A, 0x08, 0x3F, 0, 255, 0});
        check("MODE SENSE : support mixte (03h)", ms.size() > 2 ? ms[1] : -1, 0x03);
        run(scsi, {0x28, 0, 0, 0, 0, 20, 0, 0, 1, 0});
        check("READ(10) dans une piste audio : BLANK CHECK 64h (SCSI-2)", sense(scsi), 0x086400);
        run(atapi, {0x28, 0, 0, 0, 0, 19, 0, 0, 2, 0, 0, 0});
        check("READ(10) qui entre dans l'audio : ILLEGAL REQUEST 64h (MMC)", sense(atapi), 0x056400);
        auto rd = run(atapi, {0x28, 0, 0, 0, 1, 0x0F, 0, 0, 1, 0, 0, 0});
        check("READ(10) MODE1/2352 : données utilisateur", rd.size() == 2048 && rd[0] == pat(1001, 0) && rd[2047] == pat(1001, 2047), 1);
        auto sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("statut audio initial 15h (MMC § 5.1.12.1)", sub.size() == 16 ? sub[1] : -1, 0x15);
        // PLAY AUDIO(10) de la piste 2, 75 blocs.
        now = 1000;
        run(scsi, {0x45, 0, 0, 0, 0, 20, 0, 0, 75, 0});
        check("PLAY AUDIO(10) : GOOD", scsi.status(), CdRom::kGood);
        check("PLAY AUDIO(10) : en lecture", scsi.audioActive(), 1);
        float l = 0, r = 0;
        scsi.audioFrame(1000 + 10 * 37, l, r);
        check("son : paire 37 du sinus (gauche)", std::lround(l * 32768), sine(37));
        check("son : paire 37 (droite = −gauche)", std::lround(r * 32768), -sine(37));
        scsi.audioFrame(1000 + 10 * 5000 + 5, l, r);
        check("son : interpolation à mi-paire", std::lround(l * 65536), sine(5000) + sine(5001));
        now = 1000 + kUps / 2;                                     // 0,5 s : 37 blocs joués
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("SOUS-CANAL en lecture : 11h, piste 2, index 1", sub[1] << 16 | sub[6] << 8 | sub[7], 0x110201);
        check("SOUS-CANAL : LBA absolu 57", sub[11], 57);
        check("SOUS-CANAL : LBA relatif 37", sub[15], 37);
        sub = run(scsi, {0x42, 0x02, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("SOUS-CANAL MSF : 00:02:57 absolu, 00:00:37 relatif",
              (long long)sub[9] << 40 | (long long)sub[10] << 32 | (long long)sub[11] << 24 | sub[13] << 16 | sub[14] << 8 | sub[15],
              0x0239000025LL);
        // Volume : port 0 à 80h (−6 dB), port 1 muet.
        {
            const uint8_t c[6] = {0x15, 0x10, 0, 0, 4 + 16, 0};
            scsi.execute(c, 6);
            const uint8_t pg[20] = {0, 0, 0, 0, 0x0E, 0x0E, 0x04, 0, 0, 0, 0, 75, 0x01, 0x80, 0x00, 0x00, 0, 0, 0, 0};
            for (uint32_t i = 0; i < 20; ++i) scsi.dataOutByte(i, pg[i]);
            scsi.endDataOut();
            check("MODE SELECT page 0Eh : GOOD", scsi.status(), CdRom::kGood);
        }
        scsi.audioFrame(1000 + 10 * 37, l, r);
        check("volume 80h : moitié", std::lround(l * 65536), sine(37));
        check("port 1 muet", std::lround(r * 32768), 0);
        ms = run(scsi, {0x1A, 0x08, 0x0E, 0, 255, 0});
        check("MODE SENSE 0Eh relit le volume", ms.size() == 20 ? (ms[12] << 16 | ms[13] << 8 | ms[14]) : -1, 0x018000);
        ms = run(scsi, {0x1A, 0x08, 0x4E, 0, 255, 0});
        check("MODE SENSE 0Eh modifiable : SOTC, voies, volumes", ms.size() == 20 ? (ms[6] << 16 | ms[12] << 8 | ms[13]) : -1, 0x020FFF);
        // Pause, reprise, fin.
        run(scsi, {0x4B, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("PAUSE : 12h", sub[1], 0x12);
        scsi.audioFrame(now + 100, l, r);
        check("PAUSE : silence", l == 0.0f && r == 0.0f, 1);
        run(scsi, {0x4B, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("PAUSE sur pause : GOOD", scsi.status(), CdRom::kGood);
        run(scsi, {0x4B, 0, 0, 0, 0, 0, 0, 0, 1, 0});
        check("RESUME : en lecture", scsi.audioActive(), 1);
        now += kUps;                                               // 1 s de plus : fin dépassée
        sub = run(scsi, {0x42, 0, 0, 0x01, 0, 0, 0, 0, 4, 0});
        check("fin de lecture : 13h une fois", sub.size() == 4 ? sub[1] : -1, 0x13);
        sub = run(scsi, {0x42, 0, 0, 0x01, 0, 0, 0, 0, 4, 0});
        check("puis 15h", sub[1], 0x15);
        run(scsi, {0x4B, 0, 0, 0, 0, 0, 0, 0, 1, 0});
        check("RESUME sans lecture : COMMAND SEQUENCE ERROR", sense(scsi), 0x052C00);
        // PLAY AUDIO MSF de la piste 3 jusqu'au-delà : arrêt sur la piste de données (14h).
        run(scsi, {0x47, 0, 0, 0, 4, 42, 0, 6, 20, 0});       // 00:04:42 (LBA 192) → 00:06:20 (LBA 320)
        check("PLAY AUDIO MSF : en lecture", scsi.audioActive(), 1);
        scsi.audioFrame(now + 10, l, r);
        check("MOTOROLA : octets permutés (1234h, port 0 encore à 80h)", std::lround(l * 32768), 0x1234 / 2);
        now += 2 * kUps;
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("type changé : 14h, dernier bloc audio (269)", sub[1] << 16 | sub[10] << 8 | sub[11], 0x14010D);
        // SOTC : arrêt à la fin de la piste de départ, statut 13h.
        {
            const uint8_t c[6] = {0x15, 0x10, 0, 0, 4 + 16, 0};
            scsi.execute(c, 6);
            const uint8_t pg[20] = {0, 0, 0, 0, 0x0E, 0x0E, 0x06, 0, 0, 0, 0, 75, 0x01, 0xFF, 0x02, 0xFF, 0, 0, 0, 0};
            for (uint32_t i = 0; i < 20; ++i) scsi.dataOutByte(i, pg[i]);
            scsi.endDataOut();
        }
        run(scsi, {0x45, 0, 0, 0, 0, 160, 0, 0, 100, 0});
        now += 2 * kUps;
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("SOTC : 13h à la fin de la piste 2 (169)", sub[1] << 16 | sub[11], 0x1300A9);
        // Pré-gap de la piste 3 : index 0, adresse relative négative.
        run(scsi, {0x45, 0, 0, 0, 0, 172, 0, 0, 4, 0});
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("pré-gap : piste 3, index 0", sub[6] << 8 | sub[7], 0x0300);
        check("pré-gap : LBA relatif −8", (long long)int32_t(uint32_t(sub[12]) << 24 | sub[13] << 16 | sub[14] << 8 | sub[15]), -8);
        run(scsi, {0x4E, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("STOP PLAY/SCAN : arrêt", scsi.audioActive(), 0);
        // MCN et ISRC.
        sub = run(scsi, {0x42, 0, 0x40, 0x02, 0, 0, 0, 0, 24, 0});
        check("MCN : MCVal et chiffres", sub.size() == 24 ? (sub[8] << 16 | sub[9] << 8 | sub[21]) : -1, 0x803032);
        sub = run(scsi, {0x42, 0, 0x40, 0x03, 0, 0, 3, 0, 24, 0});
        check("ISRC piste 3 : TCVal", sub.size() == 24 ? (sub[8] << 8 | sub[9]) : -1, 0x8046);
        // PLAY AUDIO TRACK INDEX (SCSI) : piste 2 index 1 à piste 2 index 99.
        run(scsi, {0x48, 0, 0, 0, 2, 1, 0, 2, 99, 0});
        check("PLAY AUDIO TRACK INDEX : en lecture", scsi.audioActive() && scsi.audioLbaAt(now) == 20, 1);
        run(atapi, {0x48, 0, 0, 0, 2, 1, 0, 2, 99, 0, 0, 0});
        check("PLAY AUDIO TRACK INDEX refusé en ATAPI", sense(atapi), 0x052000);
        // READ CD : secteur audio brut, sous-canal Q, secteur de données brut.
        auto cd = run(atapi, {0xBE, 0x04, 0, 0, 0, 21, 0, 0, 1, 0x10, 0x02, 0});
        check("READ CD audio + Q : 2352 + 16", cd.size(), 2368);
        check("READ CD audio : paire 588 du sinus", cd.size() == 2368 ? int16_t(uint16_t(cd[0] | cd[1] << 8)) : -1, sine(588));
        check("READ CD Q : contrôle/ADR 01h, piste 2, index 1", cd.size() == 2368 ? (cd[2352] << 16 | cd[2353] << 8 | cd[2354]) : -1, 0x010201);
        cd = run(atapi, {0xBE, 0x08, 0, 0, 0, 21, 0, 0, 1, 0x10, 0, 0});
        check("READ CD type mode 1 sur l'audio : ILLEGAL MODE", sense(atapi), 0x056400);
        cd = run(atapi, {0xBE, 0x08, 0, 0, 1, 0x0E, 0, 0, 1, 0xF8, 0, 0});
        check("READ CD F8h sur MODE1/2352 : secteur entier", cd.size() == 2352 && cd[1] == 0xFF && cd[16] == pat(1000, 0) && cd[2351] == 0xEC, 1);
        cd = run(atapi, {0xBE, 0x08, 0, 0, 0, 3, 0, 0, 1, 0xB0, 0, 0});
        check("READ CD B0h sur MODE1/2048 : synchro, en-tête reconstruits", cd.size() == 2064 && cd[15] == 1 && cd[14] == 0x03 && cd[16] == pat(3, 0), 1);
        run(atapi, {0xBE, 0x08, 0, 0, 0, 3, 0, 0, 1, 0xF8, 0, 0});
        check("READ CD EDC/ECC d'une image 2048 : refusé", sense(atapi), 0x052400);
        // Relecture : C2 et sous-canal Q demandés ensemble, [B] MMC tables 36-37 : 2 352 + 294 + 16.
        cd = run(atapi, {0xBE, 0x04, 0, 0, 0, 21, 0, 0, 1, 0x12, 0x02, 0});
        check("READ CD audio + C2 + Q : 2662 octets", cd.size(), 2662);
        check("READ CD C2 + Q : Q après les 294 octets de C2",
              cd.size() == 2662 ? (cd[2646] << 16 | cd[2647] << 8 | cd[2648]) : -1, 0x010201);
        {
            // Relecture : un READ CD de 2 064 octets suivi d'une autre commande laisse un état
            // légitime, que la reprise doit accepter.
            run(atapi, {0xBE, 0x08, 0, 0, 0, 3, 0, 0, 1, 0xB0, 0, 0});
            run(atapi, {0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
            std::vector<uint8_t> b2;
            { StateArchive ar = StateArchive::saver(b2); atapi.serialize(ar); }
            CdRom again(CdRom::Transport::Atapi);
            again.insert((dir / "mixed.cue").string());
            StateArchive ar = StateArchive::loader(b2.data(), b2.size());
            again.serialize(ar);
            check("état après READ CD puis TEST UNIT READY : relu", ar.ok(), 1);
        }
        // État en pleine lecture audio : statut et son identiques après reprise.
        run(scsi, {0x45, 0, 0, 0, 0, 30, 0, 0, 100, 0});
        now += 1234;
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); scsi.serialize(ar); }
        CdRom copy(CdRom::Transport::Scsi);
        copy.setClock([&now] { return now; }, kUps);
        copy.insert((dir / "mixed.cue").string());
        {
            StateArchive ar = StateArchive::loader(blob.data(), blob.size());
            copy.serialize(ar);
            check("état audio : relu", ar.ok(), 1);
        }
        float l2 = 0, r2 = 0;
        scsi.audioFrame(now + 777, l, r);
        copy.audioFrame(now + 777, l2, r2);
        check("état audio : même échantillon", l == l2 && r == r2 && l != 0.0f, 1);
        check("état audio : même position", copy.audioLbaAt(now + kUps) == scsi.audioLbaAt(now + kUps), 1);
        // Multisession : deux sessions, la seconde après l'intervalle de 11 400 blocs.
        std::ofstream(dir / "ms.cue") << "REM SESSION 01\nFILE \"data.iso\" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n"
                                      << "REM SESSION 02\nFILE \"c.bin\" BINARY\n  TRACK 02 MODE1/2352\n    INDEX 01 00:00:00\n";
        CdRom msd(CdRom::Transport::Atapi);
        check("multisession : accepté", msd.insert((dir / "ms.cue").string()), 1);
        sense(msd);
        toc = run(msd, {0x43, 0, 1, 0, 0, 0, 0, 0, 12, 0, 0, 0});
        check("TOC format 1 : sessions 1 à 2, piste 2 au LBA 11420",
              toc.size() == 12 ? ((long long)toc[2] << 32 | (long long)toc[3] << 24 | toc[6] << 16 | toc[10] << 8 | toc[11]) : -1,
              (1LL << 32) | (2LL << 24) | (2 << 16) | 11420);
        toc = run(msd, {0x43, 0, 2, 0, 0, 0, 0, 0x01, 0, 0, 0, 0});
        check("TOC format 2 : 2 × (A0, A1, A2, piste) + B0", toc.size(), 4 + 9 * 11);
        rd = run(msd, {0x28, 0, 0, 0, 0x2C, 0x9C, 0, 0, 1, 0, 0, 0});
        check("multisession : lecture dans la 2e session", rd.size() == 2048 && rd[5] == pat(1000, 5), 1);
        run(msd, {0x28, 0, 0, 0, 0, 30, 0, 0, 1, 0, 0, 0});
        check("multisession : intervalle entre sessions illisible", sense(msd), 0x056400);
        // À cheval sur deux modes : les blocs valides, puis ILLEGAL MODE au premier autre bloc
        // ([B] MMC § 5.1.8, p. 36, PDF 49). Le statut reste GOOD jusqu'au dernier octet valide.
        const auto infoOf = [&](CdRom& cd) {
            const auto s = run(cd, {0x03, 0, 0, 0, 18, 0});
            return s.size() == 18 ? ((long long)(s[0] & 0x80) << 24 | s[2] << 16 | s[12] << 8 | s[6]) : -1;
        };
        run(atapi, {0x45, 0, 0, 0, 0, 30, 0, 0, 100, 0, 0, 0});
        {
            const uint8_t c[12] = {0x28, 0, 0, 0, 0, 18, 0, 0, 4, 0, 0, 0};
            atapi.execute(c, 12);
            check("READ à cheval : deux blocs annoncés, GOOD", atapi.dataLength() << 8 | atapi.status(), 4096 << 8);
            std::vector<uint8_t> b3;
            { StateArchive ar = StateArchive::saver(b3); atapi.serialize(ar); }
            CdRom half(CdRom::Transport::Atapi);
            half.insert((dir / "mixed.cue").string());
            StateArchive ar = StateArchive::loader(b3.data(), b3.size());
            half.serialize(ar);
            check("READ à cheval : état relu", ar.ok(), 1);
            for (CdRom* d : {&atapi, &half}) {
                bool good = true;
                for (uint32_t i = 0; i < 4096; ++i) {
                    good = good && d->status() == CdRom::kGood;
                    good = d->dataIn(i) == pat(18 + i / 2048, i % 2048) && good;
                }
                check("READ à cheval : blocs 18 et 19 rendus", good, 1);
                check("READ à cheval : CHECK après le dernier octet", d->status(), CdRom::kCheckCondition);
                check("READ à cheval : transfert annoncé intact", d->dataLength(), 4096);
                check("READ à cheval : ILLEGAL MODE, bloc 20", infoOf(*d), 0x80056414LL);
            }
        }
        check("READ à cheval (SCSI) : BLANK CHECK",
              (run(scsi, {0x28, 0, 0, 0, 0, 19, 0, 0, 2, 0}).size() << 8) | uint8_t(scsi.senseKey()), 2048 << 8 | 8);
        check("READ CD à cheval : un bloc audio", run(atapi, {0xBE, 0, 0, 0, 1, 0x0D, 0, 0, 3, 0x10, 0, 0}).size(), 2352);
        check("READ CD à cheval : ILLEGAL MODE, bloc 270", infoOf(atapi), 0x8005640ELL);
        // Commandes qui arrêtent la lecture audio ([B] SFF table 74, p. 127, PDF 141).
        const auto play = [&] { run(atapi, {0x45, 0, 0, 0, 0, 30, 0, 0, 100, 0, 0, 0}); return atapi.audioActive(); };
        check("lecture audio lancée", play(), 1);
        run(atapi, {0x1B, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0});
        check("START UNIT arrête la lecture", atapi.audioActive(), 0);
        play();
        run(atapi, {0x44, 0, 0, 0, 0, 30, 0, 0, 8, 0, 0, 0});
        check("READ HEADER refusé : la lecture continue", atapi.audioActive(), 1);
        run(atapi, {0x44, 0, 0, 0, 0, 3, 0, 0, 8, 0, 0, 0});
        check("READ HEADER arrête la lecture", atapi.audioActive(), 0);
        // SET CD SPEED ([B] SFF § 10.8.23, p. 193, PDF 207) ; vitesse courante en page 2Ah.
        const auto speed = [&](uint8_t pc) {
            const auto p = run(atapi, {0x5A, 0, uint8_t(pc << 6 | 0x2A), 0, 0, 0, 0, 0, 64, 0, 0, 0});
            return p.size() == 30 ? (p[16] << 24 | p[17] << 16 | p[22] << 8 | p[23]) : -1;
        };
        check("vitesse au départ : 353 sur 353", speed(0), 353 << 16 | 353);
        play();
        run(atapi, {0xBB, 0, 0, 175, 0, 0, 0, 0, 0, 0, 0, 0});
        check("SET CD SPEED sous 1X : refusé", sense(atapi), 0x052400);
        check("SET CD SPEED refusé : lecture et vitesse gardées", atapi.audioActive() && speed(0) == (353 << 16 | 353), 1);
        run(atapi, {0xBB, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        check("SET CD SPEED 256 : GOOD, lecture arrêtée", atapi.status() << 8 | uint8_t(atapi.audioActive()), 0);
        check("SET CD SPEED 256 : 1X retenu", speed(0), 353 << 16 | 176);
        check("page 2Ah par défaut : 353", speed(2), 353 << 16 | 353);
        {
            std::vector<uint8_t> b4;
            { StateArchive ar = StateArchive::saver(b4); atapi.serialize(ar); }
            run(atapi, {0xBB, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0, 0, 0, 0});
            check("SET CD SPEED FFFFh : maximum", speed(0), 353 << 16 | 353);
            StateArchive ar = StateArchive::loader(b4.data(), b4.size());
            atapi.serialize(ar);
            check("état : vitesse relue", ar.ok() ? speed(0) : -1, 353 << 16 | 176);
        }
        // Éjection sous PREVENT en ATAPI : 02h/53h/02h ([B] SFF tables 84 et 85, p. 136, PDF 150).
        run(atapi, {0x1E, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0});
        run(atapi, {0x1B, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0});
        check("ATAPI : éjection sous PREVENT", sense(atapi), 0x025302);
        run(atapi, {0x1E, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        // Dernier secteur audio incomplet, complété de zéros ([B] CDRWIN, p. PDF 236, B-6).
        {
            const std::string pcm(2352 + 100, '\x11');
            std::ofstream(dir / "tail.bin", std::ios::binary).write(pcm.data(), std::streamsize(pcm.size()));
            std::ofstream(dir / "tail.cue") << "FILE \"tail.bin\" BINARY\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n";
            CdImage tailed;
            check("audio incomplet : image acceptée", tailed.open((dir / "tail.cue").string()), 1);
            check("audio incomplet : deux secteurs", tailed.leadOut(), 2);
            uint8_t raw[CdImage::kRaw];
            check("audio incomplet : lecture sans erreur", tailed.readRaw(1, raw), 1);
            check("audio incomplet : données puis zéros", raw[99] << 16 | raw[100] << 8 | raw[2351], 0x110000);
        }
        // Relecture : PLAY AUDIO TRACK INDEX jusqu'à l'index 0 de la piste 3 s'arrête au dernier
        // bloc de cet index (LBA 179), [B] SCSI-2 § 14.2.5.
        scsi.powerOn();
        sense(scsi);
        run(scsi, {0x48, 0, 0, 0, 2, 1, 0, 3, 0, 0});
        now += 4 * kUps;
        sub = run(scsi, {0x42, 0, 0x40, 0x01, 0, 0, 0, 0, 16, 0});
        check("PLAY AUDIO TRACK INDEX jusqu'à l'index 0 : 13h au LBA 179", sub[1] << 16 | sub[10] << 8 | sub[11], 0x1300B3);
        // Relecture : FILE entre TRACK et son INDEX 01 ; la piste est lue dans le nouveau fichier.
        std::ofstream(dir / "late.cue") << "FILE \"data.iso\" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n"
                                        << "  TRACK 02 MODE1/2352\nFILE \"c.bin\" BINARY\n    INDEX 01 00:00:00\n";
        CdRom late(CdRom::Transport::Atapi);
        check("FILE avant l'INDEX 01 : accepté", late.insert((dir / "late.cue").string()), 1);
        sense(late);
        rd = run(late, {0x28, 0, 0, 0, 0, 21, 0, 0, 1, 0, 0, 0});
        check("FILE avant l'INDEX 01 : bloc lu dans le second fichier", rd.size() == 2048 && rd[7] == pat(1001, 7), 1);
        // Chasse du 2026-12-08, feuilles hostiles. Chaque refus échoue sans son correctif.
        {
            { std::ofstream f(dir / "two.bin", std::ios::binary);
              const std::vector<char> z(2352 * 900, 0);
              f.write(z.data(), std::streamsize(z.size())); }
            auto refused = [&](const char* name, const std::string& sheet) {
                std::ofstream(dir / name) << sheet;
                CdRom x(CdRom::Transport::Atapi);
                return x.insert((dir / name).string()) ? 0 : 1;
            };
            const std::string head = "FILE \"two.bin\" BINARY\n";
            // INDEX 01 au-delà des blocs de sa piste : POSTGAP levait le contrôle, et la
            // piste 1 partait du LBA 750 pour finir au LBA 376.
            check("INDEX 01 après la fin de sa piste : refusé",
                  refused("past.cue", head + "  TRACK 01 AUDIO\n    INDEX 00 00:00:00\n    INDEX 01 00:10:00\n"
                                             "    POSTGAP 00:00:01\n  TRACK 02 AUDIO\n    INDEX 01 00:05:00\n"), 1);
            check("POSTGAP après des blocs présents : accepté",
                  refused("post.cue", head + "  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n    POSTGAP 00:02:00\n"), 0);
            // Nombres : sscanf(%u) et atoi lisaient 4294967297 comme 1, « -0 » comme 0 et
            // « 1x » comme 1.
            check("trame hors de 32 bits : refusée",
                  refused("wrap.cue", head + "  TRACK 01 AUDIO\n    INDEX 01 00:00:4294967297\n"), 1);
            check("seconde signée : refusée",
                  refused("sign.cue", head + "  TRACK 01 AUDIO\n    INDEX 01 00:-0:00\n"), 1);
            check("numéro de piste suivi d'une lettre : refusé",
                  refused("trk.cue", head + "  TRACK 1x AUDIO\n    INDEX 01 00:00:00\n"), 1);
            check("numéro d'index suivi d'une lettre : refusé",
                  refused("idx.cue", head + "  TRACK 01 AUDIO\n    INDEX 1x 00:00:00\n"), 1);
            check("numéro de session suivi d'une lettre : refusé",
                  refused("ses.cue", "REM SESSION 1x\n" + head + "  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n"), 1);
            check("nombres à un chiffre : acceptés",
                  refused("one.cue", "REM SESSION 1\n" + head + "  TRACK 1 AUDIO\n    INDEX 1 0:0:0\n"), 0);
            // Fichier de plus de 2^32 secteurs (creux) : le compte, tronqué à 32 bits, donnait
            // un disque de 20 blocs. Sans fichier creux (resize_file refusé), cas sauté.
            { std::ofstream f(dir / "huge.bin", std::ios::binary); }
            std::error_code ec;
            fs::resize_file(dir / "huge.bin", ((uint64_t(1) << 32) + 20) * 2048, ec);
            if (!ec)
                check("fichier de plus de 2^32 secteurs : refusé",
                      refused("huge.cue", "FILE \"huge.bin\" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n"), 1);
            fs::remove(dir / "huge.bin", ec);
        }
    }

    // --- ATAPI sur le port IDE du Falcon --------------------------------------------------
    {
        IdeRig r;
        check("lecteur ATAPI branché", r.ide.mountCdRom(0, iso.string()), 1);
        check("unité présente", r.ide.present(0) && r.ide.isCdRom(0), 1);
        r.ide.setResetLine(false);
        r.run(460000);
        // ATA/ATAPI-4 § 9.1, SFF-8020i § 6.1.1 : Status 00h, signature 14h/EBh.
        check("après reset : Status 00h", r.rd(IdeRig::CMD), 0x00);
        check("signature : 01h/01h", r.rd(IdeRig::CNT) << 8 | r.rd(IdeRig::SEC), 0x0101);
        check("signature ATAPI : 14h/EBh", r.rd(IdeRig::CYL_LO) << 8 | r.rd(IdeRig::CYL_HI), 0x14EB);
        check("signature : diagnostic 01h", r.rd(IdeRig::ERR), 0x01);
        r.wr(IdeRig::CTL, 0x00);
        r.wr(IdeRig::HEAD, 0xA0);
        // IDENTIFY DEVICE : refusé, signature, DRDY posé (§ 7.15.6.2).
        r.wr(IdeRig::CYL_LO, 0); r.wr(IdeRig::CYL_HI, 0);
        r.wr(IdeRig::CMD, 0xEC);
        r.run(100);
        check("IDENTIFY DEVICE : refusé", r.rd(IdeRig::CMD), 0x41);
        check("IDENTIFY DEVICE : ABRT", r.rd(IdeRig::ERR), 0x04);
        check("IDENTIFY DEVICE : signature rendue", r.rd(IdeRig::CYL_LO) << 8 | r.rd(IdeRig::CYL_HI), 0x14EB);
        // IDENTIFY PACKET DEVICE.
        r.wr(IdeRig::CMD, 0xA1);
        r.run(100);
        check("IDENTIFY PACKET : INTRQ", r.ide.intrq(), 1);
        check("IDENTIFY PACKET : DRDY|DRQ", r.rd(IdeRig::CMD), 0x48);
        std::vector<uint16_t> id(256);
        for (auto& w : id) w = r.rdw();
        check("mot 0 : ATAPI, CD-ROM, amovible, DRQ 50 µs, 12 octets", id[0], 0x85C0);
        check("mot 27 : modèle", id[27], 'N' << 8 | 'e');
        check("mot 49 : LBA sans DMA", id[49], 0x0200);
        check("mot 82 : PACKET, DEVICE RESET, NOP", id[82], 0x4210);
        check("IDENTIFY PACKET : fin", r.rd(IdeRig::CMD), 0x40);

        // Un paquet : PACKET, attente de DRQ sans INTRQ, 6 mots, puis phase(s) et statut.
        struct Result { int status, error, reason, intrqs, chunks; std::vector<uint8_t> data; };
        const auto packet = [&](std::initializer_list<uint8_t> cdb, uint16_t limit, uint8_t feature = 0) {
            Result res{0, 0, 0, 0, 0, {}};
            uint8_t p[12] = {};
            std::size_t n = 0;
            for (uint8_t b : cdb) p[n++] = b;
            r.wr(IdeRig::ERR, feature);
            r.wr(IdeRig::CYL_LO, uint8_t(limit)); r.wr(IdeRig::CYL_HI, uint8_t(limit >> 8));
            r.wr(IdeRig::CMD, 0xA0);
            if (r.rd(IdeRig::CTL) != 0x80) return res;            // BSY d'abord
            r.run(60);
            const int st = r.rd(IdeRig::CTL);
            if (st & 0x01) {                                       // refusé avant le paquet
                res.status = r.rd(IdeRig::CMD); res.error = r.rd(IdeRig::ERR);
                return res;
            }
            if ((st & 0x88) != 0x08 || (r.rd(IdeRig::CNT) & 3) != 1 || r.ide.intrq()) { res.status = -1; return res; }
            for (int k = 0; k < 6; ++k) r.wrw(uint16_t(p[2 * k + 1] << 8 | p[2 * k]));
            for (int guard = 0; guard < 4096; ++guard) {
                r.run(60);
                if (r.rd(IdeRig::CTL) & 0x80) continue;
                res.intrqs += r.ide.intrq();
                const int s = r.rd(IdeRig::CMD);
                if (!(s & 0x08)) {
                    res.status = s; res.error = r.rd(IdeRig::ERR); res.reason = r.rd(IdeRig::CNT) & 7;
                    return res;
                }
                ++res.chunks;
                const int count = r.rd(IdeRig::CYL_LO) | r.rd(IdeRig::CYL_HI) << 8;
                for (int k = 0; k < (count + 1) / 2; ++k) {
                    const uint16_t w = r.rdw();
                    res.data.push_back(uint8_t(w));
                    if (2 * k + 1 < count) res.data.push_back(uint8_t(w >> 8));
                }
            }
            res.status = -2;
            return res;
        };
        Result x = packet({0x00}, 0);
        check("TEST UNIT READY : CHK", x.status, 0x41);
        check("TEST UNIT READY : clé UNIT ATTENTION", x.error, 0x60);
        check("statut : I/O = C/D = 1", x.reason, 3);
        check("statut : une INTRQ", x.intrqs, 1);
        x = packet({0x03, 0, 0, 0, 18}, 0x100);
        check("REQUEST SENSE : GOOD", x.status, 0x40);
        check("REQUEST SENSE : un bloc et le statut", x.chunks << 8 | x.intrqs, 0x0102);
        check("REQUEST SENSE : 70h, UNIT ATTENTION 29h",
              x.data.size() == 18 ? (x.data[0] << 16 | x.data[2] << 8 | x.data[12]) : -1, 0x700629);
        x = packet({0x00}, 0);
        check("TEST UNIT READY : prêt", x.status << 8 | x.error, 0x4000);
        // READ(10) de 3 blocs, limite de 2048 : trois blocs DRQ, quatre INTRQ.
        x = packet({0x28, 0, 0, 0, 0, 2, 0, 0, 3}, 0x0800);
        check("READ(10) : GOOD", x.status, 0x40);
        check("READ(10) : 3 blocs DRQ, 4 INTRQ", x.chunks << 8 | x.intrqs, 0x0304);
        bool same = x.data.size() == 3 * 2048;
        for (std::size_t i = 0; same && i < x.data.size(); ++i) same = x.data[i] == pat(2 + uint32_t(i / 2048), uint32_t(i % 2048));
        check("READ(10) : contenu, octet 2k sur DD7-0", same, 1);
        // Limite impaire (0801h) sous un transfert plus long : ramenée à 0800h (§ 8.21.4 2).
        r.wr(IdeRig::CYL_LO, 0x01); r.wr(IdeRig::CYL_HI, 0x08);
        x = packet({0x28, 0, 0, 0, 0, 2, 0, 0, 2}, 0x0801);
        check("limite impaire : 2 blocs de 2048", x.chunks << 16 | int(x.data.size()), 0x21000);
        // Limite FFFFh (FFFEh) : un seul bloc de 4096 octets.
        x = packet({0x28, 0, 0, 0, 0, 2, 0, 0, 2}, 0xFFFF);
        check("limite FFFFh : un bloc de 4096", x.chunks << 16 | int(x.data.size()), 0x11000);
        // Réponse de longueur impaire : dernier octet sur DD7-0.
        x = packet({0x12, 0, 0, 0, 35}, 0x100);
        check("INQUIRY de 35 octets", int(x.data.size()) << 8 | x.status, 35 << 8 | 0x40);
        // Limite nulle avec des données : ABRT.
        x = packet({0x25}, 0);
        check("limite nulle : ABRT", x.status << 8 | x.error, 0x4104);
        // Erreur de paramètre : CHK, clé ILLEGAL REQUEST et ABRT.
        x = packet({0x28, 0, 0, 0, 0, 39, 0, 0, 2}, 0x800);
        check("READ hors disque : clé 5 et ABRT", x.status << 8 | x.error, 0x4154);
        x = packet({0x43, 0, 0, 0, 0, 0, 0, 0, 20}, 0xFFFF);
        check("READ TOC : 20 octets", x.data.size() == 20 ? (x.data[14] << 8 | x.data[19]) : -1, 0xAA00 | kBlocks);
        // Paquet DMA : refusé (DMARQ non câblé, mot 49 sans DMA).
        x = packet({0x00}, 0, 0x01);
        check("PACKET avec DMA : ABRT", x.status << 8 | x.error, 0x4104);
        // Commandes interdites à une unité PACKET : ABRT.
        r.wr(IdeRig::CNT, 4); r.wr(IdeRig::CMD, 0xC6);
        r.run(100);
        check("SET MULTIPLE MODE : ABRT", r.rd(IdeRig::CMD) << 8 | r.rd(IdeRig::ERR), 0x4104);
        // DEVICE RESET : signature, Status 00h, sans INTRQ ni unit attention.
        r.wr(IdeRig::CMD, 0x08);
        check("DEVICE RESET : BSY", r.rd(IdeRig::CTL), 0x80);
        r.run(3000);
        check("DEVICE RESET : Status 00h, signature", r.rd(IdeRig::CMD) << 16 | r.rd(IdeRig::CYL_LO) << 8 | r.rd(IdeRig::CYL_HI), 0x0014EB);
        check("DEVICE RESET : pas d'INTRQ", r.ide.intrq(), 0);
        x = packet({0x00}, 0);
        check("après DEVICE RESET : pas d'unit attention", x.status, 0x40);
        // DEVICE RESET acceptée en pleine phase de données (BSY ou DRQ).
        r.wr(IdeRig::CYL_LO, 0); r.wr(IdeRig::CYL_HI, 8);
        r.wr(IdeRig::CMD, 0xA0);
        r.run(60);
        for (uint16_t w : {0x0028, 0x0000, 0x0200, 0x0000, 0x0002, 0x0000}) r.wrw(w);   // READ(10) LBA 2
        r.run(100);
        check("lecture en cours : DRQ", r.rd(IdeRig::CTL) & 0x08, 0x08);
        r.wr(IdeRig::CMD, 0x08);
        r.run(3000);
        check("DEVICE RESET en plein DRQ : Status 00h", r.rd(IdeRig::CMD), 0x00);
        // Reset logiciel : signature ATAPI, Status 00h.
        r.wr(IdeRig::CTL, 0x04); r.wr(IdeRig::CTL, 0x00);
        r.run(3000);
        check("SRST : Status 00h, signature", r.rd(IdeRig::CMD) << 16 | r.rd(IdeRig::CYL_LO) << 8 | r.rd(IdeRig::CYL_HI), 0x0014EB);
        // Reprise d'état en plein transfert de données ATAPI.
        x = packet({0x00}, 0);
        r.wr(IdeRig::CYL_LO, 0); r.wr(IdeRig::CYL_HI, 8);
        r.wr(IdeRig::CMD, 0xA0);
        r.run(60);
        for (uint16_t w : {0x0028, 0x0000, 0x0500, 0x0000, 0x0002, 0x0000}) r.wrw(w);   // READ(10) LBA 5
        r.run(100);
        r.rd(IdeRig::CMD);
        for (int k = 0; k < 300; ++k) r.rdw();
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); r.ide.serialize(ar); }
        IdeRig q;
        q.live = r.live;
        q.ide.mountCdRom(0, iso.string());
        {
            StateArchive ar = StateArchive::loader(blob.data(), blob.size());
            q.ide.serialize(ar);
            check("état ATAPI : relu", ar.ok(), 1);
        }
        check("état ATAPI : mot suivant", q.rdw(), pat(5, 600) | pat(5, 601) << 8);
        check("ATAPI : rebranchement avec ISO invalide refusé", q.ide.mountCdRom(0, odd.string()), 0);
        check("ATAPI : lecteur toujours connecté après refus", q.ide.isCdRom(0), 1);
        check("ATAPI : lecture inchangée après refus", q.rdw(), pat(5, 602) | pat(5, 603) << 8);
        check("ATAPI : éjection en plein DRQ", q.ide.changeCdRom(0, ""), 1);
        check("ATAPI : éjection, IRQ de fin", q.ide.intrqSignalled(), 1);
        check("ATAPI : éjection, CHK sans DRQ", q.rd(IdeRig::CMD), 0x41);
        check("ATAPI : éjection, raison de fin", q.rd(IdeRig::CNT) & 7, 3);
        check("ATAPI : éjection, sense UNIT ATTENTION", q.rd(IdeRig::ERR), 0x60);
        check("ATAPI : éjection, aucune donnée", q.rdw(), 0xFFFF);
        std::vector<uint8_t> ejected;
        {
            StateArchive ar = StateArchive::saver(ejected);
            q.ide.serialize(ar);
            check("ATAPI : état valide après éjection en plein DRQ", ar.ok(), 1);
        }
        for (int k = 300; k < 1024; ++k) r.rdw();
        check("ATAPI : BSY entre les blocs", r.rd(IdeRig::CTL), 0x80);
        check("ATAPI : insertion entre les blocs", r.ide.changeCdRom(0, shortIso.string()), 1);
        r.run(100);
        check("ATAPI : aucun bloc différé après insertion", r.rd(IdeRig::CMD), 0x41);
        x = packet({0x03, 0, 0, 0, 18, 0}, 18);
        check("ATAPI : REQUEST SENSE après insertion", x.data.size() == 18 ? x.data[2] << 8 | x.data[12] : -1, 0x0628);
        x = packet({0x25}, 8);
        check("ATAPI : capacité du nouveau disque", x.status == 0x40 && x.data.size() == 8 && x.data[3] == 0, 1);
        r.wr(IdeRig::CYL_LO, 36); r.wr(IdeRig::CYL_HI, 0);
        r.wr(IdeRig::CMD, 0xA0);
        r.run(60);
        for (uint16_t w : {0x0012, 0x0000, 0x0023, 0x0000, 0x0000, 0x0000}) r.wrw(w);   // INQUIRY de 35 octets
        r.run(100);
        check("ATAPI : taille impaire du bloc", r.rd(IdeRig::CYL_LO), 35);
        r.rd(IdeRig::CMD);
        for (int k = 0; k < 18; ++k) r.rdw();
        check("ATAPI : BSY entre le bloc impair et le statut", r.rd(IdeRig::CTL), 0x80);
        std::vector<uint8_t> oddState;
        {
            StateArchive ar = StateArchive::saver(oddState);
            r.ide.serialize(ar);
            check("ATAPI : état valide entre le bloc impair et le statut", ar.ok(), 1);
        }
        IdeRig z;
        z.ide.mount(0, iso.string());                          // un disque ATA à la place
        {
            StateArchive ar = StateArchive::loader(blob.data(), blob.size());
            z.ide.serialize(ar);
            check("état ATAPI sur un disque ATA : refusé", ar.ok(), 0);
        }
        // Disque ATA maître et lecteur ATAPI esclave : chacun sa signature.
        IdeRig m;
        m.ide.mount(0, iso.string());
        m.ide.mountCdRom(1, "");
        m.ide.setResetLine(false);
        m.run(3000);
        check("maître ATA : signature 0000h", m.rd(IdeRig::CYL_LO) << 8 | m.rd(IdeRig::CYL_HI), 0);
        m.wr(IdeRig::CMD, 0xEC);
        m.run(100);
        check("ATA : IRQ avant remplacement de l'image", m.ide.intrqSignalled(), 1);
        check("ATA : remplacement réussi", m.ide.mount(0, iso.string()), 1);
        check("ATA : ancienne IRQ relâchée aussitôt", m.ide.intrqSignalled(), 0);
        m.run(3000);
        m.wr(IdeRig::CMD, 0xEC);
        m.run(100);
        check("ATAPI invalide refusé à la place du disque ATA", m.ide.mountCdRom(0, odd.string()), 0);
        check("disque ATA et IRQ gardés après le refus", m.ide.mountedPath(0) == iso.string() && m.ide.intrq(), 1);
        m.wr(IdeRig::HEAD, 0xB0);
        check("esclave ATAPI : Status 00h", m.rd(IdeRig::CMD), 0x00);
        check("esclave ATAPI : signature 14h/EBh", m.rd(IdeRig::CYL_LO) << 8 | m.rd(IdeRig::CYL_HI), 0x14EB);
        check("lecteur sans disque : changement refusé à un disque ATA", m.ide.changeCdRom(0, iso.string()), 0);
        check("lecteur sans disque : insertion", m.ide.changeCdRom(1, iso.string()), 1);
    }

    // --- Cible SCSI sur le 5380 du TT ------------------------------------------------------
    {
        auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        m->bus.rom.assign(512u << 10, 0);
        m->bus.romBase = 0xE00000;
        const uint8_t vectors[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};
        std::copy(std::begin(vectors), std::end(vectors), m->bus.rom.begin());
        check("lecteur SCSI branché sur l'ID 2", m->connectScsiCdRom(2, iso.string()), 1);
        check("ID 7 refusé", m->connectScsiCdRom(7, iso.string()), 0);
        m->reset();
        auto& scsi = m->bus.ttScsi;
        auto reg = [&](unsigned n, uint8_t v) { scsi.write(m->bus, 0xFF8781u + 2 * n, v); };
        auto rdr = [&](unsigned n) { return scsi.read(m->bus, 0xFF8781u + 2 * n); };
        auto phase = [&] { return unsigned(rdr(4) >> 2) & 7u; };
        auto out = [&](uint8_t v) { reg(0, v); reg(1, 0x11); reg(1, 0x01); };
        auto in = [&] { const uint8_t v = rdr(0); reg(1, 0x10); reg(1, 0); return v; };
        auto command = [&](std::initializer_list<uint8_t> cdb) {
            reg(0, 0x84); reg(1, 0x05); reg(1, 0x01);             // initiateur 7, cible 2
            for (uint8_t b : cdb) out(b);
        };
        auto collect = [&] { std::vector<uint8_t> v; while (phase() == 1) v.push_back(in()); return v; };
        auto finish = [&] { reg(1, 0); const uint8_t st = in(); const uint8_t msg = in(); return unsigned(st | (msg << 8)); };
        command({0x00, 0, 0, 0, 0, 0});
        check("SCSI : TEST UNIT READY après mise sous tension : CHECK", finish(), 0x02);
        command({0x03, 0, 0, 0, 18, 0});
        auto s = collect();
        finish();
        check("SCSI : sense UNIT ATTENTION 29h", s.size() == 18 ? (s[2] << 8 | s[12]) : -1, 0x0629);
        command({0x12, 0, 0, 0, 36, 0});
        auto inq = collect();
        finish();
        check("SCSI : INQUIRY type 05h, amovible", inq.size() == 36 ? (inq[0] << 8 | inq[1]) : -1, 0x0580);
        command({0x28, 0, 0, 0, 0, 6, 0, 0, 1, 0});
        check("SCSI : READ(10) en DATA IN", phase(), 1);
        auto blk = collect();
        check("SCSI : READ(10) GOOD", finish(), 0x00);
        check("SCSI : bloc 6", blk.size() == 2048 && blk[0] == pat(6, 0) && blk[2047] == pat(6, 2047), 1);
        command({0x43, 0, 0, 0, 0, 0, 0, 0, 20, 0});
        auto toc = collect();
        finish();
        check("SCSI : READ TOC", toc.size() == 20 ? (toc[14] << 8 | toc[19]) : -1, 0xAA00 | kBlocks);
        command({0x1A, 0, 0x01, 0, 255, 0});
        auto ms = collect();
        finish();
        check("SCSI : MODE SENSE(6) avec descripteur de bloc", ms.size() == 20 ? (ms[3] << 16 | ms[10] << 8 | ms[11]) : -1, 0x080800);
        // RST du bus SCSI : nouvelle unit attention.
        reg(1, 0x80); reg(1, 0);
        rdr(7);
        command({0x00, 0, 0, 0, 0, 0});
        check("SCSI : unit attention après RST du bus", finish(), 0x02);
        command({0x03, 0, 0, 0, 18, 0});
        collect();
        finish();
        // Éjection avec ACK déjà posé sur le dernier octet lu par l'invité.
        check("SCSI : disque dur sur un autre ID", scsi.mount(iso.string(), 3), 1);
        command({0x28, 0, 0, 0, 0, 6, 0, 0, 1, 0});
        check("SCSI : lecture en cours", phase(), 1);
        check("SCSI : refus du lecteur avec ISO invalide", m->connectScsiCdRom(3, odd.string()), 0);
        check("SCSI : disque dur conservé", scsi.mountedPath(3) == iso.string(), 1);
        check("SCSI : lecteur et transfert conservés", scsi.cdRomId() == 2 && phase() == 1, 1);
        check("SCSI : premier octet avant éjection", rdr(0), pat(6, 0));
        reg(3, 1); reg(2, 2);    // phase DATA IN attendue en mode DMA
        reg(1, 0x10);
        check("SCSI : éjection", m->changeScsiCdRom("", true), 1);
        check("SCSI : STATUS sans REQ tant qu'ACK est haut", rdr(4) & 0x3C, 0x0C);
        check("SCSI : aucun octet DMA à servir", scsi.dmaBytesLeft(), 0);
        check("SCSI : IRQ de phase attend la retombée d'ACK", scsi.irq(), 0);
        std::vector<uint8_t> ejected;
        check("SCSI : état sauvable après éjection", m->saveState(ejected), 1);
        check("SCSI : état rechargeable après éjection", !ejected.empty() && m->loadState(ejected.data(), ejected.size()), 1);
        reg(1, 0);
        check("SCSI : le CHECK CONDITION reste à acquitter", phase(), 3);
        check("SCSI : IRQ de phase propagée au MFP du TT", m->bus.read8(0xFFFA81u) >> 7, 1);
        reg(2, 0); rdr(7);
        // BORNE : si la phase reste DATA IN, ne pas acquitter tout le transfert erroné.
        if (phase() == 3) check("SCSI : fin de commande interrompue", finish(), 0x02);
        if (phase() == 0 && !scsi.inDataPhase()) {
            command({0x03, 0, 0, 0, 18, 0});
            s = collect();
            finish();
            check("SCSI : sense MEDIUM CHANGED", s.size() == 18 ? (s[2] << 8 | s[12]) : -1, 0x0628);
        }
        // Un disque monté sur l'ID du lecteur le débranche.
        check("SCSI : disque sur l'ID du lecteur", scsi.mount(iso.string(), 2), 1);
        check("SCSI : lecteur débranché", scsi.cdRomId(), -1);
    }
    return failures;
}
