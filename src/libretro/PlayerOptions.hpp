// =============================================================================
//  PlayerOptions.hpp — Options du cœur libretro ajoutées pour le joueur : image (aspect,
//  messages), son (volumes YM et DMA, séparation stéréo), système (norme vidéo),
//  disquettes (démarrage accéléré, lecteur B, protection, écritures gardées ou jetées).
//
//  Chaque option est réellement branchée (neost_libretro.cpp) ; les clés et valeurs ne
//  changent pas avec la langue, les libellés sont en anglais et en français. Les
//  messages à l'écran passent par L() : en français quand RetroArch l'est.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <string>
#include <vector>

#include "libretro/Aspect.hpp"
#include "libretro/libretro.h"

namespace neost::lr {

struct PlayerOptions {
    AspectMode aspect = AspectMode::Monitor;
    float crtWidth = 1.0f;
    bool  osdAll = true;            // faux : seulement avertissements et erreurs à l'écran
    float ymGain = 1.0f, dmaGain = 1.0f;
    float stereo = 1.0f;            // séparation : 1 = stéréo intacte, 0 = mono
    enum class VideoStd { Auto, Pal, Ntsc } videoStd = VideoStd::Auto;
    bool  fastBoot = true;
    int   fastSpeed = 8;                    // trames de l'Atari par trame de l'hôte, démarrage et chargement
    enum class DriveB { Empty, Off, Next } driveB = DriveB::Empty;
    bool autoInsertB = false;
    bool  writeProtect = false;
    bool  writeProtectDrive[2] = {false, false};
    bool  discardWrites = false;
};

extern PlayerOptions g_player;

using OptionGetter = std::string (*)(const char* key, const char* dflt);

// Ajoute les définitions (anglais ou français) avant le terminateur.
void appendPlayerOptions(std::vector<retro_core_option_v2_definition>& defs, bool fr);
// Relit les options. Rend vrai si l'aspect a changé (géométrie à réannoncer).
bool readPlayerOptions(OptionGetter get);

// Langue des messages à l'écran.
void setFrench(bool on);
bool french();
inline std::string L(const char* en, const char* fr) { return french() ? fr : en; }

// Un message de ce niveau va-t-il à l'écran ? (le journal le reçoit toujours)
bool osdAllows(retro_log_level lvl);

// Séparation stéréo sur la sortie entrelacée : L' = L·(1+s)/2 + R·(1−s)/2.
void applyStereoSeparation(float* st, int frames, float separation);

}  // namespace neost::lr
