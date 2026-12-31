// Recouvrement entre instructions du 68030, cache d'instructions actif.
//
// [B] MC68030 User's Manual, 3e éd. (extern/datasheets/MC68030_UM_3ed_1990.pdf, sha256 ec2a2e6c…) : § 11.3.4, le début
// (« head ») d'une instruction s'exécute pendant la fin (« tail ») de la précédente, et le gain vaut le plus petit des deux ;
// § 11.5 règle 3a, les attentes d'une écriture s'ajoutent à sa queue ; tableaux § 11.6.1 à 11.6.16, p. 11-26 à 11-49.
// Moira additionne les durées de la colonne « I-Cache Case » : le gain se retire après coup (Cpu68k.cpp, overlap030).
// Seules les écritures laissent une queue à la fin d'une instruction. MOVEM vers la mémoire en est exclu [F] : la note de
// la p. 11-39 retire déjà deux horloges de sa dernière attente et lui donne une queue plus longue que l'écriture ; l'y
// compter rend l'essai RAM de GEMBench 4 % trop court sur Falcon, contre 1,5 %.
// MOVE de mémoire à mémoire : sa queue ne sert que devant une instruction qui ne lit pas la mémoire (loads).
// Devant une lecture, aucun gain [A rapporté] : DSPBench 3.0b lit 2,758 Mo/s du DSP vers la ST-RAM sur un Falcon (seize
// MOVE.W (A4),(A0)+ par tour) ; NeoST donne 2,73 sans ce gain, 2,98 avec : la lecture attend que l'écriture libère le bus.
// Devant un registre ou un branchement, le bus ne manque pas et la règle 3a vaut [B]. [A] Confirmé par la durée du plasma
// circulaire d'Enraged sur un Falcon (vidéo citée dans Videl.cpp) : deux trames par image, trois sans ce gain.
// Format complet de l'extension : compté comme le bref [F].
#pragma once

#include <cstdint>

