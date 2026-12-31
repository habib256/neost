// =============================================================================
//  ArchiveDisks.hpp — Les disquettes d'une archive (.zip, .7z, .gz), extraites une fois.
//
//  Les collections de jeux ST circulent zippées (TOSEC, sites de la scène), parfois en
//  .st.gz ou en .7z. Le lecteur de disquette du cœur ne lit qu'un fichier image, qu'il
//  RÉÉCRIT quand le ST écrit (sauvegardes, scores) : on ne monte donc pas l'archive
//  elle-même, mais ses images, extraites dans un dossier propre à l'archive. Un fichier
//  déjà extrait n'est jamais réécrit : ce que le jeu a écrit survit d'une session à
//  l'autre, et l'archive d'origine n'est jamais modifiée.
//
//  Couche fichiers au-dessus d'util/Archive (qui ne fait que lire en mémoire). Servie
//  aux frontends qui montent par chemin (GUI de bureau, borne). Le cœur libretro garde
//  sa propre politique (listes .m3u, jeux GEMDOS zippés : docs/LIBRETRO.md).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "util/Archive.hpp"

namespace neost::archive {

// Dates d'un arbre extrait pour GEMDOS : celles de l'archive, pas celles de l'extraction.
// Fsfirst et Fdatime les montrent à l'Atari, et GEMDOS les copie en RAM : la date du jour
// donnait deux mémoires différentes à deux joueurs en réseau, ou à deux sessions.
class UnpackedDates {
public:
    // Fichier que cette extraction vient d'écrire : daté tout de suite.
    void file(const std::filesystem::path& path, const Member& m);
    // Dossier de l'archive, avec sa date ; appliquée par folders().
    void folder(const std::filesystem::path& path, const Member& m);
    // Une fois l'arbre complet : y créer un fichier change la date de son dossier. Un dossier
    // sans date dans l'archive prend celle de son contenu le plus récent. `root` compris.
    void folders(const std::filesystem::path& root) const;

private:
    std::map<std::filesystem::path, uint32_t> files_, folders_;   // date << 16 | heure, comparables
};

// Métadonnées macOS qui peuvent porter le nom d'un disque ou d'une liste.
bool isMacMetadata(const std::filesystem::path& rel);

// Une archive, à son extension : .zip, .7z, .gz (casse indifférente).
bool isArchiveName(const std::string& path);
bool isZipArchiveName(const std::string& path);

// Une archive qui vaut la peine d'être proposée dans une ludothèque sans l'ouvrir :
// tout .zip et tout .7z, mais un .gz seulement s'il emballe une image (« jeu.st.gz ») —
// un .tar.gz ou un journal compressé n'est pas une disquette.
bool isFloppyArchiveName(const std::string& path);

// Dossier de cette archive déjà extraite sous cacheRoot ; vide en l'absence de
// copie. Une archive dont le groupe (nom, taille) est absent n'est pas ouverte.
std::string cachedUnpackDir(const std::string& archive, const std::string& cacheRoot);

// Extrait sous cacheRoot/v2/<nom>/<taille>/<empreinte>/ et rend les chemins triés.
// Garde les images déjà présentes et leurs écritures. Faux si l'archive est
// illisible ou sans disquette ; `err` dit pourquoi, en anglais.
bool unpackFloppies(const std::string& archive, const std::string& cacheRoot,
                    std::vector<std::string>& disks, std::string* err = nullptr);

// Même priorité aux disquettes. Pour un ZIP sans disquette qui contient un
// PRG ou un TOS, extrait aussi ses données et rend le dossier à monter en GEMDOS.
bool unpackMedia(const std::string& archive, const std::string& cacheRoot,
                 std::vector<std::string>& disks, std::string& gemdosDir, std::string* err = nullptr);

// Choix explicite du montage GEMDOS. Les membres restent des fichiers du disque
// dur invité, même quand leur nom désigne une image disquette.
bool unpackGemdosZip(const std::string& archive, const std::string& cacheRoot,
                     std::string& gemdosDir, std::string* err = nullptr);

// Les images déjà extraites sous `dir`, triées comme unpackFloppies, sans relire
// l'archive. Vide si le dossier n'existe pas.
std::vector<std::string> unpackedFloppies(const std::string& dir);

}  // namespace neost::archive
