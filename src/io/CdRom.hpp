// =============================================================================
//  CdRom.hpp — Lecteur de CD-ROM (jeu de commandes MMC), commun à l'ATAPI et au SCSI.
//
//  Le lecteur reçoit un bloc de commande (paquet ATAPI de 12 octets ou CDB SCSI de 6, 10
//  ou 12 octets), l'exécute sur une image de disque (io/CdImage : `.iso`, ou `.cue` avec ses
//  pistes de données et audio, lecture seule) et rend un statut, une phase de données et un
//  sense. Le transport l'entoure :
//    - ATAPI : io/FalconIde (port IDE du Falcon030, commande PACKET A0h) ;
//    - SCSI  : io/Ncr5380 (bus SCSI du TT030 et du Falcon030, cible de type 5).
//  Les octets de la phase DATA IN se tirent un par un (dataIn) : une lecture de 64 Ki blocs
//  ne passe jamais par un tampon de 128 Mio, le bloc courant seul est lu dans l'image.
//
//  Lecture audio (PLAY AUDIO, PAUSE/RESUME, STOP) : la position avance avec le temps de la
//  machine, 75 secteurs par seconde, sans événement du Scheduler : elle se calcule à la date
//  de chaque commande (READ SUB-CHANNEL) et de chaque échantillon rendu (audioFrame). Le son
//  sort par la prise analogique du lecteur ; le frontend ou la machine le mêle (cf.
//  Machine::cdAudioRoute).
//
//  Sources, par ordre de préséance :
//  [B] SCSI-2, brouillon X3T9.2/375D rév. 10L (7 sept. 1993), § 7.9 (unit attention), § 8
//      (INQUIRY, REQUEST SENSE, MODE SENSE/SELECT), § 9.2 (disques : PREVENT, START STOP,
//      READ, SEEK), § 14 (périphériques CD-ROM : PLAY AUDIO, PAUSE RESUME, READ TOC, READ
//      SUB-CHANNEL, READ HEADER, page de contrôle audio 0Eh). Copie HTML
//      staff.uni-mainz.de/tacke/scsi/SCSI2-07/08/09/14.html (sha256 fc663d3d…2ad2,
//      0c753145…a55, bf0a8205…b0b6, 7154693f…3ac41).
//  [B] SFF-8020i rév. 2.6 (22 janv. 1996), « ATA Packet Interface for CD-ROMs »
//      (sha256 2f313357…48e4) : commandes d'un lecteur ATAPI (table 37 p. 92), INQUIRY
//      (§ 10.8.1), READ TOC et son champ Format de l'octet 9 (§ 10.8.19), unit attention
//      (§ 10.6), resets (§ 6), page audio 0Eh (§ 10.8.6.1, tables 60-62 p. 111-112).
//  [B] X3T10/1048D MMC rév. 10A (6 mai 1997, sha256 d93ab0a2…b540) : READ TOC/PMA/ATIP
//      (§ 5.1.13), READ CD (§ 5.1.8, tables 34-39), READ SUB-CHANNEL (§ 5.1.12), MECHANISM
//      STATUS (§ 5.1.2), page 2Ah (table 103), conversion LBA↔MSF (table 173 p. 132),
//      annexe B (règles propres à l'ATAPI : pas de descripteur de bloc).
//  [D] Hatari src/ide.c @ a03cd7c3 (partie QEMU) lu en seconde opinion ; les formats 0 et 2
//      de READ TOC y manquent (« FIXME », ide.c:1796 et 1812) ; aucun son de CD.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "io/CdImage.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class StateArchive;

class CdRom {
public:
    enum class Transport : uint8_t { Atapi, Scsi };
    static constexpr uint32_t kBlock = 2048;
    static constexpr uint8_t kGood = 0x00, kCheckCondition = 0x02;
    // [B] SCSI-2 § 8.2.14.3, table 69 : clés de sense.
    static constexpr uint8_t kNoSense = 0x0, kNotReady = 0x2, kMediumError = 0x3,
                             kIllegalRequest = 0x5, kUnitAttention = 0x6, kBlankCheck = 0x8;
    // [B] SCSI-2 § 14.2.10.1, table 254 : statut de la lecture audio.
    static constexpr uint8_t kAudioPlaying = 0x11, kAudioPaused = 0x12, kAudioCompleted = 0x13,
                             kAudioError = 0x14, kAudioNone = 0x15;

    explicit CdRom(Transport transport) : transport_(transport) {}
    CdRom(const CdRom&) = delete;
    CdRom& operator=(const CdRom&) = delete;

    // --- Horloge (machine) -------------------------------------------------------------
    // Date courante en unités du Scheduler et unités par seconde. Sans horloge, la date reste
    // 0 : une lecture audio ne progresse pas (bancs sans machine).
    void setClock(std::function<int64_t()> now, int64_t unitsPerSecond) {
        now_ = std::move(now);
        ups_ = unitsPerSecond > 0 ? unitsPerSecond : 1;
    }

