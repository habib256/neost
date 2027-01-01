// =============================================================================
//  selftest_logic.cpp — auto-test de la LOGIQUE PURE (pas d'émulation).
//
//  Ce que le headless ne peut pas couvrir : les fonctions sans machine ni ROM —
//  chemins hôte, parseurs, formats. Elles se testent en microsecondes, et jusqu'ici
//  elles ne se testaient nulle part : l'issue #37 (lecteur GEMDOS mort sur tous les
//  paquets Windows) tenait en UNE fonction de résolution de chemin que personne ne
//  pouvait exercer, faute d'endroit où poser dix lignes de test.
//
//  Volontairement SANS framework (le dépôt n'en a aucun, et n'en a pas besoin) :
//  un CHECK, un compteur, un code de sortie. Même forme de rapport que les
//  auto-tests du headless : « N OK, M FAIL ».
//
//  Lancer :  ./build/neost-selftest        (câblé au palier fast de run_all.py)
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/CompDisks.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "gui/AppConfig.hpp"
#include "gui/UiScale.hpp"
#include "gui/StKeys.hpp"
#include "util/HostPath.hpp"
#include "util/StatePath.hpp"
#include "util/JoyScript.hpp"
#include "util/ConfigPath.hpp"
#include "util/WorkstationStarter.hpp"
#include "util/RomProbe.hpp"
#include "util/Crc32.hpp"
#include "util/Env.hpp"
#include <fstream>

#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include "io/CartridgeKey.hpp"
#include "io/PortDevices.hpp"
#include "io/DongleTable.hpp"
#include "io/Mfp.hpp"
#include "core/YM2149.hpp"
#include "core/Videl.hpp"
#include "core/StateArchive.hpp"
#include "core/Symbols.hpp"
#include "audio/MidiEndpoint.hpp"
#include "audio/MidiInHost.hpp"
#include "audio/GmSynth.hpp"
#include "audio/SampleRing.hpp"
#include "io/MidiAcia.hpp"
#include "io/Ikbd.hpp"
#include "io/Rtc.hpp"
#include "core/BitmapView.hpp"
#include "core/Bus.hpp"
#include "core/Cpu68k.hpp"
#include "core/Blitter.hpp"
#include "core/DmaSound.hpp"
#include "io/Fdc.hpp"
#include "core/Pacing.hpp"
#include "core/Framing.hpp"
#include "libretro/Aspect.hpp"
#include "gui/NavRepeat.hpp"
#include "gui/KioskMenu.hpp"
#include "io/StJoyBits.hpp"

#include <cmath>
#include "util/MouseScale.hpp"
#include "core/MachineType.hpp"
#include "core/MachinePresets.hpp"
#include "core/TosChoice.hpp"
#include "io/FloppyCatalog.hpp"
#include "util/Archive.hpp"
#include "util/ArchiveDisks.hpp"
#include "io/MediaScan.hpp"
#include "core/Machine.hpp"
#include "android/AndroidRoms.hpp"
#include <filesystem>
#include <fstream>

#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>

using namespace neost;
using hostpath::Style;

static int g_ok = 0, g_fail = 0;

int testHostFrontend(); // MTC, MIDI IN, menu de la borne, touches, config hors paquet
bool testSccBrg(); // banc SCC + ordonnanceur dans selftest_scc.cpp
bool testSccSerial(); // cadence des caractères SCC, registres TDR/TSR et réception
int testMfpTx(); // pipeline USART MFP
int testMfpClock(); // diviseurs USART /1 et /16
int testMidiBreak(); // suspension et reprise TX MIDI
bool testSccRts(); // sortie RTS différée jusqu’au dernier stop
bool testSccSync(); // filtre WR3 Sync Character Load Inhibit
int testIkbdMouseMonitor(); // MouseAction et cadence commune après $17
int testMfpRxFormat(); // mots courts RX et format en vol
int testMidiTxFormat(); // formats et diviseurs TX ACIA
bool testSccTxFormat(); // WR5 cinq bits ou moins et format du TSR
bool testSccTxEnable(); // fin du caractère actif après désactivation TX
int testMfpRxEnable(); // arrêt RX, statut et registre UDR persistant
int testIkbdPause(); // PAUSE termine le caractère SCI engagé
int testMfpUsartControl(); // droits des bits de contrôle et de statut USART
bool testSccBreak(); // suspension TSR pendant SEND BREAK
int testIkbdOutputCapacity(); // capacité firmware indépendante du RDR ACIA
bool testSccClock(); // rapport rationnel des horloges directes SCC
int testMfpTurnaround(); // END au repos et auto-turnaround USART
bool testSccBrgClock(); // cadence rationnelle des caractères issus du BRG
int testMfpUnderrun(); // underrun mémorisé et front TXERR
int testFdcForceInterrupt(); // IRQ forcée et phase INDEX du média
bool testSccZeroCount(); // compteur BRG avant les diviseurs de sortie
bool testSccRxParity(); // parité reçue visible en bouclage avec mots courts
int testRtcBank(); // registres de banque indépendants du calendrier
int testFalconNvram();
int testTtRtc();
int testDsp56001(); // DSP56001 du Falcon, cœur nu (tests/dsp56001_logic.cpp)
int testCrossbar(); // Crossbar du Falcon, hors machine (tests/crossbar_logic.cpp)
int testVidel();    // VIDEL du Falcon, hors machine (tests/videl_logic.cpp)
int testFalconIde(); // port IDE du Falcon, unités ATA (tests/falcon_ide_logic.cpp)
int testFalconScsi(); // 5380 du Falcon par le DMA ST (tests/falcon_scsi_logic.cpp)
int testCdRom(); // lecteur de CD-ROM MMC, ATAPI (IDE du Falcon) et SCSI (tests/cdrom_logic.cpp)
int testEscpPrinter(); // imprimante ESC/P 9 aiguilles et sa sortie en pages (tests/escp_printer_logic.cpp)
int testRtcTimer(); // retenue du diviseur pendant arrêt TIMER EN
int testRtcLongElapsed(); // rattrapage calendaire sans limite de durée
int testRtcElapsedDifferential(); // comparaison avec les pas unitaires
int testRtcLongPhase(); // phase et retenue après arrêt prolongé
bool testSccChannelReset(); // reset IP/IUS isolé au canal ciblé
bool testSccMieIus(); // MIE masque sans effacer les interruptions en service
bool testSccAckPriority(); // priorité des IUS aussi pendant INTACK
bool testSccRxStop(); // RX un stop indépendamment du nombre de stops TX
bool testSccEchoTxClock(); // horloge TX indépendante de l’écho RX
bool testSccEchoBrgConfig(); // TC BRG sans effet sur écho RX à horloge directe
bool testSccEchoBrgControl(); // contrôle BRG indépendant de RXdirect, reprise écho invalidé
int testBusMmioMirror(); // écriture blitter atomique aussi aux miroirs24bits
int testNatFeats();
int testNfVdi();
int testNfHostFs();
int testNova(); // ET4000 via le bus VME
int testAciaOddByte(); // STE : octet impair ACIA = cycle de la puce
int testBlitterResetRetention(); // RAM halftone et pipeline source conservés au reset chaud
bool testSccExtendedRead(); // images WR via WR7' D6 sur Z85C30
int testAcsiWriteDestination(); // cible et secteur du WRITE différé conservés
int testAcsiLargeBounds(); // borne READ/WRITE non signée sur image sparse de plus de 1 Tio
bool testSccRxErrorIrq(); // pas d’IP RX sans donnée après vidage FIFO All/Special
int testMfpGpipComposite(); // XSINT qualifié après composition complète du GPIP7
int testAcsiCapacityLimit(); // refus des images hors capacité des compteurs ACSI
bool testSccRxErrorMode(); // verrou erreur conservé entre First/Special et SpecialOnly
int testStxDeletedTrack(); // marque F8 conservée dans les pistes STX réécrites
int testStxSectorRewrite(); // WRITE SECTOR normal remplace la marque F8 par FB
int testStxDataCrcWrite(); // WRITE SECTOR STX sur CRC données + durée secteur HD
int testStxSectorDam(); // WRITE SECTOR A8/A9 et marque persistante FB/F8
int testStxRawTrackOverlay(); // fusion locale des overlays dans une image de piste décodée
int testStxRawTrackWrap(); // champs STX traversant l’index, fusion circulaire bornée
int testStxReadAddressCrc(); // CRC ID signalé après les six octets READ ADDRESS
int testScpImage();         // SCP forgée : flux, séparateur du WD1772, tours, refus
int testIpfImage();         // IPF forgée : blocs, CRC32, flux de cellules, lecture WD1772 → STX, montage
int testSpectrum512();      // convertisseur Spectrum 512 : règle du format, .SPU, qualité aux bascules
int testIkbdAciaInit(); // sorties firmware rejetées avant initialisation du diviseur
int testIkbdAciaReset(); // registres ACIA conservés au reset du SCI clavier
int testIkbdSciReset(); // fragments CPU→SCI, réancrage et réception bit à bit
bool testSccFirstErrorReset(); // IP du premier caractère retiré aussi par Error Reset
int testDmaSoundMicrowireByte(); // fusion octet depuis DATA visible après décalage
int testDmaSoundMicrowireTiming(); // grille série et accès MMIO après fronts échus
int testRtcWriteOnly(); // TEST/RESET en écriture seule
int testMidiIrqTiming(); // ligne IRQ MIDI datée au transfert série
int testIkbdIrqTiming(); // ligne IRQ clavier datée aux fronts série
int testGemdosSnapshot(); // reprise transactionnelle des fichiers hôtes GEMDOS
int testDesktopMouse(); // pointeur absolu GEM, géométrie et pilote EmuTOS
int testMfpVectorRegister(); // bits réservés VR nuls, S et base préservés
int testFdcTrackIdLocation(); // IDs de piste ST compatibles avec tête et face réelles
int testFdcWrittenMarks(); // marques/CRC d'une piste écrite, ID sans données (5 tours)
int testMfpInternalLoopback(); // TSR H/L sélectionne le bouclage matériel interne
int testFdcSectorSizeSwitch(); // secteur STX long vers lecteur ST sélectionné en vol
int testMfpRxOverrun(); // erreur différée UDR puis acquittement RSR
int testMfpRxIrqTiming(); // RXFULL datée au stop même après service tardif
bool testSccExtStatus(); // verrous RR0 indépendants du masque maître WR1
int testMidiTxControl(); // phase du diviseur conservée à la sortie BREAK
int testMidiTxReclock(); // diviseur modifié pendant le caractère MIDI
int testIkbdTxControl(); // phase de reprise BREAK CPU vers IKBD
bool testSccBreakStatus(); // fronts BREAK conservés pendant un verrou externe
int testMidiTxPhase(); // départs MIDI sur les fronts du diviseur
int testIkbdTxPhase(); // phase des départs CPU vers IKBD usuels
bool testSccStatusModes(); // qualification Sync/Hunt et BREAK selon WR4/WR11
int testMfpBreak(); // BREAK ne commande que le mode USART asynchrone
bool testSccAutoEcho(); // sortie TSR déconnectée quand Auto Echo a priorité
int testStxWrittenTrack(); // une piste STX effacée ne ressuscite pas ses anciens secteurs
int testStxAbsentTrack(); // WRITE TRACK crée la piste absente d’une STX, relue et persistée
int testMfpAsyncBreak(); // cadence BREAK, fin TE et reprise asynchrones
bool testSccEchoReceive(); // écho hôte des formats RX connus
bool testTtSdlc();         // canal A TT : trames et statuts SDLC
int testAcsiTransfer(); // statut SCSI d'une erreur de plage DMA
bool testSccLocalLoopback(); // multiplexage RxD et sortie TxD en boucle locale
int testMfpGpipLines(); // fronts BUSY/XSINT et qualification GPIO
int testFdcMediaChange(); // première et dernière actions de changement de média
bool testSccEomReset(); // commande WR0 de remise à zéro du latch EOM
int testCpuStopIrq(); // réveil STOP indépendant des événements sans effet
int testMegaStePal();  // PAL du Mega STE : cache, SCC, densité
int testYmMovemWait(); // attentes du YM par instruction, MOVEM compris
int testEnvLookup();   // aucune lecture d'environnement pendant l'émulation (issue n° 49)
int testMfpWait();     // attente du MFP, programme en RAM puis en ROM
int testAciaVpaWait(); // attentes des ACIA : chaque cycle VPA se cale sur E
int testMachineTimerBAer(); // recalage immédiat Timer B après changement AER3
int testMfpMmioDecode(); // pairs fautifs, mots partiels et impairs void MFP
bool testPsgOddWrite(); // ombres impaires PSG selon largeur du Bus
int testDmaSoundMmioState(); // octet FF8920 relu à zéro, mode sauvegardé
bool testPsgReset(); // image des registres et silence après reset PSG
bool testYmC10Noise(); // filtre C10 aux coupures du circuit, bruit R6=0 égal à R6=1
int testBlitterRmw(); // atomicité TAS devant une échéance blitter
int testDioSte();          // durées, phases et exceptions du 68000 relevées par Dio sur STE
int testBlitterShareGap(); // tranches du blitter selon l'instruction du CPU (banc stBlitter)
int testSteCmapSlot(); // $FF8920-3F attend le créneau de la RAM sur STE (netlist ST-4081)
int testMachineFdcMediaVbl(); // Mediach suit les vrais VBL malgré la fréquence vidéo
int testGemdosDriveMapping(); // GEMDOS après les partitions ACSI, routage des lecteurs
int testAcsiPartitions(); // comptage des racines DOS/Atari et des cibles ACSI
int testGemdosDirectoryEntries(); // points en sous-dossier selon masque et attributs
int testGemdosDtaReuse(); // recherches DTA indépendantes, réutilisation et erreurs
int testGemdosProcess(); // dossier/lecteur par processus, alias 8.3, Fdatime, attributs, Fforce
int testMfpUnderrunClear(); // délai matériel avant effacement UE
int testMfpStateForgery(); // save-state : source pendante sans date rejetée
int testStateRefusal();    // reprise refusée ou acceptée pendant une instruction garée
int testStateLost();       // reprise refusée et session irrécupérable : mise sous tension
int testCpuGlue();         // largeur d'accès, broches au reset, plusieurs machines, FMOVE 68881
int testFdcLiveMedia(); // sélection live et validation CHS du nouveau média
int testGemdosContent(); // état et contenu des fichiers ouverts : autre session, retour arrière, anticipation, coût
int testGemdosNames();    // noms à séparateur final ou joker, états après Fsfirst raté ou fichier en lecture seule
int testMediaWriteback(); // réécriture des images et compagnons de l'utilisateur, reprise d'état avec médias
int testTtScsiOverlay();   // calque et base des disques SCSI du TT dans l'état autonome
int testArchiveTotal();   // taille totale des disquettes d'un zip
int testFdcMountGuards(); // .dim lâche, une image un lecteur, écriture sans disque, ACSI des états
int testMidiRxPhase(); // horloge MIDI RX continue
bool testSccAutoEnables(); // qualification CTS/DCD des canaux SCC
int testMachineMfpTx(); // émission via Bus/Machine
int testMfpPulse();     // modes pulse des timers A/B, d'après la fiche
int testMidiRx(); // RDR MIDI et acquittement de l’overrun
int testMfpRxTiming(); // format et phase des caractères USART
bool testSccAsync(); // lecture RR8 dans les formats courts SCC
int testMidiSerial(); // pipeline MIDI /16 8N1
int testIkbdAciaFormat(); // break ACIA clavier
int testMachineMidi(); // callbacks MIDI à travers Bus et Machine
int testMfpSerial(); // réception USART et débordement
bool testSccRxFifo(); // FIFO matérielle de réception trois octets
int testIkbdCpuSerial(); // transit CPU→IKBD et registres TDR/TSR
int testAcsiIrqTiming(); // banc IRQ DMA ACSI dans fdc_acsi_logic.cpp
int testMachineScc(); // câblage BRG après changement de modèle
int testFdcRegisters(); // retenues d'adresse DMA et reset FIFO
int testMmuMapping(); // trou MMU STF et distinction reset chaud/froid
int testHeatMap(); // carte de chaleur : cellules, maîtres, Exec à la retraite, neutralité
int testHeatMapView(); // carte de chaleur : niveaux, réduction, palette, disposition, repère vidéo
int testPaintImage();
int testPaintModel(); // éditeur de dessin : plans, bords, remplissage, annuler, ROM et trous, cache Mega STE
int testWatchRanges(); // watchpoints de plage typés (patch Moira WatchRanges)
int testDisasmNav(); // débogueur : remontée du listing 68000/68030, vue centrée, aller-retour
int testDebuggerLogic(); // débogueur : touches au focus, position du faisceau (lecture seule)
int testBreakList(); // débogueur : liste unique des points d'arrêt, Watch, opérandes de Moira
int testDebugLaunch(); // bureau : --break/--load, dispositions personnelles
int testBeamInspect(); // inspecteur du faisceau : pixel <-> faisceau, journal sans effet sur le timing
int testDebuggerTools(); // débogueur : expressions, assembleur 68000 (aller-retour), profileur, DWARF, pas en arrière
int testOperandFlow(); // débogueur : adresse effective, branchement, cible à suivre
int testPng(); // encodeur PNG (util/Png) relu par stb_image
int testFdcSelection(); // sélection PSG et index vivant avant accès WD1772
int testMmioFidelity(); // lectures octet blitter et registre de densité disque
int testShifterPixels();   // pas rapide du modèle du Shifter
int testHd6301();          // processeur du clavier
int testMediaUi();         // titres de la bibliothèque, AVI
int testLevels();          // niveaux d'émulation et ROM connues
int testIkbdResponses(); // délais firmware des réponses IKBD
int testIkbdKeycode();   // $19 selon la ROM 6301 (anti-rebond, dixièmes de 101 ms)
int testExternalSync();     // bit 0 de FF820A : écran noir sur STE
int testTosLanguage();      // légendes du clavier contre les touches tapées, menu des langues
int testStKeyboardLayout(); // fenêtre Keyboard : dix touches de fonction, scancodes, légendes
int testIkbdSciFraming(); // ACIA→SCI : formats, erreur de trame, BREAK (ROM $FF40/$FE29)
int testMfpBreakRx();     // USART MFP : BREAK reçu en bouclage (B, fin de BREAK)
int testFdcTiming(); // attentes des registres FDC et ancrage anti-dérive
int testIkbdMonitor(); // taux d'échantillonnage joystick $17
int testIkbdMonitorMachine(); // câblage du timer dans la machine complète
int testSccStatePulse(); // états du BRG relus, TT compris
int testTtSccClock(); // /RTxCB = TCCLK, /TRxCB = BCLK (schéma TT f. 9)
int testSccTxIpEdge(); // TxIP sur le vidage du tampon, TxIE validé
int testTtAudioLevel(); // niveau du YM quand le mélange passe par le LMC1992
int testTtDmaSoundClock(); // son DMA du TT cadencé par le quartz maître
int testTtCiin(); // CIIN du 68030 : E/S jamais servies par le cache
int testTtCback(); // CBACK du 68030 : rafale de remplissage depuis la TT-RAM seule
int testFpuTiming();    // durée des instructions du MC68881/68882 : tables et exemple du manuel
int testBus030Cycles(); // cycles de bus du 68030 : port de 16 bits du Falcon, créneau de la ST-RAM du TT
int testFastRamFastPath(); // raccourci de la RAM rapide : mêmes valeurs, cycles et fautes que le chemin complet
int testFalconBlitterCpu030(); // blits HOG enchaînés par le 68030 : le CPU attend la fin du blit au premier cycle de bus
int testTtScsiDmac(); // DMAC SCSI : b et z effacés à la lecture, DMA coupé
int testTtRingIndicator(); // RI du port Modem 2 sur GPIP3 du MFP2
int testTtFpuModel(); // coprocesseur du TT : MC68882 ou MC68881 (tests/tt_fpu_model_logic.cpp)
int testSccBoardLines(); // CTS/DCD au repos, /TRxCA, IRQ3 du VME
int testNcr5380Registers(); // 5380 : BSY, RST, mode DMA, PHASE MATCH, arbitrage, parité
int testTtScsiTarget(); // cible SCSI-2 : VERIFY, START STOP UNIT, MODE SENSE, MESSAGE REJECT
int testTtMmu030(); // 68030 sous PMMU : DF effacé puis RTE, sonde VME et PTESTR
int testBlitterResetInstruction(); // RESET du 68000 coupe un blit en cours
int testFpuUnnormal(); // 68881 : opérandes « unnormal » normalisés
int testBoardWiring(); // BUSY sur TAI, RESET du clavier : câblage par modèle
int testIkbdClockRate(); // horloge IKBD en temps réel
int testIkbdResetWindow(); // IKBD : octets et touches pendant le reset
int testMfpModeChange(); // compteur vivant gardé hors du mode délai
int testDmaSoundStateBounds(); // dates du son DMA relues d'un état
int testDmaSoundMono(); // précision du repli mono et drainage après STOP
int testShifterStateGeometry(); // géométrie du save-state liée à la résolution (idx[660])
int testIkbdAutoSend(); // autosend indépendant de la fréquence vidéo
int testTouchHold();    // appuis tactiles brefs vus par l'IKBD (page web)
int testIkbdHeld();     // entrée tenue rendue à l'IKBD après une reprise ou un reset
int testMediaState();   // états autonomes : save-state + disquettes (libretro)
int testMachineReconstruct(); // une Machine reconstruite repart du même état
int testLogSink();      // puits des journaux du cœur
int testAvTracker();    // annonce de géométrie et de cadence (libretro)
int testLibretroInputEdgeCases(); // profils et réglages de manettes libretro
int testLibretroCheatsAndKeyboard(); // triches et clavier virtuel libretro

static void checkStr(const char* what, const std::string& got, const std::string& want) {
    if (got == want) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s = \"%s\"\n%54s attendu \"%s\"\n",
                what, got.c_str(), "", want.c_str());
}

static void checkHex(const char* what, unsigned got, unsigned want) {
    if (got == want) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s = $%04X (attendu $%04X)\n", what, got, want);
}

static void checkInt(const char* what, long got, long want) {
    if (got == want) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s = %ld (attendu %ld)\n", what, got, want);
}

static void checkBool(const char* what, bool got, bool want) {
    if (got == want) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s = %s (attendu %s)\n",
                what, got ? "true" : "false", want ? "true" : "false");
}

// -----------------------------------------------------------------------------
//  CRC-32 des save-states : les trois chemins (matériel ARMv8, découpage par 8,
//  octet par octet) rendent la MÊME valeur, sur toutes longueurs et tous
//  alignements — sinon les états déjà écrits deviendraient illisibles.
// -----------------------------------------------------------------------------
static void testCrc32Paths() {
    // Vecteur connu : CRC-32 IEEE de "123456789" = $CBF43926 (valeur de contrôle du
    // catalogue de Williams, « A Painless Guide to CRC Error Detection Algorithms »).
    const uint8_t check[] = {'1','2','3','4','5','6','7','8','9'};
    checkHex("crc32(\"123456789\") octet par octet", neost::crc32Bytewise(check, 9), 0xCBF43926u);
    checkHex("crc32(\"123456789\")", neost::crc32(check, 9), 0xCBF43926u);
    checkHex("crc32 de 0 octet", neost::crc32(check, 0), 0u);
    // Jusqu'à 200 Ko : au-delà de 48 Ko, crc32() matériel entrelace trois flux.
    std::vector<uint8_t> buf(200000 + 16);
    uint32_t x = 0x12345678u;
    for (auto& b : buf) { x = x * 1664525u + 1013904223u; b = uint8_t(x >> 24); }
    int bad = 0;
    for (std::size_t off = 0; off < 8; ++off)
        for (std::size_t n : {std::size_t(0), std::size_t(1), std::size_t(7), std::size_t(8),
                              std::size_t(9), std::size_t(63), std::size_t(64), std::size_t(65),
                              std::size_t(1000), std::size_t(4096), std::size_t(49151),
                              std::size_t(49152), std::size_t(49153), std::size_t(65543),
                              std::size_t(131077), std::size_t(200000)}) {
            const uint32_t ref = neost::crc32Bytewise(buf.data() + off, n);
            if (neost::crc32Sliced(buf.data() + off, n) != ref) ++bad;
            if (neost::crc32(buf.data() + off, n) != ref) ++bad;
        }
    checkInt(neost::crc32Hardware() ? "crc32 : matériel et découpage = référence"
                                    : "crc32 : découpage = référence", bad, 0);
}

// -----------------------------------------------------------------------------
//  hostpath — sémantique WINDOWS, exercée depuis n'importe quelle plateforme.
//  C'est tout l'intérêt du paramètre Style : ces cas-là n'étaient testables sur
//  aucune machine de développement, donc ne l'étaient pas.
// -----------------------------------------------------------------------------
static void testWindowsPaths() {
    const Style W = Style::Windows;
    std::printf("hostpath (style Windows)\n");

    checkBool("isAbsolute(C:\\Temp\\atari)",  hostpath::isAbsolute("C:\\Temp\\atari", W), true);
    checkBool("isAbsolute(C:/Temp/atari)",    hostpath::isAbsolute("C:/Temp/atari", W),   true);
    checkBool("isAbsolute(c:/x) minuscule",   hostpath::isAbsolute("c:/x", W),            true);
    checkBool("isAbsolute(\\\\srv\\share) UNC", hostpath::isAbsolute("\\\\srv\\share", W), true);
    checkBool("isAbsolute(//srv/share) UNC",  hostpath::isAbsolute("//srv/share", W),     true);
    checkBool("isAbsolute(hd) relatif",       hostpath::isAbsolute("hd", W),              false);
    checkBool("isAbsolute(..\\hd) relatif",   hostpath::isAbsolute("..\\hd", W),          false);
    checkBool("isAbsolute(\"\") vide",        hostpath::isAbsolute("", W),                false);

    checkStr("normalizeSeparators(a\\b\\c)", hostpath::normalizeSeparators("a\\b\\c", W), "a/b/c");

    // LE cas de l'issue #37 : le dossier déposé est absolu, il ne doit RIEN
    // recevoir du répertoire courant.
    checkStr("lexicalAbsolute(C:\\Temp\\atari)",
             hostpath::lexicalAbsolute("C:\\Temp\\atari", "C:\\Temp\\NeoST-0.5.2", W),
             "C:/Temp/atari");
    checkStr("lexicalAbsolute(UNC)",
             hostpath::lexicalAbsolute("\\\\srv\\part\\atari", "C:\\NeoST", W),
             "//srv/part/atari");
    checkStr("lexicalAbsolute(relatif → cwd)",
             hostpath::lexicalAbsolute("hd", "C:\\Temp\\NeoST", W), "C:/Temp/NeoST/hd");
    checkStr("lexicalAbsolute(..\\hd)",
             hostpath::lexicalAbsolute("..\\hd", "C:\\Temp\\NeoST", W), "C:/Temp/hd");
    checkStr("lexicalAbsolute(D:\\Jeux\\ST\\..\\HD)",
             hostpath::lexicalAbsolute("D:\\Jeux\\ST\\..\\HD", "C:\\NeoST", W), "D:/Jeux/HD");
    checkStr("lexicalAbsolute(.\\hd)",
             hostpath::lexicalAbsolute(".\\hd", "C:\\NeoST", W), "C:/NeoST/hd");

    // Remontée AU-DESSUS de la racine (chasse aux bugs du 2026-09-01). Le corps
    // d'Hatari est purement Unix : quand rfind ne trouvait plus de séparateur il
    // retombait sur « / », ce qui sous Windows désigne la racine du lecteur COURANT
    // du processus — donc un AUTRE lecteur. Les cas ci-dessus ne franchissaient
    // jamais la racine, d'où le trou.
    checkStr("lexicalAbsolute(C:\\..\\X) reste sur C:",
             hostpath::lexicalAbsolute("C:\\..\\X", "C:\\NeoST", W), "C:/X");
    checkStr("lexicalAbsolute(C:\\a\\..\\..\\X) reste sur C:",
             hostpath::lexicalAbsolute("C:\\a\\..\\..\\X", "C:\\NeoST", W), "C:/X");
    checkStr("lexicalAbsolute(UNC ..\\..) garde le partage",
             hostpath::lexicalAbsolute("\\\\srv\\part\\a\\..\\..\\X", "C:\\NeoST", W),
             "//srv/part/X");
    // Posix : le clamp EXISTANT ne bouge pas — c'est la racine « / », et y rester
    // est correct. Ces deux cas prouvent que le correctif n'a rien déplacé.
    checkStr("lexicalAbsolute(/../x) reste à la racine",
             hostpath::lexicalAbsolute("/../x", "/home/u", Style::Posix), "/x");
    checkStr("lexicalAbsolute(/a/../../x) reste à la racine",
             hostpath::lexicalAbsolute("/a/../../x", "/home/u", Style::Posix), "/x");
    // Chemin inscrit dans un état : les séparateurs mélangés de Windows désignent le même dossier.
    checkStr("statePath Windows, séparateurs mélangés",
             neost::statePath("D:/a/saves/neost\\disks\\K\\x.st", "D:\\A\\saves\\neost", true), "/neost/disks/K/x.st");
    checkStr("statePath Windows, dossier voisin",
             neost::statePath("D:/a/saves/neost2/x.st", "D:/a/saves/neost", true), "D:/a/saves/neost2/x.st");
    checkStr("statePath POSIX", neost::statePath("/s/neost/a\\b", "/s/neost", false), "/neost/a\\b");
    checkStr("statePath POSIX, casse", neost::statePath("/S/neost/a", "/s/neost", false), "/S/neost/a");

    // Racine de lecteur : « C:/ » rabattu en « C: » désignerait le dossier COURANT
    // du lecteur C, pas sa racine — piège classique de l'API Windows.
    checkStr("stripTrailingSep(C:/)",      hostpath::stripTrailingSep("C:/", W),      "C:/");
    checkStr("stripTrailingSep(C:/Temp/)", hostpath::stripTrailingSep("C:/Temp/", W), "C:/Temp");

    checkStr("join(base, relatif)", hostpath::join("C:/NeoST", "disks/a.st", W),
             "C:/NeoST/disks/a.st");
    checkStr("join(base/, relatif)", hostpath::join("C:/NeoST/", "disks/a.st", W),
             "C:/NeoST/disks/a.st");
    // Joindre une base à un chemin DÉJÀ absolu, c'est précisément le bug #37.
    checkStr("join(base, absolu) → absolu", hostpath::join("C:/NeoST", "C:\\Temp\\x", W),
             "C:/Temp/x");
}

// -----------------------------------------------------------------------------
//  hostpath — sémantique POSIX. Vérifie surtout qu'on n'a RIEN cassé en rendant
//  le module conscient de Windows : « C:/x » y est un chemin relatif ordinaire,
//  et '\' un caractère de nom parfaitement légal.
// -----------------------------------------------------------------------------
static void testPosixPaths() {
    const Style P = Style::Posix;
    std::printf("hostpath (style POSIX)\n");

    checkBool("isAbsolute(/usr/share)",        hostpath::isAbsolute("/usr/share", P), true);
    checkBool("isAbsolute(gemdos) relatif",    hostpath::isAbsolute("gemdos", P),     false);
    checkBool("isAbsolute(C:/x) = RELATIF",    hostpath::isAbsolute("C:/x", P),       false);
    checkBool("isAbsolute(\\\\srv) = RELATIF", hostpath::isAbsolute("\\\\srv", P),    false);

    // '\' est un caractère de nom légal sous Unix : le convertir corromprait le nom.
    checkStr("normalizeSeparators(a\\b) intact", hostpath::normalizeSeparators("a\\b", P), "a\\b");

    checkStr("lexicalAbsolute(absolu)",
             hostpath::lexicalAbsolute("/srv/gemdos", "/home/u/neost", P), "/srv/gemdos");
    checkStr("lexicalAbsolute(relatif → cwd)",
             hostpath::lexicalAbsolute("gemdos", "/home/u/neost", P), "/home/u/neost/gemdos");
    checkStr("lexicalAbsolute(../gemdos)",
             hostpath::lexicalAbsolute("../gemdos", "/home/u/neost", P), "/home/u/gemdos");
    checkStr("lexicalAbsolute(./gemdos)",
             hostpath::lexicalAbsolute("./gemdos", "/home/u/neost", P), "/home/u/neost/gemdos");
    checkStr("lexicalAbsolute(a/b/../c)",
             hostpath::lexicalAbsolute("/a/b/../c", "/cwd", P), "/a/c");

    checkStr("stripTrailingSep(/tmp/)", hostpath::stripTrailingSep("/tmp/", P), "/tmp");
    checkStr("stripTrailingSep(/)",     hostpath::stripTrailingSep("/", P),     "/");

    checkStr("join(base, relatif)",  hostpath::join("/opt/neost", "roms/a.img", P),
             "/opt/neost/roms/a.img");
    checkStr("join(base, absolu)",   hostpath::join("/opt/neost", "/srv/a.img", P), "/srv/a.img");
    checkStr("join(\"\", relatif)",  hostpath::join("", "roms/a.img", P), "roms/a.img");
}

static void testHostPathEdgeCases() {
    const Style P = Style::Posix, W = Style::Windows;
    checkStr("hostpath audit 1: repeated separators count as one",
             hostpath::lexicalAbsolute("/roms//../disk.st", "/tmp", P), "/disk.st");
    checkStr("hostpath audit 2: current directory without a base stays usable",
             hostpath::lexicalAbsolute(".", "", P), ".");
    checkStr("hostpath audit 3: parent without a base stays relative",
             hostpath::lexicalAbsolute("one/../../disk.st", "", P), "../disk.st");
    checkStr("hostpath audit 4: remove dot segments from the base as well",
             hostpath::lexicalAbsolute("disk.st", "/data/old/../current", P), "/data/current/disk.st");
    checkStr("hostpath audit 5: drive-relative path uses the same drive's base",
             hostpath::lexicalAbsolute("c:../disk.st", "C:\\Games\\NeoST", W), "C:/Games/disk.st");
    checkStr("hostpath audit 6: rooted Windows path uses the base drive",
             hostpath::lexicalAbsolute("\\Diskettes\\disk.st", "D:\\Games\\NeoST", W), "D:/Diskettes/disk.st");
    checkStr("hostpath audit 7: strip the slash from a one-character POSIX name",
             hostpath::stripTrailingSep("a/", P), "a");
    checkStr("hostpath audit 8: strip native Windows separators",
             hostpath::stripTrailingSep("C:\\Diskettes\\", W), "C:/Diskettes");
    checkStr("hostpath audit 9: joining with a base ending in repeated separators",
             hostpath::join("/diskettes///", "disk.st", P), "/diskettes/disk.st");
    checkStr("hostpath audit 10: joining onto a bare drive keeps drive-relative semantics",
             hostpath::join("D:", "disk.st", W), "D:disk.st");
}

// -----------------------------------------------------------------------------
//  Le module doit se comporter comme la plateforme QUAND ON NE PRÉCISE RIEN.
// -----------------------------------------------------------------------------
static void testNativeDefaults() {
    std::printf("hostpath (défauts natifs)\n");
#if defined(_WIN32)
    checkBool("natif = Windows", hostpath::kNative == Style::Windows, true);
    checkBool("isAbsolute(C:\\x) par défaut", hostpath::isAbsolute("C:\\x"), true);
#else
    checkBool("natif = POSIX", hostpath::kNative == Style::Posix, true);
    checkBool("isAbsolute(/x) par défaut",  hostpath::isAbsolute("/x"),   true);
    checkBool("isAbsolute(C:/x) par défaut", hostpath::isAbsolute("C:/x"), false);
#endif
    // currentDir() doit rendre un chemin absolu et normalisé, sinon tout chemin
    // relatif préfixé du cwd ressort en séparateurs mélangés (bug latent Windows).
    const std::string cwd = hostpath::currentDir();
    checkBool("currentDir() non vide", !cwd.empty(), true);
    checkBool("currentDir() absolu",   hostpath::isAbsolute(cwd), true);
    checkBool("currentDir() sans '\\'", cwd.find('\\') == std::string::npos, true);
    checkStr("makeAbsolute(chemin absolu) inchangé", hostpath::makeAbsolute(cwd), cwd);
}

// -----------------------------------------------------------------------------
//  Recomposition Unicode NFD → NFC des noms de fichiers (cible macOS).
//
//  macOS rend les noms de fichiers DÉCOMPOSÉS : « café » y est « cafe » + U+0301.
//  Sans recomposition, un fichier accentué du lecteur GEMDOS est INTROUVABLE depuis
//  le TOS. Le test est ici — et non dans un auto-test qui aurait besoin d'un vrai
//  volume macOS — parce que la fonction est PURE : on lui donne la forme décomposée
//  en dur, elle doit rendre la précomposée, sur n'importe quelle plateforme. C'est la
//  même discipline que `Style` pour les chemins Windows (cf. l'en-tête de HostPath.hpp) :
//  un défaut spécifique à une plateforme n'est gardé que s'il est exerçable ailleurs.
// -----------------------------------------------------------------------------
static void testPrecomposeUtf8() {
    std::printf("Unicode NFD → NFC (noms de fichiers macOS)\n");
    using neost::hostpath::precomposeUtf8;
    // « café » : la forme NFD fait 6 octets (e + U+0301 = 0xCC 0x81), la NFC 5
    // (é = U+00E9 = 0xC3 0xA9). C'est LE cas qui motive le port.
    checkStr("cafe+U+0301 → café", precomposeUtf8("cafe\xCC\x81"), "caf\xC3\xA9");
    checkStr("la chaîne raccourcit", std::to_string(precomposeUtf8("cafe\xCC\x81").size()), "5");
    // Déjà précomposé (Linux) : STRICTEMENT inchangé — le port doit être nul ailleurs.
    checkStr("café déjà NFC inchangé", precomposeUtf8("caf\xC3\xA9"), "caf\xC3\xA9");
    checkStr("ASCII pur inchangé",     precomposeUtf8("README.TXT"),    "README.TXT");
    checkStr("vide",                   precomposeUtf8(""),              "");
    // Majuscules, tréma, tilde, cédille, rond : les autres familles de la table.
    checkStr("A+U+0308 → Ä", precomposeUtf8("A\xCC\x88"), "\xC3\x84");
    checkStr("n+U+0303 → ñ", precomposeUtf8("n\xCC\x83"), "\xC3\xB1");
    checkStr("c+U+0327 → ç", precomposeUtf8("c\xCC\xA7"), "\xC3\xA7");
    checkStr("a+U+030A → å", precomposeUtf8("a\xCC\x8A"), "\xC3\xA5");
    // Plusieurs accents dans le même nom, et un accent en fin de chaîne (le cas où
    // l'accès à s[i+2] déborderait si la borne était mal écrite).
    checkStr("deux accents", precomposeUtf8("e\xCC\x81te\xCC\x81"), "\xC3\xA9t\xC3\xA9");
    checkStr("accent final", precomposeUtf8("cle\xCC\x81"), "cl\xC3\xA9");
    // Combinaison ABSENTE de la table (b + accent aigu n'existe pas en Latin-1) :
    // laissée telle quelle. Recomposer au-delà du jeu Atari n'aurait aucun sens.
    checkStr("hors table inchangé", precomposeUtf8("b\xCC\x81"), "b\xCC\x81");
    // Séquence tronquée : un octet de tête de marque combinante SANS son second
    // octet ne doit ni déborder ni être consommé.
    checkStr("marque tronquée", precomposeUtf8("e\xCC"), "e\xCC");
}

// -----------------------------------------------------------------------------
//  neost.cfg — le parseur et l'écrivain doivent se répondre CLÉ POUR CLÉ. Un
//  réglage écrit mais jamais relu (ou l'inverse) est muet : il ne casse rien au
//  démarrage, il rend juste le réglage inopérant à la session suivante. C'est
//  exactement le genre de défaut qu'aucun test d'émulation ne peut voir.
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
//  Sensibilité de la souris émulée : la règle d'accumulation.
//
//  C'est LE point qui peut rendre le réglage inutilisable. Sous 1,0, la plupart des
//  deltas mis à l'échelle valent moins d'un pas entier ; les tronquer sans reporter
//  le reste ferait perdre TOUS les petits mouvements — la souris ST ne bougerait plus
//  du tout sur un déplacement lent, c'est-à-dire exactement au moment où le réglage
//  sert. Le test vérifie donc surtout la CONSERVATION : sur une longue série, le total
//  émis doit suivre le total attendu à moins d'un pas près.
// -----------------------------------------------------------------------------
static void testMouseScale() {
    std::printf("Souris émulée — mise à l'échelle du delta hôte\n");
    using neost::mousescale::step;

    // 1,0 = comportement d'AVANT le réglage : un pas hôte, un pas ST.
    { double a = 0; checkBool("1.0x : 10 px → 10", step(10, 1.0f, a) == 10, true); }

    // 0,25 : un delta de 1 px ne franchit un pas qu'au 4ᵉ appel — mais il le franchit.
    {
        double a = 0; int emis = 0, first = -1;
        for (int i = 0; i < 8; ++i) { const int d = step(1, 0.25f, a); emis += d; if (d && first < 0) first = i; }
        checkBool("0.25x : le 1er pas tombe au 4e appel", first == 3, true);
        checkBool("0.25x : 8 px hôte → 2 pas ST",         emis == 2,  true);
    }

    // CONSERVATION sur une longue série : rien ne se perd en route.
    {
        double a = 0; int emis = 0;
        for (int i = 0; i < 1000; ++i) emis += step(3, 0.3f, a);
        checkBool("0.3x : 3000 px → ~900 pas (±1)", std::abs(emis - 900) <= 1, true);
    }

    // Le signe est préservé, et la troncature va VERS ZÉRO des deux côtés.
    {
        double a = 0; int emis = 0;
        for (int i = 0; i < 10; ++i) emis += step(-2, 0.5f, a);
        checkBool("deltas négatifs : -20 px → -10 pas", emis == -10, true);
    }

    // Accélération : au-dessus de 1, un seul pixel doit déjà donner plusieurs pas.
    { double a = 0; checkBool("3.0x : 1 px → 3", step(1, 3.0f, a) == 3, true); }

    // Bornage DÉFENSIF de la vitesse — la même règle que la relecture du neost.cfg,
    // mais appliquée ici aussi : le curseur n'est pas le seul chemin vers ce champ.
    { double a = 0; checkBool("vitesse 0 bornée (souris jamais figée)", step(100, 0.0f, a) > 0, true); }
    { double a = 0; checkBool("vitesse énorme bornée", step(100, 1e9f, a) <= 100 * 4, true); }
    // NaN : `int(NaN)` est INDÉFINI et figerait la souris pour la session entière.
    { double a = 0; const int d = step(10, std::nanf(""), a);
      checkBool("vitesse NaN → défaut, pas de NaN propagé", d == 10 && std::isfinite(a), true); }
    { double a = std::nan(""); const int d = step(10, 1.0f, a);
      checkBool("reste NaN assaini", d == 10 && std::isfinite(a), true); }
    { double a = 0.5; const int d = step(std::nan(""), 1.0f, a);
      checkBool("delta NaN ignoré, fraction conservée", d == 0 && a == 0.5, true); }
    { double a = 0; const int d = step(1e40, 4.0f, a);
      checkBool("delta fini hors plage saturé", d == (1 << 20) && a == 0, true); }
}

// -----------------------------------------------------------------------------
//  « Machine gelée » : nommer le matériel absent plutôt que de laisser deviner.
//
//  Un jeu STE-only lancé sur un profil ST lit un registre qui n'existe pas, prend une
//  bus error, et le gestionnaire du TOS 1.x recharge un A7 corrompu → double faute →
//  CPU halté. Le comportement est FIDÈLE (Hatari halte à l'identique) — mais le bandeau
//  disait seulement « check the machine profile ». Rapport du 2026-09-02 sur Stardust :
//  l'utilisateur a légitimement conclu à un bug de NeoST. Le bandeau nomme désormais la
//  puce et le profil à choisir ; ce test garde la table de correspondance.
// -----------------------------------------------------------------------------
static void testMissingHwHint() {
    std::printf("Machine gelée — diagnostic du profil manquant\n");
    MissingHw m{};
    // Le cas rapporté : $FF8900 = son DMA STE, lu sur un profil ST.
    checkBool("$FF8900 sur ST → manquant", mmioNeedsBetterMachine(0xFF8900, MachineType::St, m), true);
    checkStr ("… nommé « STE DMA sound »", m.chip ? m.chip : "", "STE DMA sound");
    checkStr ("… profil conseillé",        m.needs ? m.needs : "", "ste");
    // L'adresse arrive parfois en 32 bits non tronqués : le 68000 n'a que 24 bits.
    checkBool("$00FF8900 (24 bits) idem", mmioNeedsBetterMachine(0x00FF8900, MachineType::St, m), true);
    // Sur STE le même registre EXISTE → aucun diagnostic.
    checkBool("$FF8900 sur STE → rien",     mmioNeedsBetterMachine(0xFF8900, MachineType::Ste, m),     false);
    checkBool("$FF8900 sur MegaSTE → rien", mmioNeedsBetterMachine(0xFF8900, MachineType::MegaSte, m), false);
    // Joypads STE, Microwire : même famille.
    checkBool("$FF9200 sur ST → manquant",  mmioNeedsBetterMachine(0xFF9200, MachineType::St, m), true);
    checkBool("$FF8922 sur ST → manquant",  mmioNeedsBetterMachine(0xFF8922, MachineType::St, m), true);
    // Blitter : absent du ST NU seulement — présent sur Mega ST comme sur STE.
    checkBool("blitter $FF8A00 sur ST → manquant", mmioNeedsBetterMachine(0xFF8A00, MachineType::St, m), true);
    checkBool("blitter sur MegaST → rien", mmioNeedsBetterMachine(0xFF8A00, MachineType::MegaSt, m), false);
    checkBool("blitter sur STE → rien",    mmioNeedsBetterMachine(0xFF8A00, MachineType::Ste, m),    false);
    // SCU / SCC : Mega STE seulement.
    checkBool("SCU $FF8E00 sur STE → manquant",   mmioNeedsBetterMachine(0xFF8E00, MachineType::Ste, m),     true);
    checkBool("SCU sur MegaSTE → rien",           mmioNeedsBetterMachine(0xFF8E00, MachineType::MegaSte, m), false);
    // Une adresse RAM ordinaire ne doit JAMAIS produire de conseil : le halt a alors
    // une autre cause, et pointer le profil enverrait l'utilisateur sur une fausse piste.
    checkBool("RAM $001000 → aucun conseil",  mmioNeedsBetterMachine(0x001000, MachineType::St, m), false);
    checkBool("vidéo $FF8240 → aucun conseil", mmioNeedsBetterMachine(0xFF8240, MachineType::St, m), false);
    // Registres propres au Mega STE au-delà du SCU : cache/CPU, densité HD, FPU.
    checkBool("cache/CPU $FF8E21 sur STE → manquant", mmioNeedsBetterMachine(0xFF8E21, MachineType::Ste, m), true);
    checkStr ("… nommé « Mega STE cache/CPU control »", m.chip ? m.chip : "", "Mega STE cache/CPU control");
    checkBool("cache/CPU sur MegaSTE → rien", mmioNeedsBetterMachine(0xFF8E21, MachineType::MegaSte, m), false);
    checkBool("densité $FF860E sur ST → manquant", mmioNeedsBetterMachine(0xFF860E, MachineType::St, m), true);
    checkStr ("… profil conseillé « megaste »",   m.needs ? m.needs : "", "megaste");
    checkBool("densité sur MegaSTE → rien", mmioNeedsBetterMachine(0xFF860E, MachineType::MegaSte, m), false);
    checkBool("FPU $FFFA40 sur STE → manquant", mmioNeedsBetterMachine(0xFFFA40, MachineType::Ste, m), true);
    checkStr ("… nommé « MC68881 FPU »",       m.chip ? m.chip : "", "MC68881 FPU");
    checkBool("MFP $FFFA3F → aucun conseil", mmioNeedsBetterMachine(0xFFFA3F, MachineType::St, m), false);
}

// -----------------------------------------------------------------------------
//  Images TOS et cartouche : implantation, refus TT/Falcon, format .STC.
//  - TOS 1.06 US de 192 Ko s'annonce à $E00000 (en-tête, offset 8) : la règle « par
//    taille » le posait à $FC0000, vecteur de reset dans le vide, 68000 halté.
//  - TOS 3.0x / 4.x / 2.07 (TT, Falcon) : refusés, l'ancienne ROM reste en place.
//  - .STC = 4 octets factices + 128 Ko : refusée avant (> 128 Ko).
// -----------------------------------------------------------------------------
// Reprise du son après un underrun (core/Pacing.hpp, 2026-11-13).
static void testAudioRefill() {
    std::printf("Reprise du son après un underrun\n");
    using neost::pacing::refillThreshold;
    // 48 kHz : coussin 4080 frames (85 ms), reprise courte 960 (20 ms), coupure ≥ 2400 (50 ms).
    checkInt("avant la 1re lecture : coussin complet", refillThreshold(false, 0, 441, 4080, 960, 2400), 4080);
    checkInt("premier bloc plus grand que le coussin", refillThreshold(false, 0, 4096, 960, 960, 2400), 4096);
    checkInt("micro-décrochage (10 ms à sec) : reprise courte", refillThreshold(true, 480, 441, 4080, 960, 2400), 960);
    checkInt("vraie coupure (200 ms à sec) : coussin complet", refillThreshold(true, 9600, 441, 4080, 960, 2400), 4080);
    checkInt("jamais moins qu'un bloc backend", refillThreshold(true, 0, 2048, 4080, 960, 2400), 2048);
    float b[8] = {1, 1, 1, 1, 1, 1, 1, 1};   // 4 frames stéréo
    neost::pacing::fadeStereo(b, 4, 4, true);
    checkBool("fondu d'entrée : 0 au début, croissant, canaux égaux",
              b[0] == 0.0f && b[2] > b[0] && b[4] > b[2] && b[6] > b[4] && b[6] < 1.0f && b[1] == b[0], true);
    float c[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    neost::pacing::fadeStereo(c, 4, 2, false);
    checkBool("fondu de sortie : 2 dernières frames, décroissant, début intact",
              c[0] == 1.0f && c[2] == 1.0f && c[4] < 1.0f && c[6] < c[4] && c[6] > 0.0f, true);
}

// Modèles vendus (core/MachinePresets, barre d'outils du GUI et page web, 2026-12-09) :
// identifiants uniques et retrouvés, mémoires acceptées telles quelles par leur machine,
// chaque profil reconnu par matchMachinePreset, moniteur du Falcon nommé.
static void testMachinePresets() {
    std::printf("Modèles de la barre d'outils\n");
    std::size_t n = 0;
    const neost::MachinePreset* all = neost::machinePresets(n);
    checkBool("dix modèles et deux bureaux", n == 12, true);
    bool idsOk = true, memOk = true, matchOk = true, monOk = true, falconOk = true;
    for (std::size_t i = 0; i < n; ++i) {
        const auto& p = all[i];
        for (std::size_t j = i + 1; j < n; ++j) idsOk &= std::string(p.id) != all[j].id;
        idsOk &= neost::findMachinePreset(p.id) == &p;
        const std::size_t ram = parseRamBytes(p.mem);
        memOk &= ram != 0 && machineRamBytes(p.machine, ram) == ram;
        const auto* m = neost::matchMachinePreset(p.machine, ram, p.fastRamMiB, p.falconCpu, p.falconMhz, p.fpu);
        if (neost::isWorkstationPreset(p)) {
            matchOk &= m && std::string(m->id) == "falcon040";
        } else if (m != &p) { matchOk = false; std::printf("  %s reconnu comme %s\n", p.id, m ? m->id : "aucun"); }
        if (p.machine == MachineType::Falcon) monOk &= neost::presetFalconMonitorId(p.monitor) != nullptr;
        if (falconCpuIs040(p.falconCpu)) falconOk &= p.machine == MachineType::Falcon && p.emuTosOnly;
    }
    checkBool("identifiants uniques et retrouvés", idsOk, true);
    checkBool("ST-RAM acceptée telle quelle par chaque machine", memOk, true);
    checkBool("chaque modèle reconnu par matchMachinePreset", matchOk, true);
    checkBool("moniteur nommé pour les Falcon", monOk, true);
    checkBool("68040 : Falcon seulement, EmuTOS seulement", falconOk, true);
    checkBool("Falcon030 de 14 Mo sans RAM rapide : réglage à la main",
              neost::matchMachinePreset(MachineType::Falcon, 14u << 20, 0, FalconCpu::Mc68030, 16, false) == nullptr, true);
    checkBool("Falcon030 de 4 Mo avec FPU : réglage à la main (support vide à la livraison)",
              neost::matchMachinePreset(MachineType::Falcon, 4u << 20, 0, FalconCpu::Mc68030, 16, true) == nullptr, true);
    const auto* tt = neost::findMachinePreset("tt");
    checkBool("TT030 : 68882 de série", tt && tt->fpu && std::string(tt->fpuModel) == "68882", true);
    checkBool("identifiant inconnu", neost::findMachinePreset("amiga") == nullptr, true);

    // TOS d'un modèle : le TOS d'Atari d'origine (version préférée, pays de la ROM
    // courante), à défaut l'EmuTOS de la taille du modèle. Inventaire calqué sur roms/.
    using neost::TosInfo;
    auto T = [](uint16_t ver, bool emu, int country, bool ntsc, std::size_t kb) {
        TosInfo t; t.ver = ver; t.emuTos = emu; t.country = country; t.ntsc = ntsc;
        t.size = kb * 1024u; return t;
    };
    const std::vector<TosInfo> roms = {
        T(0x0104, true, 2, false, 192),  T(0x0104, true, 0, true, 192),    // 0-1 etos192 fr/us
        T(0x0206, true, 2, false, 256),  T(0x0206, true, 0, true, 256),    // 2-3 etos256 fr/us
        T(0x0206, true, 2, false, 512),  T(0x0206, true, 0, true, 512),    // 4-5 etos512 fr/us
        T(0x0100, false, 2, false, 192), T(0x0102, false, 2, false, 192),  // 6-7 tos100fr tos102fr
        T(0x0104, false, 1, false, 192), T(0x0104, false, 2, false, 192),  // 8-9 tos104 de/fr
        T(0x0104, false, 0, true, 192),  T(0x0106, false, 2, false, 256),  // 10-11 tos104us tos106fr
        T(0x0162, false, 2, false, 256), T(0x0162, false, 0, true, 256),   // 12-13 tos162 fr/us
        T(0x0205, false, 2, false, 256), T(0x0206, false, 2, false, 256),  // 14-15 tos205fr tos206fr
        T(0x0306, false, 1, false, 512), T(0x0306, false, 3, false, 512),  // 16-17 tos306 de/uk
        T(0x0400, false, 127, false, 512), T(0x0402, false, 127, false, 512), // 18-19 tos400 tos402
        T(0x0404, false, 127, false, 512),                                   // 20 tos404
    };
    const TosInfo etosFr = roms[0], etosUs = roms[1];
    auto pick = [&](const char* id, const TosInfo* cur, const std::vector<TosInfo>& c) {
        return neost::pickTosForPreset(*neost::findMachinePreset(id), cur, c);
    };
    checkInt("520 ST sous EmuTOS FR : TOS 1.04 FR", pick("520st", &etosFr, roms), 9);
    checkInt("1040 ST sous EmuTOS US : TOS 1.04 US", pick("1040st", &etosUs, roms), 10);
    checkInt("Mega ST : TOS 1.04 (pas 1.02 ni 1.00)", pick("megast", &etosFr, roms), 9);
    checkInt("1040 STE : TOS 1.62 FR (pas 1.06 ni 2.06)", pick("1040ste", &etosFr, roms), 12);
    checkInt("Mega STE : TOS 2.06 (pas 2.05)", pick("megaste", &etosFr, roms), 15);
    checkInt("TT030 sous EmuTOS FR : TOS 3.06 (DE avant UK, ordre des fichiers)", pick("tt", &etosFr, roms), 16);
    checkInt("Falcon 030 : TOS 4.04 (pas 4.00)", pick("falcon", &etosFr, roms), 20);
    checkInt("DFB1 : EmuTOS 512 Ko installe son Alt-RAM", pick("dfb1", &etosFr, roms), 4);
    checkInt("Falcon 040 : EmuTOS 512 Ko seulement", pick("falcon040", &etosFr, roms), 4);
    const std::vector<TosInfo> onlyEmu = { roms[0], roms[1], roms[2], roms[3], roms[4], roms[5] };
    checkInt("520 ST sans TOS Atari : EmuTOS 192 Ko US (pays de la ROM courante)", pick("520st", &etosUs, onlyEmu), 1);
    checkInt("Mega STE sans TOS Atari : EmuTOS 256 Ko (pas 512)", pick("megaste", &etosFr, onlyEmu), 2);
    checkInt("TT030 sans TOS Atari : EmuTOS 512 Ko", pick("tt", &etosFr, onlyEmu), 4);
    const std::vector<TosInfo> noFit = { roms[0], roms[6] };
    checkInt("Falcon sans TOS 4 ni EmuTOS 512 Ko : aucun", pick("falcon", &etosFr, noFit), -1);
}

// TOS assorti à la machine choisie (core/TosChoice, page Machine du GUI, 2026-11-13).
static void testTosChoice() {
    std::printf("Choix du TOS assorti à la machine\n");
    using neost::TosInfo;
    auto T = [](uint16_t ver, bool emu, int country, bool ntsc, std::size_t kb) {
        TosInfo t; t.ver = ver; t.emuTos = emu; t.country = country; t.ntsc = ntsc;
        t.size = kb * 1024u; return t;
    };
    // Relevé de roms/ (pays : 0 US, 1 DE, 2 FR, 3 UK).
    const std::vector<TosInfo> c = {
        T(0x0104, true,  2, false, 192),   // 0 etos192fr
        T(0x0104, true,  0, true,  192),   // 1 etos192us
        T(0x0206, true,  2, false, 256),   // 2 etos256fr
        T(0x0206, true,  0, true,  256),   // 3 etos256us
        T(0x0102, false, 3, false, 192),   // 4 tos102uk
        T(0x0104, false, 3, false, 192),   // 5 tos104uk
        T(0x0106, false, 3, false, 256),   // 6 tos106uk
        T(0x0162, false, 3, false, 256),   // 7 tos162uk
        T(0x0162, false, 2, false, 256),   // 8 tos162fr
        T(0x0206, false, 3, false, 256),   // 9 tos206uk
        T(0x0306, false, 3, false, 512),   // 10 tos306uk (TT)
        T(0x0404, false, 3, false, 512),   // 11 tos404 (Falcon)
    };
    const TosInfo tos102uk = c[4], etos192fr = c[0], tos162uk = c[7];
    checkBool("TOS 1.02 fait tourner un ST", neost::tosRunsMachine(tos102uk, MachineType::St), true);
    checkBool("TOS 1.02 ne fait pas tourner un STE", neost::tosRunsMachine(tos102uk, MachineType::Ste), false);
    checkBool("TOS 1.62 ne fait pas tourner un Mega STE", neost::tosRunsMachine(tos162uk, MachineType::MegaSte), false);
    checkBool("EmuTOS 256 ne fait pas tourner un ST", neost::tosRunsMachine(c[2], MachineType::St), false);
    checkBool("TOS 3.06 (TT) exclu", neost::tosRunsMachine(c[10], MachineType::Ste), false);
    checkInt("tos102uk → STE : tos162uk (famille, pays, TOS d'origine)",
             neost::pickTosForMachine(MachineType::Ste, &tos102uk, c), 7);
    checkInt("tos102uk → Mega STE : tos206uk",
             neost::pickTosForMachine(MachineType::MegaSte, &tos102uk, c), 9);
    checkInt("tos162uk → ST : tos104uk",
             neost::pickTosForMachine(MachineType::St, &tos162uk, c), 5);
    checkInt("etos192fr → STE : etos256fr (EmuTOS reste EmuTOS)",
             neost::pickTosForMachine(MachineType::Ste, &etos192fr, c), 2);
    const TosInfo tos102de = T(0x0102, false, 1, false, 192);
    checkInt("tos102de, pas de 1.62 DE → STE : PAL d'abord (tos162fr ou uk, pas us)",
             neost::pickTosForMachine(MachineType::Ste, &tos102de, c) == 7
             || neost::pickTosForMachine(MachineType::Ste, &tos102de, c) == 8, 1);
    const std::vector<TosInfo> onlyEmu = { c[0], c[1], c[2], c[3] };
    checkInt("tos102uk → STE sans TOS Atari : etos256fr (PAL)",
             neost::pickTosForMachine(MachineType::Ste, &tos102uk, onlyEmu), 2);
    const std::vector<TosInfo> onlySt = { c[4], c[5] };
    checkInt("aucun TOS STE → -1", neost::pickTosForMachine(MachineType::Ste, &tos102uk, onlySt), -1);
    // EmuTOS 512 Ko (roms/etos512us/fr, embarqués dans les paquets depuis le 2026-12-04) : le
    // choix automatique de la page Machine le prend pour le TT et le Falcon quand on part
    // d'un EmuTOS, et garde le pays ; un TOS Atari de départ garde la famille Atari.
    std::vector<TosInfo> with512 = c;
    with512.push_back(T(0x0206, true, 0, true, 512));    // 12 etos512us
    with512.push_back(T(0x0206, true, 2, false, 512));   // 13 etos512fr
    checkInt("etos192fr → TT : etos512fr", neost::pickTosForMachine(MachineType::Tt, &etos192fr, with512), 13);
    checkInt("etos192us → Falcon : etos512us",
             neost::pickTosForMachine(MachineType::Falcon, &with512[1], with512), 12);
    checkInt("tos102uk → TT : tos306uk (famille Atari)",
             neost::pickTosForMachine(MachineType::Tt, &tos102uk, with512), 10);
    checkInt("etos192fr → STE : etos256fr, pas le 512",
             neost::pickTosForMachine(MachineType::Ste, &etos192fr, with512), 2);
    const std::vector<TosInfo> only512 = { with512[12], with512[13] };
    checkInt("TT sans TOS 3.06, depuis tos102uk : un EmuTOS 512 plutôt que rien",
             neost::pickTosForMachine(MachineType::Tt, &tos102uk, only512) >= 0, 1);
    // Inverse (page ROM) : le modèle suit la ROM choisie.
    checkBool("STE + tos102uk → ST", neost::pickMachineForTos(MachineType::Ste, tos102uk) == MachineType::St, true);
    checkBool("Mega STE + tos102uk → Mega ST", neost::pickMachineForTos(MachineType::MegaSte, tos102uk) == MachineType::MegaSt, true);
    checkBool("ST + tos162uk → STE", neost::pickMachineForTos(MachineType::St, tos162uk) == MachineType::Ste, true);
    checkBool("Mega STE + tos162uk → STE", neost::pickMachineForTos(MachineType::MegaSte, tos162uk) == MachineType::Ste, true);
    checkBool("Mega ST + tos206uk → Mega STE", neost::pickMachineForTos(MachineType::MegaSt, c[9]) == MachineType::MegaSte, true);
    checkBool("STE + tos206uk → STE (convient)", neost::pickMachineForTos(MachineType::Ste, c[9]) == MachineType::Ste, true);
    checkBool("TOS 4.04 sélectionne le Falcon", neost::pickMachineForTos(MachineType::Ste, c[11]) == MachineType::Falcon, true);
    checkBool("TOS 3.06 incompatible avec le Falcon", neost::tosRunsMachine(c[10], MachineType::Falcon), false);
    checkBool("Choix de la ROM TOS 3.06 → TT", neost::pickMachineForTos(MachineType::Ste, c[10]) == MachineType::Tt, true);
    checkBool("TOS 3.06 sur TT", neost::tosRunsMachine(c[10], MachineType::Tt), true);
    checkBool("TOS 2.06 sur TT", neost::tosRunsMachine(c[9], MachineType::Tt), false);
}

// Image FAT12 720 Ko synthétique (BPB d'un 2 faces 9 secteurs, comme tools/make_floppy.py)
// pour les règles de io/FloppyCatalog : quel programme lancer d'une disquette.
namespace {
struct FatImage {
    std::vector<uint8_t> img = std::vector<uint8_t>(1440 * 512, 0);
    static constexpr int kRoot = (1 + 2 * 3) * 512, kData = kRoot + 7 * 512;
    int slot = 0, next = 2;
    FatImage() {
        auto le = [&](int off, int v) { img[off] = uint8_t(v); img[off + 1] = uint8_t(v >> 8); };
        img[0] = 0x60; img[1] = 0x1C;
        le(0x0B, 512); img[0x0D] = 2; le(0x0E, 1); img[0x10] = 2; le(0x11, 112);
        le(0x13, 1440); img[0x15] = 0xF9; le(0x16, 3); le(0x18, 9); le(0x1A, 2);
        fat(0, 0xFF9); fat(1, 0xFFF);
    }
    void fat(int idx, int val) {
        for (int base : {512, 512 + 3 * 512}) {
            const int off = base + idx * 3 / 2;
            if (idx & 1) { img[off] = uint8_t((img[off] & 0x0F) | ((val << 4) & 0xF0)); img[off + 1] = uint8_t(val >> 4); }
            else { img[off] = uint8_t(val); img[off + 1] = uint8_t((img[off + 1] & 0xF0) | ((val >> 8) & 0x0F)); }
        }
    }
    static void entry(uint8_t* e, const char* name, const char* ext, uint8_t attr, int cluster) {
        std::memset(e, ' ', 11);
        std::memcpy(e, name, std::strlen(name));
        std::memcpy(e + 8, ext, std::strlen(ext));
        e[11] = attr; e[26] = uint8_t(cluster); e[27] = uint8_t(cluster >> 8);
    }
    void file(const char* name, const char* ext) {
        const int c = next++;
        fat(c, 0xFFF);
        entry(img.data() + kRoot + 32 * slot++, name, ext, 0x20, c);
    }
    void text(const char* name, const char* ext, const std::string& body) {   // fichier d'un cluster
        file(name, ext);
        uint8_t* e = img.data() + kRoot + 32 * (slot - 1);
        e[28] = uint8_t(body.size()); e[29] = uint8_t(body.size() >> 8);
        std::memcpy(img.data() + kData + (next - 1 - 2) * 2 * 512, body.data(), body.size());
    }
    void autoFolder(const char* prg) { folder("AUTO", prg); }   // \AUTO avec un programme
    void folder(const char* name, const char* prg, const char* ext = "PRG") {   // dossier avec un fichier
        const int c = next++;
        fat(c, 0xFFF);
        entry(img.data() + kRoot + 32 * slot++, name, "", 0x10, c);
        uint8_t* d = img.data() + kData + (c - 2) * 2 * 512;
        entry(d, ".", "", 0x10, c);
        entry(d + 32, "..", "", 0x10, 0);
        entry(d + 64, prg, ext, 0x20, next++);
    }
    std::string netDriver() const {
        neost::FloppyCatalog cat;
        return catalog(cat) ? neost::etherNecDriverOnFloppy(cat) : "<no catalogue>";
    }
    void bootable() {   // somme des 256 mots big-endian = $1234
        uint16_t sum = 0;
        for (int i = 0; i < 510; i += 2) sum = uint16_t(sum + ((img[i] << 8) | img[i + 1]));
        const uint16_t w = uint16_t(0x1234 - sum);
        img[510] = uint8_t(w >> 8); img[511] = uint8_t(w);
    }
    bool catalog(neost::FloppyCatalog& cat, int unreadable = -1) const {
        const auto rd = [this, unreadable](int lsn, uint8_t* out) {
            if (lsn == unreadable) return false;
            if (std::size_t(lsn + 1) * 512 > img.size()) return false;
            std::memcpy(out, img.data() + std::size_t(lsn) * 512, 512);
            return true;
        };
        return neost::readFloppyCatalog(rd, cat);
    }
    std::string pick(const std::string& hint = std::string()) const {
        neost::FloppyCatalog cat;
        if (!catalog(cat)) return "<no catalogue>";
        return neost::pickAutoStartProgram(cat, hint);
    }
};
}  // namespace

// Archives produites par le zipfile et le gzip de Python (stocké, deflate, FNAME) : ce
// que les collections ST font circuler. Le membre « ../evil.st » est un zip-slip.
namespace {
static const uint8_t kTestZip[] = {
    0x50, 0x4B, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00, 0x86, 0xA6,
    0x10, 0x36, 0x05, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x47, 0x41,
    0x4D, 0x45, 0x2F, 0x52, 0x45, 0x41, 0x44, 0x4D, 0x45, 0x2E, 0x54, 0x58, 0x54, 0x68, 0x65, 0x6C,
    0x6C, 0x6F, 0x50, 0x4B, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x93, 0x75, 0x79, 0x5D,
    0x11, 0x59, 0xC2, 0x7D, 0x0F, 0x00, 0x00, 0x00, 0xE8, 0x03, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00,
    0x47, 0x41, 0x4D, 0x45, 0x2F, 0x44, 0x49, 0x53, 0x4B, 0x2E, 0x53, 0x54, 0xF3, 0x4B, 0xCD, 0x0F,
    0x0E, 0xF1, 0x1B, 0x25, 0x46, 0x89, 0x51, 0x62, 0x38, 0x13, 0x00, 0x50, 0x4B, 0x03, 0x04, 0x14,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x93, 0x75, 0x79, 0x5D, 0x83, 0x16, 0xDC, 0x8C, 0x01, 0x00, 0x00,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x2E, 0x2E, 0x2F, 0x65, 0x76, 0x69, 0x6C,
    0x2E, 0x73, 0x74, 0x78, 0x50, 0x4B, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x21, 0x00, 0x86, 0xA6, 0x10, 0x36, 0x05, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,
    0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x47, 0x41, 0x4D, 0x45, 0x2F, 0x52, 0x45, 0x41, 0x44, 0x4D, 0x45, 0x2E, 0x54, 0x58,
    0x54, 0x50, 0x4B, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x93, 0x75, 0x79,
    0x5D, 0x11, 0x59, 0xC2, 0x7D, 0x0F, 0x00, 0x00, 0x00, 0xE8, 0x03, 0x00, 0x00, 0x0C, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x32, 0x00, 0x00, 0x00, 0x47,
    0x41, 0x4D, 0x45, 0x2F, 0x44, 0x49, 0x53, 0x4B, 0x2E, 0x53, 0x54, 0x50, 0x4B, 0x01, 0x02, 0x14,
    0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x93, 0x75, 0x79, 0x5D, 0x83, 0x16, 0xDC, 0x8C, 0x01,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x80, 0x01, 0x6B, 0x00, 0x00, 0x00, 0x2E, 0x2E, 0x2F, 0x65, 0x76, 0x69, 0x6C,
    0x2E, 0x73, 0x74, 0x50, 0x4B, 0x05, 0x06, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x03, 0x00, 0xAF,
    0x00, 0x00, 0x00, 0x94, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t kTestGz[] = {
    0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0xFF, 0x73, 0x0C, 0x71, 0x0C, 0xF2, 0x54,
    0x08, 0x0E, 0x51, 0x70, 0x1C, 0x65, 0x8C, 0x32, 0x46, 0x19, 0x03, 0xC1, 0x00, 0x00, 0x4A, 0x46,
    0xA0, 0x2B, 0x84, 0x03, 0x00, 0x00,
};
static const uint8_t kTestGzNamed[] = {
    0x1F, 0x8B, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00, 0x02, 0xFF, 0x67, 0x61, 0x6D, 0x65, 0x2E, 0x73,
    0x74, 0x00, 0x33, 0x30, 0x34, 0x32, 0x36, 0x31, 0x35, 0x33, 0xB7, 0xB0, 0x34, 0x18, 0x65, 0x8D,
    0x10, 0x16, 0x00, 0xB0, 0xB7, 0x8A, 0x58, 0xF4, 0x01, 0x00, 0x00,
};
// Deux .7z écrits par bsdtar 3.5 (libarchive, macOS), `--format 7zip
// --options 7zip:compression=lzma2|ppmd` : GAME/README.TXT (« hello »), GAME/GAME.ST
// (« NeoST » × 200), GAME/EMPTY/ et GAME/, en un bloc solide.
static const uint8_t kTest7zLzma2[] = {
    0x37, 0x7A, 0xBC, 0xAF, 0x27, 0x1C, 0x00, 0x03, 0xE2, 0x1F, 0x8F, 0x2E, 0xBE, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x56, 0x50, 0x62, 0xC2,
    0xE0, 0x03, 0xEC, 0x00, 0x16, 0x5D, 0x00, 0x34, 0x19, 0x49, 0xEE, 0x8E, 0x02, 0xA7, 0xBC, 0xF1,
    0xDB, 0xC6, 0x72, 0x85, 0xC0, 0x54, 0x1D, 0xEE, 0xE6, 0xD2, 0x21, 0xD7, 0x00, 0x00, 0xE0, 0x01,
    0x09, 0x00, 0x98, 0x5D, 0x00, 0x00, 0x81, 0x33, 0x07, 0xAE, 0x0F, 0xCF, 0xEB, 0x30, 0x14, 0x0F,
    0xEB, 0xEA, 0x9C, 0xBF, 0x0C, 0xDD, 0x7B, 0x2D, 0x2A, 0x8C, 0xC9, 0x00, 0xF7, 0x44, 0x7B, 0xAF,
    0x99, 0xFC, 0x89, 0xD0, 0xCF, 0xB1, 0x06, 0x4B, 0x60, 0x7C, 0xAB, 0x10, 0x38, 0x8A, 0x9E, 0x53,
    0x82, 0x05, 0xC1, 0x85, 0x96, 0x81, 0xDB, 0x16, 0x33, 0xF5, 0x26, 0x6D, 0xD3, 0x9E, 0xC9, 0xAD,
    0x66, 0x27, 0x56, 0x95, 0x44, 0xEA, 0x45, 0xB9, 0xB5, 0x90, 0x2B, 0x4D, 0x84, 0xD4, 0x7F, 0x55,
    0xE9, 0x2D, 0x82, 0x2D, 0x83, 0x69, 0x7B, 0xF7, 0x2C, 0x07, 0xF0, 0xF8, 0x65, 0x19, 0x66, 0x37,
    0x6B, 0x5E, 0xEE, 0x58, 0xDE, 0xB0, 0x8C, 0x63, 0x9A, 0x45, 0xD3, 0x06, 0x53, 0x3E, 0xCB, 0x85,
    0x79, 0x6B, 0x21, 0x6B, 0x83, 0xA4, 0x74, 0x80, 0xEE, 0x08, 0x3A, 0x81, 0x07, 0x4C, 0x7D, 0x7F,
    0x31, 0x2F, 0xE2, 0xC9, 0xD0, 0x5C, 0x96, 0x69, 0x05, 0xBF, 0x64, 0x99, 0xF2, 0xA2, 0x4B, 0x4B,
    0x1E, 0xE8, 0xD8, 0xC2, 0xA6, 0xFB, 0x26, 0x1E, 0x28, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x17, 0x06,
    0x1E, 0x01, 0x09, 0x80, 0xA0, 0x00, 0x07, 0x0B, 0x01, 0x00, 0x01, 0x21, 0x21, 0x01, 0x16, 0x0C,
    0x81, 0x0A, 0x0A, 0x01, 0x39, 0x4D, 0xD9, 0x29, 0x00, 0x00,
};
static const uint8_t kTest7zPpmd[] = {
    0x37, 0x7A, 0xBC, 0xAF, 0x27, 0x1C, 0x00, 0x03, 0xA7, 0xDC, 0x9D, 0xB8, 0xB8, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0xAC, 0x8D, 0xAB,
    0x00, 0x67, 0xFB, 0x83, 0x7D, 0x70, 0x6E, 0x44, 0x1A, 0x4A, 0x2D, 0x15, 0xEB, 0xD8, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x81, 0x33, 0x07, 0xAE, 0x0F, 0xCF, 0x04, 0x71, 0x8C, 0x07, 0xC8, 0x43, 0x80,
    0x83, 0x82, 0xE2, 0xBC, 0x2C, 0x84, 0x24, 0xBA, 0x4A, 0x98, 0xB9, 0xAD, 0xEE, 0x80, 0x64, 0xDF,
    0x55, 0x7D, 0x5A, 0x06, 0xDE, 0x50, 0x3C, 0x8F, 0x37, 0xAB, 0x01, 0xFB, 0xFD, 0x43, 0x68, 0x99,
    0x1F, 0xB8, 0xE1, 0x59, 0xBA, 0xBD, 0xC3, 0xB6, 0xBF, 0xF6, 0x23, 0x1B, 0xB9, 0xA7, 0x54, 0x1F,
    0x6C, 0x72, 0x75, 0xBE, 0xC1, 0x55, 0xFC, 0x5B, 0x85, 0x82, 0xCF, 0xCE, 0x8A, 0xA6, 0xAF, 0xAA,
    0xF9, 0xE9, 0x6A, 0x78, 0x9D, 0x92, 0xAD, 0xB6, 0x03, 0x73, 0x41, 0x98, 0x26, 0x8E, 0xBE, 0x29,
    0x96, 0xBA, 0x15, 0x29, 0x50, 0xF1, 0x15, 0x2B, 0x8D, 0x89, 0xDC, 0xCD, 0xA8, 0xF4, 0x3A, 0x96,
    0x69, 0x77, 0x97, 0x21, 0x5D, 0x3E, 0x3F, 0x4B, 0x7E, 0x24, 0xCD, 0x0D, 0xFA, 0xE5, 0x58, 0x56,
    0x23, 0x55, 0xC5, 0xAB, 0xD3, 0x41, 0xF4, 0x9C, 0x8E, 0xB8, 0x45, 0x8F, 0x62, 0xBE, 0x11, 0xC5,
    0x61, 0x1B, 0xEA, 0x7D, 0x7D, 0xDD, 0x6B, 0x3B, 0x15, 0xF6, 0xA4, 0xF0, 0x9D, 0x31, 0x53, 0x76,
    0x66, 0x13, 0xFF, 0xFF, 0x52, 0x98, 0x00, 0x00, 0x17, 0x06, 0x11, 0x01, 0x09, 0x80, 0xA7, 0x00,
    0x07, 0x0B, 0x01, 0x00, 0x01, 0x23, 0x03, 0x01, 0x01, 0x05, 0x5D, 0x00, 0x00, 0x80, 0x00, 0x0C,
    0x81, 0x10, 0x0A, 0x01, 0xC0, 0x4A, 0x0A, 0x3B, 0x00, 0x00,
};
}  // namespace

static void testArchives() {
    std::printf("Archives .zip, .7z et .gz (util/Archive)\n");
    namespace ar = neost::archive;
    const std::vector<uint8_t> zip(kTestZip, kTestZip + sizeof kTestZip);
    std::vector<ar::ZipMember> ms;
    checkBool("zip reconnu", ar::isZip(zip), true);
    checkBool("zip listé", ar::listZip(zip, ms), true);
    checkInt("trois membres", long(ms.size()), 3);
    std::vector<uint8_t> out;
    if (ms.size() == 3) {
        checkStr("membre 1", ms[0].name, "GAME/README.TXT");
        checkBool("date du membre lue au répertoire central", ms[0].dosDate != 0, true);
        checkBool("membre stocké extrait", ar::extractZip(zip, ms[0], out) && out.size() == 5
                  && std::memcmp(out.data(), "hello", 5) == 0, true);
        checkBool("membre deflate extrait (CRC vérifié)", ar::extractZip(zip, ms[1], out) && out.size() == 1000
                  && std::memcmp(out.data(), "NeoSTNeoST", 10) == 0, true);
        checkStr("zip-slip refusé", ar::safeMemberPath(ms[2].name), "");
        std::vector<uint8_t> bad = zip;
        bad[ms[0].localHeader + 30 + ms[0].name.size()] ^= 0x01;   // un octet du membre stocké
        checkBool("CRC faux détecté", ar::extractZip(bad, ms[0], out), false);
    }
    checkStr("chemin sûr", ar::safeMemberPath("GAME\\DATA/./LEVEL.DAT"), "GAME/DATA/LEVEL.DAT");
    checkStr("chemin absolu refusé", ar::safeMemberPath("/etc/passwd"), "");
    checkStr("lecteur refusé", ar::safeMemberPath("C:\\AUTO\\X.PRG"), "");
    const std::vector<uint8_t> gz(kTestGz, kTestGz + sizeof kTestGz);
    std::string name;
    checkBool("gzip décompressé", ar::gunzip(gz, out, &name) && out.size() == 900
              && std::memcmp(out.data(), "ATARI ST ", 9) == 0, true);
    const std::vector<uint8_t> gzn(kTestGzNamed, kTestGzNamed + sizeof kTestGzNamed);
    checkBool("gzip à nom décompressé", ar::gunzip(gzn, out, &name) && out.size() == 500, true);
    checkStr("nom d'origine du gzip", name, "game.st");
    checkBool("pas un zip", ar::isZip(gz), false);

    // 7z (SDK LZMA) : LZMA2 et PPMd, membres, dossiers, CRC, un même lecteur pour le zip.
    for (const auto& fx : {std::vector<uint8_t>(kTest7zLzma2, kTest7zLzma2 + sizeof kTest7zLzma2),
                           std::vector<uint8_t>(kTest7zPpmd, kTest7zPpmd + sizeof kTest7zPpmd)}) {
        checkBool("7z reconnu", ar::is7z(fx) && !ar::isZip(fx), true);
        ar::Reader r;
        checkBool("7z ouvert", r.open(fx), true);
        int files = 0, dirs = 0;
        bool readme = false, st = false;
        for (std::size_t i = 0; i < r.members().size(); ++i) {
            const auto& m = r.members()[i];
            if (m.directory) { ++dirs; continue; }
            ++files;
            std::vector<uint8_t> o;
            if (!r.extract(i, o)) continue;
            if (m.name == "GAME/README.TXT") readme = o.size() == 5 && std::memcmp(o.data(), "hello", 5) == 0;
            if (m.name == "GAME/GAME.ST") st = o.size() == 1000 && m.size == 1000 && std::memcmp(o.data() + 995, "NeoST", 5) == 0;
        }
        checkInt("7z : deux fichiers", files, 2);
        checkInt("7z : deux dossiers", dirs, 2);
        checkBool("7z : README extrait", readme, true);
        checkBool("7z : disquette extraite (bloc solide)", st, true);
        std::vector<uint8_t> bad = fx;
        bad[40] ^= 0x01;                                 // un octet du flux compressé
        ar::Reader rb;
        bool caught = !rb.open(bad);
        for (std::size_t i = 0; !caught && i < rb.members().size(); ++i) {
            std::vector<uint8_t> o;
            if (!rb.members()[i].directory && !rb.extract(i, o)) caught = true;
        }
        checkBool("7z abîmé refusé", caught, true);
    }
    ar::Reader rz;
    checkBool("lecteur commun : zip", rz.open(zip) && rz.members().size() == 3, true);
    checkBool("lecteur commun : membre deflate", rz.extract(1, out) && out.size() == 1000, true);
    ar::Reader rn;
    checkBool("ni zip ni 7z refusé", rn.open(gz), false);
}

// Disquettes d'archive extraites une fois (util/ArchiveDisks, GUI et borne) : seules les
// images, triées, jamais réécrites — ce que le jeu y a écrit survit à la réouverture.
static void testArchiveDisks() {
    std::printf("Disquettes d'archive extraites (util/ArchiveDisks)\n");
    namespace ar = neost::archive;
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path base = neost::testtmp::root() / "neost-selftest-archdisks";
    fs::remove_all(base, ec);
    fs::create_directories(base / "src", ec);
    auto put = [&](const char* name, const uint8_t* p, std::size_t n) {
        const fs::path f = base / "src" / name;
        std::ofstream(f, std::ios::binary).write(reinterpret_cast<const char*>(p), std::streamsize(n));
        return f.string();
    };
    auto slurp = [](const std::string& f) {
        std::ifstream i(f, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(i), std::istreambuf_iterator<char>());
    };
    const std::string cache = (base / "cache").string();

    checkBool("nom : .zip", ar::isFloppyArchiveName("Games/Xenon (1988).ZIP"), true);
    checkBool("nom : .7z", ar::isFloppyArchiveName("x.7z"), true);
    checkBool("nom : .st.gz", ar::isFloppyArchiveName("demo.st.gz"), true);
    checkBool("nom : .tar.gz écarté de la ludothèque", ar::isFloppyArchiveName("src.tar.gz"), false);
    checkBool("archive : .tar.gz quand même ouvrable", ar::isArchiveName("src.tar.gz"), true);
    checkBool("archive : .st n'en est pas une", ar::isArchiveName("x.st"), false);

    // 7z : la seule image, sous son sous-dossier ; le README n'est pas extrait.
    const std::string z7 = put("Game.7z", kTest7zLzma2, sizeof kTest7zLzma2);
    checkStr("avant extraction : pas de copie", ar::cachedUnpackDir(z7, cache), "");
    std::vector<std::string> disks;
    std::string err;
    checkBool("7z : disquette extraite", ar::unpackFloppies(z7, cache, disks, &err) && disks.size() == 1, true);
    const std::string dir7 = ar::cachedUnpackDir(z7, cache);
    if (disks.size() == 1) {
        checkStr("7z : chemin gardé", fs::path(disks[0]).lexically_relative(dir7).generic_string(), "GAME/GAME.ST");
        checkBool("7z : contenu", slurp(disks[0]).size() == 1000, true);
        checkBool("7z : README laissé dans l'archive", fs::exists(fs::path(dir7) / "GAME/README.TXT"), false);
        std::ofstream(disks[0], std::ios::binary) << "SAVED";       // le jeu a écrit sa disquette
        std::vector<std::string> again;
        ar::unpackFloppies(z7, cache, again);
        checkStr("7z : écriture du jeu gardée à la réouverture", slurp(disks[0]), "SAVED");
        checkBool("déjà extraites : relues sans l'archive", ar::unpackedFloppies(dir7) == disks, true);
        // Sur un volume partagé, macOS peut ajouter un compagnon AppleDouble après l'extraction.
        const fs::path game = fs::path(dir7) / "GAME";
        std::ofstream(game / "._GAME.ST") << "AppleDouble";
        fs::create_directories(game / "__MACOSX", ec);
        std::ofstream(game / "__MACOSX" / "GAME.ST") << "metadata";
        checkBool("cache : seule la disquette apparaît parmi les fichiers macOS",
                  ar::unpackedFloppies(dir7) == disks, true);
    }
    // zip : le zip-slip « ../evil.st » est écarté, rien n'est écrit hors du dossier.
    const std::string zip = put("Disk.zip", kTestZip, sizeof kTestZip);
    checkBool("zip : une disquette (zip-slip écarté)", ar::unpackFloppies(zip, cache, disks) && disks.size() == 1
              && fs::path(disks[0]).filename() == "DISK.ST", true);
    checkBool("zip : rien hors du dossier", fs::exists(fs::path(cache) / "evil.st"), false);
    // gzip : nom d'origine (FNAME), sinon le nom de l'archive moins « .gz ».
    const std::string gzn = put("whatever.gz", kTestGzNamed, sizeof kTestGzNamed);
    checkBool("gzip à nom : game.st", ar::unpackFloppies(gzn, cache, disks)
              && disks.size() == 1 && fs::path(disks[0]).filename() == "game.st", true);
    const std::string gz = put("demo.st.gz", kTestGz, sizeof kTestGz);
    checkBool("gzip sans nom : demo.st", ar::unpackFloppies(gz, cache, disks)
              && disks.size() == 1 && fs::path(disks[0]).filename() == "demo.st", true);
    auto oldName = std::vector<uint8_t>(kTestGzNamed, kTestGzNamed + sizeof kTestGzNamed);
    oldName[15] = 'i'; oldName[16] = 'm';   // l'image a été renommée après compression
    const auto renamedGz = put("rename.st.gz", oldName.data(), oldName.size());
    checkBool("gzip : extension reprise du nom actuel si FNAME est obsolète",
              ar::unpackFloppies(renamedGz, cache, disks) && disks.size() == 1
              && fs::path(disks.front()).filename() == "rename.st", true);
    const auto blockedCache = (base / "blocked").string();
    const bool ready = ar::unpackFloppies(z7, blockedCache, disks) && disks.size() == 1;
    checkBool("archive : préparation du cache avec une disquette", ready, true);
    if (ready) {
        const auto blocked = disks.front();
        fs::remove(blocked, ec);
        const bool obstructed = fs::create_directory(blocked, ec);
        checkBool("archive : un dossier dans le cache ne tient pas lieu de disquette",
                  obstructed && !ar::unpackFloppies(z7, blockedCache, disks) && disks.empty(), true);
    }
    // Deux archives homonymes de même longueur, aux contenus distincts. Les
    // sauvegardes doivent suivre leur source même si on remplace l'archive sur place.
    fs::create_directories(base / "src/other", ec);
    auto alternate = std::vector<uint8_t>(kTestGz, kTestGz + sizeof kTestGz);
    ++alternate[4];   // MTIME du gzip ; sa disquette initiale reste identique.
    const std::string other = put("other/demo.st.gz", alternate.data(), alternate.size());
    const fs::path oldDir = fs::path(cache) / ("demo.st-" + std::to_string(sizeof kTestGz));
    fs::create_directories(oldDir, ec);
    const auto oldDisk = (oldDir / "demo.st").string();
    std::ofstream(oldDisk, std::ios::binary) << "OLD SAVE";
    if (ar::unpackFloppies(gz, cache, disks) && disks.size() == 1) {
        const std::string saved = disks.front();
        std::ofstream(saved, std::ios::binary) << "SAVE A";
        checkStr("ancienne sauvegarde disponible par son chemin", slurp(oldDisk), "OLD SAVE");
        checkBool("homonyme de même taille : cache A invisible à B", ar::cachedUnpackDir(other, cache).empty(), true);
        checkBool("homonyme de même taille : B monte sa propre image",
                  ar::unpackFloppies(other, cache, disks) && disks.size() == 1 &&
                  disks.front() != saved && slurp(disks.front()) != "SAVE A", true);
        const auto modified = fs::last_write_time(other);
        put("other/demo.st.gz", kTestGz, sizeof kTestGz);
        fs::last_write_time(other, modified);
        checkStr("ludothèque : remplacement à date et taille conservées",
                 ar::cachedUnpackDir(other, cache), ar::cachedUnpackDir(gz, cache));
        checkBool("contenu original déplacé : A retrouve sa sauvegarde",
                  ar::unpackFloppies(other, cache, disks) && disks.size() == 1 &&
                  disks.front() == saved && slurp(disks.front()) == "SAVE A", true);
    }
    const std::string notFloppy = put("notes.txt.gz", kTestGz, sizeof kTestGz);
    checkBool("gzip d'autre chose : refusé", ar::unpackFloppies(notFloppy, cache,
              disks, &err), false);
    {
        const fs::path lib = base / "games";
        for (const char* dir : {"A", "B"}) {
            fs::create_directories(lib / dir, ec);
            std::ofstream(lib / dir / "Game.st") << dir;
        }
        const std::string mounted = (lib / "B" / "." / "Game.st").string();
        const auto games = neost::scanDiskImages({lib.string(), (lib / "B" / ".").string()}, mounted);
        checkBool("borne : dossiers recouvrants, deux disquettes distinctes", games.size() == 2, true);
        checkBool("borne : disque monté sélectionné parmi les homonymes", !games.empty() && games[0] == mounted, true);
    }
    const std::string junk = put("junk.st.zip", kTestGz, sizeof kTestGz);   // un gzip nommé .zip
    checkBool("contenu reconnu à la signature, pas à l'extension",
              ar::unpackFloppies(junk, cache, disks), true);
    checkStr("archive absente : pas de dossier", ar::cachedUnpackDir((base / "nope.zip").string(), cache), "");
    // Ludothèque de la borne (io/MediaScan) : l'archive, puis ses disquettes extraites.
    {
        const fs::path lib = base / "lib";
        fs::create_directories(lib, ec);
        std::ofstream(lib / "Two.7z", std::ios::binary)
            .write(reinterpret_cast<const char*>(kTest7zLzma2), std::streamsize(sizeof kTest7zLzma2));
        const std::string arch = (lib / "Two.7z").string();
        const std::string cache2 = (base / "cache2").string();
        checkBool("borne : sans cache, archive ignorée (Android)",
                  neost::scanDiskImages({lib.string()}, "").empty(), true);
        std::vector<std::string> seen = neost::scanDiskImages({lib.string()}, "", cache2);
        checkBool("borne : archive listée avant extraction", seen.size() == 1 && seen[0] == arch, true);
        ar::unpackFloppies(arch, cache2, disks);
        seen = neost::scanDiskImages({lib.string()}, "", cache2);
        checkBool("borne : puis sa disquette extraite", seen.size() == 1 && disks.size() == 1 && seen[0] == disks[0], true);
    }
    fs::remove_all(base, ec);
}

static void testFloppyCatalog() {
    std::printf("Catalogue de disquette : programme à lancer (io/FloppyCatalog)\n");
    { FatImage f; f.file("GAME", "PRG"); f.file("README", "TXT");
      checkStr("un seul programme, boot non exécutable → lui", f.pick(), "A:\\GAME.PRG"); }
    // Le démarrage automatique part du BUREAU : un boot ou un \AUTO qui lance le jeu ne
    // rend jamais la main ; celui qui la rend (boot de cracker, corpus du 2026-11-25 :
    // Pirates, Stormlords) laisse venir le bureau, qui lance le jeu.
    { FatImage f; f.file("GAME", "PRG"); f.bootable();
      checkStr("boot exécutable : le programme quand même", f.pick(), "A:\\GAME.PRG"); }
    { FatImage f; f.autoFolder("LOADER"); f.file("GAME", "PRG");
      checkStr("programme dans \\AUTO : la racine quand même", f.pick(), "A:\\GAME.PRG"); }
    { FatImage f; f.autoFolder("GAME");
      checkStr("seulement \\AUTO : rien (le TOS le lance)", f.pick(), ""); }
    { FatImage f; f.folder("RICK_DAN", "RICKLOAD"); f.file("README", "TXT");
      checkStr("rien à la racine : l'unique programme d'un dossier", f.pick(), "A:\\RICK_DAN\\RICKLOAD.PRG"); }
    // La ligne #Z de DESKTOP.INF nomme le programme que le TOS 1.04 lance seul (James Pond II).
    { FatImage f; f.file("ONE", "TOS"); f.file("TWO", "TOS"); f.text("DESKTOP", "INF", "#a000000\r\n#Z 00 a:\\two.tos@ \r\n#E 9B 11\r\n");
      checkStr("DESKTOP.INF #Z : le programme nommé", f.pick(), "A:\\TWO.TOS"); }
    { FatImage f; f.folder("GAME", "PLAY"); f.file("ONE", "PRG"); f.text("NEWDESK", "INF", "#Z 01 A:\\GAME\\PLAY.PRG@ \r\n");
      checkStr("NEWDESK.INF #Z : un programme d'un dossier", f.pick(), "A:\\GAME\\PLAY.PRG"); }
    { FatImage f; f.file("ONE", "TOS"); f.text("DESKTOP", "INF", "#Z 00 A:\\GONE.TOS@ \r\n");
      checkStr("DESKTOP.INF #Z vers un fichier absent : règle ordinaire", f.pick(), "A:\\ONE.TOS"); }
    { FatImage f; f.file("ONE", "TOS"); f.file("TWO", "TOS"); f.text("DESKTOP", "INF", "#Z 00 A:\\TWO.TOS");
      checkStr("DESKTOP.INF #Z sans « @ » : ligne ignorée", f.pick(), ""); }
    { FatImage f; f.folder("ONE", "A"); f.folder("TWO", "B");
      checkStr("deux dossiers à programme : rien", f.pick(), ""); }
    {
        FatImage f;
        f.folder("ONE", "GAME");
        for (int n = 1; n < 16; ++n) f.folder(("DIR" + std::to_string(n)).c_str(), "INSTALL");
        f.folder("LAST", "OTHER");
        f.autoFolder("START");
        neost::FloppyCatalog cat;
        checkBool("lecture de la racine sur deux secteurs", f.catalog(cat), true);
        checkInt("seize dossiers ordinaires conservés", int(cat.folders.size()), 16);
        checkStr("AUTO en dix-huitième position", cat.autoFolder.size() == 1 ? cat.autoFolder[0].name : "", "START.PRG");
        checkStr("dossiers au-delà du plafond : programme unique incertain", neost::pickAutoStartProgram(cat), "");
    }

    {
        FatImage f;
        f.file("GAME", "PRG");
        for (int i = 1; i < 16; ++i) f.file("README", "TXT");
        f.file("OTHER", "PRG");
        neost::FloppyCatalog cat;
        checkBool("racine illisible après le premier secteur : catalogue incomplet",
                  f.catalog(cat, FatImage::kRoot / 512 + 1), false);
    }
    {
        FatImage f;
        f.folder("GAME", "PLAY");
        for (int i = 3; i < 16; ++i) f.img[FatImage::kData + i * 32] = 0xE5;
        neost::FloppyCatalog cat;
        const bool read = f.catalog(cat, FatImage::kData / 512 + 1);
        checkBool("second secteur du dossier illisible : aucun lancement automatique",
                  read && neost::pickAutoStartProgram(cat).empty(), true);
    }
    {
        FatImage f;
        f.folder("GOOD", "PLAY");
        const int cluster = f.next;
        f.folder("OTHER", "OTHER");
        const int off = FatImage::kData + (cluster - 2) * 1024;
        for (int i = 0; i < 32; ++i) f.img[off + i * 32] = 0xE5;
        f.fat(cluster, cluster);
        checkStr("dossier à chaîne FAT cyclique : unicité invérifiable", f.pick(), "");
        f.fat(cluster, 0xFF7);
        checkStr("marqueur de cluster défectueux : unicité invérifiable", f.pick(), "");
        f.fat(cluster, 0xFF8);
        checkStr("marqueur de fin de chaîne valide : le programme est unique",
                 f.pick(), "A:\\GOOD\\PLAY.PRG");
    }
    { FatImage f; f.file("INSTALL", "PRG"); f.file("GAME", "TOS");
      checkStr("utilitaire écarté → le jeu", f.pick(), "A:\\GAME.TOS"); }
    { FatImage f; f.file("MENU", "PRG"); f.file("GHOST", "PRG");
      checkStr("deux programmes sans indice → rien", f.pick(), "");
      checkStr("deux programmes, nom de l'image « Ghost (1987) » → GHOST", f.pick("Ghost (1987)"), "A:\\GHOST.PRG"); }
    { FatImage f; f.file("TOOL", "TTP");
      checkStr("un .TTP attend des paramètres → rien", f.pick(), ""); }
    // Pilote EtherNEC sur la disquette (« This disk needs the network card ») : le pilote,
    // où qu'il soit, jamais le nom de l'image ; un nom voisin ne compte pas.
    { FatImage f; f.autoFolder("STING"); f.folder("STING", "ENEC", "STX");
      checkStr("STinG : ENEC.STX dans \\STING", f.netDriver(), "ENEC.STX"); }
    { FatImage f; f.folder("MINT", "ENEC3", "XIF");
      checkStr("MiNTnet : ENEC3.XIF", f.netDriver(), "ENEC3.XIF"); }
    { FatImage f; f.file("ENEC", "XIF");
      checkStr("MiNTnet : ENEC.XIF à la racine", f.netDriver(), "ENEC.XIF"); }
    { FatImage f; f.folder("STING", "ENECX", "STX"); f.file("STING", "PRG");
      checkStr("ENECX.STX n'est pas le pilote ; STING.PRG seul ne suffit pas", f.netDriver(), ""); }
    { FatImage f; f.folder("ENEC", "GAME");
      checkStr("un dossier nommé ENEC n'est pas un pilote", f.netDriver(), ""); }
    using Advice = neost::NetCardAdvice;
    checkBool("pilote, carte absente, port libre : proposer",
              neost::netCardAdvice(true, false, false, false) == Advice::Offer, true);
    checkBool("carte déjà là : se taire", neost::netCardAdvice(true, true, false, false) == Advice::None, true);
    checkBool("refusé pour cette image : ne pas reposer la question",
              neost::netCardAdvice(true, false, true, false) == Advice::None, true);
    checkBool("port cartouche pris : le dire", neost::netCardAdvice(true, false, false, true) == Advice::PortTaken, true);
    checkBool("pas de pilote : rien", neost::netCardAdvice(false, false, false, true) == Advice::None, true);
    { FatImage f; f.img[0x0B] = 0; f.img[0x0C] = 1;   // 256 octets par secteur
      checkStr("BPB incohérent → pas de catalogue", f.pick(), "<no catalogue>"); }
}

static void testPrinterCapture() {
    namespace fs = std::filesystem;
    const fs::path file = neost::testtmp::root() / "neost-selftest-printer.bin";
    std::ofstream(file, std::ios::binary) << "A";
    Machine machine;
    checkBool("imprimante : ouvre un fichier existant", machine.setPrinterFile(file.string()), true);
    checkBool("imprimante : autre destination refusée", machine.setPrinterFile((file / "absent").string()), false);
    // Front de strobe avec 'B' sur le port parallèle après le refus.
    machine.bus.write8(0xff8800, 7); machine.bus.write8(0xff8802, 0xc0);
    machine.bus.write8(0xff8800, 15); machine.bus.write8(0xff8802, 'B');
    machine.bus.write8(0xff8800, 14); machine.bus.write8(0xff8802, 0xff);
    machine.bus.write8(0xff8802, 0xdf);
    checkBool("imprimante : fermeture", machine.setPrinterFile(""), true);
    {
        std::ifstream in(file, std::ios::binary);
        checkStr("imprimante : capture précédente poursuivie en ajout",
                 std::string(std::istreambuf_iterator<char>(in), {}), "AB");
    }
    std::error_code ec;
    fs::remove(file, ec);
}

static void testTosImageLoad() {
    std::printf("Images TOS (os_base, TT/Falcon) et cartouches .STC\n");
    namespace fs = std::filesystem;
    const fs::path dir = neost::testtmp::root() / "neost-selftest-tos";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    // Image synthétique : BRA.S $602E, version, PC de reset, os_base, signature ETOS.
    auto makeTos = [&](const char* name, std::size_t size, uint16_t ver, uint32_t base,
                       bool etos = false) {
        std::vector<uint8_t> d(size, 0xFF);
        auto be32 = [&](std::size_t o, uint32_t v) {
            if (o + 4 > d.size()) return;
            d[o] = uint8_t(v >> 24); d[o + 1] = uint8_t(v >> 16);
            d[o + 2] = uint8_t(v >> 8); d[o + 3] = uint8_t(v);
        };
        if (size >= 4) { d[0] = 0x60; d[1] = 0x2E; d[2] = uint8_t(ver >> 8); d[3] = uint8_t(ver); }
        be32(4, base + 0x30);
        be32(8, base);
        if (etos) be32(0x2C, 0x45544F53u);
        const fs::path p = dir / name;
        std::ofstream(p, std::ios::binary).write(reinterpret_cast<const char*>(d.data()),
                                                 static_cast<std::streamsize>(d.size()));
        return p.string();
    };
    Bus bus(512u * 1024u);
    auto orEmpty = [](const char* s) { return std::string(s ? s : ""); };

    // Le cas rapporté : 192 Ko annoncé à $E00000.
    checkBool("TOS 1.06 192 Ko @E00000 se charge",
              bus.loadTos(makeTos("t106.img", 192 * 1024, 0x0106, 0xE00000)), true);
    checkHex ("… posé à $E00000 (en-tête), pas $FC0000 (taille)", bus.romBase, 0xE00000);
    checkHex ("… vecteur PC lu à $4 = $E00030",
              (unsigned(bus.read8(4)) << 24) | (unsigned(bus.read8(5)) << 16) |
              (unsigned(bus.read8(6)) << 8) | bus.read8(7), 0xE00030);
    // Les ROM historiques ne bougent pas.
    bus.loadTos(makeTos("t104.img", 192 * 1024, 0x0104, 0xFC0000));
    checkHex ("TOS 1.04 192 Ko @FC0000 → $FC0000", bus.romBase, 0xFC0000);
    bus.loadTos(makeTos("t206.img", 256 * 1024, 0x0206, 0xE00000));
    checkHex ("TOS 2.06 256 Ko @E00000 → $E00000", bus.romBase, 0xE00000);
    // En-tête inexploitable : repli sur la taille (règle d'avant).
    bus.loadTos(makeTos("raw16.img", 16 * 1024, 0x0000, 0x12345678));
    checkHex ("16 Ko sans os_base → $FC0000 (taille)", bus.romBase, 0xFC0000);
    bus.loadTos(makeTos("raw256.img", 256 * 1024, 0x0206, 0x4E714E71));
    checkHex ("256 Ko sans os_base → $E00000 (taille)", bus.romBase, 0xE00000);
    // $FC0000 au-delà de 224 Ko : en-tête refusé ([D] Hatari) → taille → $E00000.
    bus.loadTos(makeTos("fc256.img", 256 * 1024, 0x0104, 0xFC0000));
    checkHex ("256 Ko annoncé $FC0000 → $E00000 (>224 Ko)", bus.romBase, 0xE00000);
    // 224 Ko à $FC0000 : admis, ramené à la fenêtre de 192 Ko (pas d'aliasing sur $FF0000).
    bus.loadTos(makeTos("fc224.img", 224 * 1024, 0x0104, 0xFC0000));
    checkHex ("224 Ko annoncé $FC0000 → $FC0000", bus.romBase, 0xFC0000);
    checkInt ("… tronqué à la fenêtre de 192 Ko", long(bus.rom.size()), 192L * 1024);

    // TT / Falcon : refus, la ROM en place survit.
    checkStr ("TOS 3.06 → TT",     orEmpty(tosUnsupportedMachine(0x0306, false, 512 * 1024)), "TT");
    checkStr ("TOS 4.04 → Falcon", orEmpty(tosUnsupportedMachine(0x0404, false, 512 * 1024)), "Falcon");
    checkStr ("TOS 2.07 (Sparrow) → Falcon", orEmpty(tosUnsupportedMachine(0x0207, false, 256 * 1024)), "Falcon");
    checkBool("TOS 2.06 admis", tosUnsupportedMachine(0x0206, false, 256 * 1024) == nullptr, true);
    checkBool("TOS 1.62 admis", tosUnsupportedMachine(0x0162, false, 256 * 1024) == nullptr, true);
    checkBool("EmuTOS 512 Ko (toutes machines) admis",
              tosUnsupportedMachine(0x0306, true, 512 * 1024) == nullptr, true);
    bus.loadTos(makeTos("ok206.img", 256 * 1024, 0x0206, 0xE00000));
    checkBool("TOS 4.04 refusé par loadTos",
              bus.loadTos(makeTos("t404.img", 512 * 1024, 0x0404, 0xE00000)), false);
    checkBool("TOS 3.06 refusé par loadTos",
              bus.loadTos(makeTos("t306.img", 512 * 1024, 0x0306, 0xE00000)), false);
    checkBool("TOS 2.07 refusé par loadTos",
              bus.loadTos(makeTos("t207.img", 256 * 1024, 0x0207, 0xE00000)), false);
    checkHex ("… la ROM précédente (2.06) reste en place", bus.tosVersion, 0x0206);
    checkInt ("… avec sa taille", long(bus.rom.size()), 256L * 1024);

    {
        Machine m(4u << 20, CpuCore::Moira, MachineType::St);
        const auto falconRom = (dir / "t404.img").string();
        checkBool("changement ST → Falcon avec sa ROM", m.switchTos(falconRom, MachineType::Falcon), true);
        checkBool("profil Falcon actif", m.machineType() == MachineType::Falcon, true);
        m.bus.ram[0x2000] = 0xA5;
        checkBool("ROM Falcon refusée pour la destination TT", m.switchTos(falconRom, MachineType::Tt), false);
        checkBool("refus : profil et ROM conservés", m.machineType() == MachineType::Falcon && m.bus.tosVersion == 0x0404, true);
        checkHex("refus : RAM conservée", m.bus.ram[0x2000], 0xA5);
        checkBool("changement Falcon → TT avec sa ROM", m.switchTos((dir / "t306.img").string(), MachineType::Tt), true);
        checkBool("retour vers le ST avec sa ROM", m.switchTos((dir / "t104.img").string(), MachineType::St), true);
        checkBool("profil et ROM ST actifs", m.machineType() == MachineType::St && m.bus.tosVersion == 0x0104, true);
    }

    {
        Machine falcon(1u << 20, CpuCore::Moira, MachineType::Falcon);
        const auto path = makeTos("falcon-probe.img", 512 * 1024, 0x0404, 0xE00000);
        const uint16_t program[] = {
            0x7000, 0x4E7B, 0x0801,       // MOVEQ #0,D0 ; MOVEC D0,VBR (68030)
            0x1038, 0x8006,               // MOVE.B $FFFF8006,D0
            0x23C0, 0x1200, 0x0900,       // MOVE.L D0,$12000900 : alias 24 bits
            0x60FE
        };
        std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
        image.seekp(0x30);
        for (uint16_t word : program) {
            image.put(static_cast<char>(word >> 8));
            image.put(static_cast<char>(word));
        }
        image.close();
        checkBool("Falcon : chargement ROM", falcon.loadTos(path), true);
        falcon.reset();
        falcon.cpu.run(1000);
        checkHex("Falcon : sonde 68030, straps VGA/1 Mio et bus 24 bits", falcon.bus.read32(0x900), 0x86);
        falcon.bus.write8(0xFF8007, 0x20);       // bus natif : seul mode où la RAM absente faute
        checkBool("Falcon : fin RAM", falcon.bus.busFaultN(0x00100000, 2, false), true);
        checkBool("Falcon : TT-RAM refusée", falcon.setTtRamSize(4u << 20), false);
        falcon.bus.write32(0xFFFF9804, 0xFFAABBFF);
        checkHex("Falcon : voies RGB666 de la palette", falcon.bus.read32(0xFF9804), 0xFCA800FC);
        falcon.bus.write16(0xFF8210, 0x0050);
        checkHex("Falcon : largeur de ligne VIDEL", falcon.bus.read16(0xFFFF8210), 0x0050);
        bool dipFault = false;
        try { falcon.bus.write8(0xFF9200, 0); } catch (...) { dipFault = true; }
        checkBool("Falcon : écriture d'octet en $FF9200 sans faute", dipFault, false);
        // [A] FNV-1a des verdicts 0/1 dans l’ordre de buserr_b.s et buserr_w.s.
        // Source : tests/buserror/results/fal_{n,c}_{b,w}.txt @ Hatari 36a8acf0.
        const uint32_t expected[2][2] = { { 0x8A0897BCu, 0x7CBC00F3u }, { 0xFDE12735u, 0xEA76CEA3u } };
        for (unsigned mode = 0; mode < 2; ++mode) {
            falcon.bus.write8(0xFF8007, mode ? 0 : 0x21);
            for (unsigned width = 1; width <= 2; ++width) {
                uint32_t hash = 2166136261u;
                for (uint32_t addr = 0xFF8000; addr < 0x1000000 - width; addr += width)
                    hash = (hash ^ falcon.bus.busFaultN(addr, width, false)) * 16777619u;
                checkHex("Falcon : carte des bus errors conforme au relevé", hash, expected[mode][width-1]);
            }
        }
        // Socle (lot 0) : entrées du MFP. [B] Service Guide C303062-001 § 2.3.3.2.
        {
            auto gpip = [&] { return unsigned(falcon.bus.read8(0xFFFA01)); };
            checkHex("Falcon : GPIP3/5/7 hauts au repos", gpip() & 0xA8, 0xA8);
            falcon.mfp.setBlitterLine(false);            // blit « en cours »
            checkHex("Falcon : le blitter n'est pas câblé sur GPIP3", gpip() & 0x08, 0x08);
            falcon.mfp.setBlitterLine(true);
            // HREQ du DSP et GPIP3 : tests/dsp56001_logic.cpp (testFalconWiring).
            // PCLK du SCC = CLK8 du SDMA, 8 000 000 Hz ([B] SG schéma rév. L f. 10, 7, 14) :
            // BRG du canal A en x16, TC 24 → 8 000 000 / (2 × 26 × 16) = 9 615 bauds.
            static const std::pair<int, int> kSccInit[] = {{9, 0xC0}, {4, 0x44}, {11, 0x50}, {12, 24}, {13, 0}, {14, 3}};
            for (auto [reg, val] : kSccInit) {
                falcon.bus.write8(0xFFFF8C81, uint8_t(reg)); falcon.bus.write8(0xFFFF8C81, uint8_t(val));
            }
            checkInt("Falcon : SCC, PCLK à 8 MHz (9 615 bauds)", falcon.scc.asyncBaud(0), 9615);
            falcon.mfp.setColorMonitor(false);
            checkHex("Falcon : le moniteur n'est pas sur GPIP7", gpip() & 0x80, 0x80);
            falcon.mfp.setColorMonitor(true);
            falcon.mfp.setSndintLevel(false);
            checkHex("Falcon : SNDINT bas tire GPIP7", gpip() & 0x80, 0);
            falcon.mfp.setSndintLevel(true);
            falcon.mfp.setIdeLine(true);
            checkHex("Falcon : IRQ IDE tire GPIP5", gpip() & 0x20, 0);
            falcon.mfp.setIdeLine(false);
            falcon.mfp.setScsiLine(true);
            checkHex("Falcon : IRQ SCSI tire GPIP5", gpip() & 0x20, 0);
            falcon.mfp.setScsiLine(false);
            checkHex("Falcon : GPIP3/5/7 rendus", gpip() & 0xA8, 0xA8);
            // Table MMIO : COMBEL, VIDEL, GPIO, NVRAM, palette et SCC répondent par la table.
            auto chip = [&](uint32_t a) { const char* n = falcon.bus.mmioChipAt(a); return std::string(n ? n : "-"); };
            checkStr("Falcon : $FF8007 par la table", chip(0xFF8007), "falcon-cfg");
            checkStr("Falcon : $FF8282 par la table", chip(0xFF8282), "videl");
            checkStr("Falcon : $FF8962 hors NVRAM", chip(0xFF8962), "-");
            checkStr("Falcon : SCC branché", chip(0xFF8C81), "scc");
            checkStr("Falcon : palette VIDEL", chip(0xFF9BFF), "videl-palette");
            checkStr("STE : pas de palette VIDEL", std::string(Machine(512u * 1024, CpuCore::Moira, MachineType::Ste).bus.mmioChipAt(0xFF9800) ? "x" : "-"), "-");
            // Port IDE : bus error sans contrôleur, routé avec.
            FalconIdePort* const fitted = falcon.bus.falconIde;   // posé par Machine (lot D)
            falcon.bus.falconIde = nullptr;
            checkBool("Falcon : $F00000 sans IDE faute", falcon.bus.busFault(0xF00000), true);
            struct ProbeIde final : FalconIdePort {
                uint32_t last = 0;
                uint8_t ideRead8(uint32_t a) override { last = a; return 0x5A; }
                void ideWrite8(uint32_t a, uint8_t) override { last = a; }
            } ide;
            falcon.bus.falconIde = &ide;
            checkBool("Falcon : $F0003F routé vers l'IDE", falcon.bus.busFault(0xF0003F), false);
            checkHex("Falcon : lecture IDE", falcon.bus.read8(0xF0001D), 0x5A);
            checkBool("Falcon : $F00040 hors IDE", falcon.bus.busFault(0xF00040), true);
            falcon.bus.falconIde = fitted;
        }
        // Lot H : $FF8007 et $FF8006. [B] DevDoc 1992-10-01 Hardware.10 : 8 MHz au reset.
        falcon.bus.write8(0xFF8007, 0x61);               // TOS : 16 MHz, bus natif, démarrage à chaud
        falcon.reset();
        checkHex("Falcon : reset à chaud, 8 MHz, bus STE et bit 6 gardé", falcon.bus.read8(0xFF8007), 0x40);
        falcon.bus.write8(0xFF820A, 0xFF);
        checkHex("Falcon : $FF820A bits 2-7 à 0", falcon.bus.read8(0xFF820A), 0x03);
        {
            using FM = Bus::FalconMonitor;
            const struct { FM mon; bool color; unsigned want; } straps[] = {
                {FM::Vga, true, 0x86}, {FM::Rgb, true, 0x46}, {FM::Tv, true, 0xC6}, {FM::Vga, false, 0x06},
            };
            for (const auto& t : straps) {
                falcon.bus.falconMonitor = t.mon;
                falcon.mfp.setColorMonitor(t.color);
                checkHex("Falcon : straps $FF8006 (M1:M0, 1 Mio)", falcon.bus.read8(0xFF8006), t.want);
            }
            falcon.bus.falconMonitor = FM::Vga;
            falcon.mfp.setColorMonitor(true);
        }
        falcon.hardReset();
        checkHex("Falcon : mise sous tension, 8 MHz, bus STE et démarrage à froid", falcon.bus.read8(0xFF8007), 0x00);
        // [D] Netlist du COMBEL (docs/COMBEL_NETLIST.md) : le mode de bus STE ne décode aucune faute.
        checkBool("Falcon, bus STE : ROM en écriture sans faute", falcon.bus.busFaultN(0xE00000, 2, true), false);
        checkBool("Falcon, bus STE : RAM absente sans faute", falcon.bus.busFaultN(0xD00000, 2, false), false);
        checkBool("Falcon, bus STE : $FC0000 faute au chien de garde", falcon.bus.busFaultN(0xFC0000, 2, false), true);
        falcon.bus.write8(0xFF8007, 0x25);
        checkBool("Falcon, bus natif : ROM en écriture", falcon.bus.busFaultN(0xE00000, 2, true), true);
        checkBool("Falcon, bus natif : RAM absente", falcon.bus.busFaultN(0xD00000, 2, false), true);
        falcon.bus.write8(0xFF8007, 0x2D);
        checkBool("Falcon : bit 3 de $FF8007, blitter muet", falcon.bus.busFaultN(0xFF8A00, 2, false), true);
        falcon.bus.write8(0xFF8007, 0x25);
        checkBool("Falcon : blitter présent", falcon.bus.busFaultN(0xFF8A00, 2, false), false);
        checkBool("Falcon : octet impair de l’ACIA écrit", falcon.bus.busFaultN(0xFFFC01, 1, true), true);
        checkBool("Falcon : octet impair de l’ACIA lu", falcon.bus.busFaultN(0xFFFC01, 1, false), false);
        checkBool("Falcon : octet pair de l’ACIA écrit", falcon.bus.busFaultN(0xFFFC00, 1, true), false);
        checkBool("Falcon : chien de garde sur le SDMA", falcon.bus.falconSlowBerr(0xFF8602), true);
        checkBool("Falcon : réponse immédiate ailleurs", falcon.bus.falconSlowBerr(0xFF8002), false);
        checkBool("Falcon : carte MMIO reconstruite", falcon.bus.busFault(0xFF8002), true);
        std::vector<uint8_t> state;
        // Lot K : l'état du Falcon se sauvegarde et se recharge ; un autre moniteur (straps
        // relus par TOS) ou un autre coprocesseur le fait refuser avant toute restauration.
        checkBool("Falcon : sauvegarde acceptée", falcon.saveState(state), true);
        checkBool("Falcon : reprise de l'état", falcon.loadState(state.data(), state.size()), true);
        falcon.bus.falconMonitor = Bus::FalconMonitor::Rgb;
        checkBool("Falcon : autre moniteur refusé", falcon.loadState(state.data(), state.size()), false);
        falcon.bus.falconMonitor = Bus::FalconMonitor::Vga;
        falcon.bus.setFpuPresent(true);
        checkBool("Falcon : autre coprocesseur refusé", falcon.loadState(state.data(), state.size()), false);
        falcon.bus.setFpuPresent(false);
        checkBool("Falcon : même configuration acceptée", falcon.loadState(state.data(), state.size()), true);
        // Couche invalide (LWD = 0) sous une cadence valide : écran noir, pas l'image ST du
        // Shifter, jamais rendue sur Falcon (relecture du 2026-12-04).
        {
            auto w16 = [&](uint32_t a, uint16_t v) {
                falcon.bus.write8(a, uint8_t(v >> 8)); falcon.bus.write8(a + 1, uint8_t(v));
            };
            w16(0xFF82C0, 0x0186); w16(0xFF82C2, 0x0008);
            w16(0xFF8282, 0x00C6); w16(0xFF82A2, 0x0419);   // VGA 640 × 480 (TOS 4.04)
            w16(0xFF8210, 0x0000);                           // LWD = 0
            falcon.runFrame(); falcon.runFrame();
            const bool cadence = falcon.bus.videl().frameTiming().valid;
            const uint32_t* px = falcon.shifter.pixels();
            bool black = falcon.shifter.hasNativeFrame();
            for (int i = 0; black && i < 640 * 480; i += 997) black = px[i] == 0xFF000000u;
            checkBool("Falcon : LWD = 0 sous une cadence valide, écran noir", cadence && black, true);
        }
        // La seconde du DS1287 vient de son quartz, pas de la trame arrondie du VIDEL.
        checkBool("Falcon : seconde du DS1287 = unités du bus par seconde",
                  falcon.rtc.secondCycles() == neost::pacing::busHzExact(), true);
        // Le Crossbar suit le quartz choisi après la construction (headless --quartz, GUI).
        falcon.setClocks(neost::pacing::Quartz::Q32216, 0);
        checkBool("Falcon : Crossbar au quartz NTSC", falcon.xbar.unitsPerSecond() == neost::pacing::busHzExact(), true);
        falcon.setClocks(neost::pacing::Quartz::Pal, 0);
        checkBool("Falcon : Crossbar revenu au quartz PAL", falcon.xbar.unitsPerSecond() == neost::pacing::busHzExact(), true);
        // [B] Service Guide C303062-001 § 2.1.6, tableau du SDMA (p. PDF 30) : CLK2 = 32 MHz / 16.
        // La grille du PSG du Falcon ne suit pas le quartz vidéo ; celle du ST, si.
        checkBool("Falcon : grille du PSG = CLK2 / 8 = 250 000 Hz", falcon.psg.ym250Hz() == 250000, true);
        falcon.setClocks(neost::pacing::Quartz::Q32216, 0);
        checkBool("Falcon : grille du PSG indépendante du quartz", falcon.psg.ym250Hz() == 250000, true);
        falcon.setClocks(neost::pacing::Quartz::Pal, 0);
        {   // Hauteur rendue : TP = 64 sur la voie A, 250 000 / 128 = 1 953,125 Hz sur Falcon,
            // 250 663 / 128 = 1 958,30 Hz sur ST (bus PAL ÷ 32). Fréquence entre le premier et le
            // dernier front montant d'une seconde rendue à 48 kHz.
            auto pitch = [](int clk2Hz) {
                YM2149 ym;
                ym.setClk2Hz(clk2Hz);
                static const std::pair<int, int> kTone[] = {{0, 64}, {1, 0}, {7, 0xFE}, {8, 15}};
                for (auto [reg, val] : kTone) {
                    ym.write8(0, uint8_t(reg));
                    ym.write8(2, uint8_t(val));
                }
                std::vector<float> out(48000);                      // mono
                ym.synthesize(out.data(), 48000, 48000);
                std::vector<size_t> ups;
                for (size_t i = 2000; i + 1 < out.size(); ++i)
                    if (out[i] < 0.0f && out[i + 1] >= 0.0f) ups.push_back(i + 1);
                return ups.size() < 2 ? 0.0 : double(ups.size() - 1) * 48000.0 / double(ups.back() - ups.front());
            };
            const double falconHz = pitch(YM2149::kFalconClk2Hz), stHz = pitch(0), steHz = pitch(YM2149::kSteClk2Hz);
            checkBool("Falcon : TP 64 rend 1 953,1 Hz (CLK2)", std::fabs(falconHz / 1953.125 - 1.0) < 0.001, true);
            checkBool("ST : TP 64 rend 1 958,3 Hz (bus ÷ 32)", std::fabs(stHz / (250663.0 / 128.0) - 1.0) < 0.001, true);
            // [B] STE C300780-001 rév. A f. 2 et 3 : CLK2 = U303 (8,010613 MHz) ÷ 4.
            checkBool("STE : TP 64 rend 1 955,7 Hz (SCLK ÷ 32)", std::fabs(steHz / (250331.0 / 128.0) - 1.0) < 0.0005, true);
        }
        // Tout mode que Videl::timing déclare valide se sauve et se recharge (relecture du
        // 2026-12-04) : trame de 7,6 kHz (HHT 11, VFT 63, 25 MHz / 4), et ligne de
        // 1 308 cycles dont le DE finit au-delà de 1 024 (HHT $1FF, HDE $1FF). Avant, la sauvegarde
        // ou la reprise refusait ces modes : retour arrière et anticipation morts tant
        // qu'ils tenaient.
        {
            struct VMode { const char* label; uint16_t hht, hdb, hde, vft; };
            const VMode modes[] = {{"Falcon : trame VIDEL de 7,6 kHz sauvée et reprise", 11, 0, 0, 63},
                                   {"Falcon : DE VIDEL au-delà de 1 024 cycles sauvé et repris", 0x1FF, 0, 0x1FF, 0x419}};
            for (const VMode& vm : modes) {
                auto w16 = [&](uint32_t a, uint16_t v) {
                    falcon.bus.write8(a, uint8_t(v >> 8)); falcon.bus.write8(a + 1, uint8_t(v));
                };
                w16(0xFF82C0, 0x0186);                   // VCO : 25,175 MHz (VGA)
                w16(0xFF82C2, 0x0000);                   // VMD : ni doublé ni entrelacé
                w16(0xFF8282, vm.hht);
                w16(0xFF8288, vm.hdb);
                w16(0xFF828A, vm.hde);
                w16(0xFF82A2, vm.vft);
                falcon.runFrame(); falcon.runFrame();
                const Videl::Timing& t = falcon.bus.videl().frameTiming();
                std::vector<uint8_t> st;
                const bool ok = t.valid && (t.fieldHz > 1000 || t.lineEndCycle > 1024) && falcon.saveState(st) && falcon.loadState(st.data(), st.size());
                checkBool(vm.label, ok, true);
            }
        }
    }
    // Lot F : accès octet au DMA disquette. [A] fal_n_b.txt et fal_c_b.txt (Hatari
    // a03cd7c3) : la LECTURE octet de $FF8606 ne faute pas sur Falcon ; l'écriture octet
    // faute ([D] Hatari fdc.c:5008-5011 @ a03cd7c3). Un gestionnaire de bus error marque
    // $BAD, le chemin normal $600D.
    for (int write = 0; write < 2; ++write) {
        Machine falcon(1u << 20, CpuCore::Moira, MachineType::Falcon);
        const auto path = makeTos(write ? "falcon-fdcw.img" : "falcon-fdcr.img", 512 * 1024, 0x0404, 0xE00000);
        const uint16_t program[] = {
            0x4FF9, 0x0000, 0x8000,               // LEA $8000,A7
            0x7000, 0x4E7B, 0x0801,               // MOVEQ #0,D0 ; MOVEC D0,VBR
            0x41FA, 0x0014,                       // LEA handler(PC),A0
            0x21C8, 0x0008,                       // MOVE.L A0,$8.W
            uint16_t(write ? 0x11C1 : 0x1238), 0x8606,   // MOVE.B D1,$8606.W | MOVE.B $8606.W,D1
            0x21FC, 0x0000, 0x600D, 0x0900,       // MOVE.L #$600D,$900.W
            0x60FE,
            0x21FC, 0x0000, 0x0BAD, 0x0900,       // handler : MOVE.L #$BAD,$900.W
            0x60FE
        };
        std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
        image.seekp(0x30);
        for (uint16_t word : program) {
            image.put(static_cast<char>(word >> 8));
            image.put(static_cast<char>(word));
        }
        image.close();
        falcon.loadTos(path);
        falcon.reset();
        falcon.cpu.run(2000);
        checkHex(write ? "Falcon : écriture octet $FF8606 en bus error" : "Falcon : lecture octet $FF8606 sans bus error",
                 falcon.bus.read32(0x900), write ? 0xBAD : 0x600D);
    }
    // Lot H : MC68882 optionnelle. [B] Service Guide C303062-001 § 1. FNOP sans FPU =
    // exception Line-F (vecteur 11, $2C) → $BAD ; avec FPU → $600D.
    for (int fpu = 0; fpu < 2; ++fpu) {
        Machine falcon(1u << 20, CpuCore::Moira, MachineType::Falcon);
        const auto path = makeTos(fpu ? "falcon-fpu1.img" : "falcon-fpu0.img", 512 * 1024, 0x0404, 0xE00000);
        const uint16_t program[] = {
            0x4FF9, 0x0000, 0x8000,               // LEA $8000,A7
            0x7000, 0x4E7B, 0x0801,               // MOVEQ #0,D0 ; MOVEC D0,VBR
            0x41FA, 0x0014,                       // LEA handler(PC),A0
            0x21C8, 0x002C,                       // MOVE.L A0,$2C.W (Line-F)
            0xF280, 0x0000,                       // FNOP
            0x21FC, 0x0000, 0x600D, 0x0900,       // MOVE.L #$600D,$900.W
            0x60FE,
            0x21FC, 0x0000, 0x0BAD, 0x0900,       // handler
            0x60FE
        };
        std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
        image.seekp(0x30);
        for (uint16_t word : program) {
            image.put(static_cast<char>(word >> 8));
            image.put(static_cast<char>(word));
        }
        image.close();
        falcon.loadTos(path);
        falcon.bus.setFpuPresent(fpu != 0);
        falcon.reset();
        falcon.cpu.run(2000);
        checkHex(fpu ? "Falcon : FNOP avec MC68882" : "Falcon : FNOP sans FPU en Line-F",
                 falcon.bus.read32(0x900), fpu ? 0x600D : 0xBAD);
    }
    {
        Bus bus14(14u << 20, MachineType::Falcon);
        const uint32_t top = 0xE00000;
        checkHex("Falcon 14 Mio : straps VGA", bus14.read8(0xFF8006), 0xA6);
        bus14.write16(0x400000, 0x1234);
        bus14.dmaWrite8(0xC00000, 0xAB);
        checkHex("Falcon 14 Mio : banques distinctes", bus14.dmaRead8(0x400000), 0x12);
        checkHex("Falcon 14 Mio : alias CPU 24 bits", bus14.read8(0x12C00000), 0xAB);
        bus14.write16(top-2, 0xCAFE);
        checkHex("Falcon 14 Mio : dernier mot", bus14.peek16(top-2), 0xCAFE);
        checkBool("Falcon 14 Mio : dernier mot acquitté", bus14.busFaultN(top-2, 2, true), false);
        checkBool("Falcon 14 Mio : pointeur hôte jusqu’en fin de RAM", bus14.hostRamPtr(top-2, 2) != nullptr, true);
        checkBool("Falcon 14 Mio : borne ROM", bus14.hostRamPtr(top-2, 3) == nullptr, true);
    }
    {
        Machine tt(10u << 20, CpuCore::Moira, MachineType::Tt);
        tt.bus.write32(0x009FFFFC, 0x12345678);
        checkHex("TT 10 Mio : dernier mot long, alias haut", tt.bus.read32(0xFF9FFFFC), 0x12345678);
        tt.bus.dmaWrite8(0x00800100, 0x42);
        checkHex("TT 10 Mio : accès DMA à la RAM de la carte mère", tt.bus.read8(0x800100), 0x42);
        checkHex("TT 10 Mio : le DMA ne se replie pas sur la RAM basse", tt.bus.read8(0x100), 0);
        checkBool("TT 10 Mio : fin de ST-RAM", tt.bus.busFault(0x00A00000), true);
        tt.bus.write8(0xFF8903, 0x80);
        checkHex("TT : adresse audio sur 24 bits", tt.bus.read8(0xFF8903), 0x80);
    }
    // Sonde redistribuable : reset par la ROM, MOVEC du 68030, FMOVE du 68882
    // et transfert long non aligné en TT-RAM, à travers l'adaptateur réel.
    {
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        tt.cpu.setSr(0x2700);
        // [A] FNV-1a des réponses du TT aux lectures octet et mot des sondes
        // buserr_{b,w}.s (résultats archivés dans Hatari 36a8acf0).
        const uint32_t expected[] = {0xE7A93AE4u, 0xF3CFB343u};
        for (unsigned width = 1; width <= 2; ++width) {
            uint32_t hash = 2166136261u;
            for (uint32_t addr = 0xFF8000; addr < 0x1000000 - width; addr += width)
                hash = (hash ^ tt.bus.busFaultN(addr, width, false)) * 16777619u;
            checkHex("TT : décodage MMIO du relevé matériel", hash, expected[width - 1]);
        }
        const auto path = makeTos("tt-probe.img", 512 * 1024, 0x0306, 0xE00000);
        const uint16_t words[] = {
            0x7000, 0x4E7B, 0x0801,         // MOVEQ #0,D0 ; MOVEC D0,VBR
            0x702A, 0xF200, 0x4000,         // MOVEQ #42,D0 ; FMOVE.L D0,FP0
            0xF201, 0x6000,                 // FMOVE.L FP0,D1
            0x23C1, 0x0100, 0x0801,         // MOVE.L D1,$01000801
            0x2439, 0x0100, 0x0801,         // MOVE.L $01000801,D2
            0x23C2, 0x0000, 0x0900,         // MOVE.L D2,$900
            0x60FE                          // BRA.S *
        };
        {
            std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
            image.seekp(0x30);
            for (const uint16_t word : words) {
                image.put(static_cast<char>(word >> 8));
                image.put(static_cast<char>(word));
            }
        }
        checkBool("TT : TT-RAM absente au démarrage", tt.bus.busFault(0x01000801u), true);
        checkBool("TT : extension Fast RAM 4 Mio", tt.setTtRamSize(4u << 20), true);
        checkBool("TT : ROM de la sonde", tt.loadTos(path), true);
        tt.reset();
        tt.bus.write8(0x804, 0xA5);
        tt.cpu.run(2000);
        checkBool("TT : sonde 68030 + 68882 terminée", tt.cpu.halted(), false);
        checkHex("TT : résultat du programme en ST-RAM", tt.bus.read32(0x900), 42);
        checkHex("TT : résultat non aligné en TT-RAM", tt.bus.read8(0x01000804), 42);
        checkHex("TT : la TT-RAM ne replie pas sur la ST-RAM", tt.bus.read8(0x804), 0xA5);
        checkHex("TT : miroir haut de la ST-RAM", tt.bus.read8(0xFF000804), 0xA5);
        checkBool("TT : pas de miroir au-delà de la Fast RAM", tt.bus.busFault(0x02000801u), true);

        // Reprendre après FMOVE.L D0,FP0, avant la copie de FP0 vers D1.
        // Le reset vide le coprocesseur et les deux banques sont modifiées.
        tt.hardReset();
        tt.bus.write8(0x01001000, 0x5A);
        tt.cpu.setBreakpoint(0xE0003C);
        tt.runFrame();
        checkHex("TT : arrêt après chargement de FP0", tt.cpu.breakpointHitAddr(), 0xE0003C);
        tt.cpu.clearAllBreakpoints();
        tt.cpu.clearBreakpointHit();
        std::vector<uint8_t> checkpoint;
        checkBool("TT : sauvegarde du 68882 et TT-RAM", tt.saveState(checkpoint), true);
        tt.hardReset();
        if (!checkpoint.empty()) {
            checkBool("TT : reprise après reset du 68882", tt.loadState(checkpoint.data(), checkpoint.size()), true);
            tt.runFrame();
            checkHex("TT : FP0 restauré, lu par le programme", tt.bus.read32(0x900), 42);
            checkHex("TT : banque rapide restaurée", tt.bus.read8(0x01001000), 0x5A);
            tt.setTtRamSize(0);
            tt.bus.write32(0x900, 0x12345678);
            checkBool("TT : refus d’une extension différente", tt.loadState(checkpoint.data(), checkpoint.size()), false);
            checkHex("TT : refus avant mutation de la RAM", tt.bus.read32(0x900), 0x12345678);
            tt.setTtRamSize(4u << 20);
            tt.bus.setTtHdFloppy(false);
            checkBool("TT : refus d’un état pris avec un lecteur HD", tt.loadState(checkpoint.data(), checkpoint.size()), false);
            checkHex("TT : refus du lecteur incompatible avant mutation de la RAM", tt.bus.read32(0x900), 0x12345678);
            tt.bus.setTtHdFloppy(true);
        }

        // [C] TOS 3.06 UK : CRP dans la page système, puis RTE en mode utilisateur.
        const auto mmuPath = makeTos("tt-pmmu.img", 512 * 1024, 0x0306, 0xE00000);
        {
            std::fstream image(mmuPath, std::ios::binary | std::ios::in | std::ios::out);
            auto writeWords = [&](std::streamoff offset, std::initializer_list<uint16_t> words) {
                image.seekp(offset);
                for (const uint16_t word : words) {
                    image.put(static_cast<char>(word >> 8));
                    image.put(static_cast<char>(word));
                }
            };
            writeWords(0x30, {
                0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
                0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8 (BERR)
                0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // Descripteur identité à $700
                0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE $E00300,CRP
                0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE $E00308,TC
                0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // Efface U/M après l'amorçage
                0x23FC, 0x00E0, 0x0240, 0x0000, 0x0084, // Vecteur TRAP #1
                0x23FC, 0xAABB, 0xCCDD, 0x0000, 0x0940, // Valeur initiale
                0x203C, 0x0000, 0x2100, 0x4E7B, 0x0002, // CACR : ED + WA
                0x2039, 0x0000, 0x0940,                 // Charge l'entrée superviseur
                0x4267,                                 // CLR.W -(A7) (format 0)
                0x2F3C, 0x00E0, 0x0100,                 // MOVE.L #$E00100,-(A7)
                0x3F3C, 0x0700,                         // MOVE.W #$0700,-(A7)
                0x4E73                                  // RTE (FC utilisateur programme)
            });
            writeWords(0x100, {
                0x23FC, 0x0123, 0x4567, 0x0000, 0x0910, // MOVE.L #$01234567,$910
                0x33FC, 0x0020, 0x0000, 0x0942,         // Écriture mot utilisateur, tag miss
                0x4E41,                                 // TRAP #1 (lecteur superviseur)
                0x2039, 0x0000, 0x0700,                 // MOVE.L $700,D0 (doit fauter)
                0x60FE
            });
            writeWords(0x240, {
                0x2039, 0x0000, 0x0940,                 // MOVE.L $940,D0
                0x23C0, 0x0000, 0x0960,                 // MOVE.L D0,$960
                0x4E73
            });
            writeWords(0x200, {
                0x302F, 0x000A,                         // MOVE.W 10(A7),D0 (SSW)
                0x33C0, 0x0000, 0x0914,                 // MOVE.W D0,$914
                0x202F, 0x0010,                         // MOVE.L 16(A7),D0 (adresse)
                0x23C0, 0x0000, 0x0918,                 // MOVE.L D0,$918
                0x60FE
            });
            writeWords(0x300, {0x8000, 0x0002, 0x0000, 0x0700, 0x80F0, 0x4445});
        }
        checkBool("TT : ROM de la sonde PMMU", tt.loadTos(mmuPath), true);
        tt.reset();
        tt.cpu.run(2000);
        checkHex("TT : RTE exécute le programme utilisateur", tt.bus.read32(0x910), 0x01234567);
        checkHex("TT : le parcours physique renseigne U et M", tt.bus.read32(0x700), 0x19);
        checkHex("TT : lecture logicielle protégée en FC1", tt.bus.read16(0x914), 0x0141);
        checkHex("TT : adresse de la faute utilisateur", tt.bus.read32(0x918), 0x700);
        checkHex("TT : WA invalide l'entrée superviseur après écriture mot utilisateur",
                 tt.bus.read32(0x960), 0xAABB0020);

        // [C] TOS 3.06 UK, $E01630 : attente du bit Timer C du second MFP.
        // Les décomptes et les registres pending des deux MC68901 sont indépendants.
        // [B] MCU du TT : registre de la cartouche et adresse DMA de 24 bits (sources : Bus.hpp, Fdc.cpp).
        checkBool("TT : cartouche en $FA0000", tt.bus.busFault(0x00FA0000), false);
        checkBool("TT : $D80000 vide", tt.bus.busFault(0x00D80000), true);
        tt.bus.write8(0xFFFF9000, 0x01);
        checkHex("TT : $FF9000 relu", tt.bus.read8(0xFFFF9000), 0xFD);
        checkBool("TT : cartouche déplacée en $D80000", tt.bus.busFault(0x00D80000), false);
        checkBool("TT : $FA0000 vide", tt.bus.busFault(0x00FA0000), true);
        tt.bus.write8(0xFFFF9000, 0x00);
        tt.bus.write8(0xFFFF8609, 0xAA);
        checkHex("TT : $FF8609 garde huit bits", tt.bus.read8(0xFFFF8609), 0xAA);
        tt.bus.write8(0xFFFF8609, 0x00);
        tt.bus.write8(0xFFFFFA09, 0x20);
        tt.bus.write8(0xFFFFFA89, 0x20);
        tt.bus.write8(0xFFFFFA23, 9);
        tt.bus.write8(0xFFFFFAA3, 1);
        tt.bus.write8(0xFFFFFA1D, 0x10);
        tt.bus.write8(0xFFFFFA9D, 0x10);
        const auto start = tt.sched.now();
        const auto second = tt.sched.rawCyclesUntil(Scheduler::TT_TIMER_C);
        const auto primary = tt.sched.rawCyclesUntil(Scheduler::TIMER_C);
        checkBool("TT : les deux Timer C ont des échéances distinctes", second > 0 && primary > second, true);
        if (second > 0 && primary > second) {
            tt.sched.runTo(start + second);
            checkHex("TT : Timer C du second MFP en attente", tt.bus.read8(0xFFFFFA8D) & 0x20, 0x20);
            checkHex("TT : Timer C principal encore actif", tt.bus.read8(0xFFFFFA0D) & 0x20, 0);
            tt.mfpTt.reset();
            tt.sched.runTo(start + primary);
            checkHex("TT : Timer C principal après reset du second MFP", tt.bus.read8(0xFFFFFA0D) & 0x20, 0x20);
            checkHex("TT : pending du second MFP remis à zéro", tt.bus.read8(0xFFFFFA8D) & 0x20, 0);
        }
    }

    {
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        const auto path = makeTos("tt-irq.img", 512 * 1024, 0x0306, 0xE00000);
        auto writeRom = [&](int offset, std::initializer_list<uint16_t> words) {
            std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
            image.seekp(offset);
            for (uint16_t word : words) {
                image.put(static_cast<char>(word >> 8));
                image.put(static_cast<char>(word));
            }
        };
        writeRom(0x30, {0x2E7C, 0x001F, 0x0000,               // pile superviseur en ST-RAM
                        0x13FC, 0x0000, 0xFFFF, 0x8961,       // sélection secondes
                        0x13F9, 0xFFFF, 0x8963, 0, 0x945,      // lecture secondes
                        0x13FC, 0x0009, 0xFFFF, 0x8961,        // sélection année
                        0x13F9, 0xFFFF, 0x8963, 0, 0x946,      // lecture année
                        0x46FC, 0x2000, 0x60FE});             // SR sans masque, boucle

        // Chaque vecteur inscrit son rang d'exécution. Le premier lit en plus
        // le registre C de la RTC pour relâcher /IRQ à sa source.
        writeRom(0x100, {0x5239, 0, 0x940, 0x13F9, 0, 0x940, 0, 0x941,
                        0x13FC, 0x000C, 0xFFFF, 0x8961,
                        0x13F9, 0xFFFF, 0x8963, 0, 0x944, 0x4E73});
        writeRom(0x140, {0x5239, 0, 0x940, 0x13F9, 0, 0x940, 0, 0x942, 0x4E73});
        writeRom(0x180, {0x5239, 0, 0x940, 0x13F9, 0, 0x940, 0, 0x943,
                        0x13FC, 0x0028, 0xFFFF, 0x8C85, 0x13FC, 0x0038, 0xFFFF, 0x8C85,
                        0x4E73});
        writeRom(0x1C0, {0x5239, 0, 0x947, 0x13FC, 0, 0xFFFF, 0x8E07, 0x4E73});
        checkBool("TT IRQ : ROM chargée", tt.loadTos(path), true);
        tt.reset();
        auto wr = [&](uint32_t address, uint8_t value) { tt.bus.write8(address, value); };
        auto rd = [&](uint32_t address) { return tt.bus.read8(address); };
        auto rtcWrite = [&](uint8_t reg, uint8_t value) { wr(0xFFFF8961, reg); wr(0xFFFF8963, value); };
        auto sccWrite = [&](uint32_t address, uint8_t reg, uint8_t value) {
            wr(address, reg); wr(address, value);
        };
        tt.rtc.setDateTime({58, 59, 23, 2, 31, 12, 44});
        tt.bus.write32(4 * 0x5E, 0xE00100); // RTC -> GPIP6, MFP-2, source 14
        tt.bus.write32(4 * 0x46, 0xE00140); // ACIA -> GPIP4, MFP-ST, source 6
        tt.bus.write32(4 * 0xA0, 0xE00180); // SCC canal B, TX vide
        tt.bus.write32(4 * 27, 0xE001C0);   // autovecteur IRQ3
        wr(0xFFFFFA97, 0x50); wr(0xFFFFFA87, 0x40); wr(0xFFFFFA93, 0x40);
        wr(0xFFFFFA17, 0x40); wr(0xFFFFFA09, 0x40); wr(0xFFFFFA15, 0x40);
        sccWrite(0xFFFF8C81, 2, 0xA0);
        sccWrite(0xFFFF8C81, 9, 0x08);
        sccWrite(0xFFFF8C85, 1, 0x02);
        sccWrite(0xFFFF8C85, 5, 0x08);
        wr(0xFFFF8C87, 0x55); // TDR -> TSR, demande TX empty
        rtcWrite(11, 0x46); rtcWrite(10, 0x23); // périodique 8192 Hz
        tt.mfp.raise(Mfp::SRC_ACIA);
        wr(0xFFFF8E01, 0x60); // masque système sans effet sur SCC / MFP
        tt.cpu.run(1300);
        tt.sched.syncTo(tt.cpu.busClockOfInstance());
        checkHex("TT RTC : le 68030 lit les secondes binaires", rd(0x945), 58);
        checkHex("TT RTC : le 68030 lit l’année depuis 1968", rd(0x946), 56);
        checkHex("TT IRQ : demandes SCC et MFP visibles avant masque", rd(0xFFFF8E0F) & 0x60, 0x60);
        checkHex("TT IRQ : masque système sans effet sur les niveaux 5 et 6", rd(0x940), 0);
        checkHex("TT RTC : /IRQ bas sur GPIP6", rd(0xFFFFFA81) & 0x40, 0);
        // Désactiver le rythme rapide sans effacer le drapeau PF qui attend son IACK.
        rtcWrite(10, 0x20);
        wr(0xFFFF8E0D, 0x60);
        tt.cpu.run(1500);
        tt.sched.syncTo(tt.cpu.busClockOfInstance());
        checkHex("TT IRQ : le MFP-2 fournit en premier son vecteur", rd(0x941), 1);
        checkHex("TT IRQ : le MFP-ST fournit le prochain vecteur", rd(0x942), 2);
        checkHex("TT IRQ : le SCC fournit un vecteur de niveau 5", rd(0x943), 3);
        checkHex("TT RTC : le 68030 lit IRQF et PF dans C", rd(0x944), 0xC0);
        checkHex("TT RTC : la lecture de C relâche GPIP6", rd(0xFFFFFA81) & 0x40, 0x40);
        wr(0xFFFF8961, 12);
        checkHex("TT RTC : C effacé après lecture", rd(0xFFFF8963), 0);
        wr(0xFFFF8E07, 1);
        checkHex("TT SCU : le masque système retient la sortie IRQ3", rd(0xFFFF8E0F) & 8, 0);
        wr(0xFFFF8E01, 8);
        checkHex("TT SCU : IRQ3 rebouclée sur le VME", rd(0xFFFF8E0F) & 8, 8);
        tt.cpu.run(150);
        tt.sched.syncTo(tt.cpu.busClockOfInstance());
        checkHex("TT SCU : le masque VME retient le retour IRQ3", rd(0x947), 0);
        wr(0xFFFF8E0D, 8);
        tt.cpu.run(200);
        tt.sched.syncTo(tt.cpu.busClockOfInstance());
        checkHex("TT SCU : IRQ3 autovectorisée", rd(0x947), 1);
        checkHex("TT SCU : IRQ3 relâchée par l’invité", rd(0xFFFF8E0F) & 8, 0);
        sccWrite(0xFFFF8C81, 9, 0xC0); // remet les deux canaux au repos
        sccWrite(0xFFFF8C85, 4, 4);    // asynchrone, 1 bit stop, horloge x1
        sccWrite(0xFFFF8C85, 5, 0x68); // émission 8 bits
        // [B] Schéma TT030/32 C301762-001 f. 9 : RTxCB = TCCLK (Timer C du MFP-TT).
        sccWrite(0xFFFF8C85, 11, 0);   // émission cadencée par /RTxCB
        wr(0xFFFF8C87, 0xA5);
        checkBool("TT SCC : émission sur RTxCB en attente sans Timer C",
                  tt.sched.rawCyclesUntil(Scheduler::SCC_TX_B) <= 0, true);
        wr(0xFFFFFAA3, 1); wr(0xFFFFFA9D, 0x10);
        const auto charCycles = (80 * neost::pacing::cpuHzInt() + 2457599) / 2457600;
        checkBool("TT SCC : RTxCB cadencée par le Timer C du MFP-TT",
                  tt.sched.rawCyclesUntil(Scheduler::SCC_TX_B) == charCycles, true);
        tt.bus.write32(0xFFFF8960, 0x003F005A);
        checkHex("TT RTC : écriture longue adresse/donnée", rd(0xFFFF8963), 0x5A);
        checkHex("TT RTC : index en écriture seule", rd(0xFFFF8961), 0xFF);
        tt.reset();
        checkHex("TT RTC : la remise à zéro à chaud conserve l’index", rd(0xFFFF8963), 0x5A);
        tt.hardReset();
        wr(0xFFFF8961, 63);
        checkHex("TT RTC : RAM sur pile après remise sous tension", rd(0xFFFF8963), 0x5A);
        tt.rtc.setDateTime({5, 0, 12, 4, 1, 1, 46});
        tt.rtc.getDateTime();
        tt.sched.runTo(tt.sched.now() + 3LL * neost::pacing::cpuHzInt());
        const auto beforeSwitch = tt.rtc.getDateTime();
        tt.reconfigure(4u << 20, CpuCore::Moira, MachineType::MegaSte);
        checkHex("TT vers Mega STE : aucun double comptage", tt.rtc.getDateTime().sec, beforeSwitch.sec);
        tt.rtc.setSecondCycles(100);
        tt.sched.runTo(tt.sched.now() + 300);
        tt.reconfigure(2u << 20, CpuCore::Moira, MachineType::Tt);
        checkHex("Mega STE vers TT : secondes écoulées conservées", tt.rtc.getDateTime().sec, beforeSwitch.sec + 3);
    }

    {
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        const auto path = makeTos("tt-timeout.img", 512 * 1024, 0x0306, 0xE00000);
        {
            std::fstream image(path, std::ios::binary | std::ios::in | std::ios::out);
            image.seekp(0x30);
            for (uint16_t word : {0x2E7C, 0x001F, 0x0000, // MOVEA.L #$1F0000,A7
                                  0x2079, 0x0000, 0x0900, // MOVEA.L $900,A0
                                  0x1080, 0x60FE}) {      // MOVE.B D0,(A0) ; BRA.S *
                image.put(static_cast<char>(word >> 8));
                image.put(static_cast<char>(word));
            }
            image.seekp(0x100);
            image.put(0x60); image.put(static_cast<char>(0xFE));
        }
        checkBool("TT SCU : ROM de la sonde /BERR", tt.loadTos(path), true);
        auto measureFault = [&](uint32_t target) {
            tt.reset();
            tt.bus.write32(8, 0x00E00100);
            tt.bus.write32(0x900, target);
            tt.cpu.run(1); tt.cpu.run(1);
            const auto before = tt.cpu.busClockOfInstance();
            tt.cpu.run(1);
            return tt.cpu.busClockOfInstance() - before;
        };
        const auto protectedCycles = measureFault(0x00E00000);
        checkHex("TT SCU : écriture ROM refusée via vecteur 2", tt.cpu.pc(), 0x00E00100);
        const auto timeoutCycles = measureFault(0x00600000);
        checkHex("TT SCU : accès sans réponse via vecteur 2", tt.cpu.pc(), 0x00E00100);
        // Les deux mesures comprennent l'empilement de la trame en ST-RAM (créneaux de
        // 250 ns, NeostMoira::bus030Cycle) ; seule l'attente du SCU les sépare.
        checkBool("TT SCU : refus de protection sans attente de bus", protectedCycles < timeoutCycles - 120, true);
        checkInt("TT SCU : expiration à 16 µs sans réponse", long(timeoutCycles - protectedCycles), 128);
    }

    // Cartouches.
    auto makeCart = [&](const char* name, std::size_t size, std::size_t magicAt) {
        std::vector<uint8_t> d(size, 0);
        if (magicAt + 4 <= size) { d[magicAt] = 0xAB; d[magicAt + 1] = 0xCD; d[magicAt + 2] = 0xEF; d[magicAt + 3] = 0x42; }
        const fs::path p = dir / name;
        std::ofstream(p, std::ios::binary).write(reinterpret_cast<const char*>(d.data()),
                                                 static_cast<std::streamsize>(d.size()));
        return p.string();
    };
    checkBool(".STC (0x20004 o) acceptée", bus.loadCart(makeCart("c.stc", 0x20004, 4)), true);
    checkInt ("… 128 Ko posés", long(bus.cart.size()), 0x20000L);
    checkHex ("… en-tête factice sauté : magic à $FA0000",
              (unsigned(bus.cart[0]) << 24) | (unsigned(bus.cart[1]) << 16) |
              (unsigned(bus.cart[2]) << 8) | bus.cart[3], 0xABCDEF42u);
    checkBool("128 Ko brut accepté", bus.loadCart(makeCart("c.bin", 0x20000, 0)), true);
    checkBool("0x20005 o refusé",    bus.loadCart(makeCart("c5.bin", 0x20005, 4)), false);
    checkInt ("… la cartouche précédente reste (128 Ko)", long(bus.cart.size()), 0x20000L);
    checkBool("fichier vide refusé", bus.loadCart(makeCart("c0.bin", 0, 0)), false);
    checkBool("fichier absent refusé", bus.loadCart((dir / "absent.stc").string()), false);
    checkInt ("… la cartouche précédente reste toujours", long(bus.cart.size()), 0x20000L);
    // Image brute quelconque plus courte que la fenêtre (ici 40 octets) : posée telle
    // quelle à $FA0000, le reste du port lit $FF comme un port vide. [D] Hatari
    // cart.c:117 @ f0736b24 (memset $FF de la fenêtre, puis copie de l'image).
    checkBool("image brute de 40 o acceptée", bus.loadCart(makeCart("c40.bin", 40, 0)), true);
    checkHex ("… magic lu à $FA0000 par le bus",
              (unsigned(bus.read8(0xFA0000)) << 24) | (unsigned(bus.read8(0xFA0001)) << 16) |
              (unsigned(bus.read8(0xFA0002)) << 8) | bus.read8(0xFA0003), 0xABCDEF42u);
    checkHex ("… dernier octet de l'image ($FA0027)", bus.read8(0xFA0027), 0x00u);
    checkHex ("… au-delà de l'image : $FF ($FA0028)", bus.read8(0xFA0028), 0xFFu);
    checkHex ("… /ROM3 vide : $FF ($FB0000)", bus.read8(0xFB0000), 0xFFu);
    bus.ejectCart();
    fs::remove_all(dir, ec);
}

// [interne] Le routage du bureau peut réserver Alt droit au tir, ou transmettre
// les deux Alt au ST. Seule la dernière touche physique transmise libère Alt.
static void testStKeysHeld() {
    neost::stkeys::HeldKeys<2> held;
    constexpr int left = 0, right = 1;
    constexpr uint8_t alt = 0x38;
    checkBool("Alt gauche transmis", held.press(left, alt), true);
    checkHex("relâcher le tir ne libère pas Alt gauche", held.release(right), 0);
    checkHex("relâcher Alt gauche envoie son BREAK", held.release(left), alt);
    checkBool("Alt droit transmis avant la bascule de mode", held.press(right, alt), true);
    checkBool("Alt gauche également tenu, sans second MAKE", held.press(left, alt), false);
    checkHex("Alt droit relâché après la bascule, Alt gauche reste tenu", held.release(right), 0);
    checkHex("dernier Alt relâché", held.release(left), alt);
    checkBool("Alt droit transmis seul", held.press(right, alt), true);
    checkHex("BREAK même si le tir a pris la touche depuis le MAKE", held.release(right), alt);

    // Android : la page clavier maintient Espace quatre trames. Son relâchement
    // peut tomber pendant l'appui sur la barre physique, ou dans l'ordre inverse.
    constexpr int clavier = 0, tactile = 1;
    constexpr uint8_t espace = 0x39;
    for (int premier : {clavier, tactile}) {
        const int second = premier == clavier ? tactile : clavier;
        checkBool("Android : premier Espace transmis", held.press(premier, espace), true);
        checkBool("Android : second Espace tenu", held.press(second, espace), false);
        checkHex("Android : fin de l'injection, barre physique tenue", held.release(tactile), 0);
        checkHex("Android : dernier Espace relâché", held.release(clavier), espace);
    }

    neost::stkeys::DesktopKeyboard<128> bureau;
    for (uint8_t sc : {0x1D, 0x39}) {  // Ctrl collant et Espace tenu à la souris
        checkHex("bureau : appui physique", bureau.physical(sc, sc, true), sc);
        checkHex("bureau : même touche sur la photo", bureau.onScreen(sc, true), 0);
        checkHex("bureau : fermer la photo conserve la touche physique", bureau.onScreen(sc, false), 0);
        checkHex("bureau : dernier relâchement physique", bureau.physical(sc, 0, false), sc);
        checkHex("bureau : appui à la souris", bureau.onScreen(sc, true), sc);
        checkHex("bureau : même touche physique", bureau.physical(sc, sc, true), 0);
        checkHex("bureau : relâchement physique conserve la touche de la photo", bureau.physical(sc, 0, false), 0);
        checkHex("bureau : dernier relâchement de la photo", bureau.onScreen(sc, false), sc);
    }
}

// ---------------------------------------------------------------------------
//  Clavier : tables SYMBOLIQUES par pays du TOS (gui/StKeysSymbolic).
//  [D] Hatari src/sdl/keymap.c:265-420 et 963-1001 @ f0736b24. Jusqu'au
//  2026-11-12 seuls US/DE/FR/UK étaient portés : un TOS tchèque laissait y/z
//  croisés, un TOS italien envoyait « à » en $0B (le 0 du ST)… Chaque cas
//  ci-dessous échoue sans les tables ES/IT/SE/CH/NO/DK/NL/CZ.
// ---------------------------------------------------------------------------
static void testStKeysCountries() {
    using namespace neost::stkeys;
    std::printf("clavier : tables symboliques par pays du TOS\n");
    // En-tête ROM minimal : os_conf ($1C) = pays << 1 (bit 0 = PAL, ignoré).
    auto pays = [](int code) {
        std::vector<uint8_t> rom(0x40, 0);
        const int w = (code << 1) | 1;
        rom[0x1C] = uint8_t(w >> 8);
        rom[0x1D] = uint8_t(w & 0xFF);
        setCountryFromTos(rom);
    };
    struct Cas { int pays; uint32_t cp; unsigned st; const char* what; };
    static const Cas cas[] = {
        {15, 'y', 0x2C, "CZ : y -> $2C (QWERTZ)"},
        {15, 'z', 0x15, "CZ : z -> $15 (QWERTZ)"},
        {15, 233, 0x0B, "CZ : é -> $0B"},
        {15, 345, 0x06, "CZ : ř -> $06 (latin étendu, table par défaut)"},
        { 5, 224, 0x28, "IT : à -> $28"},
        { 5, '\'', 0x0C, "IT : ' -> $0C"},
        { 8, 233, 0x27, "CH-DE : é -> $27"},
        { 7, 232, 0x1A, "CH-FR : è -> $1A (même table que CH-DE)"},
        { 4, '-', 0x0C, "ES : - -> $0C"},
        { 4, 231, 0x29, "ES : ç -> $29"},
        {14, '-', 0x0C, "NL : - -> $0C"},
        {14, '\\', 0x60, "NL : \\ -> $60"},
        { 6, '+', 0x0C, "SE : + -> $0C"},
        {10, '+', 0x0C, "FI : + -> $0C (table SE)"},
        {12, '+', 0x0C, "DK : + -> $0C"},
        {12, 248, 0x28, "DK : ø -> $28"},
        {11, 248, 0x27, "NO : ø -> $27"},
        // Témoins : les quatre pays déjà portés ne bougent pas, et un pays sans
        // table chez Hatari (TR = 9) ou EmuTOS multilingue retombe sur le défaut.
        { 1, 'y', 0x2C, "DE : y -> $2C"},
        { 2, 'a', 0x10, "FR : a -> $10"},
        { 0, '-', 0x0C, "US : - -> $0C"},
        { 9, '-', 0x35, "TR : - -> $35 (défaut)"},
        {127, 'y', 0x15, "EmuTOS multilingue : y -> $15 (défaut)"},
    };
    for (const Cas& c : cas) {
        pays(c.pays);
        checkHex(c.what, symbolicForCountry(c.cp), c.st);
    }
    // Décodage UTF-8 des noms de touches à deux octets du latin étendu A.
    checkHex("utf8First(\"ř\") = U+0159", utf8First("\xC5\x99"), 0x159);
}

static void testInterfaceZoom() {
    using namespace neost::appconfig;
    checkBool("zoom initial : écran 1080p", neost::uiScale::initial(1920, 1080) == 1.0f, true);
    checkBool("zoom initial : écran 3450 × 1491", neost::uiScale::initial(3450, 1491) == 1.4f, true);
    checkBool("zoom initial : écran 4K", neost::uiScale::initial(3840, 2160) == 2.0f, true);
    Config config;
    checkBool("zoom initial : ancienne configuration sans préférence", config.uiScale == 0.0f, true);
    parseConfigLine(config, "ui_scale=2.35");
    std::ostringstream saved;
    writeConfigKeys(saved, config, true);
    std::istringstream input(saved.str());
    Config restored;
    for (std::string line; std::getline(input, line);) parseConfigLine(restored, line);
    checkBool("zoom : préférence et précision gardées au redémarrage", restored.uiScale == 2.35f, true);
    parseConfigLine(restored, "ui_scale=7");
    checkBool("zoom : maximum 600 %", restored.uiScale == neost::uiScale::kMax, true);
}

static void testConfigParser() {
    using namespace neost::appconfig;
    std::printf("neost.cfg (analyse / écriture)\n");
    {
        Config saved;
        saved.libraryFavorites = {"hd/Compilation; II.zip", "carts/Test.rom "};
        saved.libraryRecent = {"hd/Disc.cue", "disks/Game.st", "hd/Compilation; II.zip"};
        std::ostringstream stream;
        writeConfigKeys(stream, saved, true);
        std::istringstream input(stream.str());
        Config loaded;
        for (std::string line; std::getline(input, line);) parseConfigLine(loaded, std::move(line));
        checkBool("bibliothèque : les favoris conservent leurs chemins",
                  loaded.libraryFavorites == saved.libraryFavorites, true);
        checkBool("bibliothèque : les montages récents conservent leur ordre",
                  loaded.libraryRecent == saved.libraryRecent, true);
        std::ostringstream profile;
        writeConfigKeys(profile, saved, false);
        checkBool("bibliothèque : les profils restent indépendants des favoris et de l’historique",
                  profile.str().find("library_") == std::string::npos, true);
    }
    {
        // Wakestate du ST (wakestate=) : aller-retour, défaut 3, valeur invalide = 3, NEOST_WS
        // prioritaire pour la session mais jamais écrit, clé gardée par les profils et états.
        Config c;
        checkInt("wakestate : défaut 3", c.wakeState, 3);
        parseConfigLine(c, "wakestate=2");
        std::ostringstream out;
        writeConfigKeys(out, c, true);
        Config back;
        std::istringstream in(out.str());
        for (std::string line; std::getline(in, line);) parseConfigLine(back, line);
        checkInt("wakestate : aller-retour WS2", back.wakeState, 2);
        for (const char* bad : {"wakestate=0", "wakestate=5", "wakestate=", "wakestate=2x", "wakestate=-1"}) {
            Config d; d.wakeState = 1; parseConfigLine(d, bad);
            checkInt(bad, d.wakeState, 3);
        }
        checkInt("wakestate : configuration sans NEOST_WS", effectiveWakeState(back, 0), 2);
        checkInt("wakestate : NEOST_WS l'emporte", effectiveWakeState(back, 4), 4);
        std::ostringstream again;
        writeConfigKeys(again, back, true);
        checkBool("wakestate : NEOST_WS jamais écrit", again.str().find("\nwakestate=2\n") != std::string::npos, true);
        checkBool("wakestate : gardé par un profil", stateSetupText(back).find("wakestate=2") != std::string::npos, true);
    }
    {
        Config c;
        parseConfigLine(c, "\xef\xbb\xbfmachine=tt\r");
        checkStr("cfg audit : la première clé UTF-8 avec BOM est lue", c.machine, "tt");

        Rtc::DateTime dt{11, 22, 3, 4, 5, 6, 26};
        const bool rejectedRtc = !parseRtcConfig("1,2", dt) && dt.sec == 11 && dt.min == 22
                              && !parseRtcConfig("1,2,3,4,5,6,26 extra", dt)
                              && !parseRtcConfig("1,2,3,4,5,13,26", dt);
        checkBool("cfg audit : RTC invalide refusée sans modification", rejectedRtc, true);

        parseConfigLine(c, "volume=illisible");
        parseConfigLine(c, "mix_ym=0.25suffixe");
        parseConfigLine(c, "joydeadzone=");
        parseConfigLine(c, "crt_gamma=2.2suffixe");
        checkBool("cfg audit : flottants mal formés remplacés par leurs défauts",
                  c.volume == 1.0f && c.mixYm == 1.0f && c.joydeadzone == 0.30f
                  && c.crtParams.phosphorGamma == 1.0f, true);

        parseConfigLine(c, "audio_latency_ms=illisible");
        parseConfigLine(c, "midi_lead_ms=150ms");
        parseConfigLine(c, "midi_in_devices=Piano|12abc|piano");
        checkBool("cfg audit : entiers mal formés remplacés par leurs défauts",
                  c.audioLatencyMs == 85 && c.midiLeadMs == 30 && c.midiInDevices.size() == 1
                  && c.midiInDevices.front().channel == 0, true);
    }
    {
        Config cfg;
        cfg.falconNvram = std::string(100, 'a');
        std::ostringstream full, profile;
        writeConfigKeys(full, cfg, true);
        writeConfigKeys(profile, cfg, false);
        std::istringstream saved(full.str());
        Config restored;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(restored, line);
        checkStr("cfg : image de pile Falcon restaurée", restored.falconNvram, cfg.falconNvram);
        checkBool("profil : la NVRAM appartient à la machine", profile.str().find("falcon_nvram=") == std::string::npos, true);
    }
    {
        // Falcon (lot L) : moniteur, coprocesseur et disques IDE survivent à l'écriture ;
        // un chemin garde ses espaces de fin (clé de chemin), une valeur inconnue retombe
        // sur le défaut.
        Config cfg;
        cfg.falconMonitor = "rgb";
        cfg.fpuModel = "68881";
        cfg.ide = "disks/hd/falcon master.raw ";
        cfg.ide2 = "disks/hd/slave.raw";
        std::ostringstream out;
        writeConfigKeys(out, cfg, true);
        std::istringstream saved(out.str());
        Config restored;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(restored, line);
        checkStr("cfg : moniteur du Falcon", restored.falconMonitor, "rgb");
        checkStr("cfg : modèle du coprocesseur", restored.fpuModel, "68881");
        checkStr("cfg : IDE maître (espace de fin gardé)", restored.ide, cfg.ide);
        checkStr("cfg : IDE esclave", restored.ide2, cfg.ide2);
        Config odd;
        parseConfigLine(odd, "falcon_monitor=ecl");
        parseConfigLine(odd, "fpu_model=68040");
        checkStr("cfg : moniteur inconnu → vga", odd.falconMonitor, "vga");
        checkStr("cfg : modèle inconnu → 68882", odd.fpuModel, "68882");
        Config defaults;
        checkStr("cfg : moniteur par défaut", defaults.falconMonitor, "vga");
    }
    {
        // Sortie écoutée (page Sound) : falcon_output= et tt_output= font l'aller-retour ;
        // une valeur inconnue retombe sur la prise par défaut.
        for (const char* v : { "headphone", "monitor", "speaker" })
            for (const char* t : { "line", "speaker" }) {
                Config cfg;
                cfg.falconOutput = v;
                cfg.ttOutput = t;
                std::ostringstream out;
                writeConfigKeys(out, cfg, false);     // profil : la sortie en fait partie
                std::istringstream saved(out.str());
                Config restored;
                std::string line;
                while (std::getline(saved, line)) parseConfigLine(restored, line);
                char what[96];
                std::snprintf(what, sizeof what, "cfg : falcon_output=%s relu", v);
                checkStr(what, restored.falconOutput, v);
                std::snprintf(what, sizeof what, "cfg : tt_output=%s relu", t);
                checkStr(what, restored.ttOutput, t);
            }
        Config odd;
        parseConfigLine(odd, "falcon_output=line");
        parseConfigLine(odd, "tt_output=headphone");
        checkStr("cfg : sortie Falcon inconnue → headphone", odd.falconOutput, "headphone");
        checkStr("cfg : sortie TT inconnue → line", odd.ttOutput, "line");
        Config defaults;
        checkStr("cfg : sortie Falcon par défaut", defaults.falconOutput, "headphone");
        checkStr("cfg : sortie TT par défaut", defaults.ttOutput, "line");
    }
    {
        // TT-RAM (page Memory) : tout multiple de 4 Mio jusqu'à 1 024, comme --tt-ram ;
        // aller-retour par writeConfigKeys ; une valeur invalide retombe sur 0.
        for (int mib : { 0, 4, 16, 48, 256, 1024 }) {
            Config cfg;
            cfg.ttRamMiB = mib;
            std::ostringstream out;
            writeConfigKeys(out, cfg, true);
            std::istringstream saved(out.str());
            Config restored;
            restored.ttRamMiB = 99;
            std::string line;
            while (std::getline(saved, line)) parseConfigLine(restored, line);
            char what[64];
            std::snprintf(what, sizeof what, "cfg : tt_ram=%dm relu", mib);
            checkInt(what, restored.ttRamMiB, mib);
        }
        for (const char* bad : { "tt_ram=6m", "tt_ram=1028m", "tt_ram=-4m", "tt_ram=16", "tt_ram=m", "tt_ram=+8m" }) {
            Config odd;
            odd.ttRamMiB = 99;
            parseConfigLine(odd, bad);
            char what[64];
            std::snprintf(what, sizeof what, "cfg : %s refusé → 0", bad);
            checkInt(what, odd.ttRamMiB, 0);
        }
        checkInt("parseTtRamMiB 1024M", parseTtRamMiB("1024M"), 1024);
        checkInt("parseTtRamMiB 99999999992m", parseTtRamMiB("99999999992m"), -1);
    }
    {
        // Ordre des octets des images IDE (page Hard disks) : ide_order= et ide2_order=.
        Config cfg;
        cfg.ideOrder = "cpu";
        cfg.ide2Order = "ata";
        std::ostringstream out;
        writeConfigKeys(out, cfg, false);
        std::istringstream saved(out.str());
        Config restored;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(restored, line);
        checkStr("cfg : ide_order=cpu relu", restored.ideOrder, "cpu");
        checkStr("cfg : ide2_order=ata relu", restored.ide2Order, "ata");
        Config odd;
        parseConfigLine(odd, "ide_order=swap");
        parseConfigLine(odd, "ide2_order=");
        checkStr("cfg : ordre IDE inconnu → auto", odd.ideOrder, "auto");
        checkStr("cfg : ordre IDE vide → auto", odd.ide2Order, "auto");
        checkStr("cfg : ide= n'avale pas ide_order=", odd.ide, "");
        Config defaults;
        checkStr("cfg : ordre IDE par défaut", defaults.ideOrder, "auto");
    }
    {
        // Lecteurs de CD-ROM (page Hard disks) : ide_cd=, ide2_cd= et scsi_cd=ID:ISO, écrits
        // seulement quand le lecteur est branché ; une ISO vide = lecteur sans disque.
        Config cfg;
        cfg.ideCd[1] = true;
        cfg.ideCdIso[1] = "/cd/game disc.iso ";
        cfg.scsiCdId = 6;
        std::ostringstream out;
        writeConfigKeys(out, cfg, false);
        std::istringstream saved(out.str());
        Config restored;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(restored, line);
        checkStr("cfg : ide_cd= absent quand le maître n'est pas un lecteur",
                 restored.ideCd[0] ? "drive" : "none", "none");
        checkStr("cfg : ide2_cd= relu (lecteur esclave)", restored.ideCd[1] ? "drive" : "none", "drive");
        checkStr("cfg : ISO de ide2_cd= relue, espace final gardé", restored.ideCdIso[1], "/cd/game disc.iso ");
        checkStr("cfg : scsi_cd=6: relu (lecteur sans disque)",
                 std::to_string(restored.scsiCdId) + "|" + restored.scsiCdIso, "6|");
        checkStr("cfg : ide= n'avale pas ide_cd=", restored.ide + restored.ide2, "");
        Config odd;
        parseConfigLine(odd, "scsi_cd=7:/x.iso");
        checkStr("cfg : scsi_cd= sur l'ID de l'ordinateur → pas de lecteur", std::to_string(odd.scsiCdId), "-1");
        parseConfigLine(odd, "scsi_cd=3:/x.iso");
        checkStr("cfg : scsi_cd=3:/x.iso relu", std::to_string(odd.scsiCdId) + "|" + odd.scsiCdIso, "3|/x.iso");
        checkStr("cfg : scsi= n'avale pas scsi_cd=", odd.scsi, "");
        Config defaults;
        checkStr("cfg : pas de lecteur SCSI par défaut", std::to_string(defaults.scsiCdId), "-1");
        std::ostringstream none;
        writeConfigKeys(none, defaults, true);
        checkStr("cfg complet : aucune clé de CD-ROM sans lecteur",
                 none.str().find("_cd=") == std::string::npos ? "none" : "written", "none");
        checkStr("cfg : cd_audio= absent par défaut (line)",
                 none.str().find("cd_audio=") == std::string::npos ? defaults.cdAudio : "written", "line");
        Config cue;
        cue.scsiCdId = 4;
        cue.scsiCdIso = "/cd/mixed mode.cue";
        cue.cdAudio = "mic";
        std::ostringstream cueOut;
        writeConfigKeys(cueOut, cue, false);
        std::istringstream cueIn(cueOut.str());
        Config cueBack;
        while (std::getline(cueIn, line)) parseConfigLine(cueBack, line);
        checkStr("cfg : scsi_cd= avec une feuille .cue, cd_audio=mic relus",
                 std::to_string(cueBack.scsiCdId) + "|" + cueBack.scsiCdIso + "|" + cueBack.cdAudio,
                 "4|/cd/mixed mode.cue|mic");
        parseConfigLine(cueBack, "cd_audio=loud");
        checkStr("cfg : cd_audio= inconnu → line", cueBack.cdAudio, "line");
        // Entrée Audio In du Falcon (--cd-audio audioin) : relue telle quelle, et réécrite.
        Config ain;
        ain.cdAudio = "audioin";
        std::ostringstream ainOut;
        writeConfigKeys(ainOut, ain, false);
        std::istringstream ainIn(ainOut.str());
        Config ainBack;
        while (std::getline(ainIn, line)) parseConfigLine(ainBack, line);
        checkStr("cfg : cd_audio=audioin écrit puis relu", ainBack.cdAudio, "audioin");
    }
    {
        // Port du modem et appels entrants (page Network) : modem_port= et modem_listen=.
        Config cfg;
        cfg.modemPort = "modem2";
        cfg.modemListen = "0.0.0.0:2323";
        std::ostringstream out;
        writeConfigKeys(out, cfg, false);
        std::istringstream saved(out.str());
        Config restored;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(restored, line);
        checkStr("cfg : modem_port=modem2 relu", restored.modemPort, "modem2");
        checkStr("cfg : modem_listen relu", restored.modemListen, "0.0.0.0:2323");
        Config odd;
        parseConfigLine(odd, "modem_port=serial3");
        parseConfigLine(odd, "modem_listen=10.0.0.1:23");
        checkStr("cfg : port de modem inconnu → st", odd.modemPort, "st");
        checkStr("cfg : écoute illisible → vide", odd.modemListen, "");
        checkBool("cfg : modem= n'avale pas modem_port=", odd.modem, false);
        int port = -1; bool lo = false;
        checkBool("écoute « 2323 » lue", parseModemListen("2323", port, lo) && port == 2323 && lo, true);
        checkBool("écoute « 0.0.0.0:0 » : port libre, réseau", parseModemListen("0.0.0.0:0", port, lo) && port == 0 && !lo, true);
        checkBool("écoute « 127.0.0.1:65536 » refusée", parseModemListen("127.0.0.1:65536", port, lo), false);
        checkBool("écoute « 23a » refusée", parseModemListen("23a", port, lo), false);
        checkBool("écoute vide refusée", parseModemListen("", port, lo), false);
    }

    // --- Listes d'appareils MIDI : le piège des PROFILS ------------------------
    // parseConfigLine est partagé avec les profils nommés, qui s'appliquent PAR-DESSUS
    // la config courante. Une clé scalaire remplace ; la première version de ces listes
    // utilisait des clés RÉPÉTABLES et faisait donc un push_back — charger un profil
    // DUPLIQUAIT chaque appareil, et deux lignes de même nom partagent le même
    // ImGui::PushID, donc leurs cases se pilotaient l'une l'autre. Bug rapporté par
    // l'utilisateur (« Circuit Tracks est en double »), corrigé en revenant à
    // « une clé, une ligne, une affectation ».
    {
        Config c;
        // Nom TORDU à dessein : les trois caractères de l'encodage. Un nom d'appareil
        // peut contenir n'importe quoi — c'est l'objection qui avait fait écarter un
        // séparateur au départ, et que l'échappement lève.
        const std::string tordu = "Ac;me | Piano \\ 2";
        c.midiOutDevices = {{tordu, 0x000F, "111"}, {"Circuit Tracks MIDI", 0x0200, "-901138834"}};
        c.midiInDevices  = {{tordu, 3, "222", {}}, {"Circuit Tracks MIDI", 0, "", {}}};

        std::ostringstream os;
        writeConfigKeys(os, c, true);
        const std::string texte = os.str();

        auto rejouer = [&](Config& dst) {
            std::istringstream is(texte);
            std::string ligne;
            while (std::getline(is, ligne)) parseConfigLine(dst, ligne);
        };

        Config relu;
        rejouer(relu);
        checkBool("cfg MIDI : 2 sorties relues", relu.midiOutDevices.size() == 2, true);
        checkBool("cfg MIDI : nom à séparateurs préservé",
                  !relu.midiOutDevices.empty() && relu.midiOutDevices[0].name == tordu, true);
        checkBool("cfg MIDI : masque de canaux préservé",
                  relu.midiOutDevices.size() == 2 && relu.midiOutDevices[1].channels == 0x0200, true);
        checkBool("cfg MIDI : canal forcé préservé",
                  !relu.midiInDevices.empty() && relu.midiInDevices[0].channel == 3, true);
        // L'identifiant DOIT survivre : c'est lui qui distingue deux appareils du même
        // modèle d'un lancement à l'autre. Un négatif est un uid CoreMIDI valide.
        checkBool("cfg MIDI : identifiant unique préservé",
                  relu.midiOutDevices.size() == 2 && relu.midiOutDevices[1].uid == "-901138834", true);
        checkBool("cfg MIDI : identifiant vide préservé vide",
                  relu.midiInDevices.size() == 2 && relu.midiInDevices[1].uid.empty(), true);

        // LE test du bug : rejouer les MÊMES lignes par-dessus une config DÉJÀ remplie,
        // exactement ce que fait loadProfileInto. Les listes doivent être REMPLACÉES.
        rejouer(relu);
        checkBool("cfg MIDI : un profil REMPLACE, il n'ajoute pas (sorties)",
                  relu.midiOutDevices.size() == 2, true);
        checkBool("cfg MIDI : un profil REMPLACE, il n'ajoute pas (entrées)",
                  relu.midiInDevices.size() == 2, true);

        // Un profil qui ne déclare AUCUN appareil doit pouvoir vider le studio : la
        // ligne est donc écrite même vide (une clé absente laisserait l'ancien en place).
        Config vide;
        std::ostringstream ov;
        writeConfigKeys(ov, vide, true);
        checkBool("cfg MIDI : la liste vide est écrite (un profil peut effacer)",
                  ov.str().find("midi_out_devices=") != std::string::npos, true);
        std::istringstream iv(ov.str());
        std::string l2;
        while (std::getline(iv, l2)) parseConfigLine(relu, l2);
        checkBool("cfg MIDI : et elle efface bien", relu.midiOutDevices.empty(), true);

        // FORMAT HÉRITÉ (clés répétables du 2026-08-29 au matin) : encore LU pour qu'un
        // neost.cfg d'avant ne perde pas son studio en silence. Ce chemin n'était couvert
        // NULLE PART — et c'est justement celui qu'on ne remarque pas quand il casse,
        // puisque son seul symptôme est une liste d'appareils vide au démarrage suivant.
        // Il porte aussi l'invariant « uid vide » : l'ancien format n'en a pas, et c'est
        // App::midiLearnUids() qui le renseignera à la première ouverture réussie.
        {
            Config anc;
            for (const char* l : { "midi_out_device=Circuit Tracks",
                                   "midi_out_channels=1,2,10",
                                   "midi_in_device=Keystation 49",
                                   "midi_in_channel=3" })
                parseConfigLine(anc, l);
            checkBool("cfg MIDI hérité : la sortie est relue",
                      anc.midiOutDevices.size() == 1 &&
                      anc.midiOutDevices[0].name == "Circuit Tracks", true);
            checkBool("cfg MIDI hérité : son masque de canaux suit",
                      anc.midiOutDevices.size() == 1 &&
                      anc.midiOutDevices[0].channels == 0x0203, true);
            checkBool("cfg MIDI hérité : l'entrée est relue, avec son canal",
                      anc.midiInDevices.size() == 1 &&
                      anc.midiInDevices[0].name == "Keystation 49" &&
                      anc.midiInDevices[0].channel == 3, true);
            checkBool("cfg MIDI hérité : uid VIDE des deux côtés (l'ancien format n'en a pas)",
                      anc.midiOutDevices[0].uid.empty() && anc.midiInDevices[0].uid.empty(), true);
        }
    }

    // CRLF : un fichier passé par Windows, un éditeur ou un partage réseau. Le '\r'
    // collé faisait tomber CHAQUE clé sur son défaut, en silence (machine ST demandée,
    // STE démarrée) — et saveConfig réécrivait ensuite les '\r', rendant la panne
    // définitive. Le garde-fou est dans parseConfigLine ; il n'était testé nulle part.
    {
        Config c;
        parseConfigLine(c, "machine=megaste\r");
        parseConfigLine(c, "mem=4m\r");
        parseConfigLine(c, "rom=roms/tos206fr.img\r");
        checkStr("CRLF : machine",  c.machine, "megaste");
        checkStr("CRLF : mem",      c.mem,     "4m");
        checkStr("CRLF : rom",      c.rom,     "roms/tos206fr.img");
    }
    // Espaces de fin : même traitement que le '\r'.
    {
        Config c;
        parseConfigLine(c, "machine=ste   ");
        checkStr("espaces de fin", c.machine, "ste");
    }
    // Le rognage est exposé (trimConfigLine) parce que le HEADLESS lit le même
    // fichier avec son propre lecteur (--from-cfg). Tant que la règle y était
    // recopiée, elle a divergé : le headless ne retirait que le '\r', donc un
    // « machine=st » suivi d'une espace repartait en silence sur la machine par
    // défaut (STE) — le défaut même que le rognage GUI corrige. Une définition,
    // deux appelants ; ces cas verrouillent la définition.
    {
        auto trimmed = [](std::string s) { trimConfigLine(s); return s; };
        checkStr("trim : CRLF",            trimmed("machine=st\r"),     "machine=st");
        checkStr("trim : espaces",         trimmed("machine=st   "),    "machine=st");
        checkStr("trim : tabulations",     trimmed("machine=st\t\t"),   "machine=st");
        checkStr("trim : mélange CR+blancs", trimmed("mem=4m \t\r"),    "mem=4m");
        checkStr("trim : rien à retirer",  trimmed("mem=4m"),           "mem=4m");
        checkStr("trim : ligne vide",      trimmed(""),                 "");
        checkStr("trim : que des blancs",  trimmed("  \t\r"),           "");
        // Un blanc INTERNE appartient à la valeur (un chemin peut en contenir).
        checkStr("trim : blanc interne gardé",
                 trimmed("disk=disks/my game.st"), "disk=disks/my game.st");
        // Clés de CHEMIN (2026-11-12) : le blanc FINAL appartient lui aussi au nom —
        // « /Users/me/Games  » est un dossier légal. Le rogner changeait le dossier en
        // un dossier absent, et gemdos= était vidé en silence au démarrage suivant.
        // Seul le '\r' du CRLF part.
        checkStr("trim : chemin, blanc final gardé",
                 trimmed("gemdos=/Users/me/Games "), "gemdos=/Users/me/Games ");
        checkStr("trim : chemin, CRLF retiré, blanc gardé",
                 trimmed("disk=disks/x.st \r"), "disk=disks/x.st ");
        checkStr("trim : kiosk_romdir, blanc final gardé",
                 trimmed("kiosk_romdir=/media/roms  "), "kiosk_romdir=/media/roms  ");
    }
    // Aller-retour écriture → lecture des chemins hostiles (cas de la chasse du
    // 2026-11-12) : espace finale préservée, saut de ligne REFUSÉ à l'écriture — il
    // injectait « machine=megaste » et « mem=4m » au relu.
    {
        Config w;
        w.machine = "st"; w.mem = "512k";
        w.gemdos = "/Users/me/Games ";
        w.disk   = "/tmp/evil.st\nmachine=megaste\nmem=4m";
        w.cart   = "carts/x.stc\r";
        std::ostringstream o;
        writeConfigKeys(o, w, true);
        Config r;
        std::istringstream in(o.str());
        std::string l;
        while (std::getline(in, l)) parseConfigLine(r, l);
        checkStr("cfg : gemdos à espace finale relu intact", r.gemdos, "/Users/me/Games ");
        checkStr("cfg : chemin à saut de ligne non écrit", r.disk, "");
        checkStr("cfg : chemin à \\r non écrit", r.cart, "");
        checkStr("cfg : pas d'injection de machine=", r.machine, "st");
        checkStr("cfg : pas d'injection de mem=", r.mem, "512k");
        checkBool("cfg : aucune ligne « machine=megaste »",
                  o.str().find("machine=megaste") == std::string::npos, true);
    }
    // audio_latency_ms borné à la LECTURE comme Audio::setLatencyMs ([20, 250]) : la
    // valeur folle restait affichée et réécrite alors que le son tournait sur une autre.
    {
        Config c;
        parseConfigLine(c, "audio_latency_ms=99999");
        checkInt("latence audio : plafond 250", c.audioLatencyMs, 250);
        parseConfigLine(c, "audio_latency_ms=-5");
        checkInt("latence audio : plancher 20", c.audioLatencyMs, 20);
        parseConfigLine(c, "audio_latency_ms=120");
        checkInt("latence audio : valeur légale intacte", c.audioLatencyMs, 120);
    }
    // NEOST_GEMDOS_DIR / NEOST_ACSI_IMG : surcharges de SÉANCE, jamais écrites.
    // Avant le 2026-11-12, AppInit les recopiait dans cfg puis sauvegardait — le
    // gemdos=/acsi= de l'utilisateur était remplacé, et son cart= effacé (la
    // cartouche système du HD occupe $FA0000, appShutdown lisait cart= vide).
    {
        EnvOverrides o;
        o.gemdos = "/tmp/envhd"; o.acsi = "/tmp/env.img";
        o.savedGemdos = ""; o.savedAcsi = "hd/mine.img"; o.savedCart = "carts/mine.stc";
        Config c;
        c.gemdos = "/tmp/envhd"; c.acsi = "/tmp/env.img"; c.cart = "";
        const Config w = persistableConfig(c, o);
        checkStr("env : gemdos= du fichier conservé", w.gemdos, "");
        checkStr("env : acsi= du fichier conservé",   w.acsi,   "hd/mine.img");
        checkStr("env : cart= du fichier rendu",      w.cart,   "carts/mine.stc");
        // Un changement fait EN SÉANCE (menu, profil) s'écrit normalement.
        Config u = c;
        u.gemdos = "/Users/me/hd"; u.acsi = "";
        const Config wu = persistableConfig(u, o);
        checkStr("env : gemdos choisi en séance écrit", wu.gemdos, "/Users/me/hd");
        checkStr("env : acsi démonté en séance écrit",  wu.acsi,   "");
        // Sans surcharge, rien ne change.
        const Config wn = persistableConfig(c, EnvOverrides{});
        checkStr("env : sans surcharge, gemdos tel quel", wn.gemdos, "/tmp/envhd");
    }
    // Valeurs hostiles bornées : une deadzone > 0.95 rendait le menu de la borne
    // incontrôlable, un volume hors [0,1] saturait la sortie.
    {
        Config c;
        parseConfigLine(c, "joydeadzone=9.5");
        checkBool("deadzone aberrante ramenée au défaut", c.joydeadzone == 0.30f, true);
        parseConfigLine(c, "joydeadzone=nan");
        checkBool("deadzone NaN ramenée au défaut",       c.joydeadzone == 0.30f, true);
        parseConfigLine(c, "volume=42");
        checkBool("volume borné à 1.0",                   c.volume == 1.0f, true);
        parseConfigLine(c, "volume=-3");
        checkBool("volume borné à 0.0",                   c.volume == 0.0f, true);
        // ⚠ NaN : toute comparaison est fausse, donc « if (v<0) … if (v>1) … » le
        // laissait passer INTACT. Un gain NaN fige les filtres du YM (hpfX1_/hpfY0_)
        // → plus aucun son jusqu'au reset, même après avoir remis le curseur.
        parseConfigLine(c, "volume=nan");
        checkBool("volume NaN ramené au défaut",          c.volume == 1.0f, true);
        // Faders du mixeur (page Sound, curseur 0..200 %) : mêmes garde-fous.
        parseConfigLine(c, "mix_ym=nan");
        checkBool("mix_ym NaN ramené au défaut",          c.mixYm == 1.0f, true);
        parseConfigLine(c, "mix_dac=nan");
        checkBool("mix_dac NaN ramené au défaut",         c.mixDac == 1.0f, true);
        parseConfigLine(c, "mix_dma=1e30");
        checkBool("mix_dma aberrant borné à 2.0",         c.mixDma == 2.0f, true);
        parseConfigLine(c, "mix_drive=-1");
        checkBool("mix_drive négatif borné à 0.0",        c.mixDrive == 0.0f, true);
        parseConfigLine(c, "mix_mt32=1.5");
        checkBool("mix_mt32 valide conservé",             c.mixMt32 == 1.5f, true);
    }
    // Une clé inconnue (fichier d'une version future) ne doit RIEN faire.
    {
        Config c;
        parseConfigLine(c, "cleQuiNExistePas=1");
        parseConfigLine(c, "");
        checkStr("clé inconnue ignorée", c.machine, Config().machine);
    }
    // ALLER-RETOUR : tout ce que writeConfigKeys écrit doit se relire à l'identique.
    // C'est le contrat qui lie les deux fonctions, et le seul moyen d'attraper une
    // clé ajoutée d'un seul côté.
    {
        Config a;
        a.rom = "roms/tos206fr.img"; a.disk = "disks/x.st"; a.diskb = "disks/y.st";
        a.cart = "carts/z.img";      a.gemdos = "/srv/gemdos"; a.acsi = "hd/c.img";
        a.gemdosRo = true;
        a.machine = "megaste";       a.mem = "4m";  a.mono = true;  a.fpu = true;
        a.modem = true;              a.ethernec = true;
        a.netusbee = true;           a.slirp = true;
        a.usb1 = "keyboard"; a.usb2 = "disk-ro:/tmp/USB disk.img";
        a.natRestricted = true; a.natAllowLoopback = true;
        a.natForwards = "tcp:127.0.0.1:6502:23;udp:0.0.0.0:6503:6502";
        a.joyport = 0;               a.joymap = "GUID1:0,GUID2:x";
        a.joydeadzone = 0.42f;       a.fastfdc = true;
        a.volume = 0.5f;             a.audioLatencyMs = 40;  a.driveSound = false;
        a.rewind = true;
        a.autoZoom = false;          a.crt = true;
        a.crtParams.scanlines = 0.75f; a.pictureRatio = 1.5f;

        std::ostringstream out;
        writeConfigKeys(out, a, /*full=*/true);
        Config b;
        std::istringstream in(out.str());
        std::string line;
        while (std::getline(in, line)) parseConfigLine(b, line);

        checkStr("aller-retour rom",      b.rom,     a.rom);
        checkStr("aller-retour gemdos",   b.gemdos,  a.gemdos);
        checkBool("aller-retour gemdos_ro", b.gemdosRo == a.gemdosRo, true);
        checkStr("aller-retour machine",  b.machine, a.machine);
        checkStr("aller-retour mem",      b.mem,     a.mem);
        checkStr("aller-retour joymap",   b.joymap,  a.joymap);
        checkBool("aller-retour mono",     b.mono     == a.mono,     true);
        checkBool("aller-retour fpu",      b.fpu      == a.fpu,      true);
        checkBool("aller-retour modem",    b.modem    == a.modem,    true);
        checkBool("aller-retour ethernec", b.ethernec == a.ethernec, true);
        checkBool("aller-retour netusbee", b.netusbee == a.netusbee, true);
        checkStr("aller-retour USB port 1", b.usb1, a.usb1);
        checkStr("aller-retour USB port 2", b.usb2, a.usb2);
        checkBool("aller-retour NAT", b.slirp == a.slirp, true);
        checkBool("aller-retour NAT restreint", b.natRestricted == a.natRestricted, true);
        checkBool("aller-retour NAT loopback", b.natAllowLoopback == a.natAllowLoopback, true);
        checkStr("aller-retour NAT ports", b.natForwards, a.natForwards);
        Config legacy;
        parseConfigLine(legacy, "slirp=1");
        checkBool("ancien profil slirp active NAT", legacy.slirp, true);
        checkBool("aller-retour joyport",  b.joyport  == a.joyport,  true);
        checkBool("aller-retour deadzone", b.joydeadzone == a.joydeadzone, true);
        checkBool("aller-retour fastfdc",  b.fastfdc  == a.fastfdc,  true);
        checkBool("aller-retour volume",   b.volume   == a.volume,   true);
        checkBool("aller-retour latence",  b.audioLatencyMs == a.audioLatencyMs, true);
        checkBool("aller-retour drivesound", b.driveSound == a.driveSound, true);
        checkBool("aller-retour rewind", b.rewind == a.rewind, true);
        checkBool("aller-retour autozoom", b.autoZoom == a.autoZoom, true);
        checkBool("aller-retour picture_ratio", b.pictureRatio == a.pictureRatio, true);
        parseConfigLine(b, "picture_ratio=9");   checkBool("picture_ratio borné", b.pictureRatio == neost::kRatioMax, true);
        parseConfigLine(b, "picture_ratio=abc"); checkBool("picture_ratio illisible", b.pictureRatio == neost::kSc1224Ratio, true);
        checkBool("aller-retour crt",      b.crt      == a.crt,      true);
        checkBool("aller-retour crt_scanlines", b.crtParams.scanlines == a.crtParams.scanlines, true);
    }
    // Un PROFIL (full=false) ne doit PAS emporter l'horloge ni la disposition de
    // l'interface : charger un profil ne déplace pas les fenêtres de l'utilisateur.
    {
        Config a; a.rtc = "1,2,3,4,5,6,26"; a.rtcSaved = 12345; a.uiVersion = 7;
        a.romDirs.push_back("/srv/roms");
        std::ostringstream out;
        writeConfigKeys(out, a, /*full=*/false);
        const std::string s = out.str();
        checkBool("profil sans rtc=",          s.find("rtc=") == std::string::npos, true);
        checkBool("profil sans uiVersion=",    s.find("uiVersion=") == std::string::npos, true);
        checkBool("profil sans kiosk_romdir=", s.find("kiosk_romdir=") == std::string::npos, true);
        checkBool("profil avec machine=",      s.find("machine=") != std::string::npos, true);
    }
    // Nom de fichier de profil : il devient un chemin, donc aucun séparateur ni
    // « .. » ne doit survivre (un profil nommé « ../../etc/x » écrirait hors du
    // dossier des profils).
    {
        checkStr("profil : séparateurs retirés",   profileFileName("a/b\\c"), "abc");
        checkStr("profil : caractères Windows interdits retirés",
                 profileFileName("a:b*c?d\"e<f>g|h"), "abcdefgh");
        checkStr("profil : « ../../x » ne remonte nulle part",
                 profileFileName("../../x"), "x");
        checkStr("profil : points et espaces de tête/queue rognés",
                 profileFileName("  .mon profil.  "), "mon profil");
        checkBool("profil : nom borné à 64 octets",
                  profileFileName(std::string(200, 'a')).size() == 64, true);
        const std::string prefix(62, 'a');
        checkStr("profil : accent entier à la limite", profileFileName(prefix + "éx"), prefix + "é");
        checkStr("profil : accent coupé et espace de bord retirés",
                 profileFileName(prefix + " é"), prefix);
    }
    // L'horloge sérialisée doit se relire (sinon la date repart à zéro à chaque boot).
    {
        Rtc::DateTime dt{};
        checkBool("rtc= bien formée",   parseRtcConfig("1,2,3,4,5,6,26", dt), true);
        checkBool("rtc= valeurs lues",  dt.sec == 1 && dt.min == 2 && dt.hour == 3
                                     && dt.wday == 4 && dt.day == 5 && dt.month == 6
                                     && dt.year == 26, true);
        checkBool("rtc= tronquée refusée", parseRtcConfig("1,2,3", dt), false);
    }
    // --- Sensibilité de la souris émulée --------------------------------------
    // Réglage AJOUTÉ le 2026-09-02 pour les souris hôtes à haute résolution (le ST
    // compte les crans d'une souris ~200 dpi ; une souris à 3200 dpi envoie 16 fois
    // plus de pas et le pointeur GEM devient inutilisable). Trois choses à garder :
    // qu'il fasse l'aller-retour dans neost.cfg, qu'il soit BORNÉ à la relecture, et
    // que NaN ne passe pas — `int(NaN)` est indéfini, et un delta NaN figerait la
    // souris ST définitivement (même leçon que mixGain, cf. AppConfig.cpp).
    {
        Config c; c.mouseSpeed = 0.35f; c.desktopMouse = true;
        std::ostringstream os; writeConfigKeys(os, c, true);
        Config relu; std::istringstream is(os.str()); std::string l;
        while (std::getline(is, l)) parseConfigLine(relu, l);
        checkBool("mousespeed : aller-retour", std::fabs(relu.mouseSpeed - 0.35f) < 1e-4f, true);
        checkBool("desktop_mouse : aller-retour", relu.desktopMouse, true);

        Config d;
        parseConfigLine(d, "mousespeed=nan");
        checkBool("mousespeed=nan → défaut 1.0", d.mouseSpeed == 1.0f, true);
        parseConfigLine(d, "mousespeed=0");
        checkBool("mousespeed=0 borné (souris jamais figée)", d.mouseSpeed >= 0.05f, true);
        parseConfigLine(d, "mousespeed=-3");
        checkBool("mousespeed négatif borné", d.mouseSpeed >= 0.05f, true);
        parseConfigLine(d, "mousespeed=999");
        checkBool("mousespeed énorme borné", d.mouseSpeed <= 4.0f, true);
        // Défaut du champ : 1,0 = comportement d'AVANT ce réglage, à l'identique.
        Config neuf;
        checkBool("défaut = 1.0 (comportement d'origine)", neuf.mouseSpeed == 1.0f, true);
    }
}

// -----------------------------------------------------------------------------
//  CartridgeKey — machines d'état des clés Steinberg (logique pure, pas de bus).
//  Les valeurs épinglées ont été produites par cette implémentation (aucune séquence
//  de référence n'est publiée) : elles gardent la TRANSCRIPTION des équations à
//  l'identique, elles ne prouvent pas la clé. Les propriétés, elles, sont connues.
// -----------------------------------------------------------------------------
// Explorateur de bitmaps (core/BitmapView) : la règle des plans entrelacés, la
// géométrie, la polarité monochrome et les trous du plan mémoire.
// [B] Atari ST Hardware Specification (Atari Corp., 1985), § Video Display — groupe
// de 16 pixels = N mots consécutifs, le mot k porte le bit k de l'index, bit 15 à
// gauche.
static void testBitmapView() {
    std::printf("Explorateur de bitmaps (plans ST -> ARGB)\n");
    neost::BitmapLayout l;
    l.planes = 4; l.strideBytes = 160; l.height = 200;
    checkInt("basse : 320 px", neost::bitmapWidthPx(l), 320);
    checkInt("basse : 32000 octets", long(neost::bitmapBytes(l)), 32000);
    l.planes = 2;
    checkInt("moyenne : 640 px", neost::bitmapWidthPx(l), 640);
    l.planes = 1; l.strideBytes = 80;
    checkInt("haute : 640 px", neost::bitmapWidthPx(l), 640);
    l.planes = 3;
    checkInt("plans 3 -> 4", neost::bitmapPlanes(l.planes), 4);
    l.planes = 4; l.strideBytes = 10;                 // queue incomplète : pas de pixel
    checkInt("queue incomplète ignorée", neost::bitmapWidthPx(l), 16);

    // Un groupe 4 plans : plan0=$8000, plan1=$4000, plan2=$2000, plan3=$1001.
    // pixel 0 → 1, pixel 1 → 2, pixel 2 → 4, pixel 3 → 8, pixel 15 → 8, le reste 0.
    const uint8_t g4[8] = {0x80, 0x00, 0x40, 0x00, 0x20, 0x00, 0x10, 0x01};
    checkInt("px0 = 1", neost::bitmapPixelIndex(g4, 4, 0), 1);
    checkInt("px1 = 2", neost::bitmapPixelIndex(g4, 4, 1), 2);
    checkInt("px2 = 4", neost::bitmapPixelIndex(g4, 4, 2), 4);
    checkInt("px3 = 8", neost::bitmapPixelIndex(g4, 4, 3), 8);
    checkInt("px4 = 0", neost::bitmapPixelIndex(g4, 4, 4), 0);
    checkInt("px15 = 8", neost::bitmapPixelIndex(g4, 4, 15), 8);
    // Les mêmes octets en 2 plans : deux groupes de 16 px ($8000/$4000, $2000/$1001).
    checkInt("2 plans px0 = 1", neost::bitmapPixelIndex(g4, 2, 0), 1);
    checkInt("2 plans px1 = 2", neost::bitmapPixelIndex(g4, 2, 1), 2);
    checkInt("2 plans px16 = 0", neost::bitmapPixelIndex(g4, 2, 16), 0);
    checkInt("2 plans px18 = 1", neost::bitmapPixelIndex(g4, 2, 18), 1);
    checkInt("2 plans px19 = 2", neost::bitmapPixelIndex(g4, 2, 19), 2);
    checkInt("2 plans px31 = 2", neost::bitmapPixelIndex(g4, 2, 31), 2);

    // Falcon : la vue suit le VIDEL (registres lus par ses accesseurs, sans effet de bord).
    {
        Videl v;
        v.write8(0xFF8266, 0x01, 1); v.write8(0xFF8267, 0x00, 1);   // SPSHIFT bit 8 : 16 bits
        v.write8(0xFF8210, 0x02, 1); v.write8(0xFF8211, 0x80, 1);   // LWD = 640 mots
        v.write8(0xFF820E, 0x00, 1); v.write8(0xFF820F, 0x10, 1);   // LOF = 16 mots
        const neost::BitmapLayout vl = neost::videlBitmapLayout(v);
        checkInt("VIDEL true colour : 16 bits", vl.planes, 16);
        checkInt("VIDEL : pas = 2 × (LWD + LOF)", vl.strideBytes, 2 * (640 + 16));
        checkInt("VIDEL 16 bits : 656 px par ligne lue", neost::bitmapWidthPx(vl), 656);
        // RGB565 $F81F = magenta plein ; un octet absent rend la couleur du vide.
        const uint8_t px[4] = {0xF8, 0x1F, 0x07, 0xE0};
        const uint8_t ok[4] = {1, 1, 1, 0};
        neost::BitmapLayout two; two.planes = 16; two.strideBytes = 4; two.height = 1;
        uint32_t out2[2] = {};
        neost::decodeBitmap(two, px, ok, nullptr, 0xFF402040u, out2);
        checkHex("16 bits : $F81F → magenta", out2[0], 0xFFFF00FFu);
        checkHex("16 bits : mot incomplet → vide", out2[1], 0xFF402040u);
        checkInt("16 bits : valeur du pixel", neost::bitmapPixelIndex(px, 16, 1), 0x07E0);
        v.write8(0xFF8266, 0x00, 1); v.write8(0xFF8267, 0x10, 1);   // SPSHIFT bit 4 : 8 plans
        v.write8(0xFF9800 + 5 * 4, 0xFC, 1);                         // couleur 5 : R
        v.write8(0xFF9800 + 5 * 4 + 3, 0x80, 1);                     //             B
        checkInt("VIDEL 256 couleurs : 8 plans", neost::videlBitmapLayout(v).planes, 8);
        uint32_t vp[256] = {};
        neost::videlBitmapPalette(v, 8, vp);
        checkHex("VIDEL : couleur 5 de la palette Falcon", vp[5], 0xFFFF0082u);
    }

    Bus bus;
    Shifter shifter(bus);
    shifter.mode = Shifter::Mode::High;
    auto follow = neost::screenBitmapLayout(bus, shifter);
    checkInt("suivi mono : 640 px", neost::bitmapWidthPx(follow), 640);
    checkInt("suivi mono : 32000 octets", long(neost::bitmapBytes(follow)), 32000);
    bus.machine = MachineType::Tt;
    bus.write16(0xFF8262u, 0x0703);
    follow = neost::screenBitmapLayout(bus, shifter);
    checkInt("suivi TT-low : 320 px", neost::bitmapWidthPx(follow), 320);
    checkInt("suivi TT-low : 480 lignes", follow.height, 480);
    uint8_t g8[16] = {};
    g8[14] = 0x80;
    bus.write16(0xFF8500u, 0x0F00);
    uint32_t ttPalette[256], row[16];
    neost::ttBitmapPalette(bus, 7, follow.planes, ttPalette);
    neost::decodeBitmap({8, 16, 1}, g8, nullptr, ttPalette, 0, row);
    checkHex("TT-low : plan 7, couleur 128 hors banque ST", row[0], 0xFFFF0000u);
    checkHex("TT-low : pixel suivant, couleur 0", row[1], 0xFF000000u);
    neost::decodeBitmap({8, 16, 1}, g8, nullptr, ttPalette, 0, row, true);
    checkHex("TT-low : sample-and-hold", row[1], 0xFFFF0000u);
    neost::bitmapGrayPalette(8, ttPalette);
    checkHex("TT-low : gris 128", ttPalette[128], 0xFF808080u);
    checkHex("TT-low : gris 255", ttPalette[255], 0xFFFFFFFFu);

    // Palette : couleur ST $0RGB → ARGB comme le Shifter ; monochrome selon reg0.
    uint16_t st[16] = {0x777, 0x700, 0x070, 0x007};
    uint32_t pal[16];
    neost::bitmapPalette(st, 4, false, false, pal);
    checkHex("pal0 = blanc ST", pal[0], 0xFFEEEEEEu);
    checkHex("pal1 = rouge ST", pal[1], 0xFFEE0000u);
    neost::bitmapPalette(st, 1, true, false, pal);   // reg0 non nul : fond blanc
    checkHex("mono normal : 0 blanc", pal[0], 0xFFFFFFFFu);
    checkHex("mono normal : 1 noir", pal[1], 0xFF000000u);
    st[0] = 0x770;                                    // [B] HW Spec 1986 : bit 0 seul
    neost::bitmapPalette(st, 1, true, false, pal);
    checkHex("mono $770 : 0 noir", pal[0], 0xFF000000u);
    st[0] = 0x001;
    neost::bitmapPalette(st, 1, true, false, pal);
    checkHex("mono $001 : 0 blanc", pal[0], 0xFFFFFFFFu);
    st[0] = 0x000;                                    // reg0 nul : vidéo inverse
    neost::bitmapPalette(st, 1, true, false, pal);
    checkHex("mono inverse : 0 noir", pal[0], 0xFF000000u);
    checkHex("mono inverse : 1 blanc", pal[1], 0xFFFFFFFFu);
    neost::bitmapPalette(st, 2, false, true, pal);   // gris sur 4 index
    checkHex("gris 0", pal[0], 0xFF000000u);
    checkHex("gris 3", pal[3], 0xFFFFFFFFu);

    // Décodage complet, 1 ligne, 2 groupes ; le 2ᵉ a un octet hors plan mémoire.
    l.planes = 4; l.strideBytes = 16; l.height = 1;
    uint8_t src[16] = {0x80, 0x00, 0x40, 0x00, 0x20, 0x00, 0x10, 0x01};
    uint8_t valid[16];
    std::memset(valid, 1, sizeof valid);
    valid[15] = 0;
    for (int i = 0; i < 16; ++i) pal[i] = 0xFF000000u | uint32_t(i);
    uint32_t out[32] = {};
    neost::decodeBitmap(l, src, valid, pal, 0xFFABCDEFu, out);
    checkHex("décodé px0", out[0], 0xFF000001u);
    checkHex("décodé px3", out[3], 0xFF000008u);
    checkHex("décodé px15", out[15], 0xFF000008u);
    checkHex("groupe partiel = trou", out[16], 0xFFABCDEFu);
    checkHex("groupe partiel = trou (fin)", out[31], 0xFFABCDEFu);
}

// Libellé RAM de la barre d'état : calculé depuis les octets. La chaîne de
// ternaires qu'il remplace affichait « 4 MB » pour 2176k/2560k (et pour toute
// valeur qu'elle ne connaissait pas).
static void testRamDisplay() {
    std::printf("Libellé RAM de la barre d'état\n");
    checkStr("256k",  ramDisplayName(parseRamBytes("256k")),  "256 KB");
    checkStr("512k",  ramDisplayName(parseRamBytes("512k")),  "512 KB");
    checkStr("1m",    ramDisplayName(parseRamBytes("1m")),    "1 MB");
    checkStr("2m",    ramDisplayName(parseRamBytes("2m")),    "2 MB");
    checkStr("2176k", ramDisplayName(parseRamBytes("2176k")), "2176 KB");
    checkStr("2560k", ramDisplayName(parseRamBytes("2560k")), "2.5 MB");
    checkStr("4m",    ramDisplayName(parseRamBytes("4m")),    "4 MB");
    // Alias « 2.5m » ramené à l'identifiant du bouton radio de la page Memory.
    checkStr("alias 2.5m canonique", ramLabel(parseRamBytes("2.5m")), "2560k");
}

static void testCartridgeKey() {
    std::printf("CartridgeKey (clés Steinberg /ROM3)\n");
    {   // Clé noire : registres à 0 au reset, le motif %11011000 sur A8..A1 ramène à 0.
        CartridgeKey k; k.setModel(CartridgeKey::Model::Cubase2);
        checkBool("cubase2 : sortie au reset = $00 (octet fort)", k.cartRead(0xFB0000, true) == 0x00, true);
        checkBool("cubase2 : octet faible = $FF", k.cartRead(0xFB0001, false) == 0xFF, true);
        k.udsCycle(0x1000);   // fetch quelconque, A8..A1 = 0 : aucun terme vrai → $FF
        checkBool("cubase2 : un cycle /UDS hors clé cadence la PAL", k.state() == 0xFF, true);
        for (uint32_t a = 1; a < 40; ++a) k.udsCycle(0x1000 + a * 2);
        k.udsCycle(0xFB01B0);   // A8..A1 = %11011000 → tous les termes vrais → 0
        checkBool("cubase2 : motif de reset logiciel → état 0", k.state() == 0, true);
        // Épinglage : 8 lectures « défi » successives A8..A1 = i*37, même défi deux fois.
        std::string got;
        for (int i = 0; i < 8; ++i) {
            const uint32_t a = 0xFB0000 | ((uint32_t(i * 37) & 0xFF) << 1);
            char b[8]; std::snprintf(b, sizeof b, "%02X", k.cartRead(a, true)); got += b;
            k.udsCycle(a);
        }
        checkStr("cubase2 : séquence épinglée", got, "00FF00FF00000000");
    }
    {   // Clé rouge : 1 bit (D8) ; D9-D15 à 1 ; horloge sur chaque accès $FBxxxx seulement.
        CartridgeKey k; k.setModel(CartridgeKey::Model::Cubase3);
        checkBool("cubase3 : sortie au reset = $FE (D8=0, D9-15=1)", k.cartRead(0xFB0000, true) == 0xFE, true);
        const uint16_t s0 = k.state();
        k.udsCycle(0x1234); k.udsCycle(0xFB0100);
        checkBool("cubase3 : /UDS seul ne cadence pas", k.state() == s0, true);
        std::string got;
        for (int i = 0; i < 48; ++i) {
            const uint32_t a = 0xFB0000 | (((i * 7) & 1) ? 0x100u : 0u);   // A8 pseudo-aléatoire
            got += (k.cartRead(a, true) & 1) ? '1' : '0';
        }
        checkStr("cubase3 : 48 bits épinglés", got, "000011100010001000100010001000100010001000100010");
    }
    {   // Clé Notator : armement par /ROM4 à $FA00EA (STER), données par /ROM3 ensuite.
        CartridgeKey k; k.setModel(CartridgeKey::Model::Notator);
        checkBool("notator : reset → 0, désarmée, crochet /UDS demandé", k.state() == 0 && !k.armed() && k.wantsUds(), true);
        k.udsCycle(0x1002);    // désarmée : UDS cadence les données (A1=1 → D14 ← 1)
        checkBool("notator : désarmée, UDS cadence (A1 → D14)", k.state() == 0x40, true);
        k.rom4Listen(0xFA00EA, true); k.udsCycle(0xFA00EA);   // accès d'armement : STER → 0 puis FEEDB1
        checkBool("notator : $FA00EA arme et remet à 0", k.armed() && k.state() == 0, true);
        k.udsCycle(0x1002); k.udsCycle(0x1008);
        checkBool("notator : armée, UDS sans effet", k.state() == 0, true);
        const uint8_t v = k.cartRead(0xFB0002, true);       // /ROM3 descend : horloge AVANT lecture
        checkBool("notator : lecture $FB0002 = état APRÈS horloge (D14)", v == 0x40 && k.state() == 0x40, true);
        checkBool("notator : octet faible $FF", k.cartRead(0xFB0003, false) == 0xFF, true);
        k.rom4Listen(0xFA0000, true); k.udsCycle(0xFA0000);   // tout autre accès /ROM4 désarme
        checkBool("notator : accès /ROM4 hors STER désarme", !k.armed(), true);
        k.rom4Listen(0xFA00EA, true); k.udsCycle(0xFA00EA);
        std::string got;
        for (int i = 0; i < 12; ++i) {
            const uint32_t a = 0xFB0000 | ((uint32_t(i * 53) & 0xFF) << 1);
            char b[8]; std::snprintf(b, sizeof b, "%02X", k.cartRead(a, true)); got += b;
        }
        checkStr("notator : séquence épinglée", got, "FF00FD0000400100FF000040");
        k.cartRead(0xFB00EA, true);
        checkBool("notator : $FB00EA (STER) remet à 0", k.state() == 0, true);
        k.cartRead(0xFB0002, true);                          // D14 ← 1 (A1)
        k.cartRead(0xFB0014, true);                          // A4·A2 : reset asynchrone de D9 ; A1=0
        checkBool("notator : reset asynchrone D9 sous A4·A2", (k.state() & 0x02) == 0, true);
    }
    {   // Clé Notator, armement par un accès OCTET IMPAIR ($FA00EB) : seul /LDS descend.
        // FEEDB1 suit la remontée de /ROM4 de CE cycle ; aucun /UDS ne cadence les données.
        CartridgeKey k; k.setModel(CartridgeKey::Model::Notator);
        k.udsCycle(0x1002);                                   // désarmée : D14 ← 1
        k.rom4Listen(0xFA00EB, true);                         // octet impair, pas de /UDS
        checkBool("notator : $FA00EB arme dans le même cycle", k.armed(), true);
        checkBool("notator : $FA00EB sans /UDS ne remet pas les données à 0", k.state() == 0x40, true);
        k.udsCycle(0x1002);                                   // fetch suivant : clé déjà armée
        checkBool("notator : fetch après $FA00EB sans effet (armée)", k.state() == 0x40, true);
    }
    {   // Oracle de rejeu : une trace écrite par setLog se rejoue sans écart ; une
        // trace altérée signale le premier écart (c'est ce qu'une capture matérielle
        // divergente produira).
        const std::string tracePath = (neost::testtmp::root() / "neost_selftest_key.trace").string();
        const char* path = tracePath.c_str();   // dossier du processus : pas dans le dossier courant
        {
            CartridgeKey k; k.setModel(CartridgeKey::Model::Notator);
            FILE* f = std::fopen(path, "w"); k.setLog(f);
            k.udsCycle(0x1002);
            k.rom4Listen(0xFA00EA, true); k.udsCycle(0xFA00EA);
            for (int i = 0; i < 12; ++i) { const uint32_t a = 0xFB0000 | ((uint32_t(i * 53) & 0xFF) << 1); k.cartRead(a, true); k.udsCycle(a); }
            k.setLog(nullptr); std::fclose(f);
        }
        CartridgeKey k; k.setModel(CartridgeKey::Model::Notator);
        char err[128];
        checkBool("replay : trace propre → 0 écart", k.replay(path, err, sizeof err) == 0, true);
        if (FILE* f = std::fopen(path, "a")) { std::fputs("R3 00 12\n", f); std::fclose(f); }
        const int n = k.replay(path, err, sizeof err);
        checkBool("replay : ligne altérée → 1 écart localisé", n == 1 && std::strstr(err, "expected 12") != nullptr, true);
        checkBool("replay : fichier absent → -1", k.replay("/nonexistent/x.trace", err, sizeof err) == -1, true);
        std::remove(path);
    }
    {   // Auto : premier accès avec A7..A1 = 0 → rouge ; ≠ 0 → noire.
        CartridgeKey k; k.setModel(CartridgeKey::Model::Auto);
        checkBool("auto : crochet /UDS demandé tant que non tranché", k.wantsUds(), true);
        k.cartRead(0xFB0100, true);
        checkBool("auto : A7..A1 = 0 → clé rouge", k.cartRead(0xFB0000, true) == 0xFE && !k.wantsUds(), true);
        CartridgeKey k2; k2.setModel(CartridgeKey::Model::Auto);
        k2.cartRead(0xFB00B4, true);
        checkBool("auto : A7..A1 ≠ 0 → clé noire", k2.wantsUds(), true);
    }
    {   // Chargement d'état (2026-11-12) : le modèle de clé est de la CONFIG. Le flux
        // l'écrasait (m & 7) — config de la session perdue, et valeur hors de
        // l'énumération sur un flux forgé. Il doit être refusé, pas adopté.
        std::vector<uint8_t> buf;
        { CartridgeKey k; k.setModel(CartridgeKey::Model::Cubase3);
          StateArchive s = StateArchive::saver(buf); k.serialize(s); }
        CartridgeKey same; same.setModel(CartridgeKey::Model::Cubase3);
        { StateArchive l = StateArchive::loader(buf.data(), buf.size()); same.serialize(l);
          checkBool("état clé : même modèle → accepté", l.ok() && same.model() == CartridgeKey::Model::Cubase3, true); }
        CartridgeKey other; other.setModel(CartridgeKey::Model::Cubase2);
        { StateArchive l = StateArchive::loader(buf.data(), buf.size()); other.serialize(l);
          checkBool("état clé : autre modèle → refusé, config intacte",
                    !l.ok() && other.model() == CartridgeKey::Model::Cubase2, true); }
        std::vector<uint8_t> forged = buf; forged[0] = 7;      // octet du modèle
        CartridgeKey f; f.setModel(CartridgeKey::Model::Cubase3);
        { StateArchive l = StateArchive::loader(forged.data(), forged.size()); f.serialize(l);
          checkBool("état clé : modèle forgé (7) → refusé", !l.ok() && f.model() == CartridgeKey::Model::Cubase3, true); }
        std::vector<uint8_t> badChosen = buf; badChosen[1] = 5;  // octet de la variante
        CartridgeKey g; g.setModel(CartridgeKey::Model::Cubase3);
        { StateArchive l = StateArchive::loader(badChosen.data(), badChosen.size()); g.serialize(l);
          checkBool("état clé : variante forgée (5) → refusée", !l.ok(), true); }
    }
}

// -----------------------------------------------------------------------------
//  PortDevices — un périphérique par port (protocoles Steem SSE / WinUAE).
// -----------------------------------------------------------------------------
static void testPortDevices() {
    std::printf("PortDevices (clés joystick / série, DAC, boutons)\n");
    using PD = PortDevices;
    checkBool("ids : aller-retour sur tous les périphériques et ports", [] {
        for (int i = 0; i < int(PD::Device::Count); ++i)
            if (PD::fromId(PD::id(PD::Device(i))) != PD::Device(i)) return false;
        for (int i = 0; i < int(PD::Port::Count); ++i) { bool ok; if (PD::portFromId(PD::portId(PD::Port(i)), &ok) != PD::Port(i) || !ok) return false; }
        bool ok = true; PD::portFromId("bogus", &ok);
        return PD::fromId("bogus") == PD::Device::None && PD::fromId(nullptr) == PD::Device::None && !ok;
    }(), true);
    {   // Un seul port par clé : celui que sonde son jeu (décision du 2026-11-13).
        PD d;
        checkBool("fits : leaderboard → joy1 seulement (ni joy0 ni rs232)",
                  d.plug(PD::Port::Joy1, PD::Device::LeaderBoard) && !d.plug(PD::Port::Joy0, PD::Device::LeaderBoard)
                  && !d.plug(PD::Port::Rs232, PD::Device::LeaderBoard) && !d.plug(PD::Port::Joy0, PD::Device::Bat2), true);
        checkBool("defaultPort : leaderboard → joy1, cricket → joy0, prosound → printer",
                  PD::defaultPort(PD::Device::LeaderBoard) == PD::Port::Joy1 && PD::defaultPort(PD::Device::Cricket) == PD::Port::Joy0
                  && PD::defaultPort(PD::Device::ProSound) == PD::Port::Printer, true);
        d.unplugAll(); checkBool("unplugAll", !d.any(), true);
    }
    {   // Leader Board dans le port 1 : haut+bas, port 0 intact ; refusée dans le port 0.
        PD d; d.plug(PD::Port::Joy1, PD::Device::LeaderBoard);
        uint8_t j0 = 0x80, j1 = 0x04; d.onJoystick(j0, j1);
        checkBool("leaderboard (joy1) : joy1 |= haut+bas, joy0 intact", j0 == 0x80 && j1 == 0x07, true);
        PD w;
        checkBool("leaderboard (mauvais port) : refusée, rien ne change",
                  !w.plug(PD::Port::Joy0, PD::Device::LeaderBoard) && !w.any(), true);
    }
    {   // Cricket + Leader Board coexistent ; oscillateur indépendant par port.
        PD d; d.plug(PD::Port::Joy0, PD::Device::Cricket); d.plug(PD::Port::Joy1, PD::Device::Rugby);
        uint8_t j0 = 0, j1 = 0; d.onJoystick(j0, j1); const uint8_t a0 = j0, a1 = j1;
        j0 = j1 = 0; d.onJoystick(j0, j1);
        checkBool("cricket/rugby : oscillent entre $C et $D sur leur port", a0 + j0 == 0xC + 0xD && a1 + j1 == 0xC + 0xD, true);
    }
    {   // B.A.T. II : CTS (bit2) forcé à 0, le reste intact.
        PD d; d.plug(PD::Port::Rs232, PD::Device::Bat2);
        uint8_t v = 0xFF; d.gpipRead(v, 0);
        checkBool("bat2 : GPIP bit2 (CTS) = 0", v == 0xFB && d.hasSerial(), true);
    }
    {   // Music Master : DCD (bit1) suit DTR avec 200 cycles de retard.
        Mfp mfp; PD d; d.plug(PD::Port::Rs232, PD::Device::MusicMaster);
        d.onPortA(0x10, 1000, mfp);
        uint8_t v = 0xFD; d.gpipRead(v, 1100); const bool early = (v & 0x02) == 0;
        v = 0xFD; d.gpipRead(v, 1300);         const bool late  = (v & 0x02) != 0;
        d.onPortA(0x00, 2000, mfp);
        v = 0xFF; d.gpipRead(v, 2100); const bool early2 = (v & 0x02) != 0;
        v = 0xFF; d.gpipRead(v, 2300); const bool late2  = (v & 0x02) == 0;
        checkBool("musicmaster : DTR → DCD retardé de 200 cycles", early && late && early2 && late2, true);
    }
    {   // Jeanne d'Arc : DCD assertée quand (RTS|DTR) décroît sans s'annuler.
        Mfp mfp; PD d; d.plug(PD::Port::Rs232, PD::Device::JeanneDArc);
        d.onPortA(0x18, 0, mfp); const bool a = (mfp.read8(0xFFFA01) & 0x02) != 0;
        d.onPortA(0x08, 0, mfp); const bool b = (mfp.read8(0xFFFA01) & 0x02) == 0;
        d.onPortA(0x00, 0, mfp); const bool c = (mfp.read8(0xFFFA01) & 0x02) != 0;
        checkBool("jeannedarc : DCD = !(new && new < old)", a && b && c, true);
    }
    {   // Multiface : bouton → GPIP7 à 0 jusqu'à la VBL, quel que soit le moniteur.
        Mfp mfp; mfp.setColorMonitor(true);
        PD d; d.plug(PD::Port::CartButton, PD::Device::Multiface);
        const bool before = (mfp.read8(0xFFFA01) & 0x80) != 0;
        d.pressButton(mfp);
        const bool during = (mfp.read8(0xFFFA01) & 0x80) == 0 && d.buttonPressed();
        d.onVbl(mfp);
        const bool after = (mfp.read8(0xFFFA01) & 0x80) != 0 && !d.buttonPressed();
        checkBool("multiface : GPIP7 bas pendant l'appui, relâché à la VBL", before && during && after, true);
        PD n; n.plug(PD::Port::Rs232, PD::Device::Bat2); n.pressButton(mfp);
        checkBool("bouton : sans effet sans bouton branché", !n.buttonPressed(), true);
        checkBool("reset : relâche le bouton, garde le périphérique", [&] { d.pressButton(mfp); d.reset(); return !d.buttonPressed() && d.hasButton(); }(), true);
    }
    {   // Chargement d'état (2026-11-12) : les périphériques branchés sont de la config,
        // déjà comparés par l'en-tête ; un flux qui en nomme d'autres est refusé au lieu
        // d'écraser la session.
        std::vector<uint8_t> buf;
        { PD d; d.plug(PD::Port::CartButton, PD::Device::Multiface);
          StateArchive s = StateArchive::saver(buf); d.serialize(s); }
        PD same; same.plug(PD::Port::CartButton, PD::Device::Multiface);
        { StateArchive l = StateArchive::loader(buf.data(), buf.size()); same.serialize(l);
          checkBool("état ports : mêmes périphériques → accepté", l.ok(), true); }
        PD other; other.plug(PD::Port::CartButton, PD::Device::Urc);
        { StateArchive l = StateArchive::loader(buf.data(), buf.size()); other.serialize(l);
          checkBool("état ports : autre périphérique → refusé, config intacte",
                    !l.ok() && other.at(PD::Port::CartButton) == PD::Device::Urc, true); }
    }
}

// -----------------------------------------------------------------------------
//  DongleTable — disks/dongles.txt (motif → branchement).
// -----------------------------------------------------------------------------
static void testDongleTable() {
    std::printf("DongleTable (disks/dongles.txt)\n");
    int bad = 0;
    const auto rules = neost::parseDongleTable(neost::defaultDongleTable(), &bad);
    checkBool("table livrée : toutes les lignes valides", bad == 0 && rules.size() >= 15, true);
    const auto hits = neost::matchDongleRules(rules, "disks/st/Leader Board (1986)(Access)[cr].st");
    checkBool("leader board → joy1:leaderboard", hits.size() == 1 && !hits[0].cart
              && hits[0].port == PortDevices::Port::Joy1 && hits[0].dev == PortDevices::Device::LeaderBoard, true);
    const auto n = neost::matchDongleRules(rules, "/x/NOTATOR_SL_3.21.msa");
    checkBool("NOTATOR (majuscules) → cart:notator", n.size() == 1 && n[0].cart && n[0].key == CartridgeKey::Model::Notator, true);
    checkBool("sans correspondance → vide", neost::matchDongleRules(rules, "disks/diskA.st").empty(), true);
    const auto r2 = neost::parseDongleTable("# c\n  foo = joy1:leaderboard # ok\nbar = joy0:leaderboard\nbaz\nqux = cart:nope\n", &bad);
    checkBool("analyse : commentaires, espaces, lignes invalides comptées", r2.size() == 1 && bad == 3 && r2[0].pattern == "foo", true);

    // Branchements choisis à la main (page Dongles du web et d'Android).
    neost::DongleSetup s;
    s.key = CartridgeKey::Model::Cubase3;
    s.dev[std::size_t(PortDevices::Port::Joy1)]  = PortDevices::Device::LeaderBoard;
    s.dev[std::size_t(PortDevices::Port::Rs232)] = PortDevices::Device::Bat2;
    const std::string txt = neost::formatDongleSetup(s);
    checkStr("format : cart puis ports", txt, "cart=cubase3\njoy1=leaderboard\nrs232=bat2\n");
    const auto back = neost::parseDongleSetup(txt);
    checkBool("aller-retour", back.key == s.key
              && back.dev[std::size_t(PortDevices::Port::Joy1)] == PortDevices::Device::LeaderBoard
              && back.dev[std::size_t(PortDevices::Port::Rs232)] == PortDevices::Device::Bat2
              && back.dev[std::size_t(PortDevices::Port::Joy0)] == PortDevices::Device::None, true);
    checkStr("vide → texte vide", neost::formatDongleSetup(neost::DongleSetup{}), "");
    // Abîmé : clé inconnue, périphérique hors de son connecteur, port inconnu → ignorés.
    const auto bad2 = neost::parseDongleSetup("cart=nope\nprinter=leaderboard\nfoo=urc\n# x\n joy0 = cricket \r\n");
    checkBool("abîmé : seul joy0=cricket survit", bad2.key == CartridgeKey::Model::None
              && bad2.dev[std::size_t(PortDevices::Port::Printer)] == PortDevices::Device::None
              && bad2.dev[std::size_t(PortDevices::Port::Joy0)] == PortDevices::Device::Cricket, true);
    checkStr("identifiant cubase2", neost::cartKeyId(CartridgeKey::Model::Cubase2), "cubase2");
    checkBool("identifiant inconnu → None", neost::cartKeyFromId("x") == CartridgeKey::Model::None, true);
}

// [B] Yamaha YM2149, sept. 1992, table 4 p. 8. Idée du balayage des
// 16 formes : jenska/ym2149, emulation/envelope_test.go @ 2c482fb.
// La rampe montante étalonne le DAC de la voie A, quelle que soit sa table.
static void testYmEnvelopeShapes() {
    YM2149 ym;
    ym.reset();
    ym.write8(0, 7); ym.write8(2, 0x3f);
    ym.write8(0, 8); ym.write8(2, 0x10);
    ym.write8(0, 11); ym.write8(2, 2);
    auto restart = [&](int shape) {
        ym.write8(0, 13); ym.write8(2, uint8_t(shape));
        ym.tapApplyRegs();
    };
    restart(12);
    double levels[32];
    for (int i = 0; i < 32; ++i) {
        if (i) ym.tapRaw(1);
        levels[i] = ym.tapRaw(1);
    }
    checkBool("YM envelope: increasing amplitude", levels[31] > levels[0], true);
    for (int shape = 0; shape < 16; ++shape) {
        restart(shape);
        bool valid = true;
        for (int tick = 1; tick <= 257; ++tick) {
            const int step = tick / 2;
            const bool attack = (shape & 4) != 0;
            const bool alternate = (shape & 2) != 0;
            int level = step % 32;
            if (step >= 32 && !(shape & 8)) level = 0;
            else if (step >= 32 && (shape & 1)) level = attack != alternate ? 31 : 0;
            else if (attack == (alternate && (step / 32) % 2)) level = 31 - level;
            if (ym.tapRaw(1) != levels[level]) valid = false;
        }
        if (!valid) std::fprintf(stderr, "YM envelope mismatch: R13=$%X\n", shape);
        checkBool("YM envelope: period, hold and repeat", valid, true);
    }
}

// Rejeu de R13 sur la grille interne 250 kHz. Scénario de part et d'autre
// d'un front inspiré de jenska/ym2149, emulation/bus_timing_test.go @ 2c482fb.
static void testYmEnvelopeRestartEdge() {
    constexpr int cyclesPerTick = 32, edge = 8, frames = 32;
    auto render = [](int rewriteCycle) {
        YM2149 ym;
        ym.reset();
        ym.setStfLowPass(false);
        ym.setHpfBypass(true);
        int64_t cycle = 0;
        ym.setCycleClock([&] { return cycle; });
        auto write = [&](uint8_t reg, uint8_t value) {
            ym.write8(0, reg);
            ym.write8(2, value);
        };
        write(7, 0x3f);
        write(8, 0x10);
        write(11, 2);
        write(13, 8);  // enveloppe descendante répétée
        if (rewriteCycle >= 0) {
            cycle = rewriteCycle;
            write(13, 8);  // même valeur, mais redémarrage du motif et du diviseur
        }
        std::array<float, frames> pcm{};
        ym.synthesizeFrame(pcm.data(), frames, ym.ym250Hz(), frames * cyclesPerTick);
        return pcm;
    };
    const auto base = render(-1);
    const auto before = render(edge * cyclesPerTick - 1);
    const auto after = render(edge * cyclesPerTick + 1);
    checkBool("YM R13: no effect ahead of the write",
              std::equal(base.begin(), base.begin() + edge - 1, before.begin())
              && std::equal(base.begin(), base.begin() + edge, after.begin()), true);
    // À la remontée, applyPwm250 transmet le maximum du DAC tel quel.
    // À la sortie suivante, la période 2 repart sur le deuxième tick.
    checkBool("YM R13: restart before the eighth tick",
              before[edge - 1] == base[0] && before[edge - 1] > base[edge - 1]
              && before[edge] < before[edge - 1], true);
    checkBool("YM R13: restart after the eighth tick",
              after[edge] == base[0] && after[edge] > base[edge]
              && after[edge + 1] < after[edge], true);
}

// Même chronologie de registres, découpages différents des blocs de sortie.
// Inspiré de jenska/ym2149, emulation/determinism_test.go @ 2c482fb.
static void testYmAudioBlocks() {
    auto render = [](bool split) {
        YM2149 ym;
        ym.reset();
        auto write = [&](uint8_t reg, uint8_t value) {
            ym.write8(0, reg);
            ym.write8(2, value);
        };
        write(0, 113);
        write(6, 11);
        write(7, 0x36); // voie A avec bruit et ton
        write(8, 0x10);
        write(11, 23);
        write(13, 0x0e);
        std::vector<float> pcm(2048);
        unsigned pos = 0;
        for (unsigned end : {317u, 991u, 2048u}) {
            while (pos < end) {
                unsigned n = end - pos;
                if (split) n = std::min(n, 1 + pos % 37);
                ym.synthesize(pcm.data() + pos, n, 48000);
                pos += n;
            }
            if (end == 317) write(6, 5);
            if (end == 991) write(13, 0x0e);
        }
        return pcm;
    };
    const auto reference = render(false);
    checkBool("YM audio: non-silent timeline", std::any_of(reference.begin(), reference.end(),
              [](float v) { return std::abs(v) > 0.001f; }), true);
    checkBool("YM audio: identical samples across block sizes", reference == render(true), true);
}

// [A] gwEm, Mega ST 2, oscilloscope, Alive 9 (nov. 2004), une seule voie :
// http://alive.atari.org/alive9/ymvolum.php. Niveaux fixes, normalisés à $F.
static void testYmFixedVolume() {
    constexpr double measured[] = {0, .005, .008, .012, .018, .024, .036, .048,
                                   .069, .095, .139, .191, .287, .407, .648, 1};
    YM2149 ym;
    ym.reset();
    ym.write8(0, 7); ym.write8(2, 0x3f); // portes du ton et du bruit ouvertes
    double amplitude[16];
    for (int level = 0; level < 16; ++level) {
        ym.write8(0, 8); ym.write8(2, level);
        ym.tapApplyRegs();
        amplitude[level] = ym.tapRaw(1);
    }
    const double span = amplitude[15] - amplitude[0];
    checkBool("YM fixed volume: positive full scale", span > 0, true);
    if (!(span > 0)) return;
    double maxError = 0;
    for (int level = 0; level < 16; ++level) {
        const double ratio = (amplitude[level] - amplitude[0]) / span;
        maxError = std::max(maxError, std::abs(ratio - measured[level]));
        std::printf("  YM $%X NeoST %.4f, Mega ST 2 %.3f\n", level, ratio, measured[level]);
    }
    // Budget de non-régression sur l'écart constaté, en fraction de pleine échelle.
    // L'article ne donne ni dispersion inter-machine ni incertitude instrumentale.
    checkBool("YM fixed volume: within 0.02 of measured full scale", maxError <= .020, true);
}

// Trames de longueurs différentes, tampon hôte corrigé de ±8 échantillons.
// Comparer au générateur avancé en une fois sur la durée physique totale.
static void testYmFrameClock() {
    {
        Machine m(1u << 20, CpuCore::Moira, MachineType::St);
        m.reconfigure(1u << 20, CpuCore::Moira, MachineType::Ste);
        checkHex("ST to STE: YM follows SCLK", m.psg.ym250Hz(), 8010613 / 32);
        m.reconfigure(1u << 20, CpuCore::Moira, MachineType::St);
        checkHex("STE to ST: YM follows bus", m.psg.ym250Hz(), neost::pacing::busHzExact() / 32);
    }
    for (bool ste : {false, true}) {
        YM2149 ym, ref;
        int64_t origin = 28;
        ym.reset();
        ref.reset();
        ym.setCycleClock([] { return int64_t(0); }, [&] { return origin; });
        for (auto* chip : {&ym, &ref}) {
            if (ste) chip->setClk2Hz(YM2149::kSteClk2Hz);
            auto set = [&](int reg, int value) {
                chip->write8(0, uint8_t(reg));
                chip->write8(2, uint8_t(value));
            };
            set(0, 113);
            set(7, 0x3e);
            set(8, 15);
        }
        ref.tapApplyRegs();
        std::array<float, 968> pcm{};
        for (int i = 0; i < 31; ++i) {
            const int cycles = 160256 - 4 * (i % 3);
            ym.synthesizeFrame(pcm.data(), i % 2 ? 952 : 968, 48000, cycles);
            origin += cycles;
        }
        const int64_t bus = neost::pacing::busHzExact();
        ref.tapRaw(int(origin * (ste ? 8010613 : bus) / (32 * bus)));
        int errors = 0;
        for (int i = 0; i < 512; ++i)
            if (ref.tapRaw(1) != ym.tapRaw(1)) ++errors;
        checkHex(ste ? "STE YM phase follows SCLK across frames"
                     : "ST YM phase follows bus across frames", errors, 0);
    }
}

// [A] Paulo Simoes, 1040 STF de 1986, Atari-Forum p182287 et p190278.
// tools/check_st_ym_measurements.py recalcule ce témoin depuis psgstrep.tab,
// indépendamment du chemin registres → mixeur → index du DAC de NeoST.
static void testYmStReplay() {
    const char* mixing = neost::env::get("NEOST_YM_MIXING");
    if (mixing && !std::strcmp(mixing, "model")) return; // modèle alternatif non mesuré
    YM2149 ym;
    ym.reset();
    const auto set = [&](int reg, int value) {
        ym.write8(0, uint8_t(reg));
        ym.write8(2, uint8_t(value));
    };
    set(7, 0x3f);
    std::array<uint8_t, 8192> bytes{};
    for (unsigned i = 0; i < 4096; ++i) {
        set(8, i & 15);
        set(9, (i >> 4) & 15);
        set(10, i >> 8);
        ym.tapApplyRegs();
        const auto level = uint16_t(std::lround(65119 * ym.tapRaw(1)));
        bytes[i * 2] = uint8_t(level >> 8);
        bytes[i * 2 + 1] = uint8_t(level);
    }
    checkHex("YM ST Replay: 4096 measured fixed-level combinations",
             neost::crc32(bytes.data(), bytes.size()), 0x4b1c5ae4u);
}

// -----------------------------------------------------------------------------
//  YM2149 — file d'écritures horodatées : le DOMAINE des registres empilés par
//  write8 et la garde qui le vérifie au chargement doivent coïncider. Ni machine
//  ni ROM : un YM2149 nu et une StateArchive suffisent.
// -----------------------------------------------------------------------------
static void testYmEventDomain() {
    std::printf("YM2149 (domaine des écritures horodatées)\n");
    // Aller-retour d'un événement portant `reg`, comme le fait Machine::saveState.
    auto roundTrip = [](uint8_t reg) {
        YM2149 psg;
        psg.reset();
        psg.setCycleClock([] { return int64_t(0); });   // active le modèle « push »
        if (reg == 15) psg.setPortBDac(true);           // DAC Pro Sound branché
        psg.write8(0xFF8800, reg);
        psg.write8(0xFF8802, 0x40);
        std::vector<uint8_t> buf;
        { StateArchive s = StateArchive::saver(buf); psg.serialize(s); }
        YM2149 back;
        StateArchive l = StateArchive::loader(buf.data(), buf.size());
        back.serialize(l);
        return l.ok();
    };
    checkBool("R13 (enveloppe) : etat accepte", roundTrip(13), true);
    // ⚠ Régression : le DAC Pro Sound a élargi le push de write8 à R15, mais la
    // garde de relecture exigeait encore reg < 14 — un save-state LÉGITIME pris avec
    // une écriture R15 en file était refusé au chargement (« invariant rejected »).
    checkBool("R15 sous DAC Pro Sound : etat accepte", roundTrip(15), true);
}

// -----------------------------------------------------------------------------
//  ACIA MIDI 6850 — TDRE (« émetteur prêt ») doit tomber à CHAQUE écriture de
//  données, que l'IRQ d'émission soit armée ou non : c'est le seul frein d'un
//  pilote qui SCRUTE le statut. Ni machine ni ROM : un Mfp, un Scheduler, une ACIA.
// -----------------------------------------------------------------------------
static void testMidiTdre() {
    std::printf("ACIA MIDI (TDRE, frein de l'émetteur)\n");
    Mfp mfp; Scheduler sched; MidiAcia midi(mfp);
    midi.setScheduler(&sched);
    constexpr uint32_t kCtrl = 0xFFFC04, kData = 0xFFFC06;
    auto tdre = [&] { return (midi.read8(kCtrl) >> 1) & 1; };

    // `cr` = valeur du registre de contrôle (bits 5-6 = 01 → IRQ d'émission armée).
    auto ecritUnOctet = [&](uint8_t cr) {
        midi.reset();
        midi.write8(kCtrl, 0x03);            // master reset
        midi.write8(kCtrl, cr);
        midi.write8(kData, 0x90);
        return tdre();
    };
    checkBool("TIE armé : TDRE tombe",   ecritUnOctet(0x35) == 0, true);
    // ⚠ Régression : TDRE n'était modélisé QUE sous TIE. Un pilote scrutant le
    // statut (le cas de Notator, cf. Hatari midi.c:243) le voyait éternellement à
    // 1 et émettait sans jamais attendre — 1000 octets collés au même cycle.
    checkBool("TIE coupé : TDRE tombe aussi", ecritUnOctet(0x15) == 0, true);
    checkBool("RIE seul : TDRE tombe aussi",  ecritUnOctet(0x95) == 0, true);

    // Le master reset, LUI, remet bien l'émetteur au repos.
    midi.reset(); midi.write8(kCtrl, 0x15); midi.write8(kData, 0x90);
    checkBool("émetteur occupé après écriture", tdre() == 0, true);
    midi.write8(kCtrl, 0x03);
    // [B] MC6850 § Interrupt Request p. 6 : TDRE inhibé sous master reset, relu à 1 à sa sortie.
    checkBool("master reset tenu : TDRE inhibé", tdre() == 0, true);
    midi.write8(kCtrl, 0x15);
    checkBool("master reset : émetteur au repos", tdre() == 1, true);

    // Un pilote qui scrute n'enchaîne pas les octets sans attendre.
    midi.reset(); midi.write8(kCtrl, 0x03); midi.write8(kCtrl, 0x15);
    int envoyes = 0;
    for (int i = 0; i < 50 && tdre(); ++i) { midi.write8(kData, uint8_t(i)); ++envoyes; }
    checkBool("scrutation : 1 seul octet avant l'attente", envoyes == 1, true);

    // Débordement du récepteur : le 6850 perd le NOUVEL octet et garde l'ancien
    // (acia.c, état STOP_BIT). Jeter le plus ancien faisait disparaître le STATUS
    // d'un message MIDI et laissait des octets de données orphelins.
    midi.setLoopback(true);
    midi.reset(); midi.write8(kCtrl, 0x03); midi.write8(kCtrl, 0x15);
    // Octets déjà reçus : le transport TX est gardé par midi_serial_logic.
    midi.receiveExternal(0x90); midi.receiveExternal(0x3C); midi.receiveExternal(0x40);
    const uint8_t o1 = midi.read8(kData), o2 = midi.read8(kData);
    checkBool("débordement : le status $90 survit", o1 == 0x90, true);
    checkBool("débordement : relire RDR garde $90", o2 == 0x90, true);
}

// -----------------------------------------------------------------------------
//  APPAREILS HOMONYMES — désigner sans ambiguïté
//
//  Deux machines du MÊME MODÈLE branchées ensemble (le cas d'un studio : deux
//  claviers identiques) portent EXACTEMENT le même nom d'affichage. Les désigner par
//  le nom seul, c'est ouvrir deux fois le même appareil et laisser l'autre muet.
//  L'index n'est pas la solution non plus : il se renumérote au débranchement d'un
//  voisin, et la config se mettrait à piloter la mauvaise machine.
//
//  On ne peut PAS éprouver ça sur le matériel du développeur (un seul appareil
//  branché) : c'est exactement pourquoi l'appariement est une fonction PURE.
// -----------------------------------------------------------------------------
static void testMidiHomonymes() {
    std::printf("Appareils MIDI homonymes (appariement nom + identifiant)\n");
    using neost::midi::Endpoint;
    using neost::midi::Wanted;
    using neost::midi::matchEndpoints;
    using neost::midi::displayLabel;

    // Deux claviers identiques + un troisième appareil.
    const std::vector<Endpoint> have = {
        {"Piano 88", "111"}, {"Piano 88", "222"}, {"Circuit Tracks MIDI", "333"}};

    // (1) Deux entrées de config par le NOM SEUL (config d'avant les identifiants) :
    //     elles doivent tomber sur DEUX points distincts, pas deux fois le premier.
    {
        const auto pick = matchEndpoints({{"Piano 88", ""}, {"Piano 88", ""}}, have);
        checkBool("homonymes : deux entrées, deux points distincts",
                  pick.size() == 2 && pick[0] == 0 && pick[1] == 1, true);
    }

    // (2) L'IDENTIFIANT prime, et il prime AVANT que le nom ne serve : sans cette
    //     priorité, l'entrée par nom raflerait le point que l'autre réclamait par son
    //     identifiant. Ici le second veut explicitement « 111 » — il doit l'obtenir.
    {
        const auto pick = matchEndpoints({{"Piano 88", ""}, {"Piano 88", "111"}}, have);
        checkBool("homonymes : l'identifiant passe avant le nom",
                  pick.size() == 2 && pick[1] == 0 && pick[0] == 1, true);
    }

    // (3) LE bénéfice de l'identifiant : l'ordre d'énumération change au rebranchement
    //     (débrancher un voisin renumérote tout). Le nom seul suivrait la position ;
    //     l'identifiant, lui, retrouve la bonne machine.
    {
        const std::vector<Endpoint> reordonne = {
            {"Circuit Tracks MIDI", "333"}, {"Piano 88", "222"}, {"Piano 88", "111"}};
        const auto pick = matchEndpoints({{"Piano 88", "111"}}, reordonne);
        checkBool("homonymes : l'identifiant survit à la renumérotation",
                  pick.size() == 1 && pick[0] == 2, true);
    }

    // (4) Appareil ABSENT : -1, et surtout il ne vole pas le point d'un autre.
    {
        const auto pick = matchEndpoints({{"Fantôme", "999"}, {"Piano 88", ""}}, have);
        checkBool("homonymes : l'absent rend -1", pick.size() == 2 && pick[0] == -1, true);
        checkBool("homonymes : et ne vole rien au suivant", pick.size() == 2 && pick[1] == 0, true);
    }

    // (5) Étiquettes : le suffixe n'apparaît QUE s'il y a ambiguïté — sinon on
    //     alourdirait toutes les listes pour rien.
    checkBool("homonymes : étiquette suffixée #1", displayLabel(have, 0) == "Piano 88 #1", true);
    checkBool("homonymes : étiquette suffixée #2", displayLabel(have, 1) == "Piano 88 #2", true);
    checkBool("homonymes : nom unique laissé nu",
              displayLabel(have, 2) == "Circuit Tracks MIDI", true);

    // (6) APPRENTISSAGE des identifiants — le scénario même de la fonctionnalité :
    //     deux homonymes branchés, config d'avant (uid vides). Chaque ligne doit
    //     apprendre l'identifiant de SON point, jamais deux fois le même. Le bug
    //     chassé le 2026-08-30 : les deux lignes apprenaient « 111 », et au
    //     débranchement du premier clavier le masque de canaux de la seconde
    //     pilotait le mauvais appareil (le repli par nom masquait l'erreur tant
    //     que les deux restaient branchés).
    {
        using neost::midi::learnUids;
        // openEndpoints() rend les points OUVERTS dans l'ordre de la config :
        // l'entrée 0 a été appariée au point « 111 », la 1 au point « 222 ».
        const std::vector<neost::midi::OpenEndpoint> open = {{"Piano 88", "111", 0}, {"Piano 88", "222", 1}};
        std::vector<Wanted> cfgw = {{"Piano 88", ""}, {"Piano 88", ""}};
        checkBool("apprentissage : il a bien appris", learnUids(cfgw, open), true);
        checkBool("apprentissage : la 1re ligne prend le 1er point", cfgw[0].uid == "111", true);
        checkBool("apprentissage : la 2e ligne prend le 2e — jamais deux fois le même",
                  cfgw[1].uid == "222", true);
    }
    // (6b) Un uid DÉJÀ connu est réservé : la ligne vide apprend l'AUTRE point,
    //      même si le point connu vient en premier dans la liste ouverte.
    {
        using neost::midi::learnUids;
        const std::vector<neost::midi::OpenEndpoint> open = {{"Piano 88", "111", 0}, {"Piano 88", "222", 1}};
        std::vector<Wanted> cfgw = {{"Piano 88", "111"}, {"Piano 88", ""}};
        learnUids(cfgw, open);
        checkBool("apprentissage : l'uid déjà connu est réservé", cfgw[1].uid == "222", true);
    }
    // (6c) UN seul homonyme branché pour DEUX lignes vides : la seconde reste vide —
    //      on ne sait pas lequel des deux claviers c'est, et apprendre faux est pire
    //      que ne rien apprendre.
    {
        using neost::midi::learnUids;
        const std::vector<neost::midi::OpenEndpoint> open = {{"Piano 88", "111", 0}};
        std::vector<Wanted> cfgw = {{"Piano 88", ""}, {"Piano 88", ""}};
        learnUids(cfgw, open);
        checkBool("apprentissage : un seul point, une seule ligne servie",
                  cfgw[0].uid == "111" && cfgw[1].uid.empty(), true);
    }

    // (6d) ALSA : l'identifiant tiré du NOM LONG de la carte (adresse USB, cf.
    //      MidiEndpoint.hpp). Noms longs au format de usb_audio_make_longname.
    {
        using neost::midi::alsaBusAddress;
        using neost::midi::alsaUid;
        checkStr("alsa : adresse USB extraite",
                 alsaBusAddress("Novation Circuit Tracks at usb-0000:00:14.0-2, full speed"),
                 "usb-0000:00:14.0-2");
        checkStr("alsa : prise derrière un hub",
                 alsaBusAddress("M-Audio Keystation 88 at usb-0000:00:1d.0-1.4, full speed"),
                 "usb-0000:00:1d.0-1.4");
        // Un produit dont le NOM contient « at » : c'est le DERNIER qui compte.
        checkStr("alsa : « at » dans le nom du produit",
                 alsaBusAddress("Beat at Home Pad at usb-0000:00:14.0-3, high speed"),
                 "usb-0000:00:14.0-3");
        checkStr("alsa : sans vitesse", alsaBusAddress("Foo at usb-0000:00:14.0-5"),
                 "usb-0000:00:14.0-5");
        // Préréglage du pilote sans chemin, ou client sans carte : PAS d'identifiant.
        checkStr("alsa : pas d'adresse, pas d'identifiant", alsaUid("Roland UM-ONE", 0), "");
        checkStr("alsa : identifiant = adresse + port",
                 alsaUid("Novation Circuit Tracks at usb-0000:00:14.0-2, full speed", 0),
                 "alsa:usb-0000:00:14.0-2/0");

        // LE scénario de l'item : deux claviers du même modèle, identifiants appris
        // (prises 2 et 3), puis UN SEUL branché — celui de la prise 3. Avant, sans
        // identifiant, la PREMIÈRE ligne homonyme le prenait, avec le canal de l'autre.
        const std::string longA = "Keystation 88 at usb-0000:00:14.0-2, full speed";
        const std::string longB = "Keystation 88 at usb-0000:00:14.0-3, full speed";
        const std::vector<Endpoint> seulB = {{"Keystation 88: Keystation 88 MIDI 1", alsaUid(longB, 0)}};
        const auto pick = matchEndpoints({{"Keystation 88: Keystation 88 MIDI 1", alsaUid(longA, 0)},
                                          {"Keystation 88: Keystation 88 MIDI 1", alsaUid(longB, 0)}},
                                         seulB);
        checkBool("alsa : un seul homonyme branché va à SA ligne",
                  pick.size() == 2 && pick[0] == -1 && pick[1] == 0, true);
    }

    // Entre deux scans, deux claviers homonymes peuvent échanger leur place :
    // le nombre de connexions suffit à détecter un ajout, mais pas un échange.
    {
        using neost::midi::OpenEndpoint;
        using neost::midi::needsReconnect;
        const std::vector<Wanted> want = {{"Piano 88", "111"}, {"Piano 88", "222"}};
        const std::vector<OpenEndpoint> open = {{"Piano 88", "111", 0}};
        checkBool("reconnexion : un appareil durablement absent", needsReconnect(want, {have[0]}, open), false);
        checkBool("reconnexion : un second clavier revient", needsReconnect(want, have, open), true);
        checkBool("reconnexion : remplacement entre deux scans", needsReconnect(want, {have[1]}, open), true);
        checkBool("reconnexion : même point mais mauvaise ligne et canal",
                  needsReconnect(want, {have[1]}, {{"Piano 88", "222", 0}}), true);
        checkBool("reconnexion : renuméroter les ports conserve les connexions",
                  needsReconnect(want, {have[1], have[0]}, {open[0], {"Piano 88", "222", 1}}), false);
    }
    {
        std::vector<Wanted> want = {{"Piano 88", "ancien"}, {"Piano 88", ""}};
        checkBool("apprentissage : un remplacement ne change pas la ligne absente",
                  neost::midi::learnUids(want, {{"Piano 88", "333", 0}}), false);
        checkBool("apprentissage : la ligne absente reste sans identifiant", want[1].uid.empty(), true);
        want[0].uid.clear();
        checkBool("apprentissage : si la première ouverture échoue, la seconde apprend son identifiant",
                  neost::midi::learnUids(want, {{"Piano 88", "333", 1}}) &&
                  want[0].uid.empty() && want[1].uid == "333", true);
    }

    // (8) LONGUEUR D'UN MESSAGE COURT — la table de vérité de winmm.
    //     MM_MIM_DATA livre un message empaqueté dans un mot de 32 bits SANS dire
    //     combien d'octets comptent. Pousser les trois aveuglément ajoute une donnée
    //     fantôme derrière tout message à un seul paramètre, et le running status
    //     l'avale en silence : la note suivante part sur la mauvaise hauteur, sans
    //     rien dans les journaux. Éprouvé ici, donc sur macOS et Linux aussi, où
    //     aucun clavier n'est branché en CI.
    {
        using neost::midi::shortMessageLength;
        checkBool("winmm : Note On = 3 octets",         shortMessageLength(0x90) == 3, true);
        checkBool("winmm : Note Off = 3 octets",        shortMessageLength(0x85) == 3, true);
        checkBool("winmm : Control Change = 3 octets",  shortMessageLength(0xB0) == 3, true);
        checkBool("winmm : Pitch Bend = 3 octets",      shortMessageLength(0xEF) == 3, true);
        checkBool("winmm : Program Change = 2 octets",  shortMessageLength(0xC3) == 2, true);
        checkBool("winmm : Channel Pressure = 2 octets", shortMessageLength(0xD0) == 2, true);
        checkBool("winmm : Song Position = 3 octets",   shortMessageLength(0xF2) == 3, true);
        checkBool("winmm : Song Select = 2 octets",     shortMessageLength(0xF3) == 2, true);
        checkBool("winmm : Tune Request = 1 octet",     shortMessageLength(0xF6) == 1, true);
        // Temps réel : un octet, et c'est ce qui porte l'horloge d'un séquenceur.
        checkBool("winmm : horloge $F8 = 1 octet",      shortMessageLength(0xF8) == 1, true);
        checkBool("winmm : Start $FA = 1 octet",        shortMessageLength(0xFA) == 1, true);
        checkBool("winmm : Active Sensing $FE = 1 octet", shortMessageLength(0xFE) == 1, true);
        // Une DONNÉE n'est pas un message : 0 dit « ne rien pousser ». Sans ce cas,
        // un mot mal formé ferait entrer un octet orphelin dans le flux fusionné.
        checkBool("winmm : une donnée n'est pas un message", shortMessageLength(0x40) == 0, true);
        checkBool("winmm : $00 n'est pas un message",   shortMessageLength(0x00) == 0, true);
    }
}

// -----------------------------------------------------------------------------
//  MIDI IN MATÉRIEL — l'ACIA tire les octets à 31250 bauds
//
//  Un appareil branché livre ses octets sur le thread de CoreMIDI/ALSA, quand ça lui
//  chante. La PREMIÈRE version les poussait dans l'ACIA une fois par trame, ce qui
//  plafonnait l'entrée à 2 octets/trame (le 6850 n'en tient pas plus) — mesuré
//  1,76 o/trame, soit ~143 o/s en mono contre 3125 o/s sur un vrai câble : un accord
//  de dix notes mettait 0,2 s à entrer. C'est désormais l'ACIA qui TIRE, sur son
//  horloge série (Scheduler::MIDI_RX, 2560 cycles = 10 bits à 31250 bauds).
//
//  On éprouve ici le chemin de production complet — MidiInHost + MidiAcia + Scheduler
//  — sans le moindre appareil branché.
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
//  SPLITTER CLAVIER — zones de notes → canal (audio/MidiZones.hpp)
//
//  Une source = un canal ne suffit pas pour jouer basse et piano sur un seul
//  clavier maître. Grammaire, routage des notes et des contrôleurs, persistance dans
//  neost.cfg, et le chemin complet MidiInHost → ACIA du ST.
// -----------------------------------------------------------------------------
static void testMidiZones() {
    std::printf("Splitter clavier (zones MIDI IN)\n");
    using namespace neost::appconfig;
    using neost::midi::KeyZone;
    using neost::midi::parseZones;
    using neost::midi::formatZones;

    // (1) GRAMMAIRE : la forme canonique se relit à l'identique ; espaces tolérés ;
    //     une note seule vaut une plage d'une note ; transposition négative.
    {
        std::vector<KeyZone> z;
        checkBool("zones : basse/piano lus", parseZones(" 0-59:2 , 60-127:1+12 ", z), true);
        checkBool("zones : deux zones", z.size() == 2, true);
        checkBool("zones : zone 2 = 60-127 canal 1 +12",
                  z.size() == 2 && z[1] == KeyZone{60, 127, 1, 12}, true);
        checkStr("zones : forme canonique", formatZones(z), "0-59:2,60-127:1+12");
        checkBool("zones : note seule et transposition négative",
                  parseZones("36:10-24", z) && z.size() == 1 && z[0] == KeyZone{36, 36, 10, -24}, true);
        checkStr("zones : note seule réécrite", formatZones(z), "36:10-24");
        checkBool("zones : chaîne vide = aucune zone, valide", parseZones("", z) && z.empty(), true);
    }
    // (2) REFUS : une zone à moitié comprise jouerait au mauvais endroit en silence.
    //     Tout ou rien — la liste rendue est vide.
    {
        std::vector<KeyZone> z;
        const char* const mauvais[] = {"0-59", "0-128:1", "60-50:1", "0-59:17", "0-59:1+200",
                                       "0-59:1,", "a-b:1", "0-59:1;60-127:2", "0-59:1|x",
                                       "00000-5:1"};
        bool tousRefuses = true;
        for (const char* m : mauvais)
            if (parseZones(m, z) || !z.empty()) { tousRefuses = false; std::printf("    accepté : %s\n", m); }
        checkBool("zones : les chaînes fautives sont refusées en bloc", tousRefuses, true);
    }

    // Chemin COMPLET MidiInHost (canalisation + zones + fusion) : on lit le flux fusionné.
    const auto drain = [](MidiInHost& in) {
        std::vector<uint8_t> flux; uint8_t b = 0;
        while (in.tryPop(b)) flux.push_back(b);
        return flux;
    };
    std::vector<KeyZone> split;
    parseZones("0-59:2,60-127:1+12", split);

    // (3) NOTES : main gauche canal 2, main droite canal 1 une octave plus haut ; la
    //     Note Off suit EXACTEMENT le même chemin, sinon la note resterait tenue.
    {
        MidiInHost in;
        const uint8_t s[] = {0x90, 48, 100,  0x90, 64, 90,  0x80, 48, 0,  0x80, 64, 0};
        in.pushForTest(0, s, sizeof s, 0, split);
        const std::vector<uint8_t> attendu = {0x91, 48, 100,  0x90, 76, 90,
                                              0x81, 48, 0,    0x80, 76, 0};
        checkBool("zones : chaque main sur son canal, Note Off comprise", drain(in) == attendu, true);
    }
    // (4) CONTRÔLEURS : la pédale de maintien va à TOUTES les zones (une fois par canal
    //     distinct) ; le système (horloge) passe intact, une seule fois.
    {
        MidiInHost in;
        const uint8_t s[] = {0xB0, 64, 127, 0xF8, 0xE0, 0x00, 0x50};
        in.pushForTest(0, s, sizeof s, 0, split);
        const std::vector<uint8_t> attendu = {0xB1, 64, 127,  0xB0, 64, 127,  0xF8,
                                              0xE1, 0x00, 0x50,  0xE0, 0x00, 0x50};
        checkBool("zones : pédale et pitch bend sur chaque canal de zone", drain(in) == attendu, true);
    }
    // (5) CANAL 0 = celui de la source APRÈS forçage ; note hors zone JETÉE ;
    //     transposition qui sort du clavier MIDI : jetée aussi.
    {
        MidiInHost in;
        std::vector<KeyZone> z;
        parseZones("0-59:0,100-127:3+40", z);
        const uint8_t s[] = {0x90, 40, 64,   // zone 1, canal de la source → forcé 5
                             0x90, 70, 64,   // hors zone : jetée
                             0x90, 100, 64}; // 100+40 = 140 > 127 : jetée
        in.pushForTest(0, s, sizeof s, 5, z);
        const std::vector<uint8_t> attendu = {0x94, 40, 64};
        checkBool("zones : canal 0 = forçage de la source ; hors zone et hors clavier jetés",
                  drain(in) == attendu, true);
    }
    // (6) SUPERPOSITION : deux zones qui se chevauchent jouent deux sons ; deux zones
    //     qui produiraient le MÊME message ne le doublent pas.
    {
        MidiInHost in;
        std::vector<KeyZone> z;
        parseZones("0-127:1,0-127:2+7,40-80:1", z);
        const uint8_t s[] = {0x90, 60, 64};
        in.pushForTest(0, s, sizeof s, 0, z);
        const std::vector<uint8_t> attendu = {0x90, 60, 64,  0x91, 67, 64};
        checkBool("zones : superposition sans doublon", drain(in) == attendu, true);
    }
    // (7) SANS zones : le comportement d'avant, octet pour octet (canalisation seule).
    {
        MidiInHost in;
        const uint8_t s[] = {0x90, 60, 64, 0xB0, 1, 10};
        in.pushForTest(0, s, sizeof s, 2);
        const std::vector<uint8_t> attendu = {0x91, 60, 64, 0xB1, 1, 10};
        checkBool("zones : aucune zone = canalisation seule, inchangée", drain(in) == attendu, true);
    }
    // (8) JUSQU'AU ST : le flux découpé traverse l'ACIA au débit du câble.
    {
        Mfp mfp; Scheduler sched; MidiAcia midi{mfp}; MidiInHost in;
        midi.setScheduler(&sched);
        sched.setCallback(Scheduler::MIDI_RX, [&midi] { midi.onRxPace(); });
        midi.setRxSource([&in](uint8_t& b) { return in.tryPop(b); });
        midi.write8(0xFFFC04, 0x03); midi.write8(0xFFFC04, 0x15);   // comme le TOS : master reset, puis 8N1
        const uint8_t s[] = {0x90, 48, 100, 0x90, 64, 90};
        in.pushForTest(0, s, sizeof s, 0, split);
        std::vector<uint8_t> recu;
        for (int i = 0; i < 100 && recu.size() < 6; ++i) {
            sched.runTo(sched.now() + 640);
            while (midi.read8(0xFFFC04) & 0x01) recu.push_back(midi.read8(0xFFFC06));
        }
        const std::vector<uint8_t> attendu = {0x91, 48, 100, 0x90, 76, 90};
        checkBool("zones : le ST lit les deux mains sur deux canaux", recu == attendu, true);
    }
    // (9) PERSISTANCE : 4e champ de midi_in_devices=, écrit seulement s'il y a des
    //     zones — une config sans splitter garde la ligne qu'elle avait.
    {
        Config c;
        c.midiInDevices = {{"Keystation 88", 0, "uid1", split}, {"Pad", 10, "", {}}};
        std::ostringstream os;
        writeConfigKeys(os, c, true);
        const std::string texte = os.str();
        checkBool("zones cfg : 4e champ écrit pour la source découpée",
                  texte.find("Keystation 88|0|uid1|0-59:2,60-127:1+12") != std::string::npos, true);
        checkBool("zones cfg : pas de 4e champ sans zones",
                  texte.find("Pad|10|\n") != std::string::npos, true);
        Config relu;
        std::istringstream is(texte);
        std::string ligne;
        while (std::getline(is, ligne)) parseConfigLine(relu, ligne);
        checkBool("zones cfg : relues à l'identique",
                  relu.midiInDevices.size() == 2 && relu.midiInDevices[0].zones == split
                  && relu.midiInDevices[1].zones.empty(), true);
        Config fautif;
        parseConfigLine(fautif, "midi_in_devices=Pad|0||0-59");
        checkBool("zones cfg : champ illisible ignoré, l'appareil reste",
                  fautif.midiInDevices.size() == 1 && fautif.midiInDevices[0].zones.empty(), true);
    }
}

// -----------------------------------------------------------------------------
//  MIDI TIME CODE tiré du transport du ST (audio/MidiTimecode.hpp)
//
//  Le format (Quarter Frame, Full Frame, drop-frame) puis le générateur : un ST qui
//  émet Start et son horloge doit produire le code temporel du temps ÉMULÉ écoulé,
//  et un retour par Song Position Pointer doit retomber sur le temps déjà joué.
// -----------------------------------------------------------------------------
static void testMidiTimecode() {
    std::printf("MIDI Time Code (transport du ST → MTC)\n");
    namespace mtc = neost::midi::mtc;
    using mtc::Timecode;

    // (1) Étiquettes. 25 i/s : image 1500 = 1 min. Drop-frame 29,97 : la minute 1
    //     commence à ;02 (numéros 0 et 1 sautés), la minute 10 à ;00 (non sautée).
    checkBool("mtc : 25 i/s, 1500 images = 00:01:00:00",
              mtc::fromFrames(1500, 25) == Timecode{0, 1, 0, 0}, true);
    checkBool("mtc : 30 i/s, 108000 images = 01:00:00:00",
              mtc::fromFrames(108000, 30) == Timecode{1, 0, 0, 0}, true);
    checkBool("mtc : drop-frame, image 1800 = 00:01:00;02",
              mtc::fromFrames(1800, 29) == Timecode{0, 1, 0, 2}, true);
    checkBool("mtc : drop-frame, image 1799 = 00:00:59;29",
              mtc::fromFrames(1799, 29) == Timecode{0, 0, 59, 29}, true);
    checkBool("mtc : drop-frame, image 17982 = 00:10:00;00 (minute 10 non sautée)",
              mtc::fromFrames(17982, 29) == Timecode{0, 10, 0, 0}, true);

    // (2) Quarter Frames et Full Frame de 01:23:45:17 en 25 i/s (code de cadence 1).
    {
        const Timecode tc{1, 23, 45, 17};
        const uint8_t attendu[8] = {0x01, 0x11, 0x2D, 0x32, 0x47, 0x51, 0x61, 0x72};
        bool ok = true;
        for (int p = 0; p < 8; ++p) ok = ok && mtc::quarterFrameData(tc, 25, p) == attendu[p];
        checkBool("mtc : huit pièces de 01:23:45:17 @ 25", ok, true);
        uint8_t ff[10];
        mtc::fullFrame(tc, 25, ff);
        const uint8_t ffAttendu[10] = {0xF0, 0x7F, 0x7F, 0x01, 0x01, 0x21, 23, 45, 17, 0xF7};
        checkBool("mtc : Full Frame", std::memcmp(ff, ffAttendu, 10) == 0, true);
        checkHex("mtc : pièce 7 en drop-frame (code 2)", mtc::quarterFrameData(tc, 29, 7), 0x74);
    }

    // (3) GÉNÉRATEUR. 120 BPM = 48 horloges/s. Start au cycle 1000, première horloge
    //     au cycle 2000 : c'est ELLE le temps 0 (l'esclave part à l'horloge suivante).
    const double hz = neost::pacing::kCpuHz;
    const int64_t clk = int64_t(hz / 48.0);
    struct Msg { std::vector<uint8_t> b; int64_t c; };
    std::vector<Msg> sortie;
    const auto emit = [&sortie](const uint8_t* m, int l, int64_t c) {
        sortie.push_back({std::vector<uint8_t>(m, m + l), c});
    };
    mtc::Generator g(hz);
    g.setRate(25);
    int64_t c = 1000;
    g.observe(0xFA, c, emit);
    checkBool("mtc : Start → Full Frame 00:00:00:00",
              sortie.size() == 1 && sortie[0].b.size() == 10 && sortie[0].b[5] == 0x20
              && sortie[0].b[6] == 0 && sortie[0].b[7] == 0 && sortie[0].b[8] == 0, true);
    sortie.clear();
    c = 2000;
    const int64_t t0 = c;
    // Deux secondes d'horloge (96 horloges), le générateur avancé à chaque horloge.
    for (int i = 0; i < 96; ++i) {
        g.advance(c, emit);
        g.observe(0xF8, c, emit);
        c += clk;
    }
    g.advance(t0 + int64_t(2.0 * hz) - 1, emit);
    // 2 s à 25 i/s = 50 images = 200 Quarter Frames.
    checkInt("mtc : 200 Quarter Frames en 2 s @ 25", long(sortie.size()), 200);
    checkBool("mtc : le premier part à la première horloge",
              !sortie.empty() && sortie[0].c == t0 && sortie[0].b[0] == 0xF1 && sortie[0].b[1] == 0x00, true);
    {
        // Le 9e (pièce 0 du 2e groupe) code l'image 2, à 2/25 s du départ.
        const bool ok = sortie.size() > 8 && sortie[8].b[1] == 0x02
                     && std::llabs(sortie[8].c - (t0 + int64_t(hz * 2.0 / 25.0))) <= 1;
        checkBool("mtc : 2e groupe = image 2, à 80 ms", ok, true);
        // Pièces 0..7 dans l'ordre, et le dernier groupe code 00:00:01:23 (image 48).
        bool ordre = true;
        for (std::size_t i = 0; i < sortie.size(); ++i) ordre = ordre && (sortie[i].b[1] >> 4) == int(i & 7);
        checkBool("mtc : pièces 0-7 en ordre croissant", ordre, true);
        const std::size_t g0 = sortie.size() - 8;
        const int f = (sortie[g0].b[1] & 0x0F) | ((sortie[g0 + 1].b[1] & 1) << 4);
        const int s = (sortie[g0 + 2].b[1] & 0x0F) | ((sortie[g0 + 3].b[1] & 3) << 4);
        checkBool("mtc : dernier groupe = 00:00:01:23", s == 1 && f == 23, true);
    }

    // (4) Stop, SPP sur la double-croche 8 (= 1 s à 120 BPM), Continue : Full Frame
    //     00:00:01:00 — lu dans l'HISTORIQUE de ce qui a été joué.
    g.observe(0xFC, c, emit);
    sortie.clear();
    c += 100000;
    g.observe(0xF2, c, emit); g.observe(0x08, c, emit); g.observe(0x00, c, emit);
    checkBool("mtc : SPP → Full Frame 00:00:01:00",
              sortie.size() == 1 && sortie[0].b.size() == 10 && sortie[0].b[7] == 1 && sortie[0].b[8] == 0, true);
    sortie.clear();
    g.observe(0xFB, c, emit);
    c += 50000;
    const int64_t t1 = c;
    g.observe(0xF8, c, emit);                  // départ à cette horloge
    g.advance(t1 + 64, emit);       // 64 cycles : la troncature de la période
    checkBool("mtc : Continue repart en Quarter Frames à 00:00:01:00",
              sortie.size() >= 2 && std::llabs(sortie.back().c - t1) <= 64 && sortie.back().b[0] == 0xF1
              && sortie.back().b[1] == 0x00, true);

    // Arrêt entre deux doubles-croches. Le séquenceur se tait cinq secondes avant
    // de reprendre : le premier Quarter Frame doit coder la position annoncée.
    {
        mtc::Generator pause(24000);
        pause.setRate(24);
        sortie.clear();
        pause.observe(0xFA, 0, emit);
        pause.observe(0xF8, 100, emit);
        pause.observe(0xF8, 600, emit);   // 120 BPM : deux horloges par image
        pause.observe(0xFC, 601, emit);
        sortie.clear();
        pause.observe(0xFB, 120100, emit);
        pause.observe(0xF8, 120600, emit);
        pause.advance(120600, emit);
        // À 24 i/s, le numéro envoyé est toujours pair ([B] MIDI 1.0 96.1, p. PDF 119) : le Full
        // Frame dit 1, le premier Quarter Frame part une image plus tard, à l'image 2.
        checkBool("mtc : après une pause, Full Frame à l'image 1",
                  sortie.size() == 1 && sortie[0].b.size() == 10 && sortie[0].b[8] == 1, true);
        pause.advance(121600, emit);
        checkBool("mtc : à 24 i/s, premier Quarter Frame à l'image 2",
                  sortie.size() == 2 && sortie[1].b == std::vector<uint8_t>{0xF1, 2}
                  && sortie[1].c == 121600, true);
        pause.observe(0xFC, 121601, emit);
        pause.observe(0xF2, 121602, emit);
        pause.observe(1, 121603, emit);
        pause.observe(0, 121604, emit);
        checkBool("mtc : le silence conserve le tempo du SPP (une double-croche = 3 images)",
                  sortie.back().b.size() == 10 && sortie.back().b[7] == 0 && sortie.back().b[8] == 3, true);
    }

    // (5) Coupé : rien ne sort, mais le transport est suivi.
    {
        mtc::Generator off(hz);
        std::vector<Msg> rien;
        const auto e2 = [&rien](const uint8_t* m, int l, int64_t cc) {
            rien.push_back({std::vector<uint8_t>(m, m + l), cc});
        };
        off.observe(0xFA, 0, e2); off.observe(0xF8, 10, e2); off.advance(int64_t(hz), e2);
        checkBool("mtc : coupé, rien ne sort", rien.empty() && off.running(), true);
    }

    // (6) Config : midi_mtc relu, valeur inconnue → coupé.
    {
        using namespace neost::appconfig;
        Config cfg;
        parseConfigLine(cfg, "midi_mtc=29");
        checkInt("mtc cfg : 29,97 relu", cfg.midiMtc, 29);
        parseConfigLine(cfg, "midi_mtc=26");
        checkInt("mtc cfg : cadence inconnue → coupé", cfg.midiMtc, 0);
    }
}

static void testMidiInJitter() {
    std::printf("MIDI IN hôte (horloge série → ACIA)\n");
    constexpr uint32_t kCtrl = 0xFFFC04, kData = 0xFFFC06;
    constexpr int64_t kByte = 2560;          // 10 bits à 31250 bauds

    struct Rig {
        Mfp mfp; Scheduler sched; MidiAcia midi{mfp}; MidiInHost in;
        Rig() {
            midi.setScheduler(&sched);
            sched.setCallback(Scheduler::MIDI_RX, [this] { midi.onRxPace(); });
            midi.setRxSource([this](uint8_t& b) { return in.tryPop(b); });
            midi.write8(kCtrl, 0x03); midi.write8(kCtrl, 0x15);   // comme le TOS : master reset, puis 8N1
        }
        bool rdrf() { return (midi.read8(kCtrl) & 0x01) != 0; }
    };

    // (1) CADENCE : un accord de 9 octets n'entre pas d'un bloc, il entre au débit du
    //     câble — ni plus vite (ce serait irréel), ni plus lentement (c'était le bug).
    {
        Rig r;
        const uint8_t accord[9] = {0x90, 0x3C, 0x40, 0x90, 0x40, 0x40, 0x90, 0x43, 0x40};
        r.in.pushForTest(0, accord, sizeof accord);
        // Le flux fusionné COMPACTE le running status : les deux notes suivantes
        // n'ont pas à répéter $90. Même musique, 7 octets au lieu de 9 — et c'est
        // ce que ferait un vrai boîtier de fusion.
        const std::vector<uint8_t> attendu = {0x90, 0x3C, 0x40, 0x40, 0x40, 0x43, 0x40};
        std::vector<uint8_t> recu;
        int64_t fin = -1;
        for (int i = 0; i < 200 && recu.size() < attendu.size(); ++i) {
            r.sched.runTo(r.sched.now() + kByte / 4);      // pas fin : 4 par octet
            while (r.rdrf()) {                              // le ST vide la puce
                recu.push_back(r.midi.read8(kData));
                if (recu.size() == attendu.size()) fin = r.sched.now();
            }
        }
        checkBool("accord : les 3 notes arrivent", recu == attendu, true);
        // 7 octets = 7 périodes série au plus tôt. La borne haute interdit le retour
        // du plafond par trame : à 2 octets/trame il aurait fallu ~4 trames, soit
        // plus de 400 000 cycles, contre ~18 000 ici.
        checkBool("accord : pas plus vite que le câble", fin >= 7 * kByte, true);
        checkBool("accord : pas plus lentement non plus", fin >= 0 && fin < 10 * kByte, true);
    }

    // (2) DÉBIT SOUTENU : 200 octets doivent entrer en 200 périodes série (3125 o/s),
    //     pas en 100 trames. C'est la propriété que l'ancienne version violait.
    {
        Rig r;
        // De VRAIS messages : les octets passent par un décodeur, qui jette à raison
        // les données orphelines. 66 note-on = 198 octets ; le running status du flux
        // fusionné les compacte à 2 octets après le premier, et rappelle le statut une
        // fois toutes les seize notes tues, d'où 136 octets attendus.
        std::vector<uint8_t> flot;
        for (int i = 0; i < 66; ++i) {
            flot.push_back(0x90); flot.push_back(uint8_t(1 + i)); flot.push_back(0x40);
        }
        r.in.pushForTest(0, flot.data(), flot.size());
        const std::size_t attendu = 66 * 2 + 4;   // statut aux notes 1, 18, 35 et 52
        std::size_t lus = 0;
        const int64_t budget = 150 * kByte;               // le flux + marge
        while (r.sched.now() < budget) {
            r.sched.runTo(r.sched.now() + kByte / 4);
            while (r.rdrf()) { r.midi.read8(kData); ++lus; }
        }
        checkBool("débit : le flux entier en ~autant de périodes série", lus == attendu, true);
        checkBool("débit : rien perdu côté hôte", r.in.dropped() == 0, true);
    }

    // (3) OVERRUN DU MATÉRIEL : si le ST ne lit pas, c'est le 6850 qui perd — et il
    //     perd le NOUVEL octet en gardant l'ancien (acia.c, état STOP_BIT). Jeter le
    //     plus ancien ferait disparaître le STATUS d'un message et laisserait des
    //     données orphelines. L'hôte, lui, ne retient plus rien pour l'éviter.
    {
        Rig r;
        // Un message complet, puis de quoi noyer la puce (running status : 2 octets
        // par note supplémentaire). Le flux commence par 90 3C : seul le RDR
        // contenant $90 peut survivre quand aucune lecture CPU ne le vide.
        std::vector<uint8_t> flot = {0x90, 0x3C, 0x40};
        for (int i = 0; i < 20; ++i) { flot.push_back(0x90); flot.push_back(uint8_t(0x40 + i)); flot.push_back(0x40); }
        r.in.pushForTest(0, flot.data(), flot.size());
        // ⚠ Par PETITS PAS : une source ne tire qu'UNE fois par appel à runTo (modèle
        // Hatari, cf. le masque `fired` du Scheduler). Un runTo d'un bloc de 20
        // périodes ne ferait donc entrer qu'un octet — ce serait mesurer le test, pas
        // la puce. L'émulateur avance lui aussi par quanta courts.
        for (int i = 0; i < 20 * 4; ++i) r.sched.runTo(r.sched.now() + kByte / 4);
        // Personne ne lit : un seul RDR, les caractères suivants sont perdus.
        const uint8_t o1 = r.midi.read8(kData), o2 = r.midi.read8(kData);
        checkBool("overrun 6850 : le premier octet survit", o1 == 0x90, true);
        checkBool("overrun 6850 : RDR persistant relu",    o2 == 0x90, true);
    }

    // (3b) SAVE-STATE CROISÉ : un état sauvé SANS appareil MIDI IN, rechargé (F7)
    //      pendant qu'un clavier est branché. Le Scheduler restaure ses échéances —
    //      celles de l'état sauvé, où MIDI_RX est éteint — mais la source hôte, elle,
    //      est toujours là : sans réarmement au chargement, plus rien ne tire et
    //      l'entrée MIDI meurt en silence (bug chassé le 2026-08-30).
    {
        // L'état « d'avant » : une machine sans appareil (source jamais branchée).
        std::vector<uint8_t> etat;
        {
            Mfp mfp0; Scheduler sched0; MidiAcia midi0{mfp0};
            midi0.setScheduler(&sched0);
            StateArchive sv = StateArchive::saver(etat);
            sched0.serialize(sv); midi0.serialize(sv);     // même ordre que Machine
        }
        // La machine « d'aujourd'hui » : un clavier branché, un octet en attente.
        Rig r;
        const uint8_t note[3] = {0x90, 0x3C, 0x40};
        r.in.pushForTest(0, note, 3);
        StateArchive ld = StateArchive::loader(etat.data(), etat.size());
        r.sched.serialize(ld); r.midi.serialize(ld);       // F7 : sched puis midi
        std::size_t lus = 0;
        for (int i = 0; i < 5 * 4; ++i) {
            r.sched.runTo(r.sched.now() + kByte / 4);
            while (r.rdrf()) { r.midi.read8(kData); ++lus; }
        }
        checkBool("save-state croisé : l'entrée MIDI survit au chargement", lus == 3, true);
    }

    // (4) TAMPON HÔTE PLEIN : au-delà de kMaxJitter, c'est le MESSAGE NEUF ENTIER
    //     qui tombe — jamais un fragment, qui laisserait des octets orphelins dans
    //     le flux. Le tampon absorbe une rafale livrée plus vite que 31250 bauds,
    //     il ne stocke pas indéfiniment.
    {
        MidiInHost in3;
        std::vector<uint8_t> trop = {0x90, 0x01, 0x40};      // marqueur du PLUS ANCIEN
        for (int i = 0; i < 2000; ++i) {
            trop.push_back(0x90); trop.push_back(0x02); trop.push_back(0x40);
        }
        in3.pushForTest(0, trop.data(), trop.size());
        checkBool("tampon plein : le trop-plein est compté", in3.dropped() > 0, true);
        uint8_t a = 0, b = 0;
        checkBool("tampon plein : c'est le NEUF qui tombe, pas l'ancien",
                  in3.tryPop(a) && in3.tryPop(b) && a == 0x90 && b == 0x01, true);
    }

    // (5) FUSION : deux claviers joués ENSEMBLE. Leurs octets arrivent entrelacés ;
    //     ce qui entre dans le ST doit être des messages INTACTS. C'est toute la
    //     raison d'être d'un boîtier de fusion — entrelacer des octets bruts
    //     donnerait « 90 90 3C 40 40 40 », du charabia.
    {
        MidiInHost in;
        const uint8_t a1[2] = {0x90, 0x3C};                  // clavier A : message ENTAMÉ
        const uint8_t b1[3] = {0x90, 0x40, 0x40};            // clavier B : message COMPLET
        const uint8_t a2[1] = {0x40};                        // clavier A : sa fin
        in.pushForTest(0, a1, 2);
        in.pushForTest(1, b1, 3);
        in.pushForTest(0, a2, 1);
        std::vector<uint8_t> flux; uint8_t b = 0;
        while (in.tryPop(b)) flux.push_back(b);
        // B sort en entier (il a fini le premier), puis A. Le statut de A est OMIS :
        // il est identique à celui déjà posé — running status, et c'est correct.
        const std::vector<uint8_t> attendu = {0x90, 0x40, 0x40, 0x3C, 0x40};
        checkBool("fusion : les messages restent intacts et ordonnés", flux == attendu, true);
    }

    // (6) CANALISATION : deux claviers émettent tous deux sur le canal 1. Sans
    //     réécriture du canal, un séquenceur ne peut PAS les séparer et tout finit
    //     sur la même piste. Forcés sur 1 et 2, ils deviennent enregistrables sur
    //     deux pistes simultanément.
    {
        MidiInHost in;
        const uint8_t note[3] = {0x90, 0x3C, 0x40};
        in.pushForTest(0, note, 3, 1);                       // clavier A → canal 1
        in.pushForTest(1, note, 3, 2);                       // clavier B → canal 2
        std::vector<uint8_t> flux; uint8_t b = 0;
        while (in.tryPop(b)) flux.push_back(b);
        const std::vector<uint8_t> attendu = {0x90, 0x3C, 0x40, 0x91, 0x3C, 0x40};
        checkBool("canalisation : deux sources, deux canaux distincts", flux == attendu, true);
    }

    // (7) TEMPS RÉEL : l'horloge MIDI ($F8) peut tomber N'IMPORTE OÙ, y compris
    //     entre deux messages en running status, et ne doit PAS casser ce running
    //     status — sinon la note suivante serait lue comme un message neuf.
    {
        MidiInHost in;
        const uint8_t s[7] = {0x90, 0x3C, 0x40, 0xF8, 0x3E, 0x40, 0xF8};
        in.pushForTest(0, s, 7);
        std::vector<uint8_t> flux; uint8_t b = 0;
        while (in.tryPop(b)) flux.push_back(b);
        const std::vector<uint8_t> attendu = {0x90, 0x3C, 0x40, 0xF8, 0x3E, 0x40, 0xF8};
        checkBool("temps réel : l'horloge passe sans casser le running status",
                  flux == attendu, true);
    }

    // (8) Un dump exactement à la taille du tampon de sortie doit passer entier.
    {
        neost::midi::Parser prs;
        std::vector<uint8_t> msg;
        const auto emit = [&msg](const uint8_t* m, int len) { msg.assign(m, m + len); };
        prs.byte(0xF0, emit);
        for (std::size_t i = 0; i < neost::midi::Parser::kMaxSysex - 2; ++i)
            prs.byte(uint8_t(i & 0x7F), emit);
        prs.byte(0xF7, emit);
        checkBool("sysex borné : accepte exactement le message limite",
                  msg.size() == neost::midi::Parser::kMaxSysex, true);
        checkBool("sysex borné : messages $F0 … $F7 intacts",
                  !msg.empty() && msg.front() == 0xF0 && msg.back() == 0xF7, true);
        // Un SysEx COURT traverse intact — la borne ne doit toucher que l'excès.
        msg.clear();
        const uint8_t court[5] = {0xF0, 0x43, 0x12, 0x00, 0xF7};
        for (uint8_t b2 : court) prs.byte(b2, emit);
        checkBool("sysex borné : un dump court passe intact",
                  msg == std::vector<uint8_t>(court, court + 5), true);
    }
}

static void testIkbdTdre() {
    std::printf("ACIA clavier (TDRE, frein de l'émetteur)\n");
    Mfp mfp; Scheduler sched; Ikbd ikbd(mfp);
    ikbd.setScheduler(&sched);
    constexpr uint32_t kCtrl = 0xFFFC00, kData = 0xFFFC02;
    auto tdre = [&] { return (ikbd.read8(kCtrl) >> 1) & 1; };

    auto ecritUnOctet = [&](uint8_t cr) {
        ikbd.write8(kCtrl, 0x03);            // master reset
        ikbd.write8(kCtrl, cr);
        ikbd.write8(kData, 0x12);            // commande IKBD quelconque
        return tdre();
    };
    checkBool("TIE armé : TDRE tombe",        ecritUnOctet(0x20) == 0, true);
    // ⚠ Régression : TDRE n'était modélisé QUE sous TIE — la boucle « btst #1 »
    // d'Ikbdws passait sans attendre, tous les octets d'une commande au même cycle.
    checkBool("TIE coupé : TDRE tombe aussi", ecritUnOctet(0x96) == 0, true);
    ikbd.write8(kCtrl, 0x03);
    // [B] MC6850 § Interrupt Request p. 6 : TDRE inhibé sous master reset, relu à 1 à sa sortie.
    checkBool("master reset tenu : TDRE inhibé", tdre() == 0, true);
    ikbd.write8(kCtrl, 0x96);
    checkBool("master reset : émetteur au repos", tdre() == 1, true);
}

// -----------------------------------------------------------------------------
//  RTC RP5C15 — la seconde se compte en CYCLES. Elle doit valoir une seconde de la
//  base de temps de la MACHINE (trame × Hz), pas une constante : sinon l'horloge
//  dérive contre le reste, et un logiciel qui attend « une seconde » en comptant
//  ses trames retombe juste avant le tic. Ni machine ni ROM : une horloge factice.
// -----------------------------------------------------------------------------
static void testRtcSecond() {
    std::printf("RTC RP5C15 (une seconde = base de temps machine)\n");
    const int64_t kSec = 160256 * 50;        // PAL 50 Hz : cycles d'une trame × Hz
    int64_t clk = 0;
    Rtc rtc;
    rtc.setClock([&clk] { return clk; });
    rtc.setSecondCycles(kSec);
    Rtc::DateTime dt{};
    dt.sec = 59; dt.min = 59; dt.hour = 23; dt.wday = 6; dt.day = 31; dt.month = 12; dt.year = 99;
    rtc.setDateTime(dt);
    (void)rtc.getDateTime();                 // amorce la phase du diviseur sur clk = 0

    clk = kSec - 1;
    checkBool("juste avant la seconde : pas de tic", rtc.getDateTime().sec == 59, true);
    // ⚠ Régression : avec la constante figée d'avant (8021248 au lieu de 8012800),
    // ce tic tombait 8448 cycles TROP TARD — la cartouche Atari Field Service (test
    // L, Mega ST) attendait une seconde comptée en trames et lisait « C1 clock
    // increment error ».
    clk = kSec;
    const Rtc::DateTime a = rtc.getDateTime();
    checkBool("à la seconde pile : tic",          a.sec == 0 && a.min == 0 && a.hour == 0, true);
    checkBool("débordement calendaire complet",   a.day == 1 && a.month == 1 && a.year == 0, true);
    checkBool("jour de semaine avancé",           a.wday == 0, true);
    // Trois secondes machine = exactement trois tics (pas d'arrondi qui en perde un).
    clk = 4 * kSec;
    checkBool("3 s de plus = 3 tics", rtc.getDateTime().sec == 3, true);

    // TIMER EN = bit3 du registre MODE ($FFFC3B) : à 0 le COMPTEUR est arrêté.
    // Vérifié sur machine réelle émulée : TOS 1.02 et EmuTOS écrivent $9 puis $8 au
    // boot — ils ne basculent que le bit0 (banque) et laissent TIMER EN posé. Seule
    // la cartouche Atari Field Service le coupe, pour figer l'heure avant relecture.
    constexpr uint32_t kMode = 0xFFFC21 + 13 * 2;
    rtc.write8(kMode, 0x00);                       // compteur arrêté
    const int fige = rtc.getDateTime().sec;
    clk += 5 * kSec;
    checkBool("TIMER EN coupé : l'heure est figée", rtc.getDateTime().sec == fige, true);
    rtc.write8(kMode, 0x08);                       // compteur réarmé
    checkBool("TIMER EN réarmé : retenue délivrée", rtc.getDateTime().sec == fige + 1, true);
    clk += kSec;
    checkBool("TIMER EN réarmé : l'heure repart", rtc.getDateTime().sec == fige + 2, true);
}

// -----------------------------------------------------------------------------
//  A29 — « puce nue + Scheduler » étendu au BLITTER.
//
//  POURQUOI. Le blitter n'était couvert que par deux étalons PIXEL (blitter_timer,
//  blitter_hog). Quand l'un rougit, le verdict est « 3 400 px divergents à
//  (112,57) » et l'enquête commence. Une table de vérité, elle, dit « le masque de
//  fin ne s'applique plus au premier mot » ou « la tranche non-hog fait 63 accès au
//  lieu de 64 ». Étage manquant entre la logique pure et le pixel.
//
//  Ni machine ni ROM : un Bus (512 Ko de RAM), un Scheduler, un Blitter.
// -----------------------------------------------------------------------------
namespace {

constexpr uint32_t BLT = 0xFF8A00;      // base des registres blitter
constexpr uint32_t SRC = 0x020000;      // zones de travail en RAM
constexpr uint32_t DST = 0x030000;

struct BlitRig {
    Bus       bus{512u * 1024u};
    Scheduler sched;
    Blitter   blit{bus};

    BlitRig() {
        blit.reset();
        blit.setScheduler(&sched);
        // Ce que Machine fait pour de vrai (Machine.cpp) : sans ce câblage,
        // l'échéance Scheduler::BLITTER est POSÉE mais personne ne la sert — le
        // blit non-hog ne démarre jamais et le test mesurerait du vide.
        sched.setCallback(Scheduler::BLITTER, [this] { blit.onSlice(); });
    }

    void poke16(uint32_t addr, uint16_t v) { bus.write16(addr, v); }
    uint16_t peek16(uint32_t addr) { return bus.read16(addr); }

    // Programme un blit « une ligne, xCount mots » et le LANCE (l'écriture de
    // $FF8A3C est ce qui démarre le matériel, cf. Blitter::write16).
    void program(int xCount, int yCount, int hop, int lop,
                 uint16_t em1 = 0xFFFF, uint16_t em2 = 0xFFFF, uint16_t em3 = 0xFFFF,
                 uint8_t skew = 0, int srcInc = 2, int dstInc = 2) {
        blit.write16(BLT + 0x20, uint16_t(srcInc));      // src X inc
        blit.write16(BLT + 0x22, 2);                     // src Y inc
        blit.write32(BLT + 0x24, SRC);
        blit.write16(BLT + 0x28, em1);
        blit.write16(BLT + 0x2A, em2);
        blit.write16(BLT + 0x2C, em3);
        blit.write16(BLT + 0x2E, uint16_t(dstInc));      // dst X inc
        blit.write16(BLT + 0x30, 2);                     // dst Y inc
        blit.write32(BLT + 0x32, DST);
        blit.write16(BLT + 0x36, uint16_t(xCount));
        blit.write16(BLT + 0x38, uint16_t(yCount));
        blit.write8 (BLT + 0x3A, uint8_t(hop));
        blit.write8 (BLT + 0x3B, uint8_t(lop));
        blit.write16(BLT + 0x3D - 1, uint16_t((0xC0 << 8) | skew));   // BUSY+HOG puis skew
        sched.runTo(sched.nextDue());                 // PRE_START existe aussi en HOG
    }
};

}  // namespace

static void testBlitterTruthTable() {
    std::printf("Blitter (puce nue + Scheduler : table de vérité)\n");

    // --- 1. Copie simple : HOP=2 (source), LOP=3 (D=S), masques pleins ---------
    {
        BlitRig r;
        for (int i = 0; i < 4; ++i) r.poke16(SRC + i * 2, uint16_t(0x1000 + i));
        for (int i = 0; i < 5; ++i) r.poke16(DST + i * 2, 0xAAAA);   // le 5e est le témoin
        r.program(4, 1, /*hop*/2, /*lop*/3);
        checkBool("copie 4 mots : BUSY retombé (HOG)", r.blit.busy(), false);
        checkHex ("copie 4 mots : mot 0", r.peek16(DST + 0), 0x1000);
        checkHex ("copie 4 mots : mot 3", r.peek16(DST + 6), 0x1003);
        checkHex ("copie 4 mots : mot 4 INTACT", r.peek16(DST + 8), 0xAAAA);
    }

    // --- 2. Masques de fin : em1 au PREMIER mot, em3 au DERNIER ---------------
    // Le masque protège les bits de la destination qu'il laisse à 0 — c'est ce qui
    // permet de blitter un rectangle sans écraser les colonnes voisines.
    {
        BlitRig r;
        for (int i = 0; i < 3; ++i) { r.poke16(SRC + i * 2, 0xFFFF);
                                      r.poke16(DST + i * 2, 0x0000); }
        r.program(3, 1, 2, 3, /*em1*/0x00FF, /*em2*/0xFFFF, /*em3*/0xFF00);
        checkHex("masque em1 (1er mot)",     r.peek16(DST + 0), 0x00FF);
        checkHex("masque em2 (mot milieu)",  r.peek16(DST + 2), 0xFFFF);
        checkHex("masque em3 (dernier mot)", r.peek16(DST + 4), 0xFF00);
    }

    // --- 3. HOP et LOP : les quatre coins de la table -------------------------
    {
        BlitRig r;
        r.poke16(SRC, 0xF0F0);
        r.poke16(DST, 0xFF00);
        r.program(1, 1, /*hop*/0, /*lop*/3);            // HOP=0 : source = tout à 1
        checkHex("HOP=0 (uns) + LOP=3 (S)", r.peek16(DST), 0xFFFF);

        r.poke16(DST, 0xFF00);
        r.program(1, 1, 2, /*lop*/0);                   // LOP=0 : zéro
        checkHex("LOP=0 (zéro)", r.peek16(DST), 0x0000);

        r.poke16(DST, 0xFF00);
        r.program(1, 1, 2, /*lop*/15);                  // LOP=15 : uns
        checkHex("LOP=15 (uns)", r.peek16(DST), 0xFFFF);

        r.poke16(DST, 0xFF00);
        r.program(1, 1, 2, /*lop*/6);                   // LOP=6 : S XOR D
        checkHex("LOP=6 (S XOR D)", r.peek16(DST), 0x0FF0);

        r.poke16(DST, 0xFF00);
        r.program(1, 1, 2, /*lop*/1);                   // LOP=1 : S AND D
        checkHex("LOP=1 (S AND D)", r.peek16(DST), 0xF000);
    }

    // --- 4. Plusieurs lignes : les incréments Y sont appliqués ----------------
    {
        BlitRig r;
        for (int l = 0; l < 3; ++l) r.poke16(SRC + l * 2, uint16_t(0x2000 + l));
        r.program(1, 3, 2, 3);
        checkHex("3 lignes : ligne 0", r.peek16(DST + 0), 0x2000);
        checkHex("3 lignes : ligne 2", r.peek16(DST + 4), 0x2002);
        checkBool("3 lignes : BUSY retombé", r.blit.busy(), false);
    }

    // --- 5. La tranche NON-HOG fait exactement 64 accès bus -------------------
    // C'est LE chiffre que les étalons pixel ne savent pas dire. HOP=2/LOP=3 avec
    // masques pleins = 2 accès par mot (lecture source + écriture destination),
    // donc 32 mots par tranche. 40 mots demandés → la 1re tranche en fait 32, le
    // blitter reste BUSY, et la suivante finit le travail.
    {
        BlitRig r;
        for (int i = 0; i < 40; ++i) { r.poke16(SRC + i * 2, uint16_t(0x3000 + i));
                                       r.poke16(DST + i * 2, 0x0000); }
        r.blit.write16(BLT + 0x20, 2);  r.blit.write16(BLT + 0x22, 2);
        r.blit.write32(BLT + 0x24, SRC);
        r.blit.write16(BLT + 0x28, 0xFFFF); r.blit.write16(BLT + 0x2A, 0xFFFF);
        r.blit.write16(BLT + 0x2C, 0xFFFF);
        r.blit.write16(BLT + 0x2E, 2);  r.blit.write16(BLT + 0x30, 2);
        r.blit.write32(BLT + 0x32, DST);
        r.blit.write16(BLT + 0x36, 40); r.blit.write16(BLT + 0x38, 1);
        r.blit.write8 (BLT + 0x3A, 2);  r.blit.write8 (BLT + 0x3B, 3);
        r.blit.write16(BLT + 0x3C, 0x8000);        // BUSY sans HOG → tranches

        // Sans avancer l'ordonnanceur, rien n'a encore tourné : la 1re tranche est
        // DATÉE (phase PRE_START), elle n'est pas immédiate.
        checkBool("non-hog : BUSY armé, blit non fini", r.blit.busy(), true);
        checkHex ("non-hog : rien n'a encore été copié", r.peek16(DST), 0x0000);

        r.sched.runTo(64);                          // franchit l'échéance +8
        checkHex ("non-hog : mot 0 copié après la 1re tranche", r.peek16(DST), 0x3000);
        checkHex ("non-hog : mot 31 copié (32e mot)", r.peek16(DST + 31 * 2), 0x301F);
        checkHex ("non-hog : mot 32 PAS encore copié", r.peek16(DST + 32 * 2), 0x0000);
        checkBool("non-hog : BUSY toujours armé", r.blit.busy(), true);

        r.blit.onSlice();                           // tranche suivante
        checkHex ("non-hog : mot 39 copié après la 2e", r.peek16(DST + 39 * 2), 0x3027);
        checkBool("non-hog : BUSY retombé à la fin", r.blit.busy(), false);
    }

    // --- 6. Accès MOT vers le MFP : jugé sur ses deux octets ----------------------
    // L'octet pair $FFFA04 n'est pas décodé, l'impair $FFFA05 (DDR) l'est : le 68901
    // répond au cycle mot ([B] MC68901 § 2.1.3.2/2.1.3.4). Juger l'octet pair seul
    // (comme Hatari) faisait lire $0000 et jeter l'écriture.
    {
        BlitRig r;
        Mfp mfp;
        r.bus.mfp = &mfp;
        r.bus.write8(0xFFFA05, 0x5A);
        auto oneWord = [&](uint32_t src, uint32_t dst) {
            r.blit.write16(BLT + 0x20, 2);  r.blit.write16(BLT + 0x22, 2);
            r.blit.write32(BLT + 0x24, src);
            r.blit.write16(BLT + 0x28, 0xFFFF); r.blit.write16(BLT + 0x2A, 0xFFFF);
            r.blit.write16(BLT + 0x2C, 0xFFFF);
            r.blit.write16(BLT + 0x2E, 2);  r.blit.write16(BLT + 0x30, 2);
            r.blit.write32(BLT + 0x32, dst);
            r.blit.write16(BLT + 0x36, 1);  r.blit.write16(BLT + 0x38, 1);
            r.blit.write8 (BLT + 0x3A, 2);  r.blit.write8 (BLT + 0x3B, 3);
            r.blit.write16(BLT + 0x3C, 0xC000);       // BUSY+HOG
            r.sched.runTo(r.sched.nextDue());
        };
        r.poke16(DST, 0x0000);
        oneWord(0xFFFA04, DST);
        checkHex("blit mot depuis le MFP : DDR dans l'octet bas", r.peek16(DST) & 0xFF, 0x5A);
        r.poke16(SRC, 0x00A5);
        oneWord(SRC, 0xFFFA04);
        checkHex("blit mot vers le MFP : DDR écrit", r.bus.read8(0xFFFA05), 0xA5);
        r.bus.mfp = nullptr;
    }

    // --- 7. Falcon030 : blitter à 16 MHz selon le bit 2 de $FF8007 --------------------
    // [B] Release Notes du 29 avril 1992 : cinq cycles de 16 MHz par accès du blitter, soit
    // 2,5 cycles de 8 MHz ; [B] diagnostics Sparrow : bit 2 = horloge du blitter (cf.
    // Blitter::accessCycles). Copie HOG de N mots = 2N accès ; on compare N = 8 et N = 4.
    {
        auto span = [&](MachineType mt, uint8_t busCtl, int words) {
            BlitRig r;
            r.bus.machine = mt;
            if (mt == MachineType::Falcon) r.bus.write8(0xFF8007, busCtl);
            // Le temps volé se facture au CPU (Bus::stealBusCycles) : il en faut un, à l'arrêt.
            Cpu68k cpu{r.bus};
            r.bus.cpu = &cpu;
            cpu.setScheduler(&r.sched);
            r.sched.setLiveClock([&cpu] { return cpu.busClockNow(); });
            const int64_t t0 = r.sched.now();
            r.program(words, 1, 2, 3);
            while (r.blit.busy() && r.sched.nextDue() >= 0) r.sched.runTo(r.sched.nextDue());
            return r.sched.now() - t0;
        };
        const int64_t st = span(MachineType::Ste, 0, 8) - span(MachineType::Ste, 0, 4);
        const int64_t f16 = span(MachineType::Falcon, 0x25, 8) - span(MachineType::Falcon, 0x25, 4);
        const int64_t f8 = span(MachineType::Falcon, 0x21, 8) - span(MachineType::Falcon, 0x21, 4);
        checkHex("blitter STE : 4 cycles par accès (8 accès de plus)", uint32_t(st), 32);
        checkHex("blitter Falcon, $FF8007 bit 2 : 2,5 cycles par accès", uint32_t(f16), 20);
        checkHex("blitter Falcon, bit 2 à 0 : 4 cycles par accès", uint32_t(f8), 32);
    }
}

// -----------------------------------------------------------------------------
//  A29 — « puce nue + Scheduler » étendu au SON DMA (STE).
//
//  Les registres $FF8909/0B/0D (compteur d'adresse VIVANT) sont au cœur de la
//  refill du FIFO hors de cette puce nue (Machine pose la fenêtre) ; ils
//  n'étaient couverts par AUCUN test — un étalon pixel ne voit pas le son, et le
//  dump WAV ne dit pas OÙ le pointeur en était. Ni machine ni ROM : un Bus, un
//  Scheduler, un DmaSound.
// -----------------------------------------------------------------------------
namespace {

constexpr uint32_t SND = 0xFF8900;

struct SndRig {
    Bus       bus{512u * 1024u};
    Scheduler sched;
    DmaSound  snd{bus};

    SndRig() { snd.setScheduler(&sched); }

    void setStart(uint32_t a) {
        snd.write8(SND + 0x03, uint8_t(a >> 16));
        snd.write8(SND + 0x05, uint8_t(a >> 8));
        snd.write8(SND + 0x07, uint8_t(a));
    }
    void setEnd(uint32_t a) {
        snd.write8(SND + 0x0F, uint8_t(a >> 16));
        snd.write8(SND + 0x11, uint8_t(a >> 8));
        snd.write8(SND + 0x13, uint8_t(a));
    }
    uint32_t counter() {
        return (uint32_t(snd.read8(SND + 0x09)) << 16)
             | (uint32_t(snd.read8(SND + 0x0B)) << 8)
             |  uint32_t(snd.read8(SND + 0x0D));
    }
};

}  // namespace

static void testDmaSoundTruthTable() {
    std::printf("Son DMA STE (puce nue + Scheduler : table de vérité)\n");
    SndRig r;

    // --- 1. Masques d'adresse : 22 bits utiles, adresse PAIRE ----------------
    // L'octet haut est masqué à $3F (le compteur DMA n'a que 22 bits sur ST/STE
    // ≤ 4 Mo) et le bit0 de l'octet bas est ignoré (adresse paire). Une régression
    // ici pointerait le son hors RAM — sans qu'aucun pixel ne bouge.
    r.setStart(0xFFFFFF);
    checkHex("start : octet haut masqué à $3F", r.snd.read8(SND + 0x03), 0x3F);
    checkHex("start : octet bas forcé PAIR",    r.snd.read8(SND + 0x07), 0xFE);
    r.setEnd(0xFFFFFF);
    checkHex("end : octet haut masqué à $3F",   r.snd.read8(SND + 0x0F), 0x3F);
    checkHex("end : octet bas forcé PAIR",      r.snd.read8(SND + 0x13), 0xFE);

    // --- 2. $FF8900 est un registre MOT : l'octet PAIR relit 0, pas $FF ------
    // « move.w $FF8900,d0 » doit rendre $000x. Un $FF0x ferait lire au programme un
    // état de lecture qui n'existe pas.
    checkHex("$FF8900 (octet pair) relit 0", r.snd.read8(SND + 0x00), 0x00);

    // --- 3. Contrôle : quatre verrous ID0-3 relus, bits 4-7 à VSS ------------
    // Netlist 4081 (REGISTER.PIN) ; seuls play/repeat pilotent quelque chose.
    r.snd.write8(SND + 0x01, 0xFF);
    checkHex("contrôle : bits 0-3 tiennent", r.snd.read8(SND + 0x01), 0x0F);
    r.snd.write8(SND + 0x01, 0x00);
    checkHex("contrôle : arrêt", r.snd.read8(SND + 0x01), 0x00);

    // --- 4. Mode $FF8921 : masque $83 (mono + fréquence) --------------------
    // [B] Atari TT030 HW Reference Manual, « 8920 RW 0000 0000 a000 00bb » (cf. DmaSound.cpp).
    r.snd.write8(SND + 0x21, 0xFF);
    checkHex("mode : masque $83 (mono + fréquence)", r.snd.read8(SND + 0x21), 0x83);

    // --- 5. Le compteur VIVANT : à l'arrêt il montre l'adresse de DÉBUT ------
    r.setStart(0x020000);
    r.setEnd(0x020100);
    checkHex("compteur à l'arrêt = adresse de début (haut)", (r.counter() >> 16), 0x02);
    checkInt("compteur à l'arrêt = adresse de début",        long(r.counter()), 0x020000);

    // --- 6. Lecture : le pointeur AVANCE au fil des HBL, puis la trame finit --
    // C'est le comportement que le poll serré de $FF8909/0B/0D observe sur le vrai
    // matériel : le fetch DMA (8 octets par tic) est EN AVANCE sur la lecture DAC.
    for (int i = 0; i < 0x100; ++i) r.bus.write8(0x020000 + i, uint8_t(i));
    r.snd.write8(SND + 0x21, 0x83);                  // mono, 50 kHz
    r.snd.write8(SND + 0x01, 0x01);                  // PLAY
    checkBool("PLAY : la lecture est armée", (r.snd.read8(SND + 0x01) & 1) != 0, true);
    const uint32_t c0 = r.counter();
    for (int i = 0; i < 8; ++i) { r.sched.runTo(r.sched.now() + 512); r.snd.onHbl(); }
    checkBool("le compteur a AVANCÉ après 8 HBL", r.counter() > c0, true);
    checkBool("le compteur reste dans [start, end]",
              r.counter() >= 0x020000 && r.counter() <= 0x020100, true);

    // Sans repeat, la trame se termine et la lecture s'arrête d'elle-même.
    for (int i = 0; i < 400; ++i) { r.sched.runTo(r.sched.now() + 512); r.snd.onHbl(); }
    checkBool("fin de trame sans repeat : la lecture s'arrête",
              (r.snd.read8(SND + 0x01) & 1) == 0, true);

    // --- 7. Compteur 22 bits : une fin inférieure au début boucle par $000000 ----
    // [D] sndcnt.v:8-9 @ 4a6db7cc. Sur 24 bits (Hatari) le compteur traversait ROM et
    // cartouche et ne retrouvait la fin qu'après 16 Mo ; ici, 48 octets plus loin.
    {
        SndRig w;
        w.setStart(0x3FFFE0);
        w.setEnd(0x000010);
        w.snd.write8(SND + 0x21, 0x83);
        w.snd.write8(SND + 0x01, 0x01);
        bool sawLow = false;
        for (int i = 0; i < 64 && (w.snd.read8(SND + 0x01) & 1); ++i) {
            w.sched.runTo(w.sched.now() + 512); w.snd.onHbl();
            if (w.counter() <= 0x10) sawLow = true;
        }
        checkBool("compteur 22 bits : repasse par $000000", sawLow, true);
        checkBool("compteur 22 bits : trame finie après le bouclage",
                  (w.snd.read8(SND + 0x01) & 1) == 0, true);
    }

    // --- 8. Instruction RESET : la lecture s'arrête, début, fin et compteur à 0 ---
    // [B] Schéma STe C300780-001 f. 1 et 4 (XRESET = broche RESET du 68000 et du GST MCU),
    // ST-4081 f. 9, 7 et 1 (PORB suit la plage RESET), f. 13, 14 et 17 (cf.
    // DmaSound::resbReset). Avant le 2026-12-05, PLAY, REPEAT et la fin latchée tenaient.
    {
        SndRig w;
        w.setStart(0x020000);
        w.setEnd(0x020100);
        w.snd.write8(SND + 0x21, 0x83);
        w.snd.write8(SND + 0x01, 0x03);                  // PLAY + REPEAT
        for (int i = 0; i < 4; ++i) { w.sched.runTo(w.sched.now() + 512); w.snd.onHbl(); }
        w.snd.resbReset();
        checkHex("RESET : début (haut) à 0", w.snd.read8(SND + 0x03), 0x00);
        checkHex("RESET : début (bas) à 0",  w.snd.read8(SND + 0x07), 0x00);
        checkHex("RESET : PLAY et REPEAT effacés (SNDON, PD109)", w.snd.read8(SND + 0x01), 0x00);
        checkInt("RESET : compteur à 0", long(w.counter()), 0);
        checkHex("RESET : fin relue à 0 (deux étages)", w.snd.read8(SND + 0x11), 0x00);
        for (int i = 0; i < 4; ++i) { w.sched.runTo(w.sched.now() + 512); w.snd.onHbl(); }
        checkHex("RESET : la lecture ne repart pas seule", w.snd.read8(SND + 0x01), 0x00);
    }

    // --- 9. Fin de trame datée au fetch, hors DE -----------------------------
    // [B] ST-4081 feuille 20 : le MCU cherche dès que la FIFO a de la place, hors DE.
    // Trame mono 50 kHz de 64 octets : le dernier mot entre quand le DAC a tiré 56
    // octets, au cycle 8972, ligne 17 en plein DE (cycle 268 de la ligne) : fetch à la
    // fin de DE, 17×512 + 376 = 9080. Au HBL seul (Hatari) : 17×512 + 508 = 9212.
    {
        auto endCycle = [](bool window) {
            SndRig w;
            if (window) {
                w.snd.fetchWindowFrom = [](int64_t t) {
                    const int64_t c = t % 512;
                    return (c >= 56 && c < 376) ? t + (376 - c) : t;
                };
                w.sched.setCallback(Scheduler::DMASND, [&w] { w.snd.onFetchEvent(); });
            }
            w.setStart(0x020000);
            w.setEnd(0x020040);
            w.snd.write8(SND + 0x21, 0x83);
            w.snd.write8(SND + 0x01, 0x01);
            for (int64_t t = 1; t < 20 * 512; ++t) {
                w.sched.runTo(t);
                if (t % 512 == 508) w.snd.onHbl();
                if (!(w.snd.read8(SND + 0x01) & 1)) return t;
            }
            return int64_t(-1);
        };
        checkInt("fin de trame au HBL sans fenêtre (Mega STE, Hatari)", long(endCycle(false)), 9212);
        checkInt("fin de trame à la sortie de DE (STE)", long(endCycle(true)), 9080);
    }
}

// -----------------------------------------------------------------------------
//  A29 — « puce nue + Scheduler » étendu au FDC / DMA disquette.
//
//  Le contrôleur DMA ($FF8600-$FF860F) n'était exercé QUE par des boots complets :
//  une régression sur le masque d'adresse ou sur le compteur de secteurs ne se
//  voyait qu'au bout d'un chargement raté, sans dire lequel des deux. Ni machine ni
//  ROM : un Bus, un YM2149, un Mfp, un Scheduler, un Fdc — et pas de disquette.
// -----------------------------------------------------------------------------
namespace {

constexpr uint32_t FDCR = 0xFF8600;

struct FdcRig {
    Bus       bus{512u * 1024u};
    YM2149    psg;
    Mfp       mfp;
    Scheduler sched;
    Fdc       fdc{bus, psg, mfp};

    FdcRig() {
        fdc.setScheduler(&sched);
        // Ce que Machine fait pour de vrai : sans ce câblage, la machine à états du
        // WD1772 est datée mais jamais servie — le RESTORE du reset resterait BUSY
        // pour toujours et le statut ne dirait rien.
        sched.setCallback(Scheduler::FDC, [this] { fdc.onFdcEvent(); });
        fdc.reset(true);                                    // reset FROID
    }
    // Laisse la machine à états dérouler (le reset lance un RESTORE).
    void settle(int64_t cycles = 4'000'000) { sched.runTo(sched.now() + cycles); }

    void setMode(uint16_t m) {                       // $FF8606, mot big-endian
        fdc.write8(FDCR + 0x06, uint8_t(m >> 8));
        fdc.write8(FDCR + 0x07, uint8_t(m));
    }
    void setDmaAddr(uint32_t a) {
        fdc.write8(FDCR + 0x09, uint8_t(a >> 16));
        fdc.write8(FDCR + 0x0B, uint8_t(a >> 8));
        fdc.write8(FDCR + 0x0D, uint8_t(a));
    }
    uint32_t dmaAddr() {
        return (uint32_t(fdc.read8(FDCR + 0x09)) << 16)
             | (uint32_t(fdc.read8(FDCR + 0x0B)) << 8)
             |  uint32_t(fdc.read8(FDCR + 0x0D));
    }
};

}  // namespace

static void testFdcTruthTable() {
    std::printf("FDC / DMA disquette (puce nue + Scheduler : table de vérité)\n");
    FdcRig r;

    // --- 1. Adresse DMA : relisible, PAIRE, et bornée par la taille RAM ------
    // Bit 0 toujours 0. Octet haut : 6 bits sur ST ([A] rapporté, Hatari, relevé sur STF), 8 sur STE
    // ([B] ST-4081 feuille 16, vecteurs COMB.PRN) — un diagnostic qui relit le compteur pour vérifier
    // le nombre d'octets transférés voit tout de suite une régression ici.
    r.setDmaAddr(0x123456);
    checkInt("adresse DMA relisible (paire)", long(r.dmaAddr()), 0x123456);
    r.setDmaAddr(0x123457);
    checkInt("adresse DMA : bit0 forcé à 0",  long(r.dmaAddr()), 0x123456);
    const MachineType rigMachine = r.bus.machine;
    r.bus.machine = MachineType::St;
    r.setDmaAddr(0xFFFFFE);
    checkInt("adresse DMA, ST : octet haut masqué à $3F (512 Ko)",
             long(r.dmaAddr()), 0x3FFFFE);
    r.bus.machine = MachineType::Ste;
    r.setDmaAddr(0xFFFFFE);
    checkInt("adresse DMA, STE : 24 bits", long(r.dmaAddr()), 0xFFFFFE);
    r.bus.machine = rigMachine;

    // --- 2. Compteur de secteurs : écrit via $FF8604 quand SCREG est armé ----
    // Et NON relisible par les bits rémanents de $FF8604 : Hatari sort avant de
    // mettre à jour ff8604recent_ (fdc.c:4695-4703). Deux comportements distincts
    // qu'un boot ne sépare pas.
    r.setMode(0x0090);                                // SCREG armé
    r.fdc.write8(FDCR + 0x04, 0x00);
    r.fdc.write8(FDCR + 0x05, 0x0A);                  // 10 secteurs
    checkHex("SCREG : $FF8604 ne devient PAS rémanent", r.fdc.read8(FDCR + 0x05), 0x00);

    // --- 3. Registre de piste, et la rémanence de $FF8604 dans le statut DMA -
    // Mode FDC_TR (A0) : l'écriture ne lance PAS de commande, elle pose la piste.
    // Et le mot de statut $FF8606 rejoue les bits 3-15 du dernier $FF8604 (vérifié
    // sur STF réel, cf. Hatari FDC_DmaStatus_ReadWord) — un détail que seul un
    // programme qui relit le statut voit, et qu'aucun boot ne distingue.
    r.setMode(0x0080 | 0x0002);                       // SCREG coupé, FDC_TR
    r.fdc.write8(FDCR + 0x04, 0x00);
    r.fdc.write8(FDCR + 0x05, 0x5A);
    checkHex("registre de piste relisible", r.fdc.read8(FDCR + 0x05), 0x5A);
    checkHex("statut DMA : bits 3-7 = dernier $FF8604",
             r.fdc.read8(FDCR + 0x07) & 0xF8, 0x5A & 0xF8);
    checkBool("statut DMA : bit1 = compteur de secteurs non nul",
              (r.fdc.read8(FDCR + 0x07) & 0x02) != 0, true);

    // --- 4. Densité Mega STE ($FF860E) : écriture seule ([B] TOS flop.s, Pratt) ---
    r.fdc.write8(FDCR + 0x0E, 0x00);
    r.fdc.write8(FDCR + 0x0F, 0x03);                  // HD
    checkHex("densité $FF860F : HD retenu", r.fdc.densityMode(), 0x03);
    checkHex("densité $FF860F : écriture seule, relu $FF", r.fdc.read8(FDCR + 0x0F), 0xFF);

    // --- 5. Le RESTORE du reset froid se termine, statut propre --------------
    r.settle();
    r.setMode(0x0080);                                // FDC_CS : registre de statut
    checkHex("après le reset froid : statut au repos", r.fdc.read8(FDCR + 0x05), 0x00);

    // --- 6. AUCUN lecteur sélectionné : les 3 entrées du WD1772 sont EFFACÉES -
    // Les bits 1-2 du port A du PSG sélectionnent les lecteurs et sont ACTIFS BAS :
    // les poser à 1 désélectionne tout. Le statut type I doit alors EFFACER TR00,
    // INDEX et WPRT (fdc.c : `updateStr(TR00|INDEX|WPRT, 0)`), pas les forcer — une
    // polarité qu'on inverse sans s'en apercevoir, et que seul un programme lisant
    // le statut sans disquette distingue.
    r.psg.write8(0xFF8800, 7); r.psg.write8(0xFF8802, 0xC0); r.psg.write8(0xFF8800, 14);                       // sélection registre 14 (port A)
    r.psg.write8(0xFF8802, 0x07);                     // face 0 + les DEUX lecteurs OFF
    r.setMode(0x0080);
    r.fdc.write8(FDCR + 0x04, 0x00);
    r.fdc.write8(FDCR + 0x05, 0x00);                  // RESTORE : commande de TYPE I
    r.settle(32'000'000);                             // ~4 s de temps ST
    // ⚠ OBSERVÉ, non comparé à l'oracle : sans lecteur sélectionné ce RESTORE ne se
    // termine pas (BUSY reste posé même après 4 s). C'est plausible — le WD1772
    // attend un signal qui n'arrive jamais — mais ce n'est PAS vérifié contre
    // Hatari, donc ce n'est pas ce qu'on affirme ici. Le statut type I, lui, se lit
    // pendant la commande, et c'est sa POLARITÉ qui est le sujet.
    const uint8_t st = r.fdc.read8(FDCR + 0x05);
    checkBool("sans lecteur : TR00 effacé",  (st & 0x04) == 0, true);
    checkBool("sans lecteur : INDEX effacé", (st & 0x02) == 0, true);
    checkBool("sans lecteur : WPRT effacé",  (st & 0x40) == 0, true);

    // --- 7. Un registre hors carte relit $FF (pas 0) -------------------------
    checkHex("$FF8600 (hors carte) relit $FF", r.fdc.read8(FDCR + 0x00), 0xFF);

    // Floppy_FindDiskDetails est relu par Hatari après une écriture du boot :
    // une nouvelle géométrie valide doit changer les accès suivants sans remontage.
    // 720 Ko : 80×9×2 devient 160×9×1 (même nombre de secteurs, même densité).
    // On ne sonde que les pistes 0/1 : aucune tête n'a besoin d'atteindre 159.
    std::filesystem::path work;
    bool created = false;
    for (int n = 0; n < 1000 && !created; ++n) {
        work = neost::testtmp::root()
             / ("neost-selftest-fdc-bpb-" + std::to_string(n));
        std::error_code ec;
        created = std::filesystem::create_directory(work, ec);
        if (ec) break;
    }
    checkBool("BPB : répertoire temporaire exclusif", created, true);
    if (!created) return;
    struct RemoveDisk {
        std::filesystem::path path;
        ~RemoveDisk() { std::error_code ec; std::filesystem::remove_all(path, ec); }
    } removeDisk{work};
    const auto path = work / "disk.st";
    std::vector<uint8_t> image(80u * 9u * 2u * 512u, 0x39);
    image[0x13] = 0xA0; image[0x14] = 0x05;  // 1440 secteurs
    image[0x18] = 9; image[0x19] = 0;
    image[0x1A] = 2; image[0x1B] = 0;
    FILE* disk = std::fopen(path.string().c_str(), "wb");
    checkBool("BPB : création image temporaire", disk != nullptr, true);
    if (!disk) return;
    const bool saved = std::fwrite(image.data(), 1, image.size(), disk) == image.size();
    const bool closed = std::fclose(disk) == 0;
    checkBool("BPB : image temporaire complète", saved && closed, true);
    if (!saved || !closed) return;
    FdcRig g;
    g.fdc.setHostWriteBack(false);
    checkBool("BPB : montage image double face", g.fdc.loadImage(path.string()), true);
    if (!g.fdc.inserted()) return;
    auto reg = [&](uint16_t mode, uint8_t value) {
        g.setMode(mode);
        g.fdc.write8(FDCR + 4, 0);
        g.fdc.write8(FDCR + 5, value);
    };
    auto sector = [&](bool write, uint8_t side, uint8_t number,
                      uint8_t command = 0, uint8_t count = 1) {
        g.psg.write8(0xFF8800, 7); g.psg.write8(0xFF8802, 0xC0); g.psg.write8(0xFF8800, 14);
        g.psg.write8(0xFF8802, uint8_t(0x05 & ~side));
        g.fdc.refreshDriveSide();
        g.setMode(write ? 0x0080 : 0x0180); // bascule WRBIT : reset FIFO/compteur
        g.setMode(write ? 0x0180 : 0x0080);
        g.setDmaAddr(0x2000);
        reg(write ? 0x0190 : 0x0090, count);
        reg(write ? 0x0182 : 0x0082, 0);  // TR
        reg(write ? 0x0184 : 0x0084, number); // SR
        reg(write ? 0x0180 : 0x0080, command ? command : (write ? 0xA8 : 0x88)); // pas de spin-up
        const int64_t deadline = g.sched.now() + 16'000'000;
        uint8_t status;
        unsigned events = 0;
        while ((status = g.fdc.read8(FDCR + 5)) & 1) {
            const int64_t due = g.sched.nextDue();
            if (due < 0 || due > deadline || ++events > 200000) break;
            g.sched.runTo(due);
        }
        checkBool("BPB : commande terminée", (status & 1) == 0, true);
        return status;
    };
    // Les accès passent par la vraie machine à états et la FIFO DMA.
    checkHex("BPB double face : lecture face 1", sector(false, 1, 1) & 0x10, 0);
    checkHex("BPB double face : données face 1", g.bus.ram[0x2000], 0x39);
    std::fill_n(g.bus.ram.begin() + 0x2000, 512, uint8_t(0xA5));
    checkHex("BPB double face : écriture face 1", sector(true, 1, 1) & 0x50, 0);
    checkHex("BPB double face : relecture face 1", sector(false, 1, 1) & 0x10, 0);
    checkHex("BPB double face : écriture relue", g.bus.ram[0x2000], 0xA5);
    auto writeBoot = [&](uint8_t sides, uint8_t spt = 9) {
        std::copy_n(image.begin(), 512, g.bus.ram.begin() + 0x2000);
        g.bus.ram[0x2018] = spt;
        g.bus.ram[0x201A] = sides;
        checkHex("BPB : écriture nouveau boot", sector(true, 0, 1) & 0x50, 0);
    };
    writeBoot(1);
    checkHex("BPB simple face : lecture face 1 RNF", sector(false, 1, 1) & 0x10, 0x10);
    std::fill_n(g.bus.ram.begin() + 0x2000, 512, uint8_t(0x5A));
    checkHex("BPB simple face : écriture face 1 RNF", sector(true, 1, 1) & 0x10, 0x10);
    checkHex("BPB simple face : lecture face 0", sector(false, 0, 2) & 0x10, 0);
    checkHex("BPB simple face : données intactes", g.bus.ram[0x2000], 0x39);
    // BPB invalide : le repli Hatari devine 80×9×2 depuis la taille.
    writeBoot(0);
    checkHex("BPB invalide : repli double face", sector(false, 1, 1) & 0x10, 0);
    checkHex("BPB invalide : écriture RNF sans effet", g.bus.ram[0x2000], 0xA5);

    // Le formateur WRITE TRACK valide les neuf secteurs sous l'ancienne
    // géométrie, puis publie le nouveau BPB. Le reste de la piste doit être écrit.
    std::vector<uint8_t> track(60, 0x4E);
    for (uint8_t sec = 1; sec <= 9; ++sec) {
        track.insert(track.end(), 12, 0);
        // [B] WD177X-00 p. 1-13, 1-18 : trois $F5 (A1 de synchro) avant chaque marque,
        // $F7 pour les deux octets de CRC.
        track.insert(track.end(), {0xF5, 0xF5, 0xF5, 0xFE, 0, 0, sec, 2, 0xF7});
        track.insert(track.end(), 22, 0x4E);
        track.insert(track.end(), 12, 0);
        track.insert(track.end(), {0xF5, 0xF5, 0xF5, 0xFB});
        const size_t data = track.size();
        track.insert(track.end(), 512, uint8_t(0x60 + sec));
        if (sec == 1) {
            std::copy_n(image.begin(), 512, track.begin() + data);
            track[data + 0x1A] = 1;
        }
        track.push_back(0xF7);
        track.insert(track.end(), 40, 0x4E);
    }
    track.resize(6268, 0x4E);
    std::copy(track.begin(), track.end(), g.bus.ram.begin() + 0x2000);
    checkHex("BPB WRITE TRACK : formatage complet", sector(true, 0, 1, 0xF8, 13) & 0x54, 0);
    checkHex("BPB WRITE TRACK : nouvelle face absente", sector(false, 1, 1) & 0x10, 0x10);
    checkHex("BPB WRITE TRACK : secteur suivant lisible", sector(false, 0, 2) & 0x10, 0);
    checkHex("BPB WRITE TRACK : données secteur suivant", g.bus.ram[0x2000], 0x62);

    // Conteneur MSA 80×9×2 non compressé. Le BPB logique peut devenir
    // non représentable en MSA ; la persistance doit conserver TOUS les octets.
    std::vector<uint8_t> msa{0x0E, 0x0F, 0, 9, 0, 1, 0, 0, 0, 79};
    for (size_t off = 0; off < image.size(); off += 9 * 512) {
        msa.insert(msa.end(), {0x12, 0x00});
        msa.insert(msa.end(), image.begin() + off, image.begin() + off + 9 * 512);
    }
    const auto msaPath = work / "disk.msa";
    disk = std::fopen(msaPath.string().c_str(), "wb");
    checkBool("BPB MSA : création image", disk != nullptr, true);
    if (!disk) return;
    const bool msaSaved = std::fwrite(msa.data(), 1, msa.size(), disk) == msa.size();
    const bool msaClosed = std::fclose(disk) == 0;
    checkBool("BPB MSA : image complète", msaSaved && msaClosed, true);
    if (!msaSaved || !msaClosed) return;
    g.fdc.setHostWriteBack(true);
    checkBool("BPB MSA : montage", g.fdc.loadImage(msaPath.string()), true);
    writeBoot(1); // 160 pistes : encodeMsa refuse ce découpage, pas les données.
    checkBool("BPB MSA : remontage après boot SS", g.fdc.loadImage(msaPath.string()), true);
    checkHex("BPB MSA : boot SS persisté", sector(false, 0, 1) & 0x10, 0);
    checkHex("BPB MSA : face SS persistée", g.bus.ram[0x201A], 1);
    checkHex("BPB MSA : face 1 absente après remontage", sector(false, 1, 1) & 0x10, 0x10);
    std::fill_n(g.bus.ram.begin() + 0x2000, 512, uint8_t(0x5A));
    checkHex("BPB MSA : écriture après boot SS", sector(true, 0, 2) & 0x50, 0);
    checkBool("BPB MSA : remontage données", g.fdc.loadImage(msaPath.string()), true);
    checkHex("BPB MSA : lecture données persistées", sector(false, 0, 2) & 0x10, 0);
    checkHex("BPB MSA : données persistées", g.bus.ram[0x2000], 0x5A);
    writeBoot(2, 11); // 1440 secteurs n'est pas divisible par 11×2.
    checkBool("BPB MSA : remontage BPB spt 11", g.fdc.loadImage(msaPath.string()), true);
    checkHex("BPB MSA : lecture BPB spt 11", sector(false, 0, 1) & 0x10, 0);
    checkHex("BPB MSA : spt 11 persisté", g.bus.ram[0x2018], 11);
    checkHex("BPB MSA : données encore présentes", sector(false, 0, 2) & 0x10, 0);
    checkHex("BPB MSA : données préservées au repli", g.bus.ram[0x2000], 0x5A);

    // --- Densité $FF860E (Mega STE) : DD après mise sous tension -------------
    // Un mode HD posé par un programme survivait au hard reset.
    FdcRig d;
    d.fdc.write8(FDCR + 0x0F, 0x03);
    checkHex("densité : HD posé", d.fdc.densityMode(), 0x03);
    d.fdc.reset(/*cold=*/false);
    checkHex("densité : gardée au reset à chaud", d.fdc.densityMode(), 0x03);
    d.fdc.reset(/*cold=*/true);
    checkHex("densité : DD après mise sous tension", d.fdc.densityMode(), 0x00);

    // [B] Kit C302563-001 et schéma TT030/32 : DIP J203-7, AJAX, FCCLK.
    g.bus.machine = MachineType::Tt;
    std::vector<uint8_t> hdImage(80u * 18u * 2u * 512u, 0xA6);
    hdImage[0x13] = 0x40; hdImage[0x14] = 0x0B;
    hdImage[0x18] = 18; hdImage[0x19] = 0;
    hdImage[0x1A] = 2; hdImage[0x1B] = 0;
    const auto hdPath = work / "hd.st";
    disk = std::fopen(hdPath.string().c_str(), "wb");
    checkBool("TT : création image HD", disk != nullptr, true);
    if (!disk) return;
    const bool hdSaved = std::fwrite(hdImage.data(), 1, hdImage.size(), disk) == hdImage.size();
    const bool hdClosed = std::fclose(disk) == 0;
    checkBool("TT : image HD complète", hdSaved && hdClosed, true);
    if (!hdSaved || !hdClosed) return;
    checkBool("TT : montage HD", g.fdc.loadImage(hdPath.string()), true);
    checkHex("TT : DIP 7 annonce le lecteur HD", g.bus.read8(0xFF9200) & 0x40, 0);
    g.fdc.write8(FDCR + 0x0F, 0);
    checkHex("TT : RNF en mode DD sur une piste HD", sector(false, 0, 18) & 0x10, 0x10);
    g.fdc.write8(FDCR + 0x0F, 3);
    checkHex("TT : lecture du dix-huitième secteur avec AJAX", sector(false, 0, 18) & 0x10, 0);
    checkHex("TT : contenu HD après DMA", g.bus.ram[0x2000], 0xA6);
    g.bus.setTtHdFloppy(false);
    checkHex("TT : DIP 7 annonce un lecteur DD", g.bus.read8(0xFF9200) & 0x40, 0x40);
    checkHex("TT DD : un média HD reste illisible", sector(false, 0, 18) & 0x10, 0x10);
    checkBool("TT DD : montage DD", g.fdc.loadImage(path.string()), true);
    checkHex("TT DD : secteur DD lu même si le logiciel écrit 3", sector(false, 0, 2) & 0x10, 0);
}

// -----------------------------------------------------------------------------
//  A28 — cadence des trames & servo audio (neost::pacing).
//
//  Ce code vivait en TROIS copies (GUI natif, web, Android) et n'était testé nulle
//  part : ni le headless ni les étalons pixel ne le traversent. Or c'est lui qui
//  décide combien d'échantillons sortent par trame — une erreur y donne un son
//  qui dérive ou qui hache, jamais un pixel de différence.
// -----------------------------------------------------------------------------
// Logique pure, aucune source matérielle : comportement voulu du menu de la borne.
static void testNavRepeat() {
    std::printf("Borne — répétition de la navigation\n");
    using neost::NavRepeat;
    NavRepeat n;
    checkBool("rien de tenu", n.tick(0, 0), false);
    checkBool("front : un pas", n.tick(1, 1000), true);
    checkBool("pendant la pause", n.tick(1, 1000 + NavRepeat::kFirstDelayMs - 1), false);
    checkBool("fin de la pause", n.tick(1, 1000 + NavRepeat::kFirstDelayMs), true);
    checkBool("entre deux répétitions", n.tick(1, 1401 + NavRepeat::kRepeatMs - 2), false);
    checkBool("répétition", n.tick(1, 1400 + NavRepeat::kRepeatMs), true);
    NavRepeat m;
    checkBool("gauche tenue : front", m.tick(4, 0), true);
    checkBool("haut pendant gauche : front immédiat", m.tick(4 | 1, 10), true);
    checkBool("les deux tenus : pause relancée", m.tick(4 | 1, 20), false);
    checkBool("haut lâché : pas de front", m.tick(4, 30), false);
    checkBool("tout lâché", m.tick(0, 40), false);
    checkBool("rappui : front", m.tick(4, 50), true);
    checkHex("clavier borne : L1/R1 gardent F5", kioskMoveKey(4, false, false, false, false), 4);
    checkHex("clavier borne : flèche gauche vers F4", kioskMoveKey(4, false, false, true, false), 3);
    checkHex("clavier borne : colonne rabattue sur la rangée courte", kioskMoveKey(17, false, true, false, false), 25);
    checkHex("borne : inclinaison faible hors zone morte", stjoy::analogDirections(0.4f, -0.4f, 0.3f),
             stjoy::RIGHT | stjoy::UP);
    checkHex("borne : inclinaison à la limite", stjoy::analogDirections(0.4f, -0.4f, 0.4f), 0);
}

static void testFramingLatch() {
    neost::FramingLatch latch;
    checkBool("ouverture isolée", latch.updateOverscan(true), false);
    checkBool("retour au cadre actif", latch.updateOverscan(false), false);
    for (int i = 1; i <= 3; ++i)
        checkBool("ouverture confirmée à la troisième trame", latch.updateOverscan(true), i == 3);
    int drops = 0;
    for (int i = 0; i < 180; ++i)
        if (!latch.updateOverscan(i % 2 != 0)) ++drops;
    checkInt("démo alternée sans perte du cadre", drops, 0);
    for (int i = 1; i <= 30; ++i)
        checkBool("fermeture continue", latch.updateOverscan(false), i < 30);
}

// [B] Atari Monitor Summary Specifications, 14 mai 1986, p. PDF 2 : SC1224 210 × 150 mm.
static void testLineStretch() {
    Bus bus;
    Shifter sh(bus);
    auto permille = [&](MachineType m) { return int(neost::lineStretch(sh, m) * 1000.0f + 0.5f); };
    checkInt("couleur sur STE : lignes 8/7 plus hautes", permille(MachineType::Ste), 1143);
    checkInt("zone active 320 × 200 à 1,40", int(320.0f / (200.0f * neost::kSc1224LineStretch) * 1000.0f + 0.5f), 1400);
    for (const auto& shape : neost::kPictureShapes)
        checkInt(shape.label, int(320.0f / (200.0f * neost::lineStretch(sh, MachineType::Ste, shape.ratio)) * 1000.0f + 0.5f),
                 int(shape.ratio * 1000.0f + 0.5f));
    checkInt("forme PAL = téléviseur de libretro", int(neost::lr::tvPixelAspect(8021247.0, false) * 1600.0 + 0.5), 1471);
    checkInt("forme NTSC = téléviseur de libretro", int(neost::lr::tvPixelAspect(8021247.0, true) * 1600.0 + 0.5), 1224);
    checkInt("TT : inchangé, même avec une forme choisie", int(neost::lineStretch(sh, MachineType::Tt, 1.6f) * 1000.0f + 0.5f), 1000);
    checkInt("TT : inchangé", permille(MachineType::Tt), 1000);
    checkInt("Falcon : inchangé", permille(MachineType::Falcon), 1000);
}

static void testPacing() {
    std::printf("Cadence & servo audio (neost::pacing)\n");
    using namespace neost::pacing;

    {
        SampleRing ring(1024);
        std::vector<float> padding(1018);
        ring.push(padding.data(), padding.size());
        ring.pull(padding.data(), padding.size()); // la paire suivante est proche du tour d'anneau
        std::vector<float> pcm(420);
        for (size_t i = 0; i < pcm.size() / 2; ++i) {
            pcm[2 * i] = float(i) * 0.001f;
            pcm[2 * i + 1] = -pcm[2 * i];
        }
        ring.push(pcm.data(), pcm.size());
        SampleRing::StereoClock clock{0.5, 0.99, 1.0};
        float output[16] = {};
        const auto first = ring.pullAdaptiveStereo(output, 4, clock, 400, 48000);
        const auto second = ring.pullAdaptiveStereo(output + 8, 4, clock, 400, 48000);
        bool continuous = first == 4 && second == 4;
        for (size_t i = 0; i < 8; ++i) {
            const float expected = (0.5f + float(i) * 0.99f) * 0.001f;
            continuous &= std::fabs(output[2 * i] - expected) < 0.000001f
                       && output[2 * i + 1] == -output[2 * i];
        }
        checkBool("Falcon : phase stéréo continue à la jonction des callbacks et au tour de l'anneau",
                  continuous, true);
    }

    {
        SampleRing ring(512);
        std::vector<float> pcm(288, 0.5f), output(288);
        ring.push(pcm.data(), pcm.size());
        SampleRing::StereoClock clock;
        const auto got = ring.pullAdaptiveStereo(output.data(), 144, clock, 160, 48000);
        checkBool("Falcon : fondu déjà nul si le DAC hôte se vide à la fin du callback",
                  got == 144 && output[286] == 0.0f && output[287] == 0.0f, true);
    }

    {
        SampleRing ring(32768);
        constexpr uint32_t rate = 48000, cushion = rate * 240 / 1000, block = 480;
        std::vector<float> pcm(2 * cushion, 0.5f), output(2 * block);
        ring.push(pcm.data(), pcm.size());
        SampleRing::StereoClock clock;
        bool continuous = true;
        for (int i = 0; i < 20; ++i) { // 200 ms sans nouvelle trame émulée
            continuous &= ring.pullAdaptiveStereo(output.data(), block, clock, cushion, rate) == block
                       && output.back() == 0.5f;
        }
        checkBool("Falcon : 200 ms de retard absorbés à hauteur stable",
                  continuous && clock.speed >= 0.99 && clock.speed <= 1.01, true);
    }

    // --- 1. La cadence suit la GÉOMÉTRIE, pas un 20 ms figé ------------------
    // PAL 313×512 = 160 256 cyc ; NTSC 263×508 = 133 604 ; mono 501×224 = 112 224.
    checkBool("trame PAL  ≈ 19,98 ms", std::fabs(frameMillis(313 * 512) - 19.978) < 0.01, true);
    checkBool("trame NTSC ≈ 16,66 ms", std::fabs(frameMillis(263 * 508) - 16.656) < 0.01, true);
    checkBool("trame mono ≈ 13,99 ms", std::fabs(frameMillis(501 * 224) - 13.991) < 0.01, true);
    checkBool("frameNanos cohérent avec frameMillis",
              std::llabs(frameNanos(313 * 512) - 19978000) < 5000, true);

    // --- 1 bis. Le quartz choisi en option (core/Pacing.hpp) ------------------
    // Défaut PAL : 8 021 248 / 8 021 247 (l'écart d'1 Hz d'avant l'option). 32,215905 MHz :
    // la même trame NTSC dure 133 604 / 8 053 976 s = 16,589 ms. Remis au défaut ensuite.
    {
        using neost::pacing::Quartz;
        Quartz q = Quartz::Pal;
        checkBool("quartz défaut = PAL", neost::pacing::quartz() == Quartz::Pal, true);
        checkBool("quartz défaut : cpuHz 8 021 248", neost::pacing::cpuHzInt() == 8021248, true);
        checkBool("quartz défaut : busHz 8 021 247", neost::pacing::busHzExact() == 8021247, true);
        checkBool("parseQuartz 32216", neost::pacing::parseQuartz("32216", q) && q == Quartz::Q32216, true);
        checkBool("parseQuartz alias ntsc-stf", neost::pacing::parseQuartz("ntsc-stf", q) && q == Quartz::Q32042, true);
        checkBool("parseQuartz refuse auto (résolu par Machine)", neost::pacing::parseQuartz("auto", q), false);
        neost::pacing::setQuartzGlobal(Quartz::Q32216);
        checkBool("quartz 32216 : cpuHz 8 053 976", neost::pacing::cpuHzInt() == 8053976, true);
        checkBool("quartz 32216 : trame NTSC ≈ 16,589 ms",
                  std::fabs(frameMillis(263 * 508) - 16.589) < 0.001, true);
        neost::pacing::setQuartzGlobal(Quartz::Pal);
        checkBool("quartz rendu au défaut", neost::pacing::cpuHzInt() == kCpuHzInt, true);
        // « auto » lit le bit PAL de l'en-tête TOS ($1D bit 0). En NTSC : STF au 32,0424 MHz,
        // STE et Falcon au 32,215905 MHz. [B] Falcon030 Service Guide C303062-001, schéma
        // rév. L f. 2 (p. PDF 156) : U65 « (VALUE=32.215905MHz) », valeur pour le NTSC.
        const std::filesystem::path rom = neost::testtmp::root() / "neost-selftest-quartz.img";
        for (const bool pal : {false, true}) {
            std::vector<char> header(0x40, 0);
            header[0x1D] = pal ? 1 : 0;
            { std::ofstream f(rom, std::ios::binary); f.write(header.data(), std::streamsize(header.size())); }
            const struct { MachineType machine; Quartz ntsc; const char* label; } cases[] = {
                {MachineType::St, Quartz::Q32042, "ST"}, {MachineType::MegaSt, Quartz::Q32042, "Mega ST"},
                {MachineType::Ste, Quartz::Q32216, "STE"}, {MachineType::MegaSte, Quartz::Q32216, "Mega STE"},
                {MachineType::Falcon, Quartz::Q32216, "Falcon"}};
            for (const auto& k : cases) {
                Quartz got = Quartz::Pal;
                const bool ok = Machine::resolveQuartz("auto", k.machine, rom.string(), got);
                char label[96];
                std::snprintf(label, sizeof label, "quartz auto %s %s", k.label, pal ? "PAL" : "NTSC");
                // [B] Mega ST4 C100166 rév. 9 f. 4 : OSC1 de 32,04245 MHz, sans variante PAL.
                const Quartz palQuartz = k.machine == MachineType::MegaSt ? Quartz::Q32042 : Quartz::Pal;
                checkBool(label, ok && got == (pal ? palQuartz : k.ntsc), true);
            }
        }
        std::error_code quartzEc;
        std::filesystem::remove(rom, quartzEc);
    }

    // --- 2. Report fractionnaire : le débit MOYEN colle au temps émulé -------
    // 160 256 cyc à 48 kHz = 959,03… échantillons. Sans report, tronquer à 959 à
    // chaque trame perdrait ~1,7 échantillon par seconde — l'anneau se viderait,
    // le son hacherait, et personne ne saurait pourquoi.
    {
        AudioPacer p;
        long total = 0;
        const int kFrames = 1000;
        for (int i = 0; i < kFrames; ++i)
            total += p.samplesForFrame(313 * 512, 48000, 0, 0);   // servo neutre
        const double exact = double(kFrames) * double(313 * 512) * 48000.0 / kCpuHz;
        checkBool("report fractionnaire : 1 000 trames à ±1 échantillon",
                  std::fabs(double(total) - exact) <= 1.0, true);
        // Contre-épreuve : tronquer à chaque trame (ce que fait un code sans report)
        // perdrait ~989 échantillons sur 1 000 trames — 20 ms de son, à chaque
        // vingtaine de secondes. C'est cet écart-là que le report annule.
        const int truncated = int(double(313 * 512) * 48000.0 / kCpuHz);
        checkBool("sans report, la troncature perdrait > 500 échantillons/1 000 trames",
                  exact - double(kFrames * truncated) > 500.0, true);
    }

    // --- 3. Le servo : proportionnel, borné, et du BON SIGNE -----------------
    // File VIDE (queued 0) ⇒ il faut produire PLUS. File PLEINE ⇒ moins. Un signe
    // inversé emballe la boucle au lieu de la stabiliser.
    {
        AudioPacer p;
        const int base = p.samplesForFrame(313 * 512, 48000, 0, 0);
        AudioPacer q;
        checkInt("file vide : +8 échantillons (clamp)",
                 q.samplesForFrame(313 * 512, 48000, 4000, 0) - base, +8);
        AudioPacer r;
        checkInt("file pleine : −8 échantillons (clamp)",
                 r.samplesForFrame(313 * 512, 48000, 0, 4000) - base, -8);
        AudioPacer t;
        checkInt("écart de 256 trames : +1 échantillon",
                 t.samplesForFrame(313 * 512, 48000, 256, 0) - base, +1);
        AudioPacer u;
        checkInt("file à la cible : aucune correction",
                 u.samplesForFrame(313 * 512, 48000, 2000, 2000) - base, 0);
    }

    // --- 4. Rampe anti-clic : le volume ARRIVE à la cible, sans marche -------
    // Un saut instantané (mute en plein signal) posait une marche par bloc de
    // ~20 ms : clic audible, « zipper » en glissant le curseur.
    {
        AudioPacer p;
        float buf[8];
        for (int i = 0; i < 8; ++i) buf[i] = 1.0f;
        p.applyMasterVolume(buf, 4, 0.0f);                 // 1.0 → 0.0 sur 4 trames
        checkBool("rampe : 1er échantillon à 0,75",  std::fabs(buf[0] - 0.75f) < 1e-6f, true);
        checkBool("rampe : 2e échantillon à 0,50",   std::fabs(buf[2] - 0.50f) < 1e-6f, true);
        checkBool("rampe : dernier échantillon à 0", std::fabs(buf[6] - 0.00f) < 1e-6f, true);
        checkBool("rampe : L et R traités pareil",   buf[0] == buf[1], true);
        checkBool("rampe : le volume effectif ARRIVE à la cible",
                  p.volumeSmoothed() == 0.0f, true);
        // Volume déjà à 1 et lissé à 1 : aucun travail, aucune modification.
        AudioPacer q; float b2[4] = {0.5f, 0.5f, 0.5f, 0.5f};
        q.applyMasterVolume(b2, 2, 1.0f);
        checkBool("volume neutre : le bloc n'est pas touché", b2[0] == 0.5f, true);
    }

    // --- 5. Garde-fou anti-saturation ---------------------------------------
    {
        float buf[4] = {2.0f, -2.0f, 0.5f, -0.5f};
        AudioPacer::clampStereo(buf, 2);
        checkBool("clamp : +2 → +1", buf[0] == 1.0f, true);
        checkBool("clamp : −2 → −1", buf[1] == -1.0f, true);
        checkBool("clamp : ce qui est dans les clous ne bouge pas", buf[2] == 0.5f, true);
    }

    // --- 6. Rattrapage de cadence : dû, pas dû, et le PLAFOND ----------------
    {
        FramePacer f;
        auto pal = [] { return int64_t(313 * 512); };
        checkBool("vitesse 50% acceptée", f.setSpeed(50, 0), true);
        checkInt("50% : premier pas", f.runDue(0, pal), 1);
        checkInt("50% : à 20 ms, le périphérique attend encore", f.runDue(20, pal), 0);
        checkInt("50% : à 40 ms, la trame suivante est due", f.runDue(40, pal), 1);
        checkBool("vitesse 200% recale l'échéance", f.setSpeed(200, 200), true);
        checkInt("200% : premier pas sans rattrapage fictif", f.runDue(200, pal), 1);
        checkInt("200% : deux trames en vingt millisecondes", f.runDue(220, pal), 2);
        checkInt("50% : deux fois plus d'échantillons par trame", guestAudioRate(48000, 50), 96000);
        checkInt("200% : deux fois moins d'échantillons par trame", guestAudioRate(48000, 200), 24000);
        checkBool("vitesse hors menu refusée", f.setSpeed(0, 0), false);
    }
    {
        FramePacer f;
        int calls = 0;
        auto oneFrame = [&] { ++calls; return int64_t(313 * 512); };   // 19,978 ms

        checkInt("1re trame : elle est due tout de suite", f.runDue(1000.0, oneFrame), 1);
        checkInt("même instant : plus rien n'est dû",      f.runDue(1000.0, oneFrame), 0);
        checkInt("après 20 ms : une trame",                f.runDue(1020.0, oneFrame), 1);
        checkInt("après 40 ms de plus : deux trames",      f.runDue(1060.0, oneFrame), 2);
        // Onglet en arrière-plan / appli réveillée : le retard est ABANDONNÉ, pas
        // traîné — sinon la boucle spirale et ne rend jamais la main.
        checkInt("long sommeil : plafonné à 4 trames",     f.runDue(11060.0, oneFrame), 4);
        // Le retard est ABANDONNÉ : l'échéance repart de l'instant courant. Sans
        // ça, les ~500 trames dues après 10 s de sommeil seraient rejouées 4 par
        // 4 pendant des secondes — machine qui s'emballe, son en accéléré.
        checkBool("le retard est abandonné (échéance recalée sur maintenant)",
                  std::fabs(f.nextDueMs() - 11060.0) < 1e-9, true);
        checkInt("l'appel suivant ne rattrape PAS la dette (1 trame, pas 4)",
                 f.runDue(11060.0, oneFrame), 1);
        checkInt("total d'appels cohérent", calls, 1 + 1 + 2 + 4 + 1);

        FramePacer audio;
        auto pal = [] { return int64_t(313 * 512); };
        audio.resync(0.0);
        checkInt("réserve audio : quatre trames au premier tour", audio.runDue(120, pal, 200), 4);
        checkInt("réserve audio : trois trames restantes au tour suivant", audio.runDue(120, pal, 200), 3);
        checkInt("réserve audio : suspension longue plafonnée", audio.runDue(10000, pal, 200), 4);
        checkInt("réserve audio : reprise sans dette", audio.runDue(10000, pal, 200), 1);

        // runStep (boucle JSPI du web) : une trame par appel, l'hôte rappelle tant que
        // dueNow(). Mêmes comptes que runDue, appel par appel.
        FramePacer st;
        int stepCalls = 0;
        auto stepFrame = [&] { ++stepCalls; return int64_t(313 * 512); };
        auto chainSteps = [&](double now, double cushion = 0.0) {
            int n = 0;
            do n += st.runStep(now, stepFrame, cushion); while (st.dueNow(now) && n < 100);
            return n;
        };
        checkInt("runStep : 1re trame due", st.runStep(1000.0, stepFrame), 1);
        checkBool("runStep : rien de plus au même instant", st.dueNow(1000.0), false);
        checkInt("runStep : une trame par appel, même en retard", st.runStep(1060.0, stepFrame), 1);
        checkBool("runStep : la suivante est déjà due", st.dueNow(1060.0), true);
        checkInt("runStep : rattrapage enchaîné jusqu'à l'heure", chainSteps(1060.0), 2);
        // Long sommeil : 4 trames enchaînées, le retard est abandonné, puis la trame
        // courante — 4 + 1, comme runDue puis l'appel suivant.
        checkInt("runStep : long sommeil, 4 puis la trame courante", chainSteps(11060.0), 5);
        checkBool("runStep : échéance recalée sur maintenant",
                  std::fabs(st.nextDueMs() - (11060.0 + frameMillis(313 * 512))) < 1e-9, true);
        checkInt("runStep : total d'appels cohérent", stepCalls, 1 + 1 + 2 + 5);
        FramePacer stAudio;
        stAudio.resync(0.0);
        int audioSteps = 0;
        do audioSteps += stAudio.runStep(120, pal, 200); while (stAudio.dueNow(120) && audioSteps < 100);
        checkInt("runStep : réserve audio, les 7 trames dues sans abandon", audioSteps, 7);

        // resync explicite (menu borne ouvert = machine en pause).
        FramePacer g;
        g.resync(500.0);
        checkInt("après resync : la trame courante est due", g.runDue(500.0, oneFrame), 1);
    }

    // --- 7. Cadence par créneaux (web, blit HOG garé par JSPI) ----------------
    // La page rejoue, à chaque tour de requestAnimationFrame, le protocole de
    // neost_jspi_start_loop (src/web/main_web.cpp) et de neost_jspi_park
    // (core/EmuFiber.cpp) : une trame si due(), puis jusqu'à 3 de plus tant que la
    // suivante est déjà due. Le rattrapage doit valoir celui de runDue : un écran à
    // 10 Hz sur une machine à 50 Hz rattrape 4 trames par tour. due() abandonnait le
    // retard AVANT de jouer (au-delà de 4 trames de dette, recalage sur maintenant) :
    // une seule trame par tour, mesuré dans Chrome 157 (tools/check_web_jspi.mjs).
    {
        auto parkedTurn = [](FramePacer& p, double now) {
            const int64_t fc = 313 * 512;              // 19,978 ms
            int n = 0;
            if (!p.due(now, fc)) return 0;
            p.advance(fc); ++n;                        // relance par la boucle rAF
            for (int budget = 3; budget > 0 && p.due(now, fc); --budget) {
                p.advance(fc); ++n;                    // rattrapage (neostParkBudget)
            }
            return n;
        };
        auto runDueTurn = [](FramePacer& p, double now) {
            return p.runDue(now, [] { return int64_t(313 * 512); });
        };
        FramePacer a, b;
        int pa = 0, rb = 0, maxA = 0;
        for (int t = 0; t <= 30; ++t) {                // 3 s de tours à 10 Hz
            const int x = parkedTurn(a, 1000.0 + 100.0 * t);
            pa += x; maxA = std::max(maxA, x);
            rb += runDueTurn(b, 1000.0 + 100.0 * t);
        }
        std::printf("  (rAF 10 Hz, machine 50 Hz : garé %d trames, runDue %d)\n", pa, rb);
        checkInt("garé, rAF 10 Hz : 4 trames par tour, comme runDue", pa, rb);
        checkInt("garé, rAF 10 Hz : jamais plus de kMaxCatchUp par tour", maxA,
                 FramePacer::kMaxCatchUp);
        FramePacer c, d;
        int pc = 0, rd = 0;
        for (int t = 0; t <= 75; ++t) {                // 3 s de tours à 25 Hz : 2 par tour
            pc += parkedTurn(c, 1000.0 + 40.0 * t);
            rd += runDueTurn(d, 1000.0 + 40.0 * t);
        }
        checkBool("garé, rAF 25 Hz : la cadence suit le temps émulé (±1 trame)",
                  std::abs(pc - rd) <= 1 && rd >= 150, true);
        // Long sommeil (onglet en arrière-plan) : 4 trames, puis le retard est
        // abandonné — le tour suivant, 10 ms plus tard, n'en joue qu'une.
        FramePacer e;
        parkedTurn(e, 1000.0);
        checkInt("garé, après 10 s : plafonné à 4 trames", parkedTurn(e, 11000.0), 4);
        checkInt("garé, puis la dette n'est pas traînée", parkedTurn(e, 11010.0), 1);
    }
}


// -----------------------------------------------------------------------------
//  A31 — la table de plages MMIO du Bus est-elle COHÉRENTE ?
//
//  Le défaut qu'A31 corrige n'est pas une lenteur, c'est un ORDRE SÉMANTIQUE
//  IMPLICITE : deux chaînes de `if` où la position d'une branche décidait du
//  résultat sans que rien ne le dise. La table ne vaut mieux QUE SI ses plages
//  sont disjointes — sinon l'ordre des lignes redevient significatif, en silence.
//  Ce test le PROUVE, à chaque palier `fast`, sans machine ni ROM.
// -----------------------------------------------------------------------------
static void testMmioTable() {
    std::printf("Bus — table de plages MMIO (A31)\n");
    const char* a = nullptr; const char* b = nullptr;
    const bool ok = Bus::mmioTableDisjoint(&a, &b);
    if (!ok) std::printf("  (chevauchement : %s / %s)\n", a ? a : "?", b ? b : "?");
    checkBool("les plages MMIO sont DISJOINTES (l'ordre des lignes n'est pas signifiant)",
              ok, true);
    // Garde anti-vide : une table vidée par accident passerait « disjointe ».
    checkBool("la table décrit au moins 12 puces", Bus::mmioTableSize() >= 12, true);
}

// -----------------------------------------------------------------------------
//  A36 — OÙ vit neost.cfg ? La règle a quatre cas et deux plateformes ; elle se
//  teste ici SANS toucher au disque (sondes injectées, comme hostpath::Style).
//
//  Le défaut d'origine : `exeDir + "/../neost.cfg"`, point. Correct pour
//  `build/neost`, l'AppImage et le zip Windows — tous portables. Faux pour un
//  `/usr/bin/neost`, qui cherchait sa config dans `/usr/`, où l'utilisateur
//  n'écrit pas : l'écriture échouait en silence.
// -----------------------------------------------------------------------------
static void testConfigPath() {
    std::printf("neost.cfg — où vit la configuration (A36)\n");
    using namespace neost::cfgpath;
    using neost::hostpath::Style;

    // Fabrique une sonde : ensemble des fichiers existants, dossiers inscriptibles,
    // variables d'environnement.
    auto probe = [](std::set<std::string> files, std::set<std::string> writable,
                    std::map<std::string, std::string> env) {
        Probe p;
        p.exists      = [files](const std::string& f)    { return files.count(f) != 0; };
        p.dirWritable = [writable](const std::string& d)  { return writable.count(d) != 0; };
        p.env         = [env](const char* n) {
            auto it = env.find(n); return it == env.end() ? std::string() : it->second;
        };
        return p;
    };

    // --- 1. Installation PORTABLE : la config existante gagne toujours --------
    // Arbre de dev, AppImage, zip Windows, borne : rien ne doit changer, et surtout
    // une mise à jour ne doit pas faire « disparaître » les réglages.
    checkStr("portable : la config à côté du binaire gagne",
             resolve("/opt/neost/bin",
                     probe({"/opt/neost/bin/../neost.cfg"}, {}, {{"HOME", "/home/u"}}),
                     Style::Posix),
             "/opt/neost/bin/../neost.cfg");

    // Même quand une config utilisateur existe AUSSI : on ne déplace personne.
    checkStr("portable : elle gagne même si l'utilisateur en a une",
             resolve("/opt/neost/bin",
                     probe({"/opt/neost/bin/../neost.cfg",
                            "/home/u/.config/neost/neost.cfg"}, {}, {{"HOME", "/home/u"}}),
                     Style::Posix),
             "/opt/neost/bin/../neost.cfg");

    // --- 2. Installation SYSTÈME : la config utilisateur existante ------------
    checkStr("système : la config utilisateur existante est retenue",
             resolve("/usr/bin",
                     probe({"/home/u/.config/neost/neost.cfg"}, {}, {{"HOME", "/home/u"}}),
                     Style::Posix),
             "/home/u/.config/neost/neost.cfg");

    // --- 3. Rien n'existe : on choisit où ÉCRIRE -----------------------------
    // /usr n'est pas inscriptible → config utilisateur. C'EST le bug d'origine :
    // avant A36, on rendait "/usr/bin/../neost.cfg" et l'écriture échouait.
    checkStr("système, rien n'existe : on écrit chez l'utilisateur",
             resolve("/usr/bin", probe({}, {}, {{"HOME", "/home/u"}}), Style::Posix),
             "/home/u/.config/neost/neost.cfg");

    // Dossier du binaire inscriptible (portable neuf) → comportement historique.
    checkStr("portable neuf : on écrit à côté du binaire",
             resolve("/opt/neost/bin",
                     probe({}, {"/opt/neost/bin/.."}, {{"HOME", "/home/u"}}),
                     Style::Posix),
             "/opt/neost/bin/../neost.cfg");

    // --- 4. XDG_CONFIG_HOME, et la règle « absolu seulement » ----------------
    checkStr("XDG_CONFIG_HOME absolu est respecté",
             resolve("/usr/bin",
                     probe({}, {}, {{"HOME", "/home/u"}, {"XDG_CONFIG_HOME", "/xdg"}}),
                     Style::Posix),
             "/xdg/neost/neost.cfg");
    // La spec XDG dit d'IGNORER une valeur relative : sinon la config partirait
    // dans le répertoire courant du lancement, qui n'a rien à voir.
    checkStr("XDG_CONFIG_HOME RELATIF est ignoré (spec XDG)",
             resolve("/usr/bin",
                     probe({}, {}, {{"HOME", "/home/u"}, {"XDG_CONFIG_HOME", "rel/atif"}}),
                     Style::Posix),
             "/home/u/.config/neost/neost.cfg");

    // --- 5. Windows : %APPDATA% ---------------------------------------------
    // ⚠ Le séparateur rendu est « / » : c'est la convention INTERNE de hostpath
    // (cf. son SEP — « accepté par Win32 aussi »). Le vérifier ici plutôt que de
    // le supposer : ma première version de ce test attendait des « \ » et a
    // rougi — le code avait raison, l'attente était fausse.
    checkStr("Windows : %APPDATA%/neost (séparateur interne « / »)",
             resolve("C:\\Program Files\\NeoST\\bin",
                     probe({}, {}, {{"APPDATA", "C:\\Users\\u\\AppData\\Roaming"}}),
                     Style::Windows),
             "C:/Users/u/AppData/Roaming/neost/neost.cfg");

    // --- 6. Ni HOME ni XDG : on rend le chemin historique ---------------------
    // Cas d'un démon sans environnement. On ne devine pas : on rend le chemin
    // d'avant, et l'écriture échouera EN LE DISANT plutôt qu'en silence.
    checkStr("sans environnement : repli sur le chemin historique",
             resolve("/usr/bin", probe({}, {}, {}), Style::Posix),
             "/usr/bin/../neost.cfg");

    // --- 7. Les profils suivent la config, toujours --------------------------
    checkStr("profils : à côté de la config utilisateur",
             profilesDirFor("/home/u/.config/neost/neost.cfg", Style::Posix),
             "/home/u/.config/neost/profiles");
    checkStr("profils : à côté de la config portable",
             profilesDirFor("/opt/neost/bin/../neost.cfg", Style::Posix),
             "/opt/neost/bin/../profiles");
}

// -----------------------------------------------------------------------------
//  A12 — écrire la config dans un dossier qui N'EXISTE PAS ENCORE.
//
//  Le test ci-dessus est PUR : il prouve quel chemin la règle retient, et c'est
//  tout. Le défaut trouvé le 2026-09-01 vivait juste après — la règle rendait le
//  bon chemin (`~/.config/neost/neost.cfg`, le dossier du binaire étant en lecture
//  seule), mais RIEN ne créait ce dossier, donc l'écriture échouait. Conséquence
//  livrée : sur le `.dmg` macOS monté — et sur tout AppImage, dont le contenu est
//  monté en lecture seule lui aussi — le paquet ne conservait AUCUN réglage, chez
//  tout premier utilisateur.
//
//  ⚠ Ce test-ci touche le DISQUE, contrairement à son voisin. C'est délibéré et
//  c'est la leçon : la partie pure était testée, la partie qui écrit ne l'était
//  pas, et c'est exactement là que le défaut s'est logé. Il écrit sous le dossier
//  temporaire du système et nettoie derrière lui.
//
//  ⚠ Pourquoi la CI ne pouvait pas l'attraper autrement : les six smoke-tests de
//  paquet tournent sur un dossier EXTRAIT (`squashfs-root/usr`,
//  `dist/NeoST.app/Contents`, `_check/*/`), donc inscriptible. Le support de
//  livraison réel — image montée en lecture seule — n'est jamais exercé.
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
//  Chasse aux bugs du 2026-09-01 — un `bool` MEMBRE d'un agrégat copié en bloc.
//
//  `StateArchive::operator()` normalise les booléens, mais UNIQUEMENT ceux qu'on lui
//  passe seuls : quand `T` est une struct, il ne voit que la struct et les octets du
//  fichier atterrissent tels quels dans ses membres. Or un `bool` dont l'octet vaut
//  autre chose que 0 ou 1 est un COMPORTEMENT INDÉFINI — le compilateur teste souvent
//  le bit 0 dans `if (b)` et l'octet entier dans `if (!b)`, si bien que les DEUX
//  branches peuvent être prises. C'est le cas de `Scc::Chn`, de `Fpu` et de
//  `StePads`, tous relus en bloc. `fixBools()` est le rattrapage ; ce test le garde.
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
//  Masque de canaux MIDI — l'aller-retour du masque VIDE (chasse round 2).
//
//  `formatChannelMask(0)` rendait « 1-16 » et `parseChannelMask("")` rendait 0xFFFF,
//  au nom d'un invariant écrit — « un masque vide serait une destination muette, ce
//  qu'on n'écrit jamais » — que le bouton `none` de la page MIDI a rendu faux. Couper
//  TOUS les canaux d'un appareil le rouvrait donc EN GRAND au redémarrage : le
//  réglage se retournait exactement à l'envers.
// -----------------------------------------------------------------------------
static void testChannelMask() {
    std::printf("MIDI — masque de canaux, aller-retour (chasse round 2)\n");
    using neost::appconfig::parseChannelMask;
    using neost::appconfig::formatChannelMask;

    // Le cas du défaut : vide → vide, et pas « tous ».
    checkStr("masque VIDE s'écrit « none »", formatChannelMask(0), "none");
    checkBool("« none » se relit VIDE", parseChannelMask("none") == 0, true);
    checkBool("aller-retour du masque vide", parseChannelMask(formatChannelMask(0)) == 0, true);

    // Une ligne ILLISIBLE reste « tous les canaux » : c'est l'intention d'origine,
    // et elle ne doit pas avoir changé.
    checkBool("ligne vide = tous les canaux", parseChannelMask("") == 0xFFFF, true);
    checkBool("ligne illisible = tous les canaux", parseChannelMask("bruit") == 0xFFFF, true);

    // Les cas ordinaires ne bougent pas.
    checkStr("tous les canaux", formatChannelMask(0xFFFF), "1-16");
    checkStr("un seul canal", formatChannelMask(uint16_t(1u << 1)), "2");
    checkBool("aller-retour 1,3,10-12",
              parseChannelMask("1,3,10-12") == parseChannelMask(formatChannelMask(parseChannelMask("1,3,10-12"))),
              true);
    // Nombres démesurés (ligne éditée à la main, chasse du 2026-11-27) : plus de
    // débordement de l'int ni de boucle jusqu'à INT_MAX, la plage est bornée à 1-16.
    checkBool("plage démesurée = 15-16", parseChannelMask("15-99999999999") == 0xC000, true);
    checkBool("borne haute INT_MAX = 1-16", parseChannelMask("1-2147483647") == 0xFFFF, true);
    checkBool("plage à rebours = rien (tous)", parseChannelMask("9-3") == 0xFFFF, true);
}

static void testFixBools() {
    std::printf("StateArchive — booléens relus EN BLOC (chasse 2026-09-01)\n");
    struct Agg { uint8_t a; bool flag; uint8_t b; };
    static_assert(std::is_trivially_copyable_v<Agg>, "l'agrégat doit être copiable en bloc");

    std::vector<uint8_t> buf;
    { Agg w{1, true, 2}; StateArchive s = StateArchive::saver(buf); s(w); }

    // On force l'octet du bool à 63 — exactement la valeur qu'un .state forgé avait
    // posée dans Machine::frameInProgress_ et qu'UBSan avait signalée.
    const std::size_t off = offsetof(Agg, flag);
    checkBool("l'octet du bool est bien dans le tampon", off < buf.size(), true);
    buf[off] = 63;

    Agg r{};
    StateArchive l = StateArchive::loader(buf.data(), buf.size());
    l(r);
    unsigned char brut;
    std::memcpy(&brut, &r.flag, 1);
    checkBool("sans rattrapage, l'octet reste 63 (c'est le défaut)", brut == 63, true);

    l.fixBools(r.flag);
    std::memcpy(&brut, &r.flag, 1);
    checkBool("fixBools normalise à 1", brut == 1, true);
    checkBool("et la valeur reste VRAIE", r.flag, true);

    // Un octet nul doit rester faux — le rattrapage ne doit pas tout allumer.
    Agg z{}; std::memcpy(&z.flag, "\0", 1);
    StateArchive l2 = StateArchive::loader(buf.data(), buf.size());
    l2(z); buf[off] = 0;
    StateArchive l3 = StateArchive::loader(buf.data(), buf.size());
    Agg f{}; l3(f); l3.fixBools(f.flag);
    checkBool("un octet nul reste FAUX", f.flag, false);
}

// ---------------------------------------------------------------------------
//  Premier argument positionnel du GUI : TOS, disquette, ou refus (util/RomProbe).
//  Jusqu'au 2026-11-12, `neost jeu.st` chargeait la disquette dans la fenêtre ROM
//  (Bus::loadTos accepte 1 octet à 1 Mo) et la persistait en rom=.
// -----------------------------------------------------------------------------
//  Workstation installée depuis le disque de départ d'un paquet (util/WorkstationStarter).
//  Flux LZMA « alone » de deux disques de 1 Kio (0x11…, puis 0x22… et 0x33…), produit par
//  lzma.compress(FORMAT_ALONE, dict 64 Kio) de Python, comme tools/build_workstation_starter.py.
// -----------------------------------------------------------------------------
static void testWorkstationStarter() {
    std::printf("Workstation — disque de départ, installation sans écrasement\n");
    namespace fs = std::filesystem;
    using namespace neost::wsstarter;
    checkStr("bureaux à côté de neost.cfg",
             neost::cfgpath::workstationsDirFor("/home/u/.config/neost/neost.cfg", neost::hostpath::Style::Posix),
             "/home/u/.config/neost/workstations");
    checkStr("bureaux à côté de neost.cfg (Windows)",
             neost::cfgpath::workstationsDirFor("C:\\Users\\u\\AppData\\Roaming\\neost\\neost.cfg",
                                                neost::hostpath::Style::Windows),
             "C:/Users/u/AppData/Roaming/neost/workstations");

    const fs::path base = neost::testtmp::root() / "neost-selftest-wsstarter";
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(base / "starter", ec);
    const char* hex = "5d00000100ffffffffffffffff0008effbbffea3b0defaa5ebfffe1b043d1754fbbffffc837000";
    std::string packed;
    for (const char* h = hex; h[0] && h[1]; h += 2) packed.push_back(char(std::stoi(std::string(h, 2), nullptr, 16)));
    { std::ofstream(base / "starter" / "starter.lzma", std::ios::binary) << packed; }
    const auto writeIndex = [&](const char* crc) {
        std::ofstream(base / "starter" / "starter.ini")
            << "[starter]\nformat=1\narchive=starter.lzma\narchive_size=" << packed.size()
            << "\n\n[ocean]\noffset=0\nsize=1024\ncrc32=728b916c\nresolution=1440x900\nmint_sha256=m\nfvdi_sha256=f\n"
            << "\n[graphite]\noffset=1024\nsize=1024\ncrc32=" << crc << "\nresolution=1920x1080\n";
    };
    writeIndex("9dee529e");
    Index index;
    std::string err;
    checkBool("index lu", readIndex((base / "starter" / "starter.ini").string(), index, &err), true);
    checkBool("deux disques", index.images.size() == 2 && index.find("graphite") && !index.find("x"), true);
    std::vector<uint8_t> out;
    checkBool("second disque décodé", lzmaAloneRange((base / "starter" / "starter.lzma").string(), 1024, 1024, out, &err),
              true);
    checkBool("octets du second disque", out.size() == 1024 && out[0] == 0x22 && out[511] == 0x22 && out[512] == 0x33,
              true);
    checkBool("au-delà du flux : refusé",
              lzmaAloneRange((base / "starter" / "starter.lzma").string(), 2000, 1024, out, &err), false);

    const std::string rom = "roms/etos512us.img";
    if (!fs::is_regular_file(rom, ec)) {
        std::printf("  (installation non testée : %s absent du dossier courant)\n", rom.c_str());
        fs::remove_all(base, ec);
        return;
    }
    const fs::path dest = base / "data" / "workstations" / "Ocean";
    checkBool("installation", install((base / "starter").string(), "ocean", rom, dest.string(), &err), true);
    checkBool("profil complet", fs::is_regular_file(dest / "workstation.img", ec) &&
              fs::file_size(dest / "workstation.img", ec) == 1024 && fs::is_regular_file(dest / "etos512us.img", ec) &&
              fs::is_directory(dest / "Shared", ec) && fs::is_regular_file(dest / "workstation.ini", ec), true);
    std::ifstream manifest(dest / "workstation.ini");
    std::string first, second;
    std::getline(manifest, first);
    std::getline(manifest, second);
    checkBool("manifeste lisible par prepareWorkstation", first == "[workstation]" && second == "format=1", true);
    { std::ofstream(dest / "Shared" / "mine.txt") << "keep"; }
    checkBool("jamais d'écrasement", install((base / "starter").string(), "ocean", rom, dest.string(), &err), false);
    checkBool("le bureau existant est intact", fs::is_regular_file(dest / "Shared" / "mine.txt", ec), true);
    writeIndex("00000000");
    const fs::path bad = base / "data" / "workstations" / "Graphite";
    checkBool("CRC faux : refusé", install((base / "starter").string(), "graphite", rom, bad.string(), &err), false);
    bool leftover = fs::exists(bad, ec);
    for (const auto& entry : fs::directory_iterator(base / "data" / "workstations", ec))
        if (entry.path().filename().string().rfind(".neost-install-", 0) == 0) leftover = true;
    checkBool("aucun profil à moitié écrit", leftover, false);
    checkBool("thème absent : refusé", install((base / "starter").string(), "sepia", rom, (base / "x").string(), &err),
              false);
    fs::remove_all(base, ec);
}

// ---------------------------------------------------------------------------
// Les ROM système de l'APK Android (src/android/AndroidRoms.hpp) : la table que
// parcourent le déballage, la page ROM du menu et la lecture du choix enregistré.
// Confrontée aux VRAIES ROM du dépôt (roms/etos*.img, suivies) : une entrée qui
// annoncerait le mauvais profil ou le mauvais pays se verrait ici, pas sur un
// téléphone. Jusqu'au 2026-11-12, seule etos192us se chargeait.
static void testAndroidRoms() {
    using namespace neost;
    std::printf("Android : ROM système (table, choix persistant, vraies ROM)\n");
    // --- Choix persistant : aller-retour, tolérance, repli -------------------
    for (int i = 0; i < kAndroidRomCount; ++i)
        checkInt("rom.cfg : aller-retour", parseAndroidRomChoice(formatAndroidRomChoice(i)), i);
    checkInt("rom.cfg absent/vide -> défaut", parseAndroidRomChoice(""), kAndroidRomDefault);
    checkInt("rom.cfg CRLF + blancs", parseAndroidRomChoice("  etos256fr.img\r\n"), 3);
    // Une même ROM sert deux profils (512 Ko : TT et Falcon) : le choix nomme la machine.
    checkInt("rom.cfg 512 Ko + falcon", parseAndroidRomChoice("etos512fr.img falcon\n"), 7);
    checkInt("rom.cfg 512 Ko + tt", parseAndroidRomChoice("etos512us.img tt\r\n"), 4);
    checkInt("rom.cfg ancien format (fichier seul)", parseAndroidRomChoice("etos192fr.img\n"), 1);
    checkInt("rom.cfg couple absent de la table -> défaut",
             parseAndroidRomChoice("etos192us.img falcon\n"), kAndroidRomDefault);
    {
        // Chaque fichier n'est déballé qu'une fois : 6 fichiers pour 8 entrées.
        int files = 0;
        for (int i = 0; i < kAndroidRomCount; ++i) files += androidRomFirstOfFile(i) ? 1 : 0;
        checkInt("déballage : un fichier par ROM distincte", files, 6);
    }
    // --- Réglages TT et Falcon (machine.cfg) -----------------------------------
    {
        const AndroidHw def;
        checkStr("machine.cfg : défauts", formatAndroidHw(def),
                 "tt_mem=4m\ntt_monitor=color\ntt_output=line\n"
                 "falcon_mem=4m\nfalcon_monitor=vga\nfalcon_output=headphone\ntt_fast_ram=0\n");
        AndroidHw hw;
        hw.ttMem = 2; hw.ttMonitor = 1; hw.ttOutput = 1;
        hw.falconMem = 0; hw.falconMonitor = 3; hw.falconOutput = 2;
        hw.ttFastRam = 2;
        hw.ttHd = "/sdcard/Android/data/x/files/Boot Disk.scsi";
        hw.falconHd = "/data/f.ide";
        hw.cd = "/sdcard/Android/data/x/files/Game (CD).cue";
        checkBool("machine.cfg : aller-retour", parseAndroidHw(formatAndroidHw(hw)) == hw, true);
        checkInt("TT-RAM de 16 Mio : acceptée par Machine::setTtRamSize (4 ou 16 Mio)",
                 int(androidTtRamBytes(hw) >> 20), 16);
        checkInt("pas de carte de TT-RAM par défaut", int(androidTtRamBytes(def)), 0);
        // Jusqu'à 1 024 Mio comme le GUI, neost.cfg et libretro ; grammaire de parseTtRamMiB.
        const AndroidHw big = parseAndroidHw("tt_fast_ram=1024M\n");
        checkInt("machine.cfg : tt_fast_ram=1024M (grammaire de neost.cfg)", int(androidTtRamBytes(big) >> 20), 1024);
        checkStr("machine.cfg : 1024 Mio réécrits", formatAndroidHw(big).find("tt_fast_ram=1024m\n") != std::string::npos
                 ? "1024m" : formatAndroidHw(big), "1024m");
        checkInt("machine.cfg : 48m (hors menu) ignoré", int(parseAndroidHw("tt_fast_ram=48m\n").ttFastRam), 0);
        checkInt("machine.cfg : 2000m refusé", int(parseAndroidHw("tt_fast_ram=2000m\n").ttFastRam), 0);
        // Chaque entrée du menu est une valeur de la grammaire commune (sans allouer 1 Gio ici :
        // Machine::setTtRamSize accepte tout multiple de 4 Mio jusqu'à 1 024).
        for (int j = 0; j < kTtFastRamCount; ++j)
            checkInt("menu TT-RAM : identifiant = taille (parseTtRamMiB)", parseTtRamMiB(kTtFastRamIds[j]),
                     int(kTtFastRamMiB[j]));
        checkBool("page DRIVES : .cue et .iso", androidCdExt(".cue") && androidCdExt(".iso"), true);
        checkBool("page DRIVES : une ROM .img n'est pas un disque dur", androidHardDiskExt(".img"), false);
        checkBool("machine.cfg : vide -> défauts", parseAndroidHw("") == def, true);
        const AndroidHw bad = parseAndroidHw("tt_mem=3m\r\nfalcon_monitor=ecl\ngarbage\n falcon_mem = 14m \r\n");
        checkInt("machine.cfg : valeur inconnue ignorée", bad.ttMem, def.ttMem);
        checkInt("machine.cfg : moniteur inconnu ignoré", bad.falconMonitor, def.falconMonitor);
        checkInt("machine.cfg : blancs et CRLF", bad.falconMem, 2);
        // Toute taille offerte passe machineRamBytes sans être retouchée.
        for (uint8_t i = 0; i < 3; ++i) {
            AndroidHw h; h.ttMem = i; h.falconMem = i;
            checkInt("RAM du TT gardée par machineRamBytes",
                     int(machineRamBytes(MachineType::Tt, androidRamBytes(MachineType::Tt, h)) >> 20),
                     int(kTtMemMiB[i]));
            checkInt("RAM du Falcon gardée par machineRamBytes",
                     int(machineRamBytes(MachineType::Falcon, androidRamBytes(MachineType::Falcon, h)) >> 20),
                     int(kFalconMemMiB[i]));
        }
        checkInt("famille ST : 1 Mio", int(androidRamBytes(MachineType::Ste, hw) >> 20), 1);
        checkBool("TT mono", androidColorMonitor(MachineType::Tt, hw), false);
        checkBool("Falcon mono", androidColorMonitor(MachineType::Falcon, hw), false);
        checkBool("ST toujours couleur", androidColorMonitor(MachineType::St, hw), true);
    }
    checkInt("rom.cfg inconnu -> défaut", parseAndroidRomChoice("tos206fr.img\n"), kAndroidRomDefault);
    checkInt("rom.cfg chemin -> défaut (jamais un chemin arbitraire)",
             parseAndroidRomChoice("/sdcard/evil/etos192fr.img"), kAndroidRomDefault);
    checkInt("index hors table -> défaut", parseAndroidRomChoice(formatAndroidRomChoice(99)),
             kAndroidRomDefault);
    checkStr("défaut = etos192us", kAndroidRoms[kAndroidRomDefault].file, "etos192us.img");

    // --- Les vraies ROM : taille, profil, pays, balayage ----------------------
    // [C] En-tête TOS : version à +2, os_conf à +$1C (pays << 1 | PAL).
    for (int i = 0; i < kAndroidRomCount; ++i) {
        const AndroidRom& r = kAndroidRoms[i];
        const std::string path = std::string("roms/") + r.file;
        std::ifstream f(path, std::ios::binary);
        std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        char what[160];
        std::snprintf(what, sizeof what, "%s : présente dans roms/", r.file);
        checkBool(what, rom.size() >= 0x40, true);
        if (rom.size() < 0x40) continue;
        // 192 Ko = build « Atari ST », 256 Ko = STE (programme le SCU), 512 Ko = 68030
        // (TT ou Falcon : la taille ne tranche pas entre les deux).
        std::snprintf(what, sizeof what, "%s : profil de la table = profil de sa taille", r.file);
        if (rom.size() == 512u * 1024u) {
            checkBool(what, machineHas68030(r.machine), true);
        } else {
            const MachineType bySize = rom.size() == 192u * 1024u ? MachineType::St : MachineType::Ste;
            checkInt(what, int(r.machine), int(bySize));
        }
        // Le garde des autres frontends ne doit RIEN changer au profil de la table.
        std::snprintf(what, sizeof what, "%s : adjustMachineForTos garde le profil", r.file);
        checkInt(what, int(Machine::adjustMachineForTos(r.machine, path)), int(r.machine));
        // Le pays de la ROM arme le clavier physique : 'a' est en $10 sous TOS FR
        // (AZERTY), en $1E sous TOS US.
        const bool fr = std::strstr(r.file, "fr") != nullptr;
        stkeys::setCountryFromTos(rom);
        std::snprintf(what, sizeof what, "%s : 'a' -> scancode du pays", r.file);
        checkHex(what, stkeys::symbolicForCountry('a'), fr ? 0x10u : 0x1Eu);
        // TT et Falcon : le balayage suit le moniteur ; le libellé nomme la machine, sans
        // la mention « experimental », retirée de toutes les interfaces le 2026-12-09.
        if (machineHas68030(r.machine)) {
            std::snprintf(what, sizeof what, "%s : libellé = machine", r.file);
            checkBool(what, std::strstr(r.label, r.machine == MachineType::Tt ? "TT030" : "Falcon030") != nullptr
                            && std::strstr(r.label, "experimental") == nullptr, true);
            continue;
        }
        // Le libellé du menu annonce le balayage que la ROM impose (os_conf bit 0).
        const bool pal = (rom[0x1D] & 1) != 0;
        std::snprintf(what, sizeof what, "%s : libellé « %s » = os_conf PAL", r.file,
                      pal ? "50 Hz" : "60 Hz");
        checkBool(what, std::strstr(r.label, pal ? "50 Hz" : "60 Hz") != nullptr, true);
    }
    stkeys::setCountryFromTos({});   // ne pas laisser un pays armé aux tests suivants
}

static void testRomProbe() {
    std::printf("argument positionnel : TOS, disquette ou refus (RomProbe)\n");
    namespace fs = std::filesystem;
    using namespace neost::romprobe;
    const fs::path base = neost::testtmp::root() / "neost-selftest-romprobe";
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(base, ec);
    auto make = [&](const char* name, std::vector<uint8_t> head, std::size_t size) {
        head.resize(size, 0);
        std::ofstream(base / name, std::ios::binary)
            .write(reinterpret_cast<const char*>(head.data()), std::streamsize(head.size()));
        return (base / name).string();
    };
    // [C] TOS 1.00 = $601E, 1.02+ et EmuTOS = $602E, version à l'offset 2.
    const std::string tos100 = make("tos100.img", {0x60, 0x1E, 0x01, 0x00}, 192 * 1024);
    const std::string etos   = make("etos256.img", {0x60, 0x2E, 0x02, 0x06}, 256 * 1024);
    const std::string dump1  = make("tos104de.img", {0x60, 0x2E, 0x01, 0x04}, 196607);  // un octet de moins
    const std::string badSz  = make("short.img", {0x60, 0x2E, 0x01, 0x04}, 100 * 1024);
    // Une disquette .st : secteur de boot (BRA.S $60xx fréquent ! — l'en-tête TOS ne
    // suffit pas sans la taille) de 720 Ko.
    const std::string st     = make("game.st", {0x60, 0x38, 0x01, 0x00}, 720 * 1024);
    const std::string msa    = make("GAME.MSA", {0x0E, 0x0F, 0x00, 0x09}, 4096);
    const std::string junk   = make("notes.txt", {'h', 'e', 'l', 'l'}, 300);
    const std::string zip    = make("Game (1990).ZIP", {'P', 'K', 0x03, 0x04}, 300);
    const std::string tosNamedSt = make("tos.st", {0x60, 0x2E, 0x01, 0x62}, 256 * 1024);

    checkBool("TOS 1.00 ($601E, 192 Ko) → ROM", classifyPositional(tos100) == Positional::Rom, true);
    checkBool("EmuTOS ($602E, 256 Ko) → ROM",   classifyPositional(etos) == Positional::Rom, true);
    checkBool("dump à un octet près → ROM",      classifyPositional(dump1) == Positional::Rom, true);
    checkBool("en-tête TOS, taille fausse → refus", classifyPositional(badSz) == Positional::Invalid, true);
    checkBool("disquette .st (720 Ko) → disquette", classifyPositional(st) == Positional::Floppy, true);
    checkBool("disquette .MSA (casse) → disquette", classifyPositional(msa) == Positional::Floppy, true);
    checkBool("fichier quelconque → refus",      classifyPositional(junk) == Positional::Invalid, true);
    checkBool("archive .ZIP → disquette (sa 1re image)", classifyPositional(zip) == Positional::Floppy, true);
    checkBool("chemin absent → refus",
              classifyPositional((base / "absent.st").string()) == Positional::Invalid, true);
    checkBool("l'en-tête prime : TOS nommé .st → ROM",
              classifyPositional(tosNamedSt) == Positional::Rom, true);
    checkBool("taille 1 Mo + 2 Ko refusée", tosRomSize(1024u * 1024u + 2048u), false);
    checkBool("taille 512 Ko acceptée",     tosRomSize(512u * 1024u), true);
    fs::remove_all(base, ec);
}

static void testConfigWriteCreatesDir() {
    std::printf("neost.cfg — écriture atomique et dossier de destination\n");
    namespace fs = std::filesystem;
    using namespace neost::appconfig;

    const fs::path base = neost::testtmp::root() / "neost-selftest-cfg";
    std::error_code ec;
    fs::remove_all(base, ec);                 // repartir propre, sans exiger l'absence
    const fs::path target = base / "neost" / "neost.cfg";

    // Le dossier n'existe pas : c'est TOUTE la situation du défaut.
    checkBool("le dossier de destination n'existe pas encore",
              fs::exists(base, ec), false);

    Config w{};
    std::string err;
    // cwdFallback=false À DESSEIN : le repli sur le répertoire courant masquerait
    // le défaut en écrivant ailleurs — et c'est lui qui rendait le message d'erreur
    // trompeur (il nommait « neost.cfg.tmp », pas le chemin voulu).
    const bool ok = writeConfigAtomic(
        target.string(), w, /*full=*/true, /*cwdFallback=*/false, err);
    if (!ok) std::printf("  (err = %s)\n", err.c_str());
    checkBool("écrire dans un dossier absent RÉUSSIT", ok, true);
    checkBool("le fichier est bien là", fs::exists(target, ec), true);
    checkBool("aucun temporaire laissé derrière",
              fs::exists(fs::path(target.string() + ".tmp"), ec), false);

    auto content = [](const fs::path& path) {
        std::ifstream f(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), {});
    };
    const fs::path oldTemp = target.string() + ".tmp";
    fs::create_directory(oldTemp);
    w.libraryBootRom["C:\\Mes jeux\\a \"b\".st"] = "D:\\TOS UK.img";
    w.disk = "nouvelle.st";
    checkBool("un temporaire homonyme ne bloque pas la sauvegarde",
              writeConfigAtomic(target.string(), w, true, false, err), true);
    checkBool("le dossier homonyme reste en place", fs::is_directory(oldTemp), true);
    checkBool("le nouveau réglage a été écrit", content(target).find("disk=nouvelle.st") != std::string::npos, true);

    Config restoredLibrary;
    std::ifstream savedLibrary(target);
    for (std::string line; std::getline(savedLibrary, line);) parseConfigLine(restoredLibrary, line);
    checkBool("bibliothèque : chemin et ROM avec espaces et guillemets",
              restoredLibrary.libraryBootRom == w.libraryBootRom, true);
    const auto probeName = base / ".neost-write-test";
    std::ofstream(probeName) << "témoin";
    checkBool("le dossier de configuration est inscriptible", neost::cfgpath::systemProbe().dirWritable(base.string()), true);
    checkStr("la sonde laisse les fichiers du dossier en place", content(probeName), "témoin");

#ifndef _WIN32
    const fs::path actual = base / "real.cfg";
    const fs::path linked = base / "linked.cfg";
    std::ofstream(actual) << "disk=ancienne.st\n";
    fs::permissions(actual, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace);
    fs::create_symlink(actual.filename(), linked);
    checkBool("sauvegarde via un lien symbolique", writeConfigAtomic(linked.string(), w, true, false, err), true);
    checkBool("le lien reste en place", fs::is_symlink(linked), true);
    checkBool("le fichier lié est mis à jour", content(actual).find("disk=nouvelle.st") != std::string::npos, true);
    checkBool("les droits privés du fichier lié sont conservés",
              fs::status(actual).permissions() == (fs::perms::owner_read | fs::perms::owner_write), true);
    fs::permissions(actual, fs::perms::owner_read, fs::perm_options::replace);
    const auto previous = content(actual);
    w.disk = "interdite.st";
    checkBool("fichier de configuration en lecture seule : écriture refusée",
              writeConfigAtomic(actual.string(), w, true, false, err), false);
    checkStr("le fichier en lecture seule conserve son contenu", content(actual), previous);
#endif

    // Un profil disparu entre la liste et le chargement peut avoir cédé son nom à un dossier.
    fs::create_directory(base / "profil.cfg");
    Config live;
    live.disk = "session.st";
    checkBool("un dossier ne peut pas être chargé comme profil", loadProfileInto(base.string(), "profil", live), false);
    checkStr("config courante préservée", live.disk, "session.st");
    std::ofstream(base / "partiel.cfg") << "disk=profil.st";
    checkBool("profil partiel, dernière ligne sans LF", loadProfileInto(base.string(), "partiel", live), true);
    checkStr("le profil valide est appliqué", live.disk, "profil.st");

    Config devices;
    devices.scsiIds[3] = "data.scsi";
    devices.ideCd = {true, true};
    devices.ideCdIso[1] = "data.iso";
    devices.scsiCdId = 6;
    devices.scsiCdIso = "install.iso";
    devices.cdAudio = "mic";
    devices.dock = false;
    const bool savedProfile = saveProfile(base.string(), "sans-CD", Config{}, err)
                           && loadProfileInto(base.string(), "sans-CD", devices);
    checkBool("cfg audit : profil sans cible SCSI secondaire", savedProfile && devices.scsiIds[3].empty(), true);
    checkBool("cfg audit : profil sans CD ATAPI débranche maître et esclave",
              savedProfile && !devices.ideCd[0] && !devices.ideCd[1]
              && devices.ideCdIso[0].empty() && devices.ideCdIso[1].empty(), true);
    checkBool("cfg audit : profil sans CD SCSI débranche le lecteur",
              savedProfile && devices.scsiCdId == -1 && devices.scsiCdIso.empty(), true);
    checkBool("cfg audit : profil de sortie CD rétablit line, disposition inchangée",
              savedProfile && devices.cdAudio == "line" && !devices.dock, true);

    {
        std::ofstream legacy(base / "studio.cfg");
        legacy << "midi_out_device=Synth A\nmidi_out_channels=3\nmidi_out_device=Synth B\n"
               << "midi_in_device=Clavier\nmidi_in_channel=8\n";
    }
    devices.midiOutDevices = {{"ancien", 0xFFFF, "old-output"}};
    devices.midiInDevices = {{"ancienne", 1, "old-input", {}}};
    const bool legacyLoaded = loadProfileInto(base.string(), "studio", devices)
                           && loadProfileInto(base.string(), "studio", devices);
    checkBool("cfg audit : rappel d’un ancien studio MIDI sans accumulation",
              legacyLoaded && devices.midiOutDevices.size() == 2 && devices.midiInDevices.size() == 1
              && devices.midiOutDevices[0].name == "Synth A" && devices.midiOutDevices[0].channels == 4
              && devices.midiOutDevices[1].name == "Synth B" && devices.midiInDevices[0].channel == 8,
              true);

    // Tester le repli avec un répertoire courant isolé de l'arbre de travail.
    {
        struct RestoreCwd { fs::path old; ~RestoreCwd() { fs::current_path(old); } } restore{fs::current_path()};
        fs::current_path(base);
        const auto fallback = base / "neost.cfg";
        const auto unavailable = base / "partiel.cfg" / "neost.cfg";
        checkBool("repli historique si le chemin principal est indisponible et absent",
                  writeConfigAtomic(unavailable.string(), w, true, true, err), true);
        checkBool("le fichier de repli existe", fs::is_regular_file(fallback), true);
        const auto previousFallback = content(fallback);
        checkBool("une destination déjà présente et invalide est signalée",
                  writeConfigAtomic((base / "profil.cfg").string(), Config{}, true, true, err), false);
        checkStr("un échec sur un chemin existant ne modifie pas le repli", content(fallback), previousFallback);
    }

    fs::remove_all(base, ec);
}

// -----------------------------------------------------------------------------
//  68030 : cycle de donnée fautif complété par le gestionnaire (DataCycle de Moira,
//  MC68030UM § 8.2.1-8.2.2). Le gestionnaire efface DF et remplit le tampon d'entrée :
//  le RTE ne rejoue pas le cycle. Gardes de la chasse du 2026-11-30 : l'état sauvegardé
//  entre la faute et le RTE se recharge sans bus error de plus (format v70), et sous
//  PMMU la trame empile l'adresse LOGIQUE de la faute.
// -----------------------------------------------------------------------------
static void testDataCycle030() {
    std::printf("68030 — cycle de donnée fautif complété (DataCycle)\n");
    auto rom = [](const std::vector<uint16_t>& main_, const std::vector<uint16_t>& handler,
                  const std::vector<uint16_t>& data = {}) {
        std::vector<uint8_t> d(512 * 1024, 0xFF);
        auto put = [&](std::size_t o, const std::vector<uint16_t>& ws) {
            for (uint16_t w : ws) { d[o++] = uint8_t(w >> 8); d[o++] = uint8_t(w); }
        };
        put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
        put(0x30, main_); put(0x200, handler); put(0x300, data);
        return d;
    };
    auto boot = [](Machine& m, const std::vector<uint8_t>& r) {
        m.bus.rom = r; m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
    };
    // Gestionnaire : compte (D5), efface DF, pose $CAFEBABE dans le tampon d'entrée, RTE.
    const std::vector<uint16_t> handler = {
        0x5285,                                 // ADDQ.L #1,D5
        0x23EF, 0x0010, 0x0000, 0x0908,         // MOVE.L $10(A7),$908 (adresse de faute)
        0x0C85, 0x0000, 0x0010,                 // CMPI.L #16,D5
        0x6E00, 0x0012,                         // BGT.W (arrêt)
        0x026F, 0xFEFF, 0x000A,                 // ANDI.W #$FEFF,10(A7) : DF := 0
        0x2F7C, 0xCAFE, 0xBABE, 0x002C,         // MOVE.L #$CAFEBABE,$2C(A7)
        0x4E73,                                 // RTE
        0x60FE,
    };
    for (int write = 0; write < 2; ++write) {
        std::vector<uint16_t> main_ = {
            0x2E7C, 0x001F, 0xF000,             // MOVEA.L #$1FF000,A7
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008,   // MOVE.L #$E00200,$8
            0x7A00,                             // MOVEQ #0,D5
            0x243C, 0x1111, 0x1111,             // MOVE.L #$11111111,D2
        };
        if (write) main_.insert(main_.end(), {0x23C2, 0x0100, 0x0800});   // MOVE.L D2,$01000800
        else       main_.insert(main_.end(), {0x2439, 0x0100, 0x0800});   // MOVE.L $01000800,D2
        main_.insert(main_.end(), {0x23C2, 0x0000, 0x0900, 0x23C5, 0x0000, 0x0904, 0x60FE});
        const auto r = rom(main_, handler);
        const char* kind = write ? "écriture" : "lecture";
        char what[160];
        Machine ref(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(ref, r);
        ref.cpu.run(4000);
        const uint32_t d2 = ref.bus.read32(0x900), berr = ref.bus.read32(0x904);
        std::snprintf(what, sizeof what, "%s fautive : une seule bus error, cycle complété", kind);
        checkBool(what, berr == 1 && d2 == (write ? 0x11111111u : 0xCAFEBABEu), true);
        // Arrêt sur la première instruction du gestionnaire, sauvegarde, reprises.
        Machine m(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(m, r);
        m.cpu.setBreakpoint(0xE00200);
        for (int i = 0; i < 8 && !m.cpu.breakpointHit(); ++i) m.cpu.run(200);
        m.cpu.clearAllBreakpoints();
        m.cpu.clearBreakpointHit();
        std::vector<uint8_t> st;
        checkBool("état pris entre la faute et le RTE", m.saveState(st), true);
        auto same = [&](Machine& x) { return x.bus.read32(0x900) == d2 && x.bus.read32(0x904) == berr; };
        m.hardReset();
        checkBool("rechargé après un reset", m.loadState(st.data(), st.size()), true);
        m.cpu.run(4000);
        std::snprintf(what, sizeof what, "%s : rechargé après reset, même issue", kind);
        checkBool(what, same(m), true);
        m.bus.write32(0x900, 0); m.bus.write32(0x904, 0);
        checkBool("rechargé dans la machine vivante (retour arrière)", m.loadState(st.data(), st.size()), true);
        m.cpu.run(4000);
        std::snprintf(what, sizeof what, "%s : retour arrière, même issue", kind);
        checkBool(what, same(m), true);
        Machine fresh(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(fresh, r);
        checkBool("rechargé dans une machine neuve", fresh.loadState(st.data(), st.size()), true);
        fresh.cpu.run(4000);
        std::snprintf(what, sizeof what, "%s : machine neuve, même issue", kind);
        checkBool(what, same(fresh), true);
    }
    // Sous PMMU : $1xxxxxxx traduit vers $0xxxxxxx ; la lecture de $11000800 faute sur
    // $01000800 (TT-RAM absente). La trame empile l'adresse LOGIQUE, et la complétion
    // par DF effacé a lieu (une seule bus error).
    {
        const std::vector<uint16_t> main_ = {
            0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // $700 : page identité
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0704, // $704 : $1xxxxxxx -> $0xxxxxxx
            0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE $E00300,CRP
            0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE $E00308,TC
            0x7A00,                                 // MOVEQ #0,D5
            0x243C, 0x1111, 0x1111,                 // MOVE.L #$11111111,D2
            0x2439, 0x1100, 0x0800,                 // MOVE.L $11000800,D2
            0x23C2, 0x0000, 0x0900,                 // MOVE.L D2,$900
            0x23C5, 0x0000, 0x0904,                 // MOVE.L D5,$904
            0x60FE,
        };
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(tt, rom(main_, handler, {0x8000, 0x0002, 0x0000, 0x0700, 0x80F0, 0x4445}));
        tt.cpu.run(20000);
        checkHex("PMMU : adresse de faute empilée = adresse logique", tt.bus.read32(0x908), 0x11000800u);
        checkInt("PMMU : DF effacé complète le cycle (une bus error)", long(tt.bus.read32(0x904)), 1);
        checkHex("PMMU : la lecture rend le tampon d'entrée", tt.bus.read32(0x900), 0xCAFEBABEu);
    }
}

// -----------------------------------------------------------------------------
//  Témoin de couverture de l'état du cœur (mise à jour amont du 2026-11-30, b4ef10cb).
//  Moira::checksum hache tout ce que le sérialiseur AMONT transfère (registres, file,
//  budget, IPL, drapeaux, restart, dataCycle, caches, PMMU, 68882). NeoST garde son
//  format (Cpu68k::serialize) : une machine qui a divergé puis rechargé l'état d'une
//  autre doit rendre le même checksum, sinon un champ manque au format NeoST. Limite :
//  un champ resté à sa valeur de départ des deux côtés (boucle du 68010, trame FPSP du
//  68040, PMMU du 68040) ne se voit pas ; il est inerte sur M68000 et M68030.
// -----------------------------------------------------------------------------
static void testCoreChecksumWitness() {
    std::printf("Moira amont — checksum témoin de la couverture de l'état du cœur\n");
    auto image = [](std::size_t size, std::vector<uint16_t> header, const std::vector<uint16_t>& main_,
                    const std::vector<uint16_t>& handler, const std::vector<uint16_t>& data) {
        std::vector<uint8_t> d(size, 0xFF);
        auto put = [&](std::size_t o, const std::vector<uint16_t>& ws) {
            for (uint16_t w : ws) { d[o++] = uint8_t(w >> 8); d[o++] = uint8_t(w); }
        };
        put(0, header); put(0x30, main_); put(0x200, handler); put(0x300, data);
        return d;
    };
    auto boot = [](Machine& m, const std::vector<uint8_t>& r, uint32_t base) {
        m.bus.rom = r; m.bus.romBase = base;
        m.freezeHostClocks();
        m.reset();
    };
    // Machine de référence arrêtée à un point donné : son état est rechargé dans une
    // machine qui a tourné moins longtemps (état différent avant la reprise).
    auto witness = [&](const char* what, Machine& m, MachineType type, uint32_t ram,
                       const std::vector<uint8_t>& r, uint32_t base, int cycles) {
        const uint64_t want = m.cpu.coreChecksum();
        std::vector<uint8_t> st;
        if (!m.saveState(st)) { checkBool(what, false, true); return; }
        Machine fresh(ram, CpuCore::Moira, type);
        boot(fresh, r, base);
        fresh.cpu.run(cycles);
        char line[200];
        std::snprintf(line, sizeof line, "%s : témoin discriminant (état différent avant reprise)", what);
        checkBool(line, fresh.cpu.coreChecksum() != want, true);
        std::snprintf(line, sizeof line, "%s : checksum amont identique après reprise", what);
        checkBool(line, fresh.loadState(st.data(), st.size()) && fresh.cpu.coreChecksum() == want, true);
    };

    // 68000 (ST) : registres, file de prélecture, horloge.
    {
        const auto r = image(192 * 1024, {0x602E, 0x0104, 0x00FC, 0x0030, 0x00FC, 0x0000}, {
            0x2E7C, 0x0007, 0xF000,             // MOVEA.L #$7F000,A7
            0x223C, 0x1234, 0x5678,             // MOVE.L #$12345678,D1
            0x5281,                             // ADDQ.L #1,D1
            0x23C1, 0x0000, 0x0900,             // MOVE.L D1,$900
            0x60F6,                             // BRA.S (ADDQ)
        }, {}, {});
        Machine st(512u << 10, CpuCore::Moira, MachineType::St);
        boot(st, r, 0xFC0000);
        st.cpu.run(3000);
        witness("ST (68000)", st, MachineType::St, 512u << 10, r, 0xFC0000, 1000);
    }

    // 68030 (TT) : caches actifs, 68882 chargé, PMMU active ; lecture fautive sous
    // traduction ($11000800 → $01000800, TT-RAM absente), gestionnaire qui efface DF.
    {
        const std::vector<uint16_t> handler = {
            0x5285,                             // ADDQ.L #1,D5
            0x026F, 0xFEFF, 0x000A,             // ANDI.W #$FEFF,10(A7) : DF := 0
            0x2F7C, 0xCAFE, 0xBABE, 0x002C,     // MOVE.L #$CAFEBABE,$2C(A7)
            0x4E73,                             // RTE
        };
        const auto r = image(512 * 1024, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000}, {
            0x2E7C, 0x001F, 0xF000,                 // E00030 MOVEA.L #$1FF000,A7
            0x203C, 0x0000, 0x0101,                 // E00036 MOVE.L #$101,D0
            0x4E7B, 0x0002,                         // E0003C MOVEC D0,CACR (EI, ED)
            0x702A,                                 // E00040 MOVEQ #42,D0
            0xF200, 0x4000,                         // E00042 FMOVE.L D0,FP0
            0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // E00046 MOVE.L #$E00200,$8
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0700, // E00050 $700 : page identité
            0x23FC, 0x0000, 0x0001, 0x0000, 0x0704, // E0005A $704 : $1xxxxxxx -> $0xxxxxxx
            0xF039, 0x4C00, 0x00E0, 0x0300,         // E00064 PMOVE $E00300,CRP
            0xF039, 0x4000, 0x00E0, 0x0308,         // E0006C PMOVE $E00308,TC
            0x7A00,                                 // E00074 MOVEQ #0,D5
            0x243C, 0x1111, 0x1111,                 // E00076 MOVE.L #$11111111,D2
            0x2439, 0x1100, 0x0800,                 // E0007C MOVE.L $11000800,D2 (fautive)
            0x23C2, 0x0000, 0x0900,                 // MOVE.L D2,$900
            0x60FE,
        }, handler, {0x8000, 0x0002, 0x0000, 0x0700, 0x80F0, 0x4445});
        auto runTo = [](Machine& m, uint32_t pc) {
            m.cpu.setBreakpoint(pc);
            for (int i = 0; i < 40 && !m.cpu.breakpointHit(); ++i) m.cpu.run(100);
            const bool hit = m.cpu.breakpointHit();
            m.cpu.clearAllBreakpoints();
            m.cpu.clearBreakpointHit();
            return hit;
        };
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(tt, r, 0xE00000);
        // Entrée du gestionnaire : trame empilée, reprise d'instruction en attente.
        checkBool("TT : arrêt à l'entrée du gestionnaire de bus error", runTo(tt, 0xE00200), true);
        // 20 cycles : depuis les cycles de bus du 68030 (2026-12-04), l'empilement de la
        // trame en ST-RAM allonge l'instruction fautive ; arrêtée après 200 ou 300 cycles, la
        // machine fraîche est déjà à l'entrée du gestionnaire, comme la référence : elle
        // doit s'arrêter avant l'instruction fautive.
        witness("TT, gestionnaire de bus error", tt, MachineType::Tt, 2u << 20, r, 0xE00000, 20);
        // Le RTE et l'instruction reprise se terminent avant le prochain point d'arrêt.
        checkBool("TT : arrêt après l'instruction reprise", runTo(tt, 0xE00082), true);
        checkHex("TT : le RTE a déjà complété la lecture", tt.cpu.reg(2), 0xCAFEBABEu);
        witness("TT, lecture complétée par le RTE", tt, MachineType::Tt, 2u << 20, r, 0xE00000, 300);
        tt.cpu.run(2000);
        checkHex("TT : la reprise lit le tampon d'entrée", tt.bus.read32(0x900), 0xCAFEBABEu);
    }
}

// -----------------------------------------------------------------------------
//  68030 : fautes de donnée imbriquées, trames abandonnées ou recopiées, CAS/CAS2/TAS
//  (trame autoportante, patch NeoST du 2026-11-30 proposé à l'amont). [B] MC68030UM
//  3e éd. § 8.1.13 p. 8-26 : le RTE relit la trame entière ; § 8.2.1 p. 8-29 : DF
//  effacé, le cycle n'est pas rejoué (lecture prise dans le DIB, écriture tenue pour
//  faite) ; § 8.2.2 p. 8-30 : avec RM, l'instruction ENTIÈRE est réputée faite. Avant
//  le patch : 17 fautes externes au lieu d'une (imbriquée), 2 au lieu d'une (trame
//  recopiée), boucle sans fin (CAS égal, TAS).
//  Mémoire de sortie : $900 D2, $904 D5 (fautes vues par le gestionnaire externe),
//  $908 D6 (gestionnaire interne), $90C D3, $910 D4.
// -----------------------------------------------------------------------------
static void testDataCycleNested030() {
    std::printf("68030 — fautes de donnée imbriquées, abandonnées, recopiées, RM (DataCycle)\n");
    using W = std::vector<uint16_t>;
    auto cat = [](W a, const W& b) { a.insert(a.end(), b.begin(), b.end()); return a; };
    // ROM : main en $E00030, gestionnaire externe $E00200, interne $E00280,
    // CRP/TC en $E00300, gestionnaire d'abandon en $E00380.
    auto rom = [](const W& main_, const W& outer, const W& inner, const W& extra = {}) {
        std::vector<uint8_t> d(512 * 1024, 0xFF);
        auto put = [&](std::size_t o, const W& ws) {
            for (uint16_t w : ws) { d[o++] = uint8_t(w >> 8); d[o++] = uint8_t(w); }
        };
        put(0, {0x602E, 0x0306, 0x00E0, 0x0030, 0x00E0, 0x0000});
        put(0x30, main_); put(0x200, outer); put(0x280, inner);
        put(0x300, {0x8000, 0x0002, 0x0000, 0x0700, 0x80F0, 0x4445});
        put(0x380, extra);
        return d;
    };
    auto boot = [](Machine& m, const std::vector<uint8_t>& r) {
        m.bus.rom = r; m.bus.romBase = 0xE00000;
        m.freezeHostClocks();
        m.reset();
    };
    const W setup = {
        0x2E7C, 0x001F, 0xF000,                 // MOVEA.L #$1FF000,A7
        0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008, // MOVE.L #$E00200,$8
        0x7A00, 0x7C00, 0x7600, 0x7800,         // MOVEQ #0,D5/D6/D3/D4
        0x243C, 0x1111, 0x1111,                 // MOVE.L #$11111111,D2
    };
    // PMMU : $0xxxxxxx et $1xxxxxxx -> $0xxxxxxx ; $2xxxxxxx et $3xxxxxxx invalides
    // (faute réparable : le gestionnaire valide la page, laisse DF à 1, le RTE rejoue).
    const W pmmu = {
        0x23FC, 0x0000, 0x0001, 0x0000, 0x0700,
        0x23FC, 0x0000, 0x0001, 0x0000, 0x0704,
        0x42B9, 0x0000, 0x0708, 0x42B9, 0x0000, 0x070C,
        0x23FC, 0x7777, 0x7777, 0x0000, 0x0800, // ($800) = $77777777
        0x23FC, 0x5A5A, 0x5A5A, 0x0000, 0x0C00, // ($C00) = $5A5A5A5A
        0xF039, 0x4C00, 0x00E0, 0x0300,         // PMOVE CRP
        0xF039, 0x4000, 0x00E0, 0x0308,         // PMOVE TC
    };
    const W store = {
        0x23C2, 0x0000, 0x0900, 0x23C5, 0x0000, 0x0904, 0x23C6, 0x0000, 0x0908,
        0x23C3, 0x0000, 0x090C, 0x23C4, 0x0000, 0x0910, 0x60FE,
    };
    // Têtes des gestionnaires : compte, arrêt au-delà de 16 fautes.
    const W outerHead = {0x5285, 0x0C85, 0x0000, 0x0010, 0x6F02, 0x60FE};
    const W innerHead = {0x5286, 0x0C86, 0x0000, 0x0010, 0x6F02, 0x60FE};
    const W toInner = {0x23FC, 0x00E0, 0x0280, 0x0000, 0x0008};
    const W toOuter = {0x23FC, 0x00E0, 0x0200, 0x0000, 0x0008};
    const W rte = {0x4E73};
    auto clearDf = [](uint32_t dib) {                // ANDI.W #$FEFF,10(A7) ; DIB := dib
        return W{0x026F, 0xFEFF, 0x000A, 0x2F7C, uint16_t(dib >> 16), uint16_t(dib), 0x002C};
    };
    auto mapPage = [](uint16_t entry) {              // descripteur valide ; PFLUSHA
        return W{0x23FC, 0x0000, 0x0001, 0x0000, entry, 0xF000, 0x2400};
    };
    struct Out { uint32_t d2, outer, inner, d3, d4; };
    auto result = [](Machine& m) {
        return Out{m.bus.read32(0x900), m.bus.read32(0x904), m.bus.read32(0x908),
                   m.bus.read32(0x90C), m.bus.read32(0x910)};
    };
    auto run = [&](const std::vector<uint8_t>& r) {
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(tt, r);
        tt.cpu.run(400000);
        return result(tt);
    };
    char what[200];
    auto expect = [&](const char* name, Out o, uint32_t d2, uint32_t outer, uint32_t inner,
                      uint32_t d3, uint32_t d4) {
        std::snprintf(what, sizeof what, "%s : D2=$%08X, %u+%u fautes, D3=$%08X, D4=$%08X",
                      name, d2, outer, inner, d3, d4);
        const bool ok = o.d2 == d2 && o.outer == outer && o.inner == inner && o.d3 == d3 && o.d4 == d4;
        if (!ok) std::printf("  (obtenu D2=$%08X, %u+%u fautes, D3=$%08X, D4=$%08X)\n",
                             o.d2, o.outer, o.inner, o.d3, o.d4);
        checkBool(what, ok, true);
    };

    // 1. Imbriquée, DF effacé dans les deux gestionnaires (TT-RAM absente) : la sonde
    //    interne ne doit pas effacer la faute externe.
    const W probeInner = cat(cat(toInner, {0x2639, 0x0100, 0x0C00}), toOuter);  // MOVE.L $01000C00,D3
    const W outerCleared = cat(cat(cat(outerHead, probeInner), clearDf(0xCAFEBABE)), rte);
    const W innerCleared = cat(cat(innerHead, clearDf(0x12345678)), rte);
    const auto romNested = rom(cat(cat(setup, {0x2439, 0x0100, 0x0800}), store), outerCleared, innerCleared);
    expect("imbriquée, DF effacé deux fois (lecture)", run(romNested),
           0xCAFEBABE, 1, 1, 0x12345678, 0);
    expect("imbriquée, DF effacé deux fois (écriture externe)",
           run(rom(cat(cat(setup, {0x23C2, 0x0100, 0x0800}), store), outerCleared, innerCleared)),
           0x11111111, 1, 1, 0x12345678, 0);
    // 2. DF laissé à 1 dans l'un, l'autre ou les deux (faute PMMU réparée, rejouée).
    {
        const W innerRerun = cat(cat(innerHead, mapPage(0x0708)), rte);
        const W outer = cat(cat(cat(cat(outerHead, toInner), {0x2639, 0x2000, 0x0C00}), toOuter),
                            cat(clearDf(0xCAFEBABE), rte));
        expect("imbriquée, externe DF effacé, interne rejouée",
               run(rom(cat(cat(cat(setup, pmmu), {0x2439, 0x0100, 0x0800}), store), outer, innerRerun)),
               0xCAFEBABE, 1, 1, 0x5A5A5A5A, 0);
    }
    {
        const W outer = cat(cat(cat(outerHead, probeInner), mapPage(0x0708)), rte);
        expect("imbriquée, externe rejouée, interne DF effacé",
               run(rom(cat(cat(cat(setup, pmmu), {0x2439, 0x2000, 0x0800}), store), outer, innerCleared)),
               0x77777777, 1, 1, 0x12345678, 0);
    }
    {
        const W outer = cat(cat(cat(cat(outerHead, toInner), {0x2C7C, 0x3000, 0x0C00, 0x261E}), toOuter),
                            cat(mapPage(0x0708), rte));          // MOVEA.L #$30000C00,A6 ; MOVE.L (A6)+,D3
        const W inner = cat(cat(innerHead, mapPage(0x070C)), rte);
        // MOVEA.L #$20000800,A3 ; MOVE.L (A3)+,D2 ; MOVE.L A3,D4 : postincrément une seule fois
        expect("imbriquée, rejouées toutes deux (redémarrage, (An)+)",
               run(rom(cat(cat(cat(setup, pmmu), {0x267C, 0x2000, 0x0800, 0x241B, 0x280B}), store), outer, inner)),
               0x77777777, 1, 1, 0x5A5A5A5A, 0x20000804);
    }
    // 3. Trame abandonnée (le gestionnaire restaure SP et saute, comme les sondes du
    //    TOS), puis faute à la même adresse, accès légitime à l'adresse abandonnée
    //    (page validée entre-temps), nouvelle faute : aucune fausse complétion.
    {
        W m = cat(setup, pmmu);
        m = cat(m, {0x2C4F, 0x23FC, 0x00E0, 0x0380, 0x0000, 0x0008, 0x2A7C, 0x00E0, 0x0000});
        const std::size_t patch = m.size() - 1;        // MOVEA.L A7,A6 ; vecteur ; MOVEA.L #suite,A5
        m = cat(m, {0x2639, 0x2000, 0x0800});           // MOVE.L $20000800,D3 : abandonnée
        m[patch] = uint16_t(0x30 + 2 * m.size());
        m = cat(cat(m, mapPage(0x0708)), toOuter);
        m = cat(m, {0x2439, 0x0100, 0x0800,             // MOVE.L $01000800,D2 : complétée
                    0x2839, 0x2000, 0x0800,             // MOVE.L $20000800,D4 : légitime
                    0x2639, 0x0100, 0x0800});           // MOVE.L $01000800,D3 : refaute
        const W abandon = {0x5286, 0x2E4E, 0x4ED5};     // ADDQ.L #1,D6 ; MOVEA.L A6,A7 ; JMP (A5)
        expect("abandon, faute, accès légitime, faute",
               run(rom(cat(m, store), cat(cat(outerHead, clearDf(0xCAFEBABE)), rte), {0x60FE}, abandon)),
               0xCAFEBABE, 2, 1, 0xCAFEBABE, 0x77777777);
    }
    // 4. Trame recopiée sur une autre pile (plus bas, plus haut) avant le RTE.
    for (uint32_t dst : {0x1FD000u, 0x1FF800u}) {
        const W outer = cat(cat(outerHead,
            {0x204F, 0x227C, uint16_t(dst >> 16), uint16_t(dst), 0x7016, 0x22D8, 0x51C8, 0xFFFC,
             0x2E7C, uint16_t(dst >> 16), uint16_t(dst)}), cat(clearDf(0xCAFEBABE), rte));
        std::snprintf(what, sizeof what, "trame recopiée en $%06X", dst);
        const std::string name = what;
        expect(name.c_str(), run(rom(cat(cat(setup, {0x2439, 0x0100, 0x0800}), store), outer, {0x60FE})),
               0xCAFEBABE, 1, 0, 0, 0);
    }
    // 5. CAS, CAS2, TAS : RM posé, DF effacé = instruction entière faite (pas
    //    d'écriture rejouée, reprise à l'instruction suivante, marqueur D4 = $42).
    //    Le pointeur d'une indirection mémoire n'est pas un cycle RM : il se complète.
    {
        const W regs = {0x203C, 0xCAFE, 0xBABE, 0x223C, 0x5555, 0x5555,           // D0, D1
                        0x247C, 0x0100, 0x0800, 0x267C, 0x0000, 0x0C00,           // A2, A3
                        0x23FC, 0xCAFE, 0xBABE, 0x0000, 0x0C00};                  // ($C00)
        auto rm = [&](const char* name, const W& instr, uint32_t dib, const W& after, uint32_t d4) {
            const W outer = cat(cat(outerHead, clearDf(dib)), rte);
            expect(name, run(rom(cat(cat(cat(cat(setup, regs), instr), after), store), outer, {0x60FE})),
                   0x11111111, 1, 0, 0, d4);
        };
        rm("CAS.L abs.l, RM",        {0x0EF9, 0x0040, 0x0100, 0x0800}, 0xCAFEBABE, {0x7842}, 0x42);
        rm("CAS.W d16(A2), RM",      {0x0CEA, 0x0040, 0xFFF8}, 0xCAFEBABE, {0x7842}, 0x42);
        rm("CAS2.L (A2):(A3), RM",   {0x0EFC, 0xA040, 0xB0C2}, 0xCAFEBABE, {0x7842}, 0x42);
        rm("TAS (A2), RM",           {0x4AD2}, 0x80, {0x7842}, 0x42);
        rm("TAS -8+8(A2), RM",       {0x518A, 0x4AEA, 0x0008}, 0x80, {0x7842}, 0x42);
        rm("CAS.L ([A2]) : pointeur complété, opérande écrit",
           {0x0EF2, 0x0040, 0x0151}, 0x00000C00, {0x2839, 0x0000, 0x0C00}, 0x55555555);
        // Faute de la PMMU (page invalide) au lieu d'une bus error de l'hôte.
        const W outer = cat(cat(outerHead, clearDf(0)), rte);
        expect("TAS sur page PMMU invalide, RM",
               run(rom(cat(cat(cat(setup, pmmu), {0x4AF9, 0x2000, 0x0800, 0x7842}), store), outer, {0x60FE})),
               0x11111111, 1, 0, 0, 0x42);
        // Écriture fautive d'un TAS (lecture de la ROM servie, écriture refusée) :
        // trame COURTE ($A), RM posé, adresse de reprise dans le mot interne SP+$14.
        // Le gestionnaire relève format/vecteur ($914), SSW ($916) et ce mot ($918).
        const W tas = {0x4AF9, 0x00E0, 0x0380};         // TAS $E00380
        const W main_ = cat(cat(cat(setup, tas), {0x7842}), store);
        const uint32_t behind = 0xE00030u + 2u * uint32_t(setup.size() + tas.size());
        const W probe = {0x33EF, 0x0006, 0x0000, 0x0914,     // MOVE.W 6(A7),$914
                         0x33EF, 0x000A, 0x0000, 0x0916,     // MOVE.W $A(A7),$916
                         0x23EF, 0x0014, 0x0000, 0x0918};    // MOVE.L $14(A7),$918
        Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(tt, rom(main_, cat(cat(cat(outerHead, probe), clearDf(0)), rte), {0x60FE}));
        tt.cpu.run(400000);
        expect("TAS à écriture fautive, RM", result(tt), 0x11111111, 1, 0, 0, 0x42);
        checkHex("TAS à écriture fautive : trame courte, vecteur 2", tt.bus.read16(0x914), 0xA008u);
        checkBool("TAS à écriture fautive : SSW écriture avec RM, sans RW",
                  (tt.bus.read16(0x916) & 0x01C0) == 0x0180, true);
        checkHex("TAS à écriture fautive : reprise derrière l'instruction (SP+$14)",
                 tt.bus.read32(0x918), behind);
    }
    // 6. État sauvegardé au milieu de la faute imbriquée (première instruction du
    //    gestionnaire interne) : même issue que l'exécution continue (format v71 :
    //    les deux trames sont en mémoire, seule la complétion en attente est dans
    //    le bloc `dataCycle`).
    {
        const Out ref = run(romNested);
        Machine m(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(m, romNested);
        m.cpu.setBreakpoint(0xE00280);
        for (int i = 0; i < 40 && !m.cpu.breakpointHit(); ++i) m.cpu.run(200);
        m.cpu.clearAllBreakpoints();
        m.cpu.clearBreakpointHit();
        std::vector<uint8_t> st;
        checkBool("imbriquée : état pris dans le gestionnaire interne", m.saveState(st), true);
        auto same = [&](Machine& x) {
            const Out o = result(x);
            return o.d2 == ref.d2 && o.outer == ref.outer && o.inner == ref.inner && o.d3 == ref.d3;
        };
        m.cpu.run(400000);
        checkBool("imbriquée : la reprise directe rejoint l'exécution continue", same(m), true);
        m.hardReset();
        checkBool("imbriquée : rechargée après un reset", m.loadState(st.data(), st.size()), true);
        m.cpu.run(400000);
        checkBool("imbriquée : après reset, même issue", same(m), true);
        Machine fresh(2u << 20, CpuCore::Moira, MachineType::Tt);
        boot(fresh, romNested);
        checkBool("imbriquée : rechargée dans une machine neuve", fresh.loadState(st.data(), st.size()), true);
        fresh.cpu.run(400000);
        checkBool("imbriquée : machine neuve, même issue", same(fresh), true);
        std::vector<uint8_t> a, b;
        m.saveState(a); fresh.saveState(b);
        checkBool("imbriquée : états finaux identiques (reset / neuve)", a == b, true);
    }
    // 7. Interruption en attente au RTE (VBL levée gestionnaire masqué) : le RTE reprend
    //    DANS l'instruction, l'interruption attend sa fin. Prise avant le redémarrage, sa
    //    première lecture effaçait la complétion et le cycle refautait (2 fautes au lieu
    //    d'une). [B] MC68030UM 3e éd. § 8.2.1 p. 8-29 et § 8.1.9 p. 8-17 (interruption reconnue
    //    en fin d'instruction).
    {
        const W irqSetup = {0x23FC, 0x00E0, 0x0280, 0x0000, 0x0070,       // vecteur 28 (VBL)
                            0x13FC, 0x0014, 0xFFFF, 0x8E01,               // SCU : HBL et VBL
                            0x46FC, 0x2000};                              // MOVE.W #$2000,SR
        const W irq = {0x5286, 0x2839, 0x0000, 0x0400, 0x4E73};           // D6 ; MOVE.L $400,D4 ; RTE
        const W mask = {0x46FC, 0x2700};
        auto pending = [&](const W& instr, const W& tail, uint32_t* d6 = nullptr) {
            Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
            boot(tt, rom(cat(cat(cat(setup, irqSetup), instr), store), cat(cat(cat(mask, outerHead), clearDf(0xCAFEBABE)), tail), irq));
            tt.cpu.setBreakpoint(0xE00204);             // gestionnaire, SR = $2700
            for (int i = 0; i < 40 && !tt.cpu.breakpointHit(); ++i) tt.cpu.run(200);
            tt.cpu.clearAllBreakpoints();
            tt.cpu.clearBreakpointHit();
            if (!d6) {
                // La reprise fait désormais partie du RTE : l'adresse de l'instruction
                // suspendue ne constitue plus une frontière pour un point d'arrêt.
                tt.cpu.setBreakpoint(0xE00030u + 2u * uint32_t(setup.size() + irqSetup.size()));
            }
            tt.cpu.raiseVbl();
            tt.cpu.run(400000);
            if (!d6) checkBool("RTE : aucun point d'arrêt entre le retour et la reprise",
                               tt.cpu.breakpointHit(), false);
            if (d6) *d6 = tt.cpu.reg(6);
            return result(tt);
        };
        expect("VBL en attente au RTE, écriture complétée", pending({0x23C2, 0x0100, 0x0800}, rte),
               0x11111111, 1, 1, 0, 0);
        expect("VBL en attente au RTE, lecture complétée", pending({0x2439, 0x0100, 0x0800}, rte),
               0xCAFEBABE, 1, 1, 0, 0);
        // Le gestionnaire renvoie ailleurs, sur une boucle sans accès : la complétion sans
        // objet ne doit pas retenir l'interruption.
        const uint32_t loop = 0xE00030u + 2u * uint32_t(setup.size() + irqSetup.size() + 3 + store.size() - 1);
        uint32_t taken = 0;
        pending({0x23C2, 0x0100, 0x0800}, cat({0x2F7C, uint16_t(loop >> 16), uint16_t(loop), 0x0002}, rte), &taken);
        checkHex("VBL en attente, reprise détournée : interruption prise", taken, 1u);
    }
    // 8. RTE tracé (T1 posé par le gestionnaire) : la trace aussi attend la fin de
    //    l'instruction reprise. Prise avant, elle perdait la complétion, et l'instruction
    //    refautait après chaque trace, sans fin. [B] MC68030UM 3e éd. § 12.7.1 p. 12-37.
    {
        const W traceSetup = {0x23FC, 0x00E0, 0x0280, 0x0000, 0x0024};    // vecteur 9 (trace)
        const W trace = {0x5286, 0x2839, 0x0000, 0x0400, 0x4E73};         // D6 ; MOVE.L $400,D4 ; RTE
        for (const bool write : {true, false}) {
            Machine tt(2u << 20, CpuCore::Moira, MachineType::Tt);
            boot(tt, rom(cat(cat(cat(setup, traceSetup), write ? W{0x23C2, 0x0100, 0x0800} : W{0x2439, 0x0100, 0x0800}), store),
                         cat(cat(cat(outerHead, clearDf(0xCAFEBABE)), {0x007C, 0x8000}), rte), trace));
            tt.cpu.run(400000);
            checkHex("RTE tracé : une seule exception de trace", tt.cpu.reg(6), 1u);
            expect(write ? "RTE tracé, écriture complétée" : "RTE tracé, lecture complétée", result(tt),
                   write ? 0x11111111 : 0xCAFEBABE, 1, 1, 0, 0);
        }
    }
}

// -----------------------------------------------------------------------------
//  A33 — DEUX CPU vivants dans le même processus.
//
//  `Cpu68k` jetait sur une seconde instance :
//      throw std::logic_error("Cpu68k supports only one live instance")
//  C'était le plafond qui interdisait le test unitaire d'une Machine, l'A/B en un
//  processus et l'anneau MIDI à deux nœuds. Ce test-ci est la RAISON D'ÊTRE du
//  chantier : s'il ne tournait pas, A33 n'aurait rien changé d'observable.
//
//  ⚠ Ce qu'il NE prouve PAS : deux CPU tournant SIMULTANÉMENT dans deux threads.
//  Le modèle est « à tour de rôle » — g_cur désigne l'instance active, posée à
//  l'entrée de run()/reset(). C'est ce qu'A33 promettait, ni plus ni moins.
// -----------------------------------------------------------------------------
static void testTwoCpus() {
    std::printf("Cpu68k — deux instances vivantes (A33)\n");

    Bus busA(512u * 1024u), busB(512u * 1024u);
    // Deux CPU sur DEUX bus : la construction du second jetait, avant A33.
    Cpu68k cpuA(busA), cpuB(busB);
    busA.cpu = &cpuA;
    busB.cpu = &cpuB;
    checkBool("deux Cpu68k coexistent (plus de logic_error)", true, true);

    // Chacun voit SON bus. On pose un vecteur de reset différent de chaque côté :
    // si les deux CPU partageaient un état, le second écraserait le premier.
    auto poke32 = [](Bus& b, uint32_t a, uint32_t v) {
        b.write8(a, uint8_t(v >> 24)); b.write8(a + 1, uint8_t(v >> 16));
        b.write8(a + 2, uint8_t(v >> 8)); b.write8(a + 3, uint8_t(v));
    };
    constexpr uint32_t kPcA = 0x001000, kPcB = 0x002000;
    for (Bus* b : {&busA, &busB}) { poke32(*b, 0, 0x00040000); }   // SSP
    poke32(busA, 4, kPcA);
    poke32(busB, 4, kPcB);
    // Une instruction inoffensive à chaque PC : bra.s vers soi-même ($60FE).
    busA.write8(kPcA, 0x60); busA.write8(kPcA + 1, 0xFE);
    busB.write8(kPcB, 0x60); busB.write8(kPcB + 1, 0xFE);

    cpuA.reset();
    cpuB.reset();
    checkHex("CPU A a pris le vecteur de SON bus", cpuA.pc(), kPcA);
    checkHex("CPU B a pris le vecteur de SON bus", cpuB.pc(), kPcB);

    // Et ils avancent INDÉPENDAMMENT : on ne fait tourner que A.
    const int64_t a0 = cpuA.busClockNow(), b0 = cpuB.busClockNow();
    cpuA.run(64);
    checkBool("faire tourner A avance l'horloge de A", cpuA.busClockNow() > a0, true);
    checkBool("… et laisse celle de B intacte", cpuB.busClockNow() == b0, true);

    // Puis seulement B : l'activation bascule proprement dans les deux sens.
    cpuB.run(64);
    checkBool("faire tourner B avance ensuite l'horloge de B",
              cpuB.busClockNow() > b0, true);
    checkHex("A n'a pas bougé de PC pendant que B tournait", cpuA.pc(), kPcA);
}

// -----------------------------------------------------------------------------
//  A39 — IKBD : le PROTOCOLE, table de vérité (2026-08-29).
//
//  `io/Ikbd.cpp` fait 1 189 lignes et n'avait qu'un test : celui du TDRE de son
//  ACIA. Le protocole du 6301 lui-même — l'accumulation des commandes multi-octets,
//  la longueur attendue de chacune, la forme des paquets de réponse — n'était
//  couvert QUE par des jeux réels, c'est-à-dire par « ça marche ou ça ne marche
//  pas », sans rien entre les deux.
//
//  Or c'est une machine à états pure : des octets entrent, des octets sortent.
//  Exactement ce que le patron « puce nue + Scheduler » d'A29 sait pincer.
// -----------------------------------------------------------------------------
namespace {

constexpr uint32_t kIkbdCtrl = 0xFFFC00, kIkbdData = 0xFFFC02;

struct IkbdRig {
    Mfp       mfp;
    Scheduler sched;
    Ikbd      ikbd{mfp};

    IkbdRig() {
        ikbd.setScheduler(&sched);
        // Ce que Machine câble pour de vrai : sans ces trois rappels, les octets que
        // l'IKBD met en file ne sont JAMAIS livrés et le test lirait du vide.
        sched.setCallback(Scheduler::IKBD,    [this] { ikbd.onResetResponse(); });
        sched.setCallback(Scheduler::IKBD_RX, [this] { ikbd.onRxDeliver(); });
        sched.setCallback(Scheduler::IKBD_TX, [this] { ikbd.onTxEmpty(); });
        ikbd.write8(kIkbdCtrl, 0x03);          // master reset de l'ACIA
        ikbd.write8(kIkbdCtrl, 0x96);          // format 8N1, RX int armée
    }
    void send(std::initializer_list<uint8_t> bytes) {
        for (uint8_t b : bytes) { ikbd.write8(kIkbdData, b); run(11264); }
    }
    void run(int64_t cycles) {
        const int64_t end = sched.now() + cycles;
        // Comme la boucle Machine : servir chaque échéance. runTo ne rejoue
        // une source qu'une fois par lot ; un saut unique manquerait le stop TX.
        while (sched.nextDue() >= 0 && sched.nextDue() <= end)
            sched.runTo(sched.nextDue());
        sched.runTo(end);
    }
    // Draine ce que l'IKBD a mis en file : RDRF (bit0 du statut) = un octet prêt.
    std::vector<uint8_t> drain(int64_t cycles = 400000) {
        std::vector<uint8_t> out;
        const int64_t end = sched.now() + cycles;
        while (sched.now() < end) {
            if (ikbd.read8(kIkbdCtrl) & 0x01) out.push_back(ikbd.read8(kIkbdData));
            else sched.runTo(sched.now() + 512);
        }
        return out;
    }
};

}  // namespace

static void testIkbdProtocol() {
    std::printf("IKBD 6301 (protocole : longueurs, accumulation, paquets)\n");

    // --- 1. Interrogation joystick ($16) : $FD + 2 octets --------------------
    // La commande la plus simple qui RÉPOND : un octet en entrée, trois en sortie.
    {
        IkbdRig r;
        r.drain(200000);                        // vide la réponse de reset éventuelle
        r.send({0x16});
        const auto p = r.drain();
        checkInt("$16 (interrogate) : 3 octets de réponse", long(p.size()), 3);
        if (p.size() == 3) checkHex("$16 : en-tête $FD", p[0], 0xFD);
    }

    // --- 2. Une commande multi-octets n'agit qu'une fois COMPLÈTE ------------
    // $09 (AbsMouseMode) attend 5 octets. Envoyer l'opcode et deux paramètres ne
    // doit RIEN déclencher — et surtout, l'octet suivant reste un PARAMÈTRE, pas
    // une nouvelle commande. Une table de longueurs fausse désynchronise ici, et
    // le symptôme apparaît des milliers de cycles plus loin, dans un jeu.
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x09, 0x02, 0x80});             // 3 octets sur 5 : incomplet
        r.send({0x16});                         // 4e octet : PARAMÈTRE, pas interrogate
        const auto p = r.drain();
        checkInt("commande incomplète : aucune réponse", long(p.size()), 0);
    }

    // --- 3. … et elle agit dès qu'elle est complète --------------------------
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x09, 0x02, 0x80, 0x01, 0x90}); // AbsMouseMode complet (5 octets)
        r.send({0x0D});                         // ReadAbsMousePos → $F7 + 5 octets
        const auto p = r.drain();
        checkInt("$0D (pos. absolue) : 6 octets", long(p.size()), 6);
        if (p.size() == 6) checkHex("$0D : en-tête $F7", p[0], 0xF7);
    }

    // --- 4. Un opcode INCONNU est un NOP qui ne désynchronise pas ------------
    // Port de Hatari IKBD_RunKeyboardCommand : commande inconnue → tampon vidé.
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x55});                         // inconnu
        r.send({0x16});                         // doit être compris comme interrogate
        const auto p = r.drain();
        checkInt("opcode inconnu : NOP, la commande suivante passe", long(p.size()), 3);
    }

    // --- 5. PAUSE OUTPUT ($13) gèle la sortie ; TOUTE commande valide la lève -
    // Détail fidèle d'Hatari (« Any new valid command will unpause the output ») :
    // ce n'est PAS seulement $11 qui reprend. Un programme qui met en pause puis
    // envoie n'importe quelle commande doit revoir ses paquets.
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x13});                         // PAUSE OUTPUT
        r.ikbd.keyEvent(0x1E, true);            // une touche pressée
        checkInt("sous PAUSE : rien ne sort", long(r.drain(200000).size()), 0);
        r.send({0x08});                         // RelMouseMode : commande valide QUELCONQUE
        checkBool("toute commande valide lève la pause",
                  r.drain(200000).size() > 0, true);
    }

    // --- 6. La table des longueurs, opcode par opcode ------------------------
    // Recopiée de Hatari KeyboardCommands[] (ikbd.c:222-266). Une longueur fausse
    // ne se voit PAS à l'exécution normale : elle décale le flux de commandes du
    // jeu qui l'utilise, et de lui seul.
    {
        IkbdRig r;
        struct { uint8_t op; int len; } kTable[] = {
            {0x80,2},{0x07,2},{0x08,1},{0x09,5},{0x0A,3},{0x0B,3},{0x0C,3},{0x0D,1},
            {0x0E,6},{0x0F,1},{0x10,1},{0x11,1},{0x12,1},{0x13,1},{0x14,1},{0x15,1},
            {0x16,1},{0x17,2},{0x18,1},{0x19,7},{0x1A,1},{0x1B,7},{0x1C,1},{0x20,4},
            {0x21,3},{0x22,3},
            {0x87,1},{0x88,1},{0x89,1},{0x8A,1},{0x8B,1},{0x8C,1},{0x8F,1},{0x90,1},
            {0x92,1},{0x94,1},{0x95,1},{0x99,1},{0x9A,1},
        };
        int bad = 0;
        for (const auto& e : kTable)
            if (r.ikbd.commandLengthForTest(e.op) != e.len) {
                ++bad;
                std::printf("  FAIL longueur $%02X = %d (Hatari : %d)\n",
                            e.op, r.ikbd.commandLengthForTest(e.op), e.len);
            }
        checkInt("39 longueurs de commande == table Hatari", bad, 0);
        checkInt("opcode inconnu : longueur 0 (NOP)", r.ikbd.commandLengthForTest(0x55), 0);
    }

    // --- 7. $09 GARDE la position interne (ROM 6301 $FACB) -------------------
    // La doc du protocole annonce une remise à zéro (« Resets the ikbd maintained
    // X and Y coordinates »), mais la ROM ne copie que les bornes ($AA-$AD) ; Hatari
    // a raison. $0E pose la position et passe en mode absolu ($FB5F).
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x0E, 0x00, 0x00, 0xFA, 0x00, 0x96});   // position (250,150), mode absolu
        r.send({0x09, 0x00, 0xFF, 0x00, 0xFF});          // bornes 255 seulement
        r.send({0x0D});
        const auto p = r.drain();
        checkInt("$09 puis $0D : 6 octets", long(p.size()), 6);
        if (p.size() == 6) {
            checkHex("$09 : X conservé", (p[2] << 8) | p[3], 0xFA);
            checkHex("$09 : Y conservé", (p[4] << 8) | p[5], 0x96);
        }
    }

    // --- 8. $88 souris coupée : réponse COMPLÈTE de 8 octets ----------------
    // « Replies are padded to 8 bytes. » Hatari n'émet que $F6 quand la souris
    // est coupée ($12/$14/$17) : le flux se désynchronise. On rapporte le dernier
    // mode souris choisi.
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x14});                                  // joystick auto → souris coupée
        r.send({0x88});
        const auto p = r.drain();
        checkInt("$14 puis $88 : 8 octets", long(p.size()), 8);
        if (p.size() == 8) {
            checkHex("$88 : en-tête $F6", p[0], 0xF6);
            checkHex("$88 : dernier mode choisi (REL au boot)", p[1], 0x08);
        }
        r.send({0x09, 0x01, 0x3F, 0x00, 0xC7});          // ABS 319×199
        r.send({0x12});                                  // DISABLE MOUSE
        r.send({0x88});
        const auto q = r.drain();
        checkInt("ABS puis $12 puis $88 : 8 octets", long(q.size()), 8);
        if (q.size() == 8) {
            checkHex("$88 : mode ABS conservé", q[1], 0x09);
            checkHex("$88 : MaxX conservé", (q[2] << 8) | q[3], 0x013F);
        }
    }

    // --- 9. $9A : interrogation ($15) ≠ joysticks désactivés ($1A) ----------
    {
        IkbdRig r;
        r.drain(200000);
        r.send({0x15});
        r.send({0x9A});
        auto p = r.drain();
        checkInt("$15 puis $9A : 8 octets", long(p.size()), 8);
        if (p.size() == 8) checkHex("$15 : joysticks toujours disponibles", p[1], 0x00);
        r.send({0x1A});
        r.send({0x9A});
        p = r.drain();
        if (p.size() == 8) checkHex("$1A : joysticks désactivés", p[1], 0x1A);
        else checkInt("$1A puis $9A : 8 octets", long(p.size()), 8);
        r.send({0x15});
        r.send({0x9A});
        p = r.drain();
        if (p.size() == 8) checkHex("$15 après $1A : rallumés", p[1], 0x00);
        else checkInt("$15 puis $9A : 8 octets", long(p.size()), 8);
    }
}

// -----------------------------------------------------------------------------
//  Synthé GM intégré (GmSynth / TinySoundFont) — le pendant Linux/Windows du
//  DLSMusicDevice. Table de vérité du chemin complet : ouverture de la banque
//  livrée (roms/gm/TimGM6mb.sf2), octets ACIA → parseur → événements datés →
//  rendu découpé au cycle. « La note posée à mi-trame ne sonne QUE la 2ᵉ moitié »
//  est exactement le genre de dérive qu'aucun étalon pixel n'attraperait.
// -----------------------------------------------------------------------------
static void testGmSynth() {
    std::printf("Synthé GM intégré (TinySoundFont, roms/gm/)\n");
    checkBool("GmSynth::available()", GmSynth::available(), true);

    GmSynth gm;
    // run_all.py lance tout depuis la racine du dépôt : roms/gm est la banque LIVRÉE.
    if (!gm.open("roms/gm", 48000)) {
        ++g_fail;
        std::printf("  FAIL open(roms/gm) : %s\n", gm.lastError().c_str());
        return;
    }
    checkBool("une banque est nommée", !gm.soundFont().empty(), true);

    auto energy = [](const float* lr, int from, int to) {
        double e = 0; for (int i = 2 * from; i < 2 * to; ++i) e += double(lr[i]) * lr[i];
        return e;
    };
    // Une trame de 800 échantillons couvrant [0, 160000) cycles. Note posée au
    // cycle 80000 (pile à mi-trame) : la première moitié doit rester muette, la
    // seconde doit sonner — c'est la datation à l'échantillon qu'on éprouve.
    {
        std::vector<float> lr(1600, 0.0f);
        // Canal 16 dès l'ouverture, sans Program Change préalable.
        for (uint8_t b : {uint8_t(0x9F), uint8_t(0x3C), uint8_t(0x64)}) gm.byteAt(b, 80000);
        gm.render(lr.data(), 800, 0, 160000);
        checkBool("1re moitié muette (note à mi-trame)", energy(lr.data(), 0, 390) == 0.0, true);
        checkBool("2e moitié sonne", energy(lr.data(), 410, 800) > 0.0, true);
    }
    // Percussions : canal 10 (0x99) → banque 128. Un .sf2 GM doit y répondre.
    {
        std::vector<float> lr(1600, 0.0f);
        for (uint8_t b : {uint8_t(0x99), uint8_t(0x26), uint8_t(0x64)}) gm.byteAt(b, 0);
        gm.render(lr.data(), 800, 0, 160000);
        checkBool("canal 10 percussif sonne", energy(lr.data(), 0, 800) > 0.0, true);
    }
    // Note-off par vélocité 0 : pas de crash,
    // et le silence revient une fois les queues de relâchement éteintes.
    {
        for (uint8_t b : {uint8_t(0x9F), uint8_t(0x3C), uint8_t(0x00),
                          uint8_t(0x99), uint8_t(0x26), uint8_t(0x00)}) gm.byteAt(b, 0);
        std::vector<float> lr(9600, 0.0f);
        for (int i = 0; i < 40; ++i) {           // ~4 s : au-delà de tout release GM
            std::fill(lr.begin(), lr.end(), 0.0f);
            gm.render(lr.data(), 4800, 0, 960000);
        }
        checkBool("silence après note off + release", energy(lr.data(), 0, 4800) < 1e-9, true);
    }
    // Avec la pédale active, la panique et le CC121 doivent tous deux permettre
    // de relâcher la prochaine note. L'orgue tient son niveau tant que la pédale reste basse.
    for (bool panic : {false, true}) {
        std::vector<float> lr(9600);
        auto render = [&] {
            std::fill(lr.begin(), lr.end(), 0.0f);
            gm.render(lr.data(), 4800, 0, 960000);
        };
        for (int b : {0xC0, 16, 0xB0, 64, 127}) gm.byteAt(uint8_t(b), 0);
        render();
        if (panic) gm.panic();
        else for (int b : {0xB0, 121, 0}) gm.byteAt(uint8_t(b), 0);
        for (int b : {0x90, 60, 100}) gm.byteAt(uint8_t(b), 0);
        render();
        checkBool("note après reset des contrôleurs audible", energy(lr.data(), 0, 4800) > 0, true);
        for (int b : {0x80, 60, 0}) gm.byteAt(uint8_t(b), 0);
        for (int i = 0; i < 21; ++i) render();
        checkBool(panic ? "panique relâche la pédale" : "CC121 relâche la pédale",
                  energy(lr.data(), 0, 4800) < 1e-9, true);
    }
    // Même note, même banque : les contrôleurs transitoires doivent revenir
    // à leur valeur de repos sans modifier les réglages du mixage ou du RPN.
    auto attack = [&](std::initializer_list<int> setup) {
        std::vector<float> lr(1600);
        if (!gm.open("roms/gm", 48000)) {
            ++g_fail;
            return lr;
        }
        for (int b : setup) gm.byteAt(uint8_t(b), 0);
        for (int b : {0x90, 60, 100}) gm.byteAt(uint8_t(b), 0);
        gm.render(lr.data(), 800, 0, 160000);
        return lr;
    };
    checkBool("CC121 recentre le pitch bend", attack({0xE0, 127, 127, 0xB0, 121, 0})
              == attack({}), true);
    checkBool("CC121 restaure l'expression et conserve volume/pan",
              attack({0xB0, 7, 90, 10, 16, 11, 32, 43, 0, 121, 0})
              == attack({0xB0, 7, 90, 10, 16}), true);
    checkBool("CC121 conserve la plage du bend et désélectionne le RPN",
              attack({0xB0, 101, 0, 100, 0, 6, 12, 121, 0, 6, 3, 0xE0, 127, 127})
              == attack({0xB0, 101, 0, 100, 0, 6, 12, 0xE0, 127, 127}), true);
    // Banque chargée tardivement (page web, au premier octet MIDI) : les réglages reçus
    // synthé fermé s'appliquent à l'ouverture, les notes de l'attente ne sonnent pas.
    {
        GmSynth late;
        for (int b : {0xC0, 16, 0xB0, 7, 90, 101, 0, 100, 0, 6, 12, 0x90, 60, 100, 0xE0, 127, 127})
            late.byteAt(uint8_t(b), 0);
        checkBool("fermé : programme retenu", late.heldProgram(0) == 16, true);
        checkBool("fermé : volume retenu", late.heldControl(0, 7) == 90, true);
        checkBool("fermé : plage du bend retenue", late.heldControl(0, 6) == 12, true);
        if (!late.open("roms/gm", 48000)) {
            ++g_fail;
            std::printf("  FAIL open tardif : %s\n", late.lastError().c_str());
        } else {
            checkBool("ouvert : réglages appliqués puis oubliés", late.heldProgram(0) == -1, true);
            std::vector<float> lr(1600);
            late.render(lr.data(), 800, 0, 160000);
            checkBool("note de l'attente non jouée (aucune note tenue)", energy(lr.data(), 0, 800) == 0.0, true);
            std::fill(lr.begin(), lr.end(), 0.0f);
            for (int b : {0x90, 60, 100}) late.byteAt(uint8_t(b), 0);
            late.render(lr.data(), 800, 0, 160000);
            checkBool("ouverture tardive = mêmes réglages qu'envoyés synthé ouvert",
                      lr == attack({0xC0, 16, 0xB0, 7, 90, 101, 0, 100, 0, 6, 12, 0xE0, 127, 127}), true);
        }
    }
    gm.close();
    checkBool("close() : plus ouvert", gm.isOpen(), false);
}

// -----------------------------------------------------------------------------
//  Scripts joystick (util/JoyScript.hpp) — la grammaire de --joy-script.
//  Elle décide de ce qu'un pilote EXTERNE peut demander à la machine : une
//  combinaison mal compilée, c'est un jeu qu'on ne sait pas jouer (le tir de
//  Rick Dangerous = feu+direction) ou, pire, une entrée silencieusement fausse
//  qui rendrait irreproductible un rejeu censé l'être. D'où le test à la valeur
//  près, et pas seulement au nombre de trames.
// -----------------------------------------------------------------------------
static void checkMasks(const char* what, const std::string& src,
                       const std::vector<uint8_t>& want) {
    std::vector<uint8_t> got;
    std::string err;
    if (!neost::joyscript::parse(src, got, err)) {
        ++g_fail;
        std::printf("  FAIL %-46s refusé : %s\n", what, err.c_str());
        return;
    }
    if (got == want) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s = [", what);
    for (const uint8_t b : got) std::printf("%02X ", b);
    std::printf("]\n%54s attendu [", "");
    for (const uint8_t b : want) std::printf("%02X ", b);
    std::printf("]\n");
}

static void checkRejected(const char* what, const std::string& src) {
    std::vector<uint8_t> got;
    std::string err;
    if (!neost::joyscript::parse(src, got, err)) { ++g_ok; return; }
    ++g_fail;
    std::printf("  FAIL %-46s ACCEPTÉ (%zu trames) — devait être refusé\n",
                what, got.size());
}

static void testJoyScript() {
    using namespace neost::joyscript;
    std::printf("scripts joystick (util/JoyScript.hpp)\n");

    // Rétro-compatibilité : les recettes existantes (Lethal Xcess « FFFF ») ne
    // doivent pas changer de sens en gagnant la nouvelle grammaire.
    checkMasks("\"FFFF\" (recette existante)", "FFFF", {0x80, 0x80, 0x80, 0x80});
    checkMasks("\"UDLRF.\" bits ST",           "UDLRF.", {0x01, 0x02, 0x04, 0x08, 0x80, 0x00});

    // Combinaisons : la raison d'être du lot. [DF] est bas+feu ($82), surtout
    // PAS la valeur hexa $DF — c'est le piège que le préfixe $ vient trancher.
    checkMasks("[UF] = feu + haut",            "[UF]", {0x81});
    checkMasks("[DF] = feu + bas (dynamite)",  "[DF]", {0x82});
    checkMasks("[UL] = diagonale",             "[UL]", {0x05});
    checkMasks("[$88] masque hexa brut",       "[$88]", {0x88});
    checkMasks("[0x0F] masque hexa 0x",        "[0x0F]", {0x0F});

    // Répétition : N est le TOTAL, pas un ajout.
    checkMasks("\"R*3\" répétition",           "R*3", {0x08, 0x08, 0x08});
    checkMasks("\"[UF]*2.\" sur groupe",       "[UF]*2.", {0x81, 0x81, 0x00});
    checkMasks("\"F*1\" répétition à 1",       "F*1", {0x80});
    checkMasks("\"F*0\" répétition à 0",       "F*0", {});

    // Confort des scripts en fichier : blancs ignorés, « # » commente la ligne.
    checkMasks("blancs et sauts de ligne",     " R\tR\n R ", {0x08, 0x08, 0x08});
    checkMasks("commentaire # jusqu'au \\n",   "# feu\nF F", {0x80, 0x80});
    checkMasks("commentaires CR, CRLF et fin de fichier", "R# un\rU# deux\r\nD# fin", {0x08, 0x01, 0x02});
    checkMasks("script vide",                  "", {});

    checkMasks("script UTF-8 avec BOM", "\xEF\xBB\xBF" "UF", {0x01, 0x80});
    checkMasks("blancs dans un groupe", "[ U\tF ] [ $88 ]", {0x81, 0x88});
    {
        std::vector<uint8_t> frames;
        std::string err;
        checkBool("échec du script sans préfixe jouable",
                  !parse("R*2 Z", frames, err) && frames.empty() && !err.empty(), true);
    }

    // Refus : un script fautif doit échouer AVANT le boot, pas se taire. L'ancien
    // parseur traduisait tout token inconnu en « neutre » — une faute de frappe
    // devenait une entrée muette, donc un rejeu faussé sans le moindre message.
    checkRejected("'[' non fermé",             "R*30[DF");
    checkRejected("token inconnu 'Z'",         "R*30ZZ");
    checkRejected("'*' sans compte",           "R*");
    checkRejected("groupe vide '[]'",          "[]");
    checkRejected("masque hexa > $FF",         "[$1FF]");
    checkRejected("hexa invalide '[$ZZ]'",     "[$ZZ]");
    checkRejected("lettre inconnue en groupe", "[UX]");
    checkRejected("répétition démesurée",      "R*99999999");
    // Le plafond PAR TOKEN ne bornait pas le TOTAL : « R*10000000 » répété 200 fois
    // compilait 2 milliards de trames et 2,5 Go de RSS avant que quiconque ne s'en
    // aperçoive. C'est le total qui doit être borné.
    checkRejected("total > 10M trames",        "R*9000000 R*9000000");
    checkMasks("10M trames exactement acceptées", "R*10000000",
               std::vector<uint8_t>(10000000, 0x08));

    // parseHexU32 : partagé avec --probe/--hash-ram, donc testé ici aussi.
    uint32_t v = 0;
    checkBool("parseHexU32($FF8240)", parseHexU32("$FF8240", v) && v == 0xFF8240u, true);
    checkBool("parseHexU32(0x1000)",  parseHexU32("0x1000", v)  && v == 0x1000u,   true);
    checkBool("parseHexU32(466)",     parseHexU32("466", v)     && v == 0x466u,    true);
    checkBool("parseHexU32(\"\") refusé",   parseHexU32("", v),          false);
    checkBool("parseHexU32(xyz) refusé",    parseHexU32("xyz", v),       false);
    checkBool("parseHexU32(9 chiffres) refusé", parseHexU32("123456789", v), false);
}

// CompDisks : catalogue des disquettes de compilation (data/compdisks, MIT).
static void testCompDisks() {
    neost::CompDiskCatalog c;
    const char* json = R"({
      "Pompey Pirates Disk 1": {"Games": "Rick Dangerous", "File": "PP_001.MSA", "Team": "Pompey Pirates"},
      "Alternate image": {"Games": "Other", "File": "PP0001.MSA", "Team": "Pompey Pirates"},
      "Fuzion Disk 77": {"Games": "Darkman, Puzzmania", "File": "FUZ077.MSA", "Team": "Fuzion", "Extra": [1, {"x": 2}]},
      "Automation Disk 77": {"Games": "A, B", "File": "AUTO077.MSA", "Team": "Automation"},
      "Medway Boys Disk 12": {"Games": "Caf\u00e9 \"Q\"", "File": "MB12.ST", "Team": "Medway Boys"},
      "Medway Boys Disk 12b": {"Games": "Other", "File": "MB12B.ST", "Team": "Medway Boys"}
    })";
    checkInt("compdisks: chargement", (c.loadFromText(json)) ? 1 : 0, 1);
    checkInt("compdisks: 6 entrées", (c.size() == 6) ? 1 : 0, 1);
    auto name = [&](const char* f) { const auto* e = c.find(f); return e ? e->name : std::string("-"); };
    checkInt("compdisks: nom exact sans casse ni extension", (name("disks/st/pp_001.msa") == "Pompey Pirates Disk 1") ? 1 : 0, 1);
    checkInt("compdisks: préfixe compatible (fuz ⊂ fuzcd)", (name("fuzcd077.msa") == "Fuzion Disk 77") ? 1 : 0, 1);
    checkInt("compdisks: nom d'équipe et numéro", (name("Automation 77.st") == "Automation Disk 77") ? 1 : 0, 1);
    checkStr("compdisks: nom d'équipe distinct de l'abréviation du fichier",
             name("Pompey Pirates Disk 1.st"), "Pompey Pirates Disk 1");
    checkInt("compdisks: numéro seul ne suffit pas", (name("xyz077.st") == "-") ? 1 : 0, 1);
    checkInt("compdisks: pas de numéro, pas d'entrée", (name("Rick Dangerous.st") == "-") ? 1 : 0, 1);
    checkInt("compdisks: échappements \\u et \\\" rendus", (c.find("mb12.st") && c.find("mb12.st")->games == "Caf\xc3\xa9 \"Q\"") ? 1 : 0, 1);
    checkInt("compdisks: deux candidats (12, 12b) → aucun", (name("medway 12.st") == "-") ? 1 : 0, 1);
    checkStr("compdisks: variantes de séparateurs ambiguës → aucun", name("PP-01.st"), "-");
    checkInt("compdisks: forme inattendue refusée", (!c.loadFromText("[1,2]")) ? 1 : 0, 1);

    {
        neost::CompDiskCatalog parsed;
        checkBool("JSON : signature UTF-8 d'un catalogue Windows",
                  parsed.loadFromText("\xEF\xBB\xBF" R"({"Title":{"File":"disk.st"}})")
                      && parsed.find("disk.st"), true);
        checkBool("JSON : texte après l'objet refusé sans remplacer le catalogue",
                  !c.loadFromText(std::string(json) + " leftover") && c.size() == 6, true);
        checkBool("JSON : échappement inconnu refusé",
                  !parsed.loadFromText(R"({"Title":{"Games":"bad\q"}})"), true);
        checkBool("JSON : substitut UTF-16 sans paire refusé",
                  !parsed.loadFromText(R"({"Title":{"Games":"\uD83D\u0041"}})"), true);
        checkBool("JSON : champ inconnu sans valeur refusé",
                  !parsed.loadFromText(R"({"Title":{"File":"new.st","Extra":}})"), true);
        checkBool("JSON : chaînes Unicode et nombres avec exposant dans les métadonnées",
                  parsed.loadFromText(R"({"Title":{"File":"disk.st","Games":"\uD83C\uDFAE","Extra":[-0.25E+2,true,null]}})")
                      && parsed.find("disk.st")
                      && parsed.find("disk.st")->games == "\xF0\x9F\x8E\xAE", true);
    }
    // Le vrai catalogue, s'il est là (dépôt) : 4 515 entrées, Fuzion 77 retrouvé depuis fuzcd077.
    neost::CompDiskCatalog real;
    if (real.load("data/compdisks/CompDisks.json")) {
        checkInt("compdisks: catalogue réel, 4 515 entrées", (real.size() == 4515) ? 1 : 0, 1);
        checkInt("compdisks: fuzcd077 → Fuzion", (real.find("fuzcd077.msa") && real.find("fuzcd077.msa")->team == "Fuzion") ? 1 : 0, 1);
        const auto* pompey = real.find("Pompey Pirates Disk 12.st");
        checkStr("compdisks: le menu réel PP_012 par nom d'équipe", pompey ? pompey->name : "", "Pompey Pirates Disk 12");
        const auto* fuzion = real.find("Fuzion Disk 8.st");
        checkStr("compdisks: le 8 de l'équipe Fuzion & V8 n'est pas un numéro de disque",
                 fuzion ? fuzion->name : "", "Fuzion Disk 8");
        const auto* fof = real.find("LGD/FoF/FOF_025.ST");
        checkStr("compdisks: fichier LGD avec séparateur", fof ? fof->name : "", "Flame of Finland Disk 25");
        checkBool("compdisks: le disque FoF 25 contient Defenders of the Earth",
                  fof && fof->games.find("Defenders of the Earth") != std::string::npos, true);
        checkBool("compdisks: ajoute SuperGAU", real.loadSupplement("data/compdisks/SuperGAU.json"), true);
        checkInt("compdisks: 939 compilations SuperGAU ajoutées", real.size(), 4515 + 939);
        checkBool("compdisks: les entrées CompDisks survivent au chargement du supplément",
                  real.find("fuzcd077.msa") && real.find("fuzcd077.msa")->team == "Fuzion", true);
        const auto* gau = real.find("disks/SuperGAU/GAU_001.MSA");
        checkBool("compdisks: GAU_001 contient Crystal Castles",
                  gau && gau->team == "SuperGAU" && gau->games.find("Crystal Castles") != std::string::npos, true);
        checkBool("compdisks: ZIP SuperGAU TOSEC", gau && gau ==
                  real.find("SuperGAU Compilation 001 (19xx)(SuperGAU).zip"), true);
        const auto* variant = real.find("SuperGAU Compilation 022 (19xx)(SuperGAU)[a].zip");
        checkBool("compdisks: une variante TOSEC retrouve le numéro de compilation",
                  variant && variant == real.find("gau22.st"), true);
        checkBool("compdisks: SuperGAU User Disk est une autre série",
                  real.find("SuperGAU User Disk 001 (19xx)(SuperGAU).st") == nullptr, true);
        checkBool("compdisks: numéro SuperGAU absent du catalogue",
                  real.find("SuperGAU Compilation 145 (19xx)(SuperGAU).zip") == nullptr, true);
        checkBool("compdisks: ajoute Atari-PD", real.loadSupplement("data/compdisks/AtariPD.json"), true);
        checkBool("compdisks: ajoute SidecarTridge", real.loadSupplement("data/compdisks/SidecarTridge.json"), true);
        checkInt("compdisks: 273 entrées Atari-PD et 130 SidecarTridge ajoutées",
                 real.size(), 4515 + 939 + 273 + 130);
        const auto* fraktal = real.find("disks/Falcon/fa009.zip");
        checkBool("compdisks: Fraktal indexé dans Atari-PD Falcon",
                  fraktal && fraktal->team == "Atari-PD Falcon"
                  && fraktal->games.find("Fraktal") != std::string::npos, true);
        const auto* gfa = real.find("GFA Club 091 (19xx)(GFA Club).zip");
        const auto* gfaAlt = real.find("GFA Club 091 (19xx)(GFA Club)[a].zip");
        checkBool("compdisks: GFA-Club reconnaît l'image sans suffixe TOSEC",
                  gfa && gfa == real.find("GFA_Club-91.st"), true);
        checkBool("compdisks: l'archive GFA-Club variante a son entrée",
                  gfaAlt && gfaAlt != gfa && gfaAlt->team == "Atari-PD GFA-Club", true);
        const auto* sidecar = real.find("disks/SidecarTridge/4kspread_svse_2026.st");
        checkStr("compdisks: titre SidecarTridge d'un fichier ST", sidecar ? sidecar->name : "",
                 "4K Mega Spreadpoint Intro - Silly Venture SE 2026");
        checkBool("compdisks: ajoute FaST-Club", real.loadSupplement("data/compdisks/FaSTClub.json"), true);
        checkBool("compdisks: ajoute Floppyshop", real.loadSupplement("data/compdisks/Floppyshop.json"), true);
        checkBool("compdisks: ajoute ST Format", real.loadSupplement("data/compdisks/STFormat.json"), true);
        checkBool("compdisks: charge les empreintes Atari ST",
                  real.loadFingerprints("data/compdisks/Fingerprints.tsv"), true);
        const auto* fast = real.find("FaST Club Programming 463.st");
        checkBool("compdisks: FaST-Club indexe les outils STOS",
                  fast && fast->games.find("STOS EXTENSIONS") != std::string::npos, true);
        const auto* midi = real.find("mid-0011.st");
        checkBool("compdisks: Floppyshop reconnaît les disques MIDI",
                  midi && midi->games.find("Accompanist") != std::string::npos, true);
        const auto* stf = real.find("stf52b.zip");
        checkBool("compdisks: ST Format distingue le second disque du numéro 52",
                  stf && stf->games == "Wordflair", true);
    }

    namespace fs = std::filesystem;
    fs::path directory;
    for (int n = 0; n < 1000; ++n) {
        const auto candidate = neost::testtmp::root() / ("neost-compdisks-" + std::to_string(n));
        if (fs::create_directory(candidate)) { directory = candidate; break; }
    }
    checkBool("compdisks: dossier de test", !directory.empty(), true);
    if (directory.empty()) return;
    const auto dat = directory / "Fingerprints.tsv";
    const auto renamed = directory / "renommee.stx";
    std::ofstream(dat) << "extension\ttaille\tcrc32\tsource\tnom\tlogiciels\n"
                      << ".stx\t9\tcbf43926\tTOSEC\tÉdition identifiée\n";
    std::ofstream(renamed, std::ios::binary) << "123456789";
    checkBool("compdisks: charge le DAT minimal", c.loadFingerprints(dat.string()), true);
    const auto* matched = c.find(renamed.string());
    checkStr("compdisks: reconnaît le contenu d'une image renommée",
             matched ? matched->name : "", "Édition identifiée");
    {
        std::ofstream out(dat, std::ios::binary);
        out << "extension\ttaille\tcrc32\tsource\tnom\tlogiciels\r\n"
            << ".stx\t9\tcbf43926\tTOSEC\tÉdition CRLF\tJeu\r\n";
        out.close();
        const bool ok = c.loadFingerprints(dat.string());
        const auto* crlf = c.find(renamed.string());
        checkBool("compdisks : empreintes TSV CRLF sans retour chariot dans le titre",
                  ok && crlf && crlf->name == "Édition CRLF" && crlf->games == "Jeu", true);
    }
    const auto modified = fs::last_write_time(renamed);
    std::ofstream(renamed, std::ios::binary) << "987654321";
    fs::last_write_time(renamed, modified + std::chrono::seconds(2));
    checkBool("compdisks: une image modifiée perd son identification", c.find(renamed.string()) != nullptr, false);
    const auto legend = directory / "atari-legend.tsv";
    std::ofstream(legend) << "disque\tgroupe\tnom (CompDisks)\tlogiciels\tsource\tremarque\n"
                         << "renommee.stx\tAtari Legend\tÉdition locale\tJeu\tAtari Legend\tTest\n";
    checkBool("compdisks: charge l'index Atari Legend local", c.loadLegendIndex(legend.string()), true);
    const auto* local = c.find(renamed.string());
    checkStr("compdisks: utilise le chemin vérifié par Atari Legend", local ? local->name : "", "Édition locale");

    std::ofstream(legend) << "wrong header\n";
    const bool reloaded = c.loadLegendIndex(legend.string());
    local = c.find(renamed.string());
    checkBool("compdisks : index local conservé si le rechargement échoue",
              !reloaded && local && local->name == "Édition locale", true);
    fs::remove_all(directory);
}

// -----------------------------------------------------------------------------
//  Lot « puces » du 2026-11-12 : chaque défaut corrigé a sa table, puce nue +
//  Scheduler, sans machine ni ROM. Chacune échoue sur le code d'avant le correctif.
// -----------------------------------------------------------------------------

// [B] MC6850 § Counter Divide Select Bits p. 8, § Interrupt Request p. 6 : sous master
// reset maintenu (CR1-0=11), l'émetteur est initialisé ; un octet écrit n'en sort jamais.
static void testAciaResetHoldsTx() {
    std::printf("ACIA 6850 (écriture TDR sous master reset maintenu, TDRE rattrapé)\n");
    {   // MIDI : rien sur MIDI OUT, ni pendant le reset, ni à sa sortie.
        Scheduler sched; Mfp mfp; MidiAcia midi(mfp); int64_t live = 0;
        midi.setScheduler(&sched); sched.setLiveClock([&] { return live; });
        sched.setCallback(Scheduler::MIDI_TX, [&] { midi.onTxEmpty(); });
        int out = 0;
        midi.setMidiSinkTimed([&](uint8_t, int64_t) { ++out; });
        midi.write8(0xFFFC04, 0x03);
        midi.write8(0xFFFC06, 0xAA);
        live = 5000; sched.runTo(live);
        checkInt("MIDI : TDR écrit sous reset tenu → 0 octet émis", out, 0);
        midi.write8(0xFFFC04, 0x15);
        live = 20000; sched.runTo(live);
        checkInt("MIDI : sortie du reset → toujours 0 octet", out, 0);
        checkHex("MIDI : TDRE relu à 1 après la sortie", midi.read8(0xFFFC04) & 0x02, 0x02);
        midi.write8(0xFFFC06, 0x90);
        live = 40000; sched.runTo(live);
        checkInt("MIDI : écriture hors reset → 1 octet émis", out, 1);
    }
    {   // IKBD : la commande écrite sous reset n'est ni reçue ni exécutée par le 6301.
        auto answered = [](bool holdReset) {
            Mfp mfp; Scheduler s; Ikbd ikbd{mfp}; int64_t live = 0;
            ikbd.setScheduler(&s); s.setLiveClock([&] { return live; });
            s.setCallback(Scheduler::IKBD_TX, [&] { ikbd.onTxEmpty(); });
            s.setCallback(Scheduler::IKBD_RX, [&] { ikbd.onRxDeliver(); });
            s.setCallback(Scheduler::IKBD, [&] { ikbd.onResetResponse(); });
            auto adv = [&](int64_t t) { live = t; s.runTo(t); };
            ikbd.write8(0xFFFC00, 0x96);
            adv(1000000);                                       // boot du 6301 passé
            while (ikbd.read8(0xFFFC00) & 1) (void)ikbd.read8(0xFFFC02);
            if (holdReset) ikbd.write8(0xFFFC00, 0x03);
            live = 1000100; ikbd.write8(0xFFFC02, 0x1C);        // INTERROGATE TIME-OF-DAY CLOCK
            adv(1030000);
            ikbd.write8(0xFFFC00, 0x96);
            int n = 0;                                          // 7 octets attendus hors reset
            for (int i = 0; i < 40; ++i) {
                adv(live + 20000);
                if (ikbd.read8(0xFFFC00) & 1) { (void)ikbd.read8(0xFFFC02); ++n; }
            }
            return n;
        };
        checkInt ("IKBD : $1C hors reset → 7 octets d'horloge", answered(false), 7);
        checkInt ("IKBD : $1C écrit sous reset tenu → aucune réponse", answered(true), 0);
    }
    {   // IKBD : statut lu après le front de transfert, événement pas encore dispatché.
        Mfp mfp; Scheduler s; Ikbd ikbd{mfp}; int64_t live = 0;
        ikbd.setScheduler(&s); s.setLiveClock([&] { return live; });
        s.setCallback(Scheduler::IKBD_TX, [&] { ikbd.onTxEmpty(); });
        s.setCallback(Scheduler::IKBD_RX, [&] { ikbd.onRxDeliver(); });
        ikbd.write8(0xFFFC00, 0x96); live = 100; ikbd.write8(0xFFFC02, 0x11);
        checkHex("IKBD : TDRE tombe à l'écriture", ikbd.read8(0xFFFC00) & 0x02, 0x00);
        const int64_t due = s.rawCyclesUntil(Scheduler::IKBD_TX);
        live = 100 + due + 8;                 // CPU en pleine instruction, front passé
        checkHex("IKBD : TDRE remonté au transfert (lecture non dispatchée)",
                 ikbd.read8(0xFFFC00) & 0x02, 0x02);
    }
}

// $FF8920 (octet pair relu à zéro) : tests/dmasound_mmio_state_logic.cpp, appelé par main().

// Pro Sound Designer : le bloc DC du DAC ne doit produire ni échelon au branchement,
// ni échelon au chargement d'un état (portsApply(fromLoad) re-câble le DAC déjà branché).
static void testYmDacContinuity() {
    std::printf("YM2149 + DAC Pro Sound (bloc DC continu au branchement et au chargement)\n");
    constexpr uint32_t kRate = 48000, kFrames = 960;
    constexpr int64_t kFrameCycles = 160256;
    auto make = [](YM2149& p) {
        p.reset();
        p.setCycleClock([] { return int64_t(0); });
        p.setPortBDac(true);                       // R15 = 0 : niveau DAC −0,5 (pleine échelle)
    };
    YM2149 a; make(a);
    std::vector<float> fa(kFrames), fb(kFrames);
    a.synthesizeFrame(fa.data(), kFrames, kRate, kFrameCycles);
    checkBool("branchement R15=0 : 1er échantillon sans échelon", std::fabs(fa[0]) < 0.01f, true);
    auto writeDac = [](YM2149& p, uint8_t level) {
        p.write8(0xff8800, 15);
        p.write8(0xff8802, level);
    };
    writeDac(a, 192);
    a.synthesizeFrame(fa.data(), kFrames, kRate, kFrameCycles);
    // Le passe-haut décroît encore pendant que le prochain octet attend son rejeu.
    writeDac(a, 64);
    std::vector<uint8_t> buf;
    { StateArchive s = StateArchive::saver(buf); a.serialize(s); a.serializePortBDac(s, true); }
    a.synthesizeFrame(fa.data(), kFrames, kRate, kFrameCycles);
    for (bool alreadyPlugged : {false, true}) {
        YM2149 b;
        b.reset();
        b.setCycleClock([] { return int64_t(0); });
        b.setPortBDac(alreadyPlugged);
        { StateArchive l = StateArchive::loader(buf.data(), buf.size()); b.serialize(l);
          b.serializePortBDac(l, true);
          checkBool("état YM avec écriture DAC en attente rechargé", l.ok(), true); }
        b.setPortBDac(true, /*fromLoad=*/true);
        b.synthesizeFrame(fb.data(), kFrames, kRate, kFrameCycles);
        checkBool(alreadyPlugged ? "rechargement DAC : historique du filtre restauré"
                                 : "rechargement DAC : historique et niveau avant écriture restaurés",
                  fa == fb, true);
    }
}

// [B] MC68901 janv. 1984 § 5.1.1 p. 5-1 : une donnée non nulle ne se relit jamais $00,
// et le compte vaut ceil(reste / prescaler) sans troncature intermédiaire.
static void testMfpTimerLiveRead() {
    std::printf("MFP (relecture du compteur vivant d'un délai, échéance après 130 h)\n");
    struct Probe { const char* name; uint32_t data, ctrlReg; uint8_t d, ctrl;
                   Scheduler::Source src; int timer; int64_t cycles; };
    const Probe probes[] = {
        {"Timer A /4 donnée 1",    0xFFFA1F, 0xFFFA19, 1,   0x01, Scheduler::TIMER_A, 0, 4000},
        {"Timer A /4 donnée 10",   0xFFFA1F, 0xFFFA19, 10,  0x01, Scheduler::TIMER_A, 0, 20000},
        {"Timer D /4 donnée 2",    0xFFFA25, 0xFFFA1D, 2,   0x01, Scheduler::TIMER_D, 3, 4000},
        {"Timer C /64 donnée 192", 0xFFFA23, 0xFFFA1D, 192, 0x50, Scheduler::TIMER_C, 2, 200000},
    };
    for (const Probe& p : probes) {
        Scheduler s; int64_t clk = 0; s.setLiveClock([&] { return clk; });
        Mfp m; m.setScheduler(&s);
        s.setCallback(p.src, [&] { m.onTimerExpire(p.timer); });
        m.write8(p.data, p.d);
        m.write8(p.ctrlReg, p.ctrl);
        long zeros = 0, above = 0;
        for (clk = 0; clk < p.cycles; ++clk) {
            if (s.peekNextDue() >= 0 && clk >= s.peekNextDue()) s.runTo(clk);
            const uint8_t v = m.read8(p.data);
            if (v == 0) ++zeros;
            if (v > p.d) ++above;
        }
        char what[96];
        std::snprintf(what, sizeof what, "%s : jamais relu $00", p.name);
        checkInt(what, zeros, 0);
        std::snprintf(what, sizeof what, "%s : jamais au-dessus de la donnée", p.name);
        checkInt(what, above, 0);
    }
    {   // Donnée $00 (256) arrêtée avant le premier décompte : le compteur reste $00.
        Scheduler s; int64_t clk = 1000; s.setLiveClock([&] { return clk; });
        Mfp m; m.setScheduler(&s);
        m.write8(0xFFFA1F, 0x00);
        m.write8(0xFFFA19, 0x07);             // /200
        clk = 1002;
        m.write8(0xFFFA19, 0x00);             // arrêt
        checkHex("Timer A donnée $00 arrêté aussitôt : compteur $00 (256)", m.read8(0xFFFA1F), 0x00);
    }
    // Premier délai d'un timer lancé après une longue durée émulée : k·31333·256 débordait.
    for (double hours : {1.0, 131.0, 1000.0}) {
        Scheduler s; int64_t clk = int64_t(hours * 3600 * 8021248.0);
        s.setLiveClock([&] { return clk; });
        s.runTo(clk);
        Mfp m; m.setScheduler(&s);
        m.write8(0xFFFA23, 192);
        m.write8(0xFFFA1D, 0x50);             // Timer C /64 : 40106,24 cycles CPU
        const int64_t rem = s.rawCyclesUntil(Scheduler::TIMER_C);
        char what[96];
        std::snprintf(what, sizeof what, "Timer C lancé à %.0f h : 1re échéance dans [40106, 40110]", hours);
        checkBool(what, rem >= 40106 && rem <= 40110, true);
    }
}

// [D] stBlitter.sv:115,132,616 @ a00deb5b : compteurs d'adresse [23:1], rebouclage 16 Mo.
static void testBlitterAddressWrap() {
    std::printf("Blitter (compteurs d'adresse 24 bits, rebouclage relu)\n");
    auto rd16 = [](BlitRig& r, uint32_t off) {
        return unsigned(r.blit.read8(BLT + off) << 8 | r.blit.read8(BLT + off + 1));
    };
    {   // Destination qui franchit $FFFFFE vers le haut.
        BlitRig r;
        r.blit.write16(BLT + 0x20, 2);  r.blit.write16(BLT + 0x22, 2);
        r.blit.write32(BLT + 0x24, SRC);
        r.blit.write16(BLT + 0x28, 0xFFFF); r.blit.write16(BLT + 0x2A, 0xFFFF);
        r.blit.write16(BLT + 0x2C, 0xFFFF);
        r.blit.write16(BLT + 0x2E, 2);  r.blit.write16(BLT + 0x30, 2);
        r.blit.write32(BLT + 0x32, 0xFFFFFC);
        r.blit.write16(BLT + 0x36, 2);  r.blit.write16(BLT + 0x38, 1);
        r.blit.write8 (BLT + 0x3A, 2);  r.blit.write8 (BLT + 0x3B, 3);
        r.blit.write16(BLT + 0x3C, 0xC000);
        r.sched.runTo(r.sched.nextDue());
        checkBool("dst montante : blit achevé", r.blit.busy(), false);
        checkHex("dst montante : $FF8A32 relu", rd16(r, 0x32), 0x0000);
        checkHex("dst montante : $FF8A34 relu", rd16(r, 0x34), 0x0000);
    }
    {   // Source qui passe sous 0.
        BlitRig r;
        r.blit.write16(BLT + 0x20, 0xFFFE); r.blit.write16(BLT + 0x22, 0xFFFE);
        r.blit.write32(BLT + 0x24, 0x000002);
        r.blit.write16(BLT + 0x28, 0xFFFF); r.blit.write16(BLT + 0x2A, 0xFFFF);
        r.blit.write16(BLT + 0x2C, 0xFFFF);
        r.blit.write16(BLT + 0x2E, 2);  r.blit.write16(BLT + 0x30, 2);
        r.blit.write32(BLT + 0x32, DST);
        r.blit.write16(BLT + 0x36, 2);  r.blit.write16(BLT + 0x38, 1);
        r.blit.write8 (BLT + 0x3A, 2);  r.blit.write8 (BLT + 0x3B, 3);
        r.blit.write16(BLT + 0x3C, 0xC000);
        r.sched.runTo(r.sched.nextDue());
        checkBool("src descendante : blit achevé", r.blit.busy(), false);
        checkHex("src descendante : $FF8A24 relu", rd16(r, 0x24), 0x00FF);
        checkHex("src descendante : $FF8A26 relu", rd16(r, 0x26), 0xFFFE);
    }
}

static void testDebuggerSymbols() {
    namespace fs = std::filesystem;
    fs::path dir;
    bool created = false;
    for (int n = 0; n < 1000 && !created; ++n) {
        dir = neost::testtmp::root() / ("neost-symbols-" + std::to_string(n));
        std::error_code ec;
        created = fs::create_directory(dir, ec);
        if (ec) break;
    }
    checkBool("symboles : répertoire temporaire", created, true);
    if (!created) return;
    const fs::path path = dir / "symbols";
    SymbolTable table;
    constexpr uint32_t ttMask = 0xFFFFFFFFu, ttBank = 0x01000000, programBase = ttBank + 0x1000;
    uint32_t addr = 0, off = 0;
    {
        std::ofstream f(path);
        f << "00000008 T low\n0x01000008 T high\n"
             "100000001 T overflow\nfile.o: T archive\n";
    }
    checkBool("nm TT : chargement", table.load(path.string(), 0, ttMask), true);
    checkInt("nm : seules les adresses hex entières comptent", table.count(), 2);
    checkBool("nm TT : adresse 32 bits", table.lookup("HIGH", addr) && addr == ttBank + 8, true);
    checkStr("nm TT : étiquette en ST-RAM", table.nameFor(8), "low");
    checkStr("nm TT : étiquette en TT-RAM", table.nameFor(ttBank + 12, &off), "high");
    checkHex("nm TT : décalage dans le symbole", off, 4);
    checkBool("nm ST : alias du bus à 24 bits", table.load(path.string()) &&
              table.lookup("HIGH", addr) && addr == 8, true);

    {
        std::ofstream(path, std::ios::binary) << "\xEF\xBB\xBF" "000008 T entry\n000010 T next\n";
        checkBool("nm : le BOM UTF-8 n'efface pas le premier symbole",
                  table.load(path.string()) && table.lookup("entry", addr) && addr == 8, true);
        std::ofstream(path) << "000008 T entry # point d'entrée\n000010 T next ; autre commentaire\n";
        checkBool("nm : les commentaires en fin de ligne ne remplacent pas le nom",
                  table.load(path.string()) && table.lookup("entry", addr) && table.lookup("next", addr), true);
        std::ofstream(path) << "000008 T entry\n000010 T next\n000008 T alias\n";
        checkBool("nm : premier nom déclaré pour les alias à la même adresse",
                  table.load(path.string()) && table.nameFor(8) == "entry" && table.nameFor(10) == "entry"
                      && table.lookup("alias", addr) && addr == 8, true);
    }

    // Exécutable de 8 octets de TEXT et 4 de DATA, suivi de 6 entrées DRI/GST.
    // La première version reproduit les offsets de vlink, la seconde -tos-textbased.
    auto writePrg = [&](bool textBased, bool incompleteName) {
        std::vector<uint8_t> bytes(28 + 8 + 4, 0);
        bytes[0] = 0x60; bytes[1] = 0x1a;
        bytes[5] = 8; bytes[9] = 4; bytes[13] = 8;
        auto entry = [&](const char* name, uint16_t type, uint32_t value) {
            const size_t pos = bytes.size();
            bytes.resize(pos + 14);
            std::memcpy(bytes.data() + pos, name, std::strlen(name));
            bytes[pos + 8] = uint8_t(type >> 8);
            bytes[pos + 9] = uint8_t(type);
            for (int i = 0; i < 4; ++i)
                bytes[pos + 10 + i] = uint8_t(value >> (24 - 8 * i));
        };
        entry("buffer", 0x8400, textBased ? 10 : 2);
        entry("workarea", 0x8100, textBased ? 16 : 4);
        entry("constant", 0xC000, 0xF00D);
        entry("reg", 0x9000, 3);
        entry("function", 0x8248, 0);
        if (!incompleteName) {
            bytes.resize(bytes.size() + 14);
            std::memcpy(bytes.data() + bytes.size() - 14, "_entry", 6);
        }
        bytes[17] = uint8_t(bytes.size() - (28 + 8 + 4));
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    };
    for (bool textBased : {false, true}) {
        writePrg(textBased, false);
        checkBool("DRI TT : chargement", table.load(path.string(), programBase, ttMask), true);
        checkBool("DRI : DATA", table.lookup("buffer", addr) && addr == programBase + 10, true);
        checkBool("DRI : BSS", table.lookup("workarea", addr) && addr == programBase + 16, true);
        checkBool("DRI : symbole absolu", table.lookup("constant", addr) && addr == 0xF00D, true);
        checkBool("DRI : registre ignoré", table.lookup("reg", addr), false);
        checkStr("GST : nom long au début de TEXT", table.nameFor(programBase), "function_entry");
    }
    writePrg(false, true);
    checkBool("GST : continuation manquante", table.load(path.string()), false);
    checkStr("GST : échec conserve la table TT", table.nameFor(programBase), "function_entry");
    fs::remove(path);
    fs::remove(dir);
}


// Falcon à 68040 générique (expérimental) : grammaire, garde de Machine, plan de 32 bits.
// [interne] grammaire et garde ; plan mémoire : [D] Hatari src/cpu/memory.c:1743-1770 et
// 1833-1851 @ 36a8acf0 (TT-RAM en $01000000, image $FFxxxxxx, trou en erreur de bus).
static void testFalcon040Profile() {
    using namespace neost::appconfig;
    FalconCpu c = FalconCpu::Mc68030;
    checkBool("falcon_cpu : 68040 reconnu", parseFalconCpu("68040", c) && c == FalconCpu::Mc68040, true);
    checkBool("falcon_cpu : 68lc040 reconnu", parseFalconCpu("68lc040", c) && c == FalconCpu::Mc68LC040, true);
    checkBool("falcon_cpu : 68060 refusé", parseFalconCpu("68060", c), false);
    for (const char* v : { "68030", "68040", "68lc040" }) {
        Config cfg;
        cfg.falconCpu = v; cfg.falconCpuMhz = 32;
        std::ostringstream out;
        writeConfigKeys(out, cfg, true);
        std::istringstream saved(out.str());
        Config back;
        std::string line;
        while (std::getline(saved, line)) parseConfigLine(back, line);
        char what[64];
        std::snprintf(what, sizeof what, "cfg : falcon_cpu=%s relu, 32 MHz", v);
        checkBool(what, back.falconCpu == v && back.falconCpuMhz == 32, true);
    }
    {
        Config odd;
        parseConfigLine(odd, "falcon_cpu=68060");
        checkStr("cfg : falcon_cpu=68060 refusé → 68030", odd.falconCpu, "68030");
    }
    Machine st(1u << 20, CpuCore::Moira, MachineType::St);
    checkBool("68040 refusé hors Falcon", st.setFalconCpu(FalconCpu::Mc68040), false);
    checkBool("RAM rapide refusée au Falcon à 68030",
              [] { Machine f(4u << 20, CpuCore::Moira, MachineType::Falcon);
                   return f.setTtRamSize(16u << 20); }(), false);
    Machine f(4u << 20, CpuCore::Moira, MachineType::Falcon);
    Config dfb;
    parseConfigLine(dfb, "falcon_cpu=dfb1");
    parseConfigLine(dfb, "falcon_cpu_mhz=50");
    std::ostringstream savedDfb;
    writeConfigKeys(savedDfb, dfb, true);
    checkBool("Configuration DFB1 persistée", savedDfb.str().find("falcon_cpu=dfb1\nfalcon_cpu_mhz=50") != std::string::npos, true);
    checkBool("DFB1 décodée et installée à 50 MHz", parseFalconCpu("dfb1", c) && f.setFalconCpu(c, 50)
              && !f.cpu.is040() && f.cpu.falconCpuMhz() == 50 && f.bus.ttRam.size() == (64u << 20), true);
    checkBool("DFB1 : les barrettes de 16 Mio sont refusées", f.setTtRamSize(16u << 20), false);
    checkBool("DFB1 : bord supérieur des 64 Mio", !f.bus.busFault(0x04ffffffu) && f.bus.busFault(0x05000000u), true);
    f.bus.write32(0x01ffa204u, 0xabcdef98);
    checkHex("DFB1 : l'Alt-RAM ne replie pas le port hôte DSP", f.bus.read32(0x01ffa204u), 0xabcdef98);
    checkHex("DFB1 : A31..28 hors décodage de la SDRAM", f.bus.read32(0x11ffa204u), 0xabcdef98);
    checkBool("DFB1 : la copie $FF du registre reste sur la carte mère",
              f.bus.busFault(0xfff1dfb0u), true);
    checkHex("DFB1 : version du CPLD sur D7..0", f.bus.read16(0xf1dfb0) & 255, 1);
    f.bus.write16(0xf1dfb2, 0x1234);
    checkHex("DFB1 : registre de contrôle", f.bus.read16(0xf1dfb2) & 255, 0x34);
    checkBool("Falcon : 68040 accepté", f.setFalconCpu(FalconCpu::Mc68040), true);
    checkBool("Falcon à 68040 : RAM rapide de 16 Mio", f.setTtRamSize(16u << 20), true);
    checkHex("Falcon à 68040 : masque de 32 bits", f.bus.addressMask(), 0xFFFFFFFFu);
    checkHex("Falcon à 68040 : image $FF001000", f.bus.normalizeAddress(0xFF001000u), 0x1000u);
    checkHex("Falcon à 68040 : $01000000 inchangé", f.bus.normalizeAddress(0x01000000u), 0x01000000u);
    checkBool("Falcon à 68040 : RAM rapide sans faute", f.bus.busFault(0x01FFFFFCu), false);
    checkBool("Falcon à 68040 : fin de RAM rapide en faute", f.bus.busFault(0x02000000u), true);
    checkBool("Falcon à 68040 : trou de 32 bits en faute", f.bus.busFault(0x40000000u), true);
    f.bus.write32(0x01000010u, 0x12345678u);
    checkHex("Falcon à 68040 : RAM rapide relue", f.bus.read32(0x01000010u), 0x12345678u);
    checkBool("retour au 68030", f.setFalconCpu(FalconCpu::Mc68030), true);
    checkHex("Falcon à 68030 : masque de 24 bits", f.bus.addressMask(), 0x00FFFFFFu);
    checkBool("Falcon à 68030 : RAM rapide retirée", f.bus.ttRam.empty(), true);

    f.setFalconCpu(FalconCpu::Mc68LC040, 32);
    f.setTtRamSize(4u << 20);
    f.bus.write32(0x01000010u, 0x12345678u);
    f.reset();
    checkHex("Falcon à 68040 : reset chaud conserve la RAM rapide", f.bus.read32(0x01000010u), 0x12345678u);
    f.hardReset();
    checkHex("Falcon à 68040 : reset froid efface la RAM rapide", f.bus.read32(0x01000010u), 0);
    f.bus.write32(0x01000010u, 0x12345678u);
    f.reconfigure(1u << 20, CpuCore::Moira, MachineType::Falcon);
    checkBool("Falcon à 68040 : reconfiguration conserve le processeur et la taille de RAM rapide",
              f.cpu.falconCpu() == FalconCpu::Mc68LC040 && f.cpu.falconCpuMhz() == 32
                  && f.bus.ttRam.size() == (4u << 20), true);
    checkHex("Falcon à 68040 : reconfiguration efface la RAM rapide", f.bus.read32(0x01000010u), 0);
    f.setTtRamSize(4u << 20);
    f.reconfigure(2u << 20, CpuCore::Moira, MachineType::Tt);
    checkBool("La RAM rapide du Falcon ne devient pas de la TT-RAM", f.bus.ttRam.empty(), true);
    f.reconfigure(4u << 20, CpuCore::Moira, MachineType::Falcon);
    f.reset();
    checkBool("Retour au Falcon : 68030 par défaut", f.cpu.falconCpu() == FalconCpu::Mc68030 && !f.cpu.is040(), true);
    checkHex("Retour au Falcon : masque de 24 bits", f.bus.addressMask(), 0x00FFFFFFu);
}

int main() {
    testDebuggerSymbols();
    testFalcon040Profile();
    testCrc32Paths();
    testCompDisks();
    testDongleTable();
    testCartridgeKey();
    testPortDevices();
    testYmFixedVolume();
    testYmStReplay();
    testYmFrameClock();
    testYmEnvelopeShapes();
    testYmEnvelopeRestartEdge();
    testYmAudioBlocks();
    testYmEventDomain();
    testMidiTdre();
    testMidiInJitter();
    testGmSynth();
    testMidiHomonymes();
    testMidiZones();
    testMidiTimecode();
    testIkbdTdre();
    testIkbdProtocol();
    testRtcSecond();
    testBlitterTruthTable();
    testDmaSoundTruthTable();
    testAciaResetHoldsTx();
    testYmDacContinuity();
    testMfpTimerLiveRead();
    testBlitterAddressWrap();
    testFdcTruthTable();
    if (testSccBrg()) ++g_ok; else ++g_fail;
    if (testSccSerial()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpTx()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpClock()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiBreak()) g_fail += failures; else ++g_ok;
    if (testSccRts()) ++g_ok; else ++g_fail;
    if (testSccSync()) ++g_ok; else ++g_fail;
    if (const int failures = testIkbdMouseMonitor()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpRxFormat()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiTxFormat()) g_fail += failures; else ++g_ok;
    if (testSccTxFormat()) ++g_ok; else ++g_fail;
    if (testSccTxEnable()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpRxEnable()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdPause()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpUsartControl()) g_fail += failures; else ++g_ok;
    if (testSccBreak()) ++g_ok; else ++g_fail;
    if (const int failures = testIkbdOutputCapacity()) g_fail += failures; else ++g_ok;
    if (testSccClock()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpTurnaround()) g_fail += failures; else ++g_ok;
    if (testSccBrgClock()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpUnderrun()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcForceInterrupt()) g_fail += failures; else ++g_ok;
    if (testSccZeroCount()) ++g_ok; else ++g_fail;
    if (testSccRxParity()) ++g_ok; else ++g_fail;
    if (const int failures = testRtcBank()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtRtc()) g_fail += failures; else ++g_ok;
    if (const int failures = testFalconNvram()) g_fail += failures; else ++g_ok;
    if (const int failures = testDsp56001()) g_fail += failures; else ++g_ok;
    if (const int failures = testCrossbar()) g_fail += failures; else ++g_ok;
    if (const int failures = testVidel()) g_fail += failures; else ++g_ok;
    if (const int failures = testFalconIde()) g_fail += failures; else ++g_ok;
    if (const int failures = testFalconScsi()) g_fail += failures; else ++g_ok;
    if (const int failures = testCdRom()) g_fail += failures; else ++g_ok;
    if (const int failures = testEscpPrinter()) g_fail += failures; else ++g_ok;
    if (const int failures = testRtcTimer()) g_fail += failures; else ++g_ok;
    if (const int failures = testRtcLongElapsed()) g_fail += failures; else ++g_ok;
    if (const int failures = testRtcElapsedDifferential()) g_fail += failures; else ++g_ok;
    if (const int failures = testRtcLongPhase()) g_fail += failures; else ++g_ok;
    if (testSccChannelReset()) ++g_ok; else ++g_fail;
    if (testSccMieIus()) ++g_ok; else ++g_fail;
    if (testSccAckPriority()) ++g_ok; else ++g_fail;
    if (testSccRxStop()) ++g_ok; else ++g_fail;
    if (testSccEchoTxClock()) ++g_ok; else ++g_fail;
    if (testSccEchoBrgConfig()) ++g_ok; else ++g_fail;
    if (testSccEchoBrgControl()) ++g_ok; else ++g_fail;
    if (const int failures = testBusMmioMirror()) g_fail += failures; else ++g_ok;
    if (const int failures = testNatFeats()) g_fail += failures; else ++g_ok;
    if (const int failures = testNfVdi()) g_fail += failures; else ++g_ok;
    if (const int failures = testNfHostFs()) g_fail += failures; else ++g_ok;
    if (const int failures = testNova()) g_fail += failures; else ++g_ok;
    if (const int failures = testAciaOddByte()) g_fail += failures; else ++g_ok;
    if (const int failures = testBlitterResetRetention()) g_fail += failures; else ++g_ok;
    if (testSccExtendedRead()) ++g_ok; else ++g_fail;
    if (const int failures = testAcsiWriteDestination()) g_fail += failures; else ++g_ok;
    if (const int failures = testAcsiLargeBounds()) g_fail += failures; else ++g_ok;
    if (testSccRxErrorIrq()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpGpipComposite()) g_fail += failures; else ++g_ok;
    if (const int failures = testAcsiCapacityLimit()) g_fail += failures; else ++g_ok;
    if (testSccRxErrorMode()) ++g_ok; else ++g_fail;
    if (const int failures = testStxDeletedTrack()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxSectorRewrite()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxDataCrcWrite()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxSectorDam()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxRawTrackOverlay()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxRawTrackWrap()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxReadAddressCrc()) g_fail += failures; else ++g_ok;
    if (const int failures = testIpfImage()) g_fail += failures; else ++g_ok;
    if (const int failures = testScpImage()) g_fail += failures; else ++g_ok;
    if (const int failures = testSpectrum512()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdAciaInit()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdAciaReset()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdSciReset()) g_fail += failures; else ++g_ok;
    if (testSccFirstErrorReset()) ++g_ok; else ++g_fail;
    if (const int failures = testDmaSoundMicrowireByte()) g_fail += failures; else ++g_ok;
    if (const int failures = testDmaSoundMicrowireTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testRtcWriteOnly()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiIrqTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdIrqTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosSnapshot()) g_fail += failures; else ++g_ok;
    if (const int failures = testDesktopMouse()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpVectorRegister()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcTrackIdLocation()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcWrittenMarks()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpInternalLoopback()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcSectorSizeSwitch()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpRxOverrun()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpRxIrqTiming()) g_fail += failures; else ++g_ok;
    if (testSccExtStatus()) ++g_ok; else ++g_fail;
    if (const int failures = testMidiTxControl()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiTxReclock()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdTxControl()) g_fail += failures; else ++g_ok;
    if (testSccBreakStatus()) ++g_ok; else ++g_fail;
    if (const int failures = testMidiTxPhase()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdTxPhase()) g_fail += failures; else ++g_ok;
    if (testSccStatusModes()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpBreak()) g_fail += failures; else ++g_ok;
    if (const int failures = testMediaState()) g_fail += failures; else ++g_ok;
    if (const int failures = testMachineReconstruct()) g_fail += failures; else ++g_ok;
    if (const int failures = testLogSink()) g_fail += failures; else ++g_ok;
    if (const int failures = testAvTracker()) g_fail += failures; else ++g_ok;
    if (const int failures = testLibretroInputEdgeCases()) g_fail += failures; else ++g_ok;
    if (const int failures = testLibretroCheatsAndKeyboard()) g_fail += failures; else ++g_ok;
    if (testSccAutoEcho()) ++g_ok; else ++g_fail;
    if (const int failures = testStxWrittenTrack()) g_fail += failures; else ++g_ok;
    if (const int failures = testStxAbsentTrack()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpAsyncBreak()) g_fail += failures; else ++g_ok;
    if (testSccEchoReceive()) ++g_ok; else ++g_fail;
    if (testTtSdlc()) ++g_ok; else ++g_fail;
    if (const int failures = testAcsiTransfer()) g_fail += failures; else ++g_ok;
    if (testSccLocalLoopback()) ++g_ok; else ++g_fail;
    if (const int failures = testMfpGpipLines()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcMediaChange()) g_fail += failures; else ++g_ok;
    if (testSccEomReset()) ++g_ok; else ++g_fail;
    if (const int failures = testCpuStopIrq()) g_fail += failures; else ++g_ok;
    if (const int failures = testMegaStePal()) g_fail += failures; else ++g_ok;
    if (const int failures = testYmMovemWait()) g_fail += failures; else ++g_ok;
    if (const int failures = testEnvLookup()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpWait()) g_fail += failures; else ++g_ok;
    if (const int failures = testAciaVpaWait()) g_fail += failures; else ++g_ok;
    if (const int failures = testMachineTimerBAer()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpMmioDecode()) g_fail += failures; else ++g_ok;
    if (testPsgOddWrite()) ++g_ok; else ++g_fail;
    if (const int failures = testDmaSoundMmioState()) g_fail += failures; else ++g_ok;
    if (testPsgReset()) ++g_ok; else ++g_fail;
    if (testYmC10Noise()) ++g_ok; else ++g_fail;
    if (const int failures = testBlitterRmw()) g_fail += failures; else ++g_ok;
    if (const int failures = testDioSte()) g_fail += failures; else ++g_ok;
    if (const int failures = testBlitterShareGap()) g_fail += failures; else ++g_ok;
    if (const int failures = testSteCmapSlot()) g_fail += failures; else ++g_ok;
    if (const int failures = testMachineFdcMediaVbl()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosDriveMapping()) g_fail += failures; else ++g_ok;
    if (const int failures = testAcsiPartitions()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosDirectoryEntries()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosDtaReuse()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosProcess()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpUnderrunClear()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpStateForgery()) g_fail += failures; else ++g_ok;
    if (const int failures = testStateRefusal()) g_fail += failures; else ++g_ok;
    if (const int failures = testStateLost()) g_fail += failures; else ++g_ok;
    if (const int failures = testCpuGlue()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcLiveMedia()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosContent()) g_fail += failures; else ++g_ok;
    if (const int failures = testGemdosNames()) g_fail += failures; else ++g_ok;
    if (const int failures = testMediaWriteback()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtScsiOverlay()) g_fail += failures; else ++g_ok;
    if (const int failures = testArchiveTotal()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcMountGuards()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiRxPhase()) g_fail += failures; else ++g_ok;
    if (testSccAutoEnables()) ++g_ok; else ++g_fail;
    if (const int failures = testMachineMfpTx()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpPulse()) g_fail += failures; else ++g_ok;
    if (const int failures = testMidiRx()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpRxTiming()) g_fail += failures; else ++g_ok;
    if (testSccAsync()) ++g_ok; else ++g_fail;
    if (const int failures = testMidiSerial()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdAciaFormat()) g_fail += failures; else ++g_ok;
    if (const int failures = testMachineMidi()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpSerial()) g_fail += failures; else ++g_ok;
    if (testSccRxFifo()) ++g_ok; else ++g_fail;
    if (const int failures = testIkbdCpuSerial()) g_fail += failures; else ++g_ok;
    if (const int failures = testAcsiIrqTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testMachineScc()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcRegisters()) g_fail += failures; else ++g_ok;
    if (const int failures = testMmuMapping()) g_fail += failures; else ++g_ok;
    if (const int failures = testHeatMap()) g_fail += failures; else ++g_ok;
    if (const int failures = testHeatMapView()) g_fail += failures; else ++g_ok;
    if (const int failures = testPaintImage()) g_fail += failures; else ++g_ok;
    if (const int failures = testPaintModel()) g_fail += failures; else ++g_ok;
    if (const int failures = testWatchRanges()) g_fail += failures; else ++g_ok;
    if (const int failures = testDisasmNav()) g_fail += failures; else ++g_ok;
    if (const int failures = testDebuggerLogic()) g_fail += failures; else ++g_ok;
    if (const int failures = testBreakList()) g_fail += failures; else ++g_ok;
    if (const int failures = testDebugLaunch()) g_fail += failures; else ++g_ok;
    if (const int failures = testBeamInspect()) g_fail += failures; else ++g_ok;
    if (const int failures = testDebuggerTools()) g_fail += failures; else ++g_ok;
    if (const int failures = testOperandFlow()) g_fail += failures; else ++g_ok;
    if (const int failures = testPng()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcSelection()) g_fail += failures; else ++g_ok;
    if (const int failures = testMmioFidelity()) g_fail += failures; else ++g_ok;
    if (const int failures = testShifterPixels()) g_fail += failures; else ++g_ok;
    if (const int failures = testHd6301()) g_fail += failures; else ++g_ok;
    if (const int failures = testMediaUi()) g_fail += failures; else ++g_ok;
    if (const int failures = testLevels()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdResponses()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdKeycode()) g_fail += failures; else ++g_ok;
    if (const int failures = testExternalSync()) g_fail += failures; else ++g_ok;
    if (const int failures = testTosLanguage()) g_fail += failures; else ++g_ok;
    if (const int failures = testStKeyboardLayout()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdSciFraming()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpBreakRx()) g_fail += failures; else ++g_ok;
    if (const int failures = testFdcTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdMonitor()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdMonitorMachine()) g_fail += failures; else ++g_ok;
    if (const int failures = testDmaSoundMono()) g_fail += failures; else ++g_ok;
    if (const int failures = testSccStatePulse()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtSccClock()) g_fail += failures; else ++g_ok;
    if (const int failures = testSccTxIpEdge()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtAudioLevel()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtDmaSoundClock()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtCiin()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtCback()) g_fail += failures; else ++g_ok;
    if (const int failures = testBus030Cycles()) g_fail += failures; else ++g_ok;
    if (const int failures = testFpuTiming()) g_fail += failures; else ++g_ok;
    if (const int failures = testFastRamFastPath()) g_fail += failures; else ++g_ok;
    if (const int failures = testFalconBlitterCpu030()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtScsiDmac()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtRingIndicator()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtScsiTarget()) g_fail += failures; else ++g_ok;
    if (const int failures = testSccBoardLines()) g_fail += failures; else ++g_ok;
    if (const int failures = testNcr5380Registers()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtFpuModel()) g_fail += failures; else ++g_ok;
    if (const int failures = testTtMmu030()) g_fail += failures; else ++g_ok;
    if (const int failures = testBlitterResetInstruction()) g_fail += failures; else ++g_ok;
    if (const int failures = testFpuUnnormal()) g_fail += failures; else ++g_ok;
    if (const int failures = testBoardWiring()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdClockRate()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdResetWindow()) g_fail += failures; else ++g_ok;
    if (const int failures = testMfpModeChange()) g_fail += failures; else ++g_ok;
    if (const int failures = testDmaSoundStateBounds()) g_fail += failures; else ++g_ok;
    if (const int failures = testShifterStateGeometry()) g_fail += failures; else ++g_ok;
    if (const int failures = testHostFrontend()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdAutoSend()) g_fail += failures; else ++g_ok;
    if (const int failures = testTouchHold()) g_fail += failures; else ++g_ok;
    if (const int failures = testIkbdHeld()) g_fail += failures; else ++g_ok;
    testFramingLatch();
    testLineStretch();
    testPacing();
    testNavRepeat();
    testMmioTable();
    testTwoCpus();
    testDataCycle030();
    testDataCycleNested030();
    testCoreChecksumWitness();
    testJoyScript();
    testWindowsPaths();
    testPosixPaths();
    testHostPathEdgeCases();
    testNativeDefaults();
    testPrecomposeUtf8();
    testMouseScale();
    testMissingHwHint();
    testTosImageLoad();
    testPrinterCapture();
    testTosChoice();
    testMachinePresets();
    testFloppyCatalog();
    testArchives();
    testArchiveDisks();
    testAudioRefill();
    testConfigParser();
    testInterfaceZoom();
    testStKeysHeld();
    testStKeysCountries();
    testRamDisplay();
    testBitmapView();
    testConfigPath();
    testConfigWriteCreatesDir();
    testWorkstationStarter();
    testRomProbe();
    testAndroidRoms();
    testFixBools();
    testChannelMask();
    std::printf("[selftest-logic] %d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
