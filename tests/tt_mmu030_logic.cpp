// 68030 du TT sous PMMU : deux cas relevés par les commits Hatari ceb05b1d et 19c24878
// (@ a03cd7c3), rejoués sur le cœur Moira de NeoST.
//  1. Lecture utilisateur de $0 (zone superviseur du TT) sous PMMU : le gestionnaire de bus
//     error efface DF, fournit 0 dans le tampon d'entrée de la trame $B, puis RTE.
//     L'instruction doit finir avec la donnée fournie, une seule faute (System V, inetd).
//  2. Sonde VME par une page traduite (cas NetBSD 6.1.4) : la trame porte l'adresse LOGIQUE
//     de la faute, et PTESTR sur cette adresse trouve une traduction valide.
// [B] Atari TT030 Hardware Reference Manual, juin 1990, § V p. 21 : $000008-$0007FF réservé
//     au superviseur, VME en $FE000000. [B] MC68030 User's Manual, § 8.2 (trame $B, SSW, DF)
//     et § 9.6 (PTEST, MMUSR). Le cœur est testé seul par les bancs de Moira ; ici, avec la
//     carte TT (protection et absence de carte VME).
#include "core/Machine.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <initializer_list>
#include <utility>
#include <vector>

namespace {
std::vector<uint8_t> image(std::initializer_list<uint16_t> main_, std::initializer_list<uint16_t> handler) {
    std::vector<uint8_t> d(512 * 1024, 0xFF);
    auto put = [&](std::size_t o, std::initializer_list<uint16_t> ws) {
        for (uint16_t w : ws) { d[o++] = uint8_t(w >> 8); d[o++] = uint8_t(w); }
    };
    put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
    put(0x30, main_);
    put(0x200, handler);
    // CRP : limite, DT = 2 (descripteurs de 4 octets) en $700 ; TC : E, pages de 32 Kio,
    // TIA = 4 (16 entrées de 256 Mio en terminaison anticipée).
    put(0x300, {0x8000, 0x0002, 0x0000, 0x0700, 0x80F0, 0x4445});
    return d;
}
}  // namespace

