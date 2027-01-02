# Falcon030

Modèle du Falcon030 dans NeoST : ce que fait chaque puce, d'après quelle source, et le banc qui le garde.
À ouvrir pour corriger ou étudier le profil `--machine falcon` ; viser la section par `grep -n '^#'`.

- Démarrage et ROM : « Démarrer jusqu’au bureau », « EmuTOS 512 Kio », « Reproduire l’identification par TOS ».
- Carte mère : « Socle matériel » (interruptions, COMBEL, décodage, horloges, erreurs de bus), « Cycles de bus du 68030 », « NVRAM et DS1287 ».
- Puces : « DSP56001 dans la machine » (port hôte, SSI, SCI, BCR, ADC), « VIDEL ».
- Stockage : « Disque IDE », « Disque SCSI », « Lecteur de CD-ROM » et « Audio CD » (TT compris).
- Accélérateurs : « Falcon030 avec DFB1 à 50 MHz », « Falcon à 68040 générique ».
- Autour : « Sauvegardes d’état », « Options et réglages par frontend », comparaison natif et web, « Systèmes et pilotes réels ».

## Démarrer jusqu’au bureau

Les ROM Atari TOS 4.02 et 4.04 démarrent jusqu’au bureau GEM sans disque
sur le 68030 de Moira. La configuration disponible comprend 1, 4 ou 14 Mio de ST-RAM, un
moniteur VGA par défaut (`--monitor rgb|tv|mono` en headless) et un support FPU vide
(`--fpu` y pose une MC68882). Le DSP56001 exécute les programmes que TOS lui charge, et le
Crossbar joue le son DMA jusqu’au DAC. Dans le GUI,
choisir **Falcon030** ou ouvrir une ROM TOS 4.x de 512 Kio
liée à `$E00000`. Le headless accepte `--machine falcon`.

Avec sa propre ROM de 512 Kio, lancer l’une de ces commandes depuis la
racine du dépôt. Le premier argument de l’interface graphique peut aussi
être le chemin de la ROM, par exemple `./build/neost roms/tos404.img`.

```sh
./build/neost-headless roms/tos402.img --machine falcon --mem 1m --no-disk \
  --frames 3000 --screenshot /tmp/falcon402.ppm
./build/neost-headless roms/tos404.img --machine falcon --mem 4m --no-disk \
  --frames 3000 --screenshot /tmp/falcon404.ppm
```

