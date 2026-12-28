// =============================================================================
//  App.hpp — l'ÉTAT du frontend fenêtré, en un seul objet.
//
//  Pourquoi (chantier A9) : main.cpp portait 84 variables `g_*` à liaison
//  interne. Chacune était justifiée une par une — un callback GLFW n'a pas de
//  paramètre où passer un contexte, une requête posée par un menu se consomme en
//  fin de boucle — mais leur SOMME rendait le fichier inextricable : aucune
//  fonction ne pouvait sortir de main.cpp sans emporter la moitié du tas, et
//  chaque page d'interface ajoutée y atterrissait faute d'ailleurs où aller
//  (+286 lignes pour la seule page MIDI, entre le 2026-08-27 et le 2026-08-29).
//
//  Ce fichier ne CHANGE rien au modèle : ce sont les mêmes variables, avec les
//  mêmes valeurs initiales et les mêmes commentaires — regroupées sous un
//  propriétaire nommé. Ce qu'il rend possible : une fonction d'interface prend
//  `App&` et vit dans son propre fichier.
//
//  Discipline (héritée de MediaPages, généralisée) : une page ne FAIT rien. Elle
//  lit un état et pose une REQUÊTE (`*Req`) que la boucle principale consomme à
//  une frontière de trame. C'est ce qui permet à une page de vivre ailleurs que
//  dans la boucle qui l'exécute.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "io/CompDisks.hpp"
#include "util/DesktopPointer.hpp"
#include "core/DisasmNav.hpp"
#include "core/BreakList.hpp"
#include "core/WatchList.hpp"
#include "gui/UserLayouts.hpp"     // dispositions personnelles, « Previous layout »
#include "core/BeamInspect.hpp"    // inspecteur du faisceau : cible « jusqu'à ce point »
#include "core/VideoWriteLog.hpp"  // inspecteur du faisceau : écritures de la trame

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/MachineType.hpp"
#include "core/Framing.hpp"
#include "core/Symbols.hpp"       // SymbolTable (débogueur)
#include "core/Rewind.hpp"        // anneau du retour arrière
#include "core/Profiler.hpp"      // profileur du débogueur
#include "core/StepBack.hpp"      // « Step Back » du débogueur
#include "gui/AppConfig.hpp"      // Config (neost.cfg)
#include "gui/CrtEffectStack.h"   // CrtEffectStack, CrtParams
#include "gui/VideoRecorder.hpp"
#include "gui/HeatMapWindow.hpp"   // HeatWindow (carte de chaleur, possédée ci-dessous)
#include "io/CartridgeKey.hpp"    // CartridgeKey::Model (auto-plug)
#include "io/DongleTable.hpp"     // neost::DongleRule (auto-plug par image)
#include "io/FalconIde.hpp"       // FalconIde::ByteOrder (ide_order=)
#include "io/PortDevices.hpp"     // PortDevices::Device/Port (auto-plug)
#include "util/TouchHold.hpp"      // JoyHold (appui bref d'une manette)
#include "WorkstationBoot.hpp"     // démarrage et arrêt de la Workstation, vus de l'hôte

// Périphériques HÔTES : possédés par pointeur pour que cet en-tête n'entraîne pas
// tout le cœur et toute la pile audio/réseau dans chaque fichier d'interface qui
// l'inclut. C'est aussi ce qui permet de les construire APRÈS App, quand la config
// est lue (une Machine ne se construit pas sans savoir sa RAM ni son modèle).
struct GLFWwindow;
struct Workstation;
namespace neost { struct MachinePreset; }
struct GlScreen;
class Audio;
class DriveSound;
class HayesModem;
class Ikbd;
class Machine;
class MidiInHost;
class MidiOutHost;
class MidiRing;
class Mt32Synth;
class GmSynth;
class NetBackend;
class NetBackendNull;
class NatBackend;

// Pages du menu borne (plein écran, piloté à la manette).
enum { KIOSK_PAGE_LIST = 0, KIOSK_PAGE_KEYS = 1, KIOSK_PAGE_QUIT = 2,
       KIOSK_PAGE_BROWSE = 3, KIOSK_PAGE_ROMDIRS = 4, KIOSK_PAGE_JOY = 5 };
// Page liste = DEUX menus qu'on bascule avec gauche/droite : INTÉRIEUR (liste des
// jeux) et EXTÉRIEUR (Redémarrer / Clavier & souris / Joysticks / Dossiers ROM /
// Mode bureau / Quitter). zone = quel menu a le focus ; le FEU valide l'item
// surligné du menu focalisé.
enum { KIOSK_ZONE_LIST = 0, KIOSK_ZONE_ACTIONS = 1 };

// Un message de l'émulateur (gui/MessagesWindow) ; `frames` : trames d'affichage restantes.
struct ImFont;
struct UiMessage { std::string text; std::time_t when = 0; int frames = 0, count = 1; bool warning = false; };

struct App {
    int nfStatus = 0;
    // ─── Fenêtre hôte ────────────────────────────────────────────────────────
    GLFWwindow* window = nullptr;          // fenêtre GLFW (pour l'interroger/la poser)

    // ─── Mode borne ──────────────────────────────────────────────────────────
    // Mode kiosk (borne/expo) : plein écran sans chrome, config figée, sortie par
    // chord. Activé par --kiosk. Consulté par saveConfig (gel de la config).
    bool kiosk = false;
    // Lancé en borne (--kiosk) — invariant de DÉPLOIEMENT, distinct de `kiosk` qui
    // suit la bascule à chaud. Sans lui, un aller-retour bureau/borne rendrait la main à tous
    // les saveConfig du GUI pour le reste du processus : la borne repartirait sur le
    // disque et les réglages du dernier visiteur au lieu de sa configuration d'expo.
    bool kioskLaunched = false;
    int  kioskMonitor = 0;                 // --kiosk-monitor N (0 = principal)
    // Bascule GUI ⇄ kiosk À CHAUD (Ctrl+Alt+F, menu Machine, action « DESKTOP MODE » du menu
    // borne). La demande est POSÉE ici puis appliquée en tête de boucle, à une
    // frontière de trame : la bascule prend un instantané de la machine et le
    // restaure derrière elle, et Machine::loadState n'accepte que l'entre-deux-trames.
    //   0 = rien à faire · 1 = passer en kiosk · 2 = revenir au GUI.
    int  kioskSwitchReq = 0;
    bool resumeAtariReq = false;           // Alt+Entrée ferme d'abord le menu borne
    bool kioskMenuToggleReq = false;       // Ctrl+Alt+F9
    bool kioskZoomToggleReq = false;       // Ctrl+Alt+F10

