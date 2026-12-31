// =============================================================================
//  GemdosHd.hpp — Émulation « disque dur GEMDOS » (port de Hatari gemdos.c).
//
//  Principe (identique à Hatari) : au lieu d'émuler un vrai contrôleur ACSI/IDE,
//  on INTERCEPTE les appels GEMDOS (trap #1) et on redirige les opérations de
//  fichier d'un lecteur virtuel (C:, D:…) vers un dossier de l'OS hôte. Les
//  programmes croient parler à un disque dur Atari ; en réalité tout passe par
//  fopen/fread/opendir… sur le système de fichiers hôte.
//
//  Mécanisme d'interception (port fidèle) : une CARTOUCHE système est exposée à
//  $FA0000 (octets assemblés de cart_asm.s). Au boot, le TOS exécute son C-INIT
//  qui installe un nouveau vecteur GEMDOS ($84) pointant dans la cartouche. Ce
//  code cartouche déclenche des opcodes « illégaux » magiques (8/9/10) que le
//  cœur 68000 (Cpu68k::run) capte et route ici :
//    - 8  GEMDOS   → trap()           : dispatch d'un appel GEMDOS
//    - 9  PEXEC    → pexecBpCreated()  : 2e phase d'un Pexec (chargement+reloc)
//    - 10 SYSINIT  → sysInit()         : installe le hook + le masque de lecteurs
//  Le handler pose les codes condition du SR (N/Z/V) que le code cartouche teste
//  pour décider : exécuter l'ancien vecteur GEMDOS (TOS), revenir (rte), ou Pexec.
//
//  Le cœur ne dépend PAS du GUI : cette émulation vit dans neost_core et tourne
//  donc à l'identique en headless. POSIX uniquement (Linux/macOS, comme Hatari).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "io/GemdosContent.hpp"

class Bus;
class Cpu68k;
class StateArchive;

class GemdosHd {
public:
    GemdosHd(Bus& bus, Cpu68k& cpu);
    ~GemdosHd();

    // Active l'émulation HD sur `hostDir` (dossier hôte). Selon le contenu :
    //  - dossier « normal »  → un lecteur après les partitions ACSI, mappé sur ce dossier ;
    //  - dossier ne contenant QUE des sous-dossiers d'une lettre C..Z → multi-
    //    partitions (C: = sous-dossier C, D: = sous-dossier D…), comme Hatari.
    // Installe la cartouche système ($FA0000) et branche bus.gemdos. À appeler
    // AVANT le reset/boot de la machine. Renvoie true si ≥1 lecteur a été mappé.
    bool setDirectory(const std::string& hostDir);

    // Démonte l'émulation HD : ferme les fichiers hôtes ouverts, retire la
    // cartouche système ($FA0000) et débranche bus.gemdos. Le TOS ne voit la
    // disparition des lecteurs qu'au prochain boot (hard reset conseillé).
    void unmount();

