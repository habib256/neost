// =============================================================================
//  AndroidMenu.hpp — Menu plein écran du frontend Android.
//
//  Il reprend la GRAMMAIRE du menu borne (main.cpp, drawKioskDiskMenu), parce
//  qu'elle a été pensée pour être lue à distance et pilotée sans clavier :
//    · un voile sombre, la machine EN PAUSE derrière ;
//    · deux zones — la ludothèque (« GAMES ») et les actions ;
//    · des rangées ÉNORMES, curseur vert ▶ sur la sélection ;
//    · insérer une disquette NE REDÉMARRE PAS (modèle « vraie machine ») —
//      seul « RESTART » relance ;
//    · une page clavier séparée, jeu NON mis en pause, pour envoyer une touche
//      au programme qui tourne dessous.
//  Ce qui change pour un téléphone : chaque rangée est TAPABLE au doigt, et la
//  navigation manette passe par la navigation clavier/pad de Dear ImGui.
//
//  La ludothèque elle-même (scan borné + tri par proximité, les suites du jeu
//  monté en tête) n'est PAS réécrite ici : c'est io/MediaScan, partagé avec la
//  borne.
//
//  Comme la fenêtre Configuration du bureau, ce menu NE FAIT RIEN : il remplit
//  des requêtes que la boucle consomme, seul endroit qui sait monter une image,
//  redémarrer la machine ou toucher au son.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "android/AndroidRoms.hpp"

namespace neost {

struct AndroidMenu {
    // --- État ----------------------------------------------------------------
    bool open      = false;    // menu affiché (machine en pause)
    bool keysPage  = false;    // page clavier (machine qui TOURNE)
    bool romPage   = false;    // page ROM système (dans le menu : machine en pause)
    int  romCur    = 0;        // index de la ROM chargée dans kAndroidRoms (AndroidRoms.hpp)
    // Réglages du TT et du Falcon (bas de la page ROM), recopiés par la boucle AVANT
    // draw. `hwSlot` = -1 pour la liste, sinon le réglage ouvert (0-2 TT : RAM,
    // moniteur, sortie ; 3-5 Falcon : idem), dont on choisit la valeur.
    AndroidHw hw;
    int  hwSlot    = -1;
    // Page DONGLES (dans le menu : machine en pause) : clé du port cartouche et un
    // périphérique par port, comme la page Dongles du bureau. `dongleSlot` = -1 pour
    // la vue d'ensemble, 0 pour la clé cartouche, 1 + index de PortDevices::Port pour
    // un port (liste des choix).
    bool donglePage = false;
    int  dongleSlot = -1;
    // Ce qui est branché, recopié par la boucle AVANT draw (le menu ne voit pas la
    // machine) : CartridgeKey::Model et PortDevices::Device par port.
    int  cartKey    = 0;
    int  portDev[5] = {};
    // Page DRIVES (dans le menu : machine en pause) : disque dur et disque compact du TT et du
    // Falcon, choisis parmi les images du dossier d'import. `drivesSlot` = -1 pour la vue
    // d'ensemble, 0 la liste des disques durs, 1 celle des disques compacts. Les choix vont
    // dans `hw` (ttHd, falconHd, cd) et partent par reqHw : la boucle redémarre la machine
    // pour un disque dur (le TOS ne sonde le bus qu'au démarrage), insère un disque compact à
    // chaud.
    bool drivesPage = false;
    int  drivesSlot = -1;
    std::vector<std::string> hdImages, cdImages;   // remplies par refreshDrives()
    int  diskSel   = 0;
    std::vector<std::string> disks;   // ludothèque, remplie par refresh()
    std::string dataDir;              // stockage INTERNE : données embarquées (diskA…)
    // Dossier d'IMPORT : stockage externe propre à l'application
    // (…/Android/data/<paquet>/files), joignable par USB/MTP sans permission —
    // le dossier interne, lui, est inatteignable sans root. "" si indisponible.
    std::string importDir;
    std::string mounted;              // chemin monté dans le lecteur A

    // --- Requêtes sortantes (consommées puis remises à zéro par l'appelant) ---
    std::string reqMount;      // insérer cette image (SANS redémarrer)
    bool reqRestart  = false;  // redémarrage à froid
    bool reqQuit     = false;
    bool reqRescan   = false;
    bool reqRewind   = false;  // reculer d'environ une seconde (core/Rewind)
    bool rewindOn    = false;  // retour arrière armé (éteint par défaut, comme le bureau)
    std::string status;        // dernier message de la boucle (retour arrière refusé…)
    int  reqKeyPress = -1;     // index dans kKeys : touche à envoyer au ST
    int  reqClick    = 0;      // 1 = clic gauche, 2 = clic droit
    int  reqRom      = -1;     // index dans kAndroidRoms : changer de ROM (boot À FROID)
    bool reqHw       = false;  // `hw` modifié : la boucle l'enregistre, et redémarre À FROID
                               // si la RAM ou le moniteur de la machine courante a changé
    int  reqCartKey  = -1;     // CartridgeKey::Model à brancher sur le port cartouche
    int  reqPlugPort = -1;     // PortDevices::Port …
    int  reqPlugDev  = -1;     // … et le PortDevices::Device à y brancher
    bool reqPortButton = false; // presser le bouton FREEZE/RIPPER (Multiface, URC)
    // Processeur du clavier (bas de la page ROM) : simulé, ou la ROM du HD6301 que
    // l'utilisateur fournit (jamais dans l'APK). `kbdReal` et `kbdRom` sont recopiés par la
    // boucle AVANT draw : mode en service, et ikbd.rom présente dans le stockage privé.
    bool kbdReal = false;
    bool kbdRom  = false;
    int  reqKeyboard = -1;      // 0 = simulé, 1 = réel
    bool reqPickKbdRom = false; // ouvrir le sélecteur de fichiers du système

    // Relit la ludothèque (io/MediaScan) et recale la sélection sur le monté.
    void refresh();
    // Relit les images de disque dur et de disque compact des deux dossiers.
    void refreshDrives();

    // Dessine le menu (si `open`) ou le seul bouton d'ouverture. `uiScale` cale
    // les tailles sur la densité de l'écran.
    void draw(float uiScale);
};

// Touches proposées par la page clavier — MÊME table que le menu borne
// (main.cpp, KIOSK_KEYS) : ce sont celles dont les jeux ST ont besoin.
struct MenuKey {
    const char* label;
    uint8_t     scancode;   // scancode ST ; 0 si c'est un clic souris
    int         click;      // 0 = touche, 1 = clic gauche, 2 = clic droit
};
extern const MenuKey kKeys[];
extern const int     kKeyCount;
extern const int     kKeyRows[][2];
extern const int     kKeyRowCount;

}  // namespace neost