    // ─── Save-state rapide (Ctrl+Alt+F5 / Ctrl+Alt+F7) ───────────────────────────
    bool saveStateReq = false;
    bool loadStateReq = false;
    int  saveSlotReq = -1, loadSlotReq = -1;   // emplacement d'états (gui/StateSlots), 0 = état rapide
    int  stateSwitchSlot = -1;                 // état d'une autre machine : la question est posée pour cet emplacement
    bool stateAfterSwitch = false;             // la machine vient d'être changée pour lui : un refus est définitif
    bool screenshotReq = false;                // Ctrl+Alt+S
    bool recordReq = false;                    // Ctrl+Alt+V : démarre ou arrête l'enregistrement
    neost::VideoRecorder recorder;
    bool nextDiskReq = false;                  // Ctrl+Alt+D : la disquette suivante du jeu, dans A
    std::string diskSource;                    // ce que l'utilisateur a monté en A (l'archive, pas son contenu extrait)
    std::vector<std::string> gameSet;          // disquettes du jeu en A (io/MediaScan::gameDisks), et place de la courante
    std::size_t gameSetIndex = 0;
    int  arrowPresses = 0;                     // flèches parties au clavier du ST depuis la dernière disquette
    bool hadFocus = false;                     // au tour précédent : un clic qui ramène la fenêtre devant ne capture pas
    int  openFileReq = 0;                      // sélecteur du système : 1 = démarrer dessus, 2 = insérer (Ctrl+Alt+O = 1)
    bool rewindReq = false;                // Ctrl+Alt+R latché dans onKey
    long rewindAt = 0;                     // --rewind-at N : la requête, à la trame N (harnais)
    Rewind rewind;                         // anneau du retour arrière (cf. core/Rewind.hpp)
    std::string stateMsg;                  // message transitoire affiché en overlay
    int         stateMsgFrames = 0;
    std::deque<UiMessage> messages;        // journal, alimenté par collectMessages
    // Avis qui ne doit pas masquer celui qui s'affiche : les deux, l'un sous l'autre.
    void addStateMsg(const std::string& msg, int frames);

    // ─── Cadrage ─────────────────────────────────────────────────────────────
    // Zoom ADAPTATIF (cale le contenu réel sur la hauteur disponible) : ON par
    // défaut. S'applique aux DEUX modes — plein écran kiosk (viewport GL) et fenêtre
    // « Atari ST Screen » du bureau (UV de l'image) — pour que le bureau présente le
    // même cadrage que la borne. OFF = cadre complet fixe (pillarbox, rien ne déborde).
    // Bascule : Ctrl+Alt+F10 en borne, menu Résolution au bureau.
    bool autoZoom = true;
    neost::FramingLatch framing;

    // ─── Sensibilité de la souris ÉMULÉE ─────────────────────────────────────
    // Facteur appliqué au delta de la souris HÔTE avant qu'il n'atteigne l'IKBD.
    // Pourquoi c'est nécessaire : le ST compte les crans de sa souris mécanique
    // (~200 points/pouce) et le TOS n'a aucun réglage d'accélération digne de ce nom.
    // Une souris moderne à 1600, 3200 voire 8000 dpi envoie donc jusqu'à 40× plus de
    // pas pour le même geste : le pointeur du bureau GEM traverse l'écran au moindre
    // mouvement et devient inutilisable. 1,0 = un pas hôte pour un pas ST (comportement
    // d'origine) ; en dessous, on ralentit. S'applique au bureau ET à la borne — c'est
    // le seul chemin de MOUVEMENT vers le ST (les autres appels à Ikbd::mouseEvent ne
    // portent que les boutons).
    float mouseSpeed = 1.0f;

    // ─── Menu borne plein écran (START manette ou Ctrl+Alt+F9) ─────────────────
    // Le jeu est MIS EN PAUSE tant que le menu est ouvert (cf. boucle d'émulation).
    // Modèle « comme une vraie machine » :
    //   · INSÉRER une disquette (A) = on échange le contenu du lecteur — JAMAIS de
    //     reboot (exactement comme glisser une disquette : le jeu en cours continue).
    //   · REDÉMARRER la machine (X) = bouton reset explicite → la machine reboote sur
    //     la disquette actuellement insérée. C'est le SEUL moyen de relancer.
    //   · QUITTER NeoST (Y) = avec confirmation (page QUIT).
    // `kioskDiskMenu` est consulté par onKey : pendant le menu, les touches de
    // navigation ne sont PAS transmises au ST.
    bool kioskDiskMenu = false;            // menu ouvert
    int  kioskPage     = KIOSK_PAGE_LIST;
    int  kioskDiskSel  = 0;                // index disquette sélectionnée (menu INTÉRIEUR)
    int  kioskZone     = KIOSK_ZONE_LIST;
    int  kioskActSel   = 0;                // index action (menu EXTÉRIEUR, 0..5)
    int  kioskKeySel   = 0;                // page clavier : touche/clic sélectionné
    int  kioskJoySel   = 0;                // page joysticks : manette sélectionnée
    std::vector<std::string> kioskDisks;   // chemins listés à l'ouverture
    // Page « Clavier & souris » : un appui (A) envoie la touche/clic au ST puis la
    // relâche après quelques trames (frappe brève). Injection différée gérée dans la
    // boucle. -1 / false = rien à relâcher. La page CLAVIER ne met PAS le jeu en
    // pause (sinon la touche envoyée ne serait jamais traitée par le jeu).
    int  kioskKeyRelease = -1;             // scancode ST à relâcher (sinon -1)
    bool kioskMouseRelL  = false;          // clic gauche à relâcher
    bool kioskMouseRelR  = false;          // clic droit à relâcher
    int  kioskInjectHold = 0;              // trames restantes avant relâche
    // L'état machine vient d'être REMPLACÉ (reset, reconfiguration, état rechargé,
    // retour arrière) : la relâche en attente n'a plus de MAKE en face. L'envoyer
    // quand même livrait un BREAK orphelin au TOS qui redémarre (2026-11-12).
    void cancelKioskInject() {
        kioskInjectHold = 0; kioskKeyRelease = -1;
        kioskMouseRelL = kioskMouseRelR = false;
    }
    // Dossiers ROM/disques ADDITIONNELS (action « ADD ROM FOLDER ») : scannés en PLUS
    // de disks/ pour la liste des jeux, persistés dans neost.cfg (kiosk_romdir=).
    std::vector<std::string> kioskRomDirs;
    // Page « ROM FOLDERS » (gestion). Entrée 0 = « + ADD A FOLDER » (ouvre le
    // navigateur), entrées 1..N = dossiers configurés, chacun avec une croix ❌.
    int romDirSel = 0;
    // Page « SELECT ROM FOLDER » (navigateur de répertoires piloté à la manette,
    // plein écran) : browseDir = dossier courant (ABSOLU → « .. » remonte jusqu'à /) ;
    // browseSubdirs = ses sous-dossiers triés. Raccourcis (racine /, home, volumes
    // montés) calculés à l'ouverture. browseSel indexe, dans l'ordre :
    //   [0] valider ce dossier · [1] .. parent · [2..2+S) raccourcis · [2+S..] sous-dossiers.
    std::string browseDir;
    std::vector<std::string> browseSubdirs;
    std::vector<std::string> browseShortcutPaths;    // cibles des raccourcis
    std::vector<std::string> browseShortcutLabels;   // libellés (icône FA + nom)
    int browseSel = 0;