    // --- Support (hôte) --------------------------------------------------------------
    // Image `.iso` (une piste de données de 2 048 octets) ou feuille `.cue` (cf. CdImage),
    // ouverte en lecture seule. Insérer (le tiroir se ferme) pose l'unit attention « medium
    // may have changed » ([B] SCSI-2 § 7.9 a, SFF-8020i § 10.6) et arrête la lecture audio.
    // Au branchement, retirePrevious retire un éventuel disque dur après ouverture de
    // l'image. Si l'ouverture ou le retrait échoue, l'ancien support reste en place.
    bool insert(const std::string& path, const std::function<bool()>& retirePrevious = {});
    // Éjection par l'hôte (bouton du lecteur) : refusée si l'invité a empêché le retrait
    // ([B] SCSI-2 § 9.2.4 : « the target shall inhibit mechanisms that normally allow removal
    // of the medium by an operator »), sauf `force`. L'image est rendue.
    bool eject(bool force = false);
    bool hasImage() const { return disc_.isOpen(); }
    bool mediumPresent() const { return disc_.isOpen() && !trayOpen_; }
    bool removalPrevented() const { return prevent_; }
    const std::string& path() const { return disc_.path(); }
    // Blocs adressables : jusqu'à la sortie de la dernière session.
    uint32_t blocks() const { return disc_.leadOut(); }
    const CdImage& disc() const { return disc_; }
    // FNV-1a 32 bits du chemin et de la taille des fichiers, jamais nulle avec une image ; 0 sinon.
    uint32_t imageFingerprint() const;

    // --- Signaux -----------------------------------------------------------------------
    // Mise sous tension, reset matériel (RESET- de l'IDE), RST du bus SCSI : commande
    // abandonnée, PREVENT levé ([B] SCSI-2 § 9.2.4 c), lecture audio arrêtée, page audio à
    // ses valeurs par défaut, unit attention « power on, reset » ([B] SCSI-2 § 7.9,
    // SFF-8020i § 10.6).
    void powerOn();
    // Reset d'interface sans unit attention (SRST, DEVICE RESET de l'ATAPI) : la commande en
    // cours est abandonnée, le reste de l'état est gardé ([B] ATA/ATAPI-4 § 9.4 e, i). La
    // lecture audio continue : elle n'est pas une commande en cours (Immed toujours 1).
    void abortCommand();
    // Le transport termine la commande avec ce sense si l'hôte change le support
    // pendant son transfert de données.
    void interruptMediaTransfer();

    // --- Commande ----------------------------------------------------------------------
    // Exécute un bloc de commande de `len` octets (≤ 16, complétés de zéros jusqu'à 12).
    void execute(const uint8_t* cdb, unsigned len);
    uint8_t status() const { return status_; }
    uint32_t dataLength() const { return dataLen_; }   // octets de la phase de données
    bool dataOut() const { return dataOut_; }          // vrai : DATA OUT (MODE SELECT)
    uint8_t dataIn(uint32_t offset);                   // octet `offset` de la phase DATA IN
    void dataOutByte(uint32_t offset, uint8_t value);
    void endDataOut();                                 // phase DATA OUT complète
    uint8_t senseKey() const { return key_; }
    uint8_t asc() const { return asc_; }
    uint8_t ascq() const { return ascq_; }
    uint8_t opcode() const { return opcode_; }
    uint32_t lastLba() const { return lastLba_; }
    bool unitAttentionPending() const { return ua_ != 0; }

    // --- Lecture audio -----------------------------------------------------------------
    // Statut à la date `now` sans le consommer (13h/14h restent jusqu'à leur lecture).
    uint8_t audioStatusAt(int64_t now) const;
    bool audioActive() const { return audio_ == kAudioPlaying; }
    // Position de lecture (LBA du dernier secteur joué) à la date `now`.
    uint32_t audioLbaAt(int64_t now) const;
    // Échantillon de la sortie analogique du lecteur à la date `date` (unités du Scheduler),
    // ports 0 (gauche) et 1 (droit) de la page 0Eh, volume appliqué, pleine échelle ±1.
    // Silence hors lecture et en pause. Sans effet sur l'état (rendu, sonde de l'ADC).
    void audioFrame(int64_t date, float& left, float& right);

    // --- États ---------------------------------------------------------------------------
    // Identité du support (en-tête d'état) : empreinte, date et taille du fichier.
    void serializeIdentity(StateArchive& ar, const char* mismatch, const char* access,
                           const char* changed) const;
    void serialize(StateArchive& ar);

