// =============================================================================
//  dsp56001_logic.cpp — DSP56001 nu (lot B1) : programmes courts en mots binaires,
//  états attendus tirés du manuel quand il donne un exemple chiffré.
//
//  UM = DSP56000/DSP56001 User's Manual (Motorola 1990), annexe A : les exemples
//  « Before Execution / After Execution » sont repris tels quels (grade B). Les
//  encodages suivent les tables d'opcodes de l'annexe A. Là où le manuel ne donne pas
//  de valeur, l'attendu est calculé à la main depuis la description et le dit.
// =============================================================================
#include "io/Dsp56001Core.hpp"
#include "core/Machine.hpp"
#include "core/StateArchive.hpp"
#include "io/FalconNvram.hpp"
#include "util/Crc32.hpp"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

using namespace dsp56k;

namespace {

int g_failures = 0;

void check(const char* label, uint64_t got, uint64_t expected) {
    if (got == expected) return;
    ++g_failures;
    std::printf("  FAIL DSP56001 %s : $%llx attendu $%llx\n", label,
                (unsigned long long)got, (unsigned long long)expected);
}

// ---- encodeurs (UM annexe A) ------------------------------------------------
namespace enc {
constexpr uint32_t alu(uint32_t op) { return 0x200000 | (op & 0xff); }          // sans transfert
constexpr uint32_t rr(int s, int d, uint32_t op) {                              // S,D registre
    return 0x200000 | uint32_t(s & 31) << 13 | uint32_t(d & 31) << 8 | (op & 0xff);
}
constexpr uint32_t imm8(int d, uint32_t v, uint32_t op = 0) {                   // #xx,D
    return 0x200000 | uint32_t(d & 31) << 16 | (v & 0xff) << 8 | (op & 0xff);
}
// X:/Y: ea ou aa <-> registre
constexpr uint32_t xy(int sp, bool toReg, int d, bool useEa, int e, uint32_t op = 0) {
    return 0x400000 | uint32_t((d >> 3) & 3) << 20 | uint32_t(sp & 1) << 19 | uint32_t(d & 7) << 16
         | (toReg ? 0x8000u : 0u) | (useEa ? 0x4000u : 0u) | uint32_t(e & 0x3f) << 8 | (op & 0xff);
}
constexpr uint32_t movei(int d) { return xy(0, true, d, true, 0x34); }           // + mot immédiat
constexpr uint32_t lmove(int l, bool toReg, bool useEa, int e) {
    return 0x400000 | uint32_t((l >> 2) & 1) << 19 | uint32_t(l & 3) << 16 | (toReg ? 0x8000u : 0u)
         | (useEa ? 0x4000u : 0u) | uint32_t(e & 0x3f) << 8;
}
constexpr uint32_t rupd(int ea5) { return 0x204000 | uint32_t(ea5 & 31) << 8; }   // mise à jour Rn
constexpr uint32_t andi(int dst, uint32_t v) { return 0x0000b8 | (v & 0xff) << 8 | uint32_t(dst & 3); }
constexpr uint32_t ori(int dst, uint32_t v) { return 0x0000f8 | (v & 0xff) << 8 | uint32_t(dst & 3); }
constexpr uint32_t rep(int n) { return 0x0600a0 | uint32_t(n & 0xff) << 8 | uint32_t((n >> 8) & 15); }
constexpr uint32_t doi(int n) { return 0x060080 | uint32_t(n & 0xff) << 8 | uint32_t((n >> 8) & 15); }
constexpr uint32_t div(int src, int d) { return 0x018040 | uint32_t(src & 3) << 4 | uint32_t(d & 1) << 3; }
constexpr uint32_t norm(int rn, int d) { return 0x01d815 | uint32_t(rn & 7) << 8 | uint32_t(d & 1) << 3; }
constexpr uint32_t jmp(int a) { return 0x0c0000 | uint32_t(a & 0xfff); }
constexpr uint32_t jcc(int cc, int a) { return 0x0e0000 | uint32_t(cc & 15) << 12 | uint32_t(a & 0xfff); }
constexpr uint32_t jclrAa(int sp, int aa, int bit) { return 0x0a0080 | uint32_t(aa & 0x3f) << 8 | uint32_t(sp & 1) << 6 | uint32_t(bit & 31); }
constexpr uint32_t jclrPp(int pp, int bit) { return 0x0a8080 | uint32_t(pp & 0x3f) << 8 | uint32_t(bit & 31); }
constexpr uint32_t bclrPp(int pp, int bit) { return 0x0a8000 | uint32_t(pp & 0x3f) << 8 | uint32_t(bit & 31); }
constexpr uint32_t bsetPp(int pp, int bit) { return 0x0a8020 | uint32_t(pp & 0x3f) << 8 | uint32_t(bit & 31); }
constexpr uint32_t movepReg(bool toPp, int reg, int pp) {
    return 0x084000 | (toPp ? 0x8000u : 0u) | uint32_t(reg & 0x3f) << 8 | uint32_t(pp & 0x3f);
}
constexpr uint32_t movepImm(int pp) { return 0x084080 | 0x8000 | 0x34 << 8 | uint32_t(pp & 0x3f); }
constexpr uint32_t movecImm(uint32_t v, int c) { return 0x050080 | (v & 0xff) << 8 | uint32_t(c & 0x3f); }
constexpr uint32_t lua(int ea5, bool toN, int dst) { return 0x044000 | uint32_t(ea5 & 31) << 8 | (toN ? 8u : 0u) | uint32_t(dst & 7); }
constexpr uint32_t tcc(int cc, int idx) { return 0x020000 | uint32_t(cc & 15) << 12 | uint32_t(idx & 15) << 3; }
constexpr uint32_t NOP = 0x000000, SWI = 0x000006, RTI = 0x000004, ILLEGAL = 0x000005,
                   RESET = 0x000084, WAIT = 0x000086, STOP = 0x000087, ENDDO = 0x00008c;
// Codes ALU (octet bas) : champs d'opcode de l'annexe A, mêmes index que Hatari opcodes_alu[].
constexpr uint32_t TFR_A_B = 0x09, RND_A = 0x11, RND_B = 0x19, ADDL_A_B = 0x1a, SUBL_A_B = 0x1e,
                   ADDR_B_A = 0x02, SUBR_B_A = 0x06, ADD_A_B = 0x18, ADD_X_A = 0x20, ADC_Y_B = 0x39,
                   SUB_X_A = 0x24, SBC_Y_B = 0x3d, ASR_B = 0x2a, ASL_A = 0x32, LSL_B = 0x3b,
                   ROL_A = 0x37, ABS_A = 0x26, ABS_B = 0x2e, NEG_B = 0x3e, ADD_X0_A = 0x40,
                   TFR_X0_B = 0x49, EOR_X0_B = 0x4b, AND_X0_A = 0x46, EOR_Y1_B = 0x7b,
                   CMP_Y0_B = 0x5d, MAC_X0X0_A = 0x82, MACR_Y0X0_B = 0xdb, MPY_M_Y1X1_A = 0xf4,
                   MPYR_M_Y0Y0_B = 0x9d, CLR_A = 0x13;
}  // namespace enc

// Registres (numérotation Hatari = codes DDDDD du UM).
constexpr int X0 = DSP_REG_X0, X1 = DSP_REG_X1, Y0 = DSP_REG_Y0, Y1 = DSP_REG_Y1, A = DSP_REG_A,
              B = DSP_REG_B, A0 = DSP_REG_A0, A1 = DSP_REG_A1, A2 = DSP_REG_A2, B0 = DSP_REG_B0,
              B1 = DSP_REG_B1, B2 = DSP_REG_B2, R0 = DSP_REG_R0, N0 = DSP_REG_N0, M0 = DSP_REG_M0,
              SR = DSP_REG_SR, OMR = DSP_REG_OMR, SP = DSP_REG_SP, LA = DSP_REG_LA, LC = DSP_REG_LC;

void load(Dsp56001& d, std::initializer_list<uint32_t> words, uint16_t at = 0) {
    for (uint32_t w : words) d.poke(Dsp56001::P, at++, w);
}

void setAcc(Dsp56001& d, int acc, uint32_t e, uint32_t m, uint32_t l) {
    d.setReg(acc == A ? A2 : B2, e);
    d.setReg(acc == A ? A1 : B1, m);
    d.setReg(acc == A ? A0 : B0, l);
}

uint64_t acc(const Dsp56001& d, int a) {
    return uint64_t(d.reg(a == A ? A2 : B2)) << 48 | uint64_t(d.reg(a == A ? A1 : B1)) << 24
         | d.reg(a == A ? A0 : B0);
}

// Exécute jusqu'à ce que le PC atteigne `pc` (borne de sécurité en pas).
bool runToPc(Dsp56001& d, uint16_t pc, int maxSteps = 100000) {
    for (int i = 0; i < maxSteps; ++i) {
        if (d.pc() == pc && d.runState() == Dsp56001::Run::Normal) return true;
        if (d.step() == 0) return false;
    }
    return false;
}

// Un DSP prêt à exécuter en P:$0000, mode 2, SR = $0300 (état de sortie du bootstrap).
struct Fresh {
    Dsp56001 d;
    Fresh() { d.skipBootstrap(); }
};

// ---- ALU : exemples de l'annexe A -----------------------------------------
void testAluExamples() {
    struct Case { const char* name; uint32_t op; int dst;
                  uint32_t a2, a1, a0, b2, b1, b0, x0, x1, y0, y1, sr;
                  uint64_t expect; int64_t expectSr; };
    // expectSr < 0 : SR non vérifié (le UM ne le donne pas pour cet exemple).
    const Case cases[] = {
        // UM p. A-15 ABS : $FF:FFFFFF:FFFFF2 → $00:000000:00000E
        {"ABS A (UM A-15)", enc::ABS_A, A, 0xff,0xffffff,0xfffff2, 0,0,0, 0,0,0,0, 0x300, 0x0000000000000e, -1},
        // UM p. A-18 ADD X0,A : X0=$FFFFFF, A=$00:000100:000000 → $00:0000FF:000000
        {"ADD X0,A (UM A-18)", enc::ADD_X0_A, A, 0,0x000100,0, 0,0,0, 0xffffff,0,0,0, 0x300, 0x000000ff000000, -1},
        // UM p. A-20 ADDL A,B : A=$00:000000:000123, B=$00:005000:000000 → B=$00:00A000:000123
        {"ADDL A,B (UM A-20)", enc::ADDL_A_B, B, 0,0,0x000123, 0,0x005000,0, 0,0,0,0, 0x300, 0x00a000000123, -1},
        // UM p. A-22 ADDR B,A : A=$80:000000:2468AC, B=$00:013570:000000 → A=$C0:013570:123456
        {"ADDR B,A (UM A-22)", enc::ADDR_B_A, A, 0x80,0,0x2468ac, 0,0x013570,0, 0,0,0,0, 0x300, 0xc0013570123456, -1},
        // UM p. A-24 AND X0,A : X0=$FF0000, A=$00:123456:789ABC → $00:120000:789ABC
        {"AND X0,A (UM A-24)", enc::AND_X0_A, A, 0,0x123456,0x789abc, 0,0,0, 0xff0000,0,0,0, 0x300, 0x00120000789abc, -1},
        // UM p. A-28 ASL A : $A5:012345:012345 → $4A:02468A:02468A, SR $0300 → $0373
        {"ASL A (UM A-28)", enc::ASL_A, A, 0xa5,0x012345,0x012345, 0,0,0, 0,0,0,0, 0x300, 0x4a02468a02468a, 0x373},
        // UM p. A-30 ASR B : $A8:A86420:A86421 → $D4:543210:543210, SR $0300 → $0329
        {"ASR B (UM A-30)", enc::ASR_B, B, 0,0,0, 0xa8,0xa86420,0xa86421, 0,0,0,0, 0x300, 0xd4543210543210, 0x329},
        // UM p. A-54 CMP Y0,B : B=$00:000020:000000, Y0=$000024 → SR $0319
        {"CMP Y0,B (UM A-54)", enc::CMP_Y0_B, B, 0,0,0, 0,0x000020,0, 0,0,0x000024,0, 0x300, 0x00000020000000, 0x319},
        // UM p. A-74 EOR Y1,B : Y1=$000003, B=$00:000005:000000 → $00:000006:000000
        {"EOR Y1,B (UM A-74)", enc::EOR_Y1_B, B, 0,0,0, 0,0x000005,0, 0,0,0,0x000003, 0x300, 0x00000006000000, -1},
        // UM p. A-106 LSL B : $00:F01234:135798 → $00:E02468:135798, SR $0300 → $0309
        {"LSL B (UM A-106)", enc::LSL_B, B, 0,0,0, 0,0xf01234,0x135798, 0,0,0,0, 0x300, 0x00e02468135798, 0x309},
        // UM p. A-112 MAC X0,X0,A : X0=$123456, A=$00:100000:000000 → $00:1296CD:9619C8
        {"MAC X0,X0,A (UM A-112)", enc::MAC_X0X0_A, A, 0,0x100000,0, 0,0,0, 0x123456,0,0,0, 0x300, 0x001296cd9619c8, -1},
        // UM p. A-114 MACR X0,Y0,B : X0=Y0=$123456, B=$00:100000:000000 → $00:1296CE:000000
        {"MACR X0,Y0,B (UM A-114)", enc::MACR_Y0X0_B, B, 0,0,0, 0,0x100000,0, 0x123456,0,0x123456,0, 0x300, 0x001296ce000000, -1},
        // UM p. A-170 MPY -X1,Y1,A : X1=$800000, Y1=$C00000 → A=$FF:C00000:000000
        {"MPY -X1,Y1,A (UM A-170)", enc::MPY_M_Y1X1_A, A, 0,0,0, 0,0,0, 0,0x800000,0,0xc00000, 0x300, 0xffc00000000000, -1},
        // UM p. A-172 MPYR -Y0,Y0,B : Y0=$654321 → B=$FF:AFE3ED:000000
        {"MPYR -Y0,Y0,B (UM A-172)", enc::MPYR_M_Y0Y0_B, B, 0,0,0, 0,0,0, 0,0,0x654321,0, 0x300, 0xffafe3ed000000, -1},
        // UM p. A-174 NEG B : $00:123456:789ABC → $FF:EDCBA9:876544
        {"NEG B (UM A-174)", enc::NEG_B, B, 0,0,0, 0,0x123456,0x789abc, 0,0,0,0, 0x300, 0xffedcba9876544, -1},
        // UM p. A-192 RND A, cas I, II, III (arrondi convergent)
        {"RND A cas I (UM A-192)", enc::RND_A, A, 0,0x123456,0x789abc, 0,0,0, 0,0,0,0, 0x300, 0x00123456000000, -1},
        {"RND A cas II (UM A-192)", enc::RND_A, A, 0,0x123456,0x800000, 0,0,0, 0,0,0,0, 0x300, 0x00123456000000, -1},
        {"RND A cas III (UM A-192)", enc::RND_A, A, 0,0x123455,0x800000, 0,0,0, 0,0,0,0, 0x300, 0x00123456000000, -1},
        // UM p. A-194 ROL A : A=0, C=1 → A=$00:000001:000000, SR $0301 → $0300
        {"ROL A (UM A-194)", enc::ROL_A, A, 0,0,0, 0,0,0, 0,0,0,0, 0x301, 0x00000001000000, 0x300},
        // UM p. A-209 SUBL A,B : A=$00:004000:000000, B=$00:005000:000000 → B=$00:006000:000000
        {"SUBL A,B (UM A-209)", enc::SUBL_A_B, B, 0,0x004000,0, 0,0x005000,0, 0,0,0,0, 0x300, 0x00006000000000, -1},
        // UM p. A-210 SUBR B,A : A=$80:000000:2468AC, B=$00:000000:123456 → A=$C0:000000:000000
        {"SUBR B,A (UM A-210)", enc::SUBR_B_A, A, 0x80,0,0x2468ac, 0,0,0x123456, 0,0,0,0, 0x300, 0xc0000000000000, -1},
        // UM p. A-216 TFR A,B : A=$01:234567:89ABCD → B identique
        {"TFR A,B (UM A-216)", enc::TFR_A_B, B, 0x01,0x234567,0x89abcd, 0xff,0xffffff,0xffffff, 0,0,0,0, 0x300, 0x0123456789abcd, -1},
        // Arrondi en réduction d'échelle (S1:S0 = 01) : position 24, demi exact → pair.
        // Attendu calculé depuis UM p. A-191 (tableau des positions d'arrondi).
        {"RND A, réduction, demi → pair", enc::RND_A, A, 0,0x123457,0, 0,0,0, 0,0,0,0, 0x700, 0x00123458000000, -1},
        // Agrandissement (S1:S0 = 10) : position 22. Demi exact → bit 23 pair (0) ;
        // au-dessus du demi → arrondi supérieur, bits 22-0 effacés.
        {"RND A, agrandissement, demi → pair", enc::RND_A, A, 0,0x123456,0x400000, 0,0,0, 0,0,0,0, 0xb00, 0x00123456000000, -1},
        {"RND A, agrandissement", enc::RND_A, A, 0,0x123456,0x400001, 0,0,0, 0,0,0,0, 0xb00, 0x00123456800000, -1},
    };
    for (const Case& c : cases) {
        Fresh f;
        Dsp56001& d = f.d;
        setAcc(d, A, c.a2, c.a1, c.a0);
        setAcc(d, B, c.b2, c.b1, c.b0);
        d.setReg(X0, c.x0); d.setReg(X1, c.x1); d.setReg(Y0, c.y0); d.setReg(Y1, c.y1);
        d.setReg(SR, c.sr);
        load(d, {enc::alu(c.op)});
        check(c.name, d.step(), 2);
        check(c.name, acc(d, c.dst), c.expect);
        if (c.expectSr >= 0) check(c.name, d.reg(SR), uint64_t(c.expectSr));
    }

    // UM p. A-16 (ADC) et A-202 (SBC) : retenue d'une addition 48 bits.
    {
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0xff, 0x800000, 0); d.setReg(X1, 0x800000); d.setReg(X0, 0);
        setAcc(d, B, 0, 0, 1); d.setReg(Y1, 0); d.setReg(Y0, 1);
        load(d, {enc::alu(enc::ADD_X_A), enc::alu(enc::ADC_Y_B)});
        d.step(); d.step();
        check("ADD X,A (UM A-16)", acc(d, A), 0xff000000000000);
        check("ADC Y,B (UM A-16)", acc(d, B), 0x00000000000003);
    }
    {
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0, 0, 0); d.setReg(X1, 0x800000); d.setReg(X0, 0);
        setAcc(d, B, 0, 0, 3); d.setReg(Y1, 0); d.setReg(Y0, 1);
        load(d, {enc::alu(enc::SUB_X_A), enc::alu(enc::SBC_Y_B)});
        d.step(); d.step();
        check("SUB X,A (UM A-202)", acc(d, A), 0x00800000000000);
        check("SBC Y,B (UM A-202)", acc(d, B), 0x00000000000001);
    }
}

