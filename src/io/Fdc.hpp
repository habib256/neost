// =============================================================================
//  Fdc.hpp — WD1772 (contrôleur disquette) + contrôleur DMA de l'Atari ST.
//
//  Le CPU n'accède jamais directement au WD1772 : tout passe par le DMA
//  ($FF8600). $FF8606 (control) sélectionne quel registre FDC ou le compteur de
//  secteurs est visible dans $FF8604 (data) ; le DMA transfère les octets entre
//  le FDC et la RAM à l'adresse $FF8609/0B/0D. La face/lecteur vient du port A
//  du YM2149 (actif bas). La fin de commande est signalée par l'INTRQ du FDC,
//  câblé sur GPIP5 du MFP (actif bas), qu'EmuTOS poll via timeout_gpip.
//  [B] WD177X-00 p. 1-3 (broche 28) : INTRQ est actif HAUT en sortie de puce.
//  [B] Schéma 1040ST C070787 rév. C, p. PDF 1 : INTRQ et l'inverse de l'IRQ ACSI entrent dans un NOR
//  74LS02 (U32), sortie sur I5 du MFP : la ligne est basse dès que l'une des deux est active.
//
//  Modèle ROTATIONNEL dérivé d'Hatari (fdc.c, chemin « _ST ») : machine à états
//  par commande, datée au cycle FDC (≈ cycle CPU à ~8 MHz). On modélise la
//  rotation du disque (impulsions d'index, position tête / secteur), le spin-up
//  ([B] WD177X-00 p. 1-7 : 6 tours), le chargement de tête ([B] p. 1-6 : 15 ms
//  sur 1772), la latence rotationnelle par secteur, le transfert DMA octet par
//  octet (FIFO 16 o) et l'INTRQ datée. Le débit MFM réel ([B] p. 1-1 : 250 kbit/s,
//  soit 256 cyc/octet à 8 MHz) et le spin-up débloquent les jeux à track-loader
//  maison (Arkanoid…). Référence d'implémentation, PAS vérité matérielle :
//  [D] Hatari fdc.c @ f0736b24 ; la fiche prime (références et empreinte en tête de
//  Fdc.cpp, écarts connus marqués « ⚠ [B] » sur place).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "io/StxImage.hpp"
#include "io/WrittenTrack.hpp"
#include "io/Acsi.hpp"

class Bus;
class YM2149;
class Mfp;
class Ncr5380;

// Événements sonores « mécaniques » du lecteur (purement cosmétiques). Le cœur
// ne fait que les SIGNALER ; c'est le frontend qui joue les échantillons WAV
// (miniaudio côté GUI, Web Audio côté WASM) — cf. roms/drivesound/. Ainsi
// neost_core reste sans aucune dépendance audio.
enum class FdcSound {
    MotorOn,   // accès disque → moteur énergisé (boucle ronron + spin-up si arrêté)
    Step,      // un pas de tête (STEP) → « clic »
    Seek,      // déplacement multi-pistes (RESTORE/SEEK) → bruit de seek
    MotorOff,  // moteur coupé (après N tours sans commande) → arrêt de la boucle
    Index,     // impulsion d'index (1/tour) → léger « tic » périodique moteur tournant
};

class Fdc {
public:
    Fdc(Bus& bus, YM2149& psg, Mfp& mfp) : bus_(bus), psg_(psg), mfp_(mfp) {}

    // Branche l'ordonnanceur : la machine à états du FDC est datée via la source
    // Scheduler::FDC (chaque phase reprogramme l'événement au cycle voulu).
    void setScheduler(Scheduler* s) { sched_ = s; }

    // Branche le « puits » de sons mécaniques (cf. FdcSound). Optionnel : sans
    // sink, le FDC reste silencieux. Posé par le frontend (thread émulation).
    void setSoundSink(std::function<void(FdcSound)> fn) { soundSink_ = std::move(fn); }
    // Où trouver, CHEZ CE FRONTEND, la disquette qu'un état autonome nomme (restoreMedia) :
    // l'état d'un autre joueur en réseau désigne SES fichiers, et un état forgé pourrait
    // nommer n'importe quel fichier de l'hôte. Le résolveur rend un chemin local À LUI
    // (vide : rien, et l'état est refusé) ; le contenu, lui, vient de l'état (une .st y
    // est entière). Appelé pour TOUT chemin d'un état autonome, et pour une copie de la
    // session dont le fichier a disparu. Sans résolveur, le chemin de l'état seul.
    void setMediaPathResolver(std::function<std::string(const std::string&)> fn) { mediaResolver_ = std::move(fn); }
    void setStatePathBase(const std::string& base) { statePathBase_ = base; }   // cf. util/StatePath.hpp
    // Où un état autonome peut RECRÉER une disquette disparue (recreateMediaFile, cas du
    // web) : sans filtre, partout où recreateMediaFile l'admet (absolu, sans « .. ») ; un
    // état forgé y créait un fichier n'importe où dans le FS. Le frontend le borne à ses
    // propres dossiers de disquettes.
    void setMediaRecreateFilter(std::function<bool(const std::string&)> fn) { recreateFilter_ = std::move(fn); }

    // « FDC rapide » (équivalent de `hatari --fastfdc`) : divise les délais de
    // COMMANDE et de TRANSFERT par un facteur fixe pour accélérer les accès disque
    // (chargements 10× plus courts). La ROTATION du disque (impulsions d'index,
    // spin-up, arrêt moteur) reste au rythme réel, comme Hatari. ⚠ Peut casser les
    // programmes au track-loader maison qui dépendent du débit physique du WD1772.
    void setFastFdc(bool on) { fastFloppy_ = on; }
    // Graine de la position angulaire tirée au premier tour moteur : le vrai disque n'a pas d'angle
    // défini à la mise sous tension, et un chargement peut en dépendre. Outil de mesure, jamais d'un étalon.
    void setIndexSeed(uint32_t seed) { rng_ = seed ? seed : 1; }

    // Lecteur BRANCHÉ ou non (port de Hatari FDC_Drive_Set_Enable, option
    // `--drive-b off`). Un lecteur débranché se comporte comme « aucun lecteur
    // sélectionné » : pas d'index, TR00/INDEX/WPRT éteints, Restore qui n'atteint
    // jamais la piste 0 ([D] fdc.c:1597, 2670-2679, 4856-4857 @ f0736b24 ; [B] ces trois entrées, actives
    // basses, sont tirées au +5 V par 1 kΩ : schéma 1040ST C070787, p. PDF 1). C'est ce que
    // sonde le TOS au boot pour compter ses lecteurs : B débranché → _nflops ($4A6) = 1,
    // et GEMDOS demande « Insert disk B: » dans A.
    // [C] TOS 1.04 UK $FC16BA-$FC172C : la sonde appelle flopini pour les lecteurs 0 et 1 et n'augmente
    //     $4A6 que s'il rend 0. flopini ($FC0EF0) fait un Restore et exige TR00 (bit 2 du statut,
    //     $FC1528-$FC1532) ; sinon il va à la piste 10, réessaie une fois et rend l'erreur.
    void setDriveEnabled(int drive, bool on) { driveEnabled_[drive & 1] = on; refreshDriveSide(); }
    bool driveEnabled(int drive) const { return driveEnabled_[drive & 1]; }
    // [B] Atari SF354 Owner's Manual, « Connecting the Drive » : lecteur simple
    // face. Ce réglage concerne la tête du lecteur, indépendamment de l'image.
    void setDriveDoubleSided(int drive, bool on) { driveDoubleSided_[drive & 1] = on; }

