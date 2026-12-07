// =============================================================================
//  MediaPages.hpp — pages « supports » de la fenêtre Configuration :
//  Disquettes, Cartouche, Disque dur, Réseau.
//
//  Extraites de main.cpp (qui frôlait les 5000 lignes). Elles s'y prêtaient sans
//  rien réécrire, parce qu'elles respectaient déjà la discipline de la fenêtre
//  Configuration : une page ne FAIT rien, elle lit un état et pose des requêtes
//  que la boucle principale consomme en fin de trame. Leur seule dépendance au
//  reste de main.cpp était les deux tampons de saisie ci-dessous, partagés avec
//  le sous-menu Profils qui les resynchronise.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include "core/MachineType.hpp"
#include "io/CompDisks.hpp"
#include <cstdint>
#include <optional>
#include <string>

struct ConfigUi;
class Machine;

struct FloppyCompatibility {
    const char* filename;
    std::size_t size;
    uint32_t crc;
    const char* title;
    std::optional<MachineType> problemMachine;  // vide : le constat porte sur la RAM
    uint16_t problemTos;                       // 0 : aucune condition TOS
    int problemCountry;                        // -1 : tous les pays
    std::size_t minimumRam;                    // 0 : aucune condition RAM
    const char* symptom;
    uint32_t faultAddress;
    uint32_t faultPc;
    std::optional<MachineType> testedMachine;
    const char* testedRam;
    const char* testedRomFile;
    uint16_t testedTos;
    int testedCountry;
    const char* testedDescription;              // nul pour un constat sans profil de repli
    const char* verifiedUntil;
    bool problemEmuTos = false;
    bool testedMono = false;  // en couleur, proposer le moniteur du profil testé
};

const FloppyCompatibility* findFloppyCompatibility(const std::string& path);
bool floppyProfileAffected(const FloppyCompatibility& profile, const Machine& machine);
std::string floppyProfileRom(const FloppyCompatibility& profile, const std::string& romsDir);
bool drawFloppyCompatibility(const FloppyCompatibility& profile, const std::string& romsDir,
                             bool allowRestart);

void drawFloppyPage(const std::string& disksDir,
                    const std::string& mountedA, const std::string& mountedB,
                    std::string& reqMountA, std::string& reqMountB,
                    bool& reqEjectA, bool& reqEjectB,
                    const neost::CompDiskCatalog* catalog = nullptr,
                    // Dossier où les archives sont extraites (archiveCacheRoot) ; vide :
                    // les archives ne sont pas listées.
                    const std::string& archiveCache = std::string(),
                    ConfigUi* ui = nullptr);

void drawCartPage(const std::string& cartsDir, const std::string& mounted,
                  std::string& reqMount, bool& reqEject);

// Lettres effectives du bureau, regroupées en plages contiguës.
std::string hardDiskDriveLetters(uint32_t mask);

void drawHardDiskPage(ConfigUi& ui);
void drawNetworkPage(bool modemOn, bool etherOn,
                     bool netusbeeOn, bool cartMounted,
                     bool natOn, bool natAvail,
                     int& reqModem, int& reqEther, int& reqNetUsbee, int& reqNat, ConfigUi& ui);
