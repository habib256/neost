// =============================================================================
//  FalconIde.hpp — Port IDE du Falcon030 ($F00000-$F0003F) et ses deux unités ATA.
//
//  Le Falcon n'a pas de contrôleur IDE : le COMBEL décode deux chip selects et les
//  strobes de lecture/écriture, et le connecteur 44 broches reçoit le bus de données
//  tel quel. Ce qu'on émule est donc le CÔTÉ DISQUE : deux unités ATA (maître et
//  esclave) qui partagent les registres de commande, avec leurs protocoles PIO.
//
//  Câblage — [B] Schéma Falcon030 rév. A (Atari Microsystems Dallas, 28-06-1992,
//  archive.org Atari_Falcon030_Schematic_Rev_A_undated, sha256 4b376495…eb67) :
//    feuille 4, connecteur P6 : DATA0-15 → DD0-15 sans croisement (broches 17, 15…3,
//      4…18), ADDR2/3/4 → DA0/1/2 (35, 33, 36), IDECS0/1 → CS0-/CS1- (37, 38),
//      IDEIOR/IDEIOW → DIOR-/DIOW- (25, 23), INTRQ (31) → IDEIRQ avec résistance de
//      rappel à la masse, DASP- (39) → IDE_ACT ; IORDY, DMARQ, DMACK-, CSEL : non câblés ;
//      IDERST → inverseur U25 (74HCT04) → RESET- (1). [B] SG § 2.3.12.1, p. PDF 64 (58) :
//      broches 32 (IOCS16-) et 34 (PDIAG-) non connectées non plus.
//    feuille 2 : IDEIRQ → U25 (inversé) → ET U26 avec XDISKINT → I/O5 du MFP (U31) ;
//      IOA7 du YM-3439 (U17) → IDERST.
//  [B] Atari Falcon030 Service Guide C303062-001 (1er oct. 1992) § 2.3.12 : « Four
//      address bits are used to control the IDE interface (A2-A4) », données D0-D15.
//
//  Ce qui en découle pour le 68030 (bus 16 bits du Falcon sur D31-D16) :
//    - registre = A4-A2 (DA2-0), bloc = A5 (CS1 si 1) ; A1 n'est pas décodé, A0 choisit
//      la voie d'octet : adresse IMPAIRE = DD7-0, adresse PAIRE = DD15-8. [C] EmuTOS
//      bios/ide.c (struct IDE, @ 05285e51) place bien les registres 8 bits à +$05…+$1D et
//      le contrôle à +$39. [D] Hatari ide.c:121-150 @ a03cd7c3 (fcha2io) idem.
//    - un mot lu à $F00000 est UN cycle 16 bits : DD15-0 tel quel. L'octet 2k du secteur
//      (DD7-0, convention ATA) arrive donc sur l'octet IMPAIR en mémoire : un disque
//      écrit par un Falcon est « retourné » par paires d'octets vu d'un PC. L'image hôte
//      est le support PHYSIQUE (ordre ATA) ; seule une image au format du 68030, reconnue
//      à sa table de partitions (cpuOrderImage), est retournée à chaque accès.
//    - [B] MC68030 UM 3ᵉ éd. 1990, table 7-5 p. 7-10 : une écriture OCTET recopie
//      l'opérande sur les quatre voies ; l'unité reçoit donc le même octet sur DD7-0 que
//      l'adresse soit paire ou impaire.
//    - un accès mot ou long est découpé par le Bus en octets séquencés (fort d'abord) :
//      on recompose ici le cycle 16 bits à partir de la largeur de l'accès CPU.
//
//  Protocole ATA : [B] ANSI X3.221-1994 (ATA-1), brouillon X3T10/791D rév. 4c ; sections
//  et pages dans FalconIde.cpp.
//
//  Une unité peut aussi être un lecteur de CD-ROM ATAPI (jeu de commandes PACKET) : protocole
//  [B] ATA/ATAPI-4 (T13/1153D rév. 18) et SFF-8020i rév. 2.6, commandes MMC dans io/CdRom.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "core/Bus.hpp"          // FalconIdePort
#include "io/Acsi.hpp"
#include "io/CdRom.hpp"

class Scheduler;
class StateArchive;

