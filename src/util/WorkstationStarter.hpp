// =============================================================================
//  WorkstationStarter.hpp — installer un bureau NeoST Workstation sans terminal.
//
//  Les paquets de bureau livrent `workstation/starter.ini` et `starter.lzma`, fabriqués
//  par tools/build_workstation_starter.py : les images IDE d'Ocean et de Graphite bout
//  à bout dans un seul flux LZMA « alone », l'index donnant position, taille et CRC-32
//  de chacune. Le bureau en tire le profil choisi dans le dossier de données de
//  l'utilisateur (à côté de neost.cfg, cf. ConfigPath) : il survit à la mise à jour de
//  NeoST, qui ne touche que le paquet.
//
//  Deux règles : jamais d'écrasement (une destination existante est refusée), et jamais
//  de profil à moitié écrit pris pour valide (tout s'écrit dans un dossier voisin
//  « .neost-install-… », renommé en dernier).
//
//  Logique pure (sans ImGui), testée par neost-selftest.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace neost::wsstarter {

struct Image {
    std::string theme;           // « ocean », « graphite »
    std::string resolution;      // « 1440x900 »
    std::string mintSha256, fvdiSha256;
    uint64_t offset = 0, size = 0;
    uint32_t crc32 = 0;
};

struct Index {
    std::string archive;         // nom du flux LZMA, dans le même dossier que l'index
    uint64_t archiveSize = 0;
    std::vector<Image> images;
    const Image* find(const std::string& theme) const;
};

// Lit `starter.ini`. Faux si le fichier manque ou ne suit pas le format 1.
bool readIndex(const std::string& iniPath, Index& out, std::string* err = nullptr);

// Octets [from, from + n) du flux décompressé d'un fichier LZMA « alone » (en-tête de
// 13 octets : propriétés puis taille, éventuellement inconnue). Décodage en flux : le
// dictionnaire et `n` octets en mémoire, jamais le flux entier.
bool lzmaAloneRange(const std::string& path, uint64_t from, uint64_t n, std::vector<uint8_t>& out,
                    std::string* err = nullptr);

// Installe le thème `theme` du disque de départ rangé dans `starterDir` vers `destination`,
// qui ne doit pas exister : workstation.img, copie de `rom` (EmuTOS 512 Ko US), manifeste
// workstation.ini, README.txt et dossier Shared. `err` dit pourquoi en cas d'échec, en anglais.
bool install(const std::string& starterDir, const std::string& theme, const std::string& rom,
             const std::string& destination, std::string* err = nullptr);

}  // namespace neost::wsstarter
