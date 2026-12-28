// =============================================================================
//  AppConfig.hpp — neost.cfg : structure, analyse, écriture, profils nommés.
//
//  Extrait de main.cpp, qui frôlait les 5000 lignes en mélangeant la persistance,
//  une douzaine de panneaux ImGui et la boucle principale. Ce découpage n'est pas
//  cosmétique : le FORMAT de configuration est de la logique pure (des parseurs,
//  une écriture atomique) et, tant qu'il vivait dans main.cpp, RIEN ne pouvait
//  l'exercer — main.cpp n'est lié à aucune cible de test. Ici, la TU ne dépend ni
//  de GLFW ni d'ImGui : elle entre dans neost_core, donc dans neost-selftest
//  (cf. tests/selftest_logic.cpp, aller-retour parse↔écriture).
//
//  Ce qui RESTE dans main.cpp : tout ce qui touche la Machine (loadRtcFromConfig,
//  snapshotRtc) et la politique de gel de la borne (saveConfig).
//
//  ⚠ writeConfigKeys et parseConfigLine se répondent clé pour clé : ne toucher
//  qu'ensemble, sinon un réglage s'écrit sans jamais se relire (ou l'inverse).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <map>
#include <array>
#include <cstdint>

#include <ctime>
#include <iosfwd>
#include <string>
#include <vector>

#include "audio/MidiTimecode.hpp"
#include "audio/MidiZones.hpp"
#include "core/Framing.hpp"
#include "gui/CrtParams.h"
#include "io/Rtc.hpp"