// ---- DIV : programme 4 quadrants de l'UM p. A-58/A-59 ------------------------
void testDivProgram() {
    Fresh f; Dsp56001& d = f.d;
    setAcc(d, A, 0x00, 0x0e66d7, 0xf2832c);
    d.setReg(X0, 0x123456);
    load(d, {
        enc::rr(A, B, enc::ABS_A),                  // 0  ABS A        A,B
        enc::xy(0, false, B, false, 0, enc::EOR_X0_B), // 1  EOR X0,B     B,X:$0
        enc::andi(1, 0xfe),                         // 2  AND #$FE,CCR
        enc::rep(0x18),                             // 3  REP #$18
        enc::div(0, A),                             // 4  DIV X0,A
        enc::alu(enc::TFR_A_B),                     // 5  TFR A,B
        enc::jcc(3, 8),                             // 6  JPL SAVEQUO
        enc::alu(enc::NEG_B),                       // 7  NEG B
        enc::rr(B0, X1, enc::TFR_X0_B),             // 8  SAVEQUO TFR X0,B  B0,X1
        enc::alu(enc::ABS_B),                       // 9  ABS B
        enc::alu(enc::ADD_A_B),                     // 10 ADD A,B
        enc::jclrAa(0, 0, 23), 15,                  // 11 JCLR #23,X:$0,DONE
        enc::imm8(B0, 0),                           // 13 MOVE #$0,B0
        enc::alu(enc::NEG_B),                       // 14 NEG B
        enc::jmp(15),                               // 15 DONE
    });
    check("DIV : programme terminé", runToPc(d, 15), 1);
    check("DIV : A (UM A-59)", acc(d, A), 0xffedccaa654321);
    check("DIV : X1 = quotient (UM A-59)", d.reg(X1), 0x654321);
    check("DIV : B = reste (UM A-59)", acc(d, B), 0x00000100654321);
    check("DIV : X0 inchangé", d.reg(X0), 0x123456);
}

// ---- NORM, LUA ----------------------------------------------------------------
void testNormLua() {
    {   // UM p. A-178 : REP #$2F ; NORM R3,A — A=$00:000000:000001 → $00:400000:000000.
        // R3 : 46 décalages à gauche, donc R3 − 46 (calculé ; le UM tronque la valeur).
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0, 0, 1);
        d.setReg(DSP_REG_R3, 0x40);
        load(d, {enc::rep(0x2f), enc::norm(3, 0), enc::jmp(2)});
        runToPc(d, 2);
        check("NORM (UM A-178)", acc(d, A), 0x00400000000000);
        check("NORM : R3", d.reg(DSP_REG_R3), 0x40 - 46);
    }
    {   // UM p. A-110 LUA (R0)+N0,R1 : R0=3, N0=5 → R1=8, R0 inchangé.
        Fresh f; Dsp56001& d = f.d;
        d.setReg(R0, 3); d.setReg(N0, 5);
        load(d, {enc::lua(0x08 | 0, false, 1)});
        check("LUA : durée", d.step(), 4);
        check("LUA (UM A-110) R1", d.reg(DSP_REG_R1), 8);
        check("LUA (UM A-110) R0", d.reg(R0), 3);
    }
}

// ---- Limiteur et mise à l'échelle -------------------------------------------
void testLimiter() {
    struct Case { const char* name; uint32_t sr, a2, a1, a0, expect; bool limited; };
    const Case cases[] = {
        // UM § 4.1.5.1 p. 4-7 et tableau 4-1.
        {"MOVE A,X0 sans limite", 0x300, 0x00, 0x123456, 0, 0x123456, false},
        {"MOVE A,X0 positif limité", 0x300, 0x01, 0x000000, 0, 0x7fffff, true},
        {"MOVE A,X0 négatif limité", 0x300, 0xfe, 0x000000, 0, 0x800000, true},
        {"MOVE A,X0 réduction", 0x700, 0x00, 0xfffffe, 0, 0x7fffff, false},
        {"MOVE A,X0 réduction limitée", 0x700, 0x01, 0x000000, 0, 0x7fffff, true},
        // Agrandissement : partie entière = bits 55-46 (UM § 6.4.2.6 p. 6-10). Bit 47 à 1,
        // A2 = 0 : extension utilisée, donc limitation. Hatari rend $000000 sans limiter.
        {"MOVE A,X0 agrandissement bit 47", 0xb00, 0x00, 0x800000, 0, 0x7fffff, true},
        {"MOVE A,X0 agrandissement", 0xb00, 0x00, 0x123456, 0x800000, 0x2468ad, false},
    };
    for (const Case& c : cases) {
        Fresh f; Dsp56001& d = f.d;
        d.setReg(SR, c.sr);
        setAcc(d, A, c.a2, c.a1, c.a0);
        load(d, {enc::rr(A, X0, 0)});
        d.step();
        check(c.name, d.reg(X0), c.expect);
        check(c.name, (d.reg(SR) >> DSP_SR_L) & 1, c.limited);
    }
    {   // L:A sur 48 bits en réduction : mot bas décalé aussi (UM § 4.1.5.1).
        Fresh f; Dsp56001& d = f.d;
        d.setReg(SR, 0x700);
        setAcc(d, A, 0x00, 0x123456, 0x789abc);
        load(d, {enc::lmove(4, false, false, 0x10)});           // MOVE A,L:$10
        d.step();
        check("L:A réduction, X", d.peek(Dsp56001::X, 0x10), 0x091a2b);
        check("L:A réduction, Y", d.peek(Dsp56001::Y, 0x10), 0x3c4d5e);
    }
    {   // L:A limité : $7FFFFF:FFFFFF (UM tableau 4-1).
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0x02, 0, 0);
        load(d, {enc::lmove(4, false, false, 0x10)});
        d.step();
        check("L:A limité, X", d.peek(Dsp56001::X, 0x10), 0x7fffff);
        check("L:A limité, Y", d.peek(Dsp56001::Y, 0x10), 0xffffff);
    }
    // Limiteur 48 bits, valeurs chiffrées du manuel ([B] UM § 4.1.5.1 p. 4-7 et tableau 4-1
    // p. 4-8 : « $800000 000000 for 48-bit negative numbers ») ; le banc dsp_lockstep ne les
    // compare qu'à eux-mêmes (Hatari y reçoit le calcul NeoST).
    {   // Négatif, extension utilisée : $800000:000000, L posé.
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0xfd, 0x123456, 0x789abc);
        load(d, {enc::lmove(4, false, false, 0x10)});
        d.step();
        check("L:A négatif limité, X", d.peek(Dsp56001::X, 0x10), 0x800000);
        check("L:A négatif limité, Y", d.peek(Dsp56001::Y, 0x10), 0x000000);
        check("L:A négatif limité, L", (d.reg(SR) >> DSP_SR_L) & 1, 1);
    }
    {   // Négatif sans extension utilisée ($FF et bit 47 à 1) : copié tel quel, L inchangé.
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0xff, 0x923456, 0x789abc);
        load(d, {enc::lmove(4, false, false, 0x10)});
        d.step();
        check("L:A négatif non limité, X", d.peek(Dsp56001::X, 0x10), 0x923456);
        check("L:A négatif non limité, Y", d.peek(Dsp56001::Y, 0x10), 0x789abc);
        check("L:A négatif non limité, L", (d.reg(SR) >> DSP_SR_L) & 1, 0);
    }
}

// ---- AGU : modulo et inversion de retenue -----------------------------------
void testAgu() {
    {   // Modulo 5 (M0 = 4), tampon de base $20 : UM § 5.3.2.2. (R0)+ ×7 → $22.
        Fresh f; Dsp56001& d = f.d;
        d.setReg(M0, 4); d.setReg(R0, 0x20);
        for (int i = 0; i < 7; ++i) d.poke(Dsp56001::P, uint16_t(i), enc::rupd(0x18 | 0));
        for (int i = 0; i < 7; ++i) d.step();
        check("modulo 5, (R0)+ ×7", d.reg(R0), 0x22);
        load(d, {enc::rupd(0x10 | 0)}, 7);                      // (R0)-
        d.setReg(R0, 0x20);
        d.step();
        check("modulo 5, (R0)- au bas du tampon", d.reg(R0), 0x24);
    }
    {   // Inversion de retenue, UM § 5.3.2.3 p. 5-17 : N0 = 2^(k-1) avec k = 4.
        // (R0)+N0 depuis 0 parcourt 0, 8, 4, 12.
        Fresh f; Dsp56001& d = f.d;
        d.setReg(M0, 0); d.setReg(N0, 8); d.setReg(R0, 0);
        for (int i = 0; i < 3; ++i) d.poke(Dsp56001::P, uint16_t(i), enc::rupd(0x08 | 0));
        for (int i = 0; i < 3; ++i) d.step();
        check("bit-reverse (R0)+N0 ×3", d.reg(R0), 12);
        // N0 = 0 : addition de 0 à rebours, R0 inchangé (Hatari pose le bit 16).
        d.setReg(N0, 0); d.setReg(R0, 0x1234);
        load(d, {enc::rupd(0x08 | 0)}, 3);
        d.step();
        check("bit-reverse avec N0 = 0", d.reg(R0), 0x1234);
        // (R0)-N0 : soustraction à rebours (déduit du § 5.3.2.3) : 12 → 4.
        d.setReg(N0, 8); d.setReg(R0, 12);
        load(d, {enc::rupd(0x00 | 0)}, 4);
        d.step();
        check("bit-reverse (R0)-N0", d.reg(R0), 4);
    }
    {   // [B] UM § 5.3.2.3 p. 5-18, tableau 5-5 : FFT de 1 024 points, N0 = 512, tampon en
        // 3 072 ; (R0)+N0 donne 3 584, 3 328, 3 840, 3 200, 3 712 (figure 5-14 pour le 1er).
        Fresh f; Dsp56001& d = f.d;
        d.setReg(M0, 0); d.setReg(N0, 512); d.setReg(R0, 3072);
        for (int i = 0; i < 5; ++i) d.poke(Dsp56001::P, uint16_t(i), enc::rupd(0x08 | 0));
        static const uint32_t want[5] = {3584, 3328, 3840, 3200, 3712};
        bool ok = true;
        for (int i = 0; i < 5; ++i) { d.step(); ok = ok && d.reg(R0) == want[i]; }
        check("bit-reverse, tableau 5-5 du manuel", ok, 1);
    }
}

// ---- Boucles DO / REP imbriquées, ENDDO -------------------------------------
void testLoops() {
    Fresh f; Dsp56001& d = f.d;
    d.setReg(SR, 0x0f00);                                       // I1:I0 = 11, S1:S0 = 11 (garde-témoin)
    d.setReg(LA, 0x1111); d.setReg(LC, 0x2222);
    load(d, {
        enc::doi(3), 8,                 // 0  DO #3,L1 (dernière instruction en 8)
        enc::rupd(0x18 | 1),            // 2  MOVE (R1)+
        enc::doi(4), 6,                 // 3  DO #4,L2 (dernière en 6)
        enc::rupd(0x18 | 0),            // 5  MOVE (R0)+
        enc::NOP,                       // 6
        enc::rep(5),                    // 7  REP #5
        enc::rupd(0x18 | 2),            // 8  MOVE (R2)+
        enc::jmp(9),                    // 9
    });
    check("DO/REP : fin", runToPc(d, 9), 1);
    check("DO interne : R0 = 3 × 4", d.reg(R0), 12);
    check("DO externe : R1 = 3", d.reg(DSP_REG_R1), 3);
    check("REP #5 dans DO #3 : R2", d.reg(DSP_REG_R2), 15);
    check("DO : SP rendu", d.reg(SP), 0);
    check("DO : LA restauré", d.reg(LA), 0x1111);
    check("DO : LC restauré", d.reg(LC), 0x2222);
    check("DO : SR (LF effacé, reste gardé)", d.reg(SR), 0x0f00);
    {
        // Chasse du 2026-12-08 : WAIT cible d'un REP alors qu'une interruption (SWI) est
        // déjà armée. La sortie de WAIT bouclait sans fin : ce test ne rendait jamais la
        // main sans le correctif.
        Fresh w; Dsp56001& e = w.d;
        load(e, {
            0x000006,                   // 0  SWI
            0x0602A0,                   // 1  REP #2
            0x000086,                   // 2  WAIT
            enc::NOP, enc::NOP, enc::NOP, enc::NOP, enc::NOP,
        });
        e.runUntil(e.cycles() + 2000);
        check("WAIT sous REP, interruption armée : l'exécution rend la main", 1, 1);
    }

    // ENDDO garde I1:I0 et S1:S0 (UM p. A-71 ; Hatari les efface).
    Fresh g; Dsp56001& e = g.d;
    e.setReg(SR, 0x0f00);
    load(e, {enc::doi(10), 3, enc::ENDDO, enc::jmp(3)});
    check("ENDDO : fin", runToPc(e, 3), 1);
    check("ENDDO : SR", e.reg(SR), 0x0f00);
    check("ENDDO : SP", e.reg(SP), 0);
}

