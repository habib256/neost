// =============================================================================
//  CdImage.hpp — Disque compact vu par le lecteur : pistes, sessions et secteurs.
//
//  Deux formats d'image, ouverts en lecture seule :
//    - `.iso` : une piste de données en mode 1, blocs de 2 048 octets ;
//    - `.cue` (+ fichiers `.bin`/`.wav`) : feuille CDRWIN, pistes AUDIO, MODE1/2048,
//      MODE1/2352, MODE2/2336, MODE2/2352, INDEX, PREGAP/POSTGAP, FLAGS, CATALOG, ISRC et
//      sessions (« REM SESSION nn »).
//  L'image est la configuration de l'hôte : rien ici n'est dans l'état de la machine.
//
//  Adresses : LBA du disque ([B] SCSI-2 X3T9.2/375D rév. 10L § 14.1.1, table 236 : le LBA 0
//  est le bloc MSF 00:02:00 ; la piste de pré-gap de 150 blocs n'est pas adressable).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

class CdImage {
public:
    static constexpr uint32_t kUser = 2048;          // données utilisateur du mode 1
    static constexpr uint32_t kRaw = 2352;           // secteur entier (audio : 588 paires)
    static constexpr uint32_t kFramesPerSector = 588;

    enum class Mode : uint8_t { Audio = 0, Mode1 = 1, Mode2 = 2 };

    struct Track {
        uint8_t number = 1;
        uint8_t session = 1;
        Mode mode = Mode::Mode1;
        // Champ de contrôle du sous-canal Q ([B] SCSI-2 § 14.2.10.1, table 256) : bit 0
        // pré-accentuation, bit 1 copie permise, bit 2 données, bit 3 quatre voies.
        uint8_t control = 0x04;
        uint32_t region = 0;      // premier LBA de la piste (pré-gap, index 0, compris)
        uint32_t start = 0;       // LBA de l'index 1 (adresse de la table des matières)
        uint32_t end = 0;         // premier LBA après la piste (post-gap compris)
        std::vector<uint32_t> indexes;   // LBA des index 2, 3… (l'index 1 est `start`)
        // Stockage : secteurs [fileLba, fileLba + fileSectors) lus dans `file` à partir de
        // `fileOffset`, `sectorSize` octets chacun ; hors de cet intervalle (PREGAP, POSTGAP),
        // le secteur est absent du fichier : silence ou zéros.
        int file = -1;
        uint64_t fileOffset = 0;
        uint32_t fileLba = 0, fileSectors = 0;
        uint16_t sectorSize = kUser;
        bool bigEndianAudio = false;              // FILE … MOTOROLA
        std::string isrc;                         // 12 caractères, vide si absent
    };
    struct Session {
        uint8_t number = 1;
        uint8_t firstTrack = 0, lastTrack = 0;    // indices dans tracks()
        uint32_t leadOut = 0;                     // LBA de la sortie (fin de la dernière piste)
    };

    CdImage() = default;
    ~CdImage();
    CdImage(const CdImage&) = delete;
    CdImage& operator=(const CdImage&) = delete;

    // Ouvre une image `.iso` ou `.cue` (choix par l'extension, casse ignorée). Faux : image
    // refusée, `error()` dit pourquoi, l'objet reste vide.
    bool open(const std::string& path);
    void close();
    void swap(CdImage& o) noexcept {
        files_.swap(o.files_); tracks_.swap(o.tracks_); sessions_.swap(o.sessions_);
        path_.swap(o.path_); error_.swap(o.error_); catalog_.swap(o.catalog_);
        std::swap(totalBytes_, o.totalBytes_);
    }
    bool isOpen() const { return !tracks_.empty(); }
    const std::string& error() const { return error_; }
    const std::string& path() const { return path_; }

    const std::vector<Track>& tracks() const { return tracks_; }
    const std::vector<Session>& sessions() const { return sessions_; }
    const std::string& catalog() const { return catalog_; }     // 13 chiffres, vide si absent
    // Fin du disque : sortie de la dernière session (READ CD-ROM CAPACITY rend leadOut − 1).
    uint32_t leadOut() const { return sessions_.empty() ? 0 : sessions_.back().leadOut; }
    // Octets des fichiers de l'image (identité du support dans un état).
    uint64_t totalBytes() const { return totalBytes_; }
    bool hasAudio() const;

    // Piste qui contient `lba` (pré-gap compris), ou nullptr hors des pistes (intervalle
    // entre deux sessions, au-delà de la sortie).
    const Track* trackAt(uint32_t lba) const;
    const Track* trackByNumber(unsigned number) const;
    // Numéro d'index de `lba` dans `t` : 0 dans le pré-gap, 1 à partir de `start`, puis 2…
    static uint8_t indexAt(const Track& t, uint32_t lba);

    // Lecture d'un secteur. `readUser` : les 2 048 octets de données d'un bloc de mode 1 ou
    // de mode 2 forme 1 ; faux hors d'une piste de données. `readRaw` : les 2 352 octets
    // du secteur (audio : PCM 16 bits petit-boutiste G/D ; données : synchro, en-tête,
    // données ; EDC/ECC à zéro si l'image ne les porte pas). Un secteur absent du fichier
    // (PREGAP, POSTGAP) rend des zéros. Faux : erreur de lecture de l'hôte (tampon à zéro).
    bool readUser(uint32_t lba, uint8_t* out2048);
    bool readRaw(uint32_t lba, uint8_t* out2352);
    // L'image porte-t-elle le secteur entier (EDC/ECC compris) de ce bloc de données ?
    bool rawStored(const Track& t) const { return t.sectorSize == kRaw; }

    // Conversion ([B] MMC X3T10/1048D rév. 10A, table 173 p. 132 : LBA 0 = 00:02:00).
    static void lbaToMsf(uint32_t lba, uint8_t* msf3);
    static void lengthToMsf(uint32_t n, uint8_t* msf3);       // durée, sans les 150 blocs

private:
    bool openIso(const std::string& path);
    bool openCue(const std::string& path);
    bool fail(const std::string& why);
    bool readFile(int file, uint64_t offset, uint8_t* out, uint32_t n);

    struct File { FILE* fp = nullptr; std::string path; uint64_t size = 0; uint64_t dataOffset = 0; };
    std::vector<File> files_;
    std::vector<Track> tracks_;
    std::vector<Session> sessions_;
    std::string path_, error_, catalog_;
    uint64_t totalBytes_ = 0;
};