    // Un appel par VBL réelle, indépendamment de la durée de la trame.
    void onVbl() { if (vblCounter_ < INT64_MAX - 36) ++vblCounter_; }

    // A14 — écriture HÔTE des images disquette (write-through). ON par défaut :
    // NeoST persiste chaque secteur écrit au fil de l'eau, ce qui est le bon
    // comportement pour un utilisateur (une coupure ne perd pas la sauvegarde du
    // jeu). C'est en revanche un PIÈGE pour les campagnes de test : deux images
    // SUIVIES PAR GIT ont été modifiées dans l'arbre par des runs (Eliminator le
    // 2026-08-25, disks/diskA.st par le test F du diagnostic le 2026-08-27).
    // Coupé (--disk-ro), la machine invitée ne voit AUCUNE différence — les
    // écritures vont toujours dans dk.image, donc les relectures les voient — et
    // seul le fichier hôte est épargné. Ce n'est PAS une protection en écriture
    // (dk.writeProtect), qui elle changerait ce que le programme observe.
    void setHostWriteBack(bool on) { hostWriteBack_ = on; }
    bool hostWriteBack() const { return hostWriteBack_; }
    // Languette de protection forcée sur les DEUX lecteurs, quels que soient les droits du
    // fichier image (option « Write-protect floppies » du cœur libretro). Contrairement à
    // setHostWriteBack, le programme le VOIT : bit WPRT du WD1772, écritures refusées.
    // Réglage, pas état (comme driveEnabled_) : non sérialisé, effet immédiat sur la
    // prochaine commande ([B] WD177X-00 p. 1-4 : WPRT échantillonné au départ d'une
    // commande d'écriture). Faux par défaut : aucun étalon ne change.
    void setForceWriteProtect(bool on) { forceWriteProtect_ = on; }
    bool forceWriteProtect() const { return forceWriteProtect_; }
    void setDriveWriteProtect(int drive, bool on) { driveWriteProtect_[drive & 1] = on; }
    // Languette de la disquette montée, remise à zéro au prochain montage.
    bool diskWriteProtectForced(int drive) const {
        drive &= 1;
        return drive_[drive].writeProtect || forceWriteProtect_ || driveWriteProtect_[drive];
    }
    bool diskWriteProtected(int drive) const {
        return diskWriteProtectForced(drive) || drive_[drive & 1].writeProtectTab;
    }
    void setDiskWriteProtectTab(int drive, bool on) {
        auto& disk = drive_[drive & 1];
        if (disk.present()) disk.writeProtectTab = on;
    }
    // Densité $FF860E posée par le dernier accès d'écriture (le registre est en écriture
    // seule sur Mega STE : cf. Fdc::read8) — pour les bancs.
    uint16_t densityMode() const { return densityMode_; }
    // Même chose pour la seule disquette montée dans `drive` (jusqu'au prochain montage).
    void setDiskHostWriteBack(int drive, bool on) {
        auto& disk = drive_[drive & 1];
        if (disk.hostWriteBack != on) {
            disk.hostWriteBack = on;
            touchMedia(disk);  // le retour arrière conserve ce réglage dans MediaCopy
        }
    }
    bool diskHostWriteBack(int drive) const { return drive_[drive & 1].hostWriteBack; }
    // Écrit la disquette entière dans son fichier hôte (compagnon .wd1772 pour une
    // STX/IPF), si le réglage l'autorise : quand la recopie vient d'être rallumée, les
    // secteurs écrits entre-temps ne sont qu'en mémoire, et la recopie au fil de l'eau
    // n'en reprendrait que les suivants.
    void persistDisk(int drive);
    bool fastFdc() const { return fastFloppy_; }

    // Monte/éjecte une image (.st, .msa, .dim, .stx, .ipf) dans le lecteur `drive`
    // (0 = A, 1 = B). Refuse l'image déjà montée dans l'AUTRE lecteur (cf. sameHostFile) :
    // la garde vit ici, et non dans chaque frontal, pour couvrir GUI, headless
    // (--disk X --diskb X), serveur, web et Android d'un coup.
    bool loadImage(const std::string& path, int drive = 0);
    void eject(int drive = 0);
    bool hasUnsavedTracks(int drive) const {
        const auto& dk = drive_[drive & 1];
        return !dk.stOverride.empty() || dk.writePending || (dk.raw && dk.image.size() != dk.host->image.size());
    }
    // Deux chemins désignent-ils le MÊME fichier hôte ? Canonique d'abord (liens,
    // « ./ », casse d'un système de fichiers qui l'ignore), lexical en repli quand l'un
    // des deux n'existe pas. Publique : la GUI s'en sert pour son message.
    static bool sameHostFile(const std::string& a, const std::string& b);
    // Compagnon STX/IPF déduit de la signature de l'image, avant le montage.
    static std::string imageCompanionPath(const std::string& path);

    // Auto-test déterministe du couple encodeMsa/decodeMsa (aucun disque requis) :
    // le ré-encodage .MSA réécrit le fichier de l'utilisateur, un aller-retour non
    // byte-exact détruirait sa disquette. Appelé par neost-headless --msa-selftest.
    bool msaSelfTest();
    // Auto-test du retour arrière côté média : écriture, changement et éjection annulés,
    // contenu en mémoire ET fichier hôte. Appelé par neost-headless --rewind-test.
    bool mediaSelfTest();