    // Configuration/cartouche installée ; driveMask peut être nul si ACSI occupe C..Z.
    bool active() const { return active_; }
    // Liaison moteur non persistée ; réévaluée au montage et au prochain boot/reset.
    void setPartitionCountProvider(std::function<int()> provider) { partitionCountProvider_ = std::move(provider); }
    // Copie du texte qu'un PROGRAMME écrit sur la console — Cconout, Cconws, Fwrite
    // sur le handle 1 non redirigé (trap #1), Bconout sur CON ou l'écran brut
    // (trap #13) —, relevée SANS rien intercepter : TOS l'affiche toujours. Les appels
    // venus de la ROM sont écartés (le GEMDOS du TOS passe lui-même par le BIOS, et
    // le desktop n'est pas le programme testé). Équivalent de la console de --tos none
    // d'Hatari, d'où les programmes de sa suite (cpu/, gemdos/) tirent leur verdict.
    // Non sérialisée.
    void setConsoleSink(std::function<void(const std::string&)> sink);
    // Démarrage automatique d'un programme après le boot (port de Hatari inffile.c,
    // option --auto) : au C-INIT de la cartouche, un DESKTOP.INF / NEWDESK.INF /
    // EMUDESK.INF VIRTUEL portant la ligne « #Z » est préparé, puis servi au Fopen
    // du desktop — même depuis A:, rien n'est écrit sur la disquette. Sans dossier
    // --gemdos, la cartouche système est installée sans lecteur (comme Hatari
    // AUTOSTART_INTERCEPT). TOS ≥ 1.04 / EmuTOS. Chemin sans lecteur → « C:\ ».
    // Renvoie false pour un chemin refusé (INF_SetAutoStart). Non sérialisé.
    bool setAutoStart(const std::string& name);
    // Même validation que --auto, sans modifier la machine. Vide si refusé.
    static std::string normalizeAutoStartProgram(const std::string& name);
    // Noms 8.3 vus par l'invité, alias compris, avant même le montage du lecteur.
    std::string atariPathForHost(const std::string& root, const std::string& relative);
    // À appeler avant le boot. Retire la cartouche si elle servait uniquement l'INF.
    void clearAutoStart();
    const std::string& autoStartProgram() const { return autoPrg_; }
    // Mode vidéo du bureau de TOS 4 (mot Vsetmode, option --desk-mode) : posé dans la ligne
    // #E de l'INF virtuel (5ᵉ et 6ᵉ valeurs) ; -1 = l'INF tel quel. Configuration, non
    // sérialisée (l'INF préparé, lui, voyage dans l'état).
    void setDeskModeOverride(int mode) { deskMode_ = mode; }
    // Code de résolution du DESKTOP.INF Atari (1 à 6), converti selon le TOS.
    bool setDeskResolution(unsigned resolution);
    // Le programme de démarrage automatique est-il là ? Consulté au boot, quand l'INF se
    // prépare ; faux : pas d'INF (le bureau afficherait une alerte). Absent : toujours oui.
    void setAutoStartFilter(std::function<bool(const std::string&)> filter) { autoFilter_ = std::move(filter); }
    // Liaison moteur (comme setPartitionCountProvider) : disquette dans A: ? Sert à
    // ouvrir la fenêtre du lecteur de boot dans l'INF par défaut (get_builtin_inf).
    void setFloppyProvider(std::function<bool()> provider) { floppyProvider_ = std::move(provider); }
    // Liaison moteur : heure et date GEMDOS de l'horloge ÉMULÉE (format DOS : mot d'heure,
    // mot de date), false si inconnue. Date d'un fichier que l'invité crée (cf. gemCreate).
    void setClockProvider(std::function<bool(uint16_t& time, uint16_t& date)> provider) {
        clockProvider_ = std::move(provider);
    }
    // Lecteur protégé en écriture (--gemdos-ro, clé gemdos_ro de neost.cfg) : toute
    // écriture rend EWRPRO, rien n'est modifié sur l'hôte. Configuration, non sérialisée.
    void setWriteProtect(bool on) { writeProtect_ = on; }
    bool writeProtected() const { return writeProtect_; }
    uint32_t driveMask() const;
    int firstMappedDrive() const;
    // PUBLIQUES : l'empreinte de cartouche des save-states (Machine.cpp) doit masquer
    // les octets que sysInit mute ici — la valeur ne doit pas être dupliquée en dur.
    static constexpr uint32_t CART_OLDGEMDOS = 0xFA0024u;
    static constexpr uint32_t CART_GEMDOS    = 0xFA002Au;
    // Retour du trap #1 que la cartouche relance elle-même (branche « pexec », $FA0038) :
    // un appel qui revient là vient de NeoST, pas du programme (cf. gemForce).
    static constexpr uint32_t CART_RETRAP_RET = 0xFA003Au;


    // Reset du système de fichiers GEMDOS (ferme les fichiers ouverts, ré-init des
    // chemins courants). Appelé au reset machine. Port de GemDOS_Reset.
    void reset();

    // Fichiers hôtes hors snapshot : réouverture sans troncature, validation puis
    // remplacement atomique des handles. Aucun pointeur FILE* n'est sérialisé.
    void serialize(StateArchive& ar);

