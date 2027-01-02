# Changelog — NeoST

(c) 2026 VERHILLE Arnaud. Version courante : **0.8.1**.

Ce fichier garde ce qui n'est pas encore publié (« Après la 0.8.1 ») et la version courante, rangés par domaine.
Les versions closes et leurs chantiers datés sont archivés tels quels, une série par fichier, sous
`docs/archive/CHANGELOG_*.md` : l'index [Versions archivées](#versions-archivées) donne le lien de chacune.
Sauter à une section : `grep -n '^##' CHANGELOG.md` ; à une version close : `grep -n '^## [0-9]' docs/archive/CHANGELOG_*.md`.

- « NeoST gère-t-il X ? » → [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md) (inventaire par puce)
- « Que reste-t-il ? » → [`TODO.md`](TODO.md)

## Après la 0.8.1

- **Falcon, vidéo (2027-01-02)**. Dans *Enraged*, le rideau autour de la boule violette
  s’ouvre et se ferme progressivement. Le bas de l’image ne clignote plus une trame sur deux.

## 0.8.1 — Captures de disquettes, reprise des parties et corrections Falcon et TT (2027-01-02)

NeoST lit les captures SuperCard Pro et KryoFlux. Sur le bureau, la bibliothèque locale
permet de consulter ses roues et ses manuels pendant une partie. Le module libretro
retrouve plus souvent la bonne configuration à la reprise. Sur Falcon et TT,
plusieurs corrections du 68030 réduisent les attentes et les défauts d’affichage.

### Préparation des versions

