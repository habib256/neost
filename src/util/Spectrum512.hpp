// =============================================================================
//  Spectrum512.hpp — Convertir une image RVB en Spectrum 512 (48 couleurs par ligne).
//
//  Le format : 320 × 199 pixels utiles, quatre plans de bits, et trois palettes de
//  seize couleurs par ligne que l'afficheur recharge pendant le balayage. Chaque
//  pixel ne voit que seize des 48 couleurs de sa ligne : la couleur d'index c vient
//  de la palette 0, 1 ou 2 selon la position x du pixel. La règle par défaut est
//  celle du format .SPU, reprise par tous les décodeurs et vérifiée au pixel sur les
//  images réelles dans NeoST (tools/run_spec512_truth.py) [C] : la couleur c change
//  au pixel x1 = 10c + 1 (c pair) ou 10c − 5 (c impair), puis à x1 + 160.
//  Un afficheur qui recharge les registres à d'autres instants fournit sa propre
//  table (SlotTable) ; une entrée −1 interdit un index à une position donnée.
//
//  Conversion, ligne par ligne :
//   1. chaque pixel (avec la moitié de l'erreur reçue de la ligne précédente) est
//      remplacé par les sommets du tétraèdre de la grille des 512 teintes qui le
//      contient, pondérés : ce sont les teintes que la diffusion devra mélanger ;
//   2. k-moyennes pondérées sur ces sommets, sous la contrainte de position, avec
//      plus de poids aux aplats qu'aux détails (une erreur s'y voit davantage) ;
//   3. continuité : un registre garde la couleur de la ligne précédente tant que
//      la changer gagne peu (pas de rayures, palettes plus faciles à stocker) ;
//   4. diffusion d'erreur serpentine (Floyd et Steinberg) réglable, freinée sur la
//      teinte pour ne pas semer de points colorés sur les gris.
//  Tout le calcul est entier : même entrée, même sortie, quel que soit le
//  compilateur (le disque de la démo en dépend).
//
//  .SPU : 32 000 octets de plans (200 lignes, la première vide) suivis de
//  199 × 48 mots de palette gros-boutistes, soit 51 104 octets.
//
//  Logique pure, sans GUI ni cœur. Testée par neost-selftest (tests/spectrum512_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace neost::spectrum512 {

constexpr int kWidth = 320;
constexpr int kHeight = 199;               // lignes illustrées (la ligne 0 du bitmap reste vide)
constexpr std::size_t kSpuSize = 51104;

// Registre (0 à 47) qui colore l'index c au pixel x, ou −1 si l'index y est interdit.
struct SlotTable {
    std::array<std::array<int8_t, 16>, kWidth> slot{};
};

// La règle du format .SPU, pour un pixel et un index.
int formatSlot(int x, int c);
SlotTable formatTable();

struct Picture {
    std::array<uint16_t, 16000> bitmap{};          // 200 lignes × 80 mots entrelacés, ligne 0 vide
    std::array<uint16_t, kHeight * 48> palette{};  // mots ST $0RGB, trois palettes par ligne
};

struct Options {
    int dither = 100;      // intensité de la diffusion d'erreur, en % (0 : aucune)
    // Fidélité de teinte pixel par pixel pendant la diffusion, en % : évite les
    // points colorés sur les gris et les aplats (0 : diffusion libre).
    int calm = 50;
    // Priorité aux aplats et dégradés pour le choix des couleurs, en % (0 : aucune).
    int flat = 400;
    int effort = 100;      // essais de k-moyennes par ligne, en % de la valeur par défaut
    // Continuité : gain minimal, en écart de ligne, pour changer la couleur d'un
    // registre d'une ligne à la suivante (0 : aucune contrainte). Plus haut : moins
    // de rayures et de changements de palette à stocker, un peu moins de fidélité.
    // Unité : un pixel décalé d'un niveau 8 bits sur les trois composantes.
    int keep = 800;
};

// rgb : kWidth × kHeight × 3 octets, ligne par ligne. Les index 0, 16 et 32
// restent noirs (couleur de bordure).
Picture convert(const uint8_t* rgb, const SlotTable& table, const Options& options = {});

int pixelIndex(const Picture& picture, int x, int y);   // y de 0 à 198 (ligne illustrée)
// Image affichée : kWidth × kHeight × 3 octets, niveaux ST 0..7 étendus à 0..255.
void render(const Picture& picture, const SlotTable& table, uint8_t* rgb);
uint8_t levelToByte(int level);

std::vector<uint8_t> encodeSpu(const Picture& picture);
bool decodeSpu(const uint8_t* data, std::size_t size, Picture& picture);

}  // namespace neost::spectrum512