    // ─── Configuration ───────────────────────────────────────────────────────
    // Image PRISTINE de la configuration, telle que lue au démarrage : c'est elle que
    // le mode borne réécrit (cf. saveConfig), et non la structure de travail salie en
    // séance.
    neost::appconfig::Config cfgPristine;
    // NEOST_GEMDOS_DIR / NEOST_ACSI_IMG : surcharges de SESSION. Jusqu'au 2026-11-12
    // elles étaient écrites dans cfg puis sauvegardées dès le démarrage — un lancement
    // de test remplaçait durablement le gemdos=/acsi= de l'utilisateur (et effaçait son
    // cart=, la cartouche système du HD occupant $FA0000). saveConfig écrit désormais
    // persistableConfig(cfg, envOverrides) : la surcharge ne quitte pas la séance.
    neost::appconfig::EnvOverrides envOverrides;
    // Liste blanche de domaines à ÉCRIRE : la dernière qui se lisait, sinon celle du
    // fichier au lancement (cf. saveConfig). Une liste illisible reste affichée, coupe
    // NAT et modem, et ne se persiste pas.
    std::string netDomainsSaved;
    std::string persistedDomains(const std::string& list);
    // Mode HARNAIS (--run-frames, A9a 2026-08-27) : un run de test ne doit laisser
    // AUCUNE trace dans l'état utilisateur. Le gel est CENTRAL parce que saveConfig a
    // une demi-douzaine d'appelants — démarrage (rom=), résolution MIDI à la première
    // trame (le site qui, lancé d'un contexte sandboxé où CoreMIDI échoue, remettait
    // silencieusement midi_out_port=0 — incident déjà payé), montages, sortie. Sans ce
    // gel, brancher le boot GUI dans run_all.py réécrivait le neost.cfg du développeur
    // à chaque palier (constaté : rom= et rtc= écrasés au premier essai).
    bool harnessRun = false;
    bool offscreen = false;  // contexte de rendu invisible
    bool silentRun = false;  // parcours piloté, même si sa fenêtre reste visible
    bool noConfig = false;                 // --no-config : réglages d'usine, neost.cfg ni lu ni écrit

    // ─── Harnais d'injection (--run-frames / --scancode-at / --joy-at / --mouse-at) ──
    //   --scancode-at N HEX[,HEX…]  scancodes ST BRUTS à partir de la trame émulée N
    //   --key-hold N                trames d'appui (défaut 2, cf. headless)
    //   --joy-at N VAL              état joystick port 1 TENU à partir de la trame N
    // ⚠ Sémantique --joy-at ≠ headless : ici l'état est RE-POSÉ à chaque trame ≥ N,
    // parce que le GUI écrase le port à chaque tour avec l'état des manettes RÉELLES —
    // une pose unique serait perdue au tour suivant. « Tenu » est de toute façon ce
    // qu'un harnais veut (le bouton reste enfoncé).
    long        runFrames = -1;            // -1 = illimité (comportement normal)
    std::string shotPath;                  // --shot PATH (PPM avant la sortie)
    std::string autoStart;                 // --auto PRG : programme lancé au boot (GEMDOS)
    bool        captureFailed = false;     // au moins une sortie PPM demandée a échoué
    long        emuFrame = 0;              // trames ÉMULÉES (croissant, sites nominaux)
    long        archHashEvery = 0;         // --arch-hash-every N : empreinte de la machine toutes les N trames
    int         fastBootOverride = -1;     // --fast-boot 0|1 : prime sur workstation_fast_boot= (-1 : neost.cfg)
    int         keyHold  = 2;
    std::vector<std::pair<long, std::vector<uint8_t>>> scanAt;
    std::vector<std::pair<long, uint8_t>> joyAt;
    //   --mouse-at N "SCRIPT" : souris scriptée (1 token = 1 trame émulée), même
    //   syntaxe que le headless : L/R/U/D = ±8 px, 1/2/3 = clics, '.' = idle.
    //   ⚠ Se SUPERPOSE aux événements de la vraie souris (le GUI reste vivant) : un run
    //   de harnais suppose qu'on ne touche pas la fenêtre pendant ce temps.
    std::vector<std::pair<long, std::string>> mouseAt;
    //   --heat-at N CMD : commande de la fenêtre Memory Heatmap à la trame émulée N
    //   (open, close, collapse, expand, float X Y W H, fit, zoom PX, select ADDR,
    //   goto TEXT, mode M, opts TEXT, freeze, unfreeze, clear) — captures de la fenêtre.
    std::vector<std::pair<long, std::string>> heatAt;
    //   Run piloté par --heat-at : les entrées PHYSIQUES (souris, clavier, molette,
    //   focus, presse-papiers) sont coupées pour tout le run (gui/HeatMapHarness.cpp) ;
    //   seuls les événements injectés comptent. Les lectures directes de l'état hôte
    //   (glfwGetCursorPos, glfwGetMouseButton, focus) passent par les fonctions host*
    //   de InputCallbacks, qui rendent alors l'état injecté ci-dessous.
    bool  heatHarness = false;
    double harnessCursorX = -1e9, harnessCursorY = -1e9;
    int   harnessButtons = 0;              // bit = bouton GLFW tenu (injecté)

    // ─── Géométrie de la fenêtre principale (persistée dans imgui.ini) ───────
    int  iniWinW = 0, iniWinH = 0;         // taille relue depuis imgui.ini
    bool iniWinValid = false;
    bool dockSeeded = false;
    // Nœud « bas » de la disposition semée par applyDockLayout CETTE session (0 sinon) :
    // cf. keepOffStScreen (DockLayout.cpp).
    unsigned dockBottomId = 0;
    int  winX = 0, winY = 0, winW = 1280, winH = 860;
    // Lancé en --kiosk, on n'a JAMAIS été fenêtré : winX/winY resteraient à (0,0) et la
    // première sortie de borne collerait la fenêtre à l'origine de l'écran VIRTUEL
    // (donc sur le mauvais moniteur en bi-écran, barre de titre hors champ sous X11).
    // D'où ce drapeau : tant qu'il est faux, la sortie de borne centre la fenêtre.
    bool winGeomValid = false;
    bool fullscreen = false;               // plein écran avec souris capturée
    bool fullscreenToggleReq = false;      // Alt+Entrée, appliqué entre deux trames
    // Onglets au premier plan à l'entrée en plein écran, remis au retour (DockLayout.hpp).
    std::vector<std::string> frontTabs;
    int frontTabsFrames = 0;               // trames de remise restantes (0 = rien à remettre)

