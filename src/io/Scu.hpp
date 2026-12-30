// =============================================================================
//  Scu.hpp — SCU (System Control Unit) du MegaSTE : gate d'interruptions.
//
//  Sur MegaSTE (et TT), TOUTES les IRQ matérielles transitent par le SCU avant
//  d'atteindre l'IPL du 68000 : deux masques (SysIntMask, VmeIntMask) décident
//  quels niveaux sont présentés. Port de Hatari `scu_vme.c`.
//    IPL = (SysIntState & SysIntMask & 0x9F) | (VmeIntState & VmeIntMask & 0x60)
//  MFP (niveau 6) et SCC (niveau 5) sont câblés au bus VME → gatés par VmeIntMask ;
//  les autres niveaux (VSYNC=4, HSYNC=2, soft IRQ1=1) par SysIntMask.
//
//  Références citées dans ce fichier :
//   SPEC   = Atari, « Design Specification for the TT Interrupt Controller (SCU) », rév. A/B
//            National et Styra ST-4129, texte non daté (extern/datasheets/techpubs,
//            PGSTREAM/TEXT/SCU.TXT, sha256 0648ebfa…).
//   HRM    = Atari TT030 Hardware Reference Manual, juin 1990 (sha256 93c17bee…), pages du PDF.
//   SCH TT = schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, sha256 e9c28f0e…).
//   SCH MS = schéma Mega STE rév. 2 (avril 1990, sha256 db281030…).
//   PAT    = Atari, vecteurs de test du SCU du projet UXE, « UXE V », 6 janvier 1988 (archive ASIC
//            de C. Zietz, 4080_UXE_MCU/SCU/REVA/SCU.PAT) : prédécesseur, mêmes huit registres dans
//            le même ordre, à une autre adresse ($FFFFC160). Seul, il ne vaut pas pour le TT.
//  [B] SCH MS f. 8, U801, et SCH TT f. 6, U605 : la même puce « TTSCU » dans les deux machines.
//  [B] SPEC, « Interrupt controller » : carte des registres, un masque pour les sources
//      système, un autre pour les entrées XVIRQ1-7 du VME, tout masqué à la remise à zéro.
//      Même carte dans HRM § V, p. 27.
//
//  Le gating est TOUJOURS actif sur MegaSTE (comme `SCU_IsEnabled` chez Hatari) : tout
//  OS MegaSTE réel programme le SCU tôt au boot — vérifié sur TOS 2.06, EmuTOS 256K
//  (`Machine: Atari Mega STe`) et le diagnostic MegaSTE, qui écrivent tous SysIntMask=0x14
//  et VmeIntMask=0x40/0x60. (L'EmuTOS 192 Ko est un build « Atari ST »/TOS 1.4 qu'Hatari
//  refuse lui-même sur MegaSTE : pour MegaSTE, utiliser etos256us/fr ou TOS 2.06.)
//
//  L'état (SysIntState/VmeIntState) est piloté par les sources VIVANTES de NeoST
//  (MFP/VBL/HBL via syncState, appelé par Cpu68k::neostUpdateIpl) plutôt que par
//  un latch séparé : NeoST n'a pas de file d'IRQ, ses sources sont déjà « niveau ».
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>

class Scu {
public:
    // Registres SCU aux adresses IMPAIRES $FF8E01-$FF8E0F (le reste = void).
    // [B] SPEC : adresses xxFF8E01 à xxFF8E0F, dans cet ordre. Les deux registres d'état donnent
    //     l'« Inverse of the actual state » avant masque : l'inverse du niveau des broches, qui
    //     sont actives à l'état bas, donc 1 = demande. PAT, la puce dont SPEC reprend la carte,
    //     le montre : sept entrées à 1 (repos) → « READ 00 », sept entrées à 0 → « READ FE ».
    // [B] SPEC : bit 0 des deux masques et de l'état VME câblé à 0 (« XXXX XXX0 »), bit 0 de
    //     l'état système à 1 (« XXXX XXX1 ») ; PAT : masque écrit $FF, relu « FE ».
    //     [D] Hatari scu_vme.c @ 36a8acf0 relit l'octet tel quel : écart voulu.
    uint8_t read8(uint32_t addr) const {
        switch (addr & 0x0F) {
            case 0x01: return sysIntMask & 0xFE;
            case 0x03: return sysIntState | 0x01;  // statut (lecture seule)
            case 0x05: return sysInterrupter;
            case 0x07: return vmeInterrupter;
            case 0x09: return gpr1;            // général
            case 0x0B: return gpr2;
            case 0x0D: return vmeIntMask & 0xFE;
            case 0x0F: return vmeIntState & 0xFE;  // statut (lecture seule)
            default:   return 0xFF;            // octets void entre registres
        }
    }

    // Renvoie true si l'écriture a (dé)masqué des IRQ → l'appelant doit recalculer
    // l'IPL CPU. Écrire un masque remet l'état pending à 0 (cf. Hatari) ; SPEC n'en dit rien :
    // elle ne rend HSYNC et VSYNC qu'à leur cycle IACK. syncState relit de toute façon les sources.
    bool write8(uint32_t addr, uint8_t v) {
        switch (addr & 0x0F) {
            case 0x01: sysIntMask = v; sysIntState = 0; return true;  // reset pending (cf. Hatari)
            case 0x05: sysInterrupter = v; return true;       // bit0 → soft IRQ1 (niveau 1)
            case 0x07: vmeInterrupter = v; return true;       // bit0 → IRQ3 VME
            case 0x09: gpr1 = v; return false;
            case 0x0B: gpr2 = v; return false;
            case 0x0D: vmeIntMask = v; vmeIntState = 0; return true;  // reset pending (cf. Hatari)
            // $FF8E03 / $FF8E0F (états) sont en LECTURE SEULE ; void ignoré.
            default:   return false;
        }
    }