// ---- Tcc, BCLR, JSR/RTS, erreur de pile ----------------------------------------
void testControl() {
    {   // UM p. A-214 : CMP X0,A ; TGT X0,A R0,R1 — transfert si X0 < A.
        Fresh f; Dsp56001& d = f.d;
        setAcc(d, A, 0, 0x100000, 0); d.setReg(X0, 0x080000); d.setReg(R0, 0x1234);
        load(d, {enc::alu(0x45), enc::tcc(7, 8) | 0x10000 | 0x0001});
        d.step(); d.step();
        check("TGT X0,A (UM A-214)", acc(d, A), 0x00080000000000);
        check("TGT R0,R1 (UM A-214)", d.reg(DSP_REG_R1), 0x1234);
        Fresh g; Dsp56001& e = g.d;
        setAcc(e, A, 0, 0x040000, 0); e.setReg(X0, 0x080000); e.setReg(R0, 0x1234);
        load(e, {enc::alu(0x45), enc::tcc(7, 8) | 0x10000 | 0x0001});
        e.step(); e.step();
        check("TGT faux : A inchangé", acc(e, A), 0x00040000000000);
        check("TGT faux : R1 inchangé", e.reg(DSP_REG_R1), 0);
    }
    {   // UM p. A-37 : BCLR #$E,X:<<$FFE4 — $FFFFFF → $FFBFFF, C = ancien bit.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe4, 0xffffff);
        load(d, {enc::bclrPp(0x24, 14)});
        d.step();
        check("BCLR (UM A-37)", d.peek(Dsp56001::X, 0xffe4), 0xffbfff);
        check("BCLR : SR (UM A-37)", d.reg(SR), 0x301);
    }
    {   // JSR / RTS : la pile reprend SP = 0 et le PC suivant.
        Fresh f; Dsp56001& d = f.d;
        load(d, {0x0d0010 /* JSR $10 */, enc::jmp(1)});
        load(d, {enc::imm8(Y1, 0x55), 0x00000c /* RTS */}, 0x10);
        check("JSR : fin", runToPc(d, 1, 10), 1);
        check("JSR : sous-programme", d.reg(Y1), 0x550000);
        check("RTS : SP", d.reg(SP), 0);
    }
    {   // Débordement de pile : SE posé, interruption de niveau 3 au vecteur P:$0002.
        Fresh f; Dsp56001& d = f.d;
        d.setReg(SP, 15);
        load(d, {0x0d0010 /* JSR $10 */, enc::jmp(1)});
        load(d, {enc::imm8(Y1, 0x44), enc::NOP}, 0x02);
        load(d, {enc::NOP, enc::NOP, enc::NOP, enc::jmp(0x13)}, 0x10);
        check("pile pleine : fin", runToPc(d, 0x13, 20), 1);
        check("pile pleine : SE", (d.reg(SP) >> 4) & 1, 1);
        check("pile pleine : interruption prise", d.reg(Y1), 0x440000);
    }
}

// ---- Durées (UM annexe A) ------------------------------------------------------
void testTimings() {
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::NOP, enc::doi(1), 3, enc::NOP, enc::rep(1), enc::NOP, enc::jmp(7),
             enc::movei(X0), 0x123456, enc::RESET});
    check("NOP : 2 cycles", d.step(), 2);
    check("DO #n : 6 cycles", d.step(), 6);
    d.step();                                                   // NOP, fin de boucle
    check("REP #n : 4 cycles", d.step(), 4);
    d.step();
    check("JMP : 4 cycles", d.step(), 4);
    check("MOVE #xxxxxx,X0 : 4 cycles", d.step(), 4);
    check("RESET : 4 cycles (UM A-190)", d.step(), 4);
}

// ---- Interruptions : SWI, ILLEGAL, opcode indéfini, commande hôte -----------
void testInterrupts() {
    {   // SWI : niveau 3, vecteur P:$0006 (UM A-212). Interruption rapide.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::jmp(0x40)});
        load(d, {enc::imm8(Y1, 0x11), enc::NOP}, 0x06);
        load(d, {enc::SWI, enc::NOP, enc::NOP, enc::NOP, enc::NOP, enc::jmp(0x45)}, 0x40);
        d.step();
        check("SWI : 8 cycles (UM A-212)", d.step(), 8);
        check("SWI : fin", runToPc(d, 0x45), 1);
        check("SWI : routine exécutée", d.reg(Y1), 0x110000);
    }
    {   // Une IRQ remplace l'extension de JCLR : pas de lecture HRX avant le vecteur.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::jmp(0x40)});
        load(d, {enc::NOP, enc::NOP}, 0x06);
        load(d, {enc::SWI, enc::NOP, enc::jclrPp(0x2b, 0), 0x48}, 0x40);
        d.hostWrite8(Dsp56001::TXL, 0);
        d.step(); d.step(); d.step();  // JMP, SWI, NOP
        check("IRQ : préchargement interrompu", d.step(), 2);
        check("IRQ : PC au vecteur SWI", d.pc(), 6);
        check("IRQ : HRX toujours plein", d.peek(Dsp56001::X, 0xffe9) & 1, 1);
        d.step(); d.step();
        check("IRQ : reprise sur le premier mot du JCLR", d.pc(), 0x42);
        d.step();
        check("IRQ : saut exécuté après le retour", d.pc(), 0x48);
        check("IRQ : HRX lu à la reprise", d.peek(Dsp56001::X, 0xffe9) & 1, 0);
    }
    for (bool taken : {false, true}) {
        // Le premier JCLR après l'arbitrage utilise les deux prélectures normales.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::jmp(0x40)});
        load(d, {enc::NOP, enc::NOP}, 0x06);
        load(d, {enc::SWI, enc::jclrPp(0x2b, 0), 0x48}, 0x40);
        d.hostWrite8(Dsp56001::TXL, taken ? 0 : 1);
        d.step(); d.step(); // JMP, SWI
        check("IRQ : le premier JCLR termine en six cycles", d.step(), 6);
        check("IRQ : vecteur dès la fin du JCLR de deux mots", d.pc(), 6);
        check("IRQ : le premier JCLR a lu HRX", d.peek(Dsp56001::X, 0xffe9) & 1, 0);
        d.step(); d.step();
        check("IRQ : reprise au PC choisi par le JCLR", d.pc(), taken ? 0x48 : 0x43);
    }
    {   // ILLEGAL : vecteur P:$003E, 8 cycles (UM A-75).
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::ILLEGAL, enc::NOP, enc::NOP, enc::NOP, enc::jmp(4)});
        load(d, {enc::imm8(Y1, 0x22), enc::NOP}, 0x3e);
        check("ILLEGAL : 8 cycles", d.step(), 8);
        check("ILLEGAL : fin", runToPc(d, 4), 1);
        check("ILLEGAL : routine exécutée", d.reg(Y1), 0x220000);
    }
    {   // Opcode indéfini : III aussi (UM § 8.2.1.2 p. 8-11), au lieu de boucler.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::alu(0x04), enc::NOP, enc::NOP, enc::NOP, enc::jmp(4)});
        load(d, {enc::imm8(Y1, 0x33), enc::NOP}, 0x3e);
        check("opcode indéfini : fin", runToPc(d, 4, 100), 1);
        check("opcode indéfini : III", d.reg(Y1), 0x330000);
    }
    {   // Commande hôte : vecteur $13 → P:$0026, IPR HPL = 3, masque abaissé.
        Fresh f; Dsp56001& d = f.d;
        load(d, {
            enc::movepImm(0x3f), 0x000c00,  // 0 MOVEP #$C00,X:$FFFF (IPR)
            enc::bsetPp(0x28, 2),           // 2 BSET #2,X:$FFE8 (HCIE)
            enc::andi(0, 0xfc),             // 3 ANDI #$FC,MR
            enc::jmp(4),                    // 4 boucle
        });
        load(d, {enc::imm8(X1, 0x5a), enc::NOP}, 0x26);
        for (int i = 0; i < 8; ++i) d.step();
        d.hostWrite8(Dsp56001::CVR, 0x80 | 0x13);
        check("commande hôte : HC posé", d.hostPeek8(Dsp56001::CVR), 0x93);
        for (int i = 0; i < 12; ++i) d.step();
        check("commande hôte : routine exécutée", d.reg(X1), 0x5a0000);
        check("commande hôte : HC effacé", d.hostPeek8(Dsp56001::CVR), 0x13);
        check("commande hôte : retour à la boucle", d.pc(), 4);
        check("commande hôte : HCP effacé", (d.peek(Dsp56001::X, 0xffe9) >> 2) & 1, 0);
    }
    {   // WAIT : rien ne s'exécute jusqu'à la commande hôte, puis reprise après WAIT.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::movepImm(0x3f), 0x000c00, enc::bsetPp(0x28, 2), enc::andi(0, 0xfc),
                 enc::WAIT, enc::imm8(Y0, 0x77), enc::jmp(6)});
        load(d, {enc::imm8(X1, 0x5b), enc::NOP}, 0x26);
        for (int i = 0; i < 4; ++i) d.step();
        check("WAIT : état", int(d.runState()), int(Dsp56001::Run::Wait));
        const uint64_t c0 = d.cycles();
        d.runUntil(c0 + 1000);
        check("WAIT : le temps passe", d.cycles(), c0 + 1000);
        check("WAIT : rien d'exécuté", d.reg(Y0), 0);
        d.hostWrite8(Dsp56001::CVR, 0x80 | 0x13);
        check("WAIT : réveil", runToPc(d, 6, 50), 1);
        check("WAIT : routine", d.reg(X1), 0x5b0000);
        check("WAIT : suite après WAIT", d.reg(Y0), 0x770000);
    }
    {   // STOP : arrêt jusqu'au RESET (IRQA tirée haut sur Falcon, SG § 2.3.11.1).
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::STOP, enc::jmp(1)});
        d.step();
        check("STOP : état", int(d.runState()), int(Dsp56001::Run::Stop));
        check("STOP : aucun pas", d.step(), 0);
        d.reset();
        check("STOP : relancé par RESET", int(d.runState()), int(Dsp56001::Run::Normal));
        check("STOP : PC après RESET", d.pc(), 0);
    }
}

// ---- Reset matériel et bootstrap par le port hôte ----------------------------
void writeWord(Dsp56001& d, uint32_t w) {
    // 68030 : un octet par accès ; on laisse 8 cycles DSP entre deux (≥ 4 horloges
    // à 16 MHz). Aucune attente sur TXDE : le UM § 3.3.5.2 dit que le DSP suit.
    d.hostWrite8(Dsp56001::TXH, uint8_t(w >> 16)); d.runUntil(d.cycles() + 8);
    d.hostWrite8(Dsp56001::TXM, uint8_t(w >> 8));  d.runUntil(d.cycles() + 8);
    d.hostWrite8(Dsp56001::TXL, uint8_t(w));       d.runUntil(d.cycles() + 8);
}

void testResetAndBootstrap() {
    {   // État de reset : UM § 8.3 p. 8-27 ; mode 1 (SG § 2.3.11.1).
        Dsp56001 d;
        check("reset : OMR mode 1", d.reg(OMR), 1);
        check("reset : SR = $0300", d.reg(SR), 0x300);
        check("reset : SP", d.reg(SP), 0);
        check("reset : M0", d.reg(M0), 0xffff);
        check("reset : PC", d.pc(), 0);
        check("reset : ROM de bootstrap en P:$0000", d.peek(Dsp56001::P, 0), 0x62f400);
        check("reset : ROM de bootstrap en P:$001E", d.peek(Dsp56001::P, 0x1e), 0x0c0000);
        check("reset : BCR", d.peek(Dsp56001::X, 0xfffe), 0xffff);
        check("reset : ISR (TRDY, TXDE)", d.hostPeek8(Dsp56001::ISR), 0x06);
        check("reset : CVR", d.hostPeek8(Dsp56001::CVR), 0x12);
        check("reset : IVR", d.hostPeek8(Dsp56001::IVR), 0x0f);
        check("reset : HSR (HTDE)", d.peek(Dsp56001::X, 0xffe9), 0x02);
    }
    {   // Bootstrap partiel + HF0 (UM § 3.3.5.2 p. 3-12) : 3 mots puis ICR.HF0.
        Dsp56001 d;
        d.runUntil(200);                                        // le DSP attend dans la ROM
        writeWord(d, enc::movei(X0));
        writeWord(d, 0xabcdef);
        writeWord(d, enc::jmp(2));
        d.runUntil(d.cycles() + 64);
        d.hostWrite8(Dsp56001::ICR, 0x08);                      // HF0
        d.runUntil(d.cycles() + 400);
        check("bootstrap : X0 du programme chargé", d.reg(X0), 0xabcdef);
        check("bootstrap : PC dans le programme", d.pc(), 2);
        check("bootstrap : OMR mode 2", d.reg(OMR) & 3, 2);
        check("bootstrap : R0 = mots chargés", d.reg(R0), 3);
        check("bootstrap : SR = $0300 (ANDI #0,CCR)", d.reg(SR), 0x300);
        check("bootstrap : SP", d.reg(SP), 0);
        check("bootstrap : PBC (port B = HI)", d.peek(Dsp56001::X, 0xffe0), 1);
        check("bootstrap : P:$0000 en RAM", d.peek(Dsp56001::P, 0), enc::movei(X0));
    }
    {   // Reset à chaud, bit 23 de P:$C000 laissé à 1 : le bootstrap reste sur le port hôte.
        // [B] Schéma rév. L f. 14 : SRAM coupées (U40), D23 à la masse (R176).
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::P, 0xc000, 0x800000);
        check("reset à chaud : SRAM en service avant", d.peek(Dsp56001::P, 0xc000), 0x800000);
        d.setResetLine(true); d.setResetLine(false);
        check("reset à chaud : D23 lu à 0", d.peek(Dsp56001::P, 0xc000), 0);
        d.runUntil(d.cycles() + 200);
        writeWord(d, enc::movei(X0));
        check("reset à chaud : SRAM rendues par l'écriture hôte", d.peek(Dsp56001::P, 0xc000), 0x800000);
        writeWord(d, 0x123456);
        writeWord(d, enc::jmp(2));
        d.runUntil(d.cycles() + 64);
        d.hostWrite8(Dsp56001::ICR, 0x08);
        d.runUntil(d.cycles() + 400);
        check("reset à chaud : programme chargé par le port hôte", d.reg(X0), 0x123456);
        check("reset à chaud : PC", d.pc(), 2);
    }
    {   // Y:$FFC0-$FFFF : la SRAM, repliée en Y:$3FC0 et P:$3FC0 ([B] même feuille, déduction).
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::xy(1, false, X0, true, 0x30), 0xffc5, enc::jmp(2)});
        d.setReg(X0, 0x5aa55a);
        d.setPc(0); d.step();
        check("Y:$FFC5 relu en Y:$3FC5", d.peek(Dsp56001::Y, 0x3fc5), 0x5aa55a);
        check("Y:$FFC5 relu en P:$3FC5", d.peek(Dsp56001::P, 0x3fc5), 0x5aa55a);
        check("Y:$FFC5 relu sur place", d.peek(Dsp56001::Y, 0xffc5), 0x5aa55a);
    }
    {   // Bootstrap complet de 512 mots, sortie sans HF0.
        Dsp56001 d;
        d.runUntil(100);
        for (int i = 0; i < 512; ++i) {
            uint32_t w = enc::NOP;
            if (i == 0) w = enc::jmp(0x1f0);
            if (i == 0x1f0) w = enc::imm8(X1, 0x42);
            if (i == 0x1f1) w = enc::jmp(0x1f1);
            writeWord(d, w);
        }
        d.runUntil(d.cycles() + 400);
        check("bootstrap 512 : programme exécuté", d.reg(X1), 0x420000);
        check("bootstrap 512 : R0", d.reg(R0), 0x200);
        check("bootstrap 512 : PC", d.pc(), 0x1f1);
    }
    {   // Retour en mode 1 par logiciel (UM p. 3-11 : MOVEC #1,OMR ; NOP ; JMP <$0).
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::movepImm(0x3f), 0, enc::movecImm(1, OMR), enc::NOP, enc::jmp(0)});
        for (int i = 0; i < 4; ++i) d.step();                   // MOVEP, MOVEC, NOP, JMP
        check("re-bootstrap : PC", d.pc(), 0);
        check("re-bootstrap : RAM encore visible après le JMP", d.peek(Dsp56001::P, 0), enc::movepImm(0x3f));
        d.step();
        check("re-bootstrap : R2 = $FFE9 (1re instruction de la ROM)", d.reg(DSP_REG_R2), 0xffe9);
        check("re-bootstrap : ROM visible", d.peek(Dsp56001::P, 0), 0x62f400);
    }
}

