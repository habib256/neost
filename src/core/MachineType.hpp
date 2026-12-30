// =============================================================================
//  MachineType.hpp — Profils de machine Atari (ST / Mega ST / STE / Mega STE).
//
//  Le type de machine est choisi AVANT le démarrage (comme le cœur CPU). Il
//  décide quel matériel optionnel est présent — donc quels registres répondent
//  et où une bus error se produit. EmuTOS s'en sert pour détecter le modèle au
//  boot (ex. le son DMA STE à $FF8900). Aujourd'hui on distingue surtout :
//    - son DMA STE  : présent sur STE / Mega STE ;
//    - blitter      : présent sur Mega ST / Mega STE (émulation à venir).
//
//  Réf. : EmuTOS configuration.c, Hatari, MAME atarist.cpp @ ce391499d37d (révision de
//  vérification ; pilotes st, megast, ste, megaste). (c) 2026 NeoST.
// =============================================================================
#pragma once
#include "util/Log.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

enum class MachineType { St, MegaSt, Ste, MegaSte, Tt, Falcon };

// Famille TT/Falcon (carte mère prévue pour un 68030). Prédicat de CARTE, pas de
// processeur : le Falcon peut porter un 68040 générique (FalconCpu), qui garde la carte
// mère du Falcon. Les choix propres au processeur se font sur son modèle (Cpu68k).
inline bool machineHas68030(MachineType t) {
    return t == MachineType::Tt || t == MachineType::Falcon;
}

// --- Processeur du profil Falcon ------------------------------------------------
// 68030 d'origine, ou 68040 / 68LC040 « générique », EXPÉRIMENTAL, hors défaut : un
// processeur nu à la place du 68030, avec de la RAM rapide en $01000000, comme
// l'option --cpulevel 4 d'Hatari. Ce n'est NI une Afterburner040 (aucune documentation
// technique publique) NI une CT60 (68060, hors périmètre) : aucun registre, aucune ROM,
// aucun minutage de carte réelle n'est modélisé (docs/FALCON_BRINGUP.md § Falcon à 68040).
enum class FalconCpu : uint8_t { Mc68030 = 0, Mc68040 = 1, Mc68LC040 = 2, Dfb1 = 3 };
inline bool falconCpuIs040(FalconCpu c) { return c == FalconCpu::Mc68040 || c == FalconCpu::Mc68LC040; }
inline const char* falconCpuName(FalconCpu c) {
    switch (c) {
        case FalconCpu::Dfb1: return "dfb1";
        case FalconCpu::Mc68030:   return "68030";
        case FalconCpu::Mc68040:   return "68040";
        case FalconCpu::Mc68LC040: return "68lc040";
    }
    return "68030";
}
// Grammaire commune à --falcon-cpu et à la clé falcon_cpu= de neost.cfg. Faux si inconnu.
inline bool parseFalconCpu(const std::string& s, FalconCpu& out) {
    if (s == "dfb1") { out = FalconCpu::Dfb1; return true; }
    if (s == "68030")   { out = FalconCpu::Mc68030;   return true; }
    if (s == "68040")   { out = FalconCpu::Mc68040;   return true; }
    if (s == "68lc040" || s == "68LC040") { out = FalconCpu::Mc68LC040; return true; }
    return false;
}

inline const char* machineName(MachineType t) {
    switch (t) {
        case MachineType::St:      return "st";
        case MachineType::MegaSt:  return "megast";
        case MachineType::Ste:     return "ste";
        case MachineType::MegaSte: return "megaste";
        case MachineType::Tt:      return "tt";
        case MachineType::Falcon:  return "falcon";
    }
    return "ste";
}

