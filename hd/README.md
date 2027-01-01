# `hd/` — disques durs

Ce dossier est ce que scanne la page **Hard disks** des réglages de NeoST (*File → Hard disks
and folders...*, ou le segment « HD: » de la barre d'état). La convention est volontairement
tenue par la seule nature de l'entrée :

| Ce que vous mettez ici | Ce que NeoST en fait |
|------------------------|----------------------|
| un **dossier** (`hd/JEUX/`) | un lecteur **GEMDOS** monté en **C:** (ou derrière les partitions d'une image, voir plus bas) — les appels GEMDOS du TOS sont redirigés vers l'hôte, façon Hatari. Rien à formater : on y dépose des fichiers depuis l'hôte. |
| un **dossier `.gemdos`** (`hd/JEUX.gemdos/`) | le même lecteur **GEMDOS**. C'est la convention de Batocera (`roms/atarist/<nom>.gemdos`, un dossier) : il se copie tel quel d'un côté à l'autre. |
| une **archive ZIP** (`hd/JEUX.ZIP`, ou renommée `hd/JEUX.gemdos`) | un lecteur **GEMDOS**. Le bouton **Mount** extrait l'archive dans le cache et monte le dossier obtenu. NeoST y conserve les écritures de l'Atari et retrouve le montage au prochain démarrage. |
| un **fichier** image (`hd/disque20mo.img`) | une image de disque dur **ACSI** sur la cible 0 — le TOS lit sa table de partitions et monte C:, D:… C'est un vrai disque bloc, à partitionner/formater depuis le TOS (ou à récupérer déjà formaté). |

Extensions reconnues pour les images de disque dur : `.img`, `.hd`, `.acsi`, `.vhd`, `.raw`,
`.scsi`, `.ide` ; `.iso` et `.cue` sont proposées comme **CD-ROM** (TT et Falcon).
Dans la page **Hard disks**, chaque bus de la machine (ACSI, SCSI, IDE) liste toutes ces images :
le bouton **Mount** de sa ligne choisit le bus. Dans la bibliothèque de médias et au
glisser-déposer, l'extension oriente : `.acsi` va de préférence à l'ACSI 0 (sauf Falcon, qui n'a
pas d'ACSI), `.scsi` au SCSI 0 (TT et Falcon), les autres au premier disque dur de la machine
(ACSI sur ST et STE, SCSI 0 sur TT, IDE maître sur Falcon).

Le scan des **images** n'est **pas récursif** : seuls les fichiers posés à plat dans `hd/`
sont proposés. C'est délibéré — sans ça, les `.img` rangés *à l'intérieur* d'un lecteur
GEMDOS (`hd/JEUX/DEMOS/truc.img`) seraient offerts comme disques durs. Les **dossiers**,
eux, ne sont regardés qu'au premier niveau : `hd/JEUX/` est un lecteur, pas `hd/JEUX/AUTO/`.

Le dossier `gemdos/` du dépôt reste proposé en tête de la liste GEMDOS : c'est le lecteur
livré avec NeoST (`gemdos/DEMOS`, les `DESKTOP.INF`/`NEWDESK.INF`).

## UltraSatan (case de la page Hard disks)

Cochée, l'interface SD de Jookie occupe les **IDs ACSI 0 et 1** : le **slot 1 est l'image
ACSI** montée ci-dessus (ID 0), le **slot 2** se monte à part (ID 1, `sd2=` dans `neost.cfg`).
INQUIRY, slot vide, `US_CONF.TOS`, horloge et options de ligne de commande :
[UltraSatan](../docs/EXTENSIONS.md#ultrasatan--interface-sdmmc-sur-le-bus-acsi---ultrasatan-gui-hard-disks).

## Trois choses à savoir

- **Monter relance la machine.** Le TOS ne sonde les disques qu'au boot ; NeoST enchaîne
  donc un *hard reset* après chaque montage ou éjection. Ce qui tournait est perdu.
- **GEMDOS est exclusif avec la cartouche.** Le lecteur GEMDOS occupe le port `$FA0000`
  (il y installe une cartouche système) : monter un dossier éjecte la cartouche externe.
- **GEMDOS passe derrière les partitions.** Le dossier prend la première lettre libre après
  les partitions ACSI, SCSI et IDE (**C:** sans image) ; la page affiche les lettres
  effectives. Un avertissement (« GEMDOS and disk partitions both use … ») ne subsiste que
  pour un dossier à sous-dossiers de lettres explicites (`C/`, `D/`…) qui chevauche une
  partition. Détail :
  [Disque dur GEMDOS](../docs/IMPLEMENTED.md#disque-dur-gemdos-émulation-hd-façon-hatari).

## En ligne de commande

Les mêmes montages existent côté headless et sont mémorisés dans `neost.cfg`
(`gemdos=`, `acsi=`) :

```sh
./build/neost-headless <rom> --gemdos hd/JEUX          # dossier hôte → C:
./build/neost-headless <rom> --acsi   hd/disque20mo.img # image ACSI (alias --hd)
```

Le contenu de ce dossier (hors ce README) est **ignoré par git** : les images de disque
dur sont volumineuses et souvent chargées de logiciels sous copyright.