    // Appelé par Cpu68k::run quand un opcode magique (8/9/10) s'exécute DANS la
    // cartouche. Traite l'appel et renvoie true (l'appelant le consomme en NOP).
    bool handleOpcode(uint16_t opcode);

    // ---- Journal des écritures sur l'hôte (états d'une même session) ----------------
    // Les fichiers hôtes sont hors de l'état : sans journal, une reprise (anticipation,
    // retour arrière, retour en arrière du netplay) laissait sur l'hôte ce que les trames
    // défaites y avaient écrit, et la trame rejouée l'écrivait une seconde fois (un ajout en
    // fin de fichier doublé ou triplé, une relecture qui voyait le futur). Actif, le journal
    // retient, entre deux points de reprise, l'état d'avant de chaque chemin touché (contenu,
    // droits, date, attributs) et les renommages ; une reprise vers un point le restitue.
    // Hors de l'état (l'hôte n'en a qu'une copie) ; borné (kJournal*) : au-delà, les points
    // les plus anciens sont oubliés, et un fichier trop gros rend son intervalle irréversible.
    // L'appelant (module libretro) associe chaque état produit à son point.
    void setHostJournal(bool on);
    // Point de reprise : l'hôte tel qu'il est maintenant. 0 sans journal.
    uint64_t hostJournalMark();
    // Rend aux chemins touchés depuis `mark` leur état d'alors. Faux, et rien de changé,
    // si le point est inconnu ou oublié, ou si un intervalle est irréversible. Vrai : la
    // reprise est en suspens jusqu'à hostJournalSettle.
    // `keep` (reprise que le joueur a pu demander : emplacement d'état, retour arrière,
    // contexte inconnu) : un contenu que le programme a écrit et que la reprise effacerait
    // est d'abord copié sous le dossier de setHostJournalKeep ; sans ce dossier, ou si la
    // copie échoue, rien n'est défait (faux). Sans `keep` (anticipation, netplay) : rien
    // n'est gardé, les trames défaites seront rejouées.
    bool hostJournalRollback(uint64_t mark, bool keep = false);
    // Dossier des copies de secours : <dir>/<nom du dossier monté>/<AAAAMMJJ-HHMMSS>/<chemin>,
    // hors de C: (le programme ne les voit pas). Vide : aucune copie, donc aucune reprise `keep`.
    void setHostJournalKeep(const std::string& dir) { journalKeepRoot_ = dir; }
    // Dossier où la dernière reprise `keep` a copié un fichier, puis vide.
    std::string takeHostJournalKept() { return std::exchange(journalKept_, std::string()); }
    // `loaded` : l'état s'est chargé, la reprise tient. Sinon l'hôte revient à l'instant
    // d'avant hostJournalRollback.
    void hostJournalSettle(bool loaded);

    // Racines de lecteur que la dernière reprise a déplacées (dossier inscrit dans l'état →
    // dossier monté, même nom ; cf. serialize). Le module libretro y lit l'empreinte de deux
    // copies privées pour dire qu'un C: diffère de celui de l'état (netplay, mise à jour).
    const std::vector<std::pair<std::string, std::string>>& stateRebase() const { return stateRebase_; }
    // cf. util/StatePath.hpp. Les racines des lecteurs sont canoniques (liens symboliques résolus).
    void setStatePathBase(const std::string& base);

    // A39 (2026-08-28) — auto-test du BAC À SABLE : monte un dossier temporaire et
    // vérifie qu'une table de noms GEMDOS hostiles reste SOUS la racine. Même forme
    // que Shifter::glueSelfTest (verdict par code de sortie, détail sur stderr) ;
    // vit ici pour atteindre createHostFileName sans ouvrir l'API. Cf. son bandeau.
    bool sandboxSelfTest();

private:
    // ---- Composants 68000 -----------------------------------------------------
    Bus&    bus_;
    Cpu68k& cpu_;
    bool    active_ = false;

