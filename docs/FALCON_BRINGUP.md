# Falcon030 expérimental

Les ROM Atari TOS 4.02 et 4.04 démarrent jusqu’au bureau GEM sans disque
sur le 68030 de Moira. La configuration disponible comprend 1, 4 ou 14 Mio de ST-RAM, un
moniteur couleur VGA par défaut et un support FPU vide. Dans le GUI,
choisir **Falcon030 (experimental)** ou ouvrir une ROM TOS 4.x de 512 Kio
liée à `$E00000`. Le headless accepte `--machine falcon`.

## Démarrer jusqu’au bureau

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
à quatre plans, puis le bureau en 320 × 200 avec la palette STE. Avec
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
`(86+2x,2y)`. Il s’agit d’une comparaison entre émulateurs.

### Critères de clôture du profil expérimental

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
```

Les ROM Atari sont fournies par l’utilisateur. Un contrôle dont la ROM
est absente rend le code 77. Les extensions matérielles au-delà de ce
jalon sont suivies après le TT dans le [plan de travail](../TODO.md).

Pour vérifier la souris, cette séquence place le pointeur sur Desk.
À la trame 6500, le menu affiche « Desktop Info... » sous les deux ROM.

```sh
moves=$(python3 -c 'print("U"*70 + "L"*90 + "."*8 + "R"*4)')
./build/neost-headless roms/tos404.img --machine falcon --mem 4m --no-disk \
  --frames 6500 --mouse-at 6200 "$moves" --screenshot /tmp/falcon-desk.ppm
```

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
`_VDO=$00030000` et `_FPU=0`. Avant l’implémentation de l’horloge, TOS 4.04
attendait à `$E01FF2–$E01FFE` que le bit UIP du registre A retombe.
Pendant cette attente, une interruption vidéo appelait le pilote du
curseur via le pointeur encore nul à `$3F28`. Le gestionnaire à
`$E0398C` ramenait la machine au reset. Avec la RTC, TOS sort de la boucle
et initialise ce pointeur à `$4D98`.

## Matériel et limites du jalon

- Le cœur effectue ses accès à travers un bus physique adressé sur
  24 bits, avec un acquittement de 16 bits dans ce modèle. Le registre
  `$FF8006` indique la mémoire et le moniteur. Dans `$FF8007`, le bit 0
  sélectionne la cadence CPU de 8 ou 16 MHz et le bit 5 le décodage
  normal ou compatible STE. La datation fine des accès reste à mesurer.
- [A] Le selftest compare les réponses BERR des lectures superviseur
  d’octets et de mots aux quatre relevés sur machine réelle de
  `tests/buserror/results/fal_{n,c}_{b,w}.txt`, archivés dans Hatari à
  la révision `36a8acf0`. Les sondes originales s’arrêtent avant le dernier
  octet ou mot. Ces mesures établissent quelles lectures reçoivent un
  acquittement. La valeur des registres et le décodage en écriture
  demandent des preuves distinctes.
- Le VIDEL décode la ST-RAM en fin de trame. La largeur de ligne, le
  décalage entre lignes, les limites verticales et la profondeur programmée
  déterminent l’image. Il prend en charge les modes planaires et le
  mode RGB565, la palette ST et les 256 entrées de la palette Falcon RGB666.
  Les changements de mode ou de palette en cours de ligne et la cadence
  précise du balayage restent à mesurer.
- L’horloge Dallas et la NVRAM répondent aux ports `$FF8961/$FF8963`.
  Le profil initialise les préférences vidéo pour un moniteur VGA.
  Le calendrier suit le temps émulé. Le bit UIP monte pendant les huit
  dernières périodes du quartz de 32 768 Hz avant l’incrément de la
  seconde. Les réglages survivent à un reset dans la même session.
  Dans l’interface graphique, les octets de préférences et leur checksum
  sont conservés ensemble dans `falcon_nvram=` de `neost.cfg` (50 octets au total).
  Le headless les recharge avec `--from-cfg`. Sans configuration fournie,
  il démarre avec les valeurs VGA d’origine. Les interruptions de l’horloge
  restent à implémenter.
- Le Crossbar expose les deux registres GPIO utilisés au démarrage.
  L’exécution du DSP56001, les transferts audio du Crossbar, les transferts
  IDE/SCSI et la sauvegarde de l’état complet de la machine restent à
  implémenter.
- Le selftest embarque une ROM synthétique qui exécute `MOVEC`, lit les
  straps et écrit le résultat en ST-RAM par un alias 24 bits. Il contrôle
  aussi les masques de palette, les deux cartes MMIO et le retour au mode
  natif après mise sous tension.

[B] Atari décrit le processeur, la FPU optionnelle et les capacités de
mémoire aux §1.0–1.1 du manuel de maintenance. La description vidéo du
kit développeur figure dans *Introduction*, p. 3–4 de l’édition du
25 janvier 1993, épinglée par `tools/setup_silicon_refs.sh`.
[Atari Falcon030 Service Guide, C303062-001](https://atarimuseum.nl/wp-content/uploads/2017/10/Atari-Falcon030-Service-Guide.pdf)

[D] Les bits du contrôle de bus, les straps RAM/moniteur et les voies de
la palette sont documentés dans `src/ioMemTabFalcon.c:104-154`,
`src/stMemory.c:394-460` et `src/falcon/videl.c:255-272` à la révision
Hatari `36a8acf0`.