// Un accès qui FAUTE tombe-t-il sur un périphérique que le profil courant n'a pas ?
// Rend alors la puce visée et le profil minimal qui la porte, sinon nullptr.
//
// POURQUOI : un jeu STE-only lancé sur un profil ST lit un registre absent, prend une
// bus error, et le gestionnaire du TOS 1.x recharge un A7 corrompu → double faute →
// CPU halté, écran noir. Le comportement est FIDÈLE (Hatari halte à l'identique), mais
// le bandeau de l'interface se contentait de « check the machine profile first » : rien
// n'indiquait QUEL matériel manquait ni QUOI choisir. Cas vécu (Stardust, rapport du
// 2026-09-02) : lecture de $FF8900 — le son DMA du STE — sur un profil ST.
struct MissingHw { const char* chip; const char* needs; };
inline bool mmioNeedsBetterMachine(uint32_t addr, MachineType cur, MissingHw& out) {
    // Le diagnostic de repli vers ST/STE ne décrit pas les sondes d’un TOS
    // 68030 (dont le socket FPU du Mega STE et le blitter absent du TT).
    if (machineHas68030(cur)) return false;
    const uint32_t a = addr & 0x00FFFFFFu;
    const bool ste  = (cur == MachineType::Ste  || cur == MachineType::MegaSte);
    const bool mega = (cur == MachineType::MegaSt || cur == MachineType::MegaSte);
    // Son DMA + Microwire/LMC1992 : STE et Mega STE seulement.
    if (a >= 0xFF8900u && a <= 0xFF893Fu && !ste) { out = {"STE DMA sound", "ste"}; return true; }
    if (a >= 0xFF8920u && a <= 0xFF8925u && !ste) { out = {"STE Microwire / LMC1992", "ste"}; return true; }
    // Joypads/paddles STE ($FF9200-$FF921F).
    if (a >= 0xFF9200u && a <= 0xFF921Fu && !ste) { out = {"STE joypads", "ste"}; return true; }
    // Blitter : Mega ST, STE et Mega STE — absent du ST nu.
    if (a >= 0xFF8A00u && a <= 0xFF8A3Fu && !(mega || ste)) { out = {"Blitter", "megast or ste"}; return true; }
    // SCU et SCC sur Mega STE parmi les machines 68000.
    if (a >= 0xFF8E00u && a <= 0xFF8E0Fu && cur != MachineType::MegaSte) { out = {"Mega STE SCU", "megaste"}; return true; }
    if (a >= 0xFF8C80u && a <= 0xFF8C87u && cur != MachineType::MegaSte) { out = {"SCC 85C30", "megaste"}; return true; }
    // [B] Rôle du registre : cf. Bus.hpp, megaSteCacheCtrl.
    // [D] Hatari ioMem.c:206-212 @ f0736b24 — registre cache/CPU du Mega STE ($FF8E21,
    // octets voisins $FF8E20,22,23 void), absent du STE ; c'est le premier accès d'un TOS 2.x
    // ou d'un programme qui règle les 16 MHz.
    if (a >= 0xFF8E20u && a <= 0xFF8E23u && cur != MachineType::MegaSte) { out = {"Mega STE cache/CPU control", "megaste"}; return true; }
    // [D] Hatari ioMem.c:231-232 et ioMemTabSTE.c:134 @ f0736b24 — densité DD/HD du
    // contrôleur disquette ($FF860E), câblée sur Mega STE ; le STE la lit « void »
    // (pas de faute, donc pas de bandeau), le ST et le Mega ST fautent.
    if (a >= 0xFF860Eu && a <= 0xFF860Fu && cur != MachineType::MegaSte) { out = {"floppy density (HD) register", "megaste"}; return true; }
    // MC68881 optionnel du Mega STE ($FFFA40-$FFFA5F, cf. io/Fpu.hpp). Il ne faute
    // QUE si le socket est vide : une faute ici, même sur Mega STE, veut dire « sans FPU ».
    if (a >= 0xFFFA40u && a <= 0xFFFA5Fu) { out = {"MC68881 FPU", "megast or megaste with the FPU fitted"}; return true; }
    return false;
}

// --- En-tête système d'une image TOS ----------------------------------------
// [C] En-tête OSHEADER du TOS (TOS 1.00 à 4.x, EmuTOS ; relevé sur les images de
// roms/) : version en mot big-endian à l'offset 2, os_base (adresse où la ROM se
// croit implantée) en long big-endian à l'offset 8 ; EmuTOS signe « ETOS » à $2C.
inline uint16_t tosHeaderVersion(const uint8_t* img, std::size_t n) {
    return n >= 4 ? uint16_t((img[2] << 8) | img[3]) : 0;
}
inline bool tosHeaderIsEmuTos(const uint8_t* img, std::size_t n) {
    return n >= 0x30 && img[0x2C] == 'E' && img[0x2D] == 'T' && img[0x2E] == 'O' && img[0x2F] == 'S';
}

