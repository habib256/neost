# Libretro — carte de la frontière

(c) 2026 VERHILLE Arnaud. Relevé du 2026-11-24 ; le module existe depuis le 2026-11-25.

Ce document décrit le cœur libretro de NeoST (`src/libretro/`) : ce que l'API libretro demande et ce que `neost_core`
offre, ce que le module fait, fonction par fonction, avec son cas du banc `tools/run_libretro.py`, les **règles** de
l'adaptateur, l'image (zoom, shaders), la construction par la chaîne de libretro et les paquets, le positionnement et
la comparaison face aux cœurs Hatari et hatariB, et les mesures de coût. L'ouvrir avant de toucher à
`src/libretro/`, d'ajouter un cas au banc ou de citer le coût d'un état ou d'une trame. L'usage par le joueur est dans le
[guide du paquet](../packaging/libretro/README.md). Ce qui reste ouvert vit au [`TODO.md`](../TODO.md), § 7, sous
« Cœur libretro » ; on le cite ici par le titre de l'item.

## Principe

Un cœur libretro est un **cinquième frontend**, au même titre que le GUI de bureau, le
headless, le web et Android. Il vit dans `src/libretro/` et ne fait que traduire :
`neost_core` ne dépend pas de libretro, comme il ne dépend pas de GLFW. Ce que chaque
frontend recopiait est passé dans le cœur, pour que le cinquième n'en fasse pas une
cinquième copie.

Trois contraintes libretro sont plus dures que celles des frontends existants :

1. **Un seul blob d'état** (`retro_serialize`), appelé à chaque trame par l'exécution
   anticipée (*run-ahead*), le jeu en réseau (*netplay*) et le retour arrière de
   RetroArch. Le blob doit être rapide, de taille fixe, et contenir tout ce qui change.
2. **Un processus, plusieurs jeux** : `retro_load_game` / `retro_unload_game` se
   succèdent sans redémarrer le processus. Rien ne doit fuir d'un jeu au suivant.
3. **Aucune sortie propre** : ni fenêtre, ni périphérique audio, ni `stderr` comme
   canal officiel. L'image, le son et les journaux passent par des rappels.

## Fonctions du module et cas du banc

Le module : `src/libretro/neost_libretro.cpp`, cible
`neost_libretro`, bâtie seule par `-DNEOST_LIBRETRO_ONLY=ON` (ou par
`-DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON` à côté du reste), n'exportant que ses
`retro_*`. Son guide d'utilisation est [`packaging/libretro/README.md`](../packaging/libretro/README.md) ; ses shaders sont
dans `packaging/libretro/shaders/`.