    // ---- Accès mémoire ST (port des helpers STMemory_* de Hatari) -------------
    uint8_t  readByte (uint32_t a);
    uint16_t readWord (uint32_t a);
    uint32_t readLong (uint32_t a);
    void     writeByte(uint32_t a, uint8_t  v);
    void     writeWord(uint32_t a, uint16_t v);
    void     writeLong(uint32_t a, uint32_t v);
    // Copie une chaîne ST NUL-terminée à `addr` dans une std::string (vide si la
    // mémoire est invalide). Port de STMemory_GetStringPointer.
    bool     getString(uint32_t addr, std::string& out);
    // Plage [addr,addr+size) entièrement en RAM (et éventuellement ROM) ?
    bool     checkArea(uint32_t addr, uint32_t size, bool allowRom = false);
    // Invalide le cache 16 Ko du Mega STE après écriture directe en RAM.
    void     flushCache();

    // ---- Registres 68000 (alias façon Regs[REG_x]/M68000_*) -------------------
    uint32_t dreg(int n)  { return reg(n); }
    uint32_t areg(int n)  { return reg(8 + n); }
    uint32_t reg(int idx);
    void     setDreg(int n, uint32_t v);
    void     setAreg(int n, uint32_t v);
    uint16_t getSR();
    void     setSR(uint16_t v);
    uint32_t getUSP();
    uint32_t getPC();

    // ---- État GEMDOS (port des variables globales de gemdos.c) ----------------
    static constexpr int MAX_HARDDRIVES  = 24;
    // Handles hôte : 88..127, au-dessus de TOUT handle du TOS. [C] EmuTOS bdos/fs.h @ 5679730f :
    // NUMHANDLES = NUMSTD (6) + OPNFILES (75), handles 0..80, et la table du même fichier donne
    // 75 fichiers ouverts pour TOS 1.04, 2.06 et 3.06. [D] Hatari gemdos.c @ f0736b24 prend
    // 64..127 (« MUST not be valid TOS ones, but MUST be <256 ») : 64..80 sont des handles
    // valides du TOS, qu'un programme qui ouvre beaucoup de fichiers sur A: aurait vus
    // détournés vers l'hôte. Rester sous 128 garde aussi le handle positif dans un octet signé.
    static constexpr int MAX_FILE_HANDLES = 40;
    static constexpr int BASE_FILEHANDLE  = 88;
    static_assert(BASE_FILEHANDLE + MAX_FILE_HANDLES <= 128, "handle hôte hors d'un octet signé");
    static constexpr int TOS_NAMELEN      = 14;
    static constexpr int FORCED_HANDLES   = 5;
    static constexpr uint32_t DTA_MAGIC_NUMBER = 0x12983476u;
    static constexpr int DTA_CACHE_INC = 256;
    static constexpr int DTA_CACHE_MAX = 16 * 1024;   // == DTA_CACHE_MAX_SIZE d'Hatari ([D] gemdos.c:118 @ f0736b24)

    struct EmuDrive {
        std::string hdEmuDir;     // racine hôte du lecteur
        std::string fsCurrPath;   // dossier courant hôte des processus sans entrée procPaths_
                                  // (ni eux ni leurs parents n'ont fait Dsetpath) ; terminé par '/'
        int  driveNumber = -1;    // C: = 2, D: = 3…
        bool used = false;
    };
    EmuDrive emudrives_[MAX_HARDDRIVES];
    int      nDrives_ = 0;        // nombre d'entrées emudrives_ peuplées
    bool     partitioned_ = false; // dossier monté fait de sous-dossiers C, D… (cf. initDrives)
    std::vector<std::pair<std::string, std::string>> stateRebase_;   // cf. stateRebase
    std::string statePathBase_;                                       // cf. setStatePathBase