// Adresse d'implantation d'une image TOS ($FC0000 ou $E00000).
// L'en-tête fait foi : c'est lui que le code de la ROM suppose (vecteur PC de reset,
// adresses absolues). Avant, la TAILLE seule tranchait (≤ 192 Ko → $FC0000) et une
// image TOS 1.06 US de 192 Ko, qui s'annonce à $E00000 (PC $E00030), était posée à
// $FC0000 : le vecteur de reset pointait dans le vide, le 68000 haltait au reset.
// [D] Hatari tos.c:1028,1042-1045 @ f0736b24 — os_base lu à l'offset 8 ; seules
// $E00000 et $FC0000 sont admises, $FC0000 jusqu'à 224 Ko.
// Repli sur la taille quand l'en-tête est inexploitable (image de test sans en-tête,
// TOS 0.00 de 16 Ko) : c'était la règle d'avant, rien ne change pour ces images.
// `fromHeader` (optionnel) dit laquelle des deux règles a tranché.
inline uint32_t tosImageBase(const uint8_t* img, std::size_t n, bool* fromHeader = nullptr) {
    const uint32_t hdr = n >= 12
        ? (uint32_t(img[8]) << 24) | (uint32_t(img[9]) << 16) | (uint32_t(img[10]) << 8) | img[11]
        : 0;
    const bool okE00 = hdr == 0xE00000u;
    const bool okFC0 = hdr == 0xFC0000u && n <= 224u * 1024u;
    if (fromHeader) *fromHeader = okE00 || okFC0;
    if (okE00) return 0xE00000u;
    if (okFC0) return 0xFC0000u;
    return n <= 192u * 1024u ? 0xFC0000u : 0xE00000u;
}

// Machine requise par une ROM incompatible : "TT" (TOS 3.x), "Falcon" (TOS 4.x et 2.07,
// le TOS du prototype « Sparrow » du Falcon), sinon nullptr.
// [D] Hatari tos.c:857-879 @ f0736b24 — TOS_CheckSysConfig bascule ces versions en
// TT / Falcon ; tos.c:103,487 @ f0736b24 — 2.07 = matériel « Sparrow » (Falcon).
// EmuTOS 512 Ko permet de viser le TT indépendamment du numéro de version.
inline const char* tosUnsupportedMachine(uint16_t ver, bool emuTos, std::size_t size,
                                         MachineType machine = MachineType::St) {
    if (emuTos && size >= 512u * 1024u) return nullptr;
    if ((ver & 0x0F00u) == 0x0300u && !emuTos)
        return machine == MachineType::Tt ? nullptr : "TT";
    if (ver == 0x0207u) return "Falcon"; // prototype Sparrow
    if ((ver >> 8) == 4 && !emuTos) return machine == MachineType::Falcon ? nullptr : "Falcon";
    if (machineHas68030(machine)) return "ST family";
    return nullptr;
}

inline MachineType parseMachine(const std::string& s) {
    if (s == "st")      return MachineType::St;
    if (s == "megast")  return MachineType::MegaSt;
    if (s == "megaste") return MachineType::MegaSte;
    if (s == "falcon")  return MachineType::Falcon;
    if (s == "tt")      return MachineType::Tt;
    // Valeur inconnue → défaut STE, mais EN LE DISANT : « mega-ste » ou « ST » (casse)
    // silencieusement remplacés faisaient diffier l'utilisateur contre le mauvais profil.
    if (s != "ste" && !s.empty())
        neost::log::err("[config] unknown machine \"%s\" → ste (valid: st, megast, ste, megaste, tt, falcon)\n", s.c_str());
    return MachineType::Ste;                 // défaut : 1040 STE (son DMA, pas de blitter)
}

