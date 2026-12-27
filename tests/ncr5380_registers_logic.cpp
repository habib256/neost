// Registres du NCR 5380 hors transfert : perte de BSY, RST, mode DMA, PHASE MATCH, arbitrage, parité.
// [B] NCR 5380-53C80 SCSI Interface Chip Design Manual (mars 1986, sha256 8bf11ad5…), pages du PDF
//     citées cas par cas.
#include "core/Machine.hpp"
#include "TestTemp.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

int testNcr5380Registers() {
    namespace fs = std::filesystem;
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* what, unsigned got) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[ncr5380-registers] FAIL %s (got $%02X)\n", what, got); }
    };
    std::error_code ec;
    const fs::path root = neost::testtmp::root(ec) / ("neost-ncr5380-"
        + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root, ec);
    struct Cleanup { fs::path p; ~Cleanup() { std::error_code e; fs::remove_all(p, e); } } cleanup{root};
    const fs::path image = root / "disk.scsi";
    { std::vector<char> z(8 * 512, 0); z[0] = 0x01; z[1] = 0x03;
      std::ofstream(image, std::ios::binary).write(z.data(), std::streamsize(z.size())); }

    Ncr5380 n;
    n.disks().setWriteOverlay(true);
    check(n.mount(image.string()), "mount scratch image", 0);
    auto reg = [&](unsigned r, uint8_t v) { n.writeReg(r, v); };
    auto rd = [&](unsigned r) { return unsigned(n.readReg(r)); };
    auto select = [&] { reg(0, 0x81); reg(1, 0x05); reg(1, 0x01); };
    auto ack = [&](uint8_t atn = 0) { reg(1, uint8_t(0x10 | atn)); reg(1, atn); };
    auto command = [&](std::initializer_list<uint8_t> cdb) {
        select();
        for (uint8_t b : cdb) { reg(0, b); reg(1, 0x11); reg(1, 0x01); }
        reg(1, 0);
    };

    // PDF 24, § 8.5 : comparaison permanente ; bus libre = lignes inactives = 0.
    reg(3, 0); check(rd(5) & 0x08, "PHASE MATCH with bus free and TCR 0", rd(5));
    reg(3, 1); check(!(rd(5) & 0x08), "no PHASE MATCH with bus free and TCR 1", rd(5));
    reg(3, 0);

    // PDF 16, DMA MODE : BSY nécessaire.
    reg(2, 0x02); check(!(rd(2) & 0x02), "DMA MODE refused without BSY", rd(2));
    select(); reg(2, 0x02); check(rd(2) & 0x02, "DMA MODE accepted with BSY", rd(2));
    reg(2, 0);

    // PDF 14 et 25 : RST efface tout, sauf l'IRQ et ASSERT RST.
    reg(0, 0x55); reg(1, 0x83);
    check(rd(1) == 0x80, "RST clears the other ICR bits", rd(1));
    check(rd(0) == 0, "RST clears the output register", rd(0));
    check(n.irq(), "RST raises the interrupt", rd(5));
    reg(1, 0); rd(7);
    check(!n.irq() && !(rd(4) & 0xC0), "bus free after RST", rd(4));

    // PDF 10 : parité impaire, produite par qui tient le bus.
    check(!(rd(4) & 1), "DBP idle with bus free", rd(4));
    reg(0, 0x03); reg(1, 0x01); check(rd(4) & 1, "DBP set for an even count of ones", rd(4));
    reg(0, 0x07); check(!(rd(4) & 1), "DBP clear for an odd count of ones", rd(4));
    reg(1, 0);

    // Lecture du secteur 0 ($01 $03) : la cible tient le bus.
    command({0x08, 0, 0, 0, 1, 0});
    check(((rd(4) >> 2) & 7) == 1, "DATA IN", rd(4));
    check(rd(0) == 0x01 && !(rd(4) & 1), "DBP from the target, odd byte", rd(4));
    ack(); check(rd(0) == 0x03 && (rd(4) & 1), "DBP from the target, even byte", rd(4));

    // PDF 16 : ARBITRATE posé bus occupé attend le bus libre.
    reg(0, 0x80); reg(2, 0x01);
    check(!(rd(1) & 0x40), "no arbitration while the target holds the bus", rd(1));
    for (int i = 1; i < 512; ++i) ack();
    ack();                                                  // STATUS
    ack();                                                  // COMMAND COMPLETE, bus libre
    check((rd(1) & 0x40) && (rd(4) & 0x40), "arbitration starts once the bus is free", rd(1));
    reg(2, 0); check(!(rd(1) & 0x40) && !(rd(4) & 0x40), "clearing ARBITRATE releases the bus", rd(1));

    // PDF 15 et 18 : perte de BSY sous MONITOR BUSY.
    command({0x00, 0, 0, 0, 0, 0});                         // TEST UNIT READY
    reg(2, 0x06); check(rd(2) == 0x06 && !(rd(5) & 0x04), "no BUSY ERROR while BSY is held", rd(5));
    rd(7); reg(3, 3); ack(); reg(3, 7);
    reg(1, 0x12); reg(1, 0x02);                             // dernier ACK, ATN tenu : bus libre
    check((rd(5) & 0x14) == 0x14 && n.irq(), "loss of BSY latches BUSY ERROR and IRQ", rd(5));
    check(!(rd(1) & 0x3F) && !(rd(5) & 0x03), "loss of BSY clears the low six ICR bits", rd(1));
    check(rd(2) == 0x04, "loss of BSY clears DMA MODE", rd(2));
    rd(7); check(rd(5) & 0x04, "level latch sets again while MONITOR BUSY sees no BSY", rd(5));
    reg(2, 0); rd(7); check(!(rd(5) & 0x14), "clearing MONITOR BUSY then reading port 7 acknowledges", rd(5));

    // [B] Logic Devices L5380/53C80 (LDS.5380-I, 1997), p. 5 et 7 : le mode DMA retombe au bus libre sans MONITOR BUSY,
    // END OF DMA avec lui ; LAST BYTE SENT (TCR bit 7) suit EOP en émission.
    command({0x0A, 0, 0, 0, 1, 0});                         // WRITE(6), un secteur
    reg(3, 0); reg(2, 0x02); reg(5, 0);
    for (int i = 0; i < 512; ++i) n.dmaOut(uint8_t(i));
    check(!(rd(3) & 0x80), "no LAST BYTE SENT before EOP", rd(3));
    n.endOfProcess();
    check((rd(3) & 0x80) && (rd(5) & 0x80), "EOP sets END OF DMA and LAST BYTE SENT", rd(3));
    reg(3, 3); ack(); reg(3, 7); ack();                     // STATUS, COMMAND COMPLETE
    check(!(rd(2) & 0x02), "bus free clears DMA MODE without MONITOR BUSY", rd(2));
    check(!(rd(5) & 0x84) && !(rd(3) & 0x80), "bus free clears END OF DMA, no BUSY ERROR", rd(5));
    rd(7);

    std::fprintf(stderr, "[ncr5380-registers] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
