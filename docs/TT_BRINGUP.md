# Atari TT030

Modèle et sources du TT030 par sous-système : amorçage (TOS 3.06, EmuTOS), frontends, reprise d’état, vidéo,
plan mémoire, cycles de bus du 68030, MFP et RTC, son DMA, cartouches de mesure, disquette, SCC (DMA, ports
série, LAN SDLC), SCSI et CD-ROM, systèmes réels, coprocesseur.
Les sections donnent la recette de leur banc (`run_tt_*` pour la plupart) et leurs incertitudes de grade F. À ouvrir avant de toucher
`io/Tt*`, `Scc`, `Scu.hpp` ou le chemin TT de `core/Cpu68k`. Le profil amorce TOS 3.06 UK et DE jusqu’au
bureau GEM sur moniteur VGA ou ECL ; modèle et mémoire se choisissent dans chaque frontend
(§ [Frontends et paquets](#frontends-et-paquets)). Le 68030 et la carte mère TT se vérifient ensemble : les
bancs autonomes de Moira couvrent le cœur et sa MMU sans exercer la carte mère
([épingle et patches du cœur](../extern/moira/NEOST_VENDOR.md)).

## ROM TOS 3.06, tailles de ST-RAM et de TT-RAM

Les exemplaires privés `roms/tos306uk.img` et `roms/tos306de.img` du poste
de développement ont chacun 524 288 octets. Le champ de version du
premier vaut `$0306` et son en-tête indique une base ROM à `$00E00000`.
Ces ROM restent hors Git. Utiliser un dump provenant de sa propre machine.

Avec `neost-headless`, lancer le profil TT avec
4 Mio de ST-RAM pour reproduire le relevé local. Atari décrit une capacité
de base de 2 Mio (§ II.4).

```sh
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --no-disk \
  --frames 1800 --screenshot /tmp/neost-tt.ppm
```

Le headless accepte les tailles de ST-RAM `2m`, `4m` et `10m`. La carte
de 8 Mio complète les 2 Mio de la carte mère (§ 2.2.4 du manuel de maintenance).
La clé de configuration `tt_ram`, l’option `--tt-ram` et l’option `neost_tt_ram` du cœur
libretro partagent une grammaire (`parseTtRamMiB`) : `0`, `4m` ou `16m` (cartes d’Atari), ou
tout multiple de 4 Mio jusqu’à `1024m` : cartes de tiers ([D] Hatari), dont les 256 Mio de
la carte Storm (notice « Storm & Thunder info », deux barrettes EDO de 128 Mio). Elegant
Machinery (Evolution) en exige plus de 16. La page Memory du GUI propose 32 à 1 024 Mio (une
autre taille lue dans `neost.cfg` garde son bouton) ; libretro, 32 à 1 024 Mio par puissances
de deux ; Android, 32 à 1 024 Mio aussi (`kTtFastRamMiB`, `src/android/AndroidRoms.hpp`) ; le web,
`?ttram=0|Nm` jusqu’à 256 Mio (`kWebTtRamMaxMiB`, `src/web/main_web.cpp`). Avec 32 Mio sous TOS 3.06 UK,
le test mémoire affiche « TT RAM 32768 KB », `ramtop` vaut `$03000000` et la barre d’état du GUI
« 2 MB + 32 MB TT ». Pour diagnostiquer un arrêt, borner la trace à une trame.

```sh
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --no-disk \
  --frames 90 --trace-from 89 --trace /tmp/neost-tt.trace --regs --irq
```

Pour relever un amorçage, garder le journal, la dernière image et, au
besoin, la trace d’instructions. Noter le SHA de NeoST, la région de la ROM
et la mémoire configurée. Le journal doit identifier le profil TT et le
68030. L’image et la trace permettent de distinguer un bureau GEM atteint d’un
arrêt plus tôt dans le démarrage.

## Amorçage avec TOS 3.06

TOS 3.06 UK avec 4 Mio de ST-RAM atteint l’initialisation du MFP et renseigne
les cookies `_CPU=30`, `_MCH=$00020000` et `_VDO=$00020000`. Avec
`--tt-ram 4m`, la ROM inscrit `ramtop=$01400000` et `ramvalid=$1357BD13`.
Sans disquette et sans TT-RAM, la capture à 1 800 trames montre le logo
Atari et le message « Memory Test Complete. » avec 4 096 Kio de ST-RAM.

Après 7 500 trames sans disque, le bureau GEM affiche les menus et les
icônes en ST basse. La sortie active VGA de ce mode mesure 320 × 200 pixels.
Les deux essais utilisent TOS 3.06 sans modification.

| ROM | ST-RAM | TT-RAM |
| --- | ---: | ---: |
| UK | 4 Mio | 4 Mio |
| DE | 2 Mio | 0 |

```sh
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --tt-ram 4m \
  --no-disk --frames 7500 --screenshot /tmp/neost-tt-uk-gem.ppm
./build/neost-headless roms/tos306de.img --machine tt --mem 2m --tt-ram 0 \
  --no-disk --frames 7500 --screenshot /tmp/neost-tt-de-gem.ppm
```

Sur la ROM UK, un appui sur Espace à la trame 800 abrège l’attente de
démarrage. La séquence souris injectée à la trame 3 300 déroule le menu
`Desk`. L’entrée `Desktop Info...` est visible à la trame 3 450.

```sh
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --tt-ram 4m \
  --no-disk --frames 3450 --key-hold 5 --scancode-at 800 39 \
  --mouse-at 3300 UUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUULLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLL........RRRR \
  --screenshot /tmp/neost-tt-uk-desk.ppm
```

L’amorçage exerce l’autovecteur vidéo de niveau 2, les interruptions MFP,
le cache de données et la PMMU du 68030. Les parcours de tables de la PMMU par cycles physiques
superviseur et l’allocation sur écriture partielle du cache de données sont décrits avec le cœur :
[Détails et tests du cœur Moira](../extern/moira/NEOST_VENDOR.md)

Le selftest `testTtMmu030` rejoue sur la carte TT deux cas relevés par Hatari
(commits ceb05b1d et 19c24878). Une lecture utilisateur de `$0`, zone superviseur,
est complétée par le gestionnaire qui efface DF et fournit la donnée. Une sonde
du VME par une page traduite empile l’adresse logique, et PTESTR la retrouve.

## Amorçage avec EmuTOS

La ROM libre EmuTOS 1.4 `etos512us.img` (512 Kio) atteint le bureau GEM
en TT-medium à la trame 3 300, avec 4 Mio de ST-RAM et 4 Mio de TT-RAM.
Elle est versionnée dans `roms/`, avec `etos512fr.img`, tirées de l’archive 512 Kio
publiée par EmuTOS.
[EmuTOS 1.4, archive 512 Kio](https://sourceforge.net/projects/emutos/files/emutos/1.4/emutos-512k-1.4.zip/download)

```sh
./build/neost-headless roms/etos512us.img --machine tt --mem 4m --tt-ram 4m \
  --no-disk --frames 3300 --screenshot /tmp/neost-tt-emutos.ppm
python3 tools/run_tt_boot.py emutos
```

Le second essai génère une disquette FAT12 de 720 Kio. EmuTOS charge
et exécute `AUTO/PROBE.PRG` depuis A:, puis affiche le bureau à
640 × 480. Le banc contrôle le témoin `EMUT` en ST-RAM et la bande
des menus. SHA-256 de la ROM testée
`167f5f148419a684a3646519ef12cd7be00e1a35e10040358184f4d471e27da9`.

## Frontends et paquets

Chaque frontend propose le TT030 avec l’EmuTOS 512 Kio embarqué (`etos512us.img`, `etos512fr.img`, GPL).
Ce qui est fait, par frontend : [IMPLEMENTED](IMPLEMENTED.md), « TT030 et Falcon030 sur tous les frontends ».

- **Android** : entrées « EmuTOS 512K US/FR - TT030 » de la page ROM, réglages et page DRIVES
  ([README du paquet](../packaging/android/README.md#réglages-du-tt030-et-du-falcon030)).
- **Web** : `?machine=tt`, `?ttram=0|Nm`, bouton *Screen* pour le moniteur mono, *Hard disk image…* (SCSI 0) et
  *CD image…* (SCSI 6) ; réglages détaillés dans l’entrée d’IMPLEMENTED citée ci-dessus, construction de la page :
  [DEV § WebAssembly](../DEV.md#webassembly--construire-et-servir).
- **libretro** : [machines et contenus](LIBRETRO.md#machines-et-contenus-tt-falcon-m3u-cd-archives-gemdos).
- **Borne** : `machine=tt` dans `neost.cfg` ([KIOSK.md](KIOSK.md#tt030-et-falcon030)).
- **Débogage** : fenêtres *Chips* et CPU 68030 du GUI ; headless `--inspect-at N VUES` et `--translate HEX`
  ([DEV.md](../DEV.md#débogage-headless-loutil-n1)).

Le quartz est partout celui du headless : `resolveQuartz` impose l’oscillateur unique de
32,215905 MHz.

## Sauvegarde et vérification de la reprise

Le TT sauvegarde les registres 68030 et 68882, les caches, les entrées
de traduction de la PMMU, les deux RAM, les périphériques et l’image.
La configuration mémoire et l’empreinte de la ROM sont contrôlées avant
la restauration. Pour reprendre un bureau, relancer le même profil avec
`--load-state` et le chemin fourni à `--save-state`. Le retour arrière est
refusé tant qu’un disque SCSI est monté : l’état ne revient pas sur les secteurs
écrits dans l’image (même règle que l’ACSI et les disques du Falcon).

Le palier complet lance `tools/run_tt_boot.py` pour les bureaux UK et DE,
TT-medium, TT-low et TT-high, ainsi que pour la lecture d’une disquette HD. Le scénario UK ouvre le menu Desk puis
compare un parcours de trois trames à une reprise en cours de parcours,
dans un nouveau processus. L’état entier, le PPM et la trace d’instructions
datée avec les vecteurs d’interruption doivent coïncider à l’octet.
Le même banc lance un PRG depuis un dossier GEMDOS
hôte et vérifie que le 68030 l’exécute dans les 4 Mio de TT-RAM. Le scénario
ECL vérifie également les limites de mémoire déclarées par TOS avec les cartes
10 Mio ST + 16 Mio TT.

## Vidéo du TT : modes, palette et balayage

Le mode 4 du registre `$FF8262` produit une image de 640 × 480 pixels
à quatre plans ([B] *TT030 Hardware Reference Manual*, § III.8.1, p. PDF 17, et § V, p. PDF 24 :
« 100 640x480x4 », banque dans les quatre bits bas du registre). NeoST décode les 153 600 octets de ST-RAM pendant le balayage,
à partir de la base vidéo, et utilise une banque de 16 couleurs 0RGB
choisie par l’octet `$FF8263`. L’interface graphique et les captures headless
lisent la même image. Le test synthétique contrôle les quatre plans, la banque
de palette, le changement de ligne et le rejet d’une plage hors ST-RAM.
À l’amorçage, TOS 3.06 UK écrit les couleurs dans la palette ST. Leur
conversion dans la banque de palette TT rend visibles les plans déjà
dessinés en mémoire écran.

En TT-low (mode 7 de `$FF8262`), chaque groupe de 16 pixels occupe huit
mots entrelacés. L’image mesure 320 × 480 et occupe également 153 600 octets.
Les huit plans donnent directement l’indice dans les 256 registres de couleur
([B] même manuel, § III.8.1 et III.8.2, p. PDF 17 : mode 111, 320x480x8, seul à
indexer les 256 registres ; plans en mots de 16 bits entrelacés, 153 600 octets).
Le test synthétique parcourt ces 256 indices avec une banque ST non nulle
et vérifie le dernier pixel de la dernière ligne.

### TT-high (ECL), duochrome, fréquences de balayage et quartz

L’option headless `--mono` ou le choix graphique **ECL (TT high)** active
la détection moniteur du MFP. TOS choisit alors le mode 6 de `$FF8262`.
L’image active mesure 1280 × 960 et occupe 153 600 octets sur un seul
plan ([B] Hardware Reference Manual § III.8.1 et III.8.2, p. PDF 17 : « 110 1280x960 »,
153 600 octets). Sur le moniteur VGA, le mode 2 produit le duochrome 640 × 400 avec
les entrées TT 254 et 255, inversées par D1 de l’entrée 0. HyperMono
utilise l’octet GB comme intensité commune aux trois canaux ([B] § III.8.1,
p. PDF 17, pour le duochrome et pour HyperMono : vert en poids fort, bleu en
poids faible). En mode
sample-and-hold, l’indice 0 prolonge la dernière couleur émise sur la
ligne ([B] bit 15 de `$FF8262`, § V, p. PDF 24 ; effet : TT030 TOS Release Notes,
6 septembre 1991, p. 19, `EsetSmear`, « repeat (smear) the last non-zero color »).
Les écritures palette conservent les pixels déjà balayés.

Le balayage recharge la base à chaque trame et expose le compteur
`$FF8205/07/09` en lecture seule, par blocs de huit octets et sur 24 bits
([B] Hardware Reference Manual § III.8.2, p. PDF 17-18 : compteur chargé au début de
chaque trame ; § V, p. PDF 24 : `$8204/06/08` « RO », trois bits bas à zéro).
Le test synthétique vérifie les six modes, la palette intra-ligne, le
compteur, et la restitution de l’image et du balayage après rechargement.

TOS 3.06 UK atteint le bureau ECL à la trame 3 450. La capture contient
625 403 pixels blancs et 603 397 noirs.

```sh
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --mono \
  --no-disk --frames 3450 --key-hold 5 --scancode-at 800 39 \
  --screenshot /tmp/neost-tt-high.ppm
```

[B] Le manuel d’entretien du TTM195 donne 1 792 points, 1 004 lignes, et
71,624 Hz en ECL. La fiche Atari PTC1426 indique 31,46 kHz pour le VGA.
[B] Le schéma [C301762-001](#sources), feuille 2, n’a qu’un
oscillateur, U203 à 32,215905 MHz. TTVIDEO en tire CLK16, CLK4 et CLK2 (br. 29,
30, 31) ; CLK8 sort du MCU U206 (br. 87). NeoST donne
ce quartz au TT quelle que soit la région du TOS et compte sa grille au
quart, à 8 053 976 Hz. Les 256 cycles par ligne VGA donnent alors 31,46 kHz
et 526 lignes 59,81 Hz ; les 112 cycles par ligne ECL et 1 004 lignes
donnent 71,624 Hz, les valeurs des deux documents.
[F] Le total de 526 lignes VGA et la phase des synchros restent à relever.
Le modèle regroupe deux lignes
physiques pour une ligne logique en ST-basse et ST-moyenne. La phase
du DE (broches 7 à 9 de U204 : DE, HSYNC, VSYNC, [B] schéma), les créneaux exacts du FIFO (tranches de 250 ns, [B] Hardware Reference Manual p. PDF 7), les écritures de mode en cours de
balayage et la réinitialisation de sample-and-hold au retour horizontal
demandent des relevés sur la carte TT.
[Manuel du TTM195, §3](https://www.atarimania.com/documents/Atari-TTM195-Monitor-Service-Manual.pdf) ·
[Fiche Atari PTC1426](https://www.atari-computermuseum.de/archiv/archiv/werbung/st/PTM_144_PTC_1426.pdf) ·
[B] TT030 TOS Release Notes, 6 septembre 1991, p. 19 (`EsetSmear`)

Pas de défilement fin ni de décalage de ligne STE sur le TT : [B] le manuel matériel du TT
(p. 22-24 du PDF, relu par OCR le 2026-12-04) donne `$8200-$8263` à la vidéo TT et
`$8264-$83FF` « reserved », sans `$820E/F` ; [D] Hatari `ioMemTabTT.c` @ `36a8acf0` (note de
NP) dit de même. Le balayage TT de NeoST ne lit ni `$FF8265` ni `$FF820F`.

Deux démos y exercent la palette par ligne, jugées fidèles au 2026-12-04
([`CASE_STUDIES.md`](CASE_STUDIES.md#démos-falcon-et-tt--verdicts-titre-par-titre)) : Dynamite (Unit 17)
choisit la TT moyenne et peint son égaliseur en réécrivant la couleur TT 1 sur ses 38 lignes
du bas ; TT-Highres (tSCc) écrit seize couleurs par ligne 2 à 9 cycles de la grille après la
fin du DE, soit 87 à 94 cycles avant la ligne visible suivante (marge [F], phases HDE non
relevées).

### Bureau GEM en TT-medium

TOS 3.06 UK lit la résolution du bureau dans le deuxième champ de la ligne
`#E` de `NEWDESK.INF`. La valeur `04` sélectionne TT-medium. La disquette
FAT12 suffit à configurer le bureau, avec la NVRAM d’origine de l’essai.
Depuis la racine du dépôt, créer l’image et l’insérer en lecture seule.

```sh
python3 - <<'PY'
from pathlib import Path
from tools.run_libretro import write_floppy

desktop = (
    b"#E 18 04 00 06 \r\n"
    b"#M 00 00 00 FF A FLOPPY DISK@ @ \r\n"
    b"#M 01 00 00 FF B FLOPPY DISK@ @ \r\n"
    b"#T 00 03 02 FF   TRASH@ @ \r\n"
)
write_floppy(Path("/tmp/neost-tt-ttmed.st"), {"NEWDESK.INF": desktop})
PY
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --tt-ram 4m \
  --disk /tmp/neost-tt-ttmed.st --disk-ro --key-hold 5 --scancode-at 800 39 \
  --frames 3450 --screenshot /tmp/neost-tt-uk-ttmed.ppm
```

La capture NeoST à la trame 3 450 mesure 640 × 480 et contient trois couleurs.
Les 307 200 pixels concordent avec la capture Hatari à la trame 7 500 avec
la même ROM, 4 Mio de ST-RAM et 4 Mio de TT-RAM, PMMU et 68882 actifs et
`--tos-res ttmed`. Hatari produit un `NEWDESK.INF` virtuel pour cette
option. La comparaison porte sur ce bureau et cette configuration.

### Bureau GEM en TT-low

Dans la recette précédente, remplacer `#E 18 04 00 06` par `#E 18 06 00 06`
avant de générer la disquette. Le deuxième champ vaut `06` pour TOS 3.06 UK.
La ROM programme alors le mode matériel 7. Avec la même commande headless,
le bureau apparaît en 320 × 480 à la trame 3 450.

[D] Comparaison avec Hatari `36a8acf0`, TOS 3.06 UK, 4 Mio de ST-RAM et
4 Mio de TT-RAM. Hatari lit le même fichier sur la même disquette, avec
`--monitor vga --mmu on --fpu 68882 --addr24 off --cpu-exact on --compatible on
--patch-tos off --fast-boot off`. Omettre `--tos-res` pour qu’il lise
le bureau du disque. Sa capture à la VBL 7 500 double chaque colonne.
Après le même doublement sur la capture NeoST, les 307 200 pixels RGB
concordent. Ce relevé porte sur le bureau statique. La datation du balayage
reste à mesurer sur un TT.

## Carte mémoire et expiration du bus

[B] Le manuel de maintenance §2.2.4 donne une plage de 2 Mio à
`$800000–$9FFFFF` pour la RAM de la carte mère, dans les tableaux des
extensions de 2 et 8 Mio. Pour la machine de 4 Mio, le tableau ne dit
pas si cette plage est un miroir après la configuration de TOS.
Le schéma [C301762-001](#sources), feuilles 2 et 5, expose les lignes
d’adresses et de sélection du MCU U206 sans ses équations de décodage.

[C] TOS 3.06 UK programme `$0A` à `$FF8001` dès `$E00114`.
Il teste un alias à 4 Kio, puis réécrit `$05` si l’alias répond et
`$0A` sinon (`$E0011A–$E0014A`). Le sondage qui suit
(`$E0015E–$E0018E`) s’arrête au premier bloc absent dans la RAM
contiguë. Il ne révèle rien sur un miroir au-delà d’un trou.
[F] Le registre conserve sa valeur écrite. Le décodage reste continu selon
la capacité configurée pour le CPU, le DMA et la vidéo. Il faut mesurer
`$800000` et son éventuel alias bas avec une carte de 2 Mio, avant et
après les écritures à `$FF8001`, pour déterminer le décodage dynamique.

[A] Le décodage des lectures sur `$FF8000–$FFFFFF` est comparé aux
deux balayages octet/mot enregistrés sur un TT sous TOS 3.06. Le
registre de données du DMA disquette à `$FF8604` accepte le mot et
déclenche une erreur de bus en lecture octet. Ces relevés décrivent
les réponses du bus, indépendamment des valeurs lues dans les registres.
[Relevés archivés dans Hatari 36a8acf0](https://github.com/hatari/hatari/tree/36a8acf0/tests/buserror/results)

### Relever les alias sur une carte 2 + 2 Mio

La cartouche de diagnostic écrit en ST-RAM avant le bureau et garde la main
jusqu’à la mise hors tension. Son code reste en ROM. Elle déplace le VBR
à `$800` pour pouvoir reproduire le sondage de TOS à `$8` et `$1008`.
Elle lit aussi `$800000` et recherche les miroirs entre `$8`, `$1008`,
`$200008` et `$800008` avec deux motifs complémentaires. Elle fait trois
passes, à l’entrée de la cartouche puis après les écritures `$0A` et `$05`
à `$FF8001`. Chaque accès conserve son propre résultat de bus, y compris BERR.

```sh
python3 tools/make_tt_ram_probe.py --cart /tmp/tt-ram.bin
./build/neost-headless roms/tos306uk.img --machine tt --mem 4m --no-disk \
  --cart /tmp/tt-ram.bin --printer /tmp/tt-ram.cap --frames 32
python3 tools/make_tt_ram_probe.py --decode /tmp/tt-ram.cap
```

Sur TT, enregistrer D0–D7 du port Centronics à chaque front descendant de
STROBE, du préfixe ASCII `TTR1` à l’octet final `$7E` (241 octets). Le
décodeur accepte la capture brute. Noter la révision de la carte mère et
de l’extension, la ROM et le type de reset. La cartouche relève aussi les
deux registres généraux du SCU et le port d’index du RTC à son entrée.
Une trace depuis RESET permet de repérer d’éventuels accès antérieurs du TOS.

[B] Le délai du SCU est de 16 µs par cycle bus sans acquittement
(*TT030 Computer Field Service Manual*, §2.2.5.3). Le banc invité
mesure 128 cycles de bus émulé pour l’accès sans réponse et 3 pour le
refus de protection. Une faute de traduction PMMU est traitée par le
68030 avant le cycle sur le bus physique.

## Cycles de bus du 68030

Le modèle est celui du Falcon ([guide Falcon](FALCON_BRINGUP.md#cycles-de-bus-du-68030)) :
chaque cycle physique paie sa durée moins ce que la table de Moira en compte. Horloges à
32 MHz :

| Zone | Durée | Grade |
| --- | ---: | --- |
| ST-RAM | attente d'une tranche de 250 ns, puis 10 horloges : 500 ns par accès en suite | [B] Field Service Manual § 2.2.4, manuel matériel § II.4 : tranches de 250 ns ; [A] rapporté : 7,867 Mio/s en lecture comme en écriture ([NemBench](HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt)) ; [F] les 10 horloges (9 à 14 donnent ces débits) |
| ST-RAM, seconde moitié des 64 bits, sans cache | 4 horloges | [B] Atari, « TT MCU » (techpubs, `MCU.TXT` et `4133.TXT`) : la lecture suivante sort des verrous ; [A] rapporté : GEMBench 6, visible caches coupés seulement ; [F] durée |
| TT-RAM | 8 horloges calées sur 16 MHz, 2 par battement de rafale | [B] `FMCU.TXT` : contrôleur à 16 MHz ; [F] durée ajustée sur l'essai « ALT RAM » de GEMBench 6 ; équations de U111/U112 (XSTERM, feuille 1) absentes |
| ROM | 14 horloges calées sur 16 MHz | [B] « TT MCU » : cycles au rythme du ST, que le bit 7 de `$FF8001` raccourcit ; [C] TOS 3.06 le laisse à 0 (`$E00114`) ; [F] durée ajustée sur l'essai ROM de GEMBench 6 |
| E/S | 4 horloges, plus les attentes du MFP et du PSG | [F] |
| ACIA clavier et MIDI (6850) | 22 à 53 horloges de 32 MHz, fin du cycle sur le front descendant de E | [B] « TT MCU » (techpubs, `MCU.TXT`) : E est une horloge libre de 1 MHz, le cycle s'y synchronise au timing 6800 ; [F] seuil de 22 horloges (déduit de la fiche du MC6850) et phase de E (`Cpu68k::ttAciaClocks`, 2026-12-27) |

[A] rapporté, GEMBench 6 d'exxos ([source et réserves](HARDWARE_SOURCES.md#gembench-6--les-machines-dorigine-dexxos)) : écarts de NeoST au fer, `python3 tools/run_gembench.py`, relevé du 2026-12-28 ; VDI Enquire, Blitting et la borne basse des essais de texte avec caches sont ceux du 2026-12-31 (`KNOWN` de `tools/run_gembench.py`). « Sans cache » : jeu TTNOCACH ; « avec » : TT16MED, programme en TT-RAM.

| Essai | Sans cache : écart | Avec caches : écart |
| --- | ---: | ---: |
| Texte, effets, petits caractères, graphiques, défilement, texte justifié | −2,6 à −4,2 % | −4,3 à +1,2 % |
| VDI Enquire | | −4,8 % |
| RAM | +3,9 % | +3,0 % |
| ROM | +12,2 % | −9,0 % |
| Fenêtres GEM | −7,4 % | +0,3 % |
| Blitting | +3,3 % | −15,0 % |
| ALT-RAM | | −15,1 % |
| Virgule flottante | −22 % | −51 % |

Le [recouvrement des instructions](PERFORMANCE.md#recouvrement-des-instructions-du-68030) ne joue qu'avec le cache.
Résultats de NeoST à CoreMark et NemBench : [PERFORMANCE § CoreMark du TT030 en ST-RAM](PERFORMANCE.md#coremark-du-tt030-en-st-ram).

Les deux colonnes tirent la ROM en sens opposés : une durée fixe ne suffit pas ([F] recouvrement de la prélecture). La
virgule flottante avec caches vaut le double de NeoST : le cavalier W101 de cette machine mettrait le coprocesseur à 16 MHz
([F], voir [Coprocesseur](#coprocesseur)). Sans cache, 5,20 s irait à un MC68881 à 32 MHz (4,81 s) mieux qu'à un MC68882 (4,05 s).

Hors affichage, le texte laisse le processeur prendre deux tranches de suite : non
modélisé ([B] manuel matériel § II.4, p. PDF 7 : le processeur n'est écarté que
« during active display cycles » ; [F] lecture a contrario, que trancheraient le débit
de ST-RAM relevé sur un TT pendant le retour de trame ou les équations du MCU).
Le mot long mal aligné `$466` coûte deux créneaux ([B] *MC68030 User's Manual*, 3ᵉ éd.
1990, § 7.2.2, p. 7-18 et fig. 7-15, SHA-256 `ec2a2e6c…` : un mot long mal aligné sur un
port de 32 bits prend deux cycles de bus).
Hatari a03cd7c3 met la ST-RAM du TT sur 16 bits (`CE_MEMBANK_CHIP16`, `cpu/memory.c:1640`),
contre le bus de 32 bits du manuel. `python3 tools/run_bus030_bench.py --machine tt` joue le
banc `BUS030.PRG` sous TOS 3.06 (programme en TT-RAM par les drapeaux de l'en-tête ; 2026-12-26, 60 Hz),
en horloges par tour : 4 lectures de ST-RAM, cache de données coupé, 105,1 ;
`move.l (a3),(a4)` en TT-RAM 26,3 ; `move.b $fffffa01.w,d2` 38,3 contre 20,1 pour
`move.w d2,$ffff8240.w`. [B] Field Service Manual § 2.2.8.5 : le MCU sélectionne 6850, 68901
et PSG et attend le DTACK du MFP ; l'attente propre du MFP s'ajoute donc au cycle d'E/S
(durée [F], 500 ns reprises du ST).

## Interruptions et horloge

Au niveau 6, la chaîne IEI/IEO donne la priorité au second MFP sur le MFP-ST
([B] schéma, feuilles 6 et 3 : IEI de U607, br. 38, à la masse ; son IEO, br. 37,
sort en XMFP1IE sur IEI de U303).
Le SCC fournit le vecteur du niveau 5 ([B] Hardware Reference Manual § II.5.3,
p. PDF 9, et § V, « Interrupt Assignments », p. PDF 29). Le SCU présente ces deux demandes dans
l’état VME avant masquage ([B] § II.5.1, p. PDF 8, et § V, p. PDF 27 : `$8E02` et
`$8E0E` « before mask register »). Le banc synthétique arme les trois sources derrière
le masque, puis vérifie l’ordre de leurs routines sur le 68030. Les timers
des deux MFP ont des échéances indépendantes, sur une même base de temps : le
quartz Y600 de 2,4576 MHz du second MFP, recopié en BCLK sur XTAL1 du MFP-ST
([B] schéma, feuilles 6 et 3). Le signal ODE de TTVIDEO (broche 37, distinct de
DE) pilote leur entrée TBI ([B] feuilles 2, 3 et 6) ; NeoST y met son signal
d’affichage, [F] sans écart de phase entre ODE et DE, que le schéma ne dit pas. La
sortie du Timer C du second MFP (TCCLK) cadence /RTxCB du SCC ; /TRxCB
reçoit BCLK, 2,4576 MHz ([B] schéma, feuille 9 ; [C] pilote Linux/m68k
`atari_SCC.c` de linux-2.2.26, table `bdtab_TTChB`, qui ne rend ses débits
qu’avec ce câblage). Le manuel matériel § III.3 inverse les deux broches ; il est
écarté. TOS 3.06 ne départage pas : Rsconf ne règle que le BRG sur PCLK
($E02CFE : WR11 = $50, WR14 = $03 ; constantes en $E031E4). Le générateur
logiciel IRQ3 passe par le masque système, sort sur le VME puis revient
par le masque VME ([B] Hardware Reference Manual § IV.3, p. PDF 20, et § V,
« Interrupt Assignments », note 3, p. PDF 29). La sonde vérifie son autovecteur et les deux masques.

### Horloge MC146818A (RTC et NVRAM)

Le MC146818A a sa propre base de temps de 32 768 Hz : [B] schéma, feuille 4, X1
(broche 2) attaqué par un oscillateur à quartz Y400 de 32,768 kHz monté sur
U402A/B (14069), X2 libre, CKFS et MOT au +5 V ; la reprise « RTC FIX » (CA400961
rév. K, p. 1) ôte U402 et branche le quartz sur X1/X2, ajusté à 32 768,046 Hz à
25 °C (table 1, p. 5). Le port de sélection
`$FF8961` est en écriture seule et le port `$FF8963` donne accès au calendrier,
aux registres d’alarme et aux 50 octets sur pile. Une lecture du registre C
efface les drapeaux et relâche GPIP6. Le banc fait lire le calendrier et le
registre C au 68030, et vérifie la conservation de la RAM après remise sous
tension. Dans la configuration GUI, `tt_nvram` conserve les octets sur pile.
Sur le schéma, la broche de remise à zéro du RTC est reliée au circuit RC
d’alimentation. Un reset à chaud conserve donc son état et son index.

[B] Atari, schéma TT030/32 [C301762-001](#sources), feuilles 4, 6 et 9,
et *TT030 Hardware Reference Manual*, § II.5, II.7, III.3 et VI.
Le plan du manuel décrit l’index RTC en écriture seule. Hatari
`falcon/nvram.c @ 36a8acf0` renvoie l’index sur lecture. La valeur du
bus ouvert et la phase d’acquittement restent à relever sur matériel.

#### MC146818A : diviseur, UIP, SET et alarmes vérifiés par tests/tt_rtc_logic.cpp

[B] Motorola, *MC146818A*, exemplaire du dépôt
`extern/datasheets/MC146818A_RTC.pdf` (SHA-256 `ab2a1a92…`), pages imprimées
10 et 13 à 16. Dix vérifications du 2026-12-29. Le banc `tests/tt_rtc_logic.cpp` avance l’ordonnanceur au
cycle CPU qui atteint chaque seuil, puis contrôle les registres. Les valeurs
en tics sont des conversions au plus proche des durées nominales.

| DV | Étages actifs | Tics par seconde du calendrier | Temps sur TT | Préavis UIP (tics) | Transfert (tics) |
| --- | ---: | ---: | ---: | ---: | ---: |
| 000 | 22 | 4 194 304 | 128 s | 1 024 | 1 040 |
| 001 | 20 | 1 048 576 | 32 s | 256 | 260 |
| 010 | 15 | 32 768 | 1 s | 8 | 65 |

1. **Diviseur.** [B] Table 4 et schéma Atari feuille 4. DV court-circuite
   0, 2 ou 7 étages. X1 reste à 32 768 Hz. Les trois combinaisons de test
   011 à 101 n’ont pas de fonctionnement décrit et restent inactives dans NeoST.
2. **Sortie du reset.** [B] Page 13. DV 110 et 111 maintiennent le diviseur
   à zéro. Le premier transfert commence après une demi-période, les suivants
   après une période entière. UF arrive en fin de transfert.
3. **Prises périodiques.** [B] Table 5. Les 48 couples DV/RS sont testés.
   RS 1 et 2 doublent les prises 8 et 9 uniquement en DV 010. RS 0 coupe PF.
4. **Préavis.** [B] Figure 15 et table 6. UIP monte 244 µs avant le transfert
   aux fréquences nominales. Les données restent accessibles pendant ce préavis.
5. **Transfert.** [B] Pages 14–15. La table indique 1 984 µs à 32 768 Hz,
   248 µs aux deux autres bases. Seuls les octets 0 à 9 sont déconnectés.
   Le résultat d’une lecture y est indéfini. NeoST renvoie par convention $FF.
6. **SET.** [B] Pages 14–15. SET annule le transfert déjà commencé, efface
   UIP et UIE et laisse le diviseur tourner. Relâcher SET avant la fin du
   créneau ne doit pas écraser les secondes que le logiciel vient de régler.
   Le format 108 mémorise ce créneau. Le lecteur des états antérieurs tient
   compte du tic 64 auquel l’ancien modèle avait déjà avancé l’heure.
7. **Interruptions.** [B] Pages 15–16. PF se mémorise même si PIE est nul.
   Activer PIE fait alors apparaître IRQF. Lire C efface les drapeaux.
   Le banc vérifie aussi AF avec les deux bornes du masque $C0 à $FF.
8. **Heure d’été.** [B] Page 15. Le dernier dimanche d’avril, l’alarme
   est comparée à 3 h après le saut. Le dernier dimanche d’octobre,
   le retour à 1 h ne se produit qu’une fois.
9. **Pile et alimentation.** [B] Schéma feuille 4 et Motorola p. 10 et 16.
   PS passe par R404/C404 sur VBAT, /RST par R405/C405 sur VCC. Une remise
   sous tension avec pile valide conserve VRT et les octets sur pile.
   [C] TOS 3.06 UK et DE teste VRT à $E01F26 puis attend UIP bas à $E01F3E.
10. **Image initialisée et année.** [C] TOS 3.06 UK et DE, désassemblés
    localement. NVMaccess en mode 2 ($E020E2–$E02102) met à zéro les
    registres 14 à 63 puis écrit $FF en 62. Le contrôle ($E02104–$E0215E)
    attend la somme des 48 octets en 63 et son complément en 62. NeoST part
    de cette image initialisée. Le logiciel retire 12 au registre 9
    ($E01F94–$E01FA2) et ajoute 12 à l’écriture ($E0203E–$E0204C).

[F] Pour confirmer l’extrapolation hors fréquence nominale sur TT, relever
deux fronts UF successifs par lecture de C après chaque sortie de reset,
puis chronométrer UIP par lecture de A avec une référence indépendante.
La largeur prévue vaut le préavis plus le transfert. Conserver la révision
de carte et la présence éventuelle de la reprise RTC FIX. Le contenu brut
avant toute initialisation demanderait une lecture avant démarrage du TOS.

## Son DMA et cache des E/S

Le shifter son du TT tire sa cadence de CLK16F, donc du quartz maître : un
échantillon à 50 kHz dure 160 cycles de la grille, soit 50 337 Hz, et les
trois autres fréquences s’en déduisent par 2, 4 et 8. Le STE garde son
oscillateur séparé et ses 50 066 Hz.

[B] Schéma [C301762-001](#sources), feuilles 2 et 8 : le SNDSHIFTR U800 ne reçoit
que CLK16F et CLK2. Le *TT030 Hardware Reference Manual* p. 26 recopie les
fréquences du STE, qu’aucune division entière de CLK16F ne donne.
[D] Hatari `dmaSnd.c:219-222 @ a03cd7c3` pour les diviseurs, que le schéma ne
montre pas.

CLK16F et CLK2 sortent de l’oscillateur unique de 32,215905 MHz : 32 215 905 / 640 =
50 337 Hz. Jusqu’au 2026-12-04, NeoST jouait le TT aux fréquences du STE (6258…50066 Hz,
celles du manuel p. 26). Le diviseur interne reste [D] (`DmaSound.cpp`, `dacRatio`).
Garde : `testTtDmaSoundClock` (`tests/tt_dmasound_clock_logic.cpp`).

Le PSG et le son DMA, mêlés par le LMC1992, sortent sur les deux prises RCA et
sur le haut-parleur interne. [B] *TT030 Field Service Manual* C302483-001
rév. B, § 2.3.2 et 2.3.2.2. Le bit 6 du port A du PSG à **1** coupe le
haut-parleur : [B] schéma C301762-001, feuille 3 (IOA6 → XSPKON, actif bas) et
feuille 8 (XSPKON → U306B 74LS02 en inverseur → Q802, retour de masse de l’étage) ;
[C] TOS 3.06 pose PA6 = 0 à la remise à zéro ($E000BA) et ne le relève jamais. Le
manuel matériel, p. 25 du PDF (« *Speaker Disable (0 disables internal speaker) »),
dit l’inverse ; il est écarté. Hatari ne modélise pas cette coupure.
`--tt-output speaker` (headless), l’option *TT030 sound heard* (libretro) et la
page Sound du GUI (clé `tt_output=`, relue par `--from-cfg`) font entendre le haut-parleur, en mono, au lieu de la sortie ligne. Le
mono est la moyenne des deux voies ([B] feuille 8 : R827 et R835 de 1 kΩ
réunies sur C848). [F] Le port A est lu en fin de trame. Contrôle :
`tests/tt_audio_level_logic.cpp` (mono, coupure par PA6, sortie ligne
indifférente à PA6).

Le décodeur de la carte inhibe le cache du 68030 sur les E/S : $00F00000–$00FFFFFF
(cartouche comprise), le VME en $FE000000 et les mêmes zones de l’image ST. La RAM
et la ROM restent cachables. [B] Manuel matériel § V, p. 21-22, colonne
« cacheable » ; schéma, feuille 2, sortie XCIIN du MCU. Le selftest lit deux fois
le compteur du Timer A, cache de données actif, et vérifie qu’une lecture de
ST-RAM reste servie par le cache.

Sur TT, XSINT n’atteint pas directement le TAI du MFP-ST. [B] Schéma, feuille 3 :
le registre à décalage U309 (74LS164) est cadencé par CLK2, quartz divisé par 16,
et sa sortie QH attaque TAI ; huit étages font 32 cycles de la grille. Relue à
300 dpi (2026-12-04), la feuille montre A, B et CLR reliés ensemble à la sortie de
U907C (SINT ⊕ RP908 broche 3), qui alimente aussi GPIP7 par U907D. Une descente vide
le registre par CLR : TAI tombe aussitôt, et le décompte des fins de trame (AER bit 4 à
0) n'est pas retardé. Une montée sort au 8ᵉ front de CLK2, 28 à 32 unités plus tard
(`DmaSound::setXsint`, échéance `Scheduler::DMA_TAI`). Hatari décrit le même retard sans le modéliser.
[F] Phase de CLK2 contre la grille et polarité du SINT du TT.

## Stimuli de mesure pour vidéo, DMA et interruptions

La commande suivante génère une image de cartouche de 64 Kio par essai.
Le cas `dma` utilise exclusivement la commande SCSI INQUIRY. Les cartouches
prennent la main au démarrage. Utiliser le moniteur correspondant au cas.

```sh
python3 tools/make_tt_timing_probe.py vga-hold /tmp/tt-hold.bin
```

| Cas | Stimulus et observation sur le TT |
| --- | --- |
| `vga-hold` | TT-medium, sample-and-hold actif. Les seize derniers pixels de chaque ligne sont rouges, la ligne suivante commence par l’indice zéro, dont la palette est bleue. Capturer la sortie RGB à la reprise du DE pour départager maintien et réinitialisation. |
| `vga-mode` | Le 68030 alterne TT-medium et TT-low en boucle. Dater les écritures à `$FF8262`, les chargements vidéo, DE, HSYNC et VSYNC sur la même acquisition. |
| `ecl` | TT-high 1280 × 960, bande de seize pixels en fin de ligne. Enregistrer les chargements et les synchros avec le moniteur ECL connecté. |
| `iack` | Timer A du MFP-ST puis du MFP-TT, puis TX-empty du SCC. Capturer les sorties IRQ, IPL, le cycle IACK et DSACK. La première instruction de chaque gestionnaire écrit respectivement 1, 2 ou 3 à `$1000`. |
| `dma` | Sur un bus SCSI avec la cible 0 et le TT comme seul initiateur, lecture INQUIRY de 36 octets en `$40000` et émission de 1 024 octets sur SCC A. Le départ suit un changement du compteur vidéo. Le CPU lit l’écran en ST-RAM durant l’attente. Capturer les deux requêtes DMA, l’octroi du bus, les écritures mémoire et les IRQ des deux contrôleurs. |

Conserver le chronogramme brut, sa fréquence d’échantillonnage, le mode
vidéo, l’identification de la cible SCSI et les révisions des circuits avec
l’image utilisée. Sur NeoST, les cinq cartouches atteignent le témoin
`$5454` à `$1002` en 40 trames (option `--mono` pour `ecl`, `--scsi`
avec image temporaire pour `dma`). Cette exécution vérifie les stimuli.
Les phases de FIFO, les temps d’arbitrage et d’IACK restent à mesurer sur carte.
`python3 tools/run_tt_probes.py` exécute les cinq cartouches de mesure et la cartouche des alias RAM
avec une amorce
libre et vérifie également le format des captures Centronics à 2, 4 et 10 Mio.

## Lecteur de disquette DD ou HD

Le profil TT utilise par défaut le lecteur 1,44 Mo et le contrôleur
AJAX. L’option headless `--tt-floppy dd` reproduit le lecteur 720 Kio
des premiers TT. La clé `tt_floppy=dd` de `neost.cfg`, le choix « Floppy
drive » de la page Machine et l’option libretro « TT floppy drive » font
de même. Un état sauvegardé exige le même type de lecteur.

[B] Le kit Atari CA401220-001 demande un AJAX C302096-001, TOS 3.06 et
le segment 7 de J203 sur ON. Sur le schéma TT030/32 [C301762-001](#sources),
feuilles 2 et 4, le commutateur met D30 à zéro via U207, soit D6 de
`$FF9200`. Le MCU fournit FCCLK et la sélection de densité du lecteur.
Le PSG sélectionne le lecteur et la face. DCH revient séparément au
MFP TT et signale un changement de média.
[B] [CA400961 rév. K](#sources), note 4 : lecteur 1 Mo, les huit interrupteurs sur OFF ;
lecteur 2 Mo, le seul interrupteur 7 sur ON.
[Notice d’installation C302563-001](https://www.manualslib.com/manual/4097116/Atari-Tt030.html) ·
[Schéma dans le manuel d’entretien](https://www.atari-computermuseum.de/archiv/tech/sm_tt.pdf)

[C] Le BIOS TOS 3.06 garde la densité actuelle dans le bloc logiciel
DSB et écrit `$0000` ou `$0003` à `$FF860E`. Il change de mode après
un échec de lecture d’identifiant. Le profil AJAX exige l’accord
entre le mode et le média. Le profil DD lit les médias DD.
[Source Atari TOS, bios/floppy.S](https://github.com/th-otto/tos3x/blob/master/bios/floppy.S)

Pour vérifier la lecture HD via TOS et le FDC sans accélération, `python3 tools/run_tt_boot.py hd`
automatise le montage et la vérification. À la main, reprendre la recette de
[Bureau GEM en TT-medium](#bureau-gem-en-tt-medium) avec trois différences : l’image FAT12 de
1 474 560 octets s’écrit par `write_floppy(Path("/tmp/neost-tt-hd-proof.st"), {"NEWDESK.INF": desktop}, high_density=True)`,
le headless reçoit `--tt-floppy hd`, et `NEOST_FDC_DEBUG=1` produit la trace FDC.

```sh
NEOST_FDC_DEBUG=1 ./build/neost-headless roms/tos306uk.img --machine tt \
  --mem 4m --tt-ram 4m --tt-floppy hd --disk /tmp/neost-tt-hd-proof.st --disk-ro \
  --frames 3450 --key-hold 5 --scancode-at 800 39 --screenshot /tmp/neost-tt-hd-proof.ppm
```

À la trame 3 450, le bureau mesure 640 × 480. Dans la trace FDC,
TOS lit `NEWDESK.INF` piste 0, face 1, secteur 16. Le premier mot
long transféré vaut `$23452031` (`#E 1`). Avec `--tt-floppy dd`,
le même disque laisse le bureau en ST-basse 320 × 200. Une image DD
contenant la même demande donne bien 640 × 480 sur ce profil.

[F] Les combinaisons mixtes des deux bits de densité, leur relecture
matérielle et les délais internes de l’AJAX aux deux fréquences restent
à mesurer sur un TT.

## DMA du SCC

Le DMAC U900 du TT de production met le canal A du Z85C30 en relation
avec la mémoire physique. La demande `XSCCRQ` provient de `W/REQ A`.
Le canal B reste accessible par les registres du SCC. En mode requête
WR1, le sens sélectionne un RX disponible ou un TX prêt.
Le pointeur et le décompte évoluent à chaque octet. En réception, les
octets sont présentés au bus par mots longs et le logiciel récupère le
fragment final dans le résidu. La fin de compte et l’erreur de bus
abaissent GPIP2 du deuxième MFP. La lecture de `$FF8C15` efface les deux
indicateurs. Le test `machine-scc` exerce les deux sens, le résidu, la
source d’interruption, l’absence de DMA sur B et l’adresse invalide.

[B] Manuel TT de juin 1990 §V, carte du DMA SCC et GPIP2. Schéma Atari
C301762-001, feuilles 6 et 9, broche 73 du DMAC, broche 11 du SCC et
GPIP2 de U607. Le manuel d’entretien C302483-001 §2.2.7.1 décrit les
mots longs et le double tampon. Le dessin de production CA400961
répertorie le DMAC U900 dans les ECO 1322/1323.
[F] Le service de la requête est immédiat dans le modèle. Les délais
d’arbitrage et la deuxième voie de tampon du DCU restent à mesurer.
[Schéma Atari TT030/32](https://www.atariworld.org/files/docs/Atari_TT030_Schematic.pdf) ·
[Manuel d’entretien Atari](https://www.atari-computermuseum.de/archiv/tech/sm_tt.pdf)

## Ports série Serial 1, Serial 2 et Modem 2

Le headless capture l’USART du second MFP (Serial 1) avec `--serial1-dump`,
le canal A du SCC sorti sur la prise Serial 2 avec `--scc-a-dump`, et le canal B
(Modem 2) avec `--scc-dump`. La capture du canal A ne garde que ce qui sort
avec PA7 haut : PA7 bas route le canal vers la prise LAN. `--modem-port serial1`
branche le modem Hayes sur Serial 1, en trois fils ; `--modem-port modem2` le branche
sur le canal B du SCC, avec DCD, DTR et RI.
[B] *TT030 Hardware Reference Manual*, § III.3 et III.4 (p. 13-15 du PDF).

La ligne Ring Indicator du port Modem 2 entre sur GPIP3 du second MFP, active
basse (`Machine::setModem2RingIndicator`). [B] Manuel, p. 30 du PDF (« GPIP3 Ring
Indicator (SCC B) ») ; schéma C301762-001 feuille 6, XBRIRQ sur IO3 de U607.
La note du § III.3 (p. 14, « bit 6 of the MFP-2 ») contredit la table et le
schéma, où IO6 porte XRTCIRQ. Le modem Hayes branché sur Modem 2 la pilote : un
appel entrant (`--modem-listen PORT`) l’asserte pendant chaque sonnerie.

Sur Modem 2, le modem pose l’entrée /DCD du canal B : RR0 D3 suit la porteuse
([B] Zilog UM010902-0609, RR0 p. 176-177 ; latch de WR15 rouvert par « Reset
Ext/Status »). DTR se lit dans WR5 D7 ([B] même manuel, p. 152) à chaque trame :
sa chute raccroche sous `AT&D2` (défaut). Le flux entrant ne dépasse jamais la file de
256 octets du canal. Débrancher le modem rend au connecteur son repos (DCD
présente, pas de sonnerie).

```sh
python3 tools/run_tt_serial.py
```

Le banc fait émettre par le 68030 trois octets sur Serial 1, puis sur le canal A
avec PA7 haut, puis avec PA7 bas, et compare les captures. Un second cas joue le
modem sur Modem 2 contre un serveur TCP local : `AT&D2DT`, `CONNECT` et données
du serveur, DCD absente puis présente dans RR0, émission vers le serveur, chute
de DTR et `OK`, puis rappel du serveur sur le port d’écoute : `RING`,
GPIP3 du MFP2 bas, `ATA`, `CONNECT`, données de l’appelant et RI relâchée.
Le cas sert de contrôle du câblage et du protocole, pas de preuve de fidélité :
la cadence de sonnerie et le profil du modem sont de grade [B] (Bellcore SR-2275, Hayes 44-012), mais
d'une famille de modems, pas d'un modèle.

## Trames SDLC sur le port LAN

Le canal A du SCC assemble et reçoit les trames SDLC par une interface de
fil logique. Elle porte les bits entre l’émetteur et le récepteur, avec
drapeaux, bourrage et FCS CRC-CCITT. Le pilote invité manipule le FIFO RX,
la recherche d’adresse, Hunt/Abort, la fin de trame et les registres de
compteur et de statut. Le bouclage local repasse par le même décodeur.
Le banc `testTtSdlc` relie deux SCC, vérifie le FCS publié de
`123456789`, un FCS corrompu, le broadcast, le bourrage, un abort, le
bouclage et la reprise d’une trame RX en cours. Une trame interrompue
conserve les octets déjà assemblés et inscrit leur nombre dans le FIFO de
statut. Le premier zéro après l’abort efface Abort. En SDLC ordinaire, le drapeau suivant quitte Hunt.

**Fin sur drapeau, réception à huit bits.** [B] Zilog *SCC/ESCC User Manual* UM010902-0609,
pp. 123–124 et 179–180, SHA-256 `2a13683ee0e4…`. Le nombre de bits du champ d’information
après débourrage détermine RR1 D3–D1. Le CRC porte sur les seize bits du FCS, dont seuls
les quatorze premiers atteignent la FIFO du Z85C30. Les bits utiles sont à droite.

| Bits d’information modulo huit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| RR1 D3–D1 | 011 | 111 | 000 | 100 | 010 | 110 | 001 | 101 |
| Bits transférés dans le dernier octet, FCS compris | 6 | 7 | 8 | 1 | 2 | 3 | 4 | 5 |

Le banc `tests/tt_sdlc_logic.cpp` vérifie les huit colonnes et le compteur de la FIFO de statut.
Avec deux bits supplémentaires, il inverse aussi le dernier bit du FCS avant la sauvegarde.
À la reprise, les octets lus restent identiques et RR1 signale l’erreur.
Ces résultats supposent que le drapeau de fin est connu bit par bit.

En SDLC à synchronisation externe (WR4 D7–D2 = 111100), un front descendant de `/SYNC` déclenche la réception
ou termine la trame en cours ([B] UM010902-0609 p. 151 et AMD Am85C30, 07513D, 1992, § 4.10.2.5.1).
Après un abandon, le récepteur attend un nouveau front. Les drapeaux déjà en file ne le remplacent pas.
[F] Si le front coupe une trame de l'hôte, NeoST garde le caractère en cours, signale la fin avec une erreur de CRC
et abandonne la suite de cette trame. Une capture de RxD et de `/SYNC` sur TT avec lecture de RR1 trancherait
sur les derniers bits et le code de résidu.

[B] Zilog *SCC/ESCC User Manual*, UM010902-0609, pp. 114–130 et 169–171.
[F] Le débit nominal du DPLL cadence les octets complets, huit bits
sans parité en réception. L’horloge au fil, les transitions FM/NRZI,
la durée des bits de bourrage et les collisions restent à mesurer.
À l’abort, le modèle estime la frontière du dernier octet avec le délai de
trois bits du chemin RX. Le nombre exact d’octets pour chaque position de
l’abort et l’espacement des fronts d’interruption restent à relever sur le SCC.

Pour relier deux invités en headless, utiliser les mêmes ports dans l’ordre
inverse. Chaque invité doit exécuter un programme qui configure et utilise le
canal A du SCC en SDLC.

```sh
./build/neost-headless roms/tos306uk.img --machine tt --tt-lan 9101 9102 --frames 10000
./build/neost-headless roms/tos306uk.img --machine tt --tt-lan 9102 9101 --frames 10000
```

La liaison utilise uniquement des datagrammes UDP sur `127.0.0.1` et reçoit
une trame SDLC complète par datagramme. Le récepteur les collecte entre deux
trames vidéo. Le câblage est local et la cadence d’arrivée dépend de l’hôte.
Un réseau LocalTalk physique, son arbitrage et la compatibilité avec un pilote
LocalTalk tiers restent à vérifier. `python3 tools/run_tt_lan.py` lance deux
invités équipés de cartouches du banc. Ils sélectionnent le LAN en mettant
PA7 du PSG à zéro, échangent les trames de contrôle LLAP RTS et CTS, puis
un datagramme DDP court avec contrôle du contenu et du FCS. Un paquet émis
avant la commutation reste sur Serial 2. Le SCC accepte aussi la recherche
d’adresse sur les quatre bits de poids fort (WR3 D1 et D2, Zilog p. 121).
Le banc génère sa propre amorce. L’option `--rom roms/tos306uk.img` le
rejoue avec TOS 3.06 UK. Le dépôt ne fournit pas de pilote LocalTalk tiers.
[The Atari Compendium, XBIOS – The Serial Port](https://www.yardley.cc/atari/compendium/atari-compendium-chapter-4-XBIOS.htm) ·
[Apple, Inside AppleTalk, 2e éd., ch. 1](https://www.tmetz.net/os/Apple/Inside_AppleTalk.pdf)

## Disque SCSI

Le TT expose séparément le port ACSI et le bus SCSI du NCR5380. Le headless
monte une image brute sur la cible 0 avec `--scsi chemin.raw` et l’interface
graphique propose les deux bus dans la page des disques durs. Les clés
`acsi` et `scsi` de `neost.cfg` sélectionnent leurs images indépendamment. La cible virtuelle
utilise des secteurs de 512 octets. En libretro, les écritures vont dans la
copie privée du disque. La reprise vérifie que l’image de base correspond
au média sauvegardé. Les lettres GEMDOS hôtes suivent les partitions des deux bus.

```sh
python3 tools/run_tt_scsi.py
```

Le banc fait exécuter au 68030 une commande INQUIRY de 35 octets, un READ(6)
et un WRITE(10) en TT-RAM. Il contrôle le résidu, les phases STATUS et MESSAGE IN,
les deux interruptions MFP et le secteur réellement modifié. Un second démarrage
sans cartouche ni disquette laisse TOS 3.06 UK exécuter le secteur AHDI d’une
image temporaire. Le test recharge ensuite son état et détecte une modification
du disque. La cible reste connectée pendant les commandes. Le modèle transfère
les blocs immédiatement. Les délais d’arbitrage et les transitions électriques
n’ont pas été mesurés. [Comparaison du DMAC et sources Atari](HATARI_DIVERGENCES.md#scsi-du-tt)

La puce, le bus et les cibles forment le cœur `io/Ncr5380`, partagé avec le Falcon.
Celui-ci l’atteint par le DMA ST : voir [Disque SCSI du Falcon](FALCON_BRINGUP.md#disque-scsi).
`TtScsi` n’ajoute que le DMAC, l’IRQ du MFP2 et l’ordre historique de son état :
`run_tt_scsi.py` recharge ses états comme avant la séparation.

### Registre de contrôle du DMAC et cibles multiples

La lecture de `$FF8715` rend les bits b (erreur de bus) et z (compte nul),
puis les efface ; GPIP5 du second MFP remonte avec eux. Une erreur de bus
et la fin du compte coupent aussi le bit e. Le banc fait échouer un READ(6)
vers `$C00000`, relit `$80` puis `$00`, et reprend le transfert en TT-RAM.
[B] *TT030 Hardware Reference Manual*, § II.6.1 (p. 10-11 du PDF) et § V
(p. 25). Une écriture du registre garde b et z, et l'interruption avec eux ([B] Atari, « Design Specification for the TT DMAC »,
`PGSTREAM/TEXT/TTDMA.TXT`, sha256 ca6389ff…, carte des registres : b et z « cleared by read », le dépassement seul
« cleared by read or write » ; [A] rapporté, N. Pomarède et C. Zietz sur un TT, Hatari `ad468db6`). DMA armé, un compte mis
à zéro par le CPU pose aussi z, même entre deux octets d'une nouvelle valeur ([A] rapporté, même essai ; [F] pour le DMAC
du SCC, même puce mais non essayée). [F] Un bit resté posé ne bloque pas un nouveau DMA, et la fin du compte coupe e :
le manuel dit « automatically disabled », TTDMA.TXT demande au pilote d'effacer le bit. Tranche : sur un TT, lire
`$FF8715` après un transfert, puis en lancer un second sans l'avoir relu. Garde : `testTtScsiDmac`.

Le headless monte jusqu’à six cibles de plus avec `--scsi N:image` (N de 1 à
6), la configuration par les clés `scsi1` à `scsi6`, l’interface graphique
dans « More SCSI targets ». L’ID 7 est celui du TT : il est refusé.
[B] Manuel, § III.1 : sept périphériques « in addition to the TT itself ».

### Commandes et messages de la cible

Sur le bus SCSI, la cible suit le brouillon SCSI-2 X3T9.2/375D rév. 10L
(7 septembre 1993). START STOP UNIT rend GOOD, là où l’ACSI garde le SHIP
d’Hatari. VERIFY(10) vérifie les bornes et, avec BytChk, compare les
données reçues ; un écart donne MISCOMPARE (clé Eh, ASC 1Dh). MODE SENSE sert
la page de format 03h et la page 3Fh, 68 octets, pages 3, 4 puis 0. READ(12)
et WRITE(12) n’appartiennent pas aux disques en SCSI-2 (table 108) : la cible
rend CHECK CONDITION, opcode invalide. Un message étendu, comme SDTR, est reçu
en entier puis rejeté par MESSAGE REJECT ; la cible reste asynchrone et passe
à la commande, ou repasse en MESSAGE OUT si ATN est tenu (§ 6.6.14 et 6.6.21).
[SCSI-2, brouillon rév. 10L](https://www.staff.uni-mainz.de/tacke/scsi/SCSI2.html)
[D] Hatari `hdc.c:341-481 @ a03cd7c3` pour la géométrie fictive de 128 têtes
× 32 secteurs commune aux pages 3 et 4.

### Lecteur de CD-ROM

`--scsi-cd N=disque.iso` branche un lecteur de CD-ROM sur l’ID N (0 à 6) : une cible
de type 5 à blocs de 2 048 octets, sur le même jeu de commandes MMC que l’ATAPI du Falcon.
Images, feuilles `.cue`, Audio CD, commandes, sources et limites :
[Lecteur de CD-ROM du Falcon](FALCON_BRINGUP.md#lecteur-de-cd-rom). Propre au TT :

- **Pas d’entrée audio.** La sortie ligne du lecteur est mêlée côté hôte à la sortie
  ligne du TT (`--cd-audio line`, défaut), ou n’est pas branchée (`off`). [B] TT030 Field
  Service Manual C302483-001 § 2.3.2 : seuls le PSG et le son DMA entrent dans le LMC1992.
  Le haut-parleur interne n’entend donc pas le CD.
- **RST.** Le RST du bus SCSI lève l’unit attention et PREVENT ([B] SCSI-2 § 7.9 et § 9.2.4 c),
  comme la mise sous tension.
- **Banc.** `python3 tools/run_cdrom.py`, cas « TT SCSI target 3 » : le 68030 parcourt l’ISO en PIO
  par `$FF8781`, jusqu’au fichier témoin. Un état pris pendant la phase de données se recharge
  identique à l’octet.
- **Pilotes.** MetaDOS 2.60 avec `CDARGEN.BOS` et `ISO9660F.DOS` (pilote d’Atari, disquette freeware
  d’atarimania) monte le lecteur SCSI ID 6 en R:. Sous EmuTOS 512k comme sous TOS 3.06, `Fopen` et
  `Fread` de `R:\WITNESS.TXT` rendent le fichier témoin à l’octet ; `FALCON.BOS` de P. Hilbring de
  même, avec ou sans TT-RAM.
- **Rafale du cache de données.** Seule la TT-RAM acquitte une rafale : [B] schéma C301762-001,
  feuilles 1 et 11, CBACK ne vient que de la carte « TT FAST RAM » ; [B] manuel § II.4, p. 7 ; [B]
  MC68030 UM § 6.1.3. Sans CBACK, un défaut en ST-RAM ne charge qu’un mot long (délégué `cback` de
  Moira, surchargé pour le TT). La ST-RAM reste cachable ([B] manuel § V) et le 68030 ne surveille pas
  le bus ; TOS 3.06 active le cache de données avec rafale (CACR `$3919`) et le chemin SCSI de
  `CDARGEN.BOS` ne vide jamais ce cache après un DMA, seul son chemin ACSI le fait. Diagnostic et
  recette : [cas tranché du 2026-12-04](CASE_STUDIES.md#metados-sur-le-scsi-du-tt--cache-de-données-rempli-en-rafale-depuis-la-st-ram-2026-12-04). [F] Le pilote reste non cohérent : un mot long lu par le CPU puis réécrit par le DMA serait
  périmé sur le fer aussi. Ce qui le trancherait : la même lecture sur un vrai TT, cache actif.

## Systèmes et pilotes réels

`python3 tools/run_os_judges.py --media DIR` (hors paliers ; médias, licences et empreintes :
[TEST_SOFTWARE.md](TEST_SOFTWARE.md#tt-et-falcon--systèmes-et-pilotes-réels)). Résultats du 2026-12-04, sauf
Linux (2026-12-09) et la durée du ramdisk de NetBSD (2026-12-30) :

- **HDDRIVER 13.02 démo** sous TOS 3.06 UK : le pilote se charge depuis la cible SCSI 0,
  balaie SCSI 0-7 et ACSI 0-7 et monte C: (« Drives: C », `_drvbits` = 7, `_bootdev` = C:). Greffé par
  `make_hd_image.py --driver-from` sur une image de 24 Mio, il amorce FreeMiNT.
- **Linux 7.3** ([`linux/README.md`](../linux/README.md)) : TOS 3.06, 10 Mio de
  ST-RAM et 16 Mio de TT-RAM ; le noyau détecte shifter TT, deux MFP, SCSI, SCC, VME et SCU,
  atteint `/init` sur le framebuffer et répond au clavier. `python3 tools/run_linux.py tt --check`.
- **FreeMiNT 1.19** (instantané `428c9f2f`, noyau `mint030`, protection mémoire active :
  « Memory protection enabled ») sous EmuTOS 512k, 4 Mio + 16 Mio
  de TT-RAM, sur SCSI : XaAES et TeraDesk. `/kern/cpuinfo` : TT 32,0 MHz, 8,01 BogoMIPS.
  Un script bash relit des binaires (MD5), écrit et relit
  700 000 octets, puis un PRG forgé lit un bloc libéré : le noyau affiche « MEMORY
  VIOLATION … AA=… PC=… » avec l'adresse et le PC exacts et le tue (SIGBUS). Sous TOS 3.06 +
  HDDRIVER démo, MD5 et protection sont justes ; l'écriture, lente avec la démo, n'était pas
  finie à la trame 7 000. Recette : `exec u:/bin/bash u:/c/test.sh` inséré avant `GEM=` dans
  `mint.cnf` ; le script écrit `/c/result.txt`, relu par `mtools` avec `MTOOLS_SKIP_CHECK=1`
  (MiNT marque le FAT16 « sale »).
- **NetBSD 11.1/atari**, noyau ATARITT (`netbsd-ATARITT.gz`) par `loadbsd.ttp`, sous EmuTOS, 4 + 16 Mio,
  avec `--drive-b off`. Recette : un PRG d'AUTO forgé fait `Mshrink` puis
  `Pexec("C:\LOADBSD.TTP", "-b C:\NETBSD")` ; `sysinst.fs` en A: (`--disk-at`), `md2a` au root
  device. Résultat : autoconfiguration (grfcc
  640 × 400, kbd, fdc0, ser0 du MFP, zs0, ncrscsi0, sd0, nvr, lp, avmebus/vme), ramdisk de
  sysinst depuis A:, `init`, menu de l'installeur, shell ; un `dd` de `sd0` vers `sd0` est
  relu à l'hôte. Le premier `init` passe par une faute de prefetch du 68030 sur la cible d'un RTE, qui
  doit porter le bon SR ([C] contrat de NetBSD) et l'adresse de l'étage B ([B] MC68030 UM § 8.2) :
  [cas tranché](CASE_STUDIES.md#cas-tranchés--diagnostics-de-terrain), « NetBSD 11.1/atari (TT) », et
  `extern/moira/NEOST_VENDOR.md`. Le ramdisk se lit en ~119 s d'après les dates du noyau : le pilote
  relance READ SECTOR 0,54 ms après l'IRQ, contre 0,9 ms entre deux secteurs, et un secteur sur douze
  environ attend un tour (interruptions intercalées). Reste-à-faire : [TODO](../TODO.md), « NetBSD sur TT :
  lecture de disquette ralentie ». Même cause, plus marquée, au
  Falcon ([guide Falcon](FALCON_BRINGUP.md#systèmes-et-pilotes-réels)).

Lecteur B : NeoST le branche par défaut, NetBSD exige `--drive-b off`. Il détecte le lecteur (RESTORE et
TR00) et son `fddone()` (`atari/dev/fd.c`, netbsd-11) lit alors la file d'attente de l'unité 1 jamais
ouverte : panique « MMU fault » à l'adresse 4. Défaut de NetBSD ; un TT livré n'a qu'un
lecteur interne, la prise externe en accepte un second ([B] Field Service Manual
C302483-001, § 1.3, face arrière). Décision en attente : [TODO](../TODO.md), « Lecteur B branché par
défaut sur TT ».

## Coprocesseur

[B] Le manuel de référence (§ II.2, p. 6 du PDF) décrit une MC68881 en support,
remplaçable par une MC68882. Le Field Service Manual (rév. B, § 2.2.2) décrit la 68882
de série. Elle reste donc le défaut, et `--fpu 68881` installe l’autre puce, sur TT comme
sur Falcon. Elle tourne à 32 MHz, sur CLK32 : [B] [CA400961 rév. K](#sources), note 3, cavalier W101
« SPEED » 32 Mhz = 1-2 (défaut), 16 Mhz = 2-3 ; [B] schéma C301762-001, feuille 1 :
W101 broche 2 = CLK du 68882, broche 1 = branche non tamponnée de CLK32. Moira distingue les deux par le cadre FSAVE au repos : `$18` ou `$38` octets
([B] MC68881/MC68882 User’s Manual, § 6.4.2.2). Ce point est vérifié par
`tests/tt_fpu_model_logic.cpp`. TOS 3.06 écrit `_FPU = $00020000` avec l’une ou l’autre :
il ne les sépare pas. Durées des instructions : [guide Falcon](FALCON_BRINGUP.md#coprocesseur--durée-des-instructions).

## Sources

- [B] Atari Corporation, *TT030 Hardware Reference Manual*, juin 1990.
  Sections II.1–II.4 pour le processeur, la FPU, la ROM et la RAM.
  La section II.3 décrit les huit premiers octets de ROM et leur accès
  superviseur, ainsi que la fenêtre ROM à `$00E00000`. La section III.4
  décrit les deux MC68901. Les sections III.8.1 et III.8.2 décrivent les
  modes vidéo, les banques de palette et l’entrelacement des plans. La section V donne le plan mémoire du 68030
  et place la TT-RAM optionnelle à `$01000000`. Le scan local est
  `extern/datasheets/Atari_TT030_HW_Reference_Manual.pdf` (SHA-256
  `93c17beebfc42517f1df3318f1c55c9f0ac68aadd07949369c0a0517d68063ee`).
  L’introduction décrit une conception à 16 MHz.
- [B] Atari Corporation, *TT030 Computer Field Service Manual*, août 1991,
  C302483-001, § 2.2.1–2.2.4. La documentation de maintenance décrit le
  68030 et le 68882 à 32 MHz, les 512 Kio de ROM et les 2 Mio de RAM de base.
  [Scan du manuel](https://www.atari-computermuseum.de/archiv/tech/sm_tt.pdf)
  Exemplaire local, rév. B : `extern/datasheets/Atari_TT030_Field_Service_Manual_RevB.pdf`
  (SHA-256 `242d8889…`, épinglé par `tools/setup_silicon_refs.sh`).
- [B] Atari, « TT MCU » et notes voisines des techpubs : `MCU.TXT`, `4133.TXT` et `FMCU.TXT` sous
  `extern/datasheets/techpubs/PGSTREAM/TEXT/`, extraits de `Atari_Techpubs_Sparrow.zip`
  (SHA-256 `39e4605f…`, épinglé par `tools/setup_silicon_refs.sh`).
- [B] Atari Corporation, schéma *TT030/32*, dessin C301762-001, 12 feuilles,
  cartouche du 7 mai 1990 (ingénieur John Horton ; case REV : un caractère, lu
  « 1 », aucune feuille ne porte « G »), SHA-256 `e9c28f0e8e88f624be3fe558c396bd01`
  `9393c2e1794993e49124c11588f48fa5`. Scan bitonal à 66 ppp : `pdftoppm -r 170`
  avec recadrage. La feuille 12 est tronquée à gauche ; le redessin CAO d’un tiers
  (p. 13-14 du jeu « 2 extra pages added », SHA-256 `a289b039…`) n’est pas un
  document Atari : [E].
- [B] Atari Microsystems Corp., *Sub Assy. Drawing, TT030 32 Mhz*, CA400961 rév. K,
  16 mai 1991 (SHA-256 `8b64d7d5…`) : cavaliers W101 et W601-W603, interrupteurs DIP.
  Reprises des cartes REV B.1 et REV D, même dessin (SHA-256 `01cec25e…`) : RTC FIX,
  VME BUS FIX, ECO 1269, 1322, 1323. Tous épinglés par `tools/setup_silicon_refs.sh`.
- [C] Pilote Linux/m68k `drivers/char/atari_SCC.c` (R. Hodek, 1994-95), linux-2.2.26
  (SHA-256 du fichier `e2efcbc2…`) : horloges de la voie B du SCC du TT.
- [C] TOS 3.06 UK, en-tête et trace du démarrage. Les valeurs et accès
  observés décrivent les attentes de la ROM. Les dates du bus et les
  résultats sur machine réelle demandent leurs propres relevés.
- [C] EmuTOS, `bios/screen.c` @ `05285e51` utilise le mode TT-medium
  sur écran couleur et écrit la banque dans l’octet bas de `$FF8262`.
  [Source épinglée](https://github.com/emutos/emutos/blob/05285e510226c5ca4258376b8aed120cd02278a4/bios/screen.c)
- [D] Hatari, `video.c`, `Video_GetTTPaletteWords` et
  `Video_RenderTTScreen` @ `36a8acf0` pour la banque de palette et
  l’organisation des plans en TT-medium.
