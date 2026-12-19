// =============================================================================
//  Acsi.hpp — Contrôleur de disque dur ACSI (port de Hatari hdc.c).
//
//  L'ACSI (Atari Computer System Interface) est la variante Atari du SCSI : des
//  paquets de commande de 6 octets (classe 0) ou 10 octets (classe 1) envoyés
//  octet par octet via le contrôleur DMA ($FF8604/06), adressant jusqu'à 8 cibles
//  (LUN 0). On émule un disque par cible, sauvegardé dans une image hôte (dump de
//  secteurs brut). Les commandes SCSI utiles au boot (TEST UNIT READY, INQUIRY,
//  REQUEST SENSE, MODE SENSE, READ/WRITE(6/10), READ CAPACITY…) sont portées 1:1.
//
//  Le DMA proprement dit (transfert RAM↔image) reste piloté par `Fdc` qui possède
//  l'adresse/le mode DMA et le plan mémoire (Bus) : cette classe ne fait que la
//  logique « disque » (réception de commande, accès image, tampon de réponse),
//  comme hdc.c est séparé de fdc.c chez Hatari.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/StateArchive.hpp"
#include "io/ImageUndo.hpp"

class UltraSatan;

class Acsi {
public:
    static constexpr int MAX_DEVS = 8;

    ~Acsi();

    // Monte une image disque sur la cible `target` (0-7). Ouvre en lecture/écriture
    // si possible, sinon lecture seule. Taille = multiple de 512. Renvoie true si OK.
    bool mount(int target, const std::string& path);
    bool replaceImage(int target, std::string path); // garde le support si le nouveau est refusé
    bool unmountTarget(int target);
    bool unmountAll();

