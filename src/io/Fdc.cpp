// =============================================================================
//  Fdc.cpp — WD1772 + DMA disquette : modèle ROTATIONNEL daté (port Hatari).
//
//  Machine à états par commande (cf. extern/hatari/src/fdc.c, chemin « _ST »).
//  Chaque phase renvoie un nombre de cycles FDC (≈ cycles CPU à ~8 MHz sur ST) ;
//  l'ordonnanceur (Scheduler::FDC) rappelle onFdcEvent() à l'échéance pour avancer
//  la commande. On modélise : impulsions d'index (300 tr/min, [B] p. 1-7), spin-up
//  (6 tours, [B] p. 1-7), chargement de tête (15 ms, [B] p. 1-6), latence rotationnelle
//  jusqu'au champ ID du secteur, transfert DMA octet par octet (blocs de 16 o), arrêt moteur
//  (9 tours, [B] p. 1-7), INTRQ datée.
//
//  RÉFÉRENCES DE CE FICHIER :
//  [B] « WD177X-00 Floppy Disk Formatter/Controller » (Western Digital),
//      extern/datasheets/WD177X-00.pdf,
//      sha256 a2b267094ec9af10c0f4d68fbc5c6ea94ec873897ad9b129a2ff607ad7fe8388.
//      Pagination imprimée : « p. 1-7 » = page 7 du PDF. Elle couvre les 1770/1772/1773 :
//      l'état du 1772 est p. 1-18, le tableau p. 1-19 ne vaut que pour le 1773.
//  [B] « WD1772-02 Floppy Disk Formatter/Controller » (Western Digital, Storage Management
//      Products Handbook, 1986, p. imprimées 1-27 à 1-51), fiche du seul 1772 :
//      extern/datasheets/WD1772-02_Handbook_1986.pdf (sha256 7d66246a…, 25 pages assemblées depuis
//      archive.org), p. PDF = p. imprimée − 26. Citée « 1772-02 p. ».
//  [B] « WD1770/1772 » préliminaire (Western Digital, p. imprimées 43 à 60), relié dans
//      Atari_ACSI_AppNotes_1985.pdf (sha256 a027f606…), p. PDF 131 à 148.
//  [B] « Engineering Hardware Specification » du ST (Atari, 7 janv. 1986), citée « HW Spec 1986 » :
//      Atari_ST_Engineering_HW_Spec_1986-01-07.pdf (sha256 93b1670a…), p. PDF = p. imprimée + 2.
//  [B] « Atari ACSI/DMA Integration Guide » (Atari, 28 juin 1991), cité « Guide ACSI 1991 » :
//      Atari_ACSI_DMA_Integration_Guide_1991-06-28.pdf (sha256 04b48f6c…), p. PDF = p. imprimée.
//  [B] « Schematic Diagram 1040ST » C070787 rév. C (Atari Japan, déc. 1986), citée « schéma 1040ST » :
//      Atari_1040ST_Schematic_RevC_C070787.pdf, p. PDF 1 (WD1772 U15, DMA U31, MFP U43) et 3 (quartz).
//  [B] « Sparrow DMA ASIC Description » (Atari, 30 juil. 1992), citée « SDMA.TXT » :
//      extern/datasheets/techpubs/PGSTREAM/TEXT/SDMA.TXT, par numéro de ligne.
//  [D] Hatari = extern/hatari @ f0736b24, chemins relatifs à src/ (floppy.h dans src/includes/).
//      Ses notes « [NP] tested on STF » sont des relevés d'un tiers, rapportés sans
//      protocole : ils restent de grade D ici. La fiche prime sur Hatari.
//  Contradictions internes de WD177X-00 :
//      - polarité de h, h=0 → spin-up (p. 1-6) contre h=1 (organigrammes p. 1-9, 1-14) : tranchée par
//        [B] 1772-02 p. 1-51, bit 3 à 0 → spin-up pour les types I, II et III ;
//      - recherche d'ID en type II, 4 tours (p. 1-9) ou 5 (p. 1-9, 1-10) : [B] 1772-02 p. 1-35, 1-36 dit
//        partout 5 ;
//      - [F] verify type I, 5 tours (texte p. 1-7) ou 6 index (organigramme p. 1-8) ; type
//        d'enregistrement posé en fin de lecture (p. 1-9) ou à la marque de données (p. 1-11). La
//        1772-02 garde les deux (p. 1-32 et 1-34 ; p. 1-35 et 1-37) : à mesurer sur un WD1772.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/Fdc.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "io/Ncr5380.hpp"
#include "util/HostFile.hpp"
#include "util/StatePath.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "io/WrittenTrack.hpp"
#include "io/IpfImage.hpp"
#include "io/DiskImageCodec.hpp"
#include "core/Cpu68k.hpp"
#include "core/Bus.hpp"
#include "core/YM2149.hpp"
#include "io/Mfp.hpp"
#include "core/Pacing.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <fstream>
#include <functional>

#include <filesystem>
#include <chrono>

// --- Bits DMA control ($FF8606), noms d'EmuTOS bios/dma.h --------------------
// [B] HW Spec 1986 p. PDF 30 (p. 28), écriture de FF8606 : bit 1 A0, 2 A1, 3 HDC/_FDC, 4 Sector Count,
// 5 réservé (0), 6 Disable/_Enable DMA, 7 FDC/_HDC, 8 Write/_Read. Guide ACSI 1991 p. 16-17 : de même,
// mais 5 et 6 réservés.
enum : uint16_t {
    DMA_A0     = 0x0002, DMA_A1   = 0x0004,
    DMA_CSACSI = 0x0008,        // 1 = ACSI, 0 = disquette
    DMA_SCREG  = 0x0010,        // accès au compteur de secteurs
    DMA_FLOPPY = 0x0080,        // gate DRQ disquette
    DMA_WRBIT  = 0x0100,        // sens : écriture vers la disquette
};

// Masque d'adresse DMA (port de Hatari m68000.c:DMA_MaskAddressHigh + fdc.c:FDC_WriteDMAAddress).
// Octet haut limité selon la RAM (≤4 Mo → 0x3f, ≤8 Mo → 0x7f, >8 Mo → 0xff) ; bit0 du
// bas forcé à 0 (alignement mot). [A] rapporté : Hatari fdc.c:5160-5166 @ 36a8acf0, « verified on
// real STF » : move.b #$ff,$ff8609 → relu $3f ; move.b #$ff,$ff860d → $fe. Au-delà de 4 Mo : [D] Hatari m68000.c:955-970 @ 36a8acf0.
// STE et Mega STE : 24 bits, écrits, comptés et relus. [B] ST-4081 rév. A (ST4081S.PDF, sha256 935c4dd9), feuille 16 :
// PG070 et PG071 portent les bits 22 et 23. [B] Vecteurs d'Atari (COMB.PRN, sha256 0b673f09…) : $AA écrit en $FF8609
// se relit $AA, et le compteur passe de $3FFFFC à $400000. Feuille 19, porte PJ002 : si l'un de ces deux bits est à 1,
// RAMSEL reste bas ; le cycle est perdu au lieu de revenir à l'adresse 0 (Bus::dmaWrite8, dmaRead8).
// TT et Falcon : 24 bits aussi. [B] Atari TT030 Hardware Reference Manual, juin 1990 (sha256 93c17bee…), p. 25 du PDF :
// « 8608 RW ---- ---- xxxx xxxx » ; « TT MCU (rev B) Functional Description » (techpubs, CHIPDOCS/4133.DOC, sha256
// 6b9dce37…), « DMA counter high byte » : 8 bits. SDMA du Falcon : SDMA.TXT (techpubs), « xxFF8609 rw », seul
// $FF860D y perd un bit.
namespace {
uint32_t dmaMaskAddressHigh(const Bus& bus) {
    if (machineIsSte(bus.machine) || machineHas68030(bus.machine)) return 0xffu;
    const std::size_t kb = bus.ram.size() / 1024;
    if (kb > 8u * 1024u) return 0xffu;
    if (kb > 4u * 1024u) return 0x7fu;
    return 0x3fu;
}
uint32_t dmaAddressMask(const Bus& bus) {
    return 0xff00fffeu | (dmaMaskAddressHigh(bus) << 16);
}
} // namespace

// --- Bits du registre de statut WD1772 ---------------------------------------
// [B] WD177X-00 p. 1-18 (état 1770/1772) : S7 Motor On, S6 Write Protect, S5 Record Type/
// Spin-Up, S4 RNF, S3 CRC, S2 Lost Data/TR00, S1 DRQ/Index, S0 Busy.
// [D] Hatari fdc.c:250-260 @ f0736b24 : mêmes valeurs.
//   type I  : INDEX(2) TR00(4) CRC(8) SEEKERR/RNF(10) SPINUP(20) WPRT(40) MOTOR(80)
//   type II/III : DRQ(2) LOSTDATA(4) CRC(8) RNF(10) RECTYPE(20) WPRT(40) MOTOR(80)
enum : uint8_t {
    STR_BUSY    = 0x01,
    STR_INDEX   = 0x02,   // type I
    STR_DRQ     = 0x02,   // type II/III
    STR_TR00    = 0x04,   // type I
    STR_LOST    = 0x04,   // type II/III
    STR_CRC     = 0x08,
    STR_RNF     = 0x10,
    STR_SPINUP  = 0x20,   // type I
    STR_RECTYPE = 0x20,   // type II/III
    STR_WPRT    = 0x40,
    STR_MOTOR   = 0x80,
};

// --- Bits optionnels du registre de commande --------------------------------
// [B] WD177X-00 p. 1-6 (Flag Summary) : V, E, h, u, m. Le test du bit 3 suit le tableau
// (h=0 active le spin-up), pas les organigrammes p. 1-9 et 1-14 qui impriment h=1.
enum : uint8_t {
    CMD_BIT_VERIFY      = 0x04,   // type I : vérif piste après seek
    CMD_BIT_HEADLOAD    = 0x04,   // type II/III : délai de chargement de tête
    CMD_BIT_SPINUP      = 0x08,   // 1 = désactive le spin-up
    CMD_BIT_UPDATETRACK = 0x10,   // type I STEP : met à jour TR
    CMD_BIT_MULTI       = 0x10,   // type II : lecture/écriture multi-secteurs
};

// --- Condition d'un Force Interrupt (type IV) -------------------------------
// [B] WD177X-00 p. 1-6, p. 1-16 : I2 = à chaque impulsion d'index, I3 = immédiate ; I0 et I1
// sont sans usage sur 1770/1772.
enum : uint8_t { INT_COND_IP = 0x04, INT_COND_IMMEDIATE = 0x08 };

// --- Sources d'IRQ (cf. Hatari FDC_IRQ_SOURCE_*) ----------------------------
enum : uint8_t {
    IRQ_COMPLETE = 1, IRQ_INDEX = 2, IRQ_FORCED = 4, IRQ_HDC = 8, IRQ_OTHER = 16,
};

// --- Codes de retour de la recherche de secteur -----------------------------
enum { RET_OK = 0, RET_NO_DRIVE = -1 };

// --- Identifiants de commande (FDC.Command) ---------------------------------
enum {
    CMD_NULL = 0, CMD_RESTORE, CMD_SEEK, CMD_STEP,
    CMD_READSECTORS, CMD_WRITESECTORS,
    CMD_READADDRESS, CMD_READTRACK, CMD_WRITETRACK, CMD_MOTOR_STOP,
};

// --- Sous-états de la machine à états (FDC.CommandState) ---------------------
enum {
    RUN_NULL = 0,
    // RESTORE
    RUN_RE_SEEK0, RUN_RE_SEEK0_SPINUP, RUN_RE_SEEK0_MOTORON, RUN_RE_SEEK0_LOOP,
    RUN_RE_VERIFY, RUN_RE_VERIFY_HEAD, RUN_RE_VERIFY_NEXT, RUN_RE_VERIFY_CHECK, RUN_RE_COMPLETE,
    // SEEK
    RUN_SE_TOTRACK, RUN_SE_TOTRACK_SPINUP, RUN_SE_TOTRACK_MOTORON,
    RUN_SE_VERIFY, RUN_SE_VERIFY_HEAD, RUN_SE_VERIFY_NEXT, RUN_SE_VERIFY_CHECK, RUN_SE_COMPLETE,
    // STEP
    RUN_ST_ONCE, RUN_ST_ONCE_SPINUP, RUN_ST_ONCE_MOTORON,
    RUN_ST_VERIFY, RUN_ST_VERIFY_HEAD, RUN_ST_VERIFY_NEXT, RUN_ST_VERIFY_CHECK, RUN_ST_COMPLETE,
    // READ SECTOR
    RUN_RS_READDATA, RUN_RS_SPINUP, RUN_RS_HEADLOAD, RUN_RS_MOTORON,
    RUN_RS_NEXT, RUN_RS_CHECK, RUN_RS_TRANSFER_START, RUN_RS_TRANSFER_LOOP,
    RUN_RS_CRC, RUN_RS_MULTI, RUN_RS_RNF, RUN_RS_COMPLETE,
    // WRITE SECTOR
    RUN_WS_WRITEDATA, RUN_WS_SPINUP, RUN_WS_HEADLOAD, RUN_WS_MOTORON,
    RUN_WS_NEXT, RUN_WS_CHECK, RUN_WS_TRANSFER_START, RUN_WS_TRANSFER_LOOP,
    RUN_WS_CRC, RUN_WS_MULTI, RUN_WS_RNF, RUN_WS_COMPLETE,
    // READ ADDRESS
    RUN_RA_READADDRESS, RUN_RA_SPINUP, RUN_RA_HEADLOAD, RUN_RA_MOTORON,
    RUN_RA_NEXT, RUN_RA_TRANSFER_START, RUN_RA_TRANSFER_LOOP, RUN_RA_RNF, RUN_RA_COMPLETE,
    // READ TRACK
    RUN_RT_READTRACK, RUN_RT_SPINUP, RUN_RT_HEADLOAD, RUN_RT_MOTORON,
    RUN_RT_INDEX, RUN_RT_TRANSFER_LOOP, RUN_RT_COMPLETE,
    // WRITE TRACK
    RUN_WT_WRITETRACK, RUN_WT_SPINUP, RUN_WT_HEADLOAD, RUN_WT_MOTORON,
    RUN_WT_INDEX, RUN_WT_TRANSFER_LOOP, RUN_WT_COMPLETE,
    // MOTOR STOP
    RUN_MOTOR_STOP, RUN_MOTOR_STOP_WAIT, RUN_MOTOR_STOP_COMPLETE,
};

// --- Constantes de temps en cycles FDC (conversion BUS à l'ordonnancement) --
// [B] WD177X-00 p. 1-5 : horloge de 8 MHz, base des délais de la fiche. [B] Schéma 1040ST,
// p. PDF 3 : quartz Y2 de 32,084988 MHz en PAL, soit 8,021247 MHz ; 32,0424 en NTSC, soit 8,0106. C'est
// hors de la tolérance de 0,1 % de la p. 1-2 (et 1772-02 p. 1-28), mais dans les 1 % de la fiche
// préliminaire (p. PDF 132).
static constexpr int64_t MFM_BYTE         = 4 * 8 * 8;     // 256 cyc : 4µs/bit × 8 bits × 8 MHz ([B] p. 1-1 : 250 kbit/s en MFM)
// Tour de disquette : 300 tr/min ([B] p. 1-7), soit 1/5 s d'horloge bus — 1 604 249 cycles à
// 8,021247 MHz ([D] fdc.c:385 @ f0736b24). La rotation est MÉCANIQUE : elle suit le temps réel,
// donc le quartz choisi (neost::pacing::busHzExact, cf. cyclesPerRev).
// [A] rapporté : Hatari fdc.c:422-423 @ 36a8acf0 : 3710 µs × 8 = 29680, à l'horloge STANDARD 8 MHz d'Hatari, PAS
// au 8,021 MHz machine. Relevé d'un tiers sur STF rapporté par Hatari, 1,5 à 4 ms selon le lecteur.
// [B] p. 1-23 n'exige que tIP ≥ 20 µs : la durée vient du lecteur, la fiche ne la fixe pas.
static constexpr int64_t INDEX_PULSE_LEN  = 29680;         // 3,71 ms
static constexpr int     IP_SPIN_UP       = 6;             // tours pour atteindre la vitesse ([B] p. 1-7)
// [B] p. 1-7, 1772-02 p. 1-32 : 9 tours ; la préliminaire disait 10 (p. PDF 136).
static constexpr int     IP_MOTOR_OFF     = 9;             // tours d'inactivité → moteur off
// [B] Type II : 5 tours, 1772-02 p. 1-35 (texte) et 1-36 (organigramme). Type I : 5 tours dans le texte
// (p. 1-7, 1772-02 p. 1-32), mais « 6 index holes » dans l'organigramme (p. 1-8, 1772-02 p. 1-34).
// [D] fdc.c:416 @ 36a8acf0 : 5 partout. [F] Verify type I : tranché par la durée d'un verify raté sur un vrai 1772.
// [B] Seconde source, VLSI VL1772-02 (ASLP Data Book, 1988, p. 109 et 111) : la même contradiction, 5 et 6.
static constexpr int     IP_ADDRESS_ID    = 5;             // tours max pour trouver un champ ID
static constexpr int     MAX_TRACK        = 90;            // butée physique de la tête ([D] Hatari fdc.c:449 @ 36a8acf0 ; fiche muette, c'est le lecteur)
// [B] 1772-02 p. 1-32 : 15 ms pour E=1 et pour le verify type I (« additional 15 msec of head settling
// time »). Ses organigrammes (p. 1-35, 1-40) gardent « 30 MS », valeur du 1770 en p. 1-6 de WD177X-00 :
// déduit, un reste de cette fiche.
static constexpr int64_t HEAD_LOAD        = 8 * 15000;     // 15 ms (réf. 8 MHz : 8 cyc/µs)
// [B] p. 1-6 (colonne WD1772-00) et 1772-02 p. 1-32, r1 r0 = 00, 01, 10, 11 ; les p. 1-1 et 1-27 listent
// les mêmes 2, 3, 6 et 12 ms. La préliminaire annonçait 2, 3, 5, 6 (p. PDF 136).
static constexpr int     STEP_RATE_MS[4]  = {6, 12, 2, 3};
// Délais de préparation : la fiche ne les donne pas. [B] 1772-02 p. 1-32 : seulement DIRC valide 24 µs
// avant le premier pas ; p. 1-42 : BUSY lisible 24 µs après l'écriture d'une commande (MFM).
static constexpr int     PREPARE_TYPE_I   = 90 * 8;        // ≥ 0,09 ms ([A] rapporté : Hatari fdc.c:427-429 @ 36a8acf0, un 520 STF)
static constexpr int     PREPARE_TYPE_II  = 1 * 8;         // [D] Hatari fdc.c:430 @ 36a8acf0
static constexpr int     PREPARE_TYPE_III = 1 * 8;         // [D] Hatari fdc.c:431 @ 36a8acf0
// [F] Inconnu, Hatari aussi ([D] fdc.c:432 @ f0736b24 : « FIXME [NP] : this was not measured »).
// [A] rapporté : N. Pomarède, atari-forum t=27492 (28 janv. 2015), un STF : le STATUT est à jour 100 cycles CPU au
// plus après $D0, ce que NeoST respecte (immédiat). Fin de commande tranchée par BUSY/INTRQ mesurés après $D0 sur un vrai ST.
static constexpr int     PREPARE_TYPE_IV  = 100 * 8;
static constexpr int     CMD_COMPLETE     = 1 * 8;         // [D] Hatari fdc.c:433 @ 36a8acf0
static constexpr int     CMD_IMMEDIATE    = 0;
static constexpr int     WAIT_NO_DRIVE    = 50000;         // attente d'un lecteur/disque valide
static constexpr int     REFRESH_INDEX    = 500;           // pas de mise à jour de l'index
static constexpr int     FDC_FAST_FACTOR  = 10;            // « FDC rapide » : délais ÷ ce facteur (cf. Hatari)

// --- Disposition standard d'une piste (gaps), cf. Hatari fdc.h --------------
// [B] WD177X-00 p. 1-17 (Double Density Format) : 60×$4E, 12×$00, 3×$A1, $FE ; après l'ID, 22×$4E,
// 12×$00, 3×$A1, marque. [D] fdc.h:26-30 @ f0736b24 : mêmes valeurs, et GAP4.
static constexpr int GAP1  = 60;   // pré-gap piste (0x4e)
static constexpr int GAP2  = 12;   // pré-gap ID secteur (0x00)
static constexpr int GAP3a = 22;   // post-gap ID (0x4e)
static constexpr int GAP3b = 12;   // pré-gap données (0x00)
static constexpr int GAP4  = 40;   // post-gap données (0x4e) ; [D] fdc.h:30 @ 36a8acf0, [B] p. 1-18 : 24 au format 256 o, minimum 16
// Secteur brut 512 o (ID + données + gaps) : 614 octets.
static constexpr int RAW_SECTOR_512 = GAP2 + 3 + 1 + 6 + GAP3a + GAP3b + 3 + 1 + 512 + 2 + GAP4;
static constexpr int BYTES_PER_TRACK = 6268;  // piste DD standard ([D] Hatari fdc.c:392-411 @ 36a8acf0 ; 6250 d'après [B] p. 1-1 et 1-7 à 8 MHz)
static constexpr uint8_t SECTOR_SIZE_512 = 2; // code « taille » 512 o dans le champ ID ([B] p. 1-5)

// CRC16 CCITT (poly 0x1021, init 0xFFFF) du WD1772.
// [B] WD177X-00 p. 1-3 : G(x) = x^16 + x^12 + x^5 + 1, préchargé à un, depuis la marque d'adresse.
static uint16_t crc16(const uint8_t* buf, int n) {
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < n; ++i) {
        crc ^= uint16_t(buf[i]) << 8;
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
    return crc;
}

// Type de commande d'après les bits hauts du registre CR ([B] WD177X-00 p. 1-6, Command Summary).
static uint8_t cmdType(uint8_t cr) {
    if (!(cr & 0x80)) return 1;             // type I  : restore/seek/step
    if (!(cr & 0x40)) return 2;             // type II : read/write sector
    if ((cr & 0xf0) != 0xd0) return 3;      // type III: read addr/track, write track
    return 4;                               // type IV : force interrupt
}

// Numéro de secteur logique → offset image (.st : piste, puis face, puis secteur).
// ⚠ Renvoie un offset 64 bits : en uint32 le produit REBOUCLAIT. Un secteur 0
// (registre SR_ restauré d'un save-state forgé, ou géométrie absurde) donne
// lsn = −1 → off = $FFFFFE00, et la garde « off + 512 <= image.size() » se
// calculait ALORS en uint32 : $FFFFFE00 + 512 = 0, donc la garde PASSAIT et
// l'accès indexait l'image ~4 Go plus loin. Le 64 bits rend les gardes exactes.
// Sentinelle « pas d'offset » : assez grande pour être refusée par toutes les
// gardes, assez petite pour qu'un « off + longueur » ne reboucle pas à son tour.
static constexpr uint64_t kNoLsn = uint64_t(1) << 62;

static inline uint64_t lsnOffset(int track, int side, int sector, int spt, int sides) {
    const int64_t lsn = (int64_t(track) * sides + side) * spt + (sector - 1);
    if (lsn < 0) return kNoLsn;                          // secteur 0 / géométrie absurde
    return uint64_t(lsn) * 512u;
}

// -----------------------------------------------------------------------------
//  Détection de géométrie (port fidèle de Hatari floppy.c) — le BPB du secteur
//  de boot est souvent FAUX sur les disquettes de jeux/cracks (Xenon 2 : faces=1
//  au lieu de 2 ; Epic : BPB entièrement bidon ; Super Hang-On : 9 spt au lieu
//  de 10). Hatari recoupe le BPB avec la TAILLE RÉELLE de l'image et recalcule
//  spt/faces en cas d'incohérence — sinon les chargements multi-secteurs lisent
//  les mauvais octets (bombes / retry infini).
// -----------------------------------------------------------------------------

// Cf. Hatari Floppy_DoubleCheckFormat ([D] floppy.c:766 @ f0736b24) : devine faces et spt
// depuis la taille de l'image quand le BPB ne colle pas.
static void doubleCheckFormat(long diskSize, int& sides, int& spt) {
    const int sidesFixed = (diskSize < 500 * 1024) ? 1 : 2;   // >500 Ko → 2 faces
    const long totalSectors = diskSize / 512;

    int sptFixed = -1;
    for (int s = 9; s <= 12 && sptFixed < 0; ++s)             // formats courants :
        for (int t = 80; t <= 84; ++t)                        // 80..84 pistes × 9..12 spt
            if (totalSectors == long(t) * s * sidesFixed) { sptFixed = s; break; }
    if (sptFixed < 0) {
        if (spt >= 5 && spt <= 48)
            sptFixed = spt;                                   // disquettes ED : BPB crédible
        else
            sptFixed = int(totalSectors / 80 / sidesFixed);   // BPB irrécupérable : 80 pistes
    }
    sides = sidesFixed;
    spt   = sptFixed;
}

// Cf. Hatari Floppy_FindDiskDetails ([D] floppy.c:840 @ f0736b24) : lit le BPB et ne lui fait
// confiance que s'il est cohérent avec la taille de l'image.
static void findDiskDetails(const std::vector<uint8_t>& image, int& spt, int& sides) {
    if (image.size() < 0x1C) return;
    int bpbSpt    = image[0x18] | (image[0x19] << 8);          // secteurs/piste
    int bpbSides  = image[0x1A] | (image[0x1B] << 8);          // faces
    const int bpbTotal = image[0x13] | (image[0x14] << 8);     // secteurs totaux

    if (bpbTotal != int(image.size() / 512) || bpbSides == 0 || bpbSides > 2 ||
        bpbSpt == 0 || bpbSpt > 48)
        doubleCheckFormat(long(image.size()), bpbSides, bpbSpt);

    spt   = bpbSpt;
    sides = bpbSides;
}

// =============================================================================
//  Décodage des formats d'image (.msa, .dim) — inchangé.
// =============================================================================

// Décompresse une image .msa (Magic Shadow Archiver) en image .st brute.
// En-tête (mots big-endian) : 0E0F, secteurs/piste, faces-1, piste début, fin.
// Chaque piste : un mot de longueur ; si != spt*512, flux RLE (marqueur 0xE5
// suivi de valeur + compteur mot). Cf. Hatari src/msa.c.
// Le fichier se PRÉSENTE-t-il comme une .msa ? Mêmes contrôles d'en-tête que
// decodeMsa (le magic seul, 2 octets, ferait des faux positifs sur des .st
// légitimes). Sert au repli de loadImage quand la décompression échoue.
static bool looksLikeMsaHeader(const std::vector<uint8_t>& raw) {
    if (raw.size() < 10 || raw[0] != 0x0E || raw[1] != 0x0F) return false;
    const int spt   = (raw[2] << 8) | raw[3];
    const int sides = ((raw[4] << 8) | raw[5]) + 1;
    const int t0    = (raw[6] << 8) | raw[7];
    const int t1    = (raw[8] << 8) | raw[9];
    return spt >= 1 && spt <= 56 && sides >= 1 && sides <= 2 && t1 >= t0 && t1 <= 86;
}

static bool decodeMsa(const std::vector<uint8_t>& raw, std::vector<uint8_t>& out) {
    if (raw.size() < 10 || raw[0] != 0x0E || raw[1] != 0x0F) return false;
    // Avertissement RLE émis UNE FOIS par décodage (A30) : une image douteuse a
    // typiquement toutes ses pistes atteintes, et le message sortait par piste —
    // 86 lignes identiques pour un seul fichier. C'est le harnais de fuzzing qui
    // l'a rendu visible : 130 lignes par run, noyant tout le reste.
    // NEOST_QUIET_PARSERS=1 le coupe complètement : le harnais décode des dizaines
    // de milliers d'images DÉLIBÉRÉMENT corrompues, l'avertissement n'y apprend
    // rien. Un interrupteur explicite plutôt que rediriger stderr côté harnais —
    // on ne met JAMAIS en sourdine le flux où un sanitizer écrit son rapport.
    static const bool quiet = neost::env::get("NEOST_QUIET_PARSERS") != nullptr;
    bool rleWarned = quiet;
    const int spt   = (raw[2] << 8) | raw[3];
    const int sides = ((raw[4] << 8) | raw[5]) + 1;
    const int t0    = (raw[6] << 8) | raw[7];
    const int t1    = (raw[8] << 8) | raw[9];
    // Bornes Hatari (floppies/msa.c:137-140) : spt ≤ 56 (accepte HD/ED étendues,
    // l'ancien 30 rejetait une .msa ED 36 spt valide), pistes ≤ 86.
    if (spt < 1 || spt > 56 || sides < 1 || sides > 2 || t1 < t0 || t1 > 86) return false;
    const std::size_t trackBytes = static_cast<std::size_t>(spt) * 512u;
    out.clear();
    std::size_t p = 10;
    for (int track = t0; track <= t1; ++track)
        for (int s = 0; s < sides; ++s) {
            if (p + 2 > raw.size()) return false;
            const int len = (raw[p] << 8) | raw[p + 1]; p += 2;
            if (p + len > raw.size()) return false;
            if (static_cast<std::size_t>(len) == trackBytes) {        // piste non compressée
                out.insert(out.end(), raw.begin() + p, raw.begin() + p + len);
                p += len;
            } else {                                                   // piste RLE
                const std::size_t target = out.size() + trackBytes;
                const std::size_t end = p + len;
                while (p < end && out.size() < target) {
                    const uint8_t b = raw[p++];
                    if (b == 0xE5 && p + 3 <= end) {                   // run-length
                        const uint8_t val = raw[p];
                        std::size_t cnt = static_cast<std::size_t>((raw[p + 1] << 8) | raw[p + 2]); p += 3;
                        // Plafond sur ce qui reste de la piste ([D] msa.c:205-210 @ f0736b24 : « Limit
                        // length to size of track, incorrect images may overflow »).
                        // Sans lui, out dépasse target et TOUTE l'image est rejetée →
                        // repli en .st brut INSCRIPTIBLE, qui écrase le fichier source.
                        if (out.size() + cnt > target) {
                            if (!rleWarned) {
                                rleWarned = true;
                                neost::log::err("[FDC] .msa: RLE run too long → truncated "
                                                        "(dubious image ; message émis une seule fois)\n");
                            }
                            cnt = target - out.size();
                        }
                        out.insert(out.end(), cnt, val);
                    } else {
                        out.push_back(b);
                    }
                }
                if (out.size() != target) return false;                // piste mal décodée
            }
        }
    return true;
}

// Détecte/décharge une image .DIM : 32 octets d'en-tête suivis du contenu disque
// BRUT, identique à une .st (cf. Hatari floppies/dim.c DIM_ReadDisk). On valide
// l'en-tête comme Hatari — ID 'BB', offset 0x03 = 0 (non compressée) et offset
// 0x0A = 0 (piste de début 0) — puis on retire les 32 octets.
static bool decodeDim(const std::vector<uint8_t>& raw, std::vector<uint8_t>& out) {
    if (raw.size() < 32 + 512) return false;                  // en-tête + ≥ 1 secteur
    if (raw[0x00] != 0x42 || raw[0x01] != 0x42) return false; // ID 'BB'
    if (raw[0x03] != 0 || raw[0x0A] != 0) return false;       // toutes pistes, début piste 0
    // Hatari se contente de ces 4 octets — mais il ne les teste QUE sur un fichier
    // dont l'EXTENSION est .dim (DIM_FileNameIsDIM, floppy.c). NeoST, lui, détecte par
    // CONTENU : la même signature devient alors un piège, car $4242 est aussi
    // l'encodage de « clr.w d2 », début plausible d'un secteur de boot exécutable, et
    // les deux autres octets tombent au milieu du nom OEM / du numéro de série. Une
    // vraie .ST était ainsi montée amputée de 32 octets — donc décalée, de géométrie
    // fausse et forcée en lecture seule. On exige donc en plus que les champs de
    // géométrie soient plausibles ET qu'ils rendent compte de la taille du fichier
    // (dim.c § « .DIM FILE FORMAT » : 0x06 faces−1, 0x08 spt, 0x0C piste de fin).
    const int sides = raw[0x06] + 1, spt = raw[0x08], endTrack = raw[0x0C];
    if (sides > 2 || spt < 1 || spt > 48 || endTrack > 85) return false;
    const std::size_t expect = std::size_t(endTrack - raw[0x0A] + 1) * spt * sides * 512u;
    if (raw.size() - 32 != expect) return false;
    out.assign(raw.begin() + 32, raw.end());
    return true;
}

// .DIM « secteurs utilisés seulement » (FastCopy, réglage « Get Sectors Used » : octets
// $02 et $03 à 1). Le secteur de boot, les deux FAT et la racine (secteurs 0 à datrec−1)
// sont stockés en entier, puis seulement les clusters que la SECONDE FAT (fatrec, celle
// du TOS) marque utilisés, dans l'ordre, clsiz secteurs chacun ; libre ($000), réservé
// ($001) et défectueux ($FF0-$FF7) ne le sont pas, le reste du disque repart à zéro.
// [D] Hatari floppies/dim.c:262-306 @ 36a8acf0 (Darren Birks, d'après le désassemblage de
// FastCopy), en-tête documenté dim.c:36-90. Hatari ne compare pas la taille du fichier
// au compte des secteurs stockés ; NeoST l'exige, parce qu'il détecte par CONTENU (cf.
// decodeDim) : un fichier qui ne finit pas sur le dernier cluster utilisé n'est pas pris.
// Écart voulu : la ligne dim.c:234 @ 36a8acf0 teste la signature $42 $43 au lieu de
// $42 $42 (commit 42f3b642, 2026-11-12) et refuse ainsi toute image .dim ; non suivi.
// Monté en LECTURE SEULE : les secteurs n'ont pas d'offset fixe dans le fichier,
// writeBack ne saurait pas où écrire.
static bool decodeDimUsed(const std::vector<uint8_t>& raw, std::vector<uint8_t>& out) {
    if (raw.size() < 32 + 512) return false;
    if (raw[0x00] != 0x42 || raw[0x01] != 0x42) return false;       // ID 'BB'
    if (raw[0x02] == 0 || raw[0x03] == 0 || raw[0x0A] != 0) return false;
    const int sides = raw[0x06] + 1, spt = raw[0x08], endTrack = raw[0x0C];
    if (sides > 2 || spt < 1 || spt > 48 || endTrack > 85) return false;
    auto be16 = [&](std::size_t o) { return unsigned(raw[o]) << 8 | raw[o + 1]; };
    const unsigned recsiz = be16(0x0E), clsiz = be16(0x10), fsiz = be16(0x16),
                   fatrec = be16(0x18), datrec = be16(0x1A), numcl = be16(0x1C),
                   bflags = be16(0x1E);
    const unsigned total = unsigned(endTrack + 1) * unsigned(spt) * unsigned(sides);
    const unsigned fatEntries = fsiz * 512u * 2u / 3u;            // FAT12 : 2 entrées / 3 octets
    if (recsiz != 512 || clsiz == 0 || (bflags & 1) || fatrec == 0 || fsiz == 0
        || fatrec + fsiz > datrec || datrec + numcl * clsiz > total
        || 2u + numcl > fatEntries)
        return false;
    std::size_t src = 32u + std::size_t(datrec) * 512u;
    if (raw.size() < src) return false;
    out.assign(std::size_t(total) * 512u, 0);
    std::copy(raw.begin() + 32, raw.begin() + static_cast<std::ptrdiff_t>(src), out.begin());
    const uint8_t* fat = out.data() + std::size_t(fatrec) * 512u;
    auto entry = [&](unsigned c) -> unsigned {
        const uint8_t* e = fat + c * 3u / 2u;
        return (c & 1) ? unsigned(e[0] >> 4 | e[1] << 4) : unsigned((e[0] | e[1] << 8) & 0xFFF);
    };
    for (unsigned sec = datrec; sec < total; ++sec) {
        const unsigned c = 2u + (sec - datrec) / clsiz;
        if (c >= fatEntries) continue;
        const unsigned e = entry(c);
        if (e == 0x000 || e == 0x001 || (e >= 0xFF0 && e <= 0xFF7)) continue;
        if (src + 512u > raw.size()) return false;
        std::copy_n(raw.begin() + static_cast<std::ptrdiff_t>(src), 512, out.begin() + std::ptrdiff_t(sec) * 512);
        src += 512u;
    }
    return src == raw.size();
}

// Droit d'écriture du PROPRIÉTAIRE sur le fichier image : cf. util/HostFile.hpp.
static bool hostFileWritable(const std::string& path) { return neost::hostfile::ownerWritable(path); }

// Les QUATRE octets d'identité qu'Hatari teste ([D] floppies/dim.c:75 @ f0736b24) :
// ID 'BB', non compressée (0x03 = 0), piste de début 0 (0x0A = 0).
static bool dimSignature(const std::vector<uint8_t>& raw) {
    return raw.size() >= 32u + 512u && raw[0] == 0x42 && raw[1] == 0x42
        && raw[0x03] == 0 && raw[0x0A] == 0;
}

// Extension `ext` (avec le point, en minuscules) du chemin, sans tenir compte de la casse.
static bool hasExtension(const std::string& path, const char* ext) {
    const std::size_t n = std::strlen(ext);
    if (path.size() < n) return false;
    for (std::size_t i = 0; i < n; ++i)
        if (std::tolower(static_cast<unsigned char>(path[path.size() - n + i])) != ext[i])
            return false;
    return true;
}

// .DIM à en-tête « LÂCHE » : signature présente, mais champs de géométrie à 0 ou
// incohérents avec la taille (padding en queue). decodeDim la refuse — à raison quand
// on détecte par contenu —, et elle partait alors en RAW avec ses 32 octets d'en-tête :
// chaque secteur décalé de 32 octets, BPB illisible, disquette inutilisable. Hatari la
// monte sans broncher : DIM_ReadDisk ne teste que la signature puis retire l'en-tête
// ([D] floppies/dim.c:75-90 @ f0736b24). Ce chemin exige en plus l'EXTENSION .dim
// (comme Hatari, qui ne lit l'en-tête que d'un fichier DIM_FileNameIsDIM) : une .st
// dont le secteur de boot commence par $4242 (« clr.w d2 ») n'y entre pas. Et un
// contenu au secteur près ((taille − 32) multiple de 512), sans quoi rien ne dit
// où commencent les secteurs.
static bool decodeDimLax(const std::string& path, const std::vector<uint8_t>& raw,
                         std::vector<uint8_t>& out) {
    if (!hasExtension(path, ".dim") || !dimSignature(raw)) return false;
    if ((raw.size() - 32u) % 512u != 0) return false;
    out.assign(raw.begin() + 32, raw.end());
    return true;
}

// -----------------------------------------------------------------------------
//  Ré-encodage .MSA — port de MSA_WriteDisk / MSA_FindRunOfBytes
//  (extern/hatari/src/floppies/msa.c:275-420). Symétrique de decodeMsa ci-dessus.
// -----------------------------------------------------------------------------

// Longueur du run d'octets identiques en tête de [p, p+n). 0 = « pas de run » →
// l'appelant émet l'octet tel quel. Port littéral de MSA_FindRunOfBytes : un run de
// moins de 4 ne vaut pas ses 4 octets d'encodage et est donc refusé… SAUF si l'octet
// est le marqueur $E5, qui doit être échappé même isolé (sinon la relecture le prendrait
// pour un début de run).
static int msaFindRun(const uint8_t* p, int n) {
    const bool marker = (*p == 0xE5);
    if (n < 2) return (n == 1 && marker) ? 1 : 0;
    int run = 1;
    const uint8_t b = *p++;
    for (int i = 1; i < n; ++i) { if (*p++ != b) break; ++run; }
    if (run < 4 && !marker) run = 0;
    return run;
}

// Comprime `image` (secteurs bruts) au format .MSA complet, en-tête 10 o inclus.
// Renvoie false si la géométrie ne rend pas compte de la taille de l'image.
// Façade TESTABLE des deux décodeurs (cf. io/DiskImageCodec.hpp) : même ordre
// d'essai que Fdc::loadImage. Existe pour que le harnais de fuzzing d'A30 puisse
// atteindre des fonctions qui, sans elle, resteraient `static` — et donc hors de
// portée du seul outil capable de prouver leur bornage.
namespace diskimg {
bool decodeContainer(const std::vector<uint8_t>& raw, std::vector<uint8_t>& out) {
    // PAS de out.clear() entre les deux essais : Fdc::loadImage n'en fait pas non
    // plus (`if (decodeMsa(raw, conv)) … else if (decodeDim(raw, conv))`), et une
    // façade qui « nettoie » ce que l'appelant réel ne nettoie pas cache justement
    // la classe de bugs qu'on veut attraper — un décodeur qui refuse en laissant
    // des octets derrière lui. Constaté en écrivant le harnais : avec un clear(),
    // la mutation « plafond RLE retiré » passait inaperçue.
    if (decodeMsa(raw, out)) return true;
    if (decodeDim(raw, out)) return true;
    return decodeDimUsed(raw, out);
}
}  // namespace diskimg

static bool encodeMsa(const std::vector<uint8_t>& image, int spt, int sides,
                      std::vector<uint8_t>& out) {
    if (spt < 1 || spt > 56 || sides < 1 || sides > 2) return false;
    const std::size_t trackBytes = static_cast<std::size_t>(spt) * 512u;
    if (trackBytes == 0 || image.empty()) return false;
    const std::size_t tracks = image.size() / (trackBytes * static_cast<std::size_t>(sides));
    // L'image doit être un nombre ENTIER de pistes : sinon la dernière serait tronquée
    // et le fichier réécrit ne se relirait pas. La borne est SYMÉTRIQUE de decodeMsa
    // (piste de fin ≤ 86, index 0-based → jusqu'à 87 pistes) : la mettre à 86 rejetait
    // une .msa de 87 pistes que decodeMsa monte pourtant inscriptible → toute
    // sauvegarde y était acceptée en RAM puis JAMAIS persistée (perdue au remontage).
    if (tracks == 0 || tracks > 87 ||
        tracks * trackBytes * static_cast<std::size_t>(sides) != image.size()) return false;

    out.clear();
    out.reserve(image.size() + image.size() / 8 + 16);
    auto put16 = [&out](std::size_t at, unsigned v) {         // big-endian, en place
        out[at]     = static_cast<uint8_t>(v >> 8);
        out[at + 1] = static_cast<uint8_t>(v);
    };
    auto push16 = [&out](unsigned v) {
        out.push_back(static_cast<uint8_t>(v >> 8));
        out.push_back(static_cast<uint8_t>(v));
    };
    push16(0x0E0F);                                           // ID
    push16(static_cast<unsigned>(spt));
    push16(static_cast<unsigned>(sides - 1));
    push16(0);                                                // piste de début
    push16(static_cast<unsigned>(tracks - 1));                // piste de fin

    for (std::size_t track = 0; track < tracks; ++track)
        for (int side = 0; side < sides; ++side) {
            const uint8_t* src = image.data()
                               + trackBytes * static_cast<std::size_t>(side)
                               + trackBytes * static_cast<std::size_t>(sides) * track;
            const std::size_t lenAt = out.size();             // longueur remplie après coup
            push16(0);
            const std::size_t dataAt = out.size();
            int toGo = static_cast<int>(trackBytes);
            const uint8_t* q = src;
            while (toGo > 0) {
                int run = msaFindRun(q, toGo);
                if (run == 0) { out.push_back(*q++); run = 1; }
                else {
                    out.push_back(0xE5);                      // marqueur
                    out.push_back(*q);                        // octet répété
                    push16(static_cast<unsigned>(run));       // compteur 16 bits
                    q += run;
                }
                toGo -= run;
            }
            // Comprimée plus grosse que l'originale ? On stocke la piste TELLE QUELLE
            // ([D] msa.c:388-402 @ f0736b24) — c'est la longueur == trackBytes qui le signale au lecteur.
            if (out.size() - dataAt >= trackBytes) {
                out.resize(dataAt);
                out.insert(out.end(), src, src + trackBytes);
                put16(lenAt, static_cast<unsigned>(trackBytes));
            } else {
                put16(lenAt, static_cast<unsigned>(out.size() - dataAt));
            }
        }
    return true;
}

// Auto-test DÉTERMINISTE du couple encodeMsa/decodeMsa (aucun disque ni oracle requis).
// Le ré-encodage .MSA écrit PAR-DESSUS le fichier de l'utilisateur : si l'aller-retour
// n'est pas byte-exact, on détruit sa disquette en silence. On vérifie donc, sur des
// motifs qui couvrent chaque branche de l'encodeur, que decodeMsa(encodeMsa(x)) == x.
bool Fdc::msaSelfTest() {
    int ok = 0, fail = 0;
    // (spt, sides, tracks, nom, générateur d'octet) — les motifs visent : incompressible
    // (pire cas, force la branche « piste stockée telle quelle »), runs longs, marqueur
    // $E5 isolé (doit être échappé même seul), $E5 en run, alternance qui interdit tout
    // run, et run à cheval sur la fin de piste.
    struct Motif { const char* nom; std::function<uint8_t(std::size_t)> f; };
    const Motif motifs[] = {
        { "zeros",           [](std::size_t)   -> uint8_t { return 0x00; } },
        { "0xE5 partout",    [](std::size_t)   -> uint8_t { return 0xE5; } },
        { "0xE5 isolés",     [](std::size_t i) -> uint8_t { return (i % 7 == 0) ? 0xE5 : uint8_t(i); } },
        { "alternance",      [](std::size_t i) -> uint8_t { return (i & 1) ? 0xAA : 0x55; } },
        { "runs courts",     [](std::size_t i) -> uint8_t { return uint8_t((i / 3) & 0xFF); } },
        { "runs longs",      [](std::size_t i) -> uint8_t { return uint8_t((i / 977) & 0xFF); } },
        // Pseudo-aléatoire déterministe : incompressible, la piste doit ressortir BRUTE.
        { "incompressible",  [](std::size_t i) -> uint8_t {
              uint32_t x = uint32_t(i) * 2654435761u; x ^= x >> 13; x *= 1274126177u;
              return uint8_t(x >> 24); } },
    };
    const struct { int spt, sides, tracks; } geos[] = {
        { 9, 2, 80 },     // 720 Ko standard
        { 9, 1, 80 },     // simple face
        { 10, 2, 82 },    // 820 Ko (démos)
        { 18, 2, 80 },    // HD 1,44 Mo
        { 36, 2, 80 },    // ED
        { 9, 2, 1 },      // cas limite : une seule piste
        { 9, 2, 87 },     // cas limite HAUT : 87 pistes = max que decodeMsa accepte
                          // (piste de fin 86, 0-based) — encodeMsa doit le persister
                          // aussi (régression « 87 pistes montées mais non sauvables »).
    };
    for (const auto& g : geos)
        for (const auto& m : motifs) {
            const std::size_t n = std::size_t(g.spt) * 512u * std::size_t(g.sides)
                                * std::size_t(g.tracks);
            std::vector<uint8_t> src(n);
            for (std::size_t i = 0; i < n; ++i) src[i] = m.f(i);
            std::vector<uint8_t> enc, dec;
            if (!encodeMsa(src, g.spt, g.sides, enc)) {
                neost::log::err("[msa-selftest] FAIL encode %d spt/%d sides/%d tracks \"%s\"\n",
                                g.spt, g.sides, g.tracks, m.nom); ++fail; continue;
            }
            if (!decodeMsa(enc, dec)) {
                neost::log::err("[msa-selftest] FAIL decode %d spt/%d sides/%d tracks \"%s\" "
                                        "(%zu B encoded)\n", g.spt, g.sides, g.tracks, m.nom, enc.size());
                ++fail; continue;
            }
            if (dec != src) {
                std::size_t at = 0; while (at < dec.size() && at < src.size() && dec[at] == src[at]) ++at;
                neost::log::err("[msa-selftest] FAIL round-trip %d spt/%d sides/%d tracks "
                                        "\"%s\": %zu B != %zu B, first mismatch at %zu\n",
                                g.spt, g.sides, g.tracks, m.nom, dec.size(), src.size(), at);
                ++fail; continue;
            }
            ++ok;
        }
    // --- Phase 2 : le VRAI chemin fichier (montage → écriture → remontage) ---------
    // La phase 1 ne teste que le codec en mémoire. Ici on vérifie ce qui casse pour de
    // bon : qu'une .msa/.dim se monte INSCRIPTIBLE (le bit WPRT ne doit plus dépendre du
    // format), que writeBack met le fichier à jour dans son conteneur, et qu'un
    // remontage relit bien l'octet écrit.
    {
        const char* td = neost::env::get("TMPDIR");
        const std::string dir = (td && *td) ? std::string(td) : std::string("/tmp");
        const int spt = 9, sides = 2, tracks = 80;
        std::vector<uint8_t> src(std::size_t(spt) * 512u * sides * tracks);
        for (std::size_t i = 0; i < src.size(); ++i) src[i] = uint8_t((i / 512) ^ (i & 0xFF));

        struct Cas { const char* nom; int format; };
        const Cas cas[] = { { ".msa", FloppyDisk::FMT_MSA }, { ".dim", FloppyDisk::FMT_DIM } };
        for (const Cas& c : cas) {
            const std::string path = dir + "/neost_selftest" + c.nom;
            std::vector<uint8_t> file;
            if (c.format == FloppyDisk::FMT_MSA) {
                if (!encodeMsa(src, spt, sides, file)) {
                    neost::log::err("[msa-selftest] FAIL file %s: encoding\n", c.nom);
                    ++fail; continue;
                }
            } else {                                   // .dim : en-tête 32 o + secteurs bruts
                file.assign(32, 0);
                file[0x00] = file[0x01] = 0x42; file[0x03] = 0; file[0x06] = uint8_t(sides - 1);
                file[0x08] = uint8_t(spt); file[0x0A] = 0; file[0x0C] = uint8_t(tracks - 1);
                file.insert(file.end(), src.begin(), src.end());
            }
            { std::ofstream o(neost::u8::path(path), std::ios::binary | std::ios::trunc);
              o.write(reinterpret_cast<const char*>(file.data()), std::streamsize(file.size())); }

            // Sur le lecteur B, pour ne pas déranger un éventuel disque en A.
            if (!loadImage(path, 1)) {
                neost::log::err("[msa-selftest] FAIL %s: mount refused\n", c.nom);
                ++fail; std::remove(path.c_str()); continue;
            }
            FloppyDisk& dk = drive_[1];
            if (dk.writeProtect) {                     // LE bug d'origine
                neost::log::err("[msa-selftest] FAIL %s: mounted WRITE-PROTECTED "
                                        "(the format must no longer force WPRT)\n", c.nom);
                ++fail;
            } else if (dk.image != src) {
                neost::log::err("[msa-selftest] FAIL %s: mounted content != source\n", c.nom);
                ++fail;
            } else {
                // Écriture d'un secteur au milieu de l'image, puis recopie hôte.
                const uint64_t off = 40ull * spt * sides * 512ull + 3ull * 512ull;
                for (int i = 0; i < 512; ++i) dk.image[off + i] = uint8_t(0xA0 + (i & 0x0F));
                writeBack(dk, off, 512u);
                std::vector<uint8_t> attendu = dk.image;
                eject(1);
                if (!loadImage(path, 1)) {
                    neost::log::err("[msa-selftest] FAIL %s: remount refused\n", c.nom);
                    ++fail;
                } else if (drive_[1].image != attendu) {
                    std::size_t at = 0; const auto& g = drive_[1].image;
                    while (at < g.size() && at < attendu.size() && g[at] == attendu[at]) ++at;
                    neost::log::err("[msa-selftest] FAIL %s: write not persisted "
                                            "(first mismatch at %zu, expected %02x got %02x)\n", c.nom, at,
                                    at < attendu.size() ? attendu[at] : 0,
                                    at < g.size() ? g[at] : 0);
                    ++fail;
                } else {
                    neost::log::err("[msa-selftest] file %s: writable mount + "
                                            "persisted write OK\n", c.nom);
                    ++ok;
                }
            }
            eject(1);
            std::remove(path.c_str());
        }
    }

    neost::log::err("[msa-selftest] %d OK, %d FAIL\n", ok, fail);
    return fail == 0;
}

bool Fdc::sameHostFile(const std::string& a, const std::string& b) {
    return neost::hostfile::sameFile(a, b);
}

// Fichier compagnon des écritures STX/IPF/CTR (cf. Hatari STX_FileNameToSave) : extension
// .stx, .ipf ou .ctr remplacée par .wd1772. Deux versions du même nom de base
// partagent donc le même compagnon.
static std::string wd1772Companion(const std::string& path) {
    std::string out = path;
    if (hasExtension(out, ".stx") || hasExtension(out, ".ipf") || hasExtension(out, ".ctr")) out.resize(out.size() - 4);
    return out + ".wd1772";
}

static bool hasStxSignature(const uint8_t* data, std::size_t size) {
    return size > 4 && std::memcmp(data, "RSY\0", 4) == 0;
}

static bool shareFloppyCompanion(const std::string& image, const std::string& companion,
                                const std::string& otherImage, const std::string& otherCompanion) {
    return Fdc::sameHostFile(companion, otherCompanion)
        || Fdc::sameHostFile(companion, otherImage)
        || Fdc::sameHostFile(otherCompanion, image);
}

std::string Fdc::imageCompanionPath(const std::string& path) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) return {};
    std::ifstream file(neost::u8::path(path), std::ios::binary);
    uint8_t header[12];
    file.read(reinterpret_cast<char*>(header), sizeof header);
    const auto size = static_cast<std::size_t>(file.gcount());
    if (hasStxSignature(header, size) || ipf::hasCapsHeader(header, size)) return wd1772Companion(path);
    return {};
}

bool Fdc::loadImage(const std::string& path, int drive) {
    return loadImage(path, drive, false);
}

bool Fdc::loadImage(const std::string& path, int drive, bool probe) {
    FloppyDisk& dk = drive_[drive & 1];
    // UNE image, UN lecteur. Le même fichier dans A et dans B donnait deux copies en
    // mémoire réécrivant chacune le même fichier hôte : en .msa, chaque écriture
    // ré-encode tout le fichier depuis SA copie et efface celles de l'autre lecteur ; en
    // .st, chaque lecteur garde une FAT périmée ; en STX, les deux partagent le .wd1772.
    // Refus, comme Hatari ([D] floppy.c:403-408 @ f0736b24, « Cannot insert same floppy
    // to multiple drives »). La garde est ICI, avant tout effet, pour que chaque frontal
    // en profite : elle ne vivait que dans la GUI, si bien que --disk X --diskb X, la
    // commande « insert » du serveur, diskb= au démarrage ou le web passaient. Un
    // compagnon .wd1772 commun est refusé plus bas, après identification du format.
    const FloppyDisk& other = drive_[(drive & 1) ^ 1];
    if (sameHostFile(path, other.path)) {
        neost::log::err("[FDC] refused: %s is already in drive %c "
                                "(one image cannot be in both drives)\n",
                        path.c_str(), (drive & 1) ? 'A' : 'B');
        return false;
    }
    const bool wasPresent = dk.present();   // disque déjà monté → échange à chaud
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) { neost::log::err("[FDC] image not found: %s\n", path.c_str()); return false; }
    const std::streamsize n = f.tellg();
    // tellg() peut renvoyer -1 (taille indéterminable) OU 2^63-1 (répertoire sous
    // Linux, qui N'EST PAS -1) → allocation géante. Seul un conteneur CAPS peut
    // dépasser la borne usuelle : le CTR peut stocker cinq tours par piste.
    constexpr std::streamsize kMaxImage = 8 * 1024 * 1024;
    constexpr std::streamsize kMaxCaps = 64 * 1024 * 1024;
    std::streamsize limit = kMaxImage;
    if (n > kMaxImage && n <= kMaxCaps) {
        uint8_t header[12];
        f.seekg(0);
        if (f.read(reinterpret_cast<char*>(header), sizeof header) && ipf::hasCapsHeader(header, sizeof header))
            limit = kMaxCaps;
    }
    if (n <= 0 || n > limit) {
        neost::log::err("[FDC] invalid image (%lld B, max %lld B): %s\n",
                        static_cast<long long>(n), static_cast<long long>(limit), path.c_str());
        return false;
    }
    f.seekg(0);
    std::vector<uint8_t> raw(static_cast<std::size_t>(n));
    f.read(reinterpret_cast<char*>(raw.data()), n);
    // Lecture COURTE contrôlée (E/S défaillante, fichier tronqué entre le tellg et le
    // read, support amovible retiré) : sans ce test l'image était complétée de zéros en
    // silence et montée comme valide — le joueur voyait une disquette illisible sans
    // savoir pourquoi. StxImage::loadWd1772 fait déjà ce contrôle.
    if (f.gcount() != n) {
        neost::log::err("[FDC] incomplete read (%lld/%lld B): %s\n",
                        static_cast<long long>(f.gcount()), static_cast<long long>(n), path.c_str());
        return false;
    }

    const bool isCaps = ipf::hasCapsHeader(raw.data(), raw.size());
    const bool isStx = hasStxSignature(raw.data(), raw.size());
    const bool isStt = StxImage::hasSttSignature(raw.data(), raw.size());
    if (!isStt && hasExtension(path, ".stt")) {
        neost::log::err("[FDC] unreadable STT header: %s — not mounted.\n", path.c_str());
        return false;
    }
    if (probe && (isCaps || isStx || isStt)) return false;
    std::string companion = (isCaps || isStx) ? wd1772Companion(path) : std::string();
    if (sameHostFile(path, companion)
        || shareFloppyCompanion(path, companion, other.path, other.wd1772Path)) {
        neost::log::err("[FDC] refused: %s would share a companion file with another floppy file\n",
                        path.c_str());
        return false;
    }

    // IPF décrit des cellules MFM, CTR les échantillonne. Les deux passent
    // par le lecteur WD1772 d'ipf::toStx avant le montage sur le chemin STX.
    const char* fmt = nullptr;
    std::unique_ptr<StxImage> stx;
    if (isCaps) {
        std::vector<ipf::CellTrack> cells;
        ipf::Info info;
        std::string err;
        if (!ipf::decode(raw, cells, &info, &err)) {
            neost::log::err("[FDC] unreadable CAPS image (%s): %s — not mounted.\n",
                            err.c_str(), path.c_str());
            return false;
        }
        fmt = info.ctRaw ? "CTR" : "IPF";
        ipf::StxStats st;
        unsigned turns = 1;
        for (const auto& track : cells) turns = std::max(turns, unsigned(track.otherTurns.size() + 1));
        for (unsigned turn = 0; turn < turns; ++turn) {
            std::vector<uint8_t> blob;
            std::vector<ipf::TrackRev> revs;
            auto image = std::make_unique<StxImage>();
            if (!ipf::toStx(cells, blob, &revs, turn == 0 ? &st : nullptr, turn)
                || !image->parse(std::move(blob))) {
                neost::log::err("[FDC] unreadable %s track in revolution %u: %s — not mounted.\n",
                                fmt, turn + 1, path.c_str());
                return false;
            }
            for (auto& r : revs)
                if (auto* t = image->findTrack(r.cylinder, r.head)) {
                    t->revolutionBytes = uint16_t(r.bytes);
                    t->capturedDensity = r.capturedDensity;
                    t->capturedTrackCycles = std::move(r.readTrackCycles);
                    t->capturedTrackStable = std::move(r.readTrackStable);
                    for (const auto& weak : r.weakFields) {
                        if (weak.sector >= t->sectors.size()) continue;
                        auto& sector = t->sectors[weak.sector];
                        sector.checkWeakCrc = true;
                        sector.weakCrcSeed = weak.seed;
                        sector.weakCrcSuffix = weak.suffix;
                        sector.weakCrcStable = weak.stable;
                    }
                }
            if (turn == 0) stx = std::move(image);
            else stx->appendCapture(std::move(image));
        }
        neost::log::err("[FDC] %s: %d tracks, %u sampled revolutions max, %d sector IDs on the first"
                                " (%d bad ID CRC, %d no data, %d bad data CRC, %d deleted,"
                                " %d weak, %d timed)\n",
                        fmt, st.tracks, turns, st.sectors, st.idCrcErrors,
                        st.noData, st.dataCrcErrors, st.deleted, st.fuzzySectors, st.timedSectors);
    } else if (isStx || isStt) {
        fmt = isStt ? "STT" : "STX";
        stx = std::make_unique<StxImage>();
        if (!stx->parse(std::move(raw))) {
            neost::log::err("[FDC] unreadable %s image: %s — not mounted.\n", fmt, path.c_str());
            return false;
        }
    }

    if (stx) {
        dk.hostWriteBack = true;
        touchMedia(dk);
        dk.image.clear();
        dk.stOverride.clear();
        dk.host = std::make_shared<HostMedia>();
        dk.writePending = false;
        dk.imgType = FloppyDisk::IMG_STX;
        dk.sides   = stx->sides();
        const int tps = stx->tracksPerSide();
        dk.stx     = std::move(stx);
        // Pour IPF/CTR, la STX décodée ne permet pas de reconnaître le
        // fichier source : garder le conteneur CAPS d'origine.
        if (isCaps) dk.host->image = std::move(raw);
        else dk.host->image = dk.stx->baseBytes();
        dk.raw     = false;
        dk.path    = path;
        if (sched_) {                            // changement de média à chaud (cf. plus bas)
            if (wasPresent) transitionSetState(drive, FloppyDisk::TRANS_EJECT);
            transitionSetState(drive, FloppyDisk::TRANS_INSERT);
        }
        // Écritures en overlay (persistées dans le .wd1772), mais la languette suit les
        // droits du fichier image, comme pour une .st : Hatari applique le même
        // Floppy_IsWriteProtected à tous les formats, STX compris ([D] floppy.c:205-225
        // @ f0736b24, mode automatique : stat() de sFileName). Une .stx mise en lecture
        // seule par l'utilisateur restait inscriptible — et son .wd1772 grossissait.
        dk.writeProtect = !hostFileWritable(path);
        dk.writeProtectTab = false;
        // Fichier compagnon des écritures (cf. Hatari STX_FileNameToSave) : on
        // remplace l'extension .stx (ou .ipf) par .wd1772 et on recharge les
        // overlays d'une session précédente s'il existe. L'IPF elle-même n'est
        // JAMAIS réécrite.
        dk.wd1772Path = std::move(companion);
        if (!isStt && dk.stx->loadWd1772(dk.wd1772Path))
            neost::log::err("[FDC] writes restored: %s (%zu sector(s), %zu track(s))\n",
                            dk.wd1772Path.c_str(), dk.stx->saveSectors.size(), dk.stx->saveTracks.size());
        dk.host->companion = dk.stx->hostCompanion();
        // TRCK/NTRK peut changer la longueur du tour ou recréer une face.
        // La phase d'index doit utiliser la densité de cette vue finale.
        dk.sides = dk.stx->sides();
        updateFloppyDensity(drive & 1);
        // Hatari FDC_InsertFloppy : chaque nouveau média reçoit sa propre phase, même
        // lors d'un remplacement à chaud moteur déjà lancé (même bloc que la branche .ST).
        if ((drive & 1) == driveSel_) {
            invalidateMediaTransfer();
            indexTime_ = 0;
            if (str_ & STR_MOTOR) indexInit();
        }
        if (!neost::log::verbose())
            neost::log::err("[disk] %c: %s\n", drive & 1 ? 'B' : 'A', neost::log::baseName(path).c_str());
        else neost::log::err("[FDC] drive %c: %s (%s, %d tracks, %d side(s))\n",
                     drive & 1 ? 'B' : 'A', path.c_str(), fmt, tps, dk.sides);
        return true;
    }

    // Décoder dans un tampon avant de remplacer la disquette montée. Un conteneur
    // MSA compressé peut tenir dans moins de 512 octets sur l'hôte.
    std::vector<uint8_t> conv;
    auto logicalFormat = FloppyDisk::FMT_ST;
    bool fixedLayout = true;
    if (decodeMsa(raw, conv)) {
        logicalFormat = FloppyDisk::FMT_MSA;
        if (!probe && neost::log::verbose())
            neost::log::err("[FDC] .msa image decompressed: %s\n", path.c_str());
    } else if (decodeDim(raw, conv)) {
        logicalFormat = FloppyDisk::FMT_DIM;
        if (!probe) neost::log::err("[FDC] .dim image (32 B header stripped): %s\n", path.c_str());
    } else if (decodeDimUsed(raw, conv)) {
        logicalFormat = FloppyDisk::FMT_DIM;
        fixedLayout = false;
        neost::log::err("[FDC] .dim image with used sectors only (FastCopy), rebuilt from "
                        "its FAT, mounted READ-ONLY: %s\n", path.c_str());
    } else if (decodeDimLax(path, raw, conv)) {
        // En-tête lâche : contenu au bon offset, mais LECTURE SEULE (dk.raw = false
        // neutralise writeBack et force WPRT plus bas). Un en-tête qui ne rend pas
        // compte de la taille ne garantit pas que la queue du fichier soit de la piste :
        // on ne réécrit pas un fichier qu'on ne comprend qu'à moitié.
        logicalFormat = FloppyDisk::FMT_DIM;
        fixedLayout = false;
        neost::log::err("[FDC] %s: .dim header with inconsistent geometry — 32 B header "
                                "stripped, mounted READ-ONLY\n", path.c_str());
    } else {
        if (raw.size() < 512) {
            neost::log::err("[FDC] image has no complete sector: %s — not mounted.\n",
                            path.c_str());
            return false;
        }
        // Un en-tête .msa PLAUSIBLE (mêmes contrôles que decodeMsa) qui ne se décode
        // pas ne doit surtout pas repartir en « .st brut inscriptible » : dk.raw
        // réactiverait writeBack, qui recopierait des secteurs bruts par-dessus le
        // fichier .msa source et le détruirait. dk.raw = false neutralise writeBack
        // ET force dk.writeProtect (plus bas).
        const bool msaLike = looksLikeMsaHeader(raw);
        // MÊME raisonnement pour le .dim : depuis que decodeDim exige une géométrie
        // d'en-tête cohérente, il REJETTE des images qu'Hatari monte sans broncher
        // (padding en queue, champs à 0 — il n'inspecte jamais ces champs). Sans cette
        // garde, une telle image repartait en « .st brut INSCRIPTIBLE » et writeBack
        // recopiait les secteurs invités par-dessus le fichier .dim source, DÉCALÉS de
        // 32 octets : destruction silencieuse du fichier de l'utilisateur.
        // Les QUATRE octets d'identité d'Hatari ([D] dim.c:75 @ f0736b24), pas seulement « BB » : $4242
        // est aussi l'encodage de « clr.w d2 », début plausible d'un secteur de boot —
        // sniffer 2 octets mettait des .ST parfaitement valides en LECTURE SEULE, et les
        // sauvegardes en jeu cessaient de persister sans le moindre message.
        // Idem pour un .dim « secteurs utilisés » (octets $02 et $03 à 1) que decodeDimUsed
        // refuse : monté brut et inscriptible, writeBack l'écraserait.
        const bool dimLike = dimSignature(raw)
            || (raw.size() >= 32u + 512u && raw[0] == 0x42 && raw[1] == 0x42
                && raw[0x02] == 1 && raw[0x03] == 1 && raw[0x0A] == 0);
        conv = std::move(raw);
        fixedLayout = !msaLike && !dimLike;
        if (msaLike)
            neost::log::err("[FDC] %s: .msa header but decompression failed — "
                                    "mounted RAW and READ-ONLY (dubious image)\n", path.c_str());
        else if (dimLike)
            neost::log::err("[FDC] %s: .dim header but inconsistent geometry — "
                                    "mounted RAW and READ-ONLY (dubious image)\n", path.c_str());
    }

    dk.hostWriteBack = true;
    touchMedia(dk);
    dk.imgType = FloppyDisk::IMG_ST;
    dk.stx.reset();
    dk.wd1772Path.clear();
    dk.stOverride.clear();
    dk.host = std::make_shared<HostMedia>();
    dk.warnedTracks = false;
    dk.raw = fixedLayout;
    dk.imgFormat = logicalFormat;
    dk.image = std::move(conv);
    if (dk.raw && !probe) dk.host->image = dk.image;
    dk.writePending = false;
    if (logicalFormat == FloppyDisk::FMT_MSA) {
        dk.msaSpt = (raw[2] << 8) | raw[3];
        dk.msaSides = ((raw[4] << 8) | raw[5]) + 1;
        dk.host->container = std::move(raw);
    } else if (dk.raw && logicalFormat == FloppyDisk::FMT_DIM) {
        dk.host->container.assign(raw.begin(), raw.begin() + 32);
    }

    // Géométrie : BPB recoupé avec la taille réelle de l'image (cf. Hatari
    // Floppy_FindDiskDetails) — le BPB seul est souvent faux sur les cracks.
    refreshImageGeometry(dk);
    dk.path = path;

    // Changement de média à chaud (cf. Hatari Floppy_DriveTransitionSetState) :
    //  - échange à chaud → phase d'ÉJECTION (force WPRT le temps de la fenêtre) ;
    //  - premier montage (boot) → simple INSERTION, qui ne force PAS WPRT.
    if (sched_) {
        if (wasPresent) transitionSetState(drive, FloppyDisk::TRANS_EJECT);
        transitionSetState(drive, FloppyDisk::TRANS_INSERT);
    }

    // Write-protect auto-détecté d'après les permissions du fichier (cf. Hatari
    // floppy.c:Floppy_IsWriteProtected, mode « automatic » : le réglage et stat(),
    // JAMAIS le format d'image). Les .msa/.dim ne sont donc plus protégées du seul
    // fait de leur format : writeBack sait désormais les ré-écrire (MSA_WriteDisk /
    // en-tête .dim préservé). Auparavant ce drapeau ne bloquait pas que la recopie
    // hôte — il pilote le bit WPRT du WD1772 (updateWriteSectors/updateWriteTrack et
    // le statut type I) — si bien que sur toute .msa/.dim les sauvegardes en jeu, les
    // high-scores et les écritures depuis le bureau échouaient « disque protégé »
    // alors que la même disquette en .st fonctionnait.
    // `!dk.raw` subsiste pour le seul cas où l'on ne SAIT PAS réécrire sans risque :
    // en-tête .msa/.dim reconnu mais indécodable, ou .dim à en-tête lâche. Y écrire
    // détruirait le fichier (les STX ont leur propre branche, plus haut).
    dk.writeProtect = !dk.raw || !hostFileWritable(path);
    dk.writeProtectTab = false;

    // Densité déduite de la géométrie (18 spt → HD 1,44 Mo, 36 spt → ED) — sur
    // Mega STE et TT AJAX, TOS doit accorder $FF860E à cette densité pour lire le disque.
    updateFloppyDensity(drive & 1);
    // Hatari FDC_InsertFloppy : chaque nouveau média reçoit sa propre phase,
    // même lors d'un remplacement à chaud moteur déjà lancé.
    if ((drive & 1) == driveSel_) {
        invalidateMediaTransfer();
        indexTime_ = 0;
        if (str_ & STR_MOTOR) indexInit();
    }
    if (probe) return true;
    if (!neost::log::verbose())
        neost::log::err("[disk] %c: %s\n", drive & 1 ? 'B' : 'A', neost::log::baseName(path).c_str());
    else neost::log::err("[FDC] drive %c: %s (%zu KB, %d sectors/track, %d sides%s%s)\n",
                 drive & 1 ? 'B' : 'A', path.c_str(), dk.image.size() / 1024, dk.spt, dk.sides,
                 dk.density == 4 ? ", ED" : dk.density == 2 ? ", HD" : "",
                 dk.writeProtect ? ", write-protected" : "");
    return true;
}

void Fdc::eject(int drive) {
    FloppyDisk& dk = drive_[drive & 1];
    touchMedia(dk);
    const bool wasPresent = dk.present();
    dk.image.clear();
    dk.host = std::make_shared<HostMedia>();
    dk.writePending = false;
    dk.stx.reset();
    dk.stOverride.clear();
    dk.imgType = FloppyDisk::IMG_ST;
    dk.path.clear();
    dk.wd1772Path.clear();
    dk.writeProtect = false;
    dk.writeProtectTab = false;
    // FDC_EjectFloppy coupe immédiatement l'index du lecteur éjecté.
    // Sans cela, STR expose encore le créneau de la dernière impulsion.
    if ((drive & 1) == driveSel_) {
        invalidateMediaTransfer();
        indexTime_ = 0;
    }
    // Éjection à chaud : on force WPRT pendant la fenêtre de transition (cf. Hatari
    // Floppy_DriveTransitionSetState, STATE_EJECT). Une éjection « à vide » n'arme rien.
    if (wasPresent && sched_) {
        transitionSetState(drive, FloppyDisk::TRANS_EJECT);
    }
    neost::log::err("[FDC] drive %c ejected\n", drive & 1 ? 'B' : 'A');
}

// =============================================================================
//  Reset matériel — port de Hatari FDC_Reset ([D] fdc.c:1189 @ f0736b24) : registres WD1772,
//  machine à états, IRQ et DMA/FIFO remis au repos. Les images montées et la
//  position PHYSIQUE des têtes (headTrack) survivent, comme sur le vrai matériel.
//  [B] WD177X-00 p. 1-2 : MR réinitialise la puce et le registre d'état, rien de plus précis ;
//  [A] rapporté : STR=0 et SR=1 après un reset, Hatari fdc.c:1192 @ 36a8acf0 (« verified on a real STF ») ;
//  CR=0 et TR/DR gardés à chaud viennent d'Hatari sans mesure. Tête : mécanique, fiche muette.
//  [B] DMA au reset, HW Spec 1986 p. PDF 7 (§ 2.3) : adresse et compteur de secteurs à zéro, statut à un,
//  registre de mode « not affected ». ⚠ Ici le mode passe à 0, comme chez Hatari (grade D) : écart sans effet visible, le
//  registre est en écriture seule.
// =============================================================================
void Fdc::reset(bool cold) {
    // Un reset machine annule aussi le paquet et la phase de données ACSI en
    // vol. Le simple toggle du bit DMA 8 reste, lui, un resetCommand() limité
    // au statut (voir dmaResetFifo), conformément au comportement matériel.
    acsi_.reset();
    cr_  = 0;
    str_ = 0;
    sr_  = 1;
    fdcConvRem_ = -1;
    statusTypeI_ = false;
    if (cold) {                    // à froid seulement : TR/DR + mot $FF8604 rémanent ([D] fdc.c:1201-1207 @ f0736b24)
        tr_ = 0;
        dr_ = 0;
        ff8604recent_ = 0;
    }
    // Densité $FF860E du Mega STE : DD après tout reset, bouton et instruction RESET compris.
    // [B] Équations d'Atari de la PAL U407 (C301909-001, CLKCTL16.DOC, archive.org atari-hq-archive-1, sha256
    // 5c387199…) : « GLOBAL.RSTF = /XRESET » remet FDDS et FCCSEL à 0 ; XRESET suit la mise sous tension et le bouton
    // (schéma Mega STE rév. 2, 25 avril 1990, f. 2 et 4/11). [D] Hatari ne la remet jamais à zéro (fdc.c:1189-1240
    // @ f0736b24). TT et Falcon, dont le latch est ailleurs : à froid seulement.
    if (cold || bus_.machine == MachineType::MegaSte) densityMode_ = 0;
    stepDir_ = 1;
    if (cold) ttDiskChanged_ = true;
    updateTtDiskChange();

    command_      = 0;             // CMD_NULL : plus de commande en vol
    commandState_ = 0;
    commandType_  = 0;
    replaceCommandPossible_ = false;
    delayIndexPaced_ = false;
    interruptCond_ = 0;
    irqSignal_     = 0;            // efface aussi une éventuelle IRQ « forcée »
    setIntrqLine(false);           // propage vers GPIP5 (FDC_ClearIRQ)

    // Rotation : les positions d'index sont perdues (moteur coupé) et le compteur
    // de tours repart de zéro (spin-up complet à la prochaine commande).
    // [D] fdc.c:1218-1222 @ f0736b24.
    indexCounter_ = 0;
    indexTime_    = 0;

    // DMA : statut « pas d'erreur, compteur 0 », mode 0, FIFO et tampon vidés.
    dmaResetFifo();                // efface aussi l'erreur DMA
    dmaMode_ = 0;
    dmaAddr_ = 0;                  // [B] HW Spec 1986 p. PDF 7 (§ 2.3) : adresse à zéro au reset
    bufferReset();

    // Une commande datée en vol ne doit pas survivre au reset (sinon la machine à
    // états reprendrait PENDANT le boot avec des adresses DMA périmées).
    if (sched_) {
        sched_->cancel(Scheduler::FDC);
        sched_->cancel(Scheduler::FDC_INDEX);
        sched_->cancel(Scheduler::ACSI_IRQ);
        sched_->cancel(Scheduler::SCSI_F);
    }
    // Falcon : [B] schéma rév. A feuille 7, RESET (broche 7) du 53C80 U7 sur XRESET, comme MR
    // de l'AJAX. Registres effacés sans RST sur le bus SCSI (cf. Ncr5380::resetChip).
    if (scsi_) {
        scsi_->resetChip();
        syncFalconScsiIrq();
    }
}

// =============================================================================
//  Sélection lecteur/face (port A du PSG) et géométrie.
// =============================================================================
int Fdc::currentSide() const {
    // Port A du PSG (registre 14), bit0 actif bas : 0 = face 1, 1 = face 0 ([B] HW Spec 1986 p. PDF 31).
    return (psg_.portALines() & 0x01) ? 0 : 1;
}
// Sélection lecteur : port A du PSG bit1 = A (actif bas), bit2 = B (actif bas) ([B] HW Spec 1986 p. PDF 31).
// A prioritaire si les deux : [D] fdc.c:1750-1755 @ f0736b24.
// Un lecteur débranché vaut « aucun » : Hatari teste `DriveSelSignal < 0 ||
// !Enabled` à chaque endroit où le lecteur compte (fdc.c, index, TR00, statut type I).
int Fdc::selectedDrive() const {
    int d = -1;
    if ((psg_.portALines() & 0x02) == 0) d = 0;        // A prioritaire si les deux
    else if ((psg_.portALines() & 0x04) == 0) d = 1;
    return (d >= 0 && !driveEnabled_[d]) ? -1 : d;
}

void Fdc::refreshImageGeometry(FloppyDisk& dk) {
    if (dk.imgType != FloppyDisk::IMG_ST) return;
    int spt = dk.spt, sides = dk.sides;
    findDiskDetails(dk.image, spt, sides);
    if (spt   >= 1 && spt   <= 48) dk.spt   = spt;
    if (sides >= 1 && sides <= 2)  dk.sides = sides;
}

int Fdc::sidesPerDisk(int drive) const {
    const FloppyDisk& dk = drive_[drive];
    if (dk.imgType == FloppyDisk::IMG_STX && dk.stx) return dk.stx->sides();
    return dk.sides;
}
int Fdc::tracksPerDisk(int drive) const {
    const FloppyDisk& dk = drive_[drive];
    if (dk.imgType == FloppyDisk::IMG_STX && dk.stx) return dk.stx->tracksPerSide();
    if (dk.image.empty() || dk.spt < 1 || dk.sides < 1) return 0;
    return int((dk.image.size() / 512u) / unsigned(dk.spt) / unsigned(dk.sides));
}
// Octets bruts d'une piste .ST ([D] fdc.c:410 @ f0736b24) : 6268 × facteur de densité déduit du nombre de
// secteurs/piste (cf. Hatari FDC_GetBytesPerTrack : ≥36 spt → ED ×4, ≥18 → HD ×2).
int Fdc::bytesPerTrack() const {
    const FloppyDisk& dk = drive_[driveSel_ < 0 ? 0 : driveSel_];
    // .stx : longueur RÉELLE de la piste sous la tête (dispatch comme Hatari
    // FDC_GetBytesPerTrack) — dk.spt n'est pas renseigné au montage STX et
    // gardait la valeur du média PRÉCÉDENT (bruit READ TRACK jusqu'à 4× trop
    // long après un hot-swap .st ED → .stx).
    if (dk.imgType == FloppyDisk::IMG_STX && dk.stx)
        return bytesPerTrackStx(dk.headTrack, side_);
    if (dk.spt >= 36) return BYTES_PER_TRACK * 4;
    if (dk.spt >= 18) return BYTES_PER_TRACK * 2;
    return BYTES_PER_TRACK;
}

// =============================================================================
//  Densité du média (cf. Hatari FDC_ComputeFloppyDensity / FDC_UpdateFloppyDensity).
//  Modèle : l'horloge reste comptée à 8 MHz, une piste HD porte 2× plus d'octets et le
//  débit MFM est 2× plus rapide (128 cyc/octet), la rotation (300 tr/min) ne change pas.
//  [D] fdc.c:133 @ f0736b24 : sur Mega STE c'est l'horloge FDC qui passe à 16 MHz ; ce facteur
//  en est l'équivalent, pas le WD1772 « resté à 8 MHz ». [B] WD177X-00 p. 1-1, 1-2 : muette
//  sur le HD (8 MHz, 250 kbit/s au plus).
// =============================================================================
int Fdc::computeFloppyDensity(const FloppyDisk& dk, int track, int side) const {
    int trackSize;
    if (dk.imgType == FloppyDisk::IMG_STX && dk.stx) {
        StxImage::Track* t = dk.stx->findTrack(track, side);
        if (!t)                       trackSize = BYTES_PER_TRACK;
        else if (t->writeReinterpreted) trackSize = t->writeMfmSize;   // piste réécrite (WRITE TRACK)
        else if (t->capturedDensity) return int(t->capturedDensity);
        else if (t->revolutionBytes)  trackSize = t->revolutionBytes;  // IPF : durée réelle du tour
        else if (t->pTrackImage)      trackSize = t->trackImageSize;
        else if ((t->flags & StxImage::TRACK_FLAG_SECTOR_BLOCK) == 0) trackSize = t->mfmSize / 8;
        else                          trackSize = t->mfmSize;
    } else {
        trackSize = (dk.spt >= 36) ? BYTES_PER_TRACK * 4
                  : (dk.spt >= 18) ? BYTES_PER_TRACK * 2
                  :                  BYTES_PER_TRACK;
    }
    // Marges ×1,5 / ×3 (tolèrent les variations de vitesse/mastering, cf. Hatari).
    if (trackSize > 3 * BYTES_PER_TRACK)     return 4;    // ED
    if (trackSize > BYTES_PER_TRACK * 3 / 2) return 2;    // HD
    return 1;                                             // DD
}

void Fdc::updateFloppyDensity(int drive) {
    FloppyDisk& dk = drive_[drive & 1];
    dk.density = dk.present() ? computeFloppyDensity(dk, dk.headTrack, driveDoubleSided_[drive & 1] ? side_ : 0) : 1;
}

// Facteur du lecteur sélectionné ; lecteur désélectionné en cours de transfert →
// débit DD (cf. Hatari FDC_TransferByte_FdcCycles, cas DriveSelSignal < 0).
int Fdc::densityFactor() const {
    return (driveSel_ < 0) ? 1 : drive_[driveSel_].density;
}

// Durée de n octets MFM en cycles FDC : 256/densité par octet (DD 256, HD 128).
int Fdc::transferDelay(int nbBytes) const {
    return int(int64_t(nbBytes) * MFM_BYTE / densityFactor());
}

// Octet ajouté au tampon avec le timing du débit courant (cf. FDC_Buffer_Add).
void Fdc::bufferAdd(uint8_t b) {
    buf_.push_back(b);
    bufTiming_.push_back(uint16_t(transferDelay(1)));
}

// [B] Atari TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuilles 2/4 : le MCU produit
// FCCLK (entrée CLK de l'AJAX U409) et HD A SEL (J401 broche 2).
// [C] TOS 3.06 bios/floppy.S : denselect $FF860E prend $0000 ou $0003 ;
// go2trac2 alterne les deux valeurs si le contrôleur ne lit aucun ID.
// Falcon : [B] Atari Falcon030 Service Guide C303062-001 § 2.1.6 (p. PDF 30), broche 112
// du SDMA : « FCCLK — 32 Mhz clock divided by 1, 2, or 4 as selected by the floppy density
// select register » ; § 2.3.2 : AJAX 1,44 Mo. [D] Hatari fdc.c:1968-1995 @ a03cd7c3 : même
// règle que le Mega STE (DD ⇔ $FF860E & 3 = 0, HD et ED ⇔ 3). [B] SDMA.TXT l. 599-627 : FCCLK suit
// fs1 (bit 4) et fs0 (bit 0) : 00 = 8 MHz, 01 = 16, 10 = 32 (/1, ED), 11 = arrêt ; le bit 1 n'est que la
// sortie MODE1.
// TT : [B] techpubs PGSTREAM/TEXT/MCU.TXT l. 391-418 : D0 choisit FCCLK (0 = 8, 1 = 16 MHz), D1 la
// broche FDDS ; les deux bas au reset.
bool Fdc::canHandleDensity() const {
    const bool tt = bus_.machine == MachineType::Tt;
    if (!tt && bus_.machine != MachineType::MegaSte && bus_.machine != MachineType::Falcon) return true;
    if (driveSel_ < 0) return true;
    if (tt && !bus_.ttHdFloppy()) return drive_[driveSel_].density == 1;
    if (bus_.machine == MachineType::Falcon) {
        const int fs = densityMode_ & 0x11;                      // fs1, fs0
        const int d = drive_[driveSel_].density;
        // [F] ED accepté à 16 MHz comme à 32 : le Falcon n'a pas de lecteur ED, aucun document ne dit
        //     ce qu'y ferait une telle disquette.
        return d == 1 ? fs == 0 : d == 2 ? fs == 0x01 : fs != 0 && fs != 0x11;
    }
    if (drive_[driveSel_].density == 1) return (densityMode_ & 0x03) == 0x00;
    // [B] Kit Atari C302563-001 : lecteur 1,44 Mo et AJAX, sans mode ED.
    return (!tt || drive_[driveSel_].density == 2) && (densityMode_ & 0x03) == 0x03;
}

// Longueur RÉELLE d'une piste STX (octets MFM) — cf. FDC_GetBytesPerTrack_STX. La
// rotation (cyclesPerRev) en dépend → des protections mesurent la durée du tour.
int Fdc::bytesPerTrackStx(int track, int side) const {
    const FloppyDisk& dk = drive_[driveSel_ < 0 ? 0 : driveSel_];
    if (!dk.stx) return BYTES_PER_TRACK;
    StxImage::Track* t = dk.stx->findTrack(track, side);
    if (!t) return BYTES_PER_TRACK;
    int sz;
    if (t->writeReinterpreted) sz = t->writeMfmSize;            // piste réécrite (WRITE TRACK)
    else if (t->revolutionBytes) sz = t->revolutionBytes;       // IPF : durée réelle du tour
    else if (t->pTrackImage) sz = t->trackImageSize;
    else if ((t->flags & StxImage::TRACK_FLAG_SECTOR_BLOCK) == 0) sz = t->mfmSize / 8;  // MFMSize en bits
    else sz = t->mfmSize;
    // Piste vide d'une STX malformée : 0 ferait un modulo par zéro dans indexPulse
    // (rngNext() % cyclesPerRev()) et un livelock d'événements à période nulle.
    return sz > 0 ? sz : BYTES_PER_TRACK;
}

// [B] Atari, STe Schematic C300780-001 rev. A, 03/10/1989, feuille 3/6 :
// U303=8.010613 MHz, SCLK va directement à CLK du WD1772 U301, distinct de CLK8.
// https://info-coach.fr/atari/documents/general/ste/STe_Schematic_10-3-1989.pdf
// SHA-256 408a1394282157945447ede283a78b96050a256316e296e98b583a75fc1fed05.
// [D] Hatari clocks_timings.c:137-146,218-241,270-276 @ f0736b24 : bus PAL
// à 8 021 247 Hz ; même SCLK FDC sur Mega STE. Le Scheduler compte en cycles BUS.
// Le reste d'une conversion passe à l'événement suivant (fdcToBusChained) ; [D] Hatari
// FDC_FdcCyclesToCpuCycles (fdc.c:1009-1021 @ f0736b24) arrondit chaque événement : écart voulu.
// Horloge bus : celle du quartz en service (neost::pacing::busHzExact, 8 021 247 au défaut) ;
// SCLK, oscillateur à part, ne la suit pas.
// Falcon : FCCLK vient de l'oscillateur du DSP, pas du quartz vidéo qui cadence le bus.
// [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), SHA-256 05c2d222…,
//     schéma C303007-001 rév. L du 8/06/93 — f. 8 (p. PDF 162) : CLK (br. 18) de l'AJAX
//     U20 = FCCLK ; f. 7 (p. 161) : FCCLK = br. 112 du SDMA U36 (ferrite L66), dont CLK32I
//     (br. 104) = DSP_32M ; f. 14 (p. 168) : DSP_32M = oscillateur U37 « 32MHZ », qui
//     attaque aussi EXTAL du DSP56001. § 2.1.6, tableau du SDMA (p. 24 imprimée, p. PDF 30,
//     lu sur l'image) : « 112 FCCLK Output 32 Mhz clock divided by 1, 2, or 4 as selected
//     by the floppy density select register ».
// Déduction : 8,000 MHz en double densité, et non le bus (8,021 MHz en PAL, 8,054 en
// NTSC) ; en HD, FCCLK / 2 double le débit, porté par densityFactor() comme sur TT.
// [F] Délais hors transfert en HD (pas de tête, stabilisation de 15 ms, préparation des
// commandes) : comptés à 8 MHz. [B] WD177X-00 p. 1-2, broche 18 : CLK sert « for internal
// timing » à 8 MHz ± 0,1 %, la fiche ne décrit pas d'autre horloge ; [B] Service Guide
// § 2.3.2 (p. imprimée 39) : l'AJAX est « a higher speed version of the 1772 », sans fiche.
// Qu'il divise tout par deux à 16 MHz (déduction d'un circuit synchrone) ou ramène ses délais
// à la densité, rien ne le dit ; [D] Hatari fdc.c:1018-1056 @ 36a8acf0 ne met à l'échelle que
// le débit, comme NeoST. Tranché par : la durée d'un SEEK avec $FF860E = 3 sur un Falcon.
// [D] Hatari clocks_timings.c:321-352 et fdc.c:1008-1056 @ 36a8acf0 : FCCLK = DSP_Freq / 2,
// DSP_Freq pris sur le quartz vidéo (32,084988 MHz), délais × 2 → 8,021 MHz : écart voulu
// (docs/HATARI_DIVERGENCES.md).
static int64_t fdcClockHz(MachineType m) {
    if (m == MachineType::St || m == MachineType::MegaSt) return 0;   // horloge du bus
    if (m == MachineType::Falcon) return 8000000;                      // U37 / 4
    return 8010613;                                                    // SCLK (STE, TT)
}
int64_t Fdc::fdcToBusCycles(int64_t cycles) const {
    const int64_t fdc = fdcClockHz(bus_.machine);
    if (fdc == 0) return cycles;
    const int64_t bus = neost::pacing::busHzExact();
    return (cycles * bus + fdc / 2) / fdc;
}
// Un transfert enchaîne des événements de 256 cycles FDC (un octet MFM en DD)
// réancrés sur l'échéance précédente. Arrondi séparément, chacun valait sur Falcon 257 cycles bus au
// lieu de 256,68 (PAL) : +0,125 % par octet, et READ TRACK (6 250 octets) finissait 2 001
// cycles après l'index suivant ([B] WD177X-00 p. 1-13 : il commence et finit sur l'index).
// Le reste est donc porté d'un événement enchaîné au suivant : la durée cumulée est celle
// des cycles FCCLK cumulés, à un cycle bus près. Une chaîne rompue (départ de commande,
// délai cadencé sur l'index, appel sans échéance) repart de l'arrondi au plus près.
// STE, Mega STE et TT depuis le 2026-12-28 : 256,34 cycles bus par octet au lieu de 256.
int64_t Fdc::fdcToBusChained(int64_t cycles, bool chained) {
    const int64_t fdc = fdcClockHz(bus_.machine);
    if (fdc == 0) return cycles;
    const int64_t bus = neost::pacing::busHzExact();
    if (!chained || fdcConvRem_ < 0 || fdcConvRem_ >= fdc) fdcConvRem_ = fdc / 2;
    const int64_t num = cycles * bus + fdcConvRem_;
    fdcConvRem_ = num % fdc;
    return num / fdc;
}
int64_t Fdc::busToFdcCycles(int64_t cycles) const {
    const int64_t fdc = fdcClockHz(bus_.machine);
    if (fdc == 0) return cycles;
    const int64_t bus = neost::pacing::busHzExact();
    return (cycles * fdc + bus / 2) / bus;
}

// Période d'un tour : constante pour .ST, dérivée de la longueur de piste pour STX
// (au débit de la densité du média : une piste HD a 2× plus d'octets, 2× plus vite).
int64_t Fdc::cyclesPerRev() const {
    if (selectedHeadPresent() && drive_[driveSel_].imgType == FloppyDisk::IMG_STX) {
        const int sz = bytesPerTrackStx(drive_[driveSel_].headTrack, side_);
        return fdcToBusCycles(int64_t(sz) * MFM_BYTE / densityFactor());
    }
    return neost::pacing::busHzExact() / 5;   // 1 604 249 au quartz par défaut
}

// Relit lecteur/face du PSG ; au changement de lecteur, réinitialise la référence
// d'index (cf. Hatari FDC_SetDriveSide).
void Fdc::updateTtDiskChange() {
    if (!bus_.mfpTt) return;
    // [B] TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…), feuilles 4 et 6 : DCH du lecteur
    // interne J401 broche 34 arrive inversé sur GPIP4 de MFP-2.
    // [D] Hatari fdc.c:1654–1668,4473 @ 36a8acf0 : le lecteur sélectionné
    // affirme le changement jusqu'au premier pas avec média inséré. [B] Même règle, écrite pour le
    // Falcon : techpubs WP/FALCON/FALCON.TXT l. 1066-1085 (posé à la mise sous tension ou au retrait).
    const bool changed = selectedDrive() == 0 && ttDiskChanged_;
    if (bus_.mfpTt->setTtGpipLine(4, changed) && bus_.cpu) bus_.cpu->updateIpl();
}

void Fdc::stepHead(int direction) {
    // onFdcEvent a déjà compté les tours échus sur la piste de départ.
    auto& disk = drive_[driveSel_];
    const int64_t oldPeriod = disk.stx && indexTime_ > 0 && (str_ & STR_MOTOR) ? cyclesPerRev() : 0;
    disk.headTrack += direction;
    updateFloppyDensity(driveSel_);
    rescaleIndex(oldPeriod);

    // Sur TT, un pas physique acquitte le changement de disquette.
    if (!bus_.mfpTt || driveSel_ != 0 || !drive_[0].present() || !ttDiskChanged_) return;
    ttDiskChanged_ = false;
    updateTtDiskChange();
}

void Fdc::invalidateMediaTransfer() {
    // Remplacement par l’hôte uniquement. La sélection PSG reste dynamique
    // (tests/fdc_sector_size_switch_logic.cpp et tests/fdc_live_media_logic.cpp).
    // L’ID anticipé n’existe pas forcément sur la nouvelle disquette.
    // Reprendre la recherche en conservant les tours déjà décomptés.
    switch (commandState_) {
    case RUN_RE_VERIFY_CHECK: commandState_ = RUN_RE_VERIFY_NEXT; break;
    case RUN_SE_VERIFY_CHECK: commandState_ = RUN_SE_VERIFY_NEXT; break;
    case RUN_ST_VERIFY_CHECK: commandState_ = RUN_ST_VERIFY_NEXT; break;
    case RUN_RA_TRANSFER_START: commandState_ = RUN_RA_NEXT; break;
    case RUN_RS_CHECK: case RUN_RS_TRANSFER_START:
        commandState_ = RUN_RS_NEXT;
        break;
    case RUN_RS_TRANSFER_LOOP: case RUN_RS_CRC:
    case RUN_RA_TRANSFER_LOOP: case RUN_RT_TRANSFER_LOOP:
        // [F] Ne plus alimenter le DMA depuis la piste mise en mémoire.
        // Mesurer DRQ, INTRQ et le statut sur ST lors d’une éjection en lecture.
        updateStr(0, STR_LOST);
        cmdComplete(true);
        return;
    case RUN_WS_CHECK: case RUN_WS_TRANSFER_START: case RUN_WS_TRANSFER_LOOP:
    case RUN_WS_CRC: case RUN_WT_TRANSFER_LOOP:
        // [F] Abandon atomique du secteur ou de la piste. Vérifier le statut et
        // la date d’INTRQ sur ST en éjectant sous WG, DRQ observée.
        updateStr(STR_CRC, driveSel_ >= 0 && diskWriteProtected(driveSel_) ? STR_WPRT : STR_LOST);
        cmdComplete(true);
        return;
    default:
        return; // notamment READ TRACK et WRITE TRACK avant l’index
    }
    // Ne pas attendre la position de l’ancien ID. Le prochain événement
    // relira la géométrie et la phase une fois le montage terminé.
    delayIndexPaced_ = false;
    if (sched_) sched_->schedule(Scheduler::FDC, nowCyc() + 1);
}

void Fdc::refreshDriveSide() {
    const int nd = selectedDrive();
    const uint8_t ns = uint8_t(currentSide());
    const bool changed = nd != driveSel_;
    if (changed) {
        indexTime_ = 0;
        driveSel_ = nd;
        updateTtDiskChange();
        // [F] Même phase qu’en sélectionnant le lecteur puis la face au
        // même cycle. Toujours prendre la densité du lecteur entrant.
        if (nd >= 0 && drive_[nd].present() && (str_ & STR_MOTOR)) {
            updateFloppyDensity(nd);
            indexInit();
        }
    }
    const bool switchFace = nd >= 0 && ns != side_ && indexTime_ > 0
                         && (str_ & STR_MOTOR) && drive_[nd].stx;
    const int64_t oldPeriod = switchFace ? cyclesPerRev() : 0;
    if (switchFace) indexCheckUpdate();
    side_ = ns;
    // Densité du média sous la tête (cf. Hatari FDC_SetDriveSide → UpdateFloppyDensity) :
    // dépend de la piste/face pour les STX, du spt pour les .ST.
    if (driveSel_ >= 0) updateFloppyDensity(driveSel_);
    rescaleIndex(oldPeriod);
}

void Fdc::rescaleIndex(int64_t oldPeriod) {
    // [F] Garder la date du dernier index quand les longueurs capturées
    // fluctuent. Sinon chaque pas déplace un front déjà observé. Si la
    // différence atteint le temps restant, conserver la fraction de tour
    // pour éviter un index immédiat ou un délai au moins doublé.
    // À vérifier en capturant ensemble STEP, la sélection de face et l'index.
    if (oldPeriod <= 0) return;
    const int64_t now = nowCyc();
    const int64_t elapsed = now - indexTime_;
    const int64_t period = cyclesPerRev();
    if (elapsed > 0 && elapsed < oldPeriod && oldPeriod - elapsed <= std::abs(period - oldPeriod))
        indexTime_ = std::max<int64_t>(1, now - elapsed * period / oldPeriod);
    rearmIndexWait();
}

void Fdc::rearmIndexWait() {
    // Une nouvelle phase invalide le réveil sur l’ancien index. Laisser au
    // répartiteur les événements déjà échus, y compris au cycle de sélection.
    if (!sched_ || sched_->rawCyclesUntil(Scheduler::FDC) <= 0) return;
    // La recherche d’un ID sur plusieurs tours utilise aussi delayIndexPaced_,
    // mais son échéance vise un champ ID, pas le prochain front d’index.
    switch (commandState_) {
    case RUN_RE_SEEK0_SPINUP: case RUN_SE_TOTRACK_SPINUP: case RUN_ST_ONCE_SPINUP:
    case RUN_RS_SPINUP: case RUN_WS_SPINUP: case RUN_RA_SPINUP:
    case RUN_RT_SPINUP: case RUN_WT_SPINUP: case RUN_MOTOR_STOP_WAIT:
        if (!delayIndexPaced_) return;
        break;
    case RUN_RT_INDEX: case RUN_WT_INDEX:
        // Après une désélection, remplacer aussi la sonde WAIT_NO_DRIVE.
        break;
    default:
        return;
    }
    const int64_t delay = nextIndexCycles();
    if (delay > 0) sched_->schedule(Scheduler::FDC, nowCyc() + delay);
}

Fdc::FloppyActivity Fdc::floppyActivity(int drive) const {
    if (drive != driveSel_ || drive < 0 || !inserted(drive) || !motorOn())
        return FloppyActivity::Idle;
    switch (command_) {
    case CMD_READSECTORS:
    case CMD_READADDRESS:
    case CMD_READTRACK:
        return FloppyActivity::Read;
    case CMD_WRITESECTORS:
    case CMD_WRITETRACK:
        return FloppyActivity::Write;
    default:
        return FloppyActivity::Motor;
    }
}

// =============================================================================
//  Modèle rotationnel : impulsions d'index.
// =============================================================================
void Fdc::indexInit() {
    // Position initiale « dans le passé » (< 1 tour) déterministe mais variable
    // d'un démarrage à l'autre : reproductible pour le headless byte-exact, comme
    // Hatari_rand() côté Hatari (FDC_IndexPulse_Init, [D] fdc.c:2077 @ f0736b24).
    const int64_t off = int64_t(rngNext() % uint32_t(cyclesPerRev()));
    int64_t t = nowCyc() - off;
    if (t <= 0) t = 1;
    indexTime_ = t;
    // [F] Une nouvelle phase ne déplace pas la sonde d’inactivité déjà
    // armée. Au réveil, indexCheckUpdate compte les tours écoulés. Avec
    // I2, l’IRQ doit au contraire suivre immédiatement le prochain front.
    // À mesurer sur lecteur réel en alternant les sélections moteur lancé.
    if (commandState_ != RUN_MOTOR_STOP_WAIT || (interruptCond_ & INT_COND_IP))
        rearmIndexWait();
}

void Fdc::indexCheckUpdate() {
    if (!(str_ & STR_MOTOR)) return;                       // moteur arrêté
    if (driveSel_ < 0 || !drive_[driveSel_].present()) return;   // pas de lecteur/disque
    if (indexTime_ == 0) indexInit();
    const int64_t rev = cyclesPerRev();
    if (rev <= 0) return;
    // Rattrapage BORNÉ. Hatari fait un simple `if` ici (FDC_IndexPulse_CheckUpdate,
    // [D] fdc.c:2033 @ f0736b24) — la fonction est appelée toutes les 200-500 cycles FDC, donc au plus
    // une impulsion par appel, et la boucle y est structurellement impossible. NeoST
    // boucle, et chaque tour émet un son et peut lever une IRQ : un indexTime_ très en
    // retard sur l'horloge (save-state forgé, ou horloge recalée) demandait des milliers
    // de MILLIARDS d'itérations — gel définitif à 100 % de CPU. Au-delà de quelques
    // révolutions de retard, on se recale d'un coup : les impulsions manquées sont de
    // toute façon sans consommateur.
    const int64_t late = nowCyc() - indexTime_;
    if (late >= 8 * rev) { indexTime_ = nowCyc() - (late % rev); return; }
    while (nowCyc() - indexTime_ >= rev)
        indexIncrease(indexTime_ + rev);
}

void Fdc::indexIncrease(int64_t ipTime) {
    indexCounter_++;
    indexTime_ = ipTime;
    emitSound(FdcSound::Index);
    if (interruptCond_ & INT_COND_IP) fdcSetIrq(IRQ_INDEX);  // Force int on Index Pulse ([B] WD177X-00 p. 1-16, I2)
}

int Fdc::indexCurrentPosBytes() const {
    if (driveSel_ < 0 || indexTime_ == 0) return -1;
    const int64_t since = nowCyc() - indexTime_;
    return int(busToFdcCycles(since) * densityFactor() / MFM_BYTE); // HD : 2× plus d'octets/tour
}

// Position tête depuis l'index en CYCLES FDC (STX : BitPosition est en bits/cycles).
int Fdc::indexCurrentPosCycles() const {
    if (driveSel_ < 0 || indexTime_ == 0) return -1;
    return int(busToFdcCycles(nowCyc() - indexTime_));
}

bool Fdc::indexState() const {
    if (driveSel_ < 0 || indexTime_ == 0) return false;
    const int64_t since = nowCyc() - indexTime_;
    return since >= 0 && since < INDEX_PULSE_LEN;
}

int64_t Fdc::nextIndexCycles() const {
    if (driveSel_ < 0 || indexTime_ == 0) return -1;
    const int64_t rev = cyclesPerRev();
    int64_t res = rev - (nowCyc() - indexTime_);
    // res > rev : l'index daté dans le FUTUR (état forgé). Le délai, tronqué en int par
    // spinWaitDelay, planifiait l'événement dans le passé et figeait le lecteur.
    if (res <= 0 || res > rev) res = rev;
    return res;
}

// « FDC rapide » (cf. Hatari FDC_StartTimer_FdcCycles) : divise le délai de
// COMMANDE/TRANSFERT par FDC_FAST_FACTOR (sauf les délais < ce facteur, pour ne pas
// les annuler). ÉCART ASSUMÉ avec Hatari : les délais cadencés sur la rotation
// (spin-up, arrêt moteur, attente d'index — delayIndexPaced_) gardent leur durée
// réelle, alors qu'Hatari divise TOUT ([D] fdc.c:459 @ f0736b24 « Divide all delays »). Son
// --fastfdc « can break some programs » (ex. l'écran-titre d'Arkanoid gèle) ; le
// nôtre reste inoffensif au prix de chargements moins accélérés (ex. Dragon Ninja
// met ~16 s de plus que Hatari fastfdc à atteindre son titre, 200 ms réels/piste).
int Fdc::applyFastFdc(int fdcCycles) const {
    // ÉCART assumé avec Hatari (anti-piège) : les protections des images STX
    // MESURENT les durées (timing par octet, rotation) — un FDC accéléré les
    // casse (Stunt Car Racer : 11 bombes ; Hatari avertit lui-même que son
    // --fastfdc « can break some programs »). Une image STX montée dans le
    // lecteur sélectionné neutralise donc l'accélération, avec avertissement.
    if (fastFloppy_ && fdcCycles > FDC_FAST_FACTOR) {
        const int dr = driveSel_ < 0 ? 0 : driveSel_;
        if (drive_[dr].imgType == FloppyDisk::IMG_STX) {
            static bool warned = false;
            if (!warned) {
                warned = true;
                neost::log::err("[FDC] STX image (timing-based protections): "
                                        "fast FDC disabled for this drive\n");
            }
            return fdcCycles;
        }
        return fdcCycles / FDC_FAST_FACTOR;
    }
    return fdcCycles;
}

// [B] WD177X-00 p. 1-7 : le spin-up et l'arrêt du moteur se comptent en impulsions d'index, donc sans
// disque aucun décompte n'avance. [A] rapporté : N. Pomarède, atari-forum t=27492 (29 janv. 2015), STF : READ TRACK sans
// disque ne finit jamais ; deux autres témoins, STF et STE. Selon le lecteur : un Cumana CSA354 externe en envoie à vide.
// Attente de la prochaine impulsion d'index (spin-up, arrêt moteur). Si un média est
// présent, on saute directement à l'impulsion (délai cadencé sur la rotation, NON
// accéléré par le FDC rapide) ; sinon on sonde périodiquement (l'index n'arrivera que
// quand un disque sera là — ce délai-là, lui, est accéléré).
int Fdc::spinWaitDelay() {
    const int64_t ni = nextIndexCycles();
    if (ni > 0) { delayIndexPaced_ = true; return int(ni); }
    return REFRESH_INDEX;
}

// =============================================================================
//  IRQ / INTRQ (câblée sur GPIP5 + canal 7 du MFP, [B] HW Spec 1986 p. PDF 33).
// =============================================================================
void Fdc::setIntrqLine(bool on) {
    static const bool fdcDebug = neost::env::get("NEOST_FDC_DEBUG") != nullptr;
    if (fdcDebug)
        neost::log::err("[fdc-irq] @%lldms intrq=%d (sig=%02x) pc=%06x\n",
                        (long long)(nowCyc() / 8021), on ? 1 : 0, irqSignal_, bus_.cpu ? bus_.cpu->pc() : 0u);
    // Ligne GPIP5 (polling EmuTOS via timeout_gpip) ; le canal 7 est levé par le
    // détecteur de FRONT du setter (règle AER) — pas de raise() manuel : une INTRQ
    // maintenue (commandes enchaînées) ne regénère pas d'IRQ sans front réel.
    mfp_.setFdcLine(on);
}

// GPIP5 porte DEUX sorties câblées ensemble, actives basses : l'INTRQ du WD1772 (inversée) et
// l'IRQ de la cible ACSI. La ligne est basse tant que l'une des deux l'est. irqSignal_ garde donc
// la source ACSI (IRQ_HDC) À CÔTÉ des sources disquette : ni l'une n'efface l'autre.
// [B] Atari, « Atari Computer System Interface (ACSI) », notes d'application, 27 sept. 1985
//     (Atari_ACSI_AppNotes_1985.pdf, sha256 a027f606), p. 2 : IRQ active basse, rappel de 1 kΩ côté initiateur ; p. 4-5 : la cible relâche IRQ au
//     front descendant de /CS suivant (octet de commande ou lecture du statut).
// [D] Hatari mfp.c MFP_Main_Compute_GPIP5_FDC_HDC @ 36a8acf0 (deux lignes, b83e3cc7) ; Hatari ne
//     relâche pas l'IRQ ACSI à la lecture du statut, NeoST suit la note d'application.
void Fdc::fdcSetIrq(uint8_t source) {
    const bool was = irqSignal_ != 0;
    if (source == IRQ_HDC)        irqSignal_ |= IRQ_HDC;
    else if (source == IRQ_OTHER) irqSignal_ = uint8_t((irqSignal_ & IRQ_HDC) | IRQ_OTHER);
    else { irqSignal_ &= ~IRQ_OTHER; irqSignal_ |= source; }
    if (!was) setIntrqLine(true);
}

// [B] WD177X-00 p. 1-16 : une interruption immédiate ($D8) n'est effacée ni par une lecture d'état,
// ni par une écriture de commande, tant qu'un $D0 ne l'a pas permis. [D] fdc.c:2276-2299 @ f0736b24.
void Fdc::fdcClearIrq() {
    // Efface l'INTRQ du WD1772, pas l'IRQ de la cible ACSI (autre sortie sur GPIP5).
    if (!(irqSignal_ & IRQ_FORCED)) {     // pas d'IRQ forcée → on efface
        irqSignal_ &= IRQ_HDC;
        if (irqSignal_ == 0) setIntrqLine(false);
    } else {
        irqSignal_ &= (IRQ_FORCED | IRQ_HDC);   // IRQ forcée : reste haute
    }
}

void Fdc::clearHdcIrq() {
    // FDC_ClearHdcIRQ : la ligne GPIP5 est partagée avec le WD1772. Ne pas
    // effacer une IRQ disquette en acquittant seulement le contrôleur ACSI.
    irqSignal_ &= ~IRQ_HDC;
    if (irqSignal_ == 0) setIntrqLine(false);
}

// =============================================================================
//  Tampon FDC↔DMA et blocs de 16 octets.
// =============================================================================
// Le compteur inclut le bloc en cours. Une réponse courte (INQUIRY…)
// en consomme une partie, même si le logiciel recharge ensuite le compteur
// sans réinitialiser la FIFO. Zéro octet restant est aussi l’état laissé
// par fifoPull à la limite du bloc avant le rechargement suivant.
static int diskDmaCapacity(uint16_t count, int16_t remaining) {
    if (!count) return 0;
    const int first = remaining > 0 && remaining <= 512 ? remaining : 512;
    return (int(count) - 1) * 512 + first;
}

// Coût du transfert FIFO↔RAM : 4 cycles par MOT, 16 octets = 8 mots = 32 cycles
// (port de `4 * FDC_DMA_FIFO_SIZE / 2` chez Hatari).
// [B] Guide ACSI 1991 p. 11 et 18, HW Spec 1986 p. PDF 7 : deux banques de 16 octets.
// Le STE les remplit ensemble au départ en écriture. Ensuite, transferts par blocs de 16.
static constexpr int kDmaFlushCycles = 4 * 16 / 2;

// Facture au CPU les cycles de bus pris par le DMA du FDC — port de
// `M68000_AddCycles_CE ( 4 * FDC_DMA_FIFO_SIZE / 2 )` (fdc.c, FDC_DMA_FIFO_Push et
// _Pull) : le transfert FIFO↔RAM prend 4 cycles par MOT, soit 32 cycles pour les
// 16 octets, et le CPU est STALLÉ pendant ce temps.
//
// ⚠ MÊME INVARIANT QUE BL3, et c'est le piège de ce chantier : ces flushs ont lieu
// depuis `Fdc::onFdcEvent`, callback de l'échéance `Scheduler::FDC` — donc HORS de
// tout `cpu.run()`. Avancer la seule horloge de Moira laisserait ces cycles
// invisibles de l'ordonnanceur, exactement le bug qui plantait Lethal Xcess. On
// crédite donc AUSSI `Scheduler::addStolenCycles`, discriminé par `Cpu68k::inRun`
// (dans le quantum, `ran` capte déjà l'avance et créditer la compterait deux fois).
void Fdc::billDmaCycles(int n) {
    if (n <= 0) return;
    // L'invariant stall CPU + crédit ordonnanceur (discriminant Cpu68k::inRun) vit
    // dans Bus::stealBusCycles (A23) — même primitive que Blitter::billCycles.
    bus_.stealBusCycles(sched_, n);
    // [B] WD177X-00 p. 1-1, 1-5, 1-13 (SHA-256 a2b26709…fe8388) : le flux
    // série et DRQ suivent CLK et le disque, pas le bus mémoire du CPU. Le vol
    // de bus est bien facturé ci-dessus, mais ne doit PAS ralentir ce flux.
}

// SONDE (NEOST_FDC_FLUSH_DIAG=1) : cycles écoulés entre deux flushs FIFO de 16 o.
// Cadence DD attendue : 4096 cycles, indépendamment des 32 cycles de bus CPU.
// L'ancien alignement sur les ~4127 cycles d'Hatari ralentissait aussi le disque.
//
// ⚠ ELLE EST APPELÉE DEPUIS LES SITES DE FLUSH, PAS DEPUIS billDmaCycles. Le
// 2026-08-26 elle y était logée, et comme `billDmaCycles` n'est appelée QUE si le
// stall D3 est en place, la mesure « avant correctif » ne mesurait RIEN : zéro
// ligne de sonde, que j'ai lue comme « aucun flush régulier » et qui m'a fait
// conclure à tort que l'ancrage doublait le débit DMA. Un banc de comparaison doit
// être ACTIF DES DEUX CÔTÉS de ce qu'il compare.
//
// La moyenne est restreinte au régime de RAFALE (intervalle < 8000 cyc) : sur tous
// les flushs elle est polluée par les seeks et les silences entre commandes, et
// donne ~19000 cyc/flush — sans rapport avec un débit de rafale.
void Fdc::noteFifoFlush() {
    static const bool diag = neost::env::get("NEOST_FDC_FLUSH_DIAG") != nullptr;
    if (!diag || !sched_) return;
    static int64_t prev = -1, sum = 0; static long cnt = 0;
    const int64_t now = sched_->liveNow();
    if (prev >= 0) {
        const int64_t d = now - prev;
        if (d > 0 && d < 8000) { sum += d; ++cnt;
            if (cnt % 500 == 0)
                neost::log::err("[FDCFLUSH] %ld flushs en rafale, moyenne %.1f cyc/flush\n",
                                cnt, double(sum) / double(cnt)); }
    }
    prev = now;
}

// [B] WD177X-00 p. 1-3 (Data Register) : en lecture, chaque octet assemblé passe du DSR au
// DR ; en écriture, le DR reçoit l'octet du DMA avant de le passer au DSR (p. 1-5, DRQ).
// Le DR relu en $FF8604 (A1A0 = 11) rend donc le dernier octet transféré, et un SEEK lancé
// sans recharger le DR vise cet octet. Seuls les octets réellement servis par le DMA
// chargent le DR en écriture : DMA éteint, le WD1772 écrit des zéros sans DR neuf (p. 1-5).
void Fdc::fifoPush(uint8_t b) {
    dr_ = b;
    ff8604recent_ = uint16_t((ff8604recent_ & 0xff00) | b);
    if (dmaSectorCount_ == 0) { dmaError_ = true; return; }   // DMA off → octet perdu
    dmaError_ = false;
    if (fifoSize_ >= 16) { dmaError_ = true; return; }  // sens erroné, préchargement en attente
    fifo_[fifoSize_++] = b;
    // [B] Guide ACSI 1991 p. 14 et 18 : la RAM n'est écrite que par blocs complets de 16 octets.
    // [D-schéma] J. Cwik, « ST DMA chip FIFO buffers », 2025 (sha256 b4c4727e…) : une banque ne commence à se
    // vider qu'une fois « completely filled ». Une réponse courte reste donc dans la puce.
    // [F] Seul cas ouvert : le compteur s'épuise sur un bloc décalé par une réponse courte,
    // avant la seizième demande. Mesurer adresse, RAM et BGACK sur ST après
    // INQUIRY puis READ SECTOR sans bascule de WRBIT.
    const int bytes = std::min(16, diskDmaCapacity(dmaSectorCount_, dmaBytesInSector_));
    if (fifoSize_ < bytes) return;
    bus_.megaSteCacheFlushIfEnabled();   // DMA via BGACK → cache Mega STE invalidé
    for (int j = 0; j < bytes; ++j)
        bus_.dmaWrite8(dmaAddr_ + uint32_t(j), fifo_[j]);      // via le plan mémoire (MMU)
    dmaAddr_ = (dmaAddr_ + uint32_t(bytes)) & dmaAddressMask(bus_);
    fifoSize_ = 0;
    noteFifoFlush();
    billDmaCycles(4 * ((bytes + 1) / 2));   // quatre cycles par mot, même incomplet
    if (bytes >= 2) ff8604recent_ = uint16_t((fifo_[bytes - 2] << 8) | fifo_[bytes - 1]);
    // Une rafale à cheval sur deux blocs consomme aussi le début du suivant.
    if (dmaBytesInSector_ <= 0) dmaBytesInSector_ = 512;
    dmaBytesInSector_ -= bytes;
    if (dmaBytesInSector_ <= 0) { dmaSectorCount_--; dmaBytesInSector_ += 512; }
}

// [A] C. Zietz, STE et Gigafile, 28 décembre 2025, good-transfer.png et sectordump.png
// (docs/SILICIUM_MESURES.md) : les 32 premiers octets précèdent le paquet ACSI.
// [B] Guide ACSI 1991 p. 11 : deux banques de 16 octets. [F] Déclenchement au
// chargement du compteur, sans modéliser les fronts de BGACK. Vérifier sur STE
// en relisant l'adresse immédiatement après SCREG, avant la commande du WD1772.
void Fdc::prefetchWrite() {
    if (bus_.machine != MachineType::Ste || !(dmaMode_ & DMA_WRBIT) ||
        !dmaSectorCount_ || fifoSize_ || dmaBytesInSector_ != 512 ||
        uint64_t(dmaAddr_) + sizeof fifo_ > bus_.ram.size()) return;
    for (uint32_t j = 0; j < sizeof fifo_; ++j) fifo_[j] = bus_.dmaRead8(dmaAddr_ + j);
    fifoSize_ = int(sizeof fifo_);
    dmaAddr_ = (dmaAddr_ + uint32_t(fifoSize_)) & dmaAddressMask(bus_);
    dmaBytesInSector_ -= fifoSize_;
}

// Compteur de secteurs en écriture (RAM → disque) : décrémenté au 33ᵉ rechargement de 16 o,
// pas au 32ᵉ comme en lecture (`< 0` ici, `<= 0` dans fifoPush), puis remis à 512 en perdant
// le reste : la dérive croît d'un bloc par secteur.
// [D] Hatari fdc.c:1421-1426 @ f0736b24 (FDC_DMA_FIFO_Pull) : idem, `< 0`.
// [D] MiSTery atarist/dma.v:342-387 @ a00deb5b : décrément après 256 accès mot à la RAM dans
//     les deux sens, soit au 32ᵉ bloc — et une FIFO double (32 o) préchargée en écriture.
// [A] Le relevé STE ci-dessus date le préchargement initial, pas le décompte.
// [F] Aucune source primaire lue ne date ce décompte : ni HW Spec 1986 (p. PDF 7, 20-22, 30), ni le Guide
//     ACSI 1991 (p. 11, 14, 17-18), ni SDMA.TXT ; l'archive des ASIC Atari (extern/datasheets/asic,
//     chzsoft 2016) n'a pas la puce DMA C025913. Gardé. Tranché par $FF8606 bit 1 et le compteur relus
//     pendant un Write Sector de deux secteurs sur un vrai ST.
uint8_t Fdc::fifoPull() {
    if (dmaSectorCount_ == 0) { NEOST_F("fdc.ws_dma_zero"); dmaError_ = true; return 0; }  // DMA off → '0'
    dmaError_ = false;
    if (fifoSize_ == 0) {
        bus_.megaSteCacheFlushIfEnabled();   // DMA via BGACK → cache Mega STE invalidé
        for (int j = 0; j < 16; ++j)
            fifo_[16 + j] = bus_.dmaRead8(dmaAddr_ + uint32_t(j));
        dmaAddr_ = (dmaAddr_ + 16) & dmaAddressMask(bus_);
        fifoSize_ = 16;
        dmaBytesInSector_ -= 16;
        if (dmaBytesInSector_ < 0) { NEOST_F("fdc.dma_write_sector_count"); dmaSectorCount_--; dmaBytesInSector_ = 512; }
    }
    const int first = 32 - fifoSize_;
    // [F] Facturer la banque au premier octet demandé, même si elle est préchargée.
    if (fifoSize_ == 32 || fifoSize_ == 16) {
        noteFifoFlush();
        billDmaCycles(kDmaFlushCycles);
        ff8604recent_ = uint16_t((fifo_[first + 14] << 8) | fifo_[first + 15]);
    }
    const uint8_t b = fifo_[first];
    --fifoSize_;
    ff8604recent_ = uint16_t((ff8604recent_ & 0xff00) | b);
    dr_ = b;                                                  // octet servi → DR (cf. fifoPush)
    return b;
}

// Falcon, bit 5 du registre de mode. [B] SDMA.TXT l. 542 et 578-581 : « 1 causes fifo flush operation » ; il sert aux
// transferts qui ne finissent pas sur 16 octets, avec le bit 4 du statut. [F] Un octet impair en fin de FIFO : écrit seul
// ici, adresse arrondie au mot (elle n'a pas de bit 0). Tranché par une telle lecture sur un Falcon.
void Fdc::flushPartialFifo() {
    if (fifoSize_ <= 0) return;
    const int bytes = fifoSize_;
    for (int j = 0; j < bytes; ++j) bus_.dmaWrite8(dmaAddr_ + uint32_t(j), fifo_[j]);
    dmaAddr_ = (dmaAddr_ + uint32_t((bytes + 1) & ~1)) & dmaAddressMask(bus_);
    fifoSize_ = 0;
    billDmaCycles(4 * ((bytes + 1) / 2));
}

void Fdc::dmaResetFifo() {
    fifoSize_ = 0;
    dmaBytesInSector_ = 512;
    dmaSectorCount_ = 0;            // [B] Guide ACSI 1991 p. 17 : la bascule vide la FIFO et le compteur (vérifié sur STF réel)
    // Une bascule de WRBIT écourte le transfert. Mettre seulement le reste
    // à zéro envoyait le préfixe du tampon au CRC ou au formatage comme si
    // tout le secteur ou toute la piste avait été reçu. La dernière rafale
    // DMA peut déjà être chargée alors que le WD attend encore des octets.
    // [F] Abandon du tampon incomplet avec LOST DATA. À vérifier sur ST en
    // basculant WRBIT sous WG, puis en relevant INTRQ, le statut et la piste.
    if (dmaBytesToTransfer_ > 0 &&
        (commandState_ == RUN_WS_TRANSFER_LOOP || commandState_ == RUN_WT_TRANSFER_LOOP)) {
        updateStr(0, STR_LOST);
        cmdComplete(true);
    }
    dmaBytesToTransfer_ = 0;
    // [B] HW Spec 1986 p. PDF 7 : le statut est « cleared by toggling Write/_Read » (de même, notes ACSI
    // de 1985, p. PDF 15). [D] Hatari garde l'erreur jusqu'au transfert suivant (FDC_ResetDMA,
    // fdc.c:1255-1278 @ 36a8acf0) : le document prime.
    dmaError_ = false;
    acsi_.resetCommand();          // purge le statut ACSI (le paquet en vol continue)
}

void Fdc::writeDmaAddressByte(uint32_t addr, uint8_t value) {
    // [F] Adresse reprogrammée après SCREG, avant toute consommation : abandonner
    // les deux banques. À vérifier sur STE en inversant l'ordre du pilote AHDI.
    if (fifoSize_ == 32) {
        fifoSize_ = 0;
        dmaBytesInSector_ = 512;
    }
    const unsigned shift = (0x0D - (addr & 0x0F)) * 4; // $09/$0B/$0D : 16/8/0
    const uint32_t old = dmaAddr_;
    uint32_t address = (old & ~(0xFFu << shift)) | (uint32_t(value) << shift);
    // FDC_DmaAddress_WriteByte : le compteur STF (ST et Mega ST) propage
    // une retenue si bit7 ou bit15 tombe, même lors d'une écriture CPU.
    // Tester AVANT la retenue et le masque ; le else-if évite de compter deux
    // fois le débordement de l'octet médian provoqué par la retenue du bas.
    if (bus_.machine == MachineType::St || bus_.machine == MachineType::MegaSt) {
        if ((old & 0x80) && !(address & 0x80)) address += 0x100;
        else if ((old & 0x8000) && !(address & 0x8000)) address += 0x10000;
    }
    dmaAddr_ = address & dmaAddressMask(bus_);
}

// [B] HW Spec 1986 p. PDF 30, lecture de FF8606 : bit 0 _Error, 1 _Sector Count Zero, 2 _Data Request
// Inactive. Le bit 2 se lit toujours 0 ici. [A] rapporté : Hatari fdc.c:5046-5050 @ 36a8acf0, sur STF : il
// ne passe à 1 que quelques cycles, le temps que le DMA lise le registre de données.
// Falcon : [B] SDMA.TXT l. 554-581 (techpubs PGSTREAM, sha256 5572072f…), bits 15-5 nuls, bit 4 FIFO non vide, bit 3
// recopie du sens (bit 8 du registre de mode), bit 2 demande du port choisi, rendue à 0 comme ci-dessus.
uint16_t Fdc::dmaStatusWord() const {
    uint16_t s = 0;
    if (!dmaError_)            s |= 0x1;   // bit0 = pas d'erreur
    if (dmaSectorCount_ != 0) s |= 0x2;   // bit1 = compteur de secteurs ≠ 0
    if (bus_.machine == MachineType::Falcon)
        return uint16_t(s | (dmaMode_ & DMA_WRBIT ? 0x08 : 0) | (fifoSize_ > 0 ? 0x10 : 0));
    // Bits 3-15 = dernier accès $FF8604 ([A] rapporté : Hatari fdc.c:5052 @ 36a8acf0, STF).
    return uint16_t(s | (ff8604recent_ & 0xfff8));
}

void Fdc::registerWait() {
    // [A] rapporté : Hatari fdc.c:179-198 @ 36a8acf0, sur STF : quatre cycles de plus à chaque accès, sauf la
    // lecture du statut DMA et celle du compteur de secteurs.
    // Hatari M68000_WaitState(4) ajoute des cycles CPU, avant l'action du
    // registre. addBusWaitCycles reçoit des cycles BUS : 4 à 8 MHz, 2 à 16 MHz.
    // Cette conversion suit la source, sans prétendre à une mesure Mega STE.
    // Les lectures d'observation hors opcode ne font pas avancer la machine.
    if (bus_.cpu && bus_.cpu->inRun())
        bus_.cpu->addBusWaitCycles(bus_.cpu->megaSte16Mhz() ? 2 : 4);
}

// =============================================================================
//  Accès « bas niveau » à l'image .ST (cf. Hatari FDC_*_ST).
// =============================================================================
uint8_t Fdc::readSectorST(uint8_t track, uint8_t sector, uint8_t side, int* pSize) {
    if (!selectedHeadPresent()) return STR_RNF;
    if (drive_[driveSel_].imgType == FloppyDisk::IMG_STX) return readSectorStx(pSize);
    if (auto* ov = stOverrideHere()) {
        // Le champ ID trouvé sous la tête par nextSectorID — pas le premier de même
        // numéro : sur une piste à IDs dupliqués, le WD1772 lit celui qui passe
        // ([B] WD177X-00 p. 1-8, 1-10 : comparaison au prochain ID rencontré).
        const auto* s = stOverrideFound(ov);
        if (!s || !s->hasData) return STR_RNF;
        for (uint8_t b : s->data) bufferAdd(b);
        *pSize = int(s->data.size());
        // CRC du champ données relu faux ([B] WD177X-00 p. 1-9, 1-18 : S3 sans S4).
        return uint8_t((s->deleted ? STR_RECTYPE : 0) | (s->dataCrcOk ? 0 : STR_CRC));
    }
    FloppyDisk& dk = drive_[driveSel_];
    // Face au-delà de l'image (face 2 d'une image simple face) : les données
    // n'existent pas → RNF (port de Floppy_ReadSectors, [D] floppy.c:908 @ f0736b24 Side >=
    // nSides). Sans cette garde, lsnOffset replierait sur la piste suivante.
    // Le lecteur/SR peut changer entre l'identification et le transfert : un
    // secteur absent ne doit pas devenir un offset dans la face/piste suivante
    // (Hatari Floppy_ReadSectors, garde Sector).
    if (side >= dk.sides) NEOST_F("fdc.st_absent_side_a");
    if (side >= dk.sides || sector == 0 || sector > dk.spt) return STR_RNF;
    const uint64_t off = lsnOffset(track, side, sector, dk.spt, dk.sides);
    if (off + 512u <= dk.image.size()) {
        static const bool fdcDebug = neost::env::get("NEOST_FDC_DEBUG") != nullptr;
        if (fdcDebug)
            neost::log::err("[fdc-rd] tr=%d sr=%d side=%d off=%llu data=%02x%02x%02x%02x\n",
                            track, sector, side, (unsigned long long)off, dk.image[off], dk.image[off+1],
                            dk.image[off+2], dk.image[off+3]);
        for (int i = 0; i < 512; ++i) bufferAdd(dk.image[off + i]);
        *pSize = 512;
        return 0;
    }
    return STR_RNF;
}

uint8_t Fdc::writeSectorST(uint8_t track, uint8_t sector, uint8_t side, int size) {
    // Vérifier encore la protection à la validation. Le lecteur ou la languette
    // peuvent changer pendant le CRC, après le dernier octet transféré.
    // [B] WD177X-00 p. 1-4 : sur disque protégé l'écriture est interdite et la commande
    //     se termine avec le bit WRITE PROTECT — pas RNF.
    // [D] Hatari floppy.c:962 @ f0736b24 — Floppy_WriteSectors refuse aussi, mais sa
    //     convention d'échec (RNF) n'est pas un comportement de la puce : non portée.
    if (!selectedHeadPresent() || !drive_[driveSel_].present()) return STR_RNF;
    if (diskWriteProtected(driveSel_)) return STR_WPRT;
    if (drive_[driveSel_].imgType == FloppyDisk::IMG_STX) return writeSectorStx(size);
    if (auto* ov = stOverrideHere()) {
        auto* s = stOverrideFound(ov);
        if (!s) return STR_RNF;
        // Write Sector n'attend aucune marque : il écrit la sienne, puis données et CRC
        // neufs ([B] WD177X-00 p. 1-9, 1-12). Un ID sans données en gagne donc un.
        s->data.resize(size_t(128) << (s->sz & 3), 0);
        for (int i = 0; i < size && i < int(s->data.size()); ++i) s->data[i] = bufferReadBytePos(i);
        s->deleted = cr_ & 1;                 // bit 0 : marque $F8 ([B] WD177X-00 p. 1-10, a0)
        s->hasData = true;
        s->dataCrcOk = true;
        touchMedia(drive_[driveSel_]);
        tryReformat(drive_[driveSel_]);
        return 0;
    }
    FloppyDisk& dk = drive_[driveSel_];
    // Face au-delà de l'image → RNF (même garde que readSectorST, Floppy_WriteSectors).
    // Même validation CHS que Floppy_WriteSectors, même si l'offset linéaire
    // calculé resterait dans l'image après un changement de lecteur en DMA.
    if (side >= dk.sides) NEOST_F("fdc.st_absent_side_b");
    if (side >= dk.sides || sector == 0 || sector > dk.spt) return STR_RNF;
    const uint64_t off = lsnOffset(track, side, sector, dk.spt, dk.sides);
    // Le transfert peut avoir engagé un ID STX de 1024 octets avant une
    // sélection live de ce lecteur ST. FDC_WriteSector_ST/Floppy_WriteSectors
    // écrivent alors un seul secteur logique (512 octets), pas le voisin.
    // Conserver le comportement borné existant pour les transferts plus courts.
    size = std::min(size, 512);
    if (size >= 0 && off + uint64_t(size) <= dk.image.size()) {
        for (int i = 0; i < size; ++i) dk.image[off + i] = bufferReadBytePos(i);
        // Hatari Floppy_Read/WriteSectors et FDC_Get* relisent le BPB à chaque
        // accès. Le cache NeoST doit donc être invalidé dès que le boot change,
        // avant le prochain secteur (y compris au sein d'une commande multiple).
        // L'offset de l'écriture courante vient encore de l'ANCIENNE géométrie.
        if (off == 0) refreshImageGeometry(dk);
        writeBack(dk, off, uint64_t(size));   // Flopwr : recopie dans le .st
        return 0;
    }
    return STR_RNF;
}

// Champ ID synthétisé (les .ST n'en ont pas) : 3×A1, FE, TR, SIDE, SR, SIZE, CRC.
// On ajoute au tampon les 6 octets utiles [TR..CRC2] (cf. FDC_ReadAddress_ST).
// [B] WD177X-00 p. 1-13 (Read Address : six octets, CRC compris), p. 1-17 (format double densité).
uint8_t Fdc::readAddressST(uint8_t track, uint8_t sector, uint8_t side) {
    if (!selectedHeadPresent()) return STR_RNF;
    if (drive_[driveSel_].imgType == FloppyDisk::IMG_STX) return readAddressStx();
    if (auto* ov = stOverrideHere()) {
        // Octet de taille BRUT (nextID_LEN_ n'en garde que les bits 0-1).
        const auto* s = stOverrideFound(ov);
        if (!s) return STR_RNF;
        // CRC tel que relu sur la piste ; faux → bit CRC ([B] WD177X-00 p. 1-13, Read Address).
        const uint8_t id[6] = { s->tr, s->hd, s->sr, s->sz, uint8_t(s->idCrc >> 8), uint8_t(s->idCrc) };
        for (uint8_t b : id) bufferAdd(b);
        return s->idCrcOk ? 0 : STR_CRC;
    }
    if (track >= tracksPerDisk(driveSel_)) return STR_RNF;
    uint8_t id[10] = { 0xa1, 0xa1, 0xa1, 0xfe, track, side, sector, SECTOR_SIZE_512, 0, 0 };
    const uint16_t crc = crc16(id, 8);
    id[8] = uint8_t(crc >> 8); id[9] = uint8_t(crc);
    for (int i = 4; i < 10; ++i) bufferAdd(id[i]);
    return 0;
}

// Après WRITE TRACK, appliquer un WRITE SECTOR à son emplacement dans le
// flux relu. La position distingue les ID répétés sur ST comme sur STX.
static void patchWrittenSector(std::vector<uint8_t>& bytes, const std::vector<wdtrack::Sector>& original,
                               size_t index, const std::vector<uint8_t>& data, uint8_t mark) {
    const auto& old = original[index];
    if (data.size() != old.data.size()) return;
    // [F] Garder la position d'une marque existante sur les pistes atypiques.
    // Sinon suivre RUN_WS_CHECK ([B] WD177X-00 p. 1-10, 1-12).
    // Ne pas deviner le recouvrement d'un autre ID ou le passage de l'index.
    const int sync = old.hasData ? old.dataPos - 3 : old.idPos + 7 + GAP3a + GAP3b;
    const int end = index + 1 < original.size() ? original[index + 1].idPos - 3 : int(bytes.size());
    const int n = int(data.size());
    if (sync < 0 || sync + 4 + n + 2 > end) return;
    auto* p = bytes.data() + sync;
    if (!old.hasData) std::fill_n(p - GAP3b, GAP3b, 0);
    std::fill_n(p, 3, 0xA1);
    p[3] = mark;
    // Après expansion : F5/F6/F7 sont ici des données littérales.
    std::copy(data.begin(), data.end(), p + 4);
    const uint16_t crc = wdtrack::crc16(p, 4 + n);
    p[4 + n] = uint8_t(crc >> 8);
    p[5 + n] = uint8_t(crc);
}

// Premier octet d'une synchro A1 A1 A1 tel que READ TRACK le rend : le séparateur se cale dessus et ne donne jamais $A1.
// [A] Pistes brutes de 26 images STX relevées sur de vraies disquettes (2026-12-30) : sur 25 111 marques d'ID et
//     25 549 marques de données, aucun $A1. Derrière un préambule relu $00, $14 dans 26 944 cas sur 27 250, $0A
//     sinon. Derrière un préambule relu $FF (séparateur calé sur les horloges), $C2 ou $E1. NeoST synthétise des $00.
// [A] rapporté : J. Louis-Guérin, « Atari Floppy Disk Copy Protection » rév. 1.4, § 4.4 p. 31, « always read
//     incorrectly by the WD1772 […] a $C2, a $14, or even sometimes a $0A byte ».
// Écart voulu avec [D] Hatari fdc.c @ f0736b24 (FDC_ReadTrack_ST), qui rend $A1.
static constexpr uint8_t FIRST_SYNC_READ = 0x14;

// Piste réécrite : premiers octets de synchro tels que la puce les relit. À appeler une fois les secteurs replacés,
// car leur CRC compte trois vrais $A1. Seul le préambule $00 a une valeur relevée : les autres gardent $A1 [F],
// tranché par le dump READ TRACK, sur un vrai ST, d'une piste écrite sans préambule.
static void misreadFirstSyncs(std::vector<uint8_t>& bytes, const std::vector<wdtrack::Sector>& original) {
    const int length = int(bytes.size());
    auto firstSync = [&](int mark) {
        if (mark >= 4 && mark < length && bytes[size_t(mark - 4)] == 0x00 && bytes[size_t(mark - 3)] == 0xA1
                && bytes[size_t(mark - 2)] == 0xA1 && bytes[size_t(mark - 1)] == 0xA1)
            bytes[size_t(mark - 3)] = FIRST_SYNC_READ;
    };
    for (const auto& sector : original) {
        firstSync(sector.idPos);
        firstSync(sector.hasData ? sector.dataPos : sector.idPos + 7 + GAP3a + GAP3b + 3);   // sinon : posée par WRITE SECTOR
    }
}

// Piste complète synthétisée (gaps, sync, IDAM, données, CRC) — cf. FDC_ReadTrack_ST.
uint8_t Fdc::readTrackST(uint8_t track, uint8_t side) {
    if (drive_[driveSel_].imgType == FloppyDisk::IMG_STX) return readTrackStx(track, side);
    if (auto* ov = stOverrideHere()) {
        // Repartir du formatage pour retrouver les positions même après reprise
        // (l'état conserve les ID, mais pas la position des marques de données).
        const int length = bytesPerTrack();
        std::vector<wdtrack::Sector> original;
        auto bytes = wdtrack::readback(ov->raw.data(), int(std::min<size_t>(ov->raw.size(), length)),
                                       length, &original);
        bytes.resize(size_t(length), 0x4E);
        size_t index = 0;
        for (const auto& sector : ov->secs) {
            if (!sector.hasData || !sector.dataCrcOk) continue;
            while (index < original.size() && original[index].idPos < sector.idPos) ++index;
            if (index == original.size()) break;
            const auto& old = original[index];
            if (old.idPos != sector.idPos || old.data.size() != sector.data.size()) continue;
            if (old.hasData && old.dataCrcOk && old.deleted == sector.deleted
                    && old.data == sector.data) continue;
            patchWrittenSector(bytes, original, index, sector.data, sector.deleted ? 0xF8 : 0xFB);
        }
        misreadFirstSyncs(bytes, original);
        for (uint8_t b : bytes) bufferAdd(b);
        return 0;
    }
    FloppyDisk& dk = drive_[driveSel_];
    if (track >= tracksPerDisk(driveSel_)) {            // piste inexistante → bruit
        for (int i = 0; i < bytesPerTrack(); ++i) bufferAdd(uint8_t(rngNext()));
        return 0;
    }
    for (int i = 0; i < GAP1; ++i) bufferAdd(0x4e);     // GAP1
    for (int sec = 1; sec <= dk.spt; ++sec) {
        for (int i = 0; i < GAP2; ++i) bufferAdd(0x00); // GAP2
        uint8_t id[10] = { 0xa1, 0xa1, 0xa1, 0xfe, track, side, uint8_t(sec), SECTOR_SIZE_512, 0, 0 };
        uint16_t crc = crc16(id, 8);
        id[8] = uint8_t(crc >> 8); id[9] = uint8_t(crc);
        id[0] = FIRST_SYNC_READ;
        for (int i = 0; i < 10; ++i) bufferAdd(id[i]);  // champ ID
        for (int i = 0; i < GAP3a; ++i) bufferAdd(0x4e);
        for (int i = 0; i < GAP3b; ++i) bufferAdd(0x00);
        uint8_t dam[4] = { 0xa1, 0xa1, 0xa1, 0xfb };    // DAM (3×A1 + FB)
        for (int i = 0; i < 4; ++i) bufferAdd(i ? dam[i] : FIRST_SYNC_READ);
        uint8_t crcbuf[4 + 512];
        std::memcpy(crcbuf, dam, 4);
        const uint64_t off = lsnOffset(track, side, sec, dk.spt, dk.sides);
        for (int i = 0; i < 512; ++i) {
            const uint8_t v = (off + uint64_t(i) < dk.image.size()) ? dk.image[off + i] : 0;
            bufferAdd(v);
            crcbuf[4 + i] = v;
        }
        crc = crc16(crcbuf, 4 + 512);
        bufferAdd(uint8_t(crc >> 8)); bufferAdd(uint8_t(crc));
        for (int i = 0; i < GAP4; ++i) bufferAdd(0x4e);
    }
    while (bufferSize() < bytesPerTrack()) bufferAdd(0x4e); // GAP5
    return 0;
}

// WRITE TRACK : la DMA a rempli le tampon avec l'image MFM brute d'une piste. On la
// PARCOURT pour extraire les secteurs (IDAM $FE → piste/face/secteur/taille, puis DAM
// $FB/$F8 → données) et on les écrit dans l'image .ST — c'est l'approche que le TODO
// de Hatari décrit ([D] fdc.c:5521-5539 @ f0736b24, FDC_WriteTrack_ST, qui renvoie toujours « lost data »).
// Une .ST ne sait représenter qu'une géométrie STANDARD. Un format qui ne colle pas à
// celle de l'image montée (taille ≠ 512 o, secteurs hors 1..spt, IDs étrangers, nombre
// de secteurs ≠ spt) n'est PAS une erreur pour le WD1772 : LOST DATA ne signale qu'une
// DRQ non servie ([B] WD177X-00 p. 1-18, S2 ; p. 1-14, 1-15). NeoST garde alors la piste en mémoire (stOverride) et la relit
// comme le matériel ; Hatari renvoie LOST DATA pour tout WRITE TRACK .ST (défaut).
uint8_t Fdc::writeTrackBuffer() {
    if (driveSel_ < 0 || !drive_[driveSel_].present()) return STR_LOST;
    FloppyDisk& dk = drive_[driveSel_];
    // Même garde que writeSectorST : le lecteur a pu changer depuis le test WPRT du
    // démarrage de la commande. Rien n'est écrit sur un disque protégé.
    if (diskWriteProtected(driveSel_)) return STR_WPRT;   // [B] WD177X-00 p. 1-4 : terminé avec WRITE PROTECT
    // Sans tête sur cette face, le flux DMA ne peut pas altérer le support.
    if (!selectedHeadPresent()) return 0;
    if (dk.imgType == FloppyDisk::IMG_STX) return writeTrackStx();
    const int n = bufferSize();
    // Piste non représentable dans le .st → piste volatile en mémoire.
    auto nonStandard = [&]() -> uint8_t {
        return stOverrideFromBuffer(dk) ? uint8_t(0) : uint8_t(STR_LOST);
    };

    // 1re passe : relire la piste écrite comme la puce (marques synchronisées, CRC), sans
    // rien écrire. Une .st ne garde que des secteurs sains : ID et données à CRC juste,
    // marque normale $FB. Tout autre cas (marque sans ses 3 A1, CRC écrit en clair et faux,
    // ID sans données, marque effacée) reste lisible tel quel par la piste en mémoire.
    const auto secs = parseWrittenTrack(buf_.data(), n, bytesPerTrack());
    struct Found { const FloppyDisk::StOverrideSector* s; uint64_t offset; };
    std::vector<Found> found;
    std::vector<bool> seen(dk.spt + 1, false);
    for (const auto& s : secs) {
        if (!s.idCrcOk || !s.hasData || !s.dataCrcOk || s.deleted) return nonStandard();
        if ((s.sz & 3) != SECTOR_SIZE_512) return nonStandard();   // seule la taille 512 o est standard
        if (s.sr < 1 || s.sr > dk.spt)      return nonStandard();   // secteur hors géométrie
        if (s.hd >= dk.sides || s.tr >= tracksPerDisk(driveSel_)) return nonStandard();
        // Les IDs n'actionnent ni STEP ni la sélection de face : WRITE TRACK
        // n'écrit que sous la tête actuelle ([B] WD177X-00 p. 1-13). Des C/H étrangers ou des numéros
        // dupliqués exigent une image à flux ; les accepter en ST écraserait
        // une autre piste/face ou masquerait un secteur manquant.
        if (s.tr != dk.headTrack || s.hd != side_ || seen[s.sr]) return nonStandard();
        seen[s.sr] = true;
        found.push_back({&s, lsnOffset(s.tr, s.hd, s.sr, dk.spt, dk.sides)});
    }
    if (int(found.size()) != dk.spt) return nonStandard();     // piste incomplète / surnuméraire

    // 2de passe : géométrie standard confirmée → écriture des secteurs.
    for (const Found& f : found) {
        const uint64_t off = f.offset;
        if (off + 512u > dk.image.size() || f.s->data.size() != 512u) return STR_LOST;  // garde-fou
        std::copy(f.s->data.begin(), f.s->data.end(), dk.image.begin() + std::ptrdiff_t(off));
    }
    // Les ID validés couvrent toute la piste, même en ordre entrelacé.
    // Conserver l'ancienne géométrie pour calculer la plage avant de relire le BPB.
    const auto start = lsnOffset(dk.headTrack, side_, 1, dk.spt, dk.sides);
    if (start == 0) refreshImageGeometry(dk);
    dk.writePending = true;  // remplacer le fichier une fois pour toute la piste
    writeBack(dk, start, found.size() * 512u);
    dk.stOverride.erase((dk.headTrack << 1) | side_);   // la piste redevient celle du .st
    return 0;
}

// Relit un flux WRITE TRACK comme le WD1772 relira la piste : cf. io/WrittenTrack.cpp.
std::vector<Fdc::FloppyDisk::StOverrideSector>
Fdc::parseWrittenTrack(const uint8_t* raw, int n, int trackLen) {
    return wdtrack::parse(raw, n, trackLen);
}

// Garde la piste écrite en mémoire, relue par parseWrittenTrack.
bool Fdc::stOverrideFromBuffer(FloppyDisk& dk) {
    if (dk.headTrack < 0 || dk.headTrack > 255) return false;
    FloppyDisk::StOverrideTrack t;
    const int n = bufferSize();
    t.raw.assign(buf_.begin(), buf_.begin() + n);
    t.secs = parseWrittenTrack(t.raw.data(), n, bytesPerTrack());
    if (!dk.warnedTracks) {
        dk.warnedTracks = true;
        neost::log::err("[FDC] %s: tracks held in memory will be lost on eject or exit "
                        "unless the entire disk is reformatted consistently\n", dk.path.c_str());
    }
    dk.stOverride[(dk.headTrack << 1) | side_] = std::move(t);
    touchMedia(dk);
    tryReformat(dk);
    return true;
}

// Le formatage peut finir par la piste zéro. Ne changer le découpage qu'une
// fois toutes les faces réécrites, sans supposer d'ordre physique des ID.
void Fdc::tryReformat(FloppyDisk& dk) {
    const size_t count = dk.stOverride.size();
    if (!dk.raw || !count || count * dk.spt * 512u != dk.image.size()
        || count % dk.sides != 0) return;
    const int spt = int(dk.stOverride.begin()->second.secs.size());
    if (spt < 1 || spt > 48 || spt == dk.spt) return;
    std::vector<uint8_t> image(count * spt * 512u);
    size_t i = 0;
    for (const auto& [key, track] : dk.stOverride) {
        const int tr = int(i / dk.sides), hd = int(i % dk.sides);
        if (key != (tr << 1 | hd) || int(track.secs.size()) != spt) return;
        bool seen[49]{};
        for (const auto& sec : track.secs) {
            if (sec.tr != tr || sec.hd != hd || sec.sr < 1 || sec.sr > spt || seen[sec.sr]
                || !sec.idCrcOk || !sec.hasData || !sec.dataCrcOk || sec.deleted
                || (sec.sz & 3) != SECTOR_SIZE_512 || sec.data.size() != 512) return;
            seen[sec.sr] = true;
            const auto off = lsnOffset(tr, hd, sec.sr, spt, dk.sides);
            std::copy(sec.data.begin(), sec.data.end(), image.data() + off);
        }
        ++i;
    }
    // Une image brute doit retrouver ce même découpage au remontage.
    int sectors = 0, sides = 0;
    findDiskDetails(image, sectors, sides);
    if (sectors != spt || sides != dk.sides) return;
    dk.image.swap(image);
    dk.writePending = true;
    dk.spt = spt;
    dk.stOverride.clear();
    updateFloppyDensity(&dk == &drive_[1] ? 1 : 0);
    writeBack(dk, 0, dk.image.size());
}

Fdc::FloppyDisk::StOverrideSector* Fdc::stOverrideFound(FloppyDisk::StOverrideTrack* ov) {
    if (ovSecIdx_ < 0 || ovSecIdx_ >= int(ov->secs.size())) return nullptr;
    return &ov->secs[ovSecIdx_];
}

bool Fdc::foundIdHasNoData() {
    if (driveSel_ < 0) return false;
    FloppyDisk& dk = drive_[driveSel_];
    if (dk.imgType == FloppyDisk::IMG_STX) {
        const auto* sec = foundStxSector();
        return sec && (sec->fdcStatus & StxImage::FLAG_RNF) && !(sec->fdcStatus & StxImage::FLAG_CRC)
            && sec->saveIndex < 0;
    }
    if (auto* ov = stOverrideHere())
        if (const auto* s = stOverrideFound(ov)) return !s->hasData;
    return false;
}

Fdc::FloppyDisk::StOverrideTrack* Fdc::stOverrideHere() {
    if (driveSel_ < 0) return nullptr;
    FloppyDisk& dk = drive_[driveSel_];
    if (dk.imgType != FloppyDisk::IMG_ST || dk.stOverride.empty()) return nullptr;
    auto it = dk.stOverride.find((dk.headTrack << 1) | side_);
    return it == dk.stOverride.end() ? nullptr : &it->second;
}

// Comparer le fichier entier avant de le remplacer, y compris les octets du
// conteneur que le décodage ne restitue pas (en-tête DIM, compression MSA).
static bool backingUnchanged(const std::string& path, const std::vector<uint8_t>& expected,
                             const std::vector<uint8_t>& header = {}) {
    std::ifstream file(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != std::streamoff(header.size() + expected.size())) return false;
    file.seekg(0);
    uint8_t buf[8192];
    for (const auto* part : {&header, &expected}) {
        for (size_t pos = 0; pos < part->size(); pos += sizeof(buf)) {
            const size_t n = std::min(sizeof(buf), part->size() - pos);
            if (!file.read(reinterpret_cast<char*>(buf), n) || std::memcmp(buf, part->data() + pos, n))
                return false;
        }
    }
    return true;
}

// Les secteurs isolés ST/DIM restent écrits en place. Une piste complète,
// une reprise après échec ou une MSA nécessitent un remplacement atomique.
void Fdc::writeBack(FloppyDisk& dk, uint64_t off, uint64_t len) {
    touchMedia(dk);   // l'image en mémoire a changé, persistée ou non (--disk-ro)
    if (!dk.raw || dk.path.empty() || off + len > dk.image.size()) return;
    if (!hostWriteBack_ || !dk.hostWriteBack) {
        dk.writePending = true;   // RAM seulement : une reprise pourra retenter la recopie
        return;
    }

    // Vérifier aussi les écritures ordinaires : après un conflit, aucun
    // secteur ne doit se retrouver dans l'image d'une autre session.
    const bool msa = dk.imgFormat == FloppyDisk::FMT_MSA;
    const bool resized = dk.host->image.size() != dk.image.size();
    const bool replace = dk.writePending || resized || (off == 0 && len == dk.image.size());
    // Tout abandon avant confirmation de l'écriture laisse l'alerte active.
    dk.writePending = true;
    const bool unchanged = msa ? backingUnchanged(dk.path, dk.host->container)
                               : backingUnchanged(dk.path, dk.host->image, dk.host->container);
    if (!unchanged) {
        neost::log::err("[FDC] %s: backing file removed or modified — write NOT persisted\n", dk.path.c_str());
        return;
    }
    if (replace && !msa) {
        std::vector<uint8_t> dim;
        if (dk.imgFormat == FloppyDisk::FMT_DIM) {
            dim = dk.host->container;
            if (resized) {
                dim[6] = uint8_t(dk.sides - 1);
                dim[8] = uint8_t(dk.spt);
                dim[12] = uint8_t(dk.image.size() / (512u * dk.spt * dk.sides) - 1);
            }
            dim.insert(dim.end(), dk.image.begin(), dk.image.end());
        }
        const auto& file = dim.empty() ? dk.image : dim;
        std::string why;
        if (neost::hostfile::replaceContents(dk.path, file.data(), file.size(), why)) {
            dk.host->image = dk.image;
            if (!dim.empty()) dk.host->container.assign(dim.begin(), dim.begin() + 32);
            dk.writePending = false;
        } else
            neost::log::err("[FDC] %s: %s — write NOT persisted\n", dk.path.c_str(), why.c_str());
        return;
    }

    if (dk.imgFormat == FloppyDisk::FMT_MSA) {
        // .MSA : format COMPRIMÉ par piste — aucune correspondance entre un offset de
        // secteur et une position dans le fichier. Il faut donc tout ré-encoder
        // (port de MSA_WriteDisk). Coût : une passe RLE sur ~720 Ko, négligeable
        // devant la rareté des écritures secteur, et ça préserve la sémantique
        // « write-through » que NeoST applique déjà aux .st (Hatari, lui, ne sauve
        // qu'à l'éjection — une coupure y perd la partie sauvegardée).
        std::vector<uint8_t> enc;
        // Préférer la géométrie BPB courante, comme MSA_WriteDisk. Si elle n'est
        // pas représentable (ex. 720 Ko, 9 spt, 1 face → 160 pistes), conserver
        // le découpage du conteneur monté : les mêmes octets bruts, BPB compris,
        // sont préservés sans produire une MSA que decodeMsa refuserait ensuite.
        if (!encodeMsa(dk.image, dk.spt, dk.sides, enc)
            && !encodeMsa(dk.image, dk.msaSpt, dk.msaSides, enc)) {
            neost::log::err("[FDC] %s: cannot re-encode .msa (geometry "
                                    "%d spt x %d sides incompatible with %zu B) — "
                                    "write NOT persisted\n",
                            dk.path.c_str(), dk.spt, dk.sides, dk.image.size());
            return;
        }
        // Écriture ATOMIQUE (tmp + rename) : réécrire un .msa en place, c'est le
        // reconstruire ENTIÈREMENT. Une coupure à mi-course laisserait un fichier
        // tronqué — donc une disquette définitivement illisible, là où le .st ne
        // perdrait qu'un secteur. Même précaution que l'écriture de neost.cfg. Un fichier
        // en lecture seule est refusé, comme l'ouverture d'une .st le serait : une reprise
        // d'état arrive ici sans que WPRT ait été consulté.
        std::string why;
        if (neost::hostfile::replaceContents(dk.path, enc.data(), enc.size(), why)) {
            dk.host->image = dk.image;
            dk.msaSpt = (enc[2] << 8) | enc[3];
            dk.msaSides = ((enc[4] << 8) | enc[5]) + 1;
            dk.host->container = std::move(enc);
            dk.writePending = false;
        } else
            neost::log::err("[FDC] %s: %s — write NOT persisted\n", dk.path.c_str(), why.c_str());
        return;
    }

    // .ST brut, et .DIM dont seul l'en-tête de 32 o décale les données : écriture
    // partielle in situ. L'en-tête .dim déjà présent dans le fichier est PRÉSERVÉ tel
    // quel — c'est aussi ce que fait Hatari, qui relit l'ancien en-tête pour ne pas
    // perdre ses champs non documentés ([D] dim.c:134-149 @ f0736b24). Cet en-tête du conteneur
    // reste distinct du BPB invité modifiable dans le secteur de boot.
    const uint64_t fileOff = off + (dk.imgFormat == FloppyDisk::FMT_DIM ? 32u : 0u);
    std::fstream f(neost::u8::path(dk.path), std::ios::binary | std::ios::in | std::ios::out);
    if (!f) {                        // image en lecture seule / FS virtuel non inscriptible
        neost::log::err("[FDC] %s: cannot open for writing — "
                                "sector NOT persisted\n", dk.path.c_str());
        return;
    }
    f.seekp(static_cast<std::streamoff>(fileOff));
    f.write(reinterpret_cast<const char*>(dk.image.data() + off), static_cast<std::streamsize>(len));
    f.close();   // vérifier aussi les erreurs d'E/S à la fermeture
    // Écriture in situ (pas d'atomicité possible sans réécrire tout le fichier) : on
    // ne peut plus annuler un secteur déchiré, mais on PRÉVIENT au lieu d'échouer en
    // silence — un disque plein laissait sinon une sauvegarde à moitié écrite sans
    // aucun signe (le .msa, lui, est atomique tmp+rename ci-dessus).
    if (f.good()) {
        std::copy_n(dk.image.data() + off, len, dk.host->image.data() + off);
        dk.writePending = false;
    } else
        neost::log::err("[FDC] %s: incomplete sector write at offset %llu "
                                "(disk full?) — image possibly corrupt\n",
                        dk.path.c_str(), static_cast<unsigned long long>(fileOff));
}

// =============================================================================
//  Chemin STX (Pasti) — port d'extern/hatari/src/floppies/stx.c (FDC_*_STX).
//  Champs ID RÉELS, statut FDC par secteur, bits fuzzy, timing variable. La
//  position angulaire vient de BitPosition (en BITS, 1 bit = 32 cycles FDC).
// =============================================================================
static constexpr int MFM_BIT = 32;   // 4 µs/bit × 8 MHz = 32 cycles FDC (FDC_DELAY_CYCLE_MFM_BIT), en DD ([B] WD177X-00 p. 1-1)

// Latence jusqu'au prochain champ ID + champs ID du secteur trouvé (stxNextSector_).
// Cf. FDC_NextSectorID_FdcCycles_STX.
//
// DENSITÉ (correction au-delà de Hatari) : BitPosition est exprimée en CELLULES DD
// dans le conteneur STX. Or `indexCurrentPosCycles` et `cyclesPerRev` suivent déjà
// le débit du média (÷ densité). Pour qu'une piste HD/ED (2×/4× plus d'octets, donc
// 2×/4× plus de bits) reste cohérente avec ce tour, on convertit bit→cycles et
// octet→cycles à la densité courante (MFM_BIT/dens, MFM_BYTE/dens). En DD (dens=1)
// les valeurs sont inchangées (32, 256) — aucune régression. Hatari multiplie par la
// constante DD brute, ce qui désaligne ses positions sur les images HD.
unsigned Fdc::captureTurn(unsigned turns) const {
    // L'horloge de l'index appartient à l'état FDC. Elle progresse d'une
    // période à chaque tour, indépendamment du compteur de délais des commandes.
    return turns > 1 ? unsigned((indexTime_ / cyclesPerRev()) % turns) : 0;
}

StxImage::Sector* Fdc::foundStxSector() {
    auto& dk = drive_[driveSel_];
    auto* base = dk.stx->findTrack(dk.headTrack, side_);
    if (!base) return nullptr;
    auto* track = dk.stx->capturedTrack(*base, unsigned(stxNextSector_) >> 8);
    const unsigned i = unsigned(stxNextSector_) & 255;
    return track && i < track->sectorsView().size() ? &track->sectorsView()[i] : nullptr;
}

int Fdc::nextSectorIDStx(int* pFdcCycles) {
    const int curPos = indexCurrentPosCycles();
    if (curPos < 0) return RET_NO_DRIVE;
    FloppyDisk& dk = drive_[driveSel_];
    StxImage::Track* t = dk.stx->findTrack(dk.headTrack, side_);
    if (!t) return RET_NO_DRIVE;

    const int dens    = densityFactor();
    const int mfmBit  = t->capturedDensity && !t->writeReinterpreted ? MFM_BIT : MFM_BIT / dens;
    const int mfmByte = int(MFM_BYTE) / dens;    // octet MFM à la densité du média
    const int period = bytesPerTrackStx(dk.headTrack, side_) * mfmByte;
    const unsigned turns = t->writeReinterpreted ? 1 : t->captureTurns;
    const unsigned current = captureTurn(turns);
    const StxImage::Sector* next = nullptr;
    int delay = 0;
    // Un ID absent ce tour-ci peut être lisible au suivant. Garder la référence
    // au secteur du tour retenu même si le DMA démarre après un nouvel index.
    for (unsigned ahead = 0; ahead <= turns && !next; ++ahead) {
        const unsigned turn = (current + ahead) % turns;
        const auto* capture = dk.stx->capturedTrack(*t, turn);
        if (!capture) continue;
        const auto& secs = capture->sectorsView();
        // 256 champs ID au plus par tour : stxNextSector_ code le secteur sur l'octet bas
        // (turn * 256 + i). Au-delà, l'index replié désignait un AUTRE secteur de la piste
        // (flux WRITE TRACK ou image forgés) ; le champ devient introuvable, sans confusion.
        for (std::size_t i = 0; i < secs.size() && i < 256; ++i) {
            delay = int(ahead) * period + int(secs[i].bitPosition) * mfmBit - 4 * mfmByte - curPos;
            if (delay <= 0 && (turns > 1 || ahead == 0)) continue;
            if (turns > 1 && ahead && indexCounter_ >= IP_ADDRESS_ID - int(ahead)) return RET_NO_DRIVE;
            stxNextSector_ = int(turn * 256 + i);
            next = &secs[i];
            break;
        }
    }
    if (!next) return RET_NO_DRIVE;
    const StxImage::Sector& sec = *next;
    nextID_TR_  = sec.idTrack;
    nextID_SR_  = sec.idSector;
    nextID_LEN_ = sec.idSize;
    // RNF + CRC tous deux posés ⇒ champ ID à CRC erroné ([B] WD177X-00 p. 1-18, S3).
    nextID_CRCOK_ = ((sec.fdcStatus & StxImage::FLAG_RNF) && (sec.fdcStatus & StxImage::FLAG_CRC)) ? 0 : 1;

    if (turns > 1) delayIndexPaced_ = true;
    *pFdcCycles = delay;
    return RET_OK;
}

// Lit le secteur stxNextSector_ dans le tampon, octet par octet, avec bits FUZZY
// (aléatoire à chaque lecture) et TIMING variable. Cf. FDC_ReadSector_STX.
uint8_t Fdc::readSectorStx(int* pSize) {
    FloppyDisk& dk = drive_[driveSel_];
    auto* found = foundStxSector();
    if (!found) return STR_RNF;
    auto& sec = *found;
    // RNF sans overlay : ID sans champ de données (Pasti). Un Write Sector lui en a écrit un.
    if ((sec.fdcStatus & StxImage::FLAG_RNF) && sec.saveIndex < 0) return STR_RNF;

    *pSize = sec.sectorSize;
    uint32_t readTime = sec.readTime;

    // Secteur réécrit par un 'write sector' → données de l'overlay, timing standard.
    const uint8_t* writeData = nullptr;
    uint8_t recordType = sec.fdcStatus & StxImage::FLAG_RECORD_TYPE;
    if (sec.saveIndex >= 0 && sec.saveIndex < int(dk.stx->saveSectors.size())) {
        const auto& save = dk.stx->saveSectors[sec.saveIndex];
        writeData = save.data.data();
        recordType = save.dataMark == 0xF8 ? StxImage::FLAG_RECORD_TYPE : 0;
        readTime = 0;
    }
    // Valeur standard : 32 µs/octet en DD, divisée par la densité du média (16 µs
    // en HD, 8 en ED) — même correction que nextSectorIDStx, sans quoi un secteur
    // HD durait deux secteurs et le suivant d'un multi-secteurs coûtait un tour.
    // Hatari (floppies/stx.c) garde la constante DD.
    if (readTime == 0) readTime = 32u * sec.sectorSize / uint32_t(densityFactor());
    readTime *= 8;                                        // µs → cycles FDC à 8 MHz

    const bool liveCrc = !writeData && sec.checkWeakCrc;
    uint16_t crc = sec.weakCrcSeed;
    double totalPrev = 0;
    for (int i = 0; i < sec.sectorSize; ++i) {
        uint8_t byte;
        if (!writeData) {
            byte = sec.pData ? sec.pData[i] : 0;
            if (sec.pFuzzy)                              // bits fuzzy : aléatoire hors masque
                byte = uint8_t((byte & sec.pFuzzy[i]) | (uint8_t(rngNext()) & ~sec.pFuzzy[i]));
        } else {
            byte = writeData[i];
        }

        // std::rint (demi-vers-pair, mode FE défaut) == le rint d'Hatari
        // (floppies/stx.c:1676/1682/1903) — lround (demi-loin-de-zéro) décalait
        // ±1 cyc la répartition des octets à timing variable (somme identique).
        uint16_t timing;
        if (sec.pTiming && !writeData) {                // timing spécifique par bloc de 16 o
            uint16_t tv = uint16_t((sec.pTiming[(i >> 4) * 2] << 8) + sec.pTiming[(i >> 4) * 2 + 1]);
            tv = uint16_t(tv * 32 + 28);                // 1 unité = 32 cyc + 28 cyc/bloc (Pasti.prg)
            if (i % 16 == 0) totalPrev = 0;
            const double totalCur = (double(tv) * ((i % 16) + 1)) / 16.0;
            timing = uint16_t(std::rint(totalCur - totalPrev));
            totalPrev += timing;
        } else {                                        // timing uniforme sur le secteur
            const double totalCur = (double(readTime) * (i + 1)) / sec.sectorSize;
            timing = uint16_t(std::rint(totalCur - totalPrev));
            totalPrev += timing;
        }
        if (liveCrc) crc = ipf::crc16Ccitt(&byte, 1, crc);
        bufferAddTiming(byte, timing);
    }
    // Un secteur réécrit porte un champ données neuf au CRC juste : l'erreur CRC
    // d'origine (champ données) ne survit pas à l'écriture.
    if (writeData) return recordType;
    if (liveCrc) {
        uint16_t suffix = sec.weakCrcSuffix;
        if (sec.weakCrcStable != 0xffff)
            suffix = uint16_t((suffix & sec.weakCrcStable) | (rngNext() & uint16_t(~sec.weakCrcStable)));
        const uint8_t bytes[] = {uint8_t(suffix >> 8), uint8_t(suffix)};
        return (ipf::crc16Ccitt(bytes, sizeof bytes, crc) ? STR_CRC : 0) | recordType;
    }
    return (sec.fdcStatus & StxImage::FLAG_CRC) | recordType;
}

// 'write sector' sur STX : stocke les données dans un overlay (relues ensuite à la
// place de l'original) et le persiste dans le fichier compagnon .wd1772 — au
// prochain montage de la STX, les écritures sont restaurées. Cf. FDC_WriteSector_STX.
uint8_t Fdc::writeSectorStx(int size) {
    FloppyDisk& dk = drive_[driveSel_];
    auto* found = foundStxSector();
    if (!found) return STR_RNF;
    auto& sec = *found;
    // RNF + CRC = CRC d'ID faux (Pasti) : jamais retenu par WS_CHECK, refusé par sûreté.
    // RNF seul = ID sans champ de données : le WD1772 ne cherche pas de marque avant
    // d'écrire, il écrit la sienne 22 octets après le CRC d'ID ([B] WD177X-00 p. 1-9,
    // 1-12) ; le secteur prend la taille annoncée par l'ID ([B] p. 1-5).
    if ((sec.fdcStatus & StxImage::FLAG_RNF) && (sec.fdcStatus & StxImage::FLAG_CRC)) return STR_RNF;
    if (sec.sectorSize == 0) sec.sectorSize = uint16_t(128u << (sec.idSize & 3));
    if (dk.stx->isStt()) {
        const auto* t = dk.stx->findTrack(dk.headTrack, side_);
        const auto index = unsigned(found - t->sectors.data());
        std::vector<uint8_t> data(sec.sectorSize);
        for (int i = 0; i < size && i < sec.sectorSize; ++i) data[i] = bufferReadBytePos(i);
        auto image = std::make_unique<StxImage>();
        if (!dk.stx->writeSttSector(dk.headTrack, side_, index, data, (cr_ & 1) ? 0xF8 : 0xFB, *image))
            return STR_RNF;
        return installSttWrite(dk, std::move(image));
    }
    // CRC seul (sans RNF) = erreur CRC du champ DONNÉES ([B] WD177X-00 p. 1-18, S3). Le WD1772 ne
    // contrôle que le CRC du champ ID ([B] p. 1-9, 1-10 ; concordant, [D] MAME wd_fdc.cpp:1028-1043
    // @ ce391499d37d, write_sector_continue, puis 2290-2313, champ données et CRC neufs) puis
    // écrit un champ données NEUF avec un CRC juste ([B] p. 1-12, « Write CRC ») : l'écriture
    // réussit et la relecture est saine. Hatari (stx.c FDC_WriteSector_STX) refuse ce cas en renvoyant CRC — contre son propre
    // commentaire (« ID field CRC ») — et sa machine à états, qui ne teste que RNF,
    // annonçait alors un SUCCÈS sans rien écrire : écriture perdue en silence.
    // Un CRC d'ID erroné est codé RNF+CRC par Pasti, déjà refusé ci-dessus.

    if (sec.saveIndex < 0) {
        StxImage::SaveSector ss;
        ss.track = uint8_t(dk.headTrack); ss.side = side_; ss.bitPos = sec.bitPosition;
        ss.idTrack = sec.idTrack; ss.idHead = sec.idHead;       // champ ID → bloc SECT
        ss.idSector = sec.idSector; ss.idSize = sec.idSize; ss.idCrc = sec.idCrc;
        // Dimensionné sur sec.sectorSize, PAS sur `size` : `size` vient du nextID_LEN_
        // figé au début du transfert, alors que la cible est re-résolue ici — et la
        // face peut avoir changé entre-temps (refreshDriveSide() relit le PSG à chaque
        // lecture du registre de statut, ce que l'invité fait en boucle). Les relectures
        // bouclent, elles, sur sec.sectorSize : un overlay plus court se lirait hors du
        // vector. Même garde que le chemin de chargement (StxImage::loadWd1772).
        ss.data.resize(sec.sectorSize, 0);
        dk.stx->saveSectors.push_back(std::move(ss));
        sec.saveIndex = int(dk.stx->saveSectors.size()) - 1;
        dk.stx->bindCapturedWrite(sec.saveIndex);
    }
    auto& save = dk.stx->saveSectors[sec.saveIndex];
    save.used = true;
    // L'overlay fait EXACTEMENT sec.sectorSize : c'est sur cette taille que bouclent
    // readSectorStx/readTrackStx (un overlay plus court se lirait hors du vector), et
    // c'est la seule que loadWd1772 accepte au rechargement. `size` vient du
    // nextID_LEN_ figé en début de transfert, alors que la cible est re-résolue ici et
    // que la face a pu changer entre-temps (refreshDriveSide relit le PSG à chaque
    // lecture du statut) : on borne donc la copie au lieu de dimensionner dessus.
    const int need = int(sec.sectorSize);
    if (int(save.data.size()) != need) save.data.assign(need, 0);
    for (int i = 0; i < size && i < need; ++i) save.data[i] = bufferReadBytePos(i);
    // [B] WD177X-00 p. 1-10 : a0=1 marque effacée ($F8, p. 1-13), a0=0 marque normale ($FB). CR reste
    // celui de la commande engagée (remplacements ignorés une fois le DMA parti).
    save.dataMark = (cr_ & 1) ? 0xF8 : 0xFB;
    stxPersist(dk);
    return 0;
}

// WRITE TRACK sur STX (cf. Hatari FDC_WriteTrack_STX) : on CONSERVE le flux brut
// écrit par le programme (timings ignorés) et on le persiste en bloc TRCK du
// .wd1772. Au-delà de Hatari (qui laisse la ré-interprétation en TODO), on PARSE
// aussitôt ce flux en secteurs lisibles (reinterpretSaveTrack) → les LECTURES
// suivantes voient le nouveau contenu. Le write track PRIME sur les 'write sector'
// précédents de la piste, qui sont invalidés.
//
// Piste ABSENTE de l'image (au-delà de sa dernière piste, face 1 d'une STX simple
// face) : [B] WD177X-00 p. 1-13 — formater, c'est placer la tête sur la piste voulue
// et lancer Write Track ; LOST DATA ne signale qu'un registre de données non servi.
// La piste est donc créée dans l'image (StxImage::addTrack) puis traitée comme une
// autre, et persistée en bloc NTRK. [D] Hatari stx.c:2036-2042 @ f0736b24 rend LOST
// DATA et perd l'écriture : défaut, non reproduit (B > D).
uint8_t Fdc::writeTrackStx() {
    FloppyDisk& dk = drive_[driveSel_];
    if (dk.stx->isStt()) {
        auto image = std::make_unique<StxImage>();
        if (!dk.stx->writeSttTrack(dk.headTrack, side_, {buf_.begin(), buf_.end()}, *image))
            return STR_LOST;
        return installSttWrite(dk, std::move(image));
    }
    StxImage::Track* t = dk.stx->findTrack(dk.headTrack, side_);
    if (!t) {
        t = dk.stx->addTrack(dk.headTrack, side_);
        // Inatteignable (tête ≤ MAX_TRACK = 90, face 0/1) : garde du format STX.
        if (!t) return STR_LOST;
        dk.sides = dk.stx->sides();      // face 1 créée : verifyTrack la tient pour présente
    }

    if (t->saveTrackIndex < 0) {
        dk.stx->saveTracks.emplace_back();
        t->saveTrackIndex = int(dk.stx->saveTracks.size()) - 1;
    }
    StxImage::SaveTrack& st = dk.stx->saveTracks[t->saveTrackIndex];
    st.track = uint8_t(dk.headTrack);
    st.side  = side_;
    st.data.assign(buf_.begin(), buf_.end());

    dk.stx->clearTrackWrites(*t);                  // efface aussi les calques des tours CTR
    dk.stx->reinterpretSaveTrack(*t);              // flux → secteurs relus à la place de l'original
    stxPersist(dk);
    return 0;
}

bool Fdc::saveStt(FloppyDisk& dk, const std::vector<uint8_t>& image) {
    std::string why;
    if (!backingUnchanged(dk.path, dk.host->image)) {
        why = "backing file removed or modified";
    } else if (dk.host->image == image) {
        return true;
    } else if (neost::hostfile::replaceContents(dk.path, image.data(), image.size(), why)) {
        dk.host->image = image;
        return true;
    }
    neost::log::err("[FDC] STT writes NOT persisted (%s: %s)\n", dk.path.c_str(), why.c_str());
    return false;
}

uint8_t Fdc::installSttWrite(FloppyDisk& dk, std::unique_ptr<StxImage> image) {
    if (hostWriteBack_ && dk.hostWriteBack && !saveStt(dk, image->baseBytes())) return STR_WPRT;
    dk.stx = std::move(image);
    dk.writePending = dk.stx->baseBytes() != dk.host->image;
    dk.sides = dk.stx->sides();
    updateFloppyDensity(driveSel_);
    touchMedia(dk);
    return 0;
}

void Fdc::persistDisk(int drive) {
    FloppyDisk& dk = drive_[drive & 1];
    if (!dk.present() || !hostWriteBack_ || !dk.hostWriteBack) return;
    if (!dk.stx) { writeBack(dk, 0, dk.image.size()); return; }
    if (dk.stx->isStt()) {
        dk.writePending = !saveStt(dk, dk.stx->baseBytes());
        return;
    }
    saveCompanion(dk);
}

// Un fichier compagnon n'a de sens que pour l'image qui a reçu les écritures.
// Vérifier aussi la base avant de créer, remplacer ou effacer le .wd1772.
void Fdc::saveCompanion(FloppyDisk& dk) {
    std::string why;
    if (!hostFileWritable(dk.path) || !backingUnchanged(dk.path, dk.host->image)) {
        why = "base image changed, missing or read-only";
    } else if (dk.stx->replaceWd1772(dk.wd1772Path, &why)) {
        dk.host->companion = dk.stx->hostCompanion();
        dk.writePending = false;
        return;
    }
    if (!dk.writePending)
        neost::log::err("[FDC] STX writes NOT persisted (%s: %s)\n", dk.wd1772Path.c_str(), why.c_str());
    dk.writePending = true;
}

void Fdc::stxPersist(FloppyDisk& dk) {
    if (!dk.stx) return;
    ++stxWrites_;     // l'overlay STX a changé : le retour arrière ne le franchit pas
    touchMedia(dk);
    if (hostWriteBack_ && dk.hostWriteBack && !dk.wd1772Path.empty()) saveCompanion(dk);
    else dk.writePending = true;
}

// READ ADDRESS sur STX : renvoie le VRAI champ ID du secteur. Cf. FDC_ReadAddress_STX.
uint8_t Fdc::readAddressStx() {
    const auto* found = foundStxSector();
    if (!found) return STR_RNF;
    const auto& sec = *found;
    bufferAdd(sec.idTrack);
    bufferAdd(sec.idHead);
    bufferAdd(sec.idSector);
    bufferAdd(sec.idSize);
    bufferAdd(uint8_t(sec.idCrc >> 8));
    bufferAdd(uint8_t(sec.idCrc));
    if ((sec.fdcStatus & StxImage::FLAG_RNF) && (sec.fdcStatus & StxImage::FLAG_CRC)) return STR_CRC;
    return 0;
}

// Le dump STX contient des octets décodés, pas les cellules MFM. Sans formule
// démontrée pour SyncPos, ne fusionner que les enregistrements dont l'ancre ID
// et les données originales concordent exactement, sur strictement moins d'un
// tour. Les protections/gaps/CRC des autres enregistrements restent tels quels.
static std::vector<uint8_t> stxTrackWithSectorWrites(
        const StxImage::Track& track, const std::vector<StxImage::SaveSector>& writes) {
    std::vector<uint8_t> bytes(track.pTrackImage, track.pTrackImage + track.trackImageSize);
    const size_t length = bytes.size();
    if (track.trackImageSyncPos != 0 || length <= 10) return bytes;
    // Le parse peut écrêter un dump tronqué. Sa fin n'est alors pas l'index :
    // conserver les fusions contiguës, sans boucler sur cette coupure artificielle.
    const size_t declaredLength = size_t(track.pTrackImage[-2])
        | (size_t(track.pTrackImage[-1]) << 8);
    const bool completeDump = declaredLength == length;
    struct Patch {
        size_t mark;
        const StxImage::SaveSector* write;
        bool ambiguous = false;
    };
    std::vector<Patch> patches;
    auto byte = [&](size_t pos) { return bytes[pos % length]; };
    // Le premier octet de synchro d'un READ TRACK réel n'est pas $A1 : le séparateur se cale dessus.
    // [A] Pistes brutes de 21 images STX relevées sur de vraies disquettes (2026-12-12) : sur 18 300
    //     marques de données, $14 (82 %), $C2 ou $E1, jamais $A1 ; l'ID varie davantage. Les deux
    //     suivants sont $A1. Le CRC, lui, couvre bien A1 A1 A1 ([B] WD177X-00 p. 1-18).
    auto sync = [&](size_t pos, uint8_t mark) {
        return byte(pos + 1) == 0xA1 && byte(pos + 2) == 0xA1 && byte(pos + 3) == mark;
    };
    for (const auto& sector : track.sectors) {
        if (sector.saveIndex < 0 || size_t(sector.saveIndex) >= writes.size()
                || sector.pFuzzy || !sector.pData || !sector.sectorSize
                || (sector.bitPosition & 7)) continue;
        const auto& write = writes[sector.saveIndex];
        if (write.data.size() != sector.sectorSize
                || (write.dataMark != 0xFB && write.dataMark != 0xF8)) continue;
        // Ne jamais ramener une ancre hors dump dans le tampon par modulo.
        const size_t id = sector.bitPosition / 8;
        if (id >= length) continue;
        const size_t start = id + length - 4;
        if (!completeDump && start % length + 10 > length) continue;
        if (!sync(start, 0xFE)) continue;
        uint8_t header[8];
        for (size_t i = 0; i < 8; ++i) header[i] = byte(start + i);
        header[0] = 0xA1;                                // cf. sync
        if (header[4] != sector.idTrack || header[5] != sector.idHead
                || header[6] != sector.idSector || header[7] != sector.idSize
                || byte(start + 8) != uint8_t(sector.idCrc >> 8)
                || byte(start + 9) != uint8_t(sector.idCrc)
                || crc16(header, 8) != sector.idCrc) continue;
        size_t limit = completeDump ? start + length
            : start + (length - start % length);
        for (size_t pos = start + 10; pos < limit
                && (completeDump || pos + 4 <= limit); ++pos) {
            if (sync(pos, 0xFE)) { limit = pos; break; }
        }
        size_t dam = 0, matches = 0;
        for (size_t pos = start + 10; pos + 4 <= limit; ++pos) {
            if (sync(pos, 0xFB) || sync(pos, 0xF8)) { dam = pos; ++matches; }
        }
        const size_t size = sector.sectorSize;
        const size_t end = dam + 4 + size + 2;
        if (matches != 1 || end > limit || end - start >= length) continue;
        if (!completeDump && start % length + (end - start) > length) continue;
        std::vector<uint8_t> record(4 + size);
        for (size_t i = 0; i < record.size(); ++i) record[i] = byte(dam + i);
        record[0] = 0xA1;                                // cf. sync
        if (!std::equal(record.begin() + 4, record.end(), sector.pData)) continue;
        const uint16_t stored = (uint16_t(byte(end - 2)) << 8) | byte(end - 1);
        // Secteur à erreur CRC données (CRC sans RNF) : le CRC du dump est faux par
        // construction ; l'égalité des données suffit à valider l'ancre.
        const bool dataCrcError = (sector.fdcStatus & StxImage::FLAG_CRC)
            && !(sector.fdcStatus & StxImage::FLAG_RNF);
        if (!dataCrcError && crc16(record.data(), int(record.size())) != stored) continue;
        patches.push_back({(dam + 3) % length, &write});
    }
    // Occuper aussi toutes les zones d'un candidat déjà ambigu : une collision
    // en chaîne doit invalider chaque participant, même au-delà de l'index.
    std::vector<int> owner(length, -1);
    for (size_t i = 0; i < patches.size(); ++i) {
        const size_t count = patches[i].write->data.size() + 3;
        for (size_t n = 0; n < count; ++n) {
            const size_t pos = (patches[i].mark + n) % length;
            if (owner[pos] >= 0) {
                patches[size_t(owner[pos])].ambiguous = true;
                patches[i].ambiguous = true;
            } else owner[pos] = int(i);
        }
    }
    for (const auto& patch : patches) {
        if (patch.ambiguous) continue;
        std::vector<uint8_t> record = {0xA1, 0xA1, 0xA1, patch.write->dataMark};
        record.insert(record.end(), patch.write->data.begin(), patch.write->data.end());
        const uint16_t crc = crc16(record.data(), int(record.size()));
        record.push_back(uint8_t(crc >> 8));
        record.push_back(uint8_t(crc));
        for (size_t n = 3; n < record.size(); ++n)
            bytes[(patch.mark + n - 3) % length] = record[n];
    }
    return bytes;
}

// READ TRACK sur STX : dump décodé de la piste si présent, sinon piste standard
// reconstruite à partir des secteurs. Cf. FDC_ReadTrack_STX.
uint8_t Fdc::readTrackStx(int track, int side) {
    FloppyDisk& dk = drive_[driveSel_];
    StxImage::Track* t = dk.stx->findTrack(track, side);
    if (!t) {                                            // piste absente → bruit
        for (int i = 0; i < bytesPerTrackStx(track, side); ++i) bufferAdd(uint8_t(rngNext()));
        return 0;
    }
    if (auto* capture = dk.stx->capturedTrack(*t, captureTurn(t->captureTurns))) t = capture;
    if (t->writeReinterpreted && t->saveTrackIndex >= 0
            && size_t(t->saveTrackIndex) < dk.stx->saveTracks.size()) {
        // TRCK/NTRK garde le flux de formatage, même sans champ ID. Reprendre
        // l'ordre de reinterpretSaveTrack pour distinguer aussi les ID répétés.
        const auto& flux = dk.stx->saveTracks[t->saveTrackIndex].data;
        const int length = bytesPerTrackStx(track, side);
        std::vector<wdtrack::Sector> fields;
        auto bytes = wdtrack::readback(flux.data(), int(flux.size()), length, &fields);
        bytes.resize(size_t(length), 0x4E);
        for (size_t i = 0; i < fields.size() && i < t->writeSectors.size(); ++i) {
            const int saved = t->writeSectors[i].saveIndex;
            if (saved < 0 || size_t(saved) >= dk.stx->saveSectors.size()) continue;
            const auto& write = dk.stx->saveSectors[saved];
            if (write.used) patchWrittenSector(bytes, fields, i, write.data, write.dataMark);
        }
        misreadFirstSyncs(bytes, fields);
        for (uint8_t b : bytes) bufferAdd(b);
        return 0;
    }
    if (t->pTrackImage && !t->writeReinterpreted) {     // conserver la disposition originale
        auto bytes = dk.stx->isStt()
            ? std::vector<uint8_t>(t->pTrackImage, t->pTrackImage + t->trackImageSize)
            : stxTrackWithSectorWrites(*t, dk.stx->saveSectors);
        if (t->capturedTrackStable.size() == bytes.size())
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                const auto mask = t->capturedTrackStable[i];
                if (mask != 0xff) bytes[i] = uint8_t((bytes[i] & mask) | (rngNext() & uint8_t(~mask)));
            }
        if (t->capturedTrackCycles.size() == bytes.size()) {
            for (std::size_t i = 0; i < bytes.size(); ++i) bufferAddTiming(bytes[i], t->capturedTrackCycles[i]);
            return 0;
        }
        const double readTime = 8000000.0 / 5.0;        // 1 tour à 300 tr/min
        double totalPrev = 0;
        for (int i = 0; i < t->trackImageSize; ++i) {
            const double totalCur = (readTime * (i + 1)) / t->trackImageSize;
            // Borner AVANT la conversion : `trackImageSize` vient du FICHIER et n'est
            // borné que par le haut (StxImage::clampImage rend min(taille annoncée,
            // octets restants), sans plancher). Le delta vaut 1 600 000 / taille, donc
            // il déborde uint16_t dès qu'une piste porte moins de 25 octets d'image —
            // et une conversion flottant→entier hors domaine est un comportement
            // INDÉFINI ([conv.fpint]), pas un enroulement : c'est ce que signale
            // -fsanitize=float-cast-overflow, utilisé ailleurs dans ce dépôt.
            const double raw = std::rint(totalCur - totalPrev);
            const uint16_t timing = uint16_t(std::min(raw, 65535.0));
            totalPrev += timing;
            bufferAddTiming(bytes[i], timing);
        }
        return 0;
    }
    // Pas d'image (ou piste réécrite) → reconstruire une piste standard à partir des secteurs.
    int trackSize = t->writeReinterpreted ? t->writeMfmSize : t->mfmSize;
    if (!t->writeReinterpreted && (t->flags & StxImage::TRACK_FLAG_SECTOR_BLOCK) == 0) trackSize /= 8;
    if (t->sectorsCountView() == 0) {
        for (int i = 0; i < trackSize; ++i) bufferAdd(uint8_t(rngNext()));
        return 0;
    }
    auto crcAdd = [](uint16_t& c, uint8_t b) {
        c ^= uint16_t(b) << 8;
        for (int k = 0; k < 8; ++k) c = (c & 0x8000) ? uint16_t((c << 1) ^ 0x1021) : uint16_t(c << 1);
    };
    for (int i = 0; i < GAP1; ++i) bufferAdd(0x4e);
    const std::vector<StxImage::Sector>& secs = t->sectorsView();
    for (int s = 0; s < int(secs.size()); ++s) {
        const StxImage::Sector& sec = secs[s];
        const int ssz = sec.sectorSize;
        if (bufferSize() + ssz + GAP2 + 10 + GAP3a + GAP3b + 4 + 2 + GAP4 >= trackSize) break;
        for (int i = 0; i < GAP2; ++i) bufferAdd(0x00);
        bufferAdd(FIRST_SYNC_READ); bufferAdd(0xa1); bufferAdd(0xa1); bufferAdd(0xfe);
        bufferAdd(sec.idTrack); bufferAdd(sec.idHead); bufferAdd(sec.idSector); bufferAdd(sec.idSize);
        bufferAdd(uint8_t(sec.idCrc >> 8)); bufferAdd(uint8_t(sec.idCrc));
        for (int i = 0; i < GAP3a; ++i) bufferAdd(0x4e);
        for (int i = 0; i < GAP3b; ++i) bufferAdd(0x00);
        uint16_t crc = 0xFFFF;
        bufferAdd(FIRST_SYNC_READ); crcAdd(crc, 0xa1); bufferAdd(0xa1); crcAdd(crc, 0xa1); bufferAdd(0xa1); crcAdd(crc, 0xa1);
        const bool hasWrite = sec.saveIndex >= 0 && sec.saveIndex < int(dk.stx->saveSectors.size());
        const uint8_t mark = hasWrite ? dk.stx->saveSectors[sec.saveIndex].dataMark
            : ((sec.fdcStatus & StxImage::FLAG_RECORD_TYPE) ? 0xF8 : 0xFB);
        bufferAdd(mark); crcAdd(crc, mark);
        const uint8_t* pData = sec.pData;
        if (hasWrite)
            pData = dk.stx->saveSectors[sec.saveIndex].data.data();
        for (int i = 0; i < ssz; ++i) { const uint8_t b = pData ? pData[i] : 0; bufferAdd(b); crcAdd(crc, b); }
        bufferAdd(uint8_t(crc >> 8)); bufferAdd(uint8_t(crc));
        for (int i = 0; i < GAP4; ++i) bufferAdd(0x4e);
    }
    while (bufferSize() < trackSize) bufferAdd(0x4e);
    return 0;
}

// =============================================================================
//  Recherche du prochain champ ID (latence rotationnelle), cf. FDC_NextSectorID_ST.
// =============================================================================
int Fdc::nextSectorID(int* pFdcCycles) {
    // Densité du média ≠ mode $FF860E (Mega STE, TT AJAX) → aucun champ ID lisible : la
    // commande tourne à vide et finit en RNF après 5 tours ([B] WD177X-00 p. 1-10 ; cf. Hatari
    // FDC_NextSectorID_FdcCycles_ST, retour NO_DRIVE_FLOPPY, [D] fdc.c:5190-5191 @ f0736b24).
    if (!selectedHeadPresent() || !canHandleDensity()) return RET_NO_DRIVE;
    if (drive_[driveSel_].imgType == FloppyDisk::IMG_STX) return nextSectorIDStx(pFdcCycles);
    const int curPos = indexCurrentPosBytes();
    if (curPos < 0) return RET_NO_DRIVE;                         // pas de lecteur/disque
    if (auto* ov = stOverrideHere()) {
        // Prochain champ ID de la piste reformatée, dans l'ordre angulaire du flux.
        if (ov->secs.empty()) return RET_NO_DRIVE;              // piste sans ID : RNF après 5 tours ([B] WD177X-00 p. 1-10)
        const FloppyDisk::StOverrideSector* next = nullptr;
        for (const auto& s : ov->secs) if (s.idPos + 1 > curPos) { next = &s; break; }
        int nbBytes;
        if (next) nbBytes = next->idPos + 1 - curPos;
        else { next = &ov->secs.front(); nbBytes = bytesPerTrack() - curPos + next->idPos + 1; }
        ovSecIdx_ = int(next - ov->secs.data());
        nextID_TR_ = next->tr; nextID_SR_ = next->sr; nextID_LEN_ = uint8_t(next->sz & 3);
        nextID_CRCOK_ = next->idCrcOk ? 1 : 0;
        *pFdcCycles = transferDelay(std::max(nbBytes, 1));
        return RET_OK;
    }
    FloppyDisk& dk = drive_[driveSel_];
    // PAS de test des faces de l'IMAGE ici : Hatari teste NumberOfHeads du LECTEUR
    // ([D] fdc.c:5184, 1165 @ f0736b24, = 2 par défaut). Les champs
    // ID sont synthétisés depuis le BPB quelle que soit la face (FDC_GetSectorsPerTrack
    // ignore Side, [D] fdc.c:1795 @ f0736b24) ; c'est la lecture des DONNÉES qui échoue sur la face
    // absente ([D] floppy.c:908 @ f0736b24 Side >= nSides → RNF en < 1 tour, cf. readSectorST). Les
    // jeux qui sondent la face 2 (Drakkhen, Bolo) obtiennent le RNF rapide, pas le
    // timeout 5 tours de l'ancien RET_NO_DRIVE (~1 s par sonde).
    // [B] WD177X-00 p. 1-6 : le 1772 n'a pas de comparaison de face (C/S : 1773 seul).
    // [B] WD177X-00, organigramme type II p. 1-10 (sha256 a2b26709) : une piste
    // sans ID attend cinq index. Vérifié après WRITE TRACK de $4E (testFdcTrackIdLocation).
    // Confirmé par [B] 1772-02 p. 1-35 et 1-36.
    // [F] La face absente d'un .st ne dit pas si le disque d'origine avait des IDs :
    // la synthèse héritée d'Hatari reste une convention de média, pas une propriété du 1772.
    // Si cette face était vierge, le RNF synthétique arrive trop tôt. Trancher demande
    // un dump de cette face ou une convention explicite du format, pas un recalage du FDC.
    if (dk.headTrack >= tracksPerDisk(driveSel_)) return RET_NO_DRIVE;  // piste inexistante

    const int maxSector = dk.spt;
    int trackPos = GAP1 + GAP2;                                  // position du 1er champ ID
    int i;
    for (i = 0; i < maxSector; ++i) {
        if (curPos < trackPos) break;                           // prochain secteur trouvé
        trackPos += RAW_SECTOR_512;
    }
    int nbBytes, nextSector;
    if (i == maxSector) {                                        // après le dernier ID → tour suivant
        nbBytes = bytesPerTrack() - curPos + GAP1 + GAP2;
        nextSector = 1;
    } else {
        nbBytes = trackPos - curPos;
        nextSector = i + 1;
    }
    nextID_TR_    = uint8_t(dk.headTrack);
    nextID_SR_    = uint8_t(nextSector);
    nextID_LEN_   = SECTOR_SIZE_512;
    nextID_CRCOK_ = 1;                                           // CRC toujours bon pour .ST
    *pFdcCycles = transferDelay(nbBytes);
    return RET_OK;
}

// =============================================================================
//  Moteur, fin de commande, vérification de piste.
// =============================================================================
bool Fdc::setMotorOn(uint8_t cr) {
    bool spinUp;
    // [B] WD177X-00 p. 1-7, 1-8 : h=0 et MO bas → MO monte et 6 tours d'attente ; MO haut → aucune
    // attente, quel que soit h. La p. 1-14 (Write Track) monte MO avant de tester h ; les organigrammes
    // p. 1-7 et 1-9 ne le montent que dans la branche spin-up, muets donc pour h=1 moteur arrêté.
    // [D] fdc.c:4052-4070 @ f0736b24 : le moteur démarre dans tous les cas, comme ici.
    if (!(cr & CMD_BIT_SPINUP) && !(str_ & STR_MOTOR)) {        // spin-up demandé, moteur arrêté
        updateStr(STR_SPINUP, 0);                              // efface le bit spin-up
        indexCounter_ = 0;                                     // compteur de la séquence de spin-up
        spinUp = true;
    } else {
        spinUp = false;
    }
    const bool wasOff = !(str_ & STR_MOTOR);
    updateStr(0, STR_MOTOR);                                    // démarre le moteur
    if (wasOff) emitSound(FdcSound::MotorOn);
    if (driveSel_ >= 0 && drive_[driveSel_].present()) {
        if (indexTime_ == 0) indexInit();                      // position d'index aléatoire au démarrage ([D] fdc.c:4083 @ f0736b24)
    }
    return spinUp;
}

int Fdc::cmdComplete(bool doInt) {
    updateStr(STR_BUSY, 0);                                     // BUSY tombe ([B] WD177X-00 p. 1-5)
    if (doInt) fdcSetIrq(IRQ_COMPLETE);
    command_ = CMD_MOTOR_STOP;                                  // fausse commande : arrêt du moteur
    commandState_ = RUN_MOTOR_STOP;
    return CMD_IMMEDIATE;
}

// Vérif piste type I : pour .ST la piste est toujours correcte, sauf face absente.
// [B] WD177X-00 p. 1-8 : TR comparé à la piste de l'ID, CRC vérifié. Le test de face vient
// d'Hatari ([D] fdc.c:2499-2558 @ f0736b24) ; sur 1772 seule l'absence d'ID le justifierait (p. 1-6).
bool Fdc::verifyTrack() {
    if (!selectedHeadPresent() || !drive_[driveSel_].present()) return false;
    if (nextID_TR_ != tr_) return false;
    // [B] WD177X-00 p. 1-6/7, p. 1-8 : piste juste mais CRC d'ID faux → le bit CRC est posé et l'ID suivant lu ;
    // un bon ID l'efface. Touche les seules images STX.
    if (nextID_CRCOK_ == 0) { updateStr(0, STR_CRC); return false; }
    updateStr(STR_CRC, 0);
    if (side_ == 1 && drive_[driveSel_].sides != 2) return false;
    return true;
}

int Fdc::updateMotorStop() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_MOTOR_STOP:
        indexCounter_ = 0;
        commandState_ = RUN_MOTOR_STOP_WAIT;
        [[fallthrough]];
     case RUN_MOTOR_STOP_WAIT:
        if (indexCounter_ < IP_MOTOR_OFF) {                    // attend 9 tours d'inactivité ([B] WD177X-00 p. 1-7)
            fdcCycles = spinWaitDelay();
            break;
        }
        [[fallthrough]];
     case RUN_MOTOR_STOP_COMPLETE:
        indexCounter_ = 0;
        indexTime_ = 0;                                        // arrête le comptage d'index
        updateStr(STR_MOTOR, 0);                               // coupe le moteur (garde le bit spin-up : [A] rapporté, fdc.c:2600 @ 36a8acf0, « verified on a real STF »)
        emitSound(FdcSound::MotorOff);
        command_ = CMD_NULL;                                   // dernier état : FDC inactif
        fdcCycles = 0;
        break;
    }
    return fdcCycles;
}

// =============================================================================
//  Machine à états : commandes type I (RESTORE / SEEK / STEP).
// =============================================================================
int Fdc::updateRestore() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_RE_SEEK0:
        if (setMotorOn(cr_)) { commandState_ = RUN_RE_SEEK0_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_RE_SEEK0_MOTORON; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RE_SEEK0_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_RE_SEEK0_MOTORON:
        updateStr(0, STR_SPINUP);
        replaceCommandPossible_ = false;
        // [B] WD177X-00 p. 1-7 (organigramme, branche Restore) : $FF → TR, 0 → DR ; p. 1-8 : 255 pas au plus.
        // [D] fdc.c:2658 @ f0736b24 : TR à 255 une fois le spin-up passé, quand le remplacement n'est plus possible.
        // (La flèche SEEK du même organigramme aboutit aussi à « 0 TO DR » : coquille, la p. 1-8 dit que DR porte la piste visée.)
        // [B] p. 1-7 : DSR (0) < TR ($FF) → RESET DIRECTION : un STEP ($20-$3F) après un Restore repart vers la
        // piste 0. [D] fdc.c:1209, 2828-2830, 4185, 4209 @ f0736b24 ne touche ni DR ni le sens : la fiche prime.
        dr_ = 0;
        stepDir_ = -1;
        tr_ = 0xff;                                            // 255 tentatives max vers la piste 0
        commandState_ = RUN_RE_SEEK0_LOOP;
        [[fallthrough]];
     case RUN_RE_SEEK0_LOOP:
        // [B] WD177X-00 p. 1-8 : après 255 pas sans TR00, Seek Error n'est posé que « providing the V flag is
        // set ». [D] fdc.c:2662-2667 @ f0736b24 le pose quel que soit V : la fiche prime.
        if (tr_ == 0) {                                        // piste 0 non atteinte après 255 essais
            if (cr_ & CMD_BIT_VERIFY) updateStr(0, STR_RNF);
            updateStr(STR_TR00, 0);
            fdcCycles = cmdComplete(true);
            break;
        }
        // La tête bouge dès qu'un lecteur ACTIVÉ est sélectionné — disque monté ou
        // pas (Hatari [D] fdc.c:2670-2678 @ f0736b24 teste `Enabled`, jamais l'insertion ; les
        // lecteurs NeoST sont toujours activés). RESTORE lecteur vide atteint donc
        // la piste 0 avec TR00=1 (l'ancien gate present() décomptait 255 essais
        // sans bouger → RNF + TR00=0, ~1,5 s de délai fantôme).
        if (driveSel_ < 0 || drive_[driveSel_].headTrack != 0) {
            updateStr(STR_TR00, 0);
            tr_--;
            if (driveSel_ >= 0) stepHead(-1);
            fdcCycles = STEP_RATE_MS[cr_ & 3] * 1000 * 8;
        } else {                                              // tête sur la piste 0 ([B] WD177X-00 p. 1-8 : TR ← 0)
            updateStr(0, STR_TR00);
            tr_ = 0;
            commandState_ = RUN_RE_VERIFY;
            fdcCycles = CMD_IMMEDIATE;
        }
        break;
     case RUN_RE_VERIFY:
        if (cr_ & CMD_BIT_VERIFY) { commandState_ = RUN_RE_VERIFY_HEAD; fdcCycles = int(HEAD_LOAD); }
        else                      { commandState_ = RUN_RE_COMPLETE;   fdcCycles = CMD_COMPLETE; }
        break;
     // [B] WD177X-00 p. 1-6, 1-8 : verify après le settling ; bon ID → RAZ de CRC, puis INTRQ.
     case RUN_RE_VERIFY_HEAD:
        indexCounter_ = 0;
        [[fallthrough]];
     case RUN_RE_VERIFY_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) {                 // pas de bon champ ID après 5 tours ([B] WD177X-00 p. 1-7 ; cf. IP_ADDRESS_ID)
            NEOST_F("fdc.rnf_revs_a");
            updateStr(0, STR_RNF);
            commandState_ = RUN_RE_COMPLETE;
            fdcCycles = CMD_COMPLETE;
            break;
        }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(10); commandState_ = RUN_RE_VERIFY_CHECK; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
            commandState_ = RUN_RE_VERIFY_NEXT;
        }
        break;
     case RUN_RE_VERIFY_CHECK:
        if (verifyTrack()) { updateStr(STR_RNF, 0); commandState_ = RUN_RE_COMPLETE; fdcCycles = CMD_COMPLETE; }
        else               { commandState_ = RUN_RE_VERIFY_NEXT; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RE_COMPLETE:
        fdcCycles = cmdComplete(true);
        break;
    }
    return fdcCycles;
}

int Fdc::updateSeek() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_SE_TOTRACK:
        if (setMotorOn(cr_)) { commandState_ = RUN_SE_TOTRACK_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_SE_TOTRACK_MOTORON; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_SE_TOTRACK_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_SE_TOTRACK_MOTORON:
        updateStr(0, STR_SPINUP);
        replaceCommandPossible_ = false;
        // [B] WD177X-00 p. 1-7, p. 1-8 : TR comparé à DR, sens selon DSR > TR, un pas par tour de boucle
        // puis délai r1 r0 ; à l'égalité on passe au verify.
        if (tr_ == dr_) { commandState_ = RUN_SE_VERIFY; fdcCycles = CMD_IMMEDIATE; }
        else {
            stepDir_ = (dr_ < tr_) ? -1 : 1;
            tr_ = uint8_t(tr_ + stepDir_);
            fdcCycles = STEP_RATE_MS[cr_ & 3] * 1000 * 8;
            updateStr(STR_TR00, 0);
            // Tête déplacée dès qu'un lecteur activé est sélectionné, disque ou
            // pas (Hatari [D] fdc.c:2838-2862 @ f0736b24 — cf. commentaire RESTORE).
            if (driveSel_ >= 0) {
                int& ht = drive_[driveSel_].headTrack;
                if (ht == MAX_TRACK && stepDir_ == 1) {       // au-delà de la piste max ([D] fdc.c:2841-2845 @ f0736b24)
                    commandState_ = RUN_SE_VERIFY; fdcCycles = CMD_IMMEDIATE;
                } else if (ht == 0 && stepDir_ == -1) {       // butée piste 0 ([B] WD177X-00 p. 1-7 : 0 → TR, sans pas ni délai)
                    tr_ = 0; commandState_ = RUN_SE_VERIFY; fdcCycles = CMD_IMMEDIATE;
                } else stepHead(stepDir_);
                if (ht == 0) updateStr(0, STR_TR00);
            }
        }
        break;
     case RUN_SE_VERIFY:
        if (cr_ & CMD_BIT_VERIFY) { commandState_ = RUN_SE_VERIFY_HEAD; fdcCycles = int(HEAD_LOAD); }
        else                      { commandState_ = RUN_SE_COMPLETE;   fdcCycles = CMD_COMPLETE; }
        break;
     case RUN_SE_VERIFY_HEAD:
        indexCounter_ = 0;
        [[fallthrough]];
     case RUN_SE_VERIFY_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) {
            NEOST_F("fdc.rnf_revs_b");
            updateStr(0, STR_RNF);
            commandState_ = RUN_SE_COMPLETE;
            fdcCycles = CMD_COMPLETE;
            break;
        }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(10); commandState_ = RUN_SE_VERIFY_CHECK; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
            commandState_ = RUN_SE_VERIFY_NEXT;
        }
        break;
     case RUN_SE_VERIFY_CHECK:
        if (verifyTrack()) { updateStr(STR_RNF, 0); commandState_ = RUN_SE_COMPLETE; fdcCycles = CMD_COMPLETE; }
        else               { commandState_ = RUN_SE_VERIFY_NEXT; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_SE_COMPLETE:
        fdcCycles = cmdComplete(true);
        break;
    }
    return fdcCycles;
}

int Fdc::updateStep() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_ST_ONCE:
        if (setMotorOn(cr_)) { commandState_ = RUN_ST_ONCE_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_ST_ONCE_MOTORON; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_ST_ONCE_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_ST_ONCE_MOTORON:
        updateStr(0, STR_SPINUP);
        replaceCommandPossible_ = false;
        // [B] WD177X-00 p. 1-6 (u), p. 1-8 : TR mis à jour si u=1, sens du dernier pas ; p. 1-7 : TR ajusté
        // avant le test de la piste 0.
        if (cr_ & CMD_BIT_UPDATETRACK) tr_ = uint8_t(tr_ + stepDir_);
        fdcCycles = STEP_RATE_MS[cr_ & 3] * 1000 * 8;
        updateStr(STR_TR00, 0);
        // Tête déplacée dès qu'un lecteur activé est sélectionné, disque ou
        // pas (Hatari [D] fdc.c:3004-3021 @ f0736b24 — cf. commentaire RESTORE).
        // [D] Hatari fdc.c:3006-3007 @ f0736b24 : butée de piste max, sans délai (fiche muette, c'est le lecteur).
        // [B] WD177X-00 p. 1-7 : tête en piste 0 et sens sortant → 0 → TR, quel que soit u, sans pas ni délai.
        // [D] fdc.c:2998, 3009-3010 @ f0736b24 garde TR, voire le passe à $FF si u=1 : la fiche prime.
        if (driveSel_ >= 0) {
            int& ht = drive_[driveSel_].headTrack;
            if (ht == MAX_TRACK && stepDir_ == 1)       fdcCycles = CMD_IMMEDIATE;
            else if (ht == 0 && stepDir_ == -1)         { tr_ = 0; fdcCycles = CMD_IMMEDIATE; }
            else stepHead(stepDir_);
            if (ht == 0) updateStr(0, STR_TR00);
        }
        commandState_ = RUN_ST_VERIFY;
        break;
     case RUN_ST_VERIFY:
        if (cr_ & CMD_BIT_VERIFY) { commandState_ = RUN_ST_VERIFY_HEAD; fdcCycles = int(HEAD_LOAD); }
        else                      { commandState_ = RUN_ST_COMPLETE;   fdcCycles = CMD_COMPLETE; }
        break;
     case RUN_ST_VERIFY_HEAD:
        indexCounter_ = 0;
        [[fallthrough]];
     case RUN_ST_VERIFY_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) {
            NEOST_F("fdc.rnf_revs_c");
            updateStr(0, STR_RNF);
            commandState_ = RUN_ST_COMPLETE;
            fdcCycles = CMD_COMPLETE;
            break;
        }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(10); commandState_ = RUN_ST_VERIFY_CHECK; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
            commandState_ = RUN_ST_VERIFY_NEXT;
        }
        break;
     case RUN_ST_VERIFY_CHECK:
        if (verifyTrack()) { updateStr(STR_RNF, 0); commandState_ = RUN_ST_COMPLETE; fdcCycles = CMD_COMPLETE; }
        else               { commandState_ = RUN_ST_VERIFY_NEXT; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_ST_COMPLETE:
        fdcCycles = cmdComplete(true);
        break;
    }
    return fdcCycles;
}

// =============================================================================
//  Machine à états : commandes type II (READ/WRITE SECTOR).
// =============================================================================
int Fdc::updateReadSectors() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_RS_READDATA:
        if (setMotorOn(cr_)) { commandState_ = RUN_RS_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_RS_HEADLOAD; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RS_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     // [B] WD177X-00 p. 1-6, p. 1-8, p. 1-9 : E=1, délai avant la recherche d'ID (15 ms sur 1772). Vaut pour
     // RS, WS, RA, RT, WT.
     case RUN_RS_HEADLOAD:
        if (cr_ & CMD_BIT_HEADLOAD) { commandState_ = RUN_RS_MOTORON; fdcCycles = int(HEAD_LOAD); break; }
        [[fallthrough]];
     case RUN_RS_MOTORON:
        replaceCommandPossible_ = false;
        indexCounter_ = 0;
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        commandState_ = RUN_RS_NEXT;
        fdcCycles = CMD_IMMEDIATE;
        break;
     // [B] WD1772-02, Handbook 1986 (SHA-256 7d66246a…), p. 1-35 et 1-36 :
     // cinq index sans ID valide en type II, en lecture comme en écriture.
     // [B] p. 1-8, 1-10 et [D] fdc.c:156-159 @ f0736b24 : sans index, pas de RNF, attente sans fin.
     case RUN_RS_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) { commandState_ = RUN_RS_RNF; fdcCycles = CMD_IMMEDIATE; break; }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(10); commandState_ = RUN_RS_CHECK; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
        }
        break;
     // [B] WD177X-00 p. 1-10 : TR, SR, puis CRC de l'ID. Pas de comparaison de face sur 1772 (p. 1-6).
     // [B] p. 1-10, p. 1-18 (S3) : TR et SR justes mais CRC d'ID faux → le bit CRC est posé, et s'il n'y a pas
     // de bon ID le statut final vaut RNF+CRC. [D] fdc.c:3249-3258 @ f0736b24 rend RNF seul : la fiche prime.
     // Idem WS_CHECK. Touche les seules images STX.
     case RUN_RS_CHECK:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        if (nextID_TR_ == tr_ && nextID_SR_ == sr_) updateStr(nextID_CRCOK_ ? STR_CRC : 0, nextID_CRCOK_ ? 0 : STR_CRC);
        if (nextID_TR_ == tr_ && nextID_SR_ == sr_ && nextID_CRCOK_) {
            commandState_ = RUN_RS_TRANSFER_START;
            fdcCycles = transferDelay(GAP3a + GAP3b + 3 + 1);  // jusqu'aux données ([B] WD177X-00 p. 1-9 : marque sous 43 octets en MFM)
        } else {
            commandState_ = RUN_RS_NEXT; fdcCycles = CMD_IMMEDIATE;
        }
        break;
     // [B] WD177X-00 p. 1-9 (Read Sector) : pas de marque de données dans les 43 octets qui
     // suivent le CRC d'ID → l'ID est recherché à nouveau, et RNF ne tombe qu'après cinq
     // tours ; un doublon de l'ID porteur de données est donc lu au passage.
     // [D] Hatari stx.c:1626-1627 @ f0736b24 (FDC_ReadSector_STX) rend RNF aussitôt sur un ID
     // Pasti sans données, 1731-1732 de même en écriture : la fiche prime. Seul titre touché de la collection : Lethal Xcess
     // disque 1, piste 79 face 1, secteur 1 (A/B du 2026-11-11, docs/CASE_STUDIES.md).
     case RUN_RS_TRANSFER_START:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        if (foundIdHasNoData()) {
            commandState_ = RUN_RS_NEXT;
            fdcCycles = transferDelay(43 - (GAP3a + GAP3b + 3 + 1));   // fin de la fenêtre de 43 octets
            break;
        }
        {
            bufferReset();
            int size = 0;
            statusTemp_ = readSectorST(uint8_t(drive_[driveSel_].headTrack), sr_, side_, &size);
            // bufferSize()==0 : secteur de taille 0 d'une STX malformée → la boucle
            // de transfert lirait bufTiming_/buf_ vides. Traité comme RNF.
            if ((statusTemp_ & STR_RNF) || bufferSize() == 0) { commandState_ = RUN_RS_RNF; fdcCycles = CMD_IMMEDIATE; }
            else {
                // Type d'enregistrement (« deleted data ») depuis le statut du secteur
                // (toujours 0 pour .ST, possiblement posé pour STX).
                // [B] WD177X-00 p. 1-11 : posé à la marque, avant le 1er octet, comme ici ; la p. 1-9
                // écrit « at the end of the Read operation ». Cf. en-tête.
                if (statusTemp_ & STR_RECTYPE) { NEOST_F("fdc.rectype_date"); updateStr(0, STR_RECTYPE); }
                else                            updateStr(STR_RECTYPE, 0);
                commandState_ = RUN_RS_TRANSFER_LOOP;
                fdcCycles = int(bufferReadTiming());          // délai du 1er octet (timing STX variable)
            }
        }
        break;
     // [D] fdc.c:145-152 @ f0736b24 : le DMA sert toujours DRQ, donc LOST DATA ne monte jamais sur ST.
     // [B] WD177X-00 p. 1-11 décrit le bit sans parler du DMA : fiche muette sur ce câblage.
     case RUN_RS_TRANSFER_LOOP:
        fifoPush(bufferReadByte());                           // 1 octet → FIFO DMA
        if (bufPos_ < bufferSize()) fdcCycles = int(bufferReadTiming());
        else { commandState_ = RUN_RS_CRC; fdcCycles = transferDelay(2); }  // 2 octets de CRC
        break;
     case RUN_RS_CRC:
        // CRC toujours bon pour .ST ; pour STX, une ERREUR CRC volontaire (protection)
        // est remontée dans le statut et termine la commande, même en multi-secteurs
        // ([B] WD177X-00 p. 1-9, 1-11 ; cf. Hatari READSECTORS_CRC, [D] fdc.c:3313-3319 @ f0736b24).
        if (statusTemp_ & STR_CRC) { updateStr(0, STR_CRC); fdcCycles = cmdComplete(true); }
        else                       { commandState_ = RUN_RS_MULTI; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RS_MULTI:
        if (cr_ & CMD_BIT_MULTI) {                            // multi-secteurs : secteur suivant ([B] WD177X-00 p. 1-9, 1-11)
            sr_++; indexCounter_ = 0;
            commandState_ = RUN_RS_NEXT; fdcCycles = CMD_IMMEDIATE;
        } else {
            commandState_ = RUN_RS_COMPLETE; fdcCycles = CMD_COMPLETE;
        }
        break;
     case RUN_RS_RNF:
        updateStr(0, STR_RNF); fdcCycles = cmdComplete(true); break;
     case RUN_RS_COMPLETE:
        fdcCycles = cmdComplete(true); break;
    }
    return fdcCycles;
}

int Fdc::updateWriteSectors() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_WS_WRITEDATA:
        if (setMotorOn(cr_)) { commandState_ = RUN_WS_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_WS_HEADLOAD; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_WS_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_WS_HEADLOAD:
        if (cr_ & CMD_BIT_HEADLOAD) { commandState_ = RUN_WS_MOTORON; fdcCycles = int(HEAD_LOAD); break; }
        [[fallthrough]];
     case RUN_WS_MOTORON:
        // Protection en écriture testée APRÈS la montée en régime (6 index si h=0) et
        // le délai E de 15 ms, avant la recherche d'ID : [B] WD177X-00 p. 1-9, organigramme
        // type II (la p. 1-2 dit WPRT échantillonné à la réception, l'organigramme est plus
        // précis ; concordant, [D] MAME wd_fdc.cpp:1005-1012, 1051-1055 @ ce391499d37d,
        // write_sector_continue : WPRT testé à SETTLE_DONE, après montée en régime et délai E,
        // re-testé à chaque secteur).
        // Hatari la teste dès le premier événement, avant le moteur ([D] fdc.c:3381-3382
        // @ f0736b24) : l'erreur tombait sans démarrage.
        // Re-testée à chaque secteur d'un multi-secteurs (retour par MOTORON ; [B] p. 1-11,
        // connecteur 4 de la p. 1-9).
        // Sans disquette, le lecteur présente WPRT actif — la règle que le statut type I
        // applique déjà ([D] fdc.c:4875-4880 @ f0736b24) — et la puce termine donc
        // sur WRITE PROTECT ([B] WD177X-00 p. 1-9). Ne tester la languette que d'un
        // disque PRÉSENT laissait la commande chercher un ID sous une tête sans média :
        // BUSY sans fin, INTRQ jamais levée.
        if (driveSel_ >= 0 && (!drive_[driveSel_].present() || diskWriteProtected(driveSel_))) {
            updateStr(0, STR_WPRT);
            fdcCycles = cmdComplete(true);
            break;
        }
        updateStr(STR_WPRT, 0);
        replaceCommandPossible_ = false;
        indexCounter_ = 0;
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        commandState_ = RUN_WS_NEXT;
        fdcCycles = CMD_IMMEDIATE;
        break;
     case RUN_WS_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) { commandState_ = RUN_WS_RNF; fdcCycles = CMD_IMMEDIATE; break; }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(10); commandState_ = RUN_WS_CHECK; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
        }
        break;
     case RUN_WS_CHECK:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        if (nextID_TR_ == tr_ && nextID_SR_ == sr_) updateStr(nextID_CRCOK_ ? STR_CRC : 0, nextID_CRCOK_ ? 0 : STR_CRC);
        if (nextID_TR_ == tr_ && nextID_SR_ == sr_ && nextID_CRCOK_) {
            commandState_ = RUN_WS_TRANSFER_START;
            fdcCycles = transferDelay(GAP3a + GAP3b + 3 + 1);
        } else {
            commandState_ = RUN_WS_NEXT; fdcCycles = CMD_IMMEDIATE;
        }
        break;
     // [B] WD177X-00 p. 1-9, 1-10, 1-12 : après le CRC de l'ID, 22 octets, 12 zéros, puis la marque : le
     // délai de RUN_WS_CHECK couvre ces 38 octets. p. 1-5 : taille d'après le champ longueur.
     // ⚠ [B] p. 1-10, 1-12 : DRQ non servi à temps → Lost Data, fin de commande avant écriture. Ici jamais : écart non corrigé.
     // Fiche muette sur le DMA du ST : [D] fdc.c:145-149, 5316 @ f0736b24 le dit toujours servi, des
     // zéros partant sur le disque si le compteur DMA vaut 0.
     // [F] Tranché par un Write Sector à compteur DMA nul sur un vrai ST, statut relu.
     case RUN_WS_TRANSFER_START:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        bufferReset();
        dmaBytesToTransfer_ = 128 << (nextID_LEN_ & 3);       // 512 o pour .ST
        commandState_ = RUN_WS_TRANSFER_LOOP;
        fdcCycles = CMD_IMMEDIATE;
        break;
     case RUN_WS_TRANSFER_LOOP:
        // [F] Échantillonner la protection réelle avant chaque octet DMA. ⚠ [B] 1772-02 p. 1-28 (broche 25)
        // ne parle que d'un échantillonnage à la réception de la commande.
        // Une réouverture avant le CRC ne doit pas valider le tampon refusé.
        // À mesurer sur ST en capturant WPRT, DRQ, WG et INTRQ pendant l’écriture.
        if (driveSel_ >= 0 && diskWriteProtected(driveSel_)) {
            updateStr(0, STR_WPRT);
            fdcCycles = cmdComplete(true);
            break;
        }
        if (dmaBytesToTransfer_-- > 0) {
            bufferAdd(fifoPull());                            // 1 octet ← FIFO DMA
            fdcCycles = transferDelay(1);
        } else {
            commandState_ = RUN_WS_CRC; fdcCycles = transferDelay(2);
        }
        break;
     // [B] WD177X-00 p. 1-12, 1-13 : 2 octets de CRC, 1 octet $FF, puis INTRQ 24 µs (MFM) après le dernier CRC.
     // [D] fdc.c:3549, 433 @ f0736b24 finit ~1 µs après le CRC : la fiche prime.
     case RUN_WS_CRC:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }  // pas de lecteur → on attend (même état)
        {
            const uint8_t st = writeSectorST(uint8_t(drive_[driveSel_].headTrack), sr_, side_, bufferSize());
            if (st & STR_RNF) { commandState_ = RUN_WS_RNF; fdcCycles = CMD_IMMEDIATE; }
            else if (st & STR_WPRT) {     // lecteur devenu protégé en cours de commande
                updateStr(0, STR_WPRT);
                commandState_ = RUN_WS_COMPLETE; fdcCycles = CMD_COMPLETE;
            }
            else              { commandState_ = RUN_WS_MULTI; fdcCycles = 24 * 8 - CMD_COMPLETE; }
        }
        break;
     case RUN_WS_MULTI:
        if (cr_ & CMD_BIT_MULTI) {
            sr_++;
            commandState_ = RUN_WS_MOTORON; fdcCycles = CMD_IMMEDIATE;
        } else {
            commandState_ = RUN_WS_COMPLETE; fdcCycles = CMD_COMPLETE;
        }
        break;
     case RUN_WS_RNF:
        updateStr(0, STR_RNF); fdcCycles = cmdComplete(true); break;
     case RUN_WS_COMPLETE:
        fdcCycles = cmdComplete(true); break;
    }
    return fdcCycles;
}

// =============================================================================
//  Machine à états : commandes type III (READ ADDRESS / READ TRACK / WRITE TRACK).
// =============================================================================
int Fdc::updateReadAddress() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_RA_READADDRESS:
        if (setMotorOn(cr_)) { commandState_ = RUN_RA_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_RA_HEADLOAD; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RA_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_RA_HEADLOAD:
        replaceCommandPossible_ = false;
        if (cr_ & CMD_BIT_HEADLOAD) { commandState_ = RUN_RA_MOTORON; fdcCycles = int(HEAD_LOAD); break; }
        [[fallthrough]];
     case RUN_RA_MOTORON:
        replaceCommandPossible_ = false;
        indexCounter_ = 0;
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        commandState_ = RUN_RA_NEXT;
        fdcCycles = CMD_IMMEDIATE;
        break;
     case RUN_RA_NEXT:
        if (indexCounter_ >= IP_ADDRESS_ID) { NEOST_F("fdc.rnf_revs_f"); commandState_ = RUN_RA_RNF; fdcCycles = CMD_IMMEDIATE; break; }
        {
            int c = 0;
            const int res = (driveSel_ < 0) ? RET_NO_DRIVE : nextSectorID(&c);
            if (res == RET_OK) { fdcCycles = c + transferDelay(4); commandState_ = RUN_RA_TRANSFER_START; break; }
            if (res == RET_NO_DRIVE) fdcCycles = WAIT_NO_DRIVE;
        }
        break;
     case RUN_RA_TRANSFER_START:
        if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
        bufferReset();
        statusTemp_ = readAddressST(uint8_t(drive_[driveSel_].headTrack), nextID_SR_, side_);
        // RNF sans octet bufferisé (piste hors image, lecteur changé pendant le délai
        // rotationnel — éjection/échange à chaud) : bufferReadBytePos(0) lirait un
        // vector VIDE. Même garde que RUN_RS_TRANSFER_START.
        if ((statusTemp_ & STR_RNF) || bufferSize() == 0) {
            commandState_ = RUN_RA_RNF; fdcCycles = CMD_IMMEDIATE; break;
        }
        sr_ = bufferReadBytePos(0);                           // 1er octet du champ ID → registre secteur ([B] WD177X-00 p. 1-13)
        commandState_ = RUN_RA_TRANSFER_LOOP;
        fdcCycles = int(bufferReadTiming());
        break;
     case RUN_RA_TRANSFER_LOOP:
        fifoPush(bufferReadByte());
        if (bufPos_ < bufferSize()) fdcCycles = int(bufferReadTiming());
        else {
            // [B] WD177X-00 p. 1-13 : les six octets restent transférés malgré un CRC ID
            // invalide, et le bit CRC est posé (concordant, [D] MAME wd_fdc.cpp:1912-1925 @ ce391499d37d,
            // READ_ID_BLOCK_TO_DMA_BYTE). Hatari collecte ce résultat dans Status_Temp mais omet de
            // le rendre visible dans cette commande ([D] fdc.c:3724-3733, 3738-3750 @ f0736b24).
            if (statusTemp_ & STR_CRC) updateStr(0, STR_CRC);
            commandState_ = RUN_RA_COMPLETE;
            fdcCycles = CMD_COMPLETE;
        }
        break;
     case RUN_RA_RNF:
        updateStr(0, STR_RNF); fdcCycles = cmdComplete(true); break;
     case RUN_RA_COMPLETE:
        fdcCycles = cmdComplete(true); break;
    }
    return fdcCycles;
}

int Fdc::updateReadTrack() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_RT_READTRACK:
        if (setMotorOn(cr_)) { commandState_ = RUN_RT_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_RT_HEADLOAD; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_RT_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_RT_HEADLOAD:
        replaceCommandPossible_ = false;
        if (cr_ & CMD_BIT_HEADLOAD) { commandState_ = RUN_RT_MOTORON; fdcCycles = int(HEAD_LOAD); break; }
        [[fallthrough]];
     case RUN_RT_MOTORON:
        {
            const int64_t ni = nextIndexCycles();             // attend la prochaine impulsion d'index ([B] WD177X-00 p. 1-13)
            if (ni < 0) { fdcCycles = WAIT_NO_DRIVE; }
            else {
                if (driveSel_ < 0) { fdcCycles = WAIT_NO_DRIVE; break; }
                commandState_ = RUN_RT_INDEX; fdcCycles = int(ni); delayIndexPaced_ = true;
            }
        }
        break;
     case RUN_RT_INDEX:
        if (driveSel_ < 0 || !drive_[driveSel_].present()) { fdcCycles = WAIT_NO_DRIVE; break; }
        bufferReset();
        // Face inexistante OU densité non lisible ($FF860E, Mega STE) → bruit ([D] fdc.c:3855-3863 @ f0736b24).
        if (!selectedHeadPresent() || (side_ == 1 && drive_[driveSel_].sides != 2) || !canHandleDensity()) {
            for (int i = 0; i < bytesPerTrack(); ++i) bufferAdd(uint8_t(rngNext()));
        } else {
            statusTemp_ = readTrackST(uint8_t(drive_[driveSel_].headTrack), side_);
        }
        // Piste reconstruite VIDE (STX malformée, trackSize 0) : la boucle de
        // transfert lirait buf_/bufTiming_ vides → terminer directement.
        if (bufferSize() == 0) { commandState_ = RUN_RT_COMPLETE; fdcCycles = CMD_COMPLETE; break; }
        commandState_ = RUN_RT_TRANSFER_LOOP;
        fdcCycles = int(bufferReadTiming());
        break;
     // [D] fdc.c:150-152 @ f0736b24 : relevé d'un tiers sur STF, un Read Track réussi POSE Lost Data, « maybe
     // it depends on the size of the track ». Ni Hatari (fdc.c:3880-3895 @ f0736b24) ni NeoST ne le posent.
     // [B] WD177X-00 p. 1-13, 1-19 : bit prévu, sans ce cas. [F] Tranché par un Read Track sur un vrai ST.
     // [A] rapporté : J. Louis-Guérin, « Atari Floppy Disk Copy Protection » rév. 1.4, § 4.7 p. 34 : une synchro posée
     // sur l'index peut faire manquer cet index à la puce, qui envoie alors plus d'un tour d'octets. « This does not
     // happen systematically » : non modélisé, ici la piste s'arrête toujours à l'index.
     case RUN_RT_TRANSFER_LOOP:
        fifoPush(bufferReadByte());
        if (bufPos_ < bufferSize()) fdcCycles = int(bufferReadTiming());
        else { commandState_ = RUN_RT_COMPLETE; fdcCycles = CMD_COMPLETE; }
        break;
     case RUN_RT_COMPLETE:
        NEOST_F("fdc.readtrack_lostdata");
        fdcCycles = cmdComplete(true); break;
    }
    return fdcCycles;
}

int Fdc::updateWriteTrack() {
    int fdcCycles = 0;
    switch (commandState_) {
     case RUN_WT_WRITETRACK:
        if (setMotorOn(cr_)) { commandState_ = RUN_WT_SPINUP; fdcCycles = REFRESH_INDEX; }
        else                 { commandState_ = RUN_WT_HEADLOAD; fdcCycles = CMD_IMMEDIATE; }
        break;
     case RUN_WT_SPINUP:
        if (indexCounter_ < IP_SPIN_UP) { fdcCycles = spinWaitDelay(); break; }
        [[fallthrough]];
     case RUN_WT_HEADLOAD:
        replaceCommandPossible_ = false;
        if (cr_ & CMD_BIT_HEADLOAD) { commandState_ = RUN_WT_MOTORON; fdcCycles = int(HEAD_LOAD); break; }
        [[fallthrough]];
     case RUN_WT_MOTORON:
        // Protection en écriture : après le délai E, AVANT l'attente de l'index
        // ([B] WD177X-00 p. 1-14, organigramme type III ; concordant, [D] MAME wd_fdc.cpp:883-890
        // @ ce391499d37d, write_track_continue : WPRT à SETTLE_DONE, avant WAIT_INDEX). Hatari la
        // teste après l'index ([D] fdc.c:3977 @ f0736b24) : l'erreur arrivait jusqu'à un tour trop tard.
        // ⚠ [B] p. 1-13, 1-14 : ensuite DRQ monte, 3 octets d'attente, et sans service la commande finit
        // en Lost Data, AVANT d'attendre l'index. Ici rien de tout cela : écart non corrigé. Sur ST,
        // [D] fdc.c:145-149, 5515 @ f0736b24 dit DRQ toujours servi ; seule la date du départ change, d'au
        // plus un tour si l'index tombe dans ces 3 octets. Compteur DMA nul : [F], cf. WS.
        // Sans disquette : WPRT, comme WRITE SECTOR ci-dessus ([B] p. 1-14 ; règle du
        // lecteur vide [D] fdc.c:4875-4880 @ f0736b24).
        if (driveSel_ >= 0 && (!drive_[driveSel_].present() || diskWriteProtected(driveSel_))) {
            updateStr(0, STR_WPRT);
            fdcCycles = cmdComplete(true);
            break;
        }
        updateStr(STR_WPRT, 0);
        {
            const int64_t ni = nextIndexCycles();
            if (ni < 0) { fdcCycles = WAIT_NO_DRIVE; }
            else        { commandState_ = RUN_WT_INDEX; fdcCycles = int(ni); delayIndexPaced_ = true; }
        }
        break;
     case RUN_WT_INDEX:
        if (driveSel_ < 0 || !drive_[driveSel_].present()) { fdcCycles = WAIT_NO_DRIVE; break; }
        if (!canHandleDensity()) {            // densité ≠ mode $FF860E (Mega STE) ; [D] fdc.c:3966-3974 @ f0736b24
            updateStr(0, STR_LOST);
            fdcCycles = cmdComplete(true);
            break;
        }
        bufferReset();
        // Longueur de piste : réelle pour une STX, standard × densité pour une .ST
        // (cf. Hatari FDC_GetBytesPerTrack qui dispatche selon le type d'image).
        dmaBytesToTransfer_ = (selectedHeadPresent() && drive_[driveSel_].imgType == FloppyDisk::IMG_STX)
                            ? bytesPerTrackStx(drive_[driveSel_].headTrack, side_)
                            : bytesPerTrack();
        commandState_ = RUN_WT_TRANSFER_LOOP;
        fdcCycles = CMD_IMMEDIATE;
        break;
     // [B] WD177X-00 p. 1-13, 1-15 : d'un index au suivant, une DRQ par octet chargé. Mais $F7 écrit DEUX
     // octets de CRC pour une seule DRQ.
     // [B] p. 1-15 : $F7 écrit deux octets de CRC pour une seule DRQ. [D] fdc.c:3996-4005 @ f0736b24 le compte
     // pour un octet, et l'adresse DMA finale d'un format 9 secteurs y dépasse d'environ 18 octets : la fiche prime.
     case RUN_WT_TRANSFER_LOOP:
        // [F] Même règle que RUN_WS_TRANSFER_LOOP, y compris au premier
        // octet si la protection a changé pendant l’attente de l’index.
        if (driveSel_ >= 0 && diskWriteProtected(driveSel_)) {
            updateStr(0, STR_WPRT);
            fdcCycles = cmdComplete(true);
            break;
        }
        if (dmaBytesToTransfer_-- > 0) {
            const uint8_t b = fifoPull();
            // Un $F7 qui suit un $F7 interprété est un octet ordinaire (cf. WrittenTrack.cpp) : un sur deux dans une suite.
            const size_t before = buf_.size();
            size_t run = 0;
            while (run < before && buf_[before - 1 - run] == 0xF7) ++run;
            bufferAdd(b);
            fdcCycles = transferDelay(1);
            if (b == 0xF7 && !(run & 1) && dmaBytesToTransfer_ > 0) { --dmaBytesToTransfer_; fdcCycles = transferDelay(2); }
        } else {
            commandState_ = RUN_WT_COMPLETE; fdcCycles = CMD_IMMEDIATE;
        }
        break;
     case RUN_WT_COMPLETE:
        // Extrait les secteurs du flux écrit ; un format non standard (géométrie
        // différente de l'image) reste en mémoire (stOverride) et ne pose rien, à la
        // différence d'Hatari qui pose LOST_DATA partout ([D] fdc.c:5521-5539 @ f0736b24).
        // LOST_DATA ne sort ici que d'un garde-fou de NeoST, pas du WD1772 ([B] p. 1-18, S2).
        {
            const uint8_t st = writeTrackBuffer();
            if (st & STR_LOST) updateStr(0, STR_LOST);
            if (st & STR_WPRT) updateStr(0, STR_WPRT);
        }
        fdcCycles = cmdComplete(true);
        break;
    }
    return fdcCycles;
}

// =============================================================================
//  Décodage des commandes (écriture du registre CR) et amorçage.
// =============================================================================
void Fdc::executeCommand(uint8_t cmd) {
    refreshDriveSide();
    cr_ = cmd;
    const uint8_t type = cmdType(cmd);
    // Trace FDC optionnelle (NEOST_FDC_DEBUG=1) : commande + piste/secteur/horloge.
    static const bool fdcDebug = neost::env::get("NEOST_FDC_DEBUG") != nullptr;
    if (fdcDebug)
        neost::log::err("[fdc] @%lldms cmd=%02x type=%d tr=%d sr=%d side=%d head=%d dmaCnt=%d motor=%d\n",
            (long long)(nowCyc() / 8021), cmd, type, tr_, sr_, side_,
            driveSel_ >= 0 ? drive_[driveSel_].headTrack : -1, dmaSectorCount_, (str_ & STR_MOTOR) ? 1 : 0);

    // Nouvelle commande : on efface l'IRQ du FDC (sauf « force interrupt immediate »).
    // [B] WD177X-00 p. 1-5, p. 1-16 ; [D] fdc.c:4538-4548 @ f0736b24.
    // ⚠ [B] p. 1-16 : « The Hex D0 is the only command » qui rend effaçable l'interruption de $D8.
    // [A] rapporté : Hatari fdc.c:4557-4563 @ 36a8acf0, « as verified on a real STF and contrary to what is
    // written in the WD1772 doc, any new command will reset the InterruptCond ». Le relevé l'emporte sur la
    // fiche ; Super Hang-On aussi (la fiche à la lettre : 99 % d'écart à la trame 500, 0,0 % sinon, 2026-11-04).
    if ((irqSignal_ & IRQ_FORCED) && !(interruptCond_ & INT_COND_IMMEDIATE))
        irqSignal_ &= ~IRQ_FORCED;
    if (type != 4) fdcClearIrq();
    interruptCond_ = 0;

    int fdcCycles = 0;
    switch (type) {
     // [B] WD177X-00 p. 1-6 (codes et sens), p. 1-7 (organigramme : BUSY ; RAZ CRC, Seek Error, DRQ, INTRQ).
     // [D] fdc.c:427-428 @ f0736b24 pour PREPARE_TYPE_I.
     case 1: {                                                // RESTORE / SEEK / STEP[-IN/-OUT]
        commandType_ = 1; statusTypeI_ = true;
        switch (cr_ & 0xf0) {
         case 0x00: command_ = CMD_RESTORE; commandState_ = RUN_RE_SEEK0;    emitSound(FdcSound::Seek); break;
         case 0x10: command_ = CMD_SEEK;    commandState_ = RUN_SE_TOTRACK;
                    emitSound((dr_ > tr_ ? dr_ - tr_ : tr_ - dr_) > 1 ? FdcSound::Seek : FdcSound::Step); break;
         case 0x20: case 0x30: command_ = CMD_STEP; commandState_ = RUN_ST_ONCE; emitSound(FdcSound::Step); break;
         case 0x40: case 0x50: command_ = CMD_STEP; commandState_ = RUN_ST_ONCE; stepDir_ = 1;  emitSound(FdcSound::Step); break;
         case 0x60: case 0x70: command_ = CMD_STEP; commandState_ = RUN_ST_ONCE; stepDir_ = -1; emitSound(FdcSound::Step); break;
        }
        updateStr(STR_INDEX | STR_CRC | STR_RNF, STR_BUSY);
        fdcCycles = PREPARE_TYPE_I;
        break;
     }
     // [B] WD177X-00 p. 1-6, p. 1-9 (BUSY ; RAZ DRQ, Lost Data, RNF, bits 5 et 6, INTRQ) ; CRC : p. 1-16.
     // [B] p. 1-9 : le bit 6 est aussi remis à zéro en Write Sector. [D] fdc.c:4268-4269 @ f0736b24 le garde : la fiche prime.
     case 2: {                                                // READ / WRITE SECTOR
        commandType_ = 2; statusTypeI_ = false;
        if ((cr_ & 0xf0) <= 0x90) {                           // 0x80/0x90 : read sector(s)
            command_ = CMD_READSECTORS; commandState_ = RUN_RS_READDATA;
            updateStr(STR_DRQ | STR_LOST | STR_CRC | STR_RNF | STR_RECTYPE | STR_WPRT, STR_BUSY);
        } else {                                              // 0xA0/0xB0 : write sector(s)
            command_ = CMD_WRITESECTORS; commandState_ = RUN_WS_WRITEDATA;
            updateStr(STR_DRQ | STR_LOST | STR_CRC | STR_RNF | STR_RECTYPE | STR_WPRT, STR_BUSY);
        }
        fdcCycles = PREPARE_TYPE_II;
        break;
     }
     // [B] WD177X-00 p. 1-6, p. 1-14 (Write Track), p. 1-16, p. 1-19 (bit 6 nul en lecture).
     case 3: {                                                // READ ADDRESS / READ TRACK / WRITE TRACK
        commandType_ = 3; statusTypeI_ = false;
        switch (cr_ & 0xf0) {
         case 0xc0: command_ = CMD_READADDRESS; commandState_ = RUN_RA_READADDRESS; break;
         case 0xe0: command_ = CMD_READTRACK;   commandState_ = RUN_RT_READTRACK;   break;
         case 0xf0: command_ = CMD_WRITETRACK;  commandState_ = RUN_WT_WRITETRACK;  break;
        }
        updateStr(STR_DRQ | STR_LOST | STR_CRC | STR_RNF | STR_RECTYPE | STR_WPRT, STR_BUSY);
        fdcCycles = PREPARE_TYPE_III;
        break;
     }
     // [B] WD177X-00 p. 1-16 : commande en cours → BUSY tombe, le reste de l'état ne bouge pas.
     // ⚠ [B] p. 1-16 : $Dx moins de 16 µs (MFM) avant une nouvelle commande est annulé ; arrêt à la fin
     // d'une micro-instruction. Rien de cela ici, ni chez Hatari : écart non corrigé, visible des seuls
     // chargeurs enchaînant $D0 et commande en quelques instructions.
     default: {                                               // FORCE INTERRUPT (type IV)
        commandType_ = 4;
        forceIntClock_ = nowCyc();
        // [B] WD177X-00 p. 1-16 : au repos, l'état reflète un type I. Moteur ON et spin-up à 0 : fiche
        // muette (p. 1-7 exclut seulement Force Interrupt du flag h) ; [A] rapporté : Hatari fdc.c:4415
        // @ 36a8acf0, « verified on STF ».
        // [B] p. 1-16 : au repos, « the rest of the status bits are updated or cleared ». TR00, Index et WPRT se
        // rafraîchissent à la lecture ; RNF et CRC tombent ici. [D] Hatari fdc.c:4409-4417 @ 36a8acf0 garde RNF : la fiche prime.
        if (!(str_ & STR_BUSY)) {                             // FDC inactif → statut type I, moteur ON
            NEOST_F("fdc.force_int_prepare");                 // moteur ON au repos : le relevé ci-dessus
            statusTypeI_ = true;
            updateStr(STR_SPINUP | STR_RNF | STR_CRC, STR_MOTOR);
        }
        interruptCond_ = cr_ & 0x0f;
        // [B] WD177X-00 p. 1-16 : I3 → INTRQ immédiate ; I3-I0 à zéro → aucune interruption. L'effacement par
        // $D0 d'une INTRQ en attente : p. 1-5 (toute écriture de commande) ; [D] fdc.c:4389-4392 @ f0736b24.
        if (interruptCond_ & INT_COND_IMMEDIATE) fdcSetIrq(IRQ_FORCED);
        else                                     fdcClearIrq();
        fdcCycles = PREPARE_TYPE_IV + cmdComplete(false);    // BUSY tombe, moteur s'arrêtera ([B] WD177X-00 p. 1-16, p. 1-7)
        break;
     }
    }

    replaceCommandPossible_ = true;     // remplaçable pendant prepare+spinup ([D] fdc.c:4567 @ f0736b24 ; ⚠ cf. write8)
    // Le délai de préparation (type I/II/III/IV) est une commande, donc accéléré en
    // mode « FDC rapide » (jamais cadencé sur la rotation).
    if (sched_) sched_->schedule(Scheduler::FDC, nowCyc() + fdcToBusChained(applyFastFdc(fdcCycles), false));
}

// Échéance de la machine à états : avance d'une ou plusieurs phases (les phases
// « immédiates » s'enchaînent), puis reprogramme la prochaine échéance.
void Fdc::onFdcEvent() {
    int fdcCycles = 0;
    int guard = 0;                                            // garde-fou anti-boucle
    do {
        delayIndexPaced_ = false;                            // remis par les états cadencés sur l'index
        indexCheckUpdate();
        if (command_ != CMD_NULL) {
            switch (command_) {
             case CMD_RESTORE:      fdcCycles = updateRestore();      break;
             case CMD_SEEK:         fdcCycles = updateSeek();         break;
             case CMD_STEP:         fdcCycles = updateStep();         break;
             case CMD_READSECTORS:  fdcCycles = updateReadSectors();  break;
             case CMD_WRITESECTORS: fdcCycles = updateWriteSectors(); break;
             case CMD_READADDRESS:  fdcCycles = updateReadAddress();  break;
             case CMD_READTRACK:    fdcCycles = updateReadTrack();    break;
             case CMD_WRITETRACK:   fdcCycles = updateWriteTrack();   break;
             case CMD_MOTOR_STOP:   fdcCycles = updateMotorStop();    break;
            }
        }
    } while (command_ != CMD_NULL && fdcCycles == 0 && ++guard < 100000);
    // Garde-fou atteint (machine à états coincée à délai 0) : reprogrammer à now+0
    // ré-armerait l'événement à chaque dispatch (livelock inter-événements) —
    // on force une période de respiration.
    if (guard >= 100000 && fdcCycles == 0) fdcCycles = REFRESH_INDEX;

    // Trace des TRANSITIONS d'état (NEOST_FDC_DEBUG=1) : une ligne par changement
    // de commande/sous-état — complète la trace des écritures de commande
    // (executeCommand) pour suivre spin-up, latence rotationnelle et transferts.
    static const bool fdcDebug = neost::env::get("NEOST_FDC_DEBUG") != nullptr;
    if (fdcDebug) {
        static int lastCmd = -1, lastState = -1;
        if (command_ != lastCmd || commandState_ != lastState) {
            neost::log::err("[fdc-st] @%lldms cmd=%d state=%d drv=%d idxTime=%lld idxCnt=%d str=%02x delay=%d\n",
                (long long)(nowCyc() / 8021), command_, commandState_, driveSel_,
                (long long)indexTime_, indexCounter_, str_, fdcCycles);
            lastCmd = command_; lastState = commandState_;
        }
    }

    if (command_ != CMD_NULL && sched_) {
        // Délai de commande/transfert → accéléré en mode « FDC rapide » ; délai cadencé
        // sur la rotation (spin-up, arrêt moteur, attente d'index) → durée réelle.
        // Enchaîné (réancré sur l'échéance) : le reste de la conversion est porté.
        const int64_t fdcDue = sched_->firingDue();
        const int delay = delayIndexPaced_ ? fdcCycles
                        : int(fdcToBusChained(applyFastFdc(fdcCycles), fdcDue >= 0));
        if (delayIndexPaced_) fdcConvRem_ = -1;
        // SONDE (NEOST_FDC_LATE_DIAG=1) : retard de dispatch par rapport à
        // l'échéance, distinct de la cadence du flux et du coût du DMA RAM.
        static const bool lateDiag = neost::env::get("NEOST_FDC_LATE_DIAG") != nullptr;
        if (lateDiag) {
            const int64_t due = sched_->firingDue();
            if (due >= 0) {
                static int64_t sum = 0, mx = 0; static long n = 0;
                const int64_t late = nowCyc() - due;
                sum += late; if (late > mx) mx = late; ++n;
                if (n % 2000 == 0)
                    neost::log::err("[FDCLATE] %ld dispatches, retard moyen %.1f cyc, "
                                    "max %lld (delai nominal %d)\n",
                                    n, double(sum) / double(n), (long long)mx, delay);
            }
        }
        // [B] WD177X-00 p. 1-1, 1-5, 1-13 : cadence indépendante du DMA RAM.
        // Les 32 cycles de vol de bus restent dans l'horloge CPU/ordonnanceur ;
        // les ajouter ici retardait AUSSI le prochain octet, soit 4128 au lieu
        // de 4096 cycles par bloc de 16 octets MFM. Le disque ne s'arrête pas.
        // [D] Divergence volontaire avec Hatari fdc.c:2332,2388 @ f0736b24 :
        // son réarmement conserve ce stall après compensation du retard.
        // nextIndexCycles() mesure depuis nowCyc(), contrairement aux périodes
        // de transfert. La réancrer sur firingDue() retranchait le retard de
        // dispatch une seconde fois et réveillait READ TRACK avant l'index.
        const int64_t base = delayIndexPaced_ || fdcDue < 0 ? nowCyc() : fdcDue;
        sched_->schedule(Scheduler::FDC,
                         base + delay);
    }
}

// =============================================================================
//  Transition de média (cf. Hatari Floppy_DriveTransitionUpdateState).
// =============================================================================
// [D] floppy.c:475-501 et floppy.h:20 @ f0736b24 (18 VBL). Fiche WD177X-00 muette : WPRT vient du lecteur.
// Floppy_DriveTransitionUpdateState compare nVBLs : les changements PAL/NTSC
// ou monochrome n'altèrent pas le nombre de VBL restant dans chaque action.
bool Fdc::transitionForceWprt(int drive) {
    FloppyDisk& dk = drive_[drive & 1];
    if (!sched_) return false;
    const int64_t now = vblCounter_;
    if (dk.transitionPhase != FloppyDisk::TRANS_NONE && now >= dk.transitionEndVbl)
        dk.transitionPhase = FloppyDisk::TRANS_NONE;
    if (dk.transitionPhase2 != FloppyDisk::TRANS_NONE && now >= dk.transitionEndVbl2)
        dk.transitionPhase2 = FloppyDisk::TRANS_NONE;
    // State2 commence à la fin de State1 ; les deux gardent leur identité
    // même quand seule State2 reste active (Floppy_DriveTransitionUpdateState).
    if (dk.transitionPhase2 != FloppyDisk::TRANS_NONE && now >= dk.transitionEndVbl)
        return dk.transitionPhase2 == FloppyDisk::TRANS_EJECT;
    return dk.transitionPhase == FloppyDisk::TRANS_EJECT;
}

void Fdc::transitionSetState(int drive, int phase) {
    if (!sched_) return;
    if (bus_.mfpTt && (drive & 1) == 0) {
        ttDiskChanged_ = true;
        updateTtDiskChange();
    }
    (void)transitionForceWprt(drive); // expirer les deux actions avant insertion
    FloppyDisk& dk = drive_[drive & 1];
    if (dk.transitionPhase == FloppyDisk::TRANS_NONE) {
        dk.transitionPhase = phase;
        dk.transitionEndVbl = vblCounter_ + kMediaChangeVbl;
        dk.transitionPhase2 = FloppyDisk::TRANS_NONE;
    } else if (dk.transitionPhase == phase) {
        dk.transitionPhase2 = FloppyDisk::TRANS_NONE;
    } else {
        dk.transitionPhase2 = phase;
        dk.transitionEndVbl2 = dk.transitionEndVbl + kMediaChangeVbl;
    }
}

// =============================================================================
//  Accès mémoire MMIO $FF8600-$FF860F.
// =============================================================================
uint8_t Fdc::read8(uint32_t addr) {
    // $FF8604/06 : accès octet → bus error sur ST (registres mot-seulement, cf. fdc.c).
    // Sauf sur Falcon : [A] relevés sur machine réelle tests/buserror/results/fal_n_b.txt et
    // fal_c_b.txt (archivés dans Hatari @ a03cd7c3) — aucune faute en LECTURE octet de
    // $FF8604 à $FF860F, en mode natif comme compatible. [D] Hatari fdc.c:4846 et 5058
    // @ a03cd7c3 : même exception. (Sur TT la carte des bus errors faute avant d'arriver ici.)
    if (bus_.ioAccessWidth() == 1 && bus_.machine != MachineType::Falcon) {
        const unsigned off = addr & 0xF;
        if (off >= 4 && off <= 7 && bus_.cpu) {
            if (bus_.cpu->triggerBusError(addr, false)) return 0;
        }
    }
    auto noteFf8604 = [&](uint8_t b) {
        if (!(dmaMode_ & DMA_SCREG))
            ff8604recent_ = uint16_t((ff8604recent_ & 0xff00) | b);
    };
    switch (addr & 0xF) {
        case 0x4:                                    // data, octet haut
            if (dmaMode_ & DMA_SCREG) return uint8_t(ff8604recent_ >> 8);
            return 0;
        case 0x5:                                    // data, octet bas
            if (dmaMode_ & DMA_SCREG) return uint8_t(ff8604recent_);
            registerWait(); // FDC/HDC seulement ; lecture SCREG sans attente
            // Lecture du statut ACSI : /CS de l'initiateur → la cible relâche IRQ ([B] notes ACSI
            // d'Atari, 27 sept. 1985, p. 5, phase d'état ; cf. fdcSetIrq).
            if ((dmaMode_ & DMA_CSACSI) && scsi_) { const uint8_t v = falconScsiRead(dmaMode_ & 7); noteFf8604(v); return v; }
            if (dmaMode_ & DMA_CSACSI) { const uint8_t v = acsi_.status(); clearHdcIrq(); noteFf8604(v); return v; }
            refreshDriveSide();
            // FDC_UpdateAll précède TOUS les registres WD1772, pas seulement STR.
            // L'horloge live peut franchir un index pendant l'instruction CPU,
            // avant que le Scheduler ait dispatché son prochain événement FDC.
            indexCheckUpdate();
            switch (dmaMode_ & (DMA_A1 | DMA_A0)) {
                case 0: {             // FDC_CS : registre de statut
                    // Pour un statut type I, certains bits sont mis à jour en temps réel
                    // d'après les signaux (TR00, INDEX, WPRT). Sinon, on renvoie STR tel quel.
                    // [B] WD177X-00 p. 1-18 : S2 reflète TR00 et S1 le signal IP sur type I.
                    // [D] fdc.c:4851-4853 @ f0736b24 : WPRT aussi, « contrary to the doc » selon
                    // Hatari, qui nomme Procopy ; la p. 1-18 n'en parle pas pour le 1772, la p. 1-19
                    // le dit pour le 1773 ; 1772-02 p. 1-44 ne cite que les écritures. Sans lecteur, ces entrées
                    // sont au repos : [D] fdc.c:4856-4857 @ f0736b24 ; [B] Track 00 et Write Protect, actifs bas, ont un
                    // rappel de 1 kΩ au +5 V (HW Spec 1986 p. PDF 23 ; schéma 1040ST p. PDF 1, R16, R37 et R38,
                    // Index compris).
                    // [B] p. 1-5, p. 1-16 : la lecture du même registre doit attendre 16 µs après
                    // une écriture, celle de BUSY 24 µs et des bits 1-7 32 µs après une commande
                    // (MFM). La fiche ne dit pas ce qu'on lit avant : ici, l'état est immédiat.
                    if (statusTypeI_) {
                        if (driveSel_ < 0) {
                            updateStr(STR_TR00 | STR_INDEX | STR_WPRT, 0);
                        } else {
                            const FloppyDisk& dk = drive_[driveSel_];
                            if (dk.headTrack == 0) updateStr(0, STR_TR00); else updateStr(STR_TR00, 0);
                            if (indexState())      updateStr(0, STR_INDEX); else updateStr(STR_INDEX, 0);
                            // [B] WD177X-00 p. 1-8 : CRC garde le verdict du verify type I, cf. verifyTrack.
                            // [D] fdc.c:4872 @ f0736b24 l'efface à chaque lecture, sans source : la fiche prime.
                            // [D] fdc.c:4875-4880 @ f0736b24 : sans disque, le lecteur se lit protégé.
                            if (!dk.present() || diskWriteProtected(driveSel_)) updateStr(0, STR_WPRT);
                            else updateStr(STR_WPRT, 0);
                            // Créneau de transition média (éjection) → force WPRT, ce que TOS
                            // lit après un Restore pour détecter le changement de disquette
                            // ([D] fdc.c:217-225 @ f0736b24, d'après un TOS 1.02 non relu ici).
                            if (transitionForceWprt(driveSel_)) { NEOST_F("fdc.media_change_vbl"); updateStr(0, STR_WPRT); }
                        }
                    }
                    // La lecture du statut efface l'IRQ (sauf « force interrupt immediate »).
                    // [B] WD177X-00 p. 1-5, p. 1-16 ; [D] fdc.c:4900-4909 @ f0736b24.
                    if ((irqSignal_ & IRQ_FORCED) && !(interruptCond_ & INT_COND_IMMEDIATE))
                        irqSignal_ &= ~IRQ_FORCED;
                    fdcClearIrq();
                    noteFf8604(str_);
                    return str_;
                }
                case DMA_A0: noteFf8604(tr_); return tr_;               // FDC_TR
                case DMA_A1: noteFf8604(sr_); return sr_;               // FDC_SR
                default:     noteFf8604(dr_); return dr_;               // FDC_DR
            }
        // Statut DMA : les bits 3-15 rejouent le dernier accès $8604 ([A] rapporté : Hatari
        // fdc.c:5052 @ 36a8acf0, « verified on real STF »).
        case 0x6: return uint8_t(dmaStatusWord() >> 8);   // status, octet haut
        case 0x7: return uint8_t(dmaStatusWord());        // status, octet bas
        // Adresse DMA ($FF8609/0B/0D) : RELISIBLE — le compteur incrémente pendant le
        // transfert (cf. Hatari FDC_GetDMAAddress). Les diagnostics la relisent pour
        // vérifier le nombre d'octets transférés (sinon « DMA count error »).
        case 0x9: return uint8_t(dmaAddr_ >> 16);
        case 0xB: return uint8_t(dmaAddr_ >> 8);
        case 0xD: return uint8_t(dmaAddr_);
        // $FF860E : mot de densité (Mega STE/TT) — bit1 densité (0=DD, 1=HD),
        // bit0 fréquence FDC. TOS y écrit 0x0003 pour le mode HD.
        // ÉCRITURE SEULE sur Mega STE : [B] source du TOS d'Atari, bios/sparrow/flop.s
        //   (A. Pratt, journal RCS du 1990-11-20, github.com/th-otto/tos3x) : « denselect
        //   register: it's WRITE ONLY in Mega STE. It's shadowed anyway in the DSB » ; le
        //   latch est dans la PAL22V10 U407 ([B] schéma Mega STE Rev 2, 25 avril 1990,
        //   f. 4/11). [D] Hatari (ioMemTabMegaSTE @ f0736b24) relit la valeur écrite : grade
        //   inférieur, non retenu. [B] contraire : la PAL U407 (CLKCTL16.DOC, sha256 5c387199…) pilote
        //   D0 et D1 en lecture avec le latch, si X86OE (PAL UA02, équations absentes) est alors actif. [F] $FF gardé, faute
        //   de départager les deux. Tranché par : une lecture sur le fer.
        // Falcon : registre « mode/control » relisible. [B] SG C303062-001 p. 24 : le SDMA
        // y reçoit DISKCHNG et MDET1/2 (« status inputs for the floppy density select
        // register ») et en sort MODE1/2. [B] Source du TOS d'Atari, bios/sparrow/flop.s
        // (github.com/th-otto/tos3x @ c84ed76a, l. 670-674 et 956-960, sous SPARROW) : le
        // bit 3 de $FF860F est l'état du DMA (« test DMA status »), attendu nul avant
        // l'écriture d'un secteur ; [C] EmuTOS (bios/floppy.c fdc_start_dma_write,
        // bios/scsi.c setup_falcon_dma) fait de même avant un DMA SCSI. Il se lit 0 ici :
        // [F] la durée pendant laquelle le SDMA le tient à 1 n'est pas modélisée.
        // [D] Hatari FDC_DensityMode_ReadWord (fdc.c:5617-5630 @ a03cd7c3) relit le mot
        // écrit. [B] SDMA.TXT l. 599-627, $FF860F du bit 7 au bit 0 : DISKCHNG, MDET2, MODE2, fs1, état du
        // DMA, MDET1, MODE1, fs0 ; les bits 7, 6 et 2 sont l'état des broches. ⚠ Ici ils rendent le latch
        // écrit : écart non corrigé. [F] Niveau de ces broches selon la disquette : tranché par une
        // lecture de $FF860E sur un Falcon, disquette HD et DD.
        case 0xE:
            if (bus_.machine == MachineType::Falcon) {
                if (bus_.ioAccessWidth() == 1) registerWait();
                return uint8_t(densityMode_ >> 8);
            }
            // Hatari accepte aussi les octets sur la densité (Mega STE câblé
            // par le Bus). Un mot ne facture qu'à son dernier octet $860F.
            NEOST_F("fdc.density_read");
            if (bus_.ioAccessWidth() == 1) registerWait();
            return 0xFF;
        case 0xF:
            registerWait();
            if (bus_.machine == MachineType::Falcon) return uint8_t(densityMode_ & ~0x08u);
            return 0xFF;
        default:  return 0xFF;
    }
}

void Fdc::write8(uint32_t addr, uint8_t v) {
    // Écriture octet de $FF8604-07 : bus error sur toutes les machines, Falcon compris.
    // [B] Accès par mot seulement : HW Spec 1986 p. PDF 7 et, pour le Falcon, SDMA.TXT (« must be accessed as
    // words ») ; aucun des deux ne dit que l'octet faute.
    // [D] Hatari fdc.c:4759-4762 et 5008-5011 @ a03cd7c3, sans exception Falcon.
    // [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) : il n'acquitte pas la plage, en lecture comme en écriture ; c'est le
    //     SDMA qui répond ou se tait.
    // [F] Les relevés fal_*_b ne couvrent que les lectures. Tranché par : buserr_b.s
    //     modifié pour écrire, exécuté sur un Falcon.
    if (bus_.ioAccessWidth() == 1) {
        const unsigned off = addr & 0xF;
        if (off >= 4 && off <= 7 && bus_.cpu) {
            if (bus_.cpu->triggerBusError(addr, true)) return;
        }
    }
    switch (addr & 0xF) {
        case 0x4: dataHi_ = v; return;               // data, octet haut (latch)
        case 0x5:                                    // data, octet bas → action
            registerWait(); // écriture $8604 : SCREG, FDC et HDC attendent tous
            // SCREG AVANT le stockage de ff8604recent_ : Hatari retourne sans le
            // mettre à jour ([D] fdc.c:4741-4748 @ f0736b24, store à :4748 seulement après) — le
            // compteur de secteurs reste NON relisible via les bits rémanents.
            // Falcon : compteur sur 14 bits, en écriture seule. [B] SDMA.TXT l. 500-512 (« 14 bits ») ;
            // concordants, [C] EmuTOS bios/scsi.c (MAXSECS_PER_FSCSI_IO = 16383) et [D] Hatari
            // fdc.c:4617-4620 @ a03cd7c3. ST, STE, TT : 8 bits ([B] Guide ACSI 1991 p. 11).
            if (dmaMode_ & DMA_SCREG) {
                const unsigned mask = bus_.machine == MachineType::Falcon ? 0x3fff : 0xff;
                dmaSectorCount_ = uint16_t(((dataHi_ << 8) | v) & mask);
                prefetchWrite();
                return;
            }
            ff8604recent_ = uint16_t((ff8604recent_ & 0xff00) | v);
            if ((dmaMode_ & DMA_CSACSI) && scsi_) { falconScsiWrite(dmaMode_ & 7, v); return; }
            if (dmaMode_ & DMA_CSACSI) { writeAcsi(addr, v); return; }   // disque dur ACSI
            refreshDriveSide();
            // Même ordre que FDC_DiskController_WriteWord : émettre d'abord un
            // index échu, puis accepter/ignorer la commande ou modifier TR/SR/DR.
            // Une nouvelle commande peut effacer INTRQ, mais son front a déjà
            // été capturé par le MFP (IRQ index de la commande précédente).
            indexCheckUpdate();
            switch (dmaMode_ & (DMA_A1 | DMA_A0)) {
                case 0: {                            // FDC_CS : commande
                    // [B] WD177X-00 p. 1-16 : « Wait 16 µsec (double density) […] before issuing a new command
                    // after issuing a forced interrupt. Loading a new command sooner than this nullifies the
                    // forced interrupt. » Non modélisé, ni chez Hatari. [F] Ce que devient alors la commande en
                    // cours et la nouvelle : fiche muette. Compté ici, là seulement où la règle changerait le
                    // résultat (128 cycles à 8 MHz, MFM : DDEN est à la masse sur ST, [B] schéma 1040ST p. PDF 1).
                    if (cmdType(v) != 4 && forceIntClock_ != INT64_MIN && nowCyc() - forceIntClock_ < 128)
                        NEOST_F("fdc.force_int_nullified");
                    // [B] WD177X-00 p. 1-5 : BUSY levé, seul un Force Interrupt est chargé.
                    // ⚠ [B] p. 1-3, p. 1-5 et 1772-02 p. 1-29, 1-31 : aucun remplacement prévu.
                    // [D] fdc.c:161-168, 4608-4632 @ f0736b24 : Hatari l'admet pendant prepare+spinup d'après un logiciel réel
                    // (Overdrive Demos), type II non testé selon lui. Écart non corrigé, voulu.
                    if (str_ & STR_BUSY) {           // FDC occupé : seuls force-int / remplacement
                        const uint8_t tn = cmdType(v);
                        const bool ok = (tn == 4)
                            || (replaceCommandPossible_
                                && ((tn == 1 && commandType_ == 1) || (tn == 2 && commandType_ == 2)));
                        if (!ok) return;             // commande ignorée
                    }
                    executeCommand(v);
                    return;
                }
                // ⚠ [B] WD177X-00 p. 1-3 : TR et SR ne se chargent pas quand la puce est occupée. Ici
                // ils se chargent toujours : écart non corrigé, voulu. [D] fdc.c:4654-4656, 4681-4683
                // @ f0736b24 : « contrary to the doc », et le chargeur de Delirious Demo IV écrit SR
                // après sa commande. [B] La fiche préliminaire (p. PDF 133) dit seulement qu'ils ne
                // devraient pas l'être (« should not be loaded ») : le chargement n'y est pas
                // bloqué, mais 1772-02 p. 1-29 reprend « is not loaded ».
                // Tranché par une relecture de TR/SR pendant BUSY sur un vrai ST.
                case DMA_A0: tr_ = v; return;        // FDC_TR
                case DMA_A1: sr_ = v; return;        // FDC_SR
                default:     dr_ = v; return;        // FDC_DR
            }
        case 0x6: ctrlHi_ = v; return;               // control, octet haut (latch)
        case 0x7: {                                  // control, octet bas
            registerWait(); // écriture $8606 seulement ; lecture statut sans attente
            const uint16_t prev = dmaMode_;
            dmaMode_ = uint16_t((ctrlHi_ << 8) | v);
            if ((prev ^ dmaMode_) & 0x0100) dmaResetFifo();  // bascule du bit 8 → reset DMA
            if (bus_.machine == MachineType::Falcon && (dmaMode_ & 0x0120) == 0x20) flushPartialFifo();
            // Fin de la phase « compteur de secteurs » → déclenche le transfert DMA
            // ACSI en attente (port de HDC_DmaTransfer, fdc.c:FDC_DmaModeControl).
            if ((prev & 0xC0) != 0 && (dmaMode_ & 0xC0) == 0) {
                if (scsi_) falconScsiDma();      // Falcon : le DRQ du 5380 (HRQ du SDMA)
                else if (acsi_.anyEnabled()) acsiDmaTransfer();
            }
            return;
        }
        case 0x9: case 0xB: case 0xD: writeDmaAddressByte(addr, v); return;
        // $FF860E : mot de densité (cf. read8) — seuls les bits 0-1 comptent
        // pour la porte canHandleDensity().
        case 0xE:
            if (bus_.ioAccessWidth() == 1) registerWait();
            densityMode_ = uint16_t((densityMode_ & 0x00FF) | (uint32_t(v) << 8)); return;
        case 0xF:
            registerWait();
            densityMode_ = uint16_t((densityMode_ & 0xFF00) | v); return;
        default:  return;
    }
}

// =============================================================================
//  Contrôleur ACSI (disque dur) — délégation au port de hdc.c (cf. io/Acsi.cpp).
//  Le DMA/FDC reçoit les octets de commande et orchestre le transfert RAM↔image ;
//  toute la logique « disque » (commandes SCSI, accès image) est dans Acsi.
// =============================================================================

// Réception d'un octet de commande ACSI (port de Acsi_WriteCommandByte).
void Fdc::writeAcsi(uint32_t /*addr*/, uint8_t v) {
    // Port de FDC_ClearHdcIRQ (fdc.c) : n'efface QUE la source HDC — la ligne
    // INTRQ est partagée avec le FDC, la rabaisser inconditionnellement perdrait
    // une IRQ disquette encore pendante (elle est réarmée si l'octet est accepté).
    clearHdcIrq();
    // La broche A1 de l'ACSI est câblée sur le bit de contrôle DMA_A0 (0x02) : 0 pour le
    // 1er octet du paquet (sélection cible + opcode), 1 pour les octets suivants. On
    // ignore A1 pour le 2e octet (byteCount==1), comme le vrai matériel (pilotes bogués).
    const bool a1 = (dmaMode_ & DMA_A0) != 0;
    // Boîtier de test DMA branché : il court-circuite le protocole paquet — sur le
    // PREMIER octet de commande cible 0, $10/$08 déclenchent le transfert immédiat
    // (cf. dmaFixtureTransfer). Les autres octets suivent le chemin ACSI normal.
    // L'octet de commande du boîtier encode le compte dans les bits 7-6 :
    // ((count-1)<<6) | opcode, opcode $10 = avaler / $08 = rendre (observé : $10,
    // $08 pour count=1 puis $D0 = 3<<6|$10 pour count=4). Le transfert lui-même
    // suit dmaSectorCount_, déjà programmé via $8604 en mode SCREG.
    if (dmaFixture_ && !a1 && acsi_.byteCount() != 1
        && ((v & 0x3F) == 0x10 || (v & 0x3F) == 0x08)) {
        dmaFixtureTransfer((v & 0x3F) == 0x10);
        return;
    }
    bool transfer = false;
    if (!a1 && acsi_.byteCount() != 1) {
        acsi_.selectTarget(uint8_t((v >> 5) & 7));        // cible = bits 7-5 ([B] notes ACSI 1985, p. PDF 13)
        if ((v & 0x1F) != 0x1F)                           // octet ordinaire (pas marqueur ICD)
            acsi_.feedByte(uint8_t(v & 0x1F));            // opcode (1er octet ne termine jamais)
        else
            acsi_.setIcdOk();                             // marqueur ICD étendu : statut OK
    } else {
        transfer = acsi_.feedByte(v) && acsi_.status() == 0 && acsi_.dataLen();
    }
    // Publier le statut du paquet avant la copie. Si le DMA est déjà ouvert,
    // son propre verdict (notamment le compteur nul) doit rester visible.
    if (acsi_.targetEnabled()) dmaError_ = acsi_.dmaError();
    if (transfer) acsiDmaTransfer();
    // L’acquittement immédiat de la cible reste postérieur au départ du DMA.
    if (acsi_.targetEnabled()) {
        fdcSetIrq(IRQ_HDC);                // FDC_SetIRQ(FDC_IRQ_SOURCE_HDC) : source datée
    }
}

// Boîtier de test DMA (kit Field Service) : exécution d'une commande $10 (avale
// count×512 octets de la RAM) / $08 (les rend). Protocole décodé du test « D DMA
// Port » du MegaSTE_Diagnostic v1.5 : après l'octet de commande, le test attend
// GPIP5, vérifie que l'ADRESSE DMA a avancé de count×512 (sinon « D1 count
// error »), que le statut $8606 vaut bit0=1/bit1=0/bit2=0 — donc compteur décompté
// à ZÉRO et pas d'erreur (sinon « D3 not responding ») — puis compare les données
// rendues (sinon « D2 data mismatch »).
void Fdc::dmaFixtureTransfer(bool toFixture) {
    const bool modeWrite = (dmaMode_ & DMA_WRBIT) != 0;
    if (toFixture != modeWrite) return;              // sens DMA ≠ commande : rien ne part
    const int len = int(dmaSectorCount_) * 512;
    const int queued = toFixture ? std::min(len, fifoSize_) : 0;
    bus_.megaSteCacheFlushIfEnabled();               // DMA via BGACK → cache Mega STE invalidé
    const bool rangeOk = uint64_t(dmaAddr_) + uint64_t(len - queued) <= bus_.ram.size();
    if (rangeOk && len > 0) {
        if (toFixture) {                             // RAM → boîtier
            dmaFixtureBuf_.resize(size_t(len));
            std::copy_n(fifo_ + 32 - fifoSize_, queued, dmaFixtureBuf_.begin());
            for (int i = queued; i < len; ++i) dmaFixtureBuf_[size_t(i)] = bus_.dmaRead8(dmaAddr_ + uint32_t(i - queued));
        } else {                                     // boîtier → RAM (blocs au-delà du stock : 0)
            for (int i = 0; i < len; ++i)
                bus_.dmaWrite8(dmaAddr_ + uint32_t(i),
                               size_t(i) < dmaFixtureBuf_.size() ? dmaFixtureBuf_[size_t(i)] : uint8_t(0));
        }
    }
    fifoSize_ -= queued;
    dmaAddr_ = (dmaAddr_ + uint32_t(len - queued)) & dmaAddressMask(bus_);
    dmaSectorCount_ = 0;                             // décompté à zéro ($8606 bit1 = 0)
    dmaError_ = !rangeOk;                            // bit0 = 1 quand PAS d'erreur
    fdcSetIrq(IRQ_HDC);                              // IRQ GPIP5 de fin de transfert
}

// Port de HDC_ACSI_InterruptHandler_Update : le Scheduler consomme l'échéance
// avant ce callback. Une nouvelle commande n'annule pas cette fin différée.
void Fdc::onAcsiIrq() {
    fdcSetIrq(IRQ_HDC);
}

void Fdc::onCpuSpeedChange(bool was16Mhz, bool is16Mhz) {
    if (!sched_ || bus_.machine != MachineType::MegaSte || was16Mhz == is16Mhz) return;
    const int64_t remaining = sched_->rawCyclesUntil(Scheduler::ACSI_IRQ);
    // Ni source inactive ni échéance déjà échue : ne jamais repousser une IRQ
    // qui attend seulement le prochain dispatch. Hatari conserve les ticks CPU
    // restants lors de la bascule ; seuls les cycles bus correspondants changent.
    if (remaining <= 0) return;
    // Une demi-période à 16 MHz est arrondie au cycle bus suivant.
    const int64_t delay = is16Mhz ? (remaining + 1) / 2 : remaining * 2;
    sched_->schedule(Scheduler::ACSI_IRQ, nowCyc() + delay);
}

// Transfert DMA RAM↔image (port de Acsi_DmaTransfer). dmaMode_/dmaAddr_ sont à nous.
void Fdc::acsiDmaTransfer() {
    if ((dmaMode_ & 0xC0) != 0x00 || acsi_.dataLen() == 0) return;   // pas un DMA ACSI / rien à faire
    const bool modeWrite = (dmaMode_ & DMA_WRBIT) != 0;
    if (acsi_.isWrite() != modeWrite) return;                        // sens DMA ≠ commande
    // Compteur de secteurs DMA : la même puce que pour la disquette (fifoPush/
    // fifoPull) n'acquitte plus aucun octet à compte nul, et décompte par bloc de
    // 512 o. Compte nul → rien ne part : les données restent en attente côté
    // cible (un compte programmé ensuite puis le retour en mode DMA les débloque).
    // Hatari (hdc.c Acsi_DmaTransfer) ignore ce compteur ; le diagnostic Field
    // Service vérifie $8606 bit1 = 0 après transfert (cf. dmaFixtureTransfer).
    if (dmaSectorCount_ == 0) { dmaError_ = true; return; }
    bus_.megaSteCacheFlushIfEnabled();   // DMA disque dur via BGACK → cache Mega STE invalidé
    // Borner la copie avant le contrôle de plage, y compris en fin de RAM.
    // [F] En lecture, les octets déjà reçus du FDC précèdent la réponse
    // ACSI. Vérifier la RAM et l’adresse DMA après READ ADDRESS puis READ(6)
    // sans basculer WRBIT sur ST. Le préfixe compte dans la même capacité.
    const int capacity = diskDmaCapacity(dmaSectorCount_, dmaBytesInSector_);
    const int prefix = modeWrite ? 0 : std::min(fifoSize_, capacity);
    // [F] Dans le sens RAM → disque, le DMA a déjà décompté les octets
    // préchargés dans la FIFO. Seuls les nouveaux accès avancent l’adresse.
    // Vérifier sur ST par WRITE SECTOR interrompu puis deux WRITE(6) sans
    // bascule de WRBIT, en comparant l’adresse DMA et le contenu des blocs.
    const int queued = modeWrite ? std::min(fifoSize_, acsi_.dataLen()) : 0;
    const int needed = std::min(acsi_.dataLen() - queued, capacity - prefix);
    // La RAM est lue par mots. Garder l’octet voisin pour la demande suivante.
    const bool spare = modeWrite && (needed & 1) && needed < capacity;
    // [B] Guide ACSI 1991 p. 14 et 18 : la RAM ne reçoit que des blocs complets de 16 octets ; une queue
    // plus courte (REQUEST SENSE de 4 octets…) attend dans la FIFO le transfert suivant, ou s'y perd à la
    // bascule de WRBIT. [C] De vrais appareils en tiennent compte : le firmware UltraSatan n'envoie que les
    // octets demandés (atarijookie/us_fw1 @ 1ae221b8, scsi6.c), celui du CosmosEx complète à 16
    // (atarijookie/ce-atari @ 9b8e19d1, padDataToMul16). [D] Hatari la copie tout de suite (hdc.c:1211 @ 36a8acf0) : le document prime.
    const int tail = modeWrite ? 0 : (prefix + needed) & 15;
    const int len = prefix + needed - tail + int(spare);
    // Plage RAM invalide → erreur DMA, transfert sauté ; l'adresse avance quand
    // même et l'IRQ part (port Acsi_DmaTransfer, [D] hdc.c:1125-1160 @ f0736b24 :
    // STMemory_CheckAreaType/SafeCopy en échec → bDmaError = true).
    const bool rangeOk = uint64_t(dmaAddr_) + uint64_t(len) <= bus_.ram.size();
    if (!rangeOk) {
        acsi_.markDmaRangeError();
        neost::log::err("[ACSI] DMA outside RAM: $%06x+%d — transfer skipped\n", dmaAddr_, len);
    } else if (acsi_.isWrite()) {                                    // RAM → image
        std::vector<uint8_t> tmp(queued + needed);
        std::copy_n(fifo_ + 32 - fifoSize_, queued, tmp.begin());
        for (int i = 0; i < needed; ++i) tmp[queued + i] = bus_.dmaRead8(dmaAddr_ + uint32_t(i));
        acsi_.writeToDisk(tmp.data(), queued + needed);
    } else {                                                         // image → RAM
        const uint8_t* src = acsi_.readBuffer();
        uint8_t rest[16] = {};
        for (int i = 0; i < len + tail; ++i) {
            const uint8_t b = i < prefix ? fifo_[i] : src[i - prefix];
            if (i < len) bus_.dmaWrite8(dmaAddr_ + uint32_t(i), b);
            else         rest[i - len] = b;
        }
        std::copy_n(rest, 16, fifo_);
    }
    // Comme l’adresse, la FIFO avance même si la plage RAM est refusée.
    if (modeWrite) {
        fifoSize_ -= queued;
        if (rangeOk && spare) {
            fifo_[31] = bus_.dmaRead8(dmaAddr_ + uint32_t(needed));
            fifoSize_ = 1;
        }
    } else fifoSize_ = rangeOk ? tail : 0;
    dmaAddr_ = (dmaAddr_ + uint32_t(len)) & dmaAddressMask(bus_);
    // Décompte par bloc de 512 o, comme fifoPush : un transfert complet ramène le
    // compteur à zéro ($8606 bit1 = 0) ; une queue < 512 o (INQUIRY…) le laisse.
    for (int left = len; left > 0 && dmaSectorCount_ > 0; ) {
        if (dmaBytesInSector_ <= 0) dmaBytesInSector_ = 512;
        const int chunk = std::min(left, int(dmaBytesInSector_));
        left -= chunk;
        dmaBytesInSector_ = int16_t(dmaBytesInSector_ - chunk);
        if (dmaBytesInSector_ <= 0) { dmaSectorCount_--; dmaBytesInSector_ = 512; }
    }
    acsi_.clearData();
    // FDC_SetDMAStatus(bDmaError) : bit0 de $8606 = 1 quand PAS d'erreur —
    // dmaError_ (« erreur ») = l'erreur ACSI telle quelle. L'ancien `!` inversé
    // rapportait une erreur DMA après chaque transfert RÉUSSI.
    dmaError_ = acsi_.dmaError() || !rangeOk;
    // Hatari hdc.c:ACSI_TRANSFER_MIN_CYCLES : la copie reste immédiate, mais
    // Idris OS attend un délai avant l'IRQ de fin. 1000 cycles CPU est
    // l'approximation fixe d'Hatari, pas une durée physique mesurée du bus ACSI.
    // Le Scheduler compte des cycles BUS à 8 MHz : 1000 cycles CPU correspondent
    // à 500 cycles bus sur Mega STE à 16 MHz. fastFloppy_ ne change pas ce délai.
    clearHdcIrq();
    const bool fastCpu = bus_.machine == MachineType::MegaSte && (bus_.megaSteCacheCtrl & 2);
    if (sched_) sched_->schedule(Scheduler::ACSI_IRQ, nowCyc() + (fastCpu ? 500 : 1000));
    else onAcsiIrq();  // contrôleur isolé sans horloge : conserver la fin synchrone
}

// =============================================================================
//  SCSI du Falcon030 : le 53C80 derrière le DMA ST (SDMA), en mode HDC.
//  [B] Schéma Falcon030 rév. A, feuille 7 (lu sur image) : U7 L53C80, A0-A2 ← CADDR0-2,
//      CS ← HCS, IOR ← XCRW, IOW ← CRW, DRQ → HDRQ, DACK ← ACK, IRQ → HDINT, EOP tiré au
//      +5 V (jamais asserté), READY en l'air, RESET ← XRESET. L'AJAX prend A0/A1 sur
//      CADDR1/2 : le numéro de registre du 5380 est donc les bits 2-0 de $FF8606, le bit 3
//      (HDC) donnant HCS au lieu de FCS. Feuille 6 : SDMA U36, HRQ ← HDRQ, HDINT et FDINT
//      fusionnés en DSKIRQ (→ XDISKINT, ET câblé avec l'IDE vers GPIP5, feuille 2).
//  [B] Service Guide C303062-001 p. 23-24 : « DSKIRQ- : FDINT high or HDINT- low make this
//      output low » ; HRQ, HCS-, ACK-, CA0-CA2 « register address to the FDC and SCSI
//      controller ». ⚠ La polarité HDINT- du Guide contredit le schéma (IRQ du 53C80 active
//      haute : NCR Design Manual § 3, p. 5, IRQ et DRQ sans barre, EOP et DACK barrés ; câblée sans inverseur) : le logiciel tranche, IRQ
//      assertée = GPIP5 bas ([C] EmuTOS bios/scsi.c wait_dma_complete).
//  [C] EmuTOS bios/scsi.c : fscsi_data $88 … fscsi_reset $8F ; DMA lancé par $FF8606 =
//      $0000 (lecture) ou $0100 (écriture) après un registre de départ DMA du 5380.
//  [D] Hatari hdc.c:1319-1350 et ncr5380.c:686-790 @ a03cd7c3 : même routage (Mode & 7).
// =============================================================================
uint8_t Fdc::falconScsiRead(unsigned reg) {
    const uint8_t v = scsi_->readReg(reg);
    if (reg == 7) syncFalconScsiIrq();   // Reset Parity/Interrupt : IRQ acquittée
    return v;
}

void Fdc::falconScsiWrite(unsigned reg, uint8_t v) {
    scsi_->writeReg(reg, v);
    syncFalconScsiIrq();
    falconScsiDma();                     // départ DMA écrit alors que le SDMA est déjà ouvert
}

void Fdc::syncFalconScsiIrq() {
    mfp_.setScsiLine(scsi_ && scsi_->irq());
    if (bus_.cpu) bus_.cpu->updateIpl();
}

// DRQ du 5380 servi par le SDMA : bits 7-6 de $FF8606 à 0 (DMA ouvert, DRQ pris côté
// disque dur), sens du bit 8 conforme à la phase, compteur de secteurs non nul.
bool Fdc::falconScsiDmaReady(bool& send) const {
    if (!scsi_ || (dmaMode_ & 0xC0) || dmaSectorCount_ == 0 || !scsi_->dmaRequest(send)) return false;
    // [F] Sens du SDMA (CRW, SG p. 24) contraire à la phase : rien n'est acquitté.
    return send == ((dmaMode_ & DMA_WRBIT) != 0);
}

// [B] SG § 2.3.1 : « Transfers can take place at up to 2Mbytes/second ». [F] Débit réel
// du disque et des rafales du SDMA : inconnus ; le plafond est pris, soit 4 unités du
// Scheduler (≈ 8,02 MHz) par octet. Les octets passent d'un bloc à l'échéance SCSI_F :
// avant elle, ni la RAM ni l'adresse DMA n'ont bougé ([F] pas de rafales datées).
static constexpr int64_t kFalconScsiUnitsPerByte = 4;

void Fdc::falconScsiDma() {
    bool send = false;
    if (!falconScsiDmaReady(send)) return;
    if (!sched_) { onFalconScsiEvent(); return; }   // contrôleur isolé : fin synchrone
    if (sched_->rawCyclesUntil(Scheduler::SCSI_F) != INT64_MIN) return;   // déjà en vol
    const uint32_t capacity = uint32_t(diskDmaCapacity(dmaSectorCount_, dmaBytesInSector_));
    const uint32_t len = std::min(scsi_->dmaBytesLeft(), capacity);
    sched_->schedule(Scheduler::SCSI_F, nowCyc() + int64_t(len) * kFalconScsiUnitsPerByte);
}

void Fdc::onFalconScsiEvent() {
    bool send = false;
    if (!falconScsiDmaReady(send)) return;          // DMA refermé entre-temps : rien ne passe
    const uint32_t capacity = uint32_t(diskDmaCapacity(dmaSectorCount_, dmaBytesInSector_));
    const uint32_t len = std::min(scsi_->dmaBytesLeft(), capacity);
    const uint32_t start = dmaAddr_;
    // [C] EmuTOS scsi_rw : « the Falcon SCSI hardware requires that the buffer be
    // word-aligned and located in ST-RAM ». Hors de la ST-RAM : erreur DMA, aucun octet
    // acquitté, l'adresse avance quand même ([D] Hatari ncr5380.c:719-758 @ a03cd7c3).
    const bool rangeOk = uint64_t(start) + len <= bus_.ram.size();
    if (rangeOk) {
        for (uint32_t i = 0; i < len; ++i) {
            if (send) scsi_->dmaOut(bus_.dmaRead8(start + i));
            else      bus_.dmaWrite8(start + i, scsi_->dmaIn());
        }
    } else {
        neost::log::err("[SCSI] Falcon DMA outside ST-RAM: $%06x+%u — transfer skipped\n", start, len);
    }
    // [D] Hatari ncr5380.c:736-745 @ a03cd7c3 (commits d7842282 et 882a4265, 2018-11-08 :
    //     « HDDriver takes this into account ») : quand le compte s'épuise avant la fin de
    //     DATA IN, l'adresse de fin lue sur le Falcon est 16 octets trop haute. [F] Cause
    //     (rafale de FIFO de 16 octets déjà comptée ?) non documentée.
    const bool cut = rangeOk && !send && scsi_->dmaBytesLeft() > 0;
    dmaAddr_ = (start + len + (cut ? 16u : 0u)) & dmaAddressMask(bus_);
    // Compteur décompté par bloc de 512 o, comme pour l'ACSI (acsiDmaTransfer).
    for (int left = int(len); left > 0 && dmaSectorCount_ > 0; ) {
        if (dmaBytesInSector_ <= 0) dmaBytesInSector_ = 512;
        const int chunk = std::min(left, int(dmaBytesInSector_));
        left -= chunk;
        dmaBytesInSector_ = int16_t(dmaBytesInSector_ - chunk);
        if (dmaBytesInSector_ <= 0) { dmaSectorCount_--; dmaBytesInSector_ = 512; }
    }
    dmaError_ = !rangeOk;
    // Pas d'IRQ de fin de compte : EOP est tenu inactif (schéma feuille 7). L'IRQ vient du
    // 5380 quand la cible quitte la phase de données (non-concordance de phase, NCR Design
    // Manual § 8.5). ⚠ Hatari lève l'IRQ après chaque transfert (ncr5380.c:784 @ a03cd7c3,
    // ncr5380_set_irq) : le schéma prime, écart voulu.
    syncFalconScsiIrq();
}

// =============================================================================
//  Retour arrière : copie et restauration d'un média (cf. Fdc.hpp, core/Rewind.hpp).
//  Le STT vient avec son image STEM. STX/IPF/CTR gardent leur chemin et l'overlay.
// =============================================================================
struct Fdc::MediaCopy {
    std::shared_ptr<const MediaSession> session;   // absente pour un état autonome
    std::shared_ptr<HostMedia> host;   // uniquement pour les copies locales
    bool writePending = false;
    uint64_t    gen = 0;
    std::string path;                                   // "" = lecteur vide
    bool        stx = false;
    bool        hostWriteBack = true;                   // réglage de la disquette (cf. FloppyDisk)
    // Contenu .ST ou .STT ; pour une STX/IPF, overlay d'écriture au format .wd1772.
    std::vector<uint8_t> image;
    std::map<int, FloppyDisk::StOverrideTrack> stOverride;
    bool        overlayKnown = true;                    // faux : état v1, overlay STX non porté
};

bool Fdc::matchesMediaCopy(int drive, const MediaCopy& copy) const {
    return copy.session == mediaSession_ && copy.gen == mediaGeneration(drive);
}

std::shared_ptr<const Fdc::MediaCopy> Fdc::copyMedia(int drive) const {
    const FloppyDisk& dk = drive_[drive & 1];
    auto copy = std::make_shared<MediaCopy>();
    copy->session = mediaSession_;
    if (dk.present()) copy->host = dk.host;
    copy->writePending = dk.writePending;
    copy->gen  = dk.gen;
    copy->path = dk.present() ? dk.path : std::string();
    copy->stx  = dk.imgType == FloppyDisk::IMG_STX;
    copy->hostWriteBack = dk.hostWriteBack;
    if (!copy->stx) {
        copy->image      = dk.image;
        copy->stOverride = dk.stOverride;
    } else if (dk.stx) {
        copy->image = dk.stx->isStt() ? dk.stx->baseBytes() : dk.stx->overlayBytes();
    }
    return copy;
}

bool Fdc::readLogicalSector(int drive, int lsn, uint8_t* out512) const {
    const FloppyDisk& dk = drive_[drive & 1];
    if (lsn < 0 || !out512 || !dk.present()) return false;
    const bool doubleSided = driveDoubleSided_[drive & 1];
    if (dk.imgType != FloppyDisk::IMG_STX) {
        // Une piste réécrite remplace toute la piste d'origine. Ne jamais
        // ressusciter un secteur absent ou illisible depuis l'ancienne image.
        auto find = [&](int tr, int hd, int sr) -> const uint8_t* {
            const auto it = dk.stOverride.find((tr << 1) | hd);
            if (it == dk.stOverride.end()) return nullptr;
            const uint8_t* data = nullptr;
            for (const auto& sc : it->second.secs) {
                if (sc.tr != tr || sc.hd != hd || sc.sr != sr) continue;
                if (data || !sc.idCrcOk || !sc.hasData || !sc.dataCrcOk ||
                    (sc.sz & 3) != SECTOR_SIZE_512 || sc.data.size() != 512) return nullptr;
                data = sc.data.data();
            }
            return data;
        };
        int spt = dk.spt, sides = dk.sides;
        if (const auto* boot = find(0, 0, 1)) {
            const int sectors = boot[0x18] | (boot[0x19] << 8);
            const int heads = boot[0x1A] | (boot[0x1B] << 8);
            if (sectors >= 1 && sectors <= 48 && (heads == 1 || heads == 2)) {
                spt = sectors;
                sides = heads;
            }
        }
        const int tr = lsn / spt / sides, hd = (lsn / spt) % sides, sr = lsn % spt + 1;
        if (hd && !doubleSided) return false;
        if (tr <= 255 && dk.stOverride.count((tr << 1) | hd)) {
            const auto* data = find(tr, hd, sr);
            if (!data) return false;
            std::memcpy(out512, data, 512);
            return true;
        }
        if (hd >= dk.sides || sr > dk.spt) return false;
        const auto off = lsnOffset(tr, hd, sr, dk.spt, dk.sides);
        if (off + 512u > dk.image.size()) return false;
        std::memcpy(out512, dk.image.data() + off, 512);
        return true;
    }
    if (!dk.stx) return false;
    auto find = [&](int track, int side, int sector) -> const uint8_t* {
        const StxImage::Track* t = dk.stx->findTrack(track, side);
        if (!t) return nullptr;
        // Même priorité que readSectorStx, y compris pour le BPB lui-même.
        // Sans position angulaire, impossible de départager deux ID identiques.
        const uint8_t* data = nullptr;
        for (const auto& sc : t->sectorsView()) {
            if (sc.idTrack != track || sc.idSector != sector) continue;
            if (data || sc.sectorSize != 512) return nullptr;
            if (sc.saveIndex >= 0) {
                if (size_t(sc.saveIndex) >= dk.stx->saveSectors.size()) return nullptr;
                const auto& save = dk.stx->saveSectors[sc.saveIndex];
                if (!save.used || save.data.size() != 512) return nullptr;
                data = save.data.data();
            } else {
                if (!sc.pData || (sc.fdcStatus & (StxImage::FLAG_RNF | StxImage::FLAG_CRC))) return nullptr;
                data = sc.pData;
            }
        }
        return data;
    };
    const uint8_t* boot = find(0, 0, 1);
    if (!boot) return false;
    // [B] BPB du secteur de boot (Atari « ST Hardware Reference », GEMDOS) : secteurs
    // par piste à $18, faces à $1A, petit-boutistes.
    const int spt = boot[0x18] | (boot[0x19] << 8);
    const int heads = boot[0x1A] | (boot[0x1B] << 8);
    if (spt < 1 || spt > 40 || heads < 1 || heads > 2) return false;
    const int side = (lsn / spt) % heads;
    if (side && !doubleSided) return false;
    const uint8_t* p = find(lsn / (spt * heads), side, lsn % spt + 1);
    if (!p) return false;
    std::memcpy(out512, p, 512);
    return true;
}

bool Fdc::restoreMedia(int drive, const MediaCopy& copy) {
    return restoreMediaPair(drive & 1 ? nullptr : &copy, drive & 1 ? &copy : nullptr, {});
}

bool Fdc::restoreMediaPair(const MediaCopy* a, const MediaCopy* b,
                           const std::function<bool()>& loadState) {
    struct Pending {
        const MediaCopy* copy;
        std::unique_ptr<FloppyDisk> mount;          // nouveau montage, y compris vide
        std::unique_ptr<StxImage> overlay;
        std::vector<uint8_t> image;
        std::map<int, FloppyDisk::StOverrideTrack> overrides;
        bool setImage = false;
        bool hostWriteBack = false;
        bool hostAlreadyRestored = false;
        std::vector<uint8_t> restoredContainer;
        bool persistOverlay = false;
        bool persistStt = false;
        std::size_t first = 0, end = 0;             // plage à persister
    };
    Pending pending[2]{};
    pending[0].copy = a;
    pending[1].copy = b;
    for (int d = 0; d < 2; ++d) {
        Pending& next = pending[d];
        const MediaCopy* copy = next.copy;
        const FloppyDisk* src = &drive_[d];
        if (!copy) continue;
        // La génération identifie le contenu invité, pas la réussite de la
        // recopie. Le même instantané peut réessayer après un refus de l'hôte.
        const bool local = copy->session == mediaSession_;
        if (matchesMediaCopy(d, *copy) &&
            !(src->writePending && hostWriteBack_ && copy->hostWriteBack)) {
            next.copy = nullptr;
            continue;
        }
        if (copy->path.empty()) {
            if (src->present()) next.mount = std::make_unique<FloppyDisk>();
            continue;
        }
        std::string path = copy->path;
        std::error_code ec;
        // Une copie étrangère doit passer par le résolveur du frontend même
        // lorsque le fichier existe ; pour le rewind, seul un chemin disparu en a besoin.
        if (mediaResolver_ && (!local || !std::filesystem::exists(path, ec))) {
            const std::string resolved = mediaResolver_(path);
            if (!resolved.empty()) path = resolved;
            else if (!local) return false;
        }
        if (!src->present() || src->path != path || (src->stx != nullptr) != copy->stx) {
            // Le montage peut échouer après la lecture de l'en-tête. Le contrôleur
            // temporaire décode le fichier sans toucher aux lecteurs ni à leurs signaux.
            Fdc reader(bus_, psg_, mfp_);
            if (!reader.loadImage(path, d)) return false;
            next.mount = std::make_unique<FloppyDisk>(std::move(reader.drive_[d]));
            src = next.mount.get();
            if ((src->stx != nullptr) != copy->stx) return false;
        }
        // Un chemin réutilisé après éjection n'identifie pas la disquette.
        // Valider les deux lecteurs avant toute mutation, y compris si la
        // recopie est momentanément coupée puis réactivée par le frontal.
        // Si le frontal l'a déjà remontée explicitement, c'est ce montage
        // actif qui sert de référence à la vérification ci-dessous.
        if (next.mount && copy->host &&
            (copy->host->image != src->host->image || copy->host->container != src->host->container)) {
            neost::log::err("[FDC] rewind refused: backing image changed since eject: %s\n", path.c_str());
            return false;
        }
        if (next.mount && copy->host && !src->wd1772Path.empty()) {
            const auto& previous = copy->host->companion;
            const auto& current = src->host->companion;
            if (!previous || !current || previous->present != current->present || previous->bytes != current->bytes) {
                neost::log::err("[FDC] rewind refused: companion changed since eject: %s\n", src->wd1772Path.c_str());
                return false;
            }
        }
        next.hostWriteBack = copy->hostWriteBack && (local || src->hostWriteBack);
        const bool mayWriteHost = hostWriteBack_ && next.hostWriteBack;
        if (copy->stx && src->stx->isStt()) {
            // Les états produits lorsque le STT était en lecture seule portent
            // un overlay vide : dans ce cas le fichier monté est la référence.
            if (copy->image.empty()) continue;
            if (!StxImage::hasSttSignature(copy->image.data(), copy->image.size())
                    || copy->image.size() > 8u * 1024 * 1024) return false;
            if (copy->image != src->stx->baseBytes()) {
                next.overlay = std::make_unique<StxImage>();
                if (!next.overlay->parse(copy->image)) return false;
            }
            next.persistStt = mayWriteHost && copy->image != src->host->image && hostFileWritable(path);
            if (next.persistStt && !backingUnchanged(path, src->host->image)) {
                neost::log::err("[FDC] state refused: backing STT image changed: %s\n", path.c_str());
                return false;
            }
        } else if (copy->stx) {
            if (copy->overlayKnown && src->stx->overlayBytes() != copy->image) {
                next.overlay = std::make_unique<StxImage>();
                if (!src->stx->copyBaseTo(*next.overlay)) return false;
                if (!copy->image.empty()) {
                    // Un compagnon sur disque se récupère au mieux. Dans un état,
                    // chaque bloc doit s'appliquer avant de remplacer les lecteurs.
                    bool whole = false;
                    std::vector<uint8_t> skipped;
                    if (!next.overlay->loadOverlayBytes(copy->image, path, &skipped, &whole)
                        || !whole || !skipped.empty()) {
                        neost::log::err("[FDC] state refused: incomplete or incompatible overlay: %s\n",
                                        path.c_str());
                        return false;
                    }
                }
            }
            // Un état v1 ne donne aucune consigne pour le compagnon.
            next.persistOverlay = copy->overlayKnown && mayWriteHost && !src->wd1772Path.empty()
                               && (next.overlay || src->writePending);
        } else {
            const std::size_t n = copy->image.size();
            // Seul le retour arrière local sur le support encore monté peut
            // franchir un formatage. Un état externe ne redimensionne aucun fichier.
            if (!local && src->raw && mayWriteHost && src->host->image.size() != n) {
                neost::log::err("[FDC] state refused: backing image size differs: %s\n", path.c_str());
                return false;
            }
            if (src->image.size() != n && (!copy->host || copy->host != src->host || !src->raw)) {
                neost::log::err("[FDC] state refused: %s is now %zu KB, the state holds %zu KB\n",
                                src->path.c_str(), src->image.size() / 1024, n / 1024);
                return false;
            }
            const bool sameBytes = src->image == copy->image;
            const bool checkHost = src->raw && mayWriteHost
                                && (!sameBytes || src->host->image != copy->image);
            if (checkHost && !next.mount) {
                // Comparer avec le dernier contenu connu sur l'hôte : l'image de
                // l'invité peut aussi contenir des écritures gardées en mémoire seule.
                Fdc reader(bus_, psg_, mfp_);
                FloppyDisk& live = reader.drive_[d];
                if (!std::filesystem::is_regular_file(path, ec) ||
                    !reader.loadImage(path, d, true) || !live.raw ||
                    live.imgFormat != src->imgFormat || live.image.size() != src->host->image.size()) {
                    neost::log::err("[FDC] state refused: backing image missing or changed layout: %s\n",
                                    path.c_str());
                    return false;
                }
                next.hostAlreadyRestored = live.image == copy->image;
                if (next.hostAlreadyRestored) next.restoredContainer = std::move(live.host->container);
                else if (live.image != src->host->image || live.host->container != src->host->container) {
                    neost::log::err("[FDC] state refused: backing image contents changed: %s\n",
                                    path.c_str());
                    return false;
                }
            }
            if (checkHost && !next.hostAlreadyRestored) {
                // La plage à réécrire dépend de l'hôte, y compris si l'invité a
                // déjà rétabli certains secteurs en mémoire seule.
                const auto& wanted = copy->image;
                const auto& host = src->host->image;
                next.end = n;
                if (host.size() == n) {
                    while (next.first < next.end && host[next.first] == wanted[next.first]) ++next.first;
                    while (next.first < next.end && host[next.end - 1] == wanted[next.end - 1]) --next.end;
                }
            }
            if (!sameBytes || !src->stOverride.empty() || !copy->stOverride.empty()) {
                next.setImage = true;
                next.image = copy->image;
                next.overrides = copy->stOverride;
            }
        }
    }

    const bool remount = pending[0].mount || pending[1].mount;
    const auto writesHost = [](const Pending& next) {
        return next.persistOverlay || next.persistStt || next.first < next.end;
    };
    if (remount || writesHost(pending[0]) || writesHost(pending[1])) {
        const auto& x = pending[0].mount ? *pending[0].mount : drive_[0];
        const auto& y = pending[1].mount ? *pending[1].mount : drive_[1];
        if (sameHostFile(x.path, y.path)) {
            if (!remount || (a && b)) {
                neost::log::err("[FDC] state refused: both drives would share image %s\n", x.path.c_str());
                return false;
            }
            // Remontage demandé sur un seul lecteur : la disquette peut se trouver dans l'autre.
            pending[a ? 1 : 0].mount = std::make_unique<FloppyDisk>();
        } else if (shareFloppyCompanion(x.path, x.wd1772Path, y.path, y.wd1772Path)) {
            neost::log::err("[FDC] state refused: %s and %s would share a companion file\n",
                            x.path.c_str(), y.path.c_str());
            return false;
        }
        for (int d = 0; d < 2; ++d) {
            const auto& disk = pending[d].mount ? *pending[d].mount : drive_[d];
            if (sameHostFile(disk.path, disk.wd1772Path)) {
                neost::log::err("[FDC] state refused: %s would share its companion file\n",
                                disk.path.c_str());
                return false;
            }
        }
    }

    // Le chargement du corps peut encore refuser un périphérique. Jusqu'ici,
    // aucun secteur, compagnon STX ou lecteur de la session n'a été modifié.
    if (loadState && !loadState()) return false;
    for (int d = 0; d < 2; ++d) {
        Pending& next = pending[d];
        FloppyDisk& dk = drive_[d];
        if (next.mount) {
            const bool wasPresent = dk.present();
            if (!next.mount->present()) next.mount->hostWriteBack = dk.hostWriteBack;
            next.mount->headTrack = dk.headTrack;
            next.mount->transitionPhase = dk.transitionPhase;
            next.mount->transitionPhase2 = dk.transitionPhase2;
            next.mount->transitionEndVbl = dk.transitionEndVbl;
            next.mount->transitionEndVbl2 = dk.transitionEndVbl2;
            dk = std::move(*next.mount);
            if (!loadState) {
                // Appel isolé : signaux du montage à chaud. Avec un état machine,
                // les transitions et la phase d'index viennent déjà du corps restauré.
                if (sched_ && wasPresent) transitionSetState(d, FloppyDisk::TRANS_EJECT);
                if (sched_ && dk.present()) transitionSetState(d, FloppyDisk::TRANS_INSERT);
                if (d == driveSel_) indexTime_ = 0;
            }
            touchMedia(dk);
        }
        if (!next.copy) continue;
        // La reprise machine restaure aussi la commande et son tampon.
        if (!loadState && d == driveSel_ && (next.mount || next.setImage || next.overlay))
            invalidateMediaTransfer();
        const MediaCopy& copy = *next.copy;
        if (!copy.path.empty()) dk.hostWriteBack = next.hostWriteBack;
        const bool local = copy.session == mediaSession_;
        if (local && next.mount && copy.host) dk.host = copy.host;
        if (next.overlay) {
            // L'état porte l'overlay de cette image ; ce que le compagnon tient d'autre reste.
            next.overlay->adoptCompanion(*dk.stx);
            dk.stx = std::move(next.overlay);
            dk.sides = dk.stx->sides();
            if (!next.persistOverlay && !dk.stx->isStt())
                dk.writePending = !dk.stx->matchesHostOverlay(copy.image);
        }
        if (next.persistOverlay) saveCompanion(dk);
        else if (dk.stx && dk.stx->isStt()) {
            if (next.persistStt) saveStt(dk, copy.image);
            dk.writePending = dk.stx->baseBytes() != dk.host->image;
        }
        if (next.setImage) {
            dk.image = std::move(next.image);
            dk.stOverride = std::move(next.overrides);
            refreshImageGeometry(dk);
        }
        if (dk.raw && copy.writePending) dk.writePending = true;
        if (next.hostAlreadyRestored) {
            dk.host->image = dk.image;
            dk.host->container = std::move(next.restoredContainer);
        } else if (next.first < next.end) writeBack(dk, next.first, next.end - next.first);
        // Même sans écriture hôte, la reprise peut créer ou annuler un écart.
        if (dk.raw && (dk.writePending || !hostWriteBack_ || !dk.hostWriteBack))
            dk.writePending = dk.image != dk.host->image;
        if (next.mount || next.setImage || copy.stx) updateFloppyDensity(d);
        // Attendre que la piste de la copie ait remplacé celle du fichier.
        // Une reprise machine conserve la phase et la graine du corps d'état.
        if (next.mount && !loadState && d == driveSel_ && dk.present() && (str_ & STR_MOTOR))
            indexInit();
        // Après remontage explicite, l'anneau doit capturer la nouvelle
        // référence hôte, même quand les octets invités sont identiques.
        if (local && (!copy.host || copy.host == dk.host)) dk.gen = copy.gen;
        else touchMedia(dk);
    }
    return true;
}

uint64_t Fdc::mediaCopyGeneration(const MediaCopy& copy) { return copy.gen; }

// Format d'un lecteur dans un état autonome, symétrique (StateArchive) :
//   u8 présent · u8 stx · u8 hostWriteBack · chemin (u32 + octets) · image (vec) ·
//   pistes réécrites (u32 n, puis clé i32, flux brut, secteurs champ par champ).
// Les secteurs sont gardés tels que relus à l'écriture : les reparser demanderait la
// longueur de piste de CE moment-là (densité), que la copie ne connaît pas.
namespace {
void archString(StateArchive& ar, std::string& str) {
    std::vector<uint8_t> b(str.begin(), str.end());
    ar.vec(b);
    if (ar.loading()) str.assign(b.begin(), b.end());
}
void archSector(StateArchive& ar, wdtrack::Sector& sc) {
    ar(sc.tr); ar(sc.hd); ar(sc.sr); ar(sc.sz);
    int32_t idPos = sc.idPos; ar(idPos);
    ar(sc.idCrc);
    uint8_t f = uint8_t((sc.idCrcOk ? 1 : 0) | (sc.hasData ? 2 : 0)
                      | (sc.dataCrcOk ? 4 : 0) | (sc.deleted ? 8 : 0));
    ar(f);
    ar.check((f & 0xF0) == 0, "media: sector flags");
    if (ar.loading()) {   // à l'écriture, le lecteur vivant n'est que lu (cf. writeMedia)
        sc.idPos = idPos;
        sc.idCrcOk = f & 1; sc.hasData = f & 2; sc.dataCrcOk = f & 4; sc.deleted = f & 8;
    }
    ar.vec(sc.data);
    ar.check(sc.data.size() == (128u << (sc.sz & 3)), "media: sector size");
}
template <class Overrides>
void archOverrides(StateArchive& ar, Overrides& ov) {
    uint32_t count = uint32_t(ov.size());
    ar(count);
    ar.check(count <= 512, "media: written-track count");
    // CHRN, position, CRC, indicateurs, longueur et au moins 128 octets,
    // même en l'absence de marque de données (wdtrack::decode).
    constexpr size_t minSectorBytes = 4 + 4 + 2 + 1 + 4 + 128;
    if (!ar.loading()) {
        for (auto& [key, track] : ov) {
            int32_t k = key; ar(k);
            ar.vec(track.raw);
            ar.objVec(track.secs, minSectorBytes, archSector);
        }
        return;
    }
    ov.clear();
    for (uint32_t i = 0; i < count && ar.ok(); ++i) {
        int32_t k = 0; ar(k);
        ar.check(k >= 0 && k <= (255 << 1 | 1) && !ov.count(k), "media: written-track key");
        if (!ar.ok()) return;
        typename Overrides::mapped_type track;
        ar.vec(track.raw);
        ar.objVec(track.secs, minSectorBytes, archSector);
        if (!ar.ok()) return;
        if (!track.secs.empty()) {
            // Un WRITE SECTOR peut avoir changé les données depuis le formatage.
            // Seuls les ID doivent encore correspondre au flux WRITE TRACK.
            // Développer les F7 jusqu'à la longueur maximale (densité ED).
            constexpr int limit = 4 * BYTES_PER_TRACK;
            const auto bytes = wdtrack::readback(track.raw.data(),
                int(std::min<size_t>(track.raw.size(), limit)), limit);
            int previous = -1;
            for (const auto& sc : track.secs) {
                const size_t p = size_t(sc.idPos);
                ar.check(sc.idPos >= 3 && sc.idPos > previous && p < bytes.size()
                         && bytes.size() - p >= 7 && wdtrack::isIdMark(bytes[p])
                         && bytes[p + 1] == sc.tr && bytes[p + 2] == sc.hd
                         && bytes[p + 3] == sc.sr && bytes[p + 4] == sc.sz,
                         "media: written-track ID");
                if (!ar.ok()) return;
                previous = sc.idPos;
            }
        }
        ov.emplace(k, std::move(track));
    }
}
}  // namespace

void Fdc::writeMedia(StateArchive& ar, int drive) const {
    const FloppyDisk& dk = drive_[drive & 1];
    uint8_t present = dk.present() ? 1 : 0;
    uint8_t stx = dk.imgType == FloppyDisk::IMG_STX ? 1 : 0;
    uint8_t hwb = dk.hostWriteBack ? 1 : 0;
    ar(present); ar(stx); ar(hwb);
    std::string path = present ? neost::statePath(dk.path, statePathBase_) : std::string();
    if (path != dk.path) std::replace(path.begin(), path.end(), '\\', '/');   // même état sous Windows
    archString(ar, path);
    // L'archive ne fait que LIRE ces champs à l'écriture : const_cast sans mutation.
    std::vector<uint8_t> none;
    std::map<int, FloppyDisk::StOverrideTrack> noOverride;
    const bool body = present && !stx;
    // STX/IPF : overlay .wd1772. STT : conteneur STEM complet.
    if (body) ar.vec(const_cast<std::vector<uint8_t>&>(dk.image));
    else if (present && stx && dk.stx && dk.stx->isStt())
        ar.vec(const_cast<std::vector<uint8_t>&>(dk.stx->baseBytes()));
    else {
        if (present && stx && dk.stx) none = dk.stx->overlayBytes();
        ar.vec(none);
    }
    archOverrides(ar, body ? const_cast<std::map<int, FloppyDisk::StOverrideTrack>&>(dk.stOverride)
                           : noOverride);
}

std::shared_ptr<const Fdc::MediaCopy> Fdc::readMediaCopy(StateArchive& ar, bool stxOverlay) {
    auto copy = std::make_shared<MediaCopy>();
    uint8_t present = 0, stx = 0, hwb = 1;
    ar(present); ar(stx); ar(hwb);
    archString(ar, copy->path);
    ar.vec(copy->image);
    ar.check(present <= 1 && stx <= 1 && hwb <= 1, "media: flags");
    ar.check(copy->path.find('\0') == std::string::npos, "media: invalid path");
    ar.check(present ? !copy->path.empty() : (!stx && copy->path.empty() && copy->image.empty()),
             "media: path and presence");
    ar.check(!present || stx || copy->image.size() >= 512, "media: missing sector");
    if (!ar.ok()) return nullptr;
    archOverrides(ar, copy->stOverride);
    ar.check((present && !stx) || copy->stOverride.empty(), "media: unexpected written tracks");
    // État v1 : une STX n'y portait que son chemin (image vide), son overlay est inconnu.
    ar.check(!stx || stxOverlay || copy->image.empty(), "media: STX carries no image");
    if (!ar.ok()) return nullptr;
    copy->overlayKnown = !stx || stxOverlay;
    copy->gen = kForeignGen;
    copy->stx = stx != 0;
    copy->hostWriteBack = hwb != 0;
    return copy;
}

bool Fdc::recreateMediaIfAllowed(const MediaCopy& copy, std::string* created) const {
    if (recreateFilter_ && !copy.path.empty() && !recreateFilter_(copy.path)) return true;
    return recreateMediaFile(copy, created);
}

bool Fdc::recreateMediaFile(const MediaCopy& copy, std::string* created) {
    namespace fs = std::filesystem;
    if (copy.path.empty()) return true;                 // lecteur vide : rien à recréer
    std::error_code ec;
    const fs::path p(copy.path);
    if (fs::exists(p, ec)) return true;
    if (copy.stx || copy.image.empty() || !p.is_absolute()) return false;
    for (const auto& part : p)
        if (part == "..") return false;
    // Le fichier dans SON conteneur, que l'extension annonce : la page exporte ce
    // fichier tel quel (« Download A: »), et une .msa brute serait un mensonge pour
    // Hatari ou un autre outil.
    const auto& img = copy.image;
    const bool msa = hasExtension(copy.path, ".msa");
    const bool dim = hasExtension(copy.path, ".dim");
    std::vector<uint8_t> file;
    if (msa || dim) {
        if (img.size() < 512 || img.size() % 512 != 0) return false;
        const int maxSpt = msa ? 56 : 48;
        const int maxTracks = msa ? 87 : 86;
        const auto trackCount = [&](int sectors, int faces) {
            if (sectors < 1 || sectors > maxSpt || faces < 1 || faces > 2) return 0;
            const std::size_t cylinder = std::size_t(sectors) * faces * 512u;
            const std::size_t tracks = img.size() / cylinder;
            return img.size() % cylinder == 0 && tracks <= std::size_t(maxTracks) ? int(tracks) : 0;
        };
        int spt = img[0x18] | (img[0x19] << 8);
        int sides = img[0x1A] | (img[0x1B] << 8);
        if (trackCount(spt, sides) == 0) findDiskDetails(img, spt, sides);
        int tracks = trackCount(spt, sides);
        if (tracks == 0) {
            // L'état porte les secteurs, sans l'en-tête du conteneur. Si le BPB et
            // la géométrie usuelle échouent, chercher un découpage exact, au plus
            // près de 80 pistes et en préférant le nombre de faces détecté à égalité.
            constexpr int nominalTracks = 80;
            int bestDistance = nominalTracks;
            for (const int faces : {sides, 3 - sides}) {
                for (int sectors = 1; sectors <= maxSpt; ++sectors) {
                    const int count = trackCount(sectors, faces);
                    if (count == 0) continue;
                    const int distance = std::abs(count - nominalTracks);
                    if (distance >= bestDistance) continue;
                    bestDistance = distance;
                    tracks = count;
                    spt = sectors;
                    sides = faces;
                }
            }
        }
        if (tracks == 0) return false;
        if (msa) {
            if (!encodeMsa(img, spt, sides, file)) return false;
        } else {
            // En-tête .DIM complet lu par decodeDim.
            file.assign(32, 0);
            file[0] = file[1] = 0x42;
            file[0x06] = uint8_t(sides - 1);
            file[0x08] = uint8_t(spt);
            file[0x0C] = uint8_t(tracks - 1);
            file.insert(file.end(), img.begin(), img.end());
        }
    } else {
        file = img;
    }
    fs::create_directories(p.parent_path(), ec);
    // Un fichier apparu depuis exists() appartient à son créateur. Il ne doit
    // être ni écrasé ici, ni effacé si le deuxième lecteur refuse l'état.
    FILE* out = neost::u8::fopenNew(copy.path);   // exclusif, msvcrt compris (cf. Utf8Io.hpp)
    if (!out) return fs::exists(p, ec);
    const bool written = std::fwrite(file.data(), 1, file.size(), out) == file.size();
    if (std::fclose(out) != 0 || !written) {
        fs::remove(p, ec);
        return false;
    }
    if (created) *created = copy.path;
    neost::log::err("[FDC] %s recreated from the state (%zu KB)\n",
                    copy.path.c_str(), copy.image.size() / 1024);
    return true;
}

std::size_t Fdc::mediaCopyBytes(const MediaCopy& copy, std::set<const void*>* mounts) {
    std::size_t n = copy.image.size();
    if (mounts && copy.host && mounts->insert(copy.host.get()).second) {
        n += copy.host->image.size() + copy.host->container.size();
        if (copy.host->companion) n += copy.host->companion->bytes.size();
    }
    for (const auto& [key, track] : copy.stOverride) {
        n += track.raw.size();
        for (const auto& sec : track.secs) n += sec.data.size();
    }
    return n;
}

bool Fdc::mediaSelfTest() {
    namespace fs = std::filesystem;
    constexpr std::size_t kSize = 737280;                 // 720 Ko : 80 pistes, 9 secteurs, 2 faces
    // Un dossier par exécution : deux auto-tests lancés ensemble ne se marchent pas dessus.
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path dir = fs::temp_directory_path()
        / ("neost_media_selftest_" + std::to_string(stamp) + "_" + std::to_string(reinterpret_cast<std::uintptr_t>(this)));
    std::error_code ec;
    fs::create_directories(dir, ec);
    const std::string pathA = (dir / "a.st").string(), pathB = (dir / "b.st").string();
    auto makeImage = [](uint8_t fill) {
        std::vector<uint8_t> v(kSize, fill);
        v[0x13] = 0xA0; v[0x14] = 0x05;                   // BPB : 1440 secteurs
        v[0x18] = 9;    v[0x1A] = 2;                      // 9 secteurs par piste, 2 faces
        return v;
    };
    auto writeFile = [](const std::string& path, const std::vector<uint8_t>& v) {
        std::ofstream o(neost::u8::path(path), std::ios::binary | std::ios::trunc);
        o.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
    };
    auto readFile = [](const std::string& path) {
        std::ifstream f(neost::u8::path(path), std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
    };
    const std::vector<uint8_t> imageA = makeImage(0x11), imageB = makeImage(0x22);
    writeFile(pathA, imageA);
    writeFile(pathB, imageB);

    int fail = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        neost::log::err("[media-selftest] FAIL %s\n", what);
        ++fail;
    };
    const bool savedWriteBack = hostWriteBack_;
    hostWriteBack_ = true;
    FloppyDisk& dk = drive_[1];

    if (!loadImage(pathA, 1)) {                           // la suite écrit dans l'image
        neost::log::err("[media-selftest] FAIL mount A\n");
        hostWriteBack_ = savedWriteBack;
        fs::remove_all(dir, ec);
        return false;
    }
    const auto copyA = copyMedia(1);
    const uint64_t genA = dk.gen;

    // Écriture d'un secteur : la génération change, le fichier aussi.
    const uint64_t off = 512u * 40u;
    for (int i = 0; i < 512; ++i) dk.image[off + i] = 0xEE;
    writeBack(dk, off, 512u);
    check(dk.gen != genA, "a write gives a new generation");
    check(readFile(pathA) != imageA, "the write reached the host file");
    check(restoreMedia(1, *copyA), "restore after a write");
    check(dk.image == imageA, "memory content restored");
    check(readFile(pathA) == imageA, "host file restored");
    check(dk.gen == genA, "generation restored");

    // Disquette changée puis éjectée : le chemin revient.
    check(loadImage(pathB, 1), "mount B");
    check(dk.gen != genA, "a swap gives a new generation");
    check(restoreMedia(1, *copyA) && dk.path == pathA && dk.image == imageA, "restore across a swap");
    eject(1);
    check(!dk.present(), "eject");
    check(restoreMedia(1, *copyA) && dk.path == pathA && dk.image == imageA, "restore after an eject");
    check(readFile(pathB) == imageB, "the other disk is untouched");

    // Lecteur vide à l'instant visé : la disquette ressort.
    eject(1);
    const auto copyEmpty = copyMedia(1);
    check(loadImage(pathA, 1), "mount A again");
    check(restoreMedia(1, *copyEmpty) && !dk.present(), "restore an empty drive");

    // Disquettes ÉCHANGÉES entre A et B depuis la copie : chaque image visée est dans
    // l'autre lecteur, que loadImage refuse de doubler — restoreMedia l'en sort.
    eject(1);
    check(loadImage(pathA, 0) && loadImage(pathB, 1), "mount A and B");
    const auto copy0 = copyMedia(0), copy1 = copyMedia(1);
    eject(0); eject(1);
    check(loadImage(pathB, 0) && loadImage(pathA, 1), "swap A and B");
    check(restoreMedia(0, *copy0) && restoreMedia(1, *copy1)
          && drive_[0].path == pathA && dk.path == pathB, "restore across an A/B swap");
    eject(0); eject(1);

    // Un retour arrière SANS écriture invitée ne réécrit pas le fichier : un .msa aux
    // pistes stockées non compressées (légal) ressortait recompressé par encodeMsa.
    {
        const std::string pathM = (dir / "m.msa").string();
        std::vector<uint8_t> msa = {0x0E, 0x0F, 0, 9, 0, 1, 0, 0, 0, 79};
        for (std::size_t t = 0; t < 160; ++t) {               // 80 pistes × 2 faces, en clair
            msa.push_back(uint8_t(4608 >> 8)); msa.push_back(uint8_t(4608 & 0xFF));
            msa.insert(msa.end(), imageA.begin() + std::ptrdiff_t(t * 4608),
                       imageA.begin() + std::ptrdiff_t((t + 1) * 4608));
        }
        writeFile(pathM, msa);
        check(loadImage(pathM, 1), "mount uncompressed .msa");
        const auto copyM = copyMedia(1);
        eject(1);
        check(restoreMedia(1, *copyM) && dk.image == imageA, "restore .msa after an eject");
        check(readFile(pathM) == msa, ".msa file untouched without a guest write");
        // Une écriture annulée, elle, revient bien dans le fichier.
        for (int i = 0; i < 512; ++i) dk.image[off + i] = 0xEE;
        writeBack(dk, off, 512u);
        check(restoreMedia(1, *copyM) && dk.image == imageA, "restore .msa after a write");
        std::vector<uint8_t> back;
        {
            std::ifstream f(neost::u8::path(pathM), std::ios::binary);
            back.assign(std::istreambuf_iterator<char>(f), {});
        }
        std::vector<uint8_t> decoded;
        check(diskimg::decodeContainer(back, decoded) && decoded == imageA,
              ".msa file restored after a write");
    }

    // Formatage 720 → 800 Ko, piste zéro en dernier, secteurs en ordre inverse.
    for (const char* name : {"a.st", "m.msa", "d.dim"}) {
        const auto path = (dir / name).string();
        if (hasExtension(path, ".dim")) {
            std::vector<uint8_t> file(32);
            file[0] = file[1] = 0x42;
            file[6] = 1; file[8] = 9; file[12] = 79;
            file.insert(file.end(), imageA.begin(), imageA.end());
            writeFile(path, file);
        }
        if (!loadImage(path, 1)) { check(false, "mount before format"); continue; }
        const auto before = copyMedia(1);
        // Reprendre deux fois le même instantané, d'abord en RAM seule,
        // puis avec recopie. La seconde reprise doit aussi restaurer le fichier.
        dk.image[off] ^= 1;
        writeBack(dk, off, 512);
        const auto modified = readFile(path);
        hostWriteBack_ = false;
        check(restoreMedia(1, *before) && dk.image == imageA && readFile(path) == modified && hasUnsavedTracks(1),
              "memory-only rewind keeps the host file");
        hostWriteBack_ = true;
        check(restoreMedia(1, *before) && dk.host->image == imageA && readFile(path) != modified && !hasUnsavedTracks(1),
              "same-generation rewind restores the host file");
        const auto original = readFile(path);
        // Comme libretro : passer de la mémoire seule à la recopie complète.
        // Un autre programme a modifié la copie privée entre-temps.
        auto other = original;
        other.back() ^= 1;
        hostWriteBack_ = false;
        dk.image[off] ^= 1;
        writeBack(dk, off, 512);
        hostWriteBack_ = true;
        writeFile(path, other);
        persistDisk(1);
        check(hasUnsavedTracks(1) && readFile(path) == other, "explicit flush preserves external edit");
        writeFile(path, original);
        check(restoreMedia(1, *before) && !hasUnsavedTracks(1), "undo deferred write");

        // Un remontage ne doit pas adopter un fichier différent comme référence.
        // Modifier un secteur logique sans casser la compression de la MSA.
        auto replacement = imageB;
        if (hasExtension(path, ".msa")) {
            check(encodeMsa(imageB, 9, 2, replacement), "encode replacement");
        } else if (hasExtension(path, ".dim")) {
            replacement.insert(replacement.begin(), original.begin(), original.begin() + 32);
        }
        eject(1);
        writeFile(path, replacement);
        check(!restoreMedia(1, *before) && !dk.present() && readFile(path) == replacement,
              "rewind refuses new disk at old path");
        writeFile(path, original);
        if (!restoreMedia(1, *before)) { check(false, "remount original disk"); continue; }
        for (int i = 159; i >= 0; --i) {
            auto& secs = dk.stOverride[i].secs;
            for (int r = 10; r >= 1; --r) {
                secs.emplace_back();
                auto& sec = secs.back();
                sec.tr = uint8_t(i / 2);
                sec.hd = uint8_t(i % 2);
                sec.sr = uint8_t(r);
                sec.data.assign(512, uint8_t(i + r));
            }
            if (i) tryReformat(dk);
        }
        // Formatage partiel : le catalogue doit voir le nouveau secteur de
        // boot et suivre son BPB, sans récupérer un ancien secteur masqué.
        auto last = dk.stOverride.extract(159);
        auto& boot = dk.stOverride[0].secs.back().data;
        boot[0x18] = 10; boot[0x19] = 0;
        boot[0x1A] = 2;  boot[0x1B] = 0;
        uint8_t sector[512]{};
        check(readLogicalSector(1, 0, sector) && sector[0] == 1, "catalog reads rewritten boot");
        check(readLogicalSector(1, 9, sector) && sector[0] == 10, "catalog follows rewritten BPB");
        dk.stOverride[0].secs.back().dataCrcOk = false;
        check(!readLogicalSector(1, 0, sector), "bad override cannot expose old boot");
        dk.stOverride[0].secs.back().dataCrcOk = true;
        dk.stOverride.insert(std::move(last));
        dk.stOverride[0].secs.front().sr = 9;
        tryReformat(dk);
        check(hasUnsavedTracks(1) && readFile(path) == original, "duplicate sector blocks resize");
        dk.stOverride[0].secs.front().sr = 10;
        touchMedia(dk);
        const auto pendingFormat = copyMedia(1);
        // Le fichier change sous nos pieds. Même un second formatage à la
        // taille initiale doit rester en attente, sans écriture partielle.
        auto changed = original;
        changed[hasExtension(path, ".dim") ? 31 : changed.size() - 1] ^= 1;
        writeFile(path, changed);
        tryReformat(dk);
        check(dk.spt == 10 && hasUnsavedTracks(1) && readFile(path) == changed,
              "format preserves externally changed file");
        dk.stOverride = pendingFormat->stOverride;
        for (auto& entry : dk.stOverride) {
            auto& secs = entry.second.secs;
            secs.erase(secs.begin());
        }
        tryReformat(dk);
        check(dk.spt == 9 && dk.stOverride.empty() && dk.image != dk.host->image &&
              hasUnsavedTracks(1) && readFile(path) == changed, "same-size format still pending");
        // La copie locale doit restituer l'alerte même à taille identique.
        const auto unsaved = copyMedia(1);
        hostWriteBack_ = false;
        check(restoreMedia(1, *before) && !hasUnsavedTracks(1), "undo pending format");
        check(restoreMedia(1, *unsaved) && hasUnsavedTracks(1), "redo pending format");
        hostWriteBack_ = true;
        writeBack(dk, off, 512);
        check(hasUnsavedTracks(1) && readFile(path) == changed, "sector retry preserves external file");
        writeFile(path, original);
        writeBack(dk, off, 512);
        check(!hasUnsavedTracks(1) && dk.host->image == dk.image, "retry persists complete format");
        // restoreMedia relit le fichier et vérifie aussi la recopie hors du secteur demandé.
        check(restoreMedia(1, *pendingFormat), "restore tracks after conflict");
        hostWriteBack_ = false;
        tryReformat(dk);
        check(dk.spt == 10 && dk.image.size() == 819200 && readFile(path) == original,
              "disk-ro reformats in memory only");
        // La taille en RAM convient à cet état autonome, celle du fichier
        // hôte ne convient pas. La reprise ne doit pas valider le formatage.
        std::vector<uint8_t> blob;
        { auto ar = StateArchive::saver(blob); writeMedia(ar, 1); }
        auto ar = StateArchive::loader(blob.data(), blob.size());
        const auto foreign = readMediaCopy(ar);
        hostWriteBack_ = true;
        check(foreign && !restoreMedia(1, *foreign) && readFile(path) == original &&
              hasUnsavedTracks(1), "foreign state cannot commit memory-only resize");
        check(restoreMedia(1, *before), "rewind memory-only format");
        check(restoreMedia(1, *pendingFormat), "restore tracks before format");
        tryReformat(dk);
        check(!hasUnsavedTracks(1) && dk.spt == 10 && dk.image.size() == 819200 &&
              dk.image.front() == 1 && dk.image.back() == 169, "complete format persisted in ID order");
        const auto after = copyMedia(1);
        check(restoreMedia(1, *before) && dk.image == imageA, "rewind across format");
        check(restoreMedia(1, *after), "redo format");
        eject(1);
        check(loadImage(path, 1) && dk.spt == 10 && dk.image == after->image, "remount formatted disk");
        eject(1);
    }

    eject(1);
    hostWriteBack_ = savedWriteBack;
    fs::remove_all(dir, ec);
    neost::log::err("[media-selftest] %s\n", fail ? "FAIL" : "OK");
    return fail == 0;
}