    struct FileHandle {
        bool  used = false;
        int   aliasOf = -1;        // Fdup : index du descripteur portant le FILE* et sa position
        bool  readOnly = false;
        char  mode[4] = {0};      // "rb" / "rb+" / "wb+"
        uint32_t basepage = 0;
        FILE* fp = nullptr;
        std::string actualName;   // chemin hôte (pour Fdatime)
        // Date posée par Fdatime(…, 1) : le GEMDOS la garde dans l'OFD et la recopie
        // dans l'entrée de dossier à la fermeture, même après un Fwrite ([C] EmuTOS
        // fsopnclo.c ixclose @ 5679730f ; TOS 1.04/2.06 exécutés, banc A/B).
        bool     datimeSet = false;
        uint16_t datime[2] = {0, 0};   // mot d'heure, mot de date (format GEMDOS)
        bool     written = false;      // fichier modifié → bit archive à la fermeture
        // Fichier détruit (Fdelete, ou Fcreate du même nom) par le processus qui l'a
        // ouvert : le TOS délie l'OFD (ixdel → ixclose) mais garde l'entrée de la table
        // des handles, et le Fclose suivant rend EINTRN ([C] EmuTOS fsopnclo.c ixdel,
        // ixclose @ 5679730f ; TOS 1.04, 1.62, 2.06 et EmuTOS exécutés, banc A/B).
        // Ici le FILE* est déjà fermé (Windows ne détruit pas un fichier ouvert).
        bool     deleted = false;
    };
    FileHandle fileHandles_[MAX_FILE_HANDLES];

    // Redirections des processus SANS entrée procPaths_ (basepage illisible : boot).
    // Les autres vivent dans leur entrée (ProcPaths::forced). `basepage` ne sert plus.
    struct ForcedHandle { int handle = -1; uint32_t basepage = 0; };
    ForcedHandle forced_[FORCED_HANDLES];

    struct InternalDta {
        bool used = false;
        uint32_t addr = 0;                  // adresse ST de la DTA (réutilisation)
        int  centry = 0;                    // entrée courante (Fsnext)
        std::vector<std::string> found;     // noms d'entrées correspondantes
        std::vector<std::string> atari;     // nom 8.3 rendu pour chacune (alias compris)
        std::string path;                   // dossier hôte
        char dta_attrib = 0;
    };

    // ---- Lecteur, dossiers courants et handles standard PAR PROCESSUS -------
    // [C] EmuTOS bdos/proc.c init_pd_files @ 5679730f : à la CRÉATION de la basepage
    // (Pexec 0, 3, 5, 7), le TOS recopie du parent p_curdrv ($37), p_curdir[] et
    // p_uft[] (handles standard, redirections Fforce comprises) ; ixterm les libère.
    // Le lecteur se lit dans la basepage (le TOS tient p_curdrv). Le dossier d'un
    // lecteur hôte et une redirection vers un fichier hôte n'existent que côté NeoST :
    // une entrée par basepage, instantané de l'état du parent. Elle est créée à la
    // naissance quand NeoST charge le programme (pexecBpCreated), sinon juste avant
    // que le parent ne change son propre état (freezeChildren), sinon à la première
    // modification du processus ; jusque-là, la chaîne des parents fait foi.
    // `parent` et `tbase` détectent une basepage réattribuée sans Pterm vu.
    struct ProcPaths {
        uint32_t parent = 0, tbase = 0;
        std::string path[MAX_HARDDRIVES];   // vide = dossier racine du montage (fsCurrPath)
        int forced[FORCED_HANDLES] = {-1, -1, -1, -1, -1};   // index fileHandles_, -1 = au TOS
        // Le processus a été vu en marche (appel GEMDOS, ou Pexec 0 qui le lance) : hors
        // de la chaîne courante, il est mort. Un enfant de Pexec 3/5 pas encore lancé,
        // lui, n'y est pas encore et garde son entrée (cf. reapDead).
        bool ran = false;
    };
    std::vector<std::pair<uint32_t, ProcPaths>> procPaths_;   // (basepage, état)
    bool     romIsEmuTos();                 // ROM EmuTOS (en-tête « ETOS ») ?
    uint32_t currentBasepage();
    ProcPaths* procEntry(uint32_t bp);      // entrée valide de bp, sinon nullptr (purge si périmée)
    ProcPaths* chainEntry(uint32_t bp);     // entrée la plus proche sur la chaîne des parents
    ProcPaths  effectiveState(uint32_t bp); // état vu par bp (chaîne, sinon racine)
    ProcPaths* ensureEntry(uint32_t bp, uint32_t creator = 0);   // entrée de bp, instantané du parent
    void freezeChildren(uint32_t bp);       // fige les enfants pas encore lancés de bp
    const std::string& currentPath(int drive);   // dossier courant hôte du processus courant
    void setCurrentPath(int drive, const std::string& host);
    int  forcedHandle(int stdh);            // index redirigé du handle standard, -1 = TOS
    void setForcedHandle(int stdh, int idx);
    void replaceForcedTarget(int idx, int replacement);             // transfert ou fermeture du descripteur partagé
    int  currentDrive();                    // p_curdrv du processus courant (repli : currentDrive_)
    void forgetProcess(uint32_t bp);
    // Processus terminés sans Pterm vu par la cartouche (Ctrl-C, xterm interne du TOS) :
    // leurs fichiers hôtes sont fermés et leur entrée oubliée (cf. le .cpp).
    void reapDead();