// Cas 4 à 9 : trame $B d'un défaut de prefetch à la cible d'un changement de flot (JSR, BSR,
// RTD, gestionnaire d'exception, mot de l'étage C) et adresse de l'étage B d'un défaut de
// donnée. Table à un niveau (IS = 8, TIA = 9, pages de 32 Kio : 512 descripteurs de page en
// $4000, identité) ; la page logique $100000-$107FFF est invalidée, le gestionnaire la valide
// et relève la trame.
// [B] MC68030 UM 3e éd. § 8.2, p. 8-27 : « For the long format, the long word at SP + $24
//     contains the address of the stage B word; the address of the stage C word is the
//     address of the stage B word minus two. » Figure 8-9 : FC, FB, RC, RB.
// [C] NetBSD sys/arch/atari/atari/locore.s (netbsd-11), Lbe4 : adresse de la faute = adresse
//     de l'étage B, moins 2 si FC ; Linux arch/m68k/kernel/traps.c:626-630 (bus_error030,
//     master lu le 2026-12-05) : idem.
// [C] Contrat du gestionnaire (PC = cible, SR chargé, trame de l'appel restée sur la pile) :
//     cf. extern/moira/NEOST_VENDOR.md, « défaut de prefetch, adresse de l'étage B ».
namespace {
struct Prog {
    std::vector<uint16_t> w;
    uint32_t pc() const { return 0xE00030u + uint32_t(2 * w.size()); }
    void put(std::initializer_list<uint16_t> ws) { w.insert(w.end(), ws); }
    void putLong(uint32_t v) { w.push_back(uint16_t(v >> 16)); w.push_back(uint16_t(v)); }
    // MOVE.L #v,addr.L
    void store(uint32_t addr, uint32_t v) { put({0x23FC}); putLong(v); putLong(addr); }
};

Prog targetPrelude(std::initializer_list<std::pair<uint32_t, uint32_t>> extra = {}) {
    Prog p;
    p.put({0x2E7C, 0x001F, 0xF000});                    // MOVEA.L #$1FF000,A7
    p.store(0x8, 0xE00200);                             // bus error -> $E00200
    p.put({0x41F9, 0x0000, 0x4000,                      // LEA $4000,A0
           0x7001,                                      // MOVEQ #1,D0
           0x323C, 0x01FF,                              // MOVE.W #511,D1
           0x20C0,                                      // MOVE.L D0,(A0)+
           0x0680, 0x0000, 0x8000,                      // ADD.L #$8000,D0
           0x51C9, 0xFFF6});                            // DBF D1,*-8
    // Code en $100000 : MOVE.L #$C0DE0001,$910 ; RTS. En $100010 : MOVE.L #$C0DE0002,$918 ;
    // RTE. En $0FFFFE : NOP (dernier mot de la page valide).
    p.store(0x100000, 0x23FCC0DE); p.store(0x100004, 0x00010000); p.store(0x100008, 0x09104E75);
    p.store(0x100010, 0x23FCC0DE); p.store(0x100014, 0x00020000); p.store(0x100018, 0x09184E73);
    p.store(0x0FFFFC, 0x00004E71);
    for (const auto& [a, v] : extra) p.store(a, v);     // posés avant la PMMU (bit U intact)
    p.put({0x42B9, 0x0000, 0x4080});                    // CLR.L $4080 : page $100000 invalide
    p.put({0xF039, 0x4C00, 0x00E0, 0x0300,              // PMOVE $E00300,CRP
           0xF039, 0x4000, 0x00E0, 0x0308,              // PMOVE $E00308,TC
           0x7A00});                                    // MOVEQ #0,D5
    return p;
}

std::vector<uint8_t> targetImage(const Prog& main_) {
    std::vector<uint8_t> d(512 * 1024, 0xFF);
    auto put = [&](std::size_t o, const std::vector<uint16_t>& ws) {
        for (uint16_t w : ws) { d[o++] = uint8_t(w >> 8); d[o++] = uint8_t(w); }
    };
    put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
    put(0x30, main_.w);
    put(0x200, {
        0x5285,                                         // ADDQ.L #1,D5
        0x23C5, 0x0000, 0x0930,                         // MOVE.L D5,$930
        0x33D7, 0x0000, 0x0920,                         // MOVE.W (A7),$920 : SR
        0x23EF, 0x0002, 0x0000, 0x0924,                 // MOVE.L 2(A7),$924 : PC
        0x33EF, 0x000A, 0x0000, 0x0928,                 // MOVE.W 10(A7),$928 : SSW
        0x33EF, 0x000C, 0x0000, 0x093C,                 // MOVE.W 12(A7),$93C : étage C
        0x33EF, 0x000E, 0x0000, 0x093E,                 // MOVE.W 14(A7),$93E : étage B
        0x23EF, 0x0010, 0x0000, 0x0938,                 // MOVE.L $10(A7),$938 : adresse de donnée
        0x23EF, 0x0024, 0x0000, 0x092C,                 // MOVE.L $24(A7),$92C : adresse de l'étage B
        0x23EF, 0x005C, 0x0000, 0x0934,                 // MOVE.L $5C(A7),$934 : sous la trame $B
        0x23EF, 0x005E, 0x0000, 0x0940,                 // MOVE.L $5E(A7),$940
        0x23F9, 0x0000, 0x4088, 0x0000, 0x0944,         // MOVE.L $4088,$944 : descripteur $110000
        0x23FC, 0x0010, 0x0001, 0x0000, 0x4080,         // MOVE.L #$100001,$4080 : page valide
        0xF000, 0x2400,                                 // PFLUSHA
        0x4E73,                                         // RTE
    });
    // CRP : DT = 2, table en $4000. TC : E, PS = 32 Kio, IS = 8, TIA = 9.
    put(0x300, {0x8000, 0x0002, 0x0000, 0x4000, 0x80F8, 0x9000});
    return d;
}

int testTtMmu030Targets() {
    int failures = 0;
    auto check = [&](bool ok, const char* cas, const char* what, uint32_t got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-mmu030] FAIL %s: %s (got $%08X)\n", cas, what, got); }
    };
    auto run = [](const Prog& p) {
        auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        m->bus.rom = targetImage(p); m->bus.romBase = 0xE00000;
        m->freezeHostClocks();
        m->reset();
        m->cpu.run(200000);
        return m;
    };
    constexpr uint16_t kFbRb = 0x5000, kFcRc = 0xA000;
    // Défaut à la cible d'un appel : un seul défaut, SR superviseur, PC = cible, étage B =
    // cible, adresse de retour juste sous la trame, sous-programme puis retour exécutés.
    auto callCase = [&](const char* cas, Prog p, uint32_t ret) {
        p.store(0x914, 0xC0DE00AA);
        p.put({0x60FE});
        const auto m = run(p);
        check(m->bus.read32(0x930) == 1, cas, "one bus error", m->bus.read32(0x930));
        check((m->bus.read32(0x920) >> 16 & 0xFF00) == 0x2700, cas, "frame SR = supervisor SR", m->bus.read32(0x920) >> 16);
        check(m->bus.read32(0x924) == 0x100000u, cas, "frame PC = call target", m->bus.read32(0x924));
        check((m->bus.read32(0x928) >> 16 & 0xF100) == kFbRb, cas, "SSW: FB + RB", m->bus.read32(0x928) >> 16);
        check(m->bus.read32(0x92C) == 0x100000u, cas, "stage B address = target", m->bus.read32(0x92C));
        check(m->bus.read32(0x934) == ret, cas, "return address below the frame", m->bus.read32(0x934));
        check(m->bus.read32(0x910) == 0xC0DE0001u, cas, "subroutine runs once mapped", m->bus.read32(0x910));
        check(m->bus.read32(0x914) == 0xC0DE00AAu, cas, "subroutine returns", m->bus.read32(0x914));
    };
    {   // 4. JSR $100000
        Prog p = targetPrelude();
        p.put({0x4EB9}); p.putLong(0x100000);
        callCase("JSR", p, p.pc());
    }
    {   // 5. BSR.L $100000
        Prog p = targetPrelude();
        const uint32_t at = p.pc();
        p.put({0x61FF}); p.putLong(0x100000u - (at + 2));
        callCase("BSR.L", p, p.pc());
    }
    {   // 6. RTD #0 vers $100000, adresse de retour posée avant
        Prog p = targetPrelude();
        p.put({0x2F3C}); const std::size_t fix = p.w.size(); p.putLong(0);   // MOVE.L #ret,-(A7)
        p.put({0x2F3C}); p.putLong(0x100000);                              // MOVE.L #$100000,-(A7)
        p.put({0x4E74, 0x0000});                                           // RTD #0
        const uint32_t ret = p.pc();
        p.w[fix] = uint16_t(ret >> 16); p.w[fix + 1] = uint16_t(ret);
        callCase("RTD", p, ret);
    }
    {   // 7. TRAP #0, gestionnaire en $100010 : trame de TRAP sous la trame $B
        Prog p = targetPrelude();
        p.store(0x80, 0x100010);
        p.put({0x4E40});                                                   // TRAP #0
        const uint32_t ret = p.pc();
        p.store(0x914, 0xC0DE00AA);
        p.put({0x60FE});
        const auto m = run(p);
        const char* cas = "TRAP";
        check(m->bus.read32(0x930) == 1, cas, "one bus error", m->bus.read32(0x930));
        check((m->bus.read32(0x920) >> 16 & 0xFF00) == 0x2700, cas, "frame SR = supervisor SR", m->bus.read32(0x920) >> 16);
        check(m->bus.read32(0x924) == 0x100010u, cas, "frame PC = handler", m->bus.read32(0x924));
        check((m->bus.read32(0x928) >> 16 & 0xF100) == kFbRb, cas, "SSW: FB + RB", m->bus.read32(0x928) >> 16);
        check(m->bus.read32(0x92C) == 0x100010u, cas, "stage B address = handler", m->bus.read32(0x92C));
        check((m->bus.read32(0x934) >> 16 & 0xFF00) == 0x2700, cas, "TRAP frame SR below the frame", m->bus.read32(0x934) >> 16);
        check(m->bus.read32(0x940) == ret, cas, "TRAP frame PC below the frame", m->bus.read32(0x940));
        check(m->bus.read32(0x918) == 0xC0DE0002u, cas, "handler runs once mapped", m->bus.read32(0x918));
        check(m->bus.read32(0x914) == 0xC0DE00AAu, cas, "handler returns behind TRAP", m->bus.read32(0x914));
    }
    {   // 8. JSR $0FFFFE : la cible est valide, le mot suivant (étage C) ne l'est pas
        Prog p = targetPrelude();
        p.put({0x4EB9}); p.putLong(0x0FFFFE);
        const uint32_t ret = p.pc();
        p.store(0x914, 0xC0DE00AA);
        p.put({0x60FE});
        const auto m = run(p);
        const char* cas = "stage C";
        check(m->bus.read32(0x930) == 1, cas, "one bus error", m->bus.read32(0x930));
        check(m->bus.read32(0x924) == 0x0FFFFEu, cas, "frame PC = call target", m->bus.read32(0x924));
        check((m->bus.read32(0x928) >> 16 & 0xF100) == kFcRc, cas, "SSW: FC + RC", m->bus.read32(0x928) >> 16);
        check(m->bus.read32(0x92C) == 0x100002u, cas, "stage B address = fault + 2", m->bus.read32(0x92C));
        check(m->bus.read32(0x934) == ret, cas, "return address below the frame", m->bus.read32(0x934));
        check(m->bus.read32(0x910) == 0xC0DE0001u, cas, "NOP then subroutine run once mapped", m->bus.read32(0x910));
        check(m->bus.read32(0x914) == 0xC0DE00AAu, cas, "subroutine returns", m->bus.read32(0x914));
    }
    {   // 9. Défaut de donnée : MOVE.L $100000,D2 ; étage B = PC + 4 en SP + $24
        Prog p = targetPrelude();
        const uint32_t at = p.pc();
        p.put({0x2439}); p.putLong(0x100000);                              // MOVE.L $100000,D2
        p.put({0x23C2}); p.putLong(0x91C);                                 // MOVE.L D2,$91C
        p.put({0x60FE});
        const auto m = run(p);
        const char* cas = "data fault";
        check(m->bus.read32(0x930) == 1, cas, "one bus error", m->bus.read32(0x930));
        check(m->bus.read32(0x924) == at, cas, "frame PC = instruction", m->bus.read32(0x924));
        check((m->bus.read32(0x928) >> 16 & 0xF100) == 0x0100, cas, "SSW: DF only", m->bus.read32(0x928) >> 16);
        check(m->bus.read32(0x938) == 0x100000u, cas, "data fault address", m->bus.read32(0x938));
        check(m->bus.read32(0x92C) == at + 4, cas, "stage B address = PC + 4", m->bus.read32(0x92C));
        check((m->bus.read32(0x93C) >> 16) == 0x0010, cas, "stage C image = word at PC + 2", m->bus.read32(0x93C) >> 16);
        check(m->bus.read32(0x91C) == 0x23FCC0DEu, cas, "read rerun once mapped", m->bus.read32(0x91C));
    }
    {   // 10. Images des étages sans effet de bord : défaut de donnée dont l'étage B ($110000)
        // est sur une page valide, jamais parcourue. [B] MC68030 UM 3e éd. § 8.2 p. 8-27 : la
        // trame porte les IMAGES des étages ; § 9.5.3.2 : le parcours des tables pose le bit U
        // du descripteur. Le gestionnaire relit le descripteur de la page $110000 avant le
        // RTE : l'image lue par la trame ne doit ni parcourir les tables (bit U posé, entrée
        // d'ATC) ni compter de cycle de bus. Avant le 2026-12-05 (mmu.translate) : U posé.
        Prog p = targetPrelude({{0x10FFFC, 0x24114E75},                    // MOVE.L (A1),D2 ; RTS
                                {0x110000, 0xBEEF4E71}});                  // image de l'étage B
        p.put({0x227C, 0x0010, 0x0000});                                   // MOVEA.L #$100000,A1
        p.put({0x4EB9}); p.putLong(0x10FFFC);                              // JSR $10FFFC
        p.put({0x23C2}); p.putLong(0x91C);                                 // MOVE.L D2,$91C
        p.put({0x60FE});
        const auto m = run(p);
        const char* cas = "stage images";
        check(m->bus.read32(0x930) == 1, cas, "one bus error", m->bus.read32(0x930));
        check(m->bus.read32(0x924) == 0x10FFFCu, cas, "frame PC = instruction", m->bus.read32(0x924));
        check(m->bus.read32(0x92C) == 0x110000u, cas, "stage B address = PC + 4", m->bus.read32(0x92C));
        check((m->bus.read32(0x93C) & 0xFFFF) == 0xBEEF, cas, "stage B image = word at $110000", m->bus.read32(0x93C) & 0xFFFF);
        check((m->bus.read32(0x944) & 0x8) == 0, cas, "stage B page descriptor: U bit untouched", m->bus.read32(0x944));
        check(m->bus.read32(0x91C) == 0x23FCC0DEu, cas, "read rerun once mapped", m->bus.read32(0x91C));
    }
    return failures;
}
}  // namespace