- **Cohérence des versions (2027-01-01)**. Le contrôle vérifie la date, les fichiers obligatoires,
  les déclarations Android, les versions archivées et le format des sauvegardes annoncé aux utilisateurs.
  [100 cas synthétiques](docs/RELEASE.md#vérification-locale).

### Traces CPU

- **Comparaison NeoST et Hatari (2027-01-01)**. Un bloc de registres incomplet ne masque plus
  les exécutions horodatées suivantes. Le comparateur signale les horloges incohérentes et
  les périodes dominantes à égalité. [Options et 100 cas synthétiques](DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari).

### Comparaisons MIDI

- **Séquenceur (2027-01-01)**. Le comparateur contrôle l’horloge et les tolérances,
  accepte les valeurs aux bornes de tempo et de durée et distingue les transitions
  de pédale des renvois identiques. Une capture partielle tient compte du dernier
  octet reçu. [100 cas et essai Cubase Lite](docs/TEST_SOFTWARE.md#séquenceurs-midi--cubase-lite-joue-un-smf-2026-08-23).

### Rejeux de parties

- **Commandes NeoST et Hatari (2027-01-01)**. Le comparateur refuse les dates et les fenêtres
  invalides, les noms de captures ambigus et les entrées qui se chevauchent après décalage.
  [100 cas reproductibles](docs/HATARI_AUTOMATION.md#vérifier-les-commandes-de-comparaison).

- **Vroom Elite (2027-01-01)**. Les deux [tours sur STE](docs/TEST_SOFTWARE.md#vroom-ste--parcours-de-jeu-couverts)
  atteignent de nouveau « Lap 1 » depuis le reset sous TOS 1.62 et 2.06 UK. Les commandes ont été
  réenregistrées et les captures vérifiées sur les 285 lignes PAL. Les parcours de novembre restent en archive.

- **Verdicts (2027-01-01)**. Le banc refuse les résumés ambigus, les trames dupliquées et les empreintes de scène
  absentes ou mal formées. Un résumé illisible ne bloque plus les autres parties. Les parcours natifs montent
  des copies et exigent une capture neuve. [Banc de 100 cas](docs/TEST_SOFTWARE.md#contrôler-les-verdicts-de-rejeu).

### Banc de débit

- **Mesures (2027-01-01)**. Le banc monte des copies privées, vérifie les durées et le bilan vidéo et accepte les
  deux bornes de tolérance. Il conserve les facteurs sans arrondi dans le JSON et protège l’étalonnage en cas
  d’échec de la mise à jour. [Vérifications du banc](docs/PERFORMANCE.md#vérifier-le-banc-de-débit).

### Comparaison des captures

- **Son (2027-01-01)**. Le comparateur inclut le décalage maximal demandé et évite les faux décalages dus aux
  arrondis près de ±1. Chaque émulateur reçoit une copie temporaire de la disquette. Le sélecteur `--launch`
  écarte les pistes MSA incomplètes et les entrées de répertoire incohérentes.
  [Banc de 100 cas](docs/HATARI_AUTOMATION.md#comparaison-des-enveloppes-sonores).

- **Étalons pixel (2027-01-01)**. Le comparateur refuse les PNG concaténés, les palettes incohérentes et les blocs
  critiques mal ordonnés. Il borne la décompression à la taille attendue, avec un octet pour détecter un excédent.
  L’API Python refuse les rectangles vides ou négatifs et conserve les tolérances fournies par un générateur.
  [Banc de 100 cas](docs/TEST_SOFTWARE.md#provenance-des-références--diff-par-ligne-p2).

### Débogueur headless

- **Pont MCP (2027-01-01)**. Le pont contrôle les arguments des 23 outils avant exécution. Un démarrage raté conserve
  la machine précédente et ses états. Le délai de lancement inclut la dernière trame demandée. Une lecture mémoire
  par symbole ne confond plus son adresse avec un second nom. [Banc et protocole](docs/SERVER.md#12-serveur-mcp--toolsneost_mcppy).

- **Serveur (2027-01-01)**. `watch` donne priorité au symbole chargé, refuse un type vide et vérifie les plages avant
  masquage. Un identifiant trop grand ne supprime plus un autre point d’arrêt. Le serveur refuse les caractères de
  contrôle dans les commandes, sauf la tabulation et la fin de ligne, et réserve les noms des champs d’arrêt aux
  réponses du débogueur. [Protocole et 100 cas limites](docs/SERVER.md#nombres).

### Falcon et TT

- **Falcon et TT, cache de données du 68030 (2026-12-31)**. Le cache garde aussi les données lues relativement au PC et distingue leur code
  de fonction, comme le décrit le manuel de Motorola. Le sol de la scène 3D d'Enraged ne clignote plus au noir sous EmuTOS.
  [Étude](docs/CASE_STUDIES.md#démos-falcon-et-tt--verdicts-titre-par-titre).
- **Falcon et TT, vitesse du 68030 (2026-12-31)**. Une instruction qui suit une copie de mémoire à mémoire peut commencer pendant
  l'écriture, et une écriture longue peut recouvrir plusieurs instructions. La copie de NemBench tombe juste sur le Falcon : 3,336 Mo/s.
  Enraged ne reste plus blanc plus de deux minutes : trop lente, la démo manquait un repère de sa musique et attendait qu'il revienne.
  [Mesures](docs/PERFORMANCE.md#recouvrement-des-instructions-du-68030).
- **Falcon, écran plus large que `$FF8210` (2026-12-31)**. Quand HDE prolonge l'affichage au-delà de cette largeur, le VIDEL lit la suite
  de la mémoire au lieu de peindre la bordure. Les motifs d'Enraged couvrent tout l'écran, comme sur un vrai Falcon.
- **Falcon, TOS 4.04 avec disquette (2026-12-31)**. L'angle du disque à la mise sous tension change sur le Falcon : l'ancien faisait
  tomber le démarrage à 4 Mo et RGB sur une course du TOS, et la machine s'arrêtait.
- **Falcon et TT, adressage indexé (2027-01-01)**. Après un premier adressage au format complet, chaque LEA ou MOVEM indexé court coûtait
  deux horloges de trop. Il suit maintenant le tableau du manuel du 68030. Une reprise d'état le révélait : la partie reprise
  n'avançait pas comme la partie d'un trait.
- **Falcon, son après une reprise d'état (2027-01-01)**. Le filtre du casque repartait de zéro à chaque reprise, donc à chaque trame d'un
  retour arrière. Il est maintenant dans l'état (format 116).
- **Falcon, état refusé pendant un changement de mode (2027-01-01)**. Une trame finie plus tôt que son image était prise pour un état abîmé :
  Yepyha, Lost Blubb et Plasma ne pouvaient pas être sauvés à ces trames.

- **TT, registre de contrôle du DMA SCSI (2027-01-01)**. Une écriture de `$FF8715` n'efface plus les bits « compte nul » et « erreur de
  bus » ni leur interruption : seule une lecture le fait. Un compteur mis à zéro par le programme, DMA armé, lève aussi le premier,
  sur les DMA du SCSI et du SCC. [Détail et sources](docs/TT_BRINGUP.md#registre-de-contrôle-du-dmac-et-cibles-multiples).

### Disquettes et documents

- **KryoFlux STREAM**. Sur le bureau, ouvrir la première piste de la série. NeoST
  lit jusqu’à cinq tours complets par piste et conserve les écritures à part.
- **Roues et manuels**. Le menu *Cheats → Code wheel → Library* affiche les documents locaux
  du dossier `wheels/`. Le survol agrandit la partie de la page ou de la roue sous le pointeur.

- **Lancement automatique (2027-01-01)**. Le catalogue FAT12 ignore le remplissage de la racine et
  reconnaît aussi les noms écrits en minuscules. Une directive `#Z` mal formée ou lue dans un fichier
  de configuration incomplet ne décide plus du programme à lancer.

- **Chargement des captures et des roues (2027-01-01)**. NeoST accepte les tables SCP courtes et vérifie
  que les données des tours ne se chevauchent pas. Il signale les index KryoFlux incohérents et les doublons
  de disquettes dans une archive. Pour les roues, il indique la ligne des champs TSV mal encodés.

- **Images SCP (2027-01-01)**. NeoST lit les captures de flux SuperCard Pro, sur le bureau, dans la page web, sous Android et dans le
  module libretro, seules ou dans une archive. Les disques protégés gardent leurs secteurs hors norme, et chaque tour capturé est
  relu tel quel. La capture n'est jamais modifiée : les sauvegardes vont dans un fichier `.wd1772`.
  [Détail et limites](docs/IMPLEMENTED.md#formats-dimage-st-msa-dim-stx-ipf-ctr-scp-stt).

### Libretro

- **Libretro, toucher et reprise d'état (2026-12-31)**. Le toucher se convertit avec un cadre déduit de la machine émulée, et non plus avec
  celui de la dernière image montrée, absent de l'état. Après un retour en arrière ou l'arrivée d'un invité, le pointeur GEM pouvait
  tomber à côté et les deux joueurs divergeaient. Cas `state_touch_framing`.
- **Libretro, jeu en réseau (2026-12-31)**. Deux joueurs synchrones produisent maintenant le même état, à l'octet et en taille. L'état
  portait le chemin des sauvegardes de chacun : RetroArch, qui compare l'empreinte de l'état entier, ne pouvait pas voir que les deux
  parties allaient ensemble. Le chemin s'écrit « /neost », et un état partagé ne contient plus le nom de ce dossier. Le format ne change
  pas. Après un redémarrage automatique (autre machine, plus de mémoire, autre TOS), l'horloge continue au lieu de relire l'ordinateur.
  Cas `netplay_state_identical` et `netplay_restart_clock` ; dans deux vrais RetroArch, `tools/retroarch_netplay.py`.
- **Libretro, musique pendant un chargement (2027-01-01)**. Le chargement accéléré ne raccourcit plus que les attentes muettes. Une démo
  ou un jeu qui charge derrière sa musique la jouait jusqu'à huit fois trop vite, son animation avec. Cas `fast_floppy_music`.
- **Libretro, état d'un jeu passé seul sur une autre machine (2027-01-01)**. Relancer un tel jeu puis charger aussitôt son état échouait :
  la machine de l'état est maintenant reconstruite, si les options qui diffèrent sont en automatique. Sinon, le refus nomme la machine et
  la mémoire à choisir. Cas `state_after_auto_restart`.
- **Libretro, programmes sous un TOS Atari (2027-01-01)**. Le démarrage accéléré couvre aussi l'attente d'un lecteur vide et la barre
  du disque dur des TOS 2.06 et 3.06 : d'un programme à son premier écran, 35 → 5 s sur ST, 84 → 11 s sur Mega STE, plus de
  100 → 14 s sur TT, 32 → 5 s sur Falcon.
- **Libretro, TOS automatique toujours en anglais (2027-01-01)**. Un jeu prend le TOS Atari britannique s'il est installé, sinon EmuTOS en anglais ; le
  bureau sans contenu démarre sous EmuTOS. Un dossier complet donnait le TOS allemand. Une disquette qui ne démarre pas sous EmuTOS essaie un TOS Atari.
- **Libretro, jeux lancés par AUTO (2027-01-01)**. Un jeu qui tournait passait pour un échec sous EmuTOS : deux redémarrages, puis 60 Hz
  (*Bruce Lee*, *Pipe Dream*, *Cybernoid II*). Le bureau se reconnaît maintenant au programme courant du GEMDOS. Un contenu qui plante sous EmuTOS dans sa première minute essaie le TOS Atari installé, quel que soit son pays.
- **Disquettes qui nomment leur programme (2027-01-01)**. Le module libretro lit la ligne `#Z` de `DESKTOP.INF`, qu'EmuTOS et les TOS d'avant 1.04
  ignorent : *James Pond II* (pirate) s'arrêtait au bureau sous EmuTOS.
- **Libretro, mémoire automatique (2027-01-01)**. Un programme trop gros pour 1 Mo, d'après son en-tête, démarre avec 4 Mo au lieu de
  revenir au bureau.
- **Libretro sous Linux (2027-01-01)**. Le module est optimisé à l'édition de liens avec GCC : 9 à 19 % de calcul en moins par trame sur
  x86_64, 9 à 11 % sur ARM. Il démarre dans RetroArch 1.18 sous Ubuntu, à chaque modification de l'atelier « Libretro Linux ».
- **Libretro, vitesse de l'accélération (2027-01-01)**. Nouvelle option « Fast boot and loading speed » : 2, 4 ou 8 trames de l'Atari
  par trame de l'hôte (8 par défaut, comme avant). À baisser sur un ordinateur lent si un chargement saccade ou si le son craque.
- **Libretro, retour arrière du Falcon (2027-01-01)**. Un état annonce 8,2 Mo au lieu de 14,3 : il ne réserve plus la plus grande image que
  les registres du VIDEL permettent. RetroArch garde toujours libre la taille d'un état dans son tampon de retour arrière (20 Mo par défaut).
- **Libretro, bruits du lecteur pendant un chargement accéléré (2027-01-01)**. Le lecteur semblait tourner jusqu'à huit fois trop vite :
  les bruits de huit trames de l'Atari sortaient dans une seule. Il garde maintenant la cadence d'un vrai, un tic et un mouvement de tête
  par tour au plus ; le chargement reste aussi rapide. Signalé sous Batocera. Cas `drive_sound_fast_floppy`.
- **Libretro sous Windows (2027-01-01)**. Le chemin des sauvegardes restait dans l'état quand Windows mélangeait « / » et « \ », et les
  dossiers d'une archive prenaient la date du jour. Trouvé et confirmé par la CI.
- **Libretro, vitesse (2026-12-31)**. *Vector Rally* en course sur STE : 1,420 → 1,256 ms par trame émulée (−11,5 %) sans profil de
  compilation. Le Shifter remplit les lignes ordinaires par segments (toutes les versions en profitent), et le module est optimisé à
  l'édition de liens avec Clang. Mêmes images. [Mesures des segments](docs/PERFORMANCE.md#36-shifter--la-ligne-ordinaire-par-segments) ·
  [mesures de l'édition de liens](docs/PERFORMANCE.md#pgo-et-lto-du-module-libretro).
- **Libretro, profil de compilation (2026-12-31)**. Le module avec profil (paquets macOS) s'entraîne aussi sur des démos TT et Falcon :
  7 à 10 % de temps en moins sur quatre démos Falcon, dont *Beams*, absente de l'entraînement.
- **Libretro, mémoire automatique du Falcon (2026-12-31)**. Le Falcon démarre avec 4 Mo, comme celui du bureau, et non plus 1 Mo : trop
  peu pour *Sonolumineszenz* et *Electric Night*. Un état Falcon pris avec l'ancien réglage automatique demande l'option Mémoire sur 1 Mo.
  Cas `ram_auto_by_machine`.
- **Libretro, retour arrière du TT (2026-12-31)**. La taille d'état annoncée au chargement réserve l'image du TT. Elle grandissait au
  démarrage, et RetroArch cessait alors d'enregistrer. Cas `tt_state_size`.

### Libretro : détail des entrées du 2026-12-31 et du 2027-01-01

Récit retiré de [`docs/LIBRETRO.md`](docs/LIBRETRO.md), qui ne garde que la règle en vigueur, le symbole et le cas du banc.
Il complète les entrées de la section précédente.

- **États identiques entre joueurs** (2026-12-31) : RetroArch 1.22.2 compare l'empreinte de l'état entier
  (`network/netplay/netplay_frontend.c:3227-3249`). Si la première diffère, il cesse de contrôler ; reçue après la trame, il redemande
  l'état complet à chaque contrôle (`:5990`). Un état hors du conteneur « NETPLAY » et d'une autre taille est refusé (`:6131`). À émulation
  identique, 12 octets différaient : le chemin de la copie privée et son CRC. Ce chemin s'écrit « /neost/… » (`util/StatePath.hpp`,
  `Machine::setStatePathBase`) ; la reprise passe par `resolveForeignDisk` et `GemdosHd::stateRebase`, comme avant. La borne de
  `retro_serialize_size` se fixe à la fin du chargement et réserve l'image du TT, comme celle du VIDEL. Relevé : mêmes octets sur
  400 trames jouées, invité lancé 3 s après l'hôte, horloge de l'ordinateur, sur les six machines. Limites : une disquette montée
  hors du dossier de sauvegardes garde son chemin ; un C: sous Windows garde ses « \ ». Cas `netplay_state_identical`
  et `tt_state_size` (l'ancien module échoue aux deux).
  **Dans RetroArch 1.22.2** (macOS, 2026-12-31), `tools/retroarch_netplay.py` fait jouer deux instances sur 127.0.0.1, compte
  les contrôles et en fausse un exprès. Avec l'ancien module, l'hôte renvoyait l'état complet (~94 Ko) à chaque contrôle : 10 fois
  sur 11. Avec le nouveau : aucune fois sur 11, et le contrôle faussé est bien relevé. Même résultat sur ST, TT et Falcon.
- **Horloge à travers un redémarrage automatique** (2026-12-31) : la machine reconstruite reprend l'heure de la
  précédente (`Machine::continueClocksOf` : RTC et UltraSatan). Elle relisait l'ordinateur : deux joueurs qui
  redémarrent à la même trame, mais pas au même instant, n'avaient plus le même état. Un nouveau contenu part toujours
  de l'heure de l'ordinateur. Cas `netplay_restart_clock` (l'ancien module échoue).
- **Dates d'une archive montée en C:** (2026-12-31) : chaque fichier extrait prend la date de l'archive
  (`neost::archive::UnpackedDates`), un dossier sans date celle de son contenu le plus récent. La date du
  jour passait par Fsfirst dans la RAM de l'Atari, différente chez chaque joueur (constat : `TK505.ZIP`,
  un octet à la trame 279). Un `.7z` date en temps universel, lu tel quel pour ne pas dépendre du fuseau.
  Limite : une archive déjà extraite par un module antérieur garde ses dates. Cas `zip_program_dates`.
- **Repli sur un TOS Atari** : depuis le 2027-01-01, un contenu qui plante sous EmuTOS dans ses 3000 premières trames
  (`$380`, ou 68000 arrêté) redémarre aussi avec un TOS Atari installé, quel que soit son pays. Cas `tos_fallback_running`,
  `tos_fallback_crash`.
- **Le démarrage accéléré** couvre, depuis le 2027-01-01, les attentes d'un TOS Atari sans disquette : une commande en
  cours sur un lecteur vide (`tosWaitsEmptyDrive`) et, lecteur A vide, tout ce qui précède le premier programme
  (`tosBeforeFirstProgram` : la barre du disque dur de TOS 2.06 et 3.06). Le 68000 doit être dans la ROM et la machine
  muette ; le premier test lit la page de base courante du GEMDOS ([C] en-tête du TOS, +$28). Cas `fast_boot_empty_drive`
  (TOS Atari de l'utilisateur, sauté en CI). À vitesse exacte, ces attentes durent 35 s sous TOS 1.04 et 84 s sous TOS 2.06.
- **Le chargement accéléré** d'une disquette reste gardé par le cas `fast_floppy_idle`. Depuis le 2027-01-01, seules les
  attentes **muettes** sont raccourcies (`machineSounds`) : une démo qui charge derrière sa musique la jouait huit fois trop
  vite, son animation avec. Un son du YM, du DMA ou du crossbar rend la vitesse exacte, jusqu'à une seconde de silence ; ce
  compte voyage dans l'état (bloc `LRHOST1`, octet jusque-là nul). Cas `fast_floppy_music`.
- **Mémoire automatique** : depuis le 2027-01-01, un programme dont l'en-tête (texte, données, BSS) ne tient pas dans cette
  mémoire reçoit 4 Mo dès le départ (`ramForProgram`, cas `ram_program_header`).
- **Machine reconstruite d'après un état** (cas `netplay_join_after_restart`, `netplay_join_after_tos_fallback`). Depuis le
  2027-01-01, un joueur seul aussi : il relance un jeu passé en STE et recharge aussitôt son état, ou RetroArch le fait à
  l'ouverture ; l'état était refusé (cas `state_after_auto_restart`). Si l'état est refusé quand même, la partie en cours
  revient — après contrôle du CRC de l'état, de la taille de RAM et de la ROM, sans quoi rien n'est touché.

### Disques et page web

- **Dates d'un programme zippé (2026-12-31)**. Les fichiers et dossiers montés en C: depuis un `.zip` ou un `.7z` gardent la date de
  l'archive au lieu du jour de l'extraction. GEMDOS la copie en mémoire : deux joueurs en réseau n'avaient pas la même RAM. Les archives
  déjà extraites gardent leurs dates. Cas `zip_program_dates`.
- **Version web (2026-12-31)**. La NeoST Megademo quitte la liste. Elle reste dans les paquets bureau.

## Versions archivées

Chaque version close est gardée telle quelle, avec ses chantiers datés, dans l'archive de sa série.
`tools/check_release.py` lit ces archives : cet index et leurs titres « ## x.y.z » doivent nommer les mêmes versions.

- [`docs/archive/CHANGELOG_0.8.md`](docs/archive/CHANGELOG_0.8.md) — 0.8.0 du 2026-12-30.
- [`docs/archive/CHANGELOG_0.7.md`](docs/archive/CHANGELOG_0.7.md) : 0.7.9 à 0.7.0, entrées du 2026-12-20 au 2026-11-15 ;
- [`docs/archive/CHANGELOG_0.6.md`](docs/archive/CHANGELOG_0.6.md) : 0.6.5 à 0.6, entrées du 2026-11-13 au 2026-08-25 ;
- [`docs/archive/CHANGELOG_0.5_et_avant.md`](docs/archive/CHANGELOG_0.5_et_avant.md) : 0.5.4 à 0.5, entrées du 2026-08-23 au 2026-06-15.

| Version | Date | Titre |
| --- | --- | --- |
| [0.8.0](docs/archive/CHANGELOG_0.8.md#080--mesures-de-vrais-atari--falcon-mega-ste-et-68000-2026-12-30) | 2026-12-30 | Mesures de vrais Atari, Falcon, Mega STE et 68000 |
| [0.7.9](docs/archive/CHANGELOG_0.7.md#079--débogueur-complet-paint-editor-workstation-en-un-clic-serveur-mcp-2026-12-20) | 2026-12-20 | Débogueur complet, Paint editor, Workstation en un clic, serveur MCP |
| [0.7.8](docs/archive/CHANGELOG_0.7.md#078--megademo--page-web-légère-et-tactile-wakestate-du-st-au-choix-2026-12-17) | 2026-12-17 | MegaDemo : page web légère et tactile, wakestate du ST au choix |
| [0.7.7](docs/archive/CHANGELOG_0.7.md#077--neost-workstation-et-audio-ste-2026-12-14) | 2026-12-14 | NeoST Workstation et audio STE |
| [0.7.6](docs/archive/CHANGELOG_0.7.md#076--falcon-au-débit-du-fer-bibliothèque-des-médias-disquettes-steem-stt-2026-12-13) | 2026-12-13 | Falcon au débit du fer, bibliothèque des médias, disquettes Steem STT |
| [0.7.5](docs/archive/CHANGELOG_0.7.md#075--tt030-et-falcon030-de-plein-droit-modèles-en-un-clic-linuxm68k-2026-12-09) | 2026-12-09 | TT030 et Falcon030 de plein droit, modèles en un clic, Linux/m68k |
| [0.7.2](docs/archive/CHANGELOG_0.7.md#072--falcon-à-68040-expérimental-robustesse-face-aux-entrées-hostiles-2026-12-08) | 2026-12-08 | Falcon à 68040 expérimental, robustesse face aux entrées hostiles |
| [0.7.1](docs/archive/CHANGELOG_0.7.md#071--puces-du-tt030-et-du-falcon030-toujours-expérimentaux-2026-12-05) | 2026-12-05 | puces du TT030 et du Falcon030, toujours expérimentaux |
| [0.7.0](docs/archive/CHANGELOG_0.7.md#070--nouveau-cœur-68000-tt030-expérimental-et-falcon030-en-alpha-2026-11-29) | 2026-11-29 | nouveau cœur 68000, TT030 expérimental et Falcon030 en alpha |
| [0.6.5](docs/archive/CHANGELOG_0.6.md#065--la-dernière-sur-le-moira-de-neost-2026-11-13) | 2026-11-13 | la dernière sur le Moira de NeoST |
| [0.6.4](docs/archive/CHANGELOG_0.6.md#064--un-filet-avant-le-nouveau-cœur-2026-11-11) | 2026-11-11 | un filet avant le nouveau cœur |
| [0.6.3](docs/archive/CHANGELOG_0.6.md#063--usb-du-netusbee-et-réseau-intégré-2026-11-10) | 2026-11-10 | USB du NetUSBee et réseau intégré |
| [0.6.2](docs/archive/CHANGELOG_0.6.md#062--plus-près-du-silicium-2026-10-20) | 2026-10-20 | plus près du silicium |
| [0.6.1](docs/archive/CHANGELOG_0.6.md#061--vos-réglages-restent-en-place-2026-09-02) | 2026-09-02 | vos réglages restent en place |
| [0.6](docs/archive/CHANGELOG_0.6.md#06--le-megaste-au-banc-le-studio-midi-un-paquet-100--libre-2026-09-01) | 2026-09-01 | le MegaSTE au banc, le studio MIDI, un paquet 100 % libre |
| [0.5.4](docs/archive/CHANGELOG_0.5_et_avant.md#054--dongles-ports-midi-vérifié-2026-08-23) | 2026-08-23 | dongles, ports, MIDI vérifié |
| [0.5.2](docs/archive/CHANGELOG_0.5_et_avant.md#052--la-051-mais-réellement-livrée-2026-08-10) | 2026-08-10 | la 0.5.1, mais réellement livrée |
| [0.5.1](docs/archive/CHANGELOG_0.5_et_avant.md#051--windows-et-le-vrai-paquet-pi-400-2026-08-10) | 2026-08-10 | Windows, et le vrai paquet Pi 400 |
| [0.5](docs/archive/CHANGELOG_0.5_et_avant.md#05--newborn---première-release-taguée-2026-08-10) | 2026-08-10 | « Newborn » — première release taguée |

## Numéros de version sautés

Cette section existe pour qu'un trou dans la numérotation ne soit jamais SILENCIEUX —
`tools/check_release.py` échoue tant qu'un numéro sauté n'y figure pas.

- **0.5.3 — jamais utilisée.** Le bump du 2026-08-23 (`dec5929`, « Version 0.5.4 ») est
  passé directement de 0.5.2 à 0.5.4 : aucun tag, aucune entrée de CHANGELOG, aucun
  artefact publié sous ce numéro. **La raison du saut n'est pas consignée** et elle
  n'est pas reconstituable depuis l'historique — on l'écrit tel quel plutôt que
  d'inventer une explication.
- **0.7.3 et 0.7.4 — jamais publiées (2026-12-09).** La 0.7.3 a été préparée
  (`3f34e4a3`, « Préparer la version 0.7.3 ») mais jamais taguée : le job macOS des
  Artefacts attendait un runner. Le même soir, la correction des démos Falcon (aspect des
  lignes doublées, autozoom, défilement et double tampon du VIDEL, Beams) a élargi la
  version, et l'auteur a choisi de passer directement à 0.7.5 « vu le niveau
  d'amélioration ». Aucun tag, aucun paquet publié sous 0.7.3 ni 0.7.4.