    // Monte une image de disque dur ACSI (dump de secteurs brut) sur la cible
    // `target` (0-7, généralement 0). Le TOS/EmuTOS détecte le périphérique au boot,
    // lit la table de partitions et monte les partitions FAT (C:, D:…). Cf. io/Acsi.hpp.
    bool mountAcsi(const std::string& path, int target = 0) { return acsi_.mount(target, path); }
    bool replaceAcsiImage(const std::string& path, int target = 0) { return acsi_.replaceImage(target, path); }
    bool unmountAcsi() { return acsi_.unmountAll(); }
    bool unmountAcsi(int target) { return acsi_.unmountTarget(target); }
    bool acsiActive() const { return acsi_.anyEnabled(); }
    // Empreinte de l'image montée sur `target` (chemin + taille), 0 si aucune — portée
    // par l'en-tête des save-states (Machine::stateHeaderOk), cf. Acsi::imageFingerprint.
    uint32_t acsiImageFingerprint(int target) const { return acsi_.imageFingerprint(target); }
    // Calque d'écriture ACSI (cf. Acsi::setWriteOverlay) : état autonome, cœur libretro.
    void setAcsiWriteOverlay(bool on, bool writeBack = true) { acsi_.setWriteOverlay(on, writeBack); }
    bool setAcsiOverlayOrigin(int target, const std::string& origin) { return acsi_.setOverlayOrigin(target, origin); }
    std::size_t acsiOverlayBytes() const { return acsi_.overlayBytes(); }
    bool setAcsiOverlayStandalone(int target) { return acsi_.setOverlayStandalone(target); }
    // Le contrôleur ACSI, pour la partie disques durs d'un état autonome (Machine).
    Acsi& acsi() { return acsi_; }
    const Acsi& acsi() const { return acsi_; }
    bool acsiAnyImage() const { return acsi_.anyImage(); }
    const std::string& acsiMountedPath(int target = 0) const { return acsi_.mountedPath(target); }
    int  acsiPartitionCount() const { return acsi_.partitionCount(); }
    // UltraSatan (extension NeoST, cf. io/UltraSatan.hpp) : 2 slots SD sur 2 cibles.
    void attachUltraSatan(UltraSatan* dev, int firstTarget) { acsi_.attachUltraSatan(firstTarget, dev); }
    void detachUltraSatan() { acsi_.detachUltraSatan(); }
    int  usatanFirstTarget() const { return acsi_.usatanFirstTarget(); }
    // SCSI du Falcon030 : le 53C80 répond au DMA ST en mode HDC à la place de l'ACSI, qui
    // n'existe pas sur cette machine. nullptr ailleurs (Machine::reconfigure).
    void attachFalconScsi(Ncr5380* scsi) { scsi_ = scsi; }
    // Échéance Scheduler::SCSI_F : le SDMA a servi le DRQ du 5380 (cf. falconScsiDma).
    void onFalconScsiEvent();
    // IRQ du 5380 → HDINT → GPIP5 (Mfp::setScsiLine) : re-dérivée après un chargement d'état.
    void syncFalconScsiIrq();
    bool inserted(int drive = 0) const { return drive_[drive & 1].present(); }
    bool selectedFloppyInserted() const {
        const int drive = selectedDrive();
        return drive >= 0 && inserted(drive);
    }
    // Moteur du lecteur en marche : bit 7 du registre d'état ([B] WD177X-00, « Status
    // Register », bit S7 Motor On). Sert au témoin du lecteur et au chargement accéléré
    // du cœur libretro.
    bool motorOn() const { return (str_ & 0x80) != 0; }
    enum class FloppyActivity { Idle, Motor, Read, Write };
    // Vue en lecture seule de la commande et du moteur du lecteur sélectionné.
    FloppyActivity floppyActivity(int drive) const;
    // Une commande disquette en cours sur un lecteur qui porte un média : la machine
    // ATTEND le disque. Le moteur seul ne le dit pas — sans disquette, le WD1772 ne voit
    // aucune impulsion d'index et ne coupe jamais le moteur. Sert le chargement accéléré
    // du cœur libretro.
    bool floppyCommandActive() const {
        return command_ != 0 && driveSel_ >= 0 && drive_[driveSel_].present();
    }
    // Une commande disquette en cours sur un lecteur VIDE : elle n'aboutira pas, le programme
    // attend son délai de garde (1,5 s et plus au TOS, avec ses reprises).
    bool emptyDriveCommandActive() const {
        return command_ != 0 && driveSel_ >= 0 && !drive_[driveSel_].present();
    }
    // Secteur LOGIQUE `lsn` (512 octets) de la disquette montée, lu HORS émulation : ni
    // la tête, ni l'horloge, ni l'état ne bougent. Pour un frontend qui veut le
    // catalogue d'une image (io/FloppyCatalog). STX/IPF : géométrie tirée du BPB du
    // secteur de boot, secteur trouvé par son champ ID. Faux si absent, illisible
    // ou sur une face sans tête, pour que l'autorun ne contourne pas le lecteur.
    bool readLogicalSector(int drive, int lsn, uint8_t* out512) const;
    const std::string& mountedPath(int drive = 0) const { return drive_[drive & 1].path; }
    const std::string& mountedCompanionPath(int drive = 0) const { return drive_[drive & 1].wd1772Path; }

    // --- Retour arrière (core/Rewind) -------------------------------------------
    // Le save-state ne porte pas le contenu des disquettes (le fichier hôte le porte,
    // écrit au fil de l'eau). Le retour arrière copie donc le média à part, et seulement
    // quand il a changé : chaque montage, éjection ou écriture donne au lecteur une
    // GÉNÉRATION neuve, unique sur toute la session. Hors save-state, volatile.
    struct MediaCopy;                                  // opaque : chemin, octets .ST, overlays
    uint64_t mediaGeneration(int drive) const { return drive_[drive & 1].gen; }
    // Écritures STX depuis le lancement : leurs overlays et le .wd1772 compagnon ne se
    // copient pas, un retour arrière ne franchit donc pas une écriture STX.
    uint64_t stxWrites() const { return stxWrites_; }
    void     noteStxWriteForTest() { ++stxWrites_; }   // --rewind-test : sans STX ni programme qui écrive
    std::shared_ptr<const MediaCopy> copyMedia(int drive) const;
    bool matchesMediaCopy(int drive, const MediaCopy& copy) const;
    // Remonte le média copié (chemin, puis contenu .ST et overlays) et réécrit le fichier
    // hôte au même instant. Faux si l'image ne se remonte plus.
    bool restoreMedia(int drive, const MediaCopy& copy);
    // Prépare les deux lecteurs avant de rappeler la restauration de la machine.
    // Un refus (média ou état) conserve les lecteurs et leurs fichiers hôtes.
    bool restoreMediaPair(const MediaCopy* a, const MediaCopy* b,
                          const std::function<bool()>& loadState);
    static uint64_t mediaCopyGeneration(const MediaCopy& copy);
    static std::size_t mediaCopyBytes(const MediaCopy& copy, std::set<const void*>* mounts = nullptr);
    // États AUTONOMES (Machine::saveStateWithMedia) : le média d'un lecteur en octets.
    // writeMedia écrit le lecteur VIVANT (sans copie intermédiaire de ~720 Ko) ;
    // readMediaCopy relit le même format en copie restaurable. Une copie relue porte une
    // génération ÉTRANGÈRE (kForeignGen) : les générations ne valent qu'à l'intérieur
    // d'une session, et une égalité fortuite avec celle du lecteur sauterait la remontée.
    // Une image STX/IPF y porte son chemin et son overlay d'écriture (format .wd1772) ;
    // `stxOverlay` faux relit un état v1, où l'overlay manquait (il reste alors tel quel).
    static constexpr uint64_t kForeignGen = ~uint64_t(0);
    void writeMedia(StateArchive& ar, int drive) const;
    static std::shared_ptr<const MediaCopy> readMediaCopy(StateArchive& ar, bool stxOverlay = true);
    // Recrée le fichier hôte d'une copie relue quand il N'EXISTE PLUS — cas du web, où
    // une disquette déposée vit dans le FS virtuel de la page et disparaît au
    // rechargement, alors que l'état autonome en porte les octets. Écrit l'image dans
    // le conteneur que son extension annonce (.msa encodée, .dim avec en-tête, brute
    // sinon), pour qu'un export du fichier reste honnête. N'écrase JAMAIS un fichier
    // présent ; refuse un chemin relatif ou portant « .. » (le chemin vient d'un état,
    // donc d'un fichier que l'utilisateur a pu recevoir) et une copie STX (rien à
    // écrire). Vrai si le fichier existe en sortie.
    static bool recreateMediaFile(const MediaCopy& copy, std::string* created = nullptr);
    // recreateMediaFile là où le filtre l'admet (setMediaRecreateFilter) ; ailleurs, rien
    // n'est créé et la réponse est vraie : au résolveur de restoreMedia de trancher.
    bool recreateMediaIfAllowed(const MediaCopy& copy, std::string* created = nullptr) const;
    // Une commande est en cours sur un STX : ses dates suivent la piste réelle, on n'y
    // prend pas d'instantané. Sur un .ST le save-state porte la commande entière : l'exclure
    // aussi priverait de retour arrière les chargeurs qui lisent sans relâche.
    bool stxCommandActive() const {
        return command_ != 0 && driveSel_ >= 0 && drive_[driveSel_].imgType == FloppyDisk::IMG_STX;
    }