    // ─── Entrées : souris, clavier, manettes ─────────────────────────────────
    Ikbd* ikbd = nullptr;                  // cible des callbacks clavier/souris GLFW
    bool  mouseCaptured = false;           // souris capturée → entrées dirigées vers le ST
    bool desktopMouse = false;            // position hôte absolue pour GEM, sans capture
    neost::DesktopPointer desktopPointer;
    // Pointeur au-dessus de la fenêtre « Atari ST Screen » (image, marges, ligne d'aide
    // et titre) et d'aucune fenêtre posée par-dessus : le bouton central y capture la
    // souris (onMouseButton). desktopPointer.hovered ne couvre que l'image.
    bool  stWindowHovered = false;
    bool  pauseToggleReq = false;          // Ctrl+Alt+P, appliqué entre deux trames
    bool  mouseCaptureToggleReq = false;   // molette / Ctrl+Alt+G → bascule dans la boucle
    bool  dbgMouse = false;                // NEOST_DEBUG_MOUSE=1 → trace les paquets souris
    bool  dbgJoy   = false;                // NEOST_DEBUG_JOY=1 → trace l'état brut des manettes
    bool  kbdJoy = false;                  // émulation joystick au clavier (flèches + Alt droit)
    int   kbdJoyPort = 1;                  // port ST visé par l'émulation clavier (0/1)
    bool  port0Auto = false;               // port 0 : "auto" (2e manette y va seule) vs "mouse"
    bool  port0Joystick = false;           // calculé chaque trame : un joystick OCCUPE le port 0
    float joyDeadzone = 0.30f;             // zone morte centrale des sticks analogiques [0,0.95]
    uint8_t lastJoy0 = 0, lastJoy1 = 0;    // dernier octet composé posé sur l'IKBD (fenêtre Joystick)
    // Manettes et joystick au clavier, scrutés par tour : un appui vu une fois, ou une touche
    // enfoncée puis lâchée entre deux tours (bits latchés par onKey), est tenu deux trames.
    neost::touchhold::JoyHold joyHold[2];
    uint8_t kbdJoyPulse = 0;
    // Affectation des manettes hôte aux ports ST, par GUID (stable au rebranchement —
    // le jid GLFW peut changer). Absente de la table = AUTO. Éditée dans le menu kiosk
    // « Joysticks », persistée dans neost.cfg (joymap=).
    std::map<std::string, int8_t> joyRoleByGuid;
    bool joyCfgDirty = false;              // un réglage joystick a changé → resauver neost.cfg

    // ─── Fenêtres masquables ─────────────────────────────────────────────────
    bool showHex = false, showCpu = false; // fenêtres d'inspection
    // Fenêtres d'information (gui/InfoWindows) : jamais persistées, on les ouvre pour consulter.
    bool showRoms = false, showLevels = false, showShortcuts = false, showAbout = false, showThanks = false;
    bool showCodeWheel = false;
    bool showRewind = false;
    int  rewindTo = -1;                    // instantané choisi sur la frise (gui/RewindWindow)
    int  joyListen = -1;                   // port qui attend un appui sur une manette (fenêtre Joysticks), -1 = aucun
    ImFont* monoFont = nullptr;            // chasse fixe : désassemblage, registres, mémoire
    bool showStates = false, showMessages = false, showWelcome = false;
    bool showPalette = false;              // palette de commandes (Ctrl+Alt+K)
    const char* panelFocus = nullptr;      // fenêtre à amener devant (gui/Panels), et essais restants
    int         panelFocusTries = 0;
    const char* dockLayout = "play";       // disposition semée par applyDockLayout
    // Dispositions personnelles (gui/UserLayouts, gui/Panels) : dossier layouts/ à côté de
    // neost.cfg ; la disposition d'avant pour « Previous layout » ; celle à poser entre deux
    // trames (LoadIniSettingsFromMemory n'est légal qu'avant NewFrame).
    neost::layouts::Store layoutStore;
    neost::layouts::Undo  layoutUndo;
    std::optional<neost::layouts::Snapshot> layoutPending;
    std::vector<std::string> layoutNames;  // relue à l'ouverture du menu
    bool layoutsStarted = false;
    bool layoutSaveReq = false;            // « Save layout as... » : la fenêtre du nom s'ouvre
    bool uiZoomResetReq = false;           // Ctrl+Alt+0, même si les menus débordent
    bool themeDirty = false;               // accent ou taille changés : reposés entre deux trames
    bool showBitmap = false;               // explorateur de bitmaps (RAM en plans ST)
    // Éditeur de dessin (gui/PaintEditor) : fenêtre, zoom (0 = ajusté à la fenêtre) et grille,
    // persistés dans neost.cfg (showPaint=, paint_zoom=, paint_grid=).
    bool showPaint = false;
    int  paintZoom = 0;
    bool paintGrid = true;
    bool showChips = false;                // fenêtre Chips : vues des puces (cf. ChipWindows.cpp)
    // Carte de chaleur des accès mémoire (gui/HeatMapWindow) : fenêtre et options
    // (une chaîne « clé=valeur », core/HeatMapView optionsText), persistées dans
    // neost.cfg (showHeat=, heatmap=).
    bool showHeat = false;
    std::string heatOpts;
    // Sauts vers la vue mémoire et le désassembleur (carte de chaleur, lot 4) : une
    // fenêtre pose la requête et l'adresse CPU (cf. requestMemoryView et
    // requestDisassembly, gui/DebugWindows.hpp) ; la fenêtre cible, ouverte si elle
    // était fermée, la consomme à sa prochaine trame et prend le focus.
    bool     gotoMemReq = false;
    uint32_t gotoMemAddr = 0;
    bool     gotoDisasmReq = false;
    uint32_t gotoDisasmAddr = 0;
    // Vue mémoire : adresse de la première ligne et octets marqués par le dernier saut.
    uint32_t hexBase = 0;
    uint32_t hexMark = 0, hexMarkLen = 0;
    // Édition sur place d'une vue mémoire (gui/DebugWindows.cpp), machine à l'arrêt :
    // l'octet choisi (clic, Entrée l'édite), la saisie en cours, le dernier compte rendu.
    struct MemEditUi {
        bool     hasCursor = false;
        uint32_t cursor = 0;
        bool     active = false;           // saisie ouverte sur `addr`
        bool     ascii = false;            // colonne ASCII (un caractère) ou hexadécimale
        uint32_t addr = 0;
        bool     focusReq = false;         // donner le clavier au champ à la prochaine trame
        char     buf[8] = "";
        std::string status;
        bool     statusError = false;
    } hexEdit;
    // Vues supplémentaires du débogueur (gui/DebugWindows.cpp, « New memory view » et « New
    // disassembly view ») : trois vues mémoire et trois listings indépendants. Chacune a son
    // adresse, et peut suivre une expression réévaluée à chaque trame (« a7 », « [sp] »).
    // Gardées par les dispositions (ligne « view= » de gui/UserLayouts) ; ni dans neost.cfg
    // ni dans l'état de la machine.
    struct ExtraView {
        uint32_t addr = 0;
        char follow[64] = "";              // vide : adresse fixe
        char addrBuf[64] = "";
        std::string error;
        uint32_t lastFollow = 0xFFFFFFFFu; // dernière valeur suivie : le listing recentre s'il change
        neost::dasmnav::View view;
        neost::dasmnav::Memo memo;
        float wheelRest = 0.0f;
    };
    static constexpr int kExtraViews = 3;
    std::array<ExtraView, kExtraViews> memViews, dasmViews;
    bool showMem2 = false, showMem3 = false, showMem4 = false;
    bool showDasm2 = false, showDasm3 = false, showDasm4 = false;
    // Profileur (gui/ProfilerWindow.cpp, core/Profiler) : attaché au CPU fenêtre ouverte et
    // mesure en cours seulement ; profFramesLeft > 0 : « Profile one frame ». Hors état.
    bool showProfiler = false;
    Profiler profiler;
    bool profRunning = false;
    int  profFramesLeft = -1;
    bool& memViewOpen(int i) { return i == 0 ? showMem2 : i == 1 ? showMem3 : showMem4; }
    bool& dasmViewOpen(int i) { return i == 0 ? showDasm2 : i == 1 ? showDasm3 : showDasm4; }
    // Désassembleur : suit le PC, ou montre le code autour de dbgViewAddr (la ligne choisie).
    bool     dbgFollowPc = true;
    uint32_t dbgViewAddr = 0;
    // Raccourcis clavier de la carte de chaleur : la décision « cette touche est à la
    // carte, pas au ST » se prend DANS onKey, au moment de la touche (heatMapClaimsKey),
    // sur l'état de la dernière trame dessinée ; la fenêtre consomme ensuite la file.
    // Une touche n'a donc jamais deux destinataires. Cf. DEV.md § Carte de chaleur.
    struct HeatKeyOwner {
        bool mapHovered = false;           // le pointeur survole la carte
        bool windowHovered = false;        // ... ou la fenêtre (barre d'outils, inspecteur)
        bool windowFocused = false;
        bool popupOpen = false;            // un menu de la fenêtre est ouvert (Échap le ferme)
    } heatKeys;
    std::vector<std::pair<int, int>> heatKeyQueue;   // (touche GLFW, modificateurs) prises par la carte
    // Par touche GLFW : son dernier APPUI a-t-il été pris par la carte ? Une répétition
    // (GLFW_REPEAT) suit son appui : jamais prise si l'appui est parti au ST.
    uint8_t heatKeyPressOwned[512] = {};
    std::string litProbeTag;               // harnais « lit » : compter les pixels allumés de l'image rendue
    // Touches réellement transmises au ST par onKey (harnais : preuve qu'une touche
    // arrive, ou n'arrive pas, à la machine).
    long    stKeyMakes = 0;
    uint8_t stLastScancode = 0;
    bool showJoy = false;                  // fenêtre joystick (visualisation live)
    bool showKbd = false;                  // fenêtre clavier virtuel (dessiné, touches cliquables)
    bool showPrinter = false;              // fenêtre de l'imprimante (gui/PrinterWindow)
    bool printerOn = false;                // FX-80 branchée sur le port parallèle (printer_fx80=)
    std::string printerModel = "fx80";     // modèle de l'imprimante (printer_model=)
    bool showCfg = true;                   // fenêtre Configuration
    bool showFloppy = true;                // fenêtre indépendante des disquettes
    std::string cfgFind;                   // réglage trouvé par la recherche, rappelé en tête de sa page
    int  cfgPage = 0;                      // page courante de la fenêtre Configuration
    bool cfgFocusReq = false;              // amener Configuration au premier plan (onglet ancré caché)
    bool profilesDirty = false;            // un profil vient d'être écrit/supprimé → relire le dossier
    std::vector<std::string> dropped;      // chemins glissés-déposés, consommés dans la boucle