    // Conversion d'adresse ([B] MMC rév. 10A, table 173 p. 132 : LBA 0 = 00:02:00).
    static void lbaToMsf(uint32_t lba, uint8_t* msf3) { CdImage::lbaToMsf(lba, msf3); }

private:
    void clearTransfer();
    void executeCommand(const uint8_t* cdb, unsigned len);
    bool ready();                                      // faux : CHECK CONDITION posé
    void fail(uint8_t key, uint8_t asc, uint8_t ascq = 0, bool info = false, uint32_t lba = 0);
    void failIllegalMode(uint32_t lba);
    void reply(const uint8_t* data, uint32_t len, uint32_t alloc);
    void putAddress(uint8_t* p, uint32_t lba, bool msf) const;
    void cmdInquiry(const uint8_t* c);
    void cmdRequestSense(const uint8_t* c);
    void cmdModeSense(const uint8_t* c, bool ten);
    void cmdModeSelect(const uint8_t* c, bool ten);
    void cmdRead(uint32_t lba, uint32_t count);
    void cmdReadToc(const uint8_t* c);
    void cmdReadSubChannel(const uint8_t* c);
    void cmdReadHeader(const uint8_t* c);
    void cmdStartStop(const uint8_t* c);
    void cmdReadCd(const uint8_t* c, bool msf);
    void cmdMechanismStatus(const uint8_t* c);
    void cmdPlay(uint32_t lba, uint32_t count);
    void cmdPlayTrackIndex(const uint8_t* c);
    void cmdPauseResume(const uint8_t* c);
    void stopAudio();
    void endAudio();                                   // arrête une lecture ou une pause
    void finishCut();                                  // erreur due après les blocs valides
    void resetAudioPage();
    void applyAudioPage(const uint8_t* p, std::size_t n);
    int64_t now() const { return now_ ? now_() : 0; }
    // Met à jour la lecture à la date courante (fin atteinte → 13h ou 14h).
    void advanceAudio();
    // Premier LBA de [lba, lba + count) hors d'une piste de données, ou UINT32_MAX.
    uint32_t firstNonData(uint32_t lba, uint32_t count) const;
    // Tranche du secteur brut rendue par READ CD (octets [from, to)), et compléments.
    void buildStreamBlock(uint32_t lba);
    void putQ(uint8_t* q, uint32_t lba) const;         // sous-canal Q formaté (MMC table 38)

    Transport transport_;
    std::function<int64_t()> now_;
    int64_t ups_ = 1;
    // Support : configuration de l'hôte, hors état (identité vérifiée par l'en-tête).
    CdImage disc_;

    // État mutable (sérialisé).
    uint8_t opcode_ = 0;
    uint8_t status_ = kGood;
    uint8_t key_ = kNoSense, asc_ = 0, ascq_ = 0;
    bool infoValid_ = false;
    uint32_t info_ = 0;
    uint8_t ua_ = 0;                    // ASC de l'unit attention en attente (29h, 28h), 0 : aucune
    bool prevent_ = false;              // PREVENT ALLOW MEDIUM REMOVAL
    bool trayOpen_ = false;             // éjecté par START STOP (LoEj), image gardée par l'hôte
    uint32_t lastLba_ = 0;              // dernier bloc lu ou visé (READ SUB-CHANNEL)
    uint32_t dataLen_ = 0;
    bool dataOut_ = false;
    bool streaming_ = false;            // DATA IN tirée de l'image à partir de readLba_
    uint32_t readLba_ = 0;
    // Bloc de la phase DATA IN : 2 048 (READ) ou tranche choisie par READ CD.
    uint16_t streamBlock_ = kBlock;
    uint16_t rawFrom_ = 16, rawTo_ = 16 + kBlock;   // tranche du secteur de 2 352 octets
    // READ CD : 0 rien, 1 Q (16), 2 C2 (294), 3 C2+bloc (296), 4 C2 puis Q, 5 C2+bloc puis Q.
    uint8_t streamTail_ = 0;
    bool rawStream_ = false;            // vrai : READ CD (tranche du secteur brut)
    // Premier bloc d'un autre mode : le transfert s'arrête juste avant, puis finit en erreur.
    bool cut_ = false;
    bool singleSpeed_ = false;          // SET CD SPEED : 1X retenu au lieu de 2X
    std::vector<uint8_t> resp_;         // réponse (ou paramètres reçus), dataLen_ octets
    // Lecture audio.
    uint8_t audio_ = kAudioNone;        // statut (table 254)
    uint32_t playLba_ = 0;              // en lecture : LBA à la date anchor_ ; en pause : reprise
    uint32_t playEnd_ = 0;              // premier LBA non joué
    bool playEndError_ = false;         // la fin est un changement de type (14h, pas 13h)
    int64_t anchor_ = 0;
    // Page 0Eh ([B] SFF table 60 : Immed toujours 1 ; SOTC 0 ; ports 0/1 voies 0/1, FFh).
    bool sotc_ = false;
    std::array<uint8_t, 4> portSel_{{1, 2, 0, 0}};
    std::array<uint8_t, 4> portVol_{{0xFF, 0xFF, 0, 0}};

    // Bloc courant de la lecture (dérivé de l'image, hors état).
    std::array<uint8_t, CdImage::kRaw + 296 + 16> cache_{};
    int64_t cacheLba_ = -1;
    // Secteur audio du rendu (hors état).
    std::array<uint8_t, CdImage::kRaw> audioCache_{};
    int64_t audioCacheLba_ = -1;
};