    // MMIO $FF8600-$FF860F (accès octets ; le 68000 y fait des mots big-endian).
    uint8_t read8(uint32_t addr);
    void    write8(uint32_t addr, uint8_t v);

    // Échéance de la machine à états (Scheduler::FDC) : avance la commande en
    // cours d'une ou plusieurs phases et reprogramme la prochaine échéance.
    void    onFdcEvent();

    // Échéance ACSI indépendante des commandes du WD1772 : IRQ post-DMA.
    void    onAcsiIrq();
    // Le délai ACSI est compté en cycles CPU, à convertir dans l'horloge bus.
    void    onCpuSpeedChange(bool was16Mhz, bool is16Mhz);

    // Reset matériel (bouton reset / power-cycle) — port de Hatari FDC_Reset
    // ([D] fdc.c:1189-1232 @ f0736b24) : registres WD1772, machine à états, DMA/FIFO et
    // INTRQ au repos ; à froid, TR/DR et le mot $FF8604 rémanent sont aussi effacés.
    // Les images montées et la position physique des têtes survivent.
    // [B] WD177X-00 p. 1-2 (broche MR), p. 1-23 (tMR ≥ 50 µs) : l'impulsion réinitialise
    // la puce et son registre d'état, sans détailler TR, SR ni DR.
    void    reset(bool cold);

    // Sauvegarde/restauration de l'état RUNTIME du contrôleur (WD1772 + DMA).
    // Méthode SYMÉTRIQUE (même code save/load, cf. StateArchive). Inline pour
    // l'accès aux membres privés. Ne sérialise PAS le CONTENU des images disque
    // (drive_[].image, ->stx, path, géométrie, wd1772Path) : ils sont rechargés
    // depuis le fichier .st/.stx, pas depuis la save-state. On sérialise en
    // revanche la POSITION physique de la tête et l'état de transition (Mediach)
    // de chaque lecteur, plus tous les registres/état DMA/FIFO/rotation. Le
    // contrôleur ACSI (acsi_) et les liaisons (bus_/psg_/mfp_/sched_/soundSink_)
    // sont hors périmètre.
    void serialize(StateArchive& ar, bool tt = false, bool doubleFifo = true) {
        if (tt) ar(ttDiskChanged_);
        ar(vblCounter_);
        ar.check(vblCounter_ >= 0 && vblCounter_ <= INT64_MAX - 36, "Fdc::VBL counter");
        // --- Position physique / transition par lecteur (PAS le contenu image) ---
        for (int d = 0; d < 2; ++d) {
            ar(drive_[d].headTrack);        // position PHYSIQUE de la tête
            // Borné comme stxNextSector_/fifoSize_ : hors [0, 90] (= MAX_TRACK,
            // Fdc.cpp), les clamps par ÉGALITÉ d'updateSeek/updateStep (ht == 0 /
            // == MAX_TRACK) ne retiennent plus la tête — elle marche arbitrairement
            // loin (RNF partout jusqu'au remontage).
            ar.check(drive_[d].headTrack >= 0 && drive_[d].headTrack <= 90,
                     "Fdc::headTrack hors [0, 90]");
            ar(drive_[d].transitionPhase);  // phase Mediach (éjection/insertion)
            ar(drive_[d].transitionEndVbl);
            ar(drive_[d].transitionPhase2);
            ar(drive_[d].transitionEndVbl2);
            ar.check(drive_[d].transitionPhase >= 0 && drive_[d].transitionPhase <= 2 &&
                     drive_[d].transitionPhase2 >= 0 && drive_[d].transitionPhase2 <= 2,
                     "Fdc::media transition phase");
            ar.check(drive_[d].transitionEndVbl >= 0 &&
                     drive_[d].transitionEndVbl <= INT64_MAX - 18 &&
                     drive_[d].transitionEndVbl2 >= 0,
                     "Fdc::media transition deadline");
        }

        // --- Registres internes WD1772 ---
        ar(cr_);
        ar(tr_);
        ar(sr_);
        ar(dr_);
        ar(str_);
        ar(stepDir_);
        // STEP fait « ht += stepDir_ » et les butées testent l'égalité : toute autre
        // valeur fait sortir la tête de [0, MAX_TRACK].
        ar.check(stepDir_ == 1 || stepDir_ == -1, "Fdc::stepDir_ hors {-1, +1}");
        ar(side_);
        ar(driveSel_);
        ar(irqSignal_);
        ar(densityMode_);

        // --- Machine à états des commandes ---
        ar(command_);
        ar(commandState_);
        ar(commandType_);
        ar(replaceCommandPossible_);
        // Option de session, confrontée par l'en-tête : le corps ne la change pas.
        { bool fast = fastFloppy_; ar(fast); ar.check(fast == fastFloppy_, "Fdc::fastFloppy_ differs from the session"); }
        ar(delayIndexPaced_);
        ar(statusTypeI_);
        ar(statusTemp_);
        ar(indexCounter_);
        ar(interruptCond_);

        // --- Champ ID du prochain secteur ---
        ar(nextID_TR_);
        ar(nextID_SR_);
        ar(nextID_LEN_);
        ar(nextID_CRCOK_);
        ar(stxNextSector_);
        // ⚠ Borne BASSE indispensable : les trois sites STX (readSectorStx,
        // writeSectorStx, readAddressStx) ne testent que `>= sectorsCountView()`.
        // Négatif, l'index indexait AVANT le vecteur — lecture hors bornes, et
        // ÉCRITURE pour writeSectorStx (sec.saveIndex). Chez Hatari le champ
        // homologue est un uint8_t, donc structurellement positif ; NeoST l'a
        // élargi en int sans reposer la borne.
        ar.check(stxNextSector_ >= 0 && unsigned(stxNextSector_) < 256 * StxImage::kMaxCaptureTurns);

        // --- Modèle rotationnel (impulsion d'index + PRNG de phase) ---
        ar(indexTime_);
        ar.check(indexTime_ >= 0, "Fdc::indexTime_ négatif");
        ar(fdcConvRem_);
        ar.check(fdcConvRem_ >= -1 && fdcConvRem_ < 32000000, "Fdc::fdcConvRem_ out of range");
        ar(rng_);

        // --- Contrôleur DMA ---
        ar(dmaMode_);
        ar(dmaAddr_);
        ar(dmaSectorCount_);
        ar(dmaBytesInSector_);
        ar(dmaBytesToTransfer_);
        ar.check(dmaBytesToTransfer_ >= -1 && dmaBytesToTransfer_ <= 256 * 512,   // −1 : post-décrément de fin de transfert
                 "Fdc::dmaBytesToTransfer_ hors plage");
        // Les octets RAM → disque sont alignés à droite, ceux du sens inverse à gauche.
        const bool writing = (dmaMode_ & 0x100) != 0;
        if (doubleFifo) ar.arr(fifo_);
        else {
            if (ar.loading()) for (auto& b : fifo_) b = 0;
            ar.raw(fifo_ + (writing ? 16 : 0), 16);
        }
        ar(fifoSize_);
        ar.check(fifoSize_ >= 0 && fifoSize_ <= (doubleFifo && writing ? 32 : 15));
        ar(dmaError_);
        ar(ff8604recent_);
        ar(ctrlHi_);
        ar(dataHi_);

        // --- Tampon de transfert FDC↔DMA ---
        ar.vec(buf_);              // std::vector<uint8_t>
        ar.podVec(bufTiming_);     // std::vector<uint16_t>
        ar(bufPos_);
        // Invariants : buf_/bufTiming_ grandissent toujours ensemble (bufferAddTiming)
        // et bufPos_ les indexe — des valeurs restaurées incohérentes liraient hors tas.
        ar.check(buf_.size() == bufTiming_.size());
        ar.check(bufPos_ >= 0 && static_cast<std::size_t>(bufPos_) <= buf_.size());
        ar.check(driveSel_ >= -1 && driveSel_ <= 1);   // indexe drive_[2] (−1 = aucun)

        // v73 : champ ID retenu sous la tête sur une piste réécrite en mémoire (stOverride),
        // pendant de stxNextSector_. Les états avec médias portent ces pistes : sans lui, un
        // READ SECTOR repris entre l'ID et ses données finissait en RNF.
        ar(ovSecIdx_);

        // --- Contrôleur ACSI (état de commande ; config/images hors-snapshot) ---
        acsi_.serialize(ar);

        // La densité par lecteur n'est PAS sérialisée (dérivée du média + piste) :
        // on la recalcule depuis le headTrack restauré (sinon elle resterait celle
        // de la piste courante d'AVANT le load — écart sur STX à densité mixte).
        if (ar.loading()) { updateFloppyDensity(0); updateFloppyDensity(1); }
    }

