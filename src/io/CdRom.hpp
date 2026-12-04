// =============================================================================
//  CdRom.hpp — Lecteur de CD-ROM (jeu de commandes MMC), commun à l'ATAPI et au SCSI.
//
//  Le lecteur reçoit un bloc de commande (paquet ATAPI de 12 octets ou CDB SCSI de 6, 10
//  ou 12 octets), l'exécute sur une image ISO (blocs de 2 048 octets, lecture seule) et
//  rend un statut, une phase de données et un sense. Le transport l'entoure :
//    - ATAPI : io/FalconIde (port IDE du Falcon030, commande PACKET A0h) ;
//    - SCSI  : io/Ncr5380 (bus SCSI du TT030 et du Falcon030, cible de type 5).
//  Les octets de la phase DATA IN se tirent un par un (dataIn) : une lecture de 64 Ki blocs
//  ne passe jamais par un tampon de 128 Mio, le bloc courant seul est lu dans l'image.
//
//  Sources, par ordre de préséance :
//  [B] SCSI-2, brouillon X3T9.2/375D rév. 10L (7 sept. 1993), § 7.9 (unit attention), § 8
//      (INQUIRY, REQUEST SENSE, MODE SENSE/SELECT), § 9.2 (disques : PREVENT, START STOP,
//      READ, SEEK), § 14 (périphériques CD-ROM : READ TOC, READ SUB-CHANNEL, READ HEADER,
//      pages de mode). Copie HTML staff.uni-mainz.de/tacke/scsi/SCSI2-07/08/09/14.html
//      (sha256 fc663d3d…2ad2, 0c753145…a55, bf0a8205…b0b6, 7154693f…3ac41).
//  [B] SFF-8020i rév. 2.6 (22 janv. 1996), « ATA Packet Interface for CD-ROMs »
//      (sha256 2f313357…48e4) : commandes d'un lecteur ATAPI (table 37 p. 92), INQUIRY
//      (§ 10.8.1), READ TOC et son champ Format de l'octet 9 (§ 10.8.19), unit attention
//      (§ 10.6), resets (§ 6).
//  [B] X3T10/1048D MMC rév. 10A (6 mai 1997, sha256 d93ab0a2…b540) : READ TOC/PMA/ATIP
//      (§ 5.1.13), MECHANISM STATUS (§ 5.1.2), page 2Ah (table 103), conversion LBA↔MSF
//      (table 173 p. 132), annexe B (règles propres à l'ATAPI : pas de descripteur de bloc,
//      blocs de 2 048 octets imposés par la commande).
//  [D] Hatari src/ide.c @ a03cd7c3 (partie QEMU) lu en seconde opinion ; les formats 0 et 2
//      de READ TOC y manquent (« FIXME », ide.c:1796 et 1812).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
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
                             kIllegalRequest = 0x5, kUnitAttention = 0x6;

    explicit CdRom(Transport transport) : transport_(transport) {}
    ~CdRom();
    CdRom(const CdRom&) = delete;
    CdRom& operator=(const CdRom&) = delete;

    // --- Support (hôte) --------------------------------------------------------------
    // Image ISO 9660 « cooked » : 2 048 octets par bloc, taille multiple de 2 048, ouverte en
    // lecture seule. Insérer (le tiroir se ferme) pose l'unit attention « medium may have
    // changed » ([B] SCSI-2 § 7.9 a, SFF-8020i § 10.6). Faux : image refusée, l'ancienne reste.
    bool insert(const std::string& path);
    // Éjection par l'hôte (bouton du lecteur) : refusée si l'invité a empêché le retrait
    // ([B] SCSI-2 § 9.2.4 : « the target shall inhibit mechanisms that normally allow removal
    // of the medium by an operator »), sauf `force`. L'image est rendue.
    bool eject(bool force = false);
    bool hasImage() const { return fp_ != nullptr; }
    bool mediumPresent() const { return fp_ && !trayOpen_; }
    bool removalPrevented() const { return prevent_; }
    const std::string& path() const { return path_; }
    uint32_t blocks() const { return blocks_; }
    // FNV-1a 32 bits du chemin et de la taille, jamais nulle avec une image ; 0 sinon.
    uint32_t imageFingerprint() const;

    // --- Signaux -----------------------------------------------------------------------
    // Mise sous tension, reset matériel (RESET- de l'IDE), RST du bus SCSI : commande
    // abandonnée, PREVENT levé ([B] SCSI-2 § 9.2.4 c), unit attention « power on, reset »
    // ([B] SCSI-2 § 7.9, SFF-8020i § 10.6).
    void powerOn();
    // Reset d'interface sans unit attention (SRST, DEVICE RESET de l'ATAPI) : la commande en
    // cours est abandonnée, le reste de l'état est gardé ([B] ATA/ATAPI-4 § 9.4 e, i).
    void abortCommand();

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

    // --- États ---------------------------------------------------------------------------
    // Identité du support (en-tête d'état) : empreinte, date et taille du fichier.
    void serializeIdentity(StateArchive& ar, const char* mismatch, const char* access,
                           const char* changed) const;
    void serialize(StateArchive& ar);

    // Conversion d'adresse ([B] MMC rév. 10A, table 173 p. 132 : LBA 0 = 00:02:00).
    static void lbaToMsf(uint32_t lba, uint8_t* msf3);

private:
    void executeCommand(const uint8_t* cdb, unsigned len);
    bool ready();                                      // faux : CHECK CONDITION posé
    void fail(uint8_t key, uint8_t asc, uint8_t ascq = 0, bool info = false, uint32_t lba = 0);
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
    void closeImage();

    Transport transport_;
    // Support : configuration de l'hôte, hors état (identité vérifiée par l'en-tête).
    FILE* fp_ = nullptr;
    std::string path_;
    uint32_t blocks_ = 0;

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
    std::vector<uint8_t> resp_;         // réponse (ou paramètres reçus), dataLen_ octets

    // Bloc courant de la lecture (dérivé de l'image, hors état).
    std::array<uint8_t, kBlock> cache_{};
    int64_t cacheLba_ = -1;
};