Inventaire daté. Depuis le 2026-11-25 : zoom adaptatif par la géométrie, options en catégories (anglais, français),
copies privées des disquettes, archives `.zip`/`.gz`, chargement accéléré, machine automatique, autorun des disquettes
non amorçables, disquettes sœurs, ports clavier et souris du netplay, shaders slang, archives `.7z`, module macOS
universel. Depuis le 2026-12-03 : clavier virtuel et aide, mappage des boutons et profils par jeu, triches, options du
joueur, shaders GLSL et sortie RF. Un zip par hôte sort de `release.yml` (jobs `libretro*`, § [Paquets](#paquets)).

Il est jugé sans RetroArch :

- `tools/run_libretro.py` le joue par un frontend ctypes (`tools/libretro_frontend.py`,
  sur le modèle de celui de POM2), un cas par processus, avec les seuls médias libres du
  dépôt : démarrage à 50 et 60 Hz annoncés d'emblée, cadrage, mono, copie privée des
  disquettes, chargement accéléré, programme sur C:, liste `.m3u`, autorun d'une disquette
  non amorçable, machine automatique (redémarrage en STE, sonde rattrapée laissée sur ST),
  état rejoué à l'identique, trames cachées ;
- `tools/check_slang.py` compile chaque étape des shaders en SPIR-V (glslangValidator) et
  contrôle les préréglages ;
- le job « Cœur libretro » de la CI fait les deux, et vérifie les exports ;
- `tools/retroarch_try.sh` le lance dans un **vrai RetroArch**, configuration isolée. Passé
  le 2026-11-25 sous macOS (RetroArch 1.22.2 Metal, M1), pilotes Vulkan et Metal : autorun
  de Bubble Ghost, options en français, 320 × 200 à 1,4 annoncés d'emblée, aucune annonce
  de géométrie ni de cadence ensuite, préréglage de cœur chargé seul et ses 5 passes
  compilées, image en jeu avec lignes de balayage et courbure (captures F8). RetroArch
  relance lui-même ses pilotes peu après le démarrage pour appliquer le préréglage ; le
  frontend de test, qui enregistre chaque annonce, n'en relève aucune du cœur.
- sous Linux, le job `retroarch` de `.github/workflows/libretro-linux.yml` lance `tools/retroarch_try.sh` dans le
  RetroArch d'Ubuntu, sous écran virtuel.

Un cas seul : `python3 tools/run_libretro.py --only <cas>` ; la liste : `rg '^def case_' tools/run_libretro.py`.
Les sous-sections disent ce que le module ajoute aux règles plus bas, et que les cœurs Hatari n'ont pas.

**Lot du 2026-12-07.** Sont entrés ce jour-là, chacun décrit dans sa sous-section :
[options matérielles](#coprocesseur-du-mega-ste-et-tailles-de-ram) (cartouche installée ou dans une M3U avec des
disquettes, MC68881 du Mega STE, banques ST de 256, 2 176 et 2 560 Kio) ;
[configuration par liste](#configuration-matérielle-par-liste) (modèle, ST-RAM et TT-RAM dans les M3U/M3U8, y compris
dans un ZIP, réglage manuel prioritaire, option de 8 Mio de TT-RAM dans le menu Système) ;
[têtes simple ou double face sur A et B](#têtes-des-lecteurs-a-et-b) et
[protection en écriture par lecteur ou par disquette](#protection-par-lecteur-et-par-disquette) ;
[lecteur A débranchable](#lecteur-a-débranché) ; Disc Control en pause depuis l'aide (« Médias à la manette », la page
et le changement en cours repris avec l'état) ; disquette suivante en B ; redémarrages à chaud et à froid pour les deux
manettes et récupération sur arrêt fatal du CPU ; cadrage (doublement entier, recadrages 240/270 lignes, marge des
bordures, géométrie TV automatique ou fixée sur PAL/NTSC, largeur CRT) ; témoins de disquette ; compteurs de
performance ; [état de réveil vidéo](#état-de-réveil-vidéo-st) (WS1–WS4, mesure avec la sonde de Troed/SYNC comme dans
le banc headless) ; souris relative ; directions des manettes.

### Machines et contenus (TT, Falcon, .m3u, CD, archives, .gemdos)

Sur TT030, le module expose la ST-RAM et la TT-RAM à leurs adresses physiques,
le moniteur ECL en 1280 × 960 et le bus SCSI. Une image `.scsi` sélectionne
le TT en mode automatique. L'option *TT030 sound heard* fait entendre le haut-parleur
interne (mono, coupé par le bit 6 du port A du PSG ; [B] *TT030 Hardware Reference Manual*, juin 1990, p. PDF 25,
« Port A Bit Assignments », sha256 93c17bee… : bit 6 = « *Speaker Disable », mais le manuel écrit « 0 disables internal
speaker », l'inverse du sens retenu ; NeoST coupe à PA6 = 1, d'après le schéma C301762-001 et le TOS 3.06 cités dans
`src/core/AudioMix.cpp`, pièces non rouvertes le 2027-01-01) au lieu des prises ligne ; hors état. Les états comprennent la MMU, les caches, le 68882
et les secteurs modifiés dans le calque du disque. [Guide TT030](TT_BRINGUP.md)

Le Falcon030 se choisit par l'option de machine, ou par un contenu `.ide`. Ses options
propres sont le moniteur couleur, le coprocesseur et la sortie écoutée (*Falcon030 sound
heard* : casque, moniteur ou haut-parleur interne, que le bit 6 du port A du PSG coupe ([B] Falcon030 Service Guide C303062-001, § 2.2.2 et
schéma C303007-001 rév. L f. 3, p. PDF 157 : IOA6, br. 10 du YM3439 U17, → XSPKON, sha256 05c2d222…) ; hors
état, elle change à chaud, comme `--falcon-output` du headless) ; la NVRAM de son DS1287 sort
en `RETRO_MEMORY_SAVE_RAM`, comme celle du TT. Une image `.ide` va à son port IDE, dans
l'ordre du disque ou au format du 68030 (reconnu à sa table de partitions,
`io/FalconIde.hpp`) ; les autres images de disque dur vont à son 5380. L'état comprend le
DSP, le Crossbar et l'image du VIDEL, dont la taille suit le mode vidéo : la borne de
`retro_serialize_size` réserve une image de 896 × 640 (`Videl::kMaxStatePicture`).
[Guide Falcon030](FALCON_BRINGUP.md#options-et-réglages-par-frontend-headless-gui-libretro-android-web)

**Plusieurs disques durs : une liste `.m3u`** (2026-12-04). Les images de disque dur d'une
liste vont, dans l'ordre, aux cibles 0, 1, 2… de leur bus : SCSI 0 à 6 sur TT et Falcon
(7 est l'initiateur), ACSI 0 à 7 ailleurs (`.acsi` force l'ACSI, sur le TT aussi), IDE
maître puis esclave pour `.ide`. Le reste de la liste forme la liste des disquettes de Disc
Control. Chaque disque a sa copie privée, son calque et sa base dans l'état, comme la cible
0 avant lui. Format retenu plutôt qu'un sous-système libretro (`SET_SUBSYSTEM_INFO`) : une
liste se charge comme un contenu ordinaire, se partage telle quelle au netplay et décrit en
un fichier la machine entière (disquettes et disques durs). Une liste qui ne contient que des
disques durs est admise ; `.scsi` y demande le TT et `.ide` le Falcon en machine automatique.
Cas `scsi_targets` et `falcon_ide` de `tools/run_libretro.py` (EmuTOS 512 Kio,
`roms/etos512us.img`, versionnée).

**Disque compact : `.iso` ou `.cue`** (2026-12-04). Une image ISO 9660 (blocs de 2 048 octets)
ou une feuille `.cue` (pistes de données et audio, [Audio CD](FALCON_BRINGUP.md#audio-cd)) va au
lecteur de CD-ROM SCSI, sur l'ID 6 que les `CONFIG.SYS` de MetaDOS donnent en exemple
(`Y:14`) ; elle se lit sans copie, le lecteur n'écrivant jamais. Sur le Falcon030, l'option
`neost_cd_drive` (« IDE (ATAPI) ») le met en ATAPI sur la première unité IDE libre ; il faut
alors un pilote ATAPI. Seule, l'image demande le Falcon030 en machine automatique, la machine
des titres sur CD-ROM. Dans une liste `.m3u`, la machine suit les disques durs (`.scsi` : TT,
`.ide` : Falcon), montés avant le lecteur. Le premier disque compact de la liste est dans le
lecteur ; tous sont des entrées « CD-ROM: » de Disc Control, après les disquettes. Ouvrir le
tiroir sur un CD retire le support du lecteur SCSI ou ATAPI. L'invité peut verrouiller le
lecteur. L'état porte l'identité du disque ou l'absence de support. Le core remet le disque
de l'état lorsqu'il figure dans la liste. Le son suit l'option `neost_cd_audio` (sortie ligne
mêlée, Audio In du Falcon avec sélection PSG, prise micro, rien). Un ST imposé refuse l'image.
Cas `cdrom_iso`, `cdrom_disc_control` et `falcon_cd_audio_in` de
`tools/run_libretro.py`.
Jeu de commandes, feuilles `.cue` et juges du lecteur : [Lecteur de CD-ROM](FALCON_BRINGUP.md#lecteur-de-cd-rom).

- **Les disquettes sœurs** forment seules la liste : la face B de Rainbow Islands est à un
  R3. Sœurs au sens de `MediaScan::areSiblingImages`, ET différant par un indice de
  disquette (« Disk 1 »/« Disk 2 », « _a »/« _b », « -D1 »/« -D2 ») : l'original et son crack
  (Vroom, « [cr Elite] ») ou deux compilations numérotées (« fuzcd077 »/« fuzcd078 ») ne
  forment plus de fausse liste.
- **Les archives** (`util/Archive` : deflate de stb_image, 7z du SDK LZMA) : `.zip`, `.zst`, `.7z`
  et `.gz` décompressés une fois dans `saves/neost/archives/<empreinte>/<nom>/`, jamais réécrits ; la liste `.m3u` de
  l'archive, sinon ses disquettes en liste, sinon son programme sur C: (jeu GEMDOS zippé),
  sinon son dossier en C:. `block_extract = true` : RetroArch n'en extrairait qu'un fichier.
  Chaque fichier est écrit sous `<nom>.part-N` puis publié par un renommage : une extraction
  interrompue ne laisse pas de fichier tronqué sous son nom. Les restes `.part-N` de plus
  d'une heure sont effacés au chargement suivant de l'archive (cas `archive_stale_parts`),
  comme les dossiers d'étape `<clé>.tmp-N` des copies privées interrompues (cas
  `stale_copy_stages`).
- **Les lecteurs `.gemdos`** (cas `content_gemdos`) : un **dossier** `<nom>.gemdos` est un lecteur C:, comme chez
  Batocera (`es_systems.yml`, entrée `atarist` : « Create a directory within the roms folder that has a .gemdos
  extension », dépôt batocera.linux @ `fe0c55834`). Il est copié une fois comme un dossier de programme. NeoST accepte
  aussi un **fichier** `<nom>.gemdos`, l'archive ZIP ou 7z d'un disque dur : tout va sur C:, même si elle contient des
  images de disquettes, qu'un `.zip` insérerait en A:. Un `.zip` dont tout le contenu tient dans un dossier
  `<nom>.gemdos` suit la même règle. Le bureau s'ouvre sans lancer de programme ; `#AUTO` dans une liste `.m3u`, qui
  accepte une ligne `<nom>.gemdos`, en choisit un. Le navigateur de RetroArch entre dans un dossier au lieu de le
  charger : l'ouvrir par un lanceur (Batocera, ligne de commande), une liste ou l'archive. Batocera passe un
  `.gemdos` à Hatari et à hatariB seulement : NeoST y attend que sa configuration le propose.
- **Les archives dans une liste** : une archive nommée par une liste `.m3u` ou choisie dans Disc Control donne sa (première)
  disquette ; sans disquette, l'insertion est refusée (cas `archive_as_disk`).
- **Les ZIP et 7z de médias mixtes** chargés comme contenu acceptent les disques durs et les
  CD. Une liste dans l'archive garde ses chemins relatifs et ses libellés, y compris les
  pistes d'une feuille CUE. Sans liste, les feuilles CUE désignent les CD et les ISO à
  côté servent de pistes. Le lot extrait de médias est borné à 256 Mio.

#### Configuration matérielle par liste

Une liste M3U ou M3U8 peut définir le modèle et les deux types de mémoire, y
compris dans un ZIP. Exemple pour un TT030 qui démarre lecteur A vide.

  ```m3u
  #NEOST-MACHINE:tt
  #NEOST-ST-RAM:10m
  #NEOST-TT-RAM:12m
  #BOOTA:0
  Utilitaires.st
  ```

Le modèle prend les valeurs `st`, `megast`, `ste`, `megaste`, `tt` ou
`falcon`. La ST-RAM doit correspondre aux tailles que NeoST gère sur la
machine choisie. Sur TT, `#NEOST-TT-RAM` accepte `0` ou un multiple de 4 Mio
jusqu'à 1024 Mio, selon la grammaire commune au headless et à `neost.cfg`.
Chaque directive s'applique quand son option dans le menu Système est sur
« Automatique ». Les choix explicites du menu ont priorité. Une déclaration
de machine ou de ST-RAM empêche le repli automatique de ce réglage pour ce
contenu. Le cœur affiche une erreur si une directive active est incompatible.
Le banc `playlist_hardware` vérifie le démarrage et le rejeu sous EmuTOS avec
10 Mio de ST-RAM et 12 Mio de TT-RAM, puis avec la priorité du menu à 4 et 8 Mio.
Le même ZIP lancé dans hatariB 1.1 réglé sur ST 1 Mio démarre avec ce réglage
et laisse `ramtop` à zéro.

#### Mémoire de 8 Mio : ST-RAM chez Hatari et hatariB, TT-RAM chez NeoST

Hatari et hatariB proposent 8 Mio de ST-RAM dans leurs options. Le banc
hatariB 1.1 mesure `phystop = $00800000` sous EmuTOS sur ST, STE, TT et
Falcon. Le MMU ST/STE d'origine gère jusqu'à 4 Mio ([B] *Atari 520ST/1040ST Service Manual*, « Theory of
Operation », « Main Memory », Memory Controller, p. PDF 13, sha256 2bb10c3c… ; [B] *STe 520/1040 Field Service Manual*
C302481-001 rév. A, août 1991, section 2, Memory Controller, image `page-07` ; les deux : « programmable for up to
4 Megabytes of memory »). Certaines cartes
d'extension ajoutent de la mémoire, avec leur propre décodage. Sur le TT,
Atari documente une carte de 8 Mio de ST-RAM qui complète les 2 Mio de la
carte mère, soit 10 Mio au total ([B] *TT030 Field Service Manual* C302483-001 rév. B, § 2.2.4, p. PDF 7 et 8,
sha256 242d8889…). La nouvelle option NeoST de 8 Mio concerne
la **TT-RAM** à `$01000000`. [Options Hatari](https://docs.libretro.com/library/hatari/#memory) ·
[Options hatariB](https://docs.libretro.com/library/hatarib/#system) ·
[Manuel de maintenance du STE](https://www.manualslib.com/manual/2170364/Atari-520ste.html) ·
[Documentation du TT](TT_BRINGUP.md)

#### Firmware embarqué

Le firmware embarqué est construit par CMake à partir des images EmuTOS du
dépôt, 192 Kio UK pour ST/Mega ST, 256 Kio UK pour STE/Mega STE (FR jusqu'à la 0.7.8)
et 512 Kio US pour TT/Falcon. Le module lit leur en-tête et les légendes du clavier dans la
ROM en mémoire. Les états identifient la ROM par ses octets, ce qui permet des
reprises entre une installation avec le BIOS embarqué et la même ROM en fichier.

#### Disques durs et cartouches du dossier système

Les options `neost_system_disk_1` et `neost_system_disk_2` proposent les images
et dossiers de `system/neost/harddisks/`. Elles montent jusqu'à deux images ou
une image et un dossier GEMDOS. Un dossier peut exposer plusieurs lettres de
lecteur. Les médias installés accompagnent un démarrage sans contenu, sur
disquette ou sur CD. Un contenu qui définit son propre disque dur ou dossier
GEMDOS a priorité. Par défaut, les images reçoivent leurs écritures dans une
copie privée et les dossiers sont protégés. `neost_system_disk_access` peut
protéger aussi les images ou autoriser les écritures dans le dossier hôte.

`neost_system_cartridge` propose les ROM de `system/neost/cartridges/`. En
contenu autonome et dans une liste, utiliser `.stc` ou `.cart`. Une liste peut
réunir une cartouche et des images de disquette ou de disque dur. Le port
accepte une seule cartouche. La cartouche du contenu est prioritaire sur
celle du dossier système. Le pilote de dossier GEMDOS et les directives
`#AUTO` et `#RES` occupent aussi le port. Le cœur refuse une demande explicite
qui combine ces usages et désactive l'autorun automatique de disquette avec
une cartouche. `cartridge_with_media` vérifie le démarrage et le contrôle
d'identité de la cartouche lors d'une reprise.

#### Coprocesseur du Mega STE et tailles de RAM

`neost_megaste_fpu` peuple le socket MC68881. La ROM du banc
`megaste_coprocessor` lit le registre de réponse à `$FFFA40` sur Mega STE,
puis écrit un témoin dans la RAM. Sur le même EmuTOS 256 Kio FR et avec
le 68881 sélectionné, le module hatariB 1.1 testé prend le vecteur d'erreur
de bus. NeoST prend aussi ce vecteur lorsque le socket est vide.
`ram_sizes` vérifie les tailles de 256, 2 176 et 2 560 Kio côté EmuTOS,
les descripteurs de RAM et la reprise.

#### Images CTR et IPF

Le lecteur CTR accepte les captures seules et dans les archives reconnues.
Le banc libretro vérifie l'échange à chaud et la reprise d'état. Le banc FDC
vérifie les variations de données et de CRC entre tours, `READ TRACK`, un
état pris entre le champ ID et les données, et le calque d'écriture après
remontage. `UZIX280.ctr` fournit cinq tours sur chacune de ses 168 pistes.
Les 1 760 secteurs sont identiques à la conversion `.img` de KryoFlux sur
chacun des cinq tours, soit 8 800 comparaisons de secteurs.
[Capture et image de comparaison](https://hxc2001.com/floppy/forum/viewtopic.php?t=3906)

Le banc IPF vérifie que le CRC d'un secteur faible peut réussir ou échouer
selon l'octet transmis au DMA et que deux `READ TRACK` peuvent différer.
En CTR, la convention CAPSImg des courtes zones faibles ne s'applique que
dans les champs de données au CRC déjà faux et où tous les tours concordent.
Les longues zones sans flux sont conservées.
[Analyse matérielle des protections Atari ST](https://info-coach.fr/atari/documents/_mydoc/Atari-Copy-Protection.pdf#page=37)

Une SCP (SuperCard Pro) suit le même chemin après séparation du flux ([détail](IMPLEMENTED.md#formats-dimage-st-msa-dim-stx-ipf-ctr-scp-stt)).
Le module annonce `.scp`, aussi dans une archive ; les écritures vont au compagnon, jamais dans la capture. Un disque de
39 Mo à trois tours se charge depuis un zip en 2,4 s sur un MacBook Air M1. Garde : cas `scp_floppy`.

### Démarrage automatique (machine, TOS, mémoire, autorun, accélération)

- **La machine automatique.** Un programme qui lit un registre absent du modèle (son DMA
  du STE sur un ST…) sans gestionnaire de bus error à lui redémarre sur la machine qui le
  porte (`mmioNeedsBetterMachine`, déjà utilisé par le bandeau du GUI), deux fois au plus.
  Le blitter mène au **STE a priori** (décision de l'auteur, 2026-11-26 : Vector Rally
  tournait en Mega ST avec une palette de 3 bits), au Mega ST seulement si aucun TOS du
  dossier système ne fait tourner un STE (cas `blitter_ste`, `blitter_megast_fallback`). La faute vient du `Bus` (`lastMissingIoFault`, étage
  « registre absent » de `busFaultNSlow`, ni la protection superviseur ni une écriture
  interdite), avec le PC de l'instruction et le vecteur 2 **en vigueur à cet instant**.
  Deux signatures : le 68000 arrêté (TOS Atari ; sa dernière faute est l'erreur d'adresse
  sur la pile, d'où le registre retenu par le `Bus`), ou une faute prise en RAM avec un
  vecteur en ROM (EmuTOS ne s'arrête pas). Les sondes du TOS (PC en ROM) et celles d'un
  programme qui pose son gestionnaire le temps de sonder passent : le vecteur se lit à l'instant de la faute, pas en fin de trame
  (Wings of Death le rend au TOS dans la même trame ; cas `probe_restored`).
  Le mot « STE » isolé dans le nom démarre aussi en STE (Faster).
- **L'autorun** (`io/FloppyCatalog`) : un seul programme de jeu à la racine (utilitaires
  écartés, le nom de l'image départage), à défaut l'unique programme d'un unique dossier
  → lancé par le démarrage automatique GEMDOS, sans rien écrire sur la disquette. Il part
  du bureau : un boot ou un `\AUTO` qui lance le jeu ne rend jamais la main, celui qui la
  rend (boot de cracker) laisse le bureau lancer le jeu. Au boot, le programme doit être sur
  la disquette de A : « Restart » avec une autre disquette ouvre le bureau, sans alerte
  (cas `autorun_other_disk`). Bubble Ghost, Pirates,
  Stormlords, Simulcra, Rick Dangerous (`RICK_DAN.GER\RICKLOAD.TOS`) démarrent ainsi.
- **Le programme que la disquette nomme** : la ligne `#Z` de `DESKTOP.INF` ou `NEWDESK.INF`, lancée par le bureau d'un TOS ≥ 1.04
  et ignorée par EmuTOS, passe avant les règles de choix (`io/FloppyCatalog`, James Pond II).
  NeoST cherche une ligne telle que `#Z 00 A:\GAME.TOS@` avec deux chiffres et un espace avant le chemin.
  Il accepte les fins de ligne CR, LF et CRLF et arrête le texte au premier octet nul. Si la chaîne FAT
  est coupée ou boucle avant d’avoir fourni la taille annoncée (lecture limitée à 16 Kio), si la ligne
  est mal formée ou si le programme est absent du catalogue, les règles de choix habituelles s’appliquent.
- **Le repli de TOS** : une PREMIÈRE disquette qui devait démarrer seule (boot exécutable
  ou programme dans `\AUTO`) et n'offre rien d'autre à lancer, quand la machine reste au
  bureau GEM (tableau Line-A, stable une seconde, après 10 s, et programme courant du GEMDOS dont le code est en
  ROM : sans ce second signe, un jeu lancé par `\AUTO` passait pour un échec), redémarre avec un autre TOS
  de la même machine (`TosChoice` sur les TOS non essayés), deux fois au plus, TOS
  « Automatic » seulement. Vroom (Lankhor) : bureau sous TOS 1.04 — comme chez Hatari, sa
  relocation est tronquée ([CASE_STUDIES](CASE_STUDIES.md)) —, la course sous TOS 1.02 ou EmuTOS.
  Un contenu qui plante sous EmuTOS dans ses 3000 premières trames (`$380`, ou 68000 arrêté)
  redémarre aussi avec un TOS Atari installé, quel que soit son pays. Cas `tos_fallback_running`, `tos_fallback_crash`.
- **Le TOS automatique est en anglais** (2027-01-01, décision de l'auteur). Un contenu prend le TOS Atari britannique installé (ou
  américain sur TT et Falcon), sinon EmuTOS en anglais ; sans contenu, EmuTOS. Sur 90 titres, EmuTOS seul en laisse
  sept plantés ou figés qui tournent sous TOS 1.04 ou 1.62 : Flying Shark, Lemmings, Nitro, Simulcra, FaSTer, Fuzion CD 84 et Systematic
  Error, dans les versions essayées. Cas `tos_english`.
- **Un TOS choisi** parmi ceux du dossier système (`TosChoice`), Atari PAL d'abord. Il
  compte : Stunt Car Racer tourne sous TOS 1.02 et 1.04 et retombe au bureau sous
  EmuTOS 192 Ko (vérifié au headless, même résultat).
- **La mémoire automatique** (option Mémoire sur *Automatique*, défaut) : 1 Mo (4 Mo sur TT et sur Falcon, cas
  `ram_auto_by_machine` ; [B] Service Guide C303062-001 § 1.0-1.1 : 1, 4 ou 14 Mo),
  et un programme qui écrit au-delà de la RAM depuis une instruction en RAM
  (`Bus::voidWrites`, écritures du TOS écartées) PUIS plante redémarre une fois avec 2 Mo
  (écriture sous `$200000`) ou 4 Mo. Le plantage se lit dans la zone de diagnostic du TOS,
  `proc_lives` (`$380`) = `$12345678` posé par le gestionnaire des bombes ([C] TOS 1.04 et
  EmuTOS, relevé sur New Zealand Story), ou un 68000 arrêté. Un programme qui sonde et vit
  avec la réponse ne plante pas et reste tel quel (cas `ram_auto`, `ram_probe_kept`).
  Un programme dont l'en-tête (texte, données, BSS) ne tient pas dans cette mémoire reçoit 4 Mo
  dès le départ (`ramForProgram`, cas `ram_program_header`).
- **Le démarrage accéléré** couvre les attentes d'un TOS Atari sans disquette : une commande en
  cours sur un lecteur vide (`tosWaitsEmptyDrive`) et, lecteur A vide, tout ce qui précède le premier programme
  (`tosBeforeFirstProgram` : la barre du disque dur de TOS 2.06 et 3.06). Le 68000 doit être dans la ROM et la machine
  muette ; le premier test lit la page de base courante du GEMDOS ([C] en-tête du TOS, +$28). Cas `fast_boot_empty_drive`
  (TOS Atari de l'utilisateur, sauté en CI). À vitesse exacte, ces attentes durent 35 s sous TOS 1.04 et 84 s sous TOS 2.06.
- **La vitesse de l'accélération** (`neost_fast_speed` : 2, 4 ou 8, 8 par défaut) borne les trames émulées par
  trame de l'hôte, au démarrage et au chargement. Un hôte qui ne tient pas huit trames dans la sienne saccade et
  vide son tampon de son : 4 ou 2 lui conviennent. Le coût d'une trame sur Raspberry Pi n'est pas mesuré (TODO « Coût d'une trame sur Raspberry Pi »). Cas `fast_speed`.
- **Le chargement accéléré** : par défaut, jusqu'à huit trames émulées par trame de l'hôte tant
  qu'une commande du contrôleur est en cours sur une disquette (`Fdc::floppyCommandActive`)
  et qu'aucune entrée n'est tenue ; le nombre dépend de l'état émulé et des entrées, donc
  se rejoue. *ChuChu Rocket* (330 Ko) atteint son titre en 1 020 trames de l'hôte au lieu
  de 2 190. Le critère est la commande en cours, pas le **moteur** : lecteur vide, le
  WD1772 ne voit aucune impulsion d'index et ne coupe jamais le moteur ([B] WD177X-00 p. 1-7, sha256 a2b26709… : l'arrêt
  vient après 9 tours d'inactivité, « remains idle for 9 revolutions », et l'organigramme compte le démarrage en
  « 6 index pulses » ; que l'arrêt se compte de même est déduit. Relevé tiers, READ TRACK sans disque ne finit jamais
  sur un STF : [E] ici, pièce absente du dépôt et non rouverte le 2027-01-01, gradé « [A] rapporté » dans
  `src/io/Fdc.cpp`, `spinWaitDelay`, d'après N. Pomarède, atari-forum t=27492 ; cas `fast_floppy_idle`).
  Seules les attentes **muettes** sont raccourcies (`machineSounds`), sans quoi une démo qui charge derrière sa
  musique la jouerait huit fois trop vite, son animation avec : un son
  du YM, du DMA ou du crossbar rend la vitesse exacte, jusqu'à une seconde de silence ; ce compte voyage dans l'état
  (bloc `LRHOST1`, octet jusque-là nul). Cas `fast_floppy_music`.

#### État de réveil vidéo ST

L'option `neost_st_wake` règle la phase de la GLUE et du MMU pour le ST et
le Mega ST. « Automatique » choisit WS3 par défaut ou suit une directive
`#NEOST-WAKESTATE:2` dans une liste M3U. En mode aléatoire, le cœur tire un
état par chargement de contenu et le conserve lors des redémarrages de la
session. Le résumé de démarrage indique la valeur sélectionnée.
Le cadrage adaptatif garde son fonctionnement habituel.

Le chemin libretro est vérifié par la sonde WSDETECT de Troed/SYNC : sur ST sous EmuTOS FR 192 Kio, NeoST
et hatariB 1.1 mesurent respectivement 162, 54, 206 et 204 octets pour WS1, WS2, WS3 et WS4 ; le banc NeoST
relève aussi 180 octets sur STE avec le timing propre à son GST MCU. Ce que la sonde mesure et ce que le banc
juge : [`run_wsdetect.py`](REFERENCE_LADDER.md#les-verdicts-hors-étalons-pixel).
[Test WSDETECT](TEST_SOFTWARE.md) · [Option de Hatari](https://docs.libretro.com/library/hatari/#atari-screen) ·
[Option de hatariB](https://docs.libretro.com/library/hatarib/#advanced)

Les nouveaux états enregistrent le réglage sans changer la taille de l'en-tête.
Les anciens états pris avec le réglage par défaut restent lisibles. Un état avec
un réglage différent est refusé si la session a un état de réveil fixe. En mode
aléatoire, la reprise adopte la valeur sauvegardée. Cas `video_wake_state`.

### États, anticipation et netplay

- **La fin du blob d'état** : `[NSTM][zéros][LRAUD1][LRB2][LRHOST1][LRINPT1][LROSK2][LRPACE1][LRTRAY1]`.
  Le bloc audio conserve l'état des filtres lorsque les coupures et le débit concordent.
  Le bloc conserve les offsets historiques des champs suivants, les états précédents
  redémarrent avec une phase de filtre nulle.
  `LRHOST1` porte ce que l'hôte tenait hors de l'état et qui décide d'une trame : touches
  relues (port 3) ou reçues par rappel (celles que l'hôte ne tient plus à la reprise sont
  relâchées, les autres n'envoient rien ; cas `state_callback_key`), boutons et fractions de souris, pointeur tactile (appui, file d'actions, dernière
  position), compteurs du repli de TOS, relevé de plantage de la mémoire automatique. Un
  état sans l'un de ces blocs se reprend avec ses valeurs à zéro (cas `state_touch_replay`,
  étage `tails` du fuzz).
- **Pas de coroutine** : ligne « `retro_run` » de la
  [table des besoins](#api-libretro-face-à-neost_core--table-des-besoins) ; émulation identique à celle de la
  coroutine. Choix à confirmer : TODO « Module sans coroutine : confirmer le choix ».
- **Deux contraintes de RetroArch** (relevées dans RetroArch 1.22.2, 2026-12-03). Il prend la taille d'un état au
  chargement et ignore les suivants si `retro_serialize_size` grandit : le retour arrière n'enregistre alors rien. La
  borne est donc fixe (cas `state_size_fixed`). `set_initial_image`, offert et refusant, fait afficher « Failed to set
  initial disc index » au démarrage d'un contenu sans disquette : il n'est plus offert ainsi (cas `disk_control_initial`).
- **Les écritures des disquettes protégées dans l'état** (état autonome v2) : une STX/IPF y
  porte son overlay d'écriture au format `.wd1772` (`StxImage::overlayBytes`) ; à la
  reprise, s'il diffère de celui du lecteur, l'image revient à l'origine
  (`StxImage::copyBaseTo`, durées de tour d'une IPF gardées) et l'overlay de l'état est
  rejoué. Si un bloc est tronqué, inconnu ou incompatible avec la disquette, la reprise
  échoue sans remplacer le compagnon par la partie lisible du calque.
  La recopie du compagnon exige que la base et le fichier `.wd1772` soient
  toujours conformes à leur dernière version connue. En cas de conflit, l’overlay repris
  reste en mémoire. Après réactivation des écritures, reprendre le même état retente
  la recopie en attente, même si les secteurs en RAM sont déjà à jour. Le catalogue
  utilisé pour le lancement automatique lit le secteur de démarrage et les fichiers
  depuis la piste active avec ses écritures. Un état v1 laisse l’overlay tel quel. Les
  sauvegardes d'un jeu protégé ne divergent plus entre joueurs ni sous l'anticipation.
- **Les disques durs** `.hd`/`.vhd` en ACSI 0 (copie privée) : EmuTOS monte la partition
  et lance `C:\AUTO`. Leurs écritures vont à un **calque** en mémoire
  (`Acsi::setWriteOverlay`) que l'état autonome porte : un retour arrière ou une trame
  d'anticipation les défait, un invité du netplay les reçoit, et la copie privée ne les
  reçoit qu'à la destruction de la Machine (fin du contenu, redémarrage sur une autre
  machine). L'état (**format v73**, état autonome v4) désigne le disque
  **entier** : le calque de la session, et la *base* qu'il suppose, c'est-à-dire ce qui
  distinguait la copie privée de l'original au montage (`Acsi::setOverlayOrigin`, sessions
  précédentes comprises). **Reprendre un vieil état remet donc aussi le disque dur comme il
  était alors** : ce qui y a été installé ou sauvé depuis disparaît du disque, et de la copie
  privée à la fermeture, comme pour une disquette. Dans une autre session ou chez un autre
  joueur, l'état rend le même disque (cas `hard_disk_old_state`). Coût : la base est un bloc immuable nommé par son empreinte, à la
  fin de l'état, copié droit dans le tampon du frontend, et qu'une reprise sur la même base
  ne lit pas. Sous anticipation à une instance (`GET_SAVESTATE_CONTEXT`), l'état n'en donne
  que le nom ; un tel état est refusé là où la base n'est plus connue (cas
  `hard_disk_runahead`). Mesuré le 2026-12-03 (M1, `-O3`, 20 Mio installés, état de 28 Mo) :
  sauvegarde 0,98 ms et reprise 0,18 ms (anticipation 0,17 et 0,18), contre 0,21 et 0,18 ms
  sans rien d'installé. Une image ouverte sans son original (la copie privée elle-même) ne
  reprend que les états pris sur ce même contenu (cas `hard_disk_standalone`).
  L'empreinte d'en-tête hache alors le nom de l'image, pas son chemin : chaque
  joueur monte sa copie. `retro_serialize_size` réserve 4 Mo au calque (au-delà, l'état ne
  tient plus et le module le dit).
  Cas `hard_disk_state`.
- **La carte mémoire** (`SET_MEMORY_MAPS`, ST-RAM grand-boutiste à 0) republiée après un
  redémarrage sur une autre machine. RetroArch relit une carte republiée (rcheevos et
  triches, [D] `runloop.c` `SET_MEMORY_MAPS` → `rcheevos_refresh_memory`,
  `cheat_manager_initialize_memory` @ v1.22.2 et master du 2026-12-17) ; un frontend qui
  garde le premier pointeur lisait la RAM libérée de la Machine remplacée (ASan,
  heap-use-after-free). La RAM publiée d'une Machine remplacée reste allouée jusqu'à la fin
  du contenu (cas `memory_map_after_restart`, sous `--asan`).
- Le menu des disquettes retrouve le support monté après une reprise. Les nouveaux états
  gardent aussi la position du tiroir et la sélection en attente. Pour un ancien état
  dont le lecteur est vide, le menu reprend tiroir ouvert et sans sélection.
- **Disquettes et disques durs de la seconde instance** de l'anticipation : elle monte les mêmes copies privées que
  la première. Dès son premier état reçu en `RUNAHEAD_SAME_BINARY` sans en avoir produit, elle n'écrit plus rien sur
  l'hôte (`applyLiveOptions`, `g_s.secondary`) : ni ses secteurs écrits en avance dans la disquette, ni son calque de
  disque dur dans la copie à sa destruction. Si elle produit ensuite un état, ou en reçoit un dans un autre contexte,
  elle redevient principale : la disquette entière est rendue à l'hôte (`Fdc::persistDisk`), le calque le sera à la fin.
  Cas `second_instance_media` (copies identiques avec ou sans seconde instance ; instance promue = 600 trames d'une
  instance seule). Défaut ouvert : TODO « Libretro : seconde instance devenue principale ».
- **L'INF virtuel du démarrage automatique GEMDOS** est dans la section GEMDOS de l'état (**format v72**) : une trame
  d'anticipation qui le consomme ne prive pas la trame rejouée du lancement (Bombjack sous TOS 1.04 ; cas
  `autorun_runahead`).
- **Un état se charge pendant qu'une instruction est garée par un blit HOG** : l'instruction est abandonnée une fois
  l'état validé EN ENTIER, la garde `inSlice_` du blitter baissée par l'abandon ; refusé, il la laisse garée et intacte.
- **Redémarrage automatique dans une trame d'anticipation** (STE, 4 Mo) : l'état d'avant le redémarrage, refusé par la
  nouvelle machine, reconstruit l'ancienne et s'y charge (Stardust, New Zealand Story ; cas `restart_runahead`). La ROM
  se compare par son empreinte : le repli de TOS passe d'EmuTOS FR à EmuTOS US, de même version (cas
  `tos_fallback_runahead`). Les compteurs du `Bus` qui décident de ces redémarrages se comptent depuis un repère pris à
  chaque reprise.
- **État pris après un redémarrage automatique** : un invité du netplay qui rejoint après le redémarrage de l'hôte
  reconstruit la machine de l'hôte (ce qui diffère doit être en automatique : machine, TOS ou RAM ; cas
  `netplay_join_after_restart`, `netplay_join_after_tos_fallback`). Un joueur seul aussi : il relance un jeu passé en
  STE et recharge aussitôt son état, ou RetroArch le fait à l'ouverture (cas `state_after_auto_restart`). Si l'état est
  refusé quand même, la partie en cours revient — après contrôle du CRC de l'état, de la taille de RAM et de la ROM,
  sans quoi rien n'est touché.
- `Machine::desktopMousePosition` est une fonction pure de la RAM, sans cache (cas `state_line_a_lookup`).
- Les octets bruts d'un catalogue non FAT n'entrent pas dans le journal du frontend.
- **Les ports du netplay** : port 3 « Keyboard (for netplay) », clavier relu à chaque trame
  et rappels ignorés ; port 4 « Mouse (for netplay) ».
- **Un invité rejoint l'hôte** : un état nomme ses disquettes par leur chemin absolu, celui
  des copies privées de l'hôte. `Fdc::setMediaPathResolver` laisse le module retrouver la
  sienne par son chemin relatif sous le dossier des copies ou des archives.
  Pour un ancien état, un nom unique dans la liste du jeu identifie la disquette.
  Le contenu vient de l'état. `tools/libretro_netplay.py` le prouve en deux processus aux
  dossiers distincts, ceux de l'hôte effacés avant que l'invité ne le rejoigne à la trame
  500 : image et RAM identiques pendant 400 trames (CI).
  Les options qui décident d'une trame (chargement et démarrage accélérés, vitesses de la
  souris, redémarrage après un arrêt du CPU, temporisations du clavier virtuel) ne voyagent
  pas : RetroArch ne transmet pas les options du cœur, et les deux joueurs doivent avoir les
  mêmes. Mesuré le 2026-12-17 (deux copies du module, `diskA.st`, chargement accéléré actif
  chez l'hôte seulement) : la RAM diverge 197 trames après la jonction ; options égales,
  aucune divergence en 600 trames.
- **États identiques entre joueurs** : RetroArch 1.22.2 compare l'empreinte de l'état entier
  (`network/netplay/netplay_frontend.c:3227-3249`). Si la première diffère, il cesse de contrôler ; reçue après la trame, il redemande
  l'état complet à chaque contrôle (`:5990`). Un état hors du conteneur « NETPLAY » et d'une autre taille est refusé (`:6131`). À émulation
  identique, 12 octets différaient : le chemin de la copie privée et son CRC. Ce chemin s'écrit donc « /neost/… » (`util/StatePath.hpp`,
  `Machine::setStatePathBase`) ; la reprise passe par `resolveForeignDisk` et `GemdosHd::stateRebase`. La borne de
  `retro_serialize_size` se fixe à la fin du chargement et réserve l'image du TT, comme celle du VIDEL. Relevé du 2026-12-31 : mêmes octets sur
  400 trames jouées, invité lancé 3 s après l'hôte, horloge de l'ordinateur, sur les six machines. Limites : une disquette montée
  hors du dossier de sauvegardes garde son chemin ; un C: sous Windows garde ses « \ ». Cas `netplay_state_identical`
  et `tt_state_size`.
  **Dans RetroArch 1.22.2** (macOS, 2026-12-31), `tools/retroarch_netplay.py` fait jouer deux instances sur 127.0.0.1, compte
  les contrôles et en fausse un exprès : l'hôte ne renvoie l'état complet (~94 Ko) aucune fois sur 11, et le contrôle faussé est
  bien relevé. Même résultat sur ST, TT et Falcon.
- **Horloge à travers un redémarrage automatique** : la machine reconstruite reprend l'heure de la
  précédente (`Machine::continueClocksOf` : RTC et UltraSatan) au lieu de relire l'ordinateur, sans quoi deux joueurs qui
  redémarrent à la même trame, mais pas au même instant, n'ont plus le même état. Un nouveau contenu part toujours
  de l'heure de l'ordinateur. Cas `netplay_restart_clock`.

#### Taille annoncée par le Falcon (2027-01-01)

`retro_serialize_size` compte une image du VIDEL de 896 × 640 au plus (`Videl::kMaxStatePicture`) et non plus de
2048 × 1024. Au-delà, l'image reste hors de l'état et la trame suivante la redessine. Falcon de 4 Mo au bureau : 14,26 → 8,17 Mo
annoncés, 4,91 Mo utiles. RetroArch 1.22.2 n'emploie de son tampon de retour arrière que ce qui dépasse la taille
d'un état ([D] `state_manager.c:496-513` @ v1.22.2 : `remaining <= maxcompsize` efface le plus ancien) : sur les
20 Mo par défaut, environ 12 Mo servent au lieu de 6.

Le même jour, son et image joués d'un trait, sous une et deux trames d'anticipation et en retour arrière ont été comparés
octet par octet sur 120 trames : 115 contenus ST et STE identiques ; sur Falcon, le filtre du casque et une durée du 68030
manquaient à la reprise (CHANGELOG).

### Lecteur GEMDOS et fichiers de l'hôte

- **Noms accentués sur C:** (2026-12-19). Un programme qui crée « A\x84.DAT » (ä dans le jeu de
  l'Atari) obtient sur l'hôte « Aä.DAT » en UTF-8 (NFC). Un fichier hôte « CAFÉ.TXT », même écrit en forme
  décomposée (macOS), s'ouvre sous « CAF\x90.TXT ». Conversion dans `GemdosHd` (tous les
  frontends), table [B] ATARIST.TXT ; un nom hôte qui n'est pas de l'UTF-8 reste tel quel. Cas
  `gemdos_high_byte_names` et `gemdos_accented_host_name` (CI `libretro-windows` pour Windows ;
  reste du TODO : « Noms accentués sur C: : casse et Windows »).
- **Le journal du lecteur GEMDOS** (C: d'un programme ou d'un dossier). Le lecteur écrit dans des fichiers de l'hôte,
  hors de l'état : sans journal, une reprise les laisserait tels que les trames défaites les ont écrits, et la trame
  rejouée écrirait une seconde fois. Le module active le **journal**
  de `GemdosHd` (`setHostJournal`) : entre deux états, l'état d'avant de chaque chemin touché
  (contenu jusqu'à 4 Mio, droits, date, attributs) et les renommages. Chaque état produit
  est associé à son point du journal par son identité (CRC inscrits,
  `Machine::stateWithMediaIdentity`) ; le reprendre rend d'abord aux fichiers leur état
  d'alors, puis charge l'état — refusé, les fichiers reviennent au présent. Vaut pour
  l'anticipation, le retour arrière, le retour en arrière du netplay et les emplacements
  d'états de la session ; un état d'une autre session ou d'un autre joueur laisse les
  fichiers tels quels. Borné (64 Mio, 65 536 points). Une reprise défait tout
  ou rien : avant de toucher un fichier, elle vérifie que chaque chemin à défaire pourra
  être retenu ; un fichier de plus de 4 Mio (ou un lien) dans l'intervalle, ou au présent,
  et elle ne défait rien (avertissement « host files could not be taken back » au
  journal), l'état se charge sur les fichiers tels qu'ils sont. Les fichiers sont rendus en
  place (même inode : les descripteurs de la session restent valides si l'état est
  refusé) ; une restitution interrompue par l'arrêt du processus laisse un fichier mêlé.
  Cas `gemdos_rollback_all_or_nothing` et `gemdos_runahead_writes` (ajout, relecture,
  Dcreate/Frename/Fattrib/Fdelete/Ddelete sous anticipation).
- **Seconde instance de l'anticipation sur C:** (états reçus en `RUNAHEAD_SAME_BINARY`, jamais produits par elle) : ses
  écritures sur le même dossier C: sont défaites à la fin de chacune de ses trames, sinon l'instance principale les
  lirait. Cas `gemdos_second_instance` (deux copies du module dans un processus). Ses disquettes et ses disques durs :
  « États, anticipation et netplay ».
- **Reprise demandée par le joueur** : RetroArch ne distingue pas un
  emplacement d'état du retour arrière, tous deux en contexte `NORMAL` ([D] RetroArch
  `tasks/task_save.c`, `content_deserialize_state` → `core_unserialize`, sans
  `REQUEST_SPECIAL_SAVESTATE` @ master du 2026-12-17). Défaire sans recours la sauvegarde
  qu'un jeu vient d'écrire n'est juste que pour l'anticipation et le netplay, qui rejouent
  aussitôt. En `NORMAL`, en contexte inconnu ou sans `GET_SAVESTATE_CONTEXT`, la reprise
  défait donc toujours (même conduite que la disquette et le disque dur, dont l'état porte le
  contenu), mais copie d'abord chaque fichier qu'elle efface et que le programme avait
  écrit dans `saves/neost/undone/<dossier monté>/<AAAAMMJJ-HHMMSS>/<chemin>`, hors de C: ;
  un message le dit. `<chemin>` est relatif au dossier monté pris sous sa forme physique,
  liens résolus (monté par `/var` → `/private/var` sous macOS ou `/sdcard` sous Android,
  la forme lexicale donnait `../..` et confondait `A\LOG` et `B\LOG` ; cas
  `gemdos_keep_nested`) ; un chemin hors du montage, et la reprise ne défait rien. Seul le contenu venu du programme est copié, et les reprises à moins de
  deux secondes l'une de l'autre forment un **épisode**, un seul dossier où la première copie
  d'un chemin reste : un retour arrière tenu une minute (une reprise et une trame rejouée par
  trame de l'hôte, comme RetroArch) ne garde que le présent, une fois, et non les versions que
  les trames rejouées récrivent. Bornes : 32 épisodes et 256 Mio pour les
  anciens d'un même dossier monté, effacés du plus ancien ; 256 Mio par épisode, au-delà la
  reprise ne défait plus rien. Limite : deux reprises voulues à moins de deux secondes
  partagent un épisode, la seconde ne copie pas un chemin déjà copié. Si la copie échoue,
  rien n'est défait ; sans dossier de sauvegardes, rien n'est défait non plus. Avec *Original folder*, la reprise touche le
  dossier du joueur, la copie va dans les sauvegardes. Limite : un fichier de C: modifié sur
  l'hôte entre l'état et sa reprise n'est pas copié. Disquette et disque dur, eux, reviennent
  sans copie, l'état portant le disque entier (cf. « Les disques durs »). Cas `gemdos_manual_load_keeps`.
- **États d'un C: monté ailleurs** : l'état inscrit la racine absolue de
  chaque lecteur GEMDOS. Chaque joueur monte la copie privée sous son dossier de sauvegardes,
  et le module 0.7.8 montait le dossier du joueur lui-même. Au chargement seulement, une racine qui ne diffère que par son emplacement
  est rebasée sur le montage courant, avec tous les chemins qui suivent
  (`GemdosHd::serialize`, `stateRebase`). Le nom comparé est celui du dossier monté : son
  dernier composant, les deux derniers sur un montage partitionné (`JEU/C`), séparateurs
  `/` et `\` (un état pris sous Windows). Deux jeux partitionnés différents ne se
  confondent donc pas. Si les deux copies privées de C: ont des empreintes différentes
  (autre version du dossier, joueur qui a d'autres fichiers), l'état se reprend et un
  message le dit une fois (netplay : « this C: folder differs from the host's; the game may
  desync »). Limite : même empreinte de copie, mais des sauvegardes différentes écrites
  depuis : rien ne le signale. Relevé le 2026-12-17 : 12 états d'un module bâti depuis le tag
  0.7.8 (ST, STE, TT, Falcon × disquette, disque dur, dossier GEMDOS) se reprennent et
  donnent la même RAM 120 trames plus loin (ST et STE : TOS `etos192fr`/`etos256fr` choisi,
  cf. EmuTOS britannique). Limite : les fichiers de C: sont hors de l'état ; deux joueurs
  dont les C: diffèrent (l'hôte a déjà joué et sauvé) divergent dès que le programme les
  lit. Cas `gemdos_state_other_player`.
- **Dates d'une archive montée en C:** : chaque fichier extrait prend la date de l'archive
  (`neost::archive::UnpackedDates`), un dossier sans date celle de son contenu le plus récent : la date du
  jour passerait par Fsfirst dans la RAM de l'Atari, différente chez chaque joueur (constat : `TK505.ZIP`,
  un octet à la trame 279). Un `.7z` date en temps universel, lu tel quel pour ne pas dépendre du fuseau.
  Limite : une archive déjà extraite par un module antérieur garde ses dates. Cas `zip_program_dates`.

### Entrées et clavier virtuel

**Vrai processeur du clavier** (2026-12-19). Option `neost_ikbd` (catégorie Input) :
*Simulated* (défaut) ou *Real (needs ikbd.rom)*. La ROM du HD6301 est celle du joueur, dans
`system/neost/ikbd.rom` (ou `IKBD.ROM`), reconnue par `Ikbd::isMcuRom` ; absente ou refusée,
un message le dit et le clavier simulé reste. La ROM est relue à chaque contenu et, tant qu'elle manque, à
chaque demande (`readIkbdRom`) : un fichier posé pendant la session sert sans recharger le contenu. L'option change à chaud (le clavier redémarre).
L'état du 6301 fait partie de l'état sauvegardé (278 octets de plus, mesuré) sans changer la
borne de `retro_serialize_size`. Un état de l'autre clavier se reprend en passant la machine
dans son mode (`convertKeyboardForState`) : le cœur, lui, refuse un état pris avec l'autre clavier
(« keyboard processor: same ROM setting required », message rendu par `Machine::lastStateError`), et le module le
reprend en changeant de mode. Le mode de l'état reste jusqu'au prochain changement de l'option, si bien qu'un retour
arrière qui traverse le changement le défait. Retour arrière, anticipation et netplay restent
cohérents ; sans ROM, l'état du vrai processeur est refusé, la session intacte. Clavier
virtuel, souris, toucher et manettes passent par la ROM. Cas `ikbd_rom_missing`,
`ikbd_real_keyboard`, `ikbd_real_joystick`, `ikbd_real_mouse`, `ikbd_state_modes`,
`ikbd_netplay` de `tools/run_libretro.py`, sautés sans ROM locale (`roms/ikbd.rom` ou la variable
`LIBRETRO_BENCH_IKBD_ROM`). `package_libretro.sh` refuse un paquet qui contiendrait la ROM. [LLE ou HLE](LLE_HLE.md#ce-qui-se-bascule)

- **Touche tenue par plusieurs entrées** : le clavier physique (par rappel ou relu),
  les touches liées aux manettes et le clavier virtuel partagent les mêmes
  scancodes. Une touche Atari reçoit un seul appui et reste tenue jusqu'au dernier
  relâchement. En reprise d'état, une touche encore tenue par une source restaurée
  reste active si la touche physique a été relâchée. Cas `keyboard_shared_*` et
  `osk_shared_key`.
- **Le toucher** : option « Touch moves the GEM pointer » (active sur Android) —
  `RETRO_DEVICE_POINTER` → `Machine::desktopMouseMove`, actions en file pour qu'un tap plus
  court que le trajet du curseur garde son clic. Un double tap ouvre le lecteur A.
  La conversion suit l'état émulé seul (`pointerRect`, 2026-12-31), jamais le cadre montré : une
  trame cachée ne met pas ce dernier à jour (cas `state_touch_framing`).
- **Le clavier virtuel et l'aide** (`src/libretro/Osk.cpp`) : le clavier du ST (F1-F10,
  bloc principal, Help/Undo et curseur, pavé à parenthèses) est dessiné dans une **copie**
  de la trame. Le tampon du Shifter, le cadrage et la géométrie annoncée n'en savent rien ;
  fermé, la trame part sans copie. Les légendes viennent des tables Keytbl de la ROM du TOS
  chargé (US, UK, DE, FR, ES vérifiés), ou d'une ROM choisie pour les légendes
  avec `neost_osk_layout`. Ce choix conserve les scancodes physiques et ne modifie
  pas la table clavier de l'invité. Le clavier utilise une police 3×5 intégrée à l'échelle entière de
  la trame. L3 bref ouvre le clavier, L3 tenu l'aide, deux doigts le clavier. Manette : croix
  répétée (délai, intervalle et désactivation réglables), A/B tapent, Y Espace, X Return, L Shift
  collant, R haut ou bas ; le toucher et la souris tapent aussi. Clavier ouvert, la manette
  du joueur 1 ne va plus au joystick. L'aide donne les commandes en vigueur, la machine, le
  TOS et les supports ; l'option « Pause while help is shown » suspend l'émulation.
  La durée minimale d'une frappe à la manette est réglable, y compris en frappe unique.
  **L'état qui décide d'une touche est sérialisé** (bloc `LROSK2`, 32 octets, lecture de `LROSK1`) :
  l'anticipation à une ou deux instances, le retour arrière et le netplay tapent les mêmes
  touches à la même trame. Seuls le dessin, le toucher et la souris restent locaux. La
  géométrie du clavier est de grade E (dessinée de mémoire). Cas `osk_*`.
- **Clavier à frappe unique** : il ouvre le clavier en pause et tient la touche choisie pendant une trame émulée. Le
  relâchement est rejoué après une éventuelle reprise d'état.
- **Médias à la manette** : page Disc Control de l'aide, émulation en pause (L3 tenu puis X ; Y choisit A ou B, A ouvre
  ou ferme le tiroir ; tiroir ouvert, Haut/Bas choisit une image ou l'entrée *Empty tray* ; X retourne à l'aide, B
  reprend la partie). Les noms des listes M3U sont affichés, et le lecteur B masque les CD-ROM. La page, le lecteur
  sélectionné et l'état des tiroirs se retrouvent à la reprise d'un état. Usage : [guide](../packaging/libretro/README.md#drives-ab-and-disc-control).
  Cas `osk_media_menu` et `cdrom_disc_control`.
- **Le mappage des manettes** (`src/libretro/InputMap.cpp`) : vingt-quatre options
  « Player 1/2 : bouton », à *Automatic* par défaut. Priorité : option réglée à la main,
  puis profil du jeu, puis défaut du périphérique (la liaison d'avant). Valeurs : tir, tir
  automatique (cadence réglable, comptée en trames émulées), haut, touches du ST, boutons
  de souris, clavier virtuel, aide, disquette suivante ou précédente, échange des ports,
  redémarrages à chaud et à froid, avance rapide tenue (`SET_FASTFORWARDING_OVERRIDE`).
  Les deux redémarrages réagissent à l'appui. Sur un appui simultané, le démarrage
  à froid a priorité. Options « Joystick ports »,
  « Autofire rate », « Left stick moves the joystick », « Analog dead zone », « Stick mouse
  acceleration », « Game input profiles ». L'état d'entrée (échange des ports, boutons de
  la trame précédente, compteurs du tir automatique) voyage dans le bloc `LRINPT1`
  (48 octets). Cas `input_*`.
- **Directions des manettes** : la croix, le stick gauche et le stick droit
  se règlent séparément pour les quatre RetroPads. Chaque commande peut piloter
  le joystick, la souris, les flèches, les positions physiques WASD ou le pavé
  numérique. Le mode « Automatique » reprend le profil du jeu puis les commandes
  habituelles. Par exemple, `p1.dpad = cursor` et `p1.left_stick = joystick`
  permettent de garder deux commandes distinctes dans un fichier de profil.
  Les positions WASD donnent ZQSD sous un TOS AZERTY. Les touches directionnelles
  passent par l'IKBD et partagent leurs appuis avec les boutons et le clavier
  virtuel. L'état conserve les directions clavier tenues dans les anciens octets
  de remplissage de `LRINPT1`. Pour les joueurs 3 et 4, sélectionner la manette
  de l'adaptateur parallèle dans Commandes, ou la déclarer dans le profil.
  Les ports clavier et souris netplay gardent leur fonction quand ces périphériques
  sont sélectionnés. Cas `input_direction_routes`.
- **Souris relative** : les sensibilités de la souris physique et de la manette se règlent
  séparément de 25 à 400 %. Par défaut, elles suivent toutes deux l'ancienne option
  « Vitesse de la souris ». La zone morte du stick souris peut suivre celle du joystick
  ou disposer d'un réglage indépendant. La réponse radiale préserve l'angle du stick et
  plafonne la vitesse à la même valeur sur un axe et en diagonale. Le réglage par axe
  reste le défaut. Les boutons « Souris de précision » (×0,5) et « Souris rapide » (×2)
  agissent tant qu'ils sont tenus sur la seule manette qui les porte. Tenir les deux
  rétablit sa vitesse normale. Le toucher absolu conserve sa propre gestion.
  Cas `mouse_source_tuning`.
- **Les périphériques par port** (`SET_CONTROLLER_INFO`) : joystick, souris Atari, manette
  améliorée du STE (Jagpad), palettes du STE, joysticks de l'adaptateur parallèle pour les
  joueurs 3 et 4. ⚠ Jagpad, palettes et adaptateur compilent et se règlent, mais **aucun
  programme témoin ne les exerce** (TODO « Jagpad, palettes et adaptateur parallèle : témoins »). Les boutons et les directions du Jagpad et le câblage de
  l'adaptateur sont sourcés par une mesure tierce ([A] tiers : JOYTEST, S. Perez, `docs/fr/NOTES.md` (sha256 e1970cf9…), rouvert le 2027-01-01 ;
  STE réel pour le Jagpad, machine non nommée pour l'adaptateur) ; le pavé
  numérique et la mise en parallèle des rangées
  sélectionnées ensemble viennent de la FAQ des ports étendus de 1996 ([F] : document tiers rouvert le 2027-01-01, sans mesure, « The Atari Enhanced Joystick Ports FAQ » v0.90, 24 septembre 1996 ;
  un vrai STE avec deux rangées sélectionnées le trancherait), où NeoST s'écarte
  d'Hatari ([§ 15](HATARI_DIVERGENCES.md#15-es--imprimante-joypads-joysticks--machinecpp-stepadshpp-joystickinputhpp--psgc-printerc)).
- **Les profils par jeu** : `data/libretro/input_profiles.txt`, compilé dans le module ; un
  fichier du même format dans `system/neost/input_profiles.txt` est lu avant lui.
  Reconnaissance par CRC-32 exact, puis par le plus long motif contenu dans le nom. Les
  descripteurs d'entrées nomment alors les boutons par leur fonction dans le jeu. Deux
  profils livrés (Gauntlet II, R0X Zero), sourcés par la documentation d'Hatari (grade D),
  non essayés sur les jeux (même item du TODO).
- **MIDI** (options Médias). La sortie hôte, activée par défaut, se coupe à chaud ; elle envoie les octets
  horodatés au cycle de l'ACIA pendant les trames entendues. L'entrée, désactivée par défaut, lit le périphérique
  choisi dans RetroArch à 31 250 bauds : jeu en direct seulement, hors anticipation, retour arrière et netplay. Le mode
  **Bouclage interne** relie les prises MIDI OUT et MIDI IN de l'Atari et isole les deux prises du frontend ; il
  fonctionne aussi sur un frontend sans MIDI et se rejoue à la reprise d'un état avec le même câblage. Un changement
  de mode MIDI IN demande de recharger le contenu. Usage : [guide](../packaging/libretro/README.md#media).
  Cas `midi_out`, `midi_hidden`, `midi_in`, `midi_loopback`.

### Options du joueur

- **Les formats de sortie libretro** préfèrent XRGB8888 sans copie. Le cœur convertit en
  RGB565 si le frontend le demande et utilise 0RGB1555 quand il ne négocie aucun des deux.
  Le son peut passer par le rappel par blocs ou par celui d'une paire stéréo.
- **Les options en français** (`SET_CORE_OPTIONS_V2_INTL`) quand RetroArch l'est.
- **Les options du joueur** (`src/libretro/PlayerOptions.cpp`) : *Aspect ratio* (Monitor :
  1,40 en couleur, comme le SC1224, et 1,60 en mono, comme le SM124 ([B] Atari, « Atari Monitor Summary Specifications », 14 mai 1986, p. PDF 2, sha256 b543f7c7… : image
  active de 210 × 150 mm et de 210 × 131 mm ; `core/Framing.hpp`). Téléviseur automatique, PAL ou
  NTSC, environ 1,47 en PAL et 1,23 en NTSC sur l'image couleur de 320 × 200 du ST.
  Les préréglages PAL et NTSC s'appliquent à l'affichage seul). *Largeur CRT* ajuste
  à chaud la largeur du moniteur ou du téléviseur de 80 à 120 % par pas de 5 %.
  Le cadrage (adaptatif par défaut), les dimensions du tampon et la cadence gardent
  leur propre réglage. Voir `src/libretro/Aspect.cpp`. *On-screen messages*, volumes du YM2149 et du son DMA,
  séparation stéréo, *Video standard* (Auto, PAL, NTSC : quartz et bit PAL de l'en-tête du
  TOS, au redémarrage, ST/STE/Mega seulement ; un état ne se recharge que sous sa norme),
  *Fast boot* (jusqu'à huit trames par trame de l'hôte tant que `_nflops` est nul et le PC
  en ROM), *Drive B* (vide, deuxième disquette de la liste, débranché), *Write-protect
  floppies* (`Fdc::setForceWriteProtect`, à chaud), *Disk writes* (gardées ou jetées ; à
  chaud pour les disquettes A et B, la disquette entière recopiée quand les écritures sont de
  nouveau gardées — cas `floppy_writes_toggle`). Si une autre session a modifié la copie
  privée ST, MSA ou DIM, le cœur conserve les écritures en mémoire et journalise le
  conflit. Le secteur suivant ne doit pas écraser cette copie (`floppy_writes_conflict`).
  Fermer le jeu sans rétablir le fichier et réussir une nouvelle écriture perd les
  modifications restées en mémoire.
  Témoins des lecteurs A et B par `GET_LED_INTERFACE` ([F] pour le témoin qui suit la
  sélection du lecteur, comme dans `src/libretro/neost_libretro.cpp`, `updateDriveLeds` : à trancher sur un ST, avec une disquette puis
  à vide, en comparant la diode aux lignes MOTOR et SELECT). Messages en français si RetroArch l'est. Cas `video_standard`,
  `aspect_tv`, `drive_b`, `floppy_write_options`, `fast_boot`, `drive_leds`,
  `french_messages`, `osd_errors_only`.
- **Les bruits du lecteur** dans le flux de la trame (`audio/DriveSoundMix`, cœur, sans
  bibliothèque) : échantillons Epson de `roms/drivesound` posés dans
  `system/neost/drivesound`. Le ronron suit l'état du moteur à chaque trame entendue (juste
  après une reprise d'état), les pas sont des événements du FDC joués seulement pour une
  trame entendue (une fois sous anticipation). Lecteur vide : silence, choix d'agrément.
  Pendant un chargement ou un démarrage accéléré (`DriveSoundMix::hurry`), un tic d'index et un bruit de tête au plus par
  tour **entendu** : ceux de huit trames sonnaient dans une seule. Cas `drive_sound_fast_floppy`.
  Jeux d'échantillons et réglage `drivesound_set=` : [IMPLEMENTED § Frontend & outillage](IMPLEMENTED.md#frontend--outillage).
- **Disquette suivante en B**. Dans **Médias**, l'option facultative
  **Insérer la disquette suivante en B** cherche le successeur de la
  disquette montée dans A parmi les images de Disc Control. Elle comprend
  `jeu_a` vers `jeu_b` et `Disk 1` vers `Disk 2`, même si les entrées M3U sont
  dans un autre ordre. Le choix exige un seul candidat, un lecteur B libre
  et aucune sélection en attente. Au démarrage, `#BOOTB` et le choix
  **Deuxième disquette de la liste** ont priorité. Cas `auto_insert_b`.
- **Témoins de disquette** (option Vidéo : *Activité seule* ou *État des lecteurs*, désactivée par défaut). Les deux
  modes marquent A et B en haut à droite : `M` indique le moteur, `R` une commande de lecture et `W` une commande
  d'écriture. Le mode État des lecteurs affiche aussi `+` avec une disquette, `-` pour un tiroir vide et `X` pour un
  lecteur débranché. L'incrustation s'applique après le cadrage et reste visible sur les frontends sans
  `GET_LED_INTERFACE`. Cas `drive_overlay`.
- **Compteurs de performance** (option Vidéo : *Dans l'aide* ou *Incrustation et aide* ; depuis l'aide, Y ouvre le
  relevé en pause). Moyenne et maximum des 120 derniers appels actifs à `retro_run` de chaque type (avec image ou
  masqués), durée du dernier reset, de la dernière sauvegarde et de la dernière restauration d'état. Les durées sont
  mesurées sur l'hôte en microsecondes. Les appels actifs incluent le coût de la présentation et peuvent émuler
  plusieurs trames lors d'un chargement accéléré. L'incrustation affiche la moyenne des appels avec image. Les mesures
  sont locales à la session, hors états sauvegardés. Cas `performance_counters`.
- **Les triches** (`src/libretro/Cheats.cpp`, `cheats = "true"`) : `AAAAAA:VV`, `:VVVV`,
  `:VVVVVVVV` (gros-boutiste), condition `?CC`, plusieurs codes séparés par `+ ; ,` ou un
  saut de ligne. Écrites dans la ST-RAM ou la TT-RAM avant chaque trame émulée, trames
  cachées comprises, hors de l'état : une reprise rend la RAM de l'état, la trame suivante
  réécrit les triches. Rien pendant la pause de l'aide (machine figée). Oubliées au
  déchargement du contenu. Cas `cheats`, `cheats_unload`.
- **Récupération après arrêt du processeur** : dans les options Système,
  `neost_halt_reset_delay` règle un redémarrage à froid après un arrêt fatal du
  processeur, par exemple une double faute de bus. Désactivé par défaut. Le délai
  est de 1 à 60 secondes émulées. L'instruction `STOP` laisse le processeur en attente
  d'interruption et ne déclenche pas la récupération. Le mode « Une fois » évite
  une boucle si le contenu reproduit la faute. Le mode « À chaque arrêt » retente
  le démarrage. Le message indique le compteur programme observé à l'arrêt.
  Le bloc d'état `LRHALT1` conserve le délai écoulé et l'essai déjà consommé.
  Cas `halt_recovery` et `reset_modes`.

#### Cible de Disc Control

L'option `neost_disk_control_drive` choisit A ou B pendant la session. L'action
assignable `swap_disk_drives` change la cible de Disc Control et des boutons
disque précédent/suivant. Le bloc `LRB2` garde la sélection en attente de B et
la cible choisie à la manette. Les états `LRB1` gardent leur sélection de B.
Les anciens états retrouvent le disque B à partir du FDC.

#### Têtes des lecteurs A et B

`neost_drive_a_heads` et `neost_drive_b_heads` choisissent un lecteur simple ou
double face au chargement du contenu. La tête absente ne livre pas de champ ID
au WD1772 sur la face 1 ([E] ici, pièce absente du dépôt et non rouverte le 2027-01-01 : lecteur simple face, gradé [B] dans
`src/io/Fdc.hpp` d'après l'Atari SF354 Owner's Manual, « Connecting the Drive » ; [F] l'absence de champ ID est une déduction, à trancher par un READ ADDRESS en face 1 sur un vrai
SF354). Le banc `floppy_drive_heads` lit la face 0 sur A, puis
obtient une erreur de secteur en lecture et en écriture de la face 1. Le lecteur
B double face lit la face 1 dans la même configuration.
[Atari SF354 Owner's Manual](https://info-coach.fr/atari/hardware/_fd-hard/SF354-Manual.pdf#page=4)

Sur hatariB 1.1, une sonde au démarrage sous EmuTOS FR rend `-8` sur la
face 1 de A et B quand le réglage commun est simple face. En double face,
les deux lectures réussissent. Dans NeoST, la combinaison A simple face et
B double face peut être choisie pour la même partie. Une sonde de démarrage
équivalente, qui indique le résultat par la couleur du fond, confirme cette
combinaison dans le module Hatari historique du 6 décembre 2026.

#### Protection par lecteur et par disquette

`neost_write_protect_a` et `neost_write_protect_b` protègent chaque lecteur à
chaud. Dans la liste M3U principale, `#NEOST-READONLY` juste avant une disquette
protège cette entrée, quel que soit le lecteur qui la reçoit. Un réglage du
lecteur peut ajouter une protection, et la languette du support reste active.
`floppy_selective_protection` vérifie le refus XBIOS, l'écriture sur une autre
disquette et le retour à l'entrée protégée après une reprise d'état.

#### Lecteur A débranché

`neost_drive_a` laisse A branché, le débranche, ou suit la liste chargée
au rechargement. Une liste M3U peut déclarer `#NEOST-DRIVE-A:off` ou
`#NEOST-DRIVE-A:on`. Le réglage explicite du menu est prioritaire.
Si seul B est branché, il reçoit la disquette initialement sélectionnée
par le contenu. `#BOOTB` choisit une autre disquette ou laisse B vide avec
`#BOOTB:0`. La disquette est disponible sur B pour le système invité,
qui décide de ses propres règles d'amorçage. Disc Control passe à B si A
est absent et qu'aucun CD-ROM ne figure dans la liste. Le CD-ROM conserve
son tiroir logique même quand les deux lecteurs de disquettes sont
débranchés.

Le banc `floppy_drive_a_disconnect` lit un secteur sur B depuis un programme
invité, change la disquette à la manette et rejoue la sélection après
reprise d'un état. Il vérifie aussi le refus d'une reprise sous un autre
câblage de A et le changement de CD-ROM avec les deux lecteurs retirés.
Avec la même M3U portant `#NEOST-DRIVE-A:off`, EmuTOS 192 Kio FR enregistre
un lecteur dans `_nflops` sous NeoST et deux sous hatariB 1.1 réglé avec B
branché.
[Options de Hatari](https://docs.libretro.com/library/hatari/#floppy-disks) ·
[Options de hatariB](https://docs.libretro.com/library/hatarib/#advanced)

#### Disquette de sauvegarde

L'option `neost_save_floppy` ajoute une disquette de sauvegarde en fin de liste
au rechargement d'un jeu sur disquette. Le cœur conserve la sélection initiale
des deux lecteurs. La FAT12 est créée sous `saves/neost/savefloppies/` dans un
dossier identifié par le contenu chargé. Pour une liste M3U externe, l'empreinte
inclut aussi sa première disquette. Les options de protection et d'écriture
s'appliquent comme pour les copies privées des disquettes de jeu. Le banc
`personal_save_floppy` exécute une écriture XBIOS, vérifie la reprise du tiroir
et relance le contenu pour vérifier la persistance.

#### Filtres et débit audio

Le débit de sortie se choisit au chargement du contenu, avec 48 kHz par défaut.
Le mixeur, le compte d'échantillons et les bruits du lecteur utilisent le débit
annoncé au frontend. Les options de clavier et souris hôte s'appliquent à chaud.
Les ports clavier et souris réservés au netplay restent indépendants. Cas
`audio_sample_rate` et `host_input`.

Les options audio de sortie règlent le passe-bas (3, 6 ou 10 kHz) et le passe-haut
(20, 60 ou 120 Hz) séparément, à chaud. La coupure du passe-bas est limitée selon
le débit audio sélectionné. Les filtres traitent le mix émulé avant
l'ajout des bruits synthétisés du lecteur. Leur état évolue même quand le frontend
supprime l'envoi du son. `audio_output_filter` compare le PCM après une reprise et
des trames muettes avec le PCM obtenu en lecture continue. `osk_timing` vérifie la
durée de frappe et le déplacement répété, `aspect_tv` vérifie les six modes d'aspect,
le réglage de largeur et l'indépendance entre géométrie TV et cadence.

#### Succès rcheevos

Un programme 68000 écrit un témoin dans la RAM publiée par NeoST. Le moteur
rcheevos `5a109c7`, lancé avec l'identifiant Atari ST, émet `ACHIEVEMENT_TRIGGERED` à la
trame 239. Le [catalogue Atari ST](https://retroachievements.org/system/36-atari-st/games)
n'affichait aucun ensemble de succès publié le 2026-12-07.

### Bancs et campagnes

- **Robustesse** : `tools/run_libretro.py --asan` joue le banc sous ASan+UBSan, sans erreur le 2026-12-03 (les
  fichiers C du SDK LZMA sont bâtis sans le contrôle
  d'alignement : accès non alignés voulus par l'amont). Passe ASan et UBSan complète du banc refaite le 2026-12-31 :
  192 cas et 33 tirs du fuzz, aucune erreur. `tools/libretro_fuzz.py` (graine
  fixe, dix étages : charges et décharges répétées, options changées à chaud, états
  tronqués ou corrompus, triches malformées, profils abîmés, clavier ouvert pendant un
  chargement ou une reprise) ne trouve aucun plantage sur trois graines.
- **Anticipation et netplay sur la collection** (`tools/libretro_sync_campaign.py`, médias
  privés, local) : 98 images sur 98 (60 ST, 23 STX, démos ; aucune IPF), chargement et
  démarrage accélérés actifs, chacune jouée simplement, sous anticipation simulée de deux
  trames avec retours arrière, et par un invité qui rejoint à la trame 700 depuis un autre
  processus. Clavier virtuel ouvert à la jonction : 23 STX sur 23.
- **RetroArch 1.22.2 (macOS arm64, Vulkan), piloté sans main le 2026-12-03** (config et dossiers
  jetables, commandes par l'entrée standard, EmuTOS) : chargement, image, son CoreAudio,
  options, sauvegarde et reprise, état automatique à la fermeture et à l'ouverture avec un
  disque dur, Disc Control, fichier de triches, anticipation à une et à deux instances, trames
  préemptives, préréglage `neost-rf` en slang (glcore, Vulkan).

  Le pilote « gl » de macOS s'arrête à GLSL 1.20 et refusait les `.glslp` (`#version 130`) : il
  retombait sur son shader de base (revu le 2026-12-05, RetroArch 1.22.2). Les passes n'ont
  plus de ligne `#version` : RetroArch n'en pose aucune en contexte ancien (GLSL 1.10), celle
  du contexte en profil core ; effet à l'écran pas encore revu (TODO « Le module dans un vrai RetroArch : Pi,
  Android, Windows, Linux »). Contrepartie : sous GLES, même
  GLES 3, les passes compilent désormais en ES 1.00 (sans `#version`, `gl_glsl_compile_shader`
  ne pose rien ; avec `#version 130`, il posait `300 es`) ; `fwidth` y dépend alors de
  `GL_OES_standard_derivatives`, sans quoi l'anticrénelage des bords, des lignes et du masque
  tombe. Sous macOS, `glcore`, Vulkan ou Metal lisent le slang.
- **Commandes réseau de RetroArch** (RetroArch 1.22.2, macOS, M1, Vulkan, configuration isolée, port 55355 ; essais
  du 2026-12-17) : sauvegarde et reprise d'état (`_frclock` à `$466` revenu à la valeur sauvée), retour arrière
  (−98 trames en 2 s), changement de disquette par Disc Control, pause, arrêt puis rechargement avec reprise d'un état
  de la session précédente, anticipation de deux trames en seconde instance. `QUIT`
  doit être envoyé deux fois (`quit_press_twice`) ; une instance restée vivante garde le port et la suivante n'a plus
  d'interface de commande.
- **Campagne de compatibilité** (`tools/libretro_corpus.py`, médias privés, local) : 81
  images de `disks/st` et `disks/stx`, 3 000 trames chacune avec Espace et un tir, écran final
  classé et planche contact. Résultats en vigueur :
  - sous TOS Atari, le 2026-12-03 : 53 jeux, 13 autres, 8 bureaux, 7 noirs sur 81. Chaque écran hors jeu a été
    relu : trainers en attente d'une touche, disquettes de données, Epic qui demande son
    disque 2 ; Great Giana Sisters, Shadow Warrior et Stardust (disque 1) donnent la même
    image que Hatari. Aucun défaut de compatibilité confirmé ;
  - sous EmuTOS (relevé du comparatif, périmètre du 2026-12-07) : 49 écrans classés jeu ou titre, 10 bureaux GEM,
    5 écrans noirs et 17 autres écrans après 3 000 trames. Le classement porte sur l'écran final.

  Les écrans « autre » sont souvent des jeux (menu de Pirates, titre de Bolo, trainers). Un vrai TOS
  gagne Flood, James Pond II, Lemmings, Nitro, Pang et Stunt Car Racer ; Vroom (original)
  passe par le repli de TOS. Great Giana Sisters finit au bureau partout, comme chez Hatari.
  Une passe sous TOS 1.02 (`--tos tos102`) fait pire (43, le 2026-11-25) : le démarrage automatique depuis
  le bureau exige TOS 1.04 ou EmuTOS, chez NeoST comme chez Hatari. Campagnes antérieures (2026-11-25,
  2026-11-26) : `docs/archive/CHANGELOG_0.7.md`.
- **Démos face à Hatari** : le comparatif des démos `cuddly_demos`, `blue_period` et `overscan_demos` donne
  zéro pixel différent sur les captures retenues, avec la même ROM, la même
  machine et la même RAM dans NeoST et Hatari. Le banc aligne la phase de la
  démo par une fenêtre de trames.
- **Module Android ARM64** : chargé par un frontend libretro de test dans
  l'émulateur Android 16 (API 36). Il a démarré sans BIOS externe, fourni 162 trames
  vidéo et 155 356 trames audio, puis sauvegardé et repris un état de 2 934 943
  octets. Les segments ELF du module sont alignés sur 16 Kio.

### Paquets

**Les paquets** (2026-11-26) : `packaging/libretro/package_libretro.sh` range le module, son
`.info` (version du build), les shaders, EmuTOS et les bruits du lecteur comme les dossiers
de RetroArch (`cores/`, `info/`, `shaders/`, `system/neost/`). `release.yml` en sort un zip
par hôte à chaque run, après les exports (chaque tranche) et le banc joué sur
l'hôte : Linux x86_64 et arm64 (glibc 2.35), macOS universel arm64 + x86_64 (le cask
`retroarch` de Homebrew est x86_64 ; `exports.apple` tient la tranche x86_64 aux seuls
`retro_*`), Windows x86_64 (MinGW UCRT, runtime lié en statique : la DLL n'importe que
KERNEL32 et l'UCRT), Android ARM64 (job `libretro-android`). Ils ne sont pas attachés aux releases.

Restent ouverts au TODO (§ 7, « Cœur libretro ») : « Le module dans un vrai RetroArch : Pi, Android, Windows, Linux »
et « Publier les paquets libretro ».

### Le module dans RetroArch : état par hôte

Journal daté des essais dans un vrai RetroArch. Ce qui reste : TODO « Le module dans un vrai RetroArch : Pi, Android,
Windows, Linux ».

- **macOS** — passé le 2026-11-25 (RetroArch 1.22.2 Metal, M1, `tools/retroarch_try.sh`) : chargement natif, autorun
  de Bubble Ghost (STX), options en français, géométrie 320 × 200 à 1,6 annoncée d'emblée (1,4 depuis l'étirement
  SC1224 du 2026-12-27, § [Zoom adaptatif](#zoom-adaptatif--ce-que-libretro-permet)), préréglage
  `presets/NeoST/NeoST.slangp` chargé seul et ses 5 passes compilées sous Vulkan (MoltenVK) et Metal, captures F8 avec
  lignes de balayage et courbure. États, retour arrière, anticipation en seconde instance, Disc Control et
  rechargement sont passés le 2026-12-17 par les commandes réseau de RetroArch (§ [Bancs et campagnes](#bancs-et-campagnes),
  puce « Commandes réseau de RetroArch »).
  - `--max-frames-ss` ne capture rien sous macOS (Vulkan comme Metal) : capturer par F8 en jeu.
  - Le pilote **Metal** de RetroArch (1.22.2, macOS) ralentit tout, accélération du chargement coupée comprise, sauf
    bouton du touchpad tenu (Cocoa fait alors tourner sa boucle autrement) ; Vulkan charge seul. Défaut de RetroArch,
    pas du cœur : la notice conseille Vulkan.
  - Le pilote **gl** (contexte 2.1 de macOS) a montré le 2026-12-05 que les `.glslp` ne compilaient pas
    (`#version 130`, corrigé : plus de ligne `#version`, validé par `check_glsl.py` seulement) ; effet à l'écran à
    revoir. La fenêtre gl y est tombée à 0 % de CPU après ~3 min (Falcon sous EmuTOS, bureau jamais atteint avec ses
    icônes).
- **Pilote GLES (Pi, Android)** — les `.glslp` générés sont livrés depuis le 2026-12-03, jamais essayés sur
  l'appareil.
- **Zips par hôte** — depuis le 2026-11-26, chaque run de `release.yml` laisse un zip prêt à copier par hôte (Linux
  x86_64 et arm64, macOS universel, Windows x86_64), joué par le banc sur son hôte.
- **Android** — depuis le 2026-12-07, le paquet Android ARM64 démarre et reprend un état avec un frontend de test
  dans l'émulateur Android 16. L'installation et le jeu dans RetroArch restent à valider.
- **Linux** — `libretro-linux.yml` démarre le bureau dans le RetroArch d'Ubuntu (écran virtuel) ; passé le
  2027-01-01, effet cathodique compris.
- **Pi, Windows** — restent à faire.

## Construction par la chaîne de libretro

Recette et planchers, relus le 2026-12-17. Le buildbot de libretro lit un miroir
GitLab du dépôt et son `.gitlab-ci.yml` (précédent : hatariB, miroir
`git.libretro.com/libretro/hatarib`, créé par un administrateur ; procédure dans la page
« Add your core to Libretro infrastructure » de libretro/docs).

- **`.gitlab-ci.yml`** (racine) : modèles CMake de `libretro-infrastructure/ci-templates`
  relus le 2026-12-17 (`linux-cmake`, `windows-cmake-mingw`, `osx-cmake-x86`,
  `osx-cmake-arm64`, `android-cmake`, `ios-cmake`, `tvos-cmake`). Chacun bâtit
  `${CORENAME}_libretro` et prend le module à la racine du dossier de construction.
  Planchers : macOS 10.15 et iOS/tvOS 13 (`std::filesystem`), GCC ≥ 10 (C++20 de Moira) :
  Linux x86_64 sur l'image `backports` avec GCC 14 (précédent : cœur dolphin) et libstdc++
  liée en statique (`NEOST_STATIC_LIBSTDCXX`), l'image par défaut n'ayant que GCC 9 ;
  aarch64 sur l'image par défaut `aarch64-ubuntu:latest` (version de GCC non vérifiée, TODO « Proposer le cœur à libretro »). Rien n'a tourné sur
  git.libretro.com : iOS et tvOS sont compilés ici (SDK 26.2, sans avertissement, 25
  exports), macOS x86_64 à 10.15 aussi, Windows par `x86_64-w64-mingw32-g++` 16.2 ; Linux et
  Android sont bâtis par la CI GitHub (Android : configuration vérifiée ici avec le NDK 27).
- **Simulation des modèles** (2026-12-17, clone neuf sans sous-modules, seule option `-DNEOST_LIBRETRO_ONLY=ON`) :
  macOS arm64 et x86_64, iOS 13, tvOS 13, Android arm64 et Windows bâtis sans avertissement ; versions et lignes
  exactes au journal (`docs/archive/CHANGELOG_0.7.md`). Non simulés : les images Linux de libretro ni l'image MXE
  elle-même (TODO « Proposer le cœur à libretro »).
- **Windows, CRT** : l'image `libretro-build-mxe-win-cross-cores:gcc16` cible
  `x86_64-w64-mingw32.static` ; ses paquets MXE lient en principe `msvcrt.dll` [F] (à
  vérifier dans l'image ; la CI GitHub, elle, bâtit en UCRT64). D'où : pas de mode `x` de
  `fopen` (UCRT seul, `u8::fopenNew`), et le format des journaux vérifié comme le lit le
  `vsnprintf` de MinGW (`__MINGW_PRINTF_FORMAT`, `util/Log.hpp` : en C++, libstdc++ pose
  `__USE_MINGW_ANSI_STDIO=1`, donc `%zu` s'affiche juste avec l'un ou l'autre CRT ; les 84
  avertissements `-Wformat` étaient faux). Noms de fichiers : `u8::widen` passe par la page
  ANSI ce qui n'est pas de l'UTF-8 (`MB_ERR_INVALID_CHARS`), cas `gemdos_high_byte_names`.
- **`-DNEOST_LIBRETRO_ONLY=ON`** : `neost_core` et `neost_libretro` seuls (ni SDL2, GLFW,
  GUI, ALSA, sockets, exécutables d'essai, ni téléchargement) ; implique `NEOST_PIC` et
  `NEOST_BUILD_LIBRETRO`. La CI GitHub, `package_libretro.sh` et
  `tools/build_libretro_pgo.sh` l'utilisent. Sans elle, Android exigeait SDL2.
- **C++20** : Moira et `Cpu68k.cpp` dans la bibliothèque objet `neost_moira`
  (`CXX_STANDARD 20`), mêmes définitions et options que le cœur ; objets comparés : même code.
- **Coroutine** : aucune (ligne « Fil unique » de la table des besoins).
- **`.info`** : `src/libretro/neost_libretro.info` au format de libretro-core-info (licence
  SPDX `GPL-3.0-or-later`, version du projet), gardé par `tools/check_libretro_info.py`
  (palier fast). `is_experimental` reste `"true"` : décision de l'auteur.
- **`libretro.h`** : copie exacte de libretro-common @ 0dba3604 (2026-12-16).
- **Brouillons** (anglais) : page pour libretro/docs, `packaging/libretro/libretro-docs-neost.md` ;
  message de présentation, `packaging/libretro/proposal-message-draft.md`. Rien n'est envoyé.

**État acquis.** Le cœur est prêt à être proposé depuis le 2026-12-17 : `.gitlab-ci.yml`, `NEOST_LIBRETRO_ONLY`,
`.info` contrôlé, EmuTOS britannique intégré, brouillons de la page libretro/docs et du message
(`packaging/libretro/`). La passe ASan et UBSan complète du banc est faite le 2026-12-31 (192 cas et 33 tirs du fuzz,
aucune erreur ; § [Bancs et campagnes](#bancs-et-campagnes)). Les bruits du lecteur (Steem SSE, Stefan jL) restent dans
les paquets, crédités et sans modification (auteur, 2026-12-17). Restent deux points : décider `is_experimental`
(`"true"` aujourd'hui) et faire tourner `.gitlab-ci.yml` sur git.libretro.com (miroir à demander à un administrateur ;
jamais exécuté).

Ce qui reste avant l'envoi : TODO « Proposer le cœur à libretro ».

## Positionnement : un cœur ST qui n'est pas Hatari

Relevé du 2026-11-25. Le RetroArch d'aujourd'hui a **deux** cœurs Atari ST, tous deux tirés
d'Hatari 2.6.1 :

- **`hatari`** (libretro/hatari) : `display_version = "tech preview"`, annonce `.ipf` ; sa page
  de documentation libretro coche ✕ pour les états, le netplay et le retour arrière, alors que
  son `.info` dit `savestate = "true"`. Le nom « hatari2014 » n'est pas un cœur : c'est la
  branche de l'ancienne version (`hitari2014-mercurial`).
- **`hatarib`** (bbbradsmith/hatariB, v1.1 du 2026-10-15) : se dit remplaçant du premier. États
  « seamless, allowing run-ahead and netplay », retour arrière, netplay. L'IPF et le CTR exigent
  que l'utilisateur fournisse **capsimg 5.1** (bibliothèque SPS non libre) dans le dossier
  système, avec un détour pour Android. Son README prévient : le netplay peut diverger après
  des accès disque sur une image IPF.

Les états rapides, l'anticipation et le netplay **ne suffisent donc pas** à distinguer NeoST :
hatariB les annonce déjà. Les arguments tiennent si chacun porte sa preuve :

| Argument | Ce qui le prouve dans NeoST | Ce qui manque |
|---|---|---|
| **Un autre moteur** | 68000 Moira, plan mémoire (`Bus`) et puces écrits pour NeoST ; Hatari n'y est qu'une référence lue et un oracle de grade D. Les modules portés d'Hatari (Pasti, `StxImage`) le disent dans leur en-tête. Chaque verdict du harnais nomme son échelon ([REFERENCE_LADDER](REFERENCE_LADDER.md)) : un écart avec Hatari tranché par une fiche technique ou le RTL reste un écart | — |
| **IPF sans bibliothèque à fournir** | Décodeur libre dans le cœur (`src/io/IpfImage.*`, adapté de MAME, BSD-3) : rien à déposer dans le dossier système, Android compris | **Un seul titre IPF validé** (*Hammerfist*) — « Campagne IPF » ; pas de DPLL pendant l'émulation ([IMPLEMENTED](IMPLEMENTED.md), puce « Images IPF ») |
| **Netplay fiable sur IPF** | Les bits faibles tirent d'un générateur xorshift **sérialisé** (`Fdc::rng_`) : deux pairs relisent les mêmes octets ; les **écritures** sur IPF et STX voyagent dans l'état (v2, 2026-11-25) | — |
| **Déterminisme démontré** | Contrat écrit ([§ 1](SERVER.md#1-le-contrat-de-déterminisme)), horloges hôte figées (`freezeHostClocks`), `--state-hash-every` et `tools/run_determinism.py` au palier `fast`, reprise d'état comprise | — (déclaré au frontend : `savestate_features = "deterministic"` dans `src/libretro/neost_libretro.info`) |
| **États bon marché** | 0,19 / 0,29 ms par sauvegarde / reprise pour une trame de 0,81 ms (ST, disquette montée) : avec une trame d'anticipation, chaque trame affichée coûte deux trames émulées, une sauvegarde et une reprise, 2,10 ms contre 6,48 ms pour hatariB 1.1 | — ([mesures sur ST](#trame-états-et-anticipation-sur-st--neost-hatarib-hatari), [Mega STE, TT et Falcon](#bureau-sur-mega-ste-tt-et-falcon)) |

Rien de cette section ne parle du futur cœur 68000 : le cœur libretro se
présente sur ce qu'il fait le jour où il paraît.

## API libretro face à neost_core : table des besoins

| Besoin libretro | Ce que NeoST offre | Verdict |
|---|---|---|
| `retro_run` : une trame, puis rendre la main | `Machine::runFrame`, joué sans la coroutine `EmuFiber` : chaque `retro_run` finit sur une frontière d'instruction, un blit HOG de plusieurs trames tient un seul `retro_run` plus longtemps | **Fait** depuis le 2026-12-03 ; choix à confirmer, TODO « Module sans coroutine : confirmer le choix » |
| Image `RETRO_PIXEL_FORMAT_XRGB8888` | `Shifter::pixels()` est en ARGB8888 sur `uint32_t` (`src/core/Shifter.hpp`) : l'octet haut est ignoré par libretro | **Prêt** |
| Recadrage des bordures | `neost::stContentRegion` (`src/core/Framing.hpp`), verrous dans un `FramingLatch` tenu par l'appelant | **Prêt** |
| Annonce de taille et de cadence (`SET_GEOMETRY`, `SET_SYSTEM_AV_INFO`) | `neost::pacing::AvTracker` (`src/core/Pacing.hpp`) : annonce après trois trames identiques, distingue taille et cadence, `fps()` suit le quartz | **Prêt** |
| Son `audio_sample_batch` en `int16` | `neost::mixEmulatedFrame` (`src/core/AudioMix.hpp`) rend du `float` stéréo ; `AudioPacer::samplesForFrame` avec coussin et file à 0 donne le débit exact sans asservissement (`src/core/Pacing.hpp`) | **Prêt** (conversion `float` → `int16` dans l'adaptateur) |
| Horodatage des écritures son | `Machine::armAudioClocks()`, contrat de drainage écrit dans `Machine.hpp` | **Prêt** |
| Bruits du lecteur dans le même flux | `DriveSound` joue par son propre moteur miniaudio ; `audio/DriveSoundMix` rend du PCM | **Fait** pour libretro ; Android ouvert |
| `retro_serialize` rapide | `retro_serialize` 0,19 ms, `retro_unserialize` 0,29 ms, disquette montée, pour une trame de 0,81 ms ([mesures sur ST](#trame-états-et-anticipation-sur-st--neost-hatarib-hatari)) | **Prêt** |
| Le blob contient tout ce qui change | `Machine::saveStateWithMedia` / `loadStateWithMedia` : l'état `.state` intact, les deux lecteurs (et l'overlay d'écriture d'une STX/IPF depuis la v2, le calque d'écriture des disques durs et sa base depuis la v4) et un CRC | **Fait** |
| `retro_serialize_size` fixe | Conteneur à longueur inscrite, remplissage final ignoré ; taille constante tant que les médias ne changent pas, sauf GEMDOS (+322 octets au boot sous EmuTOS) | **Fait** : `retro_serialize_size` ne change plus après le chargement (cas `state_size_fixed`) |
| État pendant un blit HOG | `saveState` rend faux tant qu'une instruction est garée (`Machine::kParkedReason`) | **Fait** : aucune instruction n'est garée entre deux `retro_run` (ligne « `retro_run` ») |
| `retro_load_game` / `retro_unload_game` répétés | Machine reconstruite = même état (gardé par `neost-selftest`) ; restent process-globaux le quartz (`setClocks`), le pays clavier (`stkeys`) et `g_cur` du CPU (A33, § 9) | **Prêt** avec les règles ci-dessous |
| Déterminisme (netplay, rejeu) | `Machine::freezeHostClocks()` : horloges de l'hôte figées, [contrat de déterminisme](SERVER.md#1-le-contrat-de-déterminisme) | **Prêt** |
| Journaux `retro_log_printf` | `neost::log::setSink` (`src/util/Log.hpp`) : tous les journaux du cœur | **Prêt** |
| Clavier (`retro_keyboard_event`, `RETROK_*`) | `Machine::keyEvent(scancode ST, appui)` ; tables de position GLFW et Android, tables par pays sans GLFW (`src/gui/StKeysSymbolic.cpp`) | **Ouvert** — « Clavier : une table de position neutre » |
| Manettes (`RETRO_DEVICE_JOYPAD`) | `Machine::setJoysticks(joy0, joy1)` (IKBD + ports manette STE), bits `stjoy::` sans GLFW (`src/io/StJoyBits.hpp`) | **Prêt** |
| Souris (`RETRO_DEVICE_MOUSE`, relative) | `Machine::mouseEvent(dx, dy, gauche, droit)` | **Prêt** |
| MIDI (`RETRO_ENVIRONMENT_GET_MIDI_INTERFACE`) | ACIA MIDI : `setMidiSinkTimed` (octets datés au cycle), `setRxSource` (cadence d'un câble) et `setLoopback` | **Fait**. Entrée et sortie hôte indépendantes, sortie par trame entendue, câble interne sans périphérique hôte |
| Contenu | `.st/.msa/.dim/.stx/.ipf` par chemin (`Fdc::loadImage`) ; `.prg` par le GEMDOS et le démarrage automatique (`neost_set_autostart` du web) ; cartouche brute ou `.stc` (`Bus::loadCart`) | **Prêt** avec `need_fullpath = true` |
| Interface de changement de disque (`.m3u`) | `Fdc::loadImage(path, drive)` et l'éjection | **Fait** : interface étendue, `.m3u` à libellés, disquettes sœurs, R3 |
| BIOS dans le dossier système | `Machine::switchTos(path, machine demandée)` | **Prêt** (seul EmuTOS peut accompagner le cœur) |
| Options du cœur | `neost.cfg` analysé par `src/gui/AppConfig.cpp`, déjà dans `neost_core` | **Fait** : options v2 en huit catégories (System, Video, Sound, Input, Player 1 buttons, Player 2 buttons, Directional controls, Media), anglais et français ; dans chaque catégorie, les réglages de tous les modèles d'abord, ceux d'un seul modèle et des cas rares ensuite (`orderOptions`) |
| Carte mémoire (succès, triches) | `bus.ram` est un `std::vector` **réalloué** par `Machine::reconfigure` | **Fait** : `retro_get_memory_data` et `SET_MEMORY_MAPS`, republiée après un redémarrage (puce « La carte mémoire », sous [États, anticipation et netplay](#états-anticipation-et-netplay)) |
| Bibliothèque partagée | Option `NEOST_PIC` : cœur PIC à visibilité cachée ; `neost-shared-probe` le prouve (CI Linux x86_64, un seul symbole exporté) | **Fait** : le module n'exporte que les 25 `retro_*` (`src/libretro/link.T`, `exports.apple`), vérifié en CI |
| Fil unique | `EmuFiber` ([Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe)) ; libretro-common fournit `libco` | **Sans objet** pour le module, qui ne crée pas d'`EmuFiber` (`Machine::setFrameFiberDefault`) |

## Règles de l'adaptateur

1. **Au chargement d'un jeu** : `setClocks(quartz, phase)` (le quartz est process-global et
   une `Machine` neuve prend celui en service), construire la `Machine`, `switchTos(rom,
   machine demandée)`, `stkeys::setCountryFromTos(bus.rom)` (`src/gui/StKeysSymbolic.cpp`, à lier : il n'est pas
   dans `neost_core`), `armAudioClocks()`,
   `freezeHostClocks()` si le jeu en réseau ou le rejeu est en jeu, puis `hardReset()`.
2. **Chaque trame** : entrées (`keyEvent`, `mouseEvent`, `setJoysticks`), puis
   `cpu.updateIpl()` une fois, `runFrame()`, `mixEmulatedFrame` (même sans sortie : c'est
   le drainage exigé par `armAudioClocks`), `AvTracker::onFrame`.
3. **États** : `saveStateWithMedia` écrit dans le tampon fourni par libretro, complété
   par des zéros jusqu'à la borne annoncée par
   `retro_serialize_size` (la taille d'un premier état plus une marge pour GEMDOS) ;
   `loadStateWithMedia` ignore le remplissage. Le module utilise sa fin pour
   enregistrer la fraction d’échantillon audio à reporter sur la prochaine
   trame ainsi que la position du tiroir. À la lecture d’un état antérieur
   au marqueur audio, la fraction repart de zéro.
   Couper `fdc.setHostWriteBack(false)` si les
   écritures disquette doivent aller ailleurs que dans le fichier du contenu (dossier de
   sauvegardes du frontend).
4. **Journaux** : `neost::log::setSink` vers `retro_log_printf` avant de construire la
   `Machine`, `setSink(nullptr)` au déchargement. Les lignes du cœur n'ont pas de niveau :
   `libretro/LogLevel.hpp` les rend en DEBUG, en WARN quand elles signalent un échec
   (« halted », « rejected », « refused », « cannot », « could not »… ; selftest
   `log-sink`). Un démarrage normal n'écrit en INFO que le résumé
   du contenu (vérifié dans RetroArch 1.22.2 : deux lignes INFO, le reste en DEBUG).
5. **Cadrage** : un `FramingLatch` par session, `reset()` au changement de jeu.
6. **Environnement** : les verrous NEOST_* du cœur ne passent pas (`util/Env.hpp`,
   `libretro/EnvGate.cpp`, choisi à l'édition de liens), sauf `NEOST_LIBRETRO_ENV=1` ; cas
   `env_ignored`. Exception : `NEOST_EXC_DIAG`, trace lue par `extern/moira`.
7. **Dossier du joueur** : rien n'y est écrit. Disquettes, disques durs et dossiers de
   programme (`.prg`, `.gem`) passent par une copie privée dans `saves/neost/` ; option
   `neost_gemdos_writes` (*Original folder*) pour écrire à côté du programme. Un dossier mis
   à jour par le joueur reçoit une nouvelle copie ; `.neost-source`, à côté de chaque copie,
   garde le chemin de l'original et l'empreinte de chacun de ses fichiers, d'où l'on sait ce
   que le jeu a écrit (les dates ne le disent pas : GEMDOS pose l'heure de l'Atari). Ces
   fichiers passent dans la copie neuve s'ils y manquent ou s'y trouvent tels que dans
   l'original d'avant ; changés des deux côtés, ils restent dans l'ancienne copie, jamais
   modifiée, et un message le dit (cas `content_folder_updated`).
8. **Chemins** : UTF-8, ouverts par `neost::u8` (`util/Utf8Io.hpp`) : sous Windows, API larges
   du CRT ; classes de caractères ASCII sans locale (`asciiAlnum`, `asciiLower`).

## L'image : zoom adaptatif et shaders

Relevé du 2026-11-25. C'est là que le cœur doit dépasser les cœurs Hatari, et là que le cœur
libretro de [POM2](https://github.com/habib256/POM2), du même auteur, sert d’étalon. POM2 n'a pas de zoom à résoudre : son
image est fixe (280 ou 560 × 192). Ses shaders, en revanche, sont le niveau à atteindre :

- **cinq passes slang** (`pom2-cable`, `pom2-bloom-h`/`-v`, `pom2-glass`, `pom2-present`),
  portées de la passe CRT du bureau « avec le même code, les mêmes défauts et les mêmes
  préréglages » ; la rémanence relit la sortie précédente de sa propre passe (*feedback*) ;
- **un préréglage par moniteur** (composite, monochrome vert ou blanc, RGB Péritel) ;
- **un préréglage de cœur** (`presets/POM2/POM2.slangp`) que RetroArch charge seul pour POM2,
  une fois les shaders activés ;
- **tous les réglages en direct** (*Shader Parameters*), sous Vulkan, Metal, D3D11/12 et GL core.

NeoST part de plus près qu'il n'y paraît : `CrtEffectStack` est la passe « verre » de POM2,
déjà portée pour le bureau, mais réduite à `CrtParams` : ni la passe de câble analogique, ni
le bloom. Ses trois préréglages (`light`, `arcade`, `phosphor`) ne sont pas des moniteurs ST.

### Zoom adaptatif : ce que libretro permet

Le cœur ne voit pas l'écran : il ne connaît ni la taille ni les proportions de la fenêtre de
RetroArch. La règle du kiosque (la hauteur pilote l'échelle, les bordures latérales en trop
sont rognées selon la largeur de l'écran) ne se transpose donc pas telle quelle. Il reste
deux leviers, et ils suffisent :

1. **Rogner l'image envoyée.** `video_refresh` reçoit un pointeur dans le tampon du Shifter et
   le `pitch` du tampon entier : la région de `stContentRegion` part sans copie, centrée à
   `(largeur − cW) / 2`.
2. **Annoncer la géométrie.** `SET_GEOMETRY` (base et rapport d'aspect) à chaque changement de
   région : RetroArch recalcule son cadre sans réinitialiser le pilote vidéo. `AvTracker`
   n'annonce qu'après trois trames identiques, et `FramingLatch` ne change de cadre que
   franchement, avec hystérésis : quelques annonces par scène au plus.

Les règles qui en découlent :

- **Un maximum qui couvre tout.** `retro_get_system_av_info` annonce `max_width × max_height =
  832 × 570` pour la famille ST. Cette limite couvre le tampon PAL à bordure haute ouverte
  de 416 × 285, même avec le doublage sur les deux axes. Une géométrie hors de ce cadre forcerait
  `SET_SYSTEM_AV_INFO`, qui réinitialise le pilote. Celui-ci n'est permis qu'au changement de
  cadence (50, 60, 71 Hz), rare.
- **L'aspect se calcule comme au bureau.** `aspect = (cW · sx) / (cH · sy)`, avec `sx = 2` si le
  tampon fait au plus 480 px de large et `sy = 2` s'il fait au plus 300 lignes
  (`src/gui/StScreenView.cpp`), puis `cH` est étirée de 8/7 en couleur sur ST, STE et Mega (SC1224, depuis le
  2026-12-27 ; [B] « Atari Monitor Summary Specifications », 14 mai 1986, p. PDF 2, sha256 b543f7c7… : 210 × 150 mm,
  soit 1,40 contre 1,60). La zone active basse (320 × 200) et moyenne (640 × 200) donne alors le même 1,4 : un passage du bureau GEM en moyenne à un jeu en basse
  résolution ne fait pas sauter l'image. C'est le gain le plus visible face au cadre fixe.
- **Le cadre ne suit que les trames montrées.** `stContentRegion` compte son hystérésis en
  trames : l'appeler sur les trames cachées de l'exécution anticipée
  (`GET_AUDIO_VIDEO_ENABLE` sans le bit vidéo) l'accélérerait d'autant. Le latch ne va pas
  dans l'état : il appartient à celui qui regarde, si bien que deux joueurs en réseau peuvent
  cadrer différemment sans diverger.
- **Le latch repart à froid au chargement d'un jeu**, pas à la reprise d'un état : un retour
  arrière sur une démo à bordures ouvertes ne doit pas refaire l'attaque de l'hystérésis.
- **Une option « Cadrage »** : *Adaptatif* (défaut, la règle de `Framing.cpp`), *Zone
  active*, *Cadre entier* (l'équivalent de F10) et recadrages fixes de 240 ou 270 lignes
  natives sur ST couleur, autour de la zone active sur toute la largeur du tampon.
  En cadrage adaptatif, une marge de 25, 50 ou 75 % peut conserver une fraction des
  bordures et s'ouvrir davantage quand la GLUE le demande. La moyenne résolution ST
  et la mono ont un tampon limité à leur zone active.
- **Doublement des pixels ST** : duplique les lignes en moyenne résolution et, sur
  demande, les lignes et les colonnes en basse résolution. Les deux modes peuvent alors
  fournir une zone active de 640 × 400. Le réglage agit sur la sortie vidéo et compose
  le clavier virtuel à la résolution de sortie. L'aspect « Pixels carrés » suit cette
  résolution. Les états, la position du pointeur dans l'Atari et les modes mono, TT et
  Falcon gardent leurs coordonnées natives. Cas `video_doubling`, `video_formats` et
  `framing`.
- **L'échelle entière de RetroArch** porte sur la base annoncée : une zone active de 200
  lignes passe en ×5 sur un écran de 1080 lignes, une démo à bordures ouvertes (276 lignes)
  en ×3. L'écart vient du contenu, le cœur n'y peut rien.

### Shaders : ce qu'un shader slang peut savoir

Un shader slang ne reçoit du cœur que l'image : `OriginalSize`, `SourceSize`, `FrameCount`.
Aucun canal ne lui dit « mode mono » ou « 50 Hz ». Le tampon de NeoST le dit pourtant par sa
taille, parce qu'il garde une ligne par ligne de balayage. Au-delà de 300 lignes, c'est la
mono à 71 Hz ; en deçà, la couleur à 200 lignes, avec ou sans bordures, zoom compris. Le seuil
est celui du bureau.

La hauteur ne dit plus tout depuis le TT et le Falcon : leur VGA dépasse 300 lignes en
couleur. La passe « verre » garde donc, en automatique, la couleur de tout point coloré et
ne blanchit que les points sans chroma (essai dans RetroArch du 2026-12-04).

D'où le plan des shaders :

- **Un préréglage de cœur automatique** (`presets/NeoST/NeoST.slangp`, mécanisme de POM2). Il
  bascule seul entre le **moniteur couleur SC1224** (scanlines entre les 200 lignes, masque à
  points) et le **SM124 monochrome** (blanc, pas de scanlines visibles à 400 lignes, pas de
  masque), selon `OriginalSize.y`. [B] « Atari Monitor Summary Specifications », 14 mai 1986, p. PDF 2, sha256
  b543f7c7… : phosphore « Dot » au pas de 0,38 mm pour le SC1224, aucun pour le SM124. [F] La visibilité des scanlines
  et leur force sont réglées à l'œil : à trancher par une macrophotographie des deux tubes. Un jeu qui passe du bureau mono à la couleur change
  d'écran comme sur la machine, quand on rebranchait l'autre moniteur.
- **Des préréglages par sortie** : `neost-sc1224`, `neost-sm124`, `neost-peritel` (RGB sur
  téléviseur Péritel, la sortie des STF en France : la bande passante du câble adoucit la
  moyenne résolution ; [F] 5,5 MHz, ordre de grandeur et non mesure, à trancher par la réponse en fréquence d'un câble
  Péritel relevée sur un STF), et `neost-rf` (modulateur PAL des STFM, 2026-12-03). Sa passe
  `neost-composite.slang` code puis décode un composite PAL : matrice YUV, alternance de V
  et sous-porteuse de 4 433 618,75 Hz ([B] Rec. ITU-R BT.470-6, tableaux 1 et 2), 283
  périodes de sous-porteuse par ligne de 512 cycles (franges fixes). Le codeur a son propre
  quartz couleur, verrouillé sur la ligne par une boucle à phase asservie ([B] Atari
  520ST/1040ST Service Manual, C026118-002 rév. B, § 2.7) : la phase fixe de ligne à ligne
  est donc celle de la machine. Le schéma C070231 (feuille 3, « WITH MODULATOR ») donne les
  deux quartz PAL, 32,084988 MHz et 4,433618 MHz, dans le rapport 2048/283 : les 283
  périodes par ligne sont de grade B. Restent de grade F : les filtres d'un décodeur idéal, l'avance de phase à 60 Hz ; ni bruit ni porteuse son. Il
  demande des flottants `highp` en fragment et va avec l'aspect *Television*.
- **Le GLSL du pilote « gl »** (2026-12-03) : `tools/slang_to_glsl.py` génère
  `shaders_glsl/neost/` et `presets/NeoST/NeoST.glslp` depuis les passes slang, seule
  source. `tools/check_glsl.py` contrôle que le généré est à jour et le compile (ES 1.00
  avec les limites de son annexe A, ES 3.00, 1.10, 1.20, 1.30, 1.50 ; sans ligne `#version`
  depuis le 2026-12-05) ; `tools/render_shaders.py
  --compare` rend chaque préréglage hors écran par les deux chemins et compare les images
  (seules des bascules isolées du masque sont admises, au plus 1 pixel pour 10 000). Dans un vrai
  RetroArch : pilote « gl » de macOS seulement (2026-12-05, effet à l'écran non revu, cf. « Bancs et campagnes »).
  Non vérifiés : un vrai pilote GLES (la branche GLES 2 n'est que compilée),
  le coût sur un Pi, et le job CI du rendu, qui n'a jamais tourné (TODO « Le module dans un vrai RetroArch : Pi,
  Android, Windows, Linux »).
- **Une seule source.** Les passes slang et `CrtEffectStack` partagent le même code et les
  mêmes défauts, comme dans POM2. Le bureau gagne au passage le câble et le bloom.
- **Des réglages sourcés.** Chaque défaut d'un préréglage de moniteur porte son grade, comme le
  reste du code : pas de masque, pas de rémanence, pas de pas de triade sans source. Un
  défaut ajusté à l'œil s'écrit `[F]`.
- **La rémanence se compte en trames présentées.** Le *feedback* est mis à jour à chaque trame
  de l'hôte. Un contenu à 50 Hz sur un écran à 60 Hz voit donc des trames doublées, et une
  image qui mélange deux trames alternées (couleurs par scintillement) bat. Le remède est
  côté RetroArch (cadence exacte du contenu, VRR) ; la notice du cœur doit le dire.
- **Les pilotes.** Le slang couvre Vulkan, Metal, D3D et GL core. Le Raspberry Pi et une
  partie des appareils Android tournent souvent sous le pilote GLES de RetroArch, qui ne lit
  que le GLSL : les `.glslp` générés sont livrés, l'essai sur l'appareil reste à faire (même item du TODO).

### Fonctions annexes

Ce que le cœur de POM2 fait en plus de l'image, et ce que fait NeoST (relevé du 2026-11-25,
état au 2026-12-17) :

| POM2 | NeoST |
|---|---|
| Options rangées en catégories, traduites en français (`SET_CORE_OPTIONS_V2_INTL`) | Fait (ligne « Options du cœur » de la table des besoins) |
| Port 3 « clavier pour le netplay » lu comme un périphérique, port 4 « souris pour le netplay » | Fait : ports 3 et 4 |
| Profils de manette par jeu (touches nommées dans *Controls*) | Fait : `data/libretro/input_profiles.txt`, deux profils livrés |
| Copies privées des disquettes dans *Save Files*, l'original jamais écrit, noms portables | Fait : copies privées des disquettes, disques durs et dossiers de programme (règle 7) |
| Notification au démarrage : machine, cartes, états disponibles | Fait : machine, TOS, 50/60 Hz, mémoire, médias |
| Témoin du lecteur (`GET_LED_INTERFACE`) ; bruits du lecteur entendus une fois sous anticipation | Fait : témoins A et B, bruits du lecteur en PCM (`audio/DriveSoundMix`) |
| `.zip`/`.gz` ouverts comme leur contenu ; `.m3u` | Fait : `.zip`, `.zst`, `.7z`, `.gz`, `.m3u` |
| `tools/libretro_netplay.py` en CI : deux instances, mêmes entrées, état identique, rejoindre en cours de partie | Fait : `tools/libretro_netplay.py` en CI |
| CI qui démarre RetroArch avec le module, le tue pendant le boot et vérifie la reprise ; cœur statique Emscripten testé sous Node ; armhf sous QEMU | RetroArch démarré en CI sous Linux (`libretro-linux.yml`, job `retroarch`) ; ni Emscripten ni armhf (TODO « Cœur libretro : Emscripten et armhf ») |
| Rapport de compatibilité daté | Fait : `tools/libretro_corpus.py` (médias privés, local), résultats sous « Bancs et campagnes » |

## Mesures : coût d'un état face à une trame

Le 2026-11-24, `neost_core` Release, Mac arm64, EmuTOS 192 Ko US en ST 1 Mo, 300 trames
jouées puis 300 sauvegardes et 300 reprises en boucle (programme de mesure lié au cœur, état
de 1,87 Mo ; 2,61 Mo avec une disquette de 720 Ko).

| Opération | Avant (CRC octet par octet) | Après | Avec la disquette |
|---|---|---|---|
| `saveState` | 6,3 ms | 0,41 ms | 0,66 ms (`saveStateWithMedia`) |
| `loadState` | 7,6 ms | 0,52 ms | 0,76 ms (`loadStateWithMedia`) |
| Une trame émulée | ≈ 1 ms | ≈ 1 ms | — |

Le 2026-12-03 (`tools/libretro_bench.py`, par le module, même Mac, 3 passes, ST 1 Mo ;
d'autres compilations chargeaient la machine pendant les mesures) :

| Grandeur | Avant | Après | Build PGO+LTO |
|---|---|---|---|
| `retro_serialize`, bureau | 0,524 ms | 0,257 ms | 0,239 ms |
| `retro_serialize`, disquette | 0,679 ms | 0,351 ms | 0,341 ms |
| `retro_unserialize`, disquette | 0,721 ms | 0,387 ms | 0,379 ms |
| Trame émulée, bureau | 1,130 ms | 1,115 ms | 0,899 ms |
| `retro_run` en chargement accéléré | 13,2 ms | 13,1 ms | 10,7 ms |
| Trame affichée, 1 trame d'anticipation, bureau | 3,385 ms | 2,739 ms | 2,293 ms |
| Trame affichée, 2 trames d'anticipation, programme | 7,68 ms | 7,01 ms | 5,80 ms |

Le gain des états vient du CRC-32 d'ARMv8 mené en trois flux au-delà de 48 Ko
(`src/util/Crc32.cpp`, valeurs identiques) et de `Machine::saveStateWithMedia`, qui écrit
l'état à sa place sans tampon intermédiaire. États identiques à l'octet entre l'ancien et
le nouveau module, reprises croisées comprises. `tools/build_libretro_pgo.sh` bâtit un
module PGO+LTO (clang seulement, entraîné par le banc, états identiques au module -O3) ;
le paquet macOS de `release.yml` l'utilise, les autres hôtes non. Lors de ce relevé, une sauvegarde se partageait entre le CRC
(47 %), la copie de la RAM et de la disquette (27 %) et le `memcpy` vers le tampon du
frontend (20 %). Depuis le 2026-12-07, le sérialiseur écrit directement dans le
tampon libretro et vérifie sa capacité. Le format reste identique.
Comparaison sur Apple M1 en Release, en sauvant le même état après reprise, médiane
de trois séries de 300 appels à `retro_serialize` : 0,241 → 0,187 ms sur ST
avec disquette et 0,617 → 0,489 ms sur Falcon sans disque. Les états se reprennent
dans les deux sens et se réécrivent à l'octet.

Profil (`sample` macOS) avant correction : le CRC-32 pesait ~80 % des deux opérations. Après,
l'instruction CRC32 d'ARMv8 le calcule en 0,29 ms sur 1,87 Mo ; le chemin portable (x86,
Linux arm64 générique) en 1,4 ms, contre 6,6 ms octet par octet. Les valeurs sont
identiques : les `.state` déjà écrits restent lisibles.

### Face à hatariB (2026-12-03)

`tools/libretro_bench.py --module <cœur> --machines st --passes 3`, même Mac (Apple M1),
mêmes contenus libres (EmuTOS 192 Ko FR en `system/tos.img`, `disks/diskA.st`, ChuChu
Rocket sur C:, lu alors dans `hd/CHUCHU_L.ZIP`, aujourd'hui `hd/CHUCHU_L.gemdos/`), l'un après l'autre. NeoST : module PGO+LTO de la branche, ST 1 Mo.
hatariB : v1.1 (`578dd54`, binaire macOS de sa page de releases), **options par défaut**,
non alignées sur celles de NeoST (précision du 68000, RAM, bordures). La machine était
chargée (charge moyenne 5 à 6) : ordres de grandeur, pas des écarts fins.

| Grandeur | NeoST | hatariB 1.1 |
|---|---|---|
| Trame émulée après le lancement de ChuChu Rocket | 2,01 ms | — |
| Trame affichée, 1 trame d'anticipation, programme | 5,04 ms | — |
| Trame affichée, 2 trames d'anticipation, programme | 6,98 ms | — |
| Mémoire résidente due au module, bureau | **30 Mo** | 70 Mo |
| Module | **15,8 Mo** (universel) | 32,8 Mo (universel) |
| Rappels du frontend par trame | **21** | 87 |

Le chargement direct de `CHUCHU.TOS` depuis C: est propre à NeoST dans ce banc. Les lignes de ce relevé prises au
bureau (trame, états, anticipation, borne d'état, trames jusqu'au bureau) et le relevé à réglages rapprochés du
2026-12-07 sont remplacés par les sections qui suivent : pour hatariB, le détecteur de bureau incluait la barre d'état
et s'arrêtait sur un fond de démarrage uni. Tableaux d'origine : [archive](archive/LIBRETRO_MESURES_2026-12.md).

Du relevé du 2026-12-07 restent (Mac M1, ST 1 Mio, EmuTOS 192 Kio FR, 48 kHz, trois passes de 200 trames) le coût des
compteurs de performance désactivés : l'écart entre les deux binaires NeoST varie de −0,4 % au bureau à +1,1 % sous
ChuChu Rocket ; et la comparaison des deux compilations :

Sur le même ST 1 Mio au bureau, sept passes alternées de 600 trames donnent
**0,8460 ms** pour la compilation Release standard et **0,6840 ms** avec
PGO+LTO (min–max des médianes de passe : 0,8343–0,8734 ms et 0,6738–0,7073 ms).
Les compteurs et l'insertion automatique de B sont désactivés dans les deux
binaires. Les images du bureau et les états sont identiques aux points comparés.
Le binaire optimisé utilise la recette `tools/build_libretro_pgo.sh` des paquets
macOS.

### Trame et états au bureau ST : NeoST face à hatariB 1.1

Sept passes alternées de 800 trames au bureau stabilisé, même EmuTOS FR,
ST 1 Mio, vidéo 320 × 200 et audio 48 kHz. La barre d'état de hatariB est
coupée (`hatarib_statusbar=0`). Les formats vidéo et la cadence sont vérifiés
après le chargement (50,0527 Hz pour NeoST, 50 Hz annoncés par hatariB).

| Mesure | NeoST PGO+LTO | hatariB 1.1 |
|---|---:|---:|
| Médiane au bureau | **0,6722 ms** | 1,0480 ms |
| Min–max des médianes de passe | 0,6714–0,6837 ms | 1,0381–1,0661 ms |
| Début de la plage de bureau détectée | 875 appels | 895 appels |

Avec la barre d'état activée, l'ancien détecteur indique 280 appels et la
première fenêtre de 200 trames mesure 0,630 ms. La capture montre le fond
uni du démarrage avec la barre d'état. Plus tard, le bureau visible donne
environ 1,04 ms. Le détecteur ignore désormais le huitième inférieur de
l'image dans le test de couleur et dans la comparaison de stabilité.

L'anticipation au bureau stabilisé reste à comparer : TODO « Trame émulée : l'écart avec hatariB ».

### Trame, états et anticipation sur ST : NeoST, hatariB, Hatari

Apple M1, une disquette `diskA.st`, le même EmuTOS FR 192 Kio, 320 × 200,
50 Hz stabilisés. NeoST et hatariB en ST 1 Mio, accélérations de boot et de
disquette désactivées. hatariB en 68000 à 8 MHz, prélecture et mode cycle-exact
activés. Hatari est le module macOS ARM64 du Buildbot daté du 2026-12-06, avec
ses réglages par défaut et une sortie à 44,1 kHz. Mesures du frontend ctypes
après 1 200 trames, 400 appels de trame, 120 appels par opération d'état et
180 itérations d'anticipation à une instance. Les valeurs sont des médianes
d'une passe, susceptibles de varier selon la charge de l'hôte.

Le relevé vidéo sur la même disquette et le même EmuTOS donne 640 × 400 en
zone active basse et moyenne avec le doublement complet dans NeoST et
hatariB 1.1. Avec les recadrages fixes en basse résolution, les deux cœurs
donnent 832 × 480 et 832 × 540. Hatari avec ses réglages d'affichage par
défaut donne 320 × 200 sur cette disquette. Le banc NeoST de la bordure haute
passe de 688 × 436 à 688 × 480 avec la marge adaptative de 25 % et le
doublement complet, en conservant la marge latérale.

| Opération | NeoST | hatariB 1.1 | Hatari 2.6.1-devel |
|---|---:|---:|---:|
| Trame seule | 0,81 ms | 0,91 ms | 0,99 ms |
| Borne d'état demandée par le frontend | 3,67 Mo | 8,39 Mo | 0,14 Mo à l'instant de l'appel |
| Mesure de la borne | 0,013 ms | 0,0002 ms | 17,34 ms |
| Sauvegarde d'état | 0,19 ms | 0,30 ms | 17,66 ms |
| Reprise d'état | 0,29 ms | 4,19 ms | Rejeu non vérifié |
| Trame avec une trame d'anticipation | 2,10 ms | 6,48 ms | Refusée pendant l'enchaînement |

Dans NeoST, la même borne demandait 0,216 ms avec copie et CRC, contre
0,012 ms avec le compteur d'octets. Ce banc mesure le coût de l'interface et
de l'émulation sur un contenu au repos. Il n'établit ni la compatibilité des
collections de jeux, ni l'exactitude du matériel émulé.

### Bureau sur Mega STE, TT et Falcon

Même Apple M1, même ROM pour les deux cœurs et démarrage à froid sans
disquette montée. Mega STE en 1 Mio sous EmuTOS 256 Kio FR, TT et Falcon en
4 Mio sous EmuTOS 512 Kio US, avec VGA. Pour le Falcon, une liste M3U commune
impose le bureau 640 × 480 (`#BOOTA:0`, `#BOOTB:0`, `#RES:ttmed`). NeoST
emploie les profils machine et hatariB les fréquences CPU 16, 32 et 16 MHz,
avec prélecture et mode cycle-exact. Les accélérations de démarrage et le
doublement de résolution sont coupés. Le bureau est détecté par une image
d'au moins trois couleurs, stable pendant 200 trames. Les temps sont les
médianes de 240 trames, 60 opérations d'état et 100 trames avec anticipation.
Chaque cellule donne **NeoST / hatariB 1.1**.

| Profil | Trames avant le bureau | Trame seule (ms) | Sauvegarde (ms) | Reprise (ms) | Anticipation (ms) |
|---|---:|---:|---:|---:|---:|
| Mega STE, 320 × 200 | 1325 / 900 | 1,80 / 1,66 | 0,15 / 0,28 | 0,19 / 5,65 | 3,96 / 8,07 |
| TT030, 640 × 480 | 1315 / 1285 | 2,65 / 3,74 | 0,46 / 0,41 | 0,68 / 5,78 | 6,60 / 13,99 |
| Falcon030, 640 × 480 | 1095 / 1350 | 2,75 / 4,94 | 0,66 / 0,46 | 0,79 / 8,36 | 7,31 / 19,33 |

Une passe par profil. Le test vérifie les retours libretro de l'enchaînement
d'anticipation. Les séquences jouées, les configurations d'extension et
les autres frontends restent hors du banc.

Le module Hatari historique du 6 décembre a aussi été lancé sans contenu
sur ces trois profils. La séquence d'anticipation au tampon de taille fixe
a été refusée sur les trois. Les captures à la trame 1 800 montrent le
bureau GEM sur TT et Falcon. Le détecteur d'image stable a produit un
verdict de bureau trop précoce sur ces deux machines, et le Falcon a passé
la sortie à 640 × 400 et 71 Hz. Les temps de bureau de ces deux lancements
restent à mesurer avec un critère commun.
TODO « Bancs libretro Mega STE, TT et Falcon ».

Sur le même Mac, le bureau Falcon030 sous EmuTOS avec 4 Mio de ST-RAM
annonce une borne d'état de 14 279 946 octets. Sur 60 mesures par opération
après 900 trames de démarrage, les médianes sont 4,69 ms par trame, 0,74 ms
par sauvegarde, 0,91 ms par reprise et 13,75 ms avec une trame d'anticipation.
L'essai utilise le frontend de banc, avec image et audio actifs, pendant une
compilation locale. Le coût d'un jeu et celui de l'interface RetroArch restent
à mesurer sur le Falcon.
TODO « Coût des états du Falcon dans RetroArch ». Cette borne précède sa réduction du 2027-01-01
(« Taille annoncée par le Falcon »).

### Vector Rally en course (STE) : trame face à hatariB

Sept passes alternées de 120 trames de *Vector Rally* v1.0, sur un Mac M1
avec 1 Mio, EmuTOS 256 Kio FR et une sortie de 320 × 200 à 50 Hz,
avec audio à 48 kHz. Les deux cœurs démarrent le même programme par
`#AUTO:A:\VRALLY.PRG` depuis la même image de disquette. Le banc reprend le
début de la première course avant chaque passe, maintient Espace pour
accélérer et vérifie que le HUD affiche un score qui progresse.

| Module | Médiane par trame | Min–max des médianes de passe |
|---|---:|---:|
| NeoST Release | 1,3074 ms | 1,3056–1,3253 ms |
| NeoST PGO+LTO avant le raccourci RAM | 1,0944 ms | 1,0792–1,1161 ms |
| NeoST PGO+LTO avec le raccourci RAM | 1,0441 ms | 1,0383–1,0599 ms |
| hatariB 1.1 en cycle exact | **0,7456 ms** | 0,7413–0,7467 ms |

Le raccourci coûte 4,6 % de moins sur cette course avec PGO+LTO. Il traite les
mots lus en ST-RAM ordinaire, dont les deux octets sont déjà validés par le
décodage rapide du bus. Le 68000 met toujours à jour le bus de données et
termine le cycle /UDS. Le profil de la course place la lecture de mots, la
fin de trame du Shifter et la synchronisation CPU en tête.
Les trois binaires NeoST donnent la même vidéo et le même PCM sur 150
trames de la course ainsi que des états identiques avant et après. Au
bureau GEM du ST, le même changement fait passer NeoST PGO+LTO de
0,6724 à 0,6670 ms sur sept passes de 600 trames.

Le disque du dépôt permet de rejouer le banc.

```sh
media=$(mktemp -d)
bsdtar -xf disks/VECRALLY-V.1.7z -C "$media"
python3 tools/libretro_game_bench.py "$media/VECRALLY/VECRALLY.ST" ./build-libretro/neost_libretro.dylib /chemin/vers/hatarib.dylib
```

#### Synchronisation CPU dans Vector Rally et Obsession

Après optimisation du Shifter, `NeostMoira::sync` cumulait 12 % de temps propre dans *Vector Rally* et 9 % dans
*Obsession*. La boucle d'arbitrage blitter sortie de `sync` fait gagner de 1 à 3 % sur les deux jeux. En course dans
*Vector Rally* sur STE, le raccourci de lecture RAM ramène NeoST PGO+LTO à 1,044 ms face à 0,746 ms pour hatariB
(même disquette ; tableau ci-dessus). Sans profil (cas du buildbot), le module est passé de 1,420 à 1,256 ms le
2026-12-31 ([mesure](PERFORMANCE.md#36-shifter--la-ligne-ordinaire-par-segments)). Au bureau stabilisé du ST 1 Mio,
le relevé du 2026-12-07 (« Trame et états au bureau ST : NeoST face à hatariB 1.1 ») donnait l'avantage à NeoST PGO+LTO. Reste à comparer
l'anticipation au bureau stabilisé et à mesurer le cœur `hatari` (TODO « Trame émulée : l'écart avec hatariB »).

Profil de cette course et d'*Obsession*, optimisations retenues (palette du re-rendu, arbitrage du blitter sorti
de `NeostMoira::sync`) : [PERFORMANCE](PERFORMANCE.md) ; récit et variantes écartées :
[archive](archive/LIBRETRO_MESURES_2026-12.md).

## Comparaison des cœurs libretro

Périmètre du relevé du 2026-12-07 : la gamme Atari ST, STE, TT et Falcon.
Les cœurs Hatari et hatariB figurent dans le [catalogue Libretro](https://docs.libretro.com/guides/core-list/).
Les colonnes concurrentes décrivent les fonctions annoncées et les essais de ce document.
[Guide Hatari](https://docs.libretro.com/library/hatari/) ·
[Guide hatariB](https://docs.libretro.com/library/hatarib/) ·
[Notes de hatariB 1.1](https://github.com/bbbradsmith/hatariB/releases/tag/1.1)

| Fonction | Hatari libretro | hatariB 1.1 | NeoST |
|---|---|---|---|
| Premier démarrage | TOS dans le dossier système | EmuTOS embarqué et TOS externe | EmuTOS embarqué adapté à la machine, en automatique : TOS Atari britannique installé pour un contenu, sinon EmuTOS en anglais |
| Choix de la machine, RAM et démarrage | Options et menu Hatari | Options de machine et RAM, directives M3U de démarrage | Modèle, ST-RAM et TT-RAM dans les options ou la M3U, autorun et repli de matériel, RAM ou TOS |
| Redémarrages et arrêt fatal du CPU | Redémarrage manuel dans le menu Hatari | Redémarrages assignables et redémarrage à froid après arrêt CPU réglable de 1 à 60 s | Redémarrages à chaud et à froid assignables, réglage de 1 à 60 s avec pas d'une seconde jusqu'à 25 s, choix d'un essai unique ou répété, adresse d'arrêt et reprise du délai avec l'état |
| ST-RAM et coprocesseur Mega STE | Réglages du menu Hatari | 256 Kio à 14 Mio selon le profil. Le MC68881 sélectionné en Mega STE ne répond pas au CIR dans le banc | 256 Kio, 2 Mio + 128 Kio et 2,5 Mio exposés en plus des autres tailles existantes. MC68881 périphérique du Mega STE, lecture du CIR et reprise vérifiées |
| Lecteurs A et B | A et B débranchables indépendamment dans les options | B débranchable, M3U et bascule du lecteur par un bouton | A et B débranchables indépendamment, choix de A par M3U, démarrage avec la disquette dans B si A est absent, sélection à chaud et états des deux tiroirs |
| Disquette suivante en B | Recherche d'une image sœur à l'insertion en A | Première paire d'une M3U au démarrage | Recherche à l'insertion et au démarrage parmi les médias chargés, séries lettrées et numérotées, protection de la sélection manuelle de B |
| Changement de média en pause | Navigateur de disquettes dans le menu Hatari | Liste de disquettes dans l'écran de pause | Page Disc Control à la manette avec libellés M3U, tiroirs A/B, sélection des CD SCSI ou ATAPI et reprise de la page avec l'état |
| Têtes des lecteurs | Nombre de têtes par lecteur | Réglage simple ou double face commun aux deux lecteurs | Réglage indépendant A/B. Un lecteur simple face ne lit que la face 0, même avec une image double face |
| Protection des disquettes | Réglage global avec détection des droits du fichier | Réglage global | Réglage global ou par lecteur à chaud, et languette par disquette dans une liste M3U |
| Cartouche | Menu Hatari | Cartouche installée dans le dossier système | Cartouche installée, contenu autonome, ou une cartouche et des images disque sur une même M3U, y compris dans un ZIP |
| Disquette de sauvegarde | Image à fournir dans le menu | Image vierge à télécharger ou image existante à fournir | Disquette FAT12 de 720 Kio créée par jeu et ajoutée à Disc Control sur demande |
| Images et archives | ST, MSA, DIM, STX, ZIP et IPF annoncés | ST/MSA/DIM/STX, ZIP/ZST/GZ, IPF et CTR via CAPSImg | ST/MSA/DIM/STX, ZIP/ZST/7z/GZ, IPF et CTR intégrés. CTR rejoue jusqu'à cinq tours par piste |
| Disques durs et CD | Disques durs via le menu | ACSI, SCSI, IDE et GEMDOS, un stockage permanent configurable | Deux emplacements permanents ACSI, SCSI, IDE ou GEMDOS, calques de disques dans les états, CD SCSI et ATAPI avec CD audio |
| États, anticipation et netplay | Anticipation refusée dans l'essai | Pris en charge | Reprises déterministes testées, y compris les disquettes protégées et les calques des disques durs |
| Entrées et clavier virtuel | Manette, souris et clavier | Clavier virtuel, mise en page manuelle, temporisations réglables, mode à frappe unique, remappage et coupure des entrées hôte | Clavier virtuel tactile, légendes du TOS courant, intégré ou installé, temporisations réglables et frappe unique, partage des touches entre sources, profils par jeu et remappage. Clavier et souris hôte désactivables indépendamment des ports netplay |
| Croix et sticks | Bascule joystick/souris sur la manette | Trois sources indépendantes sur quatre manettes, assignables au joystick, à la souris ou aux flèches | Trois sources indépendantes sur quatre manettes, plus positions WASD, pavé numérique et affectations par profil de jeu |
| Souris relative | Changement de vitesse à la manette | Vitesses hôte et stick séparées, zone morte dédiée, boutons de vitesse appliqués au mouvement cumulé | Sensibilités et zone morte indépendantes, trois courbes, réponse par axe ou radiale, boutons de vitesse limités à leur manette |
| Géométrie vidéo ST | Bordures activables. Correction d'aspect annoncée pour TT/Falcon | Niveaux de bordures, recadrages 240/270 lignes et doublement. Pixels carrés, moniteur Atari, téléviseurs NTSC et PAL, 4:3 | Recadrages fixes et doublement, plus cadrage adaptatif qui peut conserver une marge et l'élargir à l'overscan. Pixels carrés, moniteur, 4:3 fixe, téléviseurs NTSC/PAL fixes ou selon la cadence, correction de largeur CRT à chaud et shaders CRT/RF |
| Témoins de disquette | Option équivalente non annoncée dans le guide du cœur | Barre d'état ou témoin de disquette dans un coin | Voyants A et B via l'interface libretro et incrustation facultative qui distingue moteur, lecture, écriture et état des tiroirs |
| Compteurs de performance | Option équivalente non annoncée dans le guide du cœur | Barre d'état avec moyenne par trame et durée du dernier reset, de la sauvegarde et de la restauration | Incrustation facultative et page détaillée, moyenne et maximum des appels affichés et masqués séparés sur deux fenêtres glissantes, durées du reset et des opérations d'état |
| État de réveil vidéo ST | WS1 à WS4 ou aléatoire | WS1 à WS4 ou aléatoire | WS1 à WS4 ou aléatoire, valeur par liste M3U et contrôle de l'état à la reprise |
| Audio | Réglages du menu Hatari | Six débits entre 11,025 et 48 kHz et filtres réglables | Six débits plus 96 kHz, passe-bas et passe-haut à coupures indépendantes, bruits de lecteur et routage CD |
| MIDI | Interface MIDI frontend non annoncée dans le guide du cœur | Entrée et sortie frontend avec un interrupteur commun | Entrée et sortie frontend indépendantes, coupure de la sortie à chaud et câble interne MIDI OUT → IN isolé du frontend |
| Triches et succès | Intégration non annoncée | Intégrés | Triches et carte mémoire. Déclenchement local vérifié avec rcheevos. Aucun ensemble Atari ST publié dans le catalogue RetroAchievements |
| Livraison | Buildbot Libretro | Paquets Android, Pi, macOS, Linux et Windows | Zips Android ARM64, macOS, Linux x86_64 et ARM64, et Windows x86_64 bâtis par la CI du projet, non publiés ; `.gitlab-ci.yml` prêt pour le buildbot, jamais exécuté. Essais RetroArch par plateforme au TODO |

Dans le frontend de test macOS, Hatari (build du 2026-12-06) ne demande pas
l'interface MIDI à l'initialisation ni pendant les 350 premières trames avec
`diskA.st`. hatariB 1.1 la demande à l'initialisation et expose `hatarib_midi`.
NeoST la demande à l'initialisation et expose `neost_midi_in` et `neost_midi_out`.
Un PRG écrit et relit un octet avec le BIOS MIDI de l'Atari pour vérifier le
bouclage après restauration d'un état, avec et sans interface MIDI du frontend.

Les fonctions de NeoST citées dans le tableau sont décrites sous
[Fonctions du module et cas du banc](#fonctions-du-module-et-cas-du-banc) ; ne restent ici que les essais face aux
autres cœurs.

### Récupération après arrêt du CPU

Cartouche de diagnostic sur Mega STE, 1 Mio, EmuTOS 256 Kio FR. La cartouche
provoque une double faute de bus à chaque démarrage. Avec le délai réglé à
une seconde, hatariB 1.1 et NeoST en mode répété annoncent un redémarrage
aux appels libretro 62, 123 et 184 sur les 220 appels du banc. En mode
« Une fois », NeoST redémarre à l'appel 62 et affiche le PC `$FA0016`.
Le test automatisé sur ST vérifie aussi la reprise en cours de délai et le
comportement après `STOP`.

### Réglages de la souris relative

Sur ST avec EmuTOS 192 Kio FR, le banc relève le déplacement du curseur GEM sur
quatre trames. Zone morte à 0 %, stick droit à fond pour les deux premiers cas.
La souris physique reçoit quatre unités par trame pour les deux derniers cas.
Chaque essai commence avec le curseur au centre de l'écran.

| Entrée | hatariB 1.1 | NeoST avec réponse radiale |
|---|---:|---:|
| Stick à gauche | −39, 0 | −32, 0 |
| Stick en haut à gauche | −39, −39 | −22, −22 |
| Souris physique seule | +16, 0 | +16, 0 |
| Souris physique, bouton lent tenu sur la manette | +5, 0 | +16, 0 |

hatariB applique le bouton lent après la somme des mouvements. NeoST le fait
avant de sommer les sources. Le banc NeoST vérifie aussi le gain individuel des
deux manettes et la reprise exacte d'un mouvement fractionnaire après
chargement d'un état.
[Source hatariB 1.1](https://github.com/bbbradsmith/hatariB/blob/578dd54/core/core_input.c)

## Invariants : le cœur sans dépendance libretro

- **Le cœur reste sans dépendance libretro.** Aucun `#include "libretro.h"` hors de
  `src/libretro/`.
- **L'échange du cœur 68000 n'est pas concerné** : l'adaptateur parle à `Machine`, pas à
  Moira. La [porte d'échange](CPU_SWAP_GATE.md) n'a rien à apprendre de libretro ;
  le module se rebâtit après un échange, sans autre changement.
- **Rien de public** sur le futur cœur 68000 dans les notes du
  cœur libretro.
