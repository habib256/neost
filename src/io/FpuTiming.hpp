// =============================================================================
//  FpuTiming.hpp — durée des instructions du MC68881 et du MC68882 vus par un 68030 (TT, Falcon).
//
//  [B] MC68881/MC68882 User's Manual, 1re éd. 1987 (sha256 4d3f9029…), § 8 : tables 8-1 (adresses), 8-2 (68881),
//      8-3 (68882 : tête H, queue T, total), 8-6 (FMOVEM), 8-7 (conditions), 8-8 (FSAVE), 8-13 à 8-15 (opérandes nuls,
//      infinis, NAN), 8-18 (arrondi), 8-19 (exceptions), 8-25 (recouvrement du 68881).
//  [A] rapporté : exxos, GEMBench 6 « Float Math », jeu FALCON30 (tools/run_gembench.py). La boucle passe vite en
//      opérandes nuls et infinis : ces tables lui donnent 321 horloges par tour, le Falcon en fait 305.
//  [F] Les écarts de 2 horloges selon le signe sont ignorés (valeur de l'opérande positif), comme les durées propres aux
//      conversions fautives. Les réductions d'argument des fonctions trigonométriques au-delà de ±9 le sont aussi.
// =============================================================================
#pragma once

#include <cstdint>

namespace fpu_timing {

enum class Kind : uint8_t { Normal, Unnormal, Zero, Infinity, Nan };

inline Kind kindOf(uint16_t signExp, uint64_t mantissa) {
    if ((signExp & 0x7FFF) == 0x7FFF) return mantissa << 1 ? Kind::Nan : Kind::Infinity;
    if (!mantissa) return Kind::Zero;
    return mantissa >> 63 ? Kind::Normal : Kind::Unnormal;
}

// head : part exécutable sous la queue de l'instruction FP précédente ; tail : part pendant laquelle le CPU est libre.
struct Cost { int head = 0, tail = 0, total = 0; };

// Opérande source de l'instruction : registre FP, puis formats mémoire dans l'ordre des colonnes des tables.
enum class Source : uint8_t { Register, Integer, Single, Double, Extended, Packed };

inline Source sourceOf(uint16_t ext) {
    if (!(ext & 0x4000)) return Source::Register;
    switch ((ext >> 10) & 7) {
        case 1: return Source::Single;
        case 2: return Source::Extended;
        case 3: case 7: return Source::Packed;
        case 5: return Source::Double;
        default: return Source::Integer;                 // .L, .W, .B
    }
}

namespace detail {

struct Op { int16_t total; bool dyadic; int8_t zero, infinity; };

// Colonne « FPn to FPm » de la table 8-3, puis calcul (arrondi compris) d'une source nulle ou infinie, table 8-15.
inline Op opOf(uint16_t ext) {
    switch (ext & 0x7F) {
        case 0x01: return {  58, false,  6, 60 };        // FINT
        case 0x02: return { 690, false,  6,  6 };        // FSINH
        case 0x03: return {  58, false,  6, 60 };        // FINTRZ
        case 0x04: return { 110, false,  6,  6 };        // FSQRT
        case 0x06: return { 574, false,  6,  6 };        // FLOGNP1
        case 0x08: return { 548, false,  6,  6 };        // FETOXM1
        case 0x09: return { 664, false,  6,  8 };        // FTANH
        case 0x0A: return { 406, false,  6, 12 };        // FATAN
        case 0x0C: return { 584, false,  6, 20 };        // FASIN
        case 0x0D: return { 696, false,  6, 20 };        // FATANH
        case 0x0E: return { 394, false,  6, 20 };        // FSIN
        case 0x0F: return { 476, false,  6, 20 };        // FTAN
        case 0x10: return { 500, false,  8,  6 };        // FETOX
        case 0x11: return { 570, false,  8,  6 };        // FTWOTOX
        case 0x12: return { 570, false,  8,  6 };        // FTENTOX
        case 0x14: return { 528, false, 22,  6 };        // FLOGN
        case 0x15: return { 584, false, 22,  6 };        // FLOG10
        case 0x16: return { 584, false, 22,  6 };        // FLOG2
        case 0x18: return {  38, false, 10,  8 };        // FABS
        case 0x19: return { 610, false,  8,  8 };        // FCOSH
        case 0x1A: return {  38, false, 10,  8 };        // FNEG
        case 0x1C: return { 628, false, 12, 20 };        // FACOS
        case 0x1D: return { 394, false,  8, 20 };        // FCOS
        case 0x1E: return {  48, false,  6, 20 };        // FGETEXP
        case 0x1F: return {  34, false,  6, 20 };        // FGETMAN
        case 0x20: return { 108, true, 0, 0 };           // FDIV
        case 0x21: return {  75, true, 0, 0 };           // FMOD
        case 0x22: return {  56, true, 0, 0 };           // FADD
        case 0x23: return {  76, true, 0, 0 };           // FMUL
        case 0x24: return {  74, true, 0, 0 };           // FSGLDIV
        case 0x25: return { 105, true, 0, 0 };           // FREM
        case 0x26: return {  46, true, 0, 0 };           // FSCALE
        case 0x27: return {  64, true, 0, 0 };           // FSGLMUL
        case 0x28: return {  56, true, 0, 0 };           // FSUB
        case 0x38: return {  38, true, 0, 0 };           // FCMP
        case 0x3A: return {  36, false, 8, 8 };          // FTST
        default:
            if ((ext & 0x78) == 0x30) return { 454, false, 20, 26 };   // FSINCOS
            return { 0, false, 0, 0 };
    }
}

// Table 8-14 : calcul et arrondi d'une opération à deux opérandes dont l'un au moins est nul ou infini.
inline int dyadicSpecial(uint16_t ext, Kind src, Kind dst) {
    const bool sz = src == Kind::Zero, si = src == Kind::Infinity, dz = dst == Kind::Zero, di = dst == Kind::Infinity;
    switch (ext & 0x7F) {
        case 0x20: case 0x24:                            // FDIV, FSGLDIV
            return (sz && !di) || (si && di) ? 20 : 6;
        case 0x23: case 0x27:                            // FMUL, FSGLMUL
            return (sz && di) || (si && dz) ? 20 : 6;
        case 0x21: case 0x25:                            // FMOD, FREM
            return sz || di ? 20 : 12;
        case 0x26:                                       // FSCALE
            return si ? 20 : sz && !dz && !di ? 12 : 6;
        case 0x22:                                       // FADD
            return si || di || (sz && dz) ? 6 : 8;
        case 0x28:                                       // FSUB
            return si ? (di ? 20 : 8) : di ? 6 : sz && dz ? 26 : dz ? 10 : 8;
        default:                                         // FCMP
            return si && !di ? 8 : dz && !sz ? 8 : 6;
    }
}

// Table 8-13, source FPm : écart au cas de deux nombres normalisés. Les colonnes mémoire donnent les mêmes à 4 près.
inline int conversionExtra(Kind src, Kind dst) {
    static constexpr int kSource[5] = { 0, 16, 2, 2, 4 };
    static constexpr int kDestination[5] = { 0, 12, 6, 4, 6 };
    return kSource[int(src)] + kDestination[int(dst)];
}

} // namespace detail

// Instructions arithmétiques, FMOVE vers FPn et FMOVECR (classes 000 et 010).
inline Cost arithmetic(uint16_t ext, bool mc68882, Kind src, Kind dst, bool conflict, bool extendedPrecision) {
    using namespace detail;
    const Source from = sourceOf(ext);
    if ((ext & 0xFC00) == 0x5C00) return mc68882 ? Cost{ 10, 0, 32 } : Cost{ 0, 26, 29 };
    static constexpr int kHead[6] = { 17, 21, 30, 36, 42, 13 };
    static constexpr int kFixed[6] = { 21, 40, 31, 37, 43, 82 };           // total - queue, table 8-3
    static constexpr int kSource882[6] = { 0, 30, 13, 19, 25, 855 };       // colonne - « FPn to FPm »
    static constexpr int kSource881[6] = { 0, 27, 19, 25, 23, 837 };
    static constexpr int kFixed881[6] = { 3, 22, 22, 28, 34, 34 };         // table 8-25
    const int f = int(from);
    if (!(ext & 0x7F)) {                                 // FMOVE vers FPn
        if (!mc68882) return { 0, 33 + kSource881[f] - kFixed881[f], 33 + kSource881[f] };
        static constexpr Cost kMove[6] = { { 21, 0, 21 }, { 21, 8, 48 }, { 34, 0, 34 }, { 40, 0, 40 }, { 46, 0, 46 }, { 13, 809, 891 } };
        static constexpr Cost kConflict[6] = { { 10, 0, 21 }, { 21, 8, 48 }, { 28, 6, 34 }, { 34, 6, 40 }, { 40, 6, 46 }, { 13, 809, 891 } };
        // § 8.5.2.6 : en simple ou double précision, FMOVE entre registres ne recouvre rien.
        return conflict || !extendedPrecision ? kConflict[f] : kMove[f];
    }
    const Op op = opOf(ext);
    if (!op.total) return {};
    const int base881 = op.total - (op.dyadic ? 5 : 3);
    const int normal = base881 - 25;                     // 11 d'interface, 14 de conversion, reste : calcul et arrondi
    int extra = conversionExtra(src, op.dyadic ? dst : Kind::Normal);
    const bool nan = src == Kind::Nan || (op.dyadic && dst == Kind::Nan);
    const auto special = [](Kind k) { return k == Kind::Zero || k == Kind::Infinity; };
    if (nan) extra += ((ext & 0x7F) == 0x3A ? 8 : (ext & 0x7F) == 0x38 ? 30 : 28) - normal;
    else if (op.dyadic && (special(src) || special(dst))) extra += dyadicSpecial(ext, src, dst) - normal;
    else if (!op.dyadic && src == Kind::Zero) extra += op.zero - normal;
    else if (!op.dyadic && src == Kind::Infinity) extra += op.infinity - normal;
    else if (!extendedPrecision && (ext & 0x7F) != 0x38 && (ext & 0x7F) != 0x3A) extra += 18;   // table 8-18
    const int dyadicMemory = op.dyadic && from != Source::Register;
    if (mc68882) {
        const int total = op.total + kSource882[f] + (dyadicMemory ? (from == Source::Integer ? 8 : from == Source::Packed ? -2 : 0) : 0) + extra;
        return { kHead[f], total > kFixed[f] ? total - kFixed[f] : 0, total };
    }
    const int total = base881 + kSource881[f] + (dyadicMemory && from != Source::Packed ? 2 : 0) + extra;
    return { 0, total - kFixed881[f], total };
}

// FMOVE FPm vers la mémoire ou un registre de données (classe 011).
inline Cost store(uint16_t ext, bool mc68882, bool conflict) {
    const int f = int(sourceOf(uint16_t(ext | 0x4000)));
    static constexpr int kTotal882[6] = { 0, 110, 38, 44, 50, 2006 }, kTotal881[6] = { 0, 100, 80, 86, 72, 2002 };
    if (!mc68882) return { 0, 0, kTotal881[f] };
    const bool concurrent = !conflict && f >= int(Source::Single) && f <= int(Source::Extended);
    return { concurrent ? kTotal882[f] : 0, 0, kTotal882[f] };
}

// Tables 8-6 et 8-7, colonne « Cache Case » ; 8-8 pour FSAVE et FRESTORE (trame nulle ou de repos).
inline Cost moveMultiple(uint16_t ext, bool mc68882, int registers) {
    const bool data = ext & 0x4000, toMemory = ext & 0x2000;
    int total = !data ? 27 + 6 * registers : toMemory ? 37 + 25 * registers : 35 + 31 * registers;
    if (data && (ext & 0x0800)) total += 14;             // liste dans un registre Dn
    return { 6, 0, total + (mc68882 ? 2 : 0) };
}
inline Cost conditional(bool taken) { return { 6, 0, taken ? 20 : 18 }; }
inline Cost frame(bool save, bool mc68882, bool null) {
    if (null) return { save ? 1 : 4, 0, save ? 16 : 21 };
    return save ? Cost{ 1, 0, mc68882 ? 100 : 52 } : Cost{ 4, 0, mc68882 ? 105 : 57 };
}

// Table 8-1, colonne « Cache Case » ; les formats complets indexés comptent leur base seule. [F]
inline int effectiveAddress(int mode, int reg) {
    switch (mode) {
        case 2: case 5: return 2;
        case 3: case 4: return 6;
        case 6: return 4;
        case 7: return reg == 0 || reg == 2 ? 2 : reg == 4 ? 0 : 4;
        default: return 0;
    }
}

// Recouvrement (§ 8.2 et 8.5.1.3). Le processeur repart quand il ne reste que la queue ; l'instruction FP suivante
// peut avancer sous cette queue de sa tête au plus. Une instruction à tête entière n'attend pas la précédente.
struct Timeline {
    int64_t busyUntil = 0;                               // horloge à laquelle le coprocesseur finit
    int64_t issue(int64_t now, const Cost& c) {          // rend l'horloge à laquelle le processeur repart
        const int64_t end = now + c.total > busyUntil + c.total - c.head ? now + c.total : busyUntil + c.total - c.head;
        const int64_t release = c.head >= c.total ? now + c.total : end - c.tail > now ? end - c.tail : now;
        if (end > busyUntil) busyUntil = end;
        return release;
    }
};

} // namespace fpu_timing