namespace neost::appconfig {

// --- Persistance des préférences (dernier ROM, type de moniteur) -------------
// Fichier neost.cfg à la racine du projet (à côté de build/).
// cpu = cœur 68000 (toujours "moira", cycle-exact ; clé conservée pour rétro-compat —
// une ancienne valeur "musashi" est tolérée puis ramenée à "moira" avec un avertissement).
// Défaut machine : 512 Ko ST + cœur Moira.
// joyport = port ST visé par l'émulation joystick clavier (0 ou 1, défaut 1 =
// port « jeux »). L'activation de cette émulation N'EST PAS persistée : elle
// démarre toujours OFF (elle avale flèches + Alt droit, ce qui « casse » le
// clavier des jeux — Cuddly, Captain Blood…) ; F11/menu l'activent à la session.
struct Config { std::string rom; std::string disk; std::string diskb; std::string cart; bool mono = false;
                std::vector<std::string> libraryFavorites, libraryRecent;
                std::map<std::string, std::string> libraryBootRom;  // image → ROM validée par le joueur
                static constexpr std::size_t kLibraryRecentLimit = 24;
                std::string gemdos;   // HD GEMDOS : dossier hôte monté en C: (vide = off)
                // Préférences locales. Le chemin HostFS suggère un dossier dans l'interface.
                bool workstationNatFeats = false, workstationVdi = false, workstationNova = false;
                std::string workstationHostFs;
                // Profil Workstation : démarrage accéléré jusqu'au bureau (workstation_fast_boot=),
                // et message d'aide de l'arrivée au bureau déjà vu (workstation_help_shown=).
                bool workstationFastBoot = true, workstationHelpShown = false;
                // Bureau Workstation désigné par « Open existing... », par profil du menu
                // (workstation_dir_ws-ocean=…) : cherché avant le dossier de données.
                std::map<std::string, std::string> workstationDirs;
                bool gemdosRo = false; // HD GEMDOS protégé en écriture (EWRPRO, hôte intact)
                std::string scsi;     // image SCSI cible 0 du TT
                std::array<std::string, 7> scsiIds; // scsi1= … scsi6= : cibles 1 à 6 ([0] inutilisé)
                std::string acsi;     // image disque dur ACSI cible 0 (vide = off)
                std::string ide, ide2; // Falcon : images IDE maître et esclave (vide = absente)
                // Ordre des octets de chaque image IDE : auto (reconnu à la table AHDI), ata
                // (ordre du disque) ou cpu (format du 68030) — --ide-order du headless.
                std::string ideOrder = "auto", ide2Order = "auto";
                // Lecteurs de CD-ROM (--ide-cd / --scsi-cd du headless). ide_cd= / ide2_cd= :
                // l'unité IDE du Falcon est un lecteur ATAPI, à la place de son disque ;
                // scsi_cd=ID:ISO : lecteur sur la cible SCSI ID (0-6) du TT ou du Falcon.
                // ISO vide = lecteur sans disque. Les profils écrivent ide_cd_off=1,
                // ide2_cd_off=1 ou scsi_cd= pour débrancher les lecteurs de la session.
                std::array<bool, 2> ideCd{};
                std::array<std::string, 2> ideCdIso;
                int scsiCdId = -1;     // -1 : pas de lecteur SCSI
                std::string scsiCdIso;
                // Son des lecteurs de CD (--cd-audio du headless, Machine::CdAudioRoute) :
                // line (sortie ligne mêlée côté hôte, défaut), mic (prise micro du Falcon), audioin
                // (broche « Audio In » du Falcon, mêlée au PSG devant le codec), off.
                std::string cdAudio = "line";
                bool modem = false;   // modem Hayes sur l'USART (pont AT → TCP)
                // Port du modem (--modem-port du headless) : st (USART du MFP, défaut),
                // serial1 (TT : USART du second MFP) ou modem2 (canal B du SCC : Mega STE, TT,
                // Falcon). Appels entrants (--modem-listen) : « [ADDR:]PORT », vide = sans écoute.
                std::string modemPort = "st";
                std::string modemListen;
                bool midiLoopback = false; // fiche de bouclage MIDI OUT→IN (diagnostics ; OFF = vrai ST)
                // Anneau MIDI sur UDP (MIDI Maze en ligne) : "hôte:port[:écoute]" du pair
                // aval, comme --midi-net du headless ; vide = anneau débranché.
                std::string midiNet;
                bool midiOutGm = false;    // MIDI OUT → synthé GM intégré (DLSMusicDevice macOS / TinySoundFont ailleurs)
                // Banque du synthé GM hors macOS : fichier .sf2 ou dossier à fouiller ;
                // repli sur les banques système. NeoST livre TimGM6mb dans roms/gm/.
                std::string gmSoundFont = "roms/gm";
                bool midiOutPort = false;  // MIDI OUT → port virtuel « NeoST MIDI OUT » (CoreMIDI/ALSA)
                // Appareils MIDI hôtes, désignés par leur NOM (un index se serait mis à
                // pointer le mauvais appareil dès qu'on en débranche un autre ; le nom
                // survit au débranchement ET permet la reconnexion à chaud).
                //
                // SORTIE : un AIGUILLAGE, pas un Thru box. Chaque destination porte le
                // masque des canaux qu'elle reçoit — « instrument 1 de Cubase vers le
                // piano logiciel, instrument 2 vers la groovebox ». Les messages système
                // (horloge, SysEx) vont à toutes, les filtrer casserait la synchro.
                // ENTRÉE : une FUSION. Chaque source peut être forcée sur son canal,
                // sans quoi deux claviers émettant tous deux sur le canal 1 seraient
                // inséparables et finiraient sur la même piste du séquenceur.
                // `uid` : identifiant unique de l'hôte (CoreMIDI ; chemin USB sous winmm ;
                // adresse de la carte sous ALSA), vide si indisponible (client logiciel)
                // ou si la config précède son introduction. Sans lui, deux
                // appareils du MÊME MODÈLE sont indistinguables — cf. MidiEndpoint.hpp.
                struct MidiOutDev { std::string name; uint16_t channels = 0xFFFF; std::string uid; };
                // `zones` : splitter clavier (plages de notes → canal, transposition),
                // vide = la source entière sur `channel`. Cf. audio/MidiZones.hpp.
                struct MidiInDev  { std::string name; int channel = 0; std::string uid;
                                    std::vector<neost::midi::KeyZone> zones; };
                std::vector<MidiOutDev> midiOutDevices;
                std::vector<MidiInDev>  midiInDevices;
                // Avance de livraison du MIDI OUT, en ms (0-200). Arbitrage
                // gigue/latence : cf. MidiOutHost::setLeadMs et son témoin lateBytes.
                int midiLeadMs = 30;
                // MIDI Time Code tiré du transport du ST, vers les sorties hôtes :
                // 0 = coupé, 24, 25, 29 (= 29,97 drop-frame), 30. Cf. MidiTimecode.hpp.
                int midiMtc = 0;
                // ACTIF PAR DÉFAUT depuis que Munt est vendorisé (extern/mt32emu) : la
                // bibliothèque est toujours là, il n'y a plus de raison d'attendre que
                // l'utilisateur découvre l'option. Sans ROM Roland dans mt32Roms,
                // l'ouverture échoue proprement et main.cpp remet le drapeau à false
                // en affichant l'erreur — aucun silence, aucune casse.
                bool midiOutMt32 = true;   // MIDI OUT → Roland MT-32/CM-32L émulé (Munt), mixé dans la sortie
                std::string mt32Roms = "roms/mt32"; // dossier des ROM Roland (MT32_*/CM32L_*)
                std::string mt32Model = "auto";     // auto | mt32 | cm32l (page Sound)
                // Mixeur (page Sound) : gains par source, 0..2, 1 = neutre.
                float mixYm = 1.0f, mixDma = 1.0f, mixDrive = 1.0f, mixMt32 = 1.0f, mixGm = 1.0f;
                // Clé Steinberg sur /ROM3 ($FB0000) : "" (aucune), cubase3 (rouge :
                // Cubase 3.10/Score/Audio), cubase2 (noire : Cubase 2.01), auto.
                std::string dongle;
                // Périphériques des ports (page Dongles) : un identifiant PortDevices::id
                // par port, "" = rien. `adapter=` (ancien, un seul) est relu et rangé
                // sur le port par défaut du périphérique.
                std::string joy0, joy1, rs232, printer, cartbutton;
                float mixDac = 1.0f;   // fader du DAC Pro Sound (page Sound)
                bool autoDongle = true; // disks/dongles.txt : brancher la clé d'un jeu au montage
                bool ethernec = false; // NE2000/EtherNEC sur le port cartouche
                bool netusbee = false; // NetUSBee : NE2000 + ISP1160 USB sur le port cartouche (exclusif d'ethernec)
                std::string usb1, usb2; // none / keyboard / mouse / disk:IMAGE / disk-ro:IMAGE
                bool slirp = false;    // NAT intégré ; nom interne conservé pour les anciens profils
                bool natRestricted = false;
                bool natAllowLoopback = false;
                std::string natForwards; // tcp|udp:adresse-hôte:port-hôte:port-ST, séparés par ;
                std::string netAllowDomains; // liste blanche sortante (NAT et modem) ; vide = OFF
                bool ultrasatan = false; // UltraSatan sur les cibles ACSI 0-1 (slot 1 = acsi, slot 2 = sd2)
                std::string sd2;       // image SD du slot 2 de l'UltraSatan (cible 1 ; vide = slot vide)
                std::string cpu = "moira"; std::string machine = "st";
                int ttRamMiB = 0;
                bool ttFloppyDd = false; // tt_floppy=dd : lecteur 720 Ko des premiers TT (défaut hd, AJAX)
                std::string mem = "1m"; bool fpu = false;  // 1040 ST : beaucoup de jeux demandent 1 Mo   // MC68881 Mega STE, coprocesseur du Falcon
                // Modèle du coprocesseur du TT et du Falcon : "68882" (défaut) ou "68881".
                std::string fpuModel = "68882";
                // Falcon : "68030" de série, "dfb1" à 50 MHz, "68040" ou "68lc040" (générique,
                // expérimental, MachineType.hpp § FalconCpu), et horloge du 68040 (16 ou 32).
                std::string falconCpu = "68030";
                int falconCpuMhz = 16;
                // Moniteur du Falcon (straps M1:M0) quand mono=0 : vga (défaut), rgb ou tv.
                std::string falconMonitor = "vga";
                // Sortie écoutée (page Sound) : Falcon headphone (défaut), monitor ou speaker ;
                // TT line (défaut) ou speaker. Hors état de la machine, comme --falcon-output
                // et --tt-output du headless (Machine::setFalconOutput, setTtSpeaker).
                std::string falconOutput = "headphone";
                std::string ttOutput = "line";
                // Quartz maître (core/Pacing.hpp) : pal (défaut), 32042, 32216 ou auto.
                std::string quartz = "pal";
                // Wakestate vidéo du ST et du Mega ST (1..4, défaut 3 ; Shifter::setWakeState). NEOST_WS
                // l'emporte pour la session sans être écrit ici. Sans effet sur les autres modèles.
                int wakeState = 3;
                int joyport = 1;
                // port0 = ce qui occupe le port 0 (port souris) : "mouse" (défaut — une
                // manette n'y va que si on l'y ÉPINGLE par joymap) ou "auto" (historique :
                // la 2e manette présente y va toute seule). Page Input.
                std::string port0 = "mouse";
                // Affectation des manettes HÔTE aux ports ST, persistée par GUID :
                // "guid:rôle,guid:rôle" avec rôle ∈ {0, 1, x} (port 0, port 1, off).
                // Une manette absente de la liste est AUTO (cf. stjoy::resolveAssign).
                std::string joymap;
                float joydeadzone = 0.30f; bool fastfdc = false;
                bool realKeyboard = false;   // vrai processeur du clavier : roms/ikbd.rom (Ikbd::setMcuRom)
                bool stePads = false;   // ports DB15 du STE branchés sur les joysticks (cf. Bus::stePadsWired)
                float volume = 1.0f;   // volume maître de la sortie audio (0..1, barre de menu)
                int audioLatencyMs = 85; // coussin audio visé (cf. Audio::setLatencyMs, --audio-latency)
                bool driveSound = true;  // bruits mécaniques du lecteur (roms/drivesound/, cf. DriveSound)
                std::string driveSoundSet = "steem";   // drivesound_set= : steem (défaut) ou mame (DriveSoundMix::Set)
                bool rewind = false;     // retour arrière : anneau d'états en mémoire (cf. core/Rewind.hpp)
                bool showHex = false, showCpu = false;
                bool showBitmap = false;       // explorateur de bitmaps (débogueur)
                bool showPaint = false;        // éditeur de dessin (gui/PaintEditor)
                int  paintZoom = 0;            // son zoom : 0 = ajusté à la fenêtre, sinon 1 à 32
                bool paintGrid = true;         // sa grille aux forts zooms
                bool showChips = false;        // fenêtre Chips (vues des puces, débogueur)
                bool showHeat = false;         // carte de chaleur des accès mémoire (débogueur)
                bool showWatch = false;        // fenêtre Watch du débogueur (core/WatchList)
                std::vector<std::string> watches;   // ses lignes « TEXTE,FORMAT » (watch=)
                std::string heatOpts;          // ses options (core/HeatMapView optionsText), vide = défaut
                bool showJoy = false;
                bool showKbd = false;          // fenêtre clavier virtuel (dessiné, touches cliquables)
                bool showPrinter = false;      // fenêtre de l'imprimante
                bool printerFx80 = false;      // imprimante FX-80 branchée (feuilles dans printouts/)
                std::string printerModel = "fx80";   // son modèle (io/EscpModels.hpp)
                bool showCfg = true;           // fenêtre des réglages matériels
                bool showFloppy = true;        // fenêtre indépendante des disquettes
                // Version de la DISPOSITION d'interface. Quand elle change, on resème la
                // disposition ancrée une fois : sinon un imgui.ini écrit par une version
                // précédente garde des nœuds pour des fenêtres disparues et la nouvelle
                // fenêtre Configuration flotte au-dessus de l'écran ST.
                bool uiWelcomeAlways = false;  // fenêtre d'accueil à chaque démarrage
                int uiVersion = 0;
                std::string uiAccent = "blue"; // accent de l'interface (gui/Theme)
                float uiScale = 0.0f;          // 0 si aucun zoom d’interface n’a été enregistré
                bool dock = true;              // mode ancré (dockspace ImGui) — cf. renderDockSpace
                bool autoZoom = true;          // zoom adaptatif de l'écran ST — cf. g_autoZoom
                float pictureRatio = neost::kSc1224Ratio;   // forme de l'image couleur du ST (core/Framing)
                float mouseSpeed = 1.0f;       // sensibilité de la souris émulée — cf. App::mouseSpeed
                bool desktopMouse = false;    // souris absolue GEM, sans capture
                bool clickCapture = true;     // un clic sur l'écran donne la souris à l'Atari
                bool crt = false;              // effets CRT actifs (façade moniteur)
                bool crtSet = false;           // neost.cfg portait une ligne crt= : sans elle, le
                                               // bureau choisit (actifs, sauf sur un Raspberry Pi)
                neost::CrtParams crtParams;    // réglages CRT (cf. gui/CrtParams.h)
                std::vector<std::string> romDirs;   // kiosk : dossiers ROM/disques additionnels (en plus de disks/)
                std::string rtc; std::time_t rtcSaved = 0;
                std::string falconNvram;
                std::string ttNvram; };

// Chemin du neost.cfg (à côté de build/, cf. exeDir).
std::string cfgPath(const std::string& exeDir);
// Slot de save-state : À CÔTÉ de neost.cfg, donc dans le dossier de configuration
// utilisateur quand celui du binaire est en lecture seule (AppImage, .dmg, /usr/bin).
std::string stateFilePath(const std::string& exeDir);

// « sec,min,hour,wday,day,month,year » → Rtc::DateTime (false si la ligne ment).
bool parseRtcConfig(const std::string& s, Rtc::DateTime& dt);

// Hygiène d'UNE ligne de neost.cfg, avant toute comparaison de valeur : retire la
// fin de ligne CRLF et les blancs de queue — ceux-ci SAUF sur les clés de chemin
// (rom=, disk=, gemdos=…), où une espace finale fait partie du nom. Exposée parce que le headless a son
// PROPRE lecteur du même fichier (--from-cfg) : tant que la règle était recopiée
// là-bas, les deux pouvaient diverger — et elles divergeaient (le headless ne
// rognait que le '\r', si bien qu'un « machine=st » suivi d'une espace retombait
// en silence sur la machine par défaut). Une seule définition, deux appelants.
void trimConfigLine(std::string& line);

// Applique UNE ligne « clé=valeur » à `c` (partagé par neost.cfg et les profils).
void parseConfigLine(Config& c, std::string line);
// Wakestate en service : NEOST_WS (envWs, 1..4) s'il est posé, sinon wakestate= de la configuration.
inline int effectiveWakeState(const Config& c, int envWs) {
    return (envWs >= 1 && envWs <= 4) ? envWs : (c.wakeState >= 1 && c.wakeState <= 4 ? c.wakeState : 3);
}

// modem_listen= : « [127.0.0.1:|0.0.0.0:]PORT » (PORT 0 = port libre choisi par l'hôte), la
// grammaire de --modem-listen. false si la valeur est illisible ; `loopbackOnly` vaut faux
// seulement pour 0.0.0.0, qu'il faut demander.
bool parseModemListen(const std::string& spec, int& port, bool& loopbackOnly);

// Coussin audio borné comme Audio::setLatencyMs : [20, 250] ms.
constexpr int kAudioLatencyMinMs = 20, kAudioLatencyMaxMs = 250;
constexpr int clampAudioLatencyMs(int ms) {
    return ms < kAudioLatencyMinMs ? kAudioLatencyMinMs
         : ms > kAudioLatencyMaxMs ? kAudioLatencyMaxMs : ms;
}

// Surcharges de SESSION venues de l'environnement (NEOST_GEMDOS_DIR,
// NEOST_ACSI_IMG) : elles pilotent la machine le temps du lancement, mais ne
// doivent JAMAIS atterrir dans neost.cfg. `gemdos`/`acsi` = valeur imposée (vide =
// pas de surcharge) ; `saved*` = valeurs lues dans neost.cfg avant la surcharge.
struct EnvOverrides {
    std::string gemdos, acsi;
    std::string savedGemdos, savedAcsi, savedCart;
};
// Ce qu'il faut ÉCRIRE : `c`, où chaque champ encore égal à sa surcharge reprend la
// valeur du fichier. Un champ que l'utilisateur a changé en séance (montage par le
// menu, profil) diffère de la surcharge et s'écrit normalement. La cartouche suit le
// GEMDOS : la cartouche système du HD occupe $FA0000, appShutdown lit donc cart=
// vide — sans ce retour, le cart= de l'utilisateur était effacé.
Config persistableConfig(const Config& c, const EnvOverrides& o);
Config loadConfig(const std::string& exeDir);

// Sérialisation. full=true : neost.cfg complet ; false : profil nommé.
void writeConfigKeys(std::ostream& f, const Config& w, bool full);
// Masque de canaux MIDI ↔ texte. « 1-16 », « 2 », « 1,3,10-12 », et « none » pour le
// masque VIDE — jeton nécessaire, sans quoi « aucun canal » ne se distingue pas d'une
// ligne illisible et l'appareil coupé revient grand ouvert au redémarrage. Déclarés
// ici pour que l'auto-test puisse les exercer : c'est de la logique pure.
uint16_t    parseChannelMask(const std::string& s);
std::string formatChannelMask(uint16_t m);

// Écrit la configuration. Le repli dans le répertoire courant est réservé à
// neost.cfg quand la destination principale est absente.
bool writeConfigAtomic(const std::string& finalPath, const Config& w, bool full,
                       bool cwdFallback, std::string& err);

// Profils nommés (profiles/*.cfg, même format que neost.cfg).
std::string profilesDir(const std::string& exeDir);
std::string profileFileName(const std::string& in);
std::vector<std::string> listProfiles(const std::string& dir);
bool saveProfile(const std::string& dir, const std::string& name,
                 const Config& c, std::string& err);
// Matériel et médias d'un état sauvegardé : les seules clés d'un profil qui décident si cet état peut revenir. Les
// préférences (volume, écran, entrées) n'en sont pas.
std::string stateSetupText(const Config& c);
bool loadStateSetup(const std::string& path, Config& c);
bool loadProfileInto(const std::string& dir, const std::string& name, Config& c);
bool deleteProfile(const std::string& dir, const std::string& name);

}  // namespace neost::appconfig
