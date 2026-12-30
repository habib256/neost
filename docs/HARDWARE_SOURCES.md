# Sources de test relevées sur le fer

## Retrouver une preuve

Pour corriger l’émulation ou réviser un [grade](../CLAUDE.md#grades), choisir la machine
et le signal, puis ouvrir le relevé d’origine. Les cinq dossiers ci-dessous se trouvent
sous `extern/datasheets/`. Chacun contient un `index.html` pour la lecture et des tables
TSV pour la recherche. Les chemins des pièces se lisent depuis le dossier du catalogue.

| Question | Étude et limites de la preuve | Dossier local et point d’entrée |
|---|---|---|
| 68000, exceptions, Timer B, HWTST, Mega STE, YM, WD1772 ou VIDEL en RGB | [Mesures Atari-Forum](ATARI_FORUM_MESURES.md) et [contrôles reproductibles](ATARI_FORUM_MESURES.md#rejouer-les-contrôles) | `atari-forum/` · `inventaire.tsv`, `complements.tsv`, `suite.tsv`, `silicium.tsv`, `retours.tsv` |
| GLUE, DMA/ACSI du STE, GAL, DSP ou diagnostics Atari | [Signaux et diagnostics](SILICIUM_MESURES.md), dont [les deux chemins dans U68](SILICIUM_MESURES.md#deux-chemins-dans-u68) | `silicium/` · `inventaire.tsv` |
| Arbitrage du Falcon, rafales VIDEL, rafraîchissement, blitter ou DMA du ST | [Mesures du bus](BUS_FALCON_MESURES.md) et [relecture des captures](BUS_FALCON_MESURES.md#refaire-les-comptages) | `exxos/` · `discussions.tsv`, `sources.tsv`, `mesures/sources.tsv` |
| Future CT60 ou CT63, horloge, flash, SDRAM, cartes filles | [Architecture](CT60_SOURCES.md) et [chronogrammes de Czuba](CT60_SOURCES.md#arbitrage-et-chronogrammes) | `ct60/complements/` · `sources.tsv`, `fronts.tsv` |
| Versions des CPLD et recherches des originaux | [Matrices JEDEC](CT60_SOURCES.md#identifier-les-fichiers-de-programmation), [recherche des sources ABE-60 et SDR-60](CT60_SOURCES.md#où-en-sont-les-sources-abe-60-et-sdr-60) et [état du tracé du VIDEL](ATARI_FORUM_MESURES.md#videl-et-jeux-de-registres) | `ct60/controleurs/` · `versions.tsv`, `provenances.tsv`, `depots.tsv`, `lectures.tsv` |

Les originaux Saleae viennent d’Atari-Forum. Lire `atari-forum/15-Falcon-bus/captures.tsv`
pour les corrections de câblage et `atari-forum/26-Saleae/canaux.tsv` pour les voies.
Les chemins de `exxos/mesures/sources.tsv` sont relatifs à **`atari-forum/`**.
Les pièces de la CT60 concernent une carte accélératrice. Pour le Falcon030 de série,
partir des [mesures du bus](BUS_FALCON_MESURES.md).

Depuis la racine de NeoST, ces trois commandes retrouvent les annotations à relire,
les inventaires citant un auteur ou un fichier, puis les valeurs mesurées.

```sh
python3 tools/grade_census.py --details
rg --no-ignore -il -g '*.tsv' 'redpixel|ABE_V7A' extern/datasheets/
cat extern/datasheets/exxos/mesures/refresh.tsv
```

Les collectes restent **hors Git**. Si elles manquent dans un autre arbre de travail,
repérer le dépôt qui les contient avec `git worktree list`. Le script
`tools/setup_silicon_refs.sh` récupère les références qu’il énumère, sans recréer ces
cinq catalogues. Pour contrôler un dossier, y lancer `shasum -a 256 -c SHA256SUMS`
ou utiliser `SHA256SUMS.txt` dans `atari-forum/` et `silicium/`.

### Avant de changer un grade

Consulter le [TODO](../TODO.md) § 3 pour la puce, § 5 pour les preuves et § 10 pour
le Falcon. Distinguer [le grade du commentaire et la référence du banc](REFERENCE_LADDER.md).
Le [recensement](REFERENCE_LADDER.md#recensement-des-grades) aide à trouver les citations
fragiles. Il ne valide ni le contenu de la source ni son application à une autre machine.

| Point du code | Observation sur le Falcon030 de redpixel [A] | Ce qui reste à vérifier [F] |
|---|---|---|
| `falcon_ram::refreshAt` dans `src/core/FalconRam.hpp` | [192 horloges en moyenne](BUS_FALCON_MESURES.md#rafraîchissement-en-st-ram) à 16 MHz, 96 à 8 MHz, 4 horloges d’occupation | La dispersion de phase reste à modéliser (étendue de 28 à 30 horloges ramenées à 16 MHz, ID 7 à 11). |
| `falcon_ram::wait`, `Videl::ramOccupation` | [Loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) et [coupures de page](BUS_FALCON_MESURES.md#position-des-coupures) | [Décaler la base vidéo](BUS_FALCON_MESURES.md#essai-discriminant-sur-la-base-vidéo) pour tester la frontière supposée de 4 Kio. |
| `Blitter::noteCpuBusAccess` | [Prise et restitution du bus](BUS_FALCON_MESURES.md#prise-et-restitution-du-bus), séquences 64 + 64 et 65 + 63 | Le délai de départ n’a qu’une occurrence. À 8 MHz, aucune capture. |

## Inventaire initial

Recherche du 2026-12-10, synthèse de cinq notes (vidéo et GLUE, CPU et bus, son et E/S, TT et
Falcon, collections et communautés). Chaque affirmation sur le matériel porte son grade NeoST :
**A** mesure sur machine réelle, **B** document primaire, **C** ROM désassemblée, **D** autre
émulateur, RTL ou FPGA, **E** affirmé sans source, **F** inconnu.

Pour aucune des six machines, la recherche n'a trouvé de source de la qualité des tests BLiTTER
de Cyprian. Ceux-ci réunissent trois choses : un programme publié, des photos de sa sortie sur un
STE réel, et l'accord de l'auteur. Ailleurs, il manque toujours au moins un des trois. Soit le
relevé est de grade A mais sans licence, ou son binaire est réservé aux membres d'atari-forum. Soit
le programme est libre mais ses attendus viennent d'un émulateur (grade D). Six relevés de grade A
restent pourtant exploitables. Leurs valeurs publiées se citent comme des faits, sans permission.
Depuis le 2026-12-10, règle du projet : un programme ou un relevé publié librement **sans
licence** se traite comme « sans modification, avec attribution » et se versionne tel quel, avec
son auteur et sa source ; seuls un logiciel commercial ou une restriction écrite de l'auteur
(archive CENTEK) l'empêchent :

- les **captures OSSC des bordures d'overscan** d'un STfm dans ses quatre wakestates et d'un STe ;
- les **relevés du hardscroll à 4 px** de Paulo Simoes et de Nicolas Pomarède ;
- la **loi de volume YM2149 de gwEm**, mesurée à l'oscilloscope ;
- la **ligne SOUND DMA d'HWTST** ;
- les **débits NemBench, CoreMark et CENTEK** du TT et du Falcon. Ils mesurent entre autres une
  perte de 25 % de débit de la ST-RAM du Falcon en True Color, un nombre que NeoST tient
  aujourd'hui pour inconnu ;
- les **cartes de bus errors du TT et du Falcon** d'Hatari, rejouées de bout en bout depuis le
  2026-12-10 (`tools/run_hatari_suite.py`, six cas `hardware`). Ce rejeu a trouvé un écart, corrigé
  le même jour : sur un vrai Falcon, les octets `$FF9200-$FF9203` et `$FF9220-$FF9223` se lisent
  sans bus error, alors que NeoST leur appliquait la règle du STE.

Ces relevés comptent parce qu'ils jugent ce qu'aucun RTL ne juge : la géométrie visible, le
partage du bus avec la vidéo, les états d'attente. Les bancs CoreMark et NemBench comparent aussi le TT et le Falcon aux mesures de machines de série. Côté CPU nu, rien de public ne dépasse le grade D.

## Ce qui manque presque partout : le binaire, la licence ou le fer

Le critère « Cyprian » exige que l'attendu vienne du silicium et que le programme puisse être
rejoué. Les cinq axes de recherche bloquent aux mêmes endroits.

**Collecte locale du 27 décembre 2026.** Les pièces d’Atari-Forum sont réservées aux membres
[connectés](https://www.atari-forum.com/viewtopic.php?p=236046). Les archives HWTST, les programmes
de défilement, les captures de bus du Falcon et les schémas d’ijor sont maintenant accessibles dans
`extern/datasheets/atari-forum/index.html`, hors Git. Les [mesures et contrôles](ATARI_FORUM_MESURES.md)
complètent l’inventaire initial avec les relevés YM, DSP, BLITTER, VIDEL et Combel.
Pour le [68000 sur STE](ATARI_FORUM_MESURES.md#68000-sur-ste), la section 21 donne les durées
et les phases de Dio. Les [manuels de maintenance](ATARI_FORUM_MESURES.md#timer-b-et-diagnostic-atari)
de la section 25 décrivent les tests de l’affichage et du MFP sur STF et Mega ST.
Les sections 27 à 31 ajoutent [quatre modes RGB du Falcon](ATARI_FORUM_MESURES.md#fronts-du-videl-en-rgb),
les [enregistrements du YM sur STFM et STE](ATARI_FORUM_MESURES.md#signaux-du-ym2149-sur-stfm-et-ste),
le [tracé du WD1772 et les tables de Troed](ATARI_FORUM_MESURES.md#wd1772-et-glue) et les
[chiffres de dspmark](ATARI_FORUM_MESURES.md#port-hôte-et-st-ram).
La section 32 réunit le [banc BLITTIME et les 390 mesures du Mega STE](ATARI_FORUM_MESURES.md#blittime-sur-mega-ste).
La section 33 contient les [quatre tables d’exceptions du STE](ATARI_FORUM_MESURES.md#exceptions-du-68000-sur-ste).
La section 34 indique les recherches encore ouvertes et les versions écartées.

**Bus et diagnostics Atari.** Le [complément sur le silicium](SILICIUM_MESURES.md)
réunit les chronogrammes du port hôte Falcon, de DTACK sur GLUE Ricoh et du DMA ACSI
sur STE. Les sources Atari de CHNLTST et du diagnostic Falcon 1.21 complètent ces
mesures. Ouvrir `extern/datasheets/silicium/index.html` pour retrouver les originaux.
Le test SCSI de CHNLTST écrase les 254 derniers secteurs du disque.

**Exxos et mesures du Falcon.** Le [dossier du bus](BUS_FALCON_MESURES.md) distingue
les chronogrammes du forum, les corrections de câblage Atari et la relecture des treize
captures Saleae de redpixel publiées sur Atari-Forum. Le dossier local
`extern/datasheets/exxos/index.html` permet de retrouver les pièces.

**CT60 et CT63.** Les [schémas, registres et tests de démarrage](CT60_SOURCES.md)
s’appuient sur les guides successifs de Czuba et les sources de CT60TOS.
Ouvrir `extern/datasheets/ct60/complements/index.html` pour les schémas et
`extern/datasheets/ct60/controleurs/index.html` pour les versions compilées.

**Les suites libres.** Leurs attendus viennent d'un émulateur.

- Dans `tests/` d'Hatari, seul `buserror` dit ses résultats « taken on real machines ». `cycles`,
  `cpu`, `blitter`, `serial` et `screen` ne citent aucun relevé. Les références
  `flix_st.png`/`flix_ste.png` sont des captures d'Hatari, et le test blitter de Christian Zietz
  (`blitemu`) ne mentionne aucun passage sur le fer. Grade [D]
  ([hatari/tests](https://github.com/hatari/hatari/tree/main/tests)).
- Les deux cœurs FPGA du Falcon prennent Hatari pour référence. Falcon_MiSTer se décrit « with the
  [Hatari] emulator as the behavioural reference for every device » et n'a pas de licence
  déclarée ([Falcon_MiSTer](https://github.com/apolkosnik/Falcon_MiSTer/blob/main/README.md)).
  FalconFPGA (GPL-3.0) affiche son auto-test DSPT1 « PASS » sur le FPGA, pas sur un Falcon
  ([FalconFPGA DSP.md](https://github.com/dave-1024/falconfpga/blob/main/Falcon030_rtl/docs/DSP.md)).
  Grade [D] tous les deux. Leur accord avec Hatari ne vaut pas plus qu'Hatari seul.

**Les cartouches de diagnostic Atari.** Elles restent un témoin de contrat ([C]) et sont sous
droits. Best Electronics vend la cartouche TT rév. 1.5 et la cartouche Falcon rév. 1.27 50 $
chacune ([Best Electronics](https://best-electronics-ca.com/service_.htm)). La cartouche ST v4.3
n'est connue sur le fer que par un récit sans valeurs (260ST, [A] faible), sous licence CC BY-SA
2.0 UK ([ctrl-alt-rees](https://ctrl-alt-rees.com/2022-10-16-how-atari-st-service-engineers-diagnosed-faults-in-1989-rare-hardware-hands-on.html)).

La filière la plus productive reste celle de Cyprian et de Christian Zietz,
déjà sources de NeoST : la même communauté (exxosforum, atari-forum) a produit les relevés
NemBench du TT et le tableau CoreMark. Le journal de Steem SSE remercie aussi Cyprian « for good
test programs », autres que les tests BLiTTER. Ces programmes n'ont pas été identifiés
([t2e.pl, Steem SSE beta 3.9.2](https://www.t2e.pl/News/bety-i-svny.406/atari-steem-sse-beta-3.9.2-230417.17468)).

## Sources et usages dans NeoST

Le tableau sépare ce qui est rejoué de ce qui est seulement cité. Les statuts ont été contrôlés
dans le dépôt le 2026-12-10.

| Source | Machines | Grade | Licence | Usage actuel dans NeoST |
|---|---|---|---|---|
| Hatari `tests/buserror/results` : `st`, `mst4`, `ste`, `mste4` | 1040 STF, Mega ST4, STE, Mega STE (carte VME Crazy Dots) | [A] tiers, révision des puces non consignée | GPL-2.0+ | Rejoué de bout en bout : `tools/run_hatari_suite.py`, 8 cas `hardware` |
| Hatari `tests/buserror/results` : `tt_{b,w}`, `fal_{c,n}_{b,w}` | TT sous TOS 3.06 ; Falcon en mode compatible et en mode normal | [A] tiers ; `fal_n` corrigé à la main en 2021 | GPL-2.0+ | Rejoué de bout en bout depuis le 2026-12-10 : `run_hatari_suite.py`, six cas `hardware` sous EmuTOS 512 ; le mode compatible passe par un programme AUTO qui efface le bit 5 de `$FF8007`. Le selftest garde aussi l'empreinte FNV-1a du décodage |
| HWTST de ljbk, horloges CPU/MFP et rapport de vitesse du Mega STE | Mega STE, STE, STF, Mega ST4 | [A] tiers | Exemplaires locaux | `tools/run_hwtst_loop.py`, `hardware` pour le rapport. [Boucle de la v004 et essai local](ATARI_FORUM_MESURES.md#mega-ste-et-hwtst) [F] |
| Table YM 16×16×16 de Paulo Simoes | 1040 STF, TOS 1.0 UK | [A] tables brutes de ljbk | GPL-2.0 pour la copie Hatari | [4 096 niveaux ST Replay vérifiés](ATARI_FORUM_MESURES.md#ym2149) |
| WSDETECT de Troed | ST, wakestates | Attendus tirés du source, échelon `rom` | CC0 | `tools/run_wsdetect.py`, 7 cas |
| Images Pasti `.stx` | Lecture du WD1772 sur ST | [A] pour le contenu, [C] pour le format | Images surtout commerciales | Lecteur STX |
| Cartouche Field Service du Mega STE | Mega STE | [C] | ROM Atari, média privé | `run_megaste_diag.py`, échelon `rom` |
| fx68k | 68000 | [D] RTL | GPL-3.0 | `run_fx68k_bench.py`, échelon `rtl` |
| SingleStepTests `m68000` | 68000 | [D] (microcode de MAME) | MIT | `tools/run_moira_runner.sh`, hors paliers |

**Bus errors du TT et du Falcon, rejoués le 2026-12-10.** Le selftest ne contrôlait que la table
de décodage du modèle ; le rejeu lance `buserr_b.prg`/`buserr_w.prg` sous EmuTOS 512 sur le TT et
le Falcon émulés, et exerce aussi le chemin d'exception du 68030. Il a trouvé un écart : sur un vrai
Falcon, dans les deux modes de bus, les octets `$FF9200-$FF9203` et `$FF9220-$FF9223` se lisent sans
faute (`fal_n_b.txt`, `fal_c_b.txt`), alors que NeoST leur appliquait la règle du STE (lecture en
octet du crayon optique interdite, port de `joy.c`). Corrigé dans `Bus::rdStePads`. Réserve : le
relevé du Falcon en mode normal a été pris avec une carte Magnum qui intercepte
`$FF8060-$FF8063`, corrigé d'après un témoignage : « Stock Falcons generate a bus error here.
Thanks to Christian Zietz for the hint! »
([Hatari 95ba6079](https://github.com/hatari/hatari/commit/95ba60799cb9edc8f9ef77cc2f6aa07b33db40bf)).

**HWTST et le son DMA.** Le banc lit le compteur DMA depuis le 68000 sur cinq secondes
mesurées au Timer A. À la cadence mono maximale, il obtient 50 066,4 Hz sur STE et
50 066,0 Hz sur Mega STE, dans la plage publiée (voir le tableau des verdicts).

## Trois relevés ST/STE nouveaux départagent déjà NeoST et Hatari

### Les captures OSSC des bordures d'overscan

C'est le meilleur candidat nouveau pour le ST. Une page du domaine ae.dhs.nu (groupe DHS) mesure à
l'OSSC (firmware 0.79) la géométrie d'un overscan à 230 octets. Les machines sont un **STfm
réel à 50,03 Hz, « all four wakestates tested »**, et un **STe réel**, comparés à Hatari dans sa
version de développement du 2017-08-13. Le grade est [A]
([ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)).

| Machine | Bordure gauche graphique | Bordure droite graphique | Total |
|---|---|---|---|
| STfm WS1 | 51 px | 42 px | 413 px |
| STfm WS2 | 48 px | 41 px | 409 px |
| STfm WS3 | 51 px | 42 px | 413 px |
| STfm WS4 | 49 px | 41 px | 410 px |
| STe | 51 px | 40 px | 411 px |
| Hatari (2017) | 48 px | 44 px | 412 px |

La page en tire deux constats [A] :

- l'image est « shifted four pixels left compared to ST-LOW » ;
- il y a **9 lignes de fond au-dessus du graphique sur STfm et STe, contre 0 sur Hatari**.

Les autres tests de la page :

- **STe sans stabilisateur, 224 octets** : bordures de 40 et 49 px, Hatari à 40 et 48 px.
- **Hauteur** : 29 lignes de bordure haute, 45 de bordure basse.
- **Limites de l'instrument** : l'OSSC « cut the image short at the bottom to only 273 lines ».
  Les fonds sont mesurés « with ruler », à quelques pixels près.

La page publie la boucle d'overscan et sert huit PNG, versionnés avec elle dans
`disks/etalons/ossc_overscan/` (2026-12-10). **Ces PNG ne sont pas des captures** : ce sont des
schémas dessinés de la trame 512 × 313, en couleurs conventionnelles, qui encodent les mesures au
pixel ; les mesures elles-mêmes viennent de l'OSSC. La page n'est pas signée et ne donne ni
licence ni révision de carte ; elle est hébergée sur la page personnelle d'Anders Eriksson
(« This is the homepage of Anders Eriksson », https://ae.dhs.nu/).

**Pourquoi c'est important pour NeoST.** `TODO.md` garde ouvert l'item `screen/flixfull.prg` en
[F] : « NeoST est 4 px à gauche d'Hatari… Tranche : une capture sur machine. » La réserve [F] de
`shforstv` sur le repère horizontal attend elle aussi une capture réelle. L'OSSC n'échantillonne pas
la même origine que NeoST, donc une constante de décalage par machine est inévitable. Les mesures
**relatives** se jugent pourtant sans elle :

- les écarts entre wakestates (51/48/51/49 px à gauche) ;
- l'écart entre bordure gauche et droite ;
- le décalage de 4 px par rapport à ST-LOW, mesuré dans une même capture.

Le banc `run_ossc_overscan.py` assemble trois prises de 416 px, décalées de
huit pixels, en vérifiant leurs recouvrements. Dans l’image de 432 px, le fond
vert distingue la fin du graphisme de la coupure de la sortie RGB. Les 192
lignes ST-LOW donnent le repère horizontal. La trace contrôle les octets lus
sur chacune des huit lignes consécutives du listing.

DHS a mesuré la largeur du fond du test à 230 octets **au-dessus des lignes
élargies**. Le banc isole la dernière ligne entièrement verte avant la première
ligne ST-LOW. Dans la capture étendue de 432 px, le fond remplissait auparavant
toute la largeur. Ses deux bords donnent maintenant 51/51, 48/55, 51/53 et
49/54 px sur STfm WS1–4, et 51/49 px sur STE, relativement à la zone active
de 320 px. Les quatre largeurs de droite du STfm sont des valeurs centrales
relevées à la règle. Le contrôle utilise ces valeurs pour détecter une
régression du modèle. La prise centrée de 416 px se trouve entièrement dans
cette fenêtre de fond.

À 230 octets, les cinq couples de largeurs graphiques du tableau sont reproduits,
avec une phase de −4 px modulo 16. Sur STE, neuf pixels de fond suivent les
40 px graphiques à droite. À 224 octets, le STE donne 40/49 px graphiques,
avec une phase de +8 px modulo 16. Pour le fond gauche de ce second essai,
le texte indique 48 px et le schéma `ste_224.png` en dessine 51. NeoST retient
le chiffre du texte. La légende de la figure 7 donne également 417 px au total.
Dans le PNG de 512 px, la plage colorée occupe les colonnes 45 à 464 incluses
et le cadre ST-LOW les colonnes 96 à 415, soit 420 px au total et 51 px à gauche.
Le banc signale cette discordance et échoue si la largeur sort des deux valeurs
publiées. Le fond droit des STfm reprend les valeurs approximatives
du relevé à la règle.

Le rendu applique ces limites dans le repère du faisceau aux lignes PAL basses
correspondantes. La boucle stabilisée fait une impulsion haute puis basse en fin
de ligne (cycles 444 et 456 dans le rejeu). La boucle courte STE ouvre la gauche
par le retrait à 20 octets, sans bascule tardive. Les largeurs décrivent la
sortie observée [A]. La répartition des délais entre GLUE, Shifter et sortie
analogique demeure inconnue [F].

Le test vertical (test 3 de DHS) décrit un retrait des deux bordures et des rasters
HBL. Le listing vertical n’est pas publié. Notre cartouche ouvre le haut en
passant à 60 Hz avant la ligne 34, rétablit le PAL, puis ouvre le bas. Elle
change la couleur 0 pendant la bande supérieure et remplit la mémoire vidéo
d’une couleur distincte. Sur STfm WS1–4 et STE, le banc exige neuf lignes de
fond, 274 lignes graphiques (29 + 200 + 45) et deux lignes noires en bas.

⚠ **Les deux dernières lignes sont en litige.** DHS les décrit de la couleur du fond, sur STfm comme sur STE.
Mais l’OSSC 0.79 coupait l’image avant elles, et la page l’écrit elle-même : « from other tests we’ve seen […]
two more lines with background colour, which we will assume is right ». NeoST les a peintes ainsi jusqu’au
2026-12-26. Elles sont noires depuis, pour trois raisons :

- [B] Atari, ST-4081 rév. A, feuille 30, porte PU008 : VBLANK s’active en PAL après la ligne 307 ;
- [B] les schémas des ST et du STE tirent R, G et B à la masse pendant BLANK ;
- la fenêtre verticale reste ouverte jusqu’à VSYNC, ligne 310, quand le bas est ouvert : sans BLANK, on verrait
  du graphisme sur ces lignes, pas du fond (déduit). Le fond est ce que dessine Hatari.

Sur ST, la ligne exacte vient d’Hatari [D], faute de schéma du GLUE. Tranché par `OSSCVERT.ST`, ci-dessous. Les captures portent sur le champ PAL de 285 lignes et le
banc vérifie que le cadrage adaptatif montre la bande peinte. Bordures fermées,
deux témoins STfm et STE gardent le même cadre et retrouvent les 200 lignes actives. Les comparaisons
aux anciens étalons de 276 lignes utilisent leur champ commun.

#### Refaire les deux acquisitions sur STE

Le banc génère deux disquettes FAT12 de 720 Ko avec un programme dans le
dossier AUTO. Utiliser un STE PAL en couleur, démarrer sur A: et réinitialiser
la machine pour quitter la sonde. Les images se génèrent depuis la racine du dépôt.

```sh
python3 tools/run_ossc_overscan.py --hardware-disk OSSC224.ST
python3 tools/run_ossc_overscan.py --hardware-vertical-disk OSSCVERT.ST
```

- **OSSC224.ST** affiche huit lignes élargies au-dessous d’une première ligne
  ST-LOW. Conserver le bord noir à gauche dans la prise. Mesurer, sur la même
  acquisition, la distance horizontale entre le premier pixel vert d’une ligne
  élargie et le premier pixel graphique de la ligne ST-LOW. Relever aussi le
  premier pixel vert sur la ligne de fond juste au-dessus de ST-LOW. Ces deux
  lectures distinguent un éventuel déplacement du bord entre lignes. Si l’acquisition
  redimensionne l’image, étalonner l’échelle avec les 320 pixels de ST-LOW et
  vérifier le pas de 16 pixels du motif. Une incertitude de trois pixels ST
  laisse les deux lectures possibles. Pour dater les signaux internes, relever
  sur la même ligne RGB, DE et BLANK avec une base de temps commune.
- **OSSCVERT.ST** affiche un fond vert puis bleu en haut, une plage graphique
  rouge et un fond bleu en bas. Enregistrer un champ entier, y compris le retour
  au noir après le bleu inférieur. Compter au milieu de l’image, en lignes
  source. Archiver la prise brute, la révision de carte et les réglages
  d’échantillonnage et de cadrage.

Sur la carte STE C300780-001 rév. A, la feuille 4 montre les sorties
`DE` et `XBLANK` du GST MCU U400 reliées au GST Shifter U401. La feuille 29
du ST-4081 permet de suivre les deux chemins jusqu’aux sorties du MCU. Pour
localiser un décalage sur cette carte, prendre HSYNC comme origine et comparer
les dates des fronts de DE, de XBLANK et du vert sur une ligne ordinaire et
une ligne à 224 octets. La période de 16 pixels du motif permet de convertir
les écarts de temps en pixels sur la même acquisition.
[Schéma de la carte, feuille 4](https://github.com/gyurco/MiSTery/blob/a00deb5b4e964124987d80ae854163b3edbd7555/doc/Atari_STe_Schematic_Rev_A_C300780-001_Oct_3_1989.pdf) ·
[Schéma du GST MCU, feuille 29](https://github.com/gyurco/MiSTery/blob/a00deb5b4e964124987d80ae854163b3edbd7555/doc/ST4081S.PDF).

Sous TOS 1.62 FR dans NeoST, la disquette horizontale produit huit lectures
consécutives de 224 octets et la même prise gauche que la cartouche. La
disquette verticale donne au centre neuf lignes de fond, 274 rouges et deux
bleues. Ces contrôles vérifient le démarrage et le motif des sondes. La mesure
sur STE physique reste à acquérir.

### Le hardscroll de 4 px de Paulo Simoes, relevé sur deux STF

Dans le fil « horizontal scrolling on ST » (août 2013), ljbk (Paulo Simoes) publie `4bit.prg`,
`beemove0.prg` et `beeshft0/1/2.prg`. Deux STF réels donnent des comptes rendus écrits, wakestate
par wakestate, grade [A] tiers, texte seul
([atari-forum p=236046](https://www.atari-forum.com/viewtopic.php?p=236046)) :

- **le STF de ljbk** : il retrouve en WS3 un état « LO/MD/LO leading to bands but no Spectrum 512
  dots », où beeshft1 échoue et beeshft2 marche. Bilan : « working on all wake up states except
  WS1 » ;
- **celui de Nicolas Pomarède** : en WS2, « both beeshft0 and beesft1 worked : correct display with
  all 4 horizontal scrolling », et en WS1, « -4 is not correct for any test program ».

ljbk décrit même un protocole pour forcer WS2 : tenir le reset à chaud pendant le reset à froid.

Aujourd'hui, NeoST ne juge ce hardscroll que contre le RTL GSTMCU (`rtl_lomedlo`, grade [D]).
**Limite.** Les états « à bandes » ne sont modélisés par aucun émulateur connu : un étalon ne
garderait que les cas stables, jugés qualitativement (plans décalés ou non). Le lot de ljbk est conservé dans
`02-Hardscroll/p236184/beeshft3.zip` avec sa [provenance](https://www.atari-forum.com/viewtopic.php?p=236184#p236184).

Un fait isolé s'y ajoute, de grade [A] en une phrase. Steven Seagal a mis à 1 le bit 0 de
`$FF820A` (synchro externe) sur un STE avec un moniteur CRT : « instant black display, reset
necessary » ([atari-forum p=291746](https://www.atari-forum.com/viewtopic.php?p=291746)). NeoST
mémorise et relit ce bit sur STE, d'après la feuille 10 du ST-4081 ([B]). Depuis le 2026-12-28,
un bit tenu toute la trame y donne un écran noir (`tests/external_sync_logic.cpp`).

### Le son : loi de volume YM et fréquence DMA

**La loi de volume YM de gwEm.** Gareth Morris l'a mesurée « on my Atari Mega2 ST and a Tektronic
digital oscilloscope », sur une voie seule, normalisée à $F = 1. Ses 16 valeurs vont de .000 à
1.00 ($8 = .069, $C = .287, $E = .648). Relevé de grade [A], sans licence : versionnable avec attribution (règle du projet)
([Alive 9](https://alive.atari.org/alive9/ymvolum.php)). Le selftest `testYmFixedVolume` compare les 16 niveaux via la sortie brute du générateur. Il ne juge pas le
mélange des voies, que couvre la table Simoes déjà intégrée.

**La fréquence du son DMA.** HWTST donne **50 067 Hz sur un 1040 STE et 50 067 à 50 068 Hz sur un
Mega STE** (mesures de Cyprian). Grade [A]
([atari-forum t=24853](https://www.atari-forum.com/viewtopic.php?p=230837)). La ligne du Falcon
(49 172 Hz) vient d'une carte modifiée à 95 MHz : elle ne vaut pas pour un Falcon de série
([atari-forum t=24862](https://www.atari-forum.com/viewtopic.php?t=24862)).

**Le mixage STE.** Le constat de PP, « PSG audio level is about 6x louder than DMA audio level »
sur STE, n'est qu'un ordre de grandeur sans instrument. Grade [A] faible, utile comme garde-fou
([STEamFix](https://atari.8bitchip.info/STEamFix.html)).

**Les commentaires d'Hatari.** Les mentions « verified/measured on real STF/STE » de Nicolas
Pomarède restent de l'[A] déclaré, sans programme publié, transmis par [D]. On les trouve dans
`fdc.c`, `acia.c` (« measured on a real 520 STF »), `ikbd.c` et `dmaSnd.c`
([Hatari](https://github.com/hatari/hatari)). Ils se transforment en sondes NeoST, pas en étalons.

## Débits et mesures du TT et du Falcon

Aux débits mémoire s’ajoutent les [chronogrammes Falcon](ATARI_FORUM_MESURES.md#falcon-et-combel)
et les [relevés du DSP et du SSI](ATARI_FORUM_MESURES.md#dsp56001-et-ssi). Les conditions de
chaque test déterminent les chiffres comparables, en particulier le mode vidéo et le cache.

### NemBench 2.1, le plus riche

**Falcon d'origine (Xerus).** « control key down (not activated CPX or ACC) and RGB monitor:
640x400x2C RGB 68030-16MHz » ([atari-forum p=212022](https://www.atari-forum.com/viewtopic.php?p=212022),
grade [A]). Le même relevé est fait en 640 × 400 True Color sur RGB :

| Accès linéaire, ST-RAM | 2 couleurs | True Color | Rapport |
|---|---|---|---|
| Lecture 32 bits | 5,475 Mo/s | 4,113 Mo/s | 0,75 |
| Écriture 32 bits | 6,660 Mo/s | 4,983 Mo/s | 0,75 |
| Copie 32 bits | 3,336 Mo/s | 2,501 Mo/s | 0,75 |

Les lectures en cache, elles, ne bougent pas. Ce **rapport de 0,75 est une mesure [A] de la
contention vidéo de la ST-RAM**. Le banc `tools/run_nembench.py` reproduit la comparaison dans NeoST. Le relevé matériel est compatible
avec l'analyse de Rodolphe Czuba : le VIDEL lit « par BURST de 17 LONG… 3, 1, 1, … 1 » et prend
32 % du bus en True Color. Cette analyse vaut [F] : un calcul, sans relevé
([centek.free.fr bench.zip](http://centek.free.fr/atari/ct2/bench.zip), `RAM_DEBI.TXT`).

**TT.** La ST-RAM donne **7,867 Mo/s en lecture comme en écriture**, sur deux machines.

- **dexterslab (2009)** : TT en ST haute, à 32 MHz, avec une carte MegaTT de 64 Mo en 60 ns
  ([atari-forum t=17970](https://www.atari-forum.com/viewtopic.php?t=17970)).
- **Cyprian (2012)** : même chiffre sur son propre TT.
- **Ordre de grandeur** : environ 16 horloges par mot long, cohérent avec les tranches de 250 ns
  du *TT030 Hardware Reference Manual* ([B],
  [archive.org](https://archive.org/download/tos306uk/Atari-TT030-Hardware-Reference-Manual_text.pdf)).
- **Limite** : la TT-RAM dépend de la carte installée (12,6 contre 14,8 Mo/s en lecture). Ce
  chiffre est moins fiable.

Cyprian a réuni ces chiffres dans un tableau en 2024. On y trouve « Falcon 030/16, ST-ram 5.345
6.488 » ([atari-forum p=463354](https://www.atari-forum.com/viewtopic.php?p=463354)). Ce relevé du
Falcon, fait par qq1975b, a été pris avec une carte Magnum, en ST haute : seule sa colonne ST-RAM
vaut pour une machine de série ([atari-forum p=233999](https://www.atari-forum.com/viewtopic.php?p=233999)).

**Binaire retrouvé le 2026-12-10.** L'auteur est Douglas Little (« Doug @ BSS », Black Scorpion
Software) ; « TITAN » désigne Titan Designs, qui diffusait Nemesis et Afterburner040. NemBench 2.1
est dans le « MC68040 ToolKit » (freeware, « copyright (c) 1996-7 Douglas Little », sans licence
écrite), versionné dans `disks/etalons/nembench/` (`TK505.ZIP` de la Fujiology Archive, binaire
de référence CRC `fe66569a`). Son doc dit qu'il compare « with a stock Falcon030 » en ST haute
monochrome : la référence d'un Falcon de série est dans le binaire.

### CoreMark de Christian Zietz, le plus facile à lancer

Le tableau CoreMark donne des scores de machines réelles, grade [A] tiers, sur les lignes de
machines :

- **ST, Mega ST et Mega STE** : 1,92 à 8 MHz ;
- **Mega STE à 16 MHz** : 2,12 sans cache, 3,62 avec ;
- **Falcon** : 3,17 à 8 MHz en 16 couleurs, 6,35 à 16 MHz en 16 couleurs et 5,38 en True Color (Christian Zietz, message n° 79) ;
  6,49 à 16 MHz en ST haute et 5,12 en 256 couleurs (Arthur, message n° 50). Aucun ne nomme le moniteur ;
- **TT** : 7,80 sur la ligne « TT 68030 @ 16 MHz », 8,70 sur la ligne « Ran from ST-RAM »
  sur un TT sans carte Storm, cache activé. Le message ne précise ni CACR, ni TOS, ni fréquence pour ce second essai. [Relevé de Christian Zietz du 21 février 2019](https://forum.atari-home.de/index.php/topic,15024.msg237339.html)

Les lignes MiSTery restent de grade [D]
([czietz/coremark wiki](https://github.com/czietz/coremark/wiki/Results)). Le binaire
`coremark-68k.zip` est publié en release. La licence du dépôt est rendue « Other (NOASSERTION) »
par GitHub ([czietz/coremark](https://github.com/czietz/coremark/)).

C'est un étalon de **débit**, pas de cycle. Un accord ne prouve rien au cycle près, mais un écart
de 1 % sur la ST trahirait un défaut d'état d'attente ou de partage vidéo. Il faut relire la
configuration exacte de chaque ligne dans le message source.

### CENTEK, GemBench et les notes de crossbar.c

**L'archive CENTEK** (`bench.zip`, SHA-256 `3f8f690b…`, 1998-1999) confirme NemBench de façon
indépendante : « ORIGINAL FALCON (ST-Ram only) 5.3 MB/s / 6.4 MB/s » en 640×480×2 ([A]). Elle
donne aussi Fractal CPU/FPU/DSP en 39,7/63,5/4,3 s et un débit IDE de 2,5 Mo/s
([CENTEK, Centurbo II Benches](http://centek.free.fr/atari/ct2/ct2_bnch.htm)). Deux réserves :

- **Machine** : l'archive avoue que sa colonne « F030 » de `CT2SPEED.TXT` est un Falcon équipé
  d'une CT2A.
- **Licence** : elle interdit toute publication « sans l'autorisation écrite de l'Auteur ». On peut
  citer les chiffres, pas versionner les fichiers.

#### GEMBench 6 : les machines d'origine d'exxos

GEMBench 6.08 (`GB608B31.zip`, SHA-256 `a1c75dd2…`, [exxosforum](https://www.exxosforum.co.uk/atari/last/GB6/)) livre dans
`SETS/*.GB6` les **temps en millisecondes** de quinze essais, relevés par exxos sur des machines nommées : ST, STE, Mega STE à
8 et 16 MHz avec et sans cache, TT, Falcon. C'est l'étalon le plus large du dépôt pour les cadences du bus : CPU, RAM, ROM,
blitter, coprocesseur. `tools/run_gembench.py` rejoue les huit relevés sous les ROM d'Atari. Le programme est « free for
personal nonprofit usage only » : il reste local, non versionné. Réserves : relevés [A] rapportés, sans photo ; le jeu ne dit ni la
révision des cartes, ni le modèle ou l'horloge du coprocesseur (un TT des deux semble avoir le sien à 16 MHz).

Il a tranché ou révélé, le 2026-12-26 : la ROM et les E/S du Mega STE à 8 MHz quand le processeur est à 16, la ROM du Falcon à
cinq horloges, la ST-RAM, la ROM et la TT-RAM du TT, et des instructions de FPU qui ne coûtaient rien.

**Les GemBench antérieurs** ne donnent que des pourcentages contre une référence interne
([AtariAge t=286578](https://forums.atariage.com/topic/286578-atari-falcon-dram-wait-states/)).
CENTEK le juge lui-même « not serious » (`CT2B_BNH.TXT`,
[bench.zip](http://centek.free.fr/atari/ct2/bench.zip)).

**Les notes de `crossbar.c` d'Hatari** sont mesurées « on a real Falcon ». Elles portent sur
SNDINT selon le bit 0 de `$FF8900` et sur le mode boucle verrouillé pendant le DMA. Ce sont de
l'[A] relayé sans programme, déjà citées [D] dans `Crossbar.cpp`
([crossbar.c @ 36a8acf0](https://github.com/hatari/hatari/blob/36a8acf02bb3f08749d1a4db165f85328e60793b/src/falcon/crossbar.c)).

**Décapsulation.** [ijor a publié la netlist du Combel](https://www.atari-forum.com/viewtopic.php?p=504492#p504492)
le 8 novembre 2026. Le fichier SPICE est une reconstruction [D], avec paramètres électriques
génériques. [Ce que sa simulation tranche](COMBEL_NETLIST.md), [brochage et contrôle sur le bus](ATARI_FORUM_MESURES.md#accès-ram).
Pour le VIDEL, la collecte contient la photo du silicium, le tracé et des schémas partiels.
La netlist reste à retrouver sur le [site du projet](https://mikrosk.github.io/decap/) ou auprès des auteurs.
Les [relevés de DE, G5 et VREQ](ATARI_FORUM_MESURES.md#fronts-du-videl-en-rgb) permettent déjà de
contrôler l’ordre des événements sur les lignes actives de quatre modes.

### Documents d'usine du Falcon et du TT (2026-12-27)

| Document | Ce qu'il tranche |
|---|---|
| Équations des GAL du Falcon, S. Amsdon (`F030_GALs_Amsdon.zip`) | décodage et DTACK des E/S (U62, U63, U67, U68) : [C] |
| *Falcon030 Toolkit* v1.1, 1er févr. 1993 (`Atari_Falcon030_Toolkit_v1.1_1993-02-01.pdf`) | cycle d'E/S de 4 horloges, niveaux audio, priorité du bus : [B] |
| État des ordres de modification, 1993 (`Atari_Falcon030_ECO_Status_1993.pdf`) | ordre des TOS 4.02, 4.03 et 4.04 : [B] |
| Brouillon « TT Spec », 31 mars 1989 (techpubs, `TTSPEC.TXT`) | remise à zéro du SCU, avec sa spécification et les schémas : [B] |
| Falcon030, « Section Two », 18 septembre 1992 (techpubs, `F03021.TXT`, sha256 `ca58a28a…`) | chien de garde de 16 µs, « programmable to 32usec », et causes des erreurs de bus : [B] |
| MCU du TT (techpubs, `MCU.TXT` et `CHIPDOCS/4133.DOC`) | registre cartouche `$FF9000`, adresse DMA de 8 bits en `$FF8609`, rapidité des ROM : [B] |
| SDMA du Falcon (techpubs, `SDMA.TXT`) | l'enregistrement est toujours en 16 bits : [B] |
| `GLUE.TXT`, `DCU.TXT`, `FUN.TXT`, `RTC.TXT`, `ADMA.TXT`, `DIAGNOST.3_3` (techpubs) | lus le 2026-12-30, rien de plus : `GLUE.TXT` est une autre édition de `SCU.TXT`, les autres décrivent des broches ou des menus |

Tous sont épinglés par `tools/setup_silicon_refs.sh`.

## Le CPU nu plafonne au grade D

Aucune sortie de test 68000 ou 68030 capturée sur un ST, un TT ou un Falcon n'a été trouvée.

**Le cputest de WinUAE.** Il porte une cible Atari, « STF/STE/TT/Falcon », écrite par Nicolas
Pomarède. Ses attendus viennent du cœur UAE : « All the CPU logic comes from UAE CPU core »
([cputest readme @ 91fade10](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)).
L'auteur affirme un rapprochement complet avec le fer, mais aucun relevé n'est publié, et le
comptage des cycles est réservé à l'Amiga. Le 68030 y est couvert sans MMU ni instructions de
cache. Grade [D], licence GPL-2.0.

**SingleStepTests.**

- `m68000` est généré par le 68000 microcodé de MAME, de l'aveu de ses auteurs faux pour TAS et
  TRAPV ([D], MIT). NeoST le joue déjà
  ([SingleStepTests/m68000](https://github.com/SingleStepTests/m68000)).
- `680x0` n'a pas de licence. Sur un vrai 68000, un banc y trouve 1 642 écarts sur `ASR.b`
  ([transistorfet/68k-test-runner](https://github.com/transistorfet/68k-test-runner), GPL-3.0).

**Les documents d'ijor.** `div68kCycleAccurate.c` donne les cycles exacts de DIVU et DIVS, sous
GPL-2.0+, mais ne dit pas comment ils ont été obtenus : grade [E]. Il pourrait servir d'oracle
indépendant dans `neost-selftest`
([pasti.fxatari.com](http://pasti.fxatari.com/68kdocs/div68kCycleAccurate.c)). YACHT, lui, est
grade [E] sans licence
([gendev p=19775](https://gendev.spritesmind.net/forum/viewtopic.php?p=19775)).

## Tableau de décision des candidats nouveaux

| Candidat | Machines | Grade | Licence | Effort headless | Permission utile |
|---|---|---|---|---|---|
| Bus errors TT et Falcon d'Hatari, rejeu de bout en bout | TT, Falcon | [A] ; [E] sur `$FF8060-63` du `fal_n` | GPL-2.0+ | **Fait le 2026-12-10** : 6 cas dans `run_hatari_suite.py`, un écart trouvé et corrigé | Aucune |
| Ligne SOUND DMA d'HWTST | STE, Mega STE | [A] | Valeurs citables | Rejoué : compteur de fetch sur 5 s au Timer A | Aucune pour les valeurs |
| Loi YM de gwEm | Mega ST | [A] | Aucune ; valeurs citables | Rejoué : une voie du générateur sur 16 niveaux | Aucune pour les valeurs |
| Captures OSSC des bordures | STfm WS1-4, STe | [A] | Aucune | Rejoué pour huit lignes à 230 octets, phase et bords visibles | Aucune (sans licence : avec attribution) ; auteur à identifier |
| CoreMark | ST à TT et Falcon | [A] (lignes réelles) | NOASSERTION | Faible : binaire en AUTO, lire le score | Aucune (sans licence : avec attribution) |
| NemBench 2.1 | Falcon, TT | [A] | Freeware sans licence (D. Little) : avec attribution | Rejoué : lecture des trois débits sur la console TOS | Aucune |
| GEMBench 6, jeux d'exxos | ST, STE, Mega STE, TT, Falcon | [A] rapporté | Usage personnel non lucratif : jamais versionné | Rejoué : `run_gembench.py`, huit relevés, quinze essais | Aucune pour les valeurs |
| CENTEK `bench.zip` | Falcon | [A] « ORIGINAL F030 », [E] analyse | Publication interdite sans accord écrit | Comparaison de chiffres | R. Czuba, pour versionner |
| Hardscroll de ljbk | STF WS1-4 | [A] texte | Lot de ljbk disponible localement | Moyen, qualifier les cas stables par wakestate | Aucune annoncée |
| `$FF820A` bit 0 sur STE | STE | [A] une phrase | Fait citable | Très faible | Aucune |
| cputest, cible Atari | ST à Falcon | [D] | GPL-2.0 | Moyen : générer les données, lire l'écran | Aucune |
| `div68kCycleAccurate.c` | 68000 | [E] | GPL-2.0+ | Faible : oracle dans le selftest | Aucune |

## Conclusion

Il ne faut plus chercher « un autre Cyprian » mais **fabriquer les verdicts à partir de relevés
épars**. Les valeurs publiées sur le fer se citent sans permission. NeoST sait déjà transformer un
tableau de nombres en verdict `hardware` : `run_hwtst_loop.py` le fait. La valeur des sources
nouvelles est aussi mieux ciblée qu'il n'y paraît :

- **les captures OSSC** visent précisément l'écart de 4 px que `TODO.md` déclare impossible à
  trancher sans capture réelle ;
- **le rapport 0,75 de NemBench** remplace un [F] du Falcon par un [A] ;
- **les temps de GEMBench 6** jugent cinq machines à 2 % près, et ont corrigé un [D] d'Hatari sur le Mega STE.

Le CPU, lui, reste à l'échelon D tant qu'aucun possesseur de machine ne publie de journal
d'exécution.

L'autre leçon tient aux machines elles-mêmes. Trois des relevés de grade A les plus cités ont été
pris sur des machines modifiées :

- le Falcon du relevé `fal_n`, avec sa carte Magnum ;
- le Falcon de HWTST, modifié à 95 MHz ;
- la colonne « F030 » de CENTEK, avec une CT2A.

Le Mega STE des bus errors portait en plus une carte VME. Un verdict `hardware` doit donc nommer la
configuration exacte de la machine, et le commentaire de code doit garder la réserve, faute de quoi
un [A] masque un [E].

## Suite

Les étapes réalisables sans permission, les auteurs à solliciter (constats seulement, sans
engagement public) et les recherches restées sans réponse sont au [`TODO.md`](../TODO.md) § 5,
« Harnais et preuve ».

## Vidéos de vrais Atari : VideoDB de DHS (2026-12-12)

La VideoDB de Dead Hackers Society (<http://dhs.nu/video.php>, Anders Eriksson) indique pour chaque vidéo la source de
la capture. Sur 938 fiches, 252 viennent d'un Atari ST, STE, Mega STE ou Falcon, en vidéo composite PAL ou VGA ; les
autres viennent surtout d'Hatari et ne prouvent rien. L'index est dans [`data/dhs_videodb_atari.tsv`](../data/dhs_videodb_atari.tsv) :
numéro, titre, machine, adresse, remarque. Les vidéos ne sont pas versionnées.

Grade A rapporté. Une vidéo composite prouve qu'un écran marche sur la machine nommée, montre l'ordre des plans, les
bordures ouvertes et les décalages entre lignes. Elle ne donne ni le pixel absolu ni la couleur exacte. Une fiche peut
aussi annoncer un défaut de la machine : pour *Omega Demo* (n° 51), « the fullscreen part isn't 100% working on my
machines ».

Usages : *Death of the Left Border* (n° 129, STE), même image que NeoST en STE, où Hatari garde une rustine ;
*{Closure}* (n° 799, STE), mesurée au cinquième de pixel ([dossier](CLOSURE_CHANTIER.md)) ; *Pacemaker* (n° 145, STE) et *Bad
Taste* (n° 199, Mega STE), mêmes scènes dans le même ordre jusqu'à la fin.

**Omega Demo et l'état du Shifter du STF.** Quatre témoins disent qu'un même ST, allumé deux fois, peut rendre deux
images d'un plein écran :

- la vidéo du plein écran d'*Omega Demo* sur un vrai ST (n° 51, de 1 min 37 à 2 min 30) : un mot sur deux perdu ;
- son défileur, écrit en 1988 par The Flying Egg : « If you have had some troubles to start this up […] put on the computer
  and lets it get warm, then put it of for about ten to twenty seconds. Then it will maybe work » ;
- la diapo 20 de Troed sur *{Closure}* : « ST WS1, WS3, WS4 / ST WS2 – but depending on Shifter state » ;
- la page de DHS : « the fullscreen part isn't 100% working on my machines ».

Le modèle du Shifter rend ces deux images avec deux constantes : écriture de résolution deux périodes de 32 MHz plus
tard que sur STE, phase du diviseur du Shifter à 1 ou 3. Balayage de 13 retards et 4 phases, en WS1 et WS2 : un seul
retard convient. [F] L'OSSC finit le dessin colonne 409 en WS1 et WS3, 408 en WS2 et WS4 ; le modèle, 407 dans l'état 1
et 408 dans l'état 2. Le rendu suit le relevé.

**VibeCoding, capture OSSC de l'auteur.** Dbug (Defence Force) a filmé sa démo sur son STE à travers un OSSC
(<https://www.youtube.com/watch?v=ePhfz3L7GmA>, source : README de <https://github.com/Dhebug/Sommarhack-2025>). C'est la seule
capture numérique connue d'une ligne à deux résolutions. À 1080p, 4,503 px de vidéo par pixel ST en largeur et 3,744
en hauteur. Elle montre les parasites entre les deux moitiés, dus au temps de bascule du Shifter : NeoST les retrouve
ligne par ligne, à quelques pixels près. L'auteur les signale lui-même dans ce README : « there are these white glitches
between the two sections ».

## Relevés recueillis dans les fils (2026-12-10)

Les textes lus en invité ont été complétés le 27 décembre 2026 par les pièces accessibles sur
le forum. Voir les [résultats du rejeu local](ATARI_FORUM_MESURES.md#mega-ste-et-hwtst).

### HWTST de Paulo Simoes (ljbk)

**Résultats sur machines réelles** — [A] tiers, texte des messages, enregistré dans
les fils t=24862 et t=24853 (texte lu en invité le 2026-12-10).
Format : VBL CYCLES / MFP_VBL / MFPCALC / TIME_LP / SOUND DMA.

| Message | Machine | Valeurs |
|---|---|---|
| p=229120 ljbk | 1040 STF, TOS 1.0 UK, quartz 32,02840 MHz | Mono 112220 / 8006438 / 8006434 / — ; NTSC 133604 / 8006742 / 8006434 ; PAL 160244 / 8006935 / 8006324 / 8006434 ; pas de son DMA |
| p=229120 (npomarede) | 520 STF, TOS 1.0 FR | 160244 / 8010583 ou 8010713 / 800997 [sic] ou 8010101 / 8010145 ou 8010170 |
| p=229160 wietze | Mega ST 1, TOS 1.02 | 160244 / 8010322 / 8009710 / 8009801 |
| p=229160 wietze | 1040 STF, TOS 1.00 | 160244 / 8010453 / 8009841 / 8009973 |
| p=229306 DarkLord | Mega ST4, 8 MHz, NTSC | 133604 / 8010295 / 8010295 / 8009850 |
| p=229306 DarkLord | Falcon TOS 4.04 **modifié à 95 MHz** | TIME_LP 9874751 ; SOUND DMA 49172 (pas une machine de série) |
| p=229358 Jungsi | 1040 STE 4 Mo | 160258 / 8020732 / 8020732 / 8020811 / **50065** |
| p=229457 devo | 520 STE, TOS 1.06, mono PAL | 112228 / 8020835 / 8021079 / 8021032 / **50066** |
| p=229459 wietze | 520 STE, TOS 1.06 | 160244 / 8020632 / 8020020 / 8020246 / **50065** |
| p=230898 Cyprian | STE, passes 1 et 2 | 160256 / 8020978 / 8020978 / 8021032 et 8021057 / **50068**, **50067** |
| p=230898 Cyprian | Mega STE, passes 1 et 2 | 160256 / 8020978 / 8020978 / 8021155 et 8021180 / **50065**, **50067** |
| t=24853 p=230828 Cyprian | Mega STE (2 passes), 1040 STE (version antérieure) | 160244 / 8021025 / 8020413 / 8020541 et 8020566 / **50067**, **50068** ; STE : 160244 / 8020894 / 8020282 / 8020467 / **50067** |
| p=237860 bullis1 | Mega STE **NTSC**, 6 passes (8 et 16 MHz, cache on/off) | 8 MHz sans cache : 133606 / 8053933 / 8053933 / 8054038 / **50066-50067** |
| p=240430 AtariZoll | Mega STE PAL, TOS 2.06 | 8 MHz : 160268 / 8020763 / 8021252 / 8020344 / **50065** ; 16 MHz : 50067 |

Précision déclarée par l'auteur (p=229528, [E] auto-déclaré) : VBL ±2 cycles, MFP_VBL ±250 Hz,
TIME_LP ±40 Hz, son DMA ±4 Hz. Cyprian lui-même relève aussi 50065 sur
son Mega STE (p=230898), et sur sept STE/Mega STE de six membres le son DMA s'étale de
50065 à 50068 Hz, dans la marge de ±4 Hz annoncée.

### Autres tests du blitter, relevés sur le fer

Les « good test programs » que Steem SSE 3.9.2 remercie (« Thx Cyprian for good test programs »)
sont la famille BLiT_H6a de mars 2017, celle de `disks/etalons/cyprian/`. Le paquet Steem SSE 4.2.1
ne contient aucun programme de test.

| Message | Date | Contenu | Résultats réels publiés |
|---|---|---|---|
| t=11630 **p=96197** | 2007-07-28 | Premier test CPU/BLiTTER : MULU préchargé pendant un blit lancé par `move.b`, `asl` ou `add.w`. « works properly the only on real STE! » | Capture du STE dans `03-Blitter/p96197/` |
| t=24488 p=224344 | 2013-01-22 | « simple blitter test » : halftone vers palette, barres colorées | Image jointe |
| t=26988 p=259999 | 2014-10-14 | Test de débit HOG/BLIT ([A] texte) | **Falcon 030 16 MHz** : HOG 17,9 s, BLIT 69,7 s ; **1040 STE** : HOG 26,5 s, BLIT 58,5 s pour 52 Mo. Le fil complet est sur Google Groups pl.comp.sys.atari (`kuSUc8aS9xk`) |
| t=30908 p=313060 | 2017-03-05 | PRG et capture d'un STE réel (MULU ∥ blit) | « Steem shows two more black stripes than real hardware » |
| t=30908 p=313181 | 2017-03-06 | `BLiT_H6a.JPG` | « on the STE every BLiTTER pass starts every 130 bus cycles » |
| t=30908 p=313292 | 2017-03-07 | `BLiT_H6a4c.png` (BLIT retardé par 30 × DIVS) | « delays the BLiTTER pass by about 8.5 raster lines (about 4456 CPU cycles) » ; p=313395 : « real hardware - 1040 STE ». Variante `4c` et images du STE et de Steem dans `03-Blitter/p313292/` |
| t=45254 **p=484606** | 2025-08-21 | `FalconBLiTTER.zip` : `BLT_HO_C.TOS`, `BLT_NH.TOS`, `BLT_NH_C.TOS`, **avec le source** | **Traces d'analyseur logique d'un Falcon réel** (redpixel, p=484654), dans `04-Falcon-blitter/p484654/` ([corrections de mode](ATARI_FORUM_MESURES.md#corrections-de-câblage-et-de-mode)). ijor, p=484666 : « Blitter bus cycles take 5 clock cycles » sur Falcon. Capture `Logic_BLiTTER_HOG_Cache.png` en p=484661 |
| t=40138 **p=412763** (ijor) | 2021-02-17 | « Blitter version test » : compte les mots d'une passe non-HOG | **0040 ou 003F selon le fondeur**, une vingtaine de machines réelles. 003F : blitters SGS-Thomson C101643-011 (czietz : 1040STfm datecode 9018 ; 1040STE datecode 8942), Mega STe, Mega ST 1. 0040 : National MM9092V, IST, la plupart des STE. Hatari rend 003F ; MiST et MiSTer 0040. Textes dans `atari-forum_t40138*_posts.txt` |
| t=46862 **p=506829** (Darren Birks) | 2026-12-06 | `BLITBUG.PRG` : niveau de GPIP3 (fin de blit) avant, pendant et après un blit | **Ligne inversée sur les STE et Mega STE à GSTMCU+blitter intégré C302183-001** (DaveHarrison, czietz p=506923 sur Mega STE, neanderthal p=507017). Normale sur blitter externe. Cyprian (p=506896) : sans objet sur Falcon, où GPIP3 sert au DSP. Fil de décembre 2026, [A] tiers, **nouveau pour NeoST** |

## Dossier de mesure Falcon et STE

Le kit est prêt dans `extern/datasheets/atari-forum/18-Bancs/terrain/`. Pour le régénérer,
utiliser `18-Bancs/dspb300b.zip` ou [DSPBench 3.0b chez son auteur](https://www.leonik.net/dml/sec_nemb.py).
La commande suivante crée un dossier local neuf, vérifie l’archive, extrait le programme
et produit les deux disquettes STE, leurs empreintes et les feuilles de relevés vierges.

```sh
python3 tools/prepare_measurements.py /chemin/dspb300b.zip tests/out/terrain
```

- **Falcon030 de série à 16 MHz** — copier DSPBENCH.TOS, conserver la sortie de chaque
  passage et remplir FALCON.csv, cache D actif puis inactif. Consigner CACR, mode vidéo,
  TOS, carte, date et opérateur. Associer aux débits la trace synchronisée de l’accès
  ST-RAM, des deux octets et de l’acquittement du port. [Protocole](PERFORMANCE.md#flux-séquentiel-de-mots-vers-le-dsp).
- **STE PAL** — suivre les [deux acquisitions](#refaire-les-deux-acquisitions-sur-ste).
  Pour STE.csv, noter les abscisses brutes dans la même prise et la largeur de ST-LOW.
  Chaque distance en pixels ST vaut `(x_ST_LOW - x_green) × 320 / ST_LOW_width_px`.
  Conserver le champ vertical entier et indiquer si le retour au noir est visible.

Les exécutions dans NeoST restent séparées des mesures physiques. Les valeurs de vitesse
du banc émulé ne doivent pas remplir les cases du relevé de terrain.