    // --- Calque d'écriture (frontends à états fréquents : cœur libretro) ----------
    // Sans lui, un WRITE va droit au fichier hôte : un état repris ensuite (retour
    // arrière, trame d'anticipation, invité du netplay) ne défait pas l'écriture, et deux
    // joueurs divergent dès qu'un programme écrit sur C:. Avec lui, les secteurs écrits
    // restent en mémoire, par-dessus l'image : les lectures les voient, l'état autonome
    // les porte (writeOverlays/readOverlays, Machine::saveStateWithMedia v3), et le
    // fichier n'est réécrit qu'au DÉMONTAGE (unmountAll, destruction de la Machine).
    // L'état désigne le disque ENTIER, par rapport à l'original dont le fichier est la copie
    // (setOverlayOrigin) : une BASE, ce qui distinguait la copie de l'original au montage
    // (sessions précédentes), et le calque, ce que cette session a écrit depuis. Un état pris
    // hier ou chez un autre joueur se reprend alors entier, quoi que la copie ait reçu
    // depuis ; avec le calque seul, il posait ses secteurs sur une base déjà réécrite (FAT
    // en RAM d'avant, secteurs d'après), et le démontage rendait ce mélange définitif.
    // La base est un bloc immuable, nommé par son empreinte : l'état la porte à sa toute fin
    // (une copie mémoire) ou n'en donne que le nom (StateBases::Reference, états qui ne
    // quittent pas la session) ; une reprise sur la même base ne la lit pas.
    // L'empreinte d'en-tête (imageFingerprint) hache alors le NOM du fichier et non son
    // chemin : chaque joueur monte SA copie privée, sous un dossier qui lui est propre.
    // À poser avant le premier montage ; désactivé par défaut (GUI, headless : écriture
    // directe, empreinte au chemin, états inchangés).
    void setWriteOverlay(bool on, bool writeBack = true) {
        overlayMode_ = on;
        overlayWriteBack_ = writeBack;
    }
    bool writeOverlay() const { return overlayMode_; }
    // Règle hôte par image, indépendante des autres cibles du bus et des états.
    void setDiskOverlayWriteBack(int target, bool keep) {
        if (target >= 0 && target < MAX_DEVS) devs_[target].overlayWriteBack = keep;
    }
    // Protection demandée par le frontend, indépendante des droits du fichier hôte.
    void setDiskWriteProtect(int target, bool protect) {
        if (target >= 0 && target < MAX_DEVS) devs_[target].writeProtect = protect;
    }
    // L'image montée sur `target` est une copie de `origin` (ou `origin` même) : la base est
    // ce qui les distingue (une lecture des deux fichiers, au montage). Faux si l'original
    // est illisible ou d'une autre taille.
    bool setOverlayOrigin(int target, const std::string& origin);
    // Sans original : la base est le fichier entier, par sa seule empreinte. Un état ne se
    // reprend que sur ce même contenu, refusé plutôt que mêlé.
    bool setOverlayStandalone(int target);
    // Octets de secteurs dans les calques (borne de retro_serialize_size).
    std::size_t overlayBytes() const;
    // Calques des MAX_DEVS cibles dans un flux d'état : par cible, nombre de secteurs,
    // puis (LBA, contenu) croissants. `readOverlays` les lit SANS rien changer (refus d'un
    // secteur hors image ou d'une autre taille que celle de la cible) ; `setOverlays` les
    // pose ensuite, une fois l'état entier validé.
    using Overlay = std::map<uint32_t, std::vector<uint8_t>>;
    // Secteurs (LBA u32 petit-boutiste, puis 512 octets), LBA croissants.
    struct DiskBase { std::vector<uint8_t> blob; uint64_t id = 0; };
    using BasePtr = std::shared_ptr<const DiskBase>;
    struct OverlayState {
        bool     based = false;        // la cible a une base (frontend qui a posé l'original)
        uint64_t baseId = 0;
        uint32_t baseCount = 0;        // secteurs de la base
        Overlay  overlay;
        BasePtr  base;                 // à mettre en place ; nul : celle du montage en cours
    };
    void writeOverlays(StateArchive& ar) const;
    bool readOverlays(StateArchive& ar, std::vector<OverlayState>& out) const;
    void setOverlays(std::vector<OverlayState>&& in);
    // Bases que l'état désigne : celle en place, une autre de la session (rememberBases), ou
    // lue en `tail`, avancé d'autant (nul : état par référence). Faux si l'une manque ou ne
    // répond pas à son empreinte. Ne change rien.
    bool resolveBases(std::vector<OverlayState>& states, const uint8_t*& tail) const;
    std::size_t baseBytes() const;                 // à écrire par writeBases
    uint8_t* writeBases(uint8_t* out) const;       // rend la fin écrite
    static std::size_t baseBytes(const std::vector<OverlayState>& states);
    // Les bases de la session survivent à une Machine reconstruite (redémarrage automatique).
    std::vector<BasePtr> bases() const;
    void rememberBases(const std::vector<BasePtr>& bases) { known_ = bases; }

    // --- Journal d'annulation (Step Back du débogueur, cf. io/ImageUndo.hpp) ------
    // Écriture directe seulement (le calque d'écriture garde déjà ses secteurs en mémoire).
    // Hors état sauvegardé ; éteint par défaut, sans effet sur l'émulation.
    void setUndo(bool on) { for (Dev& d : devs_) d.undo.setOn(on); }
    void undoMark(uint64_t id) { for (Dev& d : devs_) d.undo.mark(id); }
    // Chaque image inscriptible connaît `id` et tout ce qui le suit est réversible.
    bool undoCan(uint64_t id) const;
    using UndoKeep = std::array<ImageUndo::Keep, MAX_DEVS>;
    // Images inscriptibles remises au point `id` (cf. ImageUndo::rollback) ; `keep` : de quoi
    // rendre le présent (undoRestore). À précéder de undoCan.
    bool undoRollback(uint64_t id, UndoKeep* keep);
    void undoRestore(UndoKeep& keep);