    // ---- Attributs sans équivalent POSIX (caché, système, archive) -----------
    // « Lecture seule » vit dans les droits hôtes. Les trois autres bits sont posés
    // comme le TOS (Fcreate et fermeture d'un fichier modifié posent l'archive, [C]
    // EmuTOS fsopnclo.c:545 @ 5679730f ; Fattrib les pose ; Fsfirst les rend) et
    // PERSISTÉS sur l'hôte quand il sait les garder : attributs natifs sous Windows
    // (les mêmes trois bits que FAT), attribut étendu « user.neost.tosattr » sous
    // macOS, Linux et Android — aucun fichier annexe, le dossier reste celui de
    // l'utilisateur. Sans support (web, système de fichiers sans xattr), la table
    // ci-dessous les garde pour la session ; elle sert aussi de cache et passe dans
    // l'état sauvegardé.
    std::map<std::string, uint8_t> extraAttr_;   // ordonnée : sérialisation reproductible
    uint8_t extraAttrOf(const std::string& host) const;
    void    setExtraAttr(const std::string& host, uint8_t bits);
    // Frename : les attributs, les handles ouverts et les entrées de la table suivent le
    // fichier (ou le dossier) sous son nouveau nom.
    void    renameHostEntry(const std::string& from, const std::string& to, uint8_t bits, bool isDir);

    // ---- Noms 8.3 sans collision --------------------------------------------
    // Deux noms hôtes tronqués au même 8.3 se masquaient. Dans un dossier, le
    // premier (ordre des octets, nom déjà 8.3 d'abord) garde le nom tronqué, les
    // suivants prennent un alias « BASE~N.EXT » libre — à la façon de VFAT.
    std::vector<std::pair<std::string, std::string>> atariNames(const std::string& dir);
    std::vector<InternalDta> dtas_;
    uint16_t dtaIndex_ = 0;

    // Options (défauts façon Hatari) : write-protect off, dates Atari, casse
    // préservée, pas de conversion de jeu de caractères. trace_ activé par la
    // variable d'environnement NEOST_GEMDOS_TRACE (débogage).
    GemdosContent content_;       // contenu des fichiers ouverts (garde des états), hors de l'état

