# Catalogues et empreintes de disquettes (data/compdisks)

Métadonnées qui nomment une image de disquette : catalogues de compilations de la scène, de domaine
public et de magazines, et empreintes TOSEC et No-Intro. À ouvrir pour la provenance, la licence ou
la couverture d'un fichier, ou pour refaire un import. Le bureau les charge au démarrage
(`src/gui/AppInit.cpp`) et `src/io/CompDisks.cpp` les interroge pour la page Floppy et la borne.
Ce README part dans les paquets avec les catalogues et `LICENSE` (`packaging/stage_free_data.sh`) :
rien de privé ici.

## CompDisks.json

Catalogue de **4 515 disquettes de compilation** de la scène Atari ST, par équipe (Automation,
Pompey Pirates, Medway Boys, D-Bug…) : pour chacune, le nom de fichier attendu (`File`), l'équipe,
les jeux qu'elle contient (`Games`) et la clé de sa capture de menu (`Screenshot`, non fournie).

- **Source** : <https://github.com/dimfilhub/Atari-Compilation-Disks>, commit
  `d70d6193e1970d65bd72b3c5dccdfd0028ec02c3`, fichier `CompDisks.json`.
- **SHA-256** : `abdda05eb7440aca414b41e5d986bc4497674a44530440edf25e481feb41427b`.
- **Licence** : MIT, © 2026 Dimitris Filios — texte complet dans `LICENSE`, à joindre à tout
  paquet qui embarquerait ce fichier (et à nommer dans `packaging/licenses/THIRD-PARTY.txt`).
- **Aucune image disque** : seulement des noms et des listes de jeux.

Lu par `src/io/CompDisks.cpp` : la page Floppy et la borne affichent l'équipe, le numéro
et les jeux d'une disquette reconnue. Embarqué dans les paquets avec sa licence.

Au démarrage, NeoST lit aussi `disks/LGD/index.tsv` s'il existe. Pour une image LGD
sans correspondance dans le catalogue, il reprend les titres ou les noms de
programmes de la ligne qui correspond à son chemin relatif dans la collection.

## SuperGAU.json

**939 numéros de compilation**, dont **909 avec des titres indexés**. NeoST
affiche le numéro et les titres connus dans la page Floppy et dans la borne.
La recherche Floppy trouve les images locales par titre, nom de fichier ou
numéro. Placer les images ou ZIP dans `disks/` ou un sous-dossier. Les noms
`GAU_001.MSA` et `SuperGAU Compilation 001 (19xx)(SuperGAU).zip` désignent le
même numéro. Les variantes TOSEC partagent les métadonnées de leur numéro.

- Les numéros viennent de la liste de repli d'[Arcade STE](https://www.atari-pd.de/ARCADE-STE/),
  par Hadley B. Jones, consultée le 2026-12-07. Elle nomme 949 archives, dont 10
  variantes. L'URL `PD_Software/SuperGAU/supergau.txt` renvoyait HTTP 404.
- Les titres sont les associations factuelles des lignes `GGnnn` de
  l'[index Atari ST Games on Menu disks](https://atari.8bitchip.info/MenuDG.html)
  de Bruno. Chaque ligne `GGnnn` reprend le dernier titre indiqué. Le contenu
  est partiel et peut varier d'une édition à l'autre. Les 30 numéros sans titre
  relevé restent identifiables par leur nom. Aucune image n'est incluse.

## AtariPD.json