// --- Taille de ST-RAM (256 Ko .. 4 Mo) --------------------------------------
// Les tailles exposées sont des combinaisons des deux banques MMU
// (128K/512K/2M chacune, cf. Bus.cpp ramBanks / STMemory_RAM_SetBankSize) :
// 2176k = 2M + 128K et 2560k = 2M + 512K (extensions à barrettes mixtes).
// [B] Atari ST Engineering Hardware Specification, 7 janv. 1986, § 9, p. PDF 29 (impr. 27) :
// codes de $FF8001 pour ces couples, 128K + 128K (256k) compris ; ce sont les codes admis, pas
// des machines livrées. [B] STe Field Service Manual rév. A § 2.6, p. 7 : sur STE, « All of
// the SIMMs in the system must be the same size » — 2176k et 2560k y sortent des règles d'Atari.
// 256k aussi : le même § n'admet que des paires de barrettes de 256 Kbit ou 1 Mbit × 8, donc 512 Kio au moins. [B] Mega STE :
// « 2 or 4 megabytes », Mega STE Owner's Manual rév. B (1991, sha256 85eceba6…), p. PDF 4, 12 et 77. Les autres tailles restent
// admises : le registre $FF8001 les code, un montage de tiers les permet.
// Choisie avant le boot ; EmuTOS la détecte en sondant la mémoire (la RAM répond
// jusqu'à sa taille, échoue au-delà → phystop correct, validé en headless).
inline std::size_t parseRamBytesOrZero(const std::string& s) {
    if (s == "256k") return 256u * 1024;
    if (s == "512k") return 512u * 1024;
    if (s == "1m")   return 1024u * 1024;
    if (s == "2m")   return 2048u * 1024;
    if (s == "2176k") return 2176u * 1024;                    // 2M + 128K
    if (s == "2560k" || s == "2.5m") return 2560u * 1024;     // 2M + 512K
    if (s == "4m")   return 4096u * 1024;
    if (s == "10m")  return 10u << 20;
    if (s == "14m")  return 14u << 20;
    return 0;
}
inline std::size_t parseRamBytes(const std::string& s) {
    if (const auto bytes = parseRamBytesOrZero(s)) return bytes;
    if (!s.empty())                              // même politique que parseMachine : défaut ANNONCÉ
        neost::log::err("[config] unknown mem \"%s\" → 512k (valid: 256k, 512k, 1m, 2m, 2176k, 2560k, 4m, 10m, 14m)\n", s.c_str());
    return 512u * 1024;                          // défaut : 512 Ko
}
// --- TT-RAM du TT030 (Mio) --------------------------------------------------
// « 0 », ou « Nm » avec N multiple de 4 de 4 à 1 024 : cartes d'Atari de 4 ou 16 Mio,
// au-delà cartes de tiers (bornes et sources dans Machine::setTtRamSize). Une seule
// grammaire pour neost.cfg, --tt-ram et le cœur libretro. Rend -1 si la valeur est invalide.
inline int parseTtRamMiB(const std::string& s) {
    if (s == "0") return 0;
    if (s.size() < 2 || (s.back() != 'm' && s.back() != 'M')) return -1;
    int mib = 0;
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9' || mib > 1024) return -1;
        mib = mib * 10 + (s[i] - '0');
    }
    return (mib > 0 && mib <= 1024 && mib % 4 == 0) ? mib : -1;
}
inline const char* ramLabel(std::size_t bytes) {
    switch (bytes / 1024) {
        case 256:  return "256k";
        case 512:  return "512k";
        case 1024: return "1m";
        case 2048: return "2m";
        case 2176: return "2176k";
        case 2560: return "2560k";
        case 4096: return "4m";
        case 10240: return "10m";
        case 14336: return "14m";
    }
    return "512k";
}
// Libellé LISIBLE d'une taille de RAM (barre d'état du GUI) : « 512 KB », « 1 MB »,
// « 2.5 MB », « 2176 KB ». Calculé depuis les OCTETS et non recopié d'une liste de
// noms : la chaîne de ternaires d'AppLoop affichait « 4 MB » pour 2176k/2560k,
// ajoutées ailleurs sans elle.
inline std::string ramDisplayName(std::size_t bytes) {
    const std::size_t kb = bytes / 1024;
    if (kb >= 1024 && kb % 1024 == 0) return std::to_string(kb / 1024) + " MB";
    if (kb >= 1024 && kb % 512 == 0)  return std::to_string(kb / 1024) + ".5 MB";
    return std::to_string(kb) + " KB";
}
// Config MMU ($FF8001) approchée pour une taille (2 bits/banque : 00=128K,
// 01=512K, 10=2M). EmuTOS la RECALCULE via sa détection ; ce n'est qu'un défaut
// cohérent pour un logiciel qui lirait $FF8001 sans détection préalable.
inline uint8_t memConfigForBytes(std::size_t bytes) {
    switch (bytes / 1024) {
        case 256:  return 0x00;   // 128 + 128
        case 512:  return 0x04;   // 512 + (vide)
        case 1024: return 0x05;   // 512 + 512
        case 2048: return 0x08;   // 2M  + (vide)
        case 2176: return 0x08;   // 2M  + 128K (bits 0-1 = 00 → banque 1 en 128K)
        case 2560: return 0x09;   // 2M  + 512K
        case 4096: return 0x0A;   // 2M  + 2M
    }
    return 0x04;
}

