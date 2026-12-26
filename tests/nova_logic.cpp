#include "core/Bus.hpp"
#include "core/StateArchive.hpp"
#include <cstdio>

int testNova() {
    int checks = 0, failures = 0;
    auto equal = [&](const char* label, uint32_t actual, uint32_t expected) {
        ++checks;
        if (actual == expected) return;
        ++failures;
        std::fprintf(stderr, "[nova] FAIL %s: %08X != %08X\n", label, actual, expected);
    };

    for (const auto model : {MachineType::Tt, MachineType::MegaSte, MachineType::Ste}) {
        Bus bus(512u << 10, model);
        constexpr uint32_t mem = 0xFEC00000;
        constexpr uint32_t io = 0xFEDC0000;
        equal("carte absente par défaut (mémoire)", bus.busFault(mem), true);
        equal("carte absente par défaut (ports)", bus.busFaultN(io + 0x3C3, 1, false), true);
        bus.setNovaEnabled(true);
        if (model == MachineType::Ste) {
            equal("carte indisponible sur STE", bus.novaEnabled(), false);
            continue;
        }
        equal("ouverture VRAM", bus.busFaultN(mem + 0xFFFFC, 4, true), false);
        equal("hors ouverture VRAM", bus.busFaultN(mem + 0x100000, 1, false), true);
        equal("port VGA", bus.busFaultN(io + 0x3C3, 1, false), false);
        equal("hors ouverture I/O", bus.busFaultN(io + 0x10000, 1, false), true);
        equal("port absent acquitté", bus.busFaultN(io + 0x6EEC, 1, false), false);
        equal("port absent sans réponse ISA", bus.read8(io + 0x6EEC), 0xFF);
        equal("autre adaptateur absent", bus.busFault(0xFE9003C3), true);
        equal("adresse sur 24 bits", bus.busFault(0xDC03C3), model == MachineType::Tt);

        auto put = [&](unsigned port, uint8_t value) { bus.write8(io + port, value); };
        auto get = [&](unsigned port) { return bus.read8(io + port); };
        auto reg = [&](unsigned port, uint8_t index, uint8_t value) {
            put(port, index);
            put(port + 1, value);
        };
        auto crtc = [&](uint8_t index, uint8_t value) { reg(0x3D4, index, value); };
        auto attr = [&](uint8_t index, uint8_t value) {
            get(0x3DA);
            put(0x3C0, index);
            put(0x3C0, value);
        };
        std::vector<uint32_t> pixels;
        int w = 0, h = 0;
        equal("vidéo au reset", bus.renderNova(pixels, w, h), false);

        put(0x3CD, 0x21);
        bus.write8(mem, 0x34);
        equal("banques indépendantes", bus.read8(mem), 0);
        put(0x3CD, 0x11);
        equal("lecture banque écrite", bus.read8(mem), 0x34);
        put(0x3CD, 0x00);

        // KEY ([B] Tseng ET4000, 1990, p. 102-103, 105, 111, 136 et 158 ; page du PDF + 1).
        put(0x3C3, 1);
        put(0x3C2, 1);
        put(0x3D4, 0x36);
        equal("CRTC 36 au reset, lu sans KEY", get(0x3D5), 0x40);
        put(0x3D5, 0xD3);
        equal("CRTC 36 : écriture sans KEY refusée", get(0x3D5), 0x40);
        crtc(0x33, 3);
        equal("CRTC 33 : écriture sans KEY", get(0x3D5), 3);
        crtc(0x35, 4);
        equal("CRTC 35 : écriture sans KEY", get(0x3D5), 4);
        crtc(0x11, 0x80);
        crtc(0x35, 0);
        equal("CRTC 35 protégé par CRTC 11 bit 7", get(0x3D5), 4);
        crtc(0x11, 0);
        crtc(0x35, 0);
        crtc(0x33, 0);
        attr(0x16, 0x20);
        equal("ATC 16 : écriture sans KEY refusée", get(0x3C1), 0);
        equal("3C2 sans KEY", get(0x3C2), 0x10);
        put(0x3BF, 3);
        equal("3D8 bit 6 = bit 1 de 3BF", get(0x3D8), 0x40);
        put(0x3D8, 0xA0);
        equal("3D8 relu, KEY posée", get(0x3D8), 0xE0);
        equal("3C2 avec KEY : bits 5-6 à 1", get(0x3C2), 0x70);
        attr(0x16, 0x20);
        equal("ATC 16 : écriture avec KEY", get(0x3C1), 0x20);
        attr(0x16, 0);
        {
            const uint8_t status = get(0x3DA);
            equal("3DA : bit 7 complément du bit 3", (status >> 7) ^ ((status >> 3) & 1), 1);
        }
        crtc(0x36, 0xD3);
        bus.write16(io + 0x3D4, 0x120E);
        equal("mot I/O ordonné par ISA", get(0x3D5), 0x12);
        equal("lecture mot ISA", bus.read16(io + 0x3D4), 0x120E);
        bus.write32(io + 0x3C4, 0x010155FF);
        equal("long I/O, premier mot", get(0x3C5), 1);
        equal("long I/O, second mot", get(0x3C6), 0xFF);
        reg(0x3C4, 0, 3);
        crtc(1, 0);
        crtc(0x12, 1);
        crtc(0x13, 1);
        crtc(0x17, 0xC3);
        crtc(0x0D, 1);   // affichage décalé de quatre octets en 8 et 16 bits
        attr(0x10, 0x41);
        put(0x3C0, 0x20);

        put(0x3C8, 1);
        put(0x3C9, 63);
        put(0x3C9, 0);
        put(0x3C9, 0);
        put(0x3C7, 1);
        equal("DAC cycle lecture", get(0x3C7), 3);
        equal("DAC rouge", get(0x3C9), 63);
        equal("DAC vert", get(0x3C9), 0);

        bus.write32(mem + 4, 0x01000100);
        bus.write8(mem + 12, 1);
        equal("long VRAM dans l’ordre CPU", bus.read32(mem + 4), 0x01000100);
        equal("VRAM vue du débogueur", bus.peek8(mem + 4), 1);
        equal("rendu indexé actif", bus.renderNova(pixels, w, h), true);
        equal("largeur", w, 8);
        equal("hauteur", h, 2);
        if (pixels.size() == 16) {
            equal("premier pixel de la palette", pixels[0], 0xFFFF0000);
            equal("deuxième pixel de la palette", pixels[1], 0xFF000000);
            equal("pas de ligne", pixels[8], 0xFFFF0000);
        }
        // Retour vidéo de 3DA, bits 4-5, choisi par ATC 12 bits 4-5 (p. 103).
        {
            Nova feedback;
            feedback.setEnabled(true);
            const auto set = [&](unsigned p, uint8_t i, uint8_t v) { feedback.writePort(p, i); feedback.writePort(p + 1, v); };
            const auto setAttr = [&](uint8_t i, uint8_t v) {
                feedback.readPort(0x3DA, 0);
                feedback.writePort(0x3C0, i);
                feedback.writePort(0x3C0, v);
            };
            feedback.writePort(0x3C3, 1);
            feedback.writePort(0x3C2, 1);
            set(0x3C4, 0, 3);
            set(0x3C4, 1, 1);
            set(0x3D4, 0x13, 1);
            set(0x3D4, 0x17, 0xC3);
            setAttr(0x10, 0x41);
            feedback.writeMemory(0, 0x64);            // P6, P5 et P2
            const uint8_t expected[4] = {0xA0, 0xA0, 0x80, 0x90};
            for (unsigned mux = 0; mux < 4; ++mux) {
                setAttr(0x12, uint8_t(mux << 4));
                feedback.readPort(0x3DA, 0);
                feedback.writePort(0x3C0, 0x20);
                equal("retour vidéo", feedback.readPort(0x3DA, 0), expected[mux]);
            }
            equal("retour vidéo nul en retrace", feedback.readPort(0x3DA, 254 * 490), 0x09);
        }

        // Sauver le DAC au milieu de l'accès au registre caché.
        std::vector<uint8_t> saved;
        for (int i = 0; i < 4; ++i) get(0x3C6);
        auto saver = StateArchive::saver(saved);
        bus.serializeNova(saver);
        equal("sauvegarde", saver.ok(), true);
        bus.resetNova();
        equal("reset éteint l'image", bus.renderNova(pixels, w, h), false);
        auto loader = StateArchive::loader(saved.data(), saved.size());
        bus.serializeNova(loader);
        equal("état relu entièrement", loader.ok() && loader.consumed(), true);
        equal("VRAM restaurée", bus.read8(mem + 4), 1);
        put(0x3C6, 0xC0);
        for (int i = 0; i < 4; ++i)
            equal("masque après écriture de commande", get(0x3C6), 0xFF);
        equal("registre caché restauré", get(0x3C6), 0xC0);
        equal("masque après lecture de commande", get(0x3C6), 0xFF);
        bus.write32(mem + 4, 0x00F8E007);
        equal("rendu RGB565 actif", bus.renderNova(pixels, w, h), true);
        equal("largeur RGB565", w, 4);
        if (pixels.size() == 8) {
            equal("rouge RGB565", pixels[0], 0xFFFF0000);
            equal("vert RGB565", pixels[1], 0xFF00FF00);
        }
        auto writeDacCommand = [&](uint8_t command) {
            get(0x3C8);
            for (int i = 0; i < 4; ++i) get(0x3C6);
            put(0x3C6, command);
        };
        writeDacCommand(0xA0);
        bus.write32(mem + 4, 0x007CE003);
        equal("rendu RGB555 actif", bus.renderNova(pixels, w, h), true);
        if (pixels.size() == 8) {
            equal("rouge RGB555", pixels[0], 0xFFFF0000);
            equal("vert RGB555", pixels[1], 0xFF00FF00);
        }

        // Chemin monochrome linéaire employé par EmuTOS.
        writeDacCommand(0);
        get(0x3C8);
        attr(0x10, 1);
        attr(0x12, 1);
        attr(1, 1);
        put(0x3C0, 0x20);
        crtc(0x0D, 0);
        reg(0x3C4, 2, 1);
        reg(0x3CE, 6, 1);
        reg(0x3CE, 8, 0xFF);
        bus.write8(mem, 0x40);
        equal("rendu monochrome actif", bus.renderNova(pixels, w, h), true);
        if (pixels.size() == 16) {
            equal("bit fort du premier octet", pixels[0], 0xFF000000);
            equal("bit suivant du premier octet", pixels[1], 0xFFFF0000);
        }

        reg(0x3C4, 2, 0xF);
        attr(0x12, 0xF);
        put(0x3C0, 0x20);
        reg(0x3CE, 5, 2);
        bus.write8(mem + 1, 5);
        reg(0x3CE, 4, 2);
        equal("écriture couleur planaire", bus.read8(mem + 1), 0xFF);
        reg(0x3CE, 2, 5);
        reg(0x3CE, 7, 0xF);
        reg(0x3CE, 5, 9);
        equal("comparaison des plans", bus.read8(mem + 1), 0xFF);
        equal("peek neutre du plan 0", bus.peek8(mem), 0);
        bus.write8(mem + 2, 0);
        equal("écriture via latches après peek", bus.read8(mem + 2), 0xFF);

        bus.resetNova(false);
        equal("VRAM conservée au reset chaud", bus.read8(mem), 0x40);
        bus.resetNova();
        equal("VRAM effacée au reset froid", bus.read8(mem), 0);

        bus.setNovaEnabled(false);
        equal("retrait de la carte", bus.busFaultN(mem, 1, false), true);
    }

    std::fprintf(stderr, "[nova] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
