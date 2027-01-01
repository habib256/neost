# DEV.md — Guide développeur NeoST

(c) 2026 VERHILLE Arnaud. Référence technique : architecture, débogage, pièges matériels.
Orientation et méthode de travail → [`CLAUDE.md`](CLAUDE.md). État → [`CHANGELOG.md`](CHANGELOG.md) / [`TODO.md`](TODO.md).

La [station de travail](docs/WORKSTATION.md) regroupe les options NatFeats et les bancs invités.
La [Nova VME](docs/NOVA.md) se branche directement sur le bus du TT ou du Mega STE.

**Ce que contient ce document, et quand l'ouvrir** — viser la section par `grep -n '^## ' DEV.md`,
puis la sous-section par `grep -n '^###' DEV.md` :

- **Architecture**, **Le Bus**, **Le CPU**, **Chaîne d'interruption**, **Ajouter / modifier un
  composant** : avant de toucher au cœur ou d'y brancher une puce.
- **Garde-fous (à ne pas faire)** : règles permanentes de conduite d'un chantier.
- **Modèle d'horloge** : `runFrame`, quartz, wakestate, phase du MFP, trame garée par un blit HOG.
- **Mode kiosk** : invariants de la borne avant de modifier `gui/App*` ou `KioskMenu`.
- **Builds spécialisés**, **Bisect** : WebAssembly (construire, JSPI, banc navigateur, IDBFS),
  Windows, paquets ; bisect à travers `tt-falcon`.
- **Débogage headless** : options de `neost-headless`, selftest, fuzz, dumps son, sondes
  `NEOST_*`, pilotage daté, recettes (cartouches de diagnostic, `trace_diff`, oracles Hatari).
- **Débogueur du bureau**, **Carte de chaleur**, **Éditeur de dessin** : outils du GUI, leurs
  invariants et leurs bancs.
- **Référence d’implémentation**, **Disque dur GEMDOS**, **Pièges matériels** : rapport à Hatari,
  mécanisme de `GemdosHd`, pièges par modèle à relire avant de conclure à un bogue.
- **Tester sans interrompre le bureau**, **Campagnes locales ST et STE** : bancs sans fenêtre,
  campagnes de disquettes contre Hatari.

## Architecture

Deux idées structurantes : **le `Bus` *est* le plan mémoire** (il ne fait que router
read8/write8 vers les composants), et **le cœur ne dépend pas du GUI**.

- **`neost_core`** (lib statique, aucune dépendance GUI) = la carte mère : `Bus`, `Cpu68k`
  (wrapper Moira), `Shifter`, `Mfp`, `Ikbd`, `MidiAcia`, `Fdc`/`StxImage`, `Acsi`, `Scc`,
  `YM2149`, `DmaSound`/`AudioMix`, `Blitter`, `Rtc`, `Fpu`, `GemdosHd`, `VideoGlue`/`MmuGlue`, plus
  `Machine`, `Scheduler`, `Tracer`/`Symbols`, `Framing`, `MediaScan`, `HostPath`/`ConfigPath` et
  `AppConfig` (le format `neost.cfg` est du parsing pur, donc côté cœur).
- **`neost_net`** (lib statique, HORS cœur) = la couche réseau hôte : sockets et
  threads y vivent (`NatBackend` toujours ; `Socket`, `HayesModem`, `MidiRing`
  sous `NEOST_WITH_NET`).
- **`Machine`** assemble les composants, les branche au `Bus`, encapsule `runFrame()`.
- **`neost`** (GUI), **`neost-headless`**, **`neost-web`**, le cœur libretro et l'APK Android
  partagent `Machine`. Le GUI ajoute GLFW/OpenGL/ImGui/miniaudio et cale la cadence sur la durée
  réelle de la trame émulée (50/60/71 Hz, `core/Pacing.hpp`).

```
src/
  main.cpp                  Point d'entrée, 28 lignes : appInit → appLoop → appShutdown.
  core/
    Bus.{hpp,cpp}           Memory map + dispatch MMIO + bus errors (busFault/buildIoFault).
    Cpu68k.{hpp,cpp}        Wrapper Moira (cycle-exact) : accès mémoire, int-ack vectorisé,
                            hook d'instruction (traceur), reset/IPL.
    Shifter.{hpp,cpp}       Registres vidéo, palette, décodage planaire → buffer ARGB.
    VideoGlue.hpp           LE GLUE vidéo : masques de bordure, table de timings par
                            machine, wakeup state (port de Hatari video.c).
    VideoGlue.cpp           Sa MACHINE À ÉTATS : DE/HBL, retraits de bordure, Timer B.
    VideoCounter.cpp        Compteur vidéo ($FF8205/07/09), avance du faisceau, restart.
    ShifterPixels.hpp       Le Shifter au pas de 32 MHz : mots reçus → indices de couleur.
    ShifterMixed.cpp        Trames truquées du ST et du STE rendues par ShifterPixels.
    ShifterInternal.hpp     Outillage commun aux trois unités ci-dessus (non public).
    MmuGlue.hpp             Le MMU + la « colle système » ($FF8001). ⚠ CE N'EST PAS le
                            GLUE vidéo (VideoGlue).
    YM2149.{hpp,cpp}        PSG : registres + synthèse 3 voies + bruit + enveloppe.
    DmaSound.{hpp,cpp}      Son DMA STE + Microwire/LMC1992.
    Blitter.{hpp,cpp}       Blitter ST : données + partage de bus hog ET non-hog (64/64).
    AudioMix.{hpp,cpp}      Chaîne de mixage d'UNE trame (YM horodaté + DMA STE + LMC1992),
                            partagée par les frontends (une seule copie : ne pas la
                            redoubler dans un frontend).
    Framing.{hpp,cpp}       Région de CONTENU de la trame (zoom adaptatif) : une seule
                            règle pour le kiosk, la fenêtre bureau et le plein écran WASM.
    BitmapView.{hpp,cpp}    Mémoire lue en plans ST (1/2/4) → ARGB, pour l'explorateur de
                            bitmaps du débogueur ; testé dans neost-selftest.
    PaintModel.{hpp,cpp}    Éditeur de dessin : pixels posés en plans entrelacés, outils,
                            traits (adresse, avant, après), annuler et rétablir sans écraser
                            ce que la machine a changé ; BusMemory = Bus::peekMapped8 et
                            Bus::pokeRam8 (RAM seule), caches vidés une fois par lot.
    Machine.{hpp,cpp}       Assemble tout + runFrame() événementiel.
    Scheduler.hpp           Ordonnanceur d'événements datés (cycles).
    Tracer.{hpp,cpp}        Trace d'instructions/IRQ.  Symbols.{hpp,cpp} : .sym / TOS $601A / ELF.
    ElfDebug.{hpp,cpp}      ELF 68000 : .symtab et lignes DWARF (.debug_line), pour Symbols.
    DebugExpr.{hpp,cpp}     Expressions du débogueur : registres, symboles, [lecture], + et -.
    M68kAsm.{hpp,cpp}       Assembleur d'une ligne 68000 (« Assemble here... »).
    Profiler.{hpp,cpp}      Profileur : cycles et exécutions par adresse (observation, hors état).
    StepBack.{hpp,cpp}      « Step Back » : ancrages aux sorties de pause, rejeu pas à pas.
    StateArchive.hpp        Sérialisation des save-states.  MachineType.hpp : profils ST→Falcon.
    Videl / Crossbar        Falcon030 : vidéo VIDEL, matrice audio (docs/FALCON_BRINGUP.md).
  io/
    Mfp.{hpp,cpp}           MC68901 : IRQ vectorisées, timers A-D, GPIP, USART.
    Ikbd.{hpp,cpp}          ACIA 6850 clavier + commandes/souris/joystick IKBD.
    IkbdMcu.cpp             Vrai processeur du clavier : ROM du HD6301 sur la matrice, la souris et l'ACIA.
    Hd6301.{hpp,cpp}        Cœur HD6301 : instructions, minuterie, SCI, ports.
    MidiAcia.{hpp,cpp}      2e ACIA 6850 (MIDI).
    Fdc.{hpp,cpp}           WD1772 + DMA disquette + routage ACSI.
    StxImage.{hpp,cpp}      Images Pasti .stx (jeux protégés).
    IpfImage.{hpp,cpp}      Images IPF SPS/CAPS → flux de cellules → modèle STX (décodeur libre, MAME BSD-3).
    Acsi.{hpp,cpp}          Disque dur ACSI (hdc.c) + rattachement de l'UltraSatan.
    GemdosHd.{hpp,cpp}      Disque dur GEMDOS (dossier hôte → C:), cf. § dédié.
    Scc.{hpp,cpp}           Z85C30 (Mega STE, TT, Falcon) ; Scu.hpp : gating d'IRQ Mega STE et TT.
    Tt*.{hpp,cpp}           TT030 : TtRtc, TtScsi (docs/TT_BRINGUP.md).
    Dsp56001*.{hpp,cpp}     Falcon030 : DSP56001 (cœur, opérations, SCI, désassembleur).
    Fpu.{hpp,cpp}           MC68881 optionnel (SoftFloatX80.hpp).
    Rtc.{hpp,cpp}           RP5C15 (Mega ST/Mega STE).
    MediaScan.{hpp,cpp}     Inventaire des supports (tri, images « sœurs » d'un même jeu).
    Ne2000.{hpp,cpp}        Extension NeoST : NE2000 (EtherNEC, cf. docs/EXTENSIONS.md).
    UltraSatan/Isp1160      Extensions NeoST : interface SD UltraSatan (ACSI, paquets 'US'), hôte USB
                            ISP1160 du NetUSBee (port cartouche, avec Ne2000). Cf. docs/EXTENSIONS.md.
    UsbDevice.{hpp,cpp}     Périphériques NetUSBee : énumération, HID clavier/souris et disque BOT/SCSI.
                            Entrées routées par Machine ; temps USB par Isp1160::sync, pas la vidéo.
  net/                      Couche réseau hôte (neost_net) : Socket (TCP/UDP partagé),
                            HayesModem, MidiRing, NetBackend/NatBackend.
  gui/                      LE frontend fenêtré.
    App.{hpp,cpp}           `struct App` : TOUT l'état du frontend (ex-`g_*`) + la session
                            (Machine, Audio, MIDI, réseau, écran) + les services que les
                            menus déclenchent (applyConfig, midiOutApply, switchKioskMode…).
                            `app()` = l'instance unique, pour les seuls callbacks GLFW.
    AppInit.cpp             Avant la 1re trame : ligne de commande (parseCommandLine),
                            chemins, fenêtre, Machine, montages, hôtes audio/MIDI/réseau,
                            ImGui. Renvoie < 0 pour « boucler », sinon un code de sortie.
    AppLoop.cpp             La boucle (entrées → trames dues → dessin → requêtes → swap)
                            et l'arrêt, en phases `(App&, Frame&)`. Le menu borne :
                            `runKioskMenu` — 144 lignes de lecture des entrées, une
                            fonction par page (`kioskPage*`) ; les requêtes de la
                            Configuration : neuf groupes `consume*Requests`.
    ConfigWindow.{hpp,cpp}  Fenêtre « Configuration » (14 pages) + fenêtre Disquettes.
                            `ConfigUi` porte les requêtes ; la fenêtre ne monte rien.
    KioskMenu.{hpp,cpp}     Menu plein écran de la borne + scrutations (jeux, dossiers).
    DebugWindows.{hpp,cpp}  Hexa, CPU, joystick, débogueur, explorateur de bitmaps
                            (décodage dans core/BitmapView, lecture par Bus::peekMapped8).
    PaintEditor.{hpp,cpp}   Tools › Paint editor, sur core/PaintModel. Écrit entre deux
                            trames, pendant le dessin de l'interface ; à l'arrêt, repeint la
                            dernière trame (paintScreenPreview, appelé par beginDraw).
    Theme.{hpp,cpp}         Couleurs, accents, échelle et briques communes (pastille, voyant, infobulle).
    Panels.{hpp,cpp}        Liste unique des fenêtres : menu Window, palette de commandes, dispositions.
    InfoWindows.hpp         Fenêtres ROMs, Emulation levels, Thank you, About, raccourcis ; palette.
    TosInstall.cpp          TOS déposé : core/FirmwareCatalog::planRomInstall, copie dans le roms/ du
                            dossier de configuration (cfgpath::userConfigDir), modèles proposés.
                            (RomsWindow.cpp, LevelsWindow.cpp, HelpWindows.cpp, Credits.hpp) ; accueil et
                            journal des messages (WelcomeWindow.cpp, MessagesWindow.cpp) ; frise du retour
                            arrière (RewindWindow.cpp, sur core/Rewind).
    StateSlots.{hpp,cpp}    Emplacements d'états avec vignette ; captures d'écran en PNG.
    VideoRecorder.{hpp,cpp} Enregistrement AVI : fil de compression, son pour horloge (util/AviWriter).
    SettingsIndex.hpp       Réglages et mots associés : recherche de Configuration et palette.
    FileDialog.{hpp,cpp}    Sélecteur de fichiers du système (_mac.mm, Windows, zenity ou kdialog).
    StScreenView.{hpp,cpp}  `GlScreen` (texture ARGB du Shifter) + passe CRT + les deux
                            cadrages (viewport borne / fenêtre bureau), même zoom adaptatif.
    InputCallbacks.{hpp,cpp} Callbacks GLFW clavier/souris (signature imposée → `app()`).
    DockLayout / CrtUi / JoyMap / GlHeaders / MediaPages / UiCommon / KeyboardWindow
    AppConfig.{hpp,cpp}     neost.cfg + profils profiles/*.cfg (parseConfigLine /
                            writeConfigKeys / writeConfigAtomic) — logique pure, testée.
    CrtEffectStack + OpenGLShader : la passe CRT elle-même.
  util/HostPath.{hpp,cpp}   UNE définition des chemins hôte (sémantiques POSIX ET Windows).
  audio/                    Backend miniaudio (Audio, DriveSound) + ponts MIDI hôtes :
                            MidiOutHost / MidiInHost, un fichier pour TROIS backends
                            (CoreMIDI, ALSA, winmm — cf. MidiWinmm.hpp pour Windows) ;
                            Mt32Synth (Munt), GmSynth (TinySoundFont).
  headless/                 Runner déterministe + traces.
  web/main_web.cpp          Frontend WebAssembly (Emscripten + WebGL).
  libretro/                 Cœur libretro (neost_libretro.cpp, cf. docs/LIBRETRO.md).
  android/                  Frontend Android (SDL2 + GLES2) + menu tactile (AndroidMenu).
tests/                      selftest_logic.cpp + *_logic.cpp (cible neost-selftest),
                            fuzz_diskimage.cpp (neost-fuzz-disk), fuzz_state.cpp
                            (neost-fuzz-state), stx_writetrack_test.cpp (neost-stx-test)
                            — tous bâtis par défaut, palier fast.
extern/  imgui/ miniaudio/ (sous-modules) · moira/ (VENDORISÉ, cf. NEOST_VENDOR.md) · hatari/ (clone gitignoré)
extern/hatari/src           Référence comparative (lue, pas compilée) ; le silicium juge
```

**Les références se bâtissent.** `extern/hatari`, `extern/fx68k`, `extern/mistery`, `extern/mame` (les seuls fichiers
cités) et `extern/datasheets` sont gitignorés, absents d'une machine fraîche. `tools/setup_hatari.sh` et
`tools/setup_silicon_refs.sh` rapatrient leurs références épinglées. Les
[collectes locales](docs/HARDWARE_SOURCES.md#retrouver-une-preuve) restent dans l’arbre de travail où elles ont été
réunies. Mode d'emploi : [`docs/HATARI_AUTOMATION.md`](docs/HATARI_AUTOMATION.md).

**Piège GL : passe CRT (`src/gui/CrtEffectStack`, `OpenGLShader`, `CrtParams`) et rendu immediate-mode.** Les points
d'entrée GL 3.x sont chargés paresseusement par `glfwGetProcAddress` (autonome, sans GLEW/GLAD) ; si le shader ne
compile pas (contexte compat 2.1 macOS) `available()` reste faux et `process()` est un no-op → l'appelant présente la
texture brute. **Coexistence immediate-mode** : `process()` sauve/restaure tout l'état GL (FBO, viewport,
blend/depth/cull, filtres de la texture source) et — CRUCIAL, contrairement à un rendu core-profile — revient au
programme 0 et **débinde le VBO** (`GL_ARRAY_BUFFER=0`), sinon `imgui_impl_opengl2` (tableaux côté client)
interpréterait ses pointeurs comme des offsets → UI vide. Effets, repli et réglages :
[IMPLEMENTED](docs/IMPLEMENTED.md), « Frontend & outillage ».

## Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)

Usage, menu manette et réglages → [`docs/KIOSK.md`](docs/KIOSK.md). Ici, seulement ce
qu'il ne faut pas casser en touchant au code :

- **Parsing** : les drapeaux `--*` sont filtrés ; les arguments POSITIONNELS restants
  donnent ROM (0) et disquette (1). Ne pas remettre d'accès `argv[1/2]` en dur.
- **Config figée** : `saveConfig()` sort immédiatement si `App::kiosk` **ou**
  `App::kioskLaunched` (invariant de DÉPLOIEMENT : une session lancée en `--kiosk` reste
  figée même après un retour au bureau par Ctrl+Alt+F), **sauf** `force=true` — réservé aux deux
  réglages que la borne doit mémoriser depuis son menu, `kiosk_romdir=` et `joymap=`.
  Un `force=true` repart de `App::cfgPristine` et n'y reporte QUE ces champs : la structure
  en mémoire est salie en séance, la réécrire entière ferait fuir les réglages du dernier
  visiteur. Un `--kiosk` de test n'écrase donc jamais rom/disk/machine. **Les profils
  nommés obéissent au même gel** : `profiles/*.cfg` reste lisible et chargeable, mais
  enregistrer/écraser/supprimer est grisé ET refusé côté boucle (double garde — c'est le
  seul autre chemin du frontend qui écrit sur le disque).
- **Chrome masqué** : tout le bloc ImGui est sous `if (!A.kiosk)` ; la trame ImGui reste
  créée/rendue à vide. Le dockspace est gardé VIVANT (`KeepAliveOnly`) sinon l'aller-retour
  bureau→borne→bureau désancre toutes les fenêtres.
- **Bascule à chaud (Ctrl+Alt+F, `App::switchKioskMode`)** : instantané `saveState` → changement de moniteur GLFW →
  `loadState`. À faire ENTRE deux trames uniquement.
- **Rendu** : `drawStKiosk()` cale la zone active (`Shifter::activeWidth/Height/Top`) sur
  la HAUTEUR, ratio gardé. La passe CRT est demandée à la taille du cadre entier À CE
  ZOOM, pas à celle de l'écran — sinon masque et scanlines sont magnifiés par le viewport
  et moirent.
- **Entrées** : souris capturée + curseur masqué d'emblée ; `App::kbdJoy` forcé ON ; DEL ne
  libère PAS la souris. Sortie : **Alt+F4** (géré explicitement — l'exclusif ne relaie pas
  toujours le « close » du WM) ou chord **Ctrl+Shift+Q** ~0,7 s. On ne bloque jamais
  `glfwWindowShouldClose`.
- **Latence audio** : `--audio-latency MS` (persisté) fixe le coussin d'amorçage
  (`Audio::setLatencyMs`, défaut 85, borné `[20,250]` — au-delà on s'approche de la
  capacité de `SampleRing{65536}` ≈ 683 ms à 48 kHz stéréo, et le producteur jetterait des
  échantillons). À appeler AVANT `start()` : c'est `start()` qui convertit en échantillons,
  la fréquence réelle n'étant connue qu'après `ma_device_init`.

## Modèle d'horloge (`Machine::runFrame`)

PAL basse résolution : **313 lignes × 512 cycles CPU** ([D] Hatari `clocks_timings.c:141` et
`includes/video.h:41,47` @ 36a8acf0). `runFrame` est désormais
**événementiel à horloge continue** (`Scheduler`, cycles datés avec carry du dépassement) :
vidéo au cycle (rendu au cycle 376, HBL en fin de ligne, **Timer B à une position DÉRIVÉE**
du Display-Enable et de l'AER bit3 — `Machine::timerBPos` → `Shifter::timerBLinePos`, et non
un cycle fixe), timers MFP A/C/D en mode délai
datés par le MFP, Timer C ≈200 Hz, VBL niveau 4 au début du VBlank. Le GUI cale sa cadence
sur la durée réelle de la trame (`core/Pacing.hpp`) pour que le temps émulé colle au réel. Le quantum **sous la ligne** est ACQUIS
(`Scheduler::liveNow` + préemption `Cpu68k::endTimeslice`) ; état du beam-sync et de la
précision au cycle : [`docs/CYCLE_ACCURACY.md`](docs/CYCLE_ACCURACY.md).

**Quartz et phase du MFP : options de session.** Tout se compte en cycles CPU ;
les horloges *indépendantes* du quartz maître s'y convertissent par `neost::pacing::cpuHzInt()`
/ `busHzExact()` (`core/Pacing.hpp`), jamais par un littéral. Défaut : quartz PAL
32,084988 MHz (8 021 248 Hz pour le MFP et le temps réel, 8 021 247 Hz pour FDC STE, rotation
et YM — l'écart d'1 Hz d'avant l'option, conservé pour ne déplacer aucune référence).
[B] Quartz Y2 de 32,084988 MHz en PAL : Atari, Schematic Diagram 520ST, dessin C070231 rév. M, feuille 3
(relevé dans `core/Pacing.hpp`, `quartzInfo`). [D] 32 084 988 / 4 = 8 021 247 Hz : Hatari `clocks_timings.c:139` @ 36a8acf0.
Le 8 021 248 Hz est une convention de NeoST, pas une grandeur du matériel.

| Option | Headless | `neost.cfg` / GUI | Effet |
|---|---|---|---|
| Quartz maître | `--quartz pal\|32042\|32216\|auto` | `quartz=` / Configuration › Machine | rapport CPU/MFP (`Mfp::setClock`), SCLK→bus (son DMA, FDC STE), IKBD, RTxC du SCC, ISP1160, cadence réelle des trames et audio. Ne bouge pas : géométrie vidéo, DMA disque, blitter (en cycles). `auto` = NTSC si l'en-tête TOS le dit (`os_conf` bit 0), 32216 sur STE/Mega STE et Falcon (U65, schéma rév. L f. 2), 32042 sur ST ; le Mega ST prend toujours 32042, PAL compris (un seul oscillateur), et le TT toujours 32216. [B] Schémas 520ST C070231 rév. M f. 3, Mega ST4 C100166 rév. 9 f. 3-4, TT030 C301762-001 f. 2 (U203), Falcon030 C303007-001 rév. L f. 2 (U65) ; STe Field Service Manual rév. A p. 12. Citations et empreintes : `core/Machine.cpp`, au-dessus de `resolveQuartz`. |
| Wakestate vidéo (ST, Mega ST) | `--wakestate 1..4` | `wakestate=` (défaut 3, absent ou invalide = 3) / Configuration › Machine | positions de la Glue, IRQ HBL et VBL du STF (`Shifter::setWakeState`, `kWsInc`). Priorité : `--wakestate`, puis `NEOST_WS` (pour la session, jamais écrit dans `neost.cfg`), puis la clé. Posé avant chaque mise sous tension ; un état pris sous un autre wakestate l'impose au bureau pour la session (bits 6-7 de l'octet 13 de l'en-tête, format inchangé ; retour arrière vidé), comme libretro ; « Switch and load » garde le réglage configuré. La barre du bas affiche « WSn ». |
| Phase MFP | `--mfp-phase-seed N` | — | front 0 de l'horloge des timers à `p/64` de cycle MFP du cycle CPU 0, `p` tiré de la graine ; 0 = grille historique. Ne joue qu'au **départ frais** d'un timer (`Mfp::firstEdgeSubAtOrAfter`). |

Les deux vont dans l'octet 7 de la configuration de session des états (`Machine::sessionConfig`,
2 bits de quartz + 6 bits de phase, 0 aux défauts) ; un état pris sous
d'autres horloges est refusé. Le quartz est process-global (une machine par processus). Preuve
que la sonde retrouve le quartz : `tools/run_hwtst_loop.py` (Timer A contre CPU, ±10 Hz).
Le `hello` du serveur annonce `quartz=` et `mfpphase=`.

