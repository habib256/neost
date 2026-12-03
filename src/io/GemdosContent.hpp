// =============================================================================
//  GemdosContent.hpp — empreinte du CONTENU des fichiers hôtes ouverts par l'invité.
//
//  Un état nomme ses fichiers ouverts par chemin, taille et date. La date ne suffit pas :
//  GEMDOS garde celle de l'entrée pendant les Fwrite (cf. GemdosHd::gemWrite), si bien qu'un
//  fichier réécrit à taille égale gardait la même, et l'état se reprenait sur un autre
//  contenu. L'état porte donc aussi une empreinte du contenu.
//
//  COÛT. L'état se sauve à chaque trame (anticipation, retour arrière) : le fichier n'est lu
//  en entier qu'une fois, à sa première sauvegarde. Ensuite l'empreinte, somme d'empreintes
//  de blocs de 4 Kio, suit les Fwrite : seuls les blocs touchés sont relus, à la sauvegarde
//  suivante. Les métadonnées de l'hôte (taille, date, date de changement, numéro d'inode)
//  disent si autre chose que l'invité a touché au fichier : il est alors relu en entier.
//
//  SESSION. Le contenu des fichiers ne remonte pas dans le temps. Un état dont l'empreinte
//  n'est plus celle du fichier n'est repris que si CETTE session y est passée (une sauvegarde
//  ou une reprise l'y a vue), donc si ce sont les écritures de l'invité qui l'en ont éloigné.
//  Les contenus vus sont oubliés dès que le fichier change hors de l'invité.
//
//  Hors de l'état : ni le suivi ni l'historique ne se sauvent.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <deque>
#include <map>
#include <string>
#include <unordered_set>
#include <vector>

class GemdosContent {
public:
    // Bornes : au-delà, le fichier le moins récemment consulté, ou le plus ancien contenu vu,
    // est oublié. Un état qui en dépend est alors refusé, jamais accepté à tort. 16 384
    // contenus : cinq minutes et demie d'écritures à chaque trame, à 50 Hz.
    static constexpr std::size_t kMaxFiles = 256, kMaxContents = 16384;

    // Empreinte du contenu actuel de `path`, ouvert en lecture par `fp` (position inchangée).
    bool hash(const std::string& path, std::FILE* fp, uint64_t& out);
    // La session est passée par ce contenu / y est-elle passée ?
    void saw(const std::string& path, uint64_t hash);
    bool seen(const std::string& path, uint64_t hash) const;
    // Vrai la première fois seulement, pour un journal par fichier et non par trame.
    bool firstNotice(const std::string& path);

    // --- Changements faits par l'invité ---------------------------------------
    bool tracked(const std::string& path) const { return files_.find(path) != files_.end(); }
    void wrote(const std::string& path, int64_t offset, int64_t length);
    void replaced(const std::string& path);      // recréé, détruit : contenu à relire
    void replacedAll();                          // dossier renommé
    void clear() { files_.clear(); }

    // Encadre une opération de l'invité sur un fichier suivi : les métadonnées qu'elle change
    // ne passent pas pour un changement venu d'ailleurs. Sans effet sur un autre fichier.
    class GuestEdit {
    public:
        GuestEdit(GemdosContent& owner, const std::string& path);
        ~GuestEdit();
        GuestEdit(const GuestEdit&) = delete;
        GuestEdit& operator=(const GuestEdit&) = delete;
    private:
        GemdosContent& owner_;
        std::string path_;                       // vide : fichier pas suivi, ou déjà changé
    };

    // Octets relus depuis la création (mesure du coût par les tests).
    uint64_t bytesRead() const { return bytesRead_; }

private:
    struct Meta {
        bool ok = false;
        uint64_t dev = 0, ino = 0;
        int64_t size = 0, mtime = 0, ctime = 0;
        bool operator==(const Meta& o) const {
            return ok && o.ok && dev == o.dev && ino == o.ino && size == o.size && mtime == o.mtime && ctime == o.ctime;
        }
    };
    struct File {
        bool known = false;                      // blocks et meta décrivent le fichier
        Meta meta;
        int64_t size = 0;                        // attendue, écritures de l'invité comprises
        std::vector<uint64_t> blocks;
        std::vector<uint8_t> dirty;              // blocs écrits par l'invité, à relire
        bool anyDirty = false;
        uint64_t sum = 0;
        std::unordered_set<uint64_t> seen;
        std::deque<uint64_t> order;              // seen, du plus ancien au plus récent
        uint64_t last = 0;                       // dernier contenu vu
        bool noticed = false;
        uint64_t used = 0;
    };
    static Meta metaOf(const std::string& path);
    File& file(const std::string& path);
    bool readAll(std::FILE* fp, const std::string& path, std::vector<uint64_t>& blocks, int64_t& size);

    std::map<std::string, File> files_;
    uint64_t clock_ = 0;
    uint64_t bytesRead_ = 0;
};
