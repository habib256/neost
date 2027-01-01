# Balayage GLUE — la machine de NeoST contre le modèle GSTMCU

(c) 2026 VERHILLE Arnaud. **Une impulsion 60 Hz ou haute résolution à chaque phase de la ligne, et ce que chaque côté en fait.**
Posé le 2026-11-04. Instrument : `tools/run_glue_sweep.py`.

- Échelon : `rtl`, grade **D** ([`REFERENCE_LADDER.md`](REFERENCE_LADDER.md)). Bloc « fort », schémas de Christian Zietz. Un accord dit « d'accord avec
  un modèle du circuit ». **STE seulement** : ni le ST ni le Mega STE n'ont de modèle. Le ST garde la table d'Hatari.
- Ce qui est comparé : DE (début et fin) et octets consommés sur les deux lignes qui suivent l'impulsion, en cycles dans une même grille. Pas le pixel, ni ce que HSYNC devient.
- Verdict : 2547 impulsions sur 2560 concordent à 50 Hz, 2519 sur 2560 sur un écran entier à 60 Hz. Les 13 et 41 écarts restants sont inscrits en référence, avec leur cause lue dans le modèle.

## Pièces du banc et décalage des écritures

| Pièce | Rôle |
|---|---|
| `Vste_tb --glue` (`tools/gstmcu_bench.cpp`) | Écritures datées sur le modèle, fronts de DE et compteur vidéo relevés depuis VSYNC. |
| `neost-glue-bare` (`tools/glue_bare_bench.cpp`) | Le même plan rejoué dans `Shifter::replayGlue`, sans CPU. |
| `tools/run_glue_sweep.py` | Compare, et garde les écarts dans `tests/reference/glue_sweep.json`. Palier `full` ; SKIP sans Verilator. |