    // ─── Effets CRT (façade moniteur) ────────────────────────────────────────
    // Passe FBO shader appliquée à l'écran ST. Opt-in, à échec gracieux (cf.
    // gui/CrtEffectStack). En kiosk la config est figée → crtOn / crtParams viennent
    // du neost.cfg (ou de --crt/--crt-preset).
    neost::CrtEffectStack crt;
    neost::CrtParams      crtParams;
    bool crtOn   = false;                  // effets CRT activés
    bool crtInit = false;                  // initialize() déjà tenté (une seule fois)
    bool showCrt = false;                  // fenêtre de réglages CRT visible (fenêtré)

    // ─── Débogueur (fenêtré) : breakpoints PC + pause/continue/step ──────────
    bool showDbg      = false;             // fenêtre « Débogueur » visible
    bool showWatch    = false;             // fenêtre Watch (valeurs, n'arrête jamais)
    // Inspecteur du faisceau (gui/BeamInspector) : journal attaché au Shifter fenêtre ouverte
    // seulement ; course à l'arrêt vers un point du faisceau. Ni dans neost.cfg ni dans l'état.
    bool showBeam     = false;
    neost::VideoWriteLog beamLog;
    std::optional<neost::beaminspect::Target> beamRun;
    neost::breaklist::List breaks;         // LA liste des points d'arrêt (core/BreakList)
    neost::watchlist::List watches;        // la fenêtre Watch (core/WatchList), gardée dans neost.cfg
    bool dbgPaused    = false;             // émulation gelée (breakpoint atteint ou pause manuelle)
    bool dbgStepFrame = false;             // requête « avancer d'une trame » (traitée dans la boucle)
    bool dbgStepOver = false;
    bool dbgStepOut = false;
    bool dbgStepInstr = false;             // requête « avancer d'une instruction » (idem)
    // « Step Back » (core/StepBack) : ancrage pris chaque fois que la machine quitte une pause,
    // débogueur ouvert ; la requête est servie par la boucle, machine à l'arrêt. Hors état.
    StepBack stepBack;
    bool dbgStepBack = false;
    bool sbWasPaused = false;
    SymbolTable symbols;                   // table de symboles (noms ↔ adresses)
    // Démarrage en débogage (--load-state, --symbols, --break, --load, --stop), appliqué
    // à la fin d'appInit, machine prête (core/DebugLaunch, gui/AppInit.cpp).
    struct DebugLaunchCli {
        std::string loadState, symbols;
        std::vector<std::string> breaks;   // ADDR ou SYMBOLE
        std::vector<std::string> loads;    // ADDR:fichier
        bool stop = false;
    } dbgCli;
    // Vue du débogueur (gui/DebugWindows.cpp) : listing, curseur, mémo de la remontée,
    // arrêts vus, compteurs de cycles. Ni dans neost.cfg ni dans l'état de la machine.
    struct DebuggerUi {
        neost::dasmnav::View view;         // première ligne, ligne choisie, lignes visibles
        neost::dasmnav::Memo memo;         // débuts connus et mots forcés en donnée
        bool     centerReq = true;         // centrer la ligne choisie à la prochaine trame
        bool     wasPaused = false;
        int64_t  stopClock = -1;           // horloge (Scheduler::now) au dernier arrêt vu
        uint32_t stopPc = 0;
        int64_t  lastRun = -1;             // cycles entre les deux derniers arrêts (pas ou exécution)
        int64_t  mark = 0;                 // horloge du repère (bouton Reset)
        std::array<uint32_t, 64> history{};   // PC des derniers arrêts : débuts sûrs pour remonter
        int      historyN = 0;
        float    wheelRest = 0.0f;         // reste de molette d'un trackpad
        int      tool = 1;                 // sous le listing : 0 rien, 1 points d'arrêt, 2 surveillances, 3 symboles
        bool     focusGoto = false;        // Ctrl+G : le champ « Go to » prend le clavier
        bool     machineStop = false;      // arrêt venu de la machine (point d'arrêt, NatFeats) : focus
        int      focusFrames = 0;          // trames restantes pour libérer le champ actif après un arrêt
        std::vector<uint32_t> followStack; // Droite : lignes d'où l'on a suivi un saut (Gauche y revient)
    } dbg;
    // Ralenti : Ctrl+Alt+L bascule entre 100 % et la dernière autre vitesse.
    bool speedToggleReq = false;
    int  lastOtherSpeed = 10;

