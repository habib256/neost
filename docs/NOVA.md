# Nova VME et ET4000AX

Ce modèle couvre le volet ET4000 de l’item du TODO « Cartes graphiques VME : Nova, ET4000, Mach32 ». Il associe un adaptateur Nova, un ET4000AX avec 1 Mio de VRAM et un RAMDAC de type Sierra SC11485. La carte est optionnelle sur TT030 et Mega STE. Au démarrage, le Shifter reste la source d’image jusqu’à ce que le logiciel invité programme un mode pris en charge.

Ouvrir ce document pour le décodage VME, les registres ET4000 et RAMDAC modélisés, leurs limites et les recettes des bancs.
Bancs : `testNova` (`neost-selftest`), `tools/run_nova.py`, `tools/run_nova_xaaes.py`. Reste à faire : [TODO](../TODO.md#réseau-stockage-ports) § 6, items « Cartes graphiques VME : Nova, ET4000, Mach32 » et « Nova : KEY devant 3CD ».

## Décodage

| Hôte | VRAM | Ports VGA |
| --- | --- | --- |
| TT030 | `$FEC00000–$FECFFFFF` | `$FEDC0000–$FEDCFFFF` |
| Mega STE | `$C00000–$CFFFFF` | `$DC0000–$DCFFFF` |

- [C, contrat du pilote] EmuTOS choisit `$FEDC0000/$FEC00000` pour la Nova ET4000 et précise que le Mega STE ignore les huit bits hauts. Le couple `$FE900000/$FE800000` des autres câblages TT est laissé libre. Les octets de port sont adressés directement et les ports sur mot câblent le poids faible à l’adresse paire après activation du mode d’E/S 16 bits. [EmuTOS, bios/nova.c, VGAREG_W, detect_nova et init_et4000](https://github.com/emutos/emutos/blob/05285e510226c5ca4258376b8aed120cd02278a4/bios/nova.c)
- [B] Les registres VGA indexés, le déverrouillage Tseng, le DAC et les deux banques de 64 Kio du port `$3CD` suivent le plan de la fiche. Le bit 4 de CRTC `$36` active la fenêtre linéaire entière. [Tseng Labs ET4000 Data Book, 1990, § 4](https://www.bitsavers.org/components/tsengLabs/Tseng_Labs_ET4000_Graphics_Controller_1990.pdf#page=100)
- [C/F] EmuTOS 1.4 256 Kio français (`etos256fr.img`, `$E0D2BC`) lit le port `$6EEC` sans handler d’erreur pour exclure le Mach64. Le modèle acquitte ainsi toute l’ouverture d’E/S de 64 Kio et renvoie `$FF` sur les ports vacants. En mode à banques, la sélection reprend A0–A15 et la banque de lecture ou d’écriture. Les miroirs et les conditions du DTACK demandent une sonde VME sur un adaptateur OGFA. [Schéma de l’adaptateur Nova, feuille 1](https://ftp.pigwa.net/stuff/collections/Atari%20documents/Schematics/Atari%20TT030/nova_adapter.pdf)

## Image et limites

- Le cœur produit une image monochrome compatible avec l’initialisation EmuTOS, des graphismes VGA planaires en 16 couleurs, une image indexée à 256 couleurs et du RGB555/565. [B] Les dimensions, le départ et le pas de ligne viennent du CRTC : registres `$01` (p. 114), `$0C`/`$0D` (p. 120), `$12` (p. 122), `$13` (p. 123) et `$33` (p. 130) de Tseng Labs ET4000 Data Book, 1990, § 4 (pages imprimées ; `extern/datasheets/Tseng_ET4000_Graphics_Controller_1990.pdf`, sha256 `db23f00a…`). [B] En 256 couleurs, l’octet lu en mémoire vidéo adresse l’un des 256 registres de la palette externe (même livre, § 3.1.2, mode 13, p. 82–83). [E] Le masque PEL (`$3C6`, listé p. 99 sans description) filtre cet indice : la fiche Sierra citée ici n’est pas dans `extern/datasheets` et n’a pas été rouverte, à confirmer par sa description du « Pixel Mask Register ». [Tseng Labs, § 4](https://www.bitsavers.org/components/tsengLabs/Tseng_Labs_ET4000_Graphics_Controller_1990.pdf#page=100), [Sierra SC11487, p. 3-68–69](https://www.dosdays.co.uk/media/sierra_semi/SC11485_11487_11489.pdf#page=6)
- [B] Le pas SVGA prend huit octets par unité de CRTC `$13` (déduit de Tseng Labs ET4000, 1990, table 3.2.4-3, p. 95) ; [D] DOSBox-X fait de même. [DOSBox-X, VGA_CheckScanLength](https://github.com/joncampbell123/dosbox-x/blob/master/src/hardware/vga_draw.cpp)
- [B] KEY protège l'écriture des CRTC au-delà de 18h (sauf 33h et 35h) et de l'ATC 16h, pas leur lecture. [F] Le port `$3CD` s'écrit ici sans KEY, contre la fiche (p. 144) : à trancher avec le pilote Joebar — item du TODO « [Nova : KEY devant 3CD](../TODO.md#réseau-stockage-ports) ».
- [F] Le statut de retrace utilise une cadence fixe d’environ 60 Hz. Les horloges VGA, les attentes du VME et l’entrelacement demandent des mesures sur carte. Les latches VGA sont lus et réutilisés par les modes planaires. Le texte VGA, les modes VGA à adressage pair/impair, les effets de balayage, la ROM ISA, les autres RAMDAC, Mach32 et Mach64 restent hors de ce modèle. Reste à faire : item du TODO « [Cartes graphiques VME : Nova, ET4000, Mach32](../TODO.md#réseau-stockage-ports) ».

Le banc `testNova` du self-test vérifie le décodage, l’ordre des octets, les banques, le DAC, les trois formats d’image, les resets et la restauration des registres et de la VRAM. C’est une sonde synthétique de régression.

## Amorçage vérifié

EmuTOS 1.4 affiche le bureau GEM monochrome en 640 × 480 sur les deux profils. Sur TT, à la trame 1 200, le fond et le sablier sont visibles au repos. Le déplacement et le clic injectés par `--walk-mouse` font apparaître les menus et les icônes avec 0 ou 4 Mio de TT-RAM. Sur Mega STE, le bureau complet est visible sans entrée.

```sh
./build/neost-headless roms/etos512us.img --machine tt --tt-ram 4m \
  --nova --no-disk --frames 1200 --walk-mouse --screenshot /tmp/nova-tt.ppm
./build/neost-headless roms/etos256fr.img --machine megaste \
  --nova --no-disk --frames 1200 --screenshot /tmp/nova-megaste.ppm
```

## Pilotes couleur

Joebar publie les pilotes T0 3.00 sur le site Nova. Les archives sont accessibles gratuitement.
Leur page et leurs ZIP n’indiquent pas de licence de redistribution. Le banc prend en entrée
les ZIP originaux et lit six fichiers de leur dossier `AUTO` pour fabriquer une disquette
temporaire montée en lecture seule. Les pilotes et leurs réglages restent identiques aux fichiers du ZIP.
[Site Nova, TT/ET4000](https://silicon-heaven.org/atari/nova/TT030/ET4000/),
[site Nova, Mega STE/ET4000](https://silicon-heaven.org/atari/nova/MegaSTE/ET4000/)

```sh
python3 tools/run_nova.py tt /chemin/TT_ET4000T0_V300.zip
python3 tools/run_nova.py megaste /chemin/MSTE_ET4000T0_V300b.zip
```

Le banc contrôle la géométrie 1024 × 768 et les pixels du menu et du fond du bureau GEM.
Sous Mega STE, le paquet règle la carte en 256 couleurs indexées. Sous TT, le paquet règle
le même format d’image en 16 couleurs planaires.

### HiColor

Les variantes T4 et T8 de Joebar affichent le bureau EmuTOS en 640 × 480 en RGB555 et RGB565 sur
les deux machines. Le banc sélectionne le mode dans `MENU.INF` sur la disquette temporaire.
Les `PRG` et les tables de modes `BIB` restent identiques aux fichiers publiés.

```sh
python3 tools/run_nova.py tt /chemin/TT_ET4000T4_V300.zip --mode rgb555
python3 tools/run_nova.py tt /chemin/TT_ET4000T4_V300.zip --mode rgb565
python3 tools/run_nova.py megaste /chemin/MSTE_ET4000T4_V300b.zip --mode rgb555
python3 tools/run_nova.py megaste /chemin/MSTE_ET4000T8_V300b.zip --mode rgb565
```

- [B] Quatre lectures consécutives du masque PEL donnent accès à la commande du RAMDAC.
  La lecture ou l’écriture de cette commande consomme la sélection. [Sierra SC11487, « Command Register », p. 3-69](https://www.dosdays.co.uk/media/sierra_semi/SC11485_11487_11489.pdf#page=7)
- [C] Le programme TT T4 `EMULATOR.PRG` (offsets fichier `$1406–1420` et `$C64–C8C`) vérifie
  que la lecture qui suit celle de la commande retrouve le masque. Il sélectionne ensuite `$C0`
  en RGB565. Le mode T4 RGB555 utilise `$A0`. Dans les deux cas, deux octets par pixel
  donnent 640 pixels à partir des 1 280 points programmés au CRTC. [Archives T4 de Joebar](https://silicon-heaven.org/atari/nova/TT030/ET4000/)

Le banc vérifie aussi le codage des pixels verts du bureau en VRAM (`$03E0` ou `$07E0`
en petit-boutiste) et leur rendu RGB exact (`0, 255, 0`).

## FreeMiNT et XaAES sur TT

Le [banc XaAES](../tools/run_nova_xaaes.py) démarre FreeMiNT 1-19-428 sur TT avec
EmuTOS 1.4, 4 Mio de ST-RAM et 32 Mio de TT-RAM. Le disque SCSI temporaire contient
les pilotes Joebar avant le chargeur MiNT dans AUTO. Le journal de XaAES confirme
l’ouverture de la station en 1024 × 768 sur quatre plans avec T0 et en 640 × 480 sur
16 bits avec T4. Le pilote expose RGB555 et RGB565 sur des mots de même taille.
Le banc contrôle aussi le processus TeraDesk dans /proc, le gris du menu et le vert
du bureau.

```sh
mint=build/os-media/freemint-1-19-428c9f2f-tt_falcon_clones.zip
python3 tools/run_nova_xaaes.py /chemin/TT_ET4000T0_V300.zip "$mint"
python3 tools/run_nova_xaaes.py /chemin/TT_ET4000T4_V300.zip "$mint" --mode rgb555
python3 tools/run_nova_xaaes.py /chemin/TT_ET4000T4_V300.zip "$mint" --mode rgb565
```

Le paramètre `--keep` conserve les journaux et la capture. Ces essais couvrent
l’ouverture du bureau. Les changements de mode en session et le redessin sous charge restent à tester :
axe 2 « Station de travail » du [TODO](../TODO.md), qui renvoie à l’item
« [Cartes graphiques VME : Nova, ET4000, Mach32](../TODO.md#réseau-stockage-ports) ». Pour le bureau 32 bits via fVDI, voir [Station de travail](WORKSTATION.md).
