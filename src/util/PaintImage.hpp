// Import, cadrage et conversion d'images pour l'éditeur de dessin.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace neost::paint {

struct Image {
    int width = 0, height = 0;
    std::vector<uint8_t> rgb;  // triplets RVB 8 bits, de gauche à droite et de haut en bas
};

struct Indexed {
    int planes = 0;  // 4 : 320 × 200, 2 : 640 × 200, 1 : 640 × 400
    std::vector<uint8_t> pixels;       // un index par pixel, dans l'ordre de l'image
    std::array<uint16_t, 16> palette{}; // mots matériels, indexés comme les pixels
};

// PNG, JPEG ou BMP, jusqu'à 16 384 pixels par côté et 32 Mio de pixels.
// La transparence est composée sur noir. En cas d'échec, image reste intacte ;
// error est vidé en cas de succès.
bool loadImage(const std::vector<uint8_t>& bytes, Image& image, std::string& error);

// crop remplit le cadre ; sinon l'image entière tient dans le cadre à zoom 1,
// avec des bandes noires. Zoom 1..4. Pan -1 à 1 : gauche/haut à droite/bas
// sur la partie de l'image qui dépasse du cadre. Une entrée invalide donne {}.
Image resizeImage(const Image& image, int width, int height, bool crop,
                  float zoom, float panX, float panY);

// Ajuste au mode demandé si nécessaire (image entière, centrée).
// dither dose la diffusion d'erreur de 0 à 100 %. En mono, le registre 0
// détermine la polarité. Une entrée invalide donne {}.
Indexed quantize(const Image& image, int planes, bool ste, int dither);

// DEGAS PI1..3 non compressés (avec ou sans pied Elite) et NEO de taille écran
// (les modes moyen et haut sont lisibles par NEOshow).
// decodeAtari laisse image intacte en cas d'échec ; encodeAtari renvoie alors {}.
bool decodeAtari(const std::vector<uint8_t>& bytes, Indexed& image);
std::vector<uint8_t> encodeAtari(const Indexed& image, bool neo);

// Couleurs avec la convention STE du Shifter. Une entrée invalide donne {}.
Image renderIndexed(const Indexed& image);

}  // namespace neost::paint
