// Cœur HD6301 (src/io/Hd6301.cpp) : programmes écrits ici, sans la ROM d'Atari.
// [B] HD6301/HD6303 Series Handbook (Hitachi, 1989), tables 3-2-1 à 3-2-4 p. 171-174 ; SCI p. 151-155.
#include "io/Hd6301.hpp"
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {
int checks = 0, failures = 0;
void check(bool ok, const char* what) {
    ++checks;
    if (!ok) { ++failures; std::printf("[hd6301] FAIL %s\n", what); }
}

struct Bench final : Hd6301::Board {
    uint8_t rom[Hd6301::kRomSize] = {};
    uint8_t p1 = 0xFF, p2 = 0x06, p4 = 0xFF;
    uint16_t columns = 0;
    bool gated = false;
    struct Byte { uint8_t v; int64_t at; };
    std::vector<Byte> sent;
    Hd6301 cpu{*this};

    uint8_t port1(uint16_t c) override { columns = c; return p1; }
    uint8_t port2() override { return p2; }
    uint8_t port4(bool g) override { gated = g; return g ? 0xFF : p4; }
    void txStart(uint8_t v, int64_t at) override { sent.push_back({v, at}); }

    void vector(uint16_t at, uint16_t to) { rom[at & 0xFFF] = uint8_t(to >> 8); rom[(at + 1) & 0xFFF] = uint8_t(to); }
    void code(uint16_t at, std::initializer_list<int> bytes) { for (int b : bytes) rom[at++ & 0xFFF] = uint8_t(b); }
    // Exécute `bytes` depuis $F000, suivi d'une boucle sur place, et rend les cycles jusqu'à la boucle.
    int64_t exec(std::initializer_list<int> bytes) {
        for (uint8_t& b : rom) b = 0x01;
        for (uint16_t v = 0xFFEE; v != 0; v = uint16_t(v + 2)) vector(v, 0xF800);
        vector(0xFFFE, 0xF000);
        code(0xF000, bytes);
        const uint16_t end = uint16_t(0xF000 + bytes.size());
        code(end, {0x20, 0xFE});
        code(0xF800, {0x20, 0xFE});
        cpu.setRom(rom);
        sent.clear();
        cpu.powerOn(0);
        while (cpu.pc() != end && cpu.pc() != 0xF800 && cpu.cycle() < 100000) cpu.run(cpu.cycle() + 1);
        return cpu.cycle();
    }
    uint8_t ram(int a) const { return cpu.ram(uint8_t(a)); }
};
}  // namespace