    // ─── Ancrage (docking) ───────────────────────────────────────────────────
    // Les fenêtres de debug deviennent des ONGLETS d'une disposition persistante au
    // lieu d'une pile de fenêtres qui se recouvrent. Exige la branche `docking` de
    // Dear ImGui (IMGUI_HAS_DOCK) — cf. extern/imgui, sous-module épinglé.
    bool dockOn    = true;                 // mode ancré actif (persisté : neost.cfg dock=)
    bool dockReset = false;                // requête « réinitialiser la disposition »
    unsigned int dockId = 0;               // ImGuiID du nœud racine du dockspace

    // ─── Auto-plug (disks/dongles.txt) : mémoire de ce QU'ON a branché ───────
    // Le montage à chaud enchaîne les jeux (ludothèque, borne). L'auto-plug ne
    // remplissait que les emplacements vides et ne retirait JAMAIS rien : la clé du jeu
    // précédent restait en place. Une clé Leader Board oubliée sur le port 1 force
    // HAUT+BAS en permanence (PortDevices::joyOverlay) — la manette du jeu suivant est
    // cassée, et cfg.joy1 ayant été persisté, ça survit au redémarrage.
    // On note donc ce que l'auto-plug a posé, pour le retirer au RESET EXPLICITE suivant
    // si la disquette de A ne le désigne plus (pas au simple changement de disquette :
    // une vraie clé ne bouge pas quand on insère le disque 2 — cf. autoDongleSync). On
    // ne retire QUE ce qu'on a posé ET qui n'a pas bougé depuis : la page Dongles reste
    // souveraine.
    PortDevices::Device autoPortDev[int(PortDevices::Port::Count)] = {};
    CartridgeKey::Model autoCartKey = CartridgeKey::Model::None;

    // ─── Matériel RÉELLEMENT appliqué (modèle demandé, RAM, FPU, ROM) ────────
    // `cfg` dit ce qu'on VEUT ; ces champs disent ce qui tourne. Sans eux, une ROM
    // disparue entre la saisie et l'application (profil, préréglage) laissait une
    // machine hybride — nouveau modèle, ancienne ROM — et le rom= manquant déjà écrit
    // dans neost.cfg : « Starting without a TOS » au lancement suivant. applyConfig
    // revient sur eux quand la ROM voulue ne se charge pas.
    std::string hwRom, hwMachine, hwMem;
    int hwTtRamMiB = 0;
    bool hwFpu = false;
    bool hwValid = false;                  // faux tant qu'aucune ROM n'a été chargée
    // Un chemin HORS de la fenêtre Configuration a changé cfg.rom/machine/mem (dépôt
    // d'un TOS, repli d'applyConfig) : ses champs « en attente » doivent être ressemés,
    // sinon « Apply and restart » remettrait l'ancienne valeur. Consommé par la boucle.
    bool cfgUiResync = false;

    // ─── La SESSION : la machine émulée et ses périphériques hôtes ───────────
    // Tout ce que main() tenait en variables locales, et que la boucle ET les
    // services (ci-dessous) doivent tous les deux atteindre. Construits par
    // appInit() dans cet ordre : chemins, config, machine, hôtes, fenêtre.
    std::string exeDir;                    // dossier de l'exécutable (résolu, jamais argv[0] nu)
    std::string disksDir, cartsDir, hdDir, gemdosDir, romsDir;
    // Catalogue des disquettes de compilation (data/compdisks, MIT) : nomme les menus
    // de la scène dans la ludothèque et la borne. Vide si le fichier manque.
    neost::CompDiskCatalog compDisks;
    neost::appconfig::Config cfg;          // la config de TRAVAIL (cf. cfgPristine)
    std::string workstationDisk;          // disque de démarrage à retirer au retour à un modèle Atari
    std::string workstationPreset;        // identifiant du manifeste du profil ouvert
    std::string workstationHelpPreset;    // profil à installer
    bool workstationHelpExisting = false;
    std::string workstationHelpError;     // échec de la dernière installation, en anglais
    std::string workstationChooseReq;     // « Open existing... » demandé pour ce profil
    // Installation depuis le disque de départ du paquet, sur un fil à part : la fenêtre
    // reste vivante et affiche « Installing… ». Le destructeur attend la fin du fil.
    struct WorkstationInstallJob {
        std::string preset, destination;
        std::thread worker;
        std::atomic<bool> done{false};
        bool ok = false;
        std::string error;
        ~WorkstationInstallJob() { if (worker.joinable()) worker.join(); }
    };
    std::unique_ptr<WorkstationInstallJob> workstationInstall;
    std::unique_ptr<neost::appconfig::Config> beforeWorkstation;
    std::unique_ptr<Workstation> beforeWorkstationOptions;
    std::shared_ptr<void> workstationLock; // verrou du disque personnel
    std::unique_ptr<Workstation> workstation; // autorisations de la session
    // Démarrage, aide et arrêt de la Workstation en cours (gui/WorkstationSession.cpp).
    struct WorkstationRun {
        neost::WorkstationBoot boot;
        neost::WorkstationShutdown shutdown;
        bool fast = false;                 // démarrage accéléré en cours : machine au rythme de l'hôte, son coupé
        bool userInput = false;            // une touche ou un clic : rend aussitôt le rythme réel
        std::chrono::steady_clock::time_point t0, shutT0;   // début du démarrage, de l'arrêt (temps réel)
        bool banner = false;               // bandeau de démarrage affiché (journal : vu, puis retiré)
        bool help = false;                 // message d'aide de l'arrivée au bureau, ouvert
        bool helpShown = false;            // déjà montré par ce processus
        // Quit : fermeture de la fenêtre ; Model : modèle de la barre d'outils ; State : reprise
        // d'un état sauvegardé ; Apply : réglages appliqués (redémarrage) ; Rom : autre TOS
        // (fenêtre ROMs, ROM déposée puis « Install a TOS », page ROM de la configuration).
        enum class Then : uint8_t { None, Stay, Quit, Model, State, Apply, Rom };
        Then ask = Then::None;             // question ouverte : fermeture, modèle, état, réglages
        Then then = Then::None;            // ce qui suit l'arrêt demandé
        int thenPreset = -1;               // modèle à ouvrir après l'arrêt
        int resumePreset = -1;             // modèle à appliquer au tour suivant, sans reposer la question
        std::function<void()> resume;      // State, Apply, Rom : la demande retenue, rejouée après l'arrêt
        bool passOnce = false;             // la demande rejouée passe une fois sans reposer la question
        bool closeConfirmed = false;       // fermeture déjà décidée : ne plus intercepter
        bool poweredOff = false;           // l'invité s'est éteint : la machine ne tourne plus
        bool restartReq = false;           // « Start again » : remise sous tension en fin de tour
        int offTicks = 0;                  // tours de boucle machine éteinte (harnais --run-frames : sortie)
    } ws;
    // ⚠ L'ORDRE de ces membres est un CONTRAT, pas une présentation : c'est l'ordre
    // de construction de l'ancien main(), et la destruction le déroule À L'ENVERS.
    // `audio` doit être détruit avant les synthés MIDI et `machine`, qu'il
    // référence. `hayesModem` référence machine.mfp : avant `machine`.
    std::unique_ptr<Machine>        machine;
    std::unique_ptr<HayesModem>     hayesModem;   // nul tant que le modem est OFF
    std::string modemPortBuilt, modemListenBuilt; // port effectif et écoute du modem branché
    // Anneau MIDI sur UDP (midi_net=, page MIDI) : nul tant qu'il est débranché.
    // L'ACIA (machine.midi) le référence par pointeur : avant `machine`, comme le modem.
    std::unique_ptr<MidiRing>       midiRing;
    std::string midiRingStatus;            // dernier état, affiché par la page MIDI
    std::unique_ptr<NetBackendNull> etherNull;
    std::unique_ptr<NatBackend>   natNet;
    std::unique_ptr<MidiOutHost>    midiOut;
    std::unique_ptr<MidiInHost>     midiIn;
    std::unique_ptr<Mt32Synth>      mt32;
    std::unique_ptr<GmSynth>        gm;           // synthé GM intégré (TSF) — mixé comme le MT-32
    std::unique_ptr<DriveSound>     drive;
    std::unique_ptr<Audio>          audio;        // DERNIER des consommateurs : détruit en premier
    std::unique_ptr<GlScreen>       screen;
    // Fenêtre Memory Heatmap : APRÈS `machine` (détruite avant elle) — sa session
    // détache la carte de la machine en mourant (cf. core/HeatSession.hpp).
    std::unique_ptr<HeatWindow, HeatWindowDeleter> heatWin;
    // Fréquence de sortie RÉELLE (le périphérique en négocie une — cf. Audio::rate()).
    uint32_t audioRate = 48000;
    bool driveSoundAvail = false;          // échantillons chargés et sortie hôte ouverte
    bool driveSoundOn    = false;          // …et le réglage drivesound= les demande
    // Cadence : échéance réelle de la PROCHAINE trame émulée (cf. la boucle).
    std::chrono::steady_clock::time_point emuNext{};
    int machineSpeed = 100;
    double lastMx = 0, lastMy = 0;         // dernière position curseur (deltas souris)
    // Reste FRACTIONNAIRE du delta souris mis à l'échelle (cf. mouseSpeed) : ce qui
    // n'atteint pas un pas entier est reporté, sinon un réglage < 1 perdrait tous les
    // petits mouvements et la souris ST resterait immobile sur un déplacement lent.
    double mouseAccX = 0, mouseAccY = 0;

