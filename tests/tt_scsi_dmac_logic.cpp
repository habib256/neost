// Registre de contrôle du DMAC SCSI du TT ($FF8715), conduit par les registres du NCR 5380.
// [B] Atari, TT030 Hardware Reference Manual, juin 1990, § II.6.1 (p. 10-11 du PDF) et
//     § V (p. 25) : b et z en lecture seule, effacés par la lecture ; DMA coupé sur erreur
//     de bus et à la fin du compte ; GPIP5 du MFP2 actif bas tant que b ou z est posé.
// [B] Atari, « Design Specification for the TT DMAC » (TTDMA.TXT, sha256 ca6389ff…) : b et z « cleared by read »,
//     le dépassement seul « cleared by read or write ».
// [A] rapporté : essais de N. Pomarède et C. Zietz sur un TT, Hatari ad468db6 (21 décembre 2026).
#include "core/Machine.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Rewind.hpp"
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

int testTtScsiDmac() {
    int failures = 0;
    auto check = [&](bool ok, const char* what, unsigned got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-scsi-dmac] FAIL %s (got $%02X)\n", what, got); }
    };
    std::error_code ec;
    const fs::path root = neost::testtmp::root(ec) / ("neost-tt-scsi-dmac-" + uniqueTag());
    fs::create_directories(root, ec);
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code e; fs::remove_all(p, e); } } cleanup{root};
    const fs::path image = root / "disk.scsi";
    {
        std::vector<uint8_t> bytes(4 * 512, 0x5A);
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
    // Le retour arrière ne revient pas sur les secteurs écrits : refusé, comme sur Falcon.
    check(Rewind::blocker(*m) != nullptr, "SCSI disk mounted blocks rewind", 0);
    auto& scsi = m->bus.ttScsi;
    auto reg = [&](unsigned n, uint8_t v) { scsi.write(m->bus, 0xFF8781u + 2 * n, v); };
    auto dmaw = [&](unsigned off, uint8_t v) { scsi.write(m->bus, 0xFF8700u + off, v); };
    auto ctrl = [&] { return unsigned(scsi.read(m->bus, 0xFF8715u)); };
    auto gpip5 = [&] { return (m->bus.read8(0xFFFA81u) >> 5) & 1u; };
    auto pointer = [&](uint32_t a) { for (int i = 0; i < 4; ++i) dmaw(1 + 2 * i, uint8_t(a >> (24 - 8 * i))); };
    auto count = [&](uint32_t n) { for (int i = 0; i < 4; ++i) dmaw(9 + 2 * i, uint8_t(n >> (24 - 8 * i))); };

    // READ(6), LBA 1, un bloc : sélection sans arbitrage, CDB octet par octet.
    reg(0, 0x81); reg(1, 0x05); reg(1, 0x01);
    for (uint8_t b : {0x08, 0x00, 0x00, 0x01, 0x01, 0x00}) { reg(0, b); reg(1, 0x11); reg(1, 0x01); }
    reg(1, 0); reg(3, 1);                                  // phase DATA IN attendue
    dmaw(0x15, 0);                                         // sens : depuis le port
    pointer(0x00C00000u); count(512);                      // hors RAM : erreur de bus
    reg(2, 0x0A); reg(7, 0);                               // DMA + EOP, départ en réception
    dmaw(0x15, 0x02);
    check(gpip5() == 0, "bus error pulls GPIP5 low", gpip5());
    check(ctrl() == 0x80, "bus error: b set, DMA disabled", 0);
    check(ctrl() == 0x00, "b cleared by the first read", 0);
    check(gpip5() == 1, "GPIP5 released after the read", gpip5());

    pointer(0x10000u);                                     // reprise sur une adresse valide
    dmaw(0x15, 0x02);
    check(m->bus.read8(0x10000u) == 0x5A && m->bus.read8(0x101FFu) == 0x5A, "sector reached ST-RAM", 0);
    check(gpip5() == 0, "terminal count pulls GPIP5 low", gpip5());
    const unsigned done = ctrl();
    check(done == 0x40, "terminal count: z set, DMA disabled", done);
    const unsigned after = ctrl();
    check(after == 0x00, "z cleared by the first read", after);
    check(gpip5() == 1, "GPIP5 released after the read", gpip5());

    // Une écriture du registre garde b et z, et l'interruption avec eux.
    auto selectRead = [&] {
        m->reset();
        reg(0, 0x81); reg(1, 0x05); reg(1, 0x01);
        for (uint8_t b : {0x08, 0x00, 0x00, 0x01, 0x01, 0x00}) { reg(0, b); reg(1, 0x11); reg(1, 0x01); }
        reg(1, 0); reg(3, 1);
    };
    selectRead();
    dmaw(0x15, 0); pointer(0x00C00000u); count(512);
    reg(2, 0x0A); reg(7, 0);
    dmaw(0x15, 0x02);
    dmaw(0x15, 0xC0);                                      // ni coupé ni posé par l'écriture
    check(gpip5() == 0, "a control write keeps the interrupt", gpip5());
    pointer(0x10000u);
    dmaw(0x15, 0x02);                                      // b encore posé : le DMA repart quand même
    check(m->bus.read8(0x101FFu) == 0x5A, "a stale status bit does not block the next DMA", 0);
    const unsigned both = ctrl();
    check(both == 0xC0, "b kept by writes, z added at terminal count", both);
    check(ctrl() == 0 && gpip5() == 1, "one read clears both", 0);
    dmaw(0x15, 0xC0);
    check(ctrl() == 0, "b and z are read only", 0);

    // Le compte mis à zéro par le CPU pose z si le DMA est armé, pas sinon. Même puce côté SCC ($FF8C00).
    for (const uint32_t base : {0xFF8700u, 0xFF8C00u}) {
        const unsigned line = base == 0xFF8700u ? 5 : 2;
        m->reset();
        auto w = [&](unsigned off, uint8_t v) { m->bus.write8(base + off, v); };
        auto status = [&] { return unsigned(m->bus.read8(base + 0x15)); };
        auto pin = [&] { return (m->bus.read8(0xFFFA81u) >> line) & 1u; };
        w(0x0D, 0x20); w(0x0D, 0x00);
        check(status() == 0 && pin() == 1, "count zeroed with DMA off: no z", base & 0xFF);
        w(0x0D, 0x20); w(0x15, 0x02);
        w(0x0D, 0x00); w(0x0F, 0x60);                      // $2000 → $0000 → $0060 : z reste posé
        check(pin() == 0, "count zeroed with DMA on: interrupt", pin());
        const unsigned got = status();
        check(got == 0x42, "count zeroed with DMA on: z set, DMA still armed", got);
        check(pin() == 1, "interrupt released by the read", pin());
        w(0x0F, 0x00); w(0x0F, 0x00);
        check(status() == 0x42, "z set again on the next zero", 0);
        w(0x0F, 0x00);
        check(status() == 0x02, "zero written over zero: no z", 0);
    }
    return failures;
}