class FalconIde final : public FalconIdePort {
public:
    static constexpr int kUnits = 2;
    // Taille de bloc maximale des READ/WRITE MULTIPLE, annoncée au mot 47 d'IDENTIFY. [B] ATA-1
    // § 9.23 p. 52 : 2, 4, 8 et 16 secteurs dus si le tampon fait au moins 8 192 octets. [F] Pas
    // plus de 16 : choix du disque ([D] Hatari de même, MAX_MULT_SECTORS, ide.c:846 @ 36a8acf0).
    static constexpr int kMaxMultiple = 16;

    FalconIde();

    // Câblage (Machine) : ordonnanceur (source Scheduler::IDE), niveau d'INTRQ vu du
    // connecteur (true = assertée, vers Mfp::setIdeLine), largeur de l'accès CPU en
    // cours (Bus::ioAccessWidth). Sans largeur, tout accès est un accès octet.
    void connect(Scheduler* sched, std::function<void(bool)> intrq, std::function<uint8_t()> width);

    // --- Supports (unité 0 = maître, 1 = esclave) ---------------------------------
    // Monter ou démonter remet l'unité dans l'état d'une mise sous tension.
    bool mount(int unit, const std::string& path);
    bool unmount(int unit);
    bool unmountAll();
    bool cpuOrder(int unit) const { return unit >= 0 && unit < kUnits && cpuOrder_[size_t(unit)]; }
    // Ordre des octets de l'image : reconnu au montage (Auto, cf. cpuOrderImage), ou imposé —
    // Ata = support physique, Cpu = format du 68030 (mots échangés à chaque accès). Choix de
    // l'hôte, hors état comme cpuOrder_ ; pris en compte au montage suivant et, l'unité déjà
    // montée, aussitôt. Équivalent de `--ide-swap` chez Hatari ([D] options.c:460-461,
    // 1910-1926 @ a03cd7c3).
    enum class ByteOrder : uint8_t { Auto, Ata, Cpu };
    void setByteOrder(int unit, ByteOrder order);
    // Une unité branchée : disque ATA avec son image, ou lecteur de CD-ROM (avec ou sans disque).
    bool present(int unit) const {
        return unit >= 0 && unit < kUnits && (disks_.sectorCount(unit) != 0 || atapi_[size_t(unit)]);
    }

    // --- Lecteur de CD-ROM ATAPI (unité 0 ou 1) -------------------------------------
    // Branche un lecteur à la place du disque de l'unité (démonté), comme à la mise sous
    // tension ; `iso` vide : lecteur sans disque. Faux si l'unité est invalide ou l'ISO refusée.
    bool mountCdRom(int unit, const std::string& iso);
    // Change le disque du lecteur branché (`iso` vide : éjection). Faux si l'invité a empêché
    // le retrait (PREVENT ALLOW MEDIUM REMOVAL) et que `force` est faux, ou si l'ISO est refusée.
    bool changeCdRom(int unit, const std::string& iso, bool force = false);
    bool isCdRom(int unit) const { return unit >= 0 && unit < kUnits && atapi_[size_t(unit)]; }
    CdRom& cdRom(int unit) { return cd_[unit & 1]; }
    const CdRom& cdRom(int unit) const { return cd_[unit & 1]; }
    const std::string& mountedPath(int unit) const { return disks_.mountedPath(unit); }
    uint32_t imageFingerprint(int unit) const { return disks_.imageFingerprint(unit); }
    // Partitions que TOS voit sur les unités montées, table lue dans l'ordre du 68030 (une
    // image dans l'ordre du disque est retournée pour la lecture). Sert au GEMDOS hôte, qui
    // place ses lecteurs après elles.
    int partitionCount() const;
    void setWriteOverlay(bool on, bool writeBack = true) { disks_.setWriteOverlay(on, writeBack); }
    Acsi& disks() { return disks_; }
    const Acsi& disks() const { return disks_; }