    // Relit lecteur/face depuis le port A du PSG ; au CHANGEMENT de lecteur, réinitialise
    // la référence d'index du modèle rotationnel (port de FDC_SetDriveSide, fdc.c).
    // PUBLIC (et non plus privé) parce que le PSG doit POUSSER : Hatari appelle
    // FDC_SetDriveSide depuis l'écriture du port A ([D] psg.c:419-420 @ f0736b24), et NeoST fait de même
    // via Machine (setPortASink). Sans cette poussée, un programme qui écrit sa commande
    // FDC AVANT de sélectionner le lecteur reste bloqué avec driveSel_ = -1 — cf. D-PSG.
    // Idempotent : ne ré-ancre l'index que si le lecteur a effectivement changé.
    void     billDmaCycles(int n);           // stall CPU du DMA FDC (cf. .cpp, D3)
    void     noteFifoFlush();                // sonde NEOST_FDC_FLUSH_DIAG (cf. .cpp)
    void     refreshDriveSide();

private:
    bool loadImage(const std::string& path, int drive, bool probe);

    // Dernier contenu hôte connu de ce montage. Les copies locales de retour
    // arrière le partagent pour reconnaître le fichier même après éjection.
    // Les octets de chaque instantané invité restent indépendants et immuables.
    struct HostMedia {
        std::vector<uint8_t> image;
        std::shared_ptr<const StxImage::CompanionContents> companion;
        std::vector<uint8_t> container;   // MSA encodée ou en-tête DIM, vide pour une ST
    };

    // Une disquette montée (lecteur A ou B).
    struct FloppyDisk {
        std::vector<uint8_t> image;             // contenu (.st brut, .msa décompressé)
        std::shared_ptr<HostMedia> host = std::make_shared<HostMedia>();
        bool writePending = false;             // écriture complète à retenter, même à taille égale
        std::string          path;              // chemin monté ("" = vide)
        int  spt = 9, sides = 2;                // géométrie (BPB)
        int  density = 1;                       // densité du média : 1=DD, 2=HD, 4=ED (cf. Hatari FloppyDensity)
        int  headTrack = 0;                     // position PHYSIQUE de la tête (≠ registre TR)
        bool writeProtect = false;              // lecture seule imposée au montage
        bool writeProtectTab = false;           // languette manipulable pendant le montage
        // Écritures recopiées dans le FICHIER hôte de CETTE disquette (en plus du réglage
        // global setHostWriteBack). Remis à vrai à chaque montage ; le headless le coupe
        // pour sa disquette par défaut (disks/diskA.st, suivie par git).
        bool hostWriteBack = true;
        // `raw` = le fichier hôte peut être RÉ-ÉCRIT depuis `image`. Vrai pour les trois
        // conteneurs du modèle .ST (brut, .msa, .dim, cf. imgFormat) ; faux seulement pour
        // une image qu'on sait ne pas savoir ré-encoder (STX, ou en-tête .msa/.dim reconnu
        // mais indécodable) — là, réécrire détruirait le fichier de l'utilisateur.
        bool raw = true;
        // Conteneur du fichier hôte, qui décide COMMENT writeBack le met à jour :
        // brut = écriture partielle à l'offset ; .dim = idem décalé de l'en-tête 32 o ;
        // .msa = ré-encodage RLE du fichier ENTIER (port de MSA_WriteDisk).
        enum ImgFormat { FMT_ST = 0, FMT_MSA = 1, FMT_DIM = 2 };
        int  imgFormat = FMT_ST;
        // Géométrie du conteneur MSA au montage (hors save-state, comme image).
        // Le BPB invité peut demander 160 pistes ou un nombre de secteurs ne
        // divisant pas l'image : ces valeurs logiques ne sont pas ré-encodables.
        int  msaSpt = 9, msaSides = 2;

        // Image STX (Pasti) : si présente, le FDC dispatche vers le chemin _STX
        // (champs ID réels, statut par secteur, fuzzy/timing) au lieu du modèle .ST.
        enum ImgType { IMG_ST = 0, IMG_STX = 1 };
        int  imgType = IMG_ST;
        std::unique_ptr<StxImage> stx;          // non nul ⇔ imgType == IMG_STX
        std::string wd1772Path;                 // fichier compagnon des écritures STX ("" = aucun)

        // Pistes .ST reformatées par WRITE TRACK dans une géométrie que le conteneur
        // ne sait pas représenter (IDs hors 1..spt, tailles ≠ 512, IDs étrangers…) :
        // un vrai WD1772 les écrit sans erreur et les relit ([B] WD177X-00 p. 1-13 : tout
        // motif hors $F5-$FE s'écrit tel quel ; p. 1-5 : 128 à 1024 o ; p. 1-18 : variations
        // de format admises sous conditions ; relecture : p. 1-10). NeoST les garde EN
        // MÉMOIRE (états avec médias inclus) jusqu’à un éventuel reformatage complet ;
        // un WRITE TRACK standard ultérieur de la même piste les efface. Clé :
        // (piste physique << 1) | face. Cf. STE_Test v1.9, test F (secteurs 10-18).
        // Lu comme le relira la puce : marques précédées de 3 A1 de synchro ($F5 écrits),
        // CRC relus sur la piste et comparés ([B] WD177X-00 p. 1-13, 1-18 ; cf. parseWrittenTrack).
        using StOverrideSector = wdtrack::Sector;   // cf. io/WrittenTrack.hpp
        struct StOverrideTrack {
            std::vector<uint8_t> raw;           // flux WRITE TRACK tel qu'écrit par le programme
            std::vector<StOverrideSector> secs; // dans l'ordre angulaire
        };
        std::map<int, StOverrideTrack> stOverride;

        // Un disque est présent si on a des octets .ST OU une image STX montée.
        bool present() const { return !image.empty() || stx != nullptr; }
        bool warnedTracks = false;
        uint64_t gen = 0;                       // génération du média (retour arrière, hors état)