[C] Les deux ROM sans modification montrent le logo Atari en 640 × 480
à quatre plans, puis le bureau en 320 × 200 avec la palette STE (336 × 200 avec les
bordures du VIDEL, cf. [VIDEL](#videl)). Avec
TOS 4.04 et 1 Mio, le passage au mode bureau a lieu à la trame 1503.
Le registre de largeur de ligne passe de 160 à 80 mots. Au bureau,
`VDB=$008F`, `VDE=$03AF` et `VMD=$0005`. La base vidéo vaut
`$0F8200` avec 1 Mio ou `$3F8200` avec 4 Mio.

[D] Pour les deux configurations ci-dessus, les 64 000 pixels RGB de la
zone active du bureau NeoST à la trame 6000 coïncident avec la capture de
Hatari `36a8acf0` à la VBL 6500. La référence est en VGA, sans disque,
avec MMU, sans FPU, avec DSP émulé et `--fast-boot off --patch-tos on`.
Dans cette révision de Hatari, désactiver les correctifs TOS court-circuite
aussi l’initialisation des straps RAM/moniteur dans `STMemory_SetDefaultConfig`.
L’image de référence mesure 726 × 400. Le pixel invité `(x,y)` correspond à
`(86+2x,2y)`. Il s’agit d’une comparaison entre émulateurs. Les bordures, elles,
diffèrent : 43 pixels à gauche et aucun à droite chez Hatari, 8 et 8 dans NeoST
([VD2] de `HATARI_DIVERGENCES.md`) ; `run_falcon_boot.py` ne hache que la zone active.

### Bancs de démarrage : run_falcon_boot.py, phystop et menus

Le palier complet vérifie la RAM déclarée par TOS dans `phystop`, les pixels
des quatre menus à la trame 3000, puis la présence de « Desktop Info... »
après un mouvement de souris IKBD. Le test des menus du bureau utilise la
référence Hatari ci-dessus. Celui du menu ouvert utilise la capture de
non-régression du scénario souris.

| TOS | ST-RAM | `phystop` attendu | Support de démarrage |
| --- | ---: | --- | --- |
| 4.02 | 1 Mio | `$00100000` | Lecteur vide |
| 4.04 | 4 Mio | `$00400000` | Lecteur vide |
| 4.04 | 14 Mio | `$00E00000` | Disquette FAT12 de test, montée en lecture seule |

Dans le troisième cas, TOS charge un programme du dossier `AUTO` qui écrit
`FALC` à `$800900` puis rend la main à GEM. La dernière adresse de ST-RAM est
`$DFFFFF`, immédiatement avant la ROM. Les tests de bus vérifient aussi
que les accès DMA en mémoire haute ne se replient pas sur les 4 premiers Mio.

```sh
python3 tools/run_falcon_boot.py 402
python3 tools/run_falcon_boot.py 404
python3 tools/run_falcon_boot.py 404 --mem 14m
python3 tools/run_falcon_boot.py 404 --hd      # disquette HD 1,44 Mo
python3 tools/run_falcon_dsp.py                # programme DSP par le XBIOS
python3 tools/run_falcon_sound.py              # rampe du DMA son jusqu'au DAC
```

Avec `--hd`, le programme `AUTO` est lu sur une disquette HD de 1,44 Mio. TOS 4.04 écrit
`$03` dans `$FF860F` avant de la lire. L’AJAX ne lit le média que si la densité
programmée lui correspond.

Les ROM Atari sont fournies par l’utilisateur. Un contrôle dont la ROM
est absente rend le code 77. Les restes sont au [TODO](../TODO.md), items
« Stockage Falcon » et « Falcon à 68040 générique : restes ».

Pour vérifier la souris, cette séquence place le pointeur sur Desk.
À la trame 6500, le menu affiche « Desktop Info... » sous les deux ROM.

```sh
moves=$(python3 -c 'print("U"*70 + "L"*90 + "."*8 + "R"*4)')
./build/neost-headless roms/tos404.img --machine falcon --mem 4m --no-disk \
  --frames 6500 --mouse-at 6200 "$moves" --screenshot /tmp/falcon-desk.ppm
```

## Socle matériel : interruptions, COMBEL, décodage, horloges

### Interruptions et entrées du MFP

- [B] Service Guide C303062-001 § 2.1.5.2 : le niveau 6 regroupe le MFP et le DSP, le
  niveau 5 le SCC, le niveau 4 la VBL et le niveau 2 la HBL. Le COMBO code IPL0-2 sans SCU.
- [B] Schéma rév. A, feuille 13, et rév. L (Service Guide C303062-001, schéma
  C303007-001 du 8/06/93), f. 14 (p. PDF 168) : HREQ du DSP rejoint le fil XMFPINT.
  À l’IACK de niveau 6, le MFP passe **avant** le DSP (2026-12-05) : [B] rév. L f. 3
  (p. 157), IEI du MC68901 tiré à la masse par R146, IACK direct ; IEO vers le GAL U44
  (f. 13), qui produit XHACK pour le DSP. [B] MC68901 § 2.1.4.3-2.1.4.4 : le MFP dont IEI
  est bas passe son vecteur, IEO ne descend que s’il n’a rien. Le DSP rend IVR quand le
  MFP passe la main. [C] Relevé JEDEC de la puce, `U44.JED` (lu par L. Amsdon, `F030_GALs_Amsdon.zip`, SHA-256 `45f563b9…`), décodé avec
  la table du GAL20V8 en mode complexe : HACK (actif bas) = /XMFPINT · /XIACK · /XIEO_MFP,
  le DSP n'est acquitté que si IEO descend. [D] Le listing reconstruit par R. Czuba (1997),
  `U44.LCR` (`F030_GALs_Czuba.zip`, SHA-256 `bead7487…`), écrit `IEOMFP` sans négation : erreur du listing, pas du câblage.
  Hatari sert le DSP d’abord (`newcpu.c:2926-2932` @ 36a8acf0) : écart voulu.
- [B] Service Guide § 2.3.3.2 : GPIP3 reçoit « the DSP », et non le blitter. Le schéma
  rév. L le précise (f. 3 et f. 9, 2026-12-05) : I3 = DSPINT, broche 22 du connecteur DSP
  J9, rappelée par R148. La HREQ ne va qu’au niveau 6. Rien n’étant branché sur le port
  DSP, GPIP3 reste à 1. [C] TOS 4.02/4.04 servent la HREQ par l’IACK vectorisé (IVR =
  $FF, traitant en $3FC) et n’arment pas le canal GPIP3. GPIP5 reçoit le FDC, l’IDE et le
  SCSI en ET câblé. GPIP7 reçoit SNDINT, et non le moniteur. TAI reçoit SOUNDINT.
- [B] Schéma rév. A feuille 2, relue à 400 dpi : GPIP2 suit l’IRQ de l’ACIA MIDI (U24,
  tirée par R147), GPIP4 le ET des deux ACIA, GPIP7 (broche 32) SNDINT quel que soit le
  TOS. L’exception de Hatari pour TOS 2.07 (moniteur sur GPIP7) vaut pour la carte
  Sparrow, pas pour le Falcon030 : non reprise.
- Le SCC est branché avec les horloges du Mega STE ([B] § 2.3.4 : PCLK à 8 MHz, RTxC à
  3,672 MHz, TRxCB à 2,4576 MHz), sauf PCLK : [B] rév. L f. 10 (p. 164), PCLK = CLK8 du
  SDMA, 32 MHz de U37 divisés par 4, soit 8,000 MHz exacts et non l’horloge du bus
  (2026-12-05, état v82). TRxCA est tirée haut et menée au récepteur du LAN ([B] rév. L f. 10, U16,
  broche 2 de J3) : sans LAN, pas d'horloge (2026-12-26 ; Hatari la replie sur BCLK).

### Registres du COMBEL

- `$FF8007` vaut 0 à la mise sous tension et ne garde que le bit 6 au reset ([D] [netlist du COMBEL](COMBEL_NETLIST.md#registres)) :
  CPU à 8 MHz ([B] DevDoc 1992-10-01 Hardware.10, page 21 du PDF, « Set to 8MHz at reset »), mode de bus STE, puis TOS pose `$25`.
- Bit 0 de `$FF8007` : cadence du CPU, 8 ou 16 MHz ; bit 5 : décodage normal ou compatible STE. Le cœur
  accède à travers un bus physique adressé sur 24 bits.
- Bit 2 de `$FF8007` : horloge du blitter. [B] Source des diagnostics Sparrow d’Atari
  (`INIT.S`, « power up to 16Mhz CPU and Blitter clocks » par `or #5`), [C] TOS 4.0x
  `ori.b #$25,$FFFF8007.w` à `$E0008E`. Bit posé, un accès du blitter coûte cinq cycles de
  16 MHz ([B] Developer Hardware Release Notes du 29 avril 1992), soit 2,5 cycles du
  Scheduler (2 puis 3) ; bit à 0 : huit horloges de 16 MHz, dix à la prise du bus ([D] netlist). Bit 3 : le blitter ne répond plus et le
  chien de garde lève une erreur de bus ([D] netlist). [A] Sur son Falcon sous EmuTOS,
  [czietz](https://www.atari-forum.com/viewtopic.php?p=484169#p484169) observe un plantage en
  réactivant le blitter avec ce bit à 1. Pendant un blit, le 68030 continue sur ses caches
  et attend au premier cycle de bus ([B] MC68030 UM § 7.7 ; § 7.5.3 le dit de HALT,
  étendu au bus cédé [F] ; `Cpu68k.cpp`
  `bus030Cycle`). [A] Dans la [copie continue de Cyprian](BUS_FALCON_MESURES.md#blitter-continu-avec-et-sans-cache),
  BR est généralement redemandé après 64 accès externes. Un AS supplémentaire précède
  les concessions de 63 accès observées sans cache. La phase de reprise reste à vérifier [F].
- `$FF8006` porte M1:M0 dans les bits 7-6 : mono, RGB, VGA ou TV ([B] Toolkit v1.1
  Hardware.14-15). Les bits 0-3 sont les ponts U46 du schéma rév. L f. 6, que le § 2.1.9
  appelle DIP « U56 » ([B]). `$x6` : ponts 1 et 4 soudés d'origine, soit une attente ROM ([A] Falcon
  d'exxos, photo et GEMBench 5, 2018, cf. `Bus::rdFalconCfg`). `$FF9200` (`$BF`) : ponts U47, seul le 7
  soudé ([A] même photo ; [B] procédure de production d'Atari, juillet 1992, cf. `Bus::rdStePads`).
- `$FF8961` est en écriture seule ([B] § 2.1.7) et relit `$FF` ([F]). Les bits 2-7 de
  `$FF820A` sont à 0 ([D]).
- [B] Service Guide § 1 : avec `--fpu`, TOS 4.04 pose le cookie `_FPU = $00020000`.
  Sans FPU, il vaut 0.

### Décodage

- La table MMIO du Bus porte un masque de profils par ligne. Les lignes Falcon sont
  `falcon-cfg`, `videl`, `crossbar`, `nvram`, `videl-palette` et `dsp`. Le port IDE
  `$F00000-$F0003F` est routé vers `Bus::falconIde`.
- Le Scheduler réserve les sources `DSP`, `XBAR`, `IDE` et `SCSI_F`. Ces ajouts ne
  changent pas le format d’état du TT.
- Le Crossbar (`core/Crossbar.cpp`) décode `$FF8900-$FF8943`, GPIO comprise. Son
  échéance passe par `Scheduler::XBAR`, SNDINT arrive sur GPIP7, SOUNDINT sur TAI, et
  IOA6 commande le haut-parleur. Le son sort par `Crossbar::render` dans les six
  frontends. L’état complet de la machine se sauvegarde ([Sauvegardes d’état](#sauvegardes-détat)).
- Le selftest embarque une ROM synthétique qui exécute `MOVEC`, lit les
  straps et écrit le résultat en ST-RAM par un alias 24 bits. Il contrôle
  aussi les masques de palette, les deux cartes MMIO et le retour au mode
  natif après mise sous tension.

### Horloges

- [B] Schéma rév. A, feuilles 1 et 3 : un quartz Y3 de 32,084988 MHz (PAL) ou un
  oscillateur U65 de 32,215905 MHz (NTSC) produit CLK32 pour le COMBEL et VID32MHZ pour
  le VIDEL. L’horloge maîtresse du profil reste celle du quartz de la région : `--quartz
  auto` donne 32,215905 MHz à un TOS NTSC (rév. L f. 2 : U65 « (VALUE=32.215905MHz) », valeur
  NTSC ; depuis le 2026-12-05, 32,0424 MHz du STF avant).
- [B] Feuille 13 : un oscillateur séparé U37 de 32,000 MHz attaque EXTAL du DSP. Le schéma
  rév. L (f. 7 et 14, 2026-12-05) montre qu’il attaque aussi CLK32I (broche 104) du SDMA.
  Le SDMA en tire CLK8 (PCLK du SCC), CLK2 (PSG) et FCCLK (AJAX) : [B] § 2.1.6, tableau
  du SDMA, p. PDF 30, lu sur l’image.
- FCCLK vaut 32 MHz divisés par 1, 2 ou 4 selon le registre de densité ([B] Service Guide
  § 2.1.6, tableau du SDMA, broche 112, p. PDF 30). En DD, l’AJAX
  tourne donc à 8,000 MHz, et non à l’unité du Scheduler (8,021 MHz en PAL). Ses cycles
  sont convertis depuis 8 000 000 Hz (`Fdc.cpp`, 2026-12-05). Hatari dérive FCCLK du
  quartz vidéo ([D] `src/clocks_timings.c:329-337` @ `36a8acf0`) : écart voulu.
- [B] CLK2 du PSG vaut 32 MHz / 16 = 2,000 MHz (même tableau). La grille du PSG du
  Falcon est donc de 250 000 Hz, indépendante du quartz vidéo (`YM2149::ym250Hz`,
  2026-12-05) ; le bus / 32 (250 663 Hz) la faisait jouer 4,6 cents trop haut, comme
  Hatari ([D] `src/clocks_timings.c:336` et `:354` @ `36a8acf0`). [F] La broche SEL (23) du YM-3439 n’est pas suivie sur la f. 3.

### Erreurs de bus

[A] Le selftest compare les réponses BERR des lectures superviseur
d’octets et de mots aux quatre relevés sur machine réelle de
`tests/buserror/results/fal_{n,c}_{b,w}.txt`, archivés dans Hatari à
la révision `36a8acf0`. Les sondes originales s’arrêtent avant le dernier
octet ou mot. Ces mesures établissent quelles lectures reçoivent un
acquittement. Le décodage en écriture vient de la [netlist du COMBEL](COMBEL_NETLIST.md#erreurs-de-bus), qui redonne ces relevés.

### Octets pairs du compteur SDMA

`python3 tools/make_falcon_sci_probe.py --sdma --check` produit
`tests/out/falcon_sci/SDMAPR.PRG` et une disquette de démarrage `SDMAPR.ST`.
Sur Falcon030 de série, démarrer à froid sans lecteur audio actif et
photographier les deux lignes avec la version de TOS et la révision de carte.
La sonde lit les registres sans reprogrammer la SDMA ni le DSP.

La première ligne donne les neuf lectures d’octet de $FF8902 à $FF8912
aux adresses paires. La seconde isole l’octet haut du mot lu à $FF8908,
puis les octets 31–24 et 15–8 du long lu à la même adresse. Cette dernière
instruction reproduit la lecture de Lockup. Comparer les trois lectures
de $FF8908 et les deux de $FF890A, puis recommencer après un reset.

[F] Sous NeoST, TOS 4.04, 4 Mio, les douze octets valent $00.
[D] Hatari @ 36a8acf0, `ioMemTabFalcon.c:318` et `ioMem.c:876–888`,
renvoie $FF à $FF8908. Une valeur qui varie avec la largeur ou le redémarrage
invaliderait la modélisation par une constante commune aux trois accès.

### Sources du socle

[B] Atari décrit le processeur, la FPU optionnelle et les capacités de
mémoire aux §1.0–1.1 du manuel de maintenance. La description vidéo du
kit développeur figure dans *Introduction*, p. 3–4 de l’édition du
25 janvier 1993, épinglée par `tools/setup_silicon_refs.sh`.
[Atari Falcon030 Service Guide, C303062-001](https://atarimuseum.nl/wp-content/uploads/2017/10/Atari-Falcon030-Service-Guide.pdf)

[D] Les bits du contrôle de bus, les straps RAM/moniteur et les voies de
la palette sont documentés dans `src/ioMemTabFalcon.c:104-154`,
`src/stMemory.c:394-460` et `src/falcon/videl.c:255-272` à la révision
Hatari `36a8acf0`.

## DSP56001 dans la machine

### Reset et rattrapage

- Le port hôte est à `$FFA200-$FFA207` ([D] Hatari `src/ioMemTabFalcon.c:41-48` et
  `src/falcon/dsp.c:48` @ `36a8acf0`). [B] Schéma rév. A feuille 2 : IOA4 du PSG passe
  par l’inverseur U25 vers RESET du DSP. IOA4 à 1 tient le DSP en reset, comme au reset
  du PSG. Voir les [dix contrôles du port hôte](DSP56001_HI.md) pour INIT,
  TRDY, les indicateurs DMA et les quatre resets.
- Le DSP est rattrapé à chaque accès au port hôte et à chaque VBL. Tant qu’ICR autorise
  HREQ, il avance aussi par tranches de 64 unités du Scheduler (8 µs, [F]).
  `Dsp56001::runUntil` saute les boucles d’attente sans changer l’état ni les cycles
  (selftest d’équivalence ; `NEOST_DSP_SPIN_SKIP=0` pour l’A/B).
- Au démarrage, TOS 4.04 libère le DSP à `$E000DA` ([C] TOS 4.04, `$E000C8`-`$E000DA` :
  `lea $FFFF8800.w,a0`, registre 14 choisi, puis `move.b #$07,2(a0)`, IOA4 à 0). Il le remet en reset, puis lui envoie
  664 mots : 512 par la ROM de bootstrap ([B] DSP56000/DSP56001 UM, 1990, § 10.2.6.2.3, SHA-256 `036102ba…`),
  152 au noyau chargé ([E] compte lu sur une trace de NeoST non archivée ; à refaire en comptant les
  écritures de `$FFA207` avec `--trace`).

### XBIOS de TOS 4.04 (run_falcon_dsp.py)

- `run_falcon_dsp.py` lance un programme AUTO. Il appelle `Dsp_Lock`, puis
  `Dsp_ExecBoot` avec 13 mots, puis `Dsp_BlkUnpacked` avec 3 mots.
  Le programme DSP calcule 2x + 1 ; le relevé vaut `$00000B`, `$2468AD` et `$800001`.
- Le second cas de `run_falcon_dsp.py` (`DSPLOAD.PRG`) passe par les appels XBIOS
  d’un vrai programme. Il appelle d’abord `Dsp_Available` et `Dsp_Reserve` (`$3EA8` et
  `$3EFF` mots libres). `Dsp_LoadProg` charge un `.LOD` ASCII, et `Dsp_LodToBinary`
  suivi de `Dsp_ExecProg` en charge quatre autres. `Dsp_SetVectors` reçoit ensuite 1000
  mots, émis par le DSP aussi vite que l’hôte les prend, puis en envoie 500. Viennent
  enfin `Dsp_IOStream` (64 blocs) et `Dsp_BlkHandShake`. Chaque valeur est comparée au
  calcul (2026-12-04 : tout juste).
- Leçons de TOS 4.04 tirées de ces traces ([C]) :
  - Un programme doit rendre sa mémoire par `Mshrink` avant `Dsp_LoadProg` ou
    `Dsp_LodToBinary`, qui font un `Malloc` de la taille du fichier (`$E05D8C`).
    Sinon, l’appel rend −1.
  - Le gestionnaire hôte (`$E05520`) ne coupe pas l’interruption d’émission quand
    l’émetteur rend 0. TXDE reste posé et l’interruption revient dès le RTE : le
    programme principal ne reprend jamais la main. L’émetteur du banc coupe donc TREQ
    lui-même. De même, un flux que le DSP ne termine pas affame le programme principal.
- Le troisième cas (`DSPSTRM.PRG`) éprouve `Dsp_InStream` (32 blocs de 4 mots, somme
  relue) et `Dsp_OutStream` (40 blocs de 3 mots), chacun seul. À la fin de chaque flux,
  TOS a coupé TREQ puis RREQ (ICR = `$00`), comme le dit la Toolkit (DSP.8). Le témoin
  tombe entre les trames 1500 et 1700 ; la reprise d’état en plein flux est identique
  (trames 1540 à 1660, 1000 et 20 000 pas).
- Quatrième cas de `run_falcon_dsp.py` (`DSPMISC.PRG`, 2026-12-04) : `Dsp_GetWordSize` (3),
  `Dsp_GetProgAbility` (l'aptitude donnée à `Dsp_ExecProg`), `Dsp_Hf0`/`Dsp_Hf1` posés et
  relus, `Dsp_Hf2`/`Dsp_Hf3` (recopiés par le programme DSP), `Dsp_HStat` (`$06`), deux
  `Dsp_TriggerHC($13)` comptés par le vecteur P:$26, `Dsp_BlkWords` (extension de signe),
  `Dsp_BlkBytes`, `Dsp_DoBlock` et `Dsp_MultBlocks` (structure `dspblock` de 10 octets) :
  tout juste.

### SSI

- `run_falcon_sound.py` joue aussi par le SSI. Sous TOS 4.04, `devconnect(DSPXMIT, DAC,
  25,175 MHz, prescale 1, sans handshake)` et `dsptristate(1, 1)` relient le DSP au DAC.
  La rampe du DSP sort en stéréo opposée, à 49 170 Hz, à la période près (2026-12-04).
  Le cas est joué deux fois : SSI en mode normal, puis en mode réseau à deux créneaux.
- Mode réseau du SSI : l'émission du DSP sert max(2 × pistes de lecture, DC + 1) créneaux,
  huit au plus ([B] UM § 11.3.2.3.7, TDE à chaque créneau ; Hardware.28, 128 périodes par
  trame) ; l'enregistrement garde jusqu'à huit mots (`$FF8936`). `--falcon-ext-clock HZ`
  branche une horloge sur EXCLK.
- SSI : un créneau désactivé par TSR ([B] UM § 11.3.2.3.13, STD en haute impédance) arrive à la
  matrice à zéro (STD tiré à la masse par RP3, schéma rév. A f. 8) ; un créneau sans TX ni
  TSR réémet le mot précédent et pose TUE (§ 11.3.2.3.5).
- SSI, erreurs et demandes ([B] UM § 11.3.2.3.5-8, § 11.3.6, § 8.2.5) : un mot
  complet avec RDF encore posé pose ROE et se perd (RX garde le mot non lu) ; ROE et TUE
  envoient les demandes aux vecteurs avec exception P:$000E et P:$0012 ; SSISR lu puis RX lu
  (ou TX/TSR écrit) les efface. Les demandes sont des niveaux : TIE posé avec TDE à 1 (le
  reset) interrompt tout de suite. Hatari porte là une rustine
  (`dsp_core.c:767` @ 36a8acf0), que NeoST ne recopie plus. Un premier mot écrit aussitôt part au premier
  créneau de la trame, la voie gauche ([B] UM § 11.3.7.3.1 p. 11-122 ; [B] Toolkit Sound.1 « L R L R » et
  Hardware.29, la synchro marque le premier mot) ; Hatari ([D] @ 36a8acf0, son de Hmmm enregistré) s'accorde
  avec ce sens. 17 démos du corpus démarrent ainsi ; Obnoxious choisit sa voie par TFS (P:$0132). Selftest
  `testSsiStereoOrder`. Contre-épreuve sur 28 démos et relevés de Hmmm, Lockup et Chaos A.D. :
  [études de cas](CASE_STUDIES.md), « SSI du DSP : demandes en niveau et ordre des voies ».
  Réception et mode à la demande : RE est pris au début du mot (§ 11.3.2.2.13 p. 11-80, « the
  remainder of the word will be shifted in and transferred » ; le Crossbar signale chaque
  début de mot en flux continu) ; à la demande, un créneau sans donnée laisse STD en haute
  impédance (§ 11.3.7.4.1 p. 11-127/128 et fig. 11-81 (a) p. 11-130 : transmission « data
  driven », pas de sous-alimentation) ; après un créneau TSR, une sous-alimentation réémet TX
  (§ 11.3.2.3.5 « still present in the TX », § 11.3.2.3.13). [F] restants, avec leur sonde
  `NEOST_F` : RE lu à la fin du mot en handshake DMA → DSP, horloge gatée sans début daté
  (`dsp.ssi_re_cleared_mid_word`) ; mode à la demande avec la synchro d'émission tenue par la
  matrice, hors manuel (`dsp.ssi_on_demand_no_data`) ; accès à un autre registre du SSI entre
  les deux moitiés de la séquence d'effacement (`dsp.ssi_clear_sequence_interrupted`) ; RE posé
  en cours de mot, sur lequel le manuel se tait : le mot passe (`dsp.ssi_re_set_mid_word`) —
  le lire au début aussi bloque Chaos A.D. sur l'écran « intel » (trame 6000), qui pose et
  coupe RE à chaque VBL autour d'un flux DMA → DSP.
- SSI, reset individuel et horloge interne (2026-12-05, [B] UM § 11.3.4-11.3.5 p. 11-88,
  tableau 11-8, § 11.3.2.1, tableau 11-9 p. 11-92, § 11.3.2.2.5-6) : tant qu'aucune broche du
  SSI n'est déclarée dans PCC (bits 3-8), le SSI est en reset individuel (aucun transfert,
  SSISR = TDE, CRA et CRB gardés). Le DSP ne fournit son horloge (SCKD = 1) que si la matrice ne
  pilote pas ses broches : émission débranchée par `dsptristate` ($FF8930 bit 7 = 0, [B]
  Toolkit Hardware.28 et Sound.6). Bit à fosc / (4 × (7 PSR + 1) × (PM + 1)), mots de WL bits,
  trames de DC + 1 mots, synchro interne si SCD2 = 1, réception synchrone sur SRD tiré à la
  masse. Aucun titre du corpus ne pose SCKD (valeurs de CRB relevées : $5800, $5A00, $F800,
  $7808, $6808, $2808, $4A00, $1610, $0800). Selftest `testSsiPccAndClock`.
- Frontières de mots entre SSI et Crossbar : [B] UM § 11.3.2.3.7 et fig. 11-86, TX passe au registre à
  décalage au DÉBUT du créneau. Le Crossbar sert des frontières de mots : chargement de l'émission au début,
  livraison à la fin. Un accès du 68030 au port hôte en cours d'instruction mène d'abord le Crossbar à la même
  date que le DSP (`Machine::syncDsp`). Cas sans média : `testSsiTightSlot`, `testDspLink` (Crossbar) et
  `testFalconSsiOrder` (machine). Juge réel : EPlay 1.69 (AERA, GPL v2,
  [logithèque](TEST_SOFTWARE.md#falcon--dsp56001-et-crossbar)), qui décode le MP3 sur le DSP et rééchantillonne
  un WAV en recevant le DMA par le SSI ; défauts trouvés et chiffres : [études de cas](CASE_STUDIES.md),
  « EPlay 1.69 : émission du SSI chargée au début du créneau ».
- Handshake DMA → DSP à 32 MHz : mots décalés de deux bits ([D] Hatari, lecteur MPEG de
  nocrew) dès que la liaison est établie, et premier mot absorbé (2026-12-05, [C] Lockup :
  le premier mot lu est la durée de son morceau, `$582F`, soit `(w0 << 2) | (w1 >> 14)`).
  [F] Instant où la liaison reprend ce retard (remise à zéro du Crossbar, liaison qui
  s’établit par la matrice ou l’horloge).

### Horloge externe du Crossbar

- [B] Atari `PGSTREAM/TEXT/SDMA.TXT` (`5572072f…`), lignes 900-927 et 1231-1242 du fichier
  brut, et Toolkit v1.1 Sound.7. Hors compatibilité STE, le prédiviseur externe occupe
  l’octet `$FF8934`. Les valeurs 1 à 11 divisent EX_CLK par 2 à 12, puis par 256 pour la
  fréquence des échantillons. Zéro coupe cette horloge. `--falcon-ext-clock HZ` branche
  l’horloge ([SSI](#ssi)).
- Le banc `testExternalPrescale` contrôle l’intervalle entre huit paires stéréo pour chaque
  valeur à 32 MHz.
- [F] Pour les codes 12 à 15, mesurer la synchronisation en sortie avec une horloge de
  fréquence connue. Le silence du codec ne prouve pas l’arrêt du DMA.

### SCI

- SCI (`Dsp56001Sci.cpp`, [B] UM § 11.2) : SCR, SSR, SCCR, STXA, STX/SRX, minuterie à
  fosc / (64 · (7·SCP + 1) · (CD + 1)), émission (préambule, break, TDRE deux périodes 16×
  après le début du premier bit de donnée en asynchrone), réception (OR, PE, FE, R8, IDLE,
  réveil), quatre resets. Voir les [dix contrôles du SCI](DSP56001_SCI.md).
  [B] Toolkit Hardware.26 : « The 56001 three wire SCI port is not implemented in the
  Atari Falcon030 » ; le connecteur DSP n'en porte pas les broches. Le silicium du DSP56001
  l'a quand même : registres, minuterie et interruptions fonctionnent ; RXD est tenu au
  repos et SCLK sans horloge ([F]). Les masques d'interruption sont lus dans SCR (Hatari
  les lit dans PBC). `runUntil` s'arrête aux échéances du SCI : le saut des boucles
  d'attente et WAIT restent exacts (selftest : même état et mêmes cycles pas à pas).

### BCR

- BCR : +wx, +wy, +wp cycles par accès externe ([B] UM § 9.2.2 p. 9-12, tableau A-14), `$FFFF` au reset
  ([B] même §, « preset to all ones ») ;
  +wio sur Y:$FFC0-$FFFF, les E/S externes ([B] UM § 3.2.2 et tableau A-14, 2026-12-05 ; ce que le port A du
  Falcon décode là n’est pas relevé, [F]).
  Les chargeurs de TOS 4.04 mettent BCR à 0 (cinq `movep #0,x:$fffe` dans la ROM, à partir
  de `$E4AA99`) : seuls `Dsp_ExecBoot` et les programmes qui écrivent BCR voient ces attentes.

### ADC et micro

- ADC vers la matrice ([B] Toolkit Hardware.32, Sound.2-3) : le PSG (mono, les deux voies)
  ou le micro, voie par voie selon `$FF8938`, avec le gain de `$FF8939`, pour le DMA
  d'enregistrement, le DSP et la sortie externe. La saturation pose les bits 9-8 de
  `$FF893C` ([C] EmuTOS sndstatus), effacés par le reset du codec. Le PSG est daté par une
  sonde (`core/PsgAdcTap.hpp`) : le même générateur que la synthèse, sur la grille de
  250 kHz, moyenné entre deux conversions, passe-haut de 20 Hz ([F]). Le micro est muet
  (aucune capture de l'hôte) ; `--falcon-mic WAV` y joue un enregistrement depuis la mise
  sous tension. Cas 4 de `run_falcon_sound.py` : sous TOS 4.04, `soundcmd(ADCINPUT)`,
  `devconnect(ADC, DMAREC)` et `buffoper` enregistrent un carré du PSG de 1 958,3 Hz ;
  relevé 1 956,7 Hz, voies égales, crête 9 133 au gain 8. Hatari n'envoie que le
  micro de l'hôte dans la matrice ([D] `src/falcon/crossbar.c:1874-1893` et `:1898-1931` @ `36a8acf0`, `Crossbar_EnqueueMicrophoneData` puis `Crossbar_Process_ADCXmit_Transfer` ; cité @ `a03cd7c3`, non rouverte, dans les [divergences, § 17](HATARI_DIVERGENCES.md)) : pas d'oracle sur ce chemin.

### Oracles et juges

- Oracle [D] Hatari `a03cd7c3` (fichiers Falcon identiques à l’épingle locale `36a8acf0` :
  [divergences, § 17](HATARI_DIVERGENCES.md) ; 2026-12-04, même disquette, `--sound 48000`, piste son de
  l’AVI) :

  | Programme | NeoST | Hatari |
  | --- | --- | --- |
  | SSI, mode réseau | période 1999,273 éch. (49 169,9 Hz), pente 32,78/éch., crête +32 734/−32 766, L = −R | période 1999,267 (49 170,0 Hz), pente 32,77, +32 735/−32 768, L = −R |
  | SSI, mode normal | rampe, mêmes chiffres | silence |
  | DMA 16 bits, `$FF8921` = `$43` | 49 170,2 Hz, crête pleine | 50 065,9 Hz, crête pleine |

  Le silence d’Hatari en mode normal est son défaut connu : `waitFrameTX` n’est levé qu’en
  mode réseau ([D] `src/falcon/dsp_core.c:809-823` @ `36a8acf0`), contre [B] DSP56000 UM § 11.3.2.2.12-13. La
  cadence du DMA suit la Toolkit (25,175 MHz / 256 / 2, Hardware.21), pas la table STE
  d’Hatari. Le reste concorde à moins de 0,01 %. Le son d’Hatari commence vers la VBL 2750
  au lieu de 1500 (écran de test mémoire encore affiché à la VBL 1590) : cause non
  cherchée, hors du DSP.
- Juges de la scène (corpus de `tools/run_falcon_demos.py`, démos libres) : Hmmm (Escape 2001), Warum et
  Autowaschen Verboten (Lazer) envoient leurs mots au port hôte sans poignée de main ; le DSP
  ne suit que si chaque accès du 68030 coûte ce qu'il coûte sur la machine. Voir
  [Port hôte vu du 68030](#port-hôte-vu-du-68030).

### Port hôte vu du 68030

Le port est de 8 bits et chaque octet est un cycle de bus du 68030 (`Cpu68k.cpp`,
`dsack()` et `dspHostCycles`) :

- [B] Schéma rév. A, feuille 11 : D31-D16 du MC68LC030 sont DATA15-DATA0 ; feuille 13 :
  HD0-HD7 du DSP sont DATA8-DATA15, soit D24-D31, et HEN vient de XDSP_CS. [B] Service Guide
  § 2.1.8.5 : la GAL U44 produit le Chip Select du DSP et DSACK0. [B] MC68030 UM § 7.2.1 :
  DSACK0 seul est un port de 8 bits sur D24-D31. Un `move.w` vers `$FFA206` fait deux cycles,
  un `move.l` vers `$FFA204` quatre ($A204, TXH, TXM, TXL).
- [B] MC68030 UM § 7.2.8 : un cycle terminé par DSACKx dure au moins trois horloges ; la
  feuille 11 tire STERM au +5 V (R199), il n'y a pas de cycle synchrone de deux horloges.
  Les tables du § 11.6, que suit Moira, comptent deux horloges par opérande ; le § 11.5 fait
  ajouter les attentes au temps de l'instruction.
- Sur Falcon030 à 16 MHz, la lecture utilise trois horloges par octet [F]. DSPBench retrouve le débit brut mesuré sur mots de 16 et 24 bits. [A] Les [captures de Badwolf](SILICIUM_MESURES.md#port-hôte-du-falcon) montrent AS, DL1AS, DSPDS et DSPCS ensemble. Il manque R/W, l’adresse et DSACK0 pour attribuer les durées à chaque transfert.
- À 16 MHz, les écritures MOVE.B/W/L Dn,(An) vers les données du DSP utilisent trois horloges par octet. Pour les MOVE.W indirects vers TXM/TXL, une lecture physique de ST-RAM juste avant l’écriture permet aussi ce coût. Les autres écritures conservent cinq horloges au premier octet puis quatre aux suivants. Cette répartition reste estimée [F]. Dans un flux de MOVE.W (An)+,(Am), la lecture du second mot de la même entrée du cache D recouvre deux horloges de préparation dans NeoST [F]. À 2,5 horloges, [DSPBench était juste mais Warum perdait un mot](#port-hôte--débits-largeurs-et-variantes-écartées). Pour mesurer la durée de chaque paire sur Falcon, relever AS, DSPDS et CPUCLK en répétant la boucle avec et sans cache D. Le cas 5 restitue les 200 mots dans l’ordre. À 8 MHz et sur la carte 040, le port compte toujours cinq horloges par octet.
- [A] Sur [l’oscillogramme de DSACK0](BUS_FALCON_MESURES.md#chemin-du-dsp-et-horloges) du Falcon de série, les trois intervalles entre acquittements d’une écriture longue valent environ 186 ns chacun, compatibles avec trois horloges. La durée du premier accès et le mode d’adressage restent inconnus.
- Le DSP est rattrapé à chaque octet. Les deux horloges déjà comptées dans la table 68030 sont retranchées une fois par opérande. Il reste à situer DSACK0 par rapport à HEN. [Comparaison des débits et des rafales](#port-hôte--débits-largeurs-et-variantes-écartées)
- Gardes : `testFalconHostBusCycles` (selftest : durées et date de chaque octet, port hôte comparé à la ST-RAM) et le
  cas 5 de `run_falcon_dsp.py` (512 mots à la ROM de bootstrap puis 200 `move.w` vers une
  boucle de 26 Tc, sans poignée de main ; tourne aussi sous l'EmuTOS 512 Kio). Le cas 5
  échoue sans ce coût, et aussi à trois horloges par octet pour toutes les écritures.
- Relevés du modèle précédent (cinq horloges par octet), en Tc du DSP par mot, face à Hatari a03cd7c3 :
  [performances](PERFORMANCE.md#correction-des-écritures-vers-le-dsp-du-falcon-de-série--relevés-du-modèle-précédent-à-cinq-horloges-par-octet).
  Coût hôte de l'émulation du DSP (3000 trames, avec et sans saut des attentes) :
  [performances](PERFORMANCE.md#émulation-du-dsp-du-falcon--coût-hôte-avec-saut-des-attentes-pas-à-pas-et-dsp-occupé).

#### Port hôte : débits, largeurs et variantes écartées

Relevés complets, dans l'ordre où ils ont été faits : [archive](archive/PERFORMANCE_PORT_DSP_2026-12.md).

**Largeur du MOVE depuis un registre.** BUS030 exécute seize MOVE consécutifs entre D2 et (A5). Pour 8, 16 et 32 bits, A5 vaut respectivement $FFFFA207, $FFFFA206 et $FFFFA204. Dans les trois cas, le dernier octet atteint RXL ou TXL. Le temps par accès est la différence entre la boucle complète et le témoin qui exécute le même LEA et le même comptage, divisée par seize. Chaque boucle dure huit VBL. Le banc mesure la cadence du 68030, y compris si le DSP n’a pas consommé le mot précédent.

Falcon030 de série émulé, 16 MHz, 4 Mio, EmuTOS 512 US, RGB 50 Hz,
traduction de pages coupée par le programme, cache I actif et cache D coupé.
Même PRG dans NeoST et Hatari 2.6.1-devel en mode CPU exact.
Le matériel est documenté par les lignes R et W de Nimbench, cache I actif.
Le message publié fournit les résultats de Doug Little. L’exécutable original
et ses boucles n’ont pas été retrouvés. La correspondance avec BUS030 est
donc vérifiable par largeur et par sens, avec une incertitude sur le protocole.
[Relevé matériel de Nimbench](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)

| Horloges CPU par MOVE Dn,(An) | Falcon publié (Nimbench) | NeoST avant la correction, écriture à 5 + 4 (BUS030) | Hatari (BUS030) | NeoST livré : écriture à 3 horloges par octet (BUS030) |
|---|---:|---:|---:|---:|
| Lecture 8 bits | 6 | 6,06 | 3,01 | 6,06 |
| Lecture 16 bits | 9 | 9,07 | 7,03 | 9,07 |
| Lecture 32 bits | 15 | 15,12 | 18,07 | 15,12 |
| Écriture 8 bits | 4 | 6,06 | 3,01 | 4,03 |
| Écriture 16 bits | 7 | 10,06 | 7,02 | 7,10 |
| Écriture 32 bits | 13 | 18,14 | 18,07 | 13,16 |

Sur le matériel, passer de un à deux octets coûte trois horloges supplémentaires
en écriture. Passer de deux à quatre en coûte six. Avec cinq horloges au premier octet puis quatre, les mêmes
différences valaient 4,00 et 8,08 ; à trois horloges par octet, NeoST reproduit la pente sur les trois largeurs.

```sh
python3 tools/run_bus030_bench.py --only dsp-widths
python3 tools/run_bus030_bench.py --only dsp-widths --hatari extern/hatari/build/src/hatari
```

**Modèle livré des écritures.** Le cœur 68030 distingue les écritures vers les registres de données du DSP selon
l’opérande du MOVE. Pour MOVE.B/W/L Dn,(An), BUS030 mesure 4,03 / 7,10 / 13,16
horloges par accès. Le relevé Nimbench sur Falcon donne 4 / 7 / 13. Pour les
MOVE.W (An),(Am) et (An)+,(Am) vers TXM/TXL, NeoST identifie la lecture physique
de ST-RAM du même MOVE grâce au numéro de l’instruction et à celui de l’opérande.
Il applique alors trois horloges par octet du port. Une source servie par le cache
D conserve le coût effectif de cinq puis quatre horloges. Ce partage est une
approximation [F] du recouvrement entre CPU et bus. Les références disponibles
mesurent des boucles entières et la chronologie de HEN et DSACK0 reste à confirmer.
[Relevé de Nimbench](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)

| DSPBench 3.0b, mots de 16 bits | Avant | Après | Référence |
|---|---:|---:|---:|
| Registre → DSP | 3,003 Mo/s | 4,222 Mo/s | 4,410 Mo/s (valeur intégrée à la 3.0a) |
| ST-RAM → DSP | 1,969 Mo/s | 2,175 Mo/s | 2,343 Mo/s (Falcon mesuré) |
| DSP → ST-RAM | 2,748 Mo/s | 2,748 Mo/s | 2,758 Mo/s (Falcon mesuré) |

Deux démarrages du binaire corrigé, avec DSPBench 3.0b, donnent une sortie identique.
Conditions : Falcon 16 MHz, DSP 32 MHz, 4 Mio, EmuTOS, RGB monochrome, caches actifs
et traduction de pages coupée par le lanceur. Le MAC interne donne 16,000 Mips.
Pour reproduire, utiliser `tools/run_dspbench.py dspb300b.zip --no-mmu` et
`tools/run_bus030_bench.py --only dsp-widths`.

Les cinq cas DSP passent. Au cas 5, le DSP mémorise chaque mot reçu dans sa RAM X
interne en deux horloges à la place de l’addition et restitue les 200 mots après la
rafale. Le 68030 les copie dans le tampon de résultat ; le banc vérifie leur valeur
et leur ordre. Le consommateur garde sa boucle de 26 horloges DSP. Le modèle
expérimental à trois horloges par octet pour toutes les écritures échoue à ce test.
La première rafale de Warum donne 80 mots identiques sur 80, dans l’ordre.
Les quatre parcours de Warum, Autowaschen Verboten, Sonolumineszenz et Lockup
se terminent sans écrasement TX signalé.

**Variantes du coût d'écriture, essayées et écartées.** DSPBench, mots de 16 bits de la ST-RAM vers le DSP ; fer
2,343 Mo/s (Falcon de série, DSPBench 3.0b, relevé de dml). Rafale : cas 5 de `tools/run_falcon_dsp.py`, 200 mots sans
poignée de main.

| Variante | ST-RAM → DSP | Verdict |
|---|---:|---|
| Cinq horloges par octet | 1,853 Mo/s | Rafale réussie ; 21 % sous le fer. Remplacée |
| Cinq horloges au premier octet, quatre aux suivants | 1,969 Mo/s | Rafale réussie, Warum 80 mots sur 80 ; 16 % sous le fer, et 3,003 Mo/s depuis registre pour 4,410 inscrits dans DSPBench 3.0a. Gardée pour les sources servies par le cache D |
| Quatre horloges par octet | 2,100 Mo/s | Écartée : aucune réponse du DSP à la rafale |
| Trois horloges par octet pour toutes les écritures | 2,427 Mo/s | Écartée : aucune réponse du DSP à la rafale, écrasements TX dans Warum et Autowaschen Verboten. Première rafale de Warum : 79 mots lus pour 80 écrits, premier écart au mot 49 ($7D7D écrit, $7A7D lu) |
| Trois horloges par octet, `MOVE.W` de la sonde seulement, deux horloges de fin d'instruction facturées au premier octet | — | Écartée : premier mot faux décalé de 49 à 53, toujours 79 mots sur 80 |
| La même, horloge impaire due réglée à chaque fin de `MOVE` | — | Écartée : premier mot faux au 53 ; les deux ensemble, au 49 ; 79 mots sur 80 |
| Trois horloges par octet depuis un registre, et pour un `MOVE.W` indirect précédé de sa lecture physique de ST-RAM | 2,175 Mo/s | **Livrée** : 4,222 Mo/s depuis registre, rafale 200/200, Warum 80/80 |
| Plus deux horloges de recouvrement par paire de `MOVE.W (An)+,(Am)` servie par la même entrée du cache D | 2,337 Mo/s au premier calage, 2,278 au relevé du 29 décembre 2026 | **Livrée** (tableau du recalage ci-dessous) |

**Recouvrement du flux séquentiel.** DSPBench 3.0b exécute seize `move.w (a0)+,(a4)` par tour. En ST-RAM,
une lecture manquant le cache D remplit une entrée de quatre octets en deux
cycles de bus. L’instruction suivante peut consommer directement le second
mot. NeoST comptait intégralement la préparation de cette écriture. Le premier calage
accordait deux horloges de recouvrement à la paire lorsque la seconde lecture
touchait effectivement cette entrée. Un accès physique intercalaire annule le
crédit. Les deux écritures d’octet gardent leurs dates dans le MOVE.
Le manuel décrit le recouvrement des écritures avec les lectures en cache
(§11.1, §11.2.5.2). Sa durée sur cette boucle reste un calage de débit [F].
[Motorola, MC68030 User’s Manual](https://www.nxp.com/docs/en/reference-manual/MC68030UM-P2.pdf)

**Recalage du 29 décembre 2026.** Même Falcon 16 MHz, DSPBench 3.0b,
`--no-mmu --strict`. Les débits sont ceux qu’affiche le programme en Mo/s.
Le test d’intégrité est indépendant du chronométrage. Il exécute 200
écritures sans poignée de main sous TOS 4.04, puis vérifie chaque mot.

| Variante | TX 16 bits | RX 16 bits | Rafale |
|---|---:|---:|---|
| Référence matérielle de débit | 2,343 | 2,758 | — |
| Recouvrement de deux horloges | 2,278 | 2,735 | 200/200 |
| Trois horloges entre octets de données sur le port, même en cache | 2,405 | 2,735 | mot écrasé |
| Recouvrement fixe de trois horloges | 2,395 | 2,730 | 200/200 |
| Deux horloges plus une si le cœur a une horloge en attente | 2,395 | 2,735 | 200/200 |
| Deux puis trois horloges en alternance | **2,347** | **2,735** | **200/200** |

La dernière ligne respecte la tolérance de 2 % dans les deux sens, et elle a
été retenue du 29 au 30 décembre 2026. **Elle est retirée** : Warum et
Autowaschen Verboten envoient leurs échantillons sans poignée de main à une
boucle DSP de 26 Tc par mot, que des interruptions allongent. Le flux arrivait à
25,8 Tc par mot en moyenne sur les quinze intervalles précédant la perte d’un
mot, puis la démo se figeait. La rafale de 200 mots, sans interruption, ne le
voyait pas.

NeoST garde donc deux horloges par paire : 2,278 Mo/s en émission, 2,8 % sous le
Falcon mesuré. Le gain s’applique uniquement à deux MOVE.W (An)+,(Am) consécutifs
vers TXM/TXL lorsque le premier a rempli l’entrée de cache en ST-RAM et que le
second y trouve le mot attendu sans autre accès physique. Le format 112 des
sauvegardes garde l’octet de la fraction, ignoré à la lecture.

[F] Les deux contraintes viennent de la machine : le débit de DSPBench et des
démos qui y tournent. L’écart de 2,8 % se cherche donc hors de ce recouvrement.
Pour trancher, relever AS, CPUCLK, les adresses et DSPDS pendant une rafale en
distinguant les remplissages des lectures servies en cache. Répéter avec le
cache D coupé et consigner CACR et le mode vidéo.

Depuis le 2026-12-31, la queue des copies de mémoire à mémoire déplace ces deux débits :
[Recouvrement des instructions du 68030](PERFORMANCE.md#recouvrement-des-instructions-du-68030) donne −2,8 % → −2,0 % vers
le DSP et −0,4 % → −0,8 % depuis le DSP. `tools/run_dspbench.py` garde 2,278 et 2,748 comme repères ; aucun couple de
débits n'a été relevé ici après cette date.

```sh
python3 tools/run_dspbench.py /chemin/dspb300b.zip --no-mmu --strict
python3 tools/run_falcon_dsp.py
```

## Cycles de bus du 68030

Moira date une instruction du 68030 par sa table (MC68030 UM § 11.6), qui suppose des
cycles de bus de deux horloges sur un port de 32 bits. Le Falcon n'a ni l'un ni l'autre :
STERM est tirée au +5 V (schéma rév. A, feuille 11) et le bus de données fait 16 bits.
`NeostMoira::bus030Cycle` (`Cpu68k.cpp`) ajoute à chaque cycle physique sa durée réelle,
moins ce que la table en compte déjà (2 horloges pour le premier cycle d'un opérande,
0 pour le second mot d'un mot long, 3 par mot d'instructions, que Moira compte déjà
pour un port étroit). Le paiement a lieu avant l'accès.

| Zone | Durée d'un cycle à 16 MHz | Grade |
| --- | ---: | --- |
| ST-RAM | 4 horloges, plus les attentes du COMBEL ci-dessous | [B] Service Guide § 2.1.4 « usually four clock cycles », § 2.1.9 (U56-1 : 0 ou 1 attente) |
| ROM, données | 5 horloges par mot | [A] rapporté : GEMBench 5 d'exxos, 8,235 s avec l'attente d'origine et 6,935 s sans (une horloge par mot) ; GEMBench 6, 47,88 s, NeoST 48,34 s |
| ROM, instructions | 4 horloges par mot | [F] la prélecture du 68030 recouvre l'exécution, NeoST non ; à 5, les essais de texte de GEMBench sortent 10 % trop lents |
| Rafraîchissement de la DRAM | 4 horloges toutes les 192, attente de 6 au plus | [B] COMBEL SPEC REV A07 § 2.1, attente par DTACK pendant le cycle en cours. [A] [Mesure sur Falcon](BUS_FALCON_MESURES.md#rafraîchissement-en-st-ram), période moyenne de 192 horloges à 16 MHz et 96 à 8 MHz, et [loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) |
| PSG, horloge `$FF8960`, SCC ; cartouche | 10 horloges par cycle de bus ; 6 | [D] [Netlist du COMBEL](COMBEL_NETLIST.md#durée-dun-cycle-de-bus), 2026-12-30. À 8 MHz : 6 et 4 |
| E/S (COMBEL, VIDEL, MFP, IDE) | 4 horloges ; MFP 10 à 13 selon CLK4 ([D] même netlist) | [C] GAL U63/U68 lues dans les puces par L. Amsdon (`F030_GALs_Amsdon.zip`, SHA-256 `45f563b9…`), pour le trajet de DLYAS et DSACK1. [Réserve sur DSPDS](SILICIUM_MESURES.md#deux-chemins-dans-u68). DSACK1 = DTACK du COMBEL ou du MFP · DLYAS (AS retardé de deux fronts), combinatoire → 4 horloges au moins ([B] MC68030 UM 3e éd. § 7.3.1-7.3.2 : DSACK échantillonné fin S2 puis aux fronts descendants) ; [F] phase de CPUCLKB. Pour le MFP ([B] schéma rév. A f. 2 : U31 sur CLK4 ; MC68901 § 7.7 : DTACK ≤ 220 ns après le front descendant qui reconnaît CS) l'attente ne s'ajoute pas ; NeoST prend les 125 ns relevés par Dio sur un STFM ([A]) (`Cpu68k::addMfpWaitCycles`) |
| ACIA clavier et MIDI (6850) | 6 à 13 horloges, fin du cycle sur le front descendant de E | [B] schéma rév. L f. 3 et 13 : E = QC de U67 = CPUCLKB/8, 2 MHz, avec des 68B50 ; [C] U62, U63 et U67 lues dans les puces ; [F] phase de E (`Cpu68k::falconAciaClocks`, 2026-12-27) |
| Port hôte du DSP | 3 à 5 horloges par octet, détail au renvoi | [B] minimum 3, répartition [F] ([Port hôte vu du 68030](#port-hôte-vu-du-68030)) |
| ST-RAM et ROM, processeur à 8 MHz | 4 horloges de 8 MHz | [A] captures de redpixel, ID 8, 9 et 11 |

[A] Sur les [162 sélections du VIDEL](BUS_FALCON_MESURES.md#acquittement-des-registres-du-videl),
le minimum entre AS↓ est de quatre horloges en lecture et en écriture. Les intervalles
de cinq et six horloges gardent la même durée de AS bas.

[B] Le VIDEL retient DTACK pendant ses accès à la ST-RAM (§ 2.1.8). [A] Sur le Falcon
de Xerus, NemBench mesure en True Color environ 75 % du débit monochrome en lecture,
écriture et copie ([relevé et configurations](HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt)). NeoST date chaque rafale de 17 longs
([B] guide § 2.1.4) et lui applique la [loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) relevée
sur le Falcon de redpixel ([A], 2026-12-28) : un accès arrivé pendant la rafale attend sa fin, un
accès trop avancé se termine d'abord. Les rafales qui changent de page durent trois horloges de plus.
Le rapport True Color sur monochrome vaut 0,767 en lecture, 0,756 en écriture et 0,760 en
copie (2026-12-28), contre 0,748 à 0,751 sur la machine. Les débits eux-mêmes sont à
1,3 % près. Depuis le 2026-12-31, la copie tombe juste en monochrome (3,336 Mo/s, `tools/run_gembench.py`) et à +1 % en
True Color (2,526 contre 2,501 Mo/s) : [recouvrement des instructions](PERFORMANCE.md#recouvrement-des-instructions-du-68030).

Écarts de NeoST à NemBench sur le Falcon réel (la colonne « NeoST avant » date d’avant le 2026-12-28) :

| Banc | Falcon réel [A] | NeoST avant | NeoST |
|---|---:|---:|---:|
| NemBench, lecture, écart en 2 couleurs | 0 | — | −0,9 % |
| NemBench, écriture, écart en 2 couleurs | 0 | — | +0,2 % |
| NemBench, lecture, écart en True Color | 0 | +11,0 % | +1,2 % |
| NemBench, écriture, écart en True Color | 0 | +6,4 % | +1,3 % |
| NemBench, copie, écart en 2 couleurs et en True Color | 0 | — | 0,0 % et +1,0 % |

En lecture et en écriture, NemBench est un juge indépendant de la [loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) :
aucun de ces temps n’a servi au réglage. La copie, elle, a choisi le
[recouvrement de `MOVE.L (An)+,(An)+`](PERFORMANCE.md#recouvrement-des-instructions-du-68030). Avant le 2026-12-31, la
copie sortait 4 à 5 % trop lente ; `tools/run_gembench.py:43-44` porte depuis les 3,336 Mo/s en monochrome.

Reste également [F] le recouvrement d'une écriture par l'instruction suivante
([B] UM § 11.5 règle 3a, compté en entier). Deux opérandes consécutifs en mémoire (MOVEM,
CMPM `(An)+,(An)+`) comptent chacun leurs deux horloges de table : le
cœur numérote ses transferts d'opérande (`Moira::operandSeq`).

MOVEM suit sa ligne du manuel ([B] UM § 11.6.7, p. 11-39) : 8 + 4n en lecture, deux
attentes par registre absorbées par le calcul interne ; 4 + 2n plus les attentes en écriture. Moira compte
4 + 4n : l'adaptateur corrige les attentes du bus. Le calcul d'adresse est dans la table du cœur.

### Coprocesseur : durée des instructions

`src/io/FpuTiming.hpp` applique à chaque instruction du MC68881 ou du MC68882 le chapitre 8 du manuel ([B] MC68881/MC68882 UM, 1987) : tables 8-2 et 8-3 par opération et format,
8-13 à 8-15 pour les opérandes nuls, infinis ou NAN, 8-6 à 8-8 pour FMOVEM, les conditions et FSAVE, et le recouvrement
par têtes et queues du § 8.5.1.3. `tests/fpu_timing_logic.cpp` rejoue l'exemple calculé de la table 8-5 (331 horloges).

[A] rapporté, « Float Math » de GEMBench 6 : 7,33 s sur le Falcon d'exxos, 7,19 s dans NeoST. La boucle vaut
321 horloges d'après les tables, 305 sur la machine. [F] NeoST retire deux horloges par instruction pour l'interface du
68030 : le manuel (§ 8.5.1) dit seulement qu'il fait toujours mieux que ces tables, établies avec un 68020.

### GEMBench 6

`python3 tools/run_gembench.py` joue GEMBench 6.08 sous les ROM d'Atari et compare ses temps à ceux d'exxos ([A] rapporté,
[sources et réserves](HARDWARE_SOURCES.md#gembench-6--les-machines-dorigine-dexxos)). Falcon de série, TOS 4.04, relevé du 2026-12-28, avec la loi du retard et le
[recouvrement des instructions](PERFORMANCE.md#recouvrement-des-instructions-du-68030) :

| Essai | Fer | NeoST | Écart |
| --- | ---: | ---: | ---: |
| ROM | 47,88 s | 48,34 s | +1,0 % |
| RAM | 18,83 s | 18,55 s | −1,5 % |
| Virgule flottante | 7,33 s | 7,19 s | −2,0 % |
| GEM Dialog Box | 9,37 s | 9,18 s | −2,0 % ; −2,2 % depuis le 2026-12-31 (`KNOWN` de `tools/run_gembench.py`) |
| VDI Text | 9,70 s | 9,50 s | −2,1 % |
| VDI Graphics | 10,72 s | 10,76 s | +0,4 % |
| VDI Enquire | 13,22 s | 13,67 s | +3,4 % |
| Sept autres essais | | | 2 % au plus |

VDI Enquire reste trop lent : du code en ROM qui manque le cache d'instructions, où NeoST ne compte aucun
recouvrement. [F] tranché par la chronologie des lectures d'instructions d'un 68030 hors cache.

### Écarts de la table de Moira au manuel

Deux écarts de la table de Moira au UM du 68030 sont corrigés dans le cœur vendorisé
(`extern/moira/NEOST_VENDOR.md`) : BRA en 6 horloges au lieu de 10 ([B] § 11.6.15), et une
horloge de moins au calcul d'adresse quand l'opérande vient du cache de données ([B] § 11.4,
règles 1b et 1c), sauf quand la queue du tableau vaut 0 : format complet de l'extension,
indirections comprises (tableau fea, § 11.6.1), et, quand un immédiat ou le second mot de
l'instruction précède (ADDI…CMPI `#,<ea>`, BTST… `#,<ea>`, MULS.L, DIVS.L, CMP2 : tableau fiea,
§ 11.6.2), `#,(d16,An)`, `#.L,(An)` et `#.L,-(An)`.

Troisième écart : MOVE et MOVEA suivent le tableau du 68030 (fea
§ 11.6.1 + MOVE § 11.6.6, `Moira::moveCache030`) et non la colonne du 68020, qui comptait
une horloge de plus par accès mémoire (225 cases). [A] Juge : NemBench 2.1 sur un Falcon de série
(« 16bit read (100% hit) », boucle de `move.w (a0),Dn`, ~3,9 horloges). Les autres familles courantes
suivent aussi le tableau du manuel
(`extern/moira/NEOST_VENDOR.md`, « MC68030, autres familles au tableau du manuel ») ; multiplications
et divisions prennent les maxima du manuel, MUL.W excepté (`TODO.md`, « 68030 : durée réelle des multiplications et divisions »).

### Entracte, juge du fer

La démo Entracte (EXA, 1996) compte une boucle `tst.w $468.w / bne.w /
addq.w / bra.b` sur une trame RGB, caches actifs, et repart au bureau hors de 16 641 à
16 896 tours (19,0 à 19,3 horloges). Le calcul du § 11.3 donne 19 horloges. NeoST en fait 16 792
(19,09 horloges) et la démo continue ; Hatari a03cd7c3 en fait 26 637 (12,0). Entracte
reste le seul juge chiffré venu du fer.

Sa boucle se rejoue sans le média : `tools/run_bus030_bench.py` forge la boucle de calibrage, copiée
mot pour mot du code dépacké de la démo (`$1F400-$1F44B`, alignée sur 16 octets, CACR
$3111) et jugée sur sa fenêtre : 16 792 tours sous TOS 4.04, 16 774 sous EmuTOS 512
(2026-12-05) ; 16 794 sous TOS 4.04 avec le modèle du 2026-12-26. La démo elle-même compte 16 793 au `--break $1F2DA`.

### Banc BUS030.PRG et gardes

Banc de boucles forgées (`BUS030.PRG`, 8 VBL par cas, TOS 4.04 RGB 50 Hz, horloges par tour ;
Hatari a03cd7c3 en `--cpu-exact` sous l'EmuTOS 512 Kio, son TOS 4.04 ne repartant pas de sa
NVRAM partagée) :

| Boucle (+ `addq.l`/`cmp.l $466.w`/`bne`) | NeoST avant le modèle des cycles de bus | NeoST avec ce modèle (2026-12-05) | Écart attendu | Hatari |
| --- | ---: | ---: | ---: | ---: |
| vide (tout en cache) | 14,07 | 14,09 | 0 (`$466` mal aligné : à cheval sur deux mots longs, pas de remise) | 8,03 |
| `move.l (a0),(a1)` en ST-RAM | 22,12 | 27,18 | +6 écriture, −1 remise | 10,04 |
| 4 × `move.w (a0),d2`, cache de données coupé | 38,20 | 52,37 | 4 × 2 + 6 (`cmp.l`) | 26,47 |
| 4 × `move.l (a0),d2`, cache de données coupé | 38,20 | 68,48 | 4 × 6 + 6 | 40,18 |
| 4 × `move.l d2,(a1)` | 30,16 | 54,37 | 4 × 6 | 32,59 |
| 4 × `move.w (a2),d2` en ROM | 38,20 | 52,37 (56,95 depuis le 2026-12-26) | comme la ST-RAM | 24,11 |
| `move.w d2,$ffff8240.w` | 18,10 | 20,14 | +2 | 12,66 |
| `move.b $fffffa01.w,d2` | 28,15 | 30,21 | +2 | 12,05 |
| vide, sans aucun cache | 32,20 | 44,38 | 4 mots × 1 + 6 + prélecture | 40,23 |

Après le passage de MOVE et MOVEA au tableau du 68030 (2026-12-10), même convention : 4 × `move.w (a0),d2`
servi par le cache de données 30,16 (4 horloges par lecture, cas `dc_rw4` et `dc_rl4`) ; cache de données
coupé, `move.w` 48,27 et `move.l` 64,34 ; 4 × `move.l d2,(a1)` 50,26 ; 4 × `move.w d2,(a1)` 34,18.

`python3 tools/run_bus030_bench.py` rejoue le tableau (et celui du TT) ; sans TOS 4.04, le
Falcon passe par EmuTOS 512 Kio.

Gardes : `testBus030Cycles` (`tests/bus030_logic.cpp`, différences mot/mot long à 8 et
16 MHz ; BRA et remise du cache de données au second tour d'une boucle, caches actifs ;
opérandes consécutifs de CMPM et MOVEM ; pas de remise au format complet ; ST-RAM contre
TT-RAM du TT) ; le port hôte a le sien ([Port hôte vu du 68030](#port-hôte-vu-du-68030)).

### Jalons du modèle des cycles de bus, fichiers et juges

- 2026-12-04 : port de 16 bits, cycle asynchrone de 4 horloges en ST-RAM ([B] Service Guide § 2.1.4), ROM en 5 pour
  les données et 4 pour le code à 16 MHz, E/S en 4 ([A] minimum mesuré pour le VIDEL, [F] extrapolation aux autres
  périphériques avant attentes propres) ; BRA en 6 horloges et remise du cache de données dans la table de Moira
  ([B] MC68030 UM § 11.6.15, § 11.4).
- 2026-12-05 : pas de remise aux queues nulles des tableaux fea et fiea (format complet de l'extension ;
  `#,(d16,An)`, `#.L,(An)`, `#.L,-(An)` derrière un immédiat, § 11.6.1-11.6.2) ; chaque opérande compte pour lui-même,
  MOVEM et CMPM compris (§ 7.2.3) ; la boucle de calibrage d'Entracte (EXA) passe, forgée dans
  `tools/run_bus030_bench.py`.
- 2026-12-10 : MOVE et MOVEA au tableau du 68030 (§ 11.6.1 et 11.6.6, `Moira::moveCache030`).
- 2026-12-26 : rafales du VIDEL et rafraîchissement de la DRAM sur les accès physiques du 68030 à la ST-RAM, ROM à
  cinq horloges par mot de données, MOVEM au tableau du 68030 et durées du 68881/68882 (`src/io/FpuTiming.hpp`).
- 2026-12-27 : les autres familles courantes, les décalages et MOVEM (§ 11.6.1 à 11.6.16), multiplications et
  divisions aux maxima du manuel, MUL.W à 27 horloges ([F]), port hôte du DSP à 16 MHz, lecture en trois horloges par
  octet et écriture en cinq puis quatre horloges ([F] ; modèle livré depuis :
  [Port hôte vu du 68030](#port-hôte-vu-du-68030)).
- 2026-12-28 : partage de la ST-RAM selon la loi relevée au Saleae sur un Falcon ([A], `src/core/FalconRam.hpp`),
  ST-RAM et ROM en 4 horloges à 8 MHz ; recouvrement de deux instructions en cache après une écriture ([B] § 11.3.4
  et 11.5, `src/core/Overlap030.hpp`).
- Juges du fer : GEMBench 6 (`tools/run_gembench.py`), CoreMark (`tools/run_coremark.py`) et NemBench
  (`disks/etalons/nembench/`).

## VIDEL

`core/Videl.cpp` prend toute la plage `$FF8200-$FF82FF` et la palette `$FF9800-$FF9BFF`
([D] Hatari `src/ioMemTabFalcon.c:229-290`, registres de `$FF8200` à `$FF82C2`, et `:402`, palette de `$400` octets
en `$FF9800`, @ `36a8acf0`).
Le Shifter n’intervient plus sur Falcon : il passe la géométrie du VIDEL à la machine,
comme il le fait pour le TT, et lui fait rendre chaque ligne.

[A] Retard de DE au pixel, [Falcon030 de redpixel en RGB](ATARI_FORUM_MESURES.md#fronts-du-videl-en-rgb) : 19 fronts
montants de DOTCK en 256 couleurs, un en couleurs directes, sur 37 000 lignes ; portée et limites dans le relevé.

### Compteurs et cadence

- [B] La « Falcon specification » d’Atari du 26 août 1992 (§ 4.4.2, publiée par
  M. Kropáček) décrit le générateur de timings dont le VIDEL reprend les adresses
  `$FF8280-$FF82AC`. Une demi-ligne dure HHT + 2 unités. Un champ dure VFT + 1
  demi-lignes. Les registres verticaux comptent des demi-lignes. HBE et HBB bornent
  le blanking dans la première et la seconde demi-ligne. HDB et HDE bornent le
  Display Enable, avec un bit de demi-ligne.
- Horloge : 25,175 MHz si VCO bit 2 ([D] Hatari `src/falcon/videl.c:210-213` @ `36a8acf0`, [C] TOS : `$186` en VGA), sinon
  VID32MHZ, issu du quartz du bus ([B] schéma rév. A feuilles 1 et 3).
- True color sur VGA : pixel de 2 horloges, 1 si VMD bit 3, et une unité par pixel
  ([D] Falcon_MiSTer `rtl/falcon/falcon_videl.sv:583-589` @ `55f6a48f`, extrait archivé dans `extern/datasheets/atari-forum/20-VIDEL/` ; le code cite `03d7ec28`, absente de `extern/` ; d’après un logiciel réel, « 124 Beers Later », qui pose VMD = 1 avec
  les timings VGA de TOS) ; les modes true color VGA de TOS donnent la même chose qu’avant.
- Une unité vaut 16 horloges en mode compatible ST ([C] : c’est la seule valeur qui
  donne 31,47, 15,6 et 35,7 kHz avec les HHT de TOS 4.04). Hors mode ST, elle vaut 4 ou
  2 en VGA, et les horloges par pixel en RGB et TV ([D] Hatari `src/falcon/videl.c:174-185` @ `36a8acf0`, confirmé par les tables).
- Résultats sur les tables de TOS 4.04 : VGA 255 cycles et 525 lignes (59,94 Hz) ;
  RGB PAL 512 × 313, la trame 50 Hz du ST ; mono 224 × 501, la trame 71 Hz du ST.
- Une ligne NeoST est une ligne source : deux lignes du moniteur en mode doublé. Le
  Timer B compte donc 200 lignes au bureau VGA. Les trames de 262,5 ou 312,5 lignes
  alternent les deux arrondis. [F] HBL placé au milieu de l’intervalle hors DE ; ligne du
  doublé qui porte le DE ; cycles par ligne arrondis (VGA : 254,89 → 255).
- Repli : registres incohérents (mise sous tension) ou `NEOST_VIDEL_CADENCE=0` donnent la
  trame ST tirée de `$FF8260/$FF820A`, image rendue d’un bloc.

### Image, bordures et palette

- L'autozoom centre le rectangle actif à ses coordonnées dans la dernière
  image présentée. Le cadre englobe les lignes dont le DE déborde du
  rectangle nominal et laisse de côté les bordures latérales inutilisées.
  Le rapport horizontal suit le diviseur de pixel. Le rapport
  vertical tient compte du doublement, de l'entrelacement et de la famille de
  fréquence ligne. Les deux sont mémorisés avec l'image terminée et restent
  stables pendant la préparation de la suivante. L'ouverture de bordures des
  ST conserve son propre suivi. Sans autozoom, l'image entière est visible,
  y compris en plein écran sur le web.
- Rejeu avec `NEOST_FRAMING_DIAG=1` : Lockup conserve 320 × 200 sur
  3 297 trames RGB et 3 226 trames VGA après le démarrage. Sur Beams,
  une ligne décalée élargit le cadre à 337 pixels sur une trame. Le
  changement reste visible dans la trace sans rognage de la ligne.
- 1, 2, 4, 8 plans et 16 bits ([D] Hatari `src/falcon/videl.c:713-740` @ `36a8acf0`, `VIDEL_getScreenBpp`). Le mode overlay ([B] Toolkit Video.1,
  RRRRRGGGGGXBBBBB) retire le bit X du vert. Palette ST (12 bits) après une écriture de
  `$FF8260`, palette Falcon après `$FF8266` ([D] Hatari `src/falcon/videl.c:404` et `:518` @ `36a8acf0`, [C] EmuTOS `use_ste_palette`).
  Banque de 16 couleurs (SPSHIFT bits 3-0) en 4 plans Falcon ; la bordure prend l’entrée 0
  de la palette, pas celle de la banque ([D] Falcon_MiSTer `03d7ec28`, [F]).
- Bordures : la fenêtre visible va de HBE à HHT + 2 + HBB unités. La gauche suit HDB et
  le retard entre HDB et le DE du [B] « VTG Cook Book » rév. A2 d’Atari (12-12-91,
  publié par M. Kropáček) : d1 (deux rafales, 2 ou 4 µs) + d2 (16 pixels) + d3
  (128 / bpp pixels, le pipeline de 8 mots) + 1 unité. En plans, d3 vaut 2 pixels de plus que
  le Cook Book : [A] sur le Falcon de redpixel, 18 pixels séparent les plans des couleurs directes
  en 256 couleurs (relevé en tête de section, 2026-12-28), comme chez Hatari.
  La broche DE monte après d1 + d2 et dure la largeur affichée, 320 ou 640 pixels exactement
  ([A], même relevé) ; [C] les tables de TOS 4.04 à bordure donnent la même largeur. La rafale de 4 µs correspond au bit 8 de VCO à 0 ([B] Sparrow Specification rév. A10, préliminaire, « 4us Burst Time » ; [C] TOS ne
  laisse ce bit à 0 qu’en ST compatible RGB et TV, où seul ce retard remplit LWD).
  La droite est le reste de la fenêtre. Une unité vaut diviseur / (horloges par pixel)
  pixels. Bureau ST basse en VGA : 8 + 320 + 8 ; RGB 320 × 200 : 40 + 320 + 60 ; ST
  basse sur RGB : 44 + 320 + 56 ; VGA 640 × 480 sans bordure. Aucune bordure en mono ([B] Cook Book, exemple 2 : HBB = HBE = VBB = VBE = 0).
- Moniteur mono : la broche 4 sort le mono en ST haute et le bit 5 (overlay) de chaque
  pixel en true color ([B] Toolkit Hardware.12) ; NeoST montre ce bit en blanc. Les
  autres profondeurs sortent noires ([F] ; le Service Guide § 2.2.1.6 dit la broche monochrome hors XGA, sans décrire le signal).
- Synchro externe : `$FF820A` bit 0 (horloge externe) et SPSHIFT bits 5-6 (VSYNC et
  HSYNC externes) se relisent ([C] EmuTOS `vsetsync`, [B] Toolkit Video.5). Sans genlock,
  la broche 15 tirée au +5 V ne donne aucune horloge ([B] Hardware.14) : image noire, prise
  à la trame suivante. [F] Le générateur devrait aussi s’arrêter (plus de HBL ni de VBL) :
  NeoST garde la cadence. VSYNC et HSYNC externes : aucun effet ([F], niveau de la broche
  14 en entrée inconnu).
- Compteur `$FF8205/07/09` : début de la ligne affichée plus la part lue du DE
  ([F] paquets de 4 octets), inscriptible ; rechargé depuis la base à la première rafale de la
  trame ([D] [netlist du COMBEL](COMBEL_NETLIST.md#base-vidéo-et-interruptions), 2026-12-30).
- VBL (`Videl::vblAtLine`) : au début de la première ligne où le compteur vertical atteint **VSS**, le début de VSYNC
  ([B] schémas rév. A f. 3 et rév. L f. 4 ; [D] même netlist, front descendant de VINT), donc dans la trame qui précède ; au début de
  la trame si le champ n'atteint pas VSS. TOS RGB 50 Hz (VSS `$26B`) : ligne 310 sur 313. Une base, un LOF et un défilement
  fin écrits ensemble par la VBL valent pour la même image ([C] Sonolumineszenz, Electric
  Night : `CASE_STUDIES.md`). [F] Granularité de la ligne NeoST.
  VFC et HHC suivent le faisceau.
- Défilement fin comme sur STE : `$FF8265` avec lecture anticipée d’un groupe, `$FF8264`
  sans ([B] DevDoc Hardware.4).
- Registres servis par l’instance : base et compteur vidéo lisibles et inscriptibles, `$FF820A`, LOF, LWD, palette ST
  12 bits (octet répliqué, [B] MC68030 UM table 7-5), `$FF8260` qui recharge LWD et VMD, défilement fin `$FF8264/65`,
  SPSHIFT, HHT…HEE, VFT…VSS, VCO, VMD, HHC et VFC suivant le faisceau. Profondeurs : 16 bits RGB565 et overlay
  RGB555 + X ; moniteurs VGA, RGB, TV et mono.
- Banque de couleurs sous 8 plans et polarité mono par le bit 0 ([B] spécification A5).
- Chaque ligne est rendue à la fin de son DE ; HBL, Timer B (DE) et VBL suivent les lignes du VIDEL.
- Tables de TOS 4.04 : DE = LWD, avec le retard HDB → DE du VTG Cook Book d’Atari ([B]) ; le retard livré est celui de
  `Videl::pipelinePixels`, 128 / bpp + 2 (puce « Bordures » ci-dessus).
- Garde de logique pure : `tests/videl_logic.cpp`.

### Écritures en cours de trame

- Palette ST ou Falcon : une écriture pendant le DE agit au pixel en cours. Le VIDEL
  date chaque écriture dans le DE de la ligne et la rejoue au rendu ; la position suit le
  temps écoulé dans le DE, moins le retard entre DE et la sortie du pixel ([A] relevé en tête de section,
  `Videl::logPalette`). [B] La spécification de 1992
  (§ 4.1.1) prévient qu’une palette changée « on the fly during active video » scintille :
  la table est lue pixel après pixel. [D] Falcon_MiSTer lit aussi sa palette au pixel ;
  Hatari rend toute l’image à la VBL. [F] Scintillement non modélisé.
- Mode de la ligne (profondeur, palette ST ou Falcon, banque, LWD, défilement fin) :
  latché au début du DE ; une écriture pendant le DE vaut pour la ligne suivante. Le pas
  d’une ligne à la suivante est celui de son propre mode, plus LOF pris à la fin de la
  ligne. [D] Falcon_MiSTer `rtl/falcon/falcon_videl.sv:117-118` et `:733-737` @ `55f6a48f` (même extrait archivé) latche le mode au début de chaque ligne ;
  [F] instant exact dans la ligne (début de ligne, HDB ou début de la lecture), à trancher par une capture sur un Falcon.
- Bordures (haute, basse, gauche, droite) : peintes à la fin de la trame, chaque pixel avec
  la couleur de bordure de son instant. Toute écriture qui change cette couleur (palette,
  `$FF8260`, SPSHIFT) est datée au faisceau. Le temps d’un pixel de bordure prolonge
  celui de la zone active, si bien qu’une écriture de la couleur 0 dans la bordure haute
  coupe sa rangée au pixel du faisceau.
- Grille ligne à ligne (2026-12-04, `Videl::startLine`) : à chaque frontière de ligne,
  le VIDEL prend HHT, HDB, l’horloge (VCO bit 2) et la largeur de pixel (VMD bits
  3-2) du moment ([D] Falcon_MiSTer `03d7ec28` : « all horizontal registers and the mode
  are latched at the start of each line »). La machine en tire la longueur de la ligne
  (HBL suivant), la fenêtre du DE (rendu, Timer B, TBI), et le compteur vidéo, VFC et HHC
  la suivent. L’origine d’une ligne NeoST reste décalée du début vrai de la ligne d’un
  écart fixé à la trame ([F] : une écriture faite dans cet écart vaut une ligne plus tôt
  que sur le FPGA). Le pixel d’une ligne dure celui de la trame × le rapport des horloges
  par pixel ; le DE dure LWD pixels de la ligne, ou plus si HDE le prolonge : la lecture
  continue alors en mémoire, et seul LWD + LOF compte pour la ligne suivante (`Videl::deWords`, 2026-12-31, [A] vidéo
  d’Enraged sur un Falcon, [C] ses lignes contiguës de 68 pixels). ≠ [D] Falcon_MiSTer, dont le `de_len` suit LWD seul. L’image garde la géométrie de la trame :
  une ligne d’autre cadence y est posée au temps (une ligne de pixels deux fois plus
  courts tient dans la moitié gauche de la zone active, la bordure remplit le reste).
- Registres verticaux et fenêtre de chaque ligne (2026-12-05, `Videl::verticalFlags`,
  [D] Falcon_MiSTer ; la spécification A5, [B], nomme des compteurs DE/Blank et ne parle
  d’aucun registre tampon, ce qui ne date pas la prise d’effet) : au début de chaque ligne, VDB/VDE disent si elle est affichée (Timer B, rendu ;
  une ligne qui ne l’est plus prend la bordure et le compteur vidéo s’arrête), VBB/VBE si
  elle est effacée (noire), VFT si la trame finit (`Machine::onHbl`). Depuis le 2027-01-02,
  si la fenêtre visible est plus courte que le DE, VBE et VBB masquent aussi l’intérieur
  du DE quand leurs valeurs restent fixes, sans arrêter
  les lectures vidéo. VBE négatif laisse le haut visible ([D] Falcon_MiSTer, `rtl/falcon/falcon_videl.sv:773-776`
  @ `55f6a48f`). [F] Comme pour le cadrage, NeoST garde toute l’image si la fenêtre est assez
  longue mais décalée (RGB 60 Hz `$0064`, VBE/VBB = 22/513 et VDB/VDE = 37/517, deux dernières
  lignes à vérifier sur Falcon). L’arrondi à la ligne dans le DE prend VDB pour origine. Une capture RGB
  avec VBE et VBB décalés d’une demi-ligne permettrait de le vérifier. HBE et HBB (fenêtre
  visible, noire au-dehors dans la durée de la ligne, DE compris) et LWD (durée du DE)
  sont latchés à chaque ligne. Le doublage (VMD bit 0) posé en cours de trame agit par paires de lignes depuis le
  2026-12-30 (`Videl::doubledFlags`, [A] vidéo d’Enraged sur un Falcon). Restent à la trame l’entrelacé, un doublage retiré après le début d’une trame doublée, et la
  géométrie de l’image ; [F] granularité de la ligne et non de la demi-ligne, ligne devenue
  affichée hors de la fenêtre de la trame non dessinée, HSS sans effet, VSS ne donnant que la VBL.
  `paintBorders` ne peint plus une trame sans bordure dont les lignes sont celles de la
  trame (le coût de la grille ligne à ligne, relecture du 2026-12-04).

### Banc run_falcon_video.py

Banc `tools/run_falcon_video.py` (palier `full`) : pour chaque mode, un programme AUTO
appelle `Setscreen(écran, écran, 3, mode)` ([B] Toolkit Video.2), puis `VsetRGB`, et
copie une image connue. La zone active est retrouvée dans la capture puis comparée
pixel à pixel à l’image attendue. EmuTOS 512 Kio est toujours testé, TOS 4.04 s’il est
présent ; `--hatari` confronte la même scène à l’oracle.

Cas d’écritures en cours de trame :

- Cas « mid-line palette and mode change between
  lines » (RGB `$0022`). Le programme se cale sur le compteur vidéo. Il change la couleur 0
  au milieu de la ligne 50, puis passe en 8 plans à la ligne 120. L’image hors de la
  ligne 50 doit être exacte. La coupure de la ligne 50 doit tomber entre le pixel du
  compteur et 48 pixels plus loin. Le 2026-12-04, elle tombe au pixel 174 sous EmuTOS
  512 Kio et au pixel 184 sous TOS 4.04, pour un pixel de compteur à 160. Les bordures
  sont jugées aussi : la haute rouge (écrite avant elle), la basse verte, et sur la ligne
  50 la gauche rouge et la droite verte.
- Cas « HHT and VMD written mid-frame » (RGB `$0022`) : à la fin du DE de la ligne
  30, le programme double HHT puis arme le Timer A du MFP (délai /64, 51 comptes,
  1 328 µs, horloge indépendante de la vidéo) ; à l’échéance, couleur 0 = vert et HHT
  rendu. Les lignes doublées font tomber la première bordure gauche verte en rangée 41 ;
  un HHT pris à la trame suivante la mettrait en 51. À la ligne 120, VMD bit 2 (deux
  horloges par pixel) : les barres de 8 pixels de l’image y font 4 pixels et la seconde
  moitié de la zone active est de la bordure. Le 2026-12-04 : rangée 41 sous EmuTOS
  512 Kio et TOS 4.04, barres de 4.
  Vérité terrain du modèle ([D] FPGA), pas une mesure. La ligne VMD,
  deux fois plus courte, s’efface de son HBB à sa fin : du noir dans la seconde moitié.
- Cas « VDE, VBB, HBE and LWD written mid-frame » (« vscan », RGB `$0022`) : HBE + 8
  sur la ligne 20 (bord gauche noir), LWD de 40 mots et LOF de 40 sur les lignes 40-41
  (seconde moitié en bordure), VDE ramené à VDB + 200 à la fin de la ligne 99 puis rendu
  par le Timer A (~10 lignes en bordure, l’image reprend à sa rangée 100), VBB posé deux
  lignes plus loin que VFC puis rendu (rangées noires). Le 2026-12-05 sous EmuTOS 512 Kio
  et TOS 4.04 : 11 rangées de bordure, 7 rangées noires.

Résultat du 2026-12-04 : 18 modes sur 18 sous EmuTOS 512 Kio et sous TOS 4.04, zone
active identique à l’image attendue au pixel près. [D] Hatari `36a8acf0` rend la même zone
active dans tous les modes qu’il a affichés : 18 sous EmuTOS, 16 sous TOS 4.04, où sa
capture à la VBL 4000 précède la fin du chargement des deux programmes de 307 Kio. Les
bordures diffèrent ([VD2] et [VD3] de `HATARI_DIVERGENCES.md`) :

| Mode | NeoST (gauche + zone + droite) | Hatari, ramené à l’échelle 1 |
| --- | --- | --- |
| `$0192` VGA, ST basse | 8 + 320 + 8 | 43 + 320 + 0 |
| `$0119` VGA, 640 × 240 × 4 | 16 + 640 + 16 | 86 + 640 + 0 |
| `$0022` RGB, 320 × 200 × 16 | 38 + 320 + 60 | 10 + 320 + 15 |
| `$002A` RGB, 640 × 200 × 16 | 78 + 640 + 122 | 40 + 640 + 60 |
| `$0064` RGB, overscan 16 bits | 8 + 384 + 26 | 2 + 384 + 7 |
| `$00A2` RGB, ST basse | 44 + 320 + 56 | 1 + 320 + 3 |

En RGB, la fenêtre de NeoST couvre 840 pixels à 16 MHz, soit 52,4 µs, la partie visible
d’une ligne de télévision ; celle de Hatari 46 µs.

## NVRAM et DS1287

### Horloge DS1287

L’horloge Dallas et la NVRAM répondent aux ports `$FF8961/$FF8963`.
Le profil initialise les préférences vidéo pour un moniteur VGA.
Le calendrier suit le temps émulé. Le bit UIP monte pendant les huit
dernières périodes du quartz de 32 768 Hz avant l’incrément de la
seconde. Les réglages survivent à un reset dans la même session.
Dans l’interface graphique, les octets de préférences et leur checksum
sont conservés ensemble dans `falcon_nvram=` de `neost.cfg` (50 octets au total).
Le headless les recharge avec `--from-cfg`. Sans configuration fournie,
il démarre avec les valeurs VGA d’origine. Le registre C rend les
drapeaux PF, AF et UF et IRQF par scrutation, les alarmes acceptent le
code « indifférent », DSE suit la règle du DS1287 (premier dimanche
d’avril). SET fige la copie lue sans arrêter le décompte ; une heure écrite
sous SET passe au retour de SET, et la première seconde suit DV = 010 de
500 ms ([B] DS12887 p. 7-8). [B] Le schéma rév. A (feuille 2, U64) ne relie ni IRQ, ni SQW,
ni CKO, et branche RESET sur le circuit de mise sous tension : aucune
interruption n’est émise et le bouton reset ne touche pas la puce.

### Mot vidéo de mise sous tension et mode du bureau

NVRAM de mise sous tension : mot vidéo `$0082` (ST basse compatible, sans bit PAL ni VGA),
quel que soit le moniteur. C’est le mode que prend TOS 4.04 après un « reset NVRAM »
(Ctrl+Alt+Undo au démarrage) ou devant une somme fausse : [C] `NVMaccess(2)` (`$E021C4`)
recopie la table ROM `$E49B82` (mot vidéo `$0000`), et le démarrage (`$E00510`, `$E0055C`)
change un mot nul en `$0082`. Exécuté : RGB 320 × 200 à 60 Hz, VGA en ST basse. Le bureau
sans `NEWDESK.INF` suit l’INF de la ROM (`$E597DE`, `#E 18 03 00 06 00 82`) : ST basse quel
que soit le mot de la NVRAM, le bit PAL du mode courant gardé ; l’INF virtuel de `--auto`
fait de même. NeoST garde de la table de reset le mot vidéo, pas le reste : délai de
démarrage nul (la table, et Hatari, attendent 32 s, octet 24), format de date et initiateur
SCSI repris de Hatari. Une image `falcon_nvram=` de `neost.cfg` (ou un Setprefs) l’emporte.
Le bureau suit le mot vidéo de la ligne `#E` de son INF (5ᵉ et 6ᵉ valeurs), pas la NVRAM ([C]
TOS 4.04 exécuté, programme lancé du bureau qui relit `Vsetmode(-1)`) : NVRAM `$0022` sans INF
→ bureau `$00A2` ; INF `#E … 00 22` avec une NVRAM `$00A2` → bureau `$0022`. L’option
`--desk-mode HEX` du headless pose les deux (NVRAM et `#E` de l’INF virtuel) ; un `NEWDESK.INF`
posé à la racine du dossier GEMDOS du programme `--auto` sert aussi de base à l’INF virtuel quand
`C:` n’est pas le lecteur de démarrage (Falcon sans pilote de disque dur). Cycedelic Knockout
(Mugwumps) refuse le mode compatible ST et tourne ainsi (cas `tos4-desk-mode`, `tos4-user-inf`
de `run_falcon_demos.py`).
[F] Le contenu d’une NVRAM sortie d’usine n’est pas relevé.

Le GUI édite la NVRAM dans la fenêtre *Chips* (langue, clavier, mode vidéo de démarrage). Vérifié sous TOS 4.04
(2026-12-05) : langue France → bureau en français au reset suivant ; mode `$001A` (VGA, 80 colonnes, 16 couleurs,
hors compatibilité ST) → démarrage en 640 × 480 au lieu du 320 × 200 du mode `$0082`.

## EmuTOS 512 Kio : paquets et durée du démarrage

`etos512us.img` et `etos512fr.img` sont versionnées et embarquées dans les paquets de bureau
(`packaging/stage_free_data.sh`), dans celui du cœur libretro (dossier `system/neost`, entrée
`firmware2` du `.info`), dans l’APK Android (`stage_assets.sh`) et dans le paquet web
(`NEOST_WEB_PRELOAD`).
La page Machine du GUI les choisit pour le TT et le Falcon quand on part d'un EmuTOS ; un
`neost.cfg` sans `rom=` qui demande l'une de ces machines démarre sur `etos512us.img`.

### Durée du démarrage sans disque

En bref : le bureau paraît après une vingtaine de secondes, dont 4 s de balayage SCSI (16 × 250 ms), 3,3 s d'écran
d'accueil et le reste en attentes du lecteur A vide. Ces attentes sont celles du pilote, pas un défaut d'émulation ;
seul un écart d'environ 3 s avec Hatari, sur la détection IDE, reste ouvert (fin de section).

Sans disque (`etos512us.img` 1.4, 4 Mio, VGA 60 Hz, `--no-disk`), le fond vert du
bureau paraît à la trame 1062 et les icônes à la trame 1270. Avec une disquette dans A,
ce sont les trames 621 et 650. Les phases, datées par `hz_200` (`--probe hz=4BA:4
--probe-every 1`) et par l'adresse des boucles chaudes (`--trace-from N`), mesurées le
2026-12-04 sur `e1b1c722` :

| Trames | `hz_200` | Boucle | Phase |
| --- | --- | --- | --- |
| 0-20 | 0-52 | `$E0D05A`, `$E14CE0` | Initialisation ; la détection IDE sort au premier tour (aucune unité) |
| 21-262 | 52-856 | `$E15720-$E15744` | Balayage SCSI : 16 sélections de 250 ms ([C] `SELECTION_TIMEOUT`) |
| 262-315 | 856-1034 | `$E0EDFA-$E0EE0C` | Première attente disquette (`timeout_gpip`) |
| 315-513 | 1034-1695 | `$E1FE06` (STOP) | Écran d'accueil d'EmuTOS, 3,3 s |
| 513-1062 | 1695-3527 | `$E0EDFA-$E0EE0C` | Attentes disquette : amorçage depuis A (9 s) |
| 1062-1073 | 3527-3564 | | Fond vert et sablier |
| 1073-1270 | 3564-4222 | `$E0EDFA-$E0EE0C` | Attente disquette du bureau (3,3 s), puis icônes |

`timeout_gpip()` est appelée par le pilote disquette : `$FF8606 = $80`, commande `$80`
(READ SECTOR) au WD1772, puis 600 tics (3 s) d'attente. Le lecteur A est vide : sans
impulsion d'index, la commande ne finit pas ([B] WD177X-00 p. 1-7), et le pilote
abandonne puis recommence. Ces attentes ne sont pas un défaut d'émulation : le délai est
celui du pilote, et un vrai lecteur sans disquette ne fournit pas d'index.

Au balayage SCSI, aucune cible ne rend BSY, et EmuTOS abandonne chaque sélection après 250 ms. Le VIDEL n'y est
pour rien (`NEOST_VIDEL_CADENCE=0` donne les mêmes trames).

[D] Hatari a03cd7c3 (binaire local construit sur 36a8acf0), même ROM, `--monitor vga
--memsize 4`, sans disquette : fond vert vers la VBL 1225-1250 et icônes vers 1450. Après
l'écran d'accueil, les durées coïncident à 0,1 s près (attentes disquette de 7,6 s, puis
1,3 s et 3,3 s). L'écart de ~3 s précède l'écran d'accueil : Hatari reste dans
`ide_interface_exists()` d'EmuTOS (`$E0B014-$E0B134`, `D2 = hz_200 + $258`) jusqu'au
délai `LONG_TIMEOUT`. Son `Ide_Mem_bget` rend `$FF` à une adresse IDE paire
(`src/ide.c` @ a03cd7c3, branche finale), si bien que l'interface « câble croisé »
(`base - 1`, octet pair) semble BSY pendant 3 s. NeoST rend `$00` sans unité et sort au
premier tour. Sur un Falcon sans disque, l'octet lu est inconnu ([F], item « Stockage
Falcon » du TODO) : une lecture de `$FFF00038` sur la machine trancherait ces 3 s.

## Reproduire l’identification par TOS

Depuis la racine du dépôt, avec sa propre ROM Atari, lancer par exemple

```sh
./build/neost-headless roms/tos404.img --machine falcon --mem 4m --no-disk \
  --frames 450 --probe phystop=42e:4 --probe jar=5a0:4 --probe-every 450 \
  --dump-at 449 980 80 /tmp/falcon-cookies.bin
xxd /tmp/falcon-cookies.bin
```

| ROM | ST-RAM | Trame du relevé | `phystop` | Pointeur de cookies |
| --- | ---: | ---: | ---: | ---: |
| TOS 4.02 | 1 Mio | 150 | `$00100000` | `$00000980` |
| TOS 4.04 | 4 Mio | 450 | `$00400000` | `$00000980` |

[C] Dans les deux cas, la ROM inscrit `_CPU=30`, `_MCH=$00030000`,
`_VDO=$00030000` et `_FPU=0`.

## Sauvegardes d’état

L’état du Falcon se sauvegarde, se recharge et se rembobine comme celui des autres
profils : `--save-state`, `--load-state`, `--save-state-test`, `--state-hash-every`,
retour arrière, états autonomes du cœur libretro. Le format des profils ST, STE,
Mega STE et TT ne change pas : les sections du Falcon ne s’écrivent que sur ce profil.

- En-tête : après l’en-tête commun (machine, RAM, TOS, empreinte de la ROM), le moniteur
  branché (straps M1:M0 de `$FF8006`), le coprocesseur (aucun, MC68881, MC68882), puis
  l’identité des disques IDE et SCSI (empreinte, date et taille des images). Un écart est
  refusé avant toute restauration, avec sa cause.
- Sections, dans l’ordre : `falcon-dsp` (repère d’horloge et cœur du DSP), `falcon-bus`
  (`$FF8007`, DS1287, VIDEL et sa trame verrouillée côté Shifter), `crossbar`,
  `falcon-ide`, `falcon-scsi`. Les échéances `DSP`, `XBAR`, `IDE` et `SCSI_F` sont dans
  celle du Scheduler, qui porte toutes ses sources sur ce profil.
- Image du VIDEL : l’entrelacé ne rend qu’un champ par trame, l’autre persiste ; elle est
  donc dans l’état (1,23 Mo en VGA 640 × 480), jusqu’à 896 × 640 pixels (`Videl::kMaxStatePicture`).
  Au-delà, depuis le format v116, elle n’y est pas : la trame suivante la redessine, et l’entrelacé
  garde l’autre champ à l’écran. Le cœur libretro réserve dans sa borne cette taille maximale, et non
  les 2048 × 1024 que le VIDEL peut présenter. En pleine trame, l’image
  affichée (celle de la trame précédente, que le VIDEL redessine) l’accompagne quand elle
  en diffère, pour qu’une reprise montre ce que montrait la sauvegarde. Ce
  tampon présenté porte aussi son aspect et ses limites de cadrage depuis la
  v93. Les états v91 et v92 utilisent la géométrie enregistrée quand ces
  données manquent.
  Le tampon ARGB du Shifter ST, inutile au Falcon, n’y est plus depuis la v75.
- Au chargement, les lignes GPIP5 (IDE, SCSI) et GPIP7 (SNDINT) sont re-dérivées des
  puces, au dernier niveau qu’elles ont signalé, et posées sans front
  (`Mfp::restoreFalconLines`) : un front déjà vu est dans l’IPR restauré. GPIP3 (DSPINT du
  port DSP) est constante à 1 depuis le 2026-12-05 : rien à re-dériver. TAI et l’IPL
  sont dans les états du MFP et du CPU. Le repère d’horloge du DSP est borné : un retard de
  plus de 2^26 cycles DSP sur l’horloge du bus est refusé.
- États autonomes : les calques d’écriture des unités IDE suivent ceux du SCSI, sur le
  Falcon seulement. Le retour arrière est refusé quand un disque IDE ou SCSI est monté,
  comme avec un disque ACSI.

Recette : `python3 tools/run_falcon_state.py` (`--quick` au palier complet). Pour chaque
scénario, l’exécution continue imprime l’empreinte de l’état complet ; une reprise à la
trame M doit rendre les mêmes empreintes. `--save-state-test` complète, la sauvegarde
placée en pleine trame par `--state-test-steps`, et chaque scénario exige qu’un point
tombe dans son activité : DSP en exécution, son DMA en lecture, commande IDE en cours,
DMA SCSI en cours.

## Options et réglages par frontend (headless, GUI, libretro, Android, web)

- **Headless.** `--monitor`, `--fpu [68881|68882]`, `--ide`, `--ide2`, `--scsi` ; `--acsi`
  est refusé. `--from-cfg` relit les clés du GUI : `falcon_monitor=`, `fpu=`,
  `fpu_model=`, `ide=`, `ide2=`, `ide_order=`, `ide2_order=`, `scsi=`, `scsi1=` à `scsi6=` et `falcon_output=`.
- **GUI.** Page Machine : support du coprocesseur (Mega STE, Falcon) et modèle MC68881 ou
  MC68882 (TT, Falcon). Page Memory : 1, 4 ou 14 Mio. Page Screen : moniteur VGA, RGB, TV
  ou mono, avec redémarrage. Page Hard disks : IDE maître et esclave, SCSI cibles 0 à 6,
  pas d’ACSI. Une image de disque dur déposée va au maître IDE, un `.scsi` au 5380. Page
  Sound : sortie écoutée (casque, moniteur, haut-parleur interne), clé `falcon_output=`,
  appliquée à chaud. La barre d’état nomme le disque IDE ou SCSI monté, la cadence de trame
  du VIDEL et le moniteur (« 60 Hz VGA »). La fenêtre du CPU s’intitule « CPU 68030 », la
  page Memory a son aide propre (1, 4 ou 14 Mio, pas de TT-RAM). L’explorateur de bitmaps suit l’écran du
  VIDEL : base, profondeur (1, 2, 4, 8 plans ou 16 bits RGB565), pas d’une ligne (LWD + LOF)
  et palette (STE en mode compatible, Falcon sinon, banque de SPSHIFT), lus par des
  accesseurs sans effet de bord (`videlBitmapLayout`, `videlBitmapPalette`).
- **Cœur libretro.** Machine `Falcon030`, options `neost_falcon_monitor` (VGA, RGB, TV) et
  `neost_falcon_fpu` (aucun, MC68882, MC68881) ; le monochrome reste `neost_monitor`. La
  NVRAM du DS1287 sort en `RETRO_MEMORY_SAVE_RAM` (50 octets, comme celle du TT). Une image
  `.ide` va au port IDE, maître puis esclave (ordre des octets : option `neost_ide_order`,
  [Disque IDE](#disque-ide)) ; `.scsi`, `.shd` et les autres images de disque dur vont au 5380, dans l’ordre du
  68030 comme sur le TT ; `.acsi` et `.ahd` sont refusés (`mountHardDisk`, `src/libretro/neost_libretro.cpp`).
  Géométrie et cadence du VIDEL sont annoncées par `SET_GEOMETRY` et
  `SET_SYSTEM_AV_INFO`, comme pour les autres profils ; le son vient du Crossbar.
  `tools/run_libretro.py` (cas `falcon_state`) le démarre sous EmuTOS 512 Kio.
- **Android** (2026-12-04) : entrées « EmuTOS 512K US/FR - Falcon030 » de la
  page ROM, réglages RAM (1, 4, 14 Mio), moniteur (VGA, RGB, TV, mono) et sortie écoutée
  dans `files/data/machine.cfg` ([README du paquet](../packaging/android/README.md#réglages-du-tt030-et-du-falcon030)).
  L’image du VIDEL passe par la texture GLES2, réallouée à chaque changement de taille,
  avec la règle d’aspect du web (320 × 480 et 640 × 480 en 4:3). Page DRIVES : disque dur
  sur l’IDE maître (démarrage à froid), disque compact `.iso` ou `.cue` sur la cible SCSI 6.
  Pas de coprocesseur.
- **Web** (2026-12-04) : `?machine=falcon`, `?mem=1m|4m|14m` (défaut 4), `?monitor=vga|rgb|tv`
  et le bouton *Screen* pour le mono ; la page ne propose que les tailles du modèle et
  montre le choix du moniteur sur le Falcon seul. EmuTOS 512 Kio préchargé
  ([paquets](#emutos-512-kio--paquets-et-durée-du-démarrage)). *Hard disk image…* monte une image sur l’IDE maître et *CD
  image…* une `.iso` ou une `.cue` avec ses fichiers sur la cible SCSI 6, fournies par
  l’utilisateur. Banc : `node tools/check_web_jspi.mjs --only machines,drives`.
- **Borne** : `machine=falcon` dans `neost.cfg` ([KIOSK.md](KIOSK.md#tt030-et-falcon030)).
- **Débogage** (2026-12-04) : fenêtre *Chips* — DSP56001 (registres, port hôte, SSI/SCI,
  P: désassemblé, mémoires X/Y/P, pas à pas, points d'arrêt), VIDEL (registres, image,
  cadence), Crossbar (matrice, horloges, DMA), IDE, 5380, SCC, NVRAM éditable
  ([NVRAM et DS1287](#nvram-et-ds1287)), PMMU et FPU. Headless : `--inspect-at N VUES`,
  `--dsp-break HEX` ([DEV.md](../DEV.md#débogage-headless-loutil-n1)). Essayé dans le vrai
  GUI sous TOS 4.04 (2026-12-05) : pause, *Step DSP*, point d'arrêt posé d'un clic sur la
  boucle `jmp p:$0051` (« stopped on P:0051 »), retiré, reprise.

## Disque IDE

Le port `$F00000-$F0003F` porte deux unités ATA, maître et esclave, sur
des images brutes : `--ide IMG` et `--ide2 IMG` dans le headless. Le
contrôleur est présent sur tout Falcon, disque monté ou non ([B] Service Guide
C303062-001 § 2.3.12 : « The FALCON030 is equipped with an IDE interface », sélections
fournies par le COMBEL) : la plage ne
fait plus d’erreur de bus ([F] sans unité branchée : à trancher par une lecture de `$F00000` sur un
Falcon sans disque).

- [B] Câblage, schéma Falcon030 rév. A (archive.org
  `Atari_Falcon030_Schematic_Rev_A_undated`, lu sur image) :
  - feuille 4, connecteur P6 : DATA0-15 vont droit sur DD0-15. ADDR2-4
    donnent le registre, IDECS0/1 le bloc ; IORDY, DMARQ, DMACK- et CSEL ne
    sont pas câblés ;
  - feuille 2 : INTRQ passe par un inverseur et un ET avec l’IRQ du FDC
    vers I5 du MFP ; IOA7 du YM-3439 tient RESET- quand il vaut 1.
  - Le port A du PSG vaut `$FF` au reset : les unités restent occupées
    jusqu’à ce que TOS 4 ou EmuTOS écrive IOA7 à 0. [D] Hatari `src/psg.c:223` @ `36a8acf0`.
    [B] Fiche YM2149 (Yamaha, `YM2149_199209.pdf`, SHA-256 `a4b946bf…`), Broches § 3 : le reset met tous les
    registres à 0 ; § 8 : IOA7-0 et IOB7-0 ont un rappel. R14 revient donc à 0 et ce sont les
    rappels qui tiennent les lignes hautes (`YM2149::reset`).
- Les registres 8 bits sont aux adresses impaires ([D] Hatari `src/ide.c:124-150` @ `36a8acf0`,
  `fcha2io` ; déduit du câblage [B] ci-dessus, DD7-0 sur la voie impaire). La donnée est un cycle
  de 16 bits : l’octet pair du secteur, sur DD7-0, arrive dans l’octet
  impair de la mémoire. L’image est donc le support physique. Un disque
  formaté par un Falcon y apparaît retourné par paires d’octets, comme vu
  d’un PC.
- Une image au format du 68030 est reconnue au montage à sa table de
  partitions AHDI : identifiant (`GEM`, `BGM`, `XGM`…) lisible tel quel en
  `$1C7`, là où TOS le lit en mémoire. Un disque Falcon copié dans l’ordre
  du disque le montre croisé, condition que [D] Hatari `HDC_PartitionCount`
  @ a03cd7c3 teste dans l’autre sens. Les mots sont alors échangés à chaque
  lecture et écriture ; le journal le dit (`[ide] unit N: image in 68030
  byte order`). Une signature MBR ne tranche pas (55 AA est aussi l’ordre
  d’un disque PC) : une telle image reste dans l’ordre du disque.
  `--ide-order ID=auto|ata|cpu` impose l’ordre d’une unité (0 maître, 1
  esclave), comme `--ide-swap` chez Hatari ; le journal dit alors
  « (forced) ». Le GUI l’offre sur la page Hard disks (liste *Byte order*
  sous chaque unité, clés `ide_order=` et `ide2_order=` relues par `--from-cfg`,
  unité montée redémarrée), le cœur libretro par l’option `neost_ide_order`
  (posée au montage ; l’annonce du montage dit « 68030 byte order »). TOS 4.04 n’exécute plus un secteur racine retourné à
  contresens ; EmuTOS 512k monte C: dans les deux ordres, car il reconnaît
  un câble croisé.
- Le GEMDOS hôte place ses lecteurs après les partitions IDE, lues dans
  l’ordre du 68030 quel que soit l’ordre de l’image ([D] Hatari
  `gemdos.c:758` et `HDC_PartitionCount` @ a03cd7c3). Le headless en donne
  le compte (`Falcon IDE: N partition(s) detected`).
- [B] Le protocole suit le brouillon ATA-1 X3T10/791D rév. 4c :
  - commandes : IDENTIFY, READ/WRITE SECTORS et MULTIPLE, SET MULTIPLE,
    READ VERIFY, SEEK, RECALIBRATE, INITIALIZE DRIVE PARAMETERS,
    DIAGNOSTIC, READ/WRITE BUFFER, gestion d’énergie et SET FEATURES ;
  - signaux : SRST et nIEN.
  - L’esclave absent suit la méthode 1 d’ATA-2 et ATA-3 : le maître
    répond, Status vaut `00h` et la commande est ignorée.
  - Les commandes postérieures à l’ATA-1 (LBA48, FLUSH CACHE) sont
    refusées par ABRT. Une unité peut aussi être un lecteur de CD-ROM ATAPI :
    voir [Lecteur de CD-ROM](#lecteur-de-cd-rom).
  - Le reset logiciel efface la traduction d’INITIALIZE (§ 8.1 b, p. 36) et
    désactive le mode MULTIPLE, sauf après SET FEATURES 66h (§ 9.23, p. 52) ;
    CCh rétablit le retour aux valeurs d’usine. ATA-2 et ATA-3 laissent ce
    choix au disque, ATA-1 le tranche.
- [B] SET FEATURES 03h suit ATA-2 X3T10/0948D rév. 4c § 7.29 p. 52–53 et
  ATA/ATAPI-4 T13/1153D rév. 18 § 8.37 p. 161–164, tables 19 et 20.
  Le disque et le CD annoncent PIO 2, sans DMA ni désactivation d’IORDY.
  Sector Count accepte le défaut 00h et les modes PIO 0 à 2 (08h à 0Ah).
  Le bit 10 du mot 49 est nul, donc 01h est refusé. PIO 3 et au-delà
  exigent IORDY. Les 252 valeurs non prises en charge rendent ABRT.
  [F] Le débit reste identique entre les trois modes. Pour le vérifier,
  relever sur P6 la période de DIOR- pendant une lecture de 256 mots.
- [B] Seul, le maître reste occupé 450 ms après RESET- ou la mise sous
  tension : il attend le DASP- d’un esclave (ATA-1 § 6.3.4, p. 23 ; ATA-2
  § 8.1.1 d). [F] Les autres délais de BSY sont de 20 µs par commande, 50 µs
  par bloc et 2 ms pour un reset logiciel ou avec un esclave ; la rotation du
  disque n’est pas modélisée. Sans disque, les registres lisent `00h`, comme
  dans Hatari ; sur le fer, le bus flotte. Une mesure sur un Falcon
  trancherait.

Le banc `python3 tools/run_falcon_ide.py` génère ses propres images
et couvre sept scénarios avec les deux ROM disponibles.

1. Une cartouche 68030 lit IDENTIFY en mots et en longs, attend
   l’interruption sur GPIP5, puis écrit et relit un secteur.
2. TOS 4.04 exécute le secteur racine amorçable d’une image dans l’ordre du disque.
3. Forcer `--ide-order 0=cpu` sur cette image l’empêche de démarrer.
4. TOS 4.04 exécute le même disque copié dans l’ordre du 68030, reconnu à sa table AHDI.
5. EmuTOS 512k monte C: et lance `AUTO\FIDE.PRG` sur l’image AHDI.
6. De même sur l’image MBR.
7. De même sur l’image MBR retournée par paires d’octets.

Sur les deux images MBR sans pilote de disque, TOS 4.04 seul conserve
`_drvbits = 3` après 1 500 trames. Le témoin AUTO reste absent.
Le cas avec HDDRIVER 13.02 est décrit dans
[Systèmes et pilotes réels](#systèmes-et-pilotes-réels).
L’état du contrôleur est dans la section `falcon-ide`, l’identité des images dans
l’en-tête ([Sauvegardes d’état](#sauvegardes-détat)).

### Veille du disque IDE

Les commandes d’énergie visent le disque ATA. Le lecteur ATAPI commande
son moteur par START STOP UNIT. Les dix contrôles ci-dessous se rejouent
avec les étapes `selftest`, `fuzz-state`, `falcon-ide` et le banc
`tools/run_previous_states.py`.

| n° | Contrôle | Résultat et preuve |
| --- | --- | --- |
| 1 | État du disque | [B] CHECK POWER MODE (E5h ou 98h) rend 00h en Standby, FFh en Active ou Idle. ATA-1 § 9.4 et ATA/ATAPI-4 § 8.6.5. |
| 2 | Commandes immédiates | [B] E0h/94h passent en Standby, E1h/95h reviennent en Idle sans reprogrammer le délai. ATA-1 § 9.11 et 9.26. |
| 3 | Programmation | [B] IDLE et STANDBY programment la veille. Zéro la désactive. Le mot 49 bit 13 annonce la table 14. ATA/ATAPI-4 § 8.12.23 p. 84 et § 8.14.4 p. 103. |
| 4 | Bornes du délai | [B] 1–240 par pas de 5 s, 241–251 par pas de 30 min à partir de 30 min, 252 pour 21 min, 255 pour 21 min 15 s. Pour 253 NeoST choisit 8 h dans la plage 8–12 h. Pour 254, réservé, NeoST choisit ABRT. Table 14. |
| 5 | Inactivité | [B] Une interrogation juste avant l’échéance ne la repousse pas. Après STANDBY, READ VERIFY remet le disque en activité et lance le décompte. ATA-1 § 9.25, ATA/ATAPI-4 § 6.8.2–6 p. 27–29. |
| 6 | Acquittement de SLEEP | [B] E6h/99h lèvent INTRQ. Alternate Status laisse l’interruption active. La lecture de Status l’acquitte et le disque cesse de piloter le bus. Le délai facultatif d’acquittement automatique est absent. ATA/ATAPI-4 § 8.40.8 p. 172. |
| 7 | Deux unités et resets | [B] L’esclave reste accessible pendant le sommeil du maître. Après SRST ou RESET- NeoST applique la recommandation de retour de Sleep vers Standby. Le test couvre aussi un délai expiré juste avant RESET-. ATA/ATAPI-4 § 6.8.2. |
| 8 | Sauvegarde | Le format 113 conserve le délai, la dernière activité et la phase avant ou après acquittement. Un état plus ancien reprend en activité sans délai. Le banc rejette aussi quatre altérations des champs. |
| 9 | Refus de PACKET | [B] Avec DMA, OVL ou les deux, le lecteur demande encore le paquet. À dix octets DRQ reste haut sans IRQ. À douze octets il signale ABRT, sans exécuter l’éjection demandée. ATA/ATAPI-4 § 8.13.16 et § 8.21.4–6. |
| 10 | Partition DOS | Le banc 68030 génère un MBR avec une partition FAT16 type 04h au secteur 63. Dans les deux ordres d’octets, EmuTOS 512k US pose le bit de C: dans `_drvbits` et lance `AUTO\\FIDE.PRG`. Le décompte pour GEMDOS vaut un. Cela ne démontre ni les partitions étendues ni le comportement d’un lecteur réel. |

Le temps est celui de la machine émulée. Le contrôleur constate une
expiration à la commande suivante ou au reset matériel, sans événement
périodique. Les durées de rotation du disque et de remise en route ne
sont pas modélisées. Pour les mesurer, relever sur P6 le temps entre
la commande de lecture et DRQ après STANDBY, puis refaire la lecture
en Active à la même adresse sur le même disque.

Originaux locaux vérifiés par SHA-256 dans `extern/datasheets/` :

- ATA-1 X3T10/791D rév. 4c, `ATA1_X3T10_791D_r4c.pdf`,
  `29a1568ee9fe200407986adcee933717edec5cc86f66fd365e16a94ca9c3e6a5`.
- ATA/ATAPI-4 T13/1153D rév. 18, `ATA_ATAPI4_T13_1153D_r18.pdf`,
  `7511f308566f5a4b5aa350186390e2ac978490b5f88bb37a03c2a455b0b13e6b`.

## Disque SCSI

Le 53C80 du Falcon (`io/Ncr5380`, le cœur du TT sans son DMAC) répond au DMA ST quand
le bit 3 (HDC) de `$FF8606` est posé : le Falcon n’a pas de port ACSI ([B] Service Guide
C303062-001 § 2.1.6 : le canal DMA ACSI du ST, « modified slightly to accommodate a 5380 SCSI
controller as well as the AJAX FDC » ; § 2.3.1 : le contrôleur passe par le SDMA). Le headless
monte jusqu’à sept cibles avec `--scsi [N:]IMG`.

- [B] Câblage, schéma rév. A, lu sur image :
  - feuille 7, U7 : A0-A2 viennent de CADDR0-2. L’AJAX prend CADDR1/2 : le
    registre du 5380 est donc fourni par les bits 2-0 de `$FF8606`. DRQ et DACK
    passent par HDRQ et ACK, et RESET est relié à XRESET comme MR de l’AJAX ;
  - EOP est tiré au +5 V : pas d’IRQ de fin de compte ; READY n’est pas câblé ;
  - feuille 6, U36 (SDMA) : HDINT et FDINT se fusionnent en DSKIRQ (XDISKINT), puis
    en ET avec l’IDE vers GPIP5.
- [B] Service Guide C303062-001 :
  - p. 23-24 : « DSKIRQ- : FDINT high or HDINT- low make this output low » ;
  - § 2.3.1 : jusqu’à 2 Mo/s. Le Guide note HDINT actif bas, alors que le 53C80
    sort IRQ actif haut (NCR Design Manual § 3, p. 5) sans inverseur. Le logiciel
    tranche : IRQ assertée, GPIP5 bas.
- [C] EmuTOS `bios/scsi.c` : registres `$88`-`$8F`, départ du DMA par `$FF8606 =
  $0000` ou `$0100`. Les DMA ont au moins 512 octets, multiples de 16.
- DMA : adresse et compteur du DMA disquette, sens par le bit 8 ([B] Service Guide § 2.1.6,
  même canal ; [C] EmuTOS ci-dessus). Les octets passent
  à l’échéance `Scheduler::SCSI_F`, à 4 unités par octet, soit le plafond de
  2 Mo/s ([F] débit réel du disque). L’IRQ vient de la non-concordance de phase
  quand la cible quitte DATA IN ou DATA OUT.
- [D] Repris de Hatari :
  - adresse de fin +16 quand le compte s’épuise avant la fin de DATA IN
    (`ncr5380.c:736-745 @ a03cd7c3`, « HDDriver takes this into account ») ;
  - Hatari lève aussi l’IRQ après chaque transfert : non repris, puisque EOP est
    inactif sur le schéma.
- Statut `$FF8606` : bits 15-5 nuls, FIFO non vide, sens ; bit 5 du mode : vidage de la
  FIFO incomplète ([B] SDMA.TXT l. 542-581). Compteur du DMA sur 14 bits ([B] SDMA.TXT
  l. 500-512). Modèle du 2026-12-04.
- [C] Compteur de secteurs sur 14 bits sur Falcon : `MAXSECS_PER_FSCSI_IO` = 16383.
  `$FF860E/F` se relit, bit 3 à 0. TOS 4 et EmuTOS y bouclent avant un DMA SCSI ou
  une écriture disquette. Avant ce lot, la lecture rendait `$FF` : ces deux chemins
  restaient bloqués.
- Cible absente : la puce n’a pas de délai propre ([B] Design Manual § 7). Le pilote
  abandonne après 250 ms ([B] SCSI-2 rév. 10L § 5.7.17).

Recette : `python3 tools/run_falcon_scsi.py`, au palier complet. Elle passe trois juges :

1. une cartouche 68030 programme le 5380 par `$FF8606/$FF8604`, lit un bloc
   par DMA et attend l’IRQ sur GPIP5. Elle reçoit le statut en PIO, puis vérifie
   qu’une cible absente ne rend jamais BSY ;
2. TOS 4.04 exécute le secteur racine amorçable de la cible 0 ;
3. EmuTOS 512k monte C: et lance `AUTO\FSCSI.PRG`.

`tests/falcon_scsi_logic.cpp` couvre :

- les registres, la sélection et READ ou WRITE par DMA ;
- l’ET câblé avec l’IDE ;
- la coupure de DATA IN, le sens contraire et le compteur `$100` ;
- le reset et l’aller-retour de la section d’état `falcon-scsi`.

Elle est la dernière section du Falcon ; l’identité des médias est dans l’en-tête et
l’échéance `SCSI_F` en vol dans celle du Scheduler ([Sauvegardes d’état](#sauvegardes-détat)).

## Lecteur de CD-ROM

Les [dix contrôles des pages de mode](CDROM_MODE_PAGES.md) détaillent
les refus de MODE SELECT, le type de support retourné par MODE SENSE
et le cas d’une limite de transfert ATAPI d’un octet.

Un lecteur de CD-ROM lit une image ISO 9660 (blocs de 2 048 octets) ou une feuille `.cue`
(pistes de données et audio, voir [Audio CD](#audio-cd)), en lecture seule.
Il se branche de deux façons, sur le même jeu de commandes MMC (`io/CdRom`) :

- en ATAPI sur le port IDE : `--ide-cd 0=disque.iso` (maître) ou `1=` (esclave),
  à la place d’un disque de la même unité ; `--ide-cd 1=` seul branche un
  lecteur vide ;
- en SCSI sur le 5380 : `--scsi-cd N=disque.iso`, N de 0 à 6, sur un ID libre.

`Machine` offre `connectIdeCdRom`, `changeIdeCdRom`, `connectScsiCdRom`,
`changeScsiCdRom` et `disconnectScsiCdRom`. Le branchement valide l'image CD avant de
retirer le disque dur ou le lecteur déjà en place. Changer de disque se fait à chaud
et lève l’unit attention ; l’éjection est refusée si l’invité a posé PREVENT, sauf si
elle est forcée.

Si l'hôte remplace ou éjecte le CD pendant une phase de données, NeoST termine la
commande par CHECK CONDITION avec le sense UNIT ATTENTION (support changé, `28h`,
sauf unit attention de mise sous tension en attente). L'ATAPI retire DRQ et annule
le bloc différé ; le SCSI passe en STATUS, avec REQ tenu bas tant que l'ACK de
l'ancienne phase est encore haut. Le changement de fichier côté hôte est une
convention de NeoST. `tests/cdrom_logic.cpp` vérifie les refus, l'éjection pendant
une lecture, l'insertion entre deux blocs ATAPI et la sauvegarde dans ces transitions.
Ce changement à chaud date du 2026-12-06 (lecteur : 2026-12-04). L'unit attention est levée à la mise sous
tension, au RST du bus SCSI et au changement de disque ([B] SCSI-2 10L, SFF-8020i 2.6, MMC 10A).

Depuis le 2026-12-26 : READ et READ CD à cheval sur deux modes rendent les blocs valides, puis une erreur ; SET CD
SPEED retient 1X ou 2X, relu en page 2Ah, sans effet sur le débit [F] ; le dernier secteur audio incomplet d'une
`.cue` est complété de zéros ([B] MMC p. PDF 49, SFF 8020 p. PDF 207, guide CDRWIN p. PDF 236).

Dans le GUI, page Hard disks : la case *ATAPI CD-ROM drive* fait d’une unité IDE du
Falcon un lecteur, la liste *SCSI CD-ROM drive* en branche un sur un ID SCSI libre du TT
ou du Falcon ; les deux redémarrent la machine. Le disque se change à chaud (images
`.iso` ou `.cue` déposées dans `hd/`, ou chemin tapé) ; quand l’invité a verrouillé le tiroir,
l’éjection devient forcée. Clés `neost.cfg` : `ide_cd=ISO`, `ide2_cd=ISO` et
`scsi_cd=ID:ISO`, écrites seulement quand le lecteur est branché (ISO vide : lecteur sans
disque), relues par `--from-cfg`. Le cœur libretro prend un contenu `.iso` ou `.cue` (SCSI ID 6
ou ATAPI, disques suivants dans Disc Control) : voir LIBRETRO.md, « Disque compact ». Disque dur,
CD et TT-RAM se règlent aussi depuis les menus Android et web.

Le disque inséré après une éjection forcée reste verrouillé : NeoST
tient PREVENT pour un état du lecteur (dans le GUI, la page affiche « locked by the Atari » et refuse
une insertion tant que l'éjection n'est pas forcée). [B] SFF-8020i rév. 2.6 p. 135–136
prévoit ALLOW ou un reset matériel pour lever le verrou d’un lecteur ATAPI
qui en dispose. Le bouton ordinaire est inopérant sous PREVENT. [F] Le
contournement mécanique d’urgence reste à vérifier sur un lecteur de série
en relisant le bit Lock State de la page 2Ah après réinsertion sans reset.

- [B] Éjection interdite. En SCSI, MMC rév. 10A, table A.1 p. 139 donne
  `05 53 02`. Le profil ATAPI de NeoST suit SFF, tables 84–85 p. 136
  et 156 p. 198, qui donnent `02 53 02`, même si le tiroir est vide.
- [B] Après ouverture puis chargement d’un disque par START STOP UNIT,
  la transition vers l’état prêt signale un changement possible du support
  (SFF § 10.6 p. 90–91, p. 185 et MMC table A.1 p. 137). Le premier TEST
  UNIT READY renvoie CHECK CONDITION. REQUEST SENSE donne `06 28 00`,
  puis le second TEST UNIT READY passe. INQUIRY conserve la notification.
  Refermer à vide ou commander la fermeture d’un tiroir déjà fermé ne la crée pas.
- [B] MECHANISM STATUS, MMC table 17 et p. 29. Le bit Door open suit
  le tiroir. À vide, MODE SENSE le confirme par le type 70h fermé ou 71h ouvert.

- [B] Protocole ATAPI, ATA/ATAPI-4 rév. 18 et SFF-8020i rév. 2.6 :
  - signature `14h/EBh` et Status `00h` après tout reset ; IDENTIFY DEVICE
    et READ SECTOR(S) refusés avec la signature ;
  - IDENTIFY PACKET DEVICE : mot 0 = `85C0h`, sans DMA, puisque DMARQ n’est
    pas câblé ;
  - le mot 82 ne déclare ni cache d’écriture, ni lecture anticipée, ni
    gestion d’énergie ATA. Le lecteur rend ABRT pour ces fonctions.
    Le paquet START STOP UNIT commande le moteur (§ 6.8 p. 27).
    Les modes DMA et OVL sont absents du mot 49 (§ 8.13.16 p. 100).
    Le lecteur reçoit les six mots du paquet avant de signaler ABRT,
    avec REL à 0, I/O et C/D à 1 (§ 8.21.4 et 8.21.6 p. 119, 122–123) ;
  - PACKET : DRQ du paquet sans INTRQ, en 50 µs au plus ; blocs DRQ bornés par
    le compte d’octets, pair sauf le dernier, avec la raison d’interruption ;
    statut final avec CHK et la clé de sense dans Error, plus ABRT pour
    ILLEGAL REQUEST ;
  - DEVICE RESET acceptée même BSY, sans unit attention ; SRST pose la
    signature.
- [B] Commandes, SCSI-2 rév. 10L § 7-9 et 14, MMC rév. 10A : TEST UNIT READY,
  REQUEST SENSE, INQUIRY (ATAPI : versions `00h/21h` de SFF-8020i), READ
  CAPACITY, READ(10), READ(12), READ CD et READ CD MSF (données seules), SEEK,
  READ TOC (formats 0, 1 et 2, LBA ou MSF), READ SUB-CHANNEL, READ HEADER,
  MODE SENSE(10) et MODE SELECT(10) (pages 01h, 0Dh, 2Ah ; sans descripteur
  de bloc), PREVENT, START STOP, MECHANISM STATUS, STOP PLAY/SCAN, SET CD
  SPEED. Le SCSI ajoute READ(6), SEEK(6), MODE SENSE(6) et MODE SELECT(6),
  avec un descripteur de bloc, et le LUN. Les commandes audio sont décrites
  sous [Audio CD](#audio-cd).
- [D] Hatari `ide.c @ a03cd7c3` ne sert pas les formats 0 et 2 de READ TOC
  (`FIXME`, l. 1796 et 1812) et ne pose jamais ABRT : écarts.
- [F] Le lecteur répond sans temps d’accès ni rotation (délais IDE ci-dessus) ;
  les débits annoncés par la page 2Ah sont ceux d’un double vitesse.

Recette : `python3 tools/run_cdrom.py`, au palier complet. Une cartouche 68030
joue le pilote, registre par registre, sur une ISO forgée par le banc. Elle suit le
PVD jusqu’au répertoire racine, puis jusqu’au fichier témoin. Le banc juge la mémoire
vidée en fin de course : signature, IDENTIFY, sense, TOC, données, PREVENT et
éjection. Il couvre l’ATAPI maître, l’ATAPI esclave derrière un disque ATA, le SCSI du
TT et celui du Falcon. Il rejoue aussi un état pris en pleine commande ATAPI ou SCSI
(`--state-test-when ide|scsi`). `tests/cdrom_logic.cpp` donne les tables de vérité du
lecteur nu, de l’ATAPI et de la cible SCSI.

Pilotes réels : MetaDOS 2.3 + `FALCON.BOS` (Falcon, TOS 4.04 et EmuTOS) et MetaDOS 2.60 + `CDARGEN.BOS` (TT, EmuTOS)
lisent le fichier témoin à l'octet ([Systèmes et pilotes réels](#systèmes-et-pilotes-réels)). MetaDOS 2.60 +
`CDARGEN.BOS` lit aussi le témoin exact sous TOS 3.06 depuis la rafale de cache réservée à la TT-RAM
([TT030](TT_BRINGUP.md#lecteur-de-cd-rom)).

### Audio CD

Une feuille `.cue` (CDRWIN) décrit un disque mixte : `FILE` BINARY, MOTOROLA ou WAVE (PCM
16 bits stéréo à 44 100 Hz), pistes `AUDIO`, `MODE1/2048`, `MODE1/2352`, `MODE2/2336` et
`MODE2/2352`, `INDEX` 00 à 99, `PREGAP`, `POSTGAP`, `FLAGS`, `CATALOG`, `ISRC` et sessions
(`REM SESSION nn`, convention de fichier IsoBuster prise en charge par `io/CdImage`).
Le guide CDRWIN 3.8, annexe A p. B-13, définit seulement `REM` comme commentaire.
Le lecteur joue les pistes audio :

- [B] SCSI-2 rév. 10L § 14.2 et MMC rév. 10A : PLAY AUDIO(10), PLAY AUDIO(12), PLAY AUDIO
  MSF (départ `FF:FF:FF` = position courante), PAUSE/RESUME, STOP PLAY/SCAN ; PLAY AUDIO
  TRACK INDEX en SCSI seulement ([B] SFF-8020i table 37 ne l’a pas). READ SUB-CHANNEL rend
  le statut audio (`11h` en lecture, `12h` en pause, `13h` et `14h` une seule fois puis
  `15h`, [B] MMC § 5.1.12.1), la piste, l’index, l’adresse relative (négative dans le
  pré-gap), le MCN et l’ISRC. READ TOC sert toutes les pistes, et les formats 1 et 2
  plusieurs sessions (point B0h entre deux sessions).
- [B] Page `0Eh` (SCSI-2 § 14.3.3.1, SFF-8020i tables 60-62) : SOTC, choix des voies et
  volume par port, `20 log(niveau/256)` ; Immed vaut toujours 1.
- [B] READ(10) dans une piste audio donne BLANK CHECK / `64h` en SCSI (SCSI-2 § 14.1.7)
  et ILLEGAL REQUEST / `64h` en ATAPI. Pour READ CD et READ CD MSF, un type incompatible
  donne `05 64 00` sur les deux ports (MMC table A.3 p. 144).
  [READ CD](CDROM_MODE_PAGES.md#lecture-de-secteurs) sert les tranches du secteur brut de la
  table 39 de MMC, des pointeurs C2 nuls puis le sous-canal Q formaté, seuls ou ensemble ;
  l’EDC/ECC d’une image de 2 048 octets n’est pas recalculé, la demande est refusée.
- La position avance de 75 secteurs par seconde de temps machine ([B] MMC rév. 10A § 4.1.1 :
  « each frame (F field unit) is played in 1/75th of a second »). Elle se calcule à la date
  de chaque commande et de chaque échantillon, sans événement du Scheduler.

Le son sort par la prise analogique du lecteur. Le Falcon n’a pas de baie de CD interne
([B] Service Guide C303062-001 § 1.1, liste des équipements : un lecteur de disquette et un
disque IDE interne en option, aucun lecteur de CD).
[B] Le Toolkit Falcon030, Hardware.33 (2/1/93), branche la sortie ligne d’un lecteur de CD
sur la prise micro, à travers 200 kΩ. Le son passe alors par l’ADC du codec et `$FF8938`
doit choisir le micro ; TOS choisit le PSG. Le Service Guide nomme aussi « Audio In » la
broche 9 de la prise vidéo ([B] § 2.2.1.7) et la mêle au PSG avant le codec (§ 2.2.2.1) ; le
schéma rév. A ([B], feuilles 2, 3 et 8) n’a pourtant aucune entrée sur ce mélange (le net
AUDIOS ne relie que le YM et le codec) et sa broche 9 reçoit la sortie AUDIO de
l’amplificateur U21. NeoST la modélise d’après le Service Guide, silencieuse, sur option
(`Machine::falconAudioIn`, `--falcon-audio-in WAV`, `--cd-audio audioin`, mono) ; `line`
reste le défaut [F], tranché par le schéma d’une carte de série. Le TT n’a
pas d’entrée audio d’après la chaîne du FSM § 2.3.2 (PSG et son DMA vers le LMC1992).
D’où quatre réglages, hors état (`--cd-audio`, `cd_audio=`, liste *CD audio* du GUI, option
`neost_cd_audio` de libretro ; `audioin` n’est pas offert par libretro) :

- `line` (défaut) : la sortie ligne du lecteur est mêlée côté hôte à la sortie ligne du TT ou
  au casque du Falcon, comme un lecteur externe branché au même amplificateur ;
- `mic` (Falcon) : la prise micro, par `Crossbar::micLevel` ; le Crossbar n’est pas modifié ;
- `audioin` (Falcon ; `--cd-audio`, `cd_audio=audioin` relu et réécrit par `neost.cfg` et
  `--from-cfg`, entrée « Falcon Audio In (with the PSG) » de la liste du GUI depuis le
  2026-12-05) : l’entrée « Audio In », les deux voies du lecteur
  mêlées en une broche mono, par la voie PSG de l’ADC et l’additionneur. `run_cdrom.py` la
  juge avec une piste en phase : sinus entendu quand l’ADC écoute le PSG, silence quand il
  écoute le micro (des voies opposées s’y annuleraient) ;
- `off` : rien.

Niveaux du CD sur Falcon ([B] Toolkit v1.1, Hardware.31 et .33, lus en image le 2026-12-27) : un lecteur sort 1 V
efficace et le casque 3 V crête à pleine échelle, soit −6,5 dB en `line` ; en `mic`, 200 kΩ devant 1,77 kΩ et un ADC
qui sature à 0,1 V efficace au gain 0 donnent −21 dB, que le gain 14 du codec rattrape. En facteurs : ×0,088 par
l’entrée micro, ×0,471 par la nappe interne (niveaux du 2026-12-27). Sur TT, la pleine échelle
commune reste [F]. Pas de temps d’accès : la lecture part à la date de la commande. READ, SEEK et
READ CD arrêtent la lecture audio, puisqu’un lecteur n’a qu’une tête. Une pause coupe le son à
la date de la commande, et non à la fin du bloc. Entre deux sessions, l’intervalle est de
11 400 blocs puis 6 900. Ces nombres viennent du Livre Orange, qui n’est pas archivé ici.
Son équivalent publié l’est : [B] ECMA-394 (CD-R, 1re éd., déc. 2010, SHA-256 `a17af091…`)
§ 5.7.1 donne la sortie de session, 1 min 30 s après la première (6 750) puis 30 s (2 250), et
§ 5.6.5.1 le pré-gap de 2 s (150). [F] L’entrée de la session suivante, 1 min (4 500), reste sans
source (`io/CdImage.cpp`) : tranchée par la « Multisession Compact Disc Specification ».

Recette : `python3 tools/run_cdrom.py`. Le banc forge un disque mixte : l’ISO du banc, puis
un sinus de 441 Hz dont la voie droite est l’opposée de la gauche. Une cartouche joue
150 secteurs par PLAY AUDIO(10) et interroge le sous-canal jusqu’à `13h`, puis `15h`. Le dump
son doit porter 2 s de sinus : 0,345 FS RMS en sortie ligne, sur le TT comme sur le Falcon,
et 0,069 FS RMS par la prise micro. Il reste muet avec `off` et quand l’ADC écoute le PSG.
Un état pris en pleine lecture se relit à l’octet (`--state-test-when cdaudio`) : une course reprise aux
trames 37, 60 ou 93 retrouve la mémoire 68030 de la course entière et, segments WAV concaténés, chaque échantillon
gauche et droit (128 403 paires stéréo sur 160 trames, TT à cadence fixe ; le premier bloc WAV reprend la fraction
de période du début de trame sauvegardé). Limite : avec des lignes de longueur variable, l’horloge absolue peut
s’écarter de la somme des durées nominales du mélangeur ; le banc ne garantit pas l’égalité dans ce cas.

## Falcon030 avec DFB1 à 50 MHz

Le modèle **Falcon030 + DFB1 50 MHz** installe un MC68030, 14 Mio de ST-RAM et 64 Mio de SDRAM locale. La page Memory propose aussi les barrettes de 128 Mio. En headless, ajouter `--machine falcon --mem 14m --falcon-cpu dfb1`. Le profil garde le DSP à 32 MHz, la vidéo du Falcon et le support de FPU vide. Le menu privilégie EmuTOS 512 Kio, qui inscrit les 64 Mio dans GEMDOS dès le démarrage (`_ramtop = $05000000`). TOS 4.04 Atari démarre également, mais requiert un pilote pour déclarer cette mémoire. [Configuration matérielle du constructeur](https://github.com/dh219/DFB) · [Démarrage sous TOS 4.04](https://www.exxosforum.co.uk/forum/viewtopic.php?t=6366)

Le profil représente la DFB1 révision 5, firmware `5db49bbc`, carte mère standard, cavalier FLASH désactivant la ROM locale et accélération autorisée. Les conversions d'horloge utilisent le quartz de la carte mère et un oscillateur local indépendant de 50 000 000 Hz. Le compteur de démarrage autorise l'accélération après 2²¹ périodes de 500 kHz. Un accès carte mère repasse sur XCPUCLK. Le multiplexeur utilise les fronts descendants des deux sources et conserve l'horloge lente après XDTACK. Le DSP présente un port de 8 bits, la ST-RAM un port de 16 bits et la SDRAM à partir de `$01000000` un port de 32 bits. Seule la SDRAM accepte la rafale alignée du 68030. [D] Verilog du CPLD, lu dans la copie locale `extern/datasheets/exxos/Falcon-DFB/DFB1/ise/` @ `ad24fc55` (identité avec `5db49bbc` non vérifiée) : `dfb1r5.v:73-84` (compteur de 21 bits sur KHZ500), `:163-168` (retenue après XDTACK), `:247-251` (DSACK par cible), `clockmux.v:39-40` (fronts descendants), `sdram.v:118` et `:277` (rafale, STERM). [B] `README.md` l. 22 du constructeur : carte essayée de 32 à 50 MHz ; [F] la valeur exacte de l'oscillateur est celle du profil, à trancher par le marquage de l'oscillateur de la carte modélisée. [Décodage et signaux du CPLD](https://github.com/dh219/DFB/blob/5db49bbc1469ebcb8d94ff5feaa1dc676c0ef158/DFB1/ise/dfb1r5.v) · [Multiplexeur](https://github.com/dh219/DFB/blob/5db49bbc1469ebcb8d94ff5feaa1dc676c0ef158/DFB1/ise/clockmux.v) · [Contrôleur SDRAM](https://github.com/dh219/DFB/blob/5db49bbc1469ebcb8d94ff5feaa1dc676c0ef158/DFB1/ise/sdram.v)

Le registre de version se lit par mot à `$00F1DFB0` sur D7..0. La configuration et le port SPI sans périphérique répondent aux décalages 2, 4 et 6 ([D] `dfb1r5.v:149` et `:320-335` @ `ad24fc55`, même copie : décodage `$00F1DFBx`, version `$01`). Les sauvegardes identifient la carte et la taille de sa RAM. Dans Hangar, avec DSP et DMA son actifs, le test de reprise retrouve le même écran et le même état sérialisé.

[C] Le [JEDEC U68](SILICIUM_MESURES.md#deux-chemins-dans-u68) sélectionne DL1AS ou DL2AS selon HIGHZ pour produire DSPDS. Le listing texte de 1997 omet le second chemin. [A] La capture DFB1 de Badwolf montre un délai supplémentaire entre DL1AS et DSPDS. Sa révision et son firmware restent à identifier.

**Précision du minutage [F].** NeoST compte les transactions, avec une estimation du front d'acquittement et du crédit de cycles déjà compté par Moira. La phase de rafraîchissement SDRAM, les délais de propagation électriques et l'arbitrage complet des broches du connecteur restent à confronter à une capture sur cette révision. Les options de flashage de la ROM et le branchement d'un périphérique SPI sortent de la configuration décrite ici. [Mesures dans Hangar et sur le port DSP](PERFORMANCE.md#badmood-201-sur-dfb1-à-50-mhz)

## Falcon à 68040 générique

**Ce n'est pas une carte réelle.** `--falcon-cpu 68040` (ou `68lc040`) remplace le 68030 par un
68040 nu, avec un espace d'adresses de 32 bits et de la RAM rapide en `$01000000`, à la manière
de `--cpulevel 4` d'Hatari. Ni Afterburner040 (aucun manuel, schéma ni registre publics) ni
CT60 (68060, hors périmètre) : aucun registre de carte, aucune ROM de carte, aucun minutage
relevé. Voir l’[étude préalable](archive/ETUDE_ACCELERATEURS_FALCON_040_060.md) et les
[sources et chronogrammes propres aux CT60 et CT63](CT60_SOURCES.md).

```sh
./build/neost-headless roms/etos512us.img --machine falcon --falcon-cpu 68040 \
    --tt-ram 16m --mem 4m --frames 1500 --screenshot bureau.ppm
python3 tools/run_falcon040.py [--cpu 68lc040]      # banc, palier complet
```

Clés `falcon_cpu=68030|68040|68lc040` et `falcon_cpu_mhz=16|32` de `neost.cfg`, lues par le
GUI et `--from-cfg` ; `--falcon-cpu-mhz 32` en headless. La page Machine du GUI n'a pas de contrôle
pour le processeur ni la fréquence ([TODO](../TODO.md), « Falcon à 68040 générique : restes ») : passer par ces clés
ou par le modèle « Falcon 040 » de la barre d'outils et de la page web (`src/core/MachinePresets.cpp`). `--fpu` est ignoré (pas d'interface coprocesseur sur le 68040).

Un reset à chaud conserve le contenu de la RAM rapide. Un reset à froid ou une
reconfiguration du même profil efface son contenu et conserve sa taille. Le changement de
type de machine retire la RAM rapide du profil quitté. En revenant au Falcon, le GUI
réapplique le processeur, la fréquence et la taille configurés. Si un chargement d'état
échoue et que le retour à l'état précédent échoue aussi, NeoST redémarre avec le même
processeur, la même fréquence et la même taille de RAM rapide.

| Point | Modèle | Grade et source |
|---|---|---|
| Processeur | `CPUModel::M68040` / `M68LC040` de Moira, non cycle-exact (table du 68020) | [D] Moira `MoiraTypes.h:96-98` @ 5011f37f |
| Horloge | 16 MHz (32 sur demande), insensible au bit 0 de `$FF8007` | [D] Hatari `src/ioMemTabFalcon.c:122-133` @ 36a8acf0 ; [F] pour une carte générique |
| Bus | DSACK 32 bits partout ; la « carte » découpe vers le bus de 16 bits | [B] M68040UM/AD Rév. 1 (1993, SHA-256 93741393…) § 7.2 p. 7-3 |
| Durées | RAM rapide au temps de table ; carte mère : 4 horloges par cycle de 16 bits (8 à 32 MHz), un long en deux cycles | [F], sonde `cpu.card040.motherboard_cycle` ; [B] CT60 Hardware Guide Rév. 5.2 (R7b) pour les deux cycles AS d'un long |
| Plan mémoire | carte mère en `$00xxxxxx` et en image `$FFxxxxxx`, RAM rapide en `$01000000` (`--tt-ram`), erreur de bus ailleurs | [D] Hatari `src/cpu/memory.c:1743-1770,1833-1851` @ 36a8acf0 ; [B] CT60 Hardware Guide Rév. 5.2 (image `$FF000000`, SDRAM en `$01000000`) ; [F] le reste |
| Access error | trame format `$7`, SSW, FA ; lecture fautive : relance de l'instruction ; écriture fautive : instruction terminée, écriture en attente en WB3 (puis WB2), PC = instruction suivante, défaut pris à la frontière d'instruction (bit CT si une trace attendait) ; accès à cheval sur deux pages : traduit page par page, bit MA | [B] M68040UM § 8.4.6 p. 8-24 à 8-29 ; [D] Hatari `src/cpu/gencpu.c:2531-2540` @ 36a8acf0 ; Moira amont `8668f3d8` (PR #61, #62), `extern/moira/NEOST_VENDOR.md` (2026-12-09) |
| Caches | non modélisés : cohérence parfaite, CINV/CPUSH sans effet | [F] limite (cf. `Cpu68k.cpp`, `selectMachineModel`) |
| FPU | intégrée (68040) ; FSIN et les autres fonctions absentes du silicium prennent le vecteur 11, format `$2` ; aucune sur le 68LC040 | [B] M68040UM § 9.6 et Table 9-10 p. 9-21 |
| États | format v90 (écritures gardées du 68040, Moira `8668f3d8` ; v89 depuis `6fe85982`, qui remplace le bit d'historique des ATC par deux compteurs de remplacement) : processeur et fréquence dans l'octet de configuration du Falcon, taille de la RAM rapide, MMU 040, FPU et trame UNIMP | `run_falcon040.py`, selftest |

### Banc run_falcon040.py : cookies, access error, fautes de page, FPU

`tools/run_falcon040.py` lance un programme AUTO sous EmuTOS 512k et relit ses relevés en ST-RAM (2026-12-05) :

- `_CPU` = 40, `_FPU` = `$00080000` (0 sur le 68LC040), `ramtop` = `$02000000` avec 16 Mio,
  `ramvalid` = `$1357BD13`, `Mxalloc(64 Kio, TT-RAM)` = `$01000000`. **Oracle [D]** : Hatari
  36a8acf0 (`--machine falcon --cpulevel 4 --fpu internal --mmu on --addr24 off --ttram 16`,
  même ROM, VBL 1500) donne la même jarre à cookies, aux 12 entrées près, et le même
  `ramtop`/`ramvalid` (NVRAM d'Hatari sauvée et restaurée, HOME inchangé). Entrée [F40-4] de
  `HATARI_DIVERGENCES.md` § 17, d'accord [D] : même jarre (12 entrées : `_CPU` 40, `_FPU` `$00080000`,
  `_FRB`…), VBL 1500 d'Hatari contre trame 1500 de NeoST, avec `--memsize 4` en plus des options ci-dessus.
- Lecture de `$00F10000` et de `$40000000` : trame `$7008`, SSW `$0125` (lecture, octet,
  données superviseur), FA = l'adresse.
- Deux fautes de page en mode utilisateur (descripteurs invalides) : lecture puis écriture,
  le gestionnaire valide le descripteur, complète WB3 si WB3S est valide, `PFLUSHA`, `RTE` ;
  la lecture reprend à l'instruction fautive (PC − instruction = 0), l'écriture à la
  suivante (PC − instruction = 10, depuis le 2026-12-09) ; la donnée est lue et écrite. Une page aliasée prouve la MMU après la
  reprise d'un état pris en mode utilisateur, MMU active.
- `sqrt((2 + 3) × 4 / 5)` = 2 par FADD/FMUL/FDIV/FSQRT ; FSIN : vecteur 11, format `$2`,
  PC empilé = FSIN + 4.

<a id="écarts-connus-gardés"></a>

### 68040 : écarts de Moira au manuel, gardés

- **Trame d'access error, PC empilé** ([F40-5] de `HATARI_DIVERGENCES.md` § 17, écart de Moira et non d'Hatari,
  corrigé le 2026-12-09) : Moira empilait le PC de l'instruction fautive et la relançait après `RTE`, y compris pour
  une faute d'écriture ; [B] M68040UM p. 8-24 : « Stacked PC Points To Next Instruction ». Depuis, l'écriture fautive
  est gardée et l'instruction se termine (`extern/moira/Moira/MoiraExceptions_cpp.h`, `writeStackFrame0111` ; ligne
  « Access error » du tableau ci-dessus). Sources de la correction : [B] M68040UM p. 8-24 et § 8.4.6.7 ;
  [D] Hatari `gencpu.c:2531-2540`. Le défaut s'est montré sous Linux/m68k : une instruction
  lecture-modification-écriture appliquée deux fois après un gestionnaire conforme, qui complète WB3
  ([`linux/README.md`](../linux/README.md)). L'entrée [F40-5] d'origine notait en outre : WinUAE/Hatari empilent
  le PC selon leur modèle de restart (non lu ici, [F]). À trancher par un 68040 réel.

- **Accès non aligné à cheval sur deux pages** (corrigé le 2026-12-09) : la seconde partie, auparavant lue dans
  la page physique voisine, est traduite, avec le bit MA du
  SSW si elle fait défaut (§ 8.4.6.2, tableau ci-dessus). Les cycles sont des cycles octet [F].
- **Bits de continuation CP, CU, CT, CM** (§ 8.4.6.2) : jamais posés. CM est équivalent à la
  relance (registres de l'adresse effective restaurés, « All operand accesses for the MOVEM
  that occurred before the faulted access are repeated ») : au troisième défaut d'écriture
  d'une même instruction, Moira relance ; CT, CP et CU (trace, FP en
  attente pendant une faute d'accès) ne sont pas modélisés.
- **68LC040, F-line** : [B] M68040UM annexe A.5.1 : trame format `$4` (adresse effective et PC
  de l'instruction) ; Moira prend la F-line en format `$0`. Relevé par le banc, sans verdict.
- **Vecteur 55** (type de donnée non supporté) : Moira calcule les dénormaux au lieu de
  trapper ([D] Moira `Moira/FPU/FPU.cpp:355-380` @ `990e3d57`, `moveOutExtended` ;
  [étude préalable](archive/ETUDE_ACCELERATEURS_FALCON_040_060.md) § 5.b). Invisible tant qu'aucun FPSP ne compte ses entrées.
- **FPSP040** : la notice de Motorola permet la redistribution ([étude préalable](archive/ETUDE_ACCELERATEURS_FALCON_040_060.md) § 2.4, qui reproduit la notice), mais NeoST
  n'a pas d'assembleur 68k pour en bâtir un programme AUTO ; aucun n'est fourni. Sans lui,
  FSIN plante un programme, comme sur le fer. Le `040sp.prg` de FreeMiNT n'a pas été essayé.

### TOS 4.04 d'origine sur le 68040

S'arrête à la première instruction PMMU : [C] TOS 4.04 (`roms/tos404.img`) `$E0006A` =
`F039 4000 00E4 9430`, `PMOVE $00E49430,TC` du 68030, qui n'existe pas sur le 68040 (ligne F,
vecteur 11). Les vecteurs ne sont pas encore posés et le SSP de remise à zéro vaut `$602E0404`
(le premier mot long de la ROM, un `BRA`) : l'empilement tombe dans le trou de 32 bits, faute
d'accès pendant l'exception, double faute, processeur arrêté. Sur le 68030 le même SSP est
replié en `$2E0404` par le bus de 24 bits. [D] Hatari @ 36a8acf0 remplace ces `PMOVE` par des
`NOP` quand sa MMU est coupée (`TP_ANTI_PMMU`, `src/tos.c:658-659`) et applique en plus à
TOS 4.04 ses patches `TP_FIX_040` pour le 68040 (code `src/tos.c:268-458`, table `509-721`,
condition `792-795` : code de démarrage injecté à `$E7B000`, `_CPU` forcé) : **rien de cela n'est
copié**. EmuTOS 512k est la ROM de ce profil. NeoST s'arrête donc comme le ferait le même TOS sur un
68040 nu : écart voulu, entrée [F40-1] de `HATARI_DIVERGENCES.md` § 17. Les entrées [F40-2] (même plan de
32 bits, d'accord [D]) et [F40-3] (horloge insensible à `$FF8007` bit 0, d'accord [D]) sont les lignes
« Plan mémoire » et « Horloge » du [tableau du profil](#falcon-à-68040-générique).

## Comparer natif et web trame par trame : falcontrace et NEOST_FALCON_TRACE

Construire `neost-headless` et le web avec l'archive libre de Lockup. Le banc
utilise la même ROM EmuTOS 512 Ko, le même disque de démarrage, 14 Mio et le
moniteur RGB pour le natif et le navigateur. Le banc initialise les calendriers
au 1er janvier 2026 à midi, comme le headless. Les horloges avancent ensuite au
rythme de la machine. Cette date ne s’applique pas à une session web ordinaire.

```sh
node tools/check_web_jspi.mjs --only falcontrace --trace-out /tmp/lockup-traces
```

Ajouter `--trace-desktop` après compilation de `neost` pour faire tourner le
frontend de bureau comme référence native. Il démarre avec une configuration
temporaire. Ajouter `--browser firefox` pour utiliser Firefox au lieu de Chrome.
Le navigateur refait ensuite le démarrage avec un rAF à 30 Hz et
des pauses de 95 ms sur le fil principal. Le débit de présentation et les
sous-alimentations audio proviennent du navigateur et sont rapportés à part.
`stretchedMs` mesure la durée ajoutée par recouvrement sur la sortie audio.
Un compteur de coupures nul peut donc accompagner une émulation plus lente
que le temps réel. Les deux navigateurs du banc tournent en sourdine.

Les traces comparent, pour chaque trame émulée, les dates relatives en cycles
de bus et les valeurs des écritures VIDEL, des transferts DMA audio et des
échanges du DSP (port hôte et SSI). Elles comparent aussi le framebuffer avant
le recadrage et la présentation. Le banc signale les différences de pixels
pendant l'amorçage. Dès l'activité conjointe DMA et DSP de Lockup, tout écart
des pixels ou des événements fait échouer la comparaison.

`--trace-detail N` ajoute les événements individuels de la trame N dans les
journaux. Sur une session native hors du banc, `NEOST_FALCON_TRACE=1800:315`
écrit les 1 800 premiers résumés et le détail de la trame 315 sur la sortie
standard. Un nouveau démarrage recommence la numérotation. Cette comparaison
mesure la reproductibilité entre frontends sur ce parcours. L'exactitude des
événements du Falcon exige toujours une référence matérielle.

## Systèmes et pilotes réels

`python3 tools/run_os_judges.py --media DIR` (hors paliers ; médias, licences et empreintes :
TEST_SOFTWARE.md, « TT et Falcon — systèmes et pilotes réels »). Résultats du 2026-12-04 :

- **HDDRIVER 13.02 démo** sous TOS 4.04 : depuis la cible SCSI 0 (balayage SCSI 0-7) et
  depuis le maître IDE (balayage IDE 0-7 puis SCSI 0-7, image dans l’ordre du disque),
  « Drives: C », `_drvbits` = 7, `_bootdev` = C:. Même verdict sur TT sous TOS 3.06 en SCSI.
  Greffé par `make_hd_image.py --driver-from` sur une image de 24 Mio, il amorce FreeMiNT.
- **FreeMiNT 1.19**, instantané `428c9f2f` (`mint030`, protection mémoire active : « Memory
  protection enabled »), 14 Mio + 68882 sur l’IDE et 4 Mio sur le SCSI, sous EmuTOS 512k et
  sous TOS 4.04 + HDDRIVER : MD5 des binaires lus, écriture relue, bloc libéré lu → SIGBUS
  (« MEMORY VIOLATION … AA=… PC=… » exacts) ; XaAES et TeraDesk sous EmuTOS. Le bash du
  paquet exige un coprocesseur (« This program requires a 68881 ») : `--fpu`.
  `/kern/cpuinfo` : Falcon 15,8-15,9 MHz, 3,92-3,99 BogoMIPS ; TT (4 + 16 Mio sur SCSI)
  32,0 MHz, 8,01 BogoMIPS.
  Recette : `exec u:/bin/bash u:/c/test.sh` inséré avant `GEM=` dans `mint.cnf` ; le script
  écrit `/c/result.txt`, relu par `mtools` avec `MTOOLS_SKIP_CHECK=1` (MiNT marque le FAT16
  « sale »).
- **FreeMiNT 1.19**, instantané `816d5f70` (noyau `mint040`) : `--only mint-falcon040`
  (2026-12-10). Falcon 040 à 32 MHz, EmuTOS 512 Ko, 14 + 64 Mio, IDE maître. Six binaires lus,
  700 000 octets écrits et relus. XaAES journalise le chemin de TeraDesk et un script invité
  observe son processus dans `/proc`. Ce noyau indique `MMU: none` dans cette configuration.
- **Pilote EtherNEC `ENEC3.MIF`** pour MiNTnet, 68020 et plus (Thomas Redelberger, GPL v2) :
  `--only mint-netusbee` (2026-12-12), avec l'instantané `816d5f70` et ses pilotes USB.
  Falcon 040 : `en0`, `ping` et TCP par le NAT, disque et clavier USB
  ([NetUSBee](NETUSBEE.md#freemint-sur-falcon-040)).
- **Linux 7.3** (2026-12-09, [`linux/README.md`](../linux/README.md)) : ataboot puis le noyau
  allégé d'Hatari atteignent `/init` et le framebuffer 640 × 400 sur le Falcon030 de série
  (14 Mio, 68882, TOS 4.04) et sur le 68040 à 32 MHz (14 + 64 Mio, EmuTOS 512k) ; shell
  BusyBox au clavier. `python3 tools/run_linux.py all --check`.
- **NetBSD 11.1/atari**, noyau FALCON par `loadbsd.ttp` sous EmuTOS : autoconfiguration
  (grfcc, fdc0, ser0, zs0, ncrscsi0, wdc0/atabus0, wd0 « NeoST IDE disk »), root device.
  Recette : un PRG d'AUTO forgé fait `Mshrink` puis `Pexec("C:\LOADBSD.TTP", "-b C:\NETBSD")` ;
  `sysinst.fs` en A: (`--disk-at`), `md2a` au root device. `--drive-b off` : avec deux lecteurs,
  `fddone()` de NetBSD (`atari/dev/fd.c`, netbsd-11) lit la file d'attente d'une unité jamais
  ouverte et panique (défaut de NetBSD, pas de NeoST). Sur TT (EmuTOS, 4 + 16 Mio, noyau
  ATARITT) : autoconfiguration complète, ramdisk de sysinst chargé depuis A:, `init`, menu de
  l'installeur, shell, `dd` sur `sd0` relu à l'hôte ([TT030](TT_BRINGUP.md#systèmes-et-pilotes-réels)).
  Le ramdisk de sysinst se charge depuis A: à un secteur par tour (200 ms) : le pilote lit
  un secteur par commande et relance READ SECTOR trop tard pour l’ID suivant : 1,29 ms après l’IRQ
  du FDC (mesuré le 2026-12-05), quand 0,9 ms séparent la fin des données de l’ID suivant en HD. Le TT
  relance en 0,54 ms. Trace et décompte : [études de cas](CASE_STUDIES.md), « NetBSD sur Falcon : ramdisk à
  un secteur par tour ».
  [F] Sur un vrai Falcon : dépend de la vitesse réelle du 68030 dans ce pilote et du format de
  la disquette (au format PC de 1,44 Mio, gap 3 de 84 octets, l’écart passe à 1,6 ms). Tranché
  par : le temps de chargement du ramdisk sur un Falcon, disquette formatée par TOS.
  La sonde de l’esclave IDE absent prend 27 s (Hatari a03cd7c3 :
  18,5 s, plus « lost interrupt ») : attente de DRDY puis deux IDENTIFY sans réponse
  (`wdc_drvprobe`, sys/dev/ic/wdc.c netbsd-11) ; sur un Falcon, inconnu ([F], TODO, item
  « Stockage Falcon »).
- **MetaDOS 2.3** sur le lecteur de CD-ROM (2026-12-04, médias freeware d’atarimania) : le paquet
  « Falcon CD-ROM Treiberpaket » de Peter Hilbring (MetaDOS 2.3, `FALCON.BOS` 3.00,
  `ISO9660F.DOS`) monte le lecteur SCSI ID 6 en R:. Sous TOS 4.04 et EmuTOS 512k,
  `Fopen` et `Fread` de `R:\WITNESS.TXT` rendent le fichier témoin à l’octet. Aucun
  pilote ATAPI libre pour l’IDE du Falcon n’a été trouvé : ExtenDOS est commercial.