**83 entrées Falcon et 190 entrées GFA-Club** relevées le 2026-12-07 auprès
d'Atari-PD (Hadley B. Jones). Sont repris les noms des archives, les numéros
et les titres des programmes indiqués dans les notices. La recherche Floppy
peut retrouver `FA_009.ZIP` avec « Fraktal ». Pour GFA-Club, le nom sans
suffixe TOSEC sert d'alias à l'édition de base et les variantes nommées
gardent leur propre entrée. Les ZIP à base de fichiers nécessitent un
dossier GEMDOS ou une image de disquette créée à partir de ces fichiers.
[Falcon](https://www.atari-pd.de/public-domain/index.php?rubrik=falcon) ·
[GFA-Club](https://www.atari-pd.de/public-domain/index.php?rubrik=gfa-club)

## SidecarTridge.json

**130 images individuelles** tirées le 2026-12-07 des 36 fichiers CSV
numériques et alphabétiques du dépôt public SidecarTridge. Le relevé
conserve les noms de fichier, titres et catégories. Les familles de
compilations déjà couvertes sont écartées à l'import pour éviter les
doublons. L'index de nouveautés `_.csv` répète des entrées déjà présentes
dans les autres fichiers. Projet source sous GPL-3.0.
[Dépôt SidecarTridge](https://github.com/sidecartridge/atarist-public-floppy-db) ·
[Documentation du catalogue](https://docs.sidecartridge.com/sidecartridge-multidevice/publicfloppydb/)

## FaSTClub.json, Floppyshop.json et STFormat.json

- **FaST-Club** fournit **859 entrées** Atari-PD, dont **798 avec un contenu
  renseigné**. Le nom sans suffixe TOSEC sert d'alias à l'édition de base.
  [Catalogue FaST-Club](https://www.atari-pd.de/public-domain/index.php?rubrik=fast-club)
- **Floppyshop** fournit **4 067 références** dans 16 rubriques. Les noms
  de programmes sont repris des titres mis en évidence dans les notices et
  associés aux noms des archives, par exemple `MID-0011.zip`.
  [Catalogue Floppyshop Gold](https://www.exxosforum.co.uk/atari/PDL/FLOPPYSHOP/index.htm)
- **ST Format** couvre **103 disquettes** dans les 86 numéros. Les parties
  sont distinctes, par exemple `stf52a.zip` et `stf52b.zip`. Les fichiers
  TOSEC portant une référence à un numéro documenté reprennent aussi ses
  titres de programmes lors de l'identification par empreinte.
  [Index des disquettes ST Format](https://www.exxosforum.co.uk/atari/STF/index.htm)

Les trois relevés du 2026-12-07 contiennent les noms et titres indexés.
Les supports restent des fichiers locaux dans `disks/`.

## Fingerprints.tsv

**29 225 empreintes** issues du DAT pack TOSEC 2025-03-13 (Atari ST en
`.ST` et `.STX`) et du DAT No-Intro Atari ST IPF du 2026-11-14.
La ludothèque Floppy et la borne utilisent le format, la taille et le CRC32
pour reconnaître un fichier renommé. Les entrées ambiguës sont écartées à
l'import. Pour une archive, ce contrôle se fait sur les images extraites
dans le cache de NeoST après le premier montage.
[TOSEC](https://tosecdev.org/downloads/category/59-2025-03-13) ·
[No-Intro Atari ST](https://github.com/libretro/libretro-database/blob/master/metadat/no-intro/Atari%20-%20ST.dat)

```sh
python3 tools/import_floppy_dats.py --tosec /chemin/tosec.zip --no-intro /chemin/atari-st.dat \
  --st-format data/compdisks/STFormat.json data/compdisks/Fingerprints.tsv
```

## disks/atari-legend.tsv — import facultatif d'Atari Legend

L'import local et facultatif lit un export public MariaDB `.sql.gz` fourni
par l'utilisateur. Il associe les images locales `.ST`, `.MSA` ou `.STX`
aux éditions et menus par SHA-512. Les ZIP à image unique sont aussi pris
en charge. Le fichier `disks/atari-legend.tsv` reprend les titres et les
contenus de menus reconnus, sous la licence CC BY-NC-SA 4.0 de la source.
NeoST le charge au prochain démarrage. Relancer l'import après un déplacement
ou un remplacement de médias.
[Exports et licence Atari Legend](https://www.atarilegend.com/data/database-dumps)

```sh
python3 tools/import_atari_legend.py /chemin/atari-legend.sql.gz disks
```

## data/demozoo/ — relevés Demozoo

Les relevés [ST/E](../demozoo/ST-E.tsv) et [TT et Falcon](../demozoo/TT-Falcon.tsv)
sont consultables depuis le harnais de démos. La [recette et les étalons](../../docs/TEST_SOFTWARE.md#catalogue-demozoo-tt-et-falcon)
indiquent comment retrouver les productions et rejouer les cas intégrés.