    // Synchronise l'état SCU depuis les sources vivantes de NeoST (appelé avant le
    // gating). MFP→niveau 6, SCC→niveau 5 (VmeIntState), VBL→4, HBL→2, soft IRQ1→1
    // (SysIntState).
    void syncState(bool mfp6, bool scc5, bool vbl, bool hbl) {
        vmeIntState = uint8_t((vmeIntState & ~0x60)                                  // niveaux 6 et 5
                              | (mfp6 ? 0x40 : 0) | (scc5 ? 0x20 : 0));
        // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuille 6 : SIR3 → U606C
        // → U611B → XIRQ3 du VME, rebouclée sur l'entrée BIR3. SCH MS f. 8 : même boucle (U802C,
        // U803B) sur le Mega STE. Hardware Reference Manual § VI note 3 : SysIntMask autorise la
        // sortie. SPEC, idem : « XSIRQ to go low if not masked by system interrupt mask 3 ».
        // [D] Hatari scu_vme.c:288-306 @ 36a8acf0 ne lève rien (« ignored », TODO) : écart voulu.
        const bool irq3 = (vmeInterrupter & 1) && (sysIntMask & 0x08);
        vmeIntState = uint8_t((vmeIntState & ~0x08) | (irq3 ? 0x08 : 0));
        uint8_t s = sysIntState & ~0x16;                                            // niveaux 4,2,1
        if (vbl)                  s |= 0x10;                                         // niveau 4
        if (hbl)                  s |= 0x04;                                         // niveau 2
        if (sysInterrupter & 0x01) s |= 0x02;                                       // niveau 1 (soft)
        sysIntState = s;
    }

    // Niveau d'IRQ le plus prioritaire autorisé à atteindre le CPU (state & mask),
    // 0 si aucun. MFP(6)/SCC(5) et le retour IRQ3 via VmeIntMask.
    // [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 », 7 mai 1990), SHA-256
    //     e9c28f0e…, f. 6 : XSCCIRQ entre sur SIR5 et XMFPIRQ sur SIR6 du SCU U605 (entrées
    //     « système »), et chacune ressort par U606D/U611C et U606E/U611D (74HCT04 + 74LS05 à
    //     collecteur ouvert) sur XIRQ5/XIRQ6 du VME, donc revient sur BIR5/BIR6.
    //     SCH MS f. 8 : même câblage (U802D/U803C, U802E/U803D).
    // [B] SPEC : « Interrupts 5 and 6 are caused by a low on XVIRQ5 or XVIRQ6 » ; XSIRQ5/6 ne
    //     servent qu'à choisir, pendant l'IACK, entre la carte et le VME. HRM § II.5.1, p. 8 :
    //     IRQ5 et IRQ6 « can not be masked independently » par le masque système. Les bits 5 et
    //     6 de SysIntMask sont donc sans effet, comme ici et dans Hatari scu_vme.c @ 36a8acf0.
    int gatedLevel() const {
        const uint8_t sys = sysIntState & sysIntMask;
        const uint8_t vme = vmeIntState & vmeIntMask;
        for (int l = 7; l >= 1; --l) {
            const uint8_t bit = uint8_t(1u << l);
            const bool on = (l == 6 || l == 5 || l == 3) ? (vme & bit) : (sys & bit);
            if (on) return l;
        }
        return 0;
    }

    // Remise à zéro : mise sous tension seulement. Le bouton (cold = false) n'atteint pas la puce.
    // [B] SPEC : XPOR, « Power on reset », est sa seule entrée de remise à zéro et « clears all
    //     internal registers and interrupt masks ». SCH TT f. 1 et 6, SCH MS f. 2 et 8 : XPOR ne
    //     vient que de la mise sous tension, le bouton ne tire que XRES.
    // [B] Atari, « TT Spec », brouillon du 31 mars 1989 (techpubs, PGSTREAM/TEXT/TTSPEC.TXT, sha256
    //     d22d6c6b…), § 2.5 et 2.5.1 : registres et masques « not affected by the reset button » ;
    //     § 2.5.2 : les GPR servent justement à passer un reset.
    // Contre : HRM § II.5 (p. 8 du PDF) étend la remise à zéro au bouton, mais sa table § V (p. 27)
    //     en exempte les GPR, ce qu'une puce à entrée unique ne permet pas. [D] Hatari
    //     scu_vme.c:120-142 @ 36a8acf0 efface les masques à tout reset : écart voulu.
    // Tranché sur le fer par : $FF8E01 relu après le bouton, avant que le TOS ne l'écrive.
    void reset(bool cold) {
        if (!cold) return;
        sysIntMask = sysIntState = sysInterrupter = 0;
        vmeIntMask = vmeIntState = vmeInterrupter = 0;
        // [B] SPEC : XPOR efface tous les registres, GPR compris ; HRM § V, p. 27 : « reset only
        //     at power-up ».
        // [C] TOS 3.06 UK $E00230 pose le bit 0 de GPR1 à la fin d'un démarrage à froid ; $E00088
        //     et $E000F6 le lisent pour choisir le démarrage à chaud. Il vaut donc 0 à froid.
        //     [D] Hatari scu_vme.c:136 @ 36a8acf0 pose $01 (« TOS v2/v3 crash ») : écart voulu.
        gpr1 = 0;
        gpr2 = 0;
    }

    // Registres exposés (débogueur).
    uint8_t sysIntMask = 0, sysIntState = 0, sysInterrupter = 0;
    uint8_t vmeIntMask = 0, vmeIntState = 0, vmeInterrupter = 0;
    uint8_t gpr1 = 0, gpr2 = 0;
};
