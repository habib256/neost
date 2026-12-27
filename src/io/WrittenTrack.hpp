// =============================================================================
//  WrittenTrack.hpp — Relecture d'un flux WRITE TRACK comme le WD1772 le relira.
//
//  Commun aux images .ST (piste gardée en mémoire, Fdc::parseWrittenTrack) et STX
//  (StxImage::reinterpretSaveTrack, piste de l'overlay .wd1772). Sans dépendance au
//  reste de l'émulateur : neost-stx-test ne lie que StxImage.cpp et ce module.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>

namespace wdtrack {

// Un champ ID trouvé sur la piste relue, avec son champ données s'il en a un.
struct Sector {
    uint8_t tr = 0, hd = 0, sr = 0, sz = 2;
    int     idPos = 0;                  // position de l'IDAM ($FE) sur la piste relue
    int     dataPos = -1;               // position de la DAM ($FB ou $F8)
    uint16_t idCrc = 0;                 // deux octets de CRC relus après l'ID
    bool    idCrcOk = true;             // CRC d'ID juste
    bool    hasData = true;             // marque de données trouvée dans la fenêtre
    bool    dataCrcOk = true;           // CRC du champ données juste
    bool    deleted = false;            // marque $F8
    std::vector<uint8_t> data;          // 128 << (sz & 3) octets, même sans marque
};

// CRC16 CCITT du WD1772 (poly 0x1021, préchargé à 0xFFFF).
// [B] WD177X-00 p. 1-3 : G(x) = x^16 + x^12 + x^5 + 1, préchargé à un.
uint16_t crc16(const uint8_t* buf, int n);

// Registre de CRC après CHAQUE $F5 de WRITE TRACK : CRC de A1 A1 A1 depuis 0xFFFF, quel que
// soit le nombre de $F5. Les trois $F5 du format usuel donnent la même valeur que la somme
// octet par octet ; avec quatre ou plus, le CRC écrit se relit juste.
// [B] WD177X-00 p. 1-13 (« F5 : Write A1 in MFM, Preset CRC ») et p. 1-15 (« by receipt of F5
//     in MFM ») : le préchargement se répète à chaque $F5.
// [D] Valeur : Steem SSE 4.2.1 fdc.cpp, TWD1772Crc::Reset @ SVN r1514 (« the same no matter how
//     many address marks (Dragonflight) »). Le $FFFF de la fiche, pris à la lettre à chaque $F5,
//     rendrait faux le format à trois $F5 de la p. 1-18.
constexpr uint16_t kCrcAfterSync = 0xCDB4;

// Marques derrière trois A1. [A] rapporté : J. Louis-Guérin, « Atari Floppy Disk Copy Protection » rév. 1.4, p. 10 et
// 72 : le WD1772 prend $FC à $FF pour un ID (Z-Out écrit $FD) et $F8 à $FB pour des données. La fiche ne nomme que
// $FE, $FB et $F8 ([B] WD177X-00 p. 1-18). Le CRC couvre la marque lue. MAME (wd_fdc.cpp) masque aussi le bit 0 des données.
inline bool isIdMark(uint8_t mark)   { return (mark & 0xFC) == 0xFC; }
inline bool isDataMark(uint8_t mark) { return (mark & 0xFC) == 0xF8; }

// Flux WRITE TRACK brut (`raw`, `n` octets tels qu'écrits par le programme) →
// secteurs dans l'ordre angulaire. `trackLen` borne la piste relue (octets MFM d'un
// tour) : ce qui dépasse n'a pas trouvé de place avant l'index.
std::vector<Sector> parse(const uint8_t* raw, int n, int trackLen);
// Produit les octets qui figureraient dans READ TRACK après WRITE TRACK. Si
// demandé, décode les champs avec les marques de synchro encore disponibles.
std::vector<uint8_t> readback(const uint8_t* raw, int n, int trackLen,
                              std::vector<Sector>* fields = nullptr);
// Octets d'un READ TRACK existant (STT) : aucun code de commande WRITE TRACK.
std::vector<Sector> parseReadback(const uint8_t* raw, int length);

} // namespace wdtrack
