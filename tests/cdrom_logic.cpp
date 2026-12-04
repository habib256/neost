// Lecteur de CD-ROM (io/CdRom) : tables de vérité du jeu MMC, puis ses deux transports —
// ATAPI sur le port IDE du Falcon (io/FalconIde, unités nues + Scheduler) et cible SCSI sur
// le 5380 du TT (Machine, registres en entrées-sorties programmées, sans ROM).
// Les attentes suivent SCSI-2 rév. 10L, SFF-8020i rév. 2.6, MMC rév. 10A et ATA/ATAPI-4
// rév. 18 (sections citées dans io/CdRom.cpp et io/FalconIde.cpp).
#include "core/Machine.hpp"
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "io/CdRom.hpp"
#include "io/FalconIde.hpp"

#include <chrono>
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
    const fs::path dir = fs::temp_directory_path()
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
        check("PLAY AUDIO refusé (pas d'audio)", sense(atapi), 0x052000);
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
        check("MODE SENSE(6) SCSI 3Fh : 4 + 8 + 8 + 8 + 22", ms.size(), 50);
        check("MODE SENSE(6) SCSI : descripteur de 2048 octets", ms[3] << 16 | ms[10] << 8 | ms[11], 0x080800);
        check("MODE SENSE(6) SCSI : pages 01h, 0Dh, 2Ah", ms[12] << 16 | ms[20] << 8 | ms[28], 0x010D2A);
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
        // Un disque monté sur l'ID du lecteur le débranche.
        check("SCSI : disque sur l'ID du lecteur", scsi.mount(iso.string(), 2), 1);
        check("SCSI : lecteur débranché", scsi.cdRomId(), -1);
    }
    return failures;
}
