// Port IDE du Falcon030 (io/FalconIde) : unités ATA nues + Scheduler, sur image scratch.
// Les attentes suivent la norme ATA-1 et le câblage du schéma Falcon rév. A (cf. FalconIde.hpp).
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "io/FalconIde.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

// Dossier de travail propre au processus : deux arbres de travail qui lancent le selftest
// en même temps ne se marchent plus dessus (relecture du 2026-12-04).
static std::string uniqueTag() {
    return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
}

namespace {
struct Rig {
    Scheduler sched;
    FalconIde ide;
    int64_t live = 0;
    uint8_t width = 1;
    bool line = false;
    int edges = 0;
    Rig() {
        sched.setLiveClock([this] { return live; });
        sched.setCallback(Scheduler::IDE, [this] { ide.onEvent(); });
        ide.connect(&sched, [this](bool l) { line = l; ++edges; }, [this] { return width; });
    }
    void run(int64_t us) {
        live += us * neost::pacing::cpuHzInt() / 1000000 + 1;
        sched.runTo(live);
    }
    uint8_t rd(uint32_t a) { width = 1; return ide.ideRead8(a); }
    void wr(uint32_t a, uint8_t v) { width = 1; ide.ideWrite8(a, v); }
    uint16_t rdw(uint32_t a) {
        width = 2;
        const uint16_t hi = ide.ideRead8(a);
        const uint16_t v = uint16_t(hi << 8 | ide.ideRead8(a + 1));
        width = 1;
        return v;
    }
    void wrw(uint32_t a, uint16_t v) {
        width = 2;
        ide.ideWrite8(a, uint8_t(v >> 8));
        ide.ideWrite8(a + 1, uint8_t(v));
        width = 1;
    }
    // Registres impairs : [C] EmuTOS bios/ide.c struct IDE @ 05285e51.
    static constexpr uint32_t DATA = 0xF00000, ERR = 0xF00005, CNT = 0xF00009, SEC = 0xF0000D,
                              CYL_LO = 0xF00011, CYL_HI = 0xF00015, HEAD = 0xF00019, CMD = 0xF0001D,
                              CTL = 0xF00039;
};

uint8_t pattern(uint32_t lba, uint32_t i) { return uint8_t(lba * 7 + i * 3 + (i >> 8)); }
}  // namespace