    // Journal des écritures (cf. setHostJournal). Une entrée : l'état d'un chemin avant
    // sa première modification dans l'intervalle, ou un renommage (`to` non vide).
    struct JournalEntry {
        std::string path, to;
        bool existed = false, dir = false;
        std::vector<uint8_t> data;
        std::filesystem::file_time_type mtime{};
        std::filesystem::perms perms = std::filesystem::perms::none;
        uint8_t extra = 0;
    };
    struct JournalInterval {
        uint64_t mark = 0;
        bool broken = false;                 // un chemin n'a pas pu être retenu
        std::size_t bytes = 0;
        std::vector<JournalEntry> entries;
        std::set<std::string> touched;
    };
    static constexpr std::size_t kJournalFileMax = 4u << 20;     // un fichier retenu au plus
    static constexpr std::size_t kJournalBytesMax = 64u << 20;   // tout le journal
    static constexpr std::size_t kJournalIntervalsMax = 1u << 16;
    bool journalOn_ = false;
    bool journalApplying_ = false;           // restitution d'un rétablissement : rien à retenir
    std::deque<JournalInterval> journal_;
    std::vector<JournalInterval> journalUndone_;   // reprise en suspens (hostJournalSettle)
    uint64_t journalPending_ = 0;
    std::size_t journalBytes_ = 0;
    // Chemins dont le contenu vient du programme (et non d'une restitution) : seuls ceux-là
    // sont copiés avant d'être effacés par une reprise `keep`. Un retour arrière qui traverse
    // plusieurs points ne copie ainsi que le présent, une fois.
    std::set<std::string> journalFresh_, journalFreshBefore_;
    bool journalRewinding_ = false;          // restitution d'une reprise en cours
    std::string journalKeepRoot_, journalKeepDir_, journalKept_, journalKeepEpisode_;
    std::chrono::steady_clock::time_point journalKeepLast_{};
    std::uintmax_t journalKeepBytes_ = 0;                     // copié dans l'épisode en cours
    static constexpr std::chrono::seconds kJournalKeepGap{2};
    static constexpr std::size_t kJournalKeepFolders = 32;   // épisodes gardés par dossier monté
    static constexpr std::uintmax_t kJournalKeepBytes = 256u << 20;   // par épisode, et les anciens ensemble
    bool journalKeep(const std::string& host);
    void journalTouch(const std::string& host);
    void journalRename(const std::string& from, const std::string& to);
    bool journalRestore(const JournalEntry& e);
    void journalTrim();
    void journalClear();

    bool writeProtect_ = false;
    bool hostTime_     = false;
    int  caseConv_     = 0;        // 0=normal, 1=majuscules, 2=minuscules
    [[maybe_unused]] bool filenameConv_ = false;
    bool trace_        = false;

    uint16_t currentDrive_ = 0;   // lecteur courant (0=A, 2=C…)
    uint32_t actPd_ = 0;          // adresse du pointeur de basepage courant
    uint32_t callingPC_ = 0;      // PC de l'appelant GEMDOS
    // 2e phase en attente de l'opcode 9 : l'adresse des paramètres d'un Pexec, OU une
    // sonde Fforce (FFORCE_PROBE | std << 16 | handle) — jamais les deux à la fois,
    // l'une et l'autre ne vivent qu'entre le trap relancé par la cartouche et l'opcode 9.
    // Un seul mot, déjà sérialisé : la sonde survit à un save-state sans changer le format.
    uint32_t savedPexecParams_ = 0;
    static constexpr uint32_t FFORCE_PROBE = 0xFF000000u;   // jamais une adresse de RAM
    bool     initGemdos_ = false;
    uint32_t connectedDriveMask_ = 0;
    int      bootDrive_ = 0;      // lecteur de boot (→ currentDrive_ au reset)

    // ---- Interception (port hatari-glue.c + GemDOS_Boot) ----------------------
    void boot();              // GemDOS_Boot : installe le hook $84
    void sysInit();           // OpCode_SysInit : masque lecteurs + boot
    int  trap();              // GemDOS_Trap : dispatch + codes condition SR
    void pexecBpCreated();    // GemDOS_PexecBpCreated : charge+relocalise le PRG
    // TOS < 1.04 : donne à l'enfant les blocs que Pexec 5 a créés au nom du parent.
    bool giveBlockToChild(uint32_t start, uint32_t parent, uint32_t child);

    // ---- Init / gestion des lecteurs & handles --------------------------------
    bool initDrives(const std::string& hostDir);
    void initCurPaths();
    void clearAllFileHandles();
    int closeFileHandle(int i, bool guestClose = false);
    int  backingHandle(int i) const;
    void forgetInfHandles(FILE* inf);
    bool openByOther(const std::string& host);       // ouvert par un autre processus ?
    void markDeleted(const std::string& host);       // délie les handles du fichier détruit
    void unforceFileHandle(int i);
    void clearAllInternalDTAs();
    void clearInternalDTA(int idx);
    int  findFreeFileHandle();
    int  getValidFileHandle(int handle);
    int  findDriveNumber(const std::string& name);
    bool isDriveEmulated(int drive);
    int  fileName2HardDriveID(const std::string& name);