namespace overlap030 {

enum Ea { DN, AN, AI, PI, PD, DI, IX, AW, AL, DIPC, IXPC, IM, BAD };
inline Ea ea(unsigned mode, unsigned reg) { return mode < 7 ? Ea(mode) : reg < 5 ? Ea(7 + reg) : BAD; }
inline Ea src(uint16_t op) { return ea(op >> 3 & 7, op & 7); }

// § 11.6.1 fea, 11.6.3 cea (« + op head » mis à part), 11.6.2 fiea.
inline int fea(Ea e, bool l) {
    static constexpr int8_t h[] = {0, 0, 1, 0, 2, 2, 4, 2, 1, 2, 4, 2, 0};
    return e == IM && l ? 4 : h[e];
}
inline int cea(Ea e, int opHead) {
    static constexpr int8_t h[] = {0, 0, 2, 0, 2, 2, 4, 2, 4, 2, 4, 0, 0};
    return h[e] + (e == PI ? 0 : opHead);
}
inline int fiea(Ea e, bool l, int opHead) {
    static constexpr int8_t w[] = {2, 2, 1, 2, 2, 2, 6, 4, 3, 2, 6, 6, 0};
    static constexpr int8_t x[] = {4, 4, 1, 4, 2, 4, 8, 6, 5, 4, 8, 8, 0};
    return (l ? x : w)[e] + (e <= AN || e == IM ? opHead : 0);
}
inline int jea(Ea e) { return e == DI || e == DIPC ? 4 : e == IX || e == IXPC ? 6 : 2; }

inline bool taken(unsigned cc, unsigned ccr) {
    const bool c = ccr & 1, v = ccr & 2, z = ccr & 4, n = ccr & 8;
    bool r = true;
    switch (cc >> 1) {
    case 0: r = true; break;            case 1: r = !c && !z; break;
    case 2: r = !c; break;              case 3: r = !z; break;
    case 4: r = !v; break;              case 5: r = !n; break;
    case 6: r = n == v; break;          default: r = n == v && !z; break;
    }
    return r != bool(cc & 1);
}

// Tête de l'instruction `op` : horloges qu'elle peut exécuter pendant la fin de la précédente.
inline int head(uint16_t op, unsigned ccr) {
    const Ea e = src(op);
    const bool reg = e <= AN;
    const unsigned sz = op >> 6 & 3;
    switch (op >> 12) {
    case 0x0:
        if ((op & 0x0138) == 0x0108) return op & 0x80 ? 4 : 2;                      // MOVEP
        if (op & 0x0100) return reg ? (sz ? 6 : 4) : fea(e, false);                 // bit, numéro dans Dn
        if ((op & 0x0F00) == 0x0800) return reg ? (sz ? 6 : 4) : fiea(e, false, 0); // bit, numéro immédiat
        if (sz == 3) return 0;                                                      // CHK2, CMP2, CAS
        return e == IM ? 4 : fiea(e, sz == 2, 2);
    case 0x1: case 0x2: case 0x3: {
        if (!reg) return fea(e, op >> 12 == 2);
        const Ea d = ea(op >> 6 & 7, op >> 9 & 7);
        return d <= AN || d == DI || d == AW ? 2 : d == IX ? 4 : 0;
    }
    case 0x4:
        if ((op & 0x01C0) == 0x01C0) return e == DN ? 4 : cea(e, 2);                // EXTB, LEA
        if (op & 0x0100) return 0;                                                  // CHK
        if (op == 0x4E75) return 1;                                                 // RTS
        if ((op & 0xFFF0) == 0x4E60) return 4;                                      // MOVE USP
        if ((op & 0xFFC0) == 0x4EC0) return jea(e) + 4;                             // JMP
        if ((op & 0xFFC0) == 0x4E80) return jea(e);                                 // JSR
        if ((op & 0xFB80) == 0x4880) return e == DN ? 4 : cea(e, 0) + 2;            // EXT, MOVEM
        if ((op & 0xFFC0) == 0x4840) return e == DN ? 4 : cea(e, 0);                // SWAP, PEA
        if ((op & 0xFF80) == 0x4C00) return fiea(e, false, 2);                      // MULx.L, DIVx.L
        if ((op & 0xFFC0) == 0x40C0 || (op & 0xFFC0) == 0x42C0) return 2;           // MOVE SR ou CCR
        if ((op & 0xFF00) == 0x4200) return reg ? 2 : cea(e, 0);                    // CLR
        if ((op & 0xF900) == 0x4000 && sz != 3) return reg ? 2 : fea(e, false);     // NEGX, NEG, NOT
        if ((op & 0xFF00) == 0x4A00 && sz != 3) return reg ? 0 : fea(e, sz == 2);   // TST
        return 0;
    case 0x5:
        if (sz == 3) return e == AN ? 6 : e == DN ? 4 : e == IM || e == DIPC || e == IXPC ? 4 : cea(e, 0);
        return reg ? 2 : fea(e, false);
    case 0x6:
        if ((op & 0xFF00) == 0x6100) return 2;
        return taken(op >> 8 & 15, ccr) || !(op & 0xFF) || (op & 0xFF) == 0xFF ? 6 : 4;
    case 0x7: return 2;
    case 0x8: case 0x9: case 0xB: case 0xC: case 0xD: {
        const unsigned g = op >> 12, om = op >> 6 & 7;
        if (om == 3 || om == 7) {
            if (!reg) return fea(e, om == 7 && (g == 9 || g == 0xB || g == 0xD));
            return g == 0xB || (om == 3 && (g == 9 || g == 0xD)) ? 4 : 2;
        }
        if (om < 3) return reg ? 2 : fea(e, om == 2);
        if (!reg) return fea(e, false);
        if (g == 0xB) return e == DN ? 2 : 0;                                       // EOR, CMPM
        if (g == 0xC && (om == 5 || (om == 6 && e == AN))) return 4;                // EXG
        if (om == 4 && (g == 8 || g == 0xC)) return e == DN ? 0 : 2;                // SBCD, ABCD
        return 2;                                                                   // ADDX, SUBX
    }
    case 0xE:
        if (sz == 3) return op & 0x0800 ? 6 : fea(e, false);                        // champs de bits, mémoire
        switch (op >> 3 & 3) {
        case 0: return op & 0x100 ? (op & 0x20 ? 4 : 2) : (op & 0x20 ? 6 : 4);      // ASx
        case 2: return 10;                                                          // ROXx
        default: return op & 0x20 ? 6 : 4;                                          // LSx, ROx
        }
    default: return 0;
    }
}

// Queue laissée par l'écriture d'une opérande, sans attente ; -1 : l'instruction ne finit pas sur une écriture.
inline int tail(uint16_t op) {
    const Ea e = src(op);
    const bool reg = e <= AN;
    const unsigned sz = op >> 6 & 3;
    switch (op >> 12) {
    case 0x0:
        if (reg || e == IM) return -1;
        if (op & 0x0100 || (op & 0x0F00) == 0x0800) return sz ? 0 : -1;             // BCHG, BCLR, BSET
        return sz == 3 || (op & 0x0F00) == 0x0C00 ? -1 : 1;
    case 0x1: case 0x2: case 0x3: {
        const Ea d = ea(op >> 6 & 7, op >> 9 & 7);
        if (d <= AN) return -1;                                                     // mémoire → mémoire : cf. moveMemToMem
        return e == IM ? 0 : d == AI || d == PI ? 1 : d == PD ? 2 : 0;
    }
    case 0x4:
        if ((op & 0xFFC0) == 0x4E80 || (op & 0xFFF8) == 0x4E50) return 0;           // JSR, LINK
        if (reg) return -1;
        if ((op & 0xFFC0) == 0x4840) return 2;                                      // PEA
        if ((op & 0xFF80) == 0x4880) return -1;                                     // MOVEM : voir l'en-tête
        if ((op & 0xFFC0) == 0x40C0 || (op & 0xFFC0) == 0x42C0) return 0;
        return (op & 0xF900) == 0x4000 && sz != 3 ? 1 : -1;                         // NEGX, CLR, NEG, NOT
    case 0x5: return reg || e > AL ? -1 : 1;
    case 0x6: return (op & 0xFF00) == 0x6100 ? 0 : -1;                              // BSR
    case 0x8: case 0x9: case 0xB: case 0xC: case 0xD: {
        const unsigned om = op >> 6 & 7;
        if (om < 4 || om == 7) return -1;
        return reg ? (e == AN && op >> 12 != 0xB && !(op >> 12 == 0xC && om != 4) ? 1 : -1) : 1;
    }
    case 0xE: return sz == 3 && !(op & 0x0800) ? 0 : -1;
    default: return -1;
    }
}

// MOVE dont la source et la destination sont en mémoire.
inline bool moveMemToMem(uint16_t op) {
    const unsigned g = op >> 12;
    const Ea e = src(op);
    return g >= 1 && g <= 3 && e > AN && e != IM && ea(op >> 6 & 7, op >> 9 & 7) > AN;
}

// L'instruction commence par lire une opérande en mémoire : elle a besoin du bus, ou du cache, dès son début.
inline bool loads(uint16_t op) {
    const Ea e = src(op);
    const bool mem = e > AN && e != IM;
    const unsigned sz = op >> 6 & 3;
    switch (op >> 12) {
    case 0x4:
        if (op == 0x4E73 || op == 0x4E74 || op == 0x4E75 || op == 0x4E77 || (op & 0xFFF8) == 0x4E58) return true; // retours, UNLK
        if ((op & 0xFF80) == 0x4E80 || (op & 0x01C0) == 0x01C0) return false;       // JSR, JMP, LEA
        if ((op & 0xFFC0) == 0x4840 || (op & 0xFF80) == 0x4880) return false;       // PEA, MOVEM vers la mémoire
        if ((op & 0xFFC0) == 0x40C0 || (op & 0xFF00) == 0x4200) return false;       // MOVE de SR, CLR et MOVE de CCR
        return mem;
    case 0x5: return mem && sz != 3;                                                // Scc écrit, DBcc ne lit pas
    case 0x6: case 0x7: return false;
    case 0xB: return mem || ((op & 0x0138) == 0x0108 && sz != 3);                   // CMPM
    case 0x8: case 0x9: case 0xC: case 0xD:
        return mem || ((op & 0x0138) == 0x0108 && sz != 3 && (op >> 12 != 0xC || sz == 0)); // -(An),-(An) ; EXG exclu
    case 0xE: return mem;
    case 0xA: case 0xF: return true;
    default: return mem;
    }
}

// Horloges d'une instruction de registres que sa tête couvre en entier, 0 sinon ([B] § 11.6.6 à 11.6.13 : tête = durée).
// Entièrement recouverte, elle laisse à la suivante le reste de la queue ([B] p. 11-15 : « the fetch was completely overlapped
// and the operation was partially overlapped by the same tail » ; § 11.2.5.2, tampon d'écriture).
inline int covered(uint16_t op, unsigned ccr) {
    const Ea e = src(op);
    const bool reg = e <= AN;
    const unsigned sz = op >> 6 & 3, g = op >> 12, om = op >> 6 & 7;
    switch (g) {
    case 0x2: case 0x3: return reg && om <= 1 ? 2 : 0;                              // MOVE, MOVEA de registre à registre
    case 0x1: return reg && om == 0 ? 2 : 0;
    case 0x4:
        if ((op & 0xFFF8) == 0x4840 || (op & 0xFFB8) == 0x4880 || (op & 0xFFF8) == 0x49C0) return 4; // SWAP, EXT, EXTB
        return (op & 0xF938) == 0x4000 && sz != 3 ? 2 : 0;                          // NEGX, CLR, NEG, NOT de Dn
    case 0x5:
        if (sz != 3) return reg ? 2 : 0;                                            // ADDQ, SUBQ
        return e == AN ? 6 : 0;                                                     // DBcc
    case 0x6: return (op & 0xFF00) == 0x6100 ? 0 : head(op, ccr);                   // Bcc, BRA
    case 0x7: return 2;                                                             // MOVEQ
    case 0x8: case 0x9: case 0xB: case 0xC: case 0xD:
        if (!reg) return 0;
        if (om < 3) return 2;
        if (g == 0x8 || g == 0xC || (om != 3 && om != 7)) return 0;
        return om == 3 || g == 0xB ? 4 : 2;                                         // ADDA, SUBA, CMPA
    default: return 0;
    }
}

// Recouvrement interne : tête de l'opération sur la queue de la lecture de son opérande (équation 11-2). MOVE.W et
// MOVE.L de (An) ou (An)+ vers (An) ou (An)+ le font déjà dans Moira. -1 : aucun ; sinon tête de l'opération.
inline int innerHead(uint16_t op) {
    const unsigned g = op >> 12;
    const Ea e = src(op);
    if (e <= AN || e >= IM) return -1;
    if (g >= 1 && g <= 3) {
        const Ea d = ea(op >> 6 & 7, op >> 9 & 7);
        if ((d == AI || d == PI) && (e == AI || e == PI) && g != 1) return -1;
        return d == AI || d == PI || d == PD || d == DI || d == AW ? 2 : d == IX ? 4 : -1;
    }
    return (op & 0xF0C0) == 0xC0C0 ? 2 : -1;                                        // MULU.W, MULS.W
}
// Queue du calcul d'adresse et de la lecture (§ 11.6.1), attentes comprises (§ 11.5 règle 1a) ; servie par le cache de
// données, elle tombe à une horloge ou à zéro (§ 11.4 règles 1a à 1c).
inline int feaTail(Ea e, bool cacheHit, int waits) {
    const int t = e == AI || e == PI ? 1 : e == AL ? 0 : 2;
    return cacheHit ? (t > 1 ? 1 : 0) : t + waits;
}

}  // namespace overlap030