    // --- UltraSatan (extension NeoST, cf. io/UltraSatan.hpp) -----------------
    // Attache l'interface SD UltraSatan : ses DEUX slots occupent les cibles
    // `firstTarget` et `firstTarget+1` (peuplées même sans carte : INQUIRY
    // « JOOKIE  UltraSatan », TEST UNIT READY « medium not present »). Les images
    // SD se montent avec mount() sur ces cibles. Les paquets ICD $20 'US…' sont
    // routés vers l'appareil ; toute autre cible reste STRICTEMENT inchangée.
    void attachUltraSatan(int firstTarget, UltraSatan* dev);
    void detachUltraSatan();
    int  usatanFirstTarget() const { return usatanTarget_; }
    // Slot UltraSatan (0/1) porté par `target`, ou -1.
    int  usatanSlot(int target) const {
        return (usatan_ && usatanTarget_ >= 0 && target >= usatanTarget_
                && target < usatanTarget_ + 2 && target < MAX_DEVS) ? target - usatanTarget_ : -1;
    }

    // Reset complet (statut + paquet) — hors toggle DMA, cf. resetCommand.
    void reset();
    // Toggle du bit 8 de $FF8606 (reset DMA) : Hatari HDC_ResetCommandStatus purge
    // le STATUT seul ([D] hdc.c:1023-1027 @ f0736b24) — le paquet de commande en vol CONTINUE
    // (byteCount intact). L'ancien code faisait l'inverse exact.
    void resetCommand() { status_ = 0; }

    bool anyEnabled() const;
    // Au moins une cible porte une IMAGE ouverte (un slot UltraSatan vide est peuplé
    // sans image : il ne compte pas, le bit UltraSatan de l'en-tête le couvre).
    bool anyImage() const;
    // Empreinte de l'image de `target` : FNV-1a 32 bits du chemin et de la taille en
    // octets, jamais nulle si une image est ouverte ; 0 sinon. La CONFIG des cibles
    // n'est pas dans le flux (cf. serialize) : un état pris avec une image et rechargé
    // sans elle, ou avec une autre, doit être refusé AVANT la restauration — c'est
    // l'en-tête (Machine::stateHeaderOk) qui la porte, comme l'USB porte la sienne.
    uint32_t imageFingerprint(int target) const;
    bool targetEnabled() const;            // cible courante peuplée ?
    // Chemin de l'image montée sur `target` (vide si cible non peuplée) — permet au
    // GUI de détecter qu'un profil demande une AUTRE image (remontage nécessaire).
    const std::string& mountedPath(int target = 0) const {
        static const std::string none;
        return (target >= 0 && target < MAX_DEVS && devs_[target].enabled)
                   ? devs_[target].path : none;
    }
    int  byteCount() const { return byteCount_; }
    // Nombre total de partitions sur toutes les images (port HDC_PartitionCount).
    int  partitionCount() const;

    // --- Réception d'un paquet de commande (port de Acsi_WriteCommandByte) ------
    // 1er octet du paquet (broche A1 = 0) : sélectionne la cible (bits 7-5).
    void selectTarget(uint8_t target);
    // Marqueur ICD étendu (1er octet & 0x1F == 0x1F) : statut OK, pas de commande.
    void setIcdOk() { status_ = 0; dmaError_ = false; }
    // Alimente un octet de commande. Renvoie true quand un paquet complet a été
    // EXÉCUTÉ (la réponse / le sens du transfert sont alors disponibles ci-dessous).
    bool feedByte(uint8_t b);

    // --- Résultat de la dernière commande (lu par Fdc pour le transfert DMA) ----
    uint8_t  status() const { return uint8_t(status_); }
    bool     dmaError() const { return dmaError_; }
    // Hatari Acsi_DmaTransfer : le DMA hors plage conserve le sense disque,
    // mais met CHECK CONDITION pour une copie disque→RAM échouée seulement.
    void markDmaRangeError() { dmaError_ = true; if (!dmaWrite_) status_ = 0x02; }
    int      dataLen() const { return dataLen_; }      // octets à transférer (0 = aucun)
    bool     isWrite() const { return dmaWrite_; }     // true = RAM→disque, false = disque→RAM
    const uint8_t* readBuffer() const { return buf_.data(); }   // données disque→RAM
    uint8_t* writeBuffer() { return buf_.data(); }                 // collecte SCSI RAM→disque
    // Abandon de la phase de données : le secteur attendu par un paquet 'USWr…'
    // ne viendra plus, donc on désarme aussi. Sans cela le drapeau survivait à
    // l'abandon et détournait la prochaine écriture (cf. Acsi::emulateCommand).
    void     clearData() { dataLen_ = 0; dmaWrite_ = false; usatanPending_ = false; }
    // Écrit vers la cible/position engagées par la commande, indépendamment
    // d'une nouvelle sélection ACSI pendant la phase DMA différée.
    void     writeToDisk(const uint8_t* src, int len);