int testTtMmu030() {
    int failures = 0;
    auto check = [&](bool ok, const char* what, uint32_t got) {
        if (!ok) { ++failures; std::fprintf(stderr, "[tt-mmu030] FAIL %s (got $%08X)\n", what, got); }
    };
    auto run = [](const std::vector<uint8_t>& rom) {
        auto m = std::make_unique<Machine>(2u << 20, CpuCore::Moira, MachineType::Tt);
        m->bus.rom = rom; m->bus.romBase = 0xE00000;
        m->freezeHostClocks();
        m->reset();
        m->cpu.run(40000);
        return m;
    };
    {
        const auto m = run(image({
            0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8 (bus error)
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // $0xxxxxxx identité
            0x23FC, 0xF000, 0x0001, 0x0000, 0x073C, // $Fxxxxxxx identité (E/S)
            0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE $E00300,CRP
            0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE $E00308,TC
            0x7A00,                                 // MOVEQ #0,D5
            0x41F9, 0x001F, 0x0000,                 // LEA $1F0000,A0
            0x4E60,                                 // MOVE A0,USP
            0x46FC, 0x0000,                         // MOVE #0,SR : mode utilisateur
            0x243C, 0x1111, 0x1111,                 // MOVE.L #$11111111,D2
            0x2439, 0x0000, 0x0000,                 // MOVE.L $0,D2 (superviseur seulement)
            0x23C2, 0x0000, 0x0900,                 // MOVE.L D2,$900
            0x23C5, 0x0000, 0x0904,                 // MOVE.L D5,$904
            0x60FE,
        }, {
            0x5285,                                 // ADDQ.L #1,D5
            0x026F, 0xFEFF, 0x000A,                 // ANDI.W #$FEFF,10(A7) : DF := 0
            0x42AF, 0x002C,                         // CLR.L $2C(A7) : tampon d'entrée = 0
            0x4E73,                                 // RTE
        }));
        check(m->bus.read32(0x904) == 1, "user read of $0: one bus error, no fault loop", m->bus.read32(0x904));
        check(m->bus.read32(0x900) == 0, "user read of $0 returns the value supplied by the handler",
              m->bus.read32(0x900));
    }
    {
        const auto m = run(image({
            0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // $0xxxxxxx identité
            0x23FC, 0xF000, 0x0001, 0x0000, 0x0704, // $1xxxxxxx -> $Fxxxxxxx
            0x23FC, 0xF000, 0x0001, 0x0000, 0x073C, // $Fxxxxxxx identité
            0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE $E00300,CRP
            0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE $E00308,TC
            0x7A00,                                 // MOVEQ #0,D5
            0x243C, 0x1111, 0x1111,                 // MOVE.L #$11111111,D2
            0x2439, 0x1E00, 0xFFF0,                 // MOVE.L $1E00FFF0,D2 -> VME $FE00FFF0
            0x23C2, 0x0000, 0x0900,                 // MOVE.L D2,$900
            0x23C5, 0x0000, 0x090C,                 // MOVE.L D5,$90C
            0x60FE,
        }, {
            0x5285,                                 // ADDQ.L #1,D5
            0x206F, 0x0010,                         // MOVEA.L $10(A7),A0 : adresse de la faute
            0x23C8, 0x0000, 0x0904,                 // MOVE.L A0,$904
            0xF010, 0x9E15,                         // PTESTR #5,(A0),#7
            0xF039, 0x6200, 0x0000, 0x0908,         // PMOVE MMUSR,$908
            0x026F, 0xFEFF, 0x000A,                 // ANDI.W #$FEFF,10(A7) : DF := 0
            0x2F7C, 0xCAFE, 0xBABE, 0x002C,         // MOVE.L #$CAFEBABE,$2C(A7)
            0x4E73,                                 // RTE
        }));
        check(m->bus.read32(0x90C) == 1, "VME probe: one bus error", m->bus.read32(0x90C));
        check(m->bus.read32(0x904) == 0x1E00FFF0u, "VME probe: logical fault address in the frame",
              m->bus.read32(0x904));
        const uint16_t mmusr = uint16_t(m->bus.read32(0x908) >> 16);
        check((mmusr & 0x8400) == 0, "PTESTR on the frame address: valid, no B or I", mmusr);
        check(m->bus.read32(0x900) == 0xCAFEBABEu, "VME probe completes with the supplied data",
              m->bus.read32(0x900));
    }
    {
        // 3. RTE vers une page utilisateur absente (cas NetBSD 11.1 : premier `init`). Le
        //    défaut de prefetch n'est traité qu'à l'usage du mot ([B] MC68030 UM § 8.2,
        //    p. 8-27) : RTE est achevé, la trame $B porte le SR utilisateur, la cible pour PC,
        //    FB + RB, et l'adresse de l'étage B en SP + $24. Le gestionnaire valide la page
        //    d'après cette adresse, comme `Lbe4` de NetBSD atari/locore.s, puis RTE.
        const auto m = run(image({
            0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // $0xxxxxxx identité
            0x42B9, 0x0000, 0x0704,                 // CLR.L $704 : $1xxxxxxx invalide
            0x23FC, 0xF000, 0x0001, 0x0000, 0x073C, // $Fxxxxxxx identité
            0x23FC, 0x23FC, 0xC0DE, 0x0000, 0x1000, // code utilisateur en $1000 :
            0x23FC, 0x0001, 0x0000, 0x0000, 0x1004, //   MOVE.L #$C0DE0001,$910
            0x23FC, 0x0910, 0x60FE, 0x0000, 0x1008, //   BRA *
            0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE $E00300,CRP
            0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE $E00308,TC
            0x7A00,                                 // MOVEQ #0,D5
            0x41F9, 0x001F, 0x0000,                 // LEA $1F0000,A0
            0x4E60,                                 // MOVE A0,USP
            0x3F3C, 0x0000,                         // MOVE.W #0,-(A7) : format 0
            0x2F3C, 0x1000, 0x1000,                 // MOVE.L #$10001000,-(A7)
            0x3F3C, 0x0000,                         // MOVE.W #0,-(A7) : SR utilisateur
            0x4E73,                                 // RTE
        }, {
            0x5285,                                 // ADDQ.L #1,D5
            0x23C5, 0x0000, 0x0930,                 // MOVE.L D5,$930
            0x33D7, 0x0000, 0x0920,                 // MOVE.W (A7),$920 : SR empilé
            0x23EF, 0x0002, 0x0000, 0x0924,         // MOVE.L 2(A7),$924 : PC empilé
            0x33EF, 0x000A, 0x0000, 0x0928,         // MOVE.W 10(A7),$928 : SSW
            0x23EF, 0x0024, 0x0000, 0x092C,         // MOVE.L $24(A7),$92C : adresse de l'étage B
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0704, // MOVE.L #1,$704 : $1xxxxxxx -> $0xxxxxxx
            0xF000, 0x2400,                         // PFLUSHA
            0x4E73,                                 // RTE
        }));
        check(m->bus.read32(0x930) == 1, "RTE to an absent user page: one bus error", m->bus.read32(0x930));
        check((m->bus.read32(0x920) >> 16) == 0, "frame SR is the user SR loaded by RTE",
              m->bus.read32(0x920) >> 16);
        check(m->bus.read32(0x924) == 0x10001000u, "frame PC is the RTE target", m->bus.read32(0x924));
        const uint16_t ssw = uint16_t(m->bus.read32(0x928) >> 16);
        check((ssw & 0x5100) == 0x5000, "SSW: FB and RB, no DF", ssw);
        check(m->bus.read32(0x92C) == 0x10001000u, "stage B address = faulted prefetch",
              m->bus.read32(0x92C));
        check(m->bus.read32(0x910) == 0xC0DE0001u, "user code runs once the page is mapped",
              m->bus.read32(0x910));
        // Désassembleur (débogueur, --trace) : le PC est logique, $1000100A -> $100A (BRA *).
        // Lu sans traduction, $1000100A n'est pas de la RAM.
        char dis[256];
        m->cpu.disassemble(dis, 0x1000100Au);
        check(std::strncmp(dis, "bra", 3) == 0, "disassembler reads the logical address through the PMMU",
              uint32_t(uint8_t(dis[0])) << 16 | uint8_t(dis[1]) << 8 | uint8_t(dis[2]));
        uint32_t phys = 0;
        check(m->cpu.translate(0x1000100Au, 2, false, phys) && phys == 0x100Au,
              "translate() agrees", phys);
    }
    failures += testTtMmu030Targets();
    return failures;
}