        // Détection de changement de média (Mediach) à chaud ([D] Hatari floppy.c:435-501,
        // fdc.c:198-225 @ f0736b24, relevé WPT d'un tiers sur 520 STF rapporté par Hatari) :
        // une éjection/insertion à chaud force brièvement WPRT, ce que TOS surveille pour
        // relire le répertoire. La fiche WD177X-00 est muette : c'est le lecteur. On modélise
        // ce créneau par deux actions datées : la première puis la dernière
        // opposée. 0 = aucune ; 1 = éjection (force WPRT) ; 2 = insertion (ne force rien).
        enum TransitionPhase { TRANS_NONE = 0, TRANS_EJECT = 1, TRANS_INSERT = 2 };
        int     transitionPhase    = TRANS_NONE;
        int64_t transitionEndVbl = 0;         // indice VBL de fin de la première action
        int     transitionPhase2 = TRANS_NONE; // dernière action opposée, après la première
        int64_t transitionEndVbl2 = 0;
    };

    // --- Géométrie / capacités du média (cf. Hatari FDC_Get*PerTrack/Disk) -----
    void     refreshImageGeometry(FloppyDisk& dk); // BPB courant, après montage/écriture du boot
    int      sectorsPerTrack(int drive) const { return drive_[drive].spt; }
    int      sidesPerDisk(int drive)    const;
    int      tracksPerDisk(int drive)   const;
    int      bytesPerTrack()            const;  // piste .ST : 6268 o × facteur de densité (DD/HD/ED)
    int      bytesPerTrackStx(int track, int side) const;       // longueur réelle de la piste STX
    int64_t  cyclesPerRev() const;              // période d'un tour (constante .ST, par piste STX)
    int64_t  fdcToBusCycles(int64_t cycles) const;
    int64_t  busToFdcCycles(int64_t cycles) const;
    int64_t  fdcToBusChained(int64_t cycles, bool chained);   // Falcon : reste porté (cf. Fdc.cpp)

    // --- Densité du média (cf. Hatari FDC_ComputeFloppyDensity & co) -----------
    // La densité (DD=1, HD=2, ED=4) est DÉDUITE de la géométrie : 18 spt → HD,
    // 36 spt → ED (.ST), ou de la longueur réelle de piste (STX). Le débit MFM
    // est multiplié d'autant (256 cyc/octet en DD, 128 en HD) ; la rotation
    // (300 tr/min) ne change pas. Sur Mega STE et TT AJAX, $FF860E (bits 0-1) doit être
    // accordé à la densité du média, sinon RNF/LOST_DATA (CanMachineHandleDensity).
    // [D] fdc.c:131-134, 1898-1920 @ f0736b24. [B] WD177X-00 p. 1-1 ne connaît que 125 et
    // 250 kbit/s, à 8 MHz (p. 1-2) : la fiche est muette sur HD et ED.
    int      computeFloppyDensity(const FloppyDisk& dk, int track, int side) const;
    void     updateTtDiskChange();
    void     stepHead(int direction);
    void     rescaleIndex(int64_t oldPeriod);
    void     rearmIndexWait();
    void     invalidateMediaTransfer();
    void     updateFloppyDensity(int drive);    // rafraîchit FloppyDisk::density (sélection, seek/step)
    int      densityFactor() const;             // facteur du lecteur sélectionné (1 si aucun)
    bool     canHandleDensity() const;          // accord entre lecteur, contrôleur et média
    int      transferDelay(int nbBytes) const;  // n octets MFM en cycles FDC (cf. FDC_TransferByte_FdcCycles)

    // --- Modèle rotationnel : impulsions d'index (cf. Hatari FDC_IndexPulse_*) --
    void     indexInit();                       // ancre l'index à une position « passée » aléatoire (déterministe)
    void     indexCheckUpdate();                // incrémente le compteur si un tour s'est écoulé
    void     indexIncrease(int64_t ipTime);     // valide une impulsion (compteur + son + force-int)
    int      indexCurrentPosBytes() const;      // position tête depuis l'index, en octets (−1 si pas de média)
    int      indexCurrentPosCycles() const;     // position tête depuis l'index, en cycles FDC (STX)
    bool     indexState() const;                // signal d'index actif (cf. INDEX_PULSE_LEN)
    int64_t  nextIndexCycles() const;           // cycles BUS avant la prochaine impulsion (−1 si pas de média)

    // --- Machine à états des commandes (cf. Hatari FDC_Update*Cmd) -------------
    void     executeCommand(uint8_t cmd);       // décode CR, lance la commande, programme le 1er événement
    void     updateStr(uint8_t dis, uint8_t en) { str_ = uint8_t((str_ & ~dis) | en); }
    bool     setMotorOn(uint8_t cr);            // démarre le moteur ; renvoie true si spin-up nécessaire
    int      cmdComplete(bool doInt);           // fin de commande : BUSY tombe, INTRQ, puis MOTOR_STOP ([B] WD177X-00 p. 1-5, p. 1-7)
    bool     verifyTrack();                     // vérif piste type I (toujours OK pour .ST sauf bord)
    int      updateMotorStop();
    int      updateRestore();
    int      updateSeek();
    int      updateStep();
    int      updateReadSectors();
    int      updateWriteSectors();
    int      updateReadAddress();
    int      updateReadTrack();
    int      updateWriteTrack();

    int      typeIPrepare(int cmdId, int runState);   // amorce une commande type I
    int      nextSectorID(int* pFdcCycles);     // latence jusqu'au prochain champ ID (cf. NextSectorID_FdcCycles_ST)
    int      applyFastFdc(int fdcCycles) const; // divise le délai en mode « FDC rapide » (sauf délais cadencés sur l'index)
    int      spinWaitDelay();                   // attente d'une impulsion d'index (spin-up / arrêt moteur)

    // --- Accès « bas niveau » à l'image .ST (cf. Hatari FDC_*_ST). Chacune dispatche
    //     vers sa variante _STX en tête si l'image montée est une STX. -----------
    uint8_t  readSectorST(uint8_t track, uint8_t sector, uint8_t side, int* pSize);
    uint8_t  writeSectorST(uint8_t track, uint8_t sector, uint8_t side, int size);
    uint8_t  readAddressST(uint8_t track, uint8_t sector, uint8_t side);
    uint8_t  readTrackST(uint8_t track, uint8_t side);
    uint8_t  writeTrackBuffer();                // WRITE TRACK : extrait les secteurs du flux écrit
    void     writeBack(FloppyDisk& dk, uint64_t off, uint64_t len);  // recopie dans le .st

    // --- Chemin STX (cf. Hatari FDC_*_STX) : champs ID réels, statut par secteur,
    //     bits fuzzy, timing variable. Utilise stxNextSector_ posé par nextSectorIDStx.
    int      nextSectorIDStx(int* pFdcCycles);
    uint8_t  readSectorStx(int* pSize);
    uint8_t  writeSectorStx(int size);
    uint8_t  readAddressStx();
    uint8_t  readTrackStx(int track, int side);
    unsigned captureTurn(unsigned turns) const;
    StxImage::Sector* foundStxSector();
    uint8_t  writeTrackStx();                   // WRITE TRACK sur STX (flux brut conservé)
    void     stxPersist(FloppyDisk& dk);        // recopie les overlays dans le .wd1772
    void     saveCompanion(FloppyDisk& dk);
    bool     saveStt(FloppyDisk& dk, const std::vector<uint8_t>& image);
    uint8_t  installSttWrite(FloppyDisk& dk, std::unique_ptr<StxImage> image);