// Matériel optionnel présent selon le modèle.
// [B] Atari TT030 Field Service Manual, §2.2.4 : 2 Mio de base et extension
// ST-RAM de 2 ou 8 Mio (4 ou 10 Mio adressables).
inline std::size_t machineRamBytes(MachineType machine, std::size_t requested) {
    if (machine == MachineType::Tt)
        return requested == (2u << 20) || requested == (10u << 20) ? requested : 4u << 20;
    // [B] Atari Falcon030 Service Guide C303062-001, §1.0–1.1.
    if (machine == MachineType::Falcon)
        return requested == (1u << 20) || requested == (14u << 20) ? requested : 4u << 20;
    if (requested == (10u << 20) || requested == (14u << 20)) return 4u << 20;
    return requested;
}
inline bool machineHasDmaSound(MachineType t) {
    return t == MachineType::Ste || t == MachineType::MegaSte || t == MachineType::Tt;
}
inline bool machineHasBlitter(MachineType t) {
    // Blitter présent sur Mega ST, STE et Mega STE ; absent du STF d'origine.
    return t == MachineType::MegaSt || t == MachineType::Ste || t == MachineType::MegaSte || t == MachineType::Falcon;
}
// Machines « Mega » à chipset combiné IMP (GLUE+MMU+Shifter en un ASIC) : le
// décodage d'adresses diffère du ST/STE discret — certaines zones réservées y
// sont « void » (lecture sans bus error) au lieu de fauter. Réf. Hatari
// ioMem.c (IoMem_FixVoidAccessForMegaST). C'est un des signaux de détection de
// modèle qu'EmuTOS lit au boot.
// Famille STE (STE / Mega STE) : le MMU entrelace RAS/CAS différemment du STF
// (cf. Hatari STMemory_MMU_Translate_Addr_STE vs _STF).
inline bool machineIsSte(MachineType t) {
    return t == MachineType::Ste || t == MachineType::MegaSte;
}
// La ligne /RESET de la carte atteint-elle le 6301 du clavier ?
// [B] 520ST C070231 rév. M f. 1 : J12 br. 16 = RESET ; 1040ST et STE de même.
// [B] Mega ST4 C100166 rév. 9 (PDF p. 4), J5, et Mega STE rév. 2, J303 : le clavier détaché ne reçoit
//     que +5 V, TXD, RXD et la masse ; il se remet à zéro à sa mise sous tension ou par $80 $01.
// [B] TT030/32 C301762-001 rév. 1 f. 3, J302 (RJ11C) : même brochage, sans RESET.
// [B] Falcon030 rév. A f. 2 (Atari_Falcon030_Schematic_RevA.pdf, PDF p. 2), connecteur KEYBOARD : XRESET y arrive.
inline bool machineHasKeyboardReset(MachineType t) {
    return t != MachineType::MegaSt && t != MachineType::MegaSte && t != MachineType::Tt;
}
inline bool machineHasWakeState(MachineType t) {
    return t == MachineType::St || t == MachineType::MegaSt;
}
inline bool machineIsMega(MachineType t) {
    return t == MachineType::MegaSt || t == MachineType::MegaSte;
}

// --- Matériel propre au Falcon030 ---------------------------------------------
// Prédicats de capacité : le code teste « la machine a-t-elle un DSP ? » et non « est-ce
// un Falcon ? », pour qu'un profil voisin n'ait qu'à répondre ici.
// [B] Atari Falcon030 Service Guide C303062-001 (1er oct. 1992) § 2.3.11 : DSP56001 ;
//     § 2.1.5.5 : le COMBO produit HIDECS0/HIDECS1 (port IDE) ; § 2.3.4 : SCC 8530
//     (port série et LAN) ; § 2.3.2 : l'AJAX « modified slightly to accommodate a 5380
//     SCSI controller », servi par le DMA du FDC. [B] Falcon030 Toolkit Developer
//     Documentation v1.1 (1993-02-01), Hardware.19-33 : matrice de connexion du son.
inline bool machineHasDsp(MachineType t) { return t == MachineType::Falcon; }
inline bool machineHasCrossbar(MachineType t) { return t == MachineType::Falcon; }
inline bool machineHasFalconIde(MachineType t) { return t == MachineType::Falcon; }
inline bool machineHasDmaScsi(MachineType t) { return t == MachineType::Falcon; }   // NCR 5380 par le DMA ST
inline bool machineHasScc(MachineType t) {
    return t == MachineType::MegaSte || t == MachineType::Tt || t == MachineType::Falcon;
}
