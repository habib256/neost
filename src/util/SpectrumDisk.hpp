// Disquette AUTO d'affichage Spectrum 512 — projet NeoST.
#pragma once

#include "Spectrum512.hpp"

namespace neost::spectrum512 {

// Image .ST FAT12 de 720 Kio. Le programme AUTO affiche l'image en basse
// résolution couleur sur ST/STE à 50 Hz, jusqu'au redémarrage de la machine.
std::vector<uint8_t> makeDisk(const Picture& picture);

}  // namespace neost::spectrum512