    // --- Tampon de transfert FDC↔DMA (cf. Hatari FDC_Buffer_*) ----------------
    // Chaque octet porte un TIMING (cycles FDC) : 256/densité pour .ST (bufferAdd),
    // ou variable pour STX (bufferAddTiming, secteurs « variable bit width »).
    void     bufferReset() { buf_.clear(); bufTiming_.clear(); bufPos_ = 0; }
    void     bufferAdd(uint8_t b);              // timing = transferDelay(1)
    void     bufferAddTiming(uint8_t b, uint16_t t) { buf_.push_back(b); bufTiming_.push_back(t); }
    // Les trois lectures sont BORNÉES : bufPos_ est restauré d'un save-state (où
    // bufPos_ == buf_.size() est un état LÉGITIME — tampon entièrement consommé,
    // ou vidé par bufferReset), et un état forgé peut entrer directement dans un
    // TRANSFER_LOOP sans passer par le TRANSFER_START qui teste bufferSize() == 0.
    // Hors tampon on rend l'octet d'une piste non formatée ($ff) : la machine à
    // états enchaîne alors sur son état CRC/COMPLETE comme en fin de transfert.
    uint8_t  bufferReadByte() {
        if (bufPos_ < 0 || static_cast<std::size_t>(bufPos_) >= buf_.size()) { ++bufPos_; return 0xff; }
        return buf_[bufPos_++];
    }
    uint16_t bufferReadTiming() const {
        if (bufPos_ < 0 || static_cast<std::size_t>(bufPos_) >= bufTiming_.size()) return 0;
        return bufTiming_[bufPos_];
    }
    uint8_t  bufferReadBytePos(int i) const {
        if (i < 0 || static_cast<std::size_t>(i) >= buf_.size()) return 0xff;
        return buf_[i];
    }
    int      bufferSize() const { return int(buf_.size()); }

    // --- DMA FIFO 16 octets (cf. Hatari FDC_DMA_FIFO_Push/Pull) ----------------
    void     fifoPush(uint8_t b);               // octet lu du FDC → FIFO → RAM (par blocs de 16)
    uint8_t  fifoPull();                         // octet RAM → FIFO → FDC (par blocs de 16)
    void     flushPartialFifo();                 // Falcon : bit 5 de $FF8606, FIFO incomplète → RAM
    void     prefetchWrite();                   // STE : deux blocs avant le premier DRQ
    void     dmaResetFifo();                     // bascule du bit 8 de $FF8606 : reset DMA
    void     writeDmaAddressByte(uint32_t addr, uint8_t value); // retenue CPU STF + masque
    uint16_t dmaStatusWord() const;
    void     registerWait();                    // WaitState(4 CPU), une fois par mot

    // --- IRQ / INTRQ (câblée sur GPIP5 + canal 7 du MFP) ----------------------
    void     fdcSetIrq(uint8_t source);
    void     fdcClearIrq();
    void     setIntrqLine(bool on);             // pilote la ligne GPIP5 (+ canal 7 sur front)

    // --- Contrôleur ACSI (disque dur, $FF8606 bit DMA_CSACSI) -----------------
    // Le DMA/FDC route les accès $FF8604/06 vers le contrôleur ACSI `acsi_` (port de
    // hdc.c) quand le bit DMA_CSACSI est posé. Réception octet par octet (broche A1 =
    // DMA_A0), puis transfert DMA RAM↔image piloté ICI (on possède dmaAddr_/dmaMode_
    // et le plan mémoire). Après chaque octet accepté, IRQ HDC (= INTRQ/GPIP5) levée
    // si la cible est peuplée → le pilote/TOS poursuit ; cible vide → « pas de disque ».
    Acsi     acsi_;
    void     writeAcsi(uint32_t addr, uint8_t v);   // un octet de commande ACSI
    void     acsiDmaTransfer();                      // transfert DMA RAM↔image (Acsi_DmaTransfer)
    void     clearHdcIrq();                          // n'acquitte pas une IRQ disquette

    // --- SCSI du Falcon030 (5380 derrière le SDMA, cf. falconScsiRead dans Fdc.cpp) ----
    Ncr5380* scsi_ = nullptr;
    uint8_t  falconScsiRead(unsigned reg);
    void     falconScsiWrite(unsigned reg, uint8_t v);
    void     falconScsiDma();                        // DRQ servi par l'adresse et le compte DMA
    bool     falconScsiDmaReady(bool& send) const;

public:
    // Boîtier de test DMA du kit Field Service (test « D DMA Port » des diagnostics
    // Atari) : cible ACSI 0, protocole à UN octet de commande — $10 = le boîtier
    // AVALE count×512 octets (RAM→port), $08 = il les REND (port→RAM). Le transfert
    // est immédiat, le compteur de secteurs décompte à ZÉRO, l'adresse DMA avance,
    // IRQ GPIP5 de fin (le test vérifie les trois : D0/D1/D3). Matériel de banc
    // d'atelier, pas de la machine : OFF par défaut, non sérialisé (cf. Mfp::loopback_).
    void     setDmaFixture(bool plugged) { dmaFixture_ = plugged; }
private:
    void     dmaFixtureTransfer(bool toFixture);     // exécute $10/$08 du boîtier
    bool     dmaFixture_ = false;
    std::vector<uint8_t> dmaFixtureBuf_;             // mémoire du boîtier (dernier bloc avalé)

    int      currentSide() const;               // face d'après le port A du PSG
    int      selectedDrive() const;             // 0 = A, 1 = B, -1 = aucun (PSG port A)

    // Renvoie true tant que la phase d'éjection (force WPRT=1) du lecteur `drive`
    // est active ; expire la transition quand l'échéance est dépassée. Calqué sur
    // Hatari Floppy_DriveTransitionUpdateState (Force=1 pendant l'éjection).
    bool     transitionForceWprt(int drive);
    void     transitionSetState(int drive, int phase);
    // [D] Hatari includes/floppy.h:20 @ f0736b24 (FLOPPY_DRIVE_TRANSITION_DELAY_VBL, « min of 16
    // VBLs ») : durée d'une insertion ou d'une éjection. [F] Sur le fer, elle dépend de la main
    // de l'utilisateur : 18 est un choix d'émulateur, pas une mesure.
    static constexpr int64_t kMediaChangeVbl = 18;
    void     emitSound(FdcSound e) { if (soundSink_) soundSink_(e); }

    // Horloge FDC = horloge CPU « live » (sous-instruction si dispo), absolue et
    // continue. La conversion cycles-FDC ↔ cycles-CPU est l'identité sur ST (le
    // WD1772 tourne à ~8,021 MHz, comme le CPU).
    // [B] Schéma 1040ST C070787, p. PDF 3 : 32,084988 MHz ÷ 4 = 8,021247 MHz en PAL. [B] WD177X-00 p. 1-2 (broche 18)
    // veut 8 MHz à 0,1 % près (1 % dans la fiche préliminaire, cf. Fdc.cpp) : le ST est à +0,27 %,
    // et les délais de la fiche valent à 8 MHz.
    int64_t  nowCyc() const { return sched_ ? sched_->liveNow() : 0; }

    std::function<void(FdcSound)> soundSink_;    // bruits mécaniques (cosmétique)
    std::function<std::string(const std::string&)> mediaResolver_;   // cf. setMediaPathResolver
    std::string statePathBase_;                                       // cf. setStatePathBase
    std::function<bool(const std::string&)> recreateFilter_;        // cf. setMediaRecreateFilter