    // ---- Conversion de chemins ST → hôte (port des helpers de gemdos.c) -------
    bool jokerTaken(const std::string& name, const std::string& host);
    FILE* reopenForState(const std::string& host, bool write);
    void createHostFileName(int drive, const std::string& gemName, std::string& out);
    // Rabat un chemin hôte sous la racine du lecteur (cf. .cpp) — garde-fou de sécurité.
    void clampToSandbox(const EmuDrive& d, const std::string& gemName, std::string& out);
    void clampToSandboxUnchecked(const EmuDrive& d, const std::string& gemName, std::string& out);
    // Nombre de partitions images fourni par le moteur, zéro sans liaison.
    int partitionCount() const;
    bool addPathComponent(std::string& path, const std::string& origname, bool isDir);
    void addRemainingPath(const std::string& src, std::string& dstpath);
    std::string matchHostDirEntry(const std::string& path, const std::string& name,
                                  bool pattern, bool onlyInvalid = false);

    // ---- Opérations GEMDOS (un handler par appel, port 1:1) -------------------
    bool gemPterm0(uint32_t p);
    bool gemSetDrv(uint32_t p);
    bool gemDFree(uint32_t p);
    bool gemMkDir(uint32_t p);
    bool gemRmDir(uint32_t p);
    bool gemChDir(uint32_t p);
    bool gemCreate(uint32_t p);
    bool gemOpen(uint32_t p);
    bool gemClose(uint32_t p);
    bool gemRead(uint32_t p);
    bool gemWrite(uint32_t p);
    bool gemFDelete(uint32_t p);
    bool gemLSeek(uint32_t p);
    bool gemFattrib(uint32_t p);
    bool gemDup(uint32_t p);
    int  gemForce(uint32_t p);       // -1 : sonde, le TOS tranche (cf. forceAccepted)
    void forceAccepted();            // 2e phase de la sonde Fforce (opcode 9, D0 = 0)
    bool gemGetDir(uint32_t p);
    int  gemPexec(uint32_t p);
    bool gemPterm(uint32_t p);
    bool gemPtermres(uint32_t p);
    bool gemSFirst(uint32_t p);
    bool gemSNext(bool trace);
    bool gemRename(uint32_t p);
    bool gemGSDToF(uint32_t p);

    // ---- DTA / dates / attributs ----------------------------------------------
    enum class DtaResult { Ok, Skip, Error };
    DtaResult populateDTA(InternalDta& iDTA, const std::string& fname, const std::string& atari,
                          uint32_t dtaGemdos);
    void terminateClose();

    int  loadAndReloc(const std::string& prgName, uint32_t baseaddr, bool fullBpSetup);
    std::function<int()> partitionCountProvider_; // liaison moteur, non sérialisée
    std::function<void(const std::string&)> consoleSink_; // idem
    std::function<bool()> floppyProvider_;               // idem
    std::function<bool(uint16_t&, uint16_t&)> clockProvider_;   // idem
    bool emulatedNow(time_t& t);                          // horloge émulée → time_t hôte
    bool romGemdosClock(uint16_t& tw, uint16_t& dw);      // date/heure tenues par le GEMDOS de la ROM
    // INF virtuel d'autostart (TosOverride d'inffile.c).
    int deskMode_ = -1;                                   // --desk-mode (TOS 4), -1 = aucun
    unsigned deskResolution_ = 0;
    std::string autoPrg_;                                 // « A:\EMAIL.PRG » ; vide = inactif
    std::function<bool(const std::string&)> autoFilter_;  // cf. setAutoStartFilter
    FILE*       infFile_   = nullptr;                     // contenu virtuel (fichier temporaire)
    std::string infBytes_;                                // son contenu, pour l'état (v72)
    std::string infName_;                                 // nom que le TOS ouvre (sans lecteur)
    int         infCloses_ = 0;
    void installSystemCart();
    void createInfOverride();
    bool closeInfOverride(FILE* fp);
    void clearInfOverride();
    bool infNameMatches(const std::string& name) const;
    void captureConsole(uint16_t call, uint32_t params);
    void captureBios();
    bool inRom(uint32_t pc) const;
    std::string mountedDirectory_;                // configuration hôte, pas un état invité
};
