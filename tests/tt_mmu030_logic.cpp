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
#include <memory>
#include <initializer_list>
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
    }
    return failures;
}