// ---- Port hôte : écho DSP, HREQ ------------------------------------------------
void testHostPort() {
    Fresh f; Dsp56001& d = f.d;
    int edges = 0; bool level = false;
    struct Ctx { int* edges; bool* level; } ctx{&edges, &level};
    d.setHreqListener([](void* p, bool l) { auto* c = static_cast<Ctx*>(p); ++*c->edges; *c->level = l; }, &ctx);
    d.setReg(X0, 1);
    load(d, {
        enc::jclrPp(0x29, 0), 0,            // 0 JCLR #0,X:$FFE9,0 (HRDF)
        enc::movepReg(false, A, 0x2b),      // 2 MOVEP X:$FFEB,A
        enc::alu(enc::ADD_X0_A),            // 3 ADD X0,A
        enc::jclrPp(0x29, 1), 4,            // 4 JCLR #1,X:$FFE9,4 (HTDE)
        enc::movepReg(true, A, 0x2b),       // 6 MOVEP A,X:$FFEB
        enc::jmp(0),                        // 7
    });
    d.hostWrite8(Dsp56001::ICR, 0x01);                          // RREQ : HREQ sur RXDF
    d.runUntil(100);
    check("hôte : HREQ au repos", d.hreq(), 0);
    d.hostWrite8(Dsp56001::TXH, 0x12);
    d.hostWrite8(Dsp56001::TXM, 0x34);
    d.hostWrite8(Dsp56001::TXL, 0x56);
    d.runUntil(d.cycles() + 200);
    check("hôte : RXDF", d.hostPeek8(Dsp56001::ISR) & 1, 1);
    check("hôte : HREQ levé", d.hreq(), 1);
    check("hôte : rappel HREQ", level, 1);
    check("hôte : RXH", d.hostRead8(Dsp56001::RXH), 0x12);
    check("hôte : RXM", d.hostRead8(Dsp56001::RXM), 0x34);
    check("hôte : RXL (mot + 1)", d.hostRead8(Dsp56001::RXL), 0x57);
    check("hôte : RXDF vidé", d.hostPeek8(Dsp56001::ISR) & 1, 0);
    check("hôte : HREQ retombé", d.hreq(), 0);
    check("hôte : deux fronts", edges, 2);
    d.hostWrite8(Dsp56001::IVR, 0x40);
    check("hôte : IVR", d.interruptVector(), 0x40);

    // Interruption de réception hôte (vecteur P:$0020), HRIE et IPR HPL = 3.
    Fresh g; Dsp56001& e = g.d;
    load(e, {enc::movepImm(0x3f), 0x000c00, enc::bsetPp(0x28, 0), enc::andi(0, 0xfc), enc::jmp(4)});
    load(e, {enc::movepReg(false, X1, 0x2b), enc::NOP}, 0x20);
    for (int i = 0; i < 6; ++i) e.step();
    e.hostWrite8(Dsp56001::TXH, 0x00);
    e.hostWrite8(Dsp56001::TXM, 0x12);
    e.hostWrite8(Dsp56001::TXL, 0x34);
    for (int i = 0; i < 8; ++i) e.step();
    check("hôte : interruption de réception", e.reg(X1), 0x001234);
    check("hôte : HRDF vidé par la lecture", e.peek(Dsp56001::X, 0xffe9) & 1, 0);
    check("hôte : TXDE", (e.hostPeek8(Dsp56001::ISR) >> 1) & 1, 1);
}

// [B] DSP56000/DSP56001 UM 1990, tableaux 10-1, 10-4 et 10-5.
// Les accès DSP passent par le bus X pour déclencher les effets des registres.
void testHostControl() {
    using D = Dsp56001;
    constexpr int pbc = 0xffe0, hcr = 0xffe8, hsr = 0xffe9, data = 0xffeb;
    for (unsigned mode : {0u, 0x20u, 0x40u, 0x60u}) {
        for (unsigned req = 0; req < 4; ++req) {
            if (mode && req == 3) continue;  // combinaison DMA illégale, tableau 10-4
            Fresh f; auto& d = f.d; auto& c = d.core();
            c.write_memory(D::X, pbc, 1);
            d.hostWrite8(D::TXL, 0x12);
            d.hostWrite8(D::TXL, 0x34);
            c.write_memory(D::X, data, 0x56789a);
            c.write_memory(D::X, data, 0xbcdef0);
            check("HI : deux files pleines", d.hostPeek8(D::ISR) & 7, 1);
            d.hostWrite8(D::ICR, 0x9c | mode | req);
            check("HI : INIT auto-effacé, bit 2 réservé", d.hostRead8(D::ICR), 0x18 | mode | req);
            const bool rx = req & 1, tx = req & 2;
            check("HI : DMA vu du 68030", d.hostRead8(D::ISR) & 64, mode ? 64 : 0);
            check("HI : DMA et HF0/HF1 vus du DSP", c.read_memory(D::X, hsr) & 0xf8, mode ? 0x98 : 0x18);
            check("HI : INIT sélectif, TXDE et TRDY liés", d.hostRead8(D::ISR) & 7,
                  (rx ? 0 : 1) | (tx ? 6 : 0));
            check("HI : INIT sélectif, HRDF et HTDE", c.read_memory(D::X, hsr) & 3,
                  (rx ? 2 : 0) | (tx ? 0 : 1));
            check("HI : HREQ après INIT", d.hreq(), tx);
            d.hostWrite8(D::ICR, 0);
            check("HI : sortie DMA côté hôte", d.hostRead8(D::ISR) & 0xc0, 0);
            check("HI : sortie DMA côté DSP", c.read_memory(D::X, hsr) & 0xf8, 0);
            if (!tx) {
                check("HI : premier mot reçu par le DSP", c.read_memory(D::X, data), 0x12);
                check("HI : TX libre mais HRX plein", d.hostRead8(D::ISR) & 6, 2);
                check("HI : second mot reçu par le DSP", c.read_memory(D::X, data), 0x34);
            }
            if (!rx) {
                check("HI : RXM ne libère rien", d.hostRead8(D::RXM), 0x78);
                check("HI : RXH ne libère rien", d.hostRead8(D::RXH), 0x56);
                check("HI : RXL libère le premier mot", d.hostRead8(D::RXL), 0x9a);
                check("HI : RXDF réarmé", d.hostPeek8(D::ISR) & 1, 1);
                check("HI : RXL suivant", d.hostRead8(D::RXL), 0xf0);
            }
            check("HI : au repos", d.hostRead8(D::ISR), 6);
        }
    }

    for (int reset = 0; reset < 4; ++reset) {
        Fresh f; auto& d = f.d; auto& c = d.core();
        c.write_memory(D::X, pbc, 0xffffff);
        check("HI : seul BC0 existe", c.read_memory(D::X, pbc), 1);
        c.write_memory(D::X, hcr, 0x1f);
        d.hostWrite8(D::IVR, 0x72);
        d.hostWrite8(D::CVR, 0xff);
        check("HI : HC et HV", d.hostRead8(D::CVR), 0x9f);
        d.hostWrite8(D::TXH, 0xa5);
        d.hostWrite8(D::TXM, 0x5a);
        d.hostWrite8(D::TXL, 1);
        c.write_memory(D::X, data, 0x123456);
        d.hostWrite8(D::ICR, 0x19);
        check("HI : demande avant reset", d.hreq(), 1);
        if (reset == 0) c.write_memory(D::X, pbc, 0);
        if (reset == 1) c.dsp_stop();
        if (reset == 2) c.dsp_reset();
        if (reset == 3) d.reset();
        const bool keep = reset < 2;
        check("HI : ICR réinitialisé", d.hostPeek8(D::ICR), 0);
        check("HI : CVR réinitialisé", d.hostPeek8(D::CVR), 0x12);
        check("HI : HSR réinitialisé", d.peek(D::X, hsr), 2);
        check("HI : HCR selon reset", d.peek(D::X, hcr), keep ? 0x1f : 0);
        check("HI : HF2/HF3 selon reset", d.hostPeek8(D::ISR), keep ? 0x1e : 6);
        check("HI : IVR selon reset", d.interruptVector(), keep ? 0x72 : 0x0f);
        check("HI : HREQ retombe", d.hreq(), 0);
        check("HI : RX conservé", d.hostPeek8(D::RXL), 0x56);
        check("HI : HTX conservé", c.S.dsp_host_htx, 0x123456);
        check("HI : HRX conservé", c.S.dsp_host_rtx, 0xa55a01);
        if (!reset) {
            check("HI : commandes et réception annulées", c.S.interrupt_status &
                  ((1u << DSP_INTER_HOST_COMMAND) | (1u << DSP_INTER_HOST_RCV_DATA)), 0);
            c.write_memory(D::X, pbc, 1);
            d.hostWrite8(D::TXL, 0x42);
            check("HI : TXH/M conservés", c.read_memory(D::X, data), 0xa55a42);
        }
    }
}

// ---- SSI : mode normal ----------------------------------------------------------
struct Link final : DspSsiLink {
    int play = 0, frames = 0;
    void dspSsiPlayRequest() override { ++play; }
    void dspSsiRecordFrame(bool f) override { if (f) ++frames; }
};

void testSsi() {
    Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
    Link link;
    d.attachSsi(&link);
    load(d, {
        enc::movepImm(0x2c), 0x004000,      // CRA : WL = 16 bits
        enc::movepImm(0x2d), 0x003000,      // CRB : TE, RE, mode normal
        enc::movepImm(0x2f), 0x123400,      // TX
        enc::jmp(6),
    });
    for (int i = 0; i < 4; ++i) d.step();
    // [B] UM § 11.3.2.2.12 p. 11-80 : TE et une synchro de trame activent l'émission,
    // en mode normal aussi (Hatari n'émet jamais dans ce mode).
    d.ssiTxFrameSync(true);
    check("SSI normal : mot émis", d.ssiTransmit(), 0x1234);
    d.ssiRxFrameSync(true);
    d.ssiReceive(0xabcd);
    load(d, {enc::movepReg(false, X1, 0x2f), enc::jmp(7)}, 6);
    d.step();
    check("SSI normal : mot reçu", d.reg(X1), 0xabcd00);
    check("SSI : RDF effacé par la lecture", (d.peek(Dsp56001::X, 0xffee) >> 7) & 1, 0);
}

