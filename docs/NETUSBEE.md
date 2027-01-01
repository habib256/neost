# NetUSBee : Ethernet et périphériques USB

Deux ports USB virtuels accompagnent la NE2000 du NetUSBee. Sur chacun : aucun
périphérique, clavier HID, souris HID, ou disque SCSI/Bulk-Only sur une image brute.
Les deux ports peuvent être occupés simultanément ; changer de périphérique dans
Configuration → Network produit un débranchement/rebranchement USB. Tout est désactivé
par défaut. Les périphériques USB physiques de l'hôte ne sont pas ouverts.

Cette page fait foi pour le NetUSBee : sonde `NETREGS.PRG` des registres de la RTL8019AS à froid,
options `--usb1` et `--usb2`, pilotes à charger, modèle de l'ISP1160 et ses limites, sources, bancs.
L'ouvrir avant de toucher à `io/Isp1160` ou `io/UsbDevice`, pour relever une vraie carte, ou pour
rejouer le banc USB4TOS ou FreeMiNT. Le plan d'adresses du port cartouche
est dans [EXTENSIONS.md](EXTENSIONS.md#netusbee--ne2000--hôte-usb-isp1160-sur-le-port-cartouche---netusbee-gui-network).
Ce qui reste à valider : item du [TODO](../TODO.md) « NetUSBee : validation sur le matériel ».

## Relevé Ethernet avant chargement du pilote

La sonde 68000 `NETREGS.PRG` sert à comparer le modèle aux registres d’une
RTL8019AS à froid. Elle n’émet aucune trame et ne programme pas l’EEPROM.
[B] Realtek LS003.8 du 20 août 2000, p. 10–12 et 16–23 (`extern/datasheets/RTL8019AS_LS003.8_2000.pdf`,
SHA-256 `c6147648322daec48b200d0f2dfd4491d3690eac294e8d245dbd2191a989f62b`).
Voir aussi les [dix vérifications du bouclage et de la réception](EXTENSIONS.md#diagnostics-de-la-rtl8019as--bouclage-fifo-crc-interruptions).

Avec les outils GNU `m68k-elf-as`, `m68k-elf-objdump` et `m68k-elf-objcopy`,
lancer `python3 tools/make_netusbee_regs.py --check`. Le script écrit le
programme et sa disquette AUTO dans `tests/out/netusbee_regs/`. Il démarre
une copie sous EmuTOS avec et sans carte et vérifie le texte en RAM.

Sur ST ou STE équipé d’un NetUSBee, démarrer à froid sur cette disquette
sans autre programme AUTO. Photographier les deux lignes, noter le modèle,
la révision de carte et la présence du câble. Appuyer sur une touche pour
quitter. La sonde lit d’abord CR. Si CR diffère de $21 ou si les identifiants
ne sont pas $50 et $70, elle laisse les autres champs à `--` et s’arrête.
Sinon, elle lit la page 0, sélectionne la page 3 en gardant la carte arrêtée,
puis rétablit CR à $21. Elle ne lit pas le contenu complet de la 9346.

| Octets affichés | Témoin NeoST uniquement |
|---|---|
| CR, ISR, TSR, RSR, CLDA0, CLDA1 | `21 80 00 00 00 00` |
| 9346CR, CONFIG0 à CONFIG4, INTR | `00 00 80 00 00 00 00` |

[F] Relever plusieurs démarrages avant de conclure sur TSR, RSR et CLDA.
Les bits de CONFIG0 renseignent notamment sur les cavaliers PNP et JP.
Les réglages peuvent différer entre cartes. Aucun résultat de cette sonde
sous NeoST ne constitue une mesure de grade A.

## Utilisation

```sh
./build/neost-headless roms/etos256us.img --mem 4m --netusbee --nat \
  --usb1 keyboard --usb2 mouse --disk usbdrivers.st --frames 2400
./build/neost-headless roms/etos256us.img --mem 4m --netusbee \
  --usb1 keyboard --usb2 disk:hd/usb.img --disk usbdrivers.st --frames 2400
```

`--usb1` et `--usb2` acceptent `none`, `keyboard`, `mouse`, `disk:CHEMIN` et
`disk-ro:CHEMIN`. Une image doit être un multiple non nul de 512 octets, au maximum
4 Gio moins 512 octets. Elle contient la table de partitions et le système de fichiers,
comme une clé USB réelle. Les écritures sont persistantes ; `disk-ro:` interdit celles-ci.
Un fichier non accessible en écriture est ouvert en lecture seule. Un montage refusé
conserve le périphérique précédent. Les réglages `usb1=` et `usb2=` sont persistés dans
`neost.cfg` et dans les profils, et rejoués par `--from-cfg`.

Le clavier et la souris hôtes sont dirigés vers leur périphérique USB lorsqu'il est
branché ; en son absence, ils passent par l'IKBD. Le clavier graphique, les scripts
headless et les entrées de la manette utilisent le même routage. Les usages clavier
proviennent des positions ST déjà établies par le frontend.

**Il faut les pilotes dans le ST.** Avec USB4TOS : lancer `USB.PRG`, les classes
`KEYBOARD.PRG`, `MOUSE.PRG`, `STORAGE.PRG`, puis **`NETUS000.PRG`** (version 68000).
L'Ethernet utilise les pilotes EtherNEC/STinG existants.

**Sous FreeMiNT**, copier `ENEC3.MIF` (68020 et plus ; `ENEC.MIF` sur 68000) du
[paquet EtherNE](https://github.com/EmmanuelKasper/ethernec) dans le dossier système
(`C:\MINT\1-19-816` pour l'instantané essayé) en le renommant `ENEC3.XIF`. Dans `mint.cnf`,
décommenter `exec ${SYSDIR}usb/loader.prg` et ajouter, avant `GEM=` :

```
exec u:/bin/ifconfig en0 addr 10.0.2.15 netmask 255.255.255.0 up
exec u:/bin/route add default en0 gw 10.0.2.2
```

Ces adresses sont celles du [NAT intégré](EXTENSIONS.md#nat-intégré---nat-gui-network).

Le paquet « tt_falcon_clones » contient déjà `netusbee.ucd`, `storage.udd`, `keyboard.udd`
et `mouse.udd` dans `usb/`. Le disque USB reçoit la première lettre libre.

## Modèle et limites

`Isp1160` cadence les trames à **1 ms de temps émulé**, par rattrapage aux lectures du
CPU et aux HBL, indépendamment des 50/60/71 Hz vidéo. L'IRQ de la carte reste non câblée
au ST ; les pilotes testés utilisent le polling. Le hub racine gère la puissance
globale/par port, les changements de connexion, l'activation, la suspension et un reset
de port de 10 ms. La reprise de suspension est immédiate : son délai électrique reste
approximatif `[F]` et demanderait une mesure ou un modèle plus complet.

La FIFO ATL respecte `HcTransferCounter`, EOT, l'alignement des PTD sur quatre octets,
les IN dont seul l'en-tête a été écrit, LastPTD, Active, les comptes/toggles et les
codes STALL, absence de périphérique, paquet court et NAK. Un NAK laisse le PTD actif,
à replanifier par le pilote. Les transactions sont traitées à la frontière USB ; les
durées de paquets, erreurs électriques et arbitrages submillisecondes ne sont pas
simulés `[F]`. ITL/isochrone, hubs externes et autres classes USB ne sont pas exécutés.

Les périphériques HID supportent les descripteurs, l'adressage/configuration standard,
les rapports boot clavier (modificateurs, six touches, rollover) et souris (boutons,
déplacements signés avec conservation du reste), GET/SET_IDLE, GET/SET_PROTOCOL et les
LED du clavier. Le disque fournit CBW/data/CSW, GET_MAX_LUN, reset BOT/clear-halt,
INQUIRY, REQUEST SENSE, TEST UNIT READY, MODE SENSE(6), READ CAPACITY(10), READ/WRITE(6/10),
START STOP, PREVENT/ALLOW et SYNCHRONIZE CACHE. Les commandes inconnues échouent avec
un sense SCSI. Les périphériques ont une identité explicitement virtuelle (VID 0),
pas celle d'un produit commercial.

Le format de sauvegarde **v59** conserve l'horloge, les registres/FIFO, les rapports
HID et les phases EP0/BOT, y compris une lecture disque partielle. Le même type et la
même image doivent être remontés avant le chargement. L'état n'ouvre jamais un chemin
issu de son contenu. Comme pour l'ACSI, les secteurs vivent dans le fichier hôte et
ne sont pas rembobinés par un save-state.

## Sources [B] et [C]

- `[B]` ISP1160/01, Rev. 07, 29/09/2009 (`extern/datasheets/ISP1160_Rev07_2009.pdf`, sha256 `a799abc8427f89d3587e798391de9ad5a205c693cd477da06323252532d59917`) : mêmes paragraphes que la Rev. 05 ci-dessous. F6h remet tous les registres sauf la mémoire tampon (p. 61) ; HCR épargne le hub racine (p. 39), qui ne s'écrit qu'en USBOperational (p. 47).
- `[B]` Philips **ISP1160**, Rev.05, 24/12/2004, §9.3–9.4 (PTD/FIFO), §10.3
  (hub), §10.4.3 et §10.6.7 (compteur/EOT). Copie dans l'[archive du concepteur](https://hardware.atari.org/files/netusbee.zip),
  `netusbee/datasheets/ISP1160-05.pdf`, SHA-256
  `89e8df382cfbef84d71d4d4a6feac83bce526a9b6650c60b16015e9cb2960afa`.
- `[B]` [USB 2.0](https://www.usb.org/document-library/usb-20-specification), 27/04/2000,
  chap.9 ; [HID 1.11](https://www.usb.org/document-library/device-class-definition-hid-111),
  27/06/2001, §7 et annexe B ; [Bulk-Only 1.0](https://www.usb.org/document-library/mass-storage-bulk-only-10),
  31/08/1999, §5–6.
- `[C]` FreeMiNT/USB4TOS **098f002a**, `sys/usb/src.km/ucd/netusbee/isp116x.h`
  et `isp116x-hcd.c` (`pack_fifo`, `unpack_fifo`), contrats réellement exécutés.
- Le texte `program_spec.txt` de 2006, distribué avec les plans de 2007, place le
  latch USB en `$FA8000` `[E]` (pièce absente de `extern/`, connue ici par le seul
  commentaire de `src/io/Isp1160.hpp:19-23` ; à rouvrir, si elle s'y trouve, dans l'archive
  du concepteur ci-dessus), tandis que le pilote exécuté utilise `$FA0000` (`[C]`
  `netusbee.prg` de `extern/usb4tos/usb4tos-1-19-098f002a.zip`, décalage `$688` du fichier :
  `0280 0000 01FE`, `0680 00FA 0000`, `2040`, `3010`, soit l'octet décalé d'un bit, masqué
  par `$1FE`, ajouté à `$FA0000` puis lu ; l'en-tête `isp116x.h` n'est pas sous `extern/`).
  Cette différence de révision `[F]` reste à mesurer sur une carte réelle. Dans le modèle courant,
  `$FA0000` est aussi une **lecture** du CR Ethernet : le latch ne le modifie pas.
  L'ancienne documentation qui le décrivait comme une écriture du CR était erronée.

## Bancs : selftest et USB4TOS

`./build/neost-headless --netusbee-selftest` couvre le protocole cartouche, les
périphériques, les erreurs, les images, le save-state et l'horloge USB (42 contrôles).
Le palier fast le joue par l'étape `selftest-etalons` (id `netusbee_selftest` de
`tools/etalons.json`) ; il ne prétend pas constituer une mesure matérielle.

Le banc logiciel utilise l'[archive officielle USB4TOS 098f002a](https://atari.joska.no/snapshots/freemint/usb4tos/usb4tos-1-19-098f002a.zip),
SHA-256 `5aa775555b3a8a73d1b122c131ece1fb24f3b09a7654f8faf1125d13d0110e99`.
Les pilotes ne sont pas copiés dans le dépôt. Une archive locale suffit :

```sh
python3 tools/make_netusbee_test.py /tmp/usb4tos.zip /tmp/usbtest.st
python3 tools/make_usatan_hd.py /tmp/usbdisk.img
./build/neost-headless roms/etos256us.img --mem 4m --netusbee \
  --usb1 keyboard --usb2 disk:/tmp/usbdisk.img --disk /tmp/usbtest.st \
  --frames 3000 --keys-at 1800 a --serial-dump /tmp/usbtest.txt

python3 tools/make_netusbee_test.py /tmp/usb4tos.zip /tmp/usbhid.st --hid
./build/neost-headless roms/etos256us.img --mem 4m --netusbee \
  --usb1 keyboard --usb2 mouse --disk /tmp/usbhid.st --frames 2600 \
  --keys-at 1800 a --mouse-at 1830 RRRRR --serial-dump /tmp/usbhid.txt
```

Verdict attendu : `usbdisk PASS`, `usbkey PASS`, `usbmouse PASS`.
Le premier passe par les appels **GEMDOS** et écrit `C:\USBTEST.TXT` (`USB!`), les autres
par **Bconin** et **mousevec** du TOS. L'énumération seule n'est donc pas le verdict.
Le pointeur GEM n'est pas encore initialisé pendant AUTO : le probe souris sonde
le paquet livré à son vecteur, puis restaure celui-ci.

`python3 tools/run_netusbee_boot.py --drivers /tmp/usb4tos.zip` automatise les deux
scénarios et relit le fichier FAT16 écrit dans l'image hôte. Le palier full lance
ce banc avec l'archive locale `extern/usb4tos/usb4tos-1-19-098f002a.zip` ; sans elle,
il est recensé SKIP (77), sans téléchargement automatique.

### FreeMiNT sur Falcon 040

```sh
python3 tools/run_os_judges.py --media DIR --only mint-netusbee
```

`DIR` contient `freemint-1-19-816d5f70-tt_falcon_clones.zip` et `ENEC3.MIF`
([sources et empreintes](TEST_SOFTWARE.md#tt-et-falcon--systèmes-et-pilotes-réels)). Verdict
attendu sur le Falcon à 68040 générique (32 MHz, 14 + 64 Mio, EmuTOS 512 Ko, IDE), avec
la NE2000, un clavier et un disque USB branchés ensemble :

- `ENEC3.XIF` crée `en0` ; trois `ping` sur trois reviennent de la passerelle du NAT ;
- 40 000 octets partent en TCP vers un serveur de l'hôte, dont MiNT reçoit le MD5 ;
- un fichier écrit sur le disque USB (D:) est relu par MiNT et par l'hôte dans l'image ;
- une touche du clavier USB arrive à `bash`. Sans `keyboard.udd`, elle n'arrive pas.

Ce verdict porte sur le contrat des pilotes ([C]), pas sur les durées du port cartouche.
La souris USB sous MiNT n'est pas essayée : elle figure à l'item du [TODO](../TODO.md)
« NetUSBee : validation sur le matériel ».