int testFalconIde() {
    int failures = 0;
    const auto check = [&](const char* label, long long got, long long expected) {
        if (got != expected) {
            ++failures;
            std::printf("  FAIL Falcon IDE %s : %llx attendu %llx\n", label, got, expected);
        }
    };

    namespace fs = std::filesystem;
    const fs::path dir = neost::testtmp::root() / ("neost-ide-" + uniqueTag());
    fs::create_directories(dir);
    const fs::path img = dir / "ide0.raw";
    constexpr uint32_t kSectors = 2048;
    {
        std::vector<uint8_t> data(std::size_t(kSectors) * 512);
        for (uint32_t s = 0; s < kSectors; ++s)
            for (uint32_t i = 0; i < 512; ++i) data[std::size_t(s) * 512 + i] = pattern(s, i);
        std::ofstream(img, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    }
    const auto fileByte = [&](uint32_t lba, uint32_t i) {
        std::ifstream f(img, std::ios::binary);
        f.seekg(std::streamoff(lba) * 512 + i);
        return f.get();
    };

    {
        // Aucune unité : bus non piloté, [D] Hatari rend 00h.
        Rig r;
        r.ide.setResetLine(false);
        r.run(460000);
        check("sans unité : Status", r.rd(Rig::CMD), 0x00);
        check("sans unité : INTRQ", r.ide.intrq(), 0);
    }

    Rig r;
    check("montage maître", r.ide.mount(0, img.string()), 1);
    // RESET- tenue (PSG au repos) : BSY, et toute lecture de registre rend Status.
    check("reset tenu : BSY", r.rd(Rig::CMD), 0x80);
    check("reset tenu : registre = Status", r.rd(Rig::CNT), 0x80);
    r.ide.setResetLine(false);
    check("sortie de reset : encore BSY", r.rd(Rig::CMD) & 0x80, 0x80);
    // [B] ATA-1 § 6.3.4 : seul, le maître attend 450 ms le DASP- d'un esclave.
    r.run(3000);
    check("maître seul : encore BSY 3 ms après RESET-", r.rd(Rig::CMD) & 0x80, 0x80);
    r.run(447000);
    check("maître seul : prêt après 450 ms", r.rd(Rig::CMD) & 0x80, 0);
    check("après reset : DRDY|DSC", r.rd(Rig::CMD), 0x50);
    check("signature : Sector Count", r.rd(Rig::CNT), 0x01);
    check("signature : Sector Number", r.rd(Rig::SEC), 0x01);
    check("signature : Cylinder", r.rd(Rig::CYL_LO) | r.rd(Rig::CYL_HI), 0x00);
    check("signature : diagnostic", r.rd(Rig::ERR), 0x01);
    check("pas d'INTRQ après reset", r.ide.intrq(), 0);

    // Écriture octet à adresse PAIRE : le 68030 recopie l'octet sur les deux voies.
    r.wr(Rig::CNT - 1, 0x5A);
    check("octet pair recopié sur DD7-0", r.rd(Rig::CNT), 0x5A);
    check("octet pair relu : DD15-8 flottantes", r.rd(Rig::CNT - 1), 0xFF);

    // Esclave absent : le maître répond pour lui, Status 00h, pas de commande.
    r.wr(Rig::HEAD, 0xB0);
    check("esclave absent : Status", r.rd(Rig::CMD), 0x00);
    check("esclave absent : Alt Status", r.rd(Rig::CTL), 0x00);
    check("esclave absent : registres du maître", r.rd(Rig::CNT), 0x5A);
    r.wr(Rig::CMD, 0xEC);
    r.run(500);
    check("esclave absent : IDENTIFY ignoré", r.rd(Rig::CMD), 0x00);
    check("esclave absent : maître intact", r.ide.peekStatus(0), 0x50);
    r.wr(Rig::HEAD, 0xA0);

    // IDENTIFY DRIVE : un bloc, INTRQ, mots en valeur sur DD15-0.
    r.wr(Rig::CMD, 0xEC);
    check("IDENTIFY : BSY", r.rd(Rig::CTL), 0x80);
    r.run(100);
    check("IDENTIFY : DRQ", r.rd(Rig::CTL), 0x58);
    check("IDENTIFY : INTRQ", r.ide.intrq(), 1);
    check("IDENTIFY : INTRQ vue du connecteur", r.line, 1);
    check("Alt Status n'acquitte pas", r.ide.intrq(), 1);
    check("Status", r.rd(Rig::CMD), 0x58);
    check("Status acquitte INTRQ", r.ide.intrq(), 0);
    std::vector<uint16_t> id(256);
    for (auto& w : id) w = r.rdw(Rig::DATA);
    check("IDENTIFY : fin de bloc", r.rd(Rig::CMD), 0x50);
    check("mot 0 : disque fixe", id[0], 0x0040);
    check("mot 1 : cylindres", id[1], 2);
    check("mot 3 : têtes", id[3], 16);
    check("mot 6 : secteurs", id[6], 63);
    check("mot 27 : modèle", id[27], ('N' << 8) | 'e');
    check("mot 47 : MULTIPLE", id[47], 0x8000 | FalconIde::kMaxMultiple);
    check("mot 49 : LBA et temporisateur normalisé", id[49], 0x2200);
    check("mot 53 : 54-58 valides", id[53], 1);
    check("mot 60 : capacité LBA", id[60], kSectors);
    check("mot 61", id[61], 0);
    check("données hors DRQ", r.rdw(Rig::DATA), 0xFFFF);

    // READ SECTORS en LBA : 2 secteurs, une interruption par secteur, ordre ATA (DD7-0 =
    // octet pair du support).
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::CYL_HI, 0); r.wr(Rig::CYL_LO, 0); r.wr(Rig::SEC, 5); r.wr(Rig::CNT, 2);
    r.wr(Rig::CMD, 0x20);
    r.run(100);
    bool same = true;
    int irqs = 0;
    for (uint32_t s = 5; s < 7; ++s) {
        irqs += r.ide.intrq();
        r.rd(Rig::CMD);
        for (uint32_t i = 0; i < 512; i += 2) {
            const uint16_t w = r.rdw(Rig::DATA);
            same &= w == (pattern(s, i) | pattern(s, i + 1) << 8);
        }
        r.run(100);
    }
    check("READ LBA : données", same, 1);
    check("READ LBA : une INTRQ par secteur", irqs, 2);
    check("READ LBA : fin", r.rd(Rig::CMD), 0x50);
    check("READ LBA : pas d'INTRQ après le dernier", r.ide.intrq(), 0);
    check("READ LBA : dernier secteur", r.rd(Rig::SEC), 6);
    check("READ LBA : compte épuisé", r.rd(Rig::CNT), 0);

    // READ SECTORS en CHS (traduction par défaut 2/16/63) : C0 H1 S3 = LBA 65.
    r.wr(Rig::HEAD, 0xA1); r.wr(Rig::SEC, 3); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x21);
    r.run(100);
    check("READ CHS : premier mot", r.rdw(Rig::DATA), pattern(65, 0) | pattern(65, 1) << 8);
    // Accès long : deux cycles 16 bits, le premier dans le mot fort.
    r.width = 4;
    const uint32_t l = uint32_t(r.ide.ideRead8(Rig::DATA)) << 24 | uint32_t(r.ide.ideRead8(Rig::DATA + 1)) << 16
                     | uint32_t(r.ide.ideRead8(Rig::DATA + 2)) << 8 | r.ide.ideRead8(Rig::DATA + 3);
    r.width = 1;
    check("accès long : deux mots", l, uint32_t(pattern(65, 2) | pattern(65, 3) << 8) << 16 | (pattern(65, 4) | pattern(65, 5) << 8));
    check("octet impair : DD7-0 et cycle propre", r.rd(Rig::DATA + 1), pattern(65, 6));
    check("octet pair : DD15-8 et cycle propre", r.rd(Rig::DATA), pattern(65, 9));
    for (int i = 0; i < 251; ++i) r.rdw(Rig::DATA);
    check("READ CHS : fin", r.rd(Rig::CMD), 0x50);
    r.wr(Rig::HEAD, 0xA0); r.wr(Rig::SEC, 64); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x20);
    r.run(100);
    // Lecture avortée : DRQ levé sans données jusqu'à la lecture de Status (ATA-1 § 10.1.2).
    check("CHS hors piste : ERR + DRQ", r.rd(Rig::CMD), 0x59);
    check("CHS hors piste : DRQ retombé", r.rd(Rig::CTL), 0x51);
    check("CHS hors piste : IDNF", r.rd(Rig::ERR), 0x10);

    // WRITE SECTORS : premier DRQ sans INTRQ, puis INTRQ à la fin.
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::SEC, 10); r.wr(Rig::CYL_LO, 0); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x30);
    r.run(100);
    check("WRITE : DRQ", r.rd(Rig::CMD), 0x58);
    check("WRITE : pas d'INTRQ au premier bloc", r.ide.intrq(), 0);
    for (uint32_t i = 0; i < 256; ++i) r.wrw(Rig::DATA, uint16_t(0xA500 | i));
    check("WRITE : BSY pendant l'écriture", r.rd(Rig::CTL) & 0x88, 0x80);
    r.run(100);
    check("WRITE : INTRQ de fin", r.ide.intrq(), 1);
    check("WRITE : fin", r.rd(Rig::CMD), 0x50);
    check("WRITE : octet 0 sur le support = DD7-0", fileByte(10, 0), 0x00);
    check("WRITE : octet 1 sur le support = DD15-8", fileByte(10, 1), 0xA5);
    check("WRITE : dernier mot", fileByte(10, 510), 0xFF);

    // MULTIPLE : refusé avant SET MULTIPLE, puis blocs de 4 secteurs.
    r.wr(Rig::SEC, 0); r.wr(Rig::CNT, 8);
    r.wr(Rig::CMD, 0xC4);
    r.run(100);
    check("READ MULTIPLE sans SET : ERR", r.rd(Rig::CMD), 0x59);
    check("READ MULTIPLE sans SET : ABRT", r.rd(Rig::ERR), 0x04);
    r.wr(Rig::CNT, 3);
    r.wr(Rig::CMD, 0xC6);
    r.run(100);
    check("SET MULTIPLE 3 : ABRT", r.rd(Rig::ERR), 0x04);
    r.wr(Rig::CNT, 4);
    r.wr(Rig::CMD, 0xC6);
    r.run(100);
    check("SET MULTIPLE 4", r.rd(Rig::CMD), 0x50);
    r.wr(Rig::SEC, 20); r.wr(Rig::CNT, 8);
    r.wr(Rig::CMD, 0xC4);
    irqs = 0;
    same = true;
    for (uint32_t blk = 0; blk < 2; ++blk) {
        r.run(100);
        irqs += r.ide.intrq();
        r.rd(Rig::CMD);
        for (uint32_t s = 0; s < 4; ++s)
            for (uint32_t i = 0; i < 512; i += 2) {
                const uint32_t lba = 20 + blk * 4 + s;
                same &= r.rdw(Rig::DATA) == (pattern(lba, i) | pattern(lba, i + 1) << 8);
            }
    }
    check("READ MULTIPLE : données", same, 1);
    check("READ MULTIPLE : une INTRQ par bloc", irqs, 2);
    check("READ MULTIPLE : fin", r.rd(Rig::CMD), 0x50);
    r.wr(Rig::SEC, 30); r.wr(Rig::CNT, 6);
    r.wr(Rig::CMD, 0xC5);
    irqs = 0;
    for (uint32_t blk = 0; blk < 2; ++blk) {
        r.run(100);
        if (blk) irqs += r.ide.intrq();
        r.rd(Rig::CMD);
        for (uint32_t i = 0; i < (blk ? 2u : 4u) * 256; ++i) r.wrw(Rig::DATA, uint16_t(0x3300 + blk));
    }
    r.run(100);
    irqs += r.ide.intrq();
    check("WRITE MULTIPLE : INTRQ (2e bloc et fin)", irqs, 2);
    check("WRITE MULTIPLE : bloc court final écrit", fileByte(35, 1), 0x33);
    check("WRITE MULTIPLE : octet bas", fileByte(35, 0), 0x01);
    check("WRITE MULTIPLE : au-delà intact", fileByte(36, 0), pattern(36, 0));

    // Erreurs.
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::CYL_LO, 0x10); r.wr(Rig::SEC, 0); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x20);
    r.run(100);
    check("LBA hors image : IDNF", r.rd(Rig::ERR), 0x10);
    r.wr(Rig::CMD, 0x24);   // READ SECTORS EXT (ATA-6) : inconnue d'un disque ATA-1
    r.run(100);
    check("commande inconnue : INTRQ", r.ide.intrq(), 1);
    check("commande inconnue : ABRT", r.rd(Rig::ERR), 0x04);
    check("commande inconnue : ERR", r.rd(Rig::CMD), 0x51);

    // nIEN : l'interruption reste en attente mais INTRQ est à haute impédance.
    r.wr(Rig::CTL, 0x02);
    r.wr(Rig::CNT, 0);
    r.wr(Rig::CMD, 0x91);   // INITIALIZE DRIVE PARAMETERS avec 0 secteur : refusé
    r.run(100);
    check("nIEN : INTRQ masquée", r.ide.intrq(), 0);
    r.wr(Rig::CTL, 0x00);
    check("nIEN levé : INTRQ en attente", r.ide.intrq(), 1);
    r.rd(Rig::CMD);
    // INITIALIZE DRIVE PARAMETERS : 4 têtes × 17 secteurs, puis CHS selon cette traduction.
    r.wr(Rig::HEAD, 0xA3); r.wr(Rig::CNT, 17);
    r.wr(Rig::CMD, 0x91);
    r.run(100);
    check("INITIALIZE : fin", r.rd(Rig::CMD), 0x50);
    r.wr(Rig::HEAD, 0xA1); r.wr(Rig::CYL_LO, 1); r.wr(Rig::CYL_HI, 0); r.wr(Rig::SEC, 2); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x20);   // C1 H1 S2 = (1×4+1)×17+1 = 86
    r.run(100);
    r.rd(Rig::CMD);
    check("CHS traduite", r.rdw(Rig::DATA), pattern(86, 0) | pattern(86, 1) << 8);
    // Commande écrite en plein transfert : le bloc en cours est abandonné.
    r.wr(Rig::CMD, 0xEC);
    r.run(100);
    r.rd(Rig::CMD);
    check("nouvelle commande en plein DRQ : IDENTIFY", r.rdw(Rig::DATA), 0x0040);
    std::vector<uint16_t> id2(256);
    for (int i = 1; i < 256; ++i) id2[std::size_t(i)] = r.rdw(Rig::DATA);
    // [B] ATA-1 § 9.9.13-9.9.15 : mots 54-56 = traduction courante ; [B] ATA-3 § 6.2 p. 29 :
    // cylindres déduits de la capacité, arrondis par défaut (2 048 / (4 × 17) = 30).
    check("IDENTIFY après INITIALIZE : mot 54, cylindres", id2[54], kSectors / (4 * 17));
    check("IDENTIFY après INITIALIZE : mot 55, têtes", id2[55], 4);
    check("IDENTIFY après INITIALIZE : mot 56, secteurs", id2[56], 17);

    // État : sauvegarde au milieu d'un READ, reprise dans une autre instance.
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::CYL_LO, 0); r.wr(Rig::SEC, 100); r.wr(Rig::CNT, 2);
    r.wr(Rig::CMD, 0x20);
    r.run(100);
    r.rd(Rig::CMD);
    for (int i = 0; i < 100; ++i) r.rdw(Rig::DATA);
    std::vector<uint8_t> blob;
    {
        StateArchive ar = StateArchive::saver(blob);
        r.ide.serialize(ar);
    }
    Rig q;
    q.live = r.live;
    q.ide.mount(0, img.string());
    {
        StateArchive ar = StateArchive::loader(blob.data(), blob.size());
        q.ide.serialize(ar);
        check("état : relu", ar.ok(), 1);
    }
    check("état : suite du secteur", q.rdw(Rig::DATA), pattern(100, 200) | pattern(100, 201) << 8);
    for (int i = 0; i < 155; ++i) q.rdw(Rig::DATA);
    q.run(100);
    check("état : second secteur, INTRQ", q.ide.intrq(), 1);
    q.rd(Rig::CMD);
    check("état : second secteur", q.rdw(Rig::DATA), pattern(101, 0) | pattern(101, 1) << 8);
    {
        // Chasse du 2026-12-08 : état pris à la montée de DRQ d'un WRITE MULTIPLE de 16
        // secteurs, avant le premier mot. len (8192) dépassait le tampon, agrandi seulement
        // à l'écriture : l'état, légitime, était refusé au chargement. Aucune donnée n'est
        // écrite ici. Échoue sans le correctif.
        Rig w;
        w.ide.mount(0, img.string());
        w.ide.setResetLine(false);
        w.run(460000);
        w.wr(Rig::HEAD, 0xE0); w.wr(Rig::CNT, 16);
        w.wr(Rig::CMD, 0xC6);
        w.run(100);
        w.rd(Rig::CMD);
        w.wr(Rig::CYL_LO, 0); w.wr(Rig::CYL_HI, 0); w.wr(Rig::SEC, 40); w.wr(Rig::CNT, 16);
        w.wr(Rig::CMD, 0xC5);
        w.run(100);
        check("WRITE MULTIPLE 16 : DRQ avant le premier mot", w.rd(Rig::CMD) & 0x08, 0x08);
        std::vector<uint8_t> at;
        {
            StateArchive ar = StateArchive::saver(at);
            w.ide.serialize(ar);
        }
        Rig v;
        v.live = w.live;
        v.ide.mount(0, img.string());
        StateArchive ar = StateArchive::loader(at.data(), at.size());
        v.ide.serialize(ar);
        check("WRITE MULTIPLE 16 : état pris à DRQ relu", ar.ok(), 1);
    }
    std::vector<uint8_t> bad = blob;
    // v113 : deux triplets (mode, code de délai, date sur 8 octets)
    // après les blocs de transfert. L'unité 0 attend encore des données.
    for (auto [offset, byte] : {std::pair<int, int>{0, 4}, {0, 3}, {1, 0xFE}, {2, 1}}) {
        auto corrupt = blob;
        corrupt[corrupt.size() - 20 + offset] = uint8_t(byte);
        Rig z;
        z.live = r.live;
        StateArchive ar = StateArchive::loader(corrupt.data(), corrupt.size());
        z.ide.serialize(ar);
        check("état de veille incohérent refusé", ar.ok(), 0);
    }
    {
        // Phase de l'unité 0 hors domaine : refusée. Octets : contrôle, DRV, RESET-,
        // INTRQ, paire (1 + 4 + 2), puis 8 registres, irq, traduction (2), MULTIPLE, réglages
        // gardés (SET FEATURES 66h), commande.
        bad[11 + 8 + 1 + 2 + 1 + 1 + 1] = 9;
        StateArchive ar = StateArchive::loader(bad.data(), bad.size());
        Rig z;
        z.ide.serialize(ar);
        check("état forgé refusé", ar.ok(), 0);
    }
    {
        // WRITE BUFFER complet, écriture du tampon en attente (BlockWritten) : l'état est
        // relu tel quel ; un tampon vidé (n = 0, pos = len = 0) ou une échéance repoussée à
        // l'infini sont refusés (relecture du 2026-12-04 : memcpy de 512 octets depuis un
        // tampon vide, IDE figé).
        Rig w;
        w.ide.mount(0, img.string());
        w.ide.setResetLine(false);                 // RESET- relâchée (PSG)
        w.run(460000);
        w.wr(Rig::HEAD, 0xE0);
        w.wr(Rig::CMD, 0xE8);
        w.run(100);
        for (int i = 0; i < 256; ++i) w.wrw(Rig::DATA, 0xA5A5);
        std::vector<uint8_t> wb;
        {
            StateArchive ar = StateArchive::saver(wb);
            w.ide.serialize(ar);
        }
        const std::vector<uint8_t> run512(512, 0xA5);
        const auto at = std::search(wb.begin(), wb.end(), run512.begin(), run512.end());
        check("WRITE BUFFER : tampon trouvé dans l'état", at != wb.end(), 1);
        if (at != wb.end()) {
            const std::size_t b = std::size_t(at - wb.begin());
            auto load = [&](const std::vector<uint8_t>& blob) {
                Rig z;
                z.live = w.live;
                z.ide.mount(0, img.string());
                z.ide.setResetLine(false);
                StateArchive ar = StateArchive::loader(blob.data(), blob.size());
                z.ide.serialize(ar);
                return ar.ok();
            };
            check("WRITE BUFFER en attente : état relu", load(wb), 1);
            std::vector<uint8_t> empty = wb;
            // … pos (2), len (2), taille du vecteur (4), 512 octets.
            std::fill_n(empty.begin() + std::ptrdiff_t(b) - 8, 8, uint8_t(0));
            empty.erase(empty.begin() + std::ptrdiff_t(b), empty.begin() + std::ptrdiff_t(b) + 512);
            check("état forgé : tampon vide refusé", load(empty), 0);
            std::vector<uint8_t> late = wb;
            // due (8) précède pendingError, drqUntilStatus (1 + 1), lba, remaining (4 + 4),
            // block, pos, len (3 × 2) et la taille du vecteur (4).
            const std::size_t due = b - 4 - 6 - 8 - 2 - 8;
            const int64_t far = int64_t(1) << 60;
            std::memcpy(late.data() + due, &far, 8);
            check("état forgé : échéance lointaine refusée", load(late), 0);
        }
    }

    {
        // Image au format du 68030 (identifiant AHDI « GEM » lisible tel quel en $1C7) :
        // reconnue au montage, mots échangés à la lecture comme à l'écriture. Le 68030 lit
        // alors les octets dans l'ordre du fichier.
        const fs::path cpu = dir / "ide-cpu.raw";
        {
            std::vector<uint8_t> data(64 * 512);
            for (std::size_t i = 0; i < data.size(); ++i) data[i] = uint8_t(i * 5 + 1);
            data[0x1C6] = 0x01; data[0x1C7] = 'G'; data[0x1C8] = 'E'; data[0x1C9] = 'M';
            std::fill(data.begin() + 0x1D2, data.begin() + 0x200, uint8_t(0));   // trois entrées vides
            std::ofstream(cpu, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        }
        Rig c;
        c.ide.mount(0, cpu.string());
        c.ide.setResetLine(false);
        c.run(460000);
        check("format 68030 reconnu", c.ide.cpuOrder(0), 1);
        c.wr(Rig::HEAD, 0xE0); c.wr(Rig::CYL_HI, 0); c.wr(Rig::CYL_LO, 0); c.wr(Rig::SEC, 1); c.wr(Rig::CNT, 1);
        c.wr(Rig::CMD, 0x20);
        c.run(100);
        c.rd(Rig::CMD);
        check("format 68030 : octets dans l'ordre du fichier", c.rdw(Rig::DATA), uint16_t((uint8_t(512 * 5 + 1) << 8) | uint8_t(513 * 5 + 1)));
        for (int i = 1; i < 256; ++i) c.rdw(Rig::DATA);
        c.wr(Rig::HEAD, 0xE0); c.wr(Rig::SEC, 2); c.wr(Rig::CNT, 1);
        c.wr(Rig::CMD, 0x30);
        c.run(100);
        for (int i = 0; i < 256; ++i) c.wrw(Rig::DATA, 0x1234);
        c.run(100);
        std::ifstream f(cpu, std::ios::binary);
        f.seekg(2 * 512);
        const int b0 = f.get(), b1 = f.get();
        check("format 68030 : écriture dans l'ordre du 68030", b0 << 8 | b1, 0x1234);
        Rig n;
        n.ide.mount(0, img.string());
        check("ordre ATA : pas de retournement", n.ide.cpuOrder(0), 0);

        // Partitions vues du 68030 (GEMDOS hôte) et ordre imposé (--ide-order).
        // Image au format du 68030 : la table se lit telle quelle.
        Rig p;
        p.ide.mount(0, cpu.string());
        check("partitions : image au format du 68030", p.ide.partitionCount(), 1);
        // La même table dans l'ordre du disque (paires retournées) : comptée aussi.
        const fs::path ata = dir / "ide-ata.raw";
        {
            std::ifstream in(cpu, std::ios::binary);
            std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            for (std::size_t i = 0; i + 1 < data.size(); i += 2) std::swap(data[i], data[i + 1]);
            std::ofstream(ata, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        }
        p.ide.mount(1, ata.string());
        check("ordre ATA reconnu", p.ide.cpuOrder(1), 0);
        check("partitions : maître au format du 68030 + esclave dans l'ordre du disque", p.ide.partitionCount(), 2);
        // Ordre imposé à contresens : le retournement suit le choix, pas le contenu.
        p.ide.setByteOrder(0, FalconIde::ByteOrder::Ata);
        check("ordre imposé ATA sur une image au format du 68030", p.ide.cpuOrder(0), 0);
        p.ide.setByteOrder(1, FalconIde::ByteOrder::Cpu);
        check("ordre imposé 68030 sur une image ATA", p.ide.cpuOrder(1), 1);
        p.ide.setByteOrder(0, FalconIde::ByteOrder::Auto);
        check("retour à l'ordre reconnu", p.ide.cpuOrder(0), 1);
        Rig q2;
        q2.ide.setByteOrder(0, FalconIde::ByteOrder::Cpu);
        q2.ide.mount(0, ata.string());
        check("ordre imposé avant le montage", q2.ide.cpuOrder(0), 1);
    }

    // SRST : BSY, puis signature, sans interruption ; DIAGNOSTIC : code 01h et INTRQ.
    r.wr(Rig::CTL, 0x04);
    check("SRST : BSY", r.rd(Rig::CTL), 0x80);
    r.wr(Rig::CTL, 0x00);
    r.run(3000);
    check("SRST : prêt", r.rd(Rig::CMD), 0x50);
    check("SRST : signature", r.rd(Rig::CNT) << 8 | r.rd(Rig::SEC), 0x0101);
    check("SRST : pas d'INTRQ", r.ide.intrq(), 0);
    // [B] ATA-1 § 8.1 p. 36 (b) : le reset logiciel efface la traduction d'INITIALIZE (4 × 17
    // posée plus haut) ; § 9.23 p. 52 : il désactive le mode MULTIPLE (4, posé plus haut).
    r.wr(Rig::HEAD, 0xA0); r.wr(Rig::CMD, 0xEC);
    r.run(100);
    r.rd(Rig::CMD);
    {
        std::vector<uint16_t> w(256);
        for (auto& v : w) v = r.rdw(Rig::DATA);
        check("après SRST : traduction par défaut (mot 55)", w[55], 16);
        check("après SRST : MULTIPLE désactivé (mot 59)", w[59], 0);
    }
    const auto readMultiple = [&] {
        r.wr(Rig::HEAD, 0xE0); r.wr(Rig::CYL_HI, 0); r.wr(Rig::CYL_LO, 0); r.wr(Rig::SEC, 0);
        r.wr(Rig::CNT, 1);
        r.wr(Rig::CMD, 0xC4);
        r.run(100);
        const int st = r.rd(Rig::CMD);
        if (!(st & 0x01) && (st & 0x08)) { for (int i = 0; i < 256; ++i) r.rdw(Rig::DATA); }
        return st;
    };
    // Refus d'une lecture : DRQ avec ERR jusqu'à la lecture de Status (ATA-1 § 10.1.2).
    check("après SRST : READ MULTIPLE refusé", readMultiple(), 0x59);
    const auto command = [&](uint8_t feature, uint8_t count, uint8_t cmd) {
        r.wr(Rig::ERR, feature); r.wr(Rig::CNT, count); r.wr(Rig::CMD, cmd);
        r.run(100);
        return r.rd(Rig::CMD);
    };
    const auto srst = [&] { r.wr(Rig::CTL, 0x04); r.wr(Rig::CTL, 0x00); r.run(3000); };
    // ATA-2 § 7.29 et ATA/ATAPI-4 § 8.37.10. Le disque annonce PIO 2 sans IORDY.
    for (unsigned mode = 0; mode < 256; ++mode) {
        const bool ok = mode == 0 || mode == 8 || mode == 9 || mode == 10;
        check("SET FEATURES 03h : statut", command(3, uint8_t(mode), 0xEF), ok ? 0x50 : 0x51);
        check("SET FEATURES 03h : erreur", r.rd(Rig::ERR), ok ? 0 : 4);
    }
    check("SET MULTIPLE 4", command(0, 4, 0xC6), 0x50);
    check("SET FEATURES 66h", command(0x66, 0, 0xEF), 0x50);
    srst();
    check("SET FEATURES 66h : MULTIPLE gardé au SRST", readMultiple(), 0x58);
    check("SET FEATURES CCh", command(0xCC, 0, 0xEF), 0x50);
    srst();
    check("SET FEATURES CCh : MULTIPLE de nouveau oublié au SRST", readMultiple(), 0x59);
    r.wr(Rig::HEAD, 0xA0);
    r.wr(Rig::CMD, 0x90);
    r.run(100);
    check("DIAGNOSTIC : INTRQ du maître", r.ide.intrq(), 1);
    check("DIAGNOSTIC : code 01h", r.rd(Rig::ERR), 0x01);
    // Diagnostic écrit avec DRV = 1 (esclave absent) : ATA-1 § 9.7, le maître est choisi à
    // la fin et son INTRQ se voit (relecture du 2026-12-04 : DRV restait à 1).
    r.rd(Rig::CMD);
    r.wr(Rig::HEAD, 0xB0);
    r.wr(Rig::CMD, 0x90);
    r.run(100);
    check("DIAGNOSTIC avec DRV = 1 : INTRQ du maître", r.ide.intrq(), 1);
    check("DIAGNOSTIC avec DRV = 1 : Drive/Head = 00h", r.rd(Rig::HEAD), 0x00);
    check("DIAGNOSTIC avec DRV = 1 : Status du maître", r.rd(Rig::CMD), 0x50);
    // SEEK vers le dernier secteur avec un Sector Count résiduel de 0 (256) : ATA-1 § 9.21,
    // seule l'adresse compte.
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::CYL_HI, 0); r.wr(Rig::CYL_LO, (kSectors - 1) >> 8);
    r.wr(Rig::SEC, uint8_t(kSectors - 1)); r.wr(Rig::CNT, 0);
    r.wr(Rig::CMD, 0x70);
    r.run(100);
    check("SEEK au dernier secteur, compte résiduel 256 : sans erreur", r.rd(Rig::CMD), 0x50);
    r.wr(Rig::CYL_LO, kSectors >> 8); r.wr(Rig::SEC, 0);
    r.wr(Rig::CMD, 0x70);
    r.run(100);
    check("SEEK hors du disque : IDNF", r.rd(Rig::CMD) << 8 | r.rd(Rig::ERR), 0x5110);
    // Reset matériel : SET MULTIPLE oublié.
    r.ide.setResetLine(true);
    check("RESET- : INTRQ relâchée", r.ide.intrq(), 0);
    r.ide.setResetLine(false);
    r.run(460000);
    r.wr(Rig::HEAD, 0xE0); r.wr(Rig::SEC, 0); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0xC4);
    r.run(100);
    check("après RESET- : MULTIPLE désactivé", r.rd(Rig::ERR), 0x04);
    r.rd(Rig::CMD);

    // [B] ATA-1 § 9.4 et ATA/ATAPI-4 § 6.8. CHECK POWER MODE
    // n'est ni un accès au support, ni une relance du temporisateur.
    const auto power = [&](uint8_t op = 0xE5) {
        check("CHECK POWER MODE : statut", command(0, 7, op), 0x50);
        return r.rd(Rig::CNT);
    };
    for (int base : {0xE0, 0x94}) {
        check("STANDBY IMMEDIATE", command(0, 0, base), 0x50);
        check("CHECK POWER MODE : veille", power(), 0);
        check("CHECK POWER MODE : veille conservée", power(0x98), 0);
        check("IDLE IMMEDIATE", command(0, 0, base + 1), 0x50);
        check("CHECK POWER MODE : réveil", power(), 0xFF);
        check("STANDBY", command(0, 1, base + 2), 0x50);
        r.run(6000000);
        check("STANDBY : attente du support", power(), 0);
        r.wr(Rig::HEAD, 0xE0); r.wr(Rig::SEC, 0);
        check("READ VERIFY réveille", command(0, 1, 0x40), 0x50);
        check("READ VERIFY : actif", power(), 0xFF);
        r.run(5000000);
        check("STANDBY : délai après réveil", power(), 0);
        check("IDLE désactive le délai", command(0, 0, base + 3), 0x50);
        r.run(6000000);
        check("IDLE sans délai", power(), 0xFF);
    }
    // [B] ATA/ATAPI-4 table 14. Saut d'horloge, sans attente réelle.
    for (auto [code, seconds] : {std::pair<int,int>{1,5}, {240,1200}, {241,1800},
                                 {251,19800}, {252,1260}, {253,28800}, {255,1275}}) {
        check("IDLE programme le délai", command(0, code, 0xE3), 0x50);
        r.run(int64_t(seconds) * 1000000 - 1000);
        check("IDLE : avant échéance", power(), 0xFF);
        r.run(2000);
        check("IDLE : échéance malgré CHECK", power(), 0);
    }
    check("IDLE FEh réservé", command(0, 0xFE, 0xE3), 0x51);
    check("STANDBY FEh réservé", command(0, 0xFE, 0xE2), 0x51);
    check("IDLE 5 s", command(0, 1, 0xE3), 0x50);
    r.run(3000000);
    check("IDLE IMMEDIATE conserve le délai", command(0, 0, 0xE1), 0x50);
    r.run(3000000);
    check("IDLE IMMEDIATE relance le délai", power(), 0xFF);
    const auto restorePower = [&] {
        std::vector<uint8_t> saved;
        auto out = StateArchive::saver(saved);
        r.ide.serialize(out);
        r.ide.powerOn();
        auto in = StateArchive::loader(saved.data(), saved.size());
        r.ide.serialize(in);
        check("état de veille relu", in.ok(), 1);
    };
    restorePower();
    r.run(2000000);
    check("délai repris à la bonne date", power(), 0);
    check("IDLE désactive la veille", command(0, 0, 0xE3), 0x50);
    for (int op : {0xE6, 0x99}) {
        r.wr(Rig::CMD, op);
        r.run(100);
        check("SLEEP : Alt Status", r.rd(Rig::CTL), 0x50);
        check("SLEEP : INTRQ en attente", r.ide.intrq(), 1);
        restorePower();
        check("SLEEP : Status acquitte", r.rd(Rig::CMD), 0x50);
        check("SLEEP : INTRQ relâchée", r.ide.intrq(), 0);
        restorePower();
        check("SLEEP : bus relâché", r.rd(Rig::CTL), 0);
        check("SLEEP : IDENTIFY ignoré", command(0, 0, 0xEC), 0);
        check("SLEEP : aucune IRQ", r.ide.intrq(), 0);
        if (op == 0xE6) srst();
        else { r.ide.setResetLine(true); r.ide.setResetLine(false); r.run(460000); }
        check("SLEEP : reset vers Standby", power(), 0);
        check("réveil après reset", command(0, 0, 0xE1), 0x50);
    }

    // L'échéance peut précéder RESET- sans aucune commande intermédiaire.
    check("IDLE avant RESET-", command(0, 1, 0xE3), 0x50);
    r.run(6000000);
    r.ide.setResetLine(true);
    r.ide.setResetLine(false);
    r.run(460000);
    check("RESET- conserve la veille déjà atteinte", power(), 0);
    check("retour actif", command(0, 0, 0xE1), 0x50);

    // Esclave présent : registres écrits dans les deux unités, sélection par DRV.
    const fs::path img1 = dir / "ide1.raw";
    {
        std::vector<uint8_t> data(64 * 512, 0x11);
        std::ofstream(img1, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    }
    check("montage esclave", r.ide.mount(1, img1.string()), 1);
    r.run(3000);
    check("maître endormi", command(0, 0, 0xE6), 0x50);
    r.wr(Rig::HEAD, 0xF0);
    check("esclave actif pendant SLEEP du maître", power(), 0xFF);
    check("esclave en veille", command(0, 0, 0xE0), 0x50);
    r.wr(Rig::HEAD, 0xE0);
    check("aucun réveil du maître par l'esclave", r.rd(Rig::CMD), 0);
    srst();
    check("maître revenu en veille", power(), 0);
    r.wr(Rig::HEAD, 0xF0);
    check("esclave toujours en veille", power(), 0);
    r.wr(Rig::HEAD, 0xF0); r.wr(Rig::SEC, 3); r.wr(Rig::CNT, 1);
    r.wr(Rig::CMD, 0x20);
    r.run(100);
    check("esclave : INTRQ", r.ide.intrq(), 1);
    r.wr(Rig::HEAD, 0xE0);
    check("maître choisi : INTRQ de l'esclave masquée", r.ide.intrq(), 0);
    r.wr(Rig::HEAD, 0xF0);
    r.rd(Rig::CMD);
    check("esclave : données", r.rdw(Rig::DATA), 0x1111);

    // Machine Falcon : port posé, $F0001D décodé sans disque ; ST : bus error.
    {
        auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Falcon);
        check("Machine Falcon : IDE posé", m->bus.falconIde == &m->ide, 1);
        check("Machine Falcon : $F0001D sans bus error", m->bus.busFault(0xF0001D), 0);
        check("Machine Falcon : sans disque, Status 00h", m->bus.read8(0xF0001D), 0x00);
        m->reconfigure(4u << 20, CpuCore::Moira, MachineType::Ste);
        check("Machine STE : IDE retiré", m->bus.falconIde == nullptr, 1);
        check("Machine STE : $F00000 bus error", m->bus.busFault(0xF00000), 1);
    }

    std::error_code ec;
    fs::remove_all(dir, ec);
    return failures;
}