    // Rectangle À L'ÉCRAN de l'image ST (px fenêtre), relevé à chaque trame par
    // drawStScreen/drawStKiosk. Sert à centrer les bandeaux qui parlent de la MACHINE
    // (« machine gelée ») sur l'écran ST plutôt que sur la fenêtre entière : au bureau
    // l'écran ST n'occupe qu'une partie de la fenêtre, et un bandeau centré sur celle-ci
    // recouvrait le menu et le panneau des disquettes.
    // stRectValid = false tant qu'aucune trame n'a dessiné l'écran (repli : la fenêtre).
    float stRectX0 = 0, stRectY0 = 0, stRectX1 = 0, stRectY1 = 0;
    bool  stRectValid = false;

    // --shot-window PREFIX FROM COUNT : capture de la FENÊTRE RENDUE (glReadPixels du
    // framebuffer par défaut), une PPM par trame. Indispensable pour instruire un défaut
    // d'AFFICHAGE : --shot ne rend que le framebuffer ÉMULÉ, donc tout ce qui se passe
    // entre lui et l'écran (échelle, filtrage, passe CRT) était invisible au harnais —
    // c'est ce qui a laissé passer les bandes rapportées sur Super Hang-On le 2026-09-02.
    std::string shotWinPrefix;
    long shotWinFrom = 0;
    int  shotWinMax = 0, shotWinDone = 0;
    // Réglage « joystick au clavier » à RENDRE en quittant la borne. Initialisé à
    // false et non à kbdJoy : lancé en --kiosk, kbdJoy vaut déjà true, et la sortie
    // vers le bureau avalerait les flèches + Alt droit du ST sans rien afficher.
    bool kbdJoyDesk = false;

    App();
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // ─── Les SERVICES : ce que la boucle et les menus déclenchent ────────────
    // Anciennes lambdas de main(), à l'identique. Chacune agit sur la session
    // ci-dessus ; aucune ne dessine.
    std::vector<neost::DongleRule> loadDongleTable();
    std::string resolvePath(const std::string& given);
    void usatanApply();
    // Coprocesseur (socket du Mega STE, coprocesseur facultatif du Falcon, modèle MC68881 ou
    // MC68882 du TT et du Falcon) et moniteur du Falcon, d'après la config. Avant un reset.
    void hardwareOptionsApply();
    // Sortie écoutée du Falcon et du TT (falcon_output=, tt_output=) : hors état, à chaud.
    void soundOutputApply();
    // Disques IDE du Falcon d'après ide= et ide2= : un chemin vide démonte ; un chemin
    // refusé laisse le montage courant, que la config reprend.
    void falconIdeApply();
    void cdRomApply();       // lecteurs de CD-ROM de cfg (ide_cd=, ide2_cd=, scsi_cd=)
#ifdef NEOST_WITH_NET
    void modemApply(bool on);
#endif
    NetBackend* neBackend();
    void natApply(bool on);
    void etherApply(bool on);
    void netUsbeeApply(bool on);
    void midiOutApply();
    void midiInApply();
    // Ouvre (ou ferme) l'anneau MIDI selon cfg.midiNet, puis recâble MIDI OUT et
    // MIDI IN (midiOutApply/midiInApply le prennent en compte).
    void midiRingApply();
    bool midiLearnUids();
    // Réseau, clé cartouche et périphériques des ports depuis `cfg`, dans UN SEUL
    // ordre — celui du démarrage — partagé par AppInit et le chargement d'un profil.
    bool keyboardApply();         // vrai processeur du clavier selon cfg.realKeyboard ; faux si la ROM manque
    void applyPeripherals();
    void applyConfig();
    bool configureWorkstation(const Workstation& next);
    void openWorkstationPreset(const neost::MachinePreset& preset);
    // Dossier du disque de départ livré (workstation/starter.ini), vide s'il manque.
    std::string workstationStarterDir() const;
    void pollWorkstationInstall();
    void startWorkstationProfile(const neost::MachinePreset& preset, const std::filesystem::path& path);
    // « Open existing... » : workstation.ini d'un bureau déjà installé, mémorisé dans neost.cfg.
    void chooseExistingWorkstation(const neost::MachinePreset& preset);
    bool leaveWorkstationPreset();
    bool confirmTrackLoss(bool driveA, bool driveB);
    // Session Workstation : le suivi du démarrage repart (profil ouvert, reset, « Start again »).
    void workstationBootBegin();
    // FreeMiNT tourne (au-delà d'EmuTOS) et n'est pas éteint : fermer ou changer de modèle le couperait.
    bool workstationGuestUp() const;
    // Arrêt propre demandé à l'invité ; `then` : rester, quitter NeoST ou ouvrir thenPreset.
    void workstationShutDown(WorkstationRun::Then then, int preset = -1);
    // Réglage de la Workstation à garder dans neost.cfg, même pendant la session (cf. saveConfig).
    void workstationPersist(void (*change)(neost::appconfig::Config&));
    // Fermeture demandée (menu, palette, bouton de la fenêtre) : question si FreeMiNT tourne.
    void requestQuit();
    void switchKioskMode(bool on);
    void toggleFullscreen();
};