    Bus&     bus_;
    YM2149&  psg_;
    Mfp&     mfp_;

    FloppyDisk drive_[2];                         // lecteurs A et B
    Scheduler* sched_ = nullptr;

    // --- Registres internes WD1772 (cf. FDC_STRUCT) ---------------------------
    uint8_t  cr_ = 0;        // Command Register
    // Piste .ST reformatée hors géométrie sous la tête (cf. FloppyDisk::stOverride).
    FloppyDisk::StOverrideTrack* stOverrideHere();
    // Champ ID retenu par le dernier nextSectorID sur cette piste (nullptr = aucun).
    FloppyDisk::StOverrideSector* stOverrideFound(FloppyDisk::StOverrideTrack* ov);
    int ovSecIdx_ = -1;      // indice dans StOverrideTrack::secs, borné à l'usage (stOverrideFound)
    // L'identité survit au contrôleur tant qu'une copie existe, même si une
    // autre machine est ensuite construite à la même adresse.
    struct MediaSession {};
    std::shared_ptr<const MediaSession> mediaSession_ = std::make_shared<MediaSession>();
    uint64_t mediaSerial_ = 0;   // dernière génération distribuée (cf. mediaGeneration)
    uint64_t stxWrites_ = 0;     // écritures STX persistées depuis le lancement
    void touchMedia(FloppyDisk& dk) { dk.gen = ++mediaSerial_; }
    void tryReformat(FloppyDisk& dk);
    bool stOverrideFromBuffer(FloppyDisk& dk);
    // Champ ID retenu par le dernier nextSectorID, sans champ de données derrière lui
    // (STX : RNF sans CRC ; piste .ST réécrite : pas de marque dans la fenêtre).
    bool foundIdHasNoData();
public:
    // Flux WRITE TRACK → secteurs tels que le WD1772 les relira (marques, CRC, fenêtre de
    // la marque de données). Public pour les auto-tests ; `trackLen` borne la piste relue.
    static std::vector<FloppyDisk::StOverrideSector> parseWrittenTrack(const uint8_t* raw, int n,
                                                                       int trackLen);
private:
    uint8_t  tr_ = 0;        // Track Register
    uint8_t  sr_ = 1;        // Sector Register
    uint8_t  dr_ = 0;        // Data Register (destination des SEEK, [B] WD177X-00 p. 1-3)
    uint8_t  str_ = 0;       // Status Register
    bool     ttDiskChanged_ = true;
    int      stepDir_ = 1;   // sens du dernier pas (+1 / −1) ([B] WD177X-00 p. 1-6, p. 1-8)
    uint8_t  side_ = 0;      // face sélectionnée (0/1)
    int      driveSel_ = -1; // lecteur sélectionné (0/1) ou −1
    uint8_t  irqSignal_ = 0; // sources d'IRQ actives (cf. IRQ_SOURCE_*)
    uint16_t densityMode_ = 0; // $FF860E : bits 0-1 = mode FDC (0x00 DD, 0x03 HD) — porte Mega STE ([D] fdc.c:131-134 @ f0736b24) ; TT, [B] : cf. canHandleDensity

    // État de la machine à états.
    int      command_ = 0;            // commande en cours (CMD_*) ; 0 = inactif
    int      commandState_ = 0;       // sous-état (RUN_*)
    uint8_t  commandType_ = 1;        // 1/2/3/4
    // ⚠ [B] WD177X-00 p. 1-5, 1772-02 p. 1-31 : hors Force Interrupt, aucune commande n'est chargée tant que BUSY
    // est levé. [D] fdc.c:161-168, 4567 @ f0736b24 : remplaçable pendant prepare+spinup. Écart non corrigé, cf. write8.
    bool     replaceCommandPossible_ = false; // remplaçable pendant prepare+spinup
    // Date du dernier $Dx, pour le seul compteur NEOST_F (fdc.force_int_nullified) : non
    // sérialisée, sans effet sur l'émulation.
    int64_t  forceIntClock_ = INT64_MIN;
    int64_t  vblCounter_ = 0;                 // horloge Mediach, sauvegardée
    bool     driveEnabled_[2] = {true, true};   // cf. setDriveEnabled (config, pas d'état)
    bool     driveDoubleSided_[2] = {true, true}; // nombre de têtes, pas de faces de l'image
    bool     driveWriteProtect_[2] = {false, false}; // configuration de la session
    bool     forceWriteProtect_ = false;        // cf. setForceWriteProtect (config, pas d'état)
    bool     selectedHeadPresent() const { return driveSel_ >= 0 && (!side_ || driveDoubleSided_[driveSel_]); }
    bool     fastFloppy_ = false;     // « FDC rapide » (cf. setFastFdc) : délais /N
    bool     hostWriteBack_ = true;   // écrire les secteurs dans le FICHIER (cf. setHostWriteBack)
    bool     delayIndexPaced_ = false;// le délai courant est cadencé sur la rotation (non accéléré)
    bool     statusTypeI_ = true;     // le STR rapporte un statut type I
    uint8_t  statusTemp_ = 0;         // statut intermédiaire (lecture secteur)
    int      indexCounter_ = 0;       // tours comptés (spin-up, motor-off, timeout)
    uint8_t  interruptCond_ = 0;      // condition d'un Force Interrupt (type IV)

    // Champ ID du prochain secteur (rempli par nextSectorID()).
    uint8_t  nextID_TR_ = 0, nextID_SR_ = 1, nextID_LEN_ = 2, nextID_CRCOK_ = 1;
    int      stxNextSector_ = 0;     // secteur STX (octet bas), tour CTR (octet suivant)

    // Position rotationnelle : cycle CPU de la dernière impulsion d'index (0 =
    // inconnue) et PRNG déterministe pour la phase initiale (reproductible →
    // headless byte-exact, mais variable d'un démarrage moteur à l'autre ;
    // [D] fdc.c:2077, 4083 @ f0736b24 : position aléatoire au démarrage du moteur).
    int64_t  indexTime_ = 0;
    // Falcon : reste de la conversion FCCLK → bus d'un événement enchaîné au suivant, en
    // 1/FCCLK de cycle bus ; −1 = la prochaine conversion repart de l'arrondi au plus près.
    int64_t  fdcConvRem_ = -1;
    uint32_t rng_ = 0x2545F491u;
    uint32_t rngNext() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return rng_; }

    // Contrôleur DMA.
    uint16_t dmaMode_  = 0;          // dernier $FF8606 écrit
    uint32_t dmaAddr_  = 0;          // adresse RAM du transfert
    uint16_t dmaSectorCount_ = 0;    // compteur de secteurs ($FF8604 en mode SCREG)
    int16_t  dmaBytesInSector_ = 512;// octets restants dans le secteur DMA courant
    int      dmaBytesToTransfer_ = 0;// octets restants (write sector/track)
    uint8_t  fifo_[32] = {0};
    int      fifoSize_ = 0;
    bool     dmaError_ = false;      // bit 0 de $FF8606 (0 = erreur)
    uint16_t ff8604recent_ = 0;      // dernier mot lu/écrit en $FF8604 (bits inutilisés)
    uint8_t  ctrlHi_ = 0, dataHi_ = 0; // octets hauts latchés (accès mot)

    // Tampon de transfert FDC↔DMA.
    std::vector<uint8_t> buf_;
    std::vector<uint16_t> bufTiming_;   // cycles FDC/octet : 256 pour .ST, variable pour STX
    int      bufPos_ = 0;
};
