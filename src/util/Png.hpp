// =============================================================================
//  Png.hpp — Écrire une image PNG, sans bibliothèque externe.
//
//  Sert l'export de la carte de chaleur (fenêtre du débogueur et `neost-headless
//  --heatmap FICHIER.png`). Le dépôt embarque des DÉCODEURS (stb_image pour le PNG
//  et le deflate des .zip/.gz, le SDK LZMA pour le 7z) mais aucun encodeur : ce
//  module en est un, petit et autonome.
//
//  Format : [B] PNG Specification, 2e éd. (W3C Recommendation, 10 novembre 2003,
//  ISO/IEC 15948:2003) — signature § 5.2, IHDR § 11.2.2 (RVB 8 bits, type de
//  couleur 2, sans entrelacement), IDAT § 11.2.4, IEND § 11.2.5, CRC-32 de chaque
//  bloc § 5.5, filtres par ligne § 9.2 (choix adaptatif, heuristique de la somme
//  des valeurs absolues, § 12.8). Flux zlib : [B] RFC 1950 (en-tête CMF/FLG,
//  Adler-32). Compression : [B] RFC 1951 (deflate), blocs à codes de Huffman FIXES
//  (§ 3.2.6) et correspondances LZ77 cherchées par chaînes de hachage sur 3 octets,
//  fenêtre de 32 Ko ; repli sur des blocs « stockés » (§ 3.2.4) si la compression
//  ne gagne rien.
//
//  Logique pure, testée par neost-selftest (tests/png_logic.cpp : relecture par le
//  décodeur stb_image du dépôt, pixels exacts, structure et sommes de contrôle).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace neost::png {

// Pixels 0xAARRGGBB (ligne 0 = haut), l'ordre de HeatMapView et d'observe::writePpm ;
// l'alpha est ignoré (PNG RVB). Faux si la taille est nulle ou trop grande.
bool encode(const uint32_t* argb, int w, int h, std::vector<uint8_t>& out);
bool write(const char* path, const uint32_t* argb, int w, int h);

// Briques exposées pour les tests.
std::vector<uint8_t> deflate(const uint8_t* data, std::size_t n);   // flux deflate brut
uint32_t adler32(const uint8_t* p, std::size_t n);

// Vrai si le chemin se termine par « .png » (casse indifférente).
bool hasPngExtension(const char* path);

}  // namespace neost::png