    // --- Accès secteur direct (contrôleur IDE du Falcon, cf. io/FalconIde.hpp) ----
    // Sans paquet de commande ni sense : seule la couche image sert (fichier, base reprise,
    // calque d'écriture). Faux si la cible n'a pas d'image, si [lba, lba+count) déborde,
    // si l'image est en lecture seule (écriture) ou si l'hôte refuse l'accès.
    uint32_t sectorCount(int target) const {
        return (target >= 0 && target < MAX_DEVS && devs_[target].fp) ? devs_[target].hdSize : 0;
    }
    bool readOnlyImage(int target) const {
        return target >= 0 && target < MAX_DEVS && devs_[target].fp
            && (devs_[target].readOnly || devs_[target].writeProtect);
    }
    bool readSectors(int target, uint32_t lba, uint32_t count, uint8_t* out);
    bool writeSectors(int target, uint32_t lba, uint32_t count, const uint8_t* src);

    // Sérialisation save-state (SYMÉTRIQUE). On sérialise UNIQUEMENT l'état mutable
    // de traitement de commande : la CONFIG des cibles (fp/enabled/hdSize/path…) est
    // re-établie par `mountAcsi` AVANT un load (« même config machine requise », VÉRIFIÉE
    // par l'empreinte imageFingerprint de chaque cible dans l'en-tête de l'état), et
    // le CONTENU des images disque vit dans les fichiers hôtes (comme les disquettes).
    void serialize(StateArchive& ar) {
        ar(target_); ar(byteCount_); ar.arr(command_);
        ar(opcode_); ar(status_); ar(dmaError_);
        // buf_ n'est sérialisé qu'à hauteur de dataLen_ : il ne fait que GROSSIR
        // (prepRespBuf), et un READ(10) dont le `count` vient du programme émulé peut le
        // porter à 32 Mo DÉFINITIVEMENT — tous les save-states suivants auraient alors
        // pesé 32 Mo. Hatari a la même croissance mais ne le snapshotte pas du tout.
        if (ar.loading()) {
            ar.vec(buf_);
        } else {
            std::vector<uint8_t> live(buf_.begin(),
                                      buf_.begin() + std::min<std::size_t>(buf_.size(),
                                          dataLen_ > 0 ? std::size_t(dataLen_) : 0));
            ar.vec(live);
        }
        ar(dataLen_); ar(dmaWrite_);
        ar(dmaTarget_); ar(dmaBlockAddr_);
        ar.check(dmaTarget_ >= 0 && dmaTarget_ < MAX_DEVS, "Acsi::dmaTarget_");
        ar(usatanPending_); // v12 : paquet UltraSatan 'Wr…' en attente de son secteur DMA
        if (dmaTarget_ >= 0 && dmaTarget_ < MAX_DEVS && dmaWrite_ && dataLen_ > 0) {
            const Dev& destination = devs_[dmaTarget_];
            if (usatanPending_) {
                ar.check(usatan_ && usatanSlot(dmaTarget_) >= 0,
                         "Acsi::destination UltraSatan absente");
            } else {
                ar.check(destination.fp && dmaBlockAddr_ < destination.hdSize &&
                         uint64_t(dmaBlockAddr_) * destination.blockSize + uint64_t(dataLen_) <=
                             uint64_t(destination.hdSize) * destination.blockSize,
                         "Acsi::destination WRITE hors image");
            }
        }
        // Invariants : byteCount_ indexe command_[16], dataLen_ borne la lecture de
        // buf_ par le DMA, target_ indexe devs_ — des valeurs restaurées hors bornes
        // (négatives comprises) liraient/écriraient hors du tas.
        // byteCount_ COMPTE les octets reçus et peut dépasser 16 (feedByte n'écrit dans
        // command_ que sous la borne) : un secteur de boot qui en envoie 40 donnait un
        // état que sa propre garde « <= 16 » refusait au chargement.
        ar.check(byteCount_ >= 0);
        ar.check(dataLen_ >= 0 && static_cast<std::size_t>(dataLen_) <= buf_.size());
        ar.check(target_ >= 0 && target_ < MAX_DEVS);
        // État « soft » par cible (change au fil des commandes : REQUEST SENSE…).
        for (Dev& d : devs_) { ar(d.lastError); ar(d.lastBlockAddr); ar(d.setLastBlockAddr); }
    }

private:
    struct Dev {
        FILE*    fp = nullptr;
        bool     overlayWriteBack = true;
        bool     writeProtect = false;
        std::map<uint32_t, std::vector<uint8_t>> overlay;   // LBA → secteur (calque)
        ImageUndo undo;                 // Step Back : contenu d'avant des secteurs écrits
        BasePtr  base;                  // en service : celle du montage, ou d'un état repris
        BasePtr  mountBase;             // ce qui distingue le fichier monté de l'original
        std::vector<uint8_t> origin;    // secteurs de l'original, aux LBA de mountBase
        Overlay  fix;                   // là où `base` diffère du fichier (base d'un état repris)
        bool     standalone = false;    // cf. setOverlayStandalone
        bool     enabled = false;
        bool     readOnly = false;
        uint32_t hdSize = 0;            // taille en secteurs
        uint32_t blockSize = 512;
        uint8_t  lastError = 0;         // HD_REQSENS_*
        uint32_t lastBlockAddr = 0;
        bool     setLastBlockAddr = false;
        int      scsiVersion = 1;
        std::string path;
    };
    Dev devs_[MAX_DEVS];

