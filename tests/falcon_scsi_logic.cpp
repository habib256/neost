// SCSI du Falcon030 : le 53C80 derrière le DMA ST en mode HDC (io/Fdc.cpp, io/Ncr5380.hpp).
// Machine Falcon complète, image scratch sous calque d'écriture (le fichier hôte reste intact).
// Attentes :
//   [B] schéma Falcon030 rév. A feuille 7 : registre du 5380 = bits 2-0 de $FF8606, EOP inactif,
//       IRQ → HDINT ; feuille 2 : GPIP5 = ET câblé de XDISKINT (FDC, SCSI) et de l'IDE.
//   [B] NCR 5380-53C80 Design Manual (mars 1986) § 6, § 8.5 : registres, IRQ de non-concordance
//       de phase en mode DMA, acquittée par la lecture du registre 7.
//   [C] EmuTOS bios/scsi.c : séquence de sélection, de commande et de DMA du pilote Falcon.
//   [D] Hatari ncr5380.c:736-745 @ a03cd7c3 : adresse de fin +16 quand DATA IN est coupée.
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/StateArchive.hpp"
#include "io/Mfp.hpp"

#include <cstdio>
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

namespace fs = std::filesystem;

namespace {
uint8_t pattern(uint32_t lba, uint32_t i) { return uint8_t(0x30 + lba * 11 + i * 5 + (i >> 8)); }
}

