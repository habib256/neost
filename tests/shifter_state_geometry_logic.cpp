// [interne] Robustesse du chargeur d'état, aucune affirmation sur le matériel.
// Save-state du Shifter : la géométrie du tampon est LIÉE à la résolution verrouillée.
// Un .state forgé (curW_ = 1024, frame_ assorti) passait les bornes lâches et
// renderLine décodait 928 px dans son tampon de pile idx[660] (SIGABRT).
#include "core/Bus.hpp"
#include "core/Shifter.hpp"
#include "io/Mfp.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

int testShifterStateGeometry() {
    int checks = 0, failures = 0;
    auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++failures; std::fprintf(stderr, "[shifter-state-geometry] FAIL: %s\n", label); }
    };
    Bus bus;
    Shifter sh(bus);
    std::vector<uint8_t> bytes;
    { auto ar = StateArchive::saver(bytes); sh.serialize(ar); }
    {
        auto ar = StateArchive::loader(bytes.data(), bytes.size()); sh.serialize(ar);
        check(ar.ok(), "untouched state reloads");
    }
    // Géométrie basse rés bordée telle que sérialisée : w, h, ah, x, y (int32 LE).
    const int32_t geo[5] = { 416, sh.height(), 200, 48, sh.activeTop() };
    uint8_t pat[sizeof geo]; std::memcpy(pat, geo, sizeof geo);
    size_t at = SIZE_MAX;
    for (size_t i = 0; i + sizeof pat <= bytes.size(); ++i)
        if (std::memcmp(bytes.data() + i, pat, sizeof pat) == 0) { at = i; break; }
    check(at != SIZE_MAX, "bordered low-res geometry found in stream");
    if (at == SIZE_MAX) return failures;
    // Forge : curW_ 416 → 1024, frame_ grossi pour passer le contrôle de taille.
    const size_t cntAt = at + sizeof pat + 2;              // + frameMode_ + frameSync_
    uint32_t count = 0; std::memcpy(&count, bytes.data() + cntAt, 4);
    check(count == 416u * sh.height(), "framebuffer size follows geometry");
    if (count != 416u * sh.height()) return failures;
    // Les anciens états PAL omettaient les neuf premières lignes du tampon.
    const int32_t oldHeight = 276, oldTop = 29;
    const uint32_t oldCount = 416u * oldHeight;
    check(sh.height() == 285 && sh.activeTop() == 38, "PAL geometry includes the top background");
    if (count > oldCount) {
        auto legacy = bytes;
        std::memcpy(legacy.data() + at + 4, &oldHeight, 4);
        std::memcpy(legacy.data() + at + 16, &oldTop, 4);
        std::memcpy(legacy.data() + cntAt, &oldCount, 4);
        legacy.erase(legacy.begin() + cntAt + 4, legacy.begin() + cntAt + 4 + (count - oldCount) * 4);
        Shifter restored(bus);
        auto ar = StateArchive::loader(legacy.data(), legacy.size());
        restored.serialize(ar);
        check(ar.ok() && restored.height() == oldHeight, "legacy PAL framebuffer reloads");
        if (ar.ok()) {
            restored.finishFrame();
            check(restored.height() == 285 && restored.activeTop() == 38,
                  "first completed PAL frame restores the full field");
        }
    }
    const int32_t wide = 1024;
    std::vector<uint8_t> forged(bytes.begin(), bytes.begin() + cntAt);
    std::memcpy(forged.data() + at, &wide, 4);
    const uint32_t newCount = 1024u * sh.height();
    forged.insert(forged.end(), reinterpret_cast<const uint8_t*>(&newCount),
                  reinterpret_cast<const uint8_t*>(&newCount) + 4);
    forged.insert(forged.end(), size_t(newCount) * 4, 0);
    forged.insert(forged.end(), bytes.begin() + cntAt + 4 + size_t(count) * 4, bytes.end());
    {
        auto ar = StateArchive::loader(forged.data(), forged.size()); sh.serialize(ar);
        check(!ar.ok(), "geometry wider than the locked resolution is rejected");
    }
    // Rendu TT-medium. Le motif encode cinq pixels connus et vérifie
    // la banque non nulle, les quatre plans et le passage à la ligne suivante.
    bus.machine = MachineType::Tt;
    bus.shifter = &sh;
    bus.ram.assign(2u << 20, 0);
    sh.reset();
    sh.write8(0xFF8201u, 1);
    sh.write8(0xFF8203u, 0x20);
    sh.write8(0xFF820Du, 0x5F);
    const uint32_t base = 0x12058u;
    check(sh.read8(0xFF820Du) == 0x58, "TT video base low byte is eight-byte aligned");
    bus.ram[base] = 0x80;         // plan 0, pixel 0
    bus.ram[base + 2] = 0x40;     // plan 1, pixel 1
    bus.ram[base + 4] = 0x20;     // plan 2, pixel 2
    bus.ram[base + 6] = 0x10;     // plan 3, pixel 3
    bus.ram[base + 320] = 0x80;   // ligne 1, pixel 0
    bus.ram[base + 320 * 480 - 7] = 1; // bit 0 du premier plan dans le dernier groupe
    bus.write16(0xFF8262u, 0x0403);
    bus.write16(0xFF8460u, 0x0FFF); // index 0 dans la banque 3
    bus.write16(0xFF8462u, 0x0F00);
    bus.write16(0xFF8464u, 0x00F0);
    bus.write16(0xFF8468u, 0x000F);
    bus.write16(0xFF8470u, 0x0123);
    sh.renderFrame();
    check(sh.width() == 640 && sh.height() == 480 &&
          sh.activeLeft() == 0 && sh.activeTop() == 0 &&
          sh.activeWidth() == 640 && sh.activeHeight() == 480,
          "TT medium exposes an unbordered 640x480 image");
    if (sh.width() == 640 && sh.height() == 480) {
        const uint32_t* pixels = sh.pixels();
        check(pixels[0] == 0xFFFF0000u && pixels[1] == 0xFF00FF00u &&
              pixels[2] == 0xFF0000FFu && pixels[3] == 0xFF112233u &&
              pixels[4] == 0xFFFFFFFFu,
              "TT four planes, big-endian words and selected 0RGB palette");
        check(pixels[640] == 0xFFFF0000u && pixels[640 * 480 - 1] == 0xFFFF0000u,
              "TT line pitch and final planar word group");
    }
    sh.beginFrame();
    check(sh.height() == 480 && sh.rasterLines() == 480,
          "TT image survives the next scheduled raster");
    sh.write8(0xFF8201u, 0x1F);
    sh.write8(0xFF8203u, 0xFF);
    sh.renderFrame();
    check(sh.width() == 640 && sh.height() == 480 && sh.pixels()[0] == 0xFF000000u,
          "TT incomplete screen span returns a black frame");
    sh.write8(0xFF8201u, 0xC1);
    sh.write8(0xFF8203u, 0x20);
    sh.write8(0xFF820Du, 0x58);
    sh.renderFrame();
    check(sh.read8(0xFF8201u) == 0xC1 && sh.pixels()[0] == 0xFF000000u,
          "TT out-of-range high address does not alias into ST RAM");
    // [B] Manuel TT030 § III.8.1–2 : construire les indices 0 à 255
    // sur la première ligne puis vérifier la palette sans décalage de banque.
    sh.write8(0xFF8201u, 1);
    sh.write8(0xFF820Du, 0x58);
    std::fill_n(bus.ram.begin() + base, 320 * 480, uint8_t(0));
    bus.write16(0xFF8262u, 0x0703);
    for (int group = 0; group < 16; ++group) {
        for (int plane = 0; plane < 8; ++plane) {
            uint16_t word = 0;
            for (int x = 0; x < 16; ++x)
                word |= (((group * 16 + x) >> plane) & 1) << (15 - x);
            bus.ram[base + group * 16 + plane * 2] = uint8_t(word >> 8);
            bus.ram[base + group * 16 + plane * 2 + 1] = uint8_t(word);
        }
    }
    for (unsigned i = 0; i < 256; ++i)
        bus.write16(0xFF8400u + 2 * i, uint16_t(i));
    bus.ram[base + 320 + 14] = 0x80;            // plan 7, ligne 1, pixel 0
    bus.ram[base + 320 * 480 - 1] = 1;          // plan 7, dernier pixel
    sh.renderFrame();
    check(sh.width() == 320 && sh.height() == 480 &&
          sh.activeWidth() == 320 && sh.activeHeight() == 480,
          "TT low exposes a 320x480 image after TT medium");
    if (sh.width() == 320 && sh.height() == 480) {
        const uint32_t* pixels = sh.pixels();
        bool paletteOk = true;
        for (unsigned i = 0; i < 256; ++i) {
            const uint32_t argb = 0xFF000000u | ((i >> 4) * 17u << 8) | ((i & 15) * 17u);
            if (pixels[i] != argb) paletteOk = false;
        }
        check(paletteOk, "TT low addresses all 256 colors with a nonzero ST bank");
        check(pixels[320] == 0xFF008800u && pixels[320 * 480 - 1] == 0xFF008800u,
              "TT low line pitch and last bit of the eighth plane");
        bus.write16(0xFF8262u, 0x0403);
        check(sh.width() == 320, "display width follows the completed frame until redraw");
        sh.renderFrame();
        check(sh.width() == 640, "TT medium geometry restored after TT low");
    }
    bus.write16(0xFF8262u, 0);
    sh.renderFrame();
    check(sh.height() != 480, "TT mode transition discards the previous image");
    check(sh.width() == 320 && sh.height() == 200, "TT ST low scans 320x200");
    bus.write16(0xFF8262u, 0x0100u);
    sh.renderFrame();
    check(sh.width() == 640 && sh.height() == 200 && bus.read8(0xFF8260u) == 1,
          "TT ST medium scans 640x200 and updates the ST shift register");

    Mfp monitor;
    bus.mfp = &monitor;
    bus.write8(0xFF8260u, 2);
    check(bus.read8(0xFF8262u) == 2, "TT ST mode write selects duochrome");
    std::fill_n(bus.ram.begin() + base, 153600, uint8_t(0));
    bus.ram[base] = 0x40;
    bus.write16(0xFF85FCu, 0x01A3);
    bus.write16(0xFF85FEu, 0x0E57);
    bus.write16(0xFF8400u, 0);
    sh.renderFrame();
    check(sh.width() == 640 && sh.height() == 400 && sh.refreshHz() == 60 &&
          sh.pixels()[0] == 0xFF11AA33u && sh.pixels()[1] == 0xFFEE5577u,
          "TT duochrome uses physical palette entries 254 and 255");
    bus.write16(0xFF8400u, 2);
    sh.renderFrame();
    check(sh.pixels()[0] == 0xFFEE5577u && sh.pixels()[1] == 0xFF11AA33u,
          "TT duochrome inverts with bit 1 of palette register 0");
    bus.write16(0xFF8262u, 0x9203);
    bus.write16(0xFF8400u, 0);
    sh.renderFrame();
    check(sh.pixels()[0] == 0xFFA3A3A3u && sh.pixels()[1] == 0xFF575757u &&
          sh.pixels()[2] == 0xFF575757u && sh.pixels()[640] == 0xFFA3A3A3u,
          "TT HyperMono and sample-and-hold apply to the scanned indices");

    bus.write16(0xFF8262u, 0x0600u);
    sh.renderFrame();
    check(sh.width() == 1280 && sh.height() == 960 && sh.pixels()[0] == 0xFF000000u,
          "VGA monitor cannot receive the TT high ECL image");
    monitor.setColorMonitor(false);
    bus.ram[base + 153599] = 1;
    sh.renderFrame();
    check(sh.width() == 1280 && sh.height() == 960 && sh.refreshHz() == 72 &&
          sh.pixels()[0] == 0xFFFFFFFFu && sh.pixels()[1] == 0xFF000000u &&
          sh.pixels()[1280 * 960 - 1] == 0xFF000000u,
          "TT high ECL displays 960 lines of one bit per pixel");

    int64_t fc = 0;
    sh.setBeamClock([&] { return fc; });
    sh.beginFrame();
    const auto g = sh.geometry();
    auto counter = [&] {
        return (uint32_t(sh.read8(0xFF8205u)) << 16) |
               (uint32_t(sh.read8(0xFF8207u)) << 8) | sh.read8(0xFF8209u);
    };
    check(g.cyclesPerLine == 112 && g.linesPerFrame == 1004 &&
          g.displayLines == 960 && counter() == base, "TT high beam geometry and frame reload");
    fc = int64_t(g.dispStartLine) * g.cyclesPerLine + g.lineStartCycle + 4;
    check(counter() == base + 8, "TT video counter steps by a 64-bit fetch during DE");
    sh.write8(0xFF8209u, 0);
    sh.write8(0xFF820Du, 0x68);
    check(counter() == base + 8, "TT video counter is read-only and base is latched");
    fc += g.cyclesPerLine;
    check(counter() == base + 160 + 8, "TT high video counter advances by 160 bytes per line");

    std::vector<uint8_t> ttState;
    { auto ar = StateArchive::saver(ttState); sh.serialize(ar); }
    Shifter loaded(bus);
    { auto ar = StateArchive::loader(ttState.data(), ttState.size()); loaded.serialize(ar);
      check(ar.ok(), "TT raster state reloads"); }
    check(loaded.geometry().linesPerFrame == 1004 && loaded.width() == 1280 &&
          loaded.height() == 960 && loaded.pixels()[1] == 0xFF000000u,
          "TT raster state restores the beam and the finished image");

    monitor.setColorMonitor(true);
    bus.write16(0xFF8262u, 0x0400u);
    sh.write8(0xFF820Du, 0x58);
    std::fill_n(bus.ram.begin() + base, 153600, uint8_t(0));
    bus.write16(0xFF8400u, 0x0F00);
    fc = 0;
    sh.beginFrame();
    const auto colorGeometry = sh.geometry();
    fc = int64_t(colorGeometry.dispStartLine) * colorGeometry.cyclesPerLine +
         colorGeometry.lineStartCycle + 1;
    bus.write16(0xFF8400u, 0x000F);
    sh.renderLine(0);
    sh.renderLine(1);
    sh.finishFrame();
    check(sh.width() == 640 && sh.pixels()[3] == 0xFFFF0000u &&
          sh.pixels()[4] == 0xFF0000FFu && sh.pixels()[640] == 0xFF0000FFu,
          "TT palette writes preserve the pixels already scanned");
    sh.setBeamClock({});
    bus.mfp = nullptr;

    // VIDEL : deux lignes mémoire avec un mot de saut et une banque non nulle.
    bus.machine = MachineType::Falcon;
    bus.shifter = &sh;
    bus.resetFalconIo();
    sh.reset();
    // Base par le VIDEL ($FF8201/03) ; registres de timing non programmés : repli sur une
    // trame ST et image rendue d'un bloc, sans bordure (cf. Videl::layout).
    const uint32_t vbase = 0x20000;
    bus.write8(0xFF8201, 0x02);
    bus.write8(0xFF8203, 0x00);
    std::fill_n(bus.ram.begin() + vbase, 1024, uint8_t(0));
    bus.write16(0xFF8210, 4);
    bus.write16(0xFF820E, 1);
    bus.write16(0xFF82A8, 30);
    bus.write16(0xFF82AA, 38);
    bus.write16(0xFF82C2, 1);
    bus.write16(0xFF8266, 3); // banque 3, quatre plans, palette Falcon
    bus.write32(0xFF98C4, 0xFC000000);
    bus.write32(0xFF98C8, 0x00800000);
    bus.ram[vbase] = 0x80;
    bus.ram[vbase + 10] = 0x80;    // pas de 10 octets : la ligne se lit depuis le mot long $08, plan 1 au mot $0A
    sh.renderFrame();
    check(sh.width() == 16 && sh.snapLiveHeight() == 2 &&
          sh.pixels()[0] == 0xFFFF0000u && sh.pixels()[16] == 0xFF008200u,
          "Falcon planar words, palette bank, RGB666, line offset and double line mode");
    bus.write16(0xFF8266, 0x10);
    bus.write16(0xFF8210, 8);
    bus.write32(0xFF9A04, 0x000000FC);  // indice 129
    bus.ram[vbase + 10] = 0;
    bus.ram[vbase + 14] = 0x80;
    sh.renderFrame();
    check(sh.width() == 16 && sh.height() == 2 && sh.pixels()[0] == 0xFF0000FFu,
          "Falcon eight-plane pixel uses the full 256-color palette");
    bus.write16(0xFF8266, 0x100);
    bus.write16(0xFF8210, 2);
    bus.ram[vbase] = 0x07;
    bus.ram[vbase + 1] = 0xE0;
    bus.ram[vbase + 3] = 0x1F;
    sh.renderFrame();
    check(sh.width() == 2 && sh.height() == 2 &&
          sh.pixels()[0] == 0xFF00FF00u && sh.pixels()[1] == 0xFF0000FFu,
          "Falcon packed true color reads big-endian RGB565 pixels");
    bus.write16(0xFF8266, 0);
    bus.write8(0xFF8260, 1);
    bus.write16(0xFF8242, 0x0F00);
    bus.ram[vbase] = 0x80;
    bus.ram[vbase + 2] = 0;
    sh.renderFrame();
    check(bus.read8(0xFF8260) == 1 && sh.width() == 640 && sh.height() == 2 &&
          sh.pixels()[0] == 0xFFFF0000u,
          "Falcon STSHIFT selects STE palette, line width and VGA double line mode");
    bus.write16(0xFF8266, 0x400);
    bus.write16(0xFF8210, 1);
    bus.write16(0xFF82C2, 2);
    bus.write32(0xFF9804, 0x000000FC);
    sh.renderFrame();
    check(sh.width() == 16 && sh.height() == 8 && sh.pixels()[0] == 0xFF0000FFu,
          "Falcon SPSHIFT restores the native palette in one-plane interlaced mode");
    bus.write8(0xFF8201, uint8_t(bus.ram.size() >> 16));   // base juste après la ST-RAM
    bus.write8(0xFF8203, uint8_t(bus.ram.size() >> 8));
    sh.renderFrame();
    check(sh.width() == 16 && sh.height() == 8 && sh.pixels()[0] == 0xFF000000u,
          "Falcon line pitch extending past ST RAM produces a black frame");

    std::printf("[shifter-state-geometry] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