// ---- SSI : débordement, sous-alimentation, vecteurs avec exception -------------------
// [B] DSP56000/DSP56001 User's Manual, Motorola 1990 (SHA-256 036102ba…218ae36a) :
// § 11.3.2.3.5-8 p. 11-82/83 (TUE, ROE, TDE, RDF), § 11.3.2.2.12-15 p. 11-80/81 (TE, RE, TIE,
// RIE), § 11.3.6 p. 11-92/93 (quatre exceptions), § 11.3.7.4 p. 11-127 (à la demande),
// § 8.2.5 p. 8-19/8-20 (demandes de périphérique en niveau). Avant le 2026-12-05, NeoST
// recopiait la rustine d'Hatari (dsp_core.c:767 @ 36a8acf0) : ni ROE ni TUE, RX écrasé,
// vecteur sans exception seul, demande levée au créneau seulement. Chaque bloc échoue sur
// l'ancien code.
void testSsiErrors() {
    constexpr int SSISR = 0x2e, RXTX = 0x2f;
    auto sr = [](const Dsp56001& d) { return d.peek(Dsp56001::X, 0xffee); };
    auto bit = [&](const Dsp56001& d, int b) { return (sr(d) >> b) & 1; };
    constexpr int TUE = 4, ROE = 5, TDE = 6, RDF = 7;
    // Programme principal en P:$0040 : CRA, CRB, IPR (SSI au niveau 2), masque à 0, boucle.
    auto main40 = [](Dsp56001& d, uint32_t cra, uint32_t crb, std::initializer_list<uint32_t> pre = {}) {
        load(d, {enc::jmp(0x40)});
        std::vector<uint32_t> m(pre);
        for (uint32_t w : {enc::movepImm(0x2c), cra, enc::movepImm(0x2d), crb,
                           enc::movepImm(0x3f), 0x003000u, enc::andi(0, 0xfc)})
            m.push_back(w);
        m.push_back(enc::jmp(int(0x40 + m.size())));
        uint16_t at = 0x40;
        for (uint32_t w : m) d.poke(Dsp56001::P, at++, w);
        return int(1 + m.size() / 2);     // pas jusqu'à la boucle (approché, sans danger)
    };
    {   // 1. Débordement en scrutation : le second mot est perdu, RX garde le premier ;
        // lire RX seul n'efface pas ROE, SSISR puis RX l'efface.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(0x2d), 0x002000,   // WL 16, RE
                 enc::movepReg(false, X1, RXTX),      // 4 : RX seul
                 enc::movepReg(false, Y0, SSISR),     // 5 : SSISR
                 enc::movepReg(false, Y1, RXTX),      // 6 : RX
                 enc::jmp(7)});
        d.step(); d.step();
        d.ssiRxFrameSync(true);
        d.ssiReceive(0x1111);
        d.ssiReceive(0x2222);
        check("SSI débordement : ROE posé (UM § 11.3.2.3.6)", bit(d, ROE), 1);
        check("SSI débordement : RDF posé", bit(d, RDF), 1);
        d.step();
        check("SSI débordement : RX garde le mot non lu, le second est perdu", d.reg(X1), 0x111100);
        check("SSI débordement : RDF effacé par la lecture de RX", bit(d, RDF), 0);
        check("SSI débordement : RX lu seul n'efface pas ROE", bit(d, ROE), 1);
        d.step(); d.step();
        check("SSI débordement : SSISR lu avec ROE", (d.reg(Y0) >> ROE) & 1, 1);
        check("SSI débordement : SSISR puis RX effacent ROE", bit(d, ROE), 0);
    }
    {   // 2. Réception avec exception : vecteur P:$000E, pas P:$000C.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        const int n = main40(d, 0x004000, 0x00a000);                       // RIE, RE
        load(d, {enc::movepReg(false, X0, RXTX), enc::NOP}, 0x0c);
        load(d, {enc::movepReg(false, Y0, SSISR), enc::movepReg(false, Y1, RXTX)}, 0x0e);
        for (int i = 0; i < n; ++i) d.step();
        d.ssiRxFrameSync(true);
        d.ssiReceive(0x1111);
        d.ssiReceive(0x2222);                  // le DSP n'a pas tourné entre les deux mots
        for (int i = 0; i < 12; ++i) d.step();
        check("SSI : réception avec exception, vecteur P:$000E", d.reg(Y1), 0x111100);
        check("SSI : réception avec exception, SSISR vu avec ROE", (d.reg(Y0) >> ROE) & 1, 1);
        check("SSI : réception avec exception, vecteur P:$000C non pris", d.reg(X0), 0);
        check("SSI : réception avec exception, ROE et RDF effacés", bit(d, ROE) | bit(d, RDF), 0);
        d.ssiReceive(0x3333);
        for (int i = 0; i < 12; ++i) d.step();
        check("SSI : mot suivant par le vecteur sans exception", d.reg(X0), 0x333300);
    }
    {   // 3. Sous-alimentation : TUE, mot précédent réémis, vecteur P:$0012 ; TX écrit
        // après SSISR efface TUE.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        const int n = main40(d, 0x004000, 0x005000, {enc::movepImm(0x2f), 0x111100});   // TX, puis TIE TE
        load(d, {enc::movepReg(true, X0, RXTX), enc::NOP}, 0x10);
        load(d, {enc::movepReg(false, Y0, SSISR), enc::movepReg(true, X1, RXTX)}, 0x12);
        d.setReg(X0, 0x222200);
        d.setReg(X1, 0x333300);
        for (int i = 0; i < n + 1; ++i) d.step();
        d.ssiTxFrameSync(true);
        check("SSI émission : premier mot", d.ssiTransmit(), 0x1111);
        for (int i = 0; i < 12; ++i) d.step();
        check("SSI émission : TX rechargé par P:$0010", d.ssiTransmit(), 0x2222);
        check("SSI sous-alimentation : mot précédent réémis (UM § 11.3.2.3.5)", d.ssiTransmit(), 0x2222);
        check("SSI sous-alimentation : TUE posé", bit(d, TUE), 1);
        for (int i = 0; i < 12; ++i) d.step();
        check("SSI : émission avec exception, SSISR vu avec TUE", (d.reg(Y0) >> TUE) & 1, 1);
        check("SSI : émission avec exception, SSISR puis TX effacent TUE", bit(d, TUE), 0);
        check("SSI : émission avec exception, TX écrit par P:$0012", d.ssiTransmit(), 0x3333);
    }
    {   // 4. Scrutation : TX écrit sans lire SSISR n'efface pas TUE ; TSR après SSISR, si.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(RXTX), 0x111100,
                 enc::movepImm(0x2d), 0x001000,                                  // TE
                 enc::movepImm(RXTX), 0x222200,      // 6 : TX sans SSISR
                 enc::movepReg(false, Y0, SSISR),    // 8
                 enc::movepImm(SSISR), 0x000000,     // 9 : TSR
                 enc::jmp(11)});
        for (int i = 0; i < 3; ++i) d.step();
        d.ssiTxFrameSync(true);
        d.ssiTransmit();
        d.ssiTransmit();
        check("SSI scrutation : TUE posé", bit(d, TUE), 1);
        d.step();
        check("SSI scrutation : TX écrit sans SSISR, TUE reste", bit(d, TUE), 1);
        check("SSI scrutation : TX écrit, TDE effacé", bit(d, TDE), 0);
        d.step(); d.step();
        check("SSI scrutation : SSISR puis TSR effacent TUE", bit(d, TUE), 0);
    }
    {   // 5. Demande en NIVEAU : TDE à 1 depuis le reset, TIE posé → interruption tout de
        // suite, sans attendre un créneau (UM § 11.3.2.2.14, § 8.2.5).
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        const int n = main40(d, 0x004000, 0x005000);                      // TIE, TE, sans TX
        load(d, {enc::movepReg(true, X0, RXTX), enc::NOP}, 0x10);
        d.setReg(X0, 0x444400);
        for (int i = 0; i < n + 10; ++i) d.step();
        check("SSI : TIE avec TDE déjà posé, TX écrit sans créneau", bit(d, TDE), 0);
        d.ssiTxFrameSync(true);
        check("SSI : premier créneau sans sous-alimentation", d.ssiTransmit(), 0x4444);
        check("SSI : premier créneau, TUE à 0", bit(d, TUE), 0);
    }
    {   // 6. TE = 0 : rien ne passe au registre à décalage, TDE ne remonte pas (UM
        // § 11.3.2.2.12) ; RE = 0 : ni RX ni RDF (§ 11.3.2.2.13).
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(RXTX), 0x555500, enc::jmp(4)});
        d.step(); d.step();
        d.ssiTxFrameSync(true);
        check("SSI TE = 0 : STD en haute impédance", d.ssiTransmit(), 0);
        check("SSI TE = 0 : TDE reste à 0", bit(d, TDE), 0);
        check("SSI TE = 0 : pas de TUE", bit(d, TUE), 0);
        d.ssiRxFrameSync(true);
        d.ssiReceive(0x6666);
        check("SSI RE = 0 : RDF reste à 0", bit(d, RDF), 0);
    }
    {   // 7. Mode à la demande (réseau, DC = 0) : pas de TUE (UM § 11.3.7.4) ; sans donnée,
        // rien ne part (§ 11.3.7.4.1 : « data driven ») : STD en haute impédance. Avant le
        // 2026-12-05, TX était réémis.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(RXTX), 0x777700,
                 enc::movepImm(0x2d), 0x001800, enc::jmp(6)});                  // TE, MOD
        for (int i = 0; i < 3; ++i) d.step();
        d.ssiTxFrameSync(true);
        check("SSI à la demande : le mot écrit part", d.ssiTransmit(), 0x7777);
        check("SSI à la demande, sans donnée : STD en haute impédance (§ 11.3.7.4.1)",
              d.ssiTransmit(), uint64_t(Dsp56001::kSsiHighZ));
        check("SSI à la demande : pas de TUE", bit(d, TUE), 0);
        check("SSI à la demande : TDE reste posé", bit(d, TDE), 1);
    }
    {   // 7b. Sous-alimentation juste après un créneau TSR : TX, toujours là, repart (UM
        // § 11.3.2.3.5 « still present in the TX », § 11.3.2.3.13 : TSR n'écrit pas TX).
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(RXTX), 0x111100,
                 enc::movepImm(0x2d), 0x001000,                                  // TE
                 enc::movepImm(SSISR), 0x000000,     // 6 : TSR
                 enc::jmp(8)});
        for (int i = 0; i < 3; ++i) d.step();
        d.ssiTxFrameSync(true);
        check("SSI TSR puis rien : premier mot", d.ssiTransmit(), 0x1111);
        d.step();                                    // TSR
        check("SSI TSR puis rien : créneau TSR en haute impédance", d.ssiTransmit(), uint64_t(Dsp56001::kSsiHighZ));
        check("SSI TSR puis rien : sous-alimentation, TX réémis", d.ssiTransmit(), 0x1111);
        check("SSI TSR puis rien : TUE posé", bit(d, TUE), 1);
    }
    {   // 7c. RE pris au début du mot (UM § 11.3.2.2.13 : effacé pendant la réception, « the
        // remainder of the word will be shifted in and transferred »). Avant le 2026-12-05,
        // RE était lu à la fin du mot : le mot était perdu.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(0x2d), 0x002000,   // RE
                 enc::movepImm(0x2d), 0x000000,                                  // 4 : RE à 0
                 enc::movepReg(false, X1, RXTX),                                 // 6 : RX
                 enc::jmp(7)});
        d.step(); d.step();
        d.ssiRxWordStart(true);
        d.step();                                    // RE effacé pendant le mot
        d.ssiRxFrameSync(true);
        d.ssiReceive(0x1234);
        check("SSI : RE effacé en cours de mot, le mot passe (RDF)", bit(d, RDF), 1);
        d.step();
        check("SSI : RE effacé en cours de mot, RX", d.reg(X1), 0x123400);
        // Mot commencé RE à 0, RE posé pendant le mot : [F] gardé (Chaos A.D.), le mot passe.
        Fresh g; Dsp56001& e = g.d;
        e.poke(Dsp56001::X, 0xffe1, 0x1f8);
        load(e, {enc::movepImm(0x2c), 0x004000, enc::movepImm(0x2d), 0x002000,
                 enc::movepReg(false, X1, RXTX), enc::jmp(5)});
        e.step();
        e.ssiRxWordStart(true);
        e.step();                                    // RE posé pendant le mot
        e.ssiRxFrameSync(true);
        e.ssiReceive(0x5555);
        check("SSI : RE posé en cours de mot, le mot passe ([F], Chaos A.D.)", bit(e, RDF), 1);
        e.step();
        check("SSI : RE posé en cours de mot, RX", e.reg(X1), 0x555500);
    }
    {   // 8. Reprise d'état entre les deux moitiés de la séquence d'effacement de ROE.
        Fresh f; Dsp56001& d = f.d;
        d.poke(Dsp56001::X, 0xffe1, 0x1f8);   // PCC : broches du SSI (hors reset individuel)
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(0x2d), 0x002000,
                 enc::movepReg(false, Y0, SSISR), enc::movepReg(false, Y1, RXTX), enc::jmp(6)});
        d.step(); d.step();
        d.ssiRxFrameSync(true);
        d.ssiReceive(0x1111);
        d.ssiReceive(0x2222);
        d.step();                              // SSISR lu avec ROE
        std::vector<uint8_t> blob;
        StateArchive saver = StateArchive::saver(blob);
        d.serialize(saver);
        Dsp56001 e;
        StateArchive loader = StateArchive::loader(blob.data(), blob.size());
        e.serialize(loader);
        check("SSI état : relu", loader.ok() && loader.consumed(), 1);
        e.step();                              // RX
        check("SSI état : séquence d'effacement de ROE gardée", bit(e, ROE), 0);
        check("SSI état : RX relu", e.reg(Y1), 0x111100);
    }
}

// ---- SSI : reset individuel par PCC et horloge interne -----------------------------------
// [B] DSP56000/DSP56001 UM 1990 § 11.3.5 p. 11-88 et tableau 11-8 p. 11-89 (reset individuel :
// PCC 3-8 à 0, plus d'activité série, SSISR à TDE seul, CRA et CRB gardés) ; § 11.3.2.1.1-4,
// tableau 11-9 p. 11-92 (BPS = fosc / (4 × (7 PSR + 1) × (PM + 1))) ; § 11.3.2.2.6 (SCKD).
void testSsiPccAndClock() {
    constexpr int RXTX = 0x2f;
    {   // 1. Reset individuel : sans broche du SSI dans PCC, rien ne passe ; PCC posé, si.
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::movepImm(0x2c), 0x004000, enc::movepImm(RXTX), 0x123400,
                 enc::movepImm(0x2d), 0x001000,                                  // TE
                 enc::movepImm(0x21), 0x0001f8,                                  // 6 : PCC
                 enc::movepImm(0x21), 0x000000,                                  // 8 : PCC à 0
                 enc::jmp(10)});
        for (int i = 0; i < 3; ++i) d.step();
        d.ssiTxFrameSync(true);
        check("SSI reset individuel : rien n'est émis", d.ssiTransmit(), uint64_t(Dsp56001::kSsiHighZ));
        check("SSI reset individuel : TFS reste à 0", (d.peek(Dsp56001::X, 0xffee) >> 2) & 1, 0);
        d.step();                                    // PCC = $1F8
        d.ssiTxFrameSync(true);
        check("SSI hors reset individuel : TX émis", d.ssiTransmit(), 0x1234);
        d.step();                                    // PCC = 0 : reset individuel
        check("SSI reset individuel : SSISR = TDE seul", d.peek(Dsp56001::X, 0xffee) & 0xff, 0x40);
        check("SSI reset individuel : CRB gardé", d.peek(Dsp56001::X, 0xffed), 0x001000);
    }
    // Programme commun : compteur d'interruptions d'émission (r7 += 1 à chaque mot), CRA et
    // CRB donnés, IPR niveau 2, masque à 0.
    auto counter = [](Dsp56001& d, uint32_t cra, uint32_t crb) {
        load(d, {enc::jmp(0x40)});
        load(d, {enc::movepReg(true, 0x17, RXTX), 0x205f00}, 0x10);   // movep r7,x:TX ; move (r7)+
        std::vector<uint32_t> m = {0x67f400, 0x000000,                // move #0,r7
                                   enc::movepImm(0x21), 0x0001f8, enc::movepImm(0x2c), cra,
                                   enc::movepImm(0x2d), crb, enc::movepImm(0x3f), 0x003000,
                                   enc::andi(0, 0xfc)};
        m.push_back(enc::jmp(int(0x40 + m.size())));
        uint16_t at = 0x40;
        for (uint32_t w : m) d.poke(Dsp56001::P, at++, w);
    };
    {   // 2. Horloge interne, mode réseau, 2 créneaux, 16 bits, PM = 1 : un mot toutes les
        // 16 × 4 × 2 = 128 périodes ; synchro de trame interne (SCD2).
        Fresh f; Dsp56001& d = f.d;
        counter(d, 0x004101, 0x005830);              // CRA : WL 16, DC 1, PM 1 ; CRB : TIE TE MOD SCKD SCD2
        d.runUntil(100 + 128 * 100);
        const uint32_t n = d.reg(0x17);
        check("SSI horloge interne : un mot par 128 cycles (fosc / 8, 16 bits)", n >= 99 && n <= 102, 1);
        if (n < 99 || n > 102) std::printf("    mots %u\n", n);
        check("SSI horloge interne : ni TUE ni ROE", (d.peek(Dsp56001::X, 0xffee) >> 4) & 3, 0);
    }
    {   // 3. PSR = 1 : diviseur × 8 ; mode normal, DC = 3 : un transfert tous les 4 mots.
        Fresh f; Dsp56001& d = f.d;
        counter(d, 0x00c300, 0x005030);              // CRA : PSR, WL 16, DC 3, PM 0 ; CRB : TIE TE SCKD SCD2
        d.runUntil(100 + 16 * 32 * 4 * 20);
        const uint32_t n = d.reg(0x17);
        check("SSI horloge interne : PSR × 8, mode normal 1 mot sur 4", n >= 19 && n <= 22, 1);
        if (n < 19 || n > 22) std::printf("    mots %u\n", n);
    }
    {   // 4. SCKD = 0 sans matrice : aucune horloge, une seule demande (TDE du reset).
        Fresh f; Dsp56001& d = f.d;
        counter(d, 0x004101, 0x005810);
        d.runUntil(100 + 128 * 100);
        check("SSI sans horloge (SCKD = 0, matrice débranchée) : une seule demande", d.reg(0x17), 1);
    }
    {   // 5. SCKD = 1 mais la matrice pilote SCK (DSP branché) : horloge de la matrice seule.
        Fresh f; Dsp56001& d = f.d;
        d.ssiMatrixDrives(true, true);
        counter(d, 0x004101, 0x005830);
        d.runUntil(100 + 128 * 100);
        check("SSI : matrice branchée, pas d'horloge interne", d.reg(0x17), 1);
    }
    {   // 6. Reprise d'état en pleine horloge interne : même compte que sans reprise.
        Fresh f; Dsp56001& d = f.d;
        counter(d, 0x004101, 0x005830);
        d.runUntil(100 + 128 * 50 + 37);
        std::vector<uint8_t> blob;
        StateArchive saver = StateArchive::saver(blob);
        d.serialize(saver);
        Dsp56001 e;
        StateArchive loader = StateArchive::loader(blob.data(), blob.size());
        e.serialize(loader);
        check("SSI horloge interne, état : relu", loader.ok() && loader.consumed(), 1);
        d.runUntil(100 + 128 * 100);
        e.runUntil(100 + 128 * 100);
        check("SSI horloge interne, état : même compte", e.reg(0x17), d.reg(0x17));
    }
}

// ---- ROM de données ----------------------------------------------------------------
void testRoms() {
    Fresh f; Dsp56001& d = f.d;
    check("ROM X invisible sans DE", d.peek(Dsp56001::X, 0x100), 0);
    load(d, {enc::ori(2, 0x04), enc::xy(0, true, X0, true, 0x30), 0x100,
             enc::xy(1, true, Y0, true, 0x30), 0x140, enc::jmp(5)});
    for (int i = 0; i < 3; ++i) d.step();
    check("OMR : DE", (d.reg(OMR) >> 2) & 1, 1);
    // DS annexe C/D.
    check("ROM X $100 (μ-law M_00)", d.reg(X0), 0x7d7c00);
    check("ROM Y $140 (sin 90°)", d.reg(Y0), 0x7fffff);
    check("ROM Y $1C0 (sin 270°)", d.peek(Dsp56001::Y, 0x1c0), 0x800000);
    check("ROM Y $101", d.peek(Dsp56001::Y, 0x101), 0x03242b);
    check("ROM X $17F (μ-law M_7F)", d.peek(Dsp56001::X, 0x17f), 0);
    check("ROM X $180 (A-law A_80)", d.peek(Dsp56001::X, 0x180), 0x158000);
    check("ROM X $1D5 (A-law A_D5)", d.peek(Dsp56001::X, 0x1d5), 0x000800);
}

// ---- Désassembleur (porté de Hatari dsp_disasm.c) ------------------------------------
void testDisasm() {
    Dsp56001 d;                                                 // mode 1 : ROM de bootstrap
    unsigned n = 0;
    std::string t = d.disassemble(0x00, &n);
    check("désassemblage : MOVE #$FFE9,R2 sur 2 mots", n, 2);
    check("désassemblage : texte non vide", !t.empty(), 1);
    if (t.find("ffe9") == std::string::npos || t.find("r2") == std::string::npos) {
        ++g_failures;
        std::printf("  FAIL DSP56001 désassemblage P:$0000 : « %s »\n", t.c_str());
    }
    t = d.disassemble(0x13, &n);
    if (n != 2 || t.find("jclr") == std::string::npos) {
        ++g_failures;
        std::printf("  FAIL DSP56001 désassemblage P:$0013 : « %s » (%u mots)\n", t.c_str(), n);
    }
    t = d.disassemble(0x1c, &n);
    if (n != 1 || t.find("omr") == std::string::npos) {
        ++g_failures;
        std::printf("  FAIL DSP56001 désassemblage P:$001C : « %s »\n", t.c_str());
    }
}

