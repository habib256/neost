// =============================================================================
//  FirmwareCatalog — les images de ROM que NeoST sait reconnaître.
//
//  [D] Sommes des TOS : MAME, atarist.cpp (système par système), extern/mame @ ce391499d37d. Un TOS absent d'ici n'est pas
//  mauvais pour autant : MAME ne les a pas tous. Une taille fausse, elle, trahit une image abîmée.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/MachineType.hpp"
#include "core/TosChoice.hpp"

namespace neost {

struct KnownTos { uint32_t crc; const char* version; const char* country; int kib; };
const KnownTos* knownTos(uint32_t crc);

// Taille attendue d'un TOS d'après sa version : 192 Ko jusqu'à 1.04, 256 Ko de 1.06 à 2.06, 512 Ko au-delà.
std::size_t expectedTosSize(uint16_t version);
const char* tosCountryName(int country);             // os_conf >> 1

enum class RomVerdict { Known, Unlisted, WrongSize, Unreadable };
struct RomImage {
    std::string name, path;
    TosInfo     tos;
    uint32_t    crc = 0;
    RomVerdict  verdict = RomVerdict::Unreadable;
    const KnownTos* known = nullptr;
};
RomImage              inspectRom(const std::string& path);
std::vector<RomImage> scanRoms(const std::string& dir);          // triées : version, pays, nom
std::string           romLabel(const RomImage& r);               // « TOS 1.62 France », « EmuTOS 256 KB UK »
std::string           romMachines(const TosInfo& t);             // « ST, Mega ST »

// Modèles qui font tourner ce TOS (tosRunsMachine), dans l'ordre ST, STE, Mega STE, TT, Falcon.
std::vector<MachineType> machinesForTos(const TosInfo& t);

// Image TOS déposée sur la fenêtre du bureau : la ranger dans le dossier roms/ de l'utilisateur
// (`userRomsDir`, jamais le paquet ni le dépôt). Refus d'une image abîmée ou illisible ; rien à
// copier si une image de même somme et de même taille est déjà dans `present` (cible : elle) ;
// sinon copie sous son nom, extension .img (celle que scanRoms lit), suffixée « -2 », « -3 »…
// si ce nom est pris dans le dossier par une autre image.
struct RomInstall {
    bool ok = false;          // l'image est un TOS utilisable
    bool copy = false;        // à copier vers `target`
    std::string target;       // chemin de l'image à utiliser
    std::string why;          // refus, en anglais (interface)
};
RomInstall planRomInstall(const RomImage& dropped, const std::vector<RomImage>& present, const std::string& userRomsDir);

}  // namespace neost