    // --- Signaux ------------------------------------------------------------------
    // Mise sous tension des unités (Machine::hardReset, reconfigure) : registres et modes
    // aux valeurs d'usine, RESET- tenu comme les lignes du PSG au reset (cf. setResetLine).
    void powerOn();
    // RESET- du connecteur : vrai = assertée (IOA7 du PSG à 1, cf. en-tête). Le front
    // montant (relâchement) lance la séquence de reset matériel des unités.
    void setResetLine(bool asserted);
    bool resetAsserted() const { return hardReset_; }
    // Niveau d'INTRQ sur le connecteur (true = assertée).
    bool intrq() const;
    bool intrqSignalled() const { return lastIntrq_; }   // dernier niveau passé au MFP (reprise d'état)
    // Une unité est en commande ou en phase de données (bancs d'état).
    bool transferring() const {
        for (const Unit& u : dev_) if (u.phase != Phase::Idle || u.action != Action::None) return true;
        return false;
    }

    // --- Port vu du Bus -----------------------------------------------------------
    uint8_t ideRead8(uint32_t addr) override;
    void ideWrite8(uint32_t addr, uint8_t v) override;
    // Un cycle IDE 16 bits : CS1 (A5), registre DA (A4-A2). Les registres 8 bits sont
    // sur DD7-0 ; DD15-8 ne sont alors pilotées par personne ([F] lues $FF : aucun rappel sur
    // le schéma, 56 Ω en série seulement, [B] rév. L f. 5, SG p. PDF 159).
    uint16_t readCycle(bool cs1, int da);
    void writeCycle(bool cs1, int da, uint16_t v);

    // Échéance Scheduler::IDE.
    void onEvent();

    // Identité des supports (en-tête d'état) et état mutable.
    void serializeIdentity(StateArchive& ar) const;
    void serialize(StateArchive& ar, bool hasPower = true);

    // Commandes reçues depuis la création, toutes unités (activité du disque vue de l'hôte :
    // suivi du démarrage de la Workstation). Hors état sauvegardé, sans effet sur l'émulation.
    uint64_t commandCount() const { return commands_; }

    // Lecture sans effet de bord (débogueur, tests) : registre d'état de l'unité.
    uint8_t peekStatus(int unit) const { return dev_[unit & 1].status; }
    // Débogueur : fichier de registres et commande en cours d'une unité, unité choisie.
    struct UnitView {
        uint8_t error, feature, count, sector, cylLo, cylHi, head, status, command;
        int phase;                       // 0 repos, 1 occupé, 2 DATA IN, 3 DATA OUT, 4 paquet
        bool irq;
        uint32_t lba, remaining;
    };
    UnitView unitView(int unit) const {
        const Unit& u = dev_[unit & 1];
        return UnitView{u.error, u.feature, u.count, u.sector, u.cylLo, u.cylHi, u.head, u.status,
                        u.command, int(u.phase), u.irq, u.lba, u.remaining};
    }
    int selectedUnit() const { return drv_; }

private:
    uint64_t commands_ = 0;   // cf. commandCount()
    // Packet : DRQ du paquet de commande ATAPI (12 octets).
    enum class Phase : uint8_t { Idle, Busy, DataIn, DataOut, Packet };
    enum class Action : uint8_t { None, ResetDone, Complete, BlockIn, BlockOut, BlockWritten,
                                  PacketReady, PacketExec, PacketChunk, PacketDone };
    // CHECK POWER MODE rend FFh aussi bien en Active qu'en Idle.
    enum class Power : uint8_t { Awake, Standby, WaitStatus, Sleep };
    struct Unit {
        Power power = Power::Awake;
        uint8_t timer = 0;                  // code de la table 14, zéro désactive
        int64_t activity = 0;               // dernière commande hors CHECK POWER MODE
        // Registres de commande : chaque unité garde sa copie, les écritures vont aux deux.
        uint8_t error = 0x01, feature = 0, count = 0x01, sector = 0x01;
        uint8_t cylLo = 0, cylHi = 0, head = 0, status = 0;
        bool irq = false;                   // interruption en attente (INTRQ si choisie)
        // Traduction courante (INITIALIZE DEVICE PARAMETERS) ; 0 = traduction par défaut.
        uint8_t curHeads = 0, curSectors = 0;
        uint8_t multiple = 0;               // secteurs par bloc ; 0 = mode MULTIPLE désactivé
        bool keepSettings = false;          // SET FEATURES 66h : réglages gardés au reset logiciel
        uint8_t command = 0;
        Phase phase = Phase::Idle;
        Action action = Action::None;       // ce que l'échéance `due` fera
        int64_t due = -1;
        uint8_t pendingError = 0;           // erreur différée jusqu'à l'échéance
        bool drqUntilStatus = false;        // lecture avortée : DRQ jusqu'à la lecture de Status
        uint32_t lba = 0;                   // prochain secteur du transfert
        uint32_t remaining = 0;             // secteurs restant à transférer
        uint16_t block = 0;                 // secteurs du bloc courant
        uint16_t pos = 0, len = 0;          // octet suivant et taille du bloc dans buf
        std::vector<uint8_t> buf;           // bloc courant (≤ kMaxMultiple secteurs)
        std::array<uint8_t, 512> sectorBuffer{};   // READ/WRITE BUFFER
        // ATAPI : paquet reçu, limite de compte d'octets (Cylinder Low/High à l'écriture de A0h)
        // et octets de la phase de données déjà transférés (pos/len : le bloc DRQ courant).
        std::array<uint8_t, 12> packet{};
        uint16_t limit = 0;
        uint32_t xfer = 0;
    };