// ---- Sérialisation et indépendance des instances -----------------------------------
void testSerialize() {
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::doi(100), 3, enc::alu(enc::MAC_X0X0_A), enc::rupd(0x18 | 0), enc::jmp(0)});
    d.setReg(X0, 0x012345);
    for (int i = 0; i < 37; ++i) d.step();
    std::vector<uint8_t> blob;
    StateArchive saver = StateArchive::saver(blob);
    d.serialize(saver);
    Dsp56001 e;
    StateArchive loader = StateArchive::loader(blob.data(), blob.size());
    e.serialize(loader);
    check("état : relu", loader.ok() && loader.consumed(), 1);
    for (int i = 0; i < 200; ++i) { d.step(); e.step(); }
    check("état : A identique", acc(e, A), acc(d, A));
    check("état : PC identique", e.pc(), d.pc());
    check("état : LC identique", e.reg(LC), d.reg(LC));
    check("état : cycles identiques", e.cycles(), d.cycles());
}

// Saut des boucles d'attente (runUntil) : l'état final, cycles compris, doit être celui
// de l'exécution pas à pas. Trois cas : la ROM de bootstrap qui attend le port hôte, un
// `jmp *`, une boucle de calcul sans écriture (registres changeants : pas de saut).
void testSpinSkip() {
    Dsp56001 fast, slow;
    slow.setSpinSkip(false);
    auto both = [&](uint64_t to) { fast.runUntil(to); slow.runUntil(to); };
    auto same = [&](const char* what) {
        check(what, fast.cycles(), slow.cycles());
        check(what, fast.pc(), slow.pc());
        for (unsigned r = 0; r < 64; ++r) check(what, fast.reg(r), slow.reg(r));
        for (unsigned i = 0; i < 8; ++i) check(what, fast.hostPeek8(i), slow.hostPeek8(i));
    };
    both(1000003);
    same("attente : bootstrap");
    check("attente : bootstrap sauté", fast.spinSkips() > 0, 1);
    const uint32_t prog[] = { enc::alu(0x10), enc::jmp(0) };   // ADD B,A ; JMP 0
    for (uint32_t w : prog) {
        for (unsigned r = 5; r <= 7; ++r) {
            const uint8_t b = uint8_t(w >> (8 * (7 - r)));
            fast.hostWrite8(r, b); slow.hostWrite8(r, b);
        }
        both(fast.cycles() + 997);
        same("attente : mot chargé");
    }
    setAcc(fast, B, 0, 0, 3); setAcc(slow, B, 0, 0, 3);
    fast.hostWrite8(Dsp56001::ICR, 0x08); slow.hostWrite8(Dsp56001::ICR, 0x08);   // HF0 : fin
    const uint64_t skips = fast.spinSkips();
    both(fast.cycles() + 500001);
    same("calcul : boucle à registres changeants");
    check("calcul : aucune boucle sautée", fast.spinSkips(), skips);
    // jmp * : P:0 remplacé par lui-même.
    fast.poke(Dsp56001::P, 0, enc::jmp(0)); slow.poke(Dsp56001::P, 0, enc::jmp(0));
    both(fast.cycles() + 2000017);
    same("attente : jmp *");
    check("attente : jmp * sauté", fast.spinSkips() > skips, 1);

    // Compteur dans la pile système (relecture du 2026-12-04) : SP et SSL reviennent à
    // leur valeur à chaque tour, seul stack[1][1] change. Une écriture de SSL ou de SP
    // compte comme un effet ; sinon la boucle passait pour une attente et le saut avançait
    // le temps sans incrémenter le compteur.
    auto movecReg = [](bool toCtrl, int reg, int ctrl) {
        return 0x044080u | (toCtrl ? 0x8000u : 0u) | uint32_t(reg & 0x3f) << 8 | uint32_t(ctrl & 0x3f);
    };
    Dsp56001 f2, s2;
    s2.setSpinSkip(false);
    const uint32_t counter[] = {
        enc::movecImm(1, DSP_REG_SP),             // 0 : SP = 1
        movecReg(false, A, DSP_REG_SSL),          // 1 : A = SSL (stack[1][1])
        enc::alu(enc::ADD_X0_A),                  // 2 : A1 += X0 (= 1)
        movecReg(true, DSP_REG_A1, DSP_REG_SSL),  // 3 : stack[1][1] = A1
        enc::alu(enc::CLR_A),                     // 4
        enc::movecImm(0, DSP_REG_SP),             // 5 : SP = 0
        enc::jmp(0),
    };
    for (Dsp56001* d : {&f2, &s2}) {
        d->skipBootstrap();
        for (unsigned i = 0; i < 7; ++i) d->poke(Dsp56001::P, uint16_t(i), counter[i]);
        d->setPc(0);
        d->setReg(X0, 1);
        d->runUntil(200003);
    }
    check("pile : même PC", f2.pc(), s2.pc());
    // Lire le compteur : SP = 1 à l'instruction suivante des deux côtés.
    for (Dsp56001* d : {&f2, &s2}) { d->poke(Dsp56001::P, uint16_t(d->pc()), enc::movecImm(1, DSP_REG_SP)); d->step(); }
    check("pile : compteur en SSL identique au pas à pas", f2.reg(DSP_REG_SSL), s2.reg(DSP_REG_SSL));
    check("pile : le compteur a tourné", s2.reg(DSP_REG_SSL) > 100, 1);
}

// Lot B2 : le DSP dans la machine Falcon. Reset par IOA4 du PSG ([B] schéma rév. A
// feuilles 2 et 13), HREQ sur le niveau 6 seul ([B] feuille 13 : XMFPINT ; GPIP3 = port
// DSP, schéma rév. L f. 3 et 9), port hôte par la table MMIO.
void testFalconWiring() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.hardReset();
    check("Falcon : DSP tenu en reset (port A au repos)", uint64_t(m.dsp.runState()), uint64_t(Dsp56001::Run::Reset));
    // [B] UM § 8.3 et § 10.1 : RESET tenu, le port B repasse en E/S générales (PBC à 0) ;
    // le port hôte n'est pas en service, les écritures du 68030 ne l'atteignent pas.
    m.bus.write8(0xFFA203, 0x40);                                      // IVR
    m.bus.write8(0xFFA207, 0x55);                                      // TXL
    m.bus.write8(0xFFA200, 0x02);                                      // ICR : TREQ
    check("Falcon : IVR ignoré pendant le reset", m.dsp.hostPeek8(3), 0x0F);
    check("Falcon : TXL ignoré pendant le reset (TXDE, TRDY)", m.dsp.hostPeek8(2) & 0x87, 0x06);
    check("Falcon : ICR ignoré pendant le reset", m.dsp.hostPeek8(0), 0x00);
    m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xEF);          // IOA4 = 0
    check("Falcon : IOA4 = 0 libère le DSP", uint64_t(m.dsp.runState()), uint64_t(Dsp56001::Run::Normal));
    m.bus.write8(0xFFA203, 0x40);
    check("Falcon : IVR par $FFA203", m.bus.read8(0xFFA203), 0x40);
    check("Falcon : ISR au repos (TXDE, TRDY)", m.bus.read8(0xFFA202) & 0x87, 0x06);
    check("Falcon : GPIP3 haut sans HREQ", m.bus.read8(0xFFFA01) & 0x08, 0x08);
    m.bus.write8(0xFFA200, 0x02);                                      // ICR : TREQ
    check("Falcon : HREQ (TXDE et TREQ)", m.dsp.hreq(), 1);
    // [B] SG C303062-001 schéma rév. L f. 3, 9 et 14 (p. PDF 157, 163, 168) : I3 du MFP =
    // DSPINT du connecteur DSP J9 (br. 22, rappel R148) ; HREQ ne va qu'à XMFPINT.
    check("Falcon : HREQ ne touche pas GPIP3", m.bus.read8(0xFFFA01) & 0x08, 0x08);
    m.cpu.updateIpl();
    check("Falcon : HREQ demande le niveau 6", uint64_t(m.cpu.iplPin()), 6);
    m.bus.write8(0xFFA200, 0x00);
    m.cpu.updateIpl();
    check("Falcon : HREQ relâchée", uint64_t(m.cpu.iplPin()) * 16 + (m.bus.read8(0xFFFA01) & 0x08), 0x08);
    // HREQ montée par le DSP seul : tranche Scheduler::DSP armée par ICR = RREQ.
    // P:0 move #$123456,x0 ; P:2 move x0,x:$ffeb (HTX) ; P:4 jmp *.
    m.dsp.skipBootstrap();
    const uint32_t prog[] = { 0x44F400, 0x123456, 0x447000, 0x00FFEB, 0x0C0004 };
    for (unsigned i = 0; i < 5; ++i) m.dsp.poke(Dsp56001::P, uint16_t(i), prog[i]);
    m.dsp.setPc(0);
    m.bus.write8(0xFFA200, 0x01);                                      // ICR : RREQ
    check("Falcon : pas de HREQ avant l'exécution", m.dsp.hreq(), 0);
    m.sched.syncTo(m.sched.now() + 4 * Machine::kDspSliceUnits);
    check("Falcon : la tranche du Scheduler fait monter HREQ", m.dsp.hreq(), 1);
    check("Falcon : GPIP3 reste haut, HREQ montée sans accès hôte", m.bus.read8(0xFFFA01) & 0x08, 0x08);
    const uint32_t rx = uint32_t(m.bus.read8(0xFFA205)) << 16 | uint32_t(m.bus.read8(0xFFA206)) << 8
                      | m.bus.read8(0xFFA207);
    check("Falcon : mot reçu du DSP", rx, 0x123456);
    check("Falcon : HREQ retombe après lecture de RXL", m.dsp.hreq(), 0);
    m.bus.write8(0xFFA200, 0x00);
    m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xFF);          // IOA4 = 1
    check("Falcon : IOA4 = 1 remet le DSP en reset", uint64_t(m.dsp.runState()), uint64_t(Dsp56001::Run::Reset));
    // Reconfiguration Falcon → STE avec une tranche DSP en vol : l'échéance est annulée
    // (relecture du 2026-12-04 : elle tirait une fois après la bascule).
    m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xEF);          // IOA4 = 0
    m.bus.write8(0xFFA200, 0x01);                                      // ICR : RREQ → tranche armée
    check("Falcon : tranche DSP armée", m.sched.rawCyclesUntil(Scheduler::DSP) != INT64_MIN, 1);
    m.reconfigure(512u * 1024, CpuCore::Moira, MachineType::Ste);
    check("Falcon → STE : tranche DSP annulée", m.sched.rawCyclesUntil(Scheduler::DSP) == INT64_MIN, 1);
    Machine ste(512u * 1024, CpuCore::Moira, MachineType::Ste);
    check("STE : pas de DSP", ste.bus.dsp == nullptr, 1);
}

// Ordre DSP ↔ Crossbar dans la machine. Le 68030 lit le port hôte en cours d'instruction :
// le DSP est rattrapé à `liveNow`, au-delà d'un créneau du Crossbar que le Scheduler n'a
// pas encore servi. Le DSP voyait alors le chargement de l'émission (TDE, TFS) en retard,
// ne répondait au mot 0 qu'après la date du mot 1, et l'émission répétait un mot. Constat
// logiciel : EPlay 1.69 (MP3 sur le DSP, voies inversées un paquet durant). Machine::syncDsp
// mène désormais le Crossbar à `liveNow` avant le DSP. Programme : mode réseau à deux mots,
// interruption rapide d'émission (`movep r7,x:TX` puis `move (r7)+n7`) ; émission du DSP →
// DMA enregistrement ; le flux enregistré doit compter sans répétition.
void testFalconSsiOrder() {
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.hardReset();
    m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xEF);          // IOA4 = 0 : DSP libéré
    m.dsp.skipBootstrap();
    auto put = [&](uint16_t at, std::initializer_list<uint32_t> ws) {
        for (uint32_t w : ws) m.dsp.poke(Dsp56001::P, at++, w);
    };
    put(0x00, {enc::jmp(0x50)});
    put(0x10, {enc::movepReg(true, DSP_REG_R7, 0x2f), enc::rupd(0x0f)});   // TX ; (r7)+n7
    put(0x50, {enc::movei(DSP_REG_N7), 0x000100, enc::movei(DSP_REG_R7), 0x000100,
               enc::movepImm(0x21), 0x0001f8,          // PCC : SSI
               enc::movepImm(0x2c), 0x004100,          // CRA : 16 bits, deux mots par trame
               enc::movepImm(0x2d), 0x005800,          // CRB : TIE, TE, mode réseau
               enc::movepImm(0x3f), 0x003000,          // IPR : SSI au niveau 2
               enc::andi(0, 0xfc), enc::jmp(0x5d)});
    m.dsp.setPc(0);
    // Liaison : émission DSP (25,175 MHz, sans handshake) → DMA enregistrement, 16 bits.
    auto w8 = [&](uint32_t a, uint8_t v) { m.bus.write8(0xFF8900 | a, v); };
    w8(0x35, 1); w8(0x30, 0x00); w8(0x31, 0x90); w8(0x32, 0x00); w8(0x33, 0x0b); w8(0x21, 0x40);
    w8(0x01, 0x80);                                                    // registres d'enregistrement
    w8(0x03, 0x01); w8(0x05, 0x00); w8(0x07, 0x00);
    w8(0x0f, 0x01); w8(0x11, 0x01); w8(0x13, 0x00);
    w8(0x01, 0x90);                                                    // enregistrement
    // Le 68030 lit l'ISR toutes les 30 unités (120 cycles du DSP, plus d'un mot de 81),
    // à une date que le Scheduler n'a pas encore servie.
    int64_t live = -1;
    m.sched.setLiveClock([&] { return live >= 0 ? live : m.sched.now(); });
    int64_t t = m.sched.now();
    for (int i = 0; i < 400; ++i) {
        t += 30;
        live = t;
        (void)m.bus.read8(0xFFA202);
        live = -1;
        m.sched.syncTo(t);
    }
    auto rec = [&](int i) { return int(m.bus.read8(0x10000 + 2 * i)) << 8 | m.bus.read8(0x10001 + 2 * i); };
    int i0 = 0;
    while (i0 < 64 && rec(i0) == 0) ++i0;
    bool ok = i0 < 16;
    int bad = -1;
    for (int i = i0 + 1; i < 96 && ok; ++i)
        if (rec(i) != rec(i - 1) + 1) { ok = false; bad = i; }
    check("Falcon : émission du SSI sans mot répété quand le 68030 rattrape le DSP", ok, 1);
    if (!ok) std::printf("    i0 = %d, premier écart à %d : $%04x après $%04x ; rec %d, pc $%04x, cnt $%02x%02x%02x, now %lld\n", i0, bad,
                         bad > 0 ? rec(bad) : 0, bad > 0 ? rec(bad - 1) : 0, int(m.xbar.recording()), m.dsp.pc(),
                         m.bus.read8(0xFF8909), m.bus.read8(0xFF890B), m.bus.read8(0xFF890D), (long long)m.sched.now());
}

}  // namespace

// ---- SCI ([B] UM § 11.2) ------------------------------------------------------
// Registres X:$FFF0 SCR, $FFF1 SSR, $FFF2 SCCR, $FFF3 STXA, $FFF4-$FFF6 STX/SRX ; port C
// X:$FFE1 (PCC, bits 0-2 = broches du SCI). Accès par le cœur (write_memory/read_memory,
// mêmes chemins que MOVEP), le DSP tournant sur `jmp *`.
namespace sci {
constexpr uint16_t SCR = 0xfff0, SSR = 0xfff1, SCCR = 0xfff2, STXA = 0xfff3, STX = 0xfff4, PCC = 0xffe1,
                   IPR = 0xffff, PBC = 0xffe0;
void w(Dsp56001& d, uint16_t a, uint32_t v) { d.core().write_memory(DSP_SPACE_X, a, v); }
uint32_t r(Dsp56001& d, uint16_t a) { return d.core().read_memory(DSP_SPACE_X, a); }
}  // namespace sci