// L'instance unique. Les callbacks GLFW (onKey, onMouseButton, glisser-déposer) et
// les gestionnaires de réglages ImGui ont une signature IMPOSÉE, sans paramètre où
// passer un contexte : ils passent par ici. Tout le reste reçoit `App&`.
App& app();

// Accorde l'AUTO-PLUG (disks/dongles.txt) à l'image `image` du lecteur A. Branche ce
// qu'elle désigne dans les emplacements LIBRES, sans jamais rebrancher ce qui y est
// déjà (une clé rebranchée repart de zéro). `atReset` : reset machine explicite — seul
// moment où l'on RETIRE ce que l'auto-plug avait posé et que l'image ne désigne plus
// (cf. autoPortDev / autoCartKey ci-dessus). Renvoie ce qui a été branché, en clair ;
// `changed` dit si `cfg` a bougé (à persister).
std::string autoDongleSync(App& A, Machine& machine, neost::appconfig::Config& cfg,
                           const std::string& image, bool atReset, bool& changed);

// ─── Services libres (ils ne touchent pas à l'état, ou seulement au gel) ────
bool fileExists(const std::string& p);
// Bus::loadTos accepterait-il ce fichier ? (présent, régulier, 1 octet à 1 Mo, pas un
// compatibilité TOS/modèle). Test fait AVANT d'appliquer un modèle, pour ne jamais le laisser
// sans sa ROM. romUnloadableReason rend "" si oui, sinon le message à afficher.
bool romLoadable(const std::string& resolvedPath, MachineType model = MachineType::St);
bool readWorkstationManifest(const std::string& path, std::string& theme, std::string& resolution);
bool prepareWorkstation(const std::string& directory, Workstation& ws, neost::appconfig::Config& cfg,
                        std::shared_ptr<void>& lock, std::string& preset);
const char* workstationManifestPreset(const std::string& theme, const std::string& resolution);
std::string romUnloadableReason(const std::string& resolvedPath, MachineType model = MachineType::St);
// Famille ou format requis quand la ROM ne convient pas au profil demandé.
const char* tosFileUnsupportedMachine(const std::string& resolvedPath, MachineType model = MachineType::St);
// Le fichier a-t-il l'en-tête d'un TOS : BRA.S ($601E pour TOS 1.00, $602E ensuite)
// puis une version plausible à l'offset 2 ? `size` reçoit la taille du fichier.
bool looksLikeTosHeader(const std::string& path, std::uintmax_t& size);
// Résout un chemin de données indépendamment du répertoire courant : tel quel,
// puis relatif au répertoire de l'exécutable (utile quand on lance depuis build/).
std::string resolveData(const std::string& given, const std::string& exeDir);
// Disquettes d'une archive (.zip, .7z, .gz) : extraites UNE fois sous
// « <dossier de neost.cfg>/archives/v2/<nom>/<taille>/<empreinte>/ », jamais réécrites (le jeu y garde
// ce qu'il écrit), triées par nom. Vide si rien n'est montable : A.stateMsg dit pourquoi.
std::string archiveCacheRoot(const std::string& exeDir);
std::vector<std::string> archiveDisks(App& A, const std::string& archive, std::string* gemdosDir = nullptr);
// Chemin de montage : une archive est remplacée par sa première disquette ; tout autre
// chemin est rendu tel quel. Vide si l'archive ne donne rien.
std::string mountableFloppy(App& A, const std::string& path, std::string* gemdosDir = nullptr);
// ROM par défaut d'un modèle : EmuTOS 256 Ko pour STE/MegaSTE, 192 Ko sinon.
std::string pickTosForMachine(const std::string& machine, const std::string& current,
                              const std::string& exeDir, const std::string& romsDir,
                              const std::string& userRomsDir = {});
// Clé ide_order= / ide2_order= → ordre des octets d'une unité IDE (auto si inconnue).
FalconIde::ByteOrder ideByteOrder(const std::string& v);
void loadRtcFromConfig(Machine& m, const neost::appconfig::Config& c);
void snapshotRtc(Machine& m, neost::appconfig::Config& c);
// force=true : écrit la config MÊME en kiosk (normalement figé) — cf. la définition.
void saveConfig(App& A, const std::string& exeDir, neost::appconfig::Config& c,
                Machine* machine = nullptr, bool force = false);

// Reprise d'un état depuis un fichier (--load-state), le wakestate de l'état adopté
// comme pour les emplacements (gui/AppLoop.cpp). Faux : refusé, raison dans lastStateError.
bool loadStateAdopting(App& A, const std::string& path);

// ─── Session Workstation (gui/WorkstationSession.cpp) ───────────────────────
void onWindowClose(GLFWwindow* w);                 // bouton de fermeture, Cmd+Q : question si FreeMiNT tourne
bool workstationHoldModelChange(App& A, int preset);   // vrai : question posée, changement retenu
// State, Apply, Rom : vrai si FreeMiNT tourne, la question est posée et `resume` retenue ; elle
// sera rejouée après l'arrêt propre ou l'extinction, et passera alors sans question.
bool workstationHold(App& A, App::WorkstationRun::Then kind, std::function<void()> resume);
bool workstationFastPacing(App& A);                // vrai : ce tour joue au rythme de l'hôte
void workstationBeforeFrame(App& A);               // avant chaque trame émulée (touches de l'arrêt)
void workstationAfterFrame(App& A);                // après chaque trame émulée (suivi, arrêt)
bool workstationGuestExited(App& A);               // NF_SHUTDOWN pendant une session : vrai si pris en charge
void drawWorkstationSession(App& A);               // bandeaux, questions, aide

// ─── Le cycle de vie du frontend (chantier A9) ──────────────────────────────
// appInit renvoie -1 pour « continuer », sinon le code de sortie du processus
// (--help / --version / option inconnue / échec d'ouverture de fenêtre).
int  appInit(App& A, int argc, char** argv);
void appLoop(App& A);
void appShutdown(App& A);