int testFalconScsi() {
    int failures = 0;
    const auto check = [&](const char* what, long long got, long long want) {
        if (got != want) {
            ++failures;
            std::fprintf(stderr, "[falcon-scsi] FAIL %s (got $%llX, want $%llX)\n", what, got, want);
        }
    };
    std::error_code ec;
    const fs::path root = neost::testtmp::root(ec) / ("neost-falcon-scsi-" + uniqueTag());
    fs::create_directories(root, ec);
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code e; fs::remove_all(p, e); } } cleanup{root};
    const fs::path image = root / "disk.scsi";
    {
        std::vector<uint8_t> bytes(8 * 512);
        for (uint32_t lba = 0; lba < 8; ++lba)
            for (uint32_t i = 0; i < 512; ++i) bytes[lba * 512 + i] = pattern(lba, i);
        std::ofstream f(image, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
    auto m = std::make_unique<Machine>(4u << 20, CpuCore::Moira, MachineType::Falcon);
    m->bus.rom.assign(512u << 10, 0);
    m->bus.romBase = 0xE00000;
    const uint8_t vectors[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};   // SSP $10000, BRA.S *
    std::copy(std::begin(vectors), std::end(vectors), m->bus.rom.begin());
    m->reset();

    Bus& bus = m->bus;
    // $FF8606 puis $FF8604 en mots, comme le pilote (fscsi_put / fscsi_get).
    const auto ctl = [&](uint16_t v) { bus.write16(0xFF8606u, v); };
    const auto reg = [&](unsigned n, uint8_t v) { ctl(uint16_t(0x88 | n)); bus.write16(0xFF8604u, v); };
    const auto get = [&](unsigned n) { ctl(uint16_t(0x88 | n)); return unsigned(bus.read16(0xFF8604u) & 0xFF); };
    const auto gpip5 = [&] { return (bus.read8(0xFFFA01u) >> 5) & 1u; };
    const auto dmaAddr = [&] {
        return uint32_t(bus.read8(0xFF8609u)) << 16 | uint32_t(bus.read8(0xFF860Bu)) << 8 | bus.read8(0xFF860Du);
    };
    const auto setAddr = [&](uint32_t a) {
        bus.write8(0xFF8609u, uint8_t(a >> 16)); bus.write8(0xFF860Bu, uint8_t(a >> 8)); bus.write8(0xFF860Du, uint8_t(a));
    };
    // Sélection de la cible 0 par l'initiateur 7, sans ATN, puis CDB octet par octet (PIO).
    const auto select = [&] {
        reg(3, 0); reg(4, 0); reg(2, 0);
        reg(0, 0x81); reg(1, 0x05);
        return get(4);
    };
    const auto command = [&](std::initializer_list<uint8_t> cdb) {
        reg(1, 0x01);                                      // SEL relâché : la cible prend la main
        reg(3, 2);                                         // phase COMMAND
        for (uint8_t b : cdb) { reg(0, b); reg(1, 0x11); reg(1, 0x01); }
        reg(1, 0);
    };
    // Préparation DMA du pilote EmuTOS (setup_falcon_dma) puis départ : $0000 ou $0100.
    const auto dma = [&](bool write, uint32_t addr, uint16_t sectors) {
        reg(2, 0x02);                                      // mode DMA d'initiateur, sans EOP
        setAddr(addr);
        const uint16_t start = write ? 0x0090 : 0x0190;
        ctl(start); ctl(uint16_t(start ^ 0x0100));         // toggle_dmaout : DMA remis à zéro
        bus.write16(0xFF8604u, sectors);                   // compteur de secteurs (SCREG)
        if (write) { ctl(0x018D); bus.write16(0xFF8604u, 0); ctl(0x0100); }   // Start DMA Send
        else       { ctl(0x008F); bus.write16(0xFF8604u, 0); ctl(0x0000); }   // Start DMA Initiator Receive
    };
    // Fin de commande en PIO : STATUS puis MESSAGE IN, bus libre.
    const auto finish = [&] {
        (void)get(7);
        reg(2, 0);
        reg(3, 3);
        const unsigned status = get(0);
        reg(1, 0x10); reg(1, 0);
        reg(3, 7);
        const unsigned message = get(0);
        reg(1, 0x10); reg(1, 0);
        return status << 8 | message;
    };

    // --- Registres par le DMA ST, cible absente ----------------------------------------
    check("arbitrage : AIP dans l'ICR", (reg(0, 0x80), reg(2, 0x01), get(1) & 0x40), 0x40);
    reg(2, 0);
    check("cible absente : BSY jamais rendu", select() & 0x40, 0);
    reg(1, 0);
    check("cible absente : pas d'IRQ, GPIP5 haut", gpip5(), 1);

    bus.ttScsi.setWriteOverlay(true);
    check("montage de l'image scratch", bus.ttScsi.mount(image.string()), 1);
    m->reset();

    // --- READ(6) LBA 1, un bloc, par DMA -------------------------------------------------
    check("sélection : BSY|SEL, DBP (parité impaire de $81)", select(), 0x43);
    command({0x08, 0x00, 0x00, 0x01, 0x01, 0x00});
    check("phase DATA IN annoncée", (get(4) >> 2) & 7, 1);
    reg(3, 1);
    for (uint32_t i = 0; i < 512; ++i) bus.ram[0x20000 + i] = 0xEE;
    dma(false, 0x20000, 1);
    check("DMA en vol : RAM pas encore écrite", bus.ram[0x20000], 0xEE);
    check("DMA en vol : adresse inchangée", dmaAddr(), 0x20000);
    m->runFrame();
    bool same = true;
    for (uint32_t i = 0; i < 512; ++i) same &= bus.ram[0x20000 + i] == pattern(1, i);
    check("secteur 1 en ST-RAM", same, 1);
    check("adresse DMA : +512", dmaAddr(), 0x20200);
    check("compteur de secteurs à zéro ($FF8606 bit 1)", bus.read16(0xFF8606u) & 2, 0);
    check("fin de DATA IN : IRQ du 5380 (Bus&Status bit 4)", get(5) & 0x10, 0x10);
    check("IRQ → GPIP5 bas", gpip5(), 0);
    check("statut GOOD, COMMAND COMPLETE", finish(), 0x0000);
    check("registre 7 lu : GPIP5 relâché", gpip5(), 1);

    // --- ET câblé sur GPIP5 : IRQ SCSI et ligne IDE ----------------------------------
    select();
    command({0x00, 0x00, 0x00, 0x00, 0x00, 0x00});          // TEST UNIT READY : STATUS directe
    reg(2, 0x02);                                           // mode DMA : non-concordance → IRQ
    check("TEST UNIT READY : IRQ de phase", gpip5(), 0);
    m->mfp.setIdeLine(true);
    (void)get(7);
    check("IRQ SCSI acquittée, IDE tenue : GPIP5 reste bas", gpip5(), 0);
    m->mfp.setIdeLine(false);
    check("IDE relâchée : GPIP5 haut", gpip5(), 1);
    check("TEST UNIT READY : GOOD", finish(), 0x0000);

    // --- WRITE(6) LBA 2 par DMA, relu par READ(6) ----------------------------------------
    for (uint32_t i = 0; i < 512; ++i) bus.ram[0x30000 + i] = uint8_t(i ^ 0xA5);
    select();
    command({0x0A, 0x00, 0x00, 0x02, 0x01, 0x00});
    check("phase DATA OUT annoncée", (get(4) >> 2) & 7, 0);
    reg(3, 0); reg(1, 0x01);                                // bus de données au 5380
    dma(true, 0x30000, 1);
    m->runFrame();
    check("fin de DATA OUT : IRQ", gpip5(), 0);
    check("adresse DMA après écriture : +512", dmaAddr(), 0x30200);
    reg(1, 0);
    check("WRITE : GOOD", finish(), 0x0000);
    select();
    command({0x08, 0x00, 0x00, 0x02, 0x01, 0x00});
    reg(3, 1);
    dma(false, 0x40000, 1);
    m->runFrame();
    same = true;
    for (uint32_t i = 0; i < 512; ++i) same &= bus.ram[0x40000 + i] == uint8_t(i ^ 0xA5);
    check("secteur écrit relu", same, 1);
    check("relecture : GOOD", finish(), 0x0000);

    // --- Compte épuisé avant la fin de DATA IN : +16, pas d'IRQ (EOP inactif) ----------
    select();
    command({0x08, 0x00, 0x00, 0x03, 0x02, 0x00});          // deux blocs, LBA 3-4
    reg(3, 1);
    dma(false, 0x50000, 1);
    m->runFrame();
    check("coupure : adresse de fin +16", dmaAddr(), 0x50210);
    check("coupure : pas d'IRQ de fin de compte", gpip5(), 1);
    check("coupure : la cible reste en DATA IN", (get(4) >> 2) & 7, 1);
    // Section « falcon-scsi » : aller-retour en pleine phase DATA IN, puis reset et rechargement.
    {
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); bus.ttScsi.serializeFalcon(ar); check("état : sauvegarde", ar.ok(), 1); }
        bus.ttScsi.resetChip();
        check("état : puce remise à zéro", (get(4) >> 2) & 7, 0);
        { StateArchive ar = StateArchive::loader(blob.data(), blob.size()); bus.ttScsi.serializeFalcon(ar);
          check("état : rechargement", ar.ok() && ar.consumed(), 1); }
        check("état : la cible est de nouveau en DATA IN", (get(4) >> 2) & 7, 1);
        std::vector<uint8_t> id;
        { StateArchive ar = StateArchive::saver(id); bus.ttScsi.serializeIdentity(ar, Ncr5380::kFalconLabels); }
        { StateArchive ar = StateArchive::loader(id.data(), id.size());
          bus.ttScsi.serializeIdentity(ar, Ncr5380::kFalconLabels); check("état : identité du média", ar.ok(), 1); }
    }
    // Reprise par le pilote : nouveau compte, nouvelle adresse.
    dma(false, 0x50200, 1);
    m->runFrame();
    same = true;
    for (uint32_t i = 0; i < 512; ++i)
        same &= bus.ram[0x50000 + i] == pattern(3, i) && bus.ram[0x50200 + i] == pattern(4, i);
    check("deux blocs reçus en deux comptes", same, 1);
    check("reprise : IRQ en fin de phase", gpip5(), 0);
    check("deux blocs : GOOD", finish(), 0x0000);

    // --- Compteur de secteurs sur 14 bits, sens contraire refusé ------------------------
    select();
    command({0x08, 0x00, 0x00, 0x05, 0x01, 0x00});
    reg(3, 1);
    // Départ en réception côté 5380, mais SDMA ouvert en écriture ($0100) : CRW contraire.
    reg(2, 0x02);
    setAddr(0x60000);
    ctl(0x0190); ctl(0x0090); bus.write16(0xFF8604u, 1);
    ctl(0x008F); bus.write16(0xFF8604u, 0); ctl(0x0100);
    m->runFrame();
    check("sens contraire : rien n'est acquitté", dmaAddr(), 0x60000);
    dma(false, 0x60000, 0x100);                             // 256 : nul sur 8 bits
    m->runFrame();
    check("compte $100 accepté (14 bits)", bus.ram[0x60000], pattern(5, 0));
    check("compte $100 : GOOD", finish(), 0x0000);

    // --- $FF860F : bit 3 à 0 (attendu par TOS 4 et EmuTOS avant un DMA) ----------------
    bus.write16(0xFF860Eu, 0x00FF);
    // Seul le bit 3 est un contrat ([C] EmuTOS bios/scsi.c, TOS 4 attend qu'il soit à 0) ;
    // les autres bits relus sont un choix [F] du modèle, non jugé ici.
    check("$FF860F relu, bit 3 à 0", bus.read8(0xFF860Fu) & 0x08, 0x00);
    bus.write16(0xFF860Eu, 0x0000);

    // --- RESET (XRESET) : registres du 5380 effacés, IRQ retombée ------------------------
    select();
    command({0x00, 0x00, 0x00, 0x00, 0x00, 0x00});
    reg(2, 0x02);
    check("avant reset : IRQ", gpip5(), 0);
    bus.peripheralReset();
    check("après RESET : GPIP5 haut", gpip5(), 1);
    check("après RESET : mode effacé", get(2), 0);

    // --- Câblage GPIP du Falcon voisin : I1/I2 ne sont pas DCD/CTS (port série = SCC) ------
    m->mfp.setRs232Dcd(true);
    m->mfp.setRs232Cts(true);
    check("Falcon : DCD/CTS du MFP sans effet sur I1/I2", (bus.read8(0xFFFA01u) >> 1) & 3, 3);
    m->mfp.setRs232Dcd(false);
    m->mfp.setRs232Cts(false);
    return failures;
}