void testSciRegisters() {
    using namespace sci;
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::jmp(0)});
    // [B] UM tableau 11-1 p. 11-27 : SCR = SCCR = 0, SSR = $03 (TDRE, TRNE) après le reset.
    check("SCI : SCR au reset", d.peek(Dsp56001::X, SCR), 0);
    check("SCI : SSR au reset", d.peek(Dsp56001::X, SSR), 3);
    check("SCI : SCCR au reset", d.peek(Dsp56001::X, SCCR), 0);
    w(d, SCR, 0xffffff);
    check("SCI : SCR sur 16 bits, bit 14 lu à 0 (§ 11.2.2.1.13)", r(d, SCR), 0xbfff);
    w(d, SSR, 0);
    check("SCI : SSR en lecture seule", r(d, SSR), 3);
    w(d, SCCR, 0x12345);
    check("SCI : SCCR sur 16 bits", r(d, SCCR), 0x2345);
    // Masques d'interruption pris dans SCR (bits 10-13), pas dans PBC (défaut de Hatari
    // dsp_cpu.c:1381-1388 @ a03cd7c3).
    w(d, SCR, 0);
    w(d, PBC, 0x3c01);
    check("SCI : PBC ne valide aucune interruption du SCI", d.core().S.interrupt_mask & DSP_INTER_SCI_MASK, 0);
    w(d, SCR, 0x3c00);
    check("SCI : SCR valide les quatre sources (RIE ×2, TIE, ILIE, TMIE)",
          d.core().S.interrupt_mask & DSP_INTER_SCI_MASK, DSP_INTER_SCI_MASK);
    // Reset individuel (PCC bits 0-2 à 0) : TIE et TDRE → demande d'émission continue
    // (§ 11.2.9) ; écrire STX efface TDRE sans transfert (§ 11.2.1 : une seule demande).
    check("SCI : demande d'émission en reset individuel", (d.core().S.interrupt_status >> DSP_INTER_SCI_TRX_DATA) & 1, 1);
    w(d, STX, 0x41);
    check("SCI : STX efface TDRE et TRNE", r(d, SSR) & 3, 0);
    check("SCI : demande d'émission retombée", (d.core().S.interrupt_status >> DSP_INTER_SCI_TRX_DATA) & 1, 0);
    d.runUntil(d.cycles() + 100000);
    check("SCI : rien n'est émis en reset individuel", r(d, SSR) & 3, 0);
    // Instruction RESET : SCR, SCCR à 0, SSR à $03.
    Fresh g; Dsp56001& e = g.d;
    load(e, {enc::RESET, enc::jmp(1)});
    w(e, SCR, 0x3fff); w(e, SCCR, 0x0123); w(e, STX, 0x55);
    e.step();
    check("SCI : RESET logiciel, SCR", e.peek(Dsp56001::X, SCR), 0);
    check("SCI : RESET logiciel, SCCR", e.peek(Dsp56001::X, SCCR), 0);
    check("SCI : RESET logiciel, SSR", e.peek(Dsp56001::X, SSR), 3);
}

// Minuterie : [B] UM § 11.2.9 et fig. 11-37 : interruption rapide P:$001C `move (r0)+`,
// période fosc / (64·(7·SCP+1)·(CD+1)) en cycles de l'oscillateur : 64·(CD+1) Tc (SCP = 0),
// 512·(CD+1) Tc (SCP = 1). Sans aucune broche du SCI (« does not require that any SCI pins be
// configured »). Boucle d'attente `jmp *` (sautée par runUntil) puis WAIT : même compte.
void testSciTimer() {
    using namespace sci;
    for (int variant = 0; variant < 4; ++variant) {
        const bool scp = variant & 1, useWait = variant & 2;
        Fresh f; Dsp56001& d = f.d;
        load(d, {enc::jmp(0x40)});
        load(d, {enc::rupd(0x18 | 0), enc::NOP}, 0x1c);                  // move (r0)+ ; nop
        load(d, {enc::movepImm(0x3f), 0x00c000,                           // IPR : SCI niveau 2
                 enc::movepImm(0x32), uint32_t(scp ? 0x2000 + 9 : 0x13f), // SCCR
                 enc::movepImm(0x30), 0x002000,                           // SCR : TMIE
                 enc::andi(0, 0xfc),
                 useWait ? enc::WAIT : enc::NOP, enc::jmp(0x47)}, 0x40);
        // Date de l'écriture de SCCR : début de l'instruction en P:$42.
        check("SCI minuterie : P:$42", runToPc(d, 0x42), 1);
        const uint64_t a = d.cycles();
        const uint64_t period = scp ? 512 * 10 : 64 * 320;
        d.runUntil(a + 7 * period + period / 2);
        check(useWait ? "SCI minuterie (WAIT) : 7 échéances" : "SCI minuterie : 7 échéances",
              d.reg(R0), 7);
        // Saut des boucles : même état que pas à pas.
        if (!useWait) {
            Fresh g; Dsp56001& e = g.d;
            e.setSpinSkip(false);
            load(e, {enc::jmp(0x40)});
            load(e, {enc::rupd(0x18 | 0), enc::NOP}, 0x1c);
            load(e, {enc::movepImm(0x3f), 0x00c000, enc::movepImm(0x32), uint32_t(scp ? 0x2000 + 9 : 0x13f),
                     enc::movepImm(0x30), 0x002000, enc::andi(0, 0xfc), enc::NOP, enc::jmp(0x47)}, 0x40);
            e.runUntil(d.cycles());
            check("SCI minuterie : saut de boucle = pas à pas (R0)", e.reg(R0), d.reg(R0));
            check("SCI minuterie : saut de boucle = pas à pas (cycles)", e.cycles(), d.cycles());
            check("SCI minuterie : saut de boucle = pas à pas (PC)", e.pc(), d.pc());
            check("SCI minuterie : sauts effectués", d.spinSkips() > 0, 1);
        }
    }
    // TMIE à 0 : aucune interruption.
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::jmp(0)});
    load(d, {enc::rupd(0x18 | 0), enc::NOP}, 0x1c);
    w(d, IPR, 0xc000); w(d, SCCR, 0); w(d, SCR, 0);
    d.setReg(SR, 0x0000);
    d.runUntil(d.cycles() + 10000);
    check("SCI minuterie : TMIE à 0, rien", d.reg(R0), 0);
}

// Émission et réception, asynchrone 10 bits, CD = 0 : un bit = 64 Tc, une trame = 640 Tc.
// [B] § 11.2.2.1.8 (préambule à TE), § 11.2.2.2.1-2 (TRNE, TDRE deux périodes 16× après le
// début du premier bit de donnée), § 11.2.2.2.3-5 (RDRF, OR), § 11.2.2.2.4 (IDLE).
void testSciTransfer() {
    using namespace sci;
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::jmp(0)});
    d.core().sciLoopback = true;
    w(d, SCCR, 0);
    w(d, SCR, 0x0302);                                   // 10 bits, RE, TE
    w(d, PCC, 0x003);                                    // RXD et TXD en SCI : en service
    const uint64_t t0 = d.cycles();
    check("SCI : préambule en cours, TRNE à 0", r(d, SSR) & 3, 2);
    w(d, STX + 2, 0x5a0000);                             // $FFF6 : octet haut
    check("SCI : STX écrit, TDRE et TRNE à 0", r(d, SSR) & 3, 0);
    // Préambule : 640 Tc ; la donnée part à t0 + 640 (alignée sur le bit), TDRE à +64+8.
    d.runUntil(t0 + 640 + 64 + 8 - 1);
    check("SCI : TDRE pas encore", r(d, SSR) & 2, 0);
    d.runUntil(t0 + 640 + 64 + 8 + 8);
    check("SCI : TDRE monté pendant la trame, TRNE à 0", r(d, SSR) & 3, 2);
    d.runUntil(t0 + 1280 + 16);
    check("SCI : trame finie, TRNE", r(d, SSR) & 1, 1);
    check("SCI : bouclage, RDRF", (r(d, SSR) >> 2) & 1, 1);
    check("SCI : SRX en $FFF5 (octet moyen)", d.peek(Dsp56001::X, 0xfff5), 0x5a00);
    check("SCI : SRX en $FFF4", r(d, STX), 0x5a);
    check("SCI : lecture de SRX efface RDRF", (r(d, SSR) >> 2) & 1, 0);
    // Débordement : deux octets sans lecture.
    w(d, STX, 0x11);
    d.runUntil(d.cycles() + 700);
    w(d, STX, 0x22);
    d.runUntil(d.cycles() + 1400);
    check("SCI : OR posé, premier octet gardé", (r(d, SSR) & 0x14) == 0x14 && d.peek(Dsp56001::X, STX) == 0x11, 1);
    (void)r(d, SSR); (void)r(d, STX);
    check("SCI : OR effacé par SSR puis SRX", r(d, SSR) & 0x10, 0);
    // Ligne au repos depuis la dernière trame : IDLE au bout de 10 bits.
    check("SCI : IDLE après 10 bits de repos", (r(d, SSR) >> 3) & 1, 1);
    // Interruption de réception (RIE) au niveau 2 ; avec débordement : exception (vecteur $16).
    w(d, IPR, 0xc000);
    w(d, SCR, 0x0b02);                                   // RIE, RE, TE
    w(d, STX, 0x33);
    d.runUntil(d.cycles() + 1400);
    check("SCI : demande de réception sans erreur",
          (d.core().S.interrupt_status >> DSP_INTER_SCI_RCV_DATA) & 1, 1);
    w(d, STX, 0x44);
    d.runUntil(d.cycles() + 1400);
    check("SCI : avec OR, demande de réception avec exception",
          ((d.core().S.interrupt_status >> DSP_INTER_SCI_RCV_DATA_E) & 3), 1);
    // Reset individuel : SSR à $03, plus de trame.
    w(d, PCC, 0);
    check("SCI : reset individuel, SSR", r(d, SSR), 3);
    // Reprise d'état en pleine trame.
    w(d, PCC, 3); w(d, SCR, 0x0302);
    w(d, STX, 0x77);
    d.runUntil(d.cycles() + 900);
    std::vector<uint8_t> blob;
    StateArchive saver = StateArchive::saver(blob);
    d.serialize(saver);
    Dsp56001 e;
    StateArchive loader = StateArchive::loader(blob.data(), blob.size());
    e.serialize(loader);
    e.core().sciLoopback = true;
    check("SCI : état relu", loader.ok() && loader.consumed(), 1);
    d.runUntil(d.cycles() + 2000); e.runUntil(e.cycles() + 2000);
    check("SCI : reprise, SSR", e.peek(Dsp56001::X, SSR), d.peek(Dsp56001::X, SSR));
    check("SCI : reprise, SRX", e.peek(Dsp56001::X, STX), d.peek(Dsp56001::X, STX));
    check("SCI : reprise, octet reçu", d.peek(Dsp56001::X, STX), 0x77);
}

// BCR ([B] UM § 9.2.2, fig. 9-10, tableau A-14) : $FFFF au reset ; un accès externe à X prend
// les états d'attente des bits 15-12, un par cycle de l'oscillateur.
void testBcr() {
    Fresh f; Dsp56001& d = f.d;
    check("BCR : $FFFF au reset", d.peek(Dsp56001::X, 0xfffe), 0xffff);
    // move x:$4000,x0 (adresse absolue, mémoire externe), trois fois.
    const uint32_t mv = enc::xy(0, true, X0, true, 0x30);
    load(d, {mv, 0x4000, mv, 0x4000, mv, 0x4000, enc::jmp(6)});
    sci::w(d, 0xfffe, 0);
    const unsigned c0 = d.step();
    sci::w(d, 0xfffe, 0x123f000);
    check("BCR : 16 bits", d.peek(Dsp56001::X, 0xfffe), 0xf000);
    const unsigned c15 = d.step();
    check("BCR : 15 états d'attente sur X externe", c15 - c0, 15);
    sci::w(d, 0xfffe, 0x0f00);                          // Y seulement : rien sur X
    check("BCR : Y n'affecte pas X", d.step(), c0);
    // E/S externes : Y:$FFC0-$FFFF ([B] UM § 3.2.2, tableau A-14 note 1) paient wio (bits 3-0),
    // X:$FFC0-$FFFF (périphériques internes) rien. Avant le 2026-12-05 : aucun état d'attente.
    const uint32_t ry = enc::xy(1, true, X0, true, 0x30), rx = enc::xy(0, true, X0, true, 0x30);
    load(d, {ry, 0xffc0, rx, 0xffc4, ry, 0xffc0, enc::jmp(6)});
    d.setPc(0);
    sci::w(d, 0xfffe, 0);
    const unsigned i0 = d.step();
    sci::w(d, 0xfffe, 0x0007);
    check("BCR : X:$FFC4 interne, sans wio", d.step(), i0);
    check("BCR : 7 états d'attente sur Y:$FFC0 (wio)", d.step() - i0, 7);
}

// Falcon : broches non reliées ([B] Toolkit Hardware.26). Sans bouclage, rien n'arrive ;
// [F] RXD au repos → IDLE et une interruption de ligne au repos, une seule.
// [B] Motorola 1990 § 11.2.2 et fig. 11-20, 23, 26, 28, 33. Pour dater
// deux accès à un cycle près, avancer le périphérique seul entre deux MOVEP.
// Le pont TXD→RXD n'existe que sur le banc, pas sur la carte du Falcon.
void testSciFrames() {
    using namespace sci;
    auto advance = [](Dsp56001& d, uint64_t delta) {
        d.core().S.cycles += delta;
        d.core().sciRun();
    };
    auto start = [](Dsp56001& d, uint16_t scr) {
        d.core().sciLoopback = true;
        w(d, SCCR, 0);
        w(d, SCR, scr);
        w(d, PCC, 3);
    };
    {
        Fresh f; auto& d = f.d;
        start(d, 0x342);
        w(d, STX, 0x66);
        advance(d, 1280);
        check("SCI préambule : réveil avant le départ contigu", r(d, SCR) & 64, 0);
        check("SCI préambule : premier octet reçu", r(d, STX), 0x66);
    }
    // § 11.2.2.1.4 : dernier bit transmis, hors parité. STXA ne crée
    // un neuvième bit qu'en multipoint. Les deux sens sont exercés.
    for (unsigned mode : {2u, 4u, 5u, 6u}) {
        for (unsigned direction : {0u, 8u}) {
            Fresh f; auto& d = f.d;
            const int duration = mode == 2 ? 640 : 704;
            start(d, 0x360 | direction | mode);
            const uint8_t address = direction ? 1 : 0x80;
            w(d, mode == 6 ? STX : STXA, uint8_t(~address));
            advance(d, 2 * duration);
            check("SCI veille : donnée ignorée", r(d, SSR) & 4, 0);
            check("SCI veille : RWU reste armé", r(d, SCR) & 64, 64);
            const uint8_t byte = mode == 6 ? 0x34 : address;
            w(d, mode == 6 ? STXA : STX, byte);
            advance(d, duration);
            check("SCI adresse : RWU retombe", r(d, SCR) & 64, 0);
            check("SCI adresse : RDRF et R8", r(d, SSR) & 0x84, mode == 6 ? 0x84 : 4);
            check("SCI adresse : premier octet conservé", r(d, STX), byte);
            check("SCI adresse : R8 survit à la lecture", r(d, SSR) & 128, mode == 6 ? 128 : 0);
        }
    }
    {
        Fresh f; auto& d = f.d;
        start(d, 0x0B02);
        w(d, STX, 0x7B);
        advance(d, 800);
        w(d, SCR, 0x0A02);     // RE tombe au milieu de l'octet
        w(d, STX, 0x42);
        advance(d, 480);
        check("SCI RE : réception en cours terminée", r(d, SSR) & 4, 4);
        check("SCI RE : demande encore active", (d.core().S.interrupt_status >> DSP_INTER_SCI_RCV_DATA) & 1, 1);
        check("SCI RE : premier mot", r(d, STX), 0x7B);
        advance(d, 128);
        w(d, SCR, 0x0B02);
        advance(d, 512);
        check("SCI RE : départ manqué", r(d, SSR) & 4, 0);
        advance(d, 17);
        w(d, SCR, 0x0A02);
        w(d, STX, 0x17);
        advance(d, 46);       // le départ physique est au prochain multiple de 64
        w(d, SCR, 0x0B02);
        advance(d, 641);
        check("SCI RE : validé avant le départ", r(d, STX), 0x17);
    }
    {
        Fresh f; auto& d = f.d;
        start(d, 0x302);
        w(d, STX, 0x51);
        advance(d, 160);
        w(d, SCR, 0x312);     // impulsion entièrement contenue dans le préambule
        w(d, SCR, 0x302);
        std::vector<uint8_t> blob;
        auto out = StateArchive::saver(blob);
        d.serialize(out);
        Fresh restored; auto& e = restored.d;
        auto in = StateArchive::loader(blob.data(), blob.size());
        e.serialize(in);
        e.core().sciLoopback = true;
        check("SCI BREAK : état relu", out.ok() && in.ok() && in.consumed(), 1);
        advance(e, 1119);
        check("SCI BREAK : trame entière avant STX", r(e, SSR) & 7, 0);
        advance(e, 1);
        check("SCI BREAK : FE et RDRF", r(e, SSR) & 0x47, 0x44);
        check("SCI BREAK : octet nul", r(e, STX), 0);
        advance(e, 64 + 72 - 1);
        check("SCI BREAK : bit haut avant STX", r(e, SSR) & 2, 0);
        advance(e, 1);
        check("SCI BREAK : TDRE après le nouveau départ", r(e, SSR) & 2, 2);
        advance(e, 640 - 72);
        check("SCI BREAK : donnée retardée intacte", r(e, STX), 0x51);
    }
    for (unsigned mode : {4u, 5u}) {
        Fresh f; auto& d = f.d;
        start(d, 0x310 | mode);
        advance(d, 1408);
        check("SCI BREAK : parité de zéro", r(d, SSR) & 0x64, mode == 5 ? 0x64 : 0x44);
        w(d, SCR, 0x300 | mode);
        advance(d, 703);
        check("SCI BREAK : pas de débordement anticipé", r(d, SSR) & 16, 0);
        advance(d, 1);
        check("SCI BREAK : OR prime sur FE et PE", r(d, SSR) & 0x74, 0x14);
    }
    {
        Fresh f; auto& d = f.d;
        start(d, 0x300);     // synchrone, horloge du maître arrêtée à vide
        check("SCI synchrone : pas de préambule", r(d, SSR) & 3, 3);
        w(d, STX, 0xA1);
        advance(d, 27);
        check("SCI synchrone : TDRE attend le bit 1", r(d, SSR) & 2, 0);
        advance(d, 1);
        check("SCI synchrone : milieu du bit 1", r(d, SSR) & 2, 2);
        w(d, STX, 0x42);
        advance(d, 52);
        check("SCI synchrone : premier mot", r(d, STX), 0xA1);
        advance(d, 64);
        check("SCI synchrone : huit coups sans pause", r(d, STX), 0x42);
        check("SCI synchrone : pas de FE, PE ou IDLE", r(d, SSR) & 0x68, 0);
    }
    {
        Fresh f; auto& d = f.d;
        d.core().sciLoopback = true;
        w(d, SCCR, 0xC000); w(d, SCR, 0x302); w(d, PCC, 3);
        w(d, STX, 0x36);
        advance(d, 2048);
        check("SCI externe : attente du front", r(d, SSR) & 7, 0);
        w(d, SCCR, 0);
        advance(d, 1280);
        check("SCI interne : STX retenu", r(d, STX), 0x36);
    }
}