    bool overlayMode_ = false;
    bool overlayWriteBack_ = true;   // sans copie privée, calque éphémère du frontend
    std::vector<BasePtr> known_;     // cf. rememberBases
    static const uint8_t* findSector(const DiskBase& base, uint32_t lba);
    void rebase(Dev& d, BasePtr base);
    bool flushOverlay(Dev& d);
    void closeTarget(int target);
    void readBlocks(Dev& d, uint32_t lba, int count, uint8_t* out, bool& ok);

    // État du contrôleur (≈ SCSI_CTRLR).
    int      target_   = 0;
    int      dmaTarget_ = 0;             // destination de la phase WRITE engagée
    uint32_t dmaBlockAddr_ = 0;          // position engagée, pas celle du prochain CDB
    int      byteCount_ = 0;
    uint8_t  command_[16] = {0};
    uint8_t  opcode_   = 0;
    int      status_   = 0;
    bool     dmaError_ = false;
    std::vector<uint8_t> buf_;          // tampon de réponse (disque→RAM)
    int      dataLen_  = 0;
    bool     dmaWrite_ = false;         // commande d'écriture en attente de données RAM

    // UltraSatan (cf. attachUltraSatan) : appareil + première cible (2 slots).
    UltraSatan* usatan_ = nullptr;
    int  usatanTarget_  = -1;
    bool usatanPending_ = false;        // paquet 'US' en écriture, secteur DMA attendu
    void executeUltraSatan();

    // Helpers (port des HDC_*).
    unsigned lun() const  { return (command_[1] & 0xE0) >> 5; }
    uint32_t lba() const;
    int      count() const;
    uint8_t* prepRespBuf(int size);

    void emulateCommand();
    void cmdTestUnitReady();
    void cmdInquiry();
    void cmdRequestSense();
    void cmdModeSense();
    void cmdReadCapacity();
    void cmdReadSector();
    void cmdWriteSector();
    void cmdSeek();
    void cmdFormatDrive();
    void cmdReportLuns();
    void cmdVerify();

    bool scsiBus_ = false;              // cibles du bus SCSI du TT (cf. setScsiBus)
public:
    // Configuration, hors état : les cibles sont-elles sur le bus SCSI (TT) et non ACSI ?
    // Seul START STOP UNIT (1Bh, SHIP sur ACSI) en dépend.
    void setScsiBus(bool scsi) { scsiBus_ = scsi; }
};