int testHd6301() {
    Bench b;
    // LDS #$FF ; LDAA #$99 ; ADDA #$01 ; DAA ; STAA $80 ; TPA ; STAA $81
    int64_t c = b.exec({0x8E, 0, 0xFF, 0x86, 0x99, 0x8B, 0x01, 0x19, 0x97, 0x80, 0x07, 0x97, 0x81});
    check(b.ram(0x80) == 0x00 && (b.ram(0x81) & 0x05) == 0x05, "DAA: 99 + 01 = 00, carry and zero");
    check(c == 3 + 2 + 2 + 2 + 3 + 1 + 3, "cycles of LDS, LDAA, ADDA, DAA, STAA, TPA");
    c = b.exec({0x86, 0xFF, 0xC6, 0x02, 0x3D, 0xDD, 0x80});                       // MUL
    check(b.ram(0x80) == 0x01 && b.ram(0x81) == 0xFE && c == 2 + 2 + 7 + 4, "MUL takes 7 cycles");
    b.exec({0xCC, 0x12, 0x34, 0xCE, 0xAB, 0xCD, 0x18, 0xDD, 0x80, 0xDF, 0x82});     // XGDX
    check(b.ram(0x80) == 0xAB && b.ram(0x81) == 0xCD && b.ram(0x82) == 0x12 && b.ram(0x83) == 0x34, "XGDX");
    b.exec({0x86, 0x5A, 0x97, 0x80, 0x72, 0x05, 0x80, 0x71, 0x0F, 0x80, 0x75, 0xFF, 0x80});   // OIM, AIM, EIM
    check(b.ram(0x80) == 0xF0, "OIM, AIM, EIM on memory");
    b.exec({0x8E, 0, 0xFF, 0xCE, 0x12, 0x34, 0x3C, 0x32, 0x33, 0xDD, 0x80});        // PSHX, PULA, PULB
    check(b.ram(0x80) == 0x12 && b.ram(0x81) == 0x34, "PSHX stacks the low byte first");
    b.exec({0x86, 0x80, 0x81, 0x7F, 0x2D, 0x02, 0x20, 0x04, 0x86, 0x77, 0x97, 0x80});   // -128 < 127
    check(b.ram(0x80) == 0x77, "signed branch after overflow");
    b.exec({0x8E, 0, 0xFF, 0x3F});                                                 // SWI
    check(b.cpu.pc() == 0xF800 && b.ram(0xFE) == 0xF0 && b.ram(0xFF) == 0x04, "SWI stacks the next address");
    b.exec({0x8E, 0, 0xFF, 0x00});
    check(b.cpu.traps() == 1 && b.cpu.pc() == 0xF800 && b.ram(0xFF) == 0x03, "an undefined code traps on itself");
    b.exec({0x8E, 0, 0xFF, 0x7E, 0x02, 0x00});
    check(b.cpu.traps() == 1, "code outside RAM and ROM is an address error");

    // Ports : P31 à 0 seul choisit la colonne 1 ; P20 coupe les directions ; DDR illisibles.
    b.p1 = 0xEF;
    b.exec({0xCC, 0xFF, 0xFF, 0xDD, 0x04, 0xCC, 0xFD, 0xFF, 0xDD, 0x06, 0x96, 0x02, 0x97, 0x80});
    check(b.columns == 0x0002 && b.ram(0x80) == 0xEF, "keyboard column 1 reads through P31");
    b.p4 = 0x3C;
    b.exec({0xCC, 0x01, 0x01, 0x97, 0x03, 0xD7, 0x01, 0x96, 0x07, 0x97, 0x80, 0x7A, 0x00, 0x03, 0x96, 0x07, 0x97, 0x81, 0x96, 0x05, 0x97, 0x82});
    check(b.ram(0x80) == 0xFF && b.ram(0x81) == 0x3C && b.ram(0x82) == 0xFF, "P20 gates the directions, DDR reads as $FF");

    // SCI : deux octets d'affilée, dix bits de 128 cycles chacun, le premier après le préambule.
    b.exec({0x86, 0x05, 0x97, 0x10, 0x86, 0x0A, 0x97, 0x11, 0x7B, 0x20, 0x11, 0x27, 0xFB, 0x86, 0xA5, 0x97, 0x13,
            0x7B, 0x20, 0x11, 0x27, 0xFB, 0x86, 0x5A, 0x97, 0x13});
    b.cpu.run(20000);
    check(b.sent.size() == 2 && b.sent[0].v == 0xA5 && b.sent[1].v == 0x5A && b.sent[1].at - b.sent[0].at == 1280
          && b.sent[0].at >= 1280 && b.sent[0].at % 128 == 0, "two bytes leave back to back, ten bits apart");
    // Réception : débordement gardant le premier octet, puis lecture TRCSR, RDR qui efface les deux drapeaux.
    b.exec({0x86, 0x08, 0x97, 0x11, 0x20, 0xFE});
    b.cpu.receive(0x11, true); b.cpu.receive(0x22, true);
    b.code(0xF004, {0x96, 0x11, 0x97, 0x80, 0x96, 0x12, 0x97, 0x81, 0x96, 0x11, 0x97, 0x82, 0x20, 0xFE});
    b.cpu.setRom(b.rom);
    b.cpu.run(b.cpu.cycle() + 100);
    check((b.ram(0x80) & 0xC0) == 0xC0 && b.ram(0x81) == 0x11 && (b.ram(0x82) & 0xC0) == 0, "overrun keeps the first byte");

    // Minuterie : OCF sert son vecteur, et l'écriture d'OCR après lecture de TCSR l'efface.
    b.exec({0x8E, 0, 0xFF, 0xCC, 0x00, 0x80, 0xDD, 0x0B, 0x86, 0x08, 0x97, 0x08, 0x0E, 0x3E});   // WAI
    b.cpu.run(0x80 + 20);
    check(b.cpu.pc() == 0xF800, "output compare wakes WAI through its vector");

    // [B] Handbook p. 241 et fig. 3-12 p. 417 : une interruption en attente ne passe entre CLI (ou TAP) et SEI que si
    // deux cycles les séparent. OCF est déjà levé ici (OCR = $0010, dépassé pendant les NOP).
    const auto passes = [&b](std::initializer_list<int> tail) {
        std::vector<int> p = {0x8E, 0, 0xFF, 0xCC, 0x00, 0x10, 0xDD, 0x0B, 0x86, 0x08, 0x97, 0x08};
        for (int i = 0; i < 20; ++i) p.push_back(0x01);
        p.insert(p.end(), tail);
        for (uint8_t& r : b.rom) r = 0x01;
        for (uint16_t v = 0xFFEE; v != 0; v = uint16_t(v + 2)) b.vector(v, 0xF800);
        b.vector(0xFFFE, 0xF000);
        uint16_t at = 0xF000;
        for (int v : p) b.rom[at++ & 0xFFF] = uint8_t(v);
        b.code(at, {0x20, 0xFE});
        b.code(0xF800, {0x20, 0xFE});
        b.cpu.setRom(b.rom);
        b.cpu.powerOn(0);
        b.cpu.run(200);
        return b.cpu.pc() >= 0xF800;
    };
    check(!passes({0x0E, 0x0F}), "CLI SEI lets no interrupt in");
    check(!passes({0x0E, 0x01, 0x0F}), "CLI NOP SEI lets no interrupt in");
    check(passes({0x0E, 0x01, 0x01, 0x0F}), "CLI NOP NOP SEI lets the interrupt in");
    check(!passes({0x86, 0x00, 0x06, 0x01, 0x0F}), "TAP NOP SEI lets no interrupt in");
    check(passes({0x86, 0x00, 0x06, 0x01, 0x01, 0x0F}), "TAP NOP NOP SEI lets the interrupt in");

    std::printf("[hd6301] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
