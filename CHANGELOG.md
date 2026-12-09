# Changelog — NeoST

(c) 2026 VERHILLE Arnaud. **La chronologie** : releases, puis les chantiers datés dans
l'ordre inverse. Version courante : **0.7.3**.

- « NeoST gère-t-il X ? » → [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md) (inventaire par puce)
- « Que reste-t-il ? » → [`TODO.md`](TODO.md)

## 0.7.3 — TT030 et Falcon030 de plein droit, modèles en un clic, Linux/m68k (2026-12-09)

**Le TT030 et le Falcon030 ne sont plus expérimentaux.**

- **Modèles en un clic** (barre d’outils et page web) : 520 ST, 1040 ST, Mega ST, 520 STE,
  1040 STE, Mega STE, TT030, Falcon 030, Falcon 040. Chaque modèle démarre avec sa
  mémoire, son moniteur, ses coprocesseurs tels que livrés et son TOS d’origine s’il est
  dans `roms/`, sinon l’EmuTOS de sa taille.
- **Résolution de démarrage du Falcon** (*Configuration → Screen*) : modes réels du
  moniteur, PAL et overscan, écrits en NVRAM comme le fait *Set Video*.
- **Linux/m68k** démarre jusqu’au shell sur le Falcon030, le Falcon à 68040 et le TT030,
  avec SSH dans la machine (`linux/`, `tools/run_linux.py`, depuis les sources).
- **Imprimantes Epson 9 aiguilles** sur le port parallèle (FX-80 et six autres modèles) :
  chaque feuille devient une image PNG.
- **Fenêtre Keyboard** : vraie disposition du ST, avec ses dix touches de fonction.
- **Cœur** : Moira suit le master amont `8668f3d8`, qui intègre deux correctifs du 68040
  et de la MMU trouvés par Linux (écriture fautive, opérande à cheval sur deux pages).
- **README réécrit** pour le visiteur.

Le format d'état passe à **v90** : un état de la 0.7.2 se reprend avec le binaire qui l'a
créé. [Détail par puce](docs/IMPLEMENTED.md) ·
[Notes de version en anglais](docs/release-notes/0.7.3.md)

## 0.7.2 — Falcon à 68040 expérimental, robustesse face aux entrées hostiles (2026-12-08)

**Les profils TT030 et Falcon030 restent expérimentaux.**

- **Falcon030 à 68040 générique**, expérimental : `--falcon-cpu 68040|68lc040`, à 16 ou
  32 MHz, avec RAM rapide. Ce n’est ni une Afterburner040 ni une CT60.
- **TT et Falcon** : changement de CD en cours de session, SSI du DSP56001 d’après le
  manuel, SCC du TT sur son horloge la plus lente. Un programme DSP ne peut plus geler
  l’émulateur.
- **Closure (Sync)** : logos nets sur STE, Mega STE et STF en état de réveil 2.
- **Robustesse** : feuilles `.cue`, archives de disquettes, images STX, états
  sauvegardés, modem Hayes, anneau MIDI et NAT résistent aux entrées forgées trouvées
  par plusieurs passes de relecture adversariale.
- **Interface** : les onglets gardent leur place à travers le plein écran ; une image de
  disque dur ne se monte plus sur deux unités ; l’éditeur de NVRAM suit la machine.
- **Lancement** : `./run.sh` et `./setup.sh` fonctionnent avec le bash 3.2 de macOS.
- **Cœur** : Moira suit le master amont `6fe85982`.

Le format d'état passe à **v89** : un état de la 0.7.1 se reprend avec le binaire qui l'a
créé. [Détail par puce](docs/IMPLEMENTED.md) ·
[Notes de version en anglais](docs/release-notes/0.7.2.md)

## 0.7.1 — puces du TT030 et du Falcon030, toujours expérimentaux (2026-12-05)

**Les profils TT030 et Falcon030 restent expérimentaux.** Cette version complète leurs
puces :

- **Falcon030** : VIDEL, DSP56001, matrice sonore, IDE et CD-ROM, SCSI, NVRAM.
- **TT030** : MFP, SCC, SCSI et CD-ROM, TT-RAM.

Le format d'état passe à **v84** : un état de la 0.7.0 se reprend avec le binaire qui l'a
créé. [Détail par puce](docs/IMPLEMENTED.md) ·
[Notes de version en anglais](docs/release-notes/0.7.1.md)

## 2026-12-09 — Moira amont `8668f3d8`, format d’état v90

- Dirk W. Hoffmann a fusionné les PR #61 et #62 : les deux correctifs du 68040
  et de la MMU écrits pour Linux/m68k (écriture fautive qui termine l’instruction,
  opérande à cheval sur deux pages) sont désormais amont. Les patches locaux
  correspondants sont retirés, ainsi que le correctif du bit `ci` posé le matin
  même pour la CI : la version amont initialise `ci` correctement.
- Par rapport à la copie locale, l’amont ne prend le chemin « à cheval » qu’à une
  vraie frontière de page (et non à chaque bloc de 256 octets), découpe l’accès en
  cycles mot et octet, prend le défaut à la frontière d’instruction suivante et
  garde une trace en attente (bit CT). Le TT et le Falcon retrouvent à l’identique
  les empreintes d’avant les patches locaux.
- Le format d’état passe à **v90** : les écritures gardées du 68040 entrent dans
  l’état. Linux/m68k démarre toujours jusqu’au SSH sur les trois machines.

## 2026-12-09 — Modèles en un clic, résolution de démarrage du Falcon

- **Menu des modèles** (barre d'outils du GUI, sous *File*, et page web) : 520 ST,
  1040 ST, Mega ST, 520 STE, 1040 STE, Mega STE, TT030, Falcon 030, Falcon 040 (68040 à 32 MHz).
  Le bouton porte le nom court ; le menu ouvert ajoute la configuration de chaque modèle.
  Un choix pose le modèle, la ST-RAM, la RAM rapide, le processeur du Falcon et le
  moniteur livré, prend la ROM d'origine du modèle dans `roms/` (EmuTOS de sa taille ou
  TOS Atari qui le démarre ; EmuTOS 512 Ko seul pour le 68040), puis reconstruit et
  relance la machine. Table unique dans le cœur (`core/MachinePresets`), lue par le GUI,
  par la page web (exports `neost_preset_*`, `?profile=ID` développé au démarrage) et par
  le selftest. La page web gère le Falcon à 68040 (`?falconcpu=`, `?mhz=`, RAM rapide).
- **Résolution de démarrage du Falcon** (page Screen) : liste des modes réels du moniteur
  choisi, d'après le dialogue d'EmuTOS ([C] `desk/deskrez.c` @ 05285e51), options PAL et
  overscan sur RGB/TV. Le mot Vsetmode va dans la NVRAM, comme *Set Video*, puis reset.
  Vérifié dans le GUI piloté : 640 × 480 en 256 couleurs (VGA), 768 × 480 en 256 couleurs
  PAL overscan (RGB).
- **Coprocesseurs tels que livrés** : 68882 de série sur le TT030 ([B] Field Service
  Manual rév. B § 2.2.2), FPU dans le 68040 du Falcon 040, support vide sur le Mega STE
  ([E]) et le Falcon030 ([B] Service Guide C303062-001 § 1.0-1.1), aucune FPU sur les ST
  et STE ; DSP56001 de série sur le Falcon. Le menu les affiche ; un Falcon030 dont le
  support est peuplé n'est plus reconnu comme le modèle d'usine. Page web : `?fpu=1`.
- **TOS, moniteur et résolution de chaque modèle** : le modèle démarre sur son TOS d'Atari
  d'origine s'il est dans `roms/` (1.04 pour les ST, 1.62 pour les STE, 2.06 pour le Mega
  STE, 3.06 pour le TT, 4.04 pour le Falcon ; pays de la ROM courante), sinon sur l'EmuTOS
  de sa taille (`pickTosForPreset`, selftest sur un inventaire calqué sur `roms/`). Le
  Falcon reçoit 640 × 480 en 16 couleurs dans sa NVRAM (`$001A`), écrit après la
  reconstruction puis repris par un reset à chaud ; page web `?vmode=`, `neost_boot_rom`
  pour le menu ROM. Sous TOS 4.04, le bureau sans `NEWDESK.INF` revient en ST basse ([C],
  `docs/FALCON_BRINGUP.md`) ; EmuTOS et les programmes du dossier AUTO suivent la NVRAM.
- **TT030 et Falcon030 ne sont plus expérimentaux** (décision de l'auteur) : mention
  retirée du GUI, de la page web, de l'APK, du headless et de la doc ; ils peuvent figurer
  dans le README et les notes de version.
- **README réécrit** pour le visiteur : essai dans le navigateur, paquets, compilation en
  trois commandes, une table par famille de machines, ce que livrent les paquets 0.7.2
  et ce que seules les sources actuelles contiennent.
- La rangée « Presets » de la fenêtre Configuration cède la place au menu des modèles.
- TODO : cinq chantiers proposés en tête, et l'item « Kit de mesure pour les possesseurs
  de TT, Falcon et Mega STE ».
- Bancs : `check_web_jspi.mjs --only profiles` (liste tirée du cœur, `?profile=falcon040`
  démarré avec 64 Mo de RAM rapide, choix du 520 ST) ; selftest de la table.

## 2026-12-09 — Linux/m68k sur Falcon030, Falcon à 68040 et TT030

Linux 7.3 démarre en mode graphique sur les trois profils, jusqu'au shell BusyBox, avec
des mémoires de machines réelles : Falcon030 de série (14 Mio), 68040 à 32 MHz avec 64 Mio
de FastRAM, TT030 à 10 + 16 Mio. Le dossier versionné `linux/` porte ataboot, le noyau
allégé d'Hatari, une initramfs BusyBox et leurs sources ; `tools/run_linux.py` lance le
GUI sur une configuration isolée ou vérifie les trois machines en headless. Le GUI gagne
`--auto PRG`, comme le headless. Deux constats : le noyau Debian générique ne tient pas
dans 14 Mio, et ataboot doit allouer en ST-RAM sur le 68040 (`prgflags` = 0). Détail :
`linux/README.md`.

- **SSH dans l'Atari** :
  - `run_linux.py MACHINE --net` démarre depuis un disque IDE (Falcon) ou SCSI (TT), avec
    l'EtherNEC et le NAT de NeoST.
  - Dropbear écoute sur 127.0.0.1:2222.
  - `run_linux.py ssh 'COMMANDE'` exécute une commande en root dans l'Atari.
  - `all --net --check` vérifie le SSH sur les trois machines.
  - Le noyau gagne `CONFIG_ATARI_ETHERNEC`.
- **ataboot corrigé pour le cache** : `cpusha bc` avant de couper les caches sur 68040 et
  68060 (correctif amont mikrosk/m68kboot `c6408a2e`), posé à taille égale dans le binaire
  Debian par `linux/src/ataboot/patch_ataboot.py`.
- **Deux défauts du 68040 de Moira, trouvés par Linux** :
  1. une écriture fautive relançait l'instruction après la réécriture faite par le noyau
     (relogement appliqué deux fois par `ld.so`, SIGSEGV) ;
  2. un accès non aligné à cheval sur deux pages lisait la seconde partie dans la mauvaise
     page physique (le 68030 compris).

  Correctifs et preuves dans `extern/moira/NEOST_VENDOR.md`. Le banc
  `tools/run_falcon040.py` exige désormais PC = instruction pour une lecture fautive et PC =
  instruction suivante pour une écriture fautive.

## 2026-12-08 — Fenêtre Keyboard : dix touches de fonction, vraie disposition du ST

- **Défaut** : la fenêtre *Devices → Keyboard* posait ses zones cliquables sur une image
  (`pic/Black_Keyboard_AtariST.jpeg`) qui n’était pas un clavier de ST. Elle ne montrait
  que **huit** touches de fonction, libellées F1-F6, F9, F10 : F7 (`$41`) et F8 (`$42`)
  étaient inatteignables, et la septième touche, à la place de F7, envoyait F9. Help et
  Undo y étaient à gauche des chiffres, Esc dans le bloc curseur ; « \ » (`$2B`) et la
  touche ISO (`$60`) manquaient ; la légende « Control » envoyait Shift gauche, « Space »
  à droite de la barre un second espace, « Num Lock / × ÷ » les touches `( ) / *`.
- **Correction** : le clavier est dessiné depuis une table (`src/gui/StKeyboardLayout`),
  dans la disposition du 520/1040 ST : dix touches de fonction, Esc avant les chiffres,
  Help et Undo au-dessus du bloc curseur, Control à gauche de A, Caps Lock à droite de la
  barre d’espace, pavé à parenthèses. Les 95 touches de la matrice y sont, une fois
  chacune. Légendes américaines ; le TOS chargé décide du caractère tapé.
- **Sources** : [C] EmuTOS `bios/ikbd.c` et `bios/keyb_us.h` @ `65582fa6` ; [D] Hatari
  `src/sdl/keymap.c` @ `36a8acf0` ; [C] ordre de balayage de la ROM du HD6301
  (`src/io/Ikbd.cpp`). [E] La géométrie reprend celle du clavier virtuel libretro.
- **Vérifié correct, inchangé** : clavier hôte (`src/gui/StKeys.cpp`, F1-F10 =
  `$3B`-`$44`), pages clavier de la borne et d’Android (F1-F8 seulement, par choix),
  `--keys` du headless (`!@#$%` = F1-F5), cœur libretro (liaisons et clavier virtuel).
- **Test** : `tests/stkeyboard_layout_logic.cpp` (`neost-selftest`) confronte la table à
  la matrice de l’IKBD, à la table américaine d’EmuTOS et à l’ordre F1 … F10.
- La photo et `src/gui/StbImage.cpp`, qui ne servait qu’à la décoder, sont retirés ; les
  paquets ne copient plus `pic/`.

## 2026-12-08 — Sept modèles d’imprimantes Epson

L’imprimante se choisit maintenant parmi sept modèles 9 aiguilles : FX-80, RX-80, JX-80,
LX-800, EX-800, LX-810 et ActionPrinter 2000 (`--printer-model`, liste *Model* de la
fenêtre *Printer*, clé `printer_model=`). Chaque modèle n’accepte que les commandes de sa
colonne du tableau des commandes d’Epson ([B] « ESC/P Reference Manual », p. T-22 à T-37),
relevée par `tools/escp_model_table.py` et non recopiée à la main. Conséquence visible :
l’FX-80 de 1983 ignore `ESC !`, `ESC $` et `ESC \`, qu’elle acceptait à tort la veille ;
un pilote qui les emploie veut une EX-800.

Nouveau : ruban de couleur de la JX-80 et de l’EX-800 (`ESC r`, feuilles PNG en couleur),
qualité courrier (`ESC x`, rendu [F]), taquets `ESC D`, marge du bas `ESC N`, espacement
`ESC SP`, sauts `ESC e/f` de la RX-80. Le manuel se contredit en trois endroits, corrigés
et notés [F]. Aucune ROM d’imprimante n’est utilisée : NeoST interprète le flux ESC/P.
Au passage, le build Windows de la fenêtre de l’imprimante est réparé
(`GL_CLAMP_TO_EDGE` absent de l’en-tête GL de MinGW).

Juges : 135 contrôles dans `neost-selftest`, et `tools/run_printer.py` imprime une page en
couleur sur une JX-80 à travers le BIOS d’EmuTOS.

## 2026-12-08 — Imprimante Epson FX-80

- NeoST a une imprimante : une Epson FX-80 sur le port parallèle. Les octets
  imprimés sont interprétés en ESC/P 9 aiguilles et chaque feuille devient une
  image PNG. Fenêtre *Printer* du menu Devices (branchement, compteurs, aperçu
  de la feuille, bouton d’éjection), option `--printer-fx80` ; en headless,
  `--printer-pages DIR`.
- Texte en 10 et 12 cpi, condensé, large, gras, italique, souligné, exposant
  et indice ; images de 60 à 240 points par pouce. Les caractères sont une
  matrice 5 × 7 générique, pas la police de la ROM de l’imprimante.
- Le port parallèle signale une imprimante prête dès qu’elle est branchée.
  Avant, EmuTOS attendait sans fin et rien ne sortait, y compris vers la
  capture brute `--printer`.

## 2026-12-08 — Harnais de fuzz des périphériques, version de l’APK Android

- `neost-fuzz-devices` (palier `fast`) rejoue sous graine fixe les deux harnais
  de la chasse : feuilles `.cue` et commandes du lecteur de CD, accès à l’USB
  du NetUSBee.
- L’APK Android annonçait la version 0.6 depuis quatre releases. Elle suit
  maintenant celle du projet, et `tools/check_release.py` le vérifie.
- `tools/fetch_etalons.py` borne ce qu’il télécharge, comme `fetch_disk.py`.
- Option `--no-config` du GUI : réglages d’usine, `neost.cfg` ni lu ni écrit.
  Les bancs du GUI l’utilisent ; le test de démarrage montait le dossier
  GEMDOS personnel de la machine.

## 2026-12-08 — Moira amont `6fe85982`, format d’état v89

- Le cœur suit le master de Dirk W. Hoffmann : ATC du 68040 à 16 ensembles de
  4 voies, traduction d’un succès d’ATC en ligne, et timing de CHK du 68010.
  Le 68000 et le 68030 ne changent pas.
- Le format d’état passe à **v89** : les ATC du 68040 portent deux compteurs
  de remplacement à la place du bit d’historique de chaque entrée. Un état
  v88 se reprend avec le binaire qui l’a créé.

## 2026-12-08 — Onglets conservés à travers le plein écran

- Au retour du plein écran, chaque groupe d’onglets retrouve la fenêtre qui
  était devant. La carte de chaleur rangée en onglet avec l’écran du ST
  passait devant lui, ou était ressortie de son groupe. Banc :
  `tools/run_fullscreen_tabs.py`.

## 2026-12-08 — Chasse à seize agents : puces du Falcon et du TT, libretro, interface, livraison

- DSP56001 : un `WAIT` placé sous un `REP`, interruption déjà armée, gelait
  l’émulateur. Trois mots de programme DSP suffisaient.
- SCC du TT : avec l’horloge TCCLK la plus lente, la sauvegarde d’état était
  refusée et la durée d’un caractère débordait 64 bits.
- IDE du Falcon : un état pris à la montée de DRQ d’un `WRITE MULTIPLE` se
  recharge. Un état forgé à longueur impaire n’écrit plus hors du tampon.
- États forgés : l’horloge interne du SSI du DSP et celle du Crossbar sont
  bornées au chargement.
- Disquettes STX : au-delà du 256e champ ID d’une piste, le secteur n’est plus
  confondu avec un autre.
- NAT : un datagramme UDP sortant d’un port publié sur 127.0.0.1 n’est plus
  perdu.
- Cœur libretro : la reprise d’un état d’avant un redémarrage automatique ne
  plante plus quand le contenu ne se recharge pas.
- Interface : l’éditeur de NVRAM suit la NVRAM vivante et n’écrit que les
  octets modifiés. Une image de disque dur ne se monte plus sur deux unités,
  ni sur l’ID SCSI du lecteur de CD. L’explorateur de bitmaps borne sa
  largeur à 4096 pixels.
- Livraison : le contrôle du plancher macOS du paquet acceptait tout plancher
  supérieur à 11.0, soit l’inverse de son but. Un numéro de version sauté
  doit être nommé au CHANGELOG. Seul le job de publication peut écrire dans
  le dépôt. GLFW et SDL2 sont vérifiés par commit. Les unités systemd de la
  borne suivent `NEOST_PREFIX`.

## 2026-12-08 — Lanceurs et rapatriement des documents sous le bash de macOS

- `./run.sh` et `./setup.sh` s’arrêtaient sous le bash 3.2 de macOS en locale
  UTF-8 : « $TARGET… » y est lu comme une variable au nom prolongé par le
  premier octet de « … », non définie. `./run.sh` sans argument échouait aussi
  sur son tableau d’arguments vide, comme `packaging/android/build_apk.sh`
  sans `JAVA_HOME`.
- Les deux lanceurs compilent avec autant de tâches que de cœurs. « -j » sans
  valeur lançait toutes les compilations à la fois.
- `tools/setup_silicon_refs.sh` télécharge chaque document dans un fichier
  temporaire, vérifié avant de prendre son nom. Un transfert coupé ne bloque
  plus les relances, et un site tombé n’empêche plus les documents suivants.

## 2026-12-08 — Scripts shell de mesure, de restauration et d’installation

- `tools/spec512_flicker_check.sh` ne rend plus « 0 flicker » quand la mesure
  n’a pas eu lieu (ROM ou disque absent, émulateur en échec, aucune capture)
  et sort en code 1 quand il en voit. Le comptage passe par
  `tools/ppm_flicker.py` : ImageMagick 7 rend « 21845 (21845) », que le script
  lisait comme une absence de flicker.
- `tools/beamsync_diff.sh` écrit ses traces dans un dossier neuf. Un échec de
  NeoST ou de Hatari ne laisse plus afficher les traces de la course
  précédente. Les chemins absolus sont acceptés.
- `tools/private_assets.sh unpack` refuse une archive dont un membre sort des
  chemins privés attendus, ou qui contient des liens. Elle était extraite
  telle quelle à la racine du dépôt.
- `tools/setup_hatari.sh` met de côté (`git stash`) l’arbre instrumenté quand
  l’épingle a changé : le checkout échouait à chaque relance.
  `tools/setup_devkits.sh` reprend un clone resté sans commit.

## 2026-12-08 — Aides réseau et lecteur d’AppImage face à des entrées forgées

- `tools/net_localdns.py` et `tools/net_gateway80.py` écoutent toujours sur
  toutes les interfaces (contrainte de macOS pour un port inférieur à 1024),
  mais ne servent plus que la boucle locale, d’où arrive le NAT. Le résolveur
  ne répond plus à un paquet qui est déjà une réponse, et refuse les
  questions tronquées ou compressées. La passerelle borne l’en-tête à 64 Ko,
  sert 64 connexions à la fois et refuse un `Host` qui désigne la machine
  elle-même. Les deux acceptent un port en argument.
- `tools/appimage_ls.py` borne chaque bloc de métadonnées décompressé à
  8 Kio et signale une table des répertoires hors du fichier.

## 2026-12-08 — Téléchargement de disquettes face à un serveur hostile

- `tools/fetch_disk.py` ne remplace plus un fichier du dossier visé : une
  image homonyme reçoit un suffixe, et deux homonymes d’une même archive sont
  gardés tous les deux. La réponse est bornée à 64 Mo et chaque image à 8 Mo,
  taille réelle comprise. Une page d’erreur n’est plus enregistrée comme
  disquette. Seuls les liens http et https sont suivis.
- `tools/fetch_etalons.py` ne renomme que le fichier qui vient d’être
  téléchargé. Il prenait la première image du dossier, donc parfois un autre
  étalon.

## 2026-12-08 — Entrées hostiles : feuilles .cue, archives, modem et anneau MIDI

- Une feuille `.cue` est refusée quand l’index 1 d’une piste tombe après sa
  fin, même avec un `POSTGAP`. Les numéros de piste, d’index, de session et
  les positions `mm:ss:ff` n’acceptent que des chiffres. Un fichier de plus de
  2^32 secteurs ne donne plus un disque de quelques blocs.
- Une archive de disquettes de plus de 1 Go, ou qui n’est pas un fichier, est
  refusée avant d’être lue en mémoire.
- Modem Hayes : numéroter pendant qu’un appel entrant sonne rejette
  l’appelant. `RING` n’arrive plus dans le flux de l’appel sortant et `ATS0`
  ne ferme plus l’appel établi. Au plus quatre numérotations abandonnées
  restent en vol. L’écoute des appels entrants ne peut plus attendre dans
  `accept`.
- Anneau MIDI : un datagramme UDP vide n’arrête plus la collecte de la trame.
  Fermer l’anneau jette les octets reçus qui attendaient encore.
- Le palier `fast` refusait de démarrer : sept étapes ajoutées le jour même
  manquaient au registre `tools/fast_guards.json`. Elles y sont inscrites.
- Banc libretro : le cas `playlist_short_buffers` compare le chemin rendu par
  le cœur en tant que chemin. Sous Windows, les séparateurs différaient de
  ceux du banc et le job `libretro-windows` échouait.

## 2026-12-08 — WAV et transport MIDI hôtes

- Les sons de lecteur respectent les longueurs RIFF et refusent les blocs
  tronqués et les trames PCM incomplètes. Le rééchantillonnage conserve les
  sons plus courts qu’un échantillon de sortie.
- Le MTC garde le premier Start après un reset ou un retour arrière. Un
  changement de cadence repart de la position courante.
- Un appareil MIDI renommé conserve sa connexion si son identifiant et sa
  référence sont stables. Un doublon d’identifiant ne prend pas un autre
  appareil du même nom. Un SysEx trop long est rejeté en entier, avec reprise
  du décodage au message suivant.

## 2026-12-08 — Plein écran web et lecture des fichiers hôtes

- Le canevas WebAssembly suit la résolution émulée en plein écran et conserve
  le ratio de l’image, y compris dans le repli immersif.
- Les symboles de débogage acceptent le BOM UTF-8 et les commentaires en ligne.
  Le désassemblage affiche le premier alias déclaré pour chaque adresse.
- Les scripts joystick acceptent le BOM UTF-8 et les espaces dans les groupes.
  Un script invalide ne laisse plus de préfixe jouable.
- Une disquette gzip peut prendre le nom de l’archive si son nom interne a
  une extension obsolète. Le cache ne présente plus les dossiers à la place
  des disquettes. Les index d’empreintes TSV acceptent les fins de ligne CRLF.

## 2026-12-08 — Catalogues de disquettes et métadonnées

- CompDisks reconnaît la signature UTF-8. Il refuse un reste après l’objet
  JSON, les échappements invalides, les paires UTF-16 incomplètes ou
  incohérentes et les champs sans valeur. Un rechargement d’index local
  qui échoue préserve les titres déjà chargés.
- Le démarrage automatique se fonde sur un catalogue FAT12 suffisamment
  complet pour établir le choix. Une lecture manquante dans la racine
  invalide le catalogue. Si le choix dépend des sous-dossiers, un secteur
  manquant, une chaîne cyclique ou un cluster défectueux écartent le
  lancement automatique.

## 2026-12-08 — Cas limites de la souris, de l’audio et du retour arrière

- La souris conserve sa fraction de déplacement après une mesure non finie et
  borne les grands deltas. Un relâchement reste transmis si la géométrie
  disparaît entre l’appui et le relâchement. Une projection CRT non finie est
  écartée avant la conversion en coordonnées Atari.
- L’amorçage audio tient compte de la taille du premier bloc, dans la limite de
  l’anneau. Les sons du lecteur reconnaissent les échantillons de déplacement ou
  de démarrage installés seuls. Le bruit du moteur monte et descend en 10 ms
  à la fréquence audio négociée.
- Le retour arrière passe à la capture précédente même avec une capture par
  trame. Il signale la fin de l’historique et vide celui-ci dès qu’un média
  incompatible est présent à une frontière de trame.

## 2026-12-08 — Configurations et profils de session

- Un profil mémorise les cibles SCSI et les lecteurs CD absents, ainsi que
  la sortie ligne par défaut. Les anciens profils MIDI remplacent leurs
  listes au rappel, comme les profils du format courant.
- Le lecteur de configuration reconnaît le BOM UTF-8. Les nombres mal
  formés reprennent leurs valeurs par défaut. Une date RTC incomplète ou
  hors plage est refusée sans modifier la date déjà lue.
- Le rejeu headless distingue une disquette omise d'un lecteur déclaré
  vide. Les débranchements de lecteurs CD et de cibles SCSI d'un profil
  remplacent aussi les choix précédents.

## 2026-12-08 — Verdicts des outils de mesure

- Les outils de capture refusent les PPM à plusieurs images et les PNG
  incomplets ou dont le CRC est invalide. En mode `full`, deux captures de
  mêmes dimensions se comparent pixel par pixel à leur résolution native.
- La comparaison MIDI refuse les journaux dont les cycles reculent ou dont
  l'horloge est nulle. Elle respecte la fin du statut courant après un message
  système, refuse les pistes SMF tronquées et signale les pistes indépendantes
  du format 2. La pédale est comparée pendant la tenue des dernières notes.
- Une capture audio avec un CPU arrêté échoue. Une enveloppe constante ou
  une durée commune insuffisante donne un verdict non concluant, sans score
  de corrélation artificiel.

## 2026-12-08 — Recettes et captures headless

- Une commande accepte plusieurs `--reset-at` et plusieurs `--dump-at`.
  Chaque export mémoire garde sa trame et son fichier. Un export manqué
  fait échouer la commande, même si les autres ont abouti.
- Les options de début de capture et de banc d'état exigent leur mode associé.
  Les listes de scancodes et de vues refusent les entrées vides, comme les
  scripts souris vides. `--desk-mode` accepte les préfixes hexadécimaux usuels.
- Une trace envoyée sur stdout ne se mélange plus aux vues, aux empreintes,
  aux sondes ou au classement des accès. Sur TT, les captures de Serial 2
  et de Modem 2 séparent les deux canaux du SCC.

## 2026-12-08 — Cas limites du frontend libretro

- Disc Control écarte les entrées sans image et les CD quand aucun lecteur CD
  n'est installé. Le tiroir édité avance à l’image suivante et l’autre tiroir
  perd sa sélection si elle désignait l’image supprimée. Les requêtes de chemin
  et de libellé signalent un tampon trop court.
- Un nom de disquette relatif trouve les images voisines dans le dossier
  courant. Le raccourci de changement peut insérer l'unique disquette de la
  liste depuis un tiroir vide.
- Une requête de géométrie et de cadence conserve la cadence annoncée après un
  changement de fréquence en jeu. Les boutons de souris tenus sont
  rééchantillonnés après une réinitialisation de l'IKBD.
- Le lecteur de codes de triche accepte les espaces autour de `?`, `:` et `=`.

## 2026-12-07 — Médias, sorties et états libretro

- Une option monte la disquette suivante de la série dans le lecteur B libre
  lorsque le joueur insère une disquette dans A.
- Compteurs de performance facultatifs dans l'aide et dans l'image, avec
  mesures distinctes des appels affichés et masqués.
- L'aide du cœur libretro ouvre une page Disc Control à la manette, avec
  les tiroirs A/B, les libellés M3U, les CD et la reprise de la sélection.
- Les témoins A et B peuvent s'afficher dans l'image pour distinguer moteur,
  lectures, écritures et état des tiroirs.
- Les modes d'affichage TV PAL et NTSC se choisissent indépendamment de la
  cadence émulée. La largeur CRT se corrige à chaud de 80 à 120 % dans les
  modes moniteur et TV, avec le cadrage adaptatif.
- L'entrée et la sortie MIDI de RetroArch se règlent indépendamment. Le bouclage
  interne relie le MIDI OUT et le MIDI IN de l'Atari et isole les prises du frontend.
- Le lecteur A peut être débranché via les options libretro ou une liste M3U.
  Si seul B reste branché, la disquette sélectionnée au chargement va dans B
  et Disc Control peut le piloter.
- Le cœur libretro expose les quatre états de réveil GLUE/MMU du ST et du
  Mega ST. Une liste M3U peut fixer la phase. En mode aléatoire, le chargement
  d'un état reprend la phase enregistrée.
- Une liste M3U peut déclarer le modèle Atari, la ST-RAM et la TT-RAM de la
  partie. Le menu Système propose aussi 8 Mio de TT-RAM.
- La croix et les deux sticks des quatre manettes se règlent séparément, depuis
  les options ou les profils par jeu. Ils peuvent piloter le joystick, la souris,
  les flèches, les positions WASD et le pavé numérique.
- Les sensibilités de la souris physique et des manettes se règlent séparément.
  Le stick souris dispose de sa propre zone morte et d'une réponse radiale
  optionnelle. Les boutons de précision et de vitesse agissent sur leur manette.
- Le cœur double les pixels en basse et moyenne résolution ST sur demande.
  Le cadrage propose deux hauteurs fixes et une marge de bordure qui s'ouvre
  davantage lors des effets d'overscan.
- Les redémarrages à chaud et à froid sont assignables aux deux manettes. Le
  cœur peut redémarrer à froid après un arrêt fatal du processeur, une fois ou
  à chaque arrêt. Le délai se conserve dans les états.
- Le cœur libretro sélectionne un lecteur simple ou double face pour chaque
  lecteur. La protection en écriture peut viser un lecteur ou suivre une
  disquette déclarée dans une liste M3U.
- Une cartouche installée ou déclarée dans une liste M3U peut accompagner les
  images disque. Le cœur expose le MC68881 du Mega STE et trois tailles de
  ST-RAM supplémentaires déjà prises en charge par le bus.
- Le clavier virtuel peut afficher les légendes d'une autre ROM TOS intégrée
  ou installée, avec les scancodes physiques de l'Atari.
- Le cœur libretro ajoute deux filtres de sortie audio, le cadrage en pixels
  carrés ou en 4:3 fixe, et les temporisations du clavier virtuel configurables.
- Une disquette FAT12 de sauvegarde de 720 Kio par jeu peut être créée depuis
  les options et insérée dans Disc Control. L'image est conservée entre sessions.
- Le clavier et la souris hôte peuvent être désactivés séparément. Le débit
  audio de sortie propose sept valeurs entre 11,025 et 96 kHz.
- Le WD1772 recalcule le CRC sur les octets faibles lus en IPF et CTR. `READ TRACK`
  restitue les variations des cellules faibles explicites de l'IPF. Les courtes
  zones faibles CT Raw sont reconnues dans les champs de données au CRC erroné.
- Le WD1772 rejoue jusqu'à cinq tours CTR par piste, avec leurs transitions,
  leur cadence et leurs variations de CRC. La reprise conserve le tour de la
  commande en cours. Un calque d'écriture sectoriel suit les ID correspondants.
- Le décodeur natif CT Raw ouvre les disquettes `.ctr`, y compris dans les
  archives, et rejoue le premier tour avec sa densité. La reprise d'état et
  la lecture par DMA sont testées. Un succès local a été déclenché par rcheevos.
- EmuTOS est embarqué pour les six profils. La ROM externe conserve la priorité
  en sélection automatique lorsqu'elle convient à la machine.
- Disc Control peut piloter le lecteur B à chaud et les états gardent ses deux
  positions. Le clavier virtuel à frappe unique est assignable à un bouton.
- Un bouton assignable bascule la cible de Disc Control entre A et B. Deux
  emplacements de stockage permanent acceptent les images et un dossier GEMDOS
  dans `system/neost/harddisks/`, avec protection configurable des écritures.
- Le build libretro produit un paquet Android ARM64 pour RetroArch 64 bits.
  L'émulateur Android 16 a chargé le module et rejoué un état avec un frontend de test.
- Les listes M3U/M3U8 acceptent les directives de démarrage de hatariB. NeoST ouvre
  les ZST, les marqueurs GEMDOS et les extensions historiques des disques et cartouches.
  Le reset à chaud et le firmware partagé `system/tos.img` sont accessibles.
- Le calcul de la borne d'état compte les octets sans les copier ni calculer les CRC.
  Le frontend reçoit l'annonce de compatibilité des succès avec la carte mémoire.
- Les archives ZIP et 7z acceptent les disques durs et les CD avec leurs pistes. Les listes
  M3U conservent les libellés des CD. Disc Control éjecte le support sur SCSI et ATAPI.
- Audio In du Falcon est sélectionnable à chaud. Le cœur accepte les rappels audio par
  échantillon et les frontends vidéo RGB565 ou 0RGB1555.
- Les écritures de disque dur restent propres à chaque cible. Un état s'écrit dans le
  tampon du frontend avec le même format.

## 2026-12-06 — Moira amont `b0c0c0f7`

- Les PR #59 et #60 intègrent les corrections NeoST sur les accès RMC et le RTE
  du 68030. Le RTE termine désormais l'instruction reprise dans le même pas.
  Le format d'état v88 est conservé.

## 2026-12-06 — Touches partagées entre entrées libretro

- Une manette, le clavier physique et le clavier virtuel peuvent tenir la même
  touche Atari. La touche reste active jusqu'au dernier relâchement, y compris au
  changement de mode clavier et après une reprise d'état avec une source encore active.

## 2026-12-06 — Sauvegarde de la configuration et des profils

- `neost.cfg` et les profils utilisent le remplacement atomique de NeoST. Chaque
  écriture a son propre temporaire et conserve les liens symboliques et les droits du fichier.
  Une configuration existante qui ne peut être écrite provoque un message d'erreur.
- La sonde de démarrage réserve son propre temporaire. Un chargement de profil
  applique les réglages une fois le fichier lu en entier.

## 2026-12-06 — Changement de CD sur TT et Falcon

- Une image CD refusée au branchement conserve le disque dur ou le lecteur en place.
- Une éjection ou un remplacement pendant un transfert signale CHECK CONDITION à
  l'invité. Le 5380 termine la phase de données et l'ATAPI annule son bloc différé.
  Un état ATAPI peut aussi être pris entre le dernier bloc impair et le statut.

## 2026-12-06 — RAM rapide du Falcon à 68040 et gros fichiers GEMDOS

- **Falcon à 68040** : effacement de la RAM rapide au démarrage à froid, retrait de la
  RAM rapide en quittant le profil et remise en route avec le processeur et la fréquence
  configurés si un chargement d'état et son retour arrière échouent.
- **GEMDOS hôte** : `Fread` ne confond plus 4 Gio restants avec une fin de fichier.
  `Fseek` rend `ERANGE` avant tout déplacement qui dépasserait la position maximale
  représentable par un résultat signé sur 32 bits.

## 2026-12-05 — Falcon030 à 68040 générique, expérimental

`--falcon-cpu 68040|68lc040` (et `falcon_cpu=` de `neost.cfg`) pose un 68040 nu à la place du
68030, comme `--cpulevel 4` d'Hatari. **Ni Afterburner040 ni CT60** : aucun registre, aucune ROM,
aucun minutage de carte réelle ([guide](docs/FALCON_BRINGUP.md#falcon-à-68040-générique)).

- **Processeur et bus** : 68040 ou 68LC040 de Moira, horloge fixe de 16 MHz (32 sur demande) ;
  DSACK 32 bits partout ([B] M68040UM/AD Rév. 1 § 7.2 p. 7-3), la « carte » découpe vers le bus
  de 16 bits du Falcon, durées [F]. Prédicats de modèle (`cpu32`, `is040`) au lieu des tests du
  68030 dans l'adaptateur.
- **Mémoire** : espace de 32 bits (`Bus::wide32`), RAM rapide en `$01000000` (`--tt-ram`),
  carte mère aussi en `$FFxxxxxx`, erreur de bus ailleurs ([D] Hatari, [B] guide CT60).
- **Exceptions, MMU, FPU** : trame d'access error `$7` reprise par relance, fautes de page
  reprises, FSIN au vecteur 11. Aucun patch de Moira. Caches absents, écrits en [F].
- **État v88** : processeur, fréquence, taille de la RAM
  rapide, MMU 040 et FPU. Un état du Falcon à 68030 garde ses octets de configuration.
- **Mesures** : EmuTOS 512k atteint le bureau, `_CPU` = 40, jarre à cookies identique à celle
  d'Hatari ; TOS 4.04 s'arrête sur son premier `PMOVE` (non patché). `--arch-hash-every`
  identiques à la base `d8c74e9e` sur le Falcon et le TT (TOS et EmuTOS) et sur ST, STE et
  Mega STE. Juge : `tools/run_falcon040.py` (palier complet).

## 2026-12-05 — SSI du DSP56001 (suite) ; le son DMA du STE s'arrête sur RESET

- **Voies gauche et droite de Lockup et Hmmm** : pas de bascule en cours de morceau. Les deux
  démos sont muettes jusqu'à 44,02 s (Lockup) et 40,24 s (Hmmm) : c'est le départ de leur
  musique. Leur programme DSP pose TIE et TE alors que TDE vaut 1 depuis le reset, sans écrire
  TX d'avance (17 démos du corpus sur 28 font de même). Demande en niveau ([B] UM 1990
  § 11.3.2.2.14 p. 11-81, § 11.3.7.3.1 p. 11-122) : le premier mot part au premier créneau de
  la trame, la voie gauche ([B] Toolkit Sound.1 « L R L R », Hardware.29 : la synchro marque
  le premier mot). L'ancien modèle le décalait d'un créneau. Hatari ([D] @ 36a8acf0, son de
  Hmmm enregistré) s'accorde avec le nouveau : bilan G/D 1591/847 contre 1591/806 ; Lockup y
  est muet. L'échange entre ancien et nouveau binaire reste constant sur toute la musique
  (corrélation croisée 0,996 à 1,000 par fenêtres de 10 s) : aucun mot perdu ni doublé.
  Selftest `testSsiStereoOrder` (crossbar_logic).
- **Son DMA du STE et instruction RESET** : la lecture s'arrête. Le schéma STe C300780-001 f. 1
  met la broche RESET du 68000 sur XRESET, que le GST MCU reçoit (f. 4) ; la netlist ST-4081,
  relue en image (f. 9, 7, 1), fait de PORB une copie de la broche. SNDON, le contrôle, le
  début, les deux étages de la fin et le compteur tombent (f. 13, 14, 17). NeoST gardait PLAY,
  REPEAT et la fin latchée depuis le 2026-11-12, sans titre à l'appui. Mega STE inchangé, [F]
  (schéma rév. 2 : broche RESET du 68000 non suivie jusqu'à XRESET). Étalon `dmasnd_poll` OK.
- **[F] du SSI relus au manuel** ([B] UM 1990, ch. 11.3, figures comprises) : RE est pris au
  début du mot (§ 11.3.2.2.13 p. 11-80 : effacé pendant la réception, le mot finit et passe
  dans RX ; le Crossbar signale chaque début de mot en flux continu) ; à la demande, un
  créneau sans donnée n'émet rien (§ 11.3.7.4.1 p. 11-127/128, fig. 11-81 (a) : transmission
  « data driven », sous-alimentation impossible ; NeoST réémettait TX) ; après un créneau TSR,
  la sous-alimentation réémet TX (§ 11.3.2.3.5 « still present in the TX », § 11.3.2.3.13) :
  [F] et sonde retirés. Restent [F], sondés : RE en handshake (horloge gatée, début non daté),
  à la demande sous la synchro de la matrice (hors manuel), accès intercalé dans la séquence
  d'effacement (`dsp.ssi_clear_sequence_interrupted`, nouvelle), RE posé en cours de mot : le
  mot passe, comme avant (`dsp.ssi_re_set_mid_word`) ; le prendre au début aussi bloquait
  Chaos A.D. sur l'écran « intel » à la trame 6000 (bascules isolées : seule celle-ci
  rétablit l'empreinte). Format d'état **v86**.
- **SSI : reset individuel et horloge interne** ([B] UM § 11.3.5 p. 11-88, tableaux 11-8 et
  11-9, § 11.3.2.2.5-6) : sans broche du SSI dans PCC (bits 3-8), le SSI ne transfère rien ;
  avec SCKD = 1 et la matrice débranchée (`dsptristate`, [B] Toolkit Hardware.28), le DSP
  cadence lui-même ses mots (fosc / (4 × (7 PSR + 1) × (PM + 1)) par bit, WL bits, DC + 1
  mots, synchro interne par SCD2). Aucun titre du corpus ne pose SCKD ; tous déclarent leurs
  broches avant d'émettre (corpus rejoué, sonde temporaire). Format d'état **v87**.

## 2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée

NeoST avait recopié, commentaire compris, une rustine d'Hatari dans le SSI du DSP
(`dsp_core.c:767` @ 36a8acf0 : « hack: DATA_E is replaced by DATA for now, else there's no
sound ») : le vecteur avec exception n'était jamais pris, ROE et TUE jamais posés, RX écrasé.
Historique Hatari : émission en 2009 (8a0d2212, « Willie's adventure works again »),
réception en 2009 (a345e248), commentaire en 2021 (c4fb6dff). Willie's Adventure n'est pas
dans les médias.

- **Modèle** ([B] DSP56000/DSP56001 User's Manual 1990, SHA-256 036102ba…, § 11.3.2.3.5-8
  p. 11-82/83, § 11.3.2.2.12-15 p. 11-80/81, § 11.3.6 p. 11-92/93, § 11.3.7.4 p. 11-127,
  § 8.2.5 p. 8-19/8-20) : débordement ROE (le mot est perdu, RX garde le mot non lu),
  sous-alimentation TUE (mot précédent réémis ; jamais à la demande), vecteurs P:$000E et
  P:$0012, effacement par SSISR puis RX ou TX/TSR, demandes d'interruption en niveau, TE = 0
  et RE = 0 sans transfert (Hatari pose TDE à chaque créneau, et RDF avec RX = 0).
- **La physique derrière la rustine** : la demande en niveau. Sans elle, le premier créneau
  après TE trouve TDE à 1 (reset) : sous-alimentation, vecteur P:$0012, plus de son. Avec
  elle, TIE posé interrompt tout de suite et TX est plein avant le créneau 0. Contre-épreuve
  (binaire de sonde : TUE modélisé, demande levée au créneau seulement, comme Hatari) : 20 des
  28 démos Falcon du corpus prennent le vecteur P:$0012, Obnoxious, Enrage, Whirl et Chaos A.D.
  finissent sur un écran uni, Beams, Plasma50 et Bound4 changent d'image.
- **Logiciel réel** : aucune démo du corpus ne pose TUE ; ROE une fois en scrutation (Beams,
  In2ition, Joy, SV2019, sans effet). Hmmm et Lockup écrivent leur premier mot au créneau 0 :
  voies gauche et droite permutées par rapport à avant (Lockup : corrélation 1,0000 entre la
  voie droite d'avant et la gauche d'après ; Hmmm 0,98-0,99 ; RMS par voie inchangé, aucune
  saturation) ; Sono identique à l'échantillon. Hmmm, trame 4200 : l'étoile tourne avec un
  temps de décalage, empreinte relevée à nouveau.
- **Bancs** : `testSsiErrors` (dsp56001_logic, 17 vérifications en échec sur l'ancien code) ;
  deux cas du Crossbar corrigés (boucle d'attente en $5D au lieu de $5B, glissade dans la RAM
  externe ; routine de réception plus longue qu'un mot qui lisait RX à la fin).
- **Son DMA du STE, « Brace »** : début, fin et compteur remis à 0 au reset à chaud, repris
  d'Hatari sans grade, sont sourcés : schéma STe C300780-001 f. 1 et 4 (bouton → 555 →
  XRESET → broche RESET du GST MCU), netlist ST-4081 f. 9, 7, 1 (PORB ne dérive que de RESB et
  ITESTB). Cette lecture contredit `DmaSound::resbReset` pour l'instruction RESET : TODO § 3.4.
- Le format d'état passe à **v85** (drapeaux des séquences d'effacement, créneau TSR en cours).

## 2026-12-05 — Closure (Sync) : logos nets sur STE, Mega STE et STF en état de réveil 2

Sur STE, Mega STE et STF en WS2, le petit logo SYNC sortait dédoublé et le grand logo
X-DISTING en lanières ; Hatari les affiche nets par deux rustines à opcode.

- **La ligne** : sur ces machines la démo trace son logo par `hi@0 · 50 Hz@8 · lo@16 · 60 Hz@376`
  (WS2 : décalée de 4), la ligne plein écran sans stabilisateur que décrit son auteur (Troed,
  STNICCC 2015, diapo 18). La haute tenue 16 cycles stabilise le Shifter ; NeoST la recopiait
  comme un retrait gauche simple, un mot de source de trop.
- **Correction** : reconnue par sa seule fenêtre de cycles (`HI_STAB`, sans test du PC). STF :
  recopie du stab moyen, comme Hatari. STE et Mega STE : source −4 octets, décalage −7, valeurs du
  banc au pixel fx68k + GSTMCU + Shifter corrigé d'une avance de 2 à 4 cycles, mesurée sur la ligne
  plein écran classique. `NEOST_HISTAB=0` pour l'A/B.
- **Étalons** : `closure_ws2` (hatari, 0 px contre Hatari ws2) et `closure_ste` (snapshot :
  Hatari décale l'image d'un pixel, [F]). 45 étalons de garde inchangés sous chaque hypothèse.
- **[F] au TODO** (« Closure : ligne stabilisée en haute résolution ») : pixel du STE, fenêtre,
  géométrie WS2 (« depending on Shifter state » selon l'auteur), défaut rapporté sur un vrai
  1040 STe. → `docs/CLOSURE_CHANTIER.md` § Cycle 8

## 2026-12-05 — La doc du pilotage externe s'appelle « mode serveur »

`docs/OPENDST.md` devient [`docs/SERVER.md`](docs/SERVER.md) : c'est le mode `--server` du
headless qui sert aux clients extérieurs (serveur MCP, harnais de test), et le document
s'ouvre sur lui. Les clients d'exemple `tools/opendst*.py` deviennent `tools/drive.py`,
`drive_memdiff.py`, `drive_explore.py` et `drive_oracle.py` ; OpenDST n'est plus cité que
comme leur origine historique. Liens et commentaires mis à jour ; aucun changement de
comportement ni de protocole.

## 2026-12-05 — TT030 : le schéma C301762-001 relu tranche deux câblages

Feuilles du schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…)
relues sur image, à partir du relevé du jour.

- **SCC, voie B** : /RTxCB = TCCLK (sortie du Timer C du MFP-TT), /TRxCB = BCLK 2,4576 MHz
  ([B] f. 9 et 6), au lieu de l'inverse lu au manuel matériel § III.3. TOS 3.06 ne départage
  pas (Rsconf ne règle que le BRG sur PCLK, [C] $E02CFE, $E031E4) ; le pilote Linux/m68k
  `atari_SCC.c` ([C], linux-2.2.26) ne rend ses débits qu'avec le câblage du schéma. Le BRG
  suit la période du Timer C (`brgSourceDiv`, état v84) ; un Timer C arrêté coupe l'horloge.
- **Haut-parleur interne** : PA6 du PSG à **1** le coupe. IOA6 → XSPKON ([B] f. 3), XSPKON
  sur les deux entrées de U306B (74LS02, inverseur) → base de Q802, pied de l'étage
  push-pull ([B] f. 8) ; [C] TOS 3.06 pose PA6 = 0 à la remise à zéro ($E000BA) et ne le
  relève jamais. Le manuel matériel p. 25 (« 0 disables ») est écarté, comme au Falcon.
- **Consignés [F], comportement inchangé** (code et TODO) : double entrée des IRQ du SCC et
  des MFP dans le SCU (SIR5/SIR6 et BIR5/BIR6 par XIRQ5/XIRQ6, f. 6) ; filtre MF4-100 du son
  DMA cadencé par FCLK (f. 8) ; GPIP3 du MFP-ST = CLKDIR du PAL U702 (f. 3, 7) ; octroi du bus
  aux DMAC rééchantillonné par les reprises ECO 1322 (CLK16) et 1323 (CLK2, U309-8), dessin
  CA400961 rév. K.
- **Citations** : la « rév. G » du schéma, citée 22 fois, n'a pas de support (la case REV
  porte un seul caractère, lu « 1 ») ; partout « C301762-001, cartouche du 7 mai 1990,
  SHA-256 e9c28f0e… ». Montées en [B] ou corrigées après relecture des feuilles : CLK8 sort
  du MCU (br. 87), pas de TTVIDEO ; connecteur JB01B (pas J801B) ; XCIIN de l'interface VME
  par U611A/U701B, pas par un PAL ; polarité du SINT (inverseurs U907B/C, [C] TOS 3.06
  $E005A6) ; même BCLK et même phase pour les deux MFP (déjà le cas du modèle) ; TBI = ODE ;
  68882 sur CLK32 par W101 et DIP 7 du lecteur 2 Mo (dessin CA400961 rév. K) ; quartz du
  RTC sur X1 et reprise « RTC FIX » ; IRQ des ACIA sur IO4 seule ; CLK16F br. 16 (lecture
  incertaine) ; CLK16G de la carte TT-RAM. `setup_silicon_refs.sh` épingle le jeu à deux
  pages ajoutées ([E] pour ces pages), le dessin CA400961 rév. K et les reprises.
- Bancs verts sur le binaire final : selftest (1 580 ; les nouveaux contrôles échouent sur
  l'ancien code : 13), `run_tt_boot.py` uk, de, medium, low, high, hd et emutos, SCSI, série
  (Serial 1, Serial 2, Modem 2), LAN, sondes TT, Falcon 4.04, son du Falcon,
  `run_bus030_bench.py` (Entracte 16 792), palier full (hatari 47, rtl 7, snapshot 15 ;
  USB4TOS et diagnostic Mega STE sautés, médias absents). Non rejoués : `run_os_judges.py`
  (médias absents), Hatari, `run_libretro.py`.

## 2026-12-05 — Chasse aux défauts de la passe Falcon/MFP : corrections

Vingt et un constats d'une relecture contradictoire de `main..r7-obnox`, chacun revérifié.

- **Étalons** : `run_etalons.py --oracle` et `--oracle-check` écartent un étalon à changement
  de disquette (`disk_at`), que `hatari_oracle.sh` ne sait pas rejouer, en le disant ;
  `--oracle` compare alors NeoST à la référence commise sans l'écraser. `--disk-ro` dès
  qu'une image est montée ; l'image manquante est nommée (aussi dans `cpu_swap_gate.py`).
- **MFP** : la fin de comptage d'un décompte engagé à l'arrêt est datée du front du décompte
  (`timerDueSub_`), plus de l'écriture ; sondes `NEOST_F` sur la recharge à 01 et sur la
  retombée de TAI/TBI, dont le décompte engagé reste perdu ([F], MC68901 § 5.1.2).
- **U44** : le relevé JEDEC de la puce (`U44.JED`) décodé donne HACK = /XMFPINT · /XIACK ·
  /XIEO_MFP ; l'ordre MFP puis DSP est confirmé, le [F] de polarité tombe. Relevé JEDEC de
  puce = [C] ; listings reconstruits par R. Czuba = [D] (REFERENCE_LADDER).
- **FDC du Falcon** : reste de la conversion FCCLK → bus porté d'un événement à l'autre
  (6 250 octets = un tour, état v83) ; délais hors transfert en HD : [F], au TODO.
- **Quartz « auto »** d'un Falcon NTSC : 32,215905 MHz (U65), et non celui du STF.
- **PSG du Falcon** sur CLK2 = 2,000 MHz : grille de 250 000 Hz (sortie et ADC), écart voulu
  avec Hatari (FS11).
- Docs et citations : GPIP3 à la reprise, ponts U46/U47 ([F] de numérotation et de
  polarité), `scc.c:58` et `scc.c:60,1004-1006`, TODO de ST Connexion ;
  `Dsp56001::hreqSignalled` retiré.
- Bancs verts sur le binaire final : selftest (1 579), boot TOS 4.04 et 4.02, DSP, son, vidéo
  complète (42/42), états `--quick`, IDE, SCSI, CD-ROM, TT uk, série du TT,
  `run_bus030_bench.py` (Entracte 16 792), corpus de démos (aucune empreinte déplacée,
  Obnoxious comprise), palier full (hatari 47, rtl 7, snapshot 15 ; USB4TOS et diagnostic
  Mega STE sautés, médias absents). Non rejoués : `run_libretro.py`, Hatari, parcours de
  la collection privée.

## 2026-12-05 — Falcon : le schéma rév. L corrige GPIP3, l'IACK de niveau 6 et trois horloges

Feuilles du schéma C303007-001 rév. L (Service Guide C303062-001, p. PDF 155-168) relues sur
image, à partir du relevé du jour ; le tableau du SDMA (§ 2.1.6, p. PDF 30) lu sur l'image, son
OCR ayant perdu la ligne de CLK2.

- **GPIP3 ne suit plus la HREQ du DSP** : I3 du MFP = DSPINT, broche 22 du connecteur DSP J9,
  rappelée par R148 (f. 3, 9) ; la HREQ ne va qu'à XMFPINT (f. 14). [C] TOS 4.02/4.04 servent
  la HREQ par IVR ($3FC) et n'arment jamais GPIP3. Rien sur le port DSP : GPIP3 = 1, comme
  Hatari.
- **Niveau 6 : le MFP passe avant le DSP** : IEI du MC68901 à la masse (R146), IEO vers le GAL
  U44 qui produit HACK (f. 3, 13, 14) ; [B] MC68901 § 2.1.4.3-2.1.4.4. Hatari sert le DSP
  d'abord : écart voulu. [C] Le relevé JEDEC de U44 (`U44.JED`, décodé avec la table du GAL20V8)
  donne HACK = /XMFPINT · /XIACK · /XIEO_MFP et confirme l'ordre ; le listing de R. Czuba
  (`U44.LCR`, [D]) omettait la négation de IEOMFP. Les listings U62/U63/U68 passent de [C] à [D].
- **L'AJAX tourne à 8,000 MHz** (FCCLK du SDMA sur l'oscillateur U37, f. 7, 8, 14), et non au
  quartz vidéo du bus (8,021 MHz en PAL) : cycles du FDC convertis.
- **PCLK du SCC à 8,000 MHz** (CLK8 du SDMA, f. 10) ; Mega STE et TT inchangés. État v82.
- **PSG** : CLK2 = 32 MHz / 16 = 2,000 MHz est désormais [B] ; NeoST garde la grille du bus
  (+4,6 cents), ouvert au TODO. **`$FF8006`** : ponts U46 (et non « DIP U56 »), sens des bits
  0-3 selon le § 2.1.9 écrit, valeur de Hatari gardée [F].
- Grades montés sans changement de comportement : RTxC, TRxCB et TRxCA du SCC, `$FF9200`,
  masque 24 bits, STERM, U37 et U41, registres de l'IDE, IOA4/6/7 du PSG.
- Selftests : `dsp56001_logic` (GPIP3, ordre du niveau 6), `fdc_timing_logic`, `selftest_scc`
  et `selftest_logic` (PCLK) ; chacun échoue sur le code d'avant.
- Bancs verts sur le binaire final : boot TOS 4.04 et 4.02, DSP, son, vidéo `--quick`, états
  `--quick`, IDE, SCSI, CD-ROM, TT uk, série du TT, `run_bus030_bench.py` (Entracte 16 792,
  fenêtre 16 641-16 896), palier fast. Corpus de démos : seule `hmmm` trame 4200 a bougé,
  attribuée par bissection à l'AJAX à 8,000 MHz ; images d'avant et d'après comparées (même
  scène, objet à un autre angle), empreinte relevée à nouveau.

## 2026-12-05 — MFP : décompte engagé à l'arrêt ; ST Connexion débloqué, Obnoxious réduite

- **Punish Your Machine, écran ST Connexion** (F8 du menu HELP) : noir définitif, il s'affiche
  et égale Hatari au pixel. Sa routine de sauvegarde du MFP (`$4F50`) pulse Timer A (TACR=1 puis
  0 à 12 cycles) jusqu'à lire 01 ; chez NeoST l'arrêt annulait toujours le décompte. Correction
  `Mfp::storeStoppedCounter` (`tickLatched`) : un arrêt tombé entre le basculement du prescaler
  (div-ième front) et le décompte (front suivant) n'annule pas ce décompte, à 01 il recharge et
  produit la fin de comptage. [D] RTL MiSTery `atarist/mfp_timer.v:119,145-177,202 @ a00deb5` ;
  [B] MC68901 janv. 1984 § 5.1.1 pour la recharge ; [C] contrat de la routine ; [F] MiSTery laisse
  00 à 01. Les dates d'un timer qui court ne changent pas. Plage essayée : avance du premier
  décompte 0 → noir, 1, 2, div − 1 → l'écran ; la correction vaut la borne basse.
- **La règle d'arrêt d'Hatari reste refusée**, et le titre qu'il cite pour elle la contredit :
  avec un départ qui décompte, elle bloque ST Connexion (`docs/HATARI_DIVERGENCES.md`).
- **Obnoxious** : balayage sans lanceur (48 délais, 8 graines) : 15 gels sur 56 avant, 6 après
  (10,7 %). Hatari @ `36a8acf0` passe le cas fatal par sa règle refusée ; le 984 du DSP est une
  constante du programme DSP ; le lanceur du banc reste.
- **Accès au MFP du Falcon, chiffrés et non appliqués** : [B] schéma rév. A f. 2-3, [B] Service
  Guide C303062-001 § 2.1.5.4 et 2.1.8.2, [D] listings des GAL U63/U68 (R. Czuba 1997) : DSACK1
  = DTACK · AS retardé de deux fronts, sans registre ; cycle d'E/S de 4 horloges au moins
  (confirme le modèle) ; un accès MFP vaudrait ~5 à 12 horloges et non 12. Trois documents
  ajoutés à `tools/setup_silicon_refs.sh`.
- Étalon `punish_your_machine_stcnx` (`ref_kind` hatari) ; `run_etalons.py` apprend `disk_at`
  (changement de disquette daté). Selftest `mfp-pulse` : boucle de ST Connexion en puce nue.

## 2026-12-05 — Obnoxious tranchée, remise fiea du 68030, Audio In au banc, TT-RAM partout

- **Obnoxious (Inter) : une course de la démo, prouvée et chiffrée.** Elle écrit TDDR pendant
  que le Timer D de TOS compte encore (/4, TDDR = 2), puis l'arrête : si le compteur ne passe
  pas par 01 entre les deux écritures (21 cycles chez NeoST, période de 26,11), il reste à 1
  ou 2, l'interruption tombe en pleine initialisation du mixeur et celui-ci boucle sur une
  taille de bloc nulle ([B] MC68901 § 5.2.1-5.2.2 ; trace datée et désassemblage). Le quartz
  du MFP est libre face à l'oscillateur de 32,084988 MHz du 68030 et du VIDEL ([B] schéma
  Falcon rév. A, f. 1 et 3) : la phase change à chaque lancement. Balayage du départ sur 48
  trames : 9 lancements figés (18,8 %, 19,6 % attendus ; 10, soit 20,8 %, sur le binaire
  final, rejoué en relecture). L'explication précédente (dérive
  Timer D/VBL, 8 %) était fausse. Le banc lance la démo par un lanceur à 10 VBL, phase saine ;
  empreintes 3 600, 4 800, 6 000 (`docs/CASE_STUDIES.md`).
- **Remise du cache de données selon le tableau fiea** ([B] MC68030 UM § 11.6.2) : derrière
  un immédiat ou le second mot de l'instruction (ADDI…CMPI, BTST… `#,<ea>`, MULS.L, DIVS.L,
  CMP2), `#,(d16,An)`, `#.L,(An)` et `#.L,-(An)` ont une queue nulle et ne sont plus remis
  (patch Moira `fieaImm`). `(An)+` garde sa remise : tête 0, queue 1 au tableau fea (la
  relecture précédente avait pris la tête pour la queue). Entracte : 16 792 tours, inchangé.
- **Trame $B du 68030** : les images des étages sont lues par `mmu.peek`, sans entrée d'ATC,
  bit U ni cycle de bus (selftest « 68030 sous PMMU », cas 10).
- **Crossbar** : une lecture DMA qui démarre sur la liaison décalée (handshake vers le DSP à
  32 MHz) recommence comme la première ([C] Lockup, [B] Toolkit Hardware.29 ; [F] au-delà de
  la première lecture). Musique de Lockup identique à l'octet.
- **Audio In** : `cd_audio=audioin` relu et réécrit par `neost.cfg` et `--from-cfg`, entrée
  « Falcon Audio In (with the PSG) » dans la liste *CD audio* du GUI (vue au GUI réel) ;
  `run_cdrom.py` la juge (piste en phase : sinus quand l'ADC écoute le PSG, silence sur le micro).
- **TT-RAM jusqu'à 1 024 Mio sur Android, 256 Mio sur le web**, grammaire `parseTtRamMiB` de
  `neost.cfg` (`tt_fast_ram=`, `?ttram=`) ; `check_web_jspi.mjs` (drives, machines) tout vert.
  La page s'arrête à 256 Mio ([F]) : le tas wasm plafonne à 2 Gio et un état sauvegardé recopie
  toute la carte.
- **Juge NetBSD du TT** : invites relevées à l'écran, marges portées à 300 trames au moins
  (1 000 après la lecture du ramdisk) ; il tape toujours à dates fixes.
- **Banc des démos** : une capture à plus de 98 % d'une même couleur ne juge rien et fait
  échouer le titre ; R U Exp 3000 et 4200, Electric Night 6000, Papa 5400, Warum 3000 et
  Chaos A.D. 4200 remplacées. Empreintes relevées après comparaison des captures avant/après
  (mêmes scènes à d'autres instants, effet de la remise fiea) : Django 2400/3600, Electric
  3000, Yepyha 3000/4800, Enrage 6000, Lockup 3600/5400, Warum 6000, 124 Beers 4800, Stocasto
  3000/4800, Elegant Machinery 4800 ; in2ition 4800 (déjà différente à `c7b97226`) relevée
  après examen (bokeh entre deux titres). Machines 68000 : empreintes d'état identiques.

## 2026-12-05 — 68030 : opérandes, trames de faute, désassembleur, banc des cycles

- **Chaque opérande du 68030 compte pour lui-même.** Deux opérandes consécutifs en mémoire
  (CMPM `(An)+,(An)+`, MOVEM) passaient pour la suite d'un seul : 2 horloges de trop par
  opérande après le premier. Moira numérote ses transferts d'opérande (`operandSeq`, patch) et
  `bus030Cycle` ne prolonge un cycle que dans le même ([B] MC68030 UM § 7.2.3, § 11.6). La
  remise du cache de données ne vaut plus pour le format complet de l'extension, indirections
  comprises (queue 0, tableau § 11.6.1).
- **Trames de faute du 68030.** Un défaut sur les premiers mots de la cible de JSR, BSR, RTD
  ou d'un gestionnaire d'exception est pris après l'instruction ou l'exception (PC = cible,
  SR chargé, adresse de retour ou trame de l'exception sur la pile), comme pour RTE, RTS, JMP
  et Bcc. Une interruption dont le gestionnaire fautait reprenait avant sans lui. La trame $B
  porte toujours l'adresse de l'étage B (PC + 4 pour un défaut de donnée, 0 avant), FC + RC
  pour un mot fautif en PC + 2 ([B] UM § 8.2 p. 8-27 ; [C] NetBSD `Lbe4`, Linux
  `bus_error030`). Selftest « 68030 sous PMMU », cas 4 à 9.
- **Désassembleur et traces.** Le débogueur et `--trace` désassemblent l'adresse logique à
  travers la PMMU (sans effet de bord) ; `--regs030` ajoute USP, ISP, MSP, VBR, CACR, SFC,
  DFC, TC et MMUSR en fin de ligne, sans toucher au préfixe comparé à MAME.
- **Banc versionné** `tools/run_bus030_bench.py` : les boucles de `FALCON_BRINGUP.md` et
  `TT_BRINGUP.md` se rejouent, avec la boucle de calibrage d'Entracte forgée mot pour mot :
  16 792 tours sous TOS 4.04, 16 774 sous EmuTOS 512, dans la fenêtre du fer (16 641-16 896).
  `neost-headless` écrit la durée de la trame (« frame length »).
- **Attente des puces 68000 sur TT et Falcon** : le Service Guide (bus 68000 du COMBO, DTACK
  par U63) et le Field Service Manual (le MCU attend le DTACK du MFP) montrent que l'attente
  propre s'ajoute au cycle d'E/S ; sa durée reste [F] (commentaire seulement).
- **NetBSD et la disquette.** Cause instruite : le pilote relance READ SECTOR 1,29 ms après
  l'IRQ au Falcon (0,54 ms au TT), l'ID suivant arrive 0,9 ms après la fin des données au
  format de TOS ([C] EmuTOS `flopfmt`, Hatari idem) : un tour par secteur au Falcon, un secteur
  sur douze au TT. Le juge NetBSD du TT, en échec depuis 4e7be68e (touches tapées avant les
  invites), est recalé.
- Empreintes du corpus de démos relevées après comparaison des captures : mêmes scènes à
  d'autres instants, sauf Obnoxious, qui se fige désormais (course de la démo entre son
  Timer D et l'initialisation de son mixeur ; TODO). Machines 68000 : empreintes d'état
  identiques (ST, STE, Mega STE).

## 2026-12-05 — Falcon : registres verticaux du VIDEL, musique de Lockup, Audio In

- **Musique de Lockup (Mystic Bytes).** Le programme DSP de la démo, désassemblé, décode un
  flux IMA ADPCM reçu du DMA en handshake à 32 MHz. Son premier mot lu est la durée du morceau
  en ticks, `$582F` = `(w0 << 2) | (w1 >> 14)` du fichier ; NeoST livrait d'abord le mot 0
  brut, et chaque bloc commençait un mot trop tôt. Le décalage de deux bits vaut désormais
  pour tout mot de la liaison et le premier mot ne fait que remplir le registre ([C] code et
  données de la démo). 45-60 s : 11,4 % d'échantillons saturés et une composante continue de
  -4 100 à -5 000 avant (binaire `5bdd4d2d`), 0,0 % et ~0 après. `dsp_lockstep` (55 740 instructions contre Hatari) :
  aucun écart de registre, l'ALU du DSP n'y était pour rien.
- **VIDEL : registres verticaux comparés au compteur à chaque ligne** (VDB/VDE : ligne
  affichée, Timer B et compteur ; VBB/VBE : ligne effacée ; VFT : fin de trame) et HBE, HBB
  et LWD latchés à chaque ligne ([D] Falcon_MiSTer `03d7ec28` ; la spécification VIDEL A5 nomme les compteurs DE/Blank
  sans dater la prise d'effet).
  `paintBorders` ne repeint plus une trame sans bordure dont les lignes sont celles de la
  trame. Selftest `testVerticalLive`, cas « vscan » de `run_falcon_video.py`.
- **DSP56001** : un créneau du SSI désactivé par TSR arrive à la matrice à zéro ([B] UM
  § 11.3.2.3.13, STD tiré à la masse sur le schéma rév. A) ; les accès à Y:$FFC0-$FFFF
  paient les états d'attente des E/S externes (wio du BCR, [B] UM § 3.2.2).
- **Entrée « Audio In »** du Falcon, mêlée au PSG avant le codec ([B] Service Guide
  § 2.2.2.1), sur option : `--falcon-audio-in WAV`, `--cd-audio audioin`. Le schéma rév. A
  ne lui donne aucune broche (la broche 9 de la prise vidéo y est la sortie AUDIO) : le son
  du CD reste par défaut sur `line`.
- Corpus de démos : 36 empreintes inchangées ; Enrage 6000 (86 pixels de l'animation),
  Whirlpool 6000 (même transition, palette à une autre phase) et Lockup 5400 (même scène,
  cubes à un autre instant) relevées de nouveau après comparaison aux captures d'avant.
- État v81.

## 2026-12-05 — Frontends du TT et du Falcon essayés pour de vrai

- **Vrai GUI, piloté par `--heat-at`** (configuration isolée) : fenêtre *Chips* du TT (SCC,
  SCSI, second MFP, SCU, NVRAM) et du Falcon (IDE, VIDEL, DSP56001 : pause, *Step DSP*,
  point d'arrêt posé d'un clic puis retiré, reprise) ; NVRAM du Falcon écrite sous TOS 4.04 :
  langue France → bureau en français au reset, mode `$001A` → démarrage en 640 × 480. Page
  Hard disks d'un TT dont une cartouche forgée verrouille le tiroir (PREVENT) : `.cue` refusée,
  éjection forcée, `.cue` insérée, liste *CD audio*. Page Memory : TT-RAM de 32 Mio sous TOS
  3.06 (« TT RAM 32768 KB », `ramtop` = `$03000000` dans la vue mémoire, qui lit aussi la
  TT-RAM à `$01000000`, comme l'explorateur de bitmaps).
- **TT-RAM jusqu'à 1 024 Mio partout** : `tt_ram=` de `neost.cfg` et `neost_tt_ram` de
  libretro acceptent, comme `--tt-ram`, tout multiple de 4 Mio jusqu'à 1 024 (une grammaire,
  `parseTtRamMiB`) ; la page Memory propose 512 et 1 024 Mio et garde un bouton pour une autre
  taille lue dans `neost.cfg`. La barre d'état du TT dit « 2 MB + 32 MB TT ».
- **Page web** : les fichiers d'un CD remplacé, refusé ou éjecté, et d'un disque dur
  remplacé, quittent le système de fichiers de la page (ils y restaient jusqu'à sa fermeture).
  `check_web_jspi.mjs` complet vert, six contrôles de plus, dont quatre sur le
  système de fichiers (en échec sur la page d'avant).
- **Shaders GLSL de libretro sans `#version`.** Dans RetroArch 1.22.2 (pilote gl, macOS), le
  contexte GL 2.1 refusait `#version 130` et RetroArch retombait sur son shader de base.
  `check_glsl.py` compile aussi en GLSL 1.10 et 1.50. Contrepartie : sous GLES 3, RetroArch
  ne pose plus `300 es` et les passes compilent en ES 1.00 (LIBRETRO.md). Le Falcon y a démarré sur une liste
  `.m3u` (`.ide` + `.cue`) ; la fenêtre gl s'est figée avant le bureau complet.
- **Non fait** : APK Android (pas de JDK 17 sur ce Mac, téléchargement refusé) ; émulateur
  Android ; capture du bureau Falcon avec le shader GLSL corrigé.

## 2026-12-04 — Cycles de bus du 68030 sur le Falcon et le TT

- **Chaque cycle physique du 68030 paie sa durée.** Moira comptait un cycle de deux
  horloges par opérande, la table du MC68030 UM § 11.6 pour un port de 32 bits. Sur le
  Falcon (bus de 16 bits, sans STERM), la ST-RAM fait quatre horloges par cycle ([B] Service
  Guide § 2.1.4) : un mot long écrit coûte huit horloges au lieu de deux. ROM et E/S à quatre
  ([F]). Sur le TT, la ST-RAM attend son créneau de 250 ns ([B] manuels TT) ; TT-RAM, ROM et
  E/S à quatre horloges ([F]). Les machines 68000 ne sont pas touchées.
- **Deux écarts de la table de Moira au 68030 corrigés** dans le cœur vendorisé : BRA en
  6 horloges au lieu de 10, et une horloge de moins au calcul d'adresse d'un opérande servi
  par le cache de données ([B] UM § 11.6.15 et § 11.4). La boucle de calibrage d'Entracte
  (EXA) passe de 13 314 à 16 792 tours par trame, dans la fenêtre de 16 641 à 16 896 qu'exige
  la démo ; elle continue au lieu de rendre la main.
- **Port hôte du DSP.** Trois horloges par octet perdent encore des mots au cas 5 de
  `run_falcon_dsp.py` malgré la ST-RAM à quatre : l'attente [F] reste au port.
- Banc de boucles forgées, avant et après, contre Hatari a03cd7c3 en `--cpu-exact` :
  `docs/FALCON_BRINGUP.md` § Cycles de bus du 68030, `docs/TT_BRINGUP.md` § idem. Selftest
  `testBus030Cycles`. TOS 4.04 démarre plus lentement (Entracte arrêtée à la trame 1 554 au
  lieu de 1 511) ; le cas 1 de `run_falcon_dsp.py` tourne 2 000 trames. Empreintes du corpus
  de démos relevées à nouveau : les scènes sont les mêmes, à d'autres instants.

## 2026-12-04 — Systèmes et pilotes réels sur le TT et le Falcon

- **HDDRIVER 13.02 démo, FreeMiNT 1.19 et NetBSD 11.1/atari comme juges** (médias
  téléchargés, licences et SHA-256 dans `docs/TEST_SOFTWARE.md` ; banc hors paliers
  `tools/run_os_judges.py --media DIR`, 77 sans média). HDDRIVER monte C: depuis le SCSI du
  TT et le SCSI ou l'IDE du Falcon. FreeMiNT, protection mémoire active, va jusqu'à XaAES ;
  un script bash relit des binaires, écrit un fichier, et un bloc libéré lu par un PRG
  forgé donne « MEMORY VIOLATION » avec l'adresse et le PC exacts. NetBSD (noyau ATARITT)
  s'autoconfigure, charge le ramdisk de sysinst depuis A:, lance `init`, l'installeur et un
  shell, dont un `dd` sur `sd0` est relu à l'hôte. Le noyau FALCON va jusqu'au root device.
- **68030 : défaut de prefetch sur la cible d'un saut pris après l'instruction, adresse de
  l'étage B.** NetBSD paniquait au premier `init` : la trame $B portait 0 en SP + $24 et, pour
  un défaut sur la cible d'un RTE, le SR et le PC d'avant le RTE. [B] MC68030 UM § 8.2
  p. 8-27 pour l'étage B ; [C] gestionnaire de NetBSD pour le SR et le PC (JSR, BSR et RTD
  pas encore couverts). Patch Moira
  consigné dans `NEOST_VENDOR.md` et `CPU_SWAP_GATE.md` ; selftest `tt_mmu030`, cas 3.
- **`make_hd_image.py` : 512 entrées de racine, pas 8 192.** `-r` de mformat compte des
  secteurs ; HDDRIVER sous TOS 3.06 ne lisait plus rien d'une telle partition (Hatari idem).
  Le donneur d'amorçage peut être une image hybride MBR + Atari (démo de HDDRIVER 13).

## 2026-12-04 — Démos Falcon et TT, troisième passe : Dynamite, TT-Highres, Knockout, Bound 4

- **`--desk-mode HEX` (Falcon, TOS 4).** Pose le mot vidéo de la NVRAM et la ligne `#E` de
  l'INF virtuel de `--auto` ; le bureau de TOS 4.04 suit cette ligne ([C] exécuté : NVRAM
  `$0022` seule → bureau en ST basse ; INF `#E … 00 22` → bureau `$0022`). Un `NEWDESK.INF`
  à la racine du dossier GEMDOS du programme lancé sert aussi de base à l'INF virtuel quand
  `C:` n'est pas le lecteur de démarrage. Cycedelic Knockout (Mugwumps), qui refuse le bureau
  compatible ST, tourne jusqu'au bout de ses écrans (cas `tos4-desk-mode`, `tos4-user-inf`).
- **Dynamite (Unit 17) sur TT : fidèle.** La démo choisit elle-même la TT moyenne
  640 × 480 et recopie chaque image 320 × 200 en mosaïque 2 × 2 dont un masque choisit les
  quadrants ; les barres du bas sont son égaliseur, dessiné par une palette TT réécrite à
  chaque ligne, que Hatari ne peut pas montrer (rendu du TT d'un bloc à la VBL).
- **TT-Highres (tSCc) : alignement fidèle.** Une palette par ligne, écrite 2 à 9 cycles après
  la fin du DE ; le rendu hors ligne des écrans et des palettes vidés n'est cohérent qu'avec
  la palette k sur la ligne k. Les stries viennent des données (16 couleurs par ligne et par
  trame, deux trames alternées à 30 Hz).
- **Bound 4 (Crac)** : la sphère de verre rebondit 15 000 trames durant, comme sur la capture
  de pouet ; Hatari se fige sans elle.
- **TT-RAM de 32 à 256 Mio dans le GUI** (page Memory) et le cœur libretro (`neost_tt_ram`).
- **Banc `run_falcon_demos.py`** : seize titres de plus (Knockout, Bound 4, SV 2k19, Stocasto,
  Plasma50, Terrorise Your Soul, Time Out, Chaos A.D., TT-Noise…) ; toutes les empreintes
  dépendent de la cadence du 68030.

## 2026-12-04 — VIDEL ligne à ligne, carte mère du Falcon et du TT

- **VIDEL : timings horizontaux pris au début de chaque ligne.** HHT, HDB, l'horloge (VCO
  bit 2) et la largeur de pixel (VMD bits 3-2) écrits en cours de trame valent dès la ligne
  suivante ([D] Falcon_MiSTer `03d7ec28`) : longueur de ligne, HBL, Timer B, rendu,
  compteur vidéo, VFC et HHC suivent la grille ; une ligne d'autre cadence est posée au temps
  dans l'image. Registres verticaux, VMD bits 0-1, HBB, HBE et HSS restent pris à la trame ([F]) ; HDE ne
  change pas une ligne (DE de LWD pixels, comme Falcon_MiSTer). Cas forgé
  de `run_falcon_video.py` (HHT doublé mesuré par le Timer A, VMD à deux horloges par pixel) ;
  état v79.
- **VIDEL : retard HDB → DE du VTG Cook Book d'Atari** ([B] rév. A2, 12-12-91) : 2 pixels de
  moins que Hatari en plans Falcon ; avec lui, les tables de TOS 4.04 font tomber la fin du
  DE (HDE + d3) exactement après LWD pixels. Bordure gauche RGB 320 × 200 : 38 au lieu de 40.
  Banque de couleurs aussi en deux couleurs et polarité mono par le bit 0 ([B] spécification
  du VIDEL rév. A5).
- **Falcon : GPIP2 = IRQ de l'ACIA MIDI** (schéma rév. A feuille 2 relu à 400 dpi), **blitter
  à 16 MHz** selon le bit 2 de `$FF8007` (diagnostics Sparrow d'Atari, TOS 4.0x ; cinq cycles
  de 16 MHz par accès, Release Notes de 1992). GPIP7 reste SNDINT sous TOS 2.07 (schéma).
- **TT : retard XSINT → TAI.** Le 74LS164 U309 se lit à 300 dpi (A = B = CLR) : la montée
  de TAI arrive au 8ᵉ front de CLK2, la descente aussitôt (`DmaSound`, source `TT_TAI`).
- **TT-RAM de cartes tierces** : `--tt-ram` de 4 à 1024 Mio par pas de 4 ([D] Hatari).

## 2026-12-04 — TT et Falcon : outils d'observation et débit du 68030

- **Vues des puces et du 68030** (`core/DebugReport`), sans effet de bord, le même texte dans
  la fenêtre *Chips* du GUI et `neost-headless --inspect-at N VUES` : registres de contrôle du
  68030, PMMU (traduction d'une adresse logique, `--translate`), FPU, DSP56001, VIDEL,
  Crossbar, IDE, MFP et second MFP du TT, SCU, SCC, 5380 et DMAC, NVRAM décodée. L'empreinte
  d'état est la même avec et sans vues (cas de `check_headless_options.py`).
- **DSP56001 au débogueur** : désassemblage de P:, mémoires X/Y/P, pas à pas, points d'arrêt
  (clic dans le GUI, `--dsp-break` au headless ; hors état, testés seulement s'il en existe).
  Un arrêt fige le DSP avant l'instruction ; le 68030 s'arrête là où le DSP a été rattrapé
  (port hôte, tranche du DSP ou VBL), donc jusqu'à une trame plus tard.
- **Éditeur de la NVRAM** (TT, Falcon) : langue, clavier, format de date, délai, mode vidéo
  de démarrage du Falcon, ID SCSI ; somme de contrôle refaite à l'écriture.
- **Adresses 32 bits** au TT dans le débogueur et l'explorateur de bitmaps ; fenêtre CPU 68030
  (piles, VBR, CACR/CAAR, PMMU, FPU) ; le rapport de `--break` montre ces registres.
- **Débit du 68030** : `Bus::busFaultN` prend sur 68030 le raccourci de la RAM et de la ROM,
  `renderTtLine` sans relecture de ses membres. TT −5,1 %, Falcon −3,5 %, EPlay −3,8 %
  d'instructions de l'hôte, empreintes d'état, captures et son identiques
  (`docs/PERFORMANCE.md` § 7). `run_perfbench.py --budget` mesure aussi le TT et le Falcon.

## 2026-12-04 — Audio CD, et lecteurs de CD et disques durs dans tous les frontends

- **Feuilles `.cue` et audio CD.** Le lecteur de CD-ROM du TT et du Falcon lit les feuilles
  CDRWIN (`io/CdImage` : pistes audio et données, MODE1/2048, MODE1/2352, MODE2, index,
  pré-gap, sessions, MCN, ISRC). Il joue les pistes audio : PLAY AUDIO(10)/(12)/MSF, PLAY
  AUDIO TRACK INDEX en SCSI, PAUSE/RESUME, STOP. READ SUB-CHANNEL rend le statut audio, la
  position et l'index. READ TOC sert plusieurs pistes et sessions, READ CD les tranches du
  secteur brut ; la page `0Eh` règle les voies et le volume ([B] SCSI-2 § 14, SFF-8020i,
  MMC). Format d'état v79.
- **Où va le son.** Par défaut, la sortie ligne du lecteur est mêlée côté hôte ; c'est le
  seul chemin du TT, qui n'a pas d'entrée audio. Sur le Falcon, `--cd-audio mic` la branche
  sur la prise micro, par l'ADC du codec ([B] Toolkit Falcon030 Hardware.33). Clé
  `cd_audio=`, liste *CD audio* du GUI, option `neost_cd_audio` de libretro.
- **Banc.** `tools/run_cdrom.py` forge un disque mixte avec une piste sinusoïdale. Il le joue
  depuis le 68030 et juge le sous-canal (11h, 13h, 15h) et le dump son : sortie ligne,
  prise micro, silence. Il juge aussi la reprise d'état en pleine lecture.
- **libretro.** Contenus `.cue`. Les disques compacts d'une liste vont dans Disc Control, après
  les disquettes : le tiroir se referme sur un autre disque, et un état pris avec un autre
  disque de la liste se reprend. Option `neost_cd_drive` : lecteur ATAPI sur l'IDE du Falcon.
- **Android et web.** Page DRIVES de l'APK : disque dur (SCSI 0 du TT, IDE maître du Falcon)
  et disque compact (SCSI ID 6). La TT-RAM se règle dans la page ROM (`machine.cfg`). La
  page web offre *Hard disk image…*, *CD image…* (`.iso`, ou `.cue` avec ses fichiers) et
  une liste TT-RAM (`?ttram=`).

## 2026-12-04 — Démos Falcon et TT : Lockup, Delta, Elegant Machinery ; NVRAM selon TOS 4.04

- **Handshake DMA → DSP tenu.** Tant que le DSP tient PC4 haut, la lecture DMA lui passe un
  mot à chaque créneau ([B] Toolkit Hardware.29, horloge gatée) ; le Crossbar n'en livrait
  qu'un par écriture de PC4, comme Hatari. Lockup (Mystic Bytes) mixe sa musique sous la
  minuterie du SCI et en attendait un second : DSP bloqué, 68030 sur TXDE, écran noir après
  « launching » depuis la modélisation du SCI (premier commit mauvais du bisect : `b5e51de0`).
- **Octets pairs `$FF8902-$FF8912` du Falcon à `$00`.** Lockup lit le compteur du DMA par un
  mot long en `$FF8908` ; avec `$FF` (Hatari), son compte de lecture devenait `$FF000400`.
  Elle tourne sur un Falcon de 4 Mio : l'octet y est nul (falconfpga aussi).
- **Fread de longueur « négative » sous TOS 4.** TOS 4.04, exécuté sur une disquette, lit
  la longueur non signée jusqu'à la fin du fichier ; le disque GEMDOS hôte rendait 0 octet,
  et Delta (Lineout), qui charge ses modules par `Fread(h, -1, …)`, rentrait au bureau.
- **NVRAM du Falcon et INF virtuel alignés sur TOS 4.04.** Désassemblé puis exécuté : après
  un reset de la NVRAM ou devant une somme fausse, TOS 4.04 démarre en `$0082` (ST basse,
  60 Hz en RGB), et son bureau sans `NEWDESK.INF` s'ouvre en ST basse quel que soit le mode de
  la NVRAM. La NVRAM de mise sous tension porte `$0082` (au lieu de `$010A`|PAL en RGB,
  `$001A` en VGA) et l'INF virtuel ne suit plus la NVRAM (Are You Experienced? tourne de
  nouveau). Délai de démarrage (32 s dans la table de reset), format de date et SCSI : ceux
  d'une NVRAM configurée.
- **TT-RAM de 32 à 256 Mio** (cartes de tiers, notice Storm & Thunder) : Elegant Machinery
  (Evolution) charge une piste de 24,5 Mio et ne tournait pas avec les 16 Mio d'Atari.
- **Corpus élargi** de huit titres choisis pour leurs écrans et leurs cycles ; Entracte (EXA)
  mesure la vitesse du 68030 : NeoST 24,1 horloges par tour de sa boucle, le fer 19,0-19,3,
  Hatari 12,0 (TODO « Cycles de bus du 68030 sur le Falcon »).

## 2026-12-04 — Démos de la scène sur le Falcon et le TT

- **Corpus de démos et banc `tools/run_falcon_demos.py`.** Trente et une productions
  freeware (pouet.net ; URL, groupe, année, configuration et SHA-256 dans
  `docs/TEST_SOFTWARE.md`), lancées par le disque GEMDOS hôte et `--auto` sous TOS 4.04
  (Falcon, RGB) et TOS 3.06 (TT), comparées à Hatari a03cd7c3 lancé de même : 21 titres
  sur 29 sans défaut visible, dont cinq balayages que Hatari rend faux. Verdicts titre par
  titre : `docs/CASE_STUDIES.md` § *Démos Falcon et TT*. Le banc rejoue les titres quand
  `--corpus` désigne le dossier extrait (empreintes de captures, échelon `snapshot`) et se
  saute sinon ; son cas forgé `tos4-relative-open` ne dépend d'aucun média.
- **Lecteur courant du disque GEMDOS hôte sous TOS 4.** TOS 4.02 et 4.04 ne tiennent pas
  l'octet `p_curdrv` de la basepage (0 alors que `Dgetdrv` rend 2, relevé par un programme
  sonde ; TOS 1.04, 1.62, 2.06 et EmuTOS y ont 2) : une ouverture relative partait vers A:
  (EPTHNF), et EKO System, Are You Experienced?, Electric Night, in2ition, Lockup, Yepyha
  revenaient au bureau. Sous TOS ≥ 4 (hors EmuTOS), le dernier `Dsetdrv` fait foi, comme
  chez Hatari.
- **VIDEL : largeur présentée portée à 2 048 pixels.** « 1600 x 600 » (Archangel) affiche
  1 600 pixels en 4 plans (LWD = `$190`, VMD = `$A`) ; la limite de 1 024 en coupait la
  droite. Borne d'état du cœur libretro : 2 048 × 1 024.

## 2026-12-04 — Falcon030 : le port hôte du DSP au rythme du 68030

- **Port hôte de 8 bits, quatre horloges par octet.** Le 68030 écrivait au port hôte
  (`$FFA200-$FFA207`) au rythme de sa table d'instructions, comme sur un port de 32 bits sans
  attente : une rafale sans poignée de main allait plus vite que la boucle de lecture du DSP.
  [B] Schéma rév. A feuilles 11 et 13 (HD0-7 sur D24-D31), Service Guide § 2.1.8.5 (U44 :
  DSACK0), MC68030 UM § 7.2.1 et § 7.2.8 : chaque octet est un cycle asynchrone d'au moins
  trois horloges, STERM n'est pas câblée. [F] Une attente de plus par octet, la plus petite
  que tolèrent Warum et Autowaschen Verboten (calcul au UM : 11 horloges sans attente pour
  leur `move.w (a2)+,(a3)`, contre 13 exigées par leur boucle DSP de 26 Tc). Crochet de
  l'adaptateur (`Cpu68k.cpp`, `dsack` et `dspHostCycles`), Moira inchangé.
- **DSP rattrapé à la fin du cycle de chaque octet**, et non plus au début de l'instruction :
  TXL d'un `move.l` arrive 14 horloges après le début de l'instruction, TXH 6.
- **Juges de la scène** : Warum, Autowaschen Verboten (Lazer), Hmmm (Escape), Papa Was A
  Bladerunner et EKO System (EKO), Sonolumineszenz 1.2 (Avena) passent leur chargement DSP
  et tournent (`CASE_STUDIES.md` ; Autowaschen demande aussi le lecteur courant GEMDOS de
  TOS 4, branche ttf-demos) ; ROM de bootstrap : 34 mots perdus sur 512 avant, aucun
  après. Mesures contre le profileur de Hatari a03cd7c3 dans `FALCON_BRINGUP.md`.
- Gardes : `testFalconHostBusCycles` (selftest) et cas 5 de `run_falcon_dsp.py` (rafales
  vers la ROM de bootstrap puis vers une boucle de 26 Tc ; tourne aussi sous l'EmuTOS 512 Kio).
  Format d'état inchangé (v78).

## 2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants

- **SCI du DSP56001** (`Dsp56001Sci.cpp`, [B] DSP56000 UM § 11.2) : registres, minuterie
  périodique, émission et réception, resets ; masques d'interruption lus dans SCR et non
  plus dans PBC (défaut repris d'Hatari). Sur le Falcon les broches ne sortent pas ([B]
  Toolkit Hardware.26) : RXD au repos, SCLK sans horloge ([F]). Le saut des boucles
  d'attente et WAIT s'arrêtent aux échéances du SCI.
- **BCR** : états d'attente des accès externes (UM § 9.2.2, tableau A-14) ; les chargeurs
  de TOS 4.04 le mettent à 0.
- **ADC vers la matrice** : le PSG (sonde datée `PsgAdcTap`, second générateur YM2149) ou le
  micro, voie par voie, avec gain et saturation (`$FF893C`). `--falcon-mic WAV` injecte un
  enregistrement au micro, `--falcon-ext-clock` une horloge sur EXCLK. Sous TOS 4.04, un
  carré du PSG de 1 958,3 Hz est enregistré par `devconnect` à 1 956,7 Hz
  (`run_falcon_sound.py`, cas 4).
- **Mode réseau du SSI** : jusqu'à huit créneaux par trame, TDE à chaque créneau ;
  enregistrement de quatre pistes stéréo depuis le DSP.
- **Appels DSP de TOS 4.04** : `Dsp_GetWordSize`, `Dsp_GetProgAbility`, `Dsp_Hf0`-`Dsp_Hf3`,
  `Dsp_HStat`, `Dsp_TriggerHC`, `Dsp_BlkWords`, `Dsp_BlkBytes`, `Dsp_DoBlock` et
  `Dsp_MultBlocks` vérifiés (`run_falcon_dsp.py`, cas 4).
- **`--auto` sur Falcon** : l'INF virtuel de TOS 4 prend le mode de démarrage de la NVRAM ;
  EPlay 1.69 démarre sans disquette d'INF.
- **Juges de la scène** : Hmmm (Escape) et Warum (Lazer) bloquent sur des rafales
  d'écritures au port hôte plus rapides que le DSP (mots écrasés dans TX, signalés par
  `NEOST_DSP_TRACE`) ; le coût d'un accès du 68030 au port hôte reste à sourcer (TODO).
- Format d'état v78 (SCI, sonde du PSG).

## 2026-12-04 — Cache du TT après un DMA SCSI, CD-ROM dans le GUI et libretro

- **Rafale de remplissage des caches réservée à la TT-RAM.** Sous TOS 3.06, MetaDOS 2.60
  (`CDARGEN.BOS`) et `FALCON.BOS` lisaient sur le CD-ROM SCSI un mot long du secteur
  précédent. TOS pose CACR `$3919` ; le chemin SCSI du pilote ne vide pas le cache après un
  DMA (seul son chemin ACSI le fait), mais la ligne périmée venait d'une rafale que Moira
  lançait depuis toute mémoire de 32 bits. [B] Schéma C301762-001 f. 1 et 11 : CBACK ne
  vient que de la carte TT FAST RAM ; [B] MC68030 UM § 6.1.3 : sans CBACK, une seule entrée ;
  [D] Hatari `memory.c @ a03cd7c3` d'accord. Nouveau délégué `cback` de Moira (défaut =
  comportement amont), surchargé pour le TT ; consigné dans `NEOST_VENDOR.md` et
  `CPU_SWAP_GATE.md`. Les deux pilotes lisent le témoin exact sous TOS 3.06, avec ou sans
  TT-RAM. Garde `testTtCback` ; cas dans `CASE_STUDIES.md`. Le pilote reste non cohérent
  ([F] sur le fer, tranché par un vrai TT).
- **Lecteurs de CD-ROM dans le GUI, `neost.cfg` et libretro.** Page Hard disks : case
  *ATAPI CD-ROM drive* par unité IDE du Falcon, liste *SCSI CD-ROM drive* (ID 0 à 6) sur le
  TT et le Falcon, insertion à chaud (ISO de `hd/` ou chemin), éjection, forcée quand
  l'Atari a verrouillé le tiroir. Clés `ide_cd=`, `ide2_cd=`, `scsi_cd=ID:ISO`, relues par
  `--from-cfg`. Cœur libretro : contenu `.iso` (seul ou dans une `.m3u`) sur le SCSI ID 6,
  Falcon030 en machine automatique sauf disque `.scsi` (TT) ; extension déclarée dans
  `neost_libretro.info`.

## 2026-12-04 — TT030 et Falcon030 sur Android, le web, la borne et tous les paquets

Décision de l'auteur : les deux profils (toujours « experimental ») sont proposés partout,
avec l'EmuTOS 512 Ko (`etos512us.img`, `etos512fr.img`, GPL) embarqué.

- **Android.** La page ROM a huit entrées : l'EmuTOS 512 Ko y figure pour le TT030 et pour
  le Falcon030 (`AndroidRoms.hpp` ; `rom.cfg` nomme le fichier et la machine, l'ancien format
  se relit). Sous la liste, six rangées règlent la RAM, le moniteur et la sortie écoutée des
  deux profils (`machine.cfg`) ; RAM et moniteur redémarrent à froid la machine en marche, la
  sortie change à chaud. Le changement de ROM pose la RAM du profil (1 Mo sur la famille ST,
  qu'un passage par le TT laissait à 4 Mo), le quartz de `resolveQuartz` et le moniteur.
  L'aspect suit la règle du web et de la borne : la moyenne résolution du ST sortait deux fois
  trop large, et un 320 × 480 l'aurait été deux fois trop peu. Les listes du menu défilent au
  doigt (elles ne défilaient qu'à la barre ; ajouté après la séance d'émulateur, compilé mais
  pas rejoué). `stage_assets.sh` embarque les six EmuTOS ;
  `NEOST_GRADLE_JOBS` borne les compilations natives de Gradle (poste de 8 Go). Joué sur
  l'émulateur Android arm64 API 36, APK debug : Falcon VGA, Falcon RGB (840 × 491) et TT mono
  (1280 × 960) jusqu'au bureau, choix repris à la relance, retour au ST en 1 Mo. L'APK debug
  (-O0) y amorce le Falcon en 40 s à 2 min selon la charge du Mac ; jamais lancé sur un appareil.
- **Web.** `?machine=tt|falcon` démarre sur l'EmuTOS 512 Ko préchargé ; la page ne propose que
  les tailles de RAM du modèle (défaut 4 Mo), `?monitor=vga|rgb|tv` pose le moniteur du Falcon,
  le bouton *Screen* le mono (TT 1280 × 960, Falcon 640 × 400 vus dans Chrome for Testing).
  Scénario `machines` de `check_web_jspi.mjs` : bureau en 15 s (TT), 12 s (Falcon) et 12 s
  (Falcon 14 Mo en RGB). Bundle de ~16 Mo.
- **Borne et Pi.** Rien à changer au menu manette, qui ne choisit pas la machine : la recette
  (`machine=` de `neost.cfg`, `etos512*.img`) est dans `docs/KIOSK.md` et le README du Pi.
- **Paquets et CI.** `tools/smoke_package.sh` amorce le TT et le Falcon sur l'EmuTOS 512 Ko du
  paquet (phase 2b) ; le job `pixel` lance `run_tt_boot.py emutos` et les deux bureaux. Le
  `.info` libretro déclare `etos512us.img` (`firmware2`), son README décrit le Falcon030.

## 2026-12-04 — GUI, configuration et paquets du TT et du Falcon

- **Bisect à travers `tt-falcon`.** `tools/bisect_build.sh`, pour `git bisect run`,
  construit la révision courante et rend 125 si elle ne compile pas, puis lance le test
  donné (dossier dans `NEOST_BUILD` ; un plantage du test compte « mauvais »). Les commits
  `ea0dadfb`, `4b286799`, `6a485e22` et `d2ab3a60` ne compilent pas seuls : `DEV.md` § Bisect
  le note. Essayé dans un worktree jetable : `ea0dadfb` rend 125 (`TtScsi.cpp:144`),
  `c9cc7154` construit et rend 0 ; codes de sortie du test vérifiés (1, 139 → 1, 125 → 1).
- **EmuTOS 512 Kio dans les paquets.** `packaging/stage_free_data.sh` (macOS, AppImage,
  Windows, Raspberry Pi) et `packaging/libretro/package_libretro.sh` embarquent
  `etos512us.img` et `etos512fr.img` : un paquet avait les profils TT030 et Falcon030 sans
  TOS libre pour eux. Le choix automatique de la page Machine prend l'EmuTOS 512 pour ces
  machines (vérifié dans le vrai GUI : ST sous `etos192fr`, clic TT030 → « ROM switched to
  etos512fr.img », Apply → « TT030 … etos512fr.img ») ; un `neost.cfg` sans `rom=` qui demande
  un TT ou un Falcon démarre sur `etos512us.img` au lieu du 192 Ko. Paquets construits à
  blanc : six EmuTOS dans les deux. Android et web : non faits, ces frontends ne proposent
  pas les deux machines (TODO « EmuTOS 512 Kio sur Android et le web »).
- **L'explorateur de bitmaps suit l'écran du VIDEL.** Sur Falcon, « Follow screen » lisait
  le Shifter ST ; il était désactivé, la lecture restait manuelle et en gris. Il suit désormais
  la base du VIDEL, sa profondeur (1, 2, 4, 8 plans, ou 16 bits RGB565 décodés sans palette),
  le pas d'une ligne (LWD + LOF) et la palette (STE en mode compatible jusqu'à 4 plans,
  Falcon sinon, banque de SPSHIFT en 4 plans), par des accesseurs en lecture
  (`videlBitmapLayout`, `videlBitmapPalette`, `Videl::falconPaletteByte`) ; le modèle du
  VIDEL n'est pas touché. Vérifié dans le vrai GUI sous EmuTOS 512 Kio : bureau VGA
  640 × 480 en 4 plans à ses couleurs ; le programme de `run_falcon_video.py` en
  320 × 480 true colour à `$300000` et en 256 couleurs, l'image du ST reproduite. Contrôles
  dans `neost-selftest` (pas, 16 bits, palette Falcon).
- **Page Hard disks du TT : le SCSI avant l'ACSI.** À la taille de fenêtre par défaut, le
  champ de chemin SCSI tombait sous la barre de défilement horizontale de la page. Le SCSI,
  port de disque dur du TT, passe désormais en tête (après le GEMDOS), l'ACSI ensuite ; le
  Falcon garde IDE puis SCSI. Vérifié dans le vrai GUI d'un TT, sans défilement : clic dans
  le champ, chemin tapé, Entrée → « [disk] target 0 », barre d'état « SCSI: tt.scsi ».
- **Port du modem et appels entrants dans le GUI.** Page Network : liste *Modem port*
  (USART du MFP, Serial 1 du TT, Modem 2 sur le canal B du SCC du Mega STE, du TT et du
  Falcon ; seuls les ports de la machine sont proposés) et champ *Answer calls*
  (`[0.0.0.0:]port`, vide = sans écoute) ; le port réellement écouté s'affiche. Clés
  `modem_port=` et `modem_listen=`, relues par `--from-cfg` ; un port absent de la machine
  branche l'USART du MFP avec un avertissement, au lieu du refus de `--modem-port`. Le modem
  se rebranche à chaud quand le port ou l'écoute change. Vérifié dans le vrai GUI d'un TT :
  passage de RS-232 à Serial 1, écoute ouverte (« answers calls on 127.0.0.1:49224 »),
  connexion TCP acceptée (`nc`) ; relecture des deux clés au démarrage ;
  `check_headless_options.py` (TT Serial 1 + écoute, ST avec `modem_port=modem2` retombé sur
  le MFP) ; aller-retour des clés et grammaire de l'écoute dans `neost-selftest`.
- **Ordre des octets IDE imposé depuis le GUI, `neost.cfg` et le cœur libretro.** Page
  Hard disks du Falcon : une liste *Byte order* (Auto, Disk (ATA), 68030) sous chaque unité ;
  clés `ide_order=` et `ide2_order=`, relues par `--from-cfg` ; un changement redémarre
  l'unité montée. Option libretro `neost_ide_order` (redémarrage), posée au montage ;
  l'annonce du montage ajoute « (68030 byte order) » quand l'image est lue dans cet ordre.
  Vérifié : clic dans le vrai GUI (journal « [disk] IDE master byte order: ata »), lecture de
  `ide_order=cpu` au démarrage (« (forced) ») ; `check_headless_options.py` (auto, cpu, ata
  rejoués par `--from-cfg`) ; `run_libretro.py` cas `falcon_ide_order` (EmuTOS monte C: dans
  les deux ordres, l'annonce change). Aller-retour des clés dans `neost-selftest`.
- **Sortie écoutée dans le GUI, et trois retouches du Falcon vues en test réel.** La page
  Sound propose, sur Falcon et sur TT seulement, la prise écoutée : casque, moniteur ou
  haut-parleur interne pour le Falcon ; sortie ligne ou haut-parleur pour le TT. Les clés
  `falcon_output=` et `tt_output=` de `neost.cfg` sont relues par `--from-cfg`, et le
  réglage s'applique à chaud (`Machine::setFalconOutput`, `setTtSpeaker`). La barre d'état
  du Falcon disait « 60 Hz NTSC » sur un écran VGA : elle donne désormais la cadence de
  trame du VIDEL et le moniteur (« 60 Hz VGA »), et ouvre la page Screen. La fenêtre du
  CPU s'intitule « CPU 68030 » sur TT et Falcon ; son identifiant ImGui reste celui de
  « CPU 68000 », l'ancrage et `imgui.ini` ne bougent pas. La page Memory du Falcon a son
  aide propre (1, 4 ou 14 Mio, pas de TT-RAM). Vérifié dans le vrai GUI, piloté par
  `--heat-at` : clic sur *Internal speaker* (journal « [audio] sound heard: Falcon030
  speaker »), lecture de `tt_output=speaker` au démarrage d'un TT, captures de la barre
  d'état, de l'onglet et de la page Memory. Aller-retour des clés dans `neost-selftest`,
  rejeu par `tools/check_headless_options.py`.

## 2026-12-04 — TT030 et Falcon030 : restes des lots

- **Falcon et TT dans un vrai RetroArch.** RetroArch 1.22.2 (macOS, Vulkan), configuration
  isolée par `tools/retroarch_try.sh` : le Falcon démarre EmuTOS 512 Kio sur une liste
  `.m3u` de deux images `.ide` (maître dans l'ordre du disque, esclave au format du 68030)
  et montre C: et D: au bureau ; le TT fait de même avec deux `.scsi`. Les options de
  l'essai s'appliquent (`global_core_options`) : machine, TOS, sortie écoutée ; le fichier
  d'options de l'utilisateur ne bouge pas. Défaut trouvé : le préréglage automatique
  prenait toute image de plus de 300 lignes pour le SM124 et rendait en gris le bureau VGA
  du Falcon et les modes couleur du TT. La passe « verre » garde désormais la couleur d'un
  point coloré ; une image sans chroma (ST haute résolution) sort comme avant, et
  `NEOST_MONITOR` = 2 force toujours le blanc du SM124.
- **VIDEL : bordures au pixel daté, mono, banque, synchro externe.** Les bordures haute et
  basse étaient peintes à la fin de la trame avec la couleur 0 du moment. Toute écriture qui
  change la couleur de bordure (palette, `$FF8260`, SPSHIFT) est désormais datée au faisceau,
  et chaque pixel de bordure, latérales comprises, prend la couleur de son instant : une
  écriture dans la bordure haute s'y voit là où elle tombe. Le cas « raster » de
  `run_falcon_video.py` juge les bordures (haute rouge, basse verte). La bordure prend
  l'entrée 0 de la palette, pas celle de la banque ([D] Falcon_MiSTer `03d7ec28`). Moniteur
  mono en true color : bit 5 de chaque pixel ([B] Toolkit Hardware.12). `$FF820A` bit 0 et
  SPSHIFT bits 5-6 (synchro externe, [C] EmuTOS `vsetsync`) : relus ; horloge externe sans
  genlock = image noire ([B] Hardware.14). Terme du bit 8 de VCO dans la bordure gauche
  ([D] Falcon_MiSTer, [E]) : ST basse sur RGB 44 + 320 + 56. Timings et VMD restent
  verrouillés à la trame (modèle décidé, [F]). True color sur VGA avec VMD bits 3-2 = 00 ou
  bit 3 : pixel de 2 ou 1 horloge ([D] Falcon_MiSTer, « 124 Beers Later ») au lieu de la
  ligne à 15,7 kHz de Hatari. Format d'état v75.
- **États du Falcon : image affichée, tampon ST.** Une reprise en pleine trame rend l'image
  affichée au moment de la sauvegarde (celle de la trame précédente), qui voyage dans l'état
  quand elle diffère de celle du VIDEL ; `--save-state-test` compare aussi l'écran juste
  après la reprise. Le tampon ARGB du Shifter ST (460 Kio), inutile sur Falcon, sort de
  l'état du Falcon ; ceux des autres machines ne changent pas.
- **DS1287 du Falcon : copie interne et copie utilisateur.** [B] DS12887 rév. 022798 p. 7 :
  sous SET, la copie lue est figée mais « the time countdown chain continues to update the
  internal copy ». NeoST figeait le calendrier : relâcher SET sans rien écrire perdait les
  secondes passées sous SET. Désormais l'heure n'en perd aucune ; une heure écrite sous SET
  passe dans le décompte au retour de SET, sans toucher à la phase du diviseur (écritures
  hors SET de même). p. 8 : après DV = 010, la première mise à jour tombe à 500 ms, non plus
  à une seconde. Prise en compte octet par octet et instant du transfert : [F].
  Contrôles dans `tests/falcon_nvram_logic.cpp` ; format d'état v75.
- **Lecteur de CD-ROM, ATAPI et SCSI.** Le TODO demandait l'ATAPI au port IDE du Falcon
  (§ 10, « Stockage Falcon »). Un même lecteur MMC (`io/CdRom`) se branche en ATAPI sur
  l'IDE (`--ide-cd ID=ISO`) ou comme cible SCSI de type 5 sur le 5380 du TT et du Falcon
  (`--scsi-cd ID=ISO`) ; image ISO en lecture seule. Sources rapatriées et épinglées :
  ATA/ATAPI-4 r18, SFF-8020i 2.6, MMC 10A, chapitres de SCSI-2 10L [B]. Hatari @ a03cd7c3
  n'a pas de READ TOC et ne pose pas ABRT : écarts consignés. `tools/run_cdrom.py` fait
  parcourir une ISO forgée à une cartouche 68030, sur l'ATAPI maître et esclave, le SCSI du
  TT et celui du Falcon, et rejoue un état pris en pleine commande. Pilotes réels freeware :
  MetaDOS 2.3 et `FALCON.BOS` de P. Hilbring lisent le fichier témoin sous TOS 4.04 et
  EmuTOS (Falcon) ; MetaDOS 2.60 et `CDARGEN.BOS` d'Atari le lisent sous EmuTOS (TT). Sous
  TOS 3.06, les deux pilotes lisent un mot long périmé du cache de données après le DMA
  (item ouvert). Format d'état 75.
- **IDE du Falcon : resets d'après ATA-1.** Deux [F] tranchés par la norme. Le reset
  logiciel efface la traduction d'INITIALIZE (§ 8.1 b) et le mode MULTIPLE, sauf après SET
  FEATURES 66h (§ 9.23). Un maître sans esclave reste occupé 450 ms après RESET-, le temps
  d'attendre son DASP- (§ 6.3.4). `$FF860F` bit 3 : l'état du DMA, d'après la source du TOS
  d'Atari (`bios/sparrow/flop.s`). DISKCHNG et MDET restent [F].

- **EPlay 1.69 juge le DSP : deux défauts de synchronisation du SSI corrigés.** Le
  lecteur libre d'AERA décode le MP3 sur le DSP et rééchantillonne le WAV en recevant le
  DMA par le SSI. Sur le WAV, NeoST inversait les voies pendant 12,7 ms toutes les 0,2 à
  1 s : l'émission du SSI se chargeait à la fin de son mot, en même temps que la longue
  interruption de réception, et le mot suivant était manqué. Elle se charge désormais au
  début du créneau ([B] DSP56000 UM § 11.3.2.3.7, fig. 11-86), le mot étant livré à la
  fin. Sur le MP3, une inversion restait : un accès du 68030 au port hôte menait le DSP
  au-delà d'un créneau du Crossbar non servi ; `Machine::syncDsp` mène d'abord le
  Crossbar. Après correction, tons exacts et sans inversion, égaux à l'oracle Hatari.
  Cas sans média au selftest (`testSsiTightSlot`, `testDspLink`, `testFalconSsiOrder`),
  chacun en échec sur l'ancien code. Format d'état v75.
- **Flux du DSP à sens unique et oracle sonore du SSI.** `run_falcon_dsp.py` éprouve
  `Dsp_InStream` (32 blocs de 4 mots) et `Dsp_OutStream` (40 blocs de 3 mots), chacun
  seul, sous TOS 4.04 ; TOS coupe TREQ et RREQ en fin de flux. `run_falcon_sound.py`
  joue la rampe du SSI aussi en mode réseau. Contre l'oracle Hatari a03cd7c3, même
  disquette : période 1999,27 échantillons à 48 kHz des deux côtés (49 170 Hz), même
  pente, crête pleine, voies opposées. Hatari se tait en mode normal (attente de trame
  jamais levée, défaut connu) et joue le DMA STE à 50 066 Hz au lieu de 49 170 Hz.
- **DSP du Falcon par le XBIOS de TOS 4.04.** `run_falcon_dsp.py` lance un second
  programme AUTO qui passe par les appels d'un vrai programme : `Dsp_Available`,
  `Dsp_Reserve`, `Dsp_LoadProg` et `Dsp_LodToBinary` sur des fichiers `.LOD` ASCII, puis
  `Dsp_ExecProg`. Suivent `Dsp_SetVectors` (1000 mots reçus du DSP à plein débit, 500
  envoyés), `Dsp_IOStream` (64 blocs) et `Dsp_BlkHandShake` ; chaque valeur est jugée
  contre le calcul. `run_falcon_sound.py` relie le DSP au DAC par `devconnect` et
  `dsptristate`. La rampe émise par le SSI sort en voies opposées à 49 170 Hz. Les traces
  de TOS 4.04 tranchent deux pièges ([C]). Un programme doit faire `Mshrink` avant le
  chargeur, qui fait un `Malloc`. Le gestionnaire hôte ne coupe pas l'interruption
  d'émission quand l'émetteur rend 0, et l'hôte reste alors affamé.
- **Montage d'un disque dur depuis le GUI réel, TT et Falcon.** Piloté par le harnais
  (`--heat-at`, configuration isolée par `XDG_CONFIG_HOME`, EmuTOS 512 Kio) : onglet
  Configuration, page Hard disks, chemin tapé dans le champ, bouton Mount. Sur TT, l'image
  va au SCSI 0 ; après le redémarrage, le bureau montre DISK C et la barre d'état
  « SCSI: … ». Sur Falcon, l'image (ordre du disque) va à l'IDE maître ; même résultat, barre
  « IDE: … ». Constat d'usage : à la taille par défaut de la fenêtre, le champ SCSI du TT est
  sous la barre de défilement horizontale de la page ; il faut faire défiler la page pour
  l'atteindre. Le cœur dans un vrai RetroArch : non fait. Deux lancements de
  l'installation de l'utilisateur ont été arrêtés (le premier a planté dans RetroArch,
  `rpng_iterate_image`, avant toute trame) : elle sort du périmètre de test.
  Pilote réel (HDDRIVER, AHDI) : non essayé, ces pilotes ne sont pas libres et aucun média
  privé n'a été fourni.
- **Ordre des octets d'une image IDE, imposé ; partitions IDE comptées.** `--ide-order
  ID=auto|ata|cpu` impose l'ordre d'une unité du Falcon (équivalent de `--ide-swap` chez
  Hatari), au montage suivant ou aussitôt. Le GEMDOS hôte ne comptait pas les partitions
  IDE et pouvait donner à un dossier hôte la lettre d'une partition du disque : elles
  comptent désormais, table lue dans l'ordre du 68030, image retournée comprise ([D] Hatari
  `gemdos.c:758` @ a03cd7c3). `run_falcon_ide.py` : TOS 4.04 n'exécute plus un secteur
  racine imposé à contresens, une partition comptée pour EmuTOS ; contrôles dans
  `tests/falcon_ide_logic.cpp`. EmuTOS 512k monte C: dans les deux ordres (câble croisé
  reconnu) : il ne juge pas l'option.
- **Haut-parleur interne du TT.** Le mélange de l'hôte ne rendait que la sortie ligne.
  `--tt-output speaker` (headless) et l'option *TT030 sound heard* (libretro) font entendre
  le haut-parleur interne : mono, coupé quand le bit 6 du port A du PSG vaut 0 ([B] manuel
  matériel p. 25 ; Field Service Manual § 2.3.2 : PSG et DMA mêlés par le LMC1992 vers les
  prises RCA et le haut-parleur). Moyenne des deux voies et port A lu en fin de trame : [F].
  `Machine::setTtSpeaker`, hors état ; contrôle dans `tests/tt_audio_level_logic.cpp`.
  Le headless ne déréférence plus le Crossbar d'une fenêtre audio qui n'en a pas.
- **Disques durs multiples et IDE dans le cœur libretro.** Les images de disque dur d'une
  liste `.m3u` vont, dans l'ordre, aux cibles 0 à 6 du 5380 (TT, Falcon), 0 à 7 de l'ACSI
  ailleurs, et `.ide` au port IDE du Falcon (maître puis esclave) ; le reste de la liste
  forme la liste des disquettes. Chaque disque a sa copie privée, son calque d'écriture et sa
  base dans l'état. Une liste plutôt qu'un sous-système libretro : elle se charge et se partage
  comme un contenu ordinaire. `.scsi` demande le TT, `.ide` le Falcon en machine automatique.
  Option *Falcon030 sound heard* (casque, moniteur, haut-parleur interne), hors état, comme
  `--falcon-output`. Cas `scsi_targets` (C: et D: vus par EmuTOS sur TT, deux copies, état
  repris) et `falcon_ide` (maître dans l'ordre du disque, esclave au format du 68030, secteur
  écrit par le calque puis rendu à la copie à la fermeture) de `tools/run_libretro.py`.
- **Balayage du VIDEL.** Une écriture de palette pendant le Display Enable agit au pixel
  en cours, et non plus sur toute la ligne rendue à la fin du DE. Le VIDEL date chaque
  écriture et la rejoue au rendu. Le mode de la ligne (profondeur, palette ST ou Falcon,
  banque, LWD, défilement fin) est latché au début du DE. Chaque ligne avance selon son
  propre mode, LOF étant pris à la fin de la ligne. [B] spécification Falcon 1992 § 4.1.1,
  [D] Falcon_MiSTer `03d7ec28` ; Hatari rend l'image d'un bloc à la VBL. Nouveau cas de
  `run_falcon_video.py` : un programme AUTO se cale sur le compteur vidéo. Il change la
  couleur 0 au milieu d'une ligne et passe de 4 à 8 plans entre deux lignes. L'image est
  exacte hors de la ligne coupée ; la coupure tombe 14 pixels (EmuTOS 512 Kio) et 24 pixels
  (TOS 4.04) après le pixel du compteur. Format d'état v74 (journal de la ligne en cours).
- **Modem Hayes sur Modem 2.** Le modem parle désormais à un port (`ModemPort`) : l'USART
  d'un MFP ou un canal du SCC. `--modem-port modem2` le branche sur le canal B du SCC du
  Mega STE, du TT et du Falcon. La porteuse pose l'entrée /DCD du canal, que le SCC forçait
  présente (`Scc::setDcdInput`, RR0 D3, [B] Zilog UM010902-0609 p. 176-177) ; DTR se relève
  dans WR5 D7 à chaque trame ; le flux entrant ne lit jamais plus que la file de 256 octets
  du canal n'en prend. L'appel entrant existe : `--modem-listen PORT` (127.0.0.1 par défaut)
  fait sonner le modem (`RING`, RI sur GPIP3 du MFP2 du TT), `ATA` ou `ATS0=n` décrochent.
  Le modem fait retomber DCD dès son branchement, plus au premier `poll()`. Bancs :
  `tools/run_tt_serial.py` (TOS absent, le 68030 compose, reçoit, raccroche par DTR puis
  répond à l'appel du serveur) et `neost-modem-test` (cas 8 à 10). Le GUI et `neost.cfg`
  gardent le port du MFP.
- **Retour arrière refusé avec un disque SCSI monté sur TT.** Le Falcon le refusait déjà avec
  l'IDE et le 5380, comme l'ACSI ; le TT, dont le 5380 est le même objet, le laissait faire
  alors que l'état ne revient pas sur les secteurs écrits dans l'image (`Rewind::blocker`,
  contrôle dans `tests/tt_scsi_dmac_logic.cpp`).
- **Pas-à-pas en STOP.** `Machine::stepInstruction` avançait bien le temps, mais d'un seul
  tour d'attente de Moira par pas quand le 68030 dormait en STOP : sous EmuTOS 512 Kio
  (Falcon sans disque, trames 650 à 720), ~119 000 pas par trame pour 2 500 instructions
  réellement exécutées ; ~17 000 après correction (un pas par instruction ou par événement). Les « 20 millions de pas en 2 s sans activité » de `--state-test-when
  scsi` couvraient ainsi ~200 trames, sans disque SCSI à lire de toute façon. Un pas en STOP
  sans IRQ livrable va désormais jusqu'au prochain événement, par le même saut que
  `runFrame` (`Cpu68k::sleeping`) ; les empreintes d'état après 1 000 à 15 000 pas puis
  `runFrame` sont celles de l'exécution continue. Le headless dit le temps émulé couvert par
  `--state-test-steps` et par un `--state-test-when` sans succès.
- **Trames du bureau d'EmuTOS 512 Kio sur Falcon, chiffrées.** Sans disque, fond vert à la
  trame 1062 et icônes à 1270 ; avec une disquette, 621 et 650. Les relevés antérieurs (838,
  1067, 1275-1300) mesuraient tantôt le fond vert, tantôt les icônes : pas de régression. Le
  reste est fait d'attentes du pilote disquette sur un lecteur vide (3 s chacune, sans
  impulsion d'index : [B] WD177X p. 1-7), du balayage SCSI (16 × 250 ms) et de l'écran
  d'accueil. Hatari a03cd7c3 arrive ~3 s plus tard : son octet IDE pair rend `$FF`, et
  EmuTOS attend 3 s une interface « câble croisé » qui semble occupée ; la valeur réelle est
  [F] (`docs/FALCON_BRINGUP.md` § EmuTOS 512 Kio).
- **Handshake SSI avec un DSP paresseux.** Le Crossbar lisait les drapeaux de demande du DSP
  (PC4 en lecture DMA → DSP, synchro de trame en enregistrement) avant de le synchroniser :
  une demande faite depuis le dernier échange n'était vue qu'au prochain accès hôte ou à la
  VBL, soit ~1 mot par trame vidéo. Le DSP est désormais synchronisé avant la lecture ;
  `tests/crossbar_logic.cpp` le vérifie sans aucun appel manuel au DSP (120 mots en 10 000
  unités contre 0 avant).
- **État IDE forgé.** La reprise d'un état Falcon contrôle aussi le tampon de chaque unité
  (au moins un secteur, au plus 16, et exactement le bloc attendu quand une écriture est
  en attente) et l'échéance de son action (au plus le délai de reset) : un tampon vidé
  faisait lire 512 octets hors du tas au premier événement, une échéance lointaine figeait
  l'IDE (`tests/falcon_ide_logic.cpp`, WRITE BUFFER en attente).
- **État Crossbar forgé.** La fraction unités/période de chaque domaine actif ne se relit
  plus sans contrôle : elle doit valoir celle que `reconfigure()` calcule (un `den` de 2^60
  gelait `runTo`, un `num` de 2^62 débordait). Le repère d'un domaine reste à moins de deux
  périodes du maître avant la date courante (la fenêtre de ±2^32 unités laissait des
  centaines de millions de créneaux au premier `runTo`) ; quartz du bus et horloge externe
  bornés à 100 MHz (`tests/crossbar_logic.cpp`).
- **Tout mode VIDEL valide se sauve.** `Videl::timing` accepte des lignes jusqu'à 4 096
  cycles et des trames jusqu'à ~7,8 kHz ; la sauvegarde refusait un DE fini après 1 024
  cycles (`Machine`) et la reprise une fréquence de plus de 1 000 Hz (`Shifter`) : retour
  arrière et anticipation morts tant que le mode tenait. Bornes alignées (4 096 cycles,
  20 kHz) ; à la reprise, la cadence verrouillée du VIDEL borne aussi son doublement, ses
  unités et ses fréquences (un `dbl` nul ou un `unitCycles` forgé rendait la lecture de HHC
  indéfinie). Test : deux modes extrêmes sauvés puis repris (`tests/selftest_logic.cpp`).
- **Le Crossbar suit le quartz.** Son unité de temps n'était fixée qu'à la construction :
  `Machine::setClocks` (headless `--quartz`, GUI) et `reconfigure` la recalent désormais,
  sans quoi ses cadences restaient fausses de 0,4 % après un passage PAL ↔ NTSC et l'état
  différait de celui d'une session neuve au même quartz.
- **Banc `dsp_lockstep` : un écart de lecture hôte échoue le banc.** Il n'incrémentait qu'un
  compteur local : le code de sortie restait 0. Relancé : 300 graines (2,3 millions
  d'instructions) puis 3 000 graines (22,8 millions), 0 écart, code 0. Le limiteur 48 bits
  et l'inversion de retenue, que le banc ne compare qu'à eux-mêmes, ont au selftest les
  valeurs chiffrées du manuel (UM tableau 4-1 en négatif, tableau 5-5 de la FFT de 1 024
  points).
- **Saut des boucles du DSP et pile système.** Une écriture de SSL ou de SP ne comptait
  pas comme un effet alors que la pile n'est pas dans la clé de comparaison : une boucle
  dont le compteur vivait dans la pile passait pour une attente, et le saut avançait le
  temps sans l'incrémenter (10 tours contre 12 500 au pas à pas, `tests/dsp56001_logic.cpp`).
- **IDE : diagnostic, SEEK, IDENTIFY.** EXECUTE DRIVE DIAGNOSTIC écrit avec DRV = 1 laisse
  le maître choisi (ATA-1 § 9.7 et § 8.1 : Drive/Head = 00h) : son INTRQ et son Status ne
  sont plus masqués. SEEK ne contrôle que l'adresse visée (§ 9.21), plus le Sector Count
  résiduel : un SEEK vers les 255 derniers secteurs ne rend plus IDNF. Les mots 60-61
  d'IDENTIFY plafonnent à $0FFFFFFF (LBA sur 28 bits, § 7.2.8) ; ce dernier point n'est pas
  testé, faute d'image de plus de 128 Gio (le montage lit l'image entière).
- **États hostiles du DSP et du DS1287.** À la reprise : sources d'interruption du DSP
  limitées aux bits 0-18 et 31 (un bit hors domaine servait de décalage indéfini), horloge
  du DSP au plus 2^20 cycles en avance (un compteur forgé le figeait), repère de seconde du
  DS1287 borné (débordement signé dans le changement d'heure). Trois états forgés refusés
  (`tests/dsp56001_logic.cpp`).
- **Port hôte du DSP hors service pendant le reset.** [B] UM § 8.3 et § 10.1 : RESET tenu,
  le port B repasse en E/S générales (PBC à 0). Une écriture du 68030 ($FFA200-$FFA207)
  pendant le reset est ignorée ; elle survivait auparavant, ou non, selon qu'une écriture du
  port A du PSG rejouait le reset, et un TXL écrit en reset posait un mot fantôme pour la ROM
  de bootstrap. La lecture rend toujours les valeurs de reset (bus non piloté sur le
  Falcon : [F]).
- **CIIN du Falcon : constat de relecture infirmé.** La relecture proposait d'interdire le
  cache sur `$00F00000-$00FFFFFF` comme sur le TT. [B] Schéma rév. A feuille 11 : la broche
  CIIN du 68030 est tirée au VCC par R200, rien ne la pilote. NeoST garde donc le défaut
  (aucun inhibit matériel) ; le commentaire de `Cpu68k::ciin` cite la feuille.
- **ACSI inchangé par la branche.** MODE SENSE avait pris les pages du bus SCSI (03h, 04h
  en cylindres de 4 096 blocs, 3Fh de 68 octets) sans garde : l'ACSI des ST, STE, Mega STE
  et TT retrouve sa réponse d'avant (pas de page 03h, cylindres de 128 blocs, 3Fh de 44
  octets) ; aucune source primaire ne décrit le MODE SENSE d'un disque ACSI. La comparaison
  de VERIFY ne se déclenche plus que sur le bus SCSI. Test du contenu de la page 04h sur les
  deux bus (`tests/acsi_transfer_logic.cpp`).
- **Reconfiguration Falcon → autre machine.** L'échéance `Scheduler::DSP` d'une tranche en
  vol est annulée comme celle du Crossbar ; elle tirait une fois après la bascule
  (`tests/dsp56001_logic.cpp`).
- **VIDEL sans couche lisible.** Une largeur de ligne nulle (LWD = 0) sous une cadence
  valide vidait l'image du VIDEL, et l'interface retombait sur l'image ST du Shifter, jamais
  rendue sur Falcon. L'écran est désormais noir, en 640 × 480 ([F] couleur de bordure non
  relevée) ; la reprise d'un état rend la même image (`tests/selftest_logic.cpp`).
- **Seconde du DS1287.** Elle valait la trame verrouillée × la fréquence arrondie, soit
  8 032 500 unités en VGA au lieu de 8 021 247 : horloge 0,14 % lente. Le DS1287 compte sur
  son propre quartz ; sa seconde vaut désormais les unités du bus par seconde. Les profils
  ST, STE, Mega STE et TT ne changent pas.
- **Haut-parleur interne du Falcon audible.** XSPKON (IOA6 du PSG) coupait la sortie
  « haut-parleur » du Crossbar, mais le mélange de l'hôte rendait toujours le casque : la
  coupure n'était jamais entendue. La sortie écoutée se choisit désormais
  (`Machine::setFalconOutput`, headless `--falcon-output headphone|monitor|speaker`, casque
  par défaut) ; test sur le chemin de production (`neost::mixEmulatedFrame`).
- **Headless : l'anneau du DAC du Falcon vidé sans `--sound-dump`.** Personne ne lisait
  ses paires : l'anneau plein (16 384 paires) voyageait dans chaque état. Le scénario
  `sound-dma` de `run_falcon_state.py` passe de 5 555 492 à 5 358 884 octets (−196 608),
  empreintes continue/reprise toujours identiques. Le PSG et le son DMA du ST gardent leur
  chemin. Mesure de banc, pas de test dédié.
- **Borne d'état libretro du Falcon.** `retro_serialize_size` réserve aussi l'anneau du DAC
  plein (196 608 octets), vide quand l'audio est lu à chaque trame mais pas en avance rapide
  sans son ; la borne ne grandit plus en cours de session. Cas `falcon_state` de
  `run_libretro.py` : 10 528 564 octets (10 331 956 avant), 87/87. Le calque IDE n'a pas à
  être réservé : le cœur libretro ne monte pas l'IDE.
- **Dossiers temporaires des tests TT et Falcon.** `falcon_scsi`, `falcon_ide`,
  `tt_scsi_target` et `tt_scsi_dmac` prennent un nom propre au processus : deux arbres de
  travail lancés ensemble ne suppriment plus le dossier de l'autre. Les noms fixes plus
  anciens (selftest ST) ne sont pas touchés.
- **Tests qui ne pouvaient pas échouer.** IDE : « IDENTIFY mot 54 après INITIALIZE »
  comparait 1 à 1 ; il lit maintenant les mots 54-56 de la traduction courante (30
  cylindres, 4 têtes, 17 secteurs). SCSI du Falcon : `$FF860F` n'est plus jugé qu'au bit 3,
  le seul contrat ([C] EmuTOS, TOS 4), les autres bits étant un choix [F]. VIDEL : le
  contrôle « bordures + zone = fenêtre », qui recopiait la formule de `layout()`, est retiré
  (les bordures chiffrées à la main restent dans `testGeometry`).
- **`run_falcon_sound.py` juge la cadence.** La rampe de 1 000 échantillons tourne en
  boucle ; la période de ses replis dans le dump à 48 kHz donne la cadence du DMA :
  49 170,2 Hz mesurés pour 49 169,9 attendus (25,175 MHz / 512), tolérance 0,2 %.
- **Avis de licence.** Le paragraphe « WITHOUT ANY WARRANTY » des avis d'ARAnyM est
  recopié dans `Dsp56001.cpp`, `Dsp56001Ops.cpp`, `Dsp56001Disasm.cpp`, `Dsp56001Core.hpp`
  et `THIRD-PARTY.txt` (GPLv2 § 1) ; `Dsp56001.hpp` et `Videl.cpp` ont leur ligne de
  copyright et de provenance ; `THIRD-PARTY.txt` compte le VIDEL parmi les parties de
  Hatari redistribuées.
- **`run_falcon_video.py` juge bordures et fréquence.** En plus de la zone active : la
  fréquence de trame (VGA 60 Hz ; RGB et TV 50, 59 ou 60 Hz) et, pour dix modes, les
  bordures horizontales relevées au lot A (échelon snapshot, pas une mesure). 36/36 en
  complet sur EmuTOS 512 Kio et TOS 4.04.
- **Images IDE au format du 68030.** Reconnues au montage à leur table de partitions AHDI
  (identifiant lisible tel quel en `$1C7` ; [D] Hatari `HDC_PartitionCount` @ a03cd7c3 teste
  la condition inverse, son ordre natif étant l'inverse de celui de NeoST) ; leurs mots sont
  échangés à la lecture comme à l'écriture. Test : lecture
  et écriture d'un secteur d'une telle image (`tests/falcon_ide_logic.cpp`).
- **NVRAM d'usine du Falcon selon le moniteur et la région.** Les préférences par défaut
  portaient toujours le mode VGA sans bit PAL : sur RGB, TOS 4.04 démarrait en NTSC. Tant
  que la RAM du DS1287 garde une image d'usine, chaque reset y pose `$001A` (VGA, mono) ou
  `$010A` avec le bit PAL de `os_conf` (RGB, TV ; [C] EmuTOS `FALCON_DEFAULT_BOOT`). TOS
  4.04 sur RGB : 50 Hz (841 × 566) ; EmuTOS US : 60 Hz ; EmuTOS FR sur TV : 50 Hz. Les
  bordures PAL ont leur table dans `run_falcon_video.py` (droite plus large de 1 à 2
  pixels) ; test dans `tests/falcon_nvram_logic.cpp`.
- **Démarrage silencieux de TOS 4.04 : fidèle.** Sur 600 trames sans disque, TOS 4.04
  n'écrit au PSG que le registre 14 (port A, sélection de lecteur : `$E045A2-$E045BE`, 51
  fois) et son initialisation par `movep.l` (`$E025E2-$E0263C`) ; au Crossbar, `$FF8938`
  et l'horloge `$FF8960`, jamais `$FF8901` (aucune lecture DMA). Le dump son est nul à
  l'échantillon près. Pas de son de démarrage à rendre ([C] trace de la ROM ; l'oracle
  Hatari n'a pas été écouté).

## 2026-12-04 — Falcon030 : sauvegardes d'état ; GUI et cœur libretro

- **L'état du Falcon se sauvegarde.** Le refus « Falcon save states are not supported yet »
  disparaît du cœur et du headless. Après l'en-tête commun viennent le moniteur, le
  coprocesseur et l'identité des disques IDE et SCSI, refusés proprement s'ils diffèrent ;
  puis les sections `falcon-dsp`, `falcon-bus` ($FF8007, DS1287, VIDEL avec sa trame
  verrouillée et son image), `crossbar`, `falcon-ide`, `falcon-scsi`. Le Scheduler porte
  toutes ses sources sur ce profil : une échéance DSP, XBAR, IDE ou SCSI_F en vol n'est plus
  perdue. Les formats ST, STE, Mega STE et TT ne bougent pas (version d'état inchangée).
- **Ce qui se re-dérive.** Les lignes GPIP3 (HREQ), GPIP5 (IDE, SCSI) et GPIP7 (SNDINT) sont
  reprises au dernier niveau signalé par leur puce, sans front : un front de la session
  d'avant la reprise aurait levé un canal que l'exécution continue n'a jamais vu. Le repère
  d'horloge du DSP est borné, l'image du VIDEL aussi.
- **Juges.** `tools/run_falcon_state.py` (palier complet, `--quick`) : sept scénarios (TOS 4.04
  sans disque, DSP occupé, son DMA, IDE et SCSI sous EmuTOS 512 Kio, modes VIDEL entrelacé et
  16 bits) ; les empreintes après une reprise sont celles de l'exécution continue, et des
  reprises au pas d'instruction près tombent dans une commande IDE, un DMA SCSI, un DMA son
  et le DSP en exécution (`--state-test-steps`, `--state-test-when` du headless).
  `neost-fuzz-state` mute aussi un état Falcon, en visant ses sections. États autonomes :
  calques IDE ; retour arrière refusé avec un disque IDE ou SCSI monté, comme l'ACSI.
  Taille : 6,3 Mo avec 4 Mio, 16,8 Mo avec 14 Mio.
- **Interfaces.** GUI : coprocesseur et modèle, moniteur VGA/RGB/TV/mono, IDE maître et
  esclave, SCSI, pas d'ACSI ; clés `falcon_monitor=`, `fpu_model=`, `ide=`, `ide2=`, relues
  par `--from-cfg` (qui monte aussi `scsi=` sur Falcon). Cœur libretro : machine Falcon030,
  options de moniteur et de coprocesseur, NVRAM en SAVE_RAM, disque dur sur le 5380, borne
  d'état qui réserve l'image du VIDEL la plus grande (cas `falcon_state` de
  `run_libretro.py`).

## 2026-12-04 — Falcon030 : le VIDEL

- **Une puce à part entière.** `core/Videl.cpp` prend toute la plage `$FF8200-$FF82FF` et la
  palette `$FF9800` sur Falcon. `updateFalconFrame` et les latches du Bus disparaissent. Compteur
  vidéo lisible et inscriptible, `$FF8260` qui recharge LWD et VMD, défilement fin, SPSHIFT,
  registres de timing, HHC et VFC suivant le faisceau.
- **Cadence tirée des registres.** Une demi-ligne dure HHT + 2 unités et un champ VFT + 1
  demi-lignes ([B] spécification Falcon d'Atari, 26 août 1992). L'horloge vaut 25,175 MHz ou le
  quartz du bus. HBL, Timer B et VBL suivent les lignes du VIDEL : VGA 255 cycles et 525 lignes,
  RGB PAL 512 × 313 comme le ST, mono 224 × 501. Une ligne NeoST est une ligne source ; les
  trames de 262,5 ou 312,5 lignes alternent les arrondis. Hatari garde les géométries du ST.
- **Image.** 1 à 8 plans, 16 bits et overlay, palettes ST et Falcon, lignes doublées,
  entrelacé, moniteurs VGA, RGB, TV et mono. Bordures d'après HBE/HBB/HDB : le diviseur de 16
  du mode ST ([C] tables de TOS 4.04) et la conversion des unités en pixels corrigent Hatari.
  Le bureau de TOS 4 sur VGA passe de 320 × 200 à 336 × 200 (8 pixels de chaque côté) ; les
  pixels de sa zone active ne changent pas (`run_falcon_boot.py`).
- **Juges.** Selftest par table sur les modes de TOS 4.04 (`tests/videl_logic.cpp`) ; banc
  `tools/run_falcon_video.py` au palier `full` : modes posés par `Setscreen`, image comparée à
  la vérité terrain sous EmuTOS 512 Kio et TOS 4.04, et à Hatari avec `--hatari`.

## 2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix

- **Cœur NCR 5380 partagé.** La puce, le bus et les cibles quittent `TtScsi` pour
  `io/Ncr5380`. Le TT n'y ajoute que son DMAC et son IRQ, dans le même format d'état.
  Deux citations fausses du Design Manual sont corrigées : la sélection est au § 7, et le
  délai de sélection revient au pilote (SCSI-2 § 5.7.17, 250 ms).
- **SCSI du Falcon.** Le 53C80 répond au DMA ST en mode HDC, sur le registre que donnent les
  bits 2-0 de `$FF8606` (schéma rév. A feuille 7). Son DRQ est servi par l'adresse et le
  compteur du DMA disquette :
  - le compteur passe sur 14 bits ;
  - les octets passent à l'échéance `Scheduler::SCSI_F`, au plafond de 2 Mo/s ;
  - l'IRQ de phase rejoint GPIP5 en ET avec le FDC et l'IDE ;
  - EOP reste inactif, donc pas d'IRQ de fin de compte, à la différence de Hatari ;
  - l'adresse de fin prend 16 octets de plus quand le compte coupe DATA IN ;
  - XRESET remet la puce à zéro.

  `--scsi` est accepté sur Falcon et `--acsi` y est refusé. TOS 4.04 exécute le secteur
  racine de la cible 0 et EmuTOS 512k monte C: (`run_falcon_scsi.py`, ajouté au palier complet
  avec `run_falcon_ide.py`). Section d'état `falcon-scsi` prête.
- **`$FF860E/F` relisible sur Falcon, bit 3 à 0.** TOS 4 et EmuTOS bouclent sur ce bit avant
  un DMA SCSI ou une écriture disquette. La lecture rendait `$FF` : les deux chemins se
  seraient bloqués.
- **Diagnostic corrigé.** La phase blanche d'EmuTOS 512k sans disque vient du pilote
  disquette (READ SECTOR sur un lecteur vide, 3 s par essai), pas du SCSI. Le balayage SCSI,
  désormais fidèle, ajoute environ seize sélections de 250 ms : le bureau apparaît à la trame
  1067 au lieu de 838 (60 Hz, 4 Mio).
- **Entrées GPIP1 et GPIP2 du Falcon** détachées de DCD et CTS : ACK de l'imprimante et
  « MIDI » selon le Service Guide, IO1 relié à PRTACK sur le schéma. Repos haut, [F].
- **RAM externe du DSP.** Les 32 K mots et les miroirs X/Y sont maintenant sourcés par la
  DevDoc (Hardware.25) et le Service Guide. Le schéma rév. A porte des MCM6264 de 8 K sur une
  empreinte de 32 K : c'est un peuplement de prototype.
- **TT et Falcon : `--fpu 68881`.** Le manuel du TT livre une MC68881, remplaçable par une
  MC68882, qui reste le défaut. Moira distingue les deux par leur cadre FSAVE.

## 2026-12-04 — Falcon030 : port IDE et horloge DS1287

- **Port IDE.** Deux unités ATA, maître et esclave, répondent sur `$F00000-$F0003F`
  (`--ide`, `--ide2`). Le protocole est écrit d'après le brouillon ATA-1 X3T10/791D rév. 4c,
  et l'esclave absent suit la méthode 1 d'ATA-2 et ATA-3. Le câblage est lu sur le schéma
  rév. A (feuilles 2 et 4) : registres 8 bits aux adresses impaires, données en cycles
  16 bits droits, INTRQ en ET avec le FDC sur GPIP5, RESET- tenu par IOA7 du PSG. Le port ne
  fait plus d'erreur de bus, disque monté ou non. TOS 4.04 amorce le secteur racine du
  maître, et ne l'amorce pas dans l'ordre du CPU. EmuTOS 512k monte C: et lance son dossier
  AUTO (`tools/run_falcon_ide.py`). Écarts avec Hatari, la norme primant : Drive/Head relu
  00h après reset, DRQ montré par une lecture avortée, mode MULTIPLE désactivé au reset,
  commandes postérieures à l'ATA-1 refusées.
- **Horloge DS1287.** Le registre C rend PF, AF, UF et IRQF par scrutation, les alarmes
  prennent le code « indifférent » et DSE suit la règle Dallas (premier dimanche d'avril).
  Le schéma montre IRQ, SQW et CKO sans fil et RESET sur le circuit de mise sous tension :
  le bouton reset ne touche plus la puce. La table périodique et le test d'alarme sont
  partagés avec le MC146818A du TT, dont le format d'état ne change pas.

## 2026-12-04 — Falcon030 : socle, disquette HD, COMBEL, DSP56001 et Crossbar dans la machine

- **Socle.** La table MMIO du Bus porte un masque de profils, si bien que des lignes Falcon
  recouvrent celles du STE sans que leur ordre compte. COMBEL, VIDEL, NVRAM, palette, DSP et
  Crossbar y passent. Le Scheduler gagne les sources `DSP`, `XBAR`, `IDE` et `SCSI_F`, et le
  format d'état du TT ne change pas. Le port IDE `$F00000-$F0003F` devient routable.
- **Interruptions du Falcon.** Niveaux 6 (MFP et DSP), 5 (SCC), 4 et 2 ([B] Service Guide
  § 2.1.5.2) ; à l'IACK de niveau 6, le DSP présente IVR avant le MFP. GPIP3 reçoit HREQ et
  non plus le blitter, GPIP7 SNDINT et non plus le moniteur, GPIP5 le FDC, l'IDE et le SCSI
  ([B] § 2.3.3.2 et schéma rév. A). Le SCC est branché.
- **Disquette.** Lecture octet de `$FF8604-07` sans bus error ([A] relevés `fal_n_b`,
  `fal_c_b`). Densité HD contrôlée par `$FF860E`, horloge FCCLK du COMBO.
  `run_falcon_boot.py 404 --hd` lit un programme AUTO sur une disquette de 1,44 Mio.
- **COMBEL.** 8 MHz au reset ([B] DevDoc Hardware.10), bit de démarrage à chaud gardé au
  reset à chaud. `$FF8006` donne le moniteur mono, RGB, VGA ou TV (`--monitor`).
  `--fpu` pose une MC68882 (TOS 4.04 : `_FPU = $00020000`). `$FF8961` est en écriture
  seule et les bits 2-7 de `$FF820A` sont à 0.
- **DSP56001 dans la machine.** Port hôte, reset par IOA4 du PSG ([B] schéma rév. A
  feuille 2), oscillateur propre de 32 MHz (feuille 13), HREQ sur le niveau 6 et GPIP3.
  Le DSP est rattrapé à chaque accès, à la VBL, et par tranches quand ICR autorise HREQ.
  Les boucles d'attente sont sautées sans changer l'état. Au démarrage, TOS 4.04 charge
  son noyau DSP. `run_falcon_dsp.py` vérifie `Dsp_ExecBoot` et `Dsp_BlkUnpacked`.
  Coût mesuré : nul au bureau ; +30 % pour un DSP occupé en continu.
- **Crossbar câblé.** Le Crossbar décode `$FF8900-$FF8943`. Il reçoit l'échéance
  `Scheduler::XBAR`, sort SNDINT sur GPIP7 et SOUNDINT sur TAI, et commande le
  haut-parleur par IOA6 ; le SSI le relie au DSP. Le son sort par `Crossbar::render` dans
  les six frontends, et `run_falcon_sound.py` retrouve une rampe 16 bits dans `--sound-dump`.
- **Horloges.** Le schéma rév. A donne un quartz de 32,084988 MHz en PAL (32,215905 MHz en
  NTSC) pour le COMBEL et le VIDEL. Un oscillateur séparé de 32,000 MHz alimente le DSP. Le
  profil garde donc le quartz de la région.
- **EmuTOS 512 Kio.** Son écran blanc des trames ~300 à ~750 vient de l'attente
  `wait_dma_complete` du SCSI Falcon, absent ; le bureau apparaît ensuite.

## 2026-12-04 — TT030 : horloge, son, cache, SCSI et ports d'après le schéma

- **Horloge du TT.** Un seul oscillateur de 32,215905 MHz (U203, schéma C301762-001
  feuille 2), quelle que soit la région du TOS : `auto`, la GUI, le headless et libretro
  donnent ce quartz au TT, qui ignore l'option. La ligne VGA tombe à 31,46 kHz (fiche
  PTC1426), la trame à 59,81 Hz, et l'ECL à 71,624 Hz (manuel du TTM195). Les bureaux de
  `run_tt_boot.py` gardent leurs empreintes. Un état TT pris avant ce changement est
  refusé (quartz de l'en-tête).
- **Son DMA du TT.** Le shifter son U800 ne reçoit que CLK16F et CLK2 (schéma f. 2 et 8) :
  un échantillon à 50 kHz dure 160 cycles, soit 50 337 Hz, et non les 50 066 Hz du STE que
  recopie le manuel matériel p. 26. Diviseurs [D] Hatari `dmaSnd.c @ a03cd7c3`.
- **CIIN du 68030.** Les E/S de `$00F00000-$00FFFFFF` (cartouche comprise), le VME et les mêmes
  zones de l'image ST ne passent plus par le cache de données ([B] manuel § V p. 21-22), par le
  crochet `ciin` de Moira, TT seul. Le cache servait la valeur périmée d'un registre relu.
- **DMAC SCSI.** La lecture de `$FF8715` efface b et z et relâche GPIP5 ; erreur de bus et fin
  de compte coupent le DMA ([B] manuel § II.6.1 et § V p. 25). `run_tt_scsi.py` fait échouer
  un READ(6) sur `$C00000`, puis le reprend.
- **Ring Indicator du TT.** GPIP3 du second MFP porte RI du port Modem 2, actif bas ([B] manuel
  p. 30, schéma f. 6) ; la note « bit 6 » du § III.3 est une coquille.
- **Grades du TT.** Adresses du DMA SCSI, largeur des ports d'E/S, horloges et adresses du SCC,
  TAI du MFP2 à la masse, période ligne VGA : passés en [B] après relecture du manuel (OCR) et du
  schéma. Contradiction interne du manuel sur les GPR du SCU notée dans `Scu.hpp`.
- **Cible SCSI-2.** START STOP UNIT rend GOOD sur le bus SCSI ; VERIFY(10) compare les données ;
  MODE SENSE sert les pages 03h et 3Fh (68 octets) ; READ(12) est refusé comme opcode invalide ;
  un message étendu (SDTR) est rejeté par MESSAGE REJECT ([B] brouillon SCSI-2 X3T9.2/375D
  rév. 10L). La page 4 compte des cylindres de 4 096 blocs, comme la page 3 ([D] Hatari
  `a03cd7c3`), sur ACSI aussi.
- **Sept cibles SCSI.** `--scsi N:image`, clés `scsi1` à `scsi6`, « More SCSI targets » dans
  l'interface ; l'ID 7 du TT est refusé. TOS 3.06 amorce un disque placé en cible 3.
- **Ports série du TT.** `--serial1-dump`, `--scc-a-dump` (prise Serial 2 seulement, selon PA7) et
  `--modem-port serial1` ; banc `tools/run_tt_serial.py`.
- **Frontends du TT.** NVRAM sur pile en `RETRO_MEMORY_SAVE_RAM` dans libretro ; lecteur DD ou
  HD dans l'interface, `neost.cfg` (`tt_floppy`) et libretro.
- **68030 sous PMMU.** Selftests d'une lecture utilisateur de `$0` complétée par le gestionnaire
  (DF effacé, RTE) et d'une sonde VME par page traduite suivie de PTESTR (cas des commits Hatari
  ceb05b1d et 19c24878). Retard XSINT → TAI : l'horloge CLK2 de U309 est lue sur le schéma f. 3,
  le reste ne l'est pas, modèle inchangé.

## 2026-12-03 — Chasse aux bugs en cinq zones ; Moira `5011f37f` ; format d'état v73

Cinq audits (libretro, CPU et états, stockage, puces, interfaces), 52 constats ; chaque
correctif a son test ou sa raison de ne pas en avoir. Porte CPU contre le binaire d'avant,
horloge IKBD et champ v73 mis à part : 433 scénarios sur 434 ; l'écart (suite Q du
diagnostic Mega STE) vient de TxIP.

- **Moira amont** `57a7035f` → `5011f37f` (PR #58) : un cycle RMC du 68030 est une écriture
  pour le MMU. Régression de cette PR corrigée ici (PR amont #59) : les lectures
  d'instruction de CAS, CAS2 et TAS étaient traduites comme des écritures ; sur Falcon, le bit M
  de la page de ROM ($7F8) était posé à tort. RAM du Falcon identique à celle d'avant (TOS 4.02
  et 4.04).
- **Reprises d'état.** Une reprise refusée pendant une instruction garée (blit HOG) laisse la
  session intacte. La copie de secours se relit sans contrôle ; si elle ne peut pas être
  rendue, la machine est remise à zéro et le dit. `saveState` refuse, avec le motif, un état
  que le chargement refuserait. Le corps d'un état ne change plus la taille de RAM, la base
  ni la version du TOS, le FDC rapide, la présence EtherNEC/NetUSBee.
- **Format v73** : champ ID d'une piste `.st` réécrite (un READ SECTOR repris au mauvais
  instant finissait en RNF) ; calque ACSI absolu du cœur libretro.
- **68030** : l'instruction reprise après un cycle complété par le gestionnaire finit avant
  l'interruption en attente et avant la trace d'un RTE tracé (patch Moira, PR amont #60). **68881** (Mega STE) : FMOVE
  vers la mémoire laisse les codes condition. **STE** : une bus error au milieu d'un accès
  mot ne laisse plus la largeur d'accès à 2 (ombre impaire du PSG muette). Un reset efface la
  VBL et la HBL retenues. Plusieurs machines vivantes lisent leur propre instance.
- **Stockage.** Compagnon `.wd1772` : les écritures d'un autre dump du même nom ne sont plus
  perdues, un compagnon illisible est copié en `.wd1772.bak`. Réécritures `.msa` et `.wd1772`
  (`util/HostFile`) : lien suivi, droits gardés, lecture seule refusée. Une image dont la
  taille a changé refuse l'état. GEMDOS hôte : états sauvés puis refusés (Fsfirst raté,
  fichier passé en lecture seule), séparateur final et jokers jugés comme la ROM [C].
  Zip : total des disquettes borné à 256 Mo.
- **Puces.** Instruction RESET : coupe un blit ([B] netlist 4051/ST-4082). MFP : un timer qui
  quitte le délai garde son compteur ([B] MC68901 § 5.1.1, 5.2.1). SCC : TxIP sur le vidage du
  tampon, TxIE validé ([B] UM0109 p. 49-50) ; état TT refusé quand le canal B tourne sur
  /RTxC. YM du TT : niveau et filtres du STE ([B] manuel TT § III.9 ; rapport YM/DMA [F]).
  Horloge de l'IKBD sur le quartz en service (elle avançait de 3 min 50 s par jour). Dates
  du son DMA bornées à la relecture.
- **Cœur libretro.** Disques durs (état autonome v4) : un état désigne le disque entier, la base
  qu'il suppose et le calque de la session ; le reprendre remet aussi le disque dur comme il
  était alors. La base est un bloc nommé par son empreinte : 0,95 ms par sauvegarde et 0,18 ms
  par reprise à 20 Mio installés, rien de plus que sans rien d'installé sous anticipation. Repli de TOS entre deux ROM de même version sous
  anticipation et netplay. Touches coincées (rappel clavier, clavier virtuel). Écritures
  jetées puis gardées : disquettes A et B recopiées entières. Archives : extraction
  interrompue, `.zip` donné comme disquette, noms en « # » ou « | ». Triches oubliées au
  déchargement.
- **Interfaces et réseau.** Modem Hayes : une liste blanche illisible le coupe, au lieu de
  lever toute limite. MIDI hôte : un appareil occupé se re-tente sans fermer les autres ;
  statut rappelé en entrée ; le MTC s'arrête avec l'horloge du ST ; la panique ne perd plus de
  messages. EtherNEC ou NetUSBee refusé : plus de reset. Borne, Retina, Web : entrées tenues
  et bandeaux. macOS : une configuration neuve ne va plus dans `NeoST.app/Contents`.
- **Harnais.** Options sans effet du headless refusées ; un binaire ou une ROM libre absents
  rendent 2 ; `check_frame_grid` exige une trame relevée par trame jouée.
- **GEMDOS hôte, état v73** : l'état porte l'empreinte du contenu de chaque fichier ouvert
  (`io/GemdosContent`). Réécrit à taille égale, un fichier garde sa date, et l'état d'une autre
  session s'y reprenait : il est refusé, le fichier nommé, la session intacte. La reprise dans la
  même session (anticipation, états successifs) passe comme avant. Une lecture entière à la
  première sauvegarde, puis environ 3 µs par fichier ouvert. Pas de date de changement sous Windows.
- **Session perdue** (reprise refusée et copie de secours inapplicable) : la machine repart
  comme neuve, dans sa configuration, médias et pile du TT gardés ; un simple hardReset gardait
  l'horloge de l'état à moitié lu. L'interface, le retour arrière et le cœur libretro le disent.
- **Vu sur du réel** : CoreMIDI à points virtuels (un synthé relancé en moins d'une seconde
  restait muet), session graphique Retina (au démarrage, l'avis d'une liste blanche illisible
  était effacé par celui du MT-32), page web sous Chromium.
- **Cœur libretro dans RetroArch 1.22.2** (macOS, arm64) : le retour arrière n'enregistrait rien, la
  taille d'un état grandissait pendant le démarrage ; elle est fixe (`state_size_fixed`). Plus
  d'erreur « Failed to set initial disc index » (`disk_control_initial`). Anticipation, états,
  triches, disquettes et options vus. Reste : `neost-rf` en GLSL 1.30 ne compile pas avec le
  pilote `gl` de macOS (GLSL 1.20). SCSI du TT éprouvé dans l'état autonome ; noms accentués sous
  Windows (compilé, non exécuté).
- Non vérifié : appareil MIDI physique, manette réelle, Windows exécuté, Android.

## 2026-12-03 — Cœur libretro : clavier virtuel, manettes, triches, options, shaders

Branche `libretro-best`, six lots ; banc `tools/run_libretro.py` à 68 cas.

- **Clavier virtuel et aide** (`src/libretro/Osk.cpp`) : clavier du ST dessiné dans une
  copie de la trame, légendes lues dans la ROM du TOS, navigation à la manette, au toucher
  et à la souris, écran d'aide avec pause. Son état d'entrée voyage dans l'état sérialisé
  (bloc `LROSK1`) : anticipation, retour arrière et netplay tapent les mêmes touches.
- **Manettes** (`src/libretro/InputMap.cpp`) : chaque bouton des joueurs 1 et 2 se lie à
  un tir, un tir automatique, une touche du ST, un bouton de souris ou une action ;
  échange des ports à chaud ; périphériques par port (souris, Jagpad, palettes, adaptateur
  parallèle quatre joueurs — ces trois derniers sans programme témoin) ; profils par jeu
  (`data/libretro/input_profiles.txt`). État d'entrée dans le bloc `LRINPT1`.
- **Triches** (`retro_cheat_set`) : écritures octet, mot, long et conditionnelles, avant
  chaque trame émulée, hors de l'état.
- **Options du joueur** : aspect télévision (1,47 à 50 Hz, 1,23 à 60 Hz) ou moniteur,
  volumes du YM2149 et du son DMA, séparation stéréo, norme vidéo imposée, démarrage
  accéléré, lecteur B, protection en écriture (`Fdc::setForceWriteProtect`), écritures
  jetées, témoins des lecteurs, messages en français.
- **États deux fois plus rapides** : CRC-32 d'ARMv8 en trois flux (`src/util/Crc32.cpp`),
  `saveStateWithMedia` sans tampon intermédiaire ; 0,26 ms par sauvegarde au bureau contre
  0,52. Valeurs et format inchangés. Banc `tools/libretro_bench.py`, build PGO+LTO
  `tools/build_libretro_pgo.sh` (non branché sur les paquets).
- **Shaders** : GLSL généré depuis le slang pour le pilote « gl » (`tools/slang_to_glsl.py`,
  `tools/check_glsl.py`, `tools/render_shaders.py`) ; préréglage `neost-rf`, composite PAL
  (Rec. ITU-R BT.470-6). Le masque du verre est décalé de 0,2 cellule : le centre de
  l'écran tombait sur une de ses marches.
- **Robustesse et déterminisme** : banc sous ASan+UBSan (`--asan`), fuzz de l'API
  (`tools/libretro_fuzz.py`), anticipation et netplay sur 98 images de la collection
  (`tools/libretro_sync_campaign.py`). Corrigés : INF du démarrage automatique GEMDOS mis
  dans l'état (**format v72** ; les états v71 sont refusés), reprise d'état pendant une instruction garée par un blit
  HOG (garde `inSlice_` du blitter remise à zéro), redémarrages automatiques sous
  anticipation, jonction netplay après un redémarrage de l'hôte, état hôte du pointeur et
  des touches sérialisé (bloc `LRHOST1`), `desktopMousePosition` sans cache. Le module
  joue `runFrame` sans coroutine.
- **Sources** (2026-12-03) : la matrice du Jagpad et le câblage de l'adaptateur parallèle
  passent du grade F à une mesure tierce sur vrai STE (JOYTEST) ; les rangées du pad
  sélectionnées ensemble se lisent en parallèle (FAQ des ports étendus, 1996), écart voulu
  avec Hatari ; le quartz couleur séparé et la boucle à phase asservie du modulateur sont
  sourcés par le manuel de service 520ST/1040ST et par le schéma Atari C070231 (quartz PAL
  de 32,084988 et 4,433618 MHz, 283 périodes de sous-porteuse par ligne). Les paquets macOS sortent du build
  PGO+LTO (`release.yml`, job `libretro`).
- **Mesure face à hatariB 1.1** (même Mac, réglages par défaut de hatariB) : reprise d'état
  0,26 ms contre 5,85, trame affichée avec une trame d'anticipation 2,56 ms contre 7,99 au
  bureau ; hatariB émule en revanche une trame nue plus vite (0,76 ms contre 1,00 au
  bureau, 1,11 contre 2,01 sous un programme). Tableau → `docs/LIBRETRO.md`.
- Non vérifié : un vrai RetroArch, un pilote GLES, Android. Détail et limites →
  `docs/LIBRETRO.md` ; restes → `TODO.md` § 7.

## 2026-11-30 — Moira amont : `67e7a468` → `57a7035f`

- Quatorze commits de l'amont intégrés par fusion à trois voies : interface
  d'états de Moira (`serialize`, `checksum`, `copyState`, `clearState`),
  sérialiseurs des caches, du FPU et de la PMMU, délégués `acceptsTasWrite`,
  `handleIllegal`, `handleTrap`, `ciin` et `didChangePC` (option
  `MOIRA_NOTIFY_PC`), décodage PMMU du 68EC030.
- Les deux corrections 68030 de NeoST sont désormais dans l'amont : adresse de
  faute logique (PR #55) et trame de bus error autoportante avec le bit RM
  (PR #56). Elles ne sont plus des patches locaux.
- Six fichiers en conflit : texte amont pour les deux PR ; le reset gardé, le
  verrou TAS et le délégué GEMDOS de NeoST gardent leur forme, avec les appels
  amont ajoutés. Les nouveaux délégués ne sont pas surchargés : comportement
  inchangé.
- Format d'état inchangé (v71). `Cpu68k::coreChecksum()` expose le checksum de
  l'amont : un test vérifie qu'un état rechargé le reproduit, sur ST et sur TT au
  milieu d'un gestionnaire de bus error.
- Empreintes `--arch-hash-every` identiques avant/après (ST, STE, Mega STE, TT),
  état complet identique sur TT et ST, sondes Falcon identiques ;
  `tools/run_moira_runner.sh` passe à la nouvelle épingle sans adaptation, tests
  des deux PR compris. Détail → `extern/moira/NEOST_VENDOR.md`.

## 2026-11-30 — MC68030 : fautes de donnée imbriquées et CAS/TAS

- Une bus error de donnée survenue dans le gestionnaire d'une autre ne fait plus
  perdre la complétion de la première : le RTE du gestionnaire externe rejouait
  le cycle, qui refautait (17 fautes au lieu d'une, sans fin). Comme le 68030 et
  UAE, le RTE relit désormais tout dans la trame (SSW, adresse de faute, tampon
  d'entrée) : les fautes s'imbriquent et une trame recopiée ailleurs se complète.
  Moira ne retient plus que la complétion en attente. Une première version, qui
  gardait une pile de trames, est remplacée par cette conception plus simple,
  proposée à l'amont.
- CAS, CAS2 et TAS fautifs posent le bit RM ; si le gestionnaire efface DF, le
  RTE reprend après l'instruction, comme le décrit le manuel du 68030. Le CAS égal
  et le TAS bouclaient sans fin.
- Format d'état v71 ; les états v70 sont refusés. Contre main, empreintes
  `machine` et `cpu` identiques sur ST, STE, Mega STE et TT, sondes du Falcon
  identiques ; seul le bloc `dataCycle` change de taille. Le mot interne de la
  trame s'écrit en deux mots : une écriture longue changeait l'historique du bus
  de données sérialisé. Détail → `extern/moira/NEOST_VENDOR.md`.

## 2026-11-30 — libretro : reprise d'état sous Windows

- Le job `libretro-windows` échouait depuis `929c7675` sur `state_audio_phase` et
  `disk_control_state`. Cause : le dossier des sauvegardes arrive du frontend en
  `D:/…/saves`, le cœur y ajoutait `\neost\disks\…`, et `resolveForeignDisk` rendait
  à la reprise la forme normale `D:\…`. Le FDC compare les chemins chaîne contre
  chaîne : chaque chargement d'état remontait la disquette, et la liste du frontend
  gagnait une entrée, d'où un autre index dans l'état suivant. Le journal de CI montre
  le remontage ; reproduit sous macOS avec un dossier `…/saves/.`.
- `neostSaveDir()` rend désormais la forme normale. Le banc nomme ce qui diffère
  entre deux états (NSTM, tiroir, fraction d'échantillon) et gagne
  `state_save_dir_form`, qui garde la régression sur tous les hôtes (42/42).

## 2026-11-30 — Cartouche STE relogée : un seul décodage du port

- Bit « gamecart » posé (`$FF9000`), une lecture de l'hôte à `$FA0000-$FBFFFF`
  (débogueur, `--dump`, sondes) rendait encore l'octet de cartouche, et consultait
  NE2000, ISP1160 et clés avec leurs effets de bord, là où le CPU et le blitter
  prennent une bus error. Elle rend maintenant `$FF` sans dispatch. Relu sur le
  schéma ST4081S, page 2 : IROM3 et IROM4 sont gardés par GCB, aucune sélection ni
  DTACK à `$FA0000` ; ROM n'est vrai qu'en lecture, l'écriture faute partout.
- `Bus::cartPortSelect` est désormais le seul décodage du port pour `read8Slow`,
  `peek8`, `peekMapped8`, `busFault` et la carte de chaleur. Les extensions du
  port (NE2000, ISP1160, clés) suivent la fenêtre relogée en `$D80000-$DFFFFF` et y
  reçoivent l'adresse `$FAxxxx`/`$FBxxxx` que voit la cartouche.
- Tests : `[mmu]` (deux états du bit, ST, périphérique espion du port) et la carte
  de chaleur. Empreintes `--arch-hash-every 10` sur 600 trames identiques (EmuTOS
  192/256 Ko, TOS 2.06 Mega STE, TOS 1.62 STE).

## 2026-11-30 — Chasse : carte de chaleur, watchpoints et harnais

- Le plein écran et la borne ne restent plus noirs après une ouverture de la
  carte avec la lueur : son rappel de dessin empilait les matrices GL à chaque
  trame. Le blit plein écran pose lui-même les matrices qu'il suppose.
- Le bouton central capture de nouveau la souris dans les marges de l'écran ST
  (bandes et ligne d'aide), jamais au-dessus de la carte. Une flèche tenue pour
  le ST ne déplace plus la carte quand le pointeur y entre.
- Débogueur : « show code at » lit un symbole chargé avant l'hexadécimal, et
  l'hexadécimal strictement (`start` n'est plus $0) ; la molette de la vue
  mémoire garde les petits deltas du trackpad ; la taille d'une plage ne
  déborde plus ; l'instruction en attente est validée à chaque arrêt.
- Watchpoints : adresses normalisées comme le bus les décode (TT et Falcon :
  $FFFF8240 = $00FF8240 ; image ST du TT), plage qui reboucle refusée, lecture
  MOVES en espace programme vue en lecture. Les accès du blitter et des DMA ne
  les déclenchent pas (documenté).
- Enregistreur : longueur Exec prise sur l'opcode exécuté (code réécrit derrière
  la prélecture), lectures d'observation de l'hôte hors carte, carte effacée au
  reset et à tout chargement d'état, mot désaligné du 68030 compté, mot lu en
  trop par MOVEM d16(PC) noté en lecture. Vue : recomposition cumulée sans accès
  manqué, horizon et transformation bornés contre les valeurs aberrantes,
  registre « gamecart » du STE nommé, repère vidéo borné à la RAM.
- Export : `.png` ou `.ppm` (« .png » ajouté), autre extension refusée,
  écrasement confirmé. `--heatmap-mode/-fade` exigent `--heatmap` ; `--heatmap`
  est refusé avec les bancs d'état.
- Harnais `--heat-at` : arguments invalides en échec, répétitions bornées,
  clavier physique, manettes, configuration et `imgui.ini` coupés pendant le run ;
  nouvelles gardes (piles GL, plein écran non noir, marges, touche tenue) dans
  `tools/run_heatmap_gestures.py`.

## 2026-11-30 — Moira amont : `c6fbb4ea` → `67e7a468`

- Sept commits de l'amont intégrés par fusion à trois voies : adresse de faute
  logique du 68040, cycle de donnée fautif complété par le gestionnaire sur
  68030 (`completesDataCycle`), fusion depuis vAmiga.
- Un conflit, dans le MOVEM long : le 68000 garde la lecture excédentaire après
  les transferts. Détail → `extern/moira/NEOST_VENDOR.md`.
- Empreintes de l'état complet (`--state-hash-every`) identiques avant/après sur
  ST, STE, Mega STE et TT, sondes RAM identiques sur Falcon.
- Chasse sur la mise à jour : le cycle de donnée fautif du 68030 entre dans les
  sauvegardes (format v70 ; un état pris entre la faute et le RTE se rechargeait
  avec une bus error de plus, les états v69 sont refusés) ; la trame de faute de
  donnée du 68030 porte l'adresse logique de l'accès (sous PMMU, la complétion par
  le gestionnaire n'avait jamais lieu) ; `tools/run_moira_runner.sh` suit la
  nouvelle épingle. La faute de donnée imbriquée reste une limite de l'amont
  (`TODO.md` § 9).

## 2026-11-29 — Carte de chaleur des accès mémoire

- Une fenêtre « Memory Heatmap » du débogueur montre, mot par mot, ce que le
  CPU lit, écrit et exécute et ce que touchent le blitter, les DMA disque et
  son et les transferts de l’hôte, sur la ST-RAM, la TT-RAM, la ROM, la
  cartouche et les registres d’E/S. Elle se zoome jusqu’aux valeurs, nomme les
  régions et les variables système du TOS, marque la mémoire écran et peut se
  figer. L’enregistreur n’est branché que tant que la fenêtre est affichée et
  ne change pas la trajectoire de la machine.
- Un inspecteur donne l’âge, le compte et l’instruction du dernier lecteur et
  du dernier écrivain d’une cellule, ainsi que les cellules les plus
  sollicitées. Une minicarte, une sélection de plage, un historique des sauts
  et un export PPM complètent la fenêtre.
- La vue mémoire affiche toute adresse lisible sans effet de bord, ROM,
  cartouche et TT-RAM comprises. Le désassembleur montre une adresse choisie
  et revient au PC à la demande. La carte ouvre l’une ou l’autre sur une
  cellule.
- Les raccourcis de la carte ne prennent une touche que lorsque le pointeur la
  survole ; le reste du clavier va au ST, sans clic pour le lui rendre. Le
  bouton central ne capture plus la souris au-dessus d’une fenêtre du
  débogueur.
- `neost-headless --heatmap` et `--heatmap-top` écrivent la carte et le
  classement. Le harnais `--heat-at` du GUI injecte souris et clavier par les
  chemins réels ; `tools/run_heatmap_gestures.py` en joue les gestes.
- Le débogueur surveille une plage de taille quelconque, en lecture, en
  écriture ou les deux, pour le coût d’un seul octet. La carte pose ces
  surveillances sur une cellule ou une plage, la liste du débogueur les montre
  et les retire, et `neost-headless --watch LO-HI:r|w|rw` les accepte.
- L’export de la carte s’écrit en PNG, sans dépendance nouvelle ; `--heatmap`
  choisit PNG ou PPM selon l’extension.
- Les étiquettes de l’axe ne se chevauchent plus et ne sont plus coupées au bord
  de la carte, ni les noms de région. La minicarte se lit d’un coup d’œil.
- Les raccourcis + et − de la carte suivent la disposition du clavier : ils
  marchent en AZERTY. Échap ferme les menus de la fenêtre. Le défilement
  horizontal déplace la vue.
- Le débogueur ouvert depuis la carte ne recouvre plus l’écran ST quand la carte
  a quitté son emplacement d’ancrage ; il se place dessous.
- Le harnais clique chaque bouton à sa place, joue trackpad, AZERTY, ancrage et
  redimensionnement, et ignore la vraie souris et le vrai clavier pendant un run.

## 2026-11-29 — Changement de ROM, écritures disque et pilotage headless

- Lors d’un changement de ROM, le cœur vérifie la compatibilité avec le
  modèle demandé. Un ST peut passer au Falcon avec TOS 4.04, puis au TT avec
  TOS 3.06. Une ROM refusée conserve le profil, la RAM et la ROM en cours.
- Si l’hôte refuse l’écriture des secteurs modifiés, un remplacement ou un
  démontage ACSI ou TT-SCSI garde le disque monté et permet de réessayer.
  Éjecter une carte UltraSatan laisse l’autre carte en place.
- En headless, la fin d’un script joystick rétablit le dernier état demandé
  et préserve l’autre port. Les scripts souris qui se chevauchent respectent
  la priorité du dernier argument. Le serveur et la ligne de commande
  acheminent les événements clavier et souris par le même chemin.
- Le synthétiseur General MIDI conserve le volume, le panoramique et la
  sensibilité du pitch bend à la réception de CC121. Il recentre la molette
  et réinitialise l’expression et la pédale de maintien.
- Le débogueur conserve les adresses de symboles 32 bits sur TT et les
  constantes absolues des exécutables TOS. Il reconnaît les offsets DATA
  et BSS relatifs à leur section quand la table permet de les distinguer.
  Pour les tables ambiguës, il conserve la convention relative à TEXT.
- Le modem Hayes rejette les lignes trop longues avant d’en exécuter le
  début. Il accepte les espaces entre commandes et signale `ERROR` pour
  `ATE2` en conservant le réglage d’écho.
- Le comparateur de traces reconnaît les adresses logiques du 68030 avec
  MMU et l’ancienne syntaxe Hatari. Les mesures de périodes commencent au
  PC demandé et s’interrompent lorsqu’un horodatage manque.
- Les commandes tactiles Web relâchent leurs touches à la fermeture d’un
  panneau ou à la perte de focus. Quand le clavier et le joystick tiennent
  tous deux Espace, la touche reste enfoncée jusqu’au dernier relâchement.
- Sur libretro, la souris relative reste utilisable avant le bureau GEM.
  Désactiver le toucher relâche le bouton virtuel, et un clic physique tenu
  survit à un geste tactile. Les nouveaux états restaurent aussi la fraction
  d’échantillon audio en cours. Les anciens états restent lisibles.
- La borne affiche une seule ligne par disquette quand les dossiers de
  recherche se recouvrent et sélectionne le bon fichier parmi deux homonymes.
  Sur son clavier virtuel, L1 et R1 ne déplacent plus la sélection. Le stick
  respecte la zone morte configurée.
- Les entrées et sorties MIDI sont reconnectées quand la liste des
  périphériques change à nombre égal. Deux claviers de même nom gardent
  leur identité, y compris lorsqu’un seul a pu être ouvert.

## 2026-11-29 — Disquettes homonymes, listes M3U et capture Centronics

- Le bureau, la borne et le headless distinguent deux archives de même nom et
  de même taille par leur contenu. Les disquettes modifiées dans l’ancien
  cache restent accessibles en ouvrant leur fichier directement.
- Sur le Web, deux disquettes déposées sous le même nom peuvent être montées
  en A et B, modifiées et restaurées séparément. Un dépôt refusé conserve
  aussi la ROM courante. Dans le cœur, un échange refusé conserve le réglage
  qui protège le fichier hôte des écritures et l’état de retour arrière.
- Libretro lit les listes M3U avec une marque UTF-8 et les chemins relatifs
  Windows. Le tiroir doit être ouvert pour retirer ou remplacer une entrée.
  Les dossiers de métadonnées macOS imbriqués sont écartés des listes ZIP.
- Le catalogue FAT12 trouve le dossier `AUTO` au-delà des seize premiers
  dossiers. Libretro lance un programme en sous-dossier seulement si le
  catalogue permet de vérifier qu’il est le seul. Le catalogue de compilations retrouve
  aussi une disquette renommée d’après son équipe, comme « Pompey Pirates Disk 12 ».
- Une capture Centronics tronquée fait échouer la commande headless, y
  compris en mode serveur. Si le fichier de remplacement ne peut pas être
  ouvert, l’imprimante continue d’écrire dans la capture en cours.
- Sur le bureau, une touche tenue à la fois au clavier physique et sur le
  clavier à l’écran reste enfoncée jusqu’au dernier relâchement, y compris
  si l’on ferme la fenêtre du clavier.
- Le banc netplay exige au moins une trame de comparaison après le
  transfert d’état et vérifie la longueur des deux relevés. Le banc de
  déterminisme détecte les empreintes absentes et aligne la reprise sur
  leur cadence, y compris quand la mi-parcours tombe entre deux relevés.
- Le banc MIDI garde l’ordre des changements de tempo au même tick et
  vérifie les durées même pour une seule note. Un préfixe enregistré trop
  court pour avoir observé le relâchement d’une note reste accepté.

## 2026-11-29 — Reprise MIDI, clavier libretro et outils de contrôle

- Après un arrêt entre deux doubles-croches, le MIDI Time Code reprend à la
  position annoncée. Une pause silencieuse ne change plus le tempo utilisé
  pour convertir un Song Position Pointer en temps.
- Dans libretro, basculer du clavier local au clavier netplay en maintenant
  Maj la relâche dans l’Atari. Sur Android et dans libretro, deux touches
  physiques associées au même Ctrl ou Alt le maintiennent jusqu’au dernier
  relâchement. Sur Android, la même règle couvre le clavier tactile.
- Les noms de profils du bureau gardent leurs caractères accentués entiers
  à la limite de 64 octets. Les commandes de capture `--shot` et
  `--shot-window` indiquent le chemin en échec et rendent un code d’erreur
  si l’écriture échoue.
- Sur le Web, refuser une ROM importée sous le nom d’une ROM déjà chargée
  laisse l’original accessible depuis le menu.
- Au premier montage et à la réouverture du cache, les métadonnées macOS
  d’une archive sont exclues de la liste des disquettes.
- Le serveur headless rejette les arguments en trop sur les commandes
  `hello`, `observe`, `slots`, `exit` et `quit`. Une faute sur la commande
  de sortie conserve la session et ses sauvegardes.
- Le comparateur d’images tient compte de l’intensité maximale du PPM.
  Le banc sonore signale un échec si Hatari s’arrête en erreur ou si le WAV
  ne contient aucune fenêtre de 40 ms à mesurer.
- Dans le banc libretro, une faute dans le nom du test demandé donne le code
  de sortie 2. Un cas qui dépasse son délai est marqué en échec et son
  processus est arrêté avant le cas suivant.

## 2026-11-29 — Sauvegardes, GEMDOS et interfaces

- Si la disquette B manque, une restauration refusée conserve la disquette A,
  son fichier hôte et l’historique de retour arrière. Dans libretro, une reprise
  rétablit aussi le tiroir et la sélection du menu disque. Tout indice hors
  liste permet de vider le lecteur.
- Le lecteur GEMDOS signale les échecs d’écriture au programme invité. Renommer
  un dossier conserve les chemins relatifs des processus qui travaillent dans
  ses sous-dossiers, comme sur disquette sous TOS 1.04.
- Le tir au joystick clavier préserve Alt gauche. La commande de panique du
  synthé General MIDI et le contrôleur MIDI 121 relâchent la pédale de sustain.
  Le bouton Web de montage en B signale le refus si la disquette est déjà en A.
- La page de géométrie SCSI annonce sa longueur complète. Le calendrier du
  Falcon avance après le passage depuis un Mega STE dont le Ricoh était arrêté.
- Les sondes headless préservent les champs de trame, d’écran et de RAM.
  Le banc A/B GEMDOS signale un processus en échec ou un relevé interrompu.
  Son programme de test termine par `Pterm0` pour rendre la main à EmuTOS.

## 2026-11-29 — Qualification du TT030 après la 0.7.0

- Le port LAN headless suit PA7 du PSG. Deux TT invités échangent RTS, CTS et un paquet de données LLAP. Le SCC prend en compte la recherche d’adresse sur quatre bits.
- Sur une trame SDLC interrompue, le SCC conserve les octets déjà assemblés, enregistre leur nombre et distingue la fin d’abort de la resynchronisation sur le drapeau suivant.
- Les cartouches de diagnostic permettent de relever les alias de ST-RAM, la vidéo couleur et ECL, l’activité simultanée des DMA SCSI/SCC et les acquittements des trois sources d’interruption. Les essais sur émulateur sont consignés dans le [guide TT](docs/TT_BRINGUP.md). Les relevés sur carte restent ouverts.

## 2026-11-29 — Corrections issues de la chasse aux bugs

- Libretro distingue les disquettes, archives et disques durs homonymes par
  l’empreinte de l’image d’origine. Une ancienne copie privée modifiée reste
  accessible en l’ouvrant directement.
- Le lecteur GEMDOS hôte respecte `Fdup` après redirection de la sortie
  standard. Les descripteurs partagent la position du fichier et survivent à
  la fermeture de l’original ainsi qu’à la reprise d’état.
- Le headless extrait les disquettes d’archives comme le GUI. Sur le Web,
  un ZIP contenant un seul fichier à la racine s’importe sur C:.
- Le synthé General MIDI accepte une première note sur chacun des seize
  canaux. Maintenir Ctrl+Alt+R répète le retour arrière.
- Passer du TT au Mega STE conserve l’heure du calendrier. Sur un LBA valide,
  une commande SCSI WRITE(10) de zéro bloc réussit sans phase de données.
- Le sélecteur de ROM distingue deux chemins homonymes et lit la fréquence
  couleur par défaut dans l’en-tête TOS. Le suivi d’écran de l’explorateur
  bitmap respecte la géométrie du ST monochrome et les six modes vidéo du TT.

## 2026-11-28 — Bureau, périphériques et reprise du TT030

- Le moniteur ECL affiche GEM en 1280 × 960. Le palier complet conserve
  les menus des ROM britannique et allemande sur six configurations de démarrage.
- Le contrôleur NCR5380 identifie une cible et transfère des secteurs.
  TOS 3.06 UK exécute le secteur AHDI sans disquette. Le second MFP reçoit
  les interruptions du contrôleur et du DMA. Le RTC
  conserve ses 50 octets de mémoire sur pile dans `neost.cfg`.
- Le DMA du SCC échange des données avec le canal A. Deux SCC échangent des
  trames SDLC avec contrôle CRC, y compris entre deux instances headless sur
  la boucle locale. Le pilote GEMDOS hôte charge des PRG en TT-RAM.
- EmuTOS 1.4 exécute un programme du dossier AUTO et affiche GEM en TT-medium.
  Sur la variante AJAX, TOS 3.06 lit le secteur 16 d’une disquette HD.
- Une reprise de GEM dans un nouveau processus restitue la même mémoire,
  les mêmes pixels et la même trace d’interruptions. La taille de TT-RAM
  se configure dans le GUI, le headless et libretro. [Guide du TT030](docs/TT_BRINGUP.md)

## 2026-11-28 — Clôture du profil Falcon expérimental et priorité au TT030

- Le Falcon accepte 14 Mio de ST-RAM. TOS 4.04 identifie la mémoire, charge
  un programme depuis une disquette FAT12 et atteint GEM. Le palier complet
  vérifie aussi le menu Desk à la souris avec les configurations 1 et 4 Mio.
- L’interface graphique conserve les 50 octets de NVRAM du Falcon dans
  `neost.cfg`. Le headless les recharge avec `--from-cfg`. [Recettes et limites](docs/FALCON_BRINGUP.md)
- La [feuille de route TT030](TODO.md) passe en tête du travail. Les premiers
  lots couvrent les tests de démarrage UK/DE et le moniteur monochrome 1280 × 960.

## 2026-11-28 — Premier amorçage Falcon030

- Le GUI et le headless proposent le Falcon030 avec 1 ou 4 Mio de ST-RAM.
  TOS 4.02 et 4.04 démarrent sans disque et ouvrent le menu Desk à la souris.
  L’horloge Dallas débloque l’initialisation du pilote vidéo. Le VIDEL affiche
  le logo en 640 × 480, puis le bureau GEM en 320 × 200.
- Les lectures MMIO des deux modes de bus sont vérifiées contre quatre
  balayages sur un Falcon réel. Le VIDEL conserve les registres programmés
  par la ROM et sa palette RGB666. [Relevés et périmètre](docs/FALCON_BRINGUP.md)

## 2026-11-28 — Bureau TT030 en basse résolution 256 couleurs

- [B] Le mode 7 du Shifter TT décode huit plans en 320 × 480 et indexe
  directement les 256 couleurs. Le test vérifie chaque indice, le pas de
  ligne, le dernier pixel et la transition avec TT-medium.
- [C/D] TOS 3.06 UK affiche le bureau GEM configuré par disquette. Sa
  capture concorde avec Hatari `36a8acf0` après doublement horizontal
  des pixels NeoST. [Configuration et mesures](docs/TT_BRINGUP.md)

## 2026-11-28 — Porte CPU, conservation de la référence après un échec

- `cpu_swap_gate.py --record` remplace la référence en une opération après validation.
  Une erreur du headless ou une campagne sans empreinte préserve le fichier précédent.
  Les médias absents restent consignés quand au moins un scénario réussit.
- `--check` signale aussi les erreurs d'enregistrement des anciennes références pour les
  scénarios sélectionnés. Avec `rtl_low_pal` en erreur et `mste/bus/byte_off` réussi,
  l'ancienne porte annonçait un accord sur la seule sonde Mega STE.

## 2026-11-28 — Obsession STE : localiser la divergence après le tir

- [D] Comparaison au même numéro de trame avec Hatari `36a8acf0`. Avec le
  relâchement nominal, les trames 9233 à 9235 sont identiques. À 9236, l'écart
  se limite à un voyant en haut de la table (0,02 %). À 9290, NeoST affiche
  0 point et Hatari 5 000. Avancer ou retarder d'une trame le seul
  relâchement dans Hatari fait diverger les images dès le départ du tir.
- `make_ref_traces.py --only obsession_ste_launch` reprend les entrées du
  parcours et aligne les deux traces à l'entrée de la VBL (`$35DC0`).
  Les registres diffèrent déjà à l'entrée. Le flux concorde sur 1 015
  instructions, puis Hatari entre dans le gestionnaire HBL un NOP
  plus tôt dans la séquence observée (IRQ de niveau 2, vecteur `$1A`
  dans la trace NeoST). Le lien avec la trajectoire reste ouvert.

## 2026-11-27 — Obsession STE : première bille jouée

- Le parcours `obsession_ste_first_ball` rejoue la démo v1.1 sur STE, TOS 1.62 UK,
  1 Mio, depuis le bureau GEM jusqu'à la bille suivante. Espace lance la partie,
  les deux touches Maj lèvent les batteurs, puis Flèche bas arme le lance-bille.
  Les empreintes RGB gardent les scènes observées dans NeoST. Le scénario entre
  dans la porte d'échange du 68000.
- [D] Hatari `36a8acf0` atteint les sept scènes, dont cinq identiques au pixel.
  L'écart atteint 0,35 % au bonus. La trajectoire diverge après le tir et le
  score à la bille 2 vaut 125 880 dans NeoST et 15 430 dans Hatari. La cause
  de l'écart reste ouverte.

## 2026-11-27 — Fuzz du chargement des états (A44) ; le web ne recrée plus hors de ses dossiers

- **`neost-fuzz-state`**, au palier `fast` (150 itérations par étage, ~2 s) et dans les builds de
  la CI. ROM factice, sans dépendance. État nu sur ST, STE et Mega STE, octets mutés hors RAM et
  CRC recalculé : un état accepté doit tourner puis rendre un état que la machine relit, la
  référence doit toujours se relire. État avec média sous un résolveur et un filtre bornés à un
  dossier `disks/` : chemin du lecteur remplacé (victime hors du dossier, `..`, nom nu, fichier
  absent) ou bloc des lecteurs muté ; contrat : aucun fichier hors de `disks/` modifié ni créé.
  Témoin : sans résolveur, le même état forgé réécrit bien la victime. 0 violation à 400
  itérations. Inscrit à `tools/fast_guards.json` (son prototype a trouvé les deux défauts d'états
  forgés de la chasse).
- **Web : un état ne recrée plus une disquette hors de `/disks` et `/uploads`**
  (`Fdc::setMediaRecreateFilter`, `recreateMediaIfAllowed`). Avant, un état forgé pouvait créer un
  fichier n'importe où dans le FS virtuel (sans en écraser) ; hors des dossiers, c'est désormais le
  résolveur qui cherche la disquette du même nom, ou refuse.

## 2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives

- **TAI du MFP gardée par le /RESET** (`Mfp::resetChip`) : c'est une broche ([B] MC68901 § 5.1.3),
  sur STE la ligne XSINT du son DMA, qui joue à travers RESB. La remettre à 0 perdait le front
  suivant d'un Timer A en comptage (IPRA `$20` sans RESET, `$00` avec). Hatari l'efface : écart voulu.
- **États forgés** : une échéance négative autre que −1 n'est plus admise par le `Scheduler`
  (`scanNextDue` la lisait « rien d'armé » : assert en debug, dates fausses en release) ; le
  contrôle de géométrie du `Shifter` somme en 64 bits (débordement signé sous UBSan).
- **Web : résolveur des disquettes d'un état**, borné à `/disks` et `/uploads`. Un état forgé ne
  fait plus réécrire une ROM de `/userroms` ni un fichier du disque GEMDOS (`/hd`).
- `parseChannelMask` borne ses nombres (une ligne `1-2147483647` bouclait jusqu'à `INT_MAX`),
  `Blitter::reset(cold)` remet la recharge du X count, `presentAudio` (libretro) ne boucle plus si le
  frontend n'accepte rien.
- **`neost-fuzz-disk` fuzze aussi les archives** : zip (stocké et deflate), gzip et un 7z LZMA2
  embarqué, mutés ; contrats : rien au-delà de 256 Mo, un « oui » rend la taille annoncée, un nom
  passé par `safeMemberPath` ne remonte jamais. 5 000 archives par passe, 0 violation.

## 2026-11-27 — Trois passes adversariales de chasse aux défauts : cinq corrigés

Trois relectures indépendantes (entrées non fiables ; logique des puces ; frontends, états
et réseau), chaque candidat réfuté avant d'être retenu, puis revérifié dans le code.
- **Un état autonome forgé réécrivait un fichier quelconque de l'hôte** (`Fdc::restoreMedia`).
  Son chemin de disquette n'était confié au résolveur du frontend que s'il n'existait pas ;
  existant, le fichier se montait en `.st` brute et recevait l'image de l'état, avec le
  drapeau de recopie lu dans l'état lui-même. Reproduit par `retro_unserialize` (netplay,
  état partagé) : 22 octets d'un fichier témoin devenus 737 280. Désormais tout chemin d'un
  état étranger passe par le résolveur (refus s'il ne rend rien) ; celui du cœur libretro ne
  reprend tel quel qu'un chemin de `saves/neost`. Un état étranger ne peut plus lever la
  protection en écriture d'une disquette déjà montée. Le web n'a pas de résolveur : son FS
  virtuel borne le risque.
- **libretro : la taille d'un état grandissait sans le dire.** `loadContent` remettait la borne
  de `retro_serialize_size` à zéro à chaque redémarrage automatique (mémoire, machine, TOS) :
  2 921 897 → 3 985 098 octets après un passage à 2 Mo, et le tampon déjà alloué par le
  frontend (anticipation, retour arrière, netplay) refusé ensuite. La borne ne se remet plus
  à zéro qu'au chargement d'un contenu, et le cœur déclare
  `RETRO_SERIALIZATION_QUIRK_CORE_VARIABLE_SIZE`.
- **IKBD, souris relative avec Y inversé (`$0F`) : signe faux à la saturation.** Δy était borné
  à −128 puis multiplié par −1 : +128, réécrit `$80`. Un mouvement rapide de −200 sortait
  `$80 $48` (−56) au lieu de `$7F $49` (+200). La ROM 6301 applique le sens au décodage, avant
  la saturation ([C] `$F41F-$F42D`, `$F4C4-$F4FE`) ; Hatari (`36a8acf0`) a le défaut.
- **Zip et gzip décompressés sans plafond** (`Archive.cpp`) : 611 Ko donnaient 600 Mo en mémoire
  puis dans le cache. Décompression dans un tampon de la taille annoncée, plafonnée comme le 7z
  (256 Mo).
- **Lecture hors de l'image ROM** (`GemdosHd::romGemdosClock`) : la boucle s'arrêtait à `i+1 < n`
  et lisait `rom[i+5]` (ASan, ROM terminée par `30 39`).
- Restés ouverts, au TODO : TAI du MFP au RESET (§ 3.2), et les défauts mineurs de la
  « Chasse du 2026-11-27 » (§ 8).

## 2026-11-27 — MICROWIRE : écriture pendant l'envoi ignorée, tranché par Atari

- **Écrire la donnée ou le masque pendant un envoi MICROWIRE est ignoré** : « Subsequent writes
  to the data and mask registers are blocked until sending is complete » (STE Developer Information
  Addendum, Atari, 1989). NeoST le faisait déjà, comme Hatari ; MiSTery arrête l'envoi. L'item du
  TODO et le cas Systematic Error (`docs/CASE_STUDIES.md`) sont clos : la commande `$048C` y
  passe, aigus à +12 dB.
- **Donnée relue pendant l'envoi : vers 0, pas en rotation.** La note dit que les registres
  « (or either one) return to their original state » ; une rotation de la donnée, essayée,
  bloque l'init LMC des TOS 1.62 et 2.06 et d'EmuTOS, qui attendent que `$FF8922` relise 0
  (TOS 1.62 `$E002FC-$E00306`). Le TOS tourne sur le fer : seul le masque revient, la donnée
  sort vers 0, comme chez Hatari et MiSTery. Commentaire [B]+[C] dans `DmaSound.cpp`.

## 2026-11-27 — Mixage du LMC1992 selon Atari ; écarts de son du blitter : un décalage

- **Commande « Set Mix » du LMC1992** d'après le STE Developer Information Addendum (Atari, 1989,
  § « Volume and Tone Control ») : `00` = YM à −12 dB, `01` = YM mixé, `10` = YM coupé, `11` réservé.
  Le LMC suit le DAC : la commande vaut aussi DMA à l'arrêt. NeoST rendait `00`, `10` et `11` en
  « DMA seul » pendant une trame et laissait le YM intact au repos. Hatari (`36a8acf0`) coupe bien
  le YM au repos, mais rend `00` en « DMA seul » ; la note prime. TOS 1.62, 2.06 et EmuTOS programment
  `01` au boot (vérifié) : rien ne change pour un programme qui ne touche pas au mixage. Défaut à froid
  `01` pour la même raison. Table de vérité `dmasound-mono` étendue aux trois codes, DMA au repos.
- **Écarts de son de la fenêtre de reprise du blitter** : Arkanoid II, le plus gros, est le même son
  décalé de 1,2 ms (corrélation 0,987). Les trois inconnues sonores examinées décalent le son de
  1 à 8 ms sans le changer.

## 2026-11-27 — Sensibilité des inconnues suivantes ; FIFO du son DMA tranchée par Atari

- **FIFO du son DMA du STE : quatre mots**, d'après le STE Developer Information Addendum d'Atari
  (25 mai 1989, § « Additional Considerations », ajouté à `setup_silicon_refs.sh`). NeoST et Hatari
  avaient déjà 8 octets ; le RTL MiSTery en a 7 mots, choix d'auteur. L'inconnue passe de [F] à
  [B] et sort du TODO. Avec 7 mots, le son de trois titres se décale (Lethal Xcess : ~1 ms).
- **Le banc de sensibilité compare aussi le son** (`--sound-dump`). Sept inconnues rejouées sur
  leurs runs, avec un témoin (binaire alternatif sans alternative active) toujours à zéro :
  phase TX de l'ACIA libre (son de 9 runs sur 31, décalé de quelques ms : A_416 7,6 ms),
  fenêtre de reprise du blitter supprimée (son de 7 runs sur 24), moteur ON après un `$D0` au
  repos (image d'Epic, 273 pixels sur une capture), OVRN acquitté par RDR seul, Lost Data après un
  Read Track, octet pair du MFP : état interne modifié, rien de visible ni d'audible. Les deux écarts
  de son examinés sont des décalages (corrélation 0,93 à 0,99 une fois recalés), pas un autre son ;
  ceux du blitter restent à examiner.

## 2026-11-27 — Inconnues [F] : ce que les titres traversent, puis ce dont ils dépendent

- **72 chemins [F] instrumentés** (`NEOST_F("id")`, `src/util/Unknowns.hpp`, rapport
  `neost-headless --unknowns`) et **classés par nombre de titres** (`tools/rank_unknowns.py`) :
  collection en ST, STE et Mega STE, plus les 881 disquettes LGD en ST, 979 disques, 1 175 runs. Un run
  de base sur `disks/diskA.st` retranche ce que le TOS traverse seul.
- **Compter la sensibilité, pas le passage.** Trois sites comptaient un contexte, pas l'inconnue :
  la phase du LOAD vidéo se déclenchait sur toute trame qui touche la palette (885 titres, dont
  les lignes qui clignotent pendant un dépack), alors que sa date ne sert que hors RAM ; posé là
  où la décaler de ±4 cycles change le mot lu, il tombe à 5 titres. La date de perte d'un octet
  en overrun ACIA (37 titres) ne compte que si RDR a été vidé dans le dernier demi-bit : aucun
  titre. Nouveau site pour la règle des 16 µs après un `$Dx` ([B] WD177X-00 p. 1-16, non
  modélisée) : aucun titre ne s'y expose.
- **Banc de sensibilité** (`tools/sensitivity_unknown.py`) : rejoue les runs d'un site avec un
  binaire où le choix [F] est remplacé, compare l'état (`--arch-hash-every`) et l'image. Bus
  ouvert d'une banque RAM vide (35 titres, 57 runs) : avec `$FF` (MAME) ou `$00`, l'état change
  pour 11 runs, l'image pour 2 titres seulement — The Union Demo (l'animation de l'intro se
  décale, puis tout se rejoint à la partie suivante) et E605 sur ST (114 pixels). La valeur du
  bus ouvert reste [F], mais presque rien n'en dépend.

## 2026-11-26 — GPIP5 : disquette et disque dur ACSI câblés ensemble

- **Source primaire retrouvée** : Atari, « Atari Computer System Interface (ACSI) », notes
  d'application du 27 septembre 1985 (bitsavers, ajoutées à `setup_silicon_refs.sh`). Leurs
  chronogrammes montrent la cible ACSI qui relâche IRQ au front de /CS suivant : octet de
  commande ou lecture du statut.
- **GPIP5 porte deux sorties câblées**, l'INTRQ du WD1772 et l'IRQ de la cible ACSI : une IRQ
  ACSI ne remplace plus les sources disquette, la lecture du statut FDC n'efface plus l'IRQ
  ACSI, et la lecture du statut ACSI la relâche. Hatari sépare les deux lignes depuis
  `b83e3cc7` mais ne relâche l'IRQ ACSI qu'à la commande suivante : NeoST suit la note.
  Tests `fdc_acsi_logic` (une IRQ disquette forcée tient la ligne après le statut ACSI, une
  IRQ ACSI survit au statut FDC) ; UltraSatan et NetUSBee bootent comme avant.

## 2026-11-26 — what.if.game (SYNC, 2022) : étalon et démo de la page web

- **what.if.game**, préversion de SYNC (code Troed) à la Silly Venture 2022 SE : un moteur de jeu à
  défilement horizontal par pas de 4 pixels, obtenu en écrivant la résolution 3 au Shifter, dont le
  multiplexeur d'horloge ne sort alors plus rien (relevé d'ijor, que la démo cite). À sa sortie, elle
  ne tournait dans aucun émulateur. NeoST la joue de bout en bout, identique à Hatari au pixel de la
  trame 2600 à 9000 (17 points), et aussi sous EmuTOS. Nouvel étalon `whatifgame` (ST 4 Mo, TOS 1.04,
  oracle Hatari), et nouvelle démo de la page web (EmuTOS 192 Ko FR, ST 4 Mo).
- **Banc au pixel, forme `res3`** (`run_stcpu_raster.py --kind res3`) : contre le RTL dérivé des
  schémas d'ijor, 15 dates sur 64 identiques avec un arrêt de 16 cycles, 5 et 7 avec 8 et 12. Le
  modèle garde la phase d'arrêt d'une trame à l'autre, NeoST la remet à 0 comme Hatari. what.if.game
  stabilise avant chaque arrêt et ne départage pas. Le vrai modèle passe par la logique de recharge
  du Shifter (TODO).

## 2026-11-26 — Portages des derniers commits d'Hatari

- **`.DIM` « secteurs utilisés seulement » de FastCopy** : reconstruit d'après la seconde FAT
  (secteurs système, puis seuls les clusters utilisés), monté en lecture seule. Ces images
  ne se montaient pas. Une telle image mal formée n'est plus montée brute et inscriptible.
  Hatari `36a8acf0` refuse au passage toute `.dim` (signature `$42 $43` au lieu de `$42 $42`,
  commit `42f3b642`) : non suivi.
- **`Dsetdrv` : octet bas seulement**, comme TOS 1 à 3 (Riemann II, d'après Hatari). Le
  repli sur le dernier `Dsetdrv`, au boot, ne restait plus sur l'ancien lecteur.
- Vérifiés sans changement : MFP (DDR à 0 au reset), blitter sur GPIP3, horloge IKBD à l'arrêt
  quand le mois vaut 0 et blocs IPF « raw » : NeoST les traitait déjà. Non porté : GPIP5
  partagée FDC/ACSI (TODO), et `_bootdev` forcé au disque hôte (NeoST garde celui du TOS).
## 2026-11-26 — Oracle Hatari épinglé sur `36a8acf0`

- **Épingle déplacée de `f0736b24` (2026-08-18) à `36a8acf0` (2026-11-24, v2.6.1-devel,
  194 commits amont)** : `tools/setup_hatari.sh`, `tools/hatari_oracle.sh` et les oracles
  FPU. Rien n'a bougé côté mesures : les 45 étalons `hatari` sont reproduits à l'identique
  par l'oracle régénéré (`run_etalons.py --oracle-check`). Les traces de timing et du bus
  Mega STE sont identiques ; leurs références n'ont changé que par l'empreinte des sources.
  Le décimal FPU (161 348 cas) et FMOVECR (2 048) ne montrent aucun écart.
- **Patch oracle** régénéré sur la nouvelle épingle : les événements souris de la fifo
  (`leftdown`, `mousemove`…) sont désormais dans l'amont, leurs hunks sortent du patch.
  Hatari se construit maintenant avec SDL3.
- Les citations `@ f0736b24` du code restent vraies à leur révision et ne sont pas réécrites.

## 2026-11-26 — Campagne CD LGD : entrées des menus, aucun défaut propre à NeoST

- **Entrées 1 à 5 des menus** (Automation, Pompey Pirates, Medway Boys : touche à la trame
  2500, captures 4000 et 6500 contre Hatari, ST, TOS 1.04 UK, 1 Mo) : 4 115 lancements, dont
  3 926 sans écart (moins de 5 % de pixels aux deux captures). Tous les écarts persistants
  tombent dans des classes tranchées
  (`docs/CASE_STUDIES.md`) : animations et scrollers décalés, PRG `AUTO` tronqués, bureaux
  gelés ou vides (menu quitté en superviseur, pile sur les tampons de GEMDOS : loterie
  d'interruptions, Hatari y tombe aussi), MED_023 qui plante chez les deux, et A_195, une
  interruption parasite du MFP que NeoST prend selon la fiche MC68901 (course d'un cycle,
  aucune des 8 autres graines ne la reproduit). Quatorze disques arrêtent le CPU sous Hatari
  (double faute) : NeoST s'arrête aussi sur douze ; les deux autres (A_412, A_481) sont une
  loterie d'interruptions où Hatari passe aussi avec une autre graine.
- **FoF (58 disques)** : leurs menus attendent ESPACE puis F1 à F5 (`--key 2500:57 --key
  3500:<58+k>`, captures 5000 et 7500) : 58 sur 58 identiques pour chaque touche, 42 menus
  réagissent. Les 16 plus anciens (001 à 012, 018B, 028, 036B) se pilotent à la souris :
  ESPACE, puis le pointeur depuis le coin haut gauche, 7 pas de 6 px à droite, 4 + 3(k−1) vers
  le bas, clic. 12 réagissent, identiques à Hatari ; FOF_009A, 009B, 011 et 036B ne réagissent
  à rien. Un écart sur FOF_003 venait d'un clic au bord du bouton (pointeur décalé d'un pixel
  entre les émulateurs) : 0,0 % en visant le centre.
- **A_107 et FOF_020**, abîmés d'un bit dans les zips de l'ISO finale, sont pris dans l'ISO
  bêta de 1998 (`CD [LGD_CD1][BETA]`), saine pour ces deux-là : boot et entrées identiques à
  Hatari. La campagne est close ; disques et résultats restent hors dépôt
  (`~/Downloads/atarist-lgd-cd/`).

## 2026-11-26 — Campagne CD LGD : boot des 881 disquettes, deux corrections

- **Boot de `CD [LGDCD]`** (Automation, Pompey Pirates, Medway Boys, FoF ; ST, TOS 1.04 UK,
  1 Mo, `compare_titles.py` aux trames 1000 et 2500) : 865 disquettes identiques à Hatari,
  9 écarts d'animation (scrollers, barres du dépacker). Six menus Automation montrent 11 bombes
  puis le bureau : leur programme `AUTO` est tronqué d'un octet dans la table de relocation, et
  le boot dépend de la date des interruptions pendant Pexec (4 sur 8 dans les deux émulateurs).
  Disques défectueux, pas NeoST. Récit : `docs/CASE_STUDIES.md`.
- **Plein écran : ligne démarrée avant la dernière écriture de la précédente.** Le rattrapage
  live de la Glue initialisait la ligne N+1 (`startHBL`) sur une requête Timer B, avant le passage
  en haute résolution en fin de ligne N ; « gauche +2 » restait sous le retrait gauche et le
  compteur vidéo avançait de 232 octets. Il refait désormais l'initialisation après l'écriture
  tardive, comme `Video_StartHBL` d'Hatari à la vraie HBL. Menu Pompey Pirates n° 1 v2 :
  12,7 % → 0,0 %. Seul étalon touché : le snapshot `loste_newyear_ste`, refait. Sa ligne 9
  démarrait en 508 cycles entre deux bascules de la ligne 8 au lieu des 512 qu'y trouve la HBL ;
  la démo lit le compteur vidéo et prend une autre texture. Hatari diffère des deux images.
  Diagnostic : `NEOST_GLUE_DIAG` imprime `[GLUR]` à chaque réinitialisation.
- **Oracle Hatari : touches 1 à 8 et Échap.** `hatari-event keydown 2` tape le CARACTÈRE « 2 »
  (scancode 3) : Hatari ne lit un scancode que sur deux caractères ou plus. `compare_titles.py`
  et `hatari_oracle.sh` l'envoient en hexadécimal (`0x02`). La divergence notée sur l'étalon
  `loste_sowatt_st` en venait : 0,0 % avec la bonne touche.

## 2026-11-26 — GUI et borne : disquettes en archive

- **`.zip`, `.7z` et `.st.gz` montés comme des disquettes** dans le GUI de bureau et la
  borne : déposés sur la fenêtre (1re image en A, 2e en B, comme deux fichiers), passés en
  argument (`neost jeu.7z`), laissés par un profil (`disk=`, `diskb=`), choisis dans la
  ludothèque ou le menu de la borne. Cas d'origine : Bruce Lee zippé (2026-11-13), et
  `VECRALLY-V.1.7z` posé dans `disks/`.
- **Extraites une fois, jamais réécrites** (`util/ArchiveDisks`) : les images seules, sous
  `<dossier de neost.cfg>/archives/<nom>-<taille>/`. Le lecteur réécrit son image quand le ST
  écrit : monter l'archive elle-même aurait perdu les sauvegardes ou réécrit l'archive. La
  taille dans le nom sépare deux `Disk1.zip` de deux jeux. Écriture par un `.part` renommé :
  une extraction coupée ne laisse pas d'image tronquée.
- **Ludothèque** : une archive pas encore ouverte s'affiche telle quelle ; ensuite, ses
  disquettes (`Jeu.zip > DISK2.ST`), chacune montable dans A ou B. Rien n'est ouvert pendant
  le parcours : le dossier se déduit du nom et de la taille. Un `.gz` n'est listé que s'il
  emballe une image (`.st.gz`), pas un `.tar.gz`.
- `neost-selftest` : `testArchiveDisks` (tri, sous-dossiers, zip-slip écarté, écriture du
  jeu gardée à la réouverture, gzip nommé ou non, recensement de la borne) et l'argument
  positionnel `.ZIP` ; 1060 contrôles. Essai réel : `neost etos192fr.img VECRALLY-V.1.7z`
  monte l'image, identique octet pour octet à celle que sort `bsdtar`.

## 2026-11-26 — Libretro : mémoire automatique, MIDI, campagne soldée

- **Mémoire automatique** (option Mémoire, *Automatique* par défaut) : un programme qui
  écrit au-delà de la RAM depuis la RAM puis plante redémarre une fois avec 2 ou 4 Mo. Le
  `Bus` retient ces écritures perdues (`voidWrites`, le TOS écarté) ; le plantage se lit dans
  `proc_lives` (`$380` = `$12345678`, [C] TOS 1.04 et EmuTOS) ou un 68000 arrêté. New
  Zealand Story (D-Bug) redémarre seul en 4 Mo et va en jeu ; campagne : aucun autre titre
  touché, **54** écrans de jeu (53). Cas `ram_auto`, `ram_probe_kept`.
- **MIDI** : le module prend l'interface MIDI de RetroArch. MIDI OUT, octets datés au cycle
  de l'ACIA (319,6 µs entre deux octets à 31 250 bauds), envoyés pour une trame entendue
  seulement ; MIDI IN sur option, à la cadence du câble. Le frontend de test gagne
  l'interface ; cas `midi_out`, `midi_hidden`, `midi_in`.
- **Epic et Golden Axe** : pas des défauts. Identiques à Hatari (0,0 % de la trame 1000 à
  4000) ; dans le module, ils demandent le disque 2 (`docs/CASE_STUDIES.md`).
- Banc : 35 cas.

## 2026-11-26 — Libretro : le disque dur dans l'état

- **Calque d'écriture ACSI** (`Acsi::setWriteOverlay`, activé par le seul cœur libretro) :
  les secteurs écrits restent en mémoire par-dessus l'image et entrent dans l'état autonome
  (**v3** ; v1 et v2 se relisent). Un retour arrière ou une trame d'anticipation défait une
  écriture sur C:, un invité du netplay la reçoit, et la copie privée n'est réécrite qu'à la
  destruction de la Machine (fin du contenu, redémarrage). Avant, l'image était écrite au
  fil de l'eau et deux joueurs divergeaient dès qu'un programme écrivait.
- L'empreinte d'en-tête hache le **nom** de l'image sous calque : un joueur et sa propre
  copie, dans un autre dossier, n'est plus refusé.
- `retro_serialize_size` réserve 4 Mo au calque ; avec un disque dur, sauvegarde 0,42 ms et
  reprise 0,38 ms (0,51 et 0,50 ms avec une disquette).
- Cas `hard_disk_state` : un programme écrit un secteur par `Rwabs` et le relit ; copie
  intacte pendant la session, écriture défaite par un état antérieur, portée chez un second
  joueur et rendue à sa copie à la fermeture. Il échoue sur le module d'avant.
- Campagne (81 images, TOS Atari) après le passage du blitter au STE : inchangée, sauf
  systematic_error, même scène saisie pendant un fondu (le programme démarre une trame de
  redémarrage plus tôt).

## 2026-11-26 — Libretro : archives .7z, module macOS universel, paquets par hôte

- **`.7z`** : `util/Archive` lit les archives 7z par le décodeur C du SDK LZMA (7-Zip 24.09,
  domaine public, vendorisé dans `extern/lzma` sans modification, `NEOST_VENDOR.md`).
  `archive::Reader` met zip et 7z derrière une même interface ; le cœur libretro ouvre un
  `.7z` comme un `.zip` (liste, disquettes, programme sur C:). Vector Rally (STE, 2026,
  livré en `.7z` : `VECRALLY.ST` et `VRALLY.PRG`) démarre de son archive et se joue.
  Selftest (LZMA2 et PPMd, bloc solide, dossiers, flux abîmé), cas `sevenzip_disk`.
- **Module macOS universel** (arm64 + x86_64, macOS 11) : il charge aussi dans le cask
  `retroarch` de Homebrew, x86_64. Banc complet passé sur les deux tranches (x86_64 sous
  Rosetta). Une liste d'exports (`src/libretro/exports.apple`, pendant de `link.T`) retire
  les 19 typeinfo de libc++ que la tranche x86_64 exportait en plus des 25 `retro_*`.
- **Le `.info` porte la version** du build (`display_version`, pris à `NEOST_VERSION_STR`).
- **Paquets par hôte** : `packaging/libretro/package_libretro.sh` range module, `.info`,
  shaders, EmuTOS et bruits du lecteur comme les dossiers de RetroArch ; le `.dylib` est
  re-scellé ad hoc après `strip`. `release.yml` bâtit, vérifie (exports, DLL importées),
  joue et empaquette Linux x86_64 et arm64 (glibc 2.35), macOS universel et Windows x86_64
  (MinGW UCRT, runtime statique). Artefacts du run seulement : `publish` les écarte, leur
  publication attend l'auteur. Le `.dll`, bâti ici en compilation croisée, n'importe que
  KERNEL32 et l'UCRT ; il n'a pas encore tourné sur Windows.
- **Machine automatique : le blitter mène au STE a priori** (décision de l'auteur). Vector
  Rally redémarrait en Mega ST, où sa palette perdait le quatrième bit (238 au lieu de 255) ;
  il redémarre en STE. Le Mega ST reste le repli sans TOS pour STE dans le dossier système.
  Cas `blitter_ste` et `blitter_megast_fallback`.
- Pas de sortie publique du cœur libretro pour l'instant (décision de l'auteur).

## 2026-11-25 — Libretro : repli de TOS, disquettes sœurs strictes

- **Repli de TOS** : une première disquette qui devait démarrer seule (boot exécutable ou
  `\AUTO`), sans autre programme, laissant la machine au bureau GEM (tableau Line-A, stable
  une seconde, après 10 s), redémarre avec un autre TOS de la même machine, deux fois au
  plus, en TOS « Automatic ». Vroom (Lankhor, relocation tronquée, bureau sous TOS 1.04 chez
  NeoST comme chez Hatari) roule sous TOS 1.02 ou EmuTOS. Cas `tos_fallback` (un `\AUTO` qui
  rend la main : EmuTOS FR → EmuTOS US, sans boucle).
- **Disquettes sœurs** : seulement si le jeton qui diffère est un indice de disquette. Vroom
  et son crack, ou deux compilations Fuzion, ne forment plus de fausse liste. Cas
  `sibling_disks`.
- **Confrontation à Hatari** : Great Giana Sisters (`--auto A:\GIANA.PRG`, TOS 1.04) finit au
  même bureau chez les deux, 0,0 % aux trames 1000 à 3000 (`docs/CASE_STUDIES.md`).
- Campagne : **54** écrans de jeu sous TOS Atari (52 avant), 48 sous EmuTOS ; une passe sous
  TOS 1.02 (`--tos tos102`) en donne 43, le démarrage automatique exigeant TOS 1.04.

## 2026-11-25 — Libretro : campagne de compatibilité, autorun et machine automatique revus

- **`tools/libretro_corpus.py`** : 81 images privées (`disks/st`, `disks/stx`) passées dans
  le module, sous EmuTOS puis avec un TOS Atari, écran final classé (jeu, bureau, noir,
  autre) et planche contact. Avant correctifs : 49 écrans de jeu sous TOS Atari, 45 sous
  EmuTOS ; après : **52 et 48**.
- **Autorun** : un boot exécutable ou un `\AUTO` n'empêchent plus le choix — le démarrage
  automatique part du bureau, qu'un boot qui lance le jeu n'atteint jamais ; les boots de
  cracker qui rendent la main bloquaient Pirates, Stormlords, Simulcra, Killing Game Show,
  Bolo. Et l'unique programme d'un unique dossier (`RICK_DAN.GER\RICKLOAD.TOS`).
  `FloppyCatalog` lit désormais les dossiers de la racine.
- **Machine automatique** : la faute vient du `Bus` (registre absent, avec le PC et le
  vecteur 2 **à l'instant de la faute**) au lieu de la dernière faute du CPU. Corrige deux
  défauts : Stardust sous TOS 1.04 (le double défaut écrasait la faute du son DMA : écran
  noir sans redémarrage) et Wings of Death (sonde du blitter avec un gestionnaire rendu au
  TOS dans la même trame : redémarrage à tort en Mega ST). Deux redémarrages au plus
  (Mega ST puis STE : systematic_error). Le mot « STE » isolé dans le nom démarre en STE
  (Faster).
- Banc : cas `probe_restored`, `ste_name` (24 cas) ; selftest du catalogue revu.

## 2026-11-25 — Libretro : premier essai dans un vrai RetroArch

- **macOS, RetroArch 1.22.2 Metal (M1)** : le module charge en natif et lance Bubble Ghost
  (STX) seul ; options en français ; 320 × 200 à 1,6 et 50,05 Hz annoncés d'emblée, sans
  autre annonce ; préréglage `presets/NeoST/NeoST.slangp` trouvé seul, 5 passes slang
  compilées sous Vulkan (MoltenVK) et sous Metal ; captures F8 en jeu avec lignes de
  balayage et courbure.
- `tools/retroarch_try.sh` : ne force plus `glcore` (absent des versions macOS), pilote
  au choix par `RA_VIDEO_DRIVER`, refus clair d'un RetroArch d'une autre architecture
  (le cask `retroarch` est x86_64 et OpenGL seul : prendre `retroarch-metal`), bruits du
  lecteur fournis, résumé du journal sans MoltenVK, options du cœur isolées
  (`core_options_path`, réglables par `RA_CORE_OPTIONS`), historique coupé.
  `--max-frames-ss` ne capture rien sous macOS : F8 en jeu.
- Pilote **Metal** de RetroArch : tout est très ralenti, que l'accélération du chargement
  soit active ou coupée, sauf bouton du touchpad tenu ; avec **Vulkan**, Bubble Ghost charge
  seul. Défaut de RetroArch sous macOS, pas du cœur (au frontend de test, le titre vient en
  380 trames). La notice conseille Vulkan.

## 2026-11-25 — Écritures des disquettes protégées dans l'état

- **État autonome v2** : une STX/IPF y porte son overlay d'écriture (format `.wd1772`,
  `StxImage::overlayBytes`). À la reprise, `Fdc::restoreMedia` compare l'overlay de l'état
  à celui du lecteur ; différent, l'image revient à l'origine (`StxImage::resetOverlay`, qui
  reparse les octets gardés et rétablit les durées de tour d'une IPF) puis l'overlay de
  l'état est rejoué, et le fichier compagnon réécrit ou effacé. Égaux — chaque trame
  d'anticipation —, rien ne bouge. Un état v1 se relit, son overlay inconnu laissé tel quel.
  Les copies du retour arrière portent aussi l'overlay ; sa barrière `stxWrites` reste
  (TODO § 7, « Retour arrière : franchir les écritures STX »).
- Test `stxOverlayStateCases` : WRITE SECTOR réel sur une STX minimale, copie d'avant et
  d'après, aller-retour par le format d'état ; reprendre l'avant relit `$A5`, l'état d'après
  relit `$5A`, le `.wd1772` suit. Contrôle sur Lethal Xcess (STX) dans le cœur libretro :
  200 trames rejouées à l'identique depuis un état pris en plein chargement.

## 2026-11-25 — Libretro : bruits du lecteur, carte mémoire

- **Bruits du lecteur** dans le flux de la trame : `audio/DriveSoundMix` (cœur, WAV PCM
  8/16 bits lus et rééchantillonnés sans bibliothèque). Le ronron suit l'état du moteur
  (rampe de 10 ms), les pas et les déplacements de tête sont des événements du FDC joués
  pour les seules trames entendues. Lecteur vide : silence. Options « Drive sounds » et
  volume (75 % par défaut) ; échantillons dans `system/neost/drivesound`. Cas `drive_sound`.
- **Carte mémoire** : `SET_MEMORY_MAPS` (ST-RAM grand-boutiste à l'adresse 0), republiée
  après un redémarrage sur une autre machine ; vérifié dans le cas `needs_ste`.

## 2026-11-25 — Libretro : disques durs, toucher, un invité rejoint l'hôte

- **Netplay entre deux machines** : un état nomme ses disquettes par leur chemin absolu,
  celui des copies privées de l'hôte, absent chez l'invité. `Fdc::setMediaPathResolver`
  (cœur) : un chemin absent est demandé au frontend, qui rend le sien ; le module cherche
  la copie privée, la disquette d'archive ou celle de la liste de même nom. Nouveau banc
  `tools/libretro_netplay.py` (CI) : hôte et invité en deux processus aux dossiers
  distincts, ceux de l'hôte effacés, invité écarté de 37 trames puis rejoignant à la trame
  500 — image et RAM identiques pendant 400 trames.
- **Disques durs** `.hd`/`.vhd` en contenu : ACSI 0, copie privée dans
  `saves/neost/harddisks/`. Cas `hard_disk` : image fabriquée par le banc (secteur racine
  Atari, partition GEM FAT12), EmuTOS lance `C:\AUTO\RED.PRG`.
- **Toucher** : option « Touch moves the GEM pointer » (active sur Android),
  `RETRO_DEVICE_POINTER` → `Machine::desktopMouseMove` avec une file d'actions. Cas
  `touch_pointer` : un double tap ouvre la fenêtre du lecteur A.
- Banc : constructeur FAT12 à sous-dossiers (`fat12_volume`), 21 cas.

## 2026-11-25 — Libretro : archives, options en français, netplay au clavier

- **Correctif du chargement accéléré** (poussé le même jour) : il suivait le **moteur** du
  lecteur. Lecteur vide, le WD1772 ne voit aucune impulsion d'index et ne coupe jamais le
  moteur : un programme sur C: tournait huit fois trop vite, et une touche tenue quatre
  trames de l'hôte en durait trente-deux, que le TOS répétait (dix échos au lieu d'un).
  L'accélération suit désormais une **commande en cours sur une disquette**
  (`Fdc::floppyCommandActive`) et se coupe dès qu'une entrée est tenue. *ChuChu Rocket*
  (330 Ko sur disquette) : titre en 1 020 trames de l'hôte au lieu de 2 190. Cas
  `fast_floppy_idle` au banc.
- **Archives** : `util/Archive` (cœur, sans bibliothèque) liste et extrait un `.zip`
  (stocké, deflate) et décompresse un `.gz`, CRC vérifiés, chemins à risque refusés
  (zip-slip) ; deflate de stb_image compilé en statique. Le cœur libretro les décompresse
  une fois dans `saves/neost/archives/<nom>/` sans jamais réécrire un fichier extrait :
  liste `.m3u` de l'archive, sinon ses disquettes en liste, sinon son programme sur C:
  (`CHUCHU_L.ZIP`), sinon son dossier en C:. `block_extract = true`.
- **Options en français** par `SET_CORE_OPTIONS_V2_INTL` quand RetroArch est en français ;
  l'anglais reste la référence.
- **Netplay** : port 3 « Keyboard (for netplay) » (clavier relu à chaque trame, rappels
  ignorés, touches relâchées au changement de mode), port 4 « Mouse (for netplay) ».
- Banc : 19 cas (`fast_floppy` mesure un vrai chargement, `fast_floppy_idle`,
  `netplay_keyboard`, `options_french`, `zip_program`, `zip_disks`, `gzip`) ; tests
  `testArchives` dans `neost-selftest`.

## 2026-11-25 — Libretro : le cœur `neost_libretro`

Le cinquième frontend, selon `docs/LIBRETRO.md` : un module qui n'exporte que les 25
`retro_*` (`-DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON`, script de version sous ELF), avec son
`.info` (`savestate_features = "deterministic"`), un guide (`packaging/libretro/README.md`)
et des shaders slang.

- **Image** : trame rognée sur `stContentRegion` sans copie, `SET_GEOMETRY` après trois
  trames identiques, maximum 640 × 400, aspect du bureau (1,6 en basse, moyenne et mono),
  hystérésis comptée sur les seules trames montrées. Option *Framing* : adaptatif, zone
  active, cadre entier. La cadence annoncée est celle que le TOS établira (en-tête 50/60 Hz) :
  la Glue démarre à 60 Hz, et l'annoncer réinitialisait deux fois le pilote au boot ; une
  grâce de 120 trames retient les changements de cadence.
- **Système** : TOS choisi par `TosChoice` dans `system/neost/` (Atari PAL d'abord, puis
  EmuTOS), quartz de la ROM (`resolveQuartz auto` : 59,958 Hz pour un ST américain), RAM,
  moniteur, horloge hôte ou figée.
- **Machine automatique** : un programme qui lit un périphérique absent sans gestionnaire
  de bus error à lui redémarre sur la machine qui le porte (68000 arrêté sous TOS Atari, ou
  faute prise en RAM avec le vecteur 2 dans la ROM sous EmuTOS). Stardust démarre en STE.
- **Disquettes** : copie privée dans `saves/neost/disks/` (l'original n'est jamais écrit),
  interface de changement étendue, `.m3u` à libellés, disquettes sœurs reconnues par
  `MediaScan::areSiblingImages` (Rainbow Islands A → B par R3), témoin du lecteur,
  **chargement accéléré** (jusqu'à 8 trames émulées par trame hôte moteur allumé : 63 au
  lieu de 370 pour la première lecture de `PDATS295.msa`), **autorun** des disquettes non
  amorçables à un seul programme (Bubble Ghost). Programmes `.prg/.tos/.app` sur C:,
  cartouches `.stc`.
- **Entrées** : RetroPad → joystick (A = haut pour sauter, réglable), touches sur Y/X/Start/
  Select/L/R, souris au stick droit et L2/R2, clavier positionnel `RETROK` → scancode ST,
  descripteurs.
- **Cœur** : `Fdc::motorOn()` (bit S7 du registre d'état) et `Fdc::readLogicalSector()`
  (lecture hors émulation, STX/IPF compris) ; **`io/FloppyCatalog`** (secteur de boot
  exécutable, catalogue FAT12, dossier `\AUTO`, choix du programme), testé dans
  `neost-selftest` sur une image synthétique.
- **Shaders** (`packaging/libretro/shaders/`) : les cinq passes slang de POM2 (câble, halo,
  verre, présentation) portées au ST — horloge des points déduite de l'image (8, 16,
  32 MHz), moniteur choisi par la hauteur (SC1224 sous 300 lignes, SM124 au-delà), masque
  en triades. Préréglages `neost-auto`, `-sc1224`, `-sm124`, `-peritel` et préréglage de cœur
  `presets/NeoST/NeoST.slangp`. Réglages ajustés à l'œil marqués `[F]`.
- **Bancs** : `tools/run_libretro.py` (13 cas, frontend ctypes `tools/libretro_frontend.py`,
  médias libres) et `tools/check_slang.py` (SPIR-V par glslangValidator, préréglages) ;
  job CI « Cœur libretro ». Jamais lancé dans un vrai RetroArch à ce jour.

## 2026-11-25 — Web : bundle local allégé, Blue Period retirée

- **Build web local** (`NEOST_WEB_FREE_ONLY=OFF`) : il embarquait `roms/` et `disks/` en
  entier, soit 194 Mo d'`index.data` téléchargés et gardés en mémoire à chaque chargement,
  dont 16 seulement atteignables (les menus ne lisent que la racine des dossiers). Il
  embarque désormais la liste libre, plus les fichiers à la racine de `roms/` et `disks/`
  aux extensions des menus : **21 Mo**. Les démos du menu « Demos », qui manquaient au
  build local, y sont désormais (le scénario `demos` du banc y passe).
- **Blue Period** (STE 2 Mo) sort des démos de la page, à la demande du mainteneur : sept
  démos restent. L'étalon `blue_period` du harnais est inchangé.

## 2026-11-24 — Web : disques durs dans la page, lien de cours, états avec disquettes

Pour le cours d'assembleur 68000 de l'issue #45 (outils sur C:, travail des étudiants
sur D:, postes où rien ne s'installe) : ce qui demandait une page intégratrice se fait
désormais dans la page publique.

- **Bloc « Hard disk (GEMDOS) »** (`web/shell.html`) : un dossier de l'hôte copié en C: ou
  D: (`input webkitdirectory`, dossier racine retiré), D: vide, programme au boot,
  **export `.zip`** de C:/D: écrit par la page (méthode stockée, CRC-32, noms UTF-8) et
  **rechargement** d'une archive (stockée ou deflate par `DecompressionStream` ; dossiers
  lettre → lecteurs, sinon C: ; déchets macOS écartés ; « .. » neutralisé). Garde de
  départ et de rechargement étendue aux lecteurs.
- **Lien de cours** : `?hd=<archive>&boot=<programme>&mono=1` — l'archive servie à côté
  de la page remplit les lecteurs et le programme démarre, sans une ligne de code.
- **Signal « prêt »** pour une page intégratrice : promesse `window.neostReady` et
  événement `neost-ready` (la page occupe `neostOnReady`, qu'il ne faut pas remplacer).
  README réécrit en conséquence.
- **États avec disquettes** : *Save state* écrit un état autonome
  (`Machine::saveStateWithMedia`) ; la reprise recrée une disquette déposée disparue
  avec la page (`Fdc::recreateMediaFile`, option `recreateMissing`, jamais par-dessus un
  fichier présent, chemin absolu sans « .. »), dans son conteneur (`.msa` encodée, `.dim`
  avec en-tête). `stateWithMediaHeaderOk` valide aussi le CRC des lecteurs : un état
  corrompu est refusé avant de toucher à la machine. Un `.state` nu reste accepté.
- Build : le shell devient dépendance de lien de `neost-web` (`LINK_DEPENDS`) — modifié
  seul, il ne régénérait pas `wasm/index.html`.
- Banc web : scénarios `hdui` (contrôles du bloc, export relu octet par octet, archive
  deflate d'un dossier de cours, lien de cours) et `statedisk` (disquette déposée revenue
  d'un état après rechargement, `.state` nu accepté) ; `saves` et `gemdos` verts.
  `neost-selftest` : recréation refusée par défaut, acceptée sur demande, conteneurs
  `.msa` et `.dim`.

## 2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur

Préparation d'un cœur libretro, sans une ligne de libretro (carte : `docs/LIBRETRO.md`).
Aucun changement d'émulation : paliers `fast` et `full` verts (les oracles FPU, qui
compilent `Fpu.cpp` hors CMake, lient désormais `util/Log.cpp`), états `.state` des
binaires précédents relus.

- **États rapides.** Le CRC-32 octet par octet pesait ~80 % d'un `saveState` comme d'un
  `loadState` (profil `sample` sur une boucle de 1 500 sauvegardes). `util/Crc32` passe par
  l'instruction CRC32 d'ARMv8 quand le compilateur l'annonce, sinon par un découpage par
  8 octets ; valeurs identiques, gardées par `neost-selftest` (trois chemins, toutes
  longueurs et alignements, valeur de contrôle `$CBF43926`). Tampon de secours de `loadState`
  réutilisé, réserve du tampon de sauvegarde. Mac arm64, état de 1,87 Mo : sauvegarde
  6,3 → 0,41 ms, reprise 7,6 → 0,52 ms (le chemin portable : 1,4 ms par CRC). Une trame
  coûte ~1 ms : l'exécution anticipée de libretro, qui fait les deux à chaque trame, devient
  tenable.
- **États autonomes** (`Machine::saveStateWithMedia` / `loadStateWithMedia`). Le `.state` ne
  porte pas les disquettes, et `Fdc::writeBack` recopie chaque écriture dans le fichier hôte :
  une trame jouée par anticipation qui écrivait sur la disquette n'était pas défaite par la
  reprise. Le conteneur `NSTM` colle l'état intact et les deux lecteurs (`Fdc::writeMedia` /
  `readMediaCopy`, pistes réécrites comprises) ; la reprise valide l'en-tête, remonte les
  disquettes comme le retour arrière, puis charge l'état (en-tête validé une fois). Une copie
  relue porte une génération étrangère (`Fdc::kForeignGen`), et la remontée passe par un
  `memcmp` quand rien n'a changé. Remplissage final toléré : l'état GEMDOS grandit au boot
  (+322 octets entre 200 et 400 trames sous EmuTOS), libretro veut une taille fixe.
- **Recettes partagées.** `Machine::switchTos` (charger, puis profil exigé par le TOS depuis
  la machine demandée) remplace le changement de ROM d'Android et le repli du web, qui
  chargeait EmuTOS 192 Ko sans rejouer la garde. `armAudioClocks` (sans lui la machine est
  muette ; contrat de drainage écrit) remplace quatre copies, `freezeHostClocks` la date
  figée du headless, `setJoysticks` (IKBD + ports manette STE) trois copies.
- **État de processus.** Les verrous du cadrage adaptatif étaient des statiques de fonction,
  hérités par un nouveau jeu dans le même processus : `FramingLatch`, tenu par l'appelant (le
  GUI en garde un pour bureau et borne, comme avant). Test : une `Machine` reconstruite
  repart du même état qu'une première.
- **Journaux.** 224 `fprintf(stderr, …)` du cœur (et la trace IKBD) passent par `neost::log::err` : identique
  sur stderr tant qu'aucun puits n'est posé, détournable par `setSink` (libretro :
  `retro_log_printf`).
- **Géométrie et cadence.** `pacing::AvTracker` n'annonce une taille ou une cadence qu'après
  trois trames identiques, et distingue la taille (`SET_GEOMETRY`) de la cadence
  (`SET_SYSTEM_AV_INFO`).
- **Bibliothèque partagée.** Option `NEOST_PIC` : cœur PIC à visibilité cachée ;
  `neost-shared-probe` (une `.so` qui construit une `Machine`, joue une trame, sérialise et
  reprend un état autonome) n'exporte qu'un symbole. Job CI « Réseau hôte désactivé ».
- Bits joystick sans GLFW (`io/StJoyBits.hpp`). Tests : `tests/libretro_frontier_logic.cpp`.

## 2026-11-24 — CI Windows : migration vers UCRT64

- MSYS2 a retiré GLFW du dépôt MINGW64. Le paquet Windows x64 se construit
  désormais dans UCRT64 avec GLFW statique. Le contrôle des imports admet
  `ucrtbase.dll`, fournie par Windows 10 et 11.

## 2026-11-23 — Web : dossiers GEMDOS et démarrage automatique

- Deux exports WebAssembly pour les pages intégratrices (`neost_set_gemdos` et
  `neost_set_autostart`, issue #45). Le montage d'un dossier de `Module.FS` et
  son démontage passent par un démarrage à froid, après la fin d'une instruction
  suspendue par JSPI. Le TOS initialise la cartouche GEMDOS existante et son
  bureau lance le programme configuré via l'INF virtuel.
- Le banc couvre le repli sans JSPI, la protection en écriture et le retrait
  d'un dossier pendant un montage différé. Le ZIP web est téléchargeable
  directement depuis GitHub Pages.

## 2026-11-18 — Icône : le logo de la page web

- L'icône des paquets (`.app`/`.dmg`, AppImage, APK Android) reprend le logo de l'en-tête de la
  page web, les cinq barres inclinées (variante « C3 »), sur une dalle sombre façon écran :
  halo, scanlines, liseré. Elle remplace le « ST » en pixels verts.
- `packaging/make_icon.py` la génère sans police (résultat identique sur toute machine) :
  `neost.png` en 512×512, plafond de linuxdeploy et du 256@2x de l'`.icns`, et les cinq
  `mipmap-*/ic_launcher.png` d'Android.
- La page web gagne un favicon SVG, le même dessin.

## 2026-11-18 — Haute résolution sur moniteur couleur : trame noire

- Transbeauce 2 passe en résolution 2 pendant ses chargements (~4,5 s). NeoST montrait alors
  l'image mono 640×400 en noir et blanc, sur un moniteur couleur qui ne lit pas la broche mono et
  ne se cale pas sur des synchros à 35,7 kHz. Une trame démarrée en haute résolution avec un
  moniteur couleur est désormais présentée noire (`Shifter::finishFrame`).
- Rien d'autre ne change : le GLUE produit les synchros mono quel que soit le moniteur ([B] ST-4081
  f. 10), donc cadence 71 Hz, compteur vidéo et lignes rendues restent ceux du mode mono, et la
  géométrie du cadre est inchangée. Moniteur mono : intact (bureau EmuTOS vérifié).
- [F] restant : ce que portent les broches RGB en mode mono et ce que montre un vrai SC1224 qui
  décroche. Hatari rend ces lignes en basse résolution (repli qu'il juge incertain) : écart
  ouvert, `HATARI_DIVERGENCES.md` § 2.

## 2026-11-18 — Web : huit démos, chacune dans sa configuration

- La page en ligne propose une boîte **Demos** : un choix recharge la page avec la machine,
  la RAM et le TOS de la démo (`?machine=&mem=&demo=`), ROM et disquette passées en argv
  (`Module.arguments` → `main` de `main_web.cpp`) : la machine est construite et boote
  directement dessus, sans changement de ROM à chaud.
- **EmuTOS FR (50 Hz) pour toutes** : ces démos sont écrites pour le PAL, et l'EmuTOS US par
  défaut de la page tourne à 60 Hz. Cela vaut aussi pour les trois démos déjà embarquées
  (Cuddly Demos, No Cooper, Closure), qu'on ne pouvait lancer que sur l'EmuTOS US.
- **Cinq démos de plus**, chacune jouée sous EmuTOS dans sa configuration avant d'entrer :
  The Overscan Demos, Suretrip 49 %, Ika I Compofylla, shforstv (ST 1 Mo), Blue Period
  (STE 2 Mo). **Écartées** : Infinite Live of the Blitter (retour au bureau sous EmuTOS),
  The LoSTE Screens (bloqué sur LOADING), Punish Your Machine (menu atteint, parties non
  vérifiées). Paquets bureau inchangés : on y pose son propre TOS.
- Bundle web : 7,6 Mo de données. Noms sans espaces, copies faites au configure
  (`NEOST_WEB_CATALOG_DEMOS`), `THIRD-PARTY.txt` complété.
- Banc : scénario `demos` de `tools/check_web_jspi.mjs` sur le bundle de production
  (`NEOST_WEB_FREE_ONLY`) — pour chaque démo, ROM, disquette, machine et RAM relues au
  journal du cœur, écran autre que le bureau d'EmuTOS ; bouton *Run demo*.

## 2026-11-18 — Plein écran : le retrait gauche standard sortait 4 px à gauche

- **Défaut** : sur une ligne au retrait gauche standard (`glue::LEFT_OFF`, shift −4), le rendu
  appliquait le décalage d'Hatari par-dessus un repère qui le compte déjà, la faute qu'A40 avait
  corrigée pour le retrait MED de Closure. Toute image plein écran sortait 4 px trop à gauche.
  `Shifter.cpp` : `shEff = 0` et 4 colonnes de queue à l'index 0 (algèbre d'A40, [D] Hatari
  `video.c` @ f0736b24).
- **Exhibiteur** : Transbeauce 2 (menu principal, testé à la demande de l'auteur), image entière
  à 4 px de l'oracle et exacte une fois décalée : 60,79 % → 0,0 %. Même cause pour deux écarts
  restés sans explication : The Overscan Demos (15–17 % → 0,0 %) et Suretrip 49 % (33,45 % →
  0,0 %), plus shforstv (0,0 %).
- **Étalons** : les 42 `hatari` restent verts. `overscan_demos`, `suretrip49_tunnel` et `shforstv`
  passent de snapshot à oracle Hatari (trame retenue à l'égalité exacte, `oracle_scan` 90) ; les
  snapshots `loste_sowatt_st`, `loste_newyear_ste`, `ika_compofylla` et `shforstv_ste` sont
  reposés (décalage de 4 px, rien d'autre). Échelle : 45 `hatari`, 15 `snapshot`.
- Reste `[F]` : le repère suppose le même retard pipeline après DE sur lignes normales et
  left-off. Les cas 13/9/5/1 (scroll 4 px) gardent leurs valeurs, faute d'exhibiteur.
- Transbeauce 2, autres constats : intro et écran des boules identiques à Hatari, aucun plantage
  sur 12 000 trames ; pendant le chargement, la démo passe en haute résolution sur moniteur
  couleur et NeoST montre l'image mono là où Hatari reste presque noir (traité plus haut).

## 2026-11-18 — Web : commandes tactiles et plein écran sur iPhone

Deuxième lot repris de la copie `ajfarrell75/atarist1`, réécrit sur la grammaire de l'APK
Android (`handleTouch`) plutôt que sur la leur.

- **Souris tactile** (active d'office sur téléphone et tablette) : l'écran sert de pavé,
  glisser = mouvement relatif à l'échelle de l'APK (900 unités par largeur), reste
  fractionnaire gardé, chaque doigt diffé contre sa propre position ; tap = clic gauche,
  tap à deux doigts = clic droit, boutons L et R tenus pour glisser dans GEM. Le clic d'un
  tap est tenu 4 trames par le cœur (`neost_touch_tap`) : l'IKBD ne lit l'état des boutons
  qu'à la VBL.
- **Joystick tactile** : un pavé 8 directions où le doigt glisse sans se lever (zone morte
  centrale), FEU et ESPACE, sur le port de la boîte Joystick, OR-é avec les manettes. Un
  appui bref est vu au moins une trame.
- **Clavier ST à l'écran** : scancodes de l'IKBD (F1-F10, pas de F11/F12 qu'aucun ST n'a),
  Shift/Ctrl/Alt collants, libellés des lettres selon le pays du TOS (AZERTY sous TOS FR,
  QWERTZ sous TOS DE/CZ, touche ISO hors US). Par `Machine::keyEvent`.
- **Plein écran sans l'API** (Safari sur iPhone) : repli « immersif » en CSS ; barre
  flottante (clavier, joystick, sortie) dans le plein écran, réel ou immersif.
- **Sélecteurs de fichier** sur appareil tactile seulement (*Boot floppy…*, *Insert
  floppy…*, *Open state / TOS…*) : on n'y dépose pas de fichier.
- Banc : scénario `touch` de `tools/check_web_jspi.mjs` (événements tactiles CDP, Chrome) :
  échelle du glissé, taps, curseur GEM amené sur la barre de menus d'EmuTOS jusqu'à
  dérouler « Desk », 8 secteurs du pavé, port, Shift collant, libellés FR, repli immersif.

## 2026-11-18 — Web : save-states, TOS déposé, capture d'écran

Trois fonctions de la copie `ajfarrell75/atarist1` (septembre 2026, frontend web), réécrites
sur la page actuelle : leur diff partait de la 0.6.1 et ne s'appliquait plus.

- **Save-states** : bouton *Save state* (fichier `neost-<machine>-<date>.state`) ; déposer le
  fichier sur l'écran restaure. L'en-tête est validé avant de toucher à la session (machine,
  RAM, ROM exacte, CRC) et le refus dit pourquoi. Pendant un blit HOG garé (JSPI), la
  sauvegarde est refusée avec le motif du cœur, la restauration attend le déroulement de
  l'instruction, comme un changement de ROM. Les disquettes ne sont pas dans l'état, comme
  sur le bureau.
- **TOS déposé** : une image `.img/.rom/.tos/.bin` déposée sur l'écran est chargée par le même
  chemin que le menu ROM, rejoint le menu et ne quitte pas la page. `Bus::loadTos` accepte
  n'importe quelle image (ROM de diagnostic) : 1 000 octets nuls passaient, basculaient le STE
  en ST et le laissaient mort. Le dépôt exige donc l'en-tête TOS (`$60`, vérifié sur TOS 1.00
  à 4.04 et EmuTOS). Changer de machine ou de RAM prévient que la ROM déposée sera perdue.
- **Capture** : bouton *Screenshot*, PNG de la vue affichée (recadrage du zoom adaptatif
  compris), pixels doublés comme à l'écran. Pendant un blit garé, elle attend la trame close
  suivante.
- Défaut trouvé en route, dans ce lot : un tampon de 64 Ko sur la pile wasm (64 Ko par
  défaut sous Emscripten) écrasait des globales, et le changement de ROM suivant mourait
  dans `std::ifstream` (« null function »). Lecture dans le tas.
- Banc : scénario `saves` de `tools/check_web_jspi.mjs`, vert sous Chrome 157 et Firefox 160
  (aller-retour d'état à l'octet, refus CRC / autre ROM / ROM invalide, cas du blit garé) ;
  suite complète verte sous Chrome.

## 2026-11-16 — Fuzz côté invité : registres d'E/S, NAT et modem

- Fuzz des registres d'E/S sous ASan + UBSan : du code 68000 aléatoire, lancé à chaque
  VBL après un boot EmuTOS, martèle MMU, vidéo, FDC/DMA, PSG, son DMA, blitter,
  SCC/SCU/FPU, MFP, ACIA, RTC et le port cartouche. 5 000 itérations sur ST, Mega ST,
  STE et Mega STE, avec NetUSBee (clavier et disque USB), ACSI et UltraSatan : aucune
  violation, et chaque état sauvé ensuite se recharge. Harnais hors dépôt.
- NAT, fuzz des trames de l'invité (hôte factice, 17,6 M trames, 94 % des lignes) :
  aucune violation mémoire. Un défaut de logique : un paquet émis depuis la passerelle
  (10.0.2.2) en faisait l'adresse de l'invité, et le NAT ne répondait plus à l'ARP de
  la passerelle. `BuiltinNat::onIpv4` ignore désormais les sources réservées
  (`extern/nat/README.md`, cas 3 de `builtin_nat_test.cpp`).
- Modem : `ATDhôte:4294967319` composait le port 23 (`std::atoi` sans contrôle de
  débordement). Le port n'accepte plus que 1 à 5 chiffres, de 1 à 65535 ; sinon `ERROR`.
  Test dans `tests/hayes_modem_logic.cpp`.

## 2026-11-16 — Save-states forgés : débordements signés dans la validation

- Fuzz des save-states sous ASan + UBSan : 24 000 fichiers mutés champ par champ
  (RAM exclue, CRC recalculé), rechargés puis émulés 20 trames. Cinq fichiers
  fautifs, trois défauts, tous des débordements d'entier signé (comportement
  indéfini) ; aucun accès mémoire hors bornes.
- `ar.check` n'interrompt pas l'évaluation : un champ déjà rejeté servait encore
  à calculer les bornes suivantes. `Machine::serializeState` (`2 * lpf_`,
  `8 * lpf_ * cpl_`, `frameEnd_ - now`, horloge CPU) et `Scheduler::serialize`
  (`now_ ± 2³²`) calculent désormais sur des copies bornées ; chaque champ garde
  son propre contrôle.
- MFP : un bit IPR posé sans date d'arrivée (`pendingTime_ = kNever`) faisait
  déborder `irqTime_ + kIrqDelayToCpu` en cours d'émulation. `raiseAt` pose
  toujours les deux ; le chargement refuse maintenant le cas forgé et borne
  `irqTime_`. Test `tests/mfp_state_forgery_logic.cpp`, qui échoue sans le correctif.
- Sans effet sur un état valide : format inchangé (v68), paliers `fast` et `full` verts.
  Passés aussi sous sanitizers sans erreur : 22 étalons (démos, auto-tests, boots
  TOS), `neost-selftest` et 80 000 itérations du fuzzer de disquettes.

## 2026-11-15 — shforstv STE : réveil STOP/HBL

- Une HBL préarmée doit être présentée au CPU arrêté lors de son dispatch,
  comme une HBL qui n’a pas été préarmée. Le chemin omettait ce commit et
  ajoutait parfois 12 cycles au réveil : retrait gauche raté, puis écran noir.
- Régression interne : deux STOP, 512 lectures vidéo, huit positions d’un
  événement sans effet avant HBL. Deux positions changeaient 84 lectures ;
  les huit sont maintenant invariantes. Aucun changement du cœur Moira vendorisé.
- Banc CPU + GSTMCU épinglé : résultats conservés à 50 et 60 Hz. Nouveau
  snapshot `shforstv_ste` ; catalogue porté à 67 étalons machine.

## 2026-11-15 — shforstv : flash de reprise STF

- Compteur vidéo maintenu en rechargement pendant VSYNC : une écriture de base
  après le début du restart appartient encore à la trame suivante. shforstv
  écrit à la ligne 310, cycle 82 ; l’ancienne base figée au cycle 56 produisait
  une image corrompue après Espace. Correctif général, sans détection du titre.
- Six vérifications MMIO ST/STE : écriture pendant VSYNC, base retenue à sa fin,
  absence de reload après VSYNC. Sonde GSTMCU reproductible `probe_video_load.py --reload`.
- Les corruptions STE de shforstv restent distinctes et ouvertes ; les essais
  désactivant les longueurs de ligne ou déplaçant HBL ne sont pas intégrés.

## 2026-11-15 — busdisplay Ika et scrolling shforstv

- Corrigé le départ d’une ligne vidéo préparée par Timer B puis invalidée par
  une annulation de bordure sur la ligne précédente : 204 octets lus au lieu du
  défaut 160, sans décaler tous les plans suivants. Test de régression GLUE ajouté.
- Diagnostic complémentaire : PYM après deux Espace identique à Hatari à VBL9000
  (ST/TOS1.04 UK, rendu 1 et 2 Mo identique). Infinite Live : motifs suspects aussi
  présents dans Hatari. Ces accords ne remplacent pas une capture matérielle.
- Busdisplay Ika : historique horodaté des mots CPU, relu mot par mot par la vidéo
  lorsque la RAM est absente. Motifs tournants et texte retrouvés, phase DE+6
  issue du RTL GSTMCU ; exactitude sur silicium ST encore à confirmer.
- Tests de chronologie, rebouclage, RAM présente, sérialisation et remise à zéro.
  Format d’état v68 : les anciennes sauvegardes v67 sont refusées explicitement.
- Étalons : Ika remplace son ancien snapshot incorrect ; shforstv couvre désormais
  le défilement activé par Espace.

## Huit démos ajoutées aux étalons et à Floppies (2026-11-15)

- Neuf scénarios : Blue Period et Infinite Live adossés à deux captures Hatari exactes, sept snapshots explicites pour les six autres productions (LoSTE en ST et STE). Ika conserve un défaut connu, les parties non couvertes sont nommées au catalogue et au TODO.
- Neuf disquettes visibles dans `etalons/demos/`, dont deux pour Punish Your Machine. Conteneurs AUTO pour les exécutables fournis, sans patch binaire; TOS privés aux chemins usuels, non versionnés.
- Comparaison GEMDOS : initialisation Hatari du lecteur virtuel activée, boot rapide conservé désactivé. Le runner des étalons accepte les scancodes datés et refuse un CPU halted même lorsque le headless retourne zéro.

- Test modem : le temps de garde de +++ est vérifié aux trames 49 et 50, indépendamment de la vitesse hôte. L’ancien délai mural de deux secondes ne laissait passer que 38 polls ici, faux échec reproduit.

## 0.7.0 — nouveau cœur 68000, TT030 expérimental et Falcon030 en alpha (2026-11-29)

NeoST utilise le Moira officiel de Dirk W. Hoffmann
6.0b1 (`c6fbb4ea`) avec les adaptations de bus et d'interruptions de NeoST.
Les modèles ST, Mega ST, STE et Mega STE exécutent le 68000. La nouvelle
représentation de la file de prélecture et des registres porte le format
d'état à **v69**. Pour reprendre un état de la 0.6.5 (v67) ou des builds
intermédiaires (v68), utiliser le binaire qui l'a créé.

- Le profil TT030 expérimental démarre TOS 3.06 UK et DE jusqu’au bureau GEM. Il gère
  la TT-RAM, les écrans couleur et ECL 1280 × 960, et l’amorçage SCSI.
  Le profil Falcon en alpha atteint GEM sous TOS 4.02 et 4.04. Le DSP,
  l’audio Crossbar et les transferts disque dur restent à réaliser sur Falcon.
- Dans le navigateur, les dossiers hôtes deviennent des lecteurs GEMDOS,
  les états se téléchargent et un lien peut lancer un programme depuis
  un ZIP de cours. Le bureau et la borne ouvrent les disquettes en archive.
- Les corrections couvrent notamment les écritures GEMDOS via `Fdup`, le
  montage des archives en headless, les premiers messages de note MIDI
  sur les seize canaux et le suivi vidéo dans l’explorateur bitmap.

Le 28 novembre 2026, sur le pin d’import initial `bf98107f`, 37 des 48
variantes du banc RTL fx68k concordaient cycle à cycle (34 avant le portage). Les trois gains concernent des doubles fautes. La
variante de bus error présente les mêmes valeurs sur ses 611 accès ; un cycle
de TAS la sépare encore du RTL. [Mesures et incertitudes](docs/FX68K_BENCH.md).

Le protocole et les résultats de la migration figurent dans
[le bilan du port](docs/MIGRATION_MOIRA_070.md).
[Notes de version en anglais](docs/release-notes/0.7.0.md)

## 0.6.5 — la dernière sur le Moira de NeoST (2026-11-13)

Dernière version sur le cœur 68000 actuel : la suivante intégrera celui de POM68K. Elle reste
la version de repli tant que le nouveau cœur n'a pas fait ses preuves, et la référence de la
porte d'échange s'enregistre sur son commit.

**Retour arrière** : un état par seconde gardé en mémoire, Ctrl+Alt+R recule (GUI de bureau,
web, Android ; éteint par défaut). Les disquettes reculent avec la machine, fichier hôte
compris.

**Fidélité** : Closure ne montre plus de trames noires dans son grand logo (saut STOP sur la
grille paire du 68000), et l'image du personnage ne clignote plus dans ses bordures (trames
moyennes rendues bordées). Fin de trame du son DMA datée au dernier mot lu, RESET du son DMA,
hardscroll LO/MED/LO et écritures `$FF8264` en pleine ligne selon le modèle du Shifter,
compteur DMA sur 22 bits, lecture de `$0-$7` en ROM, IKBD `$19` et BREAK des puces série
selon leurs fiches et la ROM 6301. Quartz au choix (`--quartz`, page Machine) d'après des
relevés de vrais ST.

**Jeux** : Lemmings joué jusqu'au niveau 2, Pacemaker, Obsession et Extase rejoints aux
parcours contre Hatari, 27 en tout. Le son de 95 titres comparé à Hatari. TOS 1.06 US
démarre ; les TOS TT/Falcon sont refusés proprement.

**Usage** : choisir un modèle dans la configuration choisit aussi un TOS qui le fait tourner ; le zoom adaptatif ne cadre plus de bande noire au-dessus d'Enchanted Land ; douze dispositions de clavier de plus ; disquettes de menus nommées d'après le
catalogue CompDisks ; explorateur de bitmaps dans le débogueur ; splitter clavier et MTC
pour la station MIDI ; liste blanche de domaines pour le NAT et le modem ; la disquette
STinG + EtherNEC est livrée ; page ROM et dongles sur Android ; un blit HOG long ne fige
plus le web ni Android.

**Robustesse** : deux chasses aux bugs (images forgées, GEMDOS hôte par processus, options
strictes du headless, Windows au-delà de 4 Gio).

**Sauvegardes** : format **v67** (v59 à la 0.6.4) ; les anciens états ne se rechargent pas.

## Terminal sobre ; la page ROM choisit le modèle (2026-11-13)

Demande de l'auteur : le terminal du GUI était trop bavard, et sa relecture a montré trois défauts.

- **Bandeau puis terminal sobre.** Le GUI commence par « NeoST <version> » puis « GPL-3.0 - (c)
  2026 VERHILLE Arnaud », puis une ligne de résumé (`[NeoST] STE | 1 MB | tos162uk.img (TOS 1.62,
  50 Hz)`, `gui/MachineSummary.hpp`), une ligne par disquette (`[disk] A: <nom>`) ou Apply, et les
  vrais avertissements. Le détail (rappels de callback audio, version GLSL, reprogrammations de
  l'USART du MFP, décompression .msa, bascules borne/bureau, chemins complets) passe derrière
  `--verbose` / `NEOST_VERBOSE=1` : un seul interrupteur, `util/Log.hpp`, ACTIF par défaut pour que
  le headless, le web et Android ne changent pas (`tools/smoke_package.sh` lit « drive A: » et
  « HDD GEMDOS »). Les décrochages du son ISOLÉS (bascule borne, Apply, chargement) ne sont plus
  signalés ; trois de suite, oui.
- **« Joystick: USB pad auto-detected (port 1) » était faux** : texte figé, affiché manette branchée
  ou non. La ligne nomme désormais chaque manette présente et le port qu'elle pilote
  (`resolveAssign`, mêmes rôles que la boucle), ou dit qu'il n'y en a pas.
- **La page ROM choisit le modèle.** Choisir `tos102uk` avec STE coché faisait rétrograder la
  machine à l'Apply (« TOS 1.02 only runs in ST mode — switching ste -> ST »), seul le terminal le
  disait. `core/TosChoice` gagne l'inverse de `pickTosForMachine` : `pickMachineForTos` garde le
  modèle s'il convient, sinon prend le plus proche (ST ↔ Mega ST, STE ↔ Mega STE, puis l'autre
  famille) ; la page le dit. Sept tables de vérité au selftest (977 OK).
- **« cartridge ejected: » sans nom** : c'était le pilote du disque dur GEMDOS, retiré et réinstallé à
  chaque reconfiguration. Il n'est plus annoncé.
- **Tampon audio : reprise sur coussin complet après une vraie coupure.** Les « ring underrun » de
  la trace tombaient après une bascule borne/bureau ou un Apply (l'émulation s'arrête un instant)
  et s'enchaînaient : la lecture reprenait toujours sur ~20 ms (« ring 1934 » floats), et
  l'asservissement (≤ 0,8 % par trame) mettait ~8 s à regarnir les 85 ms — le moindre à-coup
  recoupait le son. `neost::pacing::refillThreshold` : après ≥ 50 ms à sec, reprise sur le coussin
  complet (l'attente se fond dans la coupure) ; un micro-décrochage garde la reprise courte. Fondus
  de ~2 ms à la coupure et à la reprise (`fadeStereo`) : la coupure franche cliquait. Bureau
  seulement ; Android reprenait déjà sur le coussin complet. Six tests au selftest (983 OK).
- **Logo web** : les barres rouge et bleue montent à un tiers de la hauteur (escalier vers le centre).

## Dongles joystick au bon port ; tir au clavier sur Alt droit (2026-11-13)

- **Dongles joystick : seulement sur le bon port** (décision de l'auteur). Les deux ports joystick
  ont le même connecteur, et chaque clé joystick se proposait et se branchait sur les deux, avec
  « wrong port for this game » sur l'un — alors que le jeu n'en lit qu'un. `PortDevices::fits` ne
  l'accepte plus que sur le port que sonde son logiciel : menus GUI, web et Android, `--plug`
  (refus explicite), `disks/dongles.txt` et `neost.cfg`. Plus rien ne pouvant la brancher
  ailleurs, aucun cas « mauvais port » à débrancher.
- **Joystick au clavier : le tir passe sur Alt droit (Option droite sur Mac).** Le tir n'était
  que sur le Ctrl droit (comme Hatari) ; un MacBook n'en a pas, le tir y était inaccessible
  (signalé par l'auteur). Un tir au Ctrl gauche aurait privé le ST de sa touche Control tant que
  l'émulation tourne : l'auteur a choisi l'Alt droit seul, présent sur tous les claviers.
  `stjoy::kbdBit` et `stjoy::compose`, bureau et web ; les deux Ctrl et l'Alt gauche restent au ST. Alt+Entrée et
  les accords Ctrl+Alt du frontend sont traités avant le détournement. Libellés, README, aide du
  web et `docs/KIOSK.md` suivent.
- **Page web** (captures de l'auteur) : la pastille « or drop a floppy on the screen » passe à la
  ligne au lieu de déborder du cadre Floppies (`.badge.wrap`) ; le cadre Joystick affiche les
  touches (flèches, Alt droit) quand le joystick clavier est actif (`#joyKeysHint`).
  Nouveau logo choisi par l'auteur : une barre jaune inclinée pleine hauteur, deux barres à
  mi-hauteur et deux pieds courts — un clin d'œil au Fuji sans en reprendre la silhouette (SVG
  intégré, `.fuji`).

## Web : Cubase Lite retiré du bundle (2026-11-13)

- Décision de l'auteur : la disquette Cubase Lite se lance sous TOS 1.04 et ne fonctionne pas
  sous EmuTOS, seul TOS du web (`NEOST_WEB_FREE_ONLY`) — le menu du web proposait donc un
  logiciel qui ne démarre pas. Retiré de `NEOST_WEB_DEMOS` (`CMakeLists.txt`) ; le bundle
  embarque EmuTOS, `diskA.st` et les trois démos. Les paquets bureau le gardent
  (`packaging/stage_free_data.sh`), on peut y poser un TOS.

## Reset à chaud : la trame reste sur la grille du bus (2026-11-13)

- **Signalé par l'auteur : Spectrum 512 brouillé « en ST et en STE ».** Capture : l'abeille du
  diaporama (`disks/etalons/spectrum_512_auto_diapo.st`) en traînées horizontales, sous 1040 STE /
  TOS 1.62 UK. En headless, dans le GUI lancé à froid et chez Hatari, la même config rendait l'image
  intacte (0,0 % d'écart, 15 000 trames). Le défaut ne venait que d'un **Apply en cours de route**
  (ST/TOS 1.02 FR → STE/TOS 1.62 UK) : `reconfigure()` + `reset()` sur la machine vivante.
- **Cause.** Après un reset, `Machine::beginFrame_` ré-ancrait la trame sur l'heure brute
  (`frameStart_ = sched.now()`). Le CPU s'aligne sur une grille ABSOLUE de 4 cycles
  (`Cpu68k::alignRamBus`) et la vidéo se date depuis `frameStart_` : le modèle suppose
  `frameStart_ ≡ 0 (mod 4)`, ce que le démarrage à froid garantit (horloge à 0). Un reset à chaud
  tombe en fin de trame, après un dépassement d'une instruction : bascule à la trame 500 ou 1000,
  horloge ≡ 2 (mod 4), image brouillée ; à 999 ou 1001, ≡ 0, intacte. Trouvé par états hybrides
  (sections du save-state échangées entre bascule et démarrage direct : seul l'échange
  en-tête+CPU+ordonnanceur répare).
- **Correctif.** Le ré-ancrage arrondit à la grille de 4 cycles SUIVANTE (au plus 3 cycles plus
  tard, jamais dans le passé). Vaut pour tout reset à chaud : bouton Reset, Apply, borne.
  Bascule à la trame 500 et 1000 : abeille intacte. Garde au palier `fast` :
  `tools/check_frame_grid.py` (12 resets à chaud sous EmuTOS, toutes les trames à 0 mod 4 ; sans le
  correctif, le reset de la trame 46 sort à 2 mod 4). Paliers `fast` et `full` verts.

## Le modèle choisit son TOS (2026-11-13)

- **Signalé par l'auteur : Systematic Error « plante en deux bombes en ST et en STE ».** En ST,
  c'est fidèle : le secteur de boot (« Virus Protector v1.42 ») écrit `$FF8A28` (PC `$00AA6A`),
  un registre du blitter qu'un ST n'a pas — erreur de bus, deux bombes, et Hatari affiche les deux
  mêmes (ST, TOS 1.04). Le « STE » ne l'était pas : `neost.cfg` portait `machine=ste` avec
  `tos102uk`, que `adjustMachineForTos` rétrograde en ST. En vrai STE (TOS 1.62, 1 Mo) la démo
  tourne 5 000 trames sans une erreur de bus.
- **Choisir un modèle choisit aussi son TOS** (page Machine). Si la ROM en attente ne fait pas
  tourner le modèle, `core/TosChoice` prend dans `roms/` le meilleur candidat : même famille
  (TOS Atari ou EmuTOS), même pays lu dans l'en-tête (`os_conf`), à défaut même fréquence, puis le
  TOS d'origine de la machine (1.04/1.02/1.00 ; 1.62/1.06/2.06/2.05 ; 2.06/2.05). Sans candidat,
  la ROM reste et la page le dit. Re-cliquer le modèle coché recale une config déjà enregistrée.
  Sur `roms/` : tos102uk → STE tos162uk, → Mega STE tos206uk ; etos192us → STE etos256us ;
  tos206fr → ST tos104fr. Tables de vérité au palier `fast` (`neost-selftest`).

## Closure : bordures des trames moyennes ; zoom adaptatif d'Enchanted Land (2026-11-13)

Deux défauts signalés par l'auteur juste avant la 0.6.5.

- **Closure : l'image clignotait dans les bandes blanches, juste après la partie SYNC.** Scène de
  l'image du personnage (trames 2603-3130) : elle déborde dans les bordures haute et basse. Mesuré par
  `NEOST_FRAMING_DIAG=1` : 3 trames sur 8 sortaient en 640×200 **sans bordure**, les 5 autres en
  416×276. Cause : `Shifter::beginFrame` verrouille le mode de la trame avant qu'elle ne coure ; une
  trame qui démarre en moyenne ne prenait le chemin bas (bordé, résolution décidée ligne par ligne)
  que si la trame précédente avait écrit une résolution autre que moyenne. Sinon, chemin moyenne,
  qui n'a pas de bordure : le haut et le bas de l'image disparaissaient une trame sur trois, et le
  buffer changeant de géométrie, le zoom adaptatif sautait avec lui. Une trame moyenne prend
  désormais aussi le chemin bas quand la trame précédente a ouvert une bordure
  (`glue_.bordersTrick`, `vOverscan` — sérialisés). Plus aucune trame 640×200 sur les 12 000 premières trames de la démo,
  cadre fixe `top=0 h=276` de 2604 à 3846. [D] Hatari `conv_st.c:150-153`,
  `convert/med640x32.c:19-31` @ f0736b24 : la conversion moyenne parcourt la même fenêtre bordée
  que la basse. Reste [F] : la 1ʳᵉ trame qui ouvre ses bordures en moyenne les perd encore (le
  pronostic porte sur la trame d'avant). Les lignes moyennes du chemin bas gardent la convention du
  pixel pair (buffer à 1 px/cycle).
  Une première tentative, côté cadrage seul (cadre retenu en unités physiques, débordement du
  buffer peint aux frontends), stabilisait le zoom mais pas l'image : abandonnée, la cause était
  dans le rendu.
- **Enchanted Land : bande noire au-dessus de l'image.** Le jeu ouvre la bordure haute pour son
  scrolling (`live=0+229`) mais laisse ses ~30 premières lignes noires ; le cadre les montrait sur
  tous les écrans (capture de l'auteur, « GRAPHIXX BY »). `core/Framing.cpp` ignore désormais une
  bordure haute ou basse **entièrement** noire, la zone active restant le plancher : Enchanted Land
  retombe sur `top=29 h=200 w=320`. Tout ou rien, et pas en plein overscan (bordures latérales
  ouvertes) : rogner ligne à ligne faisait « respirer » le zoom des scènes de Closure qui font
  entrer leur image dans la bordure (trames 4178, 5703). Closure garde ses cadres d'avant.

## Chasse aux P3 ; format d'état v67 (2026-11-12)

- **Closure : plus de trames isolées dans le grand logo.** Signalé par l'auteur : de temps en temps,
  une trame noire ou brouillée pendant le logo X-DISTING (~1 300-2 300), aucune chez Hatari.
  Régression du 2026-10-22 (`2fc53a8`, réveil quantifié du STOP, trouvé par bissection) sur un
  défaut plus ancien du saut d'attente STOP de `Cpu68k::run`, qui posait l'horloge du 68000 sur
  l'échéance du Timer D, souvent impaire : la HBL réveillait le CPU un cycle trop tard, l'IACK
  partait 4 cycles plus loin, et la file de compensation E-clock de la démo tombait à faux
  (écriture `$FF820A` de la ligne 33 hors du cycle 468, qu'Hatari tient sur 513 trames sur 513).
  Le saut avance désormais d'un nombre pair de cycles, une échéance impaire servie au cycle pair
  suivant ([B] M68000UM Rev 8 § 8, [D] `fx68k.sv:177-197 @ 0602ee46`, [D] Hatari
  `gencpu.c:7018 @ f0736b24`) ; `NEOST_STOP_PHASE=0` rend l'ancien saut. Correctif minimal du cœur
  gelé (§ 9), justifié parce qu'il casse un titre. Trames fautives 52 / 96 / 85 → 0 (TOS 1.02 UK /
  EmuTOS / `--fastfdc`). Nouvelle garde `tools/run_closure_intro_guard.py` au palier `full`
  (trames 1 700-2 000 une à une, ~8 s) : l'étalon `closure` ne regardait qu'une image. `nocooper`
  recalé d'une trame (6933 → 6932, référence inchangée). 27 parcours contre Hatari sans écart.

Tous les P3 ouverts (⭘) du `TODO.md` attaqués en lots parallèles ; les ⏸ (matériel, source,
cœur) restent en attente de leur ressource.

- **GEMDOS hôte, Fforce.** `Fforce(std, handle du TOS)` sous redirection hôte n'en défait la
  redirection que si le TOS l'accepte : la cartouche lui relance l'appel, comme pour Pexec ; un
  EIHNDL laisse la sortie dans le fichier ([C] EmuTOS `fshand.c` ixforce @ 5679730f). Banc A/B
  0x130-0x13B (TOS 1.04, 2.06, EmuTOS), total normalisé inchangé à 79 ; état v65 inchangé.
- **GEMDOS hôte, dates des dossiers.** Dcreate date le dossier à l'heure du GEMDOS émulé, et la
  date d'un dossier ne bouge plus quand on crée, détruit ou renomme une entrée dedans, comme sur
  la FAT ([C] EmuTOS `fsdir.c` xmkdir @ 5679730f). `run_gemdos_clock.py` 16/16.
- **Cartouche.** Une lecture courte de l'image est refusée, la cartouche précédente reste ;
  selftest du port générique (tailles, .STC, $FF au-delà de l'image et sur /ROM3 vide).
- **A39.** Bac à sable GEMDOS jugé couche par couche (12 cas ; la mutation du parseur, masquée
  jusqu'ici par la garde terminale, est détectée).
- **Réseau.** Liste blanche de domaines optionnelle pour le NAT et le modem
  (`--net-allow-domains`, `net_allow_domains=`, champ « Allowed domains ») : REFUSED hors liste
  ([B] RFC 1035 § 4.1.1), adresses apprises du DNS, refus journalisés. Test NAT [13] robuste sous
  Winsock : le port « libre » venait d'un écouteur TCP seul, l'UDP pouvait être pris ; il est
  désormais retenu seulement si TCP et UDP l'ont. `NEOST_SLIRP_TRACE` trace le DNS et les SYN/RST
  d'un vrai STinG. Installation de STinG documentée ; correctif du cache DNS porté sur une
  branche POM2 (`nat-dns-cache-from-neost`, non poussée).
- **Documentation.** `HATARI_DIVERGENCES.md` rangé par sous-système (2 855 → 2 093 lignes, une
  entrée par écart, la plus récente fait foi), récits des onze passes déplacés ici à leur date.
  Les 38 rangées « Docs à corriger » et 36 « Prochains travaux » de l'audit de cartographie du
  2026-07-08 recontrôlées une à une (verdicts dans l'archive). Nouveau
  `docs/MAME_DIVERGENCES.md` : 41 écarts contre MAME `ce391499d37d` ; aucun où une source de
  rang supérieur donne tort à NeoST, quatre où MAME a tort ([B] WD177X, Zilog UM0109, MC68901).
- **Station MIDI.** Splitter clavier : chaque source MIDI IN hôte se découpe en zones (plage
  de notes → canal, transposition), après le canal forcé et avant la fusion
  (`src/audio/MidiZones.hpp`, 4ᵉ champ de `midi_in_devices=`, champ GUI, `--midi-in-zones`).
  Homonymes sous ALSA : identifiant stable tiré de l'adresse USB du nom long de la carte
  (`alsa:usb-…/port`), énumération commune `MidiAlsa.hpp` ; le backend ALSA n'était compilé par
  aucun job : la CI l'installe et le vérifie (job GUI). MTC en sortie : code temporel tiré du
  transport du ST (Start/Stop/Continue, SPP, horloge), Quarter et Full Frames 24/25/29,97 DF/30
  ([B] spécification MTC de la MMA), `midi_mtc=`. Unitor et Midex : protocole introuvable, besoin
  écrit ; Windows MIDI Services : port virtuel non retenu.
- **STX.** Un WRITE SECTOR sur une piste réécrite par WRITE TRACK part en bloc NSCT : Hatari
  (`stx.c @ f0736b24`, qui ne place un SECT que sur un secteur d'origine) relit désormais le
  `.wd1772` de NeoST au lieu de le rejeter en entier ; les anciens fichiers se relisent.
- **Lemmings.** Nouveau parcours `lemmings_level1_complete` (Digger, 10 lemmings sur 10 sauvés,
  niveau 2 présenté), 0,0 % contre Hatari aux cinq étapes. `lemmings_first_level` passe au
  décalage 0 : à 545, il ne passait qu'à 0,4 et 0,47 %.
- **Traces de référence.** `tools/make_ref_traces.py` et `tests/traces/ref_traces.json` : traces
  NeoST et Hatari de la même fenêtre pour `trace_diff`, sorties hors dépôt (`build/ref-traces/`).
  Recettes : menu de Lemmings (divergence à l'instruction 10, IRQ clavier datée autrement) et
  Arkanoid II en jeu ; des points de départ d'enquête, pas des défauts établis.
- **Vidéo.** Hardscroll 4 px LO/MED/LO de Paulo Simoes porté selon le modèle du Shifter (phase
  −D px modulo 16, plans tournés, compteur intact) : toutes les lignes concordent au banc fx68k
  + GSTMCU sauf les lignes de bascule ; nouvel étalon `rtl_lomedlo`. STE : `$FF8264/65` écrit en
  plein DE décale aussitôt le reste de la ligne (banc 60/64 contre 21 ; format d'état v66).
  `blankline_stop_ste` et `blankline_node_late_ste` passent de `snapshot` à `rtl` ; le bord de fin
  de STOP_MIDDLE concorde au modèle au pixel, contre les trois pixels de plus d'Hatari.
  `GLUE_SWEEP.md` : causes de la DE précoce à 44 et du HSYNC parasite, lues dans le modèle. A/B :
  4 932 captures identiques sur 344 scénarios (57 étalons, 96 disques × ST, STE, Mega STE).
- **Son DMA STE.** L'instruction RESET met à 0 le début, la fin écrite et le compteur ; PLAY,
  REPEAT et la fin latchée tiennent ([B] ST-4081 f. 13, 14, 17, `DmaSound::resbReset`). La fin
  de trame (XSINT, Timer A, GPIP7) est datée au fetch du dernier mot, repoussé à la fin de DE
  ([B] f. 20, événement `Scheduler::DMASND`), au lieu du HBL : jusqu'à 136 cycles plus tôt. Mega
  STE inchangé. Étalons inchangés ; E605 STE, dont le lecteur enchaîne sur cette IRQ : WAV
  légèrement différent après 36 s (2 à 6 % d'amplitude). Tenue du dernier échantillon : sources
  relevées ([B] schéma STE C300780-001 f. 5), décision proposée, comportement inchangé.
- **Horloges en option.** `--quartz pal|32042|32216|auto` (headless, `--from-cfg`), `quartz=` dans
  `neost.cfg` et page Machine du GUI : quartz maître de 32,084988 MHz (défaut), 32,0424 ou
  32,215905 MHz ([A] relevés HWTST : 8,010 MHz sur des STF et Mega ST, 8,054 MHz sur un Mega STE
  NTSC) ; `auto` lit la région dans l'en-tête de la ROM ([C] `os_conf`). Le rapport CPU/MFP, SCLK
  vers bus, IKBD, SCC, USB, le YM, la cadence réelle, l'audio et le MIDI hôte (MTC compris)
  suivent le quartz (`neost::pacing::cpuHz()`/`busHzExact()`) ; tout ce qui se compte en cycles
  reste. `--mfp-phase-seed N` : phase de l'horloge des timers MFP tirée d'une graine.
  `run_hwtst_loop.py` retrouve le quartz choisi. Défauts inchangés (A/B arch-hash et audio
  identiques) ; quartz et phase dans l'octet libre de `sessionConfig`. Course TOS 2.06 UK : 3/256
  sous 7 phases, 0/256 sous les deux autres quartz.
- **GUI et frontends.** Explorateur de bitmaps dans le débogueur (1/2/4 plans, palette courante
  ou gris, zoom, « Follow screen » ; décodage dans `core/BitmapView`, lecture sans effet de bord
  par `Bus::peekMapped8`). Pages Dongles du web et d'Android, format `dongles.cfg` partagé
  (`io/DongleTable`) ; APK vérifié sur l'émulateur arm64 API 36 ; `build_apk.sh` ne signale plus
  à tort « libneost.so absent ». A9 : pages du menu borne (`kioskPage*`) et requêtes de la
  Configuration (`consume*Requests`) découpées, déplacements mécaniques. Anneau MIDI saisissable
  dans la page MIDI (`midi_net=`). Banc JSPI sous Firefox 160 (WebDriver BiDi).
- **Puces série.** `$19` de l'IKBD selon la ROM 6301 ([C] désassemblage MiSTery `IKBD.ASM` :
  anti-rebond 4 et 9 ms, dixièmes de 101 ms, compteurs RX/TX/VX, directions opposées ignorées) ;
  liaison ACIA→SCI dans les 8 formats du 6850 au /64 ([B] MC6850 § Word Select), erreur de trame
  et BREAK vus par la ROM ([B] HD6301 p. 155, [C] $FF40 : commande avortée, sortie retenue
  jusqu'à la ligne au repos, reset après ~205 ms de BREAK) ; BREAK reçu par l'USART du MFP en
  bouclage ([B] MC68901 fig. 6-3, § 6.2.3) ; caractère nul de fin de BREAK du SCC ([B] UM0109
  p. 58 et 98). Diagnostic Mega STE 11/11, 27 parcours sans écart. RTC : la fiche ne tranche rien
  de plus.
- **Format d'état v67.** v66 (`Shifter::scrollWrites_`, lot vidéo) et les champs du lot puces série
  (anti-rebond `$19`, réveil SCI, BREAK du MFP) étaient arrivés tous deux en v66 : fusionnés en v67.
  Restes de fusion corrigés : fin de trame DMA, MTC et tics 1 ms de l'IKBD sur l'horloge CPU en
  service (`cpuHzInt()`), pas sur le quartz par défaut.
- **Validation de l'ensemble** (main après les dix lots et Closure) : paliers `fast` et `full` verts, sans
  étape amputée ; `neost-selftest` 958 OK. A/B contre le binaire d'avant la chasse (`8d96452`), 344
  scénarios (57 étalons, 96 disques × ST/TOS 1.04, STE/TOS 1.62, Mega STE/TOS 2.06, une capture toutes les
  250 trames) : exécution CPU identique sur 330 ; elle diverge sur 6 étalons (tous verts) et 8 disques STE
  ou Mega STE, 4 par la fin de trame du son DMA (E605, Systematic Error, Lethal Xcess, Wings of Death) et 4
  par le saut STOP (Enchanted Land, Nitro, DHS Just Musix 2 ×2). Captures identiques partout, sauf
  `closure` (le correctif) et `nocooper` (une trame de décalage, recalée). Intro de Closure en TOS 1.02 UK :
  18 trames sombres isolées sur 1 300-2 400 → 0, comme Hatari.
- **Outils.** `compare_sound.py --mem` passe par `title_cmd.parse_mem` : même taille des deux
  côtés, `--mem 0` ne devient plus « 0m ».

## Restes de la chasse : fiches, horloge GEMDOS, STX, Android ; format d'état v65 (2026-11-12)

- **RTL8019AS selon sa fiche.** [B] Realtek RTL8019AS LS003.8 (2000-08-20), rapatriée par
  `setup_silicon_refs.sh` : identifiants « P »/« p » en page 0, CLDA, page 2 en lecture seule
  (bits « Always 1 »), RCR.AR (trame courte rejetée), page 3 (9346CR, BPAGE, CONFIG0-4, CSNSAV,
  INTR, PWRDN). `--enec-selftest` 28/28 ; STinG, USB4TOS verts.
- **Horloge GEMDOS.** Un fichier créé sur le lecteur hôte prend la date et l'heure que tient le
  GEMDOS de la ROM (deux mots de RAM, routines Tgetdate/Tgettime retrouvées par la table des
  fonctions, sans table par version) : date de la ROM sur un ST sans horloge, « 2054 » de TOS
  2.06 en ST, Tsetdate/Tsettime de l'invité. Nouveau banc hors palier `tools/run_gemdos_clock.py`
  (C: contre A: dans le même run) : 16/16 TOS US, 11/11 autres pays, contre 6/16.
- **STX.** Un WRITE TRACK sur une piste absente de l'image (pistes 80-82, face 1 d'une simple
  face) la crée au lieu de LOST DATA ([B] WD177X-00 p. 1-13, contre [D] Hatari). Persistée en
  blocs `NTRK`/`NSCT` du `.wd1772`, qu'Hatari saute au lieu de rejeter le fichier.
- **`$FF860E` en écriture seule sur Mega STE** ([B] source du TOS, `bios/sparrow/flop.s`, Pratt
  1990) : relu `$FF` au lieu de la valeur écrite (Hatari). Latch U407 alimenté par XRESET (schéma
  Mega STE Rev 2). Diagnostic Mega STE 11/11.
- **`$FF8920`** : source STE en plus du manuel TT, l'addendum développeur STE de mai 1989.
- **RTC figée du headless** : 1er janvier 2026 et non 2006 (l'année compte depuis 1980).
- **Android.** Page ROM (quatre EmuTOS, choix gardé dans `rom.cfg`, la machine suit la ROM) ;
  clavier US et FR et changement de ROM exécutés sur l'émulateur arm64 API 36 ; « REWIND: OFF »
  ne déborde plus. L'APK se construit maintenant sur ce poste (NDK 27, JDK 17).
- **Web, JSPI essayé dans Chrome 157** (`tools/check_web_jspi.mjs`, CDP brut, hors palier) : le
  rattrapage d'une instruction garée s'effondrait sous un rAF lent (`FramePacer::due` abandonnait
  le retard avant de jouer : rAF à 10 Hz → 10 trames/s) ; il vaut maintenant celui de `runDue`,
  4 trames par tour (40 trames/s). Une exception dans une trame arrête la machine sans figer la
  page (reset, ROM ou moniteur la relancent ; un piège wasm reste fatal). Blit 4 096 × 1 000 mots :
  245 trames à 60 Hz, 205 à 50 Hz, 292 en mono 71 Hz, au plus 17,8 ms entre deux rAF ; reset,
  ROM et moniteur en plein blit appliqués sur-le-champ.
- **Format d'état v65.** Registres RTL8019AS.

## Deux chasses aux bugs, neuf lots de correction ; format d'état v64 (2026-11-12)

Douze agents en lecture seule (deux chasses), puis neuf lots en worktrees fusionnés.

- **Vidéo STE.** NOSCROLL suit tout accès LDS à `$FF8264-5`, sans la fenêtre de 40 cycles
  d'Hatari : un octet en `$FF8264` ne touche que le décalage ([B] schéma ST-4081 f. 3 et 10,
  sha256 935c4dd9). Banc fx68k + GSTMCU : 62 913 px d'écart ramenés à la seule ligne
  d'écriture ; A/B de 11 titres STE sur 12 000 trames, 0 image changée ; `scroll_336_late`
  passe en `rtl`. L'instruction RESET remet `$FF820F`, la base vidéo et NOSCROLL ([B] f. 10/12),
  pas le son DMA ([B] f. 13, contre `gstmcu.v:438`). `$FF820A` relit bien le bit de synchro
  externe ([B] f. 10, MiSTery l'omet). Sur ST, plus de wait state en écriture sur `$FF8264/65`.
- **MFP.** Le compteur d'un timer en délai ne se relit plus `$00` ni un cran trop tôt ([B]
  MC68901 § 5.1.1) : arrondi au-dessus sur le reste exact, plafonné au compte de départ.
  `mfp_poll` (snapshot) recalé, 352 px sur 25 lignes (TADR + 1). Premier front d'un timer juste
  au-delà de 130 h émulées (débordement int64).
- **ACIA, IKBD.** Un octet écrit sous master reset maintenu est jeté ([B] MC6850 p. 6, p. 8) ;
  le statut IKBD rattrape le front TX avant d'être lu (le TOS voit TDRE plus tôt : empreintes
  décalées dès le boot, images identiques sur 80 titres sur 82).
- **Son.** `$FF8920` relit 0 et ignore l'écriture ([B] manuel TT p. 26) ; DAC Pro Sound sans
  clic au chargement d'un état ni au branchement.
- **Blitter.** `$FF8A24`/`$FF8A32` relisent l'adresse sur 24 bits ([D] `stBlitter.sv`).
- **Disquette, ACSI.** `.dim` à en-tête non standard monté sans son en-tête ; une image dans un
  seul lecteur, refusé au cœur (headless, serveur, web, `diskb=`) ; WRITE SECTOR/TRACK sans
  disquette → WPRT ([B] WD177X-00 p. 1-9) ; STX/IPF protégées si le fichier hôte l'est ; le
  retour arrière ne réécrit que ce qui diffère (un `.msa` n'est plus ré-encodé sans écriture) ;
  l'image ACSI de chaque cible est vérifiée dans l'en-tête d'état. Fuzzer : `.wd1772` et FDC.
- **GEMDOS hôte.** Un programme tué par Ctrl-C (xterm interne) ne lègue plus dossier, Fforce ni
  fichiers ouverts au suivant ; un dossier courant détruit ne bloque plus la sauvegarde ;
  Frename garde les attributs, y compris d'un fichier ouvert ; collisions de casse 8.3 ;
  Fforce vers un handle fermé → EIHNDL ; `--gemdos-ro` (`gemdos_ro=1`) ; fichiers créés datés
  par l'horloge émulée, Fwrite ne change plus la date : deux runs identiques donnent le même
  état. Banc A/B : 79 écarts, inchangé.
- **EtherNEC/NE2000.** Un accès mot n'est qu'un cycle `/ROM` (la trame partait deux fois) ;
  TSR, RSR et CNTR0-2 lisibles, pages 2 et 3 isolées, STP bloque RX et TX, filtres AB/AM/PRO/MON
  ([B] DP8390D § 10). NAT : cache DNS positif à 60 s, vidé au reset de la carte. Modem : `+++`
  avec temps de garde. Clé cartouche et adaptateurs de port d'un autre état refusés.
- **Machines.** Adresse de la ROM lue dans son en-tête (`os_base`) : TOS 1.06 US de 192 Ko ne
  s'arrête plus au reset. TOS 3.0x, 4.x et 2.07 refusés (« TT/Falcon TOS not supported »).
  Cartouches `.STC`. Densité FDC remise à DD au reset à froid [F].
- **GUI, configuration.** 12 tables clavier par pays (ES, IT, SE/FI, CH, NO, DK, NL, CZ portés,
  [D] Hatari `keymap.c`) ; une disquette passée en argument monte en A au lieu de devenir la ROM,
  `rom=` retenu seulement après un chargement réussi ; `NEOST_GEMDOS_DIR`/`NEOST_ACSI_IMG` plus
  persistés ; espaces de fin des chemins gardés, sauts de ligne refusés ; dossier GEMDOS disparu
  démonté proprement ; le save state dit son motif partout. Android : clavier physique relayé.
- **Headless, serveur.** Options strictes (code 2), `--until-pc` à l'instruction, médias et
  sorties en échec → code 1, `--server` refuse ce qu'il ignorait ; `save`/`load` pendant un blit
  HOG garé disent leur motif, `load` abandonne l'instruction garée. Web JSPI : rattrapage de
  4 trames par tour, `parked_` remis sur exception.
- **Outils, CI.** `trace_diff`, `compare_titles`, `run_hatari_suite`, `compare_screenshot`,
  `title_cmd` sans faux vert ; 17 empreintes de rejeux recalculées (`--shot-every`), Lemmings
  545 → 544 ; `hdiutil` repris trois fois ; PGO Pi sur 13 charges publiques ; smoke : l'invité lit
  et écrit vraiment C: ; job `release-watch` et étape 6 de `docs/RELEASE.md`.
- **Format d'état v64.** Empreintes ACSI, NE2000 TSR/RSR/CNTR, GEMDOS `ProcPaths::ran`, Shifter
  `noscroll_`.

## Headless : disquette A montée d'office, smoke des paquets (2026-11-12)

- **Headless.** Sans `--disk`, `disks/diskA.st` est de nouveau montée d'office (décision
  d'auteur, retour sur celle de la veille) : lecteur vide, EmuTOS attend le délai de la
  disquette absente et n'atteint le bureau que vers la trame ~900 au lieu de ~400. Absente du
  répertoire courant, le lecteur reste vide sans échec ; `--no-disk` le laisse vide. Ses
  écritures restent en RAM (`Fdc::setDiskHostWriteBack`, par disquette, gardé par le retour
  arrière) : le fichier suivi par git n'est plus modifiable par un run. `title_cmd` passe
  `--no-disk` avec `--gemdos`, comme Hatari qui tourne lecteur vide.
- **Smoke des paquets.** Le boot à 500 trames capturait un écran encore effacé depuis le
  lecteur vide : le workflow « Artefacts (release) » était rouge sur tous les paquets de
  bureau depuis `f54bb5e`, sans consommateur hors tag.

## Blit HOG long sur le web et Android (2026-11-12)

- **Android et ASan.** La coroutine de `runFrame` (`core/EmuFiber`) a un troisième dorsal : un
  fil dédié de 16 Mio de pile, en alternance stricte avec l'hôte (un seul des deux tourne, la
  main passe sous verrou deux fois par trame). Bionic n'a pas `makecontext`, et ASan ne suit pas
  une bascule de pile : les deux prennent ce dorsal, ce qui le fait tourner en CI (job ASan,
  `check_hog_park.py`). `-DNEOST_EMUFIBER_THREAD=ON` le force sur un bureau ; le banc hog-park y
  passe en entier, `NEOST_HEADLESS=` pour le lui désigner. Coût mesuré sur 3 000 trames : nul
  seul (2,00 s contre 2,01 s), 3 à 5 % avec 16 instances sur 8 cœurs.
- **Web.** JSPI : la page appelle la trame par un export `WebAssembly.promising`, et
  `EmuFiber::yield` suspend la pile wasm sur un import `WebAssembly.Suspending` ; la trame close
  est livrée avant la suspension (son, image, cadence), la page relance la pile quand la suivante
  est due. Asyncify était exclu : incompatible avec les exceptions wasm, dont Moira a besoin. La
  trame est pilotée par une boucle `requestAnimationFrame` en JS pur : une frame wasm sous
  l'export remettrait en sortie le pointeur de la pile « ombre » d'Emscripten au-dessus de la
  pile suspendue, que les appels ré-entrants écraseraient. La pile garée ne se déroule pas sur
  demande : reset, ROM, moniteur et montage avec reset reçus pendant le garage attendent le
  déroulement (`Machine::requestParkedAbort`). Sans JSPI ou avec `?fiber=0`, exécution d'un seul
  tenant. Vérifié sous Chrome 157 headless avec un blit de 4 096 × 1 000 mots sur STE :
  245 trames livrées pendant le blit, aucun écart de plus de 17 ms entre deux rAF (483 ms
  avec `?fiber=0`) ; un reset en plein blit l'abandonne, le TOS redémarre et le second blit va
  à son terme. Les noms d'imports et d'exports ne sont plus minifiés
  (`-sDECLARE_ASM_MODULE_EXPORTS=0`).
- **Shell web.** Emscripten 6.0.8 réécrivait l'échappement hexadécimal du caractère nul d'une
  regex du shell (nom de disquette déposée) en un vrai octet NUL : la regex invalide arrêtait
  tout le script de la page construite localement. Classe réécrite sans cet échappement.

## Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)

- **Blitter.** Un blit HOG parti dans une instruction ne fige plus la trame : à la fin de trame
  franchie pendant le blit, la suivante commence à son heure (HBL, Timer B, RENDER, VBL ; [D]
  Hatari `blitter.c:356-375 @ f0736b24`). Avant, sur un blit de 4 trames, 3 VBL étaient perdues
  et une arrivait 91 760 cycles en retard ; après, une VBL par trame, à 0-12 cycles de son
  heure. A/B sur 86 images, STE et Mega STE : identique à l'octet.
- **Blit HOG long.** `runFrame` rend la main à chaque trame : l'instruction est garée sur une
  coroutine (`core/EmuFiber`, ucontext sous Linux et macOS, fibres sous Windows, 16 Mio de pile)
  et reprise à l'appel suivant, sans patch de Moira (une version à deux fils doublait le temps
  sous charge). Pendant ce temps, état, chargement, retour arrière, pas-à-pas et bascule kiosque
  sont refusés avec un motif ; reset, reconfiguration et destruction abandonnent l'instruction
  (`EmuFiber::Abort`, hors `std::exception`, traverse `Moira::execute`). Web, Android et ASan
  gardent l'exécution d'un seul tenant (`NEOST_NO_FIBER=1` la force). `--reset-at N` au headless ;
  `tools/check_hog_park.py` au palier fast. Porte `cpu_swap_gate` : 414/414 sans coroutine ; avec
  elle, les empreintes hors trames garées concordent dans l'ordre avec l'exécution d'un seul
  tenant.
- Lethal Xcess, Just Musix, Stardust, Pirates et la suite Q du diagnostic Mega STE font des blits
  HOG qui franchissent une fin de trame : leurs empreintes par numéro de trame hôte se décalent
  après le premier blit. La référence de `cpu_swap_gate` s'enregistre après ce commit.
- **Moira.** Le gel du cœur est levé par l'auteur (patch permis, resynchronisé ensuite avec
  POM68K) ; ce lot n'en a pas eu besoin.

## Handles GEMDOS hors de la plage du TOS ; format d'état v63 (2026-11-11)

- **GEMDOS hôte.** Les handles hôte passent de 64..127 à 88..127 (40 fichiers ouverts) : TOS
  1.04, 2.06, 3.06 et EmuTOS distribuent les handles 0..80 ([C] EmuTOS `bdos/fs.h` @
  5679730f, `NUMSTD` + `OPNFILES` = 6 + 75). Avec la base d'Hatari, un programme qui ouvre
  beaucoup de fichiers sur A: voyait ses handles 64..80 détournés vers le dossier monté.
- **Cache Mega STE et DMA.** Vérifié, pas de défaut : chaque rafale DMA (disquette, ACSI, banc
  Field Service) vide le cache avant d'écrire, sans instruction CPU entre les deux ([D] Hatari,
  BGACK). Un auto-test le verrouille ; il échoue si le vidage ACSI est retiré.
- **Format d'état v63.** Table des handles hôte à 40 entrées.

## Restes de la chasse aux bugs ; format d'état v62 (2026-11-11)

- **DMA disque/ACSI.** Tout cycle DMA est un cycle RAM ([D] `gstmcu.v:226 @ 4a6db7cc`) : jamais
  la ROM ni la cartouche, et les vecteurs `$0-$7` sont la copie RAM, lue et écrite. Hatari lit le
  plan du CPU et perd l'écriture.
- **WRITE TRACK sur STX** relu comme la puce, avec l'analyse des .ST (`src/io/WrittenTrack`) :
  marques derrière trois `$F5`, CRC relus, fenêtre de 43 octets ([B] WD177X-00 p. 1-9, 1-13,
  1-18) ; les drapeaux STX suivent les défauts. A/B sur 80 images, ST et STE : identique.
- **ACIA (STE).** Un octet impair à `$FFFC01-07` est un cycle de la puce, comme le câble le GST
  MCU (sans UDS/LDS, VPA sur `$FFFC00-$FFFDFF`, [D] `gstmcu.v:175,181`) : l'écriture atteint le
  registre pair (le 68000 recopie l'octet sur D8-D15, [D] fx68k), la lecture a son effet et rend
  `$FF`, l'attente E-clock vaut pour toute la zone. Câblage des MC6850 confirmé par le schéma du
  Sparrow (feuille 2/5). ST et Mega ST inchangés, [F].
- **Clés cartouche.** Gardées au reset à chaud : le port n'a pas de ligne /RESET ([E] brochages
  de 1986 et 1989). La clé Notator s'arme dans le cycle même d'un accès octet impair à `$FA00EB`.
- **Microwire, cas Systematic Error.** La démo (Imagina, 1993) écrit le masque `$FF8924` en plein
  décalage puis attend qu'il relise `$7FF`. Validée sur le fer, elle exclut une puce qui
  prendrait le masque sans arrêter ni relancer le transfert ; ignorer (Hatari, NeoST) et arrêter
  (MiSTery) la font tourner tous deux. Règle d'Hatari gardée en [F] ; auto-test de la séquence
  exacte, recette dans `docs/CASE_STUDIES.md`.
- **GEMDOS hôte, par processus (suite).** Redirections Fforce tenues par processus et recopiées à
  la naissance de l'enfant ; un enfant de Pexec 3 garde le dossier de sa naissance. Fdelete et
  Fcreate rendent EACCDN si un autre processus tient le fichier, sinon il est détruit et son
  Fclose rend EINTRN. Fopen et Fdelete d'un dossier rendent EFILNF, Frename entre lecteurs
  ENSAME, Dsetpath avec un joker EPTHNF (le retrait du masque de juillet, sans preuve, est
  retiré) ; sous EmuTOS, les codes suivent la ROM. Attributs caché, système et archive persistés :
  natifs sous Windows, attribut étendu `user.neost.tosattr` ailleurs, rien sous `--gemdos-ro`.
  Banc A/B : de 113 à 79 écarts, tous propres au montage.
- **Format d'état v62.** Redirections par processus et drapeau « détruit » par handle.
- **CI.** `neost-modem-test` bâti avec `neost-headless` (les jobs NAT et ASan sortaient en
  « Build requis ») ; la charge de référence du banc de débit nomme `disks/diskA.st`, sans quoi
  le boot EmuTOS ralentit de ~20 % et mfp/boot sortait de la tolérance.

## Chantiers de la chasse aux bugs fermés ; format d'état v61 (2026-11-11)

Les items *(proposé)* ouverts par la chasse du même jour, traités en six lots parallèles
puis fusionnés ; deux décisions d'auteur (disquette du headless, pads STE).

- **Plan mémoire.** Toute lecture CPU de `$0-$7` rend la ROM ([D] `gstmcu.v:189-195 @
  4a6db7cc`) : un alias MMU ne la masque plus ; vidéo et son DMA lisent la copie RAM par
  `Bus::ramCycleRead8/16`. Le blitter ne faute sur un accès mot que si ses deux octets fautent :
  un blit vers le MFP lit et écrit l'octet impair ([B] MC68901 § 2.1.3.2, 2.1.3.4). Le bus
  ouvert garde ses trois conventions, marquées [F].
- **Son DMA.** Compteur sur 22 bits, qui boucle par `$000000` sans traverser ROM ni cartouche
  ([D] `sndcnt.v:8-9`). `$FF8921` relu sous `0x83` : [B] manuel matériel du TT,
  « 8920 RW 0000 0000 a000 00bb » (Hatari : `0x8F`, sans source).
- **WD1772.** Un ID sans champ de données (STX, piste .ST réécrite) n'arrête plus Read
  Sector : recherche relancée, RNF au cinquième index, doublon porteur de données lu ([B]
  WD177X-00 p. 1-9 ; Hatari rend RNF aussitôt) ; Write Sector y écrit sa propre marque
  (p. 1-12). WRITE TRACK sur .ST relu comme la puce : marque derrière trois `$F5`, CRC d'ID
  et de données comparés à ce qui est écrit, fenêtre de 43 octets (p. 1-13, 1-18) ; le
  registre de données reçoit chaque octet transféré (p. 1-3). A/B sur 21 images STX et Lethal
  Xcess en jeu : identique au pixel.
- **GEMDOS hôte, par processus.** Lecteur courant lu dans `p_curdrv`, dossier courant rangé
  par basepage (hérité, rendu à Pterm) : un enfant qui fait Dsetpath ou Dsetdrv ne change plus
  rien pour son parent. « X:NOM » part du dossier courant de X ([C] EmuTOS `proc.c` @
  5679730f, et trois TOS exécutés). Fforce défait une redirection, Fdatime survit à un Fwrite,
  attributs caché/système/archive retenus pour la session, alias 8.3 `~N`, Dgetpath en 8.3.
  Pexec 0 sous TOS 1.00/1.02 ne fuit plus ~9 Ko par lancement. Banc A/B versé dans
  `tools/run_gemdos_ab.py` : 209 → 86 écarts masqués.
- **Format d'état v61.** Table des processus et des attributs GEMDOS, date et écriture par
  handle, alias 8.3 par DTA.
- **NE2000.** Le Remote DMA repart de PSTART en atteignant PSTOP ([B] DP8390D § 9.0, p. 15 ;
  fiche épinglée dans `setup_silicon_refs.sh`). `nicReset()` vide le NAT à la mise sous
  tension de la carte, pas au port reset du DP8390.
- **NAT.** `extern/pom2nat` devient `extern/nat` : le NAT appartient à NeoST, issu de POM2.
  Correctifs de l'audit repris de POM2 `4625ec82` : alias IPv6 récupérés, DNS IPv6 non
  empoisonné par QR=1, `res_ndestroy` sous macOS, budget DNS commun aux deux proxys, TCP
  inactif fermé après 2 h 04.
- **Modem Hayes.** `ATDT` ne bloque plus le fil d'émulation (résolution et connexion sur un
  fil hôte, issue livrée à la trame) ; tout caractère pendant la numérotation l'abandonne. La
  chute de DTR suit `AT&D0-3` (défaut `&D2`, raccroche) ; le reset du ST, qui remet le port A
  du PSG au repos, raccroche comme sur le fer. Lignes AT à commandes multiples.
- **Anneau MIDI.** Datagrammes v1 (magie, session, séquence), octets d'une trame regroupés ;
  source amont verrouillée, doublons et retards jetés. L'ancien format brut est refusé : les
  deux bouts d'un anneau doivent être à jour.
- **Pads STE.** Au repos par défaut, comme un STE sans joypad (décision d'auteur, [D] Hatari) ;
  `--ste-pads`, `ste_pads=1` ou la page Joystick les branchent sur les joysticks ST.
- **Headless.** Sans `--disk`, le lecteur A reste vide (décision d'auteur) : `disks/diskA.st`
  n'est plus montée d'office depuis le répertoire courant ; le retour arrière et le séquenceur
  MIDI la nomment. `--keys` et `--walk-mouse` tournent avant les sorties de fin de run :
  état, son, sonde et capture décrivent le même instant. `--shot-every` : `P<F>.ppm` est
  l'écran de `--frames F --screenshot` (l'index valait F−1).
- **Harnais.** Un écart d'étalon accepté se tolère par sa zone (`tolerated_zones`,
  `--tolerate`) : `blitter_timer` et `rtl_low_pal` à 0 px hors zone.
- **Blit HOG long.** Pas de correctif : la seule voie exacte (fil-coroutine autour de
  `runFrame`) est une décision d'architecture, au TODO avec un défaut trouvé en chemin — la
  trame suivante n'est pas programmée pendant un blit HOG qui la chevauche.

## Chasse aux bugs en quatre vagues ; format d'état v60 (2026-11-11)

Dix-neuf audits en lecture seule (par dossier, puis transversaux : save-state, sanitizers,
portabilité, fidélité des puces, harnais), chaque lot de correctifs relu par un audit séparé.

- **Mémoire.** Une IPF forgée écrivait ~2³¹ cellules hors du tampon de piste (`gap3`, reste
  calculé en 32 bits) : montage = SIGSEGV. Le rejeu Glue lisait `lines[]` jusqu'à `vdeOff`
  (434 pour 315 entrées) quand `$FF8260=2` est tenu jusqu'en fin de trame.
- **GEMDOS.** Double `fclose` de l'INF d'autostart à chaque `--auto` sous TOS ≥ 1.04. Un lien
  pendant faisait sortir Fcreate du dossier monté ; Fdelete d'un lien supprimait sa cible. Une
  évasion rend maintenant un chemin impossible (composant de 300 caractères) au lieu d'être
  rabattue sur un homonyme de la racine. Banc A/B disquette contre dossier (TOS 1.04, 2.06,
  EmuTOS) : Fdelete, Frename et Fopen en écriture refusent un fichier en lecture seule,
  Dsetpath refuse un fichier, Fseek en mode inconnu rend EINVFN — 82 écarts, puis 70.
- **Disquette.** Un lecteur devenu protégé en cours de commande n'est plus écrit : statut
  WRITE PROTECT ([B] WD177X-00 p. 1-4). `.wd1772` réécrit par tmp + rename.
- **Format d'état v60.** L'en-tête porte le modèle de clé, le périphérique de chaque port et
  l'option FDC rapide : un état pris sous une autre configuration est refusé, avec un motif que
  le GUI affiche. Les drapeaux du débogueur hôte sortent de l'archive (un chargement désarmait
  les watchpoints ; deux sauvegardes du même état différaient selon qu'un point d'arrêt était
  posé, ce qui faussait l'empreinte de `cpu_swap_gate`). `NEOST_V2` et `NEOST_LINELEN` ne sont
  plus restaurés du fichier. Bornes ajoutées sur une douzaine de champs forgeables ; trois
  gardes qui refusaient des états légitimes sont desserrées (ACSI, NE2000, blit long en hog).
- **Retour arrière.** L'en-tête est validé avant de remonter la disquette de l'instantané.
- **Débogueur.** Un point d'arrêt posé après un STOP retombait à chaque événement (1 745 arrêts
  en 2 trames, 3 après) ; un pas-à-pas exécute toujours l'instruction courante.
- **Puces.** ACIA 6850 : rien n'est reçu pendant un master reset tenu ([B] MC6850 p. 7-8, contre
  Hatari). 68881 : un opérande non normalisé devant une transcendante gelait l'émulateur
  (FMOVECR #9 puis FSIN). Son DMA : retard cumulé borné à 5 ms sous le servo du GUI, voies
  gauche et droite non inversées après un passage mono → stéréo.
- **MIDI.** SysEx jusqu'à 64 Kio (la banque de 32 voix d'un DX7, 4 104 octets, était tronquée
  en sortie et perdue en entrée). La « panic » ne passe plus par le parseur du flux invité.
- **GUI.** Même image refusée dans A et B ; profil dont la ROM manque refusé en bloc ; TOS 1.00
  glissé reconnu comme ROM et non monté en ACSI ; modèle réel affiché quand la ROM en impose un
  autre ; pause du débogueur signalée par un bandeau ; `neost.state` et `imgui.ini` à côté de
  `neost.cfg`. Compilé, non exercé dans la fenêtre.
- **Harnais.** `cpu_swap_gate.py`, `run_hatari_suite.py` et trois bancs rendaient un vert sur
  zéro cas ; `check_ppm_nonuniform.py` comptait des octets ; le headless sortait en 0 avec un
  média demandé introuvable. `tests.yml` devient appelable et `publish` en dépend.
- **Windows.** `_FILE_OFFSET_BITS=64` (au-delà de 4 Gio une écriture ACSI visait le mauvais
  secteur) et manifeste `activeCodePage` UTF-8. Compilé en croisé, non lancé.
- **Android et web.** Écrits, vérifiés à la syntaxe seulement.

## Retour arrière sur le web et Android (2026-11-11)

- Web : interrupteur *Rewind* (éteint par défaut, 32 Mo), bouton *Back* et accord Ctrl+Alt+R ;
  exports `neost_set_rewind` et `neost_rewind`. Essayé dans Chrome sans écran, piloté par CDP.
- Android : bascule `REWIND: OFF/ON` (éteinte par défaut, 24 Mo) et action `REWIND` au menu ;
  un refus s'affiche en pied de menu. Vérifié à la syntaxe seulement.
- `union_demo` en 1 Mo : aucune trame Hatari identique, ni dans ±90 ni dans ±300.
- Hygiène FujiNet : les deux mentions restantes (historique des versions de save-state, récit daté) sont assumées.
- `src/net` relu (A39) : sous Windows, un `connect` refusé se signale dans `exceptfds` ; `tcpConnect`
  ne regardait que `writefds` et un `ATD` vers un port fermé attendait 5 s. Compilé avec MinGW, non lancé.
- `nocooper_greetings` ne peut pas raccourcir : chaque partie de la démo a une durée fixe, un appui
  à 5000 ou à 9000 agit à la même trame 9600. L'appui à 24500 ne changeait aucune trame : retiré, 0 px.

## Tous les auto-tests déclarent leur source (2026-11-11)

- Les 14 tests de logique qui ne citaient rien portent leur grade : fiches MC68901 (RE, BREAK, UE),
  MC6850, RP5C15 et Zilog UM0109 quand elles tranchent, MAME ou Hatari épinglés pour ce qu'elles
  taisent. Quatre ne testent qu'un contrat de NeoST (adaptateur NAT, anneau MIDI, chargeur d'état,
  aperçu Android) : `tools/classify_selftests.py` les range sous `[interne]`. Plus aucun test sans échelon.
- Le départ du paquet souris $F8 sur ligne libre cite la ROM 6301 ($F542-$F57F, tampon de sortie par $FD34).
- `Fdc::kMediaChangeVbl` (18 VBL) cite sa source, Hatari `floppy.h:20`, et dit que c'est un choix.
- Couleur pendant BLANK sur ST : l'auteur garde la palette 0 tant qu'aucune mesure ne tranche.

## Le son des titres comparé à Hatari (2026-11-11)

- `tools/compare_sound.py`, hors paliers : même disque dans NeoST et Hatari, enveloppe RMS au meilleur
  décalage. Sur 95 images, 60 s après le boot : ST 21 concordants, 1 écart expliqué (Dynamite Dux),
  71 muets des deux côtés, 2 muets côté Hatari ; STE 24 concordants, 69 muets, 1 de chaque côté.
  Niveau médian NeoST/Hatari : 0,985 et 1,0. `--launch` démarre le plus gros programme de la racine :
  6 et 7 titres de plus, concordants.
- `fuzcd084` s'arrête en double faute dans les deux émulateurs : Hatari se tait, NeoST laisse le YM
  tenir ses registres. Super Sprint, à peine sonore, passe sous le seuil d'un côté ou de l'autre.
- Dynamite Dux : images en phase, mais écritures YM différentes. Le morceau dépend de l'angle de
  disquette tiré au démarrage : NeoST (graines 1, 4) et Hatari (graines 2, 3, 4) jouent la même
  séquence. Pas un défaut ; pour comparer ce titre, il faut un tirage qui tombe du même côté.

## Borne : répétition par direction ; ménage (2026-11-11)

- Menu de la borne : le front de navigation se juge par direction (`gui/NavRepeat.hpp`, testé).
  Appuyer sur haut en tenant gauche attendait la fin de la pause de 400 ms.
- `Ikbd.cpp` portait trois `8021248` en dur, contre la règle de `core/Pacing.hpp` : ils pointent
  sur `kCpuHzInt`, valeur inchangée. Membres morts `srcW_`/`srcH_` retirés de `CrtEffectStack`.
- TODO : « Horloge du WD1772 sur STE » était déjà faite depuis le 2026-11-05 ([B] schéma STe) et
  « Fréquences exactes centralisées » depuis A28 : retirées.

## EWeb dans NeoST (2026-11-11)

- EWeb 1.0 (`EWEBST.PRG`, GPL v2) tourne sur STE 4 Mo sous EmuTOS, en monochrome, sur disque ACSI,
  et affiche une page HTTP servie par l'hôte à travers le NAT, la NE2000 et STinG + `ENEC.STX`.
  Aucun changement de NeoST. La passerelle AERA n'a servi qu'à un essai isolé, sans Docker ;
  HTTPS reste à essayer. Recette au TODO.

## Retour arrière (2026-11-11)

- `core/Rewind` : un état par seconde en mémoire, 128 Mo au plus, les plus anciens évincés. Option
  `rewind=` (éteinte par défaut, case dans la page Machine), Ctrl+Alt+R recule d'un cran et se
  répète tant que l'accord est tenu ; entrée dans le menu.
- Le save-state ne porte pas les disquettes : le FDC donne à chaque lecteur une génération, neuve à
  chaque écriture, montage ou éjection, et l'anneau ne copie un média que s'il a changé. Reculer
  remonte le bon média et **réécrit le fichier hôte à l'instant visé**.
- Limites : aucun instantané pendant une commande sur un STX ; rien avec un disque dur (GEMDOS, ACSI,
  UltraSatan, clé USB) ; une écriture STX ne se franchit pas.
- `neost-headless --rewind-test`, palier fast : écriture, échange et éjection annulés en mémoire et
  sur le fichier, état à l'octet près, partie rejouée identique. Le raccourci lui-même n'a pas été
  essayé en session graphique. Passé sur les 95 images de la collection en ST et en STE, à deux
  instants, STX compris : 380 cas sur 380. Cette passe a montré qu'exclure toute commande FDC privait
  d'instantané les chargeurs qui lisent sans relâche (Epic, Enchanted Land, Super Hang-On, Vroom) :
  `neost --rewind-at N` déclenche la même requête que l'accord : le GUI réel recule, et refuse bien
  quand un disque GEMDOS est monté. Seule une commande sur un STX suspend désormais l'anneau. Le refus de franchir une écriture STX est
  testé au niveau de l'anneau, avec une écriture simulée.

## Relevés HWTST : horloges, son DMA et cache du Mega STE (2026-11-11)

- Source : HWTST de ljbk, fil atari-forum t=24862 (2013-2016), relu par web.archive.org. Le
  programme date la VBL en cycles CPU et chronomètre le CPU contre le quartz du MFP ; chaque
  relevé nomme sa machine.
- **Mega STE, cache** : la boucle d'HWTST va 2,1816 fois plus vite à 16 MHz avec cache (bullis1,
  NTSC ; 2,1814 chez AtariZoll, PAL) et pas plus vite sans cache (0,9999). Dans NeoST, une boucle
  de 22 cycles nominaux, arrondis à 24 sur le bus ST et 11 cycles bus en cache, donne 2,1818 et
  1,0001. Nouveau verdict `hardware` au palier fast : `tools/run_hwtst_loop.py`. La boucle
  d'HWTST n'est pas publiée : la sonde la reconstruit [F], et juge le rapport.
- **Horloges** : STE et Mega STE PAL mesurés à 8,021 MHz, comme `kCpuHz`. Les STF PAL ont deux
  quartz, 32,084988 et 32,0424 MHz (8,02 ou 8,01 MHz), et le Mega STE NTSC tourne à 8,054 MHz :
  item « Horloges NTSC et quartz STF à 32,0424 MHz » au TODO. Rien ne change par défaut.
- **Son DMA** : 50 065-50 068 Hz sur cinq STE et Mega STE, PAL comme NTSC : concorde avec
  `kRate`. Le commentaire qui attribuait la cadence à un quartz de 25,175 MHz est corrigé.
- Doc : la porte de l'échange compte 28 parcours, dont le diagnostic Magic Pockets ; Vroom n'en est
  plus un.

## `compare_titles` : entrées d'Hatari décalables ; essais de parcours (2026-11-11)

- `--hatari-delay N` (et `--hatari-delay-from F`, aussi lus du manifeste des parcours) : retarde
  de N trames les touches, la souris, le joystick et les changements de disquette d'Hatari, quand
  son chargement a pris N trames de plus. NeoST n'est pas touché. N'a pas suffi pour CarVup, dont
  la partie diverge encore : ces jeux tirent leur hasard du minutage fin, pas de la seule trame.
- `rainbow_islands_4mb` : seul parcours en 4 Mo, deux STX et changement de disquette ; accord
  Hatari à 9000 et 13000, partie non jugée. 24 parcours.
- Essais : Rainbow Islands exige 4 Mo (remarque du mainteneur) et y entre en jeu en accord avec
  Hatari ; Super Hang-On, Nitro, Dynamite Dux, Cybernoid II et CarVup divergent en partie.

## Relevés de tiers : bus error sur ST, YM2149, wakestate (2026-11-11)

- Sources relues avec scrapling par web.archive.org (atari-forum est fermé aux outils) et, pour le
  bus, par DOIT_ST. Ce qui est vérifié est cité dans le code ; le reste reste au TODO.
- **Bus error** : le délai de 64 cycles, jusque-là compté sur STE seulement, vaut aussi pour ST et
  Mega ST ([B] « Atari MegaST Bus », 1991 : « The ST will automatically generate this signal if a
  bus cycle does not complete within 64 clock cycles »). Le démarrage glisse sur 25 étalons
  (empreintes), mais tous les étalons pixel restent verts. Mega STE : sans source.
  La sentinelle `ipl` de la cartouche de diagnostic (auto-mesure, sans source) passe de 132 à 138 :
  le bus error d'EmuTOS avant le test décale la phase de la boucle de 60 cycles. Recalée sur 138 ± 2 ;
  la cartouche cassée (`--break ipl`) échoue toujours. Le commit `9038a09` était parti avec ce palier
  rouge : corrigé dans le suivant.
- **YM2149** : N. Pomarède, mesure sur STF (programme calé sur la vidéo, WAV), 9 juin 2017 :
  `per`=0 ≡ 1 pour le bruit et l'enveloppe, bruit deux fois plus lent que le ton, écrire R13 relance
  la forme et une nouvelle phase. NeoST concorde ; trois commentaires passent en [A], et l'item
  « Période d'enveloppe YM à l'écriture de R13 » sort du TODO.
- **Wakestate** : Troed, STFM, 24 avril 2014 : « Cold: WS3 … Warm: WS1 ». Première source du défaut
  WS3, faible (une machine, sans comptage).
- `docs/REFERENCE_LADDER.md` : les relevés bus error d'Hatari nomment bien leurs machines.

## Disquettes de menus nommées (2026-11-11)

- `src/io/CompDisks.cpp` lit le catalogue CompDisks (MIT, 4 515 disquettes) et retrouve une image :
  nom exact sans casse ni extension, sinon même numéro et préfixe compatible (`fuzcd077.msa` →
  « Fuzion Disk 77 »), rien en cas d'ambiguïté. Lecteur JSON limité à la forme du catalogue.
- Page **Floppy** : l'équipe et le numéro s'affichent à côté du fichier, les jeux en info-bulle.
  **Borne** : la ligne du bas donne le disque et ses jeux sous le curseur.
- Paquets : `data/compdisks/` (catalogue, licence MIT, README) et l'entrée `THIRD-PARTY.txt`.
- `neost-selftest` : 12 contrôles (correspondances, ambiguïté refusée, échappements JSON, catalogue
  réel). Le menu Android ne lit pas encore le catalogue.

## TT et Falcon : fiches épinglées, oracle Hatari au bureau (2026-11-11)

- `tools/setup_silicon_refs.sh` épingle neuf documents : MC68030 (manuel et fiche), DSP56000/56001
  (manuel et fiche), NCR 5380, MC146818A, TT030 Hardware Reference Manual (juin 1990), doc
  développeur Falcon030 (octobre 1992 et janvier 1993, fichiers « original » d'archive.org). Le
  MC68882 et le second MFP du TT reprennent les fiches déjà en place.
- `docs/HATARI_AUTOMATION.md` : Hatari démarre en TT (68030, TT-RAM 16 Mo) et en Falcon (DSP émulé)
  jusqu'au bureau GEM avec EmuTOS 1.4 512 Ko, en headless ; commandes, empreintes et limites. Rien
  dans le code de NeoST.

## Paquets : la disquette STinG + EtherNEC est livrée (2026-11-11)

- `disks/sting_ethernec.st` entre dans les paquets (`packaging/stage_free_data.sh`, listes
  blanches de `release.yml`) : la carte NetUSBee/EtherNEC et le NAT intégré ont enfin leur
  logiciel côté ST. STinG 1.26 n'est **pas** GPL mais freeware (AtariUpToDate ; sources 1.26
  chez th-otto) : décision du mainteneur de l'embarquer, nommé comme tel dans `THIRD-PARTY.txt`.
  `ENEC.STX` v1.15 est GPL-2 (`COPYING.TXT` d'`etherne.zip`, sources dans son `SRC/`). L'item du
  TODO, qui parlait de « pilotes libres GPL », sort.

## Logithèque : Pacemaker, Obsession et Extase rejoués (2026-11-11)

- `pacemaker_ste` : démo Paradox (1 Mo) sur STE/TOS 1.62, quatre scènes distinctes de 6000 à
  12000, Hatari décalé d'exactement 9 trames à chaque capture.
- `obsession_ste` : flipper Obsession, démo v1.1, lancée du bureau TOS 1.62 ; table qui défile en
  mode démonstration, accord Hatari à décalage nul de 8000 à 12000. 26 parcours.
- `extase_st` : écran titre animé d'Extase (Virgin), ST/TOS 1.02, décalage constant de 12 trames.
  27 parcours. James Pond II, Arkanoid II, Simulcra et Metro-Cross restent au bureau ; Killing Game
  Show ouvre une fenêtre ; Dogs of War attend Return ; Gods s'arrête à son titre.
- Essayées sans suite : E605 (écran noir, identique chez Hatari), More or Less Zero (retour au
  bureau après le disque 2), Cernit Trandafir (dossier AUTO seul), Just Musix 2 (disque de données).

## A32 clos : le Shifter en trois classes (2026-11-11)

- **`VideoGlue`** (`Shifter.hpp`, méthodes dans `VideoGlue.cpp`) possède l'état de la machine Glue,
  regroupé en membre `glue_` (écritures freq/res datées, lignes, fenêtre `vdeOn`/`vdeOff`, curseur
  LIVE, grille des débuts de ligne), et ses huit méthodes : `startHBL`, `updateGlueState`,
  `updateGlueRes`, `liveGlueCatchUp`, `updateLiveStartHBL`, `liveLineDisplayed`, `vblankAtLine`,
  `replayGlue`. Ce qu'elle sait de la trame (mode, fréquence, géométrie `VideoGeometry`) est
  recopié par `Shifter::syncGlueFrame` à chaque verrou ; la machine est lue en direct ; le latch
  336 px du STE lui est demandé par un rappel.
- **`VideoCounter`** (ex-`VideoCounterState`) possède le compteur vidéo, ne l'écrit que par ses
  méthodes et lit la Glue par `GlueView`.
- **Le Shifter** garde les registres, la palette, le rendu, la datation des écritures, l'arrêt en
  résolution 3 et les requêtes Timer B que `Machine` lui adresse.
- Prouvé neutre : porte d'échange en accord à l'octet sur les 404 scénarios de la référence
  `8090a2c` (étalons, parcours, collection ST/STE/Mega STE, Mega STE à 16 MHz), auto-test Glue
  176/176, déterminisme, paliers fast. Un défaut de l'extraction (synchronisation posée avant que
  `beginFrame` fixe la fréquence) ne se voyait pas sur les étalons : l'auto-test Glue l'a pris.
- Reste, hors A32 : l'interface de puce vidéo que liront les frontends (`docs/HYPOTHESES_ST.md`).

## A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)

- Deuxième pas : la lecture du compteur (`VideoCounterState::read`) ne voit plus le Shifter que
  par `GlueView`, une interface à valeurs simples (géométrie de trame, fenêtre verticale, octets
  par ligne, rattrapage de la Glue LIVE, scroll). Le Shifter l'implémente ; `Shifter::videoCounter`
  n'est plus qu'une enveloppe. Le masque 22 bits devient `VideoCounterState::kAddrMask`. Porte en
  accord à l'octet sur les 404 scénarios de la référence `8090a2c`.

- `VideoCounterState` (`src/core/Shifter.hpp`) porte ses écritures : `resetAll`, `beginFrame`,
  `latchFrame`, `restart`, `advanceLine`, `applyWrite`, `setStopInc` et un réglage réservé aux
  auto-tests de la Glue. `Shifter`, `VideoCounter.cpp` et `VideoGlue.cpp` ne touchent plus ses
  champs qu'en lecture ; les valeurs qui dépendent de la Glue et du faisceau passent en paramètres.
- Filet posé avant : référence de la porte d'échange sur `8090a2c` (404 scénarios, 145 122
  empreintes), puis accord à l'octet après le changement ; auto-test Glue 176/176, palier fast vert.

## Banc fx68k : bus prêté à un DMA ; restes vidéo requalifiés (2026-11-11)

- `Vfx68k_bench --br T:N` : un maître prend le bus par BR/BG/BGACK. Sur `irq_mulu`, BR → BG en
  2 cycles ; un prêt de 32 cycles retarde le CPU de 32-33 cycles pendant des accès serrés, et de 0
  pendant un MULU. NeoST facture la rafale du DMA disque sans condition : écart relevé, reporté
  au § 9 du TODO (l'arbitrage vit dans l'enveloppe du cœur). L'item « DMA disque sur le bus » sort.
- MFP, restes de la fiche, et WS3 passent en ⏸ source : la fiche dit la règle de lecture de TxDR,
  pas la date du front de DS face à l'horloge de NeoST ; le choix de WS3 attend des relevés.
- « Restes vidéo au cycle » datait de juin : VBL à fin de trame + 64/68, fin de DE distincte du HBL
  et lecture du compteur (RTL, STE) sont faites. Requalifié P3 ; restent ST/Mega ST et Timer C.

## 0.6.4 — un filet avant le nouveau cœur (2026-11-11)

Dernière étape avant la 0.6.5, qui précédera l'intégration du cœur 68000 de POM68K.

**Fidélité** : les timers du MFP démarrent sur leur propre horloge, comme le dit la fiche ;
Lethal Xcess sur STE retrouve sa bordure haute. Le MFP élit ses interruptions par priorité
fixe, fige son compteur à l'arrêt et compte l'impulsion d'un changement d'AER. L'ACIA, le
SCC et le WD1772 suivent leurs fiches sur des points restés à l'écart.

**Souris** : le glisser-déposer passe au jeu ; Chessmaster se joue. Le headless et
`compare_titles` partagent la même grammaire.

**Jeux** : Lethal Xcess, Golden Axe (STE), Rick Dangerous et Pang rejoints aux parcours
joués contre Hatari, 23 en tout. La double faute de TOS 2.06 UK au démarrage, avec ESPACE
précoce, est expliquée : une course réelle de la ROM, sans défaut d'émulation.

**Preuve** : la porte d'échange du cœur rejoue étalons, parcours, collection (ST, STE,
Mega STE) et Mega STE à 16 MHz ; le banc 68000 confronte bus errors et double faute au RTL ;
quatre étalons ne dépendent plus de la phase du démarrage ; la collection et les parcours
passent sous ASan/UBSan sans violation ; toutes les citations de MAME portent leur révision.

**Sauvegardes** : format **v59**, inchangé depuis la 0.6.3.

## Citations MAME épinglées et relues (2026-11-10)

- `tools/setup_silicon_refs.sh` épingle MAME `ce391499d37d` (master du 2026-11-10) : clone
  superficiel sans blobs, réduit aux fichiers que `src/` cite, dans `extern/mame` (gitignoré).
- Chaque mention de MAME sous `src/` (MFP, SCC, RTC, YM, FDC, MMU, IPF, FPU, MT-32) a été
  relue à l'épingle et réécrite `fichier:ligne @ ce391499d37d`. Trois ne tenaient pas telles
  quelles : MAME n'a pas de dialogue CIR (`Fpu.hpp`), arrondit e au plus près dans FMOVECR
  (`Fpu.cpp`), et ne lève aucune interruption sous BREAK de l'USART (`Mfp.cpp`) ; les
  commentaires le disent. L'ACIA n'avait aucune citation MAME. Commentaires seuls.

## Logithèque : Rick Dangerous et Pang joués, lancés du bureau GEM (2026-11-10)

- `rick_dangerous_boulder` : recette de `docs/SERVER.md` § 7 (cracktro, double-clic sur
  `RICKLOAD.TOS` au bureau, intro, niveau 1 par feu pulsé), puis course et rocher. Accord avec
  Hatari à décalage nul pendant la course, empreintes de trois scènes distinctes. 22 parcours
  de compatibilité ; la porte d'échange le rejoue aussi.
- `pang_st` : lancé au bureau par double-clic (lecteur A, puis PANG.PRG), écran des Replicants,
  menu, partie au joystick (score, vie perdue). Accord Hatari à ±2 trames. 23 parcours.

## Fiche du HD6301 rapatriée ; cadence du SCI de l'IKBD mise en question (2026-11-10)

- `tools/setup_silicon_refs.sh` épingle le *HD6301/HD6303 Series Handbook* d'Hitachi (1989,
  bitsavers, sha256 `dbee534e…`), document primaire de l'IKBD.
- Sa table 2-6-1 (p. 153) donne 128 µs par bit à 7812,5 bauds avec un quartz de 4 MHz, soit
  1026,7 cycles du CPU PAL ; NeoST et Hatari comptent 1024, en supposant un CPU à 8 MHz. Le
  quartz de l'IKBD n'étant pas sourcé, rien ne change : question ouverte au TODO § 3.6.

## Étalons sensibles à la phase E-clock : verrouillés sur le compteur vidéo (2026-11-10)

- Mesure : en décalant la trame capturée de −4 à +4, seuls `spec512_bands`, `spec512_view`,
  `blankline_blank_st` et `blankline_blank_ste` ne passaient qu'à une phase du cycle de 5 trames
  (VBL prise depuis STOP, E-clock). Un cœur qui déplace la phase du boot les aurait fait rougir
  sans défaut. Leurs générateurs se verrouillent désormais sur `$FF8209` (scrutation jusqu'à DE,
  puis LSL.W de 6+2n cycles) : chaque trame est identique, dans NeoST comme dans Hatari.
- `spec512_bands`, `spec512_view` : références Hatari reposées, identiques à NeoST dès la
  première image comparée. `blankline_blank_ste` : écriture à la ligne 99, cycle 40, référence
  inchangée. `blankline_blank_st` : cycle 28, le BLANK que l'étalon nomme ; Hatari identique aux
  trames 360, 377, 380 et 391, l'étalon passe de `snapshot` à `hatari` (41 `hatari`, 12
  `snapshot`). Les quatre passent aux neuf décalages. Le résolveur de branches des deux
  générateurs spec512 ignorait `beq.s`, corrigé.

## Porte d'échange : DMA disquette et blit sur ses registres, à 16 MHz (2026-11-10)

- Suite `megaste` de `cpu_swap_gate.py` : 42 scénarios. S'ajoutent les sondes `fdc_read`,
  `fdc_read_stx`, `fdc_write`, `blitter_hog`, `blitter_shared` et `blitter_hog_tas` de
  `timing_extended.py`, à 16 MHz et 16 MHz + cache, et un blit sur ses propres registres
  (demi-teinte `$FF8A00` écrite par le blitter, relue par le CPU puis par le blitter), à 8, 16
  et 16 MHz + cache, HOG et partagé. Toutes atteignent leur label `success` : la vitesse se lit
  dans leur durée (trame 4, 3 puis 2 pour le blitter en HOG).
- Piège noté dans l'outil : sur Mega STE, une sonde qui attend l'IRQ du MFP par STOP ne se
  réveille pas sans `$FF8E0D` (SCU) ; l'injection l'écrit avant la vitesse.

## Déterminisme : refus explicite d'un état d'une autre version, gardé (2026-11-10)

- `tools/run_determinism.py`, passe C : le save-state de la passe B, numéro de format décrémenté,
  doit être refusé avec « unsupported format » et un code non nul. Vert (v58 refusé par v59).
  C'est l'attendu de l'échange du cœur : l'auteur a retenu le refus explicite des anciens états
  (2026-11-11), l'item « Sort des `.state` à l'échange » sort du TODO.

## TOS 2.06 UK, double faute : jugée, course réelle et tirage discret (2026-11-10)

- Même recette, NeoST 3 halts sur 256 graines, Hatari `f0736b24` 0 sur 1 024. Les trois halts
  partagent une seule trajectoire de boot : le second passage exposé (`$E0FB76-$E0FB7E`, deux
  par démarrage) tombe 86 cycles avant une VBL. Les passages ne prennent qu'une trentaine de
  valeurs, alignées sur le Timer C, parce que la phase MFP/CPU est figée au reset. Course
  réelle de la ROM, taux propre au réseau de trajectoires de chaque émulateur : aucun correctif.
  L'item sort des bugs ouverts ; la phase du MFP au reset entre au § 3.2 (P3).

## Sanitizers sur la collection privée et fuzzing prolongé (2026-11-10)

- Build Debug ASan/UBSan (`build-asan`, options du job `sanitizers` de la CI) : les 94 images de
  `disks/st` et `disks/stx` en ST/TOS 1.04 et STE/TOS 1.62, 2000 trames, ESPACE toutes les 400
  trames dès 600 : **188 cas sur 188 sans violation**. La CI ne voit que trois démos : la
  collection est privée, la passe se refait à la main.
- Les 22 parcours de jeu et les 24 sondes Mega STE (suite Q du diagnostic comprise), avec les
  commandes de `cpu_swap_gate.py` : **46 sur 46 sans violation**.
- `neost-fuzz-disk` sous ASan/UBSan, graines 1 à 4, 200 000 itérations chacune : 0 violation
  (le palier `fast` en fait 20 000 sur une graine).

## Porte d'échange élargie : parcours, collection, Mega STE à 16 MHz (2026-11-10)

- `tools/cpu_swap_gate.py` rejoue quatre suites, NeoST contre NeoST, sans Hatari ni Pillow :
  les 56 étalons, les 22 parcours de jeu (même partie que `compare_titles`), chaque image de
  `disks/st` et `disks/stx` en ST/TOS 1.04, STE/TOS 1.62 et Mega STE/TOS 2.06, et 24 sondes
  Mega STE (blitter/IRQ et bus/cache à 8, 16 et 16 MHz + cache, suite Q du diagnostic).
  `--show ID` imprime la commande d'un scénario pour la tracer ; un scénario disparu de la
  référence échoue. Mesuré : 266 scénarios et 101 494 empreintes en 494 s sans le Mega STE,
  accord avec soi-même ; `NEOST_MFP_BATCH=0` fait rougir les 22 parcours, en `machine`
  d'abord. La suite Mega STE : 1 108 empreintes, déterministe.
- `tools/title_cmd.py` : la ligne de commande NeoST d'un titre joué, sortie de
  `compare_titles.py` pour que la porte rejoue la même partie ; `run_game_replay.py` expose
  `compare_argv`. Parcours contre Hatari inchangés (clavier, souris, joystick rejoués).

## Inventaire des hypothèses ST dans le code (2026-11-10)

- `docs/HYPOTHESES_ST.md` : ce qui suppose un ST hors du cœur, relevé à `ee571b2` sans rien
  changer, en six catégories avec `fichier:ligne` et effort. Le plus structurel :
  `stmap::ADDR_MASK` (17 sites) et la frontière RAM de 4 Mo du `Bus`, le bloc RAM unique,
  l'horloge unique à 8 MHz de l'ordonnanceur, le contrat des états d'attente du 68000, 124 tests
  de `MachineType` dans 16 fichiers, le Shifter et la GLUE. Le Falcon reste en 24 bits
  décodés ; le TT impose en plus 32 bits, la TT-RAM et un second MFP. L'item du TODO § 8 sort.

## TODO : l'étalon Troed se clôt sur WSDETECT, l'UE du MFP était déjà corrigé (2026-11-10)

- « ST-STE Hardware Test (Troed) » reste introuvable : deux recherches du 2026-11-10 ne
  trouvent de Troed/SYNC que WSDETECT et synctable. WSDETECT est en place
  (`tools/run_wsdetect.py`) ; l'item « Étalon Troed » sort du TODO, et la mention est
  corrigée dans `docs/TEST_SOFTWARE.md` et `docs/REFERENCE_LADDER.md`.
- « Délai de bus error sur ST, Mega ST et Mega STE » passe en ⏸ source : chzsoft.de n'a que
  le GSTMCU du STE, ni GLUE ni MMU du ST, ni MCU du Mega STE.
- « Fiche contre code, restes de l'audit » (MFP) listait encore l'effacement de UE, corrigé par
  `0ce2471` le 2026-11-04, trois heures après la rédaction de l'item.

## Banc fx68k : bus error et double faute (2026-11-10)

- Les deux pilotes (`tools/fx68k_bench.cpp`, `tools/moira_bare_bench.cpp`) répondent par BERR
  au lieu de DTACK dans `$E00000-$EFFFFF`. Côté Moira, la trame est celle de NeoST
  (`raiseBusError`). Cinq programmes : `berr` (toutes les formes d'accès, An et PC relevés
  après la faute), `double_fault`, `double_fault_trap`, `double_fault_addr`,
  `double_fault_vec`. Banc : 34 variantes sur 48 en accord ; les 43 anciennes inchangées.
- L'autovecteur reste hors de ce banc : sa synchronisation E-clock est dans l'enveloppe NeoST,
  et le chemin complet est déjà jugé dans la machine par le banc CPU + GSTMCU. L'item « Banc
  fx68k, étendre » sort du TODO.
- Écarts consignés, aucun porté (cœur gelé, `TODO.md` § 9). fx68k et Hatari @ `f0736b24`
  s'accordent contre Moira sur quatre points : pile impaire au TRAP (erreur d'adresse puis
  arrêt, [B] M68000UM § 6.3.9), An mis à jour par `(An)+`/`-(An)` fautifs, PC empilé de 2
  plus loin, PC proche du JMP quand son préfetch faute. Avec fx68k seul : 2 cycles de moins à
  l'entrée de l'exception. → `docs/FX68K_BENCH.md` § *Bus error et double faute*

## Doc : le TODO et les docs rangés par rapport à l'échange du cœur (2026-11-10)

- `TODO.md` : trois temps — avant l'échange (§ 1 à 8), l'échange (§ 9, l'intérieur du cœur
  gelé), le TT et le Falcon (§ 10). Nouveau § 1 en cinq lots, nouveau § 2 « Le filet de
  l'échange ». Les questions du 68000, l'amont Moira, A33 et les points chauds du cœur
  passent au § 9. Dans chaque section, le faisable précède les ⏸. Aucun item retiré ; six
  items marqués *(proposé)* attendent la validation de l'auteur. Le lot 0 (ligne de
  base) est la 0.6.3, déjà publiée ; son dossier rejoint `docs/archive/`.
- `docs/IMPLEMENTED.md` : les cinq blocs « Compléments du … » de tête sont fondus dans la
  section de leur puce, date après le titre ; le fourre-tout « Bus error & cartouches de
  diagnostic » (79 entrées) est réparti en Bus, Blitter, Mega ST/STE, FPU, Ports et clés,
  Passes d'audit, le reste rejoignant Audio, MFP, Clavier, Disquette, Vidéo et Frontend.
  Déplacements seuls, contrôlés ligne à ligne.
- `docs/HATARI_MAPPING.md` : les tables « Docs à corriger » et « Prochains travaux » du
  2026-07-08 vont dans `docs/archive/` ; deux candidats encore ouverts entrent au TODO
  (tenue du dernier échantillon DMA, hardscroll 4 px).
- `docs/RELEASE.md` : dossiers 0.6.1 et 0.6.2 archivés. `docs/CYCLE_ACCURACY.md` § 4 : la
  table ne liste plus que l'ouvert et renvoie au TODO par titre.
- `CLAUDE.md` : un rôle par document, cinq docs orphelines ajoutées au hub, règle du gel.

## Doc : TODO, README et CLAUDE réorganisés (2026-11-10)

- `TODO.md` : prochaines actions à jour, état au 2026-11-10, bugs ouverts et campagnes ramenés à
  quelques lignes (le récit reste dans `docs/CASE_STUDIES.md`), nouveau § 8 « Vers le TT et le
  Falcon » (cœur POM68K, puces, suite AERA), EWeb et la passerelle au § 5, menus débloqués par
  CompDisks au § 6.
- `README.md` : « Real hardware is the reference » remplace « Hatari is the reference », selon
  la méthode réelle (fiches et ROM d'abord, Hatari témoin exécuté) ; le NAT passe de la licence
  à l'usage ; TT et Falcon annoncés comme horizon.
- `CLAUDE.md` : table des docs en quatre groupes, cap TT/Falcon, outils hors paliers
  (parcours, comparaison, A/B), médias privés et catalogue CompDisks.

## A/B de la collection après les changements de timing du jour (2026-11-10)

- Binaire de `355b6c0` (début de journée) contre `8efaa9b`, sur les 94 images de `disks/st` et
  `disks/stx` (sous-dossiers compris), en ST/TOS 1.04 et en STE/TOS 1.62, SPACE répété, captures
  aux trames 1000 à 4000 : **185 cas sur 188 identiques à l'octet**, aucun arrêt CPU apparu ni
  disparu. Les trois écarts sont des phases d'animation : Time Bandit (38 px, fumée du titre),
  Fuzion 078 et 084 (5 px, une étoile). Couvre l'arrêt et l'AER du MFP, l'élection par priorité
  fixe, le départ des timers sur leur horloge, l'ACIA et le SCC. Aucune mesure matérielle.

## `compare_titles` : la cause d'un échec n'est plus coupée (2026-11-10)

- Une erreur d'Hatari ou de NeoST était tronquée à ses 300 premiers caractères, c'est-à-dire à la
  ligne de commande : le code de sortie disparaissait. Elle rend désormais le code de sortie ou le
  délai dépassé, et les dernières lignes du journal de l'émulateur concerné.

## A15 clos : glisser-déposer à la souris, Chessmaster joué (2026-11-10)

- Grammaire souris de `--mouse-at` et de `compare_titles.py --mouse` : `l/r/u/d` déplacent avec le
  bouton gauche tenu, mêmes événements des deux côtés (`leftdown`, `mousemove`, `leftup` chez Hatari).
- `chessmaster_st` joue son premier coup : e2-e4 au glisser-déposer, Chessmaster répond e7-e6 ;
  accord Hatari à 5000 et 7000, empreintes NeoST des deux scènes. Un coup joué change 1,04 % de
  l'image, au-dessus du seuil de 0,5 %. Les clics simples ne déplaçaient aucune pièce.

## Logithèque STE : Lethal Xcess et Golden Axe gardés en partie (2026-11-10)

- `lethal_xcess_ste` : en partie, bordure haute ouverte, trames 4000 à 5000 ; garde directe du
  départ des timers MFP (l'ancien binaire s'y écartait de 37 %).
- `golden_axe_ste` : même parcours que sur ST, disque B inséré, début du niveau 1, trames 7000 à
  9000 ; la mêlée (0,97 % à 10000) n'est pas jugée, comme sur ST. L'écart STE du 2026-11-04 ne se
  reproduit plus. 21 parcours de compatibilité au manifeste.

## MFP : départ des timers sur leur horloge, Lethal Xcess STE réparé (2026-11-10)

- Un timer MFP ne démarre plus qu'au front suivant de l'horloge des timers (MC68901 § 5.1.1) : son
  délai varie d'une fraction de cycle MFP selon la phase, comme sur le matériel. Lethal Xcess, qui
  calibre sa bordure haute sur cette gigue, garde son plein écran en partie et concorde avec Hatari
  sans la rustine qu'Hatari lui réserve. Recette : `docs/CASE_STUDIES.md`.
- Étalons : `mfp_poll` et `blitter_hog` passent de `hatari` à `snapshot` (ils sondent ce départ au
  cycle près), `dmasnd_poll` est reposé, `nocooper` capture une trame plus tard à 0 px de sa
  référence Hatari. Échelle : 40 `hatari`, 13 `snapshot`, 3 `rtl`.
- `compare_titles.py --hatari-trace FLAGS` relève une trace Hatari avec les mêmes entrées.
- Palier full vert, 19 parcours de jeu OK.

## A43, SCC : All Sent en synchrone et SDLC (2026-11-10)

- RR1 D0 (All Sent) se lit toujours à 1 en modes synchrone et SDLC (UM0109 RR1 p.180) ;
  en asynchrone, il suit l'émetteur. Divergence volontaire avec Hatari, documentée.
- La note sur WR4 D7-D6 en External Sync est requalifiée : variante de synchronisation,
  pas multiplicateur d'horloge, non modélisée (grade F).
- Le vecteur RR2 d'une condition spéciale sous réception désarmée reste ouvert : le manuel
  ne dit pas sa priorité face aux autres sources.

## A43, ACIA 6850 : TDRE sous master reset, MIDI au reset à chaud (2026-11-10)

- Les deux ACIA lisent TDRE à 0 tant que la puce est tenue en master reset (CR1-0 = 11),
  et à 1 dès la sortie : MC6850 § Interrupt Request p. 6 et § Counter Divide Select Bits.
- L'ACIA MIDI n'est plus effacée par le reset à chaud de la machine : la puce n'a pas de
  broche de reset (Pin Assignment p. 1), comme l'ACIA clavier. Un octet en cours d'émission
  part ; la mise sous tension garde l'état d'Hatari.
- Divergences volontaires avec Hatari, documentées. Tests ajoutés pour les deux ACIA ; les
  attentes qui suivaient Hatari passent à la fiche. Palier full vert, 19 parcours de jeu OK.

## A43, MFP : élection par priorité fixe, Fuzion à l'appui (2026-11-10)

- Le canal MFP élu suit la priorité fixe de la fiche (MC68901 § 3.1), et non plus la
  requête la plus ancienne d'Hatari (`mfp.c:998`, posée pour les Fuzion CD Menus 77,
  78, 84). Le front IRQ reste daté de la plus ancienne requête éligible
  (`Mfp::earliestEligible`).
- Fuzion 77, 78, 84 (disques privés) : aucun plantage sous la priorité fixe, 3 menus ×
  4 graines × 15 000 trames ; à l'image, seule la phase des VU-mètres bouge. Recette :
  `docs/CASE_STUDIES.md` § Fuzion. `mfp_selftest` suit la fiche et vérifie la date du front.
- Palier full vert, 19 parcours de jeu OK.

## A43, MFP : impulsion de comptage au changement d'AER (2026-11-10)

- En event-count, changer le bit de front compte une impulsion quand l'entrée vaut déjà
  le nouveau bit : MC68901 janv. 1984 § 5.1.3 et détecteur XOR du § 4.2.2. Timer A (TAI,
  AER bit 4) et Timer B (DE, AER bit 3). Divergence volontaire avec Hatari, documentée.
- Tests : 5 assertions Timer A ; les 6 attentes Timer B qui suivaient Hatari passent à la
  fiche. Palier full vert, 19 parcours de jeu OK ; la porte d'empreintes montre qu'aucun
  étalon n'exerce ce chemin (état identique à l'octet).

## Porte d'échange du cœur 68000 (2026-11-10)

- `neost-headless --arch-hash-every N` : empreinte indépendante du cœur CPU, l'état
  machine sans la section CPU ni l'en-tête de format, et l'état architectural du 68000
  (`Cpu68k::archState`). Non perturbante : `--state-hash-every` inchangé avec ou sans.
- `tools/cpu_swap_gate.py` : enregistre puis compare ces empreintes sur les 56 étalons
  pixel (8 793 empreintes, ~1 min 30). Éprouvée : accord contre elle-même, écart vu sous
  `NEOST_MFP_BATCH=0` (machine) et `NEOST_IPLDELAY=1` (machine et cpu).
- `docs/CPU_SWAP_GATE.md` : procédure et contrat attendu du Moira de POM68K.
  `run_etalons.py` expose `headless_cmd`, partagée avec la porte. Émulation inchangée.

## Magic Pockets STE et audit WD1772 sans ID (2026-11-10)

- Magic Pockets : parcours droite/tir/saut conservé, trois captures identiques
  à Hatari. Retour à gauche gardé séparément en diagnostic (29,63 % à 9000),
  sensible à une pause de deux trames dans les entrées Hatari après chargement.
  Aucun défaut matériel déduit, aucun changement du cœur ou du média.
- WD1772 : piste réellement sans ID construite par WRITE TRACK de `$4E` ;
  READ/WRITE SECTOR attendent déjà cinq index, posent RNF sans transfert DMA.
  Dix assertions ajoutées sur ces deux commandes, groupe à 178 contrôles verts.
  La face absente d’un `.st` reste une incertitude de représentation (grade F),
  distincte de cette règle de la fiche (grade B). Timings inchangés.

## Parcours souris et arrêt des timers MFP (2026-11-10)

- **Logithèque** : Bubble Ghost quitte le titre et se joue dans la première salle ;
  trois captures concordent exactement avec Hatari. Nouveau parcours distinct
  `lemmings_first_level` : entrée à la souris puis marcheurs dans le premier niveau,
  seuil 0,5 % et fenêtre ±30 conservés. Des empreintes des scènes inspectées gardent
  ces parcours contre un faux succès au menu. Aucun niveau terminé n'est revendiqué.
- **A43, MFP** : la dernière valeur 1 est conservée à l'arrêt des quatre timers,
  conformément à MC68901 janvier 1984 § 5.1.1 et Fig. 5-3. Divergence volontaire
  avec la recharge anticipée d'Hatari, documentée dans `docs/HATARI_DIVERGENCES.md`.
  64 assertions ajoutées ; les contrôles d’arrêt et de reprise échouaient avant correction ; aucune mesure sur le fer.

Validation : palier `fast` final vert (647 tests de logique), 56 étalons pixel
verts et deux parcours souris rejoués. Les autres bancs de la passe `full` sont
verts ; son unique échec pixel (`mfp_poll`, 16 px) venait de l'essai de modification
de lecture, retiré avant ces validations finales. Références et seuils inchangés.

## 0.6.3 — USB du NetUSBee et réseau intégré (2026-11-10)

**NetUSBee USB** : deux ports pour clavier, souris HID ou disque USB sur image,
branchables à chaud depuis Network, les profils et le headless. Les pilotes
USB4TOS 68000 sont vérifiés de bout en bout : lecture/écriture GEMDOS sur disque,
touche reçue par Bconin, paquet souris livré au TOS. Le contrôleur respecte une
cadence USB de 1 ms, les compteurs EOT et l'alignement des transferts Philips.
Les images peuvent être montées en lecture seule. Les limites matérielles
restent explicites dans [`docs/NETUSBEE.md`](docs/NETUSBEE.md).

**Réseau** : le NAT IPv4/IPv6 intégré remplace libslirp et ses dépendances.
STinG/ENEC charge une page HTTP ; DNS, DHCP, TCP/UDP et publications de ports
ont leurs contrôles locaux, dont un build sans sockets.

**Fidélité et jeux** : corrections issues des fiches MFP, SCC, WD1772, ACIA,
YM2149, et des bancs 68000/vidéo. Le démarrage de Vroom Elite sur STE est
corrigé ; les défauts de médias ou les incertitudes relevées sur Vroom et
Switchblade restent documentés, sans promettre une correction du logiciel.

**Issue #44** : Spectrum 512 compare les machines disponibles et recense les
ROM manquantes en SKIP (77). Une régression sur une machine exécutée reste
un échec ; `--write-refs` refuse d'effacer une référence avec une couverture
partielle. Treize cas contrôlent ce verdict sans ROM propriétaire.

**Sauvegardes** : format **v59**, incompatible avec les anciennes sauvegardes.
Les fichiers disque restent externes et ne sont pas rembobinés par un état.
Le numéro **0.6.3** est demandé par le mainteneur malgré les fonctionnalités
ajoutées (exception explicite à la règle MINOR de `docs/RELEASE.md`).

## NetUSBee : périphériques USB et cadence du contrôleur (2026-11-10)

`io/UsbDevice` fournit l'énumération standard, les rapports HID clavier/souris
et le transport BOT/SCSI sur image. `Isp1160` traite les PTD ATL alignés sur
quatre octets, les IN dont seul l'en-tête est écrit, le compteur de transfert
et EOT, les erreurs et les NAK ; le hub racine gère connexion, puissance et
reset. La cadence USB de 1 ms est indépendante de la vidéo. Les entrées passent
par `Machine`, y compris clavier graphique et scripts, et leur relâchement
conserve la destination de l'appui à travers un branchement.

Validation : 39 contrôles au niveau cartouche et banc avec USB4TOS 098f002a
(GEMDOS/Bconin/mousevec). Références Philips/USB, recettes et limites dans
`docs/NETUSBEE.md`. L'ancienne affirmation d'une écriture du CR Ethernet par
le latch USB est corrigée : il s'agit d'une lecture sans modification.

## CI : registre fast et inclusion NE2000 explicite (2026-11-09)

Le premier passage distant du port NAT révèle deux gardes qui n'avaient pas
été exercées par le palier full local : le palier fast exige l'inscription
exacte de chaque étape dans `fast_guards.json`, et le SDK Emscripten courant
ne fournit pas indirectement `std::fill` aux modèles NE2000 et ISP1160. Les cinq contrôles
NAT sont inscrits (sans déclenchement réel inventé), le registre reste valide
avec les étapes réseau désactivées, et `<algorithm>` est inclus directement.
Le même audit couvre les autres appels aux algorithmes standard du cœur
(CPU, YM2149, Shifter et Machine) sans inclusion explicite. Le cœur Moira
inclut aussi `<cstdlib>` pour les appels `std::getenv` de son instrumentation,
y compris ceux des en-têtes d'implémentation ; aucune logique CPU ne change.
Le job WASM fixe désormais Emscripten à la version 7.0.0 utilisée pour cette
validation, plutôt que de suivre une version `latest` changeante.
Les jobs Windows/Winsock, macOS Universal 2, Linux bionic/ARM64 et Android
passent sur le commit du port ; les corrections sont validées séparément
avant le nouveau passage CI.

## NAT intégré : remplacement de libslirp par le réseau de POM2 (2026-11-09)

Le backend réseau de POM2 est importé à `b07f3a0a`, avec ses tests et sa
provenance sous `extern/pom2nat`. `NatBackend` l'adapte à la NE2000 sans
modifier le cœur : IPv4/IPv6, DHCP, DNS asynchrone, TCP/UDP, fragments,
sondes de fenêtre nulle et publications explicites de ports. Le GUI, les
profils et le headless utilisent `nat` ; les anciennes options `--slirp*`
et la clé `slirp=` restent acceptées. Les profils rejouent aussi le mode
restreint, l'accès loopback et la liste de publications. Un port occupé
refuse le backend entier, plutôt que d'appliquer une liste partielle.

La dépendance libslirp/GLib et sa détection sont retirées. Le NAT est livré
avec le réseau hôte des cibles de bureau, désactivé avec `NEOST_WITH_NET=OFF`
et sur Android/WASM. La CI exécute les tests NAT, un build sans sockets,
et les échanges Winsock dans le job Windows ; le packaging autorise désormais
la DLL système `iphlpapi`. Le job NAT évite le miroir Ubuntu Azure qui avait
consommé ses 30 minutes sans atteindre la compilation.

Validation locale macOS : GUI/headless compilés en Release, 645 contrôles de
configuration/logique, tests NAT/résolveur/adaptateur, test NAT ASan/UBSan,
quatre contrôles via la NE2000 et STinG/ENEC résolvant localhost puis recevant
une réponse HTTP locale. Le palier `full` passe, y compris les 56 étalons
pixel disponibles et le boot GUI ; 12 étalons sur ROM propriétaire et neuf
étapes dépendant de médias/RTL absents sont recensés comme non exécutés.
L'adaptateur sans réseau est configuré, compilé et exécuté séparément.
Graphify et son wiki sont rafraîchis par AST local sans API. Les nouveaux
jobs CI et un LAN physique entre ordinateurs restent à exécuter.

## Vroom Elite : intro rayée reproduite dans Hatari et sonde GLUE (2026-11-05)

La trame rayée n'est plus un écart démontré propre à NeoST. Un balayage
d'Hatari sur 1 000 trames sans entrée retrouve 20 fois la même séquence :
basculement 60 Hz à 33:500, retour à 50 Hz à 34:40, compteur avancé de
deux octets, attente du stabilisateur raccourcie de quatre cycles. Les
captures aux VBL 8054/8055/8056 montrent l'intro lisible, rayée, puis lisible.

La sonde `probe_vroom_intro_glue.py`, sans ROM ni données du jeu, rejoue
les écritures dans GSTMCU et NeoST : 160/230 octets en séquence normale,
162/184 en séquence tardive. Les limites du modèle et l'écart connu de
quatre cycles sur la fin DE normale sont conservés. Aucun recalage du
cœur ni modification des médias ; les mesures d'entrée VBL et de fréquence
du défaut sur STE réel restent nécessaires pour une conclusion matérielle.

Validation : sonde GLUE conforme aux observations, diagnostics intro
rayée/rétablie et Game Over à zéro point reproduits. Les bancs et les
56 étalons pixel du palier `full` passent. Le test GUI reste bloqué dans
le sandbox macOS ; interrompu seul, il fait échouer l'orchestrateur. Le
même boot de 400 trames et le contrôle de capture passent hors sandbox.
Contrôles des verdicts de rejeu verts ; Graphify et wiki rafraîchis sans API.

## Vroom Elite : cause des bombes après Game Over (2026-11-05)

Le plantage à zéro point vient des données de scores de l'image Elite.
Le chargeur copie un secteur brut dans le classement ; le jeu saute sa
mise à jour si le score est nul, puis utilise une valeur invalide comme
indice de glyphe et écrit à `$FFC97A`. Hatari avait marqué 60 points dans
le premier témoin, ce qui masquait cette chaîne. Une course accélérant
sans braquer reproduit aussi les deux bombes dans Hatari, sans modifier
le disque ni la RAM du jeu. Les bandes diffèrent entre émulateurs : la
nouvelle garde reste un diagnostic snapshot natif, hors compatibilité.

Le diagnostic, CASE_STUDIES, TEST_SOFTWARE et le suivi des bugs sont
corrigés. Aucun changement du cœur n'est justifié par ce cas ; le défaut
d'intro reste ouvert. Réinitialiser directement le secteur sur une copie
jetable casse aussi le chargement : aucun correctif de média n'est livré,
et l'image originale reste intacte.

## Vroom Elite : intro qualifiée et course couverte sous TOS 2.06 (2026-11-05)

Le parcours STE 1 Mo sous TOS 2.06 UK atteint le menu JOYSTICK/AUTO,
la grille puis la conduite : quatre captures à 0,02–0,18 % d'Hatari,
fenêtre ±40 et seuil 0,5 % conservés. Les entrées souris/joystick sont
décalées de 2224 trames par rapport au parcours 1.62 ; sans ce décalage,
la démonstration automatique pouvait être prise pour une partie.
Un pilotage adapté franchit un tour complet, puis ses commandes figées
reproduisent exactement la capture finale depuis reset, sur 18 001 trames.
Le nouveau snapshot complète celui d'Elite sous 1.62.

L'intro rayée est isolée à la seule trame 8500 parmi 61 captures ; elle
se rétablit dès 8501 sans nouvelle entrée. Les traces localisent des
écritures de bordure avancées de quatre cycles, un retrait droit manqué
et 184 octets consommés par ligne au lieu de 230. Le mécanisme est établi
dans NeoST, sa conformité matérielle reste inconnue. Le cœur est inchangé.

Un défaut distinct est conservé : l'ancien pilotage transposé finit en
Game Over, puis NeoST affiche deux bombes tandis qu'Hatari atteint les
scores. Trois diagnostics snapshot explicites gardent cet échec, la trame
rayée et son rétablissement ; ils ne comptent pas comme compatibilité.
Les médias et les références matérielles/RTL restent inchangés.

Validation : nouveau rejeu comparé, tour snapshot et trois diagnostics
rejoués avec succès. Les bancs du palier `full` passent ; l'orchestrateur
termine en échec sur le GUI bloqué par le sandbox macOS, puis le même boot
de 400 trames et sa capture non uniforme passent hors sandbox. Le contrôle
du comparateur, sauté faute de Pillow dans le Python système, passe dans
l'environnement de test équipé, ainsi que les contrôles des verdicts de
rejeu. Ancres et chiffres de documentation vérifiés ; Graphify et wiki
régénérés localement, sans API.

## Vroom : conserver uniquement l'image Elite dans la ludothèque (2026-11-05)

À la demande du mainteneur, l'image sans suffixe est supprimée de la
ludothèque locale. Sa copie `[reloc fix]` rejoint les artefacts d'audit hors
de `disks/`. Les six scénarios qui en dépendent sont conservés dans
`tests/replays/archive/vroom_retired.json`, hors des suites actives ; leurs
échecs documentés ne sont pas considérés comme corrigés. Les rejeux Elite
restent actifs, dont le parcours natif d'un tour complet.
Validation : suite `full`, boot GUI compris, deux rejeux Elite et un parcours
snapshot Elite passent ; l'empreinte de sa disquette est inchangée.

## Vroom STE : conduite vérifiée et verdicts du banc renforcés (2026-11-05)

Croisement des deux images sous TOS 1.62 et 2.06, STE 1 Mo, huit graines par
combinaison : l'image sans suffixe donne six échecs de chargement sous 1.62
et un halt après l'arrêt audio sous 2.06. Elite atteint les huit menus sous
1.62 ; sous 2.06, cinq menus avec les mêmes entrées, trois après des appuis
supplémentaires. Une capture d'intro rayée reste à qualifier. Les médias et
ROM restent inchangés ; ces essais ne prouvent pas la fidélité matérielle.

Les deux images présentes atteignent une course pilotée, Elite sous TOS 1.62
et l'image sans suffixe sous TOS 2.06. Les parcours longs franchissent un tour
complet, puis continuent à rouler ; leurs 15 401 trames sont rejouées depuis le
reset avec les mêmes captures finales. Deux gardes snapshot séparées des
comparaisons Hatari : `tests/replays/vroom_laps.json`.
L'objectif reste ouvert : cette dernière
plante encore suivant le moment où l'on quitte le titre. Un nouveau cas isolé
montre une IRQ Timer A en attente qui relance la musique après son arrêt, puis
le chargement écrase son gestionnaire encore actif. La fiche Motorola ne permet
pas d'effacer cette IRQ pour faire passer le jeu ; aucune modification du cœur.

Le comparateur rejoue maintenant la souris, avec un déplacement configurable
identique des deux côtés. Des empreintes des scènes inspectées empêchent un
accord entre deux titres ou menus de valider une prétendue course. Le nouveau
parcours Elite passe à 0–0,48 % ; deux diagnostics de l'autre image restent
rouges, seuils conservés. Recettes et limites dans `docs/CASE_STUDIES.md`.
Le comptage des pixels utilise aussi les trois composantes RGB : l'ancien
arrondi en luminance pouvait cacher une petite différence bleue.
Le banc lit désormais les fichiers aux dates exactes : demander 101/201
lisait auparavant deux fois la trame 200, et une image absente pouvait être
remplacée silencieusement par la dernière disponible. Les cinq rejeux Vroom
conservent leurs verdicts. L'audit audio relève 19 changements d'échantillon
avec seulement 72 cycles de dérive sur 2264 trames : l'écart de phase est
principalement présent au démarrage de la musique, pas accumulé par le timer.
La dernière lecture disquette porte déjà 236 036 cycles de décalage ;
l'initialisation audio n'y ajoute que 12 cycles. La variante VBL rejetée
reste bloquée dans l'intro Elite avec le parcours d'entrées complet.

## Audit contradictoire du témoin VBL (2026-11-05)

Confrontation aux schémas ST-4081 et au manuel 68000, puis substitutions
isolées de VSYNC/verrou et variations de reset/E-clock. Un artefact du
harnais est corrigé : l'absence de front de reset explicite créait une VBL
initiale dans la variante asynchrone. Après correction, les variantes donnent
les mêmes PC que le témoin courant. Les captures tronquées, CPU arrêté et
arguments invalides sont désormais refusés par le pilote RTL.

Les trois écarts NeoST restent ouverts ; les scores changent avec la phase
E-clock. Le fonctionnement des jeux sur le matériel reste une contrainte :
la variante qui bloque Vroom est rejetée. Aucun changement du cœur, aucun
étalon réécrit. Neuf cas de refus contrôlés ; banc CPU+GSTMCU vert avec
ses références inchangées. Recettes et limites : `docs/STCPU_BENCH.md`.

## TOS 2.06 : contre-épreuves Timer C et VBL (2026-11-04)

Timer C démarre déjà 88 cycles plus tôt dans NeoST que dans le témoin
expérimental à phases disque et origine VBL alignées. Modifier sa conversion
d'horloge ne résout pas la collision. La nouvelle sonde VBL indépendante du
TOS relève 16/19 PC empilés identiques au modèle CPU + GSTMCU ; le préarmement
hors STOP donne 19/19, mais conserve le halt TOS et bloque Vroom Elite.
Ces variantes restent dans les binaires de diagnostic : aucun correctif
non validé n'est ajouté au cœur. La sonde conserve un verdict rouge explicite.

## TOS 2.06 : résidu avant AUTO localisé (2026-11-04)

Le traceur ajoute `--phase preauto` (trame 340 → entrée AUTO) et un relevé
JSON des points de passage, cycles et registres. Dans le témoin expérimental
à phases disque et origine VBL alignées, l'attente disque expire 64 cycles
plus tard sur le compteur système 200 Hz ; le balayage mémoire ramène l'écart
à 60. Les 832 dernières instructions avant AUTO gardent cet écart constant.
La prochaine mesure porte sur l'armement Timer C et sa chaîne d'interruption.
Cœur inchangé ; collision toujours ouverte, aucune fidélité matérielle déduite
de cet accord partiel entre émulateurs.

Validation : captures reset, preauto et auto exécutées ; les deux fenêtres
existantes reproduisent leurs écarts documentés. Les 31 tests du comparateur
passent. Graphify et wiki régénérés ; aucune suite pixel relancée, cœur inchangé.

## Comparaisons sans patch TOS et lecture des traces Hatari (2026-11-04)

La reprise des traces depuis le reset révèle une lecture périmée du compteur
événementiel Timer B : le front DE échu attendait encore le dispatch de fin
d'instruction. Les accès MFP consomment désormais ce front avant de lire ou
écrire les registres. Les 25 491 instructions du premier délai vidéo TOS 2.06
suivent le même flux qu'Hatari ; les registres et cycles ne sont pas tous égaux.
`trace_tos206_boot.py` rend les captures reset/AUTO reproductibles avec les
configurations, commandes et empreintes. La collision finale de pile reste ouverte.
Les contre-épreuves à phases disque alignées isolent aussi une dérive de l'origine
VBL d'Hatari au milieu d'une instruction ; elle n'est pas portée dans NeoST.
Après neutralisation dans une copie temporaire du témoin, 60 cycles restent à
expliquer avant AUTO. Suite complète et 17 rejeux verts ; la graine 4 reste en échec.

Les rejeux imposent maintenant `--patch-tos off --fast-boot off --fastfdc off`
à Hatari. `audit_tos_patches.py` mesure ses changements ROM et RAM avant
exécution : 21 captures sur sept versions natives ST/STE, sources inchangées.
L'analyse de chaque famille de patch explique comment s'en passer dans
`docs/HATARI_AUTOMATION.md` ; aucun patch n'est ajouté dans NeoST.

Correction issue de cet audit : sélectionner TOS 2.05 avec un profil ST/Mega ST
bascule maintenant vers STE. La ROM originale accède au son DMA dès `$E00096`,
avant l'installation des vecteurs ; l'ancien profil partait en RAM vide et
restait sur un écran uniforme. Le démarrage FR atteint désormais le bureau,
capture identique au lancement STE explicite. Les profils STE/Mega STE sont
conservés. Hatari contourne cette incompatibilité avec ses patchs `TP_ANTI_STE`.

Le lecteur de traces ne compte plus l'aperçu `cpu_regs` d'Hatari comme une
instruction exécutée et associe ces registres au PC suivant. Il ne confond
plus un opérande `D0` avec sa valeur. Quatre contrôles ajoutés, 31 tests du
comparateur et banc temporel verts. Les traces TOS 2.06 concordent sur
1190 instructions avant l'entrée VBL fautive de NeoST : la collision reste
ouverte.

Lemmings : le faux échec pixel du menu est résolu. Les traces au premier
passage en `$4370` donnent les trames 2615/3159, soit 544 de décalage de
chargement. Avec la convention de capture (fin de trame NeoST, VBL Hatari),
l'offset est 545 ; le pas 2 recherchait auparavant la mauvaise parité. Le
rejeu transmet cet offset mesuré, sans changer le seuil 0,5 % ni la fenêtre
±30. Les 16 autres rejeux sont verts sans patch TOS, puis Lemmings a été
rejoué avec succès. Sa couverture reste le menu, aucune partie jouée.

Validation finale : `run_all.py --tier full` entier vert, démarrage GUI inclus ;
cinq captures Lemmings à 0 pixel, 31 tests du comparateur verts, audit des
21 configurations terminé. Empreintes des ROM et disquettes originales
inchangées. La collision rare TOS 2.06 n'est pas déclarée corrigée.

## FDC : cadence DMA et reproduction Switchblade (2026-11-04)

Le vol de bus DMA immobilise le CPU, sans retarder le prochain octet du WD1772.
NeoST conserve les 32 cycles de coût CPU par bloc de 16 octets, mais retire leur
ajout aux échéances FDC : cadence DD de 4096 au lieu de 4128 cycles. Cette
correction suit la fiche WD1772 et diverge volontairement du handler Hatari.
Le précédent alignement sur Hatari ne constituait pas une preuve matérielle.

Deux autres erreurs de domaine temporel sont corrigées : conversion de SCLK
STE/Mega STE vers l’horloge bus, et attente d’index réarmée depuis l’horloge
qui a servi à calculer le temps restant. Tests de cadence avec/sans CPU,
conservation du vol de bus et dispatch d’index en retard ajoutés. Le banc
intégré distingue cadence disque, temps de scrutation CPU et fin de commande ;
les captures de référence Hatari ne sont pas réécrites.

Switchblade, image originale, graine 8 : titre débloqué ; le rejeu permanent
utilise désormais cette graine. TOS 2.06, graine 4 : double faute toujours
reproduite, explicitement laissée ouverte. Aucun patch de ROM, de disquette
ou de RAM invitée n’est ajouté.

Validation : 64 graines Switchblade, 64 titres identiques à Hatari (0 pixel),
rejeu à graine 8 vert ; 641 autotests logiques verts et banc temporel corrigé vert.
Les autres bancs du palier full sont passés ; ses deux échecs de comparaison
(FDC et snapshot audio) ont été corrigés puis leurs sous-suites rejouées. Le GUI,
bloqué par le sandbox macOS, a été validé hors sandbox. Le snapshot audio a
changé de 192 pixels avec la phase de boot : 100 mots cohérents, 29 paliers,
progression 382→384 octets ; les bancs CPU+GSTMCU restent inchangés.
**À ce stade du chantier : 16/17 rejeux verts, Lemmings en échec pixel**, seuil conservé à 0,5 % :
menu atteint des deux côtés, aucun halt, mais 0,75 à 36,39 % d’écart avec la
fenêtre originale. Une recherche diagnostique élargie à ±240 trames ne résout
pas les différences. Résolu ensuite par l'alignement sur l'entrée du menu
(voir « Comparaisons sans patch TOS » ci-dessus), pas par un changement du rendu.
Aucun accord général de compatibilité n’est revendiqué.

## Rejeux : médias intacts et refus des faux verts (2026-11-04)

Le TOS et les disquettes de jeu ne sont pas corrigés ni remplacés pour faire
passer la compatibilité. `compare_titles.py` conserve les journaux et vérifie
les SHA-256 des sources avant/après, ROM, lecteur B et échanges de disquette
compris. Une altération devient une erreur ; les écritures émulées restent
dans les copies de travail.

Un CPU arrêté ou une capture demandée absente invalide désormais un rejeu,
même si les pixels comparés concordent. Les diagnostics d'échecs connus sont
exclus du parcours par défaut et comptés à part avec `--only` ; le bruit Vroom
ne compte plus comme un jeu compatible et son diagnostic a été reproduit sur
l’image originale, désormais utilisée par le rejeu (graines 5/3, 0,0 % à 5200).
Les IDs inconnus et les sorties anormales d'Hatari sont également refusés. Contrôles sans ROM
ajoutés à `run_all.py` ; contre-épreuve avec le halt TOS 2.06 public, bien rejeté.

Validation : 17 parcours de compatibilité, 0 échec, contrôle d'intégrité des
médias actif ; diagnostic Vroom séparé. Palier `full` vert, GUI compris, et
nouveaux contrôles de verdict verts. Cœur inchangé : cette passe corrige le
harnais, pas les collisions rares encore consignées au TODO.

## Vroom : cause de l'écran bruité sous TOS 2.06 (2026-11-04)

Recette retrouvée dans les scripts temporaires : SPACE à partir de 1300, tenu
12 trames, joystick à 1000. Les taux initiaux se reproduisent : 6/12 graines
STE, 4/12 Mega STE sur la copie réparée. La VBL du jeu désélectionne le lecteur
pendant le chargement ; le jeu ignore l'erreur et copie un tampon périmé sur
l'image. Depuis le même état, annuler uniquement l'indicateur d'arrêt automatique
en `$3A` suffit à obtenir le menu normal. Cœur inchangé ; fréquence sur le fer
inconnue. Le mécanisme sort des bugs à expliquer → `docs/CASE_STUDIES.md`.

`compare_titles.py --key-hold` et le champ `key_hold` des rejeux gardent la durée
d'appui des deux côtés et dans le résumé JSON, avec le défaut inchangé de 8.
`vroom_tos206_loader_collision` conserve l'échec connu sur la copie réparée,
graines NeoST 2 / Hatari 3 : bruit identique, 0,0 % à 5200. Ce vert ne désigne
pas une partie réussie. Les deux parcours Vroom TOS 2.06 existants passent avec
leur durée par défaut ; durées nulles ou négatives rejetées.

## TOS 2.06 : collision de pile au démarrage, indépendante de Vroom (2026-11-04)

SPACE aux trames 100 et 300, STE 1 Mo, graine 4 : double faute avant toute
instruction de Vroom, reproduite aussi avec la disquette publique `diskA.st`.
La VBL écrase le contexte GEMDOS dans la basepage avant le passage sur la pile
noyau. Depuis le même état, masquer seulement la fenêtre de changement de pile
fait atteindre le bureau. Preuve ROM de grade C ; fréquence sur le fer inconnue.
Recette et contre-épreuve dans `docs/CASE_STUDIES.md`. Cœur inchangé.

L'ancien écran bruité reste à reproduire avec ses entrées exactes. Les nouveaux
rejeux `vroom_tos206_ste` et `vroom_tos206_megaste` couvrent le menu puis l'entrée
en course sur l'image originale, avec SPACE plus tardif et graines explicites.
Validation : les deux rejeux passent, écart maximal de 0,0 % sur STE et 0,05 %
sur Mega STE aux trois captures. Balayage public : 1 halt sur 64 graines ;
contre-épreuve depuis le même état : halt sans masquage, bureau avec masquage.

## Switchblade : cause de l'écran noir, et graines dans les rejeux (2026-11-04)

La fusion de `nuit/todo` ajoute le PC au journal des fronts INTRQ et conserve
les résultats historiques de ses balayages. La conclusion matérielle reste
ouverte : les fréquences mesurées dans les émulateurs ne sont pas des mesures
sur ST, et la correction ultérieure FDC/DMA débloque la graine 8.


Le chargeur laisse `flock` nul : une VBL du TOS 1.04 UK lit le statut FDC et acquitte
la fin du READ TRACK avant sa boucle d'attente. Depuis le même état sauvegardé,
poser seulement l'octet `$43E` fait passer la graine 8. Le cœur reste inchangé :
l'acquittement suit la fiche WD1772. La fréquence sur machine réelle reste inconnue
→ `docs/CASE_STUDIES.md`.

`compare_titles.py` accepte `--fdc-seed` et `--hatari-seed`, indépendants et consignés
dans son JSON. Les rejeux acceptent les deux champs ; `switchblade_title_st` garde
le parcours jusqu'au titre, sans prétendre couvrir une partie jouée.

Validation : rejeux Switchblade et Vroom Elite verts ; étapes non graphiques du
palier `full` vertes, dont les 56 étalons pixel et les bancs RTL. Le boot GUI est
bloqué par les services macOS dans le sandbox ; relancé hors sandbox, il termine
ses 400 trames et sa capture passe le contrôle. Binaires reconstruits avant verdict.

## Bubble Ghost et Chessmaster, lancés sans passer par le bureau (2026-11-04)

`--auto` les démarre sous TOS 1.04 ou plus, sans modifier les images, et `compare_titles` accepte `--disk-b`. Les deux entrent aux parties rejouées, sans joystick, et concordent à 0,0 % sur ST jusqu'aux écrans vus. Chessmaster plante sous TOS 1.62 chez NeoST comme chez Hatari, à la même instruction.

## RTC : la fiche RP5C15 est rapatriée, le code la suit (2026-11-04)

La fiche Ricoh RP/RF/RJ5C15 entre dans `setup_silicon_refs.sh`, à son empreinte. Relue contre `Rtc.cpp` : registres, masques, ADJ, Timer EN, année bissextile et RESET concordent, sans changement de code. Quatre points qu'elle ne dit pas sont marqués [F].

## `--fdc-seed` : l'angle de la disquette se choisit (2026-11-04)

Le disque réel n'a pas d'angle défini au démarrage, et NeoST n'en tirait qu'un seul. Xenon 2 charge son niveau en 332 à 684 trames selon cette graine, contre 348 à 692 sous Hatari selon la sienne : l'écart relevé venait de deux tirages → `docs/CASE_STUDIES.md`. Sans cette option, rien ne change.

Balayage sur 89 disques, 5 graines, en ST et en STE : seul Vroom change de sort selon la graine. STinG et `ENEC.STX` chargent aussi sous TOS 1.02, 1.04, 1.62 et 2.06.

Vroom reste ouvert : NeoST et Hatari le font planter selon la graine, un vrai STE non, d'après le mainteneur. Le mécanisme lu sous TOS 1.62 est une relocation de 2 octets lue comme 4 → `docs/CASE_STUDIES.md`.

`tools/make_reloc_probe.py` fabrique une disquette qui mesure ce point sur machine réelle, sans le jeu.

L'image `[cr Elite]` révélait un écart propre à NeoST sur STE : son intro plein écran ne rendait plus la main au programme principal. Corrigé : attente E-clock de l'ACIA datée au début du cycle bus, et VBL prise au dispatch hors STOP. SPACE mène au titre, à 0,0 % d'Hatari. Bancs RTL et sondes de timing restent verts → `docs/CASE_STUDIES.md`.

`tools/fix_short_reloc.py` répare une copie en portant la taille du fichier à 2444 octets. Sur cette copie, 24 graines sur 24 passent sous TOS 1.04, 1.06 et 1.62 chez NeoST, contre 7 à 10 avant : la cause de ces échecs est démontrée dans les émulateurs. Le bruit sous TOS 2.06 survit et reste ouvert.

## Pirates : l'écart d'intro est un tirage au hasard (2026-11-04)

Le bruit noté côté Hatari ne se reproduit plus, et le reste de l'écart vient de XBIOS `Random`, semé sur `_hz200`. Le titre sort des bugs ouverts → `docs/CASE_STUDIES.md`. Les bits 3, 7 et 11 de la palette relue sur ST entrent au TODO.

## WD1772 : écriture selon la fiche (2026-11-04)

Le bit 6 retombe au départ d'un Write Sector, [B] p. 1-9. INTRQ 24 µs après le dernier CRC d'un Write Sector, et $F7 pour deux octets avec une seule DRQ en Write Track, [B] WD177X-00 p. 1-12, 1-13, 1-15. Images identiques sur 89 disques joués, sans savoir combien écrivent réellement sur disquette. La sonde `fdc_write` de l'oracle et `neost-stx-test` passent par ces lignes.

## Bancs RTL en CI (2026-11-04)

Nouveau job `rtl` dans `tests.yml` : Verilator 5.054 compilé puis gardé en cache, RTL aux épingles, six bancs. Premier passage vert sur `72ded68`, GCC et Linux, 27 minutes avec la compilation de Verilator : mêmes verdicts que sur macOS, et le job devient bloquant.

## Suite d'Hatari : le port série aussi (2026-11-04)

`run_hatari_suite.py` rejoue `serial/` sur MFP, MIDI et SCC : les 44 octets sortent justes. `--scc-dump` capture le canal B du SCC.

## L'option `NEOST_WITH_IMGUI` est retirée (2026-11-04)

Elle ne compilait plus depuis longtemps, et toute la GUI dépend d'ImGui. Sans ImGui, il reste `neost-headless`.

## Restes de fiches, sur les disques d'abord (2026-11-04)

- **MFP** : UE s'efface après un cycle de TC, [B] MK68901 p. 17, MC68HC901 § 7.3.2, et non après un bit entier.
- **SCC, No Vector** : le vecteur reste figé sur l'IUS jusqu'à Reset IUS, [B] UM010902-0609 p. 44.
- **SCC** : Reset Underrun est sans effet transmetteur coupé, et Send Abort vide le tampon TX et lève Underrun/EOM, [B] UM010902-0609 p. 141-142.
- **WD1772, `$D8`** : la fiche dit que seul `$D0` rend son interruption effaçable. Appliqué à la lettre, Super Hang-On s'écarte de 99 % à la trame 500. Essayé puis retiré, écart marqué `⚠ [B]`.
- **ACIA, octet en vol au master reset** : essayé puis retiré, le SCI du 6301 continue d'émettre et un modèle juste demande un champ d'état de plus. Écart marqué, aucun titre touché.
- A/B sur 89 disques joués : images identiques avec les corrections gardées.

## Passe STX, et A32 : l'état du compteur vidéo en membre (2026-11-04)

- **Passe STX au joystick** : 11 disques contre Hatari, 10 à 0,0 % aux écrans vus. Avec le disque B, Golden Axe, Lethal Xcess, Wings of Death et Rainbow Islands se jouent des deux côtés. Les écarts qui restent sont des parties qui divergent. Golden Axe et Wings of Death rejoignent `run_game_replay.py`.
- **A32** : `VideoCounterState vc_` regroupe les 8 champs du compteur vidéo. Empreintes d'état identiques au binaire d'avant sur 6 cas, démos à bordures et moteur plein écran compris.

## STinG : le GET HTTP réel passe (2026-11-04)

- STinG 1.26 et le vrai `ENEC.STX` résolvent theoldnet.com et reçoivent `HTTP/1.1 200 OK` par `--slirp`, 4 runs sur les 5 du jour. Le premier a échoué en DNS, cause inconnue.

## WSDETECT : un juge de la GLUE qui ne doit rien à Hatari (2026-11-04)

- **`tools/run_wsdetect.py`**, palier `fast` : le détecteur de wakestate de Troed/SYNC, disque CC0, sous EmuTOS. NeoST rend les longueurs que son source annonce : 162, 54, 206, 204 octets en WS1 à WS4, 180 sur STE et Mega STE, 206 sur Mega ST. Aucun relevé de ce disque sur machine réelle n'est au dépôt.
- **`tools/run_sting_boot.py`**, palier `fast` : STinG 1.26 et le vrai `ENEC.STX` chargent et activent le port sur la NE2000, sans réseau. En `--slirp-restricted`, 279 paquets sortent sans perte et la résolution échoue faute de réseau, comme prévu. Le GET HTTP réel n'a pas été rejoué.

## `compare_titles` : deux fausses alarmes en moins (2026-11-04)

- **Eliminator-Nebulus** : ses 69 % venaient du pas de 2 trames de la passe, sur un dégradé qui bouge à chaque trame. Avec un pas de 1, il est à 0,2 % au plus.
- **Moyenne résolution pure** : NeoST sort 640×200, Hatari 832×552 avec bordures. L'outil ne cadrait pas, d'où les 49 % de Killing Game Show et les 14 % de Gods. Notator et Killing Game Show tombent à 0,0 %. Une passe ST complète ne signale plus que des parties qui divergent, Eliminator-Nebulus et Xenon 2.
- **Notator 3.0** atteint son interface, avec et sans clé : cette copie crackée n'en a pas besoin.

## MFP confronté à ses fiches, et parties jouées au joystick (2026-11-04)

- **Le MFP est audité contre MC68901, MC68HC901 et MK68901** : 189 commentaires gradés, 11 désaccords relevés. Quatre sont corrigés :
  - En event-count, I3 et I4 gardent leur interruption. Seule la fiche de 1984 disait le contraire, contre les deux autres, le RTL et Hatari.
  - Le reset garde TADR à TDDR et les compteurs. Il efface SCR, UCR, RSR et arrête l'USART.
  - Une erreur de réception part sur Buffer Full quand son canal est désactivé.
  - Le bit 0 d'UCR se lit à zéro, et SCR masque ses bits inutilisés.
  Le reste est dans le TODO. Aucun étalon ne bouge : aucun logiciel du catalogue n'exerce ces cas, ce sont des preuves de fiche.
- **`compare_titles --joy`** : la même suite de masques joystick des deux côtés. 49 disques sur ST, clavier et joystick jusqu'à la trame 8000, sans plantage propre à NeoST. 40 restent sous 3 % à tous les écrans vus. Les écarts lus sont du jeu qui diverge (Buggy Boy, Xenon 2, Captain Blood, circuits de Super Sprint, cartes de Teenage Queen, messages de Super Hang-On et de Gods), du cadrage de l'outil (Killing Game Show), ou la lecture du tir sur Flood.
- **Étalon `rtl_med_pal`** : moyenne résolution contre le modèle GSTMCU, 0 pixel d'écart sur 640×200.

## Audit des fiches : YM2149, WD1772, ACIA, et empreinte d'état (2026-11-04)

- **Passes tenues au joystick** : 49 disques sur ST, 63 sur STE, 61 sur Mega STE, sans plantage propre à NeoST aux écrans vus. Sur Mega STE, la comparaison est plus bruitée : le TOS 2.06 démarre ~170 trames plus tard que sous Hatari, qui patche sa somme de contrôle.
- **`tools/run_game_replay.py`** : neuf parties jouées contre Hatari, sous 0,5 % à toutes les trames relevées, changements de disquette compris. Sur ST : Buggy Boy, Lemmings, Chase HQ, Flying Shark, Shadow Warrior jusqu'au combat. Sur STE : Stardust en partie, Just Musix 2, Super Sprint. Sur Buggy Boy, la course entière est identique à 0,0 %, accident compris. Hors paliers, à lancer à la main avec un Python qui a Pillow : il faut les disques privés.
- **Quatre puces de plus confrontées à leur fiche** : YM2149, WD1772, MC6850, Z85C30. Leurs écarts sont marqués `⚠ [B]` sur place.
- **SCC** : une lecture du port donnée ne remet plus le pointeur de registre à zéro, [B] UM010902-0609 p. 28 et 30. Hatari le remet. Diagnostic Mega STE et étalons inchangés.
- **WD1772, six points de fiche corrigés** : Restore (DR et sens), Seek Error selon V, STEP sortant en piste 0, $Dx au repos, bit CRC d'un ID faux. Le test : 80 disques joués, images identiques avant et après. Aucun logiciel du catalogue n'en dépend, donc ce sont des preuves de fiche.
- **ACIA, IRQ tenue haute pendant le master reset** : fiche et RTL d'accord, Hatari la laisse lever sous `CR=%x01xxx11`. 80 disques joués, images identiques.
- **ACIA, RDRF après overrun** : la lecture à la lettre de la fiche bloque cinq jeux. Essayée puis retirée, consignée dans `docs/REFERENCE_LADDER.md`.
- **Filtre C10 du STF** : il coupe maintenant à 7,7 et 2,1 kHz, les valeurs du circuit. Les coefficients d'Hatari sont calculés pour 44,1 kHz et appliqués à 250 kHz, soit 43 et 11 kHz. Le STF sonne donc moins clair. Non écouté sur machine réelle.
- Le test `tests/ym_c10_noise_logic.cpp` garde les deux : un ton à 10,4 kHz sort à 36 % de son amplitude sous C10.
- **Bruit du YM à R6 = 0** : égal à R6 = 1, comme Hatari dit l'avoir mesuré. Son code tirait le LFSR 2× trop vite.
- **`--state-hash-every N`** hache l'état complet. `tools/run_determinism.py` vérifie deux passes et une reprise de save-state, au palier `fast`. Il a fait figer l'horloge de l'UltraSatan, seule date hôte restée dans l'état.
- **`tools/classify_selftests.py`** lit l'échelon que chaque test de logique déclare.

## GLUE du STE sur écran entier à 60 Hz (2026-11-04)

- **Le balayage GLUE repasse sur une trame à 60 Hz**, dans une seconde référence. Il trouve un décompte hérité d'Hatari : ses constantes d'octets supposent une ligne de 56 à 376, alors qu'à 60 Hz elle va de 52 à 372. Hatari n'annule que les deux masques posés ensemble ; un aller-retour par 50 Hz en cours de ligne en laisse un seul, et 2 octets d'écart avec le modèle.
- **Le décompte part maintenant des fenêtres sur écran entier à 60 Hz, STE et Mega STE** : 664 écarts de bascule sur 1024 avant, 0 après. 42 écarts restent sur 2560, tous en haute résolution, inscrits. Le Mega STE reprend la correction par analogie, sans modèle propre.
- **Aucun effet sur le logiciel réel** : 40 titres, jeux STE et démos, ROM américaine, 3000 trames, images identiques avant et après. Aucun programme connu n'exerce donc ce chemin, et le banc reste sa seule preuve.

## Banc fx68k : tous les modes d'adressage, et --key dans la passe de jeux (2026-11-04)

- **Banc fx68k** : huit programmes de plus, MOVE, ALU, MOVEM, sauts, RESET, RTR, traps et ligne A/F en utilisateur, sur tous les modes d'adressage. Plus de 6 700 accès, tous en accord une fois corrigé un seul défaut : la lecture en plus de MOVEM en relatif PC annonçait FC données au lieu de programme.
- **`compare_titles --key`** entre dans les jeux : 51 disques sur ST, espace pressé jusqu'à la trame 8000. 45 sous 1 % d'écart avec Hatari. Les autres : animations aléatoires, cadrage de l'outil en moyenne résolution, et deux sans capture Hatari, à revoir.

## Spectrum 512 : le logiciel réel juge le pixel, et contredit le RTL (2026-11-04)

Le format Spectrum 512 documente à quel pixel chaque couleur de la ligne s'applique. Le vrai visualiseur tourne dans NeoST, et chaque pixel est comparé au décodage de l'image, sans émulateur ni RTL en jeu.
- **13 images exactes à 0 pixel** sur 63 680 chacune : 7 sur ST, 6 sur STE. Quatre pixels d'avance sur la palette, comme le modèle, en donneraient de 10 à 1 118 de faux selon l'image.
- **Le modèle a tort sur la palette** : son Shifter change la couleur 4 pixels trop tôt. Question close, code inchangé.
- **Règle ajoutée** à `docs/REFERENCE_LADDER.md` : un écart de date d'écriture contre le RTL ne se porte pas sans démos ou images réelles.

## Le 68000 et le faisceau sur STE : les RTL réunis, et la prise d'interruption (2026-11-04)

Nouveau banc : le même programme sur fx68k + GSTMCU et dans NeoST, qui relève le compteur vidéo en RAM. 48 544 lectures comparées à l'octet.
- **Compteur vidéo et phase de l'E-clock** : 47 999 lectures sur 48 000 identiques dès le premier passage. La relation CPU-faisceau, calée sur Hatari, est confirmée par un modèle du circuit.
- **Prise d'interruption sur STE, corrigée** : la broche HBL ou VBL monte au cycle exact et `POLL_IPL` la voit, au lieu d'un commit au dispatch d'événement. MULU passe de 63 à 256 lectures exactes sur 256, la boucle courte de 216 à 256.
  Le mécanisme existait en essai (`NEOST_PIN_ARM`), écarté en juillet parce qu'il s'écartait d'Hatari.
- **Portée** : STE à 8 MHz. ST et Mega STE gardent le commit d'Hatari, faute de modèle. Écart accepté face à Hatari : première IRQ de `timer_b_event`, 14 cycles. Aucun étalon ne bouge.
- **Le pixel** : une vraie écriture du CPU à chaque date de la ligne, 60 sur 64 identiques à la trame entière. Sur les 4 autres, le modèle réagit à `$FF820A` 3 cycles avant NeoST.
  Avancer de 4 cycles donne 62 sur 64, et casse DHS More or Less Zero et Double Rez Trouble, écrites sur de vrais STE : le logiciel réel prime, la date reste celle d'Hatari. Question ouverte.
- **Compteur du son DMA sur STE** : il suit la FIFO dès la fin de DE, au lieu de bondir au HBL. `dmasnd_poll`, qui figeait l'ancien comportement, est reposé. L'IRQ de fin de trame reste datée au HBL.
- **`$FF820F`** : écriture prise jusqu'à 8 cycles avant la limite d'Hatari, 64 dates sur 64 identiques au pixel. Démos inchangées.
- **Reset STE** : item clos sans code. `$FF8901` et la base vidéo sont effacés par /RESET sur le modèle (`gstmcu.v:401-438`), ce que NeoST faisait déjà ; la note « gardé par PORB » était fausse.
- **Save-state** : version 58.

## La GLUE du STE confrontée au modèle, impulsion par impulsion (2026-11-04)

Nouveau banc : une impulsion 60 Hz ou haute résolution à chaque phase de la ligne, sur le modèle GSTMCU et dans la machine GLUE de NeoST, sans CPU. 1654 sur 1664 concordent,
DE et octets, dont tous les retraits usuels. Les fenêtres de cette machine, port d'Hatari, n'avaient jamais été confrontées à un modèle du circuit.
- **Trois seuils corrigés sur STE** : `Line_Set_Pal` à 58 ; haute résolution posée à 4 sans retrait gauche ; posée dans (40, 48] et retirée à 56 sans `NO_DE`.
- **Écart accepté avec Hatari**, consigné. Aucun étalon ne bouge, démos STE repassées sans changement.
- **Non traité** : 10 impulsions inscrites en référence, dont le DE précoce à 44. Largeurs au-delà de 32 hors verdict. Le ST garde la table d'Hatari, faute de modèle.

## Le bus du STE lu sur la netlist ST-4081 (2026-11-04)

Deux questions P1 restaient alignées sur Hatari, sans source. La netlist et une sonde du modèle GSTMCU les tranchent.
- **Contention vidéo et son sur la RAM** : il n'y en a pas au-delà du créneau de 4 cycles sur STE. `RAMCYC` ne dépend que de `RAMSEL` et `CYCSEL`.
  Mesuré aussi : même latence de DTACK, DE actif ou non, son DMA à 50 kHz ou non. MAME modélise une contention : non retenue.
- **`$FF8920-3F`** attend maintenant le créneau de la RAM sur STE ; **`$FF820A`** ne l'attend plus. Aucun étalon ne bouge.
- **Banc GSTMCU** : branché au palier `full`, avec un contrôle de latence par zone.
- **Non tranché** : l'arbitrage du DMA disque, et le ST et le Mega STE, qui n'ont pas de netlist disponible.

## Banc du blitter contre `stBlitter.sv`, et la netlist ST-4082 (2026-11-04)

Nouveau banc : le blitter de NeoST contre fx68k et `stBlitter.sv` câblés sur un même bus, accès par accès, sur 78 programmes.
Les données écrites concordaient déjà, et le mode HOG au cycle près. Le mode partagé cachait des défauts qu'aucun étalon `hatari` ne pouvait voir.
- **Partage du bus** : fenêtre de comptage de 2 cycles au lieu de 4 ; un accès CPU retenu compte parmi les 64 du CPU ; le crédit de
  cycles recouverts n'absorbe plus cet accès, qui durait 0 cycle. Une boucle d'EXG donne 64 accès par tranche, et non 63.
- **SMUDGE en HOP 0** lit la source, **l'adresse source** avance avec la lecture et se relit juste en plein mot.
- **Sources** : la netlist ST-4082 lue d'abord (compteur cadencé par AS, HOP<1> OU SMUDGE), puis le RTL. La largeur de la fenêtre reste
  sans relevé sur machine.
- **Écart accepté avec Hatari** : 122 px sur `blitter_timer`, et les sondes `blitter_shared_large` et `blitter_shared_ram`.
- **Save-state** : version 57, le champ `fetchSrc_` disparaît.
- **Garde sans Verilator** : `tests/blitter_share_gap_logic.cpp` dans le selftest. Le banc tourne au palier `full`.

## Cernit Trandafir, et le changement de disquette daté (2026-11-04)

DHS Cernit Trandafir n'attendait pas sur le bureau par défaut d'émulation : il exige 2 Mo, et demande son disque 2 vers la trame 3000.
- **`--disk-at N FILE`** (headless) change la disquette du lecteur A à la trame N, comme le menu de la GUI.
- **`--swap TRAME:DISQUE`** (`tools/compare_titles.py`) fait le même geste des deux côtés, par `setopt --disk-a` côté Hatari.
- **Résultat** : disque 2 inséré à la trame 3200, les huit écrans vus jusqu'à la trame 20000 sont à 0,0 % d'écart avec Hatari.

## Étalons de boot : chaque TOS présent, Mega ST compris (2026-11-04)

Huit étalons `boot_tos*` comparent le bureau à l'Hatari épinglé : TOS 1.00, 1.04 et 1.06, Mega ST sous TOS 1.02 et 1.04, TOS 1.62,
2.05 et 2.06. Les huit sont à 0 px. Le manifeste passe à 55 étalons machine, dont 42 `hatari`.
- **TOS 2.06 arrive plus tard au bureau que sous Hatari**, d'environ 170 trames. Ce n'est pas un défaut : Hatari saute le contrôle
  de somme de la ROM par un patch, et les boucles du test mémoire ont les mêmes périodes des deux côtés (`docs/HATARI_DIVERGENCES.md`).
- **TOS 2.05 attend environ 100 s sur un écran blanc** des deux côtés. La première capture, à la trame 780, était uniforme :
  son 0 px ne validait rien, et `--verify-refs` l'a refusée. L'étalon regarde maintenant le bureau, à la trame 5180.
- **Portée** : ces étalons disent que chaque TOS démarre au bureau. Ils ne disent rien des programmes lancés ensuite sur ces machines.

## STE : démos à résolution mêlée, et une passe sur les titres (2026-11-03)

La campagne sur les démos STE livrées par Cursor (`disks/st/demos`) a trouvé de vrais défauts. DHS Double Rez Trouble (STE,
Sommarhack 2025) sortait illisible, et More or Less Zero décalé de 8 px.
- **Compteur vidéo écrit en bordure droite** : gardé en adresse absolue, comme `pVideoRasterDelayed` d'Hatari. L'écart
  relatif ajoutait 8 octets par ligne, car le compteur avance encore jusqu'à la fin de ligne.
- **Trame démarrée en moyenne résolution avec des lignes basses** : décodée entière en 2 plans, sans bordures. Elle passe
  maintenant par le chemin bas, qui décide ligne par ligne comme `Video_StoreResolution`.
- **Lignes left+2 STE** : le décalage de 8 px était compté deux fois, et les lignes moyennes recevaient la calibration
  d'un autre cas (plans mal appariés, texte dédoublé).
- **Fenêtre verticale réelle** pour les écritures de compteur, `$FF820F` et scroll : le test portait sur les 200 lignes
  nominales. DHS Sea of Colour, à 276 lignes, cassait le bas de ses écrans.
- **Blitter vers les registres vidéo** : ses accès ajoutaient l'état d'attente du CPU, soit 688 cycles de retard sur 192 lignes.
  La bordure basse de Sea of Colour était manquée ; ligne 262 cycle 496 maintenant, comme Hatari.
- **Moyenne des lignes en moyenne résolution** : exacte par composante, elle perdait un bit.
- `tools/compare_titles.py` : NeoST contre Hatari sur de vrais disques, captures par le débogueur car l'AVI d'Hatari s'arrête
  au premier changement de résolution. Étalons libres `doublerez_ste` et `doublerez_tall_ste` : 0 px d'Hatari. Le second
  mesure 52 % d'écart sans ces corrections.

## 68000 : STOP et ordre des accès alignés sur fx68k (2026-11-03)

Le banc différentiel a localisé des écarts de Moira que la durée totale des instructions masquait.
- **STOP durait 0 cycle** depuis le 2026-10-22 : retirer le préfetch a retiré ses 4 cycles, et `CYCLES_IP` ne
  compte rien en mode précis. [B] M68000UM § 8.11 : 4(0/0). Une IRQ déjà pendante part maintenant au même cycle que
  fx68k et Hatari : l'écart « Hatari met 12 » du 2026-10-22 était ce défaut.
- Mot bas d'abord sur MOVEM.L -(An), ADD/SUB/ADDI/SUBI/ADDQ/SUBQ.L en mémoire et ADDX/SUBX.L ; préfetch du DBcc expiré
  à l'adresse de branchement ; lecture en plus de MOVEM.L après le dernier mot ; JSR préfetche avant d'empiler ; ordre
  de la trame de groupe 0 ; 2 cycles au reset.
- Nouveau programme `rmw_long` : toutes les écritures longues sur six modes. Banc : 26 variantes sur 35. Palier `full` :
  étalons pixel inchangés, à 0 px de leurs références. Reste la date limite de la broche IPL.

## MFP : modes pulse des timers A/B, d'après la fiche (2026-11-03)

Hatari et NeoST traitaient les contrôles 9-15 comme le mode délai, ce que la fiche contredit.
- [B] MC68901 § 5.1.2 : TAI/TBI autorisent le comptage au niveau de leur bit d'AER. Hors impulsion le
  compteur est figé et TxDR le charge ; les canaux de I4/I3 répondent au front opposé, I3/I4 perdent leur
  interruption mais restent lisibles. Entrer dans le mode ou en sortir peut lever le canal.
- TBI suit le DE réel (source d'ordonnanceur `TBI_EDGE`, armée en mode pulse seulement). `.state` v56.
- 33 contrôles puce nue et des contrôles machine entière pour les trois fréquences. Palier `full` vert. Aucun
  logiciel réel connu ne l'exerce : ce n'est prouvé que contre la fiche.
- Event-count (2026-11-04) : les canaux de I4/I3 répondent aussi à TAI/TBI, [B] § 5.1.3. Aucun des 83 disques du catalogue n'y
  est exposé. TBI n'est suivi que si le canal I3 est activé : les jeux à rasters ne paient rien.

## Banc Moira↔fx68k : le 68000 nu contre le RTL, et le TODO rangé sur le cap (2026-11-03)

**Le cœur 68000 n'avait jamais été confronté à autre chose qu'Hatari et aux totaux de
Musashi.** fx68k était épinglé et cité, jamais simulé.
- `tools/run_fx68k_bench.py` : le même programme sur fx68k (Verilator 5.054, pilote
  `tools/fx68k_bench.cpp`) et sur Moira nu (cible `neost-moira-bare`, Moira tel que NeoST le
  compile), RAM plate et interruptions vectorisées par le banc ; comparaison accès bus par
  accès bus (nature, puis intervalle), IACK daté à part, swaps et accès unilatéraux
  resynchronisés. Dix programmes, 34 variantes (IRQ et STOP balayés sur huit phases, rejoués
  avec le port WinUAE `ipl_fetch`). Verdicts posés dans `tests/reference/fx68k_bench.json`,
  palier `full`, SKIP sans Verilator. → `docs/FX68K_BENCH.md`
- **18 variantes sur 34 concordent** : durées des instructions ordinaires, MUL/DIV, TAS, trace,
  trames d'exception. Neuf écarts de Moira nu localisés, sans ajustement :
  date limite de la broche IPL (+3 cycles), réveil du STOP (+1), STOP avec IRQ pendante (4 cycles
  plus tôt, la décision du 2026-10-22 est rouverte), mot bas écrit d'abord chez fx68k et Hatari,
  préfetch du DBcc expiré, lecture en plus de MOVEM.L, ordre de JSR, trame de l'erreur d'adresse,
  2 cycles manquants au reset. → tableau et témoins dans `docs/FX68K_BENCH.md`.
- **Corrigé le jour même, après un premier push** : une variable locale masquait `skip()` et
  faisait planter le SKIP sans Verilator, donc le palier `full` de la CI ; les `--irq` partaient du
  début du reset, où les cœurs diffèrent de 2 cycles, ce qui inversait la conclusion sur la prise
  d'IPL (annoncé « 22/34, Moira trop tôt à 2 phases sur 8, `NEOST_IPLFETCH` casse le reste »,
  faux) ; plusieurs citations de figures et un renvoi au § 8 du manuel étaient faux, et des
  renvois à yacht.txt jamais vérifiés sont remplacés par le microcode et Hatari. `--ipl-sweep` ajouté,
  microcode épinglé par `setup_silicon_refs.sh`.
- **Passe sur les jeux et démos du disque privé**, NeoST contre l'Hatari épinglé : 70 disques au boot
  (trame 3000), puis 44 titres lancés ou franchis au clavier (trame 5500), images comparées à l'œil.
  Aucun plantage ni écran différent de nature, sauf l'intro de Pirates [cr Delight] (`TODO.md` § 3). Portée :
  intros et titres ; aucune partie jouée, le son non comparé. Moira n'étant pas modifié, cette passe
  fixe l'état de référence, sans juger les écarts du banc.
- Conventions de datation écrites dans les deux pilotes ([B] M68000UM § 5.1 : AS à S2) ;
  `fx68kAlu.sv:313` bute sur un `unique case` avant reset (`--no-assert-case`).
- `check_doc_claims.py` recompte les deux chiffres du banc depuis la référence.

**`TODO.md` réorganisé sur le cap « meilleur émulateur ST/STE/Mega STE »** : quatre axes
(silicium par puce · logithèque · harnais et échelle · livraison), les décisions prises pour
égaler Hatari marquées **aligné Hatari** sous leur puce, les restes de `CYCLE_ACCURACY.md` § 4
qui n'y figuraient pas (restes vidéo au cycle, `dmasnd_poll` resté snapshot, fréquences
exactes), la divergence D1/D2 assumée, la couverture ROM des étalons et la campagne STE
(Obsession, Pacemaker, E605, DHS) inscrites. Les titres de l'ancien fichier ont été comparés
au nouveau ; les § 2 et 3.1 anciens sont dissous sous les puces, le § 3.2 ⏸ aussi.

## Harnais : une échelle des références, et le TODO réorganisé vers le silicium (2026-11-03)

**Le harnais présentait l'accord avec Hatari comme un verdict de vérité.** 32 étalons sur 43
se comparaient à un « oracle » Hatari, 11 à une self-capture, aucun à une mesure.
- `ref_kind` a six échelons (`hardware`, `primary`, `rom`, `rtl`, `hatari`, `snapshot`) ;
  `oracle` devient `hatari`. Une valeur absente ou inconnue est refusée au chargement,
  `--oracle` n'écrase pas un échelon supérieur, et le décompte s'affiche à chaque exécution.
  → `docs/REFERENCE_LADDER.md`
- **Les 8 verdicts `buserror-*` étaient déjà au sommet** : `tests/buserror/results` d'Hatari
  est relevé sur de vraies machines. C'est le seul contact avec le matériel, par un tiers.
- `tools/setup_silicon_refs.sh` épingle fx68k et MiSTery, cités jusque-là sans révision. Les
  citations du TODO ont été vérifiées à l'épingle (`gstshifter.v:264` était en fait `:263-265`).
- **Fiches et schémas ASIC de Christian Zietz rapatriés** dans `extern/datasheets` (gitignoré,
  vérifiés par empreinte). Première lecture : la fiche MC68901 contredit le repli en mode délai
  des modes pulse ; le schéma 4118 invoqué pour le blanking est celui de la Panther.
- `tools/run_gstmcu_bench.py` simule le GSTMCU + Shifter STE de MiSTery sous Verilator 5.054 sur un
  écran connu : 0 pixel faux, et la couleur réelle pendant BLANK enfin lisible (noir dans ce modèle).
  Le banc amont remontait R/W avec AS et perdait toute écriture de `$FF8260` (M68000UM § 4.1.2).
- **Premiers étalons `rtl`** : `rtl_low_pal`, `rtl_low_ntsc` (`tools/make_rtl_screen.py`), 0 pixel actif
  faux contre le modèle GSTMCU. Dates de HSync, BLANK, DE et VBLANK égales à `kSte`. Seul écart :
  les lignes sous BLANK, noires dans le modèle, couleur 0 chez NeoST et Hatari.
- Règle de citation dans les commentaires (`CLAUDE.md`), posée sur deux sites pilotes (A43).
- `docs/CYCLE_ACCURACY.md` § 5-6 : les décisions justifiées par « ferait diverger de l'oracle »
  sont rouvertes (contention vidéo, vol de cycles DMA, modes pulse), sans changement de code.
- `TODO.md` : registre des questions sur le silicium, séparé de ce qui exige une machine ;
  A12 sort du « matériel », car il valide les machines hôtes. Entrée soldée en se dissolvant
  dans ce registre : « Pistes MiSTery/netlist », « RTL MiSTer comme référence ».

## Oracle Hatari : RNG portable, CI Linux verte (2026-10-28)

**L'oracle hebdomadaire échouait sur `fdc_read_stx`** (« trace Hatari différente de la
référence commise ») : Hatari régénéré sous Linux décalait les rafales d'un tour de
scrutation (24 cycles) par rapport à la référence posée sous macOS. Rien côté NeoST :
`HATARI_SEED=1` fige la graine, mais `Hatari_rand()` n'est que `rand()` de la libc, et
glibc et macOS en tirent deux suites différentes — donc deux positions angulaires
initiales de la disquette (`fdc.c`, `IndexPulse_Time`). Le premier passage CI de la
sonde STX (ajoutée le 2026-10-20) l'a révélé, sur un cache Hatari expiré.
- `tools/hatari_neost_oracle.patch` : `src/utils.c` recopie bit à bit le générateur de
  Park et Miller de la libc macOS (vérifié identique sur 40 M tirages, graines limites
  comprises). Références macOS inchangées (`run_timing_oracle.py --oracle-check` 20/20) ;
  la clé de cache CI suit le hash du patch, l'oracle est rebâti.
- Étape suivante, jamais atteinte jusque-là : `tests/reference/megaste_bus_hatari.json`
  (posée le 2026-10-19) ne portait pas l'empreinte de `src/floppies/stx.c`, ajoutée le
  2026-10-20 à la liste commune des sources Hatari → « sources Hatari incompatibles ».
  Re-posée : une ligne ajoutée, mesures inchangées (égalité exacte, 8 sondes).
- Le job ASan du 2026-10-27, lui, n'avait pas échoué : miroir apt à 43 ko/s (30 min) →
  plafond de 45 min atteint. Relancé.

## Web : la première touche tuait l'émulateur (2026-10-27)

**Toute lettre, chiffre ou Espace tapé dans la page figeait la démo WASM** (image arrêtée
sur le démarrage EmuTOS, statut resté « Ready »). `scancodeFor` (`gui/StKeys`, partagé
avec le web depuis `2902e2c`) appelait `glfwGetKeyName`, qui dans le port GLFW
d'Emscripten n'est pas un `nullptr` mais un stub `abort("glfwGetKeyName not
implemented.")`. Sous Emscripten, les lettres tirent leur caractère du `keyCode` (qui
suit la disposition hôte : AZERTY sous TOS FR conservé), le reste est positionnel.
Reproduit et vérifié en Chrome headless (CDP `Input.dispatchKeyEvent`).
- **Garde au lien** `cmake/CheckWasmStubs.cmake` : la construction `neost-web` échoue si
  `index.js` lie un stub « (is) not implemented » (mutation-testée sur 4 variantes).
- `shell.html` : `Module.onAbort` affiche le plantage au lieu de laisser « Ready » ;
  images `.ipf` acceptées (dépôt et menu).
- `neost-headless` recompile sans `NEOST_WITH_NET` (WASM, Android cœur seul) : include
  `MidiInHost` sorti du `#ifdef` (régression `949c718`).
- File audio web estimée bornée à 1 s (débordement d'`int` page jamais cliquée).
- Le cœur WASM a été comparé au natif (4 machines, 3 démos, SAFE_HEAP + contrôle de
  pile) : image et son identiques à l'octet, aucun défaut propre à wasm32.

## Autostart `--auto`, EMail 1.56, chasse aux bugs (2026-10-24)

`neost-headless --auto PRG` lance un programme après le boot, comme `hatari --auto` :
port d'`inffile.c` (INF virtuel servi au Fopen du desktop, cartouche système posée même
sans `--gemdos`). Vérifié avec **EMail 1.56** (GPL v2, `disks/EMAIL156.ST`) sur un ST
1 Mo monochrome sous TOS 1.04, TOS 2.06 et EmuTOS : le programme démarre, l'assistant de
compte s'ouvre à la souris et accepte la saisie (en basse résolution, EMail refuse
lui-même : « needs a screen 640 pixels wide »). Défaut d'Hatari non reproduit : son INF
virtuel est tronqué de la longueur de la ligne de fenêtre ajoutée
(`docs/HATARI_DIVERGENCES.md`).

Chasse aux bugs sur les chantiers du 2026-10-22 :
- **FDC, pistes .ST reformatées hors géométrie** (`stOverride`) : READ SECTOR,
  WRITE SECTOR et READ ADDRESS servaient le premier ID de même numéro, et non celui
  trouvé sous la tête (IDs dupliqués). READ ADDRESS rendait aussi RNF pour une taille
  `$06`. Positions des IDs corrigées des `$F7`. Tests ajoutés (4 échecs avant correction).
- **Délai IPL opt-in (`NEOST_IPLFETCH`, `NEOST_IPLDELAY`) à 16 MHz** : deux restes du
  `× cpuMul` retiré le 2026-10-22 (`neostUpdateIpl`, `setMegaSteSpeed`). Le seuil
  doublait en exécution continue mais pas après rechargement d'un save-state.
- **IKBD `$18` (souris joystick)** : la milliseconde du 6301 était arrondie à 8 021
  cycles ; la phase des tics dérivait de 0,248 cycle/ms et perdait une période entière
  en ~4 s. Tic k calculé exactement depuis l'origine (test : +1 020 cycles à 60 s avant).
- **`--mouse-at`** : un script terminé sur un appui relâche le bouton à la trame
  suivante (un double-clic de bureau ouvrait plusieurs fenêtres).
- **Save-state pendant la lecture de l'INF virtuel** : refus explicite au lieu de
  « cannot inspect open file ».

## Suite Hatari : `cpu` et `gemdos` lus sur la console (2026-10-24)

`neost-headless --console-log FILE` (avec `--gemdos`) copie le texte qu'un programme écrit
sur la console — `Cconout`, `Cconws`, `Fwrite` sur le handle 1 non redirigé (trap #1),
`Bconout` sur CON (trap #13, via un nouvel observateur de TRAP de `Cpu68k`) — sans rien
intercepter : l'équivalent de la console de `--tos none` d'Hatari. Les appels venus de
la ROM sont écartés (pas de double compte GEMDOS→BIOS, pas de bruit du desktop), et
une sortie redirigée par `Fforce` n'est pas relevée (`p_devx[1]` de la basepage pour un
fichier du TOS, table des handles forcés de `GemdosHd` pour un fichier hôte). Contrôlé par
un PRG ad hoc sous EmuTOS, TOS 1.04 et TOS 2.06.
`tools/run_hatari_suite.py` y lit le verdict de `cpu/int_test.tos` (30 tests d'instructions
entières) et de `gemdos/gmdostst.tos` (3 groupes sur le disque hôte) : 12/12, sans écart.
`xbios` et `mem_end` restent hors banc : ils testent des extensions d'Hatari (`Dbmsg`,
`Scrdmp` intercepté), pas du matériel ST.

Passe headless sur treize disquettes nouvelles (Bruce Lee, Barbarian Palace et Psygnosis,
Hammerfist IPF, IK+, Jambala, Just Buggin', six menus Techno Force) : toutes démarrent et
atteignent jeu, démo ou menu. Jambala (« Grandslam presents ») et le menu Techno Force 11
(défilant sur fond blanc) attendent une action, à l'identique de l'oracle Hatari.

## HBL sur la longueur de ligne live, événement échu servi à la frontière (2026-10-22)

Dernier résidu de la sonde Super Hang-On : 53 chaînes où la HBL n'était pas encore
pendante au `stop`, toutes dans la première trame après reset. Le HBL suivant était
replanifié sur la longueur de ligne verrouillée en début de trame (508 pour une trame
démarrée à 60 Hz) alors que le Timer B suivait la grille réelle (512) : dérive de
4 cycles par ligne. Le HBL suit désormais les registres live, comme le compteur `hsc` du
GST MCU (fréquence seule : la résolution lue à l'instant du HBL de NeoST piégeait les
impulsions hi-res de retrait gauche). Second défaut : un événement déjà échu à une frontière
d'instruction était servi une instruction trop tard (élection MFP différée en fin de lot).
Troisième : la fin de trame n'intégrait l'écart d'une ligne qu'à son HBL de fin — pour la
DERNIÈRE ligne, celui-ci tombe à la frontière et l'écart était perdu (trame de reset 60 Hz
passée à 50 Hz : 4 cycles trop courte, HBL de la ligne 262 perdu, tout le reste décalé de
−4 vs Hatari — sonde `timer_b_event` à Δ=6). `frameEnd_` suit désormais la longueur de la
ligne en cours dès qu'elle est connue.
Sonde : 0 chaîne anormale, première VBL au même cycle qu'Hatari — ce qui tourne la phase
E-clock des étalons ancrés VBL+STOP et déplace les boots : six étalons recalés sur une trame
bit-identique. Mis au jour au passage : sur STE, une écriture 60 Hz aux cycles 32-36 donne
une image qu'Hatari ne produit jamais (ouvert, TODO 4.1).

## STOP 4(0/0), réveil quantifié, STE « no DE » tardive d'après la netlist (2026-10-22)

- **STOP** : plus de cycle bus de préfetch pendant `STOP` (4(0/0) sur le silicium) et
  prise d'interruption quantifiée sur l'itération de 4 cycles (fx68k, ré-exécution de
  l'opcode chez Hatari). Conséquence : une IRQ pendante au `stop` part à STOP+8 — Hatari
  met 12 ; les deux émulateurs ne concordent plus sur ce segment, le silicium prime.
- **STE** : une impulsion hi-res retirée entre les cycles 40 et 56 donne « no DE » + ligne
  224 (netlist du GST MCU), là où Hatari et NeoST rendaient STOP_MIDDLE + 512 ; étalon
  `blankline_node_late_ste` en référence NeoST.


Le résidu de +4 cycles entre NeoST et Hatari sur les chaînes d'interruption venait de
Moira, pas de l'IACK : une IRQ déjà pendante et démasquée par `stop #$2100` partait à
STOP+4 au lieu de STOP+8 (le 68000 teste l'interruption avant d'écrire le masque, puis
ré-itère STOP ; fx68k et le cœur d'Hatari concordent). Corrigé dans la copie vendorisée
(`Moira::stopGraceUntil`, `.state` v55). La constante IACK MFP, montée à 16 le 2026-08-06
pour égaler Hatari sur Super Hang-On, compensait ce défaut : elle revient à 12. Sonde
cartouche sur la chaîne de Super Hang-On : NeoST = Hatari sur chaque segment.

Ce que le 16 masquait, et qui est traité : la fin de trame n'était pas raccourcie quand une
ligne l'était (VBL servie 224 cycles en retard après une ligne « no DE » hi-res tardive,
`blankline_node_late_st` 10 714 px → 0) ; les sondes FDC de l'oracle temporel comptent
deux artefacts d'Hatari (CRC à 513 par `rint` sur SCLK STE, GPIP5 daté au dispatch) →
tolérance 8, rien à porter ; `blankline_blank_st` passe en référence NeoST (Hatari décale de
4 px les pixels d'une ligne left+2, cf. `overscan_top`) ; `dmasnd_poll` et `nocooper`
re-posés (phase de boot), invariant de `dmasnd_poll` revérifié ; bancs Mega STE à 12+4.

## Troisième passe MiSTer : STE_Test test F, touche tenue au reset, pads, IKBD (2026-10-22)

- **FDC** : un WRITE TRACK que le .st ne sait pas représenter (IDs hors géométrie,
  tailles, IDs étrangers) n'est plus rejeté par LOST DATA ; la piste est gardée en mémoire
  et relue selon ses IDs, comme sur un WD1772. Le test F de STE_Test v1.9 passe (« Disk
  A: DS / Disk B: DS »).
- **IKBD** : touche tenue pendant le reset → le relâchement de la première touche du
  balayage de la ROM part avant `$F1` ($F086-$F0DC) ; les interruptions 1 ms du 6301
  (128/215 µs, +12 µs horloge réglée) allongent l'échantillonnage de `$18`.
- **Pads STE** : sélection validée par l'écriture de `$FF9203`, coupée au reset et par sa
  lecture (netlist du GST MCU).
- **CPU** : délais IPL opt-in (`NEOST_IPLDELAY`, `NEOST_IPLFETCH`) comptés en cycles CPU,
  comme l'échantillonnage IPL du 68000 (fx68k).
- **IACK Mega STE** : séquence d'exception confirmée par fx68k (identique à Moira) et
  constante IACK MFP de 16 confirmée (12 casse quatre étalons oracle) ; le résidu du banc
  Mega STE reste à expliquer.
- `.state` v54.

## Chasse aux bugs sur les changements du jour (2026-10-22)

Trois relectures indépendantes (IKBD ; Bus/CPU/STE ; blitter, `.state` et tests) :
- IKBD : touche `$74/$75` perdue avec `$07 $04` quand le paquet `$F8` partait d'abord ;
  `$74` doublé en mode flèches ; mouvement cumulé pendant `$18`/`$19` (le port 0 n'y compte
  plus d'impulsions) ; réentrance des émetteurs souris sans ordonnanceur ; code 6301 custom
  servi pendant `$18`/`$19` ; actions boutons `$07` réservées à une souris active (la
  ROM ne passe pas par $F371 en `$17`).
- Bus : la cartouche système du HD GEMDOS ne déménage plus avec gamecart (un programme
  qui posait `$FF9000` tuait GEMDOS) ; `peek8` (désassembleur, `--trace`) suit gamecart ;
  relectures du son DMA tirées de la netlist réservées au STE.
- `.state` v53 (le format v52 avait changé sous le même numéro) ; contrôles de chargement de
  `monitorFrozen_`, `kjStart_/kjLast_`, `pauseKeep_` ; `Blitter::ioRaw_` retiré.
- Tests rendus discriminants (capacité exacte d'une réponse tronquée, assemblage SCI après
  la fenêtre de reset, chargement mot du blitter) ; non-régressions ajoutées.

## IKBD : émission « dès que la ligne est libre » et `$18` aux cycles de la ROM (2026-10-22)

- Paquets souris `$F8`, flèches `$0A` et surveillance `$17` à taux 0 partent dès que la
  ligne IKBD→ACIA se libère, comme la ROM ($F54A), au lieu d'attendre la scrutation de
  150 000 cycles ; le mouvement sous le seuil reste cumulé.
- `$18` échantillonne le feu à chaque tour de la boucle de la ROM (177/180 µs, cycles
  HD6301 comptés sur $F13A-$F8D1), registre à décalage réel ; clavier non scruté.
- `$19` scruté toutes les 1 ms.
- Bancs puce nue réalignés ; nouveaux contrôles (octet `$18` mixte, flux continus).

## IKBD sur la ROM 6301, blitter et STE sur les netlists Atari, délai de bus error (2026-10-22)

Seconde passe sur les sources matérielles (ROM 6301 désassemblée, netlists Atari du GST MCU
et des blitters 4051/4082, archive de Christian Zietz) :

- **IKBD** : octets de mode `$C9/$CA` de la ROM ; fenêtre de reset (un octet retenu, deux
  perdus) à la place des quatre quirks d'Hatari — Just Buggin' vérifié ; tampon de sortie de
  21 octets ; PAUSE qui laisse partir les octets déjà en file ; `$09` garde la position,
  `$0D` en mode absolu seulement avec événements cumulés, `$0E` passe en absolu ; `$16`,
  `$1A`, `$94` ; modes `$18` (surveillance du tir) et `$19` (joystick en flèches) émulés ;
  valeurs extrêmes (taux, seuil, pas, échelle, mois 0).
- **Blitter** : registres mot chargés sur écriture mot seule et relus vivants ; `$FF8A3D`
  bits 4-5 à 0 ; reset à chaud limité à BUSY/HOG.
- **STE** : bus error après le chien de garde `/BERR` (~64 cycles) ; écritures des pads
  `$FF92xx` en bus error ; `$FF8901` sur 4 bits ; fin du son DMA relue figée par trame.
- Bancs puce nue réalignés sur la ROM et les netlists, nouveaux contrôles (`$0D`, `$0E`,
  `$16`, `$18`, `$19`, `$94`, fenêtre de reset, échelle par défaut). Barbarian et Vroom :
  images identiques à la version précédente sur les scénarios rejoués.

## STE d'après la netlist du GST MCU, IKBD d'après sa ROM, blitter d'après Cwik (2026-10-22)

Point de départ : revue de l'émulateur ASE (thebitculture/ase), puis fouille du cœur FPGA
MiSTery, de sa ROM 6301 désassemblée et des netlists Atari du GST MCU (archive ASIC de
Christian Zietz). Ce qui change, **sur preuve matérielle** :

- **Décodage STE (netlist 4081)** : fenêtre ROM limitée à $E00000-$EBFFFF ; /ROM5, /ROM6
  ($D00000-$D7FFFF) et /ROMP ($FE0000-$FE1FFF) lisent le bus ouvert au lieu de fauter ;
  registre « gamecart » `$FF9000` (déplace le port cartouche en $D80000-$DFFFFF) ; `$FF8001`
  relu sur 4 bits, configuration « 11 » = 2 Mo. Mega STE inchangé.
- **IKBD (ROM 6301)** : `$15` rend aussi le port 0 au joystick (souris muette) ; `$92` ne
  rapporte que la désactivation par `$12` ; une commande de mode souris arrête la
  surveillance `$17`. Le comportement de `$88` souris coupée est confirmé.
- **Blitter (RTL Cwik)** : la ligne GPIP3 suit BUSY (pause et reprise) et marque une
  impulsion à chaque écriture de `$FF8A3C` en plein blit.
- `.state` v52 (champs `Ikbd::mouseOn_`, `Bus::gameCart`) : les sauvegardes v51 sont refusées.

Vérifications : IK+ (`disks/ik_plus.STX`) plante sur STE/TOS 2.06 en lisant `$FC000C`,
comme l'oracle Hatari et comme le prévoit le schéma — cas classé FIDÈLE ; la rafale blitter
« 63 accès » d'Hatari correspond au compteur `tmoCntr` du RTL. Pistes de preuve moyenne non
portées → `TODO.md` § 8. Idées de fonctions d'ASE (empreinte machine, relecture d'entrées,
retour arrière, explorateur de bitmaps) → `TODO.md`.

## Images IPF (SPS/CAPS) dans les lecteurs A et B, sans libcapsimage (2026-10-22)

Les disquettes `.ipf` se montent comme les `.st`/`.msa`/`.dim`/`.stx` (détection par
contenu, glisser-déposer, ludothèque, `--disk`, `insert` du serveur). *Hammerfist*
(Vivid Image, 1990) démarre sous TOS 1.02 et va jusqu'au jeu.

- **Voie choisie** : décoder l'IPF en **flux de cellules MFM** puis le **lire une fois
  comme le WD1772** et monter le résultat sur le chemin STX existant, plutôt qu'écrire
  un moteur `_MFM`/DPLL complet (Hatari, via libcapsimage). Le chemin STX porte déjà
  tout ce qu'un programme observe (IDs réels, CRC, record type, fuzzy, timing par bloc,
  rotation par piste, overlay `.wd1772`) et il est éprouvé par les étalons.
- `src/io/IpfImage.{hpp,cpp}` : étage 1 adapté de MAME `ipf_dsk.cpp` (BSD-3, O. Galibert ;
  bornes ajoutées partout, modulo signé des gaps « à rebours ») ; étage 2 propre à NeoST,
  règles de synchro de MAME `wd_fdc.cpp` (3×`$A1`, fenêtre DAM 28-43 octets, pas de
  resynchro dans les données, dump READ TRACK avec resynchro `$4489`/`$5224`).
- `StxImage::Track::revolutionBytes` : durée réelle du tour (somme des cellules), lue en
  priorité par `bytesPerTrackStx` et `computeFloppyDensity`.
- `Fdc::loadImage` : branche IPF ; compagnon `.wd1772` aussi pour `.ipf` (extension
  insensible à la casse). Journal de montage : pistes, IDs, CRC d'ID/données, champs
  absents, marques F8, secteurs faibles et minutés.
- Filtres d'extension (`MediaScan`, glisser-déposer, ludothèque GUI, menu Android).
- Tests : `tests/ipf_image_logic.cpp` dans `neost-selftest` (IPF forgée : CRC32 des blocs
  et de DATA, troncature, rotation sur l'index, IDs/positions/données, CRC d'ID et de
  données, F8, DAM absente, weak bits → fuzzy, densité variable → table de timing, dump
  READ TRACK, montage + READ SECTOR par le DMA) ; `neost-fuzz-disk` fuzze aussi l'IPF
  (graine valide + variante « CRC réparés », contrat : IPF acceptée ⇒ STX accepté).
  Mutations de l'image *Hammerfist* sous ASan/UBSan : aucun défaut.
- **Limites** (docs/IMPLEMENTED.md § Disquette) : pas de DPLL vivant, weak bits limités
  aux octets de données, SCP/KryoFlux absents. Oracle Hatari local sans capsimage : pas
  de comparaison possible.
- Licences : README et `packaging/licenses/THIRD-PARTY.txt` (texte BSD-3 de MAME).

## 0.6.2 — plus près du silicium (2026-10-20)

Sept semaines de fidélité matérielle depuis la 0.6.1. Ce que l'utilisateur y gagne :

- **Pilotage externe déterministe** : mode `--server`, scripts joystick, sondes mémoire,
  exploration d'états — un même script rejoue la même partie au cycle près
  (`docs/SERVER.md`). Disquette à chaud et lecteur B débranché depuis le serveur.
- **Puces série et clavier refaites au plus près du matériel** : USART du MFP, SCC du
  Mega STE, ACIA MIDI et clavier, protocole IKBD (dont `$09`, `$88`, `$9A`, monitoring
  joystick sous PAUSE), horloge RTC. Les programmes 6301 custom sont reconnus :
  *Froggies over the Fence* tourne sur ses trois disquettes.
- **Disquettes et disques durs** : protections STX plus fidèles (écriture de secteurs,
  READ TRACK, champs traversant l'index, pistes HD), WD1772 (protection en écriture testée
  après la montée du moteur), ACSI qui respecte le compteur DMA.
- **FPU 68881** : fonctions transcendantes bit-exactes, décimal empaqueté corrigé.
- **Vidéo** : STE 336 px, compteur vidéo replié sur 22 bits, astuce « Shifter arrêté »
  (`$FF8261`, résolution 3), valeurs de repos du GPIP mesurées sur matériel.
- **Mémoire** : nouvelles configurations **2176 Ko** et **2,5 Mo**.
- **Son** : le grésillement PSG de *Super Hang-On* est corrigé ; le son DMA STE démarre
  à l'échantillon exact de l'écriture PLAY.
- **Confort** : Alt+Entrée bascule le plein écran avec capture de la souris, sensibilité
  de la souris réglable, disque hôte GEMDOS fiable (fichiers accentués sous macOS, plus
  d'appel servi deux fois), courbure CRT par défaut plus discrète (0.025).
- **Robustesse** : un `.state` forgé ne peut plus faire déborder le rendu ni planter le
  disque GEMDOS. Le format passe en **v51** : **les états antérieurs sont refusés**.
- Deux grandes chasses aux bugs multi-agents et un audit complet docs ↔ code.

## Bug hunt 11ᵉ passe : 24 correctifs sur six sous-systèmes, save-state v51 (2026-10-20)

Six lots fusionnés (branche `fix/bug-hunt-11`). Chaque correctif a un test qui échoue sans lui,
sauf les seuils `NEOST_IPLFETCH`, qui dépendent d'une variable lue au lancement. Paliers `fast`
et `full` verts sur chaque lot. Les écarts assumés vis-à-vis d'Hatari sont consignés dans
[`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md).

- **CPU (Moira, vendorisé)** : ANDI/ORI/EORI #,SR, ANDI/ORI/EORI #,CCR et MOVE to CCR
  rechargent les deux mots de préfetch après l'écriture de SR/CCR (`fullPrefetch`, comme
  MOVE to SR la veille ; microcode et Hatari CE). Un `ANDI #$DFFF,SR` en `$7FA` refait pc0+4
  en mode utilisateur et prend la bus error en `$7FE`, comme le 68000. `triggerBusError` levé
  hors de `moira->execute()` (accès hôte) ne lance plus d'exception et n'enregistre aucune
  faute : l'accès est abandonné avec une valeur neutre. Les seuils `NEOST_IPLFETCH4/2` restent
  écrits dans l'état, mais le load les ignore et les recalcule d'après la configuration du
  processus (format inchangé sur ce point).
- **Vidéo, Shifter arrêté (res 3)** : le stop et le retour doivent tomber sur la même ligne.
  Un arrêt à cheval sur le HBL décalait jusque-là chaque ligne de −4/−8/−12 px. La date
  d'écriture suit la grille réelle `glueLineStart_` (≙ `Video_ConvertPosition`) : plus de
  dérive de 4 cycles par ligne de 508 cycles. La ligne noire est posée si un intervalle res 3
  couvre toute la fenêtre DE, et non plus au commit du HBL, qui noircissait la ligne précédente.
- **IKBD** (protocole Atari, défauts d'Hatari non repris) : `$09` remet à zéro la position
  absolue interne. `$88/$89/$8A` avec la souris coupée renvoient 8 octets, avec le dernier mode
  souris choisi. `$9A` distingue l'interrogation (`$15`) des joysticks désactivés (`$1A`).
  `$17` sous PAUSE OUTPUT (`$13`) ne met plus d'échantillon en file.
  `Blitter::reset` relâche GPU_DONE (GPIP3) : plus de blit fantôme après un reset à chaud en
  plein blit. Le bouchon RS-232 (`Mfp::loopback_`) n'est plus sérialisé, comme les bouchons
  MIDI et SCC.
- **Disquette / ACSI** : la protection en écriture est testée après la montée en régime et
  le délai E pour WRITE SECTOR, avant l'attente de l'index pour WRITE TRACK (organigrammes
  WD177x, MAME). Le compteur de secteurs DMA borne les transferts ACSI (count×512 octets,
  rien à compte nul, décompte par bloc de 512 o). En STX HD, la durée standard d'un secteur
  est divisée par la densité. Un WRITE SECTOR STX sur un secteur à CRC données faux écrit un
  champ neuf ; Hatari refusait l'écriture tout en annonçant un succès.
- **Son DMA STE et save-states** : chaque événement DMA porte l'index d'écriture de l'anneau
  de capture (`capW`). Un PLAY ou un changement de MODE en milieu de trame prend effet à son
  échantillon, et non plus dès le début de la trame (bruitage avancé jusqu'à 20 ms). Un
  `.state` forgé est refusé dans deux cas où il plantait : géométrie Shifter différente de
  `geometryFor(frameMode_)` (débordement de `renderLine`) et cache DTA GEMDOS vide avec un
  lecteur monté.
- **Hôte** : `--dump-at` ne termine plus le processus sur `$FF8604`/`$FF9200` (garde
  CPU) et garde `bus.read8`, qui relit les puces (un passage à `peek8` aurait rendu `$FF`
  sur toute la MMIO et cassé les recettes de diagnostic). La barre d'état du GUI affiche la RAM réelle (« 2176 KB »,
  « 2.5 MB ») et `mem=` est ramené à sa forme canonique. En mode serveur, le joystick tenu
  est amorcé depuis la machine (`--joy`, `--load-state`), et le `load` d'un état importé
  reprend le joystick tenu que porte l'état. `--from-cfg` rejoue `ultrasatan=`/`sd2=`,
  `dongle=`, `auto_dongle=` et les cinq ports. La NE2000 a sa PROM d'adresse station (MAC
  doublée, signature `WW`, lecture seule) ; sa MAC par défaut est `02:4E:53:54:00:01`,
  localement administrée. `--key-hold` refuse N < 1, valeur avec laquelle la touche n'était
  jamais relâchée.
- **Save-state v51** : ligne du dernier changement de résolution Shifter et intervalles
  d'arrêt, `lastMouseMode_`/`joysticksEnabled_` IKBD, `DmaEvent.capW` ; `Mfp::loopback_`
  retiré. Les états v50 sont refusés.

## Effet CRT : courbure (barrel) par défaut à 0.025 (2026-10-20)

- `CrtParams::barrel` passe de 0.05 à **0.025** ; le plafond du parseur `neost.cfg`
  (`crt_barrel`) suit le slider (0.30 au lieu de 0.2 : une valeur réglée au-delà de 0.2
  était ramenée à 0.2 au rechargement). Une valeur déjà enregistrée dans `neost.cfg` reste prioritaire.

## Audit doc↔code, compteur vidéo 22 bits, `$FF8261`/res 3, repos GPIP matériel, RAM 2,5 Mo (2026-10-20)

- **Audit de la documentation contre le code** : une vingtaine de documents recalés
  (inventaires Hatari, IMPLEMENTED, CYCLE_ACCURACY, guides de paquets…), quelque
  400 références `fichier:ligne` et symboles revérifiées ; `check_doc_anchors.py` et
  `check_doc_claims.py` verts.
- **B15 — compteur vidéo sur 22 bits** (`kVideoAddrMask` = $3FFFFF, ST/Mega ST/STE/
  Mega STE, = `DMA_MaskAddressHigh` $3F d'Hatari) : repli à l'avance de ligne, au restart,
  en lecture/écriture `$FF8205/07/09`, à la capture par ligne et sur chaque mot fetché.
- **`$FF8261` et Shifter arrêté (res 3)** : port de `Video_WriteToShifterRes`. Écriture
  octet `$FF8261` = résolution du Shifter seul ; `move.w` vers `$FF8260` : octet bas
  ignoré ; lectures = valeur Shifter. res 3 posé au cycle ≥ 64 et retiré ≥ 72, au plus
  32 cycles après → lignes suivantes décalées de 0/4/8/12 px, compteur −0/−2/−4/−6
  octets ; ligne restée arrêtée = noire, bordures intactes. glue-selftest +36 vérifs.
  Aucun logiciel réel ne l'exerce ; incertitudes consignées (noir vs couleur 0, lecture
  octet `$FF8261`, STE, persistance inter-trame).
- **Étalons `blankline_*_ste` sous `etos256fr`** (TOS 2.06 PAL) : sous `etos192fr` ils
  étaient rétrogradés en ST. Revalidés contre Hatari f0736b24 en STE : 0 px partout ;
  `node_late` diffère enfin du `_st` (préchargement STE) ; `blank` capture la phase NO_DE
  (trame 402), les phases `left+2` divergeant de 204 px (artefact A40 d'Hatari) ; `stop`
  reste un snapshot.
- **GPIP bits 6 (RI) et 3 (GPU_DONE) au repos d'après le matériel** : `$FFFA01` = $F9
  sur ST sans blitter, $F1 avec blitter (Hatari $B1, artefact de reset `mfp.c:523`).
  Sources : STe Field Service Manual §2.12.5, fiche MC1489, MAME `rs232.cpp`, lecture
  STFM réel $E9, README STBlitter (pull-up R4). Le bouton Ultimate Ripper asserte
  désormais RI. Test S Field Service Pass, suite Q MegaSTE 11/11. Bit 3 au repos avec
  blitter non mesuré.
- **CPU3** : `iplDeferred` (mode `NEOST_IPLFETCH`) sérialisé, refusé hors [-1,7] ;
  format de sauvegarde **v50**.
- **RAM 2176 et 2560 Ko** (`2176k`, `2560k`/`2.5m`) : `ramBanks` et `$FF8001` ($08/$09)
  comme Hatari, dans `--mem`, `neost.cfg`, le GUI, le shell web et le contrôle de
  save-state. Sur STE sous TOS 2.06, phystop reste $400000 (banque 1 calquée sur la
  banque 0), comme le rapportent les témoignages (SIMMFIX) ; à confirmer sur vrai STE.

## Étalon `usatan_netusbee` : image SD régénérée à chaque passage — issue #42 (2026-10-20)

- **Pas une régression de l'USART** : 699e696 a modélisé le vrai transport TX du MFP
  ET corrigé la routine `emit` de `USTEST.PRG` (attendre BE au lieu d'écraser l'UDR).
  `disks/etalons/usatan_sd.img` est gitignoré et n'était généré que s'il manquait :
  une image construite avant 699e696 écrasait le TDR et ne transmettait plus que
  `N-\n` (reproduit à l'octet près avec le générateur de 86a9975).
- `run_selftests.py` régénère désormais à chaque passage tout étalon généré **non
  versionné** (30 ms, déterministe) ; les étalons versionnés gardent la règle
  « absent seulement ».

## IKBD : programmes 6301 custom enfin reconnus — Froggies tourne sur ses 3 disquettes (2026-10-20)

- **Défaut corrigé** : l'empreinte qui identifie un programme 6301 custom était un
  vrai CRC32, alors que la table des valeurs connues vient d'Hatari, dont la fonction
  (`utils.c:crc32_add_byte`) teste `(c & 0x80) ^ (crc & 0x80000000)`, en pratique un
  OU. Aucun programme réel n'était reconnu (Froggies, Transbeauce 2, Dragonnels,
  Chaos A.D., Audio Sculpture) ; les tests passaient sur des charges forgées pour la
  mauvaise fonction. Fonction reprise à l'identique, vérifiée contre `utils.c`
  compilé ; les tests installent désormais le handler directement.
- **Froggies Over The Fence** : sous EmuTOS la démo plante (son `Rwabs` rend `E_CHNG`,
  Hatari pareil) ; sous TOS 1.02 FR elle tourne, menu piloté comme chez Hatari (A/B
  au pointeur près), trois disquettes validées avec changement à chaud.
- **Médias privés restaurés** depuis le support de sauvegarde (TOS Atari, jeux,
  cartouches) : le palier `full` exécute à nouveau les trois `spectrum512_diapo*` et
  la suite Q du diagnostic MegaSTE (11/11, VME absent) ; seul Cubase Lite manque.
- **Lethal Xcess** : le titre « buggé » n'est pas reproduit, 0 px contre l'oracle.

## FPU transcendantes bit-exact, suite Hatari rejouée, nouveaux étalons et sondes (2026-10-20)

- **FPU : les 19 transcendantes en étendu 80 bits.** Port de `softfloat_fpsp.c`
  (algorithmes FPSP, A. Grabher / Previous) dans `src/io/SoftFloatFpsp.hpp` ; plus aucun
  calcul en `double` hôte. 1 050 564 comparaisons CIR contre le vrai FPSP d'Hatari
  compilé (16 combinaisons précision × arrondi, seuils de branche ±1 ulp), 0 écart ;
  la mutation `std::sin` est détectée. Les six oracles FPU, jusque-là lancés par aucun
  palier, tournent au `full` (`tools/run_fpu_oracles.py`).
- **Suite de tests d'Hatari rejouée sous NeoST** (`tools/run_hatari_suite.py`, palier
  `full`) : `cycles`, `blitter` et `buserror` sur ST, Mega ST, STE, MegaSTE, lancés depuis
  `C:\AUTO` d'un disque hôte, résultats comparés aux attendus d'Hatari : 10/10.
  `screen/flixfull.prg` : capture identique à la référence décalée de 4 px, à trancher.
- **Étalon `spec512_view`** : visualiseur façon Spectrum 512 généré (48 couleurs par
  ligne, rafales `movem.l`), oracle Hatari à 0 px re-dérivé deux fois ; remplace le
  motif des trois `spectrum512_diapo*` adossés à une ROM Atari.
- **Sonde `fdc_read_stx`** : piste Pasti à descripteurs (IDs à angles non standard,
  `ReadTime` 20 000 µs) ; banc temporel à 20 sondes, `stx.c` épinglé dans la référence.
  L'écart d'angle de rotation entre émulateurs n'est pas une divergence : l'angle
  initial est tiré au hasard des deux côtés.
- **GEMDOS** : audit des codes d'erreur face à `gemdos.c` (portage 1:1). Corrigé : tampon
  ou nom de fichier dans le port cartouche, refusé à tort. Consignés : défauts d'Hatari
  non reproduits (Fwrite de taille négative, Pexec tronqué), écarts communs face au TOS.
- **MFP** : tables de vérité puce nue du mode délai pour les quatre timers.
- **A9 : `appLoop` découpée.** Une `struct Frame` porte les variables de trame, et
  28 fonctions statiques (entrées, trames dues, dessin, requêtes, présentation) sont
  déplacées mécaniquement : `appLoop` passe à 51 lignes, la plus grosse pièce restante
  est `runKioskMenu` (380). Captures `--shot-window` identiques à l'octet avant/après,
  en bureau et en borne. `-DNEOST_WITH_IMGUI=OFF` était déjà cassé avant (consigné).
- **A38** : registre `tools/fast_guards.json` des 21 étapes du palier `fast` (dernier
  déclenchement réel daté), étape non inscrite refusée, mur et contrôles muets depuis
  180 jours affichés par `run_all.py`.

## DIVU/DIVS rétabli, écriture DMA disquette comparée, outils AppImage épinglés (2026-10-20)

- **DIVU/DIVS : cycles internes avant le préfetch (68000).** Le correctif du fork
  Moira `e4da365` (2026-06-17) avait été perdu à la vendorisation du 2026-06-25 :
  sous `NEOST_RAM_SLOT` (défaut), un DIV exécuté en RAM sortait jusqu'à 4 cycles
  trop tôt. Port de l'amont `f90fc50`, conforme à Hatari CE (`op_80c0_13_ff`).
  Nouvelle sonde `cpu_div_ram` : 14 itérations DIVU et 9 DIVS fausses avant,
  0 cycle d'écart sur 46 après. Palier `full` vert, étalons pixel à 0 px.
- **Sonde `fdc_write`** (WRITE SECTOR DMA) : rafales vues au compteur `$FF860D`,
  statut contrôlé, secteur relu sur l'image NeoST. Intervalles et fin identiques
  à Hatari à la résolution du banc (un tour de scrutation, 22 cycles). Écart
  relevé, non tranché : la première rafale arrive ~9 500 cycles plus tard chez
  NeoST (angle de rotation à l'armement). Banc temporel : 19 sondes, les 17
  références existantes inchangées.
- **A35 soldé.** Pin Moira `1efd6946` vérifié chez l'amont. `Cputester` écarté
  (disquettes Amiga pour vAmiga) ; `tools/run_moira_runner.sh` bâtit le `Runner/`
  amont (Moira contre Musashi) sur la copie vendorisée : tous modèles PASSED,
  mutation ALU rejetée.
- **AppImage : outils épinglés et vérifiés.** `make_appimage.sh` prend linuxdeploy
  au tag immuable `1-alpha-20251107-1` (comme `Dockerfile.bionic`) et vérifie le
  SHA256 de linuxdeploy, appimagetool et du runtime aarch64, par architecture ;
  le cache local n'est réutilisé que s'il vient du même binaire. Le `continuous`
  de linuxdeploy republié le 2026-08-01 n'est plus utilisé sur arm64.
- **TODO réorganisé** : uniquement l'ouvert, priorisé (P1-P3), une section par
  puce, attentes externes à part (1 171 → ~300 lignes). Shadow Warriors passe en
  attente de média (disque absent de ce poste).

## NO_SYNC/SYNC_HIGH : sondes ST/STE et gardes d'annulation (2026-10-19)

- Confronter les branches NO_SYNC/SYNC_HIGH et leurs annulations au pin
  Hatari : elles sont déjà portées, aucun changement du code d'exécution.
- Étendre `make_blankline_test.py` avec huit sondes de boot : deux tricks et
  leurs annulations, sur ST/STE. Le motif RAM distingue une ligne simplement
  masquée d'une avance vidéo indue ; la ligne ajoutée en bas est visible.
- Ajouter 52 contrôles Glue : masque NO_DE/NO_COUNT conservé après un retour
  hi→lo sur la ligne suivante, stride nul puis normal, Timer B inhibé,
  extension/annulation basse, total de 32 000 octets et accord live/replay.
  Les deux grilles passent (156/157 contrôles), STE : 157.
- Trois mutations rejetées : extension perdue (8 sondes), extension non
  annulée (4), NO_COUNT ignoré lors du retour hi→lo (2). Les témoins annulés
  réécrivent la même couleur pour exposer l'extension résiduelle au pixel,
  sans changer les références correctes ni les huit anciennes disquettes.
- Les huit oracles correspondent à zéro pixel et sont redérivés identiques
  lors d'un second passage `--oracle-check`. Palier `full` réussi : 38 étalons
  pixel disponibles, contrôles logiques/temporels et boot GUI de 400 trames.
  Cubase Lite, diagnostic MegaSTE et quatre étalons propriétaires restent
  non exécutés faute de médias. Graphify et wiki actualisés localement.
- La concordance comparative ne tranche pas les signaux physiques HSYNC/VDE
  ni la couleur du blanking ; mesure sur Atari toujours ouverte.

## Lignes masquées : appliquer NO_DE et STOP_MIDDLE sans palette (2026-10-19)

- Corriger le déclenchement du rendu final : une ligne masquée sans écriture
  palette ni bordure élargie conservait ses pixels nominaux, malgré une avance
  vidéo correcte. Les masques déclenchent maintenant le replay Glue ; le
  signal d'extension utilisé par le cadrage adaptatif est conservé.
- Ajouter onze contrôles Glue : stride BLANK/NO_DE/STOP_MIDDLE, pixels et
  absence d'extension. Deux assertions échouent avant correction dans chacune
  des deux grilles ; 104/105 contrôles passent après, et 105 sur STE.
- Nouveau générateur libre `make_blankline_test.py` : BLANK, NO_DE, impulsion
  tardive discriminant STF/STE et STOP_MIDDLE, soit huit sondes sur EmuTOS PAL.
  Six correspondent à Hatari à zéro pixel ; STOP_MIDDLE reste en snapshot,
  avec trois pixels de résidu au dernier groupe de plans sur ST comme STE.
  Aucun réglage pour absorber cet écart sans preuve matérielle.
  NO_SYNC/SYNC_HIGH et la couleur physique du blanking restent à qualifier.
- Trois mutations rejetées : ancien déclenchement (4 sondes), BLANK figé
  (2), NO_DE avançant (4). Les six références oracle sont redérivées sans
  changement lors d'un second passage `--oracle-check`.
- Le palier `full` valide les contrôles d'émulation, les 30 étalons pixel
  disponibles et le boot GUI de 400 trames. Son unique échec était le compteur
  du manifeste resté à 26 : corrigé à 34, contrôle des chiffres relancé et
  réussi ; ancres documentaires valides. Cubase Lite, diagnostic MegaSTE et
  quatre étalons propriétaires restent non exécutés faute de médias.

## Bordure basse : garde du rendu après effacement RAM (2026-10-19)

- Vérifier le prochain point vidéo de la feuille de route : la capture live
  du retrait bas était déjà portée, via le commit HBL et le replay des captures.
- Ajouter six contrôles Glue : capture à la ligne 280, conservation des pixels
  après effacement RAM et idempotence du commit, avec/sans retrait bas.
  Les deux grilles passent ; limiter les captures aux lignes actives fait
  échouer les contrôles de capture et de pixels dans les deux variantes.
- Corriger les entrées périmées de la feuille de route (capture basse et BL5).
  Aucun changement du comportement d'exécution ni nouvelle preuve matérielle.
- Validation : Glue ST avec les deux grilles (93/94 contrôles), STE (94),
  contrôles headless et étalons disponibles du palier `full` réussis. Le boot
  GUI bloqué par les services macOS sous sandbox a été interrompu puis rejoué
  hors sandbox : 400 trames, capture non uniforme valide. Le rapport `full`
  initial conserve cet échec de lancement. Cubase Lite, diagnostic MegaSTE
  et quatre étalons pixel propriétaires non exécutés faute de médias.

## IACK MegaSTE : expérience d'horloge et sonde matérielle (2026-10-19)

- Isoler le domaine d'horloge de l'attente MFP dans une copie diagnostique
  d'Hatari : le résidu IACK→handler passe de +11/+12 à +3/+4 cycles bus à
  16 MHz. Douze configurations, deux captures par cible et 64 copies retenues.
  Aucune constante ni code d'exécution NeoST modifié pour forcer l'égalité.
- Ajouter `make_mfp_iack_probe.py` : PRG TOS relogeable, disquette AUTO et
  cartouche de contrôle, trois phases 8 MHz / 16 MHz / 16 MHz avec cache.
  Timer A et première écriture palette du handler servent de repères.
  `run_mfp_iack_probe.py` vérifie les 72 IRQ par phase et la fin du programme
  via cartouche et AUTO MegaSTE ; le refus explicite sur ST et STE passe.
  Trois gardes supplémentaires refusent les faux succès des rapports.
- Le [protocole de capture](docs/MFP_IACK_MEASUREMENT.md) sépare réponse
  DTACK du MFP, synchronisation de carte et accès CPU. Mesure sur Atari réel
  toujours en attente ; aucun nouveau fichier de référence temporelle.

## Cuddly Fullscreen, diagnostic CPU et Alt+Entrée (2026-10-19)

- Corriger la géométrie vidéo à la VBL : une impulsion hi-res de bordure
  traversant X=0 faisait alterner trames PAL et mono dans Cuddly Fullscreen.
  La VBL anticipée de 48 032 cycles interrompait le rendu utilisant A7 comme
  table et provoquait une double faute. La partie autonome passe désormais
  1 800 trames sans halt. Six contrôles de transition PAL/mono échouent avant
  correction et passent après ; les véritables modes mono sont conservés.
- Le diagnostic CPU conserve aussi les erreurs d'adresse et les fautes
  imbriquées. L'ancienne bannière de Cuddly accusait une sonde blitter du boot,
  sans rapport avec le plantage. Reset efface ce diagnostic.
- Supprimer F8 des raccourcis hôte : la touche rejoint le clavier Atari.
  Alt+Entrée reprend l'Atari depuis le menu borne et conserve ailleurs la
  bascule plein écran. Appui, répétition, relâchement et Ctrl+Alt+F vérifiés.
- Palier `full` réussi sur les médias disponibles, GUI incluse, Closure et
  NoCooper à zéro pixel d'écart ; mêmes médias absents que ci-dessous.
  Selftest : 613 OK, 0 FAIL ; 207 contrôles CPU/blitter et 399 contrôles
  machine/FDC/VBL passent. L'écart IACK MegaSTE reste à mesurer sur matériel.

## Préfetch après SR et retour F8 (2026-10-19, remplacé ci-dessus)

- 68000 : recharger les deux mots de préfetch après MOVE vers SR, selon la
  transcription du microcode matériel. L'ancien code relisait deux fois le
  second mot et conservait un opcode périmé. Deux régressions reproduites
  avant correction ; 203 contrôles CPU/blitter passent après correction.
  Les fenêtres CPU partagées MegaSTE à 16 MHz concordent, cache inclus.
  La latence IACK MFP reste à qualifier sur matériel.
- F8 ferme le menu borne et reprend directement l'Atari. Hors menu, il garde
  sa bascule bureau/borne ; Ctrl+Alt+F reste disponible pour cette bascule.
- Palier `full` réussi sur les médias disponibles, GUI comprise ; Closure
  et NoCooper : zéro pixel d'écart. Cubase Lite, diagnostic MegaSTE et quatre
  étalons pixel propriétaires restent non exécutés. Les 21 tests des
  comparateurs passent ; les callbacks F8 (menu, hors menu, relâchement,
  répétition) et Ctrl+Alt+F ont été vérifiés dans un harnais local.

## MegaSTE : cycles CPU internes après IACK (2026-10-19)

- Corriger la conversion d'horloge des quatre cycles internes après IACK :
  ils restent des cycles CPU à 16 MHz. Les attentes périphériques restent en
  cycles bus. MFP : 36 cycles CPU au lieu de 40 pour le bloc courant ; même
  séparation pour HBL/VBL, avec résultats à 8 MHz conservés.
- Deux échecs vidéo reproduits avant correction, zéro après ; 199 contrôles
  CPU/blitter sous ASan/UBSan. Le banc MegaSTE v3 contrôle aussi les 72 blocs
  IACK de chaque capture NeoST : huit configurations à 16 MHz échouent avant
  correction. Les 21 tests des comparateurs passent.
- L'alignement RAM masque ce gain dans les dates des douze copies mesurées.
  La qualification temporelle globale reste ouverte, sans compensation ajoutée
  pour rejoindre Hatari modifié. Détails : `docs/HATARI_MEGASTE_AUDIT.md`.
- Palier `full` réussi sur les médias disponibles, GUI 400 trames comprise.
  Cubase Lite, diagnostic MegaSTE et quatre étalons pixel propriétaires restent
  non exécutés faute de médias.

## Blitter : cohérence BUSY/GPU_DONE et validation matérielle (2026-10-19)

- Maintenir BUSY jusqu'à la restitution du bus et le changer avec GPU_DONE.
  NeoST exposait pendant quatre cycles BUSY=0 et une ligne MFP encore active.
  Quatre cas reproduisent le défaut avant correction (CPU 8/16 MHz, HOG/partagé).
- La sonde MegaSTE v2 refuse une IRQ pendant BUSY directement dans le handler,
  même si les comptes et les bornes semblent corrects. Les douze configurations
  NeoST passent ; le pin Hatari conserve dix échecs, dont six pièges IRQ/BUSY.
- Le vrai Atari prime dans les documents de référence ; la concordance Hatari
  ne suffit pas à valider un comportement. La garde BUSY s'appuie sur le manuel
  Atari du blitter. Les écarts temporels globaux restent à qualifier.

## MegaSTE : PRE_START et audit global blitter/IRQ (2026-10-19)

- Corriger le démarrage blitter à 16 MHz : cinq cycles bus depuis le callback
  médian de l'écriture CPU, au lieu de sept ; six à 8 MHz. Quatre échecs avant
  correction, zéro après, 127 contrôles CPU/blitter réussis sous ASan/UBSan.
- Nouveau banc `run_megaste_blitter_checks.py`, intégré à `full` : douze
  configurations HOG/partagé, ROM/RAM, 8/16 MHz et cache. Deux captures par
  cible, données et IRQ vérifiées, 64 mesures soumises à des bornes physiques.
  Les douze cas NeoST passent ; 18 tests des comparateurs réussissent.
- Audit indépendant du pin Hatari : cycles DMA non convertis à 16 MHz et IPL
  CPU périmé en mode partagé, confirmé aussi à 8 MHz. Dix cas canoniques
  échouent ; aucune référence temporelle n'en est tirée. Deux corrections
  diagnostiques isolées rétablissent les bornes, avec des écarts résiduels
  d'environ 12–24 cycles. Détails : `docs/HATARI_MEGASTE_AUDIT.md`.
- `full` passe sur les données disponibles, GUI 400 trames comprise ; Cubase
  Lite, diagnostic MegaSTE et quatre étalons pixel propriétaires restent absents.

## MegaSTE 16 MHz : bornes bus et cohérence cache/DMA (2026-10-19)

- Aligner les misses RAM au **début** du cycle CPU 16 MHz, avant SYNC(2),
  comme `wait_cpu_cycle_*_megaste_16` d'Hatari. Les quatre cycles CPU
  supplémentaires du bus RAM passent par `sync`, sans saut direct de l'horloge.
  Byte, word, long et write-through conservent leur largeur réelle dans le hook.
- Choisir hit/miss avant les cycles et conserver la valeur d'un hit déjà lu :
  une tranche blitter peut invalider le cache et remplacer la RAM pendant
  l'accès. Invalider le cache **avant** les cycles d'arbitrage du blitter,
  afin que les événements servis pendant ceux-ci ne voient pas un cache périmé.
- Nouveau banc libre `run_megaste_bus_oracle.py` : **11 sondes**, 64 mesures
  après huit échauffements, données vérifiées. Égalité exacte contre deux
  captures Hatari identiques ; intervalles CPU 16 MHz divisés par deux pour
  comparer aux cycles bus 8 MHz de NeoST. Références publiques, intégrées au
  palier `full` et à la CI oracle, sans IRQ ni DMA dans ces sondes CPU/cache.
- **95 contrôles** CPU/blitter réussis sous ASan/UBSan, dont les quatre phases
  RAM, les voies byte/word/long, le write-through et le hit chevauchant la DMA.
  Le mutant rétablissant l'ancien alignement/relecture échoue neuf fois ; celui
  invalidant le cache après l'arbitrage échoue une fois. Quatorze tests des
  comparateurs réussis, incluant refus d'un cycle d'écart et du facteur deux.
- Palier `full` vert : 613 verdicts logiques, 17 sondes temporelles STE conservées,
  11 sondes MegaSTE, étalons disponibles et GUI 400 trames. Cubase Lite,
  diagnostic MegaSTE et quatre étalons pixel propriétaires non exécutés faute
  de médias. La comparaison temporelle globale blitter/IRQ à 16 MHz reste
  ouverte : les prototypes Hatari ont produit des IRQ supplémentaires et une
  incompatibilité de domaine temporel DMA à examiner, aucune exception admise.

## Blitter RAM et HOG : résidu pixel BL5 clos (2026-10-19)

- **68 → 0 pixel** contre Hatari sur `blitter_timer` : les 100 valeurs TADR
  et les données copiées concordent. Le hook avant accès reçoit l'adresse de
  chaque mot et aligne le début du cycle RAM, avant SYNC(2). L'alignement au
  callback médian ajoutait une attente après une tranche blitter ; les traces
  isolaient quatre cycles supplémentaires par copie. Aucune compensation ajoutée.
- HOG passe par PRE_START comme le partagé : reprise sous-instruction, verrou
  TAS et recouvrement CPU communs. Le budget reste illimité jusqu'à la fin du
  transfert. Le banc de puce nue avec Scheduler attend désormais cette échéance.
- `blitter_timer` promu en **oracle** : PNG produit par Hatari au pin f0736b24,
  ancien snapshot retiré, deux captures Hatari identiques et redérivation des
  deux étalons blitter réussie à zéro pixel.
- Banc temporel étendu de 12 à **17 sondes** : HOG MULU, démarrage TAS dans les
  deux modes et mêmes programmes exécutés en RAM ST. Fin observée à +4 cycles,
  IRQ à +2 en ROM / +4 en RAM, travail CPU identique ; bornes ±4 conservées.
  Dix tests du comparateur et 66 contrôles TAS/reprise sous ASan/UBSan réussis.
  Un mutant rétablissant l'alignement médian échoue sur la sonde RAM (+8 cycles,
  borne ±4), ce qui vérifie le garde-fou contre cette régression.
  Palier `full` réussi : 613 verdicts logiques, étalons disponibles et boot GUI
  400 trames. Cubase Lite, diagnostic MegaSTE et quatre étalons pixel propriétaires
  non exécutés faute de médias. MegaSTE 16 MHz/cache reste à qualifier.

## Blitter partagé : reprise CPU, bornes bus et traces strictes (2026-10-19)

- L'écart synthétique partagé **+60 cycles / IRQ +42 / trois tours CPU** est
  corrigé. Cinq sondes blitter (HOG, partagé 16×1/8/16 mots et MULU), 64 copies
  chacune : fin observée **+4 cycles**, IRQ **+2**, travail CPU identique à
  Hatari. Douze sondes au total passent la même politique stricte par défaut,
  sans exception KNOWN et sans décalage ajouté aux références Hatari.
- PRE_START est servi pendant l'instruction, par un dispatch ciblé du blitter.
  Hooks Moira avant/après chaque cycle bus, exclusion de l'accès pendant lequel
  la tranche a commencé, recouvrement CPU interne jusqu'au prochain accès.
  Traduction du callback d'écriture placé au milieu du cycle Moira (deux cycles
  déjà consommés). GPU_DONE émis après restitution du bus. Le rebase préserve
  le dispatch DMA par accès de BL4 sans double facturation du quantum.
- Verrou TAS mémoire explicite, libéré avant préfetch et sur exception ; le
  helper PRE_START ne sert pas les autres sources, la DMA les sert à son rythme
  par accès comme auparavant. Le crédit CPU/blitter est sauvegardé en **v49**,
  avec rejet explicite des v48 et antérieures. Test réel TAS D0 → snapshot →
  BRA ; le mutant sans sauvegarde de crédit perd deux cycles et échoue.
- Trace émise par `willExecute`, avant l'instruction réelle. L'ancien appel
  après `execute()` créait de fausses entrées sur IRQ/STOP et comptait parfois
  deux fois un PC au retour de RTE. Registres, dates et compteurs décrivent
  désormais les instructions réellement exécutées.
- Étalon pixel `blitter_timer` : comparaison contemporaine, ancienne référence
  **259 px** contre Hatari, nouvelle capture **68 px** (33 lignes TADR, un tick,
  données copiées identiques). Deux oracles successifs identiques à zéro pixel.
  Snapshot NeoST reposé avec cette justification ; résidu BL5 pixel et
  recouvrement du chemin HOG encore ouverts, aucune promotion en oracle.
- Validation : douze sondes Hatari strictes, dix tests du comparateur et
  33 contrôles blitter sous ASan/UBSan réussis. Palier `full` vert sur les
  données disponibles ; Cubase Lite, diagnostic MegaSTE et quatre étalons
  pixel propriétaires non exécutés faute de médias redistribuables.

## Horodatage MFP clarifié, sondes vidéo/FDC/blitter ajoutées (2026-10-19)

- **Les 38 cycles initiaux MFP étaient un artefact d'horodatage.** Le compteur
  Moira inclut les 40 cycles de reset, hors Scheduler, puis le rebase IACK
  absorbe cette différence. Une soustraction armement→première IRQ traversait
  deux repères. `Tracer` utilise désormais `Cpu68k::traceClockNow`, dans le
  domaine Scheduler. Aucun changement du timing matériel des timers : écart
  réel mesuré de 2 cycles sur les quatre sondes, borne ramenée de 40 à 4.
- **Timer B événement vidéo** : 256 IRQ sur les fronts DE, après deux VBL de
  stabilisation PAL. Phase identique à Hatari, première IRQ à +2 cycles.
- **DMA FDC** : lecture physique d'un secteur synthétique de 512 octets,
  32 rafales de 16 octets, contrôle intégral des données/statut WD1772 et
  IRQ de fin. Dates des rafales et travail CPU entre elles identiques à Hatari ;
  dernière rafale→IRQ à −2 cycles. Borne de poll 24 cycles, IRQ 4 cycles,
  compte des tours CPU exact pour détecter aussi une perte du stall.
- **Blitter** : 64 copies 16×8 mots HOG et partagées, après huit échauffements,
  vérification des données, durée, IRQ GPIP3 et tours de poll CPU. HOG à
  +4 cycles (IRQ +2) ; partagé à **+60 cycles, IRQ +42, trois tours CPU de plus**.
  Ce résidu BL5 est affiché **KNOWN**, avec une garde séparée précise ;
  `--strict` le refuse. Sa cause reste ouverte, sans calage matériel.
- Neuf sondes, références Hatari au pin vérifiées par deux captures identiques,
  schéma de références v2, empreintes FDC/blitter/disquette synthétique ajoutées.
- Validation : dix tests du comparateur, redérivation oracle et palier `full`
  réussis selon la politique **KNOWN** documentée ; `--strict` échoue bien sur
  le seul cas blitter partagé. 613 verdicts logiques verts, cycle-bench inchangé,
  étalons pixel disponibles à 0 différence et boot GUI réussi. Cubase Lite et
  diagnostic MegaSTE sautés faute de données propriétaires.

## Références temporelles Hatari : timers et son DMA STE (2026-10-19)

- Cinq cartouches synthétiques libres, pré-TOS : timers MFP A/B/C/D avec
  prescalers différents et son DMA STE répétitif (fin de tampon → TAI).
  Référence : Hatari `f0736b24`, CPU cycle-exact à 8 MHz, EmuTOS 256 Ko FR.
- 256 entrées IRQ par sonde après 32 interruptions de stabilisation : période
  dominante, phase cumulée et première IRQ depuis l'armement. Résolution
  explicitement bornée à 4 cycles pour les timers et 512 pour le son DMA ;
  démarrage MFP avec écart mesuré de 38 cycles, borne séparée de 40 cycles.
- Références générées uniquement depuis deux captures Hatari identiques ;
  empreintes des cartouches, de la ROM et des sources Hatari enregistrées.
  Contrôle NeoST au palier `full`, redérivation non destructive en CI oracle.
- Comparateur éprouvé par mutations (IRQ perdue, dérive lente, première IRQ
  retardée) et traces incomplètes ; `trace_diff --periods` refuse un repère absent.
  DMA disquette et contention blitter restent hors de ce banc.
- Validation : cinq sondes (1 280 entrées IRQ) vertes en redérivation Hatari,
  sept tests du comparateur réussis et palier `full` réussi, avec les étapes
  Cubase Lite et diagnostic MegaSTE sautées faute de données propriétaires.

## Reprise GEMDOS HD et souris Desktop (2026-10-19)

- **A13** : handles GEMDOS restaurés avec leur numéro, mode, basepage,
  position et Fforce ; chemins courants, caches de recherches DTA et suivi
  Pexec également repris. Réouverture sans troncature, y compris Fcreate.
  Fichiers ouverts vérifiés par taille/horodatage, montage identique exigé,
  chemins confinés. Descripteurs préparés puis remplacés en une fois après
  validation de tout l'état ; échec = RAM/puces/handles courants conservés.
  Save échoué signalé au GUI et au serveur, ancien slot serveur conservé.
- **Souris Desktop** : option Input `Desktop mouse (GEM, no capture)`,
  persistée (`desktop_mouse=1`). Repérage unique du tableau ABI Line-A en
  RAM, sans adresse propre à un TOS ni écriture directe de ses variables.
  Coordonnées tenant compte du zoom, des UV, des bordures et de la courbure
  CRT ; retour de position GEM et paquets IKBD pour l'alignement. Clics mis
  en file à leur position, relâchement hors image, annulation à la perte de
  focus et aux changements de mode. Capture relative toujours disponible.
- **Format v48** : état GEMDOS ajouté en fin de flux ; v47 et antérieurs
  refusés explicitement. Le contenu des fichiers hôtes reste hors snapshot :
  une modification des fichiers ouverts empêche de reprendre l'ancien état.
- **Validation ciblée** : reprise dans une instance neuve, handles réutilisés,
  modes rb/rb+/wb+, Fforce, DTA, Pexec, fichier absent/modifié et rollback tardif ;
  géométrie et clics, pilote EmuTOS réel couleur/mono. Probe GUI isolée réussie :
  dessin/hover, callbacks GLFW, position GEM, curseur non capturé et relâchement
  hors image. Source ABI : EmuTOS `bios/lineavars.S`, `vdi/vdi_asm.S`.
- **Validation finale** : 81 contrôles GEMDOS et 64 souris, tous verts sous
  ASan/UBSan avec Machine/GemdosHd instrumentés. Compilation et 613 verdicts
  logiques réussis ; palier `full` vert, dont 22 références pixel inchangées
  et démarrage GUI. Véritable état v47 antérieur refusé explicitement.
  Quatre étalons propriétaires, Cubase Lite et diagnostic MegaSTE sautés
  faute de données locales. Ancres, chiffres, inventaire des variables et diff verts.

## IRQ clavier : échéance série conservée jusqu’au MFP (2026-10-19)

- **Datation** : GPIP4 suit désormais le cycle TDR→TSR et le stop RX,
  au lieu du cycle tardif de dispatch. Un accès CR/TDR rattrapant plusieurs
  bits publie l’IRQ TX dès le START ; le délai MFP de quatre cycles part
  de ce front. AER/DDR et OU câblé avec MIDI conservés ; CR/RDR restent
  datés au cycle de l’accès CPU. Aucun changement de format v47.
- **Banc ciblé** : 77 contrôles, dix échecs avant correction, zéro après
  sous ASan/UBSan avec IKBD et MFP instrumentés. RX/TX, retards 0/1/3/4/40,
  rattrapages MMIO, MIDI, DDR, AER et changements CR exercés.
- **Régression** : 14 bancs IKBD instrumentés, 6 655 contrôles verts ;
  compilation et 610 verdicts logiques réussis. Véritable état v47 antérieur
  chargé puis réécrit byte-identique. Omission de classement de
  `NEOST_KBD_TRACE` réparée dans `tools/env_locks.json` ; contrôle dédié vert.
- **Validation finale** : palier `full` réussi après correction de l’inventaire,
  dont 22 références pixel inchangées et démarrage GUI. Quatre étalons
  propriétaires, Cubase Lite et diagnostic MegaSTE sautés faute de données.
  Ancres, chiffres et diff vérifiés.

## Trace clavier permanente (2026-10-19)

- **`NEOST_KBD_TRACE=1`** : journal stderr daté en cycles bus, des scancodes
  hôtes aux lectures RDR. Inclut CR/TDR, octets SCI et commandes complètes,
  mise en file firmware, rejets, overruns, stop SCI invalide et resets.
  Échéances théoriques conservées dans les callbacks série tardifs ; aucun
  journal par bit ni à chaque scrutation SR. Anciens diagnostics conservés.
- **Usage** documenté dans `DEV.md` ; souhait retiré de `TODO.md`.
  Variable classée comme trace dans `tools/env_locks.json` (complété dans le
  lot IRQ clavier). Aucun champ émulé ni format de sauvegarde modifié.
- **Validation** : compilation réussie ; 609 verdicts logiques verts avec
  trace désactivée puis activée, dont rejets, overruns et stop SCI invalide.
  État complet et image byte-identiques avec/sans trace depuis un snapshot
  commun. Comparaisons pixel disponibles réussies ; démarrage GUI bloqué
  par le sandbox macOS : instance arrêtée, même contrôle GUI rejoué hors
  sandbox avec succès (400 trames, capture non uniforme). Quatre étalons
  propriétaires, Cubase Lite et diagnostic MegaSTE sautés faute de données.

## Transit CPU→SCI interrompu par un reset (2026-10-19)

- **Réception reconstruite** : progression des bits du TSR ACIA conservée,
  SCI remis en attente de start, prochain front réancré au reset. Un zéro
  du fragment peut devenir un nouveau start ; huit données puis un stop
  valide livrent l’octet réassemblé. Stop nul rejeté, bits de repos MARK et
  TDR suivant pris en compte, conformément aux automates Hatari.
- **Ordonnancement** : rattrapage local des bits, événements aux frontières
  utiles sans callback permanent par bit. Effets firmware datés au stop SCI,
  y compris lors d’un accès CPU ou dispatch tardif ; priorité conservée aux
  échéances firmware déjà en cours. Tranche bornée au /64 8N1.
- **États v47** : progression TX et assemblage SCI sauvegardés ; anciens
  états refusés explicitement. Registres ACIA et TDR conservés au reset.
- **Validation ciblée** : neuf échecs sur treize observations fonctionnelles
  avant correction. Nouveau banc de 6 017 contrôles verts : oracle SCI,
  effets des commandes reconstruites, snapshots DATA/STOP, resets répétés et
  rattrapage tardif. Treize bancs IKBD, soit 6 578 contrôles, passent sous
  ASan/UBSan avec Ikbd/Mfp instrumentés. Revue indépendante sans défaut restant.
- **Validation finale** : compilation et 609 verdicts logiques réussis ; tous
  les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE v47 identique ; véritable
  état v46 antérieur refusé explicitement. Quatre étalons propriétaires,
  Cubase Lite et diagnostic Mega STE sautés faute de données locales.
  Ancres, chiffres et diff vérifiés.

## Fidélité matérielle, suite : registres ACIA au reset clavier (2026-10-19)

- **Reset matériel IKBD** : registres CR/SR/RDR, erreurs, TIE, TDR/TSR et
  initialisation du diviseur ACIA conservés, conformément à ACIA_Reset Hatari.
  SCI sortant annulé séparément, puis boot ROM ; causes IRQ republiées après
  reset du MFP. L’ancienne remise à zéro des registres ACIA était incorrecte.
- **Portée** : échéance TX existante conservée dans le modèle caractère.
  Réancrage du timer ACIA et réception physique du fragment CPU→SCI engagé
  restent ouverts ; aucune conformité globale du reset série revendiquée.
- **Validation ciblée** : nouveau banc de 30 contrôles, douze échecs avant,
  zéro après. Douze bancs IKBD, 561 contrôles verts sous ASan/UBSan avec
  Ikbd/Mfp instrumentés. Deux anciennes assertions exigeant l’annulation TX
  et la restauration TDRE corrigées ; aucune autre attente modifiée.
- **États v46 conservés** : aucun nouveau champ ni format.
- **Validation finale** : revue indépendante sans défaut concret, compilation
  et 608 verdicts logiques réussis ; tous les paliers disponibles de `--tier full`
  passent, dont 22 étalons pixel inchangés et démarrage GUI. Aller-retour Mega
  STE identique et véritable état v46 antérieur accepté. Quatre étalons
  propriétaires, Cubase Lite et diagnostic Mega STE sautés faute de données.
  Ancres, chiffres et diff vérifiés.

## Fidélité matérielle, suite : CRC READ ADDRESS et initialisation ACIA clavier (2026-10-19)

- **READ ADDRESS** : erreur CRC ID publiée après le sixième octet transféré,
  avant completion/IRQ. CRC de données seul exclu ; FIFO, registre secteur et
  délais conservés. Correction selon WD1772/MAME, Hatari partageant l’omission.
- **IKBD** : sortie firmware rejetée avant initialisation effective du diviseur
  ACIA, sans conserver octet ni délai global. CR00 identique initial ne l’arme
  pas ; master reset conserve l’initialisation. Aucun ancien banc adapté.
  Formats physiques hors /64 8N1 et conservation CR/SR/pipeline au reset
  matériel restent ouverts ; ancienne affirmation de conformité CR/SR corrigée.
- **États v46** : booléen d’initialisation sauvegardé après le contrôle ACIA ;
  anciens états refusés explicitement, sans migration implicite.
- **Validation ciblée** : READ ADDRESS 17 contrôles, trois échecs avant puis
  zéro ; IKBD 22 contrôles, onze échecs avant puis zéro. Totaux instrumentés
  ASan/UBSan : 1 593 contrôles FDC/STX et 531 IKBD, tous verts. Revue indépendante
  des deux correctifs sans défaut concret.
- **Validation finale** : compilation et 607 verdicts logiques réussis ; tous
  les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE v46 identique ; véritable
  état v45 antérieur refusé avec diagnostic de version. Quatre étalons
  propriétaires, Cubase Lite et diagnostic Mega STE sautés faute de données.
  Ancres, chiffres et diff vérifiés.

## Fidélité matérielle, suite : champs STX traversant l’index (2026-10-19)

- **READ TRACK circulaire** : fusion des overlays SECT lorsque ID, DAM,
  données ou CRC traversent la fin d’un dump complet. Ancre validée dans le
  dump avant modulo, parcours et CRC dans l’ordre circulaire, enregistrement
  strictement inférieur à un tour. Collisions physiques et collisions en
  chaîne rejetées avant application ; voisin indépendant, octets extérieurs,
  image source, longueur et timings conservés.
- **Dumps tronqués** : comparer taille annoncée et taille écrêtée ; refuser
  le franchissement d’une fin artificielle, sans perdre les fusions contiguës.
  Header, recherche IDAM et recherche DAM sont bornés au bout physique dans
  ce cas. Témoin discriminant avec DAM isolée au début et champ valide en fin.
  Synchronisation non nulle, fuzzy, CRC discordants et associations ambiguës
  restent exclus ; aucune formule SyncPos inventée ni moteur MFM général.
- **Validation ciblée** : 319 contrôles, 24 échecs avant et zéro après
  sous ASan/UBSan. Retirer la borne du scan écrêté provoque quatre échecs ;
  supprimer la distinction de fin artificielle en provoque huit. Quatorze
  bancs FDC/STX, soit 1 576 contrôles, verts avec Fdc/StxImage instrumentés.
  Deux revues indépendantes sans défaut concret après correction des bornes.
- **États v45 conservés** : aucun champ ni format ajouté ; tampon préparé
  au même stade avant DMA et sérialisé comme auparavant. Contenu média hors
  état, sans retour en arrière ; métadonnée NDAM et anciens fichiers conservés.
- **Validation finale** : compilation et 605 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : READ TRACK STX après écriture de secteur (2026-10-19)

- **Fusion locale SECT** : READ TRACK utilise une copie de l’image de piste
  décodée, puis applique DAM/données/CRC des overlays identifiés sans ambiguïté.
  L’image d’origine, les octets extérieurs, les ID/CRC voisins, les gaps, la
  longueur et les timings restent préservés. Extension NeoST au-delà du
  retour brut d’Hatari, sans reconstruction globale ni moteur MFM général.
- **Conditions conservatrices** : synchronisation zéro, position alignée,
  ID exact avec CRC valide, DAM unique avant le prochain IDAM, données et CRC
  d’origine concordants, champ complet et contigu. Fuzzy, décalages, wraps,
  troncatures et associations ambiguës restent inchangés. Remplacements
  candidats se chevauchant rejetés avant application ; cible refusée sans
  bloquer une zone indépendante.
- **Banc public** : 154 contrôles, 13 échecs avant et zéro après sous
  ASan/UBSan avec Fdc/StxImage instrumentés. Dump de 6 272 octets comparé
  intégralement avec adresse DMA, écritures A8/A9, voisin et gaps, remontage,
  témoins de refus et overlay indépendant. Treize bancs FDC/STX, soit
  1 257 contrôles, verts sous ASan/UBSan. Deux revues sans défaut concret.
- **États v45 conservés** : aucun champ ni format ajouté. La copie est
  préparée au RUN_RT_INDEX dans le tampon déjà sauvegardé, avant le DMA ;
  les médias et overlays restent hors état. Invalidation des overlays après
  WRITE TRACK conservée.
- **Validation finale** : compilation et 604 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : WRITE SECTOR STX normal ou supprimé (2026-10-19)

- **Choix A8/A9** : bit0 de la commande engagée choisit FB normal ou F8
  supprimé. Marque stockée dans l’overlay SECT et restituée dans RECTYPE,
  READ TRACK reconstruit et son CRC. A9→A8→A9 remplace la métadonnée d’un
  overlay existant ; commande opposée pendant DMA ignorée selon le modèle
  WD1772. Référence MAME `wd_fdc.cpp`, WRITE_BYTE_DONE.
- **Persistance** : extension optionnelle de cinq octets `NDAM` + marque
  après les données SECT, longueur ajustée, en-tête .wd1772 v1.0 conservé.
  Émise seulement pour F8 ; ancien SECT sans extension = FB. Tag inconnu,
  extension incomplète ou marque invalide ignorés avec bornage du bloc.
  Selon le lecteur Hatari, les données restent lisibles mais la métadonnée
  est ignorée ; une réécriture par Hatari/ancien NeoST peut la perdre.
- **Validation ciblée** : banc de 226 contrôles, 30 échecs avant et zéro
  après sous ASan/UBSan. Douze bancs FDC/STX, soit 1 103 contrôles, verts
  avec Fdc/StxImage instrumentés. Revue indépendante du format et de la commande
  engagée sans défaut concret.
- **États v45 conservés** : aucun nouveau champ d’archive. La commande et
  sa phase DMA sont sauvegardées ; les images et overlays restent hors état,
  sans retour en arrière du contenu média. Le test restaure une commande
  A9 interrompue avec le même média monté. READ TRACK d’un dump MFM brut
  reste sans fusion SECT ; ST/MSA/DIM sans DAM persistante, pas de moteur
  MFM ajouté. Refus WRITE sur secteur CRC inchangé.
- **Validation finale** : compilation et 603 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : réécriture normale d’un secteur STX supprimé (2026-10-19)

- **STX WRITE SECTOR normal** : un overlay SECT impose la marque FB au
  statut READ SECTOR (RECTYPE effacé) et au READ TRACK reconstruit, même
  lorsque la source/TRCK portait F8. CRC de la piste reconstruite régénérée
  sur FB. Le statut source reste intact : anciens états v45, snapshots et
  .wd1772 conservés sans nouveau champ ni format. Banc : 56 contrôles,
  neuf échecs avant et zéro après. Onze bancs FDC/STX, soit 877 contrôles,
  verts sous ASan/UBSan avec Fdc/StxImage instrumentés.
- **Portée** : correction du modèle WRITE normal existant selon MAME
  `wd_fdc.cpp` (DAM FB pour commande normale) ; choix A9 supprimé toujours
  hors modèle. Refus WRITE sur CRC inchangé. READ TRACK d’un dump MFM
  brut reste sans fusion SECT, seule la reconstruction est corrigée.
  Revue indépendante sans défaut concret.
- **Audits SCC et DMA son** : aucun nouvel écart démontré dans les chemins
  ciblés WR0/WR1/RX/reset et FIFO/trame/XSINT/registres/Microwire. Aucun
  patch supplémentaire ni banc redondant ajouté pour ces composants.
- **Validation finale** : compilation et 602 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : pistes STX, Error Reset et octets Microwire (2026-10-19)

- **STX WRITE TRACK** : marque de secteur supprimé F8 conservée dans le
  statut RECTYPE et dans READ TRACK reconstruit, avec CRC régénérée sur la
  marque choisie. Snapshot et fichier compagnon .wd1772 préservés. Extension
  de réinterprétation NeoST : Hatari restitue le flag en READ SECTOR mais
  reconstruit encore FB en READ TRACK ; aucun flux physique exact revendiqué.
  Banc : 52 contrôles, neuf échecs avant et zéro après. Dix bancs FDC/STX,
  soit 821 contrôles, verts sous ASan/UBSan avec Fdc/StxImage instrumentés.
- **SCC First et Error Reset** : le retrait du premier caractère en erreur
  efface son IP, sans le transmettre au suivant. Enable Next explicite et
  lecture verrouillée sans retrait conservés. UM0109 p.47/p.142.
  Banc : 106 contrôles, 20 échecs avant et zéro après ; ensemble des 32 bancs
  SCC ciblés réussi sous ASan/UBSan.
- **Microwire DATA octet** : fusion avec la donnée visible décalée, sans
  ressusciter l’autre octet d’une ancienne commande terminée. Commande LMC
  effective vérifiée avec et sans Scheduler ; staging mot/long, déclenchement
  octet haut isolé, rejet occupé et rattrapage tardif préservés.
  Banc : 22 contrôles, 11 échecs avant et zéro après ; quatre bancs DMA,
  soit 329 contrôles, verts sous ASan/UBSan avec DmaSound/Bus/Cpu68k instrumentés.
- **États v45 conservés** : aucun champ ni format compagnon ajouté.
  Revue croisée des trois correctifs sans défaut. Dernière mention périmée
  de filtres RBJ/HPF mal placé rectifiée dans le mapping : filtres Savinkoff
  et routage déjà présents, aucun nouveau port de filtre.
- **Validation finale** : compilation et 601 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : capacité ACSI et verrou RX SCC (2026-10-19)

- **ACSI au montage** : refus des images dépassant UINT32_MAX secteurs
  de 512 octets avant conversion, au lieu de tronquer la taille. Maximum
  représentable : 2 Tio moins 512 octets. Limite des compteurs NeoST,
  sans nouvelle limite matérielle revendiquée. Boîtier UltraSatan conservé
  sans carte après refus. Banc sparse POSIX : 39 contrôles, 11 échecs avant
  et zéro après, sans allocation de blocs de données ; Windows/FS non sparse
  sautés. Six bancs ACSI, soit 301 contrôles, verts sous ASan/UBSan ciblés.
- **SCC WR1** : transition First/Special ↔ Special Only conserve le verrou
  d’erreur et l’IP spécial déjà acquis. Error Reset libère le caractère ;
  modes Disabled/All inchangés. UM0109 p.146 et MAME. Banc : 56 contrôles,
  six échecs avant et zéro après ; ensemble des 31 bancs SCC ciblés
  réussi sous ASan/UBSan.
- **États v45 conservés** : aucun champ ajouté. Revue indépendante des
  deux correctifs sans défaut. Audit MFP/RTC conforme dans le périmètre
  examiné ; candidat RTC pair réfuté par le filtre existant `claimsRtc`,
  aucun changement de ces composants.
- **Validation finale** : compilation et 598 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : bornes ACSI et IRQ RX/GPIP (2026-10-19)

- **ACSI READ/WRITE** : compte comparé sans conversion signée aux secteurs
  restants ; début d’image de plus de 1 Tio accessible, borne stricte de fin
  conservée. Deux comparaisons corrigées, aucun élargissement de compteur.
  Banc : 88 contrôles, 22 échecs avant et zéro après. Image sparse logique
  1 Tio + 2 Ko, occupation physique finale 8 Ko ; sonde préalable des trous
  et nettoyage automatique. Banc sauté sous Windows ou FS non sparse.
  Cinq bancs ACSI, soit 263 contrôles, réussis sous ASan/UBSan ciblés.
- **SCC RX All/Special** : FIFO vide efface IP/IRQ même si RR1 conserve
  une erreur collante. Le prochain caractère reste spécial jusqu’à Error Reset ;
  modes First/Special verrouillés conservés. UM0109 p.47–48/p.179 et MAME.
  Banc : 48 contrôles, 12 échecs avant et zéro après ; ensemble des 30 bancs
  SCC ciblés réussi sous ASan/UBSan.
- **GPIP7** : XSINT passe par la composition complète du niveau avant
  détection de front. Bouton Multiface maintenant la pin basse : plus d’IRQ
  parasite ; DDR/AER et transitions après libération préservés. Pas de nouveau
  modèle électrique. Banc : 82 contrôles, quatre échecs avant et zéro après ;
  18 bancs MFP, soit 8 746 contrôles, réussis sous ASan/UBSan.
- **États v45 conservés** : aucun nouveau champ. Revue croisée des trois
  corrections sans défaut. Datation AER à deux cycles différée faute de
  qualification primaire suffisante. Anciennes mentions de hook RESET et
  de transit/réponses IKBD absents rectifiées dans le mapping : déjà portés,
  aucun nouveau changement de ces composants.
- **Validation finale** : compilation et 596 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v45 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : destination ACSI, reset blitter et lectures SCC (2026-10-19)

- **ACSI WRITE différé** : cible et secteur engagés conservés lorsque le
  paquet suivant sélectionne une autre cible avant ouverture DMA. Supprime
  une corruption reproduite de la mauvaise image disque. Destination normale
  ou UltraSatan figée ; échec de seek sans écriture au curseur résiduel.
  Banc public MMIO : 61 contrôles, dix échecs avant et zéro après sous
  ASan/UBSan, avec deux petites images, voisins, DMA/IRQ, UltraSatan et
  snapshot en vol. Quatre bancs ACSI ciblés, soit 175 contrôles, réussis.
  Revue indépendante sans défaut.
- **Blitter** : reset chaud conserve les seize mots halftone et le pipeline
  source, conformément à Hatari ; transfert annulé et commandes réinitialisées.
  Initialisation froide déterministe NeoST conservée, aucune nouvelle preuve
  power-on matérielle. Banc : 22 contrôles, 18 échecs avant et zéro après ;
  quatre bancs ciblés, soit 518 contrôles, verts sous ASan/UBSan.
- **SCC Z85C30** : WR7’ D6 donne les cinq lectures étendues des registres
  WR3/4/5/7’/10 via RR9/4/5/14/11, sans consommer RX ni IRQ. WR15 D0 ne
  sélectionne que les écritures WR7’. Texte spécifique UM0109 p.157–158 retenu
  malgré l’en-tête général ambigu sur D2 ; aucun autre feature WR7’ ajouté.
  Banc : 121 contrôles, 67 échecs avant et zéro après ; 29 bancs SCC ciblés
  réussis sous ASan/UBSan. Revue croisée conforme.
- **États v45** : ajout de la cible et du LBA du WRITE ACSI différé, huit
  octets. Anciens états v44 explicitement refusés pour éviter une reprise
  avec destination de transfert incorrecte.
- **Validation finale** : compilation et 593 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE v45 identique et véritable
  état v44 antérieur explicitement refusé. Quatre étalons propriétaires,
  Cubase Lite et diagnostic Mega STE sautés faute de données locales.
  Ancres, chiffres et diff vérifiés.


## Fidélité matérielle, suite : contrôle BRG et miroirs du Bus (2026-10-19)

- **SCC WR14** : modifier seulement les bits D1..0 BRG conserve l’Auto
  Echo RX direct RTxC/TRxC ; autres changements WR14 et RX BRG/DPLL gardent
  leur invalidation. Une trame écho interrompue par arrêt BRG ne redevient
  plus intacte à la reprise ; prochain caractère capturé normalement. Durée
  de reprise abstraite inchangée, aucun moteur bit à bit. Banc : 106 contrôles,
  56 échecs avant et zéro après ; ensemble des 28 bancs SCC ciblés réussi
  sous ASan/UBSan. Référence Zilog UM0109 p.166/p.172.
- **API Bus** : masque 24 bits avant raccourcis blitter atomiques mot/long.
  Miroirs préservant contrôle/skew simultanés, largeur MMIO restaurée et
  rebouclage en RAM. Défaut démontré pour l’API Bus directe et les outils :
  Moira masquait déjà chaque accès CPU, aucun nouveau défaut CPU revendiqué.
  Banc : 68 contrôles, 29 échecs avant et zéro après ; quatre bancs ciblés,
  soit 859 contrôles, verts sous ASan/UBSan avec Bus/Blitter/Cpu68k instrumentés.
  Revue croisée sans défaut.
- **États v44 conservés** : aucun champ ajouté. Audit IKBD conforme dans
  le périmètre commandes/rapports/modes/FIFO examiné ; aucun changement IKBD.
- **Validation finale** : compilation et 590 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : rattrapage Microwire et écho RX direct (2026-10-19)

- **Microwire** : retard consommé sur la grille d’origine de huit cycles,
  au plus seize fronts. Data/Mask sont actualisés avant accès MMIO ; une
  écriture après fin physique est acceptée, pendant transfert elle reste
  ignorée. Départ depuis liveNow+8, mot haut/bas préservé, commande décodée
  une seule fois après les seize pas selon le modèle Hatari. Aucun dispatch
  global ajouté. Banc : 51 contrôles, 31 échecs avant et zéro après sous
  ASan/UBSan ciblés. Trois bancs DMA, soit 307 contrôles, et deux bancs PSG
  réussis avec DmaSound/YM2149/Bus/Cpu68k et les tests instrumentés.
- **SCC WR12/13** : régler TC du BRG conserve l’Auto Echo RX engagé
  lorsque RX utilise RTxC/TRxC directs. Invalidation BRG/DPLL conservée,
  cadence du BRG et Zero Count inchangée. Référence Zilog UM0109 p.166–168.
  Banc : 72 contrôles, 32 échecs avant et zéro après ; ensemble des 27 bancs
  SCC ciblés réussi sous ASan/UBSan.
- **Documentation audio** : anciennes mentions de signe LMC manquant,
  shelves RBJ et HPF sur le seul YM rectifiées. Signe DMA négatif, shelves
  Savinkoff premier ordre et HPF du mélange STE étaient déjà présents ;
  aucun nouveau changement de ces filtres ni de leur routage.
- **États v44 conservés** : aucun champ ajouté. Revue croisée Microwire
  sans défaut ; audits RTC/SCU/StePads sans nouveau défaut confirmé, aucun
  correctif sur ces composants.
- **Validation finale** : compilation et 588 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : IRQ MIDI, horloge TX et registres RTC (2026-10-19)

- **SCC WR11** : changer uniquement la source d’horloge TX D4..3 conserve
  l’Auto Echo RX engagé. Source et cadence RX indépendantes, vrais changements
  RX toujours invalidants. Référence Zilog UM0109 p.166–167 ; aucun moteur
  DPLL ajouté. Banc : 198 contrôles, 96 échecs avant et zéro après ; ensemble
  des 26 bancs SCC ciblés réussi sous ASan/UBSan.
- **RTC TEST/RESET** : Eh/Fh en écriture seule selon Ricoh EK-086-9908 p.7.
  Les lectures ne relisent plus les commandes ; zéro selon la convention
  MAME, sans mesure des bits flottants sur matériel. Commandes RESET, phase
  et alarmes inchangées ; aucun mode d’inspection TEST inventé. Banc : 45
  contrôles, 33 échecs avant et zéro après. Six bancs RTC, soit 798 contrôles,
  réussis sous ASan/UBSan intégral ciblé.
- **IRQ MIDI→MFP** : RX hôte cadencé à son échéance, TDR→TSR au front
  de chargement et bouclage au dernier stop. Le délai MFP de quatre cycles
  commence au front série, sans être décalé par le retard du callback. Setter daté
  via le détecteur GPIP commun, sans contourner AER/DDR ou le clavier partagé.
  CR/RDR et autres setters gardent leur date d’accès. Banc public : 59 contrôles,
  neuf échecs avant et zéro après sous ASan/UBSan ciblés. Revue croisée sans
  défaut ; aucun changement du dispatch CPU.
  Ensemble de 26 bancs MIDI/MFP, soit 9 342 contrôles, réussi sous
  ASan/UBSan avec MidiAcia.cpp et Mfp.cpp instrumentés.
- **États v44 conservés** : aucun champ ajouté ; anciens octets TEST/RESET
  gardés dans l’archive. Revues primaires et bancs publics avant/après.
- **Validation finale** : compilation et 586 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : durée RX et stops TX du SCC (2026-10-19)

- **RX asynchrone SCC** : un seul stop vérifié, indépendamment du choix
  1/1,5/2 stops dans WR4 pour TX. Les délais et IRQ de réception hôte ne
  s’allongent plus avec les stops émis. TX conserve ses durées programmées.
  Référence Zilog UM0109 p.93 et p.151 ; le transport d’octets ne fournit
  aucun gap ni nombre de stops physiques du périphérique source.
- **Auto Echo** : octets RX huit bits sans parité admis avec les trois
  sélecteurs de stops TX. Changer uniquement ces bits entre modes asynchrones
  conserve l’écho RX engagé ; passage synchrone, parité et horloge conservent
  leur invalidation. Aucun décodage de fragments physiques ajouté.
- **Validation ciblée** : nouveau banc 54 contrôles, 22 échecs avant et zéro
  après sous ASan/UBSan ; ensemble des 25 bancs SCC ciblés réussi. Trois
  anciens bancs adaptés pour distinguer durées TX et RX. Revue croisée ayant
  identifié le cas stopTX modifié en vol, corrigé et revérifié sans défaut.
- **États v44 conservés** : aucun champ ajouté. Échéance RX déjà engagée
  conservée, périodes suivantes calculées avec un stop. Audits MFP et FDC/DMA
  sans nouveau défaut borné démontré ; aucun correctif sur ces deux composants.
- **Validation finale** : compilation et 583 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : priorité INTACK et géométrie WRITE TRACK (2026-10-19)

- **SCC INTACK** : le scan des demandes s’arrête au premier IUS. Une
  source bloquée ne reçoit plus d’IUS fantôme lors d’un acquittement matériel
  ou logiciel RR2 ; préemption par une source supérieure préservée. Lecture
  vectorielle de polling inchangée. Référence Zilog UM0109 p.41–42 ; le
  raccourci MAME softRR2 n’est pas repris. Banc : 48 contrôles, 12 échecs
  avant et zéro après ; ensemble des 24 bancs SCC ciblés réussi sous ASan/UBSan.
- **MFP VR** : bits2..0 réservés lus zéro et ignorés à l’écriture, selon
  Motorola MC68HC901UM §4.1.3 et MAME. Base vectorielle et S conservés,
  valeurs brutes d’anciens états masquées à la lecture. Banc : 268 contrôles,
  225 échecs avant et zéro après ; 17 bancs MFP, soit 8 664 contrôles,
  réussis sous ASan/UBSan ciblés.
- **WRITE TRACK ST** : C/H vérifiés contre la tête physique et la face
  sélectionnée ; numéros de secteurs uniques. Flux non représentable en ST
  rejeté avec LOST_DATA avant toute copie. Empêche l’écrasement d’une autre
  piste/face ou la validation d’une piste à secteur manquant. Réinterprétation
  NeoST conservée, STX inchangé ; les champs d’ID n’actionnent pas STEP/SIDE.
  Banc : 155 contrôles, 21 échecs avant et zéro après. Suite FDC/STX ciblée :
  769 contrôles réussis sous ASan/UBSan, Fdc.cpp et StxImage.cpp instrumentés.
- **États v44 conservés** : aucun champ ajouté. Revues croisées MFP/FDC
  sans défaut ; CIP USART reste différé faute de phase de début de bit modélisée.
- **Validation finale** : compilation et 582 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Ancres, chiffres et
  diff vérifiés.


## Fidélité matérielle, suite : MIE SCC, boucle USART et secteurs mixtes (2026-10-19)

- **SCC MIE/IUS** : désarmer MIE conserve les interruptions en service ;
  aucun nouvel IUS n’est acquis pendant MIE=0, par IACK matériel ou lecture
  RR2 avec Software INTACK. Reset Highest IUS reste utilisable masqué.
  Référence Zilog UM0109 p.161 et MAME ; corrige aussi un raccourci Hatari.
  Banc public : 74 contrôles, 24 échecs avant et zéro après ; ensemble des
  23 bancs SCC ciblés réussi sous ASan/UBSan.
- **USART MFP, boucle interne** : TSR H/L=11 route TX achevé vers RX sans
  fixture externe, déconnecte l’entrée SI/RC hôte même si TE=0 et conserve
  l’observation de SO. RE respecté, prise externe sans double livraison.
  Le mode courant sélectionne le mux au stop abstrait, selon MAME ; aucune
  reconstruction des bits/trames traversant une commutation H/L. Référence
  Motorola §2.10/§7.3.2. Banc : 47 contrôles, six échecs avant et zéro après ;
  16 bancs MFP, soit 8 396 contrôles, réussis sous ASan/UBSan ciblés.
- **WRITE SECTOR STX→ST** : après identification d’un secteur STX de 1 024
  octets, sélectionner un lecteur ST en cours de transfert ne déborde plus
  sur le secteur voisin. Écriture ST plafonnée à 512 octets, y compris au
  dernier secteur ; DMA engagé de 1 024 octets conservé. Référence Hatari
  FDC_WriteSector_ST / Floppy_WriteSectors. Banc public : 36 contrôles,
  sept échecs avant et zéro après. Suite FDC/STX ciblée : 614 contrôles
  réussis sous ASan/UBSan, avec Fdc.cpp et StxImage.cpp instrumentés.
- **États v44 conservés** : aucun champ ajouté ; les modes de contrôle et
  interruptions en service étaient déjà sérialisés.
- **Validation finale** : compilation et 579 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et le démarrage GUI. Aller-retour Mega STE identique et véritable
  état v44 antérieur accepté. Quatre étalons propriétaires, Cubase Lite et
  diagnostic Mega STE sautés faute de données locales. Revue croisée sans
  défaut ; ancres, chiffres et diff vérifiés.


## Fidélité matérielle, suite : overrun MFP et reset SCC par canal (2026-10-19)

- **USART MFP** : l’overrun conserve le RDR et attend sa lecture pour publier
  OE et RXERR. Lire RSR avant UDR ne perd plus l’erreur en attente ; une fois
  OE publié, réception bloquée jusqu’à lecture RSR. RE=0 et reset effacent
  les deux étapes. Règle commune aux octets hôtes et au bouclage, selon
  Motorola MC68HC901UM §7.2.2 et MAME ; réacquisition physique au milieu
  d’une trame toujours hors modèle.
  Banc overrun : 51 contrôles réussis ; 15 bancs MFP, soit 8 349 contrôles,
  passent sous ASan/UBSan ciblés. Deux anciennes attentes de statut corrigées.
- **Datation RX** : RXFULL utilise l’échéance du caractère, au lieu de
  l’heure tardive de service du callback. L’IRQ d’overrun suit l’accès UDR
  qui publie OE ; les deux événements conservent leur propre chronologie.
  Banc de datation RXFULL : 16 contrôles, trois échecs avant et zéro après
  sous ASan/UBSan ciblés.
- **SCC WR9** : reset limité aux IP/IUS du canal visé. Un reset A ne perd
  plus les IP de B ; l’IUS du canal remis à zéro cesse de bloquer les
  demandes suivantes. FIFO, vecteur et IUS de l’autre canal préservés.
  Référence Zilog UM0109 p.160 et MAME ; le raccourci encore présent dans
  Hatari n’est pas repris. Banc public : 23 contrôles, sept échecs avant,
  zéro après ; ensemble des 22 bancs SCC ciblés réussi sous ASan/UBSan.
- **États v44** : un booléen supplémentaire pour l’overrun MFP en attente
  de lecture UDR ; le changement SCC n’ajoute aucun état. Ancien format v43
  refusé explicitement.
- **Audit ACSI** : aucune nouvelle correction sur commandes/sense des petites
  images ; limite de comparaison signée constatée à partir de 1 Tio, hors
  priorité de cette passe. Mentions périmées du suivi IRQ_HDC et du reset
  MIDI rectifiées dans la table de correspondances.
- **Validation finale** : compilation et 576 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et le démarrage GUI. Aller-retour Mega STE v44 identique et refus
  explicite d’un véritable état v43 antérieur vérifiés. Quatre étalons
  propriétaires, Cubase Lite et diagnostic Mega STE sautés faute de données.
  Revue croisée MFP sans défaut ; ancres, chiffres et diff vérifiés.


## Fidélité matérielle, suite : rattrapage long du RTC (2026-10-19)

- **RP5C15 Mega ST/STE** : suppression du plafond à 90 000 secondes dans
  l’avance explicite et le rattrapage paresseux ; les jours passés entre deux
  sessions ne sont plus perdus. Calcul par retenues, fins de mois et cycles
  de 100 ans, sans travail proportionnel au nombre de secondes.
- **Sémantique conservée** : temps émulé déterministe, modes 12/24 h, compteur
  bissextile indépendant, année sur deux chiffres et weekday ; chiffres MMIO
  atypiques traités comme les pas scalaires, étages non atteints préservés.
  Phase calculée sans débordement signé même pour un intervalle extrême.
- **Validation ciblée** : 104 contrôles de longues durées, 241 comparaisons
  avec les pas unitaires et 14 contrôles de phase/arrêt/sauvegarde réussis
  sous ASan/UBSan. Anciens bancs RTC banque et TIMER EN également réussis.
  Avant correction : 40 échecs sur le premier banc, 82 sur le différentiel
  et débordement signé détecté.
- **États v43 conservés** : aucune donnée sérialisée ajoutée. Sorties
  CLKOUT/ALARM et modes d’inspection TEST toujours hors modèle.
- **Validation finale** : compilation et 573 verdicts logiques réussis ; suite
  `--tier full` disponible réussie, dont 22 étalons pixel inchangés et démarrage
  GUI. Aller-retour Mega STE identique et véritable état v43 antérieur accepté.
  Quatre étalons propriétaires, Cubase Lite et diagnostic Mega STE sautés faute
  de données locales. Ancres et chiffres de documentation vérifiés.


## Fidélité matérielle, suite : recherches de dossiers GEMDOS et erreurs DTA (2026-10-19)

- **Fsfirst/Fsnext** : `.` et `..` désormais retournés dans les sous-dossiers,
  si masque et attributs les sélectionnent, comme Hatari/FAT. Racine sans
  entrées point et autres `.nom` toujours filtrés ; `..` conservé tel quel dans
  le nom DTA, au lieu de `+.`. Ancienne divergence de présentation supprimée,
  inventaire auparavant contradictoire rectifié. Banc public 44 contrôles,
  20 échecs avant et zéro après sous ASan/UBSan ciblés ; parent et confinement,
  masques et lecteur décalé après ACSI vérifiés.
- **Erreurs de recherche** : `stat` ENOENT reste une entrée à sauter ; autre
  erreur renvoyée en EINTRN, au lieu d’une fausse fin ENMFIL. Reproduction
  portable ENOTDIR en remplaçant le dossier recherché par un fichier entre
  deux appels. Banc DTA indépendant : 299 contrôles, un échec avant et zéro
  après sous ASan/UBSan ciblés.
- **DTA** : recherches entrelacées, même adresse réutilisée, jeton copié et
  magie étrangère traités comme Hatari ; index invalides et mémoire invalide
  couverts. Croissance vérifiée avec 260 recherches (cache initial 256), pas
  de nouvelle affirmation sur le bouclage à 16 384. Revue croisée sans défaut.
- **Audit charset** : conversion désactivée par défaut dans Hatari aussi ;
  l’option activable reste absente de NeoST, ce n’est pas un défaut de parité
  des valeurs par défaut. Aucune conversion Unicode ajoutée dans cette passe.
- **États v43 conservés** : enum de résultat interne sans donnée sérialisée
  supplémentaire ; recherches/handles GEMDOS restent hors sauvegarde.
- **Validation finale** : compilation et 570 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE identique et véritable état v43
  antérieur accepté. Quatre étalons propriétaires, Cubase Lite et diagnostic
  Mega STE sautés faute de données locales. Ancres et chiffres vérifiés.


## Fidélité matérielle, suite : coexistence des lecteurs ACSI et GEMDOS (2026-10-19)

- **Dossier GEMDOS simple** : lecteur placé après les partitions ACSI,
  réévalué au montage/reset/boot via un provider commun dans Machine. Monter
  ACSI après le dossier ne conserve plus une redirection C: périmée. Lettres
  explicites des sous-dossiers C..Z inchangées ; bootdev et appels des disques
  physiques laissés au TOS. Aucun remap pendant les traps ordinaires.
- **Cas limites** : montage refusé sans perdre les handles du montage courant.
  Si C..Z est saturé au reset, configuration et cartouche conservées mais
  table GEMDOS vide ; retrait ACSI puis reset rétablit le dossier. Nouveau banc
  public : 61 contrôles, 30 échecs avant correction et zéro après, dont routage
  Fopen/Fread, provider Machine réel, reset et récupération. ASan/UBSan sur le
  banc et neuf unités de production, reste du cœur optimisé.
- **Comptage ACSI déjà conforme** : nouveau banc 31 contrôles ASan/UBSan verts,
  racines DOS/Atari sur huit cibles, slots UltraSatan vides/peuplés, remount et
  image raccourcie. Pas d’exploration XGM ni de détection byte-swap ajoutées,
  comme l’appel ACSI Hatari ; restauration de la position FILE relue dans le code.
- **Interface** : lettres GEMDOS effectives, affichage ACSI et dossier distincts,
  avertissement de chevauchement seulement sur une intersection réelle ; état
  « aucune lettre disponible » explicite et éjection toujours accessible.
  La barre ne relit pas les tables de partitions à chaque image affichée.
- **Démarrage réel EmuTOS** avec une image FAT16 et un dossier hôte : `_drvbits`
  passe de $07 (ABC) avant à $0F (ABCD) après, dossier remappé en D: et C:
  disponible pour l’image ACSI. Même recette et binaire prépasse conservés.
- **États v43 conservés** : aucune nouvelle donnée sérialisée ; GEMDOS actif
  reste hors sauvegarde selon le contrat existant.
- **Validation finale** : compilation et 568 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE identique et véritable état v43
  antérieur accepté. Quatre étalons propriétaires, Cubase Lite et diagnostic
  Mega STE sautés faute de données locales. Ancres et chiffres vérifiés.


## Fidélité matérielle, suite : Mediach en VBL réels et reset PSG (2026-10-19)

- **FDC changement de média** : les phases durent désormais 18 vrais VBL,
  reçus de `Machine::onVbl`, au lieu de délais fixés en cycles à partir de
  l’ancienne fréquence. Première action puis dernière action opposée conservées,
  avec frontières 18/36 indépendantes des changements PAL/NTSC/monochrome.
  Sonde MMIO avant/après PAL→mono : 18 contrôles, un échec reproduit puis
  zéro sous ASan/UBSan. Banc Machine : 393 contrôles, dont vrais callbacks VBL
  et alternance des trois modes, réussis dans l’agrégat global.
  Ancien banc 31 contrôles adapté pour injecter explicitement les VBL ; neuf
  bancs FDC/ACSI/STX, 661 contrôles ASan/UBSan réussis. Le reset FDC conserve
  compteur et phases selon le contrat existant : pas d’équivalence avec le
  reset global vidéo Hatari revendiquée.
- **PSG reset** : R7 revient à zéro selon Hatari/MAME, ancien $FF retiré.
  Nouveau banc 48 contrôles, six échecs avant correction ; avec le banc ombres
  PSG, 80 contrôles ASan/UBSan verts, Bus/YM et bancs réinstrumentés, reste du
  cœur optimisé. Silence exact legacy/push après chauffe, files vidées,
  registres, latch, ports, strobe et snapshot qualifiés.
- **Atomicité TAS/blitter** : déjà assurée par l’absence de dispatch CPU au
  milieu de l’instruction. Nouveau banc avec vrais TAS mémoire/registre,
  15 contrôles ASan/UBSan ciblés verts, y compris BLITTER échu entre lecture
  et écriture. Pas de garde ou d’état de production artificiel ajouté ; propriété
  à préserver si le dispatch CPU évolue.
- **E605/Tekila** : exceptions reconnues par opcodes, FIXME/partielles dans
  Hatari ; absence confirmée mais aucun défaut matériel NeoST démontré. Aucun
  hack ni getter de contexte CPU ajouté sans reproduction des programmes.
- **États v43** : compteur VBL FDC ajouté (+8 octets) et fins des phases
  réinterprétées en indices VBL ; véritable état v42 prépasse conservé.
- **Validation finale** : compilation et 566 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v43 identique et véritable état
  v42 antérieur refusé explicitement. Quatre étalons propriétaires, Cubase Lite
  et diagnostic Mega STE sautés faute de données locales. Ancres et chiffres
  documentaires vérifiés.


## Fidélité matérielle, suite : état MMIO son DMA et qualification du Bus (2026-10-19)

- **Son DMA $FF8920** : octet scratch lisible désormais sauvegardé, y compris
  non nul et vers une instance neuve. Nouveau banc public STE/Mega STE :
  26 contrôles, quatre échecs avant correction ; avec le banc mono, 256 contrôles
  ASan/UBSan réussis. Reset du composant conserve l’octet comme avant, sans
  nouvelle affirmation sur le cycle complet d’extinction/rallumage Machine.
  Source : ioMemTabSTE sans interception, IoMem inclus dans le snapshot Hatari.
- **Décodage MFP déjà porté** : pairs fautifs en byte, filler $FF dans les mots/
  longs partiels, impairs $31–$3F void. Nouveau banc public 363 contrôles verts,
  avec Bus/Mfp et banc instrumentés ASan/UBSan, reste du cœur optimisé.
  Aucun correctif de production MFP ajouté pour cet ancien candidat périmé.
- **Ombres PSG déjà portées** : nouveau banc 32 assertions, dont MOVEP.W/L
  réellement exécutés par Moira ; accès byte, mots/longs via Bus, quatre miroirs,
  latch brut/masqué, ports et strobe unique qualifiés. Cycles d’attente et MOVEM
  non mesurés. Harness ASan/UBSan lié au cœur optimisé non réinstrumenté.
  Candidat 26 clos, aucune modification YM/Bus nécessaire.
- **Audit DMA** : absence de refill à la lecture du compteur, masque haut $3F
  des adresses et lecture zéro du contrôle pair déjà conformes dans le périmètre
  revérifié. Candidats 30/31/32 et cartographie corrigés.
- **États v42** : un octet ajouté à l’archive son DMA ; référence v41 conservée
  avant modification pour vérifier le rejet explicite de l’ancien format.
- **Validation finale** : compilation et 563 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v42 identique et véritable état
  v41 antérieur refusé explicitement. Quatre étalons propriétaires, Cubase Lite
  et le diagnostic Mega STE sautés faute de données locales. Ancres et chiffres
  documentaires vérifiés.


## Fidélité matérielle, suite : Timer B, changements de média et statut EOM (2026-10-19)

- **FDC changements rapides de média** : première action conservée puis dernière
  action opposée, répétition de la première annulant la seconde. Remplacement
  direct par éjection/insertion ; WPRT transitoire sans protection réelle de
  l’image. La fenêtre était déjà de 18 durées de trame par phase : ancienne
  mention « quatre trames » corrigée. Échéances en cycles conservées, sans
  garantie de 18 VBL réels si la fréquence change en vol. Nouveau banc public
  31 contrôles ; neuf bancs FDC/ACSI/STX, 661 contrôles ASan/UBSan réussis.
- **SCC WR0 Reset Tx Underrun/EOM** : champ supérieur décodé indépendamment
  des commandes et pointeurs, y compris les combinaisons. Statut brut effacé
  aussi en asynchrone selon l’exception détaillée RR0 du manuel Zilog p.176 ;
  verrou External/Status conservé et aucun front IRQ descendant inventé.
  Nouveau banc : 18 échecs avant correction ; vingt et un bancs SCC ciblés
  ASan/UBSan verts. Hunt reste à intégrer avec le synchroniseur complet.
- **Timer B AER3** : anciens fronts échus servis à leur date avant mutation,
  puis nouveau front strictement futur sur la ligne courante, sinon suivante.
  Début puis fin de la même ligne possibles, pas de tic rétroactif ; grille Glue,
  masquage vertical et source du mode délai conservés. Banc synthétique
  50/60 Hz et monochrome : 101 contrôles, baseline initiale 54 dont 21 échecs.
  Instrumentation ASan/UBSan du banc et de six unités de production ; reste du
  cœur lié depuis la bibliothèque optimisée, donc instrumentation partielle.
  Aucune validation du jeu Seven Gates revendiquée.
  Rechargement de l’échéance dérivée corrigé lorsque l’horloge CPU est en avance
  sur l’ordonnanceur : ancienne expression réintroduite, un échec discriminant
  au premier dispatch restauré. Callback vidéo non sérialisé, recâblé au chargement.
- **États v41** : seconde phase et échéance FDC ajoutées, soit 24 octets
  pour les deux lecteurs.
- **Validation finale** : compilation et 560 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v41 identique, véritable état v40
  antérieur refusé explicitement. Quatre étalons propriétaires, Cubase Lite et
  le diagnostic Mega STE restent sautés faute de données locales. Ancres et
  chiffres documentaires vérifiés.


## Fidélité matérielle, suite : bouclage local SCC et fronts BUSY (2026-10-19)

- **SCC Local Loopback** : TX livré au sink et à RX interne, RxD externe
  ignoré selon Zilog p.69/MAME. Entrer dans le mode invalide le caractère hôte
  en cours, même après retour avant le stop, sans vider la FIFO déjà complétée.
  Priorité Auto Echo et convention de prise externe sans double RX conservées.
  Nouveau banc : 12 échecs avant, zéro après ; vingt bancs SCC ciblés ASan/UBSan
  verts. Anciennes fixtures corrigées : déconnexion locale explicite pour
  tester RxD externe, sortie TxD attendue en plus du retour interne. L’agrégat
  global a identifié deux fixtures supplémentaires de format/FIFO, adaptées
  puis vérifiées elles aussi sous ASan/UBSan.
- **BUSY Centronics** : transitions envoyées au détecteur GPIP0 avec AER/DDR/IER,
  même niveau sans effet. Nouveau banc 63 contrôles ASan/UBSan réussis, six
  échecs avant ; régressions MFP 35 et BREAK 309 vertes. XSINT/DDR et Timer A
  étaient déjà conformes dans le périmètre revérifié ; documentation corrigée.
- **Audit ACSI source ROM** : cas inaccessible avec les tailles RAM exposées
  (256 Ko à 4 Mo). Le registre DMA masque les adresses TOS E00000/FC0000 vers
  200000/3C0000, comme Hatari. Douze contrôles MMIO temporaires ASan/UBSan
  ST/STE/MegaSTE réussis. B6 reclassé, aucune extension de Bus/RAM ni test
  permanent redondant ajouté pour cet audit.
- **États v40 conservés** : aucun nouveau champ sérialisé.
- **Validation finale** : build et 557 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE identique et état v40 antérieur
  accepté. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.


## Fidélité matérielle, suite : BREAK MFP, écho SCC et erreurs ACSI (2026-10-19)

- **MFP BREAK asynchrone** : intervalles de caractère sans octet livré ; TXERR
  si UE et IPR le permettent, TSR et BE antérieurs conservés. TE coupé finit
  à la frontière avant END/AT sans stop de fin, TDR retenu. Reprise après un
  stop modélisé d’une période TX, puis TDR ou UE si vide ; durée déduite de
  MC68HC901 p.7-8 et ancrage MMIO explicites, phase TC initiale encore abstraite.
  Fins TX déjà échues servies avant contrôle pour ne pas masquer UE après coup.
  Nouveau banc 309 contrôles, ancien BREAK 38 et six régressions ASan/UBSan
  verts. Deux défauts reproduits : absence de cadence et UE masqué par BREAK tardif.
- **SCC Auto Echo hôte** : octets 8N1/8N2 sans parité renvoyés au stop RX
  abstrait, sans TSR et indépendamment de RXEN/DCD. Réception CPU qualifiée
  séparément, FIFO pleine sans effet sur l’écho. Changement de mode/format/
  horloge en vol invalide l’écho courant ; snapshots conservent ces états.
  Nouveaux tests : 20 échecs avant ; seize bancs SCC ASan/UBSan verts après.
  Pas de bits physiques/parité inventés ni récursion par la prise externe.
  Deux limites historiques Local Loopback sont désormais explicites : sortie
  TxD non livrée au sink et source RxD externe acceptée malgré le mux local.
- **ACSI hors RAM** : drapeau DMA mémorisé et READ en CHECK CONDITION,
  sans modifier REQUEST SENSE du disque ; WRITE conserve le statut comme Hatari.
  Adresse avance et IRQ différée préservées. Nouveau banc public 18 contrôles,
  un échec avant ; huit bancs FDC/ACSI/STX, 630 contrôles ASan/UBSan verts.
  Source WRITE en ROM toujours hors du correctif.
- **États v40** : séquence BREAK MFP et trois états de trame écho/RX SCC ajoutés.
- **Validation finale** : build et 555 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v40 identique et véritable v39
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.


## Fidélité matérielle, suite : piste STX effacée et qualification BREAK/Echo (2026-10-19)

- **STX piste effacée** : WRITE TRACK sans secteur exploitable impose une
  vue vide au lieu de ressusciter les secteurs originaux, même après remontage
  du `.wd1772`. Nouveau banc public : 14 contrôles, six échecs avant correction ;
  612 contrôles FDC/ACSI/STX ASan/UBSan réussis, plus round-trip de piste à trois
  secteurs. Choix D1/D2 conservés, sans garantie de READ TRACK brut exact.
- **MFP BREAK** : B ne commande que l’asynchrone (MC68901UM §7.3.2).
  En repli synchrone 8N1, il ne bloque plus TDR ni UE ; changer UCR peut
  libérer le TDR retenu sans modifier le TSR actif. 36 contrôles BREAK et
  six régressions ASan/UBSan verts ; cinq échecs initiaux. Cadence IRQ BREAK
  et underrun à sa libération asynchrone restent hors modèle.
- **SCC Auto Echo** : WR14 D3 déconnecte le TSR du sink et des bouclages,
  avec priorité sur Local Loopback (Zilog p.69–70/p.172). TDR/TSR, statuts et
  IRQ continuent de fonctionner ; exception DCD de D3+D4 conservée. Quatorze
  échecs du nouveau banc avant correction ; quinze bancs SCC ASan/UBSan verts.
  Le pont physique RxD→TxD n’est pas reconstruit : Auto Echo reste partiel.
- **États v39 conservés** : aucun nouveau champ sérialisé.
- **Validation finale** : build et 552 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE identique et état v39 antérieur
  accepté. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.


## Fidélité matérielle, suite : phase des départs série et statuts SCC (2026-10-19)

- **MIDI TX au repos** : TDR chargé au prochain front de la phase CR, sans
  ajouter arbitrairement une période complète depuis l’écriture MMIO. Reprise
  BREAK et changement de diviseur réutilisent le même calcul ; données et
  format du TSR restent mémorisés. Anciennes attentes temporelles corrigées,
  avec BREAK toujours placé avant le front dans son scénario d’annulation.
  Nouveau banc 76 contrôles, suite MIDI 619 contrôles ASan/UBSan réussis.
  Ancien état v39 à stop décalé : stop engagé conservé, TDR suivant réaligné.
- **IKBD TX usuel** : départs /64 8N1, TDR suivants et reprise BREAK alignés
  sur la même phase CR. Changer le diviseur recale le TDR en attente sans
  déplacer le stop du TSR engagé. Nouveau banc : 20 contrôles ASan/UBSan
  réussis, 17 échecs avant correction ; cinq régressions également vertes.
  Formats non usuels et phase SCI exacte toujours limités explicitement.
- **SCC statuts** : Sync/Hunt forcé à zéro sans IRQ quand /SYNC sert à
  l’oscillateur en asynchrone ou External Sync ; BREAK nul en synchrone hors
  SDLC, même si une ancienne image était verrouillée. Niveaux bruts préservés,
  pas de recherche de synchronisation ni détection d’abort physique ajoutées.
  Référence : Zilog UM0109 p.58–59 ; revues croisées sans défaut concret.
  Nouveau banc : 24 échecs avant correction ; quatorze bancs SCC ASan/UBSan verts.
- **États v39 conservés** : aucun nouveau champ sérialisé.
- **Validation finale** : build et 549 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE identique et véritable état v39
  antérieur à cette tranche accepté. Quatre étalons propriétaires, Cubase Lite
  et le diagnostic Mega STE restent sautés faute de données locales.
  Ancres et chiffres documentaires vérifiés ; aucune référence pixel modifiée.


## Fidélité matérielle, suite : fronts BREAK et reconfiguration série (2026-10-18)

- **SCC BREAK** : assertion et fin conservées même pendant un verrou externe
  déjà fermé (Zilog p.58). WR0 sert les polarités mémorisées ; répétitions
  coalescées, sans FIFO RX ni framing inventés. Nouveau banc : 14 échecs
  initiaux ; treize bancs SCC ASan/UBSan réussis, revue croisée sans défaut restant.
- **MIDI diviseur en vol** : fronts TSR restants recadencés lors du changement
  CR0..1, données et format conservés. Aucun nouveau champ MIDI. Nouveau banc :
  162 contrôles réussis ; suite MIDI de 543 contrôles sous ASan/UBSan verte.
  Ancienne attente de durée figée corrigée, suite du scénario décalée sans
  retour en arrière du Scheduler. Chargement TDR au repos now+bit encore approximatif.
- **IKBD reprise BREAK** : phase réancrée au changement de diviseur CR, pour
  la liaison usuelle /64 8N1. Échéances TX déjà franchies traitées avant les
  écritures CR/TDR, sans annuler un TSR engagé ni écraser son ancienne donnée.
  Nouveau banc 18 contrôles ASan/UBSan réussis, plus régressions CPU série,
  format ACIA, PAUSE et capacité (27/19/33/24). Formats non usuels, départ
  TX ordinaire et phase SCI exacte toujours hors de cette tranche.
- **États v39** : fronts BREAK SCC et phase de reprise IKBD sauvegardés.
- **Validation finale** : build sans avertissement, 546 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et le démarrage GUI. Aller-retour Mega STE v39 identique et véritable
  v38 refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.


## Fidélité matérielle, suite : retenue RTC, verrous SCC et reprise MIDI (2026-10-18)

- **RTC TIMER EN** : une retenue du diviseur est conservée pendant l’arrêt,
  puis délivrée immédiatement à la reprise. Phase sous-seconde continue et
  retenue saturante, sans rattrapage des secondes arrêtées (Ricoh p.7).
  RESET/ADJ annulent cette retenue, déduction du reset des étages documentée
  sans mesure matérielle revendiquée. 35 contrôles timer et 359 banque passent
  sous ASan/UBSan ; baseline timer : 21 échecs. Anciennes attentes d’arrêt corrigées.
- **SCC External/Status** : WR15 contrôle les verrous indépendamment de
  WR1 D0, qui masque uniquement l’IP (Zilog p.56–57, MAME WR1). La
  réactivation retrouve un verrou fermé, même pour un Zero Count expiré.
  Anciennes fixtures de broches brutes désarment explicitement WR15.
  Nouveau banc : 12 échecs avant correction ; douze bancs SCC ASan/UBSan verts.
- **MIDI BREAK** : reprise au prochain front ancré au dernier changement
  de diviseur CR, conservé dans les états. 73 contrôles nouveaux, 37 échecs
  avant ; six bancs MIDI, 380 contrôles ASan/UBSan réussis. La durée du TSR
  actif et le chargement TDR au repos gardent leurs approximations existantes.
- **États v38** : retenue RTC et phase de reprise BREAK MIDI ajoutées.
- **Validation finale** : build sans avertissement, 543 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et le démarrage GUI. Aller-retour Mega STE v38 identique et véritable
  v37 refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.

## Fidélité matérielle, suite : banques RTC et parité SCC (2026-10-18)

- **RTC RP5C15** : banque 1 indépendante du calendrier, alarmes et RESET
  isolés, réservés ignorés, CLKOUT mémorisé sans sortie. ADJ arrondit à la
  minute avec retenue et remise à zéro sous-seconde ; format matériel 12/24 h
  avec écritures partielles conservées et API DateTime 24 h. Compteur bissextile
  indépendant du chiffre d’année. Ricoh EK-086-9908 p.6–7 ; sonde TOS conservée.
  359 contrôles sous ASan/UBSan réussis, contre 169 échecs avant correction ;
  ancien banc des secondes également vert. Sorties ALARM/CLKOUT et TEST absents.
- **SCC RX court** : la parité émise connue des bouclages de même largeur
  est restituée après les données 5/6/7 bits, conformément à WR4 p.152.
  Valeur figée au chargement TSR, conservée en FIFO et dans les sauvegardes.
  L’API d’octets hôtes ne fournit aucune parité physique ; formats discordants
  et erreurs de parité/framing restent hors du modèle. Nouveau banc : 16 échecs
  avant correction ; après, nouveau banc et dix régressions SCC sous ASan/UBSan verts.
- **Audit FDC** : aucun défaut supplémentaire démontré pour WRITE SECTOR /
  WRITE TRACK après changement de protection ou éjection. Dix contrôles
  temporaires sous ASan/UBSan réussis ; contrôle WPRT à l’index pour WRITE TRACK
  conforme à Hatari. Aucun comportement ni test permanent ajouté pour cet audit.
- **États v37** : banque RTC de treize octets et parité du TSR SCC sauvegardées.
- **Validation finale** : build sans avertissement, 539 verdicts logiques réussis ;
  tous les paliers disponibles de `--tier full` passent, dont 22 étalons pixel
  inchangés et le démarrage GUI. Aller-retour Mega STE v37 identique et véritable
  v36 refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales. Ancres et chiffres documentaires vérifiés.

## Fidélité matérielle, suite : Zero Count, effacement UE et sélection FDC (2026-10-18)

- **SCC Zero Count** : compteur avant /2 et WR4, période (TC+2)/source et
  retenue rationnelle. TC modifié effectif au prochain reload, phase inchangée
  par WR4/WR11. RR0 suit une pulse d’un cycle source, non latchée et masquée
  par WR15 ; IRQ mémorisée malgré un dispatch CPU tardif. Zilog p.57/71/177
  et MAME contredisent ici l’ancien raccourci d’Hatari. Les assertions héritées
  du raccourci sont corrigées : 96 réussies, plus nouveau banc et neuf bancs
  SCC sous ASan/UBSan. Ancien code : 4010 échecs du nouveau banc.
- **MFP underrun** : une lecture conserve UE tant qu’une période TX complète
  n’a pas passé depuis son apparition ; lecture éligible restitue UE puis
  l’efface. Débits engagés et phase conservés. Seuil de la trame et seuil de
  l’erreur séparés pour traiter une ancienne UE effacée pendant la trame
  suivante. Ce scénario révélé en revue échouait avant correction. 88 contrôles
  clear, 74 TX et 31 underrun sous ASan/UBSan réussis ; 30 échecs sur les
  79 contrôles initiaux avant port. Banc Bus/Machine adapté au délai matériel.
- **FDC sélection live** : les secteurs ST/MSA/DIM sont revérifiés contre la
  géométrie du lecteur actuellement sélectionné. Changer pour un média ayant
  moins de secteurs renvoie RNF, sans lire ni écraser la face/piste suivante.
  STX conserve sa délégation. Nouveau banc 22 contrôles, quatre échecs avant
  correction ; six bancs FDC/ACSI, 598 contrôles, réussis sous ASan/UBSan
  (FDC et bancs instrumentés, reste de la bibliothèque précompilé standard).
- **États v36** : fraction/pulse Zero Count SCC et deux échéances UE MFP
  sauvegardées ; contrôles d’archives et offsets des bancs adaptés.
- **Validation finale** : build et 537 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v36 identique et véritable v35
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : cadence BRG et frontières série/disquette (2026-10-18)

- **SCC caractères BRG** : rapport exact PCLK/RTxC, WR12/13 et WR4, sans
  arrondi du baud ni seuil à 1 baud. Fractions TX/RX existantes réutilisées ;
  constantes et formats changés au prochain caractère. Cas TC maximal et /64,
  retenue sur 128 caractères, snapshots et longue suspension BREAK vérifiés
  sous ASan/UBSan, avec huit bancs SCC de régression. Timer Zero Count entier
  inchangé. **États v35** : gardes étendues à PCLK et longues suspensions, sans
  nouveau champ ni précision sous-bit de BREAK.
- **USART underrun** : tant que UE reste mémorisé, les fins de transmissions
  suivantes ne redemandent pas TXERR. UDR conserve UE ; lecture TSR ou TE=0
  le réarme. Nouveau banc 31 contrôles sous ASan/UBSan, contre deux échecs
  initiaux ; anciens turnaround 110 et TX 72 passent. Le délai minimal d’un
  front TX avant effacement UE par lecture reste non modélisé.
- **FDC INDEX** : éjection du lecteur actif supprime immédiatement sa phase ;
  insertion moteur lancé en amorce une nouvelle. Le lecteur non sélectionné
  ne change pas la phase active. Banc FORCE INTERRUPT : 35 contrôles, deux
  échecs avant correction ; avec sélection/timing/registres/ACSI, 576 contrôles
  réussis. FDC et cinq bancs instrumentés ASan/UBSan, reste de la bibliothèque
  précompilé standard. FORCE INTERRUPT, IRQ forcée et statut I/II étaient déjà
  conformes à Hatari ; aucun nouveau champ FDC.
- **Validation finale** : build et 534 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v35 identique et véritable v34
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : horloges SCC et fin USART au repos (2026-10-18)

- **Horloges directes SCC** : RTxC/TRxC utilisent le rapport rationnel exact,
  sans troncature de chaque bit. Retenues TX/RX indépendantes par canal,
  différence des plafonds cumulés correcte même au retour du reste à zéro.
  Reconfiguration au caractère suivant, reprise après silence ancrée sur
  l’horloge vive ; reprise BREAK sans consommer une nouvelle fraction.
  Banc sur les deux canaux et sources, diviseurs 1/16/32/64, 128 caractères
  consécutifs, snapshots et reconfiguration ; sept bancs SCC sous ASan/UBSan
  réussis. Ancien calcul en échec sur les échéances directes. BRG/Zero Count
  entier inchangé, BREAK sans phase exacte de bit. **États v34** pour les fractions.
- **USART MFP END/AT** : arrêter au repos pose END immédiatement ; AT active
  RE et se désarme. En vol, effets conservés à la fin du caractère. IRQ END sur
  nouveau front seulement, à la date MMIO ou au stop théorique. TDR retenu,
  RDR et données reçues conservés. 110 contrôles sous ASan/UBSan plus anciens
  bancs USART 1162 et TX 72 ; six échecs sur le sous-ensemble initial avant correction.
- **Audit IKBD** : `$18` et `$19` restent des NOP, comme dans Hatari ; `$19`
  consomme sept octets en tout et `$99` est un alias de rapport, sans support
  keycode. La documentation n’annonce plus ces modes comme implémentés.
  Aucun changement de comportement ni banc redondant ajouté pour cet audit.
- **Validation finale** : build et 531 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v34 identique et véritable v33
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : BREAK SCC et frontières des tampons série (2026-10-18)

- **SCC SEND BREAK** : TSR suspendu, TDR retenu, reprise du temps restant.
  Un caractère interrompu n’est pas livré comme un octet intact. Rattrapage
  des fins déjà passées avant une écriture WR5 tardive, avec conservation de
  la phase du caractère suivant. Banc deux canaux et régressions SCC sous
  ASan/UBSan ; ancien comportement : 18 échecs avant les contrôles finaux.
  La revue a ajouté deux scénarios tardifs qui détectaient quatre erreurs de
  rattrapage, corrigées. Limites : résolution au caractère, sans phase de bit,
  erreurs RX synthétiques ni auto-clear X21. Indication RR0 bouclée immédiate
  conservée. **États v33** pour suspension et temps restant.
- **USART MFP** : écritures RSR limitées à RE/SS, plus F/S en synchrone ;
  les bits de statut matériel ne peuvent plus être créés par logiciel. Droits
  TSR déjà corrects, revérifiés. 1162 contrôles sous ASan/UBSan contre 234
  échecs avant correction ; anciens bancs RX enable et TX passent aussi.
- **Capacité IKBD** : les 1024 places firmware comptent uniquement les octets
  en attente, sans inclure le SCI ni le RDR ACIA. Admission des paquets entiers
  et overrun aval préservés. Archives dépassant la capacité rejetées avant
  lecture de la file, soustraction protégée. Nouveau banc 24 contrôles sous
  ASan/UBSan contre 15 échecs avant correction ; sept anciens bancs, 447
  contrôles, toujours verts.
- **Validation finale** : build et 529 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v33 identique et véritable v32
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : arrêt SCC, PAUSE IKBD et statut RX MFP (2026-10-18)

- **SCC TX Enable** : WR5 bit3 bas laisse finir la trame engagée à son échéance
  initiale ; le TDR attend sans écraser le TSR. CTS, RTS différé, All Sent et
  IRQ conservés. Banc deux canaux sous ASan/UBSan, snapshot et reset compris ;
  ancien comportement : 20 échecs avant les derniers contrôles CTS/IRQ.
- **IKBD PAUSE** : registre SCI sortant distinct de la file firmware. $13 retient
  les prochains départs, laisse finir l’unique octet en vol. $11 et master reset
  ACIA conservent sa phase ; boot ROM conserve l’octet, reset matériel l’annule.
  Hatari ne précharge pas de second octet pendant la trame : l’ancienne note
  « jusqu’à deux octets » est corrigée. Nouveau banc 33 contrôles et six anciens
  bancs 414 contrôles passent sous ASan/UBSan ; ancien handler : dix échecs sur
  les trente contrôles initiaux.
- **MFP RX** : RE=0 efface RSR, Buffer Full et overrun, sans effacer les données
  ni les IRQ MFP pendantes. UDR vide restitue toujours le registre RX, sans
  exposer un ancien octet TX. Banc 18 contrôles sous ASan/UBSan, contre quatre
  échecs avant correction. La reprise au milieu d’un caractère reste une limite
  explicite du transport par octets ; aucun abandon arbitraire ajouté.
- **États v32** : départ TX SCC et registre SCI IKBD sauvegardés.
- **Validation finale** : build et 526 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v32 identique et véritable v31
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Alt+Entrée : plein écran et capture souris (2026-10-18)

- Alt+Entrée (pavé numérique compris) bascule entre écran ST plein écran avec
  souris capturée et fenêtre restaurée avec curseur hôte. Taille et position
  sont conservées, delta souris recalé, raccourci consommé côté hôte.
- Build et aller-retour GUI vérifiés : capture, libération, géométrie et
  conservation du réglage joystick clavier.

## Fidélité matérielle, suite : formats série MFP, SCC et MIDI (2026-10-18)

- **USART RX MFP** : mots hôtes de 5..8 bits alignés à droite, bits inutilisés
  à zéro. Largeur fixée au départ du caractère, conservée en vol et dans les
  sauvegardes ; repli synchrone huit bits explicite. 6167 contrôles sous
  ASan/UBSan, contre 1091 échecs avant correction. Aucune erreur de parité ou
  framing inventée depuis le callback d’octet ; bouclage ordonnancé déjà masqué.
- **SCC TX** : WR5 « cinq bits ou moins » décode 1..5 bits depuis le TDR ;
  masquage aussi en 6/7 bits. Données et longueur sont fixées au chargement
  TSR ; la durée suit cette longueur. Banc sur les deux canaux sous ASan/UBSan,
  snapshots et TDR reconfiguré compris ; ancien comportement : 14 échecs.
- **MIDI TX** : huit formats ACIA (7/8 données, parité, 1/2 stops), diviseurs
  /1, /16, /64. Données masquées et échéance active mémorisent le format du
  TSR ; le prochain TDR prend la nouvelle configuration. BREAK reprend au
  front du diviseur sélectionné. 183 contrôles sous ASan/UBSan, contre 96
  échecs avant correction ; anciens bancs pipeline et BREAK toujours verts.
  Source RX hôte conservée à 31250 bauds 8N1, sans erreurs physiques simulées.
  Les anciens tests de pipeline programment explicitement /16 8N1.
- **États v31** : largeur RX MFP et longueur du TSR SCC sauvegardées.
- **Validation finale** : build et 523 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v31 identique et véritable v30
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : rapport USART exact et filtrage SCC/IKBD (2026-10-18)

- **USART MFP** : TX/RX utilisent directement le rapport Timer D/UCR exact.
  Les débits non entiers ne dérivent plus à cause du débit entier informatif.
  La fraction survit aux changements de débit, le caractère engagé reste stable,
  et l’arrêt du Timer D conserve la configuration effective du transport.
  107 contrôles clock, 104 RX et 72 TX passent sous ASan/UBSan. L’ancien
  calcul échoue sur six contrôles, dont 2000 échéances erronées par direction.
  **États v30** pour le facteur d’horloge exact ; fronts physiques non simulés.
- **SCC WR3 Sync Character Load Inhibit** : retrait des caractères égaux à WR6
  avant FIFO, overrun et IRQ, y compris en asynchrone selon le manuel Zilog.
  SDLC exclu, exception Bisync 12 bits. Banc sur les deux canaux sous ASan/UBSan ;
  retirer le filtre provoque 28 échecs. Aucun synchroniseur de bits ajouté.
- **IKBD $07+$17** : MouseAction et position absolue précèdent le monitoring
  joystick. La cadence de $17 reste commune après changement de mode, jusqu’au
  boot ROM qui rétablit 150000 sans déplacer l’échéance. Base fixe 8021247 comme
  Hatari. Nouveau banc 17/17 et anciens monitoring 73/73, autosend 22/22 sous
  ASan/UBSan ; ancien handler monitoring : dix échecs du nouveau banc.
- **Validation finale** : build et 520 verdicts logiques réussis ; tous les
  paliers disponibles de `--tier full` passent, dont 22 étalons pixel inchangés
  et le démarrage GUI. Aller-retour Mega STE v30 identique et véritable v29
  refusé. Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE
  restent sautés faute de données locales.

## Fidélité matérielle, suite : diviseur USART, BREAK MIDI et RTS SCC (2026-10-18)

- **USART MFP** : UCR7 sélectionne /1 ou /16, jusqu’à 307200 bauds. Retrait
  du plancher RX de 640 cycles et des arrondis tty hôte ; TX/RX suivent le
  débit matériel. Reconfiguration au caractère suivant. 90 contrôles passent
  sous ASan/UBSan ; 22 échouaient avant correction. Mode synchrone en repli
  8N1 /16 ; débits non entiers encore tronqués.
- **MIDI BREAK** : le TSR actif finit, le TDR reste en attente et reprend au
  front de bit suivant. Réception et IRQ préservées, sans forme d’onde bit à bit.
  36 contrôles sous ASan/UBSan, dont le partage GPIP4 clavier/MIDI ; neuf
  contrôles échouaient avec l’ancien comportement.
- **SCC RTS** : en asynchrone Auto Enables, la désactivation attend le dernier
  stop, TDR compris. Le bouclage CTS suit la sortie physique plutôt que WR5.
  Banc sur les deux canaux, snapshots et RR0 verrouillé ; 14 contrôles
  échouaient avant correction. **États v29** pour cette sortie physique.
- **Validation** : build, 518 verdicts logiques et tous les paliers disponibles
  de `--tier full` passent. Les 22 références pixel restent inchangées ; boot
  GUI réussi. Aller-retour Mega STE v29 identique et véritable v28 refusé.
  Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE restent
  sautés faute de données locales.

## Fidélité matérielle, suite : USART TX, phase MIDI et Auto Enables SCC (2026-10-18)

- **USART MFP TX** : TDR écrasable et TSR en vol, durée selon UCR et baud,
  sortie et bouclage à la fin du caractère. Buffer Empty et IRQ TXEMPTY suivent
  le transfert TDR→TSR ; underrun/EOT, désactivation différée et reprise du TDR
  sont distingués. Échéances et retenue fractionnaire sauvegardées. 72 contrôles
  passent sous ASan/UBSan, plus les contrôles Bus/Machine ; l’ancien transport
  échoue sur 14 des 24 contrôles initiaux. Phase du premier front TC, mode
  synchrone, horloge /1 et forme d’onde BREAK restent approximatifs. Le puits
  hôte reste un callback d’octet sans horodatage ; les IRQ conservent leur date.
- **Bancs série** : les générateurs FPU, diagnostic, UltraSatan et GEMDOS IRQ
  activent désormais UCR/TE et scrutent TSR7 avant chaque UDR. Ils ne peuvent
  plus compter sur le puits série instantané. Images commises régénérées ;
  les 54 groupes FPU sont inchangés.
  La cartouche IPL lisait hors Display Enable avec son ancien délai et confondait
  numéro de ligne avec latence (octet bas du compteur). Mesure désormais en DE,
  adresse modulo 160 : colonne 132 sur les deux moteurs. Ajouter deux NOPs
  décale à 136 et fait échouer la bande 130–134 ; `--break ipl` échoue aussi.
- **MIDI RX** : armement initial sur l’horloge CPU vive, poursuite sur l’échéance
  précédente et conservation de phase aux resets/remplacements de source.
  Les resets rapprochés ne peuvent plus affamer l’entrée. 25 contrôles passent
  sous ASan/UBSan, contre 21 échecs quand ces seuls changements sont retirés.
- **SCC WR3 Auto Enables** : CTS qualifie l’émission, DCD la réception, après
  les bits logiciels. Le TSR engagé se termine si CTS tombe ; le TDR attend.
  DCD coupe le caractère en cours sans purger la FIFO ni les futurs octets hôtes.
  Qualification sur broches brutes, indépendante du verrou RR0 ; exceptions
  local loopback/auto echo selon Zilog/MAME. La désactivation RTS asynchrone
  différée jusqu’au dernier caractère reste ouverte dans le câblage de banc.
- **États v28** : pipeline USART TX et nouvelle échéance SERIAL_TX.
  Véritable état v27 refusé ; aller-retour Mega STE : écran et état identiques.
  Build et 515 verdicts logiques réussis ; 26 contrôles USART via Bus/Machine.
  Cartouche, 54 groupes FPU, UltraSatan/NetUSBee et stress GEMDOS IRQ passent
  avec les nouveaux émetteurs des programmes de test.
- **Validation finale** : tous les paliers disponibles passent, dont 22 étalons
  pixel sans recalibrage et le démarrage GUI. Quatre étalons propriétaires,
  Cubase Lite et le diagnostic Mega STE restent sautés faute de données locales.

## Fidélité matérielle, suite : réception MIDI, cadence USART et formats SCC (2026-10-18)

- **MIDI RX** : un seul RDR pour les caractères achevés. Le registre à décalage
  ne constitue pas une seconde case de réception. Un octet reçu pendant RDRF est
  perdu ; l’erreur pendante devient OVRN à la lecture de RDR, et SR→RDR acquitte
  le statut. Registre persistant, master reset, cadence source 2560 cycles,
  sauvegarde et IRQ partagée avec le clavier couverts par 26 contrôles ASan/UBSan.
  L’ancien modèle à deux caractères achevés et sans OVRN est abandonné.
- **USART MFP RX** : durée selon UCR (5 à 8 données, parité et 1/1,5/2 stops),
  cadence ancrée sans dérive après dépassement CPU, reste fractionnaire exact.
  L’échéance du caractère en cours survit à une reconfiguration, la suivante
  utilise le nouveau format. Phase entière + reste sauvegardés, sans timestamp
  Q32 limité aux premières minutes. 104 contrôles ASan/UBSan passent, dont
  restauration, longue durée et états forgés ; 95 échecs avec l’ancien calcul
  parmi les 98 premiers contrôles. Le débit /16 existant et le repli synchrone
  8N1 historique sont conservés ; ce n’est pas une simulation bit à bit.
- **SCC asynchrone** : bits inutilisés de RR8 forcés à un selon WR3 (Zilog
  UM010904, p.148), au moment de la réception. Une réécriture du format conserve
  les octets déjà dans la FIFO. 83 contrôles passent sous ASan/UBSan, contre
  39 échecs avant. Deux canaux, formats, FIFO, cadence et bouclage couverts.
- **Anneau MIDI** : l’ancien remplissage du RDR par trame aurait limité l’entrée
  réseau à un octet par trame après correction du registre. Le tampon de gigue
  alimente maintenant `MIDI_RX` au débit du câble ; UDP reste collecté par trame.
  En cas de choix simultané, l’anneau ouvert remplace les appareils MIDI IN hôtes,
  avec journal explicite. Contrôle UDP local : 20 octets ordonnés en 51200 cycles.
- **États v27** : RDR/OVRN MIDI et phase fractionnaire de réception USART MFP.
  Véritable état v26 refusé ; aller-retour Mega STE v27 : écran et état
  sérialisé identiques. Build et 511 verdicts logiques réussis ; 30 contrôles
  MIDI passent par Bus/Machine, dont RDR, OVRN et la ligne GPIP4.
- **Validation finale** : tous les paliers disponibles passent, dont 22 étalons
  pixel sans changement de référence et le démarrage GUI. Le raccordement réseau
  est validé séparément après rebuild headless : contrôle UDP local sous ASan/UBSan
  et lancement CLI en boucle locale. Quatre étalons propriétaires, Cubase Lite et
  le diagnostic Mega STE sont sautés faute de données locales.

## Fidélité matérielle, suite : émission MIDI, break clavier et overrun USART (2026-10-18)

- **MIDI OUT** : TDR et TSR distincts. TDRE remonte au chargement du TSR après
  un bit de 256 cycles, l’octet atteint le puits ou le bouclage au bit de stop.
  Une écriture prématurée remplace le seul TDR en attente. TIE ne règle que
  l’IRQ, les horodatages reflètent l’échéance série même après un callback tardif.
  Modèle /16 8N1 ; autres formats, diviseurs et break MIDI restent ouverts.
  Réception MIDI inchangée. 37 contrôles ASan/UBSan passent ; rétablir l’ancien
  transport produit huit échecs. Sauvegarde en cours d’envoi, resets et rejet des
  échéances forgées couverts ; repli synchrone conservé pour les puces sans horloge.
- **Break ACIA clavier** : le TSR engagé se termine, le TDR attend pendant le
  break puis repart au prochain front /64. 19 contrôles passent (six échecs avant),
  ainsi que les 27 contrôles de transit existants, sous ASan/UBSan. La ligne
  physique basse, la récupération des erreurs de trame et les autres formats
  nécessitent une simulation bit à bit ; ils restent ouverts.
- **USART MFP** : la réception hôte ne remplace plus l’octet non lu en cas
  de débordement et ne repose plus RXFULL. Le nouvel octet est perdu et RXERR
  signale l’erreur, comme le chemin de bouclage existant et les sources Hatari/MAME.
  Dix contrôles passent sous ASan/UBSan, contre deux échecs avant correction.
  La datation existante des erreurs RSR est conservée.
- **États v26** : TDR/TSR MIDI et échéances série ajoutés.
  Un véritable fichier v25 est refusé ; aller-retour Mega STE v26 : écran et
  état sérialisé identiques. Build et 508 verdicts logiques réussis, dont 18
  contrôles MIDI via Bus/Machine sur ST et Mega STE.
- **Validation finale** : tous les paliers disponibles passent, dont les 22 étalons
  pixel sans recalibrage et le démarrage GUI. Quatre étalons propriétaires,
  Cubase Lite et le diagnostic Mega STE sont sautés faute de données locales.

## Fidélité matérielle, suite : transit clavier et FIFO SCC (2026-10-18)

- **CPU→IKBD** : le parseur ne reçoit plus les commandes au moment de l’écriture
  CPU. Un TDR et un TSR reproduisent la liaison clavier /64 8N1 : TDRE au prochain
  tick bit de 1024 cycles, octet reçu au stop. Une écriture prématurée remplace le
  TDR, sans corrompre le TSR en cours. TIE ne contrôle que l’IRQ. Resets,
  dépassements d’échéance et restauration couverts par 27 contrôles, ASan/UBSan
  propres ; rétablir le seul ancien transport provoque 13 échecs.
  Les autres formats/diviseurs ACIA et le break restent ouverts. Les bancs de
  firmware injectent désormais les octets à la sortie du récepteur série ; les
  bancs de transport et Machine passent par les registres CPU.
- **SCC** : FIFO matérielle RX de trois octets, distincte de la file hôte.
  Ordre, débordement remplaçant l’octet le plus récent, erreurs par emplacement,
  RR1 persistant, interruptions premier/tous/spécial, verrouillage et Error Reset
  suivent le manuel Zilog UM0109 et MAME. Un RR1 persistant ne fait pas perdre
  un caractère propre. Rebouclage, deux canaux, reset, réception temporisée et
  restauration couverts ; ASan/UBSan propres. Hatari garde son modèle mono-octet.
- **FPU — audit sans correctif** : 739328 comparaisons CIR avec SoftFloat Hatari
  sur FSQRT, FGETEXP, FGETMAN, FMOD, FREM, FSCALE, FCMP et FTST : aucun écart.
  Le nouveau banc `tools/test_fpu_arithmetic_oracle.py --check-mutation` vérifie
  résultats, exceptions, CC, quotient et conservation du registre destination ;
  une mutation FCMP sur les zéros signés provoque 32 échecs. Mini-ROM inchangé,
  54 groupes. Transcendantes hôte et k dynamique restent ouverts.
- **États v25** : registres et phase du transport clavier, FIFO/erreurs SCC.
  Véritable fichier v24 refusé explicitement ; aller-retour Mega STE : écran et
  état identiques. Build et 504 verdicts logiques réussis.
- **Étalon DMA** : `dmasnd_poll` change de phase de démarrage (872 pixels).
  Seul l’ancien transport clavier rétabli récupère l’ancienne référence à zéro.
  Cent images consécutives identiques, huit répliques des 100 mots cohérentes,
  progression de 382 octets et 39 paliers conservés. Refaire le remplissage FIFO
  à la lecture produit une rampe sans palier, 100 valeurs distinctes et 1760 pixels
  divergents. Référence renouvelée, mesures détaillées dans le manifeste.
- **Validation finale** : tous les paliers disponibles passent, dont 22 étalons
  pixel et le démarrage GUI. Quatre étalons propriétaires, Cubase Lite et le
  diagnostic Mega STE sont sautés faute de données locales.

## Fidélité matérielle, suite : série SCC, autosend IKBD et FINTRZ (2026-10-18)

- **SCC Mega STE** : caractères TX/RX temporisés selon format et horloge sélectionnés,
  TDR/TSR distincts et IRQ TX au transfert vers TSR. Le second octet attend le premier ;
  All Sent ne monte qu’après vidage. Réception hôte cadencée et bouclage livré en fin TX.
  Tests sur les deux canaux, callbacks Machine après changement de profil, reset,
  pause d’horloge, restauration et échéance dépassée ; ASan/UBSan réussis.
  FIFO RX matérielle et SDLC, DPLL et série hôte réelle restent ouverts.
- **IKBD** : autosend normal sur timer libre de 150000 cycles bus, au lieu du VBL.
  Réarmement sur l’échéance précédente, conservée pendant les resets rapprochés.
  Souris et joystick auto, pause, garde initiale et monitoring séparé : 22 contrôles
  réussis, contre 12 échecs avant correction. Le transit CPU→IKBD reste approximatif.
- **FPU FINTRZ** : les exceptions de l’arrondi forcé vers zéro étaient perdues.
  INEX2/SNAN parviennent maintenant à FPSR et au Response CIR. 1156 comparaisons
  FINT/FINTRZ contre SoftFloat Hatari passent ; rétablir l’ancien code provoque
  354 échecs. Mini-ROM série étendu de 52 à 54 groupes pour garder INEX2 et SNAN.
- **États v24** : échéances SCC TX/RX et autosend, ainsi que file RX SCC.
  Les anciens formats sont refusés explicitement.
  Un véritable fichier v23 est refusé ; l’aller-retour Mega STE v24 reproduit
  exactement l’écran et l’état sérialisé. Build et 502 verdicts logiques réussis.
- **Validation finale** : tous les paliers disponibles passent, dont les 22 étalons
  pixel (références inchangées) et le démarrage GUI. Quatre étalons propriétaires,
  Cubase Lite et le diagnostic Mega STE sont sautés faute de données locales.

## Fidélité matérielle, suite : attentes FDC et monitoring joystick (2026-10-18)

- **FDC/DMA** : attentes de 4 cycles CPU selon les handlers Hatari : écriture
  $8604/$8606, lecture $8604 hors compteur DMA. Statut DMA et adresses sans attente ; densité Mega STE avec attente ; accès octet fautif rejeté avant facturation. À 16 MHz, 4 cycles
  CPU valent 2 cycles bus ; cette conversion suit la source, sans mesure physique.
  310 contrôles CPU réels passent, contre 58 échecs avant correction.
- **Ancrage FDC** : déjà conforme (`due + stall + delay`), contrairement au vieux
  mapping. Une mutation réancrant sur l’heure courante produit 10 échecs ciblés.
- **IKBD $17** : taux de monitoring joystick respecté par un timer dédié,
  indépendant du VBL et de la vitesse CPU ; taux zéro ramené à un. 73 contrôles
  passent (52 échecs avant), ainsi que 16 contrôles Machine et ASan/UBSan.
  Autosend général, MouseAction et mise à jour souris restent au VBL ; la
  configuration mixte $07+$17 n’est pas rendue exacte par ce lot. La base centrale
  8021248 Hz diffère de 1 Hz de la constante Hatari (≤3 cycles au taux maximal).
- **Audio mono** : moyenne L/R en flottant, sans troncature des demi-échantillons.
  230 contrôles passent, contre 33 échecs avant. Le drainage après STOP était déjà
  présent. Cette ancienne API n’est utilisée par aucun frontend actuel ; aucun
  changement audible revendiqué dans le GUI ou WASM, qui utilisent le stéréo.
- **État v23** : période et échéance joystick sauvegardées. Véritable état v22
  refusé explicitement ; aller-retour Mega STE identique (écran et état).
  Build et 500 verdicts logiques réussis.
- **Étalons** : les attentes FDC décalent le démarrage de Cuddly de dix trames :
  70 images consécutives restent identiques ; seule la date de capture change.
  `dmasnd_poll`, snapshot figé sans oracle reproductible, change de phase (1280 px) :
  débit de 382 octets conservé, 40 paliers, sauts 6/8 après le premier saut de 10.
  Référence renouvelée après preuve A/B (sans attentes FDC : ancienne référence
  exacte) et mutation : remplir le FIFO à la lecture supprime tous les paliers
  et produit 1608 pixels divergents. Mesures détaillées dans le manifeste.
- **Validation finale** : tous les paliers disponibles passent, dont 22 étalons
  pixel et le démarrage GUI. Quatre étalons propriétaires, Cubase Lite et le
  diagnostic Mega STE restent sautés faute de données locales.

## Fidélité matérielle, suite : réponses IKBD et accès MMIO (2026-10-18)

- **IKBD** : délai firmware avant les réponses horloge, joystick, souris absolue,
  configuration et Froggies. Attente globale en bits, indépendante du CPU 8/16 MHz,
  puis transmission série existante. Les plages aléatoires Hatari sont remplacées
  par leur valeur centrale ; la phase SCI sous-octet reste approximative.
  Pause, tampon plein, octet en vol, resets et restauration sont couverts :
  256 contrôles réussis, dont 62 échecs fonctionnels avant correction et trois
  gardes supplémentaires d’état ; ASan/UBSan passent.
- **Blitter BL-R** : miroir brut des registres mot, comme le tampon IoMem Hatari.
  Les lectures octet voient ce miroir ; lectures mot/long le rafraîchissent.
  Une écriture octet rejetée ne change pas le registre matériel, mais reste dans
  le miroir. Reconstruction des adresses longues sur écriture mot partielle.
  Reset chaud préserve le miroir ; reset froid l’efface. Ce comportement est
  comparé aux handlers Hatari, sans nouvelle mesure sur silicium.
- **Densité disque** : $FF860E/F est actif uniquement sur Mega STE ; les accès
  permis sur les autres modèles sont void. Banc Blitter/MMIO : 413 contrôles réussis.
  $FF8A3E/F était déjà conforme ; une garde remplace l’ancienne entrée périmée.
- **FDC** : mise à jour de l’index avant tous les accès aux registres WD1772,
  hors compteur DMA et ACSI. Banc : 89 contrôles, 19 échecs avant et zéro après.
  Le push PSG lecteur/face était déjà porté ; sélection tardive et changement
  de face sont désormais gardés.
- **État v22** : attente IKBD et miroir Blitter sérialisés. Un véritable état v21
  est refusé explicitement ; aller-retour Mega STE identique (écran et état).
  Build et 496 verdicts logiques réussis.
- **Closure** : les délais IKBD déplacent la phase de son écran alterné. Capture
  passée de 10500 à 10501 trames, référence inchangée. Causalité vérifiée en
  neutralisant uniquement les délais (0 px à l’ancienne date) ; scan de 120 trames,
  chaque trame paire reste à zéro pixel de la référence. Le changement FDC n’est
  pas causal (A/B séparé).
- **Suite complète** : tous les paliers disponibles passent, dont 22 étalons
  pixel et le démarrage GUI. Quatre étalons propriétaires, Cubase Lite et le
  diagnostic Mega STE restent sautés faute de données locales.

## Fidélité matérielle, suite : registres DMA et miroirs SCC (2026-10-18)

- **DMA ST/Mega ST** : retenues des bits 7/15 lors des écritures d’adresse,
  avant le masque matériel. Le reset FIFO conserve l’erreur DMA et annule les
  octets restant à transférer ; le reset matériel chaud/froid efface l’erreur.
  Banc MMIO : 77 contrôles réussis, dont interruption d’un WRITE SECTOR.
  Première version du banc : 19 échecs avant correction, zéro après.
- **SCC** : miroirs RR6/RR7 et choix WR15 propres au canal ; vecteur actualisé
  et soft IACK du miroir RR2. Correction conforme Zilog/MAME d’un défaut partagé
  par Hatari. 98 contrôles réussis (16 échecs avant correction), ASan/UBSan passent.
- **Changement de profil** : le BRG reste câblé lorsque la machine passe de ST
  à Mega STE. Banc d’intégration : 12 contrôles, 4 échecs avant et zéro après.
- **MMU** : les deux absences indiquées dans le mapping étaient périmées.
  Le trou STF $40000–$7FFFF et le reset froid de $FF8001 étaient déjà présents.
  292 contrôles ajoutés ; retirer les comportements provoque respectivement
  188 et 8 échecs. Constructeur/reconfigure gardent leur préconfiguration assumée.
- **Validation intégrée** : 493 verdicts logiques sans échec ; aller-retour de
  sauvegarde Mega STE identique (écran et état). Format v21 inchangé.
  Suite `full` réussie : 22 étalons pixel disponibles et démarrage GUI passent.
  Quatre étalons propriétaires, Cubase Lite et le diagnostic Mega STE restent
  sautés faute de données locales.

## Fidélité matérielle, suite : ACSI, SCC et VBlank (2026-10-18)

- **ACSI** : IRQ post-DMA différée de 1000 cycles CPU, conversion 8/16 MHz et
  rééchelonnement lors d’une bascule Mega STE. Acquittements de commande conservés.
  65 vérifications dédiées ; délai hérité d’Hatari, sans essai d’Idris OS.
- **SCC** : générateur BRG et interruptions ZeroCount, horloges PCLK/RTxC,
  multiplicateurs, latch, priorités, resets et phase sauvegardée. 56 vérifications.
  La cadence reste indépendante de la vitesse CPU ; TX/RX restent instantanés.
- **Vidéo** : comparateurs VBlank et remise à ON au VSYNC, palette 0 et stride
  des lignes masquées. Deux étalons Hatari libres : `vblank_on` passe de 640 pixels
  divergents à zéro ; `vblank_off` garde le cas où le comparateur est évité.
  Auto-tests Glue : 64 assertions ST et 88 STE, zéro échec.
- **État v21** : nouvelles échéances ACSI/SCC et périodes BRG ; rejet explicite
  d’un véritable état v20. Aller-retour Mega STE : écran et état identiques.

## Fidélité matérielle, suite : précision et décimal du 68881 (2026-10-18)

**FMOVE/FABS/FNEG.** Les unaires appliquent maintenant la précision FPCR, avec
la plage d'exposant simple/double et les exceptions OVFL/UNFL/INEX2. NaN/SNaN,
zéros signés, infinis et dénormalisés suivent les fonctions SoftFloat d'Hatari.

**FMOVECR.** Les offsets indéfinis utilisent les onze motifs silicium
`fpp_cr_undef`, leurs ajustements de mantisse et les codes de condition particuliers.
Les wrappers d'arrondi préservent les NaN et les zéros non canoniques et normalisent
les dénormalisés. Les constantes restent en plage d'exposant étendue.

**Décimal empaqueté.** Nouveau `SoftFloatDecimal.hpp`, port des conversions
`softfloat_decimal.c` et de l'emballage 96 bits `fp_to_pack/from_pack` : 17 chiffres,
quatre arrondis, k positif ou ≤ 0, grands exposants, NaN/SNaN. Plus de passage
par `strtod` ou `snprintf`. INEX1 entrant et INEX2 sortant sont conservés jusqu'au
Response CIR, avec la priorité correcte si l'opération lève une autre exception.
La revue a trouvé deux familles de décalages indéfinis dans les chemins amont :
zéro décimal avec exposant non nul et étendu non canonique. Le premier garde son
signe ; le second produit OPERR+NaN en sortie P. Ces gardes sont testées séparément
de l'oracle. Le k dynamique reste fixé à 17 (registre CPU Dn inaccessible).

**Bancs conservés dans le dépôt**, compilant les véritables fonctions de l'oracle
épinglé `f0736b24` dans un répertoire temporaire, sans ROM propriétaire :

- `tools/test_fpu_unary_oracle.py --check-mutation` : **1 443 cas, zéro écart** ;
  rétablir l'ancien comportement produit 507 échecs.
- `tools/check_fmovecr_oracle.py` : **2 048 cas, zéro écart**, valeur étendue et FPSR.
  Les mutations table/ajustements/CC/NaN sont détectées. Les offsets $40–$7F
  exercent la fonction ROM par CIR ; le décodeur F-line d'Hatari est hors de ce banc.
- `tools/test_fpu_decimal_oracle.py --sanitize` : **161 348 contrôles, zéro échec**,
  comparaisons de conversion/emballage et gardes sous UBSan. Une revue indépendante
  de 668 cas limites passe aussi ASan/UBSan.

La mini-ROM CIR passe de **23 à 52 groupes de tests**, y compris la livraison
INEX1, sa combinaison avec INEX2, les priorités SNAN/OPERR, l'effacement EXC et
l'accumulation AEXC. La ROM suivie a été régénérée et comparée à une génération
indépendante. Aucun champ d'état FPU ajouté ; le format reste v20.

**Validation globale** : build Release puis `tools/run_all.py --tier full` réussis
sur macOS arm64, boot GUI inclus (hors bac à sable macOS). Les 52 groupes FPU et
les 20 étalons pixel disponibles passent. Quatre étalons pixel, Cubase Lite et le
diagnostic MegaSTE restent non exécutés faute de données propriétaires.

## Fidélité matérielle : vidéo STE 336 px, précision FMOVECR, géométrie FDC (2026-10-18)

**Vidéo STE.** La séquence `$FF8265>0` puis `$FF8264=0`, dans les 40 cycles de la
même VBL, active maintenant les 16 pixels supplémentaires à gauche. Le latch
persiste entre trames ; les écritures pendant l'affichage s'appliquent en fin de
ligne. Le compteur MMU, la consommation de 168 octets par ligne et les priorités
des retraits de bordure suivent les branches d'Hatari. Les métadonnées de scroll,
prefetch et latch sont conservées pour chaque ligne, même avant la première
écriture palette : une palette tardive ne transforme plus rétroactivement des
lignes 320 px en 336 px.

Cinq étalons libres `scroll_336*` viennent du générateur existant et de l'oracle
épinglé `f0736b24` : séquence octet, séquence mot, délai dépassé, annulation et
activation mi-écran suivie d'une palette tardive. **0 pixel divergent sur les cinq**.
L'ancien code diffère de 1 544 pixels sur les deux activations simples ; la revue
croisée a exposé le défaut de métadonnées tardives (1 310 pixels avant sa correction).
L'auto-test Glue STE vérifie aussi la limite 40/44 cycles, le changement de VBL,
les combinaisons de bordures et la restauration de la séquence en cours.

**Sauvegardes : format v20.** Les trois nouveaux champs du Shifter sont sérialisés
(6 octets) et le bit de validité des métadonnées par ligne est contrôlé. Les états
v19 et antérieurs sont refusés explicitement ; aucun convertisseur n'est fourni.
Le test de déterminisme avec le latch actif retrouve le même écran et les mêmes
octets d'état après restauration ; le refus d'un véritable état v19 a été vérifié.

**FPU.** FMOVECR arrondit désormais la mantisse selon la précision FPCR après
l'ajustement de la table ROM, en gardant la plage d'exposant étendue. Les drapeaux
INEX2 remontent aussi quand une constante exacte en étendu devient inexacte en
24/53 bits. Banc CIR **14 → 23 tests**, ROM suivie régénérée : les nouveaux cas
couvrent les quatre arrondis, la précision double/réservée, les grands exposants
et INEX2. FSGLMUL/FSGLDIV et FMOD étaient déjà portés, contrairement au TODO ; ils
reçoivent des régressions dédiées. Quatorze attentes ont été comparées au vrai
`softfloat.c` d'Hatari, et les mutations des chemins d'arrondi font échouer les tests.
Restent FMOVE/FABS/FNEG selon FPCR, le décimal empaqueté et les offsets FMOVECR indéfinis.

**FDC.** Après WRITE SECTOR ou WRITE TRACK du secteur de boot, les accès suivants
utilisent la nouvelle géométrie BPB, comme `Floppy_FindDiskDetails` chez Hatari.
Une face retirée répond RNF en lecture et en écriture, sans altérer son ancien
contenu. WRITE TRACK conserve les offsets validés pour le transfert courant.
La revue croisée a trouvé une conséquence pour MSA : une géométrie BPB valide
pour les accès peut être impossible à encoder (160 pistes, ou nombre de pistes
non entier). Le ré-encodage utilise alors le découpage initial du conteneur et
préserve tous les octets, nouveau BPB compris. Tests par DMA, WRITE TRACK et
persistance/remontage du fichier MSA ; le témoin initial produisait trois échecs.
**Aucune conclusion sur STE_Test v1.9**, dont la cartouche et les ROM Atari sont absentes.

**Validation d'ensemble** : build Release complet puis `tools/run_all.py --tier full`
réussis sur macOS arm64, y compris le boot GUI. **488 assertions de logique, 62
assertions Glue STE, 23 tests FPU et 20 étalons pixel exécutés sans échec**.
Quatre étalons pixel, le séquenceur Cubase Lite et le diagnostic MegaSTE restent
sautés faute de leurs données propriétaires ; ils ne sont pas inclus dans ces résultats.

## Serveur : disquette à chaud, lecteur B débranché — demandes des bancs TOS File Cmd (2026-10-01)

**`insert A|B FICHIER` / `eject A|B`** changent la disquette en cours de session serveur,
comme la main de l'utilisateur, et `hello` annonce désormais les médias montés à l'instant.
Les premiers essais ont montré que le TOS ne voyait pas l'échange : TOSFC relistait l'ancien
contenu. Cause : la fenêtre de changement de média (WPRT forcé pendant l'éjection) durait 4
trames. Or le TOS ne lit WPRT qu'une VBL sur 8, en alternant les lecteurs (EmuTOS `flopvbl`,
comme Atari TOS), donc toutes les 16 VBL pour A. Elle dure maintenant **18 VBL**, comme
`FLOPPY_DRIVE_TRANSITION_DELAY_VBL` d'Hatari (« min of 16 VBLs »). Le changement à chaud du GUI
en profite aussi.

**`--drive-b off`** débranche le lecteur B (port de `FDC_Drive_Set_Enable` d'Hatari et de son
option `--drive-b off`). Un lecteur débranché vaut « aucun lecteur sélectionné » : pas
d'index, TR00/INDEX/WPRT éteints, et le Restore du TOS n'atteint jamais la piste 0. Le TOS
compte donc un seul lecteur : `_nflops` ($4A6) = 1, comme sous Hatari avec la même option
(vérifié à l'oracle). ⚠ EmuTOS ne crée **pas** de lecteur logique B: sur un ST à un lecteur
(`_drvbits` = A seul, Hatari idem) : le dialogue « Insert disk B: » n'existe qu'avec un TOS
Atari.

Garde : `tools/check_server_media.py` (palier `fast`). Un témoin dans C:\AUTO relit A: en
boucle et écrit ce qu'il voit sur le disque hôte. Le test vérifie insert, refus, eject,
réinsertion et `_nflops`, puis fait **16 échanges décalés d'une trame**, soit toutes les phases
de lecture du TOS. Avec l'ancienne fenêtre de 4 trames, il en rate 7 sur 16.

## Disque hôte GEMDOS : un appel n'est plus jamais servi deux fois (2026-10-01)

Signalé par TOS File Cmd : avec Verify, la relecture de `C:\DISK.ST` échouait. Le programme
faisait 22 `trap #1` Fread, mais l'hôte en servait 23 et un bloc de 32 Ko était sauté en
silence. Cause : l'opcode magique de la cartouche ($0008) était traité **avant**
`execute()`. Quand une IRQ (VBL, Timer C) était prenable à cette frontière, l'appel hôte
était fait, puis l'IRQ prise, et le `rte` revenait sur l'opcode, qui était donc rejoué.
Hatari traite l'opcode dans son gestionnaire d'instruction ; NeoST fait de même via un délégué
Moira `illegalOpcodeHook` (patch vendorisé, `extern/moira/NEOST_VENDOR.md`). Même cause pour
le défaut `--fastfdc` de TOSFC (`fastfdc_format.py`, un Fread de 2 octets rejoué) : il
réapparaît sur l'ancien code et disparaît avec le correctif.

Garde : auto-test série **`gemdos_irq`** (`tools/make_gemdos_irq_test.py`, palier `fast`).
`C:\AUTO\GDIRQ.PRG` fait 3 000 Fwrite et 3 000 Fread contrôlés (retour, octets,
`Fseek(0,h,1)`) pendant que VBL et Timer C tournent. Puis `gdforced` fait 24 Fread où l'IRQ
est rendue prenable pile à la frontière de $0008 (masque à 7, attente, entrée dans le
gestionnaire par un `rte` à $2300). Les trois verdicts échouent sur l'ancien code.

## Identité de build et trace GEMDOS parlante — retours de TOS File Cmd (2026-09-23)

Un client externe du protocole `--server` a perdu une matinée sur un `build/neost-headless`
**périmé** : un banc échouait cinq fois de suite, un rebuild l'a « corrigé », et rien ne disait
quel NeoST il pilotait. Désormais `cmake/BuildInfo.cmake` grave à **chaque build** le commit
git (hash court, `+xxxxxxxx` = empreinte des modifications non commitées, `nogit` hors dépôt)
et l'horodatage ISO ; `--version` de `neost` et `neost-headless` les affichent, et `hello`
répond `commit=… built=…` — un banc compare au `git rev-parse` des sources et refuse un binaire
plus vieux. Le fichier généré n'est réécrit que si l'identité change : un rebuild sans
modification ne recompile ni ne relie rien.

`NEOST_GEMDOS_TRACE=1` disait `call 0x3E at PC …` et rien du résultat. Il nomme maintenant
l'appel, montre le handle quand il y en a un, et termine par **qui a répondu** :
`-> host d0=-37 (EIHNDL)` ou `-> TOS` — la ligne qu'il fallait pour trancher entre « le lecteur
hôte a refusé » et « le handle n'était pas à lui et TOS a répondu ».

Trouvé en validant : le palier `fast` accusait le rendu pour deux raisons étrangères à
NeoST. `compare_screenshot.py` lit désormais les PNG 8 bits **sans ffmpeg** (décodeur zlib en
Python pur, 0,6 s l'image ; ffmpeg ne sert plus qu'aux JPEG et PNG exotiques) — un ffmpeg
Homebrew à la bibliothèque x265 disparue faisait échouer `trace_odd` et `scroll_8264` par
SIGABRT. Et le boot GUI de `run_all.py` passe la disquette **explicitement** : sans elle, il
montait le lecteur A du `neost.cfg` de l'utilisateur, où un banc tiers avait laissé une image
qui rendait une capture uniforme.

## Pilotage externe : menu, spécification du protocole, recherche d'adresses (2026-09-05)

Pour qu'un planner externe s'y mette vite : **`tools/opendst.py`**, un verbe et le reste de la
ligne (`server`, `memdiff`, `explore`, `oracle`, `compile`, `equiv`, `hatari`, `doc`) ;
`docs/SERVER.md` § 0 « démarrer en cinq commandes » et § 5 **spécification complète du
protocole serveur** (transport, forme des réponses, format des champs, bornes, sémantique du
compteur de trames et du joystick tenu, garanties, coûts) — de quoi écrire un client dans
n'importe quel langage sans lire le C++ ; « paralléliser » = N serveurs, cellules par fichiers.

**`tools/opendst_memdiff.py`** : le premier travail sur tout nouveau jeu — trouver en RAM la
position, les munitions, le numéro d'écran — par diff d'états pilotés par le serveur.
Candidats = (change avec l'entrée) − (change avec le temps), exact grâce au déterminisme,
512 Ko en 0,4 s, lecture `peek` sans effet de bord. Auto-test EmuTOS : compteurs TOS exclus,
trace joystick trouvée en 6 octets.

## Pilotage externe déterministe de NeoST (2026-09-04)

**But** : rendre `neost-headless` conduisible par un programme tiers — planner, fuzzer,
explorateur d'états façon Go-Explore — et comparable à Hatari sur un même script
d'entrées. Tout est documenté dans [`docs/SERVER.md`](docs/SERVER.md).

**Entrées.** `--joy-script` ne posait **qu'un bit à la fois** : ni tir en mouvement, ni
dynamite de Rick Dangerous (feu+bas). La grammaire devient un sur-ensemble
rétro-compatible — combinaisons `[UF]`, masque brut `[$88]` (préfixe obligatoire : sans
lui « DF » est ambigu), répétition `TOKEN*N`, total borné à 10 M de trames, commentaires
`#` — plus `--joy-script-file` pour les rollouts qui ne tiennent plus sur `argv`. Un
script fautif est **refusé avant le boot** au lieu d'être traduit en « neutre ». La
grammaire est de la logique pure (`src/util/JoyScript.hpp`), couverte à la valeur près par
`neost-selftest`.

**Observation.** `--probe NOM=ADR:LEN`, `--probe-every N`, `--hash-ram ADR:LEN` émettent
une ligne par échantillon sur **stdout** (journaux sur stderr). Lecture par `Bus::peek8` :
**sans effet de bord**. Une première version passait par `read8` pour la MMIO — un
`--probe FF9200:2` sur STE **terminait le processus** (bus error d'un registre whitelisté
en accès octet, levée hors du `try/catch` de Moira : le piège que `Bus::dmaRead8`
documente déjà). D'où le choix assumé : l'espace I/O n'est pas sondable.

**Mode serveur** (`--server`) : boucle de commandes stdin/stdout avec des emplacements
d'état **en mémoire**. Un rollout entier = un aller-retour. L'équivalence avec la boucle
`--frames` est un **verdict du palier `fast`** (`tools/run_server_equiv.py`) — et il est
MUTATION-TESTÉ : une inversion posant l'entrée après la trame le fait rougir sur la bonne
ligne.

**Save-states plus rapides.** Le mode serveur devait supprimer un coût de lancement de
processus estimé à ~20 ms ; la mesure a démenti : le lancement pèse ~3 ms, et le coût
dominant était **`loadState` lui-même à 21,6 ms** — CRC-32 calculé **bit à bit**, payé
deux fois, plus une sérialisation complète pour le filet de sécurité. Table de CRC (mêmes
valeurs, format inchangé, états existants toujours lisibles) et filet sérialisé sans CRC :
reprise **21,6 → 3,9 ms**, sauvegarde **10,2 → 2,6 ms**. Le GUI (F7/F8) en profite autant.

**Oracle différentiel** `tools/opendst_oracle.py` : *pour tout script d'entrées, NeoST ≡
Hatari*. Deux obstacles levés côté oracle, dans un patch enfin **versionné**
(`tools/hatari_neost_oracle.patch`, `extern/hatari` étant gitignoré) : un script joystick
**daté par VBL** (`--cmd-fifo` ne connaît que des touches et tourne en temps réel) et une
**graine figeable** (`HATARI_SEED`). Alignement en deux passes, parce qu'ancrer sur une
scène d'attente ne suffit pas. ⚠ Limite mesurée : le décalage NeoST↔Hatari **saute à
chaque chargement disque** (−7 / −11 / −110 / −200 trames sur Super Sprint), donc une
comparaison n'est fiable que si l'ancre et la cible n'en sont pas séparées. Contrôle
négatif fait : sans le script côté Hatari, aucune trame identique sur 241 (la plus proche
à 2 280 px) ; avec, **0 px**.

**Client d'exemple** `tools/opendst_explore.py` : boucle Go-Explore minimale sur le mode
serveur. 60 itérations en 13,5 s sur Rick Dangerous depuis un état en jeu, 56 cellules
relisibles par `--load-state`.

**Deux chasses aux bugs** sur l'ensemble (16 défauts, dont 4 de ma conception : un verdict
aveugle, une explication fausse écrite dans le code, quatre correctifs perdus par une
restauration de sauvegarde, une couverture retirée sans raison).

## Numéros de version sautés

Cette section existe pour qu'un trou dans la numérotation ne soit jamais SILENCIEUX —
`tools/check_release.py` échoue tant qu'un numéro sauté n'y figure pas.

- **0.5.3 — jamais utilisée.** Le bump du 2026-08-23 (`dec5929`, « Version 0.5.4 ») est
  passé directement de 0.5.2 à 0.5.4 : aucun tag, aucune entrée de CHANGELOG, aucun
  artefact publié sous ce numéro. **La raison du saut n'est pas consignée** et elle
  n'est pas reconstituable depuis l'historique — on l'écrit tel quel plutôt que
  d'inventer une explication.

## Le PSG grésillait dans Super Hang-On : un digidrum à 45 kHz décimé de 61 % (2026-09-02)

Rapport utilisateur : « le PSG grésille dans Super Hang-On ». C'était un vrai défaut, et
l'inventaire des divergences le portait depuis longtemps — mais sous-évalué.

**Ce qui a été écarté d'abord.** Pas une sous-alimentation audio : mesuré à **×35 le temps
réel** sur ce titre, la boucle d'émulation a 35 fois la marge nécessaire. Pas non plus une
saturation : aucun échantillon près de la butée sur 40 s.

**La cause.** `YM2149::synthesizeFrame` datait chaque écriture de registre en
**échantillons HÔTE** (`e.cycle * frames / frameCycles`), soit une grille de 20,8 µs à
48 kHz, au lieu de la grille interne du modèle YM (250 kHz, 4 µs).

Super Hang-On joue un **digidrum 3 voies** : son mixeur pose `R8`, `R9`, `R10` — les trois
registres de volume — pour chaque instant d'échantillon. Mesuré (`NEOST_YMEV_DIAG=1`) :
897 écritures par trame, en **groupes de 3** espacés de 524 cycles, soit **15,3 kHz**
d'instants sonores. L'histogramme des écarts le prouve sans ambiguïté — **66,7 % sous
32 cycles, 33,3 % au-delà de 64, presque rien entre les deux** — et la trace nomme les
registres : `R8@134518 R9@134526 R10@134546`, puis le groupe suivant 524 cycles plus loin.

Le défaut n'est donc PAS une perte d'échantillons : sur la grille hôte, 350 offsets
distincts suffisaient pour 299 groupes, aucun groupe n'était perdu. C'est un **JITTER DE
DATATION**. Une période de 65,3 µs quantifiée sur une grille de 20,8 µs sort en 3 ou 4 pas
— 62,5 ou 83,3 µs — soit **±30 % de gigue sur la période** d'un flux à 15,3 kHz. Cette
modulation de période est exactement ce qui fabrique du bruit de bande large : le
grésillement entendu. Sur la grille 250 kHz la même période sort en 16 ou 17 pas (64 ou
68 µs), soit ±3 %.

**Le correctif** pose les écritures sur la grille **250 kHz**, la cadence interne du modèle
YM, au lieu de la grille de sortie. Le rééchantillonneur pondéré qui existait déjà
(`nextResampleWeightedN`) fait alors sa moyenne sur ~5,6 pas internes par écriture : le flux
est **filtré** au lieu d'être décimé. C'est ce que fait Hatari, qui appelle `Sound_Update`
avant chaque `Sound_WriteReg` (psg.c:346). En pratique : `synthBlock` est scindé en
`applyRegs` + `renderHost`, et `synthesizeFrame` génère le 250 kHz par segments délimités
par les événements.

**Vérifié à l'oracle**, spectre sur la même fenêtre de 4 s (audio extrait de l'AVI d'Hatari) :

| | <1k | 1-3k | 3-6k | 6-10k | 10-16k |
|---|---|---|---|---|---|
| NeoST **avant** | 92,5 % | 3,1 % | 2,3 % | 1,4 % | **0,5 %** |
| NeoST **après** | 93,5 % | 2,8 % | 2,0 % | 1,2 % | **0,3 %** |
| Hatari | 93,8 % | 2,5 % | 2,0 % | 1,2 % | **0,3 %** |

NeoST rejoint l'oracle exactement dans les bandes où tombait le repliement, et l'énergie
revient au fondamental.

⚠ **Ce qui reste « non résolu » ne doit PAS l'être.** 37,5 % des écritures tombent
encore dans un pas 250 kHz déjà occupé — ce sont précisément `R9` et `R10`, qui
appartiennent au MÊME instant sonore que le `R8` qui les précède de 8 et 28 cycles. Les
séparer synthétiserait les états transitoires de 1 à 3,5 µs où une voie est à jour et pas
les deux autres : ce n'est pas du signal, c'est l'ordre d'écriture du 68000, et le
passe-bas C10 du STF (~7,6 kHz) l'efface de toute façon. Les résoudre AJOUTERAIT du bruit.
Hatari ne les sépare pas davantage.

📌 **Leçon, et une correction que je me fais à moi-même.** La ligne existait dans
`docs/HATARI_DIVERGENCES.md`, classée « basse », avec la mention « jitter ≤ 21 µs
(sync-buzzer) ». Le mécanisme était le bon — c'est bien un jitter — mais la borne « ≤ 21 µs »
était présentée comme négligeable, or elle ne l'est que rapportée à une période longue. Sur
un digidrum à 15,3 kHz (période 65 µs), 21 µs valent ±30 % : le même chiffre devient
audible. **Ma première rédaction de cette entrée disait « 61 % du flux perdu » — c'était
faux**, et c'est l'histogramme des écarts, mesuré ensuite, qui l'a montré : les 61 %
étaient les trois registres d'un même instant, dont la fusion est correcte. Le correctif et
sa validation à l'oracle ne changent pas ; l'explication, si.

Instrument conservé : `NEOST_YMEV_DIAG=1` imprime, par trame, le nombre d'écritures, le
nombre d'instants sonores distincts, et combien chacune des deux grilles en résout.

## Un réglage de sensibilité pour la souris émulée (2026-09-02)

Demandé à l'usage : une souris hôte à très haute résolution rend le pointeur du ST
inutilisable.

**Le problème.** La souris du ST est mécanique — environ 200 points par pouce — et le
TOS n'offre aucune accélération réglable digne de ce nom. NeoST transmettait le delta
de la souris hôte **tel quel** à l'IKBD. Une souris moderne à 1600, 3200 ou 8000 dpi
envoie donc jusqu'à 40 fois plus de pas pour le même geste : le pointeur GEM traverse
l'écran au moindre mouvement, et viser une icône devient un exercice de patience.

**Le réglage** : un curseur *Emulated mouse speed* sur la page **Input** de la fenêtre
Configuration, de 0,05× à 4,00×, avec un bouton *Reset*. Il divise (ou multiplie) le
delta hôte avant l'IKBD. **1,00× est le défaut et reproduit exactement le comportement
d'avant** — une configuration existante, qui n'a pas la clé, se comporte à l'identique.
Persisté en `mousespeed=` dans `neost.cfg`, appliqué au bureau **comme en borne** (c'est
le seul chemin de MOUVEMENT vers le ST : les autres appels à `Ikbd::mouseEvent` ne
portent que les boutons).

**Le point délicat n'est pas la multiplication, c'est le RESTE.** Sous 1,0, la plupart
des deltas mis à l'échelle valent moins d'un pas entier. Les tronquer sans les reporter
ferait perdre **tous** les petits mouvements : la souris ST ne bougerait plus du tout
sur un déplacement lent — c'est-à-dire exactement au moment où le réglage sert. La règle
vit donc dans `src/util/MouseScale.hpp`, isolée pour être exerçable : `selftest_logic`
vérifie qu'à 0,25× le premier pas tombe bien au 4ᵉ appel, et surtout la CONSERVATION
(3000 px hôte à 0,3× → 900 pas ST à ±1 près), le signe des deltas négatifs, et le
bornage défensif.

⚠ **NaN est traité, et ce n'est pas de la bureaucratie** : `int(NaN)` est un
comportement indéfini, et un reste devenu NaN figerait la souris ST pour toute la
session. Un `mousespeed=nan` venu d'un fichier corrompu retombe donc sur 1,0 — la même
leçon que celle payée sur `volume=`/`mix_*` (cf. `mixGain`, AppConfig.cpp), appliquée
cette fois du premier coup. Le plancher n'est pas 0 non plus : à 0 la souris serait
figée sans que rien ne le dise.

**Périmètre** : bureau et borne. Les frontends **web et Android ne sont pas touchés** —
ils ont leur propre chemin souris et leurs propres réglages, et je n'ai pas de moyen de
les vérifier ici.

## A42 soldé : l'élection de l'IRQ MFP voit enfin tout le lot de dispatch (2026-09-03)

Suite et fin du dossier ouvert la veille. Le port de `MFP_UpdateNeeded` était PARTIEL :
l'élection ne voyait qu'une entrée à la fois parce que `Machine` fait suivre chaque
callback d'ordonnanceur d'un `cpu.updateIpl()` — 18 sites — qui la déclenchait aussitôt.

**L'exhibiteur d'abord**, comme le TODO l'exigeait. Mais en **table de vérité** plutôt
qu'en étalon pixel : la règle se teste sur la puce nue en quatre lignes, là où un
programme ST aurait demandé deux handlers, un journal et un rendu pour une observation
moins directe. Ajouté à `mfp-selftest` (31 → 35 contrôles) :

- Timer D (priorité BASSE) arrive avant Timer A (HAUTE) → **c'est D qui est servi** ;
- l'ordre des `raiseAt` est indifférent, c'est la DATE qui tranche ;
- à date ÉGALE, la priorité reprend ses droits ;
- plus ancienne ET prioritaire → pas de conflit.

Vérifié par mutation : `NEOST_MFP_BATCH=0` fait échouer le premier cas — `got=13`
(Timer A, plus récent mais plus prioritaire) au lieu de `want=4`. C'est exactement le
défaut que corrige Hatari (2013/04/21, « fix Fuzion CD Menus 77, 78, 84 »).

**La refonte.** `Scheduler::setDispatchHooks` borne le LOT — garde RAII et compteur de
profondeur, parce que `runTo` est ré-entrant (`addStolenCycles` du blitter). `Machine` y
suspend l'élection MFP pendant le lot et la tranche UNE FOIS à la fin, avant de relire
l'IPL : l'ordre d'Hatari (`CycInt_Process`, puis `MFP_UpdateIRQ_All(0)`, puis IPL).
Les `cpu.updateIpl()` des callbacks sont **laissés en place** : le CPU est arrêté pendant
le lot et Moira ne relit sa broche qu'à une frontière d'instruction, donc les recalculs
intermédiaires n'ont aucun effet observable — les retirer aurait été une seconde refonte
pour rien. Verrou d'A/B : `NEOST_IPL_BATCH=0`.

**Ce que ça change, mesuré** : le groupement passe de **0** à **123** entrées groupées sur
Super Hang-On (sur 1 000 123) et **1 240** sur le bureau EmuTOS (sur 17,6 M) — environ
1 entrée sur 10 000. « Rarissime », comme l'inventaire l'annonçait, mais non nul, et
désormais servi dans le bon ordre.

⚠ **Effet de bord assumé, et il fallait le regarder avant de le classer.** `dmasnd_poll`
se décale de 288 px : cet étalon arme la VBL (`sr=$2300`), donc l'instant où l'exception
est prise bouge d'un cheveu et la phase du poll avec. L'écart est **structurellement nul**
— mêmes 61 valeurs distinctes, même histogramme de deltas `{6:47, 0:39, 8:12, 4:1}`, une
seule position à 2 octets près (`0038` → `003A`). La propriété que l'étalon contraint — le
compteur n'avance qu'au HBL — est intacte. Référence re-posée. Sa note dit ce qui la
justifie **et ce qui ne la justifie pas** : c'est un snapshot sans oracle (Hatari ne se
reproduit pas dessus), il ne peut donc pas arbitrer laquelle des deux phases est juste ;
ce qui la fait re-poser est que le nouvel ordre est celui d'Hatari, pas une mesure pixel.

## CI : les deux téléchargements du job Android n'avaient aucun filet (2026-09-02)

Le workflow *Artefacts* a échoué sur le push du 2026-09-02, sur le seul job `android` :

```
An error occurred while preparing SDK package NDK (Side by side) 27.2.12479018:
Error on ZipFile unknown archive.
```

Archive tronquée au téléchargement du NDK. **Aléa confirmé** : le même job, sans aucune
modification côté Android, est repassé au push suivant. Mais `publish` dépend des huit
paquets — donc **un aléa réseau suffit à bloquer une release**, et c'est exactement ce qui
avait empêché la 0.6.1 de sortir (l'`apt-get install` sans `update` de `linux-bionic`).

Audit du job : **deux** étapes réseau sans reprise, et aucune des deux n'en avait.
- `sdkmanager --install` (SDK/NDK/CMake) : 3 tentatives, en **purgeant le NDK
  partiellement installé** entre deux — sans quoi une extraction à moitié faite peut être
  reprise telle quelle et échouer à l'identique.
- `packaging/android/fetch_sdl.sh` (clone SDL2) : même motif, avec purge de `extern/SDL2`
  entre deux tentatives. C'est nécessaire pour une raison propre à ce script : son garde
  d'entrée teste `-d extern/SDL2/.git`, donc un clone interrompu laisserait un arbre
  PARTIEL que le tour suivant prendrait pour une installation valide.

Les deux échouent explicitement après 3 tentatives (« ce n'est plus un aléa ») plutôt que
de passer en silence. Logique vérifiée dans les deux sens sous `set -eu` : succès après
échecs transitoires, et code 1 après trois échecs consécutifs.

## L'élection de l'exception MFP : la règle chronologique existait mais ne pouvait jamais s'appliquer (2026-09-02)

Suite du dossier MFP. En comparant `MFP_InputOnChannel` à `Mfp::raiseAt` — fonction
entière, `else` compris — les deux sont identiques ligne pour ligne. L'écart était
ailleurs, dans QUAND l'élection a lieu.

**La règle d'Hatari.** Une ENTRÉE d'interruption ne déclenche pas l'élection : elle pose
son bit pending et sa date, puis marque « à faire » (`MFP_UpdateNeeded = true`). L'élection
vient plus tard, une fois toutes les entrées reçues. Son propre commentaire
(mfp.c:1084-1087) l'explique : « *As we can have several inputs during one CPU instruction,
not necessarily sorted by Interrupt_Delayed_Cycles, we must call MFP_UpdateIRQ() only later
in the main CPU loop, when all inputs were received, to choose the oldest input's event
time* ». C'est ce qui rend opérant le test `Pending_Time[Int] <= Pending_Time_Min` de
`MFP_InterruptRequest` (2013/04/21, « fix Fuzion CD Menus 77, 78, 84 »).

**Le défaut.** NeoST avait bien `pendingTime_[]`, `pendingTimeMin_` et le test
chronologique dans `checkPendingInterrupts` — mais il élisait IMMÉDIATEMENT à chaque
`raiseAt`, et `updateIrq` remet `pendingTimeMin_` à l'infini en sortant. Le minimum était
donc consommé avant l'arrivée de l'entrée suivante : la règle avait **toujours un seul
candidat** et ne pouvait rien départager. Une entrée plus récente mais plus prioritaire
l'emportait, là où le 68901 sert la plus ancienne.

**Ce qui est porté.** `raiseAt` n'arme plus qu'un drapeau ; l'élection est faite par
`flushIrqUpdate()`, appelé au calcul d'IPL (`neostUpdateIpl`, l'équivalent NeoST de la
boucle CPU) et en fin de `Mfp::updateTimers` (≙ mfp.c:689, avec l'horloge courante comme
date de front, comme Hatari). Les paires d'entrées d'une même fonction — `TXERR`→`TXEMPTY`,
`RXERR`→`RXFULL` — sont désormais départagées correctement. Verrou : `NEOST_MFP_BATCH=0`.

⚠ **CE QUI RESTE, mesuré et dit plutôt qu'habillé.** Chez Hatari le flush est PAR
INSTRUCTION ; chez NeoST il est par CALLBACK, parce que `Machine` fait suivre chaque
callback d'ordonnanceur d'un `cpu.updateIpl()` — 18 sites. Deux timers MFP échus dans le
même `runTo` sont donc encore élus séparément. Compté sur Super Hang-On : **0 groupement
sur 1 000 000 d'entrées**, la fenêtre se refermant aussitôt. Conséquence honnête : ce port
**ne change aucune image** — A/B à 0 px sur Super Hang-On, `mfp_poll`, `blitter_timer` et
`trace_odd`. Il rend la règle opérante là où elle peut l'être, sans prétendre couvrir le
cas inter-callbacks. Le fermer demande de sortir `updateIpl()` des callbacks pour un unique
appel en fin de dispatch : une refonte du pilotage de l'IPL, à faire séparément et avec son
propre filet — pas en fin de session.

## Les trois autres pistes « Super Hang-On » d'Hatari, instruites (2026-09-02)

Le nom du jeu apparaît **quatre fois** dans les sources d'Hatari. Après `MFP_UpdateTimers`,
les trois restantes ont été lues et confrontées à NeoST — deux étaient déjà couvertes, la
troisième manquait.

**Déjà porté — délai de 4 cycles sur la montée d'IRQ** (mfp.c:107, 2013/03/01) :
`kIrqDelayToCpu`, `irqTime_`, source `Scheduler::MFP_IRQ` armée à `irqTime_ + 4`, et le cas
« délai déjà écoulé » qui prend l'exception à la frontière courante plutôt qu'une
instruction plus tard.

**Déjà correct par construction — bit pending posé deux fois avant l'IACK**
(video.c:320, 2013/05/03) : NeoST modélise HBL et VBL par des BOOLÉENS effacés à
l'acquittement et lus comme un NIVEAU pour l'IPL. Poser le bit deux fois s'y confond
naturellement en une seule interruption, là où Hatari a dû ajouter du code pour l'obtenir.
Le commentaire de `Cpu68k.cpp:51-52` disait déjà « ≙ pendingInterrupts = 0 ».

**Manquait — cycles d'écriture dans `MFP_IRQ_Time`** (mfp.c:113, 2013/03/14, « properly fix
Super Hang On ») : Hatari date une écriture MMIO à `currcycle + 4`,
« *the number of cycles when the write will be completed* ». NeoST datait ses IRQ nées
d'une écriture registre MFP à `liveNow()` — or sa propre convention veut que la fin d'accès
soit à **+2** (Moira facture déjà le SYNC de tête ; c'est écrit dans
`Cpu68k::cyclesIntoInstr`, et le Shifter l'applique à ses écritures palette). Les IRQ du MFP
étaient donc antidatées de 2 cycles, et comme la visibilité CPU court depuis cet instant,
l'exception partait 2 cycles trop tôt. Corrigé sur les 9 sites (`Mfp::writeEventTime`).

⚠ **Ce qui n'est PAS démontré, et je le dis plutôt que de l'habiller** : à la valeur juste,
ce port ne change aucune image mesurée — sur Super Hang-On en jeu, `+0` et `+2` rendent la
même trame au pixel près. Ce qui est démontré, c'est que le chemin pilote réellement
l'émulation : `NEOST_MFP_WRITE_END=40` déplace 24 773 px sur cette même trame. C'est donc un
port de FIDÉLITÉ adopté sur la lettre d'Hatari, pas sur un pixel. Et `mfp_poll` ne peut pas
l'arbitrer : son programme masque les IRQ (`SR=$2700`), il reste à 0 px même à 40 cycles de
décalage — utile à savoir avant de croire cet étalon omniscient.

## Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)

Suite du rapport « des bandes pleine largeur, à n'importe quelle hauteur, de temps en
temps, souvent noires ou blanches ». Deux correctifs d'affichage plus tard, l'utilisateur
voyait toujours le défaut et a demandé de chercher du côté des autres émulateurs. C'était
la bonne idée : **Hatari nomme ce jeu et ce symptôme dans son propre journal.**

`mfp.c:135`, entrée du 2022/01/27 :

> *Call MFP_UpdateTimers / CycInt_Process before accessing any MFP registers, to ensure
> MFP timers are updated in chronological order (**fix the game Super Hang On**, where
> `bclr #0,$fffffa0f` to clear Timer B ISR sometimes happens at the same time that Timer C
> expires, which used the wrong ISR value and gave **flickering raster colors**)*

« Flickering raster colors » : des lignes rendues avec la palette de leur voisine, donc des
bandes pleine largeur, à hauteur arbitraire, par intermittence. Le symptôme, mot pour mot.

⚠ **Et j'avais porté ce correctif le matin même, avant de le retirer.** L'entrée écrite
alors — « correctif prescrit RÉFUTÉ À LA MESURE, ne pas re-tenter » — reposait sur un seul
chiffre : le port faisait passer l'étalon `mfp_poll` de 80 à 88 px contre l'oracle. **Ce
chiffre était un artefact**, mesuré AVANT la correction de l'échéance arrondie de
`readTimerData` — le vrai défaut de cet étalon, corrigé quelques heures plus tard le même
jour. Sur une base saine, le port est **neutre sur `mfp_poll` : 0 px contre l'oracle**. Il
n'y avait jamais eu de raison de le rejeter, et le rejet avait été inscrit dans
l'inventaire avec une consigne de non-répétition — exactement le genre de verdict faux qui
coûte plus cher qu'une case vide. `docs/HATARI_DIVERGENCES.md` porte la correction.

**Ce qui est en place** : `Scheduler::runMfpTimersTo` sert les timers délai
(TIMER_A/B_DELAY/C/D) échus avant chaque `Mfp::read8`/`write8`, à l'horloge live. Le
dispatch reste CIBLÉ sur ces quatre sources — un `syncTo` nu réactiverait le modèle
sync-driven réfuté (deadlock Enchanted Land) — et `now_` n'est pas avancé.

**Portée mesurée** sur une partie de Super Hang-On : **125 890 accès registre sur 1,4 M
(≈ 9 %)** trouvent un timer échu à servir. Le chemin travaille donc en permanence ; seule
sa conséquence visible — la course entre l'acquittement d'ISR et une expiration
concurrente — est occasionnelle, ce que le « *sometimes* » de Hatari dit déjà.
Sur une fenêtre de 60 trames en course, les images avec et sans le correctif sont
d'ailleurs **identiques** : la course ne s'y produit pas. Verrou d'A/B :
`NEOST_MFP_UPDTIMERS=0`.

📌 **Leçon de méthode, et elle est à mes dépens.** `CLAUDE.md` prescrit de comparer à
`extern/hatari/src` AVANT d'investiguer. Sur ce dossier j'ai fait l'inverse : trois passes
d'instrumentation sur l'affichage — cadrage, rééchantillonnage, capture de fenêtre — avant
de lire le journal d'Hatari, où le nom du jeu apparaît quatre fois. Un `grep -i 'hang.on'`
dans `extern/hatari/src` aurait donné la réponse en dix secondes.

## Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)

Rapport utilisateur : « des bandes complètes sur toute la largeur de l'écran, à n'importe
quelle hauteur, de temps en temps, souvent noires ou blanches », en jeu, dans l'interface.

**Ce qui a été éliminé, dans l'ordre.** Pas la passe CRT (l'utilisateur a vérifié : les
bandes apparaissent CRT éteint). Pas le framebuffer émulé : un détecteur de bande
intrusive (`NEOST_BAND_DIAG=1`) en trouve **0 sur 18 000 trames** en jeu. Pas une
déchirure : `runFrame()` puis `screen.update()` s'enchaînent dans la même itération.

**Il manquait l'instrument, et c'est la vraie leçon.** `--shot` ne rend que le
framebuffer ÉMULÉ : tout ce qui se passe entre lui et l'écran — cadrage, échelle,
filtrage, CRT — était **invisible au harnais**. D'où deux ajouts : `--shot-window P N C`
capture la FENÊTRE réellement composée (glReadPixels avant le swap), et
`NEOST_WBAND_DIAG=1` traque les bandes dans l'image affichée en ne relisant qu'une bande
verticale de 16 px — une bande pleine largeur la traverse forcément, et le coût reste
négligeable là où relire 2880×1800 coûterait 15 Mo par trame.

**La cause.** `stContentRegion` armait son verrou de 30 trames dès que la Glue signalait
une bordure ouverte — **sur une seule trame**. L'hystérésis ne protégeait donc que le
RETOUR : elle empêchait de rebasculer trop vite, mais rien n'empêchait de basculer sur un
transitoire isolé. Mesuré (`NEOST_FRAMING_DIAG=1`) sur Super Hang-On : à la trame 2, la
Glue rend `live=58+197` contre une zone active `29+200` — un transitoire de mise en route
vidéo, d'UNE trame — et le cadre passait de `top=29 h=200 w=320` à `top=29 h=226 w=416`
pour les **29 trames suivantes**. L'image saute, se redimensionne, et les BORDURES NOIRES
entrent dans le cadre. Sur le run de 12 000 trames : 11 968 au cadre normal, **29 au cadre
élargi**.

Et les deux mécanismes se composent : le cadre qui change fait varier l'échelle, donc —
en échantillonnage au plus proche voisin — la façon dont les lignes source retombent sur
les lignes écran. D'où des bandes à des hauteurs ARBITRAIRES pendant 0,6 s, puis un retour
à la normale. C'est exactement le symptôme décrit.

**Le correctif** exige que la bordure reste ouverte **3 trames consécutives** avant
d'élargir le cadre, en gardant l'hystérésis de relâchement. Une vraie démo overscan ouvre
ses bordures à CHAQUE trame : elle ne perd que 60 ms, imperceptibles. Un transitoire isolé,
lui, ne déclenche plus rien.

**Mesuré des deux côtés** :

| titre | avant | après |
|---|---|---|
| Super Hang-On (12 000 trames) | 11 968 normal + **29 élargi** | **12 000 / 12 000 normal** |
| Enchanted Land en jeu | `top=0 h=229 w=320` | inchangé |
| étalon `overscan_top` | `top=0 h=229 w=320` | inchangé |
| `closure` (overscan complet) | `top=0 h=276 w=416` | inchangé |
| bureau EmuTOS | `top=29 h=200 w=320` | inchangé |

📌 **Leçon.** Le commentaire d'origine annonçait « hystérésis pour ne pas basculer sur un
retrait d'une trame ». L'intention était juste ; le code ne la réalisait qu'à moitié —
il protégeait la sortie et pas l'entrée. Un garde-fou à moitié posé se lit comme un
garde-fou posé.

## Le zoom auto cadrait Enchanted Land sur 416 px de large pour une image de 320 (2026-09-02)

Signalé à l'usage : « l'autozoom devrait être meilleur avec Enchanted Land ». Il l'est, et
le défaut était double.

**Le cadre était trop LARGE.** `stContentRegion` ne connaissait que deux cas — zone active,
ou buffer entier — et décidait des deux sur un signal unique, `Shifter::bordersOpen()`. Or ce
signal est vrai dès qu'une bordure **haute, basse OU latérale** bouge. Enchanted Land n'ouvre
que le haut : son cadre passait quand même à 416 px pour une image qui n'en occupe que 320
(boîte de contenu mesurée : x 48..367, exactement la zone active), soit un zoom **1,3× trop
petit** avec deux bandes noires. Le pire est que le signal latéral existait dans la Glue mais
était **inatteignable** : son balayage par ligne était gardé par `if (!bordersTrick_)`, donc
sauté dès qu'un trick vertical avait déjà mordu.

**Le cadre ROGNAIT en hauteur.** La branche « bordure haute seule » remontait le cadre de
2 lignes en gardant la hauteur active : sur Enchanted Land elle coupait les 2 dernières
lignes de l'image, et sur l'étalon `overscan_top` les **29 lignes du haut**, que ce programme
dessine réellement (sa boîte de contenu commence à y=0).

**Ce qui tranche, et c'est mesuré.** La Glue compte désormais les lignes affichées dont le DE
déborde des cycles nominaux, au lieu de poser un booléen. Relevé le 2026-09-02 :

| titre | lignes élargies | contenu mesuré |
|---|---|---|
| Closure | **272-275 / 276** (99 %) | x 8..407 — déborde vraiment des deux côtés |
| Enchanted Land | **4 / 229** (2 %) | x 48..367 — pile la zone active |
| `overscan_top` | **5 / 229** (2 %) | x 44..367 |

Deux ordres de grandeur séparent les régimes ; le seuil est posé à un quart. Contrôle de
cohérence : sur `overscan_top`, les lignes qui portent des pixels à gauche de x=48 sont
**exactement 5** — ce sont les 5 lignes élargies, c'est-à-dire l'artefact de synchro et non
l'image. La règle les écarte à juste titre.

**Nouvelle règle** : verticalement, l'étendue que la Glue AFFICHE (plus de rognage) ;
horizontalement, les bordures latérales seulement si elles débordent sur une part
significative des lignes. L'hystérésis d'origine est conservée et généralisée — on retient
l'UNION des étendues vues pendant le latch, donc le cadre ne rétrécit jamais en cours de
scène et rien ne « respire ».

**Gain mesuré** sur Enchanted Land (contenu 320×197), hauteur d'image à l'écran :

| fenêtre | avant | après |
|---|---|---|
| 1920×1080 (16:9) | 909 px | 929 px (+2 %) |
| 1280×800 (16:10) | 606 px | 688 px (+13 %) |
| 1024×768 (4:3) | 485 px | 630 px (**+30 %**) |

Le gain est modeste en 16:9, où c'est la hauteur qui borne — c'est dit ainsi plutôt
qu'annoncé plus large. Sur les fenêtres moins larges il est très net.

⚠ **Effet de bord assumé** : `cW` est un PLANCHER (le frontend dessine tout le buffer quand
il tient, et ne rogne jamais en deçà), donc le passage de 416 à 320 ne cache rien — il
autorise seulement un zoom plus grand. Seul cas où il retire quelque chose : une fenêtre plus
étroite que ~1,41:1, où `overscan_top` perd jusqu'à 2 px de chaque côté — sur les 5 lignes
d'artefact ci-dessus, jamais sur l'image. En échange, le même étalon cesse de perdre 29 lignes.

**Instrument conservé** : `NEOST_FRAMING_DIAG=1` sur `neost-headless` imprime, par trame, la
zone active, l'étendue live, les deux moitiés du signal de bordure et le cadre décidé. Sans
lui, juger le cadrage demandait de regarder une fenêtre à l'œil — donc de ne rien pouvoir
mesurer. Le refactor du signal Glue est vérifié neutre : `bordersTrick_` garde exactement la
même valeur (OU des deux mêmes conditions), et les 25 étalons pixel sont inchangés.

## Un infini en décimal empaqueté sortait en chiffres arbitraires (2026-09-02)

Le dernier item « faisable sans oracle » de l'inventaire. Deux de ses trois points sont
faits ; le troisième ne l'est PAS, et c'est une décision, pas un abandon.

**±inf / NaN.** Le 68881 n'émet pas de BCD pour un infini ou un NaN : il recopie le motif
étendu, dont les 12 bits bas du premier mot valent alors `$FFF` — l'exposant « spécial » du
format P (`fp_from_pack`, fpp_softfloat.c:702). NeoST, lui, tombait dans son
`snprintf("%+.*e")` : la libc rend « +inf », et le parseur BCD tirait des chiffres
**arbitraires** des lettres de « inf ». Corrigé ; le payload d'un NaN traverse désormais
intact, vérifié sur une valeur témoin.

**k-factor > 17 → OPERR.** Le format P ne porte que 17 chiffres significatifs ; au-delà, le
68881 arme OPERR (softfloat_decimal.c:412-414). NeoST écrêtait à 17 **en silence**. Le test
ne vise que le k positif : un k négatif sélectionne le style point fixe, qui n'est pas
concerné.

Les deux sont gardés par les tests 13 et 14 du banc (`make_fpu_testrom.py`, 12 → 14 tests,
exécuté au palier `fast`), chacun vérifié par mutation.

⏸ **INEX1 n'est PAS posé, délibérément.** Chez Hatari le drapeau est `float_flag_decimal` →
`FPSR_INEX1` (fpp_softfloat.c:100), et il est armé sur la direction **décimal → étendu**
(`floatdecimal_to_floatx80`, softfloat_decimal.c:369) — pas sur la sortie, contrairement à ce
que la formulation de `TODO.md` laissait croire. Or NeoST approxime cette direction par
`std::strtod`, soit 53 bits pour 17 chiffres décimaux : **on ne sait pas** quand la conversion
a été exacte. Poser le drapeau à l'estime serait pire que ne pas l'avoir — un programme qui
teste INEX1 se fierait à une information parfois fausse. Le débloquer demande le vrai
`floatdecimal_to_floatx80`, c'est-à-dire le port de `softfloat_decimal.c` (492 lignes), qui
livrerait aussi la génération de chiffres bit-exacte et le style point fixe k ≤ 0. C'est ce
qui reste écrit dans `TODO.md`.

📌 Ce chantier illustre une limite de l'inventaire lui-même : sa puce disait « INEX1 sur
conversion inexacte » sans dire DE QUELLE DIRECTION, et il a fallu remonter au mapping
d'Hatari pour voir que le drapeau n'appartient pas au chemin qu'on était en train de corriger.

## Sur macOS, un fichier accentué du lecteur GEMDOS était introuvable (2026-09-02)

Un des deux items « faisables sans oracle » de l'inventaire des divergences. Il y dormait
depuis la 3ᵉ passe d'audit, classé MOYENNE et différé comme « spécifique plateforme ».

**Le défaut.** macOS rend les noms de fichiers en forme DÉCOMPOSÉE (NFD) : « café » y est
stocké « cafe » suivi de U+0301, l'accent aigu combinant — six caractères, pas cinq. NeoST
comparait ces octets tels quels au nom demandé par le programme Atari. Résultat : **un
fichier accentué du lecteur GEMDOS était introuvable depuis le TOS**, et le même dossier
n'exposait pas les mêmes noms sur macOS et sur Linux.

**Le correctif** suit la méthode imposée : `Str_DecomposedToPrecomposedUtf8`
(`hatari/src/str.c:726`) est porté en `neost::hostpath::precomposeUtf8`, avec sa table des
53 couples (lettre, marque combinante) → point de code précomposé reprise TELLE QUELLE — le
sous-ensemble qui existe dans le jeu de caractères Atari, pas au-delà. Branché sur les deux
mêmes sites que Hatari : `matchHostDirEntry` et le listing Fsfirst. `determineMaxPartitions`
n'en a pas besoin, Hatari n'y convertit pas non plus (seule la première lettre y est lue).

**Le bug était réel, et c'est mesuré plutôt que supposé** : en retirant la recomposition, un
fichier créé avec les octets NFD est bel et bien introuvable sous sa forme précomposée —
`gemdos-selftest` passe de 14 OK à 13 OK / 1 FAIL. APFS préserve les octets tels qu'écrits,
donc le cas se reproduit sur cette machine.

⚠ **Ce que le port apporte, exactement.** Ni NeoST ni Hatari ne convertissent le JEU DE
CARACTÈRES sur ce chemin (comparaison octet à octet, « conversion charset off » des deux
côtés). Le gain n'est donc pas un affichage correct des accents côté TOS — un « é » restera
rendu selon le jeu Atari — mais la COHÉRENCE macOS ↔ Linux : le même dossier hôte rend
désormais les mêmes noms, de la même longueur, donc la même troncature 8.3 et le même
aller-retour listage → ouverture. C'est dit ainsi plutôt que promis plus large.

**Gardé à deux niveaux**, et c'est délibéré :
- `selftest_logic` exerce la FONCTION PURE (13 cas : le cas « café » qui motive le port, une
  chaîne déjà précomposée qui doit rester STRICTEMENT inchangée, l'ASCII, les quatre familles
  d'accents, deux accents dans un nom, un accent en FIN de chaîne, une combinaison absente de
  la table, et une marque combinante TRONQUÉE). Elle est pure et sans `#ifdef`, donc exerçable
  depuis n'importe quelle machine — la même discipline que `Style` pour les chemins Windows,
  et pour la même raison : un défaut spécifique à une plateforme n'est gardé que s'il est
  exerçable ailleurs.
- `gemdos-selftest` exerce le CÂBLAGE de bout en bout, avec un vrai fichier écrit sur disque
  en NFD. Ce test ne peut pas être vert par accident : si le volume normalise de lui-même et
  rend déjà du NFC, la recomposition est un no-op et la recherche réussit pareil.

## Le FPU arrondissait deux fois — et son banc de test ne voyait pas les tests qu'on lui ajoutait (2026-09-02)

Chantier n°4 de la liste des divergences, après les n°3 et n°2 le même jour. Celui-ci se
termine là où il visait, pour changer.

**Le défaut.** `Fpu::encodeFmt` convertissait la valeur étendue en `double` hôte (`extToD`)
AVANT toute conversion sortante. Or l'étendu porte 64 bits de mantisse et le `double` 53 :
arrondir deux fois de suite ne vaut pas arrondir une fois. L'étendu immédiatement supérieur à
0,5 — `$3FFE 80000000_00000001` — retombait sur 0,5 EXACTEMENT en double, puis la règle du pair
le plus proche l'envoyait sur **0**, là où le 68881 rend **1** (la valeur est strictement
au-dessus de 0,5, il n'y a aucune égalité à départager). Dans la même famille : **INEX2 n'était
jamais levé** sur une conversion inexacte, le **mode d'arrondi du FPCR était ignoré** en sortie
(le `float(double)` appliquait celui de l'hôte, toujours « au plus près »), **UNFL** était
absent, l'**OVFL silencieux en D**, et un NaN rendait 0 au lieu de son payload.

**Le correctif** suit la méthode imposée : porter Hatari plutôt que réinventer.
`floatx80_to_int32/16/8` et `floatx80_to_float32/64`, avec leurs `roundAndPackInt32/16/8` et
`roundAndPackFloat32/64`, sont portés depuis `extern/hatari/src/cpu/softfloat/softfloat.c` dans
`src/io/SoftFloatX80.hpp` (`sf::toInt`, `sf::toFloat32/64`). `encodeFmt` ne traverse plus de
`double` pour L/W/B/S/D — il reste sur `double` pour les transcendantes et le décimal empaqueté,
et le bandeau du fichier le dit maintenant (il annonçait encore « calculs en double hôte », faux
depuis le portage softfloat).

**Trois cas ajoutés au banc** (`tools/make_fpu_testrom.py`, 9 → 12 tests, exécuté au palier
`fast` par l'auto-test série `fpu_cir`), chacun vérifié par mutation :
- **test 10** — FMOVE.L de l'étendu juste au-dessus de 0,5 doit rendre 1. Aucun des tests 1-9 ne
  pouvait le voir : le test 8 sort en FMOVE.X, qui recopie la mantisse sans conversion, et tous
  les autres tiennent en 53 bits.
- **test 11** — INEX2 (et l'accumulé INEX) armés par FMOVE.L de 1,5.
- **test 12** — FPCR en RZ : FMOVE.S de 1/3 doit TRONQUER ($3EAAAAAA), pas arrondir au plus
  près ($3EAAAAAB).

⚠ **Deux pièges d'outillage débusqués, et le premier est sérieux.**
`disks/etalons/fpu_testrom.img` est **commise**, et `ensure_rom_asset` ne la régénère que si
elle est **absente** : les tests 10 et 11 ajoutés au générateur sont restés **invisibles du
palier `fast`** jusqu'à ce qu'on re-commette l'image. Un banc de test peut donc être vert en
exerçant une version périmée de lui-même. La note de l'entrée `fpu_cir` le dit désormais.
Second piège, corrigé dans `tools/run_selftests.py` : une ROM `rom_generate` manquante était
classée « TOS Atari absent → SKIP » — un verdict vert qui n'exécute rien — au lieu d'être
régénérée. La garde exclut maintenant les ROM générées de ce test ; vérifié en effaçant l'image
(elle se régénère au lieu de sauter).

**Reste ouvert sur cette puce** : FSGLMUL/FSGLDIV (plage d'exposant étendue avec mantisse
24 bits, `roundSigAndPackFloatx80`), le décimal empaqueté, FMOVECR et FMOD — non touchés, et
dits tels quels dans `TODO.md`.

## Le fetch du son DMA se mesure enfin — et c'est l'oracle qui ne se reproduit pas (2026-09-02)

Chantier n°2 de la liste des divergences ouvertes, dans la foulée du n°3. Il est **CLOS**, et
comme le précédent il ne se termine pas où il visait.

**Ce qui manquait.** L'item disait : « quantification HBL du refill FIFO à confronter à l'oracle
sur un poll serré de `$FF8909/0B/0D` ». Le modèle FIFO (divergence S2) était porté depuis le
2026-07-07 et validé au WAV — mais **le WAV mesure ce que le DAC CONSOMME, pas la date à laquelle
le DMA FETCHE**. Or c'est le fetch que le compteur de trame expose, et c'est lui que les
programmes lisent pour se synchroniser. Ce chemin n'avait aucun étalon : `make_dmasnd_test.py`
module le tampon et s'écoute, il ne lit jamais le compteur.

**L'exhibiteur** : `tools/make_dmasnd_poll_test.py` → étalon **`dmasnd_poll`** (généré, ROM libre,
STE 1 Mo). 100 tours d'une boucle qui lit `$FF890B` puis `$FF890D` et écrit le mot en RAM vidéo,
pendant que le DMA joue à 50066 Hz stéréo. Ce qu'il contraint : le compteur ne doit **avancer
qu'au HBL** — deux polls tombant dans la même ligne doivent lire la même valeur. Mesuré : 39
deltas nuls sur 99, puis des sauts de 6 (×47) et de 8 (×12).

**Verdict : NeoST est le plus fidèle des deux.** L'arithmétique tranche sans arbitre : 100 132 o/s
÷ 15 650 lignes/s = **6,398 octets par ligne**, ce qui impose 19,9 % de sauts de 8 parmi des sauts
de 6. NeoST en rend **20,3 %**. Hatari, lui, jitte sur 4/6/8/12 autour du même débit moyen, parce
que sa consommation DAC passe par le rééchantillonnage vers le **taux hôte** : le découpage y
hérite d'une granularité d'échantillon hôte, étrangère au matériel. Et le débit moyen, lui, est
identique des deux côtés — sur la fenêtre des 100 polls, les deux émulateurs avancent le compteur
de **382 octets exactement**. C'est donc bien la granularité qui diffère, pas la cadence.

⚠ **L'oracle ne se reproduit pas lui-même sur ce chemin.** Deux runs Hatari de la même ligne de
commande donnent **664 px d'écart entre eux** ; 1160 après ancrage VBL, 1432 avec `--sound 50066`
au lieu de `--sound off`. Cause : l'accumulateur fractionnaire du resampler court depuis le
DÉMARRAGE de l'émulateur, donc dépend de la durée du boot — que le RNG d'Hatari tire au sort.
L'ancrage VBL (recette éprouvée de `spec512_bands`) a été appliqué et **n'y change rien** : il fixe
la phase du PROGRAMME, pas celle du resampler. `dmasnd_poll` est donc `ref_kind: snapshot`, et le
**premier étalon du corpus refusé à l'oracle pour non-reproductibilité d'HATARI** — pas pour une
raison de modèle. La distinction est écrite dans son `ref_note` pour qu'on ne retente pas la pose.

**Garde vérifiée par mutation**, et sa signature est sans ambiguïté : réintroduire le
`fifoRefill()` que `DmaSound::liveCounter` avait de trop (défaut corrigé le 2026-08-13) rend
1592 px — et surtout transforme l'image en **rampe continue** (100 valeurs distinctes, deltas 2
et 4, plus aucun delta nul) au lieu du palier-saut. L'étalon ne compte pas des pixels, il exhibe
une forme.

📌 **Leçon**, jumelle de celle du n°3 le même jour : un étalon qui encode des VALEURS mérite un
décodeur. C'est en lisant les octets écrits à l'écran — et non le nombre de pixels différents —
qu'on voit que le débit est exact et que seul le découpage diffère. Le compteur de pixels, seul,
aurait rendu « 896 px, divergence son » et envoyé chercher un bug qui n'existe pas.

## Le poll de timer MFP passe à 0 px de l'oracle — et la divergence qu'on croyait tenir n'existait plus (2026-09-02)

Chantier n°3 de la liste des divergences ouvertes (`TODO.md` § *Divergences Hatari & précision
cycle*). Il est **CLOS**, mais aucune des deux moitiés du résultat n'était celle attendue.

**Ce qu'on croyait corriger.** L'inventaire portait depuis le 2026-08-25 : « pas de
`MFP_UpdateTimers` avant lecture IPR/ISR/TBDR en mode bloc — un timer qui expire PENDANT
l'instruction qui polle est vu en retard, jusqu'à 157 cycles ». Le correctif était même
prescrit (un `runTo` CIBLÉ sur les sources `TIMER_*`, surtout pas un `syncTo` nu qui
réactiverait le modèle sync-driven réfuté), et la condition de reprise était remplie : l'oracle
Hatari headless tourne depuis A11.

**Ce que la mesure a dit.** L'étalon `mfp_poll` existe depuis le 2026-08-26 justement pour
exhiber cet écart ; sa note annonçait 120 px, « 18 lignes où IPRA diffère contre 3 pour TADR ».
En décodant les octets de l'image plutôt qu'en comptant les pixels : **IPRA est identique à
Hatari sur les 100 lignes**. L'écart visé n'existe plus — le modèle BLOC préempte déjà le
timeslice CPU à chaque échéance de timer, et BL4/D3 ont fermé le reste. La note décrivait un
état dépassé, et le décompte en pixels l'avait masqué : 80 px, ça ressemblait au même défaut.

**Le port a quand même été écrit, puis retiré.** `MFP_UpdateTimers` (dispatch ciblé des quatre
timers délai en tête de `Mfp::read8`/`write8`, à l'horloge live) : il ne ferme rien et **dégrade
l'étalon de 80 à 88 px** — il fait recharger le timer avant la lecture de TADR et ajoute une
ligne divergente. Balayage de l'instant de dispatch sur ±12 cycles : aucun offset n'atteint 0 px,
et le meilleur (−12) ne fait que reproduire l'image non corrigée. C'est écrit dans
`docs/HATARI_DIVERGENCES.md` pour que personne ne le re-tente.

**La vraie cause, qui n'était écrite nulle part.** Les 80 px étaient **entièrement sur TADR** :
6 lignes sur 100 (période 19), **toujours NeoST = Hatari + 1**. `readTimerData` reconstruisait le
compteur vivant depuis l'échéance vue par le `Scheduler` — or celle-ci n'est que le **plafond
entier** de l'échéance réelle (`scheduleTimerAt` : `next = (nextSub + 255) >> 8`). Le reste était
donc surestimé de presque un cycle CPU, et comme le compte est un `ceil` (≙ `MFP_CYCLE_TO_REG`),
TADR sortait d'un cran trop haut chaque fois que le reste tombait pile sur un multiple du
prescaler. Hatari ne peut pas avoir ce défaut : son `InterruptHandlers[].Cycles` EST la valeur
fractionnaire (unités internes CPU<<8, `CYCINT_SHIFT`).

**Correctif** : partir de l'échéance SOUS-CYCLIQUE que NeoST tenait déjà (`Mfp::timerDueSub_`,
8 bits de fraction, au save-state depuis la v11) et ne lâcher la fraction qu'à la conversion
CPU→MFP. Trois lignes de calcul. Résultat : **0 px contre l'oracle**, les 100 octets IPRA **et**
les 100 octets TADR identiques. Garde vérifiée par mutation : revenir au plafond entier rend
80 px. `storeStoppedCounter` reçoit le même changement par cohérence (chez Hatari les deux
chemins sont le seul `MFP_ReadTimer_AB/CD`) — mais **aucun test ne le couvre**, le muter seul
laisse l'étalon vert : c'est un port raisonné, pas une correction mesurée, et c'est dit tel quel.

**Effet de bord utile** : `mfp_poll` passe de `ref_kind: snapshot` à **`oracle`**, donc le corpus
que la CI re-dérive chaque lundi (A11) passe de 7 à 8 étalons. Il en est le plus robuste : son
programme finit sur `bra.s *`, l'image est figée dès la fin des 100 tours et ne dépend donc pas
de la durée de boot — deux runs Hatari indépendants rendent 0 px, sans `oracle_scan`.

📌 **Leçon de méthode.** La borne « 157 cycles » qui a justifié ce chantier pendant huit jours
est une métrique (`Scheduler::timerMaxLate`, un maximum sur toute la trace, boot compris), pas un
écart de rendu. Et le décompte en pixels d'un étalon ne dit pas CE QUI diffère : ici il fallait
décoder les octets que le programme écrit à l'écran pour voir que la colonne IPRA était verte
depuis longtemps et que tout le reliquat était dans la colonne TADR. Un étalon qui encode des
VALEURS mérite un décodeur, pas seulement un compteur de pixels.

## La 0.6.1 ne se publiait pas : un `apt-get install` sans `update` (2026-09-02)

Le tag `0.6.1` a été posé, mais la release **n'est pas sortie** : le job `linux-bionic` a
échoué, et `publish` dépendant des huit paquets, il a été `skipped`. Deux fois de suite —
donc pas un aléa.

**Cause.** L'index apt de l'image runner est figé à sa date de construction. Quand Ubuntu
publie une révision d'un paquet, l'ancienne SORT du pool et l'index périmé la demande
encore : `libssh-gcrypt-4 0.10.6-2ubuntu0.4`, dépendance transitive de ffmpeg, était
ignorée par les trois miroirs puis rendait 404. L'étape échouait avant d'avoir rien
construit.

**Ce qui rend le diagnostic sûr** : c'était le **SEUL** `apt-get install` du dépôt sans
`apt-get update` devant lui. Les six autres — `tests.yml` ×4, `oracle.yml`, et le job
`linux-arm64` situé quinze lignes plus bas dans le même fichier — l'ont toujours eu. Une
omission isolée, pas une pratique.

📌 **Le tag a été REPOSITIONNÉ** sur le commit portant le correctif. C'est assumé et écrit
ici plutôt que fait en silence : `gh run rerun` rejoue le workflow tel qu'il existe AU TAG,
donc relancer sans déplacer le tag aurait rejoué le même échec indéfiniment. Aucune release
n'avait été publiée depuis ce tag et aucun asset n'avait été diffusé — le numéro n'est donc
pas brûlé et rien n'a changé sous les pieds d'un utilisateur.

## 0.6.1 — vos réglages restent en place (2026-09-02)

Une version de correction. Aucune fonctionnalité nouvelle : **23 défauts** trouvés et
corrigés en cinq rounds de chasse multi-agents, plus la passe de validation matérielle
A12. Ce que l'utilisateur y gagne :

- **Les réglages sont enfin conservés.** Sur macOS et sur les quatre AppImage, NeoST est
  lancé depuis un support en LECTURE SEULE : il range donc sa configuration dans le
  dossier utilisateur — mais il ne créait jamais ce dossier, et **tout réglage était perdu
  en silence à la fermeture**. Cinq paquets sur huit étaient concernés.
- **Le `.dmg` macOS s'installe par glisser-déposer** : il ne contenait que l'application,
  sans le raccourci vers `/Applications`.
- **Le paquet web porte ses licences**, comme les sept autres — et le site les sert déjà.
- **Un save-state ne peut plus être rechargé sous une autre ROM.** L'appariement ne tenait
  qu'aux 2 octets de version TOS, que cinq localisations partagent : reprendre un état sous
  la mauvaise ROM figeait le CPU sans un mot. Le format passe en v19 ; **les états v18 et
  antérieurs sont refusés explicitement**.
- **Un `.PRG` malformé ne peut plus faire lire NeoST hors de sa mémoire** (paquet Windows).
- **Android** : le déballage des données se répare de lui-même au lieu de rester
  définitivement incomplet ; le modèle tactile est refait — un tap produit un vrai clic, et
  le clic droit à deux doigts fonctionne.
- **Borne** : l'image n'est plus amputée sur un écran moins large que 16:10, et une touche
  ne reste plus collée quand on bascule bureau ⇄ borne pendant un appui.
- **Web** : le profil STE démarrait sur une ROM ST ; il démarre désormais sur EmuTOS 256 Ko.
- **UltraSatan** : un paquet resté en vol ne détourne plus l'écriture du secteur suivant,
  et une carte éjectée est réellement remontée.
- **MIDI** : la case MT-32 de la page de configuration répondait dans le vide ; couper tous
  les canaux d'un appareil le rouvrait en grand au redémarrage ; une course entre deux
  threads pouvait corrompre le décodeur.

Les paquets 0.5.2 et 0.5.4 ont été retirés le 2026-09-02 : leurs archives contenaient des
ROM Atari. Leurs tags git restent en place.

## 0.6 — le MegaSTE au banc, le studio MIDI, un paquet 100 % libre (2026-09-01)

Depuis la 0.5.4 :

- **MegaSTE validé au banc Field Service** — suite Q **12/12**, rejouée à chaque palier
  `full` : l'objectif de tête du projet est atteint et GARDÉ.
- **Station MIDI** — l'entrée tire à 31 250 bauds réels (**×20**, 92 % d'un vrai câble),
  **fusion** de plusieurs claviers avec canalisation par source, **aiguillage par canal**
  en sortie, profils d'appareil, appareils homonymes enfin distingués, avance de sortie
  réglable, **synthé GM intégré** ; les appareils matériels marchent sur les **trois**
  plateformes (CoreMIDI, ALSA, winmm).
- **Réseau** — theoldnet.com s'affiche dans CAB depuis le GUI ; EtherNEC (fenêtres
  ROM3/ROM4 corrigées) et Slirp 5/5.
- **Fidélité** — cycles volés du blitter portés à l'horloge des timers, stall du flush
  FIFO FDC, halt du 68000 annoncé, retrait gauche med corrigé ; Closure et un étalon
  Spectrum 512 **généré** rejoignent le palier pixel, trois démos étalons quittent les
  ROM Atari.
- **Interface** — page Input par port, clavier ST cliquable, mixeur audio par source,
  bascule bureau ⇄ borne au clavier.
- **Paquets 100 % libres par défaut** — l'historique public ne distribue plus rien de
  propriétaire (pack **165 → 12 Mio**), EmuTOS seul, trois démos embarquées, chaque
  composant livré nommé avec sa licence.

⚠ Le `.dmg` macOS n'est ni signé ni notarisé et le `.zip` Windows n'est pas signé :
Gatekeeper affiche « NeoST est endommagé ». En attendant la notarisation,
`xattr -dr com.apple.quarantine /Applications/NeoST.app` lève le blocage.

## 0.5.4 — dongles, ports, MIDI vérifié (2026-08-23)

Depuis la 0.5.2 : **clés de protection** (Cubase rouge/noire, Notator/Creator, Leader
Board, Cricket Captain, B.A.T. II, Music Master, Jeanne d'Arc, Multiface, Ultimate
Ripper, DAC Pro Sound) avec page Dongles, `disks/dongles.txt` et oracle de rejeu ;
**page Input par port** (souris / manette / clavier sur chaque DE-9) ; **Cubase Lite
vérifié note à note** en headless, corpus MIDI piano/blues ; port MIDI ALSA sous Linux ;
save-state v16. Détail dans les chantiers datés ci-dessous.

## Chasse round 5 : le save-state acceptait une AUTRE ROM, et le harnais annonçait des écritures tronquées comme réussies (2026-09-02)

**Le tri se resserre : 7 soumises, 3 retenues, 4 ÉCARTÉES.** Le taux de rejet passe à
57 %, et surtout **la lentille de régression n'a rien trouvé** contre les correctifs du
round 4 : la seule trouvaille visant la réécriture tactile et le bornage du zoom borne a
été réfutée (prémisse fausse, comportement documenté). Le modèle tactile repris d'un bloc
a donc tenu son premier passage adverse — c'est la première fois de la journée qu'un lot
de correctifs survit intact.

- 🐞 **`Machine.cpp` — un save-state repris sous une AUTRE ROM était accepté, et figeait
  le CPU.** `loadState` affirme refuser tout état pris dans une autre config, et compare
  effectivement le type de machine, la taille RAM, les périphériques et un CRC32 COMPLET de
  la cartouche — mais, pour la ROM, les seuls **2 octets de version TOS**. Or `tos104us`,
  `uk`, `fr`, `de` et `es` portent toutes `$0104` ; `tos106*` toutes `$0106` ; `etos192us`
  et `etos192fr` également `$0104`. La ROM étant le composant HORS-snapshot par excellence,
  rien ne garantissait donc qu'on la recharge. Un état repris sous une localisation
  différente passait tous les contrôles, et la RAM restaurée — vecteurs d'exception, piles,
  adresses de retour, pointeurs système — désignait des adresses d'une AUTRE image : CPU
  figé, sans un mot. L'en-tête porte désormais un **CRC32 de l'image ROM** (v18 → v19).
  Vérifié : même ROM acceptée, `etos192fr` sur un état pris avec `etos192us` — même version
  `$0104` — rejeté avec un message qui nomme la cause.
- 🐞 **`main_headless.cpp` + `Tracer.cpp` — cinq écrivains annonçaient « réussi » sur une
  écriture tronquée.** Seul `writePpm` contrôlait `fwrite` ET `fclose`, et son commentaire
  disait pourquoi : « un disque plein peut n'échouer qu'au flush final — une capture
  tronquée qui "réussit" finit diffée comme si c'était l'image ». `--dump-at`, la trace, le
  WAV de `--sound-dump`, `--midi-dump` et `--serial-dump` jetaient tous leurs retours,
  contre l'invariant que le harnais s'est lui-même donné (« une SORTIE fichier a échoué →
  exit ≠ 0, jamais silencieux »). Sur le même disque plein, `--screenshot` rendait 1 en
  criant et `--dump-at` rendait 0 en annonçant la réussite.
  **Reproduit sur un disque RAM de 2 Mo** : avant, dump de 4 Mo → `exit 0` et ligne de
  succès pour 1 949 696 octets réellement écrits ; après, `exit 1` et
  « FAILED RAM dump — 1953792/4000000 bytes written (disk full?) ». Idem pour la trace :
  `Tracer::close()` rend maintenant un verdict, et le harnais annonce « it is TRUNCATED ».
  ⚠ Le contradicteur a RÉTROGRADÉ la gravité annoncée, à juste titre : aucun runner du
  dépôt n'appelle `--dump-at`, et les consommateurs réels de la trace et du série échouent
  du bon côté (une troncature ampute la fin, donc le verdict disparaît et le test rougit).
  L'impact retenu est un artefact partiel indistinguable d'un artefact complet en
  diagnostic manuel — plus le temps perdu à chasser une « divergence » qui commence pile à
  l'octet de troncature.
- 🐞 **`InputCallbacks.cpp` — touche collée si le mode borne bascule pendant un appui.**
  `onKey` est bâti sur un invariant écrit : le BREAK d'une touche dont le MAKE est parti au
  ST doit TOUJOURS partir, sinon la touche reste collée et le clavier semble en panne. Les
  trois filtres à condition volatile (ImGui, joystick clavier, overlay disquette) sont donc
  placés APRÈS le bloc de relâchement. Le filtre borne F9/F10 était le seul placé AVANT — et
  `A.kiosk` est volatile, la bascule bureau ⇄ borne se faisant au clavier. F9 et F10 ont un
  scancode ST (`$43`/`$44`) : leur BREAK pouvait donc être avalé. Filtre déplacé ; F12, qui
  n'a pas de scancode ST, reste en amont sans risque.

**Ce qui a été écarté, et pourquoi c'est utile** : un « rétrécissement de 15 % » du zoom
borne (prémisse fausse) ; un `--loopback` hors fenêtre (mécanisme réel, impact nul sur les
trois chemins invoqués) ; un aliasing de registres RTC (une garde amont ferme le cas — le
harnais de la trouvaille testait `Rtc.cpp` compilé SEUL, un chemin qui n'existe pas) ; un
`std::terminate` du navigateur borne (site immunisé, prouvé). Quatre mécanismes exacts sur
le papier, quatre impacts qui ne tiennent pas.

## Chasse round 4 : le tactile Android est REPRIS D'UN BLOC, et le web public démarrait le STE sur une ROM ST (2026-09-01)

**Scheduler et Bus rendent zéro.** Deux sous-systèmes lourds, jamais balayés jusque-là —
l'ordonnanceur qui porte toutes les puces, et le décodage MMIO avec sa whitelist de bus
errors — n'ont produit aucune trouvaille. Deux autres ont été ÉCARTÉES par le
contradicteur, toutes deux de l'axe « outillage de test » : leur mécanisme était exact
mais leur IMPACT ne tenait pas (une garde amont fermait le cas). C'est le bon tri.

**Deux défauts hors Android, dans des zones jamais regardées**

- 🐞 **`main_web.cpp` — le bundle web PUBLIC démarrait le profil STE sur une ROM ST.**
  Le défaut du STE était resté `tos162uk.img`, posé le 2026-08-02 et jamais revu — or la
  purge du 2026-08-30 a sorti cette ROM du bundle. L'enchaînement était silencieux :
  `adjustMachineForTos` ne pouvant pas OUVRIR le fichier rendait la machine demandée
  telle quelle, la Machine était donc construite en STE, `loadTos` échouait, et le repli
  chargeait EmuTOS 192 Ko — une ROM ST-only — **sans rejouer la garde**. Le défaut pointe
  désormais `etos256us.img`, réellement préchargée (CMakeLists:497), ce qui referme le cas
  à la source avant même que le repli n'entre en jeu.
- 🐞 **`StScreenView.cpp` — le zoom de la borne AMPUTAIT l'image sous 16:10.** L'échelle
  ne se calculait que sur la HAUTEUR et rien ne vérifiait que le contenu tenait en
  largeur : sur une dalle 4:3 ou 5:4, ou une fenêtre borne redimensionnée, l'image était
  coupée des deux côtés. Le chemin bureau posait pourtant la règle en toutes lettres — « on
  préfère une bande haut/bas à une image amputée » — et supposait le cas absent en borne,
  « son écran étant plus large que haut » : vrai en 16:9, faux dès qu'on descend. La
  fonction n'avait même pas de paramètre de largeur ; elle reçoit `cW` et applique la même
  borne.

🔁 **Le tactile Android est REPRIS D'UN BLOC, après trois rustines successives.** Les
rounds 2, 3 et 4 ont trouvé chacun un défaut DIFFÉRENT au même endroit — compteur de
doigts lu après décrément ; mouvement d'un second doigt diffé contre la position du
premier, donc l'écart ENTRE LES DOIGTS ; puis un id « primaire » jamais réarmé, qui figeait
la souris dès que ce doigt se levait le premier et ressuscitait le bug précédent via le
recyclage d'id d'Android. Trois symptômes, une seule cause : **un état global pour
plusieurs doigts**.
Le modèle porte désormais **un état PAR DOIGT**. Un mouvement se diffe contre la position
du MÊME doigt — l'écart entre deux doigts n'est plus représentable. Quand le doigt qui
pilote se lève, un autre prend le relais AVEC SA PROPRE position, donc sans saut. Un id
recyclé arrive par `FINGERDOWN` et sème sa position : rien ne survit d'un geste à l'autre.
**Vérifié sur neuf scénarios**, harnais dont le corps est EXTRAIT du fichier par script :
tap simple → clic gauche ; glissé → 179 px ; deux doigts (sans mouvement, avec mouvement
du second, avec `ACTION_MOVE` sur les deux) → clic droit ; **pilote levé en premier → la
souris reste vivante** (le bug du round 4) ; **id recyclé → aucun saut** (594 px avant) ;
mouvement d'un doigt inconnu → ignoré ; douze doigts → pas de débordement.

- 🐞 **Le déballage Android purge aussi les RELIQUES.** Le sous-dossier `data/` posé au
  round 3 déplaçait la destination, mais c'est le nom SOURCE qui est relatif : tant qu'un
  fichier du même nom traînait à la racine du stockage interne — déballé là par une version
  antérieure — SDL le trouvait AVANT l'AssetManager, et « l'asset » restait ce fichier
  périmé. Une relique de 0 octet suffisait à rendre l'application définitivement sans TOS,
  en silence : `want` valant 0, la branche entière était sautée, message d'erreur compris.
  Les reliques sont maintenant supprimées au démarrage — ce sont des fichiers que NeoST a
  écrits lui-même, jamais des fichiers utilisateur.

📌 **Leçon.** Quatre rounds : les deux premiers ont trouvé des défauts dans le code
existant, les deux derniers presque uniquement dans le travail du jour. Et sur le tactile,
patcher symptôme par symptôme du code qu'on ne peut ni compiler ni exécuter a produit trois
correctifs dont deux étaient faux. Le harnais ne rate que ce à quoi on n'a pas pensé — et
c'est justement ce qu'on cherche. Reprendre le modèle valait mieux qu'une quatrième rustine.

## Chasse round 3 : trois axes rendent ZÉRO, et la lentille de régression démolit deux de mes correctifs (2026-09-01)

**Le résultat le plus utile est un silence.** Trois des cinq axes — **Blitter + FDC/DMA
disquette**, **GEMDOS (handles, Pexec, codes d'erreur, Fsfirst/DTA)** et **couverture du
save-state** (chaque puce sérialise-t-elle tout son état mutable ?) — ont rendu **zéro
trouvaille**. La consigne « zéro est une excellente réponse » a donc été prise au mot, et
c'est un signal en soi : ces sous-systèmes ne cèdent pas à cette méthode. L'axe MFP a
produit une trouvaille, correctement ÉCARTÉE (divergence de fidélité Hatari, catégorie
exclue — et son impact annoncé était démenti par la mesure du contradicteur).

**Les deux seules trouvailles sont des RÉGRESSIONS SUR MES PROPRES CORRECTIFS du round 2,
posés moins d'une heure plus tôt.** Toutes deux prouvées par exécution, toutes deux
majeures, toutes deux dans le frontend Android — le fichier que le build par défaut ne
compile pas et que je n'avais vérifié qu'au `-fsyntax-only`.

- 🐞 **Le clic droit à deux doigts était TOUJOURS inatteignable.** Mon correctif avait levé
  un verrou (le compteur de doigts lu après décrément) ; il y en avait un SECOND, ailleurs
  et indépendant : `SDL_FINGERMOTION` ne filtre pas `fingerId` et diffe la position du
  doigt qui bouge contre un `lastX/lastY` UNIQUE. Le premier mouvement d'un second doigt
  calculait donc **l'écart ENTRE LES DOIGTS** : mesuré, 0,40 de « travel » pour un seuil de
  tap à 0,02, soit 20×, et 360 px de déplacement souris parasites. Le tap GAUCHE tombait
  pareillement dès qu'une paume touchait la dalle. Seul le doigt PRIMAIRE pilote désormais
  le mouvement ; les autres ne servent qu'à compter.
- 🐞 **La réparation du déballage était un NO-OP.** Sous Android, `SDL_RWFromFile` avec un
  nom RELATIF cherche D'ABORD dans le stockage interne et ne retombe sur l'AssetManager
  qu'en cas d'échec (SDL 2.30.9, le tag qu'épingle `fetch_sdl.sh` — le contradicteur est
  allé le lire). Comme je déballais à la RACINE du stockage interne, « lire l'asset »
  revenait à relire le fichier DÉJÀ DÉBALLÉ : la garde comparait le fichier à lui-même et
  valait toujours vrai. Pire pour le cas que mon propre commit nommait — un fichier de
  0 octet — : `want` valant 0, la condition `want > 0` était fausse et la branche entière
  était sautée **en silence**, rendant inatteignable jusqu'au message d'erreur que j'avais
  ajouté. Le déballage vit désormais dans un **sous-dossier** `data/`, ce qui rend au nom
  relatif son sens : celui de l'asset.

**Vérification, cette fois par l'exécution et non par la lecture.** Après deux correctifs
Android faux d'affilée, le troisième a été éprouvé sur un harnais dont le corps de
`handleTouch` est **EXTRAIT du fichier par script**, pas retapé : six scénarios (deux
doigts sans mouvement, avec un mouvement, avec `ACTION_MOVE` sur les deux, paume posée,
glissé à un doigt, tap simple). Le clic droit sort maintenant dans les quatre cas à deux
doigts — « travel » 0,0004 au lieu de 0,400 — le glissé déplace toujours la souris
(179 px) et le tap simple rend toujours un clic gauche.
⚠ Ce qui n'est PAS vérifié : le correctif du déballage repose sur la sémantique de
résolution de chemin de SDL sous Android, qu'aucune machine ici ne peut exécuter. Il est
établi par lecture du SDL épinglé et par construction — le nom relatif ne peut plus
désigner la destination — mais pas par une exécution. Et une installation existante verra
ses fichiers re-déballés dans le sous-dossier : sans conséquence, l'APK n'ayant jamais
tourné sur un appareil.

**Leçon de méthode** : les deux rounds précédents avaient trouvé des défauts dans le code
d'autrui ; celui-ci n'a trouvé que les miens. Une lentille de régression braquée sur le
travail de la même journée vaut, à ce stade, plus qu'un axe neuf.

## Chasse round 2 : 6 défauts de plus, dont un trou dans le correctif du matin (2026-09-01)

**Ce qui a changé dans la méthode.** Cinq axes NEUFS (le frontend GUI, les frontends
non-desktop, la vidéo, l'IKBD, et une **lentille de régression braquée sur les correctifs
du jour même**), et une réfutation à barre haute : les contradicteurs devaient ESSAYER DE
REPRODUIRE, renseigner ce qu'ils avaient réellement exécuté, et réfuter dans le doute.
Résultat : **8 soumises → 7 prouvées PAR EXÉCUTION, 0 par raisonnement seul, 1 écartée**.
Le round 1 avait laissé passer 9 sur 9 ; le tri fonctionne maintenant. L'écartée l'a été
pour la bonne raison — elle tombait dans la catégorie « fidélité Hatari » exclue d'office.
Deux axes ayant trouvé le même bug Android, cela fait **6 défauts distincts**.

🐞 **Le plus important : la lentille de régression a trouvé un trou dans le correctif
posé le matin même.** `fixBools()` avait été appliqué aux **trois sites nommés** par le
round 1 (`Scc::Chn`, `Fpu`, `StePads`) au lieu d'auditer — et il en manquait un, le plus
lourd : `ar(reg)` (`Cpu68k.cpp`) copie en bloc `moira::Registers`, qui porte
`StatusRegister sr` avec **neuf booléens**, dont le bit **superviseur**. L'audit est
désormais fait **par le COMPILATEUR** et non au grep : un
`static_assert(!std::is_class_v<T>)` temporaire fait énumérer toutes les instanciations,
ce qui donne les **7 agrégats non-tableaux** du dépôt — 4 portent des booléens (tous
traités), 3 n'en portent pas (`Bus::MegaSteCache`, `Scu`, `moira::PrefetchQueue`). La
liste complète est écrite dans `StateArchive.hpp`, avec l'avertissement qu'un agrégat
AJOUTÉ plus tard ne sera signalé par rien.

**Les cinq autres**

- 🐞 **`ConfigWindow.cpp` / `AppLoop.cpp` — la case MT-32 de la page MIDI était un
  CONTRÔLE MORT.** Elle posait `reqMidiOutMt32`, que rien ne consommait : la ligne
  manquait entre ses deux voisines dans le bloc de déversement de la boucle. La case se
  recochait seule à la trame suivante (elle relit `cfg` à chaque passage), et le réglage
  n'était atteignable que par le menu Machine — hors de la page dont c'est le sujet. Le
  contradicteur l'a prouvé **par compilation** : en supprimant le membre d'un en-tête
  recopié hors dépôt, `AppLoop.cpp` compile encore, donc aucun lecteur ne peut exister.
  Il a aussi RÉTROGRADÉ lui-même la gravité annoncée — ni plantage, ni UB, contournement
  existant. Honnêteté à porter à son crédit.
- 🐞 **`AppConfig.cpp` — couper tous les canaux d'un appareil MIDI le rouvrait EN GRAND
  au redémarrage.** `formatChannelMask(0)` écrivait « 1-16 » et `parseChannelMask("")`
  rendait 0xFFFF, au nom d'un invariant écrit — « un masque vide serait une destination
  muette, ce qu'on n'écrit jamais » — que le bouton `none` de la page MIDI a rendu faux.
  Le réglage se retournait donc exactement à l'envers. Un jeton explicite « none » sépare
  désormais le masque vide VOULU de la ligne ILLISIBLE, qui vaut toujours « tous les
  canaux » comme prévu à l'origine. 8 assertions neuves.
- 🐞 **`main_android.cpp` — le déballage des assets ne vérifiait aucune écriture.** Ouvrir
  en `"wb"` crée le fichier à 0 octet, `SDL_RWwrite` n'était pas contrôlé, et la fonction
  rendait `true` inconditionnellement ; `fileExists()` ne testant que l'ouverture, un TOS
  tronqué (stockage plein, processus tué) était réputé « déjà déballé » **POUR TOUJOURS**.
  Lectures et écritures sont vérifiées, un fichier partiel est SUPPRIMÉ plutôt que laissé
  en place, et la garde compare désormais la TAILLE à celle de l'asset.
  ⚠ **La phrase « le déballage se répare tout seul au lancement suivant », écrite ici
  d'abord, était FAUSSE** : le round 3 a montré que la garde se comparait à elle-même.
  Corrigé le jour même — cf. l'entrée du round 3 ci-dessus. La phrase est rectifiée là où
  elle a été écrite plutôt qu'effacée.
- 🐞 **`main_android.cpp` — un tap n'envoyait AUCUN clic au ST.** `Ikbd::mouseEvent`
  n'émet rien, il écrase l'état ; le paquet souris n'est construit qu'à la VBL, et l'appui
  suivi du relâchement dans la MÊME trame ne laissait aucun changement à voir. Le remède
  existait déjà deux fonctions plus haut — `g_injectHold`, le clic MAINTENU 4 trames de la
  page clavier, dont le commentaire décrit précisément ce piège — il n'était simplement
  pas câblé au tactile. Il l'est.
- 🐞 **`main_android.cpp` — le clic droit à deux doigts était structurellement
  inatteignable.** Le compteur de doigts était capturé avant décrément, mais la garde qui
  suit ne laisse passer que le dernier doigt levé : la valeur lue valait donc toujours 1,
  et `right = fingers >= 2` était toujours faux. Un maximum atteint pendant le geste
  (`peakFingers`) remplace le compteur instantané.

📌 **Le contrôle syntaxique a payé, et il a attrapé une erreur DE MOI.** Le frontend
Android n'est pas construit par le build par défaut : j'ai bouchonné SDL2 (Homebrew) et
GLES2 (33 fonctions et 20 constantes générées depuis le fichier lui-même) pour obtenir un
`-fsyntax-only`. Il a immédiatement signalé que mon `std::vector<uint8_t> buf(size_t(sz));`
est le **« most vexing parse »** — déclaré comme une FONCTION, pas une variable. L'écriture
d'origine y échappait par accident, son argument étant un ternaire. Sans ce contrôle, du
code qui ne compile pas serait parti sur la branche : rien dans le palier `full` ne touche
ce fichier.

Palier `full` vert, poste au repos. Le dépôt n'a pas été modifié par les agents.

## Chasse aux bugs multi-agents : 9 défauts trouvés et corrigés, dont un hors bornes qui ne visait que Windows (2026-09-01)

**La méthode.** Cinq axes de recherche en parallèle (chemins hôte et bac à sable ;
parseurs d'entrées non fiables ; pile réseau et extensions du port cartouche ; audio
temps réel et concurrence ; bornes et débordements du cœur), deux trouvailles maximum
par axe, puis **un contradicteur par trouvaille** dont la mission était de la RÉFUTER,
pas de la confirmer, avec consigne de reproduire plutôt que d'argumenter. 14 agents,
34 min. Périmètre EXCLU d'emblée et écrit dans chaque prompt : une divergence de
fidélité avec Hatari n'est pas un bug (c'est `docs/HATARI_DIVERGENCES.md`), sauf si elle
produit un plantage ou de l'UB.
⚠ **Zéro trouvaille sur neuf n'a été écartée.** Un étage adversarial qui ne rejette
jamais rien n'a pas fait son travail d'étage adversarial — deux trouvailles ont donc été
re-vérifiées À LA MAIN avant d'être crues (`HostPath` et `Fdc`, toutes deux confirmées).

**Les cinq majeurs**

- 🐞 **`GemdosHd.cpp` — lecture hors bornes à ~2 Gio sous le tampon, sur le paquet
  WINDOWS uniquement.** Le champ `slen` de l'en-tête d'un `.PRG` (taille de la table de
  symboles) n'était validé NULLE PART : ni `gemPexec`, qui ne teste que tlen/dlen/blen,
  ni la borne de `loadAndReloc`, qui ne couvre que texte+données. Avec `long` sur
  32 bits — MinGW-w64, donc le paquet livré depuis la 0.5.1 — un `slen ≥ 0x80000000`
  rendait `(long)nSym` négatif : la garde passait (débordement signé, déjà de l'UB),
  puis `relIdx += nSym` rendait l'index NÉGATIF, et la table de relocation ainsi « lue »
  était appliquée à la RAM invitée. Sur LP64 la branche n'était simplement jamais prise :
  **le défaut ne se voyait que sur la plateforme qu'on ne lance jamais à la main** — le
  lien avec A12 est direct. Le contradicteur a prouvé l'atteignabilité sur le binaire
  réel (PRG forgé lancé depuis le bureau TOS via `DESKTOP.INF`) et rejoué l'arithmétique
  LLP64 dans un programme séparé. Correctif : arithmétique en `int64_t`, où
  `(int64_t)nSym` est positif pour tout `uint32_t`.
- 🐞 **`Acsi.cpp` — un paquet UltraSatan en vol détournait l'écriture suivante.** Le
  drapeau `usatanPending_` n'était effacé que par `writeToDisk()`, `executeUltraSatan()`
  et `reset()`. Si le transfert DMA du paquet n'avait pas lieu, il survivait, et le
  prochain `WRITE(6)` partait dans `usatan_->writeData()` au lieu de l'image : le secteur
  destiné à la carte SD écrasait les réglages de l'appareil — et `writeData` rendant
  ST_OK, **l'écriture perdue était annoncée RÉUSSIE au pilote**. Désarmé désormais par
  `emulateCommand()` et par `clearData()`. Vérifié que le chemin NORMAL n'est pas touché :
  `clearData()` est appelé APRÈS `writeToDisk`, et `emulateCommand()` n'est jamais pris
  pour le paquet UltraSatan.
- 🐞 **`Acsi.cpp` — chemin périmé après démontage.** `unmountAll()` fermait le
  descripteur mais gardait `path`, et `mountedPath()` le rend dès que `enabled` est vrai
  (ce qui reste le cas des slots UltraSatan). `App::usatanApply()` s'en sert comme unique
  test « faut-il remonter ? » : le chemin périmé étant égal à celui voulu, le remontage
  était sauté et le slot restait « carte absente » (NOT READY / ASC $3A) jusqu'à la fin
  de la session. Le chemin part maintenant avec le descripteur, montage raté compris.
- 🐞 **`Machine.cpp` — save-state forgé, gel définitif.** Les gardes d'horloge ne
  contraignaient que l'ÉCART entre `frameStart_` et `frameEnd_` : un couple décalé DE
  FAÇON COHÉRENTE les passait toutes, et `runFrame` bouclait ensuite sur 2^58 cycles.
  `frameStart_ >= 0` n'avait aucune borne HAUTE, et le commentaire d'en tête annonçait
  pourtant fermer exactement ce trou. La fenêtre est désormais **ancrée sur l'horloge
  maître restaurée** — contrôle impossible plus haut, `sched` n'étant restauré qu'après.
  **Prouvé par forge** : offsets retrouvés en diffant deux états (frameStart_ à 23,
  frameEnd_ à 32), CRC32 du payload recalculé, décalage de 2^58 appliqué aux deux →
  l'état est REJETÉ par nom, alors qu'un état légitime charge toujours.
- 🐞 **`MidiOutHost.cpp` — course de données sur le décodeur MIDI.** `panic()` faisait
  `parser_.reset()` depuis le thread principal pendant que le thread de livraison était
  dans `parser_.byte()` — `std::vector` de SysEx écrit des deux côtés, sans verrou
  (`outMtx_` ne couvre que `emit`). Et le chemin est AUTOMATIQUE : `setDestinations` →
  `closeDestinations` → `panic`, déclenché à 1 Hz par la boucle GUI. `parser_`
  n'appartient plus qu'au thread de livraison ; `panic()` pose une demande atomique que
  le worker honore entre deux octets — l'endroit exact où une remise à zéro a un sens.
  Pas de verrou ajouté : en prendre un ferait attendre le thread d'émulation sur un
  pilote MIDI.

**Les quatre mineurs**

- **`HostPath.cpp`** — le clamp de « .. » était le corps purement Unix d'Hatari : sous
  Windows, remonter au-dessus de la racine JETAIT la lettre de lecteur et rendait un
  chemin relatif au lecteur COURANT du processus (et « //X » pour une racine UNC). La
  remontée est bornée à la racine réelle du lecteur ; 5 cas ajoutés à l'auto-test, dont
  deux Posix qui prouvent que rien n'a bougé de ce côté.
- **`StateArchive.hpp`** — la normalisation des booléens ne couvrait que les `bool`
  passés SEULS, alors que son commentaire affirmait couvrir « TOUS les booléens du projet
  d'un coup ». Un bool membre d'un agrégat copié en bloc (`Scc::Chn`, `Fpu`, `StePads`)
  recevait son octet brut — UB, et `Chn` est relu dans les DEUX polarités. `fixBools()`
  est le rattrapage, appelé sur les trois sites ; la portée réelle est écrite là où le
  commentaire mentait. C++17 n'a pas de réflexion : il n'y a pas de correctif générique.
- **`DriveSound.cpp`** — `init()` est appelé deux fois (48 kHz, puis la fréquence
  négociée) et écrasait ses trois poignées sans rien libérer : un `ma_engine`, son
  resource manager, son THREAD de travail et deux `ma_sound` aux tampons PCM décodés
  restaient vivants jusqu'à la fin du processus. `init()` commence par `shutdown()`,
  qui est idempotent.
- **`Fdc.cpp`** — `readTrackStx` convertissait en `uint16_t` un délai valant
  1 600 000 / `trackImageSize` ; `trackImageSize` vient du FICHIER et n'est borné que par
  le haut, donc toute piste STX de moins de 25 octets d'image produisait une conversion
  flottant→entier **hors domaine**, comportement indéfini ([conv.fpint]) et non un
  enroulement. Borné avant conversion.

**Gardes posées** : 10 assertions neuves au palier `fast` (5 pour le clamp de racine,
5 pour `fixBools`), plus la garde d'ancrage d'horloge prouvée par forge. Palier `full`
vert. Le dépôt n'a PAS été modifié par les agents (lecture seule imposée, `git status`
vérifié vide à la fin de la chasse).

## A12 — la première cible de livraison est validée sur du vrai matériel, et le paquet macOS n'enregistrait rien (2026-09-01)

**Le point de départ.** Huit paquets livrés, **aucun** jamais lancé sur la machine
visée : la CI construit, elle n'exécute pas. Et l'outil qui aurait pu répondre ne le
pouvait pas — `run_perfbench.py` garde des RATIOS, machine-indépendants *par
construction*, ce qui en fait une bonne barrière de CI et une réponse impossible à
« cette machine tient-elle le temps réel ? ».

**L'outil.** `run_perfbench.py --budget` (mode ajouté à l'outil existant, pas un 18ᵉ
outil — garde-fou A38) rend le **facteur temps réel absolu** : trames/s ÷ balayage
annoncé par la machine émulée. Le balayage est **lu sur la sortie** (`video: … @ NN Hz`)
et jamais supposé — il dépend de la ROM. `NEOST_HEADLESS=…` pointe le banc sur le
binaire LIVRÉ plutôt que sur le build de l'arbre. La **charge** de la machine entre dans
la config relevée : la leçon du 2026-08-25 s'appliquait aussi à l'outil qui mesure.
⚠ Ce mode ne doit jamais entrer dans un palier — un seuil absolu sur un runner de CI est
exactement le piège décrit dans l'en-tête du fichier.

**Le registre.** [`docs/HW_VALIDATION.md`](docs/HW_VALIDATION.md) : une ligne par cible,
avec la config de la machine, et un protocole en cinq pas (intégrité, contenu, chaîne de
confiance, exécution, débit). Il n'accepte que du mesuré — une case vide vaut mieux
qu'une case remplie de bonne foi.

**La passe macOS arm64** (MacBook Air M1, 8 Gio, macOS 15.6), sur le `.dmg` 0.6 **publié** :

- somme conforme à `SHA256SUMS.txt` — l'asset ayant été remplacé APRÈS la publication du
  fichier de sommes, ce n'était pas acquis ;
- contenu **100 % libre vérifié sur le paquet servi** (EmuTOS seul, trois démos, les
  trois licences) — jusque-là la promesse ne l'était que sur le script qui fabrique ;
- **le palier 0 de signature tient sur l'artefact publié** : bundle scellé
  (`Sealed Resources version=2`, `Info.plist entries=9`), *valid on disk*, et
  `syspolicy_check distribution` ne relève plus qu'**un** défaut fatal, *Notary Ticket
  Missing*. La cause du cul-de-sac « NeoST est endommagé » a donc bien disparu. Le
  `.dmg` lui-même, lui, n'est toujours pas signé ;
- **débit du binaire livré : ×26,9 temps réel au pire**, contre ×26,4 pour le build
  natif de l'arbre — le paquet universal2 ne coûte **rien de mesurable**.

🐞 **Ce que la passe a trouvé, et qu'aucun test ne pouvait voir : le paquet macOS ne
pouvait JAMAIS enregistrer sa configuration.** Sur le `.dmg` monté, `Contents/` est en
lecture seule ; la règle A36 retombe donc — correctement — sur `~/.config/neost/`. Mais
**rien ne créait ce dossier** : l'ouverture du temporaire échouait, le repli sur le
répertoire courant échouait aussi (cwd = `/` au lancement Finder), et le paquet annonçait
`[cfg] cannot write … configuration NOT saved` à chaque lancement. Tout réglage perdu à
chaque fermeture, chez **tout premier utilisateur**.

**Prouvé par expérience, pas par lecture** : (A) sans le dossier → le message ;
(B) le dossier créé à la main, *rien d'autre changé* → configuration écrite. Correctif
dans `writeConfigAtomic` (`src/gui/AppConfig.cpp`) : créer le dossier parent du chemin
retenu — et **pas** dans `resolve()`, qui est une fonction pure et le reste (c'est ce qui
la rend testable). Le message d'erreur nomme désormais le chemin VOULU : son écrasement
par le repli est ce qui rendait le défaut illisible dans le journal. Revérifié dans les
conditions exactes du défaut (bundle `chmod a-w`, `~/.config/neost` supprimé) : plus de
message, `neost.cfg` écrit. Palier `fast` vert.

**Ce qui n'est PAS acquis, et pourquoi c'est écrit** : le pas visuel de macOS. Lancé
depuis une session d'automatisation, le `.app` prend la barre de menus mais n'affiche
aucune fenêtre — **le build de dev se comporte à l'identique sur la même machine**, donc
le contrôle est négatif et rien n'incrimine le paquet : c'est le contexte d'exécution
qui ne donne pas de fenêtre. À reprendre à la main dans une vraie session graphique.
Windows, l'APK sur appareil, le Raspberry Pi et Linux restent entiers — un émulateur ne
soldera pas la case Android, c'est encore QEMU.

📌 Autre relevé de la passe, **corrigé le même jour** : le `.dmg` ne contenait **pas de
lien vers `/Applications`** — pas d'installation par glisser-déposer, il fallait copier
le `.app` à la main. `package_macos.sh` monte désormais un dossier de présentation (le
`.app` + le lien) au lieu de passer le seul bundle à `hdiutil` ; `ditto` et non `cp -R`,
parce que lui seul préserve la signature, et le sceau est vérifié APRÈS la copie — un
`.dmg` dont le `.app` est descellé rejouerait le « NeoST est endommagé » que le palier 0
vient d'éteindre. Disposition et sceau vérifiés sur un `.dmg` fabriqué et monté ici.

**Suite du même jour — les pas 1 et 2 sont soldés sur les HUIT paquets.** Ils ne
demandent aucun matériel : ils se font sur les assets publiés, depuis n'importe quelle
machine. `shasum -c SHA256SUMS.txt` → **8/8**. Contenu : `unzip -l` pour les archives,
le manifeste `files:[…]` d'`index.js` pour le bundle web (la liste faisant foi de ce
qu'`index.data` embarque — 17 entrées), et `tools/appimage_ls.py` pour les quatre
AppImage, `unsquashfs` n'existant pas sur macOS : il lit le superbloc squashfs et
décompresse la table des répertoires. **Aucune ROM Atari nulle part**, bundle web
compris — le troisième canal de la purge, ici re-vérifié sur le paquet publié. La
promesse « 100 % libre » n'était vérifiée que sur le script qui fabrique ; elle l'est
maintenant sur les artefacts servis.

🐞 **Non-conformité GPL trouvée et corrigée : le paquet web ne portait aucune licence.**
Quatre fichiers, `index.*`, rien d'autre — et la page ne mentionne ni GPL ni licence.
Il est pourtant distribué DEUX fois : le `.zip` de la release et le site GitHub Pages.
C'est la non-conformité même que le 2026-08-19 avait corrigée pour les paquets de
bureau ; le job `wasm` était l'un des **deux** jobs de paquet sans garde de licence.
Le job pose désormais les trois textes dans `wasm/licenses/`, les vérifie sur le patron
des six autres et les zippe — Pages les reçoit aussi, son artefact étant le dossier
`wasm/`. **Huit jobs distincts gardent maintenant les licences**, ce que
`docs/RELEASE.md` affirmait déjà alors qu'ils n'étaient que **sept** : l'affirmation
comptait des occurrences, pas des jobs (`borne` en porte deux). Elle devient vraie.
L'autre job non gardé, `android`, s'est révélé SAIN et n'a rien reçu :
`stage_assets.sh` pose les licences sous `set -euo pipefail`, un `cp` qui échoue casse
le build — garantie par construction, une garde de plus n'aurait été que de la cérémonie.
⚠ Correctif de CI : il ne sera exercé qu'à la prochaine construction de release. Vérifié
ici autant que ce poste le permet (YAML valide, logique de l'étape rejouée à la main →
zip portant bien `licenses/`).

**Troisième temps — ce qui se tranche SANS la cible, et un trou structurel.**
Deux classes de défaut de premier lancement se vérifient sur l'artefact depuis
n'importe quel poste. **Windows** : la table d'importation PE des deux exécutables ne
cite que des DLL système (`KERNEL32`, `USER32`, `GDI32`, `OPENGL32`, `WINMM`, `WS2_32`,
`SHELL32`, `msvcrt`) — le build MinGW est statique, donc le classique « il manque
`libstdc++-6.dll` » est **exclu** sans machine Windows. **Raspberry Pi** : le plancher
glibc était **déjà gardé** (le job `raspberry` échoue au-delà de `GLIBC_2.36`) — rien
ajouté, le contrôle est au bon endroit.

Au passage, la CI en fait plus qu'A12 ne le laissait entendre : **six jobs** lancent
`tools/smoke_package.sh` sur le paquet (version, boot EmuTOS, disquette embarquée, HD
GEMDOS). Ce qui manque n'est donc pas « le paquet ne démarre jamais », mais trois choses
précises : l'INTERFACE (pas d'affichage en CI), le MATÉRIEL réel, et le CHEMIN
D'INSTALLATION d'un utilisateur.

⚠ **Le trou structurel, et il explique le bug du matin** : les six smoke-tests tournent
sur un dossier **EXTRAIT**, donc inscriptible (`squashfs-root/usr`,
`dist/NeoST.app/Contents`, `_check/*/`). Le support de livraison réel — image montée en
lecture seule — n'est jamais exercé. Dans un dossier extrait, le chemin portable est
inscriptible et la règle A36 n'atteint jamais sa branche « config utilisateur » : le
défaut ne pouvait pas apparaître.

**Le défaut de configuration touche donc 5 paquets sur 8, pas seulement macOS.** Aucun
paquet ne livre de `neost.cfg` portable (vérifié sur les huit) : tout support monté en
lecture seule bascule sur `~/.config/neost/`, ce qui vise le `.dmg` **et les quatre
AppImage**. Le `.zip` Windows y échappe (extrait dans un dossier inscriptible), l'APK a
sa propre logique, le web n'est pas concerné. ⚠ Pour le `.dmg` c'est MESURÉ ; pour les
AppImage c'est DÉDUIT de trois faits vérifiés (aucun `neost.cfg` livré, montage en
lecture seule, règle A36) — pas exécuté, faute de machine Linux, et la distinction est
maintenue exprès.

**Garde posée, vérifiée par mutation.** `tests/selftest_logic.cpp` teste maintenant
l'ÉCRITURE et non plus seulement la règle : écrire une config dans un dossier qui
n'existe pas doit réussir ET créer le dossier. `src/gui/AppConfig.cpp` entre dans
`neost-selftest` pour cela (aucune dépendance ImGui). Correctif retiré → **2 FAIL**,
correctif remis → 337 OK. Le test d'A36 était PUR : il prouvait quel chemin la règle
retient, jamais qu'on sache y écrire — le défaut s'est logé dans l'intervalle exact
entre les deux, et c'est la leçon à retenir de tout ce chantier.
📌 Piège d'outillage rencontré en chemin : restaurer le fichier muté avec `cp` dans la
MÊME SECONDE que la compilation de son `.o` laisse `make` croire l'objet à jour — la
suite rougissait avec le correctif pourtant en place. `touch` puis reconstruction.

**Quatrième temps — la conformité est éteinte EN LIGNE, et le jour J est préparé.**
Le job `pages` se déclenche au push sur `main`, et son artefact est le dossier `wasm/` :
pousser le correctif a donc suffi à redéployer le site. **Vérifié en production** —
`GPL-3.0.txt`, `GPL-2.0.txt` et `THIRD-PARTY.txt` répondent HTTP 200 sur
`habib256.github.io/neost`. La non-conformité GPL est close sans qu'aucun tag soit posé.
La garde ajoutée au job `wasm` est passée verte à sa première exécution.

`docs/RELEASE.md` reçoit un § **JOUR J** : le numéro dû (`0.6.1` — PATCH, parce que la
0.6 publiée ne conserve aucun réglage sur 5 paquets sur 8), ce que la release emporte,
les trois pas qu'on saute (bump des trois endroits, le cache `NEOST_VERSION_STR`, le
palier `full`), les **notes de release EN ANGLAIS déjà rédigées** — le job `publish` les
génère sinon à partir de titres de commits français — et l'action d'après-publication qui
solde le dernier blocage (supprimer 0.5.2/0.5.4). Rien n'est bumpé d'avance **à dessein** :
`check_release.py` exige que les trois numéros soient égaux, et une version bumpée sans
tag ferait mentir le dépôt aussi sûrement que l'inverse.

**Cinquième temps — le trou structurel est fermé, pas seulement constaté.** Les quatre
phases de `smoke_package.sh` ÉCRIVENT dans le paquet (captures, journaux, dossier
GEMDOS) : elles exigent donc un dossier EXTRAIT, et c'est ce qui les rendait
structurellement incapables d'exercer le support que l'utilisateur lance vraiment — un
`.dmg` monté ou un AppImage, tous deux en LECTURE SEULE. Le défaut de configuration est
passé exactement par là.

**5ᵉ phase** : retirer le droit d'écriture sur le paquet, relancer le binaire livré
depuis un répertoire EXTÉRIEUR, vérifier qu'il démarre en rendant une image et qu'il n'a
**rien déposé** dans son paquet. Elle ne prouve pas le réglage (l'écriture de `neost.cfg`
est le fait du binaire GUI, qu'aucune CI ne peut lancer faute d'affichage — c'est la
garde unitaire de `neost-selftest`) mais la PROPRIÉTÉ dont ce défaut n'était qu'un cas.
Mutation : une écriture délibérée est détectée ; les permissions sont rendues même sur
échec (le `trap` les rétablit avant de nettoyer, sinon un arbre non supprimable resterait).
⚠ `chmod` et non un vrai montage — celui-ci dépend de la plateforme (hdiutil, FUSE, root)
quand le retrait du droit d'écriture capture la même propriété partout ; sous MSYS2 il est
largement inopérant, la phase y est faible et le script le DIT.

Éprouvée sur le paquet **fabriqué par la CI** (artefact `NeoST-macOS-universal2-dmg` du
run de `a500bd6`, monté puis recopié) : les cinq phases passent.
📌 Trouvé en la posant : `neost-headless` résout `disks/diskA.st` par rapport au
RÉPERTOIRE COURANT, là où le frontend GUI résout par rapport au binaire — lancé
d'ailleurs, le headless perd la disquette embarquée et la capture sort uniforme. Sans
conséquence (c'est l'outil de débogage, lancé depuis le dépôt), mais la phase passe ses
chemins en absolu, et le piège est écrit là où quelqu'un le relira.

## Plus aucune référence oracle non re-dérivable : `spec512_bands` s'ancre sur la VBL par `stop` (2026-09-01)

Dernière astérisque d'A11. Hatari ne se reproduisait pas lui-même sur ce disque (deux runs →
deux jeux de phases disjoints, 2 460 px de la référence au mieux) : son RNG de boot décale le
démarrage du programme de quelques cycles, et une resynchro par scrutation de `$FF8207` ne se
recale qu'à ~20 cycles près — sur l'étalon dont TOUT l'objet est de rendre un cycle CPU
visible. `oracle_scan` n'y pouvait rien : le décalage est sous-trame.

Le remède est dans le **programme**, pas dans l'outillage. La séquence vit dans le handler de
VBL et le programme attend en **`stop #$2300`** : une interruption prise depuis STOP a une
latence FIXE, là où un `bra.s` d'attente (l'ancrage de `freq_switch`, suffisant là-bas) la
prend à une frontière d'instruction, jusqu'à 10 cycles de jitter. Mesuré : 2 runs Hatari →
**mêmes 3 phases** ; NeoST rend **ces mêmes 3 images** (matrice 3×3 des phases, zéro sur la
diagonale). L'image cycle sur 5 trames — le handler démarre 4 cycles plus tard à chaque trame
(première écriture à cyc 138, 142, 146…) — **identiquement chez Hatari** : c'est le programme,
et `oracle_scan` retient la trame identique, qui existe dans toute fenêtre de 5.

Référence régénérée (trame nominale, décalage 0, une image comparée) ; run frais identique.
L'exclusion `oracle_check: false` est levée, le mécanisme reste. Le job hebdomadaire confronte
désormais **7 étalons** — les 7 oracles sur ROM libre, sans exception. Règle retenue pour tout
étalon généré dont la mesure est sous-ligne : ancrer sur la VBL par `stop`, jamais sur le
compteur vidéo.

## V3 est CLOS : l'attribution de ligne à la grille réelle devient le défaut — et le verrou ne faisait rien (2026-09-01)

Dernier reste du front « précision cycle » à valeur élevée. Le verrou `NEOST_LINELEN_ATTR`
(attribution des écritures freq/res à la grille RÉELLE des débuts de ligne, contre la grille
fixe `frameCycle/512`) était OFF depuis toujours, faute d'étalon qui bascule la fréquence en
cours de trame — Closure avait été essayée et réfutée le 2026-08-30. « Le palier `full` est
vert avec le verrou armé » se lisait comme une non-régression ; c'était pire que ça.

**L'exhibiteur.** `tools/make_freqswitch_test.py` → étalon **`freq_switch`** (généré, ROM
libre). Le levier est l'accumulation : une ligne 60 Hz fait 508 cycles, pas 512, donc la
grille réelle dérive de 4 cycles par ligne — et il faut **plus d'une ligne entière** de
dérive (≥ 128 lignes 60 Hz) pour que les deux modèles désignent des lignes différentes. C'est
exactement pourquoi aucune démo du dépôt ne l'exhibait : leurs bascules sont ponctuelles.
Structure : plage de 140 lignes 60 Hz (560 cycles de dérive) puis 8 bascules 50/60
alternées, écran rempli d'index 1 pour que la largeur affichée de chaque ligne se lise.
⚠ **Ancré sur la VBL**, et c'est la leçon de la première version : se resynchroniser sur le
compteur vidéo — le bon choix de `make_spec512_test.py` — est faux ici, le compteur dépendant
de la fréquence, donc de ce qu'on mesure ; dès 2 lignes de 60 Hz l'image changeait d'une
trame à l'autre. Dans le handler de VBL (MFP coupé, IPL 3), 12 trames NeoST et 17 trames
Hatari sortent md5-identiques.

**Ce que l'exhibiteur a montré d'abord : le verrou n'avait aucun effet.** Image bit-identique
dans les deux positions. L'instrumentation `[varline]` annonçait pourtant 17 écritures sur 18
mal attribuées, jusqu'à 2 lignes d'écart. Un second diagnostic (`[attr]`, gardé) a dit lequel
des deux modèles tournait vraiment : sous le verrou, seul le **cycle** bougeait (+4), jamais
la **ligne**. Cause : dans le replay la longueur de ligne retombait à `cpl` à CHAQUE ligne et
n'était corrigée que par un `Freq_match` tombant SUR la ligne ; 140 lignes de 60 Hz sans
écriture restaient à 512, la grille réelle ne dérivait jamais. Le verrou ne pouvait pas
produire l'effet pour lequel il existe.

**Le correctif**, une ligne de principe : la longueur de base de chaque ligne est celle
qu'implique l'état freq/res au début de ligne (`glueLineLenFor`, ≙ `Video_StartHBL` →
`nCyclesPerLine` chez Hatari), les `Freq_match` la raffinent ensuite comme avant — dans le
replay comme sur le chemin live.

**La preuve, au niveau de la Glue.** Trace `--trace video_sync` d'Hatari contre `[attr]` :
même cycle-trame des deux côtés (`video_cyc_w` = `fc` exactement), et avec le correctif
**les 18 écritures de la trame sont attribuées à la même ligne ET au même cycle** —
`169/336 174/268 179/224 184/156 189/112 194/44 199/4 203/444 208/400 213/332 218/288
223/220 228/176 233/108 238/64 242/508 247/468`. La grille fixe en manque 17 sur 18, d'une
à deux lignes. Les frontières de blocs visibles suivent (`135,136,140,141,145,146,150,151,
155,156`, identiques).

⚠ **Le pixel n'était pas juge.** 56 % d'écart image contre l'oracle — parce qu'Hatari rend
les lignes 60 Hz d'une trame 50 Hz avec l'artefact de recopie « left+2 » tranché en A40 :
toute la ligne décode à l'index 8 ($333), décalée. Mesuré ligne à ligne : y=50 (plage 60 Hz)
NeoST `44..363` index 1, Hatari `32..351` index 8 ; y=137 (ligne 50 Hz) **identiques**. D'où
`ref_kind: snapshot`, la preuve oracle consignée au `ref_note`.

**Promotion.** Défaut ON ; le palier pixel entier reste à **0 px** avec le canal armé — rien
d'existant ne bouge, seul l'exhibiteur le voit, c'est ce qu'il fallait. `NEOST_LINELEN_ATTR=0`
fait rougir `freq_switch` à **16 408 px** (garde vérifiée par mutation) ; `glue_selftest_attr`
garde désormais la position DÉSARMÉE pour que l'A/B reste exécutable. `env_locks.json`,
bandeaux de `Shifter.cpp`/`.hpp`, `docs/HATARI_DIVERGENCES.md`, `docs/CYCLE_ACCURACY.md` à jour.

## L'oracle se pilote au clavier à la VBL près, perd sa LED, et ffmpeg cesse de renuméroter ses trames (2026-09-01)

Trois verrous d'outillage réglés à la source, après la première exécution d'A11 qui avait
laissé `nocooper` « non re-dérivable » faute de pouvoir tenir la touche espace.

- **Appui touche, précis à la VBL.** `HATARI_ORACLE_KEYS="down:up:scancode …"` (manifeste :
  `oracle_keys: [[900, 960, 57]]`) : `--parse` pose un point d'arrêt `b VBL = N :once` par
  événement, Hatari s'y GÈLE sur son prompt (stdin = une fifo tenue par le script), on pousse
  `hatari-event keydown|keyup` dans la fifo de contrôle puis `c` — appliqué à la VBL N+1,
  déterministe, sans aucune attente horloge. Tout prompt reçoit un `c`, même inattendu.
  **Deux affirmations de la doc étaient fausses** et coûtaient cher : `--cmd-fifo` ne
  désactive PAS le fast-forward (562,9 VBL/s avec, 565,0 sans) — la chorégraphie « temps réel
  + sleep 30 s » n'avait pas lieu d'être — et la fifo ne bloque pas à l'ouverture
  (`O_RDONLY|O_NONBLOCK`, `control.c:553`) ; en revanche un writer laissé connecté fait
  rendre `EAGAIN` à chaque trame, que Hatari journalise : le writer n'est ouvert que le temps
  d'un message. Vérifié sur No Cooper : trame 6929 retenue (+139), **identique à la capture
  NeoST et à la référence commise** — l'oracle posé à la main est re-dérivable.
- **La LED disquette n'est pas une fatalité** : `--drive-led off`. Zone vérifiée entièrement
  noire. Le masque `buffer_noled` reste tant que des références commises la portent.
- **ffmpeg renumérotait les trames.** Hatari encode chaque image PNG en `pal8` dès qu'elle
  tient en 256 couleurs, en `rgb24` sinon — le format change sans arrêt (nocooper : 0-2 pal8,
  3 rgb24, 4-408 pal8, 409 rgb24…). À chaque changement ffmpeg reconstruit son graphe et le
  `n` de `select` **repart de zéro** : « frame 1000 hors de l'AVI » alors que `ffprobe` en
  compte 1 100 — et une fenêtre de scan silencieusement décalée. `-reinit_filter 0`
  (+ `-pix_fmt rgb24`) sur les deux extractions de `hatari_oracle.sh`.
- Bonus : `HATARI_ORACLE_KEEP=1` conserve AVI et journal d'un run (c'est ce qui a permis de
  voir les deux points précédents), et le script est écrit pour le bash 3.2 de macOS (pas de
  `mapfile`), celui que `run_etalons.py` invoque.

Périmètre du job hebdomadaire : **6 étalons** confrontés en CI (nocooper compris) ; seul
`spec512_bands` reste déclaré non re-dérivable, pour sa raison propre.

## A11 — l'oracle Hatari entre en CI, et sa première exécution trouve deux références non re-dérivables (2026-09-01)

Dernière boucle de validation entièrement manuelle du projet. `tests.yml` compare depuis
août la capture NeoST aux références commises à chaque push — une non-régression : « NeoST
rend encore ce qu'il rendait ». Il ne disait rien de la question qui FONDE ces références :
Hatari, la source de vérité matérielle, rend-il toujours la même chose ? Cette moitié-là ne
tournait que sous les doigts du mainteneur.

**Le mode manquait, pas seulement le job.** `run_etalons.py --oracle` **écrase** les
références : il sert à en POSER une, jamais à en contrôler une — il efface la preuve qu'il
devrait comparer. D'où `--oracle-check`, non destructif : il rejoue Hatari au pin, retient
(via `oracle_scan`) l'image identique à la capture NeoST du jour, puis la CONFRONTE à la
référence commise sans jamais écrire dans `tests/reference/`. Quand il passe, trois choses
sont vraies d'un coup :

```
NeoST  ==  référence commise  ==  Hatari (aujourd'hui, au pin)
```

Il attrape ce qu'aucun autre palier ne voit : une référence régénérée contre un oracle non
épinglé, un pin déplacé sans repose des références, un ffmpeg dont le décodage bouge.
**Garde vérifiée par mutation** — 1 pixel modifié dans une référence commise suffit à la
faire échouer (le contraire d'un garde-fou qui ne mord jamais, cf. A38).

`.github/workflows/oracle.yml` : **hebdomadaire** (lundi 04:00 UTC) plus
`workflow_dispatch`, jamais au push — bâtir Hatari et balayer les fenêtres coûte des
minutes, et ce qui dérive ici dérive en semaines. Le pin est **lu** dans
`tools/setup_hatari.sh` pour former la clé de cache, plutôt que recopié : une clé qui
répète une constante finit par mentir sur ce qu'elle met en cache, et un cache survivant à
un changement de pin ferait tourner l'ANCIEN Hatari en prétendant valider le nouveau.
Mesuré : **5 min 31** pour les 8 étalons re-dérivables sur un poste de dev au repos, et
**13 min 43** pour la première exécution réelle du job (runner ubuntu-24.04, cache froid —
build complet d'Hatari inclus), verte : 5 étalons confrontés, les 3 `spectrum512_diapo*`
sautés faute de ROM Atari et recensés comme tels. Le job n'est donc pas seulement écrit,
il a tourné.

### Ce que la première exécution a trouvé

Deux des dix références `ref_kind: oracle` ne sont **pas re-dérivables**, chacune pour une
raison propre — et ce n'était écrit nulle part.

- **`nocooper`** : son oracle exige une touche **TENUE** (espace, vbl ~900) que
  `hatari_oracle.sh` ne sait pas injecter — il faut `--cmd-fifo` + `keydown`/`keyup`. La
  référence avait donc été posée à la main. Second obstacle du même ordre, resté invisible
  jusqu'ici : le run NeoST utilise `--fastfdc` alors qu'`oracle_fastfdc` est absent de
  l'entrée, donc les deux timelines ne sont même pas alignées.
- **`spec512_bands`** : **Hatari ne se reproduit pas lui-même** dessus. Deux runs de la
  MÊME ligne de commande donnent deux jeux de phases **entièrement disjoints** (md5 des
  trames de la fenêtre : aucun commun). C'est la rançon exacte de ce que cet étalon
  mesure — la position horizontale des bascules de palette dépend du cycle de l'écriture,
  c'est le seul endroit du rendu où un cycle de CPU se voit à l'œil — et le tirage RNG de
  la position angulaire de la disquette décale le démarrage du programme.
  **`oracle_scan` n'y peut rien** : il corrige une renumérotation de TRAMES, or le décalage
  est **sous-trame**. Les 4 phases présentes dans une fenêtre de 181 trames diffèrent
  toutes de la référence — la moins pire à **2 460 px**, avec des couleurs permutées
  circulairement sur 4 px au bord de chaque bande, signature d'un décalage de 4 cycles.

⚠ **Aucune des deux n'est un bug de NeoST, et aucune n'est une mauvaise référence.** Celle
de `spec512_bands` est un authentique oracle Hatari — elle porte sa LED disquette — et
prouve ce qu'elle prouve : un jour, sur un run donné, NeoST a rendu cette image AU PIXEL
comme Hatari. Elle n'est simplement pas RE-DÉRIVABLE. Une référence peut donc être **vraie
et non reproductible**, cas qui n'était pas prévu par l'outillage.

Le manifeste le déclare désormais : `oracle_check: false` + `oracle_check_note`, où **la
raison est OBLIGATOIRE** — sans elle `--oracle-check` refuse de tourner plutôt que
d'exclure en silence. Le journal les nomme à chaque exécution, comme les SKIP de ROM
propriétaire. Périmètre réel en CI : **5 étalons** (blitter_hog, cuddly_demos, scroll_8264,
scroll_8265, trace_odd) — les 3 `spectrum512_diapo*` dépendent d'une ROM Atari que le dépôt
ne porte plus depuis la purge. Le décompte est imprimé : un « TOUS OK » sur deux étalons au
lieu de cinq doit se voir.

## A41 — les 27 px de Closure sont à Hatari : il colore avec des écritures pas encore faites (2026-09-01)

Dernier écart oracle inexpliqué du dépôt, résidu d'A40 : l'étalon `closure` tombait à
**27 px / 114816** contre l'oracle Hatari, **tous sur la ligne 0** du buffer — la première
ligne affichée (`sl=34`), celle qu'ouvre le retrait de bordure haute — chaque pixel fautif
portant une couleur *voisine d'un cran* ($210 côté NeoST là où Hatari donne $310).

**Le verdict : NeoST est fidèle, Hatari anticipe.** Et il est MESURÉ, pas déduit. En
instrumentant `Spec512_StartFrame` dans l'arbre `extern/hatari` (gitignoré ; sonde révoquée
et binaire rebâti au pin `f0736b2` juste après), la palette d'**amorce** qu'Hatari emploie
pour cette ligne sort telle quelle :

```
[probe] vover=3 nStartHBL=34 STScreenStartHorizLine=0 OVERSCAN_TOP=29 nScanLine=29 skip=5
        seed=000 100 200 210 310 310 320 420 430 531 442 541 552 652 652 763
```

Or ces seize valeurs sont **exactement**, registre par registre, le bloc que la démo écrit
aux **cycles 438-508 de cette même ligne 34** — relevé indépendamment côté NeoST par
`NEOST_SPEC512_TRACE`. Hatari colore donc les pixels des cycles 56-144 avec des écritures
qui n'auront lieu que 380 cycles plus tard, sur la même ligne. Aucun faisceau ne fait ça.

**La cause, dans le code d'Hatari** : `Spec512_StartFrame` (`spec512.c:233`) fait
`nScanLine += OVERSCAN_TOP` dès que `V_OVERSCAN_NO_TOP` est armé — les `CyclePalettes` des
scanlines **0 à 28 ne sont jamais rejouées**. Le bloc d'initialisation de la démo vit
lignes 1-2, en plein dedans : il est perdu, et l'amorce retombe sur `pHBLPalettes[]`, que le
`pHBLPalettes -= OVERSCAN_TOP` de `video.c:3429` — commenté « FIXME useless ? » par Hatari
lui-même — a garni d'écritures postérieures.

**Conséquence actée** : `closure` reste `ref_kind: snapshot` **définitivement**, comme
`overscan_top` (A40). Le passer en `oracle` installerait l'anticipation d'Hatari comme
référence ; la self-capture, elle, garde la non-régression AU PIXEL. L'entrée est écrite au
`ref_note` de l'étalon, aux verdicts (`docs/CASE_STUDIES.md`) et à l'inventaire maître
(`docs/HATARI_DIVERGENCES.md` § *Cas où NeoST améliore Hatari*).

**Le minimum a été CHERCHÉ avant de conclure**, parce qu'un écart de 27 px sur une démo qui
anime sa palette ressemble d'abord à une capture mal alignée : 70 trames NeoST voisines
(10471-10540) comparées à l'oracle commis donnent **27 ou 43 px, jamais 0**. Ce n'est donc
pas un défaut d'alignement, et l'`oracle_scan` de l'étalon n'y peut rien.

📌 **Deux pièges d'outillage payés en route**, à ne pas repayer :
- la palette d'init de cette démo **change à chaque trame** ; une trace `--trace video_color`
  d'Hatari prise sur une AUTRE trame que la capture comparée mène droit à une fausse piste
  (vécu : la première lecture accusait un décalage de ligne inexistant). Armer la trace sur
  la bonne trame : `--parse f` avec `b VBL = N :once :file arm.txt`, `arm.txt` contenant
  `trace video_color` puis `cont` ;
- l'égalité de breakcond s'écrit **`=`**, pas `==` : le parseur scinde `==` en `= =` et
  refuse la condition (« Unrecognized number prefix in '=' »).

Itération ramenée de 20 s à 1 s par `--save-state` à la trame 10499 puis `--load-state
… --frames 1` : capture **identique au pixel** à la référence, donc utilisable comme banc.

## Le MIDI Windows rejoint macOS et Linux — backend winmm (2026-08-31)

Suite directe du chantier ci-dessous, sur la dernière plateforme en retard. L'inventaire
d'entrée était net : sous Windows, `MidiOutHost::destinations()` et
`MidiInHost::sources()` rendaient des listes **vides**, `available()` disait faux, et la
page MIDI cachait sa moitié « appareils matériels » — gardée, à tort, par
`portAvailable()` (le port *virtuel*) plutôt que par la disponibilité des
**destinations**. Un Windows avec un clavier maître branché voyait donc une page vide.

**Livré** : backend **winmm** dans les deux ponts existants (une troisième branche `#if`,
pas un fichier parallèle — la logique partagée reste partagée) et
`audio/MidiWinmm.hpp` pour ce qui est propre à Windows.

- **Destinations** : `midiOutOpen` par appareil, `midiOutShortMsg` pour les messages
  courts, `midiOutLongMsg` pour le SysEx avec récolte différée des tampons (un dump de
  4 Ko met plus d'une seconde à sortir à 31 250 bauds : ni attendre, ni libérer).
- **Sources** : `midiInOpen` en **`CALLBACK_THREAD`**, pas `CALLBACK_FUNCTION`. La
  documentation winmm interdit d'appeler autre chose qu'une courte liste blanche depuis
  un callback, et `midiInAddBuffer` — indispensable pour ré-armer les tampons SysEx —
  n'en fait pas partie. Une file de messages sur notre thread rend l'opération légale et
  réutilise le thread déjà présent pour ALSA.
- **Identifiant unique, que Windows était censé ne pas avoir** : `MIDIOUTCAPS` ne donne
  qu'un nom tronqué à 31 caractères et, pour le Circuit Tracks testé, `mid=65535
  pid=65535` — rien. `midiOutMessage(DRV_QUERYDEVICEINTERFACE)` rend en revanche le
  chemin d'interface (`\\?\usb#vid_1235&pid_0139&mi_00#6&33d600c&0&0000#{...}`), dont la
  partie médiane est le chemin **physique** : deux appareils du même modèle sont donc
  discernables. Windows rejoint CoreMIDI ; ALSA reste la seule plateforme sans
  identifiant stable. Corollaire assumé : changer de prise USB change l'identifiant, et
  le repli par nom le signale au journal.
- **`timeBeginPeriod(1)` tant qu'une sortie est ouverte.** Sans lui, Windows réveille le
  thread de livraison par tranches de ~15,6 ms et tout l'horodatage (ancre + `lead`)
  serait arrondi à cette tranche. Mesuré A/B, 40 échéances de 50 ms vers le Circuit
  Tracks : **σ 0,30 ms / écart max 0,90 ms** avec, contre **σ 5,34 ms / 13,10 ms** sans.
- **`shortMessageLength()`** (`MidiMessageParser.hpp`) : `MM_MIM_DATA` empaquette un
  message dans un mot sans dire combien d'octets comptent. Pousser les trois aveuglément
  ajouterait une donnée fantôme après un Program Change, que le running status avale en
  silence. Fonction PURE, donc 14 cas dans `neost-selftest` — exécutés aussi sur macOS et
  Linux, où aucun clavier n'est branché en CI.
- **La banque GM entre dans les paquets.** `packaging/stage_free_data.sh` n'embarquait
  pas `roms/gm/` : la case « Built-in General MIDI synth » du chantier précédent était
  donc morte dans **tous** les binaires livrés (TinySoundFont ne joue rien sans banque,
  et aucun Windows ne fournit de `.sf2`). `packaging/licenses/THIRD-PARTY.txt` annonçait
  pourtant le fichier — l'annonce est redevenue vraie.

**Ce qui reste hors de portée** : le port virtuel « NeoST MIDI OUT ». Windows n'a aucune
API pour créer un port que les autres applications voient (ni winmm, ni WinRT MIDI 1.0) ;
il y faut un pilote tiers (loopMIDI), dont le port apparaît ensuite comme un appareil
ordinaire, en destination **et** en source. La page MIDI le dit au lieu de laisser une
case grisée sans explication. Windows MIDI Services (MIDI 2.0, Win11) le ferait
nativement, mais s'installe à part et exigerait une pile WinRT/COM que le zip autonome
ne peut pas emporter.

**Vérifié sur matériel réel** (Windows 11, Novation Circuit Tracks en USB, llvm-mingw) :
`--midi-list` énumère l'appareil avec son identifiant ; `--midi-in-device` fait entrer
35 octets d'horloge dans l'ACIA en 1,3 s (0 perdu) ; le GUI ouvre destination + source
canalisée d'un coup, apprend l'identifiant et livre 0 octet en retard ; gamme, SysEx,
running status et panique éprouvés sur l'appareil. Paliers `fast` **et `full` verts sous
Windows** — une première, qui a demandé quatre correctifs d'outillage sans rapport avec
le MIDI (voir ci-dessous).

### Quatre bugs d'outillage que Windows a mis au jour

Aucun n'est lié au MIDI ; tous empêchaient de valider quoi que ce soit sur cette
plateforme, ce qui explique qu'ils aient survécu — la suite de tests n'y avait jamais
tourné, et personne ne pouvait le voir depuis un Mac ou une CI Linux.

- **`tools/compare_screenshot.py`** : `mkstemp` rend un descripteur **ouvert**, laissé
  tel quel avant de faire écrire ffmpeg dans le fichier. Sous POSIX, simple fuite de
  descripteur (une par comparaison) ; sous Windows le fichier est verrouillé, ffmpeg
  échoue — et le `unlink` du `finally` échouait à son tour, **masquant** le vrai
  message (« ffmpeg est requis »). Toute référence PNG (les captures d'oracle Hatari)
  était incomparable.
- **`tools/check_doc_anchors.py`** : le motif `[A-Za-z_][A-Za-z0-9_]*` était passé à
  `grep` en argument. Sous git-bash/MSYS, `grep.exe` re-découpe la ligne de commande et
  prend ce motif pour un **glob** qu'il expanse. Résultat : « 197 ancres mortes » sur des
  symboles bien vivants (`Machine::runFrame`…). Le scan des lexèmes se fait désormais en
  Python — plus de dépendance à grep, et 0 ancre morte.
- **Le suffixe `.exe`** : les huit outils qui lancent un binaire le cherchaient sous son
  nom POSIX, donc la suite se déclarait « non bâtie » alors que tout était compilé. Le
  contournement évident (copier `neost.exe` en `neost`) est un PIÈGE — la copie ne suit
  pas les rebuilds et on teste alors un binaire périmé, sans rien qui le dise.
- **`gui_available()`** sautait le boot GUI dès que `DISPLAY`/`WAYLAND_DISPLAY`
  manquaient — ce qui ne veut rien dire hors X11/Wayland. macOS était déjà excepté,
  Windows non : la cible `neost` n'était donc lancée par la suite sur **aucune** des
  deux plateformes non-Linux.

Reste connu, non corrigé (hors sujet de ce chantier) : les outils lisent leurs fichiers
sans `encoding="utf-8"`, or le cp1252 de Windows échoue sur `etalons.json` — d'où le
`PYTHONUTF8=1` nécessaire devant `run_all.py` sur cette plateforme.

## Le synthé GM intégré cesse d'être un privilège macOS (2026-08-30)

Objectif : **le support MIDI doit être aussi complet sous Linux que sous macOS.**
L'inventaire donnait un seul manque : la case « Built-in General MIDI synth » était
morte hors macOS — le commentaire de `MidiOutHost.hpp` affirmait « aucun équivalent
gratuit et embarquable sous Linux/Windows » et renvoyait l'utilisateur vers un
FluidSynth à installer et câbler lui-même. Tout le reste (port virtuel ALSA,
destinations et sources matérielles par nom, MT-32/Munt, profils, panique, avance
réglable) était déjà à parité.

**Livré** : `audio/GmSynth` — TinySoundFont (**vendorisé** dans `extern/tsf`, MIT, un
seul header, même politique que Moira/Munt) + banque **TimGM6mb livrée** dans
`roms/gm/` (5,7 Mo, GPL-2, archive Debian `timgm6mb-soundfont` — l'équivalent de la
banque GS qu'Apple embarque dans l'OS). `gm_soundfont=` accepte un `.sf2` ou un
dossier, avec repli sur `/usr/share/soundfonts` et `/usr/share/sounds/sf2`.

Le rendu suit le schéma Mt32Synth, PAS le chemin temps réel du DLSMusicDevice :
octets datés du cycle 68000 → messages (parseur partagé `MidiMessageParser`) →
découpe du bloc de la trame aux dates des messages → mix dans `Audio::produceFrame`.
Précision à l'échantillon, zéro gigue d'hôte — sur ce point Linux sort MIEUX loti que
macOS. Fader « Built-in GM synth » sur la page Sound (`mix_gm=`), statut de banque sur
la page MIDI, panique câblée, fermeture/réouverture sur changement de fréquence du
périphérique et chargement de profil.

Au passage : le libellé du menu Machine disait « CoreMIDI port » même sous Linux —
il suit désormais `portKindName()` (ALSA). Et Windows, sans rien lui écrire de
spécifique, gagne le même synthé (TSF est portable ; winmm reste le manque pour le
port virtuel et les appareils, cf. `TODO.md`).

**Garde** (`neost-selftest`, palier `fast`) : ouverture de la banque LIVRÉE, « la note
posée à mi-trame ne sonne que la seconde moitié » (datation à l'échantillon), canal 10
percussif, silence après note-off + release, close idempotent. Vérifié sur machine
réelle : le Circuit Tracks branché est énuméré (`--midi-list`) et visible en
destination comme en source.

## La note de la page MIDI manquait : la police de TEXTE lui volait son codepoint (2026-08-30)

Rapport : « l'icône dans la fenêtre config du MIDI devrait être une note, elle n'apparaît
pas ». Elle était pourtant bien déclarée (`ICON_FA_MUSIC`, U+F001) et bien présente dans
`fonts/fa-solid-900.ttf` — vérifié en lisant la table `cmap` du fichier.

**La cause est une collision de codepoints.** `fonts/DejaVuSans.ttf`, notre police de
TEXTE, occupe une partie de la zone à usage privé : **U+F000-F003** (ses ligatures
ff/fi/fl/ffi héritées) et U+F400+ — exactement là où vit Font Awesome. Or ImGui parcourt
ses sources **dans l'ordre** et retient la **première** qui sait fournir le codepoint
(`ImFontBaked_BuildLoadGlyph`, imgui_draw.cpp:4590-4610) : DejaVu, chargée en premier,
gagnait. La page MIDI affichait donc une ligature « fi » de 15 px là où on attendait une
note — indiscernable d'une icône absente.

Une SEULE des 35 macros est concernée (comptées : `ICON_FA_MUSIC` est la seule dont le
codepoint tombe dans le domaine PUA de DejaVu), ce qui explique pourquoi rien d'autre ne
manquait et pourquoi le bug a tenu si longtemps.

**Correctif** : `GlyphExcludeRanges = { 0xF000, 0xF8FF, 0 }` sur la police de TEXTE —
le champ existe pour exactement ce cas (« designed to exclude ranges from a font source,
when merging fonts with overlapping glyphs », imgui.h:3728), et
`ImFontAtlasBuildAcceptCodepointForSource` refuse alors ces codepoints à DejaVu, si bien
que la source Font Awesome est consultée. Sans risque collatéral : aucune étiquette de
l'interface n'utilise la PUA hors des macros d'icônes, et ImGui ne fait pas de
substitution de ligatures.

**Garde posé** (`tools/check_icon_glyphs.py`, palier `fast`) : une icône se perd en
silence de deux façons, et le script ferme les deux — (1) codepoint ABSENT de la police
d'icônes (macro tapée à la main, glyphe qui n'existe qu'en variante Regular/Brands), (2)
codepoint revendiqué AUSSI par la police de texte sans `GlyphExcludeRanges`. Il lit les
tables `cmap` des deux `.ttf` et les macros de `UiCommon.hpp`. Vérifié qu'il ROUGIT : en
retirant l'exclusion, il sort 1 en nommant `ICON_FA_MUSIC (U+F001)`.

⚠ **Non vérifié en image**, comme le bandeau de halt : la capture `--shot` du GUI ne
contient que le framebuffer ST, pas l'interface ImGui. Ce qui est prouvé tient au niveau
des polices et du chemin de sélection de glyphe d'ImGui, lu dans son code.

## A42 : un CPU halté le DIT enfin — et la réserve de No Cooper tombe (2026-08-30)

Deux manques, et c'était le même : NeoST ne journalisait pas l'ADRESSE d'une faute de
bus. Faute de quoi (1) le GUI ne pouvait rien montrer d'un CPU halté, et (2) la
comparaison à l'oracle sur No Cooper s'arrêtait au « même mécanisme », sans pouvoir dire
« même instruction ».

**Le cœur retient et nomme la faute.** `CpuState` garde désormais adresse, PC (`getPC0`),
sens et validité de la dernière faute de groupe 0 — l'équivalent des
`last_*_for_exception_3` d'Hatari (`newcpu.c:3086`) —, `Cpu68k::lastFault()` les expose,
et le message de halt les affiche. Journal complet de la CHAÎNE de fautes en opt-in
(`NEOST_FAULT_TRACE`, classé « trace » dans `tools/env_locks.json` — le palier `fast`
rougit sinon) : silencieux par
défaut, parce que la détection de machine du TOS fait fauter des dizaines d'accès par
boot — Hatari doit d'ailleurs les filtrer par une liste blanche d'adresses
(`M68000_IsVerboseBusError`, m68000.c:572-621), qu'on préfère ne pas avoir à maintenir.

**La réserve d'hier tombe, et elle tombe à l'instruction près.** Sur No Cooper en
Mega ST :

```
NeoST  : reading at address $00FF820F, PC=$000056
Hatari : Bus Error reading at address $ffff820f, PC=$58 addr_e3=58 op_e3=4228
```

Même adresse (NeoST la masque en 24 bits, Hatari montre le miroir 32 bits), même sens.
Le PC ne diffère que par la convention de prefetch : la mémoire en `$56` porte
`$4228 $FA0F` = `clr.b $FA0F(a0)` (dump `--dump-at`), donc NeoST nomme le DÉBUT de
l'instruction et Hatari son mot d'extension — son `op_e3=4228` le dit lui-même.

**Et la cause remonte au chipset.** `$FF820F` est l'une des deux adresses que le **Ricoh**
du ST simple laisse « void » et que l'**IMP** du Mega ST fait FAUTER (Hatari
`IoMem_FixVoidAccessForST`/`ForMegaST`, ioMem.c:150-195 ; NeoST `Bus.cpp:533-541`, déjà
porté). La démo lit un registre qui répond sur un ST et faute sur un Mega ST : le verdict
« FIDÈLE » n'est donc plus une observation, c'est une chaîne complète.

**Côté interface** (A42, soldé) : la fenêtre CPU affiche « CPU HALTED — double bus/address
error » avec l'adresse fautive et le vecteur, et un **bandeau permanent** au-dessus de
l'écran dit l'état, la faute et la seule sortie (reset) — en borne aussi, où un visiteur
devant un écran figé mérite de savoir que la machine est morte et non lente. Les
registres affichés sous le bandeau sont ceux du GEL, figés.

⚠ **Ce qui n'a PAS été vérifié en image** : le bandeau lui-même. Le pousser jusqu'au halt
demande d'écrire dans le `neost.cfg` de l'utilisateur (le GUI lit sa config à côté de
l'exécutable, pas dans le cwd) — on ne touche pas à un fichier d'état vivant pour faire
une capture. Ce qui est prouvé : l'état halté est atteint et correctement renseigné
(mesuré en headless), et les deux affichages sont gardés par ce même `cpu.halted()`.
Contrôlé au passage, puisque le doute existait : le harnais `--run-frames` du GUI ne
réécrit PAS `neost.cfg` (md5 identique avant/après), conformément à ce que promet A9a.

## No Cooper « plante » en Mega ST : halt CPU, et Hatari halte pareil (2026-08-30)

Rapport GUI : « No Cooper plante après la page 1, puis la page 2 avec la musique, puis
Return Return ». La méthode a payé dans l'ordre exact où elle est écrite — lire
`neost.cfg` AVANT de soupçonner une régression : `machine=megast`.

Ce n'est pas une image fausse, c'est un **halt** : dès que la démo prend la touche qui
fait avancer la partie, le 68000 part en **double faute de bus** (exception vecteur 2) et
la machine gèle — musique comprise. Le profil machine seul est en cause, pas la ROM :
matrice `{megast, st}` × `{tos104fr, etos192fr, tos102uk}`, halt sur les trois `megast`,
aucun sur les trois `st`. Sans appui touche, `megast` tient 9 000 trames.

**Oracle** : Hatari en `--machine megast`, même ROM, même disquette, espace injecté par
`--cmd-fifo` — `Bus Error reading at address $ffff820f, PC=$58` puis
`Detected double bus/address error => CPU halted!`. **FIDÈLE**, donc : No Cooper ne tourne
pas sur un Mega ST, chez l'oracle comme chez nous. ⚠ Ce qui est apparié : le MÉCANISME et
la dépendance à la configuration, PAS l'instruction fautive.

⚠ **Le piège qui a failli produire un faux verdict** : la démo n'accepte l'espace qu'à
partir de son écran « PRESS SPACE TO GO ON » (~VBL 2800 sous `tos104fr`). La première
injection, calée sur la trame 900 de l'étalon, tombait pendant le chargement — Hatari
restait sagement sur son titre et « ne plantait pas ». Conclure là aurait donné
« divergence NeoST » à l'envers. Recaler l'injection APRÈS l'écran d'attente, puis
conclure.

Vérifié au passage que le correctif A40 du même jour n'y est pour rien : le binaire
reconstruit depuis `4c38cc0` halte à l'identique (et le correctif n'écrit que dans le
tampon de pixels). La note du 2026-08-01 de `docs/TEST_SOFTWARE.md` — « No Cooper,
Cuddly Demos, Enchanted Land et Lethal Xcess "en panne" tournaient en `machine=megast` »
— passe donc de constat à **mécanisme prouvé et confronté à l'oracle**.

⚠ **Manque d'ergonomie repéré, NON corrigé** : le GUI ne dit RIEN quand le CPU halte. Le
drapeau vit dans `Cpu68k.cpp` et aucun code d'interface ne le lit — l'utilisateur voit un
gel, là où le headless écrit « 68000 halted: double bus/address error ». C'est ce qui
transforme un diagnostic d'une minute en « ça plante ».

## A40 est FERMÉ : les 4 px de Closure étaient à nous, les 144 px d'`overscan_top` sont à Hatari (2026-08-30)

Le couple de diagnostic annoncé la veille (« Closure décalée / Cuddly bit-exacte, même
machine, même ROM ») a été ouvert — et **il a d'abord démoli sa propre prémisse**. Le
masque de bordure PAR LIGNE des deux étalons, relevé à la trame de référence
(`NEOST_RENDER_TRACE`/`NEOST_RENDER_ALL` sur un `--load-state` d'une trame) :

| étalon | lignes de la trame comparée |
|---|---|
| `cuddly_demos` | **200 lignes `bm=000`** — aucune bordure retirée, écran 320×200 standard |
| `overscan_top` | 224 normales + **4 `bm=00a`** (LEFT_PLUS_2\|RIGHT_MINUS_2) + 1 `bm=002` |
| `closure` | **274 lignes `bm=200110`** = LEFT_OFF_MED \| RIGHT_OFF, `sh=0`, 458 px |

`cuddly_demos` **n'ouvre aucune bordure sur l'image mesurée** : elle ne calibrait donc
rien du chemin de retrait gauche, et « calibré à 0 px contre No Cooper et Cuddly »
était infondé une seconde fois, pour un autre étalon que la veille. Le vrai levier
n'était pas le couple, c'était le masque : Closure passe par
`BORDERMASK_LEFT_OFF_MED`, le « remove left + med stab » qu'Hatari nomme
explicitement d'après cette démo (`video.c:3974-3995`).

**La cause, par le calcul PUIS par la mesure.** Hatari ne rend pas ces lignes au
faisceau : il RECOPIE des octets dans un tampon de `SCREENBYTES_LINE` = 208 o
(24 + 160 + 24 = 416 px) en partant de `raster + 2 + VideoOffset` (`video.c:4014`),
PUIS décale tout le tampon de `STF_PixelScroll` (`video.c:4273`). Dans le repère du
buffer NeoST cela donne `s_H(x) = x + 4 + 2·VideoOffset − scrollFinal`, contre
`s_N(x) = x + 4 − shEff + 2·medSrcBytes` chez nous : avec la convention déjà posée
(`medSrcBytes = VideoOffset + 2`), les deux coïncident **si et seulement si
`shEff = 4 + scrollFinal`**. Le stab med vaut donc **−4**, pas −8 : le −8 recopiait le
`STF_PixelScroll` d'Hatari en oubliant que son ancrage de recopie est déjà 4 px à
droite du faisceau. Balayage de contrôle ±6 px × ±3 o autour de l'optimum : **aucun
autre couple ne descend sous 53 %**, l'optimum est isolé.

**Et une seconde maille**, qui restait après le décalage : 8 px par ligne (2 083 px).
Le décalage à gauche fait « entrer » par la droite des pixels sans source, qu'Hatari
laisse à l'index couleur 0 (`video.c:4295`, « entering pixels to the extreme right
should be set to color 0 »). En repère faisceau, cela revient à laisser **les
|scrollFinal| DERNIÈRES COLONNES du buffer** à l'index 0 (`blankTailFrom = W − 8`) —
règle exprimée en colonnes, donc valable que les bordures soient rendues ou non.

**Résultat mesuré, étalon `closure` contre l'oracle Hatari** : **64,08 % → 1,81 %
(shEff) → 0,02 %**, soit **27 px sur 114 816**, et **tous sur la ligne 0** — vérifié
sur trois trames voisines (27 / 43 / 27 px, toutes ligne 0 seule). **Tous les autres
étalons du palier `full` restent à 0 px** — aucune régression —, et la référence de
`closure` est reposée.

**Les 144 px d'`overscan_top` ne sont PAS le même bug — ni un bug de NeoST.** Trace
`--trace video_border_h` d'Hatari sur ce disque : il détecte `left+2 / right-2 60Hz
53<->373` sur ces lignes, **exactement le masque de NeoST**. L'écart est entièrement
dans la RECOPIE d'Hatari : ses 2 octets « left+2 » vont dans les 2 derniers octets de
la bordure gauche du tampon, le reste étant mis à 0 — or 2 octets en basse résolution
ne sont pas 4 pixels, c'est **un mot de plan sur 16 pixels**. Le groupe de 16 px
à cheval sur la limite sort donc avec des plans mixtes. Prédiction faite avant de
regarder : tête = plans 0-2 à zéro + plan 3 à $FFFF → **index 8**, queue (memset
`right-2`) = plans 0-2 à $FFFF + plan 3 à zéro → **index 7**. Palette relevée sur le
run (`--dump-at 380 FF8240 32`) : `palette[8] = $333`, `palette[7] = $555` — et
l'oracle montre bien 16 px de $333 en x=32..47 et 16 px de $555 en x=352..367. Le
compte tombe juste au pixel près : 4 lignes `bm=00a` × 32 px (tête + queue) + 1 ligne
`bm=002` × 16 px (tête seule, pas de `right-2`) = **144**. NeoST, lui, rend les
160 octets décalés de 4 px — ce que fait une ligne dont le DE part 4 cycles plus tôt.
`overscan_top` garde donc `ref_kind: snapshot` **pour de bon** : l'écart est expliqué
à l'index de palette près, il ne se refermera pas, et le figer sur l'oracle
installerait l'artefact d'Hatari comme référence.

⚠ **Ce qui n'a PAS été touché, faute d'exhibiteur mesuré.** La même algèbre dit les
cas de scroll « hardware » 13/9/5/1 décalés de 4 px, et le −4 du retrait gauche
standard décalé de 8. Balayage des masques sur les **10 500 trames** de Closure :
`sh` ne vaut jamais que 0 ou −4, et les masques `LEFT_OFF` n'y apparaissent que
combinés à `BLANK` (lignes rendues à l'index 0, donc aveugles au décalage). Aucun
étalon ne les exerce : on les laisse en l'état, avec l'algèbre écrite dans le code.

## Closure devient un étalon, et A40 change de taille (2026-08-30)

`closure` entre dans `tools/etalons.json` (Sync, écran 153 couleurs, ST 1 Mo,
`etos192fr`, `--frames 10500`). Motif : `docs/HATARI_DIVERGENCES.md` § V3 la donne
comme **seul exhibiteur connu** de l'attribution de ligne, le verrou
`NEOST_LINELEN_ATTR` que le TODO disait impromouvable faute d'étalon l'exerçant.
Déterminisme vérifié AVANT la pose (deux runs à 10500, captures md5-identiques).

**Elle a rapporté quelque chose dès le premier run — mais pas ce qu'on cherchait.**
L'oracle Hatari diverge de **64,15 %**. Trois mesures ont écarté les fausses pistes :
(1) les **palettes sont identiques** — les 153 couleurs de NeoST sont TOUTES chez
Hatari, les 4 exclusives de l'oracle étant sa LED disquette ; (2) un décalage
horizontal de **+4 px ST** ramène l'écart à **3,20 %**, et ±1 px autour le fait
remonter à ~29 % — le décalage vaut donc EXACTEMENT 4 ; (3) refait en **pleine
résolution** (832×552, dx=+8, mêmes 3,20 %) pour écarter tout artefact de
rééchantillonnage. C'est `glue::LEFT_OFF`, le `default: −4` de la table `shEff` —
la signature d'**A40**.

**Ce que ça change pour A40** : ce n'est pas une singularité d'`overscan_top`.
Closure n'a ni retrait de bordure haute ni ligne de transition, et l'écart y est
UNIFORME — aucune des 276 lignes n'est épargnée, là où `overscan_top` ne montrait que
5 lignes. ⚠ Il n'est pour autant PAS universel : **10 étalons restent à 0 px contre
l'oracle**, dont `cuddly_demos` et `nocooper`, deux démos qui ouvrent aussi les bordures
sur la même machine. Le décalage dépend donc de ce que Closure fait et que Cuddly ne
fait pas — et ce couple (même machine, même ROM, l'un décalé de 4 px, l'autre bit-exact
contre Hatari) est le meilleur levier de diagnostic qu'A40 ait jamais eu. Au passage,
le TODO affirmait ce chemin « calibré à 0 px contre No Cooper, **Closure** et Cuddly » :
c'était infondé pour Closure, qui n'étant pas un étalon n'avait jamais été comparée à
l'oracle. Une affirmation de calibration ne vaut que pour ce qui est MESURÉ.

La référence commise est donc une **self-capture** (`ref_kind: snapshot`), pas
l'oracle : y installer l'image d'Hatari aurait figé l'écart au lieu de le signaler.
L'étalon garde la non-régression, la mesure vit dans son `ref_note`, et il repassera
en `oracle` le jour où A40 sera compris.

⚠ **Et un résultat NÉGATIF qu'il serait coûteux de perdre : Closure n'exerce pas V3.**
C'était pourtant sa raison d'être — `HATARI_DIVERGENCES.md` § V3 la donnait comme
« seul exhibiteur connu » de l'attribution de ligne. Mesuré le jour même : le même run
avec `NEOST_LINELEN_ATTR=1` rend une image **bit-identique** (même md5, 0 px). L'écran
153 couleurs ne bascule donc pas la fréquence en cours de trame ; la phrase du § V3
datait du chantier CLOSURE (l'écran noir au boot), pas d'une mesure du verrou. Elle est
corrigée là-bas, et **V3 reste sans exhibiteur mesuré** — il faudra un autre écran de la
démo, ou l'étalon généré. L'étalon garde sa valeur : il a rapporté A40 à la place.

⚠ Deux pièges de méthode évités, tous deux déjà consignés dans ce projet. Le scan
oracle ne contenait que **4 images distinctes sur 801** — signature de l'« AVI figé »
qui avait produit deux faux verdicts en août. Vérification faite : l'AVI est bel et
bien VALIDE, l'écran « photo » est simplement statique pendant des centaines de trames.
Conclure « AVI figé » aurait été un faux verdict symétrique du premier. Et le coût :
cet étalon prend **~20 s**, ce qui en fait le 2ᵉ mur du palier pixel derrière
`nocooper_greetings` (~45 s) — mesuré et dit, comme A38 le demande.

## Le paquet se montre : trois démos embarquées, et le frontend web reprend la main (2026-08-30)

**Les paquets embarquent enfin de quoi se montrer.** `cuddly_demos.msa`,
`nocooper.msa` et `closure.msa` — les trois productions demoscene que la purge a
délibérément gardées — partent désormais dans les paquets bureau
(`stage_free_data.sh`) ET dans le bundle web, +1,9 Mo (bundle à 10,6 Mo, plafond CI
40 Mo). Trois pièges traités au passage : elles sont montées **à plat dans `/disks`**
et non sous `/disks/etalons/`, parce que le sélecteur du shell fait un
`FS.readdir('/disks')` NON RÉCURSIF — dans un sous-dossier elles auraient été
embarquées mais invisibles ; les **6 gardes** « rien d'autre que `diskA.st` » de
`release.yml` les autorisent NOMMÉMENT (jamais un glob : le dépôt contient encore des
images de test générées) ; et `THIRD-PARTY.txt` les DÉCLARE — auteurs, année, statut
d'œuvre librement diffusée, plus une procédure de retrait à la demande des ayants
droit. Rien de tout cela n'était en place : le paquet aurait distribué trois œuvres
sans les nommer.

⚠ **Closure re-vérifiée sous EmuTOS avant de l'embarquer** : son chantier la donne en
« ST + tos102uk + 1 Mo », et ce TOS est purgé. Contrôlée trame par trame sous
`etos192fr` : logo SYNC à 700, grand logo X-DISTING à 1400, 4 couleurs en 640×200 à
3000, 87 couleurs à 7200, **153 couleurs à 10500** — la « photo fée » de la carte du
chantier, au bon endroit. Elle se déroule intégralement.

**Le frontend web reprend la main.** Cinq points, dont deux étaient des bugs :

- 🐞 **Une manette USB TUAIT l'émulateur.** `readStickRaw` appelait
  `glfwGetJoystickHats` sans garde, or le port GLFW d'Emscripten la définit en
  `abort('glfwGetJoystickHats is not implemented')` — un abort du RUNTIME, pas un code
  d'erreur. Le navigateur n'expose une manette qu'après la première pression de
  bouton : le web tournait donc parfaitement jusqu'à ce qu'on TOUCHE une manette.
  Gardé `#ifndef __EMSCRIPTEN__`, et aucun hat n'est perdu — la Gamepad API n'en
  rapporte pas, elle donne le D-pad en boutons 12-15 du « standard mapping », déjà lus
  juste en dessous.
- 🐞 **Le bouton « Reset » ne faisait pas ce que son infobulle annonçait** : elle disait
  « Cold reset of the machine », il appelait `neost_reset` (à chaud, RAM conservée) —
  le TOS gardait son `memvalid` et sautait le boot complet. `Machine::hardReset()`
  existait et était utilisé par le GUI bureau et par Android ; **le web était le seul
  frontend à ne pas l'exposer**. Nouveau `neost_hard_reset()`. Le montage en A: passe
  aussi au boot à froid, comme le montage à chaud du bureau (`reqHardReset`) : une démo
  chargée par-dessus les restes d'une autre pouvait démarrer de travers.
- **Réglages joystick** : le port du joystick clavier était **codé en dur à 1** dans le
  JS alors que le cœur accepte 0, et `neost_set_joy_deadzone` était **exportée mais
  jamais appelée** — 0.30 était en pratique la seule zone morte possible sur le web.
  La page a maintenant son sélecteur de port et son curseur de zone morte, calqués sur
  la page Input du GUI bureau (même plage 0–0.95).
- **Zoom adaptatif ACTIF PAR DÉFAUT.** `g_fullscreen` portait DEUX rôles — le cadrage
  sur la zone active, et « qui possède la taille du canvas » (en plein écran, c'est
  Emscripten). Séparés : `g_autoZoom` (défaut ON, avec son bouton) fait le cadrage,
  `g_fullscreen` garde la question du canvas.
- **« Open a file… » retiré** : le glisser-déposer sur l'écran fait la même chose, et
  `mountLocalFile` reste le chemin commun.

## Deux rouges de CI : le bundle WASM rattrape la purge, un pin qui ne pouvait que casser (2026-08-30)

**Le bundle web embarquait encore les TOS Atari.** Premier run « Artefacts (release) »
mené à son terme après la purge : le job `wasm` meurt sur `file_packager: error:
roms/tos102uk.img does not exist`. Le pas 4 avait inversé le défaut dans
`stage_free_data.sh` et dans les 8 gardes de `release.yml`/`pi-borne.yml` — mais la
liste des `--preload-file` du bundle web vit dans le **CMakeLists**, pas dans le YAML,
et personne ne l'a suivie jusque-là. Elle applique désormais la même règle, sous le
même nom et la même polarité que les paquets bureau : `NEOST_PACKAGE_NO_ATARI_TOS`,
défaut ON, `=0` ré-embarque des copies LOCALES. Testé dans les deux sens ; le bundle
produit ne contient plus que les 4 EmuTOS + `drivesound` + `diskA.st` (8,6 Mo, plafond
CI 40 Mo), vérifié sur le manifeste d'`index.js` et pas seulement sur la taille.
Au passage, une donnée manquante se dit maintenant **au configure** en nommant le
fichier : laissée au `file_packager`, elle sortait au LIEN, noyée dans la ligne `em++`
complète — c'est ce qui rendait l'échec illisible.

**Un SHA256 épinglé contre un tag mouvant casse tout seul.** « Build bionic builder
image » échouait sur `computed checksum did NOT match` pour `linuxdeploy` **sans
qu'une ligne du dépôt ait changé** : le `Dockerfile.bionic` épinglait par SHA256 un
binaire téléchargé depuis le tag `continuous`, que l'amont a republié le 2026-08-01.
Le pin ne protégeait donc de rien — il ne faisait que transformer une mise à jour
amont silencieuse en panne. `linuxdeploy` passe sur le tag **immuable**
`1-alpha-20251107-1` (SHA recalculé). `appimagetool` reste sur `continuous` faute de
mieux, et c'est écrit dans le Dockerfile : AppImageKit est en fin de vie et a RENOMMÉ
les assets de ses releases numérotées en `obsolete-appimagetool-*` ; son `continuous`
ne bouge plus depuis le 2025-07-26 et son SHA a été re-vérifié inchangé.
⚠ `packaging/linux/make_appimage.sh` a le même défaut **en pire** (tag mouvant, aucune
somme de contrôle côté arm64) — cf. § Conformité annexe du `TODO.md`.

Ce qui n'a JAMAIS été touché : le job `linux-bionic` de `release.yml`, qui consomme
l'image déjà poussée, épinglée par digest — d'où un « Build bionic builder image »
rouge pendant que les AppImage sortaient normalement.

**Et un TROISIÈME canal distribuait du propriétaire : GitHub Pages.** Découvert en
vérifiant le site après coup, pas par une garde. `habib256.github.io/neost` servait le
bundle web, et ce bundle embarquait `tos102uk.img` + `tos162uk.img` depuis le
2026-08-03 (`fab274e`) — avant cela, en `build_type=legacy`, Pages publiait carrément
le dépôt ENTIER, ROM comprises. La purge de 08:54 ne l'a pas fermé toute seule : elle
a fait ÉCHOUER le job `wasm`, si bien que le site a continué de servir le dernier
bundle réussi, celui de 07:54, TOS dedans. C'est le déploiement de **10:03**, celui du
correctif ci-dessus, qui est le premier bundle Pages réellement libre — vérifié sur le
site lui-même (l'`index.js` en ligne ne précharge que les 4 EmuTOS + `drivesound` +
`diskA.st`, `index.data` à l'octet près celui du build local). Le § BLOQUANT du
`TODO.md`, qui ne recensait que les assets des releases 0.5.2 / 0.5.4, était donc
incomplet ce matin.

## La purge : l'historique public ne distribue plus rien de propriétaire (2026-08-30)

Le pas 3 du § BLOQUANT est exécuté — la **réécriture d'historique** (`git filter-repo`,
69 motifs) qui fait passer le pack de **165 à 12 Mio** (−93 %) et sort du dépôt ET de
tous ses commits : 38 TOS Atari, 68 jeux commerciaux majoritairement crackés,
5 cartouches Field Service, Cubase Lite, Spectrum 512, `dev/agt` et
`dev/reservoir-gods` (vendorisés sans licence), `gemdos/etalon` (binaires dérivés de
GODLIB). L'essai à blanc préalable sur clone jetable a rapporté plus que le plan : le
tableau du § BLOQUANT ne voyait que HEAD, et l'historique cachait **~60 Mio de plus**
du même genre — `wasm/index.data` (73 Mo dépaquetés : l'image Emscripten d'avant le
23/08 embarquait TOS + disquettes), les 35 jeux à leur emplacement d'avant le
déménagement vers `disks/st/`, l'ancien dossier `rom/`, `build/` commité par erreur en
juin, `disks/utils`, `disks/midi/MIDI_ST1`. Avec la seule liste du TODO, le pack ne
descendait qu'à 87 Mio.

Ce que la purge ne coûte PAS : les chemins purgés sont gitignorés et chaque machine
les garde localement — **prouvé sur le clone purgé** : sans les fichiers, palier
`fast` vert avec SKIP recensés ; fichiers restaurés (`tools/private_assets.sh
unpack`), palier `fast` entièrement vert **sans amputation**, séquenceur MIDI
compris, et git n'y voit rien (`check_doc_claims` compte via `git ls-files`).
`tools/setup_devkits.sh` re-clone GODLIB×4 + AGT aux pins de leurs notes de
vendorisation (reprises avant leur départ). Le fil-piège `check_doc_claims` a mordu
pendant l'essai exactement comme conçu (les compteurs du tableau § BLOQUANT) — les
six entrées partent avec leur tableau, remplacées par un garde **négatif** : le
« 12 Mio » du TODO est recompté comme 12 + le nombre de fichiers purgés encore
suivis, donc toute fuite d'un chemin purgé dans l'index refait mentir le chiffre.
CI : le job « démos réelles sous sanitizers » passe de `tos102uk` à `etos192fr`
(les trois démos bootent sous EmuTOS, vérifié). Décision assumée : les œuvres
demoscene (Cuddly, No Cooper, Closure, CURLY, le corpus MIDI CC BY-NC-SA) restent.

Hors dépôt : archives privées du mainteneur (miroir git complet d'avant purge +
tarball des fichiers de travail + la liste des 69 motifs), régénérables par
`tools/private_assets.sh pack`. Reste après la purge (→ TODO) : pas 4
(`NEOST_PACKAGE_NO_ATARI_TOS=1` par défaut), les **assets des releases 0.5.2/0.5.4**
(leurs paquets bureau contiennent `tos102uk.img` + `tos162uk.img` — vérifié en
ouvrant le zip Windows ; le web-wasm 0.5.4 est propre, EmuTOS seul), et A37
(signature), enfin sensée maintenant qu'un paquet peut être 100 % libre.

## Les trois « laissé tel quel » du bug hunt ne le sont plus (2026-08-30, même jour)

Le bug hunt ci-dessous s'était arrêté à quatre correctifs et avait consigné trois
trouvailles « telles quelles ». Décision revue le jour même : les trois sont traitées —
deux correctifs, et un silence levé.

**1. Le refCon CoreMIDI ne peut plus pointer sur un Device libéré.** Rien ne documente
que `MIDIPortDisconnectSource` attende la fin d'un callback EN VOL sur le thread du
MIDIServer, or le `srcConnRefCon` de chaque connexion pointe sur NOTRE `Device`. Le
callback ne déréférence plus qu'après avoir vérifié, sous un verrou dédié (`devMtx_`),
que ce Device appartient encore à `devices_` — et il GARDE le verrou pendant la
livraison du paquet ; `close()` prend le même verrou avant de libérer. Un callback
commencé se termine donc AVANT la libération, un callback tardif échoue au test
d'appartenance et repart sans toucher à rien. Corollaire d'ordre : le Device entre dans
la liste AVANT `MIDIPortConnectSource` (un premier paquet peut arriver dès la
connexion ; il aurait échoué au test et été perdu). Ordre des verrous documenté :
`devMtx_` puis `mtx_`, jamais l'inverse. Pas de test possible sans un MIDIServer réel —
correction par construction, invariant écrit à la déclaration du verrou.

**2. Le SysEx tronqué respecte enfin sa propre borne — et le mécanisme consigné la
veille était FAUX.** L'entrée du bug hunt disait « dépasse d'un octet le paquet CoreMIDI
de sortie » : recompté, c'est inexact — 4 097 octets TIENNENT dans le tampon CoreMIDI
(4 160 − ~14 d'en-tête). La vraie victime est l'**encodeur ALSA de sortie**,
dimensionné à 4 096 exactement (`snd_midi_event_new(4096)`) : le message d'un octet de
trop échouait à l'encodage et tombait en silence — sous Linux, pas sous macOS. Le
correctif pose l'invariant à la SOURCE : la troncature du Parser vaut pour le message
ENTIER, `$F0` et `$F7` compris (le contenu était borné AVANT l'ajout du `$F7` final).
Trois assertions au palier `fast` (309 → **312**) : jamais plus de `kMaxSysex`, le
tronqué reste un SysEx bien formé, un dump court passe intact — vérifiées par MUTATION
(la borne fautive réintroduite fait rougir la première).

**3. Le repli par nom cesse d'être silencieux quand l'identité diffère.** Le
comportement reste (choix assumé : un clavier remplacé par le même modèle doit marcher
sans toucher la config), mais quand l'identifiant unique de l'appareil ouvert diffère
de celui que la config désigne, l'ouverture le DIT désormais — entrée comme sortie :
`opened by NAME — its unique id differs (configured X, found Y): same-model
replacement?`. La config n'est PAS réécrite : réapprendre l'identifiant d'office
recréerait le bug des homonymes que le hunt venait de fermer.

`--tier full` vert, exit 0 ; extinction GUI propre vérifiée.

## Bug hunt sur les travaux du 27-30 août : quatre bugs, quatre correctifs, quatre tests (2026-08-30)

Chasse ciblée sur ce que les trois derniers jours ont produit. Le tri du périmètre :
les chantiers du 28 (Shifter, CpuState, Pacing, dispatch MMIO) sont gardés par les
étalons et leurs propres selftests ; A9 (le matin même) a été vérifié par construction.
Le moins couvert était la **pile MIDI hôte** du 29 — du code qui parle à du matériel
que la CI n'a pas — et les **points de suture** d'A9. C'est là que tout a été trouvé.
Quatre bugs, aucun ne pouvait être vu par un étalon : trois ne se manifestent qu'avec
des appareils MIDI branchés, le quatrième qu'à l'extinction du processus.

**1. La reconnexion à 1 Hz paniquait le studio tant qu'un appareil manquait.**
La garde de la boucle comparait le nombre d'appareils OUVERTS au nombre CONFIGURÉS —
or un appareil configuré durablement absent est un état NORMAL et revendiqué (« on
garde le nom, on re-tente, la page affiche (not connected) »). La garde était donc
vraie à chaque seconde, et une re-tentative commence par tout fermer :
`closeDestinations()` **panique** (All Sound Off + Reset Controllers + All Notes Off
sur 16 canaux) les appareils encore branchés, puis détruit et recrée les ports. Les
notes tenues du synthé restant tombaient **une fois par seconde** ; côté entrée, la
purge du tampon jetait les octets en attente au même rythme. La garde compare
désormais à ce qu'une re-tentative **ouvrirait** (`neost::midi::countMatchable`,
fonction pure) : un absent durable coûte zéro, un retour ou un débranchement
re-déclenche exactement une fois.

**2. Deux homonymes apprenaient le même identifiant — le bug dans le correctif de
l'avant-veille.** `midiLearnUids()` (2026-08-29) devait rendre sûre une config sans
identifiants ; pour DEUX claviers du même modèle — le cas d'usage même de la
fonctionnalité — les deux lignes apprenaient l'identifiant du PREMIER point ouvert
(les deux boucles s'arrêtaient au premier nom correspondant). Le repli par nom
masquait l'erreur tant que les deux claviers restaient branchés ; on débranchait le
premier, et le masque de canaux de la seconde ligne pilotait le mauvais appareil.
La logique est extraite en fonction pure (`neost::midi::learnUids`) avec la règle
« jamais deux fois le même identifiant » ; une ligne dont l'homonyme ouvert est déjà
réclamé reste VIDE — ne rien apprendre vaut mieux qu'apprendre faux.

**3. Un save-state d'avant le MIDI tuait l'entrée MIDI au chargement.** L'horloge de
réception (`Scheduler::MIDI_RX`, l'ACIA tire un octet toutes les 2 560 cycles) est
une échéance du Scheduler, et le Scheduler restaure SES échéances — celles de l'état
sauvé. Un état sauvé sans appareil MIDI IN, rechargé (F7) pendant qu'un clavier est
branché : MIDI_RX restauré éteint, la source hôte toujours là, plus rien ne tire —
**entrée morte en silence**, et la reconnexion à 1 Hz ne la ranime pas (l'appareil
est toujours « ouvert » côté hôte). `MidiAcia::serialize` réarme au chargement si une
source existe et que l'échéance ne s'est pas restaurée ; restaurée, elle garde sa phase.

**4. A9 avait inversé l'ordre de destruction du thread audio.** Dans l'ancien
`main()`, `Audio` était déclaré APRÈS `DriveSound` et `Mt32Synth`, donc détruit
AVANT eux — son thread, qui les mixe par pointeur brut et lit `machine.psg/dmasnd`,
mourait avant ses sources. La `struct App` du matin les avait rangés par thème :
`audio` en deuxième position, donc détruit APRÈS `drive`, `mt32` et presque tout —
fenêtre d'usage-après-destruction à chaque extinction. L'ordre des membres est
rétabli et documenté comme un CONTRAT, pas une présentation.

**Vérification** : chaque correctif de logique porte son test dans
`tests/selftest_logic.cpp` (301 → **309 assertions**, palier `fast`) — apprentissage
des homonymes (3 scénarios : les deux branchés, uid déjà réservé, un seul présent),
garde de reconnexion (absent durable / retour), et le save-state croisé sur le
harnais `Rig` complet (MidiInHost + MidiAcia + Scheduler, sérialisé dans l'ordre de
`Machine`). Les trois sont vérifiés par MUTATION — réintroduire chaque bug fait
rougir son test, et le sien seulement. L'ordre de destruction n'a pas de test (il
faudrait instrumenter des destructeurs) : il a un commentaire-contrat et un run
d'extinction propre. `--tier full` vert, exit 0.

**Trouvé et laissé tel quel, consigné ici pour ne pas le re-trouver :**
- `MIDIPortDisconnectSource` ne garantit pas qu'un callback CoreMIDI en vol soit
  terminé quand `close()` libère les `Device*` passés en refCon — fenêtre théorique
  de quelques microsecondes à la fermeture, pattern standard des clients CoreMIDI,
  aucun crash observé. À revoir si un crash à la fermeture apparaît un jour.
- L'appariement retombe sur le NOM quand l'identifiant voulu est absent, même si
  l'homonyme présent porte un identifiant DIFFÉRENT. C'est un choix, pas un oubli :
  un clavier remplacé par le même modèle doit continuer de marcher sans toucher la
  config. Le cas limite (deux homonymes, un seul branché, le mauvais) est déjà au
  TODO.
- Un SysEx tronqué à la borne (4 096 octets + $F7 = 4 097) dépasse d'un octet le
  paquet CoreMIDI de sortie et tombe en silence — atteignable uniquement par un dump
  déjà tronqué, donc déjà corrompu.

## A9 — `main.cpp` passe de 5 100 lignes à 28 (2026-08-30)

Le fichier le plus gros du dépôt était aussi le seul où rien ne pouvait sortir. Il
portait **84 variables `g_*`** à liaison interne et un `main()` de **2 505 lignes**, dont
une boucle de 1 600. Chacun des 84 globaux se justifiait pris isolément — un callback
GLFW n'a pas de paramètre où passer un contexte, une requête posée par un menu se
consomme en fin de trame — mais leur SOMME verrouillait le fichier : aucune fonction ne
pouvait déménager sans emporter la moitié du tas avec elle, donc toute nouvelle page
d'interface atterrissait là. Mesure du coût de l'attente : **+286 lignes en deux jours**
(4 814 le 27, 5 013 le 29, 5 100 le 30), l'essentiel étant la page MIDI.

**L'état a un propriétaire.** `src/gui/App.hpp` — une `struct App` qui contient les 84
ex-globaux (mêmes valeurs initiales, mêmes commentaires, regroupés par thème), puis la
SESSION que `main()` tenait en variables locales : `Machine`, `Audio`, `DriveSound`,
`MidiOutHost`/`MidiInHost`/`Mt32Synth`, les deux backends réseau, le modem, l'écran GL,
les chemins de données et la config de travail. Possédés par `unique_ptr` sur types
incomplets : un fichier d'interface inclut `App.hpp` sans traîner tout le cœur derrière.
`app()` rend l'instance unique — et c'est réservé aux **callbacks GLFW et aux
gestionnaires de réglages ImGui**, dont la signature est imposée ; tout le reste reçoit
`App&` en paramètre.

**Les treize lambdas de `main()` sont devenues des méthodes** : `applyConfig`,
`midiOutApply`, `midiInApply`, `midiLearnUids`, `usatanApply`, `slirpApply`,
`etherApply`, `netUsbeeApply`, `modemApply`, `neBackend`, `resolvePath`,
`loadDongleTable`, `switchKioskMode`. Elles capturaient `[&]` la moitié de `main()` ;
elles agissent maintenant sur une session nommée.

**Onze modules dans `src/gui/`**, chacun prenant `App&` : `ConfigWindow` (la fenêtre de
14 pages, 810 l.), `KioskMenu` (le menu borne, 421 l.), `DebugWindows` (hexa, CPU,
joystick, débogueur, 344 l.), `StScreenView` (`GlScreen` + passe CRT + les deux
cadrages, 197 l.), `InputCallbacks`, `DockLayout`, `CrtUi`, `JoyMap`, `GlHeaders`,
`AppInit` (l'avant-première-trame, 435 l. + un `parseCommandLine` séparé de 105 l.),
`AppLoop` (la boucle + l'arrêt). La discipline de requêtes de `MediaPages` est
généralisée : **une page ne fait rien**, elle lit un état et pose une requête que la
boucle consomme à une frontière de trame — c'est précisément ce qui permet à 810 lignes
de fenêtre de vivre ailleurs que dans la boucle qui les exécute.

`main()` tient en **10 lignes** : `appInit` → `appLoop` → `appShutdown`.

**Ce qui N'A PAS été fait, et pourquoi.** `appLoop` fait toujours **1 758 lignes d'un
seul tenant**. Elle a été DÉPLACÉE, pas découpée. Deux raisons, l'une de méthode et
l'autre technique : le garde-fou du plan interdit de combiner deux refontes (« ne pas
refondre la boucle en même temps qu'autre chose ») ; et la boucle a ses propres verrous
— une vingtaine de variables de trame partagées entre les phases (`fbw/fbh`,
`cTop/cH/cW`, `menuH`, `reqMount*`, `cfgUi`…) et un corps qui traverse des blocs
`#if defined(NEOST_WITH_IMGUI)` de plusieurs centaines de lignes, `#else` compris. Le
prochain pas est écrit au TODO : nommer ces variables dans une `struct Frame` — le même
geste qu'`App`, à l'échelle du tour — PUIS couper aux frontières déjà commentées.

**Ce qui a rendu le chantier sûr sans filet de test neuf : aucun corps n'a été
réécrit.** Deux conventions rendent chaque déplacement textuellement nul :
1. la fonction extraite **s'appelle son paramètre `A`**, comme s'appelait la référence
   au niveau fichier ;
2. elle **ouvre sur des alias** — `Machine& machine = *A.machine;`, `Config& cfg =
   A.cfg;` — si bien que le corps déplacé est identique au caractère près.
Le compilateur a donc attrapé ce qu'un test n'aurait pas vu (une lambda sans capture qui
lisait un global, un `const` de signature, une inclusion manquante), et les paliers ont
gardé le reste : **`--tier full` est vert, doc-claims compris** — tous les étalons pixel,
le diagnostic MegaSTE 12/12, le boot GUI, à l'octet près.

Deux effets de bord réparés au passage :
- **les modules extraits gardent la sévérité de `main.cpp`.** Sans une ligne ajoutée à
  `set_source_files_properties`, sortir du code de `main.cpp` aurait silencieusement
  désarmé `-Wall -Wextra -Wpedantic` sur les 2 400 lignes déplacées. Vérifié : zéro
  avertissement, strict armé.
- **l'inclusion GL a un seul endroit** (`gui/GlHeaders.hpp`) : la danse
  macOS/`glext.h`-hors-macOS était recopiée, elle l'aurait été une fois de plus.

Garde-fou déplacé : `tools/check_doc_claims.py` ne surveille plus la taille de
`main.cpp` (28 lignes, plus rien à surveiller) mais celle d'`AppLoop.cpp` — le RESTE.
Fil-piège vérifié en le déclenchant.

Références de fichier corrigées dans la foulée : `DEV.md` (arborescence `src/`,
invariants du mode borne), `docs/HATARI_MAPPING.md` (`main.cpp:531-547` → `keymap` vit
dans `gui/InputCallbacks.cpp` + `gui/StKeys` ; `main.cpp:1063` → `core/Pacing.hpp:27`).

### Et une affirmation fausse trouvée en corrigeant ces renvois

`core/Pacing.hpp` écrivait : « C'est le SEUL littéral 8021248 de l'arbre — tout le reste
pointe ici. » **C'était faux**, et depuis assez longtemps pour que personne ne le
recompte : `io/Mfp.cpp:119` calculait la durée d'un octet série sur un
`int64_t(8021248)` recopié, et `headless/main_headless.cpp` écrivait `cpu_hz=8021248`
**en dur dans l'en-tête du dump MIDI** — le fichier même dont `tools/midi_compare.py`
se sert pour convertir des cycles en secondes. Les deux pointent maintenant sur
`neost::pacing::kCpuHzInt` (substitution à valeur ET type identiques : `int64_t`,
8021248 — l'en-tête du dump ressort octet pour octet).

Et `midi_compare.py` **lit désormais `cpu_hz=` dans l'en-tête** au lieu de porter sa
propre copie de la constante : le producteur date ses octets en cycles, c'est donc son
horloge qui doit convertir. Vérifié sur trois dumps forgés — en-tête présent (1,0 s au
cycle 8021248), en-tête absent (repli sur la constante, même résultat), en-tête
annonçant la moitié de l'horloge (le temps double, l'outil SUIT le producteur). Sans
ça, changer `kCpuHzInt` d'un côté décalait silencieusement toutes les mesures de tempo
de l'autre — l'outil aurait mesuré une dérive qui n'existait pas.

Le commentaire de `Pacing.hpp` ne se contente plus d'affirmer : il énonce la règle,
**dit qu'elle a déjà cédé une fois**, et nomme la seule exception assumée (le script
Python, qui ne peut pas inclure un `.hpp`).

### Et les trois avertissements que personne ne voyait plus

En recompilant TOUT (`touch` sur chaque `.cpp`, pas seulement les cibles reconstruites
au fil du chantier), il restait **trois avertissements permanents**, tous de la même
famille et tous nés du travail sur les identifiants MIDI du 2026-08-29 :
`missing field 'uid' initializer` — `gui/AppConfig.cpp` ×2 et `headless/main_headless.cpp`.
Anodins pris un par un ; ensemble, c'est ce qui apprend à ne plus lire les
avertissements, et `-Wall -Wextra -Wpedantic` cesse alors d'être un garde-fou. **Zéro
avertissement sur une reconstruction complète, toutes cibles.**

Le correctif ne se contente pas de faire taire : les trois sites construisent
maintenant l'entrée champ par champ, avec la raison écrite — `uid` vide n'est pas un
oubli, c'est l'état exact d'un format qui est ANTÉRIEUR aux identifiants (et que
`App::midiLearnUids()` renseignera à la première ouverture réussie). Bénéfice de
forme : un champ ajouté demain gardera son défaut au lieu d'être recopié à la main.

**Et ce chemin-là n'était couvert nulle part.** Le format hérité (`midi_out_device=`,
`midi_in_device=`, clés répétables) n'existe que pour qu'un `neost.cfg` d'avant ne perde
pas son studio en silence — son seul symptôme de panne serait une liste d'appareils vide
au démarrage suivant, sans message. Toucher à un tel chemin sans le border n'était pas
tenable : `tests/selftest_logic.cpp` gagne **4 assertions** (nom relu des deux côtés,
masque de canaux `1,2,10` → `$0203`, canal d'entrée, et l'invariant « uid vide »),
palier `fast`. 297 → **301 assertions**. Vérifiées par MUTATION : un `substr(16)` changé
en `substr(17)` fait rougir la première — le test mord.

La ligne d'inventaire correspondante de `docs/HATARI_MAPPING.md` a été **recomptée** :
son verdict « 8021248 en dur à 5-6 endroits, non centralisé » était périmé depuis A28,
et ses cinq `fichier:ligne` désignaient tous du code sans rapport (`Audio.cpp:74`,
`DmaSound.cpp:27`, `Rtc.hpp:52`, `Mfp.cpp:226` — non revérifiés depuis). Ce qui reste
vrai de cette divergence, et seul : **une seule fréquence pour toutes les machines**,
pas de variantes NTSC/MegaSTE. Leçon, la même qu'A38 : un chiffre posé dans un document
et jamais recompté finit par mentir, et un `fichier:ligne` non revérifié ment plus vite
encore que le chiffre.

## MIDI — deux claviers du même modèle cessent d'être le même clavier (2026-08-29)

Limite inscrite au TODO la veille au soir, levée. La config désignait les appareils par
leur nom d'affichage ; deux machines du MÊME MODÈLE branchées ensemble — deux claviers
identiques, le cas d'un studio — portent exactement le même nom. On ouvrait donc deux
fois le premier et le second restait muet, sans que rien ne le dise.

L'index n'était pas la solution : il se renumérote dès qu'on débranche un voisin, et une
config mémorisée en index se met à piloter la mauvaise machine — c'est le piège inverse,
et c'est pour l'éviter qu'on était parti du nom.

**La réponse : (nom, identifiant unique).** `kMIDIPropertyUniqueID` sous CoreMIDI, stable
d'un branchement à l'autre ; ALSA n'a pas d'équivalent (client:port change à chaque fois)
et laisse l'identifiant vide. L'appariement (`src/audio/MidiEndpoint.hpp`) fait deux
passes — identifiant d'abord, nom ensuite — et n'attribue **jamais deux fois le même
point de terminaison**. C'est cette dernière règle qui fait tenir le cas ALSA : deux
homonymes branchés ensemble reçoivent chacun le sien. L'ordre des passes compte : sans
lui, une entrée désignée par son nom raflerait le point qu'une autre réclamait par son
identifiant.

**Apprentissage.** Une config qui ne connaît qu'un nom ne deviendrait jamais sûre toute
seule : l'identifiant du point réellement ouvert y est noté à la première ouverture
(trace `learned unique id …`), et persisté. Les configs existantes se réparent donc
d'elles-mêmes au premier lancement.

**Interface.** Étiquettes suffixées « #1 / #2 » sur les seuls homonymes — sans quoi deux
lignes seraient rigoureusement identiques à l'écran. Le suffixe n'apparaît jamais sur un
nom unique.

L'appariement est une fonction PURE, et c'est délibéré : le développeur n'a qu'un seul
appareil branché, le cas ne pouvait donc être éprouvé QUE hors matériel. `neost-selftest`
couvre les deux entrées homonymes qui doivent tomber sur deux points distincts, la
priorité de l'identifiant sur le nom, la survie à une renumérotation, l'absent qui ne
vole rien, et les étiquettes. Deux mutations vérifiées : supprimer la non-réattribution,
et ignorer l'identifiant. 297 assertions.

⚠ Reste hors de portée : deux homonymes dont un SEUL est branché, sous ALSA — rien ne
permet alors de savoir lequel. Inscrit au TODO.

## Interface — « Memory (hex) » et « CPU 68000 » se ferment enfin (2026-08-29)

Rapporté par l'utilisateur. Ces deux fenêtres d'inspection appelaient `ImGui::Begin`
SANS son paramètre `p_open` : ImGui ne dessine alors aucune croix, et le seul moyen de
les faire disparaître était le menu Windows — qu'il faut savoir chercher. Elles étaient
les DEUX SEULES du projet dans ce cas (Joystick, CRT Effects, Debugger, Floppies,
Configuration et Keyboard passent toutes leur drapeau), donc une incohérence pure, pas
un choix.

L'état était déjà persisté (`showHex=` / `showCpu=` dans `neost.cfg`, vérifié : la valeur
fait l'aller-retour config → global → config) : la croix se comporte exactement comme
l'entrée de menu, fenêtre fermée = fenêtre encore fermée au lancement suivant.

Restent volontairement non fermables : l'écran ST (fenêtre de base) et les incrustations
du mode borne.

## MIDI — le studio en double : une clé répétable n'est pas une clé (2026-08-29)

Bug rapporté : « Circuit Tracks est en double dans la fenêtre MIDI, ce qui crée un bug ».
Les deux moitiés étaient vraies et distinctes.

**La cause.** Les listes d'appareils utilisaient des clés RÉPÉTABLES (`midi_out_device=`
une fois par appareil, `midi_out_channels=` s'appliquant à la précédente). Or
`parseConfigLine` est partagé avec les **profils nommés**, et un profil s'applique
PAR-DESSUS la config courante (`Config p = cfg;` puis application des lignes). Là où
toutes les autres clés remplacent, un `push_back` AJOUTE : charger un profil dupliquait
chaque appareil. Le format était en désaccord avec la sémantique du reste du fichier, et
c'est le partage avec les profils — que je n'avais pas vu — qui a transformé ce désaccord
en bug.

**Le symptôme.** Deux lignes de même nom partageaient le même `ImGui::PushID(name)` :
leurs cases se pilotaient l'une l'autre. D'où « ça crée un bug » et pas seulement « c'est
affiché deux fois ».

**Correction.** Une clé, une ligne, une affectation — comme tout le reste du format :
`midi_out_devices=nom|1-4,10;autre|3`, enregistrements séparés par `;`, champs par `|`,
ces caractères échappés par `\` dans les noms. L'objection qui avait fait écarter un
séparateur au départ (« un nom d'appareil contient n'importe quoi ») est levée par
l'échappement, pas contournée par la répétition. Les listes sont écrites **même vides**,
sans quoi un profil ne pourrait pas effacer le studio. L'ancien format reste LU pour
qu'un `neost.cfg` existant ne perde pas son studio en silence ; la première sauvegarde le
convertit.

Défense en profondeur : l'identifiant ImGui d'une ligne est désormais son INDEX. Deux
appareils du même MODÈLE branchés ensemble portent le même nom d'affichage et
produiraient la même collision — cas réel, inscrit au TODO (il demande un identifiant
unique mémorisé à côté du nom).

`neost-selftest` : aller-retour d'écriture/relecture avec un nom contenant les trois
caractères de l'encodage, et surtout le SCÉNARIO DU BUG — rejouer les mêmes lignes
par-dessus une config déjà remplie, ce que fait `loadProfileInto`, doit REMPLACER.
Mutation vérifiée : rétablir la sémantique d'ajout fait tomber trois assertions. 287 au
total.

## MIDI — profil Circuit Tracks et avance de sortie réglable (2026-08-29)

Deux points de la section « Station MIDI » du TODO.

**Profils d'appareil** (`src/audio/MidiDeviceProfiles.hpp`). Cocher seize cases pour une
machine dont le plan de canaux est public est du travail perdu. Première entrée, le
**Novation Circuit Tracks**, d'après son *Programmer's Reference Guide* v3 : Synth 1
canal 1, Synth 2 canal 2, pistes MIDI 1-2 canaux 3-4, **Drums 1-4 tous sur le canal 10**
— ils se distinguent par la NOTE (60, 62, 64, 65), pas par le canal — et canal 16 réservé
au Project Control. Le bouton pose le masque `$020F`, l'infobulle donne le plan complet,
qui est justement ce qui manque au moment de séquencer les percussions et non au moment
de câbler. ⚠ Ce sont des défauts d'usine, réassignables en Setup View : la table n'accepte
qu'une source constructeur **citée**. Un plan deviné enverrait chercher une panne qui
n'existe pas.

**Avance de livraison réglable** (`midi_lead_ms=`, curseur 0-100 ms). Elle était figée à
30 ms — la moitié de la latence de jeu, et un arbitrage qui appartient à l'utilisateur :
plus courte, le clavier répond plus direct ; plus longue, elle absorbe un à-coup de la
boucle GUI. Vérifié : **190 ms d'écart de livraison mesurés pour 200 ms commandés**.

Résultat NÉGATIF, consigné parce qu'il contredit l'intuition qui a motivé le chantier :
à 0 ms d'avance, **aucun octet n'est en retard** sur un run sain. L'émulation d'une trame
prend moins de temps réel qu'une trame, donc l'octet daté au milieu de la trame est
encore dans le futur au moment d'être programmé. L'avance ne protège pas du cas courant
mais du RATTRAPAGE, quand la boucle décroche et enchaîne jusqu'à 6 trames. D'où le témoin
`lateBytes` (compté quand l'échéance est déjà passée) exposé dans la page MIDI et dans le
bilan `--run-frames` : on baisse le réglage jusqu'à ce qu'il bouge, au lieu de deviner.

Deux instruments se sont révélés inaptes en route, ce qui vaut d'être noté : le sink
horodaté est noyé dans la gigue de démarrage des processus (663 ms d'écart relevé pour
200 ms attendus, sur un tirage), et `NEOST_MIDIOUT_TRACE` pose son `t0` au PREMIER octet
livré — un décalage uniforme s'y annule par construction. Seul un protocole à démarrage
contrôlé, comparant deux runs, a donné les 190 ms.

Corrigé au passage dans `docs/EXTENSIONS.md` : la phrase « sous Linux la destination est
un abonnement » était devenue fausse au chantier précédent (les destinations sont
adressées explicitement depuis l'aiguillage par canal, un abonné recevant tout).

## MIDI — un studio entier : fusion en entrée, aiguillage par canal en sortie (2026-08-29)

NeoST ne tenait qu'UN appareil de chaque côté. Un studio en a plusieurs — une groovebox
et deux claviers d'un côté, un piano logiciel et un expandeur de l'autre.

**Sortie : un AIGUILLAGE, pas un Thru box.** Chaque destination porte le masque des
canaux qu'elle reçoit (`midi_out_device=` + `midi_out_channels=`, clés répétables) :
« instrument 1 de Cubase vers le piano logiciel, instrument 2 vers la groovebox » se
règle chez NeoST, sans toucher au réglage des appareils. Un même canal peut partir vers
plusieurs destinations (superposition). Les messages **système** (horloge, start/stop,
SysEx) n'ont pas de canal et vont à **toutes** : les filtrer désynchroniserait le studio.
Sous ALSA, les destinations sont adressées explicitement (`snd_seq_ev_set_dest`) et non
abonnées — un abonné recevrait tout, ce qui interdirait le filtrage.

**Entrée : un boîtier de FUSION.** Le ST n'a qu'une prise MIDI IN. Un tel boîtier ne
mélange pas des octets, il entrelace des MESSAGES : deux claviers joués ensemble émettent
`90 3C 40` et `90 40 40` au même instant, et entrelacés octet par octet ils donneraient
`90 90 3C 40 40 40` — du charabia. D'où un décodeur PAR SOURCE. Le statut n'est ré-émis
dans le flux fusionné que s'il a CHANGÉ : une source seule garde son running status, deux
sources qui alternent le voient réinséré.

**Canalisation — sans elle, pas d'enregistrement multipiste.** Deux claviers émettent tous
deux sur le canal 1 par défaut : le séquenceur ne peut pas les séparer et tout finit sur
la même piste. `midi_in_channel=N` réécrit le quartet de canal des messages de voie (pas
des messages système, qui n'en ont pas). Ce que le séquenceur ST en fait le regarde — les
Cubase complets et Notator enregistrent plusieurs canaux sur plusieurs pistes, Lite non.

`MidiMessageParser.hpp` : le décodeur octets→messages, jusque-là privé de MidiOutHost,
devient partagé — la fusion en avait besoin, et deux copies auraient divergé. Extraction
vérifiée SANS régression par l'étalon Cubase (200 notes, pente 1,00097, gigue σ 0,45 ms,
identique).

GUI : matrice appareils × 16 canaux en sortie (un clic par affectation, `all`/`none` par
ligne), liste avec canal forcé en entrée. Headless : `--midi-in-device` devient RÉPÉTABLE
(fusion) et `--midi-in-channel N` s'applique à l'appareil précédent — un séparateur dans
la valeur aurait buté sur les noms ALSA, qui contiennent déjà « : ».

Vérifié bout en bout (macOS, deux destinations virtuelles) : la panique de fermeture
diffuse des CC sur les 16 canaux, et chaque destination n'a reçu QUE les siens — `B0 78
00…` pour celle du canal 1, `B1 78 00…` pour celle du canal 2, 9 octets chacune sur 48
messages — tandis que le SysEx de démarrage de MROS est arrivé aux DEUX. `neost-selftest`
couvre la fusion (messages intacts et ordonnés quand deux sources s'entrelacent), la
canalisation (deux sources → deux canaux distincts) et le temps réel (l'horloge $F8
traverse sans casser le running status) ; mutation vérifiée : un décodeur unique partagé
par les sources fait tomber le test de fusion.

## MIDI IN — l'ACIA tire à 31 250 bauds au lieu d'une rafale par trame (2026-08-29)

Défaut de la livraison du jour même, trouvé en mesurant plutôt qu'en supposant. L'entrée
hôte poussait ses octets dans l'ACIA **une fois par trame**, et le 6850 n'en accepte que
2 : plafond de **2 octets/trame**, mesuré 1,76 sous flux saturé (10 564 octets en 6 000
trames) — soit ~143 o/s en mono, ~100 o/s en PAL, contre **3 125 o/s** sur un vrai câble
MIDI, 4,5 %. Un accord de dix notes mettait 0,2 s à entrer ; un balayage de molette de
hauteur (~300 o/s) creusait un retard qui grandissait.

C'est désormais l'**ACIA qui tire** : `MidiAcia::setRxSource` + échéance
`Scheduler::MIDI_RX`, un octet toutes les 2 560 cycles (10 bits à 31 250 bauds). Le
pendant exact de `MIDI_TX` en émission, et le même patron qu'`IKBD_RX` pour l'ACIA
clavier. Conséquence de fidélité : le débordement redevient celui du **matériel** — si
le ST ne lit pas assez vite, c'est le 6850 qui perd l'octet **neuf** — au lieu d'être
masqué par une rétention côté hôte.

**Mesuré en temps réel (GUI, mono 71 Hz, source hôte à 3 000 o/s) : 76 800 octets en
1 900 trames = 40,4 o/trame, ~2 885 o/s, 92 % d'un câble.** Facteur 20, et hors
d'atteinte de l'ancien plafond. ⚠ La mesure n'est possible **que** dans le GUI : le
headless émule ~19 fois plus vite que le temps réel, donc une source MIDI réelle y reste
toujours le facteur limitant — le bilan `MIDI IN: N bytes` y est ajouté aussi, mais il
mesure l'hôte, pas la puce.

`neost-selftest` éprouve le chemin complet (MidiInHost + MidiAcia + Scheduler) sans le
moindre appareil : cadence bornée des deux côtés (ni plus vite ni plus lentement que le
câble), 200 octets en ~200 périodes série, overrun matériel, tampon hôte saturé. Un
piège rencontré et consigné dans le test : une source ne tire qu'**une fois par appel à
`runTo`** (masque `fired` du Scheduler, modèle Hatari) — un test qui avance d'un gros
bloc ne mesure que lui-même.

**Save-state v18** : `SRC_COUNT` passe de 20 à 21, le tableau `due_` sérialisé change de
taille. Les états v17 sont refusés.

## MIDI — NeoST choisit son appareil, dans les deux sens (2026-08-29)

Le MIDI OUT de NeoST ne savait sortir que vers un **port virtuel** (source CoreMIDI /
port ALSA « NeoST MIDI OUT »), et le MIDI IN n'avait aucune entrée hôte du tout. Or une
source virtuelle est **passive** : un FluidSynth s'y abonne, un expandeur ou une
groovebox ne s'abonne à rien. Piloter du vrai matériel demandait donc un patchbay tiers
entre les deux — constaté sur un Novation Circuit Tracks, qui n'entendait NeoST qu'à
travers un pont écrit pour l'occasion.

- **Destination matérielle** (`midi_out_device=`, GUI Configuration → MIDI) : le MIDI OUT
  du ST entre directement dans l'appareil. `MidiOutHost::destinations()` énumère,
  `openDestination()` ouvre par NOM.
- **Source matérielle** (`midi_in_device=`, même page) : un clavier maître ou un
  séquenceur entre dans le MIDI IN du ST. Classe neuve `MidiInHost`, câblée sur
  `MidiAcia::receiveExternal` — le chemin que l'anneau MIDI réseau utilisait déjà.
- Headless : `--midi-list` (énumère) et `--midi-in-device NAME`. Pas de
  `--midi-out-device` : `--midi-dump` capture déjà la sortie sans dépendre du matériel.

Quatre décisions, chacune contre un piège concret : désignation **par nom** (un index se
serait mis à pointer le mauvais appareil au débranchement suivant) ; un appareil absent
**n'efface pas** le réglage et la boucle re-tente à 1 Hz (branchement à chaud) ; panique
CC 120/121/123 **avant** de fermer une destination (un synthé ne relâche jamais une note
tout seul) ; **tampon de gigue** en entrée qui ne livre que ce que `rxCanAccept()`
autorise, en perdant les octets NEUFS en saturation comme un vrai 6850 en overrun.

Vérifié (macOS, Circuit Tracks + appareils virtuels de test) : 255 octets entrés dans
l'ACIA depuis une source hôte, 0 perdu — contre 2 octets pour un appareil qu'on ne
touche pas ; SysEx de démarrage de MROS reçu par une destination matérielle **port
virtuel coupé**, donc portée par la destination seule ; panique observée à la fermeture.
`neost-selftest` couvre le tampon de gigue sans aucun appareil branché (3 propriétés,
2 mutations vérifiées : jeter l'ancien, ignorer le refus du 6850). ⚠ Le backend **ALSA**
est écrit mais **n'a pas été exécuté** — aucune machine Linux dans la boucle.

## A11 — les deux écarts oracle « inexpliqués » sont tranchés : un n'existait pas (2026-08-29)

Deux étalons dormaient en `ref_kind: snapshot` depuis le 2026-08-19 avec un résidu oracle
mesuré et jamais instruit — `overscan_top` 194 px, `trace_odd` 22 px. La note du corpus les
rangeait dans la « même famille » (premières lignes de trame). Elle avait tort sur les deux.

**`trace_odd` : 22 px qui n'étaient pas du rendu.** Hatari incruste une LED disquette dans
ses captures ; `compare_screenshot.py` la masque depuis toujours, sur `(403, 3, 10, 5)` — sa
taille À L'ŒIL. Mais l'oracle capture en 2× puis sous-échantillonne : il reste un liseré d'un
pixel tout autour. Sur fond noir, du noir mêlé de noir ne se voit pas ; sur le fond VERT de
cet étalon, si. Masque corrigé en `(402, 2, 12, 6)` → **0 px**, et l'étalon est promu
`ref_kind: oracle` (10 des 16 étalons machine sont maintenant adossés à Hatari, 9 avant).

Ce qui a permis de trancher SANS dépendre du masque, et qui est la partie réutilisable : les
72 pixels en cause portent des teintes que le Shifter **ne peut pas produire**.
`stColorToArgb` construit chaque octet par `v |= v << 4` — nibbles égaux — et sur ST le bit 3
du nibble n'existe pas : les seuls octets atteignables sont `00 22 44 66 88 AA CC EE`. Or on
lisait `#00B200`, `#007700`, `#E00000`. Aucun réglage de palette ne les produit. Le même test
appliqué à `overscan_top` donne l'inverse : ses teintes (`$333`, `$555`) sont légales.
**Une couleur impossible est une preuve ; une couleur plausible n'en est pas une.**

**`overscan_top` : l'écart est réel, mais il valait 144 et non 194.** Les 50 px de différence
sont la LED — le chiffre de 2026-08-19 avait été relevé au crop `buffer`, sans masque. Un
écart annoncé sans dire ce que la mesure inclut n'est pas une mesure ; c'est la deuxième fois
de la semaine que ça mord.

Les 144 px restants sont **stables sur les 61 trames** de la fenêtre (structurel, aucune
dépendance de phase) et tiennent sur les **5 premières lignes** — celles qu'ouvre le retrait
de bordure haute. Au-delà, les deux images sont identiques au pixel : **le retrait de bordure
haute lui-même est conforme**, ce n'est pas lui qui est en cause. Ce qui diverge est la
bordure GAUCHE sur ces lignes de transition — NeoST garde une fenêtre de 320 px décalée de
−4, Hatari en rend une de 336. Localisé, nommé, non corrigé : ce chemin est calibré à 0 px
contre No Cooper, Closure et Cuddly, et rien ne sera réglé sur la foi d'un seul étalon.
L'item reste ouvert au TODO (**A40**) avec sa mesure et sa piste.

**Ce que le masque élargi coûte** : 22 pixels de plus exclus de chaque comparaison. Vérifié
plutôt que supposé — sur les 15 captures du corpus, ces 22 pixels sont **uniformément la
couleur de bordure**. Le masque ne cache aucun signal.

Palier `full` vert. `tests/reference/trace_odd.ppm` retirée : une entrée `oracle` ne la lit
jamais, la garder aurait été un fichier mort qui a l'air d'une référence.

## A39 — l'IKBD passe son audit : le protocole est pincé, une étiquette était fausse (2026-08-29)

Deuxième module de la liste des jamais-audités. `io/Ikbd.cpp` fait 1 189 lignes et
n'avait qu'un test : le TDRE de son ACIA. Le protocole du 6301 lui-même — accumulation
des commandes multi-octets, longueur attendue de chacune, forme des paquets de réponse
— n'était couvert QUE par des jeux réels : « ça marche ou ça ne marche pas », rien
entre les deux. Or c'est une machine à états pure : des octets entrent, des octets
sortent.

**L'audit, contre `extern/hatari/src/ikbd.c`** :

- **la table des longueurs, opcode par opcode** face à `KeyboardCommands[]`
  (ikbd.c:222-266). Les 39 longueurs sont JUSTES. Une seule anomalie, d'étiquette :
  `$19` était commenté « SetJoystickFireDuration » — le nom que Hatari donne à `$18` —
  alors que c'est le mode **keycode manette** (`SetCursorForJoystick`, 6 paramètres
  RX/RY/TX/TY/VX/VY). Aucune conséquence à l'exécution ; le lecteur, lui, était trompé ;
- **le traitement d'un opcode inconnu.** Hatari vide le tampon (« IKBD assumes a
  NOP ») ; NeoST le dispatche comme mono-octet et remet la longueur à zéro —
  équivalent, vérifié ;
- **PAUSE OUTPUT (`$13`).** Le détail fidèle est que **toute** commande valide lève la
  pause, pas seulement `$11`. NeoST le fait déjà (`Ikbd.cpp`, « toute commande VALIDE
  complète lève la pause de sortie »). C'est le genre de règle qu'une réécriture perd
  sans bruit : elle est désormais gardée.

**La table de vérité** (10 assertions, palier `fast`) : interrogation manette `$16` →
`$FD` + 2 octets ; une commande incomplète n'agit pas ET son octet suivant reste un
paramètre ; `$0D` → `$F7` + 5 octets ; opcode inconnu = NOP qui ne désynchronise pas ;
pause puis reprise par une commande quelconque ; et les 39 longueurs comparées une à
une.

**Vérifiée par mutation**, et c'est là que l'étage intermédiaire paie :

| mutation | ce qui rougit |
|---|---|
| longueur de `$09` : 5 → 3 | **trois** assertions — la table NOMME l'opcode, et les deux tests de flux montrent la désynchronisation (3 octets au lieu de 0, puis 14 au lieu de 6) |
| « toute commande valide lève la pause » retiré | l'assertion dédiée, seule |

Une longueur fausse ne se voit PAS à l'exécution normale : elle décale le flux de
commandes du jeu qui l'utilise, et de lui seul — donc elle se manifeste des milliers de
cycles plus loin, dans un titre, sous la forme « la manette ne répond plus ». C'est
exactement la classe de bug qu'un étalon pixel ne localise jamais.

`neost-selftest` : 257 → **267 assertions**. Palier `full` vert.

## A39 — le disque dur GEMDOS passe son premier audit, et reçoit son premier test (2026-08-28)

L'évaluation d'architecture du jour nommait `io/GemdosHd.cpp` « la surface la plus
exposée aux fichiers de l'utilisateur », jamais auditée. C'est la seule faille de ce
projet qui puisse abîmer autre chose que l'émulation : un programme invité qui sort du
dossier monté lit et **écrit** sur l'hôte avec les droits de l'utilisateur.

**Ce que l'audit a regardé** (1 704 lignes, méthode de celui du 2026-08-27) :

- **la provenance de CHAQUE chemin hôte.** Les huit points où le module touche vraiment
  le système de fichiers — `mkdir`, deux `fopen`, `opendir` ×2, `rename`, `access`,
  le `fopen` de Pexec — ont été remontés jusqu'à leur source. **Tous** passent par
  `createHostFileName`, donc par `clampToSandbox`. Le seul chemin dérivé
  (`dirPath` de `Fsfirst`) est retaillé sans jamais pouvoir remonter au-dessus de
  `rootLen` ;
- **les contrôles mémoire à taille variable.** `checkArea(addr, size)` délègue à
  `Bus::hostRamPtr`, qui borne à 4 Mo. Un `addr + size` peut théoriquement déborder en
  `uint32`, mais les deux appelants à taille invitée sont couverts : Fread écrête
  `size` à la taille du fichier AVANT le contrôle, et Fwrite refuse un `size` négatif
  (donc ≤ 2 Gio, sans repli). **Le débordement est rattrapé par le test de contiguïté
  de `hostRamPtr`, pas par une garde explicite** — c'est solide aujourd'hui, ça tient à
  un raisonnement plutôt qu'à une ligne de code ;
- **le bac à sable lui-même.** Il a été durci plusieurs fois, et chaque durcissement
  porte le récit de l'évasion qu'il ferme : la normalisation « / » → « \ » à l'entrée
  (« / » est un caractère INVALIDE côté GEMDOS mais LE séparateur côté hôte), et les
  deux étapes `makeAbsoluteName` puis `physicalCanon` de `clampToSandbox` (un préfixe
  existant suivi d'un suffixe inexistant ressortait avec ses « .. » intacts).

**Verdict : le module est plus solide que sa réputation.** Ce qui manquait n'était pas
la robustesse, c'était la GARDE — rien ne rejouait ces cas.

**`--gemdos-selftest`** (13 assertions, palier `fast`) monte un dossier temporaire et y
jette des noms hostiles : remontées simples et profondes, séparateurs UNIX, lettre de
lecteur, préfixe existant + suffixe inexistant, jokers, composant vide — plus deux cas
LÉGITIMES qui ne doivent pas être mutilés. Il vit dans `GemdosHd.cpp` (comme
`glueSelfTest` vit dans le Shifter) pour atteindre `createHostFileName` sans ouvrir
l'API. Rendu possible par **A33** du matin : il construit sa propre machine minimale,
et il aurait fallu jeter le `throw` mono-instance pour ça.

**Ce que la mutation a appris, et qui vaut plus que le test lui-même.** Trois essais :

| mutation | verdict |
|---|---|
| normalisation « / » → « \ » retirée | **13 OK** — `clampToSandbox` rattrape |
| `clampToSandbox` neutralisé | **13 OK** — la normalisation rattrape |
| **les deux** retirées | **3 FAIL** — `/etc/passwd` hors du bac à sable |

Donc : la défense en profondeur est **réelle et vérifiée** — deux mécanismes
indépendants suffisent chacun pour la famille « séparateurs UNIX ». Et le test garantit
la **propriété** (rien ne sort), pas les **couches** : il ne rougira pas si UNE seule
défense disparaît. C'est la bonne sémantique pour une garde de sécurité, mais il faut
l'écrire — sans quoi un lecteur croira que chaque couche est épinglée. Un test par
couche demanderait d'observer des états intermédiaires, donc de coupler le test à
l'implémentation : porté au TODO comme décision, pas comme oubli.

Restent non audités : `io/Ikbd.cpp` (1 189 l.) et la pile réseau (~1 030 l.).

## Évaluation d'architecture — regard extérieur après une journée dans le code (2026-08-28)

Consignée ici comme l'audit du 2026-08-27, et pour la même raison : un jugement qui ne
vit que dans une conversation ne sert à personne dans six mois. Appuyée sur une session
de travail réelle — neuf chantiers menés dans le `Bus`, le `Shifter`, `Cpu68k`, le
harnais, la CI et le packaging — donc sur ce qui casse et ce qui tient, pas sur une
lecture.

**Verdict.** Un cœur d'émulation d'excellente facture, entouré d'un projet qui ne s'est
pas encore décidé à être un produit. La fidélité matérielle est objectivement au-dessus
de ce qu'on voit dans un émulateur amateur ; le frontend, la gouvernance et le cycle de
release sont très en dessous du cœur. L'auto-note de 6,5/10 de la veille est **juste,
peut-être un peu sévère sur les tests, trop indulgente sur les frontends**.

### Ce qui est vraiment fort

- **La méthode.** « Hatari est la source de vérité : porter d'abord, enquêter ensuite »
  est appliqué, et produit du vérifiable. Mesuré dans la journée : NeoST et Hatari
  s'accordent **au pixel** sur trois démos migrées ET sur `spec512_bands`, un motif créé
  le jour même et entièrement déterminé par le modèle de cycle. Ça ne s'obtient pas par
  tâtonnement.
- **La documentation est PORTEUSE.** Chaque décision non triviale porte son *pourquoi*
  avec le `fichier:ligne` d'amont. C'est ce qui rend une session productive dans 40 000
  lignes inconnues. Et `check_doc_anchors` / `check_doc_claims` rendent la prose
  **exécutable** — garder ses propres chiffres de documentation contre une machine est
  rare au point d'être singulier.
- **La culture de la réfutation.** Le journal enregistre ce qui a été *démenti* (le
  paradoxe de signe BL5, le sync-driven, la migration spec512). Consigner une hypothèse
  morte vaut plus que consigner un succès : ça l'empêche de ressusciter.

### Ce qui ne va pas, par ordre de danger réel

1. **Le risque juridique est le vrai bloquant, et il n'est pas technique.** Dépôt public
   GPL-3 suivant 37 ROM Atari, 68 jeux commerciaux majoritairement crackés, 5 cartouches
   Field Service, Cubase Lite ; Pages sert la racine. Le correctif exige une réécriture
   d'historique — décision de mainteneur. Tout le travail technique tourne autour de ce
   nœud sans pouvoir le trancher.
2. **La pyramide de test est inversée.** Avant cette journée : **159 assertions de
   logique pure pour ~40 000 lignes**, tout le reste validé par comparaison d'images de
   bout en bout. Un diff pixel dit « 3 400 px faux en (112,57) » — il ne localise rien.
   Les tables de vérité d'A29 l'ont prouvé le jour même : couper le budget de tranche du
   blitter de 64 à 63 fait rougir UNE ligne nommée. 257 assertions aujourd'hui ; c'est
   mieux, ça reste mince.
3. **Le frontend est la moitié faible, et c'est là que vivent les utilisateurs.**
   `main.cpp` : **4 814 lignes, dont 2 430 pour `main()`, une boucle de ~1 500 lignes,
   82 globaux**. Couverture : une capture au boot et trois assertions d'arguments. C'est
   le plus gros passif structurel (item A9), et le seul module qu'on ne refactorise pas
   sans poser un filet d'abord.
4. **L'état global comme habitude de conception.** `Cpu68k` en avait 48, `main.cpp` en a
   82, le `Shifter` ~90 champs. Ce motif a produit le plafond mono-instance, le verrou
   hybride A16 (deux moitiés d'un même réglage avec deux défauts contradictoires, des
   semaines durant) et l'intestabilité. Un tiers corrigé le 2026-08-28 (A33) ; le reste
   est devant.
5. **La configuration par variables d'environnement a débordé du laboratoire.** 83
   verrous `NEOST_*` dans le cœur, dont **33 changent l'émulation**, dans aucun fichier
   de configuration. Inventoriés et gardés par A34 ; **pas réduits**.
6. **Trois cibles livrées, une seule validée.** Windows jamais lancé hors CI, APK jamais
   posé sur un appareil, et le Raspberry Pi — cible déclarée du mode borne — n'a **aucun
   budget temps réel mesuré**. Le banc de débit ne garde que des ratios sur le poste de
   dev.

### Deux remarques de fond

- **Le backlog croît plus vite qu'il ne se vide.** L'audit du 27 a produit 22 items ; la
  journée du 28 en a soldé 4 entièrement et avancé 5. La méthode VOIT mieux qu'elle ne
  RÉPARE — ce n'est pas un défaut, mais il faut le savoir avant de croire qu'on approche
  de la fin.
- **Risque de cérémonie.** Le palier `fast` lance désormais **17 outils**, dont quatre
  ajoutés le 2026-08-28. Chacun se justifie et chacun a attrapé quelque chose de réel ;
  la trajectoire mérite néanmoins surveillance. Un garde-fou qui ne mord jamais devient
  du bruit, puis on désarme le lot.

### Ordre recommandé

1. **Trancher le § BLOQUANT** — rien d'autre ne compte tant qu'un dépôt public distribue
   des ROM Atari (pas 3 et 4 du séquencement).
2. **Taguer** — 129 commits non tagués, dont le MegaSTE 12/12 : du travail invisible.
3. **A9, le frontend**, filet posé AVANT.
4. **Mesurer sur Pi, une fois.** Un émulateur temps réel qui n'a jamais mesuré son temps
   réel sur sa cible est un pari.

### Ce qui de tout ceci est OUVERT vit au TODO, pas ici

Cette entrée est datée : elle fige un jugement. Les points qui appellent une action ont
été versés au `TODO.md`, où ils seront relus — **A38** (garde-fous qui ne mordent plus,
17 outils au palier `fast`), **A39** (trois modules jamais audités : `GemdosHd` 1 704 l.,
`Ikbd` 1 189 l., le réseau ~1 030 l., plus le GUI jamais exercé interactivement) et un
garde-fou de plan sur le backlog qui croît plus vite qu'il ne se vide. Le journal
raconte, le TODO réclame ; confondre les deux, c'est écrire une observation qui ne sera
jamais relue.

### Limites de cette évaluation, pour qu'elle soit lisible pour ce qu'elle est

Une session, une plateforme (macOS ARM), et **le GUI n'a jamais été lancé de façon
interactive** — il est jugé sur sa forme, pas sur son usage. `GemdosHd` (1 704 lignes),
`Ikbd` et le réseau n'ont pas été audités. Et l'évaluateur a contribué à ce qu'il
évalue : quatre des chantiers du 2026-08-28 sont PARTIELS, et leurs résidus sont sa
dette autant que celle du projet.

## A10 — la couverture Spectrum 512 est RENDUE, sans une ligne de ROM Atari (2026-08-28)

Le matin, la migration EmuTOS des trois étalons `spectrum512_diapo*` était réfutée à
l'oracle : leur diapo vient d'un dossier `AUTO` qu'EmuTOS n'exécute pas jusqu'au bout.
Le jour de la purge, ils deviennent des SKIP recensés — et **toute** la couverture
« palette changée en cours de ligne » partait avec eux. Le TODO ne laissait qu'une voie :
l'étalon **généré**. La voici.

`tools/make_spec512_test.py` produit une disquette dont le **secteur de boot est
autonome** : il pose la résolution, la fréquence, la base écran, remplit la RAM écran de
l'index 1 **partout** (plan 0 à `$FFFF`, les trois autres à 0), puis martèle
`palette[1]` (`$FF8242`) avec rouge / vert / bleu séparés d'un délai fixe, en se
resynchronisant sur le compteur vidéo à chaque trame.

**Ce que ça mesure, et que rien d'autre ne mesurait sans ROM Atari** : l'écran entier
suit `palette[1]`, donc la position **horizontale** de chaque bascule de couleur dépend
du cycle exact auquel l'écriture prend effet. C'est le seul endroit du rendu où un cycle
de CPU se voit à l'œil. L'étalon exerce `recordColorWrite` (datation), `spec512Active_`
(bascule en re-rendu par ligne) et l'alignement bus des écritures palette.

**Le résultat qui compte : 0 px / 114816 contre l'oracle Hatari**, sur ROM libre
(`etos192fr`). NeoST et Hatari s'accordent au pixel sur un motif pourtant entièrement
déterminé par le modèle de cycle.

Deux choses apprises en le posant, écrites dans le générateur et dans l'entrée du
manifeste plutôt que redécouvertes :

- **La taille de la boucle compte.** Premier essai à 2 600 itérations : ~4 trames par
  passe, donc la resynchronisation ne voyait qu'une trame sur quatre et l'écran sortait
  UNIFORME (la dernière couleur écrite). La trace `NEOST_PAL_TRACE` l'a dit tout de
  suite — 98 écritures, toutes lignes 0 à 19. À ~300 cycles l'itération, 500 couvrent
  une trame PAL en laissant de quoi se resynchroniser.
- **L'image n'est PAS statique, et ce n'est pas grave.** La boucle et la trame ne sont
  pas commensurables : le motif a une période de **4 trames** (mesuré). NeoST étant
  déterministe, la trame 399 est toujours la même ; et l'oracle a sa fenêtre de scan,
  qui trouve la trame identique — une sur quatre l'est. `oracle_scan` est à 90 et non
  40 parce que le premier essai de pose a MANQUÉ la fenêtre (Hatari tire au hasard la
  position angulaire initiale de la disquette).

**Bilan** : **12 étalons pixel sur 16** survivent désormais au retrait des TOS Atari —
8 ce matin. Les trois `spectrum512_diapo*` resteront des SKIP recensés, mais plus rien
d'essentiel ne part avec eux.

## A33 — deux CPU peuvent enfin vivre dans le même processus (2026-08-28)

`Cpu68k` jetait sur une seconde instance :

    throw std::logic_error("Cpu68k supports only one live instance")

C'était le plafond que le TODO nommait : pas de test unitaire d'une `Machine`, pas
d'A/B en un processus, pas d'anneau MIDI à deux nœuds. Il n'y est plus.

**Ce qui bloquait n'était pas une difficulté technique, c'était une CONFUSION.** Le
fichier portait 48 globaux `g_*` et rien ne les distinguait. Les classer a été le
vrai travail :

- **25 sont de l'ÉTAT** — le bus, l'ordonnanceur, le cœur Moira, les broches IRQ en
  attente, les compteurs d'IPL, les breakpoints, le multiplicateur 8/16 MHz… Une
  machine émulée en a un jeu. Ils forment désormais une `struct CpuState` **possédée
  par `Cpu68k`** ;
- **23 sont de la CONFIGURATION DE PROCESSUS** lue une fois dans l'environnement (les
  verrous d'IACK, d'E-Clock, d'IPL, de créneau RAM, toutes les traces). Les rendre
  par-instance aurait été **faux**. Ils restent globaux, et `tools/env_locks.json`
  (posé par A34 le matin même) dit lesquels.

**Le détail qui fait la différence, et que seul le test a révélé.** Après le
regroupement, les méthodes de `Cpu68k` lisaient encore l'état via le pointeur
d'instance ACTIVE. Avec un seul CPU c'est le même objet — invisible. Avec deux,
`cpuA.pc()` rendait le PC de B. Les **135 accès internes** passent maintenant par
`state_`, l'état de l'objet ; ne restent en `g_cur` que les 94 accès des callbacks
Moira et des fonctions libres, qui n'ont pas de `this`.

**Prouvé, pas supposé.** `selftest_logic.cpp` construit deux `Cpu68k` sur deux `Bus`,
leur donne deux vecteurs de reset différents, et vérifie que chacun prend le sien,
qu'en faire tourner un avance SON horloge et laisse celle de l'autre intacte, et que
le PC du premier ne bouge pas pendant que le second travaille. Ce test est la raison
d'être du chantier : sans lui, A33 n'aurait rien changé d'observable.

**Ce qui reste, et c'est écrit au TODO** : le vrai parallélisme. Le modèle est « à
tour de rôle » — `g_cur` désigne l'instance active, posée à l'entrée de `run()` et de
`reset()`. Deux CPU dans DEUX THREADS demanderaient de supprimer les 94 accès
restants (contexte passé aux callbacks, ou `thread_local`). Ce n'est pas ce qu'A33
promettait, et rien ne le réclame aujourd'hui.

Méthode, parce qu'elle a compté : **pas de `sed` sur ce fichier**. Une première
tentative de renommage de masse par motif avait pris `return g_cpuMul == 1 ? …` pour
une déclaration et supprimé la ligne (détecté avant application). Le chantier a été
fait en trois passes compilées et testées séparément — regrouper, posséder, séparer
`state_` de `g_cur` — chacune avec le palier `full` vert derrière.

Débit inchangé : blitter/boot +0,4 %, mfp/boot +0,4 % — dans le bruit.
`neost-selftest` : 250 → **257 assertions**. Palier `full` vert.

## A37 — la discipline de release s'écrit, et une machine la garde (2026-08-28)

L'audit relevait trois symptômes : trois tags le même jour (0.5 → 0.5.2, le
2026-08-10), une **0.5.3 sautée sans une ligne pour le dire**, et le travail majeur
depuis le 2026-08-23 non tagué. Une seule cause : la procédure n'était écrite nulle
part, donc rien ne pouvait la vérifier.

- **[`docs/RELEASE.md`](docs/RELEASE.md)** l'écrit en sept pas — dont le troisième, celui
  qu'on saute : `NEOST_VERSION_STR` est une variable de **cache** CMake, et sans un
  `-DNEOST_VERSION_STR=x.y.z` après le bump, `--version` **ment**. Le fichier dit aussi
  ce qui BLOQUE encore une release publique (le § BLOQUANT, la signature/notarisation) et
  récapitule ce que les machines vérifient déjà.
- **`tools/check_release.py`** (palier `fast`) exige que les TROIS numéros disent la même
  chose — `CMakeLists`, « Version courante » du CHANGELOG, dernière en-tête de release —
  et refuse un numéro sauté en silence. Fil-piège vérifié en le déclenchant : bumper le
  `CMakeLists` seul donne « CMakeLists dit 0.5.5, le CHANGELOG dit Version courante 0.5.4 ».
- **Le saut de 0.5.3 est consigné**, avec ce qu'on sait et rien de plus : elle n'a jamais
  existé (le bump `dec5929` du 2026-08-23 passe de 0.5.2 à 0.5.4 — aucun tag, aucune
  entrée, aucun artefact), et **la raison n'est pas reconstituable depuis l'historique**.
  On l'écrit tel quel plutôt que d'inventer une explication plausible.

**Ce que je n'ai PAS fait, et pourquoi.** Poser le tag. Il y a 128 commits depuis la
0.5.4 et de quoi faire une belle version — mais choisir un numéro et publier est une
décision de mainteneur sur un dépôt public, pas une conséquence mécanique de ce
chantier. La procédure est prête ; la décision reste. Idem pour la signature du `.dmg`
et du `.zip`, qui attend la purge.

## A36 — `neost.cfg` sait où il habite, y compris installé dans `/usr` (2026-08-28)

`cfgPath()` valait `exeDir + "/../neost.cfg"`. Correct pour `build/neost`, pour
l'AppImage et pour le `.zip` Windows — tous **portables**, binaire et config voyagent
ensemble. Faux dès qu'on installe pour de bon : `/usr/bin/neost` cherchait sa config
dans `/usr/`, où l'utilisateur n'écrit pas. L'écriture échouait en silence — ou, pire,
réussissait pour root seulement.

La règle, dans l'ordre, et **elle ne surprend jamais l'installation portable** :

1. si `<exeDir>/../neost.cfg` **existe**, c'est lui. Arbre de dev, AppImage, zip,
   borne : rien ne change, pas de migration, pas de réglages qui « disparaissent »
   après une mise à jour ;
2. sinon, la config utilisateur si elle existe (`$XDG_CONFIG_HOME/neost/neost.cfg`,
   défaut `~/.config/neost/` ; `%APPDATA%\neost\neost.cfg` sous Windows) ;
3. sinon, on choisit où **écrire** : à côté du binaire si ce dossier est inscriptible
   (portable neuf), sinon dans la config utilisateur (installation système) ;
4. ni l'un ni l'autre (démon sans environnement) : chemin historique, et l'écriture
   échouera **en le disant** plutôt qu'en silence.

Les **profils nommés suivent la config retenue** — sinon on écrirait des profils que
la config ne retrouverait pas. Un dossier `profiles` déjà utilisé à côté du binaire
garde la priorité : on ne déplace pas les profils de quelqu'un.

**« Inscriptible » est testé en écrivant.** Regarder les bits de permission mentirait :
montage en lecture seule, ACL, conteneur, sandbox macOS. Le seul test qui ne ment pas
est l'essai, et il coûte un fichier temporaire une fois au démarrage.

**La règle est PURE et testée** (`util/ConfigPath.hpp`) : elle prend ses sondes —
existe ? inscriptible ? environnement ? — en paramètre. Le test les fournit en mémoire,
la production les branche sur le disque. C'est ce que fait déjà `hostpath::Style`, et
c'est ce qui avait permis d'attraper l'issue #37 depuis un Mac. Onze assertions, dont
les deux cas Windows et la règle XDG « une valeur RELATIVE s'ignore » (sans quoi la
config partirait dans le répertoire courant du lancement).

Au passage, une attente fausse corrigée : mon premier test exigeait des `\` sous
Windows. Il a rougi — et le code avait raison : `hostpath` normalise en `/`, « accepté
par Win32 aussi », c'est la convention interne du projet. Le test dit maintenant
pourquoi.

Palier `full` vert, et le `neost.cfg` du dépôt est intact (cas 1).

## A34 — un seul modèle d'exécution, et les 83 verrous du cœur sont enfin classés (2026-08-28)

**La branche morte-vivante est morte.** `Machine::runFrame` et `stepInstruction`
portaient DEUX modèles d'exécution : le BLOC (défaut — bloc CPU borné au prochain
événement, dispatch à la frontière) et le « piloté par l'horloge » (`do_cycles` de
WinUAE, où `sync()` dispatchait au fil de l'instruction), sous `NEOST_SYNC_DISPATCH`.
Le second n'a jamais été validé par un seul étalon.

**Mesure re-prise sur l'arbre du jour**, comme le garde-fou du plan l'exigeait :
`NEOST_SYNC_DISPATCH=1` rend le palier `fast` **ROUGE** — `blitter_timer` diverge de
**245 px** là où le modèle BLOC est à 0. À quoi s'ajoute le deadlock d'Enchanted Land
déjà consigné (boucle beam-sync jamais servie), et le fait qu'il ne corrigeait pas le
jitter qu'il promettait. Verdict sans ambiguïté : supprimé — le `else` de `runFrame`,
celui de `stepInstruction`, le `syncTo` de `NeostMoira::sync`, les deux
`g_blockDispatch` et les trois commentaires qui expliquaient « quand cette branche est
dormante ». Une branche morte-vivante dans la boucle d'exécution coûte plus qu'elle ne
garde : elle double le raisonnement de chaque lecteur et rien ne l'exerce.

**La seconde moitié de l'item : les verrous `NEOST_*`.** Le cœur en lit **83**. Les uns
changent ce que la machine ÉMULE — donc ce que valent les étalons —, les autres
n'ajoutent que de la trace. Rien ne les distinguait : ni le nom, ni un fichier, ni un
test. Avant une release, personne ne pouvait répondre à « qu'est-ce qui peut encore
changer l'émulation sans qu'aucun fichier de configuration ne le dise ? » autrement
qu'en relisant le cœur.

`tools/env_locks.json` les classe : **33 de COMPORTEMENT** (wakestate, `LINELEN`,
`RAM_SLOT`, la famille `IACK`, les décalages de calibration `VC_OFF`/`SYNC_OFF`…) et
**50 de trace**, plus une famille « retirée » qui garde la trace de
`NEOST_SYNC_DISPATCH` — un vieux script qui la pose doit savoir qu'elle ne fait plus
rien. `tools/check_env_locks.py` compare ce manifeste à ce que le code lit VRAIMENT, au
palier `fast` : une variable lue mais non classée fait rougir, une variable classée que
plus rien ne lit aussi. Fil-piège vérifié en ajoutant un `getenv` bidon dans
`Machine.cpp` — attrapé, nommé.

Et le rappel que le contrôle imprime à chaque passage, parce qu'il vaut mieux l'écrire
que le supposer : **les étalons sont mesurés avec les DÉFAUTS. Armer un verrou de
comportement invalide toute comparaison au corpus.**

Retombée directe : la priorité MFP n°3 des divergences (« `UpdateTimers` avant lecture
IPR/ISR/TBDR, 157 cycles de retard ») disait « attendre A34 ». Il n'y a plus rien à
attendre — le modèle qu'elle espérait est supprimé, et toute correction devra se faire
DANS le modèle BLOC. Le TODO le dit désormais.

Palier `full` vert.

**Bévue de la session, notée pour ne pas la refaire** : pour annuler une sonde
temporaire dans `Machine.cpp`, j'ai fait `git checkout src/core/Machine.cpp` — sur un
fichier qui portait des modifications NON COMMISES. Elles ont été effacées, et il a
fallu refaire la moitié du chantier. La bonne manière, appliquée partout ailleurs
aujourd'hui : copier le fichier dans le scratchpad AVANT la sonde, et restaurer au `cp`.

## A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)

`Shifter.cpp` faisait **2 917 lignes** et portait six rôles. Le plus gênant n'était
même pas la taille : c'était le NOM. Un lecteur qui cherchait la machine à états des
bordures ouvrait `Glue.hpp` — et n'y trouvait qu'un **stub de 31 lignes** portant la
config mémoire du MMU, pendant que le vrai GLUE vivait anonymement au milieu du
Shifter, dans un `namespace glue` local à l'unité de compilation.

| | avant | après |
|---|---|---|
| `Shifter.cpp` (registres, palette, rasterisation) | 2 917 | **1 331** |
| `VideoGlue.cpp` (DE/HBL, bordures, Timer B) | — | 1 032 |
| `VideoCounter.cpp` (`$FF8205/07/09`, faisceau) | — | 441 |
| `VideoGlue.hpp` (masques, table de timings, wakestate) | — | 168 |
| `ShifterInternal.hpp` (outillage des trois unités) | — | 63 |

- **Le vrai GLUE a son en-tête** : `VideoGlue.hpp`. Sa table de timings ne prend plus
  un `Bus&` mais un `MachineType` — c'est cette dépendance-là qui l'empêchait de
  sortir du `.cpp`, et le GLUE vidéo n'a que faire du bus.
- **Le stub MMU a son vrai nom** : `MmuGlue.hpp` / `class MmuGlue`, avec un ⚠ en tête
  qui renvoie vers `VideoGlue.hpp`. Le nom « Glue » ne trompe plus personne.
- **Les quatre `const_cast` ont disparu.** `videoCounter()` se déclarait `const` et
  appelait `liveGlueCatchUp` — qui AVANCE la machine Glue — à travers quatre
  `const_cast<Shifter*>`. Elle n'est plus `const` : son seul appelant, `Shifter::read8`,
  ne l'est pas non plus. Un `const` qui ment coûte plus cher qu'il ne rapporte.
- Les verrous d'environnement partagés (`envFlag`, `lineLenAttrEnv`, les décalages de
  calibration, la table d'éclatement des bitplanes) passent de `static` à `inline`
  dans `ShifterInternal.hpp` : **une** définition pour trois unités, pas trois copies
  — un verrou lu deux fois avec deux résultats serait exactement le genre d'hybride
  qu'A16 a mis des semaines à débusquer.

**Ce qui N'EST PAS fait, et pourquoi ce n'est pas une paresse.** Les trois rôles
restent des MÉTHODES de `Shifter` : ils partagent son état par-ligne (`glueLines_`,
`glueLineStart_`, `liveGlue*`, `vc*`). En faire trois CLASSES demande de trancher qui
possède cet état ; une réponse bâclée y ajouterait des accesseurs croisés — le même
couplage, avec plus de cérémonie. L'item reste ouvert au TODO avec son prochain pas
écrit : extraire `VideoCounter` en objet membre (ses champs `vc*` sont les moins
partagés), mesurer, et regarder la Glue ensuite.

Aucun changement de comportement : pur déplacement de code. Palier `full` vert —
étalons pixel compris, c'est-à-dire tout ce que ce fichier décide.

## A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)

Ajouter une puce demandait de toucher six endroits, dont **deux chaînes de `if` de
~110 lignes** (`Bus::mmioRead8` / `Bus::mmioWrite8`) à ordre sémantique implicite :
rien ne disait où était « le bon endroit », ni ce qui dépendait de la position.

Les deux fonctions font désormais **5 et 4 lignes**. Chaque branche est devenue un
handler nommé (`rdMfp`/`wrMfp`, `rdStePads`/`wrStePads`…) dont le corps est déplacé
TEL QUEL — mêmes wait states, mêmes `updateIpl()`, mêmes octets « void », même ordre
d'effets — et une **table de 14 plages** les relie : `{lo, hi, porte, read, write,
nom}`. La porte (`claims`) porte la puce câblée, le modèle de machine, et la parité
quand elle compte : le RTC RP5C15 ne décode que les adresses IMPAIRES, une adresse
paire de sa plage doit retomber sur la glue — c'est dans la table, plus dans un `if`.

**Et surtout, l'ordre n'est plus signifiant : il est PROUVÉ qu'il ne l'est pas.**
`Bus::mmioTableDisjoint()` vérifie que deux plages ne se recouvrent jamais, et
`selftest_logic.cpp` l'appelle à chaque palier `fast` — sans machine ni ROM. Une
ligne ajoutée qui chevaucherait une autre fait rougir le palier **en nommant les deux
coupables** (vérifié en le déclenchant : élargir le SCU sur `$FF8E21` donne
« chevauchement : scu / mste-cache »). C'est le cœur du sujet : une table dont les
plages se recouvrent ne vaut pas mieux qu'une chaîne de `if`, elle cache juste
l'ordre ailleurs.

**Ce que la table N'A PAS absorbé, et pourquoi.** Le port cartouche
(`$FA0000-$FBFFFF`, dans `read8Slow`) est justement l'exemple que le TODO citait —
« l'ISP1160 doit précéder la NE2000 ». Or ce n'est PAS un premier-match : les deux
puces voient le MÊME accès (la fenêtre LSB est aussi le registre CR de la NE2000), et
faute de schéma on ne suppose aucun décodage exclusif. Le forcer dans une table de
premier-match l'aurait décrit **faux**. Il reste donc une chaîne, avec sa raison
écrite au-dessus.

**Coût mesuré** (la table est parcourue linéairement, comme la chaîne l'était) :
boot 1690 → 1676 tr/s, blitter 1480 → 1499, poll IPRA du MFP 1256 → 1296. ±3 % dans
les deux sens, donc dans le bruit — et la charge qui martèle le plus le MMIO (le poll
IPRA) est la plus rapide des deux mesures.

Palier `full` vert : étalons pixel, MegaSTE 12/12, verdicts série, cycle-bench.

## A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)

Le filtre proportionnel d'asservissement audio — même constante `/256`, même clamp
±8, même rampe anti-clic — existait en **trois copies** : GUI natif
(`audio/Audio.cpp`), web (`main_web.cpp`), Android (`main_android.cpp`). La boucle de
rattrapage de cadence en **deux** (web et Android, identiques au caractère près). Et
`kCpuHz` était déclarée **quatre** fois — cinq en comptant `Mt32Synth` et
`MidiOutHost`, plus trois `CPU_HZ` entiers dans les puces.

Le précédent est au journal : la chaîne de mixage vivait elle aussi en clair dans le
GUI, recopiée ailleurs, et **la copie web avait dérivé** sur l'ancienne API mono non
horodatée — des échantillons inaudibles dans le navigateur, sans que personne ne le
voie. `AudioMix` a réglé ce cas-là ; `core/Pacing.hpp` règle les deux qui restaient.

- **`neost::pacing::AudioPacer`** : report fractionnaire, servo proportionnel borné,
  rampe anti-clic du volume maître, clamp de sortie. Les trois frontends l'appellent.
- **`neost::pacing::FramePacer`** : la boucle de rattrapage bornée à 4 trames, avec
  `resync()` pour les pauses (menu borne, onglet en arrière-plan). Web et Android.
- **UNE seule définition de l'horloge** : `kCpuHz` (double) et `kCpuHzInt` (entier,
  pour les puces qui comptent des cycles émulés). Le littéral `8021248` n'apparaît
  plus qu'**une fois** dans tout l'arbre.

**Et pour la première fois, ce code est TESTÉ.** Ni le headless ni les étalons pixel
ne le traversent : c'est lui qui décide combien d'échantillons sortent par trame, et
une erreur y donne un son qui dérive ou qui hache — jamais un pixel de différence.
La table de vérité (`selftest_logic.cpp`, dans la lignée d'A29) pose : la cadence suit
la GÉOMÉTRIE (19,98 / 16,66 / 13,99 ms pour PAL / NTSC / mono, pas un 20 ms figé) ;
le report fractionnaire tient 1 000 trames **à ±1 échantillon** là où une troncature
en perdrait ~989 ; le servo est du bon SIGNE (file vide ⇒ produire plus), borné à ±8,
et vaut +1 pour 256 trames d'écart ; la rampe de volume ARRIVE à la cible ; le
rattrapage plafonne à 4 trames et **abandonne** le retard au lieu de le traîner.

Les trois mutations essayées font rougir la bonne ligne : clamp 8 → 16 (3 assertions),
signe du servo inversé (4), report fractionnaire retiré (1 — exactement celle qui le
mesure).

Vérification des frontends que le poste de dev ne bâtit pas d'habitude : le **web est
compilé** (emcc 6.0.8) pour valider les modifications. L'**Android** ne l'est pas — le
NDK n'est pas installé ici ; ses éditions sont symétriques de celles du web (mêmes
appels, mêmes noms) et c'est la CI qui les compile.

Palier `full` vert.

## A30 — les parseurs d'images disquette passent au fuzzer, et la CI ne bâtissait pas ce qu'elle lance (2026-08-28)

`decodeMsa`, `decodeDim` et `StxImage::parse` sont les seules fonctions du projet qui
digèrent un fichier venu de l'EXTÉRIEUR — téléchargé, tronqué, corrompu, ou forgé. Leur
bornage manuel est excellent (il corrige même une lecture hors bornes présente dans
Hatari) — mais rien ne le PROUVAIT ni ne le GARDAIT.

**Pas libFuzzer, et c'est mesuré, pas supposé** : le clang d'Apple ne livre pas
`libclang_rt.fuzzer_osx.a`, `-fsanitize=fuzzer` **ne lie pas** sur la plateforme de
développement du projet. Un harnais libFuzzer y serait du code que personne n'exécute.
`tests/fuzz_diskimage.cpp` est donc un driver **déterministe** : PRNG xorshift semé,
corpus de départ construit en mémoire (.msa/.dim/.st valides, en-tête STX, et les cas
dégénérés), sept mutations orientées TAILLES et CHAMPS DE LONGUEUR — c'est là que les
parseurs sortent des bornes, pas dans les données. `--seed` rejoue un cas à l'identique.
La cible `fuzzOne` est écrite sans état ni sortie : brancher libFuzzer dessus, le jour où
la machine l'a, tient en trois lignes (recette dans l'en-tête du fichier).

**Résultat : 500 000 itérations sur 4 graines, plus 50 000 sous ASan+UBSan — zéro
violation.** Le bornage tient. C'était le but : le prouver.

**Ce que le harnais vaut vraiment, mesuré par mutation.** En build NORMAL il ne voit
presque rien : retirer le plafond RLE, puis retirer `if (p + len > raw.size()) return
false;`, 20 000 itérations chacune — **aucune des deux n'est attrapée**. Sous ASan, la
seconde donne un `heap-buffer-overflow` en 2 s. C'est écrit tel quel dans `DEV.md` : au
palier `fast` ce harnais est un test de FUMÉE ; c'est le job `sanitizers` de la CI (qui
lance `--tier fast`) qui le rend mordant. Un garde-fou dont on surestime la portée est un
garde-fou qu'on croit avoir.

**Deux trouvailles au passage, dont une qui n'a rien à voir avec le fuzzing.**

1. *Une façade qui « nettoie » cache ce qu'on cherche.* Ma première version de
   `diskimg::decodeContainer` faisait `out.clear()` entre l'essai MSA et l'essai DIM. Or
   `Fdc::loadImage` n'en fait pas. Avec le clear, la mutation « plafond RLE retiré »
   passait inaperçue ; sans lui, le harnais a immédiatement montré que **le contrat
   « refus ⇒ tampon vide » est FAUX** — `decodeMsa` peut refuser en laissant des pistes
   décodées derrière lui (270 violations sur 5 000 itérations quand on l'exige). Sans
   conséquence aujourd'hui (l'appelant repart de `raw` sur ce chemin), mais c'est une
   dépendance IMPLICITE : elle est désormais écrite, dans le harnais et dans la façade.
2. *La CI ne bâtissait pas les binaires qu'elle lance.* Les quatre jobs qui appellent
   `run_all.py` compilaient `--target neost-headless neost-selftest`. Or A20 (la veille) a
   ajouté `neost-stx-test` au palier `fast` ET à la liste des binaires requis : sans lui,
   `run_all.py` sort en **2 « Build requis » avant le moindre test**. Vérifié en local en
   retirant le binaire. Les quatre `--target` sont corrigés — et surtout la liste des
   binaires requis n'est plus écrite à la main : `run_all.py` la **déduit des commandes
   qu'il est sur le point de lancer**, donc elle ne peut plus diverger.

Au passage, l'avertissement « .msa: RLE run too long » n'est plus émis qu'**une fois par
décodage** (il sortait par piste : 86 lignes pour un fichier), et `NEOST_QUIET_PARSERS=1`
le coupe — c'est ce que pose le harnais, plutôt que de rediriger `stderr` : on ne met
jamais en sourdine le flux où un sanitizer écrit son rapport.

Palier `full` vert.

## A29 — le blitter, le son DMA et le FDC ont enfin une table de vérité (2026-08-28)

Le plan le disait depuis l'audit : avant tout chantier structurel, **poser le filet**. Il
manquait un étage. `selftest_logic.cpp` savait déjà instancier une puce NUE avec un
`Scheduler` (YM2149, MFP+ACIA, RTC) ; au-dessus, il n'y avait plus que le pixel. Résultat :
une régression du blitter se présentait comme « 3 400 px divergents à (112,57) » et
l'enquête commençait.

Trois tables ajoutées, **~50 assertions**, sans machine ni ROM — juste un `Bus` de 512 Ko,
un `Scheduler`, et la puce :

- **Blitter** : copie et incréments, masques de fin (em1 au premier mot, em3 au dernier),
  les quatre coins de la table HOP/LOP (uns, zéro, S, S XOR D, S AND D), le multi-lignes,
  et surtout **la tranche non-hog** — 64 accès bus, donc 32 mots avec masques pleins :
  après la première tranche le mot 31 est copié, le 32 ne l'est pas, BUSY tient encore.
- **Son DMA STE** : masques d'adresse (22 bits utiles, adresse paire), `$FF8900` qui est un
  registre MOT (l'octet pair relit 0, pas $FF), masque du contrôle et du mode, et le
  compteur VIVANT `$FF8909/0B/0D` — celui-là même que la divergence Hatari encore ouverte
  sur la quantification HBL du refill FIFO fait poller, et qui n'était couvert par RIEN
  (un étalon pixel ne voit pas le son, un dump WAV ne dit pas où le pointeur en est).
- **FDC / DMA disquette** : adresse DMA relisible, paire, bornée par la taille RAM ; le
  compteur de secteurs écrit via `$FF8604` sous SCREG **sans** devenir rémanent ; les bits
  3-7 du statut DMA qui rejouent le dernier `$FF8604` ; et la polarité des trois entrées du
  WD1772 quand **aucun lecteur n'est sélectionné** (TR00/INDEX/WPRT sont EFFACÉS, pas
  forcés).

**Chaque table a été vérifiée par MUTATION**, parce qu'un test qui n'a jamais échoué ne
prouve rien : `kNonHogBusBlitter` 64 → 63 fait rougir « mot 31 copié (32ᵉ mot) » ; retirer
le masque `$3F` du pointeur son fait rougir « octet haut masqué à $3F » ; inverser
`updateStr(TR00|INDEX|WPRT, 0)` fait rougir les trois lignes de polarité. C'est ce que
donne l'étage manquant : un `fichier:ligne` au lieu d'une enquête.

**Deux pièges rencontrés, consignés dans `DEV.md`.** (1) Écrire une de ces tables demande
de câbler ce que `Machine` câble — le callback `Scheduler::BLITTER`/`FDC`. Sans lui
l'échéance est POSÉE mais jamais servie : le blit non-hog ne démarre pas et le test mesure
du vide. C'est l'erreur que j'ai commise en premier, et elle passait pour un « 0 FAIL ».
(2) Première version du test FDC : trois assertions VERTES qui n'atteignaient pas la
branche qu'elles prétendaient couvrir (le statut valait 0 parce que `statusTypeI_` était
faux). La mutation de polarité ne les faisait PAS rougir — c'est elle qui l'a révélé. Un
test vert qui n'exerce rien est pire qu'un test absent : il rassure.

`neost-selftest` passe de 159 à **209 assertions**, palier `fast`, coût inchangé à la
milliseconde près.

Palier `full` vert.

## A14 — `--disk-ro` : une campagne de test ne modifie plus les images du dépôt (2026-08-28)

Le symptôme était consigné depuis des semaines : deux images **suivies par git** modifiées
dans l'arbre de travail par des runs — Eliminator le 2026-08-25, `disks/diskA.st` par le
test F du diagnostic le 2026-08-27, restaurées à la main les deux fois. NeoST persiste
chaque secteur écrit **au fil de l'eau** (write-through), ce qui est le bon comportement
pour un utilisateur — une coupure ne perd pas la sauvegarde du jeu — et un piège pour une
campagne de test. Et `disks/etalons/` compte **13 images suivies** : une écriture invitée
sur l'une d'elles ferait dériver la donnée d'entrée d'un étalon sans qu'une seule ligne de
code ait bougé.

**`--disk-ro` protège le FICHIER, pas la disquette.** Les écritures continuent d'aller dans
l'image en RAM — le programme invité relit ce qu'il a écrit, rien ne change pour lui — et
seul le write-through est coupé (`Fdc::writeBack` pour `.st`/`.msa`/`.dim`, `Fdc::stxPersist`
pour l'overlay `.wd1772` d'une STX). Une protection en écriture (`dk.writeProtect`), elle,
changerait ce que le programme OBSERVE, donc la mesure : c'est exactement ce qu'il ne
fallait pas faire.

**La preuve, sur le seul programme de la pyramide qui formate vraiment une disquette.** Le
test F du diagnostic MegaSTE écrit sur A *et* B. Sans l'option, les deux fichiers changent
de md5. Avec, ils sont **intacts** — et le dump série est **byte-identique** à celui du run
qui écrivait : 11 Pass, 0 Fail, « Q Tests Completed », « No VME board ». La machine invitée
n'a rien vu. Contre-épreuve à l'échelle du corpus : les 23 étalons passent avec l'option,
tous à 0 px.

**Deux garde-fous, et le vrai est dans `full`.** `run_megaste_diag.py` passe désormais
`--disk-ro` et **échoue** si une image sacrificielle a bougé d'un octet (vérifié en le
déclenchant : option retirée → « ÉCHEC A14 : sacA.st a été MODIFIÉ », code 1). Les copies
sacrificielles restent : ceinture ET bretelles, elles couvrent les chemins d'écriture hôte
que `--disk-ro` ne couvre pas. `run_etalons.py` passe l'option sur toutes ses captures. Au
palier `fast`, `check_headless_options.py` ne vérifie que l'existence et l'annonce de
l'option — et le dit : aucun programme invité de ce palier n'écrit sur disquette, la preuve
de bout en bout ne peut pas y vivre.

⚠ Hors périmètre, assumé et écrit : les images **ACSI** (`--acsi`, `--sd1/2`) et le disque
**GEMDOS** (`--gemdos`) écrivent toujours sur l'hôte. Les protéger demanderait un overlay
copie-sur-écriture, pas un interrupteur.

Palier `full` vert.

## A16b — le segfault du chantier V3 : un invariant rompu par `replayGlue`, pas un défaut du selftest (2026-08-28)

`NEOST_LINELEN_ATTR=1` faisait SEGFAULTER `--glue-selftest` — sans une ligne de sortie,
code 139. Le TODO portait l'hypothèse : « probable : `glueLineStart_` vide/désynchronisé
dans le selftest ». Elle était juste, et le sanitizer la confirme **à la ligne près** :

    runtime error: reference binding to null pointer of type 'long long'
    AddressSanitizer: SEGV on unknown address 0x000000000000 (READ)
      #0 Shifter::liveGlueCatchUp(int)   Shifter.cpp:537
      #1 Shifter::liveLineDisplayed(int) Shifter.cpp:1259
      #2 Shifter::glueSelfTest()         Shifter.cpp:2219

**Mais le défaut n'était pas dans le selftest.** `glueLineStart_` — l'échelle des débuts
de ligne réels, le cœur du canal V3 — doit TOUJOURS avoir la taille de `glueLines_` :
`liveGlueCatchUp` l'indexe sans garde, en s'appuyant dessus, et `Shifter::serialize`
revalide déjà l'invariant au chargement d'un save-state. Or **seul `beginFrame`** le
tenait. `replayGlue`, qui redimensionne `glueLines_` aussi, le rompait :

- le glue-selftest appelle `replayGlue()` SANS `beginFrame()` — `glueLineStart_` restait
  **vide**, `data()` valait `nullptr`, et le premier `liveLineDisplayed()` du test 4bis
  déréférençait zéro. Crash garanti ;
- et **en production**, silencieusement : le commentaire de `serialize` admet lui-même que
  `replayGlue()` peut redimensionner `glueLines_` en cours de trame (lpf changé) — dans ce
  cas `glueLineStart_` restait plus COURT et les lectures live sortaient du tas. Un bug de
  mémoire, pas une bizarrerie d'auto-test.

Correctif d'une ligne utile dans `replayGlue` : `resize` (pas `assign` — les débuts de
ligne calculés par le passage LIVE de la trame en cours sont conservés, seules les lignes
nouvelles sont mises à zéro). Vérifié sous ASan+UBSan : plus une seule erreur, ni sur
l'auto-test ni sur 300 trames de No Cooper et Cuddly Demos avec le verrou armé.

**Le garde-fou : `glue_selftest_attr`.** Un chemin opt-in que personne n'exécute pourrit —
celui-ci segfautait depuis des semaines sans qu'aucun palier ne PUISSE le voir, puisque
tous tournent avec le verrou à OFF. Le manifeste accepte désormais un champ `env` pour
rejouer un auto-test sous un verrou d'émulation ; la nouvelle entrée rejoue les 39
assertions de la machine Glue avec `NEOST_LINELEN_ATTR=1`, pour ~0,1 s. Fil-piège vérifié
en le déclenchant : correctif retiré, rebuild, le runner rend
« ÉCHEC glue_selftest_attr (exit -11) » et sort 1.

**Ce que ça ne prouve PAS.** Le palier `full` est vert *avec le verrou armé* — 23 étalons,
tous à 0 px. C'est une **non-régression du canal**, pas un feu vert : **aucun étalon
n'exerce la géométrie mi-trame 50↔60 Hz** que V3 vise (priorité n°1 des divergences).
Promouvoir le verrou sur cette base serait exactement le pari que le § « Garde-fous du
plan » interdit. Le prochain pas réel est un étalon qui bascule la fréquence EN COURS DE
TRAME — généré ou calé à l'oracle.

Palier `full` vert, avec et sans le verrou.

**Trouvé en validant ce correctif — le banc de débit criait au loup.** Un `--tier full`
de contrôle a rendu `blitter/boot = 0,604 (réf 0,888, −32,0 %)` → ÉCHEC ; deux passages
isolés du MÊME binaire, aussitôt après, donnaient **−2,4 %** et **−6,8 %**, et le palier
relancé au repos **−2,6 %**. La machine bâtissait un oracle Hatari en parallèle. Le banc
mesure ses charges SÉQUENTIELLEMENT : une bouffée de charge qui couvre une charge mais pas
l'étalon de vitesse fausse le ratio, et le « meilleur de REPS » n'y peut rien si la
bouffée dure plus longtemps que les REPS. Le message d'échec disait déjà « relancer avant
de conclure » — il le disait à l'humain, et la CI, elle, rougissait. `run_perfbench.py`
fait désormais une **seconde passe complète avant de rougir** et n'échoue que sur les
ratios hors tolérance **aux deux passages** ; le surcoût n'est payé que dans le cas qui
allait échouer, et un vrai surcoût de chemin franchit les deux. C'est la leçon du
2026-08-25 sur les grandeurs dépendantes de la charge, appliquée à l'outil qui la mesure —
un garde-fou qui crie au loup finit désarmé.

## Tout ce qu'on livre est nommé, avec sa licence — et GLFW ne l'était nulle part (purge pas 5, 2026-08-28)

Cinquième pas du séquencement de la purge (§ BLOQUANT du `TODO.md`). L'item demandait de
compléter le tableau des composants tiers du README avec libmt32emu, stb_image, libslirp,
SDL2 et les TOS Atari. En le faisant, il en manquait un **sixième que personne n'avait
listé** : **GLFW**. Il est compilé en statique dans le binaire macOS (tag 3.4, bâti par
`packaging/macos/package_macos.sh`) et Windows (MinGW-w64), et embarqué en `.so` dans
l'AppImage — donc présent dans TOUS les paquets de bureau — et il n'apparaissait ni au
README, ni dans le `THIRD-PARTY.txt` qui accompagne chaque paquet.

**Les deux documents sont désormais complets et cohérents** : Moira, Dear ImGui,
miniaudio, **GLFW**, **libmt32emu 2.8.3** (LGPL 2.1+, *lié statiquement*), **stb_image
v2.30**, **SDL2 2.30.9** (paquet Android), EmuTOS, DejaVu / Font Awesome, plus la mention
⚠ des TOS Atari que les paquets de bureau redistribuent encore par défaut. La note LGPL
est explicite sur ce qu'elle impose ici : le lien statique est permis tant que le
destinataire peut recompiler contre une version modifiée — la GPL 3 du dépôt, qui publie
cette copie de Munt inchangée, y suffit. Au passage, le `THIRD-PARTY.txt` livré perd ses
deux appendices FRANÇAIS ajoutés après coup à un document anglais : ils rentrent dans le
corps du texte.

**Une licence corrigée** : le `CMakeLists.txt` annonçait « libslirp (LGPL 2.1+) ». Le
fichier `LICENSE` de la bibliothèque installée dit **BSD-3-Clause** (Danny Gasparovski,
1995-96). Corrigé — et le README précise ce que la CI disait déjà en commentaire :
libslirp est une dépendance de compilation **optionnelle et NON LIVRÉE**, les builds de
release sont faits sans elle.

**Le verrou : `tools/check_licenses.py`, au palier `fast`.** Huit jobs de CI vérifiaient
déjà que les *fichiers* de licence accompagnent chaque paquet ; aucun ne lisait leur
*contenu*, et c'est exactement là que l'omission se loge. Le contrôle dresse la liste des
composants livrés depuis les fichiers de build (`extern/<nom>` cité par le CMakeLists ou
par le paquet Android — `extern/hatari`, ni compilé ni redistribué, est explicitement
hors liste) et exige que chacun soit nommé, **avec une licence**, dans le README ET dans
le `THIRD-PARTY.txt`. Il cherche la licence sur TOUTES les lignes qui nomment le
composant, pas sur la première : la première version n'en regardait qu'une et criait à
tort sur Moira et GLFW, cités plus haut en prose — un contrôle qui crie à tort finit
désarmé. Fil-piège vérifié en le déclenchant (ligne GLFW retirée du README → sortie 1 avec
le motif exact). Ce qu'il ne sait pas voir, et qui reste à relire à la main : les
bibliothèques que `linuxdeploy` embarque toute seule dans l'AppImage.

Palier `full` vert. Il reste au séquencement les pas **3** (la purge et la réécriture
d'historique) et **4** (basculer le défaut des paquets sur `NEOST_PACKAGE_NO_ATARI_TOS=1`)
— les deux sont des décisions de mainteneur, pas du travail technique en attente.

## Le palier `fast` ne dépend plus d'aucun fichier propriétaire, et un SKIP ne peut plus se cacher dans le vert (purge pas 2, 2026-08-28)

Deuxième pas du séquencement de la purge (§ BLOQUANT du `TODO.md`), dans la foulée
d'A10. Trois sous-suites du palier `fast` seraient tombées en **rouge dur** le jour où
les TOS Atari quittent le dépôt — la politique « ROM absente = SKIP recensé » de
`run_etalons.py` ne les couvrait pas. C'est réglé de deux façons, selon ce que chacune
peut faire.

**Deux migrent, et ça ne change rien à ce qu'elles mesurent.** `run_selftests.py`
(`diag_cart`) et `run_cyclebench.py` passent de `tos102uk` à `etos192fr`. Leurs deux
programmes prennent la main **avant le TOS** — cartouche diagnostic $FA52235F pour l'un,
cartouche bench pour l'autre — donc la ROM ne sert qu'à construire la machine. Vérifié
plutôt que supposé : le dump série de `diag_cart` est **identique octet pour octet** sous
`tos102uk` (50 Hz), `etos192fr` (50 Hz) et `etos192us` (60 Hz) — 4 verdicts PASS, mêmes
lignes ; et le golden `tests/reference/cyclebench.json`, posé sous `tos102uk`, **passe tel
quel** sous EmuTOS avec sa tolérance de 0 cycle (il n'a PAS été régénéré — c'est ce qui
fait la preuve). `etos192fr` a été retenu pour avoir la même fréquence de balayage que la
ROM qu'il remplace : la bascule ne change rien, même hors des chemins exercés.

**Une ne peut pas, et on dit pourquoi.** `run_midi_sequencer.py` dépend de DEUX fichiers
non redistribuables : le TOS 1.04 FR et **Cubase Lite** (Steinberg, 33 fichiers suivis par
git — désormais listés dans le tableau du § BLOQUANT, chiffre gardé par
`check_doc_claims.py`). Migrer la ROM ne suffirait pas, et ne marcherait pas : le scénario
repose sur l'auto-lancement `#Z` de `DESKTOP.INF` (« Install Application » du TOS 1.04),
qu'EmuTOS n'honore pas — il lit `EMUDESK.INF`. Mesuré : sous `etos192fr`, C: est bien
monté, mais Cubase ne démarre pas et **0 octet MIDI** sort. Elle applique donc la
politique de SKIP recensé.

**Convention posée : le code de sortie 77 = « sauté, recensé ».** Ni 0 ni 1.
`run_selftests.py`, `run_midi_sequencer.py` et `run_megaste_diag.py` le rendent quand il
leur manque une donnée non redistribuable, et `run_all.py` le distingue : le bilan liste
les étapes qui n'ont RIEN vérifié et se termine par « TOUS LES PALIERS OK — **COUVERTURE
AMPUTÉE** ». Avant, ces suites sortaient 0 : le SKIP du diagnostic MegaSTE, par exemple,
s'imprimait au milieu de centaines de lignes puis disparaissait sous un « TOUS LES PALIERS
OK » plein. C'est le « vert creux » de l'audit, appliqué à l'orchestrateur lui-même. Les
deux chemins de SKIP ont été exercés pour de vrai (ROM pointée sur un fichier inexistant),
seuls puis ensemble : sortie 77, bilan amputé, code de retour global 0.

**Et un verrou pour que ça ne revienne pas.** `run_all.py` relit, au démarrage, le CODE
des outils que le palier `fast` lance (commentaires ignorés — ils racontent l'histoire,
ils n'ouvrent pas de fichier) et les ROM passées en argument : un `roms/tos*.img` codé en
dur fait sortir 2 avec le `fichier:ligne`. Un outil garde le droit de nommer un fichier
propriétaire s'il porte la constante `EXIT_SKIPPED` — c'est-à-dire s'il sait s'en passer.
Fil-piège vérifié en le déclenchant : remettre `tos102uk` dans `run_cyclebench.py` est
attrapé à la ligne près. Ce couplage codé en dur est exactement ce qui rendait le nettoyage
juridique « impossible sans casser la CI » ; il ne peut plus se reformer en silence.

Palier `full` vert (1 min 40).

## Trois démos étalons quittent les ROM Atari — A10 à moitié soldé, l'autre moitié réfutée (2026-08-28)

Le § BLOQUANT du `TODO.md` fait d'**A10** le premier pas de la purge : tant que le filet
pixel dépend de ROM propriétaires, purger ampute le filet. Sept étalons étaient concernés.

**Trois migrés sur `etos192fr` (EmuTOS 192 Ko, PAL), référence commise INCHANGÉE :**
`cuddly_demos` (`--frames` 3500 → 3655), `nocooper` (6802 → 6932), `nocooper_greetings`
(29500 → 29700). Contrairement aux 4 étalons à disque généré migrés le 2026-08-19, ces
démos ne bootent PAS d'un secteur autonome (celui de `nocooper.msa`/`cuddly_demos.msa` est
chargé par le TOS) — mais l'image n'en dépend pas davantage : **seule la durée du boot
change**, donc la numérotation des trames. Ce n'est pas supposé, c'est mesuré : la capture
NeoST sous EmuTOS est **byte-identique** (0 px / 114816, crop `buffer_noled`) à la
référence oracle Hatari posée sous TOS 1.02. Contre-épreuve à l'oracle sur `cuddly_demos` :
Hatari + EmuTOS rend la même image (trame Hatari 3720 ↔ trame NeoST 3654 de ce run) —
NeoST et Hatari restent byte-exacts sur cette démo, ROM libre comprise. Et
`nocooper_greetings` retombe aussi à 0 px de l'oracle ARCHIVÉ (`nocooper_greetings_oracle.png`),
pas seulement de sa self-capture.

**Méthode du recalage** (à réutiliser, elle a coûté la moitié du chantier) : balayer les
trames à **pas 1** et retenir CELLE qui est à 0 px, **jamais la moins pire**. Sur ces
écrans animés le voisinage n'est pas une pente douce : la trame suivante est déjà à
7 548 px (`cuddly_demos`) ou 19 069 px (`nocooper`). Un balayage à pas 20 — le premier
essai — ne voyait qu'un plateau à ~15 % et concluait à tort « la démo ne rend pas pareil ».
Corollaire : `--frames N --screenshot` capture la trame **N-1** de `--shot-every`
(convention déjà présente dans le manifeste : `frames: 1200, frame: 1199`) ; le vérifier
d'abord évite de chercher un décalage qui n'existe pas.

**Les 3 étalons Spectrum 512 ne migreront PAS — réfuté à l'oracle, ne pas retenter.** La
cause est enfin nommée : `spectrum_512_auto_diapo.st` **n'a pas de secteur de boot
exécutable** (somme des 256 mots = $FB35, pas $1234) ; la diapo est lancée par le dossier
`AUTO` (`SYNC.PRG` + `SPSLIDE8.PRG`). Sous EmuTOS le programme AUTO démarre (écran noir,
glyphes rouges illisibles vers la trame 350) puis abandonne, et le bureau GEM apparaît —
écran figé de la trame 600 à la fin. Réflexe « vérifier la ROM avant de déclarer un bug »
appliqué : **Hatari + `etos192fr` rend le même bureau** (22 px d'écart, tous dans la bande
de la LED disquette d'Hatari — donc le bureau EmuTOS de NeoST est lui-même byte-exact vs
l'oracle, mesure incidente). `etos256fr` échoue identiquement. `docs/TEST_SOFTWARE.md`
l'affirmait déjà depuis le 2026-08-19 sans la preuve ni la cause ; le `TODO.md`, lui,
comptait encore ces trois-là parmi les migrables.

**Bilan chiffré** (recompté, gardé par `check_doc_claims.py`) : **11 étalons pixel sur 15**
survivent au retrait des TOS Atari, contre 8 la veille. Reste `union_demo` (disquette
absente du dépôt, donc non testable) et les 3 spec512, qui deviendront des SKIP recensés
le jour de la purge — à assumer, ou à racheter par un étalon spec512 **généré** (secteur de
boot autonome écrivant la palette en cours de ligne, esprit `make_overscan_test.py`).

**LE PRIX, mesuré et assumé** — « justesse validée, coût ignoré » est déjà au journal
comme erreur de méthode : le palier pixel passe de **46 s à 50 s** de mur d'horloge
(`run_etalons.py` complet, 2 runs de chaque côté, poste au repos, A/B sur le même arbre :
46,2 / 46,5 s → 50,0 / 50,3 s). Le mur reste `nocooper_greetings`, qui passe de **41,3 à
45,1 s** — dont 0,7 % viennent des 200 trames ajoutées, le reste (~8 %) du fait que NeoST
émule cette démo un peu plus lentement sous EmuTOS que sous TOS 1.02, sans qu'un pixel
change. 4 secondes pour un filet qui survit à la purge : c'est acheté.

⚠ **Et la mesure a d'abord menti** — la leçon du 2026-08-25 (« un seuil absolu sur une
grandeur dépendante de la CHARGE ») s'est re-jouée ici en direct : les premiers relevés,
pris pendant que la machine bâtissait un oracle Hatari et convertissait 500 PNG, donnaient
« 46 s → 90 s » et « 43 s → 63 s », soit un surcoût **onze fois** trop gros. Le chiffre
n'est devenu vrai qu'une fois les deux côtés mesurés au repos, en alternance, deux fois
chacun. Une mesure de durée sans description de la charge n'est pas une mesure.

**Bonus NON acquis, et c'est écrit** : raccourcir `nocooper_greetings` (il borne à lui seul
le mur du palier pixel). Trois tentatives mesurées : espaces resserrés à 2 000 puis à 600
trames d'intervalle → l'écran greetings n'est **jamais** atteint (au mieux 24 508 px) ;
aucun espace du tout → pas davantage (la démo plafonne sur un autre écran). Et décaler les
5 espaces de +141 trames ne change RIEN à l'arrivée (greetings toujours à 29 610) : la
durée de la dernière partie ne dépend pas d'eux. La démo joue ses parties à son rythme
(l'écran change sans touche aux trames 2 000, 2 800, 3 700…) et un espace anticipé n'est
pas pris. Trancher demande de savoir QUAND la démo relit le clavier ; re-tirer un
calendrier au hasard ne tranchera rien.

## Second ménage du TODO : le journal de la journée part d'ici, le TODO redevient une liste d'OUVERT (2026-08-27)

La journée d'audit + P1 + P2 avait redéposé dans le TODO ce qu'elle venait d'y
enlever : blocs « ✅ SOLDÉ » (P1/A16-A24, A25-A27), récit du filet GUI dans A9,
narratifs de clôture beam-sync dans deux sections. Tout le clos est ICI (entrées
datées ci-dessous) ; le TODO repasse de 411 à 363 lignes et ne porte plus que :

- le § BLOQUANT RELEASE (décision de mainteneur, séquencement en 5 pas) ;
- les items ouverts **A3, A9-A15, A16b, A28-A37** — la numérotation A*n* reste
  continue, LES TROUS SONT DU TRAVAIL FAIT (le TODO le dit désormais en une ligne
  au lieu de re-raconter chaque clôture) ;
- le catalogue (1 bug + 2 suivis), les divergences restantes (§ Divergences et
  § Précision cycle FUSIONNÉS — les deux ne faisaient plus que pointer l'un vers
  l'autre autour du même restant), et la roadmap par sous-système élaguée
  (dates de contexte devenues inutiles retirées, « la pyramide est en place »
  remplacé par un renvoi CLAUDE.md/DEV.md pour ne pas dupliquer des chiffres
  qui bougent).

## La boucle rapide voit des pixels, le palier pixel tourne en parallèle (A27, 2026-08-27)

- **`run_etalons.py --jobs`** (défaut auto = min(4, cpus)) : les étalons machine sont
  indépendants — chacun tourne dans son processus, sortie bufferisée et rejouée dans
  l'ordre du manifeste, listes de SKIP re-fusionnées (le parallélisme ne doit pas
  avaler un recensement). Séquentiel forcé avec `--oracle`/`--update-ref` ; les
  générateurs de disques sont appelés AVANT le pool. Mesuré : palier pixel **66 s →
  46 s**, borné par le seul `nocooper_greetings` (~46 s) — le prochain gain est le
  raccourcissement de CET étalon, pas davantage de parallélisme.
- **Le palier `fast` n'est plus aveugle au rendu** : 4 étalons pixel courts
  (`overscan_top`, `trace_odd`, `scroll_8264`, `blitter_timer` — bordures Glue,
  exceptions CPU, scroll STE, blitter/ordonnanceur), tous sur ROM EmuTOS libre
  (prêt-à-purge). `fast` complet : **~12 s** (boot GUI, STX et pixels inclus) —
  chiffre mis à jour partout (`CLAUDE.md`, `TODO.md`, `TEST_SOFTWARE.md`), et
  `CLAUDE.md` précise que ces 4 pixels sont un garde-fou, PAS une couverture :
  « avant de conclure sur le rendu, `--tier full` » reste la règle.

## L'OBJECTIF est gardé par une machine + les chiffres de la doc se recomptent (A25 + A26, 2026-08-27)

**A25 — la suite Q du diagnostic MegaSTE est rejouée à chaque palier `full`.** Le 12/12
qui a déclaré l'objectif atteint était une validation MANUELLE, non gardée — une
régression MegaSTE (SCU, SCC, DMA, RTC…) serait restée invisible de toute la pyramide.
`tools/run_megaste_diag.py` (~14 s) rejoue la recette — redécouverte au banc, la session
d'origine ne l'avait pas consignée : menu du diag à l'écran avant la trame 300, « Q » +
Return à 320 (scancodes `10,90,1c,9c`), `--loopback-at 330` (APRÈS l'injection datée,
leçon OUTIL-1), `--dma-fixture`, `--fastfdc`, fin de suite mesurée entre les trames
5000 et 6500 → 8000 de marge, disquettes A ET B sacrificielles (le test F formate,
piège A14). Verdict série STRICT : exactement 11 « Pass » (R,O,M,T,D,I,L,P,F×2,Y) +
« No VME board » (fidèle) + « Q Tests Completed » + zéro « Fail » — le leurre « No
loopback connector » documenté dans l'en-tête. Dépendances Atari (TOS 2.06 + cartouche)
absentes → **SKIP recensé**, jamais un faux vert ; c'est pourquoi l'étape vit dans
`full`, jamais dans `fast` (prêt-à-purge). Au passage, mesuré : sur **EmuTOS** la suite
rend 11/12 — le test O échoue LÉGITIMEMENT (CRC EmuTOS hors table Atari), d'où le choix
du TOS d'époque.

**A26 — `check_doc_claims.py` : les ancres gardaient les symboles, ceci garde les
CHIFFRES.** Neuf affirmations vérifiées contre leur source de vérité recalculée
(git ls-files, etalons.json, wc -l) ; motif introuvable = échec aussi (une reformulation
ne désarme pas le contrôle en silence). Au palier `fast`. **Il a attrapé une dérive à
son premier run** : `main.cpp` annoncé 5 017 lignes, recompté 4 814 (l'extraction A21
du matin même). Passe de péremption faite dans la foulée : le `_comment` d'`etalons.json`
recompté (15 étalons, plus 12 ; le MegaSTE n'est plus « couvert par rien ») ;
`CYCLE_ACCURACY.md` §4 réécrit (le beam-sync y était encore « le chantier ouvert » avec
le texte du 2026-06-18 — section remplacée par le récit de clôture) ; la borne MFP
« ≤ 1 instruction » corrigée en « 157 cycles mesurés » dans le résumé de
`HATARI_DIVERGENCES.md` (le détail, plus bas dans le même fichier, était déjà juste) ;
et `MOIRA_WINUAE_CONVERGENCE.md` reçoit un bloc **« ÉTAT COURANT »** daté en tête —
chantier CLOS, valeurs en vigueur (read −6 / write +2, PAR PAIRE), plan §8 exécuté —
pour que l'état ne s'obtienne plus qu'en lisant 700 lignes de journal dans l'ordre.

## Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)

Chaque item validé au palier `full` (15 étalons pixel + cycle-bench à tolérance zéro),
TOUS LES PALIERS OK en fin de passe.

- **A16 — `NEOST_LINELEN` tranché, et le tranchage a instruit un bug.** L'hybride
  Machine-ON/Shifter-OFF n'était pas un choix : le basculement du défaut à ON
  (tranchage WS3 du 2026-07-08) avait oublié les quatre sites Shifter. Tenté :
  unifier à ON → le glue-selftest **SEGFAULTE** — et il segfaultait déjà sur le code
  d'avant via la recette d'A/B documentée `NEOST_LINELEN=1`. Verdict : ce sont DEUX
  fonctionnalités — le canal Machine validé garde `NEOST_LINELEN` (ON, =0 pour
  l'A/B, lecteur unique `Shifter::lineLenEnv`), l'attribution expérimentale V3 passe
  sur `NEOST_LINELEN_ATTR` (OFF) avec son segfault consigné (**A16b** au TODO).
  Poser `NEOST_LINELEN=1` pour un A/B n'arme plus un chemin non validé.
- **A17** — version de save-state en constante unique (`kStateVersion`) ; le message
  de rejet annonçait « writes v16 » pour un build qui écrit v17.
- **A18** — `run_timed()` (verdict 124, façon timeout(1)) sur les ~15 appels à
  l'émulateur des 5 runners : un 68000 qui boucle ne consommera plus les 45 min du
  job CI sans diagnostic. Budgets par nature d'étape (selftest 300 s, pixel 900 s,
  oracle 1800 s).
- **A19** — les selftests de `run_all.py` sont sélectionnés **par type** depuis
  `etalons.json` (fin de la liste d'IDs en dur) : l'orphelin `serloop_selftest` est
  branché (il passe), et un selftest ajouté au manifeste est exécuté d'office.
- **A20** — `stx_writetrack_test` sort d'`EXCLUDE_FROM_ALL` et entre au palier
  `fast`, sur une image STX **FORGÉE** en mémoire (l'ancien défaut — Rick Dangerous
  cracké — n'existait même plus dans le dépôt : le test était doublement mort).
  ⚠ piège évité : ses `assert()` seraient vidés par le -DNDEBUG du profil Release —
  `-UNDEBUG` forcé sur la cible.
- **A21** — le clavier vit dans `gui/StKeys`, module PARTAGÉ bureau/web (même
  recette qu'`AudioMix`) : le navigateur récupère le pavé numérique, Undo, Help et
  le keymap international (AZERTY sous TOS FR tapait en QWERTY), et le pays TOS est
  armé au boot ET au changement de ROM côté web.
- **A22** — `--from-cfg` appelle `parseConfigLine` (le lecteur du GUI) : plus de
  liste de clés à tenir à jour, la classe de bug qui a récidivé deux fois est fermée.
  Sentinelles sur machine/mem/cpu (défaut headless Ste ≠ défaut Config st).
- **A23** — `Bus::stealBusCycles` : la primitive unique du vol de cycles bus
  (l'invariant « MÊME QUE BL3 » vivait recopié dans `Blitter::billCycles` et
  `Fdc::billDmaCycles`). Cycle-bench inchangé au cycle près.
- **A24** — les 14 clés `crt_*` de `neost.cfg` sont bornées NaN+clamp aux plages de
  `CrtParams.h` (la leçon `volume=nan` appliquée au bloc voisin), `crt_mask=` borné
  0..3.
- **Boot GUI dans run_all (A9a)** : 400 trames EmuTOS + capture non uniforme à
  chaque palier quand un affichage existe (sauté ET DIT sinon) — `build/neost`
  n'était couvert localement par rien. `--run-frames` est devenu un vrai mode
  harnais : gel CENTRAL de `saveConfig` (6 appelants, dont la résolution MIDI qui
  réécrivait `midi_out_port=0` depuis un contexte sandboxé) + `imgui.ini` ni lu ni
  écrit — constaté avant la garde : le boot GUI de test écrasait `rom=`/`rtc=` du
  poste de dev.

Note de véracité : l'audit annonçait le palier fast « périmé d'un facteur ~5 »
(15-20 s) — la mesure donne **4,8 s**. C'est le chiffre mesuré qui fait foi partout.

## Audit d'architecture quatre dimensions + grand ménage du TODO (2026-08-27)

Quatre audits indépendants (cœur, frontends, tests/CI, fidélité/docs/gouvernance) menés sur
l'arbre au commit `ee617e4`, croisés avec des vérifications directes (build propre, palier
`fast` vert en 4,8 s, `git ls-files` recompté). Bilan d'ensemble : **~6,5/10** — fidélité
d'émulation 8,5 (zéro divergence Hatari de sévérité haute ouverte, vérifiée entrée par
entrée), sécurité des parseurs 8,5, headless 8, modèle temporel 7,5, save-state 7,
documentation 6,5, tests/CI 6, cœur 6, frontends GUI 4, **gouvernance juridique 3** (le
§ BLOQUANT du TODO). Le fil conducteur, écrit dans `gui/AppConfig.hpp` par le projet
lui-même : *ce qui est testable est bon, ce qui ne l'est pas dérive.*

**Trouvailles neuves versées au TODO en items A16-A37** (plan de correction P1/P2/P3),
dont les plus notables :
- `NEOST_LINELEN` a **deux défauts contradictoires** (`Machine.cpp` : `true` ;
  4 sites `Shifter.cpp` : `false`) — l'hybride que le commentaire d'en-tête de
  `Shifter.cpp` dénonce existe en production, dans l'autre sens (A16) ;
- `serloop_selftest` est **orphelin** : la liste d'IDs codée en dur de `run_all.py` ne
  l'exécute dans aucun palier, et rien ne peut le signaler (A19) ;
- `tests/stx_writetrack_test.cpp` est du code de test **mort** (`EXCLUDE_FROM_ALL`,
  jamais compilé) alors que le parseur STX n'a aucun autre test (A20) ;
- le clavier du frontend **web** est amputé (pavé numérique, Undo, Help, clavier
  international absents — copie partielle du keymap de `main.cpp`) (A21) ;
- le message de rejet des save-states annonce « writes v16 » alors que le build écrit
  v17 — la constante vit en double (A17) ;
- la validation MegaSTE 12/12 est **manuelle et non gardée** — aucun étalon ne couvre
  MegaST/MegaSTE/TOS 2.06, `etalons.json` l'avoue lui-même (A25) ;
- le servo audio et la boucle de cadence existent en **trois copies** (GUI/web/android),
  `kCpuHz` en quatre (A28) ; `--from-cfg` relit `neost.cfg` par une copie qui a déjà
  divergé deux fois (A22) ;
- le pin upstream de Moira n'est écrit **nulle part** dans `extern/moira/NEOST_VENDOR.md`
  et le `Cputester/` a été élagué : le fork n'est ni rebasable ni re-validable (A35).

**Grand ménage du TODO** (482 → 444 lignes : ~160 lignes de clos/périmé retirées, le plan
A16-A37 ajouté ; ne reste que l'OUVERT) :
- **Retiré car clos et déjà consigné ici** : les chroniques Slirp/Little Snitch, fenêtres
  EtherNEC ROM3/ROM4 et CAB/theoldnet (entrées du 2026-08-27 ci-dessous, recettes
  incluses) ; les items barrés SCSI-NCR5380/NVRAM/ROM TOS MegaSTE (entrée « MegaSTE au
  banc ») ; la matrice MegaSTE validée (seul le reste DD/HD × cache demeure).
- **Affirmations périmées corrigées** (constat de l'audit : la doc dérive là où
  `check_doc_anchors.py` ne regarde pas — les chiffres) : « beam-sync casse EL/Cuddly/SHO »
  retiré de la priorité n°1 (chantier **clos** depuis les passes du 2026-07-09 et du
  2026-08-06 — EL 12402/12402, Cuddly 250/250, SHO résolu ; le TODO l'affichait encore
  comme front actif sept semaines plus tard) ; « 44 ROM » → **37** ; « 6 étalons sur 13 »
  → **8 sur 15** ; `wasm/index.data` retiré du § BLOQUANT (plus suivi depuis le
  2026-08-23) ; `main.cpp` « 4 980 » → **5 017** lignes ; borne MFP « ≤ 1 instruction »
  → **157 cycles mesurés** ; palier fast « ~3 s (2026-08-19) » → **4,8 s (mesuré
  2026-08-27)** — également corrigé dans `docs/TEST_SOFTWARE.md`. Restent
  `docs/CYCLE_ACCURACY.md` §4 et `docs/MOIRA_WINUAE_CONVERGENCE.md` (journal par
  accrétion) : c'est l'item **A26**, avec un `check_doc_claims.py` à créer sur le modèle
  des ancres.
- **Archivé ici — les deux erreurs de méthode du 2026-08-25** (retirées du TODO, à ne pas
  recommettre) : (1) *un seuil absolu sur une grandeur dépendante de la charge* — `timer
  IRQ max lateness` avait été inscrit comme sonde « doit rester à 132 » ; faux (147, 156,
  157, 163 relevés ailleurs) — cette métrique se compare à charge identique, jamais à un
  seuil : un faux garde-fou coûte plus cher qu'aucun garde-fou ; (2) *justesse validée,
  coût ignoré* — BL4 validé au pixel sans aucune mesure de débit alors qu'il multiplie
  les appels au dispatch (coût mesuré nul a posteriori par le perfbench).

## LE MEGASTE AU BANC FIELD SERVICE — suite Q 12/12, l'objectif de tête du TODO est ATTEINT (2026-08-27)

L'objectif déclaré en tête du `TODO.md` (« émuler proprement un MegaSTE ») listait trois
manquants : SCSI/NCR5380, TOS 2.05/2.06, NVRAM. Bilan du chantier : **les trois étaient
soit déjà faits, soit des idées fausses** — et la validation a débusqué deux vrais bugs
(un d'outillage, un d'émulation SCC) qui font passer la suite Q du diagnostic Atari.

**Les trois « manquants » du TODO, tranchés :**
- **SCSI/NCR5380 : le MegaSTE n'en a PAS.** Le 5380 est du TT/Falcon ; le disque interne
  du MegaSTE passe par un **pont ACSI-SCSI** (carte type Megafile) sur le bus ACSI — que
  NeoST émule déjà. Concordance triple : Hatari ne câble le 5380 que sur TT
  (`ioMemTabTT.c`) et Falcon (`hdc.c`), EmuTOS (`bios/scsi.c`) ne connaît que TT/Falcon,
  et l'Atari Wiki l'écrit noir sur blanc (« the Mega STE has no full-featured SCSI bus —
  only ACSI/DMA »). L'item du TODO reclassé TT-only, hors périmètre.
- **TOS 2.05 et 2.06 bootent au bureau** sur `--machine megaste` (US 60 Hz et FR 50 Hz,
  1/2/4 Mo), EmuTOS 256 aussi, et une image ACSI se monte en C:. ⚠ Recette : TOS 2.x
  attend une TOUCHE après son test mémoire (`--scancode-at N "39,b9"`), déjà consigné.
- **NVRAM : n'existe pas sur MegaSTE** (c'est le TT/Falcon, MC146818). TOS 2.06 boote
  sans — l'item se clôt par vérification.

**Suite Q du `MegaSTE_Diagnostic_v1.5` (TOS 2.06, toutes fixtures) : 12/12.**
R RAM, O ROM, M MIDI, S RS232, T MFP/Glue/Video, **D DMA Port**, I SCC, L RTC, F
disquettes A+B (DS, format/écriture/lecture), P Printer/Joy, Y blitter long : **Pass** ;
V : « No VME board » (fidèle — Hatari n'émule pas le VME). L'exerciseur **J (Hard Disk
W/R) tourne propre** sur une image ≥ ~21 Mo (il lit la LBA 40732 en supposant le disque
interne 48 Mo d'époque : sur une image de 16 Mo, son « Command error » est un CHECK
CONDITION légitime, pas un bug).

**Le boîtier de test DMA du kit Field Service est émulé** (`Fdc::setDmaFixture`,
`--dma-fixture`, OFF par défaut — Hatari ne l'a pas : sans lui, D échoue pareil ici et
chez l'oracle). Protocole décodé du test D lui-même : c'est une cible ACSI de banc à
**UN octet de commande** — `((count-1)<<6) | opcode`, opcode **$10** = le boîtier AVALE
count×512 octets (RAM→port), **$08** = il les REND — transfert immédiat, compteur de
secteurs décompté à ZÉRO, adresse DMA avancée, IRQ GPIP5 (le test vérifie ces trois
points : D0 time-out / D1 count / D3 status, puis compare les données, D2). Piège
d'implémentation payé : les bits 7-6 de l'octet ne sont PAS une cible ACSI — filtrer
sur `(v>>5)==0` rejetait `$D0` (count=4) et rendait un D0 time-out en phase 3.

**Vrai bug d'outillage (classe OUTIL-1) : `--loopback` était IGNORÉ avec les injections
datées.** Le branchement des connecteurs ne vivait que dans le chemin `--keys` ; avec
`--keys-at`/`--scancode-at`, les tests S/M/P concluaient « No loopback connector » à tort.
Corrigé (branchement après la DERNIÈRE injection datée) + nouvelle option **`--loopback-at
N`** pour les recettes où le test démarre sitôt le Return avalé.

**Le « No loopback connector » du dump série est un LEURRE** — et il avait déjà coûté une
enquête (commit du 2026-08-25 : « la détection exige encore autre chose que je n'ai pas
identifié »). Réponse : la routine série du diag ÉMET LE MESSAGE D'ERREUR COMME DONNÉES DE
SONDE (chaque caractère transmis doit revenir par le bouclage) ; la chaîne apparaît donc
dans `--serial-dump` même quand le test PASSE. Le verdict fiable est à l'ÉCRAN (« Pass »)
ou l'absence de « Fail at cycle » — jamais cette ligne-là.

**Vrai bug d'émulation : le SCC n'avait pas de prises de bouclage.** Le test I détecte
chaque prise (Port A, Port B, LAN) en émettant un **BREAK (WR5 bit4)** et en guettant
**RR0 bit7 (Break/Abort)** au retour, puis vérifie TxD→RxD, RTS→CTS, DTR→DCD et DTR→DSR
(/SYNC), et les IRQ ext-status. Implémenté dans `io/Scc` (`setLoopback`, fronts via la
machinerie `updateRR0` existante), branché par `--loopback`/`--loopback-at`, OFF par
défaut — étalons intacts. `Testing SCC : Pass`, les trois prises détectées.

**Piège A14 re-payé une fois de plus** : le test F du diag FORMATE la disquette A — un run
Q a modifié `disks/diskA.st` dans l'arbre git (restauré ; les recettes passent désormais
par des copies sacrificielles `--disk`/`--diskb`).

## « Impossible d'ouvrir un dossier sur C: » : c'était l'EMUDESK.INF, pas la souris ni l'ACSI (2026-08-27)

Symptôme (GUI, image ACSI `cab_hd.img` du chantier CAB) : les icônes de lecteur
s'ouvrent (double-clic, Return, File→Open), mais **aucun sous-dossier** ne s'ouvre —
l'icône se sélectionne et rien ne suit. Le TODO l'attribuait au double-clic trackpad
(souris relative) ; l'utilisateur a écarté cette piste : le même geste marche sur le
lecteur GEMDOS de Cubase. Reproduit en **headless** (`--mouse-at`, double-clic scripté)
→ ni souris GUI, ni ACSI : sur une image fraîche au contenu identique, tout s'ouvre.

**Bisection sur l'image elle-même** (résidents AUTO supprimés → pareil ; INF supprimé →
guéri) : le coupable est l'`EMUDESK.INF` **minimal** écrit à la main pendant la session
CAB — `#Z`/`#M`/`#T` sans les lignes **`#W`** (fenêtres du bureau). Sans `#W`, EmuDesk
ouvre les lecteurs dans une fenêtre dégénérée plein écran et **refuse toute navigation**
dans un sous-dossier. Correctif : INF **écrit par EmuTOS lui-même** (Options → Save
desktop, scripté à la souris en headless), ligne `#Z 01 C:\CAB\CAB.APP@` réinsérée avant
le bloc `#W`. Vérifié : dossiers ouvrables (C:\CAB, 45 items) ET autostart CAB intact.

Recettes payées : un `EMUDESK.INF` se termine en **CRLF** (un patch en `\n` fait
disparaître des icônes) ; « Save desktop » se confirme par **Return** (le clic scripté
sur OK n'a pas pris) ; le `DIRTEST.PRG` de la session précédente plantait de lui-même
(routine `puts` placée en tête du binaire → TOS démarre dedans) et n'avait donc jamais
testé l'ACSI. Au passage l'image quitte le scratchpad volatil pour `disks/cab_hd.img`
(gitignorée à l'unité comme la carte UltraSatan), `neost.cfg` mis à jour, sauvegarde
`cab_hd.img.bak` conservée à l'ancien emplacement.

## THEOLDNET.COM S'AFFICHE DANS CAB — un Atari ST émulé surfe en GUI (2026-08-27)

« Welcome To The Old Internet Again! » rendu dans **CAB 1.5** (freeware d'Alexander
Clauss) sur NeoST : TOS → STinG 1.26 → `ENEC.STX` → NE2000 émulée → NAT SLIRP →
Internet réel. Toute la session est scriptée (`--mouse-at`/`--scancode-at` GUI) :
boot ACSI (image `make_hd_image.py` avec AUTO STinG config-only + CAB + `CAB.OVL`
1.4401), autostart EmuDesk (`#Z`), dialogue Paths au sélecteur, clic du lien, rendu.

Le pare-feu applicatif du poste bloquant les sockets du binaire GUI non signé, la démo
passe par un chemin **100 % loopback côté hôte** : `tools/net_localdns.py` (DNS lié à
`0.0.0.0:53` — l'exemption macOS INADDR_ANY permet les ports bas sans root — répond
`10.0.2.2` pour tout nom existant) + `tools/net_gateway80.py` (passerelle transparente
`0.0.0.0:80`, routée par l'en-tête Host, pompe bidirectionnelle keep-alive). Côté ST le
DNS et le HTTP sont authentiques ; la sortie hôte part d'un python autorisé. Le chemin
DIRECT (sans aides) marche dès qu'une règle « any version » couvre le binaire.

Recettes payées pendant la traque (à ne pas repayer) :
- **Un clic en dernier token de `--mouse-at` n'est jamais relâché** (la relâche vient du
  token suivant) — les boutons GEM veulent un appui TENU : `1111` puis `.` ; un Return
  vaut le bouton par défaut ; les « champs » du dialogue Paths de CAB sont des
  boutons-sélecteurs, pas des champs texte ; le homing souris doit contourner la barre
  de menus (survol = menu ouvert).
- **Le cache de CAB persiste dans l'image ACSI entre les runs** : une entrée vide d'un
  échec précédent se re-sert en silence (« page blanche chargée ») — régénérer l'image.
- Le motif « 61 dup-ACKs » du headless n'était PAS une perte de trames (loopback :
  80 livraisons = 80 reçues, trace `rx-macdrop` muette) : le RTO TCP de STinG (1,5 s
  ÉMULÉES) expire avant le vrai réseau quand le headless court plus vite que le mur.
  En GUI temps réel, le problème n'existe pas.
- Chemins de l'OVL à éviter : `HTTP_PROXY` (ignoré ici), URL numérique + proxy
  (panic Line-F dans CAB).

## EtherNEC : les fenêtres ROM3/ROM4 étaient INVERSÉES — trouvé par la 1re session STinG réelle (2026-08-27)

Premier banc bout-en-bout « un ST émulé surfe » : disquette STinG 1.26 + `ENEC.STX`
générée par **`tools/make_sting_test.py`** — un PRG 68000 assemblé à la main (assembleur
maison de `make_usatan_test.py`) y joue le rôle du CPX : cookie `STiK` → `get_dftab` →
TPL/STX, IP/masque pokés dans le `PORT` « EtherNet », `on_port`, `load_routing_table`,
puis `resolve()` et GET HTTP en TCP, verdict recopié sur RS-232 (`--serial-dump`).

Ce banc a démasqué un **vrai bug NeoST** que tous les selftests rataient : les fenêtres
du protocole fil EtherNEC étaient **inversées** — NeoST lisait en `$FB0000` et écrivait
en `$FA0000`, le vrai pilote fait l'inverse (`BUSENEC.I` de l'auteur du montage :
`getBUS` lit via **/ROM4 = `$FA0000` + reg×512**, `putBUS` écrit par fausse lecture via
**/ROM3 = `$FB0000` + reg×512 + data×2**). Les selftests passaient car ils parlaient la
même convention inversée que l'émulation — un test qui partage ses constantes avec le
code testé ne teste pas le CONTRAT ; seul le logiciel d'époque le teste. Diagnostic en
escalier, consigné dans le banc : port up mais 0 trame → `ACTIVATE`/routes OK (TRUE, 1) →
file d'émission pleine avec « 180 octets émis » côté pilote (3 ARP de 60) et rien côté
carte → protocole fil. Au passage, le client STinG doit tourner en mode **user**
(les entrées d'API jouent avec le vecteur Privilege Violation).

Corrigé (swap des constantes `READ_BASE`/`WRITE_BASE` de `Ne2000.hpp`, noms /ROM3-/ROM4
redressés partout, `nubnic` de `make_usatan_test.py` mis au protocole réel + image SD
de test régénérée). Verdict final du banc, série à l'appui : **`DNS=138.197.157.224`,
`TCP connected`, `HTTP/1.1 200 OK` + `<title>The Old Net</title>` reçus DANS le ST** —
un Atari ST émulé, sous STinG et le pilote d'époque, a chargé une vraie page web à
travers le NAT SLIRP. L'objectif « un ST émulé surfe » est atteint en headless ;
restent CAB en GUI et la borne (cf. `TODO.md` § Réseau).

## Slirp : le « dernier pas » est clos — 5/5, le coupable était Little Snitch (2026-08-27)

Le FAIL « SORTIE REELLE : DNS » qui bloquait `NetBackendSlirp` depuis le 2026-08-22 n'était
**pas un bug NeoST**. Diagnostic par interposition DYLD (`sendto`/`recvfrom`/`poll` espionnés) :
le datagramme DNS **sort** (`sendto` = 31 octets vers 8.8.8.8:53, rc OK) mais `poll()` ne voit
jamais la réponse — et un **témoin de 30 lignes hors NeoST** (socket/sendto/poll nus) échoue à
l'identique pendant que `dig` (signé Apple) résout. Cause : **Little Snitch** jette
silencieusement l'UDP externe des binaires non signés ; une alerte en attente **gèle même le
`sendto` dans le noyau** (~2 min) jusqu'au verdict. Autoriser `build/neost-headless` → **5/5**.

Durci au passage :

- **4ᵉ vérification déterministe et HORS LIGNE** dans `--slirp-selftest` : boucle retour UDP
  loopback à travers le NAT (répondeur local éphémère, `10.0.2.2:port` → `127.0.0.1:port`).
  Contrairement aux points 1-3 (servis par SLIRP en interne), la trame traverse une **vraie
  socket hôte aller-retour** : chemin complet socket → SLIRP → ARP → anneau RX prouvé sans
  Internet, insensible aux filtres applicatifs (le loopback n'est pas filtré) — c'est elle qui
  tranche « NeoST correct » vs « environnement ». CI-compatible.
- La sortie réelle devient le **5ᵉ point** (opt-in `NEOST_SLIRP_ONLINE=1` inchangé) ;
  `NEOST_SLIRP_DNS` accepte `a.b.c.d[:port]` ; les réponses des points 4 et 5 portent des
  xid distincts (la réponse loopback RESTE dans l'anneau — BNRY n'avance pas — sans
  discriminant le point 5 rendrait un faux vert). Doc → `docs/EXTENSIONS.md` § NetUSBee.
- **Le GUI est câblé** (même jour) : case « Real Internet for the NE2000 » page Network,
  clé `slirp=` de `neost.cfg` (aller-retour couvert par `neost-selftest`), applicateur
  unique `neBackend()` — SLIRP ouvert → SLIRP, sinon boucle locale — et bascule À CHAUD
  (la carte vue par le pilote ne change pas, pas de reset). Vérifié : boot GUI scripté
  (`--run-frames`) avec `slirp=1` → `[slirp] NAT user-mode démarré`. Au passage,
  `--from-cfg` rejoue désormais `netusbee=` et `slirp=` (le premier manquait à l'appel
  alors que son commentaire promettait la parité avec le lecteur GUI).

## La revue d'architecture A1-A8 est soldée : l'outillage se teste lui-même (2026-08-26)

Clôture de la revue du 2026-08-25 — huit propriétés manquantes du **système de développement**,
pas du système émulé. Les chantiers qui n'avaient pas encore leur entrée ici (A2/BL5, D3 et les
briques GUI d'A8 ont les leurs plus bas) :

- **A1 — le palier PIXEL garde le commit** : job `pixel` dans `.github/workflows/tests.yml` —
  `run_all.py --tier full` à chaque push et pull_request (+ `--verify-refs`, captures d'écart
  déposées en artefact à l'échec). Mesuré le jour du constat : `NEOST_SYNC_DISPATCH=1` cassait
  `nocooper_greetings` à 98,97 % sans que le `fast` ne bronche — c'est ce trou qui est fermé.
- **A4 — l'instrument est testé** : `tools/check_headless_options.py` (palier fast, en boîte
  noire) couvre le parsing du headless ET du GUI (`--help`, `--version`, rejet d'une option
  inconnue — une faute de frappe comme `--kisok` partait sans un mot). Chaque test porte le bug
  qu'il empêche de revenir : répétabilité DISCRIMINANTE de `--joy-at`, première occurrence
  appliquée, garde « un run nominal ÉMULE » contre le piège zsh. Deux manques comblés au
  passage : `--key-hold N` (durée d'appui — indispensable pour égaliser une A/B avec le
  `--cmd-fifo` d'Hatari qui tient ~600 ms : un verdict « confirmé à l'oracle » avait déjà été
  rendu FAUX par cet écart) et `--scancode-at` (scancodes ST bruts, rouvre le pavé numérique).
- **A5 — l'oracle est épinglé et sa mise en place scriptée** : Hatari pin **`f0736b2`**
  (v2.6.1-devel), `tools/setup_hatari.sh` (clone au SHA + options macOS obligatoires),
  avertissement de `tools/hatari_oracle.sh` quand l'arbre présent diverge du pin, options CPU
  **explicites** (`--cpu-exact on --compatible on` — les forcer à off déplace la comparaison de
  69 px), et recette de pilotage au joystick versée dans `docs/HATARI_AUTOMATION.md`. Résidu :
  le RNG d'Hatari semé sur l'heure (numérotation de trames variable), contourné par
  `oracle_scan`.
- **A6 — barrière de débit** : `tools/run_perfbench.py` (palier full) garde des **RATIOS**
  entre charges du même run (indépendants de la vitesse du runner), tolérance ±25 % — fait pour
  attraper un chemin devenu deux fois plus cher, pas 5 %. Première réponse rendue : le coût de
  BL3/BL4 est **nul** (±1,5 % mesuré) — le dispatch est O(1) quand aucune échéance n'est due.
- **A7 — les ancres de la doc sont vérifiées en CI** : `tools/check_doc_anchors.py` (palier
  fast), 242 ancres de code contrôlées dans les docs vivants (erreur) et le CHANGELOG
  (avertissement seulement — un registre daté a le droit de citer un symbole renommé depuis),
  ALLOWLIST motivée, contrôle négatif fait.
- **A8 — le GUI tourne en CI** : job `xvfb` (Linux, GL logiciel) — boot réel de la cible
  `neost`, capture `--shot`, comparaison **bit-exacte** contre le headless. Avec
  `--run-frames`, l'injection d'entrées et la souris scriptée (entrées dédiées ci-dessous), A8
  est clos ; seul reliquat, une limite de DSL : pas de token « mouvement bouton tenu » (drag).
- Au même mouvement, le **MFP en mode bloc** a reçu son étalon (`mfp_poll`).

Reste ouvert de la revue : **A3** (corpus de régression non livrable) et la revue
complémentaire du 2026-08-26 (A9-A12) — voir `TODO.md`.

## BL5 : chaque blit démarrait 4 cycles trop tôt (2026-08-26)

**Trouvé par l'étalon `blitter_timer` posé le jour même**, puis instruit jusqu'à la cause.
Hatari pose `Blitter_CyclesBeforeStart = 4 + 4` au **démarrage** d'un blit — son propre
commentaire : « 4 cycles to complete current bus write to ctrl reg + 4 cycles before blitter
request the bus » — mais `= 4` seulement à la **reprise** d'une tranche non-hog. NeoST utilisait
`kPreStartCycles = 4` dans les **deux** cas. La fenêtre PRE_START est désormais paramétrée
(8 au démarrage, 4 à la reprise, `kStartDelayCycles`).

**Mesuré** : dérive de datation **86 → 20 cycles par blit**, écart à l'oracle **397 → 299 px**.
Le mode HOG reste à **0 px** (`blitter_hog`, référence oracle) et **aucun autre étalon pixel ne
bouge** — le changement est confiné au chemin de démarrage du blitter.

⚠ **Trois hypothèses formulées puis réfutées** avant d'arriver là, consignées dans BL5 pour ne
pas les rouvrir : l'arbitration par blit vs par tranche (faux — `Blitter_Start` est ré-appelé à
chaque tranche) ; l'oracle tournant le chemin non-CE et son forfait de 256 cyc (faux — le défaut
d'Hatari ici EST le cycle-exact) ; et l'overlap CPU parallèle, qui serait un effet **par
tranche** (faux — doubler la taille du blit ne double pas la dérive : elle est **par blit**, et
c'est cette mesure qui a mené à la vraie cause).

**Résidu instruit le lendemain, cause NON établie — et rien n'a été modifié sur une
supposition.** Décomposition mesurée en variant le nombre de tranches par blit (1 / 2 / 4) :
**10 cyc/blit à une tranche, 12 à deux, 20 à quatre** — ~10 cyc fixes plus ~2-3 par tranche
supplémentaire. Le résidu suit les **restitutions de bus**, pas le volume transféré.

Deux réfutations de plus, consignées dans BL5. **L'overlap CPU parallèle
(`Blitter_Check_Simultaneous_CPU`) est réfuté par le SIGNE** : l'expérience du port 4+4 est
causale — *ajouter* 4 cyc/blit à NeoST a *réduit* l'écart, donc NeoST facture **moins** de temps
par blit qu'Hatari, alors que l'overlap est un remboursement côté Hatari, qui le rendrait plus
rapide encore. Et **l'absence de délai de démarrage sur le chemin HOG est CORRECTE** : l'ajouter
casse la conformité de `blitter_hog` (0 → 122 px). En HOG, `start()` tourne dans l'instruction
d'écriture de `$FF8A3C`, dont les cycles restants sont déjà facturés par Moira ; en non-hog on
planifie un événement depuis ce même point, et le délai doit être explicite.

Aucun candidat Hatari n'explique les ~10 cycles restants (arbitration, PRE_START de reprise et
comptage des accès CPU sont identiques des deux côtés). Ajouter une constante sans ligne de
source pour la justifier serait une rustine — le projet en a déjà retiré. **Le résidu reste
ouvert et documenté, pas masqué.**

## GUI : souris scriptée (`--mouse-at`) — le chemin « double-clic GEM » est franchi, Beyond the Ice Palace CLOS (2026-08-26)

**La dernière marche d'injection d'A8.** Le GUI accepte `--mouse-at N "SCRIPT"`, même DSL que le
headless (L/R/U/D = ±8 px, 1/2/3 = clics, `.` = idle, un token par trame émulée). Avec elle, le
chemin que le TODO déclarait hors de portée — « double-clic bureau GEM (Pexec sous AES) » — a été
piloté de bout en bout : bureau → double-clic icône A → fenêtre → double-clic `ICEPALAC.PRG` →
cracktro D-Bug → trainer (`--scancode-at`) → menu du jeu → **EN JEU, PROPRE, 16 couleurs**.

**Verdict Beyond the Ice Palace** (rapport « écran scramblé en jeu ») : **non reproduit après
instruction complète**. En couleur, le chemin GEM exact du rapport joue proprement. En moniteur
**mono**, le PRG **quitte en ~10 s** (retour bureau, pointeur re-centré — la signature d'un Pexec
terminé) : on ne peut même pas être « en jeu » en mono, le scramble ne peut donc pas venir de
cette config. Dossier clos comme Wings of Death : à rouvrir sur nouvelle repro avec `neost.cfg`
et version. Le catalogue des bugs ouverts ne contient plus que **Shadow Warriors** (disque absent
du dépôt).

**Pilotage GEM au script souris — les pièges, payés puis consignés :**
- le **double-clic** doit suivre le pattern d'Hatari (`ikbd.c:DoubleClickPattern`) : 4 trames
  down, 4 up, 4 down, 4 up — et FINIR PAR UNE RELÂCHE, GEM compte au release ;
- les clics d'UNE trame (14 ms) sont trop brefs pour certains widgets ;
- les menus TOS se déroulent au **SURVOL** : un trajet de saturation par le coin HAUT les
  accroche, et le clic suivant tombe dans un item (vécu : dialogue « Informations bureau »
  ouvert à la place de l'icône). Approcher par le coin BAS ;
- la **saturation** d'un positionnement absolu doit couvrir la PLUS GRANDE résolution :
  ≥ 80 tokens en X (640 px), ≥ 50 en Y (400 px). 40 tokens ne saturent qu'en basse résolution —
  bug de calage vécu, invisible tant que tous les runs étaient en couleur ;
- limite de DSL connue : pas de token « mouvement avec bouton tenu », donc pas de DRAG
  (rubber band GEM impossible).

⚠ Le GUI RÉÉCRIT `neost.cfg` à chaque sortie (rom/disk/mono suivent la session) : un harnais qui
enchaîne les runs fait DÉRIVER la config utilisateur — vécu, restauré à la main. À traiter un
jour (`--no-save-config` ?).

## GUI : injection d'entrées — et le dossier Wings of Death est CLOS (2026-08-26)

**La marche suivante d'A8, posée et immédiatement rentabilisée.** Le GUI accepte désormais
`--scancode-at N HEX[,…]`, `--key-hold N` et `--joy-at N VAL` (mêmes noms que le headless).
⚠ Nuance de sémantique, documentée dans le code : `--joy-at` est **TENU** — l'état est re-posé à
chaque trame ≥ N, parce que le GUI écrase le port avec l'état des manettes réelles à chaque
tour ; une pose unique serait perdue au tour suivant, et « tenu » est de toute façon ce qu'un
harnais veut.

**Application immédiate : Wings of Death « après le bouton », la réserve restante du dossier.**
Feu injecté et tenu dès la trame 3000, config utilisateur réelle (`neost.cfg`, `drivesound`
actif), capture à 5500 — après la rafale FDC de t=72-74 s identifiée comme la fenêtre du
symptôme : **titre au dragon 154 couleurs PROPRE, zéro `ring underrun`** sur tout le run (mesure
faite machine au repos, sans aucune charge concurrente). Après trois passes — cœur émulé
byte-identique à l'oracle, GUI en chargement, GUI après le bouton — **le rapport n'est reproduit
nulle part** : dossier clos dans `docs/CASE_STUDIES.md`, à rouvrir uniquement sur une nouvelle
repro accompagnée du `neost.cfg` et de la version (le rapport d'origine prédate BL3/BL4/D-PSG/D3).

## GUI : sortie automatique après N trames + capture (`--run-frames`, `--shot`) (2026-08-26)

La brique qui manquait au chantier A8 : le GUI ne pouvait ni s'arrêter seul ni être observé par
un harnais. `--run-frames N` quitte proprement après N trames **émulées** (décompte au site
d'émulation nominal — le pas-à-pas du débogueur ne compte pas, c'est voulu : l'option sert un
harnais, pas une session de débogage) ; `--shot PATH` écrit le framebuffer ST en PPM juste
avant, avec le `fclose` vérifié (un disque plein n'échoue qu'au flush). Vérifié en réel : boot
EmuTOS, capture, sortie seule en ~5 s, code 0. Ouvre la voie au job CI `xvfb` (recensé dans A8).

## D3 est corrigé : le flush FIFO du FDC stalle le CPU, à la cadence exacte d'Hatari (2026-08-26)

**Troisième tentative, la bonne — et les deux verdicts d'échec précédents étaient des artefacts
d'outillage, corrigés dans le même mouvement.** La formulation est `due + stall + delay` : chez
Hatari, `PendingCyclesOver` est capturé EN TÊTE de handler, PUIS le stall avance le compteur
global, PUIS le réarmement retranche l'overshoot — l'ancrage retire donc le retard de dispatch
(mesuré : 6,7 cyc/échéance, ~107 par cycle de 16 octets) mais laisse le stall décaler la suite.
Les quatre formulations mesurées : 4203 (ancien code, +76 vs Hatari), 4096 (ancrage pur, stall
absorbé), 4235 (ancrage neutralisé), **4127,8 (couple complet — cible Hatari 4127)**.

**Validé** : 14/14 étalons pixel verts, `nocooper` re-posé à **0 px contre l'oracle**, canaris
Lethal Xcess et Stardust OK. `dmaStallPending_` est transitoire (RAII par événement, nul à toute
frontière de trame) — rien à sérialiser.

**La chasse aux artefacts, consignée pour ne pas la refaire.** (1) La sonde de mesure était logée
DANS le correctif → inactive côté témoin → « l'ancrage double le débit DMA », faux. (2) L'AVI
oracle d'un run `--cmd-fifo` contenait 7297 fois LA MÊME frame → diffs strictement constantes
lues comme « le titre occupe toute la fenêtre » puis « l'oracle est figé », faux aussi. Contrôle
désormais obligatoire : **md5 de frames éloignées avant tout scan**. (3) La démo No Cooper attend
un ESPACE que `hatari_oracle.sh` n'injecte pas — la référence d'origine disait « touche espace
tenue vbl ~900 » dans sa note, jamais relue. Protocole complet dans la note de l'étalon
(`--cmd-fifo` + `hatari-event keydown 57` ; le nom SPACE est refusé ; fast-forward inopérant).

✅ Le suivi `lateness` 132 → 252 a été instrumenté et CLOS le jour même : **deux pics isolés de
Timer D** (161 et 252 cyc) sur ~300 000 échéances, pas un régime — un timer échu pendant une
instruction que le stall DMA intra-quantum allonge attend la fin de l'instruction, comme pour
tout wait-state. Fidèle au matériel.

## Le blitter a enfin un étalon — et il trouve une divergence (A1+A2+A3) (2026-08-26)

**A1 — le palier PIXEL garde désormais la barrière.** `tests.yml`, le job qui tourne à chaque
push, ne lançait que `--tier fast`, **qui ne compare aucun pixel**.
`--tier full` n'existait que dans `release.yml`, donc une régression de rendu partait sur `main`
et n'était vue qu'à la publication suivante. Nouveau job **`pixel`** : `--tier full` à chaque
push et pull_request, plus `--verify-refs`, plus le dépôt des captures d'écart en artefact quand
il échoue. Coût ~1-2 min. Deux cas mesurés que le `fast` ne voyait pas :
`NEOST_SYNC_DISPATCH=1` casse `nocooper_greetings` à 98,97 %, et le chantier BL3/BL4 (base de
temps du blitter) serait passé au vert.

**A2 — `tools/make_blitter_test.py` + étalon `blitter_timer`.** Le trou mesuré la veille :
`NEOST_BLIT_TRACE=1` rendait **0 blit** sur l'intégralité du corpus pixel, entièrement en
`machine=st`. Le nouvel étalon (EmuTOS 256 Ko, STE, 512 Ko) contraint **deux** propriétés dans une
seule image : la **datation** — lignes 0-99, l'octet TADR relu après chaque blit non-hog, Timer A
en mode délai prescaler /200, donc 1 tic = 200 cyc : insensible au jitter sous-tic, sensible à la
classe BL3 (1088 cyc ≈ 5 tics) — et les **données** — lignes 120-127, destination de 100 blits
16×8 mots depuis un motif à pas `$3B27` qui balaie les 4 plans. ~400 tranches non-hog par run.

**Dents vérifiées, pas supposées.** L'image diffère de **406 px** entre le commit `6bc2ce3`
(AVANT BL3/BL4) et l'état corrigé — **toutes** dans la zone TADR, **zéro** dans la zone de
données, soit la signature exacte d'un écart de datation sans écart de données. Cet étalon aurait
donc attrapé BL3/BL4. Il détecte aussi `NEOST_RAM_SLOT=0` (269 px) et `NEOST_SYNC_DISPATCH=1`
(198 px), et ignore `NEOST_IACK_SYNC=0` (0 px) — ce qui est **correct** depuis BL4, la dette
étant soldée par accès et non plus au point d'IACK.

**Et il a trouvé une divergence dès sa première exécution — BL5.** NeoST vs oracle Hatari :
**397 px / 114816**. Le chemin de **données est byte-identique** (0 px sur la destination) ;
l'écart est **entièrement de datation**, 99 lignes TADR sur 100, avec une dérive qui
**s'accumule** de +1 à +43 tics sur 100 blits, soit ≈ **86 cycles par blit non-hog**. L'oracle est
stable (3 runs Hatari = 0 px entre eux), ce n'est donc pas un artefact de boot. **BL3/BL4 avaient
rapproché** NeoST de l'oracle sans fermer l'écart : 463 px avant → 397 px après. Piste inscrite
en BL5 : NeoST facture l'arbitration une fois par **blit**, Hatari une fois par **tranche**.

**A3 — le corpus livrable progresse.** `blitter_timer` est créé d'emblée sur ROM **libre** : le
corpus qui survivrait au retrait des TOS Atari propriétaires passe de **5 à 6 étalons**, et la
**seule** couverture du blitter est du côté libre.

**Le chemin HOG aussi — et il localise BL5.** Étalon jumeau **`blitter_hog`** (même programme,
`ctrl=$C0`, donc `Blitter::start` au lieu de `Blitter::onSlice`) : ce chemin n'était exercé par
aucun test ni aucun titre. Contrôle de non-trivialité : 380 px d'écart avec `blitter_timer`, dont
**0 px en zone de données**. Et il passe **`ref_kind: oracle` à 0 px** — conformité, pas seulement
non-régression. Conséquence directe : **BL5 est spécifique au NON-HOG**, donc à la fenêtre CPU
entre deux tranches, et non à la facturation du blit (identique dans les deux modes).

⚠ **Deux hypothèses posées puis réfutées le jour même** sur BL5, consignées pour ne pas les
rouvrir : (1) « NeoST facture l'arbitration par blit, Hatari par tranche » — faux,
`Blitter_Start` est ré-appelé à chaque tranche ; (2) « l'oracle tourne le chemin non-CE et son
forfait de 256 cyc » — faux aussi, le défaut d'Hatari ici EST le cycle-exact (mesuré : forcer
`--cpu-exact off --compatible off` change l'image, 397 → 328 px). ⚠ Ces deux options déplacent la
comparaison de 69 px et `hatari_oracle.sh` n'en passe aucune : toute reprise doit les épingler.

⚠ Restent non couverts : le MFP en mode bloc et le stall FIFO du FDC (D3).

## La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)

**Ce qui n'allait pas.** Le FDC ne **relisait** le port A du PSG (R14 : lecteur A/B, face) que
depuis ses propres accès registre — `Fdc::refreshDriveSide()` n'avait que trois appelants, tous
des accès CPU aux registres FDC — et le sink port A du YM2149 n'avait qu'un abonné, qui ne
faisait que le bouclage RS-232. **Le chemin PSG→FDC n'existait pas.** Hatari, lui, **pousse** :
`psg.c:419-420` appelle `FDC_SetDriveSide` à *chaque* écriture du port A. Conséquence : tout
programme qui écrit sa commande FDC **avant** de sélectionner le lecteur restait bloqué avec
`driveSel_ = -1` — commande partie sans lecteur, `indexTime_` à 0, INTRQ/GPIP5 jamais levé.

**La mesure.** *Stardust* sur STE : écran noir définitif après le menu trainer, le CPU tournant
dans `tst.b D5 / bne $261e` en attente d'une IRQ FDC qui ne venait plus. Trace :
`[fdc-st] cmd=1 state=2 drv=-1 idxTime=0 str=c5` puis **silence FDC total** sur 90 s de temps ST
(4714 lignes en tout).

**Ce qui a changé.** `Machine::setPortASink` appelle désormais `Fdc::refreshDriveSide()`
(passée publique) à chaque écriture du port A, avant le bouclage RS-232 — port direct du
comportement d'Hatari. La fonction est idempotente : elle ne ré-ancre l'index que si le lecteur
a effectivement changé.

**Résultat mesuré.** `drv=0` au lieu de `drv=-1`, INTRQ levé, **374 294** lignes FDC au lieu de
4714, et Stardust STE joue son **intro défilante** (14 couleurs) puis fond au noir et va chercher
la disquette 2 dans le **lecteur B** (`drv=1`, `idxTime=0`, lecteur vide) — le comportement de
l'oracle. `--tier full` : tous les paliers OK ; Lethal Xcess `megast` inchangé (132 cyc).
⚠ Les disquettes 2 et 3 sont **absentes du dépôt** : le titre n'est pas jouable pour autant.
C'est une correction de **fidélité**. ◑ Résidu : l'oracle affichait « INSERT DISK 2 IN ANY
DRIVE » là où NeoST fond au noir puis poll le lecteur B.

## Headless : `--joy-at`, `--joy-script` et `--mouse-at` deviennent répétables (`OUTIL-1`) (2026-08-25)

Ces trois options étaient des **scalaires** là où `--keys-at` / `--key-down` / `--key-up` sont
des vecteurs : la dernière occurrence de la ligne de commande écrasait les précédentes **sans le
moindre avertissement**. Ce n'est pas un détail — le balayage du catalogue du même jour a montré
que ce seul piège fabriquait des « bugs » qui n'existaient pas : *Xenon 2*, *Flood* et *Dynamite
Dux* étaient tous rapportés bloqués, tous jouables une fois la repro corrigée. Les trois passent
en `std::vector`, l'aide porte « (repeatable) », et les sites d'application bouclent sur les
listes (chevauchement : le dernier de la ligne gagne sur les trames communes ; des scripts
disjoints jouent tous). Vérifié : `--joy-at 10 0x80 --joy-at 30 0x08` produit désormais **deux**
lignes « joystick applied », une seule avant.

⚠ Piège de mise en œuvre, consigné : `--joy-at` consomme **deux** arguments, donc un
`emplace_back(next(a), next(a))` aurait un ordre d'évaluation **non spécifié** et inverserait la
trame et la valeur au gré du compilateur — les temporaires nommés sont obligatoires.

Reste ouvert (cf. `TODO.md`) : `--keys-at` ne tient la touche que **2 trames ≈ 40 ms**, ce qui
fausse toute A/B contre un `--cmd-fifo` d'Hatari (~600 ms) — un verdict « confirmé à l'oracle » a
déjà été rendu FAUX par cet écart ; et `stScancode()` ne mappe pas le pavé numérique.

## Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)

**Couverture intégrale, catalogue sain.** Les 67 images de `disks/st` et `disks/stx` ont été
bootées en headless. **66 sans divergence démontrée.** Le brut donnait 8 anomalies ; **7 tombent**
en réfutation adversariale, dont 5 à l'oracle Hatari ou au réflexe RAM. Les sept sont versées
dans `docs/CASE_STUDIES.md` — New Zealand Story (manque de RAM : `$FC0BD8` est la routine
d'affichage des **bombes** du TOS, pas une boucle mystérieuse), Xenon 2, Flood, Dynamite Dux,
disquettes STX de données seules en A:, Great Giana Sisters, Pipe Dream. *Arkanoid*, tranché
FIDÈLE lors de la passe précédente mais jamais versé, y est également fermé et retiré du
catalogue des bugs ouverts.

**Un seul bug d'émulation survit — `D-PSG`** (fiche complète dans `TODO.md`) : la sélection de
lecteur/face écrite dans le **port A du PSG** n'est jamais poussée vers le FDC. Hatari pousse à
chaque écriture (`psg.c:419-420` → `FDC_SetDriveSide`) ; côté NeoST `Fdc::refreshDriveSide()`
n'est appelé que depuis des accès CPU aux registres FDC — **le chemin PSG→FDC n'existe pas**.
Tout programme qui écrit sa commande FDC *avant* de sélectionner le lecteur reste bloqué avec
`drv=-1`. Symptôme : Stardust sur STE, écran noir définitif après le menu trainer. Oracle :
Hatari atteint « INSERT DISK 2 IN ANY DRIVE ».

**Aucune régression** du chantier blitter du même jour : le seul échec STE-only du catalogue est
`D-PSG`, dont la trace montre un FDC arrêté et non un décalage de base de temps ; Lethal Xcess,
Wings of Death et `faster_atari_ste` passent sur machine à blitter.

**Le principal fabricant de faux positifs est un défaut d'OUTILLAGE**, pas d'émulation :
`--joy-at`, `--joy-script` et `--mouse-at` ne sont **pas répétables** (scalaires, dernière
occurrence gagnante, sans avertissement) — à eux seuls ils ont produit **trois** des huit
« bloquants ». Et `--keys-at` ne tient la touche que **2 trames ≈ 40 ms**, ce qui rend toute A/B
contre un `--cmd-fifo` d'Hatari (~600 ms) **faussée** : un verdict « confirmé à l'oracle » a été
rendu FAUX par cet écart. Recensé `OUTIL-1` dans `TODO.md`.

**Corrections d'inventaire.** *V3* : « CyclesPerVBL ±4 » **retiré, faux positif prouvé** — chez
Hatari ce compteur n'est vivant qu'en mode VDI, la VBL normale vient de la chaîne
`ShifterLines[].StartCycle`, que NeoST porte déjà. *D3* : **confirmé et chiffré** (Hatari 4127
cyc/flush, NeoST 4173, modèle sans stall 4096) avec un avertissement neuf — **à ne pas appliquer
seul**, D3 isolé porterait l'erreur de +45 à +77 cyc, et sous `--fastfdc` l'écart actuel est de
**+14 %**, pas 1,1 %. *MFP* : écart confirmé et exhibé, mais le patch proposé est **rejeté** (il
réactiverait le dispatch sync-driven déjà réfuté, ~1590 fois par trame) ; la borne annoncée
« ≤ 1 instruction » est corrigée en **157 cycles** mesurés.

⚠ **Leçon d'outillage** : un balayage de masse laisse des images de disque **modifiées dans
l'arbre git** (le jeu écrit sur sa disquette). Une image a dû être restaurée. Il manque un
`--disk-ro`.

## Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)

**Ce qui n'allait pas.** NeoST avait DEUX bases de temps dès que le blitter volait le bus
en dehors d'un quantum CPU. `Blitter::billCycles` → `Cpu68k::addBusWaitCycles` n'avance que
l'horloge du cœur Moira ; or `Blitter::onSlice` (tranche non-hog) est le **callback de
l'échéance `Scheduler::BLITTER`** : il tourne dans `Scheduler::runTo`, donc **entre** deux
`cpu.run()`. Ces cycles n'étaient donc ni dans `ran` (retour de `Cpu68k::run`, mesuré
depuis un `quantumStartBus_` réancré sur l'horloge CPU à chaque entrée) ni dans
`sched.now()` : **perdus** pour l'ordonnanceur. Chez Hatari le problème n'existe pas —
`Blitter_AddCycles` (`blitter.c:351-352`) écrit dans `nCyclesMainCounter` /
`CyclesGlobalClockCounter`, les compteurs mêmes que le CPU incrémente et que `CycInt` lit
pour dater ses échéances (`cycInt.h`, `CycInt_Process`).

**La mesure.** Sonde `NEOST_QDELTA_DIAG` (delta = horloge CPU − `sched.now()` à l'entrée du
quantum) sur *Lethal Xcess* en `megast`, 6000 trames : delta plat à **40** (décalage de
reset, sans rapport) pendant ~7 millions d'entrées de `run()`, puis **escalier de 136 en
136 sur les 21 dernières** — 8 tranches non-hog × 136 cyc = **1088 cycles bus** de dette,
résorbée d'un seul coup par le `syncTo` du hook d'IACK juste avant le handler Timer A. Ce
saut mangeait les 2 tics de prescaler de marge : `Mfp::readTimerData` rendait TADR = `$3C`
au lieu de `$3D`/`$3E`, et la garde `$14C2E` du jeu tombait dans son `ILLEGAL`. Le
symptôme FDC noté au TODO le 2026-08-19 (`cmd=d0` puis silence) était un **leurre** :
identique en `machine=st`, où le jeu démarre.

**Ce qui a changé.** `Blitter::billCycles` crédite désormais l'ordonnanceur
(`Scheduler::addStolenCycles`) **en plus** de l'horloge Moira, mais **uniquement** hors
quantum (discriminant `Cpu68k::inRun` — dans le quantum, le mode HOG est déjà capté par
`ran` puis reversé par le `runTo(now + ran)` de `Machine::runFrame` ; créditer les deux
double-compterait). La facturation est **par accès**, pas en lot : `Blitter::billCycles`
(port de `Blitter_AddCycles` + `Blitter_FlushCycles`) est appelé par `readWord`/`writeWord`
pour leurs 4 cycles et à chaque **arbitration**, à sa position réelle — prise du bus AVANT
le transfert, restitution APRÈS. `addStolenCycles` **dispatche** (`syncTo`) au lieu
d'avancer `now_` en silence, si bien qu'une échéance tombant au milieu d'une tranche est
servie **au cycle où elle tombe**. C'est le modèle d'Hatari, dont `CycInt_Process`
(`cycInt.h:85-88`) est ré-entré depuis le handler `INTERRUPT_BLITTER` lui-même. La
ré-entrance de `Scheduler::runTo` est acquise : `fired`/`minAll` étaient déjà des locales,
seul `firingDue_` — l'ancre anti-dérive de l'événement en cours — manquait, il est
désormais sauvegardé/restauré par un garde RAII. **Aucun état persistant ajouté, format
de save-state inchangé.**

**Résultat.** *Lethal Xcess* : plus aucun `BREAK $14C2E`, et le jeu va **en jeu** sur les
**trois** machines à blitter — `megast` (trame 5552 avant), `ste` et `megaste` (trame 5523
avant, écran noir à 1 couleur ; désormais 26-29 couleurs, écran de jeu). `machine=st` :
capture 26000 trames **bit-identique** et métriques au cycle près (le patch y est inerte,
pas de blitter). Boot EmuTOS `megast` nu : capture bit-identique et `timer IRQ max
lateness` **3334 → 161 cyc**. `--tier full` : tous les paliers OK.

**Sur la métrique `timer IRQ max lateness`.** Une étape intermédiaire de ce chantier
créditait l'ordonnanceur en **fin de tranche** : elle réparait le jeu mais faisait monter ce
compteur de 132 à ~265 cyc, un retard intra-tranche borné (136 cyc, 264 sur tranche pleine)
qui était le prix du crédit groupé. Le passage au dispatch **par accès** (ci-dessus) l'a
supprimé : le compteur **redescend à 132** sur `megast`, `ste` et `megaste` — soit la valeur
ST, mais cette fois sans plus rien masquer, là où AVANT tout le chantier il cachait un saut
cumulatif de 1088. Divergences recensées **BL3** et **BL4**, toutes deux ✅, dans
`docs/HATARI_DIVERGENCES.md`.

**Validation de la ré-entrance.** Build à assertions ACTIVES (`-UNDEBUG` — attention,
`RelWithDebInfo` réinjecte `-DNDEBUG` APRÈS `CMAKE_CXX_FLAGS`, il faut passer par
`CMAKE_CXX_FLAGS_RELWITHDEBINFO`) : *Lethal Xcess* `megast` 26000 trames, ~1,6 M
préemptions, des milliers de tranches à 64 dispatches imbriqués chacune — **aucune**
assertion de `runTo` déclenchée (`armedInvariant`, `nextDue_ == scanNextDue()`). Idem
`ste`/`megaste`.

## Le halt du 68000 s'annonce (double faute de bus/adresse) (2026-08-25)

Un `cpuDidHalt()` était disponible côté Moira mais non surchargé : NeoST **arrêtait le
CPU en silence** sur une double faute. Écran figé, aucune explication — c'est ce qui avait
fait ouvrir le faux bug « Stardust sur ST : NeoST reste noir là où Hatari halte ».
**Vérification (2026-08-25) : NeoST HALTE déjà, sur la MÊME instruction que Hatari**
(`$FC5082`, `A7=$4E7340E7` impair, après la bus error `$FFFF8900` d'un jeu STE lancé sur
ST) ; 0 instruction exécutée après la trame ~1826, écran noir des deux côtés. Ajouté :
le message `[cpu] 68000 halted: double bus/address error while taking exception vector N
(SSP=$…)` (vecteur latché par les délégués d'exception de groupe 0 — `reg.pc0` a déjà
été avancé par le prefetch, il ne désigne PAS la faute, donc aucun PC n'est affiché,
comme Hatari `gui-sdl/dlgHalt.c:66-71`), le cas distinct « reset vector fetch failed »
(`Moira::reset`), l'accesseur `Cpu68k::halted()` et une ligne de bilan headless.
**Aucun changement de comportement émulé** ; suivis TODO/CASE_STUDIES clos.

## Page Input : ce qu'on branche dans les deux ports joystick (2026-08-23)

Vue **par port** au lieu d'une liste de manettes : « Port 0 (mouse port) » = souris
(défaut) / auto (2ᵉ manette) / clavier / telle manette ; « Port 1 » = auto (1ʳᵉ manette) /
clavier / telle manette. S'exprime sur le mécanisme existant (rôles par GUID `joymap=`,
émulation clavier, nouveau `port0=mouse|auto`) : la fenêtre Joystick et le menu borne
restent cohérents. **Changement de défaut** : une 2ᵉ manette ne prend plus le port souris
toute seule (`port0=mouse`) — on l'y branche explicitement, ou `port0=auto` pour
l'ancien comportement. Un joystick qui occupe le port 0 **débranche la souris hôte**
(`g_port0Joystick`), comme sur un vrai ST ; les clés de protection du port (page Dongles)
s'affichent à côté.

## Dongles, 2e passe : oracle de rejeu, un périphérique par port, port cartouche abstrait (2026-08-23)

Revue d'architecture du chantier dongles, six manques corrigés :
1. **Oracle** — format de trace de référence (`R3`/`R4`/`U`, `docs/EXTENSIONS.md`),
   `--key-log FILE` l'écrit, `--key-replay FILE` rejoue une capture (matérielle ou NeoST)
   contre la machine d'état sans machine et sort 0/1 ; recette de capture documentée.
2. **Un périphérique par port** — `PortDevices` remplace l'enum unique « à la Steem » :
   `joy0=`/`joy1=`/`rs232=`/`printer=`/`cartbutton=`, `--plug PORT=DEVICE`, connecteurs
   vérifiés (une clé joystick entre dans les deux DE-9, le GUI signale le mauvais port),
   coexistence. `disks/dongles.txt` branche la clé d'un jeu au montage (emplacements vides
   seulement), GUI, borne et headless.
3. **Port cartouche abstrait** — `core/CartDevice.hpp` : les périphériques s'abonnent aux
   signaux /ROM3, /ROM4, /UDS ; le `Bus` boucle sur la liste (plusieurs clés possibles),
   plus de `dongleUds` spécial dans le wrapper CPU. `CubaseDongle` → `CartridgeKey`.
4. **Observabilité** — page Dongles : sondages, dernier octet, état, armement.
5. **Save-state v16** — `PortDevices` sérialisé (oscillateur, date, périphériques branchés).
6. **DAC Pro Sound** — bloc DC propre amorcé au branchement (plus de clic), fader `mix_dac=`
   page Sound.
Non couvert : les frontends WASM/Android n'exposent toujours pas les dongles.

## Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)

Après les clés Steinberg, **les autres** : recherche sur les dongles ST (Steem SSE, WinUAE,
MiSTery, forums — inventaire dans `docs/EXTENSIONS.md`), puis transcription des onze
adaptateurs que Steem émule. `--adapter NAME`, `adapter=`, nouvelle page **Dongles** de la
configuration (la clé Steinberg y déménage depuis la page MIDI). Joystick : **Leader Board /
10th Frame** (haut+bas), **Cricket Captain / Rugby Coach / Multi Player Soccer Manager**
(oscillateur `%1100`/`%1101`). RS-232 : **B.A.T. II** (CTS à 0), **Music Master** (DTR → DCD
retardé de 200 cycles), **Jeanne d'Arc** (DCD sur décroissance de RTS|DTR). Parallèle :
**Pro Sound Designer**, DAC 8 bits sur le port imprimante (Wings of Death, Lethal Xcess sur
STF) — R15 horodaté et rejoué par le YM avant son HPF. Boutons **Multiface ST** (GPIP7) et
**Ultimate Ripper** (RI) : page Dongles ou `--button-at N`, relâchés à la VBL. Crochets :
`Mfp::setGpipReadHook`/`setMonitorButton`, `YM2149::setPortBDac`, sonde joystick IKBD, abonné
port A. **OFF par défaut**, étalons inchangés (`--tier full`), auto-tests par protocole.
**Clé C-Lab Notator / Creator** (`--dongle notator`) : les équations de l'EP600, publiées
par TPH en octobre 2025 et transcrites en C dans le firmware SidecarTridge `md-notator`,
sont portées dans `CubaseDongle` — bascule d'armement `FEEDB1` sur /ROM4 (`$FA00EA`),
8 bascules D cadencées par UDS (désarmée) ou par la **descente** de /ROM3 (armée), resets
asynchrones D8/D9 ; nouveau crochet `rom4Read` dans le `Bus`, save-state **v15**.
Non émulés faute de relevé public : Log 3 (EP330), Pro-24, Avalon, Zodiac.

## Cubase Lite joue un SMF en headless, et on le vérifie note à note (2026-08-23)

La chaîne « classiques du piano → Cubase Lite → Pianoteq » tenait déjà (sortie CoreMIDI
horodatée du 21/08), mais rien ne la **prouvait** sans oreille. Désormais :
`neost-headless --midi-dump FILE` journalise chaque octet MIDI OUT daté de son cycle
68000 ; `tools/midi_compare.py` le confronte au SMF donné au séquenceur (notes, ordre,
vélocités, durées, pédale CC64, pente de tempo, gigue) ou le convertit en SMF (`--to-smf`) ;
`tools/run_midi_sequencer.py` rejoue tout le scénario — boot TOS 1.04 sur un lecteur GEMDOS
temporaire, **auto-lancement de Cubase** par la ligne `#Z` de `DESKTOP.INF`, *File → Import…*
à la souris relative (`--mouse-at`), nom de fichier tapé au clavier **AZERTY** (nouveau
`--azerty` : sur TOS FR, `M` tombait en virgule), Enter du pavé (`|`) = Play — et tranche :
**PASS**, 200 notes, pente 1,001, gigue σ 0,4 ms. Étalon du palier `fast` (≈3 s).
Corpus **piano classique**, un dossier 8.3 par compositeur (`disks/midi/BACH`, `MOZART`,
`BEETHOVE`, `CHOPIN`, `HAYDN`, `SCARLATT` — 159 pièces : inventions, sinfonies et Clavier bien
tempéré I de Bach, 17 sonates de Mozart, sonates de Beethoven/Haydn, préludes et mazurkas de
Chopin ; partitions Humdrum de C. S. Sapp, CC BY-NC-SA, rendues par music21, sources et `.krn`
sous `disks/midi/sources/`) ; le blues déménage en `BLUES/`. Un canal, une piste de notes par
fichier — Pianoteq ne voit plus de note-on en double.
Trois quirks **de Cubase Lite** trouvés par l'étalon et absorbés par `midi_simplify.py` :
une armure (méta 0x59) en cours de morceau lui fait **jeter la piste de notes** à l'import
(gardée au tick 0 seulement) ; doublure à l'unisson ou note répétée sans trou → note coupée à
2 ms (`--detach` : fusion, troncature, tick de séparation) ; note-off un tick interne en
avance (tolérance de durée à part). `disks/midi/README.md` : provenance, recette Pianoteq.

## Clé Steinberg sur le port cartouche : `CubaseDongle` (2026-08-23)

`--dongle cubase3|cubase2|auto`, page MIDI, `dongle=` — **OFF par défaut**. Clé **rouge**
(Cubase 3.10 / Score / Audio : EPLD 5C060, 16 bascules T, A8 → D8, cadencée par /ROM3) et clé
**noire** (Cubase 2.01 : PAL16R8, A1-A8 → D8-D15, cadencée par **chaque** front /UDS du CPU —
crochet `udsDone` dans `NeostMoira`, un test de bool par accès). Banque `/ROM3 $FB0000-$FBFFFF`
(pas `$FA0000` : le TOS ne sonde que /ROM4, la clé cohabite avec le HD GEMDOS). Équations
transcrites de MiSTery (`cubase2_dongle.v`, `cubase3_dongle.v`) ; Hatari n'émule aucune clé.
Save-state **v14** (état de la clé + drapeau). ⚠ Fidèle aux équations, **pas encore confrontée
à un Cubase à clé** (aucun dans le dépôt) — cf. `docs/EXTENSIONS.md`, `TODO.md`.

## Warnings de build éliminés (2026-08-23)

`Ne2000.cpp` (constantes CR inutilisées), `SlirpBackend.cpp` (`register_poll_fd` dépréciés
sous libslirp ≥ 4.8 : pragma + `SlirpCb` remplie en place, le constructeur de déplacement
implicite déclenchait l'avertissement hors de portée du pragma), `CMakeLists.txt`
(`neost_core` lié deux fois via `neost_net` PUBLIC → `ld: duplicate libraries`).

## Pages servi par la CI : `wasm/` sort du dépôt (2026-08-23)

**Le bundle WebAssembly n'est plus commité.** Le job `wasm` de `release.yml` le dépose
en **artefact Pages** et un job `pages` le publie (`build_type=workflow`). Une seule
construction Emscripten par push — le job existant sert les deux usages, l'archive de
release et la démo en ligne. `wasm/` est gitignoré ; `cmake --build build-web --target
neost-web` le régénère pour qui veut la démo hors ligne.

**Ce que ça règle.** En `build_type=legacy`, Pages servait la branche : le dépôt était
publié **en entier** sur habib256.github.io/neost/, ROM Atari et jeux compris — une
contrepartie qui avait été assumée faute de mieux (cf. `TODO.md` § contenu propriétaire).
Le déploiement par artefact ne publie QUE le bundle. Et la CI ne pose plus de commit de
bot sur `main` à chaque push, ce que faisait la recommission du bundle.

**L'URL change** : la démo passe de `/neost/wasm/` à la **racine** `/neost/`. Le lien du
README suit.

Troisième et dernier état d'un aller-retour assumé : garde de fraîcheur
(`tools/wasm_stamp.sh`, rouge sans réparer) → recommission par la CI (réparait, mais
commit de bot systématique) → déploiement par artefact.

## Cartes SD UltraSatan amorçables : `tools/make_hd_image.py` (2026-08-22)

Un dossier hôte devient une carte SD que le **vrai TOS** monte en C:, pilote compris.
`make_hd_image.py SRC OUT.img` écrit la table de partitions Atari AHDI à la main
(aucun outil hôte ne la connaît : ce n'est pas un MBR DOS), délègue le FAT16 à mtools,
et **greffe automatiquement le pilote** depuis un disque donneur détecté dans `hd/`.
Aucun pilote n'est embarqué dans le dépôt — HDDRIVER est commercial ; on reprend celui
que l'utilisateur possède déjà. Vérifié `drvbits=$00000007` (A B C) sous **TOS 1.04,
TOS 2.06 et EmuTOS**.

**L'amorçage HDDRIVER est en deux étages, chacun gardé par une somme `$1234`** — et
c'est là que tout se joue. L'étage 1 (secteur racine, que le TOS n'exécute que si sa
somme vaut `$1234`) choisit la partition dont le drapeau masqué par `$F8` vaut `$80`,
lit son premier secteur, **refait la même somme dessus** (`cmp.w #$1234,d0` / `bne` →
abandon) et seulement alors saute dedans. Deux conséquences, toutes deux constatées en
échec avant d'être comprises au désassembleur :

- `mformat` écrit un secteur DOS de somme quelconque ⇒ l'étage 1 refuse de l'exécuter,
  et la trace ACSI s'arrête pile après les secteurs 0 et 2. On rétablit `$1234` par un
  mot d'ajustement en `$1FE`, là où DOS met `$55AA`.
- le code de l'étage 2 commence à **`$34`**, cible du `BRA.S` de tête, donc il empiète
  sur les 2 derniers octets du champ « nom de volume ». Le copier depuis `$36` laisse
  ces 2 octets s'exécuter et fait dérailler l'étage 2 **en silence**.

Le BPB de mformat (FAT16, 512 o/secteur) convient tel quel : l'étage 2 sait le lire,
il n'y a pas à reproduire la géométrie du donneur.

**Piège de méthode consigné** : `--keys` tape APRÈS le boot, or TOS 2.06 attend une
touche sur son écran mémoire — utiliser `--keys-at 700 " "`, faute de quoi aucun disque
dur ne se monte et l'on croit à une divergence d'émulation. Et juger sur `_drvbits`
(`$4C2`) et les vecteurs `hdv_*` (`$472`), jamais sur les icônes du bureau : elles
viennent des lignes `#M` de `NEWDESK.INF` et s'affichent sans lecteur monté.

## libmt32emu vendorisé — le MT-32 cesse d'être une option de machine (2026-08-22)

**Munt (`libmt32emu` 2.8.3) passe de dépendance système à copie vendorisée**, dans
`extern/mt32emu`, liée en **statique**. Le `find_package(MT32Emu CONFIG QUIET)` exigeait
`brew install mt32emu` / `libmt32emu-dev` : aucun runner de CI ni aucune image de release
ne l'installait, donc le Roland MT-32/CM-32L n'existait **dans aucun binaire livré** — et
son absence ne se signalait que par une ligne de configuration. Le TODO du 2026-08-21
(« embarquer le `.dylib` ou compiler Munt en statique ») est fermé par cette seconde voie.

Code d'amont **intact** ; seul le `CMakeLists.txt` du dossier est de NeoST — il remplace
les 578 lignes d'amont (installation d'en-têtes, export de paquet CMake, `.pc`) par ce que
NeoST utilise : API C++ seule, statique, rééchantillonneur interne, aucune dépendance
externe. Les en-têtes sont recopiés dans `build/generated/mt32emu/mt32emu/` — les sources
d'amont s'incluent à plat (`"Synth.h"`) alors que NeoST écrit `<mt32emu/mt32emu.h>` —
même schéma que Moira. `add_subdirectory` est placé **après** le garde-fou GLFW : seul le
GUI s'en sert, inutile de le compiler pour les cibles headless, Android et WASM.

Licence : LGPL 2.1+, compatible avec la GPL 3 de NeoST (§ 3 de la LGPL), et l'édition de
liens statique est couverte puisque NeoST publie ses sources, cette copie comprise.
Détails et marche à suivre pour une mise à jour : `extern/mt32emu/NEOST_VENDOR.md`.
⚠ Les ROM Roland ne sont toujours pas incluses (`roms/mt32/`, à fournir).

## FujiNet retiré : NeoST n'émule plus que du matériel qui a existé (2026-08-22)

**Le FujiNet virtuel est supprimé du projet.** Il n'a jamais existé de FujiNet pour
l'Atari ST : c'était un *binding de référence* inventé ici, greffé sur l'opcode vendeur
ACSI `$60`. Un émulateur d'Atari ST n'a pas à porter du matériel imaginaire — et ce
sous-système était par ailleurs le moins tenu du dépôt (`FujiHostLive` : **0 %** de
couverture sous la suite complète).

Retiré : `io/FujiDevice.{cpp,hpp}`, `net/FujiHost.hpp`, `net/FujiHostLive.{cpp,hpp}`,
`net/FujiHostReplay.{cpp,hpp}`, `net/MiniJson.{cpp,hpp}`, `net/HttpClient.{cpp,hpp}`,
les fixtures `tests/fixtures/fuji/`, `dev/fujinet/`, `gemdos/DEMOS/NWGET.TOS`, les
drapeaux `--fujinet*` / `--fuji-selftest`, les clés `fujinet*=` de `neost.cfg`, l'étalon
`fuji_selftest` et la section FujiNet de `docs/EXTENSIONS.md`.

**Ce qui reste et ne bouge pas.** Le modem Hayes, l'anneau MIDI, EtherNEC, NetUSBee et
l'UltraSatan sont intacts — tous correspondent à du matériel réel. La couche socket
partagée qui vivait dans `HttpClient` (namespace `neonet` : `tcpConnect`, `sockSend`,
`sockRecv`…) est extraite dans **`net/Socket.{hpp,cpp}`**, dont c'est désormais le seul
rôle ; le modem et l'anneau MIDI y sont repointés. `NEOST_FUJI_TRACE` devient
`NEOST_NET_TRACE`. Les programmes ST `MIDITEST.C` / `MODMTEST.C`, qui testent le MIDI
ring et le modem, migrent de `dev/fujinet/` vers **`dev/netdemo/`** avec leur `build.sh`.

**Effet de bord bienvenu sur l'ACSI** : l'opcode `$60` était routé vers le périphérique
virtuel sur une cible ; il retrouve le **rejet strict sur toutes les cibles**, exactement
comme le port de `hdc.c`. NeoST est donc *plus* fidèle qu'avant sur ce point.

**Save-states : v12 → v13.** `FujiDevice` et `Acsi::fujiPending_` quittent le flux, et
les bits de drapeau d'en-tête se décalent (bit1 = EtherNEC, bit2 = UltraSatan, bit3 =
NetUSBee). Les `.state` antérieurs sont refusés avec un message explicite.

**Vérification** : `--tier full` vert — 19 étalons, dont les 11 comparaisons pixel, **0
pixel de différence**. Le retrait est neutre sur tout ce que la suite couvre.

## `docs/FUJINET.md` renommé, et un backend Internet réel pour la NE2000 (2026-08-22)

**Renommage.** `docs/FUJINET.md` devient **`docs/EXTENSIONS.md`** : le fichier documentait
depuis longtemps *toutes* les extensions NeoST — UltraSatan (stockage), NetUSBee, EtherNEC,
modem Hayes, anneau MIDI — alors que son nom n'annonçait que le FujiNet, **qui n'a jamais
existé sur Atari ST** (c'est le seul binding « de référence » du lot, sans matériel
correspondant). Un tableau en tête distingue désormais ce qui a réellement existé de ce qui
est une invention NeoST. `git mv` (l'historique suit), 17 fichiers de références mis à jour.

**`NetBackendSlirp` (en cours).** Le TODO « EtherNEC — backend réel » est attaqué :
`src/net/SlirpBackend.{hpp,cpp}` donne à la NE2000 émulée un accès Internet par **NAT en
espace utilisateur** (libslirp, le routeur de QEMU) — aucun privilège, pas de pcap ni de TAP.
L'ST reçoit 10.0.2.15/24, passerelle 10.0.2.2, DNS 10.0.2.3, DHCP servi par SLIRP. Option
CMake `NEOST_WITH_SLIRP` (pkg-config), drapeaux `--slirp` / `--slirp-restricted`, auto-test
`--slirp-selftest`. **3 vérifications sur 4 passent** (ARP, DHCP, compteurs) ; la sortie
réelle (DNS, opt-in `NEOST_SLIRP_ONLINE=1`) reste à finir — état détaillé, pièges déjà
résolus et pistes dans `TODO.md`, entrée en tête de liste.

Trois pièges de libslirp valent d'être retenus : ses callbacks `register_poll_fd` sont
*deprecated* mais appelés **sans test de nullité** (SIGSEGV à la première socket sortante) ;
`clock_get_ns` doit partir de zéro, sinon toute socket UDP naît « expirée » et meurt au
premier tour ; et SLIRP **ARPe l'invité** avant de lui livrer un paquet — sur un vrai ST
c'est la pile TCP/IP qui répond.

## La CI reconstruit ET recommite le bundle `wasm/` — plus de garde, plus de rouge (2026-08-22)

La démo en ligne est le dossier `wasm/` **commité** (Pages sert la branche). Conséquence :
toute modification de `src/**` le périmait, et la garde `tools/wasm_stamp.sh --check`
rendait la CI **rouge** jusqu'à une reconstruction manuelle — le 2026-08-19, puis le
2026-08-21 (chantier UltraSatan/NetUSBee). La garde faisait son travail (sans elle, la
démo restait périmée en silence) mais elle **signalait** au lieu de **réparer**.

Désormais, sur push de `main`, le job `wasm` de `release.yml` recommite le bundle qu'il
vient de construire : `[skip ci]` pour ne pas boucler, rien de commité s'il est identique
(emcc est déterministe à version d'emsdk égale), et en cas de push concurrent il repart du
nouveau sommet en y redéposant le bundle. Le dossier reste donc dans l'arbre de travail
(`git pull` après le run) et la démo suit les sources sans intervention.
`tools/wasm_stamp.sh` est supprimé.

Essai intermédiaire écarté : déployer Pages depuis l'**artefact** de CI (`build_type=workflow`,
`upload-pages-artifact` → `deploy-pages`). Ça marchait — démo à jour par construction, et le
dépôt n'était plus publié — mais le bundle disparaissait de l'arbre de travail, ce que le
mainteneur ne veut pas. Pages reste donc en `build_type=legacy` (`main/(root)`), avec sa
contrepartie assumée : le dépôt est publié en entier, ROM comprises (cf. `TODO.md`).

## Page Sound : mixeur par source + choix MT-32 / CM-32L (2026-08-21)

Configuration → Sound : **faders** YM2149, son DMA (STE), bruits du lecteur, MT-32 (0-200 %,
100 % = matériel), appliqués à chaud et persistés (`mix_ym=`, `mix_dma=`, `mix_drive=`,
`mix_mt32=`). YM et DMA sont dosés **en amont du LMC1992** (`neost::mixEmulatedFrame` reçoit
deux gains optionnels ; headless et web restent neutres, l'image sonore de référence ne
bouge pas — la voie DMA est rendue seule, dosée, puis le YM rejoint le mix). Même page :
sorties MIDI (GM, CoreMIDI, MT-32) et **modèle Roland Auto / MT-32 / CM-32L** (`mt32_model=`,
réouverture de Munt à chaud ; le chargeur ne retient que les ROM complètes et préfère
CM-32L 1.02, jamais la variante CM-32LN).

## Sorties MIDI hôte : synthé GM, port CoreMIDI, Roland MT-32/CM-32L (Munt) — livraison sans gigue (2026-08-21)

Le MIDI OUT de l'ACIA a enfin des oreilles côté hôte (`src/audio/MidiOutMac.*`, macOS) :
**synthé General MIDI intégré** (DLSMusicDevice) et **port CoreMIDI virtuel « NeoST MIDI OUT »**
(GarageBand, Logic, synthés logiciels). Mesure sur Cubase Lite : tempo exact (pente hôte/ST
1,0007) mais livraison au fil de l'exécution = **gigue ±60 ms** (σ 28 ms), le « bizarre » —
l'émulation avance par rafales de trames. Correctif : **livraison horodatée** — chaque octet est
daté de son cycle 68000 (`MidiAcia::setMidiSinkTimed`), ancré sur l'heure réelle de sa trame
(`emuNext`) + 30 ms d'avance fixe, et délivré par un thread à l'heure dite.
Et l'expandeur que visaient les morceaux d'époque : **Roland MT-32 / CM-32L** via
**libmt32emu (Munt, LGPL 2.1)**, optionnel au configure (`brew install mt32emu`), ROM Roland à
déposer dans `roms/mt32/`. Rendu DANS la sortie audio de NeoST, événements datés à
l'échantillon (`Synth::playMsg(msg, timestamp)`) : l'horloge est l'audio, gigue nulle par
construction (`src/audio/Mt32Synth.*`, `Audio::produceFrame(frameCycles, frameEndCycle)`).
Menu *Machine → MIDI OUT → …* ; `neost.cfg` : `midi_out_gm=`, `midi_out_port=`, `midi_out_mt32=`,
`mt32_roms=`. Traces : `NEOST_MIDI_TRACE` (cycle ST par octet), `NEOST_MIDIOUT_TRACE` (heure hôte).

## Câble de bouclage MIDI débranché par défaut — Cubase Lite charge ses morceaux (2026-08-21)

L'ACIA MIDI rebouclait en permanence OUT→IN (câble de test du diagnostic Atari). Avec le
MIDI Thru de Cubase/MROS, chaque octet émis revenait et repartait : larsen infini, « gel » au
chargement de `JAMMER.ALL` (73 IRQ RX pour 73 TX dans le save-state du gel). La fiche devient
**optionnelle et débranchée par défaut** (`MidiAcia::setLoopback`, `--loopback` branche RS-232
ET MIDI, menu *Machine → MIDI loopback cable*, `midi_loopback=`). Cas détaillé dans
`docs/CASE_STUDIES.md`. Le test « M MIDI » du diagnostic exige donc `--loopback`.

## Fenêtre « Keyboard » : le clavier ST en photo, toutes ses touches cliquables (2026-08-21)

Menu *Windows → Keyboard* (`showKbd=` dans `neost.cfg`) : la photo `pic/Black_Keyboard_AtariST.jpeg`
(décodée par `stb_image`, nouveau `extern/stb`, domaine public) avec une zone par touche →
scancode IKBD (`Ikbd::keyEvent`) : appui tenu tant que la souris l'est, Shift/Control/
Alternate/CapsLock collants (armés d'un clic, relâchés après la touche suivante), surbrillance
et info-bulle `nom ($scancode)`. Les libellés fantaisistes de la photo sont mappés à leur
position sur un vrai ST (grande touche à gauche de Z = Shift gauche, « Splift » = Shift droit,
« Ne » = Insert, « Rel » = Clr/Home, « PgDn » = Delete, vierge sous Tab = `~, pavé
« Num Lock / × ÷ » = ( ) / *). `src/gui/KeyboardWindow.cpp` ; `pic/` est livré par
`stage_free_data.sh`.

## Ctrl+Alt+F : bascule bureau ⇄ borne au clavier (2026-08-21)

Même action que `F8`, sous forme de chord hôte (discipline de `Ctrl+Alt+G` : `F` seul va
toujours à l'IKBD, le relâchement du chord est absorbé). `onKey` dans `src/main.cpp`.

## UltraSatan + NetUSBee : le vrai couple stockage/réseau du ST (2026-08-21)

Le FujiNet virtuel est un binding de référence sans matériel ; l'écosystème ST, lui, a tranché
autrement : **UltraSatan** (SD sur ACSI) et **NetUSBee** (Ethernet + USB sur le port cartouche).
Les deux sont maintenant émulés, OFF par défaut, sans effet sur les étalons.

- **UltraSatan** (`src/io/UltraSatan.*`, hooks dans `Acsi`) : 2 slots = cibles ACSI 0-1 (ID
  réglable en headless), INQUIRY `JOOKIE  UltraSatan` (RMB, n° de slot, v1.20), slot vide =
  NOT READY / medium not present, horloge propre sur les cycles émulés, et les **paquets ICD
  `$20 'US…'`** portés du firmware v1.20 (atarijookie/ce-atari) : `CurntFW`, `RdCl`/`WrCl`
  (magie `RTC`), `RdINQRN`/`WrINQRN`, `RdSt`/`WrSt` (magie `$83 $03 $17`), `RdLog` ; `RdFW`/`WrFW`
  refusés (pas de dataflash émulée). Garde-fou : les paquets `'US'` ne sont routés que sur les
  slots — toute autre cible reste byte-identique à `hdc.c`. **EmuTOS monte C:** depuis une image
  SD générée (`tools/make_usatan_hd.py`, partition GEM FAT16) sans un octet de pilote.
- **NetUSBee** (`src/io/Isp1160.*` + `io/Ne2000` inchangé) : contrôleur hôte USB ISP1160 décodé
  aux adresses du pilote FreeMiNT (`isp116x.h`) — latch `$FA0000`, lecture `$FA8000`, données
  `$FB8000`, commande `$FBC000`, accès MOT avec effets de bord une fois par accès CPU. ID `$6120`,
  reset logiciel, registres OHCI/ISP, hub racine **vide** (2 ports), ATL achevée en
  `DeviceNotResponding`. ⚠ Fenêtre LSB partagée avec le CR de la NE2000, consigné.
- **Tests** : `--usatan-selftest` (15 checks, séquence **LongRW** exacte de `US_CONF` — la première
  version lisait le statut APRÈS la bascule R/W, que le matériel efface : le harnais avait tort,
  pas le cœur) et `--netusbee-selftest` (11 checks, primitives **raw** du pilote — idem : le
  harnais utilisait la variante swappée que le pilote n'emploie pas pour les registres), tous
  deux au palier `fast`. Verdict série **`usatan_netusbee`** : une carte SD générée (16 Mo, GEM
  FAT16) qu'EmuTOS monte en C: et dont il lance `AUTO\USTEST.PRG` — programme 68000 relogeable
  qui pilote les deux cartes comme les logiciels d'époque. Trois règles EmuTOS apprises en chemin
  (`bios/blkdev.c`, `bios/disk.c`) : disque dur présent ⇒ la disquette n'est plus amorcée ; un
  secteur racine exécutable n'est lancé que sur un disque SANS partition reconnue ; FAT12/16 par
  le nombre de clusters (> 4084 ⇒ FAT16) — une partition de 2 Mo était lue en FAT12 et la chaîne
  du PRG cassait. (Et Rwabs ne revient jamais depuis un secteur de boot : Floprd.) Save-states **v12**.
- GUI : case UltraSatan + slot 2 (page Hard Disks), case NetUSBee exclusive d'EtherNEC (page
  Network) ; `neost.cfg` : `ultrasatan=`, `sd2=`, `netusbee=`. Headless : `--ultrasatan`,
  `--ultrasatan-id N`, `--sd1/--sd2 IMG`, `--netusbee`.

## Cuddly Demos ré-activé : l'oracle Hatari n'est pas déterministe (2026-08-19)

L'étalon `cuddly_demos` était **désactivé depuis le 2026-08-01** au motif que « l'animation
est à une PHASE différente » (au mieux 16023 px d'écart, jamais 0). Ce verdict est **réfuté**,
et le coupable n'était pas NeoST.

- **NeoST rend cette démo BYTE-IDENTIQUEMENT à Hatari** : 0 px / 114766 sur **220 trames
  consécutives** (3300-3519 côté NeoST, 3361-3580 côté oracle).
- **Ce qui manquait était la bonne trame oracle.** Hatari fait `Hatari_srand(time(NULL))`
  (`sdl/main_sdl.c`) et tire avec ce RNG la **position angulaire initiale de la disquette**
  (`fdc.c`) : la durée du boot — donc la numérotation des trames de l'AVI — **change d'un run
  à l'autre**. Mesuré : la même trame NeoST tombait sur la trame Hatari **n+61** dans un run
  et **n−2** dans un autre ; deux runs lancés à quelques secondes d'intervalle, eux, sont
  identiques. Un balayage à `frame:` figé ne pouvait pas converger — il cherchait au mauvais
  endroit, pas trop court.
- **Outillage : `oracle_scan: N`.** `hatari_oracle.sh` accepte `HATARI_ORACLE_SCAN` (extrait
  la fenêtre au lieu d'une image) et `run_etalons.py --oracle` retient la trame **identique**
  à la capture NeoST — jamais la « moins pire » : installer une image simplement proche
  figerait un écart au lieu de le signaler. Aucune correspondance ⇒ échec bruyant, et c'est
  alors une vraie divergence. Les **7 étalons qui bootent un disque** en sont équipés.
  La capture NeoST passe donc AVANT l'oracle dans `run_one` (elle sert de clé de recherche).
- Résultat : `cuddly_demos` repasse **actif, `ref_kind: oracle`, `max_diff_px: 0`** — la
  trame retenue par le scan est à **+60** de la nominale et à **0 px**. Plus aucun étalon
  désactivé dans la suite ; `--tier full` vert.

## Découplage juridique de la suite d'étalons + licences dans les paquets (2026-08-19)

Le seul point 🚨 du `TODO.md` — 79 Mo de contenu sous copyright suivi par un dépôt public —
était bloqué par un **couplage technique** : 12 étalons dépendaient de deux ROM Atari, donc
les retirer « cassait mécaniquement la CI ». Ce couplage est levé, sans perdre un pixel de
couverture. Paliers `fast` et `full` verts avant comme après.

- **4 étalons migrés sur EmuTOS, à 0 px près.** `overscan_top`, `trace_odd`, `scroll_8264`
  et `scroll_8265` tournent sur `etos192fr`/`etos256us` au lieu de `tos102uk`/`tos162us`.
  Leur programme est un **secteur de boot autonome** (il pose lui-même résolution, palette,
  base écran) : le TOS ne fait que le charger. Vérifié plutôt que supposé — capture EmuTOS
  vs capture TOS propriétaire = **0 px / 114816**, références `tests/reference/` **inchangées**,
  et l'**oracle Hatari lui-même est byte-identique entre les deux ROM**.
- **ROM absente : deux cas, plus un seul.** `run_etalons.py` sépare ROM libre et ROM
  propriétaire (`rom_is_free()`) : une `etos*` manquante reste un ÉCHEC (dépôt cassé), une
  `tos*` manquante SAUTE l'étalon et le **recense** dans un bloc dédié. Vérifié bout-en-bout
  en retirant les deux ROM : suite **verte** avec 6 étalons déclarés non exécutés, au lieu de
  8 échecs. Reste alors 7 auto-tests + 5 étalons machine (ST ×2, STE ×3).
- **Ce que la confrontation à l'oracle a révélé au passage** : `scroll_8264`/`scroll_8265`
  sont à **0 px** de Hatari → leurs références sont promues `ref_kind: oracle` (PNG 832×552
  commis, `.ppm` supprimés). Mais `overscan_top` est à **194 px (0,17 %)** et `trace_odd` à
  **22 px (0,02 %)** de l'oracle, **sur les premières lignes de trame** — écarts que leurs
  références en self-capture ne pouvaient pas voir. Indépendants de la ROM (mesurés
  identiques sous les deux). Consignés en 11ᵉ passe de `docs/HATARI_DIVERGENCES.md` et dans
  `etalons.json` ; références laissées en `snapshot`, car ni les promouvoir ni les
  re-baseliner ne serait honnête tant que l'écart n'est pas expliqué.
- **Les paquets partaient sans aucune licence.** `stage_free_data.sh` copie désormais
  `licenses/GPL-3.0.txt` (NeoST), `licenses/GPL-2.0.txt` (EmuTOS) et un `THIRD-PARTY.txt`
  qui nomme chaque composant, sa licence et **l'offre de source** ; idem dans l'APK. Les
  **8 vérifications de paquet** de `release.yml`/`pi-borne.yml` échouent maintenant si une
  licence manque — c'est l'absence de cette garde qui rendait la non-conformité invisible.
- **`NEOST_PACKAGE_NO_ATARI_TOS=1`** construit un paquet 100 % libre (EmuTOS seul), gardes
  CI comprises. Le défaut est INCHANGÉ : les paquets bureau continuent d'embarquer
  `tos102uk`/`tos162uk`. Le `TODO.md` prétendait le contraire (« les paquets bureau étaient
  déjà propres ») — corrigé, la décision revient au mainteneur.
- **L'oracle Hatari n'était nulle part.** `extern/hatari` est gitignoré, n'est pas un
  sous-module, et aucun script ne le rapatrie : sur cette machine il était **absent**, alors
  que `CLAUDE.md` et `HATARI_AUTOMATION.md` le décrivaient comme « bâti dans le dépôt ».
  Cloné, bâti (v2.6.1-devel) et la recette écrite — avec les deux options macOS sans
  lesquelles le build échoue : `-DCMAKE_OSX_ARCHITECTURES=arm64` (sinon édition de liens
  x86_64 contre des bibliothèques arm64) et `-DENABLE_OSX_BUNDLE=0` (sinon `ibtool` part en
  `Abort trap: 6` et make **supprime le binaire déjà lié**).

## Passe de cohérence doc ↔ code, 3ᵉ tour (2026-08-19)

Dernier tour, sur les docs restées hors périmètre (CLOSURE_CHANTIER, MOIRA_WINUAE_CONVERGENCE,
HATARI_AUTOMATION, empaquetage Raspberry) et sur les affirmations chiffrées, qui vieillissent
sans prévenir. Palier `fast` vert.

- **La feuille de route disait encore d'attendre l'oracle.** `TODO.md` gardait une section
  « à reprendre une fois l'oracle Hatari bâti » : l'oracle EST bâti, et **cinq de ses six items
  sont faits** grâce à lui (V1, V2, S2, S3, M1). La section dit maintenant ce qui a été traité et
  ce qui reste — beam-sync par-ligne, résidus V3, D3, `UpdateTimers`, arrondi FPU.
- **Le contrôle négatif mort traînait à un deuxième endroit** : `TODO.md` affirmait aussi
  « Détection prouvée : `NEOST_ALIGN_OFF=1` → exit 1 ». Corrigé comme dans `TEST_SOFTWARE.md`.
- **Chiffres re-mesurés plutôt que recopiés** : le palier `fast` était annoncé à ~0,1 s / ~0,3 s
  dans deux docs — il fait **~3 s** aujourd'hui (il a absorbé le round-trip save-state, le
  contrôle de la disquette livrée et quatre auto-tests de plus). La liste des auto-tests P0 et
  celle des clés relues par `--from-cfg` ont été alignées sur le code au même endroit.
- **Deux sondes d'instrumentation citées comme utilisables n'existent plus** : `NEOST_EXC_DIAG`
  (NeoST) et `NEOST_HAT_IPLDIAG` (Hatari patché). `MOIRA_WINUAE_CONVERGENCE.md` le dit désormais
  en tête — les mesures restent valables, les commandes non. Les 27 autres `NEOST_*` du doc ont
  été vérifiées vivantes une par une.
- **Dernières ancres ré-ancrées** : `updateGlueState` (Shifter, +600 lignes de dérive),
  `recordSyncWrite`, `restartVideoCounter`, `dacTable`, les quatre sites `envFlag` de
  `CLOSURE_CHANTIER.md`, `lineLenOn_`, le latch de bordure gauche dans `TODO.md`. Après quoi le
  balayage automatique ne remonte plus que des faux positifs (symboles Hatari, homonymes).

## Passe de cohérence doc ↔ code, 2ᵉ tour (2026-08-19)

Suite de la passe du jour, sur ce qu'elle avait explicitement laissé de côté : le reste des
ancres `fichier:ligne`, et les docs qui n'avaient pas encore été confrontées au code (KIOSK,
FUJINET, TEST_SOFTWARE, TODO, empaquetage). Palier `fast` vert avant comme après.

- **Cinq divergences CORRIGÉES étaient encore décrites comme des défauts ouverts** dans
  l'inventaire maître — dont une **HAUTE** et deux **ÉLEVÉES**. `HATARI_DIVERGENCES.md`
  annonçait leur correction dans le chapeau de la 3ᵉ passe, mais les entrées détaillées, elles,
  n'avaient jamais été retouchées : SCU jamais réinitialisé (`Scu::reset(bool cold)` existe et
  est appelé), propagation des NaN FPU (l'opérande réel est renvoyé quiété), SNaN→SNAN
  (`flag_signaling` distinct → `EXC_SNAN`), INQUIRY ACSI `buf[4]` (valeur fixe 31), masques
  FPCR/FPSR (`&0xFFF0` / `&0x0FFFFFF8`). Idem plus bas pour **S3** (gain LMC ×2) et **S4**
  (table DAC mesurée), que le tableau des priorités donnait pourtant ✅. Toutes marquées, avec
  le *avant* conservé et l'ancre du correctif. Un inventaire qui liste comme à faire ce qui est
  fait coûte une deuxième fois le travail.
- **Le compteur `$FF8909/0B/0D` « au cycle » était porté depuis le 2026-08-06** (`liveCounter`
  ≙ `DmaSnd_GetFrameCount`) mais restait en « Reste » dans `CYCLE_ACCURACY.md` et en TODO. Seule
  la confrontation à l'oracle de la quantification HBL du refill reste ouverte — c'est ce qui est
  écrit maintenant.
- **Un contrôle négatif qui ne contrôlait plus rien** : `TEST_SOFTWARE.md` donnait
  `NEOST_ALIGN_OFF=1 … --spec512-selftest doit échouer`. La variable a disparu du code —
  vérifié : le test sort **0**. Le vrai garde-fou est la première vérification du test, qui
  ÉPINGLE `kSpec512AlignCyc` à −25 ; c'est elle qui est documentée.
- **Inventaire des étalons refait** : la doc en listait une poignée et disait Union Demo « à
  rapatrier » alors que `etalons.json` en compte **19** (7 auto-tests + 12 étalons machine,
  `union_demo` présent mais `optional`). La liste des auto-tests P0 ignorait `--msa-selftest`,
  `--fuji-selftest`, `--enec-selftest` et `neost-selftest`.
- **`--fuji-selftest` fait 17 vérifications, pas 11** (`EXTENSIONS.md`) — les cas-limites ACSI
  (`count=0` ⇒ 256, plafond MODE SENSE, reset) ont été ajoutés sans que le compte suive.
- **L'APK Android a une interface depuis le 2026-08-11** (menu décalqué de la borne,
  `src/android/AndroidMenu.cpp`) ; `CLAUDE.md` disait encore « pas d'interface ». Ce qui reste
  vrai, et qui est conservé : il n'a jamais tourné sur un appareil réel.
- **Frontends recomptés** : l'en-tête de `CMakeLists.txt` parlait de « deux frontends » et
  `IMPLEMENTED.md` de `neost` + `neost-headless` — il y en a quatre (plus `neost_net` et
  `neost-selftest`). Le sélecteur `--cpu musashi|moira` y était encore annoncé comme un choix,
  dix lignes sous le paragraphe qui explique le retrait de Musashi.
- **Reste des ancres `fichier:ligne` ré-ancrées** (Scc, Shifter, StxImage, GemdosHd, SoftFloatX80,
  MidiAcia, DmaSound, Fpu, Acsi…) : plusieurs pointaient à des centaines de lignes de leur sujet.
- Commentaire du menu borne dans `main.cpp` : « index action 0..4 » pour six actions bouclées
  modulo 6, et une liste d'actions qui s'était arrêtée à trois.

## Passe de cohérence doc ↔ code (2026-08-19)

Relecture croisée de la documentation et du code, sans changement de comportement
d'émulation. Méthode : extraction mécanique de ce que la doc AFFIRME (chemins, cibles,
options, symboles, variables d'environnement, `fichier:ligne`) puis confrontation à
l'arbre. Le palier `fast` est vert avant comme après.

- **La release livre 8 paquets, la doc en annonçait 7.** `release.yml` construit et
  attache l'APK Android depuis le 2026-08-11 (son job `publish` COMPTE 8 et échoue
  sinon), mais `README.md` et `DEV.md` étaient restés à 7 — le tableau public des paquets
  ne mentionnait même pas l'APK. Ligne ajoutée, avec sa réserve (« pas d'interface »).
- **L'arborescence `src/` de `DEV.md` datait d'avant le découpage de `main.cpp`.** Elle
  ignorait `gui/`, `util/`, `net/`, `android/`, `tests/`, et une dizaine de composants
  `io/` (Acsi, Fpu, GemdosHd, Ne2000, Scc, StxImage, MediaScan) — c'est-à-dire la carte
  qu'on donne à lire à quelqu'un qui arrive. Refaite sur les listes de sources réelles,
  `neost_net` incluse.
- **`neost-selftest` n'était listé nulle part** alors que `run_all.py --tier fast` en
  fait son PREMIER pas : la ligne de build de `CLAUDE.md` et le « pas de tests unitaires »
  de `DEV.md` le rendaient invisible.
- **Commentaires de code qui contredisaient le code.** Les cinq signalés par l'audit
  `HATARI_MAPPING` du 2026-07-08 — jamais traités depuis — sont corrigés : « préemption
  DORMANTE » (fausse dans le modèle BLOC, qui est le DÉFAUT ; dormante seulement sous
  `NEOST_SYNC_DISPATCH`), en-tête `Scheduler.hpp` « Phase 1 : 3 sources, quantum ligne »
  (une vingtaine de sources, quantum à l'événement), « le blitter est ABSENT : NeoST ne
  l'émule pas » dans `Bus.cpp` (il l'émule, la plage est dé-fautée selon
  `machineHasBlitter`), l'intro `Mfp.hpp` « strict nécessaire : Timer C » (le MFP est
  quasi 1:1 avec `mfp.c`), et le `regs_[7]=0xFF` de `YM2149.hpp` qui laissait croire
  qu'Hatari fait pareil (micro-écart désormais écrit noir sur blanc). Un commentaire faux
  coûte plus cher qu'une absence de commentaire : il fait chercher au mauvais endroit.
- **Huit options du headless étaient analysées mais absentes du `--help`** — `--mono`,
  `--shot-every`, `--shot-from`, `--keys-at`, `--joy-at`, `--joy-script`, `--mouse-at`,
  `--version` : documentées dans `DEV.md`, utilisées par l'outillage, invisibles pour qui
  lance le binaire. Ajoutées (et le commentaire de `--from-cfg`, qui listait les clés
  relues, remis d'accord avec la boucle qui les lit).
- **Renvois morts.** `disks/utils/` (c'est `disks/etalons/`), `docs/SOUND_HATARI_DIFF.md`
  cité comme existant alors qu'il a été supprimé, `NEOST_ALIGN_OFF` retiré du code,
  `DmaSound::onFrameEnd` et `kioskAreSiblings` qui n'existent pas (`fifoRefill` et
  `neost::areSiblingImages`), `gemdos/BUILD`, un lien Markdown cassé.
- **`fichier:ligne` ré-ancrés** dans `CYCLE_ACCURACY.md` et `HATARI_DIVERGENCES.md` là où
  ils tombaient sur du code sans rapport (Blitter, Bus, Cpu68k, Fdc, Mfp, YM2149,
  Machine). Ces ancres dérivent à chaque édition : `HATARI_DIVERGENCES.md` le dit
  maintenant en tête — **c'est le symbole cité qui fait foi**, pas le numéro.

## Chasse aux bugs : auto-test EtherNEC dépendant du compilateur, `--from-cfg` amnésique (2026-08-17)

Campagne de recherche de défauts. Deux angles : **ASan+UBSan** sur toute la suite
(auto-tests, étalons, **51 jeux du corpus × 900 trames**) et **fuzzing** des parseurs
d'entrée non fiable (4000 mutations de `.stx`, 120 de `.st`/`.msa`/`.dim`). Résultat côté
mémoire : **aucun défaut** — le cœur d'émulation et les parseurs durcis tiennent. Les
trois défauts trouvés sont ailleurs, tous du même genre : une règle écrite **deux fois**,
ou une expression dont le résultat dépend du compilateur.

- **Auto-test EtherNEC : verdict décidé par le compilateur.** La lecture de l'en-tête de
  paquet tenait en `rd(0x10) | (rd(0x10) << 8)` — or les opérandes de `|` ne sont **pas
  séquencés** en C++17 et chaque `rd(0x10)` fait AVANCER le Remote DMA. Les deux octets
  de longueur pouvaient donc être pris à l'envers : l'auto-test lisait `0x2400` au lieu
  de 36. Vert en Release, **ROUGE** sur la même source compilée avec sanitizers — c'est
  ainsi qu'il est sorti. Un gate dont le verdict dépend du choix du compilateur ne garde
  rien : il serait passé rouge sur le premier portage ou la première montée de toolchain.
  Une lecture par instruction.
- **`--from-cfg` perdait le lecteur B, le modem et l'EtherNEC.** Le headless a son PROPRE
  lecteur de `neost.cfg` (dette déjà notée le même jour, ci-dessous) et il ignorait
  `diskb=`, `modem=` et `ethernec=` — trois clés que le GUI écrit, les deux dernières
  juste à côté des `fujinet_*` toutes relues, elles. Rejouer une config dans le headless
  démarrait donc **sans** disquette B ni réseau, sans un mot, alors que `--diskb`,
  `--modem` et `--ethernec` existent et fonctionnent.
- **Le rognage de ligne avait divergé.** Le lecteur GUI retire `\r` **et** les blancs de
  queue (correctif CRLF de la 0.5.2) ; la recopie côté headless ne retirait que le `\r`.
  Un `machine=st ` suivi d'une espace y retombait donc en silence sur la machine par
  défaut — exactement le défaut que le rognage GUI corrige, resté vivant dans le second
  lecteur. La règle devient `appconfig::trimConfigLine`, **une** définition pour deux
  appelants, verrouillée par 8 cas dans `neost-selftest` (**84 → 92**).

Reste, inchangé : le headless garde son propre *aiguillage* de clés (il résout en plus
les chemins relatifs au dossier du cfg). Seule la règle de rognage est désormais partagée.

## Chemins hôte unifiés, logique pure testable, `main.cpp` dégrossi (2026-08-17)

Chantier d'architecture né du constat des issues #37/#38 : la discipline du projet
s'arrête à la frontière de l'émulation. Tout ce qui est *autour* — couche hôte, données
livrées, frontend — n'avait ni module, ni test, ni gate.

- **`src/util/HostPath` : UNE définition de « chemin absolu ».** Il y en avait quatre,
  toutes écrites à la main sur la règle Unix « ça commence par `/` » : `GemdosHd`
  (corrigé la veille), les deux résolveurs de `main.cpp`, et le lambda `resolve` de
  `--from-cfg` côté headless — où le défaut de #37 était **toujours vivant**, clé
  `gemdos=` comprise. Le style de chemin (`Posix` / `Windows`) est un **paramètre
  d'exécution**, pas un `#ifdef` : c'est ce qui rend la sémantique Windows exerçable
  depuis un Mac ou une CI Linux. Personne ne pouvait le faire, donc personne ne l'a fait,
  et le lecteur C: est resté mort sur tous les paquets Windows depuis la 0.5.1.
- **Nouvelle cible `neost-selftest`** (`tests/selftest_logic.cpp`, **84 cas**) pour la
  logique qui n'a besoin ni de machine ni de ROM, et que le headless ne peut donc pas
  couvrir. Câblée au palier `fast` — un test qu'aucun script n'exécute pourrit.
- **`main.cpp` : 4981 → ~4250 lignes**, en trois unités qui n'avaient rien à faire là.
  `gui/AppConfig` (structure `Config`, analyse, écriture atomique, profils) entre dans
  `neost_core` : sans dépendance GUI, il devient **testable**, d'où les nouveaux cas
  d'aller-retour `parseConfigLine` ↔ `writeConfigKeys` (une clé écrite mais jamais relue
  est un réglage muet, invisible au démarrage), de bornage des valeurs hostiles et de
  neutralisation des noms de profils. `gui/UiCommon` (pictogrammes + `IconButton`) et
  `gui/MediaPages` (pages Disquettes / Cartouche / Disque dur / Réseau) sortent côté GUI ;
  elles s'y prêtaient sans réécriture, ayant déjà la discipline « une page ne fait rien,
  elle pose des requêtes ».

Reste identifié, non fait : le headless garde **son propre parseur** de `neost.cfg`
(`--from-cfg`), deuxième lecture du même format — à faire converger sur `gui/AppConfig`.

## La CI teste enfin le PAQUET, pas seulement son binaire (2026-08-17)

Les deux seuls défauts jamais signalés sur un paquet publié (issues #37 et #38, la veille)
avaient **la même racine** : le smoke-launch de la release amorçait le binaire — `--version`,
500 trames d'EmuTOS, capture non uniforme — et s'arrêtait là. Il n'ouvrait ni la **disquette
livrée** ni le **disque dur GEMDOS**, c'est-à-dire précisément les deux données que le paquet
embarque. Un lecteur C: mort sur tout Windows et une `diskA.st` sans système de fichiers ont
donc traversé plusieurs releases sans qu'une seule ligne rouge apparaisse.

Nouveau `tools/smoke_package.sh`, appelé par les **6 jobs** qui exécutent le paquet
(`linux-bionic`, `linux-arm64`, `raspberry`, `pi400`, `macos`, `windows`) — les 15 lignes
dupliquées dans chacun disparaissent au passage. Quatre phases :

1. version annoncée = version du paquet (contrôle existant) ;
2. boot EmuTOS 500 trames + capture non uniforme (existant, via
   `tools/check_ppm_nonuniform.py`) ;
3. **disquette livrée** : structure FAT12 de la copie DU PAQUET
   (`check_disk_assets.py --image`, nouvelle option) **et** montage réel par l'émulateur
   du paquet (le FDC doit journaliser la géométrie) ;
4. **HD GEMDOS sur chemin ABSOLU au format natif de l'hôte** (`cygpath -w` sous MSYS2) :
   le montage doit aboutir en C: **et** aucun accès ne doit être refusé par le bac à sable.
   C'est exactement la forme `D:\a\…` qui échouait sous Windows.

Vérifié sur les deux régressions : avec l'ancienne `diskA.st` écrasée le smoke sort en
échec à la phase 3, avec un montage GEMDOS qui rate il sort en échec à la phase 4.


## Retours 0.5.2 : HD GEMDOS sous Windows, disquette livrée (2026-08-16)

Deux défauts signalés par Christian Zietz (EmuTOS) sur la **0.5.2 Windows** —
issues [#37](https://github.com/habib256/neost/issues/37) et
[#38](https://github.com/habib256/neost/issues/38).

- **HD GEMDOS : tout chemin Windows était traité comme RELATIF.** `makeAbsoluteName`
  (port de `File_MakeAbsoluteName`) ne connaissait que la règle Unix « absolu = commence
  par `/` ». Sous Windows un chemin absolu commence par une **lettre de lecteur**
  (`C:\Temp\atari`) ou une racine **UNC** (`\\serveur\partage`) : le dossier glissé sur
  la fenêtre était donc préfixé du répertoire courant → `C:\…\NeoST-0.5.2\C:\Temp\atari`,
  « GEMDOS folder not found » sur un dossier pourtant valide. Ajout de
  `isAbsoluteHostPath` (lettre de lecteur + UNC) et normalisation `\` → `/` des chemins
  hôte à l'entrée (`makeAbsoluteName`, et le retour de `getcwd`, lui aussi en `\`), le
  reste du fichier comparant déjà en `/` (comme `physicalCanon`). `cleanFileName` ne
  rabote plus « `C:/` » en « `C:` » (racine du lecteur ≠ dossier courant du lecteur).
  Aucun effet sur Unix/macOS (montages absolus, relatifs et `../` revérifiés).
- **`disks/diskA.st` livrée n'était plus une disquette.** Écrasée par un test d'écriture
  secteur (commit `828bc87`, juin 2026), elle partait dans **tous** les paquets avec un
  motif binaire à la place du système de fichiers : BPB absurde, aucun secteur de boot,
  inutilisable sous TOS. Regénérée par `tools/make_floppy.py` (FAT12 720 Ko, 9x2,
  `LISEZMOI.TXT` + `NEOST.TXT` + dossier `PROGS`), avec un **numéro de série** non nul
  (détection de changement de disquette par le TOS). Vérifiée de bout en bout : sur une
  copie de travail munie d'un `EMUDESK.INF` qui ouvre `A:\*.*` au boot, le bureau EmuTOS
  liste bien le contenu (« 497 bytes used in 4 items »).
  Nouveau gate `tools/check_disk_assets.py` au palier **fast** (BPB + chaînes FAT +
  égalité bit à bit avec le générateur) : l'image ne peut plus être écrasée en silence.

## Capture souris sans bouton central (2026-08-15)

Le clic molette reste la bascule principale, avec **Ctrl+Alt+G** comme raccourci de
secours dans les frontends bureau et Web pour les trackpads et souris à deux boutons.
Seul le chord **Ctrl+Alt+G** est réservé à l'hôte ; `G` seul reste transmis normalement
à l'IKBD.

## Super Hang-On : phase MFP sans dérive (2026-08-14)

Les timers MFP A/B/C/D conservent désormais leur échéance en unités de **1/256 de
cycle CPU**, comme `CYCINT_SHIFT` dans Hatari. Auparavant chaque recharge tronquait
séparément la conversion MFP→CPU (par exemple 40106 au lieu de 40106,238 cycles pour
le Timer C 200 Hz) : la phase dérivait progressivement par rapport au faisceau et aux
écritures YM, terrain commun aux rares lignes raster transitoires et aux événements
musicaux manqués de *Super Hang-On*. L'auto-test MFP couvre l'accumulation sur 25
périodes. La phase fractionnaire est sérialisée ; save-state **v11**.

Deux défauts de présentation amplifiaient les symptômes : le bureau désactivait la
**VSync**, ce qui pouvait couper une image à une ligne aléatoire (tearing hôte), et un
seul underrun audio imposait ensuite **85 ms de silence** avant de reprendre. La VSync
est réactivée avec la boucle de rattrapage à échéance absolue (elle maintient le temps
émulé même si un swap bloque), et la ré-amorce après underrun descend à environ 20 ms,
au moins la taille d'un bloc CoreAudio. Le premier amorçage conserve la latence choisie.

## Réseau : FujiNet + modem Hayes + EtherNEC + anneau MIDI (2026-08-12)

Première ouverture de la machine émulée sur le réseau — **quatre extensions NeoST**,
toutes **OFF par défaut**, sans équivalent Hatari (`docs/HATARI_DIVERGENCES.md` §
Extensions), **sans effet sur les étalons** (réseau jamais ouvert par `run_all.py`).
Réf. complète : [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md). Principe : `neost_core` reste sans
socket ni thread ; une nouvelle lib **`neost_net`** (frontends) fait l'I/O (option CMake
`NEOST_WITH_NET`, forcée OFF sur WASM/Android).

- **FujiNet virtuel** sur le bus ACSI (opcode vendeur $60, devices Fuji $70 + N1:-N8:).
  Déport de protocole HTTP/TCP/JSON et **montage d'images distantes** (démarrer une
  disquette HTTP sans un octet de code ST — validé **0 px** vs montage local). Backends
  live (sockets) / rejeu (déterministe) / hors ligne. Lib 68000 + `NWGET.TOS`
  (`dev/fujinet/`). Panneau GUI **Network**, clés `neost.cfg`. Save-state **v10**.
- **Modem Hayes** RS-232 (`--modem`) → pont TCP réel pour STiK/STinG, terminaux, BBS ;
  a nécessité `Mfp::receiveByte` (injection RX cadencée, `Scheduler::SERIAL_RX`).
- **EtherNEC** : NE2000 émulée sur le port cartouche (`--ethernec`), pour les pilotes
  STinG/MiNTnet/MagiCNet historiques ; exclusive d'une cartouche montée.
- **Anneau MIDI réseau** (`--midi-net`) : MIDIMaze jouable en ligne.

Auto-tests fil déterministes ajoutés au palier `fast` : `--fuji-selftest` (11/11),
`--enec-selftest` (5/5). Tier **full vert** (pixels inchangés). Save-state v10 :
`FujiDevice` + `Ne2000` + file RX MFP sérialisés, flags d'en-tête GEMDOS/FujiNet/EtherNEC.

## 0.5.2 — la 0.5.1, mais réellement livrée (2026-08-10)

**Aucun changement fonctionnel par rapport à la 0.5.1** : mêmes 7 paquets, même cœur
d'émulation. La 0.5.1 n'a jamais reçu ses binaires — son job `wasm` échouait, donc
`publish` (qui attend les 7 paquets) restait `skipped` et le tag pointait sur une
Release vide. Cette version reprend le même contenu sur une CI verte.

Ce qui a été corrigé pour y arriver est décrit au chantier du 2026-08-10 ci-dessous :
bundle WebAssembly reconstruit (il servait encore l'ancien défaut Mega STE + TOS Atari)
et empreinte de fraîcheur rendue reproductible d'une machine à l'autre.

## 0.5.1 — Windows, et le vrai paquet Pi 400 (2026-08-10)

Deux paquets s'ajoutent aux cinq de la 0.5 ; le cœur d'émulation est inchangé.

**Windows x64.** `NeoST-<ver>-windows-x86_64.zip` : on déballe, on lance `neost.exe`,
il n'y a rien à installer. Bâti en **MinGW-w64** (MSYS2/MINGW64) et non MSVC — le code
est écrit pour GCC/Clang et Moira exige C++20, donc la chaîne se réutilise telle quelle
au lieu de porter les options et les dépendances vers vcpkg. **Tout est lié en
statique** (libgcc, libstdc++, winpthread, GLFW) : `packaging/windows/build_mingw.sh`
inspecte les imports du binaire et REFUSE le paquet s'il dépend d'une DLL non système,
parce qu'une DLL manquante est invisible en CI (MSYS2 les a dans son `PATH`) et fatale
chez l'utilisateur. Le paquet n'est **pas signé** : SmartScreen prévient au premier
lancement. Le job CI tourne sur `windows-latest` et **exécute réellement** le binaire
produit (`--version`, boot EmuTOS 500 trames, capture non uniforme).

Portage nécessaire, quatre points — aucun changement de comportement sur POSIX :
`main.cpp` résout le dossier de l'exécutable par `GetModuleFileNameW` (la variante W :
un chemin accentué ressort en mojibake avec la version ANSI, et plus rien n'est trouvé) ;
`Acsi.cpp` et `Fdc.cpp` abandonnent `<sys/stat.h>` pour `std::filesystem` (la
write-protection reste la permission d'écriture du propriétaire, ce que Windows dérive
de son attribut « lecture seule » — même sémantique qu'Hatari) ; `GemdosHd.cpp` remplace
`realpath()` par `std::filesystem::canonical` et `statvfs()` par `GetDiskFreeSpaceExW`.
⚠ La canonicalisation Windows renormalise les séparateurs en `/` : tout le fichier
compare avec `PATHSEP`, et un retour en `\` aurait fait échouer le test de préfixe du
bac à sable GEMDOS — donc rabattu chaque accès sur la racine, en silence.

**Paquet Pi 4 / Pi 400.** `NeoST-<ver>-pi400-aarch64.AppImage`, compilé
`-mcpu=cortex-a72` (~10-20 % sur Moira). Il existait déjà, mais seulement dans
`pi-borne.yml`, un workflow manuel dont les artefacts n'étaient attachés à aucune
Release. `raspberry-aarch64` reste ce qu'il a toujours été et ce qu'il doit être :
aarch64 **générique**, du Pi 3 au Pi 5. En cas de doute, c'est le générique.

La release passe donc de 5 à **7 paquets** ; le job `publish` compte 7 et échoue sinon.

## 0.5 « Newborn » — première release taguée (2026-08-10)

Premier tag du projet. « Newborn » parce que c'est la première fois que NeoST sort du
dépôt sous forme de paquets : la machine est complète et se tient debout toute seule,
mais elle vient de naître. Ce qui suit récapitule l'état livré ; le détail par
sous-système est dans les sections datées ci-dessous.

**Interface et journaux en anglais.** Toute l'UI (barre de menus, fenêtre
`Configuration` et ses onze pages, débogueur, joystick, effets CRT, mode borne, barre
d'état, infobulles, messages transitoires) et **tous les messages de journal** —
`neost-headless --help` inclus — sont désormais en anglais. Les commentaires du code et
la documentation restent en français. Les étiquettes de journal (`[FDC]`, `[headless]`,
`[Bus]`…), les noms d'options et les champs de trace sont inchangés : rien de ce qui
analyse cette sortie ne bouge. Unités normalisées `Ko/Mo` → `KB/MB`.

**Le matériel émulé.** Quatre profils — ST, Mega ST, STE, Mega STE — de 256 Ko à 4 Mo de
ST-RAM, avec le matériel optionnel présent ou absent selon le modèle (68000 8/16 MHz +
cache et socket **FPU MC68881** sur Mega STE). Cœur 68000 **Moira** cycle-exact.
Shifter + Glue (bordures, overscan, tricks de résolution, **Spectrum 512**, scroll fin
STE), MFP 68901, ACIA 6850 + IKBD, FDC WD1772 (`.st`/`.msa`/`.dim` inscriptibles, `.stx`
Pasti), DMA/ACSI, blitter, YM2149 + son DMA STE + Microwire/LMC1992, RTC.

**Ce qu'on peut en faire.** Disque dur **GEMDOS** (dossier hôte monté en C:) et image
**ACSI**, **save-states** complets (v9, empreinte de config vérifiée), **débogueur**
(breakpoints, watchpoints, symboles, pas-à-pas instruction, désassemblage, hexa,
registres), **mode borne** plein écran pilotable à la manette, **effets CRT** opt-in, et
un `neost-headless` déterministe (traces façon MAME, captures PPM, dumps RAM/audio/série)
qui sert d'outil de diagnostic et de banc de non-régression.

**Validation.** `tools/run_all.py --tier full` passe intégralement : auto-tests logique
(glue 36, spec512 15, bus 12, MFP 16, MSA 51 — 0 échec), verdicts série de la cartouche
de diagnostic, cycle-bench, provenance des références, et les étalons pixel comparés à
**0 pixel d'écart** (dont `nocooper` / `nocooper_greetings` en overscan med-res et les
diaporamas Spectrum 512, référencés sur l'**oracle Hatari**).

Deux étalons ne gardent rien, ce qui ne dit RIEN du logiciel qu'ils visent :
`union_demo` est ignoré faute de disque optionnel, et `cuddly_demos` est désactivé faute
de **référence** — il n'y a aucune image dans `tests/reference/` pour la trame 3400
(animation centrale), donc rien à comparer. **The Cuddly Demos tourne bien** en
512 Ko ST + TOS 1.02 UK (`--machine st --mem 512k roms/tos102uk.img`) : écran-titre
complet et conforme. C'est l'outillage de non-régression qui manque, pas l'émulation.

**Paquets.** Cinq artefacts à la 0.5 (sept depuis la 0.5.1), avec leurs sommes SHA-256 : AppImage Linux
x86_64 (plancher glibc 2.27), AppImage Linux aarch64, **deux** paquets Raspberry —
`raspberry-aarch64` GÉNÉRIQUE (Pi 3 → Pi 5, aucun `-mcpu`, PGO+LTO) et `pi400-aarch64`
taillé pour le Cortex-A72 du Pi 4/400 (~10-20 % sur Moira, mais il ne démarre pas sur un
cœur plus ancien) —, `.dmg` macOS Universal 2, bundle WebAssembly. Pas de paquet Windows :
les cibles sont macOS Silicon et Linux. Contenu embarqué : liste explicite tenue
par `packaging/stage_free_data.sh` (EmuTOS, `tos102uk`/`tos162uk` des profils 520 ST /
1040 STE, `diskA.st`, polices, échantillons de lecteur) — un garde-fou refuse toute
autre ROM. ⚠ `tos102uk`/`tos162uk` sont des **ROM Atari sous copyright** : leur
redistribution est un choix assumé du projet, pas une donnée libre.

## Closure : l'image rejoint l'oracle — scroll hardware STF 4 px / stab med (2026-08-12)

Suite (et fin du volet visuel) du chantier Closure : après le crash au boot
(chantier précédent), la démo tournait mais **hachée** — logo en damier à
marches, cartons texte et photo aux couleurs striées. L'enquête (dossier
[`docs/CLOSURE_CHANTIER.md`](docs/CLOSURE_CHANTIER.md) § Cycle 6) a exonéré une
à une toutes les données (bitmap RAM, adresses par ligne, écritures palette —
11 306/11 314 identiques à l'oracle à une constante près) grâce à deux outils
neufs : un **oracle instrumenté** (`[LADDR]` dans le Hatari du dépôt : adresse
du raster à chaque ligne, deltas invariants à l'ancrage) et le **re-rendu
modèle en boucle fermée** — un pipeline Python nourri des données d'Hatari
lui-même, qui produisait le damier là où l'image d'Hatari est lisse : preuve
que l'ingrédient manquant du modèle était aussi celui du renderer.

Cet ingrédient : **le scroll hardware 4 px du STF** (`video.c:3946-3990`, qui
cite nommément « 'Closure' demo Troed/Sync »). Le retrait de bordure gauche
par bascule hi→med→lo déplace chaque ligne de 1 à 13 px selon le cycle de la
bascule retour — le « X-DISTING » de la démo — et le matériel réalise ce
déplacement en **désalignant les plans** : l'offset d'origine en octets fait
charger les bitplanes dans les mauvais registres. Port dans `renderGlueFrame` :
table par ligne (offset source, shift effectif) relative au repère calibré —
13→(+4,+5), 9→(+2,+1), 5→(0,−3), 1→(−2,−7), stab 0→(−2,−8) — l'offset
s'applique en octets à la source (la permutation de plans émerge du décodage,
comme le chemin med l'avait établi).

Deuxième pièce : **kSnapLead** — 8 octets de garde en tête des captures
par-ligne (`lineSnap_`), pour que les offsets sources négatifs restent dans le
slot. Le premier essai (repli RAM) tuait le logo d'intro SYNC : cet écran
single-buffer dessine et efface son logo en course avec le faisceau, la RAM de
fin de trame est déjà vide — précisément l'artefact que la capture au faisceau
prévient.

Résultat : logo d'intro net, grand logo lisse (les 5 discontinuités restantes
sont mesurées à l'identique sur l'oracle : bords de lettres, résidu NUL),
cartons texte et photo impeccables — **parité visuelle**. Leçons de méthode au
dossier, dont une majeure : **Hatari est non-déterministe run-à-run sur cette
démo** (ancrage de boot) — les canaux d'animation ne se comparent JAMAIS par
VBL absolu, seulement par invariants (deltas par ligne, séries de motifs,
cohérence interne). Diag `NEOST_WATCH=hex` ajouté (watch d'écriture bus daté,
coût nul désarmé). Validation : `--tier full` 39/39 vert, menu Cuddly,
Enchanted Land, Super Hang-On et Lethal Xcess pixel-identiques. ⚠ Closure se
joue en ST + tos102uk + 1 Mo (512 Ko : refus fidèle ; chemin STE non porté —
FIXME assumé chez Hatari aussi).

## Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)

La démo **Closure** de Sync (`disks/etalons/closure.msa`, ST 1 Mo + TOS 1.02 UK)
crashait au boot (opcode illégal `$19C0` auto-généré) là où Hatari l'exécute. Un
travail d'oracle en cinq cycles (dossier complet :
[`docs/CLOSURE_CHANTIER.md`](docs/CLOSURE_CHANTIER.md)) a remonté la chaîne causale
au cycle près : la démo classe le *wakestate* de la machine en mesurant le compteur
vidéo à travers des bascules 60/50 Hz beam-racées, et NeoST datait l'écriture du
retour 50 Hz de la ligne 64 à 56 (> `Line_Set_Pal` 55, Freq_match refusé) là où
Hatari mesure 54 — ligne restée à 508 cycles, grille −4, right-off de la ligne 65
manqué, 44 octets perdus, delta `$A2` au lieu de `$CE`, verdict 0, file d'épreuves
corrompue, crash.

**Le correctif** (`Shifter::recordSyncWrite`) : la datation `fcRaw + 2` constante
devient une datation par **parité de la position de l'accès dans l'instruction** —
`+2` quand `cyclesIntoInstr() ≡ 2 (mod 4)` (la classe historique `move Dn,(An)`/abs,
tout le parc calibré inchangé), `+0` quand `≡ 0` (la classe `move An,(An)` du
classificateur de Closure, que Moira place 2 cycles après WinUAE). C'est la
transposition de la loi Hatari CE (`Cycles_GetInternalCycleOnWriteAccess` :
position de l'accès + 4). ⚠ Un premier essai « début d'instruction + 4 » uniforme
cassait nocooper de 19 361 px (les `move` vers abs.w exigent start+8) — la parité
réconcilie tout. `NEOST_SYNC_MODE=0` restaure l'ancienne datation pour l'A/B.
Validation : `--tier full` 39/39 vert (nocooper oracle et les 3 diapos spec512
compris), menu Cuddly trame 3400 pixel-identique, A/B pixel-identique sur
Enchanted Land, Super Hang-On et Lethal Xcess (2600 trames chacun).

S'ajoutent, issus de la même enquête (fidélité Hatari, étalons verts à chaque pas) :

- **Timer B positionné par ligne réelle** (`Machine::onTimerB`,
  `Shifter::timerBPosForLine`/`timerBFrameCycleForLine`) : la position du tir suit
  le DE réel de la ligne (Glue live, `(DE_start|DE_end) + 24` comme
  `Video_TimerB_GetPosFromDE`) au lieu d'une position fixe ; re-check du callback
  sur l'ÉCHÉANCE planifiée (`tbScheduledAt_`, robuste au service quantifié par
  STOP). Mesuré : 580/763 tirs à la cible Glue sur le balayage per-line de Closure.
- **MFP fidèle au reset** (`Mfp.cpp`) : GPIP initialisé à `0x00` (Hatari
  `mfp.c:523`) et bits 6 (RI) / 3 (GPU idle) au repos BAS dans `gpipInput()` —
  la table d'identité machine de Closure (`$2E22F`) converge à l'octet près.
- **Diags d'enquête** (zéro coût hors env) : `NEOST_COL_DIAG` (datation des
  écritures palette, appariable au `--trace video_color` d'Hatari),
  `NEOST_NO_SNAP` (neutralise la capture par-ligne), `[GLUP]`/`[VC]`/`[render]`
  enrichis, `NEOST_WRITE_DIAG`/`NEOST_TB_TRACE`.

Reste ouvert (consigné au dossier § Cycle 5) : le logo animé de l'effet 2 est
haché chez NeoST (interférence bitmap×palette : le remplisseur de listes de
couleurs de la démo publie sa vague plus tard dans la trame que chez Hatari —
chantier d'ordonnancement CPU intra-trame, suspects Timer B fallback / latences
IRQ / e-clock, toutes les mesures archivées).

## CI verte : bundle web reconstruit, et une empreinte qui ne dépend plus de la machine (2026-08-10)

Le job `wasm` de `release.yml` bloquait la 0.5.1 : sa garde de fraîcheur refusait le
dossier `wasm/` commité, et le job `publish` (qui attend les 7 paquets) restait donc
`skipped` — **aucune Release n'était attachée au tag**.

**La garde avait raison.** Le commit « démo par défaut en ST 1 Mo / EmuTOS » avait changé
`src/web/main_web.cpp` sans reconstruire le bundle : `wasm/index.wasm` contenait encore
l'ancien défaut Mega STE + TOS Atari. Le bundle est reconstruit
(`-DNEOST_WEB_FREE_ONLY=ON`, 9,0 Mo au total) et vérifié dans un Chromium headless — la
démo boote bien sur `Atari ST · 1 MB` / `etos192us.img`, disquette A montée, sans erreur
de page.

**Mais l'empreinte, elle, avait tort aussi.** Elle ne retombait sur la même valeur qu'à
machine identique, ce qui aurait fait rougir la CI *sans* qu'aucune source bouge :
`find | sort` classe selon la **locale** (le poste macOS en `en_US.UTF-8`, le runner en
`C`, et un `/` ou un `_` suffit à départager deux chemins dans l'ordre inverse), `find`
compte les fichiers **non suivis** traînant dans `src/`, et `sha256sum` n'existe pas sur
un macOS sans coreutils. `tools/wasm_stamp.sh` liste désormais par `git ls-files` (tri
par octets, fichiers suivis seulement), recompose lui-même chaque ligne
« empreinte + chemin » et accepte `sha256sum`, `shasum` ou `openssl` — vérifié
identique entre les trois.

**Et l'artefact part avant la garde** (`if: always()`) : quand elle se déclenche, le zip
que le job vient de construire EST le bundle à recommiter, donc on le récupère depuis la
CI sans installer emsdk. Marche à suivre dans `DEV.md` § *Builds spécialisés*, qui
pointait encore le `deploy-web.yml` supprimé.

## CI : 8ᵉ paquet — l'APK Android entre dans release.yml (2026-08-11)

Nouveau job `android` dans `release.yml`, sur le modèle des sept autres : chaque
push/PR vérifie que l'APK se construit, un tag l'attache à la Release
(`NeoST-<ver>-android-arm64-debug.apk` — signé clé de DEBUG, installable tel quel ;
le projet n'a pas de clé de store et n'en aura pas dans le dépôt). Le job `publish`
compte désormais **8** paquets et ramasse aussi les `.apk`.

Le job rejoue exactement la recette locale : JDK 17 **complet** via setup-java (un
JRE n'a pas `jlink`, dont AGP a besoin — piège documenté), composants SDK épinglés
aux versions du README (NDK 27, CMake 3.22, API 34) sur le SDK préinstallé du
runner, `fetch_sdl.sh`, `build_apk.sh debug` (garde-fous bibliothèques/assets
intégrés), puis vérification STATIQUE du manifeste (`aapt dump badging` : paquet,
activité lançable, arm64-v8a) — pas d'appareil ni de KVM sur les runners ; le cœur
arm64 est validé par ailleurs (bit-exact sous qemu, cf. packaging/android/README.md).

Avant de pousser, le chemin CI a été **répété dans un clone frais** du dépôt
(checkout vierge → sous-module imgui → fetch_sdl → build_apk) : c'est ce test qui
prouve que le dépôt commité contient tout — le poste de dev, lui, avait déjà tout
sous la main.

Au passage, le job `wasm` du push précédent était tombé au rouge sur sa garde de
fraîcheur — à raison : `SOURCE_STAMP` avait été écrit AVANT le `git add` complet,
et l'empreinte (assise sur `git ls-files src/**`) a changé quand les nouveaux
fichiers Android sont entrés dans l'index. Le bundle, lui, était bon : reconstruit
pour vérifier, il ressort **identique au bit près** au commité (même md5) — emcc
est reproductible à version fixe sur la même machine. Empreinte réécrite ; leçon :
`--write` toujours APRÈS le stage complet.

## Plein écran WASM : zoom adaptatif (2026-08-11)

Le plein écran de la démo web montrait le CADRE COMPLET, bordures comprises — l'image
utile flottait, petite, au milieu des bandes. Il applique désormais le **zoom
adaptatif** du mode borne : cadré sur la ZONE ACTIVE (rectangle matériel, jamais au
pixel → zéro saccade), et **buffer entier dès qu'une démo ouvre les bordures**
(hystérésis ~0,6 s). En fenêtré, rien ne change : le « moniteur » de la page montre
les bordures, c'est son charme.

- **Calcul partagé, pas recopié** : `stContentRegion` (latches d'hystérésis compris)
  quitte `main.cpp` pour `core/Framing.cpp` — bureau, kiosk et WASM appellent la même
  fonction. C'était la prochaine copie divergente en puissance, après `AudioMix` (son)
  et `MediaScan` (ludothèque) cette même semaine.
- Le shell signale `fullscreenchange` au cœur (`neost_set_fullscreen`) — l'écouteur
  couvre aussi la sortie par Échap, que le bouton ne voit pas.
- **Piège mesuré, pas supposé** : en plein écran, le port GLFW d'Emscripten
  redimensionne LUI-MÊME le canvas à la taille de l'écran (640×400 demandés, 800×600
  imposés) — compter sur la taille intrinsèque du canvas pour le ratio aurait ÉTIRÉ
  l'image. Le letterbox est donc fait au viewport GL (recette de `drawStKiosk` et du
  frontend Android), et le canvas est rendu à Emscripten pendant le plein écran ;
  `syncCanvasSize` compare à la taille RÉELLE du canvas pour reposer le ratio fenêtré
  à la sortie.

Vérifié dans Chrome headless (Puppeteer, clic de confiance sur le vrai bouton) :
l'image plein écran mesure un ratio de **1,605** (zone active = 1,600 attendu ; le
cadre complet ferait 1,507, l'étirement écran 1,333), et la sortie de plein écran
restaure le canvas 832×552. Le repli overscan n'a pas été rejoué en navigateur : sa
logique est le code du bureau, déplacé tel quel.

## Paquet Android : premier APK qui tourne (2026-08-11)

Quatrième plateforme. `packaging/android/build_apk.sh` produit un **APK arm64-v8a**
(Android 5.0+) : la machine démarre sur EmuTOS, l'image et le son sont là, la souris se
pilote au doigt et une manette physique tient le port joystick 1.

**Le portage n'est pas celui du GUI, c'est celui du WEB** — et ce n'est pas un choix
esthétique : `src/main.cpp` rend en OpenGL mode immédiat (`glBegin`/`GL_QUADS`) et
pilote son interface avec `imgui_impl_opengl2`, deux choses qui n'existent pas sur
Android. Le frontend web, lui, rendait déjà en **GLES 2** et produisait son son au
modèle « push ». `src/android/main_android.cpp` en est la transposition : même shader,
même chaîne audio partagée (`core/AudioMix.cpp`, extraite la veille), même cadence sur
le **temps émulé** — un tour de boucle exécute 0, 1 ou 2 trames selon ce que le temps
réel réclame, jamais « une trame par image écran ».

Le cœur est repris **tel quel** : aucune ligne de `neost_core` n'a bougé. C'est le
dividende du découplage « le cœur ne dépend pas du GUI ».

- **SDL2** fournit ce que GLFW ne sait pas faire ici (fenêtre, contexte GLES, cycle de
  vie, tactile, manettes, audio). Vendorisé **non commité** dans `extern/SDL2` comme
  Hatari — `packaging/android/fetch_sdl.sh` le récupère.
- **Branche `if(ANDROID)` du CMakeLists racine**, sur le modèle exact de `if(EMSCRIPTEN)` :
  on ne construit que le cœur et le frontend de la plateforme. Gradle appelle ce
  CMakeLists — pas de définition dupliquée de `neost_core`.
- **Données embarquées : EmuTOS + `diskA.st` seulement** (~1 Mo), avec un garde-fou qui
  refuse tout autre fichier. Aucun TOS Atari, aucun jeu : le Play Store est plus strict
  que nos paquets de bureau. Déballage dans le stockage interne au 1er lancement.
- **Entrées v1** : glissé = souris relative (le bureau GEM se pilote ainsi), appui bref
  = clic gauche, deux doigts = clic droit, manette SDL → port 1.

**Validation sans appareil.** Ni `/dev/kvm` ni téléphone ici, donc l'APK est vérifié
statiquement (bibliothèques natives, assets, manifeste, classes SDL dans le dex,
`SDL_main` exporté) — et le **cœur** est validé sur l'architecture cible autrement :
compilé pour ARM64 Linux et lancé sous `qemu-aarch64`, il rend une image et un son
**identiques au bit près** au x86-64 (`cmp` sur PPM et WAV). Perf : 1000 trames ST en
7,1 s sous QEMU, qui coûte lui-même un facteur 5 à 10.

Trois pièges consignés dans `packaging/android/README.md` : `jlink` absent des JRE
headless (le plugin Android en a besoin, et le message ne le dit pas), Gradle 8.1 du
gabarit SDL2 qui refuse le JDK 21 (d'où Gradle 8.9 + AGP 8.5.2), et
`-DNEOST_ANDROID_APP=OFF` pour bâtir le cœur seul sans SDL.

**Interface : le menu borne, décalqué (même jour).** Plutôt qu'inventer une interface
mobile, on reprend la grammaire du **menu borne** — elle a été pensée pour être lue à
distance et pilotée sans clavier, ce qui est exactement la contrainte d'un téléphone :
voile sombre et machine EN PAUSE, ludothèque en rangées énormes avec le disque inséré
en vert et les **suites** du jeu en cours teintées et remontées en tête, **insérer ne
redémarre pas** (seul `RESTART` relance), et une page **clavier** ancrée en bas où la
machine continue de TOURNER — c'est ce qui permet de répondre à un « PRESS SPACE ».

Le tri de la ludothèque n'est pas recopié : `kioskScanDisks` est extrait en
**`io/MediaScan`**, partagé par la borne et Android (scan borné, détection des suites
par préfixe/suffixe communs, ordre de proximité). Vérifié : monté sur un *Blood Money*,
l'autre version du même jeu ressort en 2ᵉ position.

Deux écarts assumés avec la borne, dictés par le support : les rangées sont **tapables**
(pas seulement navigables au curseur), et les actions passent sur une **rangée
horizontale** — empilées comme sur un téléviseur, elles ne laissaient que deux jeux
visibles sur un écran de téléphone en paysage.

**`neost-menu-preview`** : le menu ne dépendant que d'ImGui et de `io/MediaScan`, une
cible de bureau (`EXCLUDE_FROM_ALL`) le dessine dans une fenêtre au format d'un
téléphone. C'est elle qui a rattrapé l'erreur du premier jet — des tailles en pixels
multipliées par l'échelle alors que la police l'était déjà : rangées deux fois trop
hautes, deux jeux visibles, actions hors cadre. Sans appareil sous la main, dessiner
une interface à l'aveugle n'est pas une option.

**Chasse aux bugs (même jour), 8 corrections** — presque toutes trouvées en comparant
mon code à ce que la borne fait DÉJÀ, la recette exacte étant à trois écrans de la
table de touches que j'avais recopiée :

- **injection touche/clic** : la borne MAINTIENT 4 trames puis relâche, et refuse
  toute nouvelle injection pendant le maintien. Mon premier jet faisait le clic
  down+up dans la même trame (ratable par un jeu qui scrute chaque VBL) et laissait
  un 2ᵉ tap rapide écraser le relâchement en attente — touche « collée » côté ST,
  le bug même que le commentaire kiosk décrit ;
- **clic fantôme** : taper le bouton MENU envoyait aussi un clic gauche au ST
  (gate `WantCaptureMouse`), et un FINGERUP avalé par l'interface désynchronisait
  le compteur de doigts (le tap suivant passait pour un clic droit à deux doigts) ;
- **boucle libre** : depuis que le menu est redessiné à chaque itération, swap
  immédiat + `Delay(1)` ≈ 50 rendus par trame émulée — vsync ON (repli si refusé),
  la cadence d'émulation restant sur le temps émulé ;
- **data race** : `g_primed` (thread audio) était écrit par le thread principal au
  retour de veille — retiré, l'anneau se gère seul ; underruns passés en atomique
  et JOURNALISÉS (~1 msg/5 s, comme le natif) ;
- **contexte EGL perdu en veille** : texture/programme/VBO recréés au retour au
  premier plan (écran noir muet sinon, sur les appareils qui ne préservent pas le
  contexte) ; troncation UTF-8 du pied de page calée sur un bord de point de code.

**Ce n'est pas fini** : pas de stick virtuel, pas d'import de disquettes (SAF), pas de
sélecteur de ROM ni de réglages, pas de sauvegarde d'état, pas d'effets CRT — et rien
n'a tourné sur un appareil réel.

## Son de la démo WASM : les samples redeviennent audibles (2026-08-11)

Symptôme rapporté : dans le navigateur, « les samples ne s'entendent presque pas ».
La mélodie passait, la batterie non.

**Cause.** La chaîne de mixage vivait en TROIS copies : `Audio::produceFrame` (GUI),
le dump `--sound-dump` du headless — dont le commentaire disait déjà « même chaîne
que » — et le frontend web. Cette troisième copie était restée sur l'ANCIENNE API :
la page TIRAIT des échantillons quand son `ScriptProcessorNode` réclamait un bloc
(~43 ms) et le cœur synthétisait alors en lisant les registres du YM **en direct**.

Or tout ce qui fait un sample sur ST module le son SOUS la trame : un digidrum écrit
le registre de volume à plusieurs kHz, le sync-buzzer réarme l'enveloppe en rafale,
les bruitages DMA durent quelques millisecondes. Échantillonner ça une fois par bloc,
c'est n'en garder qu'un point sur mille : la modulation disparaît, et il ne reste que
ce qui varie lentement — la mélodie. Le son n'était pas « trop faible », il était
**aplati**.

**Correctif.** La chaîne devient une unité du cœur, `core/AudioMix.cpp`, appelée par
les trois frontends : YM horodaté (`synthesizeFrame`), DMA STE horodaté (`mixStereo`),
HPF, gains et tonalité LMC1992, dans cet ordre — celui qui a été calé contre les WAV
oracles. Le web produit désormais le son **par trame émulée**, juste après `runFrame`,
comme le natif ; la page ne fait plus que mettre en file et sortir.

Détails qui comptent :

- **`setCycleClock` armé côté web** (PSG et son DMA). C'est la ligne sans laquelle
  rien ne marche : `synthesizeFrame` rend le jeu de registres « audio », que SEULS les
  événements horodatés mettent à jour — sans horloge, la machine est muette. Vérifié
  en le manquant : la sortie tombait à zéro absolu.
- **Sortie stéréo** (elle était mono) : le DMA STE est stéréo et le LMC1992 panoramique.
- **AudioWorklet** quand le navigateur le sait, repli automatique sur
  `ScriptProcessorNode` (déprécié) sinon. Le mixage vit alors sur le thread audio : un
  à-coup du thread principal — qui porte l'émulation ET le rendu — ne coupe plus le son.
- **File d'attente avec coussin de 90 ms**, amorçage, et **asservissement de débit** :
  la page renvoie sa profondeur de file, le cœur ajuste de ±8 échantillons par trame
  (≤ 0,8 % de hauteur, inaudible) pour absorber la dérive entre l'horloge de
  l'AudioContext et celle de la machine. Garde-fou des deux côtés : une sortie qui ne
  consomme pas (contexte suspendu avant le geste utilisateur) ne fait plus enfler la
  file de ~380 Ko/s.
- **Curseur de volume** dans la page, appliqué par le cœur en rampe anti-clic.

**Nouvel étalon : `tools/make_digidrum_test.py`.** Une disquette bootable qui joue un
digidrum — mixeur YM à $3F (ni tonalité ni bruit, seul le DAC de volume sort) et Timer A
à 7 979 Hz écrivant une table de 8 points → carré de ~997 Hz. C'est le test qui
DISCRIMINE : une synthèse « en direct » ne peut pas le rendre. Le disque `make_dmasnd_test`,
lui, joue un flux continu et sortait au même niveau AVANT comme APRÈS — il mesure le
niveau, pas la fidélité temporelle.

Mesures (Chrome headless, analyse spectrale de la sortie réelle du navigateur) :

| digidrum ~997 Hz | avant | après | référence native |
|---|---|---|---|
| raie dominante | 211 Hz (fantôme) | **1008 Hz** (1 case de FFT) | 996 Hz |
| saillance | ×6 | **×28** | ×104 |
| niveau | −19,8 dBFS | **−13,7 dBFS** (volume 80 %) | −12,7 dBFS |

Non-régression du natif prouvée au bit près : `--sound-dump` avant/après l'extraction
donne des WAV **identiques** (`cmp`), sur le test DMA STE et sur une démo ST.

## Profils de réglages nommés (2026-08-10)

`neost.cfg` **était** déjà écrit tout seul à chaque changement — mais il n'y a qu'UNE
configuration courante, et l'émulateur sert des attelages incompatibles : une démo
Spectrum 512 veut 512 Ko + TOS européen (50 Hz), un crack veut 1 Mo, une image `.stx`
veut son lecteur B. Refaire la manœuvre à chaque fois, c'est exactement ce que la barre
d'état du 2026-08-07 a montré comme source n°1 de faux rapports de bug.

**Page `Profiles`** (fenêtre Configuration, ou `Machine → Settings profiles…`) :
on nomme la configuration EN VIGUEUR, on la retrouve d'un clic. Un fichier
`profiles/<nom>.cfg` par profil, à côté de `neost.cfg` et **au même format** —
lisible, éditable, copiable d'une machine à l'autre. `Load` / `Overwrite` / `Delete`
(en deux temps : le bouton devient `Delete?` + `Cancel`).

Un profil enregistre les réglages, pas l'état de la machine : modèle, RAM, FPU, ROM,
supports montés (A, B, cartouche, GEMDOS, ACSI), moniteur, CRT, son, entrées. Il laisse
volontairement dehors l'**horloge** (`rtc=`, état machine), les **dossiers ROM de la
borne** (`kiosk_romdir=`, propre à l'installation) et la **disposition de l'interface**
(`dock=`, `showXxx=`, `uiVersion=` — cousins d'`imgui.ini`) : rappeler un profil ne doit
pas déplacer les fenêtres de l'utilisateur.

Trois points de mise en œuvre, tous conséquences de choix déjà faits dans le fichier :

- **Un seul format, deux lecteurs.** `parseConfigLine` / `writeConfigKeys` /
  `writeConfigAtomic` sont extraits de `loadConfig`/`saveConfig`. Charger un profil, c'est
  partir de la config courante et lui appliquer les lignes du fichier : ce qu'un profil
  **ne dit pas** ne change pas, sans liste de recopie champ par champ à tenir à jour.
  L'écriture atomique (tmp + rename, échec = ancien fichier intact) profite aux profils.
- **Application par les requêtes existantes.** Charger pose `reqRebuild` (`applyConfig`
  refait déjà modèle/RAM/FPU/ROM/cartouche/HD/moniteur/FDC en une reconstruction) et,
  pour les lecteurs — qu'`applyConfig` conserve délibérément —, les requêtes normales de
  montage, qui valident l'image avant d'écrire quoi que ce soit.
- **Nom de fichier assaini.** Le champ est libre : séparateurs de chemin, caractères de
  contrôle et réservés Windows sont retirés, points et espaces de bord rognés, nom vide
  refusé (`../../evil` → `evil.cfg`, dans `profiles/`). Les accents, eux, passent.

**En borne, rien ne s'écrit** : les profils restent consultables et chargeables, mais
`Save`/`Overwrite`/`Delete` sont grisés et doublés d'une garde côté boucle — l'invariant
« la borne repart identique » vaut aussi pour ce dossier.

**Au passage : le son du lecteur était un réglage sans mémoire.** La case « Floppy drive
sound » se cochait, se décochait… et repartait à ON au lancement suivant : `drivesound=`
n'existait pas. Clé ajoutée. Le câblage (brancher `DriveSound` sur l'`Audio`, armer le
sink `FdcSound`) suit désormais la **disponibilité** des échantillons et non le réglage,
sinon démarrer son coupé rendait la case sans effet pour toute la session ; et la case est
grisée si `roms/drivesound/` manque, au lieu de mentir.

La rangée de préréglages matériels en haut de la fenêtre s'appelle maintenant `Presets:`
(520 ST / 1040 STE / Mega STE) — elle ne garnit que les champs « en attente », là où un
profil est une configuration complète de l'utilisateur.

## Interface : une fenêtre « Configuration » unique + barre d'état (2026-08-07)

Réorganisation de la GUI. Le diagnostic tenait en trois points : **trois idiomes pour la
même action** (une cartouche se montait par le menu *et* par une fenêtre, un disque dur en
tapant un chemin *ou* par une fenêtre, une disquette par une fenêtre seulement), un menu
`Machine` **fourre-tout** (actions + configuration matérielle + réglage d'émulation +
Quitter), et surtout **aucun affichage de l'état courant** — or les deux « bugs » signalés
ce jour-là (démo déchirée, jeu qui plante) étaient des faits de configuration invisibles :
ROM `us` en 60 Hz NTSC, et 512 Ko là où le crack veut 1 Mo.

**Fenêtre `Configuration`** (⚙ dans la barre d'outils, `Machine → Configuration…`),
ancrable et non modale : colonne de navigation à gauche (Machine · Mémoire · ROM/TOS ·
Disquettes · Disques durs · Cartouche · Écran · Son · Entrées · Émulation · Borne), page à
droite, rangée de profils en haut (520 ST / 1040 STE / Mega STE). Elle **absorbe** six
sous-menus et les **trois fenêtres-bibliothèques** (Disk/Cart/Hard Disks, supprimées) : il
n'y a désormais qu'**une** façon de monter un support. Elle ne fait rien elle-même — tout
sort en requêtes consommées en fin de trame, la discipline des anciennes bibliothèques.
La page ROM affiche **50 Hz PAL / 60 Hz NTSC** (en orange) à côté de chaque image, d'après
le suffixe pays.

**« Appliquer et redémarrer »** : modèle, RAM, FPU et ROM ne relancent plus la machine à
chaque clic. Ils sont mis **en attente**, le pied de page les compte (« 3 réglages
matériels en attente ») et un seul bouton reconstruit une fois — avec le rattrapage TOS
≥ 2.06 du Mega STE (`pickTosForMachine`) au passage. Les **montages** restent immédiats :
monter est une action, pas un réglage.

**Barre d'état permanente** : `Mega STE | 4 Mo | tos206fr | 50 Hz PAL | A: … | B: … |
C: gemdos/ | 50,1 fps`. Chaque segment est cliquable et ouvre SA page. C'est le remède
direct aux faux rapports de bug ci-dessus.

**Lecteur B en GUI.** Le cœur le gérait depuis toujours (`Fdc::loadImage(path,1)`,
`--diskb` du headless) ; seule l'interface l'ignorait — alors que Lethal Xcess ne DÉMARRE
qu'avec son disque 2 monté. Chaque ligne de la ludothèque a maintenant deux boutons
`[A] [B]` ; mémorisé (`diskb=`).

**Glisser-déposer** sur la fenêtre : un DOSSIER se monte en C: (GEMDOS), une image
`.st/.msa/.dim/.stx` va dans le lecteur A, une image de disque dur en ACSI, un TOS devient
la ROM. `.img` étant ambigu (roms/, carts/ et hd/ en sont tous pleins), l'arbitrage se fait
sur la **taille et l'en-tête** (BRA.S `$602E` + ≤ 512 Ko = TOS ; ≤ 128 Ko = cartouche ;
au-delà = disque dur), pas sur l'extension. Ignoré en borne (config figée).

**Barre de menus ramenée à quatre entrées** — Machine (actions + états + borne + Quitter),
Affichage (moniteur, zoom, CRT, ancrage), Fenêtres (**inspection seulement** : hex, CPU,
joystick, débogueur), Aide (**liste des raccourcis**, jusqu'ici nulle part). La barre
d'outils ne porte plus que des verbes (⚙ ⟳ ⏻ ◐ + volume) : ses bascules de fenêtres
faisaient doublon avec le menu.

**Dossier `hd/`** (+ `hd/README.md`, contenu gitignoré) : un **dossier** dedans = un lecteur
GEMDOS, un **fichier** image = un disque ACSI. Le scan des images n'est pas récursif, sinon
les `.img` rangés dans un lecteur GEMDOS seraient proposés comme disques durs.

Migration : `neost.cfg` gagne `diskb=`, `showCfg=`, `uiVersion=` (les `showDisk=/showCart=/
showHd=` d'avant sont ignorés) ; `uiVersion` resème **une fois** la disposition ancrée,
sans quoi un `imgui.ini` existant garderait des nœuds pour des fenêtres disparues et
laisserait la fenêtre Configuration flotter au-dessus de l'écran ST.

Validé en GUI (captures à l'appui) : montage GEMDOS → barre d'état `C: gemdos/` ; profil
Mega STE → « 3 réglages en attente » → Appliquer → `[Bus] TOS chargé : tos206fr` et barre
d'état `Mega STE | 4 Mo | tos206fr` ; lecteur B → `B: diskA.st` ; page ROM avec ses badges
50/60 Hz ; **mode borne intact** (`--kiosk` : plein écran, aucun chrome). ⚠ Non faits, et
c'est ce que la colonne de gauche est faite pour accueillir : pause/avance rapide,
capture d'écran, protection en écriture, imprimante/RS-232, plein écran hors borne.

## Effets CRT : version GLSL choisie à l'exécution (débloque le Raspberry Pi) (2026-08-07)

Sur la borne Pi, activer les effets CRT échouait avec « **shader indisponible : GLSL 1.50
is not supported. Supported versions are: 1.10, 1.20, 1.30, 1.40, 1.00 ES, 3.00 ES** » : le
préambule `#version 150` était **codé en dur** dans `OpenGLShader.cpp` alors que le V3D des
Raspberry Pi (Mesa) plafonne à **GLSL 1.40**. Le corps des shaders CRT, lui, n'utilise que
des constructions **GLSL 1.30** (`in`/`out`, `texture()`, `fwidth()`) — il n'y avait rien à
réécrire, seulement à cesser d'exiger 1.50.

Le dialecte est maintenant déduit de `GL_SHADING_LANGUAGE_VERSION` puis essayé **en cascade
150 → 140 → 130** (`#version 300 es` si le contexte est GLES natif — Pi en KMS/Wayland,
Emscripten). La cascade est un filet et pas une coquetterie : un pilote peut annoncer une
version et la refuser dans *ce* contexte, seule la compilation réelle tranche. Les échecs
des tentatives intermédiaires sont silencieux et `errorOut` est vidé en cas de succès —
sinon le panneau afficherait « shader indisponible » alors que la pile est prête.

Diagnostic : une ligne au démarrage dit ce qui a été retenu **et** ce que le pilote annonce
— `[CRT] GLSL 140 (pilote : 1.40)`.

Validé bout en bout sous Mesa llvmpipe avec la version forcée (`MESA_GL_VERSION_OVERRIDE` /
`MESA_GLSL_VERSION_OVERRIDE` — ⚠ le pilote propriétaire NVIDIA les ignore, il faut
`LIBGL_ALWAYS_SOFTWARE=1 __GLX_VENDOR_LIBRARY_NAME=mesa`) : pilote 4.60 → 150, **1.40 → 140
(cas Pi)**, 1.30 → 130, chaque fois « pile d'effets CRT prête » et, capture de fenêtre à
l'appui en 1.30, l'image bien rendue à travers la pile. ⚠ **Pas encore rejoué sur le Pi
lui-même** ; la ligne `[CRT] GLSL …` le confirmera. Une pile limitée à GLSL 1.20/ES 1.00
échouerait encore (il faudrait repasser en `attribute`/`varying`/`texture2D`/
`gl_FragColor`) — ce n'est pas le cas du Pi 4. Le reste de la pile (FBO `GL_RGBA8`, VAO)
passe sans retouche sur V3D.

## IACK MFP +4 cyc (raster Super Hang-On verrouillé à l'oracle) + chaîne son STE fidèle (2026-08-06/07)

**IACK MFP vectorisé : 12 → 16 cycles** (`Cpu68k.cpp`, `g_iackMfp`). Mesuré à l'oracle
Hatari **instrumenté** sur Super Hang-On EN JEU (banc souris déterministe + `--trace
video_color` + diag `[HEXC]` étendu à la position vidéo) : la chaîne fixe « exception
Timer B → handler → `stop #$2100` → HBL pendante prise au stop » fait 144 cycles chez
Hatari, 140 chez NeoST — le `CPU_IACK_CYCLES_MFP_CE=12` d'Hatari (« not measured ») ne
compte pas le cycle bus d'IACK lui-même. Après correction, l'histogramme des écritures
palette du raster in-game est **verrouillé à ±1 point** sur ~2 500 trames (1re écriture
de paire {104..128}, réveil STOP 40/40/20 inchangé et déjà exact). C'était la cause des
« lignes transitoires » de SHO — aucun des candidats de la 5ᵉ passe. Nouveaux outils :
`NEOST_PAL_TRACE_ALL` (trace palette cumulative par trame), `NEOST_RAISE_DIAG`/
`NEOST_RAISE_WINDOW` (fenêtre de différé ipl_fetch, opt-in — mesuré : les frontières de
prise d'IRQ d'Hatari CE correspondent au commit SANS différé), événements fifo
`leftdown`/`leftup` ajoutés à l'oracle. Étalon `nocooper` recalé d'une trame (méthode de
sa note, 0 px bit-identique). Détail complet → `docs/HATARI_DIVERGENCES.md` § 10ᵉ passe.

**Son STE — chaîne de sortie alignée sur Hatari** : signe DMA **×−1** (le LMC1992 inverse
le canal DMA — phase relative YM↔DMA) ; **HPF sous-sonique déplacé sur le MIX YM+DMA** en
STE (le YM entre brut dans le mix, comme sound.c/dmaSnd.c — DC du DMA filtré), GUI +
`--sound-dump` + WASM ; correcteur LMC1992 en **plateaux 1er ordre Savinkoff**
(118.2763/8438.756 Hz, port exact — remplace le RBJ 2e ordre 200/8000) ; horloge YM
**250 663 Hz** réels (MCLK/128 — l'ancien 250 000 jouait ~4,6 cents bas). Validation :
selftests + tier full verts, étalon `make_dmasnd_test` (fetch au faisceau) inchangé.

**Événements échus dispatchés au point d'IACK** (`NEOST_IACK_SYNC`, défaut ON) — port du
`CycInt_Process()` que Hatari appelle juste avant la séquence d'IACK (newcpu.c:2938-2946) :
un timer expirant dans la fenêtre « frontière d'instruction → IACK » n'avait pas posé son
bit IPR quand le vecteur MFP était élu. Mesuré : un événement est échu à **5,7-7 % des
IACK**. Le dispatch **rebase le quantum** au préalable (`Cpu68k::rebaseQuantumAndSync`),
comme le saut STOP : sans ce rebase le temps est compté deux fois et tout le raster glisse
de ~16 cycles — régression attrapée par le banc SHO avant commit.

**Bug hunt (workflow 6 chasseurs + vérification adversariale) — 12 correctifs**, dont :
niveau DMA STE **−6 dB** (le ÷4 d'Hatari pré-compense AUSSI le ×2 des gains LMC —
`kDmaGain` −0.1875) ; `reconfigure` à chaud qui perdait le placement du HPF (STE↔ST) ;
chaîne LMC non gatée et `adjustMachineForTos` absent côté **WASM** (YM +6 dB sur ST,
TOS incompatible = écran figé) ; **scroll fin STE par ligne** dans le re-rendu fenêtré
(`renderGlueFrame` appliquait la valeur de fin de trame à tout l'écran → save-state
**v9**, capture `lineScrollSnap_`) ; bit `LOOPING` forgeable dans un save-state
(pointeur-membre nul en Release) ; $FFFA31-3F void (0xFF, sans wait-state) au lieu de
RAM cachée ; $FF8900/8920 fidèles ; `--load-state` qui écrasait `--joy` ; défauts de
config annoncés. Détail → `docs/HATARI_DIVERGENCES.md` § 10ᵉ passe (bug hunt).

## Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.* Résumé : entrée précédente.

**Chantier « lignes transitoires Super Hang-On » — ✅ CAUSE TROUVÉE ET CORRIGÉE**

**Cause racine : l'IACK MFP vectorisé était 4 cycles trop court** (`g_iackMfp` 12 → **16**,
`Cpu68k.cpp`). Aucun des candidats classés de la 5ᵉ passe (seuil spec512, attribution ligne
376+carry, HBL coalescé, troncature MFP) n'était la cause.

**Banc forgé (réutilisable)** : repro in-game SHO headless — script souris daté (`--mouse-at
1300`, clics titre, tenue accélérateur 700 trames/pas de classe, nitro = token `3` = 2 boutons,
SPACE ×4 pour « no music », accélérateur tenu en course) → course AFRICA déterministe,
~2 500 trames tracées `NEOST_PAL_TRACE_ALL=1` (nouveau : mode cumulatif « frame N » de
NEOST_PAL_TRACE, `Shifter.cpp`). Oracle : `--cmd-fifo` temps réel + événements **`leftdown`/
`leftup` AJOUTÉS à `control.c`** + `--trace video_color` en course + **[HEXC] étendu**
(position vidéo `hbl=`/`lc=` + `pc=`, vecteurs MFP inclus — `newcpu.c`, gate
`NEOST_HAT_IPLDIAG`). Diff : `compare.py` (scratchpad) — activations (paires idx 2+3, pc 1b30)
par ordinal.

**Mécanique élucidée (jeu, per-HBL)** : Timer B (fin de DE, ligne n−1) interrompt la boucle
principale à lc 404-416 → handler `$1ad6` : push ×3, `clr.b $fffffa1b`, lit `$FF8244.l`
(pc 1ae2), **`stop #$2100`** ($1ae8) → l'HBL de la ligne n, PENDANTE depuis lc 0 (masquée
IPL 6 pendant le handler), est prise À LA FRONTIÈRE DU STOP (cas niveau-sensible, pc0=$1aec)
→ handler HBL `$1b30` écrit couleurs 2+3 (1re écriture de paire, lc ~104-124) ; le stop
suivant ($1b10) est réveillé par l'HBL de la ligne n+1 à lc 0 (2e écriture, lc 68-76).

**Mesures (oracle instrumenté, 2 runs in-game ~20 000 exceptions)** :
- réveil STOP : **EXACT avant comme après** — écritures {68 : 40 %, 72 : 40 %, 76 : 20 %}
  identiques au point près des deux côtés ; exceptions à lc 0 pile.
- frontières d'entrée Timer B : identiques (lc {404, 408, 412, 416} aux mêmes poids) → le
  modèle « raise+commit à la frontière, sans différé ipl_fetch » est CONFIRMÉ fidèle
  (`NEOST_RAISE_WINDOW`, nouveau mécanisme opt-in de différé, mesuré : K>0 SUR-diffère —
  défaut 0).
- chaîne FIXE « exception TB → handler → stop → prise HBL » : **Hatari 144 cyc, NeoST 140**
  → +4 sur l'IACK (le `CPU_IACK_CYCLES_MFP_CE=12` d'Hatari — « not measured » — ne couvre
  pas le cycle bus d'IACK lui-même).
- après correction : histogramme 1re écriture {104 : 16,7/16,0 ; 108 : 24,5/25,9 ;
  112 : 23,9/23,8 ; 116 : 18,8/17,7 ; 120 : 10,4/10,8 ; 124 : 2,4/1,8} (NeoST/Hatari) —
  **verrouillé à ±1 pt partout** sur du code in-game vivant.

Effet de bord assumé : le boot glisse d'une trame (Timer C ×milliers d'IACK) → étalon
`nocooper` RECALÉ 6801→6802 par la méthode documentée dans sa note (0 px bit-identique à
l'oracle à la trame voisine, rendu intact). Étalons full tier verts.

**Son STE — restes [basses] portés (chaîne de sortie, ✅)**

1. **Signe DMA ×−1** (`kDmaGain = −0.375`) : le LMC1992 inverse le canal DMA
   (dmaSnd.c:520-535) — phase relative YM↔DMA désormais fidèle.
2. **HPF sous-sonique déplacé sur le MIX en STE** : ST = HPF dans la chaîne YM
   (sound.c:1744) ; STE = YM **brut** dans le mix (`YM2149::setHpfBypass`), HPF appliqué au
   mélange YM+DMA (DC du DMA compris) dans `DmaSound::applyHpfStereo/Mono`
   (≙ dmaSnd.c:699,706), branché GUI + `--sound-dump` + WASM. États non sérialisés
   (format save-state inchangé).
3. **Correcteur LMC1992 en plateaux 1er ordre Savinkoff** : port exact de
   `DmaSnd_Bass_Shelf`/`DmaSnd_Treble_Shelf` (dmaSnd.c:1366-1404), coupures mesurées
   **118.2763 / 8438.756 Hz** — remplace le modèle RBJ 2e ordre 200/8000 Hz (audible dès que
   basses/aigus ≠ 0 dB). À 0 dB : identité exacte (bypass conservé).
4. **Horloge YM réelle 250 663 Hz** (`YM_250_HZ`) = MCLK 32084988 ÷2÷2÷4÷8 — Hatari utilise
   le MÊME MCLK sur ST et STE (clocks_timings.c ; l'ancien « 250 332 STE » de la 5ᵉ passe
   était erroné). L'ancien 250 000 rond jouait ~4,6 cents trop bas partout.

Validation : selftests 39/15/12/16/51, tier full vert, étalon `make_dmasnd_test` : fenêtre B
mid-trame toujours capturée (l'écrêtage sur ce signal synthétique extrême est FIDÈLE — Hatari
écrête pareil après son HPF de mix, dmaSnd.c:700-711). B10 ($FF8922) reste consignée ouverte.

**Bug hunt de la 10ᵉ passe (workflow 6 chasseurs + vérif adversariale, 2026-08-07)**

16 trouvailles brutes (3 doublons inter-chasseurs), **12 corrigées le jour même** :

- **[MOYENNE] `kDmaGain` −0.375 → −0.1875** : le ÷4 d'Hatari (dmaSnd.c:520-535) couvre la
  demi-table STE **ET** la pré-compensation du ×2 `kLmcMakeup` — appliqué ensuite au mix
  ENTIER, DMA compris. L'ancien module ne retranchait que la demi-table : **canal DMA +6 dB
  vs Hatari** (0.744 fs au lieu de 0.372 à 0 dB LMC), écrêtage accru sur mix riche. La
  « validation S3 ratio DMA 0.75 » de la 5ᵉ passe mesurait NeoST contre sa propre lecture
  (erronée) du commentaire « 3/4 level », pas contre un WAV oracle.
- **[MOYENNE] `Machine::reconfigure` ne reposait pas `setHpfBypass`** : bascule STE→ST à
  chaud = YM sans recentrage DC (offset permanent, clics) ; ST→STE = YM filtré deux fois.
- **[MOYENNE] WASM : chaîne LMC non gatée par la machine** (le fix natif « gate LMC/ST »
  n'avait pas été porté au web) : sur `?machine=st`, gain ×2 sur un YM déjà pleine échelle
  → +6 dB + écrêtage. Gate `machineHasDmaSound` posé (HPF + gains + tonalité).
- **[MOYENNE] WASM : `adjustMachineForTos` absent** (boot ET menu ROM du shell) : un TOS
  ≤ 1.04 sur STE/MegaSTE haltait le CPU, écran figé sans message. Garde posée aux deux
  endroits (reconfigure du profil comme GUI/headless).
- **[MOYENNE] save-state : bit `LOOPING` de Moira forgeable** → `(this->*loop[ird])` sur
  pointeur-membre NUL en Release (l'assert saute). `ar.check` ajouté (jamais posé sur 68000).
- **[MOYENNE] `renderGlueFrame` appliquait le scroll fin STE de FIN de trame à toutes les
  lignes** (échantillonné une fois) : un split $FF8264/65 mi-trame + une seule écriture
  palette (seuil spec512 = 1) re-rendait la moitié haute avec le mauvais décalage. Corrigé
  par capture PAR LIGNE (`lineScrollSnap_`, même datation que `lineSnap_`) → **save-state v9**.
- **[BASSE] $FFFA31-$FFFA3F (impairs)** : void chez Hatari (ioMemTabST.c:143-150) — NeoST
  en faisait 8 octets de RAM relisible AVEC wait-state 4 cyc. Lecture 0xFF, écriture
  absorbée, sans wait (le dernier registre câblé est l'UDR $FFFA2F).
- ✅ **MMIO requalifié (2026-10-19)** : pairs MFP fautifs en byte, filler $FF
  en mot/long partiel et impairs $31–$3F void déjà traités dans le Bus. Ombres
  PSG impaires byte/movep déjà actives, impairs mot/long ignorés. Les anciens
  candidats 23/26 reposaient sur une lecture de la puce sans son routage Bus.
- ✅ **Snapshot scratch DMA son (2026-10-19)** : $FF8920 désormais sérialisé
  en v42 ; un état non nul retrouve sa valeur dans la même instance ou une
  instance neuve. Reset composant chaud/froid conserve l’octet, comme avant.
- **[BASSE] $FF8900 octet pair lit 0x00** (registre MOT, ioMemTabSTE.c:142) — l'ancien 0xFF
  figé faisait échouer un `move.w $FF8900,d0` de diagnostic.
- **[BASSE, volontaire 2026-11-12] $FF8920 octet pair relu 0x00, écriture ignorée** — Hatari
  (`ioMemTabSTE.c:162 @ f0736b24`, non intercepté) en fait un octet scratch relisible, que NeoST
  suivait depuis le 2026-10-19. [B] *Atari TT030 Hardware Reference Manual*, page « DMA SOUND
  SUBSYSTEM » (p. 26 du PDF, sha256 `93c17bee`) : « 8920 RW 0000 0000 a000 00bb », zéros explicites
  là où les registres voisins portent « ---- ---- » ; [D] MiSTery `gstshifter.v:96,125 @ 4a6db7c`
  ne pose que l'octet bas. ⚠ Page du TT, bloc son DMA identique au STE ; tranché pour le STE par
  une lecture de $FF8920 sur le fer. Le champ v42 reste dans le flux de save-state, inerte.
- **[BASSE] `NEOST_PAL_TRACE(_ALL)` : 1re ouverture du run en "w"** — un fichier survivant
  concaténait les sessions (« frame 0.. » dupliqués, diff désynchronisé).
- **[BASSE] headless : `--load-state` écrasait `--joy`** (hostJoy_/stePads restaurés) —
  le joystick est re-posé après restauration, avec log.
- **[BASSE] `parseMachine`/`parseRamBytes` : valeur inconnue → défaut ANNONCÉ** sur stderr
  (« mega-ste » silencieusement remplacé par STE faisait diffier contre le mauvais profil).

- **[BASSE→MOYENNE] ✅ Dispatch des événements échus AU point d'IACK** (`NEOST_IACK_SYNC`,
  défaut ON) — port du « `CycInt_Process()` + `MFP_UpdateIRQ_All` juste avant la séquence
  d'IACK » d'Hatari (newcpu.c:2938-2946 branche MFP, :2998-3003 branche vidéo). En mode bloc,
  les SYNC de l'entrée d'exception ne dispatchaient rien : un timer dont l'échéance tombait
  dans la fenêtre « frontière d'instruction → IACK » (~10-26 cyc) n'avait pas posé son bit IPR
  quand `Mfp::iack` élisait le vecteur. **Mesuré : un événement est réellement échu à 5,7-7 %
  des IACK** (banc SHO in-game, `NEOST_IACK_DISP=1`) — deux ordres de grandeur au-dessus de
  l'estimation « ~26/40106 » du rapport de chasse, qui ne considérait que le Timer C.
  ⚠ **PIÈGE (régression attrapée par le banc)** : le `syncTo` doit être précédé du **rebase du
  quantum** (`Cpu68k::rebaseQuantumAndSync`), exactement comme le saut d'attente STOP — sinon
  le temps couru depuis le début du quantum est facturé une DEUXIÈME fois par le
  `runTo(now + ran)` de `Machine`, et tout le raster glisse de ~16 cycles (mesuré : écritures
  palette {104..128} → {120..156}, réveil STOP {68,72,76} → {80..96}). C'est le troisième
  incident de cette classe : **tout dispatch déclenché depuis un hook Moira doit rebaser**.
  Validation : banc SHO inchangé (±0,1 pt vs oracle, réveil STOP 40/40/20), A/B `NEOST_IACK_SYNC`
  = comportement bien modifié (un handler démarre une ligne plus tôt), tier full vert.

**Vérifiés/écartés** : rien d'autre — 0 réfutation sur 13 uniques, taux inhabituel signalant
des chasseurs bien ciblés (code frais de la session) plus que des vérificateurs laxistes :
chaque correctif ci-dessus a été RE-vérifié à la main contre les sources Hatari avant d'être
appliqué.

## Audit Hatari, 7ᵉ à 9ᵉ passes : chasses après le gain de performance (2026-08-06)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**7ᵉ passe — bug hunt post-perf (2026-08-06, 4 agents parallèles)**

Chasse déclenchée après le commit de performance `65b1bb9` (chemins chauds inlinés + caches
MMU/Scheduler) et le port `MSA_WriteDisk` (`0d404cc`). Quatre agents : commit perf
(Bus/Scheduler/Shifter), FDC/STX/MSA, CPU/MFP/reset/save-state, Ikbd/DmaSound/YM/Shifter-rendu.
**Corrigés dans la foulée** (tous validés : selftests glue 36 / spec512 15 / bus 12 / mfp 16 /
msa 51, boots ST/STE/MegaSTE pixel-identiques, save-state déterministe) :

- **[MOYENNE] `Bus::read16` chemin rapide ROM — OOB hôte** : `off + 1 < rom.size()` débordait
  à `addr == romBase-1` (`off = 0xFFFFFFFF` → `off+1 = 0`, `0 < rom.size()` vrai → `rom[0xFFFFFFFF]`,
  lecture hôte ~4 Go hors tampon). Atteignable par un programme invité : `GemdosHd::trap` lit
  `read16` à une adresse prise dans la USP. Garde `off < rom.size()` ajoutée avant l'addition.
- **[MOYENNE] `Shifter` save-state — OOB pile scroll STE** : `hwScrollCount`/`newHwScrollCount_`
  restaurés sans borne (les 2 seuls champs oubliés par la campagne de durcissement). Compteur
  4 bits servant d'offset `idx[c + scroll]` dans `renderLine` (tampon 660 o) → un `.state` forgé
  (CRC valide) à `hwScrollCount=255` lit ~234 o hors pile. Gardes `ar.check` ajoutées.
- **[MOYENNE-BASSE] `Fdc::encodeMsa` — `.msa` 87 pistes non persistée** : borne `tracks > 86`
  asymétrique de `decodeMsa` (piste de fin ≤ 86, 0-based → 87 pistes). Une `.msa` de 87 pistes se
  montait inscriptible mais aucune sauvegarde n'était persistée (perdue au remontage). Borne
  rendue symétrique (`> 87`) + cas 87 pistes ajouté au `msa-selftest`.
- **[BASSE] `DmaSound::liveCounter`** : `fifoRefill()` de trop (≙ `DmaSnd_GetFrameCount` n'appelle
  que `Sound_Update`) → poll serré du compteur $FF8909 voyait le fetch avancer en continu au lieu
  de sauts HBL. **[BASSE] `DmaSound::startNewFrame`** : `phase_`/`haveCur_` remis à chaque relatch
  repeat au lieu du seul front PLAY 0→1 (≙ `DmaInitSample`) → click/dérive mono. **[BASSE]
  `Shifter::videoCounter`** : extrapolation créditant `line-offset+prefetch` aux lignes NO_DE,
  incohérente avec le commit `endVideoLine` (`bpl>0`) → compteur reculant entre 2 lectures $8205.
- **[BASSE] Écritures secteur `.st`/`.dim`** : `fstream::write` jamais vérifié (disque plein →
  secteur déchiré silencieux). Avertissement ajouté (le `.msa` est déjà atomique).
- **[BASSE, latents durcis] `Bus` cache MMU** : `machine` ajouté à la clé de revalidation (le
  décodage banque 1 en dépend). **`Scheduler`** : `schedule(kInactive)` traité comme cancel (ne
  corrompt plus `nextDue_`) ; `nextDue_` recalculé au chargement de save-state (comme `armed_`).

**Vérifiés FIDÈLES sans régression** : `MFP_Reset_All` (d410048), instruction RESET (7af3a7f),
STOP/liveNow + double-faute de bus (f755c76/6d45a5f), chemins DMA FDC/ACSI, parseur STX (OOB
« latent » fermé, cf. ligne ~180), Ikbd (table commandes + souris + handlers 6301 = port 1:1),
YM2149 (générateurs + table DAC mesurée), et les chemins rapides read8/write8/busFaultN du commit
perf (whitelist bus-error préservée, `write8` rapide ≡ lent sur le préfixe identité).

**8ᵉ passe — workflow (6 chasseurs + vérif adversariale, 2026-08-06)**

Orchestration multi-agents : 6 agents chasseurs (GEMDOS/sécurité, Bus/MMIO, Blitter, FPU, série
ACIA/SCC, CPU/save-state) → dédup → **réfutation adversariale** de chaque finding par un second
agent. 7 findings uniques, 5 CONFIRMÉS (2 faux positifs écartés : Bus/MMIO et un doublon).
**Corrigés** (mêmes validations que la 7ᵉ passe + montage GEMDOS symlinké/direct) :

- **[MOYENNE] GEMDOS montage symlinké** — `hdEmuDir` restait LEXICAL (`makeAbsoluteName`) alors
  que tout `host` produit par `clampToSandbox` est `physicalCanon()` (realpath, liens résolus).
  Sur un montage traversant un lien symbolique (macOS `/tmp→/private/tmp`, `~`/`​/var` sous Linux)
  les deux espaces de noms divergeaient : `gemChDir` (`:861`) rejetait TOUT `Dsetpath` en EPTHNF ;
  `gemSFirst("C:\")` (`:1221`) calculait `rootLen` sur la longueur brute → scan du dossier PARENT
  du bac à sable. Fix racine : `physicalCanon(hdEmuDir)` une fois au montage (`initDrives`, dossier
  confirmé existant) → toutes les comparaisons `host↔hdEmuDir` partagent l'espace canonique.
  Idempotent ; montage normal inchangé.
- **[BASSE, save-state — trous résiduels de durcissement] `VideoGlue::lineStart`** : restauré
  sans check de taille, indexé sans garde de lecture dans `liveGlueCatchUp` (ex-`advanceGlueLive`, `VideoGlue.cpp:116`, `:123`, `:160`) → lecture hors-tas d'un `int64_t` (invariant `== glueLines_.size()` ajouté).
  **`Machine::curLineLen_`** : consommé par `advanceLine` (`lineCarry_ += cpl_ - curLineLen_`) →
  forgé, désancre `lineCarry_` après son propre check (borné `]0,4096]`). **`CpuState::cpuMul`** (il s'appelait g_cpuMul avant le regroupement d'état d'A33) :
  multiplie l'horloge Moira (`addBusWaitCycles`) → forgé énorme = bond d'horloge (validé ∈ {1,2}).

**Vérifiés FIDÈLES (adversarial)** : Bus/MMIO whitelist bus-error, Blitter (données + arbitration),
FPU (NaN/exceptions/décodage), ACIA/SCC série.

**9ᵉ passe — workflow zones peu couvertes (2026-08-06)**

6 chasseurs sur les zones les moins auditées (balayage save-state exhaustif, Shifter tricks/
spec512, STX en angle image malformée, IKBD 6301, audio/WASM lock-free, config/E-S fichier) +
réfutation adversariale. 6 findings uniques, **2 CONFIRMÉS** (tous deux save-state), 4 faux
positifs écartés. **Corrigés** :

- **[BASSE] Enums IKBD `joyMode_`/`customRead_`/`customWrite_`** : sérialisés par `ar()` brut →
  un `.state` forgé les matérialise hors domaine → UB (comparaisons/switch de dispatch, UBSan
  enum). Même classe que `mouseMode_` déjà durci. `customWrite_` avait un `ar.check` mais qui
  lisait l'enum déjà hors-domaine. Fix : transit par `std::underlying_type_t` + validation avant
  cast (Ikbd.hpp). Format de save-state inchangé.
- **[BASSE] `Bus::cart` save-state** : `ar.vec(cart)` sans le plafond 128 Ko de `loadCart`.
  `read8Slow` décode la cartouche avant le MMIO (`Bus.cpp:369`, cartouche `:435-436`) → un cart forgé > 128 Ko
  masque les registres `$FF8xxx`. Garde `ar.check(cart.size() <= CART_END-CART_BASE)` ajoutée.

**Vérifiés FIDÈLES (adversarial, 4 faux positifs)** : Shifter tricks/spec512 (rendu multi-rés,
palette roulante), parseur STX (chemins malformés — OOB « simple tronqué » toujours fermé),
audio lock-free/WASM (ring, points d'entrée JS), config/E-S fichier (parsing .cfg/ROM/disque).

**Bilan des 3 passes de la session (7ᵉ-9ᵉ)** : 17 correctifs — 3 moyens à impact réel (OOB hôte
`read16`, OOB pile save-state Shifter, franchissement/blocage GEMDOS symlink), 1 perte de données
(`.msa` 87 pistes), le reste en fidélité et durcissement save-state (9 champs/enums bornés au
total). Aucune valeur émulée ne change sur les chemins normaux ; selftests + boots pixel-identiques
à chaque étape. Le terrain save-state a été balayé exhaustivement ; les faux positifs en hausse
(4/6 à la 9ᵉ passe) signalent un rendement décroissant — la fidélité est très élevée.

## Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)

Campagne menée **au callgrind**, sur un profil de boot TOS et un profil en jeu (les deux
ont la même forme : les points chauds du cœur ne dépendent pas du logiciel émulé).
Méthode, mesures ligne à ligne, fausses pistes et pièges → **[`docs/PERFORMANCE.md`](docs/PERFORMANCE.md)**.
**Aucune valeur émulée ne change** : les 15 étalons pixel-exacts sont restés à 0 pixel
d'écart après chaque étape, et les variantes de compilation ont été vérifiées
octet-identiques sur des captures de 6801 et 29500 trames.

**Bus — le décodage MMU était refait à chaque octet.** `mmuTranslate()` relisait la
config `$FF8001`, retraversait deux `switch` de taille de banque, divisait pour obtenir
la taille de RAM posée, puis rejouait le remappage RAS/CAS : 12,8 M d'appels pour
300 trames de boot, ~39 instructions pièce, ~20 % du programme avec ses appelants. Le
résultat ne dépend pourtant que de deux entrées (l'octet de config, la taille de `ram[]`)
— il est désormais mémorisé et *revalidé par comparaison de ces deux entrées*, ce qui
rend impossible l'oubli d'un site d'invalidation. Le cache ne retient qu'une chose : la
longueur du préfixe où la traduction est l'**identité** (le cas dès qu'une banque est
annoncée à sa taille réelle, ce que fait tout TOS après son sizing) — démonstration en
commentaire dans `Bus::rebuildMmuCache`, plus un contrôle en debug contre le décodage
complet. `read8`/`read16`/`write8` passent dans l'en-tête et s'inlinent chez l'appelant.
⚠ La première version ne couvrait que la RAM et ne rendait que −4,4 % : **le code du TOS
s'exécute depuis la ROM**, donc chaque mot d'opcode repassait par le chemin lent. La
fenêtre ROM ajoutée au chemin rapide a porté le gain à −20 %.

**Ordonnanceur — le balayage chaud n'était pas celui qu'on croyait.** Le profil
l'attribuait à `Machine::runFrame` : l'appelant est `sched.nextDue()`, une fois par bloc
CPU. Plutôt que d'accélérer le balayage, on l'a supprimé — `runTo` calcule le minimum des
échéances *pendant* sa passe de dispatch (qui parcourt déjà les mêmes sources), et
`schedule()` tient `nextDue_` **exact** au lieu de simplement minorant, si bien que
`nextDue()` répond en O(1). Un `assert` compare le cache au balayage complet en debug.
Une variante intermédiaire — minimum sans branche sur tableau plein — a été **essayée
puis retirée** : elle coûtait +1,4 % d'instructions (parcourir 19 entrées coûte plus que
d'en sauter 5).

**Shifter — deux tables au lieu de deux boucles.** Le dé-entrelacement des bitplanes se
faisait bit à bit (4 décalages + 4 masques par pixel) : remplacé par une table de 256
entrées qui éclate un octet de plan en 8 octets, les quatre plans se composant en **une
opération 64 bits**, 8 pixels d'un coup (indépendant du boutisme : chaque octet valant 0
ou 1, les décalages de 1-3 restent confinés). Et `stColorToArgb` était appelée pour
*chacun* des 320 à 640 pixels d'une ligne alors que la palette ne peut pas changer
pendant l'émission — 16 conversions par ligne désormais.

**Deux appels gratuits sur le chemin chaud** : `busFaultN` court-circuite la RAM ordinaire
et la lecture en ROM, qui ne fautent jamais ; et `busDiag`, diagnostic éteint, franchissait
la garde d'un statique local **et** évaluait `getClock()` à chaque accès bus.

**Compilation guidée par profil (PGO) + LTO — le plus gros gain unitaire, sans toucher au
code.** La boucle chaude est l'interpréteur Moira : un branchement indirect sur l'opcode
puis beaucoup de branches rarement prises. Avec le profil, GCC range les blocs pour que le
cas fréquent tombe en séquence — ce qui compte double sur un Cortex-A72 (32 Ko de L1i).
`build_native_pi.sh --pgo`, `pgo_train.sh` (parcours volontairement large : ST et STE,
50 et 60 Hz, mono, un jeu, une démo à retraits de bordure, les auto-tests — un profil
étroit fait déclarer « froid » du code qui ne l'est pas) et la CI `pi-borne.yml`, qui
entraîne sur le runner ARM64 pour que le Pi n'en paie rien. ⚠ **Piège qui coûte tout le
gain en silence** : GCC nomme les `.gcda` d'après le chemin absolu de l'objet, donc
instrumenter dans un répertoire et relire depuis un autre ne trouve **aucun** profil — et
`-Wno-missing-profile`, indispensable pour les objets du GUI non entraînés, rend l'échec
totalement muet. Une première mesure annonçait ainsi « PGO = −4 % », qui n'était que du
bruit. Les deux passes partagent désormais le même répertoire, et les scripts **échouent**
si aucun profil n'a été collecté pour `Cpu68k`, `Bus`, `Shifter` et `Moira`.

## Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)

**`--audio-latency MS`** (persisté `audio_latency_ms=` dans `neost.cfg`) : le coussin
d'amorçage de l'anneau audio était figé à 85 ms dans `Audio::start`. Il est maintenant
réglable et borné à `[20, 250]` ms par `Audio::setLatencyMs` — au-delà, le coussin
s'approcherait de la capacité de `SampleRing{32768}` (341 ms à 48 kHz stéréo) et le
producteur jetterait des échantillons à chaque trame. Vérifié bout en bout : `--audio-latency
130` → `coussin 6240 frames` = 48000 × 130/1000, et `latence ~130 ms` au démarrage.

**`packaging/raspberry/`** — déploiement d'une borne qui démarre *directement* sur
l'émulateur, sans bureau. `install_kiosk.sh` (idempotent, `--uninstall`) monte un X **nu**
(ni gestionnaire de fenêtres ni compositeur) sur le VT 1 via une unité systemd modèle,
purge les serveurs de son (miniaudio → ALSA en direct), passe le gouverneur en
`performance`, épingle les IRQ sur le cœur 0, coupe Wi-Fi/BT/swap et le boot bavard.
`build_native_pi.sh` compile avec le `-mcpu` du cœur réel (l'AppImage livrée est aarch64
générique), et `pi-borne.yml` fait le même travail en CI sur runner ARM64 natif dans un
conteneur bookworm (plancher glibc ≤ 2.36 vérifié) pour éviter les 20-40 min de
compilation sur le Pi.

**Son : HDMI ou Bluetooth — le Pi 400 n'a pas de jack.** Par défaut, aucun serveur de
son et détection de la sortie HDMI *réellement branchée* via l'ELD (le Pi 400 a deux
ports). `--bluetooth-audio` installe PipeWire, seul chemin vers l'A2DP : miniaudio ne
sait pas parler Bluetooth. Ce qui rend le mode possible **sans toucher au code**, c'est
que miniaudio classe PulseAudio AVANT ALSA (`ma_backend` est ordonné par priorité) —
NeoST se branche donc sur `pipewire-pulse`, qui déplace le flux vers l'enceinte quand
elle se connecte, même en pleine partie ; sans cela `Audio::start` ouvre UN périphérique
au démarrage et n'en change jamais. Réglé pour ne pas coûter cher : 48 kHz verrouillé
(NeoST sort déjà en 48 kHz → aucun rééchantillonnage), quantum 1024, et profils HSP/HFP
coupés (une enceinte qui bascule en HSP passe en 8 kHz mono avec le micro ouvert —
la panne Bluetooth la plus fréquente). `neost-bt.sh` + un timer de 30 s rattrapent
l'enceinte allumée APRÈS la borne. ⚠ l'A2DP ajoute 150-250 ms irréductibles : pour
jouer, l'HDMI reste très supérieur.

Deux pièges refermés dans le script plutôt que dans un ticket : miniaudio
demande `SCHED_FIFO` pour son thread ALSA et **échoue silencieusement** sans
`LimitRTPRIO=` (le thread audio reste préemptible → underruns), et le `libglfw3` de
bookworm est **X11 uniquement**, ce qui exclut un kiosk Wayland (`cage`) sans recompiler
GLFW. ⚠ Scripts **non encore exécutés sur un Pi réel** — cf. leur README.

## Relecture adversariale pré-release (2026-08-01)

Cinq audits parallèles (zone chaude des 8 derniers commits, sécurité des entrées non
fiables, mémoire/UB, fidélité vs Hatari, préparation de release), chaque constat
re-vérifié dans le code avant correction. Suite `--tier full` verte avant ET après
(14 étalons, étalons pixel byte-identiques) ; 51 images disque corrompues et
**240 save-states forgés à CRC valide** rejoués sous ASan/UBSan.

**Save-states — 5 corruptions mémoire refermées.** Le chargement d'un `.state` forgé
restait une frontière de confiance trouée :
- `Shifter::liveGlueLine_` n'était pas borné et sert d'index à `startHBL` : le
  `borderMask |= …` devenait un read-modify-write à un offset **négatif arbitraire** du
  tas, répété sur toute la plage rattrapée. Garde de bornes dans `startHBL` + invariant.
- `Shifter::colorWrites_[].index` (registre palette) alimente `pal[index] = …` sur un
  `array<uint16_t,16>` **de pile** : jusqu'à 510 octets écrits au-delà, offset ET valeur
  choisis. Borné à la relecture comme `YM2149::RegEvent::reg`, et re-testé à l'écriture.
- `Fdc::lsnOffset` calculait l'offset image en **uint32 qui rebouclait** : un secteur 0
  donnait `$FFFFFE00`, et la garde « `off + 512 <= image.size()` » se calculant elle aussi
  en uint32 valait `0 <= size` — elle PASSAIT, et l'accès indexait ~4 Go plus loin (en
  lecture *et* en écriture, `writeBack` allant jusqu'à `seekp` dans le `.st` de
  l'utilisateur). Passé en 64 bits de bout en bout.
- `Fdc::bufferReadByte/Timing/BytePos` déréférençaient `buf_[bufPos_]` sans borne ; un
  état forgé entre directement dans un `TRANSFER_LOOP` sans passer par le `TRANSFER_START`
  qui teste le tampon vide (`buf_` vide → déréférencement nul).
- Gels à 100 % de CPU : `vcLineY_` et `renderLine_/tbLine_/hblLine_` n'étaient bornés
  qu'en bas (ou pas du tout) alors qu'ils pilotent des boucles de rattrapage.

**Comportements indéfinis (trouvés par fuzzing sous UBSan).** Un `bool` restauré à 63 et
une énumération `MouseMode` à 173 : dans les deux cas le chargement lui-même est un UB (un
`bool` non-0/1 peut rendre `if (b)` et `if (!b)` vrais tous les deux). Les booléens sont
désormais **normalisés dans `StateArchive`** — donc pour tous les composants d'un coup — et
`mouseMode_` transite par son type sous-jacent. Format de fichier **inchangé**.
`StateArchive::check()` prend en outre une étiquette : un état refusé dit maintenant PAR
QUOI (sans elle, une garde trop stricte est indiscernable d'un fichier corrompu — c'est ce
qui a permis de rattraper une des gardes de cette passe, qui refusait l'overscan légitime).

**GUI.** La bascule F8 vers le mode borne persistait les préférences de la séance, puis
n'importe quel `saveConfig(force)` ultérieur de la borne les écrasait avec la config du
LANCEMENT (`g_cfgPristine` figé au démarrage) — y compris sur simple auto-purge d'un
dossier ROM disparu. `drawCartLibrary` a reçu les deux durcissements de son jumeau
`drawDiskLibrary` : retour anticipé sur `Begin()` faux, et itération manuelle du dossier
(le range-for lève `filesystem_error` non rattrapée → `std::terminate`).

**CI de release — le chemin de publication ne pouvait pas aboutir.** Le job `linux-arm64`
compilait sans `-DNEOST_VERSION_STR` (les trois autres le posent), donc son binaire
annonçait le `project(VERSION)` figé `0.1.0` tandis que la garde exigeait la version du
paquet : job rouge à tous les coups, et `publish` en dépendant, **aucune release n'aurait
pu sortir**. `ffmpeg`, dépendance non déclarée de `compare_screenshot.py`, est désormais
installé par les deux jobs Linux (sans lui les 5 étalons à référence PNG échouent).

**Le garde-fou de vacuité des références échouait « en mode ça passe »** : sans ffmpeg il
imprimait un simple ⚠ et sortait 0, laissant 6 références non contrôlées — dont les trois
oracles spec512, précisément l'étalon dont la référence a été noire deux fois. Un contrôle
non concluant est maintenant un ÉCHEC.

**Diffusion.** Le workflow GitHub Pages construisait le bundle WASM avec
`NEOST_WEB_FREE_ONLY=OFF`, c'est-à-dire tout `roms/` et `disks/` embarqués — sous une
condition écrite dans ce même fichier (« dépôt à garder privé ») qui **n'est pas remplie**.
Basculé sur `ON` (EmuTOS + `diskA.st`). ⚠ Le dépôt lui-même suit toujours ce contenu :
cf. `TODO.md`.

**`.MSA`/`.DIM` inscriptibles — port de `MSA_WriteDisk`/`DIM_WriteDisk`.** Ces images
étaient montées en lecture seule, et le drapeau ne bloquait pas que la recopie hôte : il
pilotait le **bit WPRT du WD1772** vu par le programme. Sauvegardes en jeu, high-scores,
écritures depuis le bureau TOS et protections « écrit puis relit » échouaient donc
« disque protégé » sur toute `.msa`/`.dim`, alors que la même disquette en `.st`
fonctionnait. Hatari, lui, ne dérive WPRT que du réglage et de `stat()` — jamais du
format (`floppy.c:205-225`). `writeProtect` ne vient plus que de `stat()` ; `writeBack`
dispatche désormais sur le conteneur (`FloppyDisk::imgFormat`) : écriture partielle in
situ pour le `.ST`, idem décalée de 32 o pour le `.DIM` (en-tête préservé, comme
`dim.c:134-149`), et ré-encodage RLE complet **atomique** (tmp + rename) pour le `.MSA` —
reconstruire tout le fichier, une coupure en cours laisserait sinon une disquette
illisible. Le refus d'écrire ne subsiste que là où l'on ne SAIT PAS ré-encoder (STX, ou
en-tête `.msa`/`.dim` reconnu mais indécodable) : y écrire détruirait le fichier.
Nouvel auto-test `neost-headless --msa-selftest` (étalon `msa_selftest`, palier *fast*) :
44 cas — aller-retour byte-exact sur 6 géométries × 7 motifs (dont `$E5` isolé, qui doit
être échappé même seul, et un motif incompressible qui force la branche « piste stockée
brute »), plus deux cas de bout en bout montage → écriture → remontage sur fichiers `.msa`
et `.dim` réels. Vérifié aussi qu'aucun disque d'étalon suivi par git n'est modifié par
un run complet, et que les `.msa` tronquées restent en lecture seule.

**Documentation.** `HATARI_DIVERGENCES.md` affirmait que `.MSA`/`.DIM` étaient « conformes
(vérifiés ligne à ligne) » : c'est faux et cela masquait un écart réel (montage en lecture
seule + bit WPRT présenté au programme, là où Hatari ne dérive WPRT que de `stat()`) —
consigné en D0. L'écart `$FFFA01` GPIP bits 3/6 vs Hatari est consigné, attendu, et à
connaître avant toute chasse différentielle.

## Bug hunt passes 1-3 + CI de release (2026-07-31)

**Sécurité / crashs.** Le pont GEMDOS laissait s'ÉCHAPPER du dossier monté : `/` n'était
pas reconnu comme séparateur Atari (seul `\` l'était), donc un `.TOS` hostile lisait,
écrivait et listait hors du bac à sable avec les droits de l'utilisateur (Hatari a le même
trou — durcissement assumé). Le blitter pouvait faire PLANTER l'émulateur : un blit visant
son propre registre de contrôle se relançait à l'infini (SIGSEGV). Les deux sont prouvés
par repro et re-testés fermés.

**Le filet de test lui-même était troué** — `run_selftests.py` rendait VERT un émulateur
qui segfaute (code de retour ignoré + dump série périmé relu) ; `--only <ID inconnu>`
exécutait zéro test en annonçant « TOUS OK » ; une référence absente comptait comme une
réussite. La CI de release ne lançait AUCUN palier de validation : elle lance désormais
`run_all.py --tier fast`.

**Émulation.** FPU : `normalizeSubnormal` portait la branche x87 au lieu de la branche
68881 → tout opérande dénormal ressortait ×2 ; FSGLMUL/FSGLDIV rabattaient à tort la plage
d'exposant et tronquaient avant les cas spéciaux (fuzz différentiel contre `softfloat.c` :
0 écart). L'instruction 68000 **RESET** ne réinitialisait aucune puce (port de
`customreset()` : IKBD, Glue, PSG, FDC + IRQ latchées ; `MFP_Reset_All` reste à faire).
`Machine::liveNow()` comptait le temps DEUX FOIS pendant le dispatch du saut STOP (1208
dispatches sur 15780, δ ≤ 112 cyc → 0). Save-states **v6 → v7** (empreinte GEMDOS +
cartouche, `bus.cart` sérialisée). STX : les écritures faites après un formatage de piste
étaient perdues au remontage.

**Paquets.** CI de release : 5 artefacts (AppImage x86_64 glibc 2.27, AppImage aarch64,
AppImage Raspberry Pi, `.dmg` macOS Universal 2, bundle WebAssembly) + sommes SHA-256.

## Bug hunt multi-agents (2026-07-29)

Chasse à 6 lentilles parallèles (diff non commité, cœur CPU/Bus/état, vidéo, I/O disque,
périphériques, audio & concurrence), chaque lot passé à un sceptique mandaté pour RÉFUTER :
26 findings bruts → **22 confirmés, 4 réfutés**, tous corrigés. Étalons `--tier full` verts
avant/après (Cuddly & Enchanted Land 0 px), build ASan/UBSan sans rapport.

- **Sécurité mémoire — 3 critiques, toutes reproduites puis refermées :**
  - *Save-state / framebuffer* : `curW_`/`curH_` étaient restaurés sans invariant les liant à
    la taille de `frame_`, et le court-circuit « même w/h » de `resizeFor()` empêchait la
    réallocation → écriture hors du tas dès le 1ᵉʳ `renderLine` (repro : *stack smashing* +
    core dump). Invariants `ar.check` posés APRÈS `podVec(frame_)` (géométrie, mode, aires
    actives) + taille du tampon intégrée au test de `resizeFor`. `Shifter.hpp/.cpp`.
  - *Parseur STX* : `TrackImageSize` (16 bits venus du fichier) n'était jamais confronté à la
    fin du tampon → `readTrackStx` lisait jusqu'à ~64 Ko hors du tas sur une `.stx` tronquée
    (mesuré : 65535 annoncés pour 6 octets disponibles). Plafonné sur le reste réel, dans
    l'esprit du clamp de `msa.c:205`. `StxImage.cpp`.
  - *Save-state PSG* : `RegEvent::reg` relu brut (0..255) indexait `audioRegs_[16]` → écrasait
    les pointeurs de `events_` et les `std::function` voisines. `ar.check(reg < 14)` (borne de
    `write8`) + masque par événement. `YM2149.hpp/.cpp`.
- **Autres invariants de save-state** (même classe, tous « fichier forgé passé le CRC ») :
  `envPos_ < 96` (table d'enveloppes), `fifoPos_ < 8 && fifoNb_ <= 8` + masque dans `fifoPull`
  (FIFO DMA son), `mwSteps_ ∈ [0,16]` (compteur de décalage Microwire), et la borne FDC
  `fifoSize_ <= 16` corrigée en `< 16` — `fifoPush` écrit `fifo_[fifoSize_]`, donc 16 était la
  seule valeur toxique que l'invariant laissait passer.
- **`.msa` illisible ne détruit plus l'image source** : une longueur de run RLE non plafonnée
  (cas nommément prévu par `msa.c:205-210`) faisait échouer tout le décodage, et le repli
  montait les octets COMPRESSÉS comme `.st` **brut et inscriptible** — le premier `write sector`
  de l'invité écrasait le `.msa` de l'utilisateur. Clamp porté + repli en LECTURE SEULE dès que
  l'en-tête ressemble vraiment à une `.msa` (`looksLikeMsaHeader`). `Fdc.cpp`.
- **Vidéo — trois consommateurs manquants, alignés sur `video.c` :**
  - `V_OVERSCAN_NO_DE` était détecté fidèlement mais consommé NULLE PART : une trame dont le DE
    vertical n'est jamais activé s'affichait normalement au lieu de sortir à l'index couleur 0,
    et le compteur vidéo avançait à tort. Branché sur ses trois consommateurs Hatari — rendu
    (`video.c:3988`), stride du compteur (raster non avancé) et Timer B en event-count
    (`video.c:3649`) — avec un cas d'auto-test Glue dédié (détection + contre-épreuve).
  - `videoCounter()` ignorait `BORDERMASK_LEFT_OFF_2_STE`/`_MED` (+20 o, `video.c:1514-1517`) :
    la ligne valait 180 o pour l'accumulation inter-lignes mais 160 pour l'offset intra-ligne,
    et le gel de fin de ligne tombait 40 cycles trop tôt.
  - Fenêtre verticale plus COURTE que `curAH_` (`VO_BOTTOM_SHORT_50`, −29 lignes) : le compteur
    avançait sur les lignes non affichées. Borné dans `glueLineBytes` plutôt que dans la boucle
    de commit, pour ne pas toucher à la cadence de capture `lineSnap_`.
- **Verrou `NEOST_LINELEN` à sémantique inversée** : `Machine` lit la VALEUR (défaut ON, `0` =
  OFF), les 3 sites `Shifter` testaient la seule PRÉSENCE de la variable — `NEOST_LINELEN=0`
  désactivait donc une moitié et ACTIVAIT l'autre, et l'A/B documenté mesurait un hybride
  jamais validé. Lecture unifiée (`envFlag`), défaut de chaque site INCHANGÉ (c'est l'hybride
  validé au pixel), docs corrigées.
- **FPU (68881)** : infini GÉNÉRÉ empaqueté avec la mantisse `$8000…` au lieu de la forme
  canonique 0 (`floatx80_default_infinity_low`) → deux motifs binaires différents pour +∞ selon
  qu'il est chargé ou calculé (`INF_SIG` séparé d'`INF_LOW`) ; `FGETEXP` d'un NaN rendait
  l'opérande BRUT, sans quiéter le SNaN ni lever `FPSR.SNAN` (délégué à `propagateNaN1`, comme
  `FGETMAN`) ; `FMOD` empruntait le court-circuit de `FREM` sur `expDiff < 0`, sautant arrondi
  de précision et `UNFL` (`softfloat.c:3048` vs `2941`).
- **Blitter** : les accès bus CPU étaient datés dans l'horloge du CŒUR alors que les fenêtres
  du blitter sont armées dans celle de l'ORDONNANCEUR — 40 cycles d'écart (les cycles de
  `Moira::reset()` avant l'ancrage de la 1ʳᵉ trame), donc fenêtre PRE_START ratée et tranche
  reprogrammée trop tard. Datation unifiée sur `Scheduler::liveNow()`.
- **Kiosk (travail en cours de `main.cpp`)** : le gel de la configuration était définitivement
  rompu par un aller-retour F8 (la borne réécrivait `neost.cfg` avec la session du visiteur) —
  `g_kioskLaunched` distingue désormais l'invariant de DÉPLOIEMENT de l'état courant ;
  l'émulation joystick-clavier restait armée en revenant au bureau depuis une session lancée en
  `--kiosk` (capture de lambda évaluée après `g_kbdJoy = g_kiosk`), avalant flèches et Ctrl
  droit sans rien afficher ; la fenêtre était replacée en (0,0) faute de géométrie fenêtrée
  jamais observée (drapeau `g_winGeomValid` + centrage sur la zone de travail du moniteur).
- **MIDI** : la file de bouclage OUT→IN croissait sans borne (~11 Mo/heure pour un séquenceur
  qui n'a aucune raison de lire MIDI IN, recopiée dans chaque save-state, `RDRF` collé donc IRQ
  ACIA permanente sous RIE). Bornée à la profondeur physique d'un 6850 (RDR + registre à
  décalage), ce qui modélise en prime l'overrun.
- **UB** : `mwData_ << 16` débordait un `int` signé dès que le bit 15 de `$FF8922` était posé
  (atteignable par du code invité, sans save-state) → arithmétique non signée.

## Audit Hatari, 6ᵉ passe : chasse avant release (2026-07-12)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

Audit ciblé des composants MODIFIÉS depuis la 5ᵉ passe (Ikbd, Mfp, DmaSound, ACSI,
MidiAcia, Fpu, Shifter) contre `extern/hatari/src`. **Corrigés dans la foulée** :

- **ACSI statut DMA inversé dans `writeAcsi`** (jumeau du bug d'`acsiDmaTransfer` corrigé
  au hunt précédent) : bit0 de $FF8606 rapportait « erreur » après chaque octet de
  commande accepté, y compris juste après un transfert réussi → `Fdc.cpp` (H1).
- **IKBD $0D** : le feu du joystick 1 compte désormais comme bouton droit quand la souris
  est active (même ligne physique, cf. `IKBD_DuplicateMouseFireButtons`) → `Ikbd.cpp` (M1).
- **FSCALE** : n extrait de l'étendu, exact jusqu'à ±131071 puis saturation −$6001/$E000
  (port exact de `floatx80_scale` ; l'ancien clamp ±32768 faussait la bande étroite
  |n| ∈ (32768, 131071]) → `Fpu.cpp` (M2).
- **±inf décodé S/D** : mantisse 0 (`floatx80_default_infinity_low`, forme canonique
  68881) au lieu de bit 63 posé → `Fpu.cpp` (M4).

**Ouvertes (basses, consignées sans correction)** :

⚠ Numérotation par **SÉVÉRITÉ** (`M` moyenne, `B` basse), indépendante des identifiants par
sous-système du tableau des priorités — cf. l'avertissement en tête de celui-ci. Le `B4`
ci-dessous est un point **Ikbd** ; le `BL4` du tableau des priorités est le Blitter.

| # | Où | Divergence |
|---|----|------------|
| M3 ✅ | `SoftFloatX80.hpp:189-197` | **CORRIGÉ 2026-07-31 (`7a9e03b`)** — `normalizeSubnormal` passé en convention 68881 (`−sc`, bit entier EXPLICITE) : c'est la branche `#ifdef SOFTFLOAT_68K` de `softfloat.c:1061-1065` qu'il fallait porter, pas celle du x87. Supprime le ×2 systématique sur FADD/FSUB/FMUL/FDIV/FSQRT/FREM/FMOD/FGETEXP/FGETMAN/FSCALE. Vérifié par fuzz différentiel contre `softfloat.c` d'Hatari : **0 écart** (plusieurs milliers avant). |
| B1 | `Ikbd.cpp` flush $80,$01 | avale l'octet « en vol » (Hatari : l'octet tiré vers TDR/TSR survit). |
| B2 | `Ikbd.cpp` bootRom | ne remet pas `mDeltaX_/Y_` (Hatari : Delta remis à 0). |
| B4 | `Ikbd.cpp` master reset TIE | Hatari force SR=TDRE immédiatement ; NeoST à l'échéance TX. |
| B6 ✅ | `Fdc.cpp` DMA ACSI hors plage | Statut READ ERROR et drapeau DMA corrigés sans modifier le sense disque. Clause ROM WRITE non applicable aux configurations supportées : RAM ≤4 Mo, masque DMA $3FFFFE. Sonde MMIO ST/STE/MegaSTE : 12 contrôles ASan/UBSan. |
| B7 | `Acsi.cpp` `dmaWrite_` | remis à false à chaque commande ; Hatari le fait persister jusqu'au transfert (refus de sens contradictoire). |
| B8 | `Fdc.cpp`/`Acsi.cpp` | sans image ACSI, Hatari ignore l'octet ($FF8604=0) ; NeoST pose status=2 (probe TOS identique). |
| B9 ✅ | `MidiAcia.hpp:84-101` | **CORRIGÉ 2026-07-31 (`e499eba`)** — `MidiAcia::reset()` ajouté et appelé par les resets CHAUD et FROID de `Machine`, comme `reset.c:111` (`ACIA_Reset`) + `:124` (`Midi_Reset`). |
| B10 | `DmaSound.cpp` $FF8922 | octet compagnon : Hatari lit 0 (réécrit à chaque shift) ; NeoST combine avec le dernier mot latché. |
| B11 | `Fpu.cpp` SNaN double | NeoST livre SNAN (plus fidèle au 68881 réel) ; Hatari lève OPERR à la conversion — assumé façon SC2. |
| B14 | `Shifter.cpp` | capture `lineSnap_`/comptage palette actifs en mono (Hatari : skip hi-res) — surcoût pur, rendu inchangé. |
| B15 ✅ | `Shifter.hpp` (`kVideoAddrMask`), `VideoCounter.cpp`, `Shifter.cpp` | **CORRIGÉ 2026-10-20** — compteur vidéo replié sur 22 bits (`kVideoAddrMask` = $3FFFFF, ST/Mega ST/STE/Mega STE, = `Video_GetAddrMask`/`DMA_MaskAddressHigh` $3F d'Hatari) à l'avance de ligne (`endVideoLine`), au restart, en lecture/écriture `$FF8205/07/09`, à la capture par ligne et sur chaque mot fetché (`decodeLineIndices`/`decodeWindowIndices`). glue-selftest « b15 ». |

Divergences **assumées** confirmées cette passe : symlinks suivis dans un montage GEMDOS
(même modèle de confiance que Hatari) ; VME/FPU MegaSTE « not found » correct.

## Audit Hatari, 5ᵉ passe : statuts remis en phase, chantiers Super Hang-On et Rick Dangerous (2026-07-07, complétée le 2026-07-08)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**⟳ Rafraîchissement (5ᵉ passe, 2026-07-07, 4 agents — § en fin de document).** Beaucoup de
statuts ci-dessous ont bougé depuis : le commit `bc15a67` (2026-07-03, titre trompeur « STOP
handling ») contient l'INTÉGRALITÉ du bug hunt 39-findings — **M1 (fronts GPIP), Timer B evt=0,
$FF8264, VoidRead 0x00, read32 void, trou MMU STF, bruit ≥/250 kHz, `mode_ &0x8f` sont CORRIGÉS** ;
**D4, BL-MST, cartouche 0xFF, bits SR MIDI sont des FAUX POSITIFS** (Hatari fait pareil) ; V3 est
**partiellement résolu** (restart compteur porté ; CLOS le 2026-09-01). Nouvelles entrées : **S4 table DAC YM**
(défaut Hatari = table mesurée, NeoST = modèle — corrigé le 2026-07-07), **hybride WS1/WS3**
(tranché WS3 le 2026-07-08, `VideoGlue.hpp:65-147`) et, à l'époque,
troncature MFP→CPU sans reste (**portée depuis le 2026-08-14**). La 5ᵉ passe fait foi en cas
de contradiction avec les sections historiques.

**5ᵉ passe — rafraîchissement complet des statuts (2026-07-07, 4 agents)**

**Contexte.** Passe déclenchée après l'audit blitter du même jour : (1) mettre tous les statuts
en phase avec le code réel (le commit `bc15a67` du 2026-07-03, au titre trompeur « fix(cpu):
improve STOP handling », contient EN RÉALITÉ l'intégralité du bug hunt 39-findings : 23 fichiers,
+750/−193 — `seedResetVectors`, `gpipSetLine`, Timer B evt=0, `Fdc::reset(bool)`, `Shifter::reset`,
`Ikbd::bootRom`, `$FFFC01/03` void, `peek8/16`, `busFaultN` par banque, DmaSound wrap 2²⁴,
etc.) ; (2) préparer les deux chantiers suivants : **lignes raster transitoires de Super Hang-On**
(in-game) et **son YM « différent » en STE** (Rick Dangerous). 4 agents : vidéo/raster (priorité),
MFP, périphériques (FDC/son-statuts/bus/SCC/ACIA), son approfondi (cœur YM + chemin de rendu).

**Statuts corrigés par cette passe (le détail ↑ dans les sections historiques est PÉRIMÉ)**

**Passés à ✅ corrigé (tous dans `bc15a67` sauf mention) :**
- **M1 fronts GPIP** — `gpipSetLine`/`gpipUpdateInterrupt` (`Mfp.hpp:547-560`, `Mfp.cpp:1101-1116`)
  = port exact de `MFP_GPIP_Set_Line_Input`/`_Update_Interrupt` (mfp.c:1143-1219) : DDR=entrée,
  GPIP^AER, front actif si `GPIP_new == AER`. Appelants convertis : Ikbd.cpp:1226-1227, MidiAcia.cpp:248-249
  (wire-OR ACIA ≙ `MFP_Main_Compute_GPIP_LINE_ACIA`), Fdc.cpp:1100, Blitter.cpp:285/415.
  L'écriture AER re-déclenche les fronts (Mfp.cpp:426-429 ≙ mfp.c:2787-2790).
- **Timer B event-count** — wrap uint8 0→255, garde `tbCounter_==0` supprimée (`Mfp.cpp:834-850`
  = `MFP_TimerB_EventCount` mfp.c:1297-1320), antidatage `firingDue()`.
- **FDC INTRQ** — plus de `raise(SRC_FDC)` doublé : `setFdcLine` seul (Fdc.cpp:1100).
- **$FF8264 STE** — relit la valeur brute écrite (`Shifter.cpp:1305` en lecture, `:1397-1399` à l'écriture ≙
  `Video_HorScroll_Read_8264`).
- **VoidRead 0x00 vs 0xFF** — l'entrée était mal cadrée : Hatari n'utilise `VoidRead_00` QUE sur
  `$FF820B/$FF8262-63/$FF8266-7F` STE (ioMemTabSTE.c:98,121,124) ; NeoST rend 0x00 exactement là
  (`Shifter.cpp:1317-1320`), 0xFF ailleurs — couverture exacte (commit 88ec84a).
- **read32/zone RAM void** — mécanisme `cpuDb` (`Bus.cpp:385-387`) ≙ `VoidMem_wget/lget` (la zone
  vide rend la dernière valeur du bus), latch `Cpu68k.cpp:496-499`.
- **Trou MMU STF bank 128K/2048K** — ⚠ l'entrée précédente (« commit 6df9432 ») était
  FAUSSE : ce hash n'existe pas et aucune révision de `Bus.cpp` n'a jamais porté le trou —
  seuls `mmuXlatSTF/STE` + `ConfToBank` l'étaient. RÉELLEMENT porté le 2026-08-13 (3ᵉ
  passe de bug hunt) : `mmuTranslate` rend void `$40000-$7FFFF` quand bank0 = 128 Ko et
  bank1 = 2 Mo (≙ `memory_map_Standard_RAM`, cpu/memory.c — quirk mesuré sur STF).
- **Son : bruit ≥/250 kHz** (incrément 125 kHz, comparaison 250 kHz, plancher per=1 retiré —
  `YM2149.cpp:187-190,248-258` = sound.c:1050-1058) et `mode_ &= 0x8F` (`DmaSound.cpp:589`, remplacé le 2026-11-11 par `0x83`, grade B, cf. § Son).
- **Filtre « écriture redondante » freq/res** — PRÉSENT (`recordSyncWrite`, `VideoGlue.cpp:278-361`,
  persistant inter-trames ≙ `ShifterFrame.Freq/Res`) — l'entrée « absent » de la 2ᵉ passe est fausse.
- **V3 partiel : restart du compteur vidéo PORTÉ** (2026-07-02) — `restartVideoCounter`
  (`VideoCounter.cpp:177-180`, consommé au `beginFrame` `Shifter.cpp:302-304`) + événement `VC_RESTART`
  (`Machine.cpp:385-389,454-461`, ligne 310/260 cycle 56 STF / 60 STE, check freq live) ≙
  `Video_RestartVideoCounter` + HBL intermédiaire video.c:3262-3286.

**Reclassés FAUX POSITIFS (Hatari fait pareil — NE PAS « corriger ») :**
- **D4 6268/6250** — le `FDC_TRACK_BYTES_STANDARD` actif d'Hatari vaut 6268 (formule 6250 commentée).
- **BL-MST** — `IoMem_FixVoidAccessForMegaST` (ioMem.c:172-196) dé-faute `$FF8A3E/3F` sur Mega ST
  AUSSI : la carte de fautes NeoST est identique. Le résidu valeur/latch est **résolu** : `$3E/$3F`
  lisent 0xFF (`Blitter.cpp:134`) et les écritures y sont ignorées (`Blitter.cpp:159`), comme
  `IoMem_VoidRead`/`IoMem_VoidWrite`.
- **Cartouche vide 0xFF** — Hatari `memset 0xFF` (cart.c:117) = NeoST.
- **MIDI bits SR (OVRN/DCD/CTS/FE/PE)** — midi.c:39-41 ne les modélise pas non plus : parité exacte
  avec l'oracle.

**Divergences OUVERTES à jour (par sous-système, sévérité décroissante)**

**Vidéo/Glue** — cœur STF = très élevée (glue-selftest 19/0, datations read −6 / write +2 / align
−25 actives par défaut et validées Cuddly 250/250, EL 40/40, spec512 10/10) :
- **[moyenne, systémique] Hybride WS1/WS3 ✅ TRANCHÉ : WS3 complet (2026-07-08)** — NeoST adopte
  le wakestate par défaut de l'oracle (`VIDEO_TIMING_DEFAULT = WS3`, video.c:624), qui partage
  avec le STE l'IRQ HBL à cpl. Implémentation (cf. `glue::` dans `VideoGlue.hpp`) : positions
  horizontales Glue **+1** (`kWsInc`, fenêtres de tricks + DE stockés + Remove*_Pos 503 + HSync
  −49/−9 + canal Hbl_Pos 512/508/224), **IRQ HBL à cpl** (`kHblOff` défaut 0), VBL 64 (déjà bon).
  Séparation clef découverte dans le code Hatari : `Video_CalculateAddress` (compteur $FF8205+),
  `spec512.c` et la copie écran utilisent les constantes **FIXES** `LINE_START/END_CYCLE_*`
  (video.h:91-95), HORS table wakestate — les ancres de rendu NeoST (56/376) restent donc fixes,
  les DE stockés (table WS) sont re-normalisés −inc au rendu, et les datations read −6 / write +2 /
  spec512 −25 sont **inchangées** (fidèles-théoriques, WS-indépendantes — aucune recalibration
  nécessaire). Idem Timer B par défaut (`Video_TimerB_GetDefaultPos` = constantes fixes → 400).
  `NEOST_WS=1..4` pour A/B (WS1 remet HBL cpl−4 + VBL 60). **Validé** : glue-selftest 19/19
  (stimulus LEFT_OFF ajusté @8 — l'ancien @6, 4 cyc d'écart impossible sur HW, retombait
  fidèlement dans la fenêtre de restauration WS3), étalons TOUS OK, boot STF 50 Hz tos102fr
  **0 px** vs oracle, menu Cuddly **pixel-identique à la baseline HEAD** (190/250 trames à 0 px
  vs oracle sur les mêmes trames — les 60 restantes = phase d'animation des drapeaux due à la
  latence de la touche fifo côté oracle, identique baseline), flicker spec512 inchangé (résidu
  838→839 préexistant, invariant WS), son STE : cloche bit-identique, fetch FIFO déplacé de
  +4 cyc avec le HBL (0,003 % de l'étalon DMA — voulu). Le terrain est prêt pour V1/V2 (les
  valeurs de la branche STE d'Hatari se porteront telles quelles).
- **[moyenne] V1 branche STE Glue ✅ PORTÉ (2026-07-08)** — table STE dans `glue::Timing`
  (Preload_Start 0/36/40 : le GST MCU teste les positions de PRELOAD du MMU ; Line_Set_Pal 56,
  HSync −52/−12, Remove 500, HBL à cpl, inc=0 — pas de wakestate) + phase 1 STE de
  `updateGlueState` (video.c:2444-2651) : fenêtres preload, restauration LEFT_OFF stricte `<` 4
  avec variante **LEFT_OFF_2_STE** pile à 4 (+20 octets, DE_start 16, écran −8 px,
  `BORDERBYTES_LEFT_2_STE`), ligne NO_DE freq dans (36,40], latch res **sans** le −1 STF
  (video.c:2224 « not the case for the STE GST MCU »). Phases 2/3 communes (elles lisent la
  table machine). **Validé** : selftest 22/22 sur STE (3 cas LEFT_OFF_2_STE ajoutés), étalons
  TOUS OK, chemin ST strictement inchangé (Cuddly-ST 0 px vs oracle) ; le menu Cuddly sur
  NeoST-STE **casse désormais comme le vrai STE** — couleurs faussées/hachures/scroller
  corrompu, **196/250 trames pixel-identiques à l'oracle Hatari-STE** (Δ=−10, zone mur+robot ;
  le reste = glissements de phase du clignotement bistable de la casse, sensible au cycle exact
  de la touche fifo — la « contrepartie » documentée du 2026-07-03 est résorbée : NeoST-STE
  n'est plus « trop propre »).
  **[moyenne] V2 tricks résolution ✅ PORTÉ (cœur, 2026-07-08)** — `updateGlueRes`
  (`VideoGlue.cpp`) = port de `Video_WriteToGlueRes` (video.c:1637-1753) : **overscan MED-RES**
  (LEFT_OFF + med@20/28/36 → `OVERSCAN_MED_RES` + champ décalage source bits 20-23 ; hi→med ≤20
  → `LEFT_OFF_MED` +26 o ; variante STE `LEFT_OFF_2_STE_MED` +20 o/−16 px), **stab med**
  (hi/med/lo@16 → retrait gauche low propre) et **scrolls « hardware » droite 13/9/5/1 px**
  (les deux familles de fenêtres, lo ≤32 après hi/med et lo ≤40 après hi/lo/med). Rendu
  **multi-résolution PAR LIGNE** (port `Video_StoreResolution`) : lignes med décodées en
  2 plans (2 px/cyc) au sein d'une trame basse rés, base de décodage décalée de (2−champ)
  OCTETS (⚠ pas en pixels : stride 186 ≢ 0 mod 4 → l'appariement des mots de plans dépend de
  l'origine octet), émission = MOYENNE des 2 px med par colonne (même réduction que l'oracle
  2×, les DEUX phases vérifiées), calage émission −4 px med (1er mot med 2 cyc après DE_start).
  **VALIDÉ : écran greetings No Cooper 0 px vs oracle Hatari** (étalon `nocooper_greetings`,
  RÉFÉRENCÉ SUR L'ORACLE, max_diff 0 — chaque ligne : hi@0/lo@12/med@20 + 60/50@376/384 + stab
  hi/lo@444/456) ; selftest +4 scénarios V2 (31 ST / 34 STE) ; étalons TOUS OK, spectrum/Cuddly
  inchangés. L'écran principal (`nocooper`) : nappe/logo/bordures déjà 0 px, texte scrollé 2 px/
  trame à phase de touche près — l'« écart 891 px » d'hier était un artefact de phase (mesuré :
  0 px à sa phase). **Restent hors périmètre, documentés** : hardscroll 4 px plein écran de
  Paulo Simoes (med@84 → lo@92-104, ajuste le pointeur vidéo par ligne — étalon requis), hacks
  « TEMP » Closure/DOLB (reniflage PC/opcode chez Hatari — non portables tels quels), ~~alias
  $FF8261~~ (porté le 2026-10-20), rendu med 640 natif en trame mixte (buffer 416 : réduction ×2 documentée).
- **[basse→moyenne] Rendu par-ligne daté à la frontière d'instruction** : `renderLine(y)` part
  APRÈS l'instruction qui enjambe DE_end (376) — une écriture palette dans `[376, 376+carry)` est
  vue par la ligne y (Hatari : y+1). Intermittent par nature (cf. candidats SHO).
- **[basse] ✅ corrigé le 2026-07-12** — ~~Seuil spec512 `kSpec512Threshold=512`~~ : seuil
  ramené à 1 comme Hatari (`Shifter.cpp:108`, test `Shifter.cpp:662` ≙ spec512.c:140-143) ;
  plus de bascule de CHEMIN de rendu trame à trame.
- **[basse] `lineSnap_` seulement sur trames à écritures freq/res** — une trame sans trick mais
  en course avec le faisceau est relue en fin de trame (Hatari copie TOUJOURS par-ligne).
- **[basses]** ~~$FF8260 lu sans `|0xFC` sur ST (video.c:5281-5298)~~ ✅ 2026-07-09 (`Shifter::read8`) ; quirks E605/Tekila
  $FF8205/07/09 pendant DE : exceptions par opcodes FIXME/partielles d’Hatari,
  pas un défaut matériel démontré dans NeoST (audit 2026-10-19), port différé
  jusqu’à reproduction E605/Tekila. VBlank et remise à ON au VSYNC
  portés le 2026-10-18 (video.c:3443-3487) ; ~~attribution replayGlue à longueur fixe hors
  `NEOST_LINELEN_ATTR`~~ ✅ **verrou ON par défaut depuis le 2026-09-01** (V3 clos,
  `ShifterInternal.hpp:31` ; historique : verrou dédié OFF depuis A16 le 2026-08-27, segfault
  `--glue-selftest` corrigé le 2026-08-28) ;
  ~~CyclesPerVBL±4 si la dernière ligne change de freq~~ **RETIRÉ le 2026-08-25, faux positif
  prouvé** (cf. V3) ;
  STOP réveil granularité 2 cyc (Moira) vs quantum 4 (Hatari) → phase E-clock d'IACK mod 4.

**MFP** — chaîne IRQ/timers/GPIP quasi 1:1 (NeoST fait même le spurious $60 que Hatari laisse en
TODO) :
- **[✅ PORTÉ le 2026-09-02 — et l'entrée qui disait « RÉFUTÉ » était FAUSSE, cf. ⚠ ci-dessous]
  `MFP_UpdateTimers` avant tout accès registre du MFP.**
  ⚠ **CORRECTION D'UN VERDICT.** Une première rédaction de cette entrée, le matin même,
  concluait « correctif prescrit RÉFUTÉ À LA MESURE, ne pas re-tenter » : le port faisait
  passer l'étalon `mfp_poll` de 80 à 88 px contre l'oracle. **Ce verdict était un artefact** :
  il était mesuré AVANT la correction de l'échéance arrondie de `readTimerData` (le vrai
  défaut de cet étalon, corrigé le même jour). Une fois cette base saine, le port est
  **neutre sur `mfp_poll` — 0 px contre l'oracle** — et il n'y avait donc jamais eu de
  raison de le rejeter. Leçon : juger un correctif contre une référence elle-même fausse
  produit un verdict faux, et un verdict faux écrit dans l'inventaire coûte plus cher
  qu'une case vide.
  **Ce que le port corrige, et Hatari le nomme** (mfp.c:135, entrée du 2022/01/27) :
  « *fix the game Super Hang On, where `bclr #0,$fffffa0f` to clear Timer B ISR sometimes
  happens at the same time that Timer C expires, which used the wrong ISR value and gave
  **flickering raster colors*** ». Sans le dispatch, l'écriture qui acquitte l'ISR travaille
  sur un ISR qui n'inclut pas encore l'expiration concurrente : l'acquittement porte sur la
  mauvaise valeur, une interruption raster est perdue ou rejouée, et la ligne sort avec la
  palette de sa voisine — des bandes de couleur pleine largeur, à hauteur arbitraire, par
  intermittence. C'est le symptôme rapporté par l'utilisateur sur ce jeu.
  **Portée mesurée** : 125 890 accès registre sur 1,4 M (≈ 9 %) trouvent effectivement un
  timer échu à servir — le chemin travaille en permanence, seule sa conséquence visible est
  rare. Verrou d'A/B : `NEOST_MFP_UPDTIMERS=0`.
  **Ce qui reste vrai de l'ancienne rédaction** : le dispatch doit être CIBLÉ sur les
  sources `TIMER_*` et surtout pas un `syncTo` nu, qui réactiverait le modèle sync-driven
  réfuté (deadlock Enchanted Land).

- **Les DEUX autres pistes « Super Hang-On » d'Hatari, instruites le 2026-09-02.** Le nom
  du jeu apparaît QUATRE fois dans les sources d'Hatari ; après `MFP_UpdateTimers`, les
  trois restantes ont été lues et confrontées à NeoST :
  - ✅ **Délai de 4 cycles sur la montée d'IRQ** (mfp.c:107, 2013/03/01, « fix […] Super
    Hang On, Super Monaco GP, Bolo ») — **DÉJÀ PORTÉ** : `kIrqDelayToCpu`, `irqTime_` et
    la source `Scheduler::MFP_IRQ` armée à `irqTime_ + 4`, avec le cas « délai déjà
    écoulé » (≙ `MFP_ProcessIRQ`, verrou `NEOST_MFP_EXACT` bit1).
  - ✅ **Bit pending posé DEUX FOIS avant l'IACK** (video.c:320, 2013/05/03, « correct fix
    for Super Monaco GP, Super Hang On […] ») — **DÉJÀ CORRECT PAR CONSTRUCTION** : NeoST
    modélise HBL/VBL par des BOOLÉENS (`hblPending`/`vblPending`, `Cpu68k.cpp:58-59`,
    commentés « ≙ pendingInterrupts = 0 »), effacés à l'acquittement et lus comme un
    NIVEAU pour l'IPL. Poser le bit deux fois s'y confond donc naturellement en une seule
    interruption — ce qu'Hatari obtient par un code dédié.
  - ✅ **Cycles d'écriture dans `MFP_IRQ_Time`** (mfp.c:113, 2013/03/14, « properly fix
    Super Hang On ») — **MANQUAIT, porté le 2026-09-02**. Hatari date une écriture MMIO à
    `currcycle + 4` (`Cycles_GetInternalCycleOnWriteAccess`), « the number of cycles when
    the write will be **completed** ». NeoST datait ses IRQ nées d'une écriture registre à
    `liveNow()`, or sa propre convention veut que la fin d'accès soit à **+2** (Moira a
    déjà facturé le SYNC de tête — cf. `Cpu68k::cyclesIntoInstr`, convention que le
    Shifter applique déjà à ses écritures palette). Les IRQ étaient donc antidatées de
    2 cycles, et comme la visibilité CPU court depuis cet instant (`irqTime_ + 4`),
    l'exception partait 2 cycles trop tôt. Corrigé (`Mfp::writeEventTime`, 9 sites).
    ⚠ **Aucun effet pixel DÉMONTRÉ à la valeur juste** : sur Super Hang-On en jeu, `+0` et
    `+2` rendent la même image. Ce qui EST démontré, c'est que le chemin pilote bien
    l'émulation — `NEOST_MFP_WRITE_END=40` déplace 24 773 px sur la même trame. C'est donc
    un port de FIDÉLITÉ, adopté sur la lettre d'Hatari et non sur une image, et c'est dit
    ainsi. ⚠ `mfp_poll` ne peut pas juger ce point : son programme masque les IRQ
    (`SR=$2700`), il est donc insensible même à un décalage de 40 cycles.

- **[historique] ~~L'écart de latence IPR/ISR~~** Ce qui était écrit
  ici depuis le 2026-08-25 (« un timer expirant PENDANT l'instruction qui polle est vu en retard,
  jusqu'à 157 cycles ») décrivait un état dépassé. Confronté à l'oracle sur l'étalon `mfp_poll`,
  bâti exprès pour l'exhiber : **IPRA est IDENTIQUE à Hatari sur les 100 lignes**. Le modèle BLOC
  préempte déjà le timeslice CPU à chaque échéance de timer (`Scheduler::schedule` → `endSlice_`),
  et BL4/D3 ont fermé le reste ; il ne restait plus rien à rattraper.
  ⚠ **Caduc — le port est EN PLACE** (cf. l'entrée ✅ ci-dessus, `Mfp.cpp:63-70, 324, 418`) ;
  la consigne qui suit est conservée comme trace du verdict erroné du matin du 2026-09-02.
  ~~**Ne pas re-tenter le port.**~~ `MFP_UpdateTimers` (dispatch ciblé des sources `TIMER_*` en tête
  de `Mfp::read8`/`write8`, à l'horloge live) a été ÉCRIT et MESURÉ le 2026-09-02 : il ne ferme
  rien et **dégrade l'étalon de 80 à 88 px** (il fait recharger le timer avant la lecture de TADR,
  ajoutant une ligne divergente). Balayage de l'instant de dispatch sur ±12 cycles : aucun offset
  n'atteint 0 px, et le meilleur (−12) ne fait que reproduire l'image NON corrigée. Le patch a été
  retiré. La borne de 157 cycles reste vraie comme MÉTRIQUE de `Scheduler::timerMaxLate` (elle est
  un maximum sur toute la trace, boot compris), mais elle ne mesure aucun écart de rendu.
- **[moyenne ✅ corrigé le 2026-09-02] Compteur vivant des timers lu sur l'échéance ARRONDIE** —
  le VRAI résidu de cet étalon, et il n'était écrit nulle part. `readTimerData` reconstruisait le
  compteur depuis l'échéance vue par le `Scheduler`, qui n'en est que le **plafond entier**
  (`scheduleTimerAt` : `next = (nextSub + 255) >> 8`) : le reste était surestimé de presque un
  cycle CPU, et comme le compte est un `ceil` (≙ `MFP_CYCLE_TO_REG`, mfp.c:393), TADR sortait **un
  cran trop haut** chaque fois que le reste tombait sur un multiple du prescaler. Mesuré : 6 lignes
  sur 100 (période 19), **toutes NeoST = Hatari+1**, 80 px / 114816. Hatari ne peut pas avoir le
  défaut — son `InterruptHandlers[].Cycles` EST la valeur fractionnaire (unités internes CPU<<8,
  `CYCINT_SHIFT`) et `CycInt_FindCyclesRemaining` la soustrait telle quelle de l'horloge live.
  **Correctif** : partir de l'échéance SOUS-CYCLIQUE que NeoST tenait déjà (`Mfp::timerDueSub_`,
  8 bits de fraction, au save-state depuis v11) et ne lâcher la fraction qu'à la conversion
  CPU→MFP. Résultat : **0 px contre l'oracle**, les 100 octets IPRA ET les 100 octets TADR
  identiques ; `mfp_poll` promu `ref_kind: snapshot` → **`hatari`** (le corpus oracle de la CI
  passe de 7 à 8). Garde vérifiée par mutation : revenir au plafond entier rend 80 px.
  ⚠ `storeStoppedCounter` a reçu le MÊME changement par cohérence (chez Hatari les deux chemins
  sont le seul `MFP_ReadTimer_AB/CD`, avec `TimerIsStopping`) — mais **aucun test ne le couvre** :
  le muter seul laisse l'étalon vert. C'est un port raisonné, pas une correction mesurée.
- **[moyenne-basse] ✅ corrigé (2026-08-14)** — conversion MFP→CPU et grille périodique
  conservées en unités ×256 comme `cycInt` : Timer C 200 Hz = 40106,238 cycles sans
  perdre la fraction à chaque recharge. Échéances `timerDueSub_` incluses au save-state v11.
- ✅ **AER bit3 mid-ligne corrigé (2026-10-19)** : anciens fronts échus servis
  avant mutation, puis recalage immédiat sur le prochain front strictement futur
  de la ligne courante, sinon suivante (`Video_AddInterruptTimerB`). Grille Glue,
  masquage vertical et dates IRQ conservés. Vérifié par banc synthétique 50/60/mono ;
  cela ne vaut pas validation du jeu Seven Gates of Jambala.
- **[basses]** GPIP0 BUSY est désormais corrigé via `gpipSetLine`
  (2026-10-19) ; XSINT respecte déjà DDR7 dans le périmètre revérifié. RS232 CTS/DCD/RI
  `raise()` direct (volontaire, fixture) ; ✅ **élection chronologique par lot (`MFP_UpdateNeeded`) — portée le 2026-09-02, lot
  inter-callbacks fermé le 2026-09-03 (A42).** La règle d'Hatari : une ENTRÉE d'interruption ne déclenche pas l'élection,
  elle pose son bit et sa date et marque « à faire » ; l'élection a lieu plus tard, une
  fois toutes les entrées reçues, pour « choisir la date de la PLUS ANCIENNE »
  (mfp.c:1084-1087). C'est ce qui rend opérante la règle `Pending_Time <= Pending_Time_Min`
  de `MFP_InterruptRequest` — sans elle, une entrée plus RÉCENTE mais plus prioritaire
  l'emporte, là où le 68901 sert la plus ancienne (Hatari 2013/04/21, « fix Fuzion CD
  Menus 77, 78, 84 »). NeoST élisait immédiatement à CHAQUE entrée : `pendingTimeMin_`
  était donc consommé avant l'arrivée de la suivante et ne pouvait jamais départager.
  **Ce qui est porté** : `Mfp::raiseAt` ne fait plus qu'armer `irqUpdateNeeded_` ;
  l'élection est faite par `flushIrqUpdate()`, appelé au calcul d'IPL
  (`neostUpdateIpl`) et en fin de `Mfp::updateTimers` (≙ mfp.c:689). Les paires d'entrées
  d'une MÊME fonction — `TXERR`→`TXEMPTY`, `RXERR`→`RXFULL` — sont désormais départagées
  correctement. Verrou d'A/B : `NEOST_MFP_BATCH=0`.
  **2026-11-10 :** l'élection suit désormais la priorité fixe de la fiche ; le lot ne sert
  plus qu'à dater le front de la plus ancienne requête (§ *Élection MFP par priorité fixe*).
  ✅ **Fermé le 2026-09-03 (A42)** : `Scheduler::setDispatchHooks` borne le lot ; `Machine`
  suspend l'élection pendant le dispatch (`Mfp::setInDispatch`, garde `Mfp.cpp:1154`) et la
  tranche une fois en fin de lot avant de relire l'IPL (`Machine.cpp:250-262`, verrou
  `NEOST_IPL_BATCH=0`). Mesuré : 123 entrées groupées sur 1 000 123 (Super Hang-On).
  *Historique :* ~~CE QUI RESTE~~ : chez Hatari le flush est PAR INSTRUCTION (boucle
  CPU, newcpu.c:3005/5509) ; chez NeoST il est par CALLBACK, parce que `Machine` fait
  suivre chaque callback d'ordonnanceur d'un `cpu.updateIpl()` (18 sites). Deux timers MFP
  échus dans le MÊME `runTo` sont donc encore élus SÉPARÉMENT. Mesuré sur Super Hang-On :
  **0 groupement sur 1 000 000 d'entrées** — la fenêtre se referme aussitôt. Le port
  actuel ne change donc AUCUNE image (A/B à 0 px sur Super Hang-On, `mfp_poll`,
  `blitter_timer`, `trace_odd`) ; il rend la règle opérante là où elle peut l'être, sans
  prétendre couvrir le cas inter-callbacks. Le fermer demande de sortir `updateIpl()` des
  callbacks pour un unique appel en fin de dispatch — une refonte du pilotage de l'IPL,
  à faire séparément et avec son propre filet. **[volontaires]** jitter Lethal Xcess (hack PC codé en dur, résolu
  par le vrai beam-sync) et « PATCH TIMER D » (hack de performance inutile ici) non portés.

**Son** — générateurs YM = port exact (tons/bruit LFSR 17 bits/enveloppes/mixeur/masques/
read-latch/PWM/LPF C10/HPF/resampler 16.16 : tous vérifiés 1:1 contre sound.c/psg.c) :
- **[moyenne, audible] S3 gain LMC ×2 manquant ✅ corrigé (2026-07-07 soir)** — `kLmcMakeup = 2.0`
  appliqué aux gains LMC (`DmaSound.cpp:442-464`, ≙ ×2 de `left/right_gain` dmaSnd.c:1152-1153,
  1460-1461) et `kDmaGain` passé de 0,7 à 0,375 (= ¾ × ½). *Avant :* `outScale_=0.5` STE ×
  gains plafonnés à 1,0 → **YM STE −6 dB** vs Hatari-STE et vs NeoST-ST, ratio YM:DMA décalé
  (candidat n°1 « Rick Dangerous »). Validé : cloche GEM ST vs STE, ratio RMS **1.000**.
- **[moyenne] S4 table DAC ✅ corrigé (2026-07-07 soir)** — la table MESURÉE est le DÉFAUT, comme
  le `YM_TABLE_MIXING` d'Hatari (configuration.c:807) : mesures Paulo Simoes 16³ vendorisées
  (`ym2149_fixed_vol.h`) et interpolées en 32³ (port de `interpolate_volumetable`,
  sound.c:505-543), cf. `YM2149.cpp:89-159` (`dacTable`, interpolation `:113`). *Avant :* seul le modèle circuit
  (≙ `YM2149_BuildModelVolumeTable`, qu'Hatari ne prend qu'avec `--ym-mixing model`) → timbre et
  balance différents sur accords 2-3 voies, ST ET STE. Le modèle reste accessible par
  `NEOST_YM_MIXING=model` (A/B).
- **[moyenne] S2 FIFO 8 octets + avance HBL DMA ✅ corrigé (2026-07-07 soir)** — port complet du
  modèle Hatari : FIFO anneau 8 octets fetchée par MOTS (`fifoRefill` ≙ dmaSnd.c:342), entretenue
  à chaque HBL (`DmaSound::onHbl` appelé de `Machine::onHbl` ≙ `DmaSnd_STE_HBL_Update`
  video.c:3322), consommation DAC datée au reste fractionnaire (`updateDac` ≙ Sound_Update +
  frameCounter_float) qui **capture les octets au fetch** dans un anneau fixe consommé par le
  rendu audio (mixSegment/mix ne relisent PLUS la RAM en fin de trame — un programme qui modifie
  le tampon pendant la lecture est maintenant fidèle : cas Mental Hangover / Power Up Plus). Fin
  de trame détectée **au fetch** (XSINT/Timer A en avance ≤ 8 octets, quantifiée HBL, ≙ vrai HW) ;
  `Scheduler::DMASND` n'est plus armé. Compteur $FF8909+ = adresse de FETCH après synchronisation
  (≙ `DmaSnd_GetFrameCount`). Réalignement mono→stéréo (`fifoSetStereo` ≙ dmaSnd.c:419) + événement
  MODE daté pour la cadence du rendu. Piège débusqué au passage : la dette de rééchantillonnage du
  rendu hôte doit être PLAFONNÉE à 1 octet en sous-alimentation, sinon le rattrapage saute des
  octets en rafale (l'étalon montrait 21 % d'octets B au lieu de 33 %). **Validation** : étalon
  dédié `tools/make_dmasnd_test.py` (tampon modifié mid-trame par le handler VBL, fenêtre B
  transitoire jamais visible à la frontière de trame) → NeoST capture 33,3 % de mots B, oracle
  Hatari (bâti DANS ce conteneur, SDL2 2.30 présent — AVI + trace `--trace dmasound`) 33,2 % ;
  `NEOST_DMASND_TRACE=1` émet le refill au format Hatari pour diff direct. Étalons 19/0 + 8 OK,
  WAV cloche GEM / Rick Dangerous II bit-identiques (YM intact).
- **[basses]** ~~Horloge YM figée 250 000 Hz~~ **✅ 10ᵉ passe : 250 663 Hz** (= MCLK/2/2/4/8,
  MÊME MCLK ST et STE chez Hatari — le « 250 332 STE » de cette liste était erroné) ;
  ~~écritures YM rejouées au grain ~48 kHz vs frontière 250 kHz~~ ✅ **CORRIGÉ le
  2026-09-02, et ce n'était PAS un « jitter »** : `synthesizeFrame` datait chaque écriture
  registre en ÉCHANTILLONS HÔTE, donc toutes celles tombant dans le même échantillon
  étaient ÉCRASÉES sauf la dernière. Sur un flux lent c'est bien le jitter ≤ 21 µs décrit
  ici ; sur un DIGIDRUM c'est une **DÉCIMATION**. Mesuré sur Super Hang-On (rapport
  utilisateur « le PSG grésille ») : **897 instants sonores par trame — 44,9 kHz — dont
  350 seulement résolus par la grille hôte, soit 61 % du flux perdu**, d'où le repliement
  entendu. Les écritures sont désormais posées sur la grille **250 kHz**, comme Hatari
  (`Sound_Update` avant `Sound_WriteReg`, psg.c:346) : 561 instants résolus, et le
  rééchantillonneur pondéré filtre au lieu de décimer.
  **Vérifié à l'oracle** (spectre sur la même fenêtre de 4 s, AVI audio d'Hatari) :
  | | <1k | 1-3k | 3-6k | 6-10k | 10-16k |
  |---|---|---|---|---|---|
  | NeoST avant | 92,5 % | 3,1 % | 2,3 % | 1,4 % | **0,5 %** |
  | NeoST après | 93,5 % | 2,8 % | 2,0 % | 1,2 % | **0,3 %** |
  | Hatari | 93,8 % | 2,5 % | 2,0 % | 1,2 % | **0,3 %** |
  NeoST rejoint l'oracle exactement dans les bandes où tombait le repliement.
  Instrument conservé : `NEOST_YMEV_DIAG=1`. ⚠ Les 37,5 % d'écritures qui tombent encore
  dans un pas déjà occupé sont R9 et R10, du MÊME instant que le R8 qui les précède de 8 et
  28 cycles : les séparer synthétiserait des transitoires de 1-3,5 µs qui ne sont pas du
  signal mais l'ordre d'écriture du 68000 — et que le passe-bas C10 du STF efface. Ce n'est
  donc pas un reliquat à corriger ; ~~HPF appliqué au YM seul vs
  au MIX YM+DMA en STE~~ **✅ 10ᵉ passe : HPF déplacé sur le mix** (`applyHpfStereo/Mono`) ;
  `mixing≠1`+DMA arrêté ne mute pas le YM (volontaire, `DmaSound.hpp:59-60`) ;
  ~~signe DMA non inversé~~ **✅ 10ᵉ passe : `kDmaGain=−0.375`** ; garde
  `nAudioFrequency≥40000` du LPF STF non portée (sans effet à 48 kHz).

**FDC/DMA (actualisé le 2026-10-18)** — stall FIFO et ancrage anti-dérive
étaient déjà portés. Wait states ajoutés selon Hatari : 4 cycles CPU à l’écriture
$8604/$8606 et à la lecture $8604 hors SCREG ; aucune attente sur lecture $8606,
adresses. Le registre de densité Mega STE facture aussi 4 cycles CPU
(approximation Hatari restant à mesurer sur matériel). Accès octet fautif rejeté avant attente ; observation hors
exécution CPU sans effet d’horloge. La conversion Mega STE 16 MHz suit la source
Hatari (2 cycles bus), sans nouvelle mesure physique. Push PSG, reset FIFO et
UpdateAll sont portés ; restent notamment les choix STX D1/D2.

**Bus (actualisé le 2026-10-18)** — $FF860E/0F : densité active sur Mega STE
uniquement ; les accès autorisés sur les autres profils lisent FF et ignorent les
écritures. $FF8A3E/3F étaient déjà void FF ; régression ajoutée.

**Blitter** — à jour au 2026-07-07 (audit + port mid-word + fenêtre CPU 64 accès réels, § dédié
plus haut). ~~Exécution CPU parallèle pendant la tranche~~ ✅ 2026-10-19 (`Cpu68k.cpp:577-621`) ;
~~cache MegaSTE 16 MHz compté comme accès bus~~ faux positif (Hatari idem) ; RMW/TAS atomique
dans le modèle courant (BL5).

**ACIA/IKBD (actualisé le 2026-10-18)** — délais des interrogations horloge,
joystick, souris absolue, rapports de configuration et réponse Froggies portés.
L’attente est globale comme `SCI_TX_Delay`, quantifiée à 1024 cycles par bit ; les
plages aléatoires Hatari sont remplacées par leur valeur centrale pour conserver
le déterminisme. Une réponse en attente remplace le délai ; l’octet déjà en vol
termine sa transmission. Pause, tampon plein et état sauvegardé sont couverts.
La phase sous-octet du SCI n’est pas simulée ; reset $F1, autosend VBL, taux $17
et transit CPU→IKBD restent hors de ce lot.
~~[NOUVEAU, basse] MIDI : TDRE ne tombe jamais sans TIE (vs midi.c:271,188 —
un poll du SR MIDI voit un émetteur infiniment rapide)~~ ✅ corrigé le 2026-10-18 : TDR et TSR distincts, TDRE tombe à l'écriture TDR et remonte au chargement du TSR, indépendamment de TIE (`MidiAcia.cpp:134-143`).

**SCC** — inchangé depuis 2026-06-15 (SC1/SC1b tranchés).

**Chantier « lignes transitoires Super Hang-On » — candidats classés (agent vidéo + MFP)**

> **✅ RÉSOLU (10ᵉ passe, 2026-08-06)** : aucun des candidats ci-dessous — la cause était
> l'**IACK MFP vectorisé 4 cyc trop court** (12 → 16, mesuré à l'oracle instrumenté).
> Cf. § 10ᵉ passe. La section est conservée pour l'historique de la méthode.

Contexte : per-HBL, handler « Timer B → table → `stop #$2100` → HBL écrit couleurs 2+3 » ;
bande d'horizon fixe déjà corrigée (STOP niveau-sensible). Les lignes brèves à position
aléatoire demandent soit un changement de chemin de rendu, soit une écriture attribuée à la
mauvaise ligne, soit un handler très en retard :
1. **Bascule du seuil spec512 trame à trame** (`kSpec512Threshold=512` ; SHO ≈ 420 accès
   palette/trame, juste sous le seuil) → le rendu ALTERNE par-ligne ↔ spec512 (palette roulante
   + relecture RAM). *Test : logguer `paletteAccesses_`/`spec512Active_` par trame pendant
   l'artefact ; forcer le seuil très haut et voir si ça disparaît.*
2. **Écriture palette dans `[376, 376+carry)`** (handler retardé par préemption Timer C/IKBD) →
   ligne y chez NeoST, y+1 chez Hatari. *Test : `NEOST_PAL_TRACE`, chercher cyc ∈ [340..512],
   corréler avec la position de l'artefact ; oracle `--trace video_color`.*
3. **HBL coalescé** (handler+préemption > 1 ligne → `hblPending` absorbe un HBL → le dégradé
   glisse d'une ligne jusqu'à la resynchro Timer B). Hatari a le même latch mais le LOGGE
   (video.c:3292-3305). *Test : compteur « pending déjà levé » dans raiseHbl vs log Hatari.*
4. **Amplificateurs** : phase de réveil STOP mod 2 vs mod 4 (E-clock IACK mod 10) ; HBL à 508
   (WS1) vs oracle 512 (WS3) — *A/B `NEOST_HBL_OFF=0` sur la repro in-game* ; dérive de
   troncature MFP→CPU (si un timer en mode délai est impliqué).
5. *(écartés)* : Timer B position/fenêtre (convergents), V2/LINELEN (SHO ne change pas de freq
   in-game — vérifier `syncWrites_` vide), MFP UpdateTimers (l'IRQ n'est pas affectée).

Oracle : repro in-game headless (DESKTOP.INF #Z + `--keys-at`/`--mouse-at`, cf. mémoire),
`NEOST_PAL_TRACE` par trame, `hatari --trace video_color,video_hbl` fastfdc des deux côtés,
diff des (ligne, cyc) des écritures couleurs 2/3 sur ~200 trames.

**Chantier « Rick Dangerous sonne différent en STE » — candidats classés (agent son)**

**✅ RÉSOLU (2026-07-07 soir)** — les deux candidats principaux sont CORRIGÉS :
1. **S3** : `kLmcMakeup=2.0` (port du ×2 de dmaSnd.c:1152) + `kDmaGain` 0.7→0.375 — le YM STE
   ressort à pleine amplitude comme le ST (cloche GEM : ratio RMS STE/ST = **1.000** mesuré) et
   le DMA à ¾ exactement comme Hatari. 2. **S4** : table DAC mesurée par défaut
   (`src/core/ym2149_fixed_vol.h` vendorisé, port exact d'`interpolate_volumetable`), l'ancien
   modèle reste sous `NEOST_YM_MIXING=model` pour A/B. Outillage créé : **`--sound-dump F.wav`**
   headless (48 kHz stéréo s16, chaîne GUI complète YM+DMA+LMC) — validé keyclick/cloche GEM +
   musique Rick Dangerous II STE (profil RMS par seconde, pas d'écrêtage). Reste à comparer À
   L'OREILLE contre le vrai Hatari (machine STE des deux côtés !) — les [basses] (pitch −2,3
   cents, jitter 21 µs, HPF mix) sont documentées si un écart subsiste.

**État des mécanismes CPU « gated » (Cpu68k.cpp, référence rapide)**

ON par défaut : `NEOST_LINELEN` (par-ligne, 2026-07-08), `NEOST_IACK` + `NEOST_IACK_AT` (E-clock + bloc au point d'IACK réel ≙
iack_cycle), **`NEOST_IACK_SYNC`** (dispatch des événements échus AU point d'IACK ≙ CycInt_Process,
2026-08-07 — rebase de quantum inclus), `NEOST_IACK_MFP=16` (bloc IACK MFP mesuré à l'oracle),
`NEOST_RAM_SLOT` (créneau bus RAM 4 cyc ≙ wait_cpu_cycle_*), `NEOST_RAISE_COMMIT=3`
(commit IPL au dispatch HBL+VBL), dispatch BLOC. OFF par défaut : `NEOST_RAISE_WINDOW`
(différé ipl_fetch à la frontière — mesuré : Hatari CE committe sans différé), `NEOST_ECLOCK_ON` (legacy),
`NEOST_IPLDELAY` (crude), `NEOST_IPLFETCH` (fidèle ipl_fetch_next dans Moira — candidat de
refonte non validé in-game), `NEOST_PIN_ARM` (réfuté), `NEOST_VC_WAIT` (redondant avec
RAM_SLOT), `NEOST_LINELEN=0` (désactive le canal par-ligne, **ON par défaut** depuis 2026-07-08),
`NEOST_V2` (ne gate plus que le raccourcissement HBL, `Machine.cpp:158-163`), `NEOST_SYNC_DISPATCH` (réfuté).
*Ajout 2026-10-20 (hors Cpu68k, ON par défaut)* : `NEOST_LINELEN_ATTR` (`ShifterInternal.hpp:31`,
depuis 2026-09-01), `NEOST_MFP_UPDTIMERS` (`Mfp.cpp:28`), `NEOST_MFP_BATCH` (`Mfp.cpp:60`),
`NEOST_IPL_BATCH` (`Machine.cpp:256`).

Sondes (pas des bascules — inertes si la variable n'est pas posée) : `NEOST_IACK_DISP=1`
(fréquence des IACK où un événement était réellement échu) et **`NEOST_QDELTA_DIAG=<seuil>`**
(sonde de non-régression de **BL3** : imprime, à chaque entrée de `Cpu68k::run`, l'écart
`busOfClock(horloge CPU) − sched.now()` s'il atteint `<seuil>`, plus un récap tous les
100000 runs). ⚠ Ce delta vaut **40** en régime normal — décalage de RESET (`Moira::reset`
lit SSP/PC avant que l'ordonnanceur ne démarre), CONSTANT, absorbé au 1ᵉʳ IACK, **sans
rapport avec le blitter**. Ce qu'on traque est un **escalier** (136, 272, … 1088 avant le
correctif BL3) : `=1` montre tout ce qui est non nul, `=100` ne montre que les blits.

**Bilan 5ᵉ passe** : sur 26 entrées re-vérifiées — 9 corrigées (5 par bc15a67), 4 faux positifs,
11 ouvertes (majorité basses), 2 assumées. Fidélité « très élevée » partout ; les deux fronts
utiles sont désormais **ciblés et testables** : raster SHO (candidats 1-3 + traces) et son STE
(S3/S4 + oracle WAV).

## Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**1ʳᵉ passe.** Comparaison ligne à ligne du code NeoST (`src/`) au source C d'Hatari
(`extern/hatari/src`, commit `c9906f1`), par un workflow de 7 sous-agents, un par
sous-système ; cible ST / Mega ST / STE / Mega STE, 68000 Moira cycle-exact. Bilan : fidélité
élevée à très élevée partout ; aucune divergence ne casse un boot EmuTOS ni un boot `.ST`
normal ; restent surtout des cas-limites, des tricks de démos « hardcore » et quelques branches
STE/STF non câblées.

**Statut des corrections (passe du 2026-06-15).** Les écarts **bornés et vérifiables** ont été
corrigés (✅ ci-dessous) : BL1 (Blitter 65536), BL2 (rejet accès octet aux registres mot),
S1 (filtre LPF STF câblé), BU1 (miroir PSG), MIDI (master reset sans purge + RDR persistant).
Validés : `glue-selftest` 19/0, boots ST/STE/MegaSTE **pixel-identiques** à avant. Les chantiers
**cycle-exacts** (V1-V3 vidéo, S2 FIFO son, D3 stall FIFO) restent **différés** : leur
validation exige l'oracle Hatari headless, désormais **BÂTI** (`extern/hatari/build/src/hatari`,
v2.6.1) → ces chantiers sont validables, cf. `docs/HATARI_AUTOMATION.md`. Les
points « choix de comportement » **tranchés** (SC1 loopback SCC honoré = datasheet, D1/D2 WRITE
TRACK STX, NeoST plus correct en HD/ED — tous « NE PAS corriger ») et les marginaux (`$FF8264`,
F1, M1) sont laissés documentés pour suivi.

**2ᵉ passe d'audit approfondi (2026-06-15, workflow 7 agents)**

Objectif : creuser **plus profond** que la 1ʳᵉ passe (lecture ligne-à-ligne des fonctions clés)
et **vérifier les 4 correctifs mergés**. Verdict global : fidélité **confirmée**, **aucune nouvelle
divergence HAUTE**, les 4 correctifs sont CORRECTS. La passe remonte surtout des cas-limites
**basses**, quelques **moyennes** nouvelles, et **2 bugs nets actionnables**.

**Vérification des correctifs mergés**
- ✅ **BL1** (Blitter 65536) — CORRECT : X (bouclage 16 bits) et Y (`int 0→65536`) = 65536 exact, readback 16 bits fidèle, pas de débordement.
- ✅ **BL2** (rejet accès octet) — CORRECT en **écriture** (liste `$3A-$3D` exacte vs `Blitter_CheckAccess_Byte`) ; **lecture complétée le 2026-10-18** : miroir brut MMIO séparé (BL-R).
- ✅ **S1** (filtre LPF STF) — CORRECT (`applyLpfStf250` = `LowPassFilter`, activation `!STE` = `Config_IsMachineST`). Réserve : condition `nAudioFrequency≥40000` d'Hatari ignorée (sans impact à 48 kHz).
- ✅ **BU1** (miroir PSG) — CORRECT : décodage `addr&3`, plage close à `$FF88FF` (pas de chevauchement `$FF8900`), wait-states inclus.
- ✅ **MIDI** (no-purge + RDR persistant) — CORRECT, mais effet de bord **M-MIDI** (ci-dessous).

**Nouveaux — BUGS NETS actionnables — ✅ CORRIGÉS**
- **BUS-LEAK ✅ corrigé** *(basse-moyenne, bug réel)* — `Bus::write16`/`write32` branche blitter
  faisaient `return` **sans restaurer `ioAccessWidth_`** → après le 1ᵉʳ blit mot, les bus-errors
  d'accès **octet** ($FF9200/lightpen/FDC) restaient désarmées en permanence. **Fix :**
  `ioAccessWidth_ = saved` ajouté avant le `return` des deux branches blitter (`Bus.cpp`).
- **BL-GPIP3 ✅ corrigé** *(moyenne, bug réel)* — la ligne GPU_DONE (GPIP3) était posée à
  `finishTransfer` mais **jamais ré-armée haute** → blit-done « toujours vrai » dès le 2ᵉ blit.
  **Fix :** `start()` dé-asserte la ligne (`setBlitterLine(false)`) au (re)démarrage de chaque blit
  (`Blitter.cpp`), comme Hatari `Blitter_Start` (blitter.c:895) ; `finishTransfer` la rabaisse.

**Nouveaux — MOYENNES (fidélité)**
- **Timer B événementiel corrigé (2026-11-04)** : les accès MFP servent désormais le front DE déjà échu avant de lire le compteur. L’exclusion de `TIMER_B` dans `runMfpTimersTo` pouvait rendre la valeur précédente pendant une instruction. Le flux des 25 491 instructions du délai vidéo initial de TOS 2.06 concorde avec Hatari ; la collision de pile ultérieure reste ouverte. Références et limites : `CASE_STUDIES.md`, cas TOS 2.06.
- **Origine VBL du témoin Hatari — ne pas porter (2026-11-04)** : `video.c:4984-4993 @ f0736b24` soustrait un dépassement mesuré sur l'horloge immédiate à l'horloge globale sans les cycles internes CPU. Les traces TOS 2.06 montrent des périodes PAL raccourcies de 12 cycles sans changement de mode. Une contre-épreuve dans une copie temporaire d'Hatari restaure les origines et périodes de NeoST. À phases d'index imposées identiques, il reste 60 cycles d'écart à AUTO ; la collision NeoST n'est pas fermée. Sources, limites et recettes dans `CASE_STUDIES.md`.
- **MFP ✅ porté (2026-09-02)** — ~~pas de dispatch des timers échus (`MFP_UpdateTimers`) avant
  lecture des registres d'IRQ~~ : `Mfp::updateTimers` → `Scheduler::runMfpTimersTo` en tête de
  `Mfp::read8`/`write8` (`Mfp.cpp:63-70, 324, 418`), `NEOST_MFP_UPDTIMERS` ON par défaut ;
  détail → l'entrée MFP de l'inventaire ci-dessous.
- **SON S3 ✅ corrigé (2026-07-07)** — gain LMC ½-amplitude : table DAC pleine + `outScale_=0.5` **sans le ×2** que Hatari
  met dans `left/right_gain` → le YM STE ressort **~6 dB trop bas** relativement quand le LMC est à
  plein volume ; ratio YM:DMA aussi décalé.
- **FDC ✅ porté (2026-08-25, `D-PSG`)** — ~~changement lecteur/face « **pull** » au lieu de
  « push »~~ : `Machine::setPortASink` appelle `Fdc::refreshDriveSide()` à chaque écriture du
  port A du PSG (`Machine.cpp:211-225` ≙ `psg.c:419-420` → `FDC_SetDriveSide`).
- **MIDI M-MIDI ✅ corrigé** — l'ACIA MIDI a désormais un `rdrf_` **distinct** de `!rx_.empty()`
  (`MidiAcia.cpp/.hpp`) : le master reset l'efface (SR → TDRE seul, conforme `ACIA_MasterReset`)
  **sans purger la file** → l'octet reste relisible via RDR, et RDRF retombe correctement. Le
  bouclage « M MIDI » reste fonctionnel (file vide au reset du diagnostic) — mais il faut
  désormais **brancher la fiche** (`--loopback`) : depuis le 2026-08-21 le câble OUT→IN est
  débranché par défaut, comme chez Hatari et sur un vrai ST (cf. CASE_STUDIES § Cubase Lite).

**Nouveaux — BASSES (cas-limites/cosmétiques)**
- **Vidéo** : filtre « écriture redondante » absent (freq/res rejouées même inchangées) ;
  ~~`$FF8260` bits 2-7 non forcés à 1 sur ST~~ ✅ **corrigé (2026-07-09)** + ~~alias shifter `$FF8261`
  non géré~~ ✅ **corrigé** (lecture) : `$FF8260`/`$FF8261` = port de `Video_Res_ReadByte`
  (video.c:5281) — STF/Mega ST forcent bits 2-7 à 1, STE à 0 ; `$8261` renvoyait 0xFF (void) → mode
  (`Shifter.cpp` read8). ✅ **Écriture `$8261` portée le 2026-10-20** (`Shifter::writeShifterRes`,
  port de `Video_WriteToShifterRes` video.c:1888-2006) : un `move.b` vers `$FF8261` change la
  résolution du SHIFTER seul (ni timings ni bordures Glue, ioMemTabST.c:71 / ioMemTabSTE.c:120) ;
  un `move.w` vers `$FF8260` donne l'octet haut aux deux, l'octet bas est ignoré (le Shifter ne
  lit que D8-D9) ; les lectures `$FF8260/61` rendent la valeur Shifter. **res 3** = Shifter arrêté :
  stop posé au cycle-ligne ≥ 64 (DE actif), retour ≥ 72 et ≤ 32 cycles après → lignes suivantes
  décalées de 0/4/8/12 px, compteur −0/−2/−4/−6 octets en fin de ligne (`vc_.stopInc`) ; ligne
  dont toute la fenêtre DE est couverte par un arrêt = aire active noire, bordures intactes
  (extension NeoST, cf. § *Vidéo* ; avant le 2026-10-20 : ligne arrêtée au commit, ce qui
  noircissait la ligne précédente). glue-selftest +36 vérifs ;
  aucun logiciel réel connu ne l'exerce. ⚠ Incertitudes (commentaires du code) : noir franc vs
  couleur 0, lecture OCTET de `$FF8261` (alias complet conservé), trick sur STE (modèle STF
  appliqué, comme Hatari), persistance du décalage aux trames suivantes (TODO video.c:1915 —
  NeoST garde la trame courante, comme Hatari). Non modélisés : pixels noirs pendant un stop
  bref, résolution Shifter ≠ Glue (0/1/2) au rendu, géométrie de trame à res 3 via `$FF8260` ;
  chemin `PrevSize` partiel ; quirks démos `$FF8205/07/09` (E605/Tekila).
- **FDC** : `dmaResetFifo` ne remet pas `bufPos_`/`dmaBytesToTransfer_` ; recalcul densité superflu
  à chaque lecture statut ; borne parseur STX (chemin secteurs complet) ; pas d'`indexCheckUpdate`
  avant la commande.
- **Son** : ~~compteur bruit testé `>=` dans la garde 125 kHz (vs 250)~~ ✅ (5ᵉ passe, bc15a67) ;
  ~~pas de HPF sous-sonique sur le canal DMA~~ ✅ 2026-08-07 (HPF sur le MIX STE,
  `DmaSound::applyHpfStereo`, appelé `AudioMix.cpp:38`) ; ~~`mode_` non masqué `&0x8f` (relecture)~~ **déjà fait** (masqué à l'écriture,
  `DmaSound.cpp:589` → relecture masquée) ; ~~masque adresse DMA `$3fffff` non appliqué~~ ✅ déjà
  porté pour les profils RAM ≤4 Mo (`v & 0x3F` sur l'octet haut, `DmaSound.cpp:574, 577` ≙
  `DMA_MaskAddressHigh`).
- **Blitter** : ~~**BL-R**~~ ✅ (2026-10-18, miroir brut `ioRaw_`) read8 ne rejetait pas l'accès octet aux registres mot (rend la valeur vive
  vs IoMem rance) ; **BL-MST** ✖ faux positif (5ᵉ passe) `$FF8A3E/3F` dé-fauté sur Mega ST (void seulement sur STE — carte
  de bus-faults, non touchée).
- **Bus** : ~~wait-state 4 cyc des registres FDC/DMA non facturé~~ ✅ 2026-10-18 (`Fdc::registerWait`) ; ~~`$FF860E/0F` densité routé sur STE
  simple~~ ✅ 2026-10-18 (Mega STE seul) ; ~~`$FF8A3E/3F`→0x00 au lieu de 0xFF~~ ✅ **corrigé (2026-07-09)** : `Blitter::read8`/`write8`
  traitent `$3E/3F` en void (lit 0xFF, écritures ignorées ; ioMemTabSTE.c:199) ; ~~trou MMU STF
  bank0=128K/bank1=2048K non émulé~~ ✅ porté le 2026-08-13 (`mmuTranslate`).

**Conclusion**
La 1ʳᵉ passe avait capté l'essentiel ; les 4 correctifs sont validés. **Corrigés à la 2ᵉ passe
(✅)** : BUS-LEAK, BL-GPIP3, MIDI M-MIDI — validés `glue-selftest` 19/0 + boots ST/STE/MegaSTE
pixel-identiques. **Différés** (validation impossible ici) : **S3 gain LMC** (audio non vérifiable
sans WAV oracle ni écoute — risque de déséquilibre/clip), ~~**FDC drive/side push**~~ → **CORRIGÉ le
2026-08-25 (`D-PSG`)** : ce n'était pas un raffinement cycle-exact mais un **chemin manquant**.
`Machine::setPortASink` appelle désormais `Fdc::refreshDriveSide()` à chaque écriture du port A
du PSG (port de `psg.c:419-420` → `FDC_SetDriveSide`). Sans lui, un programme qui écrivait sa
commande FDC AVANT de sélectionner le lecteur restait à `driveSel_ = -1` pour toujours (Stardust
STE : gel noir, `drv=-1`, INTRQ jamais levé). Après : `drv=0`, 374 294 lignes FDC au lieu de
4714, intro jouée, puis recherche de la disquette 2 dans le lecteur B — comme l'oracle.
**MFP UpdateTimers** : ✅ **PORTÉ le 2026-09-02** — le `runTo` ciblé sur les sources `TIMER_*`
prescrit ici est en place et actif par défaut (`Mfp::updateTimers` → `Scheduler::runMfpTimersTo`,
`Mfp.cpp:63-70`, appelé `Mfp.cpp:324, 418` ; verrou `NEOST_MFP_UPDTIMERS=0`). La conclusion
« NÉGATIVE / patch RETIRÉ » écrite le matin même était un artefact de mesure (prise avant la
correction de l'échéance ARRONDIE du compteur vivant) : une fois cette base saine, le port est
neutre sur `mfp_poll` (0 px) — cf. l'entrée MFP de l'inventaire ci-dessus. Ce qui reste vrai de l'ancien texte :
le motif de report « risque de réentrance » était bien CADUC (`Scheduler::runTo` est ré-entrant
depuis BL4, garde RAII `FiringGuard`), et un `syncTo` nu reste à proscrire — il réactiverait le
modèle **sync-driven RÉFUTÉ** (deadlock Enchanted Land, `Cpu68k.cpp`, `IMPLEMENTED.md`), à
~1590 dispatches mid-instruction par trame. Et les basses
**cycle-exactes** (vidéo) / niche (bus N2-N5, blitter BL-R/BL-MST). À reprendre quand l'oracle
Hatari headless (`extern/hatari/build/src/hatari`) est bâti.

**3ᵉ passe — sous-systèmes périphériques (2026-06-15, workflow 5 agents)**

Couvre les sous-systèmes **NON audités** par les passes 1-2 : **RTC RP5C15, ACSI/DMA HD,
GEMDOS HD, FPU MC68881, SCU**. Verdict : portages globalement **très fidèles** ; aucune des
divergences ne casse le boot. Trouvailles actionnables ci-dessous (terrain neuf → vrais bugs).

**Actionnables (par sévérité)**

> **Statut des corrections (2026-06-15).** ✅ **CORRIGÉS** (validés : build, `glue-selftest` 19/0,
> boots ST/STE/MegaSTE pixel-identiques, **FPU test ROM 9/9**) : **SCU reset** (`Scu::reset(cold)`
> + appels `Machine::reset/hardReset`) · **FPU propagation NaN** (renvoie l'opérande NaN quiété) ·
> **FPU SNaN→SNAN** (flag softfloat `flag_signaling` distinct → `EXC_SNAN`) · **FPU masques
> FPCR/FPSR** (`&0xFFF0` / `&0x0FFFFFF8`) · **FPU FSGLMUL** (entrées tronquées 24 bits) ·
> **ACSI INQUIRY `buf[4]`** (valeur fixe 31) · **GEMDOS `.`/`..` en sous-répertoire** (paramètre
> `subdir`) · **FPU FSCALE ∞/NaN** (NaN→propagation, ∞→OPERR+NaN, plus d'UB) · **FPU octet AEXC**
> (UNFL accumulé seulement si INEXACT ; INEX sur INEX2 OU OVFL) · **GEMDOS `only_invalid`** (passe
> « caractères invalides » séparée de la troncature, `?` ne matche que les caractères invalides) ·
> **FPU FMOVECR INEX2+arrondi** (table `fpp_cr` portée : `inex` + `rnd[4]` par mode RN/RZ/RM/RP,
> arme `EXC_INEX2`/`AEXC_INEX`). ⏸️ **DIFFÉRÉS** (table de données / plateforme / plomberie / non
> vérifiables headless) : ACSI délai IRQ post-transfert · FPU arrondi de précision
> FMOVE/FABS/FNEG (plomberie softfloat) · FPU packed decimal bit-exact.
> ✅ **Sortis de cette liste le 2026-09-02** : GEMDOS recomposition Unicode macOS (portée et
> gardée à deux niveaux) et les arrondis de conversion SORTANTE du FPU (L/W/B/S/D).
> ✅ **Sortis le 2026-10-18** : précision des unaires FPU et décimal empaqueté,
> comparés aux véritables fonctions Hatari compilées (détails ci-dessous).

- ✅ **SCU — jamais réinitialisé au reset** *(HAUTE — CORRIGÉ)* : `Scu::reset(bool cold)` existe
  (`Scu.hpp:87-92` : masques/états à 0, GPR1=0x01, GPR2 seulement à froid) et `Machine::reset()`
  comme `hardReset()` l'appellent (`Machine.hpp:103` et `:125`). *Avant :* aucun reset du SCU, donc
  `SysIntMask`/`VmeIntMask` **persistants** au reset doux (Hatari `SCU_Reset` les met à 0).
- ✅ **FPU — propagation des NaN perd le payload** *(ÉLEVÉE — CORRIGÉ)* : `propagateNaN` /
  `propagateNaN1` renvoient l'opérande NaN RÉEL (signe + payload) quiété, port du chemin
  SOFTFLOAT_68K (`SoftFloatX80.hpp:82-94` vs `softfloat-specialize.h:321-365`). *Avant :*
  default-NaN `0x7FFF8000…` systématique.
- ✅ **FPU — SNaN lève OPERR au lieu de SNAN** *(ÉLEVÉE — CORRIGÉ)* : softfloat lève désormais un
  `flag_signaling` distinct (`SoftFloatX80.hpp:83,89`) que `Fpu::sfFold` replie en
  `EXC_SNAN`/vecteur 54 (`Fpu.cpp:129`), `flag_invalid` restant sur OPERR/vecteur 52
  (`Fpu.cpp:130`, vs `fpp.c:88-89`).
- ✅ **ACSI — INQUIRY `buf[4]` erroné** *(MOYENNE — CORRIGÉ)* : `buf[4]` (« Additional Length »)
  garde la valeur fixe **31** de `inquiry_bytes[4]`, simplement recopiée (`Acsi.cpp:252-260` vs
  `hdc.c:218-246`). *Avant :* écrasé par `count()-5` (variable) → pilote HD trompé.
- ✅ **ACSI — taille au montage (2026-10-19)** : images dépassant
  UINT32_MAX secteurs refusées avant conversion au lieu d’une taille tronquée.
  Maximum NeoST : 2 Tio moins 512 octets ; limitation des compteurs actuels,
  sans revendication de limite du matériel. Slot UltraSatan conservé sans carte.
- ✅ **ACSI — borne signée grande capacité (2026-10-19)** : compte
  READ/WRITE comparé aux secteurs restants sans conversion signée. Début
  d’une image de plus de 1 Tio accessible ; fin stricte et compteurs inchangés.
  Banc sparse POSIX, saut explicite sous Windows ou FS non sparse.
- ✅ **ACSI — destination WRITE différé (2026-10-19)** : cible et secteur
  figés avant ouverture DMA, comme le FILE engagé par Hatari. Nouvelle
  sélection pendant le paquet suivant sans rediriger l’écriture vers une
  autre image ; phase conservée en sauvegarde v45. Anciens v44 refusés.
- ✅ **ACSI — délai d'IRQ post-DMA (2026-10-18)** : `acsiDmaTransfer` efface
  la source HDC puis programme `Scheduler::ACSI_IRQ` après 1 000 cycles CPU, comme
  `ACSI_TRANSFER_MIN_CYCLES` dans `hdc.c` : 1 000 cycles bus à 8 MHz, 500 sur MegaSTE
  à 16 MHz. Une bascule de vitesse conserve les cycles CPU restants. Les données et l'adresse DMA sont mises
  à jour immédiatement. L'acquittement des octets reste immédiat, y compris quand
  le dernier octet déclenche déjà le DMA : ce sont deux chemins distincts chez
  Hatari. Le reset annule l'échéance, le prochain DMA la remplace ; une nouvelle
  commande seule ne l'annule pas. Tests MMIO + Scheduler et restauration d'état.
  **Limite** : délai fixe de l'oracle, pas une mesure matérielle ni un test Idris OS.
- **GEMDOS — `Dsetpath` retire un masque de fichier final** *(DIVERGENCE VOLONTAIRE, 2026-07-08)* :
  le bureau TOS ouvre un dossier via `Dsetpath("C:\DOSSIER\*.*")` (chemin + masque). Hatari
  laisse `access("…/DOSSIER/*.*")` échouer → EPTHNF → alerte « Impossible de définir le dossier
  par défaut ». NeoST retire un dernier composant contenant `*`/`?` avant le test (Dsetpath ne
  définit qu'un RÉPERTOIRE ; vrai TOS ignore la partie fichier). Débloque entrer/écrire/exécuter
  dans les dossiers au bureau. Dossier inexistant reste -34. (`GemdosHd.cpp` gemChDir)
- ✅ **GEMDOS — points en sous-dossier (2026-10-19)** : `Fsfirst`/`Fsnext`
  exposent désormais `.` et `..` quand les attributs et le masque les incluent,
  comme Hatari/FAT ; noms DTA exacts, sans transformer `..` en `+.`. À la
  racine, aucune entrée point ; autres fichiers cachés `.nom` toujours filtrés.
  L’ancienne divergence volontaire de présentation est remplacée par le contrat
  de recherche attendu par les programmes GEMDOS.
- ✅ **GEMDOS — erreur de recherche (2026-10-19)** : `ENOENT` reste une entrée
  à sauter, mais les autres erreurs `stat` remontent en `EINTRN` ; elles ne sont
  plus confondues avec une fin normale `ENMFIL`.
- ✅ **GEMDOS — matching « caractères invalides » (`only_invalid`)** *(MOYENNE)* : `addPathComponent`
  fait désormais DEUX passes distinctes comme Hatari — troncature (`*`, `onlyInvalid=false`) puis
  caractères invalides (`+`→`?`, `onlyInvalid=true`) — et `fsfirst_match` ne fait matcher un `?`
  « invalide » qu'un caractère réellement invalide pour Atari (`filenameInvalidChar`, port de
  `Str_Filename_Invalid_Char`). Plus de risque d'ouvrir le mauvais fichier hôte.
  (`GemdosHd.cpp` vs `gemdos.c:1374-1396`)
- ✅ **GEMDOS — recomposition Unicode NFD→NFC macOS** *(MOYENNE, macOS — CORRIGÉ le 2026-09-02)* :
  `Str_DecomposedToPrecomposedUtf8` (str.c:726) porté en `neost::hostpath::precomposeUtf8`
  (`HostPath.cpp`), table des 53 couples reprise TELLE QUELLE, et branché sur les deux mêmes
  sites que Hatari — `matchHostDirEntry` (≙ gemdos.c:1201/1214) et le listing Fsfirst
  (≙ gemdos.c:3182). `determineMaxPartitions` n'en a pas besoin (Hatari n'y convertit pas
  non plus : seule la première lettre y est lue).
  **Le bug était RÉEL et il est mesuré** : sans la recomposition, un fichier créé avec les
  octets NFD (« cafe » + U+0301, ce que macOS rend à `readdir`) est INTROUVABLE quand on le
  cherche sous sa forme précomposée — vérifié par mutation sur APFS, qui préserve bien les
  octets tels qu'écrits (`gemdos-selftest` : 14 OK → 13 OK / 1 FAIL).
  ⚠ **Ce que le port apporte exactement** : ni NeoST ni Hatari ne convertissent le JEU DE
  CARACTÈRES sur ce chemin (comparaison octet à octet, « conversion charset off » des deux
  côtés) — le gain n'est donc pas un affichage correct des accents côté TOS, mais la
  COHÉRENCE macOS ↔ Linux : le même dossier hôte rend désormais les mêmes noms, de la même
  longueur, donc la même troncature 8.3 et le même aller-retour listage → ouverture.
  Gardé à DEUX niveaux : `selftest_logic` exerce la fonction pure (13 cas, dont l'accent en
  fin de chaîne, la combinaison hors table et la marque tronquée) depuis n'importe quelle
  plateforme — même discipline que `Style` pour les chemins Windows — et `gemdos-selftest`
  exerce le câblage de bout en bout avec un vrai fichier sur disque.
- ✅ **FPU — précision et décimal empaqueté (2026-10-18)** : FSGLMUL/FSGLDIV,
  FSCALE, FMOD et octet AEXC étaient déjà portés. FMOVE/FABS/FNEG appliquent
  maintenant la précision FPCR avec sa plage d'exposant ; FMOVECR garde l'exposant
  étendu et porte aussi les motifs `fpp_cr_undef`, ajustements et CC particuliers.
  Le décimal P utilise `SoftFloatDecimal.hpp`, sans libc flottante : conversion
  dans les deux sens, k ≤ 0, INEX1 entrant et INEX2 sortant. `completeInput`
  conserve les exceptions de conversion et recalcule leur priorité après l'opération.
  Bancs reproductibles : `tools/test_fpu_unary_oracle.py` (1 443 cas) et
  `tools/check_fmovecr_oracle.py` (2 048 cas), véritables fonctions Hatari compilées.
  `tools/test_fpu_decimal_oracle.py --sanitize` ajoute 161 348 contrôles
  décimaux (comparaisons au C original et gardes sur les encodages invalides),
  sans échec ni diagnostic UBSan.
  Les offsets $40–$7F de ce dernier exercent la fonction ROM par CIR ; le décodeur
  CPU d'Hatari les refuse en amont par F-line et n'est pas simulé par ce banc.
  **Garde volontaire** : sortie P d'un étendu non canonique → OPERR+NaN, pour
  éviter les décalages indéfinis du source décimal amont. Le k dynamique reste
  fixé à 17, le registre Dn étant inaccessible par le dialogue périphérique actuel.
- ✅ **FPU FINTRZ — exceptions d’arrondi (2026-10-18)** : le statut local qui force
  le mode vers zéro est maintenant fusionné dans le statut principal, avant FPSR
  et livraison CIR. INEX2 et SNAN ne sont plus perdus. Banc reproductible
  `tools/test_fpu_next_oracle.py --check-mutation` : 1156 cas FINT/FINTRZ,
  zéro échec ; 354 avec le défaut rétabli. Mini-ROM : groupes 53 et 54 dédiés.
- ✅ **FPU — masques FPCR/FPSR non appliqués** *(BASSE — CORRIGÉ)* : les bits réservés sont forcés
  à 0 au chargement depuis `<ea>` — `fpcr_ & 0xFFF0`, `fpsr_ & 0x0FFFFFF8` (`Fpu.cpp:590-591`,
  cf. Hatari `get_features`).

**Choix intentionnels / NeoST plus correct que Hatari (NE PAS « corriger »)**
- **RTC TEST/RESET en écriture seule** — Ricoh EK-086-9908 p.7 réserve
  Eh/Fh à l’écriture. NeoST ne relit plus les commandes mémorisées : zéro
  selon MAME, sans affirmation sur les bits flottants du bus réel. Actions
  RESET conservées ; anciens octets d’archive gardés pour le layout v44.
- **RTC temps émulé** (cycles) vs `localtime()` hôte — déterminisme headless (assumé).
  Le rattrapage conserve désormais les durées au-delà de 90 000 secondes,
  sans boucle seconde par seconde ni changement de source temporelle.
- **RTC Mega-only** — le RP5C15 n'existe **physiquement que sur Mega** (NeoST > simplification Hatari
  qui l'expose sur toute ST/STE).
- **RTC banques et contrôles** — NeoST suit Ricoh EK-086-9908 p.6–7 :
  deux banques, alarmes indépendantes, RESET, ADJ, 12/24 h et compteur
  bissextile. Les chiffres sont conservés sans conversion implicite lors
  d’une écriture du sélecteur ; API DateTime en 24 h. Sonde TOS aux adresses
  2/3 conservée. Sorties CLKOUT/ALARM et modes d’inspection TEST non émulés.
  TIMER EN bas conserve une retenue du diviseur, délivrée à la reprise sans
  rattrapage multiple, avec phase sous-seconde continue (Ricoh p.7).
  Annulation par RESET du diviseur/ADJ déduite du reset des étages, non mesurée.
- **MIDI reprise BREAK** — phase issue du dernier changement CR0..1,
  selon le timer TX ACIA générique d’Hatari ; prochain front conservé après
  snapshot v38. Le backend MIDI d’Hatari est simplifié. Ceci ne porte pas
  les bits physiques. Les départs TDR ordinaires suivent désormais cette même
  phase CR ; changer le diviseur recadence les fronts TSR restants sans modifier
  le format ni les données mémorisés. Archive MIDI inchangée.
- **IKBD phase TX ordinaire (2026-10-19)** — même phase CR pour les départs
  /64 8N1, les reprises BREAK et les TDR suivants. Un changement de diviseur
  recale le TDR en attente ; un TSR engagé garde son stop mémorisé. Autres
  formats/diviseurs et phase SCI exacte toujours hors du modèle. Champs v39 inchangés.
- **SCU encodage bit IRQ1 logicielle** — NeoST utilise le bit 1 (correct) vs bit 0 chez Hatari.
- **FPU transcendantes** : ✅ calculées depuis le 2026-10-20 par le port de `softfloat_fpsp.c`
  (`src/io/SoftFloatFpsp.hpp`), bit à bit comme Hatari (1 050 564 comparaisons, 0 écart). Limites
  connues, communes aux deux : algorithmes FPSP du 68040 et non microcode CORDIC du 68881 (dernier
  bit non garanti sur silicium) ; « zéro » non normalisé après underflow en précision simple ou
  double (`3F81:0…0`, traité Z), probablement un vrai ±0 sur 68881. Socket vide → « not found » —
  correct/hors périmètre.

**Confirmé FIDÈLE 1:1 (scruté cette passe)**
ACSI : réception paquet (A1/ICD/LUN), **toutes** les commandes SCSI (TUR/REQ SENSE/RD-WR 6-10/
INQUIRY/READ CAPACITY/MODE SENSE 00-04-3f/SEEK/FORMAT/SHIP/REPORT LUNS), MODE SENSE géométrie,
table de partitions DOS+Atari, incrément/masque adresse DMA, court-circuit FIFO. · GEMDOS : table
d'interception (23 opcodes), Fopen/Fcreate/Fread/Fwrite/Fseek/Fattrib/Fdatime/Frename/Fdelete,
Dcreate/Ddelete/Dsetpath/Dgetpath/Dfree, handles+aliasing, Pexec/LoadAndReloc/reloc, conversion
chemins, codes d'erreur, multi-partitions C..Z. · FPU : cœur softfloat add/sub/mul/div/sqrt/rem/mod/
roundToInt, vecteurs d'exception+priorités, prédicats FBcc/FScc, **valeurs** des constantes FMOVECR,
FCMP/FTST, octet quotient FMOD/FREM, FSAVE/FRESTORE (idle $1F18/null). · RTC : 16 registres, bank
AM/PM, mode, adresses impaires, init heure hôte. · SCU : gating IRQ (masques Sys/Vme), MFP6/SCC5 sur
VmeIntMask, niveaux 4/2/1, IRQ niveau 5 vectorisée, décodage adresses impaires.

**Bilan 3ᵉ passe** : 1 HAUTE (SCU reset) + 2 ÉLEVÉES FPU (NaN/SNaN) + ~8 moyennes — tous **bornés et
corrigeables sans oracle**, et **tous corrigés le jour même** (cf. le chapeau ci-dessus ; seuls
le délai d'IRQ ACSI et le décimal empaqueté sont portés le 2026-10-18, l'Unicode macOS est
corrigé le 2026-09-02, les arrondis de conversion sortante FPU aussi) (logique pure, pas de cycle-exactness). C'est la passe la plus productive
en correctifs actionnables, justifiant le ciblage des sous-systèmes vierges plutôt qu'un re-balayage.

**4ᵉ passe — couches d'intégration (2026-06-15, workflow 2 agents)**

Couvre les **dernières couches jamais auditées** : le **wrapper CPU/Moira** (`Cpu68k`, câblage
exceptions/IPL/bus-error/IACK/reset) et les **E/S** (joypads/paddles `StePads`, `JoystickInput`,
Centronics). Verdict : **très fidèles**. **2 divergences réelles — toutes deux corrigées** (SCC
No-Vector ; support imprimante Centronics) + des points cycle-exacts déjà cadrés.

> ⚠️ **Oracle Hatari non bâtissable ici** : SDL2 absent du conteneur → les divergences
> **cycle-exactes** (phase CPU↔faisceau, échantillonnage IPL au cycle, latence d'exception, jitter
> E-Clock à l'IACK) restent **bloquées dans cet environnement** ; elles nécessitent une session avec
> SDL2 pour construire `extern/hatari/build`. Déjà cadrées dans `TODO.md §beam-sync`.

**Trouvailles**
- **CPU — SCC No-Vector → mauvais vecteur** ✅ **corrigé** *(moyenne)* : sur IACK niveau 5 avec WR9
  NV armé (`Scc::processIack()` = -1), NeoST renvoyait l'auto-vecteur **29** (`24+level`, $74) au
  lieu du vecteur **spurious 24** ($60) d'Hatari (`iack_cycle` : `vector<0 → 24`). La branche MFP
  était déjà conforme. **Fix** : `Cpu68k.cpp` renvoie 24 sur `v<0` pour le SCC. (Validé : build,
  glue 19/0, boots ST/STE/MegaSTE pixel-identiques.)
- **Centronics — support imprimante** ✅ **corrigé** *(moyenne)* : le `printerSink_` du PSG est
  désormais câblé (`Machine`) → sur chaque front de strobe, l'octet du port B est **capturé dans un
  fichier hôte** (`Machine::setPrinterFile`, option headless `--printer FILE`) et la ligne BUSY
  (GPIP0) est assertée bas, port fidèle de `psg.c:388-390` (`Printer_TransferByteTo` +
  `MFP_GPIP_Set_Line_Input LINE0 LOW`). Sans fichier imprimante : no-op (défaut inchangé). Validé :
  mini-ROM imprimant « NeoST\n » via le protocole Centronics → fichier capturé identique.
- **PSG port A/B en entrée (joysticks parallèles) absent** *(très basse)* : Hatari recompose R14
  bit5 / R15 depuis les joysticks « parallel port » à la lecture (`psg.c:289-312`) — périphérique de
  niche, non émulé par NeoST.

**Confirmé FIDÈLE 1:1**
**CPU** : trame bus-error/address-error groupe 0, double-bus-fault→HALT (2ᵉ faute + SSP impair),
vectorisation IACK MFP niveau 6, auto-vecteurs VBL/HBL + clear pending, reset SSP/PC via overlay ROM,
gating IPL (priorité MFP>VBL>HBL ; SCU sur MegaSTE), STOP, wait-states PSG/MFP/ACIA/bus + E-Clock,
MegaSTE 16 MHz (créneau bus + cache). **E/S** : StePads (multiplexage $FF9202, boutons/directions
pads A/B, DIP MegaSTE 0xBF, paddles REALSTICK, lightpen, bus-errors octet/mot $FF9200-23),
JoystickInput (mapping, ports), suivi du front de strobe Centronics.

**Bilan 4ᵉ passe** : couche d'intégration **solide** ; SCC NV **corrigé** ; support imprimante
Centronics **ajouté** (capture `--printer` + BUSY). Le terrain LOGIQUE est désormais **épuisé** — il
ne reste que le **cycle-exact**, qui exige l'oracle (SDL2 absent ici).

---

## Inventaire par sous-système

Le détail de **ce qui est implémenté, puce par puce** — Cœur & boot, machines & mémoire,
Vidéo/Shifter, MFP, IKBD/ACIA, FDC & DMA, GEMDOS HD, Audio, Bus error & cartouches de
diagnostic, Frontend & outillage — a été déplacé dans
**[`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md)**. Ce fichier-ci reste la chronologie ;
celui-là répond à « NeoST gère-t-il X ? ».
