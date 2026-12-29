// Cœur HD6301 (src/io/Hd6301.cpp) : programmes écrits ici, sans la ROM d'Atari.
// [B] HD6301/HD6303 Series Handbook (Hitachi, 1989), tables 3-2-1 à 3-2-4 p. 171-174 ; SCI p. 151-155.
#include "io/Hd6301.hpp"
#include "core/StateArchive.hpp"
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
    struct Byte { uint8_t v; int64_t at, end; };
    std::vector<Byte> sent;
    Hd6301 cpu{*this};

    uint8_t port1(uint16_t c) override { columns = c; return p1; }
    uint8_t port2() override { return p2; }
    uint8_t port4(bool g) override { gated = g; return g ? 0xFF : p4; }
    void txStart(uint8_t v, int64_t at, int64_t end) override { sent.push_back({v, at, end}); }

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
    b.exec({0x86, 5, 0x97, 0x10, 0x86, 0x08, 0x97, 0x11, 0x20, 0xFE});
    b.cpu.receive(0x11, true); b.cpu.receive(0x22, true);
    b.code(0xF008, {0x96, 0x11, 0x97, 0x80, 0x96, 0x12, 0x97, 0x81, 0x96, 0x11, 0x97, 0x82, 0x20, 0xFE});
    b.cpu.setRom(b.rom);
    b.cpu.run(b.cpu.cycle() + 100);
    check((b.ram(0x80) & 0xC0) == 0xC0 && b.ram(0x81) == 0x11 && (b.ram(0x82) & 0xC0) == 0, "overrun keeps the first byte");

    // [B] Hitachi p. 162-163 et p. 246. Ne rien supposer des bits 5 à 0.
    b.exec({0x96,0x14,0x97,0x80, 0x86,0x53,0x97,0x81,
            0x86,0x80,0x97,0x14, 0x86,0xAB,0x97,0x81, 0xD6,0x14,
            0x86,0xC0,0x97,0x14, 0xD7,0x82, 0x96,0x14,0x97,0x83});
    check((b.ram(0x80)&0x40) && b.ram(0x81)==0x53, "RAME blocks writes without erasing RAM");
    check((b.ram(0x82)&0xC0)==0x80 && (b.ram(0x83)&0xC0)==0xC0, "STBY is independent of RAME");
    b.exec({0x86,0x53,0x97,0x80, 0x86,0,0x97,0x14, 0xD6,0x80,
            0x86,0x40,0x97,0x14, 0xD7,0x81, 0x96,0x14,0x97,0x82});
    check(b.ram(0x81)!=0x53 && (b.ram(0x82)&0xC0)==0x40, "RAME blocks reads, STBY clears");
    b.exec({0x86,0x80,0x97,0x14});
    b.code(0xF000,{0x96,0x14,0x97,0x80,0x20,0xFE});
    b.cpu.setRom(b.rom); b.cpu.reset(); b.cpu.run(b.cpu.cycle()+12);
    check((b.ram(0x80)&0xC0)==0xC0, "RES enables RAM while powered");

    // [B] Fig. 2-5-2 : STD $09 charge $5AF3. Le LDD suivant lit trois fronts plus tard (p. 176).
    for (int op : {0xCC,0xCE}) {
        b.exec({op,0x5A,0xF3, op==0xCC ? 0xDD : 0xDF,0x09, 0xDC,0x09,0xDD,0x80});
        check(b.ram(0x80)==0x5A && b.ram(0x81)==0xF6, "double store commits FRC");
    }
    b.exec({0x86,0x34,0x97,0x09, 0xDC,0x09,0xDD,0x80,
            0x86,0x56,0x97,0x0A, 0xDC,0x09,0xDD,0x82});
    check(b.ram(0x80)==0xFF && b.ram(0x81)==0xFB, "FRC high alone presets FFF8");
    check(b.ram(0x82)==0x34 && b.ram(0x83)==0x59, "reading FRC preserves pending high byte");
    // [B] p. 237 : lecture double à la retenue entre les deux octets.
    b.exec({0xCC,0xF7,0xFC,0xDD,9,0xDC,9,0xDD,0x80});
    check(b.ram(0x80)==0xF7 && b.ram(0x81)==0xFF,"FRC read stays coherent across carry");
    // [B] p. 177-178 : les accès indexés et étendus ont une période de plus.
    b.exec({0xCE,0,9,0xCC,0x56,0x78,0xED,0,0xEC,0,0xDD,0x80,
            0xCC,0xAB,0xCD,0xFD,0,9,0xFC,0,9,0xDD,0x82});
    check(b.ram(0x80)==0x56 && b.ram(0x81)==0x7C,"indexed FRC write and read");
    check(b.ram(0x82)==0xAB && b.ram(0x83)==0xD1,"extended FRC write and read");
    // [B] p. 148 : STD $0B écrit aux cycles 5 et 6. Le comparateur reprend au septième.
    for (int match : {5,6,7}) {
        b.exec({0xCC,0,match,0xDD,0x0B,0x01,0x96,0x08,0x97,0x80});
        check(bool(b.ram(0x80)&0x40)==(match==7), "compare inhibited for both OCR writes");
    }
    // [B] p. 150 : le passage à zéro pose TOF. Lire le bas ne l’acquitte pas.
    b.exec({0xCC,0xFF,0xFF,0xDD,0x09,0x01,0x96,0x08,0x97,0x80,0x96,0x0A,
            0x96,0x08,0x97,0x81,0x96,0x09,0x96,0x08,0x97,0x82});
    check((b.ram(0x80)&0x60)==0x20 && (b.ram(0x81)&0x20) && !(b.ram(0x82)&0x20),
          "FRC reload inhibits compare, overflow clears on high read only");
    // [B] P21 est une sortie du timer et non un verrou général (p. 142-143, 147).
    b.exec({0x86,2,0x97,1, 0x86,1,0x97,8, 0xCC,0,18,0xDD,0x0B, 0x01,
            0x86,0,0x97,3, 0x96,3,0x97,0x80,0x86,0,0x97,8,0x96,3,0x97,0x81});
    check((b.ram(0x80)&2) && (b.ram(0x81)&2), "P21 latches OLVL until next compare");

    // [B] p. 127 : sur le V1 une erreur de trame ne transfère rien au RDR.
    for (bool full : {false,true}) {
        b.exec({0x86,5,0x97,0x10,0x86,8,0x97,0x11});
        b.cpu.receive(0x53,true);
        const auto resume = [&](std::initializer_list<int> bytes) {
            b.code(b.cpu.pc(),bytes); b.cpu.setRom(b.rom);
            const auto end = uint16_t(b.cpu.pc()+bytes.size());
            const auto limit = b.cpu.cycle()+100;
            while(b.cpu.pc()!=end && b.cpu.cycle()<limit) b.cpu.run(b.cpu.cycle()+1);
        };
        if (!full) resume({0x96,0x11,0x96,0x12});
        b.cpu.receive(0xA7,false);
        resume({0x96,0x11,0x97,0x80,0x96,0x12,0x97,0x81,0x96,0x11,0x97,0x82});
        check((b.ram(0x80)&0xC0)==(full?0xC0:0x40) && b.ram(0x81)==0x53 && !(b.ram(0x82)&0xC0),
              "framing error preserves RDR on HD6301V1");
    }
    // [B] Tables 2-6-1 et 2-6-2 : quatre débits et deux modes d’horloge interne.
    for (int cc : {4,8}) for (int ss=0;ss<4;++ss) {
        const int bit = 16 << (ss==3 ? 8 : ss*3);
        b.exec({0x86,cc|ss,0x97,0x10,0x86,2,0x97,0x11,0x96,0x11,0x86,0xAA,0x97,0x13,
                0x7B,0x20,0x11,0x27,0xFB,0x86,0x55,0x97,0x13});
        b.cpu.run(100000);
        check(b.sent.size()==2 && b.sent[0].at>=10*bit && b.sent[0].at%bit==0 &&
              b.sent[1].at==b.sent[0].end && b.sent[1].at-b.sent[0].at==10*bit,"RMCR sets TX period and preamble");
        b.exec({0x86,cc|ss,0x97,0x10,0x86,8,0x97,0x11,0x86,9,0x97,0x11});
        b.cpu.lineLow();
        const auto start=b.cpu.cycle();
        b.cpu.run(start+10*bit-4);
        check(b.cpu.asleepOnLine(),"WU holds before ten marks");
        b.cpu.run(start+10*bit);
        check(!b.cpu.asleepOnLine(),"WU releases after ten marks");
    }
    for (int cc : {0,12}) {
        b.exec({0x86,cc,0x97,0x10,0x86,2,0x97,0x11,0x96,0x11,0x97,0x13});
        b.cpu.run(10000);
        check(b.sent.empty(),"no internal clock, no transmission");
    }

    // Sauvegarder exactement entre les écritures, alors que la RAM est inaccessible.
    b.exec({0x86,0x80,0x97,0x14,0x86,0x36,0x97,0x09});
    std::vector<uint8_t> state;
    auto save=StateArchive::saver(state); b.cpu.serialize(save);
    b.code(b.cpu.pc(),{0x86,0x56,0x97,0x0A,0xDC,0x09,0xD7,0x80,0xCE,0x40,0,0xDF,0x14,
                       0xDD,0x81,0x20,0xFE});
    b.cpu.setRom(b.rom); b.cpu.powerOn(0);
    auto load=StateArchive::loader(state.data(),state.size()); b.cpu.serialize(load);
    b.cpu.run(b.cpu.cycle()+30);
    check(load.ok() && !b.ram(0x80) && b.ram(0x81)==0x36 && b.ram(0x82)==0x59,"restore RAME and pending FRC write");
    auto legacy=StateArchive::loader(state.data(),state.size()-4); b.cpu.serialize(legacy,true,false);
    b.cpu.run(b.cpu.cycle()+30);
    check(legacy.ok() && b.ram(0x80)!=0x59 && b.ram(0x80)==b.ram(0x82),"old keyboard state resumes with RAM enabled");
    for (int offset : {1,4}) {
        auto corrupt=state;
        corrupt[corrupt.size()-offset]=0xFF;
        auto invalid=StateArchive::loader(corrupt.data(),corrupt.size()); b.cpu.serialize(invalid);
        check(!invalid.ok(),"invalid timer or RAM control is rejected");
    }
    // [B] p. 152-153 : la lecture de TRCSR avant un débordement n'a vu que RDRF.
    b.exec({0x86,5,0x97,0x10,0x86,8,0x97,0x11});
    b.cpu.receive(0x12,true);
    b.code(b.cpu.pc(),{0x96,0x11,0x96,0x12,0x97,0x80,0x96,0x11,0x97,0x81,0x96,0x12,
                       0x96,0x11,0x97,0x82,0x20,0xFE});
    b.cpu.setRom(b.rom); b.cpu.run(b.cpu.cycle()+1);
    b.cpu.receive(0x34,true); b.cpu.run(b.cpu.cycle()+32);
    check(b.ram(0x80)==0x12 && (b.ram(0x81)&0xC0)==0x40 && !(b.ram(0x82)&0xC0),
          "overrun after status read requires its own acknowledgement");
    // [B] p. 152 : un zéro interrompt les dix bits de repos consécutifs.
    b.exec({0x86,5,0x97,0x10,0x86,8,0x97,0x11,0x86,9,0x97,0x11});
    b.cpu.run(b.cpu.cycle()+1000);
    b.cpu.lineLow(); b.cpu.run(b.cpu.cycle()+1000);
    check(b.cpu.asleepOnLine(),"a zero restarts the wake-up interval");
    b.cpu.run(b.cpu.cycle()+300);
    check(!b.cpu.asleepOnLine(),"wake-up after ten fresh marks");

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