**Une trame par appel, même au milieu d'une instruction.** Un blit HOG parti dans une
instruction tient le CPU jusqu'à la fin du transfert, parfois plusieurs secondes. La fin de
trame est franchie à son heure dans le temps émulé (`Scheduler::syncToRollingFrames` →
`Machine::rollFrameInInstruction_` : la trame est close, la suivante amorcée), et `runFrame`
tourne sur une coroutine (`core/EmuFiber` : ucontext sous Linux et macOS, fibres sous
Windows, fil dédié en alternance stricte sous Android et ASan, JSPI sur le web) qui **gare**
l'instruction et rend la main à l'hôte ; l'appel suivant la reprend.
Pendant le garage, `Machine::parkedInInstruction()` est vrai : save-state, chargement, retour
arrière et pas-à-pas sont refusés avec un motif (`lastStateError`), reset et reconfiguration
abandonnent l'instruction. Navigateur sans JSPI, `?fiber=0` ou `NEOST_NO_FIBER=1` :
`runFrame` rend la main à la fin de l'instruction et `lastRunFrames()` dit combien de
trames il a closes. Accord à l'octet entre les deux modes : `tools/check_hog_park.py`
(`NEOST_HEADLESS=` pour un autre binaire, p. ex. `-DNEOST_EMUFIBER_THREAD=ON`, le dorsal
d'Android vérifié sur un bureau). Boucle de la page web, rattrapage et banc dans un navigateur :
[WebAssembly : trames garées et JSPI](#webassembly--trames-garées-et-jspi).

## Le Bus

Tout accès CPU passe par `Bus::read8/16/32` et `write8/16/32` (assemblage **big-endian**,
cf. [Pièges matériels](#pièges-matériels-vérifiés-en-debug)). Aiguillage : RAM (`$0`), ROM (`romBase`), MMIO
(`$FF8000+`). `mmioRead8`/`mmioWrite8` routent, par la table `Bus::mmioTable` (plages
disjointes, vérifiées par `Bus::mmioTableDisjoint`), vers Shifter (`$FF8200`), FDC/DMA
(`$FF8600`), PSG (`$FF8800`), son DMA (`$FF8900`), blitter (`$FF8A00`), SCC (`$FF8C80`), SCU
(`$FF8E01`), cache et vitesse du Mega STE (`$FF8E21`), joypads du STE (`$FF9200`), MFP
(`$FFFA00`), FPU (`$FFFA40`), ACIA clavier (`$FFFC00`) et MIDI (`$FFFC04`), RTC (`$FFFC21`).

`busFault(addr)` renvoie vrai pour les adresses non décodées qui doivent faire une **bus
error**. Modèle **WHITELIST** porté de Hatari (`ioMem.c`) : tout `$FF8000-$FFFFFF` faute SAUF
les registres câblés du modèle (+ zones « void » silencieuses). Hors IO, `$400000-$F9FFFF` et
`$FF0000-$FF7FFF` fautent ; RAM/ROM/port cartouche jamais. [D] Hatari @ 36a8acf0 : `ioMem.c:284` (tout l'espace IO
en bus error avant les tables), `cpu/memory.c:1799` et `ioMem.c:462` (la banque IO part de `$FF0000` ; sous
`$FF8000`, bus error), `cpu/memory.c:1592`, `1779` et `1832` (trous de `$400000` à `$F9FFFF`).

- **Règle word/long** : l'accès ne faute que si TOUS ses octets fautent (`busFaultN`).
- **Protection superviseur (GLUE)** : en mode utilisateur (bit S=0), `$0-$7FF` et TOUT
  l'espace IO `$FF8000-$FFFFFF` fautent AVANT la whitelist (`busFaultN(addr, n, write)`).
  Les écritures ROM TOS / cartouche / `$0-$7` fautent même en superviseur. Le CPU seul est
  concerné — blitter et DMA passent par `read8/write8` sans test (BusMode Hatari).
  [D] Hatari @ 36a8acf0 : `cpu/memory.c:671-684` (`$0-$7FF`, CPU seul), `cpu/memory.c:734` (`$0-$7`),
  `cpu/memory.c:1043-1048` (ROM ; la cartouche est dans la même banque, `cpu/memory.c:1792`), `ioMem.c:462`
  (espace IO).
- **Provenance du port** : `ioMem.c` + `ioMemTabST/STE.c` + `cpu/memory.c` d'Hatari. La carte est bâtie octet par
  octet par `Bus::buildIoFault` : liste blanche des registres câblés par modèle, zones void, fixups
  ST/MegaST/MegaSTE.
- **Provenance de la protection superviseur** : port des banques `SysMem_*`/`ROMmem_*` de `cpu/memory.c` et
  d'`is_super_access` d'`ioMem.c`, pour TOUS les modèles. Le bit S est lu par `Cpu68k::supervisor()` ; `$0-$7FF` =
  variables système ; `$0-$7` est le miroir ROM des vecteurs de reset ; l'exemption du blitter et du DMA équivaut à
  `BusMode != BUS_MODE_CPU` ; le code fonction (user/super) de la trame d'exception est correct.
- **Validé** par ROM de test (lecture de `$400` en mode utilisateur → handler de bus error atteint ; écriture en ROM
  en superviseur → idem ; à l'époque sur les deux cœurs, Musashi compris) ; étalons ST/STE/MegaSTE inchangés (EmuTOS
  et TOS ne violent jamais ces protections).
- Exemples et différences par modèle : [Pièges matériels](#pièges-matériels-vérifiés-en-debug).

## Le CPU (Moira, cycle-exact)

NeoST n'a qu'**un seul cœur 68000 : Moira** (vAmiga, MIT, C++20, **vendorisé** dans
`extern/moira` — NeoST le patche, cf. `extern/moira/NEOST_VENDOR.md`).
L'ancien cœur Musashi — rapide mais **non cycle-exact** — a été retiré : il n'apportait plus
rien face à Moira et doublait inutilement chaque chemin du wrapper. Moira est **requis** pour
bâtir (CMake faute si `extern/moira` est absent), et compilé en mode cycle-exact
(`MOIRA_PRECISE_TIMING=true`, `MOIRA_EMULATE_ADDRESS_ERROR=true`, `MOIRA_WILL_EXECUTE=true`,
cf. `CMakeLists.txt`).

`Cpu68k` (`NeostMoira`, sous-classe de `moira::Moira`) route les accès mémoire vers le `Bus` (`g_cur->bus`) :
- `read8/16` et `write8/16` consultent `busFaultN` (whitelist Hatari) → lèvent `moira::BusError`
  (trame de groupe 0 reconstruite dans `raiseBusError`) ou haltent le CPU en double faute.
- `readIrqVector` (rend `IrqMode::USER`, `AUTO` ou `SPURIOUS`) reproduit le vectoring ST : vecteur MFP (niveau 6) via
  `mfp->iack()`, VBL/HBL (4/2) auto-vectorisés. `neostUpdateIpl` recalcule l'IPL (MFP 6 > VBL 4
  > HBL 2 ; gaté par le SCU sur MegaSTE).
- Le `Tracer` reçoit `onInstruction(pc)` AVANT l'exécution de chaque instruction (hook
  `willExecute`, `MOIRA_WILL_EXECUTE` forcé par `CMakeLists.txt`) et désassemble via
  `Cpu68k::disassemble` → `moira::disassemble` (syntaxe `Syntax::MUSASHI`, format de trace
  inchangé pour le diff MAME).

L'option `--cpu` (headless) et la clé `cpu=` (`neost.cfg`) ne valent plus que `moira` ; une
ancienne valeur `musashi`/`uae` est tolérée (rétro-compat) mais **avertit** puis bascule sur
Moira (`Cpu68k::parseCore`).

## Chaîne d'interruption (subtile)

Un composant met à jour le `Mfp` (canal ou ligne GPIP), puis le `Bus` appelle
`cpu->updateIpl()` **après** l'accès MMIO. Câblage des lignes GPIP, par puce :
[Interruptions (MFP 68901)](docs/IMPLEMENTED.md#interruptions-mfp-68901) ; pièges (vecteurs,
bits d'entrée) : [Pièges matériels](#pièges-matériels-vérifiés-en-debug).

## Ajouter / modifier un composant

1. Créer `Xxx.{hpp,cpp}` exposant `read8(addr)` / `write8(addr,v)` (+ état public pour le
   débogueur).
2. L'ajouter en membre de `Machine`, le brancher au `Bus` dans le constructeur de `Machine`,
   ajouter sa ligne à `Bus::mmioTable` (une ligne par puce, plages disjointes).
3. L'ajouter aux sources de `neost_core` dans `CMakeLists.txt`.
4. **Valider en headless** avant le GUI (`--trace`, `--screenshot`).
5. Pour lever une IRQ : [Chaîne d'interruption](#chaîne-dinterruption-subtile).
6. État sauvegardé (`kStateVersion`), niveau d'émulation (`core/EmulationLevels.cpp`), variable
   `NEOST_*` : [CLAUDE.md § Si je touche à…](CLAUDE.md#si-je-touche-à).

## Garde-fous (à ne pas faire)

Règles permanentes de conduite d'un chantier (les identifiants A9, A32, A34, A38 et A41 sont ceux de l'ancien TODO,
datés par l'[archive du CHANGELOG 0.6](docs/archive/CHANGELOG_0.6.md)).

- **Croire que la liste de l'ouvert se vide** : auditer coûte une journée, réparer des semaines. Arbitrer
  explicitement entre « ouvrir » et « fermer » à chaque session.
- **Combiner deux chantiers structurels en un « grand refactor »** : un à la fois, filet de test posé AVANT.
  Précédents menés ainsi : le découpage de `main.cpp` et du frontend (A9, CHANGELOG 0.6, 2026-08-30) et celui du Shifter
  et du GLUE vidéo (A32, CHANGELOG 0.6, 2026-08-28).
- **Patcher `extern/moira` sans le consigner** : le cœur officiel est en place depuis la 0.7.0
  et se patche quand un correctif l'exige ; chaque patch ajoute sa ligne dans
  [`docs/CPU_SWAP_GATE.md`](docs/CPU_SWAP_GATE.md) et
  [`extern/moira/NEOST_VENDOR.md`](extern/moira/NEOST_VENDOR.md), et rejoue la porte (`docs/CPU_SWAP_GATE.md`).
- **Supprimer une branche d'exécution sur une intuition** : précédent, le passage à un seul modèle d'exécution
  (A34, CHANGELOG 0.6, 2026-08-28), tranché par la mesure.
- **Compenser pour égaler un oracle** : ni les délais du blitter pour absorber le résidu IACK,
  ni les bords STOP_MIDDLE, ni `closure` passé en `hatari` (ses 27 px d'écart sont à Hatari : A41, CHANGELOG 0.6,
  2026-09-01), **ni Moira ajusté pour égaler fx68k** : un écart du banc se tranche à une source plus haute ou reste
  écrit.
- **Garder un contrôle par un autre contrôle** : la tenue du registre des gardes du palier `fast`
  (`tools/fast_guards.json`, A38 du TODO) ne se traite pas avec un 18ᵉ outil.
- **Recopier un frontend dans le cœur libretro** *(proposé)* : il passe par les recettes de
  `Machine` (`switchTos`, `armAudioClocks`, `setJoysticks`…) et les états autonomes ; s'il lui
  manque une recette, elle va dans le cœur, pour tous. Et jamais de `libretro.h` dans `neost_core`.

## Builds spécialisés

### WebAssembly : construire et servir

Nécessite l'[emsdk](https://emscripten.org/) activé, Python 3 et mtools.
La cible `neost-web` écrit dans `wasm/` et génère le disque de démarrage Ocean.
Le navigateur doit accepter les exceptions WebAssembly standard (`try_table`), y compris sans JSPI.
Il faut un serveur HTTP (`file://` ne charge pas le module).

```sh
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release    # démo hors ligne, contenus libres : -DNEOST_WEB_FREE_ONLY=ON
cmake --build build-web -j --target neost-web   # → wasm/index.{html,js,wasm}, wasm/data/ et wasm/ocean.img.gz
python3 -m http.server -d wasm 8000
```

`-DNEOST_WEB_FREE_ONLY=ON` restreint les fichiers de la page aux contenus libres (c'est ce que fait
la CI, qui refuse tout fichier de `wasm/data/` hors liste autorisée). Sans lui (défaut, build local), la page reçoit en plus les fichiers à la **racine**
de `roms/` et de `disks/` que ses menus listent ; les sous-dossiers (`disks/st`,
`disks/stx`, `disks/etalons`…) n'y sont pas, puisque les menus ne les verraient pas. La page hôte est `web/shell.html` ; `wasm/index.html` est l'artefact GÉNÉRÉ, pas
la source. Une fois les archives FreeMiNT et fVDI mises en cache, la génération d’Ocean fonctionne hors ligne.

`wasm/` est gitignoré : la démo en ligne est construite et déployée par la CI — le job `wasm`
de `release.yml` dépose le bundle en artefact Pages, le job `pages` le publie
(`build_type=workflow`) ; seul le bundle est publié. ⚠ Ne pas revenir à `build_type=legacy` :
Pages publierait le dépôt en entier, ROM Atari et jeux compris.

Le premier geste ouvre le contexte audio partagé avec le lecteur (scène `audioedges` du banc,
silencieuse, aussi en `--browser firefox`).
Pour une sortie à débit adaptatif, la correction ordinaire reste limitée à ±1 %.
Sous 45 % de réserve, la sortie répète des fragments de 12 à 24 ms avec un fondu de 4 ms
entre portions proches des deux canaux. Cela peut rendre les attaques répétitives si l’hôte
est très lent. La file continue à se vider en l’absence de production. Les horloges Atari
restent inchangées. Le banc `--only falcontrace` donne la durée ajoutée et les coupures.

### WebAssembly : fichiers à la demande

Pas d'`index.data` : ROM, disquettes, banque MIDI et bruits du lecteur
sont copiés dans `wasm/data/` par `tools/stage_web_data.py` (cible `neost-web-data`, qui
retire aussi de `wasm/data/` ce qui n'est plus dans la liste). Après le lien, le même
script injecte dans `wasm/index.html` le manifeste (chemin du FS virtuel → URL versionnée
`?v=`, taille, SHA-256, CRC-32, en-tête des ROM) et versionne `index.js` et `index.wasm`.
La page appelle elle-même `main()` (`noInitialRun`) quand la ROM choisie par le cœur
(`neost_pick_boot_rom`) et la disquette de démarrage sont arrivées ; le reste se
télécharge au premier usage par `neostFiles.ensure` (écrit au même chemin, gardé pour la
séance) : démos, autres ROM, Cubase, banque GM au premier octet MIDI (`neostMidiWanted`,
puis `neost_midi_ready`), bruits du lecteur une seconde après le démarrage. Taille ou
empreinte fausse : rien n'est écrit, la barre d'état le dit et propose **Retry**.

**ROM du clavier.** Jamais dans `wasm/data/`, la page la demande à l'utilisateur
(`neost_set_ikbd_rom`) :
[Ce qui se bascule](docs/LLE_HLE.md#ce-qui-se-bascule).

### WebAssembly : trames garées et JSPI

Principe de la trame garée (blit HOG à cheval sur une fin de trame, `core/EmuFiber`) :
[Modèle d'horloge](#modèle-dhorloge-machinerunframe).

La pile garée ne se reprend que par la boucle de la page : la trame est pilotée par une boucle `requestAnimationFrame` en JS pur (jamais une frame
wasm sous l'export, sinon la pile « ombre » d'Emscripten serait écrasée pendant la
suspension), et reset, chargement de ROM et changement de moniteur reçus pendant le garage
attendent le déroulement (`Machine::requestParkedAbort`, `whenUnparked` de
`src/web/main_web.cpp`).

La page rattrape comme `FramePacer::runDue` : la boucle relance la pile garée quand
la trame suivante est due, et `neost_jspi_park` enchaîne jusqu'à 3 trames de plus tant
qu'elles sont déjà dues (`Module.neostParkBudget`, 4 par tour au plus). Une exception qui
remonte d'une trame arrête la machine sans figer la page (`Module.neostHalted`, statut
« Emulation stopped ») ; reset, ROM ou moniteur la relancent.

**Navigateurs.** JSPI est requis pour garer une trame. Sans JSPI, la page le dit sous l'écran
(`#browserNotice`) et la boucle de repli (`mainLoopBody`) enchaîne les trames du démarrage
accéléré par tranches de 50 ms. Safari n'est pas pilotable sans « Allow remote automation »
coché par l'utilisateur ; il s'essaie par une page sonde servie en local (non versionnée) : elle
charge `index.html` dans un cadre de même origine, lit `ready`, `Module.neostJspi` et la barre
d'état, capture l'écran du ST par `neost_screenshot`, monte la disquette du blit HOG du banc, et
poste le tout à son serveur ; `open -a Safari http://127.0.0.1:PORT/sonde.html`. Démarrage
accéléré de la Workstation mesuré en enveloppant `WebAssembly.promising` (temps passé dans
chaque trame, trous entre deux) : chiffres au [CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md). Navigateurs essayés et versions :
[registre des machines hôtes](docs/HW_VALIDATION.md).

### WebAssembly : banc `check_web_jspi.mjs`

Banc dans un vrai navigateur, hors paliers (un navigateur et le build Emscripten requis) :
`node tools/check_web_jspi.mjs` (`--browser chrome|firefox`, `--only nom,nom`, `--slow4g`,
`CHROME=`, `FIREFOX=`, `NEOST_WASM_DIR=`). Il sert `wasm/` en local, pilote le navigateur sans
écran (Chrome par CDP, Firefox par WebDriver BiDi, servi par Firefox lui-même : ni geckodriver
ni Playwright) et instrumente la page par un script injecté (aucun crochet dans le code livré).
Le profil du navigateur (`$TMPDIR/neost-jspi-*`) est effacé à toute sortie, échec et signal
compris, après la fin du navigateur. Scènes `--only` (liste complète en tête du script) :

- `nominal`, `catchup`, `orders`, `fiber0`, `exception` : trames livrées pendant un blit HOG de
  4 096 × 1 000 mots monté en disquette de boot, rAF bridé à 30 et 10 Hz, budget forcé à 0 pour
  comparer, reset, ROM et moniteur en plein blit, `?fiber=0`, exception injectée dans une trame
  garée. Les contrôles de CADENCE sur le rAF natif sont sautés (SKIP, pas FAIL) quand le
  navigateur tourne sous la fréquence de la machine avant le blit (témoin « before the blit …
  rAF turns/s ») ; le parcage, les ordres, l'exception et le rattrapage sur rAF bridé restent
  contrôlés.
- `firstload`, `ondemand` : premier chargement et fichiers à la demande (budget de 2,5 Mo
  compressés avant « prêt », menus complets, une requête par fichier, échec puis Retry, fichier
  tronqué ou altéré refusé, MIDI tardif, chaque modèle) ; `--slow4g` ajoute la mesure en
  « Slow 4G » de Chrome (CDP). `ondemand` vérifie aussi les bruits du lecteur (Steem SSE par
  défaut, MAME téléchargé seulement une fois choisi dans le menu « Drive: », choix gardé dans
  `neost.driveSoundSet`) et l'avis donné à un navigateur sans JSPI (simulé en retirant
  `WebAssembly.Suspending`).
- `audioedges` : ouverture du contexte audio au premier geste. `falcontrace` : durée ajoutée et
  coupures de la sortie à débit adaptatif.
- `fullscreen` : plein écran et changement de résolution du TT.
- `closure` : contrôle Web de Closure, sur la version compilée. La première capture intervient
  après 20 s. Le banc réessaie chaque seconde pendant 100 s au plus si l’image est uniforme ou
  si le vert du bureau occupe au moins 30 % de la capture. Les autres démos disposent de 40 s
  de reprises après leur délai initial.
- `hdkeep`, `fdkeep` : médias gardés (IDBFS). `ikbdrom` : ROM du clavier.

### WebAssembly : plein écran

Sur le Web, **Full screen** et Alt+Entrée (Option+Retour sur Mac)
demandent le plein écran natif du cadre `#bezel` pendant le geste utilisateur. Le navigateur
peut afficher un bandeau de sortie. Si l’API manque ou refuse la demande, le cadre
`#bezel.immersive` occupe la fenêtre. Alt+Entrée, y compris au pavé numérique, ou Échap
permettent de revenir à la page. La sortie libère la souris. La scène `fullscreen` du banc
vérifie aussi le changement de résolution du TT. Dans Chrome sans écran, rappeler
`Page.bringToFront` après Échap pour que la page suivante reçoive ses trames.

Le raccourci Web réserve le premier appui et son relâchement. Modifier Alt ou Ctrl
pendant une répétition ne change pas le destinataire de la touche. Une nouvelle
pression sans Alt efface la trace d’un relâchement perdu. La page ne quitte que
le plein écran de son propre cadre et ignore un refus reçu après la sortie.

Sur le bureau, Alt+Entrée bascule la fenêtre sur son moniteur. Hors kiosque, NeoST
revient en fenêtre après 300 ms de perte continue du focus clavier pour tolérer les
transitions brèves. Sur macOS, `python3 tools/check_fullscreen_two_instances.py build/neost`
essaie les bascules successives et le passage à une seconde instance.

### WebAssembly : médias gardés (IDBFS)

Deux montages IDBFS, chacun sa base IndexedDB et sa
case : `/keep` (C:/D: sous `/keep/hd`, case « Keep C:/D: ») et `/uploads` (disquettes de
l'utilisateur, case « Keep my floppies »). Chaque base est relue à part
avant `main()` (`IDBFS.syncfs(mount, true)`, jamais `FS.syncfs` qui relirait les deux), puis
recopiée toutes les 2 s et à `pagehide` par `keepSyncOut` (ctime compris : un fichier récrit en
place garde sa date). Les disquettes gardent leur chemin `/uploads/…` : états sauvés,
`setMediaPathResolver` et compagnons `.wd1772` n'ont pas changé. Ce qui était dans A: et B:
et les noms d'origine sont dans `localStorage` (`neost.floppyA`, `neost.floppyB`,
`neost.floppyNames`), lus avant `main()` (le cœur annonce sa disquette de départ dès son
lancement). Un verrou Web Locks par base : un seul onglet écrit ; la page qui se recharge
retente 2 s (l'ancienne tient le verrou ~200 ms). Refus du stockage
(`QuotaExceededError`) : message dans la page avec `navigator.storage.estimate()`. Scènes
`hdkeep` et `fdkeep` du banc (le quota plein y est simulé en faisant échouer
`IDBFS.reconcile`).

### Windows (MinGW)

MinGW-w64 dans un shell MSYS2/UCRT64,
`NEOST_VERSION=<ver> packaging/windows/build_mingw.sh`. Tout est lié en statique et le
script REFUSE le paquet s'il importe une DLL non système : une DLL manquante est
invisible en CI (MSYS2 les a dans son `PATH`) et fatale au double-clic.

**Piège d'outillage — Windows : `PYTHONUTF8=1` devant les outils Python.** La plupart des `tools/*.py` lisent leurs
fichiers sans `encoding="utf-8"` ; le cp1252 de Windows échoue alors sur `etalons.json`, et la console de MSYS2 sur
un « → » imprimé par un banc. La CI pose la variable (`.github/workflows/release.yml`, `libretro-linux.yml`).
Source : CHANGELOG 2026-08-31, « Le MIDI Windows rejoint macOS et Linux — backend winmm », § « Quatre bugs
d'outillage que Windows a mis au jour » ([archive du CHANGELOG 0.6](docs/archive/CHANGELOG_0.6.md)). Reste à faire
(ajouter `encoding=`) : [TODO](TODO.md) § 5.4. Pièges zsh et macOS : [CLAUDE.md § Pièges](CLAUDE.md#pièges).

### Paquets de release

Nombre de paquets et procédure : [La procédure](docs/RELEASE.md#la-procédure) ; jobs dans
`.github/workflows/release.yml` ; APK Android arm64 : `packaging/android/README.md`. Le contenu
embarqué est une liste EXPLICITE (`packaging/stage_free_data.sh`) avec un garde-fou qui
refuse toute ROM hors liste.

## Bisect : commits non compilables de `tt-falcon` et `tools/bisect_build.sh`

Quatre commits de la branche `tt-falcon` ne compilent pas seuls : `ea0dadfb`, `4b286799`,
`6a485e22` et `d2ab3a60` (lignes déplacées par une indexation partielle, rendues par
`c9cc7154` ; l'historique n'est pas réécrit). Un `git bisect` qui traverse la fusion
`900bf840` les rencontre et doit les sauter (`git bisect skip`). `tools/bisect_build.sh` le
fait seul : il construit la révision courante (`neost-headless` et `neost-selftest` par
défaut, dans `build/`, là où les bancs `tools/*.py` cherchent leurs binaires), rend 125 si la configuration ou la construction échoue,
puis lance le test donné, qui reçoit le dossier dans `NEOST_BUILD` :

```sh
git bisect start <mauvais> <bon>
git bisect run tools/bisect_build.sh python3 tools/run_falcon_ide.py
```

Un test qui rend 125 ou plus (plantage compris) compte « mauvais », pas « à sauter ».
`NEOST_BUILD_LOCK=/tmp/neost-build.lock` fait passer chaque construction par `lockf`.

## Débogage headless (l'outil n°1)

Pas de framework de test : la validation se fait via `neost-headless` (déterministe, sans
GUI), qui produit des **traces façon MAME** et des **captures PPM**. Ce qu'il ne peut PAS
couvrir — les fonctions sans machine ni ROM (chemins hôte, format `neost.cfg`) — l'est par
`./build/neost-selftest` (`tests/selftest_logic.cpp`), premier pas du palier `fast`.

```sh
./build/neost-headless <rom> --frames N --trace t.txt --regs --irq
tail t.txt                                   # localiser la boucle d'attente (PC qui tourne)
./build/neost-headless <rom> --frames N --screenshot s.ppm   # sips -s format png s.ppm --out s.png
```

Suite d'étalons (captures et régression, `tools/run_etalons.py`) :
[Suite headless NeoST](docs/TEST_SOFTWARE.md#suite-headless-neost-toolsrun_etalonspy).

Le mode serveur (`--server`) porte aussi un débogueur au tuyau — points d'arrêt, pas à pas,
registres, mémoire, désassemblage, symboles, carte de chaleur — et `tools/neost_mcp.py` l'expose
à un agent par MCP : [serveur](docs/SERVER.md) § 5 et § 12.

### Paliers de run_all.py et hook pre-push

Contenu des paliers : listes `FAST` et `FULL` de `tools/run_all.py` et registre `tools/fast_guards.json` ; durées
actuelles (environ 3 min et 45 min) : [CLAUDE.md § Commandes](CLAUDE.md#commandes).

```sh
python3 tools/run_all.py --install-hook    # hook git pre-push (opt-in) → lance --tier fast
python3 tools/run_all.py --uninstall-hook
```

Description d'origine, **périmée** et gardée pour mémoire : `fast` = P0 (logique pure + tous les `*_selftest`) + P1
(verdicts série) + cycle-bench + round-trip save-state + disquette livrée + boot GUI + 4 étalons pixel rapides,
~12 s (mesuré 2026-08-27) ; `full` = `fast` + P2 (étalons pixel + `--verify-refs`).

### Selftest : tables de vérité puce nue

`./build/neost-selftest` porte aussi des **tables de vérité « puce nue + Scheduler »** : on
instancie la puce seule (plus un `Bus` de 512 Ko et un `Scheduler` quand il en faut un), on
écrit ses registres, on lit ce qui en sort. Couvertes : YM2149, MFP+ACIA, RTC, **Blitter**,
**son DMA STE**, **FDC/DMA disquette**. C'est l'étage entre la logique pure et le pixel : une
table dit « la tranche non-hog s'arrête au 32ᵉ mot au lieu du 33ᵉ » là où une capture dit
« 3 400 px divergents à (112,57) ». Chaque table est **vérifiée par mutation** : couper
`kNonHogBusBlitter` de 64 à 63, retirer le masque 22 bits du pointeur son, inverser la
polarité des entrées du WD1772 — les trois font rougir la ligne exacte.

⚠ Écrire une de ces tables demande de câbler ce que `Machine` câble : le callback
`Scheduler::BLITTER`/`FDC` notamment. Sans lui l'échéance est POSÉE mais jamais servie —
le blit non-hog ne démarre pas et le test mesure du vide.

### Fuzz des images et des états

`./build/neost-fuzz-disk` martèle les **parseurs d'images disquette** — `decodeMsa`,
`decodeDim`, `StxImage::parse`, `ipf::decode`/`ipf::toStx` — et les **archives**
(`listZip`/`extractZip`, `gunzip`, `archive::Reader` sur un 7z embarqué). Driver
**déterministe** (PRNG xorshift semé), pas libFuzzer : le clang d'Apple ne livre pas
`libclang_rt.fuzzer`, `-fsanitize=fuzzer` ne lie pas sur macOS. `--iters N` / `--seed N` ;
un cas trouvé se rejoue à l'identique.

`./build/neost-fuzz-state` fait de même pour le **chargement des états** —
autre fichier venu de l'extérieur (état partagé, netplay, page web), dont le CRC ne protège de
rien. ROM factice, sans dépendance. État nu sur ST, STE et Mega STE (un état accepté doit
rendre un état relisible) ; état avec média sous un résolveur borné à un dossier (aucun
fichier hors du dossier n'est modifié ni créé, témoin sans résolveur à l'appui).

⚠ **Le palier `fast` n'est qu'un test de fumée pour ce harnais : le fuzz ne mord que sous
sanitizers.** Deux bornes de `decodeMsa` retirées : en build normal, 20 000 itérations ne
voient RIEN ; sous ASan, la même mutation (`if (p + len > raw.size()) return false;`
retirée) donne un `heap-buffer-overflow` en moins de 20 000 itérations, en 2 s. Le
job `sanitizers` de la CI le couvre, puisqu'il lance `--tier fast`. Pour une campagne
longue : `ASAN_OPTIONS=detect_leaks=0 ./build-asan/neost-fuzz-disk --iters 500000`.

### TT030 et Falcon030 : `--inspect-at`, `--translate`, `--dsp-break`

Le désassembleur est celui de Moira au modèle de la machine :
`movec`, `pmove`, champs de bits, FPU 68881/2 sortent en clair dans `--trace`. Les registres
propres au 68030 et les puces se lisent par `--inspect-at N VUES` (après la trame N, sur
stdout ; `all` ou une liste de `cpu mmu fpu dsp videl crossbar ide mfp mfp2 scu scc scsi
rtc`) — le même texte que la fenêtre *Chips* du GUI (`core/DebugReport`), lu sans effet de
bord. `--translate HEX` traduit une adresse logique dans la vue `mmu` (TT0/TT1, ATC, puis
parcours des tables comme PTEST, sans toucher l'ATC ni les bits U/M). `--dsp-break HEX` arrête
le DSP56001 avant P:HEX, puis donne les deux états ; le 68030 s'arrête là où le DSP a été
rattrapé (accès au port hôte, tranche du DSP, VBL), jusqu'à une trame plus tard que la date
de l'arrêt quand le port hôte n'a pas d'interruption (TOS 4.04 au démarrage : ~2,9 ms).
⚠ À la reprise d'un arrêt du DSP (GUI), le DSP rattrape son retard au rendez-vous suivant :
la datation relative 68030/DSP n'est fidèle qu'en l'absence d'arrêt. Le désassemblage lit
l'adresse LOGIQUE à travers la PMMU (sans effet de bord ; page absente lue 0, 2026-12-05).
`--regs030` ajoute à `--regs` USP, ISP, MSP, VBR, CACR, SFC, DFC, TC et MMUSR en fin de ligne :
le préfixe comparé à MAME (`trace_diff.py`) ne change pas.

```sh
./build/neost-headless roms/tos404.img --machine falcon --frames 400 --inspect-at 399 dsp,videl
```

### Dumps son (`--ym-dump`, `--sound-dump`)

```sh
./build/neost-headless <rom> --frames N --ym-dump s.ym       # YM6 pour sndh-player, PSG seul
./build/neost-headless <rom> --frames N --sound-dump s.wav   # WAV 48 kHz (YM+DMA+LMC, chaîne GUI)
```

`--sound-dump` sert l'A/B audio contre l'oracle Hatari (WAV) ou entre configs ; RMS et profil
par seconde en python.

`--ym-dump` produit un YM6 non compressé lisible par [sndh-player](https://github.com/arnaud-carre/sndh-player).
Il prend R0 à R13 en fin de trame vidéo. La première trame initialise la forme
d’enveloppe. Ensuite, R13 vaut `$FF` sauf en cas d’écriture, même à valeur identique.
Le fichier garde une cadence unique (la dernière en cas de changement, signalé sur stderr).
Pour comparer, ajouter `--sound-dump s.wav` à la même commande. Seul le WAV conserve le
mixage DMA, les filtres et le détail des écritures dans la trame (digidrums, synchronisations).

### Sondes audio et base de temps (`NEOST_DMASND_TRACE`, `NEOST_MW_TRACE`, `NEOST_QDELTA_DIAG`, `NEOST_BLIT_TRACE`)

- **DMA STE** : `NEOST_DMASND_TRACE=1` émet chaque fetch FIFO au format « DMA snd fifo
  refill » d'Hatari (`--trace dmasound`) → diff direct des séquences adr/contenu ; étalon
  dédié `tools/make_dmasnd_test.py` (tampon modifié pendant la lecture, cas Mental Hangover).
- **Microwire** : `NEOST_MW_TRACE=1` trace chaque écriture `$FF8922-25` (décalages restants)
  et chaque commande LMC1992 décodée ; à confronter à Hatari `--trace dmasound`.
- **Digidrum** : `tools/make_digidrum_test.py` — carré ~997 Hz écrit dans le registre de
  VOLUME du YM à 7 979 Hz (Timer A), tonalités coupées. C'est le seul de nos étalons qui
  DISCRIMINE une synthèse horodatée d'une lecture « en direct » des registres : un flux
  continu (`make_dmasnd_test`) sort au même niveau dans les deux cas. Chercher la raie à
  ~997 Hz dans le WAV — son absence = modèle push non armé (cf. `setCycleClock`).
- **Base de temps** : `NEOST_QDELTA_DIAG=<seuil>` imprime, à chaque entrée de `Cpu68k::run`,
  l'écart busOfClock(horloge CPU) − `sched.now()` quand il atteint `<seuil>` (récap tous les
  100000 runs). C'est la sonde de non-régression de l'item « [BL3] Cycles volés hors de
  l'horloge de l'ordonnanceur » (cycles volés par le blitter non facturés à l'ordonnanceur,
  cf. `docs/HATARI_DIVERGENCES.md`). ⚠ Ce delta vaut 40 en régime NORMAL — décalage de RESET
  (`Moira::reset` lit SSP/PC avant le démarrage de l'ordonnanceur),
  constant, absorbé au 1er IACK, SANS rapport avec le blitter. Ce qu'on traque est un
  ESCALIER (136, 272, … 1088 avant le correctif). Inerte si la variable n'est pas posée.
- **IACK** : `NEOST_IACK_DISP=1` donne la fréquence des IACK où un événement était échu. Inerte sans la
  variable. Inventaire des verrous `NEOST_*` : `tools/env_locks.json` (garde `tools/check_env_locks.py`) ;
  verdicts face à Hatari, à ne pas refaire (`NEOST_RAISE_WINDOW`, `NEOST_PIN_ARM`, `NEOST_VC_WAIT`,
  `NEOST_IPLFETCH`, `NEOST_SYNC_DISPATCH`) : [HATARI_DIVERGENCES](docs/HATARI_DIVERGENCES.md) § 12,
  « Verrous du cœur : verdicts ».
- **Blitter** : `NEOST_BLIT_TRACE=1` journalise chaque blit démarré.

### Options et pilotage daté

Liste complète : `neost-headless --help` (garde : `tools/check_headless_options.py`).
Options : `--cpu moira` (seul cœur, optionnel), `--machine st|megast|ste|megaste|tt|falcon`,
`--mem 256k|512k|1m|2m|2176k|2560k|4m|10m|14m` (`2.5m` = alias de `2560k` ; `10m` = TT, `14m` = Falcon), `--cart FILE`, `--disk`, `--diskb`, `--mono`, `--until-pc HEX`,
`--walk-mouse`, `--keys "STR"`, `--loopback`. **Sans `--disk`, `disks/diskA.st` est montée
d'office**, résolue depuis le répertoire courant ; ses écritures restent en RAM (le fichier
est suivi par git), une disquette nommée par `--disk` garde le write-through. Absente, le
lecteur reste vide sans échec (`drive A: empty (default disks/diskA.st not found)`) : c'est le cas
dès que le headless est lancé d'ailleurs que du dépôt ou du paquet, puisque le bureau, lui, résout
`disks/diskA.st` par rapport au BINAIRE (mesuré le 2026-09-01 en posant la phase 5 de
`tools/smoke_package.sh` ; revérifié le 2026-11-12, disquette par défaut rétablie le même jour).
Un `--disk` relatif se résout lui aussi depuis le répertoire courant, mais un média NOMMÉ et
introuvable fait **échouer** le run (code 1). Sans conséquence pour l'utilisateur (le headless est
l'outil de débogage, lancé depuis le dépôt) ; la phase 5 de `tools/smoke_package.sh` passe donc ROM
et disquette en chemins **absolus**. `--no-disk` laisse le lecteur vide :
EmuTOS attend alors le délai de la disquette absente et n'atteint le bureau que vers la
trame ~900 (~400 avec la disquette).
`--keys` et `--walk-mouse` tournent **après** les `--frames` trames (`--keys` : 4 trames par
caractère, puis encore `--frames` trames), mais **avant** tous les instruments de fin de
run : `--save-state`, `--sound-dump`, la sonde finale et `--screenshot` décrivent le même
instant, et les empreintes périodiques continuent de compter pendant ces trames. Les
points d'arrêt CPU, mémoire et DSP s'appliquent aussi pendant les séquences clavier
et souris. Les sorties de fin de run décrivent la trame où survient l'arrêt.
`--until-pc HEX` s'arrête avant l'instruction cible et rend le code 1 si la cible
reste manquée à la fin du run, y compris si un autre point d'arrêt est atteint.
La comparaison suit le masque d'adresses du processeur émulé.

`--trace-from N` exige `--trace FILE`. La trace s'ouvre au début de la trame N,
en comptant à partir de zéro, y compris pendant les trames ajoutées par `--keys`
et `--walk-mouse`. Si la trame n'est jamais atteinte, le run rend le code 1 et
préserve la trace éventuellement présente à cet emplacement.
**Valeurs d'options strictes** (2026-11-12) : trames et compteurs en décimal, adresses en
hexa (`FC0052`, `$FC0052`, `0xFC0052`), `--machine`/`--mem` dans leur liste ; une valeur
illisible sort en code 2 au lieu de valoir 0. Un média demandé et introuvable (`--disk`,
`--acsi`, `--sd1/2`, `--gemdos`, `--cart`) ou une sortie non écrite (`--scc-dump`,
`--printer`, `--console-log`, `--symbols`, `--break-sym` inconnu) rend un code ≠ 0.
`--shot-every N P` écrit `P<F>.ppm` après F trames : c'est exactement l'image de
`--frames F --screenshot`.

**Pont config GUI↔headless (`--from-cfg`).** Les bugs « seulement en GUI » viennent d'une config ≠ headless.
`--from-cfg neost.cfg` rejoue la config EXACTE du bureau (machine, TOS, mémoire, cpu, disque, cartouche, mono,
fastfdc, fpu, gemdos, acsi, entre autres clés : la liste n'est pas figée ici) ; les chemins `./../` du GUI sont
résolus vers la racine. Les options CLI placées **après** surchargent :

```sh
# Reproduire headless ce que le GUI a lancé, capturer, diff Hatari
./build/neost-headless --from-cfg neost.cfg --frames 1651 --screenshot s.ppm
python3 tools/compare_screenshot.py s.ppm tests/reference/<oracle>.png --crop active --report
```

**`--console-log FILE`** relève le texte qu'un programme écrit sur la console — l'équivalent de la
sortie d'Hatari en `--tos none` : copie de `Cconout`/`Cconws`/`Fwrite(1)` au passage du trap #1 de
la cartouche système, donc seulement avec `--gemdos`, et de `Bconout` sur CON ou l'écran
brut au trap #13. Seuls comptent les appels émis hors ROM : le GEMDOS du TOS repasse
par le BIOS (texte compté deux fois sinon) et le desktop n'est pas le programme testé.
La redirection `Fforce` est suivie comme à l'écran : vers un fichier géré par le TOS
(octet `p_devx[1]` de la basepage ≥ 0, relevé sous EmuTOS, TOS 1.04 et 2.06),
`Cconout`/`Cconws`/`Fwrite(1)` partent dans le fichier et ne sont pas relevés ; vers un
fichier hôte (le TOS n'en sait rien), seul `Fwrite(1)` l'est. Limite assumée : un
`Fforce(1, h)` de restauration avec `h` issu de `Fdup(1)` laisse `p_devx[1]` ≥ 0 et le
texte suivant est perdu — échec visible, jamais un faux succès. Usage par le banc :
[Suite de tests d'Hatari rejouée sous NeoST](docs/HATARI_AUTOMATION.md#suite-de-tests-dhatari-rejouée-sous-neost).

Pilotage daté (menus de jeux/démos) ; autres injections et mode d'emploi :
[serveur § 3](docs/SERVER.md#3-injecter-les-entrées).

- `--keys-at N "STR"` : scancodes étendus — flèches `<>[]`, Esc `=`, F1-F5 `!@#$%`, `.` et
  `|` = point et Enter du **pavé numérique** — même caractère sur tout TOS ; `--azerty` pour
  un TOS FR : A/Q, Z/W, M permutés, sinon « M » tombe en virgule dans un sélecteur GEM.
- `--joy-at N VAL` : état tenu.
- `--joy-script N "SCRIPT"` / `--joy-script-file N FICHIER` : un token = une trame, à partir de la trame N. Grammaire
  complète et raisons du choix dans [`src/util/JoyScript.hpp`](src/util/JoyScript.hpp), testée par `neost-selftest` :

  | Token | Effet |
  |---|---|
  | `U` `D` `L` `R` `F` | haut, bas, gauche, droite, feu — une trame (les minuscules `u/d/l/r/f` valent la direction) |
  | `.` | neutre, une trame (c'est le caractère de remplissage) |
  | `[UF]` `[DL]` | **combinaison** sur une trame : feu + direction, diagonales |
  | `[$88]` `[0x88]` | la même trame en masque brut (préfixe `$`/`0x` **obligatoire** : sans lui, `DF` est bas+feu, pas la valeur `$DF`) |
  | `TOKEN*N` | répète le token N fois **au total** (`R*30` = 30 trames à droite) |

  Blancs et sauts de ligne ignorés, `#` commente jusqu'à la fin de la ligne. ⚠ Un script fautif (caractère inconnu
  compris) est **refusé avant le démarrage de la machine**, avec un message. Le total est borné à 10 M de trames.
- `--mouse-at N "SCRIPT"` : L/R/U/D = ±8 px, `l/r/u/d` = idem bouton gauche tenu, `1`/`2` =
  clic gauche/droit, `.` = idle — c'est ainsi qu'on pilote Vroom : clic droit au titre, clic
  droit en course.

Bureau : la souris GEM sans capture (`desktop_mouse=1` dans `neost.cfg`, Configuration → Input →
Desktop mouse) est décrite dans
[IMPLEMENTED § Clavier, souris, joystick](docs/IMPLEMENTED.md#clavier-souris-joystick-acia-6850--ikbd-hd6301).

### Traces clavier, ACIA et MIDI

`NEOST_KBD_TRACE=1` écrit sur stderr une trace permanente de la chaîne clavier :
scancodes ST reçus de l'hôte (appui/relâchement et mode), écritures CR/TDR,
octets reconstruits au stop SCI, commandes complètes, file firmware (et rejets),
livraisons RDR ou pertes par overrun, lectures RDR et reset matériel.
Chaque ligne commence par `[kbd] cycle=N` (cycles bus 8 MHz ; échéance théorique
dans les callbacks série, même lors d'un dispatch tardif). Les lectures de statut
scrutées ne sont pas tracées. Exemple :
`NEOST_KBD_TRACE=1 ./build/neost-headless --frames 120 --keys a 2> /tmp/neost-kbd.log`.
Sans variable, la trace est inactive ; format des sauvegardes inchangé.
Les diagnostics existants restent disponibles :
`NEOST_DEBUG_IKBD=1` (commandes reçues par l'IKBD), `NEOST_DEBUG_ACIA=1` (chaque lecture
du data register $FFFC02 : valeur, file restante, cycle). MIDI : `--midi-dump FILE`
(chaque octet MIDI OUT daté du cycle 68000 → `tools/midi_compare.py`), `--midi-list`
(appareils MIDI de l'hôte) et `--midi-in-device NAME` (un clavier maître entre dans le
MIDI IN du ST ; bilan « N bytes into the ACIA » en fin de run), `--dongle
cubase3|cubase2|auto|notator` (clé Steinberg sur /ROM3 ou C-Lab, cf. `docs/EXTENSIONS.md`).

### Sondes et mode serveur

Mode piloté (`--probe`, `--probe-every`, `--hash-ram`, `--server`) : sondes, protocole, commandes de débogage et pont MCP
dans [le mode serveur](docs/SERVER.md) — [sondes](docs/SERVER.md#4-observer----probe---probe-every---hash-ram),
[spécification du protocole](docs/SERVER.md#spécification-du-protocole-pour-écrire-un-client),
[commandes de débogage](docs/SERVER.md#commandes-de-débogage).

À retenir ici : les sondes lisent par `peek8`, **sans effet de bord** (l'espace I/O se lit `$FF`), alors que
`--dump-at` lit par `bus.read8` (effets de bord MMIO compris) : § 4 et § 8. L'équivalence de `--server`
(`src/headless/Server.cpp`) avec la boucle `--frames` est un verdict du palier `fast`
(`tools/run_server_equiv.py`, mutation-testé) : § 5. Oracle différentiel NeoST↔Hatari `tools/drive_oracle.py`, qui
exige `tools/hatari_neost_oracle.patch` appliqué à `extern/hatari` : § 9.

### Format de trace

La séquence de PC est le signal de diff :
```
FC0030: bra     $fc004e
>>> IRQ niveau 6, vecteur $45        (Timer C du MFP)
```

### Recettes : cartouches de diagnostic, `--loopback`, `trace_diff`, oracles Hatari

- **Cartouches de diagnostic** (`carts/*.bin|img`, magic `$FA52235F`) : exécutées au reset,
  elles écrivent leur rapport sur le **port série RS-232** (`$FFFA2F`), vidé en fin de run.
  C'est LE moyen de savoir quel sous-système échoue. Bon `--machine` (ST_Diagnostic→st,
  STE_Test→ste, MegaSTE→megaste) ; `--keys "O"` pilote le menu (`O`=ROM, `Z`=tests, `Q`=tout).
- **`--irq` indispensable** pour les bugs d'interruption (sinon le saut vers un vecteur est
  invisible). `grep '>>> IRQ' t.txt`.
- **`--loopback`** : branche les connecteurs de bouclage (MIDI/Serial/SCC/Printer-Joystick),
  APRÈS l'injection `--keys` — sinon l'écho du rapport série console reviendrait en réception
  et casserait la détection clavier. Avec les injections DATÉES (`--keys-at`/`--scancode-at`),
  le branchement se fait après la DERNIÈRE injection ; si le test démarre sitôt le Return
  avalé (test S lancé seul), **`--loopback-at N`** fixe la trame exactement.
  L'ACSI (test J/H) n'a PAS besoin de `--loopback`.
- ⚠ **« No loopback connector » dans `--serial-dump` ne prouve RIEN** : la routine série des
  cartouches Field Service émet le MESSAGE D'ERREUR COMME DONNÉES DE SONDE (chaque caractère
  doit revenir par le bouclage) — la chaîne apparaît donc même quand le test PASSE. Verdict
  fiable : l'écran (« Pass ») ou l'absence de « Fail at cycle » dans le dump.
  [C] MegaSTE_Diagnostic v1.5 (sha256 352d4b87…), `$FA2C34-$FA2C46` : `move.w #1000,d7`, `lea $FAC57C,a5`
  (la chaîne « No loopback connector »), `bsr $FA2DB0`, puis `tst.b $0676.w` et `bne $FA2D54`. La routine
  `$FA2DB0-$FA2E10` écrit chaque octet jusqu'au zéro final dans l'UDR du MFP (`$FFFA2F`), attend le bit 7 du RSR
  (`$FFFA2B`), relit l'UDR et compare. Les motifs `$55 $AA $00 $FF` de `$FAC594` passent ensuite par la même routine
  (`$FA2C50-$FA2C6A`). [F] Même comportement supposé pour la cartouche ST v4.4 : à trancher par le même désassemblage.
- **Test J (Hard Disk W/R)** : image ACSI ≥ ~22 Mo (l'exerciseur lit la LBA 40732 en
  supposant le disque interne 48 Mo d'époque — sur 16 Mo, « Command error » est un CHECK
  CONDITION légitime ; [C] MegaSTE_Diagnostic v1.5, sha256 352d4b87…, `$FA737A`, `$FA73C4` et `$FA75EC` :
  `move.l #$9F1C,$0BD4.w` ou `$0BD8.w`, à côté de `move.w #600,$0BD2.w` et `move.w #68,$0BD0.w` ou `$0BE0.w` ;
  40 732 = 599 × 68 ; [E] le disque de 48 Mo n'a pas de source ; [F] ces constantes font plutôt 600 cylindres de
  68 secteurs, soit 40 800 secteurs ou 20,9 Mo : à trancher par le désassemblage complet du test J, de `$FA7342`
  à la routine de commande `$FA781A` ; [B] MegaSTe Service Manual § 3.4.4.18 : « writing and reading one complete
  track of the hard disk »). **Test D (DMA Port)** : exige le boîtier DMA du kit Field Service
  ([B] Atari MegaSTe Service Manual § 3.4.4.11, techpubs `PGSTREAM/MEGASTE/MEGASERV.TXT`, sha256 255b1a59… :
  « written to the RAM on the port test fixture via high speed DMA ») —
  émulé par **`--dma-fixture`** (cible ACSI 0 à un octet de commande `((count-1)<<6)|$10/$08`,
  exclusif d'un disque réel sur la cible 0) ; sans lui, échec D0/D1/D3 FIDÈLE (Hatari n'a
  pas le boîtier et échoue pareil). **Test F formate la disquette A** :
  toujours passer des copies sacrificielles `--disk`/`--diskb`
  ([Les images disquette ne sont plus modifiées par les runs](docs/TEST_SOFTWARE.md#--disk-ro--images-disquette-en-lecture-seule-pendant-un-essai)).
- **Sensibilité à `--mem`** : un même diag peut échouer différemment selon la taille RAM →
  révèle un bug de décodage MMU (`mmuTranslate`).
- **Garde double bus fault** (`Cpu68k.cpp`, `CpuState::inBusError`) : un code en vrille fautait en
  boucle → segfault hôte. On halte désormais le CPU comme un vrai 68000 (Moira
  `flags|=HALTED`, cf. `faultOrHalt`). Si EXIT≠0 réapparaît, vérifier cette garde.
- **`tools/trace_diff.py`** : aligne une trace NeoST et une trace Hatari du même ROM/disquette
  sur un PC commun et localise la première divergence (flux PC + registres) :
  ```sh
  ./build/neost-headless <TOS> --machine st --no-disk --frames 200 --trace neost.txt --regs --irq
  SDL_VIDEODRIVER=dummy hatari --machine st --trace cpu_disasm,cpu_regs --trace-file hatari.txt --tos <TOS> --run-vbls 200
  python3 tools/trace_diff.py neost.txt hatari.txt --align-pc FC0030 --regs
  ```
  Même comparaison sur un jeu, N trames des deux côtés, avec deux copies du même disque :
  ```sh
  # Hatari (référence) headless — cf. docs/HATARI_AUTOMATION.md
  SDL_VIDEODRIVER=dummy hatari --machine st --monitor rgb --sound off \
    --tos <TOS> --disk-a <copie-hatari.st> --trace cpu_disasm,cpu_regs --trace-file hatari.txt --run-vbls N
  # NeoST
  ./build/neost-headless <TOS> --machine st --frames N --disk <copie-neost.st> --trace neost.txt --regs --irq
  # Première divergence du flux et des registres
  python3 tools/trace_diff.py neost.txt hatari.txt --align-pc FC0030 --regs
  ```
  Les PC de `--align-pc` et `--periods` acceptent un à huit chiffres hexadécimaux,
  avec ou sans préfixe `0x` ou `$`. L’alignement précède les deux modes de comparaison.
  `--regs` et `--allow-prefix` concernent le flux d’instructions et sont refusés avec
  `--periods`. Une erreur d’option renvoie le code 2.

  `--periods PC…` compare la période dominante entre visites consécutives du même PC.
  Pour chaque repère, il faut au moins deux visites de chaque côté, toutes datées
  dans un ordre strictement croissant. Le verdict vaut `ABSENT` si la période manque,
  `INVALID` si l’horloge est incomplète ou incohérente, `TIE` si plusieurs périodes
  arrivent en tête à égalité et `DIFF` si les deux modes diffèrent. Seul un `OK`
  pour chaque repère rend le code 0. La période dominante peut masquer une IRQ perdue.
  Voir [la comparaison temporelle](docs/HATARI_AUTOMATION.md#comparaison-temporelle-des-irq)
  pour le suivi de la phase cumulée et [la précision cycle](docs/CYCLE_ACCURACY.md)
  pour l’interprétation des écarts face à Hatari.

  Les 100 cas synthétiques de `python3 tools/check_trace_cases.py` se lancent sans ROM
  et font partie de `python3 tools/run_all.py --tier full --step test-timing-oracle`.

  **Harnais différentiel de cycles** : même diff, avec une colonne de cycle absolue des deux côtés. L'oracle épinglé
  et la façon de le lancer sont dans [docs/HATARI_AUTOMATION.md](docs/HATARI_AUTOMATION.md) ; la commande d'origine
  utilisait `/opt/homebrew/bin/hatari`, `/tmp` et `HOME=/tmp/hatari_home` — ne pas reprendre le `HOME` déplacé.
  ```sh
  python3 tools/make_poll_test.py poll.st
  # NeoST — colonne cycle absolue (opt-in : la trace par défaut reste identique à l'octet sans la variable)
  NEOST_TRACE_CYC=1 ./build/neost-headless roms/tos102uk.img --disk poll.st \
      --machine st --mem 512k --frames 150 --trace neost.txt 2>/dev/null >/dev/null
  # Hatari — colonne cycle absolue (CyclesGlobalClockCounter)
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy hatari --machine st --tos roms/tos102uk.img --monitor rgb \
      --disk-a poll.st --sound off --fast-forward on --confirm-quit off --statusbar off --frameskips 0 \
      --alert-level fatal --run-vbls 150 --trace cpu_disasm,cpu_video_cycles \
      --trace-file hatari.txt >/dev/null 2>&1
  # Différentiel : périodes par PC-repère (robuste au split de flot)
  python3 tools/trace_diff.py neost.txt hatari.txt --periods 173C 1742
  ```
  - `NEOST_TRACE_CYC=1` (`src/core/Tracer.cpp`) → préfixe `cyc=<horloge absolue>` (= `busClockNow()`, analogue du
    `CyclesGlobalClockCounter` d'Hatari).
  - Repères du poll-test : `173C` = `bra.s self`, `1742` = lecture de `$8209` par le handler HBL.
  - Sortie des traces Hatari : `--trace-file` (l'option employée ici et dans docs/CYCLE_ACCURACY.md).

  Pour un jeu, les deux traces d'une fenêtre de trames, mêmes entrées que son parcours :
  `tools/make_ref_traces.py` (recettes `tests/traces/ref_traces.json`, sorties hors dépôt
  sous `build/ref-traces/`) → `docs/HATARI_AUTOMATION.md` § Traces de référence.
- **Comparaisons temporelles IRQ** : `python3 tools/run_timing_oracle.py` (timers MFP, son
  DMA STE, rafales DMA disquette, blitter HOG/partagé ; palier `full`) →
  [Comparaison temporelle des IRQ](docs/HATARI_AUTOMATION.md#comparaison-temporelle-des-irq).
  Mega STE à 16 MHz : `python3 tools/run_megaste_bus_oracle.py` (CPU et cache) et
  `python3 tools/run_megaste_blitter_checks.py` (blitter et IRQ) →
  [CPU et cache MegaSTE à 16 MHz](docs/HATARI_AUTOMATION.md#cpu-et-cache-megaste-à-16-mhz) et
  [Blitter et IRQ MegaSTE](docs/HATARI_MEGASTE_AUDIT.md). Ouvert : TODO.md, item « Résidu
  blitter/IRQ Mega STE 16 MHz ».
- **Suite de tests d'Hatari** : `python3 tools/run_hatari_suite.py` (palier `full`) →
  [Suite de tests d'Hatari rejouée sous NeoST](docs/HATARI_AUTOMATION.md#suite-de-tests-dhatari-rejouée-sous-neost).
- **Lancer un programme sans souris** : `neost-headless <rom> --disk X.st --auto 'A:\PRG.PRG'`
  (INF virtuel façon Hatari `--auto`, TOS ≥ 1.04/EmuTOS ; chemin sans lecteur → `C:\`).
  Un programme qui écrit sur sa disquette la modifie : ajouter `--disk-ro`.
- **Registre des contrôles du palier `fast`** (TODO.md, item « A38 — tenue du registre ») : `tools/fast_guards.json`
  inscrit chaque étape avec son dernier déclenchement RÉEL ; `run_all.py`
  refuse une étape non inscrite, affiche le mur du palier et les contrôles
  muets depuis 180 jours. Consigner un vrai déclenchement dans le commit qui
  corrige le défaut.

## Débogueur du bureau : démarrer sur une scène, dispositions

Relancer une scène sauvegardée avec une routine fraîchement assemblée, et s'arrêter dessus :

```sh
./build/neost --load-state scene.state --symbols fx.sym --load 30000:fx.bin --break my_fx --stop
```

Ordre appliqué à la fin d'`appInit` (`gui/AppInit.cpp`, `applyDebugLaunch`) : symboles, état
(`--load-state`, même réglage de machine que l'état ; le wakestate de l'état est adopté comme
pour les emplacements), binaires (`--load ADDR:FICHIER`, répétable, écrits en RAM seulement par
`paint::BusMemory`, caches du 68030 et du Mega STE vidés), points d'arrêt d'exécution
(`--break`, répétable), puis `--stop` (pause, débogueur au focus). Une adresse est hexadécimale
(`$30000`, `0x30000`, `30000`) ou un symbole ; un symbole connu passe avant une lecture
hexadécimale ambiguë (`add`), `$` ou `0x` forcent l'adresse (`core/DebugLaunch`). Un fichier
absent arrête avant la fenêtre (code 2) ; un état refusé ou un octet hors RAM est dit sur le
terminal (`[debugger] …`) et dans la barre du bas. À l'arrêt, `--heat-at 0 …` pilote quand
même l'interface (le harnais compte alors les trames de l'interface).

Dispositions : Window ▸ Layout ▸ Save layout as..., rappel par le nom, Delete layout, Previous
layout (aussi dans la palette, Ctrl+Alt+K). Fichiers `layouts/<nom>.layout` à côté de
`neost.cfg` (sous harnais, dans le dossier temporaire du harnais) : en-tête `NeoST layout 1`,
`name=`, une ligne `panel=` par fenêtre ouverte, puis `[imgui]` et le texte d'ImGui
(`gui/UserLayouts`).

### Éditer, assembler, plusieurs vues, profiler, revenir en arrière, DWARF

Tout est à l'arrêt, hors état sauvegardé, et passe par `writeDebugBytes` (`gui/DebugWindows`)
pour écrire : RAM seule (`paint::BusMemory` → `Bus::pokeRam8`, caches vidés), tout ou rien,
refus en ROM, cartouche, E/S ou trou ; si les octets touchent `[PC, PC+4)`, la file de
prélecture est relue (`Cpu68k::debugSetPc`, sans cycle de bus : IRD et IRC par `read16Dasm`).
Journal verbeux : `[debugger] wrote N byte(s) at $…`, `write refused: …`, `set D0=$…`.

- **Mémoire** : clic sur un octet (cellules `##hxL_C` et `##asL_C`, ligne L, colonne C), ou
  Entrée sur l'octet choisi ; Entrée écrit et passe au suivant, Échap annule.
- **Registres** : double-clic (ou Entrée) sur la valeur ; `core/DebugExpr` lit `$hex`, `0x`,
  `#décimal`, `%binaire`, un registre (`a0` est le registre, `$a0` l'adresse), un symbole,
  `[expr]` (long lu sans effet de bord), `+`, `-`, parenthèses.
- **Assembleur** : ligne du listing, clic droit « Assemble here... » ou touche A ; syntaxe du
  désassembleur (`(d,PC)` = déplacement), plus `d(An)`, `cible(PC)`, `dc.b/w/l`, nombres
  Motorola (décimal nu). 68000 seulement. Sous la PMMU, l'adresse est traduite avant
  l'écriture. `[debugger] assembled N byte(s) at $…: TEXTE`.
- **Vues** : Tools › New memory view / New disassembly view (`openExtraView`, gui/Panels) ;
  `App::memViews` et `dasmViews`, panneaux `memory2-4` et `disasm2-4` ; champ Follow réévalué à
  chaque trame. Les dispositions écrivent une ligne `view=memory2 ADRESSE EXPRESSION`.
- **Profileur** (`gui/ProfilerWindow`) : `Cpu68k::setProfiler`, attaché par `runDueFrames`
  fenêtre ouverte et mesure en cours seulement ; à chaque annonce d'instruction (même test que
  le Tracer et la carte de chaleur), l'écart d'horloge du cœur depuis l'annonce précédente va
  à l'instruction précédente (attentes, entrée d'IRQ, STOP compris). La carte de chaleur ne
  servait pas : ni cycles, ni adresse logique. `[profiler] stopped: N instructions, C cycles`.
- **Step Back** (Maj+F7, Ctrl+Maj+Espace) : `core/StepBack`, cf. son en-tête. Ancrage
  (`saveState`) à chaque sortie de pause, débogueur ouvert ; rejeu par `stepInstruction`
  jusqu'à la position présente (horloge du bus, PC), contrôle de l'état du CPU et de la RAM,
  puis K-1 pas. La synthèse du son n'est pas comparée : sur le bureau elle suit l'anneau de
  l'hôte. Entrées de l'hôte (`Machine::keyEvent`, `mouseEvent`, `setJoysticks`, `setStePads`,
  `setStePadAnalog`, `setParallelJoysticks`) relevées par `Machine::setInputTap` avec
  l'horloge du bus, rendues au rejeu par `applyHostInput` (sans le crochet) à la première
  frontière d'instruction qui l'atteint : un frontend qui en ajoute doit passer par `Machine`,
  pas par `ikbd`/`bus` directement. Disques durs : `Machine::setDiskUndo`/`diskUndoMark`/
  `diskRollback`/`diskRestore`/`diskSettle` (images : `io/ImageUndo`, touché avant chaque
  `fwrite` d'Acsi et d'UsbDevice ; GEMDOS : `hostJournal*`), branchés débogueur ouvert
  seulement. Refus, présent rendu, si le rejeu diverge (MIDI, réseau, périphérique en temps
  réel) ou si un journal ne couvre pas le disque. `[debugger] step back to pc=$… (N
  instructions replayed, …)`.
- **DWARF** : `--symbols prog.elf` (bureau et headless), outil Symbols ; `fichier:ligne` dans
  le listing à l'instruction où la ligne commence (plusieurs lignes à la même adresse : la
  dernière, comme addr2line) ; objet relogeable (ET_REL) : sections chargées posées bout à bout
  (contenu puis NOBITS, alignées), `.rela.debug_line` appliquée (R_68K_32). ELF réels de
  m68k-elf-gcc et vasm dans `tests/elf` (`build.sh` les refait) ; `SymbolTable::lookup` résout
  `fichier.c:ligne` (nom seul ou fin de chemin ; ligne sans code → la suivante), donc
  `--break`, `--break-sym`, la liste des points d'arrêt et Go to l'acceptent.

Bancs : `testDebuggerTools` (neost-selftest) ; parcours `debugger-edit`, `debugger-assemble`,
`debugger-views`, `profiler`, `debugger-stepback`, `debugger-dwarf`, `debugger-dwarf-gcc` de
`tools/run_gui_windows.py` (`NEOST_GUI_SHOTS=dossier` y garde les captures).

### Inspecteur du faisceau (`gui/BeamInspector`, `core/BeamInspect`)

Developer ▸ Beam inspector, en onglet de l'écran ST. Il OBSERVE : `Shifter::setWriteLog` n'attache
le journal (`core/VideoWriteLog.hpp`) que fenêtre ouverte (`AppLoop.cpp`, `runDueFrames`) ; fermé,
un test de pointeur nul par écriture de registre vidéo. Le journal lit l'horloge vive et le PC,
n'avance rien ; `testBeamInspect` le vérifie sur ST, STE, TT et Falcon (empreintes et état
sauvegardé identiques avec et sans journal). Pixel ↔ faisceau : convention du tracé
(`renderGlueFrame`), pas le retard mesuré du Shifter. Les lignes au-delà du faisceau gardent
l'état de la trame précédente (grisées). « Run to this beam position », Next line/frame/VBL :
pas d'instruction à l'arrêt (`beamRunStep`, au plus 250 000 par trame de l'interface), arrêt sur
un point d'arrêt d'exécution armé (sans sa condition) ou une surveillance. Journal verbeux :
`[beam] … -> frame F line L cycle C`, `[beam] stop (reached) …`.

## Carte de chaleur des accès mémoire (`core/HeatMap`, `core/HeatMapView`, `gui/HeatMapWindow`)

Outil d'observation : qui touche quelle cellule de la mémoire, comment et quand. Il n'est
**pas** un état de la machine : aucune sérialisation, aucune lecture à effet de bord,
aucun appel à l'émulation.

### Carte de chaleur : modèle et régions

Une **cellule** est un mot de 16 bits (`HeatMap::kCellShift` = 1 ; l'API
prend des octets, passer à l'octet ne change que cette constante et les tests qui
comptent des cellules). Quatre **types** : lecture et écriture de données par le CPU,
exécution (l'instruction retirée, datée de sa première adresse ; les prélectures ne
sont pas des lectures), et **maître** (blitter, DMA disque, son DMA, transfert hôte par
pointeur). **Régions** indexées physiquement : ST-RAM (`Bus::ram`, un miroir MMU allume
la même cellule), TT-RAM ou Fast RAM du Falcon 68040, ROM TOS, cartouche et E/S
(`$FF8000`, plus le port IDE du Falcon à `$F00000`). La vue range la mémoire en
**grille de tuiles** (`hv::makeLayout`) : une tuile par bloc de 1 Mio de ST-RAM, une par
bloc de TT-RAM (1 Mio, ou k Mio sur k lignes de large au-delà de 16 Mio : au plus 16
tuiles ; la ST-RAM est alors groupée par blocs de k Mio aussi, de même largeur, un bloc
partiel étant moins haut, et montrée si l'un de ses Mio l'est), puis la tuile ROM / cartouche / E/S, dont la largeur de ligne propre approche la
hauteur d'une tuile d'1 Mio. Les tuiles se suivent par adresse, de gauche à droite puis
d'étagère en étagère dans le sens de l'axe ; le nombre d'étagères est celui qui donne la
plus grande échelle isotrope dans la forme de la vue (rangées à nouveau quand la fenêtre
change de forme, au cadrage complet seulement). Une bande d'en-tête par étagère reçoit les
titres ; l'axe des adresses suit la tuile survolée, sinon sélectionnée, dont le cadre
s'éclaircit. Les adresses physiques restent après filtrage des blocs. Les espaces P/X/Y du DSP relèvent du DSP56001, hors du bus CPU suivi ici.
Une page de 4 Ko porte la date de chaque cellule par type et la date la plus récente de la page,
ce qui laisse sauter les pages froides. **Horloge** : celle du faisceau
(`Scheduler::liveNow`, cycles >> 9, environ une ligne) ; pas de décroissance stockée,
l'intensité se calcule à l'affichage depuis l'âge. Reset, reconfiguration et **tout**
chargement d'état (retour arrière compris, plus tôt ou plus tard) ouvrent une nouvelle
époque et effacent la carte (`Cpu68k::heatNewEpoch`) ; une horloge qui recule aussi.
**Exec** : la longueur d'une instruction vient du désassembleur appliqué à l'opcode
EXÉCUTÉ (code réécrit après sa prélecture : l'opcode prélu remplace le mot en mémoire,
rien n'est mis en cache) ; sur 68030 le cache des longueurs compare aussi les mots
d'extension. Un mot ou un long désaligné du 68030 compte la cellule de son premier
octet. Les **observations de l'hôte** ne sont pas des accès : l'observateur de TRAP et
la capture de console de `--console-log`, `--dump-at` passent sous `Bus::HeatPause`
(sondes, serveur et pointeur du bureau lisent par `peek`). Pendant qu'une instruction est
garée par un blit (`Machine::rollFrameInInstruction_`), un accès de l'hôte est un maître
hôte, pas une donnée du CPU (`Cpu68k::yieldToHost`). La **couche détail** (comptes, PC du
dernier lecteur et du dernier écrivain, source du dernier maître) n'est allouée que
sur demande : mode *Cumulative*, inspecteur ouvert, `--heatmap-top`.

### Carte de chaleur : crochets et coût nul détachée

`Bus::setHeatSink` ferme les chemins rapides inline
du CPU (`cpuFastLimit` à 0, fenêtre ROM vide) : tout accès passe alors par
`read8Slow`/`write8Slow`, seuls à tester la carte. Détachée, aucun test n'est ajouté
aux chemins rapides. Les cycles vidéo et DMA gardent `mmuFastLimit`, jamais fermé ; le
son DMA et les DMA disque se notent chez leur appelant. **Neutralité** : `neost-headless
--arch-hash-every 10` sur 600 trames donne les mêmes 60 empreintes avec et sans
`--heatmap`, EmuTOS 192 Ko (ST) et 256 Ko (STE), TOS 1.04 (ST), TOS 2.06 (Mega STE),
TOS 3.06 (TT), et mêmes sondes RAM sur Falcon (TOS 4.04) ; sans carte ni watchpoint, mêmes
empreintes et même débit qu'avant elle. Coûts : attachée ≈ ×1,55 sur le temps d'émulation,
fermée ×1,00 (mesures : [performances](docs/PERFORMANCE.md)).

### Carte de chaleur : cycle de vie de la fenêtre (`core/HeatSession.hpp`)

Carte attachée tant que la
fenêtre est réellement dessinée ; repliée, onglet caché, borne ou plein écran =
détachée mais gardée, puis effacée au réaffichage (une carte trouée ne passe pas pour
vivante) ; fermée = détachée et libérée. `heatMapWindowSync`, appelé à chaque tour de
boucle, constate l'absence de dessin.

### Carte de chaleur : dessin (`core/HeatMapView`)

Testé par `tests/heatmapview_logic.cpp`. Niveaux par
type depuis les dates (ou les comptes), réduction sur les dates quand une cellule fait
moins d'un pixel, composition limitée à la partie visible et **incrémentale** (seules
les rangées qui lisent une page changée), puis une composition complète toutes les
~2 s pour le fond. À l'écran haute densité, composition à la résolution du framebuffer
(`hv::scaledTransform`). Inspecteur : les plus sollicitées par `hv::HotList`, 32 pages
par trame, liste publiée à la fin d'un parcours ; minicarte, historique et plages par
`placeMinimap`, `NavHistory`, `spanCells`/`summarizeRange`.

### Carte de chaleur : sauts vers la mémoire et le désassemblage

Menu contextuel, double-clic, Entrée ou inspecteur posent `App::gotoMemReq`
ou `App::gotoDisasmReq` ; la vue mémoire (`drawHexViewer`, toute adresse CPU lue par
`Bus::peekMapped8`, E/S « -- ») et le débogueur (« Follow PC » pour revenir) les
consomment et s'ouvrent si besoin.

### Carte de chaleur : surveillance (watchpoints de plage)

Le menu contextuel d'une cellule propose les entrées du clic droit
du débogueur (`breakMenu` : « Break on execute », « Break on read / write / read or
write » du mot, « Add to Watch ») ; celui d'une plage, son sous-menu « The range »
(mêmes types sur toute la plage, « Add to Watch »). Comme les boutons R / W / RW / Off
de l'inspecteur (`heatSetWatch`), tout passe par la **liste unique** `App::breaks`
(désactivation, compteur, laisser passer N, condition, raison de l'arrêt), qui arme un
**watchpoint de plage** du débogueur (`Cpu68k::setWatchRange`, liste `WatchRanges`
du patch Moira, `extern/moira/NEOST_VENDOR.md`) : lecture, écriture ou les deux,
taille quelconque, une comparaison d'intervalle par accès, arrêt après l'instruction
comme les gardes d'un octet. Le flux d'instructions ne déclenche pas une plage ; une
donnée relative au PC, le mot lu en trop par MOVEM, une lecture MOVES en espace
programme et la lecture d'un vecteur d'exception, si (`Moira::instrStreamRead`). Seuls
les accès du **CPU** sont vus : le blitter et les DMA (disque, son, SCSI) ne déclenchent
ni plage ni garde. Les adresses sont **normalisées** comme le Bus les décode
(`Bus::normalizeAddress`, crochet `Moira::watchAddress`) : $FFFF8240 et $00FF8240 sont
le même octet sur TT et Falcon, l'image ST du TT en $FF000000 la même RAM ; le message
d'arrêt montre l'adresse réellement émise. Une plage qui reboucle ou sort de l'espace
d'adressage (`FFFFF0-1000010` sur un bus de 24 bits, à cheval sur $FF000000 sur TT) est
refusée, au GUI comme par `--watch` : la scinder. `hv::watchSpans` donne les
intervalles CPU (deux quand la plage franchit la moitié de la cartouche relogée). La
plage apparaît dans la liste du débogueur, qui accepte la même saisie que `--watch`
(`core/WatchSpec.hpp` : `ADDR`, `LO-HI`, `LO-HI:r|w|rw`) et l'efface par sa croix.
Débogueur arrêté (pause, pas, point d'arrêt, watchpoint) : la boucle du GUI valide
l'instruction en attente de retraite (`heatFlush`), une seule fois.

### Carte de chaleur : clavier

Les autres fenêtres du débogueur ne retiennent une touche que pendant une
saisie (`WantCaptureKeyboard`, consulté par `onKey`), et un champ n'entre en saisie que
cliqué : hors saisie, la boucle annule le saut de Tab vers le premier champ de la fenêtre au
premier plan (`NavMoveRequestCancel` après `NewFrame`, `AppLoop.cpp`), sans quoi Watch,
inspecteur ou configuration gardaient ensuite le clavier (parcours `watch-keyboard`). La carte décide **par touche, dans
`onKey`**, au moment où elle arrive (`heatMapClaimsKey`) : pointeur sur la carte → C,
flèches (Alt+←/→ compris), + / =, −, Home, Échap, Entrée sont à elle ; Ctrl+G est à
elle si la fenêtre est survolée ou focalisée ; Échap ferme un menu ouvert de la
fenêtre sans rien d'autre (`heatCloseMenus` : la navigation clavier d'ImGui étant
coupée, Échap ne fermait rien) ; tout le reste, et tout dès que le pointeur quitte la carte,
va au ST sans clic. Les touches imprimables sont reconnues par le **caractère** que la
disposition hôte leur donne (`stkeys::hostKeyName`, le `glfwGetKeyName` qui sert déjà
au scancode ST ; `hv::mapKeyForChar`), pas par leur position QWERTY : « + » et « − »
de l'AZERTY Mac (touches US `/` et `=`) ou PC (`=` et le 6) marchent ; le ST garde le
scancode que `scancodeFor` donne à toute touche. Une touche prise ne part pas au ST et la fenêtre ne réagit qu'aux
touches prises (`App::heatKeyQueue`) : jamais de double effet. Seule exception assumée :
la touche Ctrl de Ctrl+G part au ST à l'appui, avant qu'on sache qu'un G suivra. Souris
capturée par le ST : tout au ST. L'émulation joystick au clavier se coupe aussi tant que
le pointeur est sur la carte (elle lit les flèches par `glfwGetKey`, pas par `onKey`).
Une **répétition** (touche tenue) appartient à qui a pris l'appui
(`App::heatKeyPressOwned`) : une flèche tenue pour le ST ne déplace pas la sélection
quand le pointeur entre dans la carte, une flèche prise par la carte n'agit plus hors
d'elle et n'arrive jamais au ST.

### Carte de chaleur : molette et trackpad

Zoom continu `1,25^delta` autour du pointeur : les deltas
fractionnaires d'un trackpad et leurs rafales inertielles zooment par petits pas,
point sous le pointeur fixe. Le défilement **horizontal** fait un panoramique (48 px
par cran), sans zoomer. La vue mémoire accumule les fractions (`hv::wheelRows`). Une
valeur non finie (NaN, infini) n'entre jamais dans la transformation (`zoomAt`,
`centreOn`, `fit`, `makeAxis` l'ignorent ou repartent du cadrage).

### Carte de chaleur : repères écrits

`hv::axisLabels` place les étiquettes de l'axe des adresses :
jamais coupées, jamais l'une sur l'autre (écart d'une ligne + 2 px), celle du repère
d'abord ; `hv::placeTag` rentre un nom de région entier dans la vue (« VEC » en bas de
carte) ; la règle des décalages ne coupe pas ses étiquettes aux bords. La minicarte
relève tout accès visible à un niveau lisible et éclaircit le fond
(`hv::minimapColor`), sur un cadre gris clair, colonnes bordées, cadre de vue jaune.

### Carte de chaleur : options headless `--heatmap*`

`--heatmap FICHIER` (carte entière, même dessin que la fenêtre ; PNG si
le nom finit par `.png`, sinon PPM), `--heatmap-mode recent|cumulative`,
`--heatmap-fade N` (ces deux-là exigent `--heatmap`), `--heatmap-top N` (les N plus
sollicitées par type, même classement que l'inspecteur, `hv::hottest`) ; refusés avec
`--save-state-test` et `--rewind-test`, qui sortent avant la boucle qui écrit la carte.
Le bouton *Export* de la fenêtre écrit la même image, en PNG par défaut
(`heatreport::writeHeatImage`) : `.png` ou `.ppm`, « .png » ajouté à un nom sans
extension, toute autre extension refusée (`hv::exportType`) ; un fichier existant n'est
écrasé qu'après un second clic (*Overwrite*). L'encodeur PNG est dans le cœur
(`util/Png`, deflate à codes de Huffman fixes et LZ77, repli sur des blocs stockés,
sans dépendance) ; le selftest le relit par le décodeur stb_image du dépôt.

### Carte de chaleur : harnais `--heat-at N CMD`

`gui/HeatMapHarness.cpp`, grammaire en tête du fichier. Commandes d'état (open, float, select, opts, freeze…) et **gestes injectés** — pointeur
sur une adresse, une position, un élément ImGui par son libellé (`item`, `gui/ImGuiProbe` :
crochets « test engine » d'ImGui, `IMGUI_ENABLE_TEST_ENGINE` sur la seule cible `neost`,
appelés seulement pendant un run piloté), un onglet d'ancrage (`tab`), une fenêtre
(`inwin`, `reveal` pour faire défiler jusqu'à une liste) ; molette fractionnaire et
horizontale, rafale inertielle (`burst`) ; clic, double-clic, glisser, Maj + glisser,
entrée de menu et de sous-menu ; touches avec modificateurs (`primary` = Cmd sur macOS)
et disposition simulée (`layout qwerty|azerty|azerty-pc`) ; saisie ; ancrage (`dock`),
taille (`resize`, `appsize`) ; `state`, `tip` (dernière infobulle), `dockwatch`, `dump`,
`shot` ; `keydown`/`keyup`/`keyrep` (touche tenue, répétitions de l'OS), `stmargin`
(marge de l'écran ST, hors de l'image), `gl` (profondeur des piles de matrices GL et
erreurs en attente), `lit` (pixels allumés de l'image rendue). Tout argument invalide est
un « script FAILED », jamais un geste par défaut ; répétitions bornées à 3 600 étapes.
Les gestes passent par les rappels GLFW d'ImGui et par `onKey`/`onMouseButton`,
comme une vraie souris. **Run piloté = entrées physiques coupées** : rappels GLFW de
l'OS vidés, pointeur « entré » une fois pour toutes, lectures directes de l'hôte
(`hostCursorPos`, `hostButtonDown`, `hostKeyDown`, focus) rendues injectées, manettes et
émulation joystick au clavier coupées, capture de la souris (plein écran compris) sans
prise du vrai pointeur, presse-papiers en mémoire, disposition QWERTY simulée par défaut,
`neost.cfg` et `imgui.ini` gelés même sans `--run-frames`.
Pour un essai, le `neost.cfg` se pose dans `$XDG_CONFIG_HOME/neost/` (dossier jetable) et
nomme `disk=` : sans elle, le GUI monte `disks/diskA.st` du dépôt. Un champ de chemin garde
son texte après un refus (`key primary+a` avant `type`). Un pas de `--heat-at` est daté en
trames émulées : après une pause du débogueur, enchaîner les étapes à la même trame (`wait`).
La commande `noise` appelle les rappels installés comme l'OS : rien ne bouge
(`NEOST_HEAT_PHYSICAL=1` les laisse en place : le pointeur saute, une touche part au ST,
C efface la carte). `tools/run_heatmap_gestures.py` joue 118 vérifications (hors palier :
vraie fenêtre, plein écran un instant, temps réel ~45 s).

### Carte de chaleur : invariants à ne pas casser

- **Bouton central** : il ne bascule la capture de la souris par le ST qu'au-dessus de la
  fenêtre de l'écran ST — marges et ligne d'aide comprises (`App::stWindowHovered`), pas
  seulement l'image — ou hors des fenêtres ; jamais au-dessus d'une fenêtre du débogueur
  (un panoramique de la carte accrocherait la souris).
- **Pas de `DrawCallback_ResetRenderState` avec le moteur OpenGL2 d'ImGui** : il rappelle
  `SetupRenderState` et EMPILE projection et vue à chaque trame — piles pleines
  (GL_STACK_OVERFLOW), plein écran et borne noirs pour la session. La lueur se ferme par un
  rappel qui ne rétablit que le mélange, et `GlScreen::blitTexFullscreen` pose lui-même les
  matrices identité qu'il suppose (copie, sans les piles) ; le harnais vérifie les piles
  (`gl`) et le plein écran (`lit`).
- **Nœud d'ancrage « bas »** : carte détachée de ce nœud (seule fenêtre ouverte du nœud),
  ImGui fusionne le nœud vide ; `keepOffStScreen` (DockLayout.cpp) recrée le nœud sous
  l'écran, sinon le débogueur qui y était promis s'ouvre en grand en onglet par-dessus
  l'écran ST (« Show in disassembly »).
- **Écran ST caché en onglet** : son rectangle d'image n'est plus valide (`stRectValid`),
  ne pas prendre celui de l'onglet.
- **Le moteur GLFW d'ImGui relit les modificateurs sur le clavier physique** à chaque
  bouton ou touche : un harnais qui appelle ses rappels perd Maj et Ctrl.
- **Dernier PC** d'une cellule touchée avant l'allocation de la couche détail : inconnu
  (pas `$000000`).
- **Copie figée et carte vivante partagent leur époque** : la liste des plus sollicitées se
  remet à zéro au gel et au dégel.

Ce qui reste ouvert : `TODO.md`, items « Carte de chaleur ».

## Éditeur de dessin (`core/PaintModel`, `gui/PaintEditor`)

*Tools › Paint editor* écrit dans la RAM de l'Atari. Règles :

- **Écriture.** `Bus::pokeRam8`, pendant de `peekMapped8` : ST-RAM décodée par la MMU, TT-RAM ;
  jamais la ROM, la cartouche, un registre, la mémoire d'une carte graphique ni un trou
  (`Bus::ramAt` le dit à la fenêtre, qui voile ces rangées). Pas de carte de chaleur, pas
  d'attente. `BusMemory` vide les caches avant la première écriture d'un lot, avec la règle
  de `GemdosHd::flushCache` : 68030 vidé, cache de 16 Ko du Mega STE vidé comme avant un DMA
  disque (`Fdc::fifoPush`). Le 68040 de Moira est cohérent sans cela.
- **Quand.** Pendant le dessin de l'interface, entre deux `runFrame`, comme toute action du
  bureau. Rien n'est écrit si l'on ne dessine pas ; fenêtre fermée, rien ne tourne
  (`paintScreenPreview` rend `nullptr` sur une liste vide).
- **À l'arrêt.** La trame affichée n'est refaite que par `runFrame`. `paintScreenPreview` la
  recopie (dans l'interface, pas dans le Shifter) et note la valeur d'avant de chaque octet
  écrit depuis la pause. Chaque ligne présentée (`ShownLine` : adresse lue, rangée, colonne du
  premier pixel, fenêtre visible) qui contient un octet changé est repeinte seulement si la
  trame montrait pixel pour pixel son ancien contenu avec la palette d'alors ; sinon elle
  attend la reprise et la fenêtre le dit. Sur ST et STE, fenêtre ouverte, le journal de
  l'inspecteur du faisceau est attaché (`AppLoop`, observation seule) : chaque ligne vient de
  l'adresse qu'elle a lue (`VideoWriteLog::lines`), sa fenêtre et son défilement fin de
  `Shifter::inspectLine`, le repère colonne ↔ cycle de `Shifter::pixelMap`, et la palette de
  chaque colonne de `Shifter::rowPalettes` (écritures datées rejouées comme `renderGlueFrame`).
  Ligne nominale : premier pixel au début du DE moins le défilement fin, gardé s'il concorde,
  sinon la seule position concordante à 16 pixels près. Bordure ouverte : fenêtre de la GLUE
  resserrée de 8 pixels, position unique exigée. Sans journal complet (fenêtre ouverte machine
  déjà à l'arrêt), lignes déduites de la base et du pas. Parcours `paint-raster` (gomme sur
  `spec512_bands.st`), `paint-ste-scroll` (`scroll_336.st`), `paint-overscan` (`overscan_top.st`). La
  copie tombe dès que l'horloge de la machine bouge (reprise, pas à pas) ou que `Machine::timeline`
  change.
- **Adresse.** « Follow screen » prend la base latchée au début de la trame présentée
  (`Shifter::shownFrameBase` : `vc_.frameBase`, `ttFrameBase_` sur TT ; `Videl::frameBase` sur
  Falcon), pas le registre `$FF8201/03/0D`, qui peut déjà désigner le tampon de la trame
  suivante ; la géométrie vient de `screenBitmapLayout` (ST, STE, TT) ou `videlBitmapLayout`
  (Falcon), comme le Bitmap explorer ; « Lock address » garde adresse, plans, largeur et hauteur. Un
  tracé fige son image à son début ; un changement de résolution l'arrête là. La base qui
  change trois fois en 100 trames entre deux adresses est signalée comme double tampon.
- **TT et Falcon.** Plans 1, 2, 4, 8 (palette `ttBitmapPalette` ou `videlBitmapPalette`, banque
  comprise) et 16 bits RGB565 du Falcon (pas de palette : deux couleurs libres, `trueColors`). Le mode
  « smear » du TT (bit 15 de `$FF8262`) est rendu dans la vue comme à l'écran, et l'aperçu à l'arrêt
  compare et repeint chaque ligne d'un seul tenant, couleur tenue partant de la couleur 0 ([B] Manuel
  TT030 § V ; [F] remise à zéro au retour horizontal). Import et export Degas et NEOchrome : ST, STE,
  TT en basse, moyenne et haute ST, Falcon en mode compatible ST (`PaintFiles`, `stFormatRefusal`) ;
  la palette passe par `Bus::stPaletteWord` / `setStPaletteWord` (registres du Shifter, banque TT
  convertie, registres ST du VIDEL). Spectrum 512 : ST et STE. Parcours `paint-tt-256`,
  `paint-falcon-256`, `paint-falcon-truecolor`, `paint-tt-smear`, `paint-falcon-doubled`,
  `paint-falcon-rgb-80`, `paint-falcon-st-vga`, `paint-tt-export`, `paint-falcon-import` de
  `tools/run_gui_windows.py` : un programme lancé du lecteur GEMDOS (`--auto`) passe l'écran en
  256 couleurs (EsetShift `$0700`, Vsetmode `$13`) ou en vrai-couleur (Vsetmode `$14`).
- **Palette.** `Shifter::paletteChangedInDisplay` rejoue les écritures palette datées de la
  dernière trame (`colorWrites_`, depuis `frameStartPalette_`) et ne retient que celles qui
  changent une valeur pendant les lignes affichées ; l'avertissement dure 100 trames.
- **Annuler.** Un trait = les octets changés (adresse, avant, après). Annuler ne remet un octet
  que s'il vaut encore l'« après » (rétablir : l'« avant ») ; sinon il reste et la fenêtre le
  compte. Historique : 256 traits ou 2²⁰ octets. `Machine::timeline` (reset, mise sous tension,
  reconfiguration, reprise d'état, retour arrière) et un autre modèle ou une autre taille de
  RAM le vident.
- **Clavier.** Fenêtre au premier plan : `SetNextFrameWantCaptureKeyboard`, donc aucune touche
  ne part à l'Atari (`InputCallbacks`) ; lettres d'outils, Ctrl ou Cmd+Z, Ctrl ou Cmd+Maj+Z, Échap.
  Sans le focus, la fenêtre ne lit aucune touche.
- **Tests.** `tests/paint_model_logic.cpp` (neost-selftest) ; parcours `paint-editor` de
  `tools/run_gui_windows.py` (`--only paint-editor`) : trait tiré à la souris simulée, RAM et
  écran relus à l'arrêt puis après la reprise, annuler, rétablir, touches, verrou, bouton du
  Bitmap explorer, reset.

### Import et export

`gui/PaintFiles` reçoit le fichier choisi par *Import...* ou déposé sur le bureau.
Le sélecteur tourne entre deux trames. La conversion asynchrone ne reçoit que l’image source
immuable et les paramètres. Un réglage invalide le résultat précédent. Les exports utilisent
`userFileBase` dans `pictures/` avec un suffixe en cas de collision.

- **Classique.** `util/PaintImage` lit PNG, JPEG, BMP, PI1 à PI3 non compressés et NEO.
  Les formats Atari conservent leurs index à l’ouverture. Choisir la résolution de l’écran
  pour appliquer. La fenêtre valide toute la destination puis met l’émulation en pause.
  Le modèle écrit les plans, la fenêtre applique les couleurs au Shifter. Annuler et rétablir
  comparent aussi chaque registre avec sa valeur attendue. Un programme qui repeint l’écran
  ou réinstalle sa palette à la reprise peut recouvrir l’import. Exporter avant de reprendre.
- **Spectrum.** Les 199 lignes de 320 pixels ont chacune trois palettes. Le clic droit prend
  une couleur dans l’aperçu. Le pinceau choisit le meilleur index accessible en chaque point
  sans modifier les registres des autres pixels. Les 32 derniers traits se défont localement.
  *Optimize registers* est actif par défaut à l’import RVB. Chaque registre change à deux
  abscisses qui lui sont propres. Le convertisseur évalue le gain et la perte sur tous les
  pixels qui peuvent utiliser sa couleur, puis réajuste les index si le tramage est actif.
  Décocher cette option redonne le calcul initial avec continuité entre lignes.
  En ligne de commande, `--optimize` active ce mode et fixe `--keep` à zéro sauf valeur
  explicite. Les anciennes commandes gardent leur rendu.
  Refaire la conversion annule les retouches. Pour le SPC, cocher *SPC compatible* pour
  réserver l’index 15. Le SPU Enhanced 5BIT se prévisualise mais demande une conversion
  à la palette matérielle avant création du disque.
- **Disquette.** `util/SpectrumDisk` place un programme AUTO et le SPU dans une image FAT12
  de 720 Kio. Sur machine couleur PAL, *Boot picture...* propose d’enregistrer puis de démarrer
  dessus. Redémarrer avec une autre disquette pour quitter l’afficheur. Les mots de palette
  STE conservent leurs demi-teintes. [D] Le calage de `tools/paint512/Ligne512.s` est contrôlé
  par le banc de captures ci-dessous, pas encore sur Atari physique.

Pour régénérer le programme embarqué, lancer `python3 tools/paint512/gen_prg.py` avec VASM.
Pour tester une image, ajouter `--spu chemin.SPU` à la commande du banc.

```sh
python3 tools/paint512/gen_prg.py --check
python3 tools/paint512/regle.py --out /tmp/paint512
python3 tools/run_gui_windows.py build/neost --only paint-import
python3 tools/run_gui_windows.py build/neost --only paint-spectrum
```

## Référence d’implémentation : composant NeoST ↔ Hatari

`extern/hatari/src` = une référence comparative (lue, pas compilée). Le
comportement du vrai Atari prime ; un défaut confirmé d’Hatari ne doit pas
être porté dans NeoST (grades : [CLAUDE.md § Grades](CLAUDE.md#grades)). EmuTOS
([github.com/emutos/emutos](https://github.com/emutos/emutos)) documente ce que le firmware
attend du matériel.

Correspondance fichier par fichier, par sous-système :
[Correspondance Hatari ↔ NeoST — où vit quoi](docs/HATARI_MAPPING.md). État porté,
voulu ou ouvert de chaque écart : [HATARI_DIVERGENCES](docs/HATARI_DIVERGENCES.md).

## Disque dur GEMDOS (`GemdosHd`)

Redirection des appels GEMDOS d'un lecteur virtuel (C:…) vers un dossier hôte, au
lieu d'émuler un contrôleur ACSI/IDE. Activé par `--gemdos DIR` (headless) ou, côté
GUI, par la clé `gemdos=` de `neost.cfg` (page Hard disks, dossier déposé) — `NEOST_GEMDOS_DIR` prime **le temps de la séance** (comme `NEOST_ACSI_IMG` pour `acsi=` : ni l'un ni l'autre n'est écrit dans `neost.cfg`, cf. `appconfig::persistableConfig`) ; **exclusif d'une cartouche externe** (`--cart`).
`--gemdos-ro` (clé `gemdos_ro=1`, sans interface) le protège en écriture : toute
écriture rend EWRPRO, le dossier hôte n'est pas touché.

Mécanisme (port fidèle, adapté à Moira) :

1. **Cartouche système à `$FA0000`** : `setDirectory` recopie les octets assemblés de
   `cart_asm.s` (= `cartData.c`) dans `bus.cart`. Le TOS y détecte le magic
   `$ABCDEF42` et exécute son C-INIT (`sys_init`) au boot (drapeau bit 3 = après
   init GEMDOS, avant boot disque).
2. **Opcodes « illégaux » magiques** : le code cartouche déclenche les opcodes
   `$0008` (GEMDOS), `$0009` (PEXEC), `$000A` (SYSINIT). Hatari patche sa table
   d'opcodes ; NeoST les capte DANS le gestionnaire d'instruction illégale de Moira
   (hook `illegalOpcodeHook`, `Cpu68k.cpp`) — pas avant `execute()`, sinon une IRQ
   prise juste après rejouait l'appel au `rte`. Si le PC est dans la cartouche
   (`$FA0000-$FBFFFF`) et `bus.gemdos` actif, on appelle `GemdosHd::handleOpcode`
   et Moira consomme l'opcode comme un NOP — équivalent du `CpuDoNOP()` d'Hatari.
3. **`SYSINIT`** installe le hook : sauve l'ancien vecteur GEMDOS dans la cartouche
   (`CART_OLDGEMDOS=$FA0024`, écrit DIRECTEMENT dans `bus.cart`), pose `$84` →
   `CART_GEMDOS=$FA002A`, calcule `act_pd` (osheader+`$28`) et ajoute C: au masque
   `_drvbits` (`$4C2`).
4. **`GEMDOS`** (`GemdosHd::trap`) lit le n° de fonction sur la pile (USP si appelant
   user, SSP+6 sinon), dispatche, pose D0 et les codes condition **N/Z/V** du SR que
   le code cartouche teste : Z=1 → `rte` (traité), Z=0 → ancien vecteur (TOS), V=1 →
   Pexec.
5. **`PEXEC`** : `gemPexec` fait créer la basepage par le TOS (Pexec 5/7 via la
   cartouche) puis `pexecBpCreated` charge+relocalise le PRG depuis C:
   (`loadAndReloc`) et relance un Pexec « just-go » (6/4) pour l'exécuter.

Helpers Bus : `hostRamPtr(addr,len)` (pointeur RAM contigu, traduction MMU — port de
`STMemory_STAddrToPointer`+`CheckAreaType`) et `tosVersion` (en-tête ROM offset 2).
Debug : `NEOST_GEMDOS_TRACE=1` journalise hook, traductions de chemin et appels
fichier — pour chacun le nom (`Fclose`…), le handle s'il en prend un, puis **qui l'a
traité** (`-> host d0=-37 (EIHNDL)` ou `-> TOS`, D0 inconnu avant le retour de TOS) : c'est
la ligne qui distingue « le lecteur hôte a refusé » de « le handle n'était pas à lui et TOS a
répondu ». Simplification vs Hatari : `bUseTos` toujours vrai. Le lecteur prend la première
lettre après les partitions ACSI, SCSI et IDE (Falcon), comptées par
`setPartitionCountProvider` (`Machine::installSchedulerCallbacks`). Les noms sont toujours
convertis entre le jeu de l'Atari et l'UTF-8 de l'hôte (`atariFormOf`, `GemdosHd.cpp` ;
facultatif chez Hatari). Lettre sans image ou après une partition ACSI, démarrage automatique
`--auto` :
[Disque dur GEMDOS (émulation HD façon Hatari)](docs/IMPLEMENTED.md#disque-dur-gemdos-émulation-hd-façon-hatari).

## Pièges matériels (vérifiés en debug)

- **Big-endian** : assembler les mots octet par octet (`read16` etc.).
- **Bus error = WHITELIST, pas blacklist** (règle et protection superviseur :
  [Le Bus](#le-bus)) : `move.w $FF8204` marche mais `move.b $FF8204` faute. Les octets PAIRS
  du MFP (`$FFFAxx`) fautent (registres aux adresses **impaires** uniquement : `$FFFA01`,
  `$FFFA03`…). [D] Hatari `ioMemTabST.c:117-119` et `ioMem.c:284` @ 36a8acf0.
- **MegaSTE 16 MHz** : l'ordonnanceur reste en cycles BUS 8 MHz ; seul `Cpu68k` convertit
  (×2 sous `$FF8E21` bit1). Un accès bus SANS hit du cache ne va PAS plus vite à 16 MHz :
  RAM ST cadencée par les créneaux du bus, ROM, cartouche et E/S au cycle de bus de 8 MHz
  aussi (cf. `willAccessBus`/`readMste16Mhz`, `Cpu68k.cpp`) ; seul un hit du cache de 16 Ko l'écourte.
  [A] rapporté : exxos, GEMBench 6.08, `SETS/MSTEB16.GB6`, `MSTEB8.GB6` et `MSTEB16C.GB6` de `GB608B31.zip`
  (sha256 a1c75dd2…, local, cf. `tools/run_gembench.py`) : « ROM Access » en 74,575 s à 16 MHz sans cache,
  74,590 s à 8 MHz, 37,495 s à 16 MHz avec le cache. [B] Atari MegaSTe Service Manual § 2.2.5 (techpubs
  `PGSTREAM/MEGASTE/MEGASERV.TXT`, sha256 255b1a59…) : hit « at zero wait states and without taking a cycle on the
  system bus ».
  Alignement, choix du hit, invalidation par DMA et par le blitter, qualification et écart voulu
  avec Hatari : [Blitter et IRQ MegaSTE](docs/HATARI_MEGASTE_AUDIT.md) et
  [CPU et cache MegaSTE à 16 MHz](docs/HATARI_AUTOMATION.md#cpu-et-cache-megaste-à-16-mhz).
- **VBL/HBL autovecteurs LATCHÉS** (comme Hatari, « cleared only when processed » ; [D] Hatari
  `cpu/newcpu.c:3010` @ 36a8acf0, `M68000_ClearIRQ ( nr - 24 )` pendant l'IACK ; la citation entre guillemets
  ne figure pas dans l'arbre à cette révision) :
  `CpuState::vblPending` reste armé tant que le CPU n'a pas servi l'IRQ (mask ≥ niveau). Si le SR
  ré-autorise le niveau 4 après une longue période masquée, la VBL en attente part AUSSITÔT
  vers `$70` → crash si le handler n'y est plus.
- **Vecteurs MFP** : canal = n° de source (Timer A=13, B=8, C=5, D=4, ACIA=6, FDC=7) ;
  vecteur présenté = `(VR & 0xF0) | canal`. En software-EOI (VR bit3), le handler DOIT
  effacer l'ISR sinon le canal reste bloqué. [B] MC68901 Advance Information (Motorola, janv. 1984,
  `extern/datasheets/MC68901_Jan84.pdf`, sha256 5441a092), Table 3-1 p. 3-1, Fig. 3-1 et 3-2 p. 3-2, § 3.4.3 (bit en service) ;
  ACIA sur I4 et FDC sur I5 : [B] Spéc. ST 1986 § 10, PDF p. 33 (relevé dans `io/Mfp.hpp`).
- **Bits d'entrée GPIP** (moniteur bit7, ACIA bit4, FDC bit5) forcés en lecture — ne PAS les
  laisser écraser par une écriture CPU sur `$FFFA01`.
- **bit7 GPIP = 1 → moniteur couleur** (basse rés) ; 0 → mono (haute rés). Haute rés =
  **monochrome** (blanc/noir) : la palette couleur est ignorée, sauf le bit 0 de son
  registre 0, qui donne la polarité (nul = blanc sur noir ; `Shifter.cpp`, source et écart
  avec Hatari dans [HATARI_DIVERGENCES](docs/HATARI_DIVERGENCES.md) § 2).
- **Différences de modèle** (`IoMem_FixVoidAccess*`) : le ST (Ricoh) faute là où le Mega ST
  (IMP) est « void » (`$FF8002-$FF800D`) — un des signaux qu'EmuTOS lit pour distinguer les
  machines. Le STE expose le son DMA (`$FF8900`) et le joypad (`$FF9200`) ; le ST non.
  [D] Hatari `ioMem.c:151-185` @ 36a8acf0. Le commentaire d'Hatari précise que des ST portent le jeu IMP et des
  Mega ST le jeu Ricoh : l'attribution par modèle est un choix d'émulateur.
- **EmuTOS : amorçage et type de FAT d'un disque dur.** Trois règles apprises en construisant le banc
  `usatan_netusbee` (`tools/make_usatan_hd.py`, `tools/make_usatan_test.py` ; sources EmuTOS `bios/blkdev.c`,
  `bios/disk.c`) :
  - dès qu'un disque dur existe, la **disquette n'est plus amorcée** ;
  - un **secteur racine exécutable n'est lancé que sur un disque SANS partition reconnue** (`disk_try_dmaboot`) ;
  - le type de FAT suit la **règle Microsoft** (≤ 4084 clusters = FAT12 — une partition de 2 Mo y était lue en
    FAT12, d'où la carte de 16 Mo du banc), là où Atari TOS suppose un FAT16 sur tout disque dur.

## Tester sans interrompre le bureau

`python3 tools/run_all.py --tier fast --headless` exclut les étapes graphiques et signale
leur omission. Même option pour `full`. Les étapes `game-replays`, `previous-states`
et `ikbd-menus` du palier complet fonctionnent sans interface. La dernière compare deux
captures de menu par démo avec les empreintes NeoST inspectées, avant et après stimulation
du clavier HD6301, de la souris ou du joystick. La ROM du clavier, TOS 1.02 FR et les
disquettes restent privés. Les parcours absents figurent au bilan.

Pour tester les menus, préférer le serveur X virtuel de la CI. Avec `--run-frames N`
positif et `--heat-at` ou `--no-config`, hors borne, GLFW crée une fenêtre invisible
sans focus. Avec `--run-frames N` positif ou `--heat-at`, même avec une fenêtre visible, le son de l’Atari
alimente un périphérique nul. La capture vidéo conserve sa piste audio. Les bruits du lecteur ne prennent
aucune sortie hôte, même après un changement de jeu d’échantillons. Le synthétiseur MIDI du système et les
ports MIDI de sortie de l’hôte restent fermés. Le rendu garde un contexte OpenGL
et demande encore un serveur graphique. Avec un binaire plus ancien, le même script
peut ouvrir une fenêtre sur le bureau.

## Campagnes locales ST et STE

Utiliser un dossier de sortie neuf sous `tests/out/`. Les captures et les rapports
contiennent des images privées et des chemins locaux. Ne pas les diffuser.

```sh
python3 tools/run_disk_campaign.py tests/out/boots-1 disks/stx disks/st disks/LGD --limit 140 --jobs 3
python3 tools/run_disk_campaign.py tests/out/boots-2 disks/stx disks/st disks/LGD --limit 140 --jobs 3 --baseline tests/out/boots-1/results.json
python3 tools/run_all.py --headless --tier full --step game-boots
python3 tools/run_all.py --headless --tier full --step video-sequences
```

Le premier outil parcourt les dossiers dans l'ordre donné, dédoublonne par SHA-256 et
écarte les noms reconnus comme disquettes suivantes. Les compilations comptent pour une
image disque. Chaque image est montée sur copie, sur ST avec TOS 1.04 UK et sur STE avec
TOS 1.62 UK, 1 Mio chacun. Pillow et Hatari local sont nécessaires. Quatre captures sont
prises à 300, 600, 900 et 1 200 trames. `--period` change l'intervalle. La recherche
Hatari couvre ±6 VBL par pas de deux. Dans `index.html`, chaque paire montre NeoST à
gauche et Hatari à droite. Filtrer par titre, machine ou alerte.

Les trois dernières images identiques, un dernier écran uniforme ou sombre, le marqueur
de plantage du TOS en $380 et les écarts supérieurs à 5 % demandent une relecture.
Un menu peut attendre une entrée, et le programme peut employer cette zone de RAM.
Même un accord parfait peut montrer le bureau GEM. Le rapport reconnaît deux
images exactes de ce bureau avec les TOS du banc, sans couvrir les autres dispositions. Le code de sortie signale une
comparaison incomplète, un arrêt CPU de NeoST ou une régression possible par rapport à
`--baseline` (cas disparu, autre ROM, trames différentes ou alerte nouvelle).
L'étape `game-boots` rejoue séparément les huit cas de `tests/replays/boots.json`
avec accord Hatari exact aux quatre dates et empreintes NeoST sur deux images inspectées.

L'étape `video-sequences` compare le tampon RGB complet aux empreintes de
`tests/video_sequences.json`. Les empreintes de palette, de bordures et l'indicateur
d'écran sombre aident à diagnostiquer une différence. Un changement de plan ou un
décalage peut changer le RGB sans changer la palette. Ces contrôles détectent une
régression par rapport à NeoST, sans donner de verdict matériel.

Pour examiner une scène, lancer par exemple
`python3 tools/run_video_sequences.py --only closure_ws2 --out tests/out/ws2`.
Pour constituer une référence candidate, employer `--record tests/out/candidate.json`
avec `--out tests/out/candidate`. Le fichier doit être neuf et toutes les scènes
disponibles. Examiner les images et justifier chaque mise à jour des références.