**Le décalage.** Une écriture du banc est datée à la chute d'AS. Sa date dans la machine GLUE vaut AS + 5 pour `$FF820A`, AS + 8 pour `$FF8260`, qui attend aussi le créneau de 4 cycles : `--offsets` les a mesurés, en cherchant le minimum d'écarts par phase.
Le chemin CPU de NeoST date les deux à AS + 8. Pour `$FF8260`, c'est donc la même date. Pour `$FF820A`, le modèle réagit 3 cycles avant NeoST, et de vraies démos lui donnent tort :
[Le pixel : une écriture du CPU, la trame qui sort](STCPU_BENCH.md#le-pixel--une-écriture-du-cpu-la-trame-qui-sort). Reste à trancher : [TODO](../TODO.md) § 3.1, « Offsets de datation dérivés d'Hatari ».

**HSYNC parasite.** Une impulsion haute résolution vers le cycle 28 fait retomber HSYNC une fois de plus, sans commencer de ligne : DE reste en place, et le banc l'ignore
dans son comptage. Cause dans le modèle : HSYNC tombe quand le compteur horizontal égale une constante qui dépend de MDE1, 101 en basse et moyenne
résolution, 121 en haute (`gstmcu.v:803-819 @ 4a6db7cc`, `hsyncgen.v:21-24`, relevé des schémas de Zietz). Le compteur passe par 121 sur une ligne
basse résolution ; si MDE1 vaut 1 à cet instant, la comparaison haute résolution déclenche. Le front qui la termine arme aussi la requête HBL
(`gstmcu.v:320`, `hintb` latché au front montant d'HSYNC) : un programme qui laisse passer l'HBL verrait une requête de plus. NeoST ne modélise
ni ce front ni cette requête, qu'aucun logiciel connu ne provoque. Effet sur un moniteur réel inconnu.
Reste à faire : [TODO](../TODO.md) § 3.1, « Bord de fin STOP_MIDDLE et signaux HSYNC/VDE ».

## Accords à 50 Hz et corrections du STE

**2547 impulsions sur 2560 concordent** (2546 au premier balayage du 2026-11-04, avant la ligne de 14 octets), largeurs 8 à 32 pour la haute résolution, 8 à 44 pour le 60 Hz, 8 à 32 pour la moyenne résolution, 8 à 44 pour le va-et-vient haute puis moyenne. Cela couvre les retraits usuels : gauche (`LEFT_OFF`, 186 octets),
gauche court (`LEFT_OFF_2_STE`, 180 octets), droite (204 octets), `STOP_MIDDLE`, `LEFT_PLUS_2`, `RIGHT_MINUS_2`, `NO_DE`, `BLANK`, ligne de 224 et de 508 cycles.

La ligne de 14 octets (haute résolution posée avant 4, retirée de 32 à 54 en cycles de NeoST, 34 à 56 dans les dates du classeur) concorde depuis le 2026-12-30, sur ST et STE :
[relevé](ATARI_FORUM_MESURES.md#la-ligne-de-14-octets-et-le-classeur-de-2013).

Trois corrections en sont sorties avant elle, toutes sur STE :

| Écart | Avant | Modèle, et NeoST maintenant | Hatari @ `f0736b24` |
|---|---|---|---|
| Fin de la fenêtre 60 Hz, `Line_Set_Pal`, relativement aux autres fenêtres 60 Hz | 56 | 58 | 56 |
| Haute résolution posée à 4 | `LEFT_OFF` | Ligne normale | `LEFT_OFF` |
| Haute résolution posée dans (40, 48], retirée à 56 au plus tard | `NO_DE` | Ligne affichée | `NO_DE` |

Aucun étalon ne bouge, ce qui dit aussi qu'aucun étalon n'exerçait ces phases.

## Sur un écran entier à 60 Hz

Une seconde passe rejoue tout sur une trame de base à 60 Hz (`NEOST_GLUE_60`, référence `tests/reference/glue_sweep_60.json`). L'impulsion de fréquence y devient un retour à 50 Hz. Les lignes
d'expérience s'arrêtent plus tôt, parce que la fenêtre verticale aussi.

**2519 impulsions sur 2560 concordent.** La bascule de fréquence et la moyenne résolution n'ont plus aucun écart. Le décompte d'octets suppose une ligne de 56 à 376, alors qu'elle va de 52 à
372 à 60 Hz. Hatari annule `LEFT_PLUS_2` et `RIGHT_MINUS_2` posés ensemble (`video.c:3932-3941 @ f0736b24`), mais un aller-retour par 50 Hz en cours de ligne laisse un masque seul. NeoST
compte maintenant ces lignes depuis leurs fenêtres. La colonne Hatari est lue dans son source, elle n'a pas été exécutée sur ces phases.

| Sur un écran entier à 60 Hz | Modèle, et NeoST maintenant | Hatari @ `f0736b24` |
|---|---|---|
| Aller-retour par 50 Hz fini avant le début de ligne : `LEFT_PLUS_2` seul, de 52 à 372 | 160 octets | 162 |
| Aller-retour après le début : `RIGHT_MINUS_2` seul, de 52 à 372 | 160 octets | 158 |
| Passage à 50 Hz jusqu'en fin de ligne : de 52 à 376, sans masque | 162 octets | 160 |
| `STOP_MIDDLE` de 52 à 164 | 56 octets | 54 |
| Gauche retirée, fin à 372 | 184 octets | 186 |

Les 41 écarts restants sont tous en haute résolution, les fenêtres du modèle y sont décalées de quelques cycles. Aucun programme connu n'y retire une bordure à 60 Hz. Ils restent inscrits.

## Les écarts restants, inscrits en référence

| Impulsion | Modèle | NeoST |
|---|---|---|
| Haute résolution posée à 44 | DE dès 44, 6 octets de plus | Ligne normale |
| Haute résolution à 44, large de 16 ou plus | DE de 44 à 176, puis ligne de 224 | Ligne de 224 sans DE |
| Haute résolution posée à 24-28, large de 32 | DE à 120 | Sans DE |
| Haute résolution posée à 456-460, large de 32 | DE courte sur la ligne suivante | Sans DE |

Au-delà de ces largeurs, une impulsion enjambe HSYNC et le rechargement du compteur : les écarts se multiplient, hors du verdict. Aucun logiciel connu ne les emploie.

**Cause de la DE précoce à 44** (lecture du modèle, 2026-11-12, non portée) : `gstmcu.v:860-893 @ 4a6db7cc`. Le début de DE se décide au compteur
`hdec` (pas de 4 cycles) : à 12 en PAL, à 11 en NTSC, à 2 en haute résolution. L'impulsion de début traverse ensuite une chaîne de registres, quatre
étages en basse résolution, un seul en haute. Posée pendant que l'impulsion PAL est au premier étage, la haute résolution la prend par le chemin
court : DE commence à 44 au lieu de 56, soit 12 cycles et les 6 octets de plus. Si elle reste posée au-delà de la décision de longueur de ligne,
vers 56, la ligne devient une ligne de 224 cycles dont la DE haute résolution finit à 176. Les deux premières lignes du tableau ci-dessus en
découlent. Les 41 écarts à 60 Hz tombent 4 cycles plus tôt, comme la décision NTSC à 11 : même cause probable, non vérifiée écart par écart.

**Fin de DE du retrait droit** : 464 dans le modèle, 460 chez NeoST (`HSync_On_Off_Low`) pour les mêmes 44 octets, soit la largeur juste chez le modèle. Hors du cadre rendu, qui s'arrête au
cycle 424. Tolérance écrite dans l'outil, code inchangé.

**Au pixel (2026-11-12)** : le balayage ne compare pas le pixel, `tools/run_stcpu_raster.py` le fait pour deux impulsions, celles des étalons
`blankline_stop_ste` et `blankline_node_late_ste` : [GSTMCU (STE) contre NeoST : géométrie de trame et cas en cours de ligne](REFERENCE_LADDER.md#gstmcu-ste-contre-neost--géométrie-de-trame-et-cas-en-cours-de-ligne). Seuls 4 px
par impulsion diffèrent, à la colonne de l'écriture (3 px au 2026-11-12, 4 depuis le 2026-12-13, `tests/reference/stcpu_raster_cases.json`, cas `hi_48_408` et
`hi_96_460`) : le Shifter du modèle y sort du monochrome le temps de la bascule (bloc « moyen »), ce que NeoST ne rend pas.
Le bord de fin de STOP_MIDDLE concorde au modèle, contre Hatari : « Résidu STOP_MIDDLE de trois pixels » dans
[Divergences Hatari § 2. Vidéo](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c).