void testSciIdleLine() {
    using namespace sci;
    Fresh f; Dsp56001& d = f.d;
    load(d, {enc::jmp(0x40)});
    load(d, {enc::rupd(0x18 | 1), enc::NOP}, 0x1a);       // vecteur IDLE : move (r1)+
    load(d, {enc::jmp(0x40)}, 0x40);
    w(d, IPR, 0xc000);
    w(d, SCCR, 0);
    w(d, SCR, 0x0502);                                   // ILIE, RE, 10 bits
    w(d, PCC, 0x001);                                    // RXD seule
    d.setReg(SR, 0x0000);
    d.runUntil(d.cycles() + 5000);
    check("SCI repos : IDLE", (d.peek(Dsp56001::X, SSR) >> 3) & 1, 1);
    check("SCI repos : rien de reçu", (d.peek(Dsp56001::X, SSR) >> 2) & 1, 0);
    check("SCI repos : une interruption IDLE", d.reg(DSP_REG_R1), 1);
    // Fig. 11-33 : SRIINT précède la validation ILIE.
    w(d, PCC, 0); w(d, SCR, 0x0146); w(d, PCC, 1);
    d.runUntil(d.cycles() + 1200);
    check("SCI repos : réveil sur onze uns", r(d, SCR) & 64, 0);
    check("SCI repos : ILIE masqué", d.reg(DSP_REG_R1), 1);
    w(d, SCR, 0x0506);
    d.runUntil(d.cycles() + 2000);
    check("SCI repos : demande latente reconnue", d.reg(DSP_REG_R1), 2);
    w(d, SCR, 0x0106); w(d, SCR, 0x0506);
    d.runUntil(d.cycles() + 2000);
    check("SCI repos : aucun second vecteur", d.reg(DSP_REG_R1), 2);
}

// États hostiles (relecture du 2026-12-04) : sources d'interruption hors domaine, horloge
// du DSP très en avance dans un état de machine, repère du DS1287 forgé.
void testHostileStates() {
    {
        Dsp56001 d;
        d.skipBootstrap();
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); d.serialize(ar); }
        auto load = [](const std::vector<uint8_t>& b) {
            Dsp56001 z;
            StateArchive ar = StateArchive::loader(b.data(), b.size());
            z.serialize(ar);
            return ar.ok();
        };
        check("état DSP : relu", load(blob), 1);
        // Depuis la fin : cycles (8), 5 octets d'état, accès externe (2), cur_inst (4),
        // cur_inst_len (4), pipeline AGU (4 + 4 + 2), front (4), niveaux (12), masque (4).
        std::vector<uint8_t> bad = blob;
        const std::size_t enableAt = bad.size() - 57;
        uint32_t en; std::memcpy(&en, bad.data() + enableAt, 4);
        en |= 1u << 20;
        std::memcpy(bad.data() + enableAt, &en, 4);
        check("état DSP : source d'interruption hors domaine refusée", load(bad), 0);
    }
    {
        Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
        m.hardReset();
        m.runFrame();
        std::size_t busAt = 0;
        m.stateProbe = [&](StateArchive& ar, const char* who) {
            if (!ar.loading() && !std::strcmp(who, "falcon-bus")) busAt = ar.saveSize();
        };
        std::vector<uint8_t> st;
        check("état Falcon : sauvé", m.saveState(st), 1);
        m.stateProbe = nullptr;
        constexpr std::size_t kHdr = 22 + Machine::kSessionCfgSize + 4 * Machine::kAcsiTargets + 4;
        check("état Falcon : section trouvée", busAt > kHdr + 8 && busAt <= st.size(), 1);
        if (busAt > kHdr + 8 && busAt <= st.size()) {
            uint64_t cyc; std::memcpy(&cyc, st.data() + busAt - 8, 8);   // dernier champ du DSP
            cyc += uint64_t(1) << 30;
            std::memcpy(st.data() + busAt - 8, &cyc, 8);
            const uint32_t crc = neost::crc32(st.data() + kHdr, st.size() - kHdr);
            std::memcpy(st.data() + kHdr - 4, &crc, 4);
            check("état Falcon : DSP 2^30 cycles en avance refusé", m.loadState(st.data(), st.size()), 0);
        }
    }
    {
        FalconNvram n;
        std::vector<uint8_t> blob;
        { StateArchive ar = StateArchive::saver(blob); n.serialize(ar); }
        std::vector<uint8_t> bad = blob;
        const int64_t far = INT64_MIN;
        std::memcpy(bad.data() + bad.size() - 20, &far, 8);            // lastSecond_
        FalconNvram z;
        StateArchive ar = StateArchive::loader(bad.data(), bad.size());
        z.serialize(ar);
        check("état DS1287 : repère de seconde forgé refusé", ar.ok(), 0);
    }
}

// Port hôte du Falcon vu du 68030 (Cpu68k : DSACK_8, kDspHostBusCycle) : chaque octet est
// un cycle de bus de 5 horloges ([B] MC68030 UM § 7.2.1 et § 7.2.8, schéma rév. A feuilles
// 11 et 13 ; [F] deux attentes depuis le 2026-12-10, quand MOVE a pris le tableau du 68030),
// la table de Moira en compte déjà 2 par opérande. Le DSP est rattrapé à la fin du cycle de
// CHAQUE octet, pas au début de l'instruction : TXL d'un `move.l` arrive 20 horloges après le
// début de l'instruction, l'octet seul d'un `tst.b` 5.
// Les mêmes instructions vers la RAM servent d'étalon (Moira y compte la seule table). CPU à
// 8 MHz ($FF8007 bit 0 à 0 au reset) : une horloge = une unité du Scheduler. Les dates
// sont relevées par le rappel Bus::dspSync, celui qui amène le DSP à l'accès.
void testFalconHostBusCycles() {
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x0000); word(0x8000); word(0x00E0); word(0x0030);   // SSP = $8000, PC = $E00030
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2700);                                // move #$2700,sr
    word(0x4A38); word(0x1000);                                // tst.b $1000.w
    word(0x21C0); word(0x1004);                                // move.l d0,$1004.w
    word(0x31C0); word(0x1008);                                // move.w d0,$1008.w
    word(0x4A38); word(0xA202);                                // tst.b $ffffa202.w (ISR)
    word(0x21C0); word(0xA204);                                // move.l d0,$ffffa204.w
    word(0x31C0); word(0xA206);                                // move.w d0,$ffffa206.w
    word(0x60FE);                                              // bra *
    Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
    m.bus.rom = rom; m.bus.romBase = 0xE00000;
    m.reset();                                                 // vecteurs relus : PC = $E00030
    m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xEF);  // IOA4 = 0 : DSP libéré
    m.stepInstruction();                                       // move #$2700,sr
    std::vector<int64_t> syncs;
    auto sync = m.bus.dspSync;
    m.bus.dspSync = [&] { syncs.push_back(m.sched.liveNow()); sync(); };
    int64_t t[7];
    for (int i = 0; i < 7; ++i) {
        t[i] = m.sched.now();
        if (i < 6) m.stepInstruction();
    }
    m.bus.dspSync = sync;
    check("hôte 68030 : PC au bout du programme", m.cpu.pc() & 0xFFFFFF, 0xE0004C);
    check("hôte 68030 : CPU à 8 MHz au reset", m.bus.falconBusControl() & 1, 0);
    // Référence : la même instruction vers la ST-RAM, dont le cycle dure 4 horloges à 8 MHz
    // (NeostMoira::bus030Cycle) : octet +2, mot +2, mot long (deux cycles) +6 sur la table.
    check("hôte 68030 : octet du port, 5 horloges (+3 sur la table, RAM +2)", uint64_t((t[4] - t[3]) - (t[1] - t[0])), 1);
    check("hôte 68030 : mot long, 4 octets × 5 horloges (+18, RAM +6)", uint64_t((t[5] - t[4]) - (t[2] - t[1])), 12);
    check("hôte 68030 : mot, 2 octets × 5 horloges (+8, RAM +2)", uint64_t((t[6] - t[5]) - (t[3] - t[2])), 6);
    // Une synchronisation par octet, datée à la fin de son cycle depuis le début de
    // l'instruction. Les deux mots d'instruction lus en ROM coûtent d'abord une horloge chacun au-delà de la
    // table (4 au lieu de 3) : ISR +5 ; $A204, TXH, TXM, TXL +5, +10, +15, +20 ; TXM, TXL +5, +10.
    const int64_t want[] = { t[3] + 5, t[4] + 5, t[4] + 10, t[4] + 15, t[4] + 20, t[5] + 5, t[5] + 10 };
    check("hôte 68030 : un rattrapage du DSP par octet", syncs.size(), 7);
    for (std::size_t i = 0; i < 7 && i < syncs.size(); ++i)
        check("hôte 68030 : DSP rattrapé à la fin du cycle de l'octet", uint64_t(syncs[i]), uint64_t(want[i]));
}

// Ordre d'acquittement du niveau 6 sur le Falcon : le MFP (IEI à la masse, R146) passe
// avant le DSP, qui ne reçoit HACK que par IEO du MFP via U44 ([B] SG C303062-001 schéma
// rév. L f. 3, 13, 14 ; [B] MC68901 § 2.1.4.3-2.1.4.4). Chaque traitant écrit sa marque.
void testFalconLevel6Order() {
    std::vector<uint8_t> rom(512 * 1024, 0xFF);
    std::size_t at = 0;
    auto word = [&](uint16_t v) { rom[at++] = uint8_t(v >> 8); rom[at++] = uint8_t(v); };
    word(0x0000); word(0x8000); word(0x00E0); word(0x0030);   // SSP = $8000, PC = $E00030
    while (at < 0x30) word(0);
    word(0x46FC); word(0x2000);                                // move #$2000,sr
    word(0x60FE);                                              // bra *
    auto put16 = [](Machine& m, uint32_t a, uint16_t v) { m.bus.ram[a] = uint8_t(v >> 8); m.bus.ram[a + 1] = uint8_t(v); };
    auto put32 = [&](Machine& m, uint32_t a, uint32_t v) { put16(m, a, uint16_t(v >> 16)); put16(m, a + 2, uint16_t(v)); };
    for (int mfpToo = 0; mfpToo < 2; ++mfpToo) {
        Machine m(1u << 20, CpuCore::Moira, MachineType::Falcon);
        m.bus.rom = rom; m.bus.romBase = 0xE00000;
        m.reset();
        // Traitants : MFP (vecteur $40, GPIP0) → move.w #$AAAA,$1100.w ; DSP (IVR = $C0) →
        // move.w #$BBBB,$1100.w ; puis bra *.
        put32(m, 0x100, 0x2000); put32(m, 0x300, 0x2100);
        const uint16_t hm[] = { 0x31FC, 0xAAAA, 0x1100, 0x60FE }, hd[] = { 0x31FC, 0xBBBB, 0x1100, 0x60FE };
        for (int i = 0; i < 4; ++i) { put16(m, 0x2000 + 2 * i, hm[i]); put16(m, 0x2100 + 2 * i, hd[i]); }
        m.bus.write8(0xFF8800, 7); m.bus.write8(0xFF8802, 0xC0); m.bus.write8(0xFF8800, 14); m.bus.write8(0xFF8802, 0xEF);  // IOA4 = 0 : DSP libéré
        m.bus.write8(0xFFA203, 0xC0);                              // IVR
        m.bus.write8(0xFFA200, 0x02);                              // ICR : TREQ → HREQ
        if (mfpToo) {
            m.bus.write8(0xFFFA17, 0x40);                          // VR $40, fin auto
            m.bus.write8(0xFFFA03, 0x00);                          // AER : front descendant
            m.bus.write8(0xFFFA09, 0x01); m.bus.write8(0xFFFA15, 0x01);   // IERB, IMRB : GPIP0
            m.mfp.setBusyLine(true);                               // BUSY → I0 bas : IPRB bit 0
        }
        m.cpu.updateIpl();
        check("niveau 6 : HREQ assertée", m.dsp.hreq(), 1);
        for (int i = 0; i < 6; ++i) m.stepInstruction();
        const uint16_t mark = uint16_t(m.bus.ram[0x1100] << 8 | m.bus.ram[0x1101]);
        if (mfpToo) check("niveau 6 : le MFP passe avant le DSP", mark, 0xAAAA);
        else        check("niveau 6 : sans demande du MFP, le DSP rend IVR", mark, 0xBBBB);
    }
}

int testDsp56001() {
    g_failures = 0;
    testAluExamples();
    testDivProgram();
    testNormLua();
    testLimiter();
    testAgu();
    testLoops();
    testControl();
    testTimings();
    testInterrupts();
    testResetAndBootstrap();
    testHostPort();
    testHostControl();
    testSsi();
    testSsiErrors();
    testSsiPccAndClock();
    testRoms();
    testDisasm();
    testSerialize();
    testSpinSkip();
    testFalconWiring();
    testFalconHostBusCycles();
    testFalconLevel6Order();
    testFalconSsiOrder();
    testSciRegisters();
    testSciTimer();
    testSciTransfer();
    testSciFrames();
    testSciIdleLine();
    testBcr();
    testHostileStates();
    return g_failures;
}