    int selectedIndex() const { return drv_; }
    // Unité qui répond aux lectures : la choisie si présente, sinon le maître qui répond
    // pour un esclave absent (cf. .cpp), sinon personne (-1).
    int responder() const;
    void updateIntrq();
    void schedule(int unit, Action action, int64_t delay);
    void reschedule();
    void startCommand(int unit, uint8_t cmd);
    void abort(int unit, uint8_t error);
    void complete(int unit, uint8_t error = 0);
    void finishReset(int unit);
    int64_t powerOnResetUs(int unit) const;   // durée de BSY après mise sous tension ou RESET-
    void signature(int unit, bool keepDev = false);
    uint8_t readyStatus(int unit) const;     // DRDY|DSC (ATA) ou DRDY (ATAPI : bit 4 = SERV)
    void startPacketCommand(int unit, uint8_t cmd);
    void packetChunk(int unit);
    void packetComplete(int unit);
    void buildIdentifyPacket(int unit);
    void powerOnUnit(int unit);
    void beginSrst();
    bool target(int unit, uint32_t& lba, uint32_t& count, bool wholeRange = true);  // faux : IDNF
    void defaultGeometry(int unit, uint16_t& cyls, uint8_t& heads, uint8_t& sectors) const;
    void currentGeometry(int unit, uint16_t& cyls, uint8_t& heads, uint8_t& sectors) const;
    void setAddress(int unit, uint32_t lba);
    void buildIdentify(int unit);
    void loadBlock(int unit);
    uint16_t readData();
    void writeData(uint16_t v);
    int64_t now() const;

    Acsi disks_;
    Scheduler* sched_ = nullptr;
    std::function<void(bool)> intrqSink_;
    std::function<uint8_t()> width_;
    std::array<Unit, kUnits> dev_{};
    // Image au format du 68030 (cf. cpuOrderImage) : mots échangés à chaque accès. Dérivé
    // du contenu de l'image au montage, hors état (l'identité des disques y est vérifiée).
    std::array<bool, kUnits> cpuOrder_{};
    std::array<ByteOrder, kUnits> order_{};   // choix de l'hôte (setByteOrder)
    // Lecteurs de CD-ROM : branchement (configuration de l'hôte, hors état, vérifié par
    // l'identité de l'en-tête) et lecteurs eux-mêmes (état sérialisé).
    std::array<bool, kUnits> atapi_{};
    CdRom cd_[kUnits] = {CdRom(CdRom::Transport::Atapi), CdRom(CdRom::Transport::Atapi)};
    static bool cpuOrderImage(const uint8_t* rootSector);
    static void swapWords(uint8_t* p, std::size_t n);
    uint8_t control_ = 0;                   // nIEN (bit 1), SRST (bit 2) — dans les deux unités
    uint8_t drv_ = 0;                       // bit DRV du dernier Drive/Head écrit : unité choisie
    bool hardReset_ = true;                 // RESET- assertée
    bool lastIntrq_ = false;
    // Recomposition d'un accès mot : octet pair (DD15-8) vu en premier.
    bool pairOpen_ = false;
    uint32_t pairAddr_ = 0;
    uint16_t pairWord_ = 0;
};
